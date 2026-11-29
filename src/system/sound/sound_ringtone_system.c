// The ROM names this file ringtone_sys.c.
#include "types.h"
#include "constants/sound.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_ui.h"
#include "nnsys/snd.h"
#include "system/sound/sound_player_volume_fader.h"
#include "system/sound/sound_ringtone_system.h"
#include "system/sound/sound_system.h"

// The field sound system's ringtone. RingtoneSystem_Create is swan's (https://github.com/ds-pokemon-hacking/swan,
// GPL-3.0); the other names are ours

// The sound player the ringtone plays on
#define RINGTONE_PLAYER 4
// How long the ringtone rings, in frames
#define RINGTONE_DURATION 900

enum {
    RINGTONE_STATE_IDLE,
    RINGTONE_STATE_RINGING,
    RINGTONE_STATE_LID_CLOSED,
    RINGTONE_STATE_RINGING_LID_CLOSED,
    RINGTONE_STATE_COUNT,
};

enum {
    RINGTONE_EVENT_STOP,
    RINGTONE_EVENT_RING,
    RINGTONE_EVENT_LID_OPEN,
    RINGTONE_EVENT_LID_CLOSE,
    RINGTONE_EVENT_COUNT,
};

struct RingtoneSystem {
    u32 state;
    // Frames left to ring
    u16 timer;
    PlayerVolumeFader *fader;
};

static BOOL RingtoneSystem_UpdateTimer(RingtoneSystem *sys);
static void RingtoneSystem_OnLidClose(void *work);
static void RingtoneSystem_OnLidOpen(void *work);
static void RingtoneSystem_StartTone(RingtoneSystem *sys);
static void RingtoneSystem_StopTone(RingtoneSystem *sys);
static void RingtoneSystem_SetMuted(RingtoneSystem *sys, u8 muted);
static void RingtoneSystem_SendEvent(RingtoneSystem *sys, u8 event);
static void RingtoneSystem_UpdateState(RingtoneSystem *sys);

// The state each state goes to on each event
static const u8 sRingtoneStateTransitions[RINGTONE_STATE_COUNT][RINGTONE_EVENT_COUNT] = {
    [RINGTONE_STATE_IDLE] = { RINGTONE_STATE_IDLE, RINGTONE_STATE_RINGING, RINGTONE_STATE_IDLE,
                              RINGTONE_STATE_LID_CLOSED },
    [RINGTONE_STATE_RINGING] = { RINGTONE_STATE_IDLE, RINGTONE_STATE_RINGING, RINGTONE_STATE_RINGING,
                                 RINGTONE_STATE_RINGING_LID_CLOSED },
    [RINGTONE_STATE_LID_CLOSED] = { RINGTONE_STATE_LID_CLOSED, RINGTONE_STATE_RINGING_LID_CLOSED, RINGTONE_STATE_IDLE,
                                    RINGTONE_STATE_LID_CLOSED },
    [RINGTONE_STATE_RINGING_LID_CLOSED] = { RINGTONE_STATE_LID_CLOSED, RINGTONE_STATE_RINGING_LID_CLOSED,
                                            RINGTONE_STATE_RINGING, RINGTONE_STATE_RINGING_LID_CLOSED },
};

static RingtoneSystem *sRingtoneSystem;

RingtoneSystem *RingtoneSystem_Create(HeapID heapId, PlayerVolumeFader *fader) {
    RingtoneSystem *sys = GFL_HeapAllocate(heapId, sizeof(RingtoneSystem), TRUE, "ringtone_sys.c", 114);

    sys->timer = 0;
    sys->fader = fader;
    sRingtoneSystem = sys;
    RingtoneSystem_RestoreLidCallbacks();
    return sys;
}

void RingtoneSystem_Free(RingtoneSystem *sys) {
    GFL_HeapFree(sys);
}

void RingtoneSystem_Update(RingtoneSystem *sys) {
    RingtoneSystem_UpdateState(sys);
}

void RingtoneSystem_Ring(RingtoneSystem *sys) {
    RingtoneSystem_SendEvent(sys, RINGTONE_EVENT_RING);
}

void RingtoneSystem_Stop(RingtoneSystem *sys) {
    RingtoneSystem_SendEvent(sys, RINGTONE_EVENT_STOP);
}

void RingtoneSystem_RestoreLidCallbacks(void) {
    if (sRingtoneSystem != NULL) {
        GCTX_HIDSetLidCallbacks(RingtoneSystem_OnLidClose, RingtoneSystem_OnLidOpen, sRingtoneSystem);
    }
}

