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

#define HEAPID_ENTREE_FOREST_CAPTURE_RETURN 0x8b

// Set once the player knows whose PC the boxes are
#define FLAG_ENTREE_FOREST_CAPTURE_RETURN_BOX_MESSAGE 0x96b

// The steps of EventEntreeForestCaptureReturn_Main: register the Pokémon, offer it a nickname, take the name, then
// store it
enum {
    ENTREE_FOREST_CAPTURE_RETURN_SEQUENCE_REGISTER,
    ENTREE_FOREST_CAPTURE_RETURN_SEQUENCE_NICKNAME,
    ENTREE_FOREST_CAPTURE_RETURN_SEQUENCE_NAME_ENTRY,
    ENTREE_FOREST_CAPTURE_RETURN_SEQUENCE_STORE,
    ENTREE_FOREST_CAPTURE_RETURN_SEQUENCE_END,
};

typedef struct {
    NameEntryParam *nameEntry;
    // The player's name, then the nickname
    StringBuf *name;
    PokedexRegistrationParam dex;
    // Where the Pokémon goes when the party is full
    StringBuf *boxMessage;
    u32 box;
    u16 heapId;
    GameProcManager *procManager;
} EventEntreeForestCaptureReturnWork;

static BOOL EventEntreeForestCaptureReturn_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL EventEntreeForestCaptureReturn_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL EventEntreeForestCaptureReturn_Main(GameProc *proc, u32 *state, void *param, void *work);

const GameProcFunctions EVENT_ENTREE_FOREST_CAPTURE_RETURN_PROC_FUNCTIONS = {
    EventEntreeForestCaptureReturn_Init,
    EventEntreeForestCaptureReturn_Main,
    EventEntreeForestCaptureReturn_Exit,
};

EventEntreeForestCaptureReturnParam *EventEntreeForestCaptureReturn_CreateParam(GameData *gameData, u32 result,
                                                                                PartyPkm *pkm, HeapID heapId) {
    EventEntreeForestCaptureReturnParam *param =
        GFL_HeapAllocate(heapId, sizeof(EventEntreeForestCaptureReturnParam), FALSE, "event_pdc_return.c", 96);

    param->gameData = gameData;
    param->result = result;
    param->pkm = pkm;
    return param;
}

void EventEntreeForestCaptureReturn_FreeParam(EventEntreeForestCaptureReturnParam *param) {
    GFL_HeapFree(param);
}

static BOOL EventEntreeForestCaptureReturn_Init(GameProc *proc, u32 *state, void *param, void *data) {
    EventEntreeForestCaptureReturnWork *work;

    GFL_HeapCreateChild(1, HEAPID_ENTREE_FOREST_CAPTURE_RETURN, 0x1000);
    work = GFL_ProcInitSubsystem(proc, sizeof(EventEntreeForestCaptureReturnWork), HEAPID_ENTREE_FOREST_CAPTURE_RETURN);
    work->name = GFL_StringBufCreate(32, HEAPID_ENTREE_FOREST_CAPTURE_RETURN);
    work->nameEntry = NULL;
    work->boxMessage = NULL;
    work->box = 0;
    work->heapId = HEAPID_ENTREE_FOREST_CAPTURE_RETURN;
    work->procManager = CreateGameProcManager(work->heapId);
    return TRUE;
}

static BOOL EventEntreeForestCaptureReturn_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    EventEntreeForestCaptureReturnWork *work = data;

    FreeGameProcManager(work->procManager);
    if (work->boxMessage != NULL) {
        GFL_StringBufFree(work->boxMessage);
    }
    GFL_StringBufFree(work->name);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_ENTREE_FOREST_CAPTURE_RETURN);
    return TRUE;
}

