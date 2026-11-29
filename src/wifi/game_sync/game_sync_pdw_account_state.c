// The Dream World account screens, which the start menu's Game Sync settings start: they create the Game Sync account
// and show its ID, or only show the ID. The ROM doesn't name this file; the name is pdwacc_message.c's and
// pdwacc_disp.c's counterpart of gsync_state.c. Function names are ours.

#include "types.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/save/save_backup_system.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "system/game/game_data.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_dream_world.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_wipe.h"
#include "text/system/0107.h"
#include "wifi/device/device_dwc_wrapper.h"
#include "wifi/device/device_dwc_wrapper_common.h"
#include "wifi/device/device_nhttp_wrapper.h"
#include "wifi/game_sync/game_sync.h"
#include "wifi/game_sync/game_sync_pdw_account_display.h"
#include "wifi/game_sync/game_sync_pdw_account_message.h"

typedef struct PdwAccWork PdwAccWork;
typedef void (*PdwAccStateFunction)(PdwAccWork *wk);

struct PdwAccWork {
    HeapID heapId;
    void *unk4;
    NHttpRap *http;
    PdwAccDisp *disp;
    PdwAccMessage *msg;
    AppTaskMenu *yesNumber;
    u32 unk18;
    SaveControl *save;
    GameData *gameData;
    void *unk24;
    s32 profileId;
    u32 unk2C;
    PdwAccStateFunction state;
    u8 unk34[0x38];
    BOOL saving;
    u32 error;
};

static BOOL PdwAcc_CheckHttpStatus(PdwAccWork *wk, int status);
static void PdwAcc_SetState(PdwAccWork *wk, PdwAccStateFunction state);
static void PdwAcc_ChangeState(PdwAccWork *wk, PdwAccStateFunction state, int line);
static void PdwAcc_StateWaitFadeOut(PdwAccWork *wk);
static void PdwAcc_StateFadeOut(PdwAccWork *wk);
static void PdwAcc_StateWaitSavedMessage(PdwAccWork *wk);
static void PdwAcc_StateWaitSave(PdwAccWork *wk);
static void PdwAcc_StateStartSave(PdwAccWork *wk);
static void PdwAcc_StateSave(PdwAccWork *wk);
static void PdwAcc_StateIdNext(PdwAccWork *wk);
static void PdwAcc_StateIdWait(PdwAccWork *wk);
static void PdwAcc_StateShowId(PdwAccWork *wk);
static void PdwAcc_StateErrorWait(PdwAccWork *wk);
static void PdwAcc_StateError(PdwAccWork *wk);
static void PdwAcc_StateWaitCreateMessage(PdwAccWork *wk);
static void PdwAcc_StateCreateStart(PdwAccWork *wk);
static void PdwAcc_StateCreateAnswer(PdwAccWork *wk);
static void PdwAcc_StateCreateAsk(PdwAccWork *wk);
static void PdwAcc_StateStart(PdwAccWork *wk);
static void PdwAcc_StateWaitCreate(PdwAccWork *wk);
static void PdwAcc_StateCreate(PdwAccWork *wk);
static void PdwAcc_StateIdOnlyWait(PdwAccWork *wk);
static void PdwAcc_StateShowIdOnly(PdwAccWork *wk);
static void PdwAcc_OnDwcError(void *work, int code, int errorType, int error);
static BOOL PdwAcc_ProcInit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PdwAcc_ProcMain(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PdwAcc_ProcExit(GameProc *proc, u32 *state, void *param, void *work);

const GameProcFunctions PDW_ACCOUNT_PROC_FUNCTIONS = {
    PdwAcc_ProcInit,
    PdwAcc_ProcMain,
    PdwAcc_ProcExit,
};

// Returns whether the HTTP status is an error, and shows it
static BOOL PdwAcc_CheckHttpStatus(PdwAccWork *wk, int status) {
    switch (status) {
    case GAME_SYNC_HTTP_STATUS_SERVICE_UNAVAILABLE:
        wk->error = GAME_SYNC_ERROR_SERVICE_UNAVAILABLE;
        PdwAcc_ChangeState(wk, PdwAcc_StateError, 153);
        return TRUE;
    case GAME_SYNC_HTTP_STATUS_BAD_GATEWAY:
        wk->error = GAME_SYNC_ERROR_BAD_GATEWAY;
        PdwAcc_ChangeState(wk, PdwAcc_StateError, 157);
        return TRUE;
    default:
        if (status >= 400) {
            wk->error = GAME_SYNC_ERROR_HTTP;
            PdwAcc_ChangeState(wk, PdwAcc_StateError, 163);
            return TRUE;
        }
        return FALSE;
    }
}

static void PdwAcc_SetState(PdwAccWork *wk, PdwAccStateFunction state) {
    wk->state = state;
}

// Changes the state, from a line that the debug build reported
static void PdwAcc_ChangeState(PdwAccWork *wk, PdwAccStateFunction state, int line) {
    PdwAcc_SetState(wk, state);
}

static void PdwAcc_StateWaitFadeOut(PdwAccWork *wk) {
    if (GFL_WipeIsFinished()) {
        PdwAcc_ChangeState(wk, NULL, 213);
    }
}

static void PdwAcc_StateFadeOut(PdwAccWork *wk) {
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_WHITE, 6, 1, wk->heapId);
    GFL_SoundBGMFadeOut(6);
    PdwAcc_ChangeState(wk, PdwAcc_StateWaitFadeOut, 231);
}

