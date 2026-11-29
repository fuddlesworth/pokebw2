// The ROM names this file field_player.c.
#include "types.h"
#include "constants/flags.h"
#include "constants/obj_codes.h"
#include "field/actor/actor.h"
#include "field/field_grid.h"
#include "field/map/map.h"
#include "field/map/map_attribute.h"
#include "field/map/map_g3d_mapper.h"
#include "field/map/map_no_grid_mapper.h"
#include "field/player/player.h"
#include "field/player/player_core.h"
#include "field/player/player_grid.h"
#include "field/player/player_no_grid.h"
#include "field/player/player_state.h"
#include "field/rail/rail_field_rail.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "system/game/game_data.h"
#include "system/game/game_event_work.h"
#include "system/game/game_system.h"
#include "system/zone/zone_data.h"

// The field's player: the core, and the grid and rail movement that the map's controller sets up

struct FieldPlayer {
    Field *field;
    FieldPlayerCore *core;
    FieldPlayerGrid *grid;
    FieldPlayerNoGrid *noGrid;
};

// The controller types that Field_GetResolvedControllerTypeID returns
#define CONTROLLER_GRID 0

// How far below the player the water may be for them to start surfing
#define SURF_HEIGHT_MAX FX32_CONST(20)

typedef struct {
    u16 objCode;
    u16 exState;
} PlayerSprite;

// The object code and extra state of each form of the player, by sex
// clang-format off
static const PlayerSprite PLAYER_SPRITE_MAP[2][PLAYER_FORM_COUNT] = {
    {
        {OBJ_CODE_HERO, FIELD_PLAYER_EXSTATE_NONE},
        {OBJ_CODE_232, FIELD_PLAYER_EXSTATE_CYCLING},
        {OBJ_CODE_233, FIELD_PLAYER_EXSTATE_SURF},
        {OBJ_CODE_233, FIELD_PLAYER_EXSTATE_DIVE},
        {OBJ_CODE_234, 4},
        {OBJ_CODE_235, 4},
        {OBJ_CODE_236, 4},
        {OBJ_CODE_238, 4},
        {OBJ_CODE_239, 4},
        {OBJ_CODE_237, 4},
    },
    {
        {OBJ_CODE_HEROINE, FIELD_PLAYER_EXSTATE_NONE},
        {OBJ_CODE_241, FIELD_PLAYER_EXSTATE_CYCLING},
        {OBJ_CODE_242, FIELD_PLAYER_EXSTATE_SURF},
        {OBJ_CODE_242, FIELD_PLAYER_EXSTATE_DIVE},
        {OBJ_CODE_243, 4},
        {OBJ_CODE_244, 4},
        {OBJ_CODE_245, 4},
        {OBJ_CODE_247, 4},
        {OBJ_CODE_248, 4},
        {OBJ_CODE_246, 4},
    },
};

// clang-format on

FieldPlayer *FieldPlayer_Create(PlayerState *state, Field *field, const VecFx32 *pos, u32 sex, HeapID heapId) {
    FieldPlayer *player = GFL_HeapAllocate(heapId, sizeof(FieldPlayer), TRUE, "field_player.c", 76);

    player->field = field;
    player->core = FieldPlayerCore_Create(state, field, pos, sex, heapId);
    return player;
}

void FieldPlayer_Free(FieldPlayer *player) {
    if (player->grid != NULL) {
        FieldPlayerGrid_Free(player->grid);
    }
    if (player->noGrid != NULL) {
        FieldPlayerRail_Delete(player->noGrid);
    }
    FieldPlayerCore_Free(player->core);
    GFL_HeapFree(player);
}

void FieldPlayer_SyncState(FieldPlayer *player) {
    VecFx32 pos;
    RailPosition railPosition;
    PlayerState *state = FieldPlayerCore_GetPlayerState(player->core);
    FieldActor *actor = FieldPlayerCore_GetActor(player->core);

    CopyActorWPosition(actor, &pos);
    PlayerState_SetWPosition(state, &pos);
    PlayerState_SetRotationByDirection(state, GetActorFaceDirection(actor));
    if (Field_GetResolvedControllerTypeID(player->field) == CONTROLLER_GRID) {
        PlayerState_SetIsRail(state, FALSE);
    } else {
        GetActorRailPosition(actor, &railPosition);
        PlayerState_SetRailPosition(state, &railPosition);
        PlayerState_SetIsRail(state, TRUE);
    }
}

