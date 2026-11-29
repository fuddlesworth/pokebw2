// The ROM names this file fest_mission.c.
#include "types.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_random.h"
#include "gfl/gfl_rtc_cache.h"
#include "system/net/net_funfest_mission_beacon.h"
#include "system/net/net_game_beacon.h"
#include "system/system_funfest_mission.h"

// A Funfest mission's config: its start, its time, its score and whether something a player did counts for it. The
// ROM's string names the file. The lists the festival keeps of a mission are fest_mission_beacon.c's.

typedef BOOL (*FunfestMissionTargetFunction)(const FestMissionConfig *config, u32 value);

static BOOL FunfestMissionConfig_IsActive(FestMissionConfig *config);
static u8 FunfestMissionConfig_GetExtraSeconds(FestMissionConfig *config);
static BOOL FunfestMissionConfig_MatchesTarget(const FestMissionConfig *config, u32 value);
static BOOL FunfestMissionConfig_AnyTarget(const FestMissionConfig *config, u32 value);

// The seconds a gain of time gives, by the mission's extraSecondsIndex
static const u8 FunfestMission_ExtraSeconds[4] = { 0, 30, 60, 180 };

// Whether a value is the mission's target, by the mission's kind
// clang-format off
static const FunfestMissionTargetFunction FunfestMission_TargetFuncs[7] = {
    NULL,
    FunfestMissionConfig_MatchesTarget,
    FunfestMissionConfig_MatchesTarget,
    FunfestMissionConfig_AnyTarget,
    FunfestMissionConfig_AnyTarget,
    FunfestMissionConfig_AnyTarget,
    FunfestMissionConfig_AnyTarget,
};

// clang-format on

FestMissionConfig *allocateForFunfestMission(HeapID heapId) {
    FestMissionConfig *config = GFL_HeapAllocate(heapId, sizeof(FestMissionConfig), TRUE, "fest_mission.c", 60);

    ClearFunfestMissionCfg(config);
    return config;
}

void ClearFunfestMissionCfg(FestMissionConfig *config) {
    MI_CpuFill8(config, 0, sizeof(FestMissionConfig));
    config->info.count = 0x3fff;
    config->info.index = FUNFEST_MISSION_NONE;
    config->startSeconds = -1;
}

void FunfestMissionConfig_Start(FestMissionConfig *config, const FestMissionConfig *src, u8 joined) {
    ClearFunfestMissionCfg(config);
    *config = *src;
    if (!joined) {
        config->seed = GFL_RandomLC(0);
        config->startSeconds = -1;
    } else {
        config->missionId = 0;
    }
}

void FunfestMissionConfig_StartTimer(FestMissionConfig *config) {
    UpdateFunfestMissionConfigSecondsTime(config);
}

void FunfestMissionConfig_Clear(FestMissionConfig *config) {
    ClearFunfestMissionCfg(config);
}

void UpdateFunfestMissionConfigSecondsTime(FestMissionConfig *config) {
    config->startSeconds = RTC_ConvertSecondsCached();
}

u32 FunfestMissionConfig_GetSecondsLeft(FestMissionConfig *config) {
    s64 now = RTC_ConvertSecondsCached();
    s64 elapsed;
    s64 left;

    if (now == -1) {
        return 0;
    }
    if (config->startSeconds == -1) {
        return config->info.seconds;
    }
    elapsed = now - config->startSeconds;
    if (elapsed < 0) {
        return 0;
    }
    left = config->info.seconds - elapsed;
    if (left < 0) {
        left = 0;
    }
    return left;
}

BOOL FunfestMissionConfig_HasTimeLeft(FestMissionConfig *config) {
    if (FunfestMissionConfig_GetSecondsLeft(config) >= 30) {
        return TRUE;
    }
    return FALSE;
}

static BOOL FunfestMissionConfig_IsActive(FestMissionConfig *config) {
    if (config->info.index != FUNFEST_MISSION_NONE) {
        return TRUE;
    }
    return FALSE;
}

