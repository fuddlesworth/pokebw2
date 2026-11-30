// The ROM names this file data_convert_flow.c.
#include "types.h"
#include "app/multiboot_parent/multiboot_parent_data_convert_system.h"
#include "app/name_input/name_input_setup.h"
#include "app/unova_link/unova_link.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/save/save_backup_system.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "system/game/game_data.h"
#include "system/game/game_dsi.h"
#include "system/game/game_event_work.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_outside.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_bmp_menu_list.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_key_info.h"
#include "system/ui/ui_word_set.h"
#include "text/system/key_system.h"
#include "wifi/login/login.h"

// Phases of DataConvert_SequenceMenu.
enum {
    MEMORY_MENU_STEP_START_SCENE = 0,
    MEMORY_MENU_STEP_INPUT = 1,
    MEMORY_MENU_STEP_END_SCENE = 2,
    MEMORY_MENU_STEP_DISPATCH = 3,
    MEMORY_MENU_STEP_END = 4,
};

// Phases of DataConvert_SequenceWireless.
enum {
    MEMORY_WIRELESS_STEP_CHECK_WIRELESS = 0,
    MEMORY_WIRELESS_STEP_PRINT_PROMPT = 1,
    MEMORY_WIRELESS_STEP_WAIT_PROMPT = 2,
    MEMORY_WIRELESS_STEP_WAIT_MENU_DRAW = 3,
    MEMORY_WIRELESS_STEP_SELECT = 4,
    MEMORY_WIRELESS_STEP_START_LINK_SCENE = 5,
    MEMORY_WIRELESS_STEP_DISTRIBUTE = 6,
    MEMORY_WIRELESS_STEP_WAIT_DISTRIBUTION = 7,
    MEMORY_WIRELESS_STEP_END_DISTRIBUTION = 8,
    MEMORY_WIRELESS_STEP_CONNECT = 9,
    MEMORY_WIRELESS_STEP_WAIT_CONNECTION = 10,
    MEMORY_WIRELESS_STEP_READ_RESULT = 11,
    MEMORY_WIRELESS_STEP_CHECK_LINKED_PLAYER = 12,
    MEMORY_WIRELESS_STEP_PRINT_REPLACE_PROMPT = 13,
    MEMORY_WIRELESS_STEP_CREATE_REPLACE_MENU = 14,
    MEMORY_WIRELESS_STEP_SELECT_REPLACE = 15,
    MEMORY_WIRELESS_STEP_MERGE = 16,
    MEMORY_WIRELESS_STEP_SAVE = 17,
    MEMORY_WIRELESS_STEP_PRINT_RESULT = 18,
    MEMORY_WIRELESS_STEP_PRINT_CANCELED = 19,
    MEMORY_WIRELESS_STEP_WAIT_RESULT = 20,
    MEMORY_WIRELESS_STEP_WAIT_ERROR = 21,
    MEMORY_WIRELESS_STEP_END_SCENE = 22,
    MEMORY_WIRELESS_STEP_END = 23,
};

// Phases of DataConvert_SequenceWifi.
enum {
    MEMORY_WIFI_STEP_FADE_OUT = 0,
    MEMORY_WIFI_STEP_NEXT_FRAME = 1,
    MEMORY_WIFI_STEP_LOGIN = 2,
    MEMORY_WIFI_STEP_START_SCENE_AFTER_LOGIN = 3,
    MEMORY_WIFI_STEP_FADE_IN = 4,
    MEMORY_WIFI_STEP_CHECK_LOGIN = 5,
    MEMORY_WIFI_STEP_PRINT_STATUS_WAIT = 6,
    MEMORY_WIFI_STEP_WAIT_BEFORE_STATUS = 7,
    MEMORY_WIFI_STEP_QUERY_STATUS = 8,
    MEMORY_WIFI_STEP_WAIT_STATUS = 9,
    MEMORY_WIFI_STEP_PRINT_ID_PROMPT = 10,
    MEMORY_WIFI_STEP_WAIT_ID_PROMPT = 11,
    MEMORY_WIFI_STEP_FADE_OUT_FOR_ID = 12,
    MEMORY_WIFI_STEP_END_SCENE_FOR_ID = 13,
    MEMORY_WIFI_STEP_ENTER_ID = 14,
    MEMORY_WIFI_STEP_START_WIFI_SCENE = 15,
    MEMORY_WIFI_STEP_FADE_IN_AFTER_ID = 16,
    MEMORY_WIFI_STEP_CHECK_ID = 17,
    MEMORY_WIFI_STEP_DOWNLOAD_SAVE = 18,
    MEMORY_WIFI_STEP_WAIT_DOWNLOAD = 19,
    MEMORY_WIFI_STEP_CONVERT_SAVE = 20,
    MEMORY_WIFI_STEP_CHECK_LINKED_PLAYER = 21,
    MEMORY_WIFI_STEP_PRINT_REPLACE_PROMPT = 22,
    MEMORY_WIFI_STEP_CREATE_REPLACE_MENU = 23,
    MEMORY_WIFI_STEP_SELECT_REPLACE = 24,
    MEMORY_WIFI_STEP_MERGE = 25,
    MEMORY_WIFI_STEP_SAVE = 26,
    MEMORY_WIFI_STEP_PRINT_RESULT = 27,
    MEMORY_WIFI_STEP_PRINT_INVALID_ID = 28,
    MEMORY_WIFI_STEP_WAIT_RETRY_MESSAGE = 29,
    MEMORY_WIFI_STEP_PRINT_CANCELED = 30,
    MEMORY_WIFI_STEP_PRINT_WRONG_GAME = 31,
    MEMORY_WIFI_STEP_PRINT_NEEDS_GAME_SYNC = 32,
    MEMORY_WIFI_STEP_WAIT_FINAL_MESSAGE = 33,
    MEMORY_WIFI_STEP_FADE_OUT_FOR_LOGOUT = 34,
    MEMORY_WIFI_STEP_END_SCENE_FOR_LOGOUT = 35,
    MEMORY_WIFI_STEP_LOGOUT = 36,
    MEMORY_WIFI_STEP_START_MENU_SCENE = 37,
    MEMORY_WIFI_STEP_FADE_IN_MENU = 38,
    MEMORY_WIFI_STEP_WAIT_BEFORE_END = 39,
    MEMORY_WIFI_STEP_END = 40,
    MEMORY_WIFI_STEP_PRINT_SERVICE_ENDED = 41,
    MEMORY_WIFI_STEP_WAIT_SERVICE_MESSAGE = 42,
};

// Phases of DataConvert_SequenceSave.
enum {
    MEMORY_SAVE_STEP_PRINT_WAIT = 0,
    MEMORY_SAVE_STEP_WAIT_PRINT = 1,
    MEMORY_SAVE_STEP_START_WRITE = 2,
    MEMORY_SAVE_STEP_PLAY_SOUND = 3,
    MEMORY_SAVE_STEP_NEXT_FRAME = 4,
    MEMORY_SAVE_STEP_PRINT_DONE = 5,
    MEMORY_SAVE_STEP_WAIT_DONE = 6,
    MEMORY_SAVE_STEP_END = 7,
};

// Phases of DataConvert_SequenceSaveOther.
enum {
    MEMORY_SAVE_LINK_STEP_START = 0,
    MEMORY_SAVE_LINK_STEP_WAIT_WRITE = 1,
    MEMORY_SAVE_LINK_STEP_WAIT_DELAY = 2,
    MEMORY_SAVE_LINK_STEP_END = 3,
};

// Phases of DataConvert_SequenceSaveGame.
enum {
    MEMORY_SAVE_GAME_STEP_START = 0,
    MEMORY_SAVE_GAME_STEP_WAIT_WRITE = 1,
    MEMORY_SAVE_GAME_STEP_NEXT_FRAME = 2,
    MEMORY_SAVE_GAME_STEP_END = 3,
};

// Phases of DataConvert_SequenceSaveBoth.
enum {
    MEMORY_SAVE_BOTH_STEP_SAVE_GAME = 0,
    MEMORY_SAVE_BOTH_STEP_SAVE_LINK = 1,
    MEMORY_SAVE_BOTH_STEP_END = 2,
};

// Phases of DataConvert_SequenceMemoryList.
enum {
    MEMORY_LIST_STEP_START_SCENE = 0,
    MEMORY_LIST_STEP_INPUT = 1,
    MEMORY_LIST_STEP_END_SCENE = 2,
    MEMORY_LIST_STEP_DISPATCH = 3,
    MEMORY_LIST_STEP_END = 4,
};

// Phases of DataConvert_SequenceMemoryInfo.
enum {
    MEMORY_INFO_STEP_START_SCENE = 0,
    MEMORY_INFO_STEP_PRINT = 1,
    MEMORY_INFO_STEP_WAIT_PRINT = 2,
    MEMORY_INFO_STEP_END_SCENE = 3,
    MEMORY_INFO_STEP_END = 4,
};

// Phases of DataConvert_SequenceWifiLogin.
enum {
    MEMORY_LOGIN_STEP_START = 0,
    MEMORY_LOGIN_STEP_NEXT_FRAME = 1,
    MEMORY_LOGIN_STEP_RESTORE_GRAPHICS = 2,
    MEMORY_LOGIN_STEP_END = 3,
};

// Phases of DataConvert_SequenceWifiLogout.
enum {
    MEMORY_LOGOUT_STEP_START = 0,
    MEMORY_LOGOUT_STEP_NEXT_FRAME = 1,
    MEMORY_LOGOUT_STEP_RESTORE_GRAPHICS = 2,
    MEMORY_LOGOUT_STEP_END = 3,
};

