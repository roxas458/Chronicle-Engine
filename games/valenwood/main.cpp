#include "raylib.h"
#include "rlgl.h"
#include "raymath.h"
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>
#include <cstdio>

enum class GameMode { MENU, PLAYING, DIALOGUE, INVENTORY, SKILLS, JOURNAL };
enum class Biome { FALINESTI, DEEP_WOODS, CHORUS_CAVES, AYLEID_RUINS, TREE_HEART };
enum class WeaponType { SWORD, BOW, MAGIC_FIRE, MAGIC_HEAL };
enum class EnemyType { SPRIGGAN, SENCHE_TIGER, GIANT_SPIDER, DREMORA_BOSS };

struct Item {
    std::string name;
    std::string type; // "potion_hp", "potion_mp", "ingredient", "relic"
    int count;
    int value;
};

struct Quest {
    std::string title;
    std::string description;
    int progress;
    int target;
    bool completed;
    int rewardGold;
    int rewardXP;
};

struct NPC {
    std::string name;
    std::string role;
    Vector3 pos;
    Color tunicColor;
    std::string dialogue;
    int questIndex;
    bool isMerchant;
};

struct Enemy {
    EnemyType type;
    std::string name;
    Vector3 pos;
    float hp;
    float maxHp;
    float attackCooldown;
    bool alive;
    float animPhase;
};

struct Projectile {
    Vector3 pos;
    Vector3 vel;
    bool isFireball;
    bool fromPlayer;
    float life;
};

struct TreeProp {
    Vector3 pos;
    float height;
    float radius;
    bool isGrahtOak;
};

struct HerbNode {
    Vector3 pos;
    std::string name;
    Color color;
    bool collected;
};

struct PlayerState {
    Vector3 pos = { 0.0f, 2.0f, 0.0f };
    float yaw = 0.0f;
    float pitch = 0.0f;
    float hp = 120.0f, maxHp = 120.0f;
    float mp = 100.0f, maxMp = 100.0f;
    float stamina = 100.0f, maxStamina = 100.0f;
    int gold = 75;
    int level = 1;
    int xp = 0;
    int skillPoints = 1;
    int warriorRank = 0;
    int mageRank = 0;
    int archerRank = 0;
    WeaponType weapon = WeaponType::SWORD;
    float attackTimer = 0.0f;
    float walkBob = 0.0f;
};

struct CompanionState {
    Vector3 pos = { 2.5f, 2.0f, 2.0f };
    float yaw = 0.0f;
    float hp = 150.0f;
    float attackTimer = 0.0f;
    float animPhase = 0.0f;
};

// Глобальные данные мира
static GameMode currentMode = GameMode::MENU;
static bool splitScreenCoop = false;
static PlayerState player;
static PlayerState player2;
static CompanionState companion;

static std::vector<Item> inventory;
static std::vector<Quest> quests;
static std::vector<NPC> npcs;
static std::vector<Enemy> enemies;
static std::vector<Projectile> projectiles;
static std::vector<TreeProp> trees;
static std::vector<HerbNode> herbs;

static std::string subtitleText = "Старейшина Эранор: Добро пожаловать в Фалинести, защитник Зелёного пакта.";
static float subtitleTimer = 8.0f;
static int activeNpcIndex = -1;

// Опциональные внешние 3D-модели (.glb / .obj)
static Model extCompanionModel = { 0 };
static bool hasExtCompanion = false;

void SetSubtitle(const std::string& text, float duration = 5.0f) {
    subtitleText = text;
    subtitleTimer = duration;
}

Biome GetBiomeAt(Vector3 p) {
    float dist = Vector3Length({ p.x, 0.0f, p.z });
    if (dist < 42.0f) return Biome::FALINESTI;
    if (p.x > 65.0f && p.z > 40.0f) return Biome::CHORUS_CAVES;
    if (p.x < -65.0f && p.z > 40.0f) return Biome::AYLEID_RUINS;
    if (p.z > 135.0f) return Biome::TREE_HEART;
    return Biome::DEEP_WOODS;
}

std::string GetBiomeName(Biome b) {
    switch (b) {
        case Biome::FALINESTI: return "Ходячий город Фалинести";
        case Biome::DEEP_WOODS: return "Густая Чаща Валенвуда";
        case Biome::CHORUS_CAVES: return "Светящиеся Пещеры Коруса";
        case Biome::AYLEID_RUINS: return "Затопленные Айлейдские Руины";
        case Biome::TREE_HEART: return "Святилище Сердца Древа";
    }
    return "Валенвуд";
}

void AddItem(const std::string& name, const std::string& type, int count, int value) {
    for (auto& it : inventory) {
        if (it.name == name) {
            it.count += count;
            return;
        }
    }
    inventory.push_back({ name, type, count, value });
}

void GainXP(int amount) {
    player.xp += amount;
    if (player.xp >= player.level * 100) {
        player.xp -= player.level * 100;
        player.level++;
        player.skillPoints++;
        player.maxHp += 15;
        player.maxMp += 15;
        player.hp = player.maxHp;
        player.mp = player.maxMp;
        SetSubtitle("Новый уровень (" + std::to_string(player.level) + ")! Получено очко навыков (нажмите K).", 6.0f);
    }
}

