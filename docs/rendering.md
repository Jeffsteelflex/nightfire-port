# Rendering conventions

Visibility, first-person view model, sky, tick interpolation, GS state, lighting, fog, particles, fades/blur/load screen, weather, skinned meshes, HD textures, RTX Remix path.

_Moved verbatim out of `AGENTS.md` so that file stays short. English on purpose (the in-repo exception to the
Portuguese docs rule, as for AGENTS.md itself). Section names below are cited from code comments and other docs;
`docs/README.md` maps every name to its file._

- Visibility (`engine/view.cpp`): from the camera's room, `Vision_Recurse` clips each front-facing,
  open portal against the current frustum (planes of depth d at `PortalPlanes[d * 10]`, contiguous
  like the original) and recurses with the planes through the clipped polygon; `View_AddCels` puts
  the visible rooms, their child cels and objects in the three lists (0 opaque, 1 alpha, 2 overlay).
- First-person view model and the depth clear (docs/port.md "A arma em primeira pessoa e a limpeza do Z"): list 2 is
  the gun in hand, the arms and the muzzle flash (obj flag 0x2000; the gun has 0x1a0a0). On the PS2, `Game_Draw` (with
  `Tots[2] != 0`) puts camera 5 in use and calls `psiClearZ` before cameras 0-3's list 2: the `ZClearPacket`
  (`CreateZClearSprite`) writes Z = 1 (farthest for the GS GEQUAL test) over the whole screen without touching colour,
  so the view model never clips into the world and only depth-tests against itself; cameras 4-9 draw their list 2
  without a clear. `WipeZBuffer` starts at 1 and nothing in the ELF writes it. The port records where each clear falls
  (`PsiFrame::clear_z_at`, before `draws[i]`; the `psiPreDraw` one at 0 becomes no item), `collect_frame` inserts a
  `DrawItem::clear_depth` there (`render/frame_markers.h`, which also places the fog item: same index, fog first, as it
  reads Z; provisional objects go before the clear) and both renderers clear the scene depth at that point (D3D11 also
  with MSAA/render scale; D3D9 `Clear(D3DCLEAR_ZBUFFER)`). The tick interpolation inserts kept list-0/1 items before
  it. In the free camera (F2, `--cam`) `main.cpp` drops the clear items: the gun sits at the player's head
  (`Player_PositionGun`), not in front of that camera. Before this fix the port only counted the call and the gun was cut
  by nearby walls and props.
  A camera outside every room ends up in `glb_world->first` and sees almost nothing, like the game.
  `switch_ForceDrawAll` (key P, `--drawall`) is the game's debug switch and stops at the 64 entries
  of `VisCelList`, so it is **not** a "draw everything" reference.
