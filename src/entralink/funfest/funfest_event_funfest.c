#include "types.h"
#include "app/town_map/town_map_util.h"
#include "constants/arc.h"
#include "constants/script_text_banks.h"
#include "constants/sound.h"
#include "entralink/funfest/funfest_event_festival.h"
#include "entralink/funfest/funfest_event_funfest.h"
#include "entralink/funfest_mission/funfest_mission_data.h"
#include "field/actor/actor.h"
#include "field/effect/effect_encounter_effect.h"
#include "field/encounter/encounter.h"
#include "field/map/map.h"
#include "field/menu/menu_message_bg.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_field_event.h"
#include "system/game/game_system.h"
#include "system/join_avenue/join_avenue_data.h"
#include "system/player/player_medal_box.h"
#include "system/save_data/save_data_high_link.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_event_sound.h"
#include "system/sound/sound_field_sound.h"
#include "system/sound/sound_system.h"
#include "system/system_link_festival.h"
#include "system/ui/ui_string_tool.h"
#include "system/ui/ui_word_set.h"
#include "text/script/event_fest_mission.h"

// Overlay 21's event_festival.c
#define OVERLAY_EVENT_FESTIVAL OVERLAY_ID(21)

// The medals for hosting 10 and 50 missions, and for joining 1 and 10
#define MEDAL_MISSION_HOST_10 0xe1
#define MEDAL_MISSION_HOST_50 0xe2
#define MEDAL_MISSION_JOIN_1 0xe3
#define MEDAL_MISSION_JOIN_10 0xe4

// The steps of a message
enum {
    MESSAGE_STEP_PRINT,
    MESSAGE_STEP_WAIT_BUTTON,
};

// The steps of the event that starts a mission
enum {
    START_STEP_BEGIN,
    START_STEP_WAIT_MUSIC,
    START_STEP_CLOSE_WINDOW,
    START_STEP_CLOSE_FIELD,
    START_STEP_OPEN_FIELD,
    START_STEP_TRANSITION_IN,
    START_STEP_EXIT,
};

// The steps of the event that shows a message
enum {
    MESSAGE_STEP_SHOW,
    MESSAGE_STEP_RECORD,
};

// The steps of the event that opens the menu
enum {
    MENU_STEP_EFFECT,
    MENU_STEP_MESSAGE,
    MENU_STEP_OPEN,
};

// The steps of the event that shows the mission's information
enum {
    INFO_STEP_MESSAGE,
    INFO_STEP_SHOW,
    INFO_STEP_WAIT_BUTTON,
};

// The steps of the event that ends a mission
enum {
    END_STEP_MESSAGE,
    END_STEP_TRANSITION_OUT,
    END_STEP_RESTORE_MUSIC,
    END_STEP_CLOSE_FIELD,
    END_STEP_OPEN_FIELD,
    END_STEP_TRANSITION_IN,
};

typedef struct {
    u8 unk00;
    // Whether the player joins another's mission, rather than hosting it
    u8 joined;
    HeapID heapId;
    HeapID tailHeapId;
    GameSystem *gsys;
    GameData *gameData;
    Field *field;
    FieldMessageBG *messageBGSystem;
    MoneyWindow *window;
    u8 unk1C[8];
    MMSystem *actorSystem;
    FunfestGimmick *funfestGimmick;
    u8 unk2C[8];
    MessageData *messageData;
    WordSet *wordSet;
    PassPowerData *passPowerData;
    u32 unk40;
    LinkFestival *festival;
    FunfestMissionConfig mission;
    FestivalText *funfestText;
    u8 unk78[0x14];
    // 0 or 1, which picks message 3 or 4 when the mission ends
    u32 endType;
    u32 messageType;
    StringBuf *stringBuffer;
    StringBuf *formatted;
} FunfestMissionEventWork;

typedef struct {
    u32 state;
    FieldMessageWindow *window;
    BOOL waitButton;
} FunfestMissionMessageWork;

