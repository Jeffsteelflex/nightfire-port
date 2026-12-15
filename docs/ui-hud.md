# HUD, mission, 2D layer and HD 2D layer

HUD panes, missions, the 2D sprite/text layer, the optional HD 2D layer.

_Moved verbatim out of `AGENTS.md` so that file stays short. English on purpose (the in-repo exception to the
Portuguese docs rule, as for AGENTS.md itself). Section names below are cited from code comments and other docs;
`docs/README.md` maps every name to its file._

- HUD and mission (`engine/hud.h`, `engine/mission.h`, `docs/engine.md` "HUD e missão"): `BLData::hud`
  is a `HUDINFO_tag` (0x2c8 bytes, heap): the crosshair sprite and 22 panes (`HUDPANE_tag`, 0x20
  bytes: create description, extra words, sprite array, update function, x/y/w/h, sprite count,
  `state` at +0x1a (`HUD_State`), `enabled` at +0x1c, `valid` at +0x1f; the byte `Player_HandleDeath`
  reads at +0x1a4 is pane 0xc's `enabled`). `HUD_Init` walks `PaneList` (`MPPaneList` in multiplayer):
  0 ammo, 1 health/armour, 2-4 and 21 message panes, 5 air, 6 sight, 7 night vision, 8 lens flare,
  9 Redeemer, 10 RC car, 11 spy camera, 12 blood curtain, 13/14 MP score and radar, 15 X-ray, 16
  security camera, 17 OICW, 18 Ronin, 19 laser, 20 space station; each pane's create function makes
  its sprites from `SpriteInfo`s and its update runs every tick (`HUD_Update`, from `Player_Update`).
  The static tables (`PaneList`, the pane descriptions and sprite infos, `CrossHair`,
  `HUDCrossCoords`, `BulletImg.189`, `TexUV.291`, `MissionData` with its objectives, the menu's
  `sp_level`) come from the ELF in `game/hud_tables.cpp` (`init_hud_tables`, called by
  `install_game_tables` and `nf_loader_check`): it runs the HUD's static constructor (it builds four
  message panes in .bss), copies the panes reachable from the two lists into `HudPanePool`, their
  sprite infos into `HudSprInfoPool` and the font format strings into `HudFormatPool`, and resolves
  create/update pointers through `Hud_ResolveCode` (an unported one is an error). The panes' sprites
  are the 2D layer's (`sprite`/`SpriteInfo`, `Sprite_Create2`; the HUD's "mode" byte is
  `sprite::priority`, -1 hides) and `Game_Draw` draws them like any other sprite. `HUD_Describe` turns the panes into the
  screenshot report line `hud paineis 0,1,... vida H (lit/7) colete A (lit/8) municao C-S sangue F
  (arrows) mira X cortina E/S`. Missions: `Mission_Init` (from `ResetMap_GameInit`) finds the level in
  `MissionData` (base map = the mission's first level, order) and resets this and later levels'
  objectives; `Mission_Update` (in `Game_Run`) runs `Mission_MonitorObjectives` (reveal, complete,
  "don't let it happen" objectives with flag 2; channel 99 = failed, 100 = all done; quirk kept: "all done" ANDs the
  raw channel bytes, so a channel holding an even value counts as not done) and the end
  flow: channel 0x62 (death) -> status 3, 1 s; channel 99 -> status 2, 5 s; channel 100 -> status
  6, 4 s, then `ResetMap_LevelToLoad(LevelToEndTo)` (the front end or the mission's end movie). Levels
  without a `MissionData` entry get status 5, where `PlrStat_OkToUpdate` refuses health changes: in
  single player the player dies at spawn there (07000041/43/46/49, as on the PS2; multiplayer levels
  loaded through `ResetMap_LevelToLoad` set the MP flag and are fine). On failure `Mission_Update`
  opens the real end-mission menu (`MenuManager_Create(0x80000004, 0x40000042, ...)` and
  `GS_PauseGame(1)`; see "Menus"); `g_mission_port.restarts` counts the requests to reload the same
  level (`ResetMap_LevelToLoad`, port-only). After a mission success the front end pack (07000048)
  shows the results page (0x40000036, `P_NFRESULTS_Handler`), whose "continue" goes on to the game's mission map
  (0x4000001c, `P_NFMAP_Handler`; see "Front end"), where `Menu_SetLevelBonus` has unlocked the next mission. A
  restart keeps the `--input`/`--wait` clock of the first load. The
  report has a line `missao objetivos D/T fracassados F visiveis V missao S passo I base B ordem O
  falha L recomecos N`; `nf_loader_check` prints `hud: paineis=N ligados=N
  missao: objetivos=N estado=S` at load and `hud_fim=[...]`, `missao_fim=[...] recomecos=N` after the
  game tests. Test fixtures that create a player must set a running mission
  (`Mission_SetStatus(kMissionRunning)`), as `Mission_Init` does in a mission level.
- 2D layer (`engine/txt.h`, `font.h`, `text.h`, `sprite.h`, `platform/psi_2d.h`, header comments; docs/engine.md
  and docs/port.md, "Camada 2D"; formats in docs/formats.md): game text is `<lang>Txt.dat` from FILES.BIN
  (`Txt_LoadLanguage` every level; labels are `table << 24 | index` through the file's FixupTable; the
  language is `LanguageToLoad` = 6, USA, which `main` sets with `Txt_SetLanguage` in place of the front
  end). The three fonts are ELF data (`kTables` rows with two pointer fields and the "*" any-table ref);
  their images are textures `0x03000005/03/d8` of item `010001d8`, in every pack; `psi_2d_find_font_textures`
  (end of `CreateSpaceAndPackTextures`, from `psiPreGameRun`) fills `FontList`. Sprites (`sprite`, 0x44
  bytes, 512 in `SpriteList`) are images (type-03 textures, `hashtable_set_sprite`) or texts in the PS2
  screen (512 x 448); `Game_Draw` runs `Sprite_BuildList` + `View_DrawSprites` per camera, glyphs come
  from `__Font_DrawText`, both fill `SprBuffList` and `psiDrawSprites` records it. PC record: one
  `PsiDrawCall::sprites2d` per call, with `Psi2DQuad`s (PS2 rectangle, ST, GS colour, Tex slot, ALPHA_1,
  point/linear filter) that each keep a `Psi2DOrigin` (image/glyph/symbol, main/shadow/outline pass, the
  game `sprite*`, texture hash, font, character, text): `collect_frame` maps them to the window with
  `psi_2d_viewport` (a 4:3 area centred, scaled by height; scissored to it; `psi_2d_map_rect` stretches
  elements as wide as the PS2 screen, such as the cinema borders, the blood curtain or the hit arrows, to
  the window edges) and takes 2D from every camera (the HUD and subtitles are camera 5, the cinema borders
  camera 4). This is the hook for a future HD UI. Messages: `Text_AddMsg` queues word-wrapped lines (types 1 info, 2 objective, 3 mission, 4/5
  subtitles, 6 item); subtitles show through `Text_Update/Text_Update2Line` only with `DrawInfo[2]` (the
  subtitles option; `main` turns it on unless `--no-subtitles`; the US PS2 default is off); the HUD's
  message panes show the other types (`HUD_UpdateStatusPane` over `Text_UpdateMsg`). Speech subtitles come
  from the real sound path: `Sound_ReqestPlaySfx` calls `Sound_DoSubtitle` (`Snd2Lbl`, `SFXOutputData` from the
  ELF) when it sends a speech sound to the IOP (see "Audio"). Test fixtures that create a player must also set
  up the 2D lists like `ResetMap_GameInit` (`sprite_debug_power_on` + `Sprite_InitLists`,
  `text_debug_power_on` + `Text_Init`): otherwise `SpriteList`/`MsgQueue` still point into an earlier
  test's heap. `nf_loader_check`
  prints `2d: idioma= textos= fontes= mensagens=type:n linhas= sprites= quadros2d= glifos=`.
- HD 2D layer (`render/ui_hd.h`, header comments; docs/port.md, "Camada 2D em alta definição"): optional
  (`--hd-ui`, F4; the original 2D stays the default and the reference). With it on, `collect_frame` runs
  `ui_hd_build` over the whole frame's 2D record (`PsiFrame::quads2d/lists2d`) and emits one `UiHdBatch`
  per `psiDrawSprites` call (`DrawItem::ui`) instead of `add_2d`; layout and timing stay the game's. Text:
  consecutive glyph quads of one `__Font_DrawText` call (`Psi2DOrigin::run`, a per-call counter; the origin
  also carries `align`, `scale` and `baseline` = the pen's Pos.y) become the original string again (chars
  and spaces from the text via `char_index`, which counts like `__Font_DrawText`: `~X` uses two bytes;
  one line per baseline; per-glyph GS-scale colour spans; 0x92/0x85/0x99 back to ’ … ™); the preceding
  shadow/outline passes become effects (four (±1, ±1) copies = a 1-PS2-pixel stroke via
  `GetGlyphRunOutline`, other copies = offset copies). DirectWrite draws each line in the font
  `hd_ui/map.json` maps the game font to, sized so the vector font's cap height equals the game font's 'H'
  height x text scale x screen scale, placed as a block at the original glyphs with the format's alignment,
  compressed horizontally down to `fit_min` if wider. `~X` symbols stay images; text around them is pinned
  left. Images: still Quad2D through `draw_2d` (same tint, alpha, 0x100/0x200 blend, mirroring, tiling);
  a `map.json` entry (texture hash + texel rect, contained match, `extent` inclusive/exclusive per axis;
  or HUD pane/sprite identity, which wins) swaps in an SVG (Direct2D `ID2D1SvgDocument`, rasterized at the
  on-screen size rounded up in <=12.5% steps, cached) or PNG (WIC, mips); replacement texels are stored
  un-premultiplied with GS-range alpha like game textures. Unmapped images use the original texture with
  bilinear + mips (`Quad2D::smooth`). Anchoring (`"anchor": "edges"`, `--hd-ui-anchor`): each frame the quads of
  one HUD pane that touch (8 PS2 px gap) form a group (`ui_hd_anchor_groups`; pane rects are useless:
  `HUDPANE_tag::w/h` are 0 on the disc and several panes place sprites in their update) and the group's
  third moves it to that window edge (`ui_hd_anchor_shift`), clipped to the window; `anchor_skip`
  (default pane 8 lens flare and 0:7 target marker) stays put. The device is created with `D3D11_CREATE_DEVICE_BGRA_SUPPORT`; after each Direct2D text
  run `Renderer::bind_frame_state` restores the D3D state. Without Direct2D the layer stays off.
  `--ui-inventory <dir>` appends every distinct image element (hash, texel rect, size, pane:sprite, frame
  count) to `<dir>/inventory.tsv` and writes crops and whole textures as PNG (keep it under `out/`: game
  data). `NF_UI_HD_DUMP=<dir>` writes every SVG rasterization as PNG. Menu pieces (docs/port.md,
  "Inventário dos menus") have their own SVGs from `tools/ui_hd_assets.py` (the panel 0x03000070, the 0x03000042
  pieces, the results 007 0x03000140 and corner 0x0300014c; only the "007 nightfire" logo 0x0300016d is still the
  texture, and the pause panel's image 0x030000db has no replacement: the game animates it, see "The animated pause
  background"); label images copy their model sprite, so
  `sprite_texture_hash` also finds the hash by `sprite::texture` (the texture record).
  Frames (port-only, `psi_2d_find_frame`/`psi_2d_nine_slice` in `platform/psi_2d.h`): a quad showing the
  whole texture of a frame (the panel 0x03000070, insets 64/72/64/80 texels) whose window-pixel texel
  aspect is within 10% of the frame's reference (1 = square) is drawn as one quad, so the game's pages are
  pixel-identical; otherwise it becomes 9 pieces: corners at the less stretched axis' scale on both axes,
  edges stretched along their length, the centre both ways (the PC video page). Both `add_2d` (original)
  and `ui_hd_build` (HD: the 9 pieces share one rasterization at the corners' scale) apply it.
  Button prompts (HD only; docs/port.md "Símbolos de botão por aparelho"): each `~X` symbol is drawn from the
  set `[ui] prompts = auto|ps2|keyboard|xbox` (`--prompts`; `UiHd_SetPromptSetting`) resolves to: ps2 =
  `map.json` `prompts.ps2[code]`, xbox = `prompts.xbox[ui_hd_xbox_name(code, psiPadTriggersR1)]` (the PC pad
  button that makes that PS2 button, `psi_pad_convert`), keyboard = a key cap op (`UiHdOp::Key`, Direct2D)
  labelled with `ui_hd_prompt_keys`: menu commands of `nf::controls().bindings` in menu texts, the game
  command of the current style (`psi_pad_style_inputs`) in the pause CONTROLS tab's button map (cells of
  list 0x10000028 tag 10) and for shoulders/sticks/select; a wider cap pushes the rest of the line and the
  block keeps its alignment; no key = the PS2 vector symbol. Auto follows `UiHd_SetPromptDevice`, which
  `main.cpp` feeds every frame from `psiInput_ActiveDevice()`. The capture report's `ui_hd` line has
  `simbolos <setting>/<in force>`. Tests: `tests/test_ui_hd.cpp` (9-slice maths, prompt mapping, map.json).
