#include "types.h"
#include "constants/sound.h"
#include "nitro/os.h"
#include "nnsys/snd.h"
#include "system/sound/sound_system.h"
#include "twl/sndex.h"

// The game's sound system: it opens the sound archive and sets up the players, plays the BGM (with the BGM stack of
// snd_bgm_stack.c, which pushes and pops a BGM with its sequence and banks loaded) and the sound effects, and changes
// the BGM with a fade, loading the next one in a thread while the old one fades out. The file's name is descriptive,
// a guess: the ROM has no string for it. Function names from swan (https://github.com/ds-pokemon-hacking/swan,
// GPL-3.0), except StopBGM, InitBGMChange, RequestBGMChange, ResetBGMChange, FinishBGMChange, UpdateBGMChange,
// StartLoadThread, StopLoadThread and IsLoadThreadDone. The data's names are swan's (g_SoundPlayerStates,
// g_GFLSoundThread and g_GFLSoundHeap) or ours, as are the types, constants and fields

// The players of sound effects and the like, whose sequences GFL_SoundSEPlay starts
#define SND_PLAYER_COUNT 5
#define SND_TRACK_COUNT 16
#define SND_THREAD_STACK_SIZE 0x400
#define SND_THREAD_PRIORITY 17
#define SND_HEAP_SIZE 0x9d000
// What NNS_SndArcSetLoadBlockSize reads at a time while a thread loads the next BGM
#define SND_LOAD_BLOCK_SIZE 0x1300
// The player of BGM2, which plays over the BGM's
#define SND_PLAYER_BGM2 6

// How the next BGM loads: its sequence and bank, then its wave archives, each in the thread
enum {
    BGM_LOAD_IDLE,
    BGM_LOAD_SEQUENCE,
    BGM_LOAD_WAVE,
};

// The kind of file the loading thread loads
enum {
    SND_THREAD_LOAD_SEQ,
    SND_THREAD_LOAD_WAVE,
};

// A change of BGM with a fade: the next BGM and its channel mask, how far it has loaded, and the fade's frames
typedef struct {
    BOOL active;
    s32 loadState;
    u16 fadeCounter;
    u16 channelMask;
    u32 seq;
    s32 fadeInFrames;
    s32 fadeOutFrames;
} BGMChange;

// A sound effect player: the sequence it was last started with, and its handle
typedef struct {
    u32 seq;
    NNSSndHandle handle;
} SoundPlayerState;

static void GFL_SoundInitCore(BOOL loadGroup);
static BOOL GFL_SoundSequenceVerify(u32 seq);
static void StopBGM(void);
static BOOL GFL_SoundBGMPlayCore(u32 seq, u32 channelMask);
static void GFL_SoundBGMFadeInEx(u16 frames, s32 volume);
static void GFL_SoundBGMSetChannelMask(u32 channelMask);
static void InitBGMChange(void);
static void RequestBGMChange(u32 seq, u16 channelMask, s32 fadeOutFrames, s32 fadeInFrames);
static void ResetBGMChange(void);
static void FinishBGMChange(void);
static void UpdateBGMChange(void);
static void GFL_SoundResetPlayerStates(void);
static void GFL_SoundSEPlayCore(u32 seq, u32 volume);
static void GFL_SoundThreadProc2(void *arg);
static void GFL_SoundThreadProc1(void *arg);
static void StartLoadThread(u32 seq, int kind);
static void StopLoadThread(void);
static BOOL IsLoadThreadDone(void);

// The tracks of the BGM that were playing in the last frame
static u16 sTrackMask;
// The sequence the loading thread loads
static u32 sThreadSequence;
// The loading thread, once started
static OSThread *sThread;
// Written once, never read
static u32 sUnused;
// The frames left of the BGM's fade in or out
static s32 sFadeFrames;
static BOOL (*sSequenceVerifyCallback)(u32 seq);
static NNSSndHeapHandle sSoundHeap;
static BGMChange sBGMChange;
static SoundPlayerState g_SoundPlayerStates[SND_PLAYER_COUNT];
static NNSSndArc sSoundArc;
OSThread g_GFLSoundThread;
static SNDTrackInfo sTrackInfo[SND_TRACK_COUNT];
static u32 sThreadStack[SND_THREAD_STACK_SIZE / sizeof(u32)];
u8 g_GFLSoundHeap[SND_HEAP_SIZE];

