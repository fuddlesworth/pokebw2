// wifilogin.c, in overlay 190: the process that logs in to the Nintendo Wi-Fi Connection. It starts the network
// library for the connection, asks the player what to do when the settings need fixing, connects, saves the new user
// data and calls the caller's callback while it waits. The ROM has no file name for it, so it is named after its
// process (our name). It draws with wifilogin_disp.c and prints with wifilogin_message.c

#include "types.h"
#include "app/ui/ui_error_window_screen.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "dwc/dwc.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/net/net_command.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_handle.h"
#include "gfl/net/net_state.h"
#include "gfl/net/net_system.h"
#include "gfl/save/save_backup_system.h"
#include "gfl/task/task_proc_system.h"
#include "nitro/os.h"
#include "pml/pml_regulation.h"
#include "system/game/game_data.h"
#include "system/game/game_dsi.h"
#include "system/net/net_wifi_list.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_box.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_bmp_menu.h"
#include "system/ui/ui_wipe.h"
#include "text/system/wifi_error.h"
#include "wifi/device/device_dwc_wrapper.h"
#include "wifi/login/login.h"
#include "wifi/login/login_display.h"
#include "wifi/login/login_message.h"

typedef struct WifiLoginWork WifiLoginWork;
typedef void (*WifiLoginStateFunction)(WifiLoginWork *work);

struct WifiLoginWork {
    WifiLoginStateFunction state;
    u8 padding4[8];
    HeapID heapId;
    u8 paddingE[14];
    // Set by the network command when the console's aid is not the one the handle reports
    u32 aidMismatch;
    // Whether the DWC user data is not valid
    BOOL userDataInvalid;
    // Whether the user data was saved
    BOOL saved;
    u8 padding28[4];
    SaveControl *save;
    WifiLoginMessageMenu *menu;
    WifiLoginDisplay *disp;
    WifiLoginMessage *msg;
    WifiList *wifiList;
    WifiLoginParam *param;
    GameData *gameData;
};

// The title of the top screen
#define WIFILOGIN_TITLE_MESSAGE WifiError_Text_ConnectNintendoWfc

static BOOL WifiLogin_IsInputPressed(WifiLoginWork *work);
static void WifiLogin_SetState(WifiLoginWork *work, WifiLoginStateFunction state);
static void WifiLogin_OnNetCommand(int netId, int size, const void *data, void *work, NetHandle *handle);
static void *WifiLogin_GetInfo(void *work);
static int WifiLogin_GetInfoSize(void *work);
static int WifiLogin_IsSameGame(int gameCommandBase, int beaconCommandBase);
static int WifiLogin_GetUserData(void *work);
static int WifiLogin_GetFriendData(void *work);
static void WifiLogin_OnFriendCode(int code, int param, void *work);
static void WifiLogin_StateWaitMessageEnd(WifiLoginWork *work);
static void WifiLogin_StateWaitInputThenExit(WifiLoginWork *work);
static void WifiLogin_CheckLoggedIn(WifiLoginWork *work);
static void WifiLogin_StateWaitSave(WifiLoginWork *work);
static void WifiLogin_StateStartSave(WifiLoginWork *work);
static void WifiLogin_StateWaitMessageThenSave(WifiLoginWork *work);
static void WifiLogin_StateStartNet(WifiLoginWork *work);
static void WifiLogin_StateWaitConfirmStart(WifiLoginWork *work);
static void WifiLogin_StateWaitConfirmRetry(WifiLoginWork *work);
static void WifiLogin_StateOpenConfirmStart(WifiLoginWork *work);
static void WifiLogin_StateOpenConfirmError(WifiLoginWork *work);
static BOOL WifiLogin_CheckNetError(WifiLoginWork *work);
static void WifiLogin_StateOpenYesNumber(WifiLoginWork *work);
static void WifiLogin_StateWaitResetConfirm(WifiLoginWork *work);
static void WifiLogin_StateOpenResetConfirm(WifiLoginWork *work);
static void WifiLogin_StateWaitProfileConfirm(WifiLoginWork *work);
static void WifiLogin_StateOpenProfileConfirm(WifiLoginWork *work);
static void WifiLogin_StateWaitFixConfirm(WifiLoginWork *work);
static void WifiLogin_StateOpenFixConfirm(WifiLoginWork *work);
static void WifiLogin_StateWaitInputThenFix(WifiLoginWork *work);
static void WifiLogin_StateCheckStart(WifiLoginWork *work);
static void WifiLogin_StateWaitFadeOut(WifiLoginWork *work);
static void WifiLogin_StateRunCallback(WifiLoginWork *work);
static void WifiLogin_StateStartFadeOut(WifiLoginWork *work);
static void WifiLogin_StateConnect(WifiLoginWork *work);
static void WifiLogin_StateStartConnect(WifiLoginWork *work);
static void WifiLogin_StateWaitConnect(WifiLoginWork *work);
static BOOL WifiLoginProc_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL WifiLoginProc_Main(GameProc *proc, u32 *state, void *param, void *work);
static BOOL WifiLoginProc_Exit(GameProc *proc, u32 *state, void *param, void *work);