GameEvent *FieldPlayer_CheckObjContactEvent(FieldPlayer *player, u32 pressedKeys, u32 heldKeys, u32 flags) {
    GameEvent *event = NULL;

    if (Field_GetResolvedControllerTypeID(player->field) == CONTROLLER_GRID) {
        event = FieldPlayerGrid_CheckObjContactEvent(player->grid, pressedKeys, heldKeys, flags);
    }
    return event;
}

void FieldPlayer_SetSpecialSequence(FieldPlayer *player, u32 seq) {
    FieldPlayerCore_SetSpecialSequence(player->core, seq);
}

BOOL FieldPlayer_StepFormChange(FieldPlayer *player) {
    return FieldPlayerCore_StepFormChange(player->core);
}

void FieldPlayer_FinishFormChange(FieldPlayer *player) {
    FieldPlayerCore_FinishFormChange(player->core);
}

void FieldPlayer_ForceBrake(FieldPlayer *player) {
    if (Field_GetResolvedControllerTypeID(player->field) == CONTROLLER_GRID) {
        FieldPlayerGrid_ForceBrake(player->grid);
    } else {
        FieldPlayerRail_EndBlockedWalk(player->noGrid);
    }
}

void FieldPlayer_SetRideEffect(FieldPlayer *player, FieldEffectTask *task) {
    FieldPlayerCore_SetRideEffect(player->core, task);
}

FieldEffectTask *FieldPlayer_GetRideEffect(FieldPlayer *player) {
    return FieldPlayerCore_GetTerrainEffectTCB(player->core);
}

u16 FieldPlayer_GetMoveDirectionByKey(FieldPlayer *player, u32 heldKeys) {
    return FieldPlayerCore_GetMoveDirectionByKey(player->core, heldKeys);
}

BOOL FieldPlayer_CheckMoveBusy(FieldPlayer *player) {
    if (Field_GetResolvedControllerTypeID(player->field) == CONTROLLER_GRID) {
        return FieldPlayerGrid_IsBraking(player->grid);
    }
    return FieldPlayerRail_IsBlocked(player->noGrid);
}

void FieldPlayer_ChangeToNormalForm(FieldPlayer *player) {
    FieldPlayerCore_SetSpecialSequence(player->core, 1);
    FieldPlayerCore_FinishFormChange(player->core);
}

void FieldPlayer_UpdateActionStatusObserver(FieldPlayer *player) {
    if (Field_GetResolvedControllerTypeID(player->field) == CONTROLLER_GRID) {
        if (FieldPlayerGrid_IsConstMoving(player->grid) == TRUE) {
            FieldPlayerCore_ForceMoveObserveStatus(player->core, 2);
            return;
        }
        if (FieldPlayerGrid_IsCatwalkExiting(player->grid) == TRUE) {
            FieldPlayerCore_ForceMoveObserveStatus(player->core, 2);
            return;
        }
    } else if (FieldPlayerRail_IsForcedMove(player->noGrid) == TRUE) {
        FieldPlayerCore_ForceMoveObserveStatus(player->core, 2);
        return;
    }
    FieldPlayerCore_UpdateActionStatusObserver(player->core);
}

void FieldPlayer_GetWPosition(FieldPlayer *player, VecFx32 *pos) {
    FieldPlayerCore_GetWPosition(player->core, pos);
}

void FieldPlayer_SetWPosition(FieldPlayer *player, const VecFx32 *pos) {
    FieldPlayerCore_SetWPosition(player->core, pos);
}

u16 FieldPlayer_GetFaceDirection(FieldPlayer *player) {
    return FieldPlayerCore_GetFaceDirection(player->core);
}

