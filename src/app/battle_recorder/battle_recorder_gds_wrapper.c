// The ROM names this file gds_rap.c.
// The game's side of the Global Data Server (GDS) client: it sends the Battle Recorder's requests through the GDS
// library, which runs them in a thread, and calls the request's callback once the answer has come and what follows it
// is done. A battle video's Pokémon are checked by the server of nhttp_rap.c before the video is uploaded, and the
// uploaded video is saved with the number that the server gave it. The name is the ROM's string, which
// GFL_HeapAllocate is given.

#include "types.h"
#include "app/battle_recorder/battle_recorder_gds_wrapper.h"
#include "app/battle_recorder/battle_recorder_overlay.h"
#include "constants/arc.h"
#include "constants/language.h"
#include "constants/text_banks.h"
#include "constants/version.h"
#include "dwc/error.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/save/save_backup_system.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "pml/pml_species_names.h"
#include "poke_net/poke_net_gds.h"
#include "system/battle/battle_record.h"
#include "system/game/game_data.h"
#include "system/player/player_my_status.h"
#include "system/ui/ui_word_set.h"
#include "wifi/device/device_nhttp_wrapper.h"

#define HTTP_STATUS_OK 200
#define HTTP_STATUS_BAD_REQUEST 400
#define HTTP_STATUS_UNAUTHORIZED 401
#define HTTP_STATUS_REQUEST_TIMEOUT 408

// The server, and the frames to wait before a request with data is sent
#define GDS_WRAPPER_SERVER_URL "pkgdsprod.nintendo.co.jp"
#define GDS_WRAPPER_SERVER_PORT 12401
#define GDS_WRAPPER_SEND_WAIT 60
// The check that nhttp_rap.c sends for a battle video
#define GDS_WRAPPER_CHECK_TYPE 3

// The steps of a battle video's upload
enum {
    GDS_WRAPPER_UPLOAD_SEQUENCE_CHECK_START,
    GDS_WRAPPER_UPLOAD_SEQUENCE_CHECK_WAIT,
    GDS_WRAPPER_UPLOAD_SEQUENCE_ENCRYPT,
    GDS_WRAPPER_UPLOAD_SEQUENCE_SEND,
};

// The battle mode of each search and the mask of its bits that the server compares
typedef struct {
    u16 mode;
    u16 mask;
} GdsWrapperBattleMode;

static BOOL GdsWrapper_MainSend(GdsWrapperWork *gdsrap, BOOL *checkError);
static BOOL GdsWrapper_MainRecv(GdsWrapperWork *gdsrap);
static BOOL GdsWrapper_SubProcNone(GdsWrapperWork *gdsrap, GdsWrapperSubProc *sub);
static BOOL GdsWrapper_SubProcSaveDataNumber(GdsWrapperWork *gdsrap, GdsWrapperSubProc *sub);
static BOOL GdsWrapper_SubProcError(GdsWrapperWork *gdsrap, GdsWrapperSubProc *sub);
static BOOL GdsWrapper_GetVideoPokemonPosition(GdsWrapperWork *gdsrap, int index, s32 *client, s32 *pos);
static void GdsWrapper_CopyNickname(const u16 *src, u16 *dest, int length);
static BOOL GdsWrapper_RecvResponse(GdsWrapperWork *gdsrap);

// clang-format off
static const GdsWrapperBattleMode BattleModeBitTable[] = {
    {0x18, 0xbf},
    {0x98, 0xbf},
    {0x19, 0xbf},
    {0x99, 0xbf},
    {0x1a, 0xbf},
    {0x9a, 0xbf},
    {0x1b, 0xbf},
    {0x9b, 0xbf},
    {0x1c, 0xbf},
    {0x9c, 0xbf},
    {0x00, 0x3f},
    {0x01, 0x3f},
    {0x04, 0x3f},
    {0x28, 0x3f},
    {0x29, 0x3f},
    {0x2a, 0x3f},
    {0x2b, 0x3f},
    {0xaa, 0xbf},
    {0x38, 0x38},
    {0x00, 0x00},
};

// clang-format on

