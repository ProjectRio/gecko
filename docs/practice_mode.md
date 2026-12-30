# Changing practice mode's lessons

How a guided lesson works, and how to rewrite one with `Include/Rio/PracticeMode.h`.
`Gecko Codes/Match/Wall Jump Practice.c` is the worked example: it turns all four
Fielding lessons into wall jump lessons: basics, timing, position and hard ones. `Wall Jump Challenge.c` is
the version for experts, with balls that players miss 65%, 75%, 85% and 95% of the time. They share
`Include/Rio/WallJumpLesson.h`, and only one can be on at a time. Everything here was checked on the US disc.

## What a lesson is made of

There are 16 guided lessons: 4 types (pitching, batting, fielding, baserunning) of 4 levels each
(0-3). Each is a set of tables in game.rel, plus strings, so most of a lesson can change without
hooking anything.

| Piece | Change it with | Lives at |
|---|---|---|
| Every string | `PracticeText_Install` | text bank 5, 168 strings |
| The demonstration (Lakitu's pages, the scripted play) | `PracticeScript_Set` | `practice_instructions_*Ptrs` |
| Fielding hits, 10 a lesson, picked at random | `PracticeHits_Set` | `hitVarsForFieldingPractice` 0x807C1108 |
| Successes to finish | `PracticeGoal_Set` | `guidedPracticeThresholds` 0x807C10F4 |
| The goal panel at the side | `PracticeGoalRow_Set` | `practiceGoalHud_entries` 0x807C19B8 |
| Who is in the field | `PracticeFielder_Set` | `constantList` 0x807C10A8 |
| What counts as a success | your own code, below | `fieldingPracticeCheckPlayEnd` 0x806EFE94 |

Call them every frame from a `.state = MSSB_GAME` code. game.rel reloads its tables each time a mode
is entered, so a one-off write is lost. The fielders are shared by all the fielding lessons.

## Text

```c
static PracticeText s_texts[] = {
    PRACTICE_LABEL(0x12, u"Wall Jumps"),
    PRACTICE_SPEECH(0x65, u"Let's go over the {red}wall jump{reset}.\nPress {A} early."),
};
PracticeText_Install(s_texts, LEN(s_texts));
```

- `python tools/practice_text.py` lists every string with its id, in the same `{tag}` form.
  `--find` searches, and `--check "your text"` measures a line against the game's own.
- `PRACTICE_SPEECH` is for Lakitu and the messages before and after an attempt. `PRACTICE_LABEL` is
  for menu names, diagram titles and the goal panel. They use different fonts.
- Up to 4 lines a page. While the button panel is up, keep lines to about 33 characters, or they run
  under it. Without it, about 43.
- For more pages than the lesson has, use ids 0x33-0x36: blank in the game and never shown. Two codes
  that both use them would clash (the wall jump code uses 0x33 and 0x34).

## The demonstration

A list of `PS_...` commands. They run back to back until a wait. This is the core of the wall jump one:

```c
PS_BATTING_HOLD(INPUT_BUTTON_A, 8), PS_HIT(161, 500, 785),    // swing, and where the ball goes
PS_WAIT(144),
PS_SAY(0x34), PS_WAIT_FOR_A_FROZEN,                           // stop the play, explain, wait for A
PS_FIELDING_HOLD(INPUT_BUTTON_UP, 56), PS_WAIT(55),           // the stick, by D-pad bits
PS_FIELDING_HOLD(INPUT_BUTTON_UP | INPUT_BUTTON_A, 10),
```

- Freezing the play at the moment that matters is the best teaching tool here.
- Showing the mistake first works well: the timing lesson presses A too early, then too late, then right.
- Wait about 50 frames between the player's last A and the pitch, or the pitch is lost. For another ball
  in the same demonstration: `PS_LET_PLAY_END, PS_WAIT(120)`, then pitch again (`DEMO_NEXT_BALL`).
- A demonstration plays out the same way each time, so once the timing works it keeps working.
- The game jogs the fielder toward the ball by itself, so showing someone out of position takes a ball
  that is too far to jog to. Pick balls that go straight out from the fielder: the stick only has D-pad directions.
- A missed ball can freeze the game here too (below), and nothing ends the play early for you, so check them.
- At most 256 values. End with `PS_END`.

## Hits

Angles are 4096 to a circle. Vertical 0 is level, horizontal 1024 is dead centre.

```bash
python tools/practice_hits.py --fielder MARIO --position LEFT_FIELD --catch WALL_JUMP
```

This finds hits whose easiest catch is the kind you name (`DIVE`, `JUMP`, `CLAMBER`...) and prints ten
to paste. Wall jumps and clambers are rated by pyrio's `wall_play`, which is fitted to how often people
miss them in real games, and `--difficulty 0.5 0.75 --beginner 0` finds hard ones. In fielding practice left-handed Luigi always hits from the same spot, and the
tool accounts for it: its flights matched the game's to within 0.01 units on 189 hits.

**Some hits freeze the game.** A ball that comes off the top of the practice park's wall can fall in the
gap behind it, and the unmodified game then hangs, from 96 frames after the ball lands. About half of the
wall jump candidates did it in center field, and two in three in the corners. For any lesson with balls that
reach the wall:

1. Call `PracticeFielding_EndMissedPlay()` every frame the player is trying.
2. Miss each ball in the real game with your code on, and see that the next one comes. All 80 of the wall jump
   codes' do. `tools/practice_hits_check.py` finds the balls that are safe even without step 1, for
   demonstrations.

**pyrio's difficulty is kinder than the game** to balls that need a dash. It has the fielder at full speed about
7 frames sooner than even perfect tapping gets there, so many balls it rates above 85% can't be caught at all.
Test hard ones in the game. The challenge's 95% balls are a kind that can: they only just clear the wall,
so the jump works for about 4 frames, but there's time to get there.

## Counting successes

The fielding lessons only count a play once the ball is thrown. To count something else:

1. Stop the game counting with `PracticeFielding_CountYourself()`. It covers all four fielding lessons, so
   a code that replaces only some of them has to count the others too.
2. While `PracticeLesson_PlayerTrying(type, level)`, watch the play and add to
   `g_Practice.guidedPracticeCounter`.
3. Set `g_Practice.fieldingPlayStatus = PRACTICE_PLAY_ENDED` to move on. The next hit follows in about
   7 frames, so wait a moment first.

The game does the rest: the counter on screen, the closing message, the menu and the saved progress.

`ScreenText.h` can say what went wrong after a miss. `FollowPlay` in the wall jump code shows how.

## The wall jump's rules

From `wallJumpInitialization`, and tested in the game with Mario:

- Only Mario, Luigi, Baby Mario, Baby Luigi, Toadette and Bowser Jr. can do it.
- The stick has to be held. Standing still never works.
- A goes down 25 to 49 frames before the ball is at the wall. The jump aims for the ball up to 5 frames before
  the wall and only reaches 6.5 over the standing catch height, so what works depends on the ball: usually
  about 28 to 49, and 26 to 29 for one that only just clears the wall. `JumpGetsThere` works it out.
- The fielder is within 7 units of the spot, and near enough to reach the wall.
- The ball is 2.5 to 6.5 over the fielder's standing catch height when it gets there.
- **Dashing isn't part of it.** Moving is enough. Auto-run stops short of the wall, so the last steps are the
  player's. The harder balls need a dash (tap B) only to get there in time.
- The game drops a few catches at random, picked as A is pressed. The lessons clear that (`bobble`).

## Traps

- **Wall abilities.** Guided practice looks up a fielder's wall jump, clamber or splat by the wrong roster slot,
  so Mario in left field can't wall jump. Call `PracticeFielder_SetWallAbility` every frame of the lesson.
- **Static data.** CGecko (as of 70ae670) gets some static addresses wrong, with no warning, and the code
  then reads or writes somewhere else. Around a loop or a branch GCC may split an address or fold it with
  another, and CGecko can also overwrite its own base register. Reach static tables and variables through
  a pointer passed to `WHOLE_ADDRESS`, as `CurrentTry()` does. If a variable never seems to change, suspect
  this first.
- **Tables and arrays declared as pointers.** The synced headers have `hitVarsForFieldingPractice`,
  `guidedPracticeThresholds` and `g_Controls` as pointers, but the game's are arrays. Take their address
  and cast it, or use this header's helpers (`PracticePad()` for the controller).
