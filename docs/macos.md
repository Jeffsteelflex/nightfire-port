# macOS and Linux builds

Headless build, macOS backends, Metal renderer, vector drawing off Windows, the .app package.

_Moved verbatim out of `AGENTS.md` so that file stays short. English on purpose (the in-repo exception to the
Portuguese docs rule, as for AGENTS.md itself). Section names below are cited from code comments and other docs;
`docs/README.md` maps every name to its file._

- **macOS and Linux headless build** (stage 3a of macOS; docs/port.md "macOS: compilação e CI"): off Windows CMake
  builds 64-bit only; Linux only `-DNF_HEADLESS=ON`, macOS also without it (the window build of stage 3c, next bullet).
  The headless build (it turns `NF_ARCH64` on itself: P32, the arena, its `operator new`,
  `NF_P32_CHECK`), with the POSIX backends `os_posix.cpp` (paths, files with `open`/`pread`, mounted ISO 9660/UDF volumes,
  `clock_gettime`, `mmap`/`mprotect`, the arena window: `mach_vm_region` on macOS, `/proc/self/maps` on Linux, read
  without allocating since it runs inside the first `operator new`; `os_unfair_lock` / a yielding spin lock;
  `key_char`/`key_held` 0/false and `show_error` to stderr, except in the macOS window build, `NF_MACOS_APP`, where
  `os_macos.mm` gives them), `arena_posix.cpp`
  (`call_on_stack` = a pthread with `pthread_attr_setstack` on the arena's stack, joined; a `sigaltstack` per thread) and
  `crash_report_posix.cpp` (`sigaction` for SEGV/BUS/ILL/FPE/ABRT, `backtrace_symbols_fd`, the image base for
  `tools/ci/symbolize.py`), plus `backends_null.cpp` for pads, audio, movies, images and the file picker.
  `NF_IMAGE_BASE` is `__mh_execute_header` (macOS) / `__executable_start` (ELF), declared as `char`. Compiler rules (the
  MSVC build is the reference; its compile/link lines stay exactly as on main): clang and GCC get `-ffp-contract=off`
  (no FMA: the driving physics and the score are bit-exact), `-fno-strict-aliasing`, `-fwrapv`,
  `-fno-delete-null-pointer-checks`, `-frounding-math` on `player_stats.cpp` (GCC ignores `STDC FENV_ACCESS`), C++20
  without GNU extensions, Release at `-O2 -g1`, and `-Werror=write-strings`/`-Werror=writable-strings`. Rules for new
  code that MSVC does not catch:
  - a decoded P32 pointer is built from `nf::p32_window_base()` (an empty `asm` hides that the base is a 1-byte `char`
    symbol; without it GCC and clang treat `kP32Base + v` as pointing into a 1-byte object: `_FORTIFY_SOURCE` aborts,
    alias analysis may miscompile); never do arithmetic on `kP32Base`/`NF_IMAGE_BASE` directly;
  - a global defined with `alignas(n)` smaller than 16 must carry the same `alignas` on every `extern` declaration (the
    x86-64 ABI lets clang assume 16 for a global array of 16 bytes or more: `movaps` crashed on `UseableGuns`);
  - in `c ? p32_field : "literal"` take `nf::raw(p32_field)`: GCC and clang otherwise turn the literal into a `P32` and a
    printf gets the 4-byte field;
  - paths are joined with `os::join`/`os::kPathSep`, never a literal `\\` (it is a file name character on POSIX).
  - two functions in the same namespace never share a name and parameter list (differing only in the return type): MSVC
    puts the return type in the decorated name and links both, GCC and clang stop at the link with a multiple
    definition (`drv::rrandom()` of the sound and the traffic's RRandom accessor, now `render_random()`).
  The CI (`.github/workflows/portable.yml`, push to `ci/portable`) builds and tests it on Linux (GCC and clang) and then
  macOS 14 arm64 (ccache between runs; a crash stack goes through `tools/ci/symbolize.py`; `NF_ARENA_INFO=1` makes
  nf_tests print the window and the arena); see "Environment" for the account and the minutes. If a change alters a
  digest of `tests/test_determinism.cpp` on purpose, rerun `nf_tests determinism` on Windows and update its references.
  Never run two nf_tests at once on one machine (the disc tests share temp folder names).
- **macOS backends** (stage 3c; docs/port.md "macOS: os backends"): the macOS build without `NF_HEADLESS` compiles the
  backends (`*_macos.mm` Objective-C++ with ARC, `*_macos.cpp` over C APIs; `enable_language(OBJCXX)`, macOS 11
  minimum, the frameworks on `nf_platform`) and `nightfire` with the Metal renderer (stage 3d-A, "Metal renderer" below;
  before it, `render/renderer_null.cpp`, which drew nothing). Threads: AppKit wants the window and events on the main thread and the game runs on the arena's stack (a
  pthread off Windows), so `entry_macos.mm` keeps the main thread in `[NSApp run]` and runs `nf_app_main` on another
  thread (through `nf::run_main`); whatever touches AppKit goes to the main thread with `nf::macos::run_on_main`
  (`platform/main_thread_macos.h`: `dispatch_sync` on the main queue; without the event loop, i.e. nf_tests and the
  console tools, it runs in place and `can_use_appkit()` is false); events land on the main thread and become a locked
  state (`WindowShared`) that `Window::pump()` copies into the `Window` fields on the game thread, so those fields only
  change there. Without a GUI session (`CGSessionCopyCurrentDictionary`) the program runs without AppKit and `Window`
  throws. Window: `NSWindow` + `NSView` with a `CAMetalLayer` (`native_handle()` is the view; sizes in pixels =
  points x `backingScaleFactor`); borderless fullscreen like Windows (presentation options hide the menu bar and the
  Dock; the green button, Ctrl+Cmd+F and Option+Return do it; `Exclusive` is the same, the renderer accepts it); keys
  from the `keyCode` through `platform/mac_keys.h` (positional, static_asserted against Carbon's `kVK_*`; modifiers by
  the device side bits plus the generic VK; a local monitor re-sends the key-ups macOS drops while Command is held);
  `os::key_char` from `UCKeyTranslate` cached on the main thread (TIS calls must be there on macOS 14); `os::key_held`
  from `CGEventSource*`; the mouse captured with `CGAssociateMouseAndMouseCursorPosition(false)` and the `NSEvent`
  deltas (they carry the system acceleration; raw HID would be `IOHIDManager`); the wheel through `nf::mac::MacWheel`
  (lines = notches, 40 points per notch on precise devices, no trackpad momentum, natural scrolling undone). Pads:
  GameController's extended profile mapped to the XInput `PadState` (stable indices, read on the main thread; no
  vibration yet: Core Haptics). Audio: the default output `AudioUnit` with a lock-free ring of 16 chunks and the
  XAudio2 rules (`played_frames` counts consumed data; no device = mute). Images: ImageIO writing the exact RGBA/BGRA
  bytes and reading straight from the decoded `CGImage` (drawn only for odd formats). File picker: `NSOpenPanel` with
  `beginWithCompletionHandler` (images `.iso`/`.cdr`/`.img` and folders). Discs: `os::optical_drives` adds local
  `/Volumes` mounts with a `SYSTEM.CNF` (from the mount table, never touching network volumes); `.cdr` counts as an
  image off Windows (`disc_image_extension`); the personal copy is Windows-only (`personal_copy_supported`). Player
  files: `os::user_files_dir(app)` (the exe folder on Windows, as always; `~/Library/Application Support/<app>/` on
  macOS) holds `nightfire.ini` and `saves/`. Rules for new code: AppKit only through `run_on_main` (or on the main
  thread in an event handler); Objective-C blocks capture C++ objects by copy, so capture pointers, never a reference
  to a non-copyable struct; a backend header shared with C++ files has no Objective-C; non-Windows renderers take the
  monitor modes from `platform/display_modes.h`; a new macOS backend file is named `*_macos.mm`/`.cpp`/`.h`
  (`tools/check_platform.py` reads `.mm` too). The Linux job compiles `src/app` and the neutral `src/render` files
  (`nf_app_check`) so GCC/clang catch their errors before the macOS run (they caught three `P32 ? literal` in the
  `NF_MENU_DUMP` code). The macOS CI job also runs `nf_window_smoke` and the launcher capture (skipped with exit 77
  without a GUI session; GitHub's macos-14 runners have one).
- **Metal renderer** (stage 3d-A of macOS; `render/renderer_metal.mm`, header comment; docs/port.md "macOS: o
  renderizador Metal" has the D3D11 → Metal map, the divergences and the conformance numbers): the macOS
  `Renderer::Impl`, with `renderer_d3d11.cpp` as the specification: the same shaders in MSL (compiled at start with
  `newLibraryWithSource`, `fastMathEnabled = NO`; engine matrices go in as they are and MSL reads them by columns, so
  `mul(v, M)` is `M * v`; HLSL `round` is `rint`), the same `resolve_state`/`gs_blend_equation`/
  `gs_alpha_coverage_candidate` (copied into the backend: no Windows file changed), the same draw order and PC options.
  Device: the `[video] adapter` `MTLDevice` by `registryID` (or its `MTLCopyAllDevices` index), else
  `MTLCreateSystemDefaultDevice`, else the first listed (the CI has no default device). The frame is always drawn in an
  own BGRA8 target (the D3D11 back buffer's role); `present()` copies it to the `CAMetalLayer` drawable (layer device,
  format, `framebufferOnly`, `displaySyncEnabled` = VSync set on the main thread through `run_on_main`; `nextDrawable`
  is not asked while the window's `occlusionState` says it is hidden, checked every 30 frames). One command buffer per
  frame (committed at `present()`, or when `save_png` must read); a render encoder stays open while the attachments do
  not change: the fog pass (an encoder without the depth, which it reads as `depth2d`/`depth2d_ms` + `[[sample_id]]`),
  the list-2 depth clear (a new encoder with `depthAttachment.loadAction = Clear`, 0 = far), the MSAA resolve (an empty
  encoder with `MultisampleResolve`) and the 2D target switch encoders. Pipelines cached by (program, GS blend, coverage,
  samples, depth, format); depth states by (function, write). Textures private, uploaded through an upload command
  buffer (staging buffer + `copyFromBuffer`, `generateMipmapsForTexture`) committed before the frame's; per-frame data
  (sprites, shards, 2D quads, skin palettes, the vector rasters) in 4 MB shared chunks returned when the GPU finishes.
  Vector 2D (Modern menus, HD text/keys/SVG) goes through `render/ui_vector.h`: `UiVectorCanvas::draw_modern/draw_hd`
  give premultiplied BGRA rasters composited (ONE, ONE_MINUS_SRC_ALPHA) where Direct2D draws, `asset()` gives RGBA8
  replacement textures (cached by (index, w, h), mips for PNG); `draw_hd`'s `UiHdOp::index` is the position in the
  batch's `texts`/`keys` (the renderer passes all of them). Divergences: last-bit rounding, edge rasterization, the
  MSAA/alpha-to-coverage pattern, aniso and BC decoding per vendor; `--bench` GPU time is the per-frame total
  (`GPUStartTime`/`GPUEndTime`), the `GpuPhase` split stays 0; no tearing flag; exclusive fullscreen = borderless;
  offscreen always holds three frames in flight. Rules for new renderer code: any D3D11 change must land in both
  backends with the same maths (and `tests/data/render` regenerated on Windows when it changes the D3D11 output on
  purpose); `@autoreleasepool` around every facade entry that calls Metal (the game thread has none); a scissor rect is
  clamped to the attachment; a pipeline's sample count and depth format match the open encoder. Conformance
  (`nf_render_check`, `tests/render_conformance.cpp`): 30 synthetic scenes (the 30th, `textura_trocada`, is
  `update_texture` outside and inside a frame, 2026-10-13: Metal 53.75 dB, the Radeon 54.0, limit 47); on the CI's "Apple
  Paravirtual device" every scene is 35.8-66 dB PSNR against the RTX 5090's D3D11, the same envelope as the Radeon
  iGPU's D3D11 (36.3-67 dB); limits 6 dB under the lower of the two; `--janela` draws the drawable path (identical to
  offscreen). Plus two vector scenes in a 960x540 renderer (`--hd-ui <dir>`, default `hd_ui`): `modern_pausa` (blur + `draw_modern`) and `hd_lote`
  (a `UiHdBatch` of texts, keys and SVG replacements, with Rajdhani as the HD fonts so the same font is drawn on both
  systems); see "Vector drawing off Windows".
- **Vector drawing off Windows** (stage 3d-B; `render/ui_vector.h`, `ui_vector_cg.mm`, `ui_vector_util.h`, `core/svg.h`,
  header comments; docs/port.md "macOS: o desenho vetorial"): on macOS the Modern menus and the HD 2D layer are drawn by
  `UiVectorCanvas` (`create_ui_vector_canvas()`; only `ui_vector_cg.mm` defines it there, the provisional null factory
  is gone), which rasterizes on the CPU into a premultiplied BGRA `UiRaster` (only the drawn rectangle, window pixels)
  that the Metal renderer composes with `ONE, ONE_MINUS_SRC_ALPHA` where Direct2D draws on Windows; HD replacements come
  back as RGBA with straight colour and GS alpha, like the Direct2D ones; `draw_hd` reads `UiHdOp::index` into the whole
  batch's `texts`/`keys`. The spec is `ui_modern_draw_d2d.cpp`/`ui_hd_draw_d2d.cpp` (unchanged): the same pixel rules
  (`ui_vec_snap_*`, aliased clips), gradients interpolated straight in sRGB values like D2D's (the probe in the
  references shows it), text with `kCTKernAttributeName` after every character and the alignment compensation, the
  baseline snapped to the pixel, caps centred by `CTFontGetCapHeight`, the HD block placement and compression
  (`ui_hd_place_lines`), the 1-PS2-pixel outline as a stroked glyph path, additive text as a colour-only add. Fonts: the
  repo's Rajdhani through `CTFontManagerCreateFontDescriptorsFromURL` (nothing installed; the `measure` widths equal
  Windows' to 0.00%), the weight from OS/2 and DirectWrite's matching rule (`match_face`), Menlo for the mono strip; the
  HD layer reads `family_macos` from `map.json` (the repo's: DIN Alternate, DIN Condensed; Windows still reads only
  `family`), missing italics slanted by the font matrix (0.24, measured from DirectWrite's simulation). SVGs go through
  the port's reader (`core/svg.h`). Caching: the menus send the same lists every frame and the front one changes every
  frame (the focus glow flickers), so up to 4 layers keep their image (an identical list returns it; a `UiRaster` that
  already holds that `version` is not even copied) and a snapshot of the bitmap after the unchanged command prefix
  (per-command hashes, a point with no open clip), so only the tail is redrawn; CTLines are cached per text; the HD
  batches have a 16-entry cache; window-sized fills, the vignette and gradient bands are painted straight into the
  bitmap in integers (`ui_vec_fill_rect/linear/radial`; CoreGraphics took ~10 ms for a 1080p vignette). The Metal
  renderer passes a fresh `UiRaster` to every `draw_modern`, so the kept image is still copied and uploaded every frame
  (keeping the raster and skipping on an equal `version` is a renderer change for later). Rules for new code: a new
  `DrawCmd` kind or HD op needs both backends and a case in `tests/vector_cases.cpp`; regenerate the references on
  Windows (`nf_vector_check --write tests/data/vector`, then `tools/png_shrink.py`) and check the CI comparison (its
  macOS images and diffs are the `desenho-vetorial-macos` artifact; the conformance scenes' are in `render-metal`); keep
  the cases synthetic (no game strings or images).
- **macOS package and install** (stage 4; docs/port.md "macOS: o pacote e a instalação"; no Apple signature, user
  decision): on macOS `nightfire` is the `MACOSX_BUNDLE` "Nightfire PC.app" (executable `Contents/MacOS/Nightfire PC`, so
  the macOS command lines use `"./build/Nightfire PC.app/Contents/MacOS/Nightfire PC"`), with `src/app/macos/Info.plist.in`
  (configure_file `@ONLY`: `org.nightfirepc.port`, the version from `-DNF_VERSION` or `git describe` (`v0.3` + 36 commits =
  "0.3.36", "0.0" without tags), `NFPortBuild` = the git hash, `LSMinimumSystemVersion` 11.0, action-games category,
  Game Mode, `NSHighResolutionCapable`, `NSSupportsAutomaticGraphicsSwitching`; controllers need no usage key),
  `src/app/macos/nightfire.icns` (`tools/mac_icon.py`: the port's own results 007 on a macOS 11 rounded square, committed,
  287 KB) and the git-tracked `hd_ui` in `Contents/Resources` (`git ls-files hd_ui` at configure time, one
  `MACOSX_PACKAGE_LOCATION` per folder: the Windows zip's set). `CMAKE_OSX_ARCHITECTURES` defaults to `arm64;x86_64`
  (universal; nothing in the code needed changing). `os::bundle_dir()` (`os::bundle_of_exe`, tested everywhere; empty on
  Windows without allocating) is the `.app`: `UiHdApp::find_dir` tries `Contents/Resources/hd_ui` first (Finder launches
  have cwd `/`), `disc_places_here` looks for `.iso`/`.cdr` beside the `.app` instead of in `Contents/MacOS`. The log
  (`platform/app_log_macos.h`, only the `nightfire` target, `NF_APP_LOG`): `~/Library/Application Support/Nightfire
  PC/nightfire.log` (previous run `nightfire.prev.log`), an English header (version, build, arch and Rosetta, macOS, model,
  CPU, memory, every `MTLDevice`, app path, arguments), then fds 1/2 become pipes that a non-allocating thread copies to
  the log (home folder masked as `~`, `app_log.h`) and to the old fds (Terminal and CI still see everything); stdout is
  line-buffered; `crash_report_flush()` (POSIX only, `crash_report_set_flush`) makes the crash report and
  `os::exit_process` wait up to 1 s for the copy; `-psn_` arguments are dropped before `nf_app_main`.
  `tools/ci/symbolize.py` accepts paths with spaces. The Mac zip (`tools/make_release_mac.py`, on a Mac): `ditto` the
  bundle, `lipo` must show both archs, `dsymutil` (the dSYM outside the zip), `strip -S` (no build paths), the bundle's
  `hd_ui` replaced by `make_release.tracked_hd_ui()` (exactly the Windows zip's list: CMake never deletes a resource git
  dropped from an old build's bundle), `plutil -lint`,
  `codesign --force --deep -s -` and `--verify --deep --strict`, `README-mac.txt`/`LICENSES-mac.txt` as `README.txt`/
  `LICENSES.txt`, `make_release.check_tree` (now with a `large_ok` parameter; the Windows zip is unchanged) with the git
  name/e-mail and `/Users/<name>/`, `ditto -c -k --keepParent` into `Nightfire-PC-mac-<git describe>.zip`. The CI's macOS
  job (timeout 15 min) builds universal, runs nf_tests and the Metal conformance in both halves (x86_64 by `arch -x86_64`,
  Rosetta installed if missing), the launcher capture in both, makes the zip, unzips it, runs the app through
  LaunchServices (`open -W -n`) and Rosetta, checks the log and compares the launcher captures with the build's, and
  uploads the zip as the `nightfire-pc-macos` artifact (never a release) and the dSYM with the captures. Rules: anything
  the program reads beside its executable must also be found in the bundle (`os::bundle_dir`) and nothing is written
  inside it (`os::user_files_dir`); a new player-facing Mac fact goes in `tools/release/README-mac.txt`.
