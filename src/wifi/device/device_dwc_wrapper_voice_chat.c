// dwc_rap_vchat.c: the game's side of the Wi-Fi voice chat, between the connection (dwc_rap.c in overlay 11), the
// microphone and the speaker and Nintendo's voice chat library libVCT, which follows it in overlay 29. The ROM names
// no file, so the name is a guess. The names are ours

#include "types.h"
#include "dwc/dwc.h"
#include "dwc/vct.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "nitro/mic.h"
#include "nitro/os.h"
#include "nitro/pm.h"
#include "nnsys/snd.h"
#include "system/game/game_dsi.h"
#include "wifi/device/device_dwc_wrapper.h"
#include "wifi/device/device_dwc_wrapper_common.h"
#include "wifi/device/device_dwc_wrapper_voice_chat.h"

#define VCT_SAMPLE_BYTES 0x880

// The voice's phase on this machine
enum {
    // Before a request
    PHASE_IDLE,
    // The machine that asks waits for the answer, then asks again
    PHASE_WAITING,
    // The voice flows
    PHASE_TALKING,
};

typedef struct DWCWrapperVoiceChatWork {
    // What the microphone samples into, a ring that the stream callback reads
    u8 microphoneRing[VCT_SAMPLE_BYTES];
    // Memory for the library's packets
    void *packetMemory;
    // The speaker's stream buffer
    u8 streamBuffer[VCT_SAMPLE_BYTES];
    // What is sent in place of the microphone's samples when it is muted
    u8 silence[VCT_SAMPLE_BYTES];
    void (*onEnd)(void);
    VCTSession session;
    // Whether the machine of each net ID is being heard
    int heard[2];
    // The library's mode (a VCTMode), which the callback goes by
    int mode;
    // A PHASE_*
    int phase;
    u16 stalled;
    u16 muted;
    u8 unk19b4[4];
    u8 stream[0x64];
    VCTSession *requestSession;
    MICAutoParam microphoneParam;
    u64 lastTick;
    int tickBudget;
    u16 waitFrames;
    u8 microphoneState;
    u8 microphoneRunning;
} DWCWrapperVoiceChatWork;

static void InitHardware(void);
static void MicrophoneCallback(MICResult result, void *arg);
static void StreamCallback(NNSSndStrmCallbackStatus status, int numChannels, void *buffer[], u32 len,
                           NNSSndStrmFormat format, void *arg);
static BOOL RequestVoice(u8 aid);
static BOOL AcceptVoice(u8 aid);
static void ManualCallback(u8 aid, VCTEvent event, VCTSession *session, void *userData);
static void SessionCallback(u8 aid, VCTEvent event, VCTSession *session, void *userData);
static void DropSession(VCTSession *session);
static void StartStream(void);

static DWCWrapperVoiceChatWork *sVoiceChatWork;

static void InitHardware(void) {
    MIC_Init();
    PM_Init();
    PM_SetAmp(PM_AMP_ON);
    PM_SetAmpGain(PM_AMPGAIN_160);
    VCT_EnableVAD(TRUE);
    NNS_SndInit();
    NNS_SndStrmInit((NNSSndStrm *)sVoiceChatWork->stream);
    MIi_CpuClearFast(0, sVoiceChatWork->silence, VCT_SAMPLE_BYTES);
    sVoiceChatWork->tickBudget = 0;
    VCT_EnableEchoCancel(TRUE);
}

static void MicrophoneCallback(MICResult result, void *arg) {
}

static void StreamCallback(NNSSndStrmCallbackStatus status, int numChannels, void *buffer[], u32 len,
                           NNSSndStrmFormat format, void *arg) {
    u8 *samples = arg;
    u32 i;

    if (status == NNS_SND_STRM_CALLBACK_SETUP) {
        for (i = 0; i < numChannels; i++) {
            MI_CpuFill8(buffer[i], 0, len);
        }
        return;
    }
    if (!isRunningOnDSi()) {
        if (sVoiceChatWork->microphoneRunning) {
            MIC_StartAutoSamplingAsync(&sVoiceChatWork->microphoneParam, MicrophoneCallback, NULL);
            sVoiceChatWork->microphoneRunning = 0;
        }
    } else {
        if (sVoiceChatWork->microphoneRunning) {
            MIC_StartLimitedSamplingAsync(&sVoiceChatWork->microphoneParam, MicrophoneCallback, NULL);
            sVoiceChatWork->microphoneRunning = 0;
        }
    }
    if ((u8 *)MIC_GetLastSamplingAddress() - samples < len) {
        samples += len;
    }
    if (PAD_DetectFold() || sVoiceChatWork->muted != 0) {
        samples = sVoiceChatWork->silence;
    }
    for (i = 0; i < numChannels; i++) {
        VCT_ReceiveAudio(buffer[i], len, NULL);
    }
    if (sVoiceChatWork->stalled == 0) {
        VCT_SendAudio(samples, len);
    }
    sVoiceChatWork->microphoneState = 2;
}

