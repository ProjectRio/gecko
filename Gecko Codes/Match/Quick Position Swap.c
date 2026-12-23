/*###########################################################
# Quick Position Swap
###########################################################*/
// Author: Nuche17
// The pause menu's states and all four hook sites: docs/quick_position_swap.md
#include "Include/static/UnknownHomes_Static.h"
#include "Include/game/UnknownHomes_Game.h"
#include "Include/game/match_setup/pause_menu.h"
#include "Include/game/replay/replay_inputs.h"
#include "Include/Dolphin/pad.h"
#include "Include/Unknown/File_0x800625a4.h"
#include "Include/Unknown/File_0x800b0a14.h"
#include "Include/musyx/musyx.h"

/* The synced header types g_Controls as a pointer; the game keeps four InputStructs here. */
#define g_ControlsByPort          ARRAY_1D_ADDRESS(InputStruct, 4, 0x80893928)
#define PreventCursorMovement     ((volatile u8*)0x803C6705)    // gameSetUpStep.preventCursorMovement
#define MenuSoundVolumes          ((u8*)0x800EFBA4)
#define SFX_CONFIRM               0x1B8

// pauseControl
#define pauseSide                 pauseControl._1D8     // 0 = the fielding team paused
#define pauseScreen               pauseControl._1D1
#define optionListExit            pauseControl._1D9
#define stateFrames               pauseControl._12
#define pauseMenu_setScreen       fn_3_AFD80
#define pauseMenu_updateFieldingTeamMenu  ((void (*)(void))0x806ED3C8)
#define PAUSE_SUB_PANEL_INIT      ((void (*)(void))0x806D7E74)  // the header's pauseSubPanel_init is a wrapper

#define SCREEN_FIELDER_SWAP       4
#define MENU_STATE_RESUME_FADE    3
#define LINEUP_STATE_INPUT        4
#define PROCESS_TM_EXIT           0x43
#define PROCESS_ON_SCREEN         2
#define PROCESS_UNLOAD_MENU_1     14

// A byte of pauseControl that the game clears each inning and never reads
#define quickSwap                 pauseControl._1D6
#define QUICK_OPEN                1     // Z + Start: go to Swap Positions, not the menu
#define QUICK_LEAVE               2     // Start was pressed in Swap Positions
#define QUICK_RESUME              4     // Swap Positions is closing: go to the game, not the menu

#define CHORD_FRAMES              10    // Z may come this long after Start

// transitionToPauseScreen, on each of the 60 frames between Start and the pause menu.
CGECKO(QuickSwapChord, .address = 0x806EEB2C, .state = MSSB_GAME, .instruction = "lha r0, 0xc(r6)",
       .notes = "Fielding team: press Z + Start to go straight to Swap Positions.\n"
                "Press Start there to go straight back to the game.");
void QuickSwapChord(void)
{
    if (pauseControl.counter <= 1)
        quickSwap = 0;

    int team = g_GameLogic.teamFielding;
    if (pauseControl.counter > CHORD_FRAMES || pauseSide != 0
        || g_GameLogic.teamIsCPU[team] || !g_d_GameSettings.exhibitionMatchInd)
        return;

    if (g_ControlsByPort[g_GameLogic.teams[team]].buttonInput & PAD_TRIGGER_Z)
        quickSwap = QUICK_OPEN;
}

// loadPauseMenu, once it has loaded the graphics and chosen the fielding team's menu.
CGECKO(QuickSwapOpen, .address = 0x806EE484, .state = MSSB_GAME, .instruction = "sth r0, 0x10(r4)");
void QuickSwapOpen(void)
{
    if (!(quickSwap & QUICK_OPEN))
        return;
    quickSwap = 0;

    pauseMenu_updateFieldingTeamMenu();     // its first state records the positions to compare with
    optionListExit = 0;                     // else the panel below removes itself at once
    insertSceneTask(PAUSE_SUB_PANEL_INIT, 2);
    pauseMenu_setScreen(SCREEN_FIELDER_SWAP);
}

// positionSwapScreenInputs, once it has copied this frame's buttons to g_TeamManagement.
CGECKO(QuickSwapLeave, .address = 0x806EC854, .state = MSSB_GAME, .instruction = "lis r3, 0x8089");
void QuickSwapLeave(void)
{
    int team = pauseControl.port;

    if (pauseScreen != SCREEN_FIELDER_SWAP || !g_d_GameSettings.exhibitionMatchInd || g_GameLogic.teamIsCPU[team])
        return;

    if ((g_TeamManagement.playerInputs[team].newInput & PAD_BUTTON_START) && !(quickSwap & QUICK_RESUME))
        quickSwap = QUICK_LEAVE;
    if (!(quickSwap & QUICK_LEAVE))
        return;

    // Close the player profile, and let it and any swap finish moving first
    g_TeamManagement.zMenuOpen[team] = 0;
    if (g_TeamManagement.teamManagementProcessID != PROCESS_ON_SCREEN || g_TeamManagement.zMenuActive[team]
        || PreventCursorMovement[0] || PreventCursorMovement[1])
        return;

    // What the screen does for A on OK
    quickSwap = QUICK_RESUME;
    updateCharacterSelectProcessCode(team, PROCESS_TM_EXIT);
    g_TeamManagement.teamManagementProcessID = PROCESS_UNLOAD_MENU_1;
    sndFXStartEx(SFX_CONFIRM, MenuSoundVolumes[1], 0x3F, 0);
}

// positionSwap, once Swap Positions has closed and it has chosen the fielding team's menu.
CGECKO(QuickSwapResume, .address = 0x806ECABC, .state = MSSB_GAME, .instruction = "sth r0, 0x10(r3)");
void QuickSwapResume(void)
{
    if (!(quickSwap & QUICK_RESUME))
        return;
    quickSwap = 0;

    // What the menu does for Start: Resume is its first option
    pauseControl.cursor = 0;
    pauseControl.state = MENU_STATE_RESUME_FADE;
    stateFrames = 0;
}
