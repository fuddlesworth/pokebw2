// The ROM names this file worldtrade_enter.c.
#include "types.h"
#include "communication/world_trade/world_trade_local.h"
#include "constants/sound.h"
#include "dpw/dpw_tr.h"
#include "dwc/dwc.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "system/game/game_system.h"
#include "system/net/net_wifi_list.h"
#include "system/player/player_my_status.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_word_set.h"
#include "wifi/device/device_dpw_profile.h"
#include "wifi/login/login.h"
#include "wifi/login/login_message.h"

// Internet/server/profile polling helper results; these are not WifiLogin callback results.
enum {
    ENTER_RESULT_WAIT = 0,
    ENTER_RESULT_OK = 1,
    ENTER_RESULT_FAILED = 2,
};

// Error shutdown steps; the following default step waits before finishing.
enum {
    ENTER_ERROR_BEGIN = 0,
    ENTER_ERROR_WAIT_MESSAGE = 1,
    ENTER_ERROR_AFTER_MESSAGE = 2,
    ENTER_ERROR_SHUTDOWN = 3,
};

// The Global Trade Station's connection screen: logging in to Nintendo Wi-Fi Connection and the trade server, and
// logging out, through the Wi-Fi login proc; and the text printing the other screens share. The names are ours,
// guessed

// The connection screen's steps
enum {
    ENTER_START,
    ENTER_END,
    ENTER_WIFI_LOGIN,
    ENTER_WIFI_LOGIN_WAIT,
    ENTER_WIFI_LOGOUT,
    ENTER_WIFI_LOGOUT_WAIT,
};

// The steps of the login that the Wi-Fi login proc calls back for
enum {
    LOGIN_INTERNET_CONNECT,
    LOGIN_INTERNET_CONNECT_WAIT,
    LOGIN_DPW_TRAINER_INIT,
    LOGIN_SERVER_START,
    LOGIN_SERVER_RESULT,
    LOGIN_PROFILE_START,
    LOGIN_PROFILE_RESULT,
    LOGIN_SERVER_ERROR_PRINT,
    LOGIN_SERVER_ERROR_WAIT,
    LOGIN_END,
};

// The library's results are 0 to 2 for the server's state and negative for its errors. -5000 to -5005 are this
// file's, for the profile's errors

// The frames to wait for the server before giving up
#define SERVER_TIMEOUT (30 * 60 * 2)

static void Enter_InitWork(WorldTradeWork *wk);
static void Enter_FreeWork(WorldTradeWork *wk);
static int Enter_Start(WorldTradeWork *wk);
static int Enter_InternetConnect(WorldTradeWork *wk);
static int Enter_InternetConnectWait(WorldTradeWork *wk);
static int Enter_DpwTrainerInit(WorldTradeWork *wk);
static int Enter_ServerStart(WorldTradeWork *wk);
static int Enter_ServerResult(WorldTradeWork *wk);
static int Enter_ProfileStart(WorldTradeWork *wk);
static int Enter_ProfileResult(WorldTradeWork *wk);
static int Enter_WifiConnectionLogin(WorldTradeWork *wk);
static int Enter_WifiConnectionLoginWait(WorldTradeWork *wk);
static int Enter_WifiConnectionLogout(WorldTradeWork *wk);
static int Enter_WifiConnectionLogoutWait(WorldTradeWork *wk);
static int Enter_LoginCallback(void *messageWork, void *data);
static int Enter_LogoutCallback(void *messageWork, void *data);
static int Enter_End(WorldTradeWork *wk);
static int Enter_ServerErrorPrint(WorldTradeWork *wk, WifiLoginMessage *messageWork);
static int Enter_ServerErrorWait(WorldTradeWork *wk, WifiLoginMessage *messageWork);
static void Enter_MessagePrintCore(WorldTradeWork *wk, MsgData *messageManager, int messageNumber, int wait, u16 dat,
                                   int stream);
static int Enter_PrintCommonFunction(BmpWin *win, StrBuf *str, int x, int flag, u16 color, int font,
                                     WorldTradePrint *print);

