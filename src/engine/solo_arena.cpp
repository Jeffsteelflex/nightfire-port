#include "engine/solo_arena.h"

#include "engine/arena_assault.h"
#include "engine/arena_bots.h"
#include "engine/arena_goldeneye.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdio>
#include <limits>

#include "engine/anim.h"
#include "engine/arena_espionage.h"
#include "engine/arena_flags.h"
#include "engine/arena_hill.h"
#include "engine/arena_uplink.h"
#include "engine/build.h"
#include "engine/drone.h"
#include "engine/game.h"
#include "engine/gameflow.h"
#include "engine/gunimp.h"
#include "engine/hashtable.h"
#include "engine/hud.h"
#include "engine/mini_vehicle.h"
#include "engine/modules.h"
#include "engine/object.h"
#include "engine/parsemap.h"
#include "engine/pc_text.h"
#include "engine/pickup.h"
#include "engine/player.h"
#include "engine/player_weapon.h"
#include "engine/resetmap.h"
#include "engine/text.h"
#include "engine/turret.h"
#include "engine/txt.h"
#include "engine/vecmath.h"
#include "engine/view.h"
#include "platform/pending.h"

namespace nf::solo_arena {

unsigned Rules::occupied_slots() const {
    unsigned slots = 0;
    for (int slot = 0; slot < kAgentCount; ++slot) {
        if (occupied(slot)) slots |= slot_bit(slot);
    }
    return slots;
}

int Rules::bot_count() const {
    return std::popcount(occupied_slots() & ~kHumanMask);
}

bool Rules::has_opponents(unsigned slots) const {
    slots &= occupied_slots();
    if (!team_game()) return std::popcount(slots) >= 2;
    bool mi6 = false, phoenix = false;
    for (int slot = 0; slot < kAgentCount; ++slot) {
        if ((slots & slot_bit(slot)) == 0) continue;
        mi6 |= roster[slot].team == Team::MI6;
        phoenix |= roster[slot].team == Team::Phoenix;
    }
    return mi6 && phoenix;
}

Team Rules::team_of(int slot) const {
    return team_game() && occupied(slot) ? roster[slot].team : Team::None;
}

const char* team_name(Team team) { return team == Team::MI6 ? "MI6" : "Phoenix"; }

void Round::begin(const Rules& rules, unsigned available_slots) {
    *this = {};
    scenario = rules.scenario;
    score_limit = std::clamp(rules.score_limit, 1, 120);
    duration_minutes = std::clamp(rules.duration_minutes, 0, 60);
    if (assault_game() && duration_minutes == 0) duration_minutes = kAssaultMinutes;
    remaining_ticks_ = float(duration_minutes * 60 * 60);
    life_limit = std::clamp(rules.lives, 1, 120);
    team_game_ = rules.team_game();
    participants = rules.occupied_slots() & available_slots;
    spawn_index.fill(-1);
    teams.fill(Team::None);
    for (int slot = 0; slot < kAgentCount; ++slot) {
        if (!participates(slot)) continue;
        teams[slot] = rules.team_of(slot);
        if (team_game_ && teams[slot] == Team::None) participants &= ~slot_bit(slot);
    }
    const unsigned humans = participants & kHumanMask;
    if (rules.end_top_agent_on_solo_elimination && std::has_single_bit(humans)) {
        solo_elimination_slot_ = std::countr_zero(humans);
    }
    if (assassination_game() && std::popcount(participants) > 1) {
        assassin = choose_role(kNoAgent);
        target = choose_role(assassin);
    }
}

int Round::choose_role(int exclude, int recently_dead) const {
    std::array<int, kAgentCount> eligible{};
    unsigned count = 0;
    for (int slot = 0; slot < kAgentCount; ++slot) {
        if (slot != exclude && slot != recently_dead && participates(slot) && respawn[slot] <= 0.0f) {
            eligible[count++] = slot;
        }
    }
    if (count != 0) return eligible[Rand_Rand(count)];
    for (int slot = 0; slot < kAgentCount; ++slot) {
        if (slot != exclude && participates(slot)) return slot;
    }
    return kNoAgent;
}

bool Round::participates(int slot) const {
    return (participants & slot_bit(slot)) != 0;
}

bool Round::opponents(int first, int second) const {
    return participates(first) && participates(second) && first != second && (!team_game() || teams[first] != teams[second]);
}

int Round::lives_left(int slot) const { return participates(slot) ? std::max(0, life_limit - deaths[slot]) : 0; }

int Round::standing_score(int slot) const {
    if (!participates(slot)) return 0;
    if (top_agent()) return lives_left(slot);
    if (capture_the_flag() || espionage_game() || assault_game() || goldeneye_game()) return captures[slot];
    if (assassination_game()) return role_points[slot];
    if (hill_game()) return hill_points[slot];
    if (uplink_game()) return int(uplink_ticks[slot] / kUplinkPointTicks);
    return score[slot];
}

int Round::seconds_left() const {
    return duration_minutes == 0 ? 0 : int(std::ceil(remaining_ticks_ / 60.0f));
}

int Round::leading_agent(int minimum) const {
    int high = minimum;
    int leader = kNoAgent;
    for (int slot = 0; slot < kAgentCount; ++slot) {
        if (!participates(slot)) continue;
        const int points = standing_score(slot);
        if (points > high) {
            high = points;
            leader = slot;
        } else if (points == high) {
            leader = kNoAgent;
        }
    }
    return leader;
}

void Round::finish(FinishReason reason, int winner, Team team) {
    result_ = {reason, winner, team};
    respawn.fill(0.0f);
}

void Round::check_score() {
    if (top_agent()) {
        unsigned survivors = participants;
        for (int slot = 0; slot < kAgentCount; ++slot) {
            if (eliminated(slot)) survivors &= ~(1u << slot);
        }
        if (std::has_single_bit(survivors) && std::popcount(participants) > 1) {
            finish(FinishReason::LastStanding, std::countr_zero(survivors), Team::None);
        } else if (survivors == 0) {
            finish(FinishReason::OutOfLives, kNoAgent, Team::None);
        } else if (eliminated(solo_elimination_slot_)) {
            // A partida solo termina quando o único humano perde a última vida.
            finish(FinishReason::OutOfLives, leading_agent(0), Team::None);
        }
        return;
    }
    if (team_game()) {
        const int lead = team_scores[0] > team_scores[1] ? 0 : 1;
        if (team_scores[lead] >= score_limit && team_scores[lead] > team_scores[1 - lead]) {
            finish(FinishReason::ScoreLimit, kNoAgent, Team(lead));
        }
        return;
    }
    const int winner = leading_agent(score_limit - 1);
    if (winner != kNoAgent) finish(FinishReason::ScoreLimit, winner, Team::None);
}

bool Round::eliminate(int victim, int killer) {
    if (!participates(victim) || finished() || eliminated(victim) || respawn[victim] > 0.0f) return false;
    ++deaths[victim];
    if (assassination_game()) {
        if (victim == assassin) {
            if (killer == target) role_points[killer] += 3;
            assassin = opponents(killer, victim) ? killer : choose_role(kNoAgent, victim);
            target = choose_role(assassin, victim);
        } else if (victim == target) {
            if (killer == assassin) role_points[killer] += 5;
            target = choose_role(assassin, victim);
        }
    }
    if (participates(killer)) {
        const bool enemy = opponents(killer, victim);
        if (enemy) ++score[killer];
        const int points = enemy ? 1 : -1;
        if (hill_game()) hill_points[killer] += points;
        if (team_game() && !capture_the_flag() && !uplink_game() && !espionage_game() && !assault_game() && !goldeneye_game()) {
            team_scores[int(teams[killer])] += points;
        }
    }
    check_score();
    if (!finished() && !eliminated(victim)) respawn[victim] = kRespawnTicks;
    return true;
}

bool Round::capture(int carrier) {
    if ((!capture_the_flag() && !espionage_game()) || finished() || !participates(carrier) || teams[carrier] == Team::None) return false;
    ++captures[carrier];
    ++team_scores[int(teams[carrier])];
    check_score();
    return true;
}

void Round::add_hill_time(unsigned occupants, float ticks) {
    if (!hill_game() || !(ticks > 0.0f) || finished()) return;
    for (int slot = 0; slot < kAgentCount; ++slot) {
        if ((occupants & participants & (1u << slot)) == 0 || respawn[slot] > 0.0f) continue;
        hill_ticks[slot] += ticks;
        const int points = int(hill_ticks[slot] / kHillPointTicks);
        hill_ticks[slot] -= float(points) * kHillPointTicks;
        hill_points[slot] += points;
        if (team_game()) team_scores[int(teams[slot])] += points;
    }
    check_score();
}

void Round::add_uplink_time(const std::array<int, kUplinkDishCount>& holders, float ticks) {
    if (!uplink_game() || finished() || ticks <= 0.0f) return;
    for (const int slot : holders) {
        if (!participates(slot) || teams[slot] == Team::None) continue;
        uplink_ticks[slot] += ticks;
        uplink_team_ticks[int(teams[slot])] += ticks;
    }
    for (int side = 0; side < int(team_scores.size()); ++side) {
        team_scores[side] = int(uplink_team_ticks[side] / kUplinkPointTicks);
    }
    check_score();
}

void Round::resolve_assault(Team winner, int actor) {
    if (!assault_game() || finished() || between_assault_rounds() || winner == Team::None) return;
    if (participates(actor) && teams[actor] == winner) ++captures[actor];
    ++team_scores[int(winner)];
    check_score();
    if (!finished()) round_break_ticks_ = 120.0f;
}

void Round::score_strike(Team team, const std::array<int, 2>& carriers) {
    if (!goldeneye_game() || finished() || team == Team::None) return;
    for (int i = 0; i < int(carriers.size()); ++i) {
        const int slot = carriers[i];
        if (participates(slot) && teams[slot] == team && (i == 0 || slot != carriers[0])) ++captures[slot];
    }
    ++team_scores[int(team)];
    check_score();
}

unsigned Round::advance(float ticks) {
    if (finished() || ticks <= 0.0f) return 0;
    if (between_assault_rounds()) {
        round_break_ticks_ = std::max(0.0f, round_break_ticks_ - ticks);
        if (round_break_ticks_ > 0.0f) return 0;
        ++assault_round;
        remaining_ticks_ = float(duration_minutes * 60 * 60);
        respawn.fill(0.0f);
        return participants;
    }
    if (duration_minutes != 0) {
        remaining_ticks_ = std::max(0.0f, remaining_ticks_ - ticks);
        if (remaining_ticks_ == 0.0f) {
            if (assault_game()) {
                resolve_assault(defenders());
            } else if (team_game()) {
                const auto team = team_scores[0] == team_scores[1] ? Team::None
                                                                  : (team_scores[0] > team_scores[1] ? Team::Phoenix : Team::MI6);
                finish(FinishReason::TimeLimit, kNoAgent, team);
            } else {
                finish(FinishReason::TimeLimit, leading_agent(std::numeric_limits<int>::min()), Team::None);
            }
            return 0;
        }
    }
    unsigned due = 0;
    for (unsigned i = 0; i < respawn.size(); ++i) {
        if (respawn[i] == 0.0f) continue;
        respawn[i] = std::max(0.0f, respawn[i] - ticks);
        if (respawn[i] == 0.0f) due |= 1u << i;
    }
    return due;
}

namespace {
struct Spawn {
    _VECTOR pos;
    _VECTOR rot;
    uint16_t group;
};

Round match;
Rules match_rules;
constexpr int kMaxSpawnPoints = 64;
constexpr float kMinSpawnDistanceSq = 2.0f;  // MP_GetSpawnPoint
std::array<Spawn, kMaxSpawnPoints> spawn_points;
std::array<Spawn, kMaxHumans> initial_spawns{};
int presented_human = kDefaultHuman;
bool started = false;
int spawn_count;
bool competitive;
std::array<int, kAgentCount> killers;
std::array<obj_tag*, kMaxBots> arena_bots;

bool supports_bot() {
    if (GameState.level_file == kRavine || AINetwork.path_count == 0) return false;
    return std::any_of(AINetwork.paths, AINetwork.paths + AINetwork.path_count, [](const AIPath_tag& path) {
        return (path.flags & 0xd) == 0 && path.node_count != 0;
    });
}

// MP_RegisterSpawnPoint: o ponto de comparação fica 1,6 m acima do chão.
void ground_spawns() {
    int valid = 0;
    for (int i = 0; i < spawn_count; ++i) {
        Spawn spawn = spawn_points[i];
        spawn.pos.y += 0.1f;
        cel_tag* room = build_FindCel(&spawn.pos, glb_world);
        if (room == nullptr || !build_PointOnFloor(room, nullptr, &spawn.pos, 3.0f, nullptr)) continue;
        spawn.pos.y += 1.6f;
        spawn_points[valid++] = spawn;
    }
    spawn_count = valid;
}

int choose_spawn(int slot) {
    std::array<obj_tag*, kAgentCount> players{};
    for (int i = 0; i < kAgentCount; ++i) {
        if (i != slot) players[i] = live_agent(i);
    }
    const Team team = match.teams[slot];
    std::array<int, kMaxSpawnPoints> eligible{};
    uint32_t count = 0;
    float best = -std::numeric_limits<float>::infinity();
    for (int i = 0; i < spawn_count; ++i) {
        const Spawn& spawn = spawn_points[i];
        if (team != Team::None && spawn.group != uint16_t(team)) continue;
        float nearest = std::numeric_limits<float>::infinity();
        float distance = nearest;
        for (int other = 0; other < kAgentCount; ++other) {
            if (players[other] == nullptr) continue;
            const float separation = Vec_SqDist3D(&spawn.pos, &players[other]->pos);
            nearest = std::min(nearest, separation);
            if (match.opponents(slot, other)) distance = std::min(distance, separation);
        }
        if (nearest < kMinSpawnDistanceSq) continue;
        float priority = 0.0f;
        if (distance != std::numeric_limits<float>::infinity()) {
            if (match_rules.spawn_mode == SpawnMode::Near) priority = -distance;
            if (match_rules.spawn_mode == SpawnMode::Far) priority = distance;
        }
        if (priority < best) continue;
        if (priority > best) {
            best = priority;
            count = 0;
        }
        eligible[count++] = i;
    }
    return count != 0 ? eligible[Rand_Rand(count)] : -1;
}

void spawn_bot(int slot) {
    const int index = bot_index(slot);
    const ParticipantConfig& settings = match_rules.roster[slot];
    const int point = choose_spawn(slot);
    if (point < 0) {
        match.respawn[slot] = 60.0f;
        return;
    }
    Spawn spawn = spawn_points[point];
    level_tag params{};
    params.params[0] = settings.skin;
    const auto* skin = static_cast<const ANIMSKIN_tag*>(hashtable_getitem(settings.skin));
    if (skin == nullptr || skin->n_meshes == 0 || skin->meshes[0] == nullptr ||
        skin->skeleton >= kSkeletonSlots || pSkeletons[skin->skeleton] == nullptr) {
        params.params[0] = 0x05000007;  // Bond, pele base incluída por todas as arenas
    }
    params.params[5] = 6;           // Attacker
    params.params[9] = 2;           // Use the pistol stance until the bot's loadout is equipped.
    obj_tag*& arena_bot = arena_bots[index];
    arena_bot = Drone_Create(&spawn.pos, &spawn.rot, &params);
    if (arena_bot == nullptr) {
        match.respawn[slot] = 60.0f;
        return;
    }
    match.spawn_index[slot] = point;
    NDrone2_PostLoad_Init(arena_bot);
    auto* drone = static_cast<Drone_tag*>(arena_bot->data);
    drone->health = drone->max_health = float(settings.health);
    bots::spawn(drone, slot);
}

obj_tag* agent_object(int slot) {
    if (!match.participates(slot)) return nullptr;
    return human_slot(slot) ? glb_players[slot] : arena_bots[bot_index(slot)];
}

void record_death(int victim) {
    const bool eliminated = match.eliminate(victim, killers[victim]);
    if (eliminated) bots::record_death(victim, killers[victim]);
    killers[victim] = kNoAgent;
    if (!eliminated) return;
    obj_tag* agent = agent_object(victim);
    if (match.goldeneye_game()) goldeneye::on_death(victim);
    else if (match.espionage_game()) espionage::drop_disc(victim, agent);
    else if (match.capture_the_flag()) ctf::drop_carried_flag(victim, agent);
    if (victim == local_human()) return;
    char* message = Txt_GetStringFromHeap(0);
    if (message == nullptr) return;
    std::snprintf(message, kStringHeapSize, PcText_Get(PcText::ArenaAgentDied), agent_name(victim));
    Text_AddMsg(int8_t(local_human()), 0, 1, message, 0, 180);
}

bool spawn_player(int slot, const Spawn* fallback = nullptr) {
    const int point = choose_spawn(slot);
    if (point < 0 && fallback == nullptr) return false;
    Spawn spawn = point >= 0 ? spawn_points[point] : *fallback;
    level_tag params{};
    if (Player_Init(int16_t(slot), &spawn.pos, &spawn.rot, &params) == nullptr) return false;
    match.spawn_index[slot] = point;
    initial_spawns[slot] = spawn;
    return true;
}

void respawn_player(int slot) {
    obj_tag* obj = agent_object(slot);
    if (obj == nullptr) {
        if (!spawn_player(slot)) match.respawn[slot] = 60.0f;
        return;
    }
    BLData* player = bloke_of(obj);
    const int point = choose_spawn(slot);
    if (point < 0 && spawn_count != 0) {
        match.respawn[slot] = 60.0f;
        return;
    }
    Spawn spawn = point >= 0 ? spawn_points[point] : initial_spawns[slot];
    match.spawn_index[slot] = point;
    obj->type = 3;
    obj->created = GameState.frame;
    player->armour = 0.0f;
    player->air = 100.0f;
    player->health_shown = float(match_rules.roster[slot].health);
    player->pitch = player->pitch_target = 0.0f;
    player->look_state = 3;
    player->grapple_obj = nullptr;
    player->grapple_wait = 0;
    player->unknown_15c = 0;
    player->move_locked = 0;
    Player_SetHealth(player, float(match_rules.roster[slot].health));
    Player_StandAtNewPosition(obj, &spawn.pos, &spawn.rot, 0);
    AnimScriptAdd(obj, 0x60001d4);
    Player_ResetSoloArenaLoadout(obj);
    HUD_Reset(player);
}
}  // namespace

void configure(const Rules& settings) {
    match_rules = settings;
    match_rules.weapon_set = std::clamp(settings.weapon_set, 0, kCustomPickupSet);
    if (match_rules.weapon_set == kCustomPickupSet) {
        match_rules.custom_weapons = Pickup_ValidateCustomSet(settings.custom_weapons);
    }
}
const Rules& rules() { return match_rules; }

void register_spawn(const _VECTOR& pos, const _VECTOR& rot, uint16_t group) {
    // Arena usa os dois grupos de equipe e os pontos neutros. O grupo 2 é ignorado pelo original.
    if (group == 2 || spawn_count >= kMaxSpawnPoints) return;
    spawn_points[spawn_count++] = {pos, rot, group};
}

int spawn_point_count() { return spawn_count; }
int spawn_group(int index) { return index >= 0 && index < spawn_count ? spawn_points[index].group : -1; }

int local_human() { return presented_human; }

void set_local_human(int slot) {
    if (human_slot(slot)) presented_human = slot;
}

bool session_started() { return started && ResetMap_IsSoloArena(); }
bool active() { return competitive && session_started(); }

int agent_slot(const obj_tag* obj) {
    if (obj == nullptr || !ResetMap_IsSoloArena()) return kNoAgent;
    for (int slot = 0; slot < kAgentCount; ++slot) {
        if (obj == agent_object(slot)) return slot;
    }
    return kNoAgent;
}

bool is_bot(const obj_tag* obj) { return bot_slot(agent_slot(obj)); }

void bot_removed(const obj_tag* obj) {
    const int slot = agent_slot(obj);
    if (!bot_slot(slot)) return;
    if (match.respawn[slot] == 0.0f) record_death(slot);
    arena_bots[bot_index(slot)] = nullptr;
}

obj_tag* live_agent(int slot) {
    if (!ResetMap_IsSoloArena() || !match.participates(slot) || match.eliminated(slot)) return nullptr;
    obj_tag* obj = agent_object(slot);
    if (obj == nullptr || obj->data == nullptr || (obj->life & 1) != 0) return nullptr;
    if (human_slot(slot)) return obj->type == 3 && bloke_of(obj)->health > 0.0f ? obj : nullptr;
    return obj->type == 2 && static_cast<const Drone_tag*>(obj->data)->health > 0.0f ? obj : nullptr;
}

const char* agent_name(int slot) {
    if (valid_slot(slot)) {
        const uint32_t label = match_rules.roster[slot].name_label;
        if (label != 0) {
            if (const char* name = Txt_BindLabel(label, 0)) return name;
        }
    }
    return "Bond";
}

const Round& round() { return match; }
bool finished() { return active() && match.finished(); }
int lethal_attacker(int slot) { return valid_slot(slot) ? killers[slot] : kNoAgent; }

bool can_damage(const obj_tag* victim, const obj_tag* attacker) {
    if (!match.team_game() || match_rules.friendly_fire || victim == attacker) return true;
    const int target = agent_slot(victim);
    const int shooter = agent_slot(attacker);
    return target == kNoAgent || shooter == kNoAgent || match.opponents(shooter, target);
}

void credit_lethal_hit(const obj_tag* victim, const obj_tag* attacker) {
    const int slot = agent_slot(victim);
    if (slot != kNoAgent) killers[slot] = agent_slot(attacker);
}

void kill_agent(int slot, int attacker) {
    obj_tag* obj = live_agent(slot);
    if (obj == nullptr) return;
    killers[slot] = attacker;
    if (human_slot(slot)) {
        Player_SetHealth(bloke_of(obj), 0.0f);
        Player_CheckForDeath(obj, obj->type);
    } else {
        auto* drone = static_cast<Drone_tag*>(obj->data);
        drone->health = 0.0f;
        Drone_SM_SetState(&drone->sm, 0xf2, 0);
        record_death(slot);
    }
}
}  // namespace nf::solo_arena

