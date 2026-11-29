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
static void Upload_BgGraphicSet(WorldTradeWork *work);
static void Upload_BmpWindowInit(WorldTradeWork *work);
static void Upload_BmpWindowDelete(WorldTradeWork *work);
static void Upload_InitWork(WorldTradeWork *work);
static void Upload_FreeWork(WorldTradeWork *work);
static int Upload_SubSequenceStart(WorldTradeWork *work);
static int Upload_SubSequenceEvilCheckStart(WorldTradeWork *work);
static int Upload_SubSequenceEvilCheckResult(WorldTradeWork *work);
static int Upload_SubSequenceNameCheckStart(WorldTradeWork *work);
static int Upload_SubSequenceNameCheckWait(WorldTradeWork *work);
static int Upload_SubSequenceUploadStart(WorldTradeWork *work);
static int Upload_SubSequenceUploadResult(WorldTradeWork *work);
static int Upload_SubSequenceUploadFinish(WorldTradeWork *work);
static int Upload_SubSequenceUploadFinishResult(WorldTradeWork *work);
static int Upload_SubSequenceDownloadStart(WorldTradeWork *work);
static int Upload_SubSequenceDownloadResult(WorldTradeWork *work);
static int Upload_SubSequenceDownloadFinish(WorldTradeWork *work);
static int Upload_SubSequenceDownloadFinishResult(WorldTradeWork *work);
static int Upload_SubSequenceExchangeStart(WorldTradeWork *work);
static int Upload_SubSequenceExchangeResult(WorldTradeWork *work);
static int Upload_SubSequenceExchangeFinish(WorldTradeWork *work);
static int Upload_SubSequenceExchangeFinishResult(WorldTradeWork *work);
static int Upload_SubSequenceServerTradeCheck(WorldTradeWork *work);
static int Upload_SubSequenceServerTradeCheckResult(WorldTradeWork *work);
static int Upload_SubSequenceServerTradeCheckEnd(WorldTradeWork *work);
static int Upload_SubSequenceServerDownload(WorldTradeWork *work);
static int Upload_SubSequenceServerDownloadResult(WorldTradeWork *work);
static void Upload_ReturnProcess(WorldTradeWork *work);
static void Upload_MakeTradeExchangeInfo(WorldTradeWork *work, PartyPkm *received, Dpw_Tr_Data *trainerData,
                                         PartyPkm *sent);
static int Upload_SubSequenceCancel(WorldTradeWork *work);
static int Upload_SubSequenceCancelWait(WorldTradeWork *work);
static int Upload_SubSequenceServerServiceEnd(WorldTradeWork *work);
static int Upload_SubSequenceDownloadExStart(WorldTradeWork *work);
static int Upload_SubSequenceDownloadExFinish(WorldTradeWork *work);
static int Upload_SubSequenceDownloadExFinishResult(WorldTradeWork *work);
static int Upload_SubSequenceMain(WorldTradeWork *work);
static int Upload_SubSequenceUploadSuccessMessage(WorldTradeWork *work);
static int Upload_SubSequenceDownloadSuccessMessage(WorldTradeWork *work);
static int Upload_SubSequenceExchangeSuccessMessage(WorldTradeWork *work);
static int Upload_SubSequenceDownloadExSuccessMessage(WorldTradeWork *work);
static int Upload_SubSequenceServerPokemonDelete(WorldTradeWork *work);
static int Upload_SubSequenceServerPokemonDeleteWait(WorldTradeWork *work);
static int Upload_SubSequenceExchangeFailedMessage(WorldTradeWork *work);
static void Upload_PrintError(WorldTradeWork *work);
static int Upload_SubSequenceErrorMessage(WorldTradeWork *work);
static int Upload_SubSequenceErrorEnd(WorldTradeWork *work);
static int Upload_SubSequenceReturnTitleMessage(WorldTradeWork *work);
static int Upload_SubSequenceNowSaveMessage(WorldTradeWork *work);
static int Upload_SubSequenceSave(WorldTradeWork *work);
static int Upload_SubSequenceSaveRandomWait(WorldTradeWork *work);
static int Upload_SubSequenceSaveWait(WorldTradeWork *work);
static int Upload_SubSequenceSaveLast(WorldTradeWork *work);
static int Upload_SubSequenceTimeoutSave(WorldTradeWork *work);
static int Upload_SubSequenceTimeoutSaveWait(WorldTradeWork *work);
static int Upload_SubSequenceEnd(WorldTradeWork *work);
static int Upload_SubSequenceMessageWait(WorldTradeWork *work);
static int Upload_SubSequenceMessageWaitButton(WorldTradeWork *work);
static void Upload_UploadPokemonDataDelete(WorldTradeWork *work, BOOL keep);
static void Upload_DownloadPokemonDataAdd(WorldTradeWork *work, PartyPkm *pkm, int boxNumber, BOOL traded);
static void Upload_ExchangePokemonDataAdd(WorldTradeWork *work, PartyPkm *pkm, Dpw_Tr_Data *upload,
                                          Dpw_Tr_Data *exchange, int boxNumber);
static void Upload_TradeDateUpDate(WorldTradeData *data, int type);
static void Upload_WifiHistoryDataSet(UnityTowerSurveySave *save, Dpw_Tr_Data *trainerData);
static int Upload_MyPokemonPocketFullCheck(WorldTradeWork *work, Dpw_Tr_Data *trainerData);
static void Upload_SetSaveNextSequence(WorldTradeWork *work, u16 nextSequence1st, u16 nextSequence2nd);
static BOOL Upload_DuplicateCheck(WorldTradeWork *work);
static void Upload_ReplaceBadName(PartyPkm *pkm, HeapID heapId);

static int (*sUploadSubSequenceTable[])(WorldTradeWork *work) = {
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

int WorldTrade_Upload_Init(WorldTradeWork *work, int seq) {
    Upload_InitWork(work);
    Upload_BgInit();
    WorldTrade_SubLcdBgInit(work, 0, FALSE);
    if (work->subProcessMode == WT_MODE_SERVER_CHECK) {
        GFL_BGSystemSetBGEnabled(4, FALSE);
        GFL_BGSystemSetBGEnabled(6, FALSE);
    }
    Upload_BgGraphicSet(work);
    Upload_BmpWindowInit(work);
    WorldTrade_SetPartnerExchangePosition(work);
    GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, HEAPID_WORLD_TRADE);
    WorldTrade_WifiIconAdd(work);
    work->subprocessSequence = UPLOAD_SEQUENCE_START;
    work->subLcdBgKeep = 0;
    return WT_SEQUENCE_FADEIN;
}

int WorldTrade_Upload_Main(WorldTradeWork *work, int seq) {
    return sUploadSubSequenceTable[work->subprocessSequence](work);
}

int WorldTrade_Upload_End(WorldTradeWork *work, int seq) {
    if (GXS_GetMasterBrightness() != 0) {
        WorldTrade_SetPartnerExchangePositionIsReturns(work);
    }
    Upload_FreeWork(work);
    Upload_BmpWindowDelete(work);
    Upload_BgExit();
    WorldTrade_SubLcdBgExit(work);
    WorldTrade_SubProcessUpdate(work);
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
    GFL_BGSystemClearCharCore(0, 32, 0, HEAPID_WORLD_TRADE);
    GFL_BGSystemClearCharCore(1, 32, 0, HEAPID_WORLD_TRADE);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
}

static void Upload_BgExit(void) {
    GFL_BGSystemReleaseBG(2);
    GFL_BGSystemReleaseBG(1);
    GFL_BGSystemReleaseBG(0);
}

