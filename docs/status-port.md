# Status: on-foot game, UI and platform milestones

What is done for the ACTION.ELF port, UI, platform, macOS. Update with each milestone.

_Moved verbatim out of `AGENTS.md` so that file stays short. English on purpose (the in-repo exception to the
Portuguese docs rule, as for AGENTS.md itself). Section names below are cited from code comments and other docs;
`docs/README.md` maps every name to its file._

## Done

- Formats: `FILES.BIN`, level packs, map items, textures, static and skinned geometry, placement,
  object types, skeletons, skins, animation sequences, loadable sections (NIS cutscenes), level catalog.
- Exporters: levels, characters (with skeleton), animation libraries to glTF; web viewer.
- `nightfire.exe`: D3D11 level renderer, any resolution, Hor+ FOV, borderless fullscreen, raw mouse,
  GameFlow state stack and PS2-style logic pacing, entity resolution through the ported hashtable.
- Decompiled and tested: all of `Vec`, `Mat`, `Quat`, `RotMatrix*`, `ATAN2_APPROX`, `PS2Sinf*`;
  the memory manager (`Mem_*`, plus `psiMem_Init/Info`); `hashtable_*` core;
  `GameFlow_GetState/PushState/PopState`, `GS_SetRefreshRate`, `psiGet/InitTimeIn100ths`, `amemcpy`;
  the original level loader: `LoaderLoad`, `LoaderProcess`, `LoaderShrink`, `Loadable*`, all
  `parsemap_*` handlers except `parsemap_create_dynamic_objects`, `parseentity_*`, `build_alloc_*`,
  `Plane_PlaneEq`, `BIN_Get*`, `psiFile*`; `ResetMap_Load`, `ResetMap_GameInit`,
  `GetLevelToLoadFromMovieCode`; `psiCreateMapTextures`, `psiCreateEntityGfx`, `psiResetResources`
  and their helpers (`crc32buf`, `GetMinWidth`, `FillTextureDMA`...); the object core: `LList_*`,
  `control_*`, `Control_*`, `build_FindCel`, `build_LinkToRoom`, `Controls_StraddleTest`,
  `View_RotTransMatrix`, `View_RotTransScaleMatrix`, `View_AddSkyObj`,
  `parsemap_create_dynamic_objects`, `DynamicObject_Create`, `Break_Create`, `Env_Create`; the
  collision core (`Collide_Pick/PickObj/Intersect/Jointy/SphereIntersect/RayIntersect/
  StraddleCels`, `Intersect_PointGeom/RayGeom/CylGeom/CylTriGeom/RayBox/Portal/PointOOBox`,
  `ASH_*` box and triangle helpers, `vecutil_*`, hit heap): spheres, rays and the capsule collide
  with level geometry and with object geometry such as doors,
  `build_link_objects_to_rooms`, `QuickSort` and its comparators; the view module: cameras
  (`Camera_Create/Enable/Reset/Update/CheckLocation/UpdateAll/CreateCameras/CalcViewAngles`),
  portal visibility (`Vision_*`, `ClipPortalWithPlane`, `Cel_ObjectLeftCel`), draw lists and drawing
  (`View_CaptureScene/AddCels/AddObjects/AddForcedObjects/DrawObjList/DrawCelGlist/
  DrawObjectGlist/DrawSky`, `Game_Draw`), `Concat`, `Rand_*`; `Player_Start`,
  `Player_AddNewStartPos`; the whole `Door` module and `build_LinkDoors2Portals`; `Spline_Interp`,
  `Spline_Eval3D`, `KeyFrame_Interp`; the game loop: `GameFlow_Main`, `Game_Run`, `bootup_bootup`
  (partial), `GS_IsPaused`, `Reset_MapLoadSettings`, `ResetMap_LevelToLoad`,
  `control_movement_object_handler`, `control_handle_cel_change`, `Collide_Update`, `Trigger_Calc`,
  `Lights_CalcAmbientLight`, `ClrStep`, `View_SetDrawInNoViews`, `psiPreGame_Run/PostGame_Run`,
  `psiMovieFinished`; the input module (`Input_*`, `StickCompensation2/3`, `MapAnalogStick`); the
  player core: `Player_Init`, `Player_Update`, `Player_SSWalk/SSCrouch`, `Player_Move`,
  `AccelFunc0`, `Player_Aiming`, `Player_ViewClamping`, `Player_MonitorAir`, `Player_HandleJump`,
  `Player_InWater`, `Player_Collision`, `Player_CollisionHandler`, `Player_FeetOnPoint`,
  `Player_DealWithObjHit`, `Player_Activate`, `Player_PositionCamera`, `Player_GetHeadPos`,
  `Player_SetCamMode`, `Player_ChangeSubState`, `Player_StandAtNewPosition`, `Player_InShadow`,
  `Player_SetHealth`, `PlrStat_OkToUpdate`; `Camera_Set/SetUpdator/SetFade/ApplySwing/SetToPlayer`,
  `View_SetDrawIn*`, `MulMatrix0`, `Collide_LineOfSight`, `build_PointOnFloor`,
  `Control_InheritVelocity`, `Control_Plr2Ind`; the animation module (loading, scripts,
  sequences, frame decode and blending, `AnimFrameResolve`, sets, `AnimObjectNew/Update/Delete/
  Draw/InitialPose`, `AnimGetBoneWorldTrans`, `psiBuildMatrixPalette`, distance tables,
  `PlayerAnim*`) and `hashtable_hashcode_to_celglist/celglist_to_hashcode/
  set_object_to_entity_gfx`; the player's weapons (`Player_InitWeapon`, `Upgrade_Weapon`,
  `Player_EquipWeapon/EquipAmmo/InitAmmoWeapons/CheckWeaponsLoaded/WeaponNone`, `Player_RamLoad/
  RamSave`, `Player_SetWeaponAnim/SetWeaponAnimObj/PositionGun/WeaponRecoil`, `Player_Weapon`,
  `Player_WeaponSelect/WeaponChange/WeaponHasAmmo/GetBestWeapon/IsBetterWeapon`,
  `Player_SetFiringAnim`, `Player_WeaponFiring`, `Player_WeaponInitBullet`, `Player_ReloadAmmoType/
  HandleHasNoAmmo/AmmoInGun/RoundToFire`, `Player_GetAimingPoint`, `Player_Zoom`, `Player_AutoAim`,
  `Player_MuzzleFlash`, `Player_ResetWalkAnim`, `AnimScriptAddSpeed/AddReverse/SetPlayDirection`,
  `AnimObjectSetSleeveType`); the whole `Bullet` module (bullets, grenades, mines, homing
  projectiles, casings), `Debris_Update`, `Effect_RicochetProb`, `Rand_FRand_MVar2`,
  `vecutil_cartesian_to_spherical_acc`; the impact effects (`Effect_*`, `Gas_Init`/`gases_smoke`,
  `Swoosh_*`, `Debris_Create*`, `Draw_MuzzleFlash`, `DList_*`), the emitters (`Emitter_*`,
  `ColourGetValue`), `View_SetupRenderModes/2/_Tweak`, `psiDrawParticleList`; the light module
  (`Light_*`, `Lights_CalcClosestLights`, `Corona_Create`, `Flicker_*`), `psiLight_SetLights`,
  `psiPreGameRun`, `psiDrawFogPass`, `psiPostSolid`, `psiSetTweakA`; the AI core: `Drone_Create`,
  `NDrone2_CreateObj`, `Drone_PreLoad_Init/LevelReset/PostLoad_Init`, `NDrone2_PostLoad_Init`,
  `NDrone2_DefaultInit`, `NDrone2_DoModeSettingsOLD/NEW`, `NDrone2_DoTypeSettingsOLD`,
  `NDrone2_GetDroneTypeAttackTypeFriend/GetDTYPENEW/ChangeToAttackMode`, the 33 `NDrone2_init_DMODE_*`
  and `NDrone2_initDTYPE_*`, `behaviour_util_*`, `NDrone2_SetupGroups/AddToGroup/Enable`,
  `Drone_Control`, `NDrone2_PreDroneControl/ControlSTANDARD/PostDroneControl/DoAnimation`,
  `Drone_InitComms`, `Drone_PauseNoDraw`, `Drone_Delete`, `Drone_GetOpponentInfo`, `Drone_DCVfromOBJ`,
  `DroneInit_*`, `DroneFunc_SetAsAttacking`, the drone animation layer (`DroneAnim_*` used by the
  above, `DroneData_*`, `DAnimFunc_Run`, `AnimScriptCallOnEvent/OnStop`, `AnimScriptSetAnimRotation`,
  `AnimObjectSetHeadTracking`), the state machine (`Drone_SM_*`, `NDrone2_ProcessStateMachine`),
  `ApplyMatrixLV`; 25 AI states (`NDrone2_DSTATE_Global/WaitSwitch/Disabled/Idle/Alert/InitPatrol/
  Patrol/CivilianInit/Civilian/CivilianPatrol/ReturnToPatrolPath/CivilianMission/CivilianMissionWait/
  AllyLeadInit/PartyGirlInit/PartyGirl/Death_Anim/DeathByExplosion/Dead/Fade/FadeFast/EnemyRunToPoint/
  DeleteMe/JustStand/WaitForever`) with their routes (`NDrone2_AssignAIPath/InitAIPath/FollowRoute/
  UpdatePatrolRoute/MoveToGoalPosition/FindRunToPoint/ClosestAIPoint/NearestNodeDCV`) and behaviour
  helpers (`drone_behaviour.cpp`: idle/walk animations, patrol talk, alerts to all, death, explosives,
  forced attack, combat music count); the whole `Trigger` module, `Init_SwitchChannels`; the AI navigation network (`AIPath_*`, `AIBounds_*`,
  `AINetwork_*`, `LinkCreep_*`, `Drone_CoverCornerNode/CoverLowNode/AIPoint/AIVolume_*`,
  `Drone_IsCoverNodeUsable`, `Drone_ProcessCoverNodes`, `Drone_PointInAnyAIBox`,
  `NDrone_InitDoorNodes/KickNodes`, `NDrone2_MoveTest*`, `NDrone2_FeetPos/FindCel/NearestNode`); shared AI
  helpers (`DroneAnim_CallAnim/CanDoAnimState/CurrentMoveState`, `Drone_AlertStatusSet`, `Drone_Message`,
  `NDrone2_ObjectIsArmed/GetHeadPos/GetHeadPosOld`, `Drone_IsTalking`, `DroneFunc_GetBonePos/
  SetMissionFailReason`); the AI's vision and perception (the whole `DroneVision` module,
  `NDrone2_FindOpponent/SetOpponent/SetOpponentAimPos/CanSeeObject`, `Drone_ProcessOpponents`,
  `Drone_BuildDynamicAwarePoints`, `Drone_VisibilityForPosition`, `NDrone2_SetupAlertTarget/
  DroneAlertToObject/DroneAlertToPosition`, `DroneFunc_HandleSoundAlerts/ReactionTime/
  CheckAlarmRaised`, `NDrone2_PlaySFX/SpeechSFX`, `DroneWeap_GetWeaponInfo`); the AI's body (the whole
  `DroneMove` module, `NDrone2_Move/Steer/EvaluateObstacle/CanReachGoalPosition`, `SphereSphereSweep`,
  `NDrone2_Collision/DoCollision/DoGravity`, `Drone_FeetOnPoint`, `Drone_CollisionHandler`,
  `DroneFunc_NearPlayerCollision`, `AnimGetCollData`, `AnimObjectIsAiming/IsHeadTracking/SetAiming`,
  `NDrone2_AimTest/DoTracking/DoHeadTracking/DoHeadTrackingBehaviour`, `Hurt_GetDamage/GetType`,
  `Drone_BulletHit`, `NDrone2_DealWithObjHit/HitDamage/DoHitEffects/PunchImpact/BulletImpact/
  ExplosiveImpact/PainTalk/HitTalkExtra`, `DroneFunc_HandleImpact/SendHurtMessage/InjuredTalk`,
  `DroneAnim_LocationImpactAnim`); the AI's weapons (the whole `DroneWeap` module,
  `DroneAnim_PlayFiringAnim`, `NDrone2_CanMoveToRelativePos/SetAngleToObj/BondIsFacingMe`,
  `Drone_ModPlayerHitDamage/ModBulletDamage`, `BOT_getAggressionMul` (the single-player burst size
  uses it), `MulMatrix2`); the AI's combat (`drone_combat.cpp`: `NDrone2_DSTATE_Attack`, the
  combat states 0x57-0x5f, 0x61, 0x66-0x7a and 0x7f, `DroneFunc_FirstAttack/FirstSightState/
  FirstAlertState/AttackNoWeapon/CombatState`, `NDrone2_ChooseCombatMove/EvasiveMove/Can*` moves,
  `NDrone2_MoveToObject`, cover search `NDrone2_FindCover/CoverNodeOK/GetPosForCornerCover`,
  `DroneAnim_SetCombatMoveAnim/GetMoveQuad`, `NDrone2_AttackTalk/SeenPlayerTalk`; the
  cover states 0x8c and 0x93-0x9c with `DroneAnim_CoverAnim/ValidateCoverAnim` and the `CCModes`/
  `LCModes` tables from the ELF, `NDrone2_SetAngleToCover/SlideToPosition`; the snipers 0x29-0x2c,
  `GrenadeThrow`; doors and route-node actions: `NDrone2_ReachedDestNode/OpenDoor/DoorIsOpen/
  FindElevatorDoor/KickObject/MoveTo_RouteNode`, states 0x81-0x84, `DroneAnim_SetScript`; going to
  points and searching (`GoToGoalPosition` and the ally/hostage variants, `AlertToPosition`,
  `SearchArea`, `Investigate`, `EnemyMission`), the reactions to sights and sounds (0x9d-0xa5 with
  `NDrone2_SetSoundAlertRoute/SetDroneAlertRoute/SetAngleToAlert`), the civilian guards
  (`CivilianGuard`, `CivilianDoorGuard` with `NDrone2_SetDronePartner/DoorGuardHandler`), the alarm
  (`RunToAlarm/PressAlarm/DonePressAlarm`, `NDrone2_FindAlarmPoint`) and scared civilians; the ninjas
  (0xa6-0xb3), `SpaceDrake` and the astronauts of 0700001b (0xbd-0xc1), `NDrone2_LogDroneDeath`; the
  impact, stun, taser, dart, smoke, surrender and knock-out states (0x3f-0x43, 0x46, 0x4a-0x55, 0x7b-0x7d,
  `DroneFunc_RecoverTime/AnyoneNear`, `NDrone2_CheckUnsurrender`), the truck driver (0x32-0x35), abseiling
  (0x8e-0x92), running from explosives (0x86-0x88) and a few small ones (`ElevatorJumper`,
  `HoldItRightThere`, `FailMission`, `StandBlind`, `HangUp`), the interrogation (0x39-0x3e), the allies
  who lead or follow the player (0x1d-0x27) with `NDrone2_ReFindMissionPath`, Kiko (0x19/0x1a), the
  hostages and their takers (8-0xf, `NDrone2_SetupHostageKiller/SetupHostageExecute/
  MonitorTalkToMissionObj/TalkToMissionObj`, `DroneFunc_HostageSaved`), the ambush (0x37/0x38,
  `NDrone2_FindAmbushCover`), `CastleChatGuard1` and the test states 0xb7-0xba: every state but the
  bots' and `PlayScript`); the player's damage and death (`Player_HandlePain/CheckForDeath/
  HandleDeath`, `MP_RegisterBulletHit`) and `Camera_Shake`; the whole `Pickup` module
  (`Pickup_Create/Update/Handler/CreateFromSet/CreateSimple/MakeRandomWeaponSet`),
  `Player_EquipKey` and `Check_Target`; the destruction modules: `Break_Update/ApplyDamage/DoBreak/
  Kill`, `ShatterPolyRecurse`, `InitShards/UpdateAllShards/DrawAllShards`, `Destroy_Create/Update/
  CollisionHandler/Smash`, `Hurt_Create/Update`, `Explode_Create/Update/Propagate/Delete/
  CollisionHandler`, `Debris_Create_Loop`, `Drone_BrokenObject`, `Drone_ExplosiveHit`, `Player_Hurt`,
  `control_ClosestPlayerPnt`, `Collide_FilterBullets/GetDamageNObjects`, `GT_ApplyDamage`,
  `Sub_ApplyDammage`, `Sensor/Monitor_ApplyDamage`, and their platform side `psiCreateBreakableData/
  GetTriList/CreateShard/DeleteShard/DrawShard/SetShardRenderStates/FinishedObjectShatter`,
  `GetTextureFromDMA`, `psiFont_SetTexture` (PC); the scene scripts: the whole `Script` module of the levels
  (`Script_Load/Run/Update/Interp/GetInterp/FFwd/Free/Play/...`, every stream start/end, `EventHandler`,
  `CreateEntity`, `KillStream`, `GetSplineWeights`), the script player (all 17 `SP_*`), `Switch_*`,
  `FuseBox_*`, `Sensor_Init`, `NDrone2_DSTATE_PlayScript` and the helpers `Stack_*`,
  `Camera_PushStates/PopStates`, `AnimGetFirstTrans`, `AnimGetNDiscreteObj`, `Player_Disable/Enable/
  Cam2Mode`, `Drone_EnableAll`, `Drone_CoderCreate`, `Input_RumblePause/ClearAllActions`,
  `PS2_ResetFrameCount`; the whole HUD (`HUD_*`, 43 functions) and mission (`Mission_*`, 11) modules,
  `View_3DPoint2Screen`, `Player_AmmoIndex`, `PlrStat_ResetForMission`; the 2D layer: all of `Txt_*`,
  `Font_*` (with `__Font_DrawText`), `Sprite_*`, `Text_*` (both `Text_Init`s), `TextBox_Update`,
  `Text_SendMessage`, `Text_SetupChar`, `CirBuf_Init/Add`, `LList_InsertAt`, `hashtable_set_sprite`,
  `View_DrawSprites/AddSprite`, `psiDrawSprites`, `psiStartSprites/EndSprites`, `Sound_DoSubtitle` and
  the subtitle static constructor; the AI spawners (all of `DroneSpawner_*`, `Drone_PositionVisible`);
  the menu system: `MenuManager_*` (9), `Manager_*`, `Handler_HandleMessage`, `Page_*`,
  `Window_*`, `Process_*`, `LinkedList_*`, `Component_*`, the menu scripts (`Script_*` at 0x002201c8 and
  after), `Label_*`, `Button_*`, `Checkbox_*`, `Scroll_*`, `List_*`, `Radio_*`, `Memo_*`, the `Menu_*`
  core (`__Menu_SendMessage`, `__Menu_Send*`, `Menu_FindControl/GetControl/GetFirstControl/Update/
  InputAction/CreateSprite/...`), `GS_PauseGame/PausePlayer`, `P_PAUSE_Handler`, `C_GCPAUSE_Handler`,
  `P_ENDMISSION_Handler`, `P_NFRESULTS/NFBONUS/NFSTATS_Handler`, `C_LBMSGOPTIONS_Handler`,
  `Menu_CreateOptionBox/UpdateOptionBox`, `Menu_PlayerHasQuitOrRestarted`, `Menu_GetLevelIndex`,
  medals and rewards (`Menu_GetBonus/SetBonus/SetLevelBonus/GetLevelBonuses/HasMedal/GetBestMedal`,
  `PlrStarts_*`, `PlrStats_DoneBetter`, `Set_Upgrade`, `ResetUpgrade`), `Menu_UpdateDefaultCodename`,
  `Menu_ChangeControllerStyle`, `SeparateNumber`, `Timer_Seconds2String`, `Input_RumbleStop`; the pad
  side of the platform: `psiInput_PollDevices`, `psiInput_MapInputs` (the 8 button styles), `psiInput_Init`,
  `MapPlayerToSlot`, `psiInput_RumbleStart/RumbleStop`, `psiStopAllRumble`, `psiFlushAllInput`,
  `psiInputReady`, and `Input_RumbleStart`, `Input_ChangeControllerStyle`,
  `Menu_DisplayControllerStyleList`; the player statistics and score (all of `PlrStat_*`, `PlrStats_*`,
  `PlarStat_*`); the front end's single-player path (`P_LANGUAGE/INTRO/ATTRACT/START/PARISENUM/ESTHERO/MAIN`,
  `C_GONIGHTFIRE/GOMULTIPLAYER/GOCODENAMES`, `C_LANGUAGE`, `P_NFSELECT/NFDFCTY/NFMAP`, `C_SBNFCN/SBNFDFCTY/SBNFMAP`,
  `P_CNSELECT/CNMENU/CNNAME`, `C_SBCNSELECT/SBCNOPTIONS/KEYBOARD/KEYPAD`, `P_PS2MEMCARDINIT`, `C_LBERROPTIONS`,
  `P_FMV/TRAILER/FMVPLAYER/WINGAME/CHEATMEDAL`, `PS2_DoCardFlow`, `Menu_UpdateMessageBox/EnumSaves/FlushEnum/
  PutCodenamesIntoControl/MapDefaultCodename/IsValidCodename/SelectCodenameInControl/UpdateWheel/
  UpdateCodenameWheel/StartIris/PlayIris/ChangePageCloseIris/AddItemsToControl/SelectItemInControl/GetItemFromHash/
  SetNightfireStatus/WillRunMiniMission/RunMiniMission/IsBotGood/PlayMovie/StopMovie/UpdateMovieCounter`), the saved
  profile (all of `LS_*`, `BIN_PushBits/PullBits`) and the memory card (`HandlePS2CardState`, all 23 `MemCard_*`,
  `InitaliseMemoryCard`, `PS2PollMemoryCard`, `psiSaveData/LoadData/SavingData/LoadingData/DeleteData/DeletingData/
  DoBootupCheck/StartSaveEnum/GetNextSave/EndSaveEnum`, `AsciiString2Sjis`, `Ascii2Sjis`, `psiSet/GetScreenPos`);
  the dossier (`P_DOSSIER`, `P_DSRECORDS/DSREWARDS/DSGADGETS/DSWEAPONS`, `C_SBDOSSIER`, `C_SBDSGTSCROLL/DSWPSCROLL`,
  `C_RBDSRECORDS/DSREWARDS`, `Menu_GetObjectUpgradeLevel`), the 18 debug-page cheat checkboxes (`C_CHCH*`) and
  `Player_ZeroG`, `Player_SSScanMode`; the codename's option pages (`P_CNCONTROLS`, `C_RBCONTROL`, `P_CNOPTIONS`,
  `P_CNMPOPTIONS`, `P_CNAVOPTIONS`, `P_SCREENADJUST`, `C_SBSCREEN`, `P_CREDITS`, `Menu_SetupCredits/InitCredits/
  KillCredits`, `Menu_DisplayControllerStyle`), `Menu_SpecialCodenameCheck`, `Menu_UpgradeCheat`, the debug subpages
  (`P_TWEAKS`, `P_TWEAKS2`, `P_NIS`, `C_NIS`, `C_LBPMMAP`), `SFXMusicSetVolume/GetVolume`, `SFXSetVolume/GetVolume`,
  `SFXSetMode/GetMode`, `psiAdjustScreenPos`, `psiRestoreScreenPos`; the sound module (all of `Sound_*` and `SFX*`,
  `Music_Event`, `UpdateMusicalEvents`, `PickRandomStealth/Combat`, the 21 `UpdateMFX_*`, `SoundTrigger_*`,
  `MusicTrigger_*`, `NDrone2_DeathTalk/HandleTalking/PowerstationTalk/BondTalk`, `DroneFunc_DoBondTalk`,
  `Drone_MayhewTalk`, `AnimFacialAppend`), `Hint_Create/Update` and, outside ACTION.ELF, 152 functions of the IOP sound
  driver `SFX.IRX` (`// [irx]` markers); the campaign's objects: ladders, the grapple, wires (rope and zipline),
  creep walls, touch icons and third-person cameras (`Ladder_Create`, `Player_CollLadder/Climb`,
  `Grapple_Create`, `Player_SetGrapplePoint/SSGrapple/GrappleSetRope`, `Wire_Create`, `Player_CollWire/Wire/Zipline`,
  `CreepWall_Create`, `Player_CollCreepWall/Creep`, `ThirdIcon_Create/Update`, `ThirdCam_Create`, `camera_tracking`),
  locks and the Q-Worm (`Lock_*`, `Locks_Init`, `PCQWorm_*`, `Player_UnEquipKey`), camera subjects (`CamSubject_*`),
  gun turrets (all of `GT_*`), the whole `Copter` module with `Intersect_ConeSphere`, and the simple
  scripts (`SS_*`); the faces (`AnimFacialUpdate`, `AnimFacialBlend`, `AnimObjectHeadTrack`, `Drone_AlertStatus`,
  `Ang_RotateToBearing`, `Plane_PutPntOnPlane`);
  the movies' platform functions (`UsingMovie`, `psiStart/StopBackgroundMovie`, `psiDecodeBackgroundMovieFrame`,
  `psiSwapBGFMVFrame`, `changeMaster/InputVolume`, the `*BGFMV*` and `audioDec*` the PC player replaces); the security
  system and the remaining gameplay objects (`Sensor_*`, `Monitor_*`, `SSys_Msg/Monitor/Init/RamLoad`, `Searchlight_*`,
  `Mine_*`, `Shooter_*`, `InverterTrigger_*`, `Apocalypse_*`, `GunImp_*`, `Create_SpaceLaser`, `SpaceLaser_*`,
  `Create_SpaceMissile`, `SpaceMissile_Update`, `Player_SetFlashBang`, `PositionBeam`); the gameplay polish
  (`AnimObjectAimAt`, `AnimGetBoneWorldTrans2`, `Check_AutoAim`, `Player_LaserPointer`, `Player_SetWatch`,
  `Draw_LaserBeam`, `Draw_TaserBeam`, `FractalThing`, `Camera_Shear`, `Env_WaterRipple`, the whole `RB` module (19),
  `Collide_CylinderIntersect`, `Collide_PlaceObject`, `GT_DeployMiniGun`: the Collide module is complete); the
  presentation (`psiFadeView`, `psiPreDraw`, the load screen `ResetMap_GenLoadScreen`, `ResetMap_LevelCode2Img`,
  `psiStart/EndLoadingScreen`, `psiAllocateLoadingBlobs`, `CacheLoadingBlobs`, `ResetLoadingBlobs`; the weather
  `InitDrops`, `UpdateDrops`, `AddDrop`, `DrawDrops`, `Env_Update`, `Env_Reset`, `RainBox_*`, `InitRainBox`,
  `Lightning_*`, `Cloud_Create`, `cloud_update`; the scenery `Ripples_*`, `LeafGen_*`, `Leaf_*`, `Env_Tree_*`,
  `rotor_init/update`, `OneSided_*`, `Env_Breath`, `Particles_*`, `psiCreateParticles`, `psiParticleUpdate`); the
  short on-foot gaps the nightfire-cxbx study found (`ReadTuningVars`, `NDrone2_NavNodeCache`,
  `NDrone2_ControlDTYPE_Zoe/Ninja/Astronaut`, `DroneFunc_HandleExplosives`, `Drone_MessageObjVicinity`,
  `Drone_FellOutMap`, `Rand_FRand_MVar2_Vec`, `Occlude_Create/Update`, `View_DrawGlist`, `Input_Ready`)
  (2116 functions, 79.74% of the bytes; see `python tools/decomp_status.py`).
