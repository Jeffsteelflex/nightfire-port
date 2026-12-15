# Known gaps / next steps

Agreed order of remaining work. Item numbers are cited from code and docs.

_Moved verbatim out of `AGENTS.md` so that file stays short. English on purpose (the in-repo exception to the
Portuguese docs rule, as for AGENTS.md itself). Section names below are cited from code comments and other docs;
`docs/README.md` maps every name to its file._

Known gaps / next steps (agreed order: 1 next, then the rest):
1. AI (`NDrone2`), so there is something to shoot. Done: the core, the navigation network, the
   vision, the body, the weapons, the triggers, the spawners (`DroneSpawner_*`) and every state except
   the bots' (`Bot*`); 3 `PlayScript` is in `drone_script.cpp` and `estados da IA sem porte` is empty.
   Active drones that start at the same spot climb each other (`Drone_FeetOnPoint` accepts a drone as
   floor, like the original); the stacked `NinjaStand` drones of 07000016 (`variação` ~10 m) were
   spawner templates, which the spawner now takes off the map at load (`variação` 0.00). Add each
   state to `NF_DRONE_STATES` in `drone.h` (that also registers it in `Drone_ResolveCode`). The hostage messages
   (`Text_AddMsg`) are queued and wait for the HUD.
   Places where the combat states would read an invalid address are guarded and counted in
   `g_drone_combat_guards` (`nf_loader_check`: `guardas do combate da IA`, printed only when nonzero).
   Spawner leftovers: the radio call of the kind-3 waves in 0700000c/0d (`NDrone2_PlaySFX` with a null
   `DCVars_tag`, guarded in the port, and no disc spawner reaches it). `NDrone2_CreateNinjaEyes` (the ninjas' eyes,
   360 bytes) is still a stub, now called every tick by the ninja DTYPE control too; `BOT_fellOutMap` is the bots' side
   of `Drone_FellOutMap`. To check in play: the smoke cloud (`Occlude_Create`) on screen (model 0x2000273, only where a
   level loads it) and drones fleeing a grenade or stunned by a flash grenade (the unit tests and `nf_loader_check`
   prove the paths, not a scripted fight).
   Then the rest of the menus (item 6), multiplayer (bots: `BOT_*`).
2. Lighting leftovers (the lightning beams `Lightning_*` and `Particles_*`, empty on the PS2, are done; the
   searchlights are done too: their spot carries a kind-2 light; to confirm on hardware that the VU1 light really sits at the spot's placement, as
   `psiLight_SetLights` reads `light_tag::pos`, while the 4 m reach follows the moving spot); to
   confirm against PCSX2 or hardware: the fog's Z-to-alpha mapping (`CreateMoveRG2BA`), the fog on
   the back sky layer, the 07000041 dest-alpha mask meshes, the room-light tint of objects with
   flag 0x800 (`View_SetupRenderModes_Tweak`: the items in 07000001's room 59, light (40, 30, 26),
   come out at ~15% brightness), and `SqueezeColourIn` 0x91 (the PS2's copy to the display buffer brightens every
   frame by 13%; not applied). `BodyGlow_Create` (the glow of bodies in infrared vision mode 2) is still a stub;
   `Bubble_Update`, `Sunreflection_Update` and `Corona_Update` are not ported (no placement reaches them in single
   player by `nf_loader_check`, and nothing in the ELF calls `Corona_Update`).
3. HD texture leftovers: PNG replacements (WIC), animated texture frames beyond the first,
   textures used with palettes the pack lacks (could fall back to the same texels with another
   palette, at the risk of wrong colors).
