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
typedef void (*PdwAccStateFunction)(PdwAccWork *work);

struct PdwAccWork {
    HeapID heapId;
    void *unk4;
    NHttpRap *http;
    PdwAccDisplay *disp;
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

static BOOL PdwAcc_CheckHttpStatus(PdwAccWork *work, int status);
static void PdwAcc_SetState(PdwAccWork *work, PdwAccStateFunction state);
static void PdwAcc_ChangeState(PdwAccWork *work, PdwAccStateFunction state, int line);
static void PdwAcc_StateWaitFadeOut(PdwAccWork *work);
static void PdwAcc_StateFadeOut(PdwAccWork *work);
static void PdwAcc_StateWaitSavedMessage(PdwAccWork *work);
static void PdwAcc_StateWaitSave(PdwAccWork *work);
static void PdwAcc_StateStartSave(PdwAccWork *work);
static void PdwAcc_StateSave(PdwAccWork *work);
static void PdwAcc_StateIdNext(PdwAccWork *work);
static void PdwAcc_StateIdWait(PdwAccWork *work);
static void PdwAcc_StateShowId(PdwAccWork *work);
static void PdwAcc_StateErrorWait(PdwAccWork *work);
static void PdwAcc_StateError(PdwAccWork *work);
static void PdwAcc_StateWaitCreateMessage(PdwAccWork *work);
static void PdwAcc_StateCreateStart(PdwAccWork *work);
static void PdwAcc_StateCreateAnswer(PdwAccWork *work);
static void PdwAcc_StateCreateAsk(PdwAccWork *work);
static void PdwAcc_StateStart(PdwAccWork *work);
static void PdwAcc_StateWaitCreate(PdwAccWork *work);
static void PdwAcc_StateCreate(PdwAccWork *work);
static void PdwAcc_StateIdOnlyWait(PdwAccWork *work);
static void PdwAcc_StateShowIdOnly(PdwAccWork *work);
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
static BOOL PdwAcc_CheckHttpStatus(PdwAccWork *work, int status) {
    switch (status) {
    case GAME_SYNC_HTTP_STATUS_SERVICE_UNAVAILABLE:
        work->error = GAME_SYNC_ERROR_SERVICE_UNAVAILABLE;
        PdwAcc_ChangeState(work, PdwAcc_StateError, 153);
        return TRUE;
    case GAME_SYNC_HTTP_STATUS_BAD_GATEWAY:
        work->error = GAME_SYNC_ERROR_BAD_GATEWAY;
        PdwAcc_ChangeState(work, PdwAcc_StateError, 157);
        return TRUE;
    default:
        if (status >= 400) {
            work->error = GAME_SYNC_ERROR_HTTP;
            PdwAcc_ChangeState(work, PdwAcc_StateError, 163);
            return TRUE;
        }
        return FALSE;
    }
}

static void PdwAcc_SetState(PdwAccWork *work, PdwAccStateFunction state) {
    work->state = state;
}

// Changes the state, from a line that the debug build reported
static void PdwAcc_ChangeState(PdwAccWork *work, PdwAccStateFunction state, int line) {
    PdwAcc_SetState(work, state);
}

static void PdwAcc_StateWaitFadeOut(PdwAccWork *work) {
    if (GFL_WipeIsFinished()) {
        PdwAcc_ChangeState(work, NULL, 213);
    }
}

static void PdwAcc_StateFadeOut(PdwAccWork *work) {
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_WHITE, 6, 1, work->heapId);
    GFL_SoundBGMFadeOut(6);
    PdwAcc_ChangeState(work, PdwAcc_StateWaitFadeOut, 231);
}

static void PdwAcc_StateWaitSavedMessage(PdwAccWork *work) {
    if (PdwAccMessage_IsPrintFinished(work->msg) && GCTX_HIDGetPressedKeys()) {
        PdwAcc_ChangeState(work, PdwAcc_StateFadeOut, 241);
    }
}

