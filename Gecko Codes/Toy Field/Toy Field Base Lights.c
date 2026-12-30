/*###########################################################
# Toy Field Base Lights
###########################################################*/
// Author: VicklessFalcon
// The three small bases in front of home light up for real runners.
#include "Include/types.h"

// Every hook in a REL also checks an untouched word next to it. The scene number still says "match" for a
// moment while the menus load over the match code, and a hook written then lands in the menus' own
// tables and freezes the game.

// Toy Field Base Lights. Replaces `lwz r5, 0x74(r3)` at 0x80725718 (game.rel, USA GYQE01), the first
// instruction of toyField_hideEmptyBaseNodes, which runs right before the game draws Toy Field's
// "base lights": three flat diamonds in front of home that the minigame lights when a runner is on.
// A normal game never lights them. This makes them follow the real runners: a light is on while the
// last base a runner touched is that base. Looks only, minigame untouched. r0, r4-r12 are free.
#undef  CGECKO_GATE_ADDR
#undef  CGECKO_GATE_VALUE
#define CGECKO_GATE_ADDR  0x80725728
#define CGECKO_GATE_VALUE 0x80A50000
ASM(ToyFieldBaseLights,
    "    lis    5, 0x800F\n"
    "    lbz    0, -0x78FD(5)\n"              // GameModeSelected 0x800E8703
    "    cmpwi  0, 6\n"                       // leave the Toy Field minigame alone
    "    beq    ToyFieldBaseLights_end\n"
    "    lis    5, 0x8087\n"                  // baseOccupied 0x8086BF60: home, first, second, third
    "    li     0, 0\n"
    "    stw    0, -0x40A0(5)\n"
    "    lis    6, 0x8089\n"                  // g_Runners 0x8088EE18, four of 0x154 bytes
    "    addi   6, 6, -0x11E8\n"
    "    li     7, 4\n"
    "    mtctr  7\n"
    "    li     7, 1\n"
    "ToyFieldBaseLights_runner:\n"
    "    lbz    0, 0x123(6)\n"                // status: 1 = on the field
    "    cmpwi  0, 1\n"
    "    bne    ToyFieldBaseLights_next\n"
    "    lbz    4, 0x125(6)\n"                // last base touched
    "    addi   0, 4, -1\n"
    "    cmplwi 0, 2\n"
    "    bgt    ToyFieldBaseLights_next\n"
    "    add    4, 4, 5\n"
    "    stb    7, -0x40A0(4)\n"
    "ToyFieldBaseLights_next:\n"
    "    addi   6, 6, 0x154\n"
    "    bdnz   ToyFieldBaseLights_runner\n"
    "ToyFieldBaseLights_end:\n"
    "    lwz    5, 0x74(3)\n",                 // the replaced instruction
    .address = 0x80725718, .state = MSSB_GAME,
    .notes = "The three small bases in front of home light up while a\n"
             "runner holds that base. Looks only.");

#undef  CGECKO_GATE_ADDR
#undef  CGECKO_GATE_VALUE
#define CGECKO_GATE_ADDR  0
#define CGECKO_GATE_VALUE 1
