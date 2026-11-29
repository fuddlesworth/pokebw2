#include "types.h"
#include "field/actor/actor.h"
#include "field/map/map.h"
#include "field/script/script.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_string_buffer.h"
#include "system/game/game_data.h"
#include "system/game/game_event_work.h"
#include "system/game/game_system.h"
#include "system/ui/ui_word_set.h"

void UpdateScriptFieldWork(ScriptFieldWork *fieldWork, GameSystem *gsys) {
    Field *field;

    field = GSYS_GetField(gsys);
    MIi_CpuClear32(0, fieldWork, sizeof(ScriptFieldWork));
    fieldWork->field = field;
    if (field != NULL) {
        fieldWork->messageBGSystem = Field_GetMessageBGSystem(field);
    }
}

ScriptWork *ScriptWork_Create(HeapID heapId, GameSystem *gsys, GameEvent *event, u16 scriptId, u32 param,
                              u32 featureLevel) {
    ScriptWork *work;
    u32 reduced;

    work = GFL_HeapAllocate(heapId, sizeof(ScriptWork), TRUE, "script_work.c", 0xaf);
    work->magic = SCRIPT_WORK_MAGIC;
    work->heapId = heapId;
    work->gsys = gsys;
    work->event = event;
    work->scriptId = scriptId;
    work->parentActor = NULL;
    work->param = param;
    work->featureLevel = featureLevel;
    reduced = FieldScript_IsVMFeatureSetReduced(featureLevel);
    work->reducedFeatureLevel = reduced;
    if (reduced == 0) {
        work->wordSet = GFL_WordSetSystemCreate(0x1c, 0x40, heapId);
        work->mainStringBuf = GFL_StringBufCreate(0x500, heapId);
        work->altStringBuf = GFL_StringBufCreate(0x500, heapId);
    } else {
        work->wordSet = NULL;
        work->mainStringBuf = NULL;
        work->altStringBuf = NULL;
    }
    work->subwork = InitScriptSubwork(work, heapId);
    UpdateScriptFieldWork(&work->fieldWork, gsys);
    if (work->reducedFeatureLevel == 0) {
        FieldScriptSubEvent_ResetAll();
    }
    return work;
}

void ScriptWork_Free(ScriptWork *work) {
    work->magic = 0;
    if (work->wordSet != NULL) {
        GFL_WordSetSystemFree(work->wordSet);
    }
    if (work->mainStringBuf != NULL) {
        GFL_StringBufFree(work->mainStringBuf);
    }
    if (work->altStringBuf != NULL) {
        GFL_StringBufFree(work->altStringBuf);
    }
    FreeScriptSubwork(work->subwork);
    GFL_HeapFree(work);
}

GameEvent *ScriptWork_GetEvent(ScriptWork *work) {
    return work->event;
}

GameSystem *ScriptWork_GetGameSystem(ScriptWork *work) {
    return work->gsys;
}

ScriptFieldWork *ScriptWork_GetFieldWork(ScriptWork *work) {
    UpdateScriptFieldWork(&work->fieldWork, work->gsys);
    return &work->fieldWork;
}

ScriptSubwork *ScriptWork_GetSubwork(ScriptWork *work) {
    return work->subwork;
}

WordSet *ScriptWork_GetWordSet(ScriptWork *work) {
    return work->wordSet;
}

StringBuf *ScriptWork_GetMainStringBuf(ScriptWork *work) {
    return work->mainStringBuf;
}

StringBuf *ScriptWork_GetAltStringBuf(ScriptWork *work) {
    return work->altStringBuf;
}

void ScriptWork_SetSignFont(ScriptWork *work, Font *font) {
    work->signFont = font;
}

Font *ScriptWork_GetSignFont(ScriptWork *work) {
    return work->signFont;
}

u8 *ScriptWork_GetSEBitMask(ScriptWork *work) {
    return &work->seBitMask;
}

