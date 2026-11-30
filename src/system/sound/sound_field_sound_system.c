// The ROM names this file field_sound_system.c.
#include "types.h"
#include "constants/sound.h"
#include "field/field_ambience.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "nnsys/snd.h"
#include "system/game/game_data.h"
#include "system/sound/sound_field_sound.h"
#include "system/sound/sound_player_volume_fader.h"
#include "system/sound/sound_ringtone_system.h"
#include "system/sound/sound_system.h"

// The field's sound system: a queue of BGM requests (fades, a push and pop of one BGM, changes) run by a state machine,
// the ambient sound effects, the player volume fader and the ringtone. Names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0), except FieldSound_IsSongListed,
// FieldSound_IsSequenceDataLoaded, FieldSound_CanPlaySequenceWhileLoading, FieldSound_GetLastQueuedCommand,
// FieldSound_SetCommandFadeIn and the other FieldSound_SetCommand<Kind> functions (FieldSound_SetCommand is swan's),
// FieldSound_IsBGMChanging, FieldSound_IsPopDone, FieldSound_RingRingtone, FieldSound_StopRingtone and
// FIELD_SOUND_STATE_ALLOWS_COMMAND. The state values are swan's; the type names follow the repo's FieldSound (swan's
// FieldSoundSystem), and the field names and size macros are ours

#define FIELD_SOUND_REQUEST_MAX 10
#define FIELD_SOUND_BGM_STACK_MAX 1
#define FIELD_SOUND_AMBIENCE_PLAYER_MAX 2
#define FIELD_SOUND_AMBIENCE_NONE 0xffff
#define FIELD_SOUND_COMMAND_MAX 8

typedef enum {
    FIELD_SOUND_STATE_INIT,
    FIELD_SOUND_STATE_PLAYING,
    FIELD_SOUND_STATE_IDLE,
    FIELD_SOUND_STATE_FADING_OUT,
    FIELD_SOUND_STATE_FADING_IN,
    FIELD_SOUND_STATE_PUSHING,
    FIELD_SOUND_STATE_POPPING,
    FIELD_SOUND_STATE_POPPED,
    FIELD_SOUND_STATE_CHANGING_OUT,
    FIELD_SOUND_STATE_CHANGING_IN,
    FIELD_SOUND_STATE_CHANGED,
    FIELD_SOUND_STATE_PUSHING_POSTPONED,
    FIELD_SOUND_STATE_PUSHED_POSTPONED,
    FIELD_SOUND_STATE_PREPARING,
    FIELD_SOUND_STATE_PREPARED,
    FIELD_SOUND_STATE_COUNT,
} FieldSoundState;

typedef struct {
    FieldSoundCommand command;
    u32 bgm;
    u16 fadeOutFrames;
    u16 fadeInFrames;
} FieldSoundRequest;

struct FieldSound {
    GameData *gameData;
    FieldSoundState state;
    u32 currentBGM;
    u32 nextBGM;
    // The BGM whose data is loading for a change
    u32 loadingBGM;
    u32 loadStep;
    u16 fadeInFrames;
    u16 fadeOutFrames;
    FieldSoundCommand command;
    int bgmStackCount;
    u32 bgmStack[FIELD_SOUND_BGM_STACK_MAX];
    FieldSoundRequest requests[FIELD_SOUND_REQUEST_MAX];
    u8 requestHead;
    u8 requestTail;
    PlayerVolumeFader *volumeFader;
    RingtoneSystem *ringtone;
    // The looped ambient sound and its volume on players 1 and 2
    u16 ambienceSE[FIELD_SOUND_AMBIENCE_PLAYER_MAX];
    u16 ambienceVolume[FIELD_SOUND_AMBIENCE_PLAYER_MAX];
    u32 ambienceStopFlags;
};

typedef void (*FieldSoundFunction)(FieldSound *fieldSound);