void GFL_SoundInit(void) {
    NNS_SndInit();
    sSoundHeap = NNS_SndHeapCreate(g_GFLSoundHeap, sizeof(g_GFLSoundHeap));
    NNS_SndArcInit(&sSoundArc, "swan_sound_data.sdat", sSoundHeap, FALSE);
    GFL_SoundInitCore(TRUE);
    SNDEX_Init();
}

static void GFL_SoundInitCore(BOOL loadGroup) {
    NNS_SndArcPlayerSetup(sSoundHeap);
    GFL_SoundBGMStack_SetHeap(&sSoundHeap);
    if (loadGroup) {
        // The group's info goes unused
        NNS_SndArcGetGroupInfo(0);
        NNS_SndArcLoadGroup(0, sSoundHeap);
        sUnused = 0;
    }
    GFL_SoundResetPlayerStates();
    GFL_SoundBGMStack_Init(0);
    InitBGMChange();
    sTrackMask = 0;
    sFadeFrames = 0;
    sThread = NULL;
    sSequenceVerifyCallback = NULL;
}

void GFL_SoundUpdate(void) {
    NNSSndHandle *handle;
    int i;

    UpdateBGMChange();
    NNS_SndMain();
    NNS_SndUpdateDriverInfo();
    handle = GFL_SoundBGMGetHandle();
    sTrackMask = 0;
    for (i = 0; i < SND_TRACK_COUNT; i++) {
        if (NNS_SndPlayerReadDriverTrackInfo(handle, i, &sTrackInfo[i]) == TRUE) {
            sTrackMask |= (u16)(1 << i);
        }
    }
    if (sFadeFrames != 0) {
        sFadeFrames--;
    }
}

void GFL_SoundDestroyHeap(void) {
    NNS_SndHeapDestroy(sSoundHeap);
}

void GFL_SoundSetStereo(BOOL stereo) {
    NNS_SndSetMonoFlag(stereo == TRUE ? FALSE : TRUE);
}

NNSSndHandle *GFL_SoundBGMGetHandle(void) {
    return GFL_SoundBGMStack_GetHandle();
}

u32 GFL_SoundBGMGetID(void) {
    return GFL_SoundGetLastResourceID();
}

u32 GFL_SoundBGMGetRequestedID(void) {
    if (sBGMChange.active == FALSE) {
        return GFL_SoundGetLastResourceID();
    }
    return sBGMChange.seq;
}

BOOL GFL_SoundIsLoadThreadRunning(void) {
    if (sThread == NULL) {
        return FALSE;
    }
    if (OS_IsThreadTerminated(&g_GFLSoundThread) == FALSE) {
        return TRUE;
    }
    return FALSE;
}

NNSSndHeapHandle GFL_SoundGetHeap(void) {
    return sSoundHeap;
}

BOOL GFL_IRQCartDataTransferIsEnabled(void) {
    if (reg_OS_IE & OS_IE_CARD_DATA) {
        return TRUE;
    }
    return FALSE;
}

void GFL_SoundPlayerSetMuteStateEx(BOOL on, u32 playerMask) {
    if (on == TRUE) {
        GFL_SoundPlayerSetVolumeEx(SND_VOLUME_MAX, playerMask);
    } else {
        GFL_SoundPlayerSetVolumeEx(0, playerMask);
    }
}

void GFL_SoundPlayerSetVolumeEx(u32 volume, u32 playerMask) {
    int i;

    for (i = 0; i < SND_PLAYER_COUNT; i++) {
        if ((1 << i) & playerMask) {
            NNS_SndPlayerSetPlayerVolume(i, volume);
        }
    }
}

