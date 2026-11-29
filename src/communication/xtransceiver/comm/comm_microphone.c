// The ROM names this file ctvt_mic.c.
#include "communication/xtransceiver/comm/comm_microphone.h"
#include "types.h"
#include "communication/xtransceiver/xtransceiver_ima_adpcm.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_tcb.h"
#include "nitro/mic.h"
#include "nitro/os.h"
#include "nnsys/snd.h"
#include "twl/sndex.h"

// The Xtransceiver's microphone: the voice is recorded into a buffer, sent packed by ctvt_talk.c, and the other
// side's voice played back on a wave channel

// The recording buffer, a little over three seconds at 8180 Hz
#define XTRANSCEIVER_COMM_MICROPHONE_BUFFER_SIZE 0xc800
// The start of a recording that is left out, the click of the microphone starting
#define XTRANSCEIVER_COMM_MICROPHONE_SKIPPED_SIZE 0x800
#define XTRANSCEIVER_COMM_MICROPHONE_RATE 8180
#define XTRANSCEIVER_COMM_MICROPHONE_WAVE_CHANNEL 7
// The microphone is only used once this many frames have passed
#define XTRANSCEIVER_COMM_MICROPHONE_WARMUP_FRAMES 180

struct XtransceiverCommMicrophone {
    u32 recordedSize;
    void *buffer;
    BOOL recording;
    BOOL playing;
    u8 frames;
    u32 playFrames;
    u32 playSize;
    int playSpeed;
    NNSSndWaveOutHandle channel;
};

static void XtransceiverCommMicrophone_VBlank(void *data);
static void XtransceiverCommMicrophone_OnBufferFull(MICResult result, void *arg);
static void XtransceiverCommMicrophone_AllocChannel(XtransceiverCommMicrophone *work, HeapID heapId);
static void XtransceiverCommMicrophone_FreeChannel(XtransceiverCommMicrophone *work);

// The microphone filter's coefficients, an SNDEXIirFilterParam, and a sixth halfword that is not sent
static u16 sFilter[6] = { 0x7e46, 0x81ba, 0x7e46, 0x7e43, 0x836e, 0 };

static XtransceiverCommMicrophone *sXtransceiverCommMicrophone;

XtransceiverCommMicrophone *XtransceiverCommMicrophone_Create(HeapID heapId) {
    XtransceiverCommMicrophone *work =
        GFL_HeapAllocate(heapId, sizeof(XtransceiverCommMicrophone), TRUE, "ctvt_mic.c", 87);

    MIC_Init();
    PM_Init();
    PM_SetAmp(PM_AMP_ON);
    PM_SetAmpGainLevel(80);
    SNDEX_SetIirFilter(SNDEX_IIR_FILTER_ADC_1, (const SNDEXIirFilterParam *)sFilter);
    XtransceiverCommMicrophone_AllocChannel(work, heapId);
    work->buffer = allocConfigDSSoftwareFeature(heapId, XTRANSCEIVER_COMM_MICROPHONE_BUFFER_SIZE, "ctvt_mic.c", 134);
    work->recordedSize = 0;
    work->recording = FALSE;
    work->frames = 0;
    sXtransceiverCommMicrophone = work;
    GFL_VBlankSetCallback(XtransceiverCommMicrophone_VBlank, NULL);
    return work;
}

void XtransceiverCommMicrophone_Delete(XtransceiverCommMicrophone *work) {
    GFL_VBlankResetCallback();
    sXtransceiverCommMicrophone = NULL;
    XtransceiverCommMicrophone_StopRecording(work);
    XtransceiverCommMicrophone_FreeChannel(work);
    PM_SetAmp(PM_AMP_OFF);
    GFL_NetFreeAligned32(work->buffer);
    GFL_HeapFree(work);
}

void XtransceiverCommMicrophone_Update(XtransceiverCommMicrophone *work) {
    if (work->recording == TRUE) {
        void *last = MIC_GetLastSamplingAddress();

        if (last == NULL) {
            work->recordedSize = 0;
        } else {
            work->recordedSize = (u8 *)last - (u8 *)work->buffer + 4;
            if (work->recordedSize > XTRANSCEIVER_COMM_MICROPHONE_BUFFER_SIZE) {
                work->recordedSize = XTRANSCEIVER_COMM_MICROPHONE_BUFFER_SIZE;
            }
        }
    }
    if (work->playing == TRUE && !NNS_SndWaveOutIsPlaying(work->channel)) {
        work->playing = FALSE;
    }
    XtransceiverCommMicrophone_Debug(work);
}

void XtransceiverCommMicrophone_Draw(XtransceiverCommMicrophone *work) {
}

static void XtransceiverCommMicrophone_VBlank(void *data) {
    if (sXtransceiverCommMicrophone->playing == TRUE) {
        sXtransceiverCommMicrophone->playFrames++;
    }
    if (sXtransceiverCommMicrophone->frames < XTRANSCEIVER_COMM_MICROPHONE_WARMUP_FRAMES) {
        sXtransceiverCommMicrophone->frames++;
    }
}