static BOOL FieldSound_IsSongListed(u32 seq);
static BOOL FieldSound_IsSequenceDataLoaded(u32 seq);
static BOOL FieldSound_CanPlaySequenceWhileLoading(u32 seq);
static void FieldSound_Reset(FieldSound *fieldSound, GameData *gameData);
static void FieldSound_ReleaseCore(FieldSound *fieldSound, GameData *gameData);
static void FieldSound_UpdateCommand(FieldSound *fieldSound);
static FieldSoundRequest *FieldSound_GetQueuedCommand(FieldSound *fieldSound);
static FieldSoundRequest *FieldSound_GetLastQueuedCommand(FieldSound *fieldSound);
static BOOL FieldSound_HasQueuedCommand(FieldSound *fieldSound);
static u8 FieldSound_GetCommandCountByID(const FieldSound *fieldSound, FieldSoundCommand command);
static void FieldSound_SendRequestCore(FieldSound *fieldSound, const FieldSoundRequest *request);
static BOOL FieldSound_IsCommandSuccessionPermitted(FieldSound *fieldSound, FieldSoundCommand command);
static void FieldSound_NextCommand(FieldSound *fieldSound);
static void FieldSound_SetCommand(FieldSound *fieldSound, const FieldSoundRequest *request);
static void FieldSound_SetCommandFadeIn(FieldSound *fieldSound, u16 fadeInFrames);
static void FieldSound_SetCommandFadeOut(FieldSound *fieldSound, u16 fadeOutFrames);
static void FieldSound_SetCommandPush(FieldSound *fieldSound, u16 fadeOutFrames);
static void FieldSound_SetCommandPop(FieldSound *fieldSound, u16 fadeOutFrames, u16 fadeInFrames);
static void FieldSound_SetCommandChange(FieldSound *fieldSound, u32 bgm, u16 fadeOutFrames, u16 fadeInFrames);
static void FieldSound_SetCommandPrepare(FieldSound *fieldSound, u32 bgm, u16 fadeOutFrames);
static void FieldSound_SetCommandPlay(FieldSound *fieldSound, u16 bgm);
static BOOL FieldSound_IsCommandPermitted(FieldSound *fieldSound, FieldSoundCommand command);
static void FieldSound_Control_Init(FieldSound *fieldSound);
static void FieldSound_Control_Playing(FieldSound *fieldSound);
static void FieldSound_Control_Idle(FieldSound *fieldSound);
static void FieldSound_Control_FadeOut(FieldSound *fieldSound);
static void FieldSound_Control_FadeIn(FieldSound *fieldSound);
static void FieldSound_Control_Push(FieldSound *fieldSound);
static void FieldSound_Control_Pop(FieldSound *fieldSound);
static void FieldSound_Control_PopFinish(FieldSound *fieldSound);
static void FieldSound_Control_ChangeOut(FieldSound *fieldSound);
static void FieldSound_Control_ChangeIn(FieldSound *fieldSound);
static void FieldSound_Control_ChangeFinish(FieldSound *fieldSound);
static void FieldSound_Control_PostponedPush(FieldSound *fieldSound);
static void FieldSound_Control_PostponedPushFinish(FieldSound *fieldSound);
static void FieldSound_Control_Prepare(FieldSound *fieldSound);
static void FieldSound_Control_PrepareFinish(FieldSound *fieldSound);
static void FieldSound_Exec_Init(FieldSound *fieldSound);
static void FieldSound_Exec_Playing(FieldSound *fieldSound);
static void FieldSound_Exec_Idle(FieldSound *fieldSound);
static void FieldSound_Exec_FadeOut(FieldSound *fieldSound);
static void FieldSound_Exec_FadeIn(FieldSound *fieldSound);
static void FieldSound_Exec_Push(FieldSound *fieldSound);
static void FieldSound_Exec_Pop(FieldSound *fieldSound);
static void FieldSound_Exec_PopFinish(FieldSound *fieldSound);
static void FieldSound_Exec_ChangeOut(FieldSound *fieldSound);
static void FieldSound_Exec_ChangeIn(FieldSound *fieldSound);
static void FieldSound_Exec_ChangeFinish(FieldSound *fieldSound);
static void FieldSound_Exec_PostponedPush(FieldSound *fieldSound);
static void FieldSound_Exec_PostponedPushFinish(FieldSound *fieldSound);
static void FieldSound_Exec_Prepare(FieldSound *fieldSound);
static void FieldSound_Exec_PrepareFinish(FieldSound *fieldSound);
static void FieldSound_SetState(FieldSound *fieldSound, FieldSoundState state);
static void FieldSound_FinishCommandCore(FieldSound *fieldSound);
static void FieldSound_DiscardCommand(FieldSound *fieldSound);
static void FieldSound_FinishCommand(FieldSound *fieldSound);
static void FieldSound_CommandFadeIn(FieldSound *fieldSound);
static void FieldSound_CommandFadeOut(FieldSound *fieldSound);
static void FieldSound_BGMPush(FieldSound *fieldSound);
static void FieldSound_BGMPop(FieldSound *fieldSound);
static BOOL FieldSound_BGMChangeOut(FieldSound *fieldSound);
static BOOL FieldSound_BGMChangeIn(FieldSound *fieldSound);
static void FieldSound_CommandBGMPlay(FieldSound *fieldSound);
static BOOL FieldSound_CheckEventsPaused(FieldSound *fieldSound);

// Whether a command may follow another in the queue, by the earlier command
static const u8 FIELD_SOUND_COMMAND_ALLOWS_SUCCESSOR[FIELD_SOUND_COMMAND_MAX][FIELD_SOUND_COMMAND_MAX] = {
    [FIELD_SOUND_COMMAND_NULL] = { 0, 0, 0, 0, 0, 0, 0, 0 }, [FIELD_SOUND_FADE_IN] = { 0, 1, 1, 1, 1, 1, 1, 1 },
    [FIELD_SOUND_FADE_OUT] = { 0, 1, 0, 0, 0, 0, 0, 1 },     [FIELD_SOUND_BGM_PUSH] = { 0, 0, 0, 0, 1, 1, 1, 1 },
    [FIELD_SOUND_BGM_POP] = { 0, 1, 1, 1, 1, 1, 1, 1 },      [FIELD_SOUND_BGM_CHANGE] = { 0, 1, 1, 1, 1, 1, 1, 1 },
    [FIELD_SOUND_BGM_PREPARE] = { 0, 1, 0, 0, 0, 0, 0, 1 },  [FIELD_SOUND_BGM_PLAY] = { 0, 1, 1, 1, 1, 1, 1, 1 },
};

// The sequences that may play while the sound thread loads, when their data is in memory
static const u16 sSongList[] = {
    SEQ_SE_MESSAGE,  SEQ_SE_SELECT1, SEQ_SE_SELECT2, SEQ_SE_SELECT4, SEQ_SE_DECIDE1, SEQ_SE_DECIDE2, SEQ_SE_DECIDE3,
    SEQ_SE_CANCEL1,  SEQ_SE_CANCEL2, SEQ_SE_CANCEL3, SEQ_SE_OPEN1,   SEQ_SE_CLOSE1,  SEQ_SE_BEEP,    SEQ_SE_DANSA,
    SEQ_SE_WALL_HIT, SEQ_SE_BICYCLE, SEQ_SE_FLD_07,  SEQ_SE_FLD_08,  SEQ_SE_FLD_09,  SEQ_SE_FLD_10,  SEQ_SE_FLD_11,
    SEQ_SE_FLD_12,   SEQ_SE_FLD_13,  SEQ_SE_FLD_14,  SEQ_SE_FLD_31,  SEQ_SE_FLD_32,  SEQ_SE_FLD_49,  SEQ_SE_FLD_84,
    SEQ_SE_FLD_85,   SEQ_SE_FLD_91,  SEQ_SE_FLD_120, SEQ_SE_FLD_122, SEQ_SE_SYS_35,  SEQ_SE_MSCL_07, SEQ_SE_SYS_11,
    SEQ_SE_SYS_79,   SEQ_SE_SYS_100,
};

