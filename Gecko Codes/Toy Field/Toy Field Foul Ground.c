/*###########################################################
# Toy Field Foul Ground
###########################################################*/
// Author: VicklessFalcon
// Fills in the pit around the field.
#include "Include/types.h"

// Every hook in a REL also checks an untouched word next to it. The scene number still says "match" for a
// moment while the menus load over the match code, and a hook written then lands in the menus' own
// tables and freezes the game.

// What the ball and players touch. Replaces `lis r4, 0x8036` at 0x80726558 (game.rel, USA GYQE01) in
// toyField_preUpdate, which runs once a frame and only when Toy Field is loaded.
// Toy Field's foul ground is a pit: a floor of kind 8 sitting 5.0 below the field, with upright
// walls of kind 7 down to it, starting right at the foul line. Between plays this lifts the pit floor
// to field height (which also flattens its walls to nothing) and makes both kinds foul grass (0x81),
// so the ball bounces on it and fielders can run on it, as in any other park.
// Doing it again changes nothing, so it needs no flag. r3 is in use by the game here; r0, r4-r12 are free.
#undef  CGECKO_GATE_ADDR
#undef  CGECKO_GATE_VALUE
#define CGECKO_GATE_ADDR  0x8072655C
#define CGECKO_GATE_VALUE 0x88E3002B
ASM(ToyFieldFoulGround_Collision,
    "    lis    4, 0x8089\n"
    "    lbz    0, 0x2AAA(4)\n"                          // gameStatus 0x80892AAA
    "    cmpwi  0, 2\n"                                  // never during a live ball
    "    beq    ToyFieldFoulGround_Collision_end\n"
    "    lis    4, 0x800F\n"
    "    lbz    0, -0x78FD(4)\n"                         // GameModeSelected 0x800E8703
    "    cmpwi  0, 6\n"                                  // leave the Toy Field minigame alone
    "    beq    ToyFieldFoulGround_Collision_end\n"
    "    lis    4, 0x8087\n"
    "    lha    5, -0x1102(4)\n"                         // numCollisionBoxes 0x8086EEFE
    "    lwz    6, -0x1100(4)\n"                         // pCollisionBoxes 0x8086EF00: a pointer, then one group list per box
    "    cmpwi  5, 0\n"
    "    ble    ToyFieldFoulGround_Collision_end\n"
    "    cmpwi  6, 0\n"                                  // real pointers are 0x80......, so negative
    "    bge    ToyFieldFoulGround_Collision_end\n"
    "    lis    11, 0x4080\n"                            // 4.0: the floor is 5.0, but some corners in the file are a hair under
    "    li     12, 0x81\n"                              // foul grass
    "    li     10, 0\n"
    "ToyFieldFoulGround_Collision_box:\n"
    "    lwzu   7, 4(6)\n"
    "ToyFieldFoulGround_Collision_group:\n"
    "    lhz    8, 2(7)\n"                               // triangles in this group, 0 ends the list
    "    cmpwi  8, 0\n"
    "    beq    ToyFieldFoulGround_Collision_nextbox\n"
    "    lbz    0, 1(7)\n"                               // 0: separate triangles, else a strip
    "    addi   7, 7, 4\n"
    "    cmpwi  0, 0\n"
    "    addi   9, 8, 2\n"                               // corners in a strip
    "    bne    ToyFieldFoulGround_Collision_go\n"
    "    mulli  9, 8, 3\n"
    "ToyFieldFoulGround_Collision_go:\n"
    "    mtctr  9\n"
    "ToyFieldFoulGround_Collision_corner:\n"
    "    lhz    9, 12(7)\n"                              // kind
    "    clrlwi 9, 9, 25\n"
    "    addi   9, 9, -7\n"
    "    cmplwi 9, 1\n"
    "    bgt    ToyFieldFoulGround_Collision_height\n"
    "    sth    12, 12(7)\n"
    "ToyFieldFoulGround_Collision_height:\n"
    "    lwz    0, 4(7)\n"                               // y
    "    cmpw   0, 11\n"                                 // y counts down, and heights above the field are negative
    "    blt    ToyFieldFoulGround_Collision_next\n"
    "    stw    10, 4(7)\n"
    "ToyFieldFoulGround_Collision_next:\n"
    "    addi   7, 7, 16\n"
    "    bdnz   ToyFieldFoulGround_Collision_corner\n"
    "    b      ToyFieldFoulGround_Collision_group\n"
    "ToyFieldFoulGround_Collision_nextbox:\n"
    "    addic. 5, 5, -1\n"
    "    bne    ToyFieldFoulGround_Collision_box\n"
    "ToyFieldFoulGround_Collision_end:\n"
    "    lis    4, 0x8036\n",                             // the replaced instruction
    .address = 0x80726558, .state = MSSB_GAME,
    .notes = "Fills in the pit around the field, so fielders can\n"
             "run and catch in foul ground.");

