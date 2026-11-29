#ifndef POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_TALK_H
#define POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_TALK_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// The Xtransceiver's talk mode: the video chat itself, with push-to-talk voice and the menu buttons

XtransceiverCommTalk *XtransceiverCommTalk_Create(CommXtransceiverWork *sys, HeapID heapId);
void XtransceiverCommTalk_Delete(CommXtransceiverWork *sys, XtransceiverCommTalk *talk);
void XtransceiverCommTalk_Enter(CommXtransceiverWork *sys, XtransceiverCommTalk *talk);
void XtransceiverCommTalk_Leave(CommXtransceiverWork *sys, XtransceiverCommTalk *talk);
// Returns the mode to go on to, COMM_XTRANSCEIVER_MODE_TALK to stay
int XtransceiverCommTalk_Main(CommXtransceiverWork *sys, XtransceiverCommTalk *talk);
void XtransceiverCommTalk_Draw(CommXtransceiverWork *sys, XtransceiverCommTalk *talk);
XtransceiverCommMicrophone *XtransceiverCommTalk_GetMicrophone(CommXtransceiverWork *sys, XtransceiverCommTalk *talk);
// What the other members send about a minigame
void XtransceiverCommTalk_SetGameInvited(XtransceiverCommTalk *talk, BOOL invited);
void XtransceiverCommTalk_SetGameCancelRequested(XtransceiverCommTalk *talk, BOOL value);
void XtransceiverCommTalk_SetGameCancelled(XtransceiverCommTalk *talk, BOOL value);
BOOL XtransceiverCommTalk_IsGameCancelled(XtransceiverCommTalk *talk);
void XtransceiverCommTalk_SetGameStarting(XtransceiverCommTalk *talk, BOOL value);
void XtransceiverCommTalk_SetGameStart(XtransceiverCommTalk *talk, BOOL value);
void XtransceiverCommTalk_SetJoined(XtransceiverCommTalk *talk, u8 member);
BOOL XtransceiverCommTalk_AreAllJoined(CommXtransceiverWork *sys, XtransceiverCommTalk *talk);
void XtransceiverCommTalk_SetReady(XtransceiverCommTalk *talk, u8 member);
BOOL XtransceiverCommTalk_AreAllReady(CommXtransceiverWork *sys, XtransceiverCommTalk *talk);
void XtransceiverCommTalk_SetNotAlone(XtransceiverCommTalk *talk, BOOL value);
BOOL XtransceiverCommTalk_IsNotAlone(XtransceiverCommTalk *talk);
void XtransceiverCommTalk_SetNotAloneChanged(XtransceiverCommTalk *talk, BOOL value);
void XtransceiverCommTalk_AddNewMember(XtransceiverCommTalk *talk);
void XtransceiverCommTalk_ClearNewMembers(XtransceiverCommTalk *talk);

#endif // POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_TALK_H
