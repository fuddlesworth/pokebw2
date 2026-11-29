#include "types.h"
#include "app/name_input/name_input_setup.h"
#include "field/event/event_phrase_input.h"
#include "field/script/script.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/text/text_string_buffer.h"
#include "struct_decls.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_field_event.h"
#include "system/game/game_system.h"
#include "system/game/game_vm.h"
#include "system/net/net_beacon_status.h"
#include "system/net/net_game_beacon.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_dream_world.h"
#include "system/save_data/save_data_save_control.h"
#include "system/ui/ui_word_set.h"

// The longest name of modes NAME_ENTRY_GREETING to NAME_ENTRY_PASSERBY_MESSAGE
static const u8 sMaxLengths[3] = { 8, 8, 8 };

GameEvent *EventPhraseInput_Create(GameSystem *gsys, Field *field, GameEvent *parent, unsigned int mode, u16 *result) {
    GameEvent *event;
    struct EventPhraseInputData *data;
    SaveControl *save;

    event = GameEvent_Create(gsys, parent, EventPhraseInput_Callback, sizeof(struct EventPhraseInputData));
    data = GameEvent_GetData(event);
    data->gsys = gsys;
    data->gameData = GSYS_GetGameData(gsys);
    data->field = field;
    data->result = result;
    data->mode = mode;
    data->heapId = 4;
    save = GameData_GetSaveControl(data->gameData);
    data->trainerInfo = getTrainerGameInfoAddress(save);
    save = GameData_GetSaveControl(data->gameData);
    data->saveBlock = CGearName_GetFromSave(save);
    data->playerInfo = GetGameDataPlayerInfo(data->gameData);
    data->beaconStatus = GameData_GetBeaconStatus(data->gameData);
    data->nameEntry.mode = mode;
    data->nameEntry.gender = getTrainerGender(data->playerInfo);
    data->nameEntry.gameInfo = data->trainerInfo;
    data->nameEntry.presetNameSave = data->saveBlock;
    if (mode == NAME_ENTRY_TRAINER_MESSAGE || mode == NAME_ENTRY_HAPPY_MESSAGE) {
        data->nameEntry.maxLength = 8;
    } else {
        data->nameEntry.maxLength = sMaxLengths[mode - NAME_ENTRY_GREETING];
    }
    data->nameEntry.name = GFL_StringBufCreate(data->nameEntry.maxLength + 1, data->heapId);
    data->nameEntry.skipChecks = 0;
    switch (mode) {
    case NAME_ENTRY_PLAYER:
    case NAME_ENTRY_POKEMON:
    case NAME_ENTRY_BOX:
    case NAME_ENTRY_RIVAL:
    case NAME_ENTRY_FRIEND:
    case NAME_ENTRY_PASSERBY_MESSAGE:
    case NAME_ENTRY_AVENUE_NAME:
    case NAME_ENTRY_AVENUE_TITLE:
    case NAME_ENTRY_FAVORITE_PHRASE:
    case NAME_ENTRY_PLASMA_PASSWORD:
    case NAME_ENTRY_GAME_SYNC_ID:
    case NAME_ENTRY_IMPRESSED:
    case NAME_ENTRY_TRAINER_MESSAGE:
        break;
    case NAME_ENTRY_GREETING:
        GFL_StringBufLoadString(data->nameEntry.name, TrainerGameInfo_GetGreeting(data->trainerInfo));
        break;
    case NAME_ENTRY_THANKS:
        GFL_StringBufLoadString(data->nameEntry.name, TrainerGameInfo_GetThanks(data->trainerInfo));
        break;
    case NAME_ENTRY_HAPPY_MESSAGE:
        GFL_StringBufLoadString(data->nameEntry.name, CGearName_Get(data->saveBlock));
        break;
    }
    return event;
}

// The steps of the phrase input: run the name entry, then store what was entered
enum {
    PHRASE_INPUT_STEP_START,
    PHRASE_INPUT_STEP_END,
};

