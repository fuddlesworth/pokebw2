// nhttp_rap.c: Game Freak's wrapper of HTTP requests to the game's servers. The name is the ROM's own; the
// functions' names are ours

#include "types.h"
#include "constants/language.h"
#include "constants/version.h"
#include "dwc/nhttp.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_state.h"
#include "nitro/os.h"
#include "wifi/device/device_dwc_wrapper_common.h"
#include "wifi/device/device_nhttp_wrapper.h"

#define NHTTP_RAP_URL_SIZE 0x190
#define NHTTP_RAP_BODY_SIZE 0x400

typedef struct NHttpRapLogin {
    u8 unk_00[0x45];
    char token[0x174 - 0x45];
} NHttpRapLogin;

struct NHttpRap {
    u8 *data;
    u32 size;
    NHttpRapLogin *login;
    int connection;
    u8 body[NHTTP_RAP_BODY_SIZE];
    char url[NHTTP_RAP_URL_SIZE];
    u32 unk_5A0;
    s32 profileId;
    void *answer;
    u32 answerSize;
};

typedef struct NHttpRapRequest {
    const char *url;
    u32 method;
} NHttpRapRequest;

static void *NHttpRap_Alloc(u32 size, int align);
static void NHttpRap_Free(void *ptr);
static int NHttpRap_RequestCallback(int request, int event, void *arg);
static BOOL NHttpRap_CreateRequest(u32 index, NHttpRap *wrapper);
static void NHttpRap_BuildUrl(NHttpRap *wrapper, u32 index);
static void NHttpRap_WriteHeader(NHttpRap *wrapper, int type);

static void *sRootCertificates[1] = { &DWCi_RootCertNintendoClass2 };

// The request URL formats.
static const char sUrlValidate[52] = "https://pkvldtprod.nintendo.co.jp/pokemon/validate";
static const char sUrlAccountCreateData[68] = "https://en-ds.pokemon-gl.com/dsio/gw?p=account.createdata&tok=%s";
static const char sUrlSavedataGetBw[100] =
    "https://en-ds.pokemon-gl.com/dsio/gw?p=savedata.getbw&gsid=%u&rom=%u&langcode=%u&dreamw=%u&tok=%s";
static const char sUrlSavedataUpload[100] =
    "https://en-ds.pokemon-gl.com/dsio/gw?p=savedata.upload&gsid=%u&rom=%u&langcode=%u&dreamw=%u&tok=%s";
static const char sUrlSavedataDownload[104] =
    "https://en-ds.pokemon-gl.com/dsio/gw?p=savedata.download&gsid=%u&rom=%u&langcode=%u&dreamw=%u&tok=%s";
static const char sUrlAccountPlaystatus[104] =
    "https://en-ds.pokemon-gl.com/dsio/gw?p=account.playstatus&gsid=%u&rom=%u&langcode=%u&dreamw=%u&tok=%s";
static const char sUrlWorldbattleUpload[104] =
    "https://en-ds.pokemon-gl.com/dsio/gw?p=worldbattle.upload&gsid=%u&rom=%u&langcode=%u&dreamw=%u&tok=%s";
static const char sUrlSleepilyBitlist[104] =
    "https://en-ds.pokemon-gl.com/dsio/gw?p=sleepily.bitlist&gsid=%u&rom=%u&langcode=%u&dreamw=%u&tok=%s";
static const char sUrlWorldbattleDownload[108] =
    "https://en-ds.pokemon-gl.com/dsio/gw?p=worldbattle.download&gsid=%u&rom=%u&langcode=%u&dreamw=%u&tok=%s";
static const char sUrlAccountCreateUpload[108] =
    "https://en-ds.pokemon-gl.com/dsio/gw?p=account.create.upload&gsid=%u&rom=%u&langcode=%u&dreamw=%u&tok=%s";
static const char sUrlSavedataDownloadFinish[112] =
    "https://en-ds.pokemon-gl.com/dsio/gw?p=savedata.download.finish&gsid=%u&rom=%u&langcode=%u&dreamw=%u&tok=%s";
static NHttpRapRequest sRequests[NHTTP_RAP_REQUEST_COUNT] = {
    { sUrlAccountPlaystatus, 0 },   { sUrlSleepilyBitlist, 0 },   { sUrlSavedataDownload, 0 },
    { sUrlSavedataUpload, 1 },      { sUrlAccountCreateData, 1 }, { sUrlWorldbattleDownload, 0 },
    { sUrlWorldbattleUpload, 1 },   { sUrlValidate, 1 },          { sUrlSavedataDownloadFinish, 1 },
    { sUrlAccountCreateUpload, 1 }, { sUrlSavedataGetBw, 0 },
};
static NHttpRap *sNHttpRap;

static void *NHttpRap_Alloc(u32 size, int align) {
    return DWCWrapperCommon_Alloc(0xd, size, align);
}

static void NHttpRap_Free(void *ptr) {
    DWCWrapperCommon_Free(0xd, ptr, 0);
}

