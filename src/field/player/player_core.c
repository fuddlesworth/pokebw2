// The ROM names this file field_player_core.c.
#include "types.h"
#include "constants/obj_codes.h"
#include "field/actor/actor.h"
#include "field/effect/effect.h"
#include "field/map/map.h"
#include "field/player/player.h"
#include "field/player/player_core.h"
#include "field/player/player_state.h"
#include "gfl/g3d/g3d_billboard.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "nitro/fx.h"
#include "system/game/game_data.h"
#include "system/game/game_system.h"
#include "system/sound/sound_field_sound.h"

// The part of the field's player that grid and rail movement share: the player's actor, how it moves and which model
// it wears, and the steps that change the model when the player starts or stops cycling, surfing or diving

#define POSITION_TO_GRID_RAW(pos) (((pos) >> 4) / FX32_ONE)
#define POSITION_TO_GRID(pos) ((s16)POSITION_TO_GRID_RAW(pos))

#define OBJ_CODE_NONE 0xffff
#define PLAYER_ACTOR_ID 0xff
#define SEQUENCE_NONE 10

typedef BOOL (*ExStateChangeFunction)(FieldPlayerCore *core);

struct FieldPlayerCore {
    u32 unk0;
    GameSystem *gameSystem;
    Field *field;
    PlayerState *playerState;
    u32 observeStatus;
    u32 moveStatus;
    u32 sex;
    FieldActor *actor;
    u16 keyDirectionH;
    u16 keyDirectionV;
    u32 specialSequence;
    FieldEffectTask *terrainEffectTCB;
    u16 modelReadyFrames;
    // How many times the special sequence has changed the player's object code, which nothing reads
    u16 objCodeChanges;
    s16 sequenceStep;
    u16 sequenceDone;
};

static void FieldPlayerCore_ChangeObjCode(FieldPlayerCore *core, u16 objCode);
static void FieldPlayerCore_InitModelCore(FieldPlayerCore *core, u32 exState);
static BOOL FieldPlayerCore_IsBaseFormeObjCode(FieldPlayerCore *core);
static BOOL FieldPlayerCore_CheckDrawProcReady(FieldPlayerCore *core);
static u32 GetMoveDirectionHByKey(u32 keys);
static u32 GetMoveDirectionVByKey(u32 keys);
static u16 FieldPlayerCore_GetMoveDirectionByKey_(FieldPlayerCore *core, u16 heldKeys);
static void FieldPlayerCore_CalculationSeparateKeyDirs_(FieldPlayerCore *core, u16 heldKeys);
static BOOL FieldPlayerCore_CheckSpecialObjCode(FieldPlayerCore *core, u16 objCode);
static void FieldPlayerCore_RequestSyncBGM(FieldPlayerCore *core);
static BOOL FieldPlayerCore_ExStateChangeFunction_NONE(FieldPlayerCore *core);
static BOOL FieldPlayerCore_ExStateChangeFunction_CYCLING(FieldPlayerCore *core);
static BOOL FieldPlayerCore_FormStepCycleDone(FieldPlayerCore *core);
static BOOL FieldPlayerCore_ExStateChangeFunction_SURF(FieldPlayerCore *core);
static BOOL FieldPlayerCore_FormStepRestoreModel(FieldPlayerCore *core);
static BOOL FieldPlayerCore_FormStepRestoreModelDone(FieldPlayerCore *core);
static BOOL FieldPlayerCore_FormStepSlot4(FieldPlayerCore *core);
static BOOL FieldPlayerCore_FormStepSlot4Done(FieldPlayerCore *core);
static BOOL FieldPlayerCore_FormStepSlot5(FieldPlayerCore *core);
static BOOL FieldPlayerCore_FormStepSlot5Done(FieldPlayerCore *core);
static BOOL FieldPlayerCore_FormStepSlot6(FieldPlayerCore *core);
static BOOL FieldPlayerCore_FormStepSlot6Done(FieldPlayerCore *core);
static BOOL FieldPlayerCore_FormStepSlot9(FieldPlayerCore *core);
static BOOL FieldPlayerCore_FormStepSlot9Done(FieldPlayerCore *core);
static BOOL FieldPlayerCore_ExStateChangeFunction_DIVE(FieldPlayerCore *core);
static BOOL FieldPlayerCore_FormStepSlot8(FieldPlayerCore *core);
static BOOL FieldPlayerCore_FormStepSlot8Done(FieldPlayerCore *core);

