# Platform layer, x64, disc, launcher, release

Two builds (x86/x64, P32), platform interfaces and backends, the user's disc, the launcher, release zip, crash reports.

_Moved verbatim out of `AGENTS.md` so that file stays short. English on purpose (the in-repo exception to the
Portuguese docs rule, as for AGENTS.md itself). Section names below are cited from code comments and other docs;
`docs/README.md` maps every name to its file._

- **Two builds, x86 (the reference) and x64** (`platform/ptr32.h`, `platform/arena.h`, header comments; docs/port.md
  "64 bits"). Game structures and loaded data hold 4-byte pointers, so struct layouts match the PS2 and decompiled
  code needs no pointer translation. x86 (`build.bat Release`, `vcvarsamd64_x86.bat`, `/LARGEADDRESSAWARE`) is the
  default and the reference: every check and capture compares against it. x64 (`build.bat Release x64`,
  `-DNF_ARCH64=ON`, `vcvars64.bat`, build/x64/Release) keeps the same layouts: a pointer field of a game structure is
  `P32<T>` (on x86 an alias of `T*`, so x86 compiles exactly as before; on x64 a 4-byte class holding the offset from
  `__ImageBase`, 0 = null) and a function pointer field `F32<Sig>` (the code's offset in the image). Everything a field
  can point to lives in the 4 GB window that starts at the image: the image itself (code, globals, literals) and the
  arena (`nf::arena`, reserved in the largest free region of the window after the image; re-queried and retried up to
  32 times, halving down to 256 MB, when another thread takes part of the region first) that holds the game heap
  (`psiMem_Init`), every `new`/`delete` and the STL (`operator new` replaced, static CRT `/MT` on x64) and the stack the
  game runs on (`nf::run_main` / `run_on_game_stack`: decompiled code stores addresses of locals). `NF_P32_CHECK` (on
  by default in x64) stops with the call stack when a pointer outside the window is encoded. `ps2types.h` asserts
  `sizeof(void*) == 4 || NF_PTR64`, and `/we4311 /we4312 /we4302` make pointer truncations errors on x64. Platform,
  render and UI code keep native pointers; so do port-only structures never shared with game data
  (`ProvisionalObject`, `PcTab`, `MenuHandlerEntry`, `CREDIT_SOURCE`, `CONTROLFUNCS_tag`, the driving `Simulation`).
  Rules for new code (the x64 build catches some at compile time; the others are silent there, so test both builds):
  - a pointer field of a structure with the PS2 layout (or one stored in game memory) is `P32<T>`, a function pointer
    `F32<Sig>`; a struct with such fields gets a `static_assert(sizeof(...))`;
  - a pointer word read or written by offset: `nf::p32_load<T>(addr)` / `nf::p32_store(addr, p)`, never
    `memcpy(&p, addr, 4)`, `*reinterpret_cast<T**>(addr)` or `rd<T*>`/`at<T*>` (the raw accessor templates refuse a
    native pointer type on x64 through `nf::is_native_ptr_v`: write `rd<P32<T>>`);
  - a pointer stored as an integer: `nf::p32_u(p)` and `nf::p32_ptr<T>(v)` (also for sentinels such as `0xffffffff`);
  - arrays of pointers in the game heap are `P32<T>*` with `n * 4` bytes, never `sizeof(T*)`; `QuickSort` over them
    uses element size 4;
  - the native pointer of a field (for `reinterpret_cast`, `auto*`, `?:` with a `T*`): `nf::raw(field)`;
  - float math: `nf::fm::sin/cos/tan/asin/acos/atan/atan2/exp/log/log10/pow` (`platform/fmath.h`), not `std::` on a
    `float`: the x64 CRT's float functions differ from x86's (which compute in double) by 1 ulp;
  - a local `MATRIX` built by `RotMatrix*`/`Quat_QuatToMat` has only its rotation written: zero it (`MATRIX m{}`)
    when the whole matrix is used afterwards (`Concat`, `Mat_Copy`), or it carries stack garbage.
  Results: every check output and capture of x64 is identical to x86's. Internally the float state can still differ by
  an ulp: MSVC x86 returns `float`s in the x87 `ST(0)` and keeps computing there at 53-bit precision until a store (79
  functions, ~30 in game logic); an x86 build compiled with `/Gv` (an experiment, not in the repository) is
  bit-identical to x64 tick by tick (docs/port.md "64 bits"). Reads of stack garbage differ between the builds: give
  matrices and vectors whose whole value is used an initial value.
- **Platform interfaces and backends** (stage 2 of macOS; docs/port.md "Plataforma: interfaces e backends" has the map,
  the inventory and what stage 3 needs): everything Windows-specific sits behind headers with no system includes and no
  system types, and the Windows backends keep calling exactly the APIs they called before (no SDL, no portable graphics
  layer). Interfaces: `platform/os.h` (paths, files incl. ranged reads/writes of the disc sources, optical drives, the
  layout character of a key, the high-resolution clock and the frame-cap wait, virtual memory for the heap and the x64
  arena, `os::Mutex`, console, error box, process exit; backend `os_win32.cpp`), `platform/keys.h` (the
  port's key codes = the Windows VK numbers; `window_win32.cpp` static_asserts them), `platform/window.h`
  (`Window::native_handle`, `set_topmost`; `window_win32.cpp`), `platform/entry.h` (`nf_app_main(argc, argv)`;
  `entry_win32.cpp` is the `wWinMain` of nightfire.exe and nf_driving.exe, with `CommandLineToArgvW`),
  `platform/file_dialog.h` (`file_dialog_win32.cpp`), `platform/gamepad.h` (`system_pad_source`; `gamepad_xinput.cpp`), `platform/audio_device.h`
  (`audio_device_xaudio2.cpp`; `audio_out.cpp` stays neutral), `platform/movie_decoder.h` (`movie_decoder_mf.cpp`'s
  `open_system_mpeg2_decoder`; the decoder choice, the port's own decoder `mpeg2_decoder.cpp`, the IPU colour conversion
  and the frame queue stay neutral; the null backends have no system decoder, so the port's decodes), `platform/image_io.h` (`image_io_wic.cpp`),
  `platform/crash_report.h` (`crash_report_win32.cpp`), `platform/arena.h` `call_on_stack` (`arena_win32.cpp`: TEB, MASM,
  SEH; the allocator is neutral), `render/renderer.h` (the `Renderer` facade over `Renderer::Impl`; `GpuImage` is an
  opaque texture, `GpuImageRef` a counted one; backend `renderer_d3d11.{h,cpp}` with `movie_layer_d3d11`,
  `ui_hd_draw_d2d`, `ui_modern_draw_d2d`, `gpu_adapters_dxgi`), `render/gpu_adapters.h`, `render/remix_d3d9.h` (interface +
  factory; the D3D9 class only in `remix_d3d9.cpp`, Windows only), `driving_app/drv_renderer.h`
  (`drv_renderer_d3d11.cpp`). MSVC-only constructs go through `platform/compiler.h` (`NF_DEBUGBREAK`, `NF_FORCEINLINE`,
  `NF_NOINLINE`, `NF_FENV_ACCESS_ON`, `nf::RoundTowardZero`, `nf::ctz64`) and `platform/crt_compat.h` (`fopen_narrow`,
  `NF_SSCANF`, `str_icmp`, `str_nicmp`, `str_copy_trunc`, `get_env_narrow`); `NF_IMAGE_BASE` (`platform/ptr32.h`) is
  `__ImageBase` on Windows. The application loop is `src/app/app_main.cpp` (the old `src/main.cpp`; "main.cpp" in this
  file means it) and uses only the interfaces; DirectXMath (header-only, MIT) stays there for the camera maths.
  Rules for new code: no system header, API, type or MSVC-only construct outside the backend files (`*_win32.cpp`,
  `*_d3d11.*`, `*_d2d.*`, `*_dxgi.*`, `*_xaudio2.cpp`, `*_mf.cpp`, `*_wic.cpp`, `*_xinput.cpp`, `render/remix_d3d9.cpp`);
  `python tools/check_platform.py` and the nf_tests test `platform_code_stays_behind_the_interfaces` enforce it (rules in
  `tools/platform_rules.txt`; a new exception goes there with its reason). Need something from the system: add it to
  `os.h` (or a new interface) with the Windows backend and the null one (`os_null.cpp`). Keys are `nf::key::*`; paths are
  `std::wstring` built with `os::join`/`os::kPathSep` (`\` on Windows, so reports do not change), files through
  `os::open_file`, C++ streams through `std::filesystem::path`; wide printf formats use `%ls` (never `%hs`). On x86 a
  short float-returning helper that was inline stays inline (an out-of-line float return goes through x87 `ST(0)`).
  The x64 report's `arena` line counts every C++ allocation, so the interfaces keep the old allocation pattern (the two
  `os::join` overloads allocate like `dir + L"\\name"` and `dir + L"\\" + name`, `image_io` writes without a copy, the
  arguments reach `nf_app_main` as `argv`): it stays identical to before; a new per-frame or per-file allocation shows there.
  `NF_HEADLESS` (`build.bat Release headless`, build/headless/Release, x86 only on Windows) builds the neutral
  libraries, nf_tests and the console check tools against the null backends (`os_null.cpp`, `backends_null.cpp`,
  `crash_report_null.cpp`): no Windows backend and no Windows library; its nf_tests imports only the C/C++ runtime and
  the KERNEL32 functions the runtime itself uses.
- The user's disc (`platform/disc_source.h`, `disc_pack.h`, `ui/modern_setup.h`, `render/setup_app.h`, header comments;
  docs/port.md "Instalação fácil"; port-only): every read of the disc's files goes through an `nf::DiscSource` (never a
  path into the data folder): `ACTION.ELF` (`install_game_tables(const DiscSource&)`, `FilesBin(disc)`), `FILES.BIN`
  (`psiFileSetup(DiscFile)`), `PS2\` (`sfx_iop_set_disc`), `MOVIES\30_FPS` (`movie_set_disc`; `PssFile::open(DiscFile)`),
  `DRIVING\`/`DRIVING.ELF` in the driving tools (`drv::Bigf::open(disc, path)`). Paths are the disc's, '/'-separated,
  case-insensitive, without ";1". Sources: a folder (the repo root for developers), an ISO 9660 image (`parse_iso9660`:
  files are contiguous extents; no UDF), a DVD drive (a folder at `X:\`; `Mount-DiskImage` behaves the same), the
  personal copy (the files appended after the exe's PE image with an index and a 64-byte footer, `NFPC-DISC-PACK-1`;
  `--pack-disc <src> [--out x.exe] [--pack-no-movies]` or the launcher; ACTION.ELF, SYSTEM.CNF, FILES.BIN, PS2\,
  MOVIES\ and the port's `hd_ui` as `PORT/HD_UI/`, extracted to `%LOCALAPPDATA%\Nightfire PC` when the copy runs alone;
  never written inside a git working tree). The version is `SYSTEM.CNF`'s BOOT2 (`SLUS-20579`; `nightfire_disc()` in
  `game/boot.h`); other versions are refused with the reason; a folder without SYSTEM.CNF but with ACTION.ELF and
  FILES.BIN is accepted unverified (the old way). `--disc <iso|folder|drive|exe>` (`--data` is the old name) alone;
  otherwise `find_disc`: the personal copy (itself), the exe's folder (files or an `.iso`), the cwd and the 3 folders above
  the exe (developers), `[game] disc` in the ini, the CD/DVD drives. Nothing found: the launcher (next item) asks for it
  before the game (window and renderer are created before the data is read; `IFileOpenDialog` on its own STA thread;
  drives rescanned every 2 s; the choice goes to `[game] disc` only when the ini may be written). Captures: `--setup-pick`,
  `--setup-input`, the report's `configuracao` line; the capture report's `disco` line (kind, location, origin, version).
  The HD texture pack defaults to `textures\SLUS-20579\replacements` next to the disc (its folder, the ISO's folder),
  then next to the exe and above, then the cwd (with a DVD drive pass `--textures` or keep it next to the exe). With the
  data in a folder everything is exactly as before (checks and captures identical); from the ISO, the mounted drive and
  the personal copy too (2026-10-12).
- The pre-game launcher (`ui/modern_setup.h`, `render/setup_app.h`, header comments; docs/port.md "Instalação fácil",
  docs/design.md "A tela de entrada"; port-only, user request 2026-10-12; the old first-run setup screen, grown): a Modern
  screen in the game's window before the game, like classic PC launchers. When (`launcher_reason`, GPU-free): `--setup` or
  `--launcher` force it (also in captures); no usable disc shows it always (as before); a command line that says what to
  run skips it (`launcher_command_line`: any argument but `--config <ini>`, `--save-dir <dir>`, `--setup`, `--launcher`,
  `--setup-pick`, `--setup-input`, so every documented capture, check and `--bench` runs as before); otherwise
  `[ui] launcher` ("Show at startup", default on) shows it, and when it is off Shift held at start does (`os::key_held`,
  `platform/os.h`: `GetAsyncKeyState` in `os_win32.cpp`, false in `os_null.cpp`; read only when it decides). Content: left
  the port title, the disc in use and the `BigMenu` PLAY (focused at open when the disc is ready, so Enter, pad A/Start or
  a click start at once) / QUIT; middle rows in four sections: DISC (the disc in use, which opens the file picker; one row
  per DVD drive with a PS2 disc; the single-file copy), DISPLAY (Resolution and Display mode dropdowns, VSync toggle, with
  `resolution_choices`/`fit_resolution_to_mode` and the monitor's modes from the renderer, the same lists as the VIDEO
  page), INTERFACE (Menu style Modern/Original, HD 2D layer: its description says it changes the HUD and the Original
  menus, the Modern menus being always native), STARTUP (Show at startup); right the description panel. No graphics
  presets, adapter or port-label language (declined by the user). Rows use launcher tokens (`launch_row_h` 70,
  `launch_section_h` 56, `launch_option_h` 60, `launch_menu_y` 760) so everything fits without scrolling (drives or an
  open list scroll). Input: `NavState`; right enters the rows, left/right change values, Enter opens/toggles, Esc goes
  back to PLAY, pad Start plays from anywhere; mouse hover/click/wheel/right-click. PLAY returns `LauncherSettings`
  (`VideoSettings` + `show_at_startup`); `app_main.cpp` stores the changed ones with `store_launcher_settings` (the keys
  and writing of `store_video_settings`: `[video] width/height`, `window_mode` (drops the old `fullscreen`), `vsync`,
  `[ui] menu_style`, `hd`, plus `[ui] launcher`; only the changed keys, only when the ini may be written) and continues
  as if the ini had them: `Options` updated, the window resized or switched (`set_fullscreen`/`set_client_size`,
  `renderer.resize`, `set_vsync`) before the game's first frame, exclusive fullscreen set where it always was. If
  exclusive fullscreen fails at any start the game falls back to a window that fits the monitor (the ini untouched); the
  launcher itself never runs exclusive, so it is the recovery path (with Shift when off). QUIT stores nothing; the picked
  disc goes to `[game] disc` at once, as before. A personal copy alone in a folder extracts its `hd_ui` before the
  launcher (the Modern fonts). Report lines `configuracao zona foco linhas ... | opcoes resolucao modo vsync estilo hd
  mostrar mudou | disco` and `tela_entrada motivo monitor modos`. Tests: `tests/test_launcher.cpp`, the disc rows in
  `tests/test_disc.cpp`.
- Release zip (`tools/make_release.py`): x86 `nightfire.exe` + `nightfire.pdb` (the default), x64 as `nightfire64.exe` +
  `nightfire64.pdb` (CMake names the x64 PDB so; experimental in the readme), `msvcp140.dll` + `vcruntime140.dll` (x86 is
  `/MD`; x64 is `/MT`), the tracked `hd_ui` files, `tools/release/README.txt` and `LICENSES.txt`; it refuses game files
  and scans for the git account name/e-mail and the Windows user name. Release executables embed only the PDB file name
  (`/PDBALTPATH:%_PDB%`); `build.bat` points TMP/TEMP at `build\<config>\tmp`, or the PDB would carry the linker's
  `%TEMP%` paths (with the Windows user name). The zip goes to the main checkout's `out/release/`; nothing is published.
- Crashes: `nightfire.exe` and `nf_loader_check` install `nf::install_crash_report()` (`platform/crash_report.h`); an
  access violation prints the call stack with file and line (Release builds carry a PDB).