bool MP_IsAssasin(obj_tag* obj) {
    using namespace nf::solo_arena;
    if (ResetMap_IsSoloArena()) return obj != nullptr && round().assassination_game() && round().assassin != kNoAgent && agent_slot(obj) == round().assassin;
    pending_call("MP_IsAssasin");
    return false;
}

bool MP_IsTarget(obj_tag* obj) {
    using namespace nf::solo_arena;
    if (ResetMap_IsSoloArena()) return obj != nullptr && round().assassination_game() && round().target != kNoAgent && agent_slot(obj) == round().target;
    pending_call("MP_IsTarget");
    return false;
}

uint32_t MP_ObjTeamHasGEObj(obj_tag* obj, uint32_t half) {
    using namespace nf::solo_arena;
    if (ResetMap_IsSoloArena()) {
        const int slot = agent_slot(obj);
        return round().goldeneye_game() && round().participates(slot) && half < 2 &&
               goldeneye::team_holds(round().teams[slot], int(half));
    }
    pending_call("MP_ObjTeamHasGEObj");
    return 0;
}

void MP_ApplyDamage(obj_tag* obj, float damage, obj_tag* from) {
    if (obj == nf::solo_arena::assault::target()) nf::solo_arena::assault::apply_damage(obj, damage, from);
    else pending_call("MP_ApplyDamage");
}

