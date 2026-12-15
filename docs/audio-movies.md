# Audio, movies and the MPEG-2 decoder

EE/IOP/SPU2 sound stack, PSS movies, the port's own MPEG-2 decoder.

_Moved verbatim out of `AGENTS.md` so that file stays short. English on purpose (the in-repo exception to the
Portuguese docs rule, as for AGENTS.md itself). Section names below are cited from code comments and other docs;
`docs/README.md` maps every name to its file._

- Audio (`engine/sound.h` with `sound.cpp` and `music.cpp`, `platform/psi_sound.h`, `platform/sfx_iop.h`,
  `platform/spu2.h`, `platform/audio_out.h`, header comments; docs/formats.md "Áudio", docs/engine.md "Som",
  docs/port.md "Som"): the game's three layers, all ported. (1) EE logic: `Sound_*` (a request is a `DYNAMICSOUNDS` node,
  0x60 bytes, of `DynamicSoundList` (256); the handle is the node pointer; `Sound_Ready` loads the level's bank during
  `LoaderLoad`; `Sound_UpdateListeners` (from `Game_Run`, every tick) puts the listener on the camera, sends the camera
  room's reverb, switches the map's ambient sounds (block 0x28) and runs `Sound_UpdateSounds` and `SFXUpdate`;
  `Sound_ReqestPlaySfx` gives speech its subtitle and drops far "true 3D" sounds; `Sound_Alertness` is what the AI hears,
  now real), the map's sound triggers (placement 0xf9, type 0x40) and music triggers (0xfb, type 0x44), and the music:
  `Music_Event` fills `EventList[64]` for one tick (0/1 level loaded, 2 AI alert, 3/8 mission end, 5/11/12 scene scripts,
  6/7 death and victory, others from the AI and the player's room `cel_tag::misc[9]`); `UpdateMusicalEvents` (from
  `SFXUpdate`) starts the level's track from `MapMusic` (0x13 words per level from the ELF: track, start section,
  death/victory/end sections, attack counters, 5 combat and 5 stealth sections), counts the attack and calls the
  level's `UpdateMFX_*` (21, with `PickRandomStealth/Combat`), which request sections with `SFXJumpToMusicMarker`.
  `MapMusicData` (`MapMusicIndex`) starts at row 0 and stays on the last level, so the front end keeps running that
  level's function, like the PS2. The AI speaks through `NDrone2_SpeechSFX` (`Drone_SfxInfo`); `NDrone2_DeathTalk`,
  `NDrone2_HandleTalking`, `NDrone2_PowerstationTalk` (`PowerSfx` from the ELF), `Drone_MayhewTalk` and
  `NDrone2_BondTalk`/`DroneFunc_DoBondTalk` (07000007's guests talk to the player; table in docs/engine.md "Som") are
  ported. Most AI lines have a face script (`Drone_SfxInfo` +4, 06xxxxxx) whose command 1 is the sound: `SpeechSFX`
  appends it to the drone's animation list (`AnimFacialAppend`, tag 0xe0000002, end mode 3, `ANIMOBJ_tag::face_state`
  2) and the sound plays when the script crosses its frame; the same script's face sequence moves the mouth (see
  "Faces"). Hint objects (placement 0x33, type 0x43, `Hint_Create/Update` in
  `trigger.cpp`) show their text (and would play their sound; the 48 created at difficulty 2 have none) when the player touches them.
  (2) EE to IOP: every `SFX*` appends a command to `SFXBatchCommands` (0x800 words; full at 0x79d, which forces an
  `SFXUpdate`); `SFXUpdate` (once per VBlank) closes the batch with 0x19 (scenes), 4 and 5 and sends it through
  `nf::sfx_iop_rpc` (a direct call), which returns `SFXActiveData` (the live sounds, the music section). Divergence:
  `SFXReset2` sends the batch if the reset stayed in it (the PC's reset is instant). (3) The IOP driver, EuroSound's
  `SFX.IRX` (a relocatable IOP ELF with symbols and STABS: `tools/ghidra_irx.sh import|decomp|disasm`, outputs in the main
  checkout's `out/decomp_irx/SFX/`; port markers `// [irx] 0x<addr> <Name>`, 152 of its 247 functions; the rest is the CD,
  threads, DMA and stream buffering, which the PC does otherwise): banks `SB_<slot>` from `SBINFO.SBI`, 40 items, the
  voice budget `15 - SFXStartedCount / 400`, priority stealing, `MaxVoices`/`MaxReject`, `VolumeOverRide` = 100 (the
  game's volume argument is ignored, faithful), `ES_CombineVolumes` squared, 3D in integer decimetres with the driver's
  Newton square root (it overshoots far away: 100 m counts as 129.7 m), the listener's right = `ListenerNorm`, the rear
  voice of a 3D sound with inverted phase (Pro Logic; not in mono), 2D pan, the ducker, fades, pause = pitch 0 (voices
  freeze), `PauseInNis` and the 20-VBlank fade of sounds started during a scene, the room reverb (the "studio C" preset
  from LIBSD.IRX's .data), speech on 2 stream channels (read whole at once), the music on channel 0 (`MusicStream`
  follows the SMF marker timeline unit by unit: loops 6/7, end 9, a requested section at the next non-7 marker or at
  once with `IsInstant`/instant; a section beyond the track's table is ignored, port-only: the IRX does not check).
  Port-only guard in `StartSample`: a sample outside the item's bank is not started and counts in
  `g_sfx_iop_stats.guards` (`guardas_iop=` in `nf_loader_check`): an item rejected by `SFXSetup` (full voices: the new
  lowest-priority sound steals itself) stays in the list until the next `SFXUpdate`, which processes it like the others,
  and a polyphonic one's cue (`CuedSamples`/`CueSampleWaiting`) was never filled (null in a never-used item: the IRX
  would read IOP address 0; the old crash of 0700000a's thunder with `--no-interp`; test
  `iop_rejected_polyphonic_item_does_not_start_samples_it_never_cued`).
  Under it `nf::Spu2`: 48 voices, 2 MB, PS-ADPCM with loop/end flags, 4-point cubic interpolation (the SPU's is
  Gaussian: a small timbre divergence), the driver's ADSR, the two cores as LIBSD.IRX's `sceSdInit` leaves them (its
  function at 0x00000ee0 of the module, no symbols: MMIX 0xff0/0xffc, AVOL of core 1 = 0x7fff, BVOL 0; each core
  saturates its 24-voice sum to 16 bits, core 0's output x MVOL, saturated, enters core 1's dry mix through AVOL, core
  1 x MVOL is the DAC; docs/formats.md "A mistura da SPU2"), MVOL and the voice volumes in the 15-bit fixed format
  (0x3fff = ~1.0), EVOL/AVOL as 16-bit signed (0x7fff = ~1.0: the driver's maximum EVOL 0x3332 is 0.4), one reverb per
  core at 24 kHz, and a DC blocker (the PS2's output capacitor; without it the paused voices left an offset). The gain
  from a voice to the DAC is 1.0 (the driver's MVOL 0x3fff on both cores, the movies' too): a centred full-volume
  effect peaks at about -6 dB per side and a few loud ones together saturate, on the PS2 too (docs/port.md "O nível da
  saída": no limiter, recommended). The output is deterministic: before each RPC
  `audio_out_catch_up(VBlankCount)` renders 800 frames per elapsed VBlank (at most 600), so the sound follows the game's
  clock; the frames go to XAudio2 2.9 (`xaudio2.lib`, 48 kHz s16 stereo, 50 ms prefill, at most 8 queued chunks), to a WAV
  (`--audio-dump`, header rewritten every second; on close it prints to stderr `spu2: saturacoes vozes0 N vozes1 N
  nucleo0 N saida N pico_sem_corte X dB`, where the SPU2 saturated and the output peak without the final clip) or nowhere (`--no-audio`; the default with `--screenshot`, in
  `nf_loader_check` and `nf_tests`). Data: the disc's `PS2\` folder next to `FILES.BIN` (`nf::sfx_iop_set_root`); never
  commit decoded audio (`out/` only). The screenshot report has `audio <aparelho|wav|mudo> vozes tocando falas banco reverb
  pausa cena | jogo pedidos tocados falas nos | iop pedidos comecados recusados ausentes roubados | saida pico rms frames`
  and `musica fase faixa trecho pedido ataque fim`; `NF_SFX_LOG=<file>` logs requests (`ee Sound_Play3D`), starts,
  rejections and music; `nf_loader_check` prints `sons: pedidos tocados falas legendas recusados ausentes banco vozes
  gatilhos_som gatilhos_musica musica=track/section`. Tests: `tests/test_sound.cpp` (a fake disc in a temp folder:
  ADPCM, SPU loops/mix/DC, the driver's sqrt, 3D/2D volumes, voice limits, stealing, speech, pause, music markers, the
  EE music logic, `Sound_Play` to the IOP and back).
- Movies (`platform/psi_movie.h`, `pss.h`, `movie_decoder.h`, `render/movie_layer_d3d11.h`, header comments; docs/formats.md
  "Vídeos", docs/port.md "Filmes"): the 22 `MOVIES/30_FPS/<hash>.PSS` (MPEG-2 program streams of 16 KB packs: video
  512x448 4:3 30 fps in stream 0xE0, TMPGEnc, B frames in the ones with sound; audio in private stream 1 after a 4-byte
  header `ff a0 00 00`, Sony "SS" format: `SShd` type 1 = 16-bit LE PCM, 48 kHz, stereo, 0x200-byte blocks per channel;
  the two menu loops have no audio). Where: mission intros 07100001/05/09/0c/11/14/18 (`ResetMap_LevelToLoad` adds
  0x100000 to 07000001-16, 0700001b -> 07100018; codes without a file, 072xxxxx and the other 071xxxxx, fail
  `UsingMovie` and `GF_MOVIE` pops at once), outros 07300004/08/0b/0d/13/17/1b (`LevelToEndTo`, then the results),
  07370048/07380048 EA/MGM (`P_INTRO`, not skippable), 073b0048 Esthero (`P_ESTHERO`, skippable after 180 ticks; also
  attract), 073a0048 attract, 07390048 the DAD trailer (AV Options), 073f0048 making of (`P_WINGAME`), 07330048 main-menu
  loop and 07350048 the other pages' loop (page record's third field; `Menu_PlayMovie(movie, 0, 1, 0, 0, 0)`); names from
  `P_FMVTEST_Handler`. The game's functions are ported (`UsingMovie`, `psiStart/StopBackgroundMovie`,
  `psiDecodeBackgroundMovieFrame`, `psiSwapBGFMVFrame`, `changeMaster/InputVolume`, `StartUp/Decode/CleanUp/SwapBGFMV`,
  `audioDecCreate/Start/Reset`, `strFileOpen/Close`, `PS2UploadBGMImage`); below them the PC player replaces libmpeg, the
  IPU and the IOP: `PssFile` demuxes in 64 KB reads; the video goes to an MPEG-2 decoder behind the `Mpeg2Decoder`
  facade, chosen by `[video] movie_decoder` / `--movie-decoder` (`nf::MovieDecoderChoice`): `auto` (default) = the
  system's if it exists and works, else the port's; `mf` = the system's only (none = the movie does not open, like a
  missing file); `own` = the port's only. The system's is the MFT (`MFTEnumEx` `MFVideoFormat_MPEG2`, the first that
  activates: on this machine Microsoft's "MPEG2VideoExtension" Store package; the in-box `msmpeg2vdec.dll` refuses
  activation with `c004f011`); other platforms have none, so the port's decodes. NV12 -> BGRA with the IPU CSC
  coefficients (BT.601 limited, /128; SSE2 where available, the same integers, bit for bit); per movie frame MF + the
  conversion 0.16 ms, the port's decoder + the conversion 0.70 ms; the PCM goes into the
  SPU2's core-0 data input (`Spu2::input_push`, `BVOL` = `MovieVolume` x 100 = 0x2710 = 0.305 at the default volume, dry
  and wet by `MMIX` 0xff0) and out through `audio_out`. `main.cpp` with a movie playing runs the logic only on even VBlanks
  (30 ticks/s, like the PS2 `main`) and calls `psiDecodeBackgroundMovieFrame` before each tick (`psiSwapBGFMVFrame`
  between ticks). Sync (port-only): every video frame `movie_image` shows frame `floor(heard / 1600)`, heard = movie
  samples the SPU2 consumed minus the XAudio2 queue (`audio_out_queued_frames`); silent movies (or after the sound ends)
  use the SPU2's own clock (800 samples per VBlank); the movie ends with its video (the tick whose clock passes the last
  frame). The renderer draws the frame first (`Renderer::set_movie_frame/set_movie_background`: target black, image in
  the 4:3 PS2 screen, Catmull-Rom), the game's 2D on top (subtitles from the movie's script, created by `ResetMap_Load`
  with subtitles on); `psiDrawFogPass` skips with a movie (PS2). Modern: a page's background loop replaces the title art
  behind the blur (`FrontScreen::set_movie`, `ui::kMovieImage`); a full-screen movie hides the Modern screen and frees
  the input (Start skips, `Menu_StopMovie`). Keyboard input reaches the game during `GF_MOVIE` (no player, no menu).
  `[video] movies` (default on), `--movies/--no-movies`; captures and `--bench` start **without** movies (old captures are
  pixel-identical) unless `--movies`; `--movie-frame <n>` (with `--movie <hash>`) captures at a movie frame (deterministic:
  the clock is the SPU2's, one frame per tick), `--intro-movie` makes `--level` request the movie code. Note: the
  `--input`/`--wait` clock (ticks/60) runs at half speed during a movie (30 ticks/s). `main.cpp` no longer treats the
  `GF_MOVIE` pushed in the middle of `ResetMap_Load` as the loaded level. Report line `filme ...` (and `filme N` in
  `frontend_moderno`), `--bench` adds `filme ... cpu_ms por_quadro | decodificacao media max`, `NF_MOVIE_LOG=<file>` logs
  the clock per video frame. Divergences: no game-heap allocation (`AllocateMovieMemory`), the sound starts with the first
  frame (PS2: after 0x6000 bytes reach the IOP), no 07360048 trap. Tests: `tests/test_movie.cpp` (demuxer on a hand-built
  stream, SS audio, units, clock, CSC, SPU2 input, the player's end/loop/BVOL/refusals with a hand-built PSS and no
  decoder, the menu and `GF_MOVIE` skip rules), `modern_front_title_and_warning`.
- The port's MPEG-2 decoder (`platform/mpeg2_decoder.h`, header comment; docs/port.md "O decodificador de MPEG-2 do
  port"; port-only, game-agnostic): standard C++20, no system API, written from ISO/IEC 13818-2 (section 6 syntax, Annex B
  tables typed as bit strings and built into lookup tables at start, section 7 arithmetic); never copy or adapt another
  decoder's code (FFmpeg, libmpeg2...). Decodes MPEG-2 4:2:0 frame pictures (I/P/B, frame and field prediction and DCT,
  both scans, both intra VLC tables, both quantiser scales, DC 8-11 bits, quant matrix extension, concealment vectors)
  and MPEG-1; not field pictures, dual prime, 4:2:2/4:4:4, scalability, D pictures (`Mpeg2Stats::unsupported`). The
  movies use only frame pictures, frame prediction/DCT, zigzag, intra_vlc_format 1, q_scale_type 1, DC 8 bits, f_code
  <= 4. IDCT: rows in int32 (cos x 2^16, unrounded), columns with cos x 2^20 in `double` (exact: all integers below 2^53,
  so the same on every CPU/compiler/rounding mode) and one final `floor(x + 1/2)`: error < 0.002 vs the exact formula
  (IEEE 1180 with margin). SSE2 paths (MC with `pavgb`, block add with `packus`, IDCT column pairs, NV12 interleave) do
  the same integer/exact maths as the portable C++ (tests compare both: `predict_portable`, `idct_portable`;
  `-DNF_MPEG2_SSE2=0 -DNF_MOVIE_SSE2=0` forces the portable C++ on x86: the 22 movies' hashes are identical); ARM uses
  the portable C++. The test encoder uses no libm (literal cosines, integer test images), so its streams and the decoded
  frames are the same everywhere: `mpeg2_digest_is_the_same_on_every_platform` checks their XXH3 against Windows'. Stream errors end the slice; missing macroblocks are copied from the newest reference. Input: units
  ending at a picture's end (several pictures per call fine); output in display order through a callback. Debug hooks
  (`NF_MPEG2_BLOCK_HOOK`, `NF_MPEG2_PICTURE_HOOK`, compiled only when defined) let an experiment program that `#include`s
  the .cpp see each block and inject reference frames. Verification against Media Foundation (`nf_movie_check`, all 22
  movies): 37,522 frames each, same order, max |d| 10 (P-only movies; 4-7 with B frames), mean |d| Y 0.027 (PSNR 63.7
  dB); every difference is MF's IDCT rounding near k + 1/2 (MF matches the exact IDCT on 99.22% of intra pixels, errors
  only in the 0.45-0.55 fraction band, unbiased), accumulating along P chains where a residual repeats near a tie (the
  standard's IDCT mismatch drift); with MF's own reference frames injected, P frames match within 1 at near-tie pixels
  only. Speed: 0.55 ms per frame single-threaded (MF 0.15 ms). The output hash per movie (`nf_movie_check`) is the same
  on x86, x64 and headless. Tests: `tests/test_mpeg2.cpp` (tables re-typed, IEEE 1180 procedure, inverse quantisation by
  hand, half-pel, a test encoder of its own exercising the syntax with round trips, quality within quantisation error,
  output order, damaged streams, the facade's NV12, the choice parsing).
