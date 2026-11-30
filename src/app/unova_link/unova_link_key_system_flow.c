#include "types.h"
#include "app/unova_link/unova_link.h"
#include "app/unova_link/unova_link_key_system_flow.h"
#include "constants/sound.h"
#include "constants/version.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/input/input_key.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/save/save_backup_system.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "system/game/game_data.h"
#include "system/game/game_dsi.h"
#include "system/save_data/save_data_outside.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_bmp_menu_list.h"
#include "system/ui/ui_bmp_oam.h"
#include "system/ui/ui_key_info.h"
#include "system/ui/ui_word_set.h"
#include "system/zone/zone_data.h"
#include "text/system/key_system.h"

// Phases of KeySystemFlow_SequenceGameClear.
enum {
    KEY_GAME_CLEAR_STEP_START_SCENE = 0,
    KEY_GAME_CLEAR_STEP_FADE_IN = 1,
    KEY_GAME_CLEAR_STEP_START_ANIMATION = 2,
    KEY_GAME_CLEAR_STEP_WAIT_ANIMATION = 3,
    KEY_GAME_CLEAR_STEP_UNLOCK = 4,
    KEY_GAME_CLEAR_STEP_FADE_OUT = 5,
    KEY_GAME_CLEAR_STEP_END_SCENE = 6,
    KEY_GAME_CLEAR_STEP_END = 7,
};

// Phases of KeySystemFlow_SequenceMenu.
enum {
    KEY_MENU_STEP_START_SCENE = 0,
    KEY_MENU_STEP_INPUT = 1,
    KEY_MENU_STEP_END_SCENE = 2,
    KEY_MENU_STEP_DISPATCH = 3,
    KEY_MENU_STEP_END = 4,
};

// Phases of KeySystemFlow_SequenceExchange.
enum {
    KEY_EXCHANGE_STEP_START_SCENE = 0,
    KEY_EXCHANGE_STEP_PRINT_PROMPT = 1,
    KEY_EXCHANGE_STEP_WAIT_PROMPT = 2,
    KEY_EXCHANGE_STEP_WAIT_MENU_DRAW = 3,
    KEY_EXCHANGE_STEP_SELECT = 4,
    KEY_EXCHANGE_STEP_START_RETRY_SCENE = 5,
    KEY_EXCHANGE_STEP_PRINT_RETRY = 6,
    KEY_EXCHANGE_STEP_START_CONNECT_SCENE = 7,
    KEY_EXCHANGE_STEP_CONNECT = 8,
    KEY_EXCHANGE_STEP_WAIT_CONNECTION = 9,
    KEY_EXCHANGE_STEP_WAIT_CANCEL = 10,
    KEY_EXCHANGE_STEP_END_FAILED_SCENE = 11,
    KEY_EXCHANGE_STEP_END_CANCELED_SCENE = 12,
    KEY_EXCHANGE_STEP_SEND_SAVE_INFO = 13,
    KEY_EXCHANGE_STEP_WAIT_SAVE_INFO = 14,
    KEY_EXCHANGE_STEP_SEND_KEY_INFO = 15,
    KEY_EXCHANGE_STEP_WAIT_KEY_INFO = 16,
    KEY_EXCHANGE_STEP_END_CONNECT_SCENE = 17,
    KEY_EXCHANGE_STEP_FIRST_EXCHANGE = 18,
    KEY_EXCHANGE_STEP_SECOND_EXCHANGE = 19,
    KEY_EXCHANGE_STEP_DISCONNECT = 20,
    KEY_EXCHANGE_STEP_WAIT_DISCONNECT = 21,
    KEY_EXCHANGE_STEP_SAVE_RECEIVED = 22,
    KEY_EXCHANGE_STEP_PRINT_DONE = 23,
    KEY_EXCHANGE_STEP_WAIT_DONE = 24,
    KEY_EXCHANGE_STEP_END = 25,
};

// Phases of KeySystemFlow_SequenceSettings.
enum {
    KEY_SETTINGS_STEP_START_SCENE = 0,
    KEY_SETTINGS_STEP_INPUT = 1,
    KEY_SETTINGS_STEP_END_SCENE = 2,
    KEY_SETTINGS_STEP_DISPATCH = 3,
    KEY_SETTINGS_STEP_RESTART = 4,
};

// Phases of KeySystemFlow_SequenceDifficulty.
enum {
    KEY_DIFFICULTY_STEP_START_SCENE = 0,
    KEY_DIFFICULTY_STEP_INPUT = 1,
    KEY_DIFFICULTY_STEP_SAVE = 2,
    KEY_DIFFICULTY_STEP_PRINT_INFO = 3,
    KEY_DIFFICULTY_STEP_WAIT_SAVE_MESSAGE = 4,
    KEY_DIFFICULTY_STEP_PRINT_CHANGED = 5,
    KEY_DIFFICULTY_STEP_WAIT_CHANGED = 6,
    KEY_DIFFICULTY_STEP_RESET_INPUT = 7,
    KEY_DIFFICULTY_STEP_PRINT_BLOCKED = 8,
    KEY_DIFFICULTY_STEP_WAIT_BLOCKED = 9,
    KEY_DIFFICULTY_STEP_END_SCENE = 10,
    KEY_DIFFICULTY_STEP_END = 11,
};

// Phases of KeySystemFlow_SequenceCity.
enum {
    KEY_CITY_STEP_START_SCENE = 0,
    KEY_CITY_STEP_INPUT = 1,
    KEY_CITY_STEP_SAVE = 2,
    KEY_CITY_STEP_PRINT_INFO = 3,
    KEY_CITY_STEP_WAIT_SAVE_MESSAGE = 4,
    KEY_CITY_STEP_PRINT_CHANGED = 5,
    KEY_CITY_STEP_WAIT_CHANGED = 6,
    KEY_CITY_STEP_RESET_INPUT = 7,
    KEY_CITY_STEP_PRINT_BLOCKED = 8,
    KEY_CITY_STEP_WAIT_BLOCKED = 9,
    KEY_CITY_STEP_END_SCENE = 10,
    KEY_CITY_STEP_END = 11,
};

// Phases of KeySystemFlow_SequenceChamber.
enum {
    KEY_CHAMBER_STEP_START_SCENE = 0,
    KEY_CHAMBER_STEP_INPUT = 1,
    KEY_CHAMBER_STEP_SAVE = 2,
    KEY_CHAMBER_STEP_PRINT_INFO = 3,
    KEY_CHAMBER_STEP_WAIT_SAVE_MESSAGE = 4,
    KEY_CHAMBER_STEP_PRINT_CHANGED = 5,
    KEY_CHAMBER_STEP_WAIT_CHANGED = 6,
    KEY_CHAMBER_STEP_RESET_INPUT = 7,
    KEY_CHAMBER_STEP_PRINT_BLOCKED = 8,
    KEY_CHAMBER_STEP_WAIT_BLOCKED = 9,
    KEY_CHAMBER_STEP_END_SCENE = 10,
    KEY_CHAMBER_STEP_END = 11,
};

// Phases of KeySystemFlow_SequenceReceive.
enum {
    KEY_RECEIVE_STEP_CHECK_KEYS = 0,
    KEY_RECEIVE_STEP_PRINT_NONE = 1,
    KEY_RECEIVE_STEP_WAIT_NONE = 2,
    KEY_RECEIVE_STEP_START_SCENE = 3,
    KEY_RECEIVE_STEP_SYNC = 4,
    KEY_RECEIVE_STEP_WAIT_SYNC = 5,
    KEY_RECEIVE_STEP_FIND_KEY = 6,
    KEY_RECEIVE_STEP_WAIT_ANIMATION = 7,
    KEY_RECEIVE_STEP_END_SCENE = 8,
    KEY_RECEIVE_STEP_END = 9,
};

// Phases of KeySystemFlow_SequenceSend.
enum {
    KEY_SEND_STEP_CHECK_KEYS = 0,
    KEY_SEND_STEP_PRINT_NONE = 1,
    KEY_SEND_STEP_WAIT_NONE = 2,
    KEY_SEND_STEP_START_SCENE = 3,
    KEY_SEND_STEP_WAIT_PRINT = 4,
    KEY_SEND_STEP_SYNC = 5,
    KEY_SEND_STEP_WAIT_SYNC = 6,
    KEY_SEND_STEP_FIND_KEY = 7,
    KEY_SEND_STEP_WAIT_KEY_MESSAGE = 8,
    KEY_SEND_STEP_END_SCENE = 9,
    KEY_SEND_STEP_END = 10,
};

// Phases of KeySystemFlow_SequenceSave.
enum {
    KEY_SAVE_STEP_PRINT_WAIT = 0,
    KEY_SAVE_STEP_WAIT_PRINT = 1,
    KEY_SAVE_STEP_WAIT_WRITE = 2,
    KEY_SAVE_STEP_PLAY_SOUND = 3,
    KEY_SAVE_STEP_NEXT_FRAME = 4,
    KEY_SAVE_STEP_WAIT_DELAY = 5,
    KEY_SAVE_STEP_WAIT_DONE = 6,
    KEY_SAVE_STEP_END = 7,
};

// The Key System's sequences and scenes: exchanging keys with another Black 2 or White 2 over infrared, and the
// settings that keys unlock, the difficulty, the city and the chamber behind the mystery door. The ROM doesn't name
// this file; its helpers and the scene tables are in key_system_flow_sub.c (the ROM's .rodata order says so: the
// four message tables below pack as one section before the sub file's initializer and scene tables)