static void PdwAcc_StateWaitSavedMessage(PdwAccWork *wk) {
    if (PdwAccMessage_IsPrintFinished(wk->msg) && GCTX_HIDGetPressedKeys()) {
        PdwAcc_ChangeState(wk, PdwAcc_StateFadeOut, 241);
    }
}

static void PdwAcc_StateWaitSave(PdwAccWork *wk) {
    int result = GameData_UpdateSave(wk->gameData);

    if (result == SAVE_RESULT_OK || result == SAVE_RESULT_NG) {
        wk->saving = FALSE;
        PdwAccMessage_PrintStream(wk->msg, Bank0107_Text_GameSyncIdHas_2);
        PdwAcc_ChangeState(wk, PdwAcc_StateWaitSavedMessage, 254);
    }
}

static void PdwAcc_StateStartSave(PdwAccWork *wk) {
    if (PdwAccMessage_IsPrintFinished(wk->msg)) {
        wk->saving = TRUE;
        GameData_StartSave(wk->gameData);
        PdwAcc_ChangeState(wk, PdwAcc_StateWaitSave, 265);
    }
}

static void PdwAcc_StateSave(PdwAccWork *wk) {
    PdwAccMessage_PrintStream(wk->msg, Bank0107_Text_SavingDontTurnOff);
    PdwAccMessage_StartWaitIcon(wk->msg);
    PdwAcc_ChangeState(wk, PdwAcc_StateStartSave, 274);
}

static void PdwAcc_StateIdNext(PdwAccWork *wk) {
    if (GCTX_HIDGetPressedKeys()) {
        PdwAccMessage_ClearInfo(wk->msg);
        DreamWorldSave_SetIDShown(getDreamWorldStuffAddress(wk->save), TRUE);
        PdwAcc_ChangeState(wk, PdwAcc_StateSave, 282);
    }
}

static void PdwAcc_StateIdWait(PdwAccWork *wk) {
    if (GCTX_HIDGetPressedKeys()) {
        PdwAccMessage_ShowGameSyncId(wk->msg, wk->profileId, wk->profileId);
        PdwAccMessage_PrintInfo(wk->msg, Bank0107_Text_UseComputerAccessPokemon_2);
        PdwAcc_ChangeState(wk, PdwAcc_StateIdNext, 298);
    }
}

static void PdwAcc_StateShowId(PdwAccWork *wk) {
    PdwAccMessage_ShowGameSyncId(wk->msg, wk->profileId, wk->profileId);
    PdwAccMessage_PrintInfo(wk->msg, Bank0107_Text_GameSyncIdHas);
    PdwAcc_ChangeState(wk, PdwAcc_StateIdWait, 316);
}

static void PdwAcc_StateErrorWait(PdwAccWork *wk) {
    if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
        PdwAcc_ChangeState(wk, PdwAcc_StateFadeOut, 331);
    }
}

static void PdwAcc_StateError(PdwAccWork *wk) {
    u32 msgId = wk->error + 11;

    if (wk->http != NULL) {
        NHttpRap_EndRequest(wk->http);
    }
    if (wk->error == GAME_SYNC_ERROR_SERVICE_UNAVAILABLE) {
        msgId = Bank0107_Text_ServerExperiencingHighTraffic;
    } else if (wk->error == GAME_SYNC_ERROR_BAD_GATEWAY) {
        msgId = Bank0107_Text_ServerUndergoingMaintenanceDetails;
    } else if (wk->error == GAME_SYNC_ERROR_HTTP) {
        msgId = Bank0107_Text_CommunicationErrorOccurredPlease_4;
    } else if (wk->error >= 11) {
        msgId = Bank0107_Text_CommunicationErrorOccurredPlease_4;
    }
    PdwAccMessage_PrintInfo(wk->msg, msgId);
    PdwAcc_ChangeState(wk, PdwAcc_StateErrorWait, 359);
}

