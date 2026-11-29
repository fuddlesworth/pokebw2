#ifndef POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_GAME_CAMERA_H
#define POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_GAME_CAMERA_H

#include "types.h"
#include "communication/xtransceiver/comm/comm_game.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// The minigames' camera: the screen that takes this machine's pictures before a game, with the DSi's camera or from
// a roulette of characters without one, and swaps them with the others in the call. The pictures go on this
// machine's face or balloon

struct XtransceiverCommGameCamera {
    BOOL cameraEnabled;
    // The character whose pictures are this machine's without a camera
    u8 character;
    // This machine's pictures
    void *pictures[3];
    XtransceiverCommGameMember members[3];
    CameraSystem *cameraSystem;
    // CTVT_GAME_TYPE_*
    int type;
};

// What XtransceiverCommGameCamera_UpdateTask returns
enum {
    XTRANSCEIVER_COMM_GAME_CAMERA_RUNNING,
    // The pictures are taken and exchanged
    XTRANSCEIVER_COMM_GAME_CAMERA_DONE,
    // Someone left the call
    XTRANSCEIVER_COMM_GAME_CAMERA_ERROR,
};

// Starts taking the pictures
XtransceiverCommGameCameraTask *XtransceiverCommGameCamera_StartTask(XtransceiverCommGameCamera *cam, HeapID heapId);
// A CTVT_GAME_CAM_*
int XtransceiverCommGameCamera_UpdateTask(XtransceiverCommGameCameraTask *task);
void XtransceiverCommGameCamera_EndTask(XtransceiverCommGameCameraTask *task);
// type is the game's, CTVT_GAME_TYPE_*, and members the others in the call
XtransceiverCommGameCamera *XtransceiverCommGameCamera_Create(HeapID heapId, BOOL cameraEnabled, int type, u8 character,
                                                              XtransceiverCommGameMember *members,
                                                              CameraSystem *cameraSystem);
void XtransceiverCommGameCamera_Delete(XtransceiverCommGameCamera *cam);

#endif // POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_GAME_CAMERA_H
