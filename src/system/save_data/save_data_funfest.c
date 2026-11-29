#include "types.h"
#include "gfl/gfl_gf_standard.h"
#include "system/save_data/save_data_funfest.h"
#include "system/save_data/save_data_save_control.h"

// The save block of the Funfest missions: how many were hosted, joined and completed, and each mission's record.
// The ROM has no string for the file, so the name is a guess. Block 0x46.

#define FUNFEST_PARTICIPANTS_MAX 100
#define FUNFEST_LEVEL_POINTS_COUNT 2
#define FUNFEST_LEVEL_POINTS_MAX 100

u32 FunfestRecords_GetSize(void) {
    return sizeof(FunfestSave);
}

void FunfestRecords_Init(FunfestSave *save) {
    int i;

    MI_CpuFill8(save, 0, sizeof(FunfestSave));
    for (i = 0; i < FUNFEST_MISSION_COUNT; i++) {
        save->missions[i].isNew = TRUE;
    }
}

FunfestSave *FunfestRecords_GetFromSave(SaveControl *save) {
    return SaveControl_GetBlockPtr(save, SAVE_BLOCK_FUNFEST);
}

u16 FunfestRecords_GetHosted(FunfestSave *save) {
    return save->hosted;
}

u16 FunfestRecords_AddHosted(FunfestSave *save) {
    if (save->hosted < FUNFEST_COUNT_MAX) {
        save->hosted++;
    }
    return save->hosted;
}

u16 FunfestRecords_GetJoined(FunfestSave *save) {
    return save->joined;
}

u16 FunfestRecords_AddJoined(FunfestSave *save) {
    if (save->joined < FUNFEST_COUNT_MAX) {
        save->joined++;
    }
    return save->joined;
}

u16 FunfestRecords_GetCompleted(FunfestSave *save) {
    return save->completed;
}

void FunfestRecords_AddCompleted(FunfestSave *save) {
    if (save->completed < FUNFEST_COUNT_MAX) {
        save->completed++;
    }
}

u8 FunfestRecords_GetMostParticipants(FunfestSave *save) {
    return save->mostParticipants;
}

void FunfestRecords_UpdateMostParticipants(FunfestSave *save, u32 count) {
    if (count <= FUNFEST_PARTICIPANTS_MAX && save->mostParticipants < count) {
        save->mostParticipants = count;
    }
}

u16 FunfestRecords_GetTopScores(FunfestSave *save) {
    return save->topScores;
}

void FunfestRecords_AddTopScore(FunfestSave *save) {
    if (save->topScores + 1 <= FUNFEST_COUNT_MAX) {
        save->topScores++;
    }
}

u16 FunfestRecords_GetMissionCount(FunfestSave *save, u8 mission) {
    if (mission >= FUNFEST_MISSION_COUNT) {
        return 0;
    }
    return save->missions[mission].count;
}

BOOL FunfestRecords_UpdateMissionCount(FunfestSave *save, u32 mission, u32 count) {
    if (mission >= FUNFEST_MISSION_COUNT || count > FUNFEST_COUNT_MAX) {
        return FALSE;
    }
    if (save->missions[mission].count < count) {
        save->missions[mission].count = count;
        return TRUE;
    }
    return FALSE;
}

u16 FunfestRecords_GetMissionBest(FunfestSave *save, u8 mission) {
    if (mission >= FUNFEST_MISSION_COUNT) {
        return 0;
    }
    return save->missions[mission].best;
}

BOOL FunfestRecords_UpdateMissionBest(FunfestSave *save, u32 mission, u32 best) {
    if (mission >= FUNFEST_MISSION_COUNT || best > FUNFEST_COUNT_MAX) {
        return FALSE;
    }
    if (save->missions[mission].best < best) {
        save->missions[mission].best = best;
        return TRUE;
    }
    return FALSE;
}

u32 FunfestRecords_GetMissionLevel(FunfestSave *save, u8 mission) {
    if (mission >= FUNFEST_MISSION_COUNT) {
        return 0;
    }
    return save->missions[mission].level;
}

void FunfestRecords_UpdateMissionLevel(FunfestSave *save, u32 mission, int level) {
    if (mission < FUNFEST_MISSION_COUNT && level < FUNFEST_MISSION_LEVEL_COUNT) {
        if (level > save->missions[mission].level && level < FUNFEST_MISSION_LEVEL_MAX) {
            save->missions[mission].level = level;
        }
    }
}

BOOL FunfestRecords_IsMissionNew(FunfestSave *save, u8 mission) {
    if (mission >= FUNFEST_MISSION_COUNT) {
        return FALSE;
    }
    return save->missions[mission].isNew;
}

void FunfestRecords_ClearMissionNew(FunfestSave *save, u8 mission) {
    if (mission < FUNFEST_MISSION_COUNT) {
        save->missions[mission].isNew = FALSE;
    }
}

u8 FunfestRecords_GetLevelPoints(FunfestSave *save, int index) {
    if (index >= FUNFEST_LEVEL_POINTS_COUNT) {
        return 0;
    }
    return save->levelPoints[index];
}

void FunfestRecords_SetLevelPoints(FunfestSave *save, int index, u32 value) {
    if (index < FUNFEST_LEVEL_POINTS_COUNT && value < FUNFEST_LEVEL_POINTS_MAX) {
        save->levelPoints[index] = value;
    }
}
