// The ROM names this file fieldmap_ctrl_nogrid_work.c.
// The controller of the maps where the player moves on the rails, and the controller tables of the rail and hybrid
// maps. Function names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)
#include "types.h"
#include "field/actor/actor.h"
#include "field/camera/camera.h"
#include "field/map/map.h"
#include "field/map/map_control_hybrid.h"
#include "field/map/map_controller.h"
#include "field/map/map_no_grid_mapper.h"
#include "field/player/player.h"
#include "field/player/player_state.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "system/game/game_data.h"
#include "system/game/game_system.h"

typedef struct {
    FieldPlayer *player;
    u32 unk04;
} FieldMapControlNoGrid;

static void FieldMapControlNoGrid_Create(Field *field, VecFx32 *pos, u16 dir);
static void FieldMapControlNoGrid_Free(Field *field);
static void FieldMapControlNoGrid_Update(Field *field, VecFx32 *pos);
static VecFx32 *FieldMapControlNoGrid_GetPosition(Field *field);
static FieldMapControlNoGrid *FieldMapControlNoGrid_CreateWork(Field *field, HeapID heapId);
static void FieldMapControlNoGrid_FreeWork(FieldMapControlNoGrid *controller);
static void FieldMapControlNoGrid_MovePlayer(FieldMapControlNoGrid *controller);

const FieldMapControlVTable FIELD_MAP_CONTROL_NO_GRID = {
    FIELD_MAP_CONTROL_TYPE_NO_GRID, FieldMapControlNoGrid_Create,      FieldMapControlNoGrid_Update,
    FieldMapControlNoGrid_Free,     FieldMapControlNoGrid_GetPosition,
};

const FieldMapControlVTable FIELD_MAP_CONTROL_HYBRID = {
    FIELD_MAP_CONTROL_TYPE_HYBRID, FieldMapControlHybrid_Create,      FieldMapControlHybrid_Update,
    FieldMapControlHybrid_Free,    FieldMapControlHybrid_GetPosition,
};

static void FieldMapControlNoGrid_Create(Field *field, VecFx32 *pos, u16 dir) {
    FieldPlayer *player;

    Field_GetCameraSystem(field);
    Field_GetNoGridMapper(field);
    player = Field_GetPlayer(field);
    Field_SetController(field, FieldMapControlNoGrid_CreateWork(field, Field_GetHeapID(field)));
    Field_SetPlayerPositionPtr(field, GetMModelWPositionPtr(FieldPlayer_GetActor(player)));
    FieldPlayer_SetRailPosition(
        player, PlayerState_GetRailPosition(GameData_GetPlayerState(GSYS_GetGameData(Field_GetGameSystem(field)))));
    FieldPlayer_GetRailWorldPosition(player, pos);
    FieldPlayer_SetWPosition(player, pos);
    FieldPlayer_SetDirection(player, dir);
}

static void FieldMapControlNoGrid_Free(Field *field) {
    FieldMapControlNoGrid_FreeWork(Field_GetController(field));
}

static void FieldMapControlNoGrid_Update(Field *field, VecFx32 *pos) {
    FieldMapControlNoGrid_MovePlayer(Field_GetController(field));
}

static VecFx32 *FieldMapControlNoGrid_GetPosition(Field *field) {
    return GetMModelWPositionPtr(FieldPlayer_GetActor(Field_GetPlayer(field)));
}

static FieldMapControlNoGrid *FieldMapControlNoGrid_CreateWork(Field *field, HeapID heapId) {
    NoGridMapper *mapper = Field_GetNoGridMapper(field);
    FieldMapControlNoGrid *controller =
        GFL_HeapAllocate(heapId, sizeof(FieldMapControlNoGrid), TRUE, "fieldmap_ctrl_nogrid_work.c", 62);
    FieldPlayer *player = Field_GetPlayer(field);

    controller->player = player;
    FieldPlayer_CreateNoGrid(player, heapId);
    FieldNoGridMapper_SetCameraParent(mapper, FieldPlayer_GetNoGridRailWork(player));
    return controller;
}

static void FieldMapControlNoGrid_FreeWork(FieldMapControlNoGrid *controller) {
    GFL_HeapFree(controller);
}

static void FieldMapControlNoGrid_MovePlayer(FieldMapControlNoGrid *controller) {
    u32 pressedKeys = GCTX_HIDGetPressedKeys();
    u32 heldKeys = GCTX_HIDGetHeldKeys();

    FieldPlayer_UpdateRailMovement(controller->player, pressedKeys, heldKeys);
}
