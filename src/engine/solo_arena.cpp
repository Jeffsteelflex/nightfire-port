#include "engine/solo_arena.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>

#include "engine/anim.h"
#include "engine/build.h"
#include "engine/collide.h"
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
#include "platform/pending.h"

namespace nf::solo_arena {

bool Round::eliminate(int victim, bool credited) {
    if (victim < kHuman || victim > kOpponent || finished() || respawn[victim] > 0.0f) return false;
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
std::array<Spawn, 2> spawns;
bool bot_enabled;
std::array<bool, 2> credited;
obj_tag* arena_bot;

bool supports_bot() {
    if (!match_rules.bot || GameState.level_file == kRavine) return false;
    return std::any_of(AINetwork.paths, AINetwork.paths + AINetwork.path_count, [](const AIPath_tag& path) {
        return (path.flags & 0xd) == 0 && path.node_count != 0;
    });
}

void spawn_bot() {
    Spawn& spawn = spawns[kOpponent];
    level_tag params{};
    params.params[0] = 0x05000007;  // Bond
    params.params[5] = 6;           // Attacker
    params.params[9] = 2;           // Pistola do bot (Wolfram PP7)
    arena_bot = Drone_Create(&spawn.pos, &spawn.rot, &params);
    if (arena_bot == nullptr) {
        match.respawn[kOpponent] = 60.0f;
        return;
    }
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

// Escolhe pontos do mapa com chão e visão entre si. Prefere manter o primeiro ponto do jogador.
bool choose_spawns() {
    struct Candidate {
        Spawn spawn{};
        cel_tag* room = nullptr;
    };
    std::array<Candidate, kPlayerStarts> candidates{};
    const uint32_t count = player_start_positions_index;
    for (uint32_t i = 0; i < count; ++i) {
        const auto& marker = player_start[i];
        if (marker.kind != 1) continue;
        Candidate& c = candidates[i];
        c.spawn = {marker.pos, marker.rot};
        _VECTOR& pos = c.spawn.pos;
        pos.y += 0.1f;
        c.room = build_FindCel(&pos, glb_world);
        if (c.room != nullptr && !build_PointOnFloor(c.room, nullptr, &pos, 3.0f, nullptr)) c.room = nullptr;
    }
    for (uint32_t i = 0; i < count; ++i) {
        const auto& a = candidates[i];
        if (a.room == nullptr) continue;
        _VECTOR from = a.spawn.pos;
        from.y += 1.65f;
        float best = std::numeric_limits<float>::infinity();
        for (uint32_t j = 0; j < count; ++j) {
            const auto& b = candidates[j];
            if (b.room == nullptr || std::fabs(a.spawn.pos.y - b.spawn.pos.y) > 0.65f) continue;
            _VECTOR to = b.spawn.pos;
            to.y += 1.65f;
            const float dx = to.x - from.x;
            const float dz = to.z - from.z;
            const float distance = dx * dx + dz * dz;
            if (distance < 16.0f || distance >= best) continue;
            if (!Collide_LineOfSight(&from, &to, a.room, nullptr, nullptr, 9)) continue;
            best = distance;
            spawns = {a.spawn, b.spawn};
            spawns[kHuman].rot.y = std::atan2(dx, dz);
            spawns[kOpponent].rot.y = std::atan2(-dx, -dz);
        }
        if (std::isfinite(best)) return true;
    }
    return false;
}

void respawn_player() {
    obj_tag* obj = glb_players[kHuman];
    BLData* player = bloke_of(obj);
    Spawn& spawn = spawns[kHuman];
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
    if (!supports_bot() || !choose_spawns()) {
        Player_Start();
        if (glb_players[kHuman] != nullptr) {
            spawns[kHuman] = {g_player_init_call.pos, g_player_init_call.rot};
        }
        return;
    }
    level_tag params{};
    bot_enabled = Player_Init(kHuman, &spawns[kHuman].pos, &spawns[kHuman].rot, &params) != nullptr;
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