void MP_Init() {
    using namespace nf::solo_arena;
    match = {};
    spawn_count = 0;
    initial_spawns = {};
    started = competitive = false;
    assault::reset();
    goldeneye::reset();
    ctf::reset();
    espionage::reset();
    bots::reset();
    hill::reset();
    uplink::reset();
    killers.fill(kNoAgent);
    arena_bots.fill(nullptr);
    if (!ResetMap_IsSoloArena()) {
        pending_call("MP_Init");
        return;
    }
    if (match_rules.weapon_set == kRandomPickupSet) Pickup_MakeRandomWeaponSet();
}

void MP_Start() {
    using namespace nf::solo_arena;
    if (!ResetMap_IsSoloArena()) {
        pending_call("MP_Start");
        return;
    }
    const unsigned occupied = match_rules.occupied_slots();
    unsigned available = occupied;
    if (match_rules.bot_count() == 0 || !supports_bot() || !match_rules.has_opponents(occupied)) available &= kHumanMask;
    match.begin(match_rules, available);
    const auto original_spawns = spawn_points;
    const int original_count = spawn_count;
    ground_spawns();
    for (int slot = 0; slot < kMaxHumans; ++slot) {
        if (!match.participates(slot)) continue;
        const Team team = match.teams[slot];
        const auto end = original_spawns.begin() + original_count;
        const auto fallback = std::find_if(original_spawns.begin(), end, [team](const Spawn& spawn) {
            return team == Team::None || spawn.group == uint16_t(team);
        });
        if (spawn_player(slot, !started && fallback != end ? &*fallback : nullptr)) {
            started = true;
        } else {
            match.respawn[slot] = 60.0f;
        }
    }
    if (!started) {
        // Compatibilidade com fases que têm apenas o ponto de início de campanha.
        if (match.participates(kDefaultHuman)) {
            Player_Start();
            if (glb_players[kDefaultHuman] != nullptr) {
                started = true;
                initial_spawns[kDefaultHuman] = {g_player_init_call.pos, g_player_init_call.rot, 0};
                match.respawn[kDefaultHuman] = 0.0f;
            }
        }
    }
    competitive = started && spawn_count > 1 && match_rules.has_opponents(match.participants);
    if (!competitive) {
        match.duration_minutes = 0;
        return;
    }
    for (int slot = kFirstBot; slot < kAgentCount; ++slot) {
        if (match.participates(slot)) match.respawn[slot] = FRAME_RATE_MUL;
    }
    if (match.assault_game()) assault::start_round();
    else if (match.goldeneye_game()) goldeneye::start();
    else if (match.espionage_game()) espionage::start();
}

