// The ROM names this file br_net.c.
// The Battle Recorder's connection to the Global Link: the requests that its online modes make to the Global Data
// Storage client, which the overlay 201 holds, and the result messages that they end with. The name is the ROM's
// string, which GFL_HeapAllocate is given.

#include "types.h"
#include "app/battle_recorder/battle_recorder_gds_wrapper.h"
#include "app/battle_recorder/battle_recorder_net.h"
#include "dwc/error.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_gf_overlay.h"
#include "system/game/game_data.h"
#include "system/net/net_gds_profile.h"
#include "system/player/player_my_status.h"
#include "system/sound/sound_system.h"
#include "wifi/device/device_dwc_wrapper.h"
#include "wifi/device/device_dwc_wrapper_common.h"

typedef struct BattleRecorderNetSequence BattleRecorderNetSequence;

typedef void (*BattleRecorderNetSequenceFunction)(BattleRecorderNetSequence *sequenceWork, u32 *sequence,
                                                  BattleRecorderNet *net);

// A step of a request, which runs every frame until it sets the next one
struct BattleRecorderNetSequence {
    BattleRecorderNetSequenceFunction func;
    u32 seq;
    BattleRecorderNet *net;
    u32 unusedC;
};

struct BattleRecorderNet {
    // The GDS client's work
    GdsWrapperWork gdsrap;
    BOOL isOpen;
    GdsProfile *profile;
    BattleRecorderNetSequence *seq;
    BattleRecorderNetRequestParam param;
    // Set by the GDS client's callbacks as the requests finish
    BOOL uploadMusicalShotEnd;
    BOOL downloadMusicalShotEnd;
    BOOL uploadVideoEnd;
    BOOL downloadVideoEnd;
    BOOL downloadVideoListEnd;
    // Cleared with the result flags above, never touched
    u32 unused5cc;
    u32 unused5d0;
    u32 unused5d4;
    BOOL favoriteVideoEnd;
    BOOL isFailed;
    GameData *gameData;
};

static void BattleRecorderNet_SequenceIdle(BattleRecorderNetSequence *sequenceWork, u32 *sequence,
                                           BattleRecorderNet *net);
static void BattleRecorderNet_SequenceWaitEnd(BattleRecorderNetSequence *sequenceWork, u32 *sequence,
                                              BattleRecorderNet *net);
static void BattleRecorderNet_SequenceUploadMusicalShot(BattleRecorderNetSequence *sequenceWork, u32 *sequence,
                                                        BattleRecorderNet *net);
static void BattleRecorderNet_SequenceDownloadMusicalShot(BattleRecorderNetSequence *sequenceWork, u32 *sequence,
                                                          BattleRecorderNet *net);
static void BattleRecorderNet_SequenceUploadVideo(BattleRecorderNetSequence *sequenceWork, u32 *sequence,
                                                  BattleRecorderNet *net);
static void BattleRecorderNet_SequenceDownloadVideo(BattleRecorderNetSequence *sequenceWork, u32 *sequence,
                                                    BattleRecorderNet *net);
static void BattleRecorderNet_SequenceSearchVideo(BattleRecorderNetSequence *sequenceWork, u32 *sequence,
                                                  BattleRecorderNet *net);
static void BattleRecorderNet_SequenceDownloadVideoList1(BattleRecorderNetSequence *sequenceWork, u32 *sequence,
                                                         BattleRecorderNet *net);
static void BattleRecorderNet_SequenceDownloadVideoList3(BattleRecorderNetSequence *sequenceWork, u32 *sequence,
                                                         BattleRecorderNet *net);
static void BattleRecorderNet_SequenceDownloadVideoList2(BattleRecorderNetSequence *sequenceWork, u32 *sequence,
                                                         BattleRecorderNet *net);
static void BattleRecorderNet_SequenceFavoriteVideo(BattleRecorderNetSequence *sequenceWork, u32 *sequence,
                                                    BattleRecorderNet *net);
static void BattleRecorderNet_OnUploadMusicalShotEnd(void *work, const GdsWrapperResult *result);
static void BattleRecorderNet_OnDownloadMusicalShotEnd(void *work, const GdsWrapperResult *result);
static void BattleRecorderNet_OnUploadVideoEnd(void *work, const GdsWrapperResult *result);
static void BattleRecorderNet_OnDownloadVideoListEnd(void *work, const GdsWrapperResult *result);
static void BattleRecorderNet_OnDownloadVideoEnd(void *work, const GdsWrapperResult *result);
static void BattleRecorderNet_OnFavoriteVideoEnd(void *work, const GdsWrapperResult *result);
static BattleRecorderNetSequence *BattleRecorderNetSequence_Init(BattleRecorderNet *net,
                                                                 BattleRecorderNetSequenceFunction func, HeapID heapId);
