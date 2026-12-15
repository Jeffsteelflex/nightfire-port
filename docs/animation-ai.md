# Animation, faces, scene scripts and AI

Skeletal animation, faces/morphs, scene scripts, AI characters (drones), navigation, vision, weapons, spawners.

_Moved verbatim out of `AGENTS.md` so that file stays short. English on purpose (the in-repo exception to the
Portuguese docs rule, as for AGENTS.md itself). Section names below are cited from code comments and other docs;
`docs/README.md` maps every name to its file._

- Animation (`engine/anim.h`): `AnimLoadFile` loads `<hash>.bin` from `FILES.BIN` (05 skins,
  04 sequences, 06 scripts) during `LoaderProcess`; `AnimProcessSkinData` swaps the skin file in the
  hashtable for an `ANIMSKIN_tag`, `AnimProcessSeqData` overwrites the sequence header's first
  three words (channel pointer, size, cursor), `AnimSkeletonProcess` fills `pSkeletons[id]`. An
  animated object (`obj->mode` bit 8) has a list of scripts (`ANIMSCRIPT_tag`, data = 06 file:
  frame count, end mode, commands 0 sequence-in-range, 1 sound, 4 event); each script owns two
  sequences (body, face) whose channels (`AnimFrameCopy`: degree-5 polynomial per channel, absolute
  frame) decode to translation + quaternion per bone. `AnimObjectUpdate` ticks scripts
  (`speed` frames per 60 Hz tick, so sequences play at 60 fps by default), decodes, and
  `AnimFrameResolve` blends scripts (fade weights, sync scripts, per-bone blends), moves the object
  by the root delta and sets `root_height`. `psiBuildMatrixPalette` builds bone world matrices
  (world quat = parent ⊗ local, Hamilton product in (x, y, z, w)) and the skinning palette (bone
  rotation, inverse-pose translation through the bone); `AnimObjectDraw` calls the PC
  `psiDrawSkinObjectMatrix`. Bond's body uses anim sets (`ANIMSET_tag`; in single player all speeds
  play 06000a00, a gun stance) and the crouch transition scripts. Faces and head tracking: see "Faces"; torso aiming:
  see "Torso aiming" (scene scripts: see below).
  The free camera shows the player's body (port-only; the game hides it from its own camera).
- Faces (`engine/anim.h` "rostos", docs/formats.md "Morphs do rosto", docs/engine.md "Rostos", docs/port.md "Rostos"):
  every morph skin (63 on the disc, 63 head meshes with block 0x2B, all with 22 targets: 0-9 mouth visemes, 10 blink,
  11/12 eyes up/down, 13/14 eyes -x/+x, 15 brows, 16-20 expressions, 21 jaw) allocates slot 1 (face) in each
  `ANIMSCRIPT_tag`; face sequences are type-4 items with flags bit 3 and 22 channels (one weight each, the
  single-channel mode of `AnimFrameCopy`; 142 on the disc). Face scripts by tag: 0xe0000000 the still expression of
  the alert level (`Male/Female_Facial_State_Anims[0..3]`, speed 0), 0xe0000001 the blink (`[4]`), 0xe0000002 speech
  (`AnimFacialAppend`) and, during a scene (`ScriptCam`), every new script of a morph skin (`AnimScriptInit`).
  `AnimFacialUpdate` (state machine in `ANIMOBJ_tag::face_state` +0x109, timer `face_timer` +0x102; reads
  `Drone_AlertStatus`, `Drone_tag` +0x51c) picks them; `AnimFacialBlend` builds `morph_weights` (expression, then
  blink and speech where |w| > 0.01, then the eyes: targets 14/13 from `eye_x`, 11/12 from `eye_y`); in a scene only
  the speech script's frame. `AnimObjectHeadTrack` (bone 5 in `psiBuildMatrixPalette`, flags 0x10/0x20) turns the
  head toward `head_target` (yaw up to 1.1 rad, pitch -1..0.6, `Ang_RotateToBearing` with `head_speed`) and puts what
  the head still lags in `eye_x/eye_y` (0..255, 127 centred). `AnimObjectDraw` keeps the 8 largest weights
  (`Morph_Count/Index/Weight`). Quirks kept: in single player the closeness bytes of cameras 1-2 stay 0, so every face
  counts as close (decodes, blinks, draws morphs) at any distance; eyes at 0/0 (no head tracking) put targets 12 and 13
  at 1 (eyes down and to the character's right: to confirm on PCSX2/hardware). Guards (null script from a full list,
  null tracking target) count in `g_anim_face_guards`. The capture report has a line `rosto desenhados N com_pesos M |
  dist pos giro tipo pele estado timer olhos cabeca scripts e0/e1/e2 pesos k:w ...` (4 nearest faces); `--frames-dump`
  adds `rosto_dist rosto_pele rosto_estado rosto_pesos` (`NF_FACE_SKIN=<skin hex>` picks the face); `nf_loader_check`
  prints `rostos=meshes/skins` per level and `rostos: peles= morphs= alvos= vertices_com_morph= no_cabecalho= falhas=
  guardas=` at the end. Tests: `tests/test_face.cpp`, the morph cases of `tests/test_skin.cpp`.