static int (*sEnterFunctionTable[])(WorldTradeWork *wk) = {
    Enter_Start,
    Enter_End,
    Enter_WifiConnectionLogin,
    Enter_WifiConnectionLoginWait,
    Enter_WifiConnectionLogout,
    Enter_WifiConnectionLogoutWait,
};

int WorldTrade_Enter_Init(WorldTradeWork *wk, int seq) {
    WorldTrade_ExitGraphics(wk);
    Enter_InitWork(wk);
    GX_SetDispSelect(GX_DISP_SELECT_SUB_MAIN);

    switch (wk->subProcessMode) {
    case WT_MODE_LOGIN:
    case WT_MODE_RELOGIN:
        wk->subprocessSequence = ENTER_WIFI_LOGIN;
        break;
    case WT_MODE_LOGOUT:
        wk->subprocessSequence = ENTER_WIFI_LOGOUT;
        break;
    }
    return WT_SEQUENCE_FADEIN;
}

int WorldTrade_Enter_Main(WorldTradeWork *wk, int seq) {
    int oldSequence = wk->subprocessSequence;
    int ret = sEnterFunctionTable[oldSequence](wk);

    if (oldSequence != wk->subprocessSequence) {
        wk->localSequence = 0;
        wk->localWait = 0;
    }
    return ret;
}

int WorldTrade_Enter_End(WorldTradeWork *wk, int seq) {
    Enter_FreeWork(wk);
    WorldTrade_InitGraphics(wk);
    WorldTrade_SubProcessUpdate(wk);
    if (wk->subProcess == WORLDTRADE_ENTER) {
        return WT_SEQUENCE_OUT;
    }
    return WT_SEQUENCE_INIT;
}

static void Enter_InitWork(WorldTradeWork *wk) {
}

static void Enter_FreeWork(WorldTradeWork *wk) {
}

static int Enter_Start(WorldTradeWork *wk) {
    GFL_SoundBGMPlay(SEQ_BGM_GTS, SND_CHANNEL_MASK_ALL);
    wk->subprocessSequence = ENTER_END;
    wk->boxSearchFlag = 1;
    wk->openingFlag = 0;
    WorldTrade_SubProcessChange(wk, WORLDTRADE_TITLE, 0);
    return WT_SEQUENCE_MAIN;
}

static int Enter_InternetConnect(WorldTradeWork *wk) {
    DWC_NASLoginAsync();
    return TRUE;
}

static int Enter_InternetConnectWait(WorldTradeWork *wk) {
    switch (DWC_NASLoginProcess()) {
    case DWC_NASLOGIN_STATE_SUCCESS:
        return ENTER_RESULT_OK;
    case DWC_NASLOGIN_STATE_DIRTY:
    case DWC_NASLOGIN_STATE_ERROR:
    case DWC_NASLOGIN_STATE_CANCELED:
        return ENTER_RESULT_FAILED;
    }
    return ENTER_RESULT_WAIT;
}

static int Enter_DpwTrainerInit(WorldTradeWork *wk) {
    void *userData = WifiList_GetMyUserData(wk->param->wifilist);
    s32 pid;

    PlayerInfo_InitProfileId(wk->param->mystatus, WifiList_GetMyGSID(wk->param->wifilist));
    pid = PlayerInfo_GetProfileId(wk->param->mystatus);
    DpwTr_Init(pid, DWC_CreateFriendKey(userData), 0);
    return TRUE;
}

static int Enter_ServerStart(WorldTradeWork *wk) {
    DpwTr_GetServerState();
    wk->timeoutCount = 0;
    return TRUE;
}

