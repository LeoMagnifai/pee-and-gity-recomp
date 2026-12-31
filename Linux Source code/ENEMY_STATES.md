# Enemy states 0x10-0x17, 0x65 and enemy rendering

All addresses are in Ghidra notation (segment = raw + 0x1000). Source: Capstone disassembly of functions 125e:0007 (state tick), 1efc:0b55 (rendering), 2211:0006/00D2/01E9 (enemy projectiles), 2260:0823. Treat as reliable: the structure and numbers read from the code. The purpose (what an attack "means" in gameplay terms) is marked as a hypothesis.

## 1. Enemy structure (1507 = 0x5E3 bytes), new
The state is stored in byte +1. Each state has a byte triple {counter, ?, length}:
| State | counter/length | table (base) | stride | entry |
|---|---|---|---|---|
| 0 idle | +3 / +5 | +0x3C | 3 | {frame b, ?, dy b} |
| 3 walk | +6 / +8 | +0x3F | 3 | same |
| 4 | +9 / +0xB | +0x57 | 3 | same |
| 9 | +0x15 / +0x17 | +0x24F | 3 | same |
| 0xC / 0xD / 0xE | +0x1B / +0x1E / +0x21 | +0x282 / +0x2BE / +0x2FA | 3 | same |
| 0xF | +0x0C / +0x0E | +0x6F | 6 | {frame w, dx w, dy w} |
| 0x10 | +0x0F / +0x11 | +0xE7 | 6 | same |
| 0x11 | +0x12 / +0x14 | +0x15F | 6 | same |
| 0x14 | +0x2A / +0x2C | +0x3BD | 6 | same |
| 0x15 | +0x2D / +0x2F | +0x435 | 6 | same |
| 0x16 | +0x30 / +0x32 | +0x4AD | 6 | same |
| 0x17 | +0x33 / +0x35 | +0x525 | 6 | same |
| 0x32, 0x33 (types < 100 only) | +0x36 / +0x39 | +0x372 / +0x3AE | 3 | same |
| 0x65 death | +0x24 / +0x26 | +0x336 | 3 | same |
The counter starts at 1 (entry 0 is a placeholder); the state ends when the counter >= length. The entry's dx is multiplied by the direction (+2) and added to X (+0x5B7) every tick in states 0xF-0x17 (verified for 0x10).
Other fields: +0x5B1 type, +0x5AF sprite slot, +0x5B7 X, +0x5B9 Y (row), +0x5DF Z (height), +0x5A5 health, +0x5A7 max health, +0x5A9 damage of the normal attack (state 0xF), +0x5AB damage of the special attacks (0x10, 0x11, 0x15), +0x59F index of the target player (o1439). Template dump: tools/dump_enemy_templates.py, output assets/enemy_templates.json.

## 2. Which types actually exist in the levels (DATA.DAT, entries 10-16 = levels 1-7)
Template = {type, sprite slot}. Slot 4 is always type 333 (special object, see 1BAC:31A2); the last slot is the boss.
| Level (entry) | Types |
|---|---|
| 1 (10) | 3, 2, 5, 0, 333, boss 100 |
| 2 (11) | 3, 2, 0, 1, 333, boss 200 |
| 3 (12) | 3, 2, 5, 6, 333, boss 77 |
| 4 (13) | 4, 2, 5, 5, 333, boss 400 |
| 5 (14) | 13, 2, 77, 53, 333, boss 500 |
| 6 (15) | 3, 2, 99, 4, 333, boss 600 |
| 7 (16) | 3, 700, 5, 44, 333, 800, 900 |
Entries 7 and 9 (one template each): types 800 and 700 (launched from spawn 1054:019E when the previous boss dies, hypothesis). The mapping of entries to levels 1-7 is tentative (by order).
Type 0x150 (336) and 0x153 (339) are created by 1054:019E by shifting the frames by +3 or +6 (color variants of 333).