- The sky (`GfxList.sky`, `SKYOBJ_tag`) is drawn by `View_DrawSky` only when a visible room lets the
  sky through (`cel_tag::type` bit 28 clear); models with flag 2 follow the camera. Entries can have a
  lightning model (`glist_flash`) swapped in at random intervals. `ResetMap_Load` clears the
  provisional list, the sky slots and `g_player_init_call` before `Mem_Init` (port-only: the original clears the sky
  in `Env_Reset`, from `ResetMap_GameInit`, which load step 0 of a front-end load does not reach). Clouds
  (`Cloud_Create`) are sky slots carrying their object. `Game_Draw` keeps per-frame state (lightning and thunder counters, the
  rotating sky of `0700001b`, `GameState` +0x30 `draws`, `GlobalBlur`, `Rand` draws for flag-4 jitter); it runs once
  per tick, so that state advances at the PS2 rate at any refresh rate (with `--no-interp` it runs every video frame
  again, the old behaviour: 2.4x too fast at 144 Hz, and captures whose outcome depends on `Rand` vary with the
  machine's speed).
- Tick interpolation (`render/frame_interp.h`, header comment; docs/port.md "Interpolação entre ticks"; port-only):
  after each tick that asked to draw, `main` runs `Game_Draw` once, keeps `RuntimeGfx::collect_frame`'s output plus
  the camera in use (camera 0, or 4 in a scripted scene; matrix and fov) as a `TickRecord`, and `FrameInterpolator`
  keeps the last two. Every video frame `build(alpha)` gives the items and camera at `alpha` = the fraction of the
  current tick elapsed (`psi_clock_vblanks()` - the tick's VBlank, over the VBlanks between records; the image is one
  tick behind): camera position lerp, rotation slerp, fov lerp; face morph weights (`DrawItem::morph`) lerped weight by
  weight (`interp_weights`, a missing side counts as zeros); rigid matrices and every skinning-palette bone
  decomposed (translation, rotation quaternion, per-row scale), interpolated and recomposed (exact at the endpoints).
  Matching: `DrawItem::interp` (id from the draw's owner, which `psi_draw_set_owner` records: `View_DrawObjList` per
  room/cel/object with the list 0/1/2, `View_DrawSky` per sky slot, `draw_attachments` per mark; plus the glist,
  `obj_tag::created`, the call order within the owner, skinned or not). Unmatched, duplicated ids, another mesh or
  bone count: the current tick's item. Items jumping > 2 m or > 45 degrees per tick snap (teleports, the muzzle flash's
  random roll). Cuts (no interpolation at all): the first record after `reset()` (every level load, restarts
  included), camera 4 switching on/off, the camera moving > 1.5 m or turning > 45 degrees per tick, fov changing > 25%.
  Particles (the snow too), shards, 2D, fog, lights, tweak and env-map rows are always the current tick's (2D never
  interpolates; the Modern menus draw per video frame as before). Screen fades (`DrawItem::fade`) lerp their alpha
  between the two ticks when both have a fade at the same position of the list (`FadeSlot`), else the current one. Visibility stays per tick; previous-tick items with no match that
  are still valid (cels always, objects alive and drawable in that camera with the same `created`; only owners the
  current tick no longer draws at all, so a model swap never shows both) are kept in the frame (list 0 at its end,
  list 1 at its start), so the interpolated camera does not lose what the previous tick
  saw. With one video frame per tick or less (EMA of frames per tick, hysteresis 1.08/1.15) and in captures without
  `--fixed-video-hz`, `alpha` = 1 (no added latency). Instant mouse look (`[video] instant_mouse_look`, default on):
  render-only, the camera also turns by (1 - alpha) of the mouse turn the current tick applied
  (`g_player_mouse_look`, recorded in `Player_Update`) plus the mouse motion since the tick (`psiInput_PeekMouseLook`),
  yaw about world y, pitch in the camera's forward-up plane clamped to +-90 degrees like `Player_ViewClamping`; list-2
  draws (first-person gun, muzzle flash) rotate with it about the eye (`rotate_overlay`). Only in first person under
  mouse control (`Player_PortMouseLookGate`), no scripted camera, no menu, not in the free camera. Known limit: the
  culling is the tick's, so at the leading screen edge of a fast turn something can appear one tick late. The free
  camera is drawn live (not interpolated); objects still interpolate. `--no-interp` / `[video] interpolation = off`
  restores the old loop. Frame cap: `[video] fps_cap` (off, 30...240, `--fps-cap`), `next_frame_deadline` + a
  high-resolution waitable timer after `present`; at 30 the logic runs in the PS2's 30 fps mode (skip 2). Captures:
  `--fixed-video-hz <n>` (simulated n Hz display: `psi_set_clock_vblanks`, 60/n VBlanks per video frame),
  `--frames-dump <dir> --frames <k>` (k PNGs + `frames.tsv` from the capture frame; `--frames-no-png`),
  `--interp-alpha`, `--only-2d`, `mlook=dx,dy` in `--input`; the report line `ritmo ...` (alpha, cut, items, pairs,
  moving, snapped, kept, bones, CPU cost per frame and per tick, frames per tick, the drawn camera, `Game_Draw` count,
  sky spin, lightning). Audio is unaffected: `VBlankCount` comes from the clock and `SFXUpdate` runs per tick. Tests:
  `tests/test_frame_interp.cpp`, `view_draw_owner_identity`.