static const NetCommand sNetCommands[] = {
    { WifiLogin_OnNetCommand, NULL },
};

const GameProcFunctions WIFILOGIN_PROC_FUNCTIONS = {
    WifiLoginProc_Init,
    WifiLoginProc_Main,
    WifiLoginProc_Exit,
};

// clang-format off
static GFLNetInitData sNetInit = {
    sNetCommands,
    NELEMS(sNetCommands),
    NULL,
    NULL,
    NULL,
    NULL,
    WifiLogin_GetInfo,
    WifiLogin_GetInfoSize,
    WifiLogin_IsSameGame,
    NULL,
    (void (*)(NetHandle *, int, void *))ErrorWindowScreen_Show,
    NULL,
    NULL,
    {.wifiError = {{0}, WifiLogin_OnFriendCode}},
    WifiLogin_GetFriendData,
    WifiLogin_GetUserData,
    0x5e400,
    {1, 0, 0, 0, 0x80, 0x13, 0, 0},
    HEAPID_USER,
    0xd,
    0xf,
    0x10,
    0xf0,
    0,
    2,
    0x64,
    0x10,
    1,
    0,
    GFL_NET_TYPE_WIFI,
    1,
    0,
    {0xfe, 0xff, 0, 0},
    0,
    0,
};

// clang-format on

// The game service ID that the network library shares with the other machine, which the login gets from its parameter
static u32 sGameType;

// Whether the player presses A or B, or touches the screen when the login lets them
static BOOL WifiLogin_IsInputPressed(WifiLoginWork *data) {
    if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
        return TRUE;
    }
    if (data->param->displayStyle != WIFILOGIN_DISPLAY_STYLE_PDW_ACCOUNT && GFL_HIDIsTouchPressed()) {
        return TRUE;
    }
    return FALSE;
}

static void WifiLogin_SetState(WifiLoginWork *data, WifiLoginStateFunction state) {
    data->state = state;
}

// The login's one network command
static void WifiLogin_OnNetCommand(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    WifiLoginWork *work = arg;

    if (handle == NetHandle_GetOwn()) {
        if (netId != NetSystem_GetNetId()) {
            work->aidMismatch = 1;
        }
    }
}

static void *WifiLogin_GetInfo(void *data) {
    return &sGameType;
}

static int WifiLogin_GetInfoSize(void *data) {
    return sizeof(sGameType);
}

static int WifiLogin_IsSameGame(int gameCommandBase, int beaconCommandBase) {
    if (gameCommandBase == beaconCommandBase) {
        return TRUE;
    }
    return FALSE;
}

static int WifiLogin_GetUserData(void *data) {
    WifiLoginWork *work = data;

    return (int)WifiList_GetMyUserData(GameData_GetWifiList(work->gameData));
}

static int WifiLogin_GetFriendData(void *data) {
    WifiLoginWork *work = data;

    return (int)WifiList_GetFriendData(GameData_GetWifiList(work->gameData), 0);
}

static void WifiLogin_OnFriendCode(int code, int param, void *data) {
    WifiLoginWork *work = data;

    WifiList_MergeFriendRecord(GameData_GetWifiList(work->gameData), code, param);
}

static void WifiLogin_StateWaitMessageEnd(WifiLoginWork *data) {
    if (GFL_WipeIsFinished() && WifiLoginMessage_IsDone(data->msg) && WifiLogin_IsInputPressed(data)) {
        WifiLogin_SetState(data, WifiLogin_StateRunCallback);
    }
}

