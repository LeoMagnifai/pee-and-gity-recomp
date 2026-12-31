# Weapons, items and projectiles

## Hero with a weapon
- The hero's sprite does not change when holding a weapon. The "has weapon" flag (player+972) affects only the throw (state 0x13) and pickup.
- In 2260:1D94: if the player is in states 9, 0xA, 0xC, 0xD, 0xE (hit/fall) and +972==1, then +972=0, a free item (state 4) gets state 3, the player's X,Y. The weapon drops and disappears after the lift-off animation (frame 7, rise table).
- The weapon is visible only as an item on the ground and as a flying projectile.

## Projectiles (3 per player, arrays in the player structure)
+0x3842/0x3848 active, 0x384E X, 0x3854 Y, 0x385A direction, 0x3860 speed (20), 0x3866 damage (20), 0x386C item type.
Drawn via 2E89:07DA: id 50-52 (P1), 60-62 (P2) -> 2260:384B -> blit 3047:0257 (slot 15, frame = type, flip = direction, x = X - camera DS:26EE).
Movement is dir*speed per tick; removed when x < -0x27 or farther than X+300; a hit occurs when |dy| <= 6.

## Items (7 of them, 0x90 bytes, DS:0x68BB)
Loaded from DATA.DAT record 32 (99-byte header + 7*0x90).
Fields: +0 state (0 arc flight, 1 lying, 3 animation of a dropped weapon, 4 empty), +2 X, +4 Y, +6 direction, +8 type, +10 value, +12 arc step, +18 animation counter,
tables +22/+24 (dx: 3,5,10,20,15,10,5,3,3,3; dy: -60,-70,-75,-70,-60,-50,-40,-30,-20,-10), +82 rise, +102 flight frame, +104 arc length (9), +106 frame on the ground, +116 animation length (9).
Drawing: state 0: y=Y+dy[step]+0x41, X>=0x14; state 1: y=Y+0x46; state 3: y=Y+rise[c]+0x46, frame 7.

Template: slot0 type 6 (weapon, frame 7); 1 type 0 apple (frame 0); 2 type 6; 3 type -1 (frame 9); 4 type 6; 5 type -3 cake (frame 1); 6 type -2 (frame 11).
Pickup (2A0B/3CA6): type 0 and -3: score + 5 energy (max 100); -1: +1 special-move charge (+1022, max 6); -2: +40 energy; otherwise a weapon (+972=1, the type is remembered for the projectile).
Drop from a killed enemy (2260:3BCC): every second call (flag G_097A) takes the next slot G_0978 in a cycle 0-6, state 0, direction and X/Y of the enemy. The type of the dropped item depends on the cycle slot, not on the enemy.

## Sprites (slot 15, FX4 sets per level)
Sets 38, 39, 40, 63, 74, 80, 81 (mapping to levels 1-7 not verified). Frames: 0 apple, 1 cake, 3 and 4 food variants, 6 weapon with shadow (projectile, type 6), 7 weapon on the ground, 8 weapon in flight/icon, 9-10 flashes, 11 large food, 12 small box, 13 boss icon.
Sheet: assets/items_slot15.png.
Open: which exact frame for which level (check in DOSBox), purpose of frames 3, 4, 8, 12, 13.


## Clarifications (port stage)
- Drop: the arc step is set to 1 (not 0), the direction is taken from the enemy's byte +2. Pickup: the constant K for player 1 is 70 (0x46). The throw triggers on the pickup tick instead of a hit. Implementation: ENGINE_ITEMS.md.