BOOL GdsWrapper_Init(GdsWrapperWork *gdsrap, const GdsWrapperInit *init) {
    BOOL ret;

    GFL_OvlLoad(OVERLAY_ID(189));
    MI_CpuFill8(gdsrap, 0, sizeof(GdsWrapperWork));
    gdsrap->heapId = init->heapId;
    gdsrap->gameData = init->gameData;
    gdsrap->loginBuffer = init->loginBuffer;
    gdsrap->callbacks = init->callbacks;
    gdsrap->lastStatus = -1;
    gdsrap->sendRequest = POKE_NET_GDS_REQCODE_LAST;
    gdsrap->recv_wait_request = POKE_NET_GDS_REQCODE_LAST;

    gdsrap->response = GFL_HeapAllocate(init->heapId, POKE_NET_GDS_GetResponseMaxSize(POKE_NET_GDS_REQCODE_ADMIN),
                                        FALSE, "gds_rap.c", 132);
    MI_CpuFill8(gdsrap->response, 0, POKE_NET_GDS_GetResponseMaxSize(POKE_NET_GDS_REQCODE_ADMIN));

    gdsrap->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_WIFI_ERROR, init->heapId);
    gdsrap->wordSet = GFL_WordSetSystemCreateDefault(init->heapId);
    gdsrap->stringBuf = GFL_StringBufCreate(0x100, init->heapId);

    gdsrap->auth.PID = init->profileId;
    gdsrap->auth.ROMCode = GAME_VERSION;
    gdsrap->auth.LangCode = GAME_LANGUAGE;
    ret = POKE_NET_GDS_Initialize(&gdsrap->auth, GDS_WRAPPER_SERVER_URL, GDS_WRAPPER_SERVER_PORT);
    GFL_ASSERT(ret == TRUE);
    gdsrap->isActive = TRUE;
    gdsrap->initialized = TRUE;
    return TRUE;
}

void GdsWrapper_Exit(GdsWrapperWork *gdsrap) {
    if (gdsrap->p_nhttp != NULL) {
        NHttpRap_FreePostData(gdsrap->p_nhttp);
        NHttpRap_Destroy(gdsrap->p_nhttp);
    }
    POKE_NET_GDS_Release();
    gdsrap->isActive = FALSE;
    GFL_StringBufFree(gdsrap->stringBuf);
    GFL_WordSetSystemFree(gdsrap->wordSet);
    GFL_MessageDataFree(gdsrap->messageData);
    GFL_HeapFree(gdsrap->response);
    GFL_OvlUnload(OVERLAY_ID(189));
}

BOOL GdsWrapper_SendMusicalShotUpload(GdsWrapperWork *gdsrap, GdsProfile *profile, MusicalShot *shot) {
    if (GdsWrapper_IsIdle(gdsrap) == FALSE) {
        return FALSE;
    }
    gdsrap->send.musicalShot.Profile = *profile;
    gdsrap->send.musicalShot.Data = *shot;
    gdsrap->sendWait = GDS_WRAPPER_SEND_WAIT;
    gdsrap->sendRequest = POKE_NET_GDS_REQCODE_MUSICALSHOT_REGIST;
    return TRUE;
}

BOOL GdsWrapper_SendMusicalShotDownload(GdsWrapperWork *gdsrap, u16 species) {
    if (GdsWrapper_IsIdle(gdsrap) == FALSE) {
        return FALSE;
    }
    gdsrap->species = species;
    gdsrap->sendRequest = POKE_NET_GDS_REQCODE_MUSICALSHOT_GET;
    return TRUE;
}

BOOL GdsWrapper_SendBattleVideoUpload(GdsWrapperWork *gdsrap, GdsProfile *profile) {
    BattleRecVideo *video = BattleRecordOv_GetVideo();
    BattleRecordPkm *pkm;
    int i;
    s32 client;
    s32 pos;
    s32 clientCount;
    s32 pkmCount;

    if (GdsWrapper_IsIdle(gdsrap) == FALSE) {
        return FALSE;
    }

    // Keep the nicknames, in case the check of the Pokémon takes them out of the video
    BattleRecord_GetModeCounts(video->header.mode, &clientCount, &pkmCount);
    for (i = 0; i < BATTLE_RECORD_HEADER_PKM_MAX; i++) {
        if (!GdsWrapper_GetVideoPokemonPosition(gdsrap, i, &client, &pos)) {
            break;
        }
        pkm = &video->body.parties[client].pkm[pos];
        GdsWrapper_CopyNickname(pkm->nickname, gdsrap->nicknames[i], 11);
    }
    gdsrap->nicknamesReplaced = FALSE;
    gdsrap->checkCount = 0;

    gdsrap->send.video = video;
    MI_CpuCopy8(profile, getVSPlayerAllocation(), sizeof(GdsProfile));
    gdsrap->sendWait = GDS_WRAPPER_SEND_WAIT;
    gdsrap->sendRequest = POKE_NET_GDS_REQCODE_BATTLEDATA_REGIST;
    return TRUE;
}

