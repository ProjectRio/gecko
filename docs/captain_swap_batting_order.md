# Captain Swap on Batting Order

Used by: `Gecko Codes/Menu/Captain Swap on Batting Order.c`.

On the batting order screen, Start makes the character under the cursor the
team's captain, as Captain Swap does in the draft. It works in the batting order
and the positions view, for either team a player can edit.

Start does nothing in the stock screen: `teamManagement_takeInputs` handles every
other button.

## What a swap changes

| what | how |
| ---- | --- |
| the captain | `Static_Stats_Tables.captainSelectedID[team]` and `capLocationInOrder[team]` |
| the draft's roster | the new captain moves to `cursorPositions.roster.rosterCharID[team][0]`, with their `positionSwapMapping`. The draft keeps its captain there, so this is what makes going back to it work |
| chemistry with the captain | `cursorPositions.roster.chemWCaptain[team][1-8]`, read again from the new captain's row of `characterStats` |
| team name and logo | `teamLogoDetermination(team)` (`0x800678CC`), the game's own. It sets `Static_Stats_Tables.teamName[team]` |
| starting stars | `calcStartingChemStars(team)` (`0x800670A0`, `fn_800670A0` in the synced headers), the game's own. It sets `Static_Stats_Tables.startingChemStars[team]` from `chemWCaptain`, so that has to be right first |

The match reads the name, logo and starting stars from those fields. The draft's
`teamSelectionSetChemStars` works the stars out the same way but also animates the
draft's star records, so it can't be called here.

Choosing another copy of the current captain changes only the slot.

The swap is refused, with the game's "can't do that" sound, when the character
isn't one of the 12 captains (`captainIDMappings`), when the cursor is on OK, while
a character is picked up and while the player profile is open. A confirmed team
ignores Start. The code does nothing in Challenge mode or in the pause menu.

## Scrolling text

The text along the bottom says `Press "Start" to swap captain.` in place of
`Select batting order.`, which the screen's title also says. That is string 252 of
the menu text bank (`screenTextArray.textBanks[0]`), the first of the six
(252-257) the exhibition batting order screen shows. Challenge mode and the pause
menu have their own.

The new line is as long as the string it replaces, with its colour code and one of
its ten trailing gaps kept, so it doesn't touch the next string. The code writes it
only while the original is there, through the bank's string table.

## Hooks

| site | function | why there |
| ---- | -------- | --------- |
| `0x800462B4` | `teamManagement_takeInputs` | the function has settled which team this pad edits (r28), and r3 holds its new presses. It has already returned if the cursor is locked |
| `0x800601AC` | `teamManagementGraphics_steadyState`, after its prologue | the screen sets records `0x8 + team` (name) and `0xC + team` (logo) to `teamName` only when it is built. This keeps them in step, and sets the scrolling text |

## Working with other codes

- **Captain Placement** keeps the copy Start was pressed on, because both use
  `capLocationInOrder`. Without it, the stock game gives the captaincy to the LAST
  copy when the team has duplicates of the new captain.
- **Captain Crown** marks the new captain.
- **Team Stars on Batting Order** shows the new star count.
- **Captain Swap** is the draft's version. They don't share any hooks.
