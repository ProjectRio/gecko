/*###########################################################
# Toy Field Sounds
###########################################################*/
// Author: VicklessFalcon
// Normal matches at Toy Field get its own music and its own bounce sound.
#include "Include/types.h"

// Every hook in a REL also checks an untouched word next to it. The scene number still says "match" for a
// moment while the menus load over the match code, and a hook written then lands in the menus' own
// tables and freezes the game.

// Music. Replaces `lbz r0, 9(r6)` at 0x806CB2AC (game.rel, USA GYQE01) in queueSceneMusic.
// For the stadium's own music the game plays song number = stadium number. Songs 0-5 are the six
// stadiums, 6 is the replay song and 9 is Toy Field's, which only the minigame asks for. Toy Field is
// stadium 6, so a normal match there got the replay song. Replays still play the replay song.
#undef  CGECKO_GATE_ADDR
#undef  CGECKO_GATE_VALUE
#define CGECKO_GATE_ADDR  0x806CB2B0
#define CGECKO_GATE_VALUE 0x3CA0800F
ASM(ToyFieldSounds_Music,
    "    lbz    0, 9(6)\n"                    // the replaced instruction: StadiumID
    "    cmpwi  0, 6\n"
    "    bne    ToyFieldSounds_Music_end\n"
    "    li     0, 9\n"                       // toy_h.adp
    "ToyFieldSounds_Music_end:\n",
    .address = 0x806CB2AC, .state = MSSB_GAME,
    .notes = "Normal matches at Toy Field get its own music (it used to be\n"
             "the replay music) and its own sound when the ball bounces.");

// Bounce. Replaces `cmplwi r0, 6` at 0x806CB6B4 (game.rel, USA GYQE01) in makeSoundOfBallBouncing.
// r0 is GameModeSelected; only the minigame (6) gets Toy Field's own bounce sound, every other mode gets
// the usual thud. This also says "equal" when the stadium is Toy Field. The sound's volume then comes from
// the row after the last stadium's, which is Toy Field's table.
#undef  CGECKO_GATE_ADDR
#undef  CGECKO_GATE_VALUE
#define CGECKO_GATE_ADDR  0x806CB6BC
#define CGECKO_GATE_VALUE 0x8BBE0009
ASM(ToyFieldSounds_Bounce,
    "    cmplwi 0, 6\n"                       // the replaced instruction
    "    beq    ToyFieldSounds_Bounce_end\n"
    "    lbz    0, 9(30)\n"                   // StadiumID; r0 is loaded again right after, on both paths
    "    cmplwi 0, 6\n"
    "ToyFieldSounds_Bounce_end:\n",
    .address = 0x806CB6B4, .state = MSSB_GAME);

#undef  CGECKO_GATE_ADDR
#undef  CGECKO_GATE_VALUE
#define CGECKO_GATE_ADDR  0
#define CGECKO_GATE_VALUE 1
