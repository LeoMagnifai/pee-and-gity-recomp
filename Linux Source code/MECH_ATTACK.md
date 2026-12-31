# Mech suit: rendering of state 0x0F

The conclusion comes from the disassembly of 2260:0903 (jump table 2260:092E, the entry for state 0x0F points to 2260:0D8E).
Note: for the d16.py utility the segment is passed as 0x2260 (in earlier notes I sometimes wrote 0x3260, which is an error).

## What the branch does
The branch checks the direction (+3) and the animation counter (+0x17) and then goes into one of two blocks:
- 2260:0E3F (when +3 == 0xFF and the counter is 1-2, 5-6 or 9-0x15);
- 2260:0F0D (in all other cases).

I compared the bytes of both blocks: they are identical except for the final jump (203 bytes, 5 calls of the same code). So there is no difference in rendering; it is an artifact of the original source (probably a leftover of debugging or of variants). For the port the branch can be treated as a single one.

## Draw call
3047:0257(x, y, slot, frame, direction), where
- x = X (+0x3C4) - camera (DS:26EE); the dx offset from the table is not added;
- y = Y (+0x3C6) + dy, where dy = table byte +0x229 + 3*counter;
- slot = player index + 2 (set 27 for player 1, 31 for player 2);
- frame = byte +0x227 + 3*counter (table 551 entry: frame, dx, dy);
- direction = +3.
After the call comes the common tail 2260:1C37: the shadow is drawn by 2260:0823 (x+0x14, Y+0x41, state, dy).

For comparison, state 0 (2260:0B7E) is arranged the same way, but uses table 545 and also does not use dx.

## Table 551 (player 1, frame/dx/dy entries, counter starting from 1)
Frames by ticks 1-19: 1,1,0,0,1,1,0,0,2,2,2,2,0,0,0,3,4,4,4 (from the file assets/mech_anim_P1.json; the zero entry is a stub).
dx is nonzero on ticks 10-12 (3) and 18-19 (12) and is used only by the movement in 2A0B:04DA, not by drawing. dy is 0 in all entries.

## How this works in the port
Draw a frame from set 27/31 at (X - camera, Y), ignoring dx. For 0x0F in the suit, damage is fixed at 25 (see PLAYER_CONTROL.md).

## Weapon branch in 2260:1D94 (closed)
Earlier I thought 1D94 contains a separate rendering of the hero with a weapon in hand. The disassembly shows otherwise: it is not drawing but drop logic.
- First comes a check of +1 == 1 (suit): then 2260:0903 is called and the function ends, i.e. the suit does not go through this logic and does not drop a weapon.
- Otherwise, if the weapon flag (+0x3CC) equals 1 and the state is one of 9, 0xA, 0xC, 0xD, 0xE (hit and fall): items 0-6 are scanned (0x90 bytes each from DS:68BB), the first one with state 4 (free) is taken; the weapon flag is cleared, the item gets state 3, the player's X and Y, and animation counter +0x12 = 1.
- There are no other accesses to +0x3CC in 1D94-3900, so the hero's appearance does not depend on the weapon (consistent with ITEMS_WEAPONS.md).
After that comes the usual jump table by state (0x00-0x29); unrecognized states go to 37F4.

## Not verified
- Match with the game in DOSBox (the suit's frames and position were not compared).
