/*###########################################################
# Captain Placement
###########################################################*/
// Author: Nuche17
// Slot tracking, the borrowed UI records and the icon's coordinates: docs/captain_placement.md
#include "Include/game/UnknownHomes_Game.h"
#include "Include/static/UnknownHomes_Static.h"
#include "Include/game/replay/replay_inputs.h"
#include "Include/Rio/MenuScene.h"

#define NUM_TEAMS       2
#define NUM_SLOTS       9
#define REL_IN_MATCH    2       // g_d_GameSettings._06: 1 = menus, 2 = match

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
       .notes = "With duplicate characters, a crown marks which copy is your captain.\n"
                "Swap that copy in the batting order to move your captain.");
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

    if (CaptainSlot(team) == from)
        CaptainSlot(team) = to;
    else if (CaptainSlot(team) == to)
        CaptainSlot(team) = from;
}

/* =========================================================================
   The crown on the lineup screens
   ========================================================================= */
#define ELEM_PORTRAIT    0x29       // every record that uses it sets its own texture
#define PORTRAIT_PART    1
#define PORTRAIT_FRAME   5          // the frame where its art is closest to full size
#define TEX_CROWN        134        // white, so the record's colour tints it

#define CROWN_GOLD       0xFFC81EFF
#define CROWN_SHADOW     0x000000D0

// Where the crown sits from its anchor, less the portrait element's own offset.
#define LIST_X           32
#define LIST_Y           20
#define FIELD_X          (-3)
#define FIELD_Y          24

#define PositionOf(team, slot)   VAR_ADDRESS(s8, lineUpInfoStruct_ADDR + (team) * 0x24 + (slot) * 4 + 2)

static u32 F32Bits(int v)
{
    return v < 0 ? MS_F32_NEG(-v) : MS_F32_POS(v);
}

static void MoveToParent(u32 rec, u32 parent)
{
    u32 old = MS_PARENT(rec);
    if (old == parent)
        return;

    if (MS_CHILD(old) == rec)
        MS_CHILD(old) = MS_NEXT(rec);
    else
        for (u32 p = MS_CHILD(old); p != 0; p = MS_NEXT(p))
            if (MS_NEXT(p) == rec)
            {
                MS_NEXT(p) = MS_NEXT(rec);
                break;
            }

    MS_PARENT(rec)   = parent;
    MS_NEXT(rec)     = MS_CHILD(parent);
    MS_CHILD(parent) = rec;
}

static void HoldCrownArt(u32 rec)
{
    MS_OVERRIDE(rec, PORTRAIT_PART) = TEX_CROWN;
    MS_Hold(rec, PORTRAIT_FRAME);
}

// A crown and its shadow on anchor `anchor` of `parent`, from two spare records.
static void DrawCrown(u32 node, int spare, u32 parent, int anchor, int x, int y, int layer)
{
    for (int i = 0; i < 2; i++)     // shadow, then crown
    {
        u32 rec = MS_Record(node, spare + i);

        MoveToParent(rec, parent);
        MS_CHILD(rec)    = 0;       // its scout flags would hang off the crown
        MS_ELEM(rec)     = ELEM_PORTRAIT;
        MS_LAYER(rec)    = layer;
        MS_SUBINDEX(rec) = anchor;
        MS_POSX(rec)     = F32Bits(x + 1 - i);
        MS_POSY(rec)     = F32Bits(y + 1 - i);
        MS_COLOUR(rec)   = i ? CROWN_GOLD : CROWN_SHADOW;
        HoldCrownArt(rec);
        MS_Show(rec);
    }
}

static void CrownTeam(u32 node, int team, u32 list, u32 field, int spare, int layer)
{
    if (!ResolveCaptainSlot(team) || g_TeamManagement.zMenuActive[team])
    {
        for (int i = 0; i < 4; i++)
            MS_Hide(MS_Record(node, spare + i));
        return;
    }

    int slot = CaptainSlot(team);
    DrawCrown(node, spare,     MS_Record(node, list),  NUM_SLOTS - 1 - slot, LIST_X, LIST_Y, layer);
    DrawCrown(node, spare + 2, MS_Record(node, field), NUM_SLOTS - 1 - PositionOf(team, slot),
              FIELD_X, FIELD_Y, layer);
}

