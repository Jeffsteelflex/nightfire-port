# Solo Arena multiplayer

## Multiplayer setup

From the main menu, select **Multiplayer**, confirm **1 player**, pick a map, select a scenario and choose **Bond**. In the team scenarios, select **MI6** or **Phoenix** before choosing your character. Set your health handicap and select **Continue** to open **Match options**.

Skyrail, Fort Knox, Snow Blind, Phoenix Base, Atlantis, Missile Silo, and Sub Pen support up to four bots. Ravine opens for solo exploration because the disc has no bot navigation graph for that map. To explore any other map alone, turn off all bot slots and choose **Explore arena**.

- **AI bots**. Open a bot slot, choose from the 29 characters on the disc, set **Playing** to **Yes**, and adjust health if you want. Set its movement speed, personality, aggression, accuracy, reaction time, and recovery rate in **Bot settings**. Return to **Match options** and choose **Start match**.
- **Game rules**. Set **Duration** to a time limit or leave it **Unlimited**. Set the score limit for Arena, Team Arena, Capture the Flag, Uplink, Industrial Espionage, GoldenEye Strike, Assassination, and both hill scenarios. In Demolition and Protection, the duration applies to each round and the limit sets how many rounds a team must win. In Top Agent, set **Lives**. The clock stops while you pause. If time runs out, the player or team in the lead wins, and a tied lead is a draw.
- **Player modifiers**. Choose a weapon preset, build a **Custom** set, or change professional mode and location damage. Weapon sets control starting weapons and the map's weapon slots. Bots start with the first weapon they can use from the set and can collect weapons, ammo, and armor during play. **Random** draws five distinct weapons at the start of each round and uses that set through all respawns. Open **Weapon Set** to see weapon images and the selected map’s pickup counts for **Starting**, **Common**, **Standard**, **Specialist**, and **Signature**. Use Left or Right to change the preview, Enter to confirm, or Esc to go back. To use the inline selector, set `weapon_set_preview = false` under `[ui]` in `nightfire.ini`.
- **Custom weapon set**. In the full-screen picker, cycle left from **Normal** to **Custom**, then select a row to choose its weapon. The catalog offers supported multiplayer weapons. The Starting row offers weapons both you and bots can spawn with. **Use this set** saves the five slots locally and applies them to the match. You can repeat a weapon across slots to give it more pickup locations. **Back** leaves before saving. The Custom set uses the Normal mounted gun when fixed gun emplacements are enabled.
- **Team ID**. This option under **Player modifiers** is on by default. It shows character names above teammates and opponents in view, colored blue for MI6, red for Phoenix, and neutral in free-for-all. Walls hide the labels.
- **Environment**. Choose **Random** (the default), **Near**, or **Far** under **Respawn**. Players and bots use the map's spawn positions and facing directions when entering or respawning. **Near** favors the spawn closest to a living opponent. **Far** favors the spawn whose closest living opponent is farthest away. With no living opponent, the game picks a point at random.
- **Fixed Gun Emplacements**. Turn this on to add mounted guns where the map has placements. Approach a gun and press Action to mount it. Aim and fire with your normal controls, then press Action to dismount.
- **Explosive Scenery**. Turn this on to add the map's destructible props, including explosive barrels.
- **Grapple**. This option is under **Environment** and is on by default. Press **1** with default keyboard bindings or select the grapple on the weapon wheel. Aim at a map anchor and hold Fire to pull yourself toward it.
- **Mini-Vehicles**. Choose **Off**, **Tanks**, **Helicopters**, or **Random**. Random picks a type at each vehicle placement. Approach a vehicle and press Action to take remote control. While you drive or fly, your agent stays behind and can take damage. Use movement controls to drive the tank and aim controls to turn its turret. For helicopters, use movement controls to fly, look controls to turn, Jump to climb, and Crouch to descend. Press Fire to shoot or Fire mode / attachment to launch a rocket. The ammo display shows the remaining rockets and gun heat. Press Action again to leave remote control and destroy the vehicle. Each vehicle returns to its original position after 30 seconds. Sub Pen has no vehicle placements. Ravine leaves vehicles off.


The radar rotates with your view and shows a grey dot for each living opponent when radar is enabled. Contacts beyond 50 metres appear at its edge. The Arena HUD shows your credited kills and deaths. An environmental death counts as a death without awarding a kill.

During a round, press **Esc** to pause. **Restart Mission** starts a fresh round with the same settings, and **Quit Mission** returns to the main menu. Confirm with **Yes**.

