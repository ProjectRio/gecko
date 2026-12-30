/*###########################################################
# PracticeMode.h -- rewrite practice mode's guided lessons
###########################################################*/
//
// Change a lesson's text, demonstration, practice hits, goal and fielders.
// How a lesson fits together, and a worked example: docs/practice_mode.md.
// Call these every frame from a .state = MSSB_GAME code. Each is safe to repeat,
// and has to be: the game reloads its tables whenever practice mode is entered.

#ifndef PRACTICEMODE_H
#define PRACTICEMODE_H

#include "Include/game/UnknownHomes_Game.h"
#include "Include/static/UnknownHomes_Static.h"
#include "Include/game/practice/guided_practice.h"
#include "Include/text/text.h"

/* Puts the whole address of a static variable or table in p, in one place. CGecko (as of 70ae670)
 * silently breaks code that forms one in two steps around a branch, folds it into `table - other`, or
 * reuses its register for a shift or mask. Reach statics that you loop over, or use in several
 * branches, through a pointer passed to this. */
#define WHOLE_ADDRESS(p)          asm("" : "+r"(p))

/* ── Text ───────────────────────────────────────────────────────────────── */
// Write strings as u"..." with tags: {red} {green} {blue} {pink} {gold} {reset}
// for colour, {STICK} {A} {B} {R} for button pictures, \n for a new line.
// tools/practice_text.py lists the game's strings and ids in the same form.
#define PRACTICE_TEXT_BANK        5
#define PRACTICE_TEXT_COUNT       168

typedef struct
{
    u16  id;
    u16  encoded;      /* leave out of the initialiser */
    u16* text;
} PracticeText;

/* Speech from Lakitu and the messages before and after a lesson use the game's
 * second font; menu names, diagram titles and goals use the first. */
#define PRACTICE_SPEECH(id, str)  { (id), 0, (u16*)(u"\u4039" str) }
#define PRACTICE_LABEL(id, str)   { (id), 0, (u16*)(str) }

static u16 PracticeText_Glyph(u16 c)
{
    if (c == ' ')             return 0x4002;
    if (c == '\n')            return 0x4001;
    if (c >= 'a' && c <= 'z') return c - 'a' + 62;
    if (c >= '!' && c <= '[') return c - '!';
    if (c == ']')             return 59;
    if (c == '~')             return 90;
    if (c >= 0x4000)          return c;       /* already a control code */
    return '?' - '!';
}

/* Turns {tag}s and ASCII into the game's glyph codes, in place: it only shrinks. */
static void PracticeText_Encode(u16* text)
{
    static const struct PracticeTag { char name[7]; u8 code; } tagTable[] = {
        { "reset", 0x05 }, { "pink", 0x06 }, { "gold", 0x07 }, { "red", 0x08 },
        { "green", 0x09 }, { "blue", 0x0A }, { "STICK", 0x2D }, { "A", 0x2E },
        { "B", 0x2F }, { "R", 0x32 },
    };
    const struct PracticeTag* tags = tagTable;
    WHOLE_ADDRESS(tags);

    const u16* in = text;
    u16* out = text;
    while (*in != 0)
    {
        if (*in == '{')
        {
            for (int t = 0; t < (int)LEN(tagTable); t++)
            {
                int n = 0;
                while (tags[t].name[n] != 0 && in[1 + n] == (u8)tags[t].name[n])
                    n++;
                if (tags[t].name[n] == 0 && in[1 + n] == '}')
                {
                    *out++ = 0x4000 | tags[t].code;
                    in += n + 2;
                    goto next;
                }
            }
        }
        *out++ = PracticeText_Glyph(*in++);
    next:;
    }
    *out = 0x4000;
}

/* The practice strings are loaded, and it's safe to change them. */
static bool PracticeText_Loaded(void)
{
    if (g_d_GameSettings.GameModeSelected != GAME_TYPE_PRACTICE)
        return false;
    TextBank* bank = screenTextArray.textBanks[PRACTICE_TEXT_BANK];
    return (u32)bank >= 0x80000000 && (u32)bank < 0x81800000
        && bank->count == PRACTICE_TEXT_COUNT
        && (u32)bank->strings[0] >= 0x80000000;   /* offsets until the game relocates them */
}

