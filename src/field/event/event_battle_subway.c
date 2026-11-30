// The Battle Subway's events: picking the Pokémon to enter, the battle, the trainers' and leaders' messages, and its
// records screen. The name is descriptive
#include "types.h"
#include "app/party_list/party_list.h"
#include "app/pokemon_status/pokemon_status.h"
#include "battle/battle_proc.h"
#include "battle/client/client_net.h"
#include "constants/arc.h"
#include "constants/regulations.h"
#include "constants/text_banks.h"
#include "field/actor/actor.h"
#include "field/camera/camera.h"
#include "field/encounter/encounter.h"
#include "field/event/event_battle.h"
#include "field/map/map.h"
#include "field/menu/menu_message_bg.h"
#include "field/script/script_command_message.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/net/net_command.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_handle.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_pokemon_regulation.h"
#include "system/battle/battle_setup.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_field_event.h"
#include "system/game/game_system.h"
#include "system/save_data/save_data_battle_subway.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_event_sound.h"
#include "system/sound/sound_system.h"
#include "system/system_easy_chat.h"
#include "tournament/battle_subway/battle_subway_records.h"
#include "tournament/battle_subway/battle_subway_script.h"

#define SEQ_SE_MESSAGE 0x547
// The timing the partners synchronize at before the battle
#define BATTLE_SUBWAY_COMM_TIMING_BATTLE 200
// The number of messages TEXT_BANK_BATTLE_SUBWAY_TRAINER_MESSAGES holds: the train's Trainers' messages (942)
#define BATTLE_SUBWAY_TRAINER_MESSAGE_COUNT 0x3ae

typedef struct {
    GameSystem *gsys;
    Field *field;
    PokemonStatusParam summaryParam;
    PokemonListParam partyParam;
    u16 *result;
    u16 *choice;
    u8 *picked;
    u32 unkE4;
} BSubwayPokemonSelectData;

typedef struct {
    GameSystem *gsys;
    u32 unk04;
    VecFx32 pos;
    ActorMessageWindow *messageWindow;
    StringBuf *stringBuffer;
    u16 actorId;
    u8 unk1E[0xca];
} BSubwayTrainerMessageData;

typedef struct {
    Field *field;
    GameSystem *gsys;
    BSubwayRecordsParam param;
} BSubwayRecordsData;

typedef struct {
    GameProcManager *procManager;
} BSubwayCommBattleWork;

typedef struct {
    GameData *gameData;
    BattleSetup *setup;
    void *nameInputEncounterWork;
} BSubwayCommBattleParam;

typedef struct {
    GameSystem *gsys;
    BattleSetup *setup;
    void *nameInputEncounterWork;
    BSubwayCommBattleParam param;
    u8 unk18[0x24];
} BSubwayCommBattleData;

typedef struct {
    GameSystem *gsys;
    Field *field;
    BattleSetup *setup;
    void *nameInputEncounterWork;
} BSubwayBattleData;

typedef struct {
    GameSystem *gsys;
    u32 unk04;
    VecFx32 pos;
    ActorMessageWindow *messageWindow;
    StringBuf *stringBuffer;
} BSubwayLeaderMessageData;

static BOOL BSubwayCommBattleProc_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BSubwayCommBattleProc_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BSubwayCommBattleProc_Main(GameProc *proc, u32 *state, void *param, void *work);

static const GameProcFunctions BATTLE_SUBWAY_COMM_BATTLE_PROC_FUNCTIONS = {
    BSubwayCommBattleProc_Init,
    BSubwayCommBattleProc_Main,
    BSubwayCommBattleProc_Exit,
};

static GameEvent *EventBSubwayCommBattle_CreateFromScriptWork(BSubwayScriptWork *bsw, GameSystem *gsys, Field *field);