When the round ends, **Match results** shows standings, kills, deaths, and the scenario's objective score or remaining lives. Use **Play again** to start a fresh round with the same settings, **Match options** to change the setup, or **Main menu** to exit multiplayer. Press **Esc** or the controller's back button to return to Match options.

**Quick Game** starts a ten-minute Arena match with a ten-kill limit and three bots. It chooses a map from the seven arenas with bot navigation.

Human character selection beyond Bond, split-screen, and online play are planned.

## Bot behavior

Team Player bots pursue the flag or hill when a nearby fight allows it. Guardians follow and defend teammates, including flag carriers. Judges favor the highest scorer, Assassins favor wounded opponents, and Vengeful bots remember the last opponent that eliminated them. Berserkers favor nearby fights. Collectors look for supplies, and Greedy bots will pursue pickups farther away and under more pressure.

Bots choose weapons based on distance, damage, rate of fire, and remaining ammunition. They carry spare ammo, take time to reload, and look for a pickup if they run out. Aggression affects firing bursts and how close a fight must be to interrupt an objective. Accuracy affects shot placement, reaction time controls the delay before a bot can fire on a target, and recovery rate controls the duration of stuns.

## Team Arena

In **AI bots**, enable at least one opponent, then choose each bot's **Team** in its settings. A 2v2 starts with Bot 1 and Bot 3 on the opposing side and Bot 2 on your side when all three are enabled. To change sides for a bot, select its **Team** row. **Friendly fire** is off by default and can be changed in **Player modifiers**.

Teams score one point per opponent eliminated. A team kill or self-inflicted death costs the team one point. A death without an attacker awards no point. The first team to the score limit wins. The HUD shows your team's score first, followed by the opposing score and your own kills and deaths. Radar shows MI6 in blue and Phoenix in red. Initial spawns and respawns use points assigned to each player's team.

## Uplink

Choose **Uplink** and pick a team. Each arena with bot support has three neutral satellite dishes. Walk up to a dish to claim it for your team. An opponent can take it when your team is off the dish. The dish, its radar marker, and the HUD indicator show who controls it. Gray is neutral, blue is MI6, and red is Phoenix.

Each dish generates one point per five seconds for its team. Two dishes score twice as fast, and three score three times as fast. Kills and deaths appear in the match results alongside each agent's contribution from the dishes they claimed. The first team to reach the score limit with the lead wins. A timed match uses the same score when time expires.

## Industrial Espionage

Choose **Industrial Espionage** and pick a team. Follow the gray disc marker on radar, then carry the disc to your team's computer terminal. The delivery earns one point for your team and unlocks the next weapon you do not own from the match's weapon set. A new disc appears at a randomly chosen location. Kills and deaths are tracked separately from deliveries.

The disc drops when its carrier dies. Either team can recover it. After 30 seconds on the ground, it returns to its previous spawn point. Radar shows both team terminals, and the HUD shows the disc icon while you carry it. Bots collect and deliver the disc, protect teammates carrying it, and target opposing carriers. Industrial Espionage is available on the seven maps that support bots.

## Demolition and Protection

Choose **Demolition** to play with MI6 attacking and Phoenix defending. **Protection** swaps those roles and uses the target on MI6's side. The attacking player starts with two satchel charges. The team earns a round by destroying the dish, and defenders earn a round when the timer expires. The dish and agents reset between rounds. Set **Rounds to win** and **Round duration** under **Game rules**.

The HUD shows remaining time and target health. Bots on the attacking side navigate to the dish and plant a charge. Defending bots gather near the dish and fight approaching opponents.

## GoldenEye Strike

Find both key halves for your team. One agent can collect both, or two teammates can collect one apiece. Completing the key triggers an orbital strike on a living opponent. A strike scores one team point. If a carrier dies before the key is complete, their half respawns at a map location. Radar shows the halves and the HUD indicates which ones your team holds.

## Assassination

The match assigns an assassin and a target. The assassin earns five points for killing the target. The target earns three for killing the assassin and takes over the role. Other agents can take over by killing the assassin. The game then selects a new target. Ordinary kills and deaths are tracked separately.

## Top Agent

Choose **Top Agent** on any arena with bot support. Each death uses a life. Agents respawn while they have lives left. The last surviving agent wins. If time expires or the local player runs out of lives with multiple bots still in play, the agent with the most remaining lives wins. A tied lead is a draw.