static BOOL GFL_SoundSequenceVerify(u32 seq) {
    if (GFL_SoundIsLoadThreadRunning() == FALSE) {
        return TRUE;
    }
    if (sSequenceVerifyCallback == NULL) {
        return FALSE;
    }
    return sSequenceVerifyCallback(seq);
}

void GFL_SoundSetSequenceVerifyCallback(BOOL (*callback)(u32 seq)) {
    sSequenceVerifyCallback = callback;
}

static void StopBGM(void) {
    NNS_SndPlayerStopSeq(GFL_SoundBGMStack_GetHandle(), 0);
    GFL_SoundBGMStack_FreeSequence();
}

void GFL_SoundBGMStopImmediate(void) {
    ResetBGMChange();
    StopBGM();
}

static BOOL GFL_SoundBGMPlayCore(u32 seq, u32 channelMask) {
    BOOL result;

    if (GFL_SoundSequenceVerify(seq) == FALSE) {
        return FALSE;
    }
    StopBGM();
    if (GFL_SoundBGMStack_LoadSequence(seq) == FALSE) {
        return FALSE;
    }
    result = NNS_SndArcPlayerStartSeqEx(GFL_SoundBGMStack_GetHandle(), 0, -1, -1, seq);
    if (result == FALSE) {
        return FALSE;
    }
    if (channelMask != SND_CHANNEL_MASK_ALL) {
        GFL_SoundBGMSetChannelMask(channelMask);
    }
    return result;
}

void GFL_SoundBGMPlay(u32 bgm, u32 channelMask) {
    ResetBGMChange();
    GFL_SoundBGMPlayCore(bgm, channelMask);
}

void GFL_SoundBGMRequestChange(u32 bgm, u16 channelMask, s32 fadeOutFrames, s32 fadeInFrames) {
    RequestBGMChange(bgm, channelMask, fadeOutFrames, fadeInFrames);
}

void GFL_SoundBGMStop(u32 bgm) {
    ResetBGMChange();
    if (GFL_SoundSequenceVerify(bgm)) {
        StopBGM();
        if (GFL_SoundBGMStack_LoadSequence(bgm)) {
            NNS_SndArcPlayerStartSeqEx(GFL_SoundBGMStack_GetHandle(), SND_PLAYER_BGM2, -1, -1, bgm);
        }
    }
}

u32 GFL_SoundBGMGetTick(void) {
    return NNS_SndPlayerGetTick(GFL_SoundBGMGetHandle());
}

void GFL_SoundBGMSetPaused(BOOL paused) {
    FinishBGMChange();
    NNS_SndPlayerPause(GFL_SoundBGMStack_GetHandle(), paused);
}

void GFL_SoundBGMFadeIn(u16 frames) {
    GFL_SoundBGMFadeInEx(frames, SND_VOLUME_MAX);
}

static void GFL_SoundBGMFadeInEx(u16 frames, s32 volume) {
    FinishBGMChange();
    NNS_SndPlayerMoveVolume(GFL_SoundBGMStack_GetHandle(), 0, 0);
    NNS_SndPlayerMoveVolume(GFL_SoundBGMStack_GetHandle(), volume, frames);
    sFadeFrames = frames;
}

void GFL_SoundBGMFadeOut(u16 frames) {
    FinishBGMChange();
    NNS_SndPlayerMoveVolume(GFL_SoundBGMStack_GetHandle(), 0, frames);
    sFadeFrames = frames;
}

BOOL GFL_SoundBGMIsFading(void) {
    if (sFadeFrames != 0) {
        return TRUE;
    }
    return FALSE;
}

void GFL_SoundBGMPush(void) {
    FinishBGMChange();
    NNS_SndPlayerSetTrackMute(GFL_SoundBGMStack_GetHandle(), SND_CHANNEL_MASK_ALL, FALSE);
    NNS_SndPlayerSetTrackModDepth(GFL_SoundBGMStack_GetHandle(), SND_CHANNEL_MASK_ALL, 0);
    NNS_SndPlayerSetTrackModSpeed(GFL_SoundBGMStack_GetHandle(), SND_CHANNEL_MASK_ALL, 16);
    GFL_SoundBGMStack_Push();
}