// Whether a state starts a command
static const u8 FIELD_SOUND_STATE_ALLOWS_COMMAND[FIELD_SOUND_STATE_COUNT][FIELD_SOUND_COMMAND_MAX] = {
    [FIELD_SOUND_STATE_INIT] = { 0, 0, 0, 0, 1, 1, 1, 1 },
    [FIELD_SOUND_STATE_PLAYING] = { 0, 1, 1, 1, 1, 1, 1, 1 },
    [FIELD_SOUND_STATE_IDLE] = { 0, 1, 0, 0, 0, 0, 0, 1 },
    [FIELD_SOUND_STATE_FADING_OUT] = { 0, 0, 0, 0, 0, 0, 0, 0 },
    [FIELD_SOUND_STATE_FADING_IN] = { 0, 0, 0, 0, 0, 0, 0, 0 },
    [FIELD_SOUND_STATE_PUSHING] = { 0, 0, 0, 0, 0, 0, 0, 0 },
    [FIELD_SOUND_STATE_POPPING] = { 0, 0, 0, 0, 0, 0, 0, 0 },
    [FIELD_SOUND_STATE_POPPED] = { 0, 0, 0, 0, 0, 0, 0, 0 },
    [FIELD_SOUND_STATE_CHANGING_OUT] = { 0, 0, 0, 1, 0, 1, 0, 0 },
    [FIELD_SOUND_STATE_CHANGING_IN] = { 0, 0, 0, 1, 0, 1, 0, 0 },
    [FIELD_SOUND_STATE_CHANGED] = { 0, 0, 0, 0, 0, 1, 0, 0 },
    [FIELD_SOUND_STATE_PUSHING_POSTPONED] = { 0, 0, 0, 0, 0, 0, 0, 0 },
    [FIELD_SOUND_STATE_PUSHED_POSTPONED] = { 0, 0, 0, 0, 0, 0, 0, 0 },
    [FIELD_SOUND_STATE_PREPARING] = { 0, 0, 0, 0, 0, 0, 0, 0 },
    [FIELD_SOUND_STATE_PREPARED] = { 0, 0, 0, 0, 0, 0, 0, 0 },
};

static FieldSoundFunction FIELD_SOUND_EXEC_FUNCS[FIELD_SOUND_STATE_COUNT] = {
    FieldSound_Exec_Init,
    FieldSound_Exec_Playing,
    FieldSound_Exec_Idle,
    FieldSound_Exec_FadeOut,
    FieldSound_Exec_FadeIn,
    FieldSound_Exec_Push,
    FieldSound_Exec_Pop,
    FieldSound_Exec_PopFinish,
    FieldSound_Exec_ChangeOut,
    FieldSound_Exec_ChangeIn,
    FieldSound_Exec_ChangeFinish,
    FieldSound_Exec_PostponedPush,
    FieldSound_Exec_PostponedPushFinish,
    FieldSound_Exec_Prepare,
    FieldSound_Exec_PrepareFinish,
};

static FieldSoundFunction FIELD_SOUND_CONTROL_FUNCS[FIELD_SOUND_STATE_COUNT] = {
    FieldSound_Control_Init,
    FieldSound_Control_Playing,
    FieldSound_Control_Idle,
    FieldSound_Control_FadeOut,
    FieldSound_Control_FadeIn,
    FieldSound_Control_Push,
    FieldSound_Control_Pop,
    FieldSound_Control_PopFinish,
    FieldSound_Control_ChangeOut,
    FieldSound_Control_ChangeIn,
    FieldSound_Control_ChangeFinish,
    FieldSound_Control_PostponedPush,
    FieldSound_Control_PostponedPushFinish,
    FieldSound_Control_Prepare,
    FieldSound_Control_PrepareFinish,
};

FieldSound *FieldSound_Create(GameData *gameData, HeapID heapId) {
    FieldSound *fieldSound = GFL_HeapAllocate(heapId, sizeof(FieldSound), TRUE, "field_sound_system.c", 331);

    FieldSound_Reset(fieldSound, gameData);
    fieldSound->volumeFader = PlayerVolumeFader_Create(heapId, 0);
    fieldSound->ringtone = RingtoneSystem_Create(heapId, fieldSound->volumeFader);
    GFL_SoundSetSequenceVerifyCallback(FieldSound_CanPlaySequenceWhileLoading);
    return fieldSound;
}

void FieldSound_Free(FieldSound *fieldSound) {
    GFL_SoundSetSequenceVerifyCallback(NULL);
    RingtoneSystem_Free(fieldSound->ringtone);
    PlayerVolumeFader_Free(fieldSound->volumeFader);
    GFL_HeapFree(fieldSound);
}

u32 FieldSound_BGMGetStackIndex(FieldSound *fieldSound) {
    int index = fieldSound->bgmStackCount;
    FieldSoundCommand command;

    index += FieldSound_GetCommandCountByID(fieldSound, FIELD_SOUND_BGM_PUSH);
    index -= FieldSound_GetCommandCountByID(fieldSound, FIELD_SOUND_BGM_POP);

    command = fieldSound->command;
    if (command == FIELD_SOUND_BGM_PUSH &&
        (fieldSound->state == FIELD_SOUND_STATE_PUSHING || fieldSound->state == FIELD_SOUND_STATE_PUSHING_POSTPONED ||
         fieldSound->state == FIELD_SOUND_STATE_PUSHED_POSTPONED)) {
        index++;
    }
    if (command == FIELD_SOUND_BGM_POP && fieldSound->state == FIELD_SOUND_STATE_POPPING) {
        index--;
    }
    return index;
}

u32 FieldSound_GetNowBGM(const FieldSound *fieldSound) {
    u32 stack[FIELD_SOUND_BGM_STACK_MAX];
    u32 bgm = fieldSound->currentBGM;
    int depth;
    int i;
    int pos;

    if (fieldSound->nextBGM != 0) {
        bgm = fieldSound->nextBGM;
    }
    if (fieldSound->loadingBGM != 0) {
        bgm = fieldSound->loadingBGM;
    }

    depth = fieldSound->bgmStackCount;
    pos = fieldSound->requestHead;
    for (i = 0; i < depth; i++) {
        stack[i] = fieldSound->bgmStack[i];
    }

    for (; pos != fieldSound->requestTail; pos = (pos + 1) % FIELD_SOUND_REQUEST_MAX) {
        const FieldSoundRequest *request = &fieldSound->requests[pos];

        if (request->command == FIELD_SOUND_BGM_PUSH) {
            stack[depth++] = bgm;
        } else if (request->command == FIELD_SOUND_BGM_POP) {
            bgm = stack[--depth];
        } else if (request->command == FIELD_SOUND_BGM_CHANGE || request->command == FIELD_SOUND_BGM_PREPARE ||
                   request->command == FIELD_SOUND_BGM_PLAY) {
            bgm = request->bgm;
        }
    }
    return bgm;
}

