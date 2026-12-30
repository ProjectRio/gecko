/*###########################################################
# Wall Jump Practice
###########################################################*/
// Author: Nuche
//
// Practice > Fielding's four lessons teach wall jumps: the basics, the timing, where to be, and
// harder balls. Wall Jump Challenge.c is the version for experts. The wall jump's rules, how the hits
// were picked and how to make another lesson: docs/practice_mode.md.

#include "Include/Rio/WallJumpLesson.h"

enum { LESSON_BASICS, LESSON_TIMING, LESSON_POSITION, LESSON_HARD };

/* Text ids: the fielding lessons' own, plus 0x33 and 0x34, which the game leaves blank and unused. */
enum
{
    TEXT_MENU = 0x0F,   /* and the next three */
    TEXT_INTRO = 0x58, TEXT_WHO, TEXT_WAIT, TEXT_SPOT, TEXT_PRESS, TEXT_RECAP = 0x33,
    TEXT_TIMING = 0x5D, TEXT_EARLY, TEXT_LATE, TEXT_ON_TIME,
    TEXT_POSITION = 0x61, TEXT_FAR, TEXT_NEAR, TEXT_SIDES,
    TEXT_HARD = 0x65, TEXT_GO, TEXT_HARD_PRESS = 0x34,
    TEXT_PRACTICE = 0x67, TEXT_TITLE = 0x87,
    TEXT_GOALS = 0xA0,  /* each lesson's goal, then its closing message */
};

static PracticeText s_texts[] = {
    PRACTICE_LABEL(TEXT_MENU + LESSON_BASICS, u"Wall Jumps"),
    PRACTICE_LABEL(TEXT_MENU + LESSON_TIMING, u"Jump Timing"),
    PRACTICE_LABEL(TEXT_MENU + LESSON_POSITION, u"Jump Position"),
    PRACTICE_LABEL(TEXT_MENU + LESSON_HARD, u"Hard Wall Jumps"),
    PRACTICE_LABEL(TEXT_TITLE, u"Wall jump"),
    PRACTICE_SPEECH(TEXT_PRACTICE, u"Let's practice."),

    PRACTICE_SPEECH(TEXT_INTRO,
        u"Let's go over the {red}wall jump{reset}. It gets\n"
        u"balls that are {blue}too high to catch{reset}\n"
        u"at the wall."),
    PRACTICE_SPEECH(TEXT_WHO,
        u"Only {red}Mario{reset}, {red}Luigi{reset}, {red}Baby Mario{reset},\n"
        u"{red}Baby Luigi{reset}, {red}Toadette{reset} and {red}Bowser Jr.{reset}\n"
        u"can wall jump."),
    PRACTICE_SPEECH(TEXT_WAIT,
        u"First, get to where the ball will\n"
        u"{blue}meet the wall{reset}. Wait a few steps\n"
        u"in front of it."),
    PRACTICE_SPEECH(TEXT_SPOT,
        u"As the ball comes down, {blue}move toward\n"
        u"the wall{reset} with {STICK}. Standing still\n"
        u"never works, but {red}no need to dash{reset}!"),
    PRACTICE_SPEECH(TEXT_PRESS,
        u"Keep moving and press {A} about\n"
        u"{red}half a second before{reset} the ball\n"
        u"reaches the wall. Now!"),
    PRACTICE_SPEECH(TEXT_RECAP,
        u"{blue}Close to the wall{reset}, {blue}moving toward it{reset},\n"
        u"and {A} {blue}a little early{reset}. That's all\n"
        u"there is to it!"),
    PRACTICE_SPEECH(TEXT_GOALS + 0, u"Catch the ball {red}3 times{reset} with {red}wall jumps{reset}."),
    PRACTICE_SPEECH(TEXT_GOALS + 1,
        u"In games, put a wall jumper in the\n"
        u"{blue}outfield{reset}. {red}Move{reset} to the wall, press {A}\n"
        u"{blue}early{reset}, and take away home runs!"),

    PRACTICE_SPEECH(TEXT_TIMING,
        u"This time, let's look at {red}when{reset} to\n"
        u"press {A}. Here's what goes wrong\n"
        u"if you're too early or too late."),
    PRACTICE_SPEECH(TEXT_EARLY,
        u"The ball is still {blue}far from the\n"
        u"wall{reset}. Pressing {A} now is {red}too early{reset},\n"
        u"and Mario won't wall jump."),
    PRACTICE_SPEECH(TEXT_LATE,
        u"The ball is {blue}nearly at the wall{reset}.\n"
        u"Pressing {A} now is {red}too late{reset}. The\n"
        u"jump needs time to get up there."),
    PRACTICE_SPEECH(TEXT_ON_TIME,
        u"{red}Right about here!{reset} The ball is\n"
        u"{blue}half a second{reset} from the wall.\n"
        u"Remember how this looks."),
    PRACTICE_SPEECH(TEXT_GOALS + 2,
        u"Make {red}3 wall jumps{reset}. After each try\n"
        u"you'll see how good your {blue}timing{reset} was."),
    PRACTICE_SPEECH(TEXT_GOALS + 3,
        u"Good timing! If you keep missing in\n"
        u"games, you're probably pressing {A}\n"
        u"{red}too late{reset}. Try it sooner."),

    PRACTICE_SPEECH(TEXT_POSITION,
        u"Good timing isn't enough. You also\n"
        u"have to be {red}close to the spot{reset} where\n"
        u"the ball crosses the wall."),
    PRACTICE_SPEECH(TEXT_FAR,
        u"The timing is right, but Mario is\n"
        u"{red}too far away{reset}. He's still on his\n"
        u"way, so {A} won't wall jump."),
    PRACTICE_SPEECH(TEXT_NEAR,
        u"This time he's {blue}already there{reset}: a\n"
        u"{blue}step or two{reset} from the wall, right\n"
        u"in front of the ball. Now {A}!"),
    PRACTICE_SPEECH(TEXT_SIDES,
        u"These balls go to {blue}either side{reset} of\n"
        u"Mario. {red}Line up{reset} with the ball, then\n"
        u"move to where it meets the wall."),
    PRACTICE_SPEECH(TEXT_GOALS + 4,
        u"Make {red}3 wall jumps{reset} on balls to either\n"
        u"{blue}side{reset} of Mario. Get close to the spot!"),
    PRACTICE_SPEECH(TEXT_GOALS + 5,
        u"Well done! {blue}Line up first{reset}, then move\n"
        u"to the wall. You'll be in the right\n"
        u"place every time."),

    PRACTICE_SPEECH(TEXT_HARD,
        u"These are {red}fast line drives{reset}. Players\n"
        u"miss them more than {blue}half the time{reset}\n"
        u"in real games."),
    PRACTICE_SPEECH(TEXT_GO,
        u"The wall is far, so go right away and\n"
        u"{red}tap {B} repeatedly{reset} to {blue}dash{reset}. It just\n"
        u"gets you there {blue}in time{reset} to jump."),
    PRACTICE_SPEECH(TEXT_HARD_PRESS,
        u"The timing is {blue}the same{reset}, but it\n"
        u"comes up fast. Press {A} {red}now{reset}!"),
    PRACTICE_SPEECH(TEXT_GOALS + 6, u"Catch {red}3 hard ones{reset} with {red}wall jumps{reset}."),
    PRACTICE_SPEECH(TEXT_GOALS + 7,
        u"Amazing! If you can catch {red}those{reset},\n"
        u"no ball at the wall is safe\n"
        u"from you!"),
};

