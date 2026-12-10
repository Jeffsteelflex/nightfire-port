# Solo arena multiplayer plan

## First playable milestone

One human plays a free-for-all match with mouse and keyboard against one bot in arena `07000023`. The match uses a single camera. Each credited elimination earns one point. The first participant to three points wins and can start another round. Three points keeps the first build quick to test.

The Multiplayer menu opens a picker for exploring the disc’s eight arenas. The first combat milestone covers one map, one bot, and one match rule. Expanding combat to the other maps and modes, additional bots, split-screen, and online play are follow-up work.

## What the checkout already provides

- The Apple Silicon baseline passed 1,010 unit tests. The `nf_loader_check` run against the local `SLUS-20579` ISO loaded arena `07000023` successfully.
- The [map loader](../src/engine/resetmap.cpp) recognizes multiplayer arenas and calls `MP_Start` and `MP_PostLoad_Init`. The [game loop](../src/engine/game.cpp) calls `MP_Update`. Those hooks and the kill and respawn callbacks are currently [stubs](../src/engine/modules_stubs.cpp).
- The [player code](../src/engine/player.cpp) already handles weapons, damage, and death. `MP_RegisterBulletHit` tracks the attacker when it recognizes the object as a match participant.
- The [camera code](../src/engine/view.cpp) uses the local player count. Keep that count at one and track the opponent as a separate match participant. The existing mouse, keyboard, camera, and rendering paths can then serve the human player.

## 0. Explore the arena alone

On the main menu, select **Multiplayer** and choose an arena. The picker uses the map names and order from the disc and appears in both menu styles. Each exploration session starts one unarmed human at an arena spawn marker. From the pause menu, restart the current map or quit to the main menu to choose a different one.

`--solo-arena <map hash>` is the direct development entry point. Arena exploration uses an in-memory card to keep playtest progress out of the campaign saves.

## Arena walkthrough playtest

David confirmed that he could spawn and explore `07000023` in the Apple Silicon build. The walkthrough intentionally starts unarmed, and opponents are part of the later match milestones.

### Open issues

- **Weapon pickups, switching, and firing.** David could collect weapon pickups by walking over them but could not equip, switch to, or fire the weapons. For the first match, give the player one usable weapon and verify that it fires a normal projectile. Then check the full pickup path with two weapons, including selecting the collected weapon and firing it.
- **Objective items appear during the walkthrough.** David saw a Capture the Flag flag, a CD, and a terminal he associated with Uplink. Confirm which modes own each placement. The free-for-all match should spawn its weapon and other relevant pickups and omit objective items for the other modes. Check the filtering before calling free-for-all playable. The stationary-opponent test can proceed while this is open.
- **Collision on objective props.** David could walk through some of the objective props. Check which props should block movement when their modes are active. For free-for-all, verify that omitted props leave no invisible collision and that any retained solid fixtures still block movement. Full collision behavior for other modes can wait until those modes are implemented.

## 1. Make a round work with a stationary opponent

1. Extend the existing development entry point in the [app](../src/app/app_main.cpp) and load the arena through the existing map flow. Validate the arena before activating the mode. Gate the new round logic on the explicit launch request, since ordinary `--level` loads can already set the multiplayer flag.
2. Inspect the arena's spawn markers and choose two distinct valid positions. Spawn the human through the existing player path. Use a stationary opponent as a test fixture and verify that a normal projectile can hit it and receive kill credit through the existing damage path.
3. Use the existing match hooks to start, update, and end the round. Award points once per confirmed elimination. Suicides and environmental deaths award zero points. Respawn a defeated participant on a simulation-tick delay that pauses with the game. End the round at three points and cancel any pending respawn.
4. Show both scores and the winner in a small development display. Wire replay and exit through the existing game flow. Starting a fresh round resets the score, timers, and participants.

**Exit criteria.** A scripted run loads the arena, fires a normal weapon, earns exactly one point for the kill, and observes the opponent respawn. A second run reaches three points, ends the match, and starts a fresh round.

## 2. Give the opponent basic bot behavior

1. Validate the arena's navigation data and collision with a simple route and a blocked route. Reuse the existing [navigation](../src/engine/ainetwork.h) and [combat helpers](../src/engine/drone_combat.cpp) where they fit. Choose the bot representation after verifying that it can receive damage, get kill credit, and follow a route.
2. Start with one weapon and a small set of behaviors. The bot locates the human, moves along a valid route, aims, and fires when it has line of sight. Update the bot on simulation ticks and use the same scoring and respawn path as the stationary opponent.
3. Verify both participants can score and win. Play a complete round with mouse and keyboard, then replay and exit. For a stuck bot, capture its position and behavior state with the simulation tick so the problem is reproducible.

**Exit criteria.** The human can launch the arena, finish a round against a moving and shooting bot, see the result, and play another round in the same app session.

## Verification

- Use disc-free tests for score attribution, duplicate death notifications, respawn timing, pause, victory for either participant, and cleanup on replay or exit.
- Run `nf_tests` and `python3 tools/check_platform.py`. Build and run the shared code in the headless configuration as a portability check.
- With the local ISO, run `nf_loader_check <iso> 07000023`, then exercise the development entry point on Apple Silicon. Use scripted input, captures, and the frame report to verify the round flow. Keep the full manual round as the playability check.
- Run the full `nf_loader_check` and launch campaign level `07000001` after leaving the arena. Verify ordinary campaign play, saves, medals, and codename progress. Keep disc data and captures out of Git.

## First implementation checkpoint

Confirm how `07000023` loads, where the two participants can spawn, and how the existing damage path identifies the opponent. Use those results to select the smallest safe implementation for the stationary fixture before adding AI behavior.
