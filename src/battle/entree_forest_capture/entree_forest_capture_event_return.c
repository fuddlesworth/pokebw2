// Named after the string event_pdc_return.c the overlay embeds
#include "types.h"
#include "app/name_input/name_input_setup.h"
#include "app/pokedex/pokedex_registration.h"
#include "battle/entree_forest_capture/entree_forest_capture_event_return.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "constants/text_banks.h"
#include "field/player/player_state.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "pml/pml_met_data.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_data.h"
#include "system/game/game_event_work.h"
#include "system/game/game_record.h"
#include "system/join_avenue/join_avenue_data.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_box.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/save_data/save_data_save_control.h"
#include "system/zone/zone_data.h"

#define HEAPID_PDC_RETURN 0x8b

// Set once the player knows whose PC the boxes are
#define FLAG_PDC_RETURN_BOX_MESSAGE 0x96b

// The steps of EventPdcReturn_Main: register the Pokémon, offer it a nickname, take the name, then store it
enum {
    PDC_RETURN_SEQUENCE_REGISTER,
    PDC_RETURN_SEQUENCE_NICKNAME,
    PDC_RETURN_SEQUENCE_NAME_ENTRY,
    PDC_RETURN_SEQUENCE_STORE,
    PDC_RETURN_SEQUENCE_END,
};

typedef struct {
    NameEntryParam *nameEntry;
    // The player's name, then the nickname
    StrBuf *name;
    PokedexRegistrationParam dex;
    // Where the Pokémon goes when the party is full
    StrBuf *boxMessage;
    u32 box;
    u16 heapId;
    GameProcManager *procManager;
} EventPdcReturnWork;

static BOOL EventPdcReturn_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL EventPdcReturn_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL EventPdcReturn_Main(GameProc *proc, u32 *state, void *param, void *work);

const GameProcFunctions EVENT_PDC_RETURN_PROC_FUNCTIONS = {
    EventPdcReturn_Init,
    EventPdcReturn_Main,
    EventPdcReturn_Exit,
};

EventPdcReturnParam *EventPdcReturn_CreateParam(GameData *gameData, u32 result, PartyPkm *pkm, HeapID heapId) {
    EventPdcReturnParam *param = GFL_HeapAllocate(heapId, sizeof(EventPdcReturnParam), FALSE, "event_pdc_return.c", 96);

    param->gameData = gameData;
    param->result = result;
    param->pkm = pkm;
    return param;
}

void EventPdcReturn_FreeParam(EventPdcReturnParam *param) {
    GFL_HeapFree(param);
}

static BOOL EventPdcReturn_Init(GameProc *proc, u32 *state, void *param, void *work) {
    EventPdcReturnWork *wk;

    GFL_HeapCreateChild(1, HEAPID_PDC_RETURN, 0x1000);
    wk = GFL_ProcInitSubsystem(proc, sizeof(EventPdcReturnWork), HEAPID_PDC_RETURN);
    wk->name = GFL_StringBufCreate(32, HEAPID_PDC_RETURN);
    wk->nameEntry = NULL;
    wk->boxMessage = NULL;
    wk->box = 0;
    wk->heapId = HEAPID_PDC_RETURN;
    wk->procManager = CreateGameProcManager(wk->heapId);
    return TRUE;
}

static BOOL EventPdcReturn_Exit(GameProc *proc, u32 *state, void *param, void *work) {
    EventPdcReturnWork *wk = work;

    FreeGameProcManager(wk->procManager);
    if (wk->boxMessage != NULL) {
        GFL_StringBufFree(wk->boxMessage);
    }
    GFL_StringBufFree(wk->name);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_PDC_RETURN);
    return TRUE;
}

