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
constexpr uint32_t kTeamArenaScenario = 0x20000002;
constexpr uint32_t kCaptureTheFlagScenario = 0x20000004;
constexpr uint32_t kBondSkin = 0x05000089;
constexpr int kScoreLimit = 3;
constexpr float kRespawnTicks = 180.0f;
constexpr uint32_t kRavine = 0x0700004b;

enum class Team : uint16_t { Phoenix, MI6, None };
constexpr Team opposing_team(Team team) { return team == Team::MI6 ? Team::Phoenix : Team::MI6; }
const char* team_name(Team team);

enum class SpawnMode { Near, Far, Random };
constexpr int kSpawnModeCount = 3;

enum class MiniVehicles { Off, Tanks, Helicopters, Random };
constexpr int kMiniVehicleModeCount = 4;

struct BotSettings {
    uint32_t skin = kBondSkin;
    uint32_t name_label = 0;
    int health = 100;
    bool enabled = false;
    bool teammate = false;
};

struct Rules {
    uint32_t scenario = kArenaScenario;
    int score_limit = kScoreLimit;
    int player_health = 100;
    std::array<BotSettings, kMaxBots> bots{{{.enabled = true}, {.teammate = true}, {}, {.teammate = true}}};
    bool professional = false;
    bool location_damage = true;
    bool fixed_gun_emplacements = false;
    bool explosive_scenery = false;
    bool grapple = true;
    MiniVehicles mini_vehicles = MiniVehicles::Off;
    int weapon_set = 0;
    SpawnMode spawn_mode = SpawnMode::Random;

    Team player_team = Team::MI6;
    bool friendly_fire = false;

    int bot_count() const;
    bool has_opposing_bot() const;
    bool capture_the_flag() const { return scenario == kCaptureTheFlagScenario; }
    bool team_game() const { return scenario == kTeamArenaScenario || capture_the_flag(); }
    Team team_of(int slot) const;
};

struct Launch {
    uint32_t level = 0;
    Rules rules;
};

void configure(const Rules& rules);
const Rules& rules();
void register_spawn(const _VECTOR& pos, const _VECTOR& rot, uint16_t group);
int spawn_point_count();
int spawn_group(int index);

struct Round {
    std::array<float, kAgentCount> respawn{};
    std::array<int, kAgentCount> score{};
    std::array<int, kAgentCount> deaths{};
    std::array<int, kAgentCount> spawn_index{-1, -1, -1, -1, -1};

    int score_limit = kScoreLimit;

    std::array<Team, kAgentCount> teams{Team::None, Team::None, Team::None, Team::None, Team::None};
    std::array<int, 2> team_scores{};
    bool capture_the_flag = false;

    bool team_game() const { return teams[kHuman] != Team::None; }
    bool opponents(int first, int second) const;
    int winner() const;
    Team winning_team() const;
    bool finished() const { return team_game() ? winning_team() != Team::None : winner() != kNoAgent; }
    bool eliminate(int victim, int killer);
    bool capture(int carrier);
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
bool can_damage(const obj_tag* victim, const obj_tag* attacker);
void credit_lethal_hit(const obj_tag* victim, const obj_tag* attacker);

}  // namespace nf::solo_arena
