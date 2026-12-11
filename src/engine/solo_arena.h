#pragma once

#include <array>
#include <cstdint>

#include "engine/weapon_set.h"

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
constexpr uint32_t kUplinkScenario = 0x60000008;
constexpr int kUplinkDishCount = 3;
constexpr int kUplinkScoreLimit = 10;
constexpr float kUplinkPointTicks = 5.0f * 60.0f;
constexpr uint32_t kTopAgentScenario = 0x10;
constexpr uint32_t kDemolitionScenario = 0x20000040;
constexpr uint32_t kProtectionScenario = 0x20000080;
constexpr uint32_t kGoldenEyeScenario = 0x20000200;
constexpr uint32_t kAssassinationScenario = 0x400;
constexpr int kObjectiveScoreLimit = 10;
constexpr int kAssaultMinutes = 10;
constexpr uint32_t kIndustrialEspionageScenario = 0x20000100;
constexpr int kTopAgentLives = 10;
constexpr uint32_t kKingOfTheHillScenario = 0x40000800;
constexpr uint32_t kTeamKingOfTheHillScenario = 0x60001000;
constexpr int kHillScoreLimit = 10;
constexpr float kHillPointTicks = 5.0f * 60.0f;

constexpr bool is_hill_scenario(uint32_t scenario) {
    return scenario == kKingOfTheHillScenario || scenario == kTeamKingOfTheHillScenario;
}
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

enum class BotPersonality { Collector, Guardian, TeamPlayer, Judge, Berserker, Greedy, Vengeful, Assassin, Count };

struct BotSettings {
    uint32_t skin = kBondSkin;
    uint32_t name_label = 0;
    int health = 100;
    bool enabled = false;
    bool teammate = false;
    int move_speed = 2;
    BotPersonality personality = BotPersonality::TeamPlayer;
    int aggression = 2;
    int accuracy = 2;
    int reaction = 100;
    int recovery = 100;
};

struct Rules {
    uint32_t scenario = kArenaScenario;
    int score_limit = kScoreLimit;
    int duration_minutes = 0;
    int lives = kTopAgentLives;
    int player_health = 100;
    std::array<BotSettings, kMaxBots> bots{{{.enabled = true}, {.teammate = true}, {}, {.teammate = true}}};
    bool professional = false;
    bool location_damage = true;
    bool team_id = true;
    bool fixed_gun_emplacements = false;
    bool explosive_scenery = false;
    bool grapple = true;
    MiniVehicles mini_vehicles = MiniVehicles::Off;
    int weapon_set = 0;
    CustomWeaponSet custom_weapons{};
    SpawnMode spawn_mode = SpawnMode::Random;

    Team player_team = Team::MI6;
    bool friendly_fire = false;

    int bot_count() const;
    bool has_opposing_bot() const;
    bool top_agent() const { return scenario == kTopAgentScenario; }
    bool capture_the_flag() const { return scenario == kCaptureTheFlagScenario; }
    bool uplink_game() const { return scenario == kUplinkScenario; }
    bool assault_game() const { return scenario == kDemolitionScenario || scenario == kProtectionScenario; }
    Team defenders() const { return scenario == kDemolitionScenario ? Team::Phoenix : Team::MI6; }
    bool goldeneye_game() const { return scenario == kGoldenEyeScenario; }
    bool assassination_game() const { return scenario == kAssassinationScenario; }
    bool espionage_game() const { return scenario == kIndustrialEspionageScenario; }
    bool hill_game() const { return is_hill_scenario(scenario); }
    bool team_game() const {
        return scenario == kTeamArenaScenario || scenario == kTeamKingOfTheHillScenario ||
               capture_the_flag() || uplink_game() || espionage_game() || assault_game() || goldeneye_game();
    }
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

enum class FinishReason { Playing, ScoreLimit, TimeLimit, LastStanding, OutOfLives };

struct RoundResult {
    FinishReason reason = FinishReason::Playing;
    int winner = kNoAgent;
    Team team = Team::None;
    bool draw() const { return reason != FinishReason::Playing && winner == kNoAgent && team == Team::None; }
};

struct Round {
    std::array<float, kAgentCount> respawn{};
    std::array<int, kAgentCount> score{};
    std::array<int, kAgentCount> deaths{};
    std::array<int, kAgentCount> captures{};
    std::array<int, kAgentCount> spawn_index{-1, -1, -1, -1, -1};

    int score_limit = kScoreLimit;
    int life_limit = kTopAgentLives;
    int duration_minutes = 0;
    unsigned participants = (1u << kAgentCount) - 1;

    std::array<Team, kAgentCount> teams{Team::None, Team::None, Team::None, Team::None, Team::None};
    std::array<int, 2> team_scores{};
    uint32_t scenario = kArenaScenario;
    std::array<int, kAgentCount> hill_points{};
    std::array<float, kAgentCount> hill_ticks{};
    std::array<float, kAgentCount> uplink_ticks{};
    std::array<float, 2> uplink_team_ticks{};
    std::array<int, kAgentCount> role_points{};
    int assassin = kNoAgent;
    int target = kNoAgent;
    int assault_round = 1;

    bool between_assault_rounds() const { return round_break_ticks_ > 0.0f; }

    bool capture_the_flag() const { return scenario == kCaptureTheFlagScenario; }
    bool uplink_game() const { return scenario == kUplinkScenario; }
    bool assault_game() const { return scenario == kDemolitionScenario || scenario == kProtectionScenario; }
    Team defenders() const { return scenario == kDemolitionScenario ? Team::Phoenix : Team::MI6; }
    bool goldeneye_game() const { return scenario == kGoldenEyeScenario; }
    bool assassination_game() const { return scenario == kAssassinationScenario; }
    bool espionage_game() const { return scenario == kIndustrialEspionageScenario; }
    bool hill_game() const { return is_hill_scenario(scenario); }
    bool team_game() const { return teams[kHuman] != Team::None; }
    bool top_agent() const { return scenario == kTopAgentScenario; }
    bool participates(int slot) const;
    bool opponents(int first, int second) const;
    int standing_score(int slot) const;
    int lives_left(int slot) const;
    bool eliminated(int slot) const { return top_agent() && participates(slot) && lives_left(slot) == 0; }
    int seconds_left() const;
    const RoundResult& result() const { return result_; }
    int winner() const { return result_.winner; }
    Team winning_team() const { return result_.team; }
    bool finished() const { return result_.reason != FinishReason::Playing; }
    void begin(const Rules& rules);
    bool eliminate(int victim, int killer);
    bool capture(int carrier);
    void add_hill_time(unsigned occupants, float ticks);
    void add_uplink_time(const std::array<int, kUplinkDishCount>& holders, float ticks);
    void resolve_assault(Team winner, int actor = kNoAgent);
    void score_strike(Team team, const std::array<int, 2>& carriers);
    unsigned advance(float ticks);

private:
    int leading_agent(int minimum) const;
    void check_score();
    void finish(FinishReason reason, int winner, Team team);

    int choose_role(int exclude, int recently_dead = kNoAgent) const;

    float remaining_ticks_ = 0.0f;
    float round_break_ticks_ = 0.0f;
    RoundResult result_;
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
void kill_agent(int slot, int attacker);

}  // namespace nf::solo_arena
