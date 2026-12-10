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
    int score = 0;

    bool finished() const { return score >= kScoreLimit; }
    void eliminate(int victim, bool credited);
    unsigned advance(float ticks);
};

bool is_opponent(int index);
const obj_tag* opponent();
const Round& round();
bool finished();
void credit_lethal_hit(const obj_tag* victim, const obj_tag* attacker);

}  // namespace nf::solo_arena
