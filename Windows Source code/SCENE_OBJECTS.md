# Scene objects by level

The scene object arrays (DS:387C, 389A, 38B8, 38D6, 38F4, 3912, 3930; 15 words each) live inside
the player 1 structure (base DS:3474) at offset 1032 and are loaded together with the level record from DATA.DAT
(records 1,21,25,28,26,29,30; data: 99 + 1032 + 30*k bytes). Array order: active, x, y, (38D6), (38F4), base, cycle.
The fields 38D6 and 38F4 are zero on all levels.

Drawing (2E89:0019): frame = base + (counter DS:96CE %% cycle), sprite from slot 0 of the FX4 set,
position (x - camera, y). 
## Slot 0 sets (found)
The EXE contains seven consecutive blocks of calls to the sprite loader 3047:000C (file offsets 0x271F, 0x2861, 0x29A3, 0x2ACF, 0x2C11, 0x2D58, 0x2E85), one per level. The block order is confirmed by slot 15: sets 38, 39, 40, 63, 74, 80, 81 match the level order in ITEMS_WEAPONS.md. Slot 0 for levels 1-7: FX4 set 5, 0x2F (47), 0x41 (65), 0x2F (47), 0x1D (29), 0x37 (55), 0x52 (82). Level 7 also has slot 1 = set 0x53 (83), whose purpose has not been determined.
Contents: 1 - large wall chunks (4 frames); 2 and 4 - flame (frames 0-2) and sky with lightning (3-5); 3 - board (1 frame); 5 - dots (0-2) and lattice windows (3-5); 6 - smoke (0-2) and rays (3-4); 7 - smoke, striped beams, elevator panel, plates, small icons (14 frames). Sheet: assets/scene_slot0_sets.png.
Verification: the objects of levels 2 and 4 (flame), at position (x - camera, y) in the buffer, land exactly on the candles and wall bowls; this is visible in the engine. The sprite anchor is the top-left corner.

The special branches for levels 1, 3, 4, 7 are described in WAVES.md and are not repeated below.

Format: (x, y, base frame + cycle length).

## Level 1
(614,62,f0+3), (784,62,f8+3), (1664,0,f0+4)

## Level 2
(395,0,f0+3), (411,0,f0+3), (576,0,f0+3), (592,0,f0+3), (1248,0,f0+3), (1264,0,f0+3), (1355,0,f0+3), (1371,0,f0+3), (1536,0,f0+3), (1552,0,f0+3), (2155,0,f0+3), (2171,0,f0+3), (2336,0,f0+3), (2352,0,f0+3), (0,0,f0+3)

## Level 3
(2144,-100,f0+1)

## Level 4
(400,4,f3+3), (1424,4,f3+3), (738,0,f0+3), (898,0,f0+3), (1058,0,f0+3), (1218,0,f0+3)

## Level 5
(1248,20,f3+3)

## Level 6
(992,0,f0+3), (2432,0,f0+3)

## Level 7
(704,4,f1+3), (1600,30,f10+4), (2080,116,f7+3), (1914,84,f4+1), (2016,4,f2+1), (2016,52,f3+1), (2016,100,f4+1), (2016,148,f5+1), (1728,164,f0+1), (1872,164,f0+1), (2000,4,f1+1)

The data is also in assets/levels/scene_objects.json. Simple objects (frame = base + counter % cycle) are wired into the engine. The special branches are not implemented: the door on level 1 (object 2 has base 8 with 4 frames in the set, i.e. the frame is set by code), the falling board on level 3, the lightning and 13 objects of level 4, level 7. The draw order of the objects relative to the hero and enemies has not been determined (in the engine the objects are under the hero).

# Special branches (2E89:0019)

The function is called once per frame. The counter DS:96CE (c) grows by 1 per frame. Slot 0 is the level's set (table above). Arrays are indexed from 0; the indices in the formulas below are object numbers in the level record.

## Level 1: floor collapse
- DS:3463 (timer) is set by wave 1; then it grows by 1 per frame. At the value 10, DS:09F8 = 1 is enabled and sound 7 plays. After that 09F8 grows by 1 per frame, at 2 all players and enemies are switched to state 0xC (knocked down), at 12 objects 0 and 1 are disabled.
- Objects 0 and 1 (x=614 and 784, y=62) are drawn with slot 0 frames numbered 0 and 1 (intact floor) while 09F8 < 1. Then: at 09F8 = 1..3 - slot 0, frame i+2 (cracked floor); at 5..7 - slot 1 (set 14), frame i; at 9..11 - slot 1, frame i+2 (debris). In all three cases y = object_y - 8 * 09F8, i.e. the floor cracks and the debris flies up. At 09F8 = 4 and 8 nothing is drawn. The base field (8) is not used here.
- Object 2 (x=1664, y=0): if the camera is to the left of x and c % 30 < 6, slot 1 is drawn, frame (c % 30) / 2 + 4 (flash-glint, frames 4-6). The active flag is not checked.

## Level 3: falling board
- When the camera > 0x75B, 09F8 = 1. After that, for each active object (0..4), 09F8 grows per frame and is capped at 5.
- Slot 0, frame 0 is drawn at (x - camera, y + 09F8 * 0x28): from y=-100 to y=100 over five frames, then it stays there. At values 3 and 4 (the original checks 2 < 09F8 < 5) the hit on players is checked: for player 1 (if in the game) the condition is x-0x1E <= X+0x28 <= x+0x82, for player 2 the condition is x <= X <= x+100. A hit player loses 10 health points and goes to state 0xC (the damage is not carried over into the engine).

## Level 4: lightning and flame
- Objects 0 and 1 (x=400, 1424; y=4): if active, x >= camera and x+100 <= camera+320, and c % 50 < 6, slot 0 is drawn, frame base + (c % 50) / 2 (frames 3,3,4,4,5,5 - a window with lightning). At c % 50 = 6, 2FE8:00FF is called (writing the VGA palette from three buffers DS:32BA/31BA/30BA) and sound 9 plays. Where the palette flash comes from was not found (hypothesis: the buffer restores the main palette after a bright one).
- Objects 2..14 are regular (flame base 0, cycle 3).

## Level 7: platform and icons
- Objects 0..3: regular, except object 1: frame base + (c & 7) / 2 (icons, frames 10-13).
- Object 4 (x=1914, y=4, frame 6) is always drawn, regardless of active. When 09F8 > 0 (set by wave 5): on the first frame sound 10, 09F8 grows by 10 per frame, y = y - 09F8 (the panel moves up); at 09F8 >= 200 the object is disabled.
- Objects 5..11 are not drawn by this function. I found no other readers of these arrays among the decompiled functions, so this is apparently unused data (hypothesis).
- Slot 1 (set 83) is not used here.

## Engine
All of the above is implemented in main.cpp, except the damage, the switch to state 0xC, sounds and the palette. The engine has no waves, so the scenes of levels 1 and 7 are triggered with the T key (in headless mode - with the --trigger switch). Verified on screenshots: on level 1 the floor cracks, the debris flies up, the floor disappears. Levels 3, 4, 7 ran without crashes, the appearance was not checked. The draw order relative to the hero in the original has not been determined.
