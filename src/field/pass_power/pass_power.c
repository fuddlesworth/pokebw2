#include "types.h"
#include "constants/arc.h"
#include "constants/items.h"
#include "constants/script_text_banks.h"
#include "constants/sound.h"
#include "field/actor/actor.h"
#include "field/beacon/beacon_game_beacon_set.h"
#include "field/map/map.h"
#include "field/menu/menu_message_bg.h"
#include "field/pass_power/pass_power.h"
#include "field/script/script.h"
#include "field/script/script_event.h"
#include "gfl/graphics/graphics_fade.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_record.h"
#include "system/game/game_system.h"
#include "system/save_data/save_data_bag.h"
#include "system/save_data/save_data_high_link.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_string_tool.h"
#include "system/ui/ui_word_set.h"
#include "text/script/global_pass_power.h"

// The pass power whose script gets 16 in place of its effect
#define PASS_POWER_027 0x27

// The steps of the flash event; any later step ends it
enum {
    FLASH_STEP_FADE_TO_WHITE,
    FLASH_STEP_WAIT_WHITE,
    FLASH_STEP_WAIT_CLEAR,
};

// The steps of the list event; any later step closes it
enum {
    LIST_STEP_OPEN_MESSAGE,
    LIST_STEP_WAIT_MESSAGE,
    LIST_STEP_SHOW_LIST,
    LIST_STEP_WAIT_KEY,
};

typedef struct {
    u32 unk00;
    GameSystem *gsys;
    GameData *gameData;
} PassPowerFlashWork;

typedef struct {
    u16 unk00;
    HeapID heapId;
    HeapID tailHeapId;
    GameSystem *gsys;
    GameData *gameData;
    Field *field;
    FieldMessageBG *messageBGSystem;
    MoneyWindow *listWindow;
    MMSystem *actorSystem;
    FieldMessageWindow *messageWindow;
    u32 unk24;
    MessageData *messageData;
    WordSet *wordSet;
    PassPowerData *passPowerData;
    StringBuf *stringBuffer;
    StringBuf *formatted;
} PassPowerListWork;

static void PassPowerList_Init(PassPowerListWork *work, GameSystem *gsys, Field *field);
static void PassPowerList_Exit(PassPowerListWork *work);
static GameEventReturnCode EventPassPowerFlash_Callback(GameEvent *event, u32 *state, void *data);
static void PassPower_ApplyInstant(GameSystem *gsys, WordSet *wordSet, u32 effect);
static GameEventReturnCode EventPassPowerList_Callback(GameEvent *event, u32 *state, void *data);
static void PassPowerList_PrintRow(PassPowerListWork *work, StringBuf *format, u8 passPower, u16 seconds, u8 row);
static void PassPowerList_Print(PassPowerListWork *work);

GameEvent *EventPassPowerActivate_Create(GameSystem *gsys, void *args) {
    u32 *params = args;
    GameRecords *records;
    GameEvent *event;
    ScriptWork *work;
    GameData *gameData;
    PassPowerData *data;
    u32 passPower;
    u32 effect;

    gameData = GSYS_GetGameData(gsys);
    data = PassPowerData_Create(HEAPID_TAIL(HEAPID_FIELD_MAP));
    passPower = params[0];
    effect = 0;
    event = EventScriptCall_Create(gsys, 0x28c3, NULL, HEAPID_FIELD_MAP);
    work = EventScriptCall_GetWork(event);
    if (!PassPower_IsIDValid(passPower)) {
        passPower = 0;
    }
    records = getTrainerCardInfoBlkAddress(GameData_GetSaveControl(gameData));
    effect = PassPowerData_GetEffect(data, passPower);
    PassPower_Activate(passPower, data, params[1]);
    RecordAdd(records, 45, 1);
    if (passPower == PASS_POWER_027) {
        ScriptWork_SetParams(work, passPower, 16, params[1], 0);
    } else {
        // The script's parameters are u16s; the prototype's u32 needs the cast to narrow it as the original does
        ScriptWork_SetParams(work, passPower, (u16)effect, params[1], 0);
    }
    PassPower_ApplyInstant(gsys, ScriptWork_GetWordSet(work), effect);
    if (params[1]) {
        u16 price = PassPowerData_GetPrice(data, passPower);
        BagSave_SubItem(GameData_GetBag(gameData), ITEM_PASS_ORB, price, HEAPID_TAIL(HEAPID_FIELD_MAP));
        GameBeacon_BroadcastPassPower(passPower);
    } else {
        GameBeacon_BroadcastReceivedPassPower(passPower);
    }
    PassPowerData_Free(data);
    return event;
}