void MP_Update() {
    using namespace nf::solo_arena;
    if (!ResetMap_IsSoloArena()) {
        pending_call("MP_Update");
        return;
    }
    if (!session_started() || GS_IsPaused(-1) || match.finished()) return;
    for (int slot = kFirstBot; slot < kAgentCount; ++slot) {
        const obj_tag* bot = arena_bots[bot_index(slot)];
        if (bot != nullptr && static_cast<const Drone_tag*>(bot->data)->health <= 0.0f && match.respawn[slot] == 0.0f) {
            record_death(slot);
        }
    }
    if (match.assault_game()) assault::update(match, FRAME_RATE_MUL);
    else if (match.goldeneye_game()) goldeneye::update(match, FRAME_RATE_MUL);
    else if (match.capture_the_flag()) ctf::update(match, FRAME_RATE_MUL);
    else if (match.espionage_game()) espionage::update(match, FRAME_RATE_MUL);
    else if (match.hill_game()) hill::update(match, FRAME_RATE_MUL);
    else if (match.uplink_game()) uplink::update(match, FRAME_RATE_MUL);
    const int previous_round = match.assault_round;
    const int defenders_before = match.assault_game() ? match.team_scores[int(match.defenders())] : 0;
    const unsigned due = match.advance(FRAME_RATE_MUL);
    if (match.assault_game() && match.team_scores[int(match.defenders())] > defenders_before) {
        if (char* message = Txt_GetStringFromHeap(0)) {
            std::snprintf(message, kStringHeapSize, PcText_Get(PcText::ArenaTargetDefended), team_name(match.defenders()));
            Text_AddMsg(int8_t(local_human()), 0, 1, message, 0, 180);
        }
    }
    if (match.assault_round != previous_round) {
        for (obj_tag*& bot : arena_bots) {
            if (bot != nullptr) bot->life |= 1;
            bot = nullptr;
        }
        killers.fill(kNoAgent);
        bots::reset();
        Control_DeleteAllObjectsOfType(5);
        for (obj_tag* obj = DynamicObjList.next; obj != nullptr; obj = obj->next) {
            if (obj->type != kPickupObjectType) continue;
            auto* pickup = pickup_of(obj);
            if (pickup->lifetime != 0) obj->life |= 1;
            else if (pickup->state == kPickupRespawning) {
                pickup->state = kPickupResting;
                obj->flags &= ~0x10u;
            }
        }
        for (int slot = 0; slot < kMaxHumans; ++slot) {
            if (obj_tag* human = agent_object(slot)) {
                Car_PlayerHasDied(human);
                GunImp_PlayerHasDied(human);
                GT_PlayerHasDied(human);
            }
        }
        assault::start_round();
    }
    for (int slot = 0; slot < kAgentCount; ++slot) {
        if ((due & slot_bit(slot)) == 0) continue;
        if (human_slot(slot)) {
            respawn_player(slot);
            continue;
        }
        obj_tag*& bot = arena_bots[bot_index(slot)];
        if (bot != nullptr) {
            bot->life |= 1;
            bot = nullptr;
        }
        spawn_bot(slot);
    }
}