static void WifiLogin_StateWaitInputThenExit(WifiLoginWork *data) {
    if (WifiLogin_IsInputPressed(data)) {
        WifiLoginMessage_ClearNotice(data->msg);
        if (data->param->displayStyle == WIFILOGIN_DISPLAY_STYLE_PDW_ACCOUNT) {
            WifiLoginMessage_PrintTitle(data->msg, WIFILOGIN_TITLE_MESSAGE);
        }
        if (data->param->buffer != NULL) {
            WifiLogin_SetState(data, WifiLogin_StateStartConnect);
        } else {
            WifiLogin_SetState(data, WifiLogin_StateRunCallback);
        }
    } else {
        WifiLogin_CheckNetError(data);
    }
}

// Goes on once the network is up: tells the player the settings were fixed, or goes to the connection
static void WifiLogin_CheckLoggedIn(WifiLoginWork *data) {
    if (NetState_IsWifiConnecting()) {
        if (data->userDataInvalid) {
            WifiLoginMessage_ClearTitle(data->msg);
            WifiLoginMessage_ClearWindow(data->msg);
            if (isRunningOnDSi()) {
                WifiLoginMessage_PrintNotice(data->msg, WifiError_Text_WiFiUserInformation_4);
            } else {
                WifiLoginMessage_PrintNotice(data->msg, WifiError_Text_WiFiUserInformation_2);
            }
            WifiLogin_SetState(data, WifiLogin_StateWaitInputThenExit);
        } else if (data->param->buffer != NULL) {
            WifiLogin_SetState(data, WifiLogin_StateStartConnect);
        } else {
            WifiLogin_SetState(data, WifiLogin_StateRunCallback);
        }
    } else {
        WifiLogin_CheckNetError(data);
    }
}

// Waits for the user data to be saved
static void WifiLogin_StateWaitSave(WifiLoginWork *data) {
    if (DWCWrapper_IsUserDataDirty()) {
        switch (GameData_UpdateSave(data->gameData)) {
        case SAVE_RESULT_CONTINUE:
        case SAVE_RESULT_LAST:
            return;
        }
        DWCWrapper_ClearUserDataDirty();
    }
    WifiLogin_CheckLoggedIn(data);
}

static void WifiLogin_StateStartSave(WifiLoginWork *data) {
    if (WifiLoginMessage_IsDone(data->msg)) {
        PlayerInfo_InitProfileId(GetGameDataPlayerInfo(data->gameData), WifiList_GetMyGSID(data->wifiList));
        GameData_StartSave(data->gameData);
        data->saved = TRUE;
        WifiLogin_SetState(data, WifiLogin_StateWaitSave);
    }
}

static void WifiLogin_StateWaitMessageThenSave(WifiLoginWork *data) {
    if (WifiLoginMessage_IsDone(data->msg)) {
        if (DWCWrapper_IsUserDataDirty() && !data->saved && data->param->mode != WIFILOGIN_MODE_NO_SAVE) {
            WifiLoginMessage_PrintWaiting(data->msg, WifiError_Text_SavingDontTurnOff);
            WifiLogin_SetState(data, WifiLogin_StateStartSave);
        } else {
            WifiLogin_CheckLoggedIn(data);
        }
    }
}

// Starts the network library for the Wi-Fi connection
static void WifiLogin_StateStartNet(WifiLoginWork *data) {
    if (OS_IsRunOnTwl()) {
        sNetInit.wifiHeapSize = 0x79000;
    } else {
        sNetInit.wifiHeapSize = 0x5e400;
    }
    if (data->param->serviceId == WIFILOGIN_SERVICE_BATTLE_SUBWAY) {
        sNetInit.wifiHeapSize = 0x50000;
    } else if (data->param->serviceId == WIFILOGIN_SERVICE_WIFI_BATTLE_MATCH) {
        sNetInit.wifiHeapSize = 0x6e000;
    }
    if (data->param->serviceId != WIFILOGIN_SERVICE_WIFI_CLUB) {
        sNetInit.getFriendData = NULL;
    }
    sNetInit.gameCommandBase = data->param->serviceId;
    sGameType = data->param->serviceId;
    GFL_NetInit(&sNetInit, NULL, data);
    NetState_StartWifiLogin();
    if (data->param->messageStyle == WIFILOGIN_MESSAGE_STYLE_PDW_ACCOUNT) {
        GFL_NetSetIconScreen(FALSE, data->heapId);
    } else {
        GFL_NetSetIconScreen(TRUE, data->heapId);
    }
    WifiLoginMessage_PrintWaiting(data->msg, WifiError_Text_ConnectingNintendoWiFi);
    WifiLoginDisplay_SetPaletteFlag(data->disp);
    WifiLogin_SetState(data, WifiLogin_StateWaitMessageThenSave);
}