// Phases of DataConvert_SequenceEnterId.
enum {
    MEMORY_ENTER_ID_STEP_START = 0,
    MEMORY_ENTER_ID_STEP_NEXT_FRAME = 1,
    MEMORY_ENTER_ID_STEP_READ_RESULT = 2,
    MEMORY_ENTER_ID_STEP_END = 3,
};

// Memory Link: receiving a Black or White save over DS Wireless Communications, where the other system runs the
// download play program, or by its Game Sync ID over Nintendo Wi-Fi Connection, and the list of the memories it
// unlocks. Named after the ROM's assertion string

// The Memory Link menu
enum {
    LINK_MENU_WIRELESS,
    LINK_MENU_WIFI,
    LINK_MENU_MEMORIES,
    LINK_MENU_BACK,
};

#define MEMORY_COUNT 8
// What the list of memories returns for its last item
#define MEMORY_LIST_BACK 0xff
// The characters of a Game Sync ID, which each give 5 bits
#define GAME_SYNC_ID_LENGTH 10
// A Black or White save as Game Sync downloads it: a header, and then the save
#define WB_SAVE_HEADER_SIZE 0x80
#define WB_SAVE_SIZE (WB_SAVE_HEADER_SIZE + 0x80000)

static void DataConvert_SequenceWireless(KeySystemSequence *seq, int *state, void *work);
static void DataConvert_SequenceWifi(KeySystemSequence *seq, int *state, void *work);
static void DataConvert_SequenceSave(KeySystemSequence *seq, int *state, void *work);
static void DataConvert_SequenceSaveOther(KeySystemSequence *seq, int *state, void *work);
static void DataConvert_SequenceSaveGame(KeySystemSequence *seq, int *state, void *work);
static void DataConvert_SequenceSaveBoth(KeySystemSequence *seq, int *state, void *work);
static void DataConvert_SequenceMemoryList(KeySystemSequence *seq, int *state, void *work);
static void DataConvert_SequenceMemoryInfo(KeySystemSequence *seq, int *state, void *work);
static void DataConvert_SequenceStartMenuScene(KeySystemSequence *seq, int *state, void *work);
static void DataConvert_SequenceStartLinkScene(KeySystemSequence *seq, int *state, void *work);
static void DataConvert_SequenceStartWifiScene(KeySystemSequence *seq, int *state, void *work);
static void DataConvert_SequenceStartMemoryListScene(KeySystemSequence *seq, int *state, void *work);
static void DataConvert_SequenceStartMessageScene(KeySystemSequence *seq, int *state, void *work);
static void DataConvert_SequenceWifiLogin(KeySystemSequence *seq, int *state, void *work);
static void DataConvert_SequenceWifiLogout(KeySystemSequence *seq, int *state, void *work);
static void DataConvert_SequenceEnterId(KeySystemSequence *seq, int *state, void *work);
static void DataConvert_MenuSceneInit(void *work, HeapID heapId);
static BOOL DataConvert_MenuSceneMain(void *work);
static void DataConvert_MenuSceneExit(void *work);
static void DataConvert_LinkSceneInit(void *work, HeapID heapId);
static BOOL DataConvert_LinkSceneMain(void *work);
static void DataConvert_LinkSceneExit(void *work);
static void DataConvert_WifiSceneInit(void *work, HeapID heapId);
static BOOL DataConvert_WifiSceneMain(void *work);
static void DataConvert_WifiSceneExit(void *work);
static void DataConvert_MemoryListSceneInit(void *work, HeapID heapId);
static BOOL DataConvert_MemoryListSceneMain(void *work);
static void DataConvert_MemoryListSceneExit(void *work);
static void DataConvert_MessageSceneInit(void *work, HeapID heapId);
static BOOL DataConvert_MessageSceneMain(void *work);
static void DataConvert_MessageSceneExit(void *work);
static void DataConvert_OnNetError(void *work);
static BOOL DataConvert_NeedsGameSave(KeySystemWork *work);
static BOOL DataConvert_IsMemoryOpen(KeySystemWork *work, u32 memory);
static BOOL DataConvert_HasMemories(KeySystemWork *work);
static BOOL DataConvert_IsMemorySeen(KeySystemWork *work, u32 memory);

static const KeySystemSceneFuncs sDataConvertWifiSceneFuncs = {
    DataConvert_WifiSceneInit,
    DataConvert_WifiSceneMain,
    DataConvert_WifiSceneExit,
    NULL,
};

static const KeySystemSceneFuncs sDataConvertMenuSceneFuncs = {
    DataConvert_MenuSceneInit,
    DataConvert_MenuSceneMain,
    DataConvert_MenuSceneExit,
    NULL,
};

static const KeySystemSceneFuncs sDataConvertLinkSceneFuncs = {
    DataConvert_LinkSceneInit,
    DataConvert_LinkSceneMain,
    DataConvert_LinkSceneExit,
    NULL,
};

static const KeySystemSceneFuncs sDataConvertMessageSceneFuncs = {
    DataConvert_MessageSceneInit,
    DataConvert_MessageSceneMain,
    DataConvert_MessageSceneExit,
    NULL,
};

static const KeySystemSceneFuncs sDataConvertMemoryListSceneFuncs = {
    DataConvert_MemoryListSceneInit,
    DataConvert_MemoryListSceneMain,
    DataConvert_MemoryListSceneExit,
    NULL,
};

// A Game Sync ID's characters: the letters without I and O, and the digits from 2
static const u16 sIdChars[32] = {
    'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'J', 'K', 'L', 'M', 'N', 'P', 'Q', 'R',
    'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z', '2', '3', '4', '5', '6', '7', '8', '9',
};

void DataConvert_Init(KeySystemWork *work, HeapID heapId) {
}

void DataConvert_SequenceMenu(KeySystemSequence *seq, int *state, void *data) {
    KeySystemWork *work = data;
    u32 item;

    switch (*state) {
    case MEMORY_MENU_STEP_START_SCENE:
        KeySystemSequence_Push(seq, DataConvert_SequenceStartMenuScene);
        (*state)++;
        break;
    case MEMORY_MENU_STEP_INPUT:
        KeySystemList_Update(work->list);
        if (KeySystemList_IsChanged(work->list) && KeySystemMessageWindow_IsDone(work->infoWindow)) {
            item = KeySystemList_GetCursor(work->list);
            // Without the memory list, the third item is BACK
            if (!DataConvert_HasMemories(work) && item == LINK_MENU_MEMORIES) {
                item = LINK_MENU_BACK;
            }
            KeySystemMessageWindow_PrintMessage(work->infoWindow, work->messageData, item + 80,
                                                KEY_SYSTEM_MESSAGE_PRINT);
        }
        if (KeySystemList_IsDecided(work->list)) {
            work->choice = KeySystemList_GetCursor(work->list);
            if (DataConvert_HasMemories(work)) {
                if (work->choice < LINK_MENU_BACK) {
                    KeySystemTags_Set(work->tags, "DNM", KeySystemList_GetCursor(work->list));
                }
            } else if (work->choice < LINK_MENU_MEMORIES) {
                KeySystemTags_Set(work->tags, "DNM", KeySystemList_GetCursor(work->list));
            }
            (*state)++;
        }
        break;
    case MEMORY_MENU_STEP_END_SCENE:
        KeySystemSequence_Push(seq, KeySystem_SequenceEndScene);
        (*state)++;
        break;
    case MEMORY_MENU_STEP_DISPATCH:
        if (DataConvert_HasMemories(work)) {
            switch (work->choice) {
            case LINK_MENU_WIRELESS:
                KeySystemSequence_Push(seq, DataConvert_SequenceWireless);
                *state = MEMORY_MENU_STEP_START_SCENE;
                break;
            case LINK_MENU_WIFI:
                KeySystemSequence_Push(seq, DataConvert_SequenceWifi);
                *state = MEMORY_MENU_STEP_START_SCENE;
                break;
            case LINK_MENU_MEMORIES:
                KeySystemSequence_Push(seq, DataConvert_SequenceMemoryList);
                *state = MEMORY_MENU_STEP_START_SCENE;
                break;
            case LINK_MENU_BACK:
                (*state)++;
                break;
            }
        } else {
            switch (work->choice) {
            case LINK_MENU_WIRELESS:
                KeySystemSequence_Push(seq, DataConvert_SequenceWireless);
                *state = MEMORY_MENU_STEP_START_SCENE;
                break;
            case LINK_MENU_WIFI:
                KeySystemSequence_Push(seq, DataConvert_SequenceWifi);
                *state = MEMORY_MENU_STEP_START_SCENE;
                break;
            case LINK_MENU_MEMORIES:
                (*state)++;
                break;
            }
        }
        break;
    case MEMORY_MENU_STEP_END:
        KeySystemBG_StartFade(work->bg, KEY_SYSTEM_BG_FADE_0_TO_2, 30);
        KeySystemSequence_Pop(seq);
        break;
    }
}

