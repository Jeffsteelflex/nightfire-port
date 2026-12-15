# Status: DRIVING.ELF port

What is done for the driving missions (Paris), by phase, plus the Xbox/cxbx reference studies.

_Moved verbatim out of `AGENTS.md` so that file stays short. English on purpose (the in-repo exception to the
Portuguese docs rule, as for AGENTS.md itself). Section names below are cited from code comments and other docs;
`docs/README.md` maps every name to its file._

- `DRIVING.ELF` study (docs/driving.md; tools only, no game code ported): `DRIVING.SYM` decoded and matched to the disc's
  ELF (`tools/driving_sym.py match --evaluate`: 3,455 anchors, 97-100% of the size-equal matches right in hold-out tests),
  names applied in a separate Ghidra project (`tools/ghidra_driving.sh`), the `BASE.ELF` loader and the UberBond hand-off
  block read on both sides, the `DRIVING/` archives listed and decompressed (`tools/driving_data.py`: BIGF, RefPack,
  EAGL ELF objects, CARP, SHPS, EA-XA streams, BNKl, galleries, MPC movies).
- Driving physics prototype (docs/driving.md section 11; `src/driving/physics`, `src/platform/vu_interp.h`,
  `ps2_float.h`, `vu0_macro.h`): DRIVING.ELF's rigid body ported with PS2 layouts (`RigidBody` 0x80, `RigidBodyInfo`
  0x500): constructor, levers, ground contact (`CollideWithGround`, `TempGetHeightInformation` over a `WorldCollision`
  interface; `FlatGround` for tests), sleep, damping, the frame forces, `GenerateImpulse`, `ResolveCollision` (the
  body-body response, with `ModifyLevers`/`ScaleObjObjForces`; its caller `CollideWithObject` is not ported),
  `SimulateGame`; the
  VU0_physics microprogram (quaternion to matrix, `MultiplyMatrix`, `ResolveLeverForces`,
  `UpdatePositionAndOrientation`) hand-ported to C++; a generic VU0/VU1 interpreter (all instructions of the three VU0
  programs and the 115 EAGL render methods decode); the MIPS interpreter runs COP2/MMI. `nf_driving_check`: 32,000
  microcode cases (original in the interpreter vs hand port) and 600 frames of the whole step both ways, all bit for
  bit; the original EE functions in the MIPS interpreter (with the VU0) vs the C++ port, including 600 frames of
  `SimulateGame` with 6 bodies (the whole EE check runs 35 million original MIPS instructions and 10,690 microprograms): 0 differences. Boxes dropped on a
  flat ground settle within 2 cm of their half-height and sleep. `tools/pcsx2_pine.py` records the bodies from PCSX2
  (PINE) for later ground truth. Not done: the Vanquish drop (its dimensions and collision points come from the model;
  `PBondCar`), `CollideWithObject`, the world collision.