void FieldPlayer_SetDirection(FieldPlayer *player, u16 dir) {
    FieldPlayerCore_SetDirection(player->core, dir);
}

Field *FieldPlayer_GetField(FieldPlayer *player) {
    return FieldPlayerCore_GetField(player->core);
}

FieldActor *FieldPlayer_GetActor(FieldPlayer *player) {
    return FieldPlayerCore_GetActor(player->core);
}

u32 FieldPlayer_GetMoveStatus(FieldPlayer *player) {
    return FieldPlayerCore_GetMoveStatus(player->core);
}

u32 FieldPlayer_GetMoveObserveStatus(FieldPlayer *player) {
    return FieldPlayerCore_GetMoveObserveStatus(player->core);
}

u32 FieldPlayer_GetExState(FieldPlayer *player) {
    return FieldPlayerCore_GetExState(player->core);
}

void FieldPlayer_SetSpecialState(FieldPlayer *player, u32 state) {
    FieldPlayerCore_SetExState(player->core, state);
}

u32 FieldPlayer_GetSex(FieldPlayer *player) {
    return FieldPlayerCore_GetSex(player->core);
}

GameSystem *FieldPlayer_GetGameSystem(FieldPlayer *player) {
    return FieldPlayerCore_GetGameSystem(player->core);
}

u32 FieldPlayer_GetTileTypeUnder(FieldPlayer *player) {
    fx32 height;

    return FieldPlayer_GetTileTypeInDirectionEx(player, PLAYER_DIRECTION_NONE, &height);
}

u32 FieldPlayer_GetTileTypeInDirection(FieldPlayer *player, u16 direction) {
    fx32 height;

    return FieldPlayer_GetTileTypeInDirectionEx(player, direction, &height);
}

u32 FieldPlayer_GetTileTypeInDirectionEx(FieldPlayer *player, u16 direction, fx32 *height) {
    VecFx32 pos;
    MapTerrainBuf terrain;
    RailPosition railPosition;

    *height = 0;
    if (Field_GetResolvedControllerTypeID(player->field) == CONTROLLER_GRID) {
        FieldG3DMapper *mapper = Field_GetG3DMapper(player->field);

        if (direction == PLAYER_DIRECTION_NONE) {
            FieldPlayer_GetWPosition(player, &pos);
        } else {
            FieldPlayer_GetWPositionInDirection(player, direction, &pos);
        }
        if (FieldG3DMapper_GetTerrain(mapper, &pos, &terrain) == TRUE) {
            *height = terrain.height;
            return terrain.tileType;
        }
        return TILE_TYPE_NONE;
    } else {
        FieldActor *actor = FieldPlayer_GetActor(player);
        NoGridMapper *mapper = Field_GetNoGridMapper(player->field);
        FieldRailSystem *rail = FieldNoGridMapper_GetRailSystem(mapper);

        if (direction == PLAYER_DIRECTION_NONE) {
            GetActorRailPosition(actor, &railPosition);
        } else if (!GetActorRailPositionForDirection(actor, direction, &railPosition)) {
            return TILE_TYPE_NONE;
        }
        FieldRailSystem_GetLocationPosition(rail, &railPosition, &pos);
        *height = pos.y;
        return FieldNoGridMapper_GetTileAtPosition(mapper, &railPosition);
    }
}

u16 FieldPlayer_GetObjCodeByForme(u32 sex, u32 forme) {
    return PLAYER_SPRITE_MAP[sex][forme].objCode;
}

u16 FieldPlayer_GetObjCodeByExState(u32 sex, u32 exState) {
    const PlayerSprite *sprite;
    int i;

    for (i = 0, sprite = PLAYER_SPRITE_MAP[sex]; i < PLAYER_FORM_COUNT; i++, sprite++) {
        if (sprite->exState == exState) {
            return sprite->objCode;
        }
    }
    return OBJ_CODE_HERO;
}