static void KeySystemFlow_SequenceExchange(KeySystemSequence *seq, int *state, void *work);
static void KeySystemFlow_SequenceSettings(KeySystemSequence *seq, int *state, void *work);
static void KeySystemFlow_SequenceDifficulty(KeySystemSequence *seq, int *state, void *work);
static void KeySystemFlow_SequenceCity(KeySystemSequence *seq, int *state, void *work);
static void KeySystemFlow_SequenceChamber(KeySystemSequence *seq, int *state, void *work);
static void KeySystemFlow_SequenceReceive(KeySystemSequence *seq, int *state, void *work);
static void KeySystemFlow_SequenceSend(KeySystemSequence *seq, int *state, void *work);
static void KeySystemFlow_SequenceSave(KeySystemSequence *seq, int *state, void *work);
static void KeySystemFlow_SequenceStartMenuScene(KeySystemSequence *seq, int *state, void *work);
static void KeySystemFlow_SequenceStartConnectScene(KeySystemSequence *seq, int *state, void *work);
static void KeySystemFlow_SequenceStartSettingsScene(KeySystemSequence *seq, int *state, void *work);
static void KeySystemFlow_SequenceStartDifficultyScene(KeySystemSequence *seq, int *state, void *work);
static void KeySystemFlow_SequenceStartCityScene(KeySystemSequence *seq, int *state, void *work);
static void KeySystemFlow_SequenceStartKeyAnimScene(KeySystemSequence *seq, int *state, void *work);
static void KeySystemFlow_SequenceStartSendScene(KeySystemSequence *seq, int *state, void *work);
static void KeySystemFlow_SequenceStartKeysHeldScene(KeySystemSequence *seq, int *state, void *work);
static void KeySystemFlow_SequenceStartChamberScene(KeySystemSequence *seq, int *state, void *work);

// What a key that is already enabled says, what an unlocked key says, and the keys' names in the lists of keys
// being sent and held, in each version's order. MWCC heapsorts a unit's data by size, which gives the ROM's
// order of the three equal-size tables (unlocked, send, held) only from this declaration order
static const u16 sKeyEnabledMsgs[KEY_SYSTEM_KEY_COUNT] = { KeySystem_Text_ObtainedEasyKeyKeys,
                                                           KeySystem_Text_ObtainedChallengeKeyKeys, 0,
                                                           KeySystem_Text_ObtainedIronKeyKeys,
                                                           KeySystem_Text_ObtainedIcebergKeyKeys };
static const u16 sHeldKeyNameMsgs[2][KEY_SYSTEM_KEY_COUNT] = {
    { KeySystem_Text_EasyKey, KeySystem_Text_ChallengeKey, KeySystem_Text_TreehollowKey, KeySystem_Text_IronKey,
      KeySystem_Text_IcebergKey },
    { KeySystem_Text_EasyKey, KeySystem_Text_ChallengeKey, KeySystem_Text_TowerKey, KeySystem_Text_IronKey,
      KeySystem_Text_IcebergKey },
};
static const u16 sSendKeyNameMsgs[2][KEY_SYSTEM_KEY_COUNT] = {
    { KeySystem_Text_EasyKey, KeySystem_Text_ChallengeKey, KeySystem_Text_TreehollowKey, KeySystem_Text_IronKey,
      KeySystem_Text_IcebergKey },
    { KeySystem_Text_EasyKey, KeySystem_Text_ChallengeKey, KeySystem_Text_TowerKey, KeySystem_Text_IronKey,
      KeySystem_Text_IcebergKey },
};
static const u16 sKeyUnlockedMsgs[2][KEY_SYSTEM_KEY_COUNT] = {
    { KeySystem_Text_ObtainedEasyKeyEasy, KeySystem_Text_ObtainedChallengeKeyChallenge,
      KeySystem_Text_ObtainedTreehollowKeyKeys, KeySystem_Text_ObtainedIronKeyIron,
      KeySystem_Text_ObtainedIcebergKeyIceberg },
    { KeySystem_Text_ObtainedEasyKeyEasy, KeySystem_Text_ObtainedChallengeKeyChallenge,
      KeySystem_Text_ObtainedTowerKeyKeys, KeySystem_Text_ObtainedIronKeyIron,
      KeySystem_Text_ObtainedIcebergKeyIceberg },
};

// The windows of the keys being sent, a title and then a key's name in each
static KeySystemMessageWindowTemplate sSendTemplates[] = {
    { 1, 4, 18, 2, KeySystem_Text_KeysHeld },
    { 1, 7, 18, 2, 0 },
    { 1, 10, 18, 2, 0 },
    { 1, 13, 18, 2, 0 },
    { 1, 16, 18, 2, 0 },
};

// The windows of the keys held
static KeySystemMessageWindowTemplate sKeysHeldTemplates[] = {
    { 1, 1, 18, 2, KeySystem_Text_KeysHeld },
    { 1, 4, 18, 2, 0 },
    { 1, 7, 18, 2, 0 },
    { 1, 10, 18, 2, 0 },
    { 1, 13, 18, 2, 0 },
    { 1, 16, 18, 2, 0 },
    { 1, 19, 18, 2, 0 },
};

void KeySystemFlow_Init(KeySystemWork *work, HeapID heapId) {
    KeySystemKeyState_Init(&work->keys, work->keyInfo);
    KeySystemSaveInfo_Init(&work->saveInfo, work->param->gameData);
    if (work->param->mode == UNOVA_LINK_MODE_GAME_CLEAR) {
        GFL_SoundBGMPush();
        KeySystemBG_StartFade(work->bg, KEY_SYSTEM_BG_FADE_1_TO_0, 1);
        GFL_NetSetIconScreen(TRUE, heapId);
    }
}

void KeySystemFlow_Exit(KeySystemWork *work) {
    UnovaLinkParam *param = work->param;

    if (param->mode == UNOVA_LINK_MODE_GAME_CLEAR) {
        if (param->key <= KEY_SYSTEM_KEY_CHALLENGE) {
            TrainerGameInfo_SetKeyNotice(getTrainerCardDataBlkAddress(param->gameData), 1);
        }
        GFL_SoundBGMPop();
    }
}

void KeySystemFlow_SequenceGameClear(KeySystemSequence *seq, int *state, void *data) {
    KeySystemWork *work = data;
    StringBuf *str;
    BOOL enabled;
    u16 messageId;

    switch (*state) {
    case KEY_GAME_CLEAR_STEP_START_SCENE:
        KeySystem_CreateMessageWindow(work, HEAPID_KEY_SYSTEM);
        KeySystemSequence_Push(seq, KeySystemFlow_SequenceStartKeyAnimScene);
        (*state)++;
        break;
    case KEY_GAME_CLEAR_STEP_FADE_IN:
        KeySystemSequence_Push(seq, KeySystem_SequenceFadeIn);
        (*state)++;
        break;
    case KEY_GAME_CLEAR_STEP_START_ANIMATION:
        enabled = FALSE;
        messageId = sKeyNameMsgs[VERSION_INDEX][work->param->key];
        str = GFL_MessageDataLoadStringBufferNew(work->messageData, sKeyUnlockedMsgs[VERSION_INDEX][work->param->key]);
        if (work->param->key == KEY_SYSTEM_KEY_CITY) {
            enabled = TRUE;
        } else if (keyEnabler(work->keyInfo, work->param->key)) {
            enabled = TRUE;
            GFL_StringBufFree(str);
            str = GFL_MessageDataLoadStringBufferNew(work->messageData, sKeyEnabledMsgs[work->param->key]);
        }
        KeySystemKeyAnim_Start(&work->keyAnim, work->param->key, work->messageData, messageId, str, enabled);
        GFL_StringBufFree(str);
        (*state)++;
        break;
    case KEY_GAME_CLEAR_STEP_WAIT_ANIMATION:
        if (KeySystemKeyAnim_Update(&work->keyAnim)) {
            (*state)++;
        }
        break;
    case KEY_GAME_CLEAR_STEP_UNLOCK:
        KeyInfo_UnlockKey(work->keyInfo, work->param->key);
        if (work->param->key != KEY_SYSTEM_KEY_CITY) {
            KeyInfo_EnableKey(work->keyInfo, work->param->key);
        }
        (*state)++;
        break;
    case KEY_GAME_CLEAR_STEP_FADE_OUT:
        KeySystemSequence_Push(seq, KeySystem_SequenceFadeOut);
        (*state)++;
        break;
    case KEY_GAME_CLEAR_STEP_END_SCENE:
        KeySystemSequence_Push(seq, KeySystem_SequenceEndScene);
        KeySystem_FreeMessageWindow(work);
        (*state)++;
        break;
    case KEY_GAME_CLEAR_STEP_END:
        KeySystemSequence_Pop(seq);
        break;
    }
}