u16 ScriptWork_GetSCRID(ScriptWork *work) {
    return work->scriptId;
}

FieldActor *ScriptWork_GetParentActor(ScriptWork *work) {
    return work->parentActor;
}

void ScriptWork_SetParentActor(ScriptWork *work, FieldActor *actor) {
    work->parentActor = actor;
    if (actor != NULL) {
        *ScriptWork_GetLocalWork(work, 0x8011) = GetActorUID(actor);
    }
}

void **ScriptWork_GetUserHeapPtr(ScriptWork *work) {
    return &work->userHeap;
}

void *ScriptWork_GetUserHeap(ScriptWork *work) {
    return work->userHeap;
}

void ScriptWork_FreeUserHeap(ScriptWork *work) {
    if (work->userHeap != NULL) {
        GFL_HeapFree(work->userHeap);
        work->userHeap = NULL;
    }
}

u16 *ScriptWork_GetLocalWork(ScriptWork *work, u16 id) {
    return &work->localWork[id - 0x8000];
}

u16 *ScriptWork_GetWorkAddr(ScriptWork *work, GameData *gameData, u16 id) {
    EventWork *eventWork = GameData_GetEventWork(gameData);
    if (id < 0x4000) {
        return NULL;
    }
    if (id < 0x8000) {
        return EventWork_GetWorkPtr(eventWork, id);
    }
    if (id < 0xc000) {
        return ScriptWork_GetLocalWork(work, id);
    }
    return NULL;
}

u16 ScriptWork_ResolveHybridValue(ScriptWork *work, GameData *gameData, u16 value) {
    u16 *ptr = ScriptWork_GetWorkAddr(work, gameData, value);
    if (ptr != NULL) {
        value = *ptr;
    }
    return value;
}

BOOL ScriptWork_SetWorkValue(ScriptWork *work, u16 id, u32 value) {
    GameData *gameData = GSYS_GetGameData(work->gsys);
    u16 *ptr = ScriptWork_GetWorkAddr(work, gameData, id);
    if (ptr == NULL) {
        return FALSE;
    }
    *ptr = value;
    return TRUE;
}

void ScriptWork_SetParams(ScriptWork *work, u16 value8000, u32 value8001, u16 value8002, u16 value8003) {
    ScriptWork_SetWorkValue(work, 0x8000, value8000);
    ScriptWork_SetWorkValue(work, 0x8001, value8001);
    ScriptWork_SetWorkValue(work, 0x8002, value8002);
    ScriptWork_SetWorkValue(work, 0x8003, value8003);
}

void *ScriptWork_CreateVarCopy(ScriptWork *work) {
    void *copy;
    u16 *vars;

    copy = GFL_HeapAllocate(work->heapId, 0x7e, TRUE, "script_work.c", 0x21b);
    vars = ScriptWork_GetLocalWork(work, 0x8020);
    MIi_CpuCopy16(vars, copy, 0x7e);
    return copy;
}

void ScriptWork_RestoreVarCopy(ScriptWork *work, void *copy) {
    u16 *vars;

    vars = ScriptWork_GetLocalWork(work, 0x8020);
    MIi_CpuCopy16(copy, vars, 0x7e);
    GFL_HeapFree(copy);
}

void ScriptWork_SetActorAnimProc(ScriptWork *work, FieldActorAnimProc *proc) {
    work->actorAnimProc = proc;
}

FieldActorAnimProc *ScriptWork_GetActorAnimProc(ScriptWork *work) {
    return work->actorAnimProc;
}

void ScriptWork_SetStadiumTrainers(ScriptWork *work, StadiumTrainerEntry *trainers) {
    work->stadiumTrainers = trainers;
}

StadiumTrainerEntry *ScriptWork_GetStadiumTrainers(ScriptWork *work) {
    return work->stadiumTrainers;
}

TrainerClashSlot *ScriptWork_GetTrainerState(ScriptWork *work, int index) {
    return &work->trainerState[index];
}