BOOL FieldSound_IsBGMChanging(FieldSound *fieldSound) {
    FieldSoundState state = fieldSound->state;

    if (state == FIELD_SOUND_STATE_FADING_IN || state == FIELD_SOUND_STATE_FADING_OUT ||
        state == FIELD_SOUND_STATE_POPPING || state == FIELD_SOUND_STATE_POPPED || state == FIELD_SOUND_STATE_PUSHING ||
        state == FIELD_SOUND_STATE_CHANGING_OUT || state == FIELD_SOUND_STATE_CHANGED ||
        state == FIELD_SOUND_STATE_PUSHING_POSTPONED || state == FIELD_SOUND_STATE_PREPARING) {
        return TRUE;
    }
    return FALSE;
}

BOOL FieldSound_IsBusy(FieldSound *fieldSound) {
    if (!FieldSound_HasQueuedCommand(fieldSound) && fieldSound->command == FIELD_SOUND_COMMAND_NULL) {
        return FALSE;
    }
    return TRUE;
}

BOOL FieldSound_IsPopDone(FieldSound *fieldSound) {
    if (fieldSound->command == FIELD_SOUND_BGM_POP && fieldSound->state == FIELD_SOUND_STATE_POPPING) {
        return FALSE;
    }
    if (FieldSound_GetCommandCountByID(fieldSound, FIELD_SOUND_BGM_POP) != 0) {
        return FALSE;
    }
    return TRUE;
}

void FieldSound_SendRequest(FieldSound *fieldSound, FieldSoundCommand command, u32 bgm, u16 fadeOutFrames,
                            u16 fadeInFrames) {
    FieldSoundRequest request;

    request.command = command;
    request.bgm = bgm;
    request.fadeOutFrames = fadeOutFrames;
    request.fadeInFrames = fadeInFrames;
    FieldSound_SendRequestCore(fieldSound, &request);
}

void FieldSound_Update(FieldSound *fieldSound) {
    FieldSound_UpdateCommand(fieldSound);
    FIELD_SOUND_CONTROL_FUNCS[fieldSound->state](fieldSound);
    FIELD_SOUND_EXEC_FUNCS[fieldSound->state](fieldSound);
    RingtoneSystem_Update(fieldSound->ringtone);
    PlayerVolumeFader_Update(fieldSound->volumeFader);
}

void FieldSound_Release(FieldSound *fieldSound, GameData *gameData) {
    FieldSound_ReleaseCore(fieldSound, gameData);
}

void FieldSound_SetPlayerVolumeFade(FieldSound *fieldSound, u8 volume, u8 duration) {
    PlayerVolumeFader_SetFade(fieldSound->volumeFader, volume, duration);
}

void FieldSound_RingRingtone(FieldSound *fieldSound) {
    RingtoneSystem_Ring(fieldSound->ringtone);
}

void FieldSound_StopRingtone(FieldSound *fieldSound) {
    RingtoneSystem_Stop(fieldSound->ringtone);
}

void FieldSound_PlayAmbience(FieldSound *fieldSound, u32 se) {
    if (!FieldAmbience_CheckSoundID(se)) {
        GFL_SoundSEPlay(se);
        return;
    }

    if (FieldAmbience_IsLooped(se)) {
        int index = GFL_SoundSequenceGetPlayerIndex(se) - 1;

        fieldSound->ambienceSE[index] = se;
        fieldSound->ambienceVolume[index] = FIELD_SOUND_AMBIENCE_VOLUME_DEFAULT;
    }
    if (fieldSound->ambienceStopFlags == 0) {
        GFL_SoundSEPlay(se);
    }
}

void FieldSound_PlayAmbienceEx(FieldSound *fieldSound, u32 se, u32 volume) {
    if (!FieldAmbience_CheckSoundID(se)) {
        GFL_SoundSEPlay(se);
        return;
    }

    if (FieldAmbience_IsLooped(se)) {
        int index = GFL_SoundSequenceGetPlayerIndex(se) - 1;

        fieldSound->ambienceSE[index] = se;
        fieldSound->ambienceVolume[index] = volume;
    }
    if (fieldSound->ambienceStopFlags == 0) {
        GFL_SoundSEPlayEx(se, volume);
    }
}

void FieldSound_SetAmbienceVolume(FieldSound *fieldSound, u32 se, u16 volume) {
    int i;

    if (!FieldAmbience_CheckSoundID(se)) {
        return;
    }

    for (i = 0; i < FIELD_SOUND_AMBIENCE_PLAYER_MAX; i++) {
        if (se == fieldSound->ambienceSE[i]) {
            GFL_SoundPlayerSetVolume(i + 1, volume);
            fieldSound->ambienceVolume[i] = volume;
            return;
        }
    }
}

void FieldSound_StopAmbience(FieldSound *fieldSound, u32 se) {
    int player = GFL_SoundSequenceGetPlayerIndex(se);

    if (!FieldAmbience_CheckSoundID(se)) {
        GFL_SoundPlayerStop(player);
        return;
    }

    if (FieldAmbience_IsLooped(se) && se == fieldSound->ambienceSE[player - 1]) {
        fieldSound->ambienceSE[player - 1] = FIELD_SOUND_AMBIENCE_NONE;
        fieldSound->ambienceVolume[player - 1] = FIELD_SOUND_AMBIENCE_VOLUME_DEFAULT;
    }
    GFL_SoundPlayerStop(player);
}

void FieldSound_StopAmbienceAll(FieldSound *fieldSound, u32 flags) {
    int i;

    if (fieldSound->ambienceStopFlags == 0) {
        for (i = 0; i < FIELD_SOUND_AMBIENCE_PLAYER_MAX; i++) {
            if (fieldSound->ambienceSE[i] != FIELD_SOUND_AMBIENCE_NONE) {
                GFL_SoundPlayerStop(i + 1);
            }
        }
    }
    fieldSound->ambienceStopFlags |= flags;
}

void FieldSound_ResumeAmbience(FieldSound *fieldSound, u32 flags) {
    int i;

    if (!(fieldSound->ambienceStopFlags & flags)) {
        return;
    }

    fieldSound->ambienceStopFlags &= ~flags;
    if (fieldSound->ambienceStopFlags != 0) {
        return;
    }

    for (i = 0; i < FIELD_SOUND_AMBIENCE_PLAYER_MAX; i++) {
        if (fieldSound->ambienceSE[i] != FIELD_SOUND_AMBIENCE_NONE) {
            if (fieldSound->ambienceVolume[i] == FIELD_SOUND_AMBIENCE_VOLUME_DEFAULT) {
                GFL_SoundSEPlay(fieldSound->ambienceSE[i]);
            } else {
                GFL_SoundSEPlayEx(fieldSound->ambienceSE[i], fieldSound->ambienceVolume[i]);
            }
        }
    }
}

