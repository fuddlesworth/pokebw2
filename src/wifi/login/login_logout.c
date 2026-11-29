// wifilogout.c, in overlay 190: the process that logs out of the Nintendo Wi-Fi Connection. The ROM has no file name
// for it, so it is named after its process (our name)

#include "types.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_state.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_bmp_menu.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"
#include "text/system/wifi_error.h"
#include "wifi/login/login.h"
#include "wifi/login/login_display.h"
#include "wifi/login/login_message.h"

typedef struct WifiLogoutWork WifiLogoutWork;
typedef void (*WifiLogoutStateFunction)(WifiLogoutWork *work);

struct WifiLogoutWork {
    // The yes/no menu, which the logout never opens
    WifiLoginMessageMenu *menu;
    WifiLoginDisplay *disp;
    WifiLoginMessage *msg;
    WifiLogoutStateFunction state;
    WifiLogoutParam *param;
    HeapID heapId;
    // Set by the network library's callback once the connection is closed
    BOOL disconnected;
    u8 padding1C[4];
};

static void WifiLogout_SetState(WifiLogoutWork *work, WifiLogoutStateFunction state);
static void WifiLogout_ChangeState(WifiLogoutWork *work, WifiLogoutStateFunction state, int line);
static BOOL WifiLogout_RunState(WifiLogoutWork *work);
static void WifiLogout_StateStartFadeIn(WifiLogoutWork *work);
static void WifiLogout_StateWaitFadeIn(WifiLogoutWork *work);
static void WifiLogout_StatePrintDisconnecting(WifiLogoutWork *work);
static void WifiLogout_StateWaitDisconnecting(WifiLogoutWork *work);
static void WifiLogout_StateDisconnect(WifiLogoutWork *work);
static void WifiLogout_StateWaitDisconnected(WifiLogoutWork *work);
static void WifiLogout_StatePrintDisconnected(WifiLogoutWork *work);
static void WifiLogout_StateWaitDisconnectedMessage(WifiLogoutWork *work);
static void WifiLogout_StateStartFadeOut(WifiLogoutWork *work);
static void WifiLogout_StateWaitFadeOut(WifiLogoutWork *work);
static void WifiLogout_OnDisconnected(void *work);
static BOOL WifiLogoutProc_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL WifiLogoutProc_Main(GameProc *proc, u32 *state, void *param, void *work);
static BOOL WifiLogoutProc_Exit(GameProc *proc, u32 *state, void *param, void *work);

const GameProcFunctions WIFILOGOUT_PROC_FUNCTIONS = {
    WifiLogoutProc_Init,
    WifiLogoutProc_Main,
    WifiLogoutProc_Exit,
};

static BOOL WifiLogoutProc_Init(GameProc *proc, u32 *state, void *param, void *data) {
    WifiLogoutParam *logoutParam = param;
    WifiLogoutWork *work;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_WIFI_LOGOUT, 0x18000);
    work = GFL_ProcInitSubsystem(proc, sizeof(WifiLogoutWork), HEAPID_WIFI_LOGOUT);
    MI_CpuFill8(work, 0, sizeof(WifiLogoutWork));
    work->param = logoutParam;
    work->heapId = HEAPID_WIFI_LOGOUT;
    if (logoutParam->wipeFlags == 0) {
        logoutParam->wipeFlags = 6;
    }
    work->disp = WifiLoginDisplay_Create(work->heapId, logoutParam->displayStyle, logoutParam->messageStyle);
    work->msg = WifiLoginMessage_Create(work->heapId, TEXT_BANK_WIFI_ERROR, logoutParam->messageStyle);
    WifiLogout_ChangeState(work, WifiLogout_StateStartFadeIn, 173);
    if (logoutParam->displayStyle == WIFILOGIN_DISPLAY_STYLE_PDW_ACCOUNT) {
        WifiLoginMessage_PrintTitle(work->msg, WifiError_Text_DisconnectFromNintendoWfc);
        if (logoutParam->keepBgm == 0) {
            GFL_SoundBGMPlay(SEQ_BGM_WIFI_ACCESS, SND_CHANNEL_MASK_ALL);
        }
    }
    if (logoutParam->messageStyle == WIFILOGIN_MESSAGE_STYLE_PDW_ACCOUNT) {
        GFL_NetSetIconScreen(FALSE, work->heapId);
    } else {
        GFL_NetSetIconScreen(TRUE, work->heapId);
    }
    return TRUE;
}

static BOOL WifiLogoutProc_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    WifiLogoutParam *logoutParam = param;
    WifiLogoutWork *work = data;

    if (logoutParam->displayStyle == WIFILOGIN_DISPLAY_STYLE_PDW_ACCOUNT) {
        WifiLoginMessage_ClearTitle(work->msg);
    }
    WifiLoginMessage_Free(work->msg);
    WifiLoginDisplay_Free(work->disp);
    GFL_NetErrorClear();
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_WIFI_LOGOUT);
    return TRUE;
}