GameEvent *EventPassPowerDepleted_Create(GameSystem *gsys, void *args) {
    return EventScriptCall_Create(gsys, 0x28c4, NULL, HEAPID_FIELD_MAP);
}

GameEvent *EventPassPowerFlash_Create(GameSystem *gsys) {
    GameEvent *event = GameEvent_Create(gsys, NULL, EventPassPowerFlash_Callback, sizeof(PassPowerFlashWork));
    PassPowerFlashWork *work = GameEvent_GetData(event);

    work->gameData = GSYS_GetGameData(gsys);
    work->gsys = gsys;
    return event;
}

GameEvent *EventPassPowerList_Create(GameSystem *gsys, Field *field) {
    GameEvent *event = GameEvent_Create(gsys, NULL, EventPassPowerList_Callback, sizeof(PassPowerListWork));

    PassPowerList_Init(GameEvent_GetData(event), gsys, field);
    return event;
}

static void PassPowerList_Init(PassPowerListWork *work, GameSystem *gsys, Field *field) {
    work->heapId = HEAPID_FIELD_MAP;
    work->tailHeapId = HEAPID_TAIL(work->heapId);
    work->field = field;
    work->gsys = gsys;
    work->gameData = GSYS_GetGameData(gsys);
    work->messageBGSystem = Field_GetMessageBGSystem(work->field);
    work->actorSystem = Field_GetActorSystem(work->field);
    work->passPowerData = PassPowerData_Create(work->heapId);
    work->messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SCRIPT_MESSAGE, SCRIPT_TEXT_GLOBAL_PASS_POWER, work->heapId);
    work->wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
    work->stringBuffer = GFL_StringBufCreate(129, work->heapId);
    work->formatted = GFL_StringBufCreate(129, work->heapId);
    DisableAllActorsMovement(work->actorSystem);
}

static void PassPowerList_Exit(PassPowerListWork *work) {
    GFL_StringBufFree(work->formatted);
    GFL_StringBufFree(work->stringBuffer);
    GFL_WordSetSystemFree(work->wordSet);
    GFL_MessageDataFree(work->messageData);
    PassPowerData_Free(work->passPowerData);
    EnableAllActorsMovement(work->actorSystem);
}

