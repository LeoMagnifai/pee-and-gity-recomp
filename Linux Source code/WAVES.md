# Enemy waves and end of level

Source: P-G_SP.EXE. Addresses use Ghidra numbering. Data: `assets/waves.json`, `src/pg_waves.h`.
Everything was obtained by reading code; not verified in the game.

## Correction

Functions 31CD:05A5, 31CD:0968, 393D and 3BBD from the previous list are not waves: 31CD:05A5 and 31CD:0968 are the menu and intro, 393D writes to the sound card registers, 3BBD is sprintf. The waves are in 371E:0000. The level's initial enemies are created in 1054:0F56 (per-level blocks, 0x1846–0x1E39).

## Spawn parameters

`1054:019E(template, type, x, y, hp, state, facing)`. The data below uses the same order.

- template — index into the enemy list of the level record (records 10–16 of DATA.DAT); 4 = pickup item (type 333, 336, 339), the last one = boss.
- type — 0 takes the type from the template, otherwise overrides the type (22, 23, 24, 4, 53, 54, 3, 500, 333...).
- x — offset from the camera (DS:26EE): -100 and 320 mean off-screen to the left and to the right, 50–250 inside the screen.
- y — 50, 80, 110 (three lanes), sometimes 90, 100.
- state — 3 (walks into the frame), 0x17 (spawn animation in place), 0 (items, bosses), 0x10 (throw from beyond the edge, L4 W2, L5 W2), 0xF (L6, type 99 enemies with hp 1).
- facing — 1 right, -1 left (in L2 W1 the data has 23, probably an author's typo).

Correction to the previous report: waves spawn enemies not only in state 0x17, but also in 3, 0x10 and 0xF.

## Wave cycle

Variables: DS:341F level (1–7), DS:C66E wave number (0–6), DS:C66C waiting state, DS:C670 "boss released" flag, DS:26FA right boundary, DS:3465 chain-death flag.

1. 2A0B:0408 counts living enemies every frame (active == 1), excluding items (type 333–350).
2. If there are 0, C66C == 0 and C670 == 0: C66C = 1 and 26FA += 320. At the same time the hint blinks (DS:9A0 = 12).
3. In the main loop 2A0B:4401: if C66C == 1 and the player's X (field +0x3C4) has reached 26FA, C66C = 2.
4. When C66C == 2, 371E:0000 is called: all enemies are zeroed, wave C66E is spawned from the level table, C66E += 1.
5. The player cannot go right of 26FA + 200 (36AC:0107).

Waves 0–5 are normal, wave 6 releases the boss and sets C670 = 1; after that no new waves come.

Boundary adjustment: L1 W0 +150, L1 W6 -150, L2 W6 -16, L7 W4 -80, L7 W6 +80.
Side flags: L1 W1 sets DS:3463 = 1, L7 W5 sets DS:9F8 = 1. Both are read by 2E89:0019: this is a cutscene in the background (timer and animation frame counter, door sounds), details in SOUNDS.md.

## End of level

When C670 == 1 and there are no living enemies, it waits 20 frames, then players in state 7 or 0x1A are given the victory animation (+0x3B9 = 0x5A, +0x3FE = 6) and the function returns 1.

## Bosses and the +0x5E1 flag

The +0x5E1 flag (`armored_flag_1505` in the templates) equals 1 only for bosses: types 100, 200, 77, 400, 500, 600, 700, 800, 900. So it is a boss marker, not an armor flag.

- Boss death (state 0xE, first frame): all other enemies, except items (type 310–350), get hp = 0 and state 0xE. The DS:3465 flag prevents doing this twice.
- End of the boss hit reaction (states 9/0xC, 125E:04DD): summons reinforcements at (100, 75), hp 15 or 20, state 0x17, facing -1. Levels 2, 5, 7: template (DS:96CE & 1) + 2, hp 15. Level 6: template DS:96CE & 1, hp 20. Others: template DS:96CE % 3, hp 20. This behavior is read from the code, not observed in the game.
- Type 600 after death: DS:938 = 1, two sounds, then state 0 (details not worked out).
- L7 finale: the death of type 700 creates type 800 (template 5), the death of type 800 creates type 900 (template 6). Position and direction are taken from the dead one, hp 200, state 0 (125E:0BA0, 125E:0CBB).

## Initial enemies

See `pg_waves.h`, the PG_INIT array: 5–6 entries per level, enemies in state 0x17 (L2: one in state 0 at x=0 and one at x=100), 1–2 items.

## Not yet worked out

- Which background object is opened in the cutscene (DS:9F8), the meaning of DS:938.
- The hint blinking (3315:053F).
- The actual order of levels relative to DATA.DAT.