static int Enter_ServerResult(WorldTradeWork *wk) {
    s32 result;

    DpwTr_Process();
    if (DpwTr_IsFinished()) {
        result = DpwTr_GetResult();
        wk->timeoutCount = 0;
        switch (result) {
        case 0:
            return ENTER_RESULT_OK;
        case 1:
            WorldTrade_TimeIconDel(wk);
            wk->connectErrorNumber = result;
            return ENTER_RESULT_FAILED;
        case 2:
        case DPW_TR_RESULT_CROWDED:
            WorldTrade_TimeIconDel(wk);
            wk->connectErrorNumber = result;
            return ENTER_RESULT_FAILED;
        case DPW_TR_RESULT_CANCELED:
        case -15:
            WorldTrade_TimeIconDel(wk);
            wk->connectErrorNumber = result;
            return ENTER_RESULT_FAILED;
        case DPW_TR_RESULT_SERVER_MAINTENANCE:
        case -14:
            WorldTrade_TimeIconDel(wk);
            wk->connectErrorNumber = result;
            return ENTER_RESULT_FAILED;
        case DPW_TR_RESULT_ALREADY_TRADED:
        case DPW_TR_RESULT_NOT_FOUND:
        case DPW_TR_RESULT_ALREADY_DEPOSITED:
        case -6:
        case -7:
        case -8:
        case -9:
        case -10:
        case -11:
        case DPW_TR_RESULT_ERROR:
        default:
            WorldTrade_TimeIconDel(wk);
            WorldTrade_ShowFatalError(wk);
            break;
        }
    } else if (++wk->timeoutCount == SERVER_TIMEOUT) {
        WorldTrade_ShowFatalError(wk);
    }
    return ENTER_RESULT_WAIT;
}

static int Enter_ProfileStart(WorldTradeWork *wk) {
    DpwProfile_Fill(&wk->dcProfile, wk->param->mystatus);
    DpwTr_SetProfile(&wk->dcProfile, &wk->dcProfileResult);
    wk->timeoutCount = 0;
    return TRUE;
}

static int Enter_ProfileResult(WorldTradeWork *wk) {
    s32 result;

    DpwTr_Process();
    if (DpwTr_IsFinished()) {
        result = DpwTr_GetResult();
        wk->timeoutCount = 0;
        switch (result) {
        case 0:
            switch (wk->dcProfileResult.code) {
            case 0:
                switch (wk->dcProfileResult.mailAddrAuthResult) {
                case 0:
                    WorldTrade_SubProcessChange(wk, WORLDTRADE_TITLE, 0);
                    return ENTER_RESULT_OK;
                case 3:
                    wk->connectErrorNumber = -5003;
                    return ENTER_RESULT_FAILED;
                case 1:
                    wk->connectErrorNumber = -5000;
                    return ENTER_RESULT_FAILED;
                case 2:
                    wk->connectErrorNumber = -5001;
                    return ENTER_RESULT_FAILED;
                default:
                    WorldTrade_ShowFatalError(wk);
                    break;
                }
                break;
            case 1:
                wk->connectErrorNumber = -5004;
                return ENTER_RESULT_FAILED;
            case 2:
                wk->connectErrorNumber = -5005;
                return ENTER_RESULT_FAILED;
            default:
                WorldTrade_TimeIconDel(wk);
                WorldTrade_ShowFatalError(wk);
                break;
            }
            break;
        case 1:
            WorldTrade_TimeIconDel(wk);
            wk->connectErrorNumber = result;
            return ENTER_RESULT_FAILED;
        case 2:
        case DPW_TR_RESULT_CROWDED:
            WorldTrade_TimeIconDel(wk);
            wk->connectErrorNumber = result;
            return ENTER_RESULT_FAILED;
        case DPW_TR_RESULT_CANCELED:
        case -15:
            WorldTrade_TimeIconDel(wk);
            wk->connectErrorNumber = result;
            return ENTER_RESULT_FAILED;
        case DPW_TR_RESULT_SERVER_MAINTENANCE:
        case -14:
            WorldTrade_TimeIconDel(wk);
            wk->connectErrorNumber = result;
            return ENTER_RESULT_FAILED;
        case DPW_TR_RESULT_ALREADY_TRADED:
        case DPW_TR_RESULT_NOT_FOUND:
        case DPW_TR_RESULT_ALREADY_DEPOSITED:
        case -6:
        case -7:
        case -8:
        case -9:
        case -10:
        case -11:
        case DPW_TR_RESULT_ERROR:
        default:
            WorldTrade_TimeIconDel(wk);
            WorldTrade_ShowFatalError(wk);
            break;
        }
    } else if (++wk->timeoutCount == SERVER_TIMEOUT) {
        WorldTrade_ShowFatalError(wk);
    }
    return ENTER_RESULT_WAIT;
}