static void Upload_BgGraphicSet(WorldTradeWork *work) {
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 0x1a0, 0x20, HEAPID_WORLD_TRADE);
    LoadSystemMessageBox(0, 1, 14, 0, HEAPID_WORLD_TRADE);
    LoadSystemMessageBox(0, 31, 11, 0, HEAPID_WORLD_TRADE);
    // The trade room only shows once the player walked in
    if (work->demoEnd == 0) {
        GFL_BGSystemSetBGEnabled(4, FALSE);
        GFL_BGSystemSetBGEnabled(5, FALSE);
        GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, FALSE);
    }
    if (work->oldSubProcess == WORLD_TRADE_DEMO) {
        WorldTrade_SubLcdBgGraphicSet(work);
        WorldTrade_SubLcdWindowGraphicSet(work);
    }
}

static void Upload_BmpWindowInit(WorldTradeWork *work) {
    BmpWindow *win;

    work->messageWindow = BmpWindow_CreateDynamic(0, 2, 19, 27, 4, 13, TRUE);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->messageWindow), 0);
    win = work->messageWindow;
    BmpWindow_FlushChar(win);
    BmpWindow_FlushMap(win);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win));
}

static void Upload_BmpWindowDelete(WorldTradeWork *work) {
    WorldTrade_PrintClear(&work->print);
    BmpWindow_Free(work->messageWindow);
}

static void Upload_InitWork(WorldTradeWork *work) {
    work->talkString = GFL_StringBufCreate(180, HEAPID_WORLD_TRADE);
}

static void Upload_FreeWork(WorldTradeWork *work) {
    GFL_StringBufFree(work->talkString);
}