void KeySystemFlow_SequenceMenu(KeySystemSequence *seq, int *state, void *data) {
    KeySystemWork *work = data;

    switch (*state) {
    case KEY_MENU_STEP_START_SCENE:
        KeySystemSequence_Push(seq, KeySystemFlow_SequenceStartMenuScene);
        (*state)++;
        break;
    case KEY_MENU_STEP_INPUT:
        KeySystemList_Update(work->list);
        if (KeySystemList_IsChanged(work->list) && KeySystemMessageWindow_IsDone(work->infoWindow)) {
            KeySystemMessageWindow_PrintMessage(work->infoWindow, work->messageData,
                                                KeySystemList_GetCursor(work->list) + 18, KEY_SYSTEM_MESSAGE_PRINT);
        }
        if (KeySystemList_IsDecided(work->list)) {
            work->choice = KeySystemList_GetCursor(work->list);
            if (work->choice != KEY_MENU_BACK) {
                KeySystemTags_Set(work->tags, "KEM", KeySystemList_GetCursor(work->list));
            }
            (*state)++;
        }
        break;
    case KEY_MENU_STEP_END_SCENE:
        KeySystemSequence_Push(seq, KeySystem_SequenceEndScene);
        (*state)++;
        break;
    case KEY_MENU_STEP_DISPATCH:
        switch (work->choice) {
        case KEY_MENU_EXCHANGE:
            if (isWirelessEnabled()) {
                KeySystemSequence_Push(seq, KeySystemFlow_SequenceExchange);
            } else {
                KeySystemSequence_Push(seq, KeySystem_SequenceWirelessOff);
            }
            *state = KEY_MENU_STEP_START_SCENE;
            break;
        case KEY_MENU_SETTINGS:
            KeySystemSequence_Push(seq, KeySystemFlow_SequenceSettings);
            *state = KEY_MENU_STEP_START_SCENE;
            break;
        case KEY_MENU_BACK:
            (*state)++;
            break;
        }
        break;
    case KEY_MENU_STEP_END:
        KeySystemBG_StartFade(work->bg, KEY_SYSTEM_BG_FADE_0_TO_1, 30);
        KeySystemSequence_Pop(seq);
        break;
    }
}

static void KeySystemFlow_SequenceExchange(KeySystemSequence *seq, int *state, void *data) {
    KeySystemWork *work = data;
    s32 result;

    switch (*state) {
    case KEY_EXCHANGE_STEP_START_SCENE:
        KeySystem_CreateMessageWindow(work, HEAPID_KEY_SYSTEM);
        KeySystemSequence_Push(seq, KeySystemFlow_SequenceStartKeysHeldScene);
        (*state)++;
        break;
    case KEY_EXCHANGE_STEP_PRINT_PROMPT:
        KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData,
                                            KeySystem_Text_WouldLikeLaunchInfrared, KEY_SYSTEM_MESSAGE_STREAM);
        (*state)++;
        break;
    case KEY_EXCHANGE_STEP_WAIT_PROMPT:
        if (KeySystemMessageWindow_IsDone(work->messageWindow)) {
            KeySystem_CreateYesNoMenu(work, HEAPID_KEY_SYSTEM);
            (*state)++;
        }
        break;
    case KEY_EXCHANGE_STEP_WAIT_MENU_DRAW:
        if (KeySystemMenu_UpdatePrint(work->menu)) {
            GFL_BGSystemQueueScriptLoad(0);
            (*state)++;
        }
        break;
    case KEY_EXCHANGE_STEP_SELECT:
        result = KeySystemMenu_Update(work->menu);
        if (result == BMP_MENU_LIST_NULL) {
            break;
        }
        KeySystemSequence_Push(seq, KeySystem_SequenceEndScene);
        KeySystem_FreeMenu(work);
        switch (result) {
        case KEY_SYSTEM_YES_NO_YES:
            *state = KEY_EXCHANGE_STEP_START_CONNECT_SCENE;
            break;
        case KEY_SYSTEM_YES_NO_NUMBER:
        default:
            KeySystemMessageWindowGroup_Free(work->messageWindowGroup);
            work->messageWindowGroup = NULL;
            GFL_BGSystemClearScript(6);
            GFL_BGSystemQueueScriptLoad(6);
            GFL_BGSystemQueueScriptLoad(4);
            *state = KEY_EXCHANGE_STEP_END;
            break;
        }
        break;
    case KEY_EXCHANGE_STEP_START_RETRY_SCENE:
        KeySystemSequence_Push(seq, KeySystemFlow_SequenceStartKeysHeldScene);
        (*state)++;
        break;
    case KEY_EXCHANGE_STEP_PRINT_RETRY:
        KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData, KeySystem_Text_UnableFindNintendoDs,
                                            KEY_SYSTEM_MESSAGE_STREAM);
        *state = KEY_EXCHANGE_STEP_WAIT_PROMPT;
        break;
    case KEY_EXCHANGE_STEP_START_CONNECT_SCENE:
        work->choice = 0;
        work->noCancel = FALSE;
        KeySystemSequence_Push(seq, KeySystemFlow_SequenceStartConnectScene);
        GFL_NetSetIconScreen(TRUE, HEAPID_KEY_SYSTEM);
        KeySystemNet_SetMode(work->net, KEY_SYSTEM_NET_MODE_WIRELESS);
        GFL_SoundSEPlay(SEQ_SE_SW_KEYSYS_01);
        (*state)++;
        break;
    case KEY_EXCHANGE_STEP_CONNECT: {
        KeySystemNetCallback callback;

        MI_CpuFill8(&callback, 0, sizeof(KeySystemNetCallback));
        callback.arg = work;
        callback.func = KeySystemFlow_OnInfraredEnded;
        work->choice = 0;
        KeySystemNet_Request(work->net, KEY_SYSTEM_NET_REQUEST_CONNECT, &callback);
        (*state)++;
        break;
    }
    case KEY_EXCHANGE_STEP_WAIT_CONNECTION:
        if (work->choice) {
            CellActor *actor0 = KeySystemCellActor_GetActor(&work->cellActor, KEY_SYSTEM_ACTOR_IR_SIGNAL_LOWER);
            CellActor *actor1 = KeySystemCellActor_GetActor(&work->cellActor, KEY_SYSTEM_ACTOR_IR_SIGNAL_UPPER);
            CellActor *actor2 = KeySystemCellActor_GetActor(&work->cellActor, KEY_SYSTEM_ACTOR_CONSOLE_LOWER);
            CellActor *actor3 = KeySystemCellActor_GetActor(&work->cellActor, KEY_SYSTEM_ACTOR_CONSOLE_UPPER);

            CellActor_SetVisible(actor0, FALSE);
            CellActor_SetVisible(actor1, FALSE);
            CellActor_SetSequence(actor2, KEY_SYSTEM_ANIM_CONSOLE_LOWER_WIRELESS);
            CellActor_SetSequence(actor3, KEY_SYSTEM_ANIM_CONSOLE_UPPER_WIRELESS);
            KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData,
                                                KeySystem_Text_CommunicatingPleaseStandBy,
                                                KEY_SYSTEM_MESSAGE_PRINT_WAIT_ICON);
            GFL_SoundStop();
            GFL_SoundSEPlay(SEQ_SE_SYS_12);
            work->choice = 0;
        } else if (!work->noCancel && (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B)) {
            KeySystemNet_Request(work->net, KEY_SYSTEM_NET_REQUEST_CANCEL, NULL);
        }
        if (KeySystemNet_GetState(work->net) == KEY_SYSTEM_NET_STATE_CONNECTED) {
            work->isParent = GFL_NetIsParent();
            *state = KEY_EXCHANGE_STEP_SEND_SAVE_INFO;
        } else if (KeySystemNet_GetState(work->net) == KEY_SYSTEM_NET_STATE_IDLE) {
            GFL_SoundStop();
            *state = KEY_EXCHANGE_STEP_END_FAILED_SCENE;
        } else if (KeySystemNet_GetState(work->net) == KEY_SYSTEM_NET_STATE_CANCELING) {
            GFL_SoundStop();
            *state = KEY_EXCHANGE_STEP_WAIT_CANCEL;
        }
        break;
    case KEY_EXCHANGE_STEP_WAIT_CANCEL:
        if (KeySystemNet_GetState(work->net) == KEY_SYSTEM_NET_STATE_IDLE) {
            *state = KEY_EXCHANGE_STEP_END_CANCELED_SCENE;
        }
        break;
    case KEY_EXCHANGE_STEP_END_FAILED_SCENE:
        KeySystemSequence_Push(seq, KeySystem_SequenceEndScene);
        *state = KEY_EXCHANGE_STEP_START_RETRY_SCENE;
        break;
    case KEY_EXCHANGE_STEP_END_CANCELED_SCENE:
        KeySystemSequence_Push(seq, KeySystem_SequenceEndScene);
        *state = KEY_EXCHANGE_STEP_END;
        break;
    case KEY_EXCHANGE_STEP_SEND_SAVE_INFO: {
        KeySystemNetSend send;

        send.size = sizeof(KeySystemSaveInfo);
        send.data = &work->saveInfo;
        KeySystemNet_Request(work->net, KEY_SYSTEM_NET_REQUEST_SEND, &send);
        (*state)++;
        break;
    }
    case KEY_EXCHANGE_STEP_WAIT_SAVE_INFO:
        if (KeySystemNet_GetState(work->net) == KEY_SYSTEM_NET_STATE_CONNECTED) {
            work->choice = KeySystemNet_GetReceived(work->net, &work->partnerSaveInfo, sizeof(KeySystemSaveInfo));
            (*state)++;
        }
        break;
    case KEY_EXCHANGE_STEP_SEND_KEY_INFO: {
        KeySystemNetSend send;

        send.size = sizeof(KeySystemKeyState);
        send.data = &work->keys;
        KeySystemNet_Request(work->net, KEY_SYSTEM_NET_REQUEST_SEND, &send);
        (*state)++;
        break;
    }
    case KEY_EXCHANGE_STEP_WAIT_KEY_INFO:
        if (KeySystemNet_GetState(work->net) == KEY_SYSTEM_NET_STATE_CONNECTED) {
            work->choice = KeySystemNet_GetReceived(work->net, &work->partnerKeys, sizeof(KeySystemKeyState));
            (*state)++;
        }
        break;
    case KEY_EXCHANGE_STEP_END_CONNECT_SCENE:
        KeySystemSequence_Push(seq, KeySystem_SequenceEndScene);
        if (work->choice) {
            (*state)++;
        } else {
            *state = KEY_EXCHANGE_STEP_DISCONNECT;
        }
        break;
    case KEY_EXCHANGE_STEP_FIRST_EXCHANGE:
        if (work->isParent) {
            KeySystemSequence_Push(seq, KeySystemFlow_SequenceReceive);
        } else {
            KeySystemSequence_Push(seq, KeySystemFlow_SequenceSend);
        }
        (*state)++;
        break;
    case KEY_EXCHANGE_STEP_SECOND_EXCHANGE:
        if (!work->isParent) {
            KeySystemSequence_Push(seq, KeySystemFlow_SequenceReceive);
        } else {
            KeySystemSequence_Push(seq, KeySystemFlow_SequenceSend);
        }
        (*state)++;
        break;
    case KEY_EXCHANGE_STEP_DISCONNECT:
        KeySystemNet_Request(work->net, KEY_SYSTEM_NET_REQUEST_DISCONNECT, NULL);
        (*state)++;
        break;
    case KEY_EXCHANGE_STEP_WAIT_DISCONNECT:
        if (KeySystemNet_GetState(work->net) == KEY_SYSTEM_NET_STATE_IDLE) {
            (*state)++;
        }
        break;
    case KEY_EXCHANGE_STEP_SAVE_RECEIVED:
        if (KeySystemKeyState_CanExchange(&work->keys, &work->partnerKeys, TRUE)) {
            KeySystemKeyState_Receive(&work->keys, &work->partnerKeys);
            KeySystemKeyState_Save(&work->keys, work->keyInfo);
            KeySystemSequence_Push(seq, KeySystemFlow_SequenceSave);
        }
        *state = KEY_EXCHANGE_STEP_PRINT_DONE;
        break;
    case KEY_EXCHANGE_STEP_PRINT_DONE:
        KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData,
                                            KeySystem_Text_SendingReceivingKeysHas, KEY_SYSTEM_MESSAGE_STREAM_FAST);
        (*state)++;
        break;
    case KEY_EXCHANGE_STEP_WAIT_DONE:
        if (KeySystemMessageWindow_IsDone(work->messageWindow)) {
            (*state)++;
        }
        break;
    case KEY_EXCHANGE_STEP_END:
        KeySystemNet_SetMode(work->net, KEY_SYSTEM_NET_MODE_NONE);
        KeySystem_FreeMessageWindow(work);
        GFL_BGSystemQueueScriptLoad(0);
        KeySystemSequence_Pop(seq);
        break;
    }
}

