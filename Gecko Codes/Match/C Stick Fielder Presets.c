/*###########################################################
# C Stick Fielder Presets
###########################################################*/
// Author: VicklessFalcon
#include "Include/game/UnknownHomes_Game.h"
#include "Include/game/replay/replay_inputs.h"
#include "Include/static/UnknownHomes_Static.h"

// Before the pitch, the fielding player flicks the C-stick to move the outfield, or holds Z and
// flicks it to move the infield. The opposite flick steps back towards the normal spots.
//
//              outfield          infield (hold Z)
//   up         back              double play depth, then guard the lines
//   down       in                infield in, then corners in only
//   left       shift left        shift left, then a bigger shift
//   right      shift right       shift right, then a bigger shift
//
// X puts everyone back on the normal spots.
//
// The game reads every fielder's spot from two tables each frame before the ball is hit, and jogs
// anyone who isn't there over to it. So this only rewrites the tables. Holding runners on, covering
// second on a steal and charging a bunt are the game's own rules and still win.

// The scene number still says "match" for a moment while the menus load over the match code, and a
// hook written then lands in menu code. So also need this instruction, in the hook's cache line.
#undef  CGECKO_GATE_ADDR
#undef  CGECKO_GATE_VALUE
#define CGECKO_GATE_ADDR  0x80697FFC   /* lha r9, 0x11E(r8) */
#define CGECKO_GATE_VALUE 0xA928011E

#define FLICK_ON  56   /* the stick has to pass this to count... */
#define FLICK_OFF 30   /* ...and come back inside this before the next flick */

#define NO_PORT 4

typedef struct { f32 x, z; } Spot;

/* [1B, 2B, 3B, SS][no runner to hold, holding before the pitch, runner to hold after the pitch starts] */
#define InfieldSpots  ARRAY_2D_ADDRESS(Spot, 4, 3, 0x807B5B54)
/* [LF, CF, RF] */
#define OutfieldSpots ARRAY_1D_ADDRESS(Spot, 3, 0x807B5BD4)

/* The outfield table has a fourth entry that nothing reads. It is part of the match file, so it is
   back to zero every time a match loads. */
typedef struct
{
    s8 infield;        /* INFIELD_* */
    s8 outfieldDepth;  /* -1 in, 1 back */
    s8 outfieldSide;   /* -1 left, 1 right */
    u8 halfInning;     /* the half inning these belong to */
    u8 stickHeld;
    u8 _5[3];
} PresetState;
#define Presets VAR_ADDRESS(PresetState, 0x807B5BEC)

enum
{
    INFIELD_NORMAL,
    INFIELD_IN,
    INFIELD_CORNERS_IN,
    INFIELD_DOUBLE_PLAY,
    INFIELD_GUARD_LINES,
    INFIELD_LEFT,
    INFIELD_BIG_LEFT,
    INFIELD_RIGHT,
    INFIELD_BIG_RIGHT,
    INFIELD_COUNT
};

/* 1B, 2B, 3B, SS. Third base is on the negative side. Picked with Rio's batted balls from Superstars
   Off and On. The big shifts put three fielders on one side. */
static const Spot s_infield[INFIELD_COUNT][4] = {
    { {  18.5f, 22.0f }, {  11.0f, 36.0f }, { -18.5f, 22.0f }, { -11.0f, 36.0f } },
    { {  17.0f, 19.5f }, {  11.0f, 33.0f }, { -17.0f, 19.5f }, { -11.0f, 33.0f } },
    { {  16.5f, 19.0f }, {  11.0f, 36.0f }, { -16.5f, 19.0f }, { -11.0f, 36.0f } },
    { {  18.5f, 22.0f }, {   9.0f, 36.5f }, { -18.5f, 22.0f }, {  -9.0f, 36.5f } },
    { {  21.3f, 22.8f }, {  11.0f, 36.0f }, { -21.3f, 22.8f }, { -11.0f, 36.0f } },
    { {  20.5f, 23.5f }, {   9.0f, 37.0f }, { -20.0f, 24.0f }, { -15.0f, 37.0f } },
    { {  16.5f, 28.5f }, { -11.5f, 36.0f }, { -21.5f, 24.5f }, { -22.5f, 35.5f } },
    { {  20.0f, 24.0f }, {  15.0f, 37.0f }, { -20.5f, 23.5f }, {  -9.0f, 37.0f } },
    { {  21.5f, 24.5f }, {  22.5f, 35.5f }, { -16.5f, 28.5f }, {  11.5f, 36.0f } },
};

/* The game's own spots while there is a runner to hold: before the pitch, then during it */
static const Spot s_holdDuringPitch[4] = {
    { 17.5f, 20.0f }, { 10.0f, 37.0f }, { -17.5f, 22.0f }, { -10.0f, 37.0f },
};

/* [in, normal, back][left, normal, right][LF, CF, RF]. A shift turns all three 5 degrees around
   home, in is 5 m and back is 3 m. */
static const Spot s_outfield[3][3][3] = {
    { { { -36.3f, 52.7f }, {  -6.2f, 70.7f }, {  26.6f, 58.2f } },
      { { -31.5f, 55.6f }, {   0.0f, 71.0f }, {  31.5f, 55.6f } },
      { { -26.6f, 58.2f }, {   6.2f, 70.7f }, {  36.3f, 52.7f } } },
    { { { -39.1f, 56.8f }, {  -6.6f, 75.7f }, {  28.6f, 62.7f } },
      { { -34.0f, 60.0f }, {   0.0f, 76.0f }, {  34.0f, 60.0f } },
      { { -28.6f, 62.7f }, {   6.6f, 75.7f }, {  39.1f, 56.8f } } },
    { { { -40.8f, 59.3f }, {  -6.9f, 78.7f }, {  29.9f, 65.5f } },
      { { -35.5f, 62.6f }, {   0.0f, 79.0f }, {  35.5f, 62.6f } },
      { { -29.9f, 65.5f }, {   6.9f, 78.7f }, {  40.8f, 59.3f } } },
};