void GFL_SoundBGMPop(void) {
    FinishBGMChange();
    if (GFL_SoundBGMStack_GetDepth() != 0) {
        StopBGM();
        GFL_SoundBGMStack_Pop();
    }
}

static void GFL_SoundBGMSetChannelMask(u32 channelMask) {
    u16 muted = channelMask ^ SND_CHANNEL_MASK_ALL;

    NNS_SndPlayerSetTrackMute(GFL_SoundBGMStack_GetHandle(), SND_CHANNEL_MASK_ALL, FALSE);
    if (muted != 0) {
        NNS_SndPlayerSetTrackMuteEx(GFL_SoundBGMStack_GetHandle(), muted, NNS_SND_SEQ_MUTE_NO_STOP);
    }
}

void GFL_SoundBGMSetParams(u16 trackMask, s32 tempoRatio, s32 pitch, s32 pan) {
    NNSSndHandle *handle = GFL_SoundBGMStack_GetHandle();

    if (tempoRatio != -1) {
        NNS_SndPlayerSetTempoRatio(handle, tempoRatio);
    }
    if (pitch != -1) {
        NNS_SndPlayerSetTrackPitch(handle, trackMask, pitch);
    }
    if (pan != -1) {
        NNS_SndPlayerSetTrackPan(handle, trackMask, pan);
    }
}

void GFL_SoundBGMSetVolume(u16 trackMask, s32 volume) {
    NNS_SndPlayerSetTrackVolume(GFL_SoundBGMStack_GetHandle(), trackMask, volume);
}

BOOL GFL_SoundBGMIsPlaying(void) {
    if (GFL_SoundGetLastResourceID() == 0) {
        return FALSE;
    }
    if (NNS_SndPlayerCountPlayingSeqBySeqNo(GFL_SoundGetLastResourceID()) != 0) {
        return TRUE;
    }
    return FALSE;
}

static void InitBGMChange(void) {
    sBGMChange.fadeInFrames = 60;
    sBGMChange.fadeOutFrames = 60;
    ResetBGMChange();
}

static void RequestBGMChange(u32 seq, u16 channelMask, s32 fadeOutFrames, s32 fadeInFrames) {
    sBGMChange.channelMask = channelMask;
    sBGMChange.seq = seq;
    sBGMChange.fadeInFrames = fadeInFrames;
    sBGMChange.fadeOutFrames = fadeOutFrames;
    sBGMChange.fadeCounter = fadeOutFrames;
    StopLoadThread();
    sBGMChange.loadState = BGM_LOAD_IDLE;
    sBGMChange.active = TRUE;
}

static void ResetBGMChange(void) {
    sBGMChange.active = FALSE;
    sBGMChange.channelMask = SND_CHANNEL_MASK_ALL;
    sBGMChange.seq = 0;
    sBGMChange.fadeCounter = 0;
    NNS_SndPlayerSetVolume(GFL_SoundBGMStack_GetHandle(), SND_VOLUME_MAX);
    sBGMChange.loadState = BGM_LOAD_IDLE;
    StopLoadThread();
}

static void FinishBGMChange(void) {
    u32 seq;

    if (sBGMChange.active == TRUE) {
        seq = GFL_SoundGetLastResourceID();
        if (seq != sBGMChange.seq) {
            while (sBGMChange.loadState != BGM_LOAD_IDLE) {
                UpdateBGMChange();
            }
            GFL_SoundBGMPlay(sBGMChange.seq, sBGMChange.channelMask);
        }
        ResetBGMChange();
    }
}

