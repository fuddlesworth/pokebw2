#include "types.h"
#include "communication/world_trade/world_trade_local.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "constants/version.h"
#include "dpw/dpw_tr.h"
#include "dwc/dwc.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/gfl_random.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_state.h"
#include "gfl/save/save_backup_system.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nitro/rtc.h"
#include "pml/pml_chatot_voice.h"
#include "pml/pml_country_region.h"
#include "pml/pml_item.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_data.h"
#include "system/game/game_record.h"
#include "system/game/game_system.h"
#include "system/join_avenue/join_avenue_data.h"
#include "system/net/net_wifi_list.h"
#include "system/player/player_mail.h"
#include "system/player/player_medal_box.h"
#include "system/player/player_my_status.h"
#include "system/player/player_world_trade_data.h"
#include "system/save_data/save_data_box.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/save_data/save_data_save_control.h"
#include "system/save_data/save_data_unity_tower.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"
#include "wifi/device/device_nhttp_wrapper.h"

// Whether a received Pokemon fits, with mail requiring a party slot.
enum {
    UPLOAD_STORAGE_AVAILABLE = 0,
    UPLOAD_STORAGE_FULL = 1,
    UPLOAD_STORAGE_MAIL_PARTY_FULL = 2,
};

// Which saved date is recorded: a completed deposit trade or a direct exchange.
enum {
    UPLOAD_DATE_DEPOSIT_TRADE = 0,
    UPLOAD_DATE_EXCHANGE = 1,
};

// The Global Trade Station's server exchanges: depositing a Pokémon, taking it back, trading for a Pokémon found by a
// search, checking whether the deposited Pokémon was traded, and the saves after each. The file's name is a guess, as
// the ROM doesn't give it, and so are the names of its functions

// The steps of the screen
enum {
    UPLOAD_SEQUENCE_START,
    UPLOAD_SEQUENCE_MAIN,
    UPLOAD_SEQUENCE_EVIL_CHECK_START,
    UPLOAD_SEQUENCE_EVIL_CHECK_RESULT,
    UPLOAD_SEQUENCE_NAME_CHECK_START,
    UPLOAD_SEQUENCE_NAME_CHECK_WAIT,
    UPLOAD_SEQUENCE_UPLOAD_START,
    UPLOAD_SEQUENCE_UPLOAD_RESULT,
    UPLOAD_SEQUENCE_UPLOAD_FINISH,
    UPLOAD_SEQUENCE_UPLOAD_FINISH_RESULT,
    UPLOAD_SEQUENCE_UPLOAD_SUCCESS_MESSAGE,
    UPLOAD_SEQUENCE_DOWNLOAD_START,
    UPLOAD_SEQUENCE_DOWNLOAD_RESULT,
    UPLOAD_SEQUENCE_DOWNLOAD_FINISH,
    UPLOAD_SEQUENCE_DOWNLOAD_FINISH_RESULT,
    UPLOAD_SEQUENCE_DOWNLOAD_SUCCESS_MESSAGE,
    UPLOAD_SEQUENCE_EXCHANGE_START,
    UPLOAD_SEQUENCE_EXCHANGE_RESULT,
    UPLOAD_SEQUENCE_EXCHANGE_FINISH,
    UPLOAD_SEQUENCE_EXCHANGE_FINISH_RESULT,
    UPLOAD_SEQUENCE_EXCHANGE_SUCCESS_MESSAGE,
    UPLOAD_SEQUENCE_EXCHANGE_FAILED_MESSAGE,
    UPLOAD_SEQUENCE_DOWNLOAD_EX_START,
    UPLOAD_SEQUENCE_DOWNLOAD_EX_FINISH,
    UPLOAD_SEQUENCE_DOWNLOAD_EX_FINISH_RESULT,
    UPLOAD_SEQUENCE_DOWNLOAD_EX_SUCCESS_MESSAGE,
    UPLOAD_SEQUENCE_SERVER_POKEMON_DELETE,
    UPLOAD_SEQUENCE_SERVER_POKEMON_DELETE_WAIT,
    UPLOAD_SEQUENCE_SERVER_TRADE_CHECK,
    UPLOAD_SEQUENCE_SERVER_TRADE_CHECK_RESULT,
    UPLOAD_SEQUENCE_SERVER_DOWNLOAD,
    UPLOAD_SEQUENCE_SERVER_DOWNLOAD_RESULT,
    UPLOAD_SEQUENCE_SERVER_TRADE_CHECK_END,
    UPLOAD_SEQUENCE_NOW_SAVE_MESSAGE,
    UPLOAD_SEQUENCE_SAVE,
    UPLOAD_SEQUENCE_SAVE_RANDOM_WAIT,
    UPLOAD_SEQUENCE_SAVE_WAIT,
    UPLOAD_SEQUENCE_SAVE_LAST,
    UPLOAD_SEQUENCE_TIMEOUT_SAVE,
    UPLOAD_SEQUENCE_TIMEOUT_SAVE_WAIT,
    UPLOAD_SEQUENCE_END,
    UPLOAD_SEQUENCE_MES_WAIT,
    UPLOAD_SEQUENCE_MES_WAIT_BUTTON,
    UPLOAD_SEQUENCE_ERROR_MESSAGE,
    UPLOAD_SEQUENCE_ERROR_END,
    UPLOAD_SEQUENCE_RETURN_TITLE_MESSAGE,
    UPLOAD_SEQUENCE_CANCEL,
    UPLOAD_SEQUENCE_CANCEL_WAIT,
    UPLOAD_SEQUENCE_SERVER_SERVICE_END,
};

// The versions of the other color, whose trades earn a medal, and the name that replaces a bad one
#ifdef BLACK2
#define OTHER_COLOR VERSION_WHITE
#define OTHER_COLOR_2 VERSION_WHITE2
#define DEFAULT_NAME_MESSAGE 0x19
#else
#define OTHER_COLOR VERSION_BLACK
#define OTHER_COLOR_2 VERSION_BLACK2
#define DEFAULT_NAME_MESSAGE 0x18
#endif

// Frames to wait for the server
#define UPLOAD_TIMEOUT (30 * 60 * 2)

// The HTTP statuses of the server's check
#define HTTP_STATUS_OK 200
#define HTTP_STATUS_BAD_REQUEST 400
#define HTTP_STATUS_UNAUTHORIZED 401
#define HTTP_STATUS_REQUEST_TIMEOUT 408

static void Upload_BgInit(void);
static void Upload_BgExit(void);
static void Upload_BgGraphicSet(WorldTradeWork *wk);
static void Upload_BmpWindowInit(WorldTradeWork *wk);
static void Upload_BmpWindowDelete(WorldTradeWork *wk);
static void Upload_InitWork(WorldTradeWork *wk);
static void Upload_FreeWork(WorldTradeWork *wk);
static int Upload_SubSequenceStart(WorldTradeWork *wk);
static int Upload_SubSequenceEvilCheckStart(WorldTradeWork *wk);
static int Upload_SubSequenceEvilCheckResult(WorldTradeWork *wk);
static int Upload_SubSequenceNameCheckStart(WorldTradeWork *wk);
static int Upload_SubSequenceNameCheckWait(WorldTradeWork *wk);
static int Upload_SubSequenceUploadStart(WorldTradeWork *wk);
static int Upload_SubSequenceUploadResult(WorldTradeWork *wk);
static int Upload_SubSequenceUploadFinish(WorldTradeWork *wk);
static int Upload_SubSequenceUploadFinishResult(WorldTradeWork *wk);
static int Upload_SubSequenceDownloadStart(WorldTradeWork *wk);
static int Upload_SubSequenceDownloadResult(WorldTradeWork *wk);
static int Upload_SubSequenceDownloadFinish(WorldTradeWork *wk);
static int Upload_SubSequenceDownloadFinishResult(WorldTradeWork *wk);
static int Upload_SubSequenceExchangeStart(WorldTradeWork *wk);
static int Upload_SubSequenceExchangeResult(WorldTradeWork *wk);
static int Upload_SubSequenceExchangeFinish(WorldTradeWork *wk);
static int Upload_SubSequenceExchangeFinishResult(WorldTradeWork *wk);
static int Upload_SubSequenceServerTradeCheck(WorldTradeWork *wk);
static int Upload_SubSequenceServerTradeCheckResult(WorldTradeWork *wk);
static int Upload_SubSequenceServerTradeCheckEnd(WorldTradeWork *wk);
static int Upload_SubSequenceServerDownload(WorldTradeWork *wk);
static int Upload_SubSequenceServerDownloadResult(WorldTradeWork *wk);
static void Upload_ReturnProcess(WorldTradeWork *wk);
static void Upload_MakeTradeExchangeInfo(WorldTradeWork *wk, PartyPkm *received, Dpw_Tr_Data *trainerData,
                                         PartyPkm *sent);
