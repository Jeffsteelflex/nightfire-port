#include "engine/solo_arena.h"

#include <algorithm>
#include <cstdio>
#include <limits>

#include "engine/anim.h"
#include "engine/build.h"
#include "engine/drone.h"
#include "engine/game.h"
#include "engine/gameflow.h"
#include "engine/hashtable.h"
#include "engine/hud.h"
#include "engine/modules.h"
#include "engine/object.h"
#include "engine/parsemap.h"
#include "engine/pc_text.h"
#include "engine/pickup.h"
#include "engine/player.h"
#include "engine/player_weapon.h"
#include "engine/resetmap.h"
#include "engine/text.h"
#include "engine/txt.h"
#include "engine/vecmath.h"
#include "engine/view.h"
#include "platform/pending.h"

namespace nf::solo_arena {

int Rules::bot_count() const {
    return int(std::count_if(bots.begin(), bots.end(), [](const BotSettings& bot) { return bot.enabled; }));
}

int Round::winner() const {
    const auto winner = std::find_if(score.begin(), score.end(), [&](int value) { return value >= score_limit; });
    return winner != score.end() ? int(winner - score.begin()) : kNoAgent;
}

bool Round::eliminate(int victim, int killer) {
    if (unsigned(victim) >= kAgentCount || finished() || respawn[victim] > 0.0f) return false;
    ++deaths[victim];
    if (killer != victim && unsigned(killer) < kAgentCount) ++score[killer];
    if (finished()) {
        respawn.fill(0.0f);
    } else {
        respawn[victim] = kRespawnTicks;
    }
    return true;
}

unsigned Round::advance(float ticks) {
    if (finished() || ticks <= 0.0f) return 0;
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
};

Round match;
Rules match_rules;
constexpr int kMaxSpawnPoints = 64;
constexpr float kMinSpawnDistanceSq = 2.0f;  // MP_GetSpawnPoint
std::array<Spawn, kMaxSpawnPoints> spawn_points;
int spawn_count;
bool bot_enabled;
std::array<int, kAgentCount> killers;
std::array<obj_tag*, kMaxBots> arena_bots;

bool supports_bot() {
    if (match_rules.bot_count() == 0 || GameState.level_file == kRavine) return false;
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
    std::array<obj_tag*, kAgentCount> opponents{};
    for (int i = 0; i < kAgentCount; ++i) {
        if (i != slot) opponents[i] = live_agent(i);
    }
    std::array<int, kMaxSpawnPoints> eligible{};
    uint32_t count = 0;
    float best = -std::numeric_limits<float>::infinity();
    for (int i = 0; i < spawn_count; ++i) {
        float distance = std::numeric_limits<float>::infinity();
        for (const obj_tag* other : opponents) {
            if (other != nullptr) distance = std::min(distance, Vec_SqDist3D(&spawn_points[i].pos, &other->pos));
        }
        if (distance < kMinSpawnDistanceSq) continue;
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
    const int index = slot - kFirstBot;
    const BotSettings& settings = match_rules.bots[index];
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
    params.params[9] = 2;           // Pistola do bot (Wolfram PP7)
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
}

void record_death(int victim) {
    const bool eliminated = match.eliminate(victim, killers[victim]);
    killers[victim] = kNoAgent;
    if (!eliminated || victim == kHuman) return;
    char* message = Txt_GetStringFromHeap(0);
    if (message == nullptr) return;
    std::snprintf(message, kStringHeapSize, PcText_Get(PcText::ArenaAgentDied), agent_name(victim));
    Text_AddMsg(kHuman, 0, 1, message, 0, 180);
}

void respawn_player() {
    obj_tag* obj = glb_players[kHuman];
    BLData* player = bloke_of(obj);
    const int point = choose_spawn(kHuman);
    if (point < 0 && spawn_count != 0) {
        match.respawn[kHuman] = 60.0f;
        return;
    }
    Spawn spawn = point >= 0 ? spawn_points[point] : Spawn{g_player_init_call.pos, g_player_init_call.rot};
    match.spawn_index[kHuman] = point;
    obj->type = 3;
    obj->created = GameState.frame;
    player->armour = 0.0f;
    player->air = 100.0f;
    player->health_shown = float(match_rules.player_health);
    player->pitch = player->pitch_target = 0.0f;
    player->look_state = 3;
    player->grapple_obj = nullptr;
    player->grapple_wait = 0;
    player->unknown_15c = 0;
    player->move_locked = 0;
    Player_SetHealth(player, float(match_rules.player_health));
    Player_StandAtNewPosition(obj, &spawn.pos, &spawn.rot, 0);
    AnimScriptAdd(obj, 0x60001d4);
    Player_ResetSoloArenaLoadout(obj);
    HUD_Reset(player);
}
}  // namespace

void configure(const Rules& settings) {
    match_rules = settings;
    match_rules.weapon_set = std::clamp(settings.weapon_set, 0, kPickupSets - 1);
}
const Rules& rules() { return match_rules; }

void register_spawn(const _VECTOR& pos, const _VECTOR& rot, uint16_t group) {
    // Arena usa os dois grupos de equipe e os pontos neutros. O grupo 2 é ignorado pelo original.
    if (group == 2 || spawn_count >= kMaxSpawnPoints) return;
    spawn_points[spawn_count++] = {pos, rot};
}

int spawn_point_count() { return spawn_count; }

bool active() { return bot_enabled && ResetMap_IsSoloArena(); }

int agent_slot(const obj_tag* obj) {
    if (obj == nullptr || !ResetMap_IsSoloArena()) return kNoAgent;
    if (obj == glb_players[kHuman]) return kHuman;
    const auto slot = std::find(arena_bots.begin(), arena_bots.end(), obj);
    return slot != arena_bots.end() ? int(slot - arena_bots.begin()) + kFirstBot : kNoAgent;
}

bool is_bot(const obj_tag* obj) { return agent_slot(obj) >= kFirstBot; }

void bot_removed(const obj_tag* obj) {
    const int slot = agent_slot(obj);
    if (slot < kFirstBot) return;
    arena_bots[slot - kFirstBot] = nullptr;
    if (match.respawn[slot] == 0.0f) record_death(slot);
}

obj_tag* live_agent(int slot) {
    if (unsigned(slot) >= kAgentCount || !ResetMap_IsSoloArena()) return nullptr;
    obj_tag* obj = slot == kHuman ? glb_players[kHuman] : arena_bots[slot - kFirstBot];
    if (obj == nullptr || (obj->life & 1) != 0) return nullptr;
    if (slot == kHuman) return obj->type == 3 && bloke_of(obj)->health > 0.0f ? obj : nullptr;
    return obj->type == 2 && static_cast<const Drone_tag*>(obj->data)->health > 0.0f ? obj : nullptr;
}

const char* agent_name(int slot) {
    if (slot >= kFirstBot && slot < kAgentCount) {
        const uint32_t label = match_rules.bots[slot - kFirstBot].name_label;
        if (label != 0) {
            if (const char* name = Txt_BindLabel(label, 0)) return name;
        }
    }
    return "Bond";
}

const Round& round() { return match; }
bool finished() { return active() && match.finished(); }

void credit_lethal_hit(const obj_tag* victim, const obj_tag* attacker) {
    const int slot = agent_slot(victim);
    if (slot != kNoAgent) killers[slot] = agent_slot(attacker);
}
}  // namespace nf::solo_arena