static void FunfestMissionEvent_Init(FunfestMissionEventWork *work, GameSystem *gsys, Field *field);
static void FunfestMissionEvent_Exit(FunfestMissionEventWork *work);
static void FunfestMissionMessage_Call(GameSystem *gsys, GameEvent *parent, FieldMessageBG *messageBGSystem,
                                       MessageData *messageData, u16 messageId, BOOL waitButton);
static void FunfestMissionMessage_CallNoWait(GameSystem *gsys, GameEvent *parent, FieldMessageBG *messageBGSystem,
                                             MessageData *messageData, u16 messageId);
static GameEventReturnCode FunfestMissionMessage_Callback(GameEvent *event, u32 *state, void *data);
static GameEventReturnCode EventFunfestMissionStart_Callback(GameEvent *event, u32 *state, void *data);
static GameEventReturnCode EventFunfestMissionMessage_Callback(GameEvent *event, u32 *state, void *data);
static GameEventReturnCode EventFunfestMissionMenu_Callback(GameEvent *event, u32 *state, void *data);
static GameEventReturnCode EventFunfestMissionInfo_Callback(GameEvent *event, u32 *state, void *data);
static GameEventReturnCode EventFunfestMissionEnd_Callback(GameEvent *event, u32 *state, void *data);
static void FunfestMission_PrintLine(FunfestMissionEventWork *work, StringBuf *format, u16 x, u16 row);
static void FunfestMission_Print(FunfestMissionEventWork *work);
static void FunfestMission_PrintStart(FunfestMissionEventWork *work);
static void FunfestMission_PrintInfo(FunfestMissionEventWork *work);

GameEvent *EventFunfestMissionStart_Create(GameSystem *gsys, void *args) {
    FunfestMissionEventArgs *eventArgs = args;
    Field *field = GSYS_GetField(gsys);
    GameEvent *event = GameEvent_Create(gsys, NULL, EventFunfestMissionStart_Callback, sizeof(FunfestMissionEventWork));
    FunfestMissionEventWork *work = GameEvent_GetData(event);

    FunfestMissionEvent_Init(work, gsys, field);
    work->mission = eventArgs->config;
    work->joined = eventArgs->joined;
    return event;
}

GameEvent *EventFunfestMissionMessage_Create(GameSystem *gsys, void *args) {
    FunfestMissionEventArgs *eventArgs = args;
    Field *field = GSYS_GetField(gsys);
    GameEvent *event =
        GameEvent_Create(gsys, NULL, EventFunfestMissionMessage_Callback, sizeof(FunfestMissionEventWork));
    FunfestMissionEventWork *work = GameEvent_GetData(event);

    FunfestMissionEvent_Init(work, gsys, field);
    work->mission = eventArgs->config;
    work->messageType = eventArgs->messageType;
    FunfestMissionOffers_Remove(work->festival, &eventArgs->config);
    return event;
}

GameEvent *EventFunfestMissionMenu_Create(GameSystem *gsys, void *args) {
    GameEvent *event = GameEvent_Create(gsys, NULL, EventFunfestMissionMenu_Callback, sizeof(FunfestMissionEventWork));

    FunfestMissionEvent_Init(GameEvent_GetData(event), gsys, args);
    return event;
}

GameEvent *EventFunfestMissionInfo_Create(GameSystem *gsys, void *args) {
    FunfestMissionEventArgs *eventArgs = args;
    Field *field = GSYS_GetField(gsys);
    GameEvent *event = GameEvent_Create(gsys, NULL, EventFunfestMissionInfo_Callback, sizeof(FunfestMissionEventWork));
    FunfestMissionEventWork *work = GameEvent_GetData(event);

    FunfestMissionEvent_Init(work, gsys, field);
    work->mission = eventArgs->config;
    return event;
}

GameEvent *EventFunfestMissionRetire_Create(GameSystem *gsys, void *args) {
    Field *field = GSYS_GetField(gsys);
    GameEvent *event = GameEvent_Create(gsys, NULL, EventFunfestMissionEnd_Callback, sizeof(FunfestMissionEventWork));
    FunfestMissionEventWork *work = GameEvent_GetData(event);

    FunfestMissionEvent_Init(work, gsys, field);
    work->endType = 0;
    return event;
}