BOOL isFunfestMissionAvailable(FestMissionConfig *config) {
    if (config->info.index != FUNFEST_MISSION_NONE) {
        return TRUE;
    }
    return FALSE;
}

BOOL FunfestMissionConfig_IsTarget(FestMissionConfig *config, u32 kind, u32 value) {
    const FunfestMissionTargetFunction *func = &FunfestMission_TargetFuncs[config->header.kind];

    switch (config->header.kind) {
    case 1:
        if (kind != LOG_KIND_KIND1_DEFEATED && kind != LOG_KIND_KIND1_CAUGHT) {
            return FALSE;
        }
        break;
    case MISSION_FLAGS:
        if (kind != LOG_KIND_FLAGS_DEFEATED && kind != LOG_KIND_FLAGS_CAUGHT) {
            return FALSE;
        }
        break;
    case MISSION_HOLLOW:
        if (kind - LOG_KIND_RANG_BELL != config->info.target) {
            return FALSE;
        }
        break;
    case MISSION_SPARKLE:
        if (kind != LOG_KIND_SPARKLE_FOUND) {
            return FALSE;
        }
        break;
    case MISSION_PEOPLE:
        if (kind - LOG_KIND_HELPED_LOST_CHILD != config->info.target) {
            return FALSE;
        }
        break;
    }
    return (*func)(config, value);
}

BOOL FunfestMissionConfig_AddScore(FestMissionConfig *config, u32 kind, u32 value, int count) {
    int score;

    if (!FunfestMissionConfig_IsActive(config)) {
        return FALSE;
    }
    if (!FunfestMissionConfig_IsTarget(config, kind, value)) {
        return FALSE;
    }
    score = config->missionId + count;
    if (score > FUNFEST_MISSION_SCORE_MAX) {
        config->missionId = FUNFEST_MISSION_SCORE_MAX;
    } else {
        config->missionId = score;
    }
    return TRUE;
}

u32 FunfestMissionConfig_AddSeconds(FestMissionConfig *config, u16 gain) {
    u32 seconds = FunfestMissionConfig_GetExtraSeconds(config) * gain;

    if (seconds == 0) {
        return 0;
    }
    if (config->info.seconds + seconds > FUNFEST_MISSION_SECONDS_MAX) {
        seconds = FUNFEST_MISSION_SECONDS_MAX - config->info.seconds;
        config->info.seconds = FUNFEST_MISSION_SECONDS_MAX;
    } else {
        config->info.seconds += seconds;
    }
    return seconds;
}

BOOL FunfestMissionConfig_IsSame(const FestMissionConfig *config, const FestMissionConfig *other) {
    if (config->seed != other->seed || config->words[0] != other->words[0]) {
        return FALSE;
    }
    return TRUE;
}

static u8 FunfestMissionConfig_GetExtraSeconds(FestMissionConfig *config) {
    return FunfestMission_ExtraSeconds[config->info.extraSecondsIndex];
}

static BOOL FunfestMissionConfig_MatchesTarget(const FestMissionConfig *config, u32 value) {
    BOOL result = TRUE;

    if (config->info.target != 0 && config->info.target != value) {
        result = FALSE;
    }
    return result;
}

static BOOL FunfestMissionConfig_AnyTarget(const FestMissionConfig *config, u32 value) {
    return TRUE;
}

BOOL FunfestMissionConfig_FromBeacon(FestMissionConfig *config, const GameBeacon *beacon) {
    ClearFunfestMissionCfg(config);
    if (GameBeacon_IsMissionType(beacon)) {
        config->info = beacon->payload.missionInfo;
        config->missionId = beacon->arg.mission.missionId;
        config->presetIndex = beacon->arg.mission.presetIndex;
        config->seed = beacon->missionWord;
        return TRUE;
    }
    return FALSE;
}