BOOL GdsWrapper_SendBattleVideoSearch(GdsWrapperWork *gdsrap, u16 species, u32 search_mode_number, u8 country,
                                      u8 area) {
    if (GdsWrapper_IsIdle(gdsrap) == FALSE) {
        return FALSE;
    }
    // GFL_ASSERT written out: the game prints the names this code had before, for BattleModeBitTable
    // (BattleModeBitTbl), search_mode_number (search_mode_no)
    if (!(search_mode_number < NELEMS(BattleModeBitTable))) {
        GFL_DebugAssertFail("", 0, "search_mode_no < NELEMS(BattleModeBitTbl)");
    }

    MI_CpuFill8(&gdsrap->send.condition, 0, sizeof(POKE_NET_GDS_BATTLEDATA_SEARCHCONDITION));
    gdsrap->send.condition.MonsNo = species;
    gdsrap->send.condition.BattleMode = BattleModeBitTable[search_mode_number].mode;
    gdsrap->send.condition.BattleModeMask = BattleModeBitTable[search_mode_number].mask;
    gdsrap->send.condition.Country = country;
    gdsrap->send.condition.Area = area;
    gdsrap->send.condition.ServerVersion = BATTLE_RECORD_VERSION;
    gdsrap->searchType = POKE_NET_GDS_BATTLEDATA_SEARCHTYPE_CONDITION;
    gdsrap->sendRequest = POKE_NET_GDS_REQCODE_BATTLEDATA_SEARCH;
    return TRUE;
}

BOOL GdsWrapper_SendBattleVideoList1(GdsWrapperWork *gdsrap) {
    if (GdsWrapper_IsIdle(gdsrap) == FALSE) {
        return FALSE;
    }
    gdsrap->searchType = POKE_NET_GDS_BATTLEDATA_SEARCHTYPE_LIST1;
    gdsrap->sendRequest = POKE_NET_GDS_REQCODE_BATTLEDATA_SEARCH;
    return TRUE;
}

BOOL GdsWrapper_SendBattleVideoList2(GdsWrapperWork *gdsrap) {
    if (GdsWrapper_IsIdle(gdsrap) == FALSE) {
        return FALSE;
    }
    gdsrap->searchType = POKE_NET_GDS_BATTLEDATA_SEARCHTYPE_LIST2;
    gdsrap->sendRequest = POKE_NET_GDS_REQCODE_BATTLEDATA_SEARCH;
    return TRUE;
}

BOOL GdsWrapper_SendBattleVideoList3(GdsWrapperWork *gdsrap) {
    if (GdsWrapper_IsIdle(gdsrap) == FALSE) {
        return FALSE;
    }
    gdsrap->searchType = POKE_NET_GDS_BATTLEDATA_SEARCHTYPE_LIST3;
    gdsrap->sendRequest = POKE_NET_GDS_REQCODE_BATTLEDATA_SEARCH;
    return TRUE;
}

BOOL GdsWrapper_SendBattleVideoDownload(GdsWrapperWork *gdsrap, u64 dataNumber) {
    if (GdsWrapper_IsIdle(gdsrap) == FALSE) {
        return FALSE;
    }
    gdsrap->dataNumber = dataNumber;
    gdsrap->sendRequest = POKE_NET_GDS_REQCODE_BATTLEDATA_GET;
    return TRUE;
}

BOOL GdsWrapper_SendBattleVideoFavorite(GdsWrapperWork *gdsrap, u64 dataNumber) {
    if (GdsWrapper_IsIdle(gdsrap) == FALSE) {
        return FALSE;
    }
    gdsrap->dataNumber = dataNumber;
    gdsrap->sendRequest = POKE_NET_GDS_REQCODE_BATTLEDATA_FAVORITE;
    return TRUE;
}