static BOOL EventEntreeForestCaptureReturn_Main(GameProc *proc, u32 *state, void *param, void *data) {
    EventEntreeForestCaptureReturnWork *work = data;
    EventEntreeForestCaptureReturnParam *prm = param;
    BOOL procRunning;
    PokemonParty *party;
    PlayerInfo *playerInfo;
    PokemonDexSave *pokedex;
    BoxSaveAccessor *boxes;
    GameRecords *records;
    BOOL nationalDex;
    MessageData *messageData;
    BOOL firstCatch;
    int box;
    int slot;
    StringBuf *oldName;
    BOOL nickname;

    procRunning = GFL_ProcManagerUpdate(work->procManager);
    if (procRunning == TRUE) {
        return FALSE;
    }
    switch (*state) {
    case ENTREE_FOREST_CAPTURE_RETURN_SEQUENCE_REGISTER:
        party = GameData_GetParty(prm->gameData);
        playerInfo = GetGameDataPlayerInfo(prm->gameData);
        pokedex = GameData_GetPokedex(prm->gameData);
        boxes = GameData_GetBoxSaveAccessor(prm->gameData);
        if (prm->result == ENTREE_FOREST_CAPTURE_RESULT_CAUGHT) {
            records = GameData_GetRecords(prm->gameData);
            RecordAddOne(records, 7);
            RecordAddOne(records, 0x54);
            JoinAvenue_RecordActivity(0x1f);
            textCopy(playerInfo->name, work->name);
            PokemonParty_SetParam(prm->pkm, PKM_PARAM_OT_NAME, (u32)work->name);
            if (PokemonParty_GetPkmCount(party) >= PokemonParty_GetCapacity(party)) {
                box = BoxSaveAccessor_GetLastOpenedBox(boxes);
                slot = 0;
                BoxSaveAccessor_GetNextFreeBoxSlot(boxes, &box, &slot);
                work->box = box;
                messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_POKEDEX_DETAIL,
                                                        HEAPID_ENTREE_FOREST_CAPTURE_RETURN);
                work->boxMessage = GFL_MessageDataLoadStringBufferNew(
                    messageData, EventWork_FlagGet(GameData_GetEventWork(prm->gameData),
                                                   FLAG_ENTREE_FOREST_CAPTURE_RETURN_BOX_MESSAGE)
                                     ? 0xb2
                                     : 0xb1);
                GFL_MessageDataFree(messageData);
            }
            PokemonParty_SetupMetData(
                prm->pkm, 0, playerInfo,
                ZoneData_GetPlaceNameID(PlayerState_GetZoneID(GameData_GetPlayerState(prm->gameData))), work->heapId);
            firstCatch = FALSE;
            nationalDex = PokemonDex_IsNationalObtained(pokedex);
            if (!PokemonDex_IsCaught(pokedex, PokemonParty_GetParam(prm->pkm, PKM_PARAM_SPECIES, NULL))) {
                firstCatch = TRUE;
            }
            PokemonDex_RegistPkm(pokedex, prm->pkm);
            addPkmToDex(pokedex, prm->pkm);
            work->dex.pkm = prm->pkm;
            work->dex.nationalDex = nationalDex;
            work->dex.boxMessage = work->boxMessage;
            work->dex.boxes = boxes;
            work->dex.box = work->box;
            work->dex.gameData = prm->gameData;
            if (firstCatch) {
                work->dex.mode = 0;
            } else {
                work->dex.mode = 1;
            }
            QueueGameProc(work->procManager, OVERLAY_ID(297), &POKEDEX_REGISTRATION_PROC_FUNCTIONS, &work->dex);
            (*state)++;
        } else {
            if (prm->result == ENTREE_FOREST_CAPTURE_RESULT_SEEN) {
                PokemonDex_RegistPkm(pokedex, prm->pkm);
            }
            *state = ENTREE_FOREST_CAPTURE_RETURN_SEQUENCE_END;
        }
        break;
    case ENTREE_FOREST_CAPTURE_RETURN_SEQUENCE_NICKNAME:
        // Already tested above, so always true
        if (procRunning != TRUE) {
            boxes = GameData_GetBoxSaveAccessor(prm->gameData);
            nickname = FALSE;
            if (work->dex.nickname == TRUE) {
                nickname = TRUE;
            }
            if (nickname) {
                work->nameEntry = pokemonNameEntry(work->heapId, prm->pkm, 10, NULL, work->boxMessage, boxes, work->box,
                                                   getTrainerGameInfoAddress(GameData_GetSaveControl(prm->gameData)));
                QueueGameProc(work->procManager, OVERLAY_ID(280), &NAME_ENTRY_PROC_FUNCTIONS, work->nameEntry);
                (*state)++;
            } else {
                *state = ENTREE_FOREST_CAPTURE_RETURN_SEQUENCE_STORE;
            }
        } else {
            return FALSE;
        }
        break;
    case ENTREE_FOREST_CAPTURE_RETURN_SEQUENCE_NAME_ENTRY:
        if (procRunning != TRUE) {
            if (NameEntryParam_IsCanceled(work->nameEntry) == FALSE) {
                oldName = GFL_StringBufCreate(32, work->heapId);
                NameEntryParam_GetName(work->nameEntry, work->name);
                PokemonParty_GetParam(prm->pkm, PKM_PARAM_NICKNAME, oldName);
                PokemonParty_SetParam(prm->pkm, PKM_PARAM_NICKNAME, (u32)work->name);
                if (NameEntryParam_CompareName(work->nameEntry, oldName) == FALSE) {
                    RecordAddOne(GameData_GetRecords(prm->gameData), 0x1e);
                }
                GFL_StringBufFree(oldName);
            }
            NameEntryParam_Free(work->nameEntry);
            work->nameEntry = NULL;
            (*state)++;
        } else {
            return FALSE;
        }
        break;
    case ENTREE_FOREST_CAPTURE_RETURN_SEQUENCE_STORE:
        party = GameData_GetParty(prm->gameData);
        if (work->boxMessage == NULL) {
            PokemonParty_AddPkm(party, prm->pkm);
        } else {
            BoxSaveAccessor_InsertPkm(GameData_GetBoxSaveAccessor(prm->gameData), PokemonParty_GetBoxPkm(prm->pkm));
        }
        (*state)++;
        break;
    case ENTREE_FOREST_CAPTURE_RETURN_SEQUENCE_END:
    default:
        return TRUE;
    }
    return FALSE;
}
