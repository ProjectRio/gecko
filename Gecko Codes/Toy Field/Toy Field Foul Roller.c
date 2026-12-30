/*###########################################################
# Toy Field Foul Roller
###########################################################*/
// Author: VicklessFalcon
// A slow ball that rolls foul is a foul ball.
#include "Include/types.h"

// Every hook in a REL also checks an untouched word next to it. The scene number still says "match" for a
// moment while the menus load over the match code, and a hook written then lands in the menus' own
// tables and freezes the game.

// Toy Field Foul Roller. Replaces `lbz r4, 0x1BD1(r5)` at 0x80647568 (game.rel, USA GYQE01) in
// ballCollisionLogic, where a ball that already landed touches a pit surface.
// If fair/foul isn't settled yet and the ball is in foul ground, use the game's own foul call
// (0x806474D8) instead of the ground rule double. r5 = &g_Ball, r25 = &g_d_GameSettings.
#undef  CGECKO_GATE_ADDR
#undef  CGECKO_GATE_VALUE
#define CGECKO_GATE_ADDR  0x80647564
#define CGECKO_GATE_VALUE 0x40810104
ASM(ToyFieldFoulRoller,
    "    lbz    4, 9(25)\n"                // StadiumID
    "    cmpwi  4, 6\n"                    // Toy Field
    "    bne    ToyFieldFoulRoller_end\n"
    "    lha    4, 0x1B7A(5)\n"            // AtBat_ContactResult
    "    cmpwi  4, 1\n"                    // BALL_RESULT_TYPE_LANDED
    "    bne    ToyFieldFoulRoller_end\n"
    "    lbz    4, 0x1BC6(5)\n"            // ballInitialHitDoneInd
    "    cmpwi  4, 0\n"
    "    bne    ToyFieldFoulRoller_end\n"
    "    lfs    1, 0(5)\n"                 // ballPosition.x
    "    lfs    2, 8(5)\n"                 // ballPosition.z
    "    lis    12, 0x806F\n"
    "    ori    12, 12, 0x6EA4\n"          // foul_checkIfFoul
    "    mtctr  12\n"
    "    bctrl\n"
    "    lis    5, 0x8089\n"
    "    addi   5, 5, 0x0B38\n"            // &g_Ball again
    "    cmpwi  3, 0\n"
    "    beq    ToyFieldFoulRoller_end\n"
    "    lis    12, 0x8064\n"
    "    ori    12, 12, 0x74D8\n"
    "    mtctr  12\n"
    "    bctr\n"
    "ToyFieldFoulRoller_end:\n"
    "    lbz    4, 0x1BD1(5)\n",            // the replaced instruction
    .address = 0x80647568, .state = MSSB_GAME,
    .notes = "A slow ball or bunt that rolls foul is a foul ball,\n"
             "not a ground rule double.");

#undef  CGECKO_GATE_ADDR
#undef  CGECKO_GATE_VALUE
#define CGECKO_GATE_ADDR  0
#define CGECKO_GATE_VALUE 1
