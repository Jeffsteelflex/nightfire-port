# Solo arena multiplayer plan

## First playable milestone

One human plays a free-for-all match with mouse and keyboard against one bot in arena `07000023`. The match uses a single camera. Each credited elimination earns one point. The first participant to three points wins and can start another round. Three points keeps the first build quick to test.

The Multiplayer menu opens a picker for the disc’s eight arenas. Skyrail, Fort Knox, Snow Blind, Phoenix Base, Atlantis, Missile Silo, and Sub Pen support up to four armed bots. Ravine opens for solo exploration. Bot personalities, other modes, split-screen, and online play are follow-up work.

## What the checkout already provides

- The Apple Silicon baseline passed 1,010 unit tests. The `nf_loader_check` run against the local `SLUS-20579` ISO loaded arena `07000023` successfully.
- The [map loader](../src/engine/resetmap.cpp) recognizes multiplayer arenas and calls `MP_Start` and `MP_PostLoad_Init`. The [game loop](../src/engine/game.cpp) calls `MP_Update`. The [solo arena code](../src/engine/solo_arena.cpp) implements the start, update, kill, and respawn flow for the training round.
- The [player code](../src/engine/player.cpp) already handles weapons, damage, and death. `MP_RegisterBulletHit` tracks the attacker when it recognizes the object as a match participant.
- The [camera code](../src/engine/view.cpp) uses the local player count. Keep that count at one and track the opponent as a separate match participant. The existing mouse, keyboard, camera, and rendering paths can then serve the human player.

## 0. Explore the arena alone

On the main menu, select **Multiplayer** and choose an arena. The picker uses the map names and order from the disc and appears in both menu styles. Each exploration session starts one human with the starting weapon and spare ammunition for the selected weapon set. Use the campaign controls to fire, aim, reload, and cycle between collected weapons. From the pause menu, restart the current map or quit to the main menu to choose a different one.

`--solo-arena <map hash>` is the direct development entry point. Arena exploration uses an in-memory card to keep playtest progress out of the campaign saves.

## Arena walkthrough playtest

David confirmed that he could spawn and explore `07000023` in the Apple Silicon build. The first walkthrough started unarmed, which left weapon pickups stuck in inventory. The starter pistol now puts the normal weapon controls in reach. Scripted checks verified firing on all eight maps, plus picking up and firing a second weapon, switching, aiming, and reloading in Atlantis.

### Open issues

- **Falling death leaves the player on the death screen.** David fell off a cliff and stayed on the death screen. Verify that an environmental death respawns the player without awarding a point.
- **Restart can return to the current game.** David selected Restart from the pause menu and resumed play at the current position. Reproduce from the pause menu and check for a fresh spawn and reset round state.
- **Quit might fail after death.** David initially returned to gameplay after choosing Quit Mission, then successfully returned to the main menu on a retry. A scripted test confirmed that Quit Mission returns to the main menu while the player is alive. Test from the death screen to check the suspected failure.
- **Objective items appear during the walkthrough.** David saw a Capture the Flag flag, a CD, and a terminal he associated with Uplink. Confirm which modes own each placement. The free-for-all match should spawn its weapon and other relevant pickups and omit objective items for the other modes. Check the filtering before calling free-for-all playable. The stationary-opponent test can proceed while this is open.
- **Collision on objective props.** David could walk through some of the objective props. Check which props should block movement when their modes are active. For free-for-all, verify that omitted props leave no invisible collision and that any retained solid fixtures still block movement. Full collision behavior for other modes can wait until those modes are implemented.

## 1. Make a round work with a stationary opponent

The stationary-opponent milestone verified spawns on all eight arenas. In Atlantis, scripted play confirmed normal pistol damage, one point per elimination, a respawn, and a round win at three points. Restart from the pause menu reset the score and spawned a fresh opponent.

1. Extend the existing development entry point in the [app](../src/app/app_main.cpp) and load the arena through the existing map flow. Validate the arena before activating the mode. Gate the new round logic on the explicit launch request, since ordinary `--level` loads can already set the multiplayer flag.
2. Inspect the arena's spawn markers and choose two distinct valid positions. Spawn the human through the existing player path. Use a stationary opponent as a test fixture and verify that a normal projectile can hit it and receive kill credit through the existing damage path.
3. Use the existing match hooks to start, update, and end the round. Award points once per confirmed elimination. Suicides and environmental deaths award zero points. Respawn a defeated participant on a simulation-tick delay that pauses with the game. End the round at three points and cancel any pending respawn.
4. Show both scores and the winner in a small development display. Wire replay and exit through the existing game flow. Starting a fresh round resets the score, timers, and participants.

