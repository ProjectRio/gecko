/*###########################################################
# Unused Captain Star Pitch Rule
###########################################################*/
// Author: VicklessFalcon
#include "Include/game/UnknownHomes_Game.h"
#include "Include/game/replay/replay_inputs.h"

// The game has a row of hit settings for contact off a captain star pitch: half of the batter's
// slap or charge power, and no hits in the middle one of its five launch angle zones. The row
// never takes effect, for two separate reasons, so there are two parts here.

// The scene number still says "match" for a moment while the menus load over the match code, and a
// hook written then lands in the captain select code. So both parts also need this instruction in
// place, `stb r0, 0xAC(r3)`. It sits right before the hook, in the same cache line, and is never patched.
#undef  CGECKO_GATE_ADDR
#undef  CGECKO_GATE_VALUE
#define CGECKO_GATE_ADDR  0x80651564
#define CGECKO_GATE_VALUE 0x980300AC

// Row of hitTrajOptions. HIT_TYPE_STAR_PITCH in the decomp.
#define STAR_PITCH_HIT_TYPE 0x12

// Part 1: calculateContactAndHitType picks the star pitch row, then always overwrites it with the
// normal row for the swing and pitch. This runs at the end of that function and puts it back.
// Regular star swings count as slaps or charges here, as in the game's own check. Captain star
// swings, moonshots and bunts don't, so they never use the row.
CGECKO(UnusedCaptainStarPitchRule_HitType, .address = 0x80651568, .state = MSSB_GAME,
       .instruction = "addi 1, 1, 0x50",
       .notes = "Turns on an unused rule for captain star pitches:\n"
                "slaps, charges and regular star swings use half of the batter's power stat,\n"
                "and slaps and charges can't launch in the middle launch angle zone.\n"
                "Captain star swings and 5-star dingers are unaffected.");
void UnusedCaptainStarPitchRule_HitType(void)
{
    if (g_Pitcher.starPitchType == CAPTAIN_STAR_TYPE_NONE)
        return;
    if (g_Batter.hitGeneralType != BAT_CONTACT_TYPE_SLAP && g_Batter.hitGeneralType != BAT_CONTACT_TYPE_CHARGE)
        return;
    g_Batter.hitType = STAR_PITCH_HIT_TYPE;
}

// Part 2: calculateVerticalAngle reads one hex digit of the row's flags per launch zone, but moves
// its mask by 6 - n bits (n = 1 to 5), so a 0 digit never removes its zone. The digits are at bits
// 20, 16, 12, 8 and 4. Each n is a `li r3, n` used only for that shift, so load 6 - bit instead.
// The rows of every other pitch allow all five zones, so this changes nothing for them.
#define LI_R3(value) (0x38600000 | ((value) & 0xFFFF))

CGECKO(UnusedCaptainStarPitchRule_LaunchZones, .state = MSSB_GAME);
void UnusedCaptainStarPitchRule_LaunchZones(void)
{
    PatchInstruction_Conditional(0x80650980, LI_R3(1), LI_R3(6 - 20));
    PatchInstruction_Conditional(0x806509A0, LI_R3(2), LI_R3(6 - 16));
    PatchInstruction_Conditional(0x806509B8, LI_R3(3), LI_R3(6 - 12));
    PatchInstruction_Conditional(0x806509D0, LI_R3(4), LI_R3(6 - 8));
    PatchInstruction_Conditional(0x806509E8, LI_R3(5), LI_R3(6 - 4));
}

#undef  CGECKO_GATE_ADDR
#undef  CGECKO_GATE_VALUE
#define CGECKO_GATE_ADDR  0
#define CGECKO_GATE_VALUE 1
