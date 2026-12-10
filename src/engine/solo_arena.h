#pragma once

#include <array>
#include <cstdint>

struct obj_tag;

namespace nf::solo_arena {

constexpr int kHuman = 0;
constexpr int kOpponent = 1;
constexpr int kScoreLimit = 3;
constexpr float kRespawnTicks = 180.0f;

struct Round {
    std::array<float, 2> respawn{};
    std::array<int, 2> score{};

    bool finished() const { return score[kHuman] >= kScoreLimit || score[kOpponent] >= kScoreLimit; }
    bool eliminate(int victim, bool credited);
    unsigned advance(float ticks);
};

bool is_opponent(int index);
bool active();
bool has_armed_opponent();
bool is_bot(const obj_tag* obj);
void bot_removed(const obj_tag* obj);
const obj_tag* opponent();
float opponent_health();
const Round& round();
bool finished();
void credit_lethal_hit(const obj_tag* victim, const obj_tag* attacker);

}  // namespace nf::solo_arena
