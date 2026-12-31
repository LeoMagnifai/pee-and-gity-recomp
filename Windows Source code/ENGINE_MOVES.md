# Sounds, player projectile, jump and run in the port skeleton

Sources: 2260:3CA6 (hits), 2A0B:04DA (input), 2260:38D8. Code: engine/main.cpp, enemies.cpp, items.h.

## Player projectile (start of 3CA6, found)
- Every step: x += speed * direction. The projectile disappears when x < -0x27 or x >= player X + 300 (not relative to the camera; I used to think otherwise).
- Hit: the enemy is active, |enemy Y - projectile Y| <= 6, box_x1 <= x + 0xF <= box_x2. Enemy states are not checked (in the port only items 333..350 are excluded - my decision). One projectile can hit several enemies.
- Damage = projectile damage (20), score = damage * DS:00B0. Death: sound 5 (7 for types 0x12D..0x15D), state 0xE, counter 0, no item drops. Otherwise sound 0, state 0xC. The enemy's face = -projectile direction.

## Run, jump, attacks (04DA, 3CA6)
- A double press toward a side within 5 ticks: run (table 71, speed 10; in the suit 632, 15). Running continues while the direction is held.
- B: jump 5 (table 290, 9 ticks, drift 4 toward the held side); from a run - 0x19 (350, drift 8). A jump is cancelled by a hit on the player.
- A in a jump (when pause +14 == 0): 7 (table 320) or 0x1A (380) with the same tick number, sound 1. Hits on every tick: |dy| <= 8, zone dir -1: +0x28, +0x1E; dir +1: +0x50 (in the suit also +0x6E). Damage 10 (20 at power > 0x45), in the suit 25; power +1; score 10; the player is knocked back 10; an item drops on a kill.
- A from a run: attack 2 (table 86, 6 ticks, sound 1 in the first): hits on ticks 1-3, zone +0x28/+0x32 (dir +1: +0x50), damage 10 (15 at power >= 70), in the suit 25; power +1; score 20.
- A+B and C - see ENGINE_SPECIALS.md. In the suit the same run and jump work (tables 632, 647, 677, 707, 755, 737).

## Sounds
- One channel, a new sound cuts off the old one; sounds 8 and above block the others for 5 ticks. WAVs are read from assets/sounds (8-bit, 8192 Hz), mixed into the music.
- Hooked up: hits on enemies (0/5/7), 2 and 4 in special attacks, 1 on a jump, an attack from a run, a throw, 6 on pickup, 0 on a hit on the player (hypothesis), 7 and 10 in the scenes.
- Not hooked up: the hero's shouts when hit (1 in states 9/0x11), sounds 8 and 9 (boss, type 99, level 4 scene), enemy hit sounds with exact frame alignment. The result was not checked by ear.

## Not done
Grab 0x12/0x28/0x29: per 04DA it starts by pressing A during a combo if a suitable enemy is nearby (type < 100, not a shield): the enemy receives 8 (16 at power > 0x45), goes to 0x65, the player to 0x12; the continuation (0x28, 0x29, enemies 0x32/0x33) depends on the enemy handlers and has not been analyzed. Player 2 (second key set, structure DS:0x39A3, sets 13 and 31) is not connected.

## Debugging
PG_MOVE=1 enables double presses, jumps and an attack from a run in the bot; PG_DBG=1 prints jumps, runs, attacks.