- Lighting and fog as on the PS2: the VU1 microcode is decoded (`tools/vudis.py`, formulas in
  `docs/formats.md`) and the renderer runs its routines per vertex: the levels' baked vertex
  colours, the tweak as the ambient term, the two nearest lights (`1/d² - 1/r²` times N·D, from the
  game's light list: map radiators, placed lights, shot flashes, flickering lights), the
  environment-map routine, skinned meshes with the first bone's normal, and the fog pass that
  `psiPostSolid` draws (Z-based, per-level colour and `Ps2Far1` from `psiPreGameRun`). V,
  `--debug-shading`, `--no-lights`, `--no-fog` switch parts off.
- Shot effects: muzzle flash, smoke and dust by material, bullet holes on rooms and objects, debris
  and trails with the game's own code; `EffectInfo` comes from the ELF like `weapon_data`. Particle
  emitters (sparks, flames, glows; 18 definitions per level, placed ones in 07000002/14/15/46) are
  drawn as camera-facing sprites. The renderer honours each mesh's own GS state (`ALPHA_1`, `TEST_1`,
  `ZBUF_1` from the packet: additive flash and smoke, subtractive bullet holes, translucent paper and
  glass, soft shadows) and the per-draw tweak colour.
- The ELF's static constructors run in a MIPS interpreter at boot: `weapon_data` and `ammo_data`
  come from the user's ACTION.ELF (95 weapons with a skin, 26 ammo types).