**Exit criteria.** A scripted run loads the arena, fires a normal weapon, earns exactly one point for the kill, and observes the opponent respawn. A second run reaches three points, ends the match, and starts a fresh round.

## 2. Give the opponent basic bot behavior

The armed opponent uses the campaign character controller with each supported arena’s navigation graph and a P2K pistol. Both participants use the multiplayer damage rules and score on credited eliminations. Either side can win at three points. Scripted checks verified a ten-node route around cover, a Bond win with the starter pistol, and a player win using the debug launcher loadout. Restart reset a completed round and Quit returned to the main menu. The disc loaded 224 navigation nodes in Atlantis and zero in Ravine. On all seven supported arenas, a scripted check observed the bot fire, score an elimination, and the player respawn. A separate check verified movement in Ravine’s solo exploration session.

1. Validate the arena's navigation data and collision with a simple route and a blocked route. Reuse the existing [navigation](../src/engine/ainetwork.h) and [combat helpers](../src/engine/drone_combat.cpp) where they fit. Choose the bot representation after verifying that it can receive damage, get kill credit, and follow a route.
2. Start with one weapon and a small set of behaviors. The bot locates the human, moves along a valid route, aims, and fires when it has line of sight. Update the bot on simulation ticks and use the same scoring and respawn path as the stationary opponent.
3. Verify both participants can score and win. Play a complete round with mouse and keyboard, then replay and exit. For a stuck bot, capture its position and behavior state with the simulation tick so the problem is reproducible.

**Exit criteria.** The human can launch the arena, finish a round against a moving and shooting bot, see the result, and play another round in the same app session.

## Multiplayer setup

The modern setup flow visits local player count, map, scenario, character, health handicap, and match options. Map, scenario, and character entries are loaded from `mp_level`, `mp_scenario`, and `mp_characters` in the PS2 executable. The executable also has separate handlers for joining, choosing a scenario, configuring bots, and changing rules, player modifiers, and environment modifiers.

The playable path supports one local player as Bond in Arena. It can launch with up to four bots or open the map for exploration. Each bot can use any of the 29 characters in the disc's multiplayer roster and has an independent health setting. The menu applies the player’s health handicap, bot health, score limit, professional mode, location damage, and weapon set. Ravine opens for exploration. Additional human seats, scenarios, and bot behavior settings appear as unavailable while their gameplay is pending.

Under **Player modifiers**, **Weapon set** uses the disc's 11 presets for the player's starting weapon and the map's weapon slots. Random draws five distinct weapons when the round starts or restarts. Respawning uses the same set for the rest of the round.

Under **Environment modifiers**, **Respawn** defaults to **Random**. **Near** and **Far** choose the available point with the shortest or longest distance to its nearest living opponent. With no live opponent, the game chooses a random point. Both agents use the map's own spawn positions and facing directions when they enter or respawn.

The Arena radar shows a grey dot for each living opponent. The HUD rotates and scales the dots with the player's view and puts contacts beyond 50 metres at the edge. The player's radar preference also controls the contacts. The Arena score panel uses the console's two counters for credited kills and deaths. An environmental death increments the death counter without awarding a kill. The executable has a separate team-score path that shows both teams' scenario scores above the individual counters.

**Grapple** in **Environment modifiers** equips the gadget alongside your starting weapon at the start of the round and after respawning. The port enables it by default. Press **1** with the default keyboard bindings or choose it on the weapon wheel, then aim at a map anchor and hold Fire to pull yourself toward it.

## Verification

- Use disc-free tests for score attribution, duplicate death notifications, respawn timing, pause, victory for either participant, and cleanup on replay or exit.
- Run `nf_tests` and `python3 tools/check_platform.py`. Build and run the shared code in the headless configuration as a portability check.
- With the local ISO, run `nf_loader_check <iso> 07000023`, then exercise the development entry point on Apple Silicon. Use scripted input, captures, and the frame report to verify the round flow. Keep the full manual round as the playability check.
- Run the full `nf_loader_check` and launch campaign level `07000001` after leaving the arena. Verify ordinary campaign play, saves, medals, and codename progress. Keep disc data and captures out of Git.

## First implementation checkpoint

Confirm how `07000023` loads, where the two participants can spawn, and how the existing damage path identifies the opponent. Use those results to select the smallest safe implementation for the stationary fixture before adding AI behavior.
