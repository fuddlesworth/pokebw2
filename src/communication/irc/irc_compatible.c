#include "types.h"
#include "communication/irc/irc_compatibility_menu.h"
#include "communication/irc/irc_compatible.h"
#include "communication/irc/irc_compatible_irc_system.h"
#include "communication/irc/irc_ranking.h"
#include "communication/irc/irc_rhythm_check.h"
#include "communication/irc/irc_sync_check.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "nitro/mi.h"
#include "nitro/rtc.h"
#include "system/game/game_data.h"
#include "system/game/game_system.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_trainer_log.h"
#include "system/sound/sound_system.h"

// irc_compatible.c, a ROM name: the compatibility checker's proc. It runs one of five screens at a time, each in its
// own process of a manager that it owns, and picks the next one by what the last gave back. The names are descriptive
// guesses

#define HEAP_ID_TAIL HEAPID_TAIL(HEAPID_IRC_COMPATIBLE)
#define SUB_PROC_COUNT 5

// The screens, as indexes of the table of sub processes
enum {
    SCREEN_MENU,
    SCREEN_SYNC_CHECK,
    SCREEN_RHYTHM_CHECK,
    SCREEN_RESULT,
    SCREEN_RANKING,
};

// The steps of the proc's main function, and of the steps that run the screens
enum {
    MAIN_WAIT_BGM,
    MAIN_RUN,
};

enum {
    END_DELAY,
    END_FINISH,
};

enum {
    MENU_RUN_SCREEN,
    MENU_NEXT,
};

enum {
    FLOW_A_INIT,
    FLOW_A_RHYTHM_CHECK,
    FLOW_A_AFTER_RHYTHM_CHECK,
    FLOW_A_SYNC_CHECK,
    FLOW_A_AFTER_SYNC_CHECK,
    FLOW_A_RESULT,
    FLOW_A_BACK_TO_MENU,
};

enum {
    FLOW_B_INIT,
    FLOW_B_RANKING,
    FLOW_B_BACK_TO_MENU,
};

// The steps of the sub process runner
enum {
    SUB_PROC_CREATE_PARAM,
    SUB_PROC_QUEUE,
    SUB_PROC_FREE_PARAM,
    SUB_PROC_DONE,
};

typedef struct {
    GameProcManager *manager;
    int state;
    void *param;
} IrcCompatibleSubProc;

typedef struct IrcCompatibleWork IrcCompatibleWork;
typedef void (*IrcCompatibleStep)(IrcCompatibleWork *work, u16 *state);

struct IrcCompatibleWork {
    CompatibleIrcSystem *sys;
    IrcCompatibleSubProc subProc;
    IrcCompatibleParam *param;
    IrcCompatibleStep step;
    u16 stepState;
    BOOL done;
    int mode;
    int syncResult;
    int rhythmResult;
    u8 rhythmScore;
    u8 rhythmTapDiff;
    u8 syncScore;
    u8 syncRetries;
    int partnerIsNew;
    BOOL firstVisit;
    BOOL rankingVisited;
    CompatibleIrcProfile *profile;
};

typedef struct {
    u32 overlayId;
    const GameProcFunctions *procFunctions;
    void *(*createParam)(HeapID heapId, IrcCompatibleWork *work);
    void (*freeParam)(void *param, IrcCompatibleWork *work);
} IrcCompatibleSubProcDef;

