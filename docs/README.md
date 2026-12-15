# docs

Two kinds of files live here.

**Reference split out of `AGENTS.md`** (English, topic by topic; read the one you need, not all of them). `AGENTS.md` is the
short always-loaded guide; these hold the long subsystem conventions, commands and status log, moved out verbatim.

**Original project docs** (Portuguese): the studies and format/engine write-ups.

| File | Holds |
|---|---|
| [formats.md](formats.md) | every file format decoded so far |
| [engine.md](engine.md) | ACTION.ELF architecture: boot, main loop, GameFlow, frame pipeline |
| [port.md](port.md) | `nightfire.exe` usage and renderer architecture |
| [design.md](design.md) | the Modern menu style's design system |
| [driving.md](driving.md) | the `DRIVING.ELF` study and port |
| [cxbx.md](cxbx.md) | the nightfire-cxbx study |
| [remix.md](remix.md) | the RTX Remix study and `d3d9ff` prototype |
| [mods.md](mods.md) | plan for community mods |
| [setup.md](setup.md) | environment setup and how to run each tool |

## Reference (English)

| File | Holds |
|---|---|
| [layout.md](layout.md) | Every directory under `src/`, `tests/`, `tools/` with what it contains. |
| [commands.md](commands.md) | The full command catalogue: builds for each platform, every check tool, and every `--screenshot`/`--bench`/`nf_driving` recipe. |
| [engine-core.md](engine-core.md) | Memory, the original loader, objects, collision, doors, the game loop, capture/debug helpers, static constructors, stubs, GameState. |
| [rendering.md](rendering.md) | Visibility, first-person view model, sky, tick interpolation, GS state, lighting, fog, particles, fades/blur/load screen, weather, skinned meshes, HD textures, RTX Remix path. |
| [player-gameplay.md](player-gameplay.md) | The player, input, weapons, per-level tuning, modern aiming and weapon wheel, gameplay polish, effects, pickups, destruction, stats and score, campaign objects, security. |
| [animation-ai.md](animation-ai.md) | Skeletal animation, faces/morphs, scene scripts, AI characters (drones), navigation, vision, weapons, spawners. |
| [ui-hud.md](ui-hud.md) | HUD panes, missions, the 2D sprite/text layer, the optional HD 2D layer. |
| [menus-game.md](menus-game.md) | Menu system, animated pause background, front end, dossier and cheats, codename options, memory card, PC text overrides. |
| [menus-pc.md](menus-pc.md) | nightfire.ini, PC options in menus, graphics adapter, benchmark, PC controls pages, mouse in menus. |
| [menus-modern.md](menus-modern.md) | The port-side Modern UI: tokens, kit, screens, the bridge to the game's menus, front end, dossier. |
| [audio-movies.md](audio-movies.md) | EE/IOP/SPU2 sound stack, PSS movies, the port's own MPEG-2 decoder. |
| [platform.md](platform.md) | Two builds (x86/x64, P32), platform interfaces and backends, the user's disc, the launcher, release zip, crash reports. |
| [macos.md](macos.md) | Headless build, macOS backends, Metal renderer, vector drawing off Windows, the .app package. |
| [status-port.md](status-port.md) | What is done for the ACTION.ELF port, UI, platform, macOS. Update with each milestone. |
| [status-driving.md](status-driving.md) | What is done for the driving missions (Paris), by phase, plus the Xbox/cxbx reference studies. |
| [known-gaps.md](known-gaps.md) | Agreed order of remaining work. Item numbers are cited from code and docs. |

## Section name -> file

Code comments and docs cite these names (e.g. "see Tick interpolation in the conventions").

