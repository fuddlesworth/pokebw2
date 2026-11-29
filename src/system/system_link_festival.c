// The ROM names this file link_festival.c.
#include "system/system_link_festival.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "entralink/entralink_rival_select.h"
#include "entralink/funfest_mission/funfest_mission_data.h"
#include "entralink/funfest_mission/funfest_mission_gimmick.h"
#include "entralink/funfest_mission/funfest_mission_people.h"
#include "field/player/player_state.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/text/text_string_buffer.h"
#include "system/game/game_data.h"
#include "system/game/game_system.h"
#include "system/net/net_game_beacon.h"
#include "system/net/net_game_comm.h"
#include "system/player/player_my_status.h"
#include "system/sound/sound_field_sound.h"
#include "system/zone/zone_data.h"

// The Funfest's work: the current mission, the players in it and the missions seen. The file's name is the ROM's.

static void SetFunfestGimmickResidentEnable(const FunfestMissionConfig *config, BOOL enable);
static void LinkFestival_TickMissionBeacon(LinkFestival *festival);
static void LinkFestivalBest_InitMine(LinkFestival *festival, LinkFestivalBest *best);
static void ClearLinkFestivalData(LinkFestival *festival);
static void LinkFestival_SetCurrentRecord(LinkFestival *festival, FunfestMissionConfig *config);
static BOOL LinkFestival_HasRecord(LinkFestival *festival, FunfestMissionConfig *config);
static void FunfestMissionRecord_Set(LinkFestivalRecord *record, const FunfestMissionConfig *config);
static BOOL FunfestMissionRecord_Matches(const LinkFestivalRecord *record, const FunfestMissionConfig *config);
static void FunfestMissionRecord_Clear(LinkFestivalRecord *record);

LinkFestival *CreateLinkFestival(HeapID heapId, GameSystem *gsys) {
    LinkFestival *festival = GFL_HeapAllocate(heapId, sizeof(LinkFestival), TRUE, "link_festival.c", 56);

    festival->gsys = gsys;
    festival->gameData = GSYS_GetGameData(gsys);
    festival->archive = GFL_ArcSystemCreateFileHandle(ARCID_FMISSION_DATA, heapId);
    festival->headers = FunfestMissionData_LoadHeaders(festival->archive, heapId);
    ClearFunfestMissionCfg(&festival->config);
    festival->info = &festival->config.info;
    festival->missionHeader = &festival->config.header;
    festival->best = LinkFestivalBest_Create(heapId);
    ClearLinkFestivalData(festival);
    festival->beaconInterval = 600;
    return festival;
}

void FreeLinkFestival(LinkFestival *festival) {
    LinkFestivalBest_Free(festival->best);
    GFL_HeapFree(festival->headers);
    GFL_ArcToolFree(festival->archive);
    MI_CpuFill8(festival, 0, sizeof(LinkFestival));
    GFL_HeapFree(festival);
}

void LinkFestival_Update(LinkFestival *festival) {
    FunfestMissionOffers_DropExpired(festival);
    if (isFunfestMissionAvailable(&festival->config)) {
        if (festival->state == 2) {
            int total = LinkFestival_GetTotalScore(festival);
            int gain = total - festival->lastTotal;

            if (gain != 0) {
                u32 added = FunfestMissionConfig_AddSeconds(&festival->config, gain);

                festival->lastTotal = total;
                festival->secondsGained += (u16)added;
            }
        }
        LinkFestival_TickMissionBeacon(festival);
    }
}

u32 getStatusOfFunfestMission(LinkFestival *festival) {
    return isFunfestMissionAvailable(&festival->config);
}

FunfestMissionConfig *GetFunfestMissionCfg(LinkFestival *festival) {
    return &festival->config;
}

ArcTool *LinkFestival_GetArchive(LinkFestival *festival) {
    return festival->archive;
}

void LinkFestival_FillMissionInfo(LinkFestival *festival, FunfestMissionInfo *info, u16 value) {
    *info = *festival->info;
    info->logValue = value;
    info->seconds = LinkFestival_GetSecondsLeft(festival);
}