static void WifiLogin_StateWaitConfirmStart(WifiLoginWork *data) {
    if (WifiLoginMessage_IsMenuAnswered(data->menu)) {
        if (WifiLoginMessage_GetMenuAnswer(data->menu) == CONFIRM_DIALOG_RESULT_YES) {
            data->param->result = WIFILOGIN_RESULT_OK;
            WifiLogin_SetState(data, WifiLogin_StateStartNet);
        } else {
            data->param->result = WIFILOGIN_RESULT_FAILED;
            WifiLogin_SetState(data, WifiLogin_StateRunCallback);
        }
        WifiLoginMessage_ClearNotice(data->msg);
        if (data->param->displayStyle == WIFILOGIN_DISPLAY_STYLE_PDW_ACCOUNT) {
            WifiLoginMessage_PrintTitle(data->msg, WIFILOGIN_TITLE_MESSAGE);
        }
        WifiLoginMessage_FreeMenu(data->menu);
        data->menu = NULL;
    }
}

static void WifiLogin_StateWaitConfirmRetry(WifiLoginWork *data) {
    if (WifiLoginMessage_IsMenuAnswered(data->menu)) {
        if (WifiLoginMessage_GetMenuAnswer(data->menu) == CONFIRM_DIALOG_RESULT_YES) {
            data->param->result = WIFILOGIN_RESULT_OK;
            WifiLogin_SetState(data, WifiLogin_StateStartNet);
        } else {
            data->param->result = WIFILOGIN_RESULT_FAILED;
            WifiLogin_SetState(data, WifiLogin_StateRunCallback);
        }
        WifiLoginMessage_ClearNotice(data->msg);
        WifiLoginMessage_ClearWindow(data->msg);
        WifiLoginMessage_FreeMenu(data->menu);
        data->menu = NULL;
        if (data->param->displayStyle == WIFILOGIN_DISPLAY_STYLE_PDW_ACCOUNT) {
            WifiLoginMessage_PrintTitle(data->msg, WIFILOGIN_TITLE_MESSAGE);
        }
    }
}

static void WifiLogin_StateOpenConfirmStart(WifiLoginWork *data) {
    if (GFL_WipeIsFinished() && WifiLoginMessage_IsDone(data->msg)) {
        data->menu = WifiLoginMessage_CreateMenu(data->msg, WIFILOGIN_MENU_LAYOUT_LOW,
                                                 data->param->displayStyle == WIFILOGIN_DISPLAY_STYLE_PDW_ACCOUNT, 0);
        WifiLogin_SetState(data, WifiLogin_StateWaitConfirmStart);
    }
}

static void WifiLogin_StateOpenConfirmError(WifiLoginWork *data) {
    if (GFL_WipeIsFinished()) {
        WifiLoginMessage_ClearTitle(data->msg);
        data->menu = WifiLoginMessage_CreateMenu(data->msg, WIFILOGIN_MENU_LAYOUT_LOW,
                                                 data->param->displayStyle == WIFILOGIN_DISPLAY_STYLE_PDW_ACCOUNT, 0);
        WifiLogin_SetState(data, WifiLogin_StateWaitConfirmRetry);
    }
}

