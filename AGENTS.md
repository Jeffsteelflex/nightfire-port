# AGENTS.md — Nightfire PC port

Guide for working on this repository. This file is the short, always-loaded core; the long topic reference lives in
`docs/` (index below; start at `docs/README.md`). Keep both current: update the matching status file and any changed command or
convention in the same commit as the change.

## Goal

Native Windows port of *007: Nightfire* (PS2, NTSC-U, SLUS-20579), with PC features the original
lacks: any resolution and aspect ratio (4K, ultrawide), raw mouse + keyboard, high frame rates.
Performance target (user, 2026-10-10): 60 fps on integrated GPUs with the default settings, no upscaler needed.
Measured with `--bench` (see Status): met on this machine's Radeon iGPU, 144 fps or more at 1080p.
Long-term (user, 2026-10-11): a "007 Anthology" of 007 games never ported to PC, built the same way. Keep the PC
platform layer (`src/platform`), the Modern UI kit (`src/ui`) and the PS2-library replacements (libmc card, libpad,
PSS movies, SPU2) free of Nightfire specifics where it costs little, so they can become a shared library later.
Strategy: rebuild the game from its own executables. Reverse-engineer the data formats, decompile
the game logic function by function into C++, and replace the PS2 platform layer (GS, VU0/VU1,
IOP, SPU2, CD) with a PC implementation.

## Hard rules

- **Never commit game data.** `.gitignore` excludes the ISO, `*.ELF`, `FILES.BIN`, `DRIVING/`,
  `MODULES/`, `MOVIES/`, `PS2/`, `extracted/` and `out/`. Before committing, `git status` must show
  only source, tools and docs. Anything derived from the disc (models, textures, decompiled C dumps)
  stays in `extracted/` or `out/`. Small facts (names, offsets, a 45-entry cutscene name list in
  `tools/data/`) are fine.
- **Preserve original behavior** when porting a function, including bugs, unless it would corrupt
  memory or crash. Document every intentional divergence in a comment at the function and in the
  file header. Examples already in the code: `Mat_Inverse`, `Quat_Slerp`, hashtable type-7 range.
