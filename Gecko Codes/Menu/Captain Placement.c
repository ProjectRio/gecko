/*###########################################################
# Captain Placement
###########################################################*/
// Author: Nuche17
// Slot tracking and how another code changes the captain: docs/captain_placement.md
#include "Include/game/UnknownHomes_Game.h"
#include "Include/static/UnknownHomes_Static.h"
#include "Include/game/replay/replay_inputs.h"

#define NUM_TEAMS       2
#define NUM_SLOTS       9

// roster slot of the character picked up on the team-management screen
#define PickedUpSlot(team)   VAR_ADDRESS(u8, 0x803CBCCC + (team))
#define CaptainSlot(team)    Static_Stats_Tables.capLocationInOrder[team]

static inline bool IsCaptainCharacter(int team, int slot)
{
    return inMemRoster[team][slot].stats.CharID == Static_Stats_Tables.captainSelectedID[team];
}

// Keep the slot if it still holds the captain's character, else use the first
// copy. False, with the slot untouched, if the team has no copy at all.
static bool ResolveCaptainSlot(int team)
{
    if (CaptainSlot(team) < NUM_SLOTS && IsCaptainCharacter(team, CaptainSlot(team)))
        return true;

    for (int slot = 0; slot < NUM_SLOTS; slot++)
        if (IsCaptainCharacter(team, slot))
        {
            CaptainSlot(team) = slot;
            return true;
        }
    return false;
}

// setCaptainLocInRoster: the stock loop has no break, so the LAST copy always won.
// The blr returns to the caller, so the stock body never runs.
CGECKO(CaptainPlacement, .address = 0x80069854, .instruction = "blr",
       .notes = "With duplicate characters, the first copy of your captain in the batting\n"
                "order is the captain. Move that copy and the captaincy moves with it.");
void CaptainPlacement(void)
{
    for (int team = 0; team < NUM_TEAMS; team++)
        ResolveCaptainSlot(team);
}

// The blr that ends assignBattingOrder: a new lineup, so start from the first copy
// rather than a slot left over from the last game.
CGECKO(CaptainPlacementReset, .address = 0x80066EA8, .instruction = "blr");
void CaptainPlacementReset(void)
{
    for (int team = 0; team < NUM_TEAMS; team++)
    {
        CaptainSlot(team) = NUM_SLOTS;
        if (!ResolveCaptainSlot(team))
            CaptainSlot(team) = 0;
    }
}

// teamManagement_pickOrSwapCharacter(charSelected, team): on the second press the two
// batting slots trade places, so the captain goes with whichever of them they were in.
CGECKO(CaptainPlacementSwap, .address = 0x800471F4, .instruction = "stwu r1, -0x190(r1)");
void CaptainPlacementSwap(void)
{
    READ_GAME_REG(u32, charSelected, 3);
    u32 team = *(volatile u32*)(_sp + 0x8 + ((4 - 3) << 2));

    team &= 0xFF;
    if ((charSelected & 0xFF) == 0 || team >= NUM_TEAMS)
        return;
    // the fielding view trades positions only; batting slots stay put
    if (g_TeamManagement.rosterView[team] != ROSTER_VIEW_BATTING_ORDER)
        return;

    int from = PickedUpSlot(team);
    int to   = g_TeamManagement.teamManagement_cursorPos[team] - 1;
    if (from >= NUM_SLOTS || to < 0 || to >= NUM_SLOTS)
        return;

    ResolveCaptainSlot(team);       // another code may have just changed the captain
    if (CaptainSlot(team) == from)
        CaptainSlot(team) = to;
    else if (CaptainSlot(team) == to)
        CaptainSlot(team) = from;
}