- GS state: every 0x2d chain writes its own `ALPHA_1`/`TEST_1`/`ZBUF_1` with A+D pairs (REF texture,
  FLUSHE, DIRECT) and every vertex batch on the disc has all three; `decode_gfx` stores the state in
  force at each batch's MSCNT (plus the GIF tag's PRIM.ABE) in `SubMesh::gs`, with sub-meshes in chain
  order (consecutive batches with the same texture and state merge). The renderer resolves per
  sub-mesh: the mesh's own registers, then the draw's (`DrawItem::gs`: `psiSetUpColourBlend` 0..3 =
  ALPHA 0x48/0x44/0x2a/0x42, `psiSwitchZBufferRead/Write`), then the old rule (opaque: alpha test 50%
  and Z write; blended: no Z write). `gs_blend_equation` maps (A - B) * C + D to blend factors (FIX
  in the blend factor, Ad = render-target alpha; every draw writes As to the target alpha, like the
  GS); the alpha test (ATST/AREF, GS scale 0x80 = 1.0) runs in the pixel shader; pixel alpha =
  texture alpha x vertex alpha x tweak alpha (TFX MODULATE, TCC 1). Provisional objects are inserted
  before the first blended item. `nf_loader_check` prints the state table (`estado do GS`).
- Tweak (`psiSetTweakARGB`, 0..255 = 0..1): `DrawItem::tint` is `TAmbient`; 0xff everywhere is a
  no-op.
- Lighting = the VU1 microprogram (`docs/formats.md`, "Microprograma da VU1"; read the code with
  `tools/vudis.py`). The batch GIF tag w (8 common, 0x10 env map) + the routine index from
  `FillMatrixChainRot/Skin` (+4 lights, +2 tweak) pick 0x25e/0x2a3/0x340/0x2e0. Per vertex: colour x
  `TAmbient`; with lights `min(255, TAmbient*c + TColor1*s1 + TColor0*s0)`,
  `s = max(0, max(0, 1/d² - 1/r²) * (n . (L - p)))`, n = normal / 128, lights in object space via
  `(L - t) * R^T` (world for skinned); env map: no lights, `ST = 0.5 + (n_int . camera row 0/1) / 256`;
  FTOI0 truncates. `decode_gfx` keeps vertex colours raw (GS scale, 0x80 = 1.0, rgb up to 0xff), rigid
  normals as int / 128 (not normalized), skinned normals as disc / 64, and `SubMesh::env`; the vertex
  shader runs the routine (`src/platform/vu1.cpp` is the CPU reference used by tests), the pixel
  shader does GS MODULATE (`Ct*Cv/128`, `At*Av/128`). Skinned normals for lighting rotate by the
  first bone only (the VU0 `SkinIt`). Key V / `--debug-shading` swaps in the old fixed directional
  light; `--no-lights` drops the VU1 lights. The env-map routine 0x2e0 is the vertex shader's `vu1_env_st` for every
  part with `SubMesh::env` (chrome, glass, water: 4 parts in 07000001's start view, 27 in 07000004's; report line
  `mapa_ambiente partes N ligado 1`); `--no-env-map` (debug) draws those parts with the mesh UVs, as a comparison.
