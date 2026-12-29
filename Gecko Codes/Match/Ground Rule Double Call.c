/*###########################################################
# Ground Rule Double Call
###########################################################*/
// Author: VicklessFalcon
#include "Include/types.h"
#include "Include/game/sound/m_sound.h"

// The umpire has a "ground rule double" call on the disc that the game never plays.
// inGameEventBanner_init picks the call that goes with each banner (SAFE, OUT, FOUL...), and has
// no case for the GROUND RULE DOUBLE banner.

// The scene number still says "match" for a moment while the menus load over the match code. So this
// also needs the untouched instruction two before the hook, `li r3, 0x164`, to be in place.
#undef  CGECKO_GATE_ADDR
#undef  CGECKO_GATE_VALUE
#define CGECKO_GATE_ADDR  0x806D5F8C
#define CGECKO_GATE_VALUE 0x38600164

#define BANNER_GROUND_RULE_DOUBLE 7     // HUD_BANNER_GROUND_RULE_DOUBLE
#define SOUND_GROUND_RULE_DOUBLE  345

// The hook is right after the game's own choice of call. r28 is the banner's graphics element,
// and its banner number is at +0x1C.
CGECKO(GroundRuleDoubleCall, .address = 0x806D5F94, .state = MSSB_GAME,
       .instruction = "lis r4, 0x800F",
       .notes = "The umpire says \"ground rule double\" when the banner\n"
                "shows. The line is on the disc but was never used.");
void GroundRuleDoubleCall(void)
{
    READ_GAME_REG(u32, banner, 28);

    if (VAR_ADDRESS(u16, banner + 0x1C) == BANNER_GROUND_RULE_DOUBLE)
        playSoundEffect(SOUND_GROUND_RULE_DOUBLE);
}

#undef  CGECKO_GATE_ADDR
#undef  CGECKO_GATE_VALUE
#define CGECKO_GATE_ADDR  0
#define CGECKO_GATE_VALUE 1
