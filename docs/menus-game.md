# The game's menus (Original style)

Menu system, animated pause background, front end, dossier and cheats, codename options, memory card, PC text overrides.

_Moved verbatim out of `AGENTS.md` so that file stays short. English on purpose (the in-repo exception to the
Portuguese docs rule, as for AGENTS.md itself). Section names below are cited from code comments and other docs;
`docs/README.md` maps every name to its file._

- Menus (`engine/menu.h`, header comments; docs/engine.md "Menus"; file format in docs/formats.md "Menus
  (item tipo 8)"): the menu file is the pack's type-8 item (`08000001` in every level: menu 0x80000002
  with the pause page 0x4000004b, the controller-disconnected warning 0x4000002f and five more, menu
  0x80000004 = end mission 0x40000042, and menu 0x80000003 with one page; `08000002` in the front end
  07000048: 52 pages of menu 0x80000002), kept by `MenuManager_Load` (`file_start`; port-only
  `g_menu_file` = its hash). `MenuManager_Create(menu, page, player, index, close_action, pause_sounds,
  status)` reads the file's records into manager `index` (`menu_manager[5]`, `M_MANAGER` 0x1d8 bytes;
  `status` 2 controller-disconnected warning, 3 pause, 4 end mission, 5 front end): every page of that
  menu with its controls (platform byte 0 or 3 only), scripts, keyframes, messages and component sets,
  then shows `page`. Everything is an `M_CONTROL` (0x94-byte header, type at +0x7b: 1 button, 2
  checkbox, 5 label, 6 list, 7 manager, 8 page, 9 radio, 10 scroll bar, 12 text box, 13 window, 200
  memo, 0x72 sub-control). Messages go through `__Menu_SendMessage` (by type, unhandled ones to the
  owner); UI events (0x4b select, 0x4c page enter, 0x4d leave, 0x49 changed, 0x4e/0x4f focus, 0x50 page
  tick, 0x5d/0x5e other buttons, 0x5f back) reach `Handler_HandleMessage`, which calls the handler
  registered for the control's id (`kHandlers` in `menu_handlers.cpp`, 103 ids from the ELF's table;
  unported ones are a null entry that counts `pending_call(name)` and returns 0 = not handled).
  `Game_Run` runs `MenuManager_Update` (input through `Menu_InputAction`, scripts, the page tick) and
  `MenuManager_Monitor` (closes a menu on its close action; every 10 ticks outside the front end checks
  the pads and swaps the menus for the warning page); `Player_Update` opens the pause on Start. Menus
  draw through the 2D layer on camera 7 (`Menu_CreateSprite`; file coordinates are 640x480,
  `FixupResolution` maps them to the PS2 screen), so the HD layer sees them like the HUD. Pad buttons on
  the keyboard: Enter = Start (actions 25 and 30; opens/closes the pause, and selects in menus with
  status > 3; Esc also: see "Input"), Space = X (25 and 31, select), Tab = circle (33), Esc or Backspace = triangle
  (34, back; at the top of the pause, port-only, it closes the pause),
  arrows/WASD = d-pad (26-29), E = square (32, `menu_square`: the dossier on the mission map and the results, "Create"
  on the codename wheels; the same key as the Modern map's DOSSIER tab, `menu_tab_next`; nothing else in the menu group
  uses E and the square action is read only by the menu controls, so in play E stays "use"). Port-only pages and items: build them on the same
  structures (`Page_Init` + `Manager_SendMessage(0x43)`, controls from a `NEW_CONTROL` through
  `Manager_SendMessage(0x42)`, components of a loaded set) and register their handler with
  `Menu_PortRegisterHandler(id, name, fn)`; registered ids take precedence over the game's table (a port
  handler can also replace a stub), and new ids should follow the disc's (pages after 0x40000053,
  controls after 0x10000244). `Menu_Describe` is the screenshot report line `menus status S criados N
  fechados N paginas N controles N | gerente i pagina X foco id/tag`; `nf_loader_check` prints `menus:
  arquivo= aberto_no_jogo= pausa=pages/controls pausou= foco= fechou= despausou= fim=pages/controls
  linhas= fechou=` per level (`menu_principal pagina= paginas=` in 07000048: after its 2 s of game the front end
  stands on Press START, 40000009), run last with the Rand
  seeds, `GameState` and stub counts restored, and `guardas_menus:` when a guard fired. Test fixtures
  that open menus must call `menu_debug_power_on`/`menu_handlers_debug_power_on` and `MenuManager_Init`
  after the 2D lists, and clear `glb_players` if no player exists (`P_ENDMISSION_Handler` calls
  `Player_RamLoad`).