static void BattleRecorderNetSequence_Exit(BattleRecorderNetSequence *work);
static void BattleRecorderNetSequence_Main(BattleRecorderNetSequence *work);
static void BattleRecorderNetSequence_SetNext(BattleRecorderNetSequence *work, BattleRecorderNetSequenceFunction func);
static BOOL BattleRecorderNetSequence_IsComp(const BattleRecorderNetSequence *work,
                                             BattleRecorderNetSequenceFunction func);
static u32 BattleRecorderNet_EventFunction(void *work, int code, int errorType, int error);

BattleRecorderNet *BattleRecorderNet_Init(GameData *gameData, u32 loginBuffer, HeapID heapId) {
    BattleRecorderNet *net;
    GdsWrapperInit init;

    GFL_OvlLoad(OVERLAY_ID(201));
    net = GFL_HeapAllocate(heapId, sizeof(BattleRecorderNet), FALSE, "br_net.c", 151);
    MI_CpuFill8(net, 0, sizeof(BattleRecorderNet));
    net->gameData = gameData;

    MI_CpuFill8(&init, 0, sizeof(GdsWrapperInit));
    init.gameData = gameData;
    init.profileId = PlayerInfo_GetProfileId(GetGameDataPlayerInfo(gameData));
    init.loginBuffer = (void *)loginBuffer;
    init.callbacks.work = net;
    init.callbacks.onUploadMusicalShotEnd = BattleRecorderNet_OnUploadMusicalShotEnd;
    init.callbacks.onDownloadMusicalShotEnd = BattleRecorderNet_OnDownloadMusicalShotEnd;
    init.callbacks.onUploadVideoEnd = BattleRecorderNet_OnUploadVideoEnd;
    init.callbacks.onDownloadVideoListEnd = BattleRecorderNet_OnDownloadVideoListEnd;
    init.callbacks.onDownloadVideoEnd = BattleRecorderNet_OnDownloadVideoEnd;
    init.callbacks.onFavoriteVideoEnd = BattleRecorderNet_OnFavoriteVideoEnd;
    GdsWrapper_Init(&net->gdsrap, &init);
    net->isOpen = TRUE;

    GameData_GetSaveControl(gameData);
    net->profile = GdsProfile_Create(heapId);
    GdsProfile_SetFromGameData(net->profile, gameData);
    net->seq = BattleRecorderNetSequence_Init(net, BattleRecorderNet_SequenceIdle, heapId);
    DWCWrapper_SetEventFunc(BattleRecorderNet_EventFunction, net);
    return net;
}

void BattleRecorderNet_Exit(BattleRecorderNet *net) {
    DWCWrapper_SetEventFunc(NULL, NULL);
    BattleRecorderNetSequence_Exit(net->seq);
    GdsProfile_Free(net->profile);
    if (net->isOpen) {
        GdsWrapper_Exit(&net->gdsrap);
        net->isOpen = FALSE;
    }
    GFL_HeapFree(net);
    GFL_OvlUnload(OVERLAY_ID(201));
}

void BattleRecorderNet_Main(BattleRecorderNet *net) {
    if (net->isOpen) {
        BattleRecorderNetSequence_Main(net->seq);
        GdsWrapper_Main(&net->gdsrap);
    }
}