- AI characters exist: every campaign level creates its enemies, civilians and hostages with the
  game's own code (0 to 58 per level at load at difficulty 2, plus 270 spawner templates), with their
  skins, weapons, modes and the idle animation, standing on the floor; their state machines run the
  ported states: most wait for a switch channel (hidden until a trigger turns it on), others stand,
  patrol (following their patrol path's route and turning toward it while the animation walks them),
  act as civilians or die. They
  have a body: a capsule that collides, gravity, steering around each other and the player, head
  tracking and aiming, and bullets hit their joint boxes, push them and send the hit message (health
  only drops in states that handle it). They see:
  the game's vision finds the player, alerts its neighbours and passes shouts and sounds along, so
  snipers aim and fire and enemies attack: they close in on the player, fire standing or crouched,
  reload, dodge, roll, strafe, take cover behind the level's cover nodes, search, react to noises and
  bodies, open doors on their routes, surrender, interrogate, guard doors and run to alarms; ninjas,
  allies, hostages and their takers follow their own states (`drone_combat.cpp`). They shoot with the
  game's own weapon code (`DroneWeap_Fire`: bursts, fire rate, accuracy rules, muzzle flash, casings,
  grenades, melee hits, dropping the gun when they die): in 07000013 the lobby guards open fire within
  5 s (`efeitos marcas` ~95). `nf_loader_check` also drives one burst per armed enemy (`tiros_ia`,
  drone bullets hit the player on 07000011 and 07000012 in the full run, 1 and 3 hits). Triggers work:
  touching, using and channel logic turn channels on, which wakes the drones that wait for them
  (`nf_loader_check` prints `estados_ia=state:count` after 2 s; the screenshot report lists `canais`
  on and `gatilhos`). Spawners work: 79 on the disc in 16 levels (07000001/05/06/08/0a/0b/0c/0d/11/12/
  13/14/15/16/1b/4a) take their groups (270 drones at difficulty 2) off the map at load and bring them
  back during play with the game's own rules (07000001: two of the five yakuza appear at random spots
  when the intro ends, channel 0xb, ~38 s; 0700000c/16 spawn 5-6 right at the start; with their
  channels forced on, 0700000d's spawners refill their groups wave after wave).
- Skinned models: all 582 on the disc decode (`nf_loader_check` `skin=`), the renderer skins them on
  the GPU, and animated objects draw through `AnimObjectDraw` with the game's own poses.
- Faces move: the 63 heads' 22 morph targets (block 0x2B) are summed on the GPU before skinning, with the weights the
  game's own face logic gives (speech and scene face sequences, blinks, expressions by alert level, eyes leading the
  head) and interpolated between ticks; characters turn their head and eyes toward what they look at
  (`AnimObjectHeadTrack`: 07000007's guests look at the player, or at the guard who talks). 07000001's intro NIS:
  Mayhew's mouth opens on the frame his voice starts ("Ah, Mr. Bond", 10.3 s), closes in the 15.0-15.5 s pause, and
  the lower-lip opening correlates with the voice RMS (r = 0.47; `tools/morph.py mouth`). Captures without a face
  are pixel-identical to before; with `--no-morphs` the faces' captures are too.
- HD textures from a PCSX2 replacement pack (`--textures`, key T), matched by reproducing PCSX2's
  texture and palette hashes.
- `nightfire.exe` draws what `Game_Draw` asks for camera 0, starting at the player start. At every
  level's start, against the previous commit (which drew every cel), renders are identical except
  where the game itself differs: the sky now surrounds the camera (with lightning, the sun and the
  rotating sky of `0700001b`), and editor markers the game never draws are gone. Doors are real
  objects placed by their path (identical renders except a few doors that now sit closed in their
  frame instead of at the placement), and transparent/additive draws blend (soft shadows, glass,
  fences). The game loop runs: doors open and close when activated and their rooms show
  through portals.
- You play as Bond (his body is animated and visible from the free camera): mouse and keyboard
  walk, turn, look, jump and crouch with the game's own movement, gravity and capsule collision
  (walls, floors, doors), and E opens doors through `Player_Activate`. Each level gives its own
  weapons; the arms and gun are drawn in first person with the game's animations (draw, holster,
  idle, fire, reload), and the player aims (RMB), switches weapons (the wheel, Z/Q) and gadgets (1-5, G), reloads
  (R) and fires
  (LMB: bursts, fire rate, clip and automatic reload). Bullets fly, ricochet and hit the level and
  objects with the game's own projectile code, leaving flash, smoke, holes and sparks, and the
  shot's flash lights the room and the arms. `nf_loader_check` fires 8 pistol bullets from the
  player's eyes on every level (`balas:`). `nf_loader_check` puts the player in front of every
  unlocked closed door and uses it (`usar=`; ~94% open, the misses are the placement heuristic) and
  reports where the player ends after 2 s standing still (`andou=`, `chão=`). The enemies' bullets
  hurt the player with the game's own rules (difficulty, armour, the level's tuning) and he dies at 0 health
  (07000012: hit from ~6 s and dead at ~15.3 s standing at the start, 41 health and the HUD at 3/7 at 9 s; ~8.4 s
  before `ReadTuningVars`; 0700000d, the old
  example, no longer kills him: its early attackers were spawner templates, now off the map at load).