// Stops at a network error and tells the player, returning whether there was one
static BOOL WifiLogin_CheckNetError(WifiLoginWork *data) {
    if (GFL_NetErrorCheck()) {
        switch (NetState_GetErrorInfo()->errorType) {
        case DWC_ETYPE_LIGHT:
        case DWC_ETYPE_SHOW_ERROR:
        case DWC_ETYPE_SHUTDOWN_FM:
        case DWC_ETYPE_SHUTDOWN_GHTTP:
        case DWC_ETYPE_SHUTDOWN_ND:
        case DWC_ETYPE_DISCONNECT:
            WifiLoginMessage_ClearNotice(data->msg);
            WifiLoginMessage_ClearTitle(data->msg);
            WifiLoginMessage_ClearWindow(data->msg);
            GFL_NetErrorShowScreen();
            WifiLoginDisplay_ResetBlend(data->disp);
            if (GFL_NetIsInitialized()) {
                GFL_NetErrorShutdown();
            }
            NetState_ClearWifiError();
            GFL_NetErrorClear();
            NetState_ClearError();
            WifiLoginMessage_PrintNotice(data->msg, WifiError_Text_DisconnectedFromNintendoWi);
            WifiLogin_SetState(data, WifiLogin_StateOpenConfirmError);
            return TRUE;
        case DWC_ETYPE_FATAL:
            GFL_NetErrorAbort();
            break;
        }
    }
    return FALSE;
}

static void WifiLogin_StateOpenYesNumber(WifiLoginWork *data) {
    if (GFL_WipeIsFinished() && WifiLoginMessage_IsDone(data->msg)) {
        data->menu = WifiLoginMessage_CreateMenu(data->msg, WIFILOGIN_MENU_LAYOUT_HIGH,
                                                 data->param->displayStyle == WIFILOGIN_DISPLAY_STYLE_PDW_ACCOUNT, 0);
        WifiLogin_SetState(data, WifiLogin_StateWaitConfirmRetry);
    }
}

static void WifiLogin_StateWaitResetConfirm(WifiLoginWork *data) {
    if (WifiLoginMessage_IsMenuAnswered(data->menu)) {
        if (WifiLoginMessage_GetMenuAnswer(data->menu) == CONFIRM_DIALOG_RESULT_YES) {
            TournamentEntry *entry =
                TournamentBlock_GetEntry(getTournamentBlockAddress(GameData_GetSaveControl(data->gameData)), 0);

            BattleBoxSave_ClearFlags(getBattleBox(GameData_GetSaveControl(data->gameData)), 1);
            TournamentEntry_SetField(entry, TOURNAMENT_FIELD_REGISTRATION_STATE, 5);
            data->param->result = WIFILOGIN_RESULT_OK;
            initWifi(data->wifiList);
            WifiLogin_SetState(data, WifiLogin_StateStartNet);
        } else {
            data->param->result = WIFILOGIN_RESULT_FAILED;
            WifiLogin_SetState(data, WifiLogin_StateCheckStart);
        }
        WifiLoginMessage_ClearNotice(data->msg);
        if (data->param->displayStyle == WIFILOGIN_DISPLAY_STYLE_PDW_ACCOUNT) {
            WifiLoginMessage_PrintTitle(data->msg, WIFILOGIN_TITLE_MESSAGE);
        }
        WifiLoginMessage_FreeMenu(data->menu);
        data->menu = NULL;
    }
}

static void WifiLogin_StateOpenResetConfirm(WifiLoginWork *data) {
    data->menu = WifiLoginMessage_CreateMenu(data->msg, WIFILOGIN_MENU_LAYOUT_LOW,
                                             data->param->displayStyle == WIFILOGIN_DISPLAY_STYLE_PDW_ACCOUNT, 1);
    WifiLogin_SetState(data, WifiLogin_StateWaitResetConfirm);
}

static void WifiLogin_StateWaitProfileConfirm(WifiLoginWork *data) {
    if (WifiLoginMessage_IsMenuAnswered(data->menu)) {
        u8 answer = WifiLoginMessage_GetMenuAnswer(data->menu);

        WifiLoginMessage_ClearNotice(data->msg);
        if (data->param->displayStyle == WIFILOGIN_DISPLAY_STYLE_PDW_ACCOUNT) {
            WifiLoginMessage_PrintTitle(data->msg, WIFILOGIN_TITLE_MESSAGE);
        }
        WifiLoginMessage_FreeMenu(data->menu);
        data->menu = NULL;
        if (answer == CONFIRM_DIALOG_RESULT_YES) {
            TournamentEntry *entry =
                TournamentBlock_GetEntry(getTournamentBlockAddress(GameData_GetSaveControl(data->gameData)), 0);
            u32 field2 = TournamentEntry_GetField(entry, TOURNAMENT_FIELD_CUP_ID);
            u32 field10 = TournamentEntry_GetField(entry, TOURNAMENT_FIELD_REGISTRATION_STATE);

            if (field2 != 0 && field10 >= 1 && field10 <= 4) {
                WifiLoginMessage_ClearTitle(data->msg);
                WifiLoginMessage_PrintNotice(data->msg, WifiError_Text_SureWantUpdateWi);
                WifiLogin_SetState(data, WifiLogin_StateOpenResetConfirm);
                return;
            }
            data->param->result = WIFILOGIN_RESULT_OK;
            initWifi(data->wifiList);
            WifiLogin_SetState(data, WifiLogin_StateStartNet);
        } else {
            data->param->result = WIFILOGIN_RESULT_FAILED;
            WifiLogin_SetState(data, WifiLogin_StateCheckStart);
        }
    }
}