u16 LinkFestival_GetScore(LinkFestival *festival) {
    return festival->config.missionId;
}

u16 LinkFestival_GetSecondsLeft(LinkFestival *festival) {
    return FunfestMissionConfig_GetSecondsLeft(&festival->config);
}

void LinkFestival_GetRanking(LinkFestival *festival, LinkFestivalRanking *ranking) {
    int i = 0;
    int j;
    int gap;
    int count;
    u8 order[LINK_FESTIVAL_RECORD_COUNT];

    MI_CpuFill8(ranking, 0, sizeof(LinkFestivalRanking));
    ranking->count = festival->recordCount + 1;
    ranking->score = festival->config.missionId;
    ranking->total = LinkFestival_GetTotalScore(festival);
    count = festival->recordCount;
    if (count == 0) {
        ranking->rank = 1;
        return;
    }
    for (; i < count; i++) {
        order[i] = i;
    }
    // A Shell sort of the members, the highest score first
    for (gap = 1; gap < count / 9; gap = gap * 3 + 1) {
    }
    for (; gap > 0; gap /= 3) {
        for (i = gap; i < count; i++) {
            for (j = i;
                 j >= gap && festival->records[order[j - gap]].member.score < festival->records[order[j]].member.score;
                 j -= gap) {
                u8 swap = order[j];

                order[j] = order[j - gap];
                order[j - gap] = swap;
            }
        }
    }
    if (ranking->score >= festival->records[order[0]].member.score) {
        ranking->rank = 1;
    } else if (ranking->score <= festival->records[order[count - 1]].member.score) {
        ranking->rank = ranking->count;
    }
    for (i = 0; i < festival->recordCount; i++) {
        if (ranking->score >= festival->records[order[i]].member.score) {
            ranking->rank = i + 1;
            return;
        }
    }
}

FunfestMissionLog *LinkFestival_GetLog(LinkFestival *festival) {
    return &festival->log;
}

FunfestMissionLog *LinkFestival_GetViewLog(LinkFestival *festival) {
    return &festival->viewLog;
}

FunfestMissionPassPowers *LinkFestival_GetPassPowers(LinkFestival *festival) {
    return &festival->passPowers;
}

void FetchFunfestMissionCfgGimmickID(LinkFestival *festival, u8 index, FunfestMissionHeader *dest) {
    FunfestMissionHeader *headers = festival->headers;
    FunfestMissionHeader *header = dest;

    *header = headers[index];
}

void LinkFestival_StartMission(LinkFestival *festival, const FunfestMissionConfig *mission, u8 joined) {
    ClearLinkFestivalData(festival);
    FunfestMissionConfig_Start(&festival->config, mission, joined);
    LinkFestival_SetState(festival, 1);
    GameCommSystem_SetInFunfestMission(GSYS_GetGameCommSystem(festival->gsys), TRUE);
    LinkFestival_SetCurrentRecord(festival, &festival->config);
    SetFunfestGimmickResidentEnable(mission, TRUE);
    GameData_SetFunfestMission(festival->gameData, TRUE);
}

void LinkFestival_StartTimer(LinkFestival *festival, u32 unused) {
    if (isFunfestMissionAvailable(&festival->config)) {
        if (festival->config.startSeconds == -1) {
            FunfestMissionConfig_StartTimer(&festival->config);
        }
        LinkFestival_SetState(festival, 2);
    }
}

void LinkFestival_SetState(LinkFestival *festival, u32 state) {
    festival->state = state;
}

int LinkFestival_GetState(LinkFestival *festival) {
    return festival->state;
}