static int Upload_SubSequenceCancel(WorldTradeWork *wk);
static int Upload_SubSequenceCancelWait(WorldTradeWork *wk);
static int Upload_SubSequenceServerServiceEnd(WorldTradeWork *wk);
static int Upload_SubSequenceDownloadExStart(WorldTradeWork *wk);
static int Upload_SubSequenceDownloadExFinish(WorldTradeWork *wk);
static int Upload_SubSequenceDownloadExFinishResult(WorldTradeWork *wk);
static int Upload_SubSequenceMain(WorldTradeWork *wk);
static int Upload_SubSequenceUploadSuccessMessage(WorldTradeWork *wk);
static int Upload_SubSequenceDownloadSuccessMessage(WorldTradeWork *wk);
static int Upload_SubSequenceExchangeSuccessMessage(WorldTradeWork *wk);
static int Upload_SubSequenceDownloadExSuccessMessage(WorldTradeWork *wk);
static int Upload_SubSequenceServerPokemonDelete(WorldTradeWork *wk);
static int Upload_SubSequenceServerPokemonDeleteWait(WorldTradeWork *wk);
static int Upload_SubSequenceExchangeFailedMessage(WorldTradeWork *wk);
static void Upload_PrintError(WorldTradeWork *wk);
static int Upload_SubSequenceErrorMessage(WorldTradeWork *wk);
static int Upload_SubSequenceErrorEnd(WorldTradeWork *wk);
static int Upload_SubSequenceReturnTitleMessage(WorldTradeWork *wk);
static int Upload_SubSequenceNowSaveMessage(WorldTradeWork *wk);
static int Upload_SubSequenceSave(WorldTradeWork *wk);
static int Upload_SubSequenceSaveRandomWait(WorldTradeWork *wk);
static int Upload_SubSequenceSaveWait(WorldTradeWork *wk);
static int Upload_SubSequenceSaveLast(WorldTradeWork *wk);
static int Upload_SubSequenceTimeoutSave(WorldTradeWork *wk);
static int Upload_SubSequenceTimeoutSaveWait(WorldTradeWork *wk);
static int Upload_SubSequenceEnd(WorldTradeWork *wk);
static int Upload_SubSequenceMessageWait(WorldTradeWork *wk);
static int Upload_SubSequenceMessageWaitButton(WorldTradeWork *wk);
static void Upload_UploadPokemonDataDelete(WorldTradeWork *wk, BOOL keep);
static void Upload_DownloadPokemonDataAdd(WorldTradeWork *wk, PartyPkm *pkm, int boxNumber, BOOL traded);
static void Upload_ExchangePokemonDataAdd(WorldTradeWork *wk, PartyPkm *pkm, Dpw_Tr_Data *upload, Dpw_Tr_Data *exchange,
                                          int boxNumber);
static void Upload_TradeDateUpDate(WorldTradeData *data, int type);
static void Upload_WifiHistoryDataSet(UnityTowerSurveySave *save, Dpw_Tr_Data *trainerData);
static int Upload_MyPokemonPocketFullCheck(WorldTradeWork *wk, Dpw_Tr_Data *trainerData);
static void Upload_SetSaveNextSequence(WorldTradeWork *wk, u16 nextSequence1st, u16 nextSequence2nd);
static BOOL Upload_DuplicateCheck(WorldTradeWork *wk);
static void Upload_ReplaceBadName(PartyPkm *pkm, HeapID heapId);

static int (*sUploadSubSequenceTable[])(WorldTradeWork *wk) = {
    Upload_SubSequenceStart,
    Upload_SubSequenceMain,
    Upload_SubSequenceEvilCheckStart,
    Upload_SubSequenceEvilCheckResult,
    Upload_SubSequenceNameCheckStart,
    Upload_SubSequenceNameCheckWait,
    Upload_SubSequenceUploadStart,
    Upload_SubSequenceUploadResult,
    Upload_SubSequenceUploadFinish,
    Upload_SubSequenceUploadFinishResult,
    Upload_SubSequenceUploadSuccessMessage,
    Upload_SubSequenceDownloadStart,
    Upload_SubSequenceDownloadResult,
    Upload_SubSequenceDownloadFinish,
    Upload_SubSequenceDownloadFinishResult,
    Upload_SubSequenceDownloadSuccessMessage,
    Upload_SubSequenceExchangeStart,
    Upload_SubSequenceExchangeResult,
    Upload_SubSequenceExchangeFinish,
    Upload_SubSequenceExchangeFinishResult,
    Upload_SubSequenceExchangeSuccessMessage,
    Upload_SubSequenceExchangeFailedMessage,
    Upload_SubSequenceDownloadExStart,
    Upload_SubSequenceDownloadExFinish,
    Upload_SubSequenceDownloadExFinishResult,
    Upload_SubSequenceDownloadExSuccessMessage,
    Upload_SubSequenceServerPokemonDelete,
    Upload_SubSequenceServerPokemonDeleteWait,
    Upload_SubSequenceServerTradeCheck,
    Upload_SubSequenceServerTradeCheckResult,
    Upload_SubSequenceServerDownload,
    Upload_SubSequenceServerDownloadResult,
    Upload_SubSequenceServerTradeCheckEnd,
    Upload_SubSequenceNowSaveMessage,
    Upload_SubSequenceSave,
    Upload_SubSequenceSaveRandomWait,
    Upload_SubSequenceSaveWait,
    Upload_SubSequenceSaveLast,
    Upload_SubSequenceTimeoutSave,
    Upload_SubSequenceTimeoutSaveWait,
    Upload_SubSequenceEnd,
    Upload_SubSequenceMessageWait,
    Upload_SubSequenceMessageWaitButton,
    Upload_SubSequenceErrorMessage,
    Upload_SubSequenceErrorEnd,
    Upload_SubSequenceReturnTitleMessage,
    Upload_SubSequenceCancel,
    Upload_SubSequenceCancelWait,
    Upload_SubSequenceServerServiceEnd,
};

int WorldTrade_Upload_Init(WorldTradeWork *wk, int seq) {
    Upload_InitWork(wk);
    Upload_BgInit();
    WorldTrade_SubLcdBgInit(wk, 0, FALSE);
    if (wk->subProcessMode == WT_MODE_SERVER_CHECK) {
        GFL_BGSystemSetBGEnabled(4, FALSE);
        GFL_BGSystemSetBGEnabled(6, FALSE);
    }
    Upload_BgGraphicSet(wk);
    Upload_BmpWindowInit(wk);
    WorldTrade_SetPartnerExchangePosition(wk);
    GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, HEAPID_WORLDTRADE);
    WorldTrade_WifiIconAdd(wk);
    wk->subprocessSequence = UPLOAD_SEQUENCE_START;
    wk->subLcdBgKeep = 0;
    return WT_SEQUENCE_FADEIN;
}

int WorldTrade_Upload_Main(WorldTradeWork *wk, int seq) {
    return sUploadSubSequenceTable[wk->subprocessSequence](wk);
}

int WorldTrade_Upload_End(WorldTradeWork *wk, int seq) {
    if (GXS_GetMasterBrightness() != 0) {
        WorldTrade_SetPartnerExchangePositionIsReturns(wk);
    }
    Upload_FreeWork(wk);
    Upload_BmpWindowDelete(wk);
    Upload_BgExit();
    WorldTrade_SubLcdBgExit(wk);
    WorldTrade_SubProcessUpdate(wk);
    return WT_SEQUENCE_INIT;
}

static void Upload_BgInit(void) {
    {
        BGSystemLCDConfig config = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };
        u32 enabled = GFL_BGSystemGetEnabledBGsB();

        GFL_BGSystemSetLCDConfig(&config);
        GFL_BGSystemSetEnabledBGsB(enabled);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xf800),
            GX_BG_CHARBASE(0x00000),
            0x8000,
            GX_BG_EXTPLTT_01,
            0,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(0, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(0);
        GFL_BGSystemSetBGEnabled(0, TRUE);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xf000),
            GX_BG_CHARBASE(0x08000),
            0x8000,
            GX_BG_EXTPLTT_01,
            1,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(1, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(1);
        GFL_BGSystemSetBGEnabled(1, TRUE);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xe800),
            GX_BG_CHARBASE(0x08000),
            0x8000,
            GX_BG_EXTPLTT_01,
            1,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(2, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(2);
        GFL_BGSystemSetBGEnabled(2, TRUE);
    }
    GFL_BGSystemClearCharCore(0, 32, 0, HEAPID_WORLDTRADE);
    GFL_BGSystemClearCharCore(1, 32, 0, HEAPID_WORLDTRADE);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
}

static void Upload_BgExit(void) {
    GFL_BGSystemReleaseBG(2);
    GFL_BGSystemReleaseBG(1);
    GFL_BGSystemReleaseBG(0);
}

static void Upload_BgGraphicSet(WorldTradeWork *wk) {
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 0x1a0, 0x20, HEAPID_WORLDTRADE);
    LoadSystemMessageBox(0, 1, 14, 0, HEAPID_WORLDTRADE);
    LoadSystemMessageBox(0, 31, 11, 0, HEAPID_WORLDTRADE);
    // The trade room only shows once the player walked in
    if (wk->demoEnd == 0) {
        GFL_BGSystemSetBGEnabled(4, FALSE);
        GFL_BGSystemSetBGEnabled(5, FALSE);
        GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, FALSE);
    }
    if (wk->oldSubProcess == WORLDTRADE_DEMO) {
        WorldTrade_SubLcdBgGraphicSet(wk);
        WorldTrade_SubLcdWindowGraphicSet(wk);
    }
}

static void Upload_BmpWindowInit(WorldTradeWork *wk) {
    BmpWin *win;

    wk->msgWin = BmpWindow_CreateDynamic(0, 2, 19, 27, 4, 13, TRUE);
    GFL_BitmapFill(BmpWindow_GetBitmap(wk->msgWin), 0);
    win = wk->msgWin;
    BmpWindow_FlushChar(win);
    BmpWindow_FlushMap(win);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win));
}

