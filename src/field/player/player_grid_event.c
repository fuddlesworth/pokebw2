// The ROM names this file field_player_grid_event.c.
// The events of the grid player's moves into objects: pushing a Strength boulder, and the TCBs that carry the player
// up and down a waterfall and onto the water to Surf.
// Names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0).
// Additional helper and table names are our descriptive guesses.
#include "types.h"
#include "constants/obj_codes.h"
#include "constants/sound.h"
#include "field/actor/actor.h"
#include "field/actor/actor_action_command.h"
#include "field/effect/effect.h"
#include "field/encounter/encounter.h"
#include "field/field_grid.h"
#include "field/map/map.h"
#include "field/map/map_attribute.h"
#include "field/map/map_tcb_camera_zoom.h"
#include "field/player/player.h"
#include "field/player/player_core.h"
#include "field/player/player_grid.h"
#include "field/player/player_grid_event.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "nitro/fx.h"
#include "system/game/game_event.h"
#include "system/player/player_action_perms.h"
#include "system/sound/sound_system.h"

typedef struct {
    FieldPlayerGrid *grid;
    u16 dir;
    // Whether the boulder falls into a hole at the end of the push
    u16 fillsHole;
    s16 counter;
    fx32 height;
    VecFx32 offset;
    FieldActor *rock;
    FieldActor *player;
} StrengthRockPushEvent;

typedef struct {
    u16 state;
    s16 counter;
    u16 finished;
    u16 dir;
    u16 onSurfEdge;
    Field *field;
    FieldPlayer *player;
    FieldPlayerGrid *grid;
} SurfTCB;

typedef struct {
    // Set when the player goes up the fall, or else down
    u16 up;
    s16 state;
    u16 dir;
    u16 finished;
    u16 counter;
    u32 unk0C;
    fx32 accel;
    u32 unk14;
    VecFx32 shake;
    VecFx32 dest;
    fx32 stepX;
    fx32 stepY;
    fx32 stepZ;
    FieldPlayer *player;
    Field *field;
    FieldPlayerGrid *grid;
    FieldEffectTask *splash;
} WaterfallTCB;

static FieldActor *FieldPlayerGrid_FindFrontActor(FieldPlayerGrid *grid, u16 dir);
static GameEvent *FieldPlayerGrid_CheckObjContactEventCore(FieldPlayerGrid *grid, u16 dir, u32 flags);
static u32 StrengthRockSpaceCheck(FieldActor *rock, u16 dir, FieldG3DMapper *mapper);
static GameEvent *FieldPlayerGrid_CheckStrengthRockPushEvent(FieldPlayerGrid *grid, u16 dir, u32 contType);
static GameEvent *EventStrengthRockPush_Create(FieldPlayerGrid *grid, u16 dir, FieldActor *rock, BOOL fillsHole);
static GameEventReturnCode EventStrengthRockPush_Callback(GameEvent *event, u32 *state, void *data);
static void FieldSurfTCB_Callback(TCB *tcb, void *work);
static void FieldWaterfallTCB_Callback(TCB *tcb, void *work);
static void Waterfall_SetShakeOffset(FieldActor *actor, const VecFx32 *shake);
static BOOL FieldPlayerGrid_JumpUpStart(WaterfallTCB *waterfall);
static BOOL FieldPlayerGrid_JumpUpApproach(WaterfallTCB *waterfall);
static BOOL FieldPlayerGrid_JumpUpRise(WaterfallTCB *waterfall);
static BOOL FieldPlayerGrid_JumpUpArc(WaterfallTCB *waterfall);
static BOOL FieldPlayerGrid_JumpUpLand(WaterfallTCB *waterfall);
static BOOL FieldPlayerGrid_JumpUpWaitEffect(WaterfallTCB *waterfall);
static void FieldPlayerGrid_UpdateJumpDown(WaterfallTCB *waterfall);

static BOOL (*const WATERFALL_UP_HANDLERS[6])(WaterfallTCB *) = {
    FieldPlayerGrid_JumpUpStart, FieldPlayerGrid_JumpUpApproach, FieldPlayerGrid_JumpUpRise,
    FieldPlayerGrid_JumpUpArc,   FieldPlayerGrid_JumpUpLand,     FieldPlayerGrid_JumpUpWaitEffect,
};

