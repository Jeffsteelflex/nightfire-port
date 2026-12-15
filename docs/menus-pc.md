# PC settings and PC option menus

nightfire.ini, PC options in menus, graphics adapter, benchmark, PC controls pages, mouse in menus.

_Moved verbatim out of `AGENTS.md` so that file stays short. English on purpose (the in-repo exception to the
Portuguese docs rule, as for AGENTS.md itself). Section names below are cited from code comments and other docs;
`docs/README.md` maps every name to its file._

- PC settings (`platform/settings.h`, port-only): `nightfire.ini` next to the executable (or `--config
  <path>`) is an INI with sections (`[video]`, `[ui]`, `[controls]`...); `nf::settings()` reads it at
  start and rewrites it keeping comments, order and unknown keys (keys added by `set()` stay in the order
  they were added). `apply_settings` in `main.cpp` turns it into the starting `Options` (`[video]` and
  `[ui]` through `nf::load_video_settings`: width, height, window_mode (the old `fullscreen = 1` reads as
  borderless), vsync, render_scale, msaa, texture_filter, fov, hd_textures, fps_cap (off|n), interpolation,
  instant_mouse_look, adapter (see "Graphics adapter"), ui hd/anchor/language_pc; plus
  ui subtitles, ui launcher (the launcher's "Show at startup", `ui/modern_setup.h`) and controls mouse_sensitivity) and command-line flags override it (`--window-mode`,
  `--render-scale`, `--msaa`, `--filter`, `--lang-pc`, `--adapter` besides the old ones); with `--screenshot` (and
  `--bench`) the file
  is only read, and only written, when `--config` is given, so captures neither depend on nor touch the
  player's options. The file is in `.gitignore`. `[controls]` and `[bindings]` belong to the controls page:
  `nf::load_controls` (called from `apply_settings`) reads `[bindings]` (one key per command of
  `kBindCommands`, e.g. `fire = mouse1, rctrl`; names from `nf::input_name`: letters, digits, f1-f24,
  num0-9, space, enter, tab, backspace, ctrl/lctrl/rctrl, shift..., up/down/left/right, mouse1-5,
  wheel_up/down, pad_a/b/x/y/lb/rb/lt/rt/back/start/ls/rs/up/down/left/right, pad_lx+ ... pad_ry-; empty =
  none; a missing key keeps the default) and `[controls]` mouse_aim_sensitivity, mouse_invert_y,
  pad_sensitivity, pad_deadzone (0-0.9 of the stick travel, 0.315 = the PS2's 40/127), pad_invert_y,
  vibration, pad_style (0-7 or the menu name), pad_shoulders (triggers|bumpers); `nf::save_controls` writes
  the PC ones (plus mouse_sensitivity, `nf::kDefaultMouseSensitivity` 0.0022 by default) when a menu changes one, but
  only keys the file already has or whose value is not the default (the same per command of `[bindings]`): a default
  is never written just because another key changed. `[game]`, `[ui] subtitles` and `[controls]` vibration/pad_style/
  pad_invert_y are the game's own options (see "Codename options": `nf::load_game_options` in `apply_settings`,
  written by `nf::persist_controls` through `save_game_options` only when the ini knows them).
- PC options in the menus (`engine/menu_pc_options.h`, `platform/video_settings.h`, header comments;
  docs/port.md, "Opções do PC no menu"; port-only): the pause list (0x10000028 tag 6) gets a 4th row
  "OPTIONS" (data 3) through wrappers of `P_PAUSE_Handler`/`C_GCPAUSE_Handler` registered by
  `MenuPc_Install` (they chain to the previous handler, the game's or another port wrapper; the list grows
  to fit; re-entering the pause from the PC page skips the game's 0x4c, which would duplicate the style
  rows). With `[ui] menu_style = modern` (the default) the row first calls the hook of `MenuPc_SetOptionsHook`,
  which opens the Modern options instead (see "Modern menu style"); otherwise (Original) it opens one tabbed page 0x40000060, built on first use per menu (`MenuPc_ShowPage`: 0x43, controls
  via 0x42 with `MenuPc_AddControl`, then restore the current page and show with 0x44 so it is pushed and
  back returns) from the game's pieces: the pause panel 0x03000070 at the file's 45,107 550x266 (no
  stretch), a tab bar of set-2 buttons in font 2 over the panel's band (82..558, like the pause's 84..555;
  colours 0x645a49ff focused / 0x201707ff others, the open tab keeps the light colour), the help bar
  (0x060100ff, `~X` symbols, so the HD per-device prompts work) and, per tab, rows like the front end's
  option pages ("AV Options", "Advanced Options" of `08000002`): the name in a disabled font-3 label with
  the control's id and tag (it lights with the control's focus) and the control on the right. Row kinds
  (`MenuPc_AddRow`): Slider = a proportional `MCT_SCROLL` in component set `kPcComponentSet` (0x50), which
  `MenuPc_EnsureComponents` creates per menu with the pieces of `08000002` set 10 (the AV volume bar: arrows
  48,0/48,16 on focus, fill 54,50 stretched; the pause file has no such set); Choice = an `MCT_RADIO` of set
  3 (centred text, arrows on focus; toggles are Off/On radios like "Subtitles"); Button = a set-2 text
  button in the name column ("Apply changes"); Info = two disabled labels; List = an `MCT_LIST` of set 3
  (frame and arrow bar) filling the area; Status = a centred label under it. `kPcRowsVisible` (7) rows at
  25 px; more rows scroll (focus or wheel) and a disabled set-5 bar shows where. Tabs (`PcTab`, registered
  with `MenuPc_RegisterTab`: build, enter, tick, leave, help text): VIDEO (resolution, display mode, VSync,
  FOV slider 40-100 step 5, frame rate limit `kPcRowFpsCap`, frame interpolation, instant mouse look, apply: eight
  rows, so the list scrolls one), GRAPHICS (render scale, MSAA, filter, HD textures, DLSS/DLAA dimmed
  "coming soon", apply), INTERFACE (HD UI, HUD anchor, subtitles `kPcRowSubtitles` (the game's `DrawInfo[2]` through
  `nf::set_game_option`, applied at once, not pending), menu style `kPcRowMenuStyle`, language, apply), AUDIO (the AV volume bars dimmed and
  "coming soon"; shown only if the six names fit the band: with font 2 they do not), CONTROLS and KEYS
  (`menu_pc_controls`). Navigation is the page's (navigation 0; `options_tick` on 0x50): on the tab bar
  left/right switch tabs at once (like the pause) and down enters the rows; up/down walk the focusable rows
  (from the first, up goes back to the tab; the KEYS list goes up only from its first row); the focus moves
  like `Menu_FindControl`, by putting the manager's cursor on the control so `Page_Update` sends 0x4f/0x4e.
  Select (or a click) on a tab opens it; the page reopens on the last tab. VIDEO/GRAPHICS/INTERFACE edit a
  copy of `nf::VideoSettings` (radios and the slider send 0x49; select on a radio advances it); "Apply
  changes" (dimmed and skipped with nothing pending) hands it to `nf::video_controller()`; leaving the page
  discards it. Resolution or display-mode changes open the game's option box (`Menu_CreateOptionBox`, page
  0x4000002f) over the hidden rows with a 15 s countdown (`kVideoConfirmSeconds`, menu ticks; the page gets
  0x50 as `m->previous` during the transition); no answer, NO, back or closing the menu (`MenuPc_Frame`)
  reverts the whole apply; everything else is stored at once. Two menu-system quirks the page works around:
  `Scroll_Update` calls `Scroll_Init` every tick, which resets a scroll bar's state to 0 (a disabled bar
  would take focus and clicks: the page sets 2 again each tick); `Label_Update` starts a 15-tick fade
  (process 0xe1) to the off colour of that moment on the first unfocused update, and processes run even for
  hidden controls (colours go before the text, and `set_off_colour` deletes the running fade). main.cpp
  sets the controller's apply hook (window, `Renderer::set_scene_quality/set_texture_filter/set_vsync/
  set_exclusive_fullscreen`, `UiHdApp::set_enabled/set_anchor_edges`, the live FOV) and store hook
  (`nf::store_video_settings` + save), and keeps the live settings in sync with T, F4, Alt+Enter and
  manual window resizes. Renderer: at 100% without MSAA nothing changes (single pass, identical images);
  otherwise 3D items go to the scene target (depth there; the fog pass runs per sample with
  `Texture2DMS` + `SV_SampleIndex` under MSAA), then `ResolveSubresource` and `ps_down` (up to 4x4 bilinear
  taps over the pixel footprint) into the back buffer, then the 2D items at window size; failures fall back
  to no MSAA, then 100%. Alpha-to-coverage (port-only, docs/port.md "Opções do PC no menu"): with MSAA, a draw that
  `gs_alpha_coverage_candidate` accepts (GEQUAL/GREATER alpha test with blending off, or the (Cs - Cd) * As + Cd blend
  with a test that only passes full alpha: TEST 0x507fd, the bamboo and plants, 330 parts; the common 0x5001b GEQUAL 1
  blended parts stay as they are) uses `ps_a2c` and a blend state with `AlphaToCoverageEnable`: coverage =
  saturate((a - threshold) / fwidth(a) + b), b = 1 when the threshold is the top of the alpha (every pixel that passes
  at 1x stays whole, the one-pixel ramp goes outward; centred b = 0.5 speckled thin leaves), else 0.5. Without MSAA (and
  with `--no-alpha-coverage`) captures are pixel-identical; the `video` report line and `--bench` say `cobertura on/parts`;
  iGPU cost at 1080p MSAA 4x within noise (07000001's intro 307.8/305.6 fps). Labels: `PcText` (pt/en by `[ui] language_pc`); text is converted to Windows-1252
  and characters without a glyph in font 2 fold to the bare letter (the fonts lack Ã Õ Ç Ô ã õ...), unless
  the HD layer is on (`PcText_SetHdText`, it redraws the string). Ids: page 0x40000060, controls
  0x10000300-0x100003ff (tabs 0x10000310+, rows from 0x10000320; 0x10000400-0x100004ff are the controls and
  keys tabs'). `--open-menu-page 40000060 --menu-tab <video|graphics|interface|audio|controls|keys>` (debug)
  opens the pause and the page on that tab half a second after the load. Tests: `tests/test_pc_options.cpp`.
  The screenshot report has lines `video ...` (what the renderer uses) and `pc_opcoes ...` (page, tab, tabs
  shown, focus, row, scroll, box, pending and live settings).
- Graphics adapter (`platform/gpu_adapter.h` GPU-free, `render/gpu_adapters.h` DXGI, header comments; docs/port.md
  "Adaptador de vídeo e benchmark"; port-only): `[video] adapter = auto|integrated|discrete|<index>|<name substring>`
  and `--adapter` (`parse_adapter_preference`/`adapter_preference_name`, case-insensitive; numbers up to 3 digits are
  indices, "5090" is a name). `auto` keeps the old path exactly (`D3D11CreateDevice(nullptr, HARDWARE)`: the system
  default, which follows Windows' per-app "Graphics preference"). Otherwise `enumerate_adapters` lists the adapters with
  `IDXGIFactory6::EnumAdapterByGpuPreference` (UNSPECIFIED = the index, the `EnumAdapters1` order; MINIMUM_POWER and
  HIGH_PERFORMANCE give `power_rank`/`perf_rank`), falling back to `EnumAdapters1`; the software adapter is never
  chosen. `integrated` = unified memory from a throwaway D3D11 device per adapter (`D3D11_FEATURE_D3D11_OPTIONS2`,
  only when the preference needs it and in `--list-adapters`), else dedicated VRAM < 1 GiB. `choose_adapter`: integrated
  = the first integrated by power rank, discrete = the first non-integrated by perf rank, an index, or the first name
  match; nothing = -1 (the default, and the report says `(nao achado: o padrao)`). The `Renderer` creates the device on
  that `IDXGIAdapter1` (`D3D_DRIVER_TYPE_UNKNOWN`); Direct2D/DirectWrite (Modern menus, HD layer) come from the same
  device, so they follow. `Renderer::adapter()` (name, index, integrated by UMA) is in the report's `video` line
  (`adaptador N "name" integrated|discrete pref P`). Rendering on a GPU without the monitor (this machine: the Radeon
  iGPU, monitor on the RTX) works through DXGI's cross-adapter copy at `Present`; `output_of` finds the monitor's output
  on any adapter (display modes), exclusive fullscreen is not possible there. DXGI reports dedicated VRAM capped at ~3 GB
  to a 32-bit process. The same GPU can be listed several times (the RTX 5090 here is indices 0, 2 and 3; only 0 has
  the monitor): the menus show each name once (`adapter_choice_values`), the name picks the first. Menus: "Graphics
  adapter" in VIDEO (Modern `Opt::Adapter`, a dropdown Automatic/Integrated/Discrete/names whose description names the
  adapter in use; Original `kPcRowAdapter` "Adapter (restart)", short names `adapter_short_name`), a pending option
  stored by Apply; the apply hook ignores it (the device is created once), the Modern screen toasts "Restart the game to
  use the new graphics adapter". `VideoController::set_adapters` (main: `enumerate_adapters(false)` and the name in use).
  The D3D9 prototype takes the D3D11 choice when Direct3D 9 lists an adapter with the same VendorId/DeviceId (it only
  lists adapters with a monitor), else `D3DADAPTER_DEFAULT`; its `d3d9ff` report line says which.
- Benchmark (`--bench <s>`, `platform/bench_stats.h`, main.cpp; docs/port.md "Adaptador de vídeo e benchmark";
  port-only): like a capture (only `--input` drives the player, the ini is read only with `--config`, the card in
  memory, no audio device: the IOP and SPU still mix) but with the real clock (alpha from the clock, not 1), no VSync
  and no frame cap (`--bench-vsync` keeps both from the options); it starts `--wait` seconds after the load (1 s by
  default; `--shot-level` works too) and measures `s` seconds of wall time, then prints to stdout (`console_write`:
  the redirected handle, or `AttachConsole`) and appends to `--bench-out <txt>`: the settings and adapter, frames, avg
  fps, frame time avg/p50/p99 ("1% low")/p99.9 ("0.1% low") by nearest rank, the mean of the slowest 1%/0.1%, max;
  GPU ms per frame from D3D11 timestamp queries (a `TIMESTAMP_DISJOINT` per frame, a 5-frame ring read without
  waiting) split by `GpuPhase` (scene, fog, resolve, 2D, blur, Direct2D: `Renderer::gpu_phase` stamps where the draw
  kind changes); CPU ms per tick (logic, `Game_Draw` + collect + interp push) and per frame (interpolation, submit,
  present); items and draw calls per frame (`RenderCounters`), tearing and occluded presents. `--offscreen` draws
  into the offscreen texture without `Present` (the GPU's own cost) and `present()` then waits for the frame two back
  (an EVENT query, like a swap chain's queue); in a window it is topmost (an occluded window's `Present` shows
  nothing). `--bench-frames <tsv>` writes each frame. `tools/bench_matrix.py` runs scenes x adapters x resolutions x
  window/offscreen and writes a markdown table plus the raw output. GPU timestamps include idle gaps when the CPU is
  the bottleneck (the RTX's numbers in a window), so read them as GPU cost only when GPU-bound. Without VSync,
  `Renderer::present` uses `DXGI_PRESENT_ALLOW_TEARING` when `DXGI_FEATURE_PRESENT_ALLOW_TEARING` is supported (the
  swap chain is created with the flag; not in exclusive fullscreen): before, a windowed flip-model chain was still
  held to the monitor's refresh with VSync off. Tests: `tests/test_bench.cpp` (preference parsing and ini round trip,
  the choice rule, the menu values, percentiles on known frame times), `modern_options_graphics_adapter_row`.
- PC controls in the menus (`engine/menu_pc_controls.h`, header comments; docs/port.md, "Controles";
  port-only): `MenuPcControls_Register` (main.cpp, after `MenuPc_Install`; tests after
  `menu_pc_debug_power_on`) registers the CONTROLS and KEYS tabs (in-game text is English by default; `pt`
  in `PcText`). CONTROLS: the device (info), mouse and aim sensitivity, pad sensitivity and dead zone
  (volume-bar sliders, the value in the row name; the mouse sensitivity slider is logarithmic in both pages,
  `nf::mouse_sens_from_pos/to_pos`: 61 positions, 8 per doubling (9% a step), the default 0.0022 rad/count at 44,
  0.0000486..0.0088 = 410..2.3 cm per 360 degrees at 800 DPI, so 400-3200 DPI mice fit 5-100 cm; shown x 1000, the
  Modern description's meter gives the cm per turn at 800 and 1600 DPI, `nf::mouse_cm_per_360`), invert mouse Y,
  invert pad Y (= `PlayerSetting::
  invert_look`), vibration (= `PlayerSetting::unknown_09`), triggers = R1/L1 (Off/On radios) and the aim style (Automatic/Modern/Classic, `[game] aim_style`, port-only): ten
  rows, so the last three scroll in. KEYS: one list (set 3, the scroll bar's `wrap` off) of the 38 commands with three
  columns (name, keyboard/mouse, pad: the table's pad input, or in parentheses what the current style does,
  `psi_pad_style_inputs`) and a RESTORE DEFAULTS row; selecting or clicking a row starts
  `psiInput_BeginCapture` and the tab tick applies `nf::bind` (conflicts: same group moves the input, a
  required command swaps or refuses) or `clear_binds` (Delete) and shows the result in the status row.
  Every change is written at once (`nf::persist_controls`, only with `nf::g_controls_persist`: off in
  captures without `--config`). Ids 0x10000400-0x100004ff. Labels come from `PcText` (`Ctl*`, `Keys*`) and
  command names from `kBindCommands`, both through `PcText_ToGame`. The pause CONTROLS tab shows the game's
  own button map per style (`Menu_DisplayControllerStyleList`, symbols `~A` cross, `~B` triangle, `~Y`
  square, `~X` circle, `~C` L2, `~D` R2, `~L` L1, `~R` R1, `~F`/`~E` left/right stick, `~H`/`~V` d-pad, `~T`
  select). The screenshot report has a line `entrada aparelho D controle P estilo S inverte I vibra V teclas
  <changed commands> | <last keys-tab message>`.
- Mouse in menus (`engine/menu_mouse.h`, header comments; docs/port.md "Mouse nos menus"; port-only): the
  ELF has no mouse code (its `CursorInfo` is the manager's hidden focus marker, one texel of 0x03000042, not
  a pointer), so the mouse goes through the game's own paths. `MenuManager_Update` calls `Menu_MouseUpdate`
  (a menu-core hook, with the Modern menus' `Menu_SetPortTick` right after it; `menu_debug_power_on` resets both) at the start of the active manager's
  tick. It reads `psiInput_MenuMouse()` (`platform/psi_input.h`: position in the PS2 screen through
  `psi_2d_viewport` inverted, moved, left button held/pressed, right or Mouse4 pressed, wheel notches,
  `active` = the mouse moved or clicked after the last key or pad input). Hover: the target is the
  `Menu_GetControl` rule at the mouse (`Menu_MouseHitTest`; a disabled row-name label with an enabled control
  of the same id and tag on the same row counts as that control) and the manager's cursor goes there, so
  `Page_Update` changes the focus with the game's events; controls sharing the focus's id are one group (the
  game compares focus by id: the pause's tabs and lists are all 0x10000028) and keep the focus; hovering a
  list picks the row under the mouse (0x1d, as up/down: in the pause CONTROLS tab that changes the style,
  like the d-pad). Left click: buttons, checkboxes and labels get the select action (`Input_SetAction(0x1f)`
  for one tick, read by the controls like Space); a pause tab (a button of the 0x10000028 group) only gets the
  focus (hover does not switch tabs), other same-id buttons (the front end's keyboard keys 0x10000074) are ordinary
  buttons; on a front-end wheel (focused scroll bar of `kWheels`) clicking its middle label selects, the other labels
  turn the wheel to them, and the mouse wheel turns it anywhere on the page; a
  list row is picked and selected; on a list's bar the arrows step and the middle jumps; a radio steps back
  on its left arrow and forward elsewhere; a scroll bar steps on its arrows and takes the track value
  (`Menu_MouseScrollValue`, the fill end of proportional bars) and keeps following a drag. Steps use
  `Scroll_Update`'s path (position, sound, 0x49 to the owner). Wheel: lists one row per notch, radios and
  horizontal bars one step (up = more); unused wheel is left for the page (`Menu_MouseTakeWheel`, the
  options page scrolls its rows). Right button or Mouse4: the back action (0x22). Nothing happens while a
  key is being captured or the manager is frozen. Platform: while any menu is open the mouse buttons and the
  wheel do not reach the bindings (no shot, aim or weapon change), and buttons still held when it closes stay
  out until released. `main.cpp`: `Window::set_menu_mode` releases the mouse (no `ClipCursor`, a click does
  not capture) while a menu is open and recaptures on close if it was captured; `set_cursor_visible(
  psiInput_MenuMouse().active)` shows the Windows arrow (`WM_SETCURSOR`) only while the mouse is used; the
  keyboard stays active in the menu even uncaptured. The screenshot report has a line `mouse dentro x y ativo
  alvo id/tag tipo | focos cliques escolhas passos valores linhas voltar`. Tests: `tests/test_pc_options.cpp`
  (hit test, slider value, clicks, tabs, wheel on the pause list) and `tests/test_input.cpp` (KEYS row by
  click, clicks kept out of the game).