void BattleRecorderNet_StartRequest(BattleRecorderNet *net, int type, const BattleRecorderNetRequestParam *param) {
    // GFL_ASSERT written out: the game prints the names this code had before, for BATTLE_RECORDER_NET_REQUEST_MAX
    // (BR_NET_REQUEST_MAX)
    if (!(type < BATTLE_RECORDER_NET_REQUEST_COUNT)) {
        GFL_DebugAssertFail("", 0, "type < BR_NET_REQUEST_MAX");
    }

    if (param != NULL) {
        net->param = *param;
    }
    MI_CpuFill8(&net->uploadMusicalShotEnd, 0, 0x24);

    switch (type) {
    case BATTLE_RECORDER_NET_REQUEST_UPLOAD_MUSICAL_SHOT:
        BattleRecorderNetSequence_SetNext(net->seq, BattleRecorderNet_SequenceUploadMusicalShot);
        break;
    case BATTLE_RECORDER_NET_REQUEST_DOWNLOAD_MUSICAL_SHOT:
        BattleRecorderNetSequence_SetNext(net->seq, BattleRecorderNet_SequenceDownloadMusicalShot);
        break;
    case BATTLE_RECORDER_NET_REQUEST_UPLOAD_VIDEO:
        BattleRecorderNetSequence_SetNext(net->seq, BattleRecorderNet_SequenceUploadVideo);
        break;
    case BATTLE_RECORDER_NET_REQUEST_DOWNLOAD_VIDEO:
        BattleRecorderNetSequence_SetNext(net->seq, BattleRecorderNet_SequenceDownloadVideo);
        break;
    case BATTLE_RECORDER_NET_REQUEST_SEARCH_VIDEO:
        BattleRecorderNetSequence_SetNext(net->seq, BattleRecorderNet_SequenceSearchVideo);
        break;
    case BATTLE_RECORDER_NET_REQUEST_DOWNLOAD_VIDEO_LIST1:
        BattleRecorderNetSequence_SetNext(net->seq, BattleRecorderNet_SequenceDownloadVideoList1);
        break;
    case BATTLE_RECORDER_NET_REQUEST_DOWNLOAD_VIDEO_LIST3:
        BattleRecorderNetSequence_SetNext(net->seq, BattleRecorderNet_SequenceDownloadVideoList3);
        break;
    case BATTLE_RECORDER_NET_REQUEST_DOWNLOAD_VIDEO_LIST2:
        BattleRecorderNetSequence_SetNext(net->seq, BattleRecorderNet_SequenceDownloadVideoList2);
        break;
    case BATTLE_RECORDER_NET_REQUEST_FAVORITE_VIDEO:
        BattleRecorderNetSequence_SetNext(net->seq, BattleRecorderNet_SequenceFavoriteVideo);
        break;
    default:
        GFL_ASSERT(0);
        break;
    }
}

BOOL BattleRecorderNet_IsRequestEnd(BattleRecorderNet *net) {
    return BattleRecorderNetSequence_IsComp(net->seq, BattleRecorderNet_SequenceIdle);
}

BOOL BattleRecorderNet_GetDownloadMusicalShot(BattleRecorderNet *net, BattleRecorderMusicalShotRecv **tbl, int tableMax,
                                              int *recvNumber) {
    BOOL isEnd = net->downloadMusicalShotEnd;

    if (isEnd) {
        *recvNumber = GdsWrapperResponse_GetMusicalShots(&net->gdsrap, (POKE_NET_GDS_MUSICALSHOT_SEND **)tbl, tableMax);
    }
    return isEnd;
}

BOOL BattleRecorderNet_GetUploadVideoNumber(BattleRecorderNet *net, u64 *number) {
    BOOL isEnd = net->uploadVideoEnd;

    if (isEnd) {
        *number = GdsWrapperResponse_GetBattleVideoNumber(&net->gdsrap);
    }
    return isEnd;
}

BOOL BattleRecorderNet_GetDownloadVideo(BattleRecorderNet *net, BattleRecVideo **video, u32 *value) {
    BOOL isEnd = net->downloadVideoEnd;

    if (isEnd) {
        *value = GdsWrapperResponse_GetBattleVideo(&net->gdsrap, video);
    }
    return isEnd;
}

BOOL BattleRecorderNet_GetDownloadVideoListA(BattleRecorderNet *net, void *list, int listMax, int *num) {
    BOOL isEnd = net->downloadVideoListEnd;

    if (isEnd) {
        *num = GdsWrapperResponse_GetBattleVideoList(&net->gdsrap, list, listMax);
    }
    return *num != 0 && isEnd;
}

BOOL BattleRecorderNet_GetDownloadVideoListB(BattleRecorderNet *net, void *list, int listMax, int *num) {
    BOOL isEnd = net->downloadVideoListEnd;

    if (isEnd) {
        *num = GdsWrapperResponse_GetBattleVideoList(&net->gdsrap, list, listMax);
    }
    return *num != 0 && isEnd;
}

BOOL BattleRecorderNet_GetDownloadVideoListC(BattleRecorderNet *net, void *list, int listMax, int *num) {
    BOOL isEnd = net->downloadVideoListEnd;

    if (isEnd) {
        *num = GdsWrapperResponse_GetBattleVideoList(&net->gdsrap, list, listMax);
    }
    return *num != 0 && isEnd;
}

