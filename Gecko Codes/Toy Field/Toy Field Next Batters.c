/*###########################################################
# Toy Field Next Batters
###########################################################*/
// Author: VicklessFalcon
// The screen between innings shows all three batters.
#include "Include/types.h"

// Every hook in a REL also checks an untouched word next to it. The scene number still says "match" for a
// moment while the menus load over the match code, and a hook written then lands in the menus' own
// tables and freezes the game.

// First half. Replaces `slwi r0, r7, 1` at 0x806D0DFC (game.rel, USA GYQE01) in
// upcomingBattersHud_init. The game picks one of two panels from a six-row table by stadium (0x41, 0x42,
// 0x41, ...). Toy Field is number 6, one past its end. Odd or even gives the same rows for stadiums 0-5.
#undef  CGECKO_GATE_ADDR
#undef  CGECKO_GATE_VALUE
#define CGECKO_GATE_ADDR  0x806D0DF8
#define CGECKO_GATE_VALUE 0x7CA30214
ASM(ToyFieldNextBatters_Panel,
    "    rlwinm 0, 7, 1, 30, 30\n",  // was slwi r0, r7, 1
    .address = 0x806D0DFC, .state = MSSB_GAME,
    .notes = "Fixes the next three batters between innings at Toy Field,\n"
             "which showed SAFE in place of the middle one. Looks only.");

// Second half. Replaces `lbz r7, 9(r4)` at 0x806D0E9C (game.rel, USA GYQE01)
// in upcomingBattersHud_init: the stadium number picks which sign board goes behind the middle batter.
// There are six boards (0-5). Toy Field is 6, and asking for a missing one gives picture 0, the word SAFE.
// Stadiums past the sixth use Mario Stadium's board.
#undef  CGECKO_GATE_ADDR
#undef  CGECKO_GATE_VALUE
#define CGECKO_GATE_ADDR  0x806D0E98
#define CGECKO_GATE_VALUE 0x4200FF94
ASM(ToyFieldNextBatters_Board,
    "    lbz    7, 9(4)\n"                        // the replaced instruction: StadiumID
    "    cmplwi 7, 5\n"
    "    ble    ToyFieldNextBatters_Board_end\n"
    "    li     7, 0\n"
    "ToyFieldNextBatters_Board_end:\n",
    .address = 0x806D0E9C, .state = MSSB_GAME);

#undef  CGECKO_GATE_ADDR
#undef  CGECKO_GATE_VALUE
#define CGECKO_GATE_ADDR  0
#define CGECKO_GATE_VALUE 1
