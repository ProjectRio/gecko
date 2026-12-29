/*###########################################################
# Restore Inning Transition
###########################################################*/
// Author: matt-gree

// inningChange lets a player skip the side change with A, B or Start once
// g_GameLogic.framesInGameStatus reaches 120. On normal disc speed the fielders
// were still loading then, so the skip really came at about 204. Fast disc
// speed, which netplay forces since client 2.3, removes that wait.
// The transition still ends by itself at about 252 frames.
#define INNING_CHANGE_SKIP_COMPARE 0x8069C9BC   /* inningChange+0x340 */
#define CMPLWI_R0(n)               (0x28000000 | (n))
#define ORIGINAL_MIN_FRAMES        120
#define MIN_FRAMES                 204

CGECKO(RestoreInningTransition, .state = MSSB_GAME,
       .notes = "The change of sides can't be skipped until it has run about as long\n"
                "as it did before fast disc speed.");
void RestoreInningTransition(void)
{
    PatchInstruction_Conditional(INNING_CHANGE_SKIP_COMPARE,
                                 CMPLWI_R0(ORIGINAL_MIN_FRAMES), CMPLWI_R0(MIN_FRAMES));
}