void MP_PlayerKilled(obj_tag* obj) {
    using namespace nf::solo_arena;
    if (!ResetMap_IsSoloArena()) {
        pending_call("MP_PlayerKilled");
        return;
    }
    const int slot = agent_slot(obj);
    if (human_slot(slot)) record_death(slot);
}

// [decomp] 0x00189730 MP_GetPlayerScore (Arena)
char* MP_GetPlayerScore(uint16_t player) {
    using namespace nf::solo_arena;
    if (!ResetMap_IsSoloArena()) {
        pending_call("MP_GetPlayerScore");
        return nullptr;
    }
    if (!human_slot(player) || !round().participates(player)) return nullptr;
    char* numbers = Txt_GetStringFromHeap(0);
    if (numbers != nullptr) {
        const Round& match = round();
        if ((match.hill_game() && !match.team_game()) || match.assassination_game()) {
            std::snprintf(numbers, kStringHeapSize, "%d\n%d\n%d", match.standing_score(player),
                          match.score[player], match.deaths[player]);
        } else {
            const char* format = match.team_game() ? "%d\n%d" : "\n%d\n%d";
            std::snprintf(numbers, kStringHeapSize, format, match.score[player], match.deaths[player]);
        }
    }
    return numbers;
}

// [decomp] 0x0018b338 MP_GetTeamScore (Team Arena)
char* MP_GetTeamScore(uint16_t team) {
    using namespace nf::solo_arena;
    if (!ResetMap_IsSoloArena()) {
        pending_call("MP_GetTeamScore");
        return nullptr;
    }
    if (!round().team_game() || team >= round().team_scores.size()) return nullptr;
    char* numbers = Txt_GetStringFromHeap(0);
    if (numbers != nullptr) {
        std::snprintf(numbers, kStringHeapSize, "%d - %d", round().team_scores[team], round().team_scores[1 - team]);
    }
    return numbers;
}