| Section (first words of the bullet) | File |
|---|---|
| Memory | [engine-core.md](engine-core.md) |
| Original loader | [engine-core.md](engine-core.md) |
| `nightfire.exe` loads levels exactly like the game | [engine-core.md](engine-core.md) |
| Objects | [engine-core.md](engine-core.md) |
| Collision | [engine-core.md](engine-core.md) |
| Doors | [engine-core.md](engine-core.md) |
| `--screenshot` ignores mouse and keyboard | [engine-core.md](engine-core.md) |
| The game loop is the ported `GameFlow_Main` | [engine-core.md](engine-core.md) |
| Port-only debug helpers in `main.cpp` | [engine-core.md](engine-core.md) |
| `nf_loader_check` also runs two seconds of game | [engine-core.md](engine-core.md) |
| Static constructors | [engine-core.md](engine-core.md) |
| `GameState` | [engine-core.md](engine-core.md) |
| Code layers | [engine-core.md](engine-core.md) |
| Visibility | [rendering.md](rendering.md) |
| First-person view model and the depth clear | [rendering.md](rendering.md) |
| The sky | [rendering.md](rendering.md) |
| Tick interpolation | [rendering.md](rendering.md) |
| GS state | [rendering.md](rendering.md) |
| Tweak | [rendering.md](rendering.md) |
| Lighting = the VU1 microprogram | [rendering.md](rendering.md) |
| Fog | [rendering.md](rendering.md) |
| Particles | [rendering.md](rendering.md) |
| Screen fades, screen blur and the load screen | [rendering.md](rendering.md) |
| Weather and scenery | [rendering.md](rendering.md) |
| Skinned meshes | [rendering.md](rendering.md) |
| HD textures | [rendering.md](rendering.md) |
| RTX Remix path | [rendering.md](rendering.md) |
| The player | [player-gameplay.md](player-gameplay.md) |
| Input | [player-gameplay.md](player-gameplay.md) |
| Weapons | [player-gameplay.md](player-gameplay.md) |
| Per-level tuning | [player-gameplay.md](player-gameplay.md) |
| Modern aiming and the weapon wheel | [player-gameplay.md](player-gameplay.md) |
| Gameplay polish | [player-gameplay.md](player-gameplay.md) |
| Effects | [player-gameplay.md](player-gameplay.md) |
| Pickups | [player-gameplay.md](player-gameplay.md) |
| Destruction | [player-gameplay.md](player-gameplay.md) |
| Player statistics and score | [player-gameplay.md](player-gameplay.md) |
| Campaign completion | [player-gameplay.md](player-gameplay.md) |
| Security and the remaining gameplay objects | [player-gameplay.md](player-gameplay.md) |
| Animation | [animation-ai.md](animation-ai.md) |
| Faces | [animation-ai.md](animation-ai.md) |
| Scene scripts | [animation-ai.md](animation-ai.md) |
| AI characters | [animation-ai.md](animation-ai.md) |
| HUD and mission | [ui-hud.md](ui-hud.md) |
| 2D layer | [ui-hud.md](ui-hud.md) |
| HD 2D layer | [ui-hud.md](ui-hud.md) |
| Menus | [menus-game.md](menus-game.md) |
| The animated pause background | [menus-game.md](menus-game.md) |
| Front end | [menus-game.md](menus-game.md) |
| Dossier and cheats | [menus-game.md](menus-game.md) |
| Codename options | [menus-game.md](menus-game.md) |
| Memory card and saved profile | [menus-game.md](menus-game.md) |
| PC text in place of PS2-hardware text | [menus-game.md](menus-game.md) |
| PC settings | [menus-pc.md](menus-pc.md) |
| PC options in the menus | [menus-pc.md](menus-pc.md) |
| Graphics adapter | [menus-pc.md](menus-pc.md) |
| Benchmark | [menus-pc.md](menus-pc.md) |
| PC controls in the menus | [menus-pc.md](menus-pc.md) |
| Mouse in menus | [menus-pc.md](menus-pc.md) |
| Modern menu style | [menus-modern.md](menus-modern.md) |
| Audio | [audio-movies.md](audio-movies.md) |
| Movies | [audio-movies.md](audio-movies.md) |
| The port's MPEG-2 decoder | [audio-movies.md](audio-movies.md) |
| Two builds, x86 (the reference) and x64 | [platform.md](platform.md) |
| Platform interfaces and backends | [platform.md](platform.md) |
| The user's disc | [platform.md](platform.md) |
| The pre-game launcher | [platform.md](platform.md) |
| Release zip | [platform.md](platform.md) |
| Crashes | [platform.md](platform.md) |
| macOS and Linux headless build | [macos.md](macos.md) |
| macOS backends | [macos.md](macos.md) |
| Metal renderer | [macos.md](macos.md) |
| Vector drawing off Windows | [macos.md](macos.md) |
| macOS package and install | [macos.md](macos.md) |
