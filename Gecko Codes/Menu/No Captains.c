/*###########################################################
# No Captains
###########################################################*/
// Author: Mori
// What each patch does and why: docs/no_captains.md
#include "Include/game/UnknownHomes_Game.h"
#include "Include/static/UnknownHomes_Static.h"
#include "Include/Rio/PatchTable.h"

// Head of the game's list of linked modules: 0 while a REL is being unpacked, then the REL itself.
// Patching a half-unpacked REL corrupts it, because unpacking copies from what it already wrote.
#define LINKED_MODULE   VAR_ADDRESS(u32, 0x800030C8)
#define REL_BASE        0x8063EFC0

// The draft starts with nobody on the team, and Y empties all nine slots.
static const RioPatch EMPTY_DRAFT[] = {
    { 0x806527E0, 0x80050000, 0x3800FFFF },     // captainSelectScreen_manager: slot 0 = captain  -> none
    { 0x8064FCC8, 0x2C000001, 0x2C000000 },     // characterSelectControls, Y: ignore if 1 filled -> if 0 filled
    { 0x8064FCE8, 0x3B440001, 0x3B440000 },     //   clear from slot 1 -> from slot 0 (roster pointer)
    { 0x8064FCF0, 0x3BA00001, 0x3BA00000 },     //   (counter)
    { 0x806B692C, 0x7F660774, 0x38C00000 },     // css_updateRosterClearAndZMenu: keep the captain's icon -> icon 0
    { 0x806B69C8, 0x38E00001, 0x38E00004 },     //   and play it forward -> backward, like the other eight
    { 0x806B6E58, 0x7F600774, 0x38000000 },     //   wait for the captain's icon -> icon 0
    { 0x806B6E64, 0x38A00014, 0x38A00000 },     //   to reach frame 20 -> frame 0
};

// B takes the chosen captain off the team like anyone else. Challenge mode drafts with B too, and keeps its captain.
static const RioPatch B_REMOVES_CAPTAIN[] = {
    { 0x8064BFA8, 0x808746E0, 0x3880FFFE },     // characterSelectBPress: captain's id -> one no slot ever holds
};

// One player: the menu looks for the CPU's captain and uses whatever was in the register if there isn't one.
static const RioPatch CPU_WITHOUT_CAPTAIN[] = {
    { 0x806BBAAC, 0x5768063E, 0x3900FFFF },     // cssAction_case9: highlight the captain's slot -> no slot
    { 0x806BD764, 0x7D200774, 0x3800FFFF },     // css_startUnreadyAnim: keep the captain's icon -> hide all nine
    { 0x806BD3C0, 0x7FA40774, 0x48000028 },     // css_endUnreadyAnim: wait for the captain's icon -> don't
    { 0x806C106C, 0x7FC40774, 0x48000028 },     // css_updateTeamPanels: the same, inlined
};

CGECKO(NoCaptains, .state = MSSB_MENU,
       .notes = "Lets you draft a team without picking a captain.");
void NoCaptains(void)
{
    bool cpuHasCaptain = false;
    int  team, i;

    if (LINKED_MODULE != REL_BASE)
        return;

    for (i = 0; i < PLAYERS_PER_TEAM; i++)
        if (cursorPositions.roster.rosterCharID[1][i] == Static_Stats_Tables.captainSelectedID[1])
            cpuHasCaptain = true;

    RioPatch_Apply(EMPTY_DRAFT, RIO_PATCH_COUNT(EMPTY_DRAFT), true);
    RioPatch_Apply(B_REMOVES_CAPTAIN, RIO_PATCH_COUNT(B_REMOVES_CAPTAIN),
                   g_d_GameSettings.GameModeSelected != GAME_TYPE_CHALLENGE);
    RioPatch_Apply(CPU_WITHOUT_CAPTAIN, RIO_PATCH_COUNT(CPU_WITHOUT_CAPTAIN), !cpuHasCaptain);

    // The match gives the player in this slot captain star moves for 1 star instead of 2, and the game
    // leaves last game's slot here when no one is captain. Point it at a player without captain moves.
    for (team = 0; team < TEAMS_PER_GAME; team++)
    {
        int slot = 0;

        for (i = PLAYERS_PER_TEAM - 1; i >= 0; i--)
        {
            if (inMemRoster[team][i].stats.CharID == Static_Stats_Tables.captainSelectedID[team])
                break;
            if (inMemRoster[team][i].stats.CaptainStarHitPitch == CAPTAIN_STAR_TYPE_NONE)
                slot = i;
        }
        if (i < 0)
            Static_Stats_Tables.capLocationInOrder[team] = slot;
    }
}
