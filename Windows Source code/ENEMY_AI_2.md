# Remaining enemy AI handlers (from the decompilation)

General scheme: the handler is called once per tick and does not move the enemy along X. It picks the state (b1) and moves the row (Y, +1465) by depth. Movement along X is done by the shared state-3 code.
Notation: dy = enemy.Y - player.Y; "aligned" = |dy| < 6; tick = +1459, period = +1461; near zone = +1441/+1443, far zone = +1433/+1435.
States: 0 idle, 3 walk, 4 guard/dodge (hypothesis), 0xF near attack, 0x10 far attack (throw), 0x11/0x14/0x15 special attacks (hypothesis: dash/jump/summon, not verified).
If the enemy is not aligned, it moves along Y toward the player's row with the step from the table below; in state 0xF it is first reset to 0.

## Group 1750 (Y step)
| Type | Function | Y step | Behavior |
|---|---|---|---|
| 1 | 03DA | 2 | aligned: even tick idle, odd tick attack 0xF (if tick is a multiple) ; near zone required |
| 2 | 1DA9 | 3 | when |dx|<0x47 closes in along the row, near zone 0xF, far zone 0x10; otherwise goes around the player's row (avoids offset 1..15) |
| 3 | 234B | 3 | if the player is attacking (0xF/5/1/7) and facing toward it, then 4, otherwise 0x10/0xF |
| 4,7,13 | 2A08+2EAC | 3 | attacks 0x10 only inside the camera screen [cam-0x96, cam+0x140], otherwise walks |
| 5 | 308C | 3 | simple: in the near zone even tick 0xF, odd tick 0 |
| 6 | 34A7 | 3 | like 5, but 0x10 is not excluded from the interruption |
| 22 | 07F5 | 4 | far/near; within range 6..30 along Y it fires 0x10, angle in G_3468 from -3..3 by offset (bands of 10 px); in the row, block 4 if the player hits; ticks 1 and 9 force 0xF; the `slot < tick` threshold spreads enemies across slots |
| 23 | 1303 | 4 | sniper: fires 0x10 when |dx|<=10 (G_3468 = 2 or -2), at distance |X|>99 retreats along Y |
| 24 | 1A7F | - | keeps its distance: |dy|<11 and |dX|<101 : 4, 0xF; otherwise accumulates tick up to 15 and fires 0x10 (G_3468 = ±2) |
| 44 | 38AB | 3 | like 5, but outside the near zone immediately 0x10 |
| 53 | 3D1D | 2 | far attacks only: even tick idle, odd tick 0x10; 0xF on odd tick in the near zone |
| 54 | 41AD | 2 | far attacks only, 0x10 by tick, like 53 without 0xF |

G_3468 (DS:0x3468) takes values -3..3 and sets the vertical direction of the throw (hypothesis: for a diagonal projectile); read it in the state 0x10 handler.

## Group 1BAC
| Type | Function | Y step | Behavior |
|---|---|---|---|
| 77 | 092B | 5 | out of the row: tick 4..6 gives 0x15, otherwise walk; in the row: near 0xF (every 3rd tick), otherwise 0x10 |
| 200 | 0388 | 5 | out of the row: tick 0..5 gives 0x11 (b18=1), otherwise walk; in the row: near 4, otherwise 0x10 |
| 400 | 1901 | 5 | in the row: near 0xF, outside the screen [cam-0x96, cam+0x14A] walks, tick==9 gives 0x10 |
| 500 | 0EEA | 3 | out of the row: 0x15 at offset >= 12; in the row: near 0xF every 3rd tick, otherwise 0x10 |
| 600 | 1423 | 6 | in the row: near 0xF every 3rd tick; tick 6..10 gives 0x11 (b18=0) |
| 700 | 1D93 | 5 | like 77, but 0x11 in the tick window 4..6 |
| 800 | 2352 | 3 | if within 12 along Y and |dX| < 0x32+...: 0x10; otherwise odd tick 0x15 (b45=0); in the row: 0xF / 0x11 |
| 900 | 2A43 | 4 | odd tick 0x14; near 0xF every 3rd tick; far 0x10 every 3rd tick; otherwise 0x11 |
| 99 | 309B | - | when b1==0 : 0xF, Y=player's Y, sound 8; X clamped to [cam-100, cam+0x15E] |
| 333,336,339 | 31A2 | - | remove from the map (except states 9 and 12), b2=0xFF |

Unfinished: the bodies of states 0x11, 0x14, 0x15 and 0x10 (enemy projectile physics), enemy rendering (2E89:0C00, 0C40, 2211:00D2), mapping of types to sprites.
Caveat: the `param_1 < tick` threshold in type 22 is shown by Ghidra as a slot index; this may be a decompiler error, check against the disassembly.

## Type 0 (1750:0000)

Basic fighter. It does not walk along X on its own: X movement comes from the state-3 animation table, the AI only changes the state and Y.

Target: player `+0x59F`, its Y in `P+0x3C6`, enemy Y `+0x5B9`.

1. If `|player Y - enemy Y| <= 6` (on the same lane):
   - In state 0 or 3: the pace counter `+0x5B3` increases by 1, and when `>= +0x5B5` it is reset to 0. If the counter equals the enemy's slot number (0–6), the enemy enters state 0xF (near attack) and its frame counter `+0xC` is zeroed. Otherwise, if neither proximity flag `+0x5A1`, `+0x5A3` equals 1 and the state is 0, walking is enabled (state 3).
   - In any other state, except 0xF and 3: with the same flags, walking is enabled.
2. Otherwise, if the player is below (`player Y > enemy Y + 5`) or above (`< enemy Y - 5`): if the state is not 0xF and not 3, walking is enabled; in state 3, Y changes by 3 toward the player.

Templates: `+0x5B3` starts at 2·template index, `+0x5B5` equals 12 + index (12–17), i.e. a slot numbered 0–6 hits once every 12–17 ticks, and different slots at different moments. The damage of attack 0xF is taken from `+0x5A9` (5 in the type 0 templates).

Implementation: `ai_type0` in `src/pg_ai.cpp`, test in `src/test_ai.cpp`.