static void KeySystemFlow_SequenceSettings(KeySystemSequence *seq, int *state, void *data) {
    KeySystemWork *work = data;

    switch (*state) {
    case KEY_SETTINGS_STEP_START_SCENE:
        KeySystemSequence_Push(seq, KeySystemFlow_SequenceStartSettingsScene);
        (*state)++;
        break;
    case KEY_SETTINGS_STEP_INPUT:
        KeySystemList_Update(work->list);
        if (KeySystemList_IsChanged(work->list) && KeySystemMessageWindow_IsDone(work->infoWindow)) {
            KeySystemMessageWindow_PrintMessage(
                work->infoWindow, work->messageData,
                KeySystemFlow_GetSettingsMessage(work->keyInfo, KeySystemList_GetCursor(work->list)),
                KEY_SYSTEM_MESSAGE_PRINT);
        }
        if (KeySystemList_IsDecided(work->list)) {
            work->choice = KeySystemList_GetCursor(work->list);
            if (work->choice != KEY_LIST_BACK) {
                KeySystemTags_Set(work->tags, "KLL", KeySystemList_GetCursor(work->list));
            }
            (*state)++;
        }
        break;
    case KEY_SETTINGS_STEP_END_SCENE:
        KeySystemSequence_Push(seq, KeySystem_SequenceEndScene);
        (*state)++;
        break;
    case KEY_SETTINGS_STEP_DISPATCH:
        switch (work->choice) {
        case KEY_LIST_DIFFICULTY:
            KeySystemSequence_Push(seq, KeySystemFlow_SequenceDifficulty);
            *state = KEY_SETTINGS_STEP_RESTART;
            break;
        case KEY_LIST_CITY:
            KeySystemSequence_Push(seq, KeySystemFlow_SequenceCity);
            *state = KEY_SETTINGS_STEP_RESTART;
            break;
        case KEY_LIST_CHAMBER:
            KeySystemSequence_Push(seq, KeySystemFlow_SequenceChamber);
            *state = KEY_SETTINGS_STEP_RESTART;
            break;
        case KEY_LIST_BACK:
            KeySystemSequence_Pop(seq);
            break;
        }
        break;
    case KEY_SETTINGS_STEP_RESTART:
        *state = KEY_SETTINGS_STEP_START_SCENE;
        break;
    }
}

static void KeySystemFlow_SequenceDifficulty(KeySystemSequence *seq, int *state, void *data) {
    KeySystemWork *work = data;

    switch (*state) {
    case KEY_DIFFICULTY_STEP_START_SCENE:
        KeySystemSequence_Push(seq, KeySystemFlow_SequenceStartDifficultyScene);
        (*state)++;
        break;
    case KEY_DIFFICULTY_STEP_INPUT:
        KeySystemKeySelect_Update(&work->keySelect);
        if (KeySystemKeySelect_IsDecided(&work->keySelect)) {
            if (KeySystemKeySelect_GetCursor(&work->keySelect) == KEY_DIFFICULTY_MENU_BACK) {
                *state = KEY_DIFFICULTY_STEP_END_SCENE;
            } else {
                *state = KEY_DIFFICULTY_STEP_SAVE;
            }
        } else if (KeySystemKeySelect_GetResult(&work->keySelect) == KEY_SELECT_LOCKED) {
            *state = KEY_DIFFICULTY_STEP_PRINT_BLOCKED;
        }
        break;
    case KEY_DIFFICULTY_STEP_SAVE:
        KeySystem_CreateMessageWindow(work, HEAPID_KEY_SYSTEM);
        KeySystemSequence_Push(seq, KeySystemFlow_SequenceSave);
        (*state)++;
        break;
    case KEY_DIFFICULTY_STEP_PRINT_INFO:
        KeySystemMessageWindow_PrintMessage(work->infoWindow, work->messageData,
                                            KeySystemFlow_GetDifficultyMessage(work->keyInfo),
                                            KEY_SYSTEM_MESSAGE_PRINT);
        (*state)++;
        break;
    case KEY_DIFFICULTY_STEP_WAIT_SAVE_MESSAGE:
        if (KeySystemMessageWindow_IsDone(work->messageWindow)) {
            (*state)++;
        }
        break;
    case KEY_DIFFICULTY_STEP_PRINT_CHANGED:
        KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData,
                                            GetGameDifficulty(work->keyInfo) + KeySystem_Text_DifficultySetEasyMode,
                                            KEY_SYSTEM_MESSAGE_STREAM);
        (*state)++;
        break;
    case KEY_DIFFICULTY_STEP_WAIT_CHANGED:
        if (KeySystemMessageWindow_IsDone(work->messageWindow)) {
            *state = KEY_DIFFICULTY_STEP_RESET_INPUT;
        }
        break;
    case KEY_DIFFICULTY_STEP_RESET_INPUT:
        KeySystem_FreeMessageWindow(work);
        GFL_BGSystemQueueScriptLoad(0);
        KeySystemKeySelect_Reset(&work->keySelect);
        *state = KEY_DIFFICULTY_STEP_INPUT;
        break;
    case KEY_DIFFICULTY_STEP_PRINT_BLOCKED:
        KeySystem_CreateMessageWindow(work, HEAPID_KEY_SYSTEM);
        switch (KeySystemKeySelect_GetIndex(&work->keySelect)) {
        case GAME_DIFFICULTY_EASY:
            KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData,
                                                KeySystem_Text_CannotSelectItemUntil, KEY_SYSTEM_MESSAGE_PRINT);
            break;
        case GAME_DIFFICULTY_CHALLENGE:
            KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData,
                                                KeySystem_Text_CannotSelectItemUntil_2, KEY_SYSTEM_MESSAGE_PRINT);
            break;
        }
        (*state)++;
        break;
    case KEY_DIFFICULTY_STEP_WAIT_BLOCKED:
        if (KeySystemMessageWindow_IsDone(work->messageWindow)) {
            GFL_BGSystemQueueScriptLoad(0);
            if (GCTX_HIDGetPressedKeys()) {
                *state = KEY_DIFFICULTY_STEP_RESET_INPUT;
            }
        }
        break;
    case KEY_DIFFICULTY_STEP_END_SCENE:
        KeySystemSequence_Push(seq, KeySystem_SequenceEndScene);
        (*state)++;
        break;
    case KEY_DIFFICULTY_STEP_END:
        KeySystemSequence_Pop(seq);
        break;
    }
}