static void DataConvert_SequenceWireless(KeySystemSequence *seq, int *state, void *data) {
    KeySystemWork *work = data;
    s32 result;
    BOOL hasSave;
    StringBuf *str;

    switch (*state) {
    case MEMORY_WIRELESS_STEP_CHECK_WIRELESS:
        if (isWirelessEnabled()) {
            *state = MEMORY_WIRELESS_STEP_PRINT_PROMPT;
        } else {
            KeySystemSequence_Push(seq, KeySystem_SequenceWirelessOff);
            *state = MEMORY_WIRELESS_STEP_END;
        }
        break;
    case MEMORY_WIRELESS_STEP_PRINT_PROMPT:
        KeySystem_CreateMessageWindow(work, HEAPID_KEY_SYSTEM);
        GFL_BGSystemQueueScriptLoad(0);
        KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData,
                                            KeySystem_Text_LaunchDsWirelessCommunications, KEY_SYSTEM_MESSAGE_STREAM);
        (*state)++;
        break;
    case MEMORY_WIRELESS_STEP_WAIT_PROMPT:
        if (KeySystemMessageWindow_IsDone(work->messageWindow)) {
            KeySystem_CreateYesNoMenu(work, HEAPID_KEY_SYSTEM);
            (*state)++;
        }
        break;
    case MEMORY_WIRELESS_STEP_WAIT_MENU_DRAW:
        if (KeySystemMenu_UpdatePrint(work->menu)) {
            GFL_BGSystemQueueScriptLoad(0);
            (*state)++;
        }
        break;
    case MEMORY_WIRELESS_STEP_SELECT:
        result = KeySystemMenu_Update(work->menu);
        if (result == BMP_MENU_LIST_NULL) {
            break;
        }
        KeySystem_FreeMenu(work);
        KeySystem_FreeMessageWindow(work);
        switch (result) {
        case KEY_SYSTEM_YES_NO_YES:
            (*state)++;
            break;
        case KEY_SYSTEM_YES_NO_NUMBER:
        default:
            *state = MEMORY_WIRELESS_STEP_END;
            break;
        }
        break;
    case MEMORY_WIRELESS_STEP_START_LINK_SCENE:
        KeySystemNet_SetMode(work->net, KEY_SYSTEM_NET_MODE_OV181);
        work->wbData = NULL;
        hasSave = SaveControl_IsDataAlreadyPresent(GameData_GetSaveControl(work->param->gameData));
        if (work->messageStrs[0] != NULL) {
            GFL_StringBufFree(work->messageStrs[0]);
            work->messageStrs[0] = NULL;
        }
        if (work->messageStrs[1] != NULL) {
            GFL_StringBufFree(work->messageStrs[1]);
            work->messageStrs[1] = NULL;
        }
        work->messageStrs[0] = GFL_StringBufCreate(128, HEAPID_KEY_SYSTEM);
#ifdef BLACK2
        work->messageStrs[1] =
            GFL_MessageDataLoadStringBufferNew(work->messageData, KeySystem_Text_PokemonBlackVersion2);
#else
        work->messageStrs[1] =
            GFL_MessageDataLoadStringBufferNew(work->messageData, KeySystem_Text_PokemonWhiteVersion2);
#endif
        if (hasSave) {
            WordSetNumber(work->wordSet, 0, getTrainerID(GetGameDataPlayerInfo(work->param->gameData)), 5, 2, TRUE);
            str = GFL_MessageDataLoadStringBufferNew(work->messageData, KeySystem_Text_MemoryLinkId);
        } else {
            str = GFL_MessageDataLoadStringBufferNew(work->messageData, KeySystem_Text_MemoryLink_3);
        }
        GFL_WordSetFormatStringBuffer(work->wordSet, work->messageStrs[0], str);
        GFL_StringBufFree(str);
        KeySystemSequence_Push(seq, DataConvert_SequenceStartLinkScene);
        (*state)++;
        break;
    case MEMORY_WIRELESS_STEP_DISTRIBUTE: {
        KeySystemNetOv181Start start = { NULL, NULL, KEY_NET_DISTRIBUTION_RESULT_UNSET };

        start.text = work->messageStrs[0];
        start.title = work->messageStrs[1];
        KeySystemNet_Request(work->net, KEY_SYSTEM_NET_REQUEST_OV181_START, &start);
        (*state)++;
        break;
    }
    case MEMORY_WIRELESS_STEP_WAIT_DISTRIBUTION:
        if (KeySystemNet_GetState(work->net) == KEY_SYSTEM_NET_STATE_IDLE) {
            if (KeySystemNet_GetRequest(work->net)->ov181.result == KEY_NET_DISTRIBUTION_RESULT_COMPLETED) {
                *state = MEMORY_WIRELESS_STEP_CONNECT;
            } else {
                *state = MEMORY_WIRELESS_STEP_END_DISTRIBUTION;
            }
        }
        break;
    case MEMORY_WIRELESS_STEP_END_DISTRIBUTION:
        *state = MEMORY_WIRELESS_STEP_END_SCENE;
        break;
    case MEMORY_WIRELESS_STEP_CONNECT:
        KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData,
                                            KeySystem_Text_ActivatingMemoryLinkPlease,
                                            KEY_SYSTEM_MESSAGE_PRINT_WAIT_ICON);
        {
            KeySystemNetOv181End end = { FALSE, 0, NULL };

            KeySystemNet_Request(work->net, KEY_SYSTEM_NET_REQUEST_OV181_END, &end);
        }
        (*state)++;
        break;
    case MEMORY_WIRELESS_STEP_WAIT_CONNECTION:
        if (KeySystemNet_GetState(work->net) == KEY_SYSTEM_NET_STATE_IDLE) {
            (*state)++;
        }
        break;
    case MEMORY_WIRELESS_STEP_READ_RESULT: {
        KeySystemNetRequest *request = KeySystemNet_GetRequest(work->net);

        switch (request->ov181End.result) {
        case MB_DATACONV_RESULT_OK:
            work->wbData = request->ov181End.data;
            *state = MEMORY_WIRELESS_STEP_CHECK_LINKED_PLAYER;
            break;
        case MB_DATACONV_RESULT_TIMEOUT:
            KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData,
                                                KeySystem_Text_UnableConnectOtherDs, KEY_SYSTEM_MESSAGE_STREAM);
            *state = MEMORY_WIRELESS_STEP_WAIT_ERROR;
            break;
        case MB_DATACONV_RESULT_CHILD_ERROR_2:
            KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData,
                                                KeySystem_Text_ErrorReadingSaveFile, KEY_SYSTEM_MESSAGE_STREAM);
            *state = MEMORY_WIRELESS_STEP_WAIT_ERROR;
            break;
        case MB_DATACONV_RESULT_CHILD_ERROR_1:
        case MB_DATACONV_RESULT_CHILD_ERROR_3:
        default:
            KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData,
                                                KeySystem_Text_GameInsertedNotCompatible, KEY_SYSTEM_MESSAGE_STREAM);
            *state = MEMORY_WIRELESS_STEP_WAIT_ERROR;
            break;
        }
        break;
    }
    case MEMORY_WIRELESS_STEP_CHECK_LINKED_PLAYER:
        if (MemoryLinkSave_CanMerge(work->memoryLink, work->wbData, GameData_GetSaveControl(work->param->gameData))) {
            *state = MEMORY_WIRELESS_STEP_MERGE;
        } else {
            *state = MEMORY_WIRELESS_STEP_PRINT_REPLACE_PROMPT;
        }
        break;
    case MEMORY_WIRELESS_STEP_PRINT_REPLACE_PROMPT:
        KeySystemMessageWindow_Free(work->messageWindow);
        work->messageWindow = KeySystemMessageWindow_Create(0, 2, 4, 28, 12, 14, work->font, HEAPID_KEY_SYSTEM);
        KeySystemMessageWindow_SetColor(work->messageWindow, PRINT_COLOR(1, 2, 15));
        KeySystemMessageWindow_DrawFrame(work->messageWindow, 1, 15);
        GFL_BGSystemQueueScriptLoad(0);
        KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData, KeySystem_Text_SavedGameFileTrying,
                                            KEY_SYSTEM_MESSAGE_STREAM);
        *state = MEMORY_WIRELESS_STEP_CREATE_REPLACE_MENU;
        break;
    case MEMORY_WIRELESS_STEP_CREATE_REPLACE_MENU:
        if (KeySystemMessageWindow_IsDone(work->messageWindow)) {
            KeySystemMenuSetup setup;

            MI_CpuFill8(&setup, 0, sizeof(KeySystemMenuSetup));
            setup.messageData = work->messageData;
            setup.font = work->font;
            setup.printQueue = work->printQueue;
            setup.bg = 0;
            setup.palette = 14;
            setup.framePalette = 15;
            setup.frameChar = 1;
            setup.messageIds[KEY_SYSTEM_YES_NO_YES] = KeySystem_Text_Yes;
            setup.messageIds[KEY_SYSTEM_YES_NO_NUMBER] = KeySystem_Text_No;
            setup.count = KEY_SYSTEM_YES_NO_COUNT;
            setup.cancelable = TRUE;
            setup.cancelValue = KEY_SYSTEM_YES_NO_NUMBER;
            setup.cursor = 0;
            work->menu = KeySystemMenu_CreateAt(&setup, 21, 19, 10, 4, HEAPID_KEY_SYSTEM);
            GFL_BGSystemQueueScriptLoad(0);
            (*state)++;
        }
        break;
    case MEMORY_WIRELESS_STEP_SELECT_REPLACE:
        result = KeySystemMenu_Update(work->menu);
        if (result == BMP_MENU_LIST_NULL) {
            break;
        }
        KeySystemMenu_Free(work->menu);
        work->menu = NULL;
        switch (result) {
        case KEY_SYSTEM_YES_NO_YES:
            (*state)++;
            break;
        case KEY_SYSTEM_YES_NO_NUMBER:
        default:
            *state = MEMORY_WIRELESS_STEP_PRINT_CANCELED;
            break;
        }
        break;
    case MEMORY_WIRELESS_STEP_MERGE:
        work->transferResult =
            MemoryLinkSave_Merge(work->memoryLink, work->wbData, GameData_GetSaveControl(work->param->gameData));
        (*state)++;
        break;
    case MEMORY_WIRELESS_STEP_SAVE:
        KeySystemSequence_Push(seq, DataConvert_SequenceSave);
        (*state)++;
        break;
    case MEMORY_WIRELESS_STEP_PRINT_RESULT:
        if (work->transferResult) {
            KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData,
                                                KeySystem_Text_MemoryLinkSuccessfulSomething,
                                                KEY_SYSTEM_MESSAGE_STREAM_FAST);
        } else {
            KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData,
                                                KeySystem_Text_MemoryLinkSuccessful, KEY_SYSTEM_MESSAGE_STREAM_FAST);
        }
        *state = MEMORY_WIRELESS_STEP_WAIT_RESULT;
        break;
    case MEMORY_WIRELESS_STEP_PRINT_CANCELED:
        KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData,
                                            KeySystem_Text_MemoryLinkCanceledMemory, KEY_SYSTEM_MESSAGE_STREAM_FAST);
        *state = MEMORY_WIRELESS_STEP_WAIT_RESULT;
        break;
    case MEMORY_WIRELESS_STEP_WAIT_RESULT:
        if (KeySystemMessageWindow_IsDone(work->messageWindow)) {
            *state = MEMORY_WIRELESS_STEP_END_SCENE;
        }
        break;
    case MEMORY_WIRELESS_STEP_WAIT_ERROR:
        if (KeySystemMessageWindow_IsDone(work->messageWindow)) {
            *state = MEMORY_WIRELESS_STEP_END_SCENE;
        }
        break;
    case MEMORY_WIRELESS_STEP_END_SCENE:
        KeySystemSequence_Push(seq, KeySystem_SequenceEndScene);
        KeySystemNet_SetMode(work->net, KEY_SYSTEM_NET_MODE_NONE);
        (*state)++;
        break;
    case MEMORY_WIRELESS_STEP_END:
        KeySystemSequence_Pop(seq);
        break;
    }
}