// MWCC lays these out in a different order than they are defined; this definition order gives the original layout
static const ExStateChangeFunction PLAYER_EXSTATE_CHANGE_VTABLE_DIVE[] = { FieldPlayerCore_ExStateChangeFunction_DIVE };
static const ExStateChangeFunction PLAYER_EXSTATE_CHANGE_VTABLE_NONE[] = { FieldPlayerCore_ExStateChangeFunction_NONE };
static const ExStateChangeFunction PLAYER_EXSTATE_CHANGE_VTABLE_SURF[] = { FieldPlayerCore_ExStateChangeFunction_SURF };
static const ExStateChangeFunction PLAYER_EXSTATE_CHANGE_VTABLE_SLOT9[] = { FieldPlayerCore_FormStepSlot9,
                                                                            FieldPlayerCore_FormStepSlot9Done };
static const ExStateChangeFunction PLAYER_EXSTATE_CHANGE_VTABLE_CYCLING[] = {
    FieldPlayerCore_ExStateChangeFunction_CYCLING,
    FieldPlayerCore_FormStepCycleDone,
};
static const ExStateChangeFunction PLAYER_EXSTATE_CHANGE_VTABLE_SLOT4[] = { FieldPlayerCore_FormStepSlot4,
                                                                            FieldPlayerCore_FormStepSlot4Done };
static const ExStateChangeFunction PLAYER_EXSTATE_CHANGE_VTABLE_SLOT6[] = { FieldPlayerCore_FormStepSlot6,
                                                                            FieldPlayerCore_FormStepSlot6Done };
static const ExStateChangeFunction PLAYER_EXSTATE_CHANGE_VTABLE_RESTORE_MODEL[] = {
    FieldPlayerCore_FormStepRestoreModel, FieldPlayerCore_FormStepRestoreModelDone
};
static const ExStateChangeFunction PLAYER_EXSTATE_CHANGE_VTABLE_SLOT8[] = { FieldPlayerCore_FormStepSlot8,
                                                                            FieldPlayerCore_FormStepSlot8Done };
static const ExStateChangeFunction PLAYER_EXSTATE_CHANGE_VTABLE_SLOT5[] = { FieldPlayerCore_FormStepSlot5,
                                                                            FieldPlayerCore_FormStepSlot5Done };

static const ZoneNPC PLAYER_NPC_TEMPLATE = {
    PLAYER_ACTOR_ID, OBJ_CODE_HERO, MOVE_CODE_NONE, ACTOR_EVENT_TYPE_NONE, 0, 0, 0, 0, 0, 0, 0xffff, 0xffff, FALSE,
};

static const ExStateChangeFunction *const PLAYER_EXSTATE_CHANGE_VTABLES[] = {
    PLAYER_EXSTATE_CHANGE_VTABLE_NONE,  PLAYER_EXSTATE_CHANGE_VTABLE_CYCLING,
    PLAYER_EXSTATE_CHANGE_VTABLE_SURF,  PLAYER_EXSTATE_CHANGE_VTABLE_RESTORE_MODEL,
    PLAYER_EXSTATE_CHANGE_VTABLE_SLOT4, PLAYER_EXSTATE_CHANGE_VTABLE_SLOT5,
    PLAYER_EXSTATE_CHANGE_VTABLE_SLOT6, PLAYER_EXSTATE_CHANGE_VTABLE_SLOT9,
    PLAYER_EXSTATE_CHANGE_VTABLE_DIVE,  PLAYER_EXSTATE_CHANGE_VTABLE_SLOT8,
};