static BOOL WifiLogoutProc_Main(GameProc *proc, u32 *state, void *param, void *data) {
    WifiLogoutWork *work = data;
    BOOL done;

    if (work->menu != NULL) {
        WifiLoginMessage_UpdateMenu(work->menu);
    }
    WifiLoginDisplay_Main(work->disp);
    WifiLoginMessage_Update(work->msg);
    done = FALSE;
    if (WifiLogout_RunState(work)) {
        done = TRUE;
    }
    return done;
}

static void WifiLogout_SetState(WifiLogoutWork *data, WifiLogoutStateFunction state) {
    data->state = state;
}

// Every state change gives the line it is on
static void WifiLogout_ChangeState(WifiLogoutWork *data, WifiLogoutStateFunction state, int line) {
    WifiLogout_SetState(data, state);
}

// Runs the state, returning whether it has ended
static BOOL WifiLogout_RunState(WifiLogoutWork *data) {
    if (data->state != NULL) {
        data->state(data);
        return FALSE;
    }
    return TRUE;
}

static void WifiLogout_StateStartFadeIn(WifiLogoutWork *data) {
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN,
                (data->param->wipeFlags & 8) ? WIPE_COLOR_WHITE : WIPE_COLOR_BLACK, 6, 1, data->heapId);
    WifiLogout_ChangeState(data, WifiLogout_StateWaitFadeIn, 352);
}

static void WifiLogout_StateWaitFadeIn(WifiLogoutWork *data) {
    if (GFL_WipeIsFinished()) {
        WifiLogout_ChangeState(data, WifiLogout_StatePrintDisconnecting, 366);
    }
}

static void WifiLogout_StatePrintDisconnecting(WifiLogoutWork *data) {
    WifiLoginMessage_PrintWaiting(data->msg, WifiError_Text_DisconnectingFromNintendoWi);
    WifiLogout_ChangeState(data, WifiLogout_StateWaitDisconnecting, 409);
}

static void WifiLogout_StateWaitDisconnecting(WifiLogoutWork *data) {
    if (WifiLoginMessage_IsDone(data->msg)) {
        WifiLogout_ChangeState(data, WifiLogout_StateDisconnect, 423);
    }
}

static void WifiLogout_StateDisconnect(WifiLogoutWork *data) {
    if (GFL_NetErrorCheck()) {
        GFL_NetCancelEnd();
        GFL_NetIwFree();
        NetState_ClearError();
        NetState_ClearWifiError();
        GFL_NetErrorClear();
    }
    if (GFL_NetIsEnded()) {
        WifiLogout_ChangeState(data, WifiLogout_StatePrintDisconnected, 452);
    } else if (GFL_NetExit(WifiLogout_OnDisconnected)) {
        WifiLogout_ChangeState(data, WifiLogout_StateWaitDisconnected, 460);
    }
}

static void WifiLogout_StateWaitDisconnected(WifiLogoutWork *data) {
    if (data->disconnected) {
        WifiLogout_ChangeState(data, WifiLogout_StatePrintDisconnected, 477);
    }
}

static void WifiLogout_StatePrintDisconnected(WifiLogoutWork *data) {
    WifiLoginMessage_PrintWaiting(data->msg, WifiError_Text_HaveBeenDisconnectedFrom);
    WifiLogout_ChangeState(data, WifiLogout_StateWaitDisconnectedMessage, 491);
}

static void WifiLogout_StateWaitDisconnectedMessage(WifiLogoutWork *data) {
    if (WifiLoginMessage_IsDone(data->msg)) {
        WifiLogout_ChangeState(data, WifiLogout_StateStartFadeOut, 505);
    }
}

static void WifiLogout_StateStartFadeOut(WifiLogoutWork *data) {
    u32 color = (data->param->wipeFlags & 0x10) ? WIPE_COLOR_WHITE : WIPE_COLOR_BLACK;

    if (data->param->keepBgm == 0) {
        GFL_SoundBGMFadeOut(6);
    }
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, color, 6, 1, data->heapId);
    WifiLogout_ChangeState(data, WifiLogout_StateWaitFadeOut, 536);
}

static void WifiLogout_StateWaitFadeOut(WifiLogoutWork *data) {
    if (GFL_WipeIsFinished()) {
        WifiLogout_ChangeState(data, NULL, 550);
    }
}

static void WifiLogout_OnDisconnected(void *data) {
    WifiLogoutWork *work = data;

    work->disconnected = TRUE;
}