static void UpdateBGMChange(void) {
    NNSSndHandle *handle = GFL_SoundBGMStack_GetHandle();
    u32 seq = GFL_SoundGetLastResourceID();

    if (sBGMChange.active == FALSE) {
        return;
    }
    switch (sBGMChange.loadState) {
    case BGM_LOAD_IDLE:
        if (seq != 0) {
            if (seq != sBGMChange.seq) {
                if (sBGMChange.fadeCounter != 0) {
                    sBGMChange.fadeCounter--;
                    NNS_SndPlayerSetVolume(handle, SND_VOLUME_MAX * sBGMChange.fadeCounter / sBGMChange.fadeOutFrames);
                    return;
                }
                NNS_SndPlayerSetVolume(handle, 0);
            } else {
                if (sBGMChange.fadeCounter < sBGMChange.fadeInFrames) {
                    sBGMChange.fadeCounter++;
                    NNS_SndPlayerSetVolume(handle, SND_VOLUME_MAX * sBGMChange.fadeCounter / sBGMChange.fadeInFrames);
                    return;
                }
                ResetBGMChange();
                return;
            }
        }
        StopBGM();
        if (sBGMChange.seq == 0) {
            ResetBGMChange();
            return;
        }
        NNS_SndArcSetLoadBlockSize(SND_LOAD_BLOCK_SIZE);
        StartLoadThread(sBGMChange.seq, SND_THREAD_LOAD_SEQ);
        sBGMChange.fadeCounter = 0;
        sBGMChange.loadState = BGM_LOAD_SEQUENCE;
        break;
    case BGM_LOAD_SEQUENCE:
        if (IsLoadThreadDone() == TRUE) {
            GFL_SoundBGMStack_SaveSequenceLevel();
            StartLoadThread(sBGMChange.seq, SND_THREAD_LOAD_WAVE);
            sBGMChange.loadState = BGM_LOAD_WAVE;
        } else {
            OS_Sleep(1);
        }
        break;
    case BGM_LOAD_WAVE:
        if (IsLoadThreadDone() == TRUE) {
            NNS_SndArcSetLoadBlockSize(0);
            GFL_SoundBGMStack_SetLoadedSequence(sBGMChange.seq);
            NNS_SndArcPlayerStartSeqEx(GFL_SoundBGMStack_GetHandle(), 0, -1, -1, sBGMChange.seq);
            NNS_SndPlayerSetVolume(handle, 0);
            sBGMChange.loadState = BGM_LOAD_IDLE;
        } else {
            OS_Sleep(1);
        }
        break;
    }
}

static void GFL_SoundResetPlayerStates(void) {
    int i;

    for (i = 0; i < SND_PLAYER_COUNT; i++) {
        g_SoundPlayerStates[i].seq = 0;
        NNS_SndHandleInit(&g_SoundPlayerStates[i].handle);
    }
}

NNSSndHandle *GFL_SoundPlayerGetHandle(s32 player) {
    return &g_SoundPlayerStates[player].handle;
}

s32 GFL_SoundSequenceGetPlayerIndex(u32 seq) {
    if (seq < SEQ_SE_DUMMY || seq >= SEQ_SE_END) {
        return 1;
    }
    return NNS_SndArcGetSeqParam(seq)->playerNo - 1;
}

void GFL_SEPlayKeepVol(u32 se, s32 player) {
    SoundPlayerState *state;

    if (GFL_SoundSequenceVerify(se)) {
        state = &g_SoundPlayerStates[player];
        state->seq = 0;
        if (NNS_SndArcPlayerStartSeqEx(&state->handle, player + 1, -1, -1, se) == TRUE) {
            state->seq = se;
        }
    }
}

static void GFL_SoundSEPlayCore(u32 seq, u32 volume) {
    s32 player;
    SoundPlayerState *state;

    if (GFL_SoundSequenceVerify(seq)) {
        player = GFL_SoundSequenceGetPlayerIndex(seq);
        state = &g_SoundPlayerStates[player];
        state->seq = 0;
        if (NNS_SndArcPlayerStartSeq(&state->handle, seq) == TRUE) {
            state->seq = seq;
            if (volume < 128) {
                GFL_SoundPlayerSetVolume(player, volume);
            }
        }
    }
}

void GFL_SoundSEPlay(u32 se) {
    GFL_SoundSEPlayCore(se, -1);
}

