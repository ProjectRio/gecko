# Captain Placement

Used by: `Gecko Codes/Menu/Captain Placement.c`.

With duplicate characters a team can hold several copies of its captain. This
code tracks one of them as the captain, and moves the captaincy with that copy when
the batting order is edited. It draws nothing: Captain Crown is a separate code that
marks the captain.

## Where the captain's slot lives

| address           | meaning                                                      |
| ----------------- | ------------------------------------------------------------ |
| `0x803530A9 + team` | `Static_Stats_Tables.capLocationInOrder`, the captain's roster slot (0-8) |
| `g_GameLogic + 0xF4` | `Team_CaptainRosterLoc[team]`, the match's copy, filled by `initRosterForMatch` |

`setCaptainLocInRoster` (`0x80069854`) works the slot out when team management
closes. Its loop has no `break`, so the LAST copy of the captain's character
wins. That is the stock bug.

The code uses `capLocationInOrder` itself as its state, so it claims no memory.

## Changing the captain from another code

The captain is `captainSelectedID[team]` (`0x80353080 + 4 * team`, the character)
plus `capLocationInOrder[team]` (the copy). To hand the captaincy to another
player on the lineup screen, write both in the same frame:

- **Character only:** the captaincy goes to that character's first copy.
- **Slot only:** works for another copy of the same captain. For a different
  character it is undone when the captain is next worked out, because the slot no
  longer matches.

`stats.Captain` in the roster is a fixed property that is only ever copied with the
character. It does not say who the captain is, and this code ignores it.

This covers who the match treats as captain. Anything else that follows the captain,
such as the team logo, is the other code's to update.

## Hooks

| site         | function                             | what the hook does |
| ------------ | ------------------------------------ | ------------------ |
| `0x80069854` | `setCaptainLocInRoster` entry        | replaces it: keep the slot if it still holds the captain's character, else take the first copy |
| `0x80066EA8` | `assignBattingOrder`, final `blr`    | new lineup: start from the first copy |
| `0x800471F4` | `teamManagement_pickOrSwapCharacter` | on the second press, move the slot with the swap |

`assignBattingOrder` runs only when team management is entered from the draft,
so going on to stadium select and back keeps the placement; going back to the
draft resets it.

The swap hook runs before the swap. The slot picked up first is
`swapRosterSlot[team]` (`0x803CBCCC + team`) and the other is the cursor less 1.
Swaps in the fielding view change positions only, so they are ignored. The
pause menu offers only that kind.

## Working with other codes

- **First Duplicate Is Captain** (`0x800698F4`) sits inside the function this code
  replaces, so it never runs while this one is on.
- **Boot To Match** writes `capLocationInOrder` itself. The slot is kept, because
  it holds the captain's character.