FieldPlayerCore *FieldPlayerCore_Create(PlayerState *state, Field *field, const VecFx32 *pos, u32 sex, HeapID heapId) {
    FieldPlayerCore *core = GFL_HeapAllocate(heapId, sizeof(FieldPlayerCore), TRUE, "field_player_core.c", 151);
    u16 objCode;
    FieldActor *actor;
    MMSystem *mmSystem;

    core->playerState = state;
    core->field = field;
    core->gameSystem = Field_GetGameSystem(field);
    core->keyDirectionH = DIR_NONE;
    core->keyDirectionV = DIR_NONE;
    mmSystem = Field_GetActorSystem(field);
    core->actor = FindFieldActor(mmSystem, PLAYER_ACTOR_ID);
    core->sex = sex;
    objCode = FieldPlayerState_GetObjCode(core->playerState);
    actor = core->actor;
    if (actor == NULL) {
        ZoneNPC npc = PLAYER_NPC_TEMPLATE;

        ZoneNPCGridPosition *grid = &npc.pos.grid;

        grid->x = POSITION_TO_GRID(pos->x);
        grid->z = POSITION_TO_GRID(pos->z);
        grid->y = pos->y;
        if (objCode == OBJ_CODE_NONE) {
            npc.modelId = FieldPlayer_GetObjCodeByExState(sex, FieldPlayerCore_GetExState(core));
        } else {
            npc.modelId = objCode;
        }
        core->actor = CreateNewActorByEntityNoWKOBJCODE(mmSystem, &npc, 0);
    } else {
        s32 y = POSITION_TO_GRID_RAW(pos->y);
        s32 z = POSITION_TO_GRID_RAW(pos->z);

        SetActorGPositionX(actor, POSITION_TO_GRID(pos->x));
        SetActorGPositionY(actor, y);
        SetActorGPositionZ(actor, z);
        SetActorWPositionValue(actor, pos);
        if (objCode == OBJ_CODE_NONE) {
            FieldPlayerCore_InitModel(core);
        }
    }
    SetActorFlag32(core->actor, TRUE);
    return core;
}

void FieldPlayerCore_Free(FieldPlayerCore *core) {
    GFL_HeapFree(core);
}

void FieldPlayerCore_UpdateActionStatusObserver(FieldPlayerCore *core) {
    FieldActor *actor = core->actor;
    u32 moveStatus;
    u32 previousObserve;

    previousObserve = core->observeStatus;
    core->observeStatus = PLAYER_OBSERVE_NONE;
    moveStatus = core->moveStatus;
    if (!IsAllActorActionCommandFinished(actor)) {
        switch (moveStatus) {
        case PLAYER_MOVE_STATUS_NONE:
            return;
        case PLAYER_MOVE_STATUS_MOVE:
            if (previousObserve == PLAYER_OBSERVE_NONE || previousObserve == PLAYER_OBSERVE_END) {
                core->observeStatus = PLAYER_OBSERVE_START;
                return;
            }
            core->observeStatus = PLAYER_OBSERVE_MOVING;
            return;
        case PLAYER_MOVE_STATUS_TURN:
            core->observeStatus = PLAYER_OBSERVE_MOVING;
            return;
        default:
            return;
        }
    }
    if (FieldActor_CheckActionCommandEnd(actor) == TRUE) {
        switch (moveStatus) {
        case PLAYER_MOVE_STATUS_NONE:
            return;
        case PLAYER_MOVE_STATUS_MOVE:
            if (previousObserve == PLAYER_OBSERVE_NONE) {
                return;
            }
            if (previousObserve == PLAYER_OBSERVE_END) {
                core->observeStatus = PLAYER_OBSERVE_NONE;
                return;
            }
            core->observeStatus = PLAYER_OBSERVE_END;
            return;
        case PLAYER_MOVE_STATUS_TURN:
            if (previousObserve == PLAYER_OBSERVE_NONE) {
                return;
            }
            if (previousObserve == PLAYER_OBSERVE_END) {
                core->observeStatus = PLAYER_OBSERVE_NONE;
                return;
            }
            core->observeStatus = PLAYER_OBSERVE_END;
            return;
        default:
            return;
        }
    }
}

void FieldPlayerCore_GetWPosition(FieldPlayerCore *core, VecFx32 *pos) {
    CopyActorWPosition(core->actor, pos);
}

void FieldPlayerCore_SetWPosition(FieldPlayerCore *core, const VecFx32 *pos) {
    s32 x = POSITION_TO_GRID_RAW(pos->x);
    s32 y = POSITION_TO_GRID_RAW(pos->y);
    s32 z = POSITION_TO_GRID_RAW(pos->z);
    FieldActor *actor = core->actor;

    SetActorInitialGPositionX(actor, GetGPositionX(actor));
    SetActorInitialGPositionY(actor, FieldActor_GetGPositionY(actor));
    SetActorInitialGPositionZ(actor, GetGPositionZ(actor));
    SetActorGPositionX(actor, x);
    SetActorGPositionY(actor, y);
    SetActorGPositionZ(actor, z);
    SetActorWPositionValue(actor, pos);
}

