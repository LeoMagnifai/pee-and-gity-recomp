# Grab and player 2 in the port framework

## Grab
- Entry (walking, not in the suit): enemy in state 3, type < 100, no shield, |dy| from 1 to 4, distance by zone (dir -1: px+0x28 or px+0x1E; dir +1: px+0x50 or px+0x46). Enemy -> 0x32, player -> 0x28 (table 1267, 8 ticks).
- Hit A in 0x28: the enemy in 0x32 takes -5, score +5; player -> 0x29 (table 1252, 5 ticks), enemy -> 0x33 (then back to 0x32). Third hit: enemy goes to state 0xC, grab released. Enemy death -> 0xE.
- Finisher 0x12 (A on combo ticks 4, 8, 13): health -8 (when power > 0x45, another -8 and power++), a living enemy -> 0xD, a killed one -> 0x65. The tick conditions are simplified (hypothesis).
- The durations of 0x28/0x29/0x12 are derived from the table lengths (hypothesis).
- Enemy handlers: 0x32 holds as long as the grab exists (grab_flag), otherwise -> 0; 0x33 -> 0x32 when it finishes.

## Player 2 (Gity)
- Hero[2] structure: sprite sets 13/31 (Pee: 21/27), player_struct(..., 1) tables, its own HUD (x0=190), its own score, health, charges.
- Shared item pool. The camera follows the leader, waves are triggered by the leader's px.
- Enemies: one target per enemy (retarget as in 1EFC:000C - the nearest by |dx|+|dy|), damage and knockback are handled separately for each player, enemy projectiles are checked against both.
- Death of one hero: it drops out while the other is alive; both dead - level restart.
- The P2 start position (cam+0x50, y=112) is a hypothesis.

## Controls
- P1: arrow keys, Z/Space = A, X = B, C = C.
- P2 (my keys, not from the original): W/A/S/D, F = A, G = B, H = C.
- F2: enable/disable player 2. Launch with --two: two players right away. Keys 1-7: load a level.

## Verification
- One player: the bot run result on level 1 is identical to the state before the refactor (score=109, px=409), no crashes on levels 1-7.
- Two players: runs on levels 1, 2, 4, 5 without crashes; the screenshot shows both heroes, two HUDs.

## Not done / hypotheses
- Special attack sound: 4 for P1, 3 for P2 (not wired in).
- Jump attack 7 lasts 5 ticks in the original; in mine it lasts the whole jump.
- Lives, difficulty multiplier, enemy health HUD - not implemented.

## Update: jump attack
- The jump attack (7 / 0x1A) now lasts 5 ticks and then returns to a regular jump; the position counter in the table is preserved (per the analysis: when P14 > 4 the state returns to 5 with P12 = P13).
- Hypotheses: for 0x1A the return is the same as for 7; a new attack within the same jump is possible on a new A press; the last tick of the attack is already drawn with the regular jump frame.

## Update: Gity sounds
- Verified against code 3CA6: the shout on the first tick of special attacks 0x10 and 0x11 depends on the player (player 1 - sound 4, player 2 - sound 3). The other sounds (1, 2, 5, 6) are shared by both heroes; there are no other differences between Pee and Gity in the combat code.
- This is wired into the framework for both special attacks. Not verified by ear.

## Update: combo and speed (from Windows feedback)
- Combo 0x0F. Analysis of 04DA/3CA6: the counter runs on ticks 1-3, 5-7, 9-11, 13-19; on 4, 8 and 12 there is a pause with timer P24 (4 ticks). From the pause, the chain continues either with a new A press (on 4 and 8 always, on 12 while the timer has not expired) or with a hit landing (P25 = 1) - then the chain continues by itself. Without a press and without a hit the combo ends. Therefore a series of attacks from a single press when hitting an enemy is original behavior, while a miss gives a single jab. The framework now does exactly this (previously the whole series always ran).
- Speed. The wait 2A0B:001E waits until the DOS clock reading (INT 21h/2Ch) advances by more than the specified 50 ms. The DOS clock changes on BIOS ticks (18.2065 Hz, step of about 54.9 ms), so the real game step is, by hypothesis, 54.9 ms (18.2 steps per second), not 50. The logic step was changed to 54.9254 ms; the --tick N parameter sets a different step in ms. The hypothesis has not been verified on the original.

## Update: speed from the original's video
- Analysis of a recording of the original (DOSBox, 60 fps): the whole screen changes once every 6-7 frames (about 9.2-9.5 times per second), the camera shifts by 8 pixels per such change while walking, about 72 pixels per second. My previous build had 3 frames per step (20 per second) and 8 pixels per step, about 180 pixels per second.
- The earlier 54.9 ms hypothesis is wrong: it did not explain 105 ms. The probable cause is DOSBox's own speed limiting, not the configured 50 ms pause.
- The logic step is now 100 ms (10 per second, slightly faster than the original), and output runs at the display rate (60 fps): the camera, heroes, enemies, projectiles and items are interpolated between the last two logic steps (jumps larger than 48 pixels are not smoothed). Sprite animation frames still change in logic steps, as in the original.
- The --tick N (ms) parameter changes the logic step.
- Noticed in the original's recording: its HUD is richer than mine (1P line, score, HIGH, PUSH START prompt, portrait, health bar, enemy face, timer/number). This is on the to-do list.

## Update: combo by presses only
- Per feedback from the original's recording: one A press gives one attack. My reading of P25 (a hit continues the series by itself) was wrong: the condition in 04DA belongs to the handling of the A press, not to auto-continuation. Now from the pause at 4, 8, 12 the chain continues only on a new A press (a press during an attack is remembered until the pause); if not pressed within 4 steps, the combo ends.

## Update: 16% movement speed boost
- Experiment on request: the hero's displacement per step (walking, running, sliding, jumping) is multiplied by 1.16 with the fractional part accumulated. The multiplier is not applied during attacks, special attacks, grab, falling and pickup; attacks and enemies run at their previous speed.
- The --boost X parameter changes the multiplier (1.0 = as in the original).