static void PdwAcc_StateWaitSave(PdwAccWork *work) {
    int result = GameData_UpdateSave(work->gameData);

    if (result == SAVE_RESULT_OK || result == SAVE_RESULT_NG) {
        work->saving = FALSE;
        PdwAccMessage_PrintStream(work->msg, Bank0107_Text_GameSyncIdHas_2);
        PdwAcc_ChangeState(work, PdwAcc_StateWaitSavedMessage, 254);
    }
}

static void PdwAcc_StateStartSave(PdwAccWork *work) {
    if (PdwAccMessage_IsPrintFinished(work->msg)) {
        work->saving = TRUE;
        GameData_StartSave(work->gameData);
        PdwAcc_ChangeState(work, PdwAcc_StateWaitSave, 265);
    }
}

static void PdwAcc_StateSave(PdwAccWork *work) {
    PdwAccMessage_PrintStream(work->msg, Bank0107_Text_SavingDontTurnOff);
    PdwAccMessage_StartWaitIcon(work->msg);
    PdwAcc_ChangeState(work, PdwAcc_StateStartSave, 274);
}

static void PdwAcc_StateIdNext(PdwAccWork *work) {
    if (GCTX_HIDGetPressedKeys()) {
        PdwAccMessage_ClearInfo(work->msg);
        DreamWorldSave_SetIDShown(getDreamWorldStuffAddress(work->save), TRUE);
        PdwAcc_ChangeState(work, PdwAcc_StateSave, 282);
    }
}

static void PdwAcc_StateIdWait(PdwAccWork *work) {
    if (GCTX_HIDGetPressedKeys()) {
        PdwAccMessage_ShowGameSyncId(work->msg, work->profileId, work->profileId);
        PdwAccMessage_PrintInfo(work->msg, Bank0107_Text_UseComputerAccessPokemon_2);
        PdwAcc_ChangeState(work, PdwAcc_StateIdNext, 298);
    }
}

static void PdwAcc_StateShowId(PdwAccWork *work) {
    PdwAccMessage_ShowGameSyncId(work->msg, work->profileId, work->profileId);
    PdwAccMessage_PrintInfo(work->msg, Bank0107_Text_GameSyncIdHas);
    PdwAcc_ChangeState(work, PdwAcc_StateIdWait, 316);
}

static void PdwAcc_StateErrorWait(PdwAccWork *work) {
    if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
        PdwAcc_ChangeState(work, PdwAcc_StateFadeOut, 331);
    }
}

static void PdwAcc_StateError(PdwAccWork *work) {
    u32 messageId = work->error + 11;

    if (work->http != NULL) {
        NHttpRap_EndRequest(work->http);
    }
    if (work->error == GAME_SYNC_ERROR_SERVICE_UNAVAILABLE) {
        messageId = Bank0107_Text_ServerExperiencingHighTraffic;
    } else if (work->error == GAME_SYNC_ERROR_BAD_GATEWAY) {
        messageId = Bank0107_Text_ServerUndergoingMaintenanceDetails;
    } else if (work->error == GAME_SYNC_ERROR_HTTP) {
        messageId = Bank0107_Text_CommunicationErrorOccurredPlease_4;
    } else if (work->error >= 11) {
        messageId = Bank0107_Text_CommunicationErrorOccurredPlease_4;
    }
    PdwAccMessage_PrintInfo(work->msg, messageId);
    PdwAcc_ChangeState(work, PdwAcc_StateErrorWait, 359);
}

static void PdwAcc_StateWaitCreateMessage(PdwAccWork *work) {
    if (PdwAccMessage_IsPrintFinished(work->msg)) {
        PdwAcc_ChangeState(work, PdwAcc_StateCreate, 370);
    }
}

static void PdwAcc_StateCreateStart(PdwAccWork *work) {
    PdwAccMessage_PrintStream(work->msg, Bank0107_Text_CreatingDataPleaseWait);
    PdwAccMessage_StartWaitIcon(work->msg);
    PdwAcc_ChangeState(work, PdwAcc_StateWaitCreateMessage, 379);
}