/* `texts` must be a plain static table (not const). */
static void PracticeText_Install(PracticeText* texts, int count)
{
    if (!PracticeText_Loaded())
        return;
    TextBank* bank = screenTextArray.textBanks[PRACTICE_TEXT_BANK];
    WHOLE_ADDRESS(texts);
    for (int i = 0; i < count; i++)
    {
        if (!texts[i].encoded)
        {
            PracticeText_Encode(texts[i].text);
            texts[i].encoded = 1;
        }
        bank->strings[texts[i].id] = texts[i].text;
    }
}

/* ── Demonstration script ───────────────────────────────────────────────── */
// A lesson's demonstration is a list of these, at most 256 s16 in all. Commands run
// back to back until a WAIT or a freeze. Frames are 60ths of a second.
#define PS_WAIT(frames)           0x0100, (s16)(0x8000 | (frames))
#define PS_FREEZE(frames)         0x0200, (s16)(0x8000 | (frames))
#define PS_WAIT_FOR_A_FROZEN      0x0300   /* the game stops until the player presses A */
#define PS_WAIT_FOR_A             0x0400   /* ...play carries on behind the text */
#define PS_BATTING_PRESS(b)       0x1100, (s16)(b)
#define PS_BATTING_HOLD(b, n)     0x1200, (s16)(b), (s16)(0x8000 | (n))
#define PS_FIELDING_PRESS(b)      0x1300, (s16)(b)
#define PS_FIELDING_HOLD(b, n)    0x1400, (s16)(b), (s16)(0x8000 | (n))   /* D-pad bits tilt the stick */
#define PS_RUNNER_DASH_ON         0x1500
#define PS_RUNNER_DASH_OFF        0x1600
#define PS_FIELDER_DASH_ON        0x1700
#define PS_FIELDER_DASH_OFF       0x1800
#define PS_SAY(text)              0x2100, (s16)(0xB000 | (text))
#define PS_TITLE(text)            0x2200, (s16)(0xB000 | (text))
#define PS_TITLE_CLEAR            0x2300
#define PS_LET_PLAY_END           0x3100
#define PS_HIT(...)               0x3200, __VA_ARGS__   /* power, vertical, horizontal: see PracticeHit */
#define PS_DIAGRAM_CLEAR          0x4100
#define PS_DIAGRAM(element)       (s16)(0x4200 | (element))
#define PS_DIAGRAM_FRAME(frame)   (s16)(0x4300 | (frame))
#define PS_PANEL_HIDE             0x4800
#define PS_PANEL_SHOW             0x4900
#define PS_CAMERA(view)           (s16)(0x5100 | (view))
#define PS_CAMERA_END             0x5200
#define PS_END                    0x7F00

static void PracticeScript_Set(int practiceType, int level, const s16* script)
{
    if (practiceType == PRACTICE_TYPE_PITCHING)
        practice_instructions_pitchingPtrs[level] = (void*)script;
    else if (practiceType == PRACTICE_TYPE_BATTING)
        practice_instructions_battingPtrs[level] = (void*)script;
    else if (practiceType == PRACTICE_TYPE_FIELDING)
        practice_instructions_fieldingPtrs[level] = (void*)script;
}

/* ── Fielding hits, goal and fielders ───────────────────────────────────── */
// Each fielding lesson picks one of 10 hits at random. Angles are 4096 to a circle:
// vertical 0 is level, 1024 straight up; horizontal 1024 is dead centre, less is
// toward right field, more toward left. tools/practice_hits.py finds hits.
#define PRACTICE_HITS_PER_LESSON  10

typedef struct { s16 power, vertical, horizontal; } PracticeHit;

static void PracticeHits_Set(int fieldingLevel, const PracticeHit* hits)
{
    PracticeHit* table = (PracticeHit*)&hitVarsForFieldingPractice + fieldingLevel * PRACTICE_HITS_PER_LESSON;
    WHOLE_ADDRESS(hits);
    for (int i = 0; i < PRACTICE_HITS_PER_LESSON; i++)
        table[i] = hits[i];
}

/* How many successes complete a lesson (the text says it too, so change both). */
static inline void PracticeGoal_Set(int practiceType, int level, int successes)
{
    ((u8*)&guidedPracticeThresholds)[practiceType * 4 + level] = successes;
}

/* A row of the goal shown on screen while the player tries: an icon and the label beside it.
 * row is 0-3, and icon 0 leaves the row out. The game's own are in practiceGoalHud_entries. */
