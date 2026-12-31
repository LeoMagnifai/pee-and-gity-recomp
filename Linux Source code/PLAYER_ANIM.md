# P&G Special: player rendering and animation tables

> Correction (see PLAYER_CONTROL.md): player 1 uses FX4 set 21, player 2 - set 13; sets 27 and 31 are the mech suit form; the `dx` byte in a table record is the movement per tick, not a drawing offset. The frame sheets have been rebuilt: `assets/anim_sheet_P1_set21_brown.png`, `assets/anim_sheet_P2_set13_green.png`.


Source: disassembly of `2260:1D94` (Reko `1A60:1D94`) and `1A60:6F3B`. Decompilers break on these functions because of jump tables inside the code, so the analysis was done on the assembly (Capstone).

## How a frame is drawn
`2E89:07DA` builds a list of objects (enemies 0-6, effects 100+, players 300 and 400, the rest), sorts it by depth (Y) and calls a renderer for each. The renderer selection tables are located right in the code, two per segment:
- shadow table (`2E89:0A37`, 15 entries): id 0-11 -> `0A8C`, 300 -> `0A75`, 400 -> `0A80`. The player's shadow is drawn by `2260:1C8D`, frame 51 from slot 1.
- body table (`2E89:0AFD`, 52 entries): id 0-11 -> `0C00`, 50-52 -> `0C5C`, 60-62 -> `0C7C`, 80-91 -> `0C9D`, 100-119 -> `0C40`, 300 -> `0BCD`, 400 -> `0BE6`.
- The player is drawn only on even values of the blink counter `DS:0x994 + 2*i` (otherwise the frame is skipped; this is the blinking during invulnerability).

## Drawing the player's body (`2260:1D94`)
For state s the blitter `3047:0257` is called with the arguments:
1. x = `P.x_screen (+0x3C4) - camera (DS:26EE)`
2. y = `P.y_screen (+0x3C6) + y_offset`
3. FX4 slot = `player number + 2` (2 for the first, 3 for the second)
4. frame = `P[table_off + 3*counter]`
5. mirroring = `P.dir (+3)`, value -1 or 1

Animation table record: 3 bytes `{frame, unknown, y_offset}`.
Then the common tail calls `2260:0823(x+0x14, y+0x41, state, y_offset)`, which is apparently an additional effect.

## State table (offsets inside the player structure)
| State | Counter | Table | Length |
|---|---|---|---|
| 0x00 | +4 | +32 | - |
| 0x01 | +6 | +71 | 5 |
| 0x02 | +9 | +86 | 6 |
| 0x03 | +5 | +50 | 7 |
| 0x05 | +12 | +290 | 10 |
| 0x07 | +13 | +320 | 10 |
| 0x08 | +28 | +410 | 5 |
| 0x09 | +16 | +425 | 5 |
| 0x0A | +17 | +440 | 5 |
| 0x0C | +19 | +455 | 10 |
| 0x0D | +20 | +485 | 10 |
| 0x0E | +21 | +515 | 10 |
| 0x0F | +23 | +104 (and +106) | 20 |
| 0x10 | +26 | +194 | 12 |
| 0x11 | +27 | +230 | 12 |
| 0x12 | +22 | +164 | 5 |
| 0x13 | +29 | +179 | 5 |
| 0x19 | +10 | +350 | 10 |
| 0x1A | +11 | +380 | 10 |
| 0x28 | +1251 | +1267 | 20 |
| 0x29 | +1250 | +1252 | 3 |

States without a sprite table (only the tail is drawn): 4, 6, 0x0B, 0x14-0x18, 0x1B-0x27. The lengths are taken from reading `6F3B` and have not yet been cross-checked.

## Result: the data was found in DATA.DAT
The loader `0854:0409(file, record)` reads from `DATA.DAT` the record at the index taken from `DATA.IND` (offset from the start of the file, `u32`). The player record format:
- 99-byte header (the first 32 bytes are the banner `(C) 1993. Family Production.` and the byte 0x1A) -> `DS:0x33BA`
- player 1 structure, 1327 bytes -> `DS:0x3474`
- player 2 structure, 1327 bytes -> `DS:0x39A3`
In total 2753 bytes per record, as in the index.

Record by level: 1 -> 1, 2 -> 21, 3 -> 25, 4 -> 28, 5 -> 26, 6 -> 29, 7 -> 30.
The animation tables (offsets up to ~1000) are identical in all records and for both players. Only the data at offset 1034 and above (by appearance, player stats carried over between levels) and 30 bytes between players 1 and 2 differ.

Animation table record: `{frame, x_offset (signed), y_offset (signed)}`. Record 0 in each table is a placeholder, the counter starts at 1. The Y offsets of jumps form an arc (-15, -26, -34, -38, -38, -34, -26), the X offsets during an attack produce a shake (-4, +3, -2, +1).

Hero sprites: slot 2 (player 1) = FX4 set 21 (brown), slot 3 (player 2) = FX4 set 13 (green in a cap). Palette: 25 + level number. Sets 27 and 31 are the same heroes in state 0x1E (death or last chance), their frames come from a different set.

## Mapping states to sprites (by the look of the frames; names are hypotheses)
| State | Frames | Presumably |
|---|---|---|
| 0x00 | 0, 1, 29 | idle stance |
| 0x01 | 16, 30-33 | somersault or roll |
| 0x02 | 34 | dash or slide along the ground |
| 0x03 | 10-15 | walking |
| 0x05 | 16, 17 | jump in place, Y arc |
| 0x07 | 19 | forward jump with an attack |
| 0x08 | 38 | crouch or guard |
| 0x09, 0x0A | 25, 26 | hit reaction (in one direction and the other) |
| 0x0C, 0x0D | 25/26, 27, 28 | knocked down, lying, getting up |
| 0x0E | 0 | waiting after getting up (invulnerability) |
| 0x0F | 3 sprites, no table | special state (scene or death) |
| 0x10 | 23, 24 | wind-up and fiery dash |
| 0x11 | 35, 36, 37, 38 | spinning attack with fiery "wings" |
| 0x12 | 41, 21, 22 | series of blows |
| 0x13 | 39, 40, 41 | hand strike |
| 0x19, 0x1A | same as 0x05, 0x07 | the same jumps while moving (X +8) |
| 0x28 | 41 | holding a strike |
| 0x29 | 48, 49 | pose with an item or weapon |

Sheets with all frames by state: `assets/anim_sheet_P1_set21_brown.png` and `assets/anim_sheet_P2_set13_green.png`. Tables in JSON: `assets/anim_P1_set21.json`, `assets/anim_P2_set13.json`.

The player inputs are analyzed in PLAYER_CONTROL.md; the names there are refined (0x01 - run, 0x02 - attack from a run, 0x0F - combo, 0x13 - weapon throw, 0x12 - grab).

## Former limitation (lifted)
The frames themselves (the numbers inside the tables) are absent from the EXE: the player structure in the image is zeroed. It is filled in by the loader from `DATA.DAT`. Therefore, to map states to real sprites, `DATA.DAT` and `DATA.IND` are needed, and then `FX4.DAT` and `FX4.IND` to view the frames themselves.

## What remains
- Analyze the `DATA.DAT` loader (the EXE contains the strings `DATA.DAT`, `DATA.IND`, plus `FX4.IND`, `FBK.IND`, `DAC.IND`, `FSM.IND`, `LANK.DAT`, `FSM.DAT`).
- Determine the purpose of the middle byte of the table record and of the function `2260:0823`.
- Name states 0x05, 0x07, 0x08, 0x12, 0x13, 0x19, 0x1A, 0x28, 0x29 by the look of their sprites.