static void KeySystemFlow_SequenceCity(KeySystemSequence *seq, int *state, void *data) {
    KeySystemWork *work = data;

    switch (*state) {
    case KEY_CITY_STEP_START_SCENE:
        KeySystemSequence_Push(seq, KeySystemFlow_SequenceStartCityScene);
        (*state)++;
        break;
    case KEY_CITY_STEP_INPUT:
        KeySystemKeySelect_Update(&work->keySelect);
        if (KeySystemKeySelect_IsDecided(&work->keySelect)) {
            if (KeySystemKeySelect_GetCursor(&work->keySelect) == KEY_CITY_MENU_BACK) {
                *state = KEY_CITY_STEP_END_SCENE;
            } else {
                *state = KEY_CITY_STEP_SAVE;
            }
        } else if (KeySystemKeySelect_GetResult(&work->keySelect) == KEY_SELECT_LOCKED ||
                   KeySystemKeySelect_GetResult(&work->keySelect) == KEY_SELECT_IN_AREA) {
            *state = KEY_CITY_STEP_PRINT_BLOCKED;
        }
        break;
    case KEY_CITY_STEP_SAVE:
        KeySystem_CreateMessageWindow(work, HEAPID_KEY_SYSTEM);
        KeySystemSequence_Push(seq, KeySystemFlow_SequenceSave);
        (*state)++;
        break;
    case KEY_CITY_STEP_PRINT_INFO:
        KeySystemMessageWindow_PrintMessage(work->infoWindow, work->messageData,
                                            KeySystemFlow_GetCityMessage(work->keyInfo), KEY_SYSTEM_MESSAGE_PRINT);
        (*state)++;
        break;
    case KEY_CITY_STEP_WAIT_SAVE_MESSAGE:
        if (KeySystemMessageWindow_IsDone(work->messageWindow)) {
            (*state)++;
        }
        break;
    case KEY_CITY_STEP_PRINT_CHANGED:
#ifdef BLACK2
        KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData,
                                            KeyInfo_GetCityKey(work->keyInfo) + KeySystem_Text_ChangedAreaBlackCity,
                                            KEY_SYSTEM_MESSAGE_STREAM);
#else
        KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData,
                                            (KeyInfo_GetCityKey(work->keyInfo) == KEY_CITY_MENU_DEFAULT ? 1 : 0) +
                                                KeySystem_Text_ChangedAreaBlackCity,
                                            KEY_SYSTEM_MESSAGE_STREAM);
#endif
        (*state)++;
        break;
    case KEY_CITY_STEP_WAIT_CHANGED:
        if (KeySystemMessageWindow_IsDone(work->messageWindow)) {
            *state = KEY_CITY_STEP_RESET_INPUT;
        }
        break;
    case KEY_CITY_STEP_RESET_INPUT:
        KeySystem_FreeMessageWindow(work);
        GFL_BGSystemQueueScriptLoad(0);
        KeySystemKeySelect_Reset(&work->keySelect);
        *state = KEY_CITY_STEP_INPUT;
        break;
    case KEY_CITY_STEP_PRINT_BLOCKED:
        KeySystem_CreateMessageWindow(work, HEAPID_KEY_SYSTEM);
        if (KeySystemKeySelect_GetResult(&work->keySelect) == KEY_SELECT_IN_AREA) {
            KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData,
                                                KeySystem_Text_CurrentlyAreaSettingsCannot, KEY_SYSTEM_MESSAGE_PRINT);
        } else if (KeySystemKeySelect_GetIndex(&work->keySelect) == KEY_CITY_MENU_OTHER) {
#ifdef BLACK2
            KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData,
                                                KeySystem_Text_CannotSelectItemUntil_3, KEY_SYSTEM_MESSAGE_PRINT);
#else
            KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData,
                                                KeySystem_Text_CannotSelectItemUntil_4, KEY_SYSTEM_MESSAGE_PRINT);
#endif
        }
        (*state)++;
        break;
    case KEY_CITY_STEP_WAIT_BLOCKED:
        if (KeySystemMessageWindow_IsDone(work->messageWindow)) {
            GFL_BGSystemQueueScriptLoad(0);
            if (GCTX_HIDGetPressedKeys()) {
                *state = KEY_CITY_STEP_RESET_INPUT;
            }
        }
        break;
    case KEY_CITY_STEP_END_SCENE:
        KeySystemSequence_Push(seq, KeySystem_SequenceEndScene);
        (*state)++;
        break;
    case KEY_CITY_STEP_END:
        KeySystemSequence_Pop(seq);
        break;
    }
}

static void KeySystemFlow_SequenceChamber(KeySystemSequence *seq, int *state, void *data) {
    KeySystemWork *work = data;

    switch (*state) {
    case KEY_CHAMBER_STEP_START_SCENE:
        KeySystemSequence_Push(seq, KeySystemFlow_SequenceStartChamberScene);
        (*state)++;
        break;
    case KEY_CHAMBER_STEP_INPUT:
        KeySystemKeySelect_Update(&work->keySelect);
        if (KeySystemKeySelect_IsDecided(&work->keySelect)) {
            if (KeySystemKeySelect_GetCursor(&work->keySelect) == KEY_CHAMBER_MENU_BACK) {
                *state = KEY_CHAMBER_STEP_END_SCENE;
            } else {
                *state = KEY_CHAMBER_STEP_SAVE;
            }
        } else if (KeySystemKeySelect_GetResult(&work->keySelect) == KEY_SELECT_LOCKED) {
            *state = KEY_CHAMBER_STEP_PRINT_BLOCKED;
        }
        break;
    case KEY_CHAMBER_STEP_SAVE:
        KeySystem_CreateMessageWindow(work, HEAPID_KEY_SYSTEM);
        KeySystemSequence_Push(seq, KeySystemFlow_SequenceSave);
        (*state)++;
        break;
    case KEY_CHAMBER_STEP_PRINT_INFO:
        KeySystemMessageWindow_PrintMessage(work->infoWindow, work->messageData,
                                            KeySystemFlow_GetChamberMessage(work->keyInfo), KEY_SYSTEM_MESSAGE_PRINT);
        (*state)++;
        break;
    case KEY_CHAMBER_STEP_WAIT_SAVE_MESSAGE:
        if (KeySystemMessageWindow_IsDone(work->messageWindow)) {
            (*state)++;
        }
        break;
    case KEY_CHAMBER_STEP_PRINT_CHANGED:
        KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData,
                                            KeyInfo_GetChamberKey(work->keyInfo) + KeySystem_Text_MysteryDoorNowLeads,
                                            KEY_SYSTEM_MESSAGE_STREAM);
        (*state)++;
        break;
    case KEY_CHAMBER_STEP_WAIT_CHANGED:
        if (KeySystemMessageWindow_IsDone(work->messageWindow)) {
            *state = KEY_CHAMBER_STEP_RESET_INPUT;
        }
        break;
    case KEY_CHAMBER_STEP_RESET_INPUT:
        KeySystem_FreeMessageWindow(work);
        GFL_BGSystemQueueScriptLoad(0);
        KeySystemKeySelect_Reset(&work->keySelect);
        *state = KEY_CHAMBER_STEP_INPUT;
        break;
    case KEY_CHAMBER_STEP_PRINT_BLOCKED:
        KeySystem_CreateMessageWindow(work, HEAPID_KEY_SYSTEM);
        switch (KeySystemKeySelect_GetIndex(&work->keySelect)) {
        case KEY_INFO_CHAMBER_IRON:
            KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData,
                                                KeySystem_Text_CannotSelectItemUntil_5, KEY_SYSTEM_MESSAGE_PRINT);
            break;
        case KEY_INFO_CHAMBER_ICEBERG:
            KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData,
                                                KeySystem_Text_CannotSelectItemUntil_6, KEY_SYSTEM_MESSAGE_PRINT);
            break;
        }
        (*state)++;
        break;
    case KEY_CHAMBER_STEP_WAIT_BLOCKED:
        if (KeySystemMessageWindow_IsDone(work->messageWindow)) {
            GFL_BGSystemQueueScriptLoad(0);
            if (GCTX_HIDGetPressedKeys()) {
                *state = KEY_CHAMBER_STEP_RESET_INPUT;
            }
        }
        break;
    case KEY_CHAMBER_STEP_END_SCENE:
        KeySystemSequence_Push(seq, KeySystem_SequenceEndScene);
        (*state)++;
        break;
    case KEY_CHAMBER_STEP_END:
        KeySystemSequence_Pop(seq);
        break;
    }
}

static void KeySystemFlow_SequenceReceive(KeySystemSequence *seq, int *state, void *data) {
    KeySystemWork *work = data;

    switch (*state) {
    case KEY_RECEIVE_STEP_CHECK_KEYS:
        if (KeySystemKeyState_CanExchange(&work->keys, &work->partnerKeys, TRUE)) {
            *state = KEY_RECEIVE_STEP_START_SCENE;
        } else {
            *state = KEY_RECEIVE_STEP_PRINT_NONE;
        }
        break;
    case KEY_RECEIVE_STEP_PRINT_NONE:
        KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData, KeySystem_Text_ThereNoKeysCan_2,
                                            KEY_SYSTEM_MESSAGE_STREAM_FAST);
        (*state)++;
        break;
    case KEY_RECEIVE_STEP_WAIT_NONE:
        if (KeySystemMessageWindow_IsDone(work->messageWindow)) {
            *state = KEY_RECEIVE_STEP_END;
        }
        break;
    case KEY_RECEIVE_STEP_START_SCENE:
        KeySystemSequence_Push(seq, KeySystemFlow_SequenceStartKeyAnimScene);
        work->timer = 0;
        work->choice = 0;
        (*state)++;
        break;
    case KEY_RECEIVE_STEP_SYNC:
        KeySystemNet_Request(work->net, KEY_SYSTEM_NET_REQUEST_SYNC, NULL);
        (*state)++;
        break;
    case KEY_RECEIVE_STEP_WAIT_SYNC:
        if (KeySystemNet_GetState(work->net) == KEY_SYSTEM_NET_STATE_CONNECTED) {
            (*state)++;
        }
        break;
    case KEY_RECEIVE_STEP_FIND_KEY:
        // The key that is looked at
        while (TRUE) {
            if (work->choice >= KEY_SYSTEM_KEY_COUNT) {
                *state = KEY_RECEIVE_STEP_END_SCENE;
                return;
            }
            if (KeySystemFlow_FormatKeyMessage(work, work->choice, TRUE)) {
                KeySystemKeyAnim_Start(&work->keyAnim, work->choice, work->messageData,
                                       sReceivedKeyNameMsgs[VERSION_INDEX][work->choice], work->stringBuf, FALSE);
                KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData,
                                                    KeySystem_Text_ReceivingKeyS, KEY_SYSTEM_MESSAGE_STREAM_FAST);
                (*state)++;
                return;
            }
            work->choice++;
        }
    case KEY_RECEIVE_STEP_WAIT_ANIMATION:
        if (KeySystemKeyAnim_Update(&work->keyAnim)) {
            work->timer = 0;
            work->choice++;
            *state = KEY_RECEIVE_STEP_SYNC;
        }
        break;
    case KEY_RECEIVE_STEP_END_SCENE:
        KeySystemSequence_Push(seq, KeySystem_SequenceEndScene);
        (*state)++;
        break;
    case KEY_RECEIVE_STEP_END:
        KeySystemSequence_Pop(seq);
        break;
    }
}

