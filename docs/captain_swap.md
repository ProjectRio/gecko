# Captain Swap

Used by: `Gecko Codes/Rio Built-in/Captain Swap.c` (hook at `0x8064F67C`,
menus.rel, `MSSB_MENU`).

## Hook site

`characterSelectControls` (decomp `src/menus/text_0323C.c`, menus.rel .text
`0x104FC`) reads the acting team's pad state and does

```c
if ((newInput & 0x1000) != 0) goto TAIL;   // Start pressed
```

The `bne` of that test is the instruction at `0x8064F67C`. The code replaces
it and never re-issues it: when Start is not held nothing happens (the branch
would not have been taken), and when it is held the swap runs in place of the
game's own Start handling at the branch target, so Start on the team-select
screen swaps captains instead of doing what the stock game did. At the site
r30 holds `newInput`, r27 the acting team (0/1), and r0/cr0 are rewritten by
the very next instruction, so a C body is safe.

menus.rel loads at `0x8063EFC0` (module .text at `0x8063F094`), the same slot
as game.rel; this was confirmed by matching the overwritten instruction of
every menus.rel hook in this folder.

## menus.rel state the code edits

Not yet typed in the decomp (`lbl_2_bss_F468` / `menuCursors`):

| address                | meaning                                              |
| ---------------------- | ---------------------------------------------------- |
| `0x80750C48 + 4*team`  | s32 cursor position on the character grid (0..8 = a roster slot) |
| `0x80750C89 + team`    | byte, cursor is on the bottom half of the screen     |
| `0x80750C8D + team`    | byte, a player profile is being shown                |
| `0x803530EC`           | the team-select scene node, first argument of `teamSelectionSetChemStars` (Static_Stats_Tables + 0x474C) |

The captain background is `textureOverride[1]` (record offset 0xAE) of the UI
records behind handles 0x89 (team 0) and 0x8A (team 1) of the team-select
scene. The word at `0x803530EC` is that scene's node, so
`MS_Record(scene, 0x89 + team)` finds the record, as the game does.

Don't address these records by pool index. They are usually 176 and 177 of
`menuGraphicsStructures`, but records are handed out first-free, so anything
still holding some when the scene is built moves them. Boot To Main Menu's
memory card dialog does that for about a second after the menu appears: enter
Exhibition in that time and the backgrounds are 9 records higher.

Everything else is typed: `cursorPositions.roster` (`rosterCharID`,
`positionSwapMapping`, `chemWCaptain`), `Static_Stats_Tables.captainSelectedID`,
`Static_Stats_Tables.characterStats[cap].chemistry`, `captainIDMappings`
(the 12 allowed captains at `0x80108ED0`).

## Ticker text

The hook runs every frame of the team select screen, so it also changes the
text that scrolls along the bottom to say that Start swaps captains. The
strings are in the menu text bank (`screenTextArray.textBanks[0]`), in two
copies: 245-251, and 437-445 once a superstar is unlocked.

The new line replaces the sentence about Random, which is two strings that sit
next to each other in memory: 246 and 247, or 438 and 439. It goes after the
first string's 7 colour and spacing codes. It is two codes longer than the
text it replaces, so it ends inside the second string and leaves that blank.
The write goes through the bank's string table, not a fixed address (the old
asm version's client build wrote to `0x80515E52`, which is string 438).

## Sounds

`sndFXStartEx(0x1BC | 0x1BA, vol, 0x3F, 0)`. The original asm passed the whole
word at `lbl_800EFBA4` as the volume; the engine forwards it untruncated, and
the decomp's own captain-select calls pass a single byte of that table. The C
version passes byte 3 (the low byte of that word).