static BOOL RequestVoice(u8 aid) {
    VCTSession *session;
    int ret;

    if (sVoiceChatWork->requestSession == NULL) {
        session = VCT_CreateSession(aid);
        if (session == NULL) {
            return FALSE;
        }
        ret = VCT_Request(session, VCT_REQUEST_INVITE);
    } else {
        session = sVoiceChatWork->requestSession;
        ret = VCT_Request(session, VCT_REQUEST_INVITE);
    }
    if (ret) {
        VCT_DeleteSession(session);
        sVoiceChatWork->requestSession = NULL;
        return FALSE;
    }
    sVoiceChatWork->requestSession = session;
    return TRUE;
}

static BOOL AcceptVoice(u8 aid) {
    BOOL result;

    if (sVoiceChatWork->requestSession != NULL && sVoiceChatWork->requestSession->state == VCT_STATE_INCOMING) {
        result = FALSE;
        if (VCT_Response(sVoiceChatWork->requestSession, VCT_RESPONSE_OK)) {
            return result;
        }
        if (VCT_StartStreaming(sVoiceChatWork->requestSession)) {
            result = TRUE;
        }
        return result;
    }
    return FALSE;
}

static void ManualCallback(u8 aid, VCTEvent event, VCTSession *session, void *userData) {
    switch (event) {
    case VCT_EVENT_DISCONNECTED:
        DropSession(session);
        break;
    case VCT_EVENT_CONNECTED:
        VCT_StartStreaming(session);
        break;
    case VCT_EVENT_ABORT:
        DropSession(session);
        break;
    }
}

static void SessionCallback(u8 aid, VCTEvent event, VCTSession *session, void *userData) {
    switch (event) {
    case VCT_EVENT_INCOMING:
        if (sVoiceChatWork->requestSession != NULL) {
            VCT_Response(session, VCT_RESPONSE_BUSY_HERE);
            VCT_DeleteSession(session);
        } else {
            sVoiceChatWork->requestSession = session;
        }
        break;
    case VCT_EVENT_RESPONDBYE:
        VCT_Response(session, VCT_RESPONSE_OK);
        DropSession(session);
        break;
    case VCT_EVENT_DISCONNECTED:
        DropSession(session);
        break;
    case VCT_EVENT_CANCEL:
        VCT_Response(session, VCT_RESPONSE_TERMINATED);
        DropSession(session);
        break;
    case VCT_EVENT_CONNECTED:
        if (session->mode != sVoiceChatWork->mode) {
            DropSession(session);
        } else if (VCT_StartStreaming(session)) {
            sVoiceChatWork->phase = PHASE_TALKING;
        }
        break;
    case VCT_EVENT_REJECT:
        DropSession(session);
        break;
    case VCT_EVENT_BUSY:
    case VCT_EVENT_TIMEOUT:
    case VCT_EVENT_ABORT:
        DropSession(session);
        break;
    }
}

static void DropSession(VCTSession *session) {
    VCT_StopStreaming(session);
    VCT_DeleteSession(session);
    sVoiceChatWork->requestSession = NULL;
    DWCWrapper_ResetVoiceChat();
}

