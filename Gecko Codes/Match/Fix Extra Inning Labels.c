/*###########################################################
# Fix Extra Inning Labels
###########################################################*/
// Author: VicklessFalcon
#include "Include/game/UnknownHomes_Game.h"

// draw_ScoreInningHud picks st / nd / rd / th (frames 0-3 of one element) from a list with an entry
// for each of the first 12 innings. The zeros after it make innings 13-16 "st". From the 17th on the
// game reads past the end of the list and asks for a frame that doesn't exist, which is drawn as
// the word SAFE.

// The scene number still says "match" for a moment while the menus load over the match code. So this
// also needs the untouched instruction in front of the first hook, `li r4, 3`, to be in place.
#undef  CGECKO_GATE_ADDR
#undef  CGECKO_GATE_VALUE
#define CGECKO_GATE_ADDR  0x806DA9BC
#define CGECKO_GATE_VALUE 0x38800003

#define FRAME_ST 0
#define FRAME_TH 3

static int OrdinalSuffixFrame(int inning)
{
    int tens = inning / 10 % 10;
    int ones = inning % 10;

    if (tens == 1 || ones == 0 || ones > 3)
        return FRAME_TH;
    return FRAME_ST + ones - 1;
}

// The game looks the frame up twice, `lbzx r7, r30, r0` each time: once for each of the element's two parts.
CGECKO(FixExtraInningLabels_First, .address = 0x806DA9C0, .state = MSSB_GAME,
       .notes = "Fixes the inning number between innings: 13st to 16st,\n"
                "and the word SAFE from the 17th inning on. Looks only.");
void FixExtraInningLabels_First(void)
{
    WRITE_GAME_REG(7, OrdinalSuffixFrame(g_Scores.Inning));
}

CGECKO(FixExtraInningLabels_Second, .address = 0x806DA9EC, .state = MSSB_GAME);
void FixExtraInningLabels_Second(void)
{
    WRITE_GAME_REG(7, OrdinalSuffixFrame(g_Scores.Inning));
}

#undef  CGECKO_GATE_ADDR
#undef  CGECKO_GATE_VALUE
#define CGECKO_GATE_ADDR  0
#define CGECKO_GATE_VALUE 1