static int NHttpRap_RequestCallback(int request, int event, void *arg) {
    NHttpBufferEvent *buffer = arg;

    switch (event) {
    case NHTTP_EVENT_POST:
        break;
    case NHTTP_EVENT_BUFFER_FULL:
    case NHTTP_EVENT_AFTER_BUFFER_FULL:
        buffer->used = 0;
        break;
    }
    return 0;
}

static BOOL NHttpRap_CreateRequest(u32 index, NHttpRap *wrapper) {
    int handle;
    int result;

    handle = NHTTPCreateConnection(wrapper->url, sRequests[index].method, wrapper->answer, wrapper->answerSize,
                                   NHttpRap_RequestCallback, wrapper);
    GFL_ASSERT(handle);
    if (handle == 0) {
        return FALSE;
    }
    wrapper->connection = handle;
    result = NHTTPSetRootCA(handle, sRootCertificates, 1);
    if (result < 0) {
        GFL_ASSERT_MESSAGE(0, " NHTTP_SetRootCA(%d)\n", result);
        return FALSE;
    }
    if (NHTTPAddHeaderField(handle, "Accept", "*/*") != 0) {
        GFL_ASSERT(0);
        return FALSE;
    }
    if (NHTTPAddHeaderField(handle, "User-Agent", "Nintendo-DS") != 0) {
        GFL_ASSERT(0);
        return FALSE;
    }
    if (NHTTPSetBasicAuthorization(handle, "pokemon", "2Phfv9MY") != 0) {
        GFL_ASSERT(0);
        return FALSE;
    }
    return TRUE;
}

static void NHttpRap_BuildUrl(NHttpRap *wrapper, u32 index) {
    MI_CpuFill8(wrapper->url, 0, 4);
    if (index == NHTTP_RAP_REQUEST_ACCOUNT_CREATE_DATA) {
        STD_TSNPrintf(wrapper->url, NHTTP_RAP_URL_SIZE, sRequests[index].url, wrapper->login->token);
    } else {
        STD_TSNPrintf(wrapper->url, NHTTP_RAP_URL_SIZE, sRequests[index].url, wrapper->profileId, GAME_VERSION,
                      GAME_LANGUAGE, 1, wrapper->login->token);
    }
}

BOOL NHttpRap_SendRequest(u32 index, NHttpRap *wrapper) {
    if (NHTTPStartup(NHttpRap_Alloc, NHttpRap_Free, 12) != 0) {
        GFL_ASSERT(0);
        return FALSE;
    }
    if (wrapper == NULL) {
        return FALSE;
    }
    NHttpRap_BuildUrl(wrapper, index);
    return NHttpRap_CreateRequest(index, wrapper);
}

BOOL NHttpRap_SendRequestWithId(u32 index, u32 id, NHttpRap *wrapper) {
    if (NHTTPStartup(NHttpRap_Alloc, NHttpRap_Free, 12) != 0) {
        GFL_ASSERT(0);
        return FALSE;
    }
    if (wrapper == NULL) {
        return FALSE;
    }
    if (index == NHTTP_RAP_REQUEST_SAVEDATA_GET_BW) {
        MI_CpuFill8(wrapper->url, 0, 4);
        STD_TSNPrintf(wrapper->url, NHTTP_RAP_URL_SIZE, sRequests[NHTTP_RAP_REQUEST_SAVEDATA_GET_BW].url, id,
                      GAME_VERSION, GAME_LANGUAGE, 1, wrapper->login->token);
    } else {
        NHttpRap_BuildUrl(wrapper, index);
    }
    return NHttpRap_CreateRequest(index, wrapper);
}

int NHttpRap_GetConnection(NHttpRap *wrapper) {
    if (wrapper != NULL) {
        return wrapper->connection;
    }
    return 0;
}

int NHttpRap_StartRequest(NHttpRap *wrapper) {
    int error;

    if (wrapper != NULL) {
        error = NHTTPStartConnection(wrapper->connection);
        if (error != 0) {
            NetState_RecordError(error, 2, error, 0x3f6);
            return error;
        }
        return 0;
    }
    return 1;
}

void NHttpRap_EndRequest(NHttpRap *wrapper) {
    if (wrapper != NULL && wrapper->connection != 0) {
        NHTTPDestroyConnection(wrapper->connection);
        wrapper->connection = 0;
        NHTTPCleanup();
    }
}

int NHttpRap_Poll(NHttpRap *wrapper) {
    int state;
    int received;
    int size;
    char *header;
    int error;

    if (wrapper == NULL) {
        return -1;
    }
    if (wrapper->connection == 0) {
        return 0;
    }
    state = NHTTPGetConnectionError(wrapper->connection);
    if (state == NHTTP_STATUS_RUNNING) {
        NHTTPGetProgress(wrapper->connection, &received, &size);
    } else {
        error = NHTTPGetConnectionError(wrapper->connection);
        if (error == 0) {
            NHTTPGetHeaderAll(wrapper->connection, &header);
        } else {
            NetState_RecordError(error, 2, error, 0x3f6);
        }
        NHttpRap_EndRequest(wrapper);
        return state;
    }
    return state;
}