BOOL GdsWrapper_Main(GdsWrapperWork *gdsrap) {
    BOOL checkError;

    if (gdsrap->isActive == TRUE) {
        // Send the request once the library is free
        if (gdsrap->sendRequest != POKE_NET_GDS_REQCODE_LAST) {
            if (gdsrap->sendWait != 0) {
                gdsrap->sendWait--;
            } else {
                switch (POKE_NET_GDS_GetStatus()) {
                case POKE_NET_GDS_STATUS_INITIALIZED:
                case POKE_NET_GDS_STATUS_ABORTED:
                case POKE_NET_GDS_STATUS_FINISHED:
                case POKE_NET_GDS_STATUS_ERROR:
                    if (GdsWrapper_MainSend(gdsrap, &checkError) == TRUE) {
                        gdsrap->sendRequest = POKE_NET_GDS_REQCODE_LAST;
                        gdsrap->uploadSequence = GDS_WRAPPER_UPLOAD_SEQUENCE_CHECK_START;
                        if (checkError == TRUE) {
                            gdsrap->result.type = GDS_WRAPPER_RESULT_TYPE_SERVER_ERROR;
                            gdsrap->result.code = POKE_NET_GDS_REQCODE_BATTLEDATA_REGIST;
                            gdsrap->result.detail = gdsrap->httpError;
                            gdsrap->result.isValid = TRUE;
                            if (gdsrap->callbacks.onUploadVideoEnd != NULL) {
                                gdsrap->callbacks.onUploadVideoEnd(gdsrap->callbacks.work, &gdsrap->result);
                            }
                        }
                    }
                    break;
                }
            }
        }

        GdsWrapper_MainRecv(gdsrap);

        // What follows the answer, then the request's callback
        if (gdsrap->sub.func != NULL) {
            if (gdsrap->sub.func(gdsrap, &gdsrap->sub) == TRUE) {
                gdsrap->sub.func = NULL;
                if (gdsrap->sub.callback != NULL) {
                    gdsrap->sub.callback(gdsrap->callbacks.work, &gdsrap->result);
                    gdsrap->sub.callback = NULL;
                }
                MI_CpuFill8(&gdsrap->sub, 0, sizeof(GdsWrapperSubProc));
                gdsrap->recv_wait_request = POKE_NET_GDS_REQCODE_LAST;
            }
        }
    }
    return TRUE;
}

