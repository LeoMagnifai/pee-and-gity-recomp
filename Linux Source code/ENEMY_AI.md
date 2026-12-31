# P&G Special: Analysis of Enemy and Object AI

Source: Ghidra 12.1.4 (Real Mode), `P&G_SP.EXE`, SHA-256 `8247584b…38cd4`.
Addresses are written as `segment:offset` per Ghidra. To get the Reko address, subtract 0x800 from the segment (Ghidra `1BAC` = Reko `13AC`).
Confidence: [code] obtained directly from the code, [hypothesis] inferred from behavior.

## 1. Dispatcher `1BAC:3214`
Called once per frame for each occupied slot out of 7 (`fn1A60_75BE`).
1. `1EFC:01D8(slot)` is always called: it updates the hitbox, clamps the position to the level area, and sets the direction and range flags (analysis in section 10). If the slot's state (`+1`) is in the set {0x0C, 0x0D, 0x0E, 0x65, 0x09, 0x0F, 0x10, 0x11, 0x14, 0x15, 0x16, 0x04, 0x17, 0x32, 0x33}, the type handler is not called. [code]
2. Otherwise (as in step 1) `1EFC:01D8(slot)` is called, then the slot's type (`+1457`) is looked up in a table of 28 values at `CS:33BB`. On a match, the handler from the parallel table `CS:33F3` is called. [code]
3. If the type is not found, `125E:0007(slot)` is called (a common function, not analyzed).

## 2. The "type -> handler" table [code]
| Type (+1457) | Handler | Size, bytes | Note |
|---|---|---|---|
| 0 | `1750:0000` | - | stub, function not defined by Ghidra |
| 1 | `1750:03DA` | 1051 | |
| 2 | `1750:1DA9` | 1442 | |
| 3 | `1750:234B` | 1725 | |
| 4, 7, 13 | `1750:2A08` | 1066 | shared handler |
| 5 | `1750:308C` | 1051 | |
| 6 | `1750:34A7` | 1028 | |
| 22 (0x16) | `1750:07F5` | 2830 | the largest in the group |
| 23 (0x17) | `1750:1303` | 1916 | |
| 24 (0x18) | `1750:1A7F` | 810 | |
| 44 (0x2C) | `1750:38AB` | 1138 | |
| 53 (0x35) | `1750:3D1D` | 1168 | |
| 54 (0x36) | `1750:41AD` | 1051 | |
| 77 | `1BAC:092B` | 1471 | |
| 99 | `1BAC:309B` | 263 | on-screen entrance, tied to the camera |
| 100 | `1BAC:0008` | - | function not defined by Ghidra |
| 200 | `1BAC:0388` | 1443 | simple melee enemy, analyzed below |
| 333, 336, 339 | `1BAC:31A2` | 114 | "remove from the map" |
| 400 | `1BAC:1901` | 1170 | |
| 500 | `1BAC:0EEA` | 1337 | |
| 600 | `1BAC:1423` | 1246 | |
| 700 | `1BAC:1D93` | 1471 | |
| 800 | `1BAC:2352` | 1777 | |
| 900 | `1BAC:2A43` | 1624 | |

Types 0-54 are called through a far call into segment `1750`; types 77 and above are in the dispatcher's segment. This can be used as a working split: the low numbers are most likely items, projectiles, and small objects, the high ones are enemies and bosses [hypothesis]. To be confirmed against the sprites.

## 3. Object slot structure (1507 bytes, base `DS:0x3F86 + slot*0x5E3`)
| Offset | Size | Role | Confidence |
|---|---|---|---|
| +0 | 1 | slot is occupied | code |
| +1 | 1 | state (state machine) | code |
| +2 | 1 | flag, set to 0xFF on removal (`31A2`) | code |
| +3 | 1 | reset to 0 when the slot is freed | code |
| +6, +9, +12, +15, +18 | 1 | animation frame counters for individual states (3-byte stride): +6 for state 3, +9 for 4, +12 for 0x0F, +15 for 0x10, +18 for 0x11 | code |
| +42, +45 | 1 | counters of other states | code |
| +1433, +1435 | 2 | one per player: player is in the wide hit zone (0/1) | code |
| +1439 | 2 | index of the target player (0 or 1) | code |
| +1441, +1443 | 2 | one per player: player is in the close attack zone (0/1). A value of 1 selects attack 4 instead of 0x10 | code |
| +1445 | 2 | health (see the player analysis) | code |
| +1457 | 2 | type | code |
| +1459 | 2 | pace counter: at 0..5 the enemy stops (state 0x11), above that it walks | hypothesis |
| +1461 | 2 | period of the +1459 counter (reset to 0 when reached) | code |
| +1475..+1481 | 2x4 | hitbox (x1, y1, x2, y2) | code |
| +1503 | 2 | subtracted from Y when computing obstacles | code |
| +1505 | 2 | 1 = large sprite, different hitbox | code |
| +2 | 1 | direction: -1 left, +1 right (0xFF = -1) | code |
| +1463 | 2 | X coordinate (compared with the camera `DS:26EE`) | code |
| +1465 | 2 | Y coordinate (compared with `PLAYER.Y`, `+966`) | code |