- Fog (levels with `FogOn` from `psiPreGameRun`) is not per vertex: `psiPostSolid` -> `psiDrawFogPass`
  copies Z bits 8-15 into frame alpha and blends the fog colour where Z < 0x7fff:
  `keep = (Z >> 8) / 128`, GS `Z = A / z + B` from `Ps2Far1` (`vu1::gs_z`), cleared Z = 1. The port
  records `PsiFrame::fog_at`; `collect_frame` inserts a `fog_pass` item and the renderer does a
  full-screen pass reading the depth buffer (R32_TYPELESS, distance from `FrameParams::z_near/z_far`).
  `Ps2Far1` only scales the GS Z (the PS2 far clip is `Ps2Far2` = 2^24 m). In the alpha list with fog,
  `psiDrawObjectMatrix` fades the tweak alpha by the distance of box 0's centre (`vu1::alpha_fog`,
  `psiSetTweakA`, which also lowers `olda` for later draws, as on the PS2). `--no-fog` skips the pass.
- Particles: `psiDrawParticleList` records positions, GS-scale colours, `count & ~3`, the `Tex` slot
  and a world half-size (`psi_particle_half_size`, ~0.432 * size: the PS2 sprite size at 60 degrees);
  `collect_frame` builds camera-facing quads (texture rotated 180 degrees, centre culled outside 2x the
  screen or nearer than 0.1 m) and the shader modulates like the GS (alpha up to 2.0, additive
  premultiplied). Emitter objects are type 0x32 (mode 0x104); `Emitter_Draw` is called from
  `View_DrawObjList` (mode 0x100).
- Screen fades, screen blur and the load screen (`platform/psi_draw.h`, `platform/psi_loading.h`, `engine/resetmap.h`,
  header comments; docs/engine.md "Esmaecimentos, rastro e tela de carga", docs/port.md "Esmaecimentos, rastro e tela de
  carga"). Fades: `Camera_SetFade(index, ticks, 0xRRGGBBAA, lock)` animates `viewer_tag::fade` and `Game_Draw` calls
  `psiFadeView` for each camera with a fade in progress, after that camera's sprites: on the PS2 a full-screen untextured
  sprite (ALPHA_1 0x44, alpha in GS scale so 0x80 is opaque, no Z test). The PC records a `PsiDrawCall` with `fade = 1`
  in draw order; `RuntimeGfx::add_fade` makes it a full-window quad (`DrawItem::fade` = the camera, texture
  `kQuadNoTexture`: a 0x80808080 texel so MODULATE gives the vertex colour), never hidden by `hidden_2d`. Users: camera 0
  fades in at every level start (`Player_Init`, 45 ticks) and after a scene (22 ticks), camera 4 fades out at a scene's
  end and when it is skipped, camera 6 is GameFlow's (deaths, restarts, the mission end, level changes, 20 ticks of black
  before a loadable NIS: state 0xd), and `Player_SetFlashBang` (flash grenade, the quake `Apocalypse_*`) drives camera
  0 white with `BLData::blur`. Order matters: camera 0's fade lies under camera 5's HUD, camera 6's covers everything.
  Screen blur: `Game_Draw` calls `psiSetScreenBlur(GlobalBlur)` (`ScreenBlur = 0x80 - blur / 4`, then `GlobalBlur`
  drops 16), and the next `psiPreDraw`'s `CreateSqueezeFrame` copies the new frame over the displayed one with ALPHA FIX
  = ScreenBlur: a trail. `PsiFrame::screen_blur` carries it; `main` calls `Renderer::screen_blur(keep)` after `render`,
  keep = (1 - ScreenBlur / 128) raised to the frame's VBlanks (the same trail per second at any refresh rate; a copy
  of the target is kept only while keep > 0; Modern menus reset it). Users: the flash (`BLData::blur`), zoom changes
  (0x7f) and the underwater camera (`Camera_Shear`, 0x91). Not reproduced: `SqueezeColourIn` 0x91, the colour of that
  copy (it would brighten every frame by 13% against all earlier captures; to confirm on PCSX2 or hardware). Load screen: `ResetMap_Load` calls
  `ResetMap_GenLoadScreen` on every load but the front end (unless `--no-load-screen`): list-99 sprites (the level's
  picture from `ResetMap_LevelCode2Img`, label 0x3c1, the mission name and a random tip: per-level tip tables and 43
  generic ones from the ELF, `Rand_Random`), drawn on camera 10; `psiStartLoadingScreen` + `psiAllocateLoadingBlobs` (7
  DMA chains of six 16x16 cells of texture 0x3000175, lit 0x8029a0ee / dim 0x800c315c, x = 55 + 16 i, y 309-325) and the
  `VBlankInt` steps the lit blob every 11 VBlanks, ping-pong 0..6, until `psiEndLoadingScreen`. No minimum hold: it
  stays as long as the load (seconds of DVD on the PS2, ~0.2-0.7 s here). The PC: `g_psi_loading_hook` (Wipe, Screen,
  Blob, End) lets `main` (`LoadingPresenter`) present the black of `PS2WipeVram`, then the screen (kept in a snapshot,
  since the next `Mem_Init` frees its textures) and its blobs, driven by `psi_loading_pump` from the loader loop with
  the wall clock; in captures and `--offscreen` nothing is presented (`--load-screen <png>` writes the first one,
  `--load-screen-blob <n>` with chain n lit). Report lines `esmaecimento N | camera c cor rgb alfa a estado s tempo t
  passo p`, `clarao borrao B resta R total T rastro S | tremores ...`, `tela_carga telas limpezas bolinhas passos bombas
  ms textura imagem apresentadas`. `nf_loader_check` runs `GenLoadScreen` on every load (its `Rand` draws are part of
  the run).