void InitWorld() {
    player = PlayerState();
    player2 = PlayerState();
    player2.pos = { -2.5f, 2.0f, 1.0f };
    companion = CompanionState();

    inventory.clear();
    AddItem("Зелье здоровья", "potion_hp", 3, 25);
    AddItem("Зелье магии", "potion_mp", 2, 25);
    AddItem("Голубой горноцвет", "ingredient", 2, 8);
    AddItem("Светящийся гриб", "ingredient", 1, 12);

    quests = {
        { "Глава I: Тень над Фалинести", "Поговорите со Старейшиной Эранором на центральной террасе Фалинести.", 0, 1, false, 50, 80 },
        { "Глава II: Очищение Чащи", "Одолейте осквернённых спригганов и диких зверей в лесах (0/5).", 0, 5, false, 120, 180 },
        { "Глава III: Сердце Валенвуда", "Доберитесь до Святилища на севере и победите Дремора Валкиназа.", 0, 1, false, 300, 500 }
    };

    npcs = {
        { "Старейшина Эранор", "Хранитель Зелёного пакта", { 0.0f, 0.0f, -12.0f }, DARKGREEN,
          "Корни Фалинести дрожат! Культисты Обливиона призвали Дремора к Сердцу Древа. Очисти чащу и спаси наш дом!", 0, false },
        { "Аравель", "Алхимик и травница", { 11.0f, 0.0f, -6.0f }, PURPLE,
          "В лесах полно горноцвета и светящихся грибов. Используй алхимию (клавиша I), чтобы варить целебные отвары.", -1, true },
        { "Капитан Фаэндар", "Страж кроны", { -11.0f, 0.0f, -5.0f }, BROWN,
          "Держи клинок острым, друг. В пещерах на востоке заметили гигантских пауков, а на западе — древних стражей руин.", 1, false }
    };

    enemies.clear();
    enemies.push_back({ EnemyType::SPRIGGAN, "Осквернённый спригган", { 15.0f, 0.0f, 55.0f }, 80, 80, 0, true, 0 });
    enemies.push_back({ EnemyType::SENCHE_TIGER, "Дикий сенч-тигр", { -20.0f, 0.0f, 65.0f }, 95, 95, 0, true, 1 });
    enemies.push_back({ EnemyType::SPRIGGAN, "Лесной спригган", { 5.0f, 0.0f, 95.0f }, 85, 85, 0, true, 2 });
    enemies.push_back({ EnemyType::GIANT_SPIDER, "Пещерный паук коруса", { 80.0f, 0.0f, 60.0f }, 110, 110, 0, true, 0 });
    enemies.push_back({ EnemyType::SENCHE_TIGER, "Теневой сенч", { -75.0f, 0.0f, 65.0f }, 105, 105, 0, true, 1 });
    enemies.push_back({ EnemyType::DREMORA_BOSS, "Валкиназ Зар'Гот (Босс)", { 0.0f, 0.0f, 165.0f }, 380, 380, 0, true, 0 });

    trees.clear();
    // Гигантские деревья-грахты Фалинести и леса Валенвуда
    trees.push_back({ { 0.0f, 0.0f, -26.0f }, 36.0f, 6.5f, true });
    trees.push_back({ { -28.0f, 0.0f, 12.0f }, 32.0f, 5.5f, true });
    trees.push_back({ { 28.0f, 0.0f, 12.0f }, 32.0f, 5.5f, true });

    for (int i = 0; i < 140; i++) {
        float angle = (float)i * 0.47f;
        float dist = 46.0f + (i * 1.15f);
        float tx = cosf(angle) * dist;
        float tz = sinf(angle) * dist + 40.0f;
        if (Vector2Length({ tx, tz - 165.0f }) < 22.0f) continue;
        trees.push_back({ { tx, 0.0f, tz }, 16.0f + (i % 10), 1.4f + (i % 3) * 0.4f, false });
    }

    herbs.clear();
    for (int i = 0; i < 35; i++) {
        float hx = sinf(i * 1.9f) * (35.0f + i * 2.5f);
        float hz = cosf(i * 1.3f) * (35.0f + i * 2.5f) + 45.0f;
        bool isMushroom = (i % 2 == 0);
        herbs.push_back({
            { hx, 0.0f, hz },
            isMushroom ? "Светящийся гриб" : "Голубой горноцвет",
            isMushroom ? SKYBLUE : BLUE,
            false
        });
    }

    if (FileExists("companion.glb")) {
        extCompanionModel = LoadModel("companion.glb");
        hasExtCompanion = true;
    }
}