static void KeySystemFlow_SequenceSend(KeySystemSequence *seq, int *state, void *data) {
    KeySystemWork *work = data;

    switch (*state) {
    case KEY_SEND_STEP_CHECK_KEYS:
        if (KeySystemKeyState_CanExchange(&work->keys, &work->partnerKeys, FALSE)) {
            *state = KEY_SEND_STEP_START_SCENE;
        } else {
            *state = KEY_SEND_STEP_PRINT_NONE;
        }
        break;
    case KEY_SEND_STEP_PRINT_NONE:
        KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData, KeySystem_Text_ThereNoKeysCan,
                                            KEY_SYSTEM_MESSAGE_STREAM_FAST);
        (*state)++;
        break;
    case KEY_SEND_STEP_WAIT_NONE:
        if (KeySystemMessageWindow_IsDone(work->messageWindow)) {
            *state = KEY_SEND_STEP_END;
        }
        break;
    case KEY_SEND_STEP_START_SCENE:
        KeySystemSequence_Push(seq, KeySystemFlow_SequenceStartSendScene);
        work->timer = 0;
        work->choice = 0;
        (*state)++;
        break;
    case KEY_SEND_STEP_WAIT_PRINT:
        if (KeySystemMessageWindow_IsDone(work->messageWindow)) {
            work->timer = 0;
            (*state)++;
        }
        break;
    case KEY_SEND_STEP_SYNC:
        KeySystemNet_Request(work->net, KEY_SYSTEM_NET_REQUEST_SYNC, NULL);
        (*state)++;
        break;
    case KEY_SEND_STEP_WAIT_SYNC:
        if (KeySystemNet_GetState(work->net) == KEY_SYSTEM_NET_STATE_CONNECTED) {
            (*state)++;
        }
        break;
    case KEY_SEND_STEP_FIND_KEY:
        while (TRUE) {
            if (work->choice >= KEY_SYSTEM_KEY_COUNT) {
                *state = KEY_SEND_STEP_END_SCENE;
                return;
            }
            if (KeySystemFlow_FormatKeyMessage(work, work->choice, FALSE)) {
                KeySystemMessageWindow_PrintString(work->messageWindow, work->stringBuf,
                                                   KEY_SYSTEM_MESSAGE_STREAM_FAST);
                (*state)++;
                return;
            }
            work->choice++;
        }
    case KEY_SEND_STEP_WAIT_KEY_MESSAGE:
        if (KeySystemMessageWindow_IsDone(work->messageWindow)) {
            work->timer = 0;
            work->choice++;
            *state = KEY_SEND_STEP_SYNC;
        }
        break;
    case KEY_SEND_STEP_END_SCENE:
        KeySystemSequence_Push(seq, KeySystem_SequenceEndScene);
        (*state)++;
        break;
    case KEY_SEND_STEP_END:
        KeySystemSequence_Pop(seq);
        break;
    }
}

static void KeySystemFlow_SequenceSave(KeySystemSequence *seq, int *state, void *data) {
    KeySystemWork *work = data;
    u32 mode;

    switch (*state) {
    case KEY_SAVE_STEP_PRINT_WAIT:
        KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData, KeySystem_Text_SavingDontTurnOff,
                                            KEY_SYSTEM_MESSAGE_PRINT_WAIT_ICON);
        (*state)++;
        break;
    case KEY_SAVE_STEP_WAIT_PRINT:
        if (KeySystemMessageWindow_IsDone(work->messageWindow)) {
            GFL_BGSystemQueueScriptLoad(0);
            if (SaveControl_IsDataAlreadyPresent(GameData_GetSaveControl(work->param->gameData))) {
                GameData_StartSave(work->param->gameData);
            } else {
                SaveOutside_StartSave(work->ov331Work);
            }
            work->timer = 0;
            (*state)++;
        }
        break;
    case KEY_SAVE_STEP_WAIT_WRITE:
        work->timer++;
        if (SaveControl_IsDataAlreadyPresent(GameData_GetSaveControl(work->param->gameData))) {
            if (GameData_UpdateSave(work->param->gameData) == SAVE_RESULT_OK) {
                (*state)++;
            }
        } else if (SaveOutside_Save(work->ov331Work)) {
            (*state)++;
        }
        break;
    case KEY_SAVE_STEP_PLAY_SOUND:
        GFL_SoundSEPlay(SEQ_SE_SAVE);
        *state = KEY_SAVE_STEP_NEXT_FRAME;
        break;
    case KEY_SAVE_STEP_NEXT_FRAME:
        *state = KEY_SAVE_STEP_WAIT_DELAY;
        break;
    case KEY_SAVE_STEP_WAIT_DELAY:
        if (work->timer++ > 60) {
            mode = KEY_SYSTEM_MESSAGE_STREAM;
            if (GFL_NetIsInitialized()) {
                mode = KEY_SYSTEM_MESSAGE_STREAM_FAST;
            }
            work->timer = 0;
            KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData,
                                                KeySystem_Text_WritingSavedGameFile, mode);
            (*state)++;
        }
        break;
    case KEY_SAVE_STEP_WAIT_DONE:
        if (KeySystemMessageWindow_IsDone(work->messageWindow) && !GFL_SoundPlayerIsActiveAny()) {
            (*state)++;
        }
        break;
    case KEY_SAVE_STEP_END:
        KeySystemSequence_Pop(seq);
        break;
    }
}

static void KeySystemFlow_SequenceStartMenuScene(KeySystemSequence *seq, int *state, void *data) {
    KeySystemWork *work = data;

    switch (*state) {
    case UNOVA_SCENE_START_STEP_START:
        KeySystemScene_Start(work->scene, &sMenuSceneFuncs, HEAPID_KEY_SYSTEM);
        (*state)++;
        break;
    case UNOVA_SCENE_START_STEP_WAIT:
        if (KeySystemScene_IsIdle(work->scene)) {
            (*state)++;
        }
        break;
    case UNOVA_SCENE_START_STEP_END:
        KeySystemSequence_Pop(seq);
        break;
    }
}

static void KeySystemFlow_SequenceStartConnectScene(KeySystemSequence *seq, int *state, void *data) {
    KeySystemWork *work = data;

    switch (*state) {
    case UNOVA_SCENE_START_STEP_START:
        KeySystemScene_Start(work->scene, &sConnectSceneFuncs, HEAPID_KEY_SYSTEM);
        (*state)++;
        break;
    case UNOVA_SCENE_START_STEP_WAIT:
        if (KeySystemScene_IsIdle(work->scene)) {
            (*state)++;
        }
        break;
    case UNOVA_SCENE_START_STEP_END:
        KeySystemSequence_Pop(seq);
        break;
    }
}

static void KeySystemFlow_SequenceStartSettingsScene(KeySystemSequence *seq, int *state, void *data) {
    KeySystemWork *work = data;

    switch (*state) {
    case UNOVA_SCENE_START_STEP_START:
        KeySystemScene_Start(work->scene, &sSettingsSceneFuncs, HEAPID_KEY_SYSTEM);
        (*state)++;
        break;
    case UNOVA_SCENE_START_STEP_WAIT:
        if (KeySystemScene_IsIdle(work->scene)) {
            (*state)++;
        }
        break;
    case UNOVA_SCENE_START_STEP_END:
        KeySystemSequence_Pop(seq);
        break;
    }
}

static void KeySystemFlow_SequenceStartDifficultyScene(KeySystemSequence *seq, int *state, void *data) {
    KeySystemWork *work = data;

    switch (*state) {
    case UNOVA_SCENE_START_STEP_START:
        KeySystemScene_Start(work->scene, &sDifficultySceneFuncs, HEAPID_KEY_SYSTEM);
        (*state)++;
        break;
    case UNOVA_SCENE_START_STEP_WAIT:
        if (KeySystemScene_IsIdle(work->scene)) {
            (*state)++;
        }
        break;
    case UNOVA_SCENE_START_STEP_END:
        KeySystemSequence_Pop(seq);
        break;
    }
}

static void KeySystemFlow_SequenceStartCityScene(KeySystemSequence *seq, int *state, void *data) {
    KeySystemWork *work = data;

    switch (*state) {
    case UNOVA_SCENE_START_STEP_START:
        KeySystemScene_Start(work->scene, &sCitySceneFuncs, HEAPID_KEY_SYSTEM);
        (*state)++;
        break;
    case UNOVA_SCENE_START_STEP_WAIT:
        if (KeySystemScene_IsIdle(work->scene)) {
            (*state)++;
        }
        break;
    case UNOVA_SCENE_START_STEP_END:
        KeySystemSequence_Pop(seq);
        break;
    }
}

