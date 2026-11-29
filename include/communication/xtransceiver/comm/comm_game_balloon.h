#ifndef POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_GAME_BALLOON_H
#define POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_GAME_BALLOON_H

#include "types.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "nitro/fx.h"
#include "struct_decls.h"

// The balloon game's 3D objects: each member's balloon, which grows with each pump and pops, and the puffs of air
// shot at it

// ctvt_game.c starts and stops them through active, and runs them in its own tasks through tcb
struct XtransceiverCommGameBalloon {
    BOOL active;
    TCB *tcb;
    XtransceiverCommGame *game;
    G3DManager *g3d;
    u16 netId;
    SRTMatrix srt;
    // Which of the stages' models is shown
    int stage;
    u8 pumpCount;
    BOOL isSelf;
    u8 color;
    // Frames left of the bounce
    u8 bounce;
    // How much a pump grows the balloon, and how much it grows in all
    fx32 growStep;
    fx32 growMax;
    fx32 grow;
    BOOL growing;
    BOOL popShown;
    BOOL popAnimating;
    fx32 popFrame;
    s8 alpha;
    BOOL popping;
    s16 wobbleAngle;
    u8 wobblePhase;
    BOOL wobbling;
};

struct XtransceiverCommGameShot {
    BOOL active;
    BOOL hit;
    TCB *tcb;
    XtransceiverCommGame *game;
    G3DManager *g3d;
    u16 scene;
    SRTMatrix srt;
    s8 alpha;
    fx32 hitFrame;
    BOOL hitAnimating;
    fx32 grow;
    VecFx32 velocity;
    fx32 topY;
    u8 vanishOnHit;
};

// The balloon of the member with the net ID, which is also its models' scene. pos places the balloons of the others
XtransceiverCommGameBalloon *XtransceiverCommGameBalloon_Create(XtransceiverCommGame *game, u16 netId, u8 pos,
                                                                BOOL active, HeapID heapId);
void XtransceiverCommGameBalloon_Delete(XtransceiverCommGameBalloon *balloon);
void XtransceiverCommGameBalloon_Update(XtransceiverCommGameBalloon *balloon);
void XtransceiverCommGameBalloon_Draw(XtransceiverCommGameBalloon *balloon);
// Pumps the balloon, and returns whether it popped
BOOL XtransceiverCommGameBalloon_Pump(XtransceiverCommGameBalloon *balloon);
BOOL XtransceiverCommGameBalloon_IsIdle(XtransceiverCommGameBalloon *balloon);
void XtransceiverCommGameBalloon_Wobble(XtransceiverCommGameBalloon *balloon);
BOOL XtransceiverCommGameBalloon_IsBusy(XtransceiverCommGameBalloon *balloon);

// A puff of air from the column x that rises until topY. vanishOnHit drops it as soon as it gets there
XtransceiverCommGameShot *XtransceiverCommGameShot_Create(XtransceiverCommGame *game, u16 scene, int x, u8 vanishOnHit,
                                                          fx32 topY, HeapID heapId);
void XtransceiverCommGameShot_Delete(XtransceiverCommGameShot *shot);
void XtransceiverCommGameShot_Update(XtransceiverCommGameShot *shot);
void XtransceiverCommGameShot_Draw(XtransceiverCommGameShot *shot);

#endif // POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_GAME_BALLOON_H