// Отрисовка плавного составного персонажа (без резких кубов)
void DrawOrganicCharacter(Vector3 pos, float yaw, Color cloakColor, Color armorColor, bool isBoss, float animPhase) {
    float scale = isBoss ? 1.45f : 1.0f;
    float bob = sinf(animPhase * 6.0f) * 0.06f * scale;

    rlPushMatrix();
    rlTranslatef(pos.x, pos.y, pos.z);
    rlRotatef(yaw * RAD2DEG, 0, 1, 0);

    // Ноги (сглаженные цилиндры)
    float legSwing = sinf(animPhase * 6.0f) * 0.25f;
    DrawCylinderEx({ -0.16f * scale, 0.0f, legSwing }, { -0.14f * scale, 0.85f * scale, 0.0f }, 0.11f * scale, 0.13f * scale, 12, DARKBROWN);
    DrawCylinderEx({ 0.16f * scale, 0.0f, -legSwing }, { 0.14f * scale, 0.85f * scale, 0.0f }, 0.11f * scale, 0.13f * scale, 12, DARKBROWN);

    // Торс и плащ
    DrawCylinderEx({ 0.0f, 0.82f * scale + bob, 0.0f }, { 0.0f, 1.52f * scale + bob, 0.0f }, 0.22f * scale, 0.28f * scale, 16, armorColor);
    DrawCylinderEx({ 0.0f, 0.45f * scale + bob, -0.06f * scale }, { 0.0f, 1.50f * scale + bob, -0.04f * scale }, 0.34f * scale, 0.24f * scale, 16, cloakColor);

    // Плечи и руки
    DrawSphere({ -0.32f * scale, 1.44f * scale + bob, 0.0f }, 0.13f * scale, armorColor);
    DrawSphere({ 0.32f * scale, 1.44f * scale + bob, 0.0f }, 0.13f * scale, armorColor);
    DrawCylinderEx({ -0.34f * scale, 1.42f * scale + bob, 0.0f }, { -0.38f * scale, 0.90f * scale + bob, 0.12f * scale }, 0.09f * scale, 0.07f * scale, 10, armorColor);
    DrawCylinderEx({ 0.34f * scale, 1.42f * scale + bob, 0.0f }, { 0.38f * scale, 0.95f * scale + bob, 0.25f * scale }, 0.09f * scale, 0.07f * scale, 10, armorColor);

    // Голова и капюшон / рога босса
    Color skin = isBoss ? MAROON : Color{ 218, 185, 148, 255 };
    DrawSphere({ 0.0f, 1.72f * scale + bob, 0.02f * scale }, 0.17f * scale, skin);
    if (isBoss) {
        DrawCylinderEx({ -0.12f * scale, 1.82f * scale + bob, 0.0f }, { -0.28f * scale, 2.15f * scale + bob, 0.08f * scale }, 0.05f * scale, 0.01f * scale, 8, BLACK);
        DrawCylinderEx({ 0.12f * scale, 1.82f * scale + bob, 0.0f }, { 0.28f * scale, 2.15f * scale + bob, 0.08f * scale }, 0.05f * scale, 0.01f * scale, 8, BLACK);
    } else {

DrawSphere({ 0.0f, 1.75f * scale + bob, -0.03f * scale }, 0.19f * scale, cloakColor);
}
// Клинок в правой руке
DrawCylinderEx({ 0.38f * scale, 0.95f * scale + bob, 0.25f * scale },
{ 0.38f * scale, 1.25f * scale + bob, 1.05f * scale },
0.03f * scale, 0.01f * scale, 8, isBoss ? RED : GOLD);
rlPopMatrix();
}
void DrawFirstPersonHands(const PlayerState& p) {
float swing = (p.attackTimer > 0.0f) ? sinf(p.attackTimer * 18.0f) * 0.45f : 0.0f;
float bobX = cosf(p.walkBob) * 0.02f;
float bobY = sinf(p.walkBob * 2.0f) * 0.015f;
// Отрисовка рук и оружия в локальном пространстве камеры
rlPushMatrix();
rlTranslatef(p.pos.x, p.pos.y, p.pos.z);
rlRotatef(-p.yaw * RAD2DEG, 0, 1, 0);
rlRotatef(p.pitch * RAD2DEG, 1, 0, 0);
// Правая рука
Vector3 rHand = { 0.34f + bobX, -0.28f + bobY - swing * 0.3f, -0.55f - swing * 0.25f };
DrawCylinderEx({ 0.45f, -0.55f, -0.15f }, rHand, 0.065f, 0.055f, 10, { 65, 85, 55, 255 });
DrawSphere(rHand, 0.06f, { 215, 180, 145, 255 });
if (p.weapon == WeaponType::SWORD) {
// Эльфийский клинок с золотой гардой
DrawCylinderEx(rHand, { rHand.x - 0.06f, rHand.y + 0.58f - swing * 0.6f, rHand.z - 0.35f }, 0.025f, 0.005f, 8, GOLD);
DrawSphere({ rHand.x, rHand.y + 0.05f, rHand.z - 0.03f }, 0.055f, DARKBROWN);
} else if (p.weapon == WeaponType::BOW) {
// Изогнутый костяной лук босмеров
DrawCylinderEx({ -0.25f, -0.45f, -0.65f }, { -0.25f, 0.35f, -0.65f }, 0.022f, 0.022f, 10, BEIGE);
} else {
// Магическая сфера в ладони
Color magicCol = (p.weapon == WeaponType::MAGIC_FIRE) ? ORANGE : SKYBLUE;
DrawSphere({ rHand.x, rHand.y + 0.12f, rHand.z - 0.08f }, 0.09f + sinf(GetTime() * 8.0f) * 0.015f, magicCol);
}
// Левая рука с магическим свечением
Vector3 lHand = { -0.34f - bobX, -0.30f + bobY, -0.52f };
DrawCylinderEx({ -0.45f, -0.55f, -0.15f }, lHand, 0.065f, 0.055f, 10, { 65, 85, 55, 255 });
DrawSphere(lHand, 0.06f, { 215, 180, 145, 255 });
rlPopMatrix();
}
void PerformPlayerAttack(PlayerState& p) {
if (p.attackTimer > 0.0f) return;
Vector3 forward = {
sinf(p.yaw) * cosf(p.pitch),
sinf(p.pitch),
-cosf(p.yaw) * cosf(p.pitch)
};
if (p.weapon == WeaponType::SWORD) {
if (p.stamina < 12.0f) return;
p.stamina -= 12.0f;
p.attackTimer = 0.35f;
float dmg = 28.0f + p.warriorRank * 12.0f;
for (auto& e : enemies) {
if (!e.alive) continue;
if (Vector3Distance(p.pos, e.pos) < 3.6f) {
e.hp -= dmg;
SetSubtitle("Удар эльфийским клинком: -" + std::to_string((int)dmg) + " HP (" + e.name + ")", 2.5f);
if (e.hp <= 0.0f) {
e.alive = false;
GainXP(e.type == EnemyType::DREMORA_BOSS ? 400 : 65);
if (e.type == EnemyType::DREMORA_BOSS) {
quests[2].progress = 1;
quests[2].completed = true;
SetSubtitle("ПОБЕДА! Валкиназ повержен, Сердце Валенвуда спасено!", 10.0f);
} else if (!quests[1].completed) {
quests[1].progress++;
if (quests[1].progress >= quests[1].target) {
quests[1].completed = true;
player.gold += quests[1].rewardGold;
GainXP(quests[1].rewardXP);
SetSubtitle("Задание выполнено: Очищение Чащи!", 5.0f);
}
}
}
}
}
} else if (p.weapon == WeaponType::BOW) {
if (p.stamina < 10.0f) return;
p.stamina -= 10.0f;
p.attackTimer = 0.45f;
projectiles.push_back({ Vector3Add(p.pos, { 0, -0.1f, 0 }), Vector3Scale(forward, 38.0f), false, true, 2.5f });
} else if (p.weapon == WeaponType::MAGIC_FIRE) {
if (p.mp < 20.0f) { SetSubtitle("Недостаточно магии!", 2.0f); return; }
p.mp -= 20.0f;
p.attackTimer = 0.45f;
projectiles.push_back({ Vector3Add(p.pos, { 0, -0.1f, 0 }), Vector3Scale(forward, 28.0f), true, true, 2.5f });
} else if (p.weapon == WeaponType::MAGIC_HEAL) {
if (p.mp < 25.0f) { SetSubtitle("Недостаточно магии для исцеления!", 2.0f); return; }
p.mp -= 25.0f;
p.attackTimer = 0.5f;
float heal = 35.0f + p.mageRank * 15.0f;
p.hp = std::min(p.maxHp, p.hp + heal);
companion.hp = std::min(150.0f, companion.hp + heal);
SetSubtitle("Заклинание восстановления исцелило вас и напарника.", 3.0f);
}
}
void UpdateWorld(float dt) {
if (subtitleTimer > 0.0f) subtitleTimer -= dt;
// Регенерация атрибутов
player.stamina = std::min(player.maxStamina, player.stamina + 14.0f * dt);
player.mp = std::min(player.maxMp, player.mp + (8.0f + player.mageRank * 3.0f) * dt);
if (player.attackTimer > 0.0f) player.attackTimer -= dt;
// Управление камерой и движением Игрока 1
Vector2 mouseDelta = GetMouseDelta();
player.yaw += mouseDelta.x * 0.0025f;
player.pitch = Clamp(player.pitch - mouseDelta.y * 0.0025f, -1.35f, 1.35f);
Vector3 forward = { sinf(player.yaw), 0.0f, -cosf(player.yaw) };
Vector3 right = { cosf(player.yaw), 0.0f, sinf(player.yaw) };
Vector3 move = { 0 };
if (IsKeyDown(KEY_W)) move = Vector3Add(move, forward);
if (IsKeyDown(KEY_S)) move = Vector3Subtract(move, forward);
if (IsKeyDown(KEY_D)) move = Vector3Add(move, right);
if (IsKeyDown(KEY_A)) move = Vector3Subtract(move, right);
float speed = (IsKeyDown(KEY_LEFT_SHIFT) && player.stamina > 5.0f) ? 11.5f : 6.5f;
if (Vector3Length(move) > 0.01f) {
move = Vector3Scale(Vector3Normalize(move), speed * dt);
player.pos = Vector3Add(player.pos, move);
player.walkBob += dt * speed * 1.4f;
if (speed > 8.0f) player.stamina -= 15.0f * dt;
}
// Выбор оружия / магии
if (IsKeyPressed(KEY_ONE)) player.weapon = WeaponType::SWORD;
if (IsKeyPressed(KEY_TWO)) player.weapon = WeaponType::BOW;
if (IsKeyPressed(KEY_THREE)) player.weapon = WeaponType::MAGIC_FIRE;
if (IsKeyPressed(KEY_FOUR)) player.weapon = WeaponType::MAGIC_HEAL;
if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) PerformPlayerAttack(player);
// Управление Игроком 2 в режиме Split-Screen (стрелки + Enter)
if (splitScreenCoop) {
if (IsKeyDown(KEY_LEFT)) player2.yaw -= 2.2f * dt;
if (IsKeyDown(KEY_RIGHT)) player2.yaw += 2.2f * dt;
Vector3 f2 = { sinf(player2.yaw), 0.0f, -cosf(player2.yaw) };
if (IsKeyDown(KEY_UP)) {
player2.pos = Vector3Add(player2.pos, Vector3Scale(f2, 6.5f * dt));
player2.walkBob += dt * 8.0f;
}
if (IsKeyDown(KEY_DOWN)) player2.pos = Vector3Subtract(player2.pos, Vector3Scale(f2, 5.0f * dt));
if (IsKeyPressed(KEY_ENTER)) PerformPlayerAttack(player2);
if (player2.attackTimer > 0.0f) player2.attackTimer -= dt;
}
// ИИ напарника-босмера
Enemy* nearestEnemy = nullptr;
float minEnemyDist = 16.0f;
for (auto& e : enemies) {
if (!e.alive) continue;
float d = Vector3Distance(companion.pos, e.pos);
if (d < minEnemyDist) { minEnemyDist = d; nearestEnemy = &e; }
}
Vector3 compTarget = nearestEnemy ? nearestEnemy->pos : Vector3Add(player.pos, { 2.2f, 0.0f, 1.8f });
float distToTarget = Vector3Distance(companion.pos, compTarget);
if (distToTarget > 2.4f) {
Vector3 dir = Vector3Normalize(Vector3Subtract(compTarget, companion.pos));
companion.pos = Vector3Add(companion.pos, Vector3Scale(dir, 5.8f * dt));
companion.yaw = atan2f(dir.x, dir.z);
companion.animPhase += dt;
} else if (nearestEnemy && companion.attackTimer <= 0.0f) {
nearestEnemy->hp -= 16.0f;
companion.attackTimer = 1.1f;
if (nearestEnemy->hp <= 0.0f) {
nearestEnemy->alive = false;
GainXP(50);
SetSubtitle("Напарник-босмер: Цель устранена во имя Зелёного пакта!", 3.5f);
}
}
if (companion.attackTimer > 0.0f) companion.attackTimer -= dt;
// Обновление снарядов
for (auto& proj : projectiles) {
if (proj.life <= 0.0f) continue;
proj.pos = Vector3Add(proj.pos, Vector3Scale(proj.vel, dt));
proj.life -= dt;
for (auto& e : enemies) {
if (!e.alive) continue;
if (Vector3Distance(proj.pos, Vector3Add(e.pos, { 0, 1.1f, 0 })) < 1.5f) {
float dmg = proj.isFireball ? (42.0f + player.mageRank * 18.0f) : (32.0f + player.archerRank * 15.0f);
e.hp -= dmg;
proj.life = 0.0f;
if (e.hp <= 0.0f) {
e.alive = false;
GainXP(70);
}
break;
}
}
}
// ИИ врагов
for (auto& e : enemies) {
if (!e.alive) continue;
float d = Vector3Distance(e.pos, player.pos);
if (d < 22.0f && d > 2.1f) {
Vector3 dir = Vector3Normalize(Vector3Subtract(player.pos, e.pos));
e.pos = Vector3Add(e.pos, Vector3Scale(dir, (e.type == EnemyType::DREMORA_BOSS ? 4.2f : 3.6f) * dt));
e.animPhase += dt;
} else if (d <= 2.3f && e.attackCooldown <= 0.0f) {
float dmg = (e.type == EnemyType::DREMORA_BOSS) ? 24.0f : 11.0f;
player.hp -= dmg;
e.attackCooldown = 1.4f;
SetSubtitle(e.name + " наносит вам удар (-" + std::to_string((int)dmg) + " HP)!", 2.5f);
if (player.hp <= 0.0f) {
player.hp = player.maxHp;
player.pos = { 0.0f, 2.0f, 0.0f };
SetSubtitle("Стражи Фалинести спасли вас и вернули в город.", 5.0f);
}
}
if (e.attackCooldown > 0.0f) e.attackCooldown -= dt;
}
// Взаимодействие (клавиша E): NPC и сбор трав
if (IsKeyPressed(KEY_E)) {
for (int i = 0; i < (int)npcs.size(); i++) {
if (Vector3Distance(player.pos, npcs[i].pos) < 4.0f) {
activeNpcIndex = i;
currentMode = GameMode::DIALOGUE;
EnableCursor();
if (npcs[i].questIndex == 0 && !quests[0].completed) {
quests[0].progress = 1;
quests[0].completed = true;
player.gold += quests[0].rewardGold;
GainXP(quests[0].rewardXP);
}
return;
}
}
for (auto& h : herbs) {
if (!h.collected && Vector3Distance(player.pos, h.pos) < 3.2f) {
h.collected = true;
AddItem(h.name, "ingredient", 1, 10);
SetSubtitle("Собрано: " + h.name, 2.5f);
}
}
}
}
void Render3DScene(const PlayerState& viewer, bool drawFirstPlayerBody) {
Camera3D cam = { 0 };
cam.position = viewer.pos;
cam.target = {
viewer.pos.x + sinf(viewer.yaw) * cosf(viewer.pitch),
viewer.pos.y + sinf(viewer.pitch),
viewer.pos.z - cosf(viewer.yaw) * cosf(viewer.pitch)
};
cam.up = { 0.0f, 1.0f, 0.0f };
cam.fovy = 68.0f;
cam.projection = CAMERA_PERSPECTIVE;
BeginMode3D(cam);
// Земля и биомы Валенвуда
DrawPlane({ 0.0f, 0.0f, 60.0f }, { 420.0f, 420.0f }, { 34, 68, 32, 255 });
// Многоуровневые деревянные террасы Фалинести
DrawCylinder({ 0.0f, 0.05f, -5.0f }, 36.0f, 38.0f, 0.4f, 32, { 92, 62, 38, 255 });
DrawCylinder({ 0.0f, 0.25f, -15.0f }, 16.0f, 18.0f, 0.6f, 24, { 112, 76, 46, 255 });
// Айлейдские руины на западе
for (int i = 0; i < 6; i++) {
DrawCylinder({ -75.0f + (i % 3) * 8.0f, 0.0f, 55.0f + (i / 3) * 10.0f }, 1.1f, 1.3f, 7.5f, 12, LIGHTGRAY);
}
// Деревья-грахты и лесная чаща
for (const auto& t : trees) {
DrawCylinderEx(t.pos, { t.pos.x, t.pos.y + t.height, t.pos.z }, t.radius, t.radius * 0.55f, 14, { 68, 45, 28, 255 });
DrawSphere({ t.pos.x, t.pos.y + t.height, t.pos.z }, t.radius * 3.4f, t.isGrahtOak ? DARKGREEN : Color{ 28, 92, 36, 255 });
DrawSphere({ t.pos.x + t.radius * 1.5f, t.pos.y + t.height * 0.85f, t.pos.z }, t.radius * 2.4f, { 38, 110, 42, 255 });
}
// Лесные ингредиенты
for (const auto& h : herbs) {
if (h.collected) continue;
DrawSphere({ h.pos.x, 0.35f, h.pos.z }, 0.32f, h.color);
}
// NPC Фалинести
for (const auto& npc : npcs) {
DrawOrganicCharacter(npc.pos, 0.0f, npc.tunicColor, BROWN, false, 0.0f);
}
// Напарник-босмер
if (hasExtCompanion) {
DrawModel(extCompanionModel, companion.pos, 1.0f, WHITE);
} else {
DrawOrganicCharacter(companion.pos, companion.yaw, DARKGREEN, { 95, 72, 44, 255 }, false, companion.animPhase);
}
// Модель первого/второго игрока при взгляде со стороны (в кооперативе)
if (drawFirstPlayerBody) {
DrawOrganicCharacter(player.pos, player.yaw + PI, DARKBLUE, GRAY, false, player.walkBob * 0.2f);
}
if (splitScreenCoop && !drawFirstPlayerBody) {
DrawOrganicCharacter(player2.pos, player2.yaw + PI, MAROON, GOLD, false, player2.walkBob * 0.2f);
}
// Враги и босс
for (const auto& e : enemies) {
if (!e.alive) continue;
if (e.type == EnemyType::DREMORA_BOSS) {
DrawOrganicCharacter(e.pos, 0.0f, BLACK, MAROON, true, e.animPhase);
} else if (e.type == EnemyType::SPRIGGAN) {
DrawOrganicCharacter(e.pos, 0.0f, LIME, BROWN, false, e.animPhase);
} else {
// Сенч-тигр или паук (плавный силуэт)
DrawSphere({ e.pos.x, 0.75f, e.pos.z }, 0.65f, e.type == EnemyType::SENCHE_TIGER ? ORANGE : DARKPURPLE);
DrawSphere({ e.pos.x, 0.85f, e.pos.z - 0.65f }, 0.42f, e.type == EnemyType::SENCHE_TIGER ? GOLD : BLACK);
}
}
// Снаряды (стрелы и огненные шары)
for (const auto& proj : projectiles) {
if (proj.life <= 0.0f) continue;
DrawSphere(proj.pos, proj.isFireball ? 0.28f : 0.09f, proj.isFireball ? ORANGE : BEIGE);
}
// Руки и оружие от первого лица
DrawFirstPersonHands(viewer);
EndMode3D();
}
void DrawHUD() {
int w = GetScreenWidth();
int h = GetScreenHeight();
// Компас и название локации сверху
Biome b = GetBiomeAt(player.pos);
DrawRectangle(w / 2 - 190, 14, 380, 32, Fade(BLACK, 0.65f));
DrawText(GetBiomeName(b).c_str(), w / 2 - 175, 22, 18, GOLD);
// Прицел
DrawCircleLines(w / 2, h / 2, 5, WHITE);
// Полоски Здоровья, Магии и Выносливости в духе TES
DrawRectangle(20, h - 95, 220, 18, Fade(BLACK, 0.7f));
DrawRectangle(22, h - 93, (int)(216 * (player.hp / player.maxHp)), 14, RED);
DrawText(TextFormat("HP: %d/%d", (int)player.hp, (int)player.maxHp), 28, h - 92, 14, WHITE);
DrawRectangle(20, h - 72, 220, 18, Fade(BLACK, 0.7f));
DrawRectangle(22, h - 70, (int)(216 * (player.mp / player.maxMp)), 14, BLUE);
DrawText(TextFormat("MP: %d/%d", (int)player.mp, (int)player.maxMp), 28, h - 69, 14, WHITE);
DrawRectangle(20, h - 49, 220, 18, Fade(BLACK, 0.7f));
DrawRectangle(22, h - 47, (int)(216 * (player.stamina / player.maxStamina)), 14, GREEN);
DrawText(TextFormat("SP: %d/%d", (int)player.stamina, (int)player.maxStamina), 28, h - 46, 14, WHITE);
// Подсказки управления
DrawRectangle(w - 310, h - 105, 290, 85, Fade(BLACK, 0.6f));
DrawText("1: Меч | 2: Лук | 3: Огонь | 4: Лечение", w - 300, h - 98, 14, LIGHTGRAY);
DrawText("E: Говорить / Собрать | F2: Split-Screen", w - 300, h - 76, 14, LIGHTGRAY);
DrawText("I: Инвентарь/Алхимия | K: Навыки | J: Квесты", w - 300, h - 54, 14, GOLD);
// Субтитры
if (subtitleTimer > 0.0f) {
int textW = MeasureText(subtitleText.c_str(), 18);
DrawRectangle(w / 2 - textW / 2 - 16, h - 145, textW + 32, 34, Fade(BLACK, 0.78f));
DrawText(subtitleText.c_str(), w / 2 - textW / 2, h - 137, 18, RAYWHITE);
}
}
void DrawOverlayMenus() {
int w = GetScreenWidth();
int h = GetScreenHeight();
if (currentMode == GameMode::MENU) {
DrawRectangle(0, 0, w, h, { 14, 28, 16, 255 });
DrawText("THE ELDER SCROLLS CHRONICLES: VALENWOOD", w / 2 - 290, h / 2 - 110, 28, GOLD);
DrawText("Хроники Ходячего Города Фалинести", w / 2 - 195, h / 2 - 65, 20, RAYWHITE);
DrawRectangle(w / 2 - 130, h / 2, 260, 48, DARKGREEN);
DrawText("НАЧАТЬ ПРИКЛЮЧЕНИЕ", w / 2 - 112, h / 2 + 15, 18, WHITE);
if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || IsKeyPressed(KEY_ENTER)) {
InitWorld();
currentMode = GameMode::PLAYING;
DisableCursor();
}
return;
}
DrawRectangle(80, 60, w - 160, h - 120, Fade(BLACK, 0.88f));
DrawRectangleLines(80, 60, w - 160, h - 120, GOLD);
if (currentMode == GameMode::DIALOGUE && activeNpcIndex >= 0) {
const auto& npc = npcs[activeNpcIndex];
DrawText(npc.name.c_str(), 110, 90, 26, GOLD);
DrawText(npc.role.c_str(), 110, 122, 18, GREEN);
DrawText(npc.dialogue.c_str(), 110, 170, 20, WHITE);
if (npc.isMerchant) {
DrawText("[1] Купить зелье здоровья (20 золота)", 110, 240, 18, SKYBLUE);
if (IsKeyPressed(KEY_ONE) && player.gold >= 20) {
player.gold -= 20;
AddItem("Зелье здоровья", "potion_hp", 1, 25);
}
}
DrawText("[ESC / SPACE] Завершить разговор", 110, h - 110, 18, LIGHTGRAY);
if (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ESCAPE)) {
currentMode = GameMode::PLAYING;
DisableCursor();
}
} else if (currentMode == GameMode::INVENTORY) {
DrawText(TextFormat("ИНВЕНТАРЬ И АЛХИМИЯ (Золото: %d)", player.gold), 110, 85, 24, GOLD);
int y = 135;
for (size_t i = 0; i < inventory.size(); i++) {
DrawText(TextFormat("[%d] %s x%d", (int)i + 1, inventory[i].name.c_str(), inventory[i].count), 110, y, 18, WHITE);
y += 30;
}
DrawText("[H] Выпить зелье здоровья | [M] Выпить зелье магии", 110, h - 165, 18, GREEN);
DrawText("[C] Алхимия: Сварить зелье из 2 ингредиентов", 110, h - 135, 18, SKYBLUE);
DrawText("[I / ESC] Закрыть", 110, h - 100, 18, LIGHTGRAY);
if (IsKeyPressed(KEY_H)) {
for (auto& it : inventory) if (it.type == "potion_hp" && it.count > 0) { it.count--; player.hp = std::min(player.maxHp, player.hp + 50); break; }
}
if (IsKeyPressed(KEY_M)) {
for (auto& it : inventory) if (it.type == "potion_mp" && it.count > 0) { it.count--; player.mp = std::min(player.maxMp, player.mp + 50); break; }
}
if (IsKeyPressed(KEY_C)) {
for (auto& it : inventory) {
if (it.type == "ingredient" && it.count >= 2) {
it.count -= 2;
AddItem("Зелье здоровья", "potion_hp", 1, 25);
break;
}
}
}
if (IsKeyPressed(KEY_I) || IsKeyPressed(KEY_ESCAPE)) { currentMode = GameMode::PLAYING; DisableCursor(); }
} else if (currentMode == GameMode::SKILLS) {
DrawText(TextFormat("СОЗВЕЗДИЯ НАВЫКОВ (Очков доступно: %d)", player.skillPoints), 110, 85, 24, GOLD);
DrawText(TextFormat("[1] Путь Воина (Ранг %d) — +12 к урону клинка", player.warriorRank), 110, 150, 20, RED);
DrawText(TextFormat("[2] Путь Мага (Ранг %d) — +18 к силе заклинаний и регенерации", player.mageRank), 110, 195, 20, SKYBLUE);
DrawText(TextFormat("[3] Путь Лучника (Ранг %d) — +15 к урону из лука", player.archerRank), 110, 240, 20, GREEN);
DrawText("[K / ESC] Закрыть", 110, h - 100, 18, LIGHTGRAY);
if (player.skillPoints > 0) {
if (IsKeyPressed(KEY_ONE)) { player.warriorRank++; player.skillPoints--; }
if (IsKeyPressed(KEY_TWO)) { player.mageRank++; player.skillPoints--; }
if (IsKeyPressed(KEY_THREE)) { player.archerRank++; player.skillPoints--; }
}
if (IsKeyPressed(KEY_K) || IsKeyPressed(KEY_ESCAPE)) { currentMode = GameMode::PLAYING; DisableCursor(); }
} else if (currentMode == GameMode::JOURNAL) {
DrawText("ЖУРНАЛ ЗАДАНИЙ ВАЛЕНВУДА", 110, 85, 24, GOLD);
int y = 140;
for (const auto& q : quests) {
DrawText((q.title + (q.completed ? " [ВЫПОЛНЕНО]" : " [АКТИВНО]")).c_str(), 110, y, 20, q.completed ? GREEN : GOLD);
DrawText(q.description.c_str(), 125, y + 26, 17, WHITE);
y += 75;
}
DrawText("[J / ESC] Закрыть", 110, h - 100, 18, LIGHTGRAY);
if (IsKeyPressed(KEY_J) || IsKeyPressed(KEY_ESCAPE)) { currentMode = GameMode::PLAYING; DisableCursor(); }
}
}
int main() {
SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_RESIZABLE);
InitWindow(1280, 720, "The Elder Scrolls Chronicles: Valenwood");
SetTargetFPS(60);
RenderTexture2D screen1 = LoadRenderTexture(640, 720);
RenderTexture2D screen2 = LoadRenderTexture(640, 720);
while (!WindowShouldClose()) {
float dt = GetFrameTime();
if (currentMode == GameMode::PLAYING) {
UpdateWorld(dt);
if (IsKeyPressed(KEY_F2)) splitScreenCoop = !splitScreenCoop;
if (IsKeyPressed(KEY_I)) { currentMode = GameMode::INVENTORY; EnableCursor(); }
if (IsKeyPressed(KEY_K)) { currentMode = GameMode::SKILLS; EnableCursor(); }
if (IsKeyPressed(KEY_J)) { currentMode = GameMode::JOURNAL; EnableCursor(); }
}
BeginDrawing();
ClearBackground({ 18, 36, 22, 255 });
if (currentMode != GameMode::MENU) {
if (!splitScreenCoop) {
Render3DScene(player, false);
} else {
// Режим разделённого экрана для локального кооператива на двоих
BeginTextureMode(screen1);
ClearBackground({ 18, 36, 22, 255 });
Render3DScene(player, false);
EndTextureMode();
BeginTextureMode(screen2);
ClearBackground({ 18, 36, 22, 255 });
Render3DScene(player2, true);
EndTextureMode();
DrawTextureRec(screen1.texture, { 0, 0, (float)screen1.texture.width, -(float)screen1.texture.height }, { 0, 0 }, WHITE);
DrawTextureRec(screen2.texture, { 0, 0, (float)screen2.texture.width, -(float)screen2.texture.height }, { 640, 0 }, WHITE);
DrawLine(640, 0, 640, 720, GOLD);
}
DrawHUD();
}
if (currentMode != GameMode::PLAYING) {
DrawOverlayMenus();
}
EndDrawing();
}
if (hasExtCompanion) UnloadModel(extCompanionModel);
UnloadRenderTexture(screen1);
UnloadRenderTexture(screen2);
CloseWindow();
return 0;
}
