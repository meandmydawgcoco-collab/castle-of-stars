/* Super Odyssey PC Recomp 1.6.0 */
#define FRAME 0x1715b80
#define MARIO 0xfaab20
static const uint64_t POUND[] = { 0x12b2e80 };
#define STAGE 0xfc03b0
#define GOT 0x12b2f00
#define FILLPAD 0x57140              /* fill_state, runtime/hle/input.c */
#define CAMERADRAW 0x60960           /* odyssey_camera_draw(Cpu *), runtime/hle/odyssey_120.c: each drawn picture's camera, a copy of its own */
#define GUESTCALL 0xbad0             /* guest_call(Cpu *, address): the port runs one of the game's own functions */
#define HIDEMODEL 0x662dd0           /* al::hideModelIfShow(LiveActor *), Odyssey 1.4.1 */
#define SHOWMODEL 0x662d20           /* al::showModelIfHide(LiveActor *) */
#define HP_NOW 0x4e48e0             /* PlayerHitPointData: health now, the most (3, 6 or 9), the usual most; Odyssey 1.4.1 */
#define HP_MOST 0x4e48f0
#define HP_USUAL 0x4e4930
#define AIR 0x190                    /* in Odyssey's Mario: his air (1 full .. 0), then how many frames he is under water */
#define TURNPOSE 0x12ef950           /* what a pose of place, turn and size begins with (its table of functions) */
#define COLLIDER 0x170               /* of the player: -> +0x30 -> +0x28 the place his collision sweeps from */