static BOOL IrcCompatible_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL IrcCompatible_Main(GameProc *proc, u32 *state, void *param, void *work);
static BOOL IrcCompatible_Exit(GameProc *proc, u32 *state, void *param, void *work);
static void IrcCompatible_SetStep(IrcCompatibleWork *work, IrcCompatibleStep step);
static void IrcCompatible_Finish(IrcCompatibleWork *work);
static void IrcCompatible_StepStart(IrcCompatibleWork *work, u16 *state);
static void IrcCompatible_StepEnd(IrcCompatibleWork *work, u16 *state);
static void IrcCompatible_StepMenu(IrcCompatibleWork *work, u16 *state);
static void IrcCompatible_StepFlowA(IrcCompatibleWork *work, u16 *state);
static void IrcCompatible_StepFlowB(IrcCompatibleWork *work, u16 *state);
static void IrcCompatible_InitSubProc(IrcCompatibleSubProc *subProc, HeapID heapId);
static BOOL IrcCompatible_UpdateSubProc(IrcCompatibleSubProc *subProc);
static void IrcCompatible_FreeSubProc(IrcCompatibleSubProc *subProc);
static BOOL IrcCompatible_RunSubProc(IrcCompatibleSubProc *subProc, int index, HeapID heapId, IrcCompatibleWork *work);
static void *IrcCompatible_CreateParam0(HeapID heapId, IrcCompatibleWork *work);
static void IrcCompatible_FreeParam0(void *param, IrcCompatibleWork *work);
static void *IrcCompatible_CreateParam1(HeapID heapId, IrcCompatibleWork *work);
static void IrcCompatible_FreeParam1(void *param, IrcCompatibleWork *work);
static void *IrcCompatible_CreateParam2(HeapID heapId, IrcCompatibleWork *work);
static void IrcCompatible_FreeParam2(void *param, IrcCompatibleWork *work);
static void *IrcCompatible_CreateParam3(HeapID heapId, IrcCompatibleWork *work);
static void IrcCompatible_FreeParam3(void *param, IrcCompatibleWork *work);
static void *IrcCompatible_CreateParam4(HeapID heapId, IrcCompatibleWork *work);
static void IrcCompatible_FreeParam4(void *param, IrcCompatibleWork *work);
static int IrcCompatible_CalculationCompatibility(u32 rhythmScore, u32 syncScore, u32 tapDiff, u32 syncRetries,
                                                  CompatibleIrcProfile *mine, CompatibleIrcProfile *other, BOOL isNew,
                                                  u32 date, HeapID heapId);
static u32 IrcCompatible_NameMatch(const u16 *name0, const u16 *name1);
static u32 IrcCompatible_HighestBit(u32 value, u32 count);
static u8 IrcCompatible_BirthdayScore(const CompatibleIrcProfile *profile, u32 date);

const GameProcFunctions IRC_COMPATIBLE_PROC_FUNCTIONS = {
    IrcCompatible_Init,
    IrcCompatible_Main,
    IrcCompatible_Exit,
};

static const IrcCompatibleSubProcDef sIrcCompatibleSubProcs[SUB_PROC_COUNT] = {
    { OVERLAY_ID(176), &IRC_COMPATIBILITY_MENU_PROC_FUNCTIONS, IrcCompatible_CreateParam0, IrcCompatible_FreeParam0 },
    { OVERLAY_ID(177), &IRC_SYNC_CHECK_PROC_FUNCTIONS, IrcCompatible_CreateParam1, IrcCompatible_FreeParam1 },
    { OVERLAY_ID(178), &IRC_RHYTHM_CHECK_PROC_FUNCTIONS, IrcCompatible_CreateParam2, IrcCompatible_FreeParam2 },
    { OVERLAY_ID(179), &IRC_COMPATIBILITY_RESULT_PROC_FUNCTIONS, IrcCompatible_CreateParam3, IrcCompatible_FreeParam3 },
    { OVERLAY_ID(180), &IRC_RANKING_PROC_FUNCTIONS, IrcCompatible_CreateParam4, IrcCompatible_FreeParam4 },
};

static BOOL IrcCompatible_Init(GameProc *proc, u32 *state, void *param, void *data) {
    IrcCompatibleWork *work;
    GameData *gameData;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_IRC_COMPATIBLE, 0x8000);
    work = GFL_ProcInitSubsystem(proc, sizeof(IrcCompatibleWork), HEAPID_IRC_COMPATIBLE);
    gameData = NULL;
    MI_CpuFill8(work, 0, sizeof(IrcCompatibleWork));
    work->param = param;
    work->profile =
        GFL_HeapAllocate(HEAPID_IRC_COMPATIBLE, sizeof(CompatibleIrcProfile), FALSE, "irc_compatible.c", 281);
    MI_CpuFill8(work->profile, 0, sizeof(CompatibleIrcProfile));
    IrcCompatible_InitSubProc(&work->subProc, HEAPID_IRC_COMPATIBLE);
    if (work->param->gsys != NULL) {
        gameData = GSYS_GetGameData(work->param->gsys);
    }
    work->sys = CompatibleIrcSystem_Create(-1, gameData, HEAPID_IRC_COMPATIBLE, FALSE);
    work->firstVisit = TRUE;
    IrcCompatible_SetStep(work, IrcCompatible_StepStart);
    GFL_SoundBGMSetPaused(TRUE);
    GFL_SoundBGMPush();
    return TRUE;
}