// Ends the mission. Returns the zone's music when the Funfest's is playing, else -1
u32 LinkFestival_GetNormalChangeBGMID(LinkFestival *festival) {
    u16 zoneId;

    GameData_SetFunfestMission(festival->gameData, FALSE);
    SetFunfestGimmickResidentEnable(&festival->config, FALSE);
    FunfestMissionConfig_Clear(&festival->config);
    GameCommSystem_SetInFunfestMission(GSYS_GetGameCommSystem(festival->gsys), FALSE);
    ClearLinkFestivalData(festival);
    if (GameData_GetNowBGM(festival->gameData) != SEQ_BGM_FES) {
        return LINK_FESTIVAL_BGM_NO_CHANGE;
    }
    zoneId = PlayerState_GetZoneID(GameData_GetPlayerState(festival->gameData));
    return GetMapBGMIDByPlayerState2(festival->gameData, zoneId, GameData_GetSeason(festival->gameData));
}

u16 LinkFestival_GetShownTotal(LinkFestival *festival) {
    return festival->shownTotal;
}

u16 LinkFestival_GetShownScore(LinkFestival *festival) {
    return festival->shownScore;
}

void LinkFestival_SetShownTotal(LinkFestival *festival, u16 value) {
    festival->shownTotal = value;
    festival->shownScore = festival->config.missionId;
}

u16 LinkFestival_GetSecondsGained(LinkFestival *festival) {
    return festival->secondsGained;
}

void LinkFestival_ClearSecondsGained(LinkFestival *festival) {
    festival->secondsGained = 0;
}

// Whether the player came to a new zone from outside the Entralink
BOOL LinkFestival_IsNewZoneFromOutside(LinkFestival *festival, u16 zoneId) {
    u16 previous = festival->zoneId;

    if (previous != zoneId) {
        festival->zoneId = zoneId;
        if (!IsZoneEntralinkHub(previous)) {
            return TRUE;
        }
        return FALSE;
    }
    return FALSE;
}

LinkFestivalMissionWork *LinkFestival_GetMissionWork(LinkFestival *festival) {
    return &festival->missionWork;
}

int LinkFestival_GetTotalScore(LinkFestival *festival) {
    int i;
    u32 total = festival->config.missionId;

    if (!isFunfestMissionAvailable(&festival->config)) {
        return 0;
    }
    for (i = 0; i < festival->recordCount; i++) {
        total += festival->records[i].member.score;
    }
    if (total > 9999) {
        return 9999;
    }
    return total;
}

BOOL LinkFestival_IsTargetReached(LinkFestival *festival, u32 *total) {
    BOOL reached = FALSE;

    *total = 0;
    *total = LinkFestival_GetTotalScore(festival);
    if (*total >= festival->info->count) {
        reached = TRUE;
    }
    return reached;
}

BOOL LinkFestival_IsMissionOver(LinkFestival *festival) {
    u32 total;
    u16 seconds;
    BOOL over;

    if (!isFunfestMissionAvailable(&festival->config)) {
        return FALSE;
    }
    seconds = LinkFestival_GetSecondsLeft(festival);
    if (LinkFestival_IsTargetReached(festival, &total) && festival->info->endsAtTarget == TRUE) {
        over = TRUE;
    } else {
        over = TRUE;
        if (seconds != 0) {
            over = FALSE;
        }
    }
    if (over) {
        LinkFestival_SetState(festival, 3);
        festival->config.secondsLeftAtEnd = seconds;
    }
    return over;
}

u32 LinkFestival_AddMissionScore(GameSystem *gsys, u32 kind, u32 value) {
    LinkFestival *festival = GSYS_GetLinkFestival(gsys);
    BOOL result = FunfestMissionConfig_AddScore(&festival->config, kind, value, 1);

    if (result) {
        LinkFestival_UpdateBest(festival, 0, festival->config.missionId, NULL);
    }
    return result;
}

int LinkFestival_GetMemberCount(LinkFestival *festival) {
    if (isFunfestMissionAvailable(&festival->config) == FALSE) {
        return 0;
    }
    return festival->recordCount + 1;
}

void LinkFestival_AddRecord(LinkFestival *festival, FunfestMissionConfig *config) {
    if (isFunfestMissionAvailable(&festival->config)) {
        return;
    }
    if (LinkFestival_HasRecord(festival, config)) {
        return;
    }
    FunfestMissionRecord_Set(&festival->records[festival->recordIndex], config);
    festival->recordIndex = (festival->recordIndex + 1) % LINK_FESTIVAL_RECORD_COUNT;
    if (festival->recordCount < LINK_FESTIVAL_RECORD_COUNT) {
        festival->recordCount++;
    }
    FunfestMissionOffers_Remove(festival, config);
}