## Capture the Flag

Select **Capture the Flag** and choose your team. Walk into the enemy flag to pick it up and carry it to your base to score, even if your own flag is away. If a carrier dies, the flag drops where they fell. Touch your dropped flag to return it to base. A dropped flag returns after 30 seconds. The first team to reach the score limit wins.

The HUD displays team captures and personal kills and deaths. Radar shows flag locations, and the flag icon appears when you carry the enemy flag. Bots attempt to steal and capture flags, return dropped flags, and fight nearby opponents. Capture the Flag is available on the seven maps that support bots.

## King of the Hill

Choose **King of the Hill** for free-for-all play or **Team King of the Hill** for team play. Follow the gold radar marker to the map’s hill. Each living agent inside earns one point per five seconds spent in the zone, including while enemies are inside. Time accumulates across visits. Enemy eliminations earn one point. Self-inflicted deaths and team kills cost one point. In Team King of the Hill, teammates contribute to one score.

The default **Score limit** is 10 and can be changed under **Game rules**. A player or team wins once they reach the limit with the lead. The HUD displays the hill score alongside kills and deaths. Both scenarios are available on all seven arenas that support bots.

## Developer notes

`--solo-arena <map hash>` opens an arena directly for development. Arena sessions use an in-memory card to keep playtest progress out of campaign saves. Map, scenario, and character entries come from `mp_level`, `mp_scenario`, and `mp_characters` in the PS2 executable. The executable has separate handlers for joining, choosing a scenario, configuring bots, and changing rules, player modifiers, and environment options. Its team HUD displays both teams' scenario scores above the individual kill and death counters.

### Participant model

The match roster has stable slots 0–3 for humans and 4–7 for bots. Slots can be empty. Each occupied slot has its own team, skin, and starting health. `Rules` describes the roster and match settings. `Round` tracks the effective participants, scores, time, lives, and respawns. Human bodies use the engine's player tables. Bot bodies and AI keep their own tables.

A competitive match can start with two humans and no bots. Bot navigation still gates bot spawning, including on Ravine. The normal menu configures one human, and the local camera, HUD, audio listener, and input device can be assigned to a human slot independently of the roster.

Run `nf_loader_check <disc> --arena-participants` to exercise real player objects through scripted gameplay input. The probe checks movement, reciprocal kills and respawns from both local viewpoints, a four-human and four-bot roster, friendly fire, a human flag capture, a Protection round reset, and a bot-free match on Ravine.

The menu still needs controller assignment for additional human slots. The scripted probe sets the local slot before loading each match. The port keeps a single viewport, and it still shares engine state such as aim options and some camera and audio effects across players. Presentation RNG for arena drawing and HUD is separate from gameplay RNG. Full lockstep also needs a shared per-tick input format, an audit of the remaining gameplay globals and RNG calls, and a way to compare simulation state across processes.

## Objective markers

The map loader reads the objective marker kind from parameter 0 of placement type `0x26`. The PS2 executable filters these records by scenario before creating an object. Arena and Team Arena use none of them. Capture the Flag creates its flags and bases from these records as touch objectives. Both King of the Hill modes use the hill marker's mesh bounds as their scoring zone. Uplink creates three dishes that change team when touched. Industrial Espionage creates two team terminals and activates one disc location at a time.

Demolition and Protection each activate their own target dish. GoldenEye Strike activates one placement for each key half and chooses a new placement when a half respawns.

## Open playtest issues

- **Falling death leaves the player on the death screen.** David fell off a cliff and stayed on the death screen. Verify that an environmental death respawns the player without awarding a point.
- **Collision on active objective props.** The stray flags, discs, and terminals in Arena were render-only placeholders. When implementing each objective mode, verify which active props act as touch triggers and which should block movement.

## Implementation milestones

### First playable milestone

One human plays a free-for-all match with mouse and keyboard against one bot in arena `07000023`. The match uses a single camera. Each credited elimination earns one point. The first participant to three points wins and can start another round. Three points keeps the first build quick to test.

### Starting point