static BOOL FieldSound_IsSongListed(u32 seq) {
    u32 i;

    for (i = 0; i < NELEMS(sSongList); i++) {
        if (seq == sSongList[i]) {
            return TRUE;
        }
    }
    return FALSE;
}

static BOOL FieldSound_IsSequenceDataLoaded(u32 seq) {
    int i;
    const NNSSndArcSeqInfo *seqInfo = NNS_SndArcGetSeqInfo(seq);
    const NNSSndArcBankInfo *bankInfo;

    if (NNS_SndArcGetFileAddress(seqInfo->fileId) == NULL) {
        return FALSE;
    }

    bankInfo = NNS_SndArcGetBankInfo(seqInfo->param.bankNo);
    if (NNS_SndArcGetFileAddress(bankInfo->fileId) == NULL) {
        return FALSE;
    }

    for (i = 0; i < NNS_SND_ARC_BANK_TO_WAVEARC_NUM; i++) {
        if (bankInfo->waveArcNo[i] != NNS_SND_ARC_INVALID_WAVEARC_NO) {
            if (NNS_SndArcGetFileAddress(NNS_SndArcGetWaveArcInfo(bankInfo->waveArcNo[i])->fileId) == NULL) {
                return FALSE;
            }
        }
    }
    return TRUE;
}

static BOOL FieldSound_CanPlaySequenceWhileLoading(u32 seq) {
    if (!FieldSound_IsSongListed(seq)) {
        return FALSE;
    }
    if (FieldSound_IsSequenceDataLoaded(seq)) {
        return TRUE;
    }
    return FALSE;
}

static void FieldSound_Reset(FieldSound *fieldSound, GameData *gameData) {
    int i;

    fieldSound->gameData = gameData;
    fieldSound->state = FIELD_SOUND_STATE_INIT;
    fieldSound->command = FIELD_SOUND_COMMAND_NULL;
    fieldSound->currentBGM = 0;
    fieldSound->nextBGM = 0;
    fieldSound->loadingBGM = 0;
    fieldSound->loadStep = 0;
    fieldSound->fadeInFrames = 0;
    fieldSound->fadeOutFrames = 0;
    fieldSound->bgmStackCount = 0;
    for (i = 0; i < FIELD_SOUND_BGM_STACK_MAX; i++) {
        fieldSound->bgmStack[i] = 0;
    }
    for (i = 0; i < FIELD_SOUND_REQUEST_MAX; i++) {
        fieldSound->requests[i].command = FIELD_SOUND_COMMAND_NULL;
    }
    fieldSound->requestHead = 0;
    fieldSound->requestTail = 0;
    for (i = 0; i < FIELD_SOUND_AMBIENCE_PLAYER_MAX; i++) {
        fieldSound->ambienceSE[i] = FIELD_SOUND_AMBIENCE_NONE;
    }
    fieldSound->ambienceStopFlags = 0;
}

static void FieldSound_ReleaseCore(FieldSound *fieldSound, GameData *gameData) {
    while (fieldSound->bgmStackCount != 0) {
        FieldSound_BGMPop(fieldSound);
    }
    GFL_SoundBGMStopImmediate();
    FieldSound_Reset(fieldSound, gameData);
}

static void FieldSound_UpdateCommand(FieldSound *fieldSound) {
    FieldSoundRequest *request = FieldSound_GetQueuedCommand(fieldSound);

    if (FieldSound_IsCommandPermitted(fieldSound, request->command)) {
        FieldSound_SetCommand(fieldSound, request);
        FieldSound_NextCommand(fieldSound);
    }
}

static FieldSoundRequest *FieldSound_GetQueuedCommand(FieldSound *fieldSound) {
    return &fieldSound->requests[fieldSound->requestHead];
}

static FieldSoundRequest *FieldSound_GetLastQueuedCommand(FieldSound *fieldSound) {
    int pos;

    if (FieldSound_HasQueuedCommand(fieldSound) == FALSE) {
        pos = fieldSound->requestHead;
    } else {
        pos = (fieldSound->requestTail + FIELD_SOUND_REQUEST_MAX - 1) % FIELD_SOUND_REQUEST_MAX;
    }
    return &fieldSound->requests[pos];
}

static BOOL FieldSound_HasQueuedCommand(FieldSound *fieldSound) {
    if (FieldSound_GetQueuedCommand(fieldSound)->command != FIELD_SOUND_COMMAND_NULL) {
        return TRUE;
    }
    return FALSE;
}

static u8 FieldSound_GetCommandCountByID(const FieldSound *fieldSound, FieldSoundCommand command) {
    int count = 0;
    int pos;

    for (pos = fieldSound->requestHead; pos != fieldSound->requestTail; pos = (pos + 1) % FIELD_SOUND_REQUEST_MAX) {
        if (command == fieldSound->requests[pos].command) {
            count++;
        }
    }
    return count;
}

static void FieldSound_SendRequestCore(FieldSound *fieldSound, const FieldSoundRequest *request) {
    int tail = fieldSound->requestTail;

    if (!FieldSound_IsCommandSuccessionPermitted(fieldSound, request->command)) {
        return;
    }
    if (fieldSound->requests[tail].command != FIELD_SOUND_COMMAND_NULL) {
        return;
    }

    fieldSound->requests[tail] = *request;
    fieldSound->requestTail = (tail + 1) % FIELD_SOUND_REQUEST_MAX;
}

static BOOL FieldSound_IsCommandSuccessionPermitted(FieldSound *fieldSound, FieldSoundCommand command) {
    FieldSoundRequest *last = FieldSound_GetLastQueuedCommand(fieldSound);

    if (last->command != FIELD_SOUND_COMMAND_NULL) {
        return FIELD_SOUND_COMMAND_ALLOWS_SUCCESSOR[last->command][command];
    }
    if (fieldSound->command != FIELD_SOUND_COMMAND_NULL) {
        return FIELD_SOUND_COMMAND_ALLOWS_SUCCESSOR[fieldSound->command][command];
    }
    return FieldSound_IsCommandPermitted(fieldSound, command);
}

static void FieldSound_NextCommand(FieldSound *fieldSound) {
    int head = fieldSound->requestHead;

    if (FieldSound_HasQueuedCommand(fieldSound)) {
        fieldSound->requests[head].command = FIELD_SOUND_COMMAND_NULL;
        fieldSound->requestHead = (head + 1) % FIELD_SOUND_REQUEST_MAX;
    }
}

