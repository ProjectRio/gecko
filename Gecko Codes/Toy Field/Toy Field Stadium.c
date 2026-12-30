/*###########################################################
# Toy Field Stadium
###########################################################*/
// Author: VicklessFalcon
// Toy Field as its own stop on the stadium select screen, with the main menu's own picture and name.
#include "Include/types.h"

// Every hook in a REL also checks an untouched word next to it, so it is only written while the menu code is
// really there. The scene number changes a moment before or after the code does.

// The art: the main menu's own Toy Field art in place of the "?" art.
// Replaces `addi r3, r3, 0x6188` at 0x8000CBC8 (main.dol), just before a menu sprite is drawn:
// r3 = the sprite's 4 corners (0x80366188), r4 = its texture record. r3 comes in as 0x80360000.
// Both screens use one texture file (122 textures), so nothing has to be loaded. Texture 63 is the main
// menu's Toy Field panel (357x302), 53 the name "Toy Field" (156x21). The "?" art is 116 to 121.
// Corners: top left, bottom left, bottom right, top right; 0x14 bytes each: x y z, colour, then the
// texture position as two u16, 0 to 1024. r0, r3, r6-r12 and f0-f13 are free.
ASM(ToyFieldStadium_Art,
    "    addi   3, 3, 0x6188\n"               // the replaced instruction
    "    lis    6, 0x802F\n"
    "    lwz    0, -0x480C(6)\n"              // Toy Field picked?
    "    cmpwi  0, 1\n"
    "    bne    ToyFieldStadium_Art_end\n"
    "    lhz    6, 0x1C(4)\n"                 // texture number
    "    addi   6, 6, -116\n"
    "    cmplwi 6, 5\n"
    "    bgt    ToyFieldStadium_Art_end\n"
    "    addi   7, 6, 53\n"                   // 116 - 63
    "    slwi   7, 7, 5\n"
    "    subf   7, 7, 4\n"                    // record of texture 63 in the same file
    "    lwz    0, 8(7)\n"                    // height and width: make sure it is that file
    "    lis    8, 0x012E\n"
    "    ori    8, 8, 0x0165\n"
    "    cmpw   0, 8\n"
    "    bne    ToyFieldStadium_Art_end\n"
    "    cmpwi  6, 1\n"
    "    beq    ToyFieldStadium_Art_plate\n"
    "    cmpwi  6, 5\n"
    "    beq    ToyFieldStadium_Art_over\n"
    "    cmpwi  6, 4\n"                       // 120 is not "?" art
    "    beq    ToyFieldStadium_Art_end\n"
    "    cmpwi  6, 2\n"
    "    beq    ToyFieldStadium_Art_words\n"
    "    cmpwi  6, 3\n"
    "    beq    ToyFieldStadium_Art_big\n"
    "    lis    8, 49\n"                      // the tile: the round TOY FIELD sign, 17,47 to 97,105
    "    ori    8, 8, 160\n"
    "    lis    9, 278\n"
    "    ori    9, 9, 356\n"
    "    b      ToyFieldStadium_Art_crop\n"
    "ToyFieldStadium_Art_big:\n"              // the big picture: 14,45 to 340,166
    "    lis    8, 42\n"
    "    ori    8, 8, 153\n"
    "    lis    9, 973\n"
    "    ori    9, 9, 562\n"
    "    b      ToyFieldStadium_Art_crop\n"
    "ToyFieldStadium_Art_words:\n"            // the description: 12,234 to 348,284, same size as its slot
    "    lis    8, 34\n"
    "    ori    8, 8, 793\n"
    "    lis    9, 998\n"
    "    ori    9, 9, 963\n"
    "ToyFieldStadium_Art_crop:\n"
    "    mr     4, 7\n"
    "    stw    8, 0x10(3)\n"
    "    stw    8, 0x4C(3)\n"
    "    stw    8, 0x24(3)\n"
    "    stw    9, 0x38(3)\n"
    "    sth    9, 0x26(3)\n"
    "    srwi   9, 9, 16\n"
    "    sth    9, 0x4C(3)\n"
    "    b      ToyFieldStadium_Art_end\n"
    "ToyFieldStadium_Art_plate:\n"            // the name plate, 200x24: centred
    "    lis    8, 0x3DE0\n"                  // 22 of 200
    "    lis    9, 0xBDE0\n"                  // -22 of 200
    "    lis    10, 0x3D80\n"                 // 1.5 of 24
    "    b      ToyFieldStadium_Art_name\n"
    "ToyFieldStadium_Art_over:\n"             // the name over the picture, 160x22: its letters end at the right edge
    "    lis    8, 0x3E38\n"                  // 29 of 160
    "    lis    9, 0x3E20\n"                  // 25 of 160
    "    li     10, 0\n"
    "ToyFieldStadium_Art_name:\n"
    "    addi   4, 7, -320\n"                 // record of texture 53
    "    stw    8, 0x10(3)\n"                 // borrow the first corner's texture position to load the numbers
    "    lfs    1, 0x10(3)\n"
    "    stw    9, 0x10(3)\n"
    "    lfs    2, 0x10(3)\n"
    "    stw    10, 0x10(3)\n"
    "    lfs    3, 0x10(3)\n"
    "    li     0, 0\n"
    "    stw    0, 0x10(3)\n"
    "    lfs    4, 0(3)\n"                    // left
    "    lfs    5, 0x3C(3)\n"                 // right
    "    fsubs  6, 5, 4\n"
    "    fmadds 4, 6, 1, 4\n"
    "    fmadds 5, 6, 2, 5\n"
    "    stfs   4, 0(3)\n"
    "    stfs   4, 0x14(3)\n"
    "    stfs   5, 0x28(3)\n"
    "    stfs   5, 0x3C(3)\n"
    "    lfs    4, 4(3)\n"                    // top
    "    lfs    5, 0x18(3)\n"                 // bottom
    "    fsubs  6, 5, 4\n"
    "    fmuls  6, 6, 3\n"
    "    fadds  4, 4, 6\n"
    "    fsubs  5, 5, 6\n"
    "    stfs   4, 4(3)\n"
    "    stfs   4, 0x40(3)\n"
    "    stfs   5, 0x18(3)\n"
    "    stfs   5, 0x2C(3)\n"
    "ToyFieldStadium_Art_end:\n",
    .address = 0x8000CBC8, .state = MSSB_MENU,
    .notes = "Toy Field is its own stop on the stadium select screen:\n"
             "Right from Bowser's Castle or Left from Mario Stadium.\n"
             "Don't use it with Toy Field Exhibition (hold L).");