static void PdwAcc_StateCreateAnswer(PdwAccWork *work) {
    if (AppTaskMenu_IsFlashFinished(work->yesNumber)) {
        if (AppTaskMenu_GetCursorPosition(work->yesNumber) == 0) {
            PdwAcc_ChangeState(work, PdwAcc_StateCreateStart, 397);
        } else {
            PdwAcc_ChangeState(work, PdwAcc_StateFadeOut, 400);
        }
        PdwAccMessage_ClearMessage(work->msg);
        AppTaskMenu_Free(work->yesNumber);
        work->yesNumber = NULL;
    }
}

static void PdwAcc_StateCreateAsk(PdwAccWork *work) {
    if (PdwAccMessage_IsPrintFinished(work->msg)) {
        work->yesNumber = PdwAccMessage_CreateYesNumber(work->msg, PDW_ACCOUNT_YESNO_POSITION_UPPER);
        PdwAcc_ChangeState(work, PdwAcc_StateCreateAnswer, 422);
    }
}

static void PdwAcc_StateStart(PdwAccWork *work) {
    PdwAccMessage_PrintStream(work->msg, Bank0107_Text_OkCreateDataPlay);
    PdwAcc_ChangeState(work, PdwAcc_StateCreateAsk, 439);
}

static void PdwAcc_StateWaitCreate(PdwAccWork *work) {
    if (GFL_NetIsInitialized()) {
        if (!PdwAcc_CheckHttpStatus(work, NHttpRap_GetStatus(work->http)) && NHttpRap_Poll(work->http) == 0) {
            u32 *response = NHttpRap_GetAnswer(work->http);

            PdwAccMessage_ClearMessage(work->msg);
            if (*response == 2) {
                PdwAcc_ChangeState(work, PdwAcc_StateShowId, 468);
            } else if (*response == 0) {
                PdwAcc_ChangeState(work, PdwAcc_StateShowId, 471);
            } else {
                work->error = *response;
                PdwAcc_ChangeState(work, PdwAcc_StateError, 475);
            }
        }
    }
}

static void PdwAcc_StateCreate(PdwAccWork *work) {
    u32 size;

    if (GFL_NetIsInitialized()) {
        if (NHttpRap_SendRequest(NHTTP_RAP_REQUEST_ACCOUNT_CREATE_UPLOAD, work->http)) {
            void *data = SaveControl_GetUploadData(work->save, &size);

            NHTTPSetPostDataRaw(NHttpRap_GetConnection(work->http), data, 0x80000);
            if (NHttpRap_StartRequest(work->http) == 0) {
                PdwAcc_ChangeState(work, PdwAcc_StateWaitCreate, 502);
            }
        }
    } else if (GCTX_HIDGetPressedKeys()) {
        PdwAcc_ChangeState(work, PdwAcc_StateWaitCreate, 508);
    }
}

static void PdwAcc_StateIdOnlyWait(PdwAccWork *work) {
    if (GFL_WipeIsFinished() && GCTX_HIDGetPressedKeys()) {
        PdwAccMessage_ClearGameSyncId(work->msg);
        PdwAcc_ChangeState(work, PdwAcc_StateFadeOut, 556);
    }
}

static void PdwAcc_StateShowIdOnly(PdwAccWork *work) {
    PdwAccMessage_ShowGameSyncId(work->msg, work->profileId, work->profileId);
    PdwAccMessage_PrintInfo(work->msg, Bank0107_Text_UseComputerAccessPokemon);
    PdwAcc_ChangeState(work, PdwAcc_StateIdOnlyWait, 572);
}

static void PdwAcc_OnDwcError(void *data, int code, int errorType, int error) {
    PdwAccWork *work = data;

    if (work->http != NULL) {
        NHttpRap_EndRequest(work->http);
        NHttpRap_Destroy(work->http);
        work->http = NULL;
    }
}