// Sends the request, returning TRUE once it is sent. A battle video's Pokémon are checked first, which takes several
// calls; if the check could not be made, this gives TRUE in checkError as well
static BOOL GdsWrapper_MainSend(GdsWrapperWork *gdsrap, BOOL *checkError) {
    BOOL result = FALSE;
    BOOL searchResult = FALSE;

    *checkError = FALSE;
    switch (gdsrap->sendRequest) {
    case POKE_NET_GDS_REQCODE_MUSICALSHOT_REGIST:
        result = POKE_NET_GDS_MusicalShotRegist(&gdsrap->send.musicalShot, gdsrap->response);
        break;
    case POKE_NET_GDS_REQCODE_MUSICALSHOT_GET:
        result = POKE_NET_GDS_MusicalShotGet(gdsrap->species, gdsrap->response);
        break;
    case POKE_NET_GDS_REQCODE_BATTLEDATA_REGIST:
        switch (gdsrap->uploadSequence) {
        case GDS_WRAPPER_UPLOAD_SEQUENCE_CHECK_START: {
            BattleRecVideo *video = BattleRecordOv_GetVideo();
            s32 clientCount;
            s32 pkmCount;
            int i;
            BOOL ret;

            GFL_ASSERT(gdsrap->p_nhttp == NULL);
            gdsrap->p_nhttp = NHttpRap_Create(
                gdsrap->heapId, PlayerInfo_GetProfileId(GetGameDataPlayerInfo(gdsrap->gameData)), gdsrap->loginBuffer);
            NHttpRap_BeginPost(gdsrap->p_nhttp, gdsrap->heapId, sizeof(BattleRecordPkm) * BATTLE_RECORD_HEADER_PKM_MAX,
                               GDS_WRAPPER_CHECK_TYPE);
            BattleRecord_GetModeCounts(video->header.mode, &clientCount, &pkmCount);
            gdsrap->pkmCount = 0;
            for (i = 0; i < clientCount; i++) {
                NHttpRap_AddPostData(gdsrap->p_nhttp, video->body.parties[i].pkm,
                                     sizeof(BattleRecordPkm) * video->body.parties[i].count);
                gdsrap->pkmCount += video->body.parties[i].count;
            }
            ret = NHttpRap_SendValidate(gdsrap->p_nhttp);
            GFL_ASSERT(ret);
            ret = NHttpRap_StartRequest(gdsrap->p_nhttp) == 0;
            GFL_ASSERT(ret);
            gdsrap->uploadSequence++;
            break;
        }
        case GDS_WRAPPER_UPLOAD_SEQUENCE_CHECK_WAIT: {
            int status = NHttpRap_GetStatus(gdsrap->p_nhttp);
            int error = NHttpRap_Poll(gdsrap->p_nhttp);

            if (status != HTTP_STATUS_OK && error != NHTTP_STATUS_RUNNING) {
                switch (NHttpRap_GetStatus(gdsrap->p_nhttp)) {
                case HTTP_STATUS_BAD_REQUEST:
                    gdsrap->httpError = GDS_WRAPPER_HTTP_ERROR_BAD_REQUEST;
                    break;
                case HTTP_STATUS_UNAUTHORIZED:
                    gdsrap->httpError = GDS_WRAPPER_HTTP_ERROR_UNAUTHORIZED;
                    break;
                case HTTP_STATUS_REQUEST_TIMEOUT:
                    gdsrap->httpError = GDS_WRAPPER_HTTP_ERROR_TIMEOUT;
                    break;
                default:
                    gdsrap->httpError = GDS_WRAPPER_HTTP_ERROR_OTHER;
                    break;
                }
                NHttpRap_FreePostData(gdsrap->p_nhttp);
                NHttpRap_EndRequest(gdsrap->p_nhttp);
                NHttpRap_Destroy(gdsrap->p_nhttp);
                gdsrap->p_nhttp = NULL;
                *checkError = TRUE;
                return TRUE;
            }
            if (error == 0) {
                void *answer = NHttpRap_GetAnswer(gdsrap->p_nhttp);
                int i;

                if (NHttpRap_GetCheckStatus(answer) == 0) {
                    // The Pokémon passed: the upload carries the check's signature
                    gdsrap->checkFailed = FALSE;
                    MI_CpuCopy8(NHttpRap_GetCheckSignature(answer, gdsrap->pkmCount), gdsrap->signature,
                                GDS_WRAPPER_SIGNATURE_SIZE);
                    for (i = 0; i < gdsrap->pkmCount; i++) {
                        gdsrap->checkResult = NHttpRap_GetCheckResult(answer, i);
                    }
                    gdsrap->uploadSequence++;
                } else {
                    // Give the Pokémon that failed their species' names and check once more
                    BattleRecVideo *video = BattleRecordOv_GetVideo();
                    s32 client;
                    s32 pos;
                    s32 clientCount;
                    s32 pkmCount;

                    if (gdsrap->checkCount == 1) {
                        gdsrap->checkFailed = TRUE;
                    }
                    BattleRecord_GetModeCounts(video->header.mode, &clientCount, &pkmCount);
                    for (i = 0; i < gdsrap->pkmCount; i++) {
                        gdsrap->checkResult = NHttpRap_GetCheckResult(answer, i);
                        if (gdsrap->checkResult != 0 && gdsrap->checkCount == 0) {
                            BattleRecordPkm *pkm;

                            if (!GdsWrapper_GetVideoPokemonPosition(gdsrap, i, &client, &pos)) {
                                break;
                            }
                            pkm = &video->body.parties[client].pkm[pos];
                            GFL_MessageDataLoadRawString(g_PMLSpeciesNamesResident, pkm->species, pkm->nickname, 11);
                            gdsrap->nicknamesReplaced = TRUE;
                        }
                    }
                    if (gdsrap->checkCount == 0) {
                        BattleRecord_UpdateBodyCRC(BattleRecord_GetBody());
                        gdsrap->uploadSequence = GDS_WRAPPER_UPLOAD_SEQUENCE_CHECK_START;
                        gdsrap->checkCount++;
                    } else {
                        gdsrap->uploadSequence++;
                    }
                }
                NHttpRap_FreePostData(gdsrap->p_nhttp);
                NHttpRap_Destroy(gdsrap->p_nhttp);
                gdsrap->p_nhttp = NULL;
            } else {
                if (error != NHTTP_STATUS_RUNNING && gdsrap->p_nhttp != NULL) {
                    NHttpRap_FreePostData(gdsrap->p_nhttp);
                    NHttpRap_EndRequest(gdsrap->p_nhttp);
                    NHttpRap_Destroy(gdsrap->p_nhttp);
                    gdsrap->p_nhttp = NULL;
                    return TRUE;
                }
                return FALSE;
            }
            break;
        }
        case GDS_WRAPPER_UPLOAD_SEQUENCE_ENCRYPT:
            BattleRecordOv_EncryptBody(GameData_GetSaveControl(gdsrap->gameData));
            gdsrap->uploadSequence++;
            break;
        case GDS_WRAPPER_UPLOAD_SEQUENCE_SEND:
            result = POKE_NET_GDS_BattleDataRegist(gdsrap->send.video, gdsrap->signature, GDS_WRAPPER_SIGNATURE_SIZE,
                                                   gdsrap->response);
            break;
        }
        break;
    case POKE_NET_GDS_REQCODE_BATTLEDATA_SEARCH:
        switch (gdsrap->searchType) {
        case POKE_NET_GDS_BATTLEDATA_SEARCHTYPE_CONDITION:
            searchResult = POKE_NET_GDS_BattleDataSearchCondition(&gdsrap->send.condition, gdsrap->response);
            break;
        case POKE_NET_GDS_BATTLEDATA_SEARCHTYPE_LIST1:
            searchResult = POKE_NET_GDS_BattleDataSearchList1(BATTLE_RECORD_VERSION, gdsrap->response);
            break;
        case POKE_NET_GDS_BATTLEDATA_SEARCHTYPE_LIST2:
            searchResult = POKE_NET_GDS_BattleDataSearchList2(BATTLE_RECORD_VERSION, gdsrap->response);
            break;
        case POKE_NET_GDS_BATTLEDATA_SEARCHTYPE_LIST3:
            searchResult = POKE_NET_GDS_BattleDataSearchList3(BATTLE_RECORD_VERSION, gdsrap->response);
            break;
        }
        // The search has a result of its own: with one variable, the stores are shared differently
        result = searchResult;
        break;
    case POKE_NET_GDS_REQCODE_BATTLEDATA_GET:
        result = POKE_NET_GDS_BattleDataGet(gdsrap->dataNumber, BATTLE_RECORD_VERSION, gdsrap->response);
        break;
    case POKE_NET_GDS_REQCODE_BATTLEDATA_FAVORITE:
        result = POKE_NET_GDS_BattleDataFavorite(gdsrap->dataNumber, gdsrap->response);
        break;
    default:
        GFL_ASSERT(0);
        break;
    }

    if (result == TRUE) {
        gdsrap->recv_wait_request = gdsrap->sendRequest;
    }
    return result;
}

