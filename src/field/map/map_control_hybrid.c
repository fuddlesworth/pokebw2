// The ROM names this file fieldmap_ctrl_hybrid.c.
#include "types.h"
#include "constants/obj_codes.h"
#include "field/actor/actor.h"
#include "field/camera/camera.h"
#include "field/map/map.h"
#include "field/map/map_attribute.h"
#include "field/map/map_control_hybrid.h"
#include "field/map/map_controller.h"
#include "field/map/map_no_grid_mapper.h"
#include "field/player/player.h"
#include "field/player/player_state.h"
#include "field/rail/rail_field_rail.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "nitro/fx.h"
#include "system/game/game_data.h"
#include "system/game/game_system.h"
#include "system/zone/zone_data.h"

// What FieldPlayer_GetMoveDirectionByKey returns when no direction is held
#define MOVE_DIRECTION_NONE 9

// The controller types
#define HYBRID_GRID 0
#define HYBRID_RAIL 1
// The type before the first is set
#define HYBRID_NONE 2

void FieldMapControlHybrid_ReplacePlayer(FieldMapControlHybrid *controller, Field *field);
void FieldMapControlHybrid_UpdateGrid(Field *field, FieldMapControlHybrid *controller);
void FieldMapControlHybrid_UpdateNoGrid(Field *field, FieldMapControlHybrid *controller);
void FieldMapControlHybrid_SwitchToNoGrid(Field *field, FieldMapControlHybrid *controller, u16 dir, BOOL keyDirection,
                                          const RailPosition *railPosition, u32 pressedKeys, u32 heldKeys);
void FieldMapControlHybrid_SwitchToGrid(Field *field, FieldMapControlHybrid *controller, u16 dir, BOOL keyDirection,
                                        const VecFx32 *pos, u32 pressedKeys, u32 heldKeys);
BOOL FieldMapControlHybrid_FindGridPosition(Field *field, FieldMapControlHybrid *controller, VecFx32 *pos, u16 dir);
BOOL FieldMapControlHybrid_FindRailLocation(Field *field, FieldMapControlHybrid *controller, RailPosition *railPosition,
                                            u16 dir);
void FieldMapControlHybrid_SetMode(Field *field, FieldMapControlHybrid *controller, u32 type, const void *pos, u16 dir,
                                   u16 anim, u16 step);

// The update of each controller type
static void (*sUpdateFuncs[2])(Field *field, FieldMapControlHybrid *controller) = {
    FieldMapControlHybrid_UpdateGrid,
    FieldMapControlHybrid_UpdateNoGrid,
};

// The player's actor on the grid, whose object code is filled in
static ZoneNPC sGridPlayer = { 0xff,   OBJ_CODE_HERO, MOVE_CODE_NONE, ACTOR_EVENT_TYPE_NONE, 0, 0, 0, 0, 0, 0,
                               0xffff, 0xffff,        FALSE };

u32 FieldMapControlHybrid_GetActiveTypeID(FieldMapControlHybrid *controller) {
    return controller->activeType;
}

// Moves the player to the other kind of movement where it stands, if it can
void FieldMapControlHybrid_ReplacePlayer(FieldMapControlHybrid *controller, Field *field) {
    u16 dir = GetActorFaceDirection(FieldPlayer_GetActor(controller->player));
    RailPosition railPosition;
    VecFx32 pos;

    if (controller->activeType == HYBRID_GRID) {
        if (FieldMapControlHybrid_FindRailLocation(field, controller, &railPosition, dir)) {
            FieldMapControlHybrid_SwitchToNoGrid(field, controller, dir, FALSE, &railPosition, 0, 0);
        }
    } else if (FieldMapControlHybrid_FindGridPosition(field, controller, &pos, dir)) {
        FieldMapControlHybrid_SwitchToGrid(field, controller, dir, FALSE, &pos, 0, 0);
    }
    controller->forcedMove = 0;
}

void FieldMapControlHybrid_Create(Field *field, VecFx32 *pos, u16 dir) {
    PlayerState *playerState = GameData_GetPlayerState(GSYS_GetGameData(Field_GetGameSystem(field)));
    HeapID heapId = Field_GetHeapID(field);
    FieldMapControlHybrid *controller =
        GFL_HeapAllocate(heapId, sizeof(FieldMapControlHybrid), TRUE, "fieldmap_ctrl_hybrid.c", 189);
    u32 isRail;
    FieldActor *actor;
    u16 step;
    u16 anim;
    RailPosition *railPosition;

    Field_SetController(field, controller);
    controller->player = Field_GetPlayer(field);
    isRail = PlayerState_IsRail(playerState);
    controller->activeType = HYBRID_NONE;
    actor = FieldPlayer_GetActor(controller->player);
    RailActorAnim_GetBillboardActorAnim(actor, &anim, &step);
    if (isRail == FALSE) {
        FieldPlayer_InitGrid(controller->player, heapId);
        FieldPlayer_CreateNoGrid(controller->player, heapId);
        FieldPlayer_SetDirection(controller->player, dir);
        FieldMapControlHybrid_SetMode(field, controller, isRail, pos, dir, anim, step);
    } else {
        railPosition = PlayerState_GetRailPosition(playerState);
        FieldPlayer_CreateNoGrid(controller->player, heapId);
        FieldPlayer_InitGrid(controller->player, heapId);
        FieldPlayer_SetDirection(controller->player, dir);
        FieldMapControlHybrid_SetMode(field, controller, isRail, railPosition, dir, anim, step);
    }
    Field_SetPlayerPositionPtr(field, GetMModelWPositionPtr(actor));
    FieldPlayer_GetWPosition(controller->player, pos);
}