- Weather and scenery (`engine/weather.h`, `engine/scenery.h`, header comments; docs/engine.md "Chuva, neve, raios e
  nuvens" and "Enfeites"): all with the game's code. Drops (`DropVector/DropState[4096]`): the room environment's kind
  (`Env_Create` parameter 0; `Env_Reset` sets 0xff none) picks 0 particle snow (4096, texture 0x3000045), 1 mesh rain
  (0x2000290, 128 in 07000009-0b else 64; Paris adds 0x2000039 billboards with tweak 0x24), 2 rising bubbles (2048,
  0x3000087). `Env_Update` (every tick: `DrawSnow` is 1 in the ELF) runs `UpdateDrops` only when the camera in use sees
  the sky: a 30 m cube around it is clipped by the rain boxes (placement 0x32, `RainBox_Create`: type-1 objects outside
  rooms chained by `obj_tag::owner` from `RainBoxRoot`), up to 21 new drops per tick, wind + one of 32 `RandTable2`
  speeds; `DrawDrops` (in `Game_Draw` after the shards, cameras 0-3 and 4) draws kinds 0/2 as one `psiDrawParticleList`
  and kind 1 as one model per live drop (none with camera 0 under the room's water). Lightning beams (placement 0x2c):
  two with the same parameter 1 pair into 8 segments (model 0x200032c, `PositionBeam`, re-zigzagged by `FractalThing` on
  each `Reflicker`) shown only while the sky shows a reflickering lightning (`SuperHappyLightningFlag`): never in
  07000001's normal play; `--force-lightning` (debug) forces it. Clouds (0xd4): sky slots that slide with the player.
  Scenery: ripples (0x21, rings of model 0x2000129 through `Gas_Init`), leaf generators (0x2b) and leaves (type 0x2e,
  256 ticks), trees (0xf3, animated skin with a random start frame), rotors (0x71, spin while their channel is off),
  one-sided walls (0xd5, hidden when the camera is behind), `Env_Breath` (white breath in kind-0 snow outside covered
  rooms, else only in vision mode 2), `Particles_*` (empty on the PS2: `psiCreateParticles` returns its v0, 0 here).
  Divergences are in the file headers (drops updated in place instead of through the scratchpad, guarded null reads
  counted in `g_weather_guards`). The faithful `Rand` draws (96 per load in `InitDrops`, `Rand_Rand(20000)` per tick in
  `Env_Update`, ripples, leaves, trees, the load screen's tip) change every `Rand`-dependent capture and probe against
  older builds; `--no-env` (nightfire.exe and `nf_loader_check`, debug) leaves weather and scenery off and provisional
  and skips the load screen, giving the old images and probe results (07000012 at 8 s: 0 pixels; 07000003 and
  0700000a probes identical to main). Report lines `tempo tipo max vivas novas criadas fora caixas ativas vento raios
  pares desenhados nuvens guardas` and `enfeites ondulacoes aneis geradores folhas vivas arvores helices lados
  particulas bafos`; `nf_loader_check` adds `tempo= caixas= raios= nuvens= enfeites=` per level. Cost on the Radeon iGPU
  at 1080p (`--bench`, turning): 0700000b's rain 353 -> 204 fps (the drop models and ~150 ripple rings, +2 ms of GPU),
  07000005's snow 288 -> 252 fps, 0700000c and 07000001 within noise. Tests: `tests/test_presentation.cpp`.
- Skinned meshes (0x2d blocks with the SkinInfo struct) decode in bind pose into `SkinnedVertex`
  (two skeleton bone indices, already mapped through the mesh's bone list, and the first bone's
  weight) and are skinned on the GPU. The engine draws them with
  `psiDrawSkinObjectMatrix(glist, matrix, obj, palette)` (`platform/psi_draw.h`): `palette` is one
  world-space MATRIX per skeleton bone with the inverse bind pose baked in (`p * palette[bone]`),
  `matrix` is ignored; the call copies `palette[0 .. max bone in the list]` into
  `g_psi_frame.palettes` and `collect_frame` puts it in `DrawItem::palette` (128 bones max,
  `kMaxSkinBones`). A skinned mesh drawn rigidly (or the reverse) is skipped. Faces (morphs): `SkinnedVertex::morph`
  is the SkinIt input's morph index (high 16 bits of w: the 0x2B block element where the vertex's deltas start, -1
  none); `RuntimeGfx::on_entity` decodes the entity's block 0x2B (`entgfx_tag::morph`, `nf::decode_morph`, header
  elements zeroed: the VU0 has no denormals) into `EntityMesh::morph`, and the `Renderer` keeps the deltas in a
  `StructuredBuffer<float3>` per mesh. `psiDrawSkinObjectMatrix` records the weights in force (`Morph_Weight[k]` at
  target `Morph_Index[k]`, 22 floats in `g_psi_frame.morphs`, `PsiDrawCall::morph`) under the PS2's conditions (the
  mesh has the block, `Morph_Count != 0`, and outside a scene the smallest `closeness` byte is <= 2); `collect_frame`
  puts them in `DrawItem::morph`; a draw with any non-zero weight uses `vs_skin_morph` (`pos += w[k] * delta[m + k]`
  before skinning, = `nf::morph_vertex`; normals unchanged, like the SkinIt), all other skinned draws keep `vs_skin`
  (identical images). `--no-morphs` draws the rest pose. The D3D9 Remix path does not apply morphs. See "Faces".