static int Upload_SubSequenceStart(WorldTradeWork *work) {
    switch (work->subProcessMode) {
    case WT_MODE_UPLOAD:
        Enter_MessagePrintNoStream(work, work->messageManager, 0x18, 1, 0xf0f);
        WorldTrade_SetNextSequence(work, UPLOAD_SEQUENCE_MES_WAIT, UPLOAD_SEQUENCE_EVIL_CHECK_START);
        work->evilCheckRetry = 0;
        work->nameCheckNextSequence = UPLOAD_SEQUENCE_UPLOAD_START;
        break;
    case WT_MODE_DOWNLOAD:
        Enter_MessagePrintNoStream(work, work->messageManager, 0x18, 1, 0xf0f);
        WorldTrade_SetNextSequence(work, UPLOAD_SEQUENCE_MES_WAIT, UPLOAD_SEQUENCE_DOWNLOAD_START);
        break;
    case WT_MODE_EXCHANGE:
        Enter_MessagePrintNoStream(work, work->messageManager, 0x18, 1, 0xf0f);
        WorldTrade_SetNextSequence(work, UPLOAD_SEQUENCE_MES_WAIT, UPLOAD_SEQUENCE_EVIL_CHECK_START);
        work->evilCheckRetry = 0;
        work->nameCheckNextSequence = UPLOAD_SEQUENCE_EXCHANGE_START;
        break;
    case WT_MODE_DOWNLOAD_EX:
        Enter_MessagePrintNoStream(work, work->messageManager, 0x18, 1, 0xf0f);
        WorldTrade_SetNextSequence(work, UPLOAD_SEQUENCE_MES_WAIT, UPLOAD_SEQUENCE_DOWNLOAD_EX_START);
        work->subOutFlag = 1;
        break;
    case WT_MODE_SERVER_CHECK:
        Enter_MessagePrintNoStream(work, work->messageManager, 0x18, 1, 0xf0f);
        WorldTrade_SetNextSequence(work, UPLOAD_SEQUENCE_MES_WAIT, UPLOAD_SEQUENCE_SERVER_TRADE_CHECK);
        break;
    case WT_MODE_POKEMON_EVO_SAVE:
        Enter_MessagePrintNoStream(work, work->messageManager, 0x9a, 1, 0xf0f);
        work->subprocessSequence = UPLOAD_SEQUENCE_NOW_SAVE_MESSAGE;
        work->subNextProcess = WORLD_TRADE_TITLE;
        GFL_NetSetIconScreen(TRUE, HEAPID_WORLD_TRADE);
        break;
    default:
        GFL_ASSERT(0);
        break;
    }
    WorldTrade_TimeIconAdd(work);
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceEvilCheckStart(WorldTradeWork *work) {
    PartyPkm *pkm = (PartyPkm *)work->uploadPokemonData.postData;
    BOOL ret;

    // Keep the Pokémon as it was before the check, for the trade demo
    copyPartyPkm(pkm, work->demoPokemon);
    work->uploadPokemonData.countryCode = Country_GetValidCountry(
        work->uploadPokemonData.countryCode, work->uploadPokemonData.localCode, work->uploadPokemonData.langCode);
    work->uploadPokemonData.localCode = Country_GetValidRegion(
        work->uploadPokemonData.countryCode, work->uploadPokemonData.localCode, work->uploadPokemonData.langCode);
    work->evilCheck =
        NHttpRap_Create(HEAPID_WORLD_TRADE, PlayerInfo_GetProfileId(work->param->mystatus), work->wifiLoginBuffer);
    NHttpRap_BeginPost(work->evilCheck, HEAPID_WORLD_TRADE, PokemonParty_GetPkmRawSize(), 1);
    NHttpRap_AddPostData(work->evilCheck, pkm, PokemonParty_GetPkmRawSize());
    ret = NHttpRap_SendValidate(work->evilCheck);
    GFL_ASSERT(ret);
    ret = NHttpRap_StartRequest(work->evilCheck) == 0;
    GFL_ASSERT(ret);
    work->subprocessSequence = UPLOAD_SEQUENCE_EVIL_CHECK_RESULT;
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceEvilCheckResult(WorldTradeWork *work) {
    int status = NHttpRap_GetStatus(work->evilCheck);
    int ret = NHttpRap_Poll(work->evilCheck);

    if (ret == 0) {
        void *body = NHttpRap_GetAnswer(work->evilCheck);

        switch (status) {
        case HTTP_STATUS_BAD_REQUEST:
            GFL_NetErrorRecordWifi(0x41);
            GFL_NetErrorShow(0);
            NHttpRap_EndRequest(work->evilCheck);
            NHttpRap_FreePostData(work->evilCheck);
            NHttpRap_Destroy(work->evilCheck);
            work->subprocessSequence = UPLOAD_SEQUENCE_ERROR_END;
            return WT_SEQUENCE_MAIN;
        case HTTP_STATUS_UNAUTHORIZED:
            GFL_NetErrorRecordWifi(0x42);
            GFL_NetErrorShow(0);
            NHttpRap_EndRequest(work->evilCheck);
            NHttpRap_FreePostData(work->evilCheck);
            NHttpRap_Destroy(work->evilCheck);
            work->subprocessSequence = UPLOAD_SEQUENCE_ERROR_END;
            return WT_SEQUENCE_MAIN;
        case HTTP_STATUS_REQUEST_TIMEOUT:
            GFL_NetErrorRecordWifi(0x44);
            GFL_NetErrorShow(0);
            NHttpRap_EndRequest(work->evilCheck);
            NHttpRap_FreePostData(work->evilCheck);
            NHttpRap_Destroy(work->evilCheck);
            work->subprocessSequence = UPLOAD_SEQUENCE_ERROR_END;
            return WT_SEQUENCE_MAIN;
        default:
            GFL_NetErrorRecordWifi(0x43);
            GFL_NetErrorShow(0);
            NHttpRap_EndRequest(work->evilCheck);
            NHttpRap_FreePostData(work->evilCheck);
            NHttpRap_Destroy(work->evilCheck);
            work->subprocessSequence = UPLOAD_SEQUENCE_ERROR_END;
            return WT_SEQUENCE_MAIN;
        case HTTP_STATUS_OK:
            work->evilCheckStatus = NHttpRap_GetCheckStatus(body);
            work->evilCheckResult = NHttpRap_GetCheckResult(body, 0);
            MI_CpuCopy8(NHttpRap_GetCheckSignature(body, 1), work->evilCheckSign, sizeof(work->evilCheckSign));
            NHttpRap_FreePostData(work->evilCheck);
            NHttpRap_Destroy(work->evilCheck);
            if (work->evilCheckStatus == 0) {
                if (work->evilCheckResult == 0) {
                    work->subprocessSequence = UPLOAD_SEQUENCE_NAME_CHECK_START;
                } else if (work->evilCheckRetry == 0) {
                    // Check once more with the trainer's name replaced
                    work->evilCheckRetry++;
                    work->subprocessSequence = UPLOAD_SEQUENCE_EVIL_CHECK_START;
                    Upload_ReplaceBadName((PartyPkm *)work->uploadPokemonData.postData, HEAPID_WORLD_TRADE);
                } else {
                    work->connectErrorNumber = -7;
                    work->subprocessSequence = UPLOAD_SEQUENCE_RETURN_TITLE_MESSAGE;
                }
            } else if (work->evilCheckRetry == 0) {
                work->evilCheckRetry++;
                work->subprocessSequence = UPLOAD_SEQUENCE_EVIL_CHECK_START;
                Upload_ReplaceBadName((PartyPkm *)work->uploadPokemonData.postData, HEAPID_WORLD_TRADE);
            } else {
                work->connectErrorNumber = -7;
                work->subprocessSequence = UPLOAD_SEQUENCE_RETURN_TITLE_MESSAGE;
            }
            break;
        }
    } else if (ret != NHTTP_STATUS_RUNNING) {
        work->connectErrorNumber = -15;
        work->subprocessSequence = UPLOAD_SEQUENCE_ERROR_MESSAGE;
        NHttpRap_FreePostData(work->evilCheck);
        NHttpRap_Destroy(work->evilCheck);
        GFL_NetErrorShutdown();
        NetState_ClearWifiError();
        GFL_NetErrorClear();
        NetState_ClearError();
    }
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceNameCheckStart(WorldTradeWork *work) {
    StringBuf *name = GFL_StringBufCreate(8, HEAPID_WORLD_TRADE);
    const u16 *str;
    u32 i;

    GFL_StringBufLoadFixedString(name, work->uploadPokemonData.name, 8);
    MI_CpuFill8(&work->nameCheck, 0, sizeof(WorldTradeNameCheck));
    work->nameCheck.heapId = HEAPID_WORLD_TRADE;
    str = GFL_StringBufGetStringPtr(name);
    for (i = 0; i < GFL_StringBufGetCharCount(name) + 1; i++) {
        u16 c = str[i];

        if (c == GFL_StringBufGetTerminator()) {
            work->nameCheck.name[i] = 0;
        } else {
            work->nameCheck.name[i] = c;
        }
    }
    work->nameCheck.words = work->nameCheck.name;
    work->nameCheck.badWordCount = 0;
    DWC_CheckProfanityExAsync(&work->nameCheck.words, 1, NULL, 0, work->nameCheck.result, &work->nameCheck.badWordCount,
                              0x80);
    GFL_StringBufFree(name);
    work->subprocessSequence = UPLOAD_SEQUENCE_NAME_CHECK_WAIT;
    work->timeoutCount = 0;
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceNameCheckWait(WorldTradeWork *work) {
    BOOL done = DWC_CheckProfanityProcess() == DWC_PROF_STATE_SUCCESS;
    BOOL bad;

    if (done) {
        bad = work->nameCheck.badWordCount > 0;
    }
    if (done) {
        if (bad) {
            // A bad name is replaced with the version's default
            u16 *dest = work->uploadPokemonData.name;
            MessageData *messageData =
                GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_NAME_INPUT, HEAPID_WORLD_TRADE);
            StringBuf *str = GFL_MessageDataLoadStringBufferNew(messageData, DEFAULT_NAME_MESSAGE);
            const u16 *src;
            int i;

            GFL_MessageDataFree(messageData);
            src = GFL_StringBufGetStringPtr(str);
            for (i = 0; i < 7 && i < GFL_StringBufGetCharCount(str); i++) {
                dest[i] = src[i];
            }
            dest[i] = GFL_StringBufGetTerminator();
            GFL_StringBufFree(str);
        }
        work->subprocessSequence = work->nameCheckNextSequence;
    } else if (work->timeoutCount++ == UPLOAD_TIMEOUT) {
        work->connectErrorNumber = -5;
        work->subprocessSequence = UPLOAD_SEQUENCE_ERROR_MESSAGE;
        GFL_NetErrorShutdown();
        NetState_ClearWifiError();
        GFL_NetErrorClear();
        NetState_ClearError();
    }
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceUploadStart(WorldTradeWork *work) {
    DpwTr_Upload(&work->uploadPokemonData, work->evilCheckSign, sizeof(work->evilCheckSign));
    work->subprocessSequence = UPLOAD_SEQUENCE_UPLOAD_RESULT;
    work->timeoutCount = 0;
    Upload_SetSaveNextSequence(work, UPLOAD_SEQUENCE_UPLOAD_FINISH, UPLOAD_SEQUENCE_UPLOAD_SUCCESS_MESSAGE);
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceUploadResult(WorldTradeWork *work) {
    if (DpwTr_IsFinished()) {
        s32 result = DpwTr_GetResult();

        work->timeoutCount = 0;
        switch (result) {
        case DPW_TR_RESULT_SUCCESS:
            Upload_UploadPokemonDataDelete(work, TRUE);
            RecordAddOne(work->param->record, 0x1c);
            work->subprocessSequence = UPLOAD_SEQUENCE_SAVE;
            break;
        case DPW_TR_RESULT_CROWDED:
            work->connectErrorNumber = result;
            work->subprocessSequence = UPLOAD_SEQUENCE_ERROR_MESSAGE;
            GFL_NetErrorShutdown();
            NetState_ClearWifiError();
            GFL_NetErrorClear();
            NetState_ClearError();
            break;
        case DPW_TR_RESULT_ALREADY_DEPOSITED:
        case -6:
        case -7:
        case -8:
        case -9:
        case -10:
        case -11:
            work->connectErrorNumber = result;
            work->subprocessSequence = UPLOAD_SEQUENCE_RETURN_TITLE_MESSAGE;
            break;
        case DPW_TR_RESULT_NOT_FOUND:
        case DPW_TR_RESULT_CANCELED:
            work->connectErrorNumber = result;
            work->subprocessSequence = UPLOAD_SEQUENCE_RETURN_TITLE_MESSAGE;
            break;
        case DPW_TR_RESULT_SERVER_MAINTENANCE:
        case -14:
        case -15:
            work->connectErrorNumber = result;
            work->subprocessSequence = UPLOAD_SEQUENCE_ERROR_MESSAGE;
            GFL_NetErrorShutdown();
            NetState_ClearWifiError();
            GFL_NetErrorClear();
            NetState_ClearError();
            break;
        case DPW_TR_RESULT_ERROR:
            WorldTrade_ShowFatalError(work);
            break;
        }
    } else if (++work->timeoutCount == UPLOAD_TIMEOUT) {
        WorldTrade_ShowFatalError(work);
    }
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceUploadFinish(WorldTradeWork *work) {
    DpwTr_UploadFinish();
    work->subprocessSequence = UPLOAD_SEQUENCE_UPLOAD_FINISH_RESULT;
    work->timeoutCount = 0;
    work->depositFlag = 1;
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceUploadFinishResult(WorldTradeWork *work) {
    if (DpwTr_IsFinished()) {
        s32 result = DpwTr_GetResult();

        work->timeoutCount = 0;
        switch (result) {
        case DPW_TR_RESULT_SUCCESS:
            work->serverWaitTime = 0;
            work->subprocessSequence = UPLOAD_SEQUENCE_SAVE_LAST;
            break;
        case DPW_TR_RESULT_NOT_FOUND:
        case DPW_TR_RESULT_CANCELED:
            work->connectErrorNumber = result;
            work->subprocessSequence = UPLOAD_SEQUENCE_RETURN_TITLE_MESSAGE;
            break;
        case DPW_TR_RESULT_CROWDED:
        case DPW_TR_RESULT_SERVER_MAINTENANCE:
        case DPW_TR_RESULT_ALREADY_TRADED:
        case DPW_TR_RESULT_ALREADY_DEPOSITED:
        case -14:
        case -15:
            WorldTrade_ShowFatalError(work);
            break;
        case DPW_TR_RESULT_ERROR:
            WorldTrade_ShowFatalError(work);
            break;
        }
    } else if (++work->timeoutCount == UPLOAD_TIMEOUT) {
        WorldTrade_ShowFatalError(work);
    }
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceDownloadStart(WorldTradeWork *work) {
    DpwTr_Download(&work->uploadPokemonData);
    work->subprocessSequence = UPLOAD_SEQUENCE_DOWNLOAD_RESULT;
    work->timeoutCount = 0;
    Upload_SetSaveNextSequence(work, UPLOAD_SEQUENCE_DOWNLOAD_FINISH, UPLOAD_SEQUENCE_DOWNLOAD_SUCCESS_MESSAGE);
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceDownloadResult(WorldTradeWork *work) {
    if (DpwTr_IsFinished()) {
        s32 result = DpwTr_GetResult();

        work->timeoutCount = 0;
        switch (result) {
        case DPW_TR_RESULT_SUCCESS:
            if (work->uploadPokemonData.isTrade) {
                // Traded in the meantime: take back the Pokémon it was traded for
                work->subprocessSequence = UPLOAD_SEQUENCE_SERVER_TRADE_CHECK;
            } else {
                Upload_DownloadPokemonDataAdd(work, WorldTradeData_GetPkmPtr(work->param->worldTrade_data),
                                              WorldTradeData_GetReturnBox(work->param->worldTrade_data),
                                              work->uploadPokemonData.isTrade);
                work->subprocessSequence = UPLOAD_SEQUENCE_SAVE;
            }
            break;
        case DPW_TR_RESULT_ALREADY_TRADED:
            work->subprocessSequence = UPLOAD_SEQUENCE_ERROR_MESSAGE;
            GFL_NetErrorShutdown();
            NetState_ClearWifiError();
            GFL_NetErrorClear();
            NetState_ClearError();
            break;
        case DPW_TR_RESULT_NOT_FOUND:
            work->subprocessSequence = UPLOAD_SEQUENCE_ERROR_MESSAGE;
            GFL_NetErrorShutdown();
            NetState_ClearWifiError();
            GFL_NetErrorClear();
            NetState_ClearError();
            break;
        case DPW_TR_RESULT_CANCELED:
            work->connectErrorNumber = result;
            work->subprocessSequence = UPLOAD_SEQUENCE_RETURN_TITLE_MESSAGE;
            break;
        case DPW_TR_RESULT_SERVER_MAINTENANCE:
        case -14:
        case -15:
            work->connectErrorNumber = result;
            work->subprocessSequence = UPLOAD_SEQUENCE_ERROR_MESSAGE;
            GFL_NetErrorShutdown();
            NetState_ClearWifiError();
            GFL_NetErrorClear();
            NetState_ClearError();
            break;
        case DPW_TR_RESULT_ERROR:
            WorldTrade_ShowFatalError(work);
            break;
        }
    } else if (++work->timeoutCount == UPLOAD_TIMEOUT) {
        WorldTrade_ShowFatalError(work);
    }
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceDownloadFinish(WorldTradeWork *work) {
    DpwTr_ReturnFinish();
    work->subprocessSequence = UPLOAD_SEQUENCE_DOWNLOAD_FINISH_RESULT;
    work->timeoutCount = 0;
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceDownloadFinishResult(WorldTradeWork *work) {
    if (DpwTr_IsFinished()) {
        s32 result = DpwTr_GetResult();

        work->timeoutCount = 0;
        switch (result) {
        case DPW_TR_RESULT_SUCCESS:
            work->subprocessSequence = UPLOAD_SEQUENCE_SAVE_LAST;
            break;
        case DPW_TR_RESULT_ALREADY_DEPOSITED:
        case DPW_TR_RESULT_NOT_FOUND:
        case DPW_TR_RESULT_ALREADY_TRADED:
            WorldTrade_ShowFatalError(work);
            break;
        case -15:
        case -14:
        case DPW_TR_RESULT_CANCELED:
        case DPW_TR_RESULT_SERVER_MAINTENANCE:
            WorldTrade_ShowFatalError(work);
            break;
        case DPW_TR_RESULT_ERROR:
            WorldTrade_ShowFatalError(work);
            break;
        }
    } else if (++work->timeoutCount == UPLOAD_TIMEOUT) {
        WorldTrade_ShowFatalError(work);
    }
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceExchangeStart(WorldTradeWork *work) {
    DpwTr_Exchange(work->downloadPokemonData[work->touchTrainerPosition].id, &work->uploadPokemonData,
                   &work->exchangePokemonData, work->evilCheckSign, sizeof(work->evilCheckSign));
    Upload_SetSaveNextSequence(work, UPLOAD_SEQUENCE_EXCHANGE_FINISH, UPLOAD_SEQUENCE_EXCHANGE_SUCCESS_MESSAGE);
    work->subprocessSequence = UPLOAD_SEQUENCE_EXCHANGE_RESULT;
    work->timeoutCount = 0;
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceExchangeResult(WorldTradeWork *work) {
    if (DpwTr_IsFinished()) {
        s32 result = DpwTr_GetResult();

        work->timeoutCount = 0;
        switch (result) {
        case DPW_TR_RESULT_SUCCESS:
            work->subprocessSequence = UPLOAD_SEQUENCE_SAVE;
            Upload_UploadPokemonDataDelete(work, FALSE);
            Upload_ExchangePokemonDataAdd(work, (PartyPkm *)work->exchangePokemonData.postData,
                                          &work->uploadPokemonData, &work->exchangePokemonData, work->boxTrayNumber);
            Upload_WifiHistoryDataSet(work->param->wifihistory, &work->exchangePokemonData);
            Upload_MakeTradeExchangeInfo(work, (PartyPkm *)work->exchangePokemonData.postData,
                                         &work->exchangePokemonData, (PartyPkm *)work->uploadPokemonData.postData);
            break;
        case DPW_TR_RESULT_ALREADY_DEPOSITED:
            work->connectErrorNumber = result;
            work->subprocessSequence = UPLOAD_SEQUENCE_EXCHANGE_FAILED_MESSAGE;
            break;
        case -6:
        case -7:
        case -8:
        case -9:
        case -10:
        case -11:
            work->connectErrorNumber = result;
            work->subprocessSequence = UPLOAD_SEQUENCE_RETURN_TITLE_MESSAGE;
            break;
        case DPW_TR_RESULT_CANCELED:
            work->connectErrorNumber = result;
            work->subprocessSequence = UPLOAD_SEQUENCE_RETURN_TITLE_MESSAGE;
            break;
        case DPW_TR_RESULT_SERVER_MAINTENANCE:
        case -14:
        case -15:
            work->connectErrorNumber = result;
            work->subprocessSequence = UPLOAD_SEQUENCE_ERROR_MESSAGE;
            GFL_NetErrorShutdown();
            NetState_ClearWifiError();
            GFL_NetErrorClear();
            NetState_ClearError();
            break;
        case DPW_TR_RESULT_ERROR:
            WorldTrade_ShowFatalError(work);
            break;
        }
    } else if (++work->timeoutCount == UPLOAD_TIMEOUT) {
        WorldTrade_ShowFatalError(work);
    }
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceExchangeFinish(WorldTradeWork *work) {
    DpwTr_ExchangeFinish();
    work->subprocessSequence = UPLOAD_SEQUENCE_EXCHANGE_FINISH_RESULT;
    work->timeoutCount = 0;
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceExchangeFinishResult(WorldTradeWork *work) {
    if (DpwTr_IsFinished()) {
        s32 result = DpwTr_GetResult();

        work->timeoutCount = 0;
        switch (result) {
        case DPW_TR_RESULT_SUCCESS:
            work->subprocessSequence = UPLOAD_SEQUENCE_SAVE_LAST;
            break;
        case DPW_TR_RESULT_ALREADY_DEPOSITED:
            WorldTrade_ShowFatalError(work);
            break;
        case -15:
        case -14:
        case DPW_TR_RESULT_CANCELED:
        case DPW_TR_RESULT_SERVER_MAINTENANCE:
            WorldTrade_ShowFatalError(work);
            break;
        case DPW_TR_RESULT_ERROR:
            WorldTrade_ShowFatalError(work);
            break;
        }
    } else if (++work->timeoutCount == UPLOAD_TIMEOUT) {
        WorldTrade_ShowFatalError(work);
    }
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceServerTradeCheck(WorldTradeWork *work) {
    DpwTr_GetTradeResult(&work->uploadPokemonData);
    work->subprocessSequence = UPLOAD_SEQUENCE_SERVER_TRADE_CHECK_RESULT;
    work->timeoutCount = 0;
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceServerTradeCheckResult(WorldTradeWork *work) {
    if (DpwTr_IsFinished()) {
        s32 result = DpwTr_GetResult();

        work->timeoutCount = 0;
        switch (result) {
        case DPW_TR_TRADE_NOT_TRADED:
            // Not traded
            work->subprocessSequence = UPLOAD_SEQUENCE_SERVER_DOWNLOAD;
            break;
        case DPW_TR_TRADE_TRADED:
            // Traded: check that the Pokémon received fits
            work->depositFlag = 1;
            switch (Upload_MyPokemonPocketFullCheck(work, &work->uploadPokemonData)) {
            case UPLOAD_STORAGE_FULL:
                WorldTrade_TimeIconDel(work);
                Enter_MessagePrintNoStream(work, work->messageManager, 0x23, 1, 0xf0f);
                WorldTrade_SetNextSequence(work, UPLOAD_SEQUENCE_MES_WAIT_BUTTON,
                                           UPLOAD_SEQUENCE_SERVER_TRADE_CHECK_END);
                break;
            case UPLOAD_STORAGE_MAIL_PARTY_FULL:
                WorldTrade_TimeIconDel(work);
                Enter_MessagePrintNoStream(work, work->messageManager, 0x29, 1, 0xf0f);
                WorldTrade_SetNextSequence(work, UPLOAD_SEQUENCE_MES_WAIT_BUTTON,
                                           UPLOAD_SEQUENCE_SERVER_TRADE_CHECK_END);
                break;
            case UPLOAD_STORAGE_AVAILABLE:
                work->subprocessSequence = UPLOAD_SEQUENCE_DOWNLOAD_EX_START;
                work->subOutFlag = 1;
                work->checkEvolution = 1;
                break;
            }
            break;
        case DPW_TR_RESULT_ALREADY_TRADED:
            // The deposited Pokémon is gone from the server: take back the save's copy
            work->depositFlag = 0;
            if (WorldTradeData_GetFlag(work->param->worldTrade_data)) {
                PartyPkm *pkm = WorldTrade_AllocPartyPkm(HEAPID_WORLD_TRADE);

                WorldTradeData_GetPkm(work->param->worldTrade_data, pkm);
                loadPokemonNicknameToStringBuffer(work->wordSet, 0, pkm);
                work->errorMesNumber = 2;
                work->subprocessSequence = UPLOAD_SEQUENCE_TIMEOUT_SAVE;
                Upload_DownloadPokemonDataAdd(work, pkm, WorldTradeData_GetReturnBox(work->param->worldTrade_data),
                                              FALSE);
                WorldTradeData_SetFlag(work->param->worldTrade_data, 0);
                GFL_HeapFree(pkm);
            } else {
                Upload_ReturnProcess(work);
            }
            break;
        case DPW_TR_RESULT_NOT_FOUND:
            work->depositFlag = 0;
            if (WorldTradeData_GetFlag(work->param->worldTrade_data)) {
                PartyPkm *pkm = WorldTrade_AllocPartyPkm(HEAPID_WORLD_TRADE);

                WorldTradeData_GetPkm(work->param->worldTrade_data, pkm);
                loadPokemonNicknameToStringBuffer(work->wordSet, 0, pkm);
                work->errorMesNumber = 3;
                work->subprocessSequence = UPLOAD_SEQUENCE_TIMEOUT_SAVE;
                WorldTradeData_SetFlag(work->param->worldTrade_data, 0);
                GFL_HeapFree(pkm);
            }
            break;
        case DPW_TR_RESULT_SERVER_MAINTENANCE:
        case DPW_TR_RESULT_CANCELED:
        case -14:
        case -15:
            work->connectErrorNumber = result;
            work->subprocessSequence = UPLOAD_SEQUENCE_ERROR_MESSAGE;
            GFL_NetErrorShutdown();
            NetState_ClearWifiError();
            GFL_NetErrorClear();
            NetState_ClearError();
            break;
        case DPW_TR_RESULT_ERROR:
            WorldTrade_ShowFatalError(work);
            break;
        }
    } else if (++work->timeoutCount == UPLOAD_TIMEOUT) {
        WorldTrade_ShowFatalError(work);
    }
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceServerTradeCheckEnd(WorldTradeWork *work) {
    WorldTrade_SubProcessChange(work, WORLD_TRADE_TITLE, 0);
    work->subprocessSequence = UPLOAD_SEQUENCE_END;
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceServerDownload(WorldTradeWork *work) {
    DpwTr_Download(&work->uploadPokemonData);
    work->subprocessSequence = UPLOAD_SEQUENCE_SERVER_DOWNLOAD_RESULT;
    work->timeoutCount = 0;
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceServerDownloadResult(WorldTradeWork *work) {
    if (DpwTr_IsFinished()) {
        s32 result = DpwTr_GetResult();

        work->timeoutCount = 0;
        switch (result) {
        case DPW_TR_RESULT_SUCCESS:
            if (Upload_DuplicateCheck(work)) {
                // The server still has the Pokémon the save took back: delete it there
                work->subprocessSequence = UPLOAD_SEQUENCE_SERVER_POKEMON_DELETE;
                work->depositFlag = 0;
                return WT_SEQUENCE_MAIN;
            }
            work->depositFlag = 1;
            break;
        case DPW_TR_RESULT_ALREADY_TRADED:
            work->depositFlag = 0;
            break;
        case DPW_TR_RESULT_SERVER_MAINTENANCE:
        case DPW_TR_RESULT_CANCELED:
        case -14:
        case -15:
            work->connectErrorNumber = result;
            work->subprocessSequence = UPLOAD_SEQUENCE_ERROR_MESSAGE;
            GFL_NetErrorShutdown();
            NetState_ClearWifiError();
            GFL_NetErrorClear();
            NetState_ClearError();
            return WT_SEQUENCE_MAIN;
        case DPW_TR_RESULT_ERROR:
            WorldTrade_ShowFatalError(work);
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
        Upload_ReturnProcess(work);
    } else if (++work->timeoutCount == UPLOAD_TIMEOUT) {
        WorldTrade_ShowFatalError(work);
    }
    return WT_SEQUENCE_MAIN;
}

// Goes back to the screen that started the server check
static void Upload_ReturnProcess(WorldTradeWork *work) {
    switch (work->subReturnProcess) {
    case WORLD_TRADE_TITLE:
        WorldTrade_SubProcessChange(work, WORLD_TRADE_TITLE, 0);
        work->subprocessSequence = UPLOAD_SEQUENCE_END;
        break;
    case WORLD_TRADE_MY_POKEMON:
        WorldTrade_SubProcessChange(work, WORLD_TRADE_MY_POKEMON, 3);
        work->subprocessSequence = UPLOAD_SEQUENCE_END;
        break;
    }
}

static void Upload_MakeTradeExchangeInfo(WorldTradeWork *work, PartyPkm *received, Dpw_Tr_Data *trainerData,
                                         PartyPkm *sent) {
    PlayerInfo *partner;
    PlayerInfo *visitorInfo;
    GameData *gameData;
    PlayerInfo *avenuePartner;
    JoinAvenueSave *joinAvenue;
    void *entry;
    UnityTowerVisitor visitor;
    BOOL otherColor;

    RecordAddOne(work->param->record, 0x10);
    Misc_AddMetTrainer(getHollow_RivalData(work->param->savedata), trainerData->trainerID);

    partner = WorldTrade_MakePartnerStatus(trainerData);
    PalettePadFriendList_AddPlayer(getPalettePadFriendListAddress(work->param->savedata), partner);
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
    UnityTowerSurvey_RegisterTrade(work->param->wifihistory, &visitor);
    GFL_HeapFree(visitorInfo);

    gameData = GSYS_GetGameData(work->param->gsys);
    avenuePartner = WorldTrade_MakePartnerStatus(trainerData);
    joinAvenue = SaveControl_GetJoinAvenue(work->param->savedata);
    entry = JoinAvenueEntry_Create(HEAPID_TAIL(HEAPID_WORLD_TRADE));
    JoinAvenueEntry_Init(entry, avenuePartner, PokemonParty_GetParam(received, PKM_PARAM_SPECIES, NULL), 6);
    JoinAvenue_Add(joinAvenue, gameData, entry, 2);
    JoinAvenueEntry_Free(entry);
    GFL_HeapFree(avenuePartner);

    // A trade with the other color earns a medal
    if (trainerData->versionCode == OTHER_COLOR || trainerData->versionCode == OTHER_COLOR_2) {
        otherColor = TRUE;
    }
    if (otherColor) {
        MedalBox_GiveMedal(SaveControl_GetMedalBox(GameData_GetSaveControl(GSYS_GetGameData(work->param->gsys))), 0xa5);
    }
}

static int Upload_SubSequenceCancel(WorldTradeWork *work) {
    work->timeoutCount = 0;
    DpwTr_Cancel();
    work->subprocessSequence = UPLOAD_SEQUENCE_CANCEL_WAIT;
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceCancelWait(WorldTradeWork *work) {
    if (DpwTr_IsFinished()) {
        switch (DpwTr_GetResult()) {
        case DPW_TR_RESULT_CANCELED:
            work->subprocessSequence = UPLOAD_SEQUENCE_SERVER_SERVICE_END;
            break;
        case DPW_TR_RESULT_SERVER_MAINTENANCE:
        case -14:
        case -15:
            work->subprocessSequence = UPLOAD_SEQUENCE_SERVER_SERVICE_END;
            break;
        case DPW_TR_RESULT_ERROR:
            WorldTrade_ShowFatalError(work);
            break;
        }
    } else if (++work->timeoutCount == UPLOAD_TIMEOUT) {
        work->subprocessSequence = UPLOAD_SEQUENCE_SERVER_SERVICE_END;
    }
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceServerServiceEnd(WorldTradeWork *work) {
    DpwTr_End();
    WorldTrade_TimeIconDel(work);
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, HEAPID_WORLD_TRADE);
    work->subprocessSequence = UPLOAD_SEQUENCE_START;
    return WT_SEQUENCE_FADEOUT;
}

static int Upload_SubSequenceDownloadExStart(WorldTradeWork *work) {
    Upload_DownloadPokemonDataAdd(work, (PartyPkm *)work->uploadPokemonData.postData,
                                  WorldTradeData_GetReturnBox(work->param->worldTrade_data),
                                  work->uploadPokemonData.isTrade);
    Upload_WifiHistoryDataSet(work->param->wifihistory, &work->uploadPokemonData);
    Upload_MakeTradeExchangeInfo(work, (PartyPkm *)work->uploadPokemonData.postData, &work->uploadPokemonData, NULL);
    WorldTradeData_SetFlag(work->param->worldTrade_data, 0);
    work->subprocessSequence = UPLOAD_SEQUENCE_SAVE;
    Upload_SetSaveNextSequence(work, UPLOAD_SEQUENCE_DOWNLOAD_EX_FINISH, UPLOAD_SEQUENCE_DOWNLOAD_SUCCESS_MESSAGE);
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceDownloadExFinish(WorldTradeWork *work) {
    DpwTr_DeleteFinish();
    work->subprocessSequence = UPLOAD_SEQUENCE_DOWNLOAD_EX_FINISH_RESULT;
    work->timeoutCount = 0;
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceDownloadExFinishResult(WorldTradeWork *work) {
    if (DpwTr_IsFinished()) {
        s32 result = DpwTr_GetResult();

        work->timeoutCount = 0;
        switch (result) {
        case DPW_TR_RESULT_SUCCESS:
            work->subprocessSequence = UPLOAD_SEQUENCE_SAVE_LAST;
            break;
        case DPW_TR_RESULT_ALREADY_TRADED:
            work->connectErrorNumber = result;
            work->subprocessSequence = UPLOAD_SEQUENCE_ERROR_MESSAGE;
            GFL_NetErrorShutdown();
            NetState_ClearWifiError();
            GFL_NetErrorClear();
            NetState_ClearError();
            break;
        case DPW_TR_RESULT_NOT_FOUND:
        case DPW_TR_RESULT_CANCELED:
            work->connectErrorNumber = result;
            // fallthrough
        case DPW_TR_RESULT_SERVER_MAINTENANCE:
        case -14:
        case -15:
            WorldTrade_ShowFatalError(work);
            break;
        case DPW_TR_RESULT_ERROR:
            WorldTrade_ShowFatalError(work);
            break;
        }
    } else if (++work->timeoutCount == UPLOAD_TIMEOUT) {
        WorldTrade_ShowFatalError(work);
    }
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceMain(WorldTradeWork *work) {
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceUploadSuccessMessage(WorldTradeWork *work) {
    work->depositFlag = 1;
    WorldTrade_SubProcessChange(work, WORLD_TRADE_DEMO, WT_MODE_UPLOAD);
    work->subprocessSequence = UPLOAD_SEQUENCE_END;
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceDownloadSuccessMessage(WorldTradeWork *work) {
    work->depositFlag = 0;
    WorldTrade_SubProcessChange(work, WORLD_TRADE_DEMO, WT_MODE_DOWNLOAD);
    work->subprocessSequence = UPLOAD_SEQUENCE_END;
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceExchangeSuccessMessage(WorldTradeWork *work) {
    WorldTrade_SubProcessChange(work, WORLD_TRADE_DEMO, WT_MODE_EXCHANGE);
    work->subprocessSequence = UPLOAD_SEQUENCE_END;
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceDownloadExSuccessMessage(WorldTradeWork *work) {
    work->depositFlag = 0;
    WorldTrade_SubProcessChange(work, WORLD_TRADE_DEMO, WT_MODE_DOWNLOAD_EX);
    work->subprocessSequence = UPLOAD_SEQUENCE_SAVE;
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceServerPokemonDelete(WorldTradeWork *work) {
    DpwTr_ReturnFinish();
    work->subprocessSequence = UPLOAD_SEQUENCE_SERVER_POKEMON_DELETE_WAIT;
    work->timeoutCount = 0;
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceServerPokemonDeleteWait(WorldTradeWork *work) {
    if (DpwTr_IsFinished()) {
        s32 result = DpwTr_GetResult();

        work->timeoutCount = 0;
        switch (result) {
        case DPW_TR_RESULT_SUCCESS:
            Upload_ReturnProcess(work);
            break;
        case DPW_TR_RESULT_ALREADY_TRADED:
            Upload_ReturnProcess(work);
            // fallthrough
        case DPW_TR_RESULT_NOT_FOUND:
            Upload_ReturnProcess(work);
            // fallthrough
        case DPW_TR_RESULT_ALREADY_DEPOSITED:
            work->connectErrorNumber = result;
            work->subprocessSequence = UPLOAD_SEQUENCE_ERROR_MESSAGE;
            GFL_NetErrorShutdown();
            NetState_ClearWifiError();
            GFL_NetErrorClear();
            NetState_ClearError();
            break;
        case DPW_TR_RESULT_SERVER_MAINTENANCE:
        case DPW_TR_RESULT_CANCELED:
        case -14:
        case -15:
            WorldTrade_ShowFatalError(work);
            break;
        case DPW_TR_RESULT_ERROR:
            WorldTrade_ShowFatalError(work);
            break;
        }
    } else if (++work->timeoutCount == UPLOAD_TIMEOUT) {
        WorldTrade_ShowFatalError(work);
    }
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceExchangeFailedMessage(WorldTradeWork *work) {
    Enter_MessagePrintNoStream(work, work->messageManager, 0x99, 1, 0xf0f);
    WorldTrade_SetNextSequence(work, UPLOAD_SEQUENCE_MES_WAIT_BUTTON, UPLOAD_SEQUENCE_END);
    WorldTrade_SubProcessChange(work, WORLD_TRADE_TITLE, 0);
    WorldTrade_TimeIconDel(work);
    WorldTrade_SubLcdMatchObjHide(work);
    return WT_SEQUENCE_MAIN;
}

static void Upload_PrintError(WorldTradeWork *work) {
    int messageNumber;

    switch (work->connectErrorNumber) {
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
    Enter_MessagePrint(work, work->messageManager, messageNumber, 1, 0xf0f);
}

static int Upload_SubSequenceErrorMessage(WorldTradeWork *work) {
    Upload_PrintError(work);
    if (DpwTr_IsFinished()) {
        WorldTrade_SetNextSequence(work, UPLOAD_SEQUENCE_MES_WAIT, UPLOAD_SEQUENCE_SERVER_SERVICE_END);
    } else {
        WorldTrade_SetNextSequence(work, UPLOAD_SEQUENCE_MES_WAIT, UPLOAD_SEQUENCE_CANCEL);
    }
    WorldTrade_SubProcessChange(work, WORLD_TRADE_ENTER, WT_MODE_RELOGIN);
    WorldTrade_TimeIconDel(work);
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceErrorEnd(WorldTradeWork *work) {
    if (DpwTr_IsFinished()) {
        work->subprocessSequence = UPLOAD_SEQUENCE_SERVER_SERVICE_END;
    } else {
        work->subprocessSequence = UPLOAD_SEQUENCE_CANCEL;
    }
    WorldTrade_SubProcessChange(work, WORLD_TRADE_ENTER, WT_MODE_RELOGIN);
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceReturnTitleMessage(WorldTradeWork *work) {
    Upload_PrintError(work);
    WorldTrade_SetNextSequence(work, UPLOAD_SEQUENCE_MES_WAIT, UPLOAD_SEQUENCE_END);
    WorldTrade_SubProcessChange(work, WORLD_TRADE_TITLE, 0);
    WorldTrade_TimeIconDel(work);
    if (work->searchResult > 0) {
        WorldTrade_SubLcdMatchObjHide(work);
    }
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceNowSaveMessage(WorldTradeWork *work) {
    WorldTrade_SetNextSequence(work, UPLOAD_SEQUENCE_MES_WAIT, UPLOAD_SEQUENCE_SAVE);
    Upload_SetSaveNextSequence(work, UPLOAD_SEQUENCE_SAVE_LAST, UPLOAD_SEQUENCE_END);
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceSave(WorldTradeWork *work) {
    GameData_StartSave(GSYS_GetGameData(work->param->gsys));
    work->subprocessSequence = UPLOAD_SEQUENCE_SAVE_RANDOM_WAIT;
    work->wait = GFL_RandomLC(60) + 2;
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceSaveRandomWait(WorldTradeWork *work) {
    if (--work->wait == 0) {
        work->subprocessSequence = UPLOAD_SEQUENCE_SAVE_WAIT;
    }
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceSaveWait(WorldTradeWork *work) {
    if (GameData_UpdateSave(GSYS_GetGameData(work->param->gsys)) == SAVE_RESULT_LAST) {
        work->subprocessSequence = work->saveNextSequence1st;
    }
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceSaveLast(WorldTradeWork *work) {
    if (GameData_UpdateSave(GSYS_GetGameData(work->param->gsys)) == SAVE_RESULT_OK) {
        work->subprocessSequence = work->saveNextSequence2nd;
        WorldTrade_TimeIconDel(work);
    }
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceTimeoutSave(WorldTradeWork *work) {
    GameData_StartSave(GSYS_GetGameData(work->param->gsys));
    work->subprocessSequence = UPLOAD_SEQUENCE_TIMEOUT_SAVE_WAIT;
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceTimeoutSaveWait(WorldTradeWork *work) {
    if (GameData_UpdateSave(GSYS_GetGameData(work->param->gsys)) == SAVE_RESULT_OK) {
        WorldTrade_SubProcessChange(work, WORLD_TRADE_TITLE, 0);
        WorldTrade_TimeIconDel(work);
        Enter_MessagePrintNoStream(work, work->messageManager, work->errorMesNumber, 1, 0xf0f);
        WorldTrade_SetNextSequence(work, UPLOAD_SEQUENCE_MES_WAIT_BUTTON, UPLOAD_SEQUENCE_SERVER_TRADE_CHECK_END);
    }
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceEnd(WorldTradeWork *work) {
    WorldTrade_TimeIconDel(work);
    if (work->subOutFlag == 1) {
        if (GXS_GetMasterBrightness() == -16) {
            GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, HEAPID_WORLD_TRADE);
        } else {
            GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, HEAPID_WORLD_TRADE);
        }
    } else {
        GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, HEAPID_WORLD_TRADE);
    }
    work->subprocessSequence = UPLOAD_SEQUENCE_START;
    return WT_SEQUENCE_FADEOUT;
}

static int Upload_SubSequenceMessageWait(WorldTradeWork *work) {
    if (!WorldTrade_PrintIsBusy(&work->print)) {
        work->subprocessSequence = work->subprocessNextSequence;
    }
    return WT_SEQUENCE_MAIN;
}

static int Upload_SubSequenceMessageWaitButton(WorldTradeWork *work) {
    if ((!WorldTrade_PrintIsBusy(&work->print) && (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A)) ||
        GFL_HIDIsTouchPressed()) {
        GFL_SoundSEPlay(SEQ_SE_MESSAGE);
        work->subprocessSequence = work->subprocessNextSequence;
    }
    return WT_SEQUENCE_MAIN;
}

// Takes the Pokémon to deposit or trade out of its box or the party, keeping a copy in the save when keep is set
static void Upload_UploadPokemonDataDelete(WorldTradeWork *work, BOOL keep) {
    if (work->boxTrayNumber != BOX_TRAY_PARTY) {
        PartyPkm *pkm = WorldTrade_AllocPartyPkm(HEAPID_WORLD_TRADE);

        WorldTrade_BoxPkmToPartyPkm(
            BoxSaveAccessor_GetPkm(work->param->mybox, work->boxTrayNumber, work->boxCursorPosition), pkm);
        if (keep) {
            WorldTradeData_SetPkm(work->param->worldTrade_data, pkm, work->boxTrayNumber);
        }
        BoxSaveAccessor_ClearPkm(work->param->mybox, work->boxTrayNumber, work->boxCursorPosition);
        GFL_HeapFree(pkm);
    } else {
        PartyPkm *pkm = PokemonParty_GetPkm(work->param->myparty, work->boxCursorPosition);
        GameData *gameData;

        if (keep) {
            WorldTradeData_SetPkm(work->param->worldTrade_data, pkm, work->boxTrayNumber);
        }
        PokemonParty_RemovePkm(work->param->myparty, work->boxCursorPosition);
        gameData = GSYS_GetGameData(work->param->gsys);
        checkChatotInParty(getChatterDataAddress(gameData), GameData_GetParty(gameData));
    }
    if (keep) {
        WorldTradeData_SetFlag(work->param->worldTrade_data, 1);
    }
}

// Puts a Pokémon received in the party, or in a box when the party is full
static void Upload_DownloadPokemonDataAdd(WorldTradeWork *work, PartyPkm *pkm, int boxNumber, BOOL traded) {
    PokemonParty_GetParam(pkm, PKM_PARAM_ITEM, NULL);
    addPkmToDex(work->param->pokedex, pkm);
    boxNumber = BOX_TRAY_PARTY;
    if (PokemonParty_GetPkmCount(work->param->myparty) == PARTY_SIZE) {
        boxNumber = 0;
    }
    if (traded) {
        PokemonParty_SetParam(pkm, PKM_PARAM_HAPPINESS, 70);
        PokemonParty_SetParam(pkm, PKM_PARAM_SEX,
                              PML_UtilDerivePkmSex(PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL),
                                                   PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL),
                                                   PokemonParty_GetParam(pkm, PKM_PARAM_PID, NULL)));
        Upload_TradeDateUpDate(work->param->worldTrade_data, UPLOAD_DATE_DEPOSIT_TRADE);
    }
    if (boxNumber == BOX_TRAY_PARTY) {
        int count;

        PokemonParty_AddPkm(work->param->myparty, pkm);
        count = PokemonParty_GetPkmCount(work->param->myparty);
        work->evoPokemonInfo.boxNumber = BOX_TRAY_PARTY;
        work->evoPokemonInfo.pos = count - 1;
    } else {
        int pos = 0;

        BoxSaveAccessor_GetNextFreeBoxSlot(work->param->mybox, &boxNumber, &pos);
        BoxSaveAccessor_InsertPkmCore(work->param->mybox, boxNumber, WorldTrade_GetBoxPkm(pkm));
        work->evoPokemonInfo.boxNumber = boxNumber;
        work->evoPokemonInfo.pos = pos;
    }
    WorldTradeData_SetFlag(work->param->worldTrade_data, 0);
}

static void Upload_ExchangePokemonDataAdd(WorldTradeWork *work, PartyPkm *pkm, Dpw_Tr_Data *upload,
                                          Dpw_Tr_Data *exchange, int boxNumber) {
    addPkmToDex(work->param->pokedex, pkm);
    boxNumber = BOX_TRAY_PARTY;
    if (PokemonParty_GetPkmCount(work->param->myparty) == PARTY_SIZE) {
        boxNumber = 0;
    }
    PokemonParty_SetParam(pkm, PKM_PARAM_HAPPINESS, 70);
    PokemonParty_SetParam(pkm, PKM_PARAM_SEX,
                          PML_UtilDerivePkmSex(PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL),
                                               PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL),
                                               PokemonParty_GetParam(pkm, PKM_PARAM_PID, NULL)));
    if (boxNumber == BOX_TRAY_PARTY) {
        int count;

        PokemonParty_AddPkm(work->param->myparty, pkm);
        count = PokemonParty_GetPkmCount(work->param->myparty);
        work->evoPokemonInfo.boxNumber = BOX_TRAY_PARTY;
        work->evoPokemonInfo.pos = count - 1;
    } else {
        int pos = 0;

        BoxSaveAccessor_GetNextFreeBoxSlot(work->param->mybox, &boxNumber, &pos);
        BoxSaveAccessor_InsertPkmCore(work->param->mybox, boxNumber, WorldTrade_GetBoxPkm(pkm));
        work->evoPokemonInfo.boxNumber = boxNumber;
        work->evoPokemonInfo.pos = pos;
    }
    Upload_TradeDateUpDate(work->param->worldTrade_data, UPLOAD_DATE_EXCHANGE);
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
static int Upload_MyPokemonPocketFullCheck(WorldTradeWork *work, Dpw_Tr_Data *trainerData) {
    if (WorldTrade_PokemonMailCheck((PartyPkm *)trainerData->postData) &&
        PokemonParty_GetPkmCount(work->param->myparty) == PARTY_SIZE) {
        return UPLOAD_STORAGE_MAIL_PARTY_FULL;
    }
    if (work->boxPokemonNumber == 24 * BOX_POKEMON_NUMBER &&
        PokemonParty_GetPkmCount(work->param->myparty) == PARTY_SIZE) {
        return UPLOAD_STORAGE_FULL;
    }
    return UPLOAD_STORAGE_AVAILABLE;
}

static void Upload_SetSaveNextSequence(WorldTradeWork *work, u16 nextSequence1st, u16 nextSequence2nd) {
    work->saveNextSequence1st = nextSequence1st;
    work->saveNextSequence2nd = nextSequence2nd;
}

// Whether the save took the Pokémon back while the server still had it
static BOOL Upload_DuplicateCheck(WorldTradeWork *work) {
    if (WorldTradeData_GetFlag(work->param->worldTrade_data) == 0 && work->depositFlag != 0) {
        return TRUE;
    }
    return FALSE;
}

// Replaces the original trainer's name, on the Pokémon and its mail, with the version's default, and resets the
// nickname
static void Upload_ReplaceBadName(PartyPkm *pkm, HeapID heapId) {
    MessageData *messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_NAME_INPUT, HEAPID_TAIL(heapId));
    StringBuf *name = GFL_MessageDataLoadStringBufferNew(messageData, DEFAULT_NAME_MESSAGE);

    GFL_MessageDataFree(messageData);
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