// Runs the voice chat a frame: the library once for each part of its tick that the time since the last frame holds,
// and, for the machine that asks, the request
void DWCWrapperVoiceChat_Update(BOOL stalled) {
    u64 now;
    u32 elapsed;

    sVoiceChatWork->stalled = stalled;
    now = OS_GetTick();
    elapsed = (u32)now - (u32)sVoiceChatWork->lastTick;
    sVoiceChatWork->tickBudget += elapsed * 0xfa00 / 0x82ea - 0x411a;
    if (sVoiceChatWork->tickBudget < -10000) {
        sVoiceChatWork->tickBudget = 0;
    }
    sVoiceChatWork->lastTick = now;
    VCT_Main();
    if (sVoiceChatWork->tickBudget >= 0x411a) {
        do {
            VCT_Main();
            sVoiceChatWork->tickBudget -= 0x411a;
        } while (sVoiceChatWork->tickBudget >= 0x411a);
    }
    if (sVoiceChatWork->mode == VCT_MODE_CONFERENCE) {
        return;
    }
    switch (sVoiceChatWork->phase) {
    case PHASE_IDLE:
        if (DWC_GetMyAID() == 0) {
            if (RequestVoice(1)) {
                sVoiceChatWork->phase = PHASE_WAITING;
                sVoiceChatWork->waitFrames = 60;
            }
        } else if (DWC_GetMyAID() == 1) {
            if (AcceptVoice(0)) {
                sVoiceChatWork->phase = PHASE_TALKING;
            }
        }
        break;
    case PHASE_WAITING:
        sVoiceChatWork->waitFrames--;
        if (sVoiceChatWork->waitFrames == 0) {
            sVoiceChatWork->phase = PHASE_IDLE;
        }
        break;
    case PHASE_TALKING:
        break;
    }
}

BOOL DWCWrapperVoiceChat_ReceivePacket(int aid, u8 *data, int size) {
    if (sVoiceChatWork == NULL) {
        return FALSE;
    }
    if (VCT_HandleData(aid, data, size)) {
        return TRUE;
    }
    return FALSE;
}

// Starts the voice chat in heapId, with the library's codec and the number of machines to talk to
void DWCWrapperVoiceChat_Start(HeapID heapId, int codec, int count) {
    VCTConfig config;
    u8 channels[3] = { 0, 0, 0 };
    BOOL ret;

    if (sVoiceChatWork == NULL) {
        sVoiceChatWork = DWCWrapperCommon_Alloc(heapId, sizeof(DWCWrapperVoiceChatWork), 32);
        MI_CpuFill8(sVoiceChatWork, 0, sizeof(DWCWrapperVoiceChatWork));
        sVoiceChatWork->packetMemory = DWCWrapperCommon_Alloc(heapId, 0x23c0 * count + 32, 32);
        sVoiceChatWork->onEnd = NULL;
        InitHardware();
    }
    sVoiceChatWork->microphoneParam.type = MIC_SAMPLING_TYPE_SIGNED_12BIT;
    sVoiceChatWork->microphoneParam.buffer = sVoiceChatWork->microphoneRing;
    sVoiceChatWork->microphoneParam.size = VCT_SAMPLE_BYTES;
    if (!isRunningOnDSi()) {
        sVoiceChatWork->microphoneParam.rate = 0x1040;
    } else {
        sVoiceChatWork->microphoneParam.rate = 0x1001;
    }
    sVoiceChatWork->microphoneParam.loop_enable = TRUE;
    sVoiceChatWork->microphoneParam.full_callback = NULL;
    sVoiceChatWork->microphoneParam.full_arg = NULL;
    sVoiceChatWork->microphoneRunning = TRUE;
    NNS_SndStrmAllocChannel((NNSSndStrm *)sVoiceChatWork->stream, 1, channels);
    NNS_SndStrmSetVolume((NNSSndStrm *)sVoiceChatWork->stream, 0);
    ret =
        NNS_SndStrmSetup((NNSSndStrm *)sVoiceChatWork->stream, NNS_SND_STRM_FORMAT_PCM16, sVoiceChatWork->streamBuffer,
                         VCT_SAMPLE_BYTES, isRunningOnDSi() ? 0x40 : 0x41, 2, StreamCallback, sVoiceChatWork);
    GFL_ASSERT(ret);
    sVoiceChatWork->phase = PHASE_IDLE;
    sVoiceChatWork->requestSession = NULL;
    config.mode = VCT_MODE_PHONE;
    sVoiceChatWork->mode = VCT_MODE_PHONE;
    config.session = &sVoiceChatWork->session;
    config.numSession = count;
    config.aid = DWC_GetMyAID();
    GFL_ASSERT((config.aid != -1));
    if (sVoiceChatWork->mode == VCT_MODE_CONFERENCE) {
        config.callback = ManualCallback;
    } else {
        config.callback = SessionCallback;
    }
    config.userData = NULL;
    config.audioBuffer = sVoiceChatWork->packetMemory;
    config.audioBufferSize = 0x23c0 * count + 32;
    VCT_Init(&config);
    sVoiceChatWork->stalled = 0;
    VCT_SetCodec(codec);
    StartStream();
    VCT_EnableEchoCancel(TRUE);
}