static void DataConvert_SequenceWifi(KeySystemSequence *seq, int *state, void *data) {
    KeySystemWork *work = data;
    s32 result;
    u64 value;
    const u16 *chars;

    switch (*state) {
    case MEMORY_WIFI_STEP_FADE_OUT:
        KeySystemSequence_Push(seq, KeySystem_SequenceFadeOut);
        (*state)++;
        break;
    case MEMORY_WIFI_STEP_NEXT_FRAME:
        (*state)++;
        break;
    case MEMORY_WIFI_STEP_LOGIN:
        KeySystemSequence_Push(seq, DataConvert_SequenceWifiLogin);
        (*state)++;
        break;
    case MEMORY_WIFI_STEP_START_SCENE_AFTER_LOGIN:
        if (work->loggedIn) {
            work->transferResult = FALSE;
            KeySystemNet_SetBuffer(work->net, work->loginBuffer);
            KeySystemNet_SetMode(work->net, KEY_SYSTEM_NET_MODE_WIFI);
            KeySystemSequence_Push(seq, DataConvert_SequenceStartWifiScene);
        } else {
            KeySystemSequence_Push(seq, DataConvert_SequenceStartMenuScene);
        }
        (*state)++;
        break;
    case MEMORY_WIFI_STEP_FADE_IN:
        KeySystemSequence_Push(seq, KeySystem_SequenceFadeIn);
        (*state)++;
        break;
    case MEMORY_WIFI_STEP_CHECK_LOGIN:
        if (work->loggedIn) {
            *state = MEMORY_WIFI_STEP_PRINT_ID_PROMPT;
        } else {
            *state = MEMORY_WIFI_STEP_END;
        }
        break;
    // Nothing goes to states 6 to 9
    case MEMORY_WIFI_STEP_PRINT_STATUS_WAIT:
        KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData,
                                            KeySystem_Text_CommunicatingPleaseStandBy_2,
                                            KEY_SYSTEM_MESSAGE_PRINT_WAIT_ICON);
        (*state)++;
        break;
    case MEMORY_WIFI_STEP_WAIT_BEFORE_STATUS:
        (*state)++;
        break;
    case MEMORY_WIFI_STEP_QUERY_STATUS: {
        KeySystemNetWifiGet get = { 0, KEY_NET_WIFI_RESULT_UNSET };

        KeySystemNet_Request(work->net, KEY_SYSTEM_NET_REQUEST_WIFI_GET, &get);
        (*state)++;
        break;
    }
    case MEMORY_WIFI_STEP_WAIT_STATUS:
        if (KeySystemNet_GetState(work->net) == KEY_SYSTEM_NET_STATE_IDLE) {
            KeySystemNetRequest *request = KeySystemNet_GetRequest(work->net);

            switch (request->wifiGet.result) {
            case KEY_NET_WIFI_RESULT_HTTP_ERROR:
            case KEY_NET_WIFI_RESULT_SERVER_ERROR:
                GFL_NetErrorShowScreen();
                *state = MEMORY_WIFI_STEP_END;
                break;
            default:
                if (request->wifiGet.playStatus == 4) {
                    *state = MEMORY_WIFI_STEP_PRINT_SERVICE_ENDED;
                } else {
                    (*state)++;
                }
                break;
            }
        }
        break;
    case MEMORY_WIFI_STEP_PRINT_ID_PROMPT:
        KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData, KeySystem_Text_PleaseEnterGameSync,
                                            KEY_SYSTEM_MESSAGE_STREAM);
        (*state)++;
        break;
    case MEMORY_WIFI_STEP_WAIT_ID_PROMPT:
        if (KeySystemMessageWindow_IsDone(work->messageWindow)) {
            KeySystemNet_SetNoErrorCheck(work->net, TRUE);
            (*state)++;
        }
        break;
    case MEMORY_WIFI_STEP_FADE_OUT_FOR_ID:
        KeySystemSequence_Push(seq, KeySystem_SequenceFadeOut);
        (*state)++;
        break;
    case MEMORY_WIFI_STEP_END_SCENE_FOR_ID:
        KeySystemSequence_Push(seq, KeySystem_SequenceEndScene);
        (*state)++;
        break;
    case MEMORY_WIFI_STEP_ENTER_ID:
        KeySystemSequence_Push(seq, DataConvert_SequenceEnterId);
        (*state)++;
        break;
    case MEMORY_WIFI_STEP_START_WIFI_SCENE:
        KeySystemSequence_Push(seq, DataConvert_SequenceStartWifiScene);
        (*state)++;
        break;
    case MEMORY_WIFI_STEP_FADE_IN_AFTER_ID:
        KeySystemSequence_Push(seq, KeySystem_SequenceFadeIn);
        (*state)++;
        break;
    case MEMORY_WIFI_STEP_CHECK_ID:
        KeySystemNet_SetNoErrorCheck(work->net, FALSE);
        if (work->enteredCode == NULL) {
            *state = MEMORY_WIFI_STEP_PRINT_CANCELED;
            break;
        }
        work->wbSave = GFL_HeapAllocate(HEAPID_USER, WB_SAVE_SIZE, TRUE, "data_convert_flow.c", 849);
        *state = MEMORY_WIFI_STEP_DOWNLOAD_SAVE;
        break;
    case MEMORY_WIFI_STEP_DOWNLOAD_SAVE:
        KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData, KeySystem_Text_LinkingSavedGameFile,
                                            KEY_SYSTEM_MESSAGE_PRINT_WAIT_ICON);
        {
            KeySystemNetWifiPost post = { 0, KEY_NET_WIFI_RESULT_UNSET, NULL, 0 };
            u64 id = 0;
            int i;
            int j;

            chars = GFL_StringBufGetStringPtr(work->enteredCode);
            for (i = 0; i < GAME_SYNC_ID_LENGTH; i++) {
                value = 0xffffffff;
                for (j = 0; j < NELEMS(sIdChars); j++) {
                    if (chars[i] == sIdChars[j]) {
                        value = j;
                        break;
                    }
                }
                id += value << (i * 5);
            }
            post.id = id & 0xffffffff;
            post.buffer = work->wbSave;
            post.size = WB_SAVE_SIZE;
            KeySystemNet_Request(work->net, KEY_SYSTEM_NET_REQUEST_WIFI_POST, &post);
            KeySystemNet_SetErrorCallback(work->net, DataConvert_OnNetError, work);
        }
        (*state)++;
        break;
    case MEMORY_WIFI_STEP_WAIT_DOWNLOAD:
        if (KeySystemNet_GetState(work->net) == KEY_SYSTEM_NET_STATE_IDLE) {
            switch (KeySystemNet_GetRequest(work->net)->wifi.result) {
            case KEY_NET_WIFI_RESULT_UNSET:
            case KEY_NET_WIFI_RESULT_REQUEST_ERROR:
                break;
            case KEY_NET_WIFI_RESULT_HTTP_ERROR:
            case KEY_NET_WIFI_RESULT_SERVER_ERROR:
                GFL_NetErrorShowScreen();
                *state = MEMORY_WIFI_STEP_END;
                break;
            case KEY_NET_WIFI_RESULT_OK:
                *state = MEMORY_WIFI_STEP_CONVERT_SAVE;
                break;
            case KEY_NET_WIFI_RESULT_WRONG_GAME:
                if (work->wbSave != NULL) {
                    GFL_HeapFree(work->wbSave);
                    work->wbSave = NULL;
                }
                *state = MEMORY_WIFI_STEP_PRINT_WRONG_GAME;
                break;
            case KEY_NET_WIFI_RESULT_INVALID_ID:
                if (work->wbSave != NULL) {
                    GFL_HeapFree(work->wbSave);
                    work->wbSave = NULL;
                }
                *state = MEMORY_WIFI_STEP_PRINT_INVALID_ID;
                break;
            case KEY_NET_WIFI_RESULT_NEEDS_GAME_SYNC:
                *state = MEMORY_WIFI_STEP_PRINT_NEEDS_GAME_SYNC;
                break;
            }
        }
        break;
    case MEMORY_WIFI_STEP_CONVERT_SAVE:
        if (work->wbData != NULL) {
            GFL_HeapFree(work->wbData);
        }
        work->wbData = WBSaveConvert_Create((u8 *)work->wbSave + WB_SAVE_HEADER_SIZE, HEAPID_KEY_SYSTEM);
        GFL_HeapFree(work->wbSave);
        work->wbSave = NULL;
        (*state)++;
        break;
    case MEMORY_WIFI_STEP_CHECK_LINKED_PLAYER:
        if (MemoryLinkSave_CanMerge(work->memoryLink, work->wbData, GameData_GetSaveControl(work->param->gameData))) {
            *state = MEMORY_WIFI_STEP_MERGE;
        } else {
            *state = MEMORY_WIFI_STEP_PRINT_REPLACE_PROMPT;
        }
        break;
    case MEMORY_WIFI_STEP_PRINT_REPLACE_PROMPT:
        KeySystemMessageWindow_Free(work->messageWindow);
        work->messageWindow = KeySystemMessageWindow_Create(0, 2, 4, 28, 12, 14, work->font, HEAPID_KEY_SYSTEM);
        KeySystemMessageWindow_SetColor(work->messageWindow, PRINT_COLOR(1, 2, 15));
        KeySystemMessageWindow_DrawFrame(work->messageWindow, 1, 15);
        GFL_BGSystemQueueScriptLoad(0);
        KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData, KeySystem_Text_SavedGameFileTrying,
                                            KEY_SYSTEM_MESSAGE_STREAM);
        *state = MEMORY_WIFI_STEP_CREATE_REPLACE_MENU;
        break;
    case MEMORY_WIFI_STEP_CREATE_REPLACE_MENU:
        if (KeySystemMessageWindow_IsDone(work->messageWindow)) {
            KeySystemMenuSetup setup;

            MI_CpuFill8(&setup, 0, sizeof(KeySystemMenuSetup));
            setup.messageData = work->messageData;
            setup.font = work->font;
            setup.printQueue = work->printQueue;
            setup.bg = 0;
            setup.palette = 14;
            setup.framePalette = 15;
            setup.frameChar = 1;
            setup.messageIds[KEY_SYSTEM_YES_NO_YES] = KeySystem_Text_Yes;
            setup.messageIds[KEY_SYSTEM_YES_NO_NUMBER] = KeySystem_Text_No;
            setup.count = KEY_SYSTEM_YES_NO_COUNT;
            setup.cancelable = TRUE;
            setup.cancelValue = KEY_SYSTEM_YES_NO_NUMBER;
            setup.cursor = 0;
            work->menu = KeySystemMenu_CreateAt(&setup, 21, 19, 10, 4, HEAPID_KEY_SYSTEM);
            GFL_BGSystemQueueScriptLoad(0);
            (*state)++;
        }
        break;
    case MEMORY_WIFI_STEP_SELECT_REPLACE:
        result = KeySystemMenu_Update(work->menu);
        if (result == BMP_MENU_LIST_NULL) {
            break;
        }
        KeySystemMenu_Free(work->menu);
        work->menu = NULL;
        switch (result) {
        case KEY_SYSTEM_YES_NO_YES:
            (*state)++;
            break;
        case KEY_SYSTEM_YES_NO_NUMBER:
        default:
            *state = MEMORY_WIFI_STEP_PRINT_CANCELED;
            break;
        }
        break;
    case MEMORY_WIFI_STEP_MERGE:
        work->transferResult =
            MemoryLinkSave_Merge(work->memoryLink, work->wbData, GameData_GetSaveControl(work->param->gameData));
        (*state)++;
        break;
    case MEMORY_WIFI_STEP_SAVE:
        KeySystemSequence_Push(seq, DataConvert_SequenceSave);
        (*state)++;
        break;
    case MEMORY_WIFI_STEP_PRINT_RESULT:
        if (work->transferResult) {
            KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData,
                                                KeySystem_Text_MemoryLinkSuccessfulSomething,
                                                KEY_SYSTEM_MESSAGE_STREAM_FAST);
        } else {
            KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData,
                                                KeySystem_Text_MemoryLinkSuccessful, KEY_SYSTEM_MESSAGE_STREAM_FAST);
        }
        *state = MEMORY_WIFI_STEP_WAIT_FINAL_MESSAGE;
        break;
    case MEMORY_WIFI_STEP_PRINT_INVALID_ID:
        KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData, KeySystem_Text_GameSyncIdInvalid,
                                            KEY_SYSTEM_MESSAGE_STREAM);
        *state = MEMORY_WIFI_STEP_WAIT_RETRY_MESSAGE;
        break;
    case MEMORY_WIFI_STEP_WAIT_RETRY_MESSAGE:
        if (KeySystemMessageWindow_IsDone(work->messageWindow)) {
            *state = MEMORY_WIFI_STEP_PRINT_ID_PROMPT;
        }
        break;
    case MEMORY_WIFI_STEP_PRINT_CANCELED:
        KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData,
                                            KeySystem_Text_MemoryLinkCanceledMemory, KEY_SYSTEM_MESSAGE_STREAM);
        *state = MEMORY_WIFI_STEP_WAIT_FINAL_MESSAGE;
        break;
    case MEMORY_WIFI_STEP_PRINT_WRONG_GAME:
        KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData, KeySystem_Text_GameSyncIdNot,
                                            KEY_SYSTEM_MESSAGE_STREAM);
        *state = MEMORY_WIFI_STEP_WAIT_RETRY_MESSAGE;
        break;
    case MEMORY_WIFI_STEP_PRINT_NEEDS_GAME_SYNC:
        KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData, KeySystem_Text_PleaseUseGameSync,
                                            KEY_SYSTEM_MESSAGE_STREAM);
        *state = MEMORY_WIFI_STEP_WAIT_FINAL_MESSAGE;
        break;
    case MEMORY_WIFI_STEP_WAIT_FINAL_MESSAGE:
        if (KeySystemMessageWindow_IsDone(work->messageWindow)) {
            *state = MEMORY_WIFI_STEP_FADE_OUT_FOR_LOGOUT;
        }
        break;
    case MEMORY_WIFI_STEP_FADE_OUT_FOR_LOGOUT:
        KeySystemNet_SetMode(work->net, KEY_SYSTEM_NET_MODE_NONE);
        if (work->wbSave != NULL) {
            GFL_HeapFree(work->wbSave);
            work->wbSave = NULL;
        }
        KeySystemSequence_Push(seq, KeySystem_SequenceFadeOut);
        (*state)++;
        break;
    case MEMORY_WIFI_STEP_END_SCENE_FOR_LOGOUT:
        KeySystemSequence_Push(seq, KeySystem_SequenceEndScene);
        (*state)++;
        break;
    case MEMORY_WIFI_STEP_LOGOUT:
        KeySystemSequence_Push(seq, DataConvert_SequenceWifiLogout);
        (*state)++;
        break;
    case MEMORY_WIFI_STEP_START_MENU_SCENE:
        KeySystemSequence_Push(seq, DataConvert_SequenceStartMenuScene);
        (*state)++;
        break;
    case MEMORY_WIFI_STEP_FADE_IN_MENU:
        KeySystemSequence_Push(seq, KeySystem_SequenceFadeIn);
        (*state)++;
        break;
    case MEMORY_WIFI_STEP_WAIT_BEFORE_END:
        (*state)++;
        break;
    case MEMORY_WIFI_STEP_END:
        KeySystemSequence_Pop(seq);
        break;
    case MEMORY_WIFI_STEP_PRINT_SERVICE_ENDED:
        KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData,
                                            KeySystem_Text_ServiceNoLongerAvailable, KEY_SYSTEM_MESSAGE_STREAM);
        // BUG: The message starts again every frame, and the next state is never reached. It never shows, since nothing
        // goes to states 6 to 9, which lead here