void FieldMapControlHybrid_Free(Field *field) {
    GFL_HeapFree(Field_GetController(field));
}

void FieldMapControlHybrid_Update(Field *field, VecFx32 *pos) {
    FieldMapControlHybrid *controller = Field_GetController(field);

    sUpdateFuncs[controller->activeType](field, controller);
    FieldPlayer_GetWPosition(controller->player, pos);
}

VecFx32 *FieldMapControlHybrid_GetPosition(Field *field) {
    return GetMModelWPositionPtr(FieldPlayer_GetActor(Field_GetPlayer(field)));
}

// On the grid: walks onto a rail when the player walks against a wall from a rail's tile
void FieldMapControlHybrid_UpdateGrid(Field *field, FieldMapControlHybrid *controller) {
    u32 pressedKeys = GCTX_HIDGetPressedKeys();
    u32 heldKeys = GCTX_HIDGetHeldKeys();
    u32 flags = 0;
    FieldActor *actor = FieldPlayer_GetActor(controller->player);
    u16 dir = FieldPlayer_GetMoveDirectionByKey(controller->player, heldKeys);
    u32 tileUnder;
    u32 tileAhead;
    RailPosition railPosition;

    if ((IsAllActorActionCommandFinished(actor) == TRUE || FieldPlayer_CheckMoveBusy(controller->player) == TRUE) &&
        dir != MOVE_DIRECTION_NONE) {
        tileUnder = FieldPlayer_GetTileTypeUnder(controller->player);
        tileAhead = FieldPlayer_GetTileTypeInDirection(controller->player, dir);
        if (FieldRailTilemap_IsJumpStart(GetTileClass(tileUnder)) && MapTile_BlocksCollision(tileAhead) &&
            FieldMapControlHybrid_FindRailLocation(field, controller, &railPosition, dir)) {
            FieldMapControlHybrid_SwitchToNoGrid(field, controller, dir, TRUE, &railPosition, pressedKeys, heldKeys);
            return;
        }
    }
    if (FieldPlayer_CheckRunningShoesFlag(controller->player) == TRUE) {
        flags |= MOVE_FLAG_CAN_RUN;
    }
    FieldPlayer_UpdateGridMovement(controller->player, pressedKeys, heldKeys, flags);
}

// On a rail: steps off onto the grid the same way
void FieldMapControlHybrid_UpdateNoGrid(Field *field, FieldMapControlHybrid *controller) {
    u32 pressedKeys = GCTX_HIDGetPressedKeys();
    u32 heldKeys = GCTX_HIDGetHeldKeys();
    FieldActor *actor = FieldPlayer_GetActor(controller->player);
    u16 dir;
    BOOL keyDirection;
    u32 tileUnder;
    u32 tileAhead;
    VecFx32 pos;

    if (controller->forcedMove == 0) {
        dir = FieldPlayer_GetMoveDirectionByKey(controller->player, heldKeys);
        keyDirection = TRUE;
    } else {
        dir = GetActorMotionDirection(actor);
        keyDirection = FALSE;
    }
    if ((IsAllActorActionCommandFinished(actor) == TRUE || FieldPlayer_CheckMoveBusy(controller->player) == TRUE) &&
        dir != MOVE_DIRECTION_NONE) {
        tileUnder = FieldPlayer_GetTileTypeUnder(controller->player);
        tileAhead = FieldPlayer_GetTileTypeInDirection(controller->player, dir);
        if (FieldRailTilemap_IsJumpStart(GetTileClass(tileUnder)) && MapTile_BlocksCollision(tileAhead) &&
            FieldMapControlHybrid_FindGridPosition(field, controller, &pos, dir)) {
            FieldMapControlHybrid_SwitchToGrid(field, controller, dir, keyDirection, &pos, pressedKeys, heldKeys);
            controller->forcedMove = 0;
            return;
        }
    }
    controller->forcedMove = FieldPlayer_IsNoGridForcedMove(controller->player);
    FieldPlayer_UpdateRailMovement(controller->player, pressedKeys, heldKeys);
}

