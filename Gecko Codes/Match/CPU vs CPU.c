/*###########################################################
# CPU vs CPU
###########################################################*/
// Author: Nuche17

#include "Include/static/UnknownHomes_Static.h"

// No .state: the reset below has to run in the menus.
CGECKO(CPUvsCPU, .notes = "Both teams are controlled by the CPU.");
void CPUvsCPU()
{
    if (g_d_GameSettings._06 == 2) { // game.rel is loaded, not the menus
        g_d_GameSettings.p2_CPU_match_code = P2_CPU_CODE_CPU_VS_CPU;
    } else if (g_d_GameSettings.GameModeSelected == GAME_TYPE_CHALLENGE &&
               g_d_GameSettings.p2_CPU_match_code == P2_CPU_CODE_CPU_VS_CPU) {
        // Challenge never resets this between matches, and team management
        // reads with an uninitialized team index (invalid read at 0x80046304)
        // when it is still CPU vs CPU.
        g_d_GameSettings.p2_CPU_match_code = P2_CPU_CODE_1_PLAYER_GAME;
    }
}