// The picture. Replaces `li r0, 0` at 0x807265A4 (game.rel, USA GYQE01)
// at the end of toyField_preUpdate, which runs once a frame and only when Toy Field is loaded.
// Moves the drawn pit floor, with its FOUL lettering and bolts, up 5.0 to field height, once per load.
// The stadium's drawn model has 4 parts. Part 0 holds the floor and part 2 the lettering; their corners
// are 3 signed 16-bit numbers in 1/256 units, y counting down from each part's own middle.
// Everything at or below the cut goes up by the same amount, so the lettering stays just above the floor.
// The floor also runs under the dirt circle around home, at the same height as the circle, so its corners
// there are slid out to just under the circle's rim.
// Walls and posts keep their tops; what is left of them under the new floor is hidden.
// A part's lowest y (dispObj+0x60) is lowered to match, which also marks it as done.
// r3 is in use by the game here; r0, r4-r12 are free.
#undef  CGECKO_GATE_ADDR
#undef  CGECKO_GATE_VALUE
#define CGECKO_GATE_ADDR  0x807265A8
#define CGECKO_GATE_VALUE 0x98030001
ASM(ToyFieldFoulGround_Model,
    "    lis    4, 0x800F\n"
    "    lbz    0, -0x78FD(4)\n"                      // GameModeSelected 0x800E8703
    "    cmpwi  0, 6\n"                               // leave the Toy Field minigame alone
    "    beq    ToyFieldFoulGround_Model_end\n"
    "    lis    4, 0x8037\n"
    "    lwz    4, -0x1AB4(4)\n"                      // the loaded stadium file, 0x8036E54C
    "    cmpwi  4, 0\n"                               // real pointers are 0x80......, so negative
    "    bge    ToyFieldFoulGround_Model_end\n"
    "    lwz    5, 0xC(4)\n"                          // stadiumGeometry
    "    add    5, 5, 4\n"
    "    lwz    0, 0xC(5)\n"                          // number of parts
    "    cmpwi  0, 4\n"
    "    bne    ToyFieldFoulGround_Model_end\n"
    "    lwz    5, 0x10(5)\n"                         // the parts: { drawn object, name }
    "    cmpwi  5, 0\n"
    "    bge    ToyFieldFoulGround_Model_end\n"
    "    li     6, 3975\n"                            // part 0: 4.98 below the field, + 10.55
    "    lis    7, 0x4179\n"                          // 15.56
    "    lwz    8, 0(5)\n"
    "    li     9, 2\n"                               // parts to do
    "ToyFieldFoulGround_Model_part:\n"
    "    lwz    0, 0x60(8)\n"                         // already done?
    "    cmpw   0, 7\n"
    "    ble    ToyFieldFoulGround_Model_nextpart\n"
    "    lwz    10, 0(8)\n"                           // its corners
    "    lhz    0, 6(10)\n"
    "    cmplwi 0, 0x3803\n"                          // 16-bit, 1/256 units, x y z
    "    bne    ToyFieldFoulGround_Model_end\n"
    "    stw    7, 0x60(8)\n"
    "    lhz    0, 4(10)\n"
    "    mtctr  0\n"
    "    lwz    10, 0(10)\n"
    "ToyFieldFoulGround_Model_corner:\n"
    "    lha    0, 2(10)\n"
    "    cmpw   0, 6\n"
    "    blt    ToyFieldFoulGround_Model_next\n"
    "    addic  0, 0, -1280\n"                        // 5.0
    "    sth    0, 2(10)\n"
    "    cmpwi  9, 2\n"                               // part 0 only: is this corner under the dirt circle around home?
    "    bne    ToyFieldFoulGround_Model_flush\n"
    "    lha    4, 0(10)\n"                           // x and z from home
    "    lha    12, 4(10)\n"
    "    addi   12, 12, 9632\n"
    "    mullw  11, 4, 4\n"
    "    mullw  0, 12, 12\n"
    "    add    11, 11, 0\n"
    "    lis    0, 0x23\n"                            // 5.95 squared
    "    ori    0, 0, 0x64A9\n"
    "    cmpw   11, 0\n"
    "    bge    ToyFieldFoulGround_Model_flush\n"
    "    li     0, 0\n"                               // its distance from home, counting up
    "ToyFieldFoulGround_Model_root:\n"
    "    addic  0, 0, 1\n"
    "    mullw  7, 0, 0\n"
    "    cmpw   7, 11\n"
    "    blt    ToyFieldFoulGround_Model_root\n"
    "    mulli  4, 4, 1638\n"                         // out to 6.4, under the circle's rim, or both floors would flicker
    "    divw   4, 4, 0\n"
    "    sth    4, 0(10)\n"
    "    mulli  12, 12, 1638\n"
    "    divw   12, 12, 0\n"
    "    addi   12, 12, -9632\n"
    "    sth    12, 4(10)\n"
    "ToyFieldFoulGround_Model_flush:\n"
    "    dcbst  0, 10\n"                              // so the graphics chip sees it
    "    li     11, 5\n"
    "    dcbst  11, 10\n"
    "ToyFieldFoulGround_Model_next:\n"
    "    addi   10, 10, 6\n"
    "    bdnz   ToyFieldFoulGround_Model_corner\n"
    "ToyFieldFoulGround_Model_nextpart:\n"
    "    li     6, 6667\n"                            // part 2: 4.72 below the field, + 21.32
    "    lis    7, 0x41D1\n"                          // 26.13
    "    lwz    8, 0x10(5)\n"
    "    addic. 9, 9, -1\n"
    "    bne    ToyFieldFoulGround_Model_part\n"
    "    sync\n"
    "ToyFieldFoulGround_Model_end:\n"
    "    li     0, 0\n",                               // the replaced instruction
    .address = 0x807265A4, .state = MSSB_GAME);

#undef  CGECKO_GATE_ADDR
#undef  CGECKO_GATE_VALUE
#define CGECKO_GATE_ADDR  0
#define CGECKO_GATE_VALUE 1