GameEvent *EventFunfestMissionDisconnect_Create(GameSystem *gsys, void *args) {
    Field *field = GSYS_GetField(gsys);
    GameEvent *event = GameEvent_Create(gsys, NULL, EventFunfestMissionEnd_Callback, sizeof(FunfestMissionEventWork));
    FunfestMissionEventWork *work = GameEvent_GetData(event);

    FunfestMissionEvent_Init(work, gsys, field);
    work->endType = 1;
    return event;
}

static void FunfestMissionEvent_Init(FunfestMissionEventWork *work, GameSystem *gsys, Field *field) {
    work->heapId = HEAPID_GAME_EVENT;
    work->tailHeapId = HEAPID_TAIL(work->heapId);
    work->field = field;
    work->gsys = gsys;
    work->gameData = GSYS_GetGameData(gsys);
    work->messageBGSystem = Field_GetMessageBGSystem(work->field);
    work->actorSystem = Field_GetActorSystem(work->field);
    work->funfestGimmick = Field_GetFunfestGimmick(work->field);
    work->festival = GSYS_GetLinkFestival(gsys);
    work->funfestText = getTextFileForFunfestMissions(work->heapId);
    work->passPowerData = PassPowerData_Create(work->heapId);
    work->messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SCRIPT_MESSAGE, SCRIPT_TEXT_EVENT_FEST_MISSION, work->heapId);
    work->wordSet = GFL_WordSetSystemCreate(6, 48, work->heapId);
    work->stringBuffer = GFL_StringBufCreate(161, work->heapId);
    work->formatted = GFL_StringBufCreate(161, work->heapId);
    DisableAllActorsMovement(work->actorSystem);
}

static void FunfestMissionEvent_Exit(FunfestMissionEventWork *work) {
    GFL_StringBufFree(work->formatted);
    GFL_StringBufFree(work->stringBuffer);
    GFL_WordSetSystemFree(work->wordSet);
    GFL_MessageDataFree(work->messageData);
    PassPowerData_Free(work->passPowerData);
    FestivalText_Free(work->funfestText);
    EnableAllActorsMovement(work->actorSystem);
}

// Shows a message in a chained event, which ends when it is printed or, with waitButton, when a button is pressed
static void FunfestMissionMessage_Call(GameSystem *gsys, GameEvent *parent, FieldMessageBG *messageBGSystem,
                                       MessageData *messageData, u16 messageId, BOOL waitButton) {
    GameEvent *event = GameEvent_Create(gsys, NULL, FunfestMissionMessage_Callback, sizeof(FunfestMissionMessageWork));
    FunfestMissionMessageWork *work = GameEvent_GetData(event);

    work->waitButton = waitButton;
    work->window = MessageBGPrinter_CreateInfoSystemWindow(messageBGSystem, messageData, 19);
    MessageBGPrinter_InfoSystemWindowPrintMessage(work->window, 0, 0, messageId);
    GameEvent_ChainNext(parent, event);
}

static void FunfestMissionMessage_CallNoWait(GameSystem *gsys, GameEvent *parent, FieldMessageBG *messageBGSystem,
                                             MessageData *messageData, u16 messageId) {
    FunfestMissionMessage_Call(gsys, parent, messageBGSystem, messageData, messageId, FALSE);
}

static GameEventReturnCode FunfestMissionMessage_Callback(GameEvent *event, u32 *state, void *data) {
    FunfestMissionMessageWork *work = data;

    switch (work->state) {
    case MESSAGE_STEP_PRINT:
        if (MessageBGPrinter_InfoSystemWindowMain(work->window)) {
            if (!work->waitButton) {
                break;
            }
            work->state++;
        }
        return GAMEEVENT_CONTINUE;
    case MESSAGE_STEP_WAIT_BUTTON:
        if (!(GCTX_HIDGetPressedKeys() &
              (PAD_BUTTON_A | PAD_BUTTON_B | PAD_KEY_RIGHT | PAD_KEY_LEFT | PAD_KEY_UP | PAD_KEY_DOWN))) {
            return GAMEEVENT_CONTINUE;
        }
        break;
    }
    MessageBGPrinter_DeleteInfoSystemWindow(work->window);
    return GAMEEVENT_DONE;
}