- HD textures (`data/texture_pack.h`): the user's PCSX2 replacement pack lives in `textures/`
  (ignored by git). PCSX2 names files `<tex hash>-<clut hash>[-r<region>]-<bits>.dds` with XXH3-64 of
  GS memory: region textures (the game packs textures into VRAM "spaces" and uses CLAMP
  REGION_REPEAT) and sub-block textures hash the linear indices, 1 byte per texel; others hash the raw
  256-byte GS blocks (PSMT8 16x16, PSMT4 32x16, column-swizzled; `gs_block_offset8/4` reproduce the
  GS tables). We try both hashes. CLUT hash = XXH3 of the 32-bit palette in logical order (CSM1
  unswizzled). Exact (texture, CLUT) pairs only; 89% of level textures match. `RuntimeGfx::on_texture`
  loads the DDS (`Renderer::set_texture_dds`; no-mip files are blitted to RGBA8 and get GPU mips);
  T toggles HD. Texture alpha everywhere is GS-range (0x80 = opaque) and the shader scales it by
  255/128.
- RTX Remix path (`render/remix_d3d9.h`, header comment; **docs/remix.md** is the study with dated sources; docs/port.md
  "Caminho Direct3D 9 para o RTX Remix"; port-only, a prototype; the user's first try did not show Remix and RTX is
  parked, see Known gaps 8b): Remix only hooks Direct3D 9
  fixed function (D3D11 is invisible to it), so `--renderer d3d9ff` draws the same `DrawItem` list (the
  `collect_frame` output or the interpolated frame) through `RemixD3D9Renderer`. `RuntimeGfx::set_mirror(GfxMirror*)`
  hands it every texture and mesh created at load (same `Tex` slot, same mesh id as the `Renderer`): `D3DPOOL_MANAGED`
  VB/IB per mesh (FVF, 16-bit indices when they fit), one `DrawIndexedPrimitive` per part with the exact vertex range
  (stable Remix geometry hashes), A8R8G8B8 textures with CPU mips and the GS alpha doubled (0x80 -> 0xff; the Remix
  texture hash is the XXH3-64 of that level 0, so never change the upload format once mods exist); `SetTransform`
  world/view/projection (normal depth, not reversed); skinning by indexed vertex blending (`D3DFVF_XYZB2 |
  D3DFVF_LASTBETA_UBYTE4`, `D3DVBF_1WEIGHTS`, `D3DTS_WORLDMATRIX(n)` = the palette; more than 9 matrices go through
  software vertex processing on the mixed device: dxvk-remix reports `MaxVertexBlendMatrixIndex` 8); colour = texture x
  vertex colour x 2 (`D3DTOP_MODULATE2X`) x tweak (`D3DTA_TFACTOR` in stage 1); GS blend/alpha test/Z through D3D9
  states (a copy of `resolve_state` with normal depth); the 2D after all 3D with an orthographic projection and no Z
  write (Remix's UI rule). Approximations: no VU1 lights in the raster (they go to Remix as `D3DLIGHT9` point lights with
  `D3DRS_LIGHTING` off), env-map parts keep their mesh UVs (fixed-function `TCI_CAMERASPACENORMAL` texgen broke every
  later draw of the frame on native D3D9), the GS fog becomes linear vertex fog through the curve's start and 50% point,
  alpha above 1.0 saturates. The mode forces the Original menu style and the HD 2D layer off (both are Direct2D on
  D3D11); D3D11 still exists on a hidden window (the 2D layers use its device) and never presents; `d3d9.dll` is loaded
  with `LoadLibrary` only in this mode (Remix's bridge `d3d9.dll` next to the exe; its Detours never enter the D3D11
  mode); the device uses `D3DCREATE_FPU_PRESERVE`; the back buffer does not follow window resizes. Options:
  `--d3d9-no-lights`, `--d3d9-viewmodel <z>` (list 2 in a 0..z viewport depth range for Remix's view model),
  `--d3d9-remix-conf <file>` (a suggested `rtx.conf`: scale 0.01, axes, `orthographicIsUI`, and the texture hashes seen
  in the 2D, sky, decals and particles; game-derived, keep it in `out/` or next to the exe, never in git),
  `NF_D3D9_DUMP=<dir>` (both paths' textures per slot). Compare captures with `--fixed-video-hz 60` on both sides: the
  windowed D3D9 `Present` holds the loop near 60 fps and real-clock captures then take two-tick 30 Hz steps and diverge.
  The report gets a `d3d9ff ...` line. Results (07000012 2.9 mean error, 07000001 intro 4.4, 0700000c with fog 5.8) and
  the steps for the user to try Remix are in docs/remix.md.