- The animated pause background (`platform/psi_woman.h`, header comment; docs/port.md "O fundo animado da pausa";
  found by the nightfire-cxbx study, docs/cxbx.md 3.1; ported from the PS2 MIPS on 2026-10-13): the image of the pause
  and end-mission panel, texture 0x030000db (label 0x10000184, additive, alpha 0x50), is not the image stored in the
  pack (blurred party lights and a man raising a glass: never shown on the PS2). At load `psiPreGameRun` ->
  `psi_woman_pack_textures` (the part of `CreateSpaceAndPackTextures` 0x0011dcf8 that gives it the fire texture
  0x030000da's palette and zeroes it: black until the first frame); while the game is paused `Game_Run` calls
  `psiDecompressWoman` (0x001202a8): `skipit.288` (2, static) counts down `PS2FramesToSkip` (the port leaves it 0: it
  counts as 1), so one frame every other tick at 60 Hz (30 per second); each frame is a 128x128 RLE (the pack's
  type-16 item, `PS2SetUpWoman`: alternating zero runs and blocks of copy/zero runs, big-endian u16 counts) copied from
  the fire, whose source scrolls with `WomanFrame` (two rows and one column per frame), and frame 348 goes back to the
  first (the Xbox holds the last one 240 ticks, the PS2 does not): a woman's silhouette turning and aiming a gun, filled
  with moving fire. On PC there are no VRAM spaces: the texture's pixels and palette are the `pstex_tag` heap copies (the
  fire alone fills its 128x256 space, which the PS2 leaves unconverted, so it is the linear texture); `Conv8to32` is not
  ported (the GS reads the linear image) and the backend swaps the texture: `PsiGfxBackend::update_texture` ->
  `RuntimeGfx::on_texture_update` (`decode_texture_frame`, no per-frame allocation) -> `Renderer::update_texture` (the
  facade: the slot's level 0 + mips; D3D11 `UpdateSubresource` + `GenerateMips`, Metal through the upload command buffer
  or, with a frame being recorded, a blit in the frame's command buffer, in order; an empty slot or another size is a
  `set_texture`; the slot's HD replacement is dropped) and the D3D9 mirror. The HD 2D layer no longer replaces 0x030000db
  (decided 2026-10-13: the static SVG drew an image the PS2 never shows; removed): the animation shows with it too.
  Visible in the Original pause and end mission; the Modern style hides the game's panel (the animation runs under it,
  captures unchanged); the front end has neither texture. Report line `fundo_pausa quadro Q proximo P decodificados D
  trocas T preparos R textura X guardas G`; `nf_loader_check` ends with `fundo animado da pausa: 33 fases, 33 ciclos de
  348 quadros, bytes lidos 88638-88638 ...` (each level, after the menu test, 696 paused ticks from frame 0 come back to
  the start). Guards (`g_psi_woman.guards`, 0 on the real data): no item, a missing texture or other sizes, an RLE past
  the frame or the item. Tests: `tests/test_woman.cpp`, the `textura_trocada` scene of `nf_render_check`.