static void FieldSound_SetCommand(FieldSound *fieldSound, const FieldSoundRequest *request) {
    switch (request->command) {
    case FIELD_SOUND_FADE_IN:
        FieldSound_SetCommandFadeIn(fieldSound, request->fadeInFrames);
        break;
    case FIELD_SOUND_FADE_OUT:
        FieldSound_SetCommandFadeOut(fieldSound, request->fadeOutFrames);
        break;
    case FIELD_SOUND_BGM_PUSH:
        FieldSound_SetCommandPush(fieldSound, request->fadeOutFrames);
        break;
    case FIELD_SOUND_BGM_POP:
        FieldSound_SetCommandPop(fieldSound, request->fadeOutFrames, request->fadeInFrames);
        break;
    case FIELD_SOUND_BGM_CHANGE:
        FieldSound_SetCommandChange(fieldSound, request->bgm, request->fadeOutFrames, request->fadeInFrames);
        break;
    case FIELD_SOUND_BGM_PREPARE:
        FieldSound_SetCommandPrepare(fieldSound, request->bgm, request->fadeOutFrames);
        break;
    case FIELD_SOUND_BGM_PLAY:
        FieldSound_SetCommandPlay(fieldSound, request->bgm);
        break;
    }
}

static void FieldSound_SetCommandFadeIn(FieldSound *fieldSound, u16 fadeInFrames) {
    if (FieldSound_IsCommandPermitted(fieldSound, FIELD_SOUND_FADE_IN)) {
        fieldSound->command = FIELD_SOUND_FADE_IN;
        fieldSound->fadeInFrames = fadeInFrames;
    }
}

static void FieldSound_SetCommandFadeOut(FieldSound *fieldSound, u16 fadeOutFrames) {
    if (FieldSound_IsCommandPermitted(fieldSound, FIELD_SOUND_FADE_OUT)) {
        fieldSound->command = FIELD_SOUND_FADE_OUT;
        fieldSound->fadeOutFrames = fadeOutFrames;
    }
}

static void FieldSound_SetCommandPush(FieldSound *fieldSound, u16 fadeOutFrames) {
    if (FieldSound_IsCommandPermitted(fieldSound, FIELD_SOUND_BGM_PUSH)) {
        fieldSound->command = FIELD_SOUND_BGM_PUSH;
        fieldSound->fadeOutFrames = fadeOutFrames;
    }
}

static void FieldSound_SetCommandPop(FieldSound *fieldSound, u16 fadeOutFrames, u16 fadeInFrames) {
    if (FieldSound_IsCommandPermitted(fieldSound, FIELD_SOUND_BGM_POP)) {
        fieldSound->command = FIELD_SOUND_BGM_POP;
        fieldSound->fadeInFrames = fadeInFrames;
        fieldSound->fadeOutFrames = fadeOutFrames;
    }
}

static void FieldSound_SetCommandChange(FieldSound *fieldSound, u32 bgm, u16 fadeOutFrames, u16 fadeInFrames) {
    if (FieldSound_IsCommandPermitted(fieldSound, FIELD_SOUND_BGM_CHANGE)) {
        fieldSound->command = FIELD_SOUND_BGM_CHANGE;
        fieldSound->nextBGM = bgm;
        fieldSound->fadeInFrames = fadeInFrames;
        fieldSound->fadeOutFrames = fadeOutFrames;
    }
}

static void FieldSound_SetCommandPrepare(FieldSound *fieldSound, u32 bgm, u16 fadeOutFrames) {
    if (FieldSound_IsCommandPermitted(fieldSound, FIELD_SOUND_BGM_PREPARE)) {
        fieldSound->command = FIELD_SOUND_BGM_PREPARE;
        fieldSound->nextBGM = bgm;
        fieldSound->fadeOutFrames = fadeOutFrames;
    }
}

static void FieldSound_SetCommandPlay(FieldSound *fieldSound, u16 bgm) {
    if (FieldSound_IsCommandPermitted(fieldSound, FIELD_SOUND_BGM_PLAY)) {
        fieldSound->command = FIELD_SOUND_BGM_PLAY;
        fieldSound->nextBGM = bgm;
    }
}

static BOOL FieldSound_IsCommandPermitted(FieldSound *fieldSound, FieldSoundCommand command) {
    return FIELD_SOUND_STATE_ALLOWS_COMMAND[fieldSound->state][command];
}

static void FieldSound_Control_Init(FieldSound *fieldSound) {
    switch (fieldSound->command) {
    case FIELD_SOUND_BGM_POP:
        FieldSound_BGMPop(fieldSound);
        FieldSound_CommandFadeIn(fieldSound);
        FieldSound_SetState(fieldSound, FIELD_SOUND_STATE_POPPED);
        break;
    case FIELD_SOUND_BGM_CHANGE:
        FieldSound_SetState(fieldSound, FIELD_SOUND_STATE_CHANGING_OUT);
        break;
    case FIELD_SOUND_BGM_PREPARE:
        FieldSound_SetState(fieldSound, FIELD_SOUND_STATE_PREPARING);
        break;
    case FIELD_SOUND_BGM_PLAY:
        FieldSound_CommandBGMPlay(fieldSound);
        FieldSound_SetState(fieldSound, FIELD_SOUND_STATE_PLAYING);
        FieldSound_FinishCommand(fieldSound);
        break;
    }
}