BOOL BattleRecorderNet_GetResultMessage(BattleRecorderNet *net, u32 *messageID) {
    GdsWrapperResult *result;
    BOOL ret;

    if (GdsWrapper_GetResult(&net->gdsrap, &result)) {
        ret = BATTLE_RECORDER_NET_RESULT_DEFAULT_ERROR;
        if (result->type == GDS_WRAPPER_RESULT_TYPE_LIB_ERROR) {
            if (result->detail != 0) {
                if (messageID != NULL) {
                    *messageID = result->detail + 0x11b;
                }
                ret = BATTLE_RECORDER_NET_RESULT_DEFAULT_ERROR;
            }
        } else if (result->type == GDS_WRAPPER_RESULT_TYPE_ABORTED) {
            if (result->detail == POKE_NET_GDS_STATUS_ABORTED) {
                if (messageID != NULL) {
                    *messageID = result->detail + 0x12a;
                }
                ret = BATTLE_RECORDER_NET_RESULT_DEFAULT_ERROR;
            } else {
                ret = BATTLE_RECORDER_NET_RESULT_DEFAULT_ERROR;
            }
        } else if (result->type == GDS_WRAPPER_RESULT_TYPE_SERVER_ERROR) {
            switch (result->code) {
            case POKE_NET_GDS_REQCODE_MUSICALSHOT_REGIST:
                if (result->detail != 0) {
                    if (messageID != NULL) {
                        *messageID = result->detail + 0xe6;
                    }
                    ret = BATTLE_RECORDER_NET_RESULT_REQUEST_ERROR;
                }
                break;
            case POKE_NET_GDS_REQCODE_MUSICALSHOT_GET:
                if (result->detail != 0) {
                    if (messageID != NULL) {
                        *messageID = result->detail + 0xed;
                    }
                    ret = BATTLE_RECORDER_NET_RESULT_REQUEST_ERROR;
                }
                break;
            case POKE_NET_GDS_REQCODE_BATTLEDATA_REGIST:
                if (result->detail != 0) {
                    switch (result->detail) {
                    case GDS_WRAPPER_HTTP_ERROR_BAD_REQUEST:
                        GFL_SoundStop();
                        GFL_NetErrorRecordWifi(0x41);
                        ret = BATTLE_RECORDER_NET_RESULT_FATAL_ERROR;
                        break;
                    case GDS_WRAPPER_HTTP_ERROR_UNAUTHORIZED:
                        GFL_SoundStop();
                        GFL_NetErrorRecordWifi(0x42);
                        ret = BATTLE_RECORDER_NET_RESULT_FATAL_ERROR;
                        break;
                    case GDS_WRAPPER_HTTP_ERROR_TIMEOUT:
                        GFL_SoundStop();
                        GFL_NetErrorRecordWifi(0x44);
                        ret = BATTLE_RECORDER_NET_RESULT_FATAL_ERROR;
                        break;
                    case GDS_WRAPPER_HTTP_ERROR_OTHER:
                        GFL_SoundStop();
                        GFL_NetErrorRecordWifi(0x43);
                        ret = BATTLE_RECORDER_NET_RESULT_FATAL_ERROR;
                        break;
                    default:
                        if (messageID != NULL) {
                            *messageID = result->detail + 0x105;
                        }
                        ret = BATTLE_RECORDER_NET_RESULT_REQUEST_ERROR;
                        break;
                    }
                }
                break;
            case POKE_NET_GDS_REQCODE_BATTLEDATA_SEARCH:
                if (result->detail != 0) {
                    if (messageID != NULL) {
                        *messageID = result->detail + 0x10d;
                    }
                    ret = BATTLE_RECORDER_NET_RESULT_REQUEST_ERROR;
                }
                break;
            case POKE_NET_GDS_REQCODE_BATTLEDATA_GET:
                if (result->detail != 0) {
                    if (messageID != NULL) {
                        *messageID = result->detail + 0x112;
                    }
                    ret = BATTLE_RECORDER_NET_RESULT_DEFAULT_ERROR;
                }
                break;
            case POKE_NET_GDS_REQCODE_BATTLEDATA_FAVORITE:
                ret = BATTLE_RECORDER_NET_RESULT_NONE;
                break;
            }
        }

        GdsWrapper_ClearResult(&net->gdsrap);
        if (ret == BATTLE_RECORDER_NET_RESULT_FATAL_ERROR) {
            net->isFailed = TRUE;
        }
        return ret;
    }
    return BATTLE_RECORDER_NET_RESULT_NONE;
}