// EventBSubwayPokemonSelect_Callback's steps: the field's fade out and close, the party screen, the field's opening and
// fade in, which read the picks and result, and the end
enum {
    BATTLE_SUBWAY_POKEMON_SELECT_STEP_FADE_OUT,
    BATTLE_SUBWAY_POKEMON_SELECT_STEP_CLOSE_FIELD,
    BATTLE_SUBWAY_POKEMON_SELECT_STEP_POKEMON_LIST,
    BATTLE_SUBWAY_POKEMON_SELECT_STEP_OPEN_FIELD,
    BATTLE_SUBWAY_POKEMON_SELECT_STEP_FADE_IN,
    BATTLE_SUBWAY_POKEMON_SELECT_STEP_END,
};

static GameEventReturnCode EventBSubwayPokemonSelect_Callback(GameEvent *event, u32 *state, void *work) {
    BSubwayPokemonSelectData *data = work;
    GameSystem *gsys = data->gsys;

    switch (*state) {
    case BATTLE_SUBWAY_POKEMON_SELECT_STEP_FADE_OUT:
        GameEvent_ChainNext(
            event, CallFieldMapEntranceOutTransitionDefault(gsys, data->field, FIELD_TRANSITION_FADE_BLACK, 0));
        (*state)++;
        break;
    case BATTLE_SUBWAY_POKEMON_SELECT_STEP_CLOSE_FIELD:
        GameEvent_ChainNext(event, CreateFieldCloseEvent(gsys, data->field));
        (*state)++;
        break;
    case BATTLE_SUBWAY_POKEMON_SELECT_STEP_POKEMON_LIST:
        GameEvent_ChainNext(event, EventPokemonList_Create(gsys, data->field, &data->partyParam, &data->summaryParam));
        (*state)++;
        break;
    case BATTLE_SUBWAY_POKEMON_SELECT_STEP_OPEN_FIELD:
        GameEvent_ChainNext(event, EventFieldOpen_CreateHeadless(gsys));
        (*state)++;
        break;
    case BATTLE_SUBWAY_POKEMON_SELECT_STEP_FADE_IN:
        GameEvent_ChainNext(
            event, CallFieldMapEntranceInTransition(gsys, data->field, FIELD_TRANSITION_FADE_BLACK, 0, 1, 0, 0));
        MI_CpuCopy8(data->partyParam.picked, data->picked, sizeof(data->partyParam.picked));
        *data->choice = data->partyParam.index;
        *data->result = data->partyParam.result;
        GFL_HeapFree(data->partyParam.regulation);
        (*state)++;
        break;
    case BATTLE_SUBWAY_POKEMON_SELECT_STEP_END:
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

static inline void InitSummaryParam(BSubwayPokemonSelectData *data, PokemonParty *party, GameData *gameData) {
    PokemonStatusParam *param = &data->summaryParam;
    PokemonDexSave *pokedex = GameData_GetPokedex(gameData);

    MI_CpuFill8(param, 0, sizeof(PokemonStatusParam));
    param->party = party;
    param->dataType = PSTATUS_DATA_PARTY;
    param->partyCount = PokemonParty_GetPkmCount(party);
    param->mode = PSTATUS_MODE_NORMAL;
    param->page = PSTATUS_PAGE_INFO;
    param->gameData = gameData;
    param->isNationalDex = PokemonDex_IsNationalObtained(pokedex);
}

GameEvent *EventBSubwayPokemonSelect_Create(BSubwayScriptWork *bsw, GameSystem *gsys, u8 rental) {
    Field *field;
    GameEvent *event;
    GameData *gameData;
    BSubwayPokemonSelectData *data;
    PokemonParty *party;
    u32 regulationId;
    PokemonListParam *partyParam;
    u32 mode;

    gameData = GSYS_GetGameData(gsys);
    field = GSYS_GetField(gsys);
    event = GameEvent_Create(gsys, NULL, EventBSubwayPokemonSelect_Callback, sizeof(BSubwayPokemonSelectData));
    data = GameEvent_GetData(event);
    data->gsys = gsys;
    data->field = field;
    data->picked = bsw->memberChoices;
    data->choice = &bsw->pokemonSelectIndex;
    data->result = &bsw->pokemonSelectResult;
    if (rental == FALSE) {
        party = GameData_GetParty(gameData);
    } else {
        party = bsw->allocatedBuffer;
    }
    mode = 0;
    regulationId = REGULATION_BATTLE_SUBWAY_SINGLE;
    partyParam = &data->partyParam;
    switch (bsw->playMode) {
    case BATTLE_SUBWAY_MODE_DOUBLE:
    case BATTLE_SUBWAY_MODE_SUPER_DOUBLE:
        regulationId = REGULATION_BATTLE_SUBWAY_DOUBLE;
        mode = 1;
        break;
    case BATTLE_SUBWAY_MODE_MULTI:
    case BATTLE_SUBWAY_MODE_COMM_MULTI:
    case BATTLE_SUBWAY_MODE_SUPER_MULTI:
    case BATTLE_SUBWAY_MODE_SUPER_COMM_MULTI:
        regulationId = REGULATION_BATTLE_SUBWAY_MULTI;
        mode = 2;
        break;
    }
    PokemonListParam_Setup(partyParam, gameData, PARTY_LIST_MODE_BATTLE_TEAM_CANCEL, party);
    partyParam->regulation = PokemonRegulation_LoadNew(regulationId, HEAPID_GAME_EVENT);
    partyParam->unk48 = mode;
    InitSummaryParam(data, party, gameData);
    return event;
}

GameEvent *EventBSubwayBattle_Create(BSubwayScriptWork *bsw, GameSystem *gsys, Field *field) {
    BattleRecord_Init(HEAPID_GAME_EVENT);
    bsw->battleSetup = BattleSubwayScript_CreateBattleSetup(bsw, gsys);
    if (bsw->playMode == BATTLE_SUBWAY_MODE_COMM_MULTI || bsw->playMode == BATTLE_SUBWAY_MODE_SUPER_COMM_MULTI) {
        return EventBSubwayCommBattle_CreateFromScriptWork(bsw, gsys, field);
    }
    return EventBSubwayBattleCall_Create(gsys, field, bsw->battleSetup);
}

// The steps of the trainer's and the leader's message events: the message, the input that closes it, and its close
enum {
    BATTLE_SUBWAY_MESSAGE_STEP_PRINT,
    BATTLE_SUBWAY_MESSAGE_STEP_WAIT_INPUT,
    BATTLE_SUBWAY_MESSAGE_STEP_WAIT_CLOSE,
};

static GameEventReturnCode EventBSubwayTrainerMessage_Callback(GameEvent *event, u32 *state, void *work) {
    BSubwayTrainerMessageData *data = work;

    switch (*state) {
    case BATTLE_SUBWAY_MESSAGE_STEP_PRINT:
        if (!MessageBGPrinter_TalkWindowMain(data->messageWindow)) {
            break;
        }
        (*state)++;
        // fallthrough
    case BATTLE_SUBWAY_MESSAGE_STEP_WAIT_INPUT:
        MessageBGPrinter_TalkWindowDrawCursor(data->messageWindow);
        if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
            GFL_SoundSEPlay(SEQ_SE_MESSAGE);
            MessageBGPrinter_DeleteTalkWindow(data->messageWindow);
            (*state)++;
        }
        break;
    case BATTLE_SUBWAY_MESSAGE_STEP_WAIT_CLOSE:
        if (MessageBGPrinter_WaitTalkWindowClose(data->messageWindow) == TRUE) {
            GFL_StringBufFree(data->stringBuffer);
            return GAMEEVENT_DONE;
        }
        break;
    }
    return GAMEEVENT_CONTINUE;
}

GameEvent *EventBSubwayTrainerMessage_Create(BSubwayScriptWork *bsw, GameSystem *gsys, int index, u16 actorId,
                                             u8 windowPosition) {
    GameEvent *event;
    GameData *gameData;
    FieldMessageBG *messageBGSystem;
    Field *field;
    BSubwayTrainerMessageData *data;
    EasyChatData *message;
    MessageData *messageData;
    u16 messageId;
    FieldCamera *camera;
    VecFx32 offset;
    u32 windowX;
    u32 windowY;

    gameData = GSYS_GetGameData(gsys);
    field = GSYS_GetField(gsys);
    messageBGSystem = Field_GetMessageBGSystem(field);
    event = GameEvent_Create(gsys, NULL, EventBSubwayTrainerMessage_Callback, sizeof(BSubwayTrainerMessageData));
    data = GameEvent_GetData(event);
    data->gsys = gsys;
    data->actorId = actorId;
    message = &bsw->trainers[index].message;
    if (message->type == EASY_CHAT_WORD_NULL) {
        data->stringBuffer = GFL_StringBufCreate(0x300, HEAPID_GAME_EVENT);
        messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_BATTLE_SUBWAY_TRAINER_MESSAGES,
                                                HEAPID_GAME_EVENT);
        messageId = bsw->trainers[index].message.id;
        if (messageId >= BATTLE_SUBWAY_TRAINER_MESSAGE_COUNT) {
            messageId = 0;
        }
        GFL_MessageDataLoadStringBuffer(messageData, messageId, data->stringBuffer);
        GFL_MessageDataFree(messageData);
    } else {
        data->stringBuffer = EasyChatData_ToString(message, HEAPID_GAME_EVENT);
    }
    CopyActorWPosition(FindFieldActor(GameData_GetMMSystem(gameData), data->actorId), &data->pos);
    camera = Field_GetCameraSystem(field);
    ActorMessageWindow_GetBalloonOffset(&data->pos, &offset, FieldCamera_GetG3DCamera(camera), camera, windowPosition);
    data->pos.x += offset.x;
    data->pos.y += offset.y;
    data->pos.z += offset.z;
    ActorMessageWindow_GetBalloonTailParams(windowPosition, &windowX, &windowY);
    data->messageWindow =
        ActorMessageWindow_CheckAndCreate(messageBGSystem, windowX, &data->pos, data->stringBuffer, 0, windowY);
    return event;
}

