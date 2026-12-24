/*###########################################################
# WallJumpLesson.h -- what the wall jump practice codes share
###########################################################*/
//
// Follows each try, says what went wrong with it, counts the wall jumps, and has the pieces of the
// demonstrations. The codes bring their own text, scripts and hits. See docs/practice_mode.md.

#ifndef WALLJUMPLESSON_H
#define WALLJUMPLESSON_H

#include "Include/Rio/PracticeMode.h"
#include "Include/Rio/ScreenText.h"
#include "Include/mssbTypes.h"

#define LESSONS         4
#define LEFT_FIELD      6
#define RIGHT_FIELD     8
#define CATCHES_NEEDED  3
#define WALL_JUMP_ICON  27   /* the diving lesson's button picture: A, near the ball */
#define WALL_JUMP_ABILITY 2   /* InMemFielder.wallActionAbility, by the decomp's WALL_ACTION_ABILITY enum */

/* The game's rules, from wallJumpInitialization. The press has to come this many frames before the
 * ball is at the wall, with the fielder this close to the spot. */
#define JUMP_LATEST     25
#define JUMP_EARLIEST   49
#define REACH           7.0f
/* Its own numbers for how far in front of the wall it looks, and how high over the fielder's standing
 * catch height a wall jump gets. */
#define FIELDER_ACTION_CONSTANTS ((const float*)0x807B5F30)   /* game.rel's fielderActionConstants */
#define WALL_MARGIN     FIELDER_ACTION_CONSTANTS[10]
#define JUMP_HEIGHT     FIELDER_ACTION_CONSTANTS[9]

#define END_AFTER_CATCH    90   /* frames to enjoy a catch before the next hit */

typedef enum
{
    MISS_NONE, MISS_NO_PRESS, MISS_EARLY, MISS_LATE, MISS_STANDING, MISS_FAR, MISS_SIDE,
    MISS_OFF_LINE, GOOD_TIMING,
} Verdict;

static const char* const s_verdictText[] = {
    "", "Move toward the wall and press A!",
    "{red}Too early!{reset} Frames early: %d",
    "{red}Too late!{reset} Frames late: %d",
    "You {red}stopped!{reset} Keep moving to the wall.",
    "{red}Too far away!{reset} Get closer to the wall.",
    "{red}Too far to the side!{reset} Line up first.",
    "Good timing! {red}Go straight{reset} to the ball.",
    "{blue}Good timing!{reset} Frames ahead: %d",
};

typedef struct { u8 inData, pressed, jumped, verdict; s16 endIn, frames; } Try;
static Try s_try = { 1 };

/* Always reach s_try through this: see WHOLE_ADDRESS. */
static inline Try* CurrentTry(void)
{
    Try* current = &s_try;
    WHOLE_ADDRESS(current);
    return current;
}

/* Would a wall jump pressed `later` frames from now (before now, if negative) get up to the ball?
 * `atWall` is when the ball is at the wall, in frames from now. The game aims for up to 5 frames
 * sooner than that, but no sooner than JUMP_LATEST after the press. */
static bool JumpGetsThere(const CoordAndDist* path, int atWall, int later, float highest)
{
    int frame = atWall - later;
    if (frame < JUMP_LATEST || frame > JUMP_EARLIEST)
        return false;
    for (int back = 0; back < 5 && frame >= JUMP_LATEST; back++)
    {
        if (back != 0 && path[later + frame].pos.y > highest)
        {
            frame++;
            break;
        }
        frame--;
    }
    return path[later + frame].pos.y <= highest;
}

/* What the player's first A press got wrong, by the game's own rules. */
static Verdict JudgePress(const InMemFielder* fielder)
{
    Try* try = CurrentTry();
    const CoordAndDist* path = g_Ball.physicsSubstruct.futureCoordsAndDist;
    float wall = g_Ball.wallAndBallIntersectionDistFromHome - WALL_MARGIN;
    float highest = fielder->hitbox[3] + JUMP_HEIGHT;
    int frames = 0;
    while (frames < 120 && path[frames].dist <= wall)
        frames++;
    /* How far is this from a press that works? */
    for (int off = 0; off <= 120; off++)
    {
        if (JumpGetsThere(path, frames, off, highest))
        {
            try->frames = off;
            if (off != 0)
                return MISS_EARLY;
            try->frames = frames;
            break;
        }
        if (JumpGetsThere(path, frames, -off, highest))
        {
            try->frames = off;
            return MISS_LATE;
        }
    }
    if (PracticePad()->controlStickMagnitude == 0)
        return MISS_STANDING;
    float dx = path[frames].pos.x - fielder->pos.x;
    float dz = path[frames].pos.z - fielder->pos.z;
    float apart = dx * dx + dz * dz;
    if (apart > REACH * REACH)
    {
        /* Split it into how far out from home plate and how far across. */
        float out = dx * path[frames].pos.x + dz * path[frames].pos.z;
        out = out * out / (path[frames].dist * path[frames].dist);
        return apart - out > out ? MISS_SIDE : MISS_FAR;
    }
    return MISS_OFF_LINE;
}

static void ShowVerdict(void)
{
    Try* try = CurrentTry();
    if (try->verdict != MISS_NONE)
        WriteTextEx(320, 330, TEXT_WHITE, TEXT_LARGE, TEXT_CENTER, s_verdictText[try->verdict], try->frames);
}