- Items: every level's ammo, weapons, armour, keys and mission items are real objects (328 on the
  disc at difficulty 2), drawn by `Game_Draw` with the room tint and the near-camera pulse; walking
  over one gives it with the game's own rules (`nf_loader_check`: the player takes 1 to 15 per
  campaign level, the rest are armour he no longer needs or ammo already full) and a dying enemy
  drops its gun, which falls to the floor and can be picked up.
- Destruction: shooting a glass breakable (255 glass objects with 1358 triangles on the disc at difficulty 2) shatters
  it into translucent shards that hang for a moment, fly along the shot and fall (07000001: one pistol
  shot at the display case by the samurai armour makes 135); other breakables fall apart into debris;
  destroyables (189) take bullet damage, swap to their broken model, set their switch channel (after
  their delay) and may explode; hurt zones (64) follow their path when touched or switched on.
  Grenades, rockets and exploding destroyables explode: the camera shakes and the damage spreads to
  drones, the player, breakables, destroyables and other explosives (`nf_loader_check`: a grenade at
  the first breakable of each level breaks up to 14 objects and makes up to ~1300 shards). The explosion's
  own fire, flash, light and smoke come from its effect script (07000016: a hand grenade's fireball
  fills the corridor by the door 5 s after the throw).
- Scripted scenes: every type-7 item of the 36 packs registers (`cenas_fase`), 172 placed script
  players (214 with the switches' and fuse boxes'), 33 switches and 9 fuse boxes are created on the
  real data, and their scripts run with the
  game's own code: switch levers and alarm boxes animate when used (07000009: E on a garage alarm turns
  channel 0x7c on and every alarm on it follows), lifts and props move along their keys (0700004a's
  lift carries the player down the shaft; he no longer falls from the start), fuse boxes register
  their fuses, and the intro NIS
  cutscenes load their section and play with their own camera, characters and props, then give the
  player back at the scene's marker (07000001: Kiko and Mayhew for 35 s, then the ninjas' attack).
  Drones in state 3 play their entry animation script (07000003: a guard searching drawers).
- Text, subtitles and sprites reach the screen: the game's text (USATxt.dat), its three fonts with
  kerning, the subtitle sprites and the cinema borders of scripted scenes, speech subtitles (07000001: from
  ~11 s into the intro NIS, "Ah, Mr. Bond - at last..." in SerpLight with the outline) and the HUD, drawn
  as a separate 2D record in a 4:3 area of the window (full-width elements stretched to its edges).
