/*###########################################################
# First Duplicate Is Captain
###########################################################*/
// Author: VicklessFalcon
#include "Include/game/UnknownHomes_Game.h"
#include "Include/static/UnknownHomes_Static.h"

// The blr that ends setCaptainLocInRoster (0x80069854). The stock loop has no break,
// so capLocationInOrder ends up on the LAST roster slot that matches the captain.
// This picks the first one instead. No match leaves the stock value alone.
CGECKO(FirstDuplicateIsCaptain, .address = 0x800698F4,
       .instruction = "blr",
       .notes = "With duplicate characters, the first copy of the captain in the\n"
                "batting order is the captain instead of the last.");
void FirstDuplicateIsCaptain(void)
{
    for (int team = 0; team < TEAMS_PER_GAME; team++)
    {
        for (int i = 0; i < PLAYERS_PER_TEAM; i++)
        {
            if (inMemRoster[team][i].stats.CharID == Static_Stats_Tables.captainSelectedID[team])
            {
                Static_Stats_Tables.capLocationInOrder[team] = i;
                break;
            }
        }
    }
}