u16 FieldPlayerCore_GetFaceDirection(FieldPlayerCore *core) {
    return GetActorFaceDirection(core->actor);
}

void FieldPlayerCore_SetDirection(FieldPlayerCore *core, u16 dir) {
    CheckSetActorFaceDirection(core->actor, dir);
}

void FieldPlayerCore_ForceObjCode(FieldPlayerCore *core, u16 objCode) {
    FieldPlayerCore_ChangeObjCode(core, objCode);
    FieldPlayerState_SetObjCode(core->playerState, objCode);
}

void FieldPlayerCore_ClearObjCode(FieldPlayerCore *core) {
    FieldPlayerState_SetObjCode(core->playerState, OBJ_CODE_NONE);
}

Field *FieldPlayerCore_GetField(FieldPlayerCore *core) {
    return core->field;
}

FieldActor *FieldPlayerCore_GetActor(FieldPlayerCore *core) {
    return core->actor;
}

void FieldPlayerCore_SetMoveStatus(FieldPlayerCore *core, u32 status) {
    core->moveStatus = status;
}

u32 FieldPlayerCore_GetMoveStatus(FieldPlayerCore *core) {
    return core->moveStatus;
}

void FieldPlayerCore_ForceMoveObserveStatus(FieldPlayerCore *core, u32 status) {
    core->observeStatus = status;
}

u32 FieldPlayerCore_GetMoveObserveStatus(FieldPlayerCore *core) {
    return core->observeStatus;
}

u32 FieldPlayerCore_GetExState(FieldPlayerCore *core) {
    return FieldPlayerState_GetExState(core->playerState);
}

void FieldPlayerCore_SetExState(FieldPlayerCore *core, u32 state) {
    SetPlayerSpecialState(core->playerState, state);
}

u32 FieldPlayerCore_GetSex(FieldPlayerCore *core) {
    return core->sex;
}

GameSystem *FieldPlayerCore_GetGameSystem(FieldPlayerCore *core) {
    return core->gameSystem;
}

PlayerState *FieldPlayerCore_GetPlayerState(FieldPlayerCore *core) {
    return core->playerState;
}

void FieldPlayerCore_InitModel(FieldPlayerCore *core) {
    FieldPlayerCore_InitModelCore(core, FieldPlayerCore_GetExState(core));
}

void FieldPlayerCore_SetFormSlotModel(FieldPlayerCore *core, u32 forme) {
    u32 sex = FieldPlayerCore_GetSex(core);
    FieldActor *actor = FieldPlayerCore_GetActor(core);
    u16 objCode = FieldPlayer_GetObjCodeByForme(sex, forme);

    if (objCode != FieldActor_GetObjCode(actor)) {
        FieldPlayerCore_ChangeObjCode(core, objCode);
    }
    core->modelReadyFrames = 0;
}

BOOL FieldPlayerCore_WaitModelReady(FieldPlayerCore *core) {
    if (FieldActor_GetBillboardActorIdx(FieldPlayerCore_GetActor(core), 0) != BILLBOARD_ACTOR_NONE) {
        if (core->modelReadyFrames == 1) {
            return TRUE;
        }
        core->modelReadyFrames++;
    }
    return FALSE;
}

u32 FieldPlayerCore_DeriveExState(FieldPlayerCore *core) {
    return FieldPlayer_GetExStateByObjCode(FieldActor_GetObjCode(FieldPlayerCore_GetActor(core)));
}

u32 FieldPlayerCore_CheckFormModel(FieldPlayerCore *core) {
    if (FieldPlayer_GetExStateByObjCode(FieldActor_GetObjCode(FieldPlayerCore_GetActor(core))) == PLAYER_FORM_COUNT) {
        return FALSE;
    }
    return TRUE;
}

BOOL FieldPlayerCore_CheckAnimPaused(FieldPlayerCore *core) {
    BillboardActorSystem *billboardActorSystem = FieldBillboardActor_GetBillboardActorSystem(
        FieldActorSystem_GetFieldBillboardActor(GetActorMModelSystem(core->actor)));
    u32 idx;
    u16 cmd;

    if (FieldActionCommandTCB_CheckAnimPaused(core->actor) == TRUE &&
        FieldBillboardActor_GetEntryHookFlag(core->actor) == TRUE) {
        return TRUE;
    }
    idx = FieldActor_GetBillboardActorIdx(core->actor, 0);
    if (idx != BILLBOARD_ACTOR_NONE && BillboardActorSystem_GetActorLastCommand(billboardActorSystem, idx, &cmd) &&
        cmd == BILLBOARD_ACTOR_ANIM_COMMAND_END) {
        return TRUE;
    }
    return FALSE;
}

