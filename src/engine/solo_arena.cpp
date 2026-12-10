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
#include "engine/player.h"
#include "engine/player_weapon.h"
#include "engine/resetmap.h"
#include "engine/text.h"
#include "engine/txt.h"
#include "engine/view.h"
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
std::array<Spawn, 2> spawns;
bool started;
std::array<bool, 2> credited;
obj_tag* arena_bot;

constexpr uint32_t kAtlantis = 0x07000023;

bool armed_arena() { return GameState.level_file == kAtlantis; }

void spawn_bot() {
    Spawn& spawn = spawns[kOpponent];
    level_tag params{};
    params.params[0] = 0x05000007;  // Bond
    params.params[5] = 6;           // Attacker
    params.params[9] = 2;           // P2K, a pistola inicial do jogador
    arena_bot = Drone_Create(&spawn.pos, &spawn.rot, &params);
    if (arena_bot == nullptr) {
        match.respawn[kOpponent] = 60.0f;
        return;
    }
    NDrone2_PostLoad_Init(arena_bot);
    auto* drone = static_cast<Drone_tag*>(arena_bot->data);
    drone->health = drone->max_health = 100.0f;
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

void respawn(int index) {
    if (index == kOpponent && armed_arena()) {
        if (arena_bot != nullptr) {
            obj_tag* old = arena_bot;
            arena_bot = nullptr;
            old->life |= 1;
        }
        spawn_bot();
        return;
    }
    obj_tag* obj = glb_players[index];
    if (obj == nullptr) return;
    BLData* player = bloke_of(obj);
    Spawn& spawn = spawns[index];
    obj->type = 3;
    obj->created = GameState.frame;
    player->armour = 0.0f;
    player->air = 100.0f;
    player->health_shown = 100.0f;
    player->pitch = player->pitch_target = 0.0f;
    player->look_state = 3;
    Player_SetHealth(player, 100.0f);
    Player_StandAtNewPosition(obj, &spawn.pos, &spawn.rot, 0);
    AnimScriptAdd(obj, 0x60001d4);
    Player_ResetSoloArenaLoadout(obj);
    HUD_Reset(player);
    if (index == kOpponent) player->frozen = 1;
}
}  // namespace

bool is_opponent(int index) { return ResetMap_IsSoloArena() && index == kOpponent; }
bool active() { return started && ResetMap_IsSoloArena(); }
bool has_armed_opponent() { return active() && armed_arena(); }
bool is_bot(const obj_tag* obj) { return obj != nullptr && active() && obj == arena_bot; }

void bot_removed(const obj_tag* obj) {
    if (!is_bot(obj)) return;
    arena_bot = nullptr;
    if (match.respawn[kOpponent] == 0.0f) record_death(kOpponent);
}

const obj_tag* opponent() {
    if (!active()) return nullptr;
    return armed_arena() ? arena_bot : glb_players[kOpponent];
}

float opponent_health() {
    const obj_tag* obj = opponent();
    if (obj == nullptr) return 0.0f;
    return is_bot(obj) ? static_cast<const Drone_tag*>(obj->data)->health
                       : static_cast<const BLData*>(obj->data)->health;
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
    started = false;
    credited = {};
    arena_bot = nullptr;
    if (!ResetMap_IsSoloArena()) pending_call("MP_Init");
}

void MP_Start() {
    using namespace nf::solo_arena;
    if (!ResetMap_IsSoloArena()) {
        pending_call("MP_Start");
        return;
    }
    if (!choose_spawns()) {
        Player_Start();
        return;
    }

    if (armed_arena()) {
        level_tag params{};
        started = Player_Init(kHuman, &spawns[kHuman].pos, &spawns[kHuman].rot, &params) != nullptr;
        if (started) match.respawn[kOpponent] = FRAME_RATE_MUL;
        return;
    }

    // A câmera do oponente existe para os cálculos do ator, sem viewport nem HUD desenhados.
    Camera_Create(kOpponent, glb_world, 0, 0, 0, 512, 448);
    Camera_Enable(kOpponent, 0, 0, nullptr);
    level_tag params{};
    obj_tag* target = Player_Init(kOpponent, &spawns[kOpponent].pos, &spawns[kOpponent].rot, &params);
    obj_tag* player = Player_Init(kHuman, &spawns[kHuman].pos, &spawns[kHuman].rot, &params);
    started = target != nullptr && player != nullptr;
    if (started) bloke_of(target)->frozen = 1;
}

void MP_Update() {
    using namespace nf::solo_arena;
    if (!ResetMap_IsSoloArena()) {
        pending_call("MP_Update");
        return;
    }
    if (!started || GS_IsPaused(-1)) return;
    if (arena_bot != nullptr && opponent_health() <= 0.0f && match.respawn[kOpponent] == 0.0f) {
        record_death(kOpponent);
    }
    const unsigned due = match.advance(FRAME_RATE_MUL);
    for (int i : {kHuman, kOpponent}) {
        if ((due & (1u << i)) != 0) respawn(i);
    }
}

void MP_PlayerKilled(obj_tag* obj) {
    using namespace nf::solo_arena;
    if (!ResetMap_IsSoloArena()) {
        pending_call("MP_PlayerKilled");
        return;
    }
    if (!started) return;
    if (obj == glb_players[kOpponent]) record_death(kOpponent);
    if (obj == glb_players[kHuman]) record_death(kHuman);
}