void *NHttpRap_GetAnswer(NHttpRap *wrapper) {
    if (wrapper == NULL) {
        return NULL;
    }
    return wrapper->answer;
}

NHttpRap *NHttpRap_Create(HeapID heapId, s32 profileId, void *loginBuffer) {
    NHttpRap *wrapper = GFL_HeapAllocate(heapId, sizeof(NHttpRap), TRUE, "nhttp_rap.c", 0x1cb);

    sNHttpRap = wrapper;
    wrapper->profileId = profileId;
    wrapper->login = loginBuffer;
    NHttpRap_ResetAnswerBuffer(wrapper);
    return wrapper;
}

void NHttpRap_Destroy(NHttpRap *wrapper) {
    if (wrapper != NULL) {
        NHttpRap_FreePostData(wrapper);
        GFL_HeapFree(wrapper);
    }
}

static void NHttpRap_WriteHeader(NHttpRap *wrapper, int type) {
    int i;
    char ch;

    type &= 0xffff;
    if (wrapper != NULL) {
        wrapper->size = 0;
        i = wrapper->size;
        for (; (ch = wrapper->login->token[i]) != '\0'; i = wrapper->size) {
            wrapper->data[i] = ch;
            wrapper->size++;
        }
        wrapper->size++;
        wrapper->data[i] = '\0';
        wrapper->data[wrapper->size++] = type >> 8;
        wrapper->data[wrapper->size++] = type;
    }
}

void NHttpRap_BeginPost(NHttpRap *wrapper, HeapID heapId, u32 size, int type) {
    if (wrapper != NULL) {
        wrapper->data = allocConfigDSSoftwareFeature(heapId, size + 0x130, "nhttp_rap.c", 0x219);
        MI_CpuFill8(wrapper->data, 0, size + 0x130);
        NHttpRap_WriteHeader(wrapper, type);
    }
}

void NHttpRap_AddPostData(NHttpRap *wrapper, const void *data, u32 size) {
    if (wrapper != NULL) {
        MI_CpuCopy8(data, wrapper->data + wrapper->size, size);
        wrapper->size += size;
    }
}

BOOL NHttpRap_SendValidate(NHttpRap *wrapper) {
    static const u32 sValidateRequest = NHTTP_RAP_REQUEST_VALIDATE;
    int request;
    int result;

    if (wrapper == NULL) {
        return FALSE;
    }
    if (NHTTPStartup(NHttpRap_Alloc, NHttpRap_Free, 12) != 0) {
        GFL_ASSERT(0);
        return FALSE;
    }
    MI_CpuFill8(wrapper->url, 0, 4);
    STD_CopyString(wrapper->url, sRequests[sValidateRequest].url);
    request = NHTTPCreateConnection(sRequests[sValidateRequest].url, sRequests[sValidateRequest].method,
                                    wrapper->answer, wrapper->answerSize, NHttpRap_RequestCallback, NULL);
    if (request == 0) {
        int error = NHTTPGetError();

        GFL_ASSERT_MESSAGE(request != 0, "Connection\x82\xaaNULL!, error=%d\n", error);
        return FALSE;
    }
    wrapper->connection = request;
    result = NHTTPSetRootCA(request, sRootCertificates, 1);
    if (result < 0) {
        GFL_ASSERT_MESSAGE(0, " NHTTP_SetRootCA(%d)\n", result);
        return FALSE;
    }
    NHTTPSetPostDataRaw(request, wrapper->data, wrapper->size);
    return TRUE;
}

void NHttpRap_FreePostData(NHttpRap *wrapper) {
    if (wrapper != NULL) {
        if (wrapper->data != NULL) {
            GFL_NetFreeAligned32(wrapper->data);
        }
        wrapper->data = NULL;
        wrapper->size = 0;
    }
    sNHttpRap = NULL;
}

int NHttpRap_GetStatus(NHttpRap *wrapper) {
    if (wrapper != NULL) {
        return NHTTPGetResultCode(wrapper->connection);
    }
    return 0;
}

void NHttpRap_SetAnswerBuffer(NHttpRap *wrapper, void *buffer, u32 size) {
    wrapper->answer = buffer;
    wrapper->answerSize = size;
}

void NHttpRap_ResetAnswerBuffer(NHttpRap *wrapper) {
    wrapper->answer = wrapper->body;
    wrapper->answerSize = NHTTP_RAP_BODY_SIZE;
}

u8 NHttpRap_GetCheckStatus(const void *body) {
    return *(const u8 *)body;
}

u32 NHttpRap_GetCheckResult(const void *body, int index) {
    const u8 *result = (const u8 *)body + 1 + index * 4;

    return (result[0] << 24) | (result[1] << 16) | (result[2] << 8) | result[3];
}

void *NHttpRap_GetCheckSignature(void *body, int index) {
    return (u8 *)body + 1 + index * 4;
}
