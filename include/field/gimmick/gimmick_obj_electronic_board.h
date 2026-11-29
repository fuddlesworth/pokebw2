#ifndef POKEBW2_FIELD_GIMMICK_GIMMICK_OBJ_ELECTRONIC_BOARD_H
#define POKEBW2_FIELD_GIMMICK_GIMMICK_OBJ_ELECTRONIC_BOARD_H

#include "types.h"
#include "gfl/g3d/g3d_system.h"
#include "nitro/fx.h"
#include "struct_decls.h"
#include "system/game/game_event.h"

// The electric news board in the gates of field_gimmick_gate.c

struct ElboardInit {
    u16 heapId;
    // The most messages the board holds
    u8 capacity;
    // Text origin and scrolling lead-in, scaled by 14 and 13 respectively.
    u8 textOffset;
    // Gap between consecutive messages, in 13-pixel units.
    u8 messageGap;
    G3DActor *actor;
};

struct ElboardMessageArg {
    // The actor animation that scrolls this board texture.
    u16 animation;
    u16 padding;
    const char *name;
    const char *plName;
    u32 messageArc;
    u32 messageFile;
    u32 messageId;
    WordSet *wordSet;
};

GameEvent *GimmickGateEvent_Create(GameSystem *gsys, Field *field, u32 duration);
GameEventReturnCode GimmickGateEvent_ViewBoard(GameEvent *event, u32 *state, void *data);
BOOL GimmickGateBoardEntry_Load(GimmickGateBoardEntry *entry, u32 arc, u32 index);
BOOL GimmickGateBoardEntry_MatchesZone(GimmickGateBoardEntry *entry, u16 zone);
BOOL GimmickGateBoardEntry_MatchesVersion(GimmickGateBoardEntry *entry);
void ElectronicBoard_Free(Elboard *state);
void ElectronicBoard_Update(Elboard *state, u32 frameStep);
s32 ElectronicBoard_GetTime(Elboard *state);
u16 ElectronicBoard_GetHeapID(Elboard *state);
void ElectronicBoard_SetTime(Elboard *state, fx32 time);
void ElectronicBoard_AddMessage(Elboard *state, const ElboardMessageArg *arg);
u8 ElectronicBoard_GetMessageCount(Elboard *state);
ElboardMessage *ElectronicBoardMessage_Create(Elboard *state, const ElboardMessageArg *arg, u32 index);
void ElectronicBoardMessage_Free(ElboardMessage *message);
void ElectronicBoardMessage_Start(ElboardMessage *message);
void ElectronicBoard_UpdateMessage(Elboard *state, ElboardMessage *message, u32 amount);
void ElectronicBoardMessage_Stop(ElboardMessage *message);
BOOL GimmickGateZoneData_Load(GimmickGateZoneData *dest, u32 arcId, u32 fileId);
Elboard *ElectronicBoard_Create(ElboardInit *init);

#endif // POKEBW2_FIELD_GIMMICK_GIMMICK_OBJ_ELECTRONIC_BOARD_H
