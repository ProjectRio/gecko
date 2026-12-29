/*###########################################################
# Captain Swap on Batting Order
###########################################################*/
// Author: Nuche17
// What follows the captain, and both hook sites: docs/captain_swap_batting_order.md
#include "Include/static/UnknownHomes_Static.h"
#include "Include/game/replay/replay_inputs.h"
#include "Include/Dolphin/pad.h"
#include "Include/Unknown/mb_subfunc.h"
#include "Include/musyx/musyx.h"
#include "Include/text/text.h"
#include "Include/Rio/MenuScene.h"

#define NUM_TEAMS              2
#define NUM_SLOTS              9
#define NUM_CAPTAINS           12
#define REL_IN_MATCH           2        // g_d_GameSettings._06: 1 = menus, 2 = match

#define calcStartingChemStars  fn_800670A0

#define MenuSoundVolumes       ((u8*)0x800EFBA4)
#define SFX_CAPTAIN_SWAPPED    0x1BC
#define SFX_CANNOT_SWAP        0x1BA

// Team management records; each has one per team
#define REC_TEAM_NAME          0x8
#define REC_TEAM_LOGO          0xC

// The scrolling text's first line, "Select batting order.", which the screen's title also says.
// The new line fills that string exactly.
#define MENU_TEXT_BANK         0
#define TICKER_STRING          252
#define UPPER(c)               ((c) - '!')     // also digits and punctuation
#define LOWER(c)               ((c) - 'a' + 62)
#define SPACE                  0x4002
#define GAP                    0x4003
#define END                    0x4000
#define OPEN_QUOTE             0x8057
#define CLOSE_QUOTE            0x8058

static const u16 SWAP_TICKER[] = {             // Press "Start" to swap captain.
    UPPER('P'), LOWER('r'), LOWER('e'), LOWER('s'), LOWER('s'), SPACE,
    OPEN_QUOTE, UPPER('S'), LOWER('t'), LOWER('a'), LOWER('r'), LOWER('t'), CLOSE_QUOTE, SPACE,
    LOWER('t'), LOWER('o'), SPACE, LOWER('s'), LOWER('w'), LOWER('a'), LOWER('p'), SPACE,
    LOWER('c'), LOWER('a'), LOWER('p'), LOWER('t'), LOWER('a'), LOWER('i'), LOWER('n'), UPPER('.'), GAP, END,
};

static void SetTickerText(void)
{
    u16* text = screenTextArray.textBanks[MENU_TEXT_BANK]->strings[TICKER_STRING] + 1;     // after its colour code
    if (text[0] != UPPER('S'))
        return;         // already set
    for (int i = 0; i < (int)LEN(SWAP_TICKER); i++)
        text[i] = SWAP_TICKER[i];
}

static bool IsAllowedCaptain(int charID)
{
    const u8* captains = (const u8*)captainIDMappings_ADDR;
    for (int i = 0; i < NUM_CAPTAINS; i++)
        if (captains[i] == charID)
            return true;
    return false;
}

// The draft keeps the captain first in its roster, so going back to it needs the same.
static void MoveToFrontOfDraftRoster(int team, int charID)
{
    structCharSelect* roster = &cursorPositions.roster;

    for (int i = 0; i < NUM_SLOTS; i++)
        if (roster->rosterCharID[team][i] == charID)
        {
            u8 position = roster->positionSwapMapping[team][i];

            roster->rosterCharID[team][i]        = roster->rosterCharID[team][0];
            roster->positionSwapMapping[team][i] = roster->positionSwapMapping[team][0];
            roster->rosterCharID[team][0]        = charID;
            roster->positionSwapMapping[team][0] = position;
            return;
        }
}

static bool SwapCaptain(int team)
{
    structCharSelect* roster = &cursorPositions.roster;
    int slot = g_TeamManagement.teamManagement_cursorPos[team] - 1;     // 0 is the OK button

    if (slot < 0 || slot >= NUM_SLOTS
        || g_TeamManagement.zMenuActive[team] || g_TeamManagement.charSelectedToBeSwapped[team])
        return false;

    int captain = inMemRoster[team][slot].stats.CharID;
    if (!IsAllowedCaptain(captain))
        return false;

    Static_Stats_Tables.capLocationInOrder[team] = slot;
    if (Static_Stats_Tables.captainSelectedID[team] == captain)
        return true;        // another copy of the same captain: same logo and stars

    Static_Stats_Tables.captainSelectedID[team] = captain;
    MoveToFrontOfDraftRoster(team, captain);

    const u8* chemistry = (const u8*)&Static_Stats_Tables.characterStats[captain / 9][captain % 9].chemistry;
    for (int i = 1; i < NUM_SLOTS; i++)
        roster->chemWCaptain[team][i] = chemistry[roster->rosterCharID[team][i]];

    teamLogoDetermination(team);
    calcStartingChemStars(team);
    return true;
}

// teamManagement_takeInputs, once it has settled whose team this pad is editing.
// The function handles every button but Start.
CGECKO(CaptainSwapBattingOrder, .address = 0x800462B4, .instruction = "extsb r0, r5",
       .notes = "On the batting order screen, press Start over a character to make them the captain.");
void CaptainSwapBattingOrder(void)
{
    READ_GAME_REG(u32, newInput, 3);
    u32 team = *(volatile u32*)(_sp + 0x8 + ((28 - 3) << 2));

    if (!(newInput & PAD_BUTTON_START) || team >= NUM_TEAMS)
        return;
    if (g_d_GameSettings._06 == REL_IN_MATCH || g_d_GameSettings.GameModeSelected == GAME_TYPE_CHALLENGE)
        return;
    if (g_TeamManagement.teamConfirmed[team])
        return;

    sndFXStartEx(SwapCaptain(team) ? SFX_CAPTAIN_SWAPPED : SFX_CANNOT_SWAP, MenuSoundVolumes[3], 0x3F, 0);
}

// teamManagementGraphics_steadyState, each frame: the screen sets its team name and logo
// only when it is built. The scrolling text is set here too.
CGECKO(CaptainSwapBattingOrderLogo, .address = 0x800601AC, .instruction = "mr r29, r30");
void CaptainSwapBattingOrderLogo(void)
{
    if (g_d_GameSettings._06 == REL_IN_MATCH)
        return;

    SetTickerText();

    u32 node = MS_CURRENT_NODE;
    for (int team = 0; team < NUM_TEAMS; team++)
    {
        u32 frame = MS_FRAME_OF(Static_Stats_Tables.teamName[team]);
        MS_FRAME(MS_Record(node, REC_TEAM_NAME + team)) = frame;
        MS_FRAME(MS_Record(node, REC_TEAM_LOGO + team)) = frame;
    }
}