// Watches the library's status while an answer is waited for: the answer, an abort or an error ends the request
static BOOL GdsWrapper_MainRecv(GdsWrapperWork *gdsrap) {
    if (gdsrap->recv_wait_request == POKE_NET_GDS_REQCODE_LAST) {
        return TRUE;
    }

    gdsrap->status = POKE_NET_GDS_GetStatus();
    if (gdsrap->status != gdsrap->lastStatus) {
        switch (gdsrap->status) {
        case POKE_NET_GDS_STATUS_INACTIVE:
        case POKE_NET_GDS_STATUS_INITIALIZED:
        case POKE_NET_GDS_STATUS_REQUEST:
        case POKE_NET_GDS_STATUS_NETSETTING:
        case POKE_NET_GDS_STATUS_CONNECTING:
        case POKE_NET_GDS_STATUS_SENDING:
        case POKE_NET_GDS_STATUS_RECEIVING:
            break;
        case POKE_NET_GDS_STATUS_ABORTED:
            gdsrap->result.type = GDS_WRAPPER_RESULT_TYPE_ABORTED;
            gdsrap->result.code = 0;
            gdsrap->result.detail = POKE_NET_GDS_STATUS_ABORTED;
            gdsrap->result.isValid = TRUE;
            gdsrap->sub.func = GdsWrapper_SubProcError;
            break;
        case POKE_NET_GDS_STATUS_FINISHED:
            gdsrap->sub.func = GdsWrapper_SubProcNone;
            GdsWrapper_RecvResponse(gdsrap);
            break;
        case POKE_NET_GDS_STATUS_ERROR:
            gdsrap->result.type = GDS_WRAPPER_RESULT_TYPE_LIB_ERROR;
            gdsrap->result.code = 0;
            gdsrap->result.detail = POKE_NET_GDS_GetLastErrorCode();
            gdsrap->result.isValid = TRUE;
            gdsrap->sub.func = GdsWrapper_SubProcError;
            break;
        }
        gdsrap->lastStatus = gdsrap->status;
    }
    return TRUE;
}