Player fields read by the AI: X = +964, Y = +966, state = +2, active = +0 from the base `DS:0x3474 + i*0x52F`. Camera: `DS:0x26EE`.
Important clarification: `DS:0x341F` is the current level number (1-7), not just the palette effect type.

## 4. States [hypothesis from behavior]
| Code | Presumed meaning |
|---|---|
| 0 | stands, does nothing |
| 3 | walks |
| 4 | attack A (counter +9) |
| 9, 0x0C | reaction to a hit |
| 0x0E | dying |
| 0x0F | spawn (set on the first run of type 99, then reset to 0) |
| 0x10 | attack B (counter +15) |
| 0x11 | attack C (counter +18) |
| 0x14, 0x15, 0x16, 0x17, 0x32, 0x33 | special actions, excluded from the AI in the dispatcher |

## 5. Type 200 `1BAC:0388`: analysis of a simple enemy [code]
Aims at the player along the Y axis (`+1465` versus `PLAYER.Y`, tolerance ±6).
1. If the enemy's Y is too far from the player, it walks toward the player along Y in steps of 5 in state 3.
   Before that it increments the frame `+1459` (wrapping to zero when it reaches `+1461`). If the frame is 0..5, the state becomes 0x11 (counter +18 = 1), otherwise 3.
2. If Y is within tolerance and the enemy is standing or walking (state 0 or 3), it picks an attack: if `+1441` or `+1443` holds 1, state 4, otherwise 0x10.
3. If the enemy is busy with something else (not 0x0F, 4, 0x10, 0x11, 3), it is forced into state 3.
There is no X movement in this function.

## 6. Type 99 `1BAC:309B` [code]
On the first call (state 0): state 0x0F, Y := the target player's Y, sound #8 is played. After that X is kept within the camera window from `cam-100` to `cam+350` (0x15E).

## 7. Type 333/336/339 `1BAC:31A2` [code]
If the state is not 9 and not 0x0C, the slot is freed (+0 and +3 set to 0). Field +2 is always set to 0xFF.

## 8. Common geometry `1EFC:01D8` and the level area `2A0B:007A` [code]
This is not animation, as previously assumed, but preparation for the AI and collisions.
- **Hitbox.** For states 0x14-0x17 it is zero. Otherwise X1 = x+0x1E and X2 = x+0x41. For large sprites (+1505 = 1), X2 depends on the level: 5 -> x+0x55, 6 -> x+0x5A, type 800 -> x+0x3C, otherwise x+100. Y1 = y, Y2 = y+0x4F.
- **Level area (`2A0B:007A`).** X is not less than -130. Y is from 30 to 100 on level 1 and up to 120 on the others. On level 6 there is a "staircase" of five steps in X from 1000 to 1149 with a growing minimum Y (40, 55, 65, 75, 85), then a zone up to X=1245. Objects of types 333-350 (by appearance, breakable obstacles) block Y movement in a ±6 band.
- **Direction.** For standing or walking objects: left if the center of player 0 is to the left of the object, otherwise right.
- **Range flags** (+1441 and +1433 per player): a check that Y differs by at most 6 and that the hitbox falls within the X window in front of the player. If the player has fallen or is busy (states 9, 10, 12, 13, 14, 16, 17, 18), the flags are 0.
- Type 6 on level 3 is limited in X to the value 0x3B6.
- A possible bug in the original: the obstacle-check loop in `007A` indexes the arrays with a counter rather than the loop index. My translation uses the loop index. This needs to be checked in DOSBox.

## 9. Files
- `enemy_ai_raw.cpp`: 23 functions as C++ with the macros `OB8/OB16/PL16/DS16` over an image of the data segment. It compiles (`g++ -fsyntax-only`) without errors, but its behavior has not been verified.
- `ghidra_all_funcs.c`: decompilation of all 365 functions.
- `func_index.txt`: index of Ghidra functions with sizes.
- `tools/`: the Ghidra export script and converters.

- `src/pg_types.h`, `src/pg_ai.cpp`, `src/test_ai.cpp`: a hand translation to C++ with named fields (structures, level area, hitbox, dispatcher, types 99, 200, 333/336/339) and a test. The test passes.

## 10. What is not done
- The function `125E:0007` (3520 bytes) has not been analyzed. The dispatcher, `1EFC:01D8`, and `2A0B:007A` have been rewritten.
- States have not been matched to the `FX4.DAT` sprite sets.
- Of the 23 functions, only three have been analyzed in detail. The rest (mostly types 77, 400-900 and the 1750 group) are still in the form of machine decompilation.
- All the global variables `DS16(0x...)` in the file are assumed to be 16-bit; the byte-sized ones need to be identified.
