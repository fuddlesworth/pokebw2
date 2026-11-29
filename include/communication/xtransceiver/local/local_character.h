#ifndef POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_CHARACTER_H
#define POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_CHARACTER_H

#include "types.h"
#include "communication/xtransceiver/local/local_common.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// local_tvt_chara.c: the faces of the upper screen

// What a face shows
struct LocalTvtFaceSetup {
    u16 person;
    u16 background;
    u16 object;
    // A message of the names' bank, or LOCAL_XTRANSCEIVER_NAME_DEFAULT
    u16 nameMessage;
};

struct LocalTvtCharaSetup {
    CellActorUnit *unit;
    PlayerInfo *playerInfo;
    RivalDataSave *rival;
    LocalTvtMessage *message;
    // LOCAL_TVT_TIME_*
    u32 timeOfDay;
};

LocalTvtChara *LocalXtransceiverCharacter_Create(const LocalTvtCharaSetup *setup, HeapID heapId);
void LocalXtransceiverCharacter_Free(LocalTvtChara *chara);
void LocalXtransceiverCharacter_Update(LocalTvtChara *chara);
// Starts loading the faces of a call, one step a frame, until LocalXtransceiverCharacter_IsReady
void LocalXtransceiverCharacter_Start(LocalTvtChara *chara, const LocalTvtFaceSetup *setups, int count);
BOOL LocalXtransceiverCharacter_IsReady(LocalTvtChara *chara);
void LocalXtransceiverCharacter_SetVisible(LocalTvtChara *chara, BOOL visible);
LocalTvtFace *LocalXtransceiverCharacter_GetFace(LocalTvtChara *chara, int index);
// The face says a message, and LocalXtransceiverFace_UpdateTalk returns TRUE once it is over. With a key wait the last
// page stays until the player presses a key
void LocalXtransceiverFace_Talk(LocalTvtFace *face, MsgData *msgData, u16 messageId);
void LocalXtransceiverFace_TalkKeyWait(LocalTvtFace *face, MsgData *msgData, u16 messageId);
BOOL LocalXtransceiverFace_UpdateTalk(LocalTvtFace *face, LocalTvtChara *chara);

#endif // POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_CHARACTER_H