static void WifiLogin_StateOpenProfileConfirm(WifiLoginWork *data) {
    data->menu = WifiLoginMessage_CreateMenu(data->msg, WIFILOGIN_MENU_LAYOUT_LOW,
                                             data->param->displayStyle == WIFILOGIN_DISPLAY_STYLE_PDW_ACCOUNT, 1);
    WifiLogin_SetState(data, WifiLogin_StateWaitProfileConfirm);
}

static void WifiLogin_StateWaitFixConfirm(WifiLoginWork *data) {
    if (WifiLoginMessage_IsMenuAnswered(data->menu)) {
        if (WifiLoginMessage_GetMenuAnswer(data->menu) == CONFIRM_DIALOG_RESULT_YES) {
            data->param->result = WIFILOGIN_RESULT_OK;
            WifiLoginMessage_ClearTitle(data->msg);
            WifiLoginMessage_PrintNotice(data->msg, WifiError_Text_ConnectNintendoWiFi_2);
            WifiLogin_SetState(data, WifiLogin_StateOpenProfileConfirm);
        } else {
            data->param->result = WIFILOGIN_RESULT_FAILED;
            WifiLoginMessage_ClearNotice(data->msg);
            if (data->param->displayStyle == WIFILOGIN_DISPLAY_STYLE_PDW_ACCOUNT) {
                WifiLoginMessage_PrintTitle(data->msg, WIFILOGIN_TITLE_MESSAGE);
            }
            WifiLogin_SetState(data, WifiLogin_StateRunCallback);
        }
        WifiLoginMessage_FreeMenu(data->menu);
        data->menu = NULL;
    }
}

static void WifiLogin_StateOpenFixConfirm(WifiLoginWork *data) {
    data->menu = WifiLoginMessage_CreateMenu(data->msg, WIFILOGIN_MENU_LAYOUT_LOW,
                                             data->param->displayStyle == WIFILOGIN_DISPLAY_STYLE_PDW_ACCOUNT, 1);
    WifiLogin_SetState(data, WifiLogin_StateWaitFixConfirm);
}

static void WifiLogin_StateWaitInputThenFix(WifiLoginWork *data) {
    if (GFL_WipeIsFinished() && WifiLogin_IsInputPressed(data)) {
        WifiLoginMessage_ClearTitle(data->msg);
        if (isRunningOnDSi()) {
            WifiLoginMessage_PrintNotice(data->msg, WifiError_Text_UpdateWiFiUser_2);
        } else {
            WifiLoginMessage_PrintNotice(data->msg, WifiError_Text_UpdateWiFiUser);
        }
        WifiLogin_SetState(data, WifiLogin_StateOpenFixConfirm);
    }
}