static int Enter_WifiConnectionLogin(WorldTradeWork *wk) {
    WifiLoginParam *param;

    wk->subProcParam = GFL_HeapAllocate(HEAPID_WORLDTRADE, sizeof(WifiLoginParam), FALSE, "worldtrade_enter.c", 611);
    MI_CpuFill8(wk->subProcParam, 0, sizeof(WifiLoginParam));
    param = wk->subProcParam;
    param->gameData = GSYS_GetGameData(wk->param->gsys);
    param->displayStyle = WIFILOGIN_DISPLAY_STYLE_PDW_ACCOUNT;
    param->messageStyle = WIFILOGIN_MESSAGE_STYLE_GAME_SYNC;
    param->buffer = wk->wifiLoginBuffer;
    param->serviceId = WIFILOGIN_SERVICE_GTS;
    param->callback = Enter_LoginCallback;
    param->callbackData = wk;
    wk->loginSequence = LOGIN_INTERNET_CONNECT;
    if (wk->subProcessMode == WT_MODE_RELOGIN) {
        param->mode = WIFILOGIN_MODE_RETRY;
    } else {
        param->mode = WIFILOGIN_MODE_NORMAL;
    }
    QueueGameProc(wk->procManager, OVERLAY_WIFILOGIN, &WIFILOGIN_PROC_FUNCTIONS, wk->subProcParam);
    GFL_NetErrShow(0);
    wk->subprocessSequence = ENTER_WIFI_LOGIN_WAIT;
    return WT_SEQUENCE_MAIN;
}

static int Enter_WifiConnectionLoginWait(WorldTradeWork *wk) {
    WifiLoginParam *param = wk->subProcParam;

    if (!wk->procResult) {
        switch (param->result) {
        case WIFILOGIN_RESULT_OK:
            wk->subprocessSequence = ENTER_START;
            break;
        case WIFILOGIN_RESULT_FAILED:
            WorldTrade_SubProcessChange(wk, WORLDTRADE_ENTER, 0);
            wk->subprocessSequence = ENTER_END;
            break;
        }
        GFL_HeapFree(wk->subProcParam);
    }
    return WT_SEQUENCE_MAIN;
}

static int Enter_WifiConnectionLogout(WorldTradeWork *wk) {
    WifiLogoutParam *param;

    wk->subProcParam = GFL_HeapAllocate(HEAPID_WORLDTRADE, sizeof(WifiLogoutParam), FALSE, "worldtrade_enter.c", 689);
    MI_CpuFill8(wk->subProcParam, 0, sizeof(WifiLogoutParam));
    param = wk->subProcParam;
    param->gameData = GSYS_GetGameData(wk->param->gsys);
    param->displayStyle = WIFILOGIN_DISPLAY_STYLE_PDW_ACCOUNT;
    param->messageStyle = WIFILOGIN_MESSAGE_STYLE_GAME_SYNC;
    // The header's types for the callback and its data
    param->callback = (u32)Enter_LogoutCallback;
    param->callbackData = (u32)wk;
    QueueGameProc(wk->procManager, OVERLAY_WIFILOGIN, &WIFILOGOUT_PROC_FUNCTIONS, wk->subProcParam);
    wk->subprocessSequence = ENTER_WIFI_LOGOUT_WAIT;
    GFL_NetErrShow(0);
    return WT_SEQUENCE_MAIN;
}

static int Enter_WifiConnectionLogoutWait(WorldTradeWork *wk) {
    if (!wk->procResult) {
        GFL_HeapFree(wk->subProcParam);
        WorldTrade_SubProcessChange(wk, WORLDTRADE_ENTER, 0);
        wk->subprocessSequence = ENTER_END;
    }
    return WT_SEQUENCE_MAIN;
}