- Driving render prototype (docs/driving.md section 10; `src/driving`, `src/driving_app`): `nf_driving` draws an EAGL car
  the game's way: BIGF/RefPack and SHPS readers (port-only), the CARP as EA's UGroup tree, `EAGL::DynamicLoader`
  (typed symbols, relocations, the split `ELFd`/`ELFr` object), `EAGL::Model`/`GeoPrim::Draw` (the command lists become
  DMA chains), `GeoPrimState`/`RStateManager`/`TAR`, a DMA + VIF1 simulation, and the car parts placed by the CARP's
  `in#0000` instances with the `vd#0001` outside-view draw list (`RSceneObj::GetViewDrawList`). One render-method family
  read from the VU1 microprogram and redone as a D3D11 shader + CPU reference: `MatCarTexturePacked` = `MatCarChrome`
  (same code), `MatCarTextureDullPacked`, `MatCarDash` (3 passes: base, specular sphere map, reflection; damage zones, 3
  directional + 4 point lights, fog) and `MatCarGlassPacked` (the glass, section 14: the damage zone's raw w as alpha,
  four passes, the per-vertex backface ADC through the ModelView) and `MatCarTextureSwitchPacked` (the lights: the
  colour pulled toward the `SwitchData` by its w); `MatCarGouraudDullPacked` and `BondCarShadow` too since section 16;
  `--verify` also reruns glass and lights with damaged zones and a lit switch (`variantes`). The
  Vanquish renders whole (plate "KE02 EWW" readable, wheels in place), 1.76 ms/frame at 1080p MSAA 4x on the Radeon iGPU.
  All 63 car `.crp` of the 9 archives load (0 loader/VIF errors except `MISC.VIV`'s `bus_tokyo`, which lacks a mission's
  shared data); the family covers 90.1% of their 7,872 batches and, run against the original microprogram in
  `ps2::VuMachine` (`--verify`), 494,099 vertices match (colours off by 1 in 80 components, XY within 1/16 px, fog equal;
  the PS2's clip-cull ADC is the documented divergence). Census: 115 methods, 97 distinct microprograms, 13 families.
  Not done: the per-frame `RReflection`/`RLightManager` inputs (SpecularMat, reflection texture, lights; the `RVehicle`
  ones are done, section 16), the track world (done since: section 13).
- Driving phases 0 and 1, first half (docs/driving.md section 13; 2026-10-13): Paris drawn and the Vanquish drivable,
  every step checked against the original code. The CARP resolved like `RCARPFile::Resolve` (namespaces, symbolic
  references, the 20 tag resolvers); the track read like `WRender` (2,552 instances, 1,358 articles, the five passes, the
  sky without Z writes, LOD multiplier 0) and the world's MatBond family (7,367 of Paris's 7,541 batches; 598,518 vertices
  equal to the original VU1 microprogram); the ground (`WCollisionMgr`/`WGrid`/`WWorldPos` over `CDat`: nf_driving_check
  part 5, the original code on the 8 tracks' collision, 0 differences); the car (`PBondCar` with the PS2 layout, 0x460:
  `ProcessPhysics`, `AddWheelForces`, `ImproveLanding`, `TwoWheelStunt`, `CalculateRPM`, `GetControllerInput`, the
  physics part of the constructor and of `Simulate`; the car's scratch area is the PS2 scratchpad with a DMA'd copy of
  `CarPhysics`; part 6: 1,000 random states of the Vanquish on Paris's ground, 0 differences); `CarPhysics` (0x100) replaces
  `PhysicsAttributes`; the `.atr` attribute collections. `nf_driving --drive` drives it with the keyboard (the drivecfg.def
  actions), physics at 60 steps per second and a provisional chase camera: 4.65 ms per whole frame at 1080p on the Radeon
  iGPU (215 fps). Not done then: `CollideWithWorld`/`CollideWithObject` (now done, next item), `RPlayerCamera`, the
  game's input and loop (`InputConfigManager`, `Scheduler`; both done since), the scene tree and visibility curtains, the
  other world and car render methods, the wheels' animation (done since: section 16), the mission's start position.
- Driving phase 1, second half (docs/driving.md section 14; 2026-10-13): the collisions. `RigidBody::CollideWithWorld`
  (the `WCollider` region cache in the owner, the barriers of the collision instances (tilted ones in their own frame),
  the cylinder objects, the box objects through `OBB` and `ResolveWorldOBBCollision`, `GenerateImpulse`,
  `CalculateAndApplyWorldDamage`, the stimuli of the hit instance's animation, the mission event of face type 0x0e) and
  `CollideWithObject` (the two boxes, `ResolveCollision`, `SetInShock` and the damage on both owners), called by
  `SimulateGame` as on the PS2; `PBondCar::SetInShock`, `AddDamageByPlayer` and the small virtuals. nf_driving_check part
  7: the original code on 4 tracks (Paris's 25,015 barriers, snow1a's 600 cylinders, junglea's and snow2a's boxes),
  2,000+ cases per track with the colliders kept between cases, 0 differences; part 4's `SimulateGame` now runs the
  original `CollideWithObject` too (147 collisions between bodies, equal). The Vanquish stops at Paris's walls
  (`--car-pos -327.7,20,-17.7,0.3155 --drive-input "W:5"`). `PBondCar::ApplyDamage` (the damage zones, tyres, hit
  points) is counted, not ported.
  Then the player camera (same section): EA's INI reader (`DAFI_*`, `IniFiles`) and `RCameraIniLoader::LoadFile`
  (the mode tables and each type's table from `data/render/camera.ini`, PS2 layouts; 22 modes, 9 Heli for the
  Vanquish), `RPlayerCamera` (constructor, both `RestartCamera`, the director queue and `DirectorChangeCameraMode`,
  `UpdateCamera`, `UpdateMomentumHeliCam` with fallback, vertigo, noise, rigid arm and transitions, the zoom,
  `SetViewingTransform`), its collision (`ResolveAllCollisions` through a `WCollider` with the instances mask: the
  ground faces along a segment were ported for it, `GetInstanceStripList`, `FindClosestFace`/`FindFaceInCInst`/
  `FindFaceInTriStrip` along a segment, `MakeSegSpaceMatrix`, `IntersectSegPlane`; the anti-vertigo; the ellipse
  around other cars), the shake and Perlin noise. nf_driving_check part 8 (`--so camera`): the original LoadFile
  (with the original IniFiles/DAFI), Noise::Init, the constructor and UpdateCamera frame by frame with the anchor
  moving through Paris near walls and ground (pauses, look-back, mode requests, restarts, jumps) for the Vanquish and
  the sub's modes: 0 differences. `nf_driving --drive` uses the game's camera (2 x fov across the 4:3 screen, Hor+).
  Pending (counted in `camera_pending()`): the other camera modes, the tumble camera (`GetResetAvailable` is 0), the
  weapons manager, explosions, simple bodies.
  Then the game's loop (same section): the `Scheduler` (`Profile.obj`: four schedules, eight priorities, the buckets, the
  tasks' delay and count, `Run` with the 12-tick discard and the `timeScale` fraction lost, the cinematic mode) and the
  tasks `RunTheGame` adds; `nf_driving --drive` runs through it (input before `Run`, events in order, drawing only when
  `ERenderFrame` asks; captures byte-identical to before on the iGPU). nf_driving_check part 9 (`--so agenda`): the
  original in the interpreter against the port with random tasks and `Run`s: 0 differences. Then the game's input: the
  `PS2PadDevice` (32 scalars), `InputToAction::LoadParseDefFile` (the `.def` lines, 117 actions, 10 update methods) and
  `IOModule::SendGameMessages` (only on change, the repeats, `ACTION_INPUTSYNC`); `nf_driving --drive` drives through
  `drivecfg.def` with the keyboard and the PC pad as a PS2 pad (same capture byte for byte). nf_driving_check part 10
  (`--so entrada`): the ten `.def` tables and 2,400 random pad frames against the original: 0 differences. Also
  `MatCarGlassPacked` and `MatCarTextureSwitchPacked` (see the render bullet).
  Then the world (docs/driving.md section 15; 2026-10-13): the culling as `RRenderWorldCamera` does it
  (`RPlayerViewCamera::ConfigureView`, the 2D frustum `Setup2dFrustrum`/`IsInFrustum2d`/`QuadtreeFrustrumCheck2d`, the
  scene tree `Wmap`/`wn` with `WTree::InitializeTree`, `WRender::GenerateCurtainsAndNodes` and the visibility curtains
  `AddCurtain`/`IsVisibleAgainstCurtains` with the `VU0_culling` microprogram hand-ported, `CullModule`/`GetNextPoint`/
  `SetCull` into the scratchpad list, `CopyDrawPasses`, the GCC 2.95 introsort of `DrawPass`, `RSky::Draw`'s order; the
  scene objects: `WWorld::Open` makes the flag-0x10 instances (street lights, signs: 557 in Paris, most outside the
  tree) `RSceneObj`s hung on the node `WTree::FindNode` finds, culled by their own iterator) and the last world methods
  of Paris (`MatDynamicTexturePacked` lit by the track's `RLightManager` light block, `MatBondScrollTexture2`/`Packed`
  and `MatBondFrameAnimPacked` animated by `RTimeData`'s `SimStep`): Paris has 0 fallback batches (174 before).
  nf_driving_check part 11 (`--so visibilidade`): the microprogram, the frustum, the curtains, 2,400 culled frames on
  the 8 tracks, the sorts, 1,793 scene objects built by the original constructor and their culling, `RTimeData` and the
  light directions against the original: 0 differences; `nf_driving --track <t> --verify` on the 8 tracks: 31,851
  world batches, 1,804,944 vertices, 0 different. The whole frame at 1080p on the Radeon iGPU 6.02 ms against main's
  6.47 ms at the same time (RTX 5090 0.75 vs 0.89; the cull ~0.55 ms of CPU; 204 items instead of 573); the "mirrored
  slab" was the `RT_Low_*` rooftop layer seen from below at the mission's origin, kept by the faithful cull and never
  seen from the street start. `--no-cull` draws as before. Not done: the rest of `RSceneObj` (its own model, `Render`,
  the physics when hit: the source instance is drawn in its place), the other tracks' methods (single-layer scroll,
  underwater, kelp, water, `BondGouraud`).
- Driving phase 1, the drawn car (docs/driving.md section 16; 2026-10-13): `MatCarGouraudDullPacked` (the per-vertex
  `ColourSet` colours) and `BondCarShadow` read from their microprograms (`--verify`: 63 cars, 8,572 batches, 777
  variants, 604,135 vertices, the same 212 colours off by 1 and 24 Z as before); but the PS2 never draws the
  `BondCarShadow`: its only car shadow is `RShadowMap::DrawSimpleShadow` (a faint `cshd` quad, Cd − Cs, level 21-23),
  ported. The `RVehicle` (`PostLoad`, `ComputeWheels`, `UpdatePosition` with the instance, the needles and the steering
  wheel, `ComputeDamage`, the lamps' `SwitchData` with `GlareOn`/`GlareOff`/`HandleTurnSignals` and the brake/reverse
  lights of `PBondCar::Simulate`, the instances through `gProcAnimFunc` 0xff/0xfe/0xef): in `nf_driving --drive` the
  Vanquish's wheels turn and steer, the headlights and fixed lamps are lit, the shadow sits under it, the damage zones
  reach the shaders each frame. The `IFeedback` (the vibration: jolts from `~ECollision`, the dithered small motor) goes
  to the PC pad's rumble in a window; the `InputConfigManager` reads `Master.def` (FrontEnd.def + drivecfg.def in the
  table). nf_driving_check part 12 (`--so carro`, 4,000 cases): all of these against the original in the interpreter,
  0 differences (it found two misreadings: the default proc-anim matrix is zero, the dither table's last entry is 254;
  the interpreter gained DIV, DIVU, PADDW, PEXEW, PEXCW). Phase 0's leftover: `nf_driving --check` loads the characters
  (`CarModel::load_eagl`: 73 models, 14 weapons + 4 sharing another's model, 72 skeletons, 89 animation banks, 0
  failures) and lists what drawing them needs (skin methods, `EAGLAnimationBuffer`, the actors' lights). `--ground`
  shows the car alone settled on a flat ground. Whole frame at 1080p (`--bench-frames 600`): 4.77 ms on the Radeon iGPU
  (4.51 before), 0.77 on the RTX 5090 (0.63); the car's render on the CPU is 0.15 ms (`carro_cpu_ms`).
- Driving phase 2, the sound (docs/driving.md section 17; 2026-10-13): the EA SND 7.42.0 ported from the PS2 MIPS (65
  functions of the core: the system, the heap, the 100 Hz server, the voice manager with priority stealing, the BNKl
  banks and PT tags, the API; 39 of its PS2 platform: the tagbuf, the SPU2 allocator, the transfer queue, the reverb),
  the EA-XA decoder (5), 22 functions of SNDDRV.IRX on the IOP (the transfer queue, the SPU2 voices through the libsd
  calls, the reverb area, the EE mix into the output; markers `// [snddrv]`) over a driving-only `nf::Spu2`, and the
  game layer (56: `ASystem`, `ASoundManager::Init`'s effects part, `AMix`, `ABank`, `AIndex`, `AFX`, `AVoice` and
  `PlayVoices`, `APath::Build`, `AListener`, `AOneShotSound`, and the player car: `APlayerVehicle`/`AVehicle` (scrapes,
  skids by surface, road noise, cobble and rail bumps, wind, `PlayLanding`, `PlayCollision`), `ARaceEngine`/`AEngine`
  (ten timbres by the smoothed RPM and load, pitch (rpm + 2000) / 4500), `AVehicleWind`), fed by the end of
  `PBondCar::Simulate` and by `ECollision` (collisions, ground hits and landings now reach `collide_events().collision`
  as on the PS2, the vibration too). `nf_driving --drive` plays it: `--audio-dump <wav>`, `--no-audio`, the audio
  device in a window, captures silent without the dump; the on-foot game is untouched (`audio_out_set_source`; its
  WAV byte-identical). nf_driving_check part 13 (`--so som`, `--casos 4000`): EA-XA 3,126 packets / 9,991,563 samples
  of the disc's streams, the SND init and all 56 banks, 16,000 random API operations over Paris's 9 banks with 3,175
  driver ticks, rrandom 8,000, `AVoice::Play`/`Set` 8,000, `APath::Build` 4,000, the player car 7,339 frames + 416
  collisions + 245 landings (1,365 one-shots created): 0 differences. It found two misreadings of the port (`rrandom`
  is in [-0.5, 0.5): `random()` returns the word zero-extended, so `rrandom`'s `bltz` never branches; new sounds go to
  the FRONT of `fgSoundList`) and the reverb bug (the libsd EEA register keeps only bits 17-20: the area ends at
  0x1dffff, ESA 0x1d0940 for type 6; the port counted from 0x1c0000 and the IOP zeroed the end of the engine bank:
  silence at 8.0-8.25 s). The IOP module does not run in the interpreter: part 13 checks what reaches it (the
  transfers and the SPU2/IOP memory, byte for byte) and `tests/test_driving_sound.cpp` what comes out (a hand-built
  bank through the whole chain: 1,714 zero crossings per second for its 857 Hz square, doubled by `SNDpitchmult`,
  silence after `SNDstop`, a one-shot ending by itself in the silent loop; the reverb ESA; the game layer's maths).
  The test drive (`--car-pos -327.7,20,-17.7,0.3155 --drive-input "none:3 W:5 none:3"`, `tools/sound.py analyse
  --window 1`): no clipping, peak -7.4 dB (the wall at 5.48 s), -30 dB RMS idling, zero crossings 340-420 Hz idle,
  785 then 1,226-1,258 Hz accelerating, back to 350 Hz released; the engine voices' pitch 0.55-0.60 idle, 1.47-1.54
  accelerating (`NF_DRV_SND_LOG`). Whole frame at 1080p on the Radeon iGPU: 6.63 ms silent, 6.93-6.99 ms with the
  sound and the WAV.
- Driving phase 2, the living world without sound and characters (docs/driving.md section 18; 2026-10-13): Paris's road
  network (`WRoadNetwork`, `WRoadNav`, `SimRandom`), the traffic (`AIRoadSpawn`, `AIVehicleController` with the 20
  class-3 `PBondCar`s built like `GameLoop_StartUp` builds them: `NUM_TRAFFIC_TYPES_PS2` 3 of `MAX_TRAFFIC` 20,
  hatchback/sedan2/suv1; `AIGroundVehicle::Update` in the traffic state, `ProcessSimplePhysics`), the track's 754
  triggers (`WTriggerManager`: the rigid bodies touching spheres, cylinders and boxes, `FireEvents`, the events run at the
  end of the scheduler pass: `ESpawnTraffic`, `EFireRandomTrigger` with the render's `RRandom`,
  `EFireTriggerSpeedCondition`, `EWakeupSmackable`; ~80 other event numbers counted) and the 544 scene objects the car
  knocks over (`Smackable`: a type-4 rigid body from the object's `pD` box and collision points and the `smackable`
  attribute class's "PhysicsData" through the CARP's `PHYS::` symbols; `RSceneObj::UpdatePosition`/`SetPhysics` move the
  instance, `GoToSleep` returns the trigger, `DeleteDeadObjects` deletes). In Paris the mission keeps
  `fMaxActiveTraffic` at 0: the cars come from 12 `ESpawnTraffic` triggers fired by trigger 703's 18
  `EFireRandomTrigger`s. nf_driving_check part 14 (`--so trafego`, `--casos 4000`): the original code in the MIPS
  interpreter against the port, 0 differences in every case (the network 4,000 cases per query, 6,651 navigator steps,
  1,000 cases per `AIRoadSpawn` query, 2,895 driver updates, 2,040 `CheckCollide`, 444 `Process`, 1,000 of each event
  destructor, 597 + 403 smackable spawns, 3,030 `Smackable::Simulate` steps, 791 `ApplyDamage`, 1,000 destructors).
  `nf_driving --drive` runs all of it; the traffic cars are drawn with their own `RVehicle` (all instances; per-item damage
  and lamp constants in the renderer). Whole frame at 1080p on the Radeon iGPU (`--bench-frames 600`, measured with main's
  exe): 6.71 ms vs 6.59 on the usual start (a street light knocked over), 5.70 ms vs 5.46 on the traffic avenue (ten cars,
  four objects knocked: 175 fps). nf_tests +6 (`tests/test_driving_traffic.cpp`).
- Driving phase 2, the characters (docs/driving.md section 20; 2026-10-13): the skin render-method family
  (`BondLitTextureAndShadow_Skin`, 2,430 batches, and its Specular, 70; `BondGouraud`'s 3 stay in the fallback) read in the
  VU1 microprogram, the palette ops of `GeoPrim::Draw` and the characters' resolver symbols (`EAGLAnimationBuffer`,
  `GAME::ActorLightSources`, `CharacterOptions`...): `nf_driving --check --verify` runs every character batch in the VU1
  interpreter against the reference, 7,500 runs, 349,474 vertices, 0 differences. The characters' GS state is the
  `RUNTIME_ALLOC::EAGL::GeoPrimState` spec (0x0027fe80, the keys the data uses: triangle strips, blend, no fog). EA's
  animation library from the PS2 MIPS: the channel factory and the types the 89 banks use (compound 15 = 1,781
  animations, 379 of them events; `FnDeltaQuatChan` 332, `FnKeyQuatChan` 1,064 with the VU0 fast slerp, `FnDeltaF3`
  1,110, `FnDeltaF1` 270), the `DeltaCompressedData`, the `Skeleton` functions, `ActSkeleton`, `ActAnimGroup` and the
  `ActPoser` normal mode (`VU0_charAnim`, the first `.vutext` program, is never uploaded). nf_driving_check part 16 (`--so
  personagens`, `--casos 4000`, 18 distinct banks and 9 skeletons): 0 differences in every case (8,000 slerps, 12,000
  matrices, 18,000 `DecompressValues`, 1,396 indexed, 11,152 channel `GetLength`/`Eval` through the original factory,
  4,500 skeleton calls, 26,733 `ActPoser` calls on 133 skeleton x animation pairs); it found the `FnDelta*` with only
  constants. `nf_driving --actor <game string> --anim <bank>:<name>` draws a character posed and playing an animation
  (the skin vertex shader with the 128-bone palette; the textures swapped into `Actors.ssh`'s `hhhh`/`tttt`/`bbbb`):
  Paris's masked henchman firing, Dominique as passenger, Bond driving. nf_tests +6 (`tests/test_driving_chars.cpp`).
- Driving phase 3, the mission's core (docs/driving.md section 19; 2026-10-13): `SMissionManager` ported from the PS2
  MIPS (the PS2 layout, the 15 rule classes, stages, timers, objectives, `Update`, `Win`/`Lose`), the events as the PS2's
  object images (97 numbers: creators, the constructors that act, the ported destructors of the mission, the HUD and the
  triggers; the CARP `el` resolver now resolves every known number), the `.loc` texts and a minimal HUD (the `GHud` state,
  drawn by the port with the disc's debug font through new `DrvRenderer` UI rectangles). `nf_driving --drive` starts
  Paris where the game starts (the helicopter section's start, with the Vanquish), runs its 114 rules and shows the
  objectives, the mission messages and the result; `--fire-trigger 727@1` reaches the car section (objective 2801, the
  300 s countdown), the fail triggers and `663` reach "Mission Failed"/"Mission Accomplished". Winning by play needs the
  enemy AI (the truck touches trigger 663). nf_driving_check part 15 (`--so missao`, `--casos 4000`): 0 differences
  (Construct/Load; 4,000 `Update`s from random states, 1,923 of them creating 3,882 events; 5,465 event creations;
  2,915 destructors). Whole frame at 1080p on the Radeon iGPU (`--bench-frames 600`, with main's exe): 6.74/6.78 ms vs
  6.69/6.76 on the usual free-drive start; the mission's car section 5.37 ms. nf_tests +7 (`tests/test_driving_mission.cpp`).
- Driving phase 3, the helicopter section of Paris (docs/driving.md section 23; 2026-10-14): Paris's "helicopter" is a
  plain `PBondCar` on a rail (no `PHelicopter`: that class is only the AI's). Ported from the PS2 MIPS: the CARP
  `PathInfo` and the `RPathHandle`/`RPathEngine` (32 functions), the rail (`AISplinePath`, `AIVehicle::SetSplinePath`,
  `AIGroundVehicle::EngageSplinePath`/`DisengageSplinePath`/`DoSplinePathUpdate`, `PBondCar::ProcessSplinePhysics`, the
  events 202, 239, 209, 108, 116, 153, 215; `EngageAutoDrive`/`DisengageAutoDrive`, the events 42/43), the car change of `ECustomTransition` (`PBondCar::ChangeCarType` to the
  `SECONDARY_TYPE`), the AutoDrive camera (`SetAutoDriveCamera`, `UpdateAutoDriveCam`, `UpdateADWeaponAnims`,
  `UpdateADTargetAngles`, `LimitPitchYaw`, the POV input through `SMissionManager::SetAutoDrive`'s input config), the
  world-animation camera over the `'Cams'` records (`RCameraSpline` for the 11 without animation) and the AI-path one,
  the camera events 63, 204, 242, 246, 251, 207 and the camera side of 76/77/233/234. The flat blue-and-yellow quad in
  Paris's sky was the `SpLite04` beam (texture `spot`, alpha up to 0x1b) drawn opaque: the start of `EAGL::TAR`
  (0x0027cc88) set the TCC and was missing, so every world and car texture ignored its alpha. nf_driving_check part 19
  (`--so helicoptero`, `--casos 4000`): 0 differences (`PathInfo` 4,000 cases per function, `RPathHandle::Update` 15,092,
  the engine; the rail in 500 scenes with the Vanquish on Paris's ground: the nine destructors 2,835 cases,
  `RPathEngine::Update` 10,410 frames, `DoSplinePathUpdate` 5,504, `ProcessSplinePhysics` 6,522; the camera: `LoadFile`,
  the constructor and 2 x 1,000 `UpdateCamera` frames with random requests and 51 camera-event destructors). It found the
  director queue dropping the wrong requests (those without flag 4 fall), two `.data` initial values and the
  `SetNavigateMode(1)` of `ai/ground_vehicle` leaving the rail's `RPathHandle` in the list. `nf_driving --drive` plays the
  section's rail and camera work; on normal/hard it fails at 15.3 s (trigger 644, stage 42: the first enemy should have
  been shot from the helicopter), on easy it runs to stage 8 (45 s) and waits for the second enemy; the handover is
  trigger 741 (`--fire-trigger 741@20`: the Vanquish at trigger 683, objective 2801, the 300 s countdown). Whole frame at
  1080p on the Radeon iGPU (`--bench-frames 600`): the helicopter section 3.39-3.42 ms; the free-drive start 7.82-7.85 ms
  against main's 6.75 (a street trigger's `EChangeCarCameraView`/`ECameraZoom` now zoom the chase camera onto the car;
  at 640x360 the same scene is faster than main's: 1.87 vs 2.02 ms). nf_tests +3 (`tests/test_driving_heli.cpp`).
- Driving phase 3, Paris's enemy AI and the car's damage (docs/driving.md section 21; 2026-10-14): ported from the PS2
  MIPS the `AIElementController`/`AIElementTracking` (21 functions: the `'AIEl'` copy, wake and sleep, the factory that
  builds a class-2 agent or class-4 parked car), the AI events (65 `EAICommand`, 66/67, 144/145, 159, 161, 232), the
  `AIGroundVehicle` state 5 (33 functions: the target and the secondary target, the attack modes 13 chase, 14 stay ahead,
  15 follow the road, the move modes 1-5 with the 64-lane weights and the avoidances, `DriveToPoint`, `GetCollNav`, the
  smoke/oil `AIZoneController`), the navigator's modes 3/4/5, and `PBondCar::ApplyDamage` (the zones, tyres, shield,
  hit points, kills, the shot's push), `SetVisualDamage`, `AttackWithEmp`; the mission asks the real controller. The
  agents' weapons go through one counted interface (`ai/ai_weapons.h`, for the weapons module). Paris is now won and
  lost by play (no `--fire-trigger` for the endings, a debug autopilot and the EMP/shot stand-ins for the weapons module):
  the van chased across the bridge and stopped by the EMP ("Mission Accomplished", stage 2), the van reaching trigger
  677 and escaping by its rail ("Mission Failed", stage 29), the player's car destroyed (the Death rule, event 45).
  nf_driving_check part 17 (`--so ia`, `--casos 4000`, seeds 20261011, 7, 123): 0 differences (the pieces 4,000 cases
  each, the navigator 11,358 steps, `ApplyDamage` 695 with the external calls compared in order, the controller over
  Paris's 'AIEl' ~1,100, `AIGroundVehicle::Update` 3,676 steps and ~1,000 single-part calls, 683 `EAICommand`s); it found
  four porting errors (the state update asks the target's `GetCollNav`, the direct avoidance with +0x94 skips only the
  weights, `GetCollNav`'s unsigned lane compare, and a zero-length-segment recursion the PS2 would overflow) and the
  `InitAtPoint` stack-garbage read (counted). Not checked against the original: `WakeUp` creating a car and
  `GoToSleep` (played in `nf_driving`), events 66/67/144/145/159/161. Frame cost not measured. nf_tests +9
  (`tests/test_driving_ai.cpp`).
- Driving phase 3, the car's weapons and the effects (docs/driving.md section 22; 2026-10-14): ported from the PS2
  MIPS and checked in the interpreter (nf_driving_check part 18, `--casos 4000`, 0 differences everywhere): the
  `SWeaponManager` (0x190 bytes, the 32-weapon table from its static constructor 0x20f2b8, the action queue fed by the
  `.def` actions: R1 fires the secondary, L2 the special; `Update`, `FireWeapon`, the reload, 4,000 random states), the
  weapon and power-up events (25, 56, 60, 149/150, 192, 249, 269, 11/12), the `RAnimEngine` the shot goes through (the
  stimulus plays the launcher's animation and its key creates the `EFireWeapon`, 10: `Handle::Create`, `Update`,
  `EvaluateInstance` as the `gProcAnimFunc` 0x00-0x63, 4,000 cases), the `SimpleRigidBody` (9,000) and
  `DetectCollisionsSRB` (1,000), the `Explosion` (1,000 + 6,734 steps; pushes and the owners' `ApplyDamage`, which is the
  AI agent's `PBondCar::ApplyDamage`: noted and counted here), the `ESpawnExplosion`/`ESpawnExplosionStatic` destructors
  (2,000: the gallery effect chosen, the jolt, the sound ring), `WCollisionMgr::CheckHitWorld` (10,000 on 4 tracks), the
  `WTargetPicker`'s world target (503), the `Missile` (1,000 spawns, 85,058 steps in Paris: steering, the VU0 slerp,
  bodies, the world, the explosions it creates), the `EFireWeapon` destructor 0x14ca60 (2,000: place and direction from
  the car's instance copy, the sound, the jolt, the missile), and `RPlayerCamera::CheckForCameraShaking`'s explosions
  (part 8, 2,400 frames with 29 explosions near the eye). It found an EE `-0` (`sub(0, n)`) in the face normal, the
  stack-garbage fields of the `WorldCollisionInfo` and the explosion's read past its object (+0x13c, kept as 0).
  `nf_driving --drive` in the car section (`--fire-trigger 727@1`): R1/Ctrl fires the Vanquish's two missiles, drawn
  as the car's instance copies, following the world target; they hit the street 120-170 m ahead and explode (the
  fire sound +7 dB at the shot, the explosions -17 dB RMS 3 s later); a car change (`ChangeCarType`) gets its own
  `Handle`. Not drawn: the effects (the GFX gallery, `RParticleSystem`, scorch, the explosion and missile lights).
  nf_tests +7 (`tests/test_driving_weapons.cpp`). Frame cost: not measured here.
- Driving phase 3, the shooting passengers (docs/driving.md section 26; 2026-10-15): ported from the PS2 MIPS and
  checked in the interpreter (nf_driving_check part 22, `--so passageiros`, `--casos 4000`, 0 differences everywhere):
  `AICharacterEnemyWindow`, `AICharacterEnemySunroof` and `AICharacterEnemyDriver` (the PS2 layouts 0x170/0x180/0x160:
  constructors, `Execute`, every state, `TargetIsInRange`/`TargetIsAcquired`, `PlayZoneInjuryAnim`, `GetRotPos`,
  `SetActor`, `VehicleIsAccelerating`, destructors; 48 functions), the passengers' part of
  `AIElementController::AIElementController`/`WakeUp`/`GoToSleep` (`Simulation::DeleteHumanObject`), the car's target
  beacon (`PBondCar::EnableTargetBeacon`/`DisableTargetBeacon`), the global pose overrides
  (`ActGlobalPoseOverrideArray`, 6 functions, and `ActActor`'s 4), `RSceneObj::LocateFX`, the trigger rays
  (`WTriggerManager::Process(int)` 0x0022def0, the segment `CheckCollide`, `TestDirection(COORD4 *)`,
  `WWorldMath::NearestPointLine3D/2D`; also in part 14 over Paris's grid), `EHitWindow::~EHitWindow` (the glass sounds
  and effects) and `GFX::TriggerIncidental` (part 21), which now puts the bullets' impact effects in the gallery. In
  `nf_driving --drive` the 17 armed Paris elements' window and sunroof gunmen lean out, aim and fire at the Vanquish
  (`--shot-look e@d,h,deg` to look at them); "Mission Failed" by the car destroyed under enemy fire is reached by play
  (314 bullets 1,690 HP and 3 rockets 712 HP; report lines `passageiros`, `vidros`), and the section 24 win still wins
  with `--gunner-limit 0.9 --gunner ...@0.15 --drive-input none:260` (114 HP left): with the same command as before
  it now fails in the helicopter section, because the gunner's rays wake two smackables on the quay (triggers 502/510,
  `EWakeupSmackable`), as on the PS2. The MIPS interpreter gained PCPYH. Not done: the bullet streaks (`RBulletStreak`)
  and muzzle flashes, `ActPoser`'s crossfade and the driver's IK (counted), the characters' sound. Frame cost: not
  measured here.
- Driving phase 3, the effects drawn (docs/driving.md section 25; 2026-10-15): ported from the PS2 MIPS and checked in the
  interpreter (nf_driving_check part 21, `--casos 4000`, 0 differences everywhere): the particle system
  (`RParticleLibrary` with the `.data`'s `'dflt'` and the gallery's 330 types, `ResetParticle`, `RParticleSystem` 17,930
  steps, the cache's `UpdateBlock`/`RenderBlock` with the scratchpad copy, the manager 823 frames), EA's Giotto gallery
  (`gall1.gal`'s 106 effects: `Trigger`, `FRAME_Draw`/`CANVAS_Draw`/`PARTICLE_Draw`, the sticky effects, the cull; 1,573
  frames), the explosion and missile lights (`RHighLevelLightManager` and `FinishLights`, 15,000 steps: the published
  `GAME::PositionalLights` now reach the car, dynamic-world and character methods), the decals (`AddDecal`/`Draw` 8,000;
  `ScorchGround` 4,000 on a synthetic world: it found the decal sits 0.025 above the face, not 0.1), the missile streak
  and `Missile::Render` (4,000 each; the Vanquish's weapon 2 draws no streak, as on the PS2) and the effect events 9
  `EPlayEffect`, 250 `EPlayGiottoEffect`, 196 `ENuclearBlast` (the weapons' `StartNuclearSequence`), 257
  `ESetCullDistanceFactor` (4,000 each). The two render methods read from the VU1 microprograms (`RenderSpritesRot`,
  `MatDebugTexture`) are drawn in D3D11 and checked by `nf_driving --check --verify` against the original microprogram:
  8,000 sprites (48,000 vertices, 1,164 with the ADC) and 2,966 triangles (decals, missile streaks, random), 0
  different. `nf_driving --drive` draws the explosions' fire and smoke, their light on the car and the scorch mark
  (`--spawn-explosion`, `--play-effect` for debugging). The MIPS interpreter gained PPACH, PPACB, PEXEH, PREVH. Not
  drawn: glares, debris, the gallery's sounds, the instances' `TriggerFX` and dynamic lights, muzzle flashes, bullet
  streaks. Frame cost: not measured here.
- Driving phase 3, the weapons tied to the AI (docs/driving.md section 24; 2026-10-15): ported from the PS2 MIPS and
  checked in the interpreter (nf_driving_check part 20, `--so integracao`, `--casos 4000`, 0 differences everywhere):
  the camera aim (`GetForwardAimVec4`, `GetAimMatrix4`, `CameraAiming`, `CreateMatrix4Inv`), the whole `WTargetPicker`
  and the `WTargetable`s (the lock on the AI cars' target beacons, the AutoDrive aim, `StepCheckHitWorld`), the bullets
  (`RayShell` 4,000 whole shots in Paris, `Shell` 31,168 steps, `CheckHitWindow` over Paris's 53,446 windows) and the
  whole `EFireWeapon` (4,000: bullets, the AI's aim with the PS2 libc's `rand`/`__ieee754_log`, `ActWeapon`, camera aim),
  the `AIGroundVehicle` state 2 (`DoAutoDriveUpdate`, after `EControlToCPU`; 1,892) and the drivers' weapons
  (`FireBullets`, `FireRockets`, `FireMissiles`, `TurnTurret`, `ClearShot`, `DoWeaponUpdate` real), the actor layer
  (`ActManager`, `ActActorDatabase`, `ActActor`, `ActCharacter`, `ActWeapon`, the animation events: 70 functions) with
  `AICharacter`, `AICharacterEnemy`'s queries, `Human` and Bond's hands (`AICharacterHands`: the sniper rifle of the
  helicopter section, fired by its animation's "Fire" key through `ActWeapon` and `EFireWeapon`); the Q-Pulse reaches
  `PBondCar::AttackWithEmp` through the vtable; `WTriggerManager::Update` clears the active rays as the PS2 does. Every
  `// [driving]` address has one definition (11 duplicates merged). It found three misreadings (the autodrive
  navigator's 7.5 m step, the `ApplyDamage` notes' ordered-body index, the guided missile reread from the manager).
  Paris is played start to end without stand-ins: the debug gunner (`--gunner ... --gunner-tyres`, only the PS2 pad's
  buttons) blows the trucks' tyres with the hands' rifle (5 tyres in 38 shots; truck 6 has a ~1.2 s window inside the
  AutoDrive yaw limit before trigger 720 starts the failure scene), the car section starts at 85 s, the debug pilot
  (`--autopilot ... --autopilot-fire`) follows the van and stops it with the Q-Pulse: "Mission Accomplished" at 206 s;
  "Mission Failed" by play when the van escapes (stage 29) or element 9 reaches trigger 627 with truck 6 still whole (stage 12). Not reachable:
  "Mission Failed" by enemy fire (Paris's shooters are the unported passengers, `AICharacterEnemyWindow/Sunroof/Driver`;
  its AI cars carry no guns). Frame cost: not measured. nf_tests 960 x86 / 963 x64 / 960 headless.
- Driving phase 3, Paris's speech and music (docs/driving.md section 27; 2026-10-15): ported from the PS2 MIPS and
  checked in the interpreter (nf_driving_check part 23, `--so fluxos`, `--casos 4000`, 0 differences everywhere): the
  SND's EE mixer (35 functions: `MIX_*`, `mixc`, the stream filters: the EA-XA packet unpacker with its
  `CEAXABLKDecf`, the resampler with the original's phase bug, the RC lowpass, `SFILTER_ft16`), the SND streams (52:
  `SNDSTRM_*`, `SNDSTRMI_*`, the packet player `SNDPKTPLAY*`, `SNDI_patchtohdr` on all 236 `.asf`), and the game layer
  (29: `AStream`, `AStreamPriv`, the `AFader` "SpeechVsAmbience", `WWorld::GetEnviroDesc`, `SetMissionOver`, the
  events 20 `EStreamEvent`, 273, 241/266 and 164; 16,000 SND operations and 8,000 game-layer operations over Paris's
  `.asf`, both streams, the original's GCC 2.95 deques read). The disc reading (`STREAM_*`, `FILESYS_*`) is a
  port-only instant DVD (`sound/stream.h`). The check found the missing `SNDSYS_leavecritical` calls (the 100 Hz server
  stopped, also for the car's sound), a released chunk the lower channel still reads, the opts' bytes +6/+7 carrying the
  stack text "<file> buffer", and the original popping its emptied event deque after a refused request (-13: guarded,
  counted). `nf_driving --drive --audio-dump` plays Paris's music, speech and ambiences: in the section 24 winning run
  the helicopter section's `snipeintro`/`snipeloop`, 12 speech lines, three held NIS streams released by event 273, the
  car section's `all` from 84 s, the city/residential/crowds ambiences under the car, the music fading after "Mission
  Accomplished" at 206 s; -20 to -13 dB RMS where the car alone is -37 to -19, 70 clipped samples in 210 s (the car
  section's peaks; the chain has unity gain); the mission identical to main's. Frame cost: not measured.
- Driving phase 3, Paris's movies and the real HUD (docs/driving.md section 28; 2026-10-15): ported from the PS2 MIPS
  and checked in the interpreter (nf_driving_check part 24, `--so filmes_hud`, `--casos 4000`, 0 differences
  everywhere): the movies (`PlayMPC`, `RCMP::AV_PLAYER`/`AUDIO_PLAYER`/`AV_MS_TIMER`, `ESetVideo` 78, the
  `RunTheGame` intro and outro; the `.mpc` is `'MPCh'` MPEG-2 640x448 at 29.97 decoded by the port's decoder and
  `'SC..'` EA audio played by the `SNDSTRM` of section 27; Start or X skips), the subtitles (`GSubtitles`,
  `GSubtitleSplitter`, the `.sub` frame/label pairs), EA's `FONT_*` with the EAGL font driver (the GIF packets
  interpreted on the PC; `FONT_drawtextfa` formats the text as `vsprintf` without arguments: "50% HEALTH" draws
  "50HEALTH"), and the HUD from `hudNTSC.gal` (`GGallery`, the `Draw` module, `GHud::GHud` with its puppets,
  `GHud::Render`, `GOrthoHudView::DoRender`, `GHud::Draw` and every `Draw*` Paris shows: objective, messages, the button
  message, the timer, health and shield, weapon and ammo, gadget, stylin, the result, the blood curtain, screen hits,
  letterbox, fades; the crosshairs with the `WTargetPicker`'s target marks, off-screen arrows, the lock, the recharge bar
  and Bond's sniper scope); `MatDebug` read from its VU1 microprogram and, with `MatDebugTexture`'s strips and sprites,
  checked by `nf_driving --check --verify` against the original in `ps2::VuMachine` (1,000 + 1,000 draws, 7,993 +
  8,664 vertices, 0 different). The check found the font driver's GIF NLOOP, the `OutputGifTags` offset, the button
  text being the `+0x2fc` label, the `%` formatting and the `GHud::Reset` that does not clear the object; one `fptoui`
  (0x0024e340) now instead of three copies. `nf_driving --drive` shows the real HUD and plays the movies (paris2 at the
  helicopter/car handover; after the documented 260 s win the `EExit` plays `paris_outro`). Not done: the pause menu and
  the HUD's action queue, `RSniperZoom`'s effect, the car weapons' sounds the crosshairs ask for (noted), `ATargeting`,
  the fly-by-wire mode, widescreen modes (since done: `RSniperZoom` in section 30, the pause, the queue, `ATargeting` and
  the sounds in section 31). nf_tests +6 (`tests/test_driving_hud.cpp`). Frame cost: not measured.
- Driving phase 3, what Paris still lacked (docs/driving.md section 29; 2026-10-15): ported from the PS2 MIPS and
  checked in the interpreter (nf_driving_check part 25, `--so restos`, `--casos 4000`, 0 differences everywhere): EA's
  tuning DB over the `.tun` files (`fx/tuning_db`), the bullet streaks (`RBulletStreak`, `UVolatileMaterial`,
  `RayShell::DrawTracers`) and muzzle flashes (`DrawFlashes`), the glares (`RGlareManager`, the gallery's `'gg'`
  tracks, `DrawGroupDrawEffects`), the debris (`RDebris`, `RDebrisType`, the gallery's `'gd'` tracks), the IOP mixer of
  SNDDRV.IRX (`sound/iop_mix`: `MIX_*`, the EA-XA `SFILTER_*`, `decxa16c`; the 249 IOP timbres play), the characters'
  sound (`ACharacter::Say/Play`), the gallery's `'gs'` sounds (`ASound`, `GFXGallery::SOUND_Play`) and the other cars
  (`ATrafficVehicle`, `AHorn`, the siren `ABasic`, `PBondCar::InitAudioObject`). New render methods read from the VU1
  microprograms and checked by `--verify` (0 different): glares on `RenderSpritesRot`, streaks on `MatVolatileTexture`
  (= `MatDebugTexture`'s microcode), `BondDebris`. In the Paris win: 5,526 streaks, 372 muzzle flashes, 43,200 gallery
  glares, 725 debris launched; the IOP voices (`SFX_truckbeep`, `SFX_nightclb`, `SFX_OffRN`) from 40 s to 202 s; traffic
  engines +10 dB RMS at an idle crossroad. Findings: the PS2 draws one `SimRandom` per class-2/4 car in
  `InitAudioObject` (the port did not): with it the section 24/26 win failed, retuned to `--gunner
  3,11,4,6,13,7,5,8@0.1 --gunner-limit 1.2` (wins at ~210 s; the run is the same with and without audio); the
  passengers' screams are silent by the event order (the `ACharacter` is played at the origin before the next
  `Execute` places it: to confirm on PCSX2), and 8 of 11 death names are null or unterminated in the `.data`; the
  `ASmackable` would couple the smackables' sleep to their sound (`IsStillActive`). Frame cost: not measured.
- Driving phase 3, what Paris still lacked, second part (docs/driving.md section 32; 2026-10-15): ported from the PS2
  MIPS and checked in the interpreter (nf_driving_check part 28, `--so efeitos_ped`, `--casos 4000`, 0 differences
  everywhere): the instances' effects (`RSceneObj::TriggerFX` and what it moves, `RenderEffects`, the dynamic lights'
  wave and `AddDynamicLightEffect`, `RVehicle::TriggerFX`, `GFX::Purge`/`SuppressEffect`/`SetIntensity`), the muzzle
  flashes (`RMuzzleFlash`, `ActWeapon::StartMuzzleFlash`/`ManualRender`, `RVehicle::StartMuzzleFlash`/`RenderFX`), the
  bullets' marks on walls (`RScorchWorld::ScorchWorld`, a second mark down at the foot of the wall), the events 36, 39,
  130, 173, 252/253 and 279 (`eventos_sem_porte` was 39 only: now empty), `WCollisionMgr::SetCollisionArticle`, and the
  pedestrians: Paris has none (`NUM_PED_TYPES_PS2 = 0`, set 0, no special roads), so only the zero-pedestrian path of
  `AICharacterPedestrian` is ported. In the Paris win (same result, stage 2, 1,102.7 HP): 570 `TriggerFX` (272 effects on,
  259 off, 6 gallery canvases, 233 car lamps), 396 actor muzzle flashes, 76 bullet marks. Findings: `SetCollisionArticle`
  reads the group in three loads, not two; the 0x002913f8 around `UVolatileMaterial::Draw` is `SetZWritesEnable`
  (section 29 read it as profiling: streaks and flashes write no Z); the flash textures need REPEAT (the model's UVs go
  0.9-2; `DrvFxBatch::clamp`), found in a capture (`--shot-look-at`, `NF_DRV_FLASH_LOG`); the van-escapes ending crashed
  in `DecayEffects` on a car whose instance copy the port keeps in its rig (`scene_fx_env().transform`). The three
  endings still end the same. nf_tests +7 (`tests/test_driving_fx_ped.cpp`). Frame cost: not measured.
- Driving phase 3, the cameras and triggers Paris still lacked (docs/driving.md section 30; 2026-10-19): ported from the
  PS2 MIPS and checked in the interpreter (nf_driving_check part 26, `--so cameras`, `--casos 4000`, 0 differences
  everywhere, also with seeds 7 and 123): the `RWorldCamera` anchors (rigid and simple bodies, `SetAnchor` with the
  model's `'Cams'`, `GetAnchorAcceleration`, `GetAnchorRenderOffset`) and `GetAnchorLinearVelocity` 0x1d5d50 with the
  first car's rail velocity (the divergence the nightfire-cxbx study found), the car's camera input
  (`DriveCamInputHandler`: triangle `NextCameraMode`, L2 look-back, the handbrake's Heli lift, the steering's Dashboard),
  the Bumper, Dashboard, Tumble (with the real `PBondCar::GetResetAvailable`) and Ellipse (the win/lose pause camera)
  modes, the car-relative animations and the world ones with an animation through the real `RAnimEngine` (event 97
  `EPlayCarCameraAnim`, `DirectorSetAnchor`, `UpdateRelativeAnimationCam`), `SetOldCameraMode` with a transition, the
  rifle's `AimZoom`/`AimRelease` (L1 closes the camera from 33 to 20 degrees) and the scope's `RSniperZoom` (drawn as a
  post-process: the blurred, darkened frame around the scope), and the triggers touched by simple bodies and by rail
  instances (`kTrigInstances`) in `WTriggerManager::Update`. Part 26: 8,000 anchor cases, 2,000 `UpdateCamera` frames
  (725 car inputs, 60 mode requests: Heli 356, Bumper 92, Dashboard 45, Tumble 214, Ellipse 103, animations 1,190),
  4,000 trigger cases, 4,000 scope cases; parts 8, 14 and 19 still 0. Findings: `PrevCameraMode` (section 23) takes the
  remainder with `divu`, the Dashboard's vertigo negates only the uphill slope, `GetAnchorAcceleration` without a valid
  anchor leaves its output alone. In Paris the Heli camera follows the rail: the documented win now ends with
  1,156.9 HP (1,102.7 before), the van still escapes without `--autopilot-fire` (stage 29) and the passengers still
  destroy the car with `--gunner-limit 1.0` (stage 10, then the Ellipse pause camera). Report line `camera_vistas`
  (mode, the new modes' frames, car-relative frames, car inputs, mode switches, pause cameras, car-animation requests,
  anchor changes, rail-velocity reads, the engine's animation, events without an anchor, scope frames | the triggers
  touched by simple bodies and instances); `--drive-input` takes `TRI`, `L1`, `L2` (`--drive-input "none:7 L1:2"`: the
  scope at 9 s). Not ported: the Spline, Fixed and Collision modes (Paris never reaches them). nf_tests +7
  (`tests/test_driving_cameras.cpp`). Frame cost: not measured.
- Driving phase 3, Paris's missing sounds and the rest of the HUD (docs/driving.md section 31; 2026-10-19): ported from
  the PS2 MIPS and checked in the interpreter (nf_driving_check part 27, `--so som_hud`, `--casos 4000`, 0 differences
  everywhere): the scene sounds (`AGun` 0x002f6e60-0x002f7300, `ATurret`, `AZoomObj` with the scope's mixes, `ACarAlarm`,
  `ATargeting` the lock beeps of the `WTargetPicker` and of the `GHud` on three tracks, `AMenuSoundPriv` and the three
  `AMenuSound::Trigger`: the sounds the HUD, the mission and the POV weapons only noted now play), the "helicopter"
  player car's `APlayerHeli` and the `ChangeCarType` swap to the `APlayerVehicle`, the `ASmackable` (rolling, the
  alternating impacts, `IsStillActive` holding `Smackable::Simulate` awake; Paris's PhysicsData sounds are read before
  the banks load and stay -1, as on the PS2: Paris's knocked objects are mute), `WSoundGroup`/`AWorldSound` (Paris's
  'Audi' is empty), the PhysicsData sound reader 0x00194d48; and the HUD pause: the "HUDQ" queue in `GHud::Render`
  0x0023cbc0 (Start pauses or skips a cinematic, 0x4a skips, 0x21-0x23 show the weapon), `PauseOn`/`PauseOff`
  0x00241048/0x002411a0 with the `EPause`/`EResume` events (port numbers 0x1000/0x1001: `Simulation::PauseSimState`, the
  mission's Stop/Start, `ASoundManager::Pause`/`Resume`), `PauseMenuMsgHandler` (MISSION, OBJECTIVES, CONTROLS, SCORE,
  the restart and quit questions, the end-mission page that `DrawMissionResult` opens after "Mission Failed"),
  `CheatMsgHandler`/`CheckCheatInput` (the nine sequences), `SetControllerUnplugged`, `DrawPauseMenu`/`DrawPauseErrors`
  with `DrawBlinkingArrow`, the multi-line `DrawFont`, `DrawFontCentered`, `WordWrap`, `SMissionManager::TallyScores`,
  `InputConfigManager::GetLocaleID`, `GLocale::GetLanguage`, and the pause's animated woman `GGirl` (the same trick as
  the on-foot pause: the gallery's 'fi' RLE silhouette filled with the .data colour table 0x0039d918 that scrolls, two
  128x128 textures, 30 frames per second; `nf_driving` reads the table from the player's `DRIVING.ELF` and draws it as a
  `ui_image` replaced every frame). Part 27: the sounds 4,000-19,210 cases per function, the pause 160-921 per function
  on random GHud/mission/UberBond states (17,196 materials, 3,550 font packets, 1,493 woman frames), TallyScores/
  WordWrap/GetLocaleID/GetLanguage 4,000 each; part 24 still 0 (its GHud::Draw skips the pause drawing,
  `HudDrawEnv::pause_draw`). The passengers' yells (section 29 said the event order muted them): the MIPS shows the new
  `ACharacter` waits at the origin until the next `AICharacter::Execute` (0x00118e4c) places it, since
  `ASoundManager::BuildPaths` plays only sounds in range; they are heard (a `SFX_HGrunt1` at 62 s, 36 frames at
  0.19-0.23 path volume). The attribute keys now compare without case (`strcasecmp` in
  `AttributeSystem::ProcessDafiSection`): the `Paris_Bench`'s "Mass=900" and two others count, which changes the play:
  the section 29 win command loses at stage 10 with section 30; `--gunner 3,11,4,6,13,7,5,8 --gunner-limit 1.2` wins
  (stage 2, 1,036.0 HP), without `--autopilot-fire` the van escapes (stage 29), with `--gunner-limit 1.0` the passengers
  destroy the car (stage 10, then the end-mission menu). Output saturation over the whole win (260 s): 827 clipped
  samples, 45 in core 0, +2.5 dB unclipped peak (main the same day: 427, +1.8 dB). `nf_driving`: the `DriveInput` feeds
  the HUDQ queue, `--drive-input` takes `START` and `DU`/`DD`/`DL`/`DR` (Enter is Start in a window), report lines
  `pausa_hud` and `cena_som`. nf_tests +7 (`tests/test_driving_sound_hud.cpp`). Frame cost: not measured. The full
  `nf_driving_check` used to crash (x86, 2 runs of 3) in part 27: the test deleted `AWorldSound`'s leftover warning
  voices (random handles) outside the dry trace, and `SNDstop` read the SND voices that parts 13/23's `audio_shutdown`
  had freed (`SNDSYS_restore` keeps the pointer and the count, as on the PS2); part 27 now starts from `snd_power_on`
  and deletes them dry (the game deletes them before `ASystem_Shutdown`: never affected). Part 15's `Update` counts no
  longer vary between runs (its random rule toggles walked a map of port pointers). Every check part must set up and
  tear down the global state it uses.
- PC controls for the driving missions (user report 2026-10-20: in `nf_driving` WASD moved the aim and only A/D did, on
  X; the mouse did nothing; the Xbox pad failed, fixed before in d08dc81 with the first connected pad; docs/driving.md
  section 33): `platform/drive_controls.{h,cpp}` (neutral, for `nightfire.exe` later) maps keyboard, mouse and the PC pad to
  the PS2 pad per mode (driving = `drivecfg.def`, aiming and aiming with the scope = `povcfg0.def`, the HUD pause =
  `FrontEnd.def`), with a command table (`[driving_bindings]`, `nf::input_name` names), the device switch of
  `psiInput_ActiveDevice` (sticks from the last device used, buttons OR-ed) and wheel notches as separate presses; the
  mouse turns the helicopter section's aim directly in radians (`RPlayerCamera::ApplyMouseAim`, port-only: added before
  the final `LimitPitchYaw` of `UpdateAutoDriveCam`, times fov / the mode's default fov, clamped by the arm's limits; no
  request = the PS2 path). In the car section the mouse looks nowhere (the PS2's right stick does nothing in
  `drivecfg.def`). Esc is Start; quitting in the HUD pause or closing the window ends `nf_driving`; the pause releases the
  mouse (`set_menu_mode`). `--drive-input` gets `mlook=dx,dy`, `lmb`, `rmb`, `wheel=n`; report line `entrada_conducao`.
  `persist_controls` moved to `game_options.cpp` (so `input_bindings.cpp` links without the game). Checked: nf_tests
  +7 (`tests/test_driving_controls.cpp`), the full `nf_driving_check` 0 different everywhere, `--check --verify` 0, the
  three Paris endings by the documented commands identical (stage 2 with 1,036.0 HP, stage 29, stage 10; reports equal
  line by line); captures in the helicopter section turned by the mouse right (rumo -60 -> -30.7), up (inclination 20.5
  -> -22.6, the arm's limits), back down, LMB firing (clip 24 -> 23, the same as `R1`), RMB + wheel zooming (fov 33 -> 10.5).
- The crane ramp of Paris's construction site (user report 2026-10-20: "shooting a thing that holds a bridge, a metal beam
  stays, where the cars pass a construction site"; docs/driving.md section 34): the crane holds a ramp by a hook and two
  chains (scene object `crane_ramp`, instance 2066: 16 instances, one animation, stimulus 8 from state 1 to 2 in 26
  frames with `ESetCollisionGeometry` and `EPlayEffect`); the hook is trigger 711 (enabled when the truck reaches the
  floor, trigger 566; also fired by the rule for truck 6's blown tyre), whose `EPlaySystemAnim` drops the ramp. The port
  had no `RSceneObj::UseArticle`: world scene objects had no `RAnimEngine::Handle`, the ramp, hook and chains were never
  drawn and the event only counted a guard. Ported from the PS2 MIPS: `driving/scene_article` (`UseArticle`, the 0x1c6fb8
  lookup, `UseInstanceList`, `InitEffects`, `Close`, the `Render` through `DrawInstanceList`/`DrawInstance`), called by
  `WWorld_CreateSceneObjects` for all 557 Paris scene objects; `Track::cull` draws each Handle copy (`Draw::own`), the
  gProcAnimFunc 0xf2 (the four spinning `007logo`s), the shots' stimuli on scene objects (`shells_env().scene_obj_of`),
  `RenderEffects` of the visible ones, `Smackable::Simulate` asking `AnySystemPlaying`; report line
  `objetos_cena_modelo`. Checked: nf_driving_check part 29 (`--so objetos_cena`, 0 different: 3,038 `UseArticle`, 962
  `UseInstanceList`, 12,019 stimuli/updates, 4,000 `Render` with 4,584 draws; seeds 7 and 123 too), the full check 0
  different (parts 11 and 14 adapted), `--check --verify` 0, nf_tests +5 (1,004 x86 and headless, 1,007 x64), the three
  Paris endings by the documented commands still stage 2 (now 1,018.3 HP), 29 and 10; captures `guindaste_*.png` and
  `partida_guindaste_*.png` in `out/agent_drv_viga/` of the main checkout (the ramp hanging, falling with
  `--fire-trigger 711@2.5`, in the pit; the old exe shows nothing there). Frame cost not measured.
- The Xbox version as a reading reference for the driving port (docs/driving.md section 9; tools only, nothing derived
  from the disc in git): `Driving.xbe` (MSVC x86, built the same day as the disc's `DRIVING.ELF`, no symbols or RTTI) is
  loaded in Ghidra as a flat PE (`tools/xbox.py pe`, `tools/ghidra_xbox.sh`; 7,016 functions with the 639 that only MSVC
  vtables point to) and matched to `DRIVING.ELF` by `tools/xbox_match.py`: 2,332 pairs, 1,823 at confidence >= 2 (~97%
  right when half the string anchors are hidden and re-derived), covering 57% of the bytes of the named game code and 88%
  of the physics. The physics is plain C++ on Xbox with the same `RigidBody` layout and tuning constants, including what
  the PS2 runs as VU0 microcode (the rigid-body step, the lever forces, the visibility curtains) and VU0 macro code
  (`GenerateImpulse`, `ResolveCollision`): an algorithm oracle, not a numeric one (x87/SSE `rsqrtss` versus the VU0;
  64 rigid-body slots versus 48). The render methods' NV2A vertex programs agree with the VU1 programs of the same name
  (checked on `LitGouraud`, `LitTextureEnvmap_Skin`) but only 43 names are shared (128 on Xbox, 108 on PS2; an earlier
  count said ~17). Estimate: 27-41 days instead of 30-45. `default.xbe` (on-foot) is the same Eurocom code and adds
  little to the ported `ACTION.ELF`.
- The nightfire-cxbx study (2026-10-12; docs/cxbx.md; tools only, no game code ported): NightfireResearch's Xbox port
  (runs the original x86, rewrites functions in C++) read as a reference, with the authors' blessing. Their Ghidra names
  of `Driving.xbe` (6,714) and their placements of the SYM names on `DRIVING.ELF` (3,970; their European ELF has our
  layout) are imported through our pairs by `tools/cxbx_names.py` into `out/ghidra_driving` (2,376 new function names,
  71 corrected, 480 globals) and `out/ghidra_xbox` (4,719 names); `xbox_match.py match --cxbx` grows the pairs from
  2,332 to 3,629 (the game code with a confidence >= 2 pair: 57% -> 74% of the bytes). Their C++ and docs of the
  driving engine (physics and world collision, `PBondCar`, the CARP resolvers and world blocks, the `Scheduler`, the
  hand-off page, the render inputs above EAGL, the EA SND library) cut the driving estimate to 20-32 days. On foot,
  the comparison found gaps of ours with gameplay effect (Known gaps item 10) and a list of errors in their reading, all
  checked on the PS2.
