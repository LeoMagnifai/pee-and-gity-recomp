# Items and weapons in the port skeleton

Code: engine/items.h (the ItemWorld structure), hooked in engine/main.cpp, the enemy death hook in engine/enemies.cpp (EnemyWorld::on_kill).

## What has been ported
- Loading of 7 items from DATA.DAT record 32 (99-byte header + 7 x 0x90). The starting state of all is 4 (empty).
- Drop (2260:3BCC): when an enemy dies from a player's hit, every second call takes the next slot 0..6 cyclically, sets state 0, arc step 1, and the direction and coordinates of the enemy. The item type depends on the slot, not on the enemy: weapon, apple, weapon, charge, weapon, cake, food.
- Arc and ground (2260:38D8): the dx/dy tables and the arc length are taken from the item record, drawing from slot 15 (the flight and ground frames are also from the record).
- Pickup (2260:3CA6): on combo ticks 1, 5, 9, 13, 17, 18, if the item lies on the ground and falls within the Y window (py+70 within item.y+0x41..0x55) and the X window (by the facing side). Apple and cake: score and energy +5. Charge: score and the special attack counter (maximum 6). Food: energy +40. Weapon: taken only if the hands are empty. The player enters state 8 (table +410, 5 ticks).
- Throw: if a weapon is in hand and there is nothing to pick up, instead of a hit the player enters state 0x13 (table +179, 5 ticks) and a projectile is created: speed 20, damage 20, start at px+0x23.
- Projectile: moves by dir x 20 per tick, disappears off-screen or on the first hit (band |dy| <= 6), drawn with the frame of type (6), mirrored by direction.
- Weapon loss: when the player is knocked down, the weapon drops as an item in state 3 (falling animation).

## Verified
- Build, a bot run of all 7 levels for 4000 ticks each without crashes, the window launches under Xvfb.
- The apple flies out in an arc and lands on the ground (screenshot). The bot picks up food and charges (score 500-600, charges 2), takes a weapon and throws it; in level 2 a projectile hit an enemy (two hits in 1500 ticks).

## Hypotheses and assumptions
- The projectile hitbox in X (x-8..x+8) was chosen by me; the original hit code (possibly 2A0B:04DA) has not been analyzed.
- The item direction = the enemy direction, which is set at death as -dir of the player (per the text of 3CA6).
- The drop is called only from a player's hit; in special attacks (with the condition DS:96CE & 1) and in deaths from projectiles the original may behave differently.
- The first effective dropped item in the test turned out to be in slot 1: perhaps the initial value of DS:0978/097A differs (the counter was not checked in DOSBox).

## Not done
Score and charges are only counted so far (no HUD), special attacks 0x10/0x11 do not use charges, the pickup (6) and throw (2) sounds are not played, player 2.
