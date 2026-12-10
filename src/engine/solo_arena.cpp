#include "engine/solo_arena.h"

#include <algorithm>
#include <cstdio>
#include <limits>

#include "engine/anim.h"
#include "engine/build.h"
#include "engine/drone.h"
#include "engine/game.h"
#include "engine/gameflow.h"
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

bool Round::eliminate(int victim, bool credited) {
    if (victim < kHuman || victim > kOpponent || finished() || respawn[victim] > 0.0f) return false;
    ++deaths[victim];
    if (credited) ++score[1 - victim];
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
std::array<bool, 2> credited;
obj_tag* arena_bot;

bool supports_bot() {
    if (!match_rules.bot || GameState.level_file == kRavine) return false;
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

int choose_spawn(const obj_tag* other) {
    std::array<int, kMaxSpawnPoints> eligible{};
    uint32_t count = 0;
    float best = -std::numeric_limits<float>::infinity();
    for (int i = 0; i < spawn_count; ++i) {
        float priority = 0.0f;
        if (other != nullptr) {
            const float distance = Vec_SqDist3D(&spawn_points[i].pos, &other->pos);
            if (distance < kMinSpawnDistanceSq) continue;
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

void spawn_bot() {
    obj_tag* player = glb_players[kHuman];
    const int point = choose_spawn(player->type == 3 ? player : nullptr);
    if (point < 0) {
        match.respawn[kOpponent] = 60.0f;
        return;
    }
    Spawn spawn = spawn_points[point];
    level_tag params{};
    params.params[0] = 0x05000007;  // Bond
    params.params[5] = 6;           // Attacker
    params.params[9] = 2;           // Pistola do bot (Wolfram PP7)
    arena_bot = Drone_Create(&spawn.pos, &spawn.rot, &params);
    if (arena_bot == nullptr) {
        match.respawn[kOpponent] = 60.0f;
        return;
    }
    match.spawn_index[kOpponent] = point;
    NDrone2_PostLoad_Init(arena_bot);
    auto* drone = static_cast<Drone_tag*>(arena_bot->data);
    drone->health = drone->max_health = float(match_rules.bot_health);
}

void record_death(int victim) {
    const bool eliminated = match.eliminate(victim, credited[victim]);
    credited[victim] = false;
    if (eliminated && victim == kOpponent) {
        char* message = Txt_GetStringFromHeap(0);
        std::snprintf(message, kStringHeapSize, "%s", PcText_Get(PcText::ArenaBondDied));
        Text_AddMsg(kHuman, 0, 1, message, 0, 180);
    }
}

void respawn_player() {
    obj_tag* obj = glb_players[kHuman];
    BLData* player = bloke_of(obj);
    const obj_tag* other = opponent_health() > 0.0f ? arena_bot : nullptr;
    const int point = choose_spawn(other);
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
bool is_bot(const obj_tag* obj) { return obj != nullptr && active() && obj == arena_bot; }

void bot_removed(const obj_tag* obj) {
    if (!is_bot(obj)) return;
    arena_bot = nullptr;
    if (match.respawn[kOpponent] == 0.0f) record_death(kOpponent);
}

const obj_tag* opponent() { return active() ? arena_bot : nullptr; }

float opponent_health() {
    const obj_tag* obj = opponent();
    if (obj == nullptr) return 0.0f;
    return static_cast<const Drone_tag*>(obj->data)->health;
}

const Round& round() { return match; }
bool finished() { return active() && match.finished(); }

void credit_lethal_hit(const obj_tag* victim, const obj_tag* attacker) {
    if (!active() || victim == nullptr || attacker == nullptr) return;
    if (victim == opponent() && attacker == glb_players[kHuman]) credited[kOpponent] = true;
    if (victim == glb_players[kHuman] && attacker == opponent()) credited[kHuman] = true;
}
}  // namespace nf::solo_arena

void MP_Init() {
    using namespace nf::solo_arena;
    match = {};
    spawn_count = 0;
    match.score_limit = match_rules.score_limit;
    bot_enabled = false;
    credited = {};
    arena_bot = nullptr;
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
    const int point = choose_spawn(nullptr);
    if (!have_marker) {
        Player_Start();
        return;
    }
    level_tag params{};
    Spawn spawn = point >= 0 ? spawn_points[point] : fallback;
    if (Player_Init(kHuman, &spawn.pos, &spawn.rot, &params) == nullptr) return;
    match.spawn_index[kHuman] = point;
    bot_enabled = spawn_count > 1 && supports_bot();
    if (bot_enabled) match.respawn[kOpponent] = FRAME_RATE_MUL;
}

void MP_Update() {
    using namespace nf::solo_arena;
    if (!ResetMap_IsSoloArena()) {
        pending_call("MP_Update");
        return;
    }
    if (glb_players[kHuman] == nullptr || GS_IsPaused(-1)) return;
    if (arena_bot != nullptr && opponent_health() <= 0.0f && match.respawn[kOpponent] == 0.0f) {
        record_death(kOpponent);
    }
    const unsigned due = match.advance(FRAME_RATE_MUL);
    if ((due & (1u << kHuman)) != 0) respawn_player();
    if ((due & (1u << kOpponent)) != 0) {
        if (arena_bot != nullptr) {
            arena_bot->life |= 1;
            arena_bot = nullptr;
        }
        spawn_bot();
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
    const obj_tag* bot = opponent();
    if (observer == nullptr || bot == nullptr || observer == bot || (bot->life & 1) != 0 ||
        opponent_health() <= 0.0f) {
        return 0;
    }
    static RADAROBJ contact{};
    contact.pos = {bot->matrix.m[3][0], bot->matrix.m[3][1], bot->matrix.m[3][2], bot->matrix.m[3][3]};
    contact.colour = 0x7f7f7fff;  // Arena: ponto cinza, ícone 0
    *list = &contact;
    return 1;
}
