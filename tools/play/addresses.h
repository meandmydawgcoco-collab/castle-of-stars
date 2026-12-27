/* Super Odyssey PC Recomp 1.6.0 */
#define FRAME 0x1715b80
#define MARIO 0xfaab20
static const uint64_t POUND[] = { 0x12b2e80 };
#define ROLL 0x12b2e40               /* his states too: rolling, and the dive with its slide */
#define DIVE 0x12b2e88
#define STAGE 0xfc03b0
#define GOT 0x12b2f00
#define FILLPAD 0x57140              /* fill_state, runtime/hle/input.c */
/* the tables of all that remembers where the camera is: the one that follows him (its eye at +0x30, its aim at +0x3c), then those it is smoothed and looked up by */
#define CAMTABLES 0x70012df358ull, 0x70012e4510ull, 0x70013540f8ull, 0x7001353cd8ull, 0x70011c65b0ull, 0x70011c6200ull, 0x70012dea58ull, 0x70012ef848ull
#define CAMERADRAW 0x60960           /* odyssey_camera_draw(Cpu *), runtime/hle/odyssey_120.c: each drawn picture's camera, a copy of its own */
#define GUESTCALL 0xbad0             /* guest_call(Cpu *, address): the port runs one of the game's own functions */
#define HIDEMODEL 0x662dd0           /* al::hideModelIfShow(LiveActor *), Odyssey 1.4.1 */
#define SHOWMODEL 0x662d20           /* al::showModelIfHide(LiveActor *) */
#define ALPHAMASK 0x663120           /* al::setModelAlphaMask(LiveActor *, float): drawn as a fine grid of dots, 1 solid .. 0 not at all (the one before getModelAlphaMask 0x6631d0 and isModelAlphaMask 0x6631e0) */
#define HP_NOW 0x4e48e0             /* PlayerHitPointData: health now, the most (3, 6 or 9), the usual most; Odyssey 1.4.1 */
#define HP_MOST 0x4e48f0
#define HP_USUAL 0x4e4930
#define KIDS 0x4ddb90          /* is it assist mode? (asked by a layout) */
#define AIR 0x190                    /* in Odyssey's Mario: his air (1 full .. 0), then how many frames he is under water */
#define TURNPOSE 0x12ef950           /* what a pose of place, turn and size begins with (its table of functions) */
#define BODYPOSE 0x12efe90          /* the kind of place record Mario's drawn body has: place, turn, down, size */
#define FALLS 0x40                   /* in the pose of his: his speed upwards (-35 when he falls, -3 on the floor) */
#define COLLIDER 0x170               /* of the player: -> +0x30 -> +0x28 the place his collision sweeps from */
#define MAKEACTOR 0x67f170          /* al::LiveActor::LiveActor(name): every object there is begins here; Odyssey 1.4.1 */
#define MAKEBASE 0x67f020           /* its twin, for objects of a kind of their own (nearly all are): the base's constructor, place of the object in x0 too */