// Checks that the console can connect, and what state its settings are in
static void WifiLogin_StateCheckStart(WifiLoginWork *data) {
    if (!isWirelessEnabled()) {
        WifiLoginMessage_ClearTitle(data->msg);
        WifiLoginMessage_PrintNotice(data->msg, WifiError_Text_WirelessCommunicationsTurnedOff);
        data->param->result = WIFILOGIN_RESULT_FAILED;
        WifiLogin_SetState(data, WifiLogin_StateWaitMessageEnd);
        return;
    }
    if (!hasLicenseBeenAccepted()) {
        WifiLoginMessage_ClearTitle(data->msg);
        WifiLoginMessage_PrintNotice(data->msg, WifiError_Text_UseFeatureMustAccept);
        data->param->result = WIFILOGIN_RESULT_FAILED;
        WifiLogin_SetState(data, WifiLogin_StateWaitMessageEnd);
        return;
    }
    if (data->param->mode == WIFILOGIN_MODE_NO_SAVE) {
        WifiLoginMessage_Print(data->msg, WifiError_Text_ConnectNintendoWiFi);
        WifiLogin_SetState(data, WifiLogin_StateOpenYesNumber);
        return;
    }
    if (!DWC_CheckHasProfile(WifiList_GetMyUserData(data->wifiList))) {
        data->userDataInvalid = TRUE;
        WifiLoginMessage_ClearTitle(data->msg);
        if (!isRunningOnDSi()) {
            WifiLoginMessage_PrintNotice(data->msg, WifiError_Text_NintendoWiFiConnection_4);
        } else {
            WifiLoginMessage_PrintNotice(data->msg, WifiError_Text_NintendoWiFiConnection_5);
        }
        WifiLogin_SetState(data, WifiLogin_StateOpenConfirmStart);
        return;
    }
    if (!DWC_CheckValidConsole(WifiList_GetMyUserData(data->wifiList))) {
        data->userDataInvalid = TRUE;
        WifiLoginMessage_ClearTitle(data->msg);
        if (!isRunningOnDSi()) {
            WifiLoginMessage_PrintNotice(data->msg, WifiError_Text_UnableConnectNintendoWi_4);
        } else {
            WifiLoginMessage_PrintNotice(data->msg, WifiError_Text_UnableConnectNintendoWi_5);
        }
        WifiLogin_SetState(data, WifiLogin_StateWaitInputThenFix);
        return;
    }
    if (data->param->mode == WIFILOGIN_MODE_RETRY) {
        WifiLoginMessage_ClearTitle(data->msg);
        WifiLoginMessage_PrintNotice(data->msg, WifiError_Text_DisconnectedFromNintendoWi);
        WifiLogin_SetState(data, WifiLogin_StateOpenConfirmError);
    } else {
        WifiLoginMessage_Print(data->msg, WifiError_Text_ConnectNintendoWiFi);
        WifiLogin_SetState(data, WifiLogin_StateOpenYesNumber);
    }
}

static void WifiLogin_StateWaitFadeOut(WifiLoginWork *data) {
    if (GFL_WipeIsFinished()) {
        WifiLogin_SetState(data, NULL);
    }
}

// Calls the caller's callback until it is done, then fades out
static void WifiLogin_StateRunCallback(WifiLoginWork *data) {
    if (data->param->callback != NULL && data->param->result == WIFILOGIN_RESULT_OK) {
        int status = data->param->callback(data->msg, data->param->callbackData);

        if (status == WIFILOGIN_CALLBACK_RUNNING) {
            return;
        }
        switch (status) {
        case WIFILOGIN_CALLBACK_DONE:
            data->param->result = WIFILOGIN_RESULT_OK;
            WifiLogin_SetState(data, WifiLogin_StateStartFadeOut);
            break;
        case WIFILOGIN_CALLBACK_ERROR:
            data->param->result = WIFILOGIN_RESULT_FAILED;
            WifiLoginMessage_ClearNotice(data->msg);
            WifiLoginMessage_ClearTitle(data->msg);
            WifiLoginMessage_ClearWindow(data->msg);
            if (GFL_NetIsInitialized()) {
                GFL_NetErrorShutdown();
            }
            NetState_ClearWifiError();
            GFL_NetErrorClear();
            NetState_ClearError();
            WifiLoginMessage_PrintNotice(data->msg, WifiError_Text_DisconnectedFromNintendoWi);
            WifiLogin_SetState(data, WifiLogin_StateOpenConfirmError);
            break;
        }
        return;
    }
    WifiLogin_SetState(data, WifiLogin_StateStartFadeOut);
}

static void WifiLogin_StateStartFadeOut(WifiLoginWork *data) {
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_BLACK, 6, 1, data->heapId);
    if (data->param->displayStyle == WIFILOGIN_DISPLAY_STYLE_PDW_ACCOUNT && data->param->keepBgm == 0) {
        GFL_SoundBGMFadeOut(8);
    }
    WifiLogin_SetState(data, WifiLogin_StateWaitFadeOut);
}