BOOL LinkFestival_ShouldSkipOffer(LinkFestival *festival, FunfestMissionConfig *config) {
    FunfestMissionInfo *info = &config->info;

    if (info->index == 0) {
        return TRUE;
    }
    if (festival->current.header.index != FUNFEST_MISSION_NONE &&
        FunfestMissionRecord_Matches(&festival->current, config)) {
        return TRUE;
    }
    if (LinkFestival_HasRecord(festival, config)) {
        return TRUE;
    }
    if (info->seconds < 30) {
        return TRUE;
    }
    return FALSE;
}

void LinkFestival_UpdateBest(LinkFestival *festival, u16 trainerId, u16 value, StringBuf *name) {
    LinkFestivalBest *best = festival->best;

    if (name == NULL) {
        PlayerInfo *info = GetGameDataPlayerInfo(festival->gameData);

        if (best->score >= festival->config.missionId) {
            return;
        }
        best->score = festival->config.missionId;
        best->trainerId = getTrainerID(info);
        textCopy(info->name, best->name);
    } else {
        if (best->score >= value) {
            return;
        }
        best->score = value;
        best->trainerId = trainerId;
        GFL_StringBufCopy(best->name, name);
    }
    festival->bestChanged = TRUE;
}

BOOL LinkFestival_IsBestChanged(LinkFestival *festival) {
    return festival->bestChanged;
}

// Whether the player has the highest score
BOOL LinkFestival_IsBestMine(LinkFestival *festival) {
    u16 trainerId = getTrainerID(GetGameDataPlayerInfo(festival->gameData));

    if (festival->best->trainerId == trainerId) {
        return TRUE;
    }
    return FALSE;
}

void LinkFestival_GetBest(LinkFestival *festival, LinkFestivalBest *dest) {
    dest->trainerId = festival->best->trainerId;
    dest->score = festival->best->score;
    GFL_StringBufCopy(dest->name, festival->best->name);
    festival->bestChanged = FALSE;
}

LinkFestivalBest *LinkFestivalBest_Create(HeapID heapId) {
    LinkFestivalBest *best = GFL_HeapAllocate(heapId, sizeof(LinkFestivalBest), TRUE, "link_festival.c", 760);

    best->name = GFL_StringBufCreate(8, heapId);
    return best;
}

void LinkFestivalBest_Free(LinkFestivalBest *best) {
    GFL_StringBufFree(best->name);
    MI_CpuFill8(best, 0, sizeof(LinkFestivalBest));
    GFL_HeapFree(best);
}

// Loads or unloads the overlay of the mission's kind
static void SetFunfestGimmickResidentEnable(const FunfestMissionConfig *config, BOOL enable) {
    u32 overlayId;

    switch (config->header.kind) {
    case 4:
        overlayId = OVERLAY_ID(24);
        break;
    case 5:
        overlayId = OVERLAY_ID(25);
        break;
    case 3:
        overlayId = OVERLAY_ID(26);
        break;
    default:
        return;
    }
    if (enable) {
        GFL_OvlLoad(overlayId);
    } else {
        GFL_OvlUnload(overlayId);
    }
}

static void LinkFestival_TickMissionBeacon(LinkFestival *festival) {
    if (festival->beaconTimer != 0) {
        festival->beaconTimer--;
        return;
    }
    GameBeaconSystem_SendMission();
    festival->beaconTimer = festival->beaconInterval;
}

static void LinkFestivalBest_InitMine(LinkFestival *festival, LinkFestivalBest *best) {
    PlayerInfo *info = GetGameDataPlayerInfo(festival->gameData);

    textCopy(info->name, best->name);
    best->trainerId = getTrainerID(info);
    best->score = 0;
}