static void StartStream(void) {
    NNS_SndStrmStart((NNSSndStrm *)sVoiceChatWork->stream);
}

// Ends the voice chat of the machine that asked
void DWCWrapperVoiceChat_RequestEnd(void) {
    if (sVoiceChatWork->requestSession == NULL || sVoiceChatWork->phase == PHASE_IDLE) {
        DWCWrapper_ResetVoiceChat();
        return;
    }
    if (sVoiceChatWork->phase == PHASE_WAITING) {
        if (VCT_Request(sVoiceChatWork->requestSession, VCT_REQUEST_CANCEL)) {
            DWCWrapper_ResetVoiceChat();
            return;
        }
    }
    if (VCT_Request(sVoiceChatWork->requestSession, VCT_REQUEST_BYE)) {
        DWCWrapper_ResetVoiceChat();
    }
}

void DWCWrapperVoiceChat_SetEndCallback(void (*callback)(void)) {
    sVoiceChatWork->onEnd = callback;
}

void DWCWrapperVoiceChat_End(void) {
    void (*onEnd)(void);

    if (sVoiceChatWork != NULL) {
        onEnd = sVoiceChatWork->onEnd;
        if (!isRunningOnDSi()) {
            MIC_StopAutoSampling();
        } else {
            MIC_StopLimitedSampling();
        }
        NNS_SndStrmStop((NNSSndStrm *)sVoiceChatWork->stream);
        NNS_SndStrmFreeChannel((NNSSndStrm *)sVoiceChatWork->stream);
        VCT_Cleanup();
        PM_SetAmp(PM_AMP_OFF);
        DWCWrapperCommon_Free(DWC_ALLOCTYPE_AUTH, sVoiceChatWork->packetMemory, 0);
        DWCWrapperCommon_Free(DWC_ALLOCTYPE_AUTH, sVoiceChatWork, 0);
        sVoiceChatWork = NULL;
        if (onEnd != NULL) {
            onEnd();
        }
    }
}

// The machine that is speaking, if the voice is loud enough
BOOL DWCWrapperVoiceChat_GetSpeaking(void) {
    s32 levels[4];

    if (sVoiceChatWork != NULL) {
        VCT_GetVADInfo(levels);
        if (levels[1] > 2) {
            return levels[0];
        }
    }
    return FALSE;
}

BOOL DWCWrapperVoiceChat_AddHeard(u32 netIds, int myNetId) {
    int i;

    if (sVoiceChatWork == NULL || sVoiceChatWork->mode != VCT_MODE_CONFERENCE) {
        return FALSE;
    }
    for (i = 0; i < 2; i++) {
        if (i != myNetId && (netIds & (1 << i)) && sVoiceChatWork->heard[i] != 1) {
            if (VCT_AddConferenceClient(i)) {
                return FALSE;
            }
            sVoiceChatWork->heard[i] = 1;
        }
    }
    return TRUE;
}

BOOL DWCWrapperVoiceChat_RemoveHeard(int myNetId) {
    int i;

    if (sVoiceChatWork == NULL || sVoiceChatWork->mode != VCT_MODE_CONFERENCE) {
        return FALSE;
    }
    for (i = 0; i < 2; i++) {
        if (i != myNetId && sVoiceChatWork->heard[i] == 1) {
            if (VCT_RemoveConferenceClient(i)) {
                return FALSE;
            }
            sVoiceChatWork->heard[i] = 0;
        }
    }
    return TRUE;
}

void DWCWrapperVoiceChat_SetMuted(BOOL muted) {
    if (sVoiceChatWork != NULL) {
        sVoiceChatWork->muted = muted;
        if (sVoiceChatWork->requestSession != NULL) {
            if (muted) {
                VCT_StopStreaming(sVoiceChatWork->requestSession);
            } else {
                VCT_StartStreaming(sVoiceChatWork->requestSession);
            }
        }
    }
}
