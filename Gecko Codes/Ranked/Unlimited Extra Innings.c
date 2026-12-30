/*###########################################################
# Unlimited Extra Innings
###########################################################*/
// Author: LittleCoaks
#include "Include/game/UnknownHomes_Game.h"

#define EXTRA_INNINGS_ADDR 0x80699A10
#define ADDI_R0_R4_3    0x38040003   /* extra innings allowed = innings + 3   */
#define ADDI_R0_R4_246  0x380400F6   /* ... = innings + 246: never runs out   */

// g_Scores has room for 18 innings of runs per team. In the 19th the away team's runs would land on
// the home team's total, and the home team's own runs would never be added up. So the inning number
// stays at 18: later innings add their runs to the 18th, and the totals stay right.
#define LAST_INNING ((s32)LEN(g_Scores.scores[0].byInning))

CGECKO(UnlimitedExtraInnings, .state = MSSB_GAME,
       .notes = "Games do not end until there is a winner.\n"
                "The inning number stops at 18, the most the game can keep score for.");
void UnlimitedExtraInnings(void)
{
    PatchInstruction_Conditional(EXTRA_INNINGS_ADDR, ADDI_R0_R4_3, ADDI_R0_R4_246);

    // The scene number still says "match" for a moment while the menus load over the match code.
    // The patched instruction says whether the match is really there.
    if (*(volatile u32*)EXTRA_INNINGS_ADDR != ADDI_R0_R4_246)
        return;
    if (g_Scores.Inning > LAST_INNING)
        g_Scores.Inning = LAST_INNING;
}
