# Player control and combat in P&G Special

An analysis of two functions: `2A0B:04DA` (per-frame player update and input) and `2260:3CA6` (hits and item pickup). Addresses use Ghidra numbering. The readable decompilation is in `tools/f_04da_c.txt` and `tools/f_3ca6c.txt`.

## Corrections to earlier conclusions
1. Player 1 (structure 0, sprite slot 2) uses FX4 set 21 (the brown hero), player 2 (structure 1, slot 3) uses set 13 (the green one in a cap). I previously stated it the other way around. This is visible from the loader calls in `1054:0F56` and `2A0B:04DA`: set 21 goes into slot 2, set 13 into slot 3, and the sprite slot equals the player index plus 2. Which hero has which name does not follow from the code.
2. Sets 27 and 31 are not death variants. They are the "mech suit" form (16 sprites, a blue robot) that the hero transforms into in state 0x1E. Set 27 is loaded into slot 2, set 31 into slot 3. After the mode ends (the `+957` counter reached 0) the game sets state 0x1F and reloads the normal set.
3. The second byte of a table entry (`dx`) is not a drawing offset but the X movement per tick, multiplied by the direction (`+3`). The frame (byte 0) and the Y offset (byte 2) are drawn. The sprite is drawn at the point (X - camera, Y + y_off).

## Keys
`KEY.CFG` - 14 words (scan codes), 7 per player. Order: left, right, up, down, button A, button B, button C. Default values in the file:
- player 1: D, G, R, F, Tab, Q, W
- player 2: arrows left, right, up, down, Alt, Ctrl, Enter

Up and down change Y (depth) by 4 per tick. Left and right set the direction `+3` (-1 or 1) and shift X according to the walking table.

## Player structure fields (offsets from DS:3474)
| Offset | Meaning |
|---|---|
| +0 | player active |
| +1 | mech suit mode (0 or 1) |
| +2 | state |
| +3 | direction (-1, 1) |
| +4, +5 | idle and walking counters |
| +6 | running counter (state 1) |
| +7, +8 | double-tap windows for left and right (5 ticks each) |
| +9, +10, +11, +12, +13 | counters of states 2, 0x19, 0x1A, 5, 7 |
| +14 | pause in the jump before an attack |
| +21..+29 | counters of the other states (see the state table) |
| +24, +25 | combo continuation window and the "hit landed" flag |
| +953 | energy (0-100), spent by special attacks |
| +957, +959 | mech mode timers (of 100) |
| +961 | score |
| +964, +966 | X, Y |
| +972 | 1 if a weapon is held |
| +1022 | special attack charges (0-6) |
| +1248 | combo counter; at 70 and above the damage grows |

## What each button does
All transitions are in `2A0B:04DA`.
- Double-tap in one direction within 5 ticks: run (state 1).
- Button B: jump. From a run: 0x19 (running jump). Otherwise: 5. The jump plus a horizontal drift of 4 per tick.
- Button A: attack. The result depends on the current state:
  - from a jump (5): 7, a jump attack;
  - from a running jump (0x19): 0x1A;
  - from a run (1): 2, a sliding attack;
  - otherwise: combo 0x0F;
  - if a suitable enemy is nearby and a hit on it is already in progress: grab 0x12;
  - in states 0x28 and 0x29, actions with a grabbed or stunned enemy (exact meaning not verified).
- Buttons A and B together with energy 5 or more: special attack, energy -2. Up to combo counter 70: state 0x10, after that: 0x11.
- Button C: if charges are 1-5, one charge is spent and 0x11 is activated. At 6 charges (or on the sixth use) the player goes into mech mode: `+1 = 1`, state 0x1E, timers 100, set 27 or 31 is loaded.

## States (refined)
| Code | Name | Counter | Note |
|---|---|---|---|
| 0x00 | idle | +4 | the frame follows `DS:09C6 mod 6` |
| 0x01 | run | +6 | double-tap |
| 0x02 | sliding attack from a run | +9 | hits on ticks 1-3, damage 10-15 (25 in the mech) |
| 0x03 | walk | +5 | |
| 0x05 | jump | +12 | |
| 0x07 | jump attack | +13 | hits on ticks 1-14, pushes the player back by 10 |
| 0x08 | bending down for an item | +28 | |
| 0x09, 0x0A | light hit reaction | +16, +17 | |
| 0x0C, 0x0D | knockdown, getting up | +19, +20 | at the end, counter 8 and life 0 cause a loss of a life |
| 0x0E | getting up with invulnerability | +21 | |
| 0x0F | main combo | +23 | see below |
| 0x10 | special attack 1 | +26 | hits on ticks 4-8, damage 10-20 |
| 0x11 | special attack 2 | +27 | hits on ticks 4-7, damage 20, wide zone |
| 0x12 | grab | +22 | |
| 0x13 | weapon throw | +29 | projectile: speed 20, damage 20 |
| 0x19, 0x1A | running jump, attack in it | +10, +11 | |
| 0x1E, 0x1F | transformation into and return from the mech suit | +30, +31 | |
| 0x28, 0x29 | actions with a stunned enemy | +1251, +1250 | |