/* The demonstrations. FLIGHT is when the ball reaches the wall, in frames after the bat meets it;
 * the presses are in frames before that. TRAVEL is from setting off to a good press. */
#define DEMO_HIT        161, 500,  785   /* right field */
#define DEMO_FLIGHT     237
#define DEMO_PRESS      38
#define DEMO_TRAVEL     55
#define DEMO_EARLY      75
#define DEMO_LATE       16
#define DEMO_SHORT_MOVE 8      /* in the "too far" one, after the game has jogged him part of the way */

#define HARD_HIT        168, 475, 1220   /* left field */
#define HARD_FLIGHT     237
#define HARD_PRESS      32
#define HARD_START      20     /* frames before the fielder sets off */

#define DEMO_BALL(move, press, text) \
    DEMO_SWING(DEMO_HIT), PS_WAIT(DEMO_FLIGHT - (press) - (move)), DEMO_JUMP(move, text)

static const s16 s_basics[] = {
    PS_SAY(TEXT_INTRO), PS_WAIT(30), PS_WAIT_FOR_A,
    PS_SAY(TEXT_WHO), PS_WAIT_FOR_A,
    PS_SAY(TEXT_WAIT), DEMO_START(TEXT_TITLE), DEMO_PITCH,
    DEMO_SWING(DEMO_HIT), PS_WAIT(DEMO_FLIGHT - DEMO_PRESS - DEMO_TRAVEL),
    PS_SAY(TEXT_SPOT), PS_WAIT_FOR_A_FROZEN,
    DEMO_JUMP(DEMO_TRAVEL, TEXT_PRESS),
    PS_SAY(TEXT_RECAP), PS_WAIT_FOR_A,
    DEMO_FINISH, PS_SAY(TEXT_PRACTICE), PS_END,
};

