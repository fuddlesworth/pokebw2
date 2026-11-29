// The ROM names this file snd_strm.c.
#include "types.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "nnsys/snd.h"
#include "system/sound/sound_system.h"

// A stream of music, which the title screen plays. The name is the ROM's string.

#define SND_STREAM_THREAD_PRIORITY 15
#define SND_STREAM_PLAYER 0

typedef struct {
    NNSSndStrmHandle handle;
    // Whether stream has been prepared, and only has to start
    BOOL prepared;
    u32 stream;
} SoundStream;

static void GFL_SoundStreamReset(void);

static SoundStream *sSoundStream;

void GFL_SoundStreamInit(HeapID heapId) {
    sSoundStream = GFL_HeapAllocate(heapId, sizeof(SoundStream), FALSE, "snd_strm.c", 65);
    MI_CpuFill8(sSoundStream, 0, sizeof(SoundStream));
    NNS_SndArcStrmInit(SND_STREAM_THREAD_PRIORITY, GFL_SoundGetHeap());
    NNS_SndStrmHandleInit(&sSoundStream->handle);
    NNS_SndArcStrmAllocChannel(SND_STREAM_PLAYER);
}

void GFL_SoundStreamFree(void) {
    if (sSoundStream != NULL) {
        NNS_SndArcStrmFreeChannel(SND_STREAM_PLAYER);
        if (sSoundStream->handle.player == NULL) {
            NNS_SndStrmHandleRelease(&sSoundStream->handle);
        }
        GFL_HeapFree(sSoundStream);
        sSoundStream = NULL;
    }
}

void GFL_SoundStreamUpdate(void) {
}

BOOL GFL_SoundStreamCheckInit(void) {
    return sSoundStream != NULL;
}

void GFL_SoundStreamPlay(u32 stream) {
    if (sSoundStream->prepared && sSoundStream->stream == stream) {
        NNS_SndArcStrmStartPrepared(&sSoundStream->handle);
        return;
    }
    GFL_SoundStreamReset();
    NNS_SndArcStrmStart(&sSoundStream->handle, stream, 0);
    sSoundStream->prepared = FALSE;
    sSoundStream->stream = stream;
}

void GFL_SoundStreamStop(void) {
    NNS_SndArcStrmStop(&sSoundStream->handle, 0);
}

BOOL GFL_SoundStreamIsPlaying(void) {
    if (NNS_SndArcStrmGetCurrentPlayingPos(&sSoundStream->handle) != 0) {
        return TRUE;
    }
    return FALSE;
}

void GFL_SoundStreamFadeStop(u32 frames) {
    NNS_SndArcStrmStop(&sSoundStream->handle, frames);
}

static void GFL_SoundStreamReset(void) {
    if (sSoundStream->handle.player == NULL) {
        NNS_SndStrmHandleRelease(&sSoundStream->handle);
        NNS_SndStrmHandleInit(&sSoundStream->handle);
    }
}