#define PRACTICE_GOAL_ROWS_ADDR   0x807C19B8
static inline void PracticeGoalRow_Set(int practiceType, int level, int row, int icon, int text)
{
    s16* entry = (s16*)PRACTICE_GOAL_ROWS_ADDR + ((practiceType * 4 + level) * 4 + row) * 2;
    entry[0] = icon;
    entry[1] = text;
}

/* One fielder, in every fielding lesson. position is g_Fielders' order: 0 pitcher, 1 catcher,
 * 2 1B, 3 2B, 4 3B, 5 SS, 6 LF, 7 CF, 8 RF. Takes effect when practice mode next loads. */
#define PRACTICE_LINEUP_ADDR      0x807C10A8
#define PRACTICE_LINEUP_FIELDERS  9
static inline void PracticeFielder_Set(int position, int charID)
{
    ((u8*)PRACTICE_LINEUP_ADDR)[PRACTICE_LINEUP_FIELDERS + position] = charID;
}

/* Gives a fielder their wall jump, clamber or splat (mssb-dtk's WALL_ACTION_ABILITY: 2 is the wall jump). Guided practice looks up
 * abilities by the wrong roster slot, so a wall jumper in left field can't wall jump. Call it every
 * frame during the lesson: the game sets fielders up again as it goes. */
static inline void PracticeFielder_SetWallAbility(int position, int ability)
{
    g_Fielders[position].wallActionAbility = ability;
}

/* ── Where the player is in a lesson ────────────────────────────────────── */
/* This lesson is on, whether Lakitu is demonstrating or the player is trying. */
static bool PracticeLesson_Active(int practiceType, int level)
{
    return g_d_GameSettings.GameModeSelected == GAME_TYPE_PRACTICE
        && g_GameLogic.secondaryGameMode == SECONDARY_GAME_MODE_PRACTICE_PITCHING + practiceType
        && g_Practice.practiceType_2 == practiceType
        && g_Practice.practiceLevel == level;
}

/* The player has control: the demonstration is over and the goal isn't reached yet. */
static bool PracticeLesson_PlayerTrying(int practiceType, int level)
{
    return PracticeLesson_Active(practiceType, level)
        && g_Practice.instructionNumber < 0
        && !g_Practice.guidedPracticeCompletionRelated;
}

/* The player's controller. (The synced g_Controls is declared as a pointer, but the game's is
 * an array, so g_Controls[port] reads the wrong memory.) */
static inline InputStruct* PracticePad(void)
{
    return (InputStruct*)&g_Controls + g_Practice.homeAway;
}

/* Fielding lessons: how the current play stands (g_Practice.fieldingPlayStatus). */
#define PRACTICE_PLAY_PENDING     0
#define PRACTICE_PLAY_ENDED       1
#define PRACTICE_PLAY_TIMED_OUT   2

/* Stops the game counting successes in all four fielding lessons, so your code can (and must). Every lesson
 * then ends a play the way the fourth does: on a throw, or 120 frames after the ball lands. */
static void PracticeFielding_CountYourself(void)
{
    /* fieldingPracticeCheckPlayEnd: send every level to the fourth's branch... */
    PatchInstruction_Conditional(0x806EFEF4, 0x40820044, 0x48000164);
    /* ...where `cmplwi r4, FIELDER_ACTION_DIVE` now never matches */
    PatchInstruction_Conditional(0x806F008C, 0x28040002, 0x280400FF);
}

/* Ends a missed ball's play 45 frames after it lands, not the game's 120. Call it every frame the
 * player is trying in a lesson that hits balls to the wall: one that bounces off the top of the
 * practice park's wall can fall in the gap behind it, and from 96 frames after it lands that
 * freezes the game, with or without mods. */
#define PRACTICE_END_AFTER_LANDING 45
static void PracticeFielding_EndMissedPlay(void)
{
    if (g_Ball.AtBat_ContactResult == BALL_RESULT_TYPE_LANDED
        && g_Ball.framesSinceBallHitGroundOrWasCaught >= PRACTICE_END_AFTER_LANDING
        && g_Practice.fieldingPlayStatus == PRACTICE_PLAY_PENDING)
        g_Practice.fieldingPlayStatus = PRACTICE_PLAY_TIMED_OUT;
}

#endif /* PRACTICEMODE_H */