// EventBSubwayRecords_Callback's steps: the records screen, and its end
enum {
    BATTLE_SUBWAY_RECORDS_STEP_SCREEN,
    BATTLE_SUBWAY_RECORDS_STEP_END,
};

static GameEventReturnCode EventBSubwayRecords_Callback(GameEvent *event, u32 *state, void *work) {
    BSubwayRecordsData *data = work;
    void *battleSubwaySave;

    switch (*state) {
    case BATTLE_SUBWAY_RECORDS_STEP_SCREEN:
        data->param.gameData = GSYS_GetGameData(data->gsys);
        battleSubwaySave = GameData_GetBSubwayWifiData(data->param.gameData);
        data->param.rank = BSubwayWifiData_GetLeaderRank(battleSubwaySave);
        data->param.trainNumber = BSubwayWifiData_GetLeaderRoom(battleSubwaySave);
        GameEvent_ChainNext(event,
                            EventFieldSubprocessTransition_Create(data->gsys, data->field, OVERLAY_ID(141),
                                                                  &BATTLE_SUBWAY_RECORDS_PROC_FUNCTIONS, &data->param));
        (*state)++;
        break;
    case BATTLE_SUBWAY_RECORDS_STEP_END:
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

GameEvent *EventBSubwayRecords_Create(GameSystem *gsys) {
    Field *field = GSYS_GetField(gsys);
    GameEvent *event = GameEvent_Create(gsys, NULL, EventBSubwayRecords_Callback, sizeof(BSubwayRecordsData));
    BSubwayRecordsData *data = GameEvent_GetData(event);

    data->gsys = gsys;
    data->field = field;
    return event;
}

static BOOL BSubwayCommBattleProc_Init(GameProc *proc, u32 *state, void *param, void *work) {
    BSubwayCommBattleWork *procWork;

    GFL_HeapCreateChild(HEAPID_USER, 0x76, 0x4000);
    procWork = GFL_ProcInitSubsystem(proc, sizeof(BSubwayCommBattleWork), 0x76);
    procWork->procManager = CreateGameProcManager(0x76);
    return TRUE;
}

static BOOL BSubwayCommBattleProc_Exit(GameProc *proc, u32 *state, void *param, void *work) {
    BSubwayCommBattleWork *procWork = work;

    FreeGameProcManager(procWork->procManager);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(0x76);
    return TRUE;
}

// BSubwayCommBattleProc_Main's steps: overlay 167 and its commands, the timing the partners meet at, the battle,
// and the overlay's unload
enum {
    BATTLE_SUBWAY_COMM_BATTLE_PROC_STEP_LOAD,
    BATTLE_SUBWAY_COMM_BATTLE_PROC_STEP_WAIT_TIMING,
    BATTLE_SUBWAY_COMM_BATTLE_PROC_STEP_BATTLE,
    BATTLE_SUBWAY_COMM_BATTLE_PROC_STEP_WAIT_BATTLE,
    BATTLE_SUBWAY_COMM_BATTLE_PROC_STEP_UNLOAD,
    BATTLE_SUBWAY_COMM_BATTLE_PROC_STEP_END,
};

static BOOL BSubwayCommBattleProc_Main(GameProc *proc, u32 *state, void *param, void *work) {
    BSubwayCommBattleParam *battleParam = param;
    BSubwayCommBattleWork *procWork = work;
    BOOL running = GFL_ProcManagerUpdate(procWork->procManager);

    switch (*state) {
    case BATTLE_SUBWAY_COMM_BATTLE_PROC_STEP_LOAD:
        GFL_OvlLoad(OVERLAY_ID(167));
        NetCommand_AddTable(0x100, BATTLE_NET_COMMANDS, 9, NULL);
        GFL_NetSendTiming(NetHandle_GetOwn(), BATTLE_SUBWAY_COMM_TIMING_BATTLE);
        *state = 1;
        break;
    case BATTLE_SUBWAY_COMM_BATTLE_PROC_STEP_WAIT_TIMING:
        if (GFL_NetErrorCheck()) {
            *state = 4;
        } else if (GFL_NetIsTimingRecv(NetHandle_GetOwn(), BATTLE_SUBWAY_COMM_TIMING_BATTLE)) {
            *state = 2;
        }
        break;
    case BATTLE_SUBWAY_COMM_BATTLE_PROC_STEP_BATTLE:
        QueueGameProc(procWork->procManager, -1, &BATTLE_PROC_FUNCTIONS, battleParam->setup);
        *state = 3;
        break;
    case BATTLE_SUBWAY_COMM_BATTLE_PROC_STEP_WAIT_BATTLE:
        if (running != TRUE) {
            *state = 4;
        }
        break;
    case BATTLE_SUBWAY_COMM_BATTLE_PROC_STEP_UNLOAD:
        NetCommand_RemoveTable(0x100);
        GFL_OvlUnload(OVERLAY_ID(167));
        *state = 5;
        break;
    case BATTLE_SUBWAY_COMM_BATTLE_PROC_STEP_END:
        return TRUE;
    }
    return FALSE;
}

// EventBSubwayCommBattleProc_Callback's steps: the battle's proc, and its end
enum {
    BATTLE_SUBWAY_COMM_BATTLE_STEP_QUEUE_PROC,
    BATTLE_SUBWAY_COMM_BATTLE_STEP_WAIT_PROC,
};

static GameEventReturnCode EventBSubwayCommBattleProc_Callback(GameEvent *event, u32 *state, void *work) {
    BSubwayCommBattleData *data = work;
    GameSystem *gsys = data->gsys;
    BSubwayCommBattleParam *param;

    switch (*state) {
    case BATTLE_SUBWAY_COMM_BATTLE_STEP_QUEUE_PROC:
        param = &data->param;
        data->param.gameData = GSYS_GetGameData(gsys);
        param->setup = data->setup;
        param->nameInputEncounterWork = data->nameInputEncounterWork;
        GSYS_QueueProc(gsys, -1, &BATTLE_SUBWAY_COMM_BATTLE_PROC_FUNCTIONS, param);
        (*state)++;
        break;
    case BATTLE_SUBWAY_COMM_BATTLE_STEP_WAIT_PROC:
        if (GSYS_GetProcManagerState(gsys) == FALSE) {
            return GAMEEVENT_DONE;
        }
        break;
    }
    return GAMEEVENT_CONTINUE;
}

static GameEvent *EventBSubwayCommBattleProc_Create(GameSystem *gsys, BattleSetup *setup,
                                                    void *nameInputEncounterWork) {
    GameEvent *event = GameEvent_Create(gsys, NULL, EventBSubwayCommBattleProc_Callback, sizeof(BSubwayCommBattleData));
    BSubwayCommBattleData *data = GameEvent_GetData(event);

    data->gsys = gsys;
    data->setup = setup;
    data->nameInputEncounterWork = nameInputEncounterWork;
    return event;
}

// EventBSubwayCommBattle_Callback's steps: the actors, the BGM, the encounter's effect, the field's close, the
// battle, the BGM's return, the field's opening, and the fade in
enum {
    BATTLE_SUBWAY_COMM_BATTLE_STEP_PREPARE_ACTORS,
    BATTLE_SUBWAY_COMM_BATTLE_STEP_PLAY_BGM,
    BATTLE_SUBWAY_COMM_BATTLE_STEP_ENCOUNTER_EFFECT,
    BATTLE_SUBWAY_COMM_BATTLE_STEP_CLOSE_FIELD,
    BATTLE_SUBWAY_COMM_BATTLE_STEP_BATTLE,
    BATTLE_SUBWAY_COMM_BATTLE_STEP_FADE_BGM,
    BATTLE_SUBWAY_COMM_BATTLE_STEP_OPEN_FIELD,
    BATTLE_SUBWAY_COMM_BATTLE_STEP_WAIT_BGM,
    BATTLE_SUBWAY_COMM_BATTLE_STEP_FADE_IN,
    BATTLE_SUBWAY_COMM_BATTLE_STEP_END,
};

static GameEventReturnCode EventBSubwayCommBattle_Callback(GameEvent *event, u32 *state, void *work) {
    BSubwayBattleData *data = work;
    GameSystem *gsys = data->gsys;
    Field *field = data->field;

    switch (*state) {
    case BATTLE_SUBWAY_COMM_BATTLE_STEP_PREPARE_ACTORS:
        GameEvent_ChainNext(event, CallEventPrepareResidentActorsForZoneChange(gsys, field));
        (*state)++;
        break;
    case BATTLE_SUBWAY_COMM_BATTLE_STEP_PLAY_BGM:
        GameEvent_ChainNext(event, EventBattleBGMPlay_Create(gsys, data->setup->fieldSituation.bgm));
        (*state)++;
        break;
    case BATTLE_SUBWAY_COMM_BATTLE_STEP_ENCOUNTER_EFFECT:
        EffectEncounter_ConsumeSpot(Field_GetEncounterSystem(field));
        EncounterEffect_StartEvent(Field_GetEncounterEffect(data->field), event, 9);
        (*state)++;
        break;
    case BATTLE_SUBWAY_COMM_BATTLE_STEP_CLOSE_FIELD:
        GameEvent_ChainNext(event, CreateFieldCloseEvent(gsys, field));
        (*state)++;
        break;
    case BATTLE_SUBWAY_COMM_BATTLE_STEP_BATTLE:
        GameEvent_ChainNext(event, EventBSubwayCommBattleProc_Create(gsys, data->setup, data->nameInputEncounterWork));
        (*state)++;
        break;
    case BATTLE_SUBWAY_COMM_BATTLE_STEP_FADE_BGM:
        GameEvent_ChainNext(event, EventBGMFadePop_Create(gsys));
        (*state)++;
        break;
    case BATTLE_SUBWAY_COMM_BATTLE_STEP_OPEN_FIELD:
        GameEvent_ChainNext(event, EventFieldOpen_CreateHeadless(gsys));
        (*state)++;
        break;
    case BATTLE_SUBWAY_COMM_BATTLE_STEP_WAIT_BGM:
        GameEvent_ChainNext(event, EventBGMFadeWait_Create(gsys));
        (*state)++;
        break;
    case BATTLE_SUBWAY_COMM_BATTLE_STEP_FADE_IN:
        GameEvent_ChainNext(event,
                            CallFieldMapEntranceInTransition(gsys, field, FIELD_TRANSITION_FADE_BLACK, 0, 1, 0, 0));
        (*state)++;
        break;
    case BATTLE_SUBWAY_COMM_BATTLE_STEP_END:
        return GAMEEVENT_DONE;
    default:
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

static GameEvent *EventBSubwayCommBattle_Create(GameSystem *gsys, Field *field, BattleSetup *setup,
                                                void *nameInputEncounterWork) {
    GameEvent *event = GameEvent_Create(gsys, NULL, EventBSubwayCommBattle_Callback, sizeof(BSubwayBattleData));
    BSubwayBattleData *data = GameEvent_GetData(event);

    data->gsys = gsys;
    data->setup = setup;
    data->nameInputEncounterWork = nameInputEncounterWork;
    data->field = field;
    return event;
}

static GameEvent *EventBSubwayCommBattle_CreateFromScriptWork(BSubwayScriptWork *bsw, GameSystem *gsys, Field *field) {
    return EventBSubwayCommBattle_Create(gsys, field, bsw->battleSetup,
                                         BattleSubwayScript_GetNameInputEncounterWork(bsw));
}

static GameEventReturnCode EventBSubwayLeaderMessage_Callback(GameEvent *event, u32 *state, void *work) {
    BSubwayLeaderMessageData *data = work;

    switch (*state) {
    case BATTLE_SUBWAY_MESSAGE_STEP_PRINT:
        if (MessageBGPrinter_TalkWindowMain(data->messageWindow) == TRUE) {
            (*state)++;
        }
        break;
    case BATTLE_SUBWAY_MESSAGE_STEP_WAIT_INPUT:
        if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
            MessageBGPrinter_DeleteTalkWindow(data->messageWindow);
            (*state)++;
        }
        break;
    case BATTLE_SUBWAY_MESSAGE_STEP_WAIT_CLOSE:
        if (MessageBGPrinter_WaitTalkWindowClose(data->messageWindow) == TRUE) {
            GFL_StringBufFree(data->stringBuffer);
            return GAMEEVENT_DONE;
        }
        break;
    }
    return GAMEEVENT_CONTINUE;
}

GameEvent *EventBSubwayLeaderMessage_Create(GameSystem *gsys, u16 index, u16 actorId) {
    GameData *gameData = GSYS_GetGameData(gsys);
    Field *field = GSYS_GetField(gsys);
    FieldMessageBG *messageBGSystem = Field_GetMessageBGSystem(field);
    GameEvent *event =
        GameEvent_Create(gsys, NULL, EventBSubwayLeaderMessage_Callback, sizeof(BSubwayLeaderMessageData));
    BSubwayLeaderMessageData *data = GameEvent_GetData(event);
    MMSystem *actorSystem;
    FieldActor *player;
    u8 windowPosition;
    FieldCamera *camera;
    VecFx32 offset;
    BSubwayWifiLeader *leaders;
    u32 windowX;
    u32 windowY;

    data->gsys = gsys;
    actorSystem = GameData_GetMMSystem(gameData);
    player = FindPlayerFieldActor(actorSystem);
    CopyActorWPosition(FindFieldActor(actorSystem, actorId), &data->pos);
    windowPosition = ActorMessageWindow_CalculationWindowPositionAuto(player, &data->pos);
    camera = Field_GetCameraSystem(field);
    ActorMessageWindow_GetBalloonOffset(&data->pos, &offset, FieldCamera_GetG3DCamera(camera), camera, windowPosition);
    data->pos.x += offset.x;
    data->pos.y += offset.y;
    data->pos.z += offset.z;
    leaders = BSubwayWifiData_AllocLeaders(
        SaveControl_GetBlockPtr(GameData_GetSaveControl(gameData), SAVE_BLOCK_BATTLE_SUBWAY_WIFI), HEAPID_GAME_EVENT);
    data->stringBuffer = EasyChatData_ToString(&leaders[index].message, HEAPID_GAME_EVENT);
    GFL_HeapFree(leaders);
    ActorMessageWindow_GetBalloonTailParams(windowPosition, &windowX, &windowY);
    data->messageWindow =
        ActorMessageWindow_CheckAndCreate(messageBGSystem, windowX, &data->pos, data->stringBuffer, 0, windowY);
    return event;
}
