/*###########################################################
# MFS Lockup Fix
###########################################################*/
// Author: VicklessFalcon
#include "Include/game/UnknownHomes_Game.h"
#include "Include/game/fielding/fielder.h"

// Manual Fielder Select can leave a play where nobody can field the ball but the runners keep going.
//
// The game drops a fielder from its base coverage list when he is controlled more than 3 m off the
// base. Switch away from him before that, and he gets another job but stays on the list. The base
// looks covered, so a throw there goes to him, and only a receiver doing a covering job can turn a
// missed throw into a loose ball. The ball then stays "thrown" and nobody can be selected.

// The scene number still says "match" for a moment while the menus load over the match code, and a
// hook written then lands in menu code. So also need this instruction, in the hook's cache line.
#undef  CGECKO_GATE_ADDR
#undef  CGECKO_GATE_VALUE
#define CGECKO_GATE_ADDR  0x8069DE94   /* beq, past handleDeadBall */
#define CGECKO_GATE_VALUE 0x41820008

#define OFF_THE_BASE 3   /* metres, the game's own limit for a controlled fielder */
#define STUCK_FRAMES 20  /* a normal throw was never more than 7 frames late */

/* Nothing in the game uses this byte, and every pitch clears it. */
#define framesThrowIsLate g_FieldingLogic._0120

/* Once he is off the list, the game's fielding_reassignBaseCoverage sends somebody to the base. */
static void DropFieldersWhoLeftTheirBase(void)
{
    for (int base = COVER_LOCATION_HOME; base <= COVER_LOCATION_THIRD; base++)
    {
        int fielder = g_FieldingLogic.fielderAssignedLocationIndex[base];
        if (fielder < 0)
            continue;
        if (g_Fielders[fielder].locationResponsibleForCovering == base)
            continue;
        /* a float constant here would be read from the wrong address (CGecko loses it past a branch) */
        if ((int)g_Fielders[fielder].distanceToBases[base] < OFF_THE_BASE)
            continue;

        g_FieldingLogic.fielderAssignedLocationIndex[base] = FIELDING_POSITION_NONE;
        g_FieldingLogic.baseCoveredInd[base] = FALSE;
    }
}

/* Safety net: run the game's own missed throw check for a receiver who isn't running it himself. */
static void FreeStuckThrow(void)
{
    if (g_Ball.framesUntilThrowReachesDest > 0 || g_Ball.catchAnimationTotalFrames != 0)
    {
        framesThrowIsLate = 0;
        return;
    }
    if (framesThrowIsLate < STUCK_FRAMES)
        framesThrowIsLate++;
    else
        checkForAndHandleLooseBalls();
}

// simulateLiveBallCore, right before processScoreChanges(0): once per frame of a live ball
CGECKO(MFSLockupFix, .address = 0x8069DE9C, .state = MSSB_GAME,
       .instruction = "li r3, 0",
       .notes = "Fixes the glitch where Manual Fielder Select leaves nobody able to field a throw\n"
                "while the runners keep going.");
void MFSLockupFix(void)
{
    if (g_Ball.deadBallReason != DEAD_BALL_REASON_NONE || g_FieldingLogic.playOverInd
        || g_BallsStrikesOuts.outs >= 3)
        return;

    if (g_Ball.ballState == BALL_STATE_THROWN)
    {
        FreeStuckThrow();
        return;
    }
    framesThrowIsLate = 0;
    DropFieldersWhoLeftTheirBase();
}