BOOL FieldPlayerCore_IsActionCommandFinished(FieldPlayerCore *core) {
    if (IsAllActorActionCommandFinished(FieldPlayerCore_GetActor(core)) == TRUE) {
        return TRUE;
    }
    return FALSE;
}

u16 FieldPlayerCore_GetMoveDirectionByKey(FieldPlayerCore *core, u32 heldKeys) {
    return FieldPlayerCore_GetMoveDirectionByKey_(core, heldKeys);
}

void FieldPlayerCore_CalculationSeparateKeyDirs(FieldPlayerCore *core, u32 heldKeys) {
    FieldPlayerCore_CalculationSeparateKeyDirs_(core, heldKeys);
}

void FieldPlayerCore_SetRideEffect(FieldPlayerCore *core, FieldEffectTask *tcb) {
    core->terrainEffectTCB = tcb;
}

FieldEffectTask *FieldPlayerCore_GetTerrainEffectTCB(FieldPlayerCore *core) {
    return core->terrainEffectTCB;
}

static void FieldPlayerCore_ChangeObjCode(FieldPlayerCore *core, u16 objCode) {
    FieldActor *actor = FieldPlayerCore_GetActor(core);
    MMSystem *mmSystem = GetActorMModelSystem(actor);
    u16 currentObjCode = FieldActor_GetObjCode(actor);

    if (objCode == OBJ_CODE_HERO || objCode == OBJ_CODE_HEROINE || currentObjCode == OBJ_CODE_HERO ||
        currentObjCode == OBJ_CODE_HEROINE) {
        FieldActor_SwapObjCode(actor, objCode);
        FieldActorSystem_ForceFullSync(mmSystem);
        return;
    }
    FieldActor_UpdateBlInfoForNewObjCode(
        actor, FieldPlayer_GetObjCodeByExState(FieldPlayerCore_GetSex(core), FIELD_PLAYER_EXSTATE_NONE));
    FieldActorSystem_ForceFullSync(mmSystem);
    FieldActor_SwapObjCode(actor, objCode);
    FieldActorSystem_ForceFullSync(mmSystem);
}

static void FieldPlayerCore_InitModelCore(FieldPlayerCore *core, u32 exState) {
    u32 sex = FieldPlayerCore_GetSex(core);
    FieldActor *actor = FieldPlayerCore_GetActor(core);
    u16 objCode = FieldPlayer_GetObjCodeByExState(sex, exState);

    if (objCode != FieldActor_GetObjCode(actor)) {
        FieldPlayerCore_ChangeObjCode(core, objCode);
    }
    FieldPlayerCore_SetExState(core, exState);
}

static BOOL FieldPlayerCore_IsBaseFormeObjCode(FieldPlayerCore *core) {
    u16 objCode = FieldActor_GetObjCode(FieldPlayerCore_GetActor(core));

    if (objCode == OBJ_CODE_HERO || objCode == OBJ_CODE_HEROINE) {
        return TRUE;
    }
    return FALSE;
}

static BOOL FieldPlayerCore_CheckDrawProcReady(FieldPlayerCore *core) {
    u16 idx = FieldActor_GetBillboardActorIdx(core->actor, 0);

    if (idx != BILLBOARD_ACTOR_NONE) {
        return TRUE;
    }
    return FALSE;
}

static u16 FieldPlayerCore_GetMoveDirectionByKey_(FieldPlayerCore *core, u16 heldKeys) {
    u32 directionH = GetMoveDirectionHByKey(heldKeys);
    u32 directionV = GetMoveDirectionVByKey(heldKeys);
    u16 motionDirection;
    u16 previousH;
    u16 previousV;

    if (directionH == DIR_NONE) {
        return directionV;
    }
    if (directionV == DIR_NONE) {
        return directionH;
    }
    motionDirection = GetActorMotionDirection(FieldPlayerCore_GetActor(core));
    previousH = core->keyDirectionH;
    previousV = core->keyDirectionV;
    if (motionDirection != DIR_NONE) {
        if (directionH == previousH && directionV == previousV) {
            if (directionV == motionDirection) {
                return directionV;
            }
            if (directionH == motionDirection) {
                return directionH;
            }
        }
        if (directionV != previousV) {
            return directionV;
        }
        return directionH;
    }
    return directionV;
}

