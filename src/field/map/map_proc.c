// The field map's process, which makes the field's heaps and its Field (fieldmap.c) and runs the field's routines.
// The ROM doesn't name the file; the name is a guess. Its FIELD_MAP_PROC_FUNCS lies ahead of fieldmap.c's smallest
// table, and no layout of one file gives that: a global that no code refers to gets a section of its own after the
// shared one, and the shared one starts with its smallest object. Names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)
#include "types.h"
#include "field/event/event_pokemon_form.h"
#include "field/field_internal.h"
#include "field/map/map.h"
#include "field/player/player_state.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_proc_system.h"
#include "system/game/game_system.h"
#include "system/net/net_game_comm.h"

// The field menu's heap, which the field map's heap leaves room for, and the cell actors' heap, in memory of its own
#define FIELD_MENU_HEAP_SIZE 0xf000
#define FIELD_CELL_ACTOR_HEAP_SIZE 0x10000

// The steps of FieldMapProc_Init
enum {
    SEQUENCE_CREATE_FIELD,
    SEQUENCE_END_COMM,
};

u8 g_FieldHeapMemory[FIELD_CELL_ACTOR_HEAP_SIZE];

const GameProcFunctions FIELD_MAP_PROC_FUNCS = { FieldMapProc_Init, FieldMapProc_Update, FieldMapProc_End };

BOOL FieldMapProc_Init(GameProc *proc, u32 *seq, void *param, void *work) {
    GameSystem *gsys = param;

    switch (*seq) {
    case SEQUENCE_CREATE_FIELD: {
        Field **procWork;
        u32 heapSize = GetFieldMapZoneHeapSize(PlayerState_GetZoneID(GSYS_GetPlayerState(gsys))) - FIELD_MENU_HEAP_SIZE;

        GFL_HeapCreateChild(HEAPID_USER, HEAPID_FIELD_MAP, heapSize);
        GFL_HeapCreateChild(HEAPID_USER, HEAPID_FIELD_MENU, FIELD_MENU_HEAP_SIZE);
        GFL_HeapCreateChild(HEAPID_FIELD_MAP, HEAPID_FIELD_PARTICLE, 0xc000);
        GFL_HeapCreateRoot(g_FieldHeapMemory, FIELD_CELL_ACTOR_HEAP_SIZE, HEAPID_FIELD_CELL_ACTOR);
        GFL_HeapCreateChild(HEAPID_FIELD_CELL_ACTOR, HEAPID_FIELD_WEATHER, 0x6400);
        GFL_HeapCreateChild(HEAPID_FIELD_CELL_ACTOR, HEAPID_FIELD_PLACE_NAME, 0x7400);
        GFL_HeapCreateChild(HEAPID_FIELD_CELL_ACTOR, HEAPID_FIELD_SCENE_AREA, 0x500);
        procWork = GFL_ProcInitSubsystem(proc, sizeof(Field *), HEAPID_FIELD_MAP);
        *procWork = Field_Create(gsys, HEAPID_FIELD_MAP);
        GSYS_SetField(gsys, *procWork);
        (*seq)++;
        break;
    }
    case SEQUENCE_END_COMM:
        // Without the C-Gear, the beacon search and Entralink end
        if (!GSYS_IsCGearOn(gsys)) {
            GameCommSystem *comm = GSYS_GetGameCommSystem(gsys);

            switch (GameCommSystem_BootCheck(comm)) {
            case GAME_COMM_NO_BEACON_SEARCH:
            case GAME_COMM_NO_INTRUDE:
                GameCommSystem_ExitRequest(comm);
                break;
            }
        }
        CheckResetKeldeoOrdinaryForme(gsys);
        return TRUE;
    }
    return FALSE;
}

BOOL FieldMapProc_Update(GameProc *proc, u32 *seq, void *param, void *work) {
    if (Field_CallRoutines(param, *(Field **)work) == TRUE) {
        return TRUE;
    }
    return FALSE;
}

BOOL FieldMapProc_End(GameProc *proc, u32 *seq, void *param, void *work) {
    GameSystem *gsys = param;

    Field_Free(*(Field **)work);
    GSYS_SetField(gsys, NULL);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_FIELD_SCENE_AREA);
    GFL_HeapDelete(HEAPID_FIELD_WEATHER);
    GFL_HeapDelete(HEAPID_FIELD_PLACE_NAME);
    GFL_HeapDelete(HEAPID_FIELD_CELL_ACTOR);
    GFL_HeapDelete(HEAPID_FIELD_PARTICLE);
    GFL_HeapDelete(HEAPID_FIELD_MENU);
    GFL_HeapDelete(HEAPID_FIELD_MAP);
    CheckResetKeldeoOrdinaryForme(gsys);
    return TRUE;
}