- The Apple Silicon baseline passed 1,010 unit tests. The `nf_loader_check` run against the local `SLUS-20579` ISO loaded arena `07000023` successfully.
- The [map loader](../src/engine/resetmap.cpp) recognizes multiplayer arenas and calls `MP_Start` and `MP_PostLoad_Init`. The [game loop](../src/engine/game.cpp) calls `MP_Update`. The [solo arena code](../src/engine/solo_arena.cpp) implements the start, update, kill, and respawn flow for the training round.
- The [player code](../src/engine/player.cpp) already handles weapons, damage, and death. `MP_RegisterBulletHit` tracks the attacker when it recognizes the object as a match participant.
- The [camera code](../src/engine/view.cpp) uses the local player count. Keep that count at one and track the opponent as a separate match participant. The existing mouse, keyboard, camera, and rendering paths can then serve the human player.

### 0. Explore the arena alone

David confirmed that he could spawn and explore `07000023` in the Apple Silicon build. The first walkthrough started unarmed, which left weapon pickups stuck in inventory. The starter pistol now puts the normal weapon controls in reach. Scripted checks verified firing on all eight maps, plus picking up and firing a second weapon, switching, aiming, and reloading in Atlantis.

### 1. Make a round work with a stationary opponent

The stationary-opponent milestone verified spawns on all eight arenas. In Atlantis, scripted play confirmed normal pistol damage, one point per elimination, a respawn, and a round win at three points. Restart from the pause menu reset the score and spawned a fresh opponent.

1. Extend the existing development entry point in the [app](../src/app/app_main.cpp) and load the arena through the existing map flow. Validate the arena before activating the mode. Gate the new round logic on the explicit launch request, since ordinary `--level` loads can already set the multiplayer flag.
2. Inspect the arena's spawn markers and choose two distinct valid positions. Spawn the human through the existing player path. Use a stationary opponent as a test fixture and verify that a normal projectile can hit it and receive kill credit through the existing damage path.
3. Use the existing match hooks to start, update, and end the round. Award points once per confirmed elimination. Suicides and environmental deaths award zero points. Respawn a defeated participant on a simulation-tick delay that pauses with the game. End the round at three points and cancel any pending respawn.
4. Show both scores and the winner in a small development display. Wire replay and exit through the existing game flow. Starting a fresh round resets the score, timers, and participants.

**Exit criteria.** A scripted run loads the arena, fires a normal weapon, earns exactly one point for the kill, and observes the opponent respawn. A second run reaches three points, ends the match, and starts a fresh round.

### 2. Give the opponent basic bot behavior

The first armed opponent used the campaign character controller with each supported arena’s navigation graph and a P2K pistol. Both participants use the multiplayer damage rules and score on credited eliminations. Either side can win at three points. Scripted checks verified a ten-node route around cover, a Bond win with the starter pistol, and a player win using the debug launcher loadout. Restart reset a completed round and Quit returned to the main menu. The disc loaded 224 navigation nodes in Atlantis and zero in Ravine. On all seven supported arenas, a scripted check observed the bot fire, score an elimination, and the player respawn. A separate check verified movement in Ravine’s solo exploration session.

1. Validate the arena's navigation data and collision with a simple route and a blocked route. Reuse the existing [navigation](../src/engine/ainetwork.h) and [combat helpers](../src/engine/drone_combat.cpp) where they fit. Choose the bot representation after verifying that it can receive damage, get kill credit, and follow a route.
2. Start with one weapon and a small set of behaviors. The bot locates the human, moves along a valid route, aims, and fires when it has line of sight. Update the bot on simulation ticks and use the same scoring and respawn path as the stationary opponent.
3. Verify both participants can score and win. Play a complete round with mouse and keyboard, then replay and exit. For a stuck bot, capture its position and behavior state with the simulation tick so the problem is reproducible.

**Exit criteria.** The human can launch the arena, finish a round against a moving and shooting bot, see the result, and play another round in the same app session.

### First implementation checkpoint

Confirm how `07000023` loads, where the two participants can spawn, and how the existing damage path identifies the opponent. Use those results to select the smallest safe implementation for the stationary fixture before adding AI behavior.

## Verification

- Use disc-free tests for score attribution, duplicate death notifications, respawn timing, pause, victory for either participant, and cleanup on replay or exit.
- Run `nf_tests` and `python3 tools/check_platform.py`. Build and run the shared code in the headless configuration as a portability check.
- With the local ISO, use scripted input to launch the seven bot-supported maps with four bots and Ravine in exploration mode. Check the radar, scoring, and respawns through a round. From the completed round, confirm Restart and Quit with the player alive and dead. Play a manual round to check the controls.
- Run the full `nf_loader_check` and launch campaign level `07000001` after leaving the arena. Verify ordinary campaign play, saves, medals, and codename progress. Keep disc data and captures out of Git.