// The form with the object code, PLAYER_FORM_COUNT if it isn't one of the player's
u32 FieldPlayer_GetExStateByObjCode(u32 objCode) {
    int sex, i;

    for (sex = 0; sex < 2; sex++) {
        const PlayerSprite *sprite = PLAYER_SPRITE_MAP[sex];

        for (i = 0; i < PLAYER_FORM_COUNT; i++, sprite++) {
            if (sprite->objCode == objCode) {
                return i;
            }
        }
    }
    return PLAYER_FORM_COUNT;
}

BOOL FieldPlayer_CheckNotWaterForm(FieldPlayer *player) {
    switch (FieldPlayer_GetExState(player)) {
    case FIELD_PLAYER_EXSTATE_SURF:
    case FIELD_PLAYER_EXSTATE_DIVE:
        return FALSE;
    }
    return TRUE;
}

void FieldPlayer_ForceObjCode(FieldPlayer *player, u16 objCode) {
    FieldPlayerCore_ForceObjCode(player->core, objCode);
}

void FieldPlayer_ClearObjCode(FieldPlayer *player) {
    FieldPlayerCore_ClearObjCode(player->core);
}

u32 FieldPlayer_CheckFormModel(FieldPlayer *player) {
    return FieldPlayerCore_CheckFormModel(player->core);
}

BOOL FieldPlayer_CheckAnimPaused(FieldPlayer *player) {
    return FieldPlayerCore_CheckAnimPaused(player->core);
}

FieldActor *FieldPlayer_GetActorInFront(FieldPlayer *player) {
    s16 x, y, z;
    RailPosition railPosition;
    MMSystem *system = Field_GetActorSystem(player->field);

    if (Field_GetResolvedControllerTypeID(player->field) == CONTROLLER_GRID) {
        FieldPlayer_GetGPositionInFront(player, &x, &y, &z);
        return GetFirstActorOnGPosition(system, x, z, FALSE);
    }
    RailActor_GetFrontLocation(FieldPlayerCore_GetActor(player->core), &railPosition);
    return FindActorByRailPosition(system, &railPosition, FALSE);
}

FieldActor *FieldPlayer_GetActorInFrontEx(FieldPlayer *player, fx32 maxHeightDiff) {
    s16 x, y, z;
    RailPosition railPosition;
    MMSystem *system = Field_GetActorSystem(player->field);

    if (Field_GetResolvedControllerTypeID(player->field) == CONTROLLER_GRID) {
        FieldPlayer_GetGPositionInFront(player, &x, &y, &z);
        return FindActorByGPosition(system, x, z, FIELD_GRID_TO_FX32(y), maxHeightDiff, FALSE);
    }
    RailActor_GetFrontLocation(FieldPlayerCore_GetActor(player->core), &railPosition);
    return FindActorByRailPosition(system, &railPosition, FALSE);
}

void GetPlayerGPositionPlusDirection(FieldPlayer *player, u16 dir, s16 *x, s16 *y, s16 *z) {
    FieldActor *actor = FieldPlayer_GetActor(player);

    if (Field_GetResolvedControllerTypeID(player->field) == CONTROLLER_GRID) {
        *x = GetGPositionX(actor);
        *y = FieldActor_GetGPositionY(actor);
        *z = GetGPositionZ(actor);
        *x += GetDirectionVectorCompX(dir);
        *z += GetDirectionVectorCompZ(dir);
    }
}

void FieldPlayer_GetWPositionInDirection(FieldPlayer *player, u16 direction, VecFx32 *position) {
    VecFx32 pos;
    VecFx16 directionVec;
    RailPosition railPosition;
    s16 x, y, z;
    FieldActor *actor = FieldPlayerCore_GetActor(player->core);

    if (Field_GetResolvedControllerTypeID(player->field) == CONTROLLER_GRID) {
        GetPlayerGPositionPlusDirection(player, direction, &x, &y, &z);
        ConvGXZToVector(x, z, position);
        position->y = FIELD_GRID_TO_FX32(y);
    } else {
        FieldRailSystem *rail = FieldNoGridMapper_GetRailSystem(Field_GetNoGridMapper(player->field));
        fx32 step;

        GetActorRailPosition(actor, &railPosition);
        FieldRailSystem_GetLocationPosition(rail, &railPosition, &pos);
        RailActor_GetDrawOffsetByDirection(actor, direction, &directionVec);
        step = FieldRailSystem_GetUnitScale(rail);
        position->x = pos.x + FX_Mul(directionVec.x, step);
        position->y = pos.y + FX_Mul(directionVec.y, step);
        position->z = pos.z + FX_Mul(directionVec.z, step);
    }
}

