#pragma once
#include <algorithm>
#include <cstdint>
namespace chronicle::rpg {
struct Progression {
    int level = 1;
    std::int64_t xp = 0;
    int skillPoints = 1;
    int grant(int amount) {
        if (amount <= 0) return 0;
        xp += amount;
        int gained = 0;
        while (xp >= static_cast<std::int64_t>(level)*100) {
            xp -= static_cast<std::int64_t>(level)*100;
            ++level; ++skillPoints; ++gained;
        }
        return gained;
    }
};
struct Objective {
    int progress = 0;
    int target = 1;
    bool completed = false;
    bool advance(int amount = 1) {
        if (completed || amount <= 0 || target <= 0) return false;
        progress += std::min(amount, std::max(0, target-progress));
        completed = progress >= target;
        return completed;
    }
};
}