void GFL_SoundSEPlayEx(u32 se, u32 volume) {
    GFL_SoundSEPlayCore(se, volume);
}

void GFL_SoundPlayerStop(s32 player) {
    NNS_SndPlayerStopSeq(&g_SoundPlayerStates[player].handle, 0);
}

void GFL_SoundStop(void) {
    int i;

    for (i = 0; i < SND_PLAYER_COUNT; i++) {
        GFL_SoundPlayerStop(i);
    }
}

BOOL GFL_SoundPlayerIsActive(s32 player) {
    if (NNS_SndPlayerCountPlayingSeqByPlayerNo(player + 1) != 0) {
        return TRUE;
    }
    return FALSE;
}

BOOL GFL_SoundPlayerIsActiveAny(void) {
    int i;

    for (i = 0; i < SND_PLAYER_COUNT; i++) {
        if (GFL_SoundPlayerIsActive(i) == TRUE) {
            return TRUE;
        }
    }
    return FALSE;
}

BOOL GFL_SoundIsPlaying(u32 seq) {
    if (NNS_SndPlayerCountPlayingSeqBySeqNo(seq) != 0) {
        return TRUE;
    }
    return FALSE;
}

void GFL_SoundPlayerSetParams(s32 player, s32 tempoRatio, s32 pitch, s32 pan) {
    if (tempoRatio != -1) {
        NNS_SndPlayerSetTempoRatio(&g_SoundPlayerStates[player].handle, tempoRatio);
    }
    if (pitch != -1) {
        NNS_SndPlayerSetTrackPitch(&g_SoundPlayerStates[player].handle, SND_CHANNEL_MASK_ALL, pitch);
    }
    if (pan != -1) {
        NNS_SndPlayerSetTrackPan(&g_SoundPlayerStates[player].handle, SND_CHANNEL_MASK_ALL, pan);
    }
}

void GFL_SoundPlayerSetVolume(s32 player, u32 volume) {
    if (volume > SND_VOLUME_MAX) {
        volume = SND_VOLUME_MAX;
    }
    NNS_SndPlayerSetVolume(&g_SoundPlayerStates[player].handle, volume);
}

static void GFL_SoundThreadProc2(void *arg) {
    NNS_SndArcLoadSeqEx(*(u32 *)arg, NNS_SND_ARC_LOAD_SEQ | NNS_SND_ARC_LOAD_BANK, sSoundHeap);
}

static void GFL_SoundThreadProc1(void *arg) {
    NNS_SndArcLoadSeqEx(*(u32 *)arg, NNS_SND_ARC_LOAD_WAVE, sSoundHeap);
}

static void StartLoadThread(u32 seq, int kind) {
    sThreadSequence = seq;
    StopLoadThread();
    switch (kind) {
    case SND_THREAD_LOAD_SEQ:
        OS_CreateThread(&g_GFLSoundThread, GFL_SoundThreadProc2, &sThreadSequence, sThreadStack + NELEMS(sThreadStack),
                        SND_THREAD_STACK_SIZE, SND_THREAD_PRIORITY);
        break;
    case SND_THREAD_LOAD_WAVE:
        OS_CreateThread(&g_GFLSoundThread, GFL_SoundThreadProc1, &sThreadSequence, sThreadStack + NELEMS(sThreadStack),
                        SND_THREAD_STACK_SIZE, SND_THREAD_PRIORITY);
        break;
    }
    OS_WakeupThreadDirect(&g_GFLSoundThread);
    sThread = &g_GFLSoundThread;
}

static void StopLoadThread(void) {
    if (sThread != NULL && OS_IsThreadTerminated(&g_GFLSoundThread) == FALSE) {
        OS_DestroyThread(&g_GFLSoundThread);
        sThread = NULL;
    }
}

static BOOL IsLoadThreadDone(void) {
    if (sThread == NULL) {
        return TRUE;
    }
    return OS_IsThreadTerminated(&g_GFLSoundThread);
}

