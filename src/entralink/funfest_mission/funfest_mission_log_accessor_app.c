// The ROM names this file fmission_log_accessor_fapp.c.
#include "types.h"
#include "constants/flags.h"
#include "constants/vars.h"
#include "constants/version.h"
#include "entralink/funfest_mission/funfest_mission_data.h"
#include "entralink/funfest_mission/funfest_mission_log_accessor_app.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "system/game/game_data.h"
#include "system/game/game_event_work.h"
#include "system/net/net_funfest_mission_beacon.h"
#include "system/player/player_medal_box.h"
#include "system/save_data/save_data_funfest.h"
#include "system/save_data/save_data_high_link.h"
#include "system/save_data/save_data_save_control.h"
#include "system/system_funfest_mission.h"
#include "system/system_link_festival.h"

// What the Funfest mission screen takes from the festival: the last lines of the mission's log and the mission's
// result, named after the ROM's "fmission_log_accessor_fapp.c"

#define BONUS_OVER 0
#define BONUS_RATE 1

// The game a mission belongs to, FunfestMissionHeader's unk01. The values from 3 are missions no medal counts
typedef enum {
    FUNFEST_MISSION_VERSION_BOTH,
    FUNFEST_MISSION_VERSION_WHITE2,
    FUNFEST_MISSION_VERSION_BLACK2,
} FunfestMissionVersion;

static void FunfestMissionLogFAppEntry_Clear(FunfestMissionLogFAppEntry *entry);
static void FunfestMissionLogFApp_GiveMedals(LinkFestival *festival, FunfestMissionAppResult *result,
                                             MedalBox *medalBox, FunfestSave *funfest);

// The part of a total above the first value adds to the reward at the rate of the second
static const fx32 sFunfestMissionLogFAppBonuses[][2] = {
    { 100, FX32_CONST(0.05) }, { 30, FX32_CONST(0.1) }, { 20, FX32_CONST(0.2) },
    { 10, FX32_CONST(0.5) },   { 0, FX32_CONST(1) },
};

FunfestMissionLogFApp *FunfestMissionLogFApp_Create(HeapID heapId) {
    FunfestMissionLogFApp *accessor =
        GFL_HeapAllocate(heapId, sizeof(FunfestMissionLogFApp), TRUE, "fmission_log_accessor_fapp.c", 55);
    int i;

    for (i = 0; i < FUNFEST_MISSION_LOG_FAPP_COUNT; i++) {
        accessor->entries[i].name = GFL_StringBufCreate(8, heapId);
    }
    accessor->count = 0;
    return accessor;
}

void FunfestMissionLogFApp_Free(FunfestMissionLogFApp *accessor) {
    int i;

    for (i = 0; i < FUNFEST_MISSION_LOG_FAPP_COUNT; i++) {
        GFL_StringBufFree(accessor->entries[i].name);
        accessor->entries[i].name = NULL;
    }
    accessor->count = 0;
    GFL_HeapFree(accessor);
}

BOOL FunfestMissionLogFApp_Read(const FunfestMissionLog *log, FunfestMissionLogFApp *accessor) {
    int i;

    accessor->count = 0;
    for (i = 0; i < FUNFEST_MISSION_LOG_FAPP_COUNT; i++) {
        FunfestMissionLogFAppEntry_Clear(&accessor->entries[i]);
    }
    if (log->count == 0) {
        return FALSE;
    }
    for (i = log->count - 1; i >= 0; i--) {
        FunfestMissionLogFAppEntry *entry = &accessor->entries[accessor->count];

        entry->trainerId = log->entries[i].trainerId;
        entry->score = log->entries[i].score;
        FunfestMissionLogEntry_GetName(&log->entries[i], entry->name);
        accessor->count++;
        if (accessor->count >= FUNFEST_MISSION_LOG_FAPP_COUNT) {
            break;
        }
    }
    return TRUE;
}

static void FunfestMissionLogFAppEntry_Clear(FunfestMissionLogFAppEntry *entry) {
    GFL_StringBufClear(entry->name);
    entry->trainerId = 0;
    entry->score = 0;
}

