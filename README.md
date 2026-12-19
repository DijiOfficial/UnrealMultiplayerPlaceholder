# Beatdown

> Temporary working notes. To be cleaned up and polished later.

"Beatdown" is a temporary name. C++ class names avoid the game name (`Match...`, `Fighter...`) so a later rename only touches the module.

## The game
Third-person, melee-focused free-for-all arena fighter for 2-6 online players.
- Rounds end when a player reaches the score target; dying costs little, so fighting always beats running away.
- Players fight mobs for loot and fight each other. Loot is never required: anyone can kill anyone.
- A special ability that changes when you die, paid for with Power.
- Roguelite power-up picks between rounds.

## Project
- Unreal Engine 5.9, C++ module `Beatdown`, project at `Beatdown/Beatdown.uproject`.
- Blueprints hold the readable structure and call C++ nodes; the logic itself lives in C++.
- Gameplay Ability System for abilities, OnlineSubsystemNull for LAN and editor testing.
- Git LFS for binary assets (see `.gitattributes`).

## Changelog
- 2026-12-17: Added lock-on targeting.
- 2026-12-17: Added light and heavy melee attacks (lunge, tracking, client-detected hits confirmed by the server).
- 2026-12-17: Attacks turn smoothly toward the stick direction or the locked target during the tracking window, never snapping.
- 2026-12-17: Added an Elden Ring style camera: camera trails behind the player more when running (smoothed), auto-rotation behind the moving player, pitch settling to a default height.
- 2026-12-17: Added a lock-on marker on the locked target.
- 2026-12-17: Removed the Unreal template code and content; kept assets moved to `Content/Beatdown/Art`.
- 2026-12-17: Camera trails less toward and away from the camera than sideways, so the player stays on screen.
- 2026-12-17: Data-driven melee: attack and moveset data assets, one generic melee ability, light combo chains with combo cancel windows, and a 0.3 s input buffer (Project Settings > Game > Combat).
- 2026-12-17: Attack movement comes from lunge windows (several per montage, each with distance, speed curve and lock-on snap) instead of animation root motion, so attacks also turn toward the stick when not locked on.
- 2026-12-19: Attack movement comes from animation root motion with Motion Warping (faces the stick or the locked target, closes the gap to the locked target); lunge windows removed.

## Design decisions

### Stamina and Power are owned by the client
Stamina and Power live on the owning client only. They are not server-authoritative and are not replicated to other players.

I am aware this lets a modified client cheat these values (for example infinite Power for the special ability), and that the server cannot validate costs against them. I decided against server authority for these values on purpose:
- This is not a AAA competitive game; cheating on local values is an accepted risk.
- It keeps server-owned data and network traffic to what is needed.

Health stays server-authoritative, because it decides kills and score.

Effects on another player's Stamina or Power (for example a drain ability) are still supported: the server asks the owning client to apply the change.

### Melee hits are detected by the attacking client
The attacker's own machine decides what a melee swing hits and tells the server. The server does not run its own hit detection; it only confirms each reported hit with a light plausibility check (for example the target is within reach) and then applies the damage, since Health stays server-authoritative.

I am aware a modified client could report hits it did not make, within what the check allows. I accept this on purpose:
- Hits feel right for the attacker: what connects on your screen counts, even with lag.
- Cheating is not a big concern for this game, the same reasoning as for Stamina and Power.

### Combo timing is decided by the attacking client
The attacking client decides when the next combo attack starts (combo cancel windows, input buffer, combo continue time) and sends the chosen attack to the server with the ability activation. The server only checks that the attack belongs to the fighter's moveset; it does not check the timing, because its timing lags behind the client and would reject valid chains. Cutting a combo short by a few frames gives no real advantage.
