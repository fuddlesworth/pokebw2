// The ROM names this file gsync_download.c.
// Game Sync's download of a file from the Dream World's server, through NitroDWC's download library, with a timeout.
// The name is the ROM's string, from GFL_HeapAllocate's calls, and the work's name, _pDLWork, from an assert.
// Function names are ours.

#include "types.h"
#include "dwc/nd.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "nitro/os.h"
#include "wifi/device/device_dwc_wrapper.h"
#include "wifi/game_sync/game_sync_download.h"

// How long a call may take, in frames
#define GAME_SYNC_DOWNLOAD_TIMEOUT 3600
// The buffer's room beyond the file's size
#define GAME_SYNC_DOWNLOAD_BUFFER_EXTRA 0x40

struct GameSyncDownload {
    DWCNdFileInfo file;
    // Set by the download library's callback once a call ends, with its error
    BOOL done;
    u32 error;
    void *buffer;
    u32 bufferSize;
    u32 unkC0;
    BOOL cleanedUp;
    BOOL cancelled;
    // Counts the frames of the call since it started, while it is not 0
    int timer;
    BOOL timedOut;
};

static void GameSyncDownload_OnNdEvent(DWCNdCallbackReason reason, DWCNdError error, int serverError);
static u32 GameSyncDownload_OnDwcError(void *work, int code, int errorType, int error);
static BOOL GameSyncDownload_UpdateTimer(GameSyncDownload *dl);

static GameSyncDownload *_pDLWork;

static void GameSyncDownload_OnNdEvent(DWCNdCallbackReason reason, DWCNdError error, int serverError) {
    u32 result = error;

    switch (error) {
    case DWC_ND_ERROR_NONE:
        break;
    case DWC_ND_ERROR_HTTP:
        result = error;
        break;
    case DWC_ND_ERROR_CANCELED:
        _pDLWork->cancelled = TRUE;
        break;
    case DWC_ND_ERROR_FATAL:
        GFL_NetErrorShowFatal();
        break;
    }
    _pDLWork->done = TRUE;
    _pDLWork->error = result;
}

GameSyncDownload *GameSyncDownload_Create(HeapID heapId, u32 size) {
    GameSyncDownload *dl = GFL_HeapAllocate(heapId, sizeof(GameSyncDownload), TRUE, "gsync_download.c", 136);

    GFL_ASSERT(!_pDLWork);
    _pDLWork = dl;
    dl->buffer = GFL_HeapAllocate(heapId, size + GAME_SYNC_DOWNLOAD_BUFFER_EXTRA, FALSE, "gsync_download.c", 140);
    dl->bufferSize = size;
    return dl;
}

void GameSyncDownload_Free(GameSyncDownload *dl) {
    if (_pDLWork != NULL) {
        DWCWrapper_SetEventFunc(NULL, NULL);
        GFL_HeapFree(dl->buffer);
        GFL_HeapFree(dl);
        _pDLWork = NULL;
    }
}

void *GameSyncDownload_GetBuffer(GameSyncDownload *dl) {
    return dl->buffer;
}

static u32 GameSyncDownload_OnDwcError(void *work, int code, int errorType, int error) {
    GameSyncDownload *dl = work;

    if (!dl->cleanedUp && DWC_NdCleanupAsync()) {
        dl->cleanedUp = TRUE;
    }
    if (!dl->done) {
        return TRUE;
    }
    return FALSE;
}

BOOL GameSyncDownload_Init(GameSyncDownload *dl) {
    dl->done = FALSE;
    if (!DWC_NdInitAsync(GameSyncDownload_OnNdEvent, "IRAO", "WX9x7Zh6J3aBC4zQ")) {
        return FALSE;
    }
    DWCWrapper_SetEventFunc(GameSyncDownload_OnDwcError, dl);
    return TRUE;
}

BOOL GameSyncDownload_IsSucceeded(GameSyncDownload *dl) {
    if (_pDLWork->done && dl->error == DWC_ND_ERROR_NONE) {
        return TRUE;
    }
    return FALSE;
}

BOOL GameSyncDownload_IsFailed(GameSyncDownload *dl) {
    if (dl->timedOut && dl->cancelled) {
        return TRUE;
    }
    if (_pDLWork->done && dl->error != DWC_ND_ERROR_NONE) {
        return TRUE;
    }
    return FALSE;
}

BOOL GameSyncDownload_SetAttribute(GameSyncDownload *dl, const char *attr1, int attr2) {
    BOOL result = FALSE;
    char buf[20];

    dl->done = FALSE;
    STD_TSNPrintf(buf, sizeof(buf), "%d", attr2);
    if (DWC_NdSetAttr(attr1, buf, "")) {
        result = TRUE;
    }
    return result;
}

void GameSyncDownload_ResetTimer(GameSyncDownload *dl) {
    dl->timer = 0;
    dl->timedOut = FALSE;
}

// Counts a frame of the call, and cancels it once it takes too long. Returns whether it goes on
static BOOL GameSyncDownload_UpdateTimer(GameSyncDownload *dl) {
    if (dl->timedOut) {
        return FALSE;
    }
    if (dl->timer != 0) {
        dl->timer++;
        if (dl->timer > GAME_SYNC_DOWNLOAD_TIMEOUT) {
            dl->timedOut = TRUE;
            if (!DWC_NdCancelAsync()) {
                dl->cancelled = TRUE;
            }
            return FALSE;
        }
    }
    return TRUE;
}

BOOL GameSyncDownload_GetFileList(GameSyncDownload *dl) {
    BOOL result = TRUE;

    dl->done = FALSE;
    dl->timer = 1;
    dl->timedOut = FALSE;
    if (!DWC_NdGetFileListAsync(&dl->file, 0, 1)) {
        result = FALSE;
    }
    return result;
}

BOOL GameSyncDownload_GetFile(GameSyncDownload *dl) {
    BOOL result = TRUE;

    dl->done = FALSE;
    dl->timer = 1;
    dl->timedOut = FALSE;
    if (!DWC_NdGetFileAsync(&dl->file, dl->buffer, dl->bufferSize + GAME_SYNC_DOWNLOAD_BUFFER_EXTRA)) {
        result = FALSE;
    }
    return result;
}

BOOL GameSyncDownload_Cleanup(GameSyncDownload *dl) {
    if (!dl->cleanedUp) {
        dl->done = FALSE;
        if (!DWC_NdCleanupAsync()) {
            return FALSE;
        }
    }
    return TRUE;
}

void GameSyncDownload_Main(GameSyncDownload *dl) {
    if (GameSyncDownload_UpdateTimer(dl)) {
        NdReportResults();
    }
}

u32 GameSyncDownload_GetFileSize(GameSyncDownload *dl) {
    return dl->file.size;
}
