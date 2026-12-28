/*###########################################################
# Auto Superstar
###########################################################*/
// Author: Nuche17
// The hook site and what counts as a new roster: docs/superstars.md
#include "Include/Rio/Superstar.h"
#include "Include/menus/yd_step.h"

#define SCREEN_CHARACTER_SELECT 10

// initTeamManagementScreen, right after it builds both teams' batting orders. The pause menu's
// copy of the screen branches past this instruction.
CGECKO(AutoSuperstar, .address = 0x80047E2C, .instruction = "lis r4, -0x7FCD",
       .notes = "Every character on both teams starts as a superstar.\n"
                "Press Y on the batting order screen to turn one off.");
void AutoSuperstar(void)
{
    // The same test the game used to decide whether to build the batting orders. Coming back from
    // stadium select keeps the rosters, so it keeps the players' own choices too.
    const menuControlStruct* menu = VAR_ADDRESS(menuControlStruct*, menuControlVariables_ADDR);
    if (g_d_GameSettings.GameModeSelected == GAME_TYPE_CHALLENGE ||
        menu->previousScreen != SCREEN_CHARACTER_SELECT)
        return;

    for (int team = 0; team < TEAMS_PER_GAME; team++)
        for (int slot = 0; slot < PLAYERS_PER_TEAM; slot++)
            if (Superstar_Unlocked(inMemRoster[team][slot].stats.CharID))
                Superstar_Set(team, slot, true);
}
