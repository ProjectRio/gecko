/*###########################################################
# Superstar.h -- star a player the way the batting order menu does
###########################################################*/
// Author: Nuche17
// What a superstar is made of, and why this calls the game: docs/superstars.md

#ifndef RIO_SUPERSTAR_H
#define RIO_SUPERSTAR_H

#include "Include/game/UnknownHomes_Game.h"
#include "Include/static/UnknownHomes_Static.h"
#include "Include/Symbols/dol.h"
#include "Include/Unknown/orderchange.h"

// u8 per charID: whether the save file has unlocked their superstar
#define Superstar_Unlocked(charID)     VAR_ADDRESS(u8, superstarUnlocked_ADDR + (charID))

// The game's own flag. The HUD star, the stat file and the netplay checksum read it.
#define Superstar_IsStarred(team, slot) (Static_Stats_Tables.charIsStarred[team][slot])

// Make inMemRoster[team][slot] a superstar or not, whatever they were before. Safe to repeat:
// the stats restart from the character's own each time, so a bonus is never added twice.
// Call it after the roster is built. Works on locked superstars, and keeps the player's hands.
static inline void Superstar_Set(int team, int slot, bool starred)
{
    if (g_d_GameSettings.GameModeSelected == GAME_TYPE_CHALLENGE)
        return;     // challenge mode has its own superstars, and the game's function ignores it

    StatTable* stats        = &inMemRoster[team][slot].stats;
    const u8   fieldingArm  = stats->FieldingArm;
    const u8   stance       = stats->BattingStance;
    const s16  charID       = stats->CharID;
    const u8   unlocked     = Superstar_Unlocked(charID);
    const u8   cursor       = g_TeamManagement.teamManagement_cursorPos[team];

    // transferStatsToInMemRoster toggles the player under the cursor, if they're unlocked
    g_TeamManagement.teamManagement_cursorPos[team] = (u8)(slot + 1);
    Superstar_Unlocked(charID) = 1;

    Superstar_IsStarred(team, slot) = 1;
    transferStatsToInMemRoster(team);       // off: copies the character's own stats back
    if (starred)
        transferStatsToInMemRoster(team);   // on: adds superstarStatBonus

    Superstar_Unlocked(charID) = unlocked;
    g_TeamManagement.teamManagement_cursorPos[team] = cursor;
    stats->FieldingArm   = fieldingArm;     // the copy also reset these
    stats->BattingStance = stance;
}

#endif