static BOOL IrcCompatible_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    IrcCompatibleWork *work = data;

    GFL_SoundBGMPop();
    GFL_SoundBGMSetPaused(FALSE);
    CompatibleIrcSystem_Free(work->sys);
    IrcCompatible_FreeSubProc(&work->subProc);
    GFL_HeapFree(work->profile);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_IRC_COMPATIBLE);
    return TRUE;
}

static BOOL IrcCompatible_Main(GameProc *proc, u32 *state, void *param, void *data) {
    IrcCompatibleWork *work = data;

    switch (*state) {
    case MAIN_WAIT_BGM:
        if (!GFL_SoundBGMIsFading()) {
            (*state)++;
        }
        break;
    case MAIN_RUN:
        if (!IrcCompatible_UpdateSubProc(&work->subProc)) {
            work->step(work, &work->stepState);
        }
        if (work->done) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static void IrcCompatible_SetStep(IrcCompatibleWork *work, IrcCompatibleStep step) {
    work->step = step;
    work->stepState = 0;
}

static void IrcCompatible_Finish(IrcCompatibleWork *work) {
    work->done = TRUE;
}

static void IrcCompatible_StepStart(IrcCompatibleWork *work, u16 *state) {
    if (*state == 0) {
        IrcCompatible_SetStep(work, IrcCompatible_StepMenu);
    }
}

static void IrcCompatible_StepEnd(IrcCompatibleWork *work, u16 *state) {
    switch (*state) {
    case END_DELAY:
        *state = END_FINISH;
        break;
    case END_FINISH:
        IrcCompatible_Finish(work);
        break;
    }
}

static void IrcCompatible_StepMenu(IrcCompatibleWork *work, u16 *state) {
    switch (*state) {
    case MENU_RUN_SCREEN:
        if (IrcCompatible_RunSubProc(&work->subProc, SCREEN_MENU, HEAPID_IRC_COMPATIBLE, work)) {
            *state = MENU_NEXT;
        }
        break;
    case MENU_NEXT:
        switch (work->mode) {
        case IRC_COMPATIBILITY_MENU_RESULT_CHECK:
            IrcCompatible_SetStep(work, IrcCompatible_StepFlowA);
            break;
        case IRC_COMPATIBILITY_MENU_RESULT_RANKING:
            IrcCompatible_SetStep(work, IrcCompatible_StepFlowB);
            break;
        case IRC_COMPATIBILITY_MENU_RESULT_QUIT:
            IrcCompatible_SetStep(work, IrcCompatible_StepEnd);
            break;
        }
        break;
    }
}

static void IrcCompatible_StepFlowA(IrcCompatibleWork *work, u16 *state) {
    switch (*state) {
    case FLOW_A_INIT:
        work->syncScore = 0;
        work->rhythmScore = 0;
        *state = FLOW_A_RHYTHM_CHECK;
        break;
    case FLOW_A_RHYTHM_CHECK:
        if (IrcCompatible_RunSubProc(&work->subProc, SCREEN_RHYTHM_CHECK, HEAPID_IRC_COMPATIBLE, work)) {
            *state = FLOW_A_AFTER_RHYTHM_CHECK;
        }
        break;
    case FLOW_A_AFTER_RHYTHM_CHECK:
        if (work->rhythmResult == IRC_RHYTHM_CHECK_RESULT_DONE) {
            *state = FLOW_A_SYNC_CHECK;
        } else if (work->rhythmResult == IRC_RHYTHM_CHECK_RESULT_INTERRUPTED) {
            work->syncScore = 0;
            work->rhythmScore = 0;
            *state = FLOW_A_RESULT;
        } else {
            *state = FLOW_A_BACK_TO_MENU;
        }
        break;
    case FLOW_A_SYNC_CHECK:
        if (IrcCompatible_RunSubProc(&work->subProc, SCREEN_SYNC_CHECK, HEAPID_IRC_COMPATIBLE, work)) {
            *state = FLOW_A_AFTER_SYNC_CHECK;
        }
        break;
    case FLOW_A_AFTER_SYNC_CHECK:
        if (work->syncResult == IRC_SYNC_CHECK_RESULT_DONE) {
            *state = FLOW_A_RESULT;
        } else if (work->syncResult == IRC_SYNC_CHECK_RESULT_INTERRUPTED) {
            work->syncScore = 0;
            work->rhythmScore = 0;
            *state = FLOW_A_RESULT;
        } else {
            *state = FLOW_A_BACK_TO_MENU;
        }
        break;
    case FLOW_A_RESULT:
        if (IrcCompatible_RunSubProc(&work->subProc, SCREEN_RESULT, HEAPID_IRC_COMPATIBLE, work)) {
            *state = FLOW_A_BACK_TO_MENU;
        }
        break;
    case FLOW_A_BACK_TO_MENU:
        IrcCompatible_SetStep(work, IrcCompatible_StepMenu);
        break;
    }
}

static void IrcCompatible_StepFlowB(IrcCompatibleWork *work, u16 *state) {
    switch (*state) {
    case FLOW_B_INIT:
        *state = FLOW_B_RANKING;
        break;
    case FLOW_B_RANKING:
        if (IrcCompatible_RunSubProc(&work->subProc, SCREEN_RANKING, HEAPID_IRC_COMPATIBLE, work)) {
            *state = FLOW_B_BACK_TO_MENU;
        }
        break;
    case FLOW_B_BACK_TO_MENU:
        IrcCompatible_SetStep(work, IrcCompatible_StepMenu);
        break;
    }
}

static void IrcCompatible_InitSubProc(IrcCompatibleSubProc *subProc, HeapID heapId) {
    MI_CpuFill8(subProc, 0, sizeof(IrcCompatibleSubProc));
    subProc->manager = CreateGameProcManager(heapId);
}

static BOOL IrcCompatible_UpdateSubProc(IrcCompatibleSubProc *subProc) {
    return GFL_ProcManagerUpdate(subProc->manager);
}

static void IrcCompatible_FreeSubProc(IrcCompatibleSubProc *subProc) {
    FreeGameProcManager(subProc->manager);
    MI_CpuFill8(subProc, 0, sizeof(IrcCompatibleSubProc));
}

// Runs a screen, and returns TRUE once it has ended and given its result back
static BOOL IrcCompatible_RunSubProc(IrcCompatibleSubProc *subProc, int index, HeapID heapId, IrcCompatibleWork *work) {
    switch (subProc->state) {
    case SUB_PROC_CREATE_PARAM:
        if (sIrcCompatibleSubProcs[index].createParam != NULL) {
            subProc->param = sIrcCompatibleSubProcs[index].createParam(heapId, work);
        } else {
            subProc->param = NULL;
        }
        subProc->state = SUB_PROC_QUEUE;
        break;
    case SUB_PROC_QUEUE:
        QueueGameProc(subProc->manager, sIrcCompatibleSubProcs[index].overlayId,
                      sIrcCompatibleSubProcs[index].procFunctions, subProc->param);
        subProc->state = SUB_PROC_FREE_PARAM;
        break;
    case SUB_PROC_FREE_PARAM:
        if (sIrcCompatibleSubProcs[index].freeParam != NULL) {
            sIrcCompatibleSubProcs[index].freeParam(subProc->param, work);
        }
        subProc->state = SUB_PROC_DONE;
        break;
    case SUB_PROC_DONE:
        subProc->state = SUB_PROC_CREATE_PARAM;
        return TRUE;
    }
    return FALSE;
}

static void *IrcCompatible_CreateParam0(HeapID heapId, IrcCompatibleWork *work) {
    IrcCompatibleParam0 *param = GFL_HeapAllocate(heapId, sizeof(IrcCompatibleParam0), FALSE, "irc_compatible.c", 878);

    MI_CpuFill8(param, 0, sizeof(IrcCompatibleParam0));
    param->gsys = work->param->gsys;
    param->sys = work->sys;
    param->profile = work->profile;
    if (work->firstVisit == TRUE) {
        param->visit = IRC_COMPATIBILITY_VISIT_FIRST;
        work->firstVisit = FALSE;
    } else {
        if (work->rankingVisited) {
            work->rankingVisited = FALSE;
            param->visit = IRC_COMPATIBILITY_VISIT_AFTER_RESULT;
        } else {
            param->visit = IRC_COMPATIBILITY_VISIT_AGAIN;
        }
    }
    return param;
}

static void IrcCompatible_FreeParam0(void *param, IrcCompatibleWork *work) {
    IrcCompatibleParam0 *p = param;

    work->mode = p->result;
    GFL_HeapFree(p);
}

static void *IrcCompatible_CreateParam1(HeapID heapId, IrcCompatibleWork *work) {
    IrcCompatibleParam1 *param = GFL_HeapAllocate(heapId, sizeof(IrcCompatibleParam1), FALSE, "irc_compatible.c", 943);

    MI_CpuFill8(param, 0, sizeof(IrcCompatibleParam1));
    param->gsys = work->param->gsys;
    param->sys = work->sys;
    param->profile = work->profile;
    return param;
}

static void IrcCompatible_FreeParam1(void *param, IrcCompatibleWork *work) {
    IrcCompatibleParam1 *p = param;

    work->syncResult = p->result;
    work->syncScore = p->score;
    work->syncRetries = p->retries;
    work->partnerIsNew = p->isNew;
    GFL_HeapFree(p);
}

static void *IrcCompatible_CreateParam2(HeapID heapId, IrcCompatibleWork *work) {
    IrcCompatibleParam2 *param = GFL_HeapAllocate(heapId, sizeof(IrcCompatibleParam2), FALSE, "irc_compatible.c", 996);

    MI_CpuFill8(param, 0, sizeof(IrcCompatibleParam2));
    param->gsys = work->param->gsys;
    param->sys = work->sys;
    param->profile = work->profile;
    return param;
}

static void IrcCompatible_FreeParam2(void *param, IrcCompatibleWork *work) {
    IrcCompatibleParam2 *p = param;

    work->rhythmResult = p->result;
    work->rhythmScore = p->score;
    work->rhythmTapDiff = p->extraTapDiff;
    GFL_HeapFree(p);
}

static void *IrcCompatible_CreateParam3(HeapID heapId, IrcCompatibleWork *work) {
    IrcCompatibleParam3 *param = GFL_HeapAllocate(heapId, sizeof(IrcCompatibleParam3), FALSE, "irc_compatible.c", 1048);

    MI_CpuFill8(param, 0, sizeof(IrcCompatibleParam3));
    param->gsys = work->param->gsys;
    param->sys = work->sys;
    param->profile = work->profile;
    if (work->rhythmScore != 0 && work->syncScore != 0) {
        CompatibleIrcProfile mine;
        TrainerLogSave *log;
        BOOL isNewTrainer;
        BOOL isNew = FALSE;
        PlayerInfo *trainer = &work->profile->trainer;
        u32 date;

        GSYS_GetGameData(work->param->gsys);
        log = TrainerLogSave_Get(GameData_GetSaveControl(GSYS_GetGameData(work->param->gsys)));
        if (!TrainerLogSave_HasId(log, getIDAsUInt(trainer))) {
            isNew = TRUE;
        }
        isNewTrainer = FALSE;
        if (work->partnerIsNew != 0 && isNew) {
            isNewTrainer = TRUE;
        }
        CompatibleIrcSystem_BuildProfile(work->param->gsys, &mine);
        if (GFL_NetIsParent()) {
            date = mine.date;
        } else {
            date = work->profile->date;
        }
        param->result = IrcCompatible_CalculationCompatibility(work->rhythmScore, work->syncScore, work->rhythmTapDiff,
                                                               work->syncRetries, &mine, work->profile, isNewTrainer,
                                                               date, HEAPID_IRC_COMPATIBLE);
    }
    return param;
}

static void IrcCompatible_FreeParam3(void *param, IrcCompatibleWork *work) {
    GFL_HeapFree(param);
}

static void *IrcCompatible_CreateParam4(HeapID heapId, IrcCompatibleWork *work) {
    IrcCompatibleParam4 *param = GFL_HeapAllocate(heapId, sizeof(IrcCompatibleParam4), FALSE, "irc_compatible.c", 1179);

    MI_CpuFill8(param, 0, sizeof(IrcCompatibleParam4));
    param->gsys = work->param->gsys;
    return param;
}

static void IrcCompatible_FreeParam4(void *param, IrcCompatibleWork *work) {
    GFL_HeapFree(param);
    work->rankingVisited = TRUE;
}

static int IrcCompatible_CalculationCompatibility(u32 rhythmScore, u32 syncScore, u32 tapDiff, u32 syncRetries,
                                                  CompatibleIrcProfile *mine, CompatibleIrcProfile *other, BOOL isNew,
                                                  u32 date, HeapID heapId) {
    u32 birthday0 = IrcCompatible_BirthdayScore(mine, date);
    u32 birthday1 = IrcCompatible_BirthdayScore(other, date);
    int score = (birthday0 + birthday1) / 2 * 10 / 100;
    u32 nameMatch;
    int ratio;

    score += 50 * rhythmScore / 100 + 40 * syncScore / 100;
    nameMatch = IrcCompatible_NameMatch(GetPlayerName(&mine->trainer), GetPlayerName(&other->trainer));
    ratio = FX32_CONST(nameMatch) / 150;
    if (isNew) {
        ratio = FX32_CONST(0.8);
    } else if (ratio > FX32_ONE) {
        ratio = FX32_ONE;
    } else if (ratio < FX32_ONE / 2) {
        ratio = FX32_ONE / 2;
    }
    score = score + (((100 - score) * ratio) >> FX32_SHIFT) - (syncRetries + tapDiff);
    if (score > 100) {
        return 100;
    }
    if (score < 0) {
        return 0;
    }
    return score;
}

// How much of the two names' characters agree in a bit, over the bits that the characters have
static u32 IrcCompatible_NameMatch(const u16 *name0, const u16 *name1) {
    u32 char0 = *name0;
    u32 char1 = *name1;
    u32 bit0;
    u32 bit1;
    u32 matches;
    u32 total;

    if (char0 >= 0x30a1 && char0 <= 0x30f4) {
        char0 -= 0x60;
    }
    if (char1 >= 0x30a1 && char1 <= 0x30f4) {
        char1 -= 0x60;
    }
    bit0 = IrcCompatible_HighestBit(char0, 8);
    bit1 = IrcCompatible_HighestBit(char1, 8);
    total = 0;
    matches = 0;
    while (TRUE) {
        if (bit0 == 0) {
            name0++;
            char0 = *name0;
            if (char0 == GFL_StringBufGetTerminator()) {
                break;
            }
            if (char0 >= 0x30a1 && char0 <= 0x30f4) {
                char0 -= 0x60;
            }
            bit0 = IrcCompatible_HighestBit(char0, 8);
        }
        if (bit1 == 0) {
            name1++;
            char1 = *name1;
            if (char1 == GFL_StringBufGetTerminator()) {
                break;
            }
            if (char1 >= 0x30a1 && char1 <= 0x30f4) {
                char1 -= 0x60;
            }
            bit1 = IrcCompatible_HighestBit(char1, 8);
        }
        if (bit0 != 0 && bit1 != 0) {
            if (((char0 >> bit0) & 1) == ((char1 >> bit1) & 1)) {
                matches++;
            }
            total++;
            bit0--;
            bit1--;
        }
    }
    return matches * 100 / total;
}

// The highest set bit of a value below the given bit count, or 0
static u32 IrcCompatible_HighestBit(u32 value, u32 count) {
    u32 bit = count - 1;

    while (bit != 0) {
        if ((value >> bit) & 1) {
            break;
        }
        bit--;
    }
    return bit;
}

static u8 IrcCompatible_BirthdayScore(const CompatibleIrcProfile *profile, u32 date) {
    RTCDate rtcDate;

    rtcDate.year = (u8)(date >> 24);
    rtcDate.month = (u8)(date >> 16);
    rtcDate.day = (u8)(date >> 8);
    rtcDate.week = (u8)date;
    return TrainerLog_GetBirthdayValue(profile->birthMonth, profile->birthDay, &rtcDate);
}