void FunfestMissionLogFApp_EndMission(LinkFestival *festival, FunfestMissionAppResult *result) {
    SaveControl *save = GameData_GetSaveControl(festival->gameData);
    FunfestSave *funfest = FunfestRecords_GetFromSave(save);
    EventWork *eventWork = GameData_GetEventWork(festival->gameData);
    MedalBox *medalBox = SaveControl_GetMedalBox(save);
    int players;

    MI_CpuFill8(result, 0, sizeof(FunfestMissionAppResult));
    LinkFestival_SetState(festival, 4);
    result->cleared = LinkFestival_IsTargetReached(festival, &result->total);
    if (!festival->info->isSpecial) {
        if (festival->info->index == 0 && !EventWork_FlagGet(eventWork, EVENT_FLAG_FUNFEST_FIRST_MISSION_CLEARED)) {
            EventWork_FlagSet(eventWork, EVENT_FLAG_FUNFEST_FIRST_MISSION_CLEARED);
            *EventWork_GetWorkPtr(eventWork, EVENT_WORK_ENTRALINK_VISIT_STATE) = result->cleared + 2;
        }
        result->newCount = FunfestRecords_UpdateMissionCount(funfest, (u8)festival->info->index, result->total);
        result->newBest =
            FunfestRecords_UpdateMissionBest(funfest, (u8)festival->info->index, festival->config.missionId);
    }
    players = LinkFestival_GetMemberCount(festival);
    FunfestRecords_UpdateMostParticipants(funfest, (u8)LinkFestival_GetMemberCount(festival));
    if (players >= 10) {
        MedalBox_GiveMedal(medalBox, 221);
        if (players >= 30) {
            MedalBox_GiveMedal(medalBox, 222);
        }
    }
    if (players > 1 && LinkFestival_IsBestMine(festival)) {
        FunfestRecords_AddTopScore(funfest);
    }
    result->seconds = festival->config.secondsLeftAtEnd;
    if (result->cleared) {
        u16 score;
        BOOL second;
        fx32 sum;
        u16 gained;
        PassPowerLevel *levels;
        fx32 rate;
        FunfestMissionInfo *info;
        u32 points;
        u16 level;
        int quotient;

        FunfestRecords_AddCompleted(funfest);
        if (!festival->info->isSpecial) {
            FunfestRecords_UpdateMissionLevel(funfest, (u8)festival->info->index, festival->info->level + 1);
            if (festival->missionHeader->clearFlag != 0) {
                EventWork_FlagSet(eventWork, festival->missionHeader->clearFlag);
            }
        }
        score = festival->config.missionId;
        second = FALSE;
        LinkFestival_GetMemberCount(festival);
        result->item = festival->info->rewardItem;
        result->itemCount = festival->info->rewardItemCount;
        info = festival->info;
        switch (info->bonusMode) {
        case 1: {
            fx32 perLevel = FX_Div(FX32_CONST(result->seconds), FX32_CONST(15));

            result->bonusCount =
                FX_Whole(FX_Div(FX_Mul(perLevel, FX32_CONST(festival->info->level + 1)), FX32_CONST(3)));
            result->bonusCount += score;
            break;
        }
        case 2: {
            int rest;
            u32 i;

            sum = FX32_CONST(score);
            rest = result->total - score;
            for (i = 0; i < NELEMS(sFunfestMissionLogFAppBonuses); i++) {
                const fx32 *bonus = sFunfestMissionLogFAppBonuses[i];

                if (rest > bonus[BONUS_OVER]) {
                    int over = rest - bonus[BONUS_OVER];

                    rate = bonus[BONUS_RATE];
                    sum += FX_Mul(FX32_CONST(over), rate);
                    rest -= over;
                }
            }
            result->bonusCount = FX_Whole(FX_Div(FX_Mul(sum, FX32_CONST(info->level + 1)), FX32_CONST(3)));
            second = FALSE;
            if (festival->info->level >= 2 && result->total >= festival->info->count * 2) {
                second = TRUE;
            }
            break;
        }
        }
        if (result->bonusCount > 99) {
            result->bonusCount = 99;
        }
        if (festival->info->rewardItem2 != 0 && festival->info->rewardItem2Count != 0 && second) {
            result->item2 = festival->info->rewardItem2;
            result->item2Count = festival->info->rewardItem2Count;
        }
        levels = GameData_GetMyPassPowerLevels(festival->gameData);
        points = FunfestRecords_GetLevelPoints(funfest, festival->info->isBlack);
        points += result->total;
        if (points > 1000) {
            points = 1000;
        }
        if (!festival->info->isBlack) {
            level = PassPowerLevel_GetWhite(levels);
        } else {
            level = PassPowerLevel_GetBlack(levels);
        }
        gained = 0;
        do {
            int need = (level + 1) * 5;

            if (need > 50) {
                need = 50;
            }
            quotient = points / need;
            if (quotient > 0) {
                points -= need;
                gained++;
                level++;
            }
        } while (quotient != 0);
        if (gained >= 10) {
            gained = 10;
            points = 0;
        }
        result->isBlack = festival->info->isBlack;
        if (!festival->info->isBlack) {
            result->levels = HighLinkSave_AddWhiteLevel(levels, gained);
        } else {
            result->levels = HighLinkSave_AddBlackLevel(levels, gained);
        }
        FunfestRecords_SetLevelPoints(funfest, festival->info->isBlack, (u16)points);
        FunfestMissionLogFApp_GiveMedals(festival, result, medalBox, funfest);
    }
}

static void FunfestMissionLogFApp_GiveMedals(LinkFestival *festival, FunfestMissionAppResult *result,
                                             MedalBox *medalBox, FunfestSave *funfest) {
    if (result->total >= 100) {
        MedalBox_GiveMedal(medalBox, 223);
        if (result->total >= 1000) {
            MedalBox_GiveMedal(medalBox, 224);
        }
    }
    if (result->cleared) {
        u32 completed = FunfestRecords_GetCompleted(funfest);
        // The other game's missions don't count
        FunfestMissionVersion excluded;
        int i;

        if (completed >= 30) {
            MedalBox_GiveMedal(medalBox, 229);
            if (completed >= 100) {
                MedalBox_GiveMedal(medalBox, 230);
            }
        }
        if (GAME_VERSION == VERSION_BLACK2) {
            excluded = FUNFEST_MISSION_VERSION_WHITE2;
        } else {
            excluded = FUNFEST_MISSION_VERSION_BLACK2;
        }
        for (i = 1; i < FUNFEST_MISSION_COUNT; i++) {
            u8 kind = ((FunfestMissionHeader *)festival->headers)[i].version;

            if (kind >= 3 || excluded == kind || i == 44) {
                continue;
            }
            if (!FunfestRecords_GetMissionLevel(funfest, i)) {
                break;
            }
        }
        if (i == FUNFEST_MISSION_COUNT) {
            MedalBox_GiveMedal(medalBox, 231);
        }
    }
}