static void FieldPlayerCore_CalculationSeparateKeyDirs_(FieldPlayerCore *core, u16 heldKeys) {
    core->keyDirectionH = GetMoveDirectionHByKey(heldKeys);
    core->keyDirectionV = GetMoveDirectionVByKey(heldKeys);
}

static u32 GetMoveDirectionHByKey(u32 keys) {
    if (keys & PAD_KEY_LEFT) {
        return DIR_LEFT;
    }
    if (keys & PAD_KEY_RIGHT) {
        return DIR_RIGHT;
    }
    return DIR_NONE;
}

static u32 GetMoveDirectionVByKey(u32 keys) {
    if (keys & PAD_KEY_UP) {
        return DIR_UP;
    }
    if (keys & PAD_KEY_DOWN) {
        return DIR_DOWN;
    }
    return DIR_NONE;
}

static u16 FieldPlayerCore_RunFormSteps(FieldPlayerCore *core, s32 index) {
    if (core->sequenceDone == 0) {
        const ExStateChangeFunction *funcs = PLAYER_EXSTATE_CHANGE_VTABLES[index];

        while (funcs[core->sequenceStep](core) == TRUE) {
        }
    }
    return core->sequenceDone;
}

static s32 FieldPlayerCore_GetLowestFormSlot(u32 mask) {
    s32 i = SEQUENCE_NONE;

    if (mask != 0) {
        for (i = 0; i < SEQUENCE_NONE; i++) {
            if (mask & 1) {
                break;
            }
            mask >>= 1;
        }
    }
    return i;
}

void FieldPlayerCore_SetSpecialSequence(FieldPlayerCore *core, u32 seq) {
    core->specialSequence = seq;
    core->sequenceStep = 0;
    core->sequenceDone = 0;
    core->modelReadyFrames = 0;
    core->objCodeChanges = 0;
}

BOOL FieldPlayerCore_StepFormChange(FieldPlayerCore *core) {
    s32 index = FieldPlayerCore_GetLowestFormSlot(core->specialSequence);

    if (index >= SEQUENCE_NONE) {
        return TRUE;
    }
    if (FieldPlayerCore_RunFormSteps(core, index) == 1) {
        return TRUE;
    }
    return FALSE;
}

void FieldPlayerCore_FinishFormChange(FieldPlayerCore *core) {
    s32 index = FieldPlayerCore_GetLowestFormSlot(core->specialSequence);

    if (index < SEQUENCE_NONE) {
        while (FieldPlayerCore_RunFormSteps(core, index) == 0) {
        }
    }
}

static BOOL FieldPlayerCore_CheckSpecialObjCode(FieldPlayerCore *core, u16 objCode) {
    if (objCode == FieldActor_GetObjCode(FieldPlayerCore_GetActor(core))) {
        core->sequenceDone = 1;
        return TRUE;
    }
    if (FieldPlayerCore_IsBaseFormeObjCode(core) == TRUE) {
        FieldPlayerCore_ChangeObjCode(core, objCode);
        core->sequenceDone = 1;
        return TRUE;
    }
    FieldPlayerCore_ChangeObjCode(core, FieldPlayer_GetObjCodeByForme(FieldPlayerCore_GetSex(core), 0));
    return FALSE;
}

static BOOL FieldPlayerCore_ChangeToFormSlot(FieldPlayerCore *core, u32 forme) {
    return FieldPlayerCore_CheckSpecialObjCode(core,
                                               FieldPlayer_GetObjCodeByForme(FieldPlayerCore_GetSex(core), forme));
}

static BOOL FieldPlayerCore_FinishFormSlotChange(FieldPlayerCore *core, u32 forme) {
    if (FieldPlayerCore_CheckDrawProcReady(core) == TRUE) {
        core->objCodeChanges++;
        FieldPlayerCore_ChangeObjCode(core, FieldPlayer_GetObjCodeByForme(FieldPlayerCore_GetSex(core), forme));
        core->sequenceDone = 1;
        return TRUE;
    }
    return FALSE;
}

