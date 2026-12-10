#pragma once

#include <array>
#include <cstdint>

struct obj_tag;

namespace nf::solo_arena {

constexpr int kHuman = 0;
constexpr int kOpponent = 1;
constexpr int kScoreLimit = 3;
constexpr float kRespawnTicks = 180.0f;
constexpr uint32_t kRavine = 0x0700004b;

struct Rules {
    int score_limit = kScoreLimit;
    int player_health = 100;
    int bot_health = 100;
    bool bot = true;
    bool professional = false;
    bool location_damage = true;
    int weapon_set = 0;
};

struct Launch {
    uint32_t level = 0;
    Rules rules;
};

void configure(const Rules& rules);
const Rules& rules();

struct Round {
    std::array<float, 2> respawn{};
    std::array<int, 2> score{};

    int score_limit = kScoreLimit;

    bool finished() const { return score[kHuman] >= score_limit || score[kOpponent] >= score_limit; }
    bool eliminate(int victim, bool credited);
    unsigned advance(float ticks);
};

bool active();
bool is_bot(const obj_tag* obj);
void bot_removed(const obj_tag* obj);
const obj_tag* opponent();
float opponent_health();
const Round& round();
bool finished();
void credit_lethal_hit(const obj_tag* victim, const obj_tag* attacker);

}  // namespace nf::solo_arena