- HD 2D layer (`--hd-ui`, F4): the HUD, messages and subtitles redrawn at window resolution: text in
  Bahnschrift through DirectWrite (with the game's colours, shadow and outline, wrapping and paging), and
  own SVG replacements for the crosshair, the message band, the 9 mm bullet stack and the gun-barrel health
  gauge (7 spiral blades + ring); other images fall back to the original texture with bilinear filtering;
  optional edge anchoring for wide windows; `--ui-inventory` lists and crops every 2D image. The menus too:
  every piece of the pause, mission-failed, YES/NO box, results and PC option pages is vector (panel with
  bronze frame, gold tab band, dark-red glass and help bar; arrows, slider thumb, checkboxes, highlight; the
  results 007 and corner; the pause silhouette had one until 2026-10-13, when the animated texture replaced it),
  crisp at 3840x2160, and the button symbols follow the device:
  PS2 vector symbols, the bound keyboard keys as key caps, or Xbox buttons (`[ui] prompts`, auto = last
  device used). The menu panel no longer deforms on taller pages (9-slice, also in the original 2D, where
  the game's own pages stay pixel-identical).
- HUD and mission: every level creates the player's HUD with the game's own code and tables (20
  panes in story mode, 7 on by default: ammo, health and armour, the three message panes, lens flare,
  items), and the panes draw every tick through the 2D layer: health and armour (the gun-barrel
  gauge turning red), the ammo count, fire mode and bullet stack, the red hit arrows fading with
  `pain_flash`, the crosshair (aim, scope panes), night vision/X-ray with the battery, the objective,
  info and item messages ("NEW OBJECTIVE", "Press Action to open door", "Picked up 20x 9mm rounds"),
  the blood curtain when the player dies (07000012 at `--wait 16`). The mission module
  runs the objectives (`nf_loader_check`: objectives complete in 07000006, 07000012 and 07000016
  during the game tests; an alarm fails 07000007), and death, failure and success follow
  the game's flow through the real menus (see the next item).
- Menus: the game's menu system runs from the level's menu file, drawn through the 2D layer with the
  game's components, fonts and scripts. Enter pauses the game and opens the pause menu (tabs
  MISSION/OBJECTIVES/CONTROLS/SCORE; continue, restart with a YES/NO box, quit; the objectives list;
  the controller style and look inversion) and closes it again (07000012: `--input "none:1 enter:0.2"
  --wait 2`); death or a failed objective opens "Mission Failed" (REPLAY/QUIT) over the paused game,
  and REPLAY restarts the level warm with `Player_RamLoad` (07000012: `--input "none:17 space:0.3"
  --wait 19.5` shows the menu; `"none:17 space:0.3 none:2.5 space:0.3" --wait 23` gives `recomecos 1`
  and full health); after a mission success the front end shows the results page (score, medal
  target, "Continue / Stats / Dossier"; `--win 1 --shot-level 07000048 --wait 2`) and continue loads the
  next mission.
- Statistics and score: the game counts shots, hits, kills, knock-outs, surrenders, detections, health, Bond
  moments, 007 tokens and the mission time, and the results page, the stats page and the pause SCORE tab show the
  real score, medal target and medal (Modern and Original). 07000012 with one enemy shot down (`--at
  22.49,1.09,19.155,-1.68 --input "none:4.5 pad_ry=-0.6:0.25 none:0.25 lmb:0.1 none:0.2 ..." --win 7.6 --shot-level
  07000048 --wait 2`): 7 shots, 1 hit, 1 dispatched, 14% accuracy, ~50% health, 8 s, 4,599,808 points, platinum
  (the time row pays points x target / seconds, so instant wins score millions, as on the PS2). The 50 "007 Bonus"
  tokens appear once the mission's gold medal is recorded.
- PC options in the pause menu (port-only; this is the Original style, the Modern one is below): OPTIONS opens one page laid out like the pause, with the
  pause's panel at its own size and a tab bar like MISSION/OBJECTIVES/CONTROLS/SCORE (VIDEO, GRAPHICS,
  INTERFACE, CONTROLS, KEYS; AUDIO with the game's volume bars dimmed when the tab fits, which with the
  game's font 2 it does not), each tab a list of rows built from the game's own option controls (the "AV
  Options" volume bar, the On/Off and left/right radios, text buttons, the list with frame and arrows).
  VIDEO sets resolution, display mode (window, borderless, DXGI exclusive fullscreen), VSync and the vertical
  FOV; GRAPHICS render scale 50-200% (supersampling), MSAA 2/4/8x (the fog pass per sample), texture
  filtering (bilinear, trilinear, anisotropic 2-16x), HD textures (DLSS/DLAA a dimmed "coming soon" row);
  INTERFACE the HD UI, HUD anchoring and the options' language (pt/en): applied at run time with "Apply
  changes", with the game's YES/NO box and a 15 s countdown for resolution/mode changes, saved to
  `nightfire.ini` and restored at start (command-line flags win). Also through the HD layer. Exclusive
  fullscreen is implemented but not exercised by captures (they render offscreen and leave the window
  alone).
- Controls: an XInput pad plays through the game's own virtual PS2 pad (its dead zone, curves, aim
  acceleration and the 8 button styles of the pause CONTROLS tab, which now shows each style's button map),
  with rumble from the game's hits and weapons (`Input_RumbleStart`, the vibration option); keyboard,
  mouse, wheel and pad buttons are rebindable (`[bindings]`, defaults = the old keyboard mapping) and the
  options' CONTROLS tab sets mouse/aim/pad sensitivity, dead zone, invert Y for mouse and pad, vibration
  and the trigger layout, with a KEYS tab that rebinds any command by pressing the new key or button
  (conflicts moved or swapped, defaults restorable), all saved in `nightfire.ini`. Keyboard and
  pad work together (the last device used drives the sticks); unplugging the pad in use shows the game's
  "controller disconnected" page. Captures can drive a simulated pad (`--input "pad_ly=1:2 pad_rt:0.5"`):
  07000012 walks ~8.6 m, turns and fires with it; with `fire = f` in a `--config` ini, F fires.
- Mouse in every menu (port-only, the game has no mouse code): hover moves the focus, left click
  selects (rows, buttons, tabs), the wheel scrolls lists and steps sliders and pickers, sliders follow a
  click or a drag on their track, right click or Mouse4 goes back; the Windows cursor shows while the mouse
  is used and hides on a key or pad button; the mouse is free while a menu is open and captured again when
  it closes, and clicks never reach the game (07000012: the pause's tabs and rows, "Mission Failed" REPLAY by
  click restarts with full health, a KEYS row rebinds by click, a slider dragged in CONTROLS).
- Dossier and cheats: the front end's dossier works with the game's handlers (records with the profile's best score,
  Bond moments, upgrades and best medal; rewards appearing with the medals; gadgets and weapons with their images and
  upgrades), from the mission map, the results (also the Modern DOSSIER) and the bonus page; the in-game debug page's 18
  cheat checkboxes are ported (07000012: HUD off, blind characters (alive at 12 s, no shots), fly, zero gravity, all
  weapons...), reachable on PC with `--debug-menu` (F9) since the retail game never shows that page; `--unlock-all`
  gives the default profiles every medal. `Player_ZeroG` makes 0700001b's zero gravity playable (W moves ~6.7 m in 2 s).
- Front end (single player): `nightfire.exe` without `--level` boots into the game's own front end, run by its own
  handlers and drawn in the Original style (also with `--hd-ui`): Press START, the main menu, the campaign's codename
  wheel ("New Codename", "Play without saving", the card's codenames), the difficulty, the mission map (only unlocked
  missions start; a driving mission is skipped with a notice), the codenames page, the on-screen keyboard (pad, keys
  or mouse clicks) and the codename menu; saving and loading codenames go through the game's own card flow (its
  "Saving data..." / "Loading data..." boxes, the overwrite and delete questions) onto `saves\` (`--save-dir`), with
  the same bytes the PS2 card would hold. Verified flows (1920x1080): boot > NightFire > New Codename > JAMES typed
  on the keyboard > saved > codename menu > Save Codename > JAMES loaded > Agent > The Exchange loads; a second run
  with `--save-dir` lists JAMES; 07000005 won > results > bonus > the map with Alpine Escape unlocked > Alpine Escape
  (driving) skipped > Enemies Vanquished and Double Cross unlocked; a codename's mission won from the front end >
  results > "Do you want to save your progress?" YES > the overwrite question YES > the profile rewritten with the
  medal (in both menu styles: the Modern results show both boxes as its dialog). Movies end at once (no video
  module). Capture: `--win 2 --shot-level 07000048:2` after a front-end script that starts a mission. The codename
  menu's option pages work with the game's handlers: Controller Setup (the 8 style names and the drawn pad's labels,
  invert), Advanced Options, Multiplayer Options, AV Options (volumes stored, subtitles, speaker, split screen and
  widescreen stored only), Screen Adjust (stored only), the scrolling credits (578 lines from the ELF) and the "Secret
  Unlocks" codes (checked against the ELF). An option changed there carries into the mission (07000001 with
  `--unlock-all`: subtitles on in AV Options > the intro NIS shows "Ah, Mr. Bond - at last..."; Controller Setup's
  invert flips the pad's look in 07000005), into the saved profile and, with an ini to write, into `nightfire.ini`.
  The debug page's tweaks, "Previews" and level list work too (`--debug-menu`).
- Modern menu style (the default; `--menu-style original` or the INTERFACE row brings the game's style back): a
  design system of its own (docs/design.md: Rajdhani, gold and ember on warm near-black, hairlines, letter-spaced
  caps, motion) drawn with Direct2D at window resolution over the blurred scene, and the PC options built with it:
  PAUSE MENU · OPTIONS tabs with Q/E (LB/RB), categories on the left, rows with dropdowns that open in place,
  toggles, sliders, locked rows, the keys table with PRIMARY/SECONDARY/CONTROLLER cells, a description panel with
  the current value and a render-resolution meter, device-aware prompts (key caps or Xbox glyphs), the 15 s
  confirmation dialog, toasts, and the open/focus/tab/dropdown/value animations. Keyboard, mouse and pad drive
  it and nothing leaks into the game. The game's own menus in the same style, still run by the game's handlers
  (the Modern screens read their state and send the events their controls would): the **pause** with top tabs
  PAUSE MENU · OBJECTIVES · CONTROLS · OPTIONS (RESUME / RESTART MISSION / QUIT MISSION in the large list of the
  reference's main menu, the mission panel with the current objective and the objectives meter; the objectives
  with their status and hints; the game's button layout, Y axis and button map with Xbox glyphs or the bound keys;
  the options as a tab), the game's YES/NO as the kit's dialog, **MISSION FAILED** over the blurred scene with the
  blood curtain (slow fade, tracking opening, the game's reason, REPLAY/QUIT) and **MISSION COMPLETE** (score,
  gold target, medal, stats, CONTINUE/STATS, DOSSIER (the game's dossier, Original)). 07000012: pause → tabs → options → back → resume and
  the game continues; RESTART → YES restarts the mission (`recomecos 1`, full health); death → REPLAY restarts;
  QUIT reaches the front end's mission map like the game's; results → CONTINUE loads the next mission. Captures at
  1920x1080, 3840x2160, 2560x1080 and 1024x576 look clean; with `--menu-style original` the pause, mission-failed,
  results and PC options screens are pixel-identical to before. The Modern options also carry the game's own options:
  GAMEPLAY (auto aim, crosshairs, manual aim and crouch toggle/hold, weapon auto switch, flashing objects, HUD always
  on), subtitles in INTERFACE and the music/effects volumes in AUDIO (heard at once), each with the game's own
  help text (07000012: Crosshairs off in pause > OPTIONS > GAMEPLAY and the crosshair is gone after resuming, `mira 0`;
  07000001 with `--no-subtitles`: Subtitles on in the pause and the intro NIS shows "Ah, Mr. Bond - at last..."); the
  Original page's INTERFACE tab got the subtitles row too.
  The front end's single-player path is Modern too: the game's title art with "Press the START button" and the legal
  text; the main menu with the game's logo (NIGHTFIRE, MULTIPLAYER with the game's "not available yet" box,
  CODENAMES, OPTIONS, QUIT GAME with a confirmation); the codename lists, the difficulty and the mission map (locked
  missions with the padlock, driving ones marked, the best medal, the mission picture, the DOSSIER tab); the codename
  menu opening the Modern options at CONTROLLER / GAMEPLAY / AUDIO; a codename typed on the PC keyboard or picked on a
  Modern key grid (pad, mouse) through the game's keyboard; the memory card's boxes as the dialog; the
  controller-disconnected warning as a Modern overlay. Verified flows (1920x1080): boot > NIGHTFIRE > New Codename >
  JAMES typed > saved > the game's Controller Setup as the Modern CONTROLLER > back > Save Codename > overwrite YES >
  JAMES > Agent > The Exchange loads; a second run with `--save-dir` lists JAMES; won with `--win 2` > Modern results >
  "Do you want to save your progress?" YES > overwrite YES > bonus > the Modern map with the next missions; the same
  path with the simulated pad only (codename Z, Operative); with `--menu-style original` every front-end page is
  pixel-identical to before.
  The last Original pages of the single-player path are Modern too: the **dossier** (RECORDS · REWARDS · GADGETS ·
  WEAPONS over the game's pages, each tab reached through the game's wheel page and iris, the missions on the game's
  radios, the game's images: mission pictures, the 007 medals, the reward cards and portraits, the gadget and weapon
  pictures; back to the map or the results), the **credits** (the game's 578 lines rolling at its pace in the kit's
  type, companies, roles and names by the game's fonts, from a CREDITS row of the Modern main menu, returning by
  themselves) and the pause's **SCORE** tab in single player (the game's mission stats: 07000012 with the `ms.png`
  command above, 3 shots, 1 hit, 1 dispatched, 83 health, 00:07). Keyboard, mouse (tab clicks, row hover, right click back) and pad (X
  on the map, LB/RB, d-pad, B) all drive them; with `--menu-style original` the dossier, credits, pause, SCORE, results,
  map and main pages stay pixel-identical (only the HD layer's square prompt changes: it now shows E).
- Sound (see "Audio"): the game plays its own sounds through its own code and the ported IOP driver, out of
  XAudio2: weapons, impacts, ricochets, casings, footsteps, doors, pickups, explosions, the AI's barks and death screams,
  the map's ambient sounds and sound triggers, the menus' sounds and music, speech (with its subtitles) and the
  interactive music, which follows the game (07000012: the track `MFX_8` from section 13, the instant jump to 15 when
  the guards see the player at ~4.5 s, 12 on death; 07000005 `MFX_1`; the credits `MFX_16`), with the volumes of the
  game's options, 3D panning, the room reverb, pause and scenes as on the PS2. Verified on WAV dumps: 07000001's intro
  NIS (Kiko and Mayhew's speech at -24 to -30 dB RMS over ambience at ~-40 dB, no clipping, the subtitles in step;
  10-34 s: speech and ambience -27.2 dB RMS, the music alone -38.8 dB, 11.6 dB under the speech, the game's own
  levels); 07000012's gunfight (`--wait 14 --fixed-video-hz 60`, remeasured with `ReadTuningVars`, the player alive
  until ~13 s: peaks at 0 dBFS, 329 clipped samples in 14 s, RMS -10.5 to -15 dB in the 8 s of fire, the unclipped
  peak +3.5 dB: the SPU2's own saturation, checked against SFX.IRX, LIBSD.IRX and the EE: the chain has unity gain); a door in 07000006; the front end; the music volume at 35 instead of 70 is 12.3 dB lower (the squared
  formula predicts 12.2); 07000007's guests talk to the player (`--at 42.96,44.2,-71.81,-1.571 --wait 15.95`: the guard
  says "Enjoy the party." with its subtitle, -19.3 dB RMS over ~-26 dB of ambience and music).
- Smooth rendering above 60 fps with the logic at 60 Hz (see "Tick interpolation"): `Game_Draw` runs once per tick
  (the sky spin, lightning, thunder, `GlobalBlur` and its `Rand` draws at the PS2 rate at any refresh rate: 0700001b's
  sky and 0700000a's lightning count the same at 60, 144 and 240 Hz; captures no longer depend on the machine's speed)
  and every video frame is drawn between the last two ticks: camera, rigid objects and skinned palettes matched by the
  draw's owner, cuts in scripted scenes and on teleports, previous-tick rooms and objects kept so the interpolated view
  loses nothing, the 2D always the latest tick. Measured at 144 Hz: 07000012 turning with the pad advances 0.0861
  degrees every frame (60 Hz steps of 0.207 before), 07000013's guard walks 0.0256 m every frame, 07000001's intro cuts
  without blending. Instant mouse look turns the drawn view (and the first-person gun) at once and evenly (0.700
  degrees per frame at 800 counts/s, about 2 degrees ahead of the plain interpolation). Frame cap (off, 30-240) and
  the interpolation and mouse switches in both options pages and `[video]`. CPU cost: ~0.005 ms per video frame and
  ~0.05 ms per tick at 3840x2160 / 240 Hz. `--no-interp` gives the old images exactly.
- RTX Remix study and prototype (docs/remix.md): Remix is viable for this port as an optional Direct3D 9
  fixed-function path through its 32-bit bridge; `--renderer d3d9ff` renders the levels with the same geometry, camera,
  textures, skinning, blending and 2D as D3D11 (differences only in dynamic lighting and fog), produces stable texture
  hashes and a suggested `rtx.conf`. The user's first try under Remix 1.5.2 showed no Remix layer (no logs yet); RTX
  is parked (Known gaps 8b says what to ask for when it resumes).
- The first-person gun and arms no longer clip into walls and props: the depth clear the PS2 `Game_Draw` does before
  list 2 (`psiClearZ`) now reaches both renderers (07000012 and 07000001 against a wall: the gun and arm whole, the
  muzzle flash over the wall; away from walls the images are pixel-identical to before).
- No memory card on PC: the game's card, DUALSHOCK®2 and multitap texts read as PC text ("Saving data. Please do not
  close the game.", "Load failed! Check the save folder and please try again.", "Controller 1 is disconnected.") in
  both menu styles, through a small label-override table checked against the real `USATxt.dat`.
- The on-foot campaign has the objects its objectives need (see "Campaign completion" in the conventions and
  docs/engine.md "Depois do porte"): ladders, the grapple, ropes, ziplines, creep walls, keypad/laser/decryptor locks,
  the Q-Worm, micro-camera subjects, gun turrets, copters and the simple scripts (gates, platforms, rising water), all
  with the game's code. `nf_loader_check` ends with `bloqueios da campanha (fases): nenhum`; provisional placements went
  from 763 to 441 with `inimigos=` unchanged. Its probes climb ladders in 02/03/05/08/0c/0d/16 (up to 8.6 m), ride the
  ziplines of 0c/0d, grab ropes, grapple in 05/0c/0d/11, creep in 0d, burn and decrypt locks, and turn on the objective
  channels of the Q-Worm (0a: 72, 0b: 76), the photos (0c: 28, 0d: 30) and the copter (08: 75); turrets open and fire,
  two are destroyed in 0b; copters attack, flee or explode. Captures (docs/port.md "Campanha a pé"): 07000005's ladder
  27.10 -> 34.63 m, 0700000c's and 07000008's ziplines, the 0c photo (channel 28) and the 0b/0a Q-Worm (76, 72).
- Graphics adapter choice and a benchmark (see "Graphics adapter" and "Benchmark" in the conventions; docs/port.md
  "Adaptador de vídeo e benchmark"): `[video] adapter`/`--adapter` puts the D3D11 device (and Direct2D) on the chosen GPU
  (`auto` = exactly as before), `--list-adapters` lists them, a "Graphics adapter" row in both VIDEO pages (stored by
  Apply, used at the next start); `--bench` prints fps, frame-time p99/p99.9 ("1%/0.1% low"), GPU time per pass from
  timestamp queries, CPU costs and draw counts, in a window or `--offscreen`. Measured 2026-10-10 on this machine
  (d074740 + this work; a fresh ini's defaults with the 2.8 GB HD pack; 8 s each; `python tools/bench_matrix.py`), fps
  average at 1920x1080 offscreen / windowed: on the **Radeon iGPU** (2 RDNA2 CUs; the monitor is on the RTX) 0700000c
  turning 176 / 144 (1% low 108 / 86), 07000014 377 / 290, 0700001b 365 / 292, 07000012's gunfight 319 / 255, the Modern
  pause 186 / 166, the Modern options 203 / 161, the Modern main menu 263 / 205, the title 835 / 521 (1280x720 about
  doubles): **the 60 fps target holds with 2.4x or more**, so no default changed. iGPU time: the 3D scene (0700000c 5.0
  of 5.65 ms), its fog pass 0.5 ms, the Modern blur 1.6-1.8 ms and Direct2D 0.8-1.4 ms. The 0.1% lows under 60 (42-77
  fps in 07000012's gunfight, pause and options) are isolated 15-25 ms iGPU frames in random passes (also with
  `--no-hd`, never on the RTX): the card's, not the port's. A window on the iGPU pays DXGI's cross-adapter copy (18-25%
  fewer fps). The **RTX 5090** is CPU-bound everywhere (1000-5400 fps, 0.03-0.15 ms of GPU per frame; ~1760 draw calls in
  0700000c cost ~0.34 ms to submit). With VSync on (the default) in a window: iGPU 135 fps in 0700000c, RTX 240.0 (the
  monitor). Captures at `auto` are pixel-identical to main (the Modern footer's build hash aside); on the iGPU they
  differ only by rasterisation (at most 0.15% of pixels by more than 8 with `--fixed-video-hz 60`). VSync off now
  really is off in a window (`DXGI_PRESENT_ALLOW_TEARING`; before, the flip model held it to the monitor's 240 Hz).
- Security cameras, monitors, searchlights, mines and the last gameplay objects (see "Security and the remaining
  gameplay objects"; docs/engine.md "Câmeras de segurança, monitores e holofotes"; docs/port.md "Segurança"): with the
  game's code, so alarms no longer come only from guards. 0700000a/0b: a camera that sees the player for 2 s turns its
  alarm on and, through an OR trigger, the ceiling turrets deploy and fire (capture: the turret down and 33 bullet marks
  at 9 s; main: no channel, nothing); 07000014: 12 armed cameras feed the siren and the guards waiting on 0x96 (11
  react in the probe), and E on a monitor shows the group's cameras full screen with HUD pane 16 (the PS2 has no
  render-to-texture: camera 0 takes the security camera's matrix, so the renderer is unchanged); 07000006: the
  searchlights sweep, find the player under their spot, follow him, light the spot (their kind-2 light) and their alarm
  0x37 wakes 27 guards; 07000015: a crossbow bolt sets off a laser mine (Explode_Create, the player 100 -> 59.8 with
  the level's damage tuning, 32.9 before `ReadTuningVars`);
  0700000d: the mounted laser cannon is used, fires, overheats and is left; 0700001b: the station's laser charges and
  fires at the player and the missiles arm and launch. Provisional placements went from 441 to 270 with `inimigos=`,
  the guards and `bloqueios da campanha (fases): nenhum` unchanged. Performance on the Radeon iGPU (1080p offscreen,
  main vs this work): 07000005 293.6/294.7 fps, 07000006 with the searchlights lit 343.6/337.0, 07000014 372.1/376.9 and
  325.7 looking through a monitor.
- Gameplay polish (see "Gameplay polish" in the conventions; docs/port.md "Polimento da jogabilidade"): enemies turn
  their torso so the gun points at the player (`AnimObjectAimAt`: 07000012 with the player crouched, the nearest
  guard's barrel misses him by 0.5 degrees instead of 6.3 with `--no-torso-aim`, and the AI now waits for the barrel to
  point before firing, as on the PS2); the "Auto aim" option works (`Check_AutoAim`: 07000012, five pad shots from the
  same spot, 1 hit and a kill with it on, 0 off and 0 on main; the crosshair snaps onto the crouched guard's chest;
  `nf_loader_check`, with the cones `ReadTuningVars` writes (narrower sideways, range 25): off vs on 0/5 in 07000006,
  0/3 in 0d, 0/1 in 12, 4/5 in 13, 2/4 in 01; 0/5 in each before); the watch laser draws its beam to the lock and
  the watch shows its dial and
  hands at the mission's time (07000008), the upgraded pistols draw the laser sight and its red dot, the taser draws
  its zigzag; underwater the camera wobbles and asks for the screen blur (07000016: submerged, air dropping); the 34
  rigid bodies (Mayhew's paper lanterns, hanging cloth) swing with wind and bullets and take bullet holes (07000003: 3
  shots, 15 degrees, then swinging; main: static and shot through); the dismounted minigun can be placed again
  (`GT_DeployMiniGun` with `Collide_PlaceObject`; 0c, 12, 13 in the probe). Provisional placements 270 -> 235 with
  `inimigos=`, the guards and `bloqueios da campanha (fases): nenhum` unchanged; captures away from these features are
  pixel-identical (with auto-aim off: with it on, the crosshair follows the enemies in view).
- Movies (see "Movies" in the conventions; docs/port.md "Filmes"): the 22 PSS movies play where the game plays them,
  through its own functions: the EA and MGM logos before "Press START", the Esthero clip after it, the attract movies,
  each mission's intro (with the game's subtitles over it) and outro, the making of after the last mission, the trailer
  (Original style) and the animated backgrounds of the main menu's pages (behind the Modern blur, or under the Original
  pages exactly as on the PS2). Decoded by Windows' own MPEG-2 decoder through Media Foundation (nothing downloaded), the
  sound through the SPU2's data input at the game's movie volume, the picture following the audio clock. Verified: a WAV
  dump of 07100001 correlates 0.9998 with the file at 0 samples and gain 0.3051 (BVOL); on the XAudio2 device the heard
  clock runs at 47 978 samples/s within 2.4 ms (median) of a line and the shown frame is always the clock's. Cost at
  1080p: the Radeon iGPU plays a mission intro at 857 fps offscreen / 637 windowed, the Modern main menu over its loop at
  244 / 212; decoding + conversion 0.74-0.87 ms per movie frame on the CPU (0.03-0.12 ms per video frame).
- The port's own MPEG-2 decoder (stage 3b, 2026-10-12; see "The port's MPEG-2 decoder" in the conventions; docs/port.md
  "O decodificador de MPEG-2 do port"): movies now play where Windows has no working MPEG-2 MFT and on macOS/Linux
  (`[video] movie_decoder = auto` falls back to it; `own` forces it); with the Store extension present nothing changes
  (default captures byte-identical to main, also with `mf`). On all 22 movies it gives the same 37,522 frames in the same
  order as Media Foundation, 0 stream errors, max |d| 10 / mean Y 0.027 (PSNR 63.7 dB), all from MF's own IDCT rounding
  near k + 1/2 and its drift along P chains; captures with `own`: the EA logo frame 48 differs in 6.5% of Y (max 7),
  07100001 frame 330 in 0.8% (max 1). 0.55 ms per frame single-threaded (MF 0.15 ms); the colour conversion in SSE2
  (bit-identical) cut MF + conversion from 0.84 to 0.16 ms per movie frame. nf_tests +17 (x86 809, x64 812, headless
  809); the CI's GCC/clang/Apple clang build it and its tests pass there (the macOS run is the portable C++ path).
- Presentation of the campaign (see "Screen fades, screen blur and the load screen" and "Weather and scenery" in the
  conventions; docs/port.md "Esmaecimentos, rastro e tela de carga" and "Tempo e enfeites"): the screen fades are drawn
  where `Game_Draw` asks for them (07000012 fades in from black at the start, `alfa 153` at 0.3 s; REPLAY after death
  fades through camera 6; 07000001's intro fades out at its end and when skipped, then the level fades in), the white
  flash of the quake and the flash grenade with the screen blur's trail (07000016 with `--channel f5`), the underwater
  blur (`GlobalBlur` 0x91), the load screen with the level's picture, the mission name, a tip and the moving blobs
  between levels (shown in a window for as long as the load takes, 0.2-0.7 s here; no minimum hold, as on the PS2), and
  skipping a scene works with Enter/Space or the pad's Start/A as the game allows (not death scenes). The pain flash was
  already there: the PS2 has no red screen, `pain_flash` is the red hit arrows of the HUD. Rain (0700000b: ~120 drops
  live, puddle rings), snow (07000005: 4083 flakes), Paris' billboards, bubbles, the room wind, the lightning beams
  (shown only with a reflickering sky flash: `--force-lightning` to see them), clouds, ripples (07000001's pond),
  falling leaves and animated trees (07000004), rotors, one-sided walls and the breath in the snow are the game's own;
  provisional placements 235 -> 29 with `inimigos=`, the guards and `bloqueios da campanha (fases): nenhum`
  unchanged. The env-map routine 0x2e0 was already in the shader (f654ae6). Captures away from these features are
  pixel-identical to main with `--no-env` (they now draw `Rand` like the PS2, so `Rand`-dependent results shift without
  it); iGPU cost at 1080p: 0700000b 353 -> 204 fps, 07000005 288 -> 252, 0700000c and 07000001 unchanged.
- The port builds as 32-bit x86 (the default and the reference) and, since 2026-10-12, as 64-bit x64 (`build.bat
  Release x64`; stage 1 of the macOS port, see "Two builds" in the conventions and docs/port.md "64 bits"): game
  structures keep their PS2 layouts with `P32`/`F32` fields holding offsets into a 4 GB window from `__ImageBase` (the
  image plus an arena with the game heap, `operator new` and the game stack). The x86 build is unchanged (every check
  and capture identical to main). x64 passes every check: `nf_tests`, `nf_level_check`, `nf_driving_check` and
  `nf_driving --check --verify` identical to x86 (bar the process memory); `nf_loader_check` identical to x86
  (addresses masked); the 16 reference captures pixel-identical (reports equal bar timings), as are a movie frame, a
  14 s gunfight WAV and a saved codename. Comparing x64 tick by tick against an x86 build compiled with `/Gv` (no x87;
  an experiment) found
  two x64 bugs (`rd<T*>`/`at<T*>` reading 8 bytes from 4-byte pointer fields) and two stack-garbage reads of the
  original that x64 exposed (the turret barrel's `RotMatrixZ` matrix, a pose-less drone's dropped weapon), all fixed;
  what remains between x86 and x64 is the x87 precision of x86's `float` returns (1-ulp internal differences that reach
  no check output and no capture pixel). `--bench` at 1080p: the same on the Radeon iGPU (GPU-bound: 0700000c 237 vs
  236 fps offscreen), about 1.6x faster on the RTX 5090 (CPU-bound: 2690 vs 4393 fps). The x64 process commits ~0.8 GB
  more private memory, nearly all in the 64-bit graphics driver's 32 MB blocks (the arena holds ~90 MB; the capture
  report's `arena` line, x64 only).
- Easy install (user request, 2026-10-12; see "The user's disc" and "Release zip" in the conventions; docs/port.md
  "Instalação fácil"): the game reads the user's disc from an `.iso`, a DVD drive (or the mounted image), the extracted
  folder or a single-file personal copy (the exe with the disc appended, 1,909,214,396 bytes with the movies; Windows 11
  runs it as x86 and x64, the first start a few seconds slower while Defender reads it), found on its own or chosen on a
  Modern first-run setup screen (stored in `[game] disc`). `nf_disc_check`: the ISO's 177 files equal the extracted copy
  and the mounted drive byte for byte; `nf_level_check`/`nf_loader_check` give the same output from the ISO; captures
  (07000012 at 2 s and 9 s, 07000001 at 11.7 s, the Modern and Original main menu, a movie frame, a mission intro, their
  WAVs) are pixel-identical from the folder, the ISO, the drive and the personal copy, and the folder ones identical to
  main. The release zip (`tools/make_release.py`) was unzipped into a clean folder outside the repo, pointed at the ISO
  through the setup screen and captured.
- Pre-game launcher (user request, 2026-10-12; see "The pre-game launcher" in the conventions; docs/port.md "Instalação
  fácil"): the setup screen became a launcher shown at every normal start with PLAY focused (Enter starts at once), with
  the disc, resolution, display mode, VSync, menu style, HD 2D layer and "Show at startup" (Shift brings it back when
  off); PLAY stores the changed keys in `nightfire.ini` and the game opens with them. Any command-line run skips it, so
  x86 stayed identical to main: nf_tests (785, the 779 of main with the two setup tests rewritten and 6 new), nf_level_check
  35/0, nf_loader_check 36 packs 0 differences and identical with addresses masked, captures (07000012 at 9 s with
  `--fixed-video-hz 60`, the Modern pause, the Modern and Original main menu, the Modern options) pixel-identical (reports
  differ only in wall-clock fields), `check_platform.py` 0, the headless build's nf_tests 785/0 and x64's 788/0. A real
  window (scratch `--config`/`--save-dir`): the launcher got the focus by itself, Enter opened the front end (Press
  START), and with `[ui] launcher = 0` the game started directly unless Shift was held.
- Platform interfaces and backends (stage 2 of macOS, 2026-10-12; see "Platform interfaces and backends" in the
  conventions and docs/port.md "Plataforma: interfaces e backends"): every Windows-specific piece sits behind a
  platform-neutral interface (`platform/os.h`, `keys.h`, `window.h`, `entry.h`, `file_dialog.h`, `gamepad.h`,
  `audio_device.h`, `movie_decoder.h`, `image_io.h`, `crash_report.h`, `arena.h`, `compiler.h`, `crt_compat.h`;
  `render/renderer.h`, `gpu_adapters.h`, `remix_d3d9.h`; `driving_app/drv_renderer.h`), with the Windows backends using
  the same APIs as before; `src/app/app_main.cpp` is the neutral loop and `platform/entry_win32.cpp` the `wWinMain`.
  `tools/check_platform.py` and nf_tests guard the separation; `build.bat Release headless` builds the neutral code and
  nf_tests with null backends and no Windows API (779 tests pass). Windows behaviour is unchanged in both builds:
  in x86 and x64 nf_tests passes (main's tests and 3 new) and nf_level_check, nf_loader_check, nf_driving_check,
  `nf_driving --check --verify`, nf_disc_check, 21 captures, both WAVs and the d3d9ff captures are identical to main
  (PNG and WAV byte for byte; the
  x64 `arena` line differs by two fixed start-up allocations, the objects behind the `Window` and `Renderer` facades),
  and `--bench` on the Radeon iGPU is within noise (0700000c 244-246 fps, 07000012 445-464 on both builds).
- macOS/Linux headless build and CI (stage 3a of macOS, 2026-10-12; see "macOS and Linux headless build" in the
  conventions and docs/port.md "macOS: compilação e CI"): the shared code builds with Apple clang 15 and GCC/clang on
  Linux; the POSIX backends (`os_posix.cpp` with the arena window, `arena_posix.cpp` with the game stack in a pthread,
  `crash_report_posix.cpp`) run the 64-bit P32 scheme off Windows; `.github/workflows/portable.yml` (push to
  `ci/portable`) builds and tests on Linux x86_64 (GCC and clang) and then macOS 14 arm64 (an M2 Pro VM, 5 cores):
  nf_tests 793/0 on all three, `check_platform.py` clean, the Python self-tests pass on macOS. What GCC/clang found:
  P32 pointers derived from the 1-byte image symbol (`_FORTIFY_SOURCE` abort; fixed by `nf::p32_window_base()`), `alignas(4)`
  globals declared without it (clang `movaps` crash), a `P32 ? literal` conditional printing 4 bytes (`HUD_Describe`),
  a recursive `std::pair` in the JSON, `\` in two path joins and one test. Determinism: `tests/test_determinism.cpp`
  digests (PS2 float maths, 600 frames of driving physics, IEEE float without FMA, round-toward-zero; informational:
  fmath, EFU, game vecmath) are identical on Windows x86/x64, Linux GCC/clang and macOS arm64 (all seven, libm ones
  included). The macOS runner has no default Metal device but `MTLCopyAllDevices` gives the "Apple Paravirtual device"
  (family Mac2, MSAA 4x, no stage-boundary counters) that compiles MSL at run time, runs compute and renders offscreen
  correctly. CI cost of this stage: Linux 33 min over nine runs, macOS 2.1 min over three (ccache: under 2 min per full run).
  Windows unchanged: MSVC compile/link lines identical to main for x86, x64 and headless; nf_tests (785/788/785 on main,
  +5 determinism tests here, 0 failures), nf_level_check, nf_loader_check (addresses masked), nf_driving_check and the
  07000012/07000001/Modern-pause captures identical in x86 and x64 (same build hash). Next: 3c (window, input, entry
  with NSApplication; decide main-thread stack switch vs game thread), 3d (Core Audio, ImageIO; the MPEG-2 decoder
  is done: stage 3b, the port's own), 3e (Metal).
- macOS backends (stage 3c of macOS, 2026-10-12/13; see "macOS backends" in the conventions and docs/port.md "macOS: os
  backends"): the macOS `nightfire` compiles, links and runs in the CI (the window, keyboard, mouse, wheel, borderless
  fullscreen, GameController pads, Core Audio, ImageIO, the file picker, `/Volumes` discs and `.cdr`, the ini and saves
  in Application Support), with the non-drawing renderer (black window) until Metal (3d). The game thread / main
  thread split works on macOS 14 arm64: `nf_window_smoke` opened a 640x360 window with focus, resized it to 800x450,
  went borderless 1920x1080 and back, read the monitor (1920x1080, 1 mode on the VM) and the layout (`;` = U+003B);
  the launcher captured without a disc (no personal-copy row); the runner even has an audio device (16 x 480 frames
  consumed in 200 ms). nf_tests: Windows x86 817, x64 820, headless 817 (main 809/812/809: +8, 0 failures), Linux 820,
  macOS 822 (the 2 macOS-only ones); the Windows `nf_tests` checks `xmath_compat.h` against the SDK's DirectXMath (sin,
  cos and the projection bit-identical, the view within 1e-6). Windows unchanged: the MSVC compile lines of every
  existing object identical to main in x86, x64 and headless (the only new object is `test_macos.cpp`),
  `nf_level_check` 35/0 and identical, `nf_loader_check` identical (addresses masked) in x86 and x64, the 07000012
  gunfight at 9 s with its WAV, the Modern pause, the Modern main menu and the launcher pixel-identical in x86 and x64
  (same build hash), `check_platform.py` 0. CI: runs `38330829413`, `38331442176` (the final code) and `38331794578`
  (comments and docs) green on all three jobs (the first `38330389299` stopped at Linux on three `P32 ? literal`);
  macOS used 2.75 min (1 min 23 s, 41 s, 41 s; 40 billed), Linux 11.8 min. Left for later: vibration (Core Haptics), a raw
  mouse delta (`IOHIDManager`), the `.app` bundle (stage 4, done since), real hardware checks (keyboard layouts, mouse feel,
  trackpad notch size, pads, speakers).
- Metal renderer (stage 3d-A of macOS, 2026-10-13; see "Metal renderer" in the conventions and docs/port.md "macOS: o
  renderizador Metal"): the macOS `nightfire` draws with Metal everything the D3D11 backend draws (meshes, skinning,
  face morphs, the VU1 routines, GS blend/alpha/Z per part, fog, the list-2 depth clear, particles, shards, 2D with
  9-slice, fades, screen blur, the Modern blur, the movie layer, the load-screen snapshot, port images, DDS BC1-BC7,
  render scale, MSAA 2/4/8 with per-sample fog and alpha-to-coverage, texture filters, VSync on the `CAMetalLayer`),
  the adapters by `MTLCopyAllDevices`; the vector 2D goes through `render/ui_vector.h` (its CoreGraphics backend came with stage
  3d-B; until then a null factory kept the Modern menus and the HD layer off, like Windows without Direct2D). `nf_render_check` (29 synthetic scenes, D3D11 references in `tests/data/render`) passed on the first macOS
  run: every scene 35.8-66 dB PSNR against the RTX 5090's D3D11, within the Radeon iGPU D3D11's own envelope (36.3-67
  dB), 0 Metal API validation errors, the real-window drawable path identical to offscreen, `read_texture` and the
  env/coverage part counts equal. Windows unchanged: MSVC compile lines identical to main (0dfa630) for every existing
  object in x86, x64 and headless (new: the `nf_render_check` objects), nf_tests 817/820/817, `check_platform.py` 0,
  `nf_level_check` 35/0, `nf_loader_check` identical (addresses masked) in x86 and x64, and 07000012 at 9 s with its WAV,
  07000001 at 11.7 s, the Modern pause, 0700000c at 200%/MSAA 4x/aniso16 and the 07370048 movie frame byte-identical to
  main in x86 and x64. CI: runs `38336607116` (Metal green the first time; cancelled after the smoke by a push),
  `38336691079` (with `MTL_DEBUG_LAYER=1`) and `38337432012` (the final code with main merged) on macOS, `38336102155`
  stopped at the Linux link; macOS 2.6 minutes (40 billed) out of the stage's 20. Left: the vector backend (3d-B, done: next item), the per-phase GPU times, and what only a real Mac
  can confirm (performance, Retina, VSync/ProMotion, occlusion, AMD/Intel Mac GPUs).
- Vector drawing on macOS (stage 3d-B, 2026-10-13; see "Vector drawing off Windows" in the conventions and docs/port.md
  "macOS: o desenho vetorial"): `render/ui_vector_cg.mm` draws the Modern menus and the HD 2D layer with CoreGraphics
  and CoreText on the CPU, with the port's SVG reader (`core/svg.h`: the 61 SVGs of `hd_ui/svg` then, 60 since the
  pause silhouette left on 2026-10-13, read with nothing ignored; painted with Direct2D primitives on Windows they
  match Direct2D's own SVG reader within 0.87 mean difference).
  Compared in the macOS CI against Direct2D references of 17 synthetic cases (`tests/data/vector`, 1.7 MB): lists and
  the eight Modern screens at 1920x1080 0.06-0.75 mean difference and at most 0.98% of pixels over 32, every text and
  glyph ink box within 1 px (the Menlo mono strip 13), the HD texts 4.90 / 4.45% (DIN Alternate in place of
  Bahnschrift, boxes within 8 px), the SVG sheets 0.25-0.55; the `measure` widths of 150 Rajdhani texts equal (0.00%).
  Through the facade (`nf_render_check`, composed by Metal): the Modern pause 34.3 dB PSNR and the HD batch 27.5 dB
  against Direct2D on D3D11 (Direct2D on the Radeon: 53.6 and 54.2; without the layer 12.7 and 19.8). CPU time on the
  CI's virtual Mac for the Modern pause: the whole list 14.4-14.7 ms at 1080p and 22.8-24.4 ms at 1440p (only when the
  screen opens or changes tab), then 1.4-1.7 and 2.3-2.6 ms per animated frame, 0.015 ms for an equal list. CI: runs
  `38336294027`, `38337484570`, `38338108766`, `38339334044`, `38339856731` (the final code) and `38340463898` (the
  docs) green on all jobs; macOS 5 min 25 s (70 billed) out of the stage's 20 minutes; macOS nf_tests 832/0. Windows unchanged: MSVC lines identical to
  main (8785846) for every existing object in x86, x64 and headless (new: the `nf_vector` lib, two test files,
  `nf_vector_check`, `vector_cases.cpp` in `nf_render_check`), nf_tests 827/830/827 (+10), `check_platform.py` 0,
  `nf_level_check` 35/0 and identical, `nf_loader_check` identical (addresses masked) in x86 and x64, the D3D11 conformance scenes byte-identical to their references, and the Modern pause, options, main menu, launcher, HD layer at 4K (with and without `--fixed-video-hz 60`) and weapon wheel captures byte-identical to main in x86 and x64 (same build hash). Left: see Known gaps 7.
- macOS package and install (stage 4 of macOS, 2026-10-13; see "macOS package and install" in the conventions and
  docs/port.md "macOS: o pacote e a instalação"): the macOS `nightfire` is the universal `Nightfire PC.app` (arm64 +
  x86_64, macOS 11+, `org.nightfirepc.port`, the version from `git describe`, the port's own 007 icon, the `hd_ui` in
  `Contents/Resources`), with a `nightfire.log` for testers in `~/Library/Application Support/Nightfire PC/` (header with
  version, macOS, model and GPUs; stdout/stderr and the crash report copied, the home folder as `~`), and the CI builds,
  signs ad hoc, tests and uploads the Mac zip (`Nightfire-PC-mac-<git describe>.zip`, 4.7 MB: the `.app`, the English
  install guide `tools/release/README-mac.txt` as `README.txt` and `LICENSES-mac.txt`) as the `nightfire-pc-macos`
  artifact; nothing published. CI: run `38343662753` green the first time, `38344609337` failed on the log test's
  stream order (fixed: the log starts a new line when the stream changes), `38344978830` green with main (15a55d2)
  merged; macOS 6 min 4 s over the three (70 billed). On the CI's virtual M2: nf_tests 851/0 in arm64 and in x86_64
  through Rosetta with the determinism digests equal to Windows in both, the 32 conformance scenes within limits in both
  halves (identical numbers but the CPU-drawn `modern_pausa`, 34.25/34.24 dB; the launcher captures of the two halves
  differ by no pixel over 8), the zipped app opened through LaunchServices (cwd `/`) drew the launcher byte-identical to
  the build's and wrote its log, and through Rosetta too; the zip's `hd_ui` is exactly `make_release.tracked_hd_ui()`
  (69 files). Windows unchanged: MSVC compile/link lines identical to main (15a55d2) in x86 (327), x64 (340) and headless
  (288), nf_tests 845/848/845 (+2 neutral tests), `check_platform.py` 0, `nf_level_check` identical, the 07000012
  gunfight PNG and WAV, the Modern pause, the Modern main menu and the launcher byte-identical to main in x86 and x64 (x64
  = x86, the gunfight's `arena` line equal), and the Windows zip the same 77 files with the same bytes. Left: see Known
  gaps 7.
- `nightfire.exe` calls `Mem_Init` at boot like the PS2 `main`; nothing allocates from the heap yet.
- The guided missile steered by the mouse (user report, 2026-10-14: "in The Exchange the guided missile does not move
  against the helicopter"; see "Input"): the Sentinel's "Guided" missile (07000008, the copter fight around the
  Sentinel's room and balcony) always flew and turned with the pad and the arrow keys, but the mouse only turned Bond's
  invisible body (`Player_Update` in substate 10), so on mouse and keyboard it went straight. Now the mouse steers it at
  the look sensitivity, at most as fast as the full stick (pi/128 rad per tick, a 0.25 s backlog), and the body stays
  put as on the PS2: from the balcony a 0.15 rad mouse turn puts the copter in the Redeemer ring and the missile hits it
  (`dano 101/448`). Pad-only and mouse-free captures are byte-identical to main.
- PC-standard keyboard and mouse (user request, 2026-10-10; see "Input"; docs/port.md "Controles" has the table): Esc
  pauses (and is back in menus, closing the pause at its top in both styles; the mouse is released by the menu, and in
  the free camera or when no menu opens), R reloads without using anything (07000005: clip 4 -> 7), the wheel switches
  weapons and zooms while scoped (0700000c's rifle 3.16 -> 6.16 with three notches), 1-5 pick the n-th gadget
  (07000005: taser, laser, grapple, micro-camera), G cycles gadgets, MMB/X is the fire mode, N the vision, Tab holds
  the weapon wheel. The mouse sensitivity moved to CONTROLS (with aiming sensitivity and invert Y) with a logarithmic slider
  for 400-3200 DPI mice and the cm per turn; the keys category is KEY BINDINGS; invert controller Y is in CONTROLLER.
  Old `[bindings]` entries are kept.

- Modern aiming and the weapon wheel (user decisions, 2026-10-10; see "Modern aiming and the weapon wheel"; docs/port.md
  "Mira moderna e roda de armas"; docs/design.md "A roda de armas"): with keyboard and mouse (`[game] aim_style = auto`)
  holding RMB raises the gun to the eye in ~0.17 s with its sights on the screen centre (14 gun skins measured from the
  game's own geometry by `nf_loader_check --miras`), a light 1.25-1.35x zoom, the crosshair hidden and fixed at the
  centre, the arms lowered so the forearms rise to the hands; scoped and zoom weapons enter the game's scope or zoom
  view, whose zoom is now drawn (it was ignored: `lod_scale` never reached the PC projection) with black side bars in
  wide windows; the pad keeps the game's own aim (captures without RMB, with the pad, in scenes and menus are
  pixel-identical to main, the Modern footer's build hash aside). Holding Tab (L3) opens a Modern radial wheel (weapons
  outside, gadgets inside, names and ammo from the game) over the game in 25% slow motion (15 ticks per second,
  interpolated: one tick every 4 frames at 60 Hz, alpha continuous; sound in real time); releasing picks through the
  game's own switch path (07000012: the Raptor -> unarmed, the holster and draw animations play). iGPU at 1080p with the
  wheel open: 353 fps offscreen, 311 in a window (365/327 closed). `nf_loader_check` unchanged (36 packs, 0
  differences, the same `inimigos=`), `nf_level_check` 35 levels, 0 unresolved.
- Weapon wheel polish and alpha-to-coverage (user request, 2026-10-11; see "Modern aiming and the weapon wheel" and
  "PC options in the menus"; docs/design.md "A roda de armas", docs/port.md): the wheel has fixed-size slots (8 outer of
  45 degrees, 6 inner; 12/16/24 and 8/12/16 with more), the owned weapons from the top and the rest as subtle empty
  glass, a refined hover (gold rim, corner ticks, gold gradient, ember glow) instead of a gold half-ring, and a picture
  per weapon and gadget: the front-end dossier's images decoded from FILES.BIN at boot, cut out of their green radar
  disc and drawn in one warm tone (gold when pointed); the prompt sits in a dark pill (the black bar beside it was the
  scene's wall-panel plinth). Readable at 1920x1080, 3840x2160 and 1024x576 with 2, 5, 10 and 38 (cheat) items; iGPU
  1080p with the wheel open 343.8 fps offscreen / 315.1 window (the old wheel 344.5/309.8). With MSAA, the alpha-tested
  opaque cutouts (07000001's intro bamboo, the plants) use alpha-to-coverage: the 1x shape kept whole, the edges and thin
  leaf tips smooth; captures without MSAA pixel-identical to main; iGPU cost within noise.

- Per-level tuning and the on-foot gaps of the nightfire-cxbx study (2026-10-12; "Per-level tuning" and "AI characters"
  in the conventions, docs/cxbx.md 3.1): `ReadTuningVars` (checked against the ELF in the interpreter for 83 level
  codes), `NDrone2_NavNodeCache`, the Zoe/ninja/astronaut controls, the raw-byte AND of `Mission_MonitorObjectives`,
  `Rand_FRand_MVar2_Vec`, `DroneFunc_HandleExplosives`, `Drone_MessageObjVicinity`, `Occlude_Create/Update`,
  `Drone_FellOutMap`, `View_DrawGlist` and `Input_Ready`, each from the PS2 MIPS with tests (nf_tests 828 x86, 831
  x64). What changes in play, all as on the PS2: the damage the player takes (07000012 at Agent x0.6 instead of the
  `.data`'s x1: standing at the start he dies at ~15.3 s instead of ~8.4 s; 07000015's mine 100 -> 59.8 instead of
  32.9), the guards' accuracy (x0.8 in 07000012 instead of x1) and the head shot (x10 instead of x100), the auto-aim
  (narrower sideways and range 25: 07000012's five pad shots still 1 hit with it, 0 without; the start of 07000012 no
  longer locks onto a guard at 9.4 m, which moves the crosshair in captures with auto-aim on), A* routes to the player
  (the AI's behaviour in the probes moves: 07000006's searchlight alarm wakes 20 guards instead of 15, run alone), the
  camera shake (07000016's quake moves the camera
  ~1.5 cm per frame) and the `Rand` sequence after any shake (3 more draws per tick: the probes that run after the
  grenade probe see another sequence, e.g. 07000012's copter fires 40 shots instead of 3 before it is beaten, and
  0700000a's decryptor opens 1 lock of 3 instead of 2 of 2). `nf_loader_check`: 36
  packs, 0 differences, x64 identical to x86 (addresses masked), the auto-aim, AI-shot, copter, lock and searchlight
  probes changed as above (per level, run alone, they differ only where the tuning, the routes or the shake act; in the
  full run the `Rand` state carries the differences to later levels). Captures with no AI or damage are byte-identical
  to main (the Modern main menu, the fade-in, a movie frame, 07000013's lobby, 0700000a's security camera, 07000007's
  guests; the options, the Original pause and 07000012 at 2 s with `[game] auto_aim = off`), and every capture of x64
  equals x86's.
- The animated pause background (2026-10-13; see "The animated pause background" in the conventions; docs/port.md "O
  fundo animado da pausa"): `psiDecompressWoman` and the texture preparation of `CreateSpaceAndPackTextures` from the PS2
  MIPS, with a per-frame texture update in the renderer facade (`Renderer::update_texture`: Direct3D 11 and Metal; the
  `textura_trocada` conformance scene, Metal 53.75 dB against the D3D11 reference, the Radeon 54.0). The Original pause
  (and end mission) shows the PS2's woman in the fire at 30 frames per second, 348 frames a loop (07000012: frame 28 at
  2 s and 88 at 4 s, with and without `--hd-ui`); the HD layer's static silhouette SVG is gone. Everything else is
  byte-identical to main: 07000012's gunfight at 9 s and its WAV, 07000012 at 2 s, 07000001's intro NIS at 11.7 s, the
  Modern main menu, a movie frame, the Modern pause (2, 2.5 and 4 s); x64 identical to x86 (those and the Original
  pause captures). nf_tests 843 x86 / 846 x64 / 843 headless; `nf_level_check` 35/0; `nf_loader_check` as main
  (addresses masked) but for `hd=` +1 in each level (the user's PCSX2 pack has the black fire-palette texture the PS2
  shows before the first frame, never the stored image) and `psiDecompressWoman` gone from the stub lists, plus the new
  summary line; x64's identical to x86's.