static BOOL FieldPlayerCore_ExStateChangeFunction_NONE(FieldPlayerCore *core) {
    VecFx32 offset = { 0, 0, 0 };
    u32 sex = FieldPlayerCore_GetSex(core);
    FieldActor *actor = FieldPlayerCore_GetActor(core);
    u16 objCode = FieldPlayer_GetObjCodeByForme(sex, 0);
    FieldEffectTask *tcb;

    if (objCode != FieldActor_GetObjCode(actor)) {
        FieldPlayerCore_ChangeObjCode(core, objCode);
    }
    FieldPlayerCore_SetExState(core, FIELD_PLAYER_EXSTATE_NONE);
    FieldPlayerCore_RequestSyncBGM(core);
    tcb = FieldPlayerCore_GetTerrainEffectTCB(core);
    if (tcb != NULL) {
        FieldEffects_DeleteObject(tcb);
        FieldPlayerCore_SetRideEffect(core, NULL);
    }
    FieldActor_SetOuterDrawOffset(actor, &offset);
    core->sequenceDone = 1;
    return FALSE;
}

static BOOL FieldPlayerCore_ExStateChangeFunction_CYCLING(FieldPlayerCore *core) {
    FieldPlayerCore_GetSex(core);
    FieldPlayerCore_GetActor(core);
    FieldPlayerCore_SetExState(core, FIELD_PLAYER_EXSTATE_CYCLING);
    FieldPlayerCore_RequestSyncBGM(core);
    if (FieldPlayerCore_ChangeToFormSlot(core, 1) != TRUE) {
        core->sequenceStep++;
    }
    return FALSE;
}

static BOOL FieldPlayerCore_FormStepCycleDone(FieldPlayerCore *core) {
    FieldPlayerCore_FinishFormSlotChange(core, 1);
    return FALSE;
}

static BOOL FieldPlayerCore_ExStateChangeFunction_SURF(FieldPlayerCore *core) {
    VecFx32 pos;
    u32 sex = FieldPlayerCore_GetSex(core);
    FieldActor *actor = FieldPlayerCore_GetActor(core);
    u16 objCode = FieldPlayer_GetObjCodeByForme(sex, 2);

    if (objCode != FieldActor_GetObjCode(actor)) {
        FieldPlayerCore_ChangeObjCode(core, objCode);
    }
    if (FieldPlayerCore_GetExState(core) != FIELD_PLAYER_EXSTATE_SURF) {
        FieldPlayerCore_SetExState(core, FIELD_PLAYER_EXSTATE_SURF);
    }
    FieldPlayerCore_RequestSyncBGM(core);
    if (FieldPlayerCore_GetTerrainEffectTCB(core) == NULL) {
        FieldEffects *effects = Field_GetFieldEffects(core->field);
        u16 dir = GetActorFaceDirection(actor);

        CopyActorWPosition(actor, &pos);
        FieldPlayerCore_SetRideEffect(core,
                                      FieldEffectSurfPokemon_Start(effects, dir, &pos, actor, SURF_POKEMON_FOLLOW_BOB));
    }
    core->sequenceDone = 1;
    return FALSE;
}

static BOOL FieldPlayerCore_FormStepRestoreModel(FieldPlayerCore *core) {
    u32 exState = FieldPlayerCore_GetExState(core);

    if (FieldPlayerCore_CheckSpecialObjCode(
            core, FieldPlayer_GetObjCodeByExState(FieldPlayerCore_GetSex(core), exState)) != TRUE) {
        core->sequenceStep++;
    }
    return FALSE;
}

static BOOL FieldPlayerCore_FormStepRestoreModelDone(FieldPlayerCore *core) {
    if (FieldPlayerCore_CheckDrawProcReady(core) == TRUE) {
        u32 exState;

        core->objCodeChanges++;
        exState = FieldPlayerCore_GetExState(core);
        FieldPlayerCore_ChangeObjCode(core, FieldPlayer_GetObjCodeByExState(FieldPlayerCore_GetSex(core), exState));
        core->sequenceDone = 1;
    }
    return FALSE;
}

static BOOL FieldPlayerCore_FormStepSlot4(FieldPlayerCore *core) {
    if (FieldPlayerCore_ChangeToFormSlot(core, 4) != TRUE) {
        core->sequenceStep++;
    }
    return FALSE;
}

static BOOL FieldPlayerCore_FormStepSlot4Done(FieldPlayerCore *core) {
    FieldPlayerCore_FinishFormSlotChange(core, 4);
    return FALSE;
}

static BOOL FieldPlayerCore_FormStepSlot5(FieldPlayerCore *core) {
    if (FieldPlayerCore_ChangeToFormSlot(core, 5) != TRUE) {
        core->sequenceStep++;
    }
    return FALSE;
}