static void KeySystemFlow_SequenceStartKeyAnimScene(KeySystemSequence *seq, int *state, void *data) {
    KeySystemWork *work = data;

    switch (*state) {
    case UNOVA_SCENE_START_STEP_START:
        KeySystemScene_Start(work->scene, &sKeyAnimSceneFuncs, HEAPID_KEY_SYSTEM);
        (*state)++;
        break;
    case UNOVA_SCENE_START_STEP_WAIT:
        if (KeySystemScene_IsIdle(work->scene)) {
            (*state)++;
        }
        break;
    case UNOVA_SCENE_START_STEP_END:
        KeySystemSequence_Pop(seq);
        break;
    }
}

static void KeySystemFlow_SequenceStartSendScene(KeySystemSequence *seq, int *state, void *data) {
    KeySystemWork *work = data;

    switch (*state) {
    case UNOVA_SCENE_START_STEP_START:
        KeySystemScene_Start(work->scene, &sSendSceneFuncs, HEAPID_KEY_SYSTEM);
        (*state)++;
        break;
    case UNOVA_SCENE_START_STEP_WAIT:
        if (KeySystemScene_IsIdle(work->scene)) {
            (*state)++;
        }
        break;
    case UNOVA_SCENE_START_STEP_END:
        KeySystemSequence_Pop(seq);
        break;
    }
}

static void KeySystemFlow_SequenceStartKeysHeldScene(KeySystemSequence *seq, int *state, void *data) {
    KeySystemWork *work = data;

    switch (*state) {
    case UNOVA_SCENE_START_STEP_START:
        KeySystemScene_Start(work->scene, &sKeysHeldSceneFuncs, HEAPID_KEY_SYSTEM);
        (*state)++;
        break;
    case UNOVA_SCENE_START_STEP_WAIT:
        if (KeySystemScene_IsIdle(work->scene)) {
            (*state)++;
        }
        break;
    case UNOVA_SCENE_START_STEP_END:
        KeySystemSequence_Pop(seq);
        break;
    }
}

static void KeySystemFlow_SequenceStartChamberScene(KeySystemSequence *seq, int *state, void *data) {
    KeySystemWork *work = data;

    switch (*state) {
    case UNOVA_SCENE_START_STEP_START:
        KeySystemScene_Start(work->scene, &sChamberSceneFuncs, HEAPID_KEY_SYSTEM);
        (*state)++;
        break;
    case UNOVA_SCENE_START_STEP_WAIT:
        if (KeySystemScene_IsIdle(work->scene)) {
            (*state)++;
        }
        break;
    case UNOVA_SCENE_START_STEP_END:
        KeySystemSequence_Pop(seq);
        break;
    }
}

void KeySystemFlow_MenuSceneInit(void *data, HeapID heapId) {
    KeySystemWork *work = data;
    KeySystemListSetup setup;
    u32 i;

    KeySystemMessageWindow_PrintMessage(work->titleWindow, work->messageData, KeySystem_Text_KeySystem,
                                        KEY_SYSTEM_MESSAGE_PRINT);
    MI_CpuFill8(&setup, 0, sizeof(KeySystemListSetup));
    setup.bg = 1;
    setup.unk04 = 14;
    setup.frameChar = 10;
    setup.palette = 1;
    setup.messageData = work->messageData;
    setup.font = work->font;
    setup.count = 3;
    if (KeySystemTags_Has(work->tags, "KEM")) {
        setup.cursor = KeySystemTags_Get(work->tags, "KEM");
        KeySystemTags_Remove(work->tags, "KEM");
    } else {
        setup.cursor = 0;
    }
    for (i = 0; i < setup.count; i++) {
        setup.items[i].width = 26;
        setup.items[i].height = 2;
        setup.items[i].x = 3;
        setup.items[i].y = (setup.items[i].height + 3) * i + 5;
    }
    setup.items[0].messageId = KeySystem_Text_SendReceiveKeys;
    setup.items[1].messageId = KeySystem_Text_KeySystemSettings;
    setup.items[2].messageId = KeySystem_Text_Back;
    work->list = KeySystemList_Create(&setup, heapId);
    KeySystem_CreateInfoWindow(work, heapId);
    KeySystemMessageWindow_PrintMessage(work->infoWindow, work->messageData, setup.cursor + 18,
                                        KEY_SYSTEM_MESSAGE_PRINT);
}

BOOL KeySystemFlow_MenuSceneMain(void *data) {
    KeySystemWork *work = data;
    BOOL titleDone = KeySystemMessageWindow_IsDone(work->titleWindow);
    BOOL infoDone = KeySystemMessageWindow_IsDone(work->infoWindow);
    BOOL listDone = KeySystemList_IsPrinted(work->list);

    if (titleDone && infoDone && listDone) {
        GFL_BGSystemQueueScriptLoad(0);
        GFL_BGSystemQueueScriptLoad(1);
        GFL_BGSystemQueueScriptLoad(4);
        return TRUE;
    }
    return FALSE;
}

void KeySystemFlow_MenuSceneExit(void *data) {
    KeySystemWork *work = data;

    KeySystem_FreeInfoWindow(work);
    KeySystemList_Free(work->list);
    work->list = NULL;
    GFL_BGSystemQueueScriptLoad(0);
    GFL_BGSystemQueueScriptLoad(1);
}

void KeySystemFlow_ConnectSceneInit(void *data, HeapID heapId) {
    KeySystemWork *work = data;

    KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData,
                                        KeySystem_Text_LaunchingInfraredCommunicationsDs,
                                        KEY_SYSTEM_MESSAGE_PRINT_WAIT_ICON);
    KeySystemCellActor_Create(&work->cellActor, KEY_SYSTEM_ACTOR_IR_SIGNAL_LOWER, heapId);
    KeySystemCellActor_Create(&work->cellActor, KEY_SYSTEM_ACTOR_IR_SIGNAL_UPPER, heapId);
    KeySystemCellActor_Create(&work->cellActor, KEY_SYSTEM_ACTOR_CONSOLE_LOWER, heapId);
    KeySystemCellActor_Create(&work->cellActor, KEY_SYSTEM_ACTOR_CONSOLE_UPPER, heapId);
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_PLANEMASK_OBJ, GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3, 16,
                       6);
    GX_SetVisibleWnd(GX_WNDMASK_W0);
    G2_SetWnd0Position(224, 0, 0, 32);
    G2_SetWnd0InsidePlane(GX_PLANEMASK_ALL, FALSE);
    G2_SetWndOutsidePlane(GX_PLANEMASK_ALL, TRUE);
}

BOOL KeySystemFlow_ConnectSceneMain(void *data) {
    KeySystemWork *work = data;

    if (KeySystemMessageWindow_IsDone(work->messageWindow)) {
        GFL_BGSystemQueueScriptLoad(0);
        return TRUE;
    }
    return FALSE;
}

void KeySystemFlow_ConnectSceneExit(void *data) {
    KeySystemWork *work = data;

    if (work->messageWindowGroup != NULL) {
        GFL_BGSystemClearScript(6);
        KeySystemMessageWindowGroup_Free(work->messageWindowGroup);
        work->messageWindowGroup = NULL;
    }
    G2_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    KeySystemCellActor_Delete(&work->cellActor, KEY_SYSTEM_ACTOR_CONSOLE_UPPER);
    KeySystemCellActor_Delete(&work->cellActor, KEY_SYSTEM_ACTOR_CONSOLE_LOWER);
    KeySystemCellActor_Delete(&work->cellActor, KEY_SYSTEM_ACTOR_IR_SIGNAL_UPPER);
    KeySystemCellActor_Delete(&work->cellActor, KEY_SYSTEM_ACTOR_IR_SIGNAL_LOWER);
    KeySystemMessageWindow_StopWaitIcon(work->messageWindow);
    GFL_BGSystemQueueScriptLoad(4);
    GFL_BGSystemQueueScriptLoad(6);
}

void KeySystemFlow_SettingsSceneInit(void *data, HeapID heapId) {
    KeySystemWork *work = data;
    KeySystemListSetup setup;
    u32 i;

    MI_CpuFill8(&setup, 0, sizeof(KeySystemListSetup));
    setup.bg = 1;
    setup.unk04 = 14;
    setup.frameChar = 10;
    setup.palette = 1;
    setup.messageData = work->messageData;
    setup.font = work->font;
    setup.count = 4;
    if (KeySystemTags_Has(work->tags, "KLL")) {
        setup.cursor = KeySystemTags_Get(work->tags, "KLL");
        KeySystemTags_Remove(work->tags, "KLL");
    } else {
        setup.cursor = 0;
    }
    for (i = 0; i < setup.count; i++) {
        setup.items[i].width = 26;
        setup.items[i].height = 2;
        setup.items[i].x = 3;
        setup.items[i].y = (setup.items[i].height + 3) * i + 5;
    }
    setup.items[0].messageId = KeySystem_Text_SetDifficulty;
    setup.items[1].messageId = KeySystem_Text_ChangeCity;
    setup.items[2].messageId = KeySystem_Text_MysteryDoor;
    setup.items[3].messageId = KeySystem_Text_Back;
    work->list = KeySystemList_Create(&setup, heapId);
    KeySystem_CreateInfoWindow(work, heapId);
    KeySystemMessageWindow_PrintMessage(work->infoWindow, work->messageData,
                                        KeySystemFlow_GetSettingsMessage(work->keyInfo, setup.cursor),
                                        KEY_SYSTEM_MESSAGE_PRINT);
}