#ifdef BUGFIX
        *state = MEMORY_WIFI_STEP_WAIT_SERVICE_MESSAGE;
#else
        *state = MEMORY_WIFI_STEP_PRINT_SERVICE_ENDED;
#endif
        break;
    case MEMORY_WIFI_STEP_WAIT_SERVICE_MESSAGE:
        if (KeySystemMessageWindow_IsDone(work->messageWindow)) {
            *state = MEMORY_WIFI_STEP_END;
        }
        break;
    }
}

static void DataConvert_SequenceSave(KeySystemSequence *seq, int *state, void *data) {
    KeySystemWork *work = data;

    switch (*state) {
    case MEMORY_SAVE_STEP_PRINT_WAIT:
        KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData, KeySystem_Text_SavingDontTurnOff,
                                            KEY_SYSTEM_MESSAGE_PRINT_WAIT_ICON);
        (*state)++;
        break;
    case MEMORY_SAVE_STEP_WAIT_PRINT:
        if (KeySystemMessageWindow_IsDone(work->messageWindow)) {
            (*state)++;
        }
        break;
    case MEMORY_SAVE_STEP_START_WRITE:
        if (DataConvert_NeedsGameSave(work)) {
            KeySystemSequence_Push(seq, DataConvert_SequenceSaveBoth);
        } else {
            KeySystemSequence_Push(seq, DataConvert_SequenceSaveOther);
        }
        (*state)++;
        break;
    case MEMORY_SAVE_STEP_PLAY_SOUND:
        GFL_SoundSEPlay(SEQ_SE_SAVE);
        *state = MEMORY_SAVE_STEP_NEXT_FRAME;
        break;
    case MEMORY_SAVE_STEP_NEXT_FRAME:
        *state = MEMORY_SAVE_STEP_PRINT_DONE;
        break;
    case MEMORY_SAVE_STEP_PRINT_DONE:
        KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData, KeySystem_Text_WritingSavedGameFile,
                                            KEY_SYSTEM_MESSAGE_STREAM_FAST);
        *state = MEMORY_SAVE_STEP_WAIT_DONE;
        break;
    case MEMORY_SAVE_STEP_WAIT_DONE:
        if (KeySystemMessageWindow_IsDone(work->messageWindow) && !GFL_SoundPlayerIsActiveAny()) {
            *state = MEMORY_SAVE_STEP_END;
        }
        break;
    case MEMORY_SAVE_STEP_END:
        KeySystemSequence_Pop(seq);
        break;
    }
}