static void FollowPlay(bool showTiming)
{
    Try* try = CurrentTry();
    if (!g_Practice.hitVariablesSetIndicator || g_Ball.framesSinceHit <= 0)
    {
        /* Between hits. The verdict stays up until the next ball is hit. */
        try->pressed = try->jumped = false;
        try->endIn = 0;
        ShowVerdict();
        return;
    }

    if (try->endIn > 0)
    {
        ShowVerdict();
        if (--try->endIn == 0 && g_Practice.fieldingPlayStatus == PRACTICE_PLAY_PENDING)
            g_Practice.fieldingPlayStatus = PRACTICE_PLAY_ENDED;   /* held on to: no throw to end it */
        return;
    }

    int selected = g_FieldingLogic.selectedFielder;
    if (selected < 0 || selected > 8)
        return;
    InMemFielder* fielder = &g_Fielders[selected];

    if (g_Ball.AtBat_ContactResult == BALL_RESULT_TYPE_IN_AIR)
    {
        if (!try->pressed)
            try->verdict = MISS_NO_PRESS;
        if (fielder->catchAnimation == CATCH_ANIMATION_WALL_JUMP)
        {
            try->jumped = true;
            fielder->bobble = 0;   /* as A is pressed, the game picks a few catches at random to be dropped */
        }
        if (!try->pressed && (PracticePad()->newButtonInput & INPUT_BUTTON_A))
        {
            try->pressed = true;
            try->verdict = JudgePress(fielder);
        }
        return;
    }

    if (g_Ball.AtBat_ContactResult == BALL_RESULT_TYPE_CAUGHT && try->jumped)
    {
        g_Practice.guidedPracticeCounter++;
        try->verdict = showTiming ? GOOD_TIMING : MISS_NONE;
        try->jumped = false;
        try->endIn = END_AFTER_CATCH;
        return;
    }

    if (try->verdict == MISS_OFF_LINE && !try->jumped)
        try->verdict = MISS_FAR;   /* near enough to the spot, but not to the wall */
    PracticeFielding_EndMissedPlay();
    ShowVerdict();
}

/* The demonstrations. Mario is in left or right field, and the ball meets the wall straight out from
 * him, so UP takes him there. `flight` is frames from the bat to the wall. */
#define DEMO_START(title) \
    PS_PANEL_SHOW, PS_TITLE(title), PS_DIAGRAM(7), PS_DIAGRAM_FRAME(WALL_JUMP_ICON), PS_WAIT(50)
#define DEMO_FINISH     PS_PANEL_HIDE, PS_TITLE_CLEAR, PS_DIAGRAM_CLEAR
#define DEMO_PITCH      PS_FIELDING_PRESS(INPUT_BUTTON_A), PS_WAIT(117)
#define DEMO_SWING(...) PS_BATTING_HOLD(INPUT_BUTTON_A, 8), PS_HIT(__VA_ARGS__)
#define DEMO_NEXT_BALL  PS_LET_PLAY_END, PS_WAIT(120), DEMO_PITCH
#define DEMO_PRESS_A    PS_FIELDING_HOLD(INPUT_BUTTON_UP | INPUT_BUTTON_A, 10), PS_WAIT(120)
#define DEMO_MOVE(frames) PS_FIELDING_HOLD(INPUT_BUTTON_UP, (frames) + 1), PS_WAIT(frames)
/* Move for `frames`, stop the play to explain, then press A. */
#define DEMO_JUMP(frames, text) DEMO_MOVE(frames), PS_SAY(text), PS_WAIT_FOR_A_FROZEN, DEMO_PRESS_A

/* Everything a wall jump code does each frame. `labelText` goes beside the goal's icon, and
 * `timingLesson` is the lesson that says how early each catch was pressed, or -1. */
static void WallJumpLessons_Run(PracticeText* texts, int textCount, const s16* const* scripts,
                                const PracticeHit (*hits)[PRACTICE_HITS_PER_LESSON],
                                int labelText, int timingLesson)
{
    WHOLE_ADDRESS(scripts);
    WHOLE_ADDRESS(hits);

    PracticeFielder_Set(LEFT_FIELD, CHAR_ID_MARIO);
    PracticeFielder_Set(RIGHT_FIELD, CHAR_ID_MARIO);
    PracticeFielding_CountYourself();
    PracticeText_Install(texts, textCount);
    for (int level = 0; level < LESSONS; level++)
    {
        PracticeHits_Set(level, hits[level]);
        PracticeScript_Set(PRACTICE_TYPE_FIELDING, level, scripts[level]);
        PracticeGoal_Set(PRACTICE_TYPE_FIELDING, level, CATCHES_NEEDED);
        PracticeGoalRow_Set(PRACTICE_TYPE_FIELDING, level, 0, WALL_JUMP_ICON, labelText);
        for (int row = 1; row < 4; row++)
            PracticeGoalRow_Set(PRACTICE_TYPE_FIELDING, level, row, 0, 0);
    }

    if (g_d_GameSettings.GameModeSelected != GAME_TYPE_PRACTICE)
        return;
    ScreenTextTick();
    if (PracticeLesson_Active(PRACTICE_TYPE_FIELDING, g_Practice.practiceLevel))
    {
        PracticeFielder_SetWallAbility(LEFT_FIELD, WALL_JUMP_ABILITY);
        PracticeFielder_SetWallAbility(RIGHT_FIELD, WALL_JUMP_ABILITY);
    }
    if (PracticeLesson_PlayerTrying(PRACTICE_TYPE_FIELDING, g_Practice.practiceLevel))
        FollowPlay(g_Practice.practiceLevel == timingLesson);
    else
        CurrentTry()->verdict = MISS_NONE;
}

#endif /* WALLJUMPLESSON_H */