// Left. Replaces `addic. r4, r4, -1` at 0x80650534 (menus.rel, USA GYQE01) in
// stadiumSelectControls, where Left moves the stadium cursor. r4 = cursor 0-5, 5 = Bowser's Castle.
// Toy Field is a seventh stop between the Castle and Mario Stadium. The screen has six tiles and its
// tables have six rows, so the cursor stays on the Castle and a flag says Toy Field is picked.
#undef  CGECKO_GATE_ADDR
#undef  CGECKO_GATE_VALUE
#define CGECKO_GATE_ADDR  0x80650530
#define CGECKO_GATE_VALUE 0x80830044
ASM(ToyFieldStadium_Left,
    "    lis    12, 0x802F\n"
    "    lwz    0, -0x480C(12)\n"            // flag 0x802EB7F4, free memory
    "    cmpwi  0, 0\n"
    "    beq    ToyFieldStadium_Left_off\n"
    "    li     0, 0\n"                      // Toy Field -> Castle
    "    stw    0, -0x480C(12)\n"
    "    li     4, 6\n"
    "    b      ToyFieldStadium_Left_end\n"
    "ToyFieldStadium_Left_off:\n"
    "    cmpwi  4, 0\n"
    "    bne    ToyFieldStadium_Left_end\n"
    "    li     0, 1\n"                      // Mario Stadium -> Toy Field (the game wraps the cursor to 5)
    "    stw    0, -0x480C(12)\n"
    "ToyFieldStadium_Left_end:\n"
    "    addic. 4, 4, -1\n",                  // the replaced instruction
    .address = 0x80650534, .state = MSSB_MENU);

// Right. Replaces `addi r4, r4, 1` at 0x80650584 (menus.rel), where Right moves
// the stadium cursor.
#undef  CGECKO_GATE_ADDR
#undef  CGECKO_GATE_VALUE
#define CGECKO_GATE_ADDR  0x80650580
#define CGECKO_GATE_VALUE 0x80830044
ASM(ToyFieldStadium_Right,
    "    lis    12, 0x802F\n"
    "    lwz    0, -0x480C(12)\n"
    "    cmpwi  0, 0\n"
    "    beq    ToyFieldStadium_Right_off\n"
    "    li     0, 0\n"                       // Toy Field -> Mario Stadium (the game wraps the cursor to 0)
    "    stw    0, -0x480C(12)\n"
    "    b      ToyFieldStadium_Right_end\n"
    "ToyFieldStadium_Right_off:\n"
    "    cmpwi  4, 5\n"
    "    bne    ToyFieldStadium_Right_end\n"
    "    li     0, 1\n"                       // Castle -> Toy Field
    "    stw    0, -0x480C(12)\n"
    "    li     4, 4\n"
    "ToyFieldStadium_Right_end:\n"
    "    addi   4, 4, 1\n",                    // the replaced instruction
    .address = 0x80650584, .state = MSSB_MENU);

// The pick. Replaces `li r0, 1` at 0x8065066C (menus.rel), just before the picked
// stadium's id in r5 is stored. The hold-L code "Toy Field Exhibition" uses the same spot.
#undef  CGECKO_GATE_ADDR
#undef  CGECKO_GATE_VALUE
#define CGECKO_GATE_ADDR  0x80650664
#define CGECKO_GATE_VALUE 0x7CA500AE
ASM(ToyFieldStadium_Pick,
    "    lis    12, 0x802F\n"
    "    lwz    0, -0x480C(12)\n"
    "    cmpwi  0, 0\n"
    "    beq    ToyFieldStadium_Pick_end\n"
    "    li     5, 6\n"                      // STADIUM_ID_TOY_FIELD
    "ToyFieldStadium_Pick_end:\n"
    "    li     0, 1\n",                      // the replaced instruction
    .address = 0x8065066C, .state = MSSB_MENU);