// Writes ov331's save, which holds the Memory Link
static void DataConvert_SequenceSaveOther(KeySystemSequence *seq, int *state, void *data) {
    KeySystemWork *work = data;

    switch (*state) {
    case MEMORY_SAVE_LINK_STEP_START:
        SaveOutside_StartSave(work->ov331Work);
        work->timer = 0;
        (*state)++;
        break;
    case MEMORY_SAVE_LINK_STEP_WAIT_WRITE:
        work->timer++;
        if (SaveOutside_Save(work->ov331Work)) {
            (*state)++;
        }
        break;
    case MEMORY_SAVE_LINK_STEP_WAIT_DELAY:
        if (work->timer++ > 60) {
            work->timer = 0;
            (*state)++;
        }
        break;
    case MEMORY_SAVE_LINK_STEP_END:
        KeySystemSequence_Pop(seq);
        break;
    }
}

static void DataConvert_SequenceSaveGame(KeySystemSequence *seq, int *state, void *data) {
    KeySystemWork *work = data;

    switch (*state) {
    case MEMORY_SAVE_GAME_STEP_START:
        GameData_StartSave(work->param->gameData);
        (*state)++;
        break;
    case MEMORY_SAVE_GAME_STEP_WAIT_WRITE:
        if (GameData_UpdateSave(work->param->gameData) == SAVE_RESULT_OK) {
            (*state)++;
        }
        break;
    case MEMORY_SAVE_GAME_STEP_NEXT_FRAME:
        (*state)++;
        break;
    case MEMORY_SAVE_GAME_STEP_END:
        KeySystemSequence_Pop(seq);
        break;
    }
}

static void DataConvert_SequenceSaveBoth(KeySystemSequence *seq, int *state, void *data) {
    switch (*state) {
    case MEMORY_SAVE_BOTH_STEP_SAVE_GAME:
        KeySystemSequence_Push(seq, DataConvert_SequenceSaveGame);
        (*state)++;
        break;
    case MEMORY_SAVE_BOTH_STEP_SAVE_LINK:
        KeySystemSequence_Push(seq, DataConvert_SequenceSaveOther);
        (*state)++;
        break;
    case MEMORY_SAVE_BOTH_STEP_END:
        KeySystemSequence_Pop(seq);
        break;
    }
}

static void DataConvert_SequenceMemoryList(KeySystemSequence *seq, int *state, void *data) {
    KeySystemWork *work = data;
    u32 cursor;
    u32 top;

    switch (*state) {
    case MEMORY_LIST_STEP_START_SCENE:
        KeySystemSequence_Push(seq, DataConvert_SequenceStartMemoryListScene);
        (*state)++;
        break;
    case MEMORY_LIST_STEP_INPUT:
        work->choice = KeySystemScrollList_Update(work->scrollList);
        if (work->choice == (u32)-1) {
            break;
        }
        if (work->choice != MEMORY_LIST_BACK) {
            KeySystemScrollList_GetPosition(work->scrollList, &cursor, &top);
            KeySystemTags_Set(work->tags, "DI1", cursor);
            KeySystemTags_Set(work->tags, "DI2", top);
        }
        (*state)++;
        break;
    case MEMORY_LIST_STEP_END_SCENE:
        KeySystemSequence_Push(seq, KeySystem_SequenceEndScene);
        (*state)++;
        break;
    case MEMORY_LIST_STEP_DISPATCH:
        if (work->choice == MEMORY_LIST_BACK) {
            (*state)++;
        } else {
            KeySystemSequence_Push(seq, DataConvert_SequenceMemoryInfo);
            *state = MEMORY_LIST_STEP_START_SCENE;
        }
        break;
    case MEMORY_LIST_STEP_END:
        KeySystemSequence_Pop(seq);
        break;
    }
}

static void DataConvert_SequenceMemoryInfo(KeySystemSequence *seq, int *state, void *data) {
    KeySystemWork *work = data;

    switch (*state) {
    case MEMORY_INFO_STEP_START_SCENE:
        KeySystemSequence_Push(seq, DataConvert_SequenceStartMessageScene);
        (*state)++;
        break;
    case MEMORY_INFO_STEP_PRINT:
        KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData,
                                            work->choice + KeySystem_Text_ListenCressChiliCilans,
                                            KEY_SYSTEM_MESSAGE_STREAM);
        (*state)++;
        break;
    case MEMORY_INFO_STEP_WAIT_PRINT:
        if (KeySystemMessageWindow_IsDone(work->messageWindow)) {
            (*state)++;
        }
        break;
    case MEMORY_INFO_STEP_END_SCENE:
        KeySystemSequence_Push(seq, KeySystem_SequenceEndScene);
        (*state)++;
        break;
    case MEMORY_INFO_STEP_END:
        KeySystemSequence_Pop(seq);
        break;
    }
}