// [decomp] 0x00189840 MP_GetRadarObjects (Arena)
uint32_t MP_GetRadarObjects(obj_tag* observer, RADAROBJ** list) {
    using namespace nf::solo_arena;
    *list = nullptr;
    if (!ResetMap_IsSoloArena()) {
        pending_call("MP_GetRadarObjects");
        return 0;
    }
    if (observer == nullptr) return 0;
    static std::array<RADAROBJ, kAgentCount - 1 + kUplinkDishCount> contacts{};
    uint32_t count = 0;
    for (int slot = 0; slot < kAgentCount; ++slot) {
        const obj_tag* agent = live_agent(slot);
        if (agent == nullptr || agent == observer) continue;
        const auto& row = agent->matrix.m[3];
        RADAROBJ& contact = contacts[count++];
        contact.pos = {row[0], row[1], row[2], row[3]};
        contact.icon = 0;
        switch (round().teams[slot]) {
            case Team::Phoenix: contact.colour = 0xd22d35ff; break;
            case Team::MI6: contact.colour = 0x2d61d2ff; break;
            case Team::None: contact.colour = 0x7f7f7fff; break;
        }
    }
    if (rules().capture_the_flag()) {
        constexpr uint16_t flag_icon = 1;
        for (Team team : {Team::Phoenix, Team::MI6}) {
            if (const obj_tag* flag = ctf::flag_object(team)) {
                contacts[count++] = {flag->pos, team == Team::Phoenix ? 0xd22d35ffu : 0x2d61d2ffu, flag_icon};
            }
        }
    }
    if (rules().assault_game() && assault::target() != nullptr) {
        contacts[count++] = {assault::target()->sphere, uplink::colour(round().defenders()), 3};
    }
    if (rules().goldeneye_game()) {
        for (int half = 0; half < 2; ++half) {
            const obj_tag* key = goldeneye::key_object(half);
            const int holder = goldeneye::carrier(half);
            if (key != nullptr && (holder == kNoAgent || holder != agent_slot(observer))) {
                const Team team = holder == kNoAgent ? Team::None : round().teams[holder];
                contacts[count++] = {key->pos, uplink::colour(team), uint16_t(4 + half)};
            }
        }
    }
    if (rules().espionage_game()) {
        constexpr uint16_t disc_icon = 6;
        constexpr uint16_t terminal_icon = 7;
        if (const obj_tag* disc = espionage::disc_object(); disc != nullptr && espionage::carrier() != agent_slot(observer)) {
            contacts[count++] = {disc->pos, 0x7f7f7fffu, disc_icon};
        }
        for (Team team : {Team::Phoenix, Team::MI6}) {
            if (const obj_tag* terminal = espionage::terminal_object(team)) {
                contacts[count++] = {terminal->pos, uplink::colour(team), terminal_icon};
            }
        }
    }
    if (rules().uplink_game()) {
        constexpr uint16_t dish_icon = 2;
        for (int index = 0; index < kUplinkDishCount; ++index) {
            if (const obj_tag* dish = uplink::dish_object(index)) {
                contacts[count++] = {dish->sphere, uplink::colour(uplink::owner(index)), dish_icon};
            }
        }
    }
    if (const obj_tag* zone = hill::marker(); rules().hill_game() && zone != nullptr) {
        constexpr uint16_t hill_icon = 3;
        contacts[count++] = {zone->pos, 0xe5bc65ffu, hill_icon};
    }
    *list = contacts.data();
    return count;
}
