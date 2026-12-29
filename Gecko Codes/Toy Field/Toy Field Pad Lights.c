/*###########################################################
# Toy Field Pad Lights
###########################################################*/
// Author: VicklessFalcon
// The pads light up when the ball lands on them.
#include "Include/types.h"

// Every hook in a REL also checks an untouched word next to it. The scene number still says "match" for a
// moment while the menus load over the match code, and a hook written then lands in the menus' own
// tables and freezes the game.

// Toy Field Pad Lights. Replaces `lis r3, 0x8089` at 0x807264B8 (game.rel, USA GYQE01), the first
// instruction of toyField_preUpdate, which runs once a frame and only when Toy Field is loaded.
// The minigame works out which panel the ball hit in its own ball routine, which a normal game never
// runs. This does that part here, and the game's own drawing code then lights the panel.
// Looks and sound only: a normal game's rules never read these values.
#undef  CGECKO_GATE_ADDR
#undef  CGECKO_GATE_VALUE
#define CGECKO_GATE_ADDR  0x807264C4
#define CGECKO_GATE_VALUE 0x8803011E
ASM(ToyFieldPadLights,
    "    lis    3, 0x800F\n"
    "    lbz    0, -0x78FD(3)\n"            // GameModeSelected 0x800E8703
    "    cmpwi  0, 6\n"                     // leave the Toy Field minigame alone
    "    beq    ToyFieldPadLights_end\n"
    "    lis    3, 0x8089\n"
    "    addi   4, 3, 0x298C\n"             // g_GameLogic
    "    lis    5, 0x808A\n"
    "    addi   5, 5, -0x7F84\n"            // &g_Minigame.toyField_bouncePanelResult 0x8089807C (+1 = ballResult)
    "    lis    6, 0x807D\n"
    "    addi   6, 6, -0x534C\n"            // wallPanelHit 0x807CACB4, 7 bytes, one per wall panel and its toy
    "    lbz    0, 0x11E(4)\n"              // gameStatus
    "    cmpwi  0, 2\n"
    "    beq    ToyFieldPadLights_live\n"
    "    cmplwi 0, 1\n"                     // 0 or 1: between plays
    "    bgt    ToyFieldPadLights_end\n"
    "    li     0, 0\n"
    "    sth    0, 0(5)\n"                  // forget the last play's panel
    "    li     7, 7\n"                     // all seven wall panels lit? then start over
    "    mtctr  7\n"
    "    addi   8, 6, -1\n"
    "ToyFieldPadLights_count:\n"
    "    lbzu   0, 1(8)\n"
    "    cmpwi  0, 0\n"
    "    beq    ToyFieldPadLights_end\n"
    "    bdnz   ToyFieldPadLights_count\n"
    "    li     0, 0\n"
    "    stw    0, 0(6)\n"
    "    stw    0, 3(6)\n"                  // bytes 0-6
    "    b      ToyFieldPadLights_end\n"
    "ToyFieldPadLights_live:\n"
    "    addi   4, 3, 0x26AC\n"             // g_Ball + 0x1B74 framesSinceLastBounce
    "    lha    0, 0(4)\n"
    "    cmpwi  0, 0\n"                     // did it touch something this frame?
    "    bne    ToyFieldPadLights_end\n"
    "    lis    12, 0x3F80\n"               // 1.0
    "    lwz    0, -0x1B70(4)\n"            // ball height
    "    cmpw   0, 12\n"                    // a hit high on the wall isn't a pad
    "    bge    ToyFieldPadLights_end\n"
    // look straight down for a pad, as the minigame does every frame
    "    stwu   1, -0x50(1)\n"
    "    mflr   0\n"
    "    stw    0, 0x54(1)\n"
    "    lwz    7, -0x1B74(4)\n"            // x
    "    lwz    8, -0x1B6C(4)\n"            // z
    "    stw    7, 0x10(1)\n"
    "    stw    8, 0x18(1)\n"
    "    stw    7, 0x1C(1)\n"
    "    stw    8, 0x24(1)\n"
    "    lis    9, 0xBF80\n"                // from 1 above the field
    "    stw    9, 0x14(1)\n"
    "    stw    12, 0x20(1)\n"              // to 1 below it
    "    addi   3, 1, 0x10\n"
    "    addi   4, 1, 0x28\n"
    "    li     5, 3\n"                     // pads only
    "    li     6, 0\n"
    "    lis    12, 0x8064\n"
    "    addi   12, 12, -0x658\n"           // checkCollision 0x8063F9A8; it also notes the pad in touchedPanel
    "    mtctr  12\n"
    "    bctrl\n"
    "    mr     7, 3\n"
    "    lwz    0, 0x54(1)\n"
    "    mtlr   0\n"
    "    addi   1, 1, 0x50\n"
    "    clrlwi 7, 7, 25\n"                 // drop the foul flag, which every pad has
    "    addi   7, 7, -0x71\n"
    "    cmplwi 7, 7\n"                     // 0x71-0x78: a pad that stands for a result
    "    bgt    ToyFieldPadLights_end\n"
    "    lis    5, 0x808A\n"
    "    addi   5, 5, -0x7F84\n"            // toyField_bouncePanelResult, and ballResult after it
    "    lis    6, 0x807D\n"
    "    addi   6, 6, -0x534C\n"            // wallPanelHit
    "    addi   8, 6, -0xD07\n"             // toyField_panelResults + 1, 0x807C9FAD
    "    lbzx   0, 8, 7\n"
    "    stb    0, 0(5)\n"
    "    stb    0, 1(5)\n"
    "    lbz    0, -0x74(6)\n"              // touchedPanel 0x807CAC40
    "    stb    0, -0x75(6)\n"              // confirmedPanel 0x807CAC3F
    "ToyFieldPadLights_end:\n"
    "    lis    3, 0x8089\n",                // the replaced instruction
    .address = 0x807264B8, .state = MSSB_GAME,
    .notes = "The pads light up when the ball lands on them.\n"
             "Looks and sound only.");

#undef  CGECKO_GATE_ADDR
#undef  CGECKO_GATE_VALUE
#define CGECKO_GATE_ADDR  0
#define CGECKO_GATE_VALUE 1