static GameEventReturnCode EventPassPowerFlash_Callback(GameEvent *event, u32 *state, void *data) {
    switch (*state) {
    case FLASH_STEP_FADE_TO_WHITE:
        GFL_FadeSet(FADE_ENGINE_A_WHITE, 10, 16, 4);
        GFL_SoundSEPlay(SEQ_SE_W295_01);
        (*state)++;
        break;
    case FLASH_STEP_WAIT_WHITE:
        if (GFL_FadeIsRunning()) {
            break;
        }
        GFL_FadeSet(FADE_ENGINE_A_WHITE, 16, 0, 8);
        (*state)++;
        // fallthrough
    case FLASH_STEP_WAIT_CLEAR:
        if (GFL_FadeIsRunning()) {
            break;
        }
        // fallthrough
    default:
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

// Puts the first Pokémon able to battle in the word set, and applies the pass powers that act at once
static void PassPower_ApplyInstant(GameSystem *gsys, WordSet *wordSet, u32 effect) {
    PokemonParty *party = GameData_GetParty(GSYS_GetGameData(gsys));
    u8 slot = PokemonParty_GetFirstBattleReady(party);

    loadPokemonNicknameToStringBuffer(wordSet, 1, PokemonParty_GetPkm(party, slot));
    switch (effect) {
    case PASS_POWER_EFFECT_HP_RESTORE:
        PassPower_ApplyHPRestore(party);
        break;
    case PASS_POWER_EFFECT_PP_RESTORE:
        PassPower_ApplyPPRestore(party);
        break;
    }
}

static GameEventReturnCode EventPassPowerList_Callback(GameEvent *event, u32 *state, void *data) {
    PassPowerListWork *work = data;

    switch (*state) {
    case LIST_STEP_OPEN_MESSAGE:
        work->messageWindow = MessageBGPrinter_CreateInfoSystemWindow(work->messageBGSystem, work->messageData, 19);
        MessageBGPrinter_InfoSystemWindowPrintMessage(work->messageWindow, 0, 0, 3);
        (*state)++;
        break;
    case LIST_STEP_WAIT_MESSAGE:
        if (MessageBGPrinter_InfoSystemWindowMain(work->messageWindow)) {
            MessageBGPrinter_DeleteInfoSystemWindow(work->messageWindow);
            (*state)++;
        }
        break;
    case LIST_STEP_SHOW_LIST:
        work->listWindow =
            MessageBGPrinter_CreateInfoMessageWindow(work->messageBGSystem, work->messageData, 4, 1, 24, 22);
        MessageBGPrinter_ClearInfoMessageWindow(work->listWindow);
        PassPowerList_Print(work);
        (*state)++;
        break;
    case LIST_STEP_WAIT_KEY:
        if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
            (*state)++;
        }
        break;
    default:
        MessageBGPrinter_ClearInfoMessageWindow(work->listWindow);
        MessageBGPrinter_DeleteInfoMessageWindow(work->listWindow);
        PassPowerList_Exit(work);
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

// Prints a pass power's name and the minutes and seconds it has left on a row of the list
static void PassPowerList_PrintRow(PassPowerListWork *work, StringBuf *format, u8 passPower, u16 seconds, u8 row) {
    loadPassPowerToStringBuffer(work->wordSet, 0, passPower);
    WordSetNumber(work->wordSet, 1, seconds / 60, 2, NUMBER_PAD_SPACE, TRUE);
    WordSetNumber(work->wordSet, 2, seconds % 60, 2, NUMBER_PAD_ZERO, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->formatted, format);
    MessageBGPrinter_InfoMessageWindowPrintString(work->listWindow, 0, row * 16, work->formatted);
}

// Prints the pass powers in use, the one with the least time left first
static void PassPowerList_Print(PassPowerListWork *work) {
    u8 passPowers[PASS_POWER_EFFECT_COUNT];
    u8 order[PASS_POWER_EFFECT_COUNT];
    u16 seconds[PASS_POWER_EFFECT_COUNT];
    u8 count;
    u8 passPower;
    u8 effect;
    u8 i, j;
    u8 tmp;

    // The High Link save is fetched and not used
    getHighLinkBlockAddress(GameData_GetSaveControl(work->gameData));
    GFL_MessageDataLoadStringBuffer(work->messageData, GlobalPassPower_Text_ActivePassPower, work->stringBuffer);
    MessageBGPrinter_InfoMessageWindowPrintString(work->listWindow, 0, 0, work->stringBuffer);
    GFL_MessageDataLoadStringBuffer(work->messageData, GlobalPassPower_Text_Empty_3, work->stringBuffer);

    for (effect = 0, count = 0; effect < PASS_POWER_EFFECT_COUNT; effect++) {
        order[effect] = effect;
        passPower = PassPower_GetUsedIDByEffect(effect);
        if (passPower != HIGH_LINK_POWER_NONE) {
            seconds[count] = PassPower_GetRemainingSeconds(effect);
            passPowers[count] = passPower;
            count++;
        }
    }

    for (i = 0; i < count - 1; i++) {
        for (j = count - 1; j > i; j--) {
            if (seconds[order[j - 1]] > seconds[order[j]]) {
                tmp = order[j];
                order[j] = order[j - 1];
                order[j - 1] = tmp;
            }
        }
    }

    for (i = 0; i < count; i++) {
        PassPowerList_PrintRow(work, work->stringBuffer, passPowers[order[i]], seconds[order[i]], i + 1);
    }
}