4. Player leftovers. Done (see "Gameplay polish"; rain, snow and the env-map routine 0x2e0: "Weather and scenery",
   "Lighting"): torso
   aiming, auto-aim, the laser pointer, the watch and the beams, the underwater camera and ripples, rigid bodies, the
   deployable minigun and the rest of collision; the screen blur they ask for is drawn ("Screen fades, screen blur and
   the load screen"). Their leftovers: the probes that
   need the player active do nothing in 07000002's intro scene (the enemy 44 m away, the water dive); a capture of the
   deployable minigun (only the probe and a unit test place it); the player's body aims only in multiplayer
   (faithful). Campaign (docs/engine.md "Campanha: o que falta
   para completar"; ladders, grapple, ropes, ziplines, creep walls, locks, the Q-Worm, camera subjects, turrets,
   copters, simple scripts, security cameras, monitors, searchlights, mines, shooters, inverters, the mounted gun, the
   quake, the space station and the rigid bodies are done and the audit finds no blocker): still provisional, none
   blocking an objective by the audit: none in the campaign levels (the cosmetic ones are done: "Weather and scenery");
   the 29 left are the multiplayer arenas' cars and one in 07000046 (`Car_Create`); a
   full scripted playthrough of a mission (the probes and captures prove each mechanism, not every room-to-room path);
   07000002's two monitor cameras (no alarm, no beam) never see the player from the probe's spot in front of them (to
   check in a capture). In the renderer: the 3D views of the special
   cameras 5-10 (4 is drawn during scripted scenes; their 2D is; the monitors do not need them: the PS2 shows a
   security camera through camera 0). The screen fades, the flash and the load screen are done.
5. Animation leftovers: `AnimDebug*`. Faces and torso aiming
   are done (see "Faces", "Gameplay polish"); to confirm on PCSX2 or hardware: the eyes of characters that track nothing
   (targets 12/13 at 1) and that every face counts as close in single player; the D3D9 Remix path draws faces in the
   rest pose.
   Scene scripts: the fades of GameFlow state 0xd before a NIS and of cameras 0/4, and skipping a scene (Enter/Space,
   pad Start/A: action 0x19 -> `Script_FFwd`), are done; a dedicated "skip" binding is not (the game reads the Start
   action, so the pause key skips).
6. (`hashtable_*` is done: all 14 functions of the ELF carry `[decomp]`.)
   HUD and mission leftovers: multiplayer panes and the
   radar are ported but unexercised (`MP_*` stubs).
   Menu leftovers: the front end's other handlers (null entries in `kHandlers`, counted as stubs): multiplayer
   (`P_MP*`, `C_SBMP*`, `C_RBMP*`, `C_SBBOTS`, `C_MPDBG`), `P_FMVTEST`; the driving missions (DRIVING.ELF; the port skips them; study and plan in docs/driving.md); the language page's display branch is
   ported but never shown in the US version; the debug "Previews" plays only the scripts loaded in the current level, like the original;
   the stats' callers outside the ported code (`GT_Update` shots, `Copter_Update` hits, `BOT_*` health, the
   DRIVING.ELF exchange `Boot_*PTPData`), the
   multiplayer score tab of `C_GCPAUSE_Handler` (abbreviated), `Combo_*`/`Spin_*` (no such control on
   the disc). (The 0x10000184 image of the pause panel, texture 0x030000db at alpha 0x50, additive, is animated on the
   PS2: `psiDecompressWoman` draws a woman's silhouette filled with fire into it while paused; ported on 2026-10-13, see
   "The animated pause background"; the image stored in the pack, party lights and a man raising a glass, is never
   shown. Left there: a check on PCSX2 or hardware of the first paused ticks (black until the first frame) and of the
   frame rate at 30 fps (one RLE frame per tick, as the MIPS reads). The small squares next to RESTART/REPLAY and the
   video page's "60" are the green exit sign on 07000012's far wall seen through the panel's glass.)
   PC options in the menus (user request, 2026-10-08). Done (see "PC options in the menus" in the
   conventions): the pause row and the tabbed page 0x40000060 (resolution, display mode, VSync, FOV, render
   scale, MSAA, texture filtering, HD textures, HD UI, HUD anchoring, language, controls, keys) on the
   game's own controls, saved in `nightfire.ini`, and the mouse in every menu. Left: the AUDIO tab (hidden:
   the six tab names do not fit the band in font 2; its volume rows are still dimmed; the Modern AUDIO
   category has working volume sliders), the volume bars' look when
   not focused (the game draws only the fill: a value of 0 shows nothing), wheel scrolling of a tab's rows with the
   mouse over a slider or picker (the wheel goes to that control), DLAA/DLSS (item
   8; the row is there, dimmed), following the game's language for the
   port-only labels, exclusive fullscreen checked on hardware (it switches the monitor mode, so captures
   do not exercise it). (Alpha-to-coverage with MSAA is done: "PC options in the menus".) The game's own option
   pages for reference (front end, `08000002`): "Advanced
   Options" 0x4000002d (`P_CNOPTIONS_Handler`: vibration, auto aim, crosshairs, crouch and manual aim
   toggle/hold, weapon auto switch, flashing objects, HUD always on; bytes of `PlayerSetting[0]`),
   "AV Options" 0x40000031 (`P_CNAVOPTIONS_Handler`: music and effects volume, subtitles
   `DrawInfo[2]`, split screen `DrawInfo[0]`, speaker mode, widescreen `DrawInfo[1]`, screen adjust,
   restore defaults, credits, trailer), "Controller Setup" 0x40000022 (`P_CNCONTROLS_Handler`: 8 button
   styles `PlayerSetting::style`, Y-axis `invert_look`); `Menu_UpdateDefaultCodename` copies them into
   the codename profile (`def_codename`, 0x38 bytes) that the memory card saves.
   Controls (user request, 2026-10-08). Done (see "Input" and "PC controls in the menus" in the
   conventions): XInput through the virtual PS2 pad and the 8 styles, rumble, rebindable keyboard/mouse/
   wheel/pad, the controls and keys pages, `[controls]`/`[bindings]`, button prompts per device in the HD
   layer (see "HD 2D layer"). Left: prompts in the original 2D (still the PS2 symbols of 0x03000075: would
   need new symbol textures or text fallbacks); a physical pad test (only the
   scripted pad was exercised: XInput reading, rumble strength feel, the disconnect page with a real
   unplug); pads for players 1-3 (slot 4 is read but multiplayer is not ported; no multitap); DualShock/
   DualSense through raw HID (XInput only sees Xbox-compatible pads); `Input_Check4Combo` (cheat combos; `Input_Ready`
   now builds its `ComboKeysList` at every load, empty); the main.cpp debug keys (F2-F4, F12, PgUp/PgDn are refused
   by the capture; V, H, P, T are not and still toggle their debug views when bound); a rebinding entry for
   the free camera.