// Connects to the Nintendo Wi-Fi Connection
static void WifiLogin_StateConnect(WifiLoginWork *data) {
    if (!WifiLogin_CheckNetError(data)) {
        if (DWC_SVLGetTokenAsync("", data->param->buffer)) {
            WifiLogin_SetState(data, WifiLogin_StateWaitConnect);
        } else {
            WifiLogin_CheckNetError(data);
        }
    }
}

static void WifiLogin_StateStartConnect(WifiLoginWork *data) {
    WifiLogin_SetState(data, WifiLogin_StateConnect);
}

static void WifiLogin_StateWaitConnect(WifiLoginWork *data) {
    if (!WifiLogin_CheckNetError(data)) {
        int connection = DWC_SVLProcess();

        if (connection == DWC_SVL_STATE_SUCCESS) {
            WifiLogin_SetState(data, WifiLogin_StateRunCallback);
        } else if (connection == DWC_SVL_STATE_ERROR || connection == DWC_SVL_STATE_DIRTY ||
                   connection == DWC_SVL_STATE_CANCELED) {
            WifiLogin_CheckNetError(data);
        }
    }
}

static BOOL WifiLoginProc_Init(GameProc *proc, u32 *state, void *param, void *data) {
    WifiLoginParam *loginParam = param;
    WifiLoginWork *work;

    GFL_ASSERT_MESSAGE(loginParam->serviceId != WIFILOGIN_SERVICE_NONE,
                       "\x83\x51\x81\x5b\x83\x80\x83\x54\x81\x5b\x83\x72\x83\x58ID\x82\xf0\x93\xfc"
                       "\x82\xea\x82\xc4\x82\xad\x82\xbe\x82\xb3\x82\xa2\n");
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_WIFI_LOGIN, 0x18000);
    work = GFL_ProcInitSubsystem(proc, sizeof(WifiLoginWork), HEAPID_WIFI_LOGIN);
    MI_CpuFill8(work, 0, sizeof(WifiLoginWork));
    work->heapId = HEAPID_WIFI_LOGIN;
    work->gameData = loginParam->gameData;
    work->disp = WifiLoginDisplay_Create(work->heapId, loginParam->displayStyle, loginParam->messageStyle);
    work->msg = WifiLoginMessage_Create(work->heapId, TEXT_BANK_WIFI_ERROR, loginParam->messageStyle);
    work->save = GameData_GetSaveControl(loginParam->gameData);
    work->wifiList = GameData_GetWifiList(loginParam->gameData);
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_BLACK, 6, 1, work->heapId);
    work->param = loginParam;
    if (GFL_NetIsInitialized()) {
        NetState_ClearWifiError();
        NetState_ClearError();
        GFL_NetErrorShutdown();
        GFL_NetErrorClear();
    }
    WifiLogin_SetState(work, WifiLogin_StateCheckStart);
    if (work->param->displayStyle == WIFILOGIN_DISPLAY_STYLE_PDW_ACCOUNT) {
        WifiLoginMessage_PrintTitle(work->msg, WIFILOGIN_TITLE_MESSAGE);
        if (work->param->keepBgm == 0) {
            GFL_SoundBGMPlay(SEQ_BGM_WIFI_ACCESS, SND_CHANNEL_MASK_ALL);
        }
    } else if (work->param->keepBgm == 0) {
        GFL_SoundBGMPlay(SEQ_BGM_GAME_SYNC, SND_CHANNEL_MASK_ALL);
    }
    return TRUE;
}

static BOOL WifiLoginProc_Main(GameProc *proc, u32 *state, void *param, void *data) {
    WifiLoginWork *work = data;
    BOOL done = TRUE;

    WifiLoginDisplay_Main(work->disp);
    WifiLoginMessage_Update(work->msg);
    if (work->state != NULL) {
        work->state(work);
        done = FALSE;
    }
    if (work->menu != NULL) {
        WifiLoginMessage_UpdateMenu(work->menu);
    }
    return done;
}

static BOOL WifiLoginProc_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    WifiLoginWork *work = data;

    GFL_BGSystemReleaseBG(7);
    WifiLoginMessage_Free(work->msg);
    WifiLoginDisplay_Free(work->disp);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_WIFI_LOGIN);
    return TRUE;
}
