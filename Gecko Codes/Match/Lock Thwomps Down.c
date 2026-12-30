/*###########################################################
# Lock Thwomps Down
###########################################################*/
// Author: LittleCoaks, VicklessFalcon
#include "Include/Rio/StadiumObjects.h"

#define THWOMP_DOWN_Y -5.0f

#define SLAM_START_ADDR 0x80706D00   /* thwomp_slamControl */
#define LI_R0_1         0x38000001   /* a ball is close: start the slam */
#define LI_R0_0         0x38000000   /* never start it                  */

#define SLAM_STORE_ADDR 0x80706D04   /* the instruction after it, never patched */
#define STB_R0_B0_R24   0x981800B0

CGECKO(LockThwompsDown, .state = MSSB_GAME,
       .notes = "Locks the thwomps on Bowser's Castle in the down position.\n"
                "The other hazards stay on unless you also run a hazardless code.");
void LockThwompsDown(void)
{
    // The scene number still says "match" for a moment while the menus load over the match code.
    if (*(volatile u32*)SLAM_STORE_ADDR != STB_R0_B0_R24)
        return;

    Thwomps_SetHeight(THWOMP_DOWN_Y);

    // With hazards on, a ball close to a locked Thwomp still made it hop up and slam.
    PatchInstruction_Conditional(SLAM_START_ADDR, LI_R0_1, LI_R0_0);
}