static int Enter_LoginCallback(void *messageWork, void *data) {
    WorldTradeWork *wk = data;

    switch (wk->loginSequence) {
    case LOGIN_INTERNET_CONNECT:
        if (Enter_InternetConnect(wk)) {
            wk->loginSequence++;
        }
        break;
    case LOGIN_INTERNET_CONNECT_WAIT:
        switch (Enter_InternetConnectWait(wk)) {
        case ENTER_RESULT_OK:
            wk->loginSequence++;
            break;
        case ENTER_RESULT_FAILED:
            wk->loginSequence = LOGIN_END;
            break;
        }
        break;
    case LOGIN_DPW_TRAINER_INIT:
        if (Enter_DpwTrainerInit(wk)) {
            wk->loginSequence++;
        }
        break;
    case LOGIN_SERVER_START:
        if (Enter_ServerStart(wk)) {
            wk->loginSequence++;
        }
        break;
    case LOGIN_SERVER_RESULT:
        switch (Enter_ServerResult(wk)) {
        case ENTER_RESULT_OK:
            wk->loginSequence++;
            break;
        case ENTER_RESULT_FAILED:
            wk->loginSequence = LOGIN_SERVER_ERROR_PRINT;
            break;
        }
        break;
    case LOGIN_PROFILE_START:
        if (Enter_ProfileStart(wk)) {
            wk->loginSequence++;
        }
        break;
    case LOGIN_PROFILE_RESULT:
        switch (Enter_ProfileResult(wk)) {
        case ENTER_RESULT_OK:
            wk->loginSequence = LOGIN_INTERNET_CONNECT;
            return WIFILOGIN_CALLBACK_DONE;
        case ENTER_RESULT_FAILED:
            wk->loginSequence = LOGIN_SERVER_ERROR_PRINT;
            break;
        }
        break;
    case LOGIN_SERVER_ERROR_PRINT:
        if (Enter_ServerErrorPrint(wk, messageWork)) {
            wk->loginSequence++;
        }
        break;
    case LOGIN_SERVER_ERROR_WAIT:
        if (Enter_ServerErrorWait(wk, messageWork)) {
            wk->loginSequence++;
        }
        break;
    case LOGIN_END:
        wk->loginSequence = LOGIN_INTERNET_CONNECT;
        return WIFILOGIN_CALLBACK_ERROR;
    }
    return WIFILOGIN_CALLBACK_RUNNING;
}

static int Enter_LogoutCallback(void *messageWork, void *data) {
    DpwTr_End();
    return WIFILOGIN_CALLBACK_DONE;
}

static int Enter_End(WorldTradeWork *wk) {
    WorldTrade_TimeIconDel(wk);
    wk->subprocessSequence = ENTER_START;
    wk->subOutFlag = 1;
    return WT_SEQUENCE_FADEOUT;
}

static int Enter_ServerErrorPrint(WorldTradeWork *wk, WifiLoginMessage *messageWork) {
    int messageNumber;

    switch (wk->connectErrorNumber) {
    case 1:
        messageNumber = 0xa6;
        break;
    case 2:
        messageNumber = 0xa7;
        break;
    case DPW_TR_RESULT_CROWDED:
        messageNumber = 0x9d;
        break;
    case DPW_TR_RESULT_SERVER_MAINTENANCE:
        messageNumber = 0xa9;
        break;
    case DPW_TR_RESULT_ALREADY_TRADED:
        messageNumber = 0xa2;
        break;
    case DPW_TR_RESULT_NOT_FOUND:
        messageNumber = 0xa4;
        break;
    case -5:
        messageNumber = 0xa3;
        break;
    case -6:
        messageNumber = 0x1b;
        break;
    case -7:
        messageNumber = 0x1c;
        break;
    case -8:
        messageNumber = 0x1d;
        break;
    case -9:
        messageNumber = 0x1e;
        break;
    case -10:
        messageNumber = 0x1f;
        break;
    case -11:
        messageNumber = 0x20;
        break;
    case DPW_TR_RESULT_CANCELED:
        messageNumber = 0xa0;
        break;
    case DPW_TR_RESULT_ERROR:
        messageNumber = 0xa5;
        break;
    case -14:
        messageNumber = 0xaa;
        break;
    case -15:
        messageNumber = 0xa1;
        break;
    default:
        messageNumber = 0x9f;
        break;
    }
    WifiLoginMessage_PrintFrom(messageWork, wk->messageManager, messageNumber);
    wk->localSequence = ENTER_ERROR_BEGIN;
    return TRUE;
}