// Counts the ringtone down and keeps it playing; FALSE once it has rung its time
static BOOL RingtoneSystem_UpdateTimer(RingtoneSystem *sys) {
    if (sys->timer != 0) {
        sys->timer--;
    }
    if (sys->timer == 0) {
        if (GFL_SoundPlayerIsActive(RINGTONE_PLAYER) == TRUE) {
            GFL_SoundPlayerStop(RINGTONE_PLAYER);
        }
        return FALSE;
    }
    if (GFL_SoundPlayerIsActive(RINGTONE_PLAYER) == FALSE) {
        GFL_SEPlayKeepVol(SEQ_SE_SYS_35, RINGTONE_PLAYER);
    }
    return TRUE;
}

static void RingtoneSystem_OnLidClose(void *work) {
    RingtoneSystem_SendEvent(sRingtoneSystem, RINGTONE_EVENT_LID_CLOSE);
}

static void RingtoneSystem_OnLidOpen(void *work) {
    RingtoneSystem_SendEvent(sRingtoneSystem, RINGTONE_EVENT_LID_OPEN);
}

static void RingtoneSystem_StartTone(RingtoneSystem *sys) {
    if (GFL_SoundPlayerIsActive(RINGTONE_PLAYER) == FALSE) {
        GFL_SEPlayKeepVol(SEQ_SE_SYS_35, RINGTONE_PLAYER);
    }
    sys->timer = RINGTONE_DURATION;
}

static void RingtoneSystem_StopTone(RingtoneSystem *sys) {
    GFL_SoundPlayerStop(RINGTONE_PLAYER);
    sys->timer = 0;
}

// Silences sound players 1 to 4 and the field's BGM fader, or gives them their volume back
static void RingtoneSystem_SetMuted(RingtoneSystem *sys, u8 muted) {
    if (muted == TRUE) {
        NNS_SndPlayerSetPlayerVolume(1, 0);
        NNS_SndPlayerSetPlayerVolume(2, 0);
        NNS_SndPlayerSetPlayerVolume(3, 0);
        NNS_SndPlayerSetPlayerVolume(4, 0);
    } else {
        NNS_SndPlayerSetPlayerVolume(1, SND_VOLUME_MAX);
        NNS_SndPlayerSetPlayerVolume(2, SND_VOLUME_MAX);
        NNS_SndPlayerSetPlayerVolume(3, SND_VOLUME_MAX);
        NNS_SndPlayerSetPlayerVolume(4, SND_VOLUME_MAX);
    }
    PlayerVolumeFader_SetMuted(sys->fader, muted);
}

static void RingtoneSystem_SendEvent(RingtoneSystem *sys, u8 event) {
    u8 state = sRingtoneStateTransitions[sys->state][event];

    switch (state) {
    case RINGTONE_STATE_IDLE:
        NNS_SndSetMasterVolume(SND_VOLUME_MAX);
        RingtoneSystem_SetMuted(sys, FALSE);
        RingtoneSystem_StopTone(sys);
        break;
    case RINGTONE_STATE_RINGING:
        NNS_SndSetMasterVolume(SND_VOLUME_MAX);
        RingtoneSystem_SetMuted(sys, TRUE);
        RingtoneSystem_StartTone(sys);
        break;
    case RINGTONE_STATE_LID_CLOSED:
        NNS_SndSetMasterVolume(0);
        RingtoneSystem_StopTone(sys);
        break;
    case RINGTONE_STATE_RINGING_LID_CLOSED:
        NNS_SndSetMasterVolume(SND_VOLUME_MAX);
        RingtoneSystem_SetMuted(sys, TRUE);
        RingtoneSystem_StartTone(sys);
        break;
    }
    sys->state = state;
}

static void RingtoneSystem_UpdateState(RingtoneSystem *sys) {
    BOOL ringing = RingtoneSystem_UpdateTimer(sys);

    switch (sys->state) {
    case RINGTONE_STATE_IDLE:
        break;
    case RINGTONE_STATE_RINGING:
        if (!ringing) {
            RingtoneSystem_SendEvent(sys, RINGTONE_EVENT_STOP);
        }
        break;
    case RINGTONE_STATE_LID_CLOSED:
        break;
    case RINGTONE_STATE_RINGING_LID_CLOSED:
        if (!ringing) {
            RingtoneSystem_SendEvent(sys, RINGTONE_EVENT_STOP);
        }
        break;
    }
}
