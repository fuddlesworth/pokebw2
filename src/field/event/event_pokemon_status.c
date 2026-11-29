// The ROM names this file event_poke_status.c.
#include "types.h"
#include "app/party_list/party_list.h"
#include "app/pokemon_status/pokemon_status.h"
#include "field/event/event_pokemon_status.h"
#include "gfl/heap/heap.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_field_event.h"
#include "system/game/game_system.h"
#include "system/save_data/save_data_pokedex.h"

// The steps of both events
enum {
    STEP_FADE_OUT,
    STEP_CLOSE_FIELD,
    STEP_START_APP,
    STEP_OPEN_FIELD,
    STEP_FADE_IN,
    STEP_END,
};

// The party list events' work
typedef struct {
    GameSystem *gsys;
    Field *field;
    PokemonListParam *listParam;
    // The summary screen the list can show, or NULL
    PokemonStatusParam *summaryParam;
    u16 *picked;
    u16 *index;
} EventPokemonSelectWork;

// The move-forgetting summary screen's work
typedef struct {
    GameSystem *gsys;
    Field *field;
    PokemonStatusParam *summaryParam;
    u16 *forgot;
    u16 *slot;
} PokemonMoveReplaceWork;

static GameEventReturnCode EventPokemonSelect_Callback(GameEvent *event, u32 *state, void *data);
static GameEventReturnCode EventPokemonMoveReplace_Callback(GameEvent *event, u32 *state, void *data);

GameEvent *EventPokemonSelect_Create(GameSystem *gsys, void *args) {
    PokemonSelectArgs *selectArgs = args;
    GameData *gameData = GSYS_GetGameData(gsys);
    PokemonListParam *listParam =
        PokemonListParam_Create(gameData, selectArgs->mode, GameData_GetParty(gameData), HEAPID_GAME_EVENT);
    GameEvent *event = GameEvent_Create(gsys, NULL, EventPokemonSelect_Callback, sizeof(EventPokemonSelectWork));
    EventPokemonSelectWork *work = GameEvent_GetData(event);

    work->gsys = gsys;
    work->field = GSYS_GetField(gsys);
    work->listParam = listParam;
    work->summaryParam = NULL;
    work->picked = selectArgs->picked;
    work->index = selectArgs->index;
    return event;
}

GameEvent *EventMoveTutorPokemonSelect_Create(GameSystem *gsys, void *args) {
    MoveTutorPokemonSelectArgs *selectArgs = args;
    GameData *gameData = GSYS_GetGameData(gsys);
    PokemonListParam *listParam =
        PokemonListParam_Create(gameData, 0x18, GameData_GetParty(gameData), HEAPID_GAME_EVENT);
    GameEvent *event;
    EventPokemonSelectWork *work;

    listParam->learnable = selectArgs->learnable;
    listParam->move = selectArgs->move;
    event = GameEvent_Create(gsys, NULL, EventPokemonSelect_Callback, sizeof(EventPokemonSelectWork));
    work = GameEvent_GetData(event);
    work->gsys = gsys;
    work->field = GSYS_GetField(gsys);
    work->listParam = listParam;
    work->summaryParam = NULL;
    work->picked = selectArgs->picked;
    work->index = selectArgs->index;
    return event;
}

GameEvent *EventMusicalPokemonSelect_Create(GameSystem *gsys, void *args) {
    PokemonSelectArgs *selectArgs = args;
    GameData *gameData = GSYS_GetGameData(gsys);
    PokemonParty *party = GameData_GetParty(gameData);
    PokemonDexSave *pokedex = GameData_GetPokedex(gameData);
    PokemonListParam *listParam = PokemonListParam_Create(gameData, 0x19, party, HEAPID_GAME_EVENT);
    PokemonStatusParam *summaryParam =
        GFL_HeapAllocate(HEAPID_GAME_EVENT, sizeof(PokemonStatusParam), TRUE, "event_poke_status.c", 138);
    GameEvent *event;
    EventPokemonSelectWork *work;

    summaryParam->party = party;
    summaryParam->gameData = gameData;
    summaryParam->dataType = PSTATUS_DATA_PARTY;
    summaryParam->mode = PSTATUS_MODE_1;
    summaryParam->partyCount = PokemonParty_GetPkmCount(party);
    summaryParam->page = PSTATUS_PAGE_INFO;
    summaryParam->isNationalDex = PokemonDex_IsNationalObtained(pokedex);
    summaryParam->fromFieldMenu = FALSE;
    event = GameEvent_Create(gsys, NULL, EventPokemonSelect_Callback, sizeof(EventPokemonSelectWork));
    work = GameEvent_GetData(event);
    work->gsys = gsys;
    work->field = GSYS_GetField(gsys);
    work->listParam = listParam;
    work->summaryParam = summaryParam;
    work->picked = selectArgs->picked;
    work->index = selectArgs->index;
    return event;
}