void FieldPlayer_GetGPositionInFront(FieldPlayer *player, s16 *x, s16 *y, s16 *z) {
    GetPlayerGPositionPlusDirection(player, GetActorFaceDirection(FieldPlayer_GetActor(player)), x, y, z);
}

void FieldPlayer_GetMoveOffsetInDirection(FieldPlayer *player, u16 dir, VecFx32 *vec) {
    VecFx16 directionVec;
    FieldActor *actor = FieldPlayerCore_GetActor(player->core);

    if (Field_GetResolvedControllerTypeID(player->field) == CONTROLLER_GRID) {
        vec->y = 0;
        vec->x = GetDirectionVectorCompX(dir);
        vec->z = GetDirectionVectorCompZ(dir);
        vec->x = FIELD_GRID_TO_FX32(vec->x);
        vec->z = FIELD_GRID_TO_FX32(vec->z);
        VEC_Normalize(vec, vec);
    } else {
        RailActor_GetDrawOffsetByDirection(actor, dir, &directionVec);
        VEC_Set(vec, directionVec.x, directionVec.y, directionVec.z);
    }
}

u32 FieldPlayer_DeriveExState(FieldPlayer *player) {
    return FieldPlayerCore_DeriveExState(player->core);
}

BOOL FieldPlayer_WaitModelReady(FieldPlayer *player) {
    return FieldPlayerCore_WaitModelReady(player->core);
}

// Whether the player can start surfing onto the tile in the direction: they aren't surfing or diving, the tiles allow
// it, and the water is level with them or less than SURF_HEIGHT_MAX below
BOOL CheckSurfHeightAllow(FieldPlayer *player, u32 direction) {
    fx32 height;
    fx32 frontHeight;
    u32 tileUnder;
    u32 exState = FieldPlayer_GetExState(player);

    if (exState == FIELD_PLAYER_EXSTATE_SURF || exState == FIELD_PLAYER_EXSTATE_DIVE) {
        return FALSE;
    }
    tileUnder = FieldPlayer_GetTileTypeInDirectionEx(player, PLAYER_DIRECTION_NONE, &height);
    if (!CheckSurfBeginTiles(tileUnder, FieldPlayer_GetTileTypeInDirectionEx(player, direction, &frontHeight))) {
        return FALSE;
    }
    height -= frontHeight;
    if (height < 0 || height >= SURF_HEIGHT_MAX) {
        return FALSE;
    }
    return TRUE;
}

BOOL CheckCanInteractWaterfall(FieldPlayer *player, u32 tileUnder, u32 tileInFront) {
    u32 exState = FieldPlayer_GetExState(player);

    if (MapTile_BlocksCollision(tileUnder) || exState != FIELD_PLAYER_EXSTATE_SURF) {
        return FALSE;
    }
    return IsTileWaterfall(GetTileClass(tileInFront));
}

void FieldPlayer_InterruptCatwalkBalance(FieldPlayer *player, BOOL keep) {
    if (Field_GetResolvedControllerTypeID(player->field) == CONTROLLER_GRID) {
        FieldPlayerGrid_InterruptCatwalkBalance(player->grid, keep);
    }
}

void FieldPlayer_StopGridForcedMove(FieldPlayer *player) {
    if (Field_GetResolvedControllerTypeID(player->field) == CONTROLLER_GRID) {
        FieldPlayerGrid_StopForcedMove(player->grid);
    }
}

BOOL FieldPlayer_GetVerticalMoveOnlyFlag(FieldPlayer *player) {
    if (Field_GetResolvedControllerTypeID(player->field) == CONTROLLER_GRID) {
        return FieldPlayerGrid_GetVerticalMoveOnlyFlag(player->grid);
    }
    return FALSE;
}