GameEventReturnCode EventPhraseInput_Callback(GameEvent *event, u32 *state, void *eventData) {
    struct EventPhraseInputData *data = eventData;

    switch (*state) {
    case PHRASE_INPUT_STEP_START:
        GameEvent_ChainNext(event, EventFieldSubprocessTransition_Create(data->gsys, data->field, OVERLAY_ID(280),
                                                                         &NAME_ENTRY_PROC_FUNCTIONS, &data->nameEntry));
        (*state)++;
        break;
    case PHRASE_INPUT_STEP_END:
        EventPhraseInput_StoreResult(data, &data->nameEntry);
        GFL_StringBufFree(data->nameEntry.name);
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

void EventPhraseInput_StoreResult(struct EventPhraseInputData *data, NameEntryParam *param) {
    if (data->result != NULL) {
        *data->result = param->canceled == FALSE;
    }
    if (param->canceled == TRUE) {
        return;
    }
    switch (data->mode) {
    case NAME_ENTRY_PLAYER:
    case NAME_ENTRY_POKEMON:
    case NAME_ENTRY_BOX:
    case NAME_ENTRY_RIVAL:
    case NAME_ENTRY_FRIEND:
    case NAME_ENTRY_AVENUE_NAME:
    case NAME_ENTRY_AVENUE_TITLE:
    case NAME_ENTRY_FAVORITE_PHRASE:
    case NAME_ENTRY_PLASMA_PASSWORD:
    case NAME_ENTRY_GAME_SYNC_ID:
    case NAME_ENTRY_IMPRESSED:
        break;
    case NAME_ENTRY_GREETING:
        TrainerGameInfo_SetGreeting(data->trainerInfo, param->name);
        GameBeaconSystem_UpdateGreeting();
        break;
    case NAME_ENTRY_THANKS:
        TrainerGameInfo_SetThanks(data->trainerInfo, param->name);
        break;
    case NAME_ENTRY_HAPPY_MESSAGE:
        CGearName_Set(data->saveBlock, param->name);
        break;
    case NAME_ENTRY_PASSERBY_MESSAGE:
        GFL_StringBufCopy(BeaconStatus_GetGreeting(data->beaconStatus), data->nameEntry.name);
        GameBeacon_BroadcastPhrase(param->name, param->presetIndex);
        break;
    case NAME_ENTRY_TRAINER_MESSAGE:
        GFL_StringBufCopy(BeaconStatus_GetGreeting(data->beaconStatus), data->nameEntry.name);
        GameBeacon_BroadcastPhrase(param->name, param->presetIndex);
        break;
    }
}

BOOL ScriptCommand_PhraseInput_CheckWifiListFlags(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work;
    GameSystem *gsys;
    GameData *gameData;
    u16 input;
    u16 *result;
    DreamWorldSave *save;

    work = FieldScriptEnv_GetScriptWork(env);
    gsys = FieldScriptEnv_GetGameSystem(env);
    gameData = FieldScriptEnv_GetGameData(env);
    input = ScriptReadAny(vm, env);
    ScriptReadAny(vm, env);
    ScriptReadAny(vm, env);
    result = ScriptReadVar(vm, env);
    save = GameData_GetDreamWorldSave(gameData);
    if (input == 0) {
        if (DreamWorldSave_GetIDShown(save) == 1 && DreamWorldSave_GetMode(save) == 1) {
            *result = 1;
        } else {
            *result = 0;
        }
    }
    return FALSE;
}

// The script operations on the saved Wi-Fi result list and its existing flag.
enum {
    PHRASE_WIFI_LIST_OP_CHECK_ALL_RESULTS = 0,
    PHRASE_WIFI_LIST_OP_CHECK_RESULT_INDEX = 1,
    PHRASE_WIFI_LIST_OP_CHECK_FLAG = 2,
    PHRASE_WIFI_LIST_OP_CLEAR_FLAG = 3,
    PHRASE_WIFI_LIST_OP_SET_RESULT_INDEX = 4,
};

BOOL ScriptCommand_PhraseInput_WifiListOperation(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work;
    GameSystem *gsys;
    GameData *gameData;
    u16 input;
    u16 input2;
    u16 *result;
    DreamWorldSave *save;
    u8 i;
    u16 *value;

    work = FieldScriptEnv_GetScriptWork(env);
    gsys = FieldScriptEnv_GetGameSystem(env);
    gameData = FieldScriptEnv_GetGameData(env);
    input = ScriptReadAny(vm, env);
    input2 = ScriptReadAny(vm, env);
    ScriptReadAny(vm, env);
    result = ScriptReadVar(vm, env);
    save = GameData_GetDreamWorldSave(gameData);
    switch (input) {
    case PHRASE_WIFI_LIST_OP_CHECK_ALL_RESULTS:
        *result = 1;
        for (i = 0; i < 5; i++) {
            value = DreamWorldSave_GetResult(save, i);
            if (value == NULL) {
                *result = 0;
            } else if (*value == DREAM_WORLD_RESULT_NONE || *value == 0) {
                *result = 0;
            }
        }
        break;
    case PHRASE_WIFI_LIST_OP_CHECK_RESULT_INDEX:
        if (DreamWorldSave_GetResultIndex(save) == DREAM_WORLD_RESULT_INDEX_NONE) {
            *result = 0;
        } else {
            *result = 1;
        }
        break;
    case PHRASE_WIFI_LIST_OP_CHECK_FLAG:
        if (DreamWorldSave_GetFlag(save) == 1) {
            *result = 1;
        } else {
            *result = 0;
        }
        break;
    case PHRASE_WIFI_LIST_OP_CLEAR_FLAG:
        DreamWorldSave_SetFlag(save, 0);
        break;
    case PHRASE_WIFI_LIST_OP_SET_RESULT_INDEX:
        DreamWorldSave_SetResultIndex(save, input2);
        break;
    }
    return FALSE;
}

BOOL ScriptCommand_PhraseInput_SetWifiFriendNameWord(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work;
    GameSystem *gsys;
    GameData *gameData;
    HeapID heapId;
    WordSet *wordSet;
    DreamWorldSave *save;
    u16 input;
    u16 index;
    u16 *phrase;
    StringBuf *stringBuffer;

    work = FieldScriptEnv_GetScriptWork(env);
    gsys = FieldScriptEnv_GetGameSystem(env);
    gameData = FieldScriptEnv_GetGameData(env);
    heapId = FieldScriptEnv_GetHeapID(env);
    wordSet = ScriptWork_GetWordSet(work);
    save = GameData_GetDreamWorldSave(gameData);
    input = ScriptReadAny(vm, env);
    index = ScriptReadAny(vm, env);
    phrase = DreamWorldSave_GetResult(save, index);
    if (phrase != NULL && *phrase != DREAM_WORLD_RESULT_NONE && *phrase != 0) {
        stringBuffer = GFL_StringBufCreate(14, heapId);
        GFL_StringBufLoadFixedString(stringBuffer, phrase + 1, 13);
        GFL_WordSetSetStringBuffer(wordSet, input, stringBuffer, 0, 0, 2);
        GFL_StringBufFree(stringBuffer);
    }
    return FALSE;
}
