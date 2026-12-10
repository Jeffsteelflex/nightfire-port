#pragma once

#include <array>
#include <cstdint>

struct obj_tag;
struct _VECTOR;

namespace nf::solo_arena {

constexpr int kHuman = 0;
constexpr int kFirstBot = 1;
constexpr int kMaxBots = 4;
constexpr int kAgentCount = kMaxBots + 1;
constexpr int kNoAgent = -1;
constexpr uint32_t kArenaScenario = 1;
constexpr uint32_t kBondSkin = 0x05000089;
constexpr int kScoreLimit = 3;
constexpr float kRespawnTicks = 180.0f;
constexpr uint32_t kRavine = 0x0700004b;

enum class SpawnMode { Near, Far, Random };
constexpr int kSpawnModeCount = 3;

struct BotSettings {
    uint32_t skin = kBondSkin;
    uint32_t name_label = 0;
    int health = 100;
    bool enabled = false;
};

struct Rules {
    uint32_t scenario = kArenaScenario;
    int score_limit = kScoreLimit;
    int player_health = 100;
    std::array<BotSettings, kMaxBots> bots{{{.enabled = true}, {}, {}, {}}};
    bool professional = false;
    bool location_damage = true;
    bool grapple = true;
    int weapon_set = 0;
    SpawnMode spawn_mode = SpawnMode::Random;

    int bot_count() const;
};

struct Launch {
    uint32_t level = 0;
    Rules rules;
};

void configure(const Rules& rules);
const Rules& rules();
void register_spawn(const _VECTOR& pos, const _VECTOR& rot, uint16_t group);
int spawn_point_count();

struct Round {
    std::array<float, kAgentCount> respawn{};
    std::array<int, kAgentCount> score{};
    std::array<int, kAgentCount> deaths{};
    std::array<int, kAgentCount> spawn_index{-1, -1, -1, -1, -1};

    int score_limit = kScoreLimit;

    int winner() const;
    bool finished() const { return winner() != kNoAgent; }
    bool eliminate(int victim, int killer);
    unsigned advance(float ticks);
};

bool active();
bool is_bot(const obj_tag* obj);
void bot_removed(const obj_tag* obj);
int agent_slot(const obj_tag* obj);
obj_tag* live_agent(int slot);
const char* agent_name(int slot);
const Round& round();
bool finished();
void credit_lethal_hit(const obj_tag* victim, const obj_tag* attacker);

}  // namespace nf::solo_arena
