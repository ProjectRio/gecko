# Quick Position Swap

Used by: `Gecko Codes/Match/Quick Position Swap.c`.

Z + Start takes the fielding team straight to Swap Positions, and Start there goes
straight back to the game. Neither way shows the pause menu.

- Z can be held first or pressed up to 10 frames after Start.
- Start also works when the screen was opened from the pause menu. It drops a
  picked-up character, closes an open player profile, and waits for a swap that is
  still moving.
- B and OK still go to the pause menu, and Z still opens the player profile.
- The batting team has no Swap Positions screen, so its Z + Start is a normal pause.
- It does nothing in Challenge mode or for a CPU team.

## How the game pauses

`pauseControl` (`0x80895D70`) holds a screen (`+0x1D1`) and a state in it (`+0x1D2`):

| step | stock | with the code |
| ---- | ----- | ------------- |
| Start | screen 0 for 60 frames, then 1 (load) | same |
| loaded | screen 2, the menu | screen 4, Swap Positions |
| leaving Swap Positions | screen 2, the menu | screen 2, already in state 3 (Resume chosen) |
| Resume | fade, screen 3 (apply the swaps, load models), game | same |

The code only skips the menu, so the pause counts, the pitcher and catcher loading
and the new-pitcher VS screen are the game's own.

## Hooks

| site | function | what it does |
| ---- | -------- | ------------ |
| `0x806EEB2C` | `transitionToPauseScreen`, each of the 60 frames | looks for Z in the first 10 |
| `0x806EE484` | `loadPauseMenu`, fielding team chosen | runs the menu's first state, which records the positions that later show what changed. Adds the background panel the menu would have added, and sets screen 4 |
| `0x806EC854` | `positionSwapScreenInputs`, buttons copied | on Start, does what the screen does for A on OK |
| `0x806ECABC` | `positionSwap`, screen closed | puts the menu in state 3 with the cursor on Resume |

`optionListExit` (`+0x1D9`) must be 0 when the panel is added. It is still 2 after a
quick resume, and the panel removes itself when it sees 2.

The hooks share `pauseControl._1D6`, which the game clears each inning and never
reads, so the code claims no memory.