### Main combo 0x0F
The table lies at `+104`, with three-byte entries and the counter starting from 1. Frames (sets 13 and 21 are identical in frame numbers):
- ticks 1-4: jab (frames 2, 2, 29, 29);
- ticks 5-8: second jab (2, 2, 29, 29);
- ticks 9-12: straight punch (frame 3);
- ticks 13-18: heavy fire strike (frame 5), forward shift 12, 8, 6, 5, 4, 3;
- tick 19: recovery (frame 29).

A hit is checked on ticks 1, 5, 9, 13, 17, 18. Damage grows with the tick number, and the score equals the tick multiplied by the multiplier `DS:00B0`. Before tick 10 the enemy gets a light reaction (state 9), later a knockdown (0x0C). In the pauses between tick groups (4, 8, 12) the combo waits for A to be pressed again; without a press and without a hit the chain breaks back to idle.

## Hits and items (`2260:3CA6`)
- The player's hit zones are computed from the player's X with the direction taken into account: offsets +0x28, +0x32 and +0x50 for the combo, +0x14 and +0x64 for 0x10, from -10 to +0x6E for 0x11.
- The enemy's X range (`+1475..+1479`) must match, and Y must be within ±8 (±12 or ±20 for special attacks).
- The suit mode affects the hit itself: in it the damage is fixed at 25.
- Items are stored in an array of 0x90 bytes per item (seven of them, starting at `DS:68BB`): `+0` active, `+2`, `+4` position, `+8` type, `+10` value. Pickup happens in state 0x0F: types 0 and -3 give score and 5 energy, -1 a special attack charge (maximum 6), -2 gives 40 energy. All other types are weapons (`+972 = 1`).
- With a weapon in hand, an attack with button A throws it (state 0x13). There are three projectiles; they move at 20 per tick and vanish past the screen edge.
- Enemies with a type above 100, or with a wide box on levels 3, 5, 7 and 8, can take a hit as a block (enemy state 0x14).

## Mech suit rendering (found)
The player's body is drawn by `2260:1D94`. Its very first check: if `+1 == 1` (suit), `2260:0903` is called and the normal branch is skipped. Ghidra shows this function as the "input logic" because of a jump table embedded in the code; according to the disassembly, it is rendering. The jump table lies at `2260:092E` (32 words, one per state); unrecognized states go to a common tail (`1C37`), which draws only the shadow through `2260:0823`.

It is drawn by the same call `3047:0257` (x = X - camera, y = Y + y_off, slot = player + 2, frame, direction), but only from the suit set: 27 for player 1 and 31 for player 2. Frames are 0-15, so the frame numbers in the suit tables do not exceed 15 (the value 100 at the end of table 31 is a terminator; the counter does not reach it).

| State | Table (offset) | Frames of set 27 / 31 |
|---|---|---|
| 0x00 idle | 545 | 0 (the `+4` counter does not grow, so it is always frame 0) |
| 0x01 run | 632 | 9, 12, 9, 12 (speed 15 per tick) |
| 0x02 dash | no table | frame 3 on the first tick, then frame 4; movement from table 737 |
| 0x03 walk | 611 | 5-9 (speed 8) |
| 0x05 jump | 647 | 10, then 9 at the apex; Y arc: -15, -26, -31, -34, -36, -37, -38 |
| 0x07 jump attack | 755 | 11 |
| 0x09, 0x0A hit reaction | 785, 800 | 11, 13 (X shake -4, +3, -2, +1) |
| 0x0C, 0x0D knockdown | 815, 845 | 13 (knockback 20, 20, 10, 6, 4, 2) |
| 0x0E | 875 | all entries zero, frame 0 |
| 0x0F attack (combo) | 551 | frames 1, 1, 0, 0, 1, 1, 0, 0, 2, 2, 2, 2, ... 3, 4, 4, 4 |
| 0x19, 0x1A running jumps | 677, 707 | 9-11 with an X drift of 8 |
| 0x1E transformation | 935 | 14, 15 |
| 0x1F return | 944 | 15, 14 |

The suit has no drawing branches for states 4, 6, 8, 0x10-0x13, 0x28 and 0x29: in them only the shadow is drawn. Button C does not work in the suit (the condition `+1 == 0`). The other transitions from `2A0B:04DA` are not cut off by the suit branch, so in the game these states may be reachable and the suit disappears from the screen during them; this needs to be checked in DOSBox.

Suit movement: in `2A0B:04DA` for mode `+1 == 1` the same `dx` fields are read, but from other tables (for states 0x0C, 0x0D, 0x0E they are shifted by 360 bytes from the normal ones; for 0x09 both branches read the same table, a possible defect of the original).

The tables for both players are in `assets/mech_anim_P1.json` and `assets/mech_anim_P2.json`, and the sheets are `assets/mech_sheet_P1_set27.png` and `assets/mech_sheet_P2_set31.png`. The header for the port is `src/pg_mech_anim.h`.

## What remains
- Suit state 0x0F: see MECH_ATTACK.md (the two branches are identical, dx is not used in rendering).
- Normal rendering with a weapon in hand (`+972 == 1`) goes through a different branch in `1D94`, which has not been analyzed.
- The names of states 0x12, 0x28 and 0x29 were inferred from the code and frames, not from the game.