void FieldMapControlHybrid_SwitchToNoGrid(Field *field, FieldMapControlHybrid *controller, u16 dir, BOOL keyDirection,
                                          const RailPosition *railPosition, u32 pressedKeys, u32 heldKeys) {
    FieldActor *actor = FieldPlayer_GetActor(controller->player);
    u16 step;
    u16 anim;

    RailActorAnim_GetBillboardActorAnim(actor, &anim, &step);
    FieldPlayer_UpdateGridMovement(controller->player, 0, 0, 0);
    if (!keyDirection) {
        dir = GetActorFaceDirection(actor);
    }
    FieldMapControlHybrid_SetMode(field, controller, HYBRID_RAIL, railPosition, dir, anim, step);
    FieldPlayer_UpdateRailMovement(controller->player, pressedKeys, heldKeys);
}

void FieldMapControlHybrid_SwitchToGrid(Field *field, FieldMapControlHybrid *controller, u16 dir, BOOL keyDirection,
                                        const VecFx32 *pos, u32 pressedKeys, u32 heldKeys) {
    u32 flags = 0;
    FieldActor *actor = FieldPlayer_GetActor(controller->player);
    u16 step;
    u16 anim;

    RailActorAnim_GetBillboardActorAnim(actor, &anim, &step);
    FieldPlayer_UpdateRailMovement(controller->player, 0, 0);
    if (!keyDirection) {
        dir = GetActorFaceDirection(actor);
    }
    FieldMapControlHybrid_SetMode(field, controller, HYBRID_GRID, pos, dir, anim, step);
    if (FieldPlayer_CheckRunningShoesFlag(controller->player) == TRUE) {
        flags |= MOVE_FLAG_CAN_RUN;
    }
    FieldPlayer_UpdateGridMovement(controller->player, pressedKeys, heldKeys, flags);
}

// Whether the grid tile in the direction is free, with the player's position
BOOL FieldMapControlHybrid_FindGridPosition(Field *field, FieldMapControlHybrid *controller, VecFx32 *pos, u16 dir) {
    FieldG3DMapper *mapper = Field_GetG3DMapper(field);
    VecFx32 ahead;

    FieldPlayer_GetWPosition(controller->player, pos);
    ahead = *pos;
    ExpandVecInGridDirection(dir, &ahead, FX32_CONST(16));
    if (!MapTile_BlocksCollision(GetTileTypeAtPosition(mapper, &ahead))) {
        return TRUE;
    }
    return FALSE;
}

// Whether there is a rail where the player stands, and where on it
BOOL FieldMapControlHybrid_FindRailLocation(Field *field, FieldMapControlHybrid *controller, RailPosition *railPosition,
                                            u16 dir) {
    FieldRailSystem *rail = FieldNoGridMapper_GetRailSystem(Field_GetNoGridMapper(field));
    VecFx32 hit;
    VecFx32 pos;
    VecFx32 top;
    RailPosition found;
    RailPosition next;
    BOOL result;

    FieldPlayer_GetWPosition(controller->player, &pos);
    top.x = pos.x;
    top.y = pos.y + FX32_CONST(4);
    top.z = pos.z;
    pos.y -= FX32_CONST(4);
    result = CalculateRailCurves(rail, &pos, &top, &found, &hit);
    if (result) {
        result = FieldRailSystem_TryStepLocation(rail, &found, ConvDirectionToRailDirection(dir), &next);
    }
    *railPosition = found;
    return result;
}

// Switches the player to the controller type at the position, a VecFx32 for the grid and a RailPosition for a rail
void FieldMapControlHybrid_SetMode(Field *field, FieldMapControlHybrid *controller, u32 type, const void *pos, u16 dir,
                                   u16 anim, u16 step) {
    NoGridMapper *mapper = Field_GetNoGridMapper(field);
    FieldCamera *camera = Field_GetCameraSystem(field);
    FieldActor *actor;
    const VecFx32 *vec;
    VecFx32 position;

    if (controller->activeType == type) {
        return;
    }
    actor = FieldPlayer_GetActor(controller->player);
    if (FieldActor_CheckActionCommandSet(actor)) {
        FieldActor_FreeActionCommand(actor);
    }
    if (type == HYBRID_GRID) {
        vec = pos;
        position = *vec;
        sGridPlayer.modelId = FieldActor_GetObjCode(actor);
        FieldPlayer_ResetNoGrid(controller->player);
        FieldActor_Transplant(actor, &sGridPlayer);
        SetActorGPosition(actor, FX_Whole(position.x) / 16, FX_Whole(position.y) / 16, FX_Whole(position.z) / 16, dir);
        CopyActorWPosition(actor, &position);
        FieldPlayer_SetWPosition(controller->player, &position);
        FieldNoGridMapper_ClearCameraParent(mapper);
        FieldCamera_ChangeTransformType(camera, 0);
        FieldCamera_ResetBind(camera);
        FieldCamera_LoadDefaults(camera);
    } else {
        FieldPlayer_AttachNoGridActor(controller->player, pos);
        FieldNoGridMapper_SetCameraParent(mapper, FieldPlayer_GetNoGridRailWork(controller->player));
        FieldCamera_EnableDelay(camera);
    }
    CheckSetActorFaceDirection(actor, dir);
    SetActorMotionDirection(actor, dir);
    RailActorAnim_SetBillboardActorAnim(actor, anim, step);
    controller->activeType = type;
}