- Front end (`engine/menu_frontend.h`, header comment; docs/engine.md "Menu principal"; docs/port.md "Menu
  principal"): `nightfire.exe` without `--level` keeps the boot's front-end request (07000048) and the game runs its own
  single-player path, every page drawn Original with `--menu-style original` and as the Modern front end otherwise (`src/ui/modern_front.h`,
  see "Modern menu style"; the same handlers decide): 0x40000034 language (`P_LANGUAGE_Handler`: no choice in the US version,
  `Txt_SetLanguage(LanguageToLoad)`) > 0x40000048 memory card at boot (`P_PS2MEMCARDINIT_Handler`,
  `psiDoBootupCheck`) > 0x40000032 intro movies (`P_INTRO_Handler`) > 0x40000009 Press START (`P_START_Handler`; the
  legal text and 240 ticks without input the first time; 45 s idle shows 0x40000035, `P_ATTRACT_Handler`) > 0x4000004a
  (`P_PARISENUM_Handler`: looks for a profile on the card) > 0x40000043 (`P_ESTHERO_Handler`, a movie) > 0x40000002
  main menu (`P_MAIN_Handler`; `C_GONIGHTFIRE` 0x40000025, `C_GOCODENAMES` 0x4000001b, `C_GOMULTIPLAYER` a port-only
  "not available yet" box, `PcText::FeMultiplayer`). Campaign: 0x40000025 codename wheel (`P_NFSELECT`, `C_SBNFCN`: 0
  "New Codename" > the keyboard, 1 "Play without saving" > the warning box 9 > OK, 2+ a card codename, read with
  `LS_Load`) > 0x40000023 difficulty (`P_NFDFCTY`, `C_SBNFDFCTY`: `GameState.difficulty` from the `difficulty`
  table) > 0x4000001c mission map (`P_NFMAP`, `C_SBNFMAP`: `sp_level` wheel; a mission sets `GameState.load_file`,
  `ResetMap_LevelToLoad(level, 0, 0)` (with the intro movie code), the fade, and closes the menu). Codenames:
  0x4000001b (`P_CNSELECT`, `C_SBCNSELECT`: edit, Y create, X delete with the card's question), 0x40000020 on-screen
  keyboard (`P_CNNAME`, `C_KEYBOARD`: 0-9, A-Z, space, Del, End; up to 8 characters; the first key clears the
  suggested "BOND"; End checks `Menu_IsValidCodename` (trimmed, uppercase, not containing "NEW CODENAME"/"DEFAULT"),
  `PlrStats_ResetScoring` and saves a new profile, then 0x4000001d), 0x4000001d codename menu (`P_CNMENU`,
  `C_SBCNOPTIONS`: Secret Unlocks (the keyboard in code mode, `Menu_SpecialCodenameCheck`), the option pages,
  "Save Codename" (saves, then the page in the wheel's tag: 0x40000025 or 0x4000001b); see "Codename options"). After
  creating a codename the game shows "Controller Setup" (0x40000022). Wheels (`Menu_UpdateWheel`,
  `Menu_UpdateCodenameWheel`: a tiny scroll bar with the focus plus five labels, tags 0-4, the middle one current;
  items are `M_ITEM`, 0x18 bytes: image, name, text, value, enabled, locked text) and the iris
  (`Menu_StartIris/PlayIris/ChangePageCloseIris`: images 030000bf-c3 every other tick, the page change 10 ticks
  later). The profile in use is `ls` (`MENU_LS`: active operation, op 0 load/1 save/2 list/3 delete/4 list first, done,
  stale list, slot 0/1 the defaults `def_codename` (copied from the ELF), 2+ card, 999 none/new, name, next page);
  `Menu_UpdateMessageBox` runs one tick of the operation and `PS2_DoCardFlow` shows the card box 0x4000002a (opened
  only while the card shows a message; it stays at least 60 ticks outside the name, codename-menu and results pages;
  its end sends 0x6a to the page below, which is how a loaded codename goes on). Quirk kept: a save without
  `ls.can_save` (set by the main menu) or with an empty name leaves `recurse_160` set and the card stops answering.
  Movies (see "Movies"): the movie pages (`P_INTRO`, `P_ATTRACT`, `P_ESTHERO`, `P_TRAILER`, `P_FMVPLAYER`,
  `P_WINGAME`) play their movie and wait for `psiMovieFinished`; the pages' background loops play behind them. Driving
  missions (09xxxxxx, DRIVING.ELF): `C_SBNFMAP` > "LOADING..." > `ResetMap_LevelToLoad` > `GF_LAUNCH_DRIVING`; after
  `psiLaunchDriving` (a stub) `GameFlow_Main` calls `Menu_PortDrivingSkipped` (port-only): the mission counts as done
  without a medal (`Menu_SetLevelBonus(level, 5, 0)`, the next one unlocked) and the front end reloads on the map
  with a notice box (`PcText::FeDriving`). The handler table entries are filled in `kHandlers`; the rest of the
  front end (multiplayer, `P_FMVTEST`) stays null. The dossier and the cheats: see "Dossier and cheats". `main.cpp` skips video frames during
  `GF_LOAD_MAP` (the previous level's structures are gone; in 07000048 `glb_viewer` is only cleared at load step 3).
  Tests: `tests/test_frontend.cpp`.
- Dossier and cheats (`engine/menu_dossier.h`, `engine/menu_cheats.h`, header comments; docs/engine.md "O dossiê" and
  "Trapaças e a página de depuração"; docs/port.md "Dossiê" and "Trapaças"): square (message 0x5d) on the mission map
  (`C_SBNFMAP_Handler`, through the iris), the results and the bonus page opens the dossier 0x4000002b
  (`P_DOSSIER_Handler`, wheel `C_SBDOSSIER_Handler` over `ds_options`): records 0x4000003a and rewards 0x4000003b at once
  (`P_DSRECORDS/DSREWARDS_Handler`: a radio over the 12 `sp_level` missions on GameState +0x48; `C_RBDSRECORDS_Handler`
  shows `PlrStats_GetLevelTotals` best and row 0 (Bond moments), the kind-4 rewards owned and the best medal with its
  image; `C_RBDSREWARDS_Handler` the four `Menu_GetLevelBonuses` rewards; a medal or reward only counts with every lower
  medal), gadgets 0x4000003c and weapons 0x4000003d after the iris (`C_SBDSGTSCROLL/DSWPSCROLL_Handler` wheels over
  `ds_gadgets` (14) and `ds_weapons` (27), copied from the ELF with `ds_options` in `kTables`, plus the upgrade line;
  `P_DSWEAPONS_Handler` swaps the pistol item by `Menu_GetObjectUpgradeLevel(0)`, `P_DSGADGETS_Handler` the Shaver image
  by `VIDEO_FRAME_RATE`). The pages show 2D images (150x150 labels, like the mission map): no 3D model, no special
  camera. In the Modern style the dossier is a view of the Modern front end (`src/ui/modern_dossier.h`, see "Modern menu
  style"): the map's DOSSIER tab and the results' DOSSIER row and tab press square (`kMmSquare`) as before, and back
  returns where the game returns (the map or the Modern results). The `C_CHCH*` checkboxes live on page 0x40000007 of the in-game menu file
  (`08000001`), created with every pause and never shown by the retail game (no code or script builds that id;
  `ComboKeysList` stays empty); each handler shows its global on 0x51 and writes it on 0x4b (the table is in
  docs/engine.md): `CheatInfo` +0 god mode, +4/+8 all weapons, `hud_state` (all 22 panes), `switch_SHOW_COORDS`,
  `DrawInfo[1]`/`switch_CONFIG_WIDESCREEN` (on PC the window sets the aspect), `switch_NO_DRONES` (inverted),
  `switch_BLIND_DRONES`, `Drone_DummyPlayer`, `switch_AllowFreeze`, `SoundInfo[0]` (music volume; `SoundInfo` is set by
  `bootup_bootup` now), `switch_ForceDrawAll`, fly (`debug_scanmode`, substate 5: `Player_SSScanMode`), zero-g (`Set.214`,
  substate 9: `Player_ZeroG`), `menu_unlock_everything`; `bDebugControls`, `bDebugLockup`, `bTweakBrightness` and
  `Drone_DebugSpr` are read by nothing. Port-only: the checkbox names (`PcText` Dbg*, the disc has "1"), the six rows of
  the empty 0x4000004c list (`P_CHEATMEDAL_Handler` wrapper; `medal_from_cheat` is read by nothing), `MenuCheats_Install`
  (main.cpp after `MenuPc_Install`; tests after `menu_handlers_debug_power_on`), `--debug-menu` (F9 in a level:
  `Menu_PortShowCheats`, pause + the page pushed over it) and `--unlock-all` (debug: `Menu_PortUnlockAll`, every
  mission won with platinum through `Menu_SetLevelBonus`, copied into both `def_codename` slots; a card profile keeps
  its own; the upgrades also apply with `--level`: 07000005 starts with weapon 8, the upgraded pistol, instead of 2); guards in `g_menu_cheat_guards` (a player cheat without a player). The screenshot report has `dossie ...`
  and `trapacas ...` lines. Retail unlocks are the medal bits (rewards, upgrades), the 007 tokens (only with the gold
  medal) and the "Secret Unlocks" codes (`Menu_SpecialCodenameCheck`, see "Codename options"). The page's other
  controls (the level list, "Previews", the tweaks) are in "Codename options". Tests: `tests/test_dossier.cpp`.
- Codename options (`engine/menu_options.cpp`, `menu_secret.cpp`, `menu_tweaks.h`, `platform/game_options.h`,
  `platform/psi_sound.h`, header comments; docs/engine.md "As opções do codinome"; docs/port.md "Opções do codinome"):
  the codename menu's wheel (`C_SBCNOPTIONS`) opens the game's own pages, drawn Original and run by their handlers:
  "Controller Setup" 0x40000022 (`P_CNCONTROLS`, radio `C_RBCONTROL`: the 8 style names, the drawn pad's labels and
  lines per style through `Menu_DisplayControllerStyle` (labels `base+1..+13` of each style, lines 0x10000061 by tag bit),
  circle toggles "Inverted"/"Normal", X writes `PlayerSetting::style` (`Menu_ChangeControllerStyle`) and `invert_look`),
  "Advanced Options" 0x4000002d (`P_CNOPTIONS`: radios for `PlayerSetting[0]` +9 vibration, +1 auto aim, +8 crosshairs,
  +4 crouch and +3 manual aim (Toggle 1 / Hold 0), +0xa weapon auto switch, +0xc flashing objects (On 2 / Off 0), +0xb
  HUD always on (On 0 / Off 1)), "Multiplayer Options" 0x4000002e (`P_CNMPOPTIONS`: the codename's MP radar
  `MPSettings` +0x28, handicap +0x2c, `autoaim_mp`; profile only), "AV Options" 0x40000031 (`P_CNAVOPTIONS`: music and
  effects volume bars 0-20 = volume / 5, live while on the page, subtitles `DrawInfo[2]`, split screen `DrawInfo[0]`,
  speaker `SFXSetMode` 0/1/4, widescreen `DrawInfo[1]`, "Screen Adjust" 0x40000047 (`P_SCREENADJUST`, bars
  `C_SBSCREEN`: `psiAdjustScreenPos`, x by 12 up to +-0x1b0, y by 4 up to +-0x30), "Restore Defaults", "Credits",
  the trailer). On these pages X on any control confirms the whole page and back discards (the AV volumes return to
  the old values); quirk kept: the widescreen radio is not cleared, so each visit from the codename menu adds another
  On/Off pair. Widescreen, split screen and the screen position are stored only (the window sets the
  aspect, Hor+; there is no TV overscan): they reach `DrawInfo`, `psiSetScreenPos` and the profile, nothing in the
  renderer reads them (decided with the user); the speaker mode reaches the sound driver (mono: no phase-inverted
  rear voice). Volumes: `SFXMusicSetVolume/GetVolume`, `SFXSetVolume/GetVolume`,
  `SFXSetMode/GetMode` keep the driver's own values (`MusicMasterVolume` 70, `SfxMasterVolume` 100, `SFXModeNumber` 1:
  the AV page, the GSET block and the ini use these; `SoundInfo[0]` is the music cheat's separate copy) and send
  the driver's commands (heard at once: see "Audio"). Credits 0x40000030 (`P_CREDITS`; from AV Options, or after `P_WINGAME` back to the main
  menu): a new line every 14 ticks at y = 0x200 over 26 reused label pairs, all rising 2 px per tick, the music fading in
  the last 50 lines; `Menu_SetupCredits` builds the 578 lines from `CreditsSource`, which `game/menu_tables.cpp` takes at
  boot by running the ELF's own `Menu_SetupCredits` (22 KB of code) in the MIPS interpreter (labels kept as labels,
  `.rodata` strings copied). "Secret Unlocks": `Menu_SpecialCodenameCheck` (52 codes: mission masks and `bonus` bits,
  the XOR ones undo when typed again, the weapon upgrades through `Menu_UpgradeCheat`); `nf_loader_check` runs the ELF's
  function in the interpreter for every code and three input states and compares (`codinomes especiais: 162 de 162`).
  The debug page 0x40000007 (only with `--debug-menu`/`--open-menu-page 40000007`; see "Dossier and cheats") also reaches
  `P_TWEAKS` 0x40000044 ("Total Score:": `DroneDamage_*`, `DroneArmour_*`, `Plr_DMod_*` on bars, X saves, square goes to
  `P_TWEAKS2` 0x40000046 with `DroneFiring`), "Previews" 0x4000000c (`P_NIS`, list `C_NIS`: 70 NIS entries; a script
  loaded in the level plays over the paused game) and the level list (`C_LBPMMAP`: only "Main Menu" on the disc); both
  lists come from the ELF at boot (`menu_tables`, their 0x51 code run in the interpreter). Game options and
  `nightfire.ini` (`platform/game_options.h`): each value lives in its game location (`PlayerSetting[0]`, `DrawInfo`, the
  SFX values) with accessors `nf::game_option/set_game_option` (menu units: on = 1); the ini remembers the ones with a PC
  meaning: `[controls] vibration/pad_style/pad_invert_y`, `[ui] subtitles`, `[game] auto_aim, crosshairs, crouch,
  manual_aim (toggle|hold), weapon_auto_switch, flashing_objects, hud_always_on, music_volume, effects_volume`.
  Precedence: (1) at boot the keys the ini has override the PS2 defaults (`psiInput_Init` -> `game_options_apply_ini`);
  (2) a card codename read (`LS_LoadPlrSettings/LS_LoadGlobalSettings`) brings its own options, as the game does, and the
  ini does not change (`game_options_rebase`), except the music and effects volumes the ini knows, which are the
  machine's and win over the codename's (`game_options_codename_loaded`; user report 2026-10-12: lowering the volume in
  the options and then picking a saved codename brought it back up); (3) the default profiles ("New Codename", "Play without saving", "Default":
  `Menu_MapDefaultCodename`, and the subtitles `Menu_WillRunMiniMission` turns off in the US version) take the ini's keys
  over `def_codename` (the ini plays the role of the default profile the PS2 loses at power-off); (4) a change made in
  any menu (a difference since the last rebase, seen every tick by `game_options_sync` at the start of
  `psiInput_MapInputs`, and by `nf::persist_controls` before it writes: `game_options_note_changes`) becomes the ini's
  value and is written at once; only the changed option is written. The file only gets the keys the ini knows (read
  from it, or changed in a menu), the three `[controls]` ones included (`save_game_options` writes them, not
  `save_controls`): saving another setting (mouse speed, a key) no longer writes the style, inversion and vibration in
  force. Before, `pad_style = 0` went out with any controls save and the default profiles then started in style 0
  (NightFire) instead of `def_codename`'s 7 (Classic Bond); an ini that already has the key keeps using it. All of this
  only with `nf::g_controls_persist`: without an ini to write (captures without `--config`, tests) the port behaves as the
  PS2. The screenshot report has `opcoes_jogo ...` (values; `*` = the ini knows it) and `olhar` (`BLData::pitch`).
  Tests: `tests/test_options_pages.cpp`.
- Memory card and saved profile (`platform/psi_card.h`, `engine/loadsave.h`, header comments; docs/port.md "Cartão de
  memória"): the game's `HandlePS2CardState` + `MemCard_*` state machine is ported with the libmc calls (`sceMcOpen`,
  `sceMcWrite`, `sceMcGetDir`...) on an `nf::PcCard` (`FolderCard`: a folder, `saves\` next to the exe or
  `--save-dir`; `MemoryCard`: tests, `nf_loader_check`, captures without `--save-dir`); each operation completes at the
  next poll (`PS2PollMemoryCard`, every front-end menu tick). A profile is a folder `BASLUS-20579<NAME>` with the icon
  (`007.ICN`, the front-end pack's type-15 item), `icon.sys` and the data file `BASLUS-20579<NAME>`: the `LS_*`
  blocks (`SaveIFFBlocks` from the ELF: PLRS player options, MSSN unlocked missions + each mission's record and Bond
  moments + game finished, MPSG, GSET volumes/language/subtitles/split screen/screen position, CHET, BNUS the 64 medal
  and bonus bits) and their `crc32buf` (1026 bytes); the game checks the folder after saving (5 entries, 78 KB) and
  the crc when loading ("data corrupt"). Overwriting asks (the game's question), deleting asks. `saves/` is in
  `.gitignore`.
- PC text in place of PS2-hardware text (`engine/pc_text.h` "Textos do jogo trocados no PC", docs/port.md "Textos do
  PC no lugar dos do PS2"; port-only): `kLabelOverrides` (`engine/pc_text.cpp`, 25 rows, en + pt by `[ui]
  language_pc`) maps the `USATxt.dat` labels that talk about the memory card, the DUALSHOCK®2 and the multitap (the card
  messages 0x267-0x27c and 0x3e6/0x3e7, the controller 0x3c0/0x3c9, the multitap 0x10000ba/0x10001df) to PC text
  ("Saving data. Please do not close the game.", "Controller 1 is disconnected."). `Txt_BindLabel` consults it
  (`PcText_GameLabel`) only with `SelLang == TXTLANG_USA`, so it reaches the Original boxes and the Modern dialogs
  (which read the box's memo); the game file is untouched. Guards: the game string must contain the row's `match`
  (another file version passes through) and the PC text may only use a prefix of the game string's conversions
  (`PcText_FormatPrefix`: the game uses it as an `snprintf` format with the original's arguments, slot "1" and 82 KB;
  `%.0s` swallows the slot). `nf_loader_check` checks every row against the real file (`textos do PC: 25 de 25`).
  The port-only Modern titles follow: the card box title is "Save data" (`FeCardTitle`), a saved codename's tag
  "Saved" (`FeTagCard`), the listing "Reading save data…" (`FeListing`). The boot check page 0x40000048 keeps the
  game's flow: with the folder always ready the check ends at once and its box never stays on screen.