static void FieldSound_Control_Playing(FieldSound *fieldSound) {
    switch (fieldSound->command) {
    case FIELD_SOUND_FADE_IN:
        FieldSound_DiscardCommand(fieldSound);
        break;
    case FIELD_SOUND_FADE_OUT:
        FieldSound_CommandFadeOut(fieldSound);
        FieldSound_SetState(fieldSound, FIELD_SOUND_STATE_FADING_OUT);
        break;
    case FIELD_SOUND_BGM_PUSH:
        FieldSound_CommandFadeOut(fieldSound);
        FieldSound_SetState(fieldSound, FIELD_SOUND_STATE_PUSHING);
        break;
    case FIELD_SOUND_BGM_POP:
        FieldSound_CommandFadeOut(fieldSound);
        FieldSound_SetState(fieldSound, FIELD_SOUND_STATE_POPPING);
        break;
    case FIELD_SOUND_BGM_CHANGE:
        if (fieldSound->nextBGM == fieldSound->currentBGM) {
            FieldSound_DiscardCommand(fieldSound);
            break;
        }
        FieldSound_CommandFadeOut(fieldSound);
        FieldSound_SetState(fieldSound, FIELD_SOUND_STATE_CHANGING_OUT);
        break;
    case FIELD_SOUND_BGM_PREPARE:
        if (fieldSound->nextBGM == fieldSound->currentBGM) {
            FieldSound_DiscardCommand(fieldSound);
            break;
        }
        FieldSound_CommandFadeOut(fieldSound);
        FieldSound_SetState(fieldSound, FIELD_SOUND_STATE_PREPARING);
        break;
    case FIELD_SOUND_BGM_PLAY:
        if (fieldSound->nextBGM == fieldSound->currentBGM) {
            FieldSound_DiscardCommand(fieldSound);
            break;
        }
        FieldSound_CommandBGMPlay(fieldSound);
        FieldSound_SetState(fieldSound, FIELD_SOUND_STATE_PLAYING);
        FieldSound_FinishCommand(fieldSound);
        break;
    }
}

static void FieldSound_Control_Idle(FieldSound *fieldSound) {
    switch (fieldSound->command) {
    case FIELD_SOUND_COMMAND_NULL:
        break;
    case FIELD_SOUND_FADE_IN:
        FieldSound_CommandFadeIn(fieldSound);
        FieldSound_SetState(fieldSound, FIELD_SOUND_STATE_FADING_IN);
        break;
    case FIELD_SOUND_BGM_PLAY:
        FieldSound_CommandBGMPlay(fieldSound);
        FieldSound_SetState(fieldSound, FIELD_SOUND_STATE_PLAYING);
        FieldSound_FinishCommand(fieldSound);
        break;
    }
}

static void FieldSound_Control_FadeOut(FieldSound *fieldSound) {
}

static void FieldSound_Control_FadeIn(FieldSound *fieldSound) {
}

static void FieldSound_Control_Push(FieldSound *fieldSound) {
}

static void FieldSound_Control_Pop(FieldSound *fieldSound) {
}

static void FieldSound_Control_PopFinish(FieldSound *fieldSound) {
}

// A push while the BGM changes waits for the change to finish
static void FieldSound_Control_ChangeOut(FieldSound *fieldSound) {
    switch (fieldSound->command) {
    case FIELD_SOUND_COMMAND_NULL:
        break;
    case FIELD_SOUND_BGM_PUSH:
        FieldSound_SetState(fieldSound, FIELD_SOUND_STATE_PUSHING_POSTPONED);
        break;
    case FIELD_SOUND_BGM_CHANGE:
        break;
    }
}

static void FieldSound_Control_ChangeIn(FieldSound *fieldSound) {
    switch (fieldSound->command) {
    case FIELD_SOUND_COMMAND_NULL:
        break;
    case FIELD_SOUND_BGM_PUSH:
        FieldSound_SetState(fieldSound, FIELD_SOUND_STATE_PUSHED_POSTPONED);
        break;
    case FIELD_SOUND_BGM_CHANGE:
        break;
    }
}

static void FieldSound_Control_ChangeFinish(FieldSound *fieldSound) {
}

static void FieldSound_Control_PostponedPush(FieldSound *fieldSound) {
}

static void FieldSound_Control_PostponedPushFinish(FieldSound *fieldSound) {
}

static void FieldSound_Control_Prepare(FieldSound *fieldSound) {
}

static void FieldSound_Control_PrepareFinish(FieldSound *fieldSound) {
}

static void FieldSound_Exec_Init(FieldSound *fieldSound) {
}

static void FieldSound_Exec_Playing(FieldSound *fieldSound) {
}

static void FieldSound_Exec_Idle(FieldSound *fieldSound) {
}

static void FieldSound_Exec_FadeOut(FieldSound *fieldSound) {
    if (GFL_SoundBGMIsFading()) {
        return;
    }
    FieldSound_SetState(fieldSound, FIELD_SOUND_STATE_IDLE);
    FieldSound_FinishCommand(fieldSound);
}

static void FieldSound_Exec_FadeIn(FieldSound *fieldSound) {
    if (GFL_SoundBGMIsFading()) {
        return;
    }
    FieldSound_SetState(fieldSound, FIELD_SOUND_STATE_PLAYING);
    FieldSound_FinishCommand(fieldSound);
}

static void FieldSound_Exec_Push(FieldSound *fieldSound) {
    if (GFL_SoundBGMIsFading()) {
        return;
    }
    FieldSound_BGMPush(fieldSound);
    FieldSound_SetState(fieldSound, FIELD_SOUND_STATE_INIT);
    FieldSound_FinishCommand(fieldSound);
}

static void FieldSound_Exec_Pop(FieldSound *fieldSound) {
    if (GFL_SoundBGMIsFading()) {
        return;
    }
    FieldSound_BGMPop(fieldSound);
    FieldSound_CommandFadeIn(fieldSound);
    FieldSound_SetState(fieldSound, FIELD_SOUND_STATE_POPPED);
}

static void FieldSound_Exec_PopFinish(FieldSound *fieldSound) {
    if (GFL_SoundBGMIsFading()) {
        return;
    }
    FieldSound_SetState(fieldSound, FIELD_SOUND_STATE_PLAYING);
    FieldSound_FinishCommand(fieldSound);
}

static void FieldSound_Exec_ChangeOut(FieldSound *fieldSound) {
    if (GFL_SoundBGMIsFading()) {
        return;
    }
    if (FieldSound_CheckEventsPaused(fieldSound)) {
        return;
    }
    FieldSound_BGMChangeOut(fieldSound);
    FieldSound_SetState(fieldSound, FIELD_SOUND_STATE_CHANGING_IN);
}

static void FieldSound_Exec_ChangeIn(FieldSound *fieldSound) {
    if (!FieldSound_BGMChangeIn(fieldSound)) {
        return;
    }

    // Another change came while this one loaded
    if (fieldSound->nextBGM != 0 && fieldSound->nextBGM != fieldSound->currentBGM) {
        GFL_SoundBGMStopImmediate();
        FieldSound_SetState(fieldSound, FIELD_SOUND_STATE_CHANGING_OUT);
        return;
    }
    FieldSound_CommandFadeIn(fieldSound);
    FieldSound_SetState(fieldSound, FIELD_SOUND_STATE_CHANGED);
}

