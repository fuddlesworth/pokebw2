// The ROM names this file fieldmap_ctrl_grid.c.
// The controller of the maps where the player moves on the grid. Function names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)
#include "types.h"
#include "field/actor/actor.h"
#include "field/map/map.h"
#include "field/map/map_controller.h"
#include "field/player/player.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"

typedef struct {
    u16 heapId;
    Field *field;
    u32 unk08;
    BOOL updateDisable;
} FieldMapControlGrid;

static void FieldMapControlGrid_Create(Field *field, VecFx32 *pos, u16 dir);
static void FieldMapControlGrid_Free(Field *field);
static void FieldMapControlGrid_Update(Field *field, VecFx32 *pos);
static VecFx32 *FieldMapControlGrid_GetPosition(Field *field);

const FieldMapControlVTable FIELD_MAP_CONTROL_GRID = {
    FIELD_MAP_CONTROL_TYPE_GRID, FieldMapControlGrid_Create,      FieldMapControlGrid_Update,
    FieldMapControlGrid_Free,    FieldMapControlGrid_GetPosition,
};

static void FieldMapControlGrid_Create(Field *field, VecFx32 *pos, u16 dir) {
    HeapID heapId = Field_GetHeapID(field);
    FieldMapControlGrid *controller =
        GFL_HeapAllocate(heapId, sizeof(FieldMapControlGrid), TRUE, "fieldmap_ctrl_grid.c", 104);
    FieldPlayer *player;
    FieldActor *actor;

    controller->heapId = heapId;
    controller->field = field;
    player = Field_GetPlayer(field);
    actor = FieldPlayer_GetActor(player);
    CheckSetActorFaceDirection(actor, dir);
    FieldPlayer_InitGrid(player, heapId);
    Field_SetPlayerPositionPtr(field, GetMModelWPositionPtr(actor));
    Field_SetController(field, controller);
}

static void FieldMapControlGrid_Free(Field *field) {
    GFL_HeapFree(Field_GetController(field));
}

static void FieldMapControlGrid_Update(Field *field, VecFx32 *pos) {
    FieldMapControlGrid *controller = Field_GetController(field);
    FieldPlayer *player = Field_GetPlayer(field);

    if (!controller->updateDisable) {
        u32 pressedKeys = GCTX_HIDGetPressedKeys();
        u32 heldKeys = GCTX_HIDGetHeldKeys();
        u32 flags = 0;

        if (FieldPlayer_CheckRunningShoesFlag(player) == TRUE) {
            flags |= 1;
        }
        FieldPlayer_UpdateGridMovement(player, pressedKeys, heldKeys, flags);
    }
}

static VecFx32 *FieldMapControlGrid_GetPosition(Field *field) {
    return GetMModelWPositionPtr(FieldPlayer_GetActor(Field_GetPlayer(field)));
}

void FieldMapControlGrid_SetUpdateDisable(Field *field, BOOL disable) {
    FieldMapControlGrid *controller = Field_GetController(field);

    controller->updateDisable = disable;
}
