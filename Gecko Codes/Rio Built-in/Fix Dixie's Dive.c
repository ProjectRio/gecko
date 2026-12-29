/*###########################################################
# Fix Dixie's Dive
###########################################################*/
// Author: VicklessFalcon
#include "Include/types.h"
#include "Include/C3/anim.h"

// The game moves a diving fielder to the catch spot. From the catch on, the dive animation's
// hip track moves them. Dixie's hip track has no forward movement: all 46 keys are 0, so she
// stops there and spins. Her dive looks like it shares a base with Diddy's, which has the same
// keys and sideways path, so this fills in her forward movement with his.
#define DIVE_SEQUENCE 27
#define HIP_TRACK_ID  4
#define DIVE_KEYS     46

// Only Dixie's fielding animation file has these counts
#define DIXIE_FIELDING_TRACKS    0x04B9
#define DIXIE_FIELDING_KEYFRAMES 0x4E6B

// Number formats of the hip track: s16 with 14 or 11 fraction bits.
// 14 only reaches +-2, so the track has to change to Diddy's 11.
#define QUANTIZE_S16_14 0x3E
#define QUANTIZE_S16_11 0x3B
#define QUANTIZE_SHIFT  3

// C3/unktypes.h has this, but it also includes the GX headers, and GCC 14 and up won't build those.
struct KeyFrame
{
    /* 0x0 */ f32 time;
    /* 0x4 */ char* setting;
    /* 0x8 */ char* interpolation;
};
_Static_assert(sizeof(struct KeyFrame) == 0xC, "KeyFrame is the wrong size");

typedef struct HipPose
{
    /* 0x0 */ s16 rotation[4];
    /* 0x8 */ s16 x;
    /* 0xA */ s16 forward;
    /* 0xC */ s16 height;
} HipPose;
_Static_assert(sizeof(HipPose) == 0xE, "HipPose is the wrong size");

typedef struct HipTangents
{
    /* 0x0 */ s16 inX;
    /* 0x2 */ s16 inForward;
    /* 0x4 */ s16 inHeight;
    /* 0x6 */ s16 outX;
    /* 0x8 */ s16 outForward;
    /* 0xA */ s16 outHeight;
} HipTangents;

// Diddy's forward position at each key. The extra value at each end gives the end keys their slope.
static const s16 FORWARD[DIVE_KEYS + 2] = {
    1158,
    435, -256, -884, -1398, -1879, -2343, -2804, -3277, -3775, -4314, -4907, -5744,
    -6800, -7765, -8477, -8989, -9274, -9473, -9852, -10624, -11576, -12337, -12645, -12761,
    -13098, -13927, -14977, -15845, -16435, -16941, -17391, -17813, -18236, -18661, -18874, -18873,
    -18855, -18821, -18776, -18721, -18660, -18595, -18529, -18465, -18405, -18353,
    -18305,
};

// The blr that ends ANIMGet (0x800B508C), which runs once on each animation file it loads.
// r3 is still the file, and its offsets are pointers by now.
CGECKO(FixDixiesDive, .address = 0x800B5168,
       .instruction = "blr",
       .notes = "Dixie's dive slides forward instead of spinning in place.");
void FixDixiesDive(void)
{
    READ_GAME_REG(ANIMBank*, bank, 3);
    if (bank->numTracks != DIXIE_FIELDING_TRACKS || bank->numKeyFrames != DIXIE_FIELDING_KEYFRAMES)
        return;

    ANIMSequences* dive = &bank->animSequences[DIVE_SEQUENCE];
    for (int i = 0; i < dive->totalTracks; i++)
    {
        struct ANIMAnimTrack* hip = &dive->trackArray[i];
        if (hip->trackID != HIP_TRACK_ID)
            continue;
        if (hip->quantizeInfo != QUANTIZE_S16_14 || hip->totalFrames != DIVE_KEYS)
            return; // already fixed

        hip->quantizeInfo = QUANTIZE_S16_11;
        for (int key = 0; key < DIVE_KEYS; key++)
        {
            HipPose* pose = (HipPose*)hip->keyFrames[key].setting;
            HipTangents* tangents = (HipTangents*)hip->keyFrames[key].interpolation;
            s16 slope = (FORWARD[key + 2] - FORWARD[key]) >> 1;

            pose->x >>= QUANTIZE_SHIFT;
            pose->forward = FORWARD[key + 1];
            pose->height >>= QUANTIZE_SHIFT;

            tangents->inX >>= QUANTIZE_SHIFT;
            tangents->inForward = slope;
            tangents->inHeight >>= QUANTIZE_SHIFT;
            tangents->outX >>= QUANTIZE_SHIFT;
            tangents->outForward = slope;
            tangents->outHeight >>= QUANTIZE_SHIFT;
        }
        return;
    }
}