static void Upload_BmpWindowDelete(WorldTradeWork *wk) {
    WorldTrade_PrintClear(&wk->print);
    BmpWindow_Free(wk->msgWin);
}

static void Upload_InitWork(WorldTradeWork *wk) {
    wk->talkString = GFL_StringBufCreate(180, HEAPID_WORLDTRADE);
}

static void Upload_FreeWork(WorldTradeWork *wk) {
    GFL_StringBufFree(wk->talkString);
}

static int Upload_SubSequenceStart(WorldTradeWork *wk) {
    switch (wk->subProcessMode) {
    case WT_MODE_UPLOAD:
        Enter_MessagePrintNoStream(wk, wk->messageManager, 0x18, 1, 0xf0f);
        WorldTrade_SetNextSequence(wk, UPLOAD_SEQUENCE_MES_WAIT, UPLOAD_SEQUENCE_EVIL_CHECK_START);
        wk->evilCheckRetry = 0;
        wk->nameCheckNextSequence = UPLOAD_SEQUENCE_UPLOAD_START;
        break;
    case WT_MODE_DOWNLOAD:
        Enter_MessagePrintNoStream(wk, wk->messageManager, 0x18, 1, 0xf0f);
        WorldTrade_SetNextSequence(wk, UPLOAD_SEQUENCE_MES_WAIT, UPLOAD_SEQUENCE_DOWNLOAD_START);
        break;
    case WT_MODE_EXCHANGE:
        Enter_MessagePrintNoStream(wk, wk->messageManager, 0x18, 1, 0xf0f);
        WorldTrade_SetNextSequence(wk, UPLOAD_SEQUENCE_MES_WAIT, UPLOAD_SEQUENCE_EVIL_CHECK_START);
        wk->evilCheckRetry = 0;
        wk->nameCheckNextSequence = UPLOAD_SEQUENCE_EXCHANGE_START;
        break;
    case WT_MODE_DOWNLOAD_EX:
        Enter_MessagePrintNoStream(wk, wk->messageManager, 0x18, 1, 0xf0f);
        WorldTrade_SetNextSequence(wk, UPLOAD_SEQUENCE_MES_WAIT, UPLOAD_SEQUENCE_DOWNLOAD_EX_START);
        wk->subOutFlag = 1;
        break;
    case WT_MODE_SERVER_CHECK:
        Enter_MessagePrintNoStream(wk, wk->messageManager, 0x18, 1, 0xf0f);
        WorldTrade_SetNextSequence(wk, UPLOAD_SEQUENCE_MES_WAIT, UPLOAD_SEQUENCE_SERVER_TRADE_CHECK);
        break;
    case WT_MODE_POKEMON_EVO_SAVE:
        Enter_MessagePrintNoStream(wk, wk->messageManager, 0x9a, 1, 0xf0f);
        wk->subprocessSequence = UPLOAD_SEQUENCE_NOW_SAVE_MESSAGE;
        wk->subNextProcess = WORLDTRADE_TITLE;
        GFL_NetSetIconScreen(TRUE, HEAPID_WORLDTRADE);
        break;
    default:
        GFL_ASSERT(0);
        break;
    }
    WorldTrade_TimeIconAdd(wk);
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceEvilCheckStart(WorldTradeWork *wk) {
    PartyPkm *pkm = (PartyPkm *)wk->uploadPokemonData.postData;
    BOOL ret;

    // Keep the Pokémon as it was before the check, for the trade demo
    copyPartyPkm(pkm, wk->demoPokemon);
    wk->uploadPokemonData.countryCode = Country_GetValidCountry(
        wk->uploadPokemonData.countryCode, wk->uploadPokemonData.localCode, wk->uploadPokemonData.langCode);
    wk->uploadPokemonData.localCode = Country_GetValidRegion(
        wk->uploadPokemonData.countryCode, wk->uploadPokemonData.localCode, wk->uploadPokemonData.langCode);
    wk->evilCheck =
        NHttpRap_Create(HEAPID_WORLDTRADE, PlayerInfo_GetProfileId(wk->param->mystatus), wk->wifiLoginBuffer);
    NHttpRap_BeginPost(wk->evilCheck, HEAPID_WORLDTRADE, PokemonParty_GetPkmRawSize(), 1);
    NHttpRap_AddPostData(wk->evilCheck, pkm, PokemonParty_GetPkmRawSize());
    ret = NHttpRap_SendValidate(wk->evilCheck);
    GFL_ASSERT(ret);
    ret = NHttpRap_StartRequest(wk->evilCheck) == 0;
    GFL_ASSERT(ret);
    wk->subprocessSequence = UPLOAD_SEQUENCE_EVIL_CHECK_RESULT;
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceEvilCheckResult(WorldTradeWork *wk) {
    int status = NHttpRap_GetStatus(wk->evilCheck);
    int ret = NHttpRap_Poll(wk->evilCheck);

    if (ret == 0) {
        void *body = NHttpRap_GetAnswer(wk->evilCheck);

        switch (status) {
        case HTTP_STATUS_BAD_REQUEST:
            GFL_NetErrRecordWifi(0x41);
            GFL_NetErrShow(0);
            NHttpRap_EndRequest(wk->evilCheck);
            NHttpRap_FreePostData(wk->evilCheck);
            NHttpRap_Destroy(wk->evilCheck);
            wk->subprocessSequence = UPLOAD_SEQUENCE_ERROR_END;
            return WT_SEQUENCE_MAIN;
        case HTTP_STATUS_UNAUTHORIZED:
            GFL_NetErrRecordWifi(0x42);
            GFL_NetErrShow(0);
            NHttpRap_EndRequest(wk->evilCheck);
            NHttpRap_FreePostData(wk->evilCheck);
            NHttpRap_Destroy(wk->evilCheck);
            wk->subprocessSequence = UPLOAD_SEQUENCE_ERROR_END;
            return WT_SEQUENCE_MAIN;
        case HTTP_STATUS_REQUEST_TIMEOUT:
            GFL_NetErrRecordWifi(0x44);
            GFL_NetErrShow(0);
            NHttpRap_EndRequest(wk->evilCheck);
            NHttpRap_FreePostData(wk->evilCheck);
            NHttpRap_Destroy(wk->evilCheck);
            wk->subprocessSequence = UPLOAD_SEQUENCE_ERROR_END;
            return WT_SEQUENCE_MAIN;
        default:
            GFL_NetErrRecordWifi(0x43);
            GFL_NetErrShow(0);
            NHttpRap_EndRequest(wk->evilCheck);
            NHttpRap_FreePostData(wk->evilCheck);
            NHttpRap_Destroy(wk->evilCheck);
            wk->subprocessSequence = UPLOAD_SEQUENCE_ERROR_END;
            return WT_SEQUENCE_MAIN;
        case HTTP_STATUS_OK:
            wk->evilCheckStatus = NHttpRap_GetCheckStatus(body);
            wk->evilCheckResult = NHttpRap_GetCheckResult(body, 0);
            MI_CpuCopy8(NHttpRap_GetCheckSignature(body, 1), wk->evilCheckSign, sizeof(wk->evilCheckSign));
            NHttpRap_FreePostData(wk->evilCheck);
            NHttpRap_Destroy(wk->evilCheck);
            if (wk->evilCheckStatus == 0) {
                if (wk->evilCheckResult == 0) {
                    wk->subprocessSequence = UPLOAD_SEQUENCE_NAME_CHECK_START;
                } else if (wk->evilCheckRetry == 0) {
                    // Check once more with the trainer's name replaced
                    wk->evilCheckRetry++;
                    wk->subprocessSequence = UPLOAD_SEQUENCE_EVIL_CHECK_START;
                    Upload_ReplaceBadName((PartyPkm *)wk->uploadPokemonData.postData, HEAPID_WORLDTRADE);
                } else {
                    wk->connectErrorNumber = -7;
                    wk->subprocessSequence = UPLOAD_SEQUENCE_RETURN_TITLE_MESSAGE;
                }
            } else if (wk->evilCheckRetry == 0) {
                wk->evilCheckRetry++;
                wk->subprocessSequence = UPLOAD_SEQUENCE_EVIL_CHECK_START;
                Upload_ReplaceBadName((PartyPkm *)wk->uploadPokemonData.postData, HEAPID_WORLDTRADE);
            } else {
                wk->connectErrorNumber = -7;
                wk->subprocessSequence = UPLOAD_SEQUENCE_RETURN_TITLE_MESSAGE;
            }
            break;
        }
    } else if (ret != NHTTP_STATUS_RUNNING) {
        wk->connectErrorNumber = -15;
        wk->subprocessSequence = UPLOAD_SEQUENCE_ERROR_MESSAGE;
        NHttpRap_FreePostData(wk->evilCheck);
        NHttpRap_Destroy(wk->evilCheck);
        GFL_NetErrShutdown();
        NetState_ClearWifiError();
        GFL_NetErrClear();
        NetState_ClearError();
    }
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceNameCheckStart(WorldTradeWork *wk) {
    StrBuf *name = GFL_StringBufCreate(8, HEAPID_WORLDTRADE);
    const u16 *str;
    u32 i;

    GFL_StringBufLoadFixedString(name, wk->uploadPokemonData.name, 8);
    MI_CpuFill8(&wk->nameCheck, 0, sizeof(WorldTradeNameCheck));
    wk->nameCheck.heapId = HEAPID_WORLDTRADE;
    str = GFL_StringBufGetStringPtr(name);
    for (i = 0; i < GFL_StringBufGetCharCount(name) + 1; i++) {
        u16 c = str[i];

        if (c == GFL_StringBufGetTerminator()) {
            wk->nameCheck.name[i] = 0;
        } else {
            wk->nameCheck.name[i] = c;
        }
    }
    wk->nameCheck.words = wk->nameCheck.name;
    wk->nameCheck.badWordCount = 0;
    DWC_CheckProfanityExAsync(&wk->nameCheck.words, 1, NULL, 0, wk->nameCheck.result, &wk->nameCheck.badWordCount,
                              0x80);
    GFL_StringBufFree(name);
    wk->subprocessSequence = UPLOAD_SEQUENCE_NAME_CHECK_WAIT;
    wk->timeoutCount = 0;
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceNameCheckWait(WorldTradeWork *wk) {
    BOOL done = DWC_CheckProfanityProcess() == DWC_PROF_STATE_SUCCESS;
    BOOL bad;

    if (done) {
        bad = wk->nameCheck.badWordCount > 0;
    }
    if (done) {
        if (bad) {
            // A bad name is replaced with the version's default
            u16 *dest = wk->uploadPokemonData.name;
            MsgData *msgData =
                GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_NAME_INPUT, HEAPID_WORLDTRADE);
            StrBuf *str = GFL_MessageDataLoadStringBufferNew(msgData, DEFAULT_NAME_MESSAGE);
            const u16 *src;
            int i;

            GFL_MessageDataFree(msgData);
            src = GFL_StringBufGetStringPtr(str);
            for (i = 0; i < 7 && i < GFL_StringBufGetCharCount(str); i++) {
                dest[i] = src[i];
            }
            dest[i] = GFL_StringBufGetTerminator();
            GFL_StringBufFree(str);
        }
        wk->subprocessSequence = wk->nameCheckNextSequence;
    } else if (wk->timeoutCount++ == UPLOAD_TIMEOUT) {
        wk->connectErrorNumber = -5;
        wk->subprocessSequence = UPLOAD_SEQUENCE_ERROR_MESSAGE;
        GFL_NetErrShutdown();
        NetState_ClearWifiError();
        GFL_NetErrClear();
        NetState_ClearError();
    }
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceUploadStart(WorldTradeWork *wk) {
    DpwTr_Upload(&wk->uploadPokemonData, wk->evilCheckSign, sizeof(wk->evilCheckSign));
    wk->subprocessSequence = UPLOAD_SEQUENCE_UPLOAD_RESULT;
    wk->timeoutCount = 0;
    Upload_SetSaveNextSequence(wk, UPLOAD_SEQUENCE_UPLOAD_FINISH, UPLOAD_SEQUENCE_UPLOAD_SUCCESS_MESSAGE);
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceUploadResult(WorldTradeWork *wk) {
    if (DpwTr_IsFinished()) {
        s32 result = DpwTr_GetResult();

        wk->timeoutCount = 0;
        switch (result) {
        case DPW_TR_RESULT_SUCCESS:
            Upload_UploadPokemonDataDelete(wk, TRUE);
            RecordAddOne(wk->param->record, 0x1c);
            wk->subprocessSequence = UPLOAD_SEQUENCE_SAVE;
            break;
        case DPW_TR_RESULT_CROWDED:
            wk->connectErrorNumber = result;
            wk->subprocessSequence = UPLOAD_SEQUENCE_ERROR_MESSAGE;
            GFL_NetErrShutdown();
            NetState_ClearWifiError();
            GFL_NetErrClear();
            NetState_ClearError();
            break;
        case DPW_TR_RESULT_ALREADY_DEPOSITED:
        case -6:
        case -7:
        case -8:
        case -9:
        case -10:
        case -11:
            wk->connectErrorNumber = result;
            wk->subprocessSequence = UPLOAD_SEQUENCE_RETURN_TITLE_MESSAGE;
            break;
        case DPW_TR_RESULT_NOT_FOUND:
        case DPW_TR_RESULT_CANCELED:
            wk->connectErrorNumber = result;
            wk->subprocessSequence = UPLOAD_SEQUENCE_RETURN_TITLE_MESSAGE;
            break;
        case DPW_TR_RESULT_SERVER_MAINTENANCE:
        case -14:
        case -15:
            wk->connectErrorNumber = result;
            wk->subprocessSequence = UPLOAD_SEQUENCE_ERROR_MESSAGE;
            GFL_NetErrShutdown();
            NetState_ClearWifiError();
            GFL_NetErrClear();
            NetState_ClearError();
            break;
        case DPW_TR_RESULT_ERROR:
            WorldTrade_ShowFatalError(wk);
            break;
        }
    } else if (++wk->timeoutCount == UPLOAD_TIMEOUT) {
        WorldTrade_ShowFatalError(wk);
    }
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceUploadFinish(WorldTradeWork *wk) {
    DpwTr_UploadFinish();
    wk->subprocessSequence = UPLOAD_SEQUENCE_UPLOAD_FINISH_RESULT;
    wk->timeoutCount = 0;
    wk->depositFlag = 1;
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceUploadFinishResult(WorldTradeWork *wk) {
    if (DpwTr_IsFinished()) {
        s32 result = DpwTr_GetResult();

        wk->timeoutCount = 0;
        switch (result) {
        case DPW_TR_RESULT_SUCCESS:
            wk->serverWaitTime = 0;
            wk->subprocessSequence = UPLOAD_SEQUENCE_SAVE_LAST;
            break;
        case DPW_TR_RESULT_NOT_FOUND:
        case DPW_TR_RESULT_CANCELED:
            wk->connectErrorNumber = result;
            wk->subprocessSequence = UPLOAD_SEQUENCE_RETURN_TITLE_MESSAGE;
            break;
        case DPW_TR_RESULT_CROWDED:
        case DPW_TR_RESULT_SERVER_MAINTENANCE:
        case DPW_TR_RESULT_ALREADY_TRADED:
        case DPW_TR_RESULT_ALREADY_DEPOSITED:
        case -14:
        case -15:
            WorldTrade_ShowFatalError(wk);
            break;
        case DPW_TR_RESULT_ERROR:
            WorldTrade_ShowFatalError(wk);
            break;
        }
    } else if (++wk->timeoutCount == UPLOAD_TIMEOUT) {
        WorldTrade_ShowFatalError(wk);
    }
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceDownloadStart(WorldTradeWork *wk) {
    DpwTr_Download(&wk->uploadPokemonData);
    wk->subprocessSequence = UPLOAD_SEQUENCE_DOWNLOAD_RESULT;
    wk->timeoutCount = 0;
    Upload_SetSaveNextSequence(wk, UPLOAD_SEQUENCE_DOWNLOAD_FINISH, UPLOAD_SEQUENCE_DOWNLOAD_SUCCESS_MESSAGE);
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceDownloadResult(WorldTradeWork *wk) {
    if (DpwTr_IsFinished()) {
        s32 result = DpwTr_GetResult();

        wk->timeoutCount = 0;
        switch (result) {
        case DPW_TR_RESULT_SUCCESS:
            if (wk->uploadPokemonData.isTrade) {
                // Traded in the meantime: take back the Pokémon it was traded for
                wk->subprocessSequence = UPLOAD_SEQUENCE_SERVER_TRADE_CHECK;
            } else {
                Upload_DownloadPokemonDataAdd(wk, WorldTradeData_GetPkmPtr(wk->param->worldtrade_data),
                                              WorldTradeData_GetReturnBox(wk->param->worldtrade_data),
                                              wk->uploadPokemonData.isTrade);
                wk->subprocessSequence = UPLOAD_SEQUENCE_SAVE;
            }
            break;
        case DPW_TR_RESULT_ALREADY_TRADED:
            wk->subprocessSequence = UPLOAD_SEQUENCE_ERROR_MESSAGE;
            GFL_NetErrShutdown();
            NetState_ClearWifiError();
            GFL_NetErrClear();
            NetState_ClearError();
            break;
        case DPW_TR_RESULT_NOT_FOUND:
            wk->subprocessSequence = UPLOAD_SEQUENCE_ERROR_MESSAGE;
            GFL_NetErrShutdown();
            NetState_ClearWifiError();
            GFL_NetErrClear();
            NetState_ClearError();
            break;
        case DPW_TR_RESULT_CANCELED:
            wk->connectErrorNumber = result;
            wk->subprocessSequence = UPLOAD_SEQUENCE_RETURN_TITLE_MESSAGE;
            break;
        case DPW_TR_RESULT_SERVER_MAINTENANCE:
        case -14:
        case -15:
            wk->connectErrorNumber = result;
            wk->subprocessSequence = UPLOAD_SEQUENCE_ERROR_MESSAGE;
            GFL_NetErrShutdown();
            NetState_ClearWifiError();
            GFL_NetErrClear();
            NetState_ClearError();
            break;
        case DPW_TR_RESULT_ERROR:
            WorldTrade_ShowFatalError(wk);
            break;
        }
    } else if (++wk->timeoutCount == UPLOAD_TIMEOUT) {
        WorldTrade_ShowFatalError(wk);
    }
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceDownloadFinish(WorldTradeWork *wk) {
    DpwTr_ReturnFinish();
    wk->subprocessSequence = UPLOAD_SEQUENCE_DOWNLOAD_FINISH_RESULT;
    wk->timeoutCount = 0;
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceDownloadFinishResult(WorldTradeWork *wk) {
    if (DpwTr_IsFinished()) {
        s32 result = DpwTr_GetResult();

        wk->timeoutCount = 0;
        switch (result) {
        case DPW_TR_RESULT_SUCCESS:
            wk->subprocessSequence = UPLOAD_SEQUENCE_SAVE_LAST;
            break;
        case DPW_TR_RESULT_ALREADY_DEPOSITED:
        case DPW_TR_RESULT_NOT_FOUND:
        case DPW_TR_RESULT_ALREADY_TRADED:
            WorldTrade_ShowFatalError(wk);
            break;
        case -15:
        case -14:
        case DPW_TR_RESULT_CANCELED:
        case DPW_TR_RESULT_SERVER_MAINTENANCE:
            WorldTrade_ShowFatalError(wk);
            break;
        case DPW_TR_RESULT_ERROR:
            WorldTrade_ShowFatalError(wk);
            break;
        }
    } else if (++wk->timeoutCount == UPLOAD_TIMEOUT) {
        WorldTrade_ShowFatalError(wk);
    }
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceExchangeStart(WorldTradeWork *wk) {
    DpwTr_Exchange(wk->downloadPokemonData[wk->touchTrainerPosition].id, &wk->uploadPokemonData,
                   &wk->exchangePokemonData, wk->evilCheckSign, sizeof(wk->evilCheckSign));
    Upload_SetSaveNextSequence(wk, UPLOAD_SEQUENCE_EXCHANGE_FINISH, UPLOAD_SEQUENCE_EXCHANGE_SUCCESS_MESSAGE);
    wk->subprocessSequence = UPLOAD_SEQUENCE_EXCHANGE_RESULT;
    wk->timeoutCount = 0;
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceExchangeResult(WorldTradeWork *wk) {
    if (DpwTr_IsFinished()) {
        s32 result = DpwTr_GetResult();

        wk->timeoutCount = 0;
        switch (result) {
        case DPW_TR_RESULT_SUCCESS:
            wk->subprocessSequence = UPLOAD_SEQUENCE_SAVE;
            Upload_UploadPokemonDataDelete(wk, FALSE);
            Upload_ExchangePokemonDataAdd(wk, (PartyPkm *)wk->exchangePokemonData.postData, &wk->uploadPokemonData,
                                          &wk->exchangePokemonData, wk->boxTrayNumber);
            Upload_WifiHistoryDataSet(wk->param->wifihistory, &wk->exchangePokemonData);
            Upload_MakeTradeExchangeInfo(wk, (PartyPkm *)wk->exchangePokemonData.postData, &wk->exchangePokemonData,
                                         (PartyPkm *)wk->uploadPokemonData.postData);
            break;
        case DPW_TR_RESULT_ALREADY_DEPOSITED:
            wk->connectErrorNumber = result;
            wk->subprocessSequence = UPLOAD_SEQUENCE_EXCHANGE_FAILED_MESSAGE;
            break;
        case -6:
        case -7:
        case -8:
        case -9:
        case -10:
        case -11:
            wk->connectErrorNumber = result;
            wk->subprocessSequence = UPLOAD_SEQUENCE_RETURN_TITLE_MESSAGE;
            break;
        case DPW_TR_RESULT_CANCELED:
            wk->connectErrorNumber = result;
            wk->subprocessSequence = UPLOAD_SEQUENCE_RETURN_TITLE_MESSAGE;
            break;
        case DPW_TR_RESULT_SERVER_MAINTENANCE:
        case -14:
        case -15:
            wk->connectErrorNumber = result;
            wk->subprocessSequence = UPLOAD_SEQUENCE_ERROR_MESSAGE;
            GFL_NetErrShutdown();
            NetState_ClearWifiError();
            GFL_NetErrClear();
            NetState_ClearError();
            break;
        case DPW_TR_RESULT_ERROR:
            WorldTrade_ShowFatalError(wk);
            break;
        }
    } else if (++wk->timeoutCount == UPLOAD_TIMEOUT) {
        WorldTrade_ShowFatalError(wk);
    }
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceExchangeFinish(WorldTradeWork *wk) {
    DpwTr_ExchangeFinish();
    wk->subprocessSequence = UPLOAD_SEQUENCE_EXCHANGE_FINISH_RESULT;
    wk->timeoutCount = 0;
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceExchangeFinishResult(WorldTradeWork *wk) {
    if (DpwTr_IsFinished()) {
        s32 result = DpwTr_GetResult();

        wk->timeoutCount = 0;
        switch (result) {
        case DPW_TR_RESULT_SUCCESS:
            wk->subprocessSequence = UPLOAD_SEQUENCE_SAVE_LAST;
            break;
        case DPW_TR_RESULT_ALREADY_DEPOSITED:
            WorldTrade_ShowFatalError(wk);
            break;
        case -15:
        case -14:
        case DPW_TR_RESULT_CANCELED:
        case DPW_TR_RESULT_SERVER_MAINTENANCE:
            WorldTrade_ShowFatalError(wk);
            break;
        case DPW_TR_RESULT_ERROR:
            WorldTrade_ShowFatalError(wk);
            break;
        }
    } else if (++wk->timeoutCount == UPLOAD_TIMEOUT) {
        WorldTrade_ShowFatalError(wk);
    }
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceServerTradeCheck(WorldTradeWork *wk) {
    DpwTr_GetTradeResult(&wk->uploadPokemonData);
    wk->subprocessSequence = UPLOAD_SEQUENCE_SERVER_TRADE_CHECK_RESULT;
    wk->timeoutCount = 0;
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceServerTradeCheckResult(WorldTradeWork *wk) {
    if (DpwTr_IsFinished()) {
        s32 result = DpwTr_GetResult();

        wk->timeoutCount = 0;
        switch (result) {
        case DPW_TR_TRADE_NOT_TRADED:
            // Not traded
            wk->subprocessSequence = UPLOAD_SEQUENCE_SERVER_DOWNLOAD;
            break;
        case DPW_TR_TRADE_TRADED:
            // Traded: check that the Pokémon received fits
            wk->depositFlag = 1;
            switch (Upload_MyPokemonPocketFullCheck(wk, &wk->uploadPokemonData)) {
            case UPLOAD_STORAGE_FULL:
                WorldTrade_TimeIconDel(wk);
                Enter_MessagePrintNoStream(wk, wk->messageManager, 0x23, 1, 0xf0f);
                WorldTrade_SetNextSequence(wk, UPLOAD_SEQUENCE_MES_WAIT_BUTTON, UPLOAD_SEQUENCE_SERVER_TRADE_CHECK_END);
                break;
            case UPLOAD_STORAGE_MAIL_PARTY_FULL:
                WorldTrade_TimeIconDel(wk);
                Enter_MessagePrintNoStream(wk, wk->messageManager, 0x29, 1, 0xf0f);
                WorldTrade_SetNextSequence(wk, UPLOAD_SEQUENCE_MES_WAIT_BUTTON, UPLOAD_SEQUENCE_SERVER_TRADE_CHECK_END);
                break;
            case UPLOAD_STORAGE_AVAILABLE:
                wk->subprocessSequence = UPLOAD_SEQUENCE_DOWNLOAD_EX_START;
                wk->subOutFlag = 1;
                wk->checkEvolution = 1;
                break;
            }
            break;
        case DPW_TR_RESULT_ALREADY_TRADED:
            // The deposited Pokémon is gone from the server: take back the save's copy
            wk->depositFlag = 0;
            if (WorldTradeData_GetFlag(wk->param->worldtrade_data)) {
                PartyPkm *pkm = WorldTrade_AllocPartyPkm(HEAPID_WORLDTRADE);

                WorldTradeData_GetPkm(wk->param->worldtrade_data, pkm);
                loadPokemonNicknameToStringBuffer(wk->wordSet, 0, pkm);
                wk->errorMesNumber = 2;
                wk->subprocessSequence = UPLOAD_SEQUENCE_TIMEOUT_SAVE;
                Upload_DownloadPokemonDataAdd(wk, pkm, WorldTradeData_GetReturnBox(wk->param->worldtrade_data), FALSE);
                WorldTradeData_SetFlag(wk->param->worldtrade_data, 0);
                GFL_HeapFree(pkm);
            } else {
                Upload_ReturnProcess(wk);
            }
            break;
        case DPW_TR_RESULT_NOT_FOUND:
            wk->depositFlag = 0;
            if (WorldTradeData_GetFlag(wk->param->worldtrade_data)) {
                PartyPkm *pkm = WorldTrade_AllocPartyPkm(HEAPID_WORLDTRADE);

                WorldTradeData_GetPkm(wk->param->worldtrade_data, pkm);
                loadPokemonNicknameToStringBuffer(wk->wordSet, 0, pkm);
                wk->errorMesNumber = 3;
                wk->subprocessSequence = UPLOAD_SEQUENCE_TIMEOUT_SAVE;
                WorldTradeData_SetFlag(wk->param->worldtrade_data, 0);
                GFL_HeapFree(pkm);
            }
            break;
        case DPW_TR_RESULT_SERVER_MAINTENANCE:
        case DPW_TR_RESULT_CANCELED:
        case -14:
        case -15:
            wk->connectErrorNumber = result;
            wk->subprocessSequence = UPLOAD_SEQUENCE_ERROR_MESSAGE;
            GFL_NetErrShutdown();
            NetState_ClearWifiError();
            GFL_NetErrClear();
            NetState_ClearError();
            break;
        case DPW_TR_RESULT_ERROR:
            WorldTrade_ShowFatalError(wk);
            break;
        }
    } else if (++wk->timeoutCount == UPLOAD_TIMEOUT) {
        WorldTrade_ShowFatalError(wk);
    }
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceServerTradeCheckEnd(WorldTradeWork *wk) {
    WorldTrade_SubProcessChange(wk, WORLDTRADE_TITLE, 0);
    wk->subprocessSequence = UPLOAD_SEQUENCE_END;
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceServerDownload(WorldTradeWork *wk) {
    DpwTr_Download(&wk->uploadPokemonData);
    wk->subprocessSequence = UPLOAD_SEQUENCE_SERVER_DOWNLOAD_RESULT;
    wk->timeoutCount = 0;
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceServerDownloadResult(WorldTradeWork *wk) {
    if (DpwTr_IsFinished()) {
        s32 result = DpwTr_GetResult();

        wk->timeoutCount = 0;
        switch (result) {
        case DPW_TR_RESULT_SUCCESS:
            if (Upload_DuplicateCheck(wk)) {
                // The server still has the Pokémon the save took back: delete it there
                wk->subprocessSequence = UPLOAD_SEQUENCE_SERVER_POKEMON_DELETE;
                wk->depositFlag = 0;
                return WT_SEQUENCE_MAIN;
            }
            wk->depositFlag = 1;
            break;
        case DPW_TR_RESULT_ALREADY_TRADED:
            wk->depositFlag = 0;
            break;
        case DPW_TR_RESULT_SERVER_MAINTENANCE:
        case DPW_TR_RESULT_CANCELED:
        case -14:
        case -15:
            wk->connectErrorNumber = result;
            wk->subprocessSequence = UPLOAD_SEQUENCE_ERROR_MESSAGE;
            GFL_NetErrShutdown();
            NetState_ClearWifiError();
            GFL_NetErrClear();
            NetState_ClearError();
            return WT_SEQUENCE_MAIN;
        case DPW_TR_RESULT_ERROR:
            WorldTrade_ShowFatalError(wk);
            return WT_SEQUENCE_MAIN;
        case DPW_TR_RESULT_CROWDED:
        case DPW_TR_RESULT_NOT_FOUND:
        case DPW_TR_RESULT_ALREADY_DEPOSITED:
        case -6:
        case -7:
        case -8:
        case -9:
        case -10:
        case -11:
        default:
            break;
        }
        Upload_ReturnProcess(wk);
    } else if (++wk->timeoutCount == UPLOAD_TIMEOUT) {
        WorldTrade_ShowFatalError(wk);
    }
    return WT_SEQUENCE_MAIN;
}

// Goes back to the screen that started the server check
static void Upload_ReturnProcess(WorldTradeWork *wk) {
    switch (wk->subReturnProcess) {
    case WORLDTRADE_TITLE:
        WorldTrade_SubProcessChange(wk, WORLDTRADE_TITLE, 0);
        wk->subprocessSequence = UPLOAD_SEQUENCE_END;
        break;
    case WORLDTRADE_MY_POKEMON:
        WorldTrade_SubProcessChange(wk, WORLDTRADE_MY_POKEMON, 3);
        wk->subprocessSequence = UPLOAD_SEQUENCE_END;
        break;
    }
}

static void Upload_MakeTradeExchangeInfo(WorldTradeWork *wk, PartyPkm *received, Dpw_Tr_Data *trainerData,
                                         PartyPkm *sent) {
    PlayerInfo *partner;
    PlayerInfo *visitorInfo;
    GameData *gameData;
    PlayerInfo *avenuePartner;
    JoinAvenueSave *joinAvenue;
    void *entry;
    UnityTowerVisitor visitor;
    BOOL otherColor;

    RecordAddOne(wk->param->record, 0x10);
    Misc_AddMetTrainer(getHollow_RivalData(wk->param->savedata), trainerData->trainerID);

    partner = WorldTrade_MakePartnerStatus(trainerData);
    PalettePadFriendList_AddPlayer(getPalettePadFriendListAddress(wk->param->savedata), partner);
    GFL_HeapFree(partner);

    visitorInfo = WorldTrade_MakePartnerStatus(trainerData);
    MI_CpuFill8(&visitor, 0, sizeof(UnityTowerVisitor));
    PlayerInfo_Copy(visitorInfo, &visitor.info);
    visitor.sentSpecies = sent != NULL ? (u16)PokemonParty_GetParam(sent, PKM_PARAM_SPECIES, NULL)
                                       : (u16)trainerData->postSimple.characterNo;
    otherColor = FALSE;
    visitor.receivedSpecies = PokemonParty_GetParam(received, PKM_PARAM_SPECIES, NULL);
    visitor.hobby = trainerData->hobby;
    visitor.ratingLevel = trainerData->ratingLevel;
    visitor.countryCount = trainerData->countryCount;
    UnityTowerSurvey_RegisterTrade(wk->param->wifihistory, &visitor);
    GFL_HeapFree(visitorInfo);

    gameData = GSYS_GetGameData(wk->param->gsys);
    avenuePartner = WorldTrade_MakePartnerStatus(trainerData);
    joinAvenue = SaveControl_GetJoinAvenue(wk->param->savedata);
    entry = JoinAvenueEntry_Create(HEAPID_TAIL(HEAPID_WORLDTRADE));
    JoinAvenueEntry_Init(entry, avenuePartner, PokemonParty_GetParam(received, PKM_PARAM_SPECIES, NULL), 6);
    JoinAvenue_Add(joinAvenue, gameData, entry, 2);
    JoinAvenueEntry_Free(entry);
    GFL_HeapFree(avenuePartner);

    // A trade with the other color earns a medal
    if (trainerData->versionCode == OTHER_COLOR || trainerData->versionCode == OTHER_COLOR_2) {
        otherColor = TRUE;
    }
    if (otherColor) {
        MedalBox_GiveMedal(SaveControl_GetMedalBox(GameData_GetSaveControl(GSYS_GetGameData(wk->param->gsys))), 0xa5);
    }
}

static int Upload_SubSequenceCancel(WorldTradeWork *wk) {
    wk->timeoutCount = 0;
    DpwTr_Cancel();
    wk->subprocessSequence = UPLOAD_SEQUENCE_CANCEL_WAIT;
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceCancelWait(WorldTradeWork *wk) {
    if (DpwTr_IsFinished()) {
        switch (DpwTr_GetResult()) {
        case DPW_TR_RESULT_CANCELED:
            wk->subprocessSequence = UPLOAD_SEQUENCE_SERVER_SERVICE_END;
            break;
        case DPW_TR_RESULT_SERVER_MAINTENANCE:
        case -14:
        case -15:
            wk->subprocessSequence = UPLOAD_SEQUENCE_SERVER_SERVICE_END;
            break;
        case DPW_TR_RESULT_ERROR:
            WorldTrade_ShowFatalError(wk);
            break;
        }
    } else if (++wk->timeoutCount == UPLOAD_TIMEOUT) {
        wk->subprocessSequence = UPLOAD_SEQUENCE_SERVER_SERVICE_END;
    }
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceServerServiceEnd(WorldTradeWork *wk) {
    DpwTr_End();
    WorldTrade_TimeIconDel(wk);
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, HEAPID_WORLDTRADE);
    wk->subprocessSequence = UPLOAD_SEQUENCE_START;
    return WT_SEQUENCE_FADEOUT;
}

static int Upload_SubSequenceDownloadExStart(WorldTradeWork *wk) {
    Upload_DownloadPokemonDataAdd(wk, (PartyPkm *)wk->uploadPokemonData.postData,
                                  WorldTradeData_GetReturnBox(wk->param->worldtrade_data),
                                  wk->uploadPokemonData.isTrade);
    Upload_WifiHistoryDataSet(wk->param->wifihistory, &wk->uploadPokemonData);
    Upload_MakeTradeExchangeInfo(wk, (PartyPkm *)wk->uploadPokemonData.postData, &wk->uploadPokemonData, NULL);
    WorldTradeData_SetFlag(wk->param->worldtrade_data, 0);
    wk->subprocessSequence = UPLOAD_SEQUENCE_SAVE;
    Upload_SetSaveNextSequence(wk, UPLOAD_SEQUENCE_DOWNLOAD_EX_FINISH, UPLOAD_SEQUENCE_DOWNLOAD_SUCCESS_MESSAGE);
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceDownloadExFinish(WorldTradeWork *wk) {
    DpwTr_DeleteFinish();
    wk->subprocessSequence = UPLOAD_SEQUENCE_DOWNLOAD_EX_FINISH_RESULT;
    wk->timeoutCount = 0;
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceDownloadExFinishResult(WorldTradeWork *wk) {
    if (DpwTr_IsFinished()) {
        s32 result = DpwTr_GetResult();

        wk->timeoutCount = 0;
        switch (result) {
        case DPW_TR_RESULT_SUCCESS:
            wk->subprocessSequence = UPLOAD_SEQUENCE_SAVE_LAST;
            break;
        case DPW_TR_RESULT_ALREADY_TRADED:
            wk->connectErrorNumber = result;
            wk->subprocessSequence = UPLOAD_SEQUENCE_ERROR_MESSAGE;
            GFL_NetErrShutdown();
            NetState_ClearWifiError();
            GFL_NetErrClear();
            NetState_ClearError();
            break;
        case DPW_TR_RESULT_NOT_FOUND:
        case DPW_TR_RESULT_CANCELED:
            wk->connectErrorNumber = result;
            // fallthrough
        case DPW_TR_RESULT_SERVER_MAINTENANCE:
        case -14:
        case -15:
            WorldTrade_ShowFatalError(wk);
            break;
        case DPW_TR_RESULT_ERROR:
            WorldTrade_ShowFatalError(wk);
            break;
        }
    } else if (++wk->timeoutCount == UPLOAD_TIMEOUT) {
        WorldTrade_ShowFatalError(wk);
    }
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceMain(WorldTradeWork *wk) {
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceUploadSuccessMessage(WorldTradeWork *wk) {
    wk->depositFlag = 1;
    WorldTrade_SubProcessChange(wk, WORLDTRADE_DEMO, WT_MODE_UPLOAD);
    wk->subprocessSequence = UPLOAD_SEQUENCE_END;
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceDownloadSuccessMessage(WorldTradeWork *wk) {
    wk->depositFlag = 0;
    WorldTrade_SubProcessChange(wk, WORLDTRADE_DEMO, WT_MODE_DOWNLOAD);
    wk->subprocessSequence = UPLOAD_SEQUENCE_END;
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceExchangeSuccessMessage(WorldTradeWork *wk) {
    WorldTrade_SubProcessChange(wk, WORLDTRADE_DEMO, WT_MODE_EXCHANGE);
    wk->subprocessSequence = UPLOAD_SEQUENCE_END;
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceDownloadExSuccessMessage(WorldTradeWork *wk) {
    wk->depositFlag = 0;
    WorldTrade_SubProcessChange(wk, WORLDTRADE_DEMO, WT_MODE_DOWNLOAD_EX);
    wk->subprocessSequence = UPLOAD_SEQUENCE_SAVE;
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceServerPokemonDelete(WorldTradeWork *wk) {
    DpwTr_ReturnFinish();
    wk->subprocessSequence = UPLOAD_SEQUENCE_SERVER_POKEMON_DELETE_WAIT;
    wk->timeoutCount = 0;
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceServerPokemonDeleteWait(WorldTradeWork *wk) {
    if (DpwTr_IsFinished()) {
        s32 result = DpwTr_GetResult();

        wk->timeoutCount = 0;
        switch (result) {
        case DPW_TR_RESULT_SUCCESS:
            Upload_ReturnProcess(wk);
            break;
        case DPW_TR_RESULT_ALREADY_TRADED:
            Upload_ReturnProcess(wk);
            // fallthrough
        case DPW_TR_RESULT_NOT_FOUND:
            Upload_ReturnProcess(wk);
            // fallthrough
        case DPW_TR_RESULT_ALREADY_DEPOSITED:
            wk->connectErrorNumber = result;
            wk->subprocessSequence = UPLOAD_SEQUENCE_ERROR_MESSAGE;
            GFL_NetErrShutdown();
            NetState_ClearWifiError();
            GFL_NetErrClear();
            NetState_ClearError();
            break;
        case DPW_TR_RESULT_SERVER_MAINTENANCE:
        case DPW_TR_RESULT_CANCELED:
        case -14:
        case -15:
            WorldTrade_ShowFatalError(wk);
            break;
        case DPW_TR_RESULT_ERROR:
            WorldTrade_ShowFatalError(wk);
            break;
        }
    } else if (++wk->timeoutCount == UPLOAD_TIMEOUT) {
        WorldTrade_ShowFatalError(wk);
    }
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceExchangeFailedMessage(WorldTradeWork *wk) {
    Enter_MessagePrintNoStream(wk, wk->messageManager, 0x99, 1, 0xf0f);
    WorldTrade_SetNextSequence(wk, UPLOAD_SEQUENCE_MES_WAIT_BUTTON, UPLOAD_SEQUENCE_END);
    WorldTrade_SubProcessChange(wk, WORLDTRADE_TITLE, 0);
    WorldTrade_TimeIconDel(wk);
    WorldTrade_SubLcdMatchObjHide(wk);
    return WT_SEQUENCE_MAIN;
}

static void Upload_PrintError(WorldTradeWork *wk) {
    int messageNumber;

    switch (wk->connectErrorNumber) {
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
    Enter_MessagePrint(wk, wk->messageManager, messageNumber, 1, 0xf0f);
}

static int Upload_SubSequenceErrorMessage(WorldTradeWork *wk) {
    Upload_PrintError(wk);
    if (DpwTr_IsFinished()) {
        WorldTrade_SetNextSequence(wk, UPLOAD_SEQUENCE_MES_WAIT, UPLOAD_SEQUENCE_SERVER_SERVICE_END);
    } else {
        WorldTrade_SetNextSequence(wk, UPLOAD_SEQUENCE_MES_WAIT, UPLOAD_SEQUENCE_CANCEL);
    }
    WorldTrade_SubProcessChange(wk, WORLDTRADE_ENTER, WT_MODE_RELOGIN);
    WorldTrade_TimeIconDel(wk);
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceErrorEnd(WorldTradeWork *wk) {
    if (DpwTr_IsFinished()) {
        wk->subprocessSequence = UPLOAD_SEQUENCE_SERVER_SERVICE_END;
    } else {
        wk->subprocessSequence = UPLOAD_SEQUENCE_CANCEL;
    }
    WorldTrade_SubProcessChange(wk, WORLDTRADE_ENTER, WT_MODE_RELOGIN);
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceReturnTitleMessage(WorldTradeWork *wk) {
    Upload_PrintError(wk);
    WorldTrade_SetNextSequence(wk, UPLOAD_SEQUENCE_MES_WAIT, UPLOAD_SEQUENCE_END);
    WorldTrade_SubProcessChange(wk, WORLDTRADE_TITLE, 0);
    WorldTrade_TimeIconDel(wk);
    if (wk->searchResult > 0) {
        WorldTrade_SubLcdMatchObjHide(wk);
    }
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceNowSaveMessage(WorldTradeWork *wk) {
    WorldTrade_SetNextSequence(wk, UPLOAD_SEQUENCE_MES_WAIT, UPLOAD_SEQUENCE_SAVE);
    Upload_SetSaveNextSequence(wk, UPLOAD_SEQUENCE_SAVE_LAST, UPLOAD_SEQUENCE_END);
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceSave(WorldTradeWork *wk) {
    GameData_StartSave(GSYS_GetGameData(wk->param->gsys));
    wk->subprocessSequence = UPLOAD_SEQUENCE_SAVE_RANDOM_WAIT;
    wk->wait = GFL_RandomLC(60) + 2;
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceSaveRandomWait(WorldTradeWork *wk) {
    if (--wk->wait == 0) {
        wk->subprocessSequence = UPLOAD_SEQUENCE_SAVE_WAIT;
    }
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceSaveWait(WorldTradeWork *wk) {
    if (GameData_UpdateSave(GSYS_GetGameData(wk->param->gsys)) == SAVE_RESULT_LAST) {
        wk->subprocessSequence = wk->saveNextSequence1st;
    }
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceSaveLast(WorldTradeWork *wk) {
    if (GameData_UpdateSave(GSYS_GetGameData(wk->param->gsys)) == SAVE_RESULT_OK) {
        wk->subprocessSequence = wk->saveNextSequence2nd;
        WorldTrade_TimeIconDel(wk);
    }
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceTimeoutSave(WorldTradeWork *wk) {
    GameData_StartSave(GSYS_GetGameData(wk->param->gsys));
    wk->subprocessSequence = UPLOAD_SEQUENCE_TIMEOUT_SAVE_WAIT;
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceTimeoutSaveWait(WorldTradeWork *wk) {
    if (GameData_UpdateSave(GSYS_GetGameData(wk->param->gsys)) == SAVE_RESULT_OK) {
        WorldTrade_SubProcessChange(wk, WORLDTRADE_TITLE, 0);
        WorldTrade_TimeIconDel(wk);
        Enter_MessagePrintNoStream(wk, wk->messageManager, wk->errorMesNumber, 1, 0xf0f);
        WorldTrade_SetNextSequence(wk, UPLOAD_SEQUENCE_MES_WAIT_BUTTON, UPLOAD_SEQUENCE_SERVER_TRADE_CHECK_END);
    }
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceEnd(WorldTradeWork *wk) {
    WorldTrade_TimeIconDel(wk);
    if (wk->subOutFlag == 1) {
        if (GXS_GetMasterBrightness() == -16) {
            GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, HEAPID_WORLDTRADE);
        } else {
            GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, HEAPID_WORLDTRADE);
        }
    } else {
        GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, HEAPID_WORLDTRADE);
    }
    wk->subprocessSequence = UPLOAD_SEQUENCE_START;
    return WT_SEQUENCE_FADEOUT;
}

static int Upload_SubSequenceMessageWait(WorldTradeWork *wk) {
    if (!WorldTrade_PrintIsBusy(&wk->print)) {
        wk->subprocessSequence = wk->subprocessNextSequence;
    }
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceMessageWaitButton(WorldTradeWork *wk) {
    if ((!WorldTrade_PrintIsBusy(&wk->print) && (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A)) || GFL_HIDIsTouchPressed()) {
        GFL_SoundSEPlay(SEQ_SE_MESSAGE);
        wk->subprocessSequence = wk->subprocessNextSequence;
    }
    return WT_SEQUENCE_MAIN;
}

// Takes the Pokémon to deposit or trade out of its box or the party, keeping a copy in the save when keep is set
static void Upload_UploadPokemonDataDelete(WorldTradeWork *wk, BOOL keep) {
    if (wk->boxTrayNumber != BOX_TRAY_PARTY) {
        PartyPkm *pkm = WorldTrade_AllocPartyPkm(HEAPID_WORLDTRADE);

        WorldTrade_BoxPkmToPartyPkm(BoxSaveAccessor_GetPkm(wk->param->mybox, wk->boxTrayNumber, wk->boxCursorPosition),
                                    pkm);
        if (keep) {
            WorldTradeData_SetPkm(wk->param->worldtrade_data, pkm, wk->boxTrayNumber);
        }
        BoxSaveAccessor_ClearPkm(wk->param->mybox, wk->boxTrayNumber, wk->boxCursorPosition);
        GFL_HeapFree(pkm);
    } else {
        PartyPkm *pkm = PokemonParty_GetPkm(wk->param->myparty, wk->boxCursorPosition);
        GameData *gameData;

        if (keep) {
            WorldTradeData_SetPkm(wk->param->worldtrade_data, pkm, wk->boxTrayNumber);
        }
        PokemonParty_RemovePkm(wk->param->myparty, wk->boxCursorPosition);
        gameData = GSYS_GetGameData(wk->param->gsys);
        checkChatotInParty(getChatterDataAddress(gameData), GameData_GetParty(gameData));
    }
    if (keep) {
        WorldTradeData_SetFlag(wk->param->worldtrade_data, 1);
    }
}

// Puts a Pokémon received in the party, or in a box when the party is full
static void Upload_DownloadPokemonDataAdd(WorldTradeWork *wk, PartyPkm *pkm, int boxNumber, BOOL traded) {
    PokemonParty_GetParam(pkm, PKM_PARAM_ITEM, NULL);
    addPkmToDex(wk->param->pokedex, pkm);
    boxNumber = BOX_TRAY_PARTY;
    if (PokemonParty_GetPkmCount(wk->param->myparty) == PARTY_SIZE) {
        boxNumber = 0;
    }
    if (traded) {
        PokemonParty_SetParam(pkm, PKM_PARAM_HAPPINESS, 70);
        PokemonParty_SetParam(pkm, PKM_PARAM_SEX,
                              PML_UtilDerivePkmSex(PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL),
                                                   PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL),
                                                   PokemonParty_GetParam(pkm, PKM_PARAM_PID, NULL)));
        Upload_TradeDateUpDate(wk->param->worldtrade_data, UPLOAD_DATE_DEPOSIT_TRADE);
    }
    if (boxNumber == BOX_TRAY_PARTY) {
        int count;

        PokemonParty_AddPkm(wk->param->myparty, pkm);
        count = PokemonParty_GetPkmCount(wk->param->myparty);
        wk->evoPokemonInfo.boxNumber = BOX_TRAY_PARTY;
        wk->evoPokemonInfo.pos = count - 1;
    } else {
        int pos = 0;

        BoxSaveAccessor_GetNextFreeBoxSlot(wk->param->mybox, &boxNumber, &pos);
        BoxSaveAccessor_InsertPkmCore(wk->param->mybox, boxNumber, WorldTrade_GetBoxPkm(pkm));
        wk->evoPokemonInfo.boxNumber = boxNumber;
        wk->evoPokemonInfo.pos = pos;
    }
    WorldTradeData_SetFlag(wk->param->worldtrade_data, 0);
}

static void Upload_ExchangePokemonDataAdd(WorldTradeWork *wk, PartyPkm *pkm, Dpw_Tr_Data *upload, Dpw_Tr_Data *exchange,
                                          int boxNumber) {
    addPkmToDex(wk->param->pokedex, pkm);
    boxNumber = BOX_TRAY_PARTY;
    if (PokemonParty_GetPkmCount(wk->param->myparty) == PARTY_SIZE) {
        boxNumber = 0;
    }
    PokemonParty_SetParam(pkm, PKM_PARAM_HAPPINESS, 70);
    PokemonParty_SetParam(pkm, PKM_PARAM_SEX,
                          PML_UtilDerivePkmSex(PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL),
                                               PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL),
                                               PokemonParty_GetParam(pkm, PKM_PARAM_PID, NULL)));
    if (boxNumber == BOX_TRAY_PARTY) {
        int count;

        PokemonParty_AddPkm(wk->param->myparty, pkm);
        count = PokemonParty_GetPkmCount(wk->param->myparty);
        wk->evoPokemonInfo.boxNumber = BOX_TRAY_PARTY;
        wk->evoPokemonInfo.pos = count - 1;
    } else {
        int pos = 0;

        BoxSaveAccessor_GetNextFreeBoxSlot(wk->param->mybox, &boxNumber, &pos);
        BoxSaveAccessor_InsertPkmCore(wk->param->mybox, boxNumber, WorldTrade_GetBoxPkm(pkm));
        wk->evoPokemonInfo.boxNumber = boxNumber;
        wk->evoPokemonInfo.pos = pos;
    }
    Upload_TradeDateUpDate(wk->param->worldtrade_data, UPLOAD_DATE_EXCHANGE);
}

// Records the date of a deposit or a trade
static void Upload_TradeDateUpDate(WorldTradeData *data, int type) {
    RTCDate date;
    RTCTime time;
    u32 value;

    DWC_GetDateTime(&date, &time);
    value = (date.year << 24) | ((date.month & 0xff) << 16) | ((date.day & 0xff) << 8) | date.week;
    if (type == UPLOAD_DATE_EXCHANGE) {
        WorldTradeData_SetExchangeDate(data, value);
    } else {
        WorldTradeData_SetDepositTradeDate(data, value);
    }
}

static void Upload_WifiHistoryDataSet(UnityTowerSurveySave *save, Dpw_Tr_Data *trainerData) {
    u8 region = trainerData->localCode;
    u8 country = trainerData->countryCode;

    if (!UnityTower_GetRegionState(save, country, region)) {
        UnityTower_SetRegionState(save, country, region, UNITY_TOWER_REGION_TODAY);
    }
}

// Whether the Pokémon received has no room: 2 for a Pokémon with mail and a full party, 1 for full boxes and party
static int Upload_MyPokemonPocketFullCheck(WorldTradeWork *wk, Dpw_Tr_Data *trainerData) {
    if (WorldTrade_PokemonMailCheck((PartyPkm *)trainerData->postData) &&
        PokemonParty_GetPkmCount(wk->param->myparty) == PARTY_SIZE) {
        return UPLOAD_STORAGE_MAIL_PARTY_FULL;
    }
    if (wk->boxPokemonNumber == 24 * BOX_POKEMON_NUMBER && PokemonParty_GetPkmCount(wk->param->myparty) == PARTY_SIZE) {
        return UPLOAD_STORAGE_FULL;
    }
    return UPLOAD_STORAGE_AVAILABLE;
}

static void Upload_SetSaveNextSequence(WorldTradeWork *wk, u16 nextSequence1st, u16 nextSequence2nd) {
    wk->saveNextSequence1st = nextSequence1st;
    wk->saveNextSequence2nd = nextSequence2nd;
}

// Whether the save took the Pokémon back while the server still had it
static BOOL Upload_DuplicateCheck(WorldTradeWork *wk) {
    if (WorldTradeData_GetFlag(wk->param->worldtrade_data) == 0 && wk->depositFlag != 0) {
        return TRUE;
    }
    return FALSE;
}

// Replaces the original trainer's name, on the Pokémon and its mail, with the version's default, and resets the
// nickname
static void Upload_ReplaceBadName(PartyPkm *pkm, HeapID heapId) {
    MsgData *msgData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_NAME_INPUT, HEAPID_TAIL(heapId));
    StrBuf *name = GFL_MessageDataLoadStringBufferNew(msgData, DEFAULT_NAME_MESSAGE);

    GFL_MessageDataFree(msgData);
    setNicknameToNick(pkm);
    PokemonParty_SetParam(pkm, PKM_PARAM_OT_NAME_RAW, (u32)GFL_StringBufGetStringPtr(name));
    if (PML_ItemIsMail(PokemonParty_GetParam(pkm, PKM_PARAM_ITEM, NULL))) {
        MailData *mail = CreateMailData(HEAPID_TAIL(heapId));

        PokemonParty_GetParam(pkm, PKM_PARAM_MAIL, mail);
        MailData_SetTrainerName(mail, GFL_StringBufGetStringPtr(name));
        PokemonParty_SetParam(pkm, PKM_PARAM_MAIL, (u32)mail);
        GFL_HeapFree(mail);
    }
    GFL_StringBufFree(name);
}
