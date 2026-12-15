# Player and gameplay conventions

The player, input, weapons, per-level tuning, modern aiming and weapon wheel, gameplay polish, effects, pickups, destruction, stats and score, campaign objects, security.

_Moved verbatim out of `AGENTS.md` so that file stays short. English on purpose (the in-repo exception to the
Portuguese docs rule, as for AGENTS.md itself). Section names below are cited from code comments and other docs;
`docs/README.md` maps every name to its file._

- The player (`engine/player.h`): object type 3 created by `Player_Init` at the start chosen by
  `Player_Start`; `BLData` (0x970 bytes) in `obj->data`, `obj->hit_test` = `&BLData::hit_test`. The
  animation object (`ANIMOBJ_tag`, 0x120 bytes, `obj->sphere_src`) is the real one (skin 05000007
  or the level's); `root_height` (hip above the feet) comes from the animation's root + `root_offset`
  (1.089 standing, lower crouched). `obj->pos` is the hip: `Player_StandAtNewPosition` snaps to the
  floor + 1.1,
  eyes are `eye_height` 0.7 above (`Player_GetHeadPos`), the body is a capsule (type 0x800, radius
  0.55) from pos + 0.275 down to root_height below pos; `Player_FeetOnPoint` (ray down) sets "on
  ground" (anim flag 8) when the floor is within root_height + 0.1. Gravity `WldGravity` (0, -9.8, 0)
  in m/s, `BLData::fall` integrated per tick with `REC_FRAME_RATE`. Per-tick velocities in
  `BLData::vel` are local (x strafe, -x is right; z forward); rot.y grows turning left. `pitch` is in
  units of 90 degrees. Use (action 14, key E) goes through `Player_WeaponFiring` (use, or reload
  when nothing was used) to `Player_Activate` (sphere of radius 1 one metre in front of the eyes).
  Damage: `MP_RegisterBulletHit` (true outside multiplayer) -> `Player_HandlePain` (difficulty
  multipliers `Plr_DMod_*`, written per level group by `ReadTuningVars` at every load (07000012: 0.5/0.6/1.0; see
  "Per-level tuning"), `BLData::armour` absorbs shots, `CheatInfo` +0 is god
  mode, `BLData::pain_flash` is the hit's red: the PS2 draws no full-screen red, it is the alpha of the red hit-direction
  arrows, HUD pane 1 sprites 20-23 by `BLData::hit_dir` in `HUD_UpdateHealthPane`, fading `FRAME_RATE_MUL` per tick;
  drawn). `Player_CheckForDeath` (every tick)
  kills at 0 health: type 0x12, state 2, substate 0xd, channel 0x5e; `Player_HandleDeath` then shows
  the blood curtain (HUD pane 0xc) and sets channel 0x62 (mission failed) when it covers the screen
  (~7.5 s) or Start (action 25: Enter or Space) is pressed; `Mission_Update` takes it from there (see
  "HUD and mission").
  The screenshot report has a line `vida H colete A vermelho R morto D missao_falhou F recomecos N`;
  `nf_loader_check` adds `vida_jogador=H morto=D` to `tiros_ia`.
  The free camera starts at the player's eyes (`g_player_init_call`);
  packs without a player start fall back to the overview from `suggest_view`.
- Input (`engine/input.h`): 40 actions per player in `PlayerSetting[4]` (`PlayerInput_tag`, 0x158
  bytes); `Input_Update` clamps, compensates sticks and computes the state bits (1 down, 4 pressed
  this tick, 8 auto-repeat) with a per-action lock (bit 0x10 = released; the first update after
  `Input_Init` only sets it). Two sources feed player 0, merged at the end of the ported
  `psiInput_MapInputs` (`platform/psi_input.cpp`, header comments of `psi_input.h`, `psi_pad.h`,
  `input_bindings.h`, `gamepad.h`):
  - the pad, through the virtual PS2 pad: `nf::PadSource` (`platform/gamepad.h`: XInput 1.4, or a
    `ScriptedPadSource` in tests and captures) -> `tSlot[8]` (`PsiPadSlot`, the fields of the libpad
    `TSLOTDATA`; slot 0 = first connected XInput pad, slot 4 = second) with SCE_PAD bits (A = cross,
    B = circle, X = square, Y = triangle, Back = select; `[controls] pad_shoulders = triggers` (default)
    makes RT/LT = R1/L1 and RB/LB = R2/L2, `bumpers` the reverse) and stick bytes (0-255, centre 127, y
    down) -> the ported `psiInput_PollDevices` (dead zone 40/127 on each axis, `pad_deadzone`) ->
    `psiInput_MapInputs` (the 8 styles of `PlayerSetting::style`, `psi_pad_map_player`, button values are
    the raw bit `float(b & mask)`, clamped later; the common menu/Start actions; the rumble timers), so
    the game's own `StickCompensation*`/`MapAnalogStick` curves apply afterwards;
  - keyboard and mouse through the bindings table (`nf::Bindings`, `kBindCommands`: 38 commands (`menu_tab_prev/next`
    and `menu_defaults` only for the Modern menus; the last, `weapon_wheel`, read held by main.cpp), each
    with up to 2 key/mouse/wheel inputs and 1 pad input, targeting one or two (action, sign) pairs, or a port-only
    action (`nf::PortAction`, `BindTarget::action` = 40 + n: `reload`, `gadget_1`..`gadget_5`, `weapon_wheel`; the PS2 has no such
    action; read by the engine through `psiInput_PortPressed`, a pressed edge per tick for player 0). A pad input bound
    in the table (also to a port action) is masked out of the virtual PS2 pad (`psiPadMask`) and acts through the
    table instead.
  PC-standard defaults (user, 2026-10-10; `test_input` checks them against a written spec, `pc_mapping`; docs/port.md
  "Controles" has the table): WASD, arrows turn/look, Space jump, C/Ctrl crouch, LMB fire, RMB aim, E use/reload (the
  PS2's use button: `Player_WeaponFiring` uses, or reloads when nothing was used), R `reload` (port-only), MMB/X
  `fire_mode` (alternate fire / attachment), N `vision`, wheel down/Z `weapon_next`, wheel up/Q `weapon_prev`, G
  `gadget_next` (`gadget_prev` unbound), 1-5 `gadget_1..5`, Enter/Esc `pause`; menus: arrows/WASD, Space select, Tab
  circle, Esc/Backspace back, E square. Tab (and L3 on the pad, the only button none of the 8 styles uses: `test_input`
  checks) holds the weapon wheel (`weapon_wheel`; see "Modern aiming and the weapon wheel"). No default is a
  main.cpp debug key (V, H, P, T, F2-F4, F9, F12, PgUp/PgDn). Port-only rules:
  - Esc = Start in play, back (triangle) in menus: with a game menu open, a `pause` input also bound to a Menu
    command (`nf::pause_menu_shared`: Esc) acts only through the menu command (Start and triangle together cancel in
    `Menu_InputAction`), and after the menu closes it stays out of `pause` until released (no reopen). The Modern
    menus read `pause` without it (`NavState`). At the top of the Original pause, back (the 99 that
    `Manager_SendMessage` 0x5f sends with an empty stack) closes the pause like Start (`pause_page` in
    `menu_pc_options.cpp`: clears 0x22 and sets the close action for the same tick's `MenuManager_Monitor`;
    `MenuPcStats::back_closes`); backing out of the RESTART/QUIT question only closes it. `window_win32.cpp` no longer
    releases the mouse on Esc: menus release it (`set_menu_mode`); `main.cpp` releases it on Esc in the free camera,
    and when no menu opens 0.5 s after an Esc in play (a scene, death, a load: `Window::release_mouse`). Alt+Tab
    always releases.
  - R reloads through the use branch's reload of `Player_WeaponFiring` without `Player_Activate` (no door opens),
    also while scoped (the reload drops the aim through states 6-8, like the empty-clip auto reload).
  - The wheel: one notch = one pressed tick of `weapon_next`/`weapon_prev`. While aiming with a zoomable weapon
    (`zoom_max > 1`, the case where the d-pad zooms), `Player_Zoom` requests it (`psiInput_SetWheelZoom`): the next
    tick's notches skip the table and `psiInput_TakeWheelZoom` multiplies the zoom target by 1.025^9 per notch (up
    zooms in), clamped to 1..max; the game's easing (15% per tick, the blur) follows, and the class keeps the target.
  - 1-5: `Player_PortSelectGadget(obj, n)` picks the n-th owned gadget in the group-1 cycle order of
    `Player_WeaponChange` (0x4a..0x5e, `selectable == 1`, `have`), with its refusals (traversal substates, gun
    mid-animation, aiming, nothing or 0x5d/0x5e in hand), the class variant and the last_weapon/last_gadget/
    prev_weapon bookkeeping; numbering ignores ammo; an empty slot, the gadget in hand or one without ammo does nothing.
  - The guided missile (the AT-420 Sentinel, weapon 0x2c, in its "Guided" mode; flags2 4; 07000008 against the copter):
    on the PS2 `Bullet_update` (0x0012e7b0) steers it only by the right stick (action 0 turns, 5 pitches; at most pi/128
    rad per tick at 60 Hz, with a roll that follows the turn) and nothing turns the body in substate 10 (riding, camera
    0xc, HUD pane 9). Port-only: while riding, `Player_Update` does not turn the body with the mouse (it used to: the
    missile flew straight while the invisible Bond spun) and hands the tick's mouse turn (the look sensitivity, not the
    aim one nor the zoom; `mouse_invert_y`) to `Bullet_PortGuidedMouse` (`engine/bullet.h`, `GuidedMouse`), a requested
    turn per player; the missile's `Bullet_update` adds it to the stick's, the total clamped to the full-stick turn (the
    missile never turns faster than on the PS2, the roll stays bounded), the excess waiting for the next ticks up to
    `kGuidedMouseBacklog` (15 ticks of turn, 0.368 rad; beyond that it is dropped); `Bullet_init`/`Bullet_Delete` reset
    it; in the 15 ticks after the explosion (`BLData::ride_time`) the mouse turns nothing. Mouse left = missile left, up
    = nose up. Without a request the missile is the PS2's bit for bit (the pad path is unchanged). Report line `missil
    subestado camera montado soltar pos dir dist veloc rolagem | mouse pedido feito ticks | helicoptero x y z dist estado
    dano ligar`. Tests: `guided_missile_turns_by_the_stick_and_the_mouse`, `player_mouse_steers_the_guided_missile_not_the_body`.
  - Old ini files: an explicit `[bindings]` entry wins; a command left at its defaults loses an input that an explicit
    command of the same group uses (`fire_mode = r` leaves `reload` without R), unless a required command would have
    no key (then it keeps its defaults).
  Merge: actions 0-5 (sticks) come from the last device used (new key/button, mouse motion, wheel vs
  new pad button, trigger or stick movement; `psiInput_ActiveDevice`), the other actions take the larger
  magnitude (buttons OR-ed). `pad_sensitivity` scales the pad's turn/aim/look actions before the curves.
  If the pad in use disappears, player 0 reads `connected = 0` until it returns or the keyboard/mouse
  is used, so the game's `MenuManager_Monitor` shows the "controller disconnected" page 0x4000002f and
  then the pause. The main loop fills `g_psi_keyboard_mouse` (keys, mouse delta, wheel) every video
  frame; `nf::g_pad_enabled` = window focus (unfocused pads read neutral, still connected). Mouse look
  is a PC divergence: `psiInput_TakeMouseLook(player, yaw, pitch, aiming, zoom)` adds radians directly
  to the yaw velocity and pitch in `Player_Update` (between `Player_Aiming` and `Player_ViewClamping`),
  scaled by `mouse_aim_sensitivity / zoom` while aiming and `mouse_invert_y` (the turn it applied is kept in
  `g_player_mouse_look`; at render time the instant mouse look of "Tick interpolation" adds it and the unread motion,
  `psiInput_PeekMouseLook`, to the drawn camera only). Rumble:
  `Input_RumbleStart(player, ticks, strength)` (needs `PlayerSetting::unknown_09` = vibration and
  `GameState.unknown_51`) -> `psiInput_RumbleStart` (small motor on, big = strength x 2.5, a tick
  timer counted down in `psiInput_MapInputs`; a paused game stops all) -> XInput (big -> low-frequency
  motor). `psiInput_BeginCapture` (keys page) zeroes player 0's actions until a new input is pressed
  and released. `Input_ChangeControllerStyle` (pause CONTROLS tab) clears the player's actions;
  `psiInput_Init` copies `[controls] pad_style/pad_invert_y/vibration` into `PlayerSetting[0]`, and
  changes made by the game's menus are written back to the ini (only when `nf::g_controls_persist`; a codename's own
  options are not: the rule of "Codename options", `platform/game_options.h`).
- Weapons (`engine/player_weapon.h`): `weapon_definition_tag` (0x10c bytes, 115 in `weapon_data`;
  fields named by use: class, skin with arms and gun, scripts, clip, ammo type, burst per fire mode,
  `fire_delay`, `fire_frame`, flags at +0x68/+0x6c, screen offsets) and `PLRWEAPON_tag` (0xc bytes,
  114 in `BLData::weapons`: zoom, rounds in the clip, owned, fire mode, variant); `BLData::ammo[33]`
  is the stored ammo per `ammo_data` type. A weapon's clip lives in its class slot when its variant
  shares the class's ammo (`clip_slot`). The gun in hand (`BLData::gun`) is a type-0 object drawn
  only in the player's view (flags 0x1a0a0: forced list, overlay); its skin is the weapon's
  (`AnimObjectNew` in `Player_SetWeaponAnim`, first mesh swapped for the player's sleeve) and its
  `obj_tag::state` is the state machine of `Player_SetWeaponAnimObj` (0 idle, 1/2 holster, 3 swap
  model, 4 draw, 5-7 reload, 8 variant, 9 firing, 10-12 throw, 13/14 lose, 15/16 aim in/out).
  `anim->weapon` is in hand, `next_weapon` requested, `prev_weapon` being holstered. Scripts only
  advance when they play a sequence (`AnimSeqTick` clears the script's start bit): tests use a
  one-sequence script. Releasing the trigger cancels the rest of a burst (`BLData::burst = 0`).
  `Player_Init` writes the level's punch skin into weapon 1. The screenshot report has a line
  `arma W estado S pente N municao M mirando A zoom Z`.
- Per-level tuning (`ReadTuningVars`, 0x1d3a80, `engine/resetmap.cpp` and `resetmap.h`, comments there; docs/engine.md
  "O ajuste das fases"): `ResetMap_Load` calls it at every load, after creating the objects. Despite the name it reads no
  file: always the player's aim/turn speeds (`Plr_AimSpeed_*` 0.1275/0.136, the rest as the `.data`), the continue
  health (50) and the auto-aim (`Autoaim_*`, see "Gameplay polish"); then a switch on `GameState.level_file` (jump table
  0x305160) per level group (Henderson 01-04, castle 05-08, tower 09-0b, power station 0c-0d, second tower 11-13 and 4a,
  base 14-16, space station 1b, the multiplayer arenas 21-29/4b/4c) writes the 32 drone values (`DroneDamage_*` the
  damage the player deals by difficulty and body part, head x10; `DroneArmour_*`; `DroneFiring` accuracy and burst
  rhythm; `DroneCaptain_*`) and the damage the player takes (`Plr_DMod_Easy/Normal/Hard`, e.g. 0.5/0.6/1.0 in
  07000012; the arenas write `Plr_DMod_Multi/Head/LowerLimb/UpperLimb` instead). Levels outside the switch (the front
  end, the NIS levels 0e-10, the test maps) keep the previous load's values. `nf_loader_check` runs the ELF's own
  `ReadTuningVars` in the MIPS interpreter for 0x07000000-0x0700004f and three other codes, poisons the 65 globals on both
  sides and compares them bit for bit (`ajuste das fases (ReadTuningVars): 83 de 83 conferem com o ELF`). The P_TWEAKS
  debug page still edits the same globals (the next load rewrites them, as on the PS2). Tests:
  `read_tuning_vars_per_level_group` (tests/test_game.cpp).
- Modern aiming and the weapon wheel (`engine/player_ads.h`, `engine/weapon_wheel.h`, `ui/modern_wheel.h`,
  `platform/pc_gameplay.h`, header comments; docs/port.md "Mira moderna e roda de armas", docs/design.md "A roda de
  armas"; port-only, user decisions 2026-10-10):
  - Aim style `[game] aim_style = auto|modern|classic` (`--aim-style`; Modern GAMEPLAY > AIMING "Aim style", Original
    CONTROLS last row): auto = modern while `psiInput_ActiveDevice()` is keyboard/mouse, the game's own with the pad.
    Modern keeps the game's aim mode (action 19, the "Manual aim" Toggle/Hold rule, auto-aim off while aiming) and adds:
    walking forward/back while aiming (`ads_move_while_aiming`: the game's aim mode zeroes forward and turn in
    `Player_Move`, the PS2 only strafes; modern keeps forward at 85%, any weapon; 07000012 RMB+W 2 s: 3.5 m, classic
    0); scoped weapons (flags 0x40) and zoom weapons without a scope (`zoom_max` > 1: 0x18/0x19, 0x2a/0x2b, which carry a
    scope model) and the rocket launchers (0x2c-0x31) keep the game's view; every non-scope gun gets the crosshair fixed
    at the centre (`ads_fixed_crosshair`: `Player_Aiming` takes the scope branch, aim input turns the view, `aim_x/y` 0,
    shots from the centre); guns with a measured sight line (`kAdsSights`, `player_ads_table.inc`, by skin hash) and no
    zoom get the ADS pose: `ads_tick` (end of `Player_WeaponRecoil`) moves a linear weight 0..1 by FRAME_RATE_MUL / 10 per
    tick (smoothstep) while aiming and the gun state is 0/9 (reload, switch, variant drop out and come back), blends
    `gun->pos/rot` toward `ads_pose` (rear sight at the hip depth x 0.85 clamped 0.3-0.8 m, times the total zoom, front
    sight on the same centre line, no roll; sway x 0.25, recoil kept), sets the light view zoom (1.25 pistols, 1.2
    shotgun, 1.35 others; `ads_view_zoom`) and hides the HUD crosshair (`HUD_UpdateCrossHair`); `ads_pose_arms` (after
    `AnimObjectUpdate(b->gun)`) lowers bones 0, 1, 19, 37 by 0.3 m (2, 20 by 60%) in the look frame, or the shoulder
    would sit in front of the eye. Mouse sensitivity divides by `ads_effective_zoom` (game zoom x light zoom) in
    `Player_Update` and `Player_PortMouseLookGate`. The ADS weight, pose and zoom go through the tick records, so the
    interpolation and the instant mouse look (list 2 rotated about the eye) need nothing special.
  - The zoom fix (both styles): main.cpp's `zoomed_fov` narrows the drawn fov of camera 0 by `view0->lod_scale`
    (= `BLData::zoom`, which the PS2 multiplies into the projection scale in `PS2WorldViewVU1Kick2`; the port ignored
    it, so scopes did not magnify) times `ads_view_zoom()`; the game camera keeps the full fov (visibility unchanged).
    In windows wider than 4:3, an enabled scope pane (6, 11, 17, 18, 19) gets black side bars (Direct2D fills).
  - Sight table: `nf_loader_check <data> --miras` (`tests/sights_measure.cpp`) poses each gun skin at frame 1 of its idle
    script with an identity gun matrix, takes the rigid gun parts (`ANIMSKIN_tag::discrete`, bones 38+) whose centre is
    in the barrel corridor (the skin extra 0, the muzzle datum), and `ads_find_sights` keeps vertices within 4 cm of the
    muzzle x and from the right hand (bone 21) - 10 cm forward, builds the top profile (max y in 64 z bins), its upper
    convex hull and the longest near-flat edge (|slope| < 0.2, at least min(1/4 length, 20 cm)); failing that, the
    barrel axis 3.5 cm below the centre (quality 2). The table rows are printed for pasting into
    `src/engine/player_ads_table.inc` (numbers only). `ads_debug_extra_entry` adds a row in tests.
  - Weapon wheel: command `weapon_wheel` (Tab, pad L3; `nf::kPortWeaponWheel`, so a rebound pad button leaves the virtual
    PS2 pad). main.cpp runs `WeaponWheel::frame` every video frame after the Modern UI (held = `command_value`; while
    open it takes `g_psi_keyboard_mouse.look_dx/dy` as the selection vector, 260 counts to the edge, and the right stick:
    the largest push since leaving the centre picks the ring, the pointed slot stays when the stick returns), sets
    `psiInput_SetWheelOpen` (player 0 loses turn/look/aim/fire/use/reload/gadgets/fire mode/vision/weapon switch; a mouse
    button held at close stays out until released) and draws it with `ModernUiApp::draw_wheel` after the game's frame
    (`build_weapon_wheel` gives three layers: back and front through `Renderer::draw_modern`, the icons through D3D in
    between; needs Direct2D; not in d3d9ff). Slots: `weapon_wheel_slots` (owned classes 1-0x46, the remembered
    variant, the 07000007 party's group 2 rule; gadgets 0x4a-0x5e), names from `weapon_data` +0x38 (the HUD's), ammo
    clip-stored. Fixed-size slots (user, 2026-10-11): `weapon_wheel_ring_slots` gives 8 outer slots of 45 degrees (12, 16,
    24 with more weapons; kWheelMaxWeapons 24: the all-weapons cheat gives 40 classes) and 6 inner (8, 12, 16); the owned
    ones fill the first from the top in the game's order, the rest are drawn as empty glass and `weapon_wheel_pick`
    returns the slot index (pointing at an empty slot picks nothing). The hovered slot is an accent, not a gold block:
    warmer glass, a gold gradient rising to the rim, a 3 px gold rim with two corner ticks, an ember glow beyond it
    (gradient sectors: `DrawCmd::Sector` with `dir` 1). Icons (`WheelSlot::icon`, `weapon_wheel_icon`): the front-end
    dossier's images by class through `ds_weapons`/`ds_gadgets` (a port table, as HUD and dossier names differ; the
    pistols by `P_DSWEAPONS_Handler`'s four upgrade images, the shaver by `P_DSGADGETS_Handler`'s rule; none for the
    punch, Kowloon Type 80, Delta Repeater, torpedo launcher, Q-Pen, Oddjob's hat, flare gun). They live only in 07000048,
    so `ModernUiApp::load_wheel_icons` (main.cpp at boot, after `install_game_tables`) decodes them from FILES.BIN
    (`decode_pack_images`: the hash of each texture is in the palette header block 0x0F; 34 images, ~5 MB read once),
    `ui::wheel_icon_image` cuts the dossier's green radar disc out (outside the disc, and where red and blue stay under
    ~60% of green) and makes them one tone (lifted luminance), `Renderer::set_ui_image` keeps them across levels, and
    `ImageCmd::port` + `tint` draws them tinted by state (accent_hi hovered). No HD replacement for them (they do not go
    through `Tex`). The prompt sits in a dark pill (the "black bar" the user saw left of it in 07000012 was the scene: a
    wall panel's black plinth). Opens only on a fresh press with `weapon_wheel_can_open` (player 0 alive, active, first person, no
    menu, no `ScriptCam`, not paused, no Modern modal); closes without choosing otherwise. Release picks
    (`weapon_wheel_select`: `Player_WeaponChange`'s refusals and last_weapon/last_gadget/prev_weapon, then
    `next_weapon`; a busy gun keeps the choice pending up to 1 s); the centre picks nothing.
  - Slow motion: `plan_tick` (`render/frame_interp.h`) replaces main's tick block; with the wheel open it consumes the
    VBlanks in real time but runs only `[game] wheel_slowmo` of them as 60 Hz ticks (0.25 default: 15 ticks/s; 1 off;
    0 pause; `--wheel-slowmo`; Modern GAMEPLAY > WEAPON WHEEL), records last `vblanks_since_draw` VBlanks so
    `tick_alpha` stays continuous; VBlanks without a tick call `audio_out_catch_up` (sound in real time, no pitch
    change). The mission timer is real time (`psiGetTimeIn100ths`), as on the PS2: wheel time counts. The `--input`
    clock is ticks, so it runs at 1/4 while the wheel is open.
  - Report lines `ads estilo aparelho moderno fixa peso zoom pele linha arma_pos arma_giro alca x y z massa x y z` (the
    table's sights through the gun matrix into camera 0 space) and `roda aberta mostrada armas aparelhos espacos imagens
    apontado vetor escolhas ultima aberturas | <weapon of each slot, * with icon> / <gadgets> | lento ticks alpha
    icones_carregados`. `--weapon <hex>[,<hex>...]|all` (debug) equips weapons after the load (the first in hand; `all`
    = every selectable class like the cheat, also those whose skin is not loaded). `nf_loader_check` prints `roda de
    armas: 47 classes com imagem, nomes batem 47 de 47` (HUD and dossier names share a word) `, imagens no 07000048 34 de
    34`. Tests: `tests/test_ads_wheel.cpp` (finder on a hand-built pistol, pose maths, blend, style and ini, slot picking,
    the fixed slot geometry and picking with 2 and 9 weapons, the icon mapping by class, the radar-disc cut, a hand-built
    pack for `decode_pack_images`, `plan_tick` 15 ticks/s and continuous alpha, the wheel's draw list),
    `ads_raises_the_gun_to_the_sights_and_back`
    and `weapon_wheel_release_selects_through_the_game_path` in `tests/test_weapon.cpp`.
- Gameplay polish (docs/engine.md "Mira do tronco", "Armas do jogador", "Jogador", "Corpos rígidos"; docs/port.md
  "Polimento da jogabilidade"; header comments of `engine/anim.cpp` `AnimObjectAimAt`, `engine/rigid_body.h`):
  - Torso aiming: `AnimObjectSetAiming` (AI `NDrone2_DoTracking`; the player only in multiplayer) sets anim flag 0x80;
    `psiBuildMatrixPalette` calls `AnimObjectAimAt` right after bone 2 (spine): the barrel (skin extra "datum + 3", or
    + 1, in the unaimed pose from `AnimGetBoneWorldTrans2`, which chains the frame's matrices to the root because later
    bones are not built yet; it points along -x) is turned onto the target by a yaw about "up" (hips -> spine) and a
    pitch about "side", each measured in a plane through the hips (line-sphere intersection, acos, sign by the triple
    product), pitch clamped to +-0.9 (0x4000), yaw only below -0.9 (0x2000; quirk kept: the upper yaw clamp compares the
    pitch), front targets only for non-players; `aim_yaw/aim_pitch` (+0xf4/+0xfc) move by `Ang_RotateToBearing`
    (`aim_speed`, 0.2 for the AI) and the spine's world quat becomes yaw x pitch x anim. Inside `aim_dist_sq` it sets
    0x1000, which makes `DroneWeap_Ready2Fire` wait for the barrel to point at the target (20 degrees): AI firing
    changed slightly (`tiros_ia`). `--no-torso-aim` (debug) turns it off; report line `mira_ia ... erro_cano` (barrel
    to target angle); guards in `g_anim_aim_guards`.
  - Auto-aim: `Check_AutoAim` (player_weapon.cpp, constants `Autoaim_*` that `ReadTuningVars` writes at every load: a
    cone of 0.12 rad horizontal and 0.22 rad vertical, range 25, lock-on x1.4, difficulty x1.9/x1/x0 for 00 Agent; the
    `.data` values, 10-degree cones, range 35, x2 and x1.25, only last until the first load) for each drone and player from
    `Player_AutoAim` when
    `PlayerSetting::autoaim` is on and not aiming (weapons 0x50/0x51: always, type-0x51 objects): cone x
    `weapon_definition_tag::autoaim` (+0x14, %) x (1 - dist/25); inside both cones and with line of sight the target's
    spine goes to `BLData::aim_target` and its screen position to `aim_cur_x/y` (crosshair, gun and bullet follow). PC
    choice: the same rule for mouse and pad (the game has no mouse and never disables it per device; RMB is the game's
    aim and disables it). With auto-aim on, captures with enemies in view differ from before (the crosshair moves);
    with `[game] auto_aim = off` they are pixel-identical. Report line `mira_auto ligada alvo dist tela`.
  - Lasers and the watch: `Player_LaserPointer` (weapons with flags 8: 6-9, 0xf, 0x17, 0x18; toggled by the gun
    animation's event 4/1, `BLData::gun_flag8`), `Draw_LaserBeam` (the watch laser 0x4e/0x4f, flags2 0x100, from
    `Player_MuzzleFlash`), `Draw_TaserBeam`/`FractalThing` (2-32 zigzag segments), all stretched models on the
    `BLData::fx[]` objects (`PositionBeam`), not loose triangles; `Player_SetWatch` (gun skin 0x500004b: the dial and
    the three hands `Hours/Minutes/Seconds`, now `obj_tag*`, at the mission's start time of day + the mission timer).
    Report line `laser ...`; `nf_loader_check` prints `armas: mira_laser= raio_laser= taser= relogio= mira_auto=`.
  - Water: `Camera_Shear` (in player.cpp; the underwater camera wobble: 2.5% shear/scale rotating with a phase in
    viewer +0x1e0, `GlobalBlur` 0x91 which the PC renderer does not draw yet) and `Env_WaterRipple` (effect.cpp, steps
    on materials 13/14). Swimming, air and drowning were already ported; a player put straight into water with `--at`
    never had a body pose, so `Player_MonitorAir`'s head is zero and he does not drown (faithful): drop him from above
    the water. Report line `agua nivel olhos cabeca submerso ar ondulacao borrao`.
  - Rigid bodies (`engine/rigid_body.h`, `RIGIDBODY` 0x160 bytes, object 0x1a, placement 0xd8; 34 on foot, all kind 1
    pendulums: Mayhew's paper lanterns, hanging cloth): wind, bullets (impulse dir x damage x 0.5 at the hit, axes by
    kind), a restoring impulse to vertical, angular drag, the pendulum capsule (`Collide_CylinderIntersect`), a map light
    carried along (param 3), the hit sound (param 4); kind 0 falls with drag (terminal 9.8 m/s) and settles (the
    original's restitution formula halves the normal velocity without reversing it). Quaternion scalar-first at
    the unaligned +0x64 (copied), orientation reset to identity at creation (quirk). Report line `corpos_rigidos ...`
    (`NF_LIST_RB=1` lists each); `g_rigid_body_stats`.
  - `GT_DeployMiniGun` (turret.cpp): firing the dismounted minigun 0x52 places a kind-0 turret where
    `Collide_PlaceObject` finds room (else the round is refunded).
  - `nf_loader_check`'s campaign line has a `polimento:` part (`mira_auto=desligada:a ligada:b`, `corpos=`/`pendulo=`,
    `relogio=`, `mira_laser=`, `metralhadora=`, `agua=`; docs/engine.md "Depois do porte"). Tests:
    `tests/test_aim.cpp`, `tests/test_rigid_body.cpp`.
- Effects (`engine/effect.h`): `EffectInfo` (23 materials x 0x88, `HEINFO_tag`) is copied from the
  ELF at boot like `weapon_data` (its +0 name pointer is zeroed: `TableCopy::data_field`).
  `Effect_Create(hit, obj, flags)`: 0x20 sparks (`Emitter_Create`) and debris, then 1 bullet,
  2 step, 0x10 laser, 0x80 body. Marks are `ATTACH_tag` (= the game's `Effect_tag`, 0x60 bytes)
  from `EffectList` (200, oldest recycled), hung on the hit room's or object's `attach` list (object
  marks in object space; `Effect_RemoveSObjs` returns them). Smoke is type 0xe (`GAS_tag`), its
  colour in `obj_tag::unknown_103` (r, g, b, a) which `View_SetupRenderModes_Tweak` turns into the
  draw's tweak. Effect models carry their own GS state in the 0x2d packet (A+D writes of
  `ALPHA_1`/`TEST_1`/`ZBUF_1`: flash and smoke additive without Z write, bullet holes subtractive);
  `psiSetUpColourBlend` is only the default. The screenshot report has a line `efeitos marcas N
  fumaca N detritos N rastros N balas N`.
- Pickups (`engine/pickup.h`, header comment): items are type-0x2f objects with a `PICKUPINFO`
  (0x40 bytes: fall velocity, matrix-minus-sphere offset, state 0 falling / 1 resting / 2 waiting to
  respawn, kind, item, count, switch channel, sound, respawn in 10 s units (0 gone, 0xffff stays),
  lifetime in ticks, text label, spin) in `obj->data`. Kinds (named from the game's own texts in
  `USATxt.dat`): 0 weapon (ammo if the class is already owned), 1 ammo, 2 code key (`BLData` +0x70c
  + item, `Player_EquipKey`), 3 armour (to 50 if below), 4 mission item (its own label and the
  channel), 5 invisibility (`BLData::visibility` = 0), 6 "007 Bonus" token (only once the mission's gold
  medal is recorded in player 0's profile: `PlrStats_HasGoldMedal`; the 50 tokens on the disc appear in
  `nf_loader_check`'s last pass, which loads every level with all medals set), 7-11 multiplayer weapon-set slots (`PickupMatrix`/`UseableGuns`, `kTables` rows). There
  is no health item. Placed items (placement type 0xf0, params 0-6) rest; `Pickup_CreateSimple`
  drops a weapon (`DroneWeap_DropWeapon` when a drone dies; the player's own only in multiplayer)
  that falls with `WldGravity` (floats in the zero-g 0700001b) and lives 2 min. `Pickup_Update` (the
  type's only `control_funcs` callback) gives the item to the first live player (state 1, not type
  0x12) within sphere radius + 1.1 m of its sphere centre with line of sight (`Pickup_Handler`); the
  item stays when nothing was taken (ammo full, armour at 50, the weapon's skin not loaded in the
  level). Items are tinted by the room light (flag 0x800, `obj_tag::color`, dark in dim rooms) and
  glists with 0x80000 pulse with `FlashMod` within 4 m of the camera; `Check_Target` (ported in
  `pickup.cpp`) computes `FlashMod` (stuck at 0 it drew the near items black). `MP_*`, `BOT*`
  and text stay stubs; guarded cases count in `g_pickup_guards`. `nf_loader_check` prints
  `itens: criados=N tipos=kind:count pegos=N/M inventário_mudou=N item_pego=centre(kind,item)` (the
  player stands on each item and its `Pickup_Update` runs; his inventory is restored afterwards) and
  `morte_ia: arma=W itens_soltos=N pousados=N queda=m` (an armed enemy is killed and its weapon must
  fall as an item); the screenshot report has a line `itens N perto x y z dist d tipo k item i
  estado s`.
- Destruction (`engine/break.h`, `engine/explode.h`, `platform/psi_shard.h`, header comments):
  breakables are type 0x20 (`BREAK_tag`: kind, strength, ignored bullet classes), destroyables type
  0x21 (`DESTROY_tag`: smashed glist = `lod` or the next entity, strength, blast radius, delay, in/out
  switch channels, explosion kind 1/2/other = scripts 0x6000027/0x600004f/0x6000052), hurt zones type
  0x27 (`HURT_tag`: path, speed, damage, channel, touch mask), explosions type 0x0f (`EXPLODE_tag`).
  Bullet damage arrives through the hit list (`HITDATA_tag::unknown_08`); `Collide_FilterBullets`
  drops bullets whose `weapon_definition_tag::stats` (+0x10) hits the object's mask (breakables always
  add 0x106). Glass (kind 2): at load `psiCreateBreakableData` walks box 0's DMA chain and keeps
  vertices (`SHATTER_VERT`, 0x40 bytes: pos, uv, GS-scale colour floats) and strip triangles
  (`BREAKTRI_tag`: texture = `Tex[i].dma`, three indices **relative to their batch**, an original quirk)
  in a 0x18-byte record hung on the 0x2d header's third word. `Break_Kill` splits each triangle
  (`ShatterPolyRecurse`: longest edge² down to clamp(dist²/2, 0.5, 100) from the hit) into shards
  (`SHARD_tag`, `ShardList`), positioned by `obj->pos` without the object's rotation (like the
  original); they wait dist x 15 ticks, fly along the shot for 25 ticks and fall. Non-glass
  breakables drop `Debris_Create_Loop` debris. Shards draw through `psiDrawShard`: the PC records
  world-space triangles (`PsiFrame::tri_vertices`, `PsiDrawCall::triangles`) that `collect_frame`
  turns into `DrawItem::triangles` (consecutive calls merged) and `Renderer::draw_triangles` draws with
  a dynamic vertex buffer, sprite shading (GS-scale colour, no tweak: the PS2 uses VU1 routine 0, so
  `DrawAllShards`' tweak alpha does nothing) and `psiSetShardRenderStates` (Z test, no Z write, 0x44).
  `psiDeleteShard` frees the chain at once (the original queues the field's address, which would free
  the middle of a freed node). Explosions: `Explode_CollisionHandler` spreads the damage once
  (`Explode_Propagate`, sphere mask 0xc0, damage x (1 - distance to the object's sphere / radius)):
  drones get message 9 with a stack `DroneImpact_tag` (+0x00 damage, +0x04 radius, +0x10 centre, +0x20
  source), the player `Player_Hurt`, breakables `Break_ApplyDamage`, destroyables `Destroy_Smash`.
  The fire, flash, light, smoke and sounds of an explosion are its effect script (0x6000052: 165
  frames, 37 streams), played by the real script player (`Explode_Create` writes the radius in
  `SCRIPTINFO::scale`, aligns `SCRIPTINFO::base` to the direction and lives `SCRIPTINFO::end` frames;
  `Explode_Update` runs `Script_Update` until it stops). `nf_loader_check` prints
  `destruicao: quebraveis= vidros= triangulos= destrutiveis= zonas= granada=radius/damage explosoes=
  atingidos= quebrados= cacos= desenhados= destruidos= vidro_alvo=x,y,z,yaw item_granada=` (a hand
  grenade's `Explode_Create` at the first breakable and 2 m ahead of the player, then 2 s of game);
  the screenshot report has a line `destruicao quebraveis N quebrados N cacos alive/created triangulos
  N explosoes created/alive destrutiveis N quebrados N zonas N`.
- Player statistics and score (`engine/player_stats.h`, header comment; docs/engine.md "Estatísticas e
  pontuação"): the whole `PlrStat_*`/`PlrStats_*`/`PlarStat_*` module. Counters in `PlrMissionStats` (8 players x
  `PLRMISSIONSTATS`, 0x38 bytes: detected, shots fired/hit, dispatched, disabled, surrendered, spawned, health, Bond
  moments, 007 tokens, timer) and `BondMoments` (channels 0x65-0x6e), zeroed by `PlrStat_ResetForMission`
  (`Mission_Init` on a mission's first level; `PlrStat_Init` at boot; `Player_RamSave/RamLoad` keep them across a warm
  restart). The loggers are called by the ported code (vision, drone death/knock-out/surrender, `NDrone2_HitDamage`,
  `Player_WeaponInitBullet`, `Destroy_Smash`/`SP_Update`, `Player_SetHealth`, `Trigger_Calc`, `Pickup_Handler`) and
  only count while `PlrStat_OkToUpdate` (mission status 0/1 or multiplayer); the timer (`psiGetTimeIn100ths`, real
  time) and spawned drones always count. A first Bond moment sets `BLData::bond_moment` = 200 (the spinning 007, HUD
  pane 1 sprite 16). The score tables come from the ELF (`kTables`: `HT_Level_Driving_Paris_ST`..`ScoringTable` = 12
  x `SCORETABLE_ROWS` (9 rows of 0x14, stride 0xb8), `ScoringTable` (12 x `SCORETABLE`, +0x18 rows pointer
  translated), `ScoringTableDifMul` 0/1/2). `PlrStat_GetScore(peek)` (returns the `SCORETABLE*` as `uint8_t*`) finds
  `Mission_BaseMapHCode`'s entry (7 on-foot missions 07000001/05/09/0c/11/14/1b, 5 driving 09xxxxxx fed by
  `NewScoresRef`, null in the port), fills the rows (accuracy = hits x 100 / fired, 100 with no shots; health 0 if
  status 3) and scores each row with a target: detections lose `detect_penalty` (0.03 if 0) per detection over the
  target; time = points x target / max(t, 1 s), uncapped (a `--win 1` run scores millions: faithful); 007 tokens all or
  nothing; others points x min(actual, target) / target; ceil with 1e-5 tolerance, fraction in hundredths clamped to
  [0, 1], sum accumulated in float; bonus = sum x the difficulty multiplier; with peek 0 also total, best and
  `DoneBetter` (defined in `menu_handlers.cpp`). Outside status 6 the points are zeroed. It runs with the EE's
  round-toward-zero (`_controlfp_s`, `#pragma fenv_access`), or the 1e-5 ceil would differ by a point on edge cases.
  The medal is `P_NFRESULTS_Handler`'s (port helper `PlrStat_MedalFor`: highest threshold reached, 0 none). Everything
  is static memory, so it survives `ResetMap_Load`/`Mem_Init`; `Mission_Init` leaves `BaseMap` and the status alone in
  the front end, where the results read them. `PlrStats_HasGoldMedal` = `Menu_HasMedal(BaseMap, 3, 0)`. Port-only
  guards (`g_player_stats_guards`): a Bond moment channel outside 0x65-0x6e or a player without `BLData`. The
  screenshot report has a line `estatisticas tiros acertos abatidos desacordados rendidos vistos gerados vida momentos
  fichas tempo parado | missao pontos bonus total recorde medalha` (`PlrStat_Describe`); `nf_loader_check` checks the
  copied table (`pontuação: 12 missões ...`), zeroes the stats before each level, logs the pistol bullets as
  `Player_WeaponInitBullet` would, advances `VBlankCount` with every game tick, prints `estatisticas=[...]` and
  `pontuacao_se_cumprida=[...]` (`PlrStat_GetScore(1)` in status 6, the table restored afterwards) and, in a last
  pass with every medal set, `fichas 007 com a medalha de ouro: ... total=50`. Tests: `tests/test_player_stats.cpp`
  and `pickup_bonus_token_needs_the_gold_medal`.
- Campaign completion (`engine/player_traverse.h`, `ssys.h`, `turret.h`, `copter.h`, `simple_script.h`, header
  comments; docs/engine.md "Campanha: o que falta para completar" and the sections after it): the objects the on-foot
  missions need are ported with the game's code. Traversal: ladders (placement 0x22 or a script entity of type 0x22,
  object 0x2d; touching one from the front puts the player in substate 1 `Player_Climb`: forward climbs 0.02 m per
  tick, past the top he steps off), the grapple (0x3a, object 0x51: with touch icon 2 the 0x50 gadget fires and
  `Player_SetGrapplePoint` + substate 2 `Player_SSGrapple` pull him to the point), wires (0x3e, object 0x2c: parameter 1
  is 0 rope, substate 6 `Player_Wire`, 2 zipline, substate 0xf `Player_Zipline`; the wire's channel, parameter 3, is on
  while he is on it), creep walls (0x3f, object 0x2b, substate 7), touch icons (0xfa, object 0x42: they set
  `BLData::touch_type`, which `Player_CollisionHandler` resets every tick and `Player_WeaponFiring` reads) and the
  third-person cameras (0xe7, `ThirdPersonCameras`, followed by `camera_tracking`, camera mode 0xb). `BLData` fields
  named by this work: `ladder` (the ladder, wire or creep wall in use), `ladder_top/bottom`, `climb_yaw`,
  `traverse_step`, `traverse_wait` (ticks before anything can grab him again), `grapple_point/speed/obj`, `rope`,
  `grapple_wait`, `move_locked`. Gadget targets: locks (0x2e, object 0x3a: kind 0 keypad = page 0x40000021 of menu 0x80000003, 1 laser (weapons
  0x4e/0x4f heat it), 2 decryptor only; all open with their key and, kinds 0 and 2, with the decryptor 0x56/0x57 that
  finds the four digits of `KeyCodes` (drawn at `Locks_Init` in `GF_LOCKS_INIT`) one by one into `GlobalVars`; opening
  sets channel parameter 5), the Q-Worm target (0x35, object 0x49: hit by weapon 0x58 or used, it reveals a code and sets
  channel parameter 1) and camera subjects (0xfd, object 0x48: a camera 0x54 projectile sets channel parameter 0).
  Turrets (0x27, object 0x36, `GUNTURRET` 0x100 bytes): two scene scripts (body and base) whose first streams register
  as flash, barrel and part; kind 1 automatic (channels: parameter 4 on and 5 off), kind 0 the mounted gun (200 rounds;
  use dismounts it into the 0x52 item); states 0 closed, 1 opening, 4 active (`GT_Track`, weapon 0x60 every 0.1 s),
  2/3 closing, 5 stunned (taser), 6 destroyed. Copters (0x2f, object 0x3b, `COPTER` 0x7c bytes in `CopterList`): every
  placement is a path of a group (kind 0 also makes the copter, 2 the exit path); hidden until channel parameter 6; it
  patrols, attacks a player inside a 45-degree cone (`Intersect_ConeSphere`, `COPT_COS/COPT_SIN` from its static
  constructor, ported in `copter.cpp` because the ELF symbols have no type) within 1 km and in sight (gun 0x61/0x71 or
  missiles 0x62/0x6d), takes damage on its nine parts by `Bits` (ELF table, `kTables`), flees by its exit path above
  299 x `DiffMod` (explodes in 07000012/0700000b) and sets channel parameter 7. Simple scripts (0xe2, object 0x25,
  `SIMPLESCRIPT_tag` 0x2c bytes): models that follow their path (loop, now, or waiting for their channel, a touch of
  the classes in parameter 2 or a use), stop at parameter 5, and with parameter 7 carry the room's `water_y`.
  `nf_loader_check` adds per mission level ` campanha: provisorios=N subestados= aparelhos= objetivos=channel:who,...
  objetos= canais_provisorios= travessia: <probes> stubs_jogador= bloqueios=` (`tests/campaign_audit.cpp`; "?" = no
  object sets that objective channel: a NIS event or another level; `--campanha` adds `provisorios_por_funcao=`,
  `stubs_carga=`, `stubs_jogo=`) and `bloqueios da campanha (fases):` at the end. The probes (2 s of game first, all
  state restored afterwards, the player in god mode): `escadas=up/held/total [escadas_fora_de_sala=N] escada=x,y,z,yaw(subiu fim_y)`,
  `tirolesa=`, `corda=`, `ganchos=ok/total gancho=`, `parede=`, `cadeados= laser= decodificador= teclado= cadeado=`, `qworms=`,
  `fotos=`, `helicopteros= viram_na_partida= atacaram= tiros= vencidos=`, `objetivos_ligados=` (objective channels the
  probes turned on), `roteiros= laco= esperando= com_canal= dispararam= andaram=`, `torretas= automaticas= abriram=
  tiros= danificadas= destruidas=`; their `x,y,z,yaw` work as `--at` for captures. Port-only counters:
  `g_traverse_stats`, `g_ssys_stats`, `g_turret_stats`, `g_copter_stats`, `g_simple_script_stats`. Tests:
  `tests/test_traverse.cpp`, `test_ssys.cpp`, `test_turret.cpp`, `test_copter.cpp`, `test_simple_script.cpp`.