void FieldPlayer_SetGridHopLanded(FieldPlayer *player) {
    if (Field_GetResolvedControllerTypeID(player->field) == CONTROLLER_GRID) {
        FieldPlayerGrid_SetVerticalMoveOnlyFlag(player->grid);
    }
}

BOOL FieldPlayer_CheckRunningShoesFlag(FieldPlayer *player) {
    EventWork *eventWork = GameData_GetEventWork(GSYS_GetGameData(FieldPlayer_GetGameSystem(player)));

    if (EventWork_FlagGet(eventWork, EVENT_FLAG_RUNNING_SHOES)) {
        return TRUE;
    }
    return FALSE;
}

void FieldPlayer_InitGrid(FieldPlayer *player, HeapID heapId) {
    player->grid = FieldPlayerGrid_Create(player->core, heapId);
}

void FieldPlayer_UpdateGridMovement(FieldPlayer *player, u32 pressedKeys, u32 heldKeys, u32 flags) {
    FieldPlayerGrid_UpdateMovement(player->grid, pressedKeys, heldKeys, flags);
}

void FieldPlayer_GetGPosition(FieldPlayer *player, s16 *x, s16 *y, s16 *z) {
    FieldActor *actor = FieldPlayerCore_GetActor(player->core);

    *x = GetGPositionX(actor);
    *y = FieldActor_GetGPositionY(actor);
    *z = GetGPositionZ(actor);
}

BOOL FieldPlayer_IsGridHopping(FieldPlayer *player) {
    if (Field_GetResolvedControllerTypeID(player->field) == CONTROLLER_GRID &&
        FieldPlayerGrid_IsCatwalkExiting(player->grid) == TRUE) {
        return TRUE;
    }
    return FALSE;
}

void FieldPlayer_FinishGridHop(FieldPlayer *player) {
    if (Field_GetResolvedControllerTypeID(player->field) == CONTROLLER_GRID &&
        FieldPlayerGrid_IsCatwalkExiting(player->grid) == TRUE) {
        FieldPlayerGrid_SanitizeHeightMismatch(player->grid);
    }
}

void FieldPlayer_CreateNoGrid(FieldPlayer *player, HeapID heapId) {
    player->noGrid = FieldPlayerRail_Create(player->core, heapId);
}

void FieldPlayer_UpdateRailMovement(FieldPlayer *player, u32 pressedKeys, u32 heldKeys) {
    FieldPlayerRail_UpdateMovement(player->noGrid, pressedKeys, heldKeys);
}

void FieldPlayer_AttachNoGridActor(FieldPlayer *player, const RailPosition *pos) {
    FieldPlayerRail_AttachActor(player->noGrid, pos);
}

void FieldPlayer_ResetNoGrid(FieldPlayer *player) {
    FieldPlayerRail_ClearRailWork(player->noGrid);
}

BOOL FieldPlayer_IsNoGridForcedMove(FieldPlayer *player) {
    return FieldPlayerRail_IsForcedMove(player->noGrid);
}

RailUnit *FieldPlayer_GetNoGridRailWork(FieldPlayer *player) {
    return FieldPlayerRail_GetRailWork(player->noGrid);
}

void FieldPlayer_SetRailPosition(FieldPlayer *player, const RailPosition *pos) {
    FieldPlayerRail_SetRailPosition(player->noGrid, pos);
}

void FieldPlayer_GetNoGridNextRailLocation(FieldPlayer *player, RailPosition *pos) {
    FieldPlayerCore_GetRailPosition(player->noGrid, pos);
}

void FieldPlayer_GetNoGridLocationByDirection(FieldPlayer *player, u16 dir, RailPosition *pos) {
    FieldPlayerRail_GetRailLocationByDirection(player->noGrid, dir, pos);
}

void FieldPlayer_GetRailWorldPosition(FieldPlayer *player, VecFx32 *pos) {
    FieldPlayerRail_GetWorldPosition(player->noGrid, pos);
}

FieldPlayerGrid *FieldPlayer_GetGrid(FieldPlayer *player) {
    return player->grid;
}