7. Platform: VU0 intrinsics header for the 233 inline-VU0 functions, saves. Easy-install leftovers: other disc versions
   (PAL `SLES-...`, Japanese) are refused (their data and offsets differ: a port of their own ELFs); images that are not
   2048-byte ISO 9660 (a raw `.bin/.cue`, a UDF-only image) are refused; a signed executable (SmartScreen warns about an
   unknown publisher); the x86 single-file copy needs the Visual C++ runtime (installed, or the zip's DLLs next to it);
   the HD texture pack is not looked for next to a DVD drive; drag-and-drop of an `.iso` on the launcher window; launcher leftovers: the keyboard in a real window was exercised only
   when Windows gave the new window the focus (later runs that would change the resolution by keys did not get it), so
   PLAY with a changed resolution or mode resizing a real window is untested (a capture checked the store and the menu
   style; captures are offscreen and never resize the window); closing the window while the file picker is open waits
   for the picker (it disables the game window, so only a posted WM_CLOSE reaches that). 64 bits (done for Windows, see "Two
   builds"; the platform interfaces are done too, see "Platform interfaces and backends"): the macOS port itself (stages
   3a-3c are done: the POSIX system layer and arena, the port's MPEG-2 decoder, the macOS backends of the window, input,
   pads, audio, images, file picker and discs, see "macOS backends"; 3d-A too: the Metal renderer, the Metal adapter list
   and the synthetic conformance test against the D3D11 references in the CI, see "Metal renderer"; and 3d-B, the vector
   drawing in CoreGraphics/CoreText with the port's SVG reader, see "Vector drawing off Windows"); left: the vector
   drawing's real-Mac checks (Retina sharpness and cost at 2x, the menus' feel), its HD fonts (DIN Alternate is ~8%
   narrower than Bahnschrift) and Menlo for the mono strip, the Metal renderer skipping the copy and upload of an
   unchanged vector raster (`UiRaster::version`); the Metal renderer's per-phase
   GPU times (`MTLCounterSampleBuffer` where the GPU has stage-boundary timestamps) and a real Mac run of the game itself
   (performance, Retina, VSync/ProMotion, the occlusion check); 3e, captures of the game compared between the two
   renderers; stage 4 is done too (the universal `.app`, the log, the Mac zip and the install guide, see "macOS package
   and install"); its leftovers: the forum testers' first runs (the Gatekeeper path on macOS 15 and on 11-14 with a
   really downloaded zip, App Translocation, whether `-psn_` still arrives, the icon in the Finder and the Dock, Game
   Mode, the log on a real account and a real crash reaching it, `hdiutil create -srcdevice` with or without `sudo`), a
   real Intel Mac (the CI runs the x86_64 half only through Rosetta), a published version with the Mac zip (the user
   decides; it stays a CI artifact), a Developer ID signature and notarization only if the user ever gets the paid
   account; from 3c: pad vibration (Core Haptics), a raw mouse delta (`IOHIDManager`; the `NSEvent` delta carries the
   system acceleration), the JIS keys, and everything only a real Mac can confirm (keyboard layouts, mouse feel, the
   trackpad's 40 points per notch, pads, speakers, Retina and the notch); the macOS libm differs from the UCRT, so if a
   capture diverges the port takes its own `fmath` functions;
   the x64 `RemixD3D9Renderer` path is untested (RTX is parked); x64 interactive play was exercised only through
   captures and `--bench` (no hand-played session yet). Done: the movies (see "Movies"); their
   leftovers: the D3D9 Remix path does not draw them, the movie's memory is not taken from the game heap
   (`AllocateMovieMemory`); a machine without any MPEG-2 MFT now plays them with the port's own decoder. Its leftovers:
   field pictures and dual prime (no movie of this game uses them; another Anthology game's might), NEON on ARM (the
   portable C++ is fast enough), and MF's IDCT rounding near ties cannot be reproduced without its algorithm. Done: the tick interpolation (see "Tick interpolation"; the view is smooth above 60 fps, with the frame
   cap). Its leftovers: particles and shards are drawn at the latest tick (no per-particle identity; the
   billboards face the tick's camera), the leading-edge culling of the instant mouse look on very fast turns (the
   game's frustum is per tick; widening it would change `unknown_fc`-based logic), the env-map rows and lights of
   the tick, checking the feel on real 120-240 Hz hardware (only simulated displays were captured).
   Adapter and benchmark leftovers (none needed for the 60 fps target): the Modern blur without the full-screen copy
   (downsample straight from the target, mix as a constant-factor blend: identical at full blur, ~0.6 ms less on the iGPU
   at 1080p), caching the Modern menus' `IDWriteTextLayout`s between frames (CPU), per-adapter defaults (e.g. a lighter
   texture filter on integrated GPUs) only if a weaker iGPU ever misses; checking `--adapter` on a machine whose monitor
   is on the iGPU (a laptop) and exclusive fullscreen there (it cannot cross adapters).
   Wide screens (user, 2026-10-08: 16:9 up to 4K is the target; super-ultrawide only if it is not
   too buggy): FOV is vertical 60 degrees (Hor+), so 16:9 shows 91 degrees across, 21:9 106 and 32:9
   128. Offscreen captures at 3840x2160 and 2560x1080 of 07000001 look clean; 7680x2160 renders too,
   with these to polish if ever wanted: a FOV option with a horizontal cap, a separate first-person
   weapon FOV, pillarboxing the scripted scenes (their cameras were framed for 4:3), the scope and
   night-vision overlays kept round with black sides instead of stretched, HUD anchoring to a 16:9/21:9
   safe area, and one capture showed a tall yellow streak from the ceiling to an enemy's muzzle flash
   (probably a bullet trail passing next to the camera, visible with the wide FOV; to confirm).
8. Next-gen visual mode (decided with the user, 2026-10-10): DLSS/DLAA is **not** a performance need (a PS2 scene is
   trivial for any modern GPU; the 200% render scale + MSAA already give supersampled quality), so it is no longer
   next. The baseline renderer must keep running at 60 fps on integrated GPUs without DLSS; keep the defaults light
   (measured 2026-10-10 with `--bench`: the Radeon iGPU runs the defaults at 1080p at 144 fps or more, see Status; rerun
   `python tools/bench_matrix.py` after renderer changes).
   The user is interested in an optional path-traced look through **NVIDIA RTX Remix** (path tracing, replaceable PBR
   materials; DLSS / Ray Reconstruction then make sense) and later DLSS 5 on top; the original look stays the
   default. Studied and prototyped (item 8b, docs/remix.md: a Remix-compatible D3D9 fixed-function path for the x86
   port through Remix's 32-bit bridge, `--renderer d3d9ff`). The cheap quality item instead of DLAA, alpha-to-coverage so
   MSAA smooths alpha-tested edges, is done (2026-10-11).
   Old plan, kept for reference — DLAA / DLSS Super Resolution (user request, 2026-10-07): NVIDIA Streamline over the D3D11 renderer. Needs per-pixel motion vectors (each
   draw's previous-frame matrix and previous skinning palette: the `DrawItem::interp` identity already pairs each
   draw with its previous tick, so keeping the previous video frame's interpolated matrices per id gives them;
   particles/effects handled apart, e.g. a reactive mask), the depth buffer (already there for the fog pass),
   sub-pixel camera jitter (per video frame, applied after the interpolated view) and the texture mip bias. The user has an RTX 5090 to test it. Later, optionally: DLSS 5 (generative
   "neural rendering", announced at GTC 2026), which also wants G-buffer inputs (albedo, normals;
   PS2 assets have no roughness/metal) and may require D3D12; it changes the original look, so it
   would be a toggle. The options page's GRAPHICS tab already has a dimmed "DLSS / DLAA: coming soon" row
   (`kPcRowDlss`) and the renderer already draws the 3D scene in its own target before the 2D (the
   render-scale/MSAA path), which is where an upscaler would sit.
8b. RTX Remix (user request, 2026-10-10; see "RTX Remix path" and docs/remix.md). Done: the study and the `d3d9ff`
   prototype. **Parked (2026-10-10):** the user's first test with the Remix runtime "did not work" (no Remix layer, no
   logs); the user decided to park RTX, the prototype stays as is. When resumed, first ask for: the command line and the
   working directory; `rtx-remix\logs\remix-dxvk.log`, `bridge32.log` and `bridge64.log` (Remix writes them in the
   **working directory**, not next to the exe), any `*.dmp`; the `rtx.conf`/`dxvk.conf`/`user.conf` in use (also read
   from the working directory) and `.trex\bridge.conf`; a capture report's `d3d9ff ... modulo` line; a photo of the
   screen. Seen in one offscreen capture with the Remix 1.5.2 install in `build\Release` (docs/remix.md "Situação"):
   the bridge and runtime start fine on the RTX 5090, but captures only show the 2D (Remix composes the path-traced
   image at Present), so only a windowed run can judge it; no `rtx-remix\logs` existed after the user's test, so the
   bridge may never have loaded (e.g. started without `--renderer d3d9ff`) or it ran from another folder. Next, in order: the user runs it under Remix 1.5.2 (camera, geometry-hash view, UI, skinning, lights,
   bridge frame rate); then a render-state cache and fewer calls (the 32-bit bridge pays per call), sending neighbouring
   rooms too (portal culling hides what path tracing needs) with Remix anti-culling, the level's lights through the
   Remix API via the bridge (stable hashes), a default `rtx.conf` validated in Remix, the Modern menus and HD 2D layer as
   a UI texture copied from D3D11, back-buffer resize, an options-page entry. Content (PBR textures, lights) is modder work.
9. HD HUD and UI (decided with the user on 2026-10-08: first the faithful HUD, done; then this).
   Done: the infrastructure (see "HD 2D layer" in the conventions: DirectWrite text, SVG/PNG image
   replacements from `hd_ui/map.json`, F4 toggle, edge anchoring, `--ui-inventory`, offscreen captures)
   and the first assets (crosshair, message band, 9 mm bullet stack, health gauge blades and ring); the
   menus (every piece in docs/port.md "Inventário dos menus" except the "007 nightfire" logo 0x0300016d),
   9-slice frames and the button prompts per device. Next: more HUD assets from the inventory (the copper
   armour blades, pane 1 sprites 0-7; the other bullet columns of `03000128`; touch/crouch icons; the Bond
   moment 007 (1:16) and arrows; scope, night-vision, X-ray and camera panes; lens flare; radar), the 0x0300016d logo, a check
   of the unseen 0x03000042 pieces (radio, volume bar, big arrows: front-end option pages) once those pages
   open, the tab bar of the tabbed PC page (done like the pause: text in the file's colours over the panel's
   band; a selected-tab piece, e.g. the highlight 0x03000042 [38, 19], if the text alone is too subtle), a
   DirectWrite layout cache,
   per-element anchor overrides if the touch grouping is not enough.
   Original plan: vector shapes (bars, frames, crosshair, radar) as SVG drawn with Direct2D, text with a
   vector (TrueType/OpenType) font through DirectWrite, both at window resolution over the D3D11 renderer;
   high-resolution images with alpha (PNG/DDS) only for illustrated icons (weapons, gadgets); a
   toggle between the original 2D and the HD layer. Checked in the faithful HUD (both are the game's
   behaviour): a new objective's band shows empty while its "NEW OBJECTIVE" title blinks
   (`HUD_UpdateStatusPane`, `fmod(time, 40) < 20`, text hidden for the first second), and in-scene
   subtitles page one full-width line at a time (07000001: "...my bodyguard. I " for ~5 s, then
   "assure you, she's quite skilled."; `Text_Update2Line` is the off-scene two-line kind). `Sprite_*`, `Text_*` and `Font_*` are ported and every 2D
   element reaches `RuntimeGfx::collect_frame` with its origin (`Psi2DOrigin`: sprite, texture hash,
   font, glyph, text, pass, run, alignment, baseline) and its PS2 rectangle, which is where the HD layer
   swaps the drawing per element (docs/port.md, "Camada 2D em alta definição"); the menu port
   (`MenuManager_*`) draws through it.
9a. Modern aiming and the weapon wheel (2026-10-10; see the convention). Left: the sight lines follow the top of the
   PS2 models (they have almost no rear-sight notch): 0x12/0x13 and 0x14/0x15 sit a little off (the rear aperture shows
   below the line); a hand-tuned row per skin if the user wants exact sights; the ADS arms are the hip animation with the
   upper arms lowered (no ADS animation exists), so the sleeve fills the lower centre; 0x42 and 0x45 (multiplayer maps
   only) are measured but unchecked; ADS for zoom weapons without a scope pane (0x18/0x19, 0x2a/0x2b) and the rocket
   launchers would need a look through their scope models; the wheel's icons (done, 2026-10-11: fixed slots, the dossier
   images cut out of the radar disc) have no HD replacement and are 128 px textures upscaled at 4K, and 7 classes have no
   dossier image (the punch, Kowloon Type 80, Delta Repeater, torpedo launcher, Q-Pen, Oddjob's hat, flare gun: text
   only); the first slow tick after opening waits one tick (the record length
   is only known at the next tick); real-hardware feel of the wheel with a pad (only the scripted pad was exercised).