static BOOL GdsWrapper_SubProcNone(GdsWrapperWork *gdsrap, GdsWrapperSubProc *sub) {
    return TRUE;
}

// After a battle video's upload: gives the video its nicknames back, and saves it with the number the server gave it
static BOOL GdsWrapper_SubProcSaveDataNumber(GdsWrapperWork *gdsrap, GdsWrapperSubProc *sub) {
    POKE_NET_RESPONSE *res;
    POKE_NET_GDS_RESPONSE_REGIST *param;
    u32 result;

    if (sub->seq == 0 && gdsrap->nicknamesReplaced) {
        BattleRecVideo *video = BattleRecordOv_GetVideo();
        BattleRecordPkm *pkm;
        int i;
        s32 client;
        s32 pos;
        s32 clientCount;
        s32 pkmCount;

        BattleRecord_DecryptBody();
        BattleRecord_GetModeCounts(video->header.mode, &clientCount, &pkmCount);
        for (i = 0; i < BATTLE_RECORD_HEADER_PKM_MAX; i++) {
            if (!GdsWrapper_GetVideoPokemonPosition(gdsrap, i, &client, &pos)) {
                break;
            }
            pkm = &video->body.parties[client].pkm[pos];
            GdsWrapper_CopyNickname(gdsrap->nicknames[i], pkm->nickname, 11);
        }
        BattleRecord_UpdateBodyCRC(BattleRecord_GetBody());
        BattleRecord_EncryptBody();
    }

    res = POKE_NET_GDS_GetResponse();
    param = (POKE_NET_GDS_RESPONSE_REGIST *)res->Param;
    result =
        BattleRecordOv_SaveDataNumber(gdsrap->gameData, param->Code, &sub->seq, &sub->saveSequence, gdsrap->heapId);
    if (result == SAVE_RESULT_OK || result == SAVE_RESULT_NG) {
        return TRUE;
    }
    return FALSE;
}

static BOOL GdsWrapper_SubProcError(GdsWrapperWork *gdsrap, GdsWrapperSubProc *sub) {
    return TRUE;
}

void GdsWrapper_OnNetEvent(GdsWrapperWork *gdsrap, int code, int errorType, int error) {
    if (errorType == DWC_ETYPE_SHUTDOWN_FM || errorType == DWC_ETYPE_DISCONNECT) {
        if (gdsrap->p_nhttp != NULL) {
            NHttpRap_FreePostData(gdsrap->p_nhttp);
            NHttpRap_EndRequest(gdsrap->p_nhttp);
            NHttpRap_Destroy(gdsrap->p_nhttp);
            gdsrap->p_nhttp = NULL;
        }
    }
}

// Gives the client and the place in its party of the loaded video's Pokémon of an index, counting through the
// parties; FALSE if there are fewer
static BOOL GdsWrapper_GetVideoPokemonPosition(GdsWrapperWork *gdsrap, int index, s32 *client, s32 *pos) {
    int count = 0;
    BattleRecVideo *video = BattleRecordOv_GetVideo();
    s32 clientCount;
    s32 pkmCount;

    BattleRecord_GetModeCounts(video->header.mode, &clientCount, &pkmCount);
    for (*client = 0; *client < clientCount; (*client)++) {
        for (*pos = 0; *pos < video->body.parties[*client].count; (*pos)++) {
            if (count == index) {
                return TRUE;
            }
            count++;
        }
    }
    return FALSE;
}