static void PdwAcc_StateWaitCreateMessage(PdwAccWork *wk) {
    if (PdwAccMessage_IsPrintFinished(wk->msg)) {
        PdwAcc_ChangeState(wk, PdwAcc_StateCreate, 370);
    }
}

static void PdwAcc_StateCreateStart(PdwAccWork *wk) {
    PdwAccMessage_PrintStream(wk->msg, Bank0107_Text_CreatingDataPleaseWait);
    PdwAccMessage_StartWaitIcon(wk->msg);
    PdwAcc_ChangeState(wk, PdwAcc_StateWaitCreateMessage, 379);
}

static void PdwAcc_StateCreateAnswer(PdwAccWork *wk) {
    if (AppTaskMenu_IsFlashFinished(wk->yesNumber)) {
        if (AppTaskMenu_GetCursorPosition(wk->yesNumber) == 0) {
            PdwAcc_ChangeState(wk, PdwAcc_StateCreateStart, 397);
        } else {
            PdwAcc_ChangeState(wk, PdwAcc_StateFadeOut, 400);
        }
        PdwAccMessage_ClearMessage(wk->msg);
        AppTaskMenu_Free(wk->yesNumber);
        wk->yesNumber = NULL;
    }
}

static void PdwAcc_StateCreateAsk(PdwAccWork *wk) {
    if (PdwAccMessage_IsPrintFinished(wk->msg)) {
        wk->yesNumber = PdwAccMessage_CreateYesNumber(wk->msg, PDW_ACCOUNT_YESNO_POSITION_UPPER);
        PdwAcc_ChangeState(wk, PdwAcc_StateCreateAnswer, 422);
    }
}

static void PdwAcc_StateStart(PdwAccWork *wk) {
    PdwAccMessage_PrintStream(wk->msg, Bank0107_Text_OkCreateDataPlay);
    PdwAcc_ChangeState(wk, PdwAcc_StateCreateAsk, 439);
}

static void PdwAcc_StateWaitCreate(PdwAccWork *wk) {
    if (GFL_NetIsInitialized()) {
        if (!PdwAcc_CheckHttpStatus(wk, NHttpRap_GetStatus(wk->http)) && NHttpRap_Poll(wk->http) == 0) {
            u32 *response = NHttpRap_GetAnswer(wk->http);

            PdwAccMessage_ClearMessage(wk->msg);
            if (*response == 2) {
                PdwAcc_ChangeState(wk, PdwAcc_StateShowId, 468);
            } else if (*response == 0) {
                PdwAcc_ChangeState(wk, PdwAcc_StateShowId, 471);
            } else {
                wk->error = *response;
                PdwAcc_ChangeState(wk, PdwAcc_StateError, 475);
            }
        }
    }
}

static void PdwAcc_StateCreate(PdwAccWork *wk) {
    u32 size;

    if (GFL_NetIsInitialized()) {
        if (NHttpRap_SendRequest(NHTTP_RAP_REQUEST_ACCOUNT_CREATE_UPLOAD, wk->http)) {
            void *data = SaveControl_GetUploadData(wk->save, &size);

            NHTTPSetPostDataRaw(NHttpRap_GetConnection(wk->http), data, 0x80000);
            if (NHttpRap_StartRequest(wk->http) == 0) {
                PdwAcc_ChangeState(wk, PdwAcc_StateWaitCreate, 502);
            }
        }
    } else if (GCTX_HIDGetPressedKeys()) {
        PdwAcc_ChangeState(wk, PdwAcc_StateWaitCreate, 508);
    }
}

static void PdwAcc_StateIdOnlyWait(PdwAccWork *wk) {
    if (GFL_WipeIsFinished() && GCTX_HIDGetPressedKeys()) {
        PdwAccMessage_ClearGameSyncId(wk->msg);
        PdwAcc_ChangeState(wk, PdwAcc_StateFadeOut, 556);
    }
}