## 3. State 0x10 (125e:23BE): attack with a hit
General: the table's dx * direction is added to X; the handler is looked up by type (+0x5B1), table at CS:2487.
Groups by type:
| Types | What it does |
|---|---|
| 2, 53, 54 | Y += G_3468 (dash across rows), in frames 6-9 hits players that have the far-zone flag set (+0x599+2i) |
| 3, 22, 23, 24, 900 | similar, with a different set of conditions |
| 4, 200, 400 | in frame 7 creates a projectile (type 4: base 4, otherwise 0), X = enemy X (or +120 when the direction is +1) |
| 13 | hit on the near zone, fixed damage 10, then the enemy immediately goes to state 0 |
| 44, 500, 700 | in frame 3 a projectile from the middle of the hitbox ((+0x5C3 + +0x5C7)/2); for 44 base 5, length 3 |
| 77 | see code 2A59 |
| 100 | Y += G_3468, X += 5*direction; frame 9: screen-shake flag DS:26EA = 1 and a sound; hits everyone except players in states 5, 7, 0x19, 0x1A, 0x10, 0x11 (jump, dodge, special move), damage 10/15 inside the zone and 5/7 outside it (on screen) |
| 300, 600 | see 3077 |
| 800 | see 338E |
Hit on a player: energy -= damage (+0x5AB for 0x10, +0x5A9 for 0xF) * difficulty multiplier W[0xB0]; in the mech suit the suit timer (+957) is drained instead of energy. If the enemy's and the player's directions match, the player enters state 0xD (hit in the back), otherwise 0xC. Sound - 348D:023C.
Hypothesis: G_3468 (-3..3) is the vertical dash speed, set by the AI handlers when they pick 0x10 (the previous document called it "throw direction"; judging by the code it is rather a Y speed).