// The screen. Replaces `lis r3, 0x803C` at 0x806C3690 (menus.rel) in
// stadiumSelect_updateScene, which runs once a frame while the stadium screen is up.
// Drops the flag when it no longer fits, and shows the game's "?" art while Toy Field is picked.
// r28 = the scene, r30 = stadiumSelectFlags. r25-r27 and r31 are saved by the game and not in use yet.
#undef  CGECKO_GATE_ADDR
#undef  CGECKO_GATE_VALUE
#define CGECKO_GATE_ADDR  0x806C3694
#define CGECKO_GATE_VALUE 0x3800FFFF
ASM(ToyFieldStadium_Screen,
    "    lis    27, 0x802F\n"
    "    lwz    26, -0x480C(27)\n"                  // flag
    "    lis    3, 0x8075\n"
    "    lwz    0, 0xC34(3)\n"                      // menuCursors.stadium
    "    cmpwi  0, 5\n"
    "    bne    ToyFieldStadium_Screen_clear\n"
    "    lbz    0, 0(30)\n"                         // the random pick is spinning
    "    cmpwi  0, 0\n"
    "    beq    ToyFieldStadium_Screen_tile\n"
    "ToyFieldStadium_Screen_clear:\n"
    "    li     26, 0\n"
    "    stw    26, -0x480C(27)\n"
    "ToyFieldStadium_Screen_tile:\n"
    "    lis    12, 0x8003\n"
    "    addi   12, 12, 0x63D8\n"                   // overrideUIPartTexture(scene, record, part, element, picture)
    "    mr     31, 12\n"
    "    li     7, 1\n"                             // the Castle's tile: its own picture
    "    cmpwi  26, 0\n"
    "    bne    ToyFieldStadium_Screen_question\n"
    "    lis    3, 0x8036\n"
    "    lbz    0, 0x1C15(3)\n"                     // is Bowser's Castle unlocked?
    "    cmpwi  0, 0\n"
    "    bne    ToyFieldStadium_Screen_draw\n"
    "ToyFieldStadium_Screen_question:\n"
    "    li     7, 6\n"                             // "?"
    "ToyFieldStadium_Screen_draw:\n"
    "    li     4, 11\n"
    "    li     5, 2\n"
    "    li     6, 0x1E\n"
    "    bl     ToyFieldStadium_Screen_call\n"
    "    cmpwi  26, 0\n"
    "    beq    ToyFieldStadium_Screen_end\n"
    "    li     4, 0\n"                             // the big picture
    "    li     5, 1\n"
    "    li     6, 0x20\n"
    "    li     7, 0x12\n"
    "    bl     ToyFieldStadium_Screen_call\n"
    "    li     4, 2\n"                             // the stadium's name and small picture
    "    li     5, 1\n"
    "    li     6, 0x22\n"
    "    li     7, 6\n"
    "    bl     ToyFieldStadium_Screen_call\n"
    "    li     4, 3\n"
    "    li     5, 1\n"
    "    li     6, 0x25\n"
    "    li     7, 6\n"
    "    bl     ToyFieldStadium_Screen_call\n"
    "    li     4, 3\n"
    "    li     5, 3\n"
    "    li     6, 0x24\n"
    "    li     7, 6\n"
    "    bl     ToyFieldStadium_Screen_call\n"
    "    li     0, 1\n"                             // keep the big picture from cycling through the Castle's pictures
    "    sth    0, 0x18(28)\n"
    "    b      ToyFieldStadium_Screen_end\n"
    "ToyFieldStadium_Screen_call:\n"
    "    mr     3, 28\n"
    "    mtctr  31\n"
    "    bctr\n"
    "ToyFieldStadium_Screen_end:\n"
    "    lis    3, 0x803C\n",                        // the replaced instruction
    .address = 0x806C3690, .state = MSSB_MENU);

// The lock: lets it be picked while Bowser's Castle, whose tile it borrows, is still locked.
// Replaces `cmplwi r0, 1` at 0x80650614 (menus.rel): r0 = the picked stadium's id, 1 = Bowser's Castle,
// reached only when the Castle is locked. r3 is set again by the game right after.
#undef  CGECKO_GATE_ADDR
#undef  CGECKO_GATE_VALUE
#define CGECKO_GATE_ADDR  0x80650610
#define CGECKO_GATE_VALUE 0x7C0320AE
ASM(ToyFieldStadium_Lock,
    "    lis    3, 0x802F\n"
    "    lwz    3, -0x480C(3)\n"  // 1 while Toy Field is picked, else 0
    "    add    0, 0, 3\n"        // so the id no longer matches
    "    cmplwi 0, 1\n",           // the replaced instruction
    .address = 0x80650614, .state = MSSB_MENU);

#undef  CGECKO_GATE_ADDR
#undef  CGECKO_GATE_VALUE
#define CGECKO_GATE_ADDR  0
#define CGECKO_GATE_VALUE 1