static GameEventReturnCode EventPokemonSelect_Callback(GameEvent *event, u32 *state, void *data) {
    EventPokemonSelectWork *work = data;
    GameSystem *gsys = work->gsys;

    switch (*state) {
    case STEP_FADE_OUT:
        GameEvent_ChainNext(
            event, CallFieldMapEntranceOutTransitionDefault(gsys, work->field, FIELD_TRANSITION_FADE_BLACK, 0));
        *state = STEP_CLOSE_FIELD;
        break;
    case STEP_CLOSE_FIELD:
        GameEvent_ChainNext(event, CreateFieldCloseEvent(gsys, work->field));
        *state = STEP_START_APP;
        break;
    case STEP_START_APP:
        GameEvent_ChainNext(event, EventPokemonList_Create(gsys, work->field, work->listParam, work->summaryParam));
        *state = STEP_OPEN_FIELD;
        break;
    case STEP_OPEN_FIELD:
        GameEvent_ChainNext(event, EventFieldOpen_CreateHeadless(gsys));
        *state = STEP_FADE_IN;
        break;
    case STEP_FADE_IN:
        GameEvent_ChainNext(
            event, CallFieldMapEntranceInTransition(gsys, work->field, FIELD_TRANSITION_FADE_BLACK, 0, 1, 0, 0));
        *state = STEP_END;
        break;
    case STEP_END:
        // A signed compare: the index is an s32 in the original, which PokemonListParam doesn't declare yet
        if ((s32)work->listParam->index <= 5) {
            *work->index = work->listParam->index;
            *work->picked = TRUE;
        } else {
            *work->index = 0;
            *work->picked = FALSE;
        }
        GFL_HeapFree(work->listParam);
        if (work->summaryParam != NULL) {
            GFL_HeapFree(work->summaryParam);
        }
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

GameEvent *EventPokemonMoveReplace_Create(GameSystem *gsys, void *args) {
    PokemonMoveReplaceArgs *replaceArgs = args;
    GameData *gameData = GSYS_GetGameData(gsys);
    PokemonParty *party = GameData_GetParty(gameData);
    PokemonStatusParam *summaryParam =
        GFL_HeapAllocate(HEAPID_GAME_EVENT, sizeof(PokemonStatusParam), TRUE, "event_poke_status.c", 269);
    GameEvent *event;
    PokemonMoveReplaceWork *work;

    summaryParam->party = party;
    summaryParam->dataType = PSTATUS_DATA_PARTY;
    summaryParam->partyCount = PokemonParty_GetPkmCount(party);
    summaryParam->partyIndex = replaceArgs->partyIndex;
    summaryParam->page = PSTATUS_PAGE_SKILL;
    summaryParam->move = replaceArgs->move;
    if (replaceArgs->forgetHm == TRUE) {
        summaryParam->mode = PSTATUS_MODE_FORGET_HM;
    } else {
        summaryParam->mode = PSTATUS_MODE_FORGET_MOVE;
    }
    summaryParam->fromFieldMenu = FALSE;
    summaryParam->gameData = gameData;
    event = GameEvent_Create(gsys, NULL, EventPokemonMoveReplace_Callback, sizeof(PokemonMoveReplaceWork));
    work = GameEvent_GetData(event);
    work->gsys = gsys;
    work->field = GSYS_GetField(gsys);
    work->summaryParam = summaryParam;
    work->forgot = replaceArgs->forgot;
    work->slot = replaceArgs->slot;
    return event;
}

static GameEventReturnCode EventPokemonMoveReplace_Callback(GameEvent *event, u32 *state, void *data) {
    PokemonMoveReplaceWork *work = data;
    GameSystem *gsys = work->gsys;

    switch (*state) {
    case STEP_FADE_OUT:
        GameEvent_ChainNext(
            event, CallFieldMapEntranceOutTransitionDefault(gsys, work->field, FIELD_TRANSITION_FADE_BLACK, 0));
        *state = STEP_CLOSE_FIELD;
        break;
    case STEP_CLOSE_FIELD:
        GameEvent_ChainNext(event, CreateFieldCloseEvent(gsys, work->field));
        *state = STEP_START_APP;
        break;
    case STEP_START_APP:
        GSYS_QueueProc(gsys, OVERLAY_PSTATUS, &PSTATUS_PROC_FUNCTIONS, work->summaryParam);
        *state = STEP_OPEN_FIELD;
        break;
    case STEP_OPEN_FIELD:
        GameEvent_ChainNext(event, EventFieldOpen_CreateHeadless(gsys));
        *state = STEP_FADE_IN;
        break;
    case STEP_FADE_IN:
        GameEvent_ChainNext(
            event, CallFieldMapEntranceInTransition(gsys, work->field, FIELD_TRANSITION_FADE_BLACK, 0, 1, 0, 0));
        *state = STEP_END;
        break;
    case STEP_END:
        if (work->summaryParam->result == PSTATUS_RESULT_FORGET) {
            *work->slot = work->summaryParam->slot;
            *work->forgot = TRUE;
        } else {
            *work->slot = 0;
            *work->forgot = FALSE;
        }
        GFL_HeapFree(work->summaryParam);
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}