/* What the infield does next: [up, down, left, right][preset now]. Same way again for the second
   version, the opposite way for normal, across for a fresh start in that direction. */
#define N INFIELD_NORMAL
static const s8 s_infieldNext[4][INFIELD_COUNT] = {
    { INFIELD_DOUBLE_PLAY, N, N, INFIELD_GUARD_LINES, INFIELD_GUARD_LINES,
      INFIELD_DOUBLE_PLAY, INFIELD_DOUBLE_PLAY, INFIELD_DOUBLE_PLAY, INFIELD_DOUBLE_PLAY },
    { INFIELD_IN, INFIELD_CORNERS_IN, INFIELD_CORNERS_IN, N, N,
      INFIELD_IN, INFIELD_IN, INFIELD_IN, INFIELD_IN },
    { INFIELD_LEFT, INFIELD_LEFT, INFIELD_LEFT, INFIELD_LEFT, INFIELD_LEFT,
      INFIELD_BIG_LEFT, INFIELD_BIG_LEFT, N, N },
    { INFIELD_RIGHT, INFIELD_RIGHT, INFIELD_RIGHT, INFIELD_RIGHT, INFIELD_RIGHT,
      N, N, INFIELD_BIG_RIGHT, INFIELD_BIG_RIGHT },
};
#undef N

static s8 Step(s8 now, int by)
{
    int next = now + by;
    return next > 1 ? 1 : next < -1 ? -1 : next;
}

static void BackToNormal(void)
{
    Presets.infield = INFIELD_NORMAL;
    Presets.outfieldDepth = 0;
    Presets.outfieldSide = 0;
}

static void ReadPad(void)
{
    u32 mode = g_d_GameSettings.GameModeSelected;
    if (mode != GAME_TYPE_EXHIBITION_GAME && mode != GAME_TYPE_CHALLENGE)
        return;
    if (g_GameLogic.gameStatus != GAME_STATUS_AT_BAT || g_Stats.replayInd != 0)
        return;

    u32 team = g_GameLogic.teamFielding;
    u32 port = g_GameLogic.teams[team];
    if (port >= NO_PORT || g_GameLogic.teamIsCPU[team])
        return;

    /* Nobody moves once the pitcher has started. The game hurries fielders to their spots then. */
    bool locked = g_Pitcher.pitchTotalTimeCounter > 0;

    /* X does nothing for the fielding side until the ball is hit */
    if ((g_PadInput[port].hold & PAD_BUTTON_X) && !locked)
        BackToNormal();

    int x = g_PadInput[port].substickX;
    int y = g_PadInput[port].substickY;
    int absX = x < 0 ? -x : x;
    int absY = y < 0 ? -y : y;
    int most = absX > absY ? absX : absY;

    if (Presets.stickHeld)
    {
        if (most < FLICK_OFF)
            Presets.stickHeld = false;
        return;
    }
    if (most < FLICK_ON)
        return;
    Presets.stickHeld = true;

    if (locked)
        return;

    bool sideways = absX > absY;
    if (g_PadInput[port].hold & PAD_TRIGGER_Z)
        Presets.infield = s_infieldNext[sideways ? (x < 0 ? 2 : 3) : (y > 0 ? 0 : 1)][Presets.infield];
    else if (sideways)
        Presets.outfieldSide = Step(Presets.outfieldSide, x < 0 ? -1 : 1);
    else
        Presets.outfieldDepth = Step(Presets.outfieldDepth, y > 0 ? 1 : -1);
}

// Runs at the top of fielding_setStartingCoordinates, which the game calls for each fielder: every
// frame of an at-bat, and once when it puts everyone back between plays. Doing it more than once a
// frame changes nothing, because a flick only counts when the stick leaves the middle.
CGECKO(CStickFielderPresets, .address = 0x80697FF0, .state = MSSB_GAME,
       .instruction = "cmpwi 3, 1",
       .notes = "Before the pitch: C-stick moves the outfield (back, in, left,\n"
                "right). Hold Z + C-stick moves the infield (up double play,\n"
                "down in, left/right shift; again for more).\n"
                "Opposite way goes back. X resets, and so does each half inning.");
void CStickFielderPresets(void)
{
    /* Both teams start each half inning from the normal spots */
    u8 halfInning = g_Scores.Inning * 2 + g_Scores.halfInning;
    if (Presets.halfInning != halfInning)
    {
        Presets.halfInning = halfInning;
        BackToNormal();
    }

    ReadPad();

    for (int i = 0; i < 4; i++)
    {
        Spot spot = s_infield[Presets.infield][i];
        InfieldSpots[i][0] = spot;
        InfieldSpots[i][2] = Presets.infield == INFIELD_NORMAL ? s_holdDuringPitch[i] : spot;
    }
    for (int i = 0; i < 3; i++)
        OutfieldSpots[i] = s_outfield[Presets.outfieldDepth + 1][Presets.outfieldSide + 1][i];
}

#undef  CGECKO_GATE_ADDR
#undef  CGECKO_GATE_VALUE
#define CGECKO_GATE_ADDR  0
#define CGECKO_GATE_VALUE 1