u32 BattleRecorderNet_CheckError(BattleRecorderNet *net) {
    BOOL ret;

    if (net == NULL) {
        return BATTLE_RECORDER_NET_ERROR_NONE;
    }

    // TRUE is also BATTLE_RECORDER_NET_ERROR_DISCONNECTED
    ret = TRUE;
    switch (DWCWrapperCommon_CheckError(TRUE, FALSE)) {
    case DWC_WRAPPER_RESULT_DISCONNECTED:
        GFL_SoundStop();
        return ret;
    case DWC_WRAPPER_RESULT_FAILED:
        GFL_SoundStop();
        net->isFailed = ret;
        return BATTLE_RECORDER_NET_ERROR_FAILED;
    case DWC_WRAPPER_RESULT_NET_ERROR:
        GFL_SoundStop();
        GFL_NetErrorShowFatal();
        break;
    }
    return BATTLE_RECORDER_NET_ERROR_NONE;
}

BOOL BattleRecorderNet_IsFailed(BattleRecorderNet *net) {
    return net->isFailed;
}

static void BattleRecorderNet_SequenceIdle(BattleRecorderNetSequence *sequenceWork, u32 *sequence,
                                           BattleRecorderNet *net) {
}

static void BattleRecorderNet_SequenceWaitEnd(BattleRecorderNetSequence *sequenceWork, u32 *sequence,
                                              BattleRecorderNet *net) {
    if (GdsWrapper_IsIdle(&net->gdsrap)) {
        BattleRecorderNetSequence_SetNext(sequenceWork, BattleRecorderNet_SequenceIdle);
    }
}

static void BattleRecorderNet_SequenceUploadMusicalShot(BattleRecorderNetSequence *sequenceWork, u32 *sequence,
                                                        BattleRecorderNet *net) {
    BOOL ret = GdsWrapper_SendMusicalShotUpload(&net->gdsrap, net->profile, net->param.data);

    GFL_ASSERT(ret);
    BattleRecorderNetSequence_SetNext(sequenceWork, BattleRecorderNet_SequenceWaitEnd);
}

static void BattleRecorderNet_SequenceDownloadMusicalShot(BattleRecorderNetSequence *sequenceWork, u32 *sequence,
                                                          BattleRecorderNet *net) {
    BOOL ret = GdsWrapper_SendMusicalShotDownload(&net->gdsrap, net->param.species);

    GFL_ASSERT(ret);
    BattleRecorderNetSequence_SetNext(sequenceWork, BattleRecorderNet_SequenceWaitEnd);
}

static void BattleRecorderNet_SequenceUploadVideo(BattleRecorderNetSequence *sequenceWork, u32 *sequence,
                                                  BattleRecorderNet *net) {
    BOOL ret = GdsWrapper_SendBattleVideoUpload(&net->gdsrap, net->profile);

    GFL_ASSERT(ret);
    BattleRecorderNetSequence_SetNext(sequenceWork, BattleRecorderNet_SequenceWaitEnd);
}

static void BattleRecorderNet_SequenceDownloadVideo(BattleRecorderNetSequence *sequenceWork, u32 *sequence,
                                                    BattleRecorderNet *net) {
    BOOL ret = GdsWrapper_SendBattleVideoDownload(&net->gdsrap, net->param.dataNumber);

    GFL_ASSERT(ret);
    BattleRecorderNetSequence_SetNext(sequenceWork, BattleRecorderNet_SequenceWaitEnd);
}

static void BattleRecorderNet_SequenceSearchVideo(BattleRecorderNetSequence *sequenceWork, u32 *sequence,
                                                  BattleRecorderNet *net) {
    BOOL ret = GdsWrapper_SendBattleVideoSearch(&net->gdsrap, net->param.searchSpecies, net->param.searchMode,
                                                net->param.country, net->param.area);

    GFL_ASSERT(ret);
    BattleRecorderNetSequence_SetNext(sequenceWork, BattleRecorderNet_SequenceWaitEnd);
}

static void BattleRecorderNet_SequenceDownloadVideoList1(BattleRecorderNetSequence *sequenceWork, u32 *sequence,
                                                         BattleRecorderNet *net) {
    BOOL ret = GdsWrapper_SendBattleVideoList1(&net->gdsrap);

    GFL_ASSERT(ret);
    BattleRecorderNetSequence_SetNext(sequenceWork, BattleRecorderNet_SequenceWaitEnd);
}