static void GdsWrapper_CopyNickname(const u16 *src, u16 *dest, int length) {
    MI_CpuCopy8(src, dest, length * sizeof(u16));
}

// Takes the library's answer: whether the server's result is a success, the callback of the request, and what is
// left to do before it is called
static BOOL GdsWrapper_RecvResponse(GdsWrapperWork *gdsrap) {
    BOOL ret = TRUE;
    POKE_NET_RESPONSE *res = POKE_NET_GDS_GetResponse();

    POKE_NET_GDS_GetResponseSize();
    // GFL_ASSERT written out: the game prints the names this code had before, for recv_wait_request (recv_wait_req)
    if (!(gdsrap->recv_wait_request == res->ReqCode)) {
        GFL_DebugAssertFail("", 0, "gdsrap->recv_wait_req == res->ReqCode");
    }

    gdsrap->sub.callback = NULL;
    switch (res->ReqCode) {
    case POKE_NET_GDS_REQCODE_DEBUG_MESSAGE:
        break;
    case POKE_NET_GDS_REQCODE_MUSICALSHOT_REGIST:
        ret = GdsWrapperResponse_MusicalShotUpload(gdsrap, res);
        gdsrap->sub.callback = gdsrap->callbacks.onUploadMusicalShotEnd;
        break;
    case POKE_NET_GDS_REQCODE_MUSICALSHOT_GET:
        ret = GdsWrapperResponse_MusicalShotDownload(gdsrap, res);
        gdsrap->sub.callback = gdsrap->callbacks.onDownloadMusicalShotEnd;
        break;
    case POKE_NET_GDS_REQCODE_BATTLEDATA_REGIST:
        ret = GdsWrapperResponse_BattleVideoUpload(gdsrap, res);
        gdsrap->sub.callback = gdsrap->callbacks.onUploadVideoEnd;
        if (ret == TRUE) {
            gdsrap->sub.func = GdsWrapper_SubProcSaveDataNumber;
        }
        break;
    case POKE_NET_GDS_REQCODE_BATTLEDATA_SEARCH:
        ret = GdsWrapperResponse_BattleVideoSearch(gdsrap, res);
        gdsrap->sub.callback = gdsrap->callbacks.onDownloadVideoListEnd;
        break;
    case POKE_NET_GDS_REQCODE_BATTLEDATA_GET:
        ret = GdsWrapperResponse_BattleVideoDownload(gdsrap, res);
        gdsrap->sub.callback = gdsrap->callbacks.onDownloadVideoEnd;
        break;
    case POKE_NET_GDS_REQCODE_BATTLEDATA_FAVORITE:
        ret = GdsWrapperResponse_BattleVideoFavorite(gdsrap, res);
        gdsrap->sub.callback = gdsrap->callbacks.onFavoriteVideoEnd;
        break;
    }

    if (ret == FALSE) {
        gdsrap->result.type = GDS_WRAPPER_RESULT_TYPE_SERVER_ERROR;
        gdsrap->result.code = res->ReqCode;
        gdsrap->result.detail = res->Result;
        gdsrap->result.isValid = TRUE;
    } else {
        gdsrap->result.isValid = FALSE;
    }
    return ret;
}

BOOL GdsWrapper_GetResult(GdsWrapperWork *gdsrap, GdsWrapperResult **result) {
    *result = &gdsrap->result;
    return (*result)->isValid;
}

void GdsWrapper_ClearResult(GdsWrapperWork *gdsrap) {
    MI_CpuFill8(&gdsrap->result, 0, sizeof(GdsWrapperResult));
}

BOOL GdsWrapper_IsIdle(GdsWrapperWork *gdsrap) {
    if (gdsrap->sendRequest == POKE_NET_GDS_REQCODE_LAST && gdsrap->recv_wait_request == POKE_NET_GDS_REQCODE_LAST) {
        return TRUE;
    }
    return FALSE;
}
