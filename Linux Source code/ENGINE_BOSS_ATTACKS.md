# Enemy projectiles and boss attacks in the port framework

Code: engine/enemies.cpp (EnemyWorld::attack_state, proj_step, draw_proj, end_state), engine/main.cpp (hit intake, knockdown 0xC/0xD, player push). Sources: disassembly of 125e:23BE (0x10), 125e:361F (0x11), 125e:4372 (0x14), 125e:49ED (0x15), 2211:0006/00D2/01E9 (projectiles). The type table for 0x10 (CS:2487, 20 entries) was read from the code, so types are now mapped to handlers without guesswork.

## Projectiles (10 slots)
Sprites from slot 7, frame = counter + base + 0x39, mirrored when the direction is +1. The animation loops; a projectile with direction 3 (stationary) disappears after the last frame. Movement X += direction * speed. Removal: direction -1 when X < 1 (absolute coordinate, not screen), direction +1 when X >= camera + 0x140. Hit: |projectile Y - player Y| <= 6, projectile X in [player X, player X + 0x23], damage 10, hit from behind (0xD) if the projectile's direction equals the player's direction, otherwise 0xC.

## State 0x10 by type
| Types | What it does |
|---|---|
| 2, 53, 54 | Y += G_3468, frames 6-9 hit by the far zone flag |
| 3, 22, 23, 24, 900 | frames 6-9 hit by the far zone flag |
| 77 | frames 4-8 hit by the far zone |
| 4, 200, 400 | frame 7: projectile, speed 25, base 4 (type 4) or 0, length 1, X = enemy X (left) or X+0x78 (right) |
| 13 | hit by the near zone, damage 10, then state 0 |
| 44, 500, 700 | frame 3: projectile from the middle of the hitbox, speed 25; type 44: base 5, length 3; otherwise base 0, length 2 |
| 300, 600 | frames 6-10, own hitbox: left (box_x1-40) in [px+10, px+45]; right (box_x2+40) in [px-10, px+25]; |dy| <= 8 |
| 100 | Y += G_3468, X += 5 * direction; frame 9: screen shake, damage 15 in the zone (enemy.X+0x32 in [px, px+100], |dy| <= 8), otherwise 7 |
| 800 | frames 3-10: |dy| < 12 and (px+0x32) strictly between X and X+100, damage +0x5AB, state 0xC |
The damage of regular attacks is taken from the template (+0x5AB). End of state: 0; for type 0, additionally Y += 3 (or -3 when direction is -1).

## State 0x11
- Type 200: frame 6 - 8 projectiles in rows Y = 50 + 20*i, speed 20, base 1, length 2; frames 5-16 shockwave: with direction -1 a player to the left of X-10 is pushed 10 to the left, enemies to the left of X-10 by 15; with +1 the same to the right beyond X+100 by 15.
- Types 300, 600: frame 2 - projectile speed 25, length 4, X = enemy X + 90 (in the code both directions use a plus; carried over as is).
- Type 700: frame 7 - stationary projectile (base 2, length 3) under the player.
- Type 800: frames 1-5 by the near zone 20; frames 6-13 along the whole line in front of the enemy (|dy| <= 12, any distance), 30. Type 900: only the second part.
- End: level 1 - health < 20: state 0x15, otherwise repeat 0x11 with health -1; other levels - state 0.

## State 0x14
- Level 5, frame 14, any type: the enemy appears next to the player (player facing left: X = px+20, facing left; otherwise X = px-50, facing right), Y = py.
- Type 100: frame 5 - teleport to the player's position; frame 11 - shake, damage 15 in the zone (|dy| <= 10), otherwise 7.
- Type 900: frames 11-15 - stationary projectile under the player in slot (frame - 10).
- End: levels 1 and 3 - state 0x15, otherwise 0x0F with counter 0.

## State 0x15
- Type 500: frame 11 - 4 projectiles from the right edge (X = camera + 0x140, Y = 60 + 30*i), leftward, speed 25, length 2.
- Type 800: frames 1-8 pursuit (X by 25, Y by 10 per tick, no dead zone) and hit by the near zone 20.
- End: type 77 - appears next to the player (like 0x14 on level 5) and enters 0x0F with counter 6; other types - state 0.

## Verified
- Build, bot runs on all 7 levels with any wave triggered (--wave N), no crashes. Forced boss entry into 0x10, 0x11, 0x14, 0x15 (environment variable PG_FORCE=0x11 etc., --god mode) on all levels without crashes; projectiles and hits are visible in the PG_DBG log. In screenshots the projectiles are drawn with slot 7 sprites (crescents, carrot, hourglass) with a shadow.
- The bot rarely triggers 0x11, 0x14, 0x15 by itself: the state is chosen by the boss AI (pg_ai); in the tests 0x10 was chosen most often.

## Assumptions and hypotheses
- The hit window of the regular attack 0x0F (middle of the animation) and the near zone check remain hypotheses.
- In the mech suit and for player 2, damage/effects are not implemented (the code has branches with the suit timer).
- The player's dodge states (5, 7, 0x19, 0x1A, 0x10, 0x11), in which the original exempts the player from some of the attacks, are absent from the framework, so the "outside the zone" branches hit whenever the player is vulnerable. The player's invulnerability timer +0x994 is in the original also set inside these attacks (20 ticks); in ours it is enabled after getting up.
- Screen shake (DS:26EA) is computed but not displayed.
- The condition for removing left-moving projectiles by absolute coordinate X < 1 is taken from the code literally; a projectile flies for a long time off screen.
- The position of bosses of types 100/800 on level 7 and the sequence of types 800/900 have not been checked against DOSBox.

## Level 1 boss
In the original (1BAC:0008), at health 30..50 state 0x14 (jump) is launched on every free tick, and the boss attacks almost continuously from the air. The port adds a pause: between jumps the boss fights on the ground for 60 free ticks (pg_ai2.cpp, ai_type100). The value 60 was picked by eye.
