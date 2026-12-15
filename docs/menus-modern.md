# Modern menu style

The port-side Modern UI: tokens, kit, screens, the bridge to the game's menus, front end, dossier.

_Moved verbatim out of `AGENTS.md` so that file stays short. English on purpose (the in-repo exception to the
Portuguese docs rule, as for AGENTS.md itself). Section names below are cited from code comments and other docs;
`docs/README.md` maps every name to its file._

- Modern menu style (`src/ui/modern_ui.h`, `modern_kit.h`, `modern_input.h`, `modern_options.h`, `modern_pause.h`,
  `modern_end.h`, `src/engine/menu_modern.h`, `src/render/ui_modern_draw_d2d.h`, `ui_modern_app.h`, header comments;
  **docs/design.md** is the design system, docs/port.md "Menus no estilo Modern"; port-only): `[ui] menu_style =
  modern|original` (`nf::MenuStyle` in `VideoSettings`, default modern; `--menu-style`; a "Menu style" row in
  INTERFACE in both styles, applied with the other pending options and effective the next time a menu opens).
  Original = the game's menus as ported + the tabbed PC page (unchanged, pixel-identical). Modern is a port-side UI
  drawn with Direct2D/DirectWrite at window resolution, always (independent of the HD 2D layer; without Direct2D the
  Original style stays), inspired by 007 First Light's menus. It covers the **pause** (with the PC options as a
  tab, and SCORE in single player too), **mission failed**, the **results**, the **front end's single-player path** (with
  the **dossier** and the **credits**) and the **controller-disconnected** warning; the codename's multiplayer options,
  the screen adjust and the driving controller page stay the game's pages, drawn Original. Pieces:
  **tokens** (`Tokens`: colours, `TextStyle`s in Rajdhani 300-700 with tracking and caps, the spacing grid, motion
  durations and cubic-bezier curves) with C++ defaults overridable by `hd_ui/design/tokens.json` (`parse_tokens`,
  read at start; the report line `moderno ... tokens` says if it failed); the **canvas** (`make_canvas`: a
  1920x1080 virtual canvas scaled uniformly, height-fit with side margins on ultrawide, width-fit on 4:3;
  `left/right/top/bottom` are the window edges in canvas units for full-window elements); **motion**
  (`curve_eval`, `Tween` that continues from where it was when retargeted; real time per video frame, the ticks'
  clock in captures); the **draw list** (`DrawList`: fill, stroke, line, text with style/align/wrap, ellipse, ember
  glow clipped above a line, radial vignette, gradients, chevron, padlock, diamond, Xbox glyph SVG, clips) built by
  the **kit** (`modern_kit.h`: background, `TabBar` (with locked tabs), `CategoryList`, `BigMenu` (the large caps
  list of the reference's main menu: focused row gold with the square marker, the inline sub-title and the
  underline), `FocusMark` = gold underline + ember glow animated between rows, row label/hairline/section, dropdown
  value + chevron, toggle, slider (`slider_track`), radio option, info, locked, action, scroll indicator, key cap
  and prompt icon, `PromptBar`, `draw_description` (returns where its text ended), `Dialog`, `Toast`;
  `text_width`/`wrap_lines`/`fit_style` use the `Measure` callback, DirectWrite in the exe and `estimate_width` in
  tests). **The game's menus stay the game's** (`engine/menu_modern.h`): the game opens them (`Player_Update` the
  pause 0x80000002/0x4000004b status 3, `Mission_Update` mission failed 0x80000004/0x40000042 status 4, the front end
  07000048 the results 0x40000036 with stats 0x40000037 and bonus 0x40000038, status 5) and its handlers decide;
  `MenuModern_Snapshot()` reads manager 0 (the page, the page under the message box 0x4000002f or the front end's
  card box 0x4000002a (its memo 0x100000fb and answers 0x100000fc: saving the profile after the results), list rows with the
  file's spaced letters collapsed, labels and tab buttons, the open confirmation: pause list tag 0xd with question
  tag 0xc or the message box; objectives through `Mission_*` (visible ones in `Mission_ObjectiveState` order, then
  the hidden ones, states 0/1; `MenuModern_ObjectiveState`: hidden/active/done/failed); the button map list tag 10;
  mission name/description from `sp_level` +4/+8, level from `MissionData`, difficulty `GameState` +0x28 (1
  Operative, 2 Agent, 3 00 Agent: label 0x14c + d); the fail reason `Mission_FailLabel`, "Killed In Action" 0x2fe on
  death, or the failed objective; results labels, stats list 0x10000022), in UTF-8 (CP1252 converted). Choices go
  back as the game's controls would produce them: `MenuModern_Request` queues `Tab` (the manager cursor on the tab
  button: `Page_Update` sends 0x4f/0x4e and `C_GCPAUSE_Handler` builds the panel), `Pick` (list 0x1d, as up/down: 0x49
  to the owner) and `Press` (a PS2 button for one tick through `Input_SetAction`: Start 0x1e, X 0x1f, square 0x20,
  circle 0x21, triangle 0x22, read by the controls' updates and `MenuManager_Monitor`), run by the port tick hook
  `Menu_SetPortTick` (`MenuManager_Update`, right after `Menu_MouseUpdate`; installed by `ModernUiApp`, a no-op with the queue empty, as always in the Original style; a Tab or a
  Press ends the tick; `kMmAnyTag` picks the first list of an id). RESUME = row 0 of list tag 6 + X; Start/Enter/back
  at the top = Start (the Monitor closes and unpauses); RESTART/QUIT = row 1/2 + X, then the game's YES/NO (list 0xd,
  "no" preselected) drawn as the kit's `Dialog` and answered by its rows (back = "no"); tabs PAUSE MENU/OBJECTIVES/
  CONTROLS/SCORE = focus on tab buttons 0/1/3/4; the button layout = a row of list tag 9; invert Y = circle; REPLAY/
  QUIT = a row of list 0x100001a4 + X; CONTINUE/STATS = X/circle on button 0x10000165; stats BACK = triangle; the
  message box = its list 0x10000120, the card box = its list 0x100000fc. No case needed to call handler functions directly. OPTIONS (the row and the
  tab) are port-only; DOSSIER presses square (the game's dossier page, the Modern dossier view). Screens: `PauseScreen` (`modern_pause.h`: top tabs PAUSE MENU ·
  OBJECTIVES · CONTROLS · SCORE · OPTIONS with Q/E or LB/RB (the game's pause shows SCORE in single player too); SCORE =
  the game's list tag 8 that `C_GCPAUSE_Handler` builds on the tab's focus (single player: header Category / Current /
  Target and the `PlrStat_GetScore(1)` rows, indented "  ..." rows indented, rows without numbers as group headings;
  multiplayer: the scoreboard), read-only, the mission and difficulty on the left; PAUSE MENU = `BigMenu` RESUME,
  RESTART MISSION, QUIT MISSION, OPTIONS + the mission panel (name, description, current objective, level,
  difficulty, objectives meter); OBJECTIVES = counter, rows with status icon/text/status label, the hint in the
  description; CONTROLS = device, layout picker, Y axis toggle, the two-column button map with the device's glyph
  (`symbol_glyph` via `ui_hd_xbox_name`) or bound keys (`symbol_keys` via `ui_hd_prompt_keys`); OPTIONS = the
  embedded `OptionsScreen` (`set_embedded`: background and top bar are the pause's; Q/E and back from the
  categories become `take_tab_request`/`take_back_request`)), `FailScreen` (`modern_end.h`: "MISSION FAILED" over
  the blurred scene with the game's blood curtain crisp behind (`build_back` veil, the curtain, then the text), a
  slow fade, tracking opening, hairlines growing, the reason and the game's rows side by side; options answer only
  after 0.8 s) and `ResultsScreen` (opaque `ground` background with a faint `results_007.svg`; RESULTS · STATS ·
  DOSSIER following the game's page; "MISSION COMPLETE", mission, score, medal target, medal (what
  `P_NFRESULTS_Handler` wrote from `PlrStat_GetScore`), CONTINUE/STATS/DOSSIER; stats table from the game's list
  (`P_NFSTATS_Handler`) or its category labels with "—" before the game fills it). `OptionsScreen` (`modern_options.h`): categories VIDEO (+ MOTION: frame rate
  limit, frame interpolation, instant mouse look), GRAPHICS, INTERFACE (+ Subtitles), GAMEPLAY, AUDIO, CONTROLS (the
  device and MOUSE: mouse sensitivity, aiming sensitivity, invert mouse Y; the player looked for the mouse there), KEY
  BINDINGS (`Cat::MouseKeyboard`: the keys table ACTION | PRIMARY | SECONDARY |
  CONTROLLER, rebinding per cell through `psiInput_BeginCapture` and `nf::bind_slot`/`clear_bind_slot`) and
  CONTROLLER (sticks with invert controller Y, buttons); no option appears in two categories (`--menu-tab mouse` opens
  CONTROLS, `keys`/`bindings` KEY BINDINGS); the same options and backends as the Original page (`video_controller()` with the 15 s confirmation
  as a Modern dialog, `controls()` + `persist_controls`, `PlayerSetting`, `Menu_ChangeControllerStyle`, `PcText`
  with an English/Portuguese description per option `MdDesc*`; port-only strings of the game-menu screens are
  `Mp*`/`Mf*`/`Mr*`). The game's own options (decided with the user: in Modern the PS2 option pages are not shown as
  such; the useful options join this screen, the obsolete ones (widescreen, screen adjust, split screen, speaker mode)
  stay on the game's pages in Original) read and write the game's value through `nf::game_option/set_game_option` and
  apply at once, also in a running mission (the game reads each byte every tick): GAMEPLAY (AIMING: Auto aim,
  Crosshairs, Manual aim Toggle/Hold; MOVEMENT: Crouch Toggle/Hold; ITEMS & HUD: Weapon auto switch, Flashing objects,
  HUD always on: `PlayerSetting[0]` +1, +8, +3, +4, +0xa, +0xc, +0xb), INTERFACE > ON-SCREEN TEXT > Subtitles
  (`DrawInfo[2]`), AUDIO (Music volume, Effects volume: `SFXMusicSetVolume/SFXSetVolume`, sliders 0-20 = the AV page's
  bars, volume / 5; heard at once, the description's notice says so) and CONTROLLER > Vibration (+9, the same
  value as the game's "Vibration"); the ini follows the "Codename options" rule. Their descriptions are the game's own
  help texts (`help_table`: one per value, e.g. "Feel the action" / "Don't feel the action") with a Portuguese
  translation, and follow the value in force. R restores: GAMEPLAY from `def_codename` (the game's default profile), AUDIO
  to the AV page's Restore Defaults (70, 100), INTERFACE's subtitles to that page's rule (off in the US version),
  CONTROLLER's layout to `def_codename`'s style (7). Deep link: `OptionsScreen::open_at(Cat, back_leaves = true)` opens
  straight into a category (the Modern front end opens GAMEPLAY / CONTROLLER / AUDIO from the codename menu); with
  `back_leaves`, back from the rows leaves the screen (`request_close`, or `take_back_request` when embedded) instead of
  going to the category column; outside the pause the host uses `set_embedded(true)` and draws the background and top
  bar itself; `parse_cat`/`cat_name` are the `--menu-tab` names (video, graphics, interface, gameplay, audio, controls,
  keys, controller). Input per video frame (`UiInput`; the game-menu screens read it through `NavState` in
  `modern_input.h`: the menu commands of the bindings table + Enter/Esc fixed, the pad's A/B/LB/RB/Start/d-pad/
  stick, the mouse mapped to the canvas, key repeat, swallow until release on open and when a confirmation opens;
  in the pause Start (the pad's, or the `pause` key, Enter by default) resumes and Space selects; in mission failed
  and results Enter selects, like the game's status > 3); commands `Cmd`/`Nav` for tests. Glue (`ModernUiApp`):
  each video frame it follows the snapshot (opens the screen the open game menu asks for, only with the Modern
  style live; closes it when the game's menu goes away, also by itself: controller warning, restart),
  `psiInput_SetModal(true)` while a screen is live (released as soon as the game's menu closes; everything still
  held is swallowed), `RuntimeGfx::set_hidden_2d(hidden_2d())` hides the game's 2D under the screen (all of it under
  the pause, the results and an objective failure; only the menu camera 7 when the player died, so the blood curtain
  stays), then `Renderer::blur_background(amount)`
  (copy of the target, 1/4 downsample with `ps_down`, two separable gaussian passes `ps_blur`, mix `ps_blur_mix`),
  `Renderer::render_2d(overlay)` (the 2D that stays, crisp) and `Renderer::draw_modern` (`UiModernDevice`: Rajdhani
  from `hd_ui/fonts_ofl/rajdhani` in a private DirectWrite collection, fallback Bahnschrift; text sized in window
  pixels with the caps centred in the rect; hairlines snapped to pixels). The pause's OPTIONS row of the game still
  calls `MenuPc_SetOptionsHook` (Modern: the OPTIONS tab of the Modern pause). Captures: `--open-menu-page 4000004b
  --menu-tab <pause|objectives|controls|score>`, `--open-menu-page 40000060 --menu-tab <video|graphics|interface|
  gameplay|audio|controls|keys|controller>` (the OPTIONS tab); `--input` gets `cmouse=x,y` (canvas units). The screenshot
  report has `moderno ...` (the options: categoria zona foco coluna lista_aberta opcao rolagem dialogo captura
  pendente aviso mouse | desenho ... tokens ...), `pausa_moderna ...` (aba abas foco lista dialogo foco_dialogo
  esperando aba_jogo linha_jogo mouse), `fim_moderno ...` (tempo foco opcoes motivo), `resultado_moderno ...` (vista
  foco dialogo) and `ponte_moderna ...` (pedidos abas linhas botoes perdidos fila); `NF_MENU_DUMP=1` adds every
  control of each manager's current page (id, tag, type, state, rect, texts, list rows). New menu commands in the
  bindings table (37 now): `menu_tab_prev` (q, pad_lb), `menu_tab_next` (e, pad_rb), `menu_defaults` (r, pad_x);
  they have no game action (`command_has_action`), are read with `command_value` by the Modern menus only, and
  never mask a pad button out of the virtual PS2 pad. Tests: `tests/test_modern_ui.cpp`, `tests/test_modern_menus.cpp`
  (the bridge against the real menu code on a hand-built menu file: tabs, layout, invert, restart yes/no, resume,
  Start, replay, continue, stats; the screens with hand-built snapshots).
  The front end (`src/ui/modern_front.h`, `FrontScreen`, header comment; docs/port.md "O menu principal no estilo Modern";
  docs/design.md "As telas"): `MenuModern_Snapshot` gives `MmScreen::Front` for the single-player pages of 07000048
  (`MmFront`, `MenuModern_FrontView(page)`: Title = 0x40000034/48/32/09/35/4a/43, Main 0x40000002, Campaign 0x40000025,
  Codenames 0x4000001b, Name 0x40000020, CodenameMenu 0x4000001d, Difficulty 0x40000023, Map 0x4000001c, Options =
  the codename option pages 0x40000022/2d/31, Dossier = 0x4000002b/3a/3b/3c/3d, Credits = 0x40000030; None = the pages
  that stay Original): the page title, help bar and
  description memo, the legal text and the "Press the START button" label (empty during the legal delay), the main
  buttons with their `help_table` texts and the focus, each wheel (scroll bar id, position, limits) with its items
  from the game's tables (`sp_level`, `difficulty`, `cn_options`, `codename_buf` with the wheel's description labels;
  enabled = `enabled` or `menu_unlock_everything`, the locked text otherwise; on the map `Menu_IsDrivingLevel`, the
  best medal by the dossier's rule (each only with every lower one, `Menu_GetLevelBonuses`) with its label and
  `PlrStats_GetLevelTotals` best), the on-screen keyboard's keys (tag, text, file rect) and `codename_entry`,
  `del_when_keypressed` (the suggested name) and `cheat_mode`. Two more requests: `Focus` (the manager cursor on any
  control, like `Tab`) and `Step` (a wheel walks one notch at a time to a position, each with the sound and 0x49 to
  the owner, as the d-pad's `Scroll_Update`); `MenuModern_Key(tag)` = Focus on the key 0x10000074 + X, so typing goes
  through `C_KEYBOARD_Handler` (8 characters, the keyboard's characters, `Menu_IsValidCodename`,
  `Menu_SpecialCodenameCheck`); `MenuModern_KeyFor` maps a character to its key. Only a queued Press makes the front
  end wait (`MenuModern_Queued`); Steps and Focuses do not hold the navigation, and the screen follows the game's
  wheel position whenever none is queued. Where a page plays its background loop (07330048/07350048) the movie
  replaces the art in the same 4:3 rect behind the blur (see "Movies"). Views: Title (the game's art 0x03000074 with its logo at window height,
  sharp, edges fading into `ground`, the game's prompt with the Enter key / Start glyph breathing, the legal text;
  select = X on the page's full-screen label); Main (the game's logo 0x0300016d, `BigMenu` NIGHTFIRE / MULTIPLAYER /
  CODENAMES = Focus + X on buttons 0x10000002-4, compact OPTIONS = the embedded options (port-only), CREDITS (port-only:
  in Modern the AV Options page, the game's way to the credits, is the Modern AUDIO category) = `Show` of the game's
  credits page 0x40000030 and QUIT GAME = a port dialog, also on back; `take_quit` makes `main` leave its loop; the game's help text under the list); the
  wheel views (left: the page's title in `page_title`, the campaign steps CODENAME / DIFFICULTY / MISSION; middle:
  one row per item, Step on focus, Step + X on select; right: `draw_description` with the game's text): Campaign and
  Codenames (tags Create / Not saved / Default profile / Memory card; Delete key or pad X = circle on a card name;
  pad Y = square, create), Difficulty (one to three diamonds), Map (numbered rows; locked = padlock and select sends
  nothing but a toast; driving = "Driving" with the skip note; the best medal; the mission picture, the item's
  round texture, at the left with a dark ring hiding the square corners of HD replacements; top bar MISSIONS ·
  DOSSIER, E/RB/pad X = square: the game's dossier, the Modern dossier view), CodenameMenu (Secret Unlocks and Save Codename =
  the game's; Controller Setup / Advanced / AV = `OptionsScreen::open_at` CONTROLLER / GAMEPLAY / AUDIO instead of
  the game's pages, `MenuModern_CodenameOptionsBegin/End` set `cn_modified_flag` if the player settings, `DrawInfo`
  or the sound values changed, like the pages' X; Driving Controller and Multiplayer Options locked); Name (eight
  slots with the suggested name marked, the caret, a key grid built from the game's keys; letters, digits, space,
  Backspace/Delete and Enter of the PC keyboard type, those keys never reach the menu commands; pad: d-pad grid, A
  key, X delete, Y space, Start done); Options (a codename option page the game showed by itself, Controller Setup
  after creating a codename: the options at the category, leaving = the game's back); Dossier (`DossierView`,
  `src/ui/modern_dossier.h`, header comment: one screen with top tabs RECORDS · REWARDS · GADGETS · WEAPONS, the
  `ds_options` names; each tab is the game's page reached through its own navigation, one page request at a time and
  waiting for the page to change (`MmSnapshot::accepts`: no transition, past the page's `input_delay`): a tab = the
  game's back (the section returns to the wheel page 0x4000002b), `Step` of the wheel 0x1000010c to the section and X
  (`C_SBDOSSIER_Handler`: records and rewards at once, gadgets and weapons after the iris); arriving at the wheel page
  (from the map or the results, the wheel reset) enters RECORDS; back = the game's back twice, so the game returns to the
  map or the results; the old tab's content fades while the game navigates. `MmDossier`: the section, the four
  sections, the records the handler wrote (labels by their `Txt` label: 0x302, 0x165, 0x305; values 0x10000175/77/78,
  medal 0x100001f8 and its image 0x10000176), the four rewards (images 0x100001d6+i, texts 0x100001d2+i, hidden until
  earned, with the medal label each needs), the gadget/weapon memo (with the upgrade line) and each item's
  `Menu_GetObjectUpgradeLevel`; the missions of records and rewards are the radios 0x10000174/0x1000017a (the rows of
  `MmFront::items`, completed from `sp_level`), walked by `Step`, which now also steps a radio's bar as the d-pad does
  (the 0x49 goes to the radio, which picks the option and passes 0x49 on to `C_RBDSRECORDS/DSREWARDS_Handler`); the
  gadgets/weapons wheels 0x1000016f/0x10000173 likewise. Left: the page title, the section's `ds_options` text, the
  round picture (the mission's `sp_level` image or the item's) with the dark ring; middle: 12 numbered missions with the
  best medal (records) or the rewards earned as four diamonds (rewards), or the items with "Upgrade" and one diamond
  per level; right: the records (stat numbers, the medal's 2:1 007 image and label), the four rewards (the game's image
  and text, or a padlock and "Requires: <medal>"), or the item's text with the upgrade line in gold. Images are game
  textures through `ModernUiApp::draw_images` (`ImageCmd::whole`: the texture's half-texel inset from its size); HD
  replacements apply. Up/down (left/right on missions) step the radio or wheel, Q/E/LB/RB/clicks switch tabs, back,
  Esc, B or right click leave); Credits (`draw_credits`: the visible label pairs 0x10000213/0x10000214 that
  `P_CREDITS_Handler` fills, with their position (PS2 screen mapped to the canvas: height 448 -> 1080, centre on the
  centre) and the font of its format (`MmCreditLine::font`: 1 the companies, `hero` light caps with a short gold rule; 3
  the roles, small spaced caps; 2 the names and the legal text, `label`), clipped with fading edges, the game's end fade
  (the alpha of the full-screen label 0x10000215) over it; the game's timing and its return by itself; back = the
  game's back; coming back the main menu keeps CREDITS focused). The game's message box and
  card box become the kit's `Dialog` (titles Notice / Confirm / Memory card from `PcText`; no answers = `busy`, a
  sweeping gold dash; the panel grows with long texts). Drawing in layers (`ModernUiApp`): `build_back` (opaque
  `ground`), `backdrop` (the art, `ui::ImageCmd`), `Renderer::blur_background(blur())` (0 on the title, 1 in the menus,
  0.9 s), `build_veil`, `images` (logo, mission picture) and `build`; images are game textures drawn by D3D as
  `Quad2D`s (`psi_2d_texture_slot(hash)` gives the Tex slot; HD replacements apply). The controller-disconnected page
  (status 2, 0x4000002f) is `WarningScreen` (`modern_end.h`): the kit's dialog without buttons over the blurred scene,
  the game's text and what to do on PC; it is not modal (the game waits for the pad or a key and reopens the pause).
  `--input` gets `pad_off` (the simulated pad disconnected in that step). Report lines `frontend_moderno ...` (vista
  pagina foco linhas roda dialogo opcoes desfoque nome esperando mouse; in the dossier `| dossie_moderno aba alvo secao
  foco linhas enviado conteudo`, in the credits `| creditos linhas escurecer`) and `aviso_moderno ...`; `ponte_moderna`
  also counts `focos passos paginas` (`Show`: the 0x44 a control's script sends to the manager, target 0xfffffffd; the
  current page goes on the stack). Tests: `tests/test_modern_front.cpp` (the bridge on hand-built front-end pages: views,
  Focus, Step + X to the difficulty and the map, typing through the game's keys with its limit and validation; the
  screen: main rows, CREDITS and QUIT, locked missions, the game's boxes as the dialog, the codename options, title and
  warning) and `tests/test_modern_dossier.cpp` (the dossier pages read, the radio stepped, the tabs and back through the
  game's wheel page and iris, the view's drawing and requests; the credits lines with positions and fonts, the page shown
  by `Show` and returning by itself; the single-player SCORE tab from `PlrStat_GetScore`; the square key).
