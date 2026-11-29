#ifndef POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_TALK_H
#define POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_TALK_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// The Xtransceiver's talk mode: the video chat itself, with push-to-talk voice and the menu buttons

CtvtTalk *XtransceiverCommTalk_Create(CommTvtWork *sys, HeapID heapId);
void XtransceiverCommTalk_Delete(CommTvtWork *sys, CtvtTalk *talk);
void XtransceiverCommTalk_Enter(CommTvtWork *sys, CtvtTalk *talk);
void XtransceiverCommTalk_Leave(CommTvtWork *sys, CtvtTalk *talk);
// Returns the mode to go on to, COMM_XTRANSCEIVER_MODE_TALK to stay
int XtransceiverCommTalk_Main(CommTvtWork *sys, CtvtTalk *talk);
void XtransceiverCommTalk_Draw(CommTvtWork *sys, CtvtTalk *talk);
CtvtMic *XtransceiverCommTalk_GetMicrophone(CommTvtWork *sys, CtvtTalk *talk);
// What the other members send about a minigame
void XtransceiverCommTalk_SetGameInvited(CtvtTalk *talk, BOOL invited);
void XtransceiverCommTalk_SetGameCancelRequested(CtvtTalk *talk, BOOL value);
void XtransceiverCommTalk_SetGameCancelled(CtvtTalk *talk, BOOL value);
BOOL XtransceiverCommTalk_IsGameCancelled(CtvtTalk *talk);
void XtransceiverCommTalk_SetGameStarting(CtvtTalk *talk, BOOL value);
void XtransceiverCommTalk_SetGameStart(CtvtTalk *talk, BOOL value);
void XtransceiverCommTalk_SetJoined(CtvtTalk *talk, u8 member);
BOOL XtransceiverCommTalk_AreAllJoined(CommTvtWork *sys, CtvtTalk *talk);
void XtransceiverCommTalk_SetReady(CtvtTalk *talk, u8 member);
BOOL XtransceiverCommTalk_AreAllReady(CommTvtWork *sys, CtvtTalk *talk);
void XtransceiverCommTalk_SetNotAlone(CtvtTalk *talk, BOOL value);
BOOL XtransceiverCommTalk_IsNotAlone(CtvtTalk *talk);
void XtransceiverCommTalk_SetNotAloneChanged(CtvtTalk *talk, BOOL value);
void XtransceiverCommTalk_AddNewMember(CtvtTalk *talk);
void XtransceiverCommTalk_ClearNewMembers(CtvtTalk *talk);

#endif // POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_TALK_H