static BOOL PdwAcc_ProcInit(GameProc *proc, u32 *state, void *param, void *data) {
    PdwAccParam *pdwParam = param;
    PdwAccWork *work;

    GFL_OvlLoad(OVERLAY_ID(189));
    work = GFL_ProcInitSubsystem(proc, sizeof(PdwAccWork), pdwParam->heapId);
    MI_CpuFill8(work, 0, sizeof(PdwAccWork));
    work->heapId = pdwParam->heapId;
    work->save = GameData_GetSaveControl(pdwParam->gameData);
    work->gameData = pdwParam->gameData;
    work->profileId = PlayerInfo_GetProfileId(GetGameDataPlayerInfo(pdwParam->gameData));
    if (GFL_NetIsInitialized()) {
        work->http = NHttpRap_Create(pdwParam->heapId, work->profileId, pdwParam->loginBuffer);
        DWCRap_SetErrorFunc(PdwAcc_OnDwcError, work);
    }
    work->disp = PdwAccDisplay_Create(work->heapId);
    work->msg = PdwAccMessage_Create(work->heapId, TEXT_BANK_0107);
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_BLACK, 6, 1, work->heapId);
    GFL_SoundBGMPlay(SEQ_BGM_GAME_SYNC, SND_CHANNEL_MASK_ALL);
    switch (pdwParam->mode) {
    case PDW_ACCOUNT_MODE_CREATE:
        PdwAcc_ChangeState(work, PdwAcc_StateStart, 630);
        break;
    case PDW_ACCOUNT_MODE_SHOW_ID:
        PdwAcc_ChangeState(work, PdwAcc_StateShowIdOnly, 633);
        break;
    }
    pdwParam->disconnected = FALSE;
    return TRUE;
}

static BOOL PdwAcc_ProcMain(GameProc *proc, u32 *state, void *param, void *data) {
    PdwAccParam *pdwParam = param;
    PdwAccWork *work = data;
    PdwAccStateFunction func = work->state;
    BOOL done = TRUE;

    if (func != NULL) {
        if (!GFL_NetErrorCheck()) {
            func(work);
        }
        done = FALSE;
    }
    if (work->yesNumber != NULL) {
        AppTaskMenu_Update(work->yesNumber);
    }
    PdwAccDisplay_Main(work->disp);
    PdwAccMessage_Main(work->msg);
    if (GFL_WipeIsFinished()) {
        if (GFL_NetErrorCheck()) {
            NHttpRap_EndRequest(work->http);
            if (work->saving) {
                GameData_CancelSave(work->gameData);
                work->saving = FALSE;
            }
            Wipe_SetScreenCovered(0, WIPE_COLOR_BLACK);
            Wipe_SetScreenCovered(1, WIPE_COLOR_BLACK);
            DWCRapCommon_CheckError(1, 0);
            pdwParam->disconnected = TRUE;
            done = TRUE;
        }
    } else if (GFL_NetErrorCheck()) {
        done = TRUE;
    }
    return done;
}

static BOOL PdwAcc_ProcExit(GameProc *proc, u32 *state, void *param, void *data) {
    PdwAccWork *work = data;

    if (work->yesNumber != NULL) {
        AppTaskMenu_Free(work->yesNumber);
    }
    PdwAccMessage_Free(work->msg);
    PdwAccDisplay_Free(work->disp);
    if (work->unk4 != NULL) {
        GFL_HeapFree(work->unk4);
    }
    if (work->unk24 != NULL) {
        GFL_HeapFree(work->unk24);
    }
    if (work->http != NULL) {
        NHttpRap_Destroy(work->http);
        work->http = NULL;
    }
    if (GFL_NetIsInitialized()) {
        DWCRap_SetErrorFunc(NULL, NULL);
    }
    GFL_ProcReleaseSubsystem(proc);
    GFL_OvlUnload(OVERLAY_ID(189));
    return TRUE;
}