static BOOL EventPdcReturn_Main(GameProc *proc, u32 *state, void *param, void *work) {
    EventPdcReturnWork *wk = work;
    EventPdcReturnParam *prm = param;
    BOOL procRunning;
    PokeParty *party;
    PlayerInfo *playerInfo;
    PokeDexSave *pokedex;
    BoxSaveAccessor *boxes;
    GameRecords *records;
    BOOL nationalDex;
    MsgData *msgData;
    BOOL firstCatch;
    int box;
    int slot;
    StrBuf *oldName;
    BOOL nickname;

    procRunning = GFL_ProcManagerUpdate(wk->procManager);
    if (procRunning == TRUE) {
        return FALSE;
    }
    switch (*state) {
    case PDC_RETURN_SEQUENCE_REGISTER:
        party = GameData_GetParty(prm->gameData);
        playerInfo = GetGameDataPlayerInfo(prm->gameData);
        pokedex = GameData_GetPokedex(prm->gameData);
        boxes = GameData_GetBoxSaveAccessor(prm->gameData);
        if (prm->result == PDC_RESULT_CAUGHT) {
            records = GameData_GetRecords(prm->gameData);
            RecordAddOne(records, 7);
            RecordAddOne(records, 0x54);
            JoinAvenue_RecordActivity(0x1f);
            textCopy(playerInfo->name, wk->name);
            PokemonParty_SetParam(prm->pkm, PKM_PARAM_OT_NAME, (u32)wk->name);
            if (PokemonParty_GetPkmCount(party) >= PokemonParty_GetCapacity(party)) {
                box = BoxSaveAccessor_GetLastOpenedBox(boxes);
                slot = 0;
                BoxSaveAccessor_GetNextFreeBoxSlot(boxes, &box, &slot);
                wk->box = box;
                msgData =
                    GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_POKEDEX_DETAIL, HEAPID_PDC_RETURN);
                wk->boxMessage = GFL_MessageDataLoadStringBufferNew(
                    msgData,
                    EventWork_FlagGet(GameData_GetEventWork(prm->gameData), FLAG_PDC_RETURN_BOX_MESSAGE) ? 0xb2 : 0xb1);
                GFL_MessageDataFree(msgData);
            }
            PokemonParty_SetupMetData(
                prm->pkm, 0, playerInfo,
                ZoneData_GetPlaceNameID(PlayerState_GetZoneID(GameData_GetPlayerState(prm->gameData))), wk->heapId);
            firstCatch = FALSE;
            nationalDex = PokemonDex_IsNationalObtained(pokedex);
            if (!PokemonDex_IsCaught(pokedex, PokemonParty_GetParam(prm->pkm, PKM_PARAM_SPECIES, NULL))) {
                firstCatch = TRUE;
            }
            PokemonDex_RegistPkm(pokedex, prm->pkm);
            addPkmToDex(pokedex, prm->pkm);
            wk->dex.pkm = prm->pkm;
            wk->dex.nationalDex = nationalDex;
            wk->dex.boxMessage = wk->boxMessage;
            wk->dex.boxes = boxes;
            wk->dex.box = wk->box;
            wk->dex.gameData = prm->gameData;
            if (firstCatch) {
                wk->dex.mode = 0;
            } else {
                wk->dex.mode = 1;
            }
            QueueGameProc(wk->procManager, OVERLAY_ID(297), &POKEDEX_REGISTRATION_PROC_FUNCTIONS, &wk->dex);
            (*state)++;
        } else {
            if (prm->result == PDC_RESULT_SEEN) {
                PokemonDex_RegistPkm(pokedex, prm->pkm);
            }
            *state = PDC_RETURN_SEQUENCE_END;
        }
        break;
    case PDC_RETURN_SEQUENCE_NICKNAME:
        // Already tested above, so always true
        if (procRunning != TRUE) {
            boxes = GameData_GetBoxSaveAccessor(prm->gameData);
            nickname = FALSE;
            if (wk->dex.nickname == TRUE) {
                nickname = TRUE;
            }
            if (nickname) {
                wk->nameEntry = pokemonNameEntry(wk->heapId, prm->pkm, 10, NULL, wk->boxMessage, boxes, wk->box,
                                                 getTrainerGameInfoAddress(GameData_GetSaveControl(prm->gameData)));
                QueueGameProc(wk->procManager, OVERLAY_ID(280), &NAME_ENTRY_PROC_FUNCTIONS, wk->nameEntry);
                (*state)++;
            } else {
                *state = PDC_RETURN_SEQUENCE_STORE;
            }
        } else {
            return FALSE;
        }
        break;
    case PDC_RETURN_SEQUENCE_NAME_ENTRY:
        if (procRunning != TRUE) {
            if (NameEntryParam_IsCanceled(wk->nameEntry) == FALSE) {
                oldName = GFL_StringBufCreate(32, wk->heapId);
                NameEntryParam_GetName(wk->nameEntry, wk->name);
                PokemonParty_GetParam(prm->pkm, PKM_PARAM_NICKNAME, oldName);
                PokemonParty_SetParam(prm->pkm, PKM_PARAM_NICKNAME, (u32)wk->name);
                if (NameEntryParam_CompareName(wk->nameEntry, oldName) == FALSE) {
                    RecordAddOne(GameData_GetRecords(prm->gameData), 0x1e);
                }
                GFL_StringBufFree(oldName);
            }
            NameEntryParam_Free(wk->nameEntry);
            wk->nameEntry = NULL;
            (*state)++;
        } else {
            return FALSE;
        }
        break;
    case PDC_RETURN_SEQUENCE_STORE:
        party = GameData_GetParty(prm->gameData);
        if (wk->boxMessage == NULL) {
            PokemonParty_AddPkm(party, prm->pkm);
        } else {
            BoxSaveAccessor_InsertPkm(GameData_GetBoxSaveAccessor(prm->gameData), PokemonParty_GetBoxPkm(prm->pkm));
        }
        (*state)++;
        break;
    case PDC_RETURN_SEQUENCE_END:
    default:
        return TRUE;
    }
    return FALSE;
}