BOOL KeySystemFlow_SettingsSceneMain(void *data) {
    KeySystemWork *work = data;
    BOOL infoDone = KeySystemMessageWindow_IsDone(work->infoWindow);
    BOOL listDone = KeySystemList_IsPrinted(work->list);

    if (infoDone && listDone) {
        GFL_BGSystemQueueScriptLoad(0);
        GFL_BGSystemQueueScriptLoad(1);
        GFL_BGSystemQueueScriptLoad(4);
        return TRUE;
    }
    return FALSE;
}

void KeySystemFlow_SettingsSceneExit(void *data) {
    KeySystemWork *work = data;

    KeySystemList_Free(work->list);
    work->list = NULL;
    KeySystem_FreeInfoWindow(work);
    GFL_BGSystemQueueScriptLoad(0);
    GFL_BGSystemQueueScriptLoad(1);
}

void KeySystemFlow_DifficultySceneInit(void *data, HeapID heapId) {
    KeySystemWork *work = data;

    KeySystem_CreateInfoWindow(work, heapId);
    KeySystemMessageWindow_PrintMessage(work->infoWindow, work->messageData,
                                        KeySystemFlow_GetDifficultyMessage(work->keyInfo), KEY_SYSTEM_MESSAGE_PRINT);
    KeySystemKeySelect_Init(&work->keySelect, KEY_LIST_DIFFICULTY, &work->cellActor, &work->list, work->messageData,
                            work->font, work->keyInfo, work->param->gameData, heapId);
}

BOOL KeySystemFlow_DifficultySceneMain(void *data) {
    KeySystemWork *work = data;
    BOOL infoDone = KeySystemMessageWindow_IsDone(work->infoWindow);
    BOOL listDone = KeySystemKeySelect_IsPrinted(&work->keySelect);

    if (infoDone && listDone) {
        GFL_BGSystemQueueScriptLoad(1);
        GFL_BGSystemQueueScriptLoad(4);
        return TRUE;
    }
    return FALSE;
}

void KeySystemFlow_DifficultySceneExit(void *data) {
    KeySystemWork *work = data;

    KeySystemKeySelect_Free(&work->keySelect);
    KeySystem_FreeInfoWindow(work);
    GFL_BGSystemQueueScriptLoad(0);
    GFL_BGSystemQueueScriptLoad(1);
}

void KeySystemFlow_CitySceneInit(void *data, HeapID heapId) {
    KeySystemWork *work = data;

    KeySystem_CreateInfoWindow(work, heapId);
    KeySystemMessageWindow_PrintMessage(work->infoWindow, work->messageData,
                                        KeySystemFlow_GetCityMessage(work->keyInfo), KEY_SYSTEM_MESSAGE_PRINT);
    KeySystemKeySelect_Init(&work->keySelect, KEY_LIST_CITY, &work->cellActor, &work->list, work->messageData,
                            work->font, work->keyInfo, work->param->gameData, heapId);
}

BOOL KeySystemFlow_CitySceneMain(void *data) {
    KeySystemWork *work = data;
    BOOL infoDone = KeySystemMessageWindow_IsDone(work->infoWindow);
    BOOL listDone = KeySystemKeySelect_IsPrinted(&work->keySelect);

    if (infoDone && listDone) {
        GFL_BGSystemQueueScriptLoad(1);
        GFL_BGSystemQueueScriptLoad(4);
        return TRUE;
    }
    return FALSE;
}

void KeySystemFlow_CitySceneExit(void *data) {
    KeySystemWork *work = data;

    KeySystemKeySelect_Free(&work->keySelect);
    KeySystem_FreeInfoWindow(work);
    GFL_BGSystemQueueScriptLoad(0);
    GFL_BGSystemQueueScriptLoad(1);
}

void KeySystemFlow_KeyAnimSceneInit(void *data, HeapID heapId) {
    KeySystemWork *work = data;

    KeySystemKeyAnim_Init(&work->keyAnim, &work->cellActor, work->messageWindow, work->font, heapId);
}

BOOL KeySystemFlow_KeyAnimSceneMain(void *data) {
    return TRUE;
}

void KeySystemFlow_KeyAnimSceneExit(void *data) {
    KeySystemWork *work = data;

    KeySystemKeyAnim_Free(&work->keyAnim);
}

void KeySystemFlow_SendSceneInit(void *data, HeapID heapId) {
    KeySystemWork *work = data;
    u32 count = 0;
    int i;

    for (i = 0; i < KEY_SYSTEM_KEY_COUNT; i++) {
        if (work->keys.unlocked[i]) {
            // BUG: The fifth key's name goes past the table, into sKeysHeldTemplates' title
            sSendTemplates[1 + count++].messageId = sSendKeyNameMsgs[VERSION_INDEX][i];
        }
    }
    if (count + 1 > NELEMS(sSendTemplates)) {
        count = NELEMS(sSendTemplates) - 1;
    }
    work->messageWindowGroup =
        KeySystemMessageWindowGroup_Create(sSendTemplates, count + 1, 0, 14, work->font, work->messageData, heapId);
    KeySystemBG_LoadScreen(work->bg, 2, KEY_SYSTEM_SCREEN_KEYS_SENT);
    KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData, KeySystem_Text_SendingKeyS,
                                        KEY_SYSTEM_MESSAGE_STREAM_FAST);
}

BOOL KeySystemFlow_SendSceneMain(void *data) {
    KeySystemWork *work = data;

    if (KeySystemMessageWindowGroup_IsDone(work->messageWindowGroup)) {
        GFL_BGSystemQueueScriptLoad(0);
        GFL_BGSystemQueueScriptLoad(2);
        return TRUE;
    }
    return FALSE;
}

void KeySystemFlow_SendSceneExit(void *data) {
    KeySystemWork *work = data;

    KeySystemMessageWindowGroup_Free(work->messageWindowGroup);
    work->messageWindowGroup = NULL;
    if (work->messageWindow != NULL) {
        KeySystemMessageWindow_DrawFrame(work->messageWindow, 1, 15);
        KeySystemMessageWindow_StopWaitIcon(work->messageWindow);
    }
    KeySystemBG_LoadScreen(work->bg, 2, KEY_SYSTEM_SCREEN_COMMON);
    GFL_BGSystemQueueScriptLoad(0);
    GFL_BGSystemQueueScriptLoad(2);
}

void KeySystemFlow_KeysHeldSceneInit(void *data, HeapID heapId) {
    KeySystemWork *work = data;
    u32 count = 0;
    int i;

    KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData, KeySystem_Text_Empty,
                                        KEY_SYSTEM_MESSAGE_PRINT);
    if (work->messageWindowGroup == NULL) {
        for (i = 0; i < KEY_SYSTEM_KEY_COUNT; i++) {
            if (work->keys.unlocked[i]) {
                sKeysHeldTemplates[1 + count++].messageId = sHeldKeyNameMsgs[VERSION_INDEX][i];
            }
        }
        work->messageWindowGroup = KeySystemMessageWindowGroup_Create(sKeysHeldTemplates, count + 1, 4, 14, work->font,
                                                                      work->messageData, heapId);
    }
    KeySystemBG_LoadScreen(work->bg, 6, KEY_SYSTEM_SCREEN_KEYS_HELD);
}

BOOL KeySystemFlow_KeysHeldSceneMain(void *data) {
    KeySystemWork *work = data;
    BOOL groupDone = KeySystemMessageWindowGroup_IsDone(work->messageWindowGroup);
    BOOL messageDone = KeySystemMessageWindow_IsDone(work->messageWindow);

    if (groupDone && messageDone) {
        GFL_BGSystemQueueScriptLoad(0);
        GFL_BGSystemQueueScriptLoad(4);
        GFL_BGSystemQueueScriptLoad(6);
        return TRUE;
    }
    return FALSE;
}

void KeySystemFlow_KeysHeldSceneExit(void *data) {
    GFL_BGSystemQueueScriptLoad(0);
}

void KeySystemFlow_ChamberSceneInit(void *data, HeapID heapId) {
    KeySystemWork *work = data;

    KeySystem_CreateInfoWindow(work, heapId);
    KeySystemMessageWindow_PrintMessage(work->infoWindow, work->messageData,
                                        KeySystemFlow_GetChamberMessage(work->keyInfo), KEY_SYSTEM_MESSAGE_PRINT);
    KeySystemKeySelect_Init(&work->keySelect, KEY_LIST_CHAMBER, &work->cellActor, &work->list, work->messageData,
                            work->font, work->keyInfo, work->param->gameData, heapId);
}

BOOL KeySystemFlow_ChamberSceneMain(void *data) {
    KeySystemWork *work = data;
    BOOL infoDone = KeySystemMessageWindow_IsDone(work->infoWindow);
    BOOL listDone = KeySystemKeySelect_IsPrinted(&work->keySelect);

    if (infoDone && listDone) {
        GFL_BGSystemQueueScriptLoad(1);
        GFL_BGSystemQueueScriptLoad(4);
        return TRUE;
    }
    return FALSE;
}

void KeySystemFlow_ChamberSceneExit(void *data) {
    KeySystemWork *work = data;

    KeySystemKeySelect_Free(&work->keySelect);
    KeySystem_FreeInfoWindow(work);
    GFL_BGSystemQueueScriptLoad(0);
    GFL_BGSystemQueueScriptLoad(1);
}