9b. Modern menu style (user decision, 2026-10-08: Modern is the default, Original the faithful option). Done: the
   design system (docs/design.md, `src/ui`), the Modern PC options and the game's in-game menus (the pause with its
   tabs, mission failed, the results with stats) over the game's own menu logic (`engine/menu_modern.h`), the front end's single-player path and the
   controller-disconnected warning (`src/ui/modern_front.h`), the dossier (`src/ui/modern_dossier.h`), the credits and
   the single-player SCORE tab. Left: the pages that stay Original (the codename's Multiplayer Options, the screen
   adjust, the driving controller page); the trailer (the Modern AV Options is the AUDIO category, without its row);
   the game's mission
   picture is the 128x128 texture (sharp only with an HD pack), like the dossier's pictures; the multiplayer SCORE
   tab is wired but unexercised; the credits move in 60 Hz steps (the game's 2 PS2 pixels per tick, not interpolated);
   DLSS/DLAA (locked row); a visible mouse cursor in offscreen captures (the Windows cursor is
   not in the image); checking the feel of the animations and the pad (rumble-free, Start/B mapping) on hardware
   (captures only show single frames and a scripted pad).
9c. Audio leftovers (see "Audio"): the sounds of objects not ported yet, played from inside their own logic (the
   `*_Update` of cars, subs `Sub_*`/`MiniSub*` (turrets, copters, simple scripts, locks, rigid bodies, security
   cameras, searchlights, the SSys countdown voices, the mounted gun and the space laser are ported and play theirs);
   `Lightning_Create` is a beam between two objects and has no sound); the bots' (`BOT_soundEffect`,
   `BOT_handlePain`); an optional port-only limiter only if a listening test finds the faithful clipping harsh (docs/port.md
   "O nível da saída"); the SPU's Gaussian
   interpolation (cubic here); the timing of non-instant music jumps (the PS2 reads ~2 s ahead, the PC jumps after
   what already played) and the IRX's "just jumped" hold; the original Original-style AUDIO tab (dimmed rows); a
   listening check on real speakers and headphones (captures only measure WAVs) and of the XAudio2 latency.
