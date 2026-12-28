# Superstars

Used by: `Include/Rio/Superstar.h`, and through it `Gecko Codes/Menu/Auto
Superstar.c`, `Gecko Codes/Global/Boot To Match.c` and `Gecko
Codes/Global/Instant Randoms.c`.

## What makes a superstar

Outside challenge mode, two things, and a mod has to set both:

1. `Static_Stats_Tables.charIsStarred[team][slot]` (`0x8035323B`, 18 bytes).
   The menus, the in-game star next to the batter and pitcher, the netplay
   checksum and the client's stat tracker (`Superstar` in stat files and the
   HUD) read this.
2. The bonus itself: `superstarStatBonus` (`0x800E86F0`) added to twelve stats in
   `inMemRoster[team][slot]`, and +2 to the four stat bars. The match only
   plays with the stats in `inMemRoster`, and never looks at the flag for them.

Both are indexed P1/P2 and by `inMemRoster` slot. Nothing in the match load
rewrites either one.

## Why the helper calls the game

`transferStatsToInMemRoster(team)` (`0x800426DC`, decomp: `orderchange.c`) is what Y
on the batting order screen runs. It toggles the player under the team's cursor.
Turning a star on adds the bonus to the current stats; turning it off copies the
character's own row back.

`Superstar_Set` calls it rather than adding the bonus itself because other codes
patch it: Hybrid Star Mode ("Superstars Only Boost Batting") nops seven of its
stores. A second copy of the arithmetic would ignore that.

The function has four traps, which the helper handles:

- **It toggles.** The helper sets the flag to 1 and calls it once to get back to
  the character's own stats, then again for the bonus. The result doesn't depend
  on what was there before, so the bonus can't be lost or added twice.
- **It returns early if the save hasn't unlocked that superstar.** A Fast Reset
  has to restore the match as it was, even with no memory card loaded, so the
  helper unlocks the character for the call. A code that shouldn't star locked
  characters checks `Superstar_Unlocked` first, as Auto Superstar does.
- **Turning a star off resets both hands.** The helper puts them back.
- **It uses the menu's cursor**, which the helper also puts back.

## Auto Superstar

One hook at `0x80047E2C`, in `initTeamManagementScreen`, which runs once each time
the batting order screen opens. Just before it, if the player came from character
select, the game builds both batting orders from the characters' own stats, so no
one is starred yet. The hook repeats the game's test and stars everyone, before
the screen is drawn.

- Coming back from stadium select keeps the rosters, so it also keeps any stars
  the players turned off.
- Backing out to character select and returning builds the rosters again, so
  everyone is starred again.
- The pause menu's version of the screen branches past the hook.

Before December 2026 the code walked each team's cursor over the roster, one
player a frame, and set the byte that Y sets. That needed a second hook, two
bytes of claimed RAM and 18 indicator bytes in `inMemRoster`
(`stats.UnusedBytes[0]`). Boot To Match only wrote the indicator bytes. Once Fast
Reset stopped going through the menus, nothing read them, and superstars came
back without their flag or their stats.
