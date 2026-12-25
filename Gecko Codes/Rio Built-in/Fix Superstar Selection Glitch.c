/*###########################################################
# Fix Superstar Selection Glitch
###########################################################*/
// Author: VicklessFalcon
#include "Include/game/UnknownHomes_Game.h"
#include "Include/static/UnknownHomes_Static.h"

// Picking a character up in the batting order copies their stats here, and putting
// them down writes that copy back over the roster.
#define swapRosterSlot      ARRAY_1D_ADDRESS(u8, TEAMS_PER_GAME, 0x803CBCCC)
#define swapCharacterStats  ARRAY_1D_ADDRESS(CharacterStats, TEAMS_PER_GAME, 0x803C5144)

// The blr that ends battingOrderProcessInputs (0x8005A350), which applies stars and
// batting/fielding hand changes. The stock game leaves the picked-up copy as it was, so
// putting the character down undid the change but left charIsStarred as set.
// This keeps the copy up to date while a character is picked up.
CGECKO(FixSuperstarSelectionGlitch, .address = 0x8005AF64,
       .instruction = "blr",
       .notes = "Superstarring or switching hands on a picked-up character in the\n"
                "batting order is kept when you put them down.");
void FixSuperstarSelectionGlitch(void)
{
    for (int team = 0; team < TEAMS_PER_GAME; team++)
    {
        if (!g_TeamManagement.charSelectedToBeSwapped[team] || swapRosterSlot[team] >= PLAYERS_PER_TEAM)
            continue;

        // Copied as words to avoid a memcpy call
        u32* live = (u32*)&inMemRoster[team][swapRosterSlot[team]];
        u32* held = (u32*)&swapCharacterStats[team];
        for (int i = 0; i < sizeof(CharacterStats) / sizeof(u32); i++)
            held[i] = live[i];
    }
}
