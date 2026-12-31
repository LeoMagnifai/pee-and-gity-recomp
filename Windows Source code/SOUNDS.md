# P&G Special sounds

Source: P-G_SP.EXE, addresses use Ghidra numbering. Everything was obtained by reading code; not verified by ear or in the game.
Files: `assets/sounds/*.wav`, `src/pg_sound.h`, `tools/voc2wav.py`.

## Loading and playback

- 348D:002B reads 11 files in full into a shared buffer (64,000 bytes max each), 348D:023C plays a sound by number 0–10.
- Sound Blaster driver (34B8:xxxx). The rate is set to 0x2000, i.e. 8192 Hz, regardless of what is written in the file header (8000 Hz). There is one channel; a new sound cuts off the previous one.
- A sound plays only if sound is enabled (DS:95E8 > 0, DS:099E == 1) and the DS:137A lock is not set. Sounds numbered 8 and above set the lock for 5 ticks (DS:137C = 5).
- Files with the .VOC extension come in four kinds: Creative VOC (1, 3), Saintcom VOC with the same structure but a different signature (PEE01, GITY02, PEE04, DEAD01), RIFF WAVE (TITLE5, ST6, ST4, OPENDOOR) and raw unsigned 8-bit PCM without a header (ITEM). `tools/voc2wav.py` reads all four kinds.
- Music is not part of this module; the music files in the game folder have not been analyzed.

## Table

| № | File | Length, s | Called from | Meaning |
|---|------|----------|----------------|-------|
| 0 | 1.VOC | 0.19 | 125E:0007, 125E:15AE, 125E:23BB (enemy attack frame windows), 2211:01E9 (enemy projectile), 2260:3CA6 (player combat), 2A0B:04DA (thrown weapon) | ordinary hit |
| 1 | PEE01.VOC | 0.22 | 2A0B:04DA (weapon throw), 2260:3CA6: player in states 5, 9, 0x11 by counter and in state 0x12 on the first frame; menu (3131:069A, 31CD:0968) | hero's shout, shared by both players |
| 2 | 3.VOC | 0.27 | 125E:23BB (state 0x11, frame 6 etc.), 2260:3CA6 (special move, frame 6) | heavy hit |
| 3 | GITY02.VOC | 0.67 | 2260:3CA6: player 2's special move (state 0x10, first frame), menu | Gity's shout |
| 4 | PEE04.VOC | 0.68 | same for player 1, menu | Pee's shout |
| 5 | DEAD01.VOC | 0.35 | 2260:3CA6 (enemy hp <= 0 and type <= 300 or >= 350), 2A0B:04DA | enemy death |
| 6 | ITEM.VOC | 0.34 | 2260:3CA6: start of pickup (player enters state 8) | item pickup |
| 7 | TITLE5.VOC | 1.20 | 2260:3CA6 (hp <= 0 and type 301–349, i.e. a container item), 2E89:0019 | broken container; in the level 1 background, the cutscene signal |
| 8 | ST6.VOC | 2.09 | 125E:0007 (+0xA75 on level 2, +0x1460), 1BAC:309B (type 99) | large effect |
| 9 | ST4.VOC | 0.86 | 2E89:0019 (+0x3F6) | background cutscene |
| 10 | OPENDOOR.VOC | 0.79 | 2E89:0019 (+0x51A) | door in the cutscene |

In the "Meaning" column, the names for 7–10 are taken from the file names and the call context; these are hypotheses. The other rows follow from the conditions in the code.

## Level 1 cutscene (correction to WAVES.md)

I previously called DS:3463 and DS:9F8 a "background layer switch". The code at 2E89:0019 shows otherwise:

- DS:3463 is a timer. Wave 1 of level 1 sets it to 1, after which it grows by 1 every frame.
- When it reaches 10 and DS:9F8 == 0, sound 7 plays and DS:9F8 = 1.
- DS:9F8 is the animation frame counter of a background object (array DS:387C); it grows every frame until it equals 0. Sound 10 plays on the first frame (DS:9F8 == 1), sound 9 when processing the background element with index 6. Most likely this is a door opening.
- Wave 5 of level 7 sets DS:9F8 = 1 directly, without sound 7, and starts the same cutscene on the last level.
- Which exact object opens has not been determined.