// Counts the mission hosted or joined and gives its medals, plays the mission's fanfare and shows it, then, for a
// joined mission, takes the player back into the field
static GameEventReturnCode EventFunfestMissionStart_Callback(GameEvent *event, u32 *state, void *data) {
    FunfestMissionEventWork *work = data;
    SaveControl *save;
    FunfestSave *records;
    MedalBox *medalBox;
    u16 joinedCount;
    u16 hostedCount;
    u32 zoneId;
    u32 bgm;
    GameEvent *next;

    switch (*state) {
    case START_STEP_BEGIN:
        save = GameData_GetSaveControl(work->gameData);
        records = FunfestRecords_GetFromSave(save);
        medalBox = SaveControl_GetMedalBox(save);
        if (work->joined) {
            joinedCount = FunfestRecords_AddJoined(records);
            LinkFestival_StartMission(work->festival, &work->mission, work->joined);
            work->mission = *GetFunfestMissionCfg(work->festival);
            FunfestMissionOffers_Remove(work->festival, &work->mission);
            if (joinedCount >= 1) {
                MedalBox_GiveMedal(medalBox, MEDAL_MISSION_JOIN_1);
                if (joinedCount >= 10) {
                    MedalBox_GiveMedal(medalBox, MEDAL_MISSION_JOIN_10);
                }
            }
            next = EventBGMPlay_Create(work->gsys, SEQ_ME_MISSION_START);
        } else {
            hostedCount = FunfestRecords_AddHosted(records);
            if (hostedCount >= 10) {
                MedalBox_GiveMedal(medalBox, MEDAL_MISSION_HOST_10);
                if (hostedCount >= 50) {
                    MedalBox_GiveMedal(medalBox, MEDAL_MISSION_HOST_50);
                }
            }
            next = EventMEPlay_Create(work->gsys, SEQ_ME_MISSION_START);
        }
        GameEvent_ChainNext(event, next);
        FunfestMissionLog_AddPlayer(LinkFestival_GetLog(work->festival), work->gameData, work->joined);
        JoinAvenue_RecordActivity(7);
        LinkFestival_IsNewZoneFromOutside(work->festival,
                                          TownMap_GetMapZone(work->gameData, Field_GetPlayerStateZoneID(work->field)));
        work->window = MessageBGPrinter_CreateInfoMessageWindow(work->messageBGSystem, work->messageData, 1, 1, 30, 20);
        MessageBGPrinter_ClearInfoMessageWindow(work->window);
        FunfestMission_PrintStart(work);
        (*state)++;
        break;
    case START_STEP_WAIT_MUSIC:
        if (GFL_SoundBGMIsPlaying()) {
            break;
        }
        zoneId = Field_GetPlayerStateZoneID(work->field);
        bgm = GetMapBGMIDByPlayerState2(work->gameData, zoneId, GameData_GetSeason(work->gameData));
        if (work->joined) {
            GameEvent_ChainNext(event, EventBGMPlay_Create(work->gsys, bgm));
        } else {
            GameEvent_ChainNext(event, EventPushBGMFinish_Create(work->gsys, 0, 6));
        }
        (*state)++;
        break;
    case START_STEP_CLOSE_WINDOW:
        MessageBGPrinter_ClearInfoMessageWindow(work->window);
        MessageBGPrinter_DeleteInfoMessageWindow(work->window);
        FunfestGimmick_StartMission(Field_GetFunfestGimmick(work->field));
        FunfestMission_OnZoneEnter(work->gsys, Field_GetPlayerStateZoneID(work->field));
        if (!work->joined) {
            *state = START_STEP_EXIT;
            break;
        }
        GFL_SoundSEPlay(SEQ_SE_W295_01);
        GameEvent_ChainNext(
            event, CallFieldMapEntranceOutTransitionDefault(work->gsys, work->field, FIELD_TRANSITION_FADE_WHITE, 0));
        (*state)++;
        break;
    case START_STEP_CLOSE_FIELD:
        EncounterSystem_CancelPhenomenon(Field_GetEncounterSystem(work->field));
        FieldSubscreen_ChangeImm(Field_GetSubscreen(work->field), 10);
        GameEvent_ChainNext(event, CreateFieldCloseEvent(work->gsys, work->field));
        (*state)++;
        break;
    case START_STEP_OPEN_FIELD:
        GameEvent_ChainNext(event, EventFieldOpen_CreateHeadless(work->gsys));
        (*state)++;
        break;
    case START_STEP_TRANSITION_IN:
        GameEvent_ChainNext(
            event, CallFieldMapEntranceInTransition(work->gsys, work->field, FIELD_TRANSITION_FADE_WHITE, 0, 1, 0, 0));
        (*state)++;
        break;
    case START_STEP_EXIT:
        if (work->joined) {
            LinkFestival_StartTimer(work->festival, work->joined);
        }
        FunfestMissionEvent_Exit(work);
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

static GameEventReturnCode EventFunfestMissionMessage_Callback(GameEvent *event, u32 *state, void *data) {
    FunfestMissionEventWork *work = data;

    switch (*state) {
    case MESSAGE_STEP_SHOW:
        FunfestMissionMessage_Call(work->gsys, event, work->messageBGSystem, work->messageData, work->messageType + 4,
                                   TRUE);
        (*state)++;
        break;
    case MESSAGE_STEP_RECORD:
        FunfestMissionOffers_Remove(work->festival, &work->mission);
        LinkFestival_AddRecord(work->festival, &work->mission);
        FunfestMissionEvent_Exit(work);
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

static GameEventReturnCode EventFunfestMissionMenu_Callback(GameEvent *event, u32 *state, void *data) {
    FunfestMissionEventWork *work = data;
    u32 menuArgs;

    switch (*state) {
    case MENU_STEP_EFFECT:
        GameEvent_ChainNext(
            event, EventFieldEffect_Create(work->gsys, Field_Get3DCi(work->field), FIELD_3D_CUTIN_FUNFEST_MISSION));
        (*state)++;
        break;
    case MENU_STEP_MESSAGE:
        FunfestMissionMessage_CallNoWait(work->gsys, event, work->messageBGSystem, work->messageData, 1);
        (*state)++;
        break;
    case MENU_STEP_OPEN:
        menuArgs = 1;
        GameEvent_ChainNext(event, GameEvent_CreateOverlayDelegate(work->gsys, OVERLAY_EVENT_FESTIVAL,
                                                                   EventFestival_Create, &menuArgs));
        (*state)++;
        break;
    default:
        FunfestMissionEvent_Exit(work);
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

static GameEventReturnCode EventFunfestMissionInfo_Callback(GameEvent *event, u32 *state, void *data) {
    FunfestMissionEventWork *work = data;

    switch (*state) {
    case INFO_STEP_MESSAGE:
        FunfestMissionMessage_CallNoWait(work->gsys, event, work->messageBGSystem, work->messageData, 2);
        (*state)++;
        break;
    case INFO_STEP_SHOW:
        work->window = MessageBGPrinter_CreateInfoMessageWindow(work->messageBGSystem, work->messageData, 1, 1, 30, 20);
        MessageBGPrinter_ClearInfoMessageWindow(work->window);
        FunfestMission_PrintInfo(work);
        (*state)++;
        break;
    case INFO_STEP_WAIT_BUTTON:
        if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
            (*state)++;
        }
        break;
    default:
        MessageBGPrinter_ClearInfoMessageWindow(work->window);
        MessageBGPrinter_DeleteInfoMessageWindow(work->window);
        FunfestMissionEvent_Exit(work);
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

// Says the mission is over, puts the Funfest's music back and reloads the field
static GameEventReturnCode EventFunfestMissionEnd_Callback(GameEvent *event, u32 *state, void *data) {
    FunfestMissionEventWork *work = data;
    u32 bgm;

    switch (*state) {
    case END_STEP_MESSAGE:
        FunfestMissionMessage_CallNoWait(work->gsys, event, work->messageBGSystem, work->messageData,
                                         work->endType + 3);
        (*state)++;
        break;
    case END_STEP_TRANSITION_OUT:
        GameEvent_ChainNext(
            event, CallFieldMapEntranceOutTransitionDefault(work->gsys, work->field, FIELD_TRANSITION_FADE_WHITE, 0));
        (*state)++;
        break;
    case END_STEP_RESTORE_MUSIC:
        FunfestGimmick_EndMission(Field_GetFunfestGimmick(work->field));
        bgm = LinkFestival_GetNormalChangeBGMID(work->festival);
        if (bgm != LINK_FESTIVAL_BGM_NO_CHANGE) {
            GameEvent_ChainNext(event, EventBGMChange_Create(work->gsys, bgm, 60, 60));
        }
        (*state)++;
        break;
    case END_STEP_CLOSE_FIELD:
        GameEvent_ChainNext(event, CreateFieldCloseEvent(work->gsys, work->field));
        (*state)++;
        break;
    case END_STEP_OPEN_FIELD:
        GameEvent_ChainNext(event, EventFieldOpen_CreateHeadless(work->gsys));
        (*state)++;
        break;
    case END_STEP_TRANSITION_IN:
        FieldSubscreen_ChangeImm(Field_GetSubscreen(work->field), 0);
        GameEvent_ChainNext(
            event, CallFieldMapEntranceInTransition(work->gsys, work->field, FIELD_TRANSITION_FADE_WHITE, 0, 1, 0, 0));
        (*state)++;
        break;
    default:
        if (FieldSound_IsBusy(GameData_GetFieldSoundSystem(work->gameData))) {
            break;
        }
        FunfestMissionEvent_Exit(work);
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

static void FunfestMission_PrintLine(FunfestMissionEventWork *work, StringBuf *format, u16 x, u16 row) {
    GFL_WordSetFormatStringBuffer(work->wordSet, work->formatted, format);
    MessageBGPrinter_InfoMessageWindowPrintString(work->window, x, row * 16 + 8, work->formatted);
}

// Prints the mission's name and description, the time it has left, how many it wants and its kind
static void FunfestMission_Print(FunfestMissionEventWork *work) {
    s32 seconds = FunfestMissionConfig_GetSecondsLeft(&work->mission);
    s32 minutes;

    GFL_MessageDataLoadStringBuffer(work->messageData, EventFestMission_Text_Empty, work->stringBuffer);
    FunfestMission_GetMessage(work->funfestText, work->formatted, &work->mission, work->tailHeapId);
    GFL_WordSetSetStringBuffer(work->wordSet, 0, work->formatted, 0, 1, 2);
    FunfestMission_PrintLine(work, work->stringBuffer, 0, 0);
    FunfestMission_GetResultMessage(work->funfestText, work->stringBuffer, &work->mission, work->heapId);
    FunfestMission_PrintLine(work, work->stringBuffer, 0, 2);
    minutes = seconds / 60;
    WordSetNumber(work->wordSet, 2, minutes, 4, NUMBER_PAD_NONE, TRUE);
    WordSetNumber(work->wordSet, 3, seconds % 60, 2, NUMBER_PAD_NONE, TRUE);
    WordSetNumber(work->wordSet, 4, work->mission.info.count, 4, NUMBER_PAD_NONE, TRUE);
    if (minutes == 0) {
        GFL_MessageDataLoadStringBuffer(work->messageData, EventFestMission_Text_TimeRemainingSec, work->stringBuffer);
    } else {
        GFL_MessageDataLoadStringBuffer(work->messageData, EventFestMission_Text_TimeRemainingMinSec,
                                        work->stringBuffer);
    }
    FunfestMission_PrintLine(work, work->stringBuffer, 8, 7);
    GFL_MessageDataLoadStringBuffer(work->messageData, work->mission.info.targetKind + 13, work->stringBuffer);
    FunfestMission_PrintLine(work, work->stringBuffer, 8, 8);
}

static void FunfestMission_PrintStart(FunfestMissionEventWork *work) {
    FunfestMission_Print(work);
}

static void FunfestMission_PrintInfo(FunfestMissionEventWork *work) {
    FunfestMission_Print(work);
}
