# Solo arena multiplayer plan

## First playable milestone

One human plays with mouse and keyboard against one bot in arena `07000023`. The match uses a single camera. Each credited elimination earns one point. The first participant to three points wins and can start another round. Three points keeps the first build quick to test.

Start with a development command such as `--solo-arena 07000023`. The first milestone covers one map, one bot, and one match rule. The multiplayer menu, other maps and modes, additional bots, split-screen, and online play are follow-up work.

## What the checkout already provides

- The Apple Silicon baseline passed 1,010 unit tests. The `nf_loader_check` run against the local `SLUS-20579` ISO loaded arena `07000023` successfully.
- The [map loader](../src/engine/resetmap.cpp) recognizes multiplayer arenas and calls `MP_Start` and `MP_PostLoad_Init`. The [game loop](../src/engine/game.cpp) calls `MP_Update`. Those hooks and the kill and respawn callbacks are currently [stubs](../src/engine/modules_stubs.cpp).
- The [player code](../src/engine/player.cpp) already handles weapons, damage, and death. `MP_RegisterBulletHit` tracks the attacker when it recognizes the object as a match participant.
- The [camera code](../src/engine/view.cpp) uses the local player count. Keep that count at one and track the opponent as a separate match participant. The existing mouse, keyboard, camera, and rendering paths can then serve the human player.

## 0. Explore the arena alone

Use `--solo-arena 07000023` to put one human on the map with its native spawn markers. Confirm that the normal first-person camera, mouse look, movement, and floor collision work. This checkpoint uses an empty arena and starts the player unarmed. The development launch uses an in-memory card to keep playtest progress out of the campaign saves.

## 1. Make a round work with a stationary opponent

1. Add the development entry point to the [app](../src/app/app_main.cpp) and load the arena through the existing map flow. Validate the arena before activating the mode. Gate the new round logic on the explicit launch request, since ordinary `--level` loads can already set the multiplayer flag.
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