static void PdwAcc_StateShowIdOnly(PdwAccWork *wk) {
    PdwAccMessage_ShowGameSyncId(wk->msg, wk->profileId, wk->profileId);
    PdwAccMessage_PrintInfo(wk->msg, Bank0107_Text_UseComputerAccessPokemon);
    PdwAcc_ChangeState(wk, PdwAcc_StateIdOnlyWait, 572);
}

static void PdwAcc_OnDwcError(void *work, int code, int errorType, int error) {
    PdwAccWork *wk = work;

    if (wk->http != NULL) {
        NHttpRap_EndRequest(wk->http);
        NHttpRap_Destroy(wk->http);
        wk->http = NULL;
    }
}

static BOOL PdwAcc_ProcInit(GameProc *proc, u32 *state, void *param, void *work) {
    PdwAccParam *pdwParam = param;
    PdwAccWork *wk;

    GFL_OvlLoad(OVERLAY_ID(189));
    wk = GFL_ProcInitSubsystem(proc, sizeof(PdwAccWork), pdwParam->heapId);
    MI_CpuFill8(wk, 0, sizeof(PdwAccWork));
    wk->heapId = pdwParam->heapId;
    wk->save = GameData_GetSaveControl(pdwParam->gameData);
    wk->gameData = pdwParam->gameData;
    wk->profileId = PlayerInfo_GetProfileId(GetGameDataPlayerInfo(pdwParam->gameData));
    if (GFL_NetIsInitialized()) {
        wk->http = NHttpRap_Create(pdwParam->heapId, wk->profileId, pdwParam->loginBuffer);
        DWCRap_SetErrorFunc(PdwAcc_OnDwcError, wk);
    }
    wk->disp = PdwAccDisplay_Create(wk->heapId);
    wk->msg = PdwAccMessage_Create(wk->heapId, TEXT_BANK_0107);
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_BLACK, 6, 1, wk->heapId);
    GFL_SoundBGMPlay(SEQ_BGM_GAME_SYNC, SND_CHANNEL_MASK_ALL);
    switch (pdwParam->mode) {
    case PDW_ACCOUNT_MODE_CREATE:
        PdwAcc_ChangeState(wk, PdwAcc_StateStart, 630);
        break;
    case PDW_ACCOUNT_MODE_SHOW_ID:
        PdwAcc_ChangeState(wk, PdwAcc_StateShowIdOnly, 633);
        break;
    }
    pdwParam->disconnected = FALSE;
    return TRUE;
}

static BOOL PdwAcc_ProcMain(GameProc *proc, u32 *state, void *param, void *work) {
    PdwAccParam *pdwParam = param;
    PdwAccWork *wk = work;
    PdwAccStateFunction func = wk->state;
    BOOL done = TRUE;

    if (func != NULL) {
        if (!GFL_NetErrCheck()) {
            func(wk);
        }
        done = FALSE;
    }
    if (wk->yesNumber != NULL) {
        AppTaskMenu_Update(wk->yesNumber);
    }
    PdwAccDisplay_Main(wk->disp);
    PdwAccMessage_Main(wk->msg);
    if (GFL_WipeIsFinished()) {
        if (GFL_NetErrCheck()) {
            NHttpRap_EndRequest(wk->http);
            if (wk->saving) {
                GameData_CancelSave(wk->gameData);
                wk->saving = FALSE;
            }
            Wipe_SetScreenCovered(0, WIPE_COLOR_BLACK);
            Wipe_SetScreenCovered(1, WIPE_COLOR_BLACK);
            DWCRapCommon_CheckError(1, 0);
            pdwParam->disconnected = TRUE;
            done = TRUE;
        }
    } else if (GFL_NetErrCheck()) {
        done = TRUE;
    }
    return done;
}

static BOOL PdwAcc_ProcExit(GameProc *proc, u32 *state, void *param, void *work) {
    PdwAccWork *wk = work;

    if (wk->yesNumber != NULL) {
        AppTaskMenu_Free(wk->yesNumber);
    }
    PdwAccMessage_Free(wk->msg);
    PdwAccDisplay_Free(wk->disp);
    if (wk->unk4 != NULL) {
        GFL_HeapFree(wk->unk4);
    }
    if (wk->unk24 != NULL) {
        GFL_HeapFree(wk->unk24);
    }
    if (wk->http != NULL) {
        NHttpRap_Destroy(wk->http);
        wk->http = NULL;
    }
    if (GFL_NetIsInitialized()) {
        DWCRap_SetErrorFunc(NULL, NULL);
    }
    GFL_ProcReleaseSubsystem(proc);
    GFL_OvlUnload(OVERLAY_ID(189));
    return TRUE;
}