static void BattleRecorderNet_SequenceDownloadVideoList3(BattleRecorderNetSequence *sequenceWork, u32 *sequence,
                                                         BattleRecorderNet *net) {
    BOOL ret = GdsWrapper_SendBattleVideoList3(&net->gdsrap);

    GFL_ASSERT(ret);
    BattleRecorderNetSequence_SetNext(sequenceWork, BattleRecorderNet_SequenceWaitEnd);
}

static void BattleRecorderNet_SequenceDownloadVideoList2(BattleRecorderNetSequence *sequenceWork, u32 *sequence,
                                                         BattleRecorderNet *net) {
    BOOL ret = GdsWrapper_SendBattleVideoList2(&net->gdsrap);

    GFL_ASSERT(ret);
    BattleRecorderNetSequence_SetNext(sequenceWork, BattleRecorderNet_SequenceWaitEnd);
}

static void BattleRecorderNet_SequenceFavoriteVideo(BattleRecorderNetSequence *sequenceWork, u32 *sequence,
                                                    BattleRecorderNet *net) {
    BOOL ret = GdsWrapper_SendBattleVideoFavorite(&net->gdsrap, net->param.dataNumber);

    GFL_ASSERT(ret);
    BattleRecorderNetSequence_SetNext(sequenceWork, BattleRecorderNet_SequenceWaitEnd);
}

static void BattleRecorderNet_OnUploadMusicalShotEnd(void *data, const GdsWrapperResult *result) {
    BattleRecorderNet *net = data;

    net->uploadMusicalShotEnd = TRUE;
}

static void BattleRecorderNet_OnDownloadMusicalShotEnd(void *data, const GdsWrapperResult *result) {
    BattleRecorderNet *net = data;

    net->downloadMusicalShotEnd = TRUE;
}

static void BattleRecorderNet_OnUploadVideoEnd(void *data, const GdsWrapperResult *result) {
    BattleRecorderNet *net = data;

    net->uploadVideoEnd = TRUE;
}

static void BattleRecorderNet_OnDownloadVideoListEnd(void *data, const GdsWrapperResult *result) {
    BattleRecorderNet *net = data;

    net->downloadVideoListEnd = TRUE;
}

static void BattleRecorderNet_OnDownloadVideoEnd(void *data, const GdsWrapperResult *result) {
    BattleRecorderNet *net = data;

    net->downloadVideoEnd = TRUE;
}

static void BattleRecorderNet_OnFavoriteVideoEnd(void *data, const GdsWrapperResult *result) {
    BattleRecorderNet *net = data;

    net->favoriteVideoEnd = TRUE;
}

static BattleRecorderNetSequence *
BattleRecorderNetSequence_Init(BattleRecorderNet *net, BattleRecorderNetSequenceFunction func, HeapID heapId) {
    BattleRecorderNetSequence *work =
        GFL_HeapAllocate(heapId, sizeof(BattleRecorderNetSequence), FALSE, "br_net.c", 1103);

    MI_CpuFill8(work, 0, sizeof(BattleRecorderNetSequence));
    work->net = net;
    BattleRecorderNetSequence_SetNext(work, func);
    return work;
}

static void BattleRecorderNetSequence_Exit(BattleRecorderNetSequence *work) {
    GFL_HeapFree(work);
}

static void BattleRecorderNetSequence_Main(BattleRecorderNetSequence *work) {
    if (work->func != NULL) {
        work->func(work, &work->seq, work->net);
    }
}

static void BattleRecorderNetSequence_SetNext(BattleRecorderNetSequence *work, BattleRecorderNetSequenceFunction func) {
    work->func = func;
    work->seq = 0;
}

static BOOL BattleRecorderNetSequence_IsComp(const BattleRecorderNetSequence *work,
                                             BattleRecorderNetSequenceFunction func) {
    return work->func == func;
}

static u32 BattleRecorderNet_EventFunction(void *data, int code, int errorType, int error) {
    BattleRecorderNet *net = data;

    if (GameData_CheckEventsPaused(net->gameData)) {
        return TRUE;
    }

    GdsWrapper_OnNetEvent(&net->gdsrap, code, errorType, error);
    if (errorType == DWC_ETYPE_SHUTDOWN_FM || errorType == DWC_ETYPE_DISCONNECT) {
        if (net->isOpen) {
            GdsWrapper_Exit(&net->gdsrap);
            net->isOpen = FALSE;
        }
        DWCWrapper_SetEventFunc(NULL, NULL);
    }
    return FALSE;
}