static void FieldSound_Exec_ChangeFinish(FieldSound *fieldSound) {
    if (GFL_SoundBGMIsFading()) {
        return;
    }

    if (fieldSound->nextBGM != 0 && fieldSound->nextBGM != fieldSound->currentBGM) {
        FieldSound_CommandFadeOut(fieldSound);
        FieldSound_SetState(fieldSound, FIELD_SOUND_STATE_CHANGING_OUT);
        return;
    }
    FieldSound_SetState(fieldSound, FIELD_SOUND_STATE_PLAYING);
    FieldSound_FinishCommand(fieldSound);
}

static void FieldSound_Exec_PostponedPush(FieldSound *fieldSound) {
    if (GFL_SoundBGMIsFading()) {
        return;
    }
    if (FieldSound_CheckEventsPaused(fieldSound)) {
        return;
    }
    FieldSound_BGMChangeOut(fieldSound);
    FieldSound_SetState(fieldSound, FIELD_SOUND_STATE_PUSHED_POSTPONED);
}

static void FieldSound_Exec_PostponedPushFinish(FieldSound *fieldSound) {
    if (!FieldSound_BGMChangeIn(fieldSound)) {
        return;
    }
    FieldSound_BGMPush(fieldSound);
    FieldSound_SetState(fieldSound, FIELD_SOUND_STATE_INIT);
    FieldSound_FinishCommand(fieldSound);
}

static void FieldSound_Exec_Prepare(FieldSound *fieldSound) {
    if (GFL_SoundBGMIsFading()) {
        return;
    }
    FieldSound_SetState(fieldSound, FIELD_SOUND_STATE_PREPARED);
}

// Starts the new BGM paused, for a fade in to start
static void FieldSound_Exec_PrepareFinish(FieldSound *fieldSound) {
    FieldSound_CommandBGMPlay(fieldSound);
    GFL_SoundBGMSetPaused(TRUE);
    FieldSound_SetState(fieldSound, FIELD_SOUND_STATE_IDLE);
    FieldSound_FinishCommand(fieldSound);
}

static void FieldSound_SetState(FieldSound *fieldSound, FieldSoundState state) {
    fieldSound->state = state;
}

static void FieldSound_FinishCommandCore(FieldSound *fieldSound) {
    fieldSound->command = FIELD_SOUND_COMMAND_NULL;
    fieldSound->nextBGM = 0;
    fieldSound->fadeInFrames = 0;
    fieldSound->fadeOutFrames = 0;
}

static void FieldSound_DiscardCommand(FieldSound *fieldSound) {
    if (fieldSound->command != FIELD_SOUND_COMMAND_NULL) {
        FieldSound_FinishCommandCore(fieldSound);
    }
}

static void FieldSound_FinishCommand(FieldSound *fieldSound) {
    if (fieldSound->command != FIELD_SOUND_COMMAND_NULL) {
        FieldSound_FinishCommandCore(fieldSound);
    }
}

static void FieldSound_CommandFadeIn(FieldSound *fieldSound) {
    if (fieldSound->currentBGM != 0) {
        GFL_SoundBGMFadeIn(fieldSound->fadeInFrames);
        GFL_SoundBGMSetPaused(FALSE);
    }
}

static void FieldSound_CommandFadeOut(FieldSound *fieldSound) {
    if (fieldSound->currentBGM != 0) {
        GFL_SoundBGMFadeOut(fieldSound->fadeOutFrames);
    }
}

static void FieldSound_BGMPush(FieldSound *fieldSound) {
    if (fieldSound->currentBGM == 0 || fieldSound->bgmStackCount >= FIELD_SOUND_BGM_STACK_MAX) {
        return;
    }

    if (fieldSound->bgmStackCount == 0) {
        FieldSound_StopAmbienceAll(fieldSound, FIELD_SOUND_AMBIENCE_STOP_BGM_PUSH);
    }
    GFL_SoundBGMSetPaused(TRUE);
    GFL_SoundBGMPush();
    fieldSound->bgmStack[fieldSound->bgmStackCount] = fieldSound->currentBGM;
    fieldSound->bgmStackCount++;
    fieldSound->currentBGM = 0;
}

static void FieldSound_BGMPop(FieldSound *fieldSound) {
    if (fieldSound->bgmStackCount <= 0) {
        return;
    }

    GFL_SoundBGMPop();
    GFL_SoundBGMSetPaused(FALSE);
    fieldSound->bgmStackCount--;
    fieldSound->currentBGM = fieldSound->bgmStack[fieldSound->bgmStackCount];
    if (fieldSound->bgmStackCount == 0) {
        FieldSound_ResumeAmbience(fieldSound, FIELD_SOUND_AMBIENCE_STOP_BGM_PUSH);
    }
}

// Starts loading the next BGM's data
static BOOL FieldSound_BGMChangeOut(FieldSound *fieldSound) {
    if (fieldSound->nextBGM == 0) {
        return FALSE;
    }

    GFL_SoundBGMLoadStep(fieldSound->nextBGM, &fieldSound->loadStep, TRUE);
    fieldSound->loadingBGM = fieldSound->nextBGM;
    fieldSound->nextBGM = 0;
    fieldSound->currentBGM = 0;
    GFL_NetHoldScan(2);
    return TRUE;
}

// Goes on loading the BGM, which becomes the current one once loaded
static BOOL FieldSound_BGMChangeIn(FieldSound *fieldSound) {
    BOOL loaded = GFL_SoundBGMLoadStep(fieldSound->loadingBGM, &fieldSound->loadStep, FALSE);

    GFL_NetHoldScan(2);
    if (loaded) {
        fieldSound->currentBGM = fieldSound->loadingBGM;
        fieldSound->loadingBGM = 0;
    }
    return loaded;
}

static void FieldSound_CommandBGMPlay(FieldSound *fieldSound) {
    if (fieldSound->nextBGM != 0) {
        GFL_SoundBGMPlay(fieldSound->nextBGM, SND_CHANNEL_MASK_ALL);
        fieldSound->currentBGM = fieldSound->nextBGM;
        fieldSound->nextBGM = 0;
        fieldSound->loadingBGM = 0;
    }
}

static BOOL FieldSound_CheckEventsPaused(FieldSound *fieldSound) {
    return GameData_CheckEventsPaused(fieldSound->gameData);
}
