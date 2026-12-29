# No Captains: a draft that starts empty

Used by: `Gecko Codes/Menu/No Captains.c`.

You still pick a captain on the captain screen. That choice sets the team's name, logo and chemistry, but the
character isn't put on the team. Every control in the draft works as usual, and Y empties the whole team. Drafting the
chosen character makes them the captain, as in the stock game.

The game assumes everywhere that slot 0 of `cursorPositions.roster.rosterCharID` holds the captain. The code starts the
slot empty and fixes each place that breaks. `captainSelectedID` is left alone: setting it to "none" would make every
empty slot look like the captain and index the character tables with -1.

## The draft starts empty

`captainSelectScreen_manager` fills slot 0 with `captainSelectedID` and the rest with -1. `0x806527E0` loads the
captain; it now loads -1. Challenge mode skips this code.

## Y

`characterSelectControls` (`0x8064F590`) ignores Y when one character is drafted, taking that one to be the captain, and
otherwise clears slots 1 to 8. It now ignores Y only when nobody is drafted, and clears slots 0 to 8.

`css_updateRosterClearAndZMenu` (`0x806B6734`) then plays the icons' animation. It looks for the captain on the team, plays
the other eight icons backward and the captain's forward, and waits for the captain's to finish. After a full clear
there is no captain to find, and the variable is never set. All nine now play backward, and it waits for icon 0.

The first version of this code avoided that by never starting the animation, which left the old icons on screen.

## B

`characterSelectBPress` (`0x8064BED8`) won't take the captain off the team and doesn't count them as a pick, so with
only the captain drafted, B left for the captain screen. It loads `captainSelectedID` once, at `0x8064BFA8`, for all of
those checks. It now loads -2, which no slot ever holds (-1 is an empty one), so the captain comes off like anyone else
and B leaves only when the team is empty. Challenge mode uses the same function and needs its captain, so there the
stock instruction goes back.

## Backing out of the CPU's team

In a one-player game, B on the CPU's empty team goes back to yours. Three functions look for the CPU's captain with a
variable that is never set if there isn't one. The menu then waits for whichever animation the leftover register
points at, and can stop taking input for good.

| function | with no captain |
| --- | --- |
| `cssAction_case9` | highlights no slot |
| `css_startUnreadyAnim` | hides all nine icons |
| `css_endUnreadyAnim`, and its copy inlined in `css_updateTeamPanels` | doesn't wait for the captain's icon |

These patches are on only while the CPU's team has no captain, and the stock instructions go back when it has one.

## Star moves in the match

Captain star moves cost 1 star for the captain and 2 for anyone else. The match compares roster slots:
`Team_CaptainRosterLoc`, copied from `Static_Stats_Tables.capLocationInOrder`. `setCaptainLocInRoster` (`0x80069854`)
writes that only when it finds the captain, so a team without one kept the slot from the last game, and whoever stood
there got the discount if they had captain moves.

While a team has no captain, the code points the slot at the first player without captain moves. The slot has to stay
0 to 8, because the match also uses it as an index. If all nine have captain moves, slot 0 gets the discount.

## When it patches

menus.rel and game.rel take turns at `0x8063EFC0`. The scene number changes before a REL is unpacked, and unpacking
copies from what it has already written, so a patch that lands in the middle spreads to other code. With the faster
disc this turned characters invisible. The code waits until `0x800030C8`, the game's list of linked modules, points at
the REL, and each patch also checks for the original instruction.

## Known conflict

Duplicate Characters marks slot 0 of each team as taken, for the captain. With no captain, whoever is drafted into
slot 0 can't be drafted again by either team.