// teamManagementGraphics_steadyState: the screen's per-frame function, run from the
// frame after its records are built. The spares are Challenge scout-flag rows, hidden in
// every other mode. The pause menu shows only the team that paused.
CGECKO(CaptainPlacementIcon, .address = 0x80060184, .instruction = "stwu r1, -0x40(r1)");
void CaptainPlacementIcon(void)
{
    if (g_d_GameSettings.GameModeSelected == GAME_TYPE_CHALLENGE)
        return;

    u32 node = MS_CURRENT_NODE;
    if (g_d_GameSettings._06 == REL_IN_MATCH)
        CrownTeam(node, g_TeamManagement.playerWhoPaused, 80, 16, 0x134, 6);
    else
        for (int team = 0; team < NUM_TEAMS; team++)
            CrownTeam(node, team, 0x1A + team, 0xE4 + team, 0x164 + team * 4, 7);
}

/* =========================================================================
   The crown on the at-bat gauge
   ========================================================================= */
#define GAUGE_RECORDS    50         // in either of the game's two lists (batter's hand)
#define GAUGE_MAX_CROWNS 2          // one per team

// Portrait records, whose parents are the frames they sit in
#define GAUGE_NEXT_BATTER 6
#define GAUGE_PITCHER     9
#define GAUGE_BATTER      10

#define GAUGE_X          14
#define GAUGE_Y          53

// The team's captain in this match, or -1 if that slot isn't the captain's character
// (a team drafted with No Captains has none).
static int MatchCaptain(int team)
{
    int slot = g_GameLogic.Team_CaptainRosterLoc[team];
    return IsCaptainCharacter(team, slot) ? slot : -1;
}

static int AddGaugeCrown(UIRecordDescriptor* list, int n, int portrait)
{
    for (int i = 0; i < 2; i++, n++)
    {
        memcpy(&list[n], &list[portrait], sizeof(UIRecordDescriptor));
        list[n].elementIndex = ELEM_PORTRAIT;
        list[n].rgba = i ? CROWN_GOLD : CROWN_SHADOW;
        ((u32*)&list[n])[1] = F32Bits(GAUGE_X + 1 - i);
        ((u32*)&list[n])[2] = F32Bits(GAUGE_Y + 1 - i);
    }
    return n;
}

// draw_initStarGaugeHud's call to addGraphicsElementToScene(node, list): make the call
// here with the crowns on the end of the list, so the scene frees them with the rest.
CGECKO(CaptainPlacementGauge, .address = 0x806D9970, .instruction = "nop", .state = MSSB_GAME);
void CaptainPlacementGauge(void)
{
    READ_GAME_REG(u32, node, 3);
    u32 stock = *(volatile u32*)(_sp + 0x8 + ((4 - 3) << 2));

    UIRecordDescriptor list[GAUGE_RECORDS + GAUGE_MAX_CROWNS * 2 + 1];
    int n = GAUGE_RECORDS;
    memcpy(list, (void*)stock, GAUGE_RECORDS * sizeof(UIRecordDescriptor));

    if (g_d_GameSettings.GameModeSelected == GAME_TYPE_EXHIBITION_GAME)
    {
        const GameControlsStruct* game = &g_GameLogic;
        int side = game->homeTeamBattingInd_fieldingTeam;
        int next = game->currentBatterPerTeam[side] % NUM_SLOTS + 1;
        int captain = MatchCaptain(game->teamBatting);

        if (g_Pitcher.rosterID == MatchCaptain(game->teamFielding))
            n = AddGaugeCrown(list, n, GAUGE_PITCHER);
        if (g_Batter.rosterID == captain)
            n = AddGaugeCrown(list, n, GAUGE_BATTER);
        else if (game->battingOrderAndPositionMapping[side][next][0] == captain)
            n = AddGaugeCrown(list, n, GAUGE_NEXT_BATTER);
    }
    memcpy(&list[n], (void*)(stock + GAUGE_RECORDS * sizeof(UIRecordDescriptor)), sizeof(UIRecordDescriptor));

    addGraphicsElementToScene((DrawingSceneStruct*)node, list);
    for (int i = GAUGE_RECORDS; i < n; i++)
        HoldCrownArt(MS_Record(node, i));
}