static void DataConvert_SequenceStartMenuScene(KeySystemSequence *seq, int *state, void *data) {
    KeySystemWork *work = data;

    switch (*state) {
    case UNOVA_SCENE_START_STEP_START:
        KeySystemScene_Start(work->scene, &sDataConvertMenuSceneFuncs, HEAPID_KEY_SYSTEM);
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

static void DataConvert_SequenceStartLinkScene(KeySystemSequence *seq, int *state, void *data) {
    KeySystemWork *work = data;

    switch (*state) {
    case UNOVA_SCENE_START_STEP_START:
        KeySystemScene_Start(work->scene, &sDataConvertLinkSceneFuncs, HEAPID_KEY_SYSTEM);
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

static void DataConvert_SequenceStartWifiScene(KeySystemSequence *seq, int *state, void *data) {
    KeySystemWork *work = data;

    switch (*state) {
    case UNOVA_SCENE_START_STEP_START:
        KeySystemScene_Start(work->scene, &sDataConvertWifiSceneFuncs, HEAPID_KEY_SYSTEM);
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

static void DataConvert_SequenceStartMemoryListScene(KeySystemSequence *seq, int *state, void *data) {
    KeySystemWork *work = data;

    switch (*state) {
    case UNOVA_SCENE_START_STEP_START:
        KeySystemScene_Start(work->scene, &sDataConvertMemoryListSceneFuncs, HEAPID_KEY_SYSTEM);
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

static void DataConvert_SequenceStartMessageScene(KeySystemSequence *seq, int *state, void *data) {
    KeySystemWork *work = data;

    switch (*state) {
    case UNOVA_SCENE_START_STEP_START:
        KeySystemScene_Start(work->scene, &sDataConvertMessageSceneFuncs, HEAPID_KEY_SYSTEM);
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

// Unova Link frees its graphics while the login runs, and sets them up again after
static void DataConvert_SequenceWifiLogin(KeySystemSequence *seq, int *state, void *data) {
    KeySystemWork *work = data;
    WifiLoginParam *param;

    switch (*state) {
    case MEMORY_LOGIN_STEP_START:
        KeySystem_Teardown(work, FALSE);
        param = GFL_HeapAllocate(HEAPID_KEY_SYSTEM, sizeof(WifiLoginParam), TRUE, "data_convert_flow.c", 1705);
        param->gameData = work->param->gameData;
        param->displayStyle = WIFILOGIN_DISPLAY_STYLE_PDW_ACCOUNT;
        param->messageStyle = WIFILOGIN_MESSAGE_STYLE_GAME_SYNC;
        param->buffer = work->loginBuffer;
        param->keepBgm = 0;
        param->serviceId = WIFILOGIN_SERVICE_MEMORY_LINK;
        if (SaveControl_IsDataAlreadyPresent(GameData_GetSaveControl(work->param->gameData))) {
            param->mode = WIFILOGIN_MODE_NORMAL;
        } else {
            param->mode = WIFILOGIN_MODE_NO_SAVE;
        }
        work->subProcParam = param;
        GCTX_ProcManagerQueueProc(OVERLAY_ID(190), &WIFILOGIN_PROC_FUNCTIONS, param);
        (*state)++;
        break;
    case MEMORY_LOGIN_STEP_NEXT_FRAME:
        (*state)++;
        break;
    case MEMORY_LOGIN_STEP_RESTORE_GRAPHICS:
        if (((WifiLoginParam *)work->subProcParam)->result == WIFILOGIN_RESULT_OK) {
            work->loggedIn = TRUE;
        } else {
            work->loggedIn = FALSE;
        }
        GFL_HeapFree(work->subProcParam);
        work->subProcParam = NULL;
        KeySystem_Setup(work, HEAPID_KEY_SYSTEM);
        KeySystemBG_LoadScreen(work->bg, 2, KEY_SYSTEM_SCREEN_COMMON);
        KeySystemBG_StartFade(work->bg, KEY_SYSTEM_BG_FADE_2_TO_0, 1);
        GFL_NetSetIconScreen(TRUE, HEAPID_KEY_SYSTEM);
        (*state)++;
        break;
    case MEMORY_LOGIN_STEP_END:
        KeySystemSequence_Pop(seq);
        break;
    }
}

static void DataConvert_SequenceWifiLogout(KeySystemSequence *seq, int *state, void *data) {
    KeySystemWork *work = data;
    WifiLogoutParam *param;

    switch (*state) {
    case MEMORY_LOGOUT_STEP_START:
        KeySystem_Teardown(work, FALSE);
        param = GFL_HeapAllocate(HEAPID_KEY_SYSTEM, sizeof(WifiLogoutParam), TRUE, "data_convert_flow.c", 1789);
        param->gameData = work->param->gameData;
        param->displayStyle = WIFILOGIN_DISPLAY_STYLE_PDW_ACCOUNT;
        param->messageStyle = WIFILOGIN_MESSAGE_STYLE_GAME_SYNC;
        param->keepBgm = 0;
        param->wipeFlags = 0;
        work->subProcParam = param;
        GCTX_ProcManagerQueueProc(OVERLAY_ID(190), &WIFILOGOUT_PROC_FUNCTIONS, param);
        (*state)++;
        break;
    case MEMORY_LOGOUT_STEP_NEXT_FRAME:
        (*state)++;
        break;
    case MEMORY_LOGOUT_STEP_RESTORE_GRAPHICS:
        GFL_HeapFree(work->subProcParam);
        work->subProcParam = NULL;
        KeySystem_Setup(work, HEAPID_KEY_SYSTEM);
        KeySystemBG_LoadScreen(work->bg, 2, KEY_SYSTEM_SCREEN_COMMON);
        KeySystemBG_StartFade(work->bg, KEY_SYSTEM_BG_FADE_2_TO_0, 1);
        (*state)++;
        break;
    case MEMORY_LOGOUT_STEP_END:
        KeySystemSequence_Pop(seq);
        break;
    }
}

// The player enters the Game Sync ID in the name entry
static void DataConvert_SequenceEnterId(KeySystemSequence *seq, int *state, void *data) {
    KeySystemWork *work = data;
    NameEntryParam *param;

    switch (*state) {
    case MEMORY_ENTER_ID_STEP_START:
        KeySystem_Teardown(work, TRUE);
        param = GFL_HeapAllocate(HEAPID_KEY_SYSTEM, sizeof(NameEntryParam), TRUE, "data_convert_flow.c", 1848);
        param->mode = NAME_ENTRY_GAME_SYNC_ID;
        param->maxLength = GAME_SYNC_ID_LENGTH;
        param->skipChecks = NAME_ENTRY_SKIP_DIGIT_AND_PROFANITY_CHECKS;
        param->name = GFL_StringBufCreate(GAME_SYNC_ID_LENGTH + 1, HEAPID_KEY_SYSTEM);
        work->subProcParam = param;
        GCTX_ProcManagerQueueProc(OVERLAY_ID(280), &NAME_ENTRY_PROC_FUNCTIONS, param);
        (*state)++;
        break;
    case MEMORY_ENTER_ID_STEP_NEXT_FRAME:
        (*state)++;
        break;
    case MEMORY_ENTER_ID_STEP_READ_RESULT:
        param = work->subProcParam;
        if (param->canceled) {
            if (work->enteredCode != NULL) {
                GFL_StringBufFree(work->enteredCode);
                work->enteredCode = NULL;
            }
        } else {
            if (work->enteredCode == NULL) {
                work->enteredCode = GFL_StringBufCreate(GAME_SYNC_ID_LENGTH + 1, HEAPID_KEY_SYSTEM);
            }
            GFL_StringBufCopy(work->enteredCode, param->name);
        }
        GFL_StringBufFree(param->name);
        GFL_HeapFree(param);
        work->subProcParam = NULL;
        KeySystem_Setup(work, HEAPID_KEY_SYSTEM);
        KeySystemBG_LoadScreen(work->bg, 2, KEY_SYSTEM_SCREEN_COMMON);
        KeySystemBG_StartFade(work->bg, KEY_SYSTEM_BG_FADE_2_TO_0, 1);
        GFL_NetSetIconScreen(TRUE, HEAPID_KEY_SYSTEM);
        (*state)++;
        break;
    case MEMORY_ENTER_ID_STEP_END:
        KeySystemSequence_Pop(seq);
        break;
    }
}

static void DataConvert_MenuSceneInit(void *data, HeapID heapId) {
    KeySystemWork *work = data;
    KeySystemListSetup setup;
    int i;

    KeySystemMessageWindow_PrintMessage(work->titleWindow, work->messageData, KeySystem_Text_MemoryLink_2,
                                        KEY_SYSTEM_MESSAGE_PRINT);
    MI_CpuFill8(&setup, 0, sizeof(KeySystemListSetup));
    setup.bg = 1;
    setup.unk04 = 14;
    setup.frameChar = 10;
    setup.palette = 1;
    setup.messageData = work->messageData;
    setup.font = work->font;
    setup.count = 3;
    if (KeySystemTags_Has(work->tags, "DNM")) {
        setup.cursor = KeySystemTags_Get(work->tags, "DNM");
        KeySystemTags_Remove(work->tags, "DNM");
    } else {
        setup.cursor = 0;
    }
    for (i = 0; i < KEY_SYSTEM_LIST_MAX; i++) {
        setup.items[i].width = 26;
        setup.items[i].height = 2;
        setup.items[i].x = 3;
        setup.items[i].y = (setup.items[i].height + 3) * i + 5;
    }
    setup.items[0].messageId = KeySystem_Text_LinkViaDsWireless;
    setup.items[1].messageId = KeySystem_Text_LinkViaNintendoWfc;
    if (DataConvert_HasMemories(work)) {
        setup.items[2].messageId = KeySystem_Text_MemoryList;
        setup.items[3].messageId = KeySystem_Text_Back_3;
        setup.count = 4;
    } else {
        setup.items[2].messageId = KeySystem_Text_Back_3;
    }
    work->list = KeySystemList_Create(&setup, heapId);
    KeySystem_CreateInfoWindow(work, heapId);
    KeySystemMessageWindow_PrintMessage(work->infoWindow, work->messageData, setup.cursor + 80,
                                        KEY_SYSTEM_MESSAGE_PRINT);
}

static BOOL DataConvert_MenuSceneMain(void *data) {
    KeySystemWork *work = data;
    BOOL infoDone;
    BOOL listDone;

    // The title isn't waited for
    KeySystemMessageWindow_IsDone(work->titleWindow);
    infoDone = KeySystemMessageWindow_IsDone(work->infoWindow);
    listDone = KeySystemList_IsPrinted(work->list);
    if (infoDone && listDone) {
        GFL_BGSystemQueueScriptLoad(0);
        GFL_BGSystemQueueScriptLoad(1);
        GFL_BGSystemQueueScriptLoad(4);
        return TRUE;
    }
    return FALSE;
}

static void DataConvert_MenuSceneExit(void *data) {
    KeySystemWork *work = data;

    KeySystemList_Free(work->list);
    work->list = NULL;
    KeySystemMessageWindow_Clear(work->titleWindow);
    KeySystem_FreeInfoWindow(work);
    GFL_BGSystemQueueScriptLoad(0);
    GFL_BGSystemQueueScriptLoad(1);
}

// What to do on the other system, with the Memory Link ID, and the picture of two systems
static void DataConvert_LinkSceneInit(void *data, HeapID heapId) {
    KeySystemWork *work = data;
    ArcTool *arc;

    work->messageWindow = KeySystemMessageWindow_Create(0, 2, 4, 28, 16, 14, work->font, HEAPID_KEY_SYSTEM);
    KeySystemMessageWindow_SetColor(work->messageWindow, PRINT_COLOR(1, 2, 15));
    KeySystemMessageWindow_DrawFrame(work->messageWindow, 1, 15);
    if (!SaveControl_IsDataAlreadyPresent(GameData_GetSaveControl(work->param->gameData))) {
        KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData,
                                            KeySystem_Text_PleaseInsertPokemonBlack_2, KEY_SYSTEM_MESSAGE_PRINT);
    } else {
        PlayerInfo *player = GetGameDataPlayerInfo(work->param->gameData);
        StringBuf *src = GFL_MessageDataLoadStringBufferNew(work->messageData, KeySystem_Text_PleaseInsertPokemonBlack);
        StringBuf *dest = GFL_StringBufCreate(337, heapId);

        WordSetNumber(work->wordSet, 0, getTrainerID(player), 5, 2, TRUE);
        GFL_WordSetFormatStringBuffer(work->wordSet, dest, src);
        KeySystemMessageWindow_PrintString(work->messageWindow, dest, KEY_SYSTEM_MESSAGE_PRINT);
        GFL_StringBufFree(dest);
        GFL_StringBufFree(src);
    }
    arc = GFL_ArcSystemCreateFileHandle(ARCID_DATA_CONVERT, heapId);
    GFL_G2DIOLoadArcNCLR(arc, 2, 4, 0x120, 0x120, 0x60, heapId);
    GFL_G2DIOLoadArcNCLR(arc, 3, 4, 0x1a0, 0x1a0, 0x20, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 7, 4, 0, 0, FALSE, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 6, 6, 0, 0x6000, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 11, 4, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 10, 6, 0, 0, FALSE, heapId);
    GFL_ArcToolFree(arc);
}

static BOOL DataConvert_LinkSceneMain(void *data) {
    KeySystemWork *work = data;

    if (KeySystemMessageWindow_IsDone(work->messageWindow)) {
        GFL_BGSystemQueueScriptLoad(0);
        GFL_BGSystemQueueScriptLoad(4);
        GFL_BGSystemQueueScriptLoad(6);
        return TRUE;
    }
    return FALSE;
}

static void DataConvert_LinkSceneExit(void *data) {
    KeySystemWork *work = data;
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_KEY_SYSTEM, HEAPID_KEY_SYSTEM);

    GFL_BGSystemLoadArcNCGRStatic(arc, 3, 6, 0, 0, FALSE, HEAPID_KEY_SYSTEM);
    GFL_ArcToolFree(arc);
    LoadSystemMessageBox(4, 1, 15, 0, HEAPID_KEY_SYSTEM);
    KeySystem_FreeMessageWindow(work);
    GFL_BGSystemClearScript(4);
    GFL_BGSystemClearScript(6);
    GFL_BGSystemQueueScriptLoad(4);
    GFL_BGSystemQueueScriptLoad(6);
}

static void DataConvert_WifiSceneInit(void *data, HeapID heapId) {
    KeySystemWork *work = data;

    work->messageWindow = KeySystemMessageWindow_Create(0, 2, 4, 28, 16, 14, work->font, HEAPID_KEY_SYSTEM);
    KeySystemMessageWindow_SetColor(work->messageWindow, PRINT_COLOR(1, 2, 15));
    KeySystemMessageWindow_DrawFrame(work->messageWindow, 1, 15);
    KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData, KeySystem_Text_Empty,
                                        KEY_SYSTEM_MESSAGE_PRINT);
    KeySystemMessageWindow_PrintMessage(work->titleWindow, work->messageData, KeySystem_Text_MemoryLink_2,
                                        KEY_SYSTEM_MESSAGE_PRINT);
}

static BOOL DataConvert_WifiSceneMain(void *data) {
    KeySystemWork *work = data;
    BOOL messageDone = KeySystemMessageWindow_IsDone(work->messageWindow);
    BOOL titleDone = KeySystemMessageWindow_IsDone(work->titleWindow);

    if (messageDone && titleDone) {
        GFL_BGSystemQueueScriptLoad(0);
        return TRUE;
    }
    return FALSE;
}

static void DataConvert_WifiSceneExit(void *data) {
}

static void DataConvert_MemoryListSceneInit(void *data, HeapID heapId) {
    KeySystemWork *work = data;
    KeySystemScrollListSetup setup;
    int i;

    KeySystemMessageWindow_PrintMessage(work->titleWindow, work->messageData, KeySystem_Text_MemoryList_2,
                                        KEY_SYSTEM_MESSAGE_PRINT);
    MI_CpuFill8(&setup, 0, sizeof(KeySystemScrollListSetup));
    setup.messageData = work->messageData;
    setup.font = work->font;
    setup.arrowUp = KeySystemCellActor_Create(&work->cellActor, KEY_SYSTEM_ACTOR_SCROLL_UP, heapId);
    setup.arrowDown = KeySystemCellActor_Create(&work->cellActor, KEY_SYSTEM_ACTOR_SCROLL_DOWN, heapId);
    for (i = 0; i < MEMORY_COUNT; i++) {
        if (DataConvert_IsMemoryOpen(work, i)) {
            setup.messageIds[setup.count] = i + KeySystem_Text_TripleTeam;
            setup.values[setup.count] = i;
            if (DataConvert_IsMemorySeen(work, i)) {
                setup.icons[setup.count] =
                    KeySystemCellActor_Create(&work->cellActor, i + KEY_SYSTEM_ACTOR_MEMORY_TRIPLE_TEAM, heapId);
            }
            setup.count++;
        }
    }
    setup.messageIds[setup.count] = KeySystem_Text_Back_4;
    setup.values[setup.count] = MEMORY_LIST_BACK;
    setup.icons[setup.count] = NULL;
    setup.count++;
    setup.bg = 1;
    setup.palette = 1;
    setup.frameChar = 10;
    if (KeySystemTags_Has(work->tags, "DI1")) {
        setup.cursor = KeySystemTags_Get(work->tags, "DI1");
        setup.scroll = KeySystemTags_Get(work->tags, "DI2");
        KeySystemTags_Remove(work->tags, "DI1");
        KeySystemTags_Remove(work->tags, "DI2");
    }
    work->scrollList = KeySystemScrollList_Create(&setup, heapId);
    GX_SetVisiblePlane(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3);
    work->timer = 0;
}

static BOOL DataConvert_MemoryListSceneMain(void *data) {
    KeySystemWork *work = data;
    BOOL started = KeySystemScrollList_Start(work->scrollList);
    BOOL titleDone = KeySystemMessageWindow_IsDone(work->titleWindow);

    // The list is shown two frames after it is drawn
    if (started && titleDone && work->timer++ > 1) {
        GFL_BGSystemQueueScriptLoad(0);
        GFL_BGSystemQueueScriptLoad(1);
        GX_SetVisiblePlane(GX_PLANEMASK_ALL);
        return TRUE;
    }
    return FALSE;
}

static void DataConvert_MemoryListSceneExit(void *data) {
    KeySystemWork *work = data;
    int i;

    KeySystemScrollList_Free(work->scrollList);
    work->scrollList = NULL;
    for (i = KEY_SYSTEM_ACTOR_MEMORY_TRIPLE_TEAM; i < KEY_SYSTEM_ACTOR_MEMORY_TRIPLE_TEAM + MEMORY_COUNT; i++) {
        KeySystemCellActor_Delete(&work->cellActor, i);
    }
    KeySystemCellActor_Delete(&work->cellActor, KEY_SYSTEM_ACTOR_SCROLL_UP);
    KeySystemCellActor_Delete(&work->cellActor, KEY_SYSTEM_ACTOR_SCROLL_DOWN);
    GFL_BGSystemClearScript(1);
    GFL_BGSystemQueueScriptLoad(1);
}

static void DataConvert_MessageSceneInit(void *data, HeapID heapId) {
    KeySystemWork *work = data;

    KeySystem_CreateMessageWindow(work, heapId);
    KeySystemMessageWindow_PrintMessage(work->messageWindow, work->messageData, KeySystem_Text_Empty,
                                        KEY_SYSTEM_MESSAGE_PRINT);
}

static BOOL DataConvert_MessageSceneMain(void *data) {
    KeySystemWork *work = data;

    if (KeySystemMessageWindow_IsDone(work->messageWindow)) {
        GFL_BGSystemQueueScriptLoad(0);
        return TRUE;
    }
    return FALSE;
}

static void DataConvert_MessageSceneExit(void *data) {
    KeySystem_FreeMessageWindow(data);
    GFL_BGSystemQueueScriptLoad(0);
}

static void DataConvert_OnNetError(void *data) {
    KeySystemWork *work = data;

    KeySystemMessageWindow_ClearFrame(work->messageWindow);
    GFL_BGSystemLoadScript(0);
}

// Always FALSE: only ov331's save is written
static BOOL DataConvert_NeedsGameSave(KeySystemWork *work) {
    SaveControl *save = GameData_GetSaveControl(work->param->gameData);

    if (SaveControl_IsDataAlreadyPresent(save)) {
        getConstDataBlock(save);
        return FALSE;
    }
    return FALSE;
}

static BOOL DataConvert_IsMemoryOpen(KeySystemWork *work, u32 memory) {
    if (MemoryLinkSave_CheckMemoryCondition(work->memoryLink, memory) || DataConvert_IsMemorySeen(work, memory)) {
        return TRUE;
    }
    return FALSE;
}

static BOOL DataConvert_HasMemories(KeySystemWork *work) {
    int i;

    for (i = 0; i < MEMORY_COUNT; i++) {
        if (DataConvert_IsMemoryOpen(work, i)) {
            return TRUE;
        }
    }
    return FALSE;
}

static BOOL DataConvert_IsMemorySeen(KeySystemWork *work, u32 memory) {
    EventWork *eventWork = getConstDataBlock(GameData_GetSaveControl(work->param->gameData));

    if (*EventWork_GetWorkPtr(eventWork, MemoryLink_GetMemoryEventWork(memory)) == 1) {
        return TRUE;
    }
    return FALSE;
}
