#ifndef POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_GAME_H
#define POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_GAME_H

#include "types.h"
#include "communication/xtransceiver/comm/comm.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// The Xtransceiver's minigames: the target game, where the members' faces float up to be touched, and the balloon
// game, where each member pumps their balloon until it pops

// The games, which the host picks
enum {
    XTRANSCEIVER_COMM_GAME_TYPE_TARGETS,
    XTRANSCEIVER_COMM_GAME_TYPE_BALLOONS,
};

// One of the others in the call, and the pictures of them that go on their faces and balloons
typedef struct {
    BOOL hasCamera;
    BOOL canExchangePhotos;
    u8 netId;
    void *pictures[3];
} XtransceiverCommGameMember;

XtransceiverCommGame *XtransceiverCommGame_Create(CommXtransceiverWork *sys, HeapID heapId);
void XtransceiverCommGame_Delete(CommXtransceiverWork *sys, XtransceiverCommGame *game);
void XtransceiverCommGame_Enter(CommXtransceiverWork *sys, XtransceiverCommGame *game);
void XtransceiverCommGame_Leave(CommXtransceiverWork *sys, XtransceiverCommGame *game);
// Returns the mode to go on to, COMM_XTRANSCEIVER_MODE_GAME to stay
int XtransceiverCommGame_Main(CommXtransceiverWork *sys, XtransceiverCommGame *game);
// CTVT_GAME_TYPE_*
void XtransceiverCommGame_SetType(XtransceiverCommGame *game, int type);
int XtransceiverCommGame_GetType(XtransceiverCommGame *game);
G3DManager *XtransceiverCommGame_GetG3DManager(XtransceiverCommGame *game);
BOOL XtransceiverCommGame_IsPlaying(XtransceiverCommGame *game);
// What the members answer in the menu to play again, which the game commands carry
void XtransceiverCommGame_SetChildQuit(XtransceiverCommGame *game, BOOL value);
void XtransceiverCommGame_SetHostQuit(XtransceiverCommGame *game, BOOL value);
void XtransceiverCommGame_SetAllJoined(XtransceiverCommGame *game, BOOL value);
void XtransceiverCommGame_SetReplayStarted(XtransceiverCommGame *game, BOOL value);
void XtransceiverCommGame_SetJoined(XtransceiverCommGame *game, u8 netId);
void XtransceiverCommGame_SetReady(XtransceiverCommGame *game, u8 netId);
// Loads the textures of the balloon of netId with the pictures of the member color
void XtransceiverCommGame_LoadBalloonPictures(XtransceiverCommGame *game, u8 netId, u8 color);
// Launches the target in the free slot index that the host picked. Returns whether it could
BOOL XtransceiverCommGame_SpawnTarget(XtransceiverCommGame *game, u8 index);
// The seed of the game's random numbers, which the host sends
void XtransceiverCommGame_SetSeed(XtransceiverCommGame *game, u32 seed);
// The host's frame, which every machine moves the game by
void XtransceiverCommGame_SetFrame(XtransceiverCommGame *game, u16 frame);
u16 XtransceiverCommGame_GetHostFrame(XtransceiverCommGame *game);
// The host checks a member's touch against the targets, and sends what it hit
void XtransceiverCommGame_CheckTouch(XtransceiverCommComm *comm, XtransceiverCommGame *game,
                                     const XtransceiverCommGamePacket *packet, int netId);
// Scores the hits that the host sent, for the members in mask
void XtransceiverCommGame_ApplyHits(XtransceiverCommGame *game, const XtransceiverCommGamePacket *packet, u8 mask);
void XtransceiverCommGame_SetScores(XtransceiverCommGame *game, const XtransceiverCommGameData *data);
// The host counts a member's pump, a big one being worth two, and sends the balloons that grew
void XtransceiverCommGame_CountPump(XtransceiverCommComm *comm, XtransceiverCommGame *game, BOOL big, int netId);
// Grows the balloons of the members in mask
void XtransceiverCommGame_PumpBalloons(XtransceiverCommGame *game, u8 mask);

// The host's frame that the game is at
u16 XtransceiverCommGame_GetFrame(XtransceiverCommGame *game);

#endif // POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_GAME_H