static BOOL FieldPlayerCore_FormStepSlot5Done(FieldPlayerCore *core) {
    FieldPlayerCore_FinishFormSlotChange(core, 5);
    return FALSE;
}

static BOOL FieldPlayerCore_FormStepSlot6(FieldPlayerCore *core) {
    if (FieldPlayerCore_ChangeToFormSlot(core, 6) != TRUE) {
        core->sequenceStep++;
    }
    return FALSE;
}

static BOOL FieldPlayerCore_FormStepSlot6Done(FieldPlayerCore *core) {
    FieldPlayerCore_FinishFormSlotChange(core, 6);
    return FALSE;
}

static BOOL FieldPlayerCore_FormStepSlot9(FieldPlayerCore *core) {
    if (FieldPlayerCore_ChangeToFormSlot(core, 9) != TRUE) {
        core->sequenceStep++;
    }
    return FALSE;
}

static BOOL FieldPlayerCore_FormStepSlot9Done(FieldPlayerCore *core) {
    FieldPlayerCore_FinishFormSlotChange(core, 9);
    return FALSE;
}

static BOOL FieldPlayerCore_ExStateChangeFunction_DIVE(FieldPlayerCore *core) {
    FieldEffects *effects = Field_GetFieldEffects(core->field);
    u32 sex = FieldPlayerCore_GetSex(core);
    FieldActor *actor = FieldPlayerCore_GetActor(core);
    u16 objCode = FieldPlayer_GetObjCodeByForme(sex, 3);
    VecFx32 pos;

    if (objCode != FieldActor_GetObjCode(actor)) {
        FieldPlayerCore_ChangeObjCode(core, objCode);
    }
    if (FieldPlayerCore_GetExState(core) != FIELD_PLAYER_EXSTATE_DIVE) {
        FieldPlayerCore_SetExState(core, FIELD_PLAYER_EXSTATE_DIVE);
    }
    if (FieldPlayerCore_GetTerrainEffectTCB(core) == NULL) {
        FieldEffects *fieldEffects = Field_GetFieldEffects(core->field);
        u16 dir = GetActorFaceDirection(actor);

        CopyActorWPosition(actor, &pos);
        FieldPlayerCore_SetRideEffect(
            core, FieldEffectSurfPokemon_Start(fieldEffects, dir, &pos, actor, SURF_POKEMON_FOLLOW_BOB));
    }
    FieldEffectBubble_Start(core->actor, effects);
    if (core->terrainEffectTCB != NULL) {
        FieldEffectSurfPokemon_SetWakeEnabled(core->terrainEffectTCB, FALSE);
    }
    core->sequenceDone = 1;
    return FALSE;
}

static BOOL FieldPlayerCore_FormStepSlot8(FieldPlayerCore *core) {
    if (FieldPlayerCore_ChangeToFormSlot(core, 8) != TRUE) {
        core->sequenceStep++;
    }
    return FALSE;
}

static BOOL FieldPlayerCore_FormStepSlot8Done(FieldPlayerCore *core) {
    FieldPlayerCore_FinishFormSlotChange(core, 8);
    if (core->sequenceDone == 1 && FieldPlayerCore_GetExState(core) == FIELD_PLAYER_EXSTATE_SURF) {
        BOOL blocked = FALSE;
        FieldActor *actor = FieldPlayerCore_GetActor(core);
        MMSystem *mmSystem = GetActorMModelSystem(actor);
        s16 x;
        s16 z;

        x = GetGPositionX(actor);
        z = GetGPositionZ(actor);
        AdjusGridXZByDirection(DIR_DOWN, &x, &z, 1);
        if (GetFirstActorOnGPosition(mmSystem, x, z, TRUE) != NULL) {
            blocked = TRUE;
        }
        RailActorAnim_SetState(actor, blocked);
    }
    return FALSE;
}

static void FieldPlayerCore_RequestSyncBGM(FieldPlayerCore *core) {
    GameData *gameData = GSYS_GetGameData(Field_GetGameSystem(core->field));
    FieldSound *fieldSound = GameData_GetFieldSoundSystem(gameData);
    u32 zoneId = Field_GetPlayerStateZoneID(core->field);

    FieldSound_SetBGMOnPlayerExStateChange(fieldSound, gameData, zoneId);
}