static const s16 s_timing[] = {
    PS_SAY(TEXT_TIMING), PS_WAIT(30), PS_WAIT_FOR_A,
    DEMO_START(TEXT_TITLE), DEMO_PITCH,
    DEMO_BALL(DEMO_TRAVEL + DEMO_PRESS - DEMO_EARLY, DEMO_EARLY, TEXT_EARLY), DEMO_NEXT_BALL,
    DEMO_BALL(DEMO_TRAVEL + DEMO_PRESS - DEMO_LATE, DEMO_LATE, TEXT_LATE), DEMO_NEXT_BALL,
    DEMO_BALL(DEMO_TRAVEL, DEMO_PRESS, TEXT_ON_TIME),
    DEMO_FINISH, PS_SAY(TEXT_PRACTICE), PS_END,
};

static const s16 s_position[] = {
    PS_SAY(TEXT_POSITION), PS_WAIT(30), PS_WAIT_FOR_A,
    DEMO_START(TEXT_TITLE), DEMO_PITCH,
    DEMO_SWING(HARD_HIT), PS_WAIT(HARD_FLIGHT - DEMO_PRESS - DEMO_SHORT_MOVE),
    DEMO_JUMP(DEMO_SHORT_MOVE, TEXT_FAR),
    DEMO_NEXT_BALL,
    DEMO_BALL(DEMO_TRAVEL, DEMO_PRESS, TEXT_NEAR),
    PS_SAY(TEXT_SIDES), PS_WAIT_FOR_A,
    DEMO_FINISH, PS_SAY(TEXT_PRACTICE), PS_END,
};

static const s16 s_hard[] = {
    PS_SAY(TEXT_HARD), PS_WAIT(30), PS_WAIT_FOR_A,
    DEMO_START(TEXT_TITLE), DEMO_PITCH,
    DEMO_SWING(HARD_HIT), PS_WAIT(HARD_START),
    PS_SAY(TEXT_GO), PS_WAIT_FOR_A_FROZEN,
    PS_FIELDER_DASH_ON, DEMO_JUMP(HARD_FLIGHT - HARD_PRESS - HARD_START, TEXT_HARD_PRESS),
    PS_FIELDER_DASH_OFF,
    DEMO_FINISH, PS_SAY(TEXT_PRACTICE), PS_END,
};

/* From tools/practice_hits.py, for MARIO in LEFT_FIELD and then RIGHT_FIELD. Each is out of reach
 * without a wall jump. The first three lessons' are missed 28-37% of the time in real games and don't
 * need a dash; the hard ones 50-71%, and do. The timing lesson's go from quick to slow, and the
 * position lesson's to both sides of Mario. All were caught in the game, and none freezes it when
 * missed: see PracticeFielding_EndMissedPlay. */
static const PracticeHit s_hits[LESSONS][PRACTICE_HITS_PER_LESSON] = {
    [LESSON_BASICS] = {
        { 162, 435, 1330 }, { 165, 515, 1330 }, { 168, 525, 1320 }, { 170, 510, 1285 }, { 170, 515, 1275 },
        { 157, 470,  690 }, { 158, 425,  760 }, { 160, 435,  740 }, { 160, 520,  720 }, { 161, 500,  785 },
    },
    [LESSON_TIMING] = {
        { 161, 440, 1355 }, { 168, 490, 1295 }, { 168, 570, 1375 }, { 171, 525, 1270 }, { 173, 570, 1315 },
        { 157, 440,  710 }, { 161, 480,  755 }, { 163, 515,  790 }, { 168, 585,  710 }, { 175, 605,  800 },
    },
    [LESSON_POSITION] = {
        { 161, 430, 1350 }, { 162, 500, 1375 }, { 163, 515, 1360 }, { 166, 550, 1370 }, { 179, 580, 1245 },
        { 157, 455,  680 }, { 161, 520,  670 }, { 166, 580,  640 }, { 168, 555,  815 }, { 174, 595,  810 },
    },
    [LESSON_HARD] = {
        { 160, 365, 1400 }, { 167, 355, 1330 }, { 167, 410, 1270 }, { 169, 435, 1250 }, { 170, 480, 1225 },
        { 156, 420,  620 }, { 158, 360,  640 }, { 162, 335,  750 }, { 163, 440,  805 }, { 169, 290,  700 },
    },
};

CGECKO(WallJumpPractice, .state = MSSB_GAME,
       .notes = "Practice Mode: the four Fielding lessons teach wall jumps instead:\n"
                "the basics, timing, positioning, and hard ones.\n"
                "Mario plays left and right field in them.\n"
                "Use this or Wall Jump Challenge, not both.");
void WallJumpPractice(void)
{
    static const s16* const scripts[LESSONS] = { s_basics, s_timing, s_position, s_hard };
    WallJumpLessons_Run(s_texts, LEN(s_texts), scripts, s_hits, TEXT_TITLE, LESSON_TIMING);
}
