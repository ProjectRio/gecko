/*###########################################################
# Wall Jump Challenge
###########################################################*/
// Author: Nuche
//
// Practice > Fielding's four lessons are wall jumps that get harder: ones that players miss 65%, 75%,
// 85% and 95% of the time in real games. Wall Jump Practice.c is the version that teaches them.
// docs/practice_mode.md says how the hits were picked.

#include "Include/Rio/WallJumpLesson.h"

enum { LESSON_65, LESSON_75, LESSON_85, LESSON_95 };

/* Text ids: some of the fielding lessons' own. */
enum
{
    TEXT_MENU = 0x0F,   /* and the next three */
    TEXT_INTRO = 0x58,  /* and the next three */
    TEXT_GO = 0x5D, TEXT_PRESS, TEXT_WATCH,
    TEXT_PRACTICE = 0x67, TEXT_TITLE = 0x87,
    TEXT_GOALS = 0xA0,  /* each lesson's goal, then its closing message */
};

static PracticeText s_texts[] = {
    PRACTICE_LABEL(TEXT_MENU + LESSON_65, u"Wall Jumps: 65%"),
    PRACTICE_LABEL(TEXT_MENU + LESSON_75, u"Wall Jumps: 75%"),
    PRACTICE_LABEL(TEXT_MENU + LESSON_85, u"Wall Jumps: 85%"),
    PRACTICE_LABEL(TEXT_MENU + LESSON_95, u"Wall Jumps: 95%"),
    PRACTICE_LABEL(TEXT_TITLE, u"Wall jump"),
    PRACTICE_SPEECH(TEXT_PRACTICE, u"Let's practice."),

    PRACTICE_SPEECH(TEXT_INTRO + LESSON_65,
        u"Welcome to the {red}wall jump challenge{reset}!\n"
        u"In real games, players miss balls\n"
        u"like these {blue}65%{reset} of the time."),
    PRACTICE_SPEECH(TEXT_INTRO + LESSON_75,
        u"Players miss balls like these {blue}75%{reset}\n"
        u"of the time. Leave {red}any later{reset} and\n"
        u"you won't make it."),
    PRACTICE_SPEECH(TEXT_INTRO + LESSON_85,
        u"Players miss balls like these {blue}85%{reset}\n"
        u"of the time. Take the {red}straightest\n"
        u"path{reset} to the wall."),
    PRACTICE_SPEECH(TEXT_INTRO + LESSON_95,
        u"Players miss balls like these {blue}95%{reset}\n"
        u"of the time. They only just clear the\n"
        u"wall: you get about {red}4 frames{reset} to press {A}."),
    PRACTICE_SPEECH(TEXT_GO,
        u"Go right away and {red}tap {B} fast{reset} to\n"
        u"dash. It isn't part of the wall jump.\n"
        u"It just gets you there {blue}in time{reset}."),
    PRACTICE_SPEECH(TEXT_PRESS,
        u"The jump itself is {blue}the same as ever{reset}.\n"
        u"Move toward the wall and press {A}\n"
        u"{red}half a second early{reset}. Now!"),
    PRACTICE_SPEECH(TEXT_WATCH, u"It {red}can{reset} be done. Watch closely!"),

    PRACTICE_SPEECH(TEXT_GOALS + 0, u"Make {red}3 wall jumps{reset}. Difficulty: {blue}65%{reset}"),
    PRACTICE_SPEECH(TEXT_GOALS + 1, u"Nice! You're already ahead of\nmost players. Next up: {red}75%{reset}!"),
    PRACTICE_SPEECH(TEXT_GOALS + 2, u"Make {red}3 wall jumps{reset}. Difficulty: {blue}75%{reset}"),
    PRACTICE_SPEECH(TEXT_GOALS + 3, u"Great work! Not many players\ncan do that. Next up: {red}85%{reset}!"),
    PRACTICE_SPEECH(TEXT_GOALS + 4, u"Make {red}3 wall jumps{reset}. Difficulty: {blue}85%{reset}"),
    PRACTICE_SPEECH(TEXT_GOALS + 5, u"Incredible! There's only one\nlevel left: {red}95%{reset}. Good luck!"),
    PRACTICE_SPEECH(TEXT_GOALS + 6, u"Make {red}3 wall jumps{reset}. Difficulty: {blue}95%{reset}"),
    PRACTICE_SPEECH(TEXT_GOALS + 7,
        u"Unbelievable! You've mastered the\n"
        u"{red}wall jump{reset}. No home run is safe\n"
        u"from you!"),
};

/* The demonstrations: one ball of each difficulty. FLIGHT is when it reaches the
 * wall, in frames after the bat meets it, and PRESS is how long before that Mario jumps. */