static void ClearLinkFestivalData(LinkFestival *festival) {
    int i;

    LinkFestivalBest_InitMine(festival, festival->best);
    for (i = 0; i < LINK_FESTIVAL_RECORD_COUNT; i++) {
        FunfestMissionRecord_Clear(&festival->records[i]);
    }
    festival->recordCount = 0;
    festival->recordIndex = 0;
    festival->beaconTimer = 0;
    festival->shownTotal = 0;
    festival->shownScore = 0;
    festival->secondsGained = 0;
    festival->lastTotal = 0;
    festival->zoneId = 0xffff;
    MI_CpuFill8(festival->missionWork.hollows, 0, sizeof(festival->missionWork.hollows));
    festival->bestChanged = FALSE;
    FunfestMissionLog_Clear(&festival->log);
    FunfestMissionLog_Clear(&festival->viewLog);
    FunfestMissionPassPowers_Clear(&festival->passPowers);
    LinkFestival_SetState(festival, 0);
}

static void LinkFestival_SetCurrentRecord(LinkFestival *festival, FunfestMissionConfig *config) {
    FunfestMissionRecord_Clear(&festival->current);
    FunfestMissionRecord_Set(&festival->current, config);
}

// Whether the mission is among those seen, from the newest
static BOOL LinkFestival_HasRecord(LinkFestival *festival, FunfestMissionConfig *config) {
    int i;
    int index = (festival->recordIndex + LINK_FESTIVAL_RECORD_COUNT - 1) % LINK_FESTIVAL_RECORD_COUNT;

    for (i = 0; i < festival->recordCount; i++) {
        if (FunfestMissionRecord_Matches(&festival->records[index], config)) {
            return TRUE;
        }
        index = (index + LINK_FESTIVAL_RECORD_COUNT - 1) % LINK_FESTIVAL_RECORD_COUNT;
    }
    return FALSE;
}

static void FunfestMissionRecord_Set(LinkFestivalRecord *record, const FunfestMissionConfig *config) {
    record->mission.seed = config->seed;
    record->mission.word0 = config->words[0];
}

static BOOL FunfestMissionRecord_Matches(const LinkFestivalRecord *record, const FunfestMissionConfig *config) {
    if (record->mission.seed != config->seed || record->mission.word0 != config->words[0]) {
        return FALSE;
    }
    return TRUE;
}

static void FunfestMissionRecord_Clear(LinkFestivalRecord *record) {
    MI_CpuFill8(record, 0, sizeof(LinkFestivalRecord));
    record->header.index = FUNFEST_MISSION_NONE;
}

void FunfestMissionEntry_Clear(FunfestMissionEntry *entry) {
    MI_CpuFill8(entry, 0, sizeof(FunfestMissionEntry));
    ClearFunfestMissionCfg(&entry->config);
    FunfestMissionRecord_Clear(&entry->record);
}

// Takes a beacon's mission as a member's: 0 when it isn't the current mission or there is no room, 1 for a new member
// and 2 or 4 for a known one, 2 when the member's zone changed, plus 1 when the score rose. out gets the score
int LinkFestival_UpdateMember(LinkFestival *festival, FunfestMissionEntry *entry, u32 *out) {
    int i = 0;
    LinkFestivalRecord *record;

    *out = 0;
    if (!FunfestMissionConfig_IsSame(&festival->config, &entry->config)) {
        return i;
    }
    for (; i < festival->recordCount; i++) {
        record = &festival->records[i];
        if (record->member.trainerId == entry->record.member.trainerId) {
            int result = 0;

            if (entry->record.member.score > record->member.score) {
                record->member.score = entry->record.member.score;
                result = 1;
            }
            *out = record->member.score;
            if (record->member.zoneId != entry->record.member.zoneId) {
                record->member.zoneId = entry->record.member.zoneId;
                return result + 2;
            }
            return result + 4;
        }
    }
    if (festival->recordCount >= LINK_FESTIVAL_RECORD_COUNT) {
        return 0;
    }
    record = &festival->records[festival->recordCount];
    *record = entry->record;
    *out = record->member.score;
    festival->recordCount++;
    return 1;
}
