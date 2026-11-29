#ifndef POKEBW2_FIELD_PLAYER_PLAYER_STATE_H
#define POKEBW2_FIELD_PLAYER_PLAYER_STATE_H

#include "types.h"
#include "nitro/fx.h"
#include "struct_decls.h"
#include "system/player/player_my_status.h"
#include "system/zone/zone_data.h"

// How the player is moving, which FieldPlayerState_GetExState returns. Names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)
typedef enum {
    FIELD_PLAYER_EXSTATE_NONE = 0x0,
    FIELD_PLAYER_EXSTATE_CYCLING = 0x1,
    FIELD_PLAYER_EXSTATE_SURF = 0x2,
    FIELD_PLAYER_EXSTATE_DIVE = 0x3,
} PlayerExState;

struct PlayerState {
    u16 zoneId;
    u16 padding2;
    VecFx32 position;
    RailPosition railPosition;
    u16 rotation;
    u8 unk1A;
    u8 isRail;
    u16 objCode;
    u8 padding1E[2];
    PlayerInfo playerInfo;
    u32 exState;
};

u32 FieldPlayerState_GetExState(PlayerState *playerState);
u16 FieldPlayerState_GetObjCode(PlayerState *playerState);
void FieldPlayerState_SetObjCode(PlayerState *playerState, u16 objCode);
u16 PlayerState_CalculationDirection(PlayerState *playerState);
VecFx32 *PlayerState_GetWPosition(PlayerState *playerState);
RailPosition *PlayerState_GetRailPosition(PlayerState *playerState);
// Whether the player is on a rail, which PlayerState_SetIsRail sets
u8 PlayerState_IsRail(PlayerState *playerState);
u16 PlayerState_GetZoneID(PlayerState *playerState);
void PlayerState_SetIsRail(PlayerState *playerState, BOOL isRail);
void PlayerState_SetRailPosition(PlayerState *playerState, const RailPosition *pos);
void PlayerState_SetRotation(PlayerState *playerState, u16 angle);
u16 PlayerState_GetRotation(PlayerState *playerState); // the rotation that PlayerState_SetRotation sets
void PlayerState_SetRotationByDirection(PlayerState *playerState, u16 dir);
void PlayerState_SetWPosition(PlayerState *playerState, VecFx32 *pos);
void PlayerState_SetZoneID(PlayerState *playerState, u16 zoneId);
void SetPlayerSpecialState(PlayerState *playerState, u32 state);

#endif // POKEBW2_FIELD_PLAYER_PLAYER_STATE_H