10. Open questions: the common animation pack (`CommonAnimFile`). (Animation rate: scripts advance `speed` frames per 60 Hz tick; the exporter's
    30 fps assumption plays them at half speed.)
    `DRIVING.ELF` is no longer an open question: studied in docs/driving.md (2026-10-11). It is EA's engine (EAGL
    4.06.01 with 115 VU1 render methods shipped as data, REAL, CARP, SND with `SNDDRV.IRX`), sharing only the Sony SDK
    and the GCC runtime with `ACTION.ELF`; `DRIVING.SYM` comes from an earlier, 15% larger build, matched by
    `tools/driving_sym.py` (5,107 names in `out/ghidra_driving`, 68% of the game's functions); the hand-off is the
    0xA50-byte UberBond block at 0x100000 through `BASE.ELF`. A five-phase plan is estimated at two to three times the
    `ACTION.ELF` port so far (27-41 days with the Xbox version as the physics oracle, docs/driving.md section 9: read
    the Xbox pair of a function in `out/xbox/match.tsv` or `out/ghidra_xbox`, port from the PS2); the driving missions stay skipped (`Menu_PortDrivingSkipped`) until the user decides to
    start, and the recommended first step is a prototype that draws one EAGL car model with one render method plus the
    VU0 physics microcode under tests. The render half of that prototype is done too (docs/driving.md section 10: one car,
    the MatCar family verified against the original microprogram; glass and switch lights done too, section 14); the
    rest of phase 1 is done for the world (section 15: the visibility `Wmap`/`wn`/`VisC`, the scene objects' culling,
    `MatDynamicTexturePacked`/`MatBondScrollTexture2`/`MatBondFrameAnimPacked`) and for the car (section 16: Gouraud, the
    simple shadow, the `RVehicle` wheels and lamps, the vibration, `Master.def`, the characters in `--check`); left of
    phase 1: the rest of `RSceneObj` (culled and drawn as their source instance now) and the other tracks' world
    methods (single-layer scroll, underwater, `BondGouraud`); phase 2 gained the car's springs and effects, the map node
    and shadow brightness (`RLightManager`) and drawing the characters (skin methods, `EAGLAnimationBuffer`, the actors'
    lights; phases 2-4 16-27 days). Phase 2's living world is done since section 18 (the road network, the traffic, the
    triggers and four of their events, the `Smackable` scene objects); the mission's core is done since section 19
    (`SMissionManager`, the rules, the events' creation and the mission/HUD destructors, the `.loc`, a minimal HUD); left
    for Paris start to end (docs/driving.md sections 19, 21, 23, 24 and 26, 5-9 days; the enemy AI, the car's damage, the
    weapons tied to the AI, the bullets, the lock-on, the Q-Pulse, the autodrive state 2 and Bond's hands are done: Paris
    is won and lost by play since section 24): the shooting passengers' leftovers (section 26: the passengers, the trigger
    rays, `EHitWindow` and the impacts' gallery effects are done; left the bullet streaks `RBulletStreak` and muzzle
    flashes `RayShell::DrawTracers/DrawFlashes`, 0.5-1 day, `ActPoser`'s crossfade and the IK, 0.5-1 day, the
    characters' sound), Dominique and Bond in the car (`AICharacterPassenger`, `AICharacterBond`: not in Paris), the
    bullets' sparks and scorch, the smoke/oil zones of the player's weapons (Paris
    has no enemy helicopters: all 25 elements are type-1 cars) (the helicopter section's camera work and the triggers touched by rail instances are done since section 30), the
    effects' leftovers (section 25: the
    gallery, the particles, the explosion and missile lights, the scorch marks, the missile streak and the events 9, 196,
    250, 257 are drawn and checked; left the glares `RGlareManager`, the debris `RDebris`, the gallery's sounds, the
    instances' `TriggerFX` and dynamic lights `AddDynamicLightEffect`, the muzzle flashes and bullet streaks, the
    grenade streak, the bullets' and the radar's `ScorchWorld`, the events 36, 130, 173, 252/253, 279; 1-2 days), the HUD's
    leftovers (section 28: the movies and the real HUD are done; the pause menu, the "HUDQ" action queue,
    `ATargeting` and the car weapons' sounds are done since section 31; left the end-mission menu's restart, which
    `nf_driving` only counts);
    left of phase 2 (the `AIGroundVehicle` states 2, 3 and 5 are done
    since sections 24, 23 and 21): the grid's dynamic lists (a knocked object's moved trigger is found only in its old
    cells), `RPathEngine`, the `RAnimEngine` stimuli (the pieces of knocked objects, the car's springs), the `TriggerFX`
    effects, the other trigger events, `RSceneObj::UseArticle`/`Render` (drawn as the source instance), the traffic
    colours and the characters' placement (they are drawn and animated since section 20, the actor layer and its
    animation events are ported since section 24: left `BondGouraud`, the `ActActor`/`ActCharacter::Draw`, the crossfade
    modes, IK and the `ActAnimationDatabase` with `ALookup.bin`, 1-2 days). The sound is done for the SND stack, EA-XA, the IOP's SPU2 path and the player
    car (section 17); left: the IOP mixer (249 EA-XA timbres: the characters' `h*` banks, the henchmen's and Bond's
    yells and falls; the ambience `a*`; the car's off-road `SFX_OffRN`/`SFX_OffRoadSkid`: silent now), the other sound objects (traffic, the car's guns, horn and alarm, the
    world's `WSoundGroup`/`ASmackable`, the characters, the gallery's `gs` sounds; the EE mixer, the streams, `AStream`
    and `AFader` are done since section 27), SNDDRV.IRX run in the interpreter as a further
    check, and what only PCSX2/hardware can confirm (the SPU2's Gaussian interpolation, the output level, the 100 Hz
    TIMER against the driver tick, a bank overlapping the reverb area) (3-5 days with what asks for them); phases 2-4 13-22 days (section 19 added the helicopter section and the movies to the count, section 20 took the characters off it); section 23 took the helicopter section's 2-4 days off and added 1-2 for the camera modes left: Paris 12-19 days, phases 2-4 12-20; section 21 took the AI (3-5) and the damage (1) off and added the shooters and enemy helicopters (2-3): Paris 10-16 days, phases 2-4 10-17. Section 22 took the weapons and the effects' logic off and moved their drawing into its own 2-4 days: the same totals. Section 25 drew the effects (1-2 days left of the 2-4): Paris 8-14 days, phases 2-4 8-15. Section 24 took the bullets and the lock-on (0.5-1) and the autodrive state 2 off and found Paris has no enemy helicopters (the characters' 2-3 days become the passengers' 1.5-2.5): Paris 7-12 days, phases 2-4 7-13. Section 27 played the speech and music streams (the 1 day of section 19's line): Paris 6-11 days, phases 2-4 6-12. Section 26 took the passengers (1.5-2.5) and the trigger rays (0.5) off: Paris 5-9 days, phases 2-4 5-10. Sections 26 and 27 were done at the same time, each counting without the other: together Paris 4-8 days, phases 2-4 4-9. Section 29 drew the streaks, muzzle flashes, glares and debris and played the IOP mixer, the characters', gallery and traffic sounds; left: the grenade streak, the bullets' `ScorchWorld` marks, `TriggerFX`/dynamic lights, `RColorize`, events 36/130/173/252/253/279, `ASmackable`, `AGun`/`ATurret`/`AZoomObj`, `ACarAlarm`, `WSoundGroup`, `AHelicopter` and the snowmobiles: Paris 3-6 days, phases 2-4 3-7. Section 28 played the movies and drew the real HUD (section 19's 2-3 and 1-2 days): from the note at the end of section 29 (Paris 2-5 days, phases 2-4 12-21 before it), what is left of Paris is the helicopter section's camera 1-2, the `ActPoser` crossfade and IK 0.5-1, the HUD's leftovers 0.5 and section 29's effect and sound leftovers 0.5-1: Paris 2-4 days, phases 2-4 11-19. The physics half is done (docs/driving.md section 11, 26-39 days now); its next
    step is the real ground (CARP `CGrd`/`CDat`, `WGrid`, `WWorldPos::FindClosestFace`) and the car (`PBondCar`
    construction, `ProcessPhysics`, `AddWheelForces`), then `CollideWithObject` (`ResolveCollision` is ported).
    nightfire-cxbx (NightfireResearch, the Xbox port that runs the original x86; docs/cxbx.md, docs/driving.md section
    12; studied 2026-10-12 from a read-only clone in `out/ref/nightfire-cxbx`; credit them for anything taken): their
    names imported into `out/ghidra_driving` (`tools/cxbx_names.py`: 2,376 new function names, the game code 63% -> 84%
    named; 3,629 Xbox <-> PS2 pairs with `xbox_match.py match --cxbx`), and their C++ of the driving engine's physics,
    world, CARP resolvers, Scheduler and the render inputs above EAGL as a reading reference: driving estimate 20-32 days.
    The same study found on-foot gaps of ours with real gameplay effect, each checked on the PS2 (docs/cxbx.md section 3);
    they are ported since 2026-10-12 (see Status, "Per-level tuning and the on-foot gaps"): `ReadTuningVars`,
    `NDrone2_NavNodeCache`, `DroneFunc_HandleExplosives`, `Drone_MessageObjVicinity`, `Rand_FRand_MVar2_Vec`,
    `Occlude_Create/Update`, `View_DrawGlist`, `Input_Ready`, `Drone_FellOutMap`, the DTYPE controls (Zoe, ninja,
    astronaut) and the raw-byte AND of `Mission_MonitorObjectives`; `psiDecompressWoman` too since 2026-10-13 (see
    Status, "The animated pause background").
    The driving missions' PC controls (section 33) still lack a key screen (only the ini), the mouse in the HUD pause
    menu, tables for the other seven POV configs, a hands-on check of the default aim sensitivity and the scope wheel in a
    window, and moving `platform/drive_controls` into `nightfire.exe` when the driving missions join the game.
    The scene objects' own model (section 34) left: the smackables' damage stimuli and `TriggerFX` (the
    `RAnimEngine::Handle::ProcessStimuliZones` 0x001a2b50: the pieces a hit lamp post drops; 0.5 day now that every scene
    object has its Handle), the other gProcAnimFuncs (0xed-0xfd but 0xef/0xf2) for the other tracks, `EnableTarget`.
    Their dev update of 2026-10-15 (docs/cxbx.md section 8): the whole driving game tier in C++ (HUD and galleries,
    every event, every AI kind, weapons, effects, game sound, scores), a quirks catalogue checked against our port (one
    divergence of ours: `RWorldCamera::GetAnchorLinearVelocity` 0x1d5d50 ignored the player car's rail velocity; fixed in section 30), and
    an inventory showing the other four missions are ~500 functions, not "1-3 days": counted before section 29, with
    the reference Paris 3-6 days, phases 2-4 13-22 (17-29 without); with section 29 done, Paris 2-5, phases 2-4 12-21.
    Section 32 (the instances' effects, the muzzle flashes, `ScorchWorld`, the events 36/39/130/173/252/253/279; Paris has no pedestrians) found what no count had: Paris uses tyre tracks (`PBondCar::InitTyreTracks` gives the Vanquish two; `ControlTyreTracks`, `RTyreTrack`, `DrawTyreTracks` through the same `UVolatileMaterial`: 0.5-1 day), the cars' particles (`RVehicleParticle`: dust, damage smoke, sparks; 0.5-1.5), the Q-Pulse drawing (`REmp`, 13 KB: 1-1.5) and the AI and traffic cars' `RAnimEngine::Handle` (their articles' effects: 0.5); over section 28's count (Paris 2-4, phases 2-4 11-19): Paris 2-3.5 days to play end to end as now, 4.5-8 with everything the PS2 draws; phases 2-4 13-23 (sections 30 and 31 come off these). Section 30 did the helicopter section's camera work (1-2 days in sections 28 and 32): left to play Paris end to end as now are the `ActPoser` crossfade and IK 0.5-1, the HUD's leftovers 0.5 and section 29's sound 0.25-0.5: Paris 1.25-2 days as now, 3.75-6.5 with section 32's tyre tracks, car particles, Q-Pulse drawing and AI cars' `Handle` (2.5-4.5); phases 2-4 12-21. Section 31 did the HUD's leftovers (the pause, the HUDQ queue, `ATargeting`, the car weapons' sounds) and section 29's sound: left to play Paris end to end as now is the `ActPoser` crossfade and IK: Paris 0.5-1 day as now, 3-5.5 with section 32's drawing; phases 2-4 11-20 (also left from section 31: the end-mission menu's restart, `ERestart`, only counted by `nf_driving`).