GameEvent *FieldPlayerGrid_CheckObjContactEvent(FieldPlayerGrid *grid, u32 pressedKeys, u32 heldKeys, u32 flags) {
    GameEvent *event;
    u16 dir;
    FieldPlayerCore *core = FieldPlayerGrid_GetPlayerCore(grid);

    FieldPlayerGrid_GetPlayerActor(grid);
    dir = FieldPlayerCore_GetMoveDirectionByKey(core, heldKeys);
    if (!FieldPlayerGrid_IsActionCommandFinished(grid, dir)) {
        return NULL;
    }
    event = FieldPlayerGrid_CheckObjContactEventCore(grid, dir, flags);
    if (event != NULL) {
        return event;
    }
    return NULL;
}

static GameEvent *FieldPlayerGrid_CheckObjContactEventCore(FieldPlayerGrid *grid, u16 dir, u32 flags) {
    GameEvent *event = NULL;
    u32 contType = FieldPlayerGrid_GetMoveDirectionContType(grid, dir);

    if (flags & OBJ_CONTACT_STRENGTH) {
        event = FieldPlayerGrid_CheckStrengthRockPushEvent(grid, dir, contType);
    }
    return event;
}

// What the tiles in front of a boulder are: free, blocked by one that isn't a hole, partly holes, or all holes
enum {
    STRENGTH_ROCK_SPACE_FREE,
    STRENGTH_ROCK_SPACE_BLOCKED,
    STRENGTH_ROCK_SPACE_PART_HOLE,
    STRENGTH_ROCK_SPACE_HOLE,
};

static u32 StrengthRockSpaceCheck(FieldActor *rock, u16 dir, FieldG3DMapper *mapper) {
    VecFx32 pos;
    VecFx32 tilePosition;
    u32 tileType;
    u32 tileClass;
    u8 width;
    u8 j;
    BOOL hasFree;
    BOOL hasHole;
    u8 i;
    u8 height;

    CopyActorWPosition(rock, &pos);
    ExpandVecInGridDirection(dir, &pos, FX32_CONST(16));
    width = GetActorCollWidth(rock);
    height = GetActorCollHeight(rock);
    hasFree = FALSE;
    hasHole = FALSE;
    for (i = 0; i < height; i++, pos.z -= FX32_CONST(16)) {
        tilePosition = pos;
        for (j = 0; j < width; j++, tilePosition.x += FX32_CONST(16)) {
            tileType = GetTileTypeAtPosition(mapper, &tilePosition);
            tileClass = GetTileClass(tileType);
            if (MapTile_BlocksCollision(tileType)) {
                if (!MapTile_IsStrengthHole(tileClass)) {
                    return STRENGTH_ROCK_SPACE_BLOCKED;
                }
                hasHole = TRUE;
            } else {
                hasFree = TRUE;
            }
        }
    }
    if (hasHole == TRUE) {
        if (hasFree == FALSE) {
            return STRENGTH_ROCK_SPACE_HOLE;
        } else {
            return STRENGTH_ROCK_SPACE_PART_HOLE;
        }
    }
    return STRENGTH_ROCK_SPACE_FREE;
}

static GameEvent *FieldPlayerGrid_CheckStrengthRockPushEvent(FieldPlayerGrid *grid, u16 dir, u32 contType) {
    FieldActor *rock;
    u32 space;
    u32 coll;
    BOOL fillsHole;

    if (contType == MOVE_DIRECTION_CONT_MOVE) {
        rock = FieldPlayerGrid_FindFrontActor(grid, dir);
        if (rock != NULL && IsNPCStrengthRock(FieldActor_GetObjCode(rock)) == TRUE) {
            space = StrengthRockSpaceCheck(
                rock, dir, Field_GetG3DMapper(FieldPlayerCore_GetField(FieldPlayerGrid_GetPlayerCore(grid))));
            coll = ActorRouteCollCheckOneTileInDirection(rock, dir) & ~ACTOR_COLL_WALK_AREA;
            if ((coll & ACTOR_COLL_BLOCKED) &&
                (space == STRENGTH_ROCK_SPACE_PART_HOLE || space == STRENGTH_ROCK_SPACE_HOLE)) {
                coll &= ~ACTOR_COLL_BLOCKED;
            }
            if (coll == 0) {
                fillsHole = FALSE;
                if (space == STRENGTH_ROCK_SPACE_HOLE) {
                    fillsHole = TRUE;
                }
                return EventStrengthRockPush_Create(grid, dir, rock, fillsHole);
            }
        }
    }
    return NULL;
}