## 4. Enemy projectiles (10 entries of 0x12 bytes, DS:0x3ED2)
+0 active, +2 frame counter, +4 base frame, +6 animation length, +8 X, +0xA Y, +0xC Z, +0xE direction (-1/+1, 3 = stationary effect), +0x10 speed.
- Rendering 2211:00D2: blit 3047:0257(x = X - camera, y = Y + Z, slot 7, frame = counter + base + 0x39, flip = direction). The animation loops; with direction 3 the projectile disappears after the last frame.
- Tick 2211:01E9: X += direction * speed (with direction 3 it does not move). It is removed when it leaves the screen (X < 1 for -1, X > camera + 0x140 for +1). Hit: |dy| <= 6, X in the range [player X, player X + 0x23], the player is not in states 0xC/0xD and not in the invulnerability window; damage 10 (energy) or 7 (suit); state 0xD/0xC by the same direction rule. The projectile is not removed on a hit (repeated hits are blocked by the player's invulnerability timer +0x994+2i, hypothesis).

## 5. State 0x11 (125e:361F): special attack
| Type | What happens |
|---|---|
| 200 | frame 6: sound (2), 8 projectiles in rows Y = 50 + 20*i (i = 0..7), speed 20, length 2, base 1; frames 5-16: shockwave, pushes players and enemies in the facing direction (player to the left of the enemy: 10 px per tick, 2 in the suit; to the right: 15) |
| 300, 600 | frame 2: one projectile, speed 25, length 4, base 0, X = enemy X + 90 in the facing direction |
| 700 | frame 7: a stationary projectile (direction 3, base 2, length 3) under every living player (the player's X, Y) |
| 800 | frames 1-5: hit on the near zone, damage 20 and state 0xC; frames 6-13: hits the rectangle in front of the enemy (|dy| <= 12) - 20 energy, or 30 in the suit |
| 900 | like 800, but only the second part |
End: on level 1, if health < 20 - state 0x15, otherwise repeat 0x11 (counter to 0, health -1 per repeat); on the other levels - state 0.

## 6. State 0x14 (125e:4372): teleport/jump to the player
- Type 100: frame 5 - the enemy is moved to the target's X/Y (+0x59F); frame 11 - screen shake and a hit on everyone in the X window (damage 10/15).
- Type 900: frames 11-15 - stationary projectiles at the X/Y of both players (two per frame).
- Level 5 (W[341F] == 5): frame 14 - the enemy appears next to the target.
- End: on levels 1 and 3 - state 0x15, otherwise 0xF (counter +0xC = 0).

## 7. State 0x15 (125e:49ED)
- Type 500: frame 11 - 4 projectiles from the right edge of the screen (X = camera + 0x140, Y = 60 + 30*i, direction -1, speed 25, length 2, base 0).
- Type 800: frames 1-8 - the enemy chases the target (by 25 per tick in X, by 10 in Y) and hits the near zone (20 energy, state 0xC) - a dash attack.
- Type 77: at the end - sound (2), the enemy appears next to the target (offset +0x14 or -0x32 depending on direction), turns toward it and goes to state 0xF starting from frame 6.
- Other types: at the end - state 0.

## 8. States 0x16, 0x17 and 0x65 (125e:4E48, 4EB1, 431D)
They only play an animation without movement. On completion 0x16 goes to state 0x11 (counter to 0), 0x17 to state 0 (+3 = 0), 0x65 deactivates the enemy (+0 = 0, death animation). What switches on 0x16 and 0x17 was not found in the AI handlers (probably a level script or boss code, not analyzed).

## 9. Enemy rendering (1EFC:0B55, called from 2E89:0C00)
1. Type >= 100 (table CS:0BAA, 15 states) - blit 3047:0604(x, y, slot, frame, flip). This is a version of 0257 where a frame >= 13 is taken from the next slot (frame - 13, slot + 1).
2. Type < 100 (table CS:1D99, 17 states, with 0x32 and 0x33 added) - blit 3047:0257 and then 2260:0823.
3. Parameters: x = X - camera (DS:26EE), y = Y (+0x5B9) + Z (+0x5DF) + entry dy, slot = +0x5AF, frame - from the state entry, flip = direction (+2).
4. Exceptions: state 0x16 on level 1 forces direction -1; type 333 in state 9 is always drawn with flip = -1; state 0x11 for types >= 100 selects a branch by level (jump table CS:1430 indexed by W[341F] - 1, 7 variants), not analyzed.
5. 2260:0823(x, y, state, ?) - overlays a slot 7 effect on the enemy's feet in specific map zones: level 1, X 0x62C-0x749; level 3, X 0x410-0x604. States 1, 3, 4: frame 0x33 + (tick & 3); 0xC, 0xD, 0xE, 0x65: frame 0x37 + (tick & 1); others: 0x36 + (tick & 1). The purpose (water, fire or mud) is to be determined from the slot 7 sprites [hypothesis].

## 10. Addendum: transitions between states
Who sets a state and when (found by a direct search for writes to +1 across the whole code and by spawn calls):
| State | Who sets it |
|---|---|
| 0x17 | only spawn 1054:019E (the start_state parameter). All level waves and periodic reinforcements (125e:0007) create enemies in 0x17. This is a spawn-in animation: on completion - state 0, direction 0. The AI is not called in 0x17 |
| 0x14 | (a) the AI of types 4, 7, 13 (1750:2A08): on an odd value of the pace counter +0x5B3 (1459), when the enemy is not walking; (b) the AI of type 100 (1BAC:0008): at health 30..50; (c) the AI of type 900 (1BAC:2A43); (d) the end of states 9 and 0xC on level 5 or for type 900; (e) player combat 2260:3CA6: special attack 0x10 on an enemy with flag +0x5E1 (1505) == 1 on levels 3, 7, 8 (the player loses 5 energy, the enemy jumps instead of taking damage), a normal hit (attack counter > 7) on such an enemy on levels 3 and 5 |
| 0x15 | the AI of types 77, 500, 800 and the end of 0x11 (level 1) and 0x14 (levels 1, 3) |
| 0x16 | no writes found. Most likely an unused state (it is accounted for in the invulnerability checks and in rendering) |
| 0x65 | 2A0B:04DA (hit by a weapon thrown by the player): if health after the hit is <= 0, sound 5 and 0x65, otherwise the enemy falls into 0xD |
| 0xE | player hit 2260:3CA6, if health < 1 (sound 5, for types 300..349 sound 7), counter +0x21 = 1 |
In states 0xC, 0xD, 0xE, 0x14, 0x15, 0x16 the enemy is invulnerable to player hits (check in 3CA6), and for 0x14-0x17 the AI dispatcher does not call it.
Endings: 0xD - sound 2 on the 5th frame, at the end: health <= 0 - the enemy disappears, otherwise state 4 (gets up); 0xE - the enemy disappears; 0x65 - the enemy disappears. States 9 and 0xC: 125e:0007 has both an inline variant (on level 5 and for type 900 - 0x14, otherwise 0) and a table variant (at the end state 4 with counter 1). Which one executes has to be checked in DOSBox.
By the code, state 4 is not a defense but a short animation with an X offset from the table and a Y jitter (slot index % 3: +1 or -1), without hits; after it the enemy goes to state 0. Hypothesis: a retreat or a stance after being hit.

## 11. Addendum: the remaining groups of state 0x10
The hit is the same everywhere (far-zone flag +0x599+2i, the player's invulnerability timer +0x994+2i <= 0, damage * W[0xB0], 0xD with equal directions, otherwise 0xC); what differs are the frame windows and the hitbox.
| Types | Hit frames | Notes |
|---|---|---|
| 2, 53, 54 (24DB) | 6-9 | every tick Y += G_3468 (dash along the row) |
| 3, 22, 23, 24, 900 (265E) | 6-9 | no movement in Y |
| 13 | any frame | fixed damage 10, then immediately state 0 |
| 77 (2A59) | 4-8 | like 265E |
| 300, 600 (3077) | 6-10 | own hitbox: enemy with direction -1: hitbox left edge - 40 in [player X + 10, + 45]; with +1: right edge + 40 in [player X - 10, + 25]; |dy| < 8; both players are checked separately; energy damage ignoring the suit |
| 800 (338E) | 3-10 | |dy| < 12, player X + 50 in [enemy X, enemy X + 100]; always state 0xC |
| 100 (27C8) | 9 | Y += G_3468, X += 5*direction, screen shake; damage 10/15 inside the zone and 5/7 outside it |
The frame windows were obtained from comparisons in the code, bounds are inclusive [hypothesis: off-by-one errors are possible].

## 12. Addendum: state 0xF (normal attack, 125e:110B)
Damage +0x5A9 * W[0xB0], near-zone flag +0x5A1+2i, sound 348D:023C(0) (sound 8 for type 99). Groups by type and by the frame window of counter +0xC:
| Types | Frames | After a hit |
|---|---|---|
| 0, 53 | 5-14 | knockback: X -= 4*direction, state 0, the player gets an invulnerability timer of 20 |
| 99 | 0-19 | invulnerability timer 20 |
| 1 | 6-13 and 1 | - |
| 2, 3, 22, 23, 24, 77 | 2-6 | state 4 (step back) |
| 4, 7, 300, 400, 500, 600 | 2-5 | - |
| 5, 13, 44, 100, 800, 900 | 3-11 | - |
| 6 | 2-9 | - |
Correction to ENEMY_AI.md: state 0xF is the normal attack, not "spawn-in".

## 13. Addendum: AI of type 100 (1BAC:0008, level 1 boss)
It was not in the table before. The target is player +0x59F.
- |dy| <= 10 and |dx| <= 100: from idle to state 4; if the player is in the near zone (+0x5A1 or +0x5A3) - to state 0xF.
- |dy| >= 20 and |dx| >= 150: from idle to state 3 (walks).
- From idle: counter +0x5B3 grows, at 15 it is reset and the boss goes to 0x10 (dash), G_3468 = +3 if the player is lower in Y, otherwise -3.
- From walking: straight to idle (a step of one tick).
- At health from 30 to 50 every tick sets state 0x14 (counter +0x2A = 0). This is the jump phase; the AI is not called in 0x14.
Type 0 (1750:0000) has been analyzed, see ENEMY_AI_2.md.

## 14. Addendum: rendering of state 0x11
For types >= 100: on level 5 nothing is drawn (branch 1A22); on the other levels, after the normal blit, types 800 and 900 draw in frames 6-11 a line of 25 slot 7 sprites with a 20 px step in the facing direction (start X + 80 for +1 or X - 10 for -1). Frame: 800 - 0x41 (frames 6-11) and 0x42 (frames 12-13), 900 - 0x43. This looks like a strike trail, [hypothesis: the hitbox of the 800/900 attack is tied to it, but by the code it is shorter].
Spawn: 1054:019E(template, type (0 = from template), X relative to the camera, Y, health, initial state, direction). Correction: I previously called the fifth parameter the height Z, but by the code it is health (+0x5A5 and +0x5A7). The initial enemy list of the levels is at 1054:0F56, further waves, judging by the calls, are at 31CD:05A5, 31CD:0968, 371E:0000, 393D:0533, 3BBD:007D (contents not analyzed).

## 15. Unfinished
- The body of the 0x11 and 0x14 branch for types that are not in the tables (by the code they only go through the animation).
- The wave functions 31CD, 371E, 393D, 3BBD (spawn conditions by screen position).
- (type 0 and the sounds are analyzed, see ENEMY_AI_2.md and SOUNDS.md)
