// The ROM names this file p_status.c.
#include "app/pokemon_status/pokemon_status.h"
#include "app/pokemon_status/pokemon_status_local.h"
#include "constants/moves.h"
#include "constants/pokemon.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_random.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_ui.h"
#include "gfl/task/task_proc_system.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_data.h"

// The summary screen's process. Started without a parameter, as from a debug menu, it makes one of its own: a party
// of five test Pokémon, or with X held a box of thirty, some of them empty

#define DEBUG_PARTY_COUNT 5
#define DEBUG_BOX_COUNT 30

static BOOL PokemonStatus_ProcInit(GameProc *proc, u32 *state, void *data, void *work);
static BOOL PokemonStatus_ProcExit(GameProc *proc, u32 *state, void *data, void *work);
static BOOL PokemonStatus_ProcMain(GameProc *proc, u32 *state, void *data, void *work);

GameProcFunctions PSTATUS_PROC_FUNCTIONS = { PokemonStatus_ProcInit, PokemonStatus_ProcMain, PokemonStatus_ProcExit };

static BOOL PokemonStatus_ProcInit(GameProc *proc, u32 *state, void *data, void *arg) {
    PokemonStatusParam *param = data;
    PokemonStatusWork *work;
    PokemonParty *party;
    PartyPkm *partyPkm;
    BoxPkm *boxPkm;
    u8 i;

    switch (*state) {
    case 0:
        GFL_HeapCreateChild(HEAPID_USER, HEAPID_POKEMON_STATUS, 0x50000);
        work = GFL_ProcInitSubsystem(proc, sizeof(PokemonStatusWork), HEAPID_POKEMON_STATUS);
        MI_CpuFill8(work, 0, sizeof(PokemonStatusWork));
        work->heapId = HEAPID_POKEMON_STATUS;
        if (param == NULL) {
            param = GFL_HeapAllocate(HEAPID_USER, sizeof(PokemonStatusParam), FALSE, "p_status.c", 77);
            if (!(GCTX_HIDGetHeldKeys() & PAD_BUTTON_X)) {
                party = PokemonParty_Create(HEAPID_USER);
                PokemonParty_InitCore(party, 6);
                for (i = 0; i < DEBUG_PARTY_COUNT; i++) {
                    // The trainer ID 0xffffffff, not PKM_ID_RANDOM
                    partyPkm = PokemonParty_NewTempPkm(i + 3, 10, 0xffffffff, HEAPID_USER);
                    {
                        // "ブラック", Black
                        u16 otName[5] = { 0x30d6, 0x30e9, 0x30c3, 0x30af, 0xffff };

                        PokemonParty_SetParam(partyPkm, PKM_PARAM_OT_NAME_RAW, (u32)otName);
                    }
                    PokemonParty_SetParam(partyPkm, PKM_PARAM_OT_GENDER, 0);
                    PokemonParty_AddPkm(party, partyPkm);
                    GFL_HeapFree(partyPkm);
                }
                param->partyIndex = 0;
                param->party = party;
                param->dataType = PSTATUS_DATA_PARTY;
                param->partyCount = DEBUG_PARTY_COUNT;
            } else {
                param->party =
                    GFL_HeapAllocate(HEAPID_USER, PML_GetPkmRawSize() * DEBUG_BOX_COUNT, TRUE, "p_status.c", 129);
                param->dataType = PSTATUS_DATA_BOX;
                param->partyCount = DEBUG_BOX_COUNT;
                param->partyIndex = PSTATUS_PARTY_INDEX_NONE;
                for (i = 0; i < param->partyCount; i++) {
                    boxPkm = (BoxPkm *)((u8 *)param->party + PML_GetPkmRawSize() * i);
                    PML_PkmInit(boxPkm);
                    if (GFL_RandomLCAlt(3) != 0) {
                        PML_CreateTempPkm(boxPkm, i + 1, 50, PKM_ID_RANDOM);
                        {
                            // "ブラック", Black
                            u16 otName[5] = { 0x30d6, 0x30e9, 0x30c3, 0x30af, 0xffff };

                            PML_PkmSetParam(boxPkm, PKM_PARAM_OT_NAME_RAW, (u32)otName);
                        }
                        PML_PkmSetParam(boxPkm, PKM_PARAM_OT_GENDER, 0);
                        if (param->partyIndex == PSTATUS_PARTY_INDEX_NONE) {
                            param->partyIndex = i;
                        }
                    }
                }
            }
            param->mode = PSTATUS_MODE_NORMAL;
            param->page = PSTATUS_PAGE_INFO;
            param->fromFieldMenu = TRUE;
            param->isNationalDex = TRUE;
            param->gameData = GameData_Create(HEAPID_USER);
            if (GCTX_HIDGetHeldKeys() & PAD_BUTTON_X) {
                param->mode = PSTATUS_MODE_FORGET_MOVE;
                param->fromFieldMenu = FALSE;
                param->move = MOVE_SCRATCH;
            }
            if (GCTX_HIDGetHeldKeys() & PAD_BUTTON_R) {
                param->mode = PSTATUS_MODE_1;
                param->fromFieldMenu = FALSE;
            }
            GCTX_HIDSetUsingTouch(TRUE);
        }
        work->param = param;
        *state = 1;
        break;
    case 1:
        if (PokemonStatus_Init(arg) == TRUE) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static BOOL PokemonStatus_ProcExit(GameProc *proc, u32 *state, void *data, void *arg) {
    PokemonStatusWork *work = arg;

    if (PokemonStatus_Exit(work) == FALSE) {
        return FALSE;
    }
    if (data == NULL) {
        GameData_Free(work->param->gameData);
        GFL_HeapFree(work->param->party);
        GFL_HeapFree(work->param);
    }
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_POKEMON_STATUS);
    return TRUE;
}

static BOOL PokemonStatus_ProcMain(GameProc *proc, u32 *state, void *data, void *arg) {
    int result = PokemonStatus_Main(arg);

    if (result == PSTATUS_RESULT_BACK) {
        return TRUE;
    }
    if (result == PSTATUS_RESULT_CLOSE) {
        return TRUE;
    }
    return FALSE;
}
