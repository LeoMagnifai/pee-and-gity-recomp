// Mech-suit form tables (PgPlayer +1 == 1). Records are { u8 frame; s8 dx; s8 dy } at the byte
// offsets below, counter starts at 1. Frames index FX4 set 27 (player 1) or set 31 (player 2),
// 16 sprites each. Drawn by 2260:0903, called from 2260:1D94 when player[+1] == 1.
#pragma once
enum PgMechTable {
    MECH_IDLE = 545,     // state 0x00, counter +4
    MECH_ATTACK = 551,   // state 0x0F, counter +23
    MECH_WALK = 611,     // state 0x03, counter +5
    MECH_RUN = 632,      // state 0x01, counter +6
    MECH_JUMP = 647,     // state 0x05, counter +12
    MECH_JUMP_MOVE = 677,// state 0x19, counter +10
    MECH_JUMPATK_MOVE = 707, // state 0x1A, counter +11
    MECH_DASH_MOVE = 737,// state 0x02, counter +9 (movement only; frame 3 on tick 1, then 4)
    MECH_JUMPATK = 755,  // state 0x07, counter +13
    MECH_HIT_A = 785,    // state 0x09, counter +16
    MECH_HIT_B = 800,    // state 0x0A, counter +17
    MECH_KNOCK_A = 815,  // state 0x0C, counter +19
    MECH_KNOCK_B = 845,  // state 0x0D, counter +20
    MECH_RECOVER = 875,  // state 0x0E, counter +21
    MECH_TRANSFORM = 935,// state 0x1E, counter +30
    MECH_REVERT = 944    // state 0x1F, counter +31
};