#define HIT_65          161, 365,  780
#define FLIGHT_65       183
#define PRESS_65        33
#define HIT_75          167, 430, 1230
#define FLIGHT_75       217
#define PRESS_75        30
#define HIT_85          163, 350,  780
#define FLIGHT_85       176
#define PRESS_85        28
#define HIT_95          163, 375,  780
#define FLIGHT_95       183
#define PRESS_95        28
#define DEMO_SETS_OFF   20     /* frames after the bat meets the ball */

/* Say how hard they are, then show one being caught without stopping. */
#define WATCH_ONE(level, flight, press, ...) { \
    PS_SAY(TEXT_INTRO + (level)), PS_WAIT(30), PS_WAIT_FOR_A, \
    PS_SAY(TEXT_WATCH), DEMO_START(TEXT_TITLE), DEMO_PITCH, \
    DEMO_SWING(__VA_ARGS__), PS_WAIT(DEMO_SETS_OFF), PS_FIELDER_DASH_ON, \
    DEMO_MOVE((flight) - (press) - DEMO_SETS_OFF), DEMO_PRESS_A, PS_FIELDER_DASH_OFF, \
    DEMO_FINISH, PS_SAY(TEXT_PRACTICE), PS_END }

static const s16 s_65[] = {
    PS_SAY(TEXT_INTRO + LESSON_65), PS_WAIT(30), PS_WAIT_FOR_A,
    DEMO_START(TEXT_TITLE), DEMO_PITCH,
    DEMO_SWING(HIT_65), PS_WAIT(DEMO_SETS_OFF),
    PS_SAY(TEXT_GO), PS_WAIT_FOR_A_FROZEN,
    PS_FIELDER_DASH_ON, DEMO_JUMP(FLIGHT_65 - PRESS_65 - DEMO_SETS_OFF, TEXT_PRESS),
    PS_FIELDER_DASH_OFF,
    DEMO_FINISH, PS_SAY(TEXT_PRACTICE), PS_END,
};
static const s16 s_75[] = WATCH_ONE(LESSON_75, FLIGHT_75, PRESS_75, HIT_75);
static const s16 s_85[] = WATCH_ONE(LESSON_85, FLIGHT_85, PRESS_85, HIT_85);
static const s16 s_95[] = WATCH_ONE(LESSON_95, FLIGHT_95, PRESS_95, HIT_95);

/* From tools/practice_hits.py, for MARIO in LEFT_FIELD and then RIGHT_FIELD, rated within 2% of each
 * lesson's name. All need a dash, and all were caught in the game with 10 to 12 taps of B a second,
 * setting off as soon as the game allows (50 frames after the hit). That leaves about 8 frames to press
 * A in the first lesson, 6 in the second and 4 in the last two. The third's are short because Mario
 * only just gets there; the last's because the ball is so high that only a late press, 26 to 29 frames
 * before the wall, meets it. */
static const PracticeHit s_hits[LESSONS][PRACTICE_HITS_PER_LESSON] = {
    [LESSON_65] = {
        { 158, 420, 1415 }, { 162, 375, 1390 }, { 166, 345, 1370 }, { 167, 395, 1275 }, { 167, 435, 1235 },
        { 157, 380,  630 }, { 161, 365,  780 }, { 165, 335,  750 }, { 166, 330,  665 }, { 167, 295,  700 },
    },
    [LESSON_75] = {
        { 158, 395, 1415 }, { 162, 365, 1400 }, { 165, 325, 1370 }, { 167, 430, 1230 }, { 168, 380, 1280 },
        { 159, 350,  635 }, { 163, 345,  770 }, { 165, 335,  650 }, { 169, 285,  690 }, { 169, 315,  725 },
    },
    [LESSON_85] = {
        { 162, 345, 1400 }, { 167, 400, 1250 }, { 168, 350, 1300 }, { 169, 320, 1340 }, { 169, 335, 1370 },
        { 163, 350,  780 }, { 167, 295,  740 }, { 168, 275,  680 }, { 169, 320,  740 }, { 172, 285,  700 },
    },
    [LESSON_95] = {
        { 162, 380, 1400 }, { 166, 315, 1370 }, { 167, 335, 1320 }, { 168, 445, 1225 }, { 169, 375, 1290 },
        { 159, 390,  625 }, { 164, 360,  775 }, { 165, 325,  655 }, { 169, 310,  740 }, { 171, 290,  680 },
    },
};

CGECKO(WallJumpChallenge, .state = MSSB_GAME,
       .notes = "Practice Mode: the four Fielding lessons are wall jumps for experts:\n"
                "ones players miss 65%, 75%, 85% and 95% of the time.\n"
                "Mario plays left and right field in them.\n"
                "Use this or Wall Jump Practice, not both.");
void WallJumpChallenge(void)
{
    static const s16* const scripts[LESSONS] = { s_65, s_75, s_85, s_95 };
    WallJumpLessons_Run(s_texts, LEN(s_texts), scripts, s_hits, TEXT_TITLE, -1);
}