- Security and the remaining gameplay objects (`engine/sensor.h`, `searchlight.h`, `hazard.h`, `gunimp.h`,
  `space_station.h`, the inverter in `trigger.h`, header comments; docs/engine.md "Câmeras de segurança, monitores e
  holofotes" and the sections after it; docs/port.md "Segurança"): security cameras (0x28, object 0x37, `SENSOR` 0x64
  bytes in `CameraList` unless parameter 5): sweep their path, see the player by the beam ray (`Sensor_SetBeam`, which
  also stretches the beam model, parameter 0, and turns the stand, parameter 7) or the cone with line of sight
  (`Sensor_InCone`); not while camera 4 is active; seen > 30 ticks: state 1 (follow with `Vec_Track`, beeps), after 2 s
  the alarm channel (parameter 3) is set every tick, lost > `FRAME_RATE_INT` ticks: state 2 (slerp back) and the alarm
  clears (state 0 clears it every tick); the channel of parameter 4 switches the camera off (state 3, LOD model).
  `Sensor_ApplyDamage` is empty in the game (a "destroyed" camera is a destroyable setting parameter 4). Monitors (0x30,
  object 0x38): use shows the group's first camera that is not off (`SENSOR::group`, parameter 6): the player's viewer
  loses its updater and gets the security camera's matrix every tick (`viewer_tag::camera`), the player is disabled and
  HUD panes 0/1 give way to 16; use again steps to the next camera of the group, after the last the player comes back
  (`Player_PositionCamera`); with parameter 1 = 0 one shot breaks the monitor. No render-to-texture: the renderer draws
  camera 0 as always (the tick interpolation cuts the jump; the instant mouse look is off with the player disabled).
  SSys countdowns (`SSysItems` items 1-4, the channel written by a script switch entity): 240 s with the voices of the
  ELF tables `Laser1.134`/`Laser2.135`/`Cam1.132`/`Cam2.133` at `MIN3`..`MIN01` (`kTables`), then the channel goes off.
  Searchlights (0xde, object 0x22, `SEARCHLIGHT_tag` 0x40): up to five parts joined to the lamp (kind 1) through the
  room; the spot (kind 2) owns a kind-2 light (`light_tag::obj`) and is moved to where the lamp's 100 m ray hits; state 3
  off until channel parameter 1, 0 sweeping (a circle in the arc of parameters 4/5), 1 following (the spot within 2 m
  of the player; alarm parameter 3 set every tick, never cleared by the lamp), 2 shot (parts and light removed); channel
  parameter 2 puts it out for good. Mines (0xfe, object 0x4b): any object in the hit list explodes them
  (`Explode_Create`, inline in the original). Shooters (0xd2, 0x4e): one shot of weapon parameter 1 when channel
  parameter 0 turns on. Inverters (0x41, 0x53): channel 0 on clears channel 1 every tick. Quakes (`Apocalypse`, 0x4a,
  0x54): rumble, `viewer_tag::shake` of camera 0 (`Camera_Update` moves the camera by `Rand_FRand_MVar2_Vec`, between
  -shake/60 m and 0 per axis, each tick: 07000016's quake ~1.5 cm per frame) and `Player_SetFlashBang` for parameter 1
  seconds. The mounted gun
  (`GunImp`, 0x34, 0x47; `TurretGuns` from the ELF, entry 11 in single player): use mounts it (substate 0xc, frozen,
  camera mode 0xe, FOV 30 degrees), the sticks aim (pitch -90..+45 degrees), fire every `TURRETGUN::delay` ticks, heat 2
  per beam shot and overheat above 200; `PositionBeam` (ported with it) places beam models. The space station
  (0700001b): `Create_SpaceLaser` (charges every 10 s at the player, fires weapon 0x6b, after its countdown sets channel
  99), `Create_SpaceMissile` (arms after its delay, `MissileDeploy` for HUD pane 20, launched or sabotaged by channel
  1-8; the cases of `SpaceMissile_Update` come from the jump table 0x002fcc30). The capture report has a line
  `seguranca cameras v/s/r/d alarmes N monitores N mostrando x,y,z(grupo_g)|- holofotes v/s/q/a minas N explodidas N
  canhao ...|- misseis a/s/l` (`Security_Describe`); `--channel <hex>` (debug, repeatable) sets a channel right after
  the load. `nf_loader_check` adds ` seguranca: cameras= com_alarme= viram= alarmes= reagiram=personagens:,gerados:,
  torretas:,canais: espera= ligou=channel(who)+... camera=x,y,z,yaw monitores= mostraram= imagem= painel16=
  cameras_vistas= voltou= holofotes= acesos_a_forca= varrendo= manchas= acharam= alarmes= seguiram= iluminam= ...
  minas=N(de M) explodiram_tocadas= explodiram_baleadas= canhao=montou:,tiros:,superaqueceu:,desmontou:
  atiradores= tiros= inversores= tremores= tremeram= estacao: lasers= cargas= tiros= misseis= armados= lancados=
  sabotados=` (`tests/campaign_audit.cpp`; consumers now include turrets, sound triggers and emitters; `NF_CANAL=<n>`
  lists the placements with n in a parameter). Port-only counters: `g_security_stats`, `g_searchlight_stats`,
  `g_hazard_stats`, `g_gunimp_stats`, `g_space_stats`. Tests: `tests/test_security.cpp`.