void MP_Init() {
    using namespace nf::solo_arena;
    match = {};
    spawn_count = 0;
    match.score_limit = match_rules.score_limit;
    bot_enabled = false;
    killers.fill(kNoAgent);
    arena_bots.fill(nullptr);
    if (!ResetMap_IsSoloArena()) {
        pending_call("MP_Init");
    } else if (match_rules.weapon_set == kRandomPickupSet) {
        Pickup_MakeRandomWeaponSet();
    }
}

void MP_Start() {
    using namespace nf::solo_arena;
    if (!ResetMap_IsSoloArena()) {
        pending_call("MP_Start");
        return;
    }
    const bool have_marker = spawn_count != 0;
    const Spawn fallback = have_marker ? spawn_points.front() : Spawn{};
    ground_spawns();
    const int point = choose_spawn(kHuman);
    if (!have_marker) {
        Player_Start();
        return;
    }
    level_tag params{};
    Spawn spawn = point >= 0 ? spawn_points[point] : fallback;
    if (Player_Init(kHuman, &spawn.pos, &spawn.rot, &params) == nullptr) return;
    match.spawn_index[kHuman] = point;
    bot_enabled = spawn_count > 1 && supports_bot();
    if (bot_enabled) {
        for (int i = 0; i < kMaxBots; ++i) {
            if (match_rules.bots[i].enabled) match.respawn[i + kFirstBot] = FRAME_RATE_MUL;
        }
    }
}

void MP_Update() {
    using namespace nf::solo_arena;
    if (!ResetMap_IsSoloArena()) {
        pending_call("MP_Update");
        return;
    }
    if (glb_players[kHuman] == nullptr || GS_IsPaused(-1)) return;
    for (int slot = kFirstBot; slot < kAgentCount; ++slot) {
        const obj_tag* bot = arena_bots[slot - kFirstBot];
        if (bot != nullptr && static_cast<const Drone_tag*>(bot->data)->health <= 0.0f && match.respawn[slot] == 0.0f) {
            record_death(slot);
        }
    }
    const unsigned due = match.advance(FRAME_RATE_MUL);
    if ((due & (1u << kHuman)) != 0) respawn_player();
    for (int slot = kFirstBot; slot < kAgentCount; ++slot) {
        if ((due & (1u << slot)) == 0) continue;
        obj_tag*& bot = arena_bots[slot - kFirstBot];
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
    if (obj != nullptr && obj == glb_players[kHuman]) record_death(kHuman);
}

// [decomp] 0x00189730 MP_GetPlayerScore (Arena)
char* MP_GetPlayerScore(uint16_t player) {
    using namespace nf::solo_arena;
    if (!ResetMap_IsSoloArena()) {
        pending_call("MP_GetPlayerScore");
        return nullptr;
    }
    if (player != kHuman) return nullptr;
    char* numbers = Txt_GetStringFromHeap(0);
    if (numbers != nullptr) {
        std::snprintf(numbers, kStringHeapSize, "\n%d\n%d", round().score[player], round().deaths[player]);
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
    static std::array<RADAROBJ, kMaxBots> contacts{};
    uint32_t count = 0;
    for (int slot = kFirstBot; slot < kAgentCount; ++slot) {
        const obj_tag* bot = live_agent(slot);
        if (bot == nullptr || bot == observer) continue;
        const auto& row = bot->matrix.m[3];
        RADAROBJ& contact = contacts[count++];
        contact.pos = {row[0], row[1], row[2], row[3]};
        contact.colour = 0x7f7f7fff;  // Arena: ponto cinza, ícone 0
    }
    *list = contacts.data();
    return count;
}