BOOL XtransceiverCommMicrophone_StartRecording(XtransceiverCommMicrophone *work) {
    MICAutoParam param;

    param.type = MIC_SAMPLING_TYPE_SIGNED_12BIT;
    param.size = XTRANSCEIVER_COMM_MICROPHONE_BUFFER_SIZE;
    param.buffer = work->buffer;
    MIi_CpuClear32(0, param.buffer, param.size);
    if (param.size & 0x1f) {
        param.size &= ~0x1f;
    }
    param.full_callback = XtransceiverCommMicrophone_OnBufferFull;
    param.loop_enable = FALSE;
    param.rate = MIC_SAMPLING_RATE_8180;
    param.full_arg = work;
    if (MIC_StartLimitedSampling(&param) == MIC_RESULT_SUCCESS) {
        work->recording = TRUE;
        work->recordedSize = 0;
        return TRUE;
    }
    return FALSE;
}

static void XtransceiverCommMicrophone_OnBufferFull(MICResult result, void *arg) {
    XtransceiverCommMicrophone *work = arg;

    work->recording = FALSE;
    work->recordedSize = XTRANSCEIVER_COMM_MICROPHONE_BUFFER_SIZE;
}

BOOL XtransceiverCommMicrophone_StopRecording(XtransceiverCommMicrophone *work) {
    if (work->recording == FALSE) {
        return TRUE;
    }
    if (MIC_StopLimitedSampling() == MIC_RESULT_SUCCESS) {
        work->recordedSize = (u8 *)MIC_GetLastSamplingAddress() - (u8 *)work->buffer + 4;
        if (work->recordedSize > XTRANSCEIVER_COMM_MICROPHONE_BUFFER_SIZE) {
            work->recordedSize = XTRANSCEIVER_COMM_MICROPHONE_BUFFER_SIZE;
        }
        work->recording = FALSE;
        return TRUE;
    }
    return FALSE;
}

BOOL XtransceiverCommMicrophone_IsRecording(XtransceiverCommMicrophone *work) {
    return work->recording;
}

u32 XtransceiverCommMicrophone_GetRecordedSize(XtransceiverCommMicrophone *work) {
    if (work->recordedSize > XTRANSCEIVER_COMM_MICROPHONE_SKIPPED_SIZE) {
        return work->recordedSize - XTRANSCEIVER_COMM_MICROPHONE_SKIPPED_SIZE;
    }
    return 0;
}

void *XtransceiverCommMicrophone_GetBuffer(XtransceiverCommMicrophone *work) {
    return work->buffer;
}

u32 XtransceiverCommMicrophone_Encode(XtransceiverCommMicrophone *work, const s16 *src, u8 *dst, u32 size) {
    MI_CpuFill8(dst, 0, size);
    return Adpcm_Encode(src, size, dst);
}

u32 XtransceiverCommMicrophone_Decode(XtransceiverCommMicrophone *work, const s8 *src, s16 *dst, u32 size) {
    MIi_CpuClear32(0, dst, size * 4);
    return Adpcm_Decode(src, size, dst);
}

static void XtransceiverCommMicrophone_AllocChannel(XtransceiverCommMicrophone *work, HeapID heapId) {
    work->channel = NNS_SndWaveOutAllocChannel(XTRANSCEIVER_COMM_MICROPHONE_WAVE_CHANNEL);
    // "Failed to get a wave handle!!"
    GFL_ASSERT_MESSAGE(
        work->channel != NULL,
        "Wave\x83\x6e\x83\x93\x83\x68\x83\x8b\x82\xcc\x8a\x6d\x95\xdb\x82\xc9\x8e\xb8\x94\x73\x81\x49\x81\x49\n");
    work->playing = FALSE;
}

static void XtransceiverCommMicrophone_FreeChannel(XtransceiverCommMicrophone *work) {
    NNS_SndWaveOutFreeChannel(work->channel);
}

void XtransceiverCommMicrophone_Debug(XtransceiverCommMicrophone *work) {
}

BOOL XtransceiverCommMicrophone_Play(XtransceiverCommMicrophone *work, const void *data, u32 size, int volume,
                                     int speed) {
    if (size > 32) {
        work->playing = NNS_SndWaveOutStart(work->channel, NNS_SND_WAVE_FORMAT_PCM16, (const u8 *)data + 0x800, FALSE,
                                            0, size / 2, XTRANSCEIVER_COMM_MICROPHONE_RATE, volume, speed, 64);
        work->playFrames = 0;
        work->playSize = size;
        work->playSpeed = speed;
        return work->playing;
    }
    return FALSE;
}

void XtransceiverCommMicrophone_StopPlaying(XtransceiverCommMicrophone *work) {
    work->playing = FALSE;
    NNS_SndWaveOutStop(work->channel);
}

BOOL XtransceiverCommMicrophone_IsPlaying(XtransceiverCommMicrophone *work) {
    return work->playing;
}

u32 XtransceiverCommMicrophone_GetPlaySize(XtransceiverCommMicrophone *work) {
    return work->playSize;
}

u16 XtransceiverCommMicrophone_GetPlayFrames(XtransceiverCommMicrophone *work) {
    return work->playFrames;
}

// The length of the playback in frames: the samples at 8180 Hz, at the playback's speed
u16 XtransceiverCommMicrophone_GetPlayLength(XtransceiverCommMicrophone *work) {
    return (work->playSize << 15) / (270 * work->playSpeed);
}

BOOL XtransceiverCommMicrophone_IsReady(XtransceiverCommMicrophone *work) {
    if (work->frames >= XTRANSCEIVER_COMM_MICROPHONE_WARMUP_FRAMES) {
        return TRUE;
    }
    return FALSE;
}
