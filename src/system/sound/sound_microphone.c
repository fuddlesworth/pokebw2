// The ROM names this file snd_mic.c.
#include "types.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "nitro/mic.h"
#include "nitro/os.h"
#include "pml/pml_chatot_voice.h"
#include "system/sound/sound_system.h"
#include "twl/sndex.h"
#include "wifi/device/device_dwc_wrapper_voice_chat.h"

// The microphone, which records a Chatot's cry. The name is the ROM's string.

// A second of samples at 8180 Hz, which is what a Chatot's recording holds
#define SND_MIC_SAMPLES CHATOT_VOICE_DECODED_SIZE
// The buffer has room to start at a 32-byte boundary
#define SND_MIC_BUFFER_SIZE (SND_MIC_SAMPLES + 0x20)
// How far the count has to go for SoundMicrophone_IsOverLimit
#define SND_MIC_COUNT_MAX 180

typedef struct {
    MICAutoParam param;
    BOOL sampling;
    u32 enabled : 1;
    u32 count : 31;
    void *buffer;
} SoundMicrophone;

static MICResult SoundMicrophone_StartSampling(MICAutoParam *param);
static void *SoundMicrophone_GetAlignedBuffer(void);

// The microphone filter's coefficients, an SNDEXIirFilterParam, and a sixth halfword that is not sent
static u16 sMicrophoneFilter[6] = { 0x7e46, 0x81ba, 0x7e46, 0x7e43, 0x836e, 0 };

static SoundMicrophone *sSoundMicrophone;

void setupMicrophone(HeapID heapId) {
    SoundMicrophone *mic;
    void *buffer;

    mic = GFL_HeapAllocate(heapId, sizeof(SoundMicrophone), FALSE, "snd_mic.c", 89);
    MI_CpuFill8(mic, 0, sizeof(SoundMicrophone));
    buffer = GFL_HeapAllocate(heapId, SND_MIC_BUFFER_SIZE, FALSE, "snd_mic.c", 95);
    MI_CpuFill8(buffer, 0, SND_MIC_BUFFER_SIZE);
    mic->buffer = buffer;
    PM_SetAmp(PM_AMP_ON);
    PM_SetAmpGain(PM_AMPGAIN_80);
    mic->enabled = TRUE;
    MIC_Init();
    SNDEX_SetIirFilter(SNDEX_IIR_FILTER_ADC_1, (const SNDEXIirFilterParam *)sMicrophoneFilter);
    sSoundMicrophone = mic;
}

void ampOffFreeBlocks(void) {
    PM_SetAmp(PM_AMP_OFF);
    GFL_HeapFree(sSoundMicrophone->buffer);
    GFL_HeapFree(sSoundMicrophone);
}

void SoundMicrophone_AddCount(u32 count) {
    SoundMicrophone *mic = sSoundMicrophone;

    if (mic->enabled && !SoundMicrophone_IsOverLimit()) {
        mic->count += count;
    }
}

BOOL SoundMicrophone_IsOverLimit(void) {
    return sSoundMicrophone->count > SND_MIC_COUNT_MAX;
}

static MICResult SoundMicrophone_StartSampling(MICAutoParam *param) {
    MICResult result = MIC_StartLimitedSampling(param);

    sSoundMicrophone->sampling = TRUE;
    sSoundMicrophone->param = *param;
    return result;
}

u32 SoundMicrophone_StartRecording(void (*callback)(u32 result, u32 *done), u32 *done) {
    MICAutoParam param;

    param.type = 2;
    param.buffer = SoundMicrophone_GetAlignedBuffer();
    param.size = SND_MIC_SAMPLES;
    if (param.size & 0x1f) {
        param.size &= ~0x1f;
    }
    param.rate = MIC_SAMPLING_RATE_8180;
    param.loop_enable = FALSE;
    param.full_callback = (MICCallback)callback;
    param.full_arg = done;
    return SoundMicrophone_StartSampling(&param);
}

void SoundMicrophone_EncodeChatter(ChatotVoice *chatter) {
    ChatotVoice_Encode(chatter, SoundMicrophone_GetAlignedBuffer());
}

// The buffer from its first 32-byte boundary
static void *SoundMicrophone_GetAlignedBuffer(void) {
    return (void *)(((u32)sSoundMicrophone->buffer + 0x1f) & ~0x1f);
}