BOOL GFL_SoundBGMLoadStep(u32 seq, u32 *step, BOOL start) {
    if (start == TRUE) {
        StopBGM();
        StopLoadThread();
        *step = 0;
    } else {
        switch (*step) {
        case 0:
            NNS_SndArcSetLoadBlockSize(SND_LOAD_BLOCK_SIZE);
            StartLoadThread(seq, SND_THREAD_LOAD_SEQ);
            (*step)++;
            break;
        case 1:
            if (IsLoadThreadDone() == TRUE) {
                GFL_SoundBGMStack_SaveSequenceLevel();
                StartLoadThread(seq, SND_THREAD_LOAD_WAVE);
                (*step)++;
            } else {
                OS_Sleep(2);
            }
            break;
        case 2:
            if (IsLoadThreadDone() == TRUE) {
                NNS_SndArcSetLoadBlockSize(0);
                GFL_SoundBGMStack_SetLoadedSequence(seq);
                NNS_SndArcPlayerStartSeqEx(GFL_SoundBGMStack_GetHandle(), 0, -1, -1, seq);
                (*step)++;
                return TRUE;
            }
            OS_Sleep(2);
            break;
        }
    }
    return FALSE;
}

BOOL GFL_SoundBGMSetLoadedData(void *sequenceData, void *bankData, u32 seq) {
    const NNSSndArcSeqInfo *seqInfo = NNS_SndArcGetSeqInfo(seq);
    u32 sequenceFileId = seqInfo->fileId;
    const NNSSndArcBankInfo *bankInfo = NNS_SndArcGetBankInfo(seqInfo->param.bankNo);
    u32 bankFileId = bankInfo->fileId;
    int i;

    GFL_SoundBGMStack_SaveSequenceLevel();
    for (i = 0; i < NNS_SND_ARC_BANK_TO_WAVEARC_NUM; i++) {
        if (bankInfo->waveArcNo[i] != NNS_SND_ARC_INVALID_WAVEARC_NO) {
            if (NNS_SndArcLoadWaveArc(bankInfo->waveArcNo[i], sSoundHeap) == FALSE) {
                return FALSE;
            }
        }
    }
    NNS_SndArcSetFileAddress(bankFileId, bankData);
    NNS_SndArcSetFileAddress(sequenceFileId, sequenceData);
    GFL_SoundBGMStack_SetLoadedSequence(seq);
    return TRUE;
}

BOOL GFL_SoundReplaceWave(u16 waveArc, u16 index, const SNDWaveArc *srcWaveArc, u16 srcIndex) {
    const NNSSndArcWaveArcInfo *info = NNS_SndArcGetWaveArcInfo(waveArc);
    SNDWaveArc *loaded;

    if (info == NULL) {
        return FALSE;
    }
    loaded = (SNDWaveArc *)NNS_SndArcGetFileAddress(info->fileId);
    if (loaded == NULL) {
        return FALSE;
    }
    SND_SetWaveDataAddress(loaded, index, SND_GetWaveDataAddress(srcWaveArc, srcIndex));
    return TRUE;
}

void GFL_SoundBGMStartSequence(u16 seq) {
    NNS_SndArcPlayerStartSeq(GFL_SoundBGMStack_GetHandle(), seq);
}

void GFL_SoundBGMStopSequence(void) {
    NNS_SndPlayerStopSeq(GFL_SoundBGMStack_GetHandle(), 0);
    GFL_SoundBGMStack_FreeSequence();
}

// Clears the addresses of the files of bank 0x3f2 and sequence SEQ_BGM_SHINKA, as GFL_SoundBGMSetLoadedData sets them
// to data in memory
void GFL_SoundBGMClearLoadedData(void) {
    u32 bankFileId = NNS_SndArcGetBankInfo(0x3f2)->fileId;
    u32 sequenceFileId = NNS_SndArcGetSeqInfo(SEQ_BGM_SHINKA)->fileId;

    NNS_SndArcSetFileAddress(bankFileId, NULL);
    NNS_SndArcSetFileAddress(sequenceFileId, NULL);
}