- Scene scripts (`engine/script.h`, header comment; format in `docs/formats.md`, "Scripts de cena";
  `tools/scripts.py list|dump|stats`): item type 7 (`06xxxxxx`, 468 on the disc, one per NIS section
  pack) goes through `Script_Load` with data at load time, which registers a `SCRIPTDEF_tag` in the
  hashtable (pointing into the loaded file; -1 for a bad version); `Script_Load` without data makes a
  `SCRIPTINFO` instance (0xac0 bytes, up to 62 `SSTREAM` of 0x28). Every stream is a command list
  (wait, entity, animation, camera, sound, light, sprite, text, sub-script, event, fade; each command
  with a handler ends in a closing byte) and a range of 0x30-byte keys (pos, quat, scale, alpha, frame);
  `Script_Update` runs all streams then adds `FRAME_RATE_MUL` to the times; `Script_Interp` puts each
  stream's object at the interpolated key (linear, or Catmull-Rom with the original's quirk of using
  `Weights[1]` as the fraction), adding the parent streams and the script's own matrix. Entities are
  plain type-0 objects with `obj_tag::script` = the owning `SCRIPTPLAYER_tag` (`Player_Activate` ->
  `SP_Activate`), unless the command's type maps to a creator (`Script_CreateEntity`: breakable, switch,
  triggers, AI volume, pickup, emitter, destroyable, `Ladder_Create`). Events (cmd 0x12)
  pause (`SCRIPTINFO::wait`, -1 until `SP_UnPause`), disable/enable the player and the AI, set
  channels, create drones, call the owner's callback (fuse boxes register their fuses this way) and
  change level. A camera stream pushes every camera's state, disables cameras 0-6 and drives camera 4
  (`Script_UpdateCamera`: matrix and `fov = key scale x aspect`); `Script_ActiveCamera()` tells
  `main.cpp` to draw camera 4 instead of 0 (`camera_script` in the screenshot report). Skipping a scene: while a
  script player plays (state 2), action 0x19 held (`Input_Action(-1, 0x19, 1)`: Enter or Space, the bindings `pause`
  and `menu_select`; Start or A on the pad) calls `Script_FFwd` unless it is a death NIS (`Script_IsDeathNIS`); a
  script without the skippable bit (`SCRIPTINFO::state` 0x10) or already skipping ignores it; otherwise camera 4 fades
  to black over min(45, frames left) ticks while `Script_Update` runs the script to its end, and camera 0 fades back
  in over 22 ticks (07000001's intro: `--input "none:12 enter:0.1"`). The script player
  (type 0x1b, placement 0xd9 or `SP_Create`) is a state machine over two scripts (0 wait trigger, 1
  loaded, 2 playing, 3 played, 4 playing B, 5 done/delete, 6 looping, 7 load next tick) whose triggers
  are its channel, bullets on its entities (`SP_Hit`, `Collide_FilterBullets`), use, and the player or a
  drone touching them. A script of a loadable section (`isLoadable`) pushes GameFlow state 0xd and then
  `LoadableLoad`s the NIS pack over the level's animations; `Script_Free` reloads them
  (`LoadableReload`). Switches (type 0x39, no model: the script entity is the lever) flip their channel
  when used from the front while their looping script is paused, and follow the channel when it
  changes elsewhere; fuse boxes (0x3c) turn their channels on when every registered fuse of a list is
  shot. `nf_loader_check` prints `cenas_fase=registered/items sp= switches= fusiveis= dicas= com_som=` (hints, with
  `DrawInfo[3]` on as after `bootup_bootup`) and, after the 2
  s of game, `cenas_jogo: instancias cameras secoes entidades sp_vivos`; the screenshot report has lines
  `scripts ...`, `playscript ...` (drones in state 3) and one `switch ...` per switch. Levels whose intro
  NIS starts in those 2 s (07000001/02/04/0d/13/1b) disable the player and the AI on purpose, so their
  `tiros_ia`/`morte_ia` show no shots.
- AI characters (`engine/drone.h`, see `docs/engine.md`): objects of type 2 (0x4d with an owner)
  with a `Drone_tag` (0xd20 bytes) in `obj->data`, linked in `NPCGlobals.drones` (node at +0, obj at
  +0xc). `Drone_Create` keeps the placement parameters in `Drone_tag::divars` (+0xc00);
  `Drone_PostLoad_Init` runs `NDrone2_DefaultInit` for each. The static tables (`DroneTypeSettings`,
  `DroneModeSettings`, `Drone_AnimInfo/Tables`, `DroneAnimStates` with its `DASC_*` lists,
  `NDrone2_StateFuncs`, `bitDescs/bitMasks`, captain modifiers) come from the ELF; add a ported
  function to `Drone_ResolveCode` (`engine/drone_tables.cpp`) when a table points to it, and port a
  state by adding its `NDrone2_DSTATE_*` there. Unported states return 0 and are counted in
  `g_drone_state_pending` (`nf_loader_check`: `estados da IA sem porte`). Callees not ported yet are
  in `engine/drone_stubs.*`; guarded out-of-place accesses count in `g_drone_guards`. Messages:
  `MsgObject` (msg, required state, sender, dest or 0 = all, sent, due, data); states get 1 on
  enter, 2 on leave, 3 every tick, unhandled messages go to state 0. `Drone_InitComms` (once per tick,
  from `control_movement_object_handler`) delivers delayed messages. `nf_loader_check` sets
  `GameState.difficulty = 2` (the boot value; it decides which characters exist) and prints
  `inimigos=N animados=N scripts=N`; the screenshot report has a line `inimigos N perto x y z giro r
  dist d estado s danim a pele p`. Navigation (`engine/ainetwork.h`, header comment and
  `docs/engine.md`): `AINetwork` (paths and bounds from block 0x05), `CoverNodes`/`AIPoints`
  (pointed to by `NPCGlobals` in `Drone_PreLoad_Init`), `AIRoute_tag` (0x100 bytes; the drone keeps
  two, 0x110 apart); guarded cases count in `g_ainetwork_guards`; `nf_loader_check` prints `ia:`
  (paths, nodes, covers, AI points, a test A* route `rota_teste=ok` and an emitter).
  Vision (`engine/drone_vision.cpp`, header comment): `Drone_InitComms` builds the aware points,
  updates each side's opponent (`Drone_ProcessOpponents`) and runs `DroneVision_ProcessDroneSight`
  (round-robin line of sight, one `Drone_View_Bones` bone per tick, reaction time, then sight bit 4
  and message 0xf); broadcast alerts live in `NPCGlobals.alert` (`DroneAlert_tag`) and reach states as
  messages handled by `DroneVision_EnemyAlerts`. `Drone_SfxInfo`/`Drone_View_Bones` come from the ELF;
  `switch_BLIND_DRONES` is the game's debug switch; guarded null paths count in
  `g_drone_vision_guards` (`nf_loader_check`: `guardas da visão da IA`).
  Body (`engine/drone_move.cpp`, `drone_damage.cpp`): `NDrone2_Move`/`NDrone2_Steer` only turn toward
  `Drone_tag::move_angles.y` (the move target set by `NDrone2_FollowRoute`; root motion moves the
  drone), avoiding other drones and the player. `NDrone2_Collision` builds the 0.4 m capsule and
  `Drone_CollisionHandler` (type 2) does the floor ray (`Drone_FeetOnPoint`, which accepts another
  drone as floor, like the original), push, hits, gravity (`Drone_tag::fall`) and the 1/8-per-tick
  settle to `root_y`. Rays and spheres hit the joint boxes from `AnimGetCollData`
  (`HumanCollisionBones`/`AstronautCollisionBones` from the ELF; the joint id is the hit location). A
  bullet hit becomes message 8, which a state must pass to `DroneFunc_HandleImpact`; damage goes
  through `NDrone2_HitDamage` with `DroneDamage_*`/`DroneArmour_*` (copied from the ELF, rewritten per level group by
  `ReadTuningVars`: head x10, helmet 1 in the campaign). The hurt
  broadcast (message 0x12) reuses `NPCGlobals.alert` with no object and the hurt drone as sender.
  `nf_loader_check` prints `ia_corpo: caíram=N variação=X` (height change of the drones over the 2 s)
  and `em_inimigos=N` (pistol bullets that hit a drone).
  Weapons (`engine/drone_weapon.cpp`, header comment): a state asks for fire with `DroneWeap_Fire`
  (`Drone_tag::firing`; `one_burst` for a single burst, also set by `Drone_SM_RouteMsg` on the death
  transitions) and `NDrone2_ControlSTANDARD` calls `DroneWeap_HandleFiring` every tick: it keeps
  `target_pos` = opponent + `aim_offset` and fires bursts of `weapon_data` +0x2c (the third fire
  mode) through `DroneWeap_DoFiring` -> `Ready2Fire` (opponent alive, aiming animation: `anim_kind`
  4, or 2 with no blend script) -> `FireWeapon` (accuracy, muzzle light and flash debris, the hand
  weapon's projectiles with the player's `Bullet_init`, casing, clip). Timing in `burst`,
  `next_shot`, `last_shot` (`DroneWeap_NextBulletTime`, `DroneWeap_BurstDelay`); a shot only hits
  after 2 s of sight or within 3 m (`DroneWeap_DoBulletAccuracy`, else `aim_error`). The
  `DroneFiring_*` constants are one `kTables` row (`DroneFiring`, up to
  `DroneCaptain_Mod_BulletDamage`), rewritten per level group by `ReadTuningVars` (accuracy by difficulty
  0.5/0.7/1.0 in most levels, "too close" 3 m). `Drone_tag::look`/`look_variant` are in fact the grenade and
  its count. Drone bullets hit the player (his hit list), but `MP_RegisterBulletHit` (stub: false)
  and `Player_HandlePain` (stub) keep his health; friendly fire is filtered by side in
  `NDrone2_DealWithObjHit`, like the original. `nf_loader_check` makes every armed enemy fire one
  burst at the player after the 2 s (`fire_from_drones`: enabled, `WaitForever`, vision on,
  turning with `DroneWeap_AimTarget_IsOpponent`, 2.5 s of aim, then `lost_ticks` forced to 0) and
  prints `tiros_ia: atiradores mirando visada vendo balas rajadas acertos_no_jogador`; it restores
  the global state it touches (Rand seeds, `GameState`, switch channels, stub/state counts) and
  lists its own stub calls in `stubs chamados pelos tiros da IA`. `ResetMap_Load` clears the switch
  channels on cold loads (`Init_SwitchChannels`), so alarms no longer carry over between levels.
  Per tick also (ported 2026-10-12 from the nightfire-cxbx study's list): `NDrone2_NavNodeCache` (Drone_InitComms)
  keeps `NPCGlobals.player_target` on the player's feet and rebuilds its network nodes when he moved 2 m, so A* routes
  to the player work and `DSTATE_DroneStuck` sees `player_target.frame` advance; `DroneFunc_HandleExplosives` (end of
  `NDrone2_ControlSTANDARD`) sends message 0x21 (`DroneFunc_ConsiderExplosive`: flee) for the first kind-2 aware point
  (grenades and the like, smoke clouds) within its radius when the drone has property 0x3b or 0x3a, sees it (>= 0.7)
  and has line of sight (quirk kept: the first one in range ends the search even unseen); `Drone_MessageObjVicinity`
  (the flash grenade, message 0x18 within 20 m to who sees it: the `StunGrenade*` states); `Occlude_Create/Update`
  (bullet.cpp: the smoke grenade's cloud, a type-0x2a object with model 0x2000273 for 20 s, 40 s for class 0x69: two
  aware points and network links flagged 0x200); `Drone_FellOutMap` (a drone out of every room is disabled and
  deleted). The DTYPE controls (`DroneTypeSettings` +8) are ported: Zoe (07000008: channel 1 sets 0x9b; with 0x9b on
  and the player more than 10 m away, `DroneFunc_SetMissionFailReason(0xf)`, channel 99), the ninjas
  (`NDrone2_CreateNinjaEyes`, still a stub) and the astronauts (the default). Tests at the end of
  `tests/test_drone_vision.cpp`.
  Spawners (`engine/drone_spawner.cpp`, header comment; `drone.h` section "Geradores"): placement 0xf1
  makes a type-0x30 object with a `DroneSpawner_tag` (0x3c bytes: kind 2 refill / 3 waves, group,
  `max_alive`, `waves`, start/stop/done/kill channels, minimum distance from the player) registered in
  `NPCGlobals.spawners[group]`. After the load, `NDrone2_SetupGroups` calls `DroneSpawner_Init` for each
  group with a spawner: the group's drones become templates (`DroneSpawnEntry_tag`, 0xd0 bytes: their
  `DIVars_tag`) and are deleted from the map, and `group_counts[group]` becomes 0xffff (`groups[group]`
  keeps pointing at the deleted first template, like the original). So `inimigos=` at load no longer
  counts them: `inimigos` + `modelos` (in `geradores:`) is the old count. `DroneSpawner_Control` (type
  0x30's update; the dummy player of `Drone_PostLoad_Init` is also a zeroed type 0x30 and does nothing)
  waits for the start channel, frees the slots of dead drones (health <= 0 or flags 0x600) and creates
  at most one drone per tick from a random template not used in this wave, farther than the distance
  from the player and not visible (`Drone_PositionVisible`; the stored template room is null, so in
  practice only the distance counts), through `NDrone2_CreateObj` + `NDrone2_PostLoad_Init` (the
  load path: `NDrone2_DefaultInit`, state machine; spawned drones join no group). A wave spawns
  `max_alive` drones; kind 2 refills the dead while waves remain, kind 3 waits for the whole wave to
  die; after the last wave the spawner deletes itself (with a done channel, only once all are dead,
  then it turns the channel on). The kill channel removes the spawned drones (in 07000011-13/16/4a only
  those not drawn recently), the stop channel ends the spawner. `Drone_Delete` releases a deleted
  drone's slot (`DroneSpawner_DroneDelete`). Port-only counts in `g_drone_spawner_stats` (created,
  templates, spawned, waves, released, guards). `nf_loader_check` prints `geradores: criados modelos
  nascidos vivos` after the 2 s and, at the end of each level with spawners, `geradores_forçados:
  canais nascidos vivos levas mortos apagados repostos vagas_soltas restantes` (`forced_spawners`:
  every waiting start channel turned on, god mode, 10 s; then every spawned drone is killed through
  the death state and 15 s more run; it restores the global state like `fire_from_drones` and lists
  its stub calls in `stubs chamados pelos geradores forçados`); the screenshot report has a line
  `geradores N modelos M nascidos S vivos A levas W` (spawners on the map and spawned drones in their
  slots now; templates, spawned drones and closed waves since boot).
