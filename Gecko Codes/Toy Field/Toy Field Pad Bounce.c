/*###########################################################
# Toy Field Pad Bounce
###########################################################*/
// Author: VicklessFalcon
// Balls bounce on the pads as if they were the field.
#include "Include/types.h"

// Every hook in a REL also checks an untouched word next to it. The scene number still says "match" for a
// moment while the menus load over the match code, and a hook written then lands in the menus' own
// tables and freezes the game.

// Toy Field Pad Bounce. Replaces `li r5, 1` at 0x80645F08 (game.rel, USA GYQE01) in
// ballCollisionLogic, the kind of surface check that decides what the ball bounces off outside the
// Toy Field minigame. Kind 1 lets the ball hit the pads, which slow it to 30% and never count as
// ground. Kind 2 is what the minigame uses: pads are skipped, so the ball bounces on the field under
// them and the game's own landing code runs. The minigame doesn't reach this line.
// r25 = &g_d_GameSettings; r12 is free, and the condition register is set again after the call.
#undef  CGECKO_GATE_ADDR
#undef  CGECKO_GATE_VALUE
#define CGECKO_GATE_ADDR  0x80645F04
#define CGECKO_GATE_VALUE 0x38810048
ASM(ToyFieldPadBounce,
    "    li     5, 1\n"                   // the replaced instruction
    "    lbz    12, 9(25)\n"              // StadiumID
    "    cmpwi  12, 6\n"
    "    bne    ToyFieldPadBounce_end\n"
    "    li     5, 2\n"
    "ToyFieldPadBounce_end:\n",
    .address = 0x80645F08, .state = MSSB_GAME,
    .notes = "The ball bounces on the pads as if they were the field,\n"
             "so picking it up is no longer a catch.");

#undef  CGECKO_GATE_ADDR
#undef  CGECKO_GATE_VALUE
#define CGECKO_GATE_ADDR  0
#define CGECKO_GATE_VALUE 1