static int Enter_ServerErrorWait(WorldTradeWork *wk, WifiLoginMessage *messageWork) {
    switch (wk->localSequence) {
    case ENTER_ERROR_BEGIN:
        wk->localSequence++;
        break;
    case ENTER_ERROR_WAIT_MESSAGE:
        if (WifiLoginMessage_IsDone(messageWork)) {
            wk->localSequence++;
        }
        break;
    case ENTER_ERROR_AFTER_MESSAGE:
        wk->localSequence++;
        break;
    case ENTER_ERROR_SHUTDOWN:
        DpwTr_End();
        DWC_ShutdownFriendsMatch();
        DWC_CleanupInet();
        wk->localSequence++;
        break;
    default:
        wk->localWait++;
        if (wk->localWait > 60) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

void Enter_MessagePrint(WorldTradeWork *wk, MsgData *messageManager, int messageNumber, int wait, u16 dat) {
    Enter_MessagePrintCore(wk, messageManager, messageNumber, wait, dat, TRUE);
}

void Enter_MessagePrintNoStream(WorldTradeWork *wk, MsgData *messageManager, int messageNumber, int wait, u16 dat) {
    Enter_MessagePrintCore(wk, messageManager, messageNumber, wait, dat, FALSE);
}

static void Enter_MessagePrintCore(WorldTradeWork *wk, MsgData *messageManager, int messageNumber, int wait, u16 dat,
                                   int stream) {
    StrBuf *str = GFL_MessageDataLoadStringBufferNew(messageManager, messageNumber);

    GFL_WordSetFormatStringBuffer(wk->wordSet, wk->talkString, str);
    GFL_StringBufFree(str);
    GFL_BitmapFill(BmpWindow_GetBitmap(wk->msgWin), 15);
    BmpWindow_FlushChar(wk->msgWin);
    BmpWindow_DrawFrame(wk->msgWin, 0, 1, 14);
    if (stream) {
        WorldTrade_StreamPrint(wk->msgWin, 0, wk->talkString, 0, 0, &wk->print);
    } else {
        WorldTrade_Print(wk->msgWin, 0, wk->talkString, 0, 0, &wk->print);
    }
    wk->wait = 0;
}

static int Enter_PrintCommonFunction(BmpWin *win, StrBuf *str, int x, int flag, u16 color, int font,
                                     WorldTradePrint *print) {
    int length;

    switch (flag) {
    case WT_TEXT_ALIGN_CENTER:
        length = WorldTrade_GetStringWidth(print, font, str, 0);
        x = (BmpWindow_GetSizeX(win) * 8 - length) / 2;
        break;
    case WT_TEXT_ALIGN_RIGHT:
        length = WorldTrade_GetStringWidth(print, font, str, 0);
        x = BmpWindow_GetSizeX(win) * 8 - length;
        break;
    }
    return x;
}

void WorldTrade_SystemPrint(BmpWin *win, StrBuf *str, int x, int y, int flag, u16 color, WorldTradePrint *print) {
    x = Enter_PrintCommonFunction(win, str, x, flag, color, 0, print);
    WorldTrade_PrintColor(win, 0, str, x, y, 0, color, print);
}

void WorldTrade_TouchPrint(BmpWin *win, StrBuf *str, int x, int y, int flag, u16 color, WorldTradePrint *print) {
    x = Enter_PrintCommonFunction(win, str, x, flag, color, 0, print);
    WorldTrade_PrintColor(win, 0, str, x, y, 0, color, print);
}

static const u32 sExplainMessageTable[] = { 0xf7, 0xf8, 0xf9, 0xfa, 0xfb };

void WorldTrade_ExplainPrint(BmpWin *win, MsgData *messageManager, int no, WorldTradePrint *print) {
    StrBuf *str = GFL_MessageDataLoadStringBufferNew(messageManager, sExplainMessageTable[no]);

    WorldTrade_SystemPrint(win, str, 0, 0, WT_TEXT_ALIGN_LEFT, 0x440, print);
    GFL_StringBufFree(str);
}

void WorldTrade_WifiIconAdd(WorldTradeWork *wk) {
    GFL_NetSetIconScreen(FALSE, HEAPID_WORLDTRADE);
}