static GameEvent *EventStrengthRockPush_Create(FieldPlayerGrid *grid, u16 dir, FieldActor *rock, BOOL fillsHole) {
    FieldPlayerCore *core = FieldPlayerGrid_GetPlayerCore(grid);
    GameEvent *event = GameEvent_Create(FieldPlayerCore_GetGameSystem(core), NULL, EventStrengthRockPush_Callback,
                                        sizeof(StrengthRockPushEvent));
    StrengthRockPushEvent *push = GameEvent_GetData(event);

    MI_CpuFill8(push, 0, sizeof(StrengthRockPushEvent));
    push->grid = grid;
    push->dir = dir;
    push->fillsHole = fillsHole;
    push->rock = rock;
    push->player = FieldPlayerCore_GetActor(core);
    return event;
}

// The steps of a boulder's push: push it a tile, then let it fall into the hole if it fills one, and shake it until it
// settles there
enum {
    STRENGTH_PUSH_STATE_START,
    STRENGTH_PUSH_STATE_WAIT_PUSH,
    STRENGTH_PUSH_STATE_FALL,
    STRENGTH_PUSH_STATE_SETTLE,
    STRENGTH_PUSH_STATE_END,
};

static GameEventReturnCode EventStrengthRockPush_Callback(GameEvent *event, u32 *state, void *data) {
    StrengthRockPushEvent *push = data;
    VecFx32 holePosition;
    VecFx32 fallPosition;
    VecFx32 settlePosition;

    switch (*state) {
    case STRENGTH_PUSH_STATE_START:
        if (!IsAllActorActionCommandFinished(push->rock)) {
            break;
        }
        if (!IsAllActorActionCommandFinished(push->player) && !FieldPlayerGrid_StopTurnOrBlocked(push->grid)) {
            break;
        }
        FieldActor_SetActionCommand(push->rock, GetActionCommandForDirection(push->dir, ACTION_COMMAND_WALK_16F));
        FieldActor_SetActionCommand(push->player, GetActionCommandForDirection(push->dir, ACTION_COMMAND_STAY_WALK_8F));
        GFL_SoundSEPlay(SEQ_SE_FLD_03);
        (*state)++;
        break;
    case STRENGTH_PUSH_STATE_WAIT_PUSH:
        if (!FieldActor_CheckActionCommandEnd(push->rock)) {
            break;
        }
        if (!FieldActor_CheckActionCommandEnd(push->player)) {
            break;
        }
        if (push->fillsHole == FALSE) {
            *state = STRENGTH_PUSH_STATE_END;
            break;
        }
        CopyActorWPosition(push->rock, &holePosition);
        GetHeightFromMap(push->rock, &holePosition, &push->height);
        if (FieldActor_GetObjCode(push->rock) == OBJ_CODE_STRENGTH_ROCK) {
            push->height -= FX32_CONST(14);
        } else {
            push->height -= FX32_CONST(26);
        }
        FieldActor_SetHeightCalculationDisabled(push->rock, TRUE);
        SetActorCollisionEnabled(push->rock, FALSE);
        GFL_SoundSEPlay(SEQ_SE_FLD_04);
        (*state)++;
        break;
    case STRENGTH_PUSH_STATE_FALL:
        CopyActorWPosition(push->rock, &fallPosition);
        if (push->height < fallPosition.y) {
            fallPosition.y -= FX32_CONST(4);
            if (push->height > fallPosition.y) {
                fallPosition.y = push->height;
            }
        } else if (push->height > fallPosition.y) {
            fallPosition.y += FX32_CONST(4);
            if (push->height < fallPosition.y) {
                fallPosition.y = push->height;
            }
        }
        SetActorWPositionValue(push->rock, &fallPosition);
        if (push->height == fallPosition.y) {
            push->offset.y = FX32_CONST(2);
            (*state)++;
        }
        break;
    case STRENGTH_PUSH_STATE_SETTLE:
        FieldActor_SetOuterDrawOffset(push->rock, &push->offset);
        push->offset.y = -push->offset.y;
        push->counter++;
        if (push->counter & 4) {
            if (push->offset.y < 0) {
                push->offset.y += FX32_CONST(1);
            } else if (push->offset.y > 0) {
                push->offset.y -= FX32_CONST(1);
            }
        }
        if (push->offset.y == 0) {
            CopyActorWPosition(push->rock, &settlePosition);
            SetActorWPositionAll(push->rock, &settlePosition, push->dir);
            FieldActor_SetOuterDrawOffset(push->rock, &push->offset);
            SaveActorStrengthRockPosition(push->rock);
            (*state)++;
        }
        break;
    case STRENGTH_PUSH_STATE_END:
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

TCB *FieldSurfTCB_Create(FieldPlayer *player, u32 direction, u32 tileType, HeapID heapId) {
    SurfTCB *surf = GFL_HeapAllocate(HEAPID_TAIL(heapId), sizeof(SurfTCB), TRUE, "field_player_grid_event.c", 486);

    surf->field = FieldPlayer_GetField(player);
    surf->dir = direction;
    surf->player = player;
    surf->grid = FieldPlayer_GetGrid(player);
    if (MapTile_IsSurfEdge(GetTileClass(tileType)) == TRUE) {
        surf->onSurfEdge = TRUE;
    }
    return GFL_TCBManagerAddTask(Field_GetTCBManager(surf->field), FieldSurfTCB_Callback, surf, 0);
}

BOOL FieldSurfTCB_CheckEnd(TCB *tcb) {
    SurfTCB *surf = GFL_TCBGetData(tcb);

    return surf->finished;
}

void FieldSurfTCB_Free(TCB *tcb) {
    GFL_HeapFree(GFL_TCBGetData(tcb));
    GFL_TCBRemove(tcb);
}

// The steps of the surf: put the Pokémon on the water, wait, jump onto it, change to the surfing form, and stay done
enum {
    SURF_STATE_START,
    SURF_STATE_WAIT,
    SURF_STATE_JUMP,
    SURF_STATE_WAIT_JUMP,
    SURF_STATE_FORM_CHANGE,
    SURF_STATE_END,
};

static void FieldSurfTCB_Callback(TCB *tcb, void *work) {
    SurfTCB *surf = work;
    FieldActor *actor = FieldPlayer_GetActor(surf->player);
    u16 dir;
    u16 actionCommand;
    fx32 height;
    fx32 distance;
    VecFx32 pos;
    s16 gridPosition[3];
    s16 gx;
    s16 gz;
    FieldEffectTask *task;
    EncounterSystem *encounter;

    switch (surf->state) {
    case SURF_STATE_START:
        dir = GetActorFaceDirection(actor);
        gx = GetGPositionX(actor);
        gz = GetGPositionZ(actor);
        CopyActorWPosition(actor, &pos);
        ConvGXZToVector(gx, gz, &pos);
        distance = FX32_CONST(16);
        if (surf->onSurfEdge == TRUE) {
            distance *= 2;
        }
        ExpandVecInGridDirection(dir, &pos, distance);
        height = 0;
        GetHeightFromMap(actor, &pos, &height);
        pos.y = height;
        task = FieldEffectSurfPokemon_Start(Field_GetFieldEffects(surf->field), dir, &pos, actor,
                                            SURF_POKEMON_FOLLOW_NONE);
        FieldPlayer_SetRideEffect(surf->player, task);
        encounter = Field_GetEncounterSystem(surf->field);
        gridPosition[0] = FIELD_POSITION_TO_GRID(pos.x);
        gridPosition[1] = FIELD_POSITION_TO_GRID(pos.y);
        gridPosition[2] = FIELD_POSITION_TO_GRID(pos.z);
        if (EncounterState_CheckSpecialEncounterPosition(encounter, gridPosition)) {
            EffectEncounter_SetEffectHidden(encounter, TRUE);
        }
        surf->state++;
        break;
    case SURF_STATE_WAIT:
        surf->counter++;
        if (surf->counter > 15) {
            surf->state++;
        }
        break;
    case SURF_STATE_JUMP:
        dir = GetActorFaceDirection(actor);
        actionCommand = GetActionCommandForDirection(dir, ACTION_COMMAND_JUMP_1);
        if (surf->onSurfEdge == TRUE) {
            actionCommand = GetActionCommandForDirection(dir, ACTION_COMMAND_JUMP_2);
        }
        FieldActor_SetActionCommand(actor, actionCommand);
        surf->state++;
        break;
    case SURF_STATE_WAIT_JUMP:
        if (!FieldActor_CheckActionCommandEnd(actor)) {
            break;
        }
        FieldActor_EndActionCommand(actor);
        FieldEffectSurfPokemon_SetFollowMode(FieldPlayer_GetRideEffect(surf->player), SURF_POKEMON_FOLLOW_BOB);
        FieldPlayer_SetSpecialSequence(surf->player, 4);
        surf->state++;
        // fall through
    case SURF_STATE_FORM_CHANGE:
        if (FieldPlayer_StepFormChange(surf->player) == TRUE) {
            FieldPlayer_SetGridHopLanded(surf->player);
            surf->finished = TRUE;
            surf->state++;
        }
        break;
    case SURF_STATE_END:
        break;
    }
}

TCB *FieldWaterfallTCB_Create(FieldPlayer *player, u32 direction, u32 param, HeapID heapId) {
    WaterfallTCB *waterfall =
        GFL_HeapAllocate(HEAPID_TAIL(heapId), sizeof(WaterfallTCB), TRUE, "field_player_grid_event.c", 691);
    FieldActor *actor;
    VecFx32 pos;
    VecFx32 ahead;
    fx32 height;

    waterfall->dir = direction;
    waterfall->player = player;
    waterfall->field = FieldPlayer_GetField(player);
    actor = FieldPlayer_GetActor(player);
    CopyActorWPosition(actor, &pos);
    ahead = pos;
    ExpandVecInGridDirection(waterfall->dir, &ahead, FX32_CONST(32));
    GetHeightFromMap(actor, &ahead, &height);
    if (height > pos.y) {
        waterfall->up = TRUE;
    }
    waterfall->grid = FieldPlayer_GetGrid(waterfall->player);
    return GFL_TCBManagerAddTask(Field_GetTCBManager(waterfall->field), FieldWaterfallTCB_Callback, waterfall, 0);
}

BOOL FieldWaterfallTCB_CheckEnd(TCB *tcb) {
    WaterfallTCB *waterfall = GFL_TCBGetData(tcb);

    return waterfall->finished;
}

void FieldWaterfallTCB_Free(TCB *tcb) {
    GFL_HeapFree(GFL_TCBGetData(tcb));
    GFL_TCBRemove(tcb);
}

static void Waterfall_SetShakeOffset(FieldActor *actor, const VecFx32 *shake) {
    VecFx32 offset = *shake;

    offset.y += FX32_CONST(1);
    offset.z += FX32_CONST(5);
    FieldActor_SetOuterDrawOffset(actor, &offset);
}

static BOOL FieldPlayerGrid_JumpUpStart(WaterfallTCB *waterfall) {
    FieldActor *actor = FieldPlayer_GetActor(waterfall->player);
    VecFx32 pos;
    VecFx32 positionA;
    VecFx32 positionB;
    VecFx32 positionC;
    FieldEffectTask *task;
    FieldEffects *effects;
    u32 kind;
    u32 effectId;

    FieldActor_SetHeightCalculationDisabled(actor, TRUE);
    CopyActorWPosition(actor, &pos);
    positionA = pos;
    positionB = positionA;
    positionC = positionA;
    ExpandVecInGridDirection(waterfall->dir, &positionB, FX32_CONST(16));
    ExpandVecInGridDirection(waterfall->dir, &positionC, FX32_CONST(32));
    ConvGXZToVector(FIELD_POSITION_TO_GRID(positionB.x), FIELD_POSITION_TO_GRID(positionB.z), &positionB);
    ConvGXZToVector(FIELD_POSITION_TO_GRID(positionC.x), FIELD_POSITION_TO_GRID(positionC.z), &waterfall->dest);
    waterfall->dest = positionC;
    GetHeightFromMap(actor, &positionC, &waterfall->dest.y);
    waterfall->stepX = (positionB.x - pos.x) / 2 / 16;
    waterfall->stepZ = (positionB.z - pos.z) / 2 / 16;
    waterfall->stepY = FX32_CONST(6);
    waterfall->shake.y = FX32_ONE;
    task = FieldPlayer_GetRideEffect(waterfall->player);
    FieldEffectSurfPokemon_SetFollowMode(task, SURF_POKEMON_FOLLOW_KEEP_OFFSET);
    kind = 1;
    if (waterfall->dir == DIR_LEFT || waterfall->dir == DIR_RIGHT) {
        kind = 3;
    }
    effects = Field_GetFieldEffects(waterfall->field);
    effectId = FIELD_EFFECT_SURF_POKEMON_SPLASH;
    FieldEffects_Load(effects, &effectId, 1);
    waterfall->splash = FieldEffectSurfPokemonSplash_StartOnEffect(effects, kind, task);
    FieldCameraZoomTCB_Create(waterfall->field, 16, FX32_CONST(32));
    GFL_SoundSEPlay(SEQ_SE_FLD_81);
    waterfall->state++;
    return TRUE;
}

static BOOL FieldPlayerGrid_JumpUpApproach(WaterfallTCB *waterfall) {
    FieldActor *actor = FieldPlayer_GetActor(waterfall->player);
    VecFx32 pos;
    FieldEffectTask *task;
    u32 kind;

    CopyActorWPosition(actor, &pos);
    pos.x += waterfall->stepX;
    pos.z += waterfall->stepZ;
    SetActorWPositionValue(actor, &pos);
    waterfall->shake.y = -waterfall->shake.y;
    waterfall->counter++;
    if (waterfall->counter >= 16) {
        waterfall->counter = 0;
        waterfall->shake.y = 0;
        waterfall->state++;
        FieldEffects_DeleteObject(waterfall->splash);
        task = FieldPlayer_GetRideEffect(waterfall->player);
        kind = 2;
        if (waterfall->dir == DIR_LEFT || waterfall->dir == DIR_RIGHT) {
            kind = 2;
        }
        waterfall->splash =
            FieldEffectSurfPokemonSplash_StartOnEffect(Field_GetFieldEffects(waterfall->field), kind, task);
    }
    Waterfall_SetShakeOffset(actor, &waterfall->shake);
    return FALSE;
}

static BOOL FieldPlayerGrid_JumpUpRise(WaterfallTCB *waterfall) {
    FieldActor *actor = FieldPlayer_GetActor(waterfall->player);
    VecFx32 pos;

    CopyActorWPosition(actor, &pos);
    pos.y += waterfall->stepY;
    if (pos.y >= waterfall->dest.y) {
        pos.y = waterfall->dest.y;
        waterfall->state++;
        waterfall->stepX = (waterfall->dest.x - pos.x) / 16;
        waterfall->stepZ = (waterfall->dest.z - pos.z) / 16;
        waterfall->accel = -0x8000;
        waterfall->stepY = FX32_CONST(6);
        waterfall->accel = waterfall->accel / 11;
        FieldCameraZoomTCB_Create(waterfall->field, 16, -0x8000 * 4);
        FieldEffects_DeleteObject(waterfall->splash);
    }
    SetActorWPositionValue(actor, &pos);
    return FALSE;
}

static BOOL FieldPlayerGrid_JumpUpArc(WaterfallTCB *waterfall) {
    FieldActor *actor = FieldPlayer_GetActor(waterfall->player);
    VecFx32 pos;

    CopyActorWPosition(actor, &pos);
    if (pos.x < waterfall->dest.x) {
        pos.x += waterfall->stepX;
        if (pos.x > waterfall->dest.x) {
            pos.x = waterfall->dest.x;
        }
    } else {
        pos.x += waterfall->stepX;
        if (pos.x < waterfall->dest.x) {
            pos.x = waterfall->dest.x;
        }
    }
    if (pos.z < waterfall->dest.z) {
        pos.z += waterfall->stepZ;
        if (pos.z > waterfall->dest.z) {
            pos.z = waterfall->dest.z;
        }
    } else {
        pos.z += waterfall->stepZ;
        if (pos.z < waterfall->dest.z) {
            pos.z = waterfall->dest.z;
        }
    }
    pos.y += waterfall->stepY;
    waterfall->stepY += waterfall->accel;
    waterfall->counter++;
    if (waterfall->counter >= 16) {
        pos = waterfall->dest;
        waterfall->shake.x = 0;
        waterfall->shake.y = 0;
        waterfall->shake.z = 0;
        waterfall->state++;
    }
    SetActorWPositionValue(actor, &pos);
    Waterfall_SetShakeOffset(actor, &waterfall->shake);
    return FALSE;
}

static BOOL FieldPlayerGrid_JumpUpLand(WaterfallTCB *waterfall) {
    FieldActor *actor = FieldPlayer_GetActor(waterfall->player);
    FieldEffectTask *task;

    FieldActor_SetHeightCalculationDisabled(actor, FALSE);
    SetActorWPositionAll(actor, &waterfall->dest, waterfall->dir);
    task = FieldPlayer_GetRideEffect(waterfall->player);
    FieldEffectSurfPokemon_SetFollowMode(task, SURF_POKEMON_FOLLOW_BOB);
    waterfall->splash = FieldEffectSurfPokemonSplash_StartOnEffect(Field_GetFieldEffects(waterfall->field), 0, task);
    GFL_SoundSEPlay(SEQ_SE_FLD_83);
    waterfall->state++;
    return FALSE;
}

static BOOL FieldPlayerGrid_JumpUpWaitEffect(WaterfallTCB *waterfall) {
    FieldEffects *effects;

    if (waterfall->splash != NULL && FieldEffectSurfPokemonSplash_IsFinished(waterfall->splash) == TRUE) {
        effects = Field_GetFieldEffects(waterfall->field);
        FieldEffects_DeleteObject(waterfall->splash);
        FieldEffects_FreeEffect(effects, FIELD_EFFECT_SURF_POKEMON_SPLASH);
        FieldPlayer_SetGridHopLanded(waterfall->player);
        waterfall->splash = NULL;
        waterfall->finished = TRUE;
    }
    return FALSE;
}

// The steps of going down a waterfall: start the splash, move to its edge, drop to the foot and move off onto the water
enum {
    WATERFALL_DOWN_START,
    WATERFALL_DOWN_APPROACH,
    WATERFALL_DOWN_DROP,
    WATERFALL_DOWN_LAND,
};

static void FieldPlayerGrid_UpdateJumpDown(WaterfallTCB *waterfall) {
    FieldActor *actor = FieldPlayer_GetActor(waterfall->player);
    VecFx32 pos;
    VecFx32 startPosition;
    VecFx32 positionB;
    VecFx32 positionC;
    VecFx32 positionA;
    FieldEffectTask *task;
    FieldEffects *effects;
    u32 kind;
    u32 effectId;

    switch (waterfall->state) {
    case WATERFALL_DOWN_START:
        FieldActor_SetHeightCalculationDisabled(actor, TRUE);
        CopyActorWPosition(actor, &startPosition);
        positionA = startPosition;
        positionB = positionA;
        positionC = positionA;
        ExpandVecInGridDirection(waterfall->dir, &positionB, FX32_CONST(16));
        ExpandVecInGridDirection(waterfall->dir, &positionC, FX32_CONST(32));
        ConvGXZToVector(FIELD_POSITION_TO_GRID(positionB.x), FIELD_POSITION_TO_GRID(positionB.z), &positionB);
        ExpandVecInGridDirection(waterfall->dir, &positionB, FX32_CONST(4));
        ConvGXZToVector(FIELD_POSITION_TO_GRID(positionC.x), FIELD_POSITION_TO_GRID(positionC.z), &positionC);
        waterfall->dest = positionC;
        GetHeightFromMap(actor, &positionC, &waterfall->dest.y);
        waterfall->stepX = (positionB.x - startPosition.x) / 16;
        waterfall->stepZ = (positionB.z - startPosition.z) / 16;
        waterfall->stepY = -0x6000;
        waterfall->shake.y = FX32_ONE;
        task = FieldPlayer_GetRideEffect(waterfall->player);
        FieldEffectSurfPokemon_SetFollowMode(task, SURF_POKEMON_FOLLOW_KEEP_OFFSET);
        FieldEffectSurfPokemon_SetWakeEnabled(task, FALSE);
        kind = 1;
        if (waterfall->dir == DIR_LEFT || waterfall->dir == DIR_RIGHT) {
            kind = 3;
        }
        effects = Field_GetFieldEffects(waterfall->field);
        effectId = FIELD_EFFECT_SURF_POKEMON_SPLASH;
        FieldEffects_Load(effects, &effectId, 1);
        waterfall->splash = FieldEffectSurfPokemonSplash_StartOnEffect(effects, kind, task);
        FieldCameraZoomTCB_Create(waterfall->field, 16, FX32_CONST(32));
        GFL_SoundSEPlay(SEQ_SE_FLD_82);
        waterfall->state++;
        // fall through
    case WATERFALL_DOWN_APPROACH:
        CopyActorWPosition(actor, &pos);
        pos.x += waterfall->stepX;
        pos.z += waterfall->stepZ;
        SetActorWPositionValue(actor, &pos);
        waterfall->shake.y = -waterfall->shake.y;
        waterfall->counter++;
        if (waterfall->counter >= 16) {
            waterfall->counter = 0;
            waterfall->shake.y = 0;
            waterfall->state++;
            FieldEffects_DeleteObject(waterfall->splash);
            task = FieldPlayer_GetRideEffect(waterfall->player);
            kind = 2;
            if (waterfall->dir == DIR_LEFT || waterfall->dir == DIR_RIGHT) {
                kind = 2;
            }
            waterfall->splash =
                FieldEffectSurfPokemonSplash_StartOnEffect(Field_GetFieldEffects(waterfall->field), kind, task);
        }
        Waterfall_SetShakeOffset(actor, &waterfall->shake);
        break;
    case WATERFALL_DOWN_DROP:
        CopyActorWPosition(actor, &pos);
        pos.y += waterfall->stepY;
        if (pos.y <= waterfall->dest.y) {
            pos.y = waterfall->dest.y;
            waterfall->state++;
            waterfall->stepX = (waterfall->dest.x - pos.x) / 16;
            waterfall->stepZ = (waterfall->dest.z - pos.z) / 16;
            FieldCameraZoomTCB_Create(waterfall->field, 16, -FX32_CONST(32));
            FieldEffects_DeleteObject(waterfall->splash);
            task = FieldPlayer_GetRideEffect(waterfall->player);
            FieldEffectSurfPokemon_SetFollowMode(task, SURF_POKEMON_FOLLOW_BOB);
            waterfall->splash =
                FieldEffectSurfPokemonSplash_StartOnEffect(Field_GetFieldEffects(waterfall->field), 0, task);
        }
        SetActorWPositionValue(actor, &pos);
        break;
    case WATERFALL_DOWN_LAND:
        CopyActorWPosition(actor, &pos);
        pos.x += waterfall->stepX;
        pos.z += waterfall->stepZ;
        SetActorWPositionValue(actor, &pos);
        waterfall->counter++;
        if (waterfall->counter >= 16) {
            effects = Field_GetFieldEffects(waterfall->field);
            FieldActor_SetHeightCalculationDisabled(actor, FALSE);
            SetActorWPositionAll(actor, &waterfall->dest, waterfall->dir);
            FieldEffects_DeleteObject(waterfall->splash);
            FieldEffects_FreeEffect(effects, FIELD_EFFECT_SURF_POKEMON_SPLASH);
            FieldPlayer_SetGridHopLanded(waterfall->player);
            FieldEffectSurfPokemon_SetWakeEnabled(FieldPlayer_GetRideEffect(waterfall->player), TRUE);
            waterfall->splash = NULL;
            waterfall->finished = TRUE;
            GFL_SoundSEPlay(SEQ_SE_FLD_83);
            waterfall->state++;
        }
        break;
    }
}

static void FieldWaterfallTCB_Callback(TCB *tcb, void *work) {
    WaterfallTCB *waterfall = work;

    if (waterfall->up != 0) {
        do {
        } while (WATERFALL_UP_HANDLERS[waterfall->state](waterfall) == TRUE);
    } else {
        FieldPlayerGrid_UpdateJumpDown(waterfall);
    }
}

static FieldActor *FieldPlayerGrid_FindFrontActor(FieldPlayerGrid *grid, u16 dir) {
    FieldActor *player = FieldPlayerGrid_GetPlayerActor(grid);
    MMSystem *system = GetActorMModelSystem(player);
    int x = GetGPositionX(player) + GetDirectionVectorCompX(dir);
    int z = GetGPositionZ(player) + GetDirectionVectorCompZ(dir);

    return FindActorByGPosition(system, x, z, GetActorPositionY(player), 1, FALSE);
}