- User-facing text, docs (`docs/*.md`), code comments and commit messages are in **Portuguese**
  (the user's language). This file is in English by request. Exception (user, 2026-10-08): text shown
  **inside the game** (menus, port-only option pages, labels) is **English**, like the game's own text;
  the port-only labels keep a Portuguese variant (`[ui] language_pc = pt`), off by default.
- Commit message trailer: `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`
  (or whatever attribution the current system reminder specifies).


## Repository layout (short)

Full table with every module: [docs/layout.md](docs/layout.md).

| Path | Contents |
|------|----------|
| `src/core`, `src/data` | binary helpers, XXH3, SVG reader; ELF reader, `FILES.BIN`, level packs, map items, MIPS interpreter |
| `src/game` | boot, static init, HUD/menu tables pulled from the ELF, `LevelScene` |
| `src/engine` | **code ported from ACTION.ELF** (one module per subsystem: player, AI, menus, sound, scripts, HUD...) |
| `src/platform` | platform interfaces (no system headers) + Windows/POSIX/macOS/null backends; `psi*` = the PC side of the engine's platform interface; SPU2, sound driver, movies, MPEG-2 decoder |
| `src/render` | renderer facade, D3D11 and Metal backends, Remix D3D9 path, HD 2D layer, tick interpolation, launcher app |
| `src/ui` | the Modern menu style (port-only, GPU-free, tested) |
| `src/driving`, `src/driving_app` | the DRIVING.ELF port (namespace `drv`) and `nf_driving` |
| `src/app` | `app_main.cpp`, `nightfire.exe`'s loop; macOS bundle files |
| `tests/` | `nf_tests` (no game data) and the `nf_*_check` tools that run against real data |
| `tools/` | Python tools (formats, exporters, Ghidra scripts, `check_platform.py`, release scripts) |
| `hd_ui/` | HD 2D layer's `map.json`, SVG assets, fonts, design tokens |
| `docs/` | project docs: Portuguese studies (`formats`, `engine`, `port`, `design`, `driving`, `remix`, `mods`, `cxbx`, `setup`) and the English reference split out of this file; index in [docs/README.md](docs/README.md) |

## Environment (this machine)

- Windows 11, Git Bash for shell commands. Game files extracted from the ISO sit in the repo root, and so does the ISO
  itself (`007 - Nightfire (USA).iso`, git-ignored; `Mount-DiskImage` on it gives a drive letter like a real DVD).
- Remotes (user, 2026-10-11/12): `origin` is a private GitHub repository with the full history, only `main` pushed
  (to work from other devices; push main after each merge). `public` is a public repository (user decision, 2026-10-12)
  that only gets versions: one commit per version, the tree of `main` at that point, authored by that account (its
  GitHub noreply address), parent = the previous version, tag `vX.Y`; the private history is never pushed there. Never
  push game data to either. No account name or e-mail goes into the tree (both are in the local git config): grep the
  tree before each version. This checkout picks the account per remote through a repo-local `credential.helper` (the
  URL's user name selects the `gh auth token --user`; the GitHub CLI's active account here is a work account). Another
  device needs its own copy of the game files at the repo root and the Windows toolchain to build or run anything; a
  cloud session can only read and edit code and docs.
- Remotes in other checkouts (2026-12): a clone may instead have `origin` = the upstream project (read-only for most
  contributors) and a second remote = the contributor's own fork, with feature branches pushed to the fork and PRs opened
  from it. Check `git remote -v` before assuming the layout above; the rules about game data and account names in the tree
  apply to every remote.
- CI (user, 2026-10-12): there is no Mac; GitHub Actions on the private repository (`origin`, Actions enabled) compiles
  and tests the Linux headless build and the macOS window build (`.github/workflows/portable.yml`): push to the branch `ci/portable` to run
  it (never every push to main). The GitHub CLI's active account here is a work account: prefix `gh` calls on the
  private repo with `GH_TOKEN=$(gh auth token --hostname github.com --user <owner>)` (the owner is the user part of
  origin's URL); never print the token. macOS minutes cost 10x and are limited on the free plan: get Linux green first.
  No game data, secrets or disc-derived artifacts in CI.
- Compiler: **Visual Studio Build Tools 2026** (MSVC 14.51, CMake, Ninja; x86 target) at
  `C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools`. VS 2022 Community has no C++ workload.
- Ghidra 12.1.3 at `C:\Tools\ghidra_12.1.3_PUBLIC` with ghidra-emotionengine-reloaded v2.1.37
  (must match the Ghidra version exactly). GUI project: `ghidra/`; headless project used by scripts:
  `out/ghidra_headless/` (separate because the GUI locks its project).
- Python 3.12, standard library only (no numpy/Pillow). Set `PYTHONIOENCODING=utf-8` when printing.


## Build and test (essentials)

The full catalogue (every platform build, check tool and `--screenshot`/`--bench`/`nf_driving` recipe) is in
[docs/commands.md](docs/commands.md). `--screenshot` renders offscreen, writes a PNG plus `<png>.txt`
(a report of camera, draws, HUD, audio...), and exits: use it to verify rendering changes.

```bash
# Release build into build/Release (CMake + Ninja). From Git Bash, go through PowerShell:
powershell.exe -NoProfile -Command "& cmd.exe /c '\"C:\Projects\Nightifire Port\build.bat\" Release'"
# The 64-bit build (see "Two builds" in the conventions) into build/x64/Release; the same tools and checks run there:
powershell.exe -NoProfile -Command "& cmd.exe /c '\"C:\Projects\Nightifire Port\build.bat\" Release x64'"
./build/x64/Release/nf_tests.exe          # x86's tests plus arena_* (window, allocator, game stack)
./build/x64/Release/nf_loader_check.exe . # must match x86's output (addresses masked); see docs/port.md "64 bits"
./build/Release/nf_tests.exe              # unit tests; optional name filter as first argument
python tools/check_platform.py            # no system header, API or MSVC-only construct outside the backend files (also nf_tests "platform")
powershell.exe -NoProfile -Command "& cmd.exe /c '\"C:\Projects\Nightifire Port\build.bat\" Release headless'"   # the neutral code + nf_tests with the null backends, no Windows API (build/headless/Release)
# Linux (GCC/clang): 64-bit headless with the POSIX backends (+ nf_app_check: the nightfire loop compiled, not linked); the CI does it:
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DNF_HEADLESS=ON && cmake --build build && ./build/nf_tests
# macOS (Apple clang): the window build (the macOS backends, nightfire with the Metal renderer), universal (arm64 + x86_64; -DCMAKE_OSX_ARCHITECTURES=arm64 for one); the CI does it:
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build && ./build/nf_tests && ./build/nf_window_smoke
./build/Release/nf_level_check.exe .      # loads all 35 levels from the real data; must report 0 unresolved
./build/Release/nf_loader_check.exe .     # loads all 36 packs with the ported original loader; must report 0 differences
```

## Decompilation workflow

1. Export the function: `tools/ghidra_headless.sh decomp <Name>` (C into `out/decomp/`) and the
   disassembly with the `ExportDisasm.java` post-script (see `docs/setup.md`). Find callers with
   `tools/ghidra_headless.sh callers <Name>`, call trees with `callgraph <depth> <Name>`.
2. Read the disassembly whenever VU0 macro instructions appear (`lqc2`, `vmul.xyz`, `vcallms`...):
   Ghidra drops the destination mask, and the mask decides whether the `w` lane is written.
3. Port into `src/engine/<module>.cpp`, keeping the original name and parameter order (signatures
   come from the mangled names in `out/functions.tsv`; `_VECTOR`, `MATRIX`, `quaternion_tag` are in
   `src/engine/ps2types.h`). Put `// [decomp] 0x<address> <Name>` right above the definition.
4. Add tests in `tests/` that check **independent properties** (identities, round trips, known data
   values) and document preserved quirks. Never test an implementation against a copy of itself.
5. Run `python tools/decomp_status.py` (progress, and it fails on wrong or duplicate markers).
   `--missing <prefix>` lists what is left in a module.

Regenerate the analysis inputs after Ghidra changes: `ExportAllCalls.java` → `out/functions.tsv`,
`out/calls.tsv`; `ExportHwUse.java` → `out/hwuse.tsv`; then `python tools/layers.py --json out/layers.json`.


## Engine conventions to remember

- Matrices are **row-vector** (`v' = v * M`), translation in row 3; `RotPreTransVec` proves it.
  The D3D11 shaders use `row_major` so engine matrices go in unchanged.
- Placement rotation is `RotMatrix(euler)`; the quaternion stored in block `0x1A` is the conjugate and
  is stale in ~1% of entries. `Quat_EulerToQuat` uses a different axis order than `RotMatrix`.
- Quaternions: most code is `(x, y, z, w)`; `Quat_QuaternionMultiply` and `Quat_QuaternionToMatrix`
  are scalar-first `(w, x, y, z)`.
- `PS2Sinf*` is a degree-9 polynomial on the VU0, not `sinf`; ported with the same coefficients.
- Frame timing: logic reads `FRAME_RATE_MUL` etc. from `GS_SetRefreshRate`; the PS2 runs 60 fps and
  drops to 30. 237 functions use these globals; some divide by `FRAME_RATE_INT` (only exact for
  divisors of 60). Done: 60 Hz logic (30 under load, as on the PS2), `Game_Draw` once per tick, video frames
  interpolated between the last two ticks (see "Tick interpolation").
- Hashcodes: the high byte is the type (`01` map item, `02` entity, `04` animation, `05` skin,
  `06` script, `07` level pack). The global table lives in `src/engine/hashtable.cpp`.

Subsystem conventions (read the one you are touching; do not load them all):

| Topic | File |
|---|---|
| Two builds x86/x64 and `P32`/`F32` pointer rules, platform interfaces and backends, the user's disc, the launcher, release zip, crash reports | [platform.md](docs/platform.md) |
| Linux headless build, macOS backends, Metal renderer, vector drawing off Windows, the `.app` package | [macos.md](docs/macos.md) |
| Memory, original loader, objects, collision, doors, game loop, capture/debug helpers, static constructors, stubs, `GameState` | [engine-core.md](docs/engine-core.md) |
| Visibility, first-person view model, sky, tick interpolation, GS state, lighting, fog, particles, fades, weather, skinned meshes, HD textures, RTX Remix | [rendering.md](docs/rendering.md) |
| Player, input and bindings, weapons, per-level tuning, modern aiming/weapon wheel, polish, effects, pickups, destruction, stats/score, campaign objects, security | [player-gameplay.md](docs/player-gameplay.md) |
| Animation, faces, scene scripts, AI characters (drones) | [animation-ai.md](docs/animation-ai.md) |
| HUD and mission, 2D layer, HD 2D layer | [ui-hud.md](docs/ui-hud.md) |
| The game's menus: menu system, front end, dossier/cheats, codename options, memory card, PC text | [menus-game.md](docs/menus-game.md) |
| `nightfire.ini`, PC options pages, graphics adapter, benchmark, PC controls pages, mouse in menus | [menus-pc.md](docs/menus-pc.md) |
| Modern menu style (tokens, kit, screens, the bridge to the game's menus) | [menus-modern.md](docs/menus-modern.md) |
| Audio (EE/IOP/SPU2), movies, the port's MPEG-2 decoder | [audio-movies.md](docs/audio-movies.md) |

Code comments and other docs cite these subsystems by name ("Tick interpolation", "Two builds"...):
[docs/README.md](docs/README.md) maps every section name to its file.

## Tooling gotchas

- Long bash heredocs containing quotes sometimes fail with `unexpected EOF while looking for
  matching '`. Write the script to a file with the Write tool and run it instead.
- Arguments with `|` passed to `analyzeHeadless.bat` are interpreted by `cmd`: pass one regex per
  argument (`"re:^Vec_.*" "re:^Mat_.*"`), not an alternation.
- Run `build.bat` through PowerShell as shown above; `cmd //c build.bat` from Git Bash can fail to
  find the script.
- To check a rendering change, build the previous commit in a `git worktree` (its own `build.bat`),
  render both with the same `--cam x,y,z,tx,ty,tz --screenshot`, and compare with
  `python tools/pngdiff.py a.png b.png`. Put the camera inside the map: portal visibility hides
  almost everything from outside. `nf_loader_check` prints each level's player start
  (`jogador=x,y,z frente=fx,fy,fz`); the eye is 1.6 above it.
- An exception escaping a test is caught by `nf_tests` and reported as a failure; an access violation prints the call
  stack (`nf_tests` installs `nf::install_crash_report()` too).
- `nf_tests` starts every test with a disconnected `ScriptedPadSource` (`tests/test_main.cpp`): a real controller
  plugged into the machine used to leak into the tests' actions (random failures) and could rumble.
- `out/clean.sh` used to cut decompiled functions at 400 lines (fixed); re-read anything long that was
  decompiled before.
- The viewer server (`.claude/launch.json`, port 8137) is stopped when the session restarts; start it
  again with the preview tool before using the browser pane.


## Status

Update the matching file with every milestone, in the same commit:

- [status-port.md](docs/status-port.md): what is done for the on-foot game (ACTION.ELF port), UI, audio, movies, platform and macOS.
- [status-driving.md](docs/status-driving.md): the DRIVING.ELF port (Paris) by phase, and the Xbox/cxbx reference studies.
- [known-gaps.md](docs/known-gaps.md): remaining work in agreed order (item numbers are cited from code and docs).

Headline state: ACTION.ELF is ported function by function (~80% of its bytes, 2,116 functions: `python tools/decomp_status.py`);
the single-player campaign, front end, menus, sound and movies run on Windows x86/x64, with CI-built macOS (Metal) and Linux headless
builds; the driving missions are skipped in `nightfire.exe` while `nf_driving` plays Paris start to end (docs/driving.md).
