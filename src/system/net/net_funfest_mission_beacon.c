#include "types.h"
#include "constants/items.h"
#include "constants/moves.h"
#include "constants/species.h"
#include "gfl/gfl_gf_standard.h"
#include "nitro/mi.h"
#include "pml/pml_item.h"
#include "system/game/game_data.h"
#include "system/game/game_system.h"
#include "system/net/net_funfest_mission_beacon.h"
#include "system/net/net_game_beacon.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_high_link.h"
#include "system/system_link_festival.h"

// The lists the festival keeps of a Funfest mission, most of them filled from the beacons of its players: the log of
// what the players did, the Pass Powers they gave and the missions that other players offer, with the check of a
// beacon's mission. The ROM has no string for the file, and its start is a guess: its tables are sorted apart from
// fest_mission.c's in .rodata, so it is a file of its own that starts between FunfestMissionConfig_FromBeacon and
// FunfestMissionLog_Add.

// What FunfestMissionOffers_Find returns for a beacon's mission: an offer's index, or one of these
enum {
    FUNFEST_MISSION_OFFER_NEW = FUNFEST_MISSION_OFFER_MAX,
    FUNFEST_MISSION_OFFER_REJECT,
};

// The notice that the offers set (GameBeaconSystem_SetNotice)
#define GAME_BEACON_NOTICE_MISSION 2

#define MOVE_COUNT (MOVE_FUSION_BOLT + 1)

typedef BOOL (*FunfestMissionCheckFunction)(const FunfestMissionInfo *info);

static int FunfestMissionLog_Add(FunfestMissionLog *log, const FunfestMissionLogEntry *entry);
static void FunfestMissionOffer_Clear(FunfestMissionOffer *offer);
static BOOL FunfestMission_IsKind1TargetInvalid(const FunfestMissionInfo *info);
static BOOL FunfestMission_IsKind2TargetInvalid(const FunfestMissionInfo *info);
static BOOL FunfestMission_IsKind3TargetInvalid(const FunfestMissionInfo *info);
static BOOL FunfestMission_IsKind4TargetInvalid(const FunfestMissionInfo *info);
static BOOL FunfestMission_IsKind5TargetInvalid(const FunfestMissionInfo *info);
static u8 FunfestMissionLog_GetKind(const GameBeacon *beacon, u32 mode);
static BOOL FunfestMissionLogEntry_FromBeacon(LinkFestival *festival, FunfestMissionLogEntry *entry,
                                              const GameBeacon *beacon, u32 score, u32 mode, u32 own);
static int FunfestMissionOffers_Find(LinkFestival *festival, const GameBeacon *beacon);

// What targetVariant has to be below for each target of a mission of kind 5, or 0 when it can be anything
static const u16 FunfestMission_Kind5Max[10] = { 0, 0, 3, 5, 0, 0, 3, 2, 20, 0 };

// Whether a mission's target is not valid, by the mission's kind
// clang-format off
static const FunfestMissionCheckFunction FunfestMission_CheckFuncs[6] = {
    NULL,
    FunfestMission_IsKind1TargetInvalid,
    FunfestMission_IsKind2TargetInvalid,
    FunfestMission_IsKind3TargetInvalid,
    FunfestMission_IsKind4TargetInvalid,
    FunfestMission_IsKind5TargetInvalid,
};

// clang-format on

// What a log entry's value is, by its kind (FunfestMission_LogCategories)
enum {
    FUNFEST_MISSION_LOG_CATEGORY_NONE,
    FUNFEST_MISSION_LOG_CATEGORY_ITEM,
    FUNFEST_MISSION_LOG_CATEGORY_ZONE,
    FUNFEST_MISSION_LOG_CATEGORY_MOVE,
    FUNFEST_MISSION_LOG_CATEGORY_TEXT,
    FUNFEST_MISSION_LOG_CATEGORY_PASS_POWER,
    FUNFEST_MISSION_LOG_CATEGORY_SPECIES,
};

static const u8 FunfestMission_LogCategories[LOG_KIND_MAX] = {
    FUNFEST_MISSION_LOG_CATEGORY_NONE,       FUNFEST_MISSION_LOG_CATEGORY_NONE,    FUNFEST_MISSION_LOG_CATEGORY_NONE,
    FUNFEST_MISSION_LOG_CATEGORY_ZONE,       FUNFEST_MISSION_LOG_CATEGORY_SPECIES, FUNFEST_MISSION_LOG_CATEGORY_SPECIES,
    FUNFEST_MISSION_LOG_CATEGORY_SPECIES,    FUNFEST_MISSION_LOG_CATEGORY_SPECIES, FUNFEST_MISSION_LOG_CATEGORY_NONE,
    FUNFEST_MISSION_LOG_CATEGORY_NONE,       FUNFEST_MISSION_LOG_CATEGORY_NONE,    FUNFEST_MISSION_LOG_CATEGORY_ITEM,
    FUNFEST_MISSION_LOG_CATEGORY_ITEM,       FUNFEST_MISSION_LOG_CATEGORY_MOVE,    FUNFEST_MISSION_LOG_CATEGORY_NONE,
    FUNFEST_MISSION_LOG_CATEGORY_PASS_POWER, FUNFEST_MISSION_LOG_CATEGORY_NONE,    FUNFEST_MISSION_LOG_CATEGORY_NONE,
    FUNFEST_MISSION_LOG_CATEGORY_NONE,       FUNFEST_MISSION_LOG_CATEGORY_SPECIES, FUNFEST_MISSION_LOG_CATEGORY_SPECIES,
    FUNFEST_MISSION_LOG_CATEGORY_SPECIES,    FUNFEST_MISSION_LOG_CATEGORY_SPECIES, FUNFEST_MISSION_LOG_CATEGORY_ITEM,
    FUNFEST_MISSION_LOG_CATEGORY_NONE,       FUNFEST_MISSION_LOG_CATEGORY_ITEM,    FUNFEST_MISSION_LOG_CATEGORY_ITEM,
    FUNFEST_MISSION_LOG_CATEGORY_SPECIES,    FUNFEST_MISSION_LOG_CATEGORY_SPECIES, FUNFEST_MISSION_LOG_CATEGORY_SPECIES,
    FUNFEST_MISSION_LOG_CATEGORY_NONE,       FUNFEST_MISSION_LOG_CATEGORY_ITEM,    FUNFEST_MISSION_LOG_CATEGORY_NONE,
    FUNFEST_MISSION_LOG_CATEGORY_ITEM,       FUNFEST_MISSION_LOG_CATEGORY_NONE,    FUNFEST_MISSION_LOG_CATEGORY_NONE,
    FUNFEST_MISSION_LOG_CATEGORY_NONE,       FUNFEST_MISSION_LOG_CATEGORY_ITEM,    FUNFEST_MISSION_LOG_CATEGORY_NONE,
    FUNFEST_MISSION_LOG_CATEGORY_NONE,       FUNFEST_MISSION_LOG_CATEGORY_NONE,    FUNFEST_MISSION_LOG_CATEGORY_NONE,
    FUNFEST_MISSION_LOG_CATEGORY_SPECIES,    FUNFEST_MISSION_LOG_CATEGORY_SPECIES, FUNFEST_MISSION_LOG_CATEGORY_SPECIES,
    FUNFEST_MISSION_LOG_CATEGORY_TEXT,
};

void FunfestMissionLogEntry_Clear(FunfestMissionLogEntry *entry) {
    u16 terminator;

    MI_CpuFill8(entry, 0, sizeof(FunfestMissionLogEntry));
    terminator = GFL_StringBufGetTerminator();
    MIi_CpuClear16(terminator, entry->name, sizeof(entry->name));
    MIi_CpuClear16(terminator, entry->text, sizeof(entry->text));
}

void FunfestMissionLogEntry_GetName(const FunfestMissionLogEntry *entry, StringBuf *dest) {
    GFL_StringBufLoadFixedString(dest, entry->name, 8);
}

void FunfestMissionLog_Clear(FunfestMissionLog *log) {
    int i;

    for (i = 0; i < FUNFEST_MISSION_LOG_MAX; i++) {
        FunfestMissionLogEntry_Clear(&log->entries[i]);
    }
    log->newestIndex = 0;
    log->count = 0;
    log->top = 0;
}

// Adds an entry, over the oldest when the log is full, and returns where it went
static int FunfestMissionLog_Add(FunfestMissionLog *log, const FunfestMissionLogEntry *entry) {
    if (log->count == FUNFEST_MISSION_LOG_MAX) {
        MIi_CpuCopy16(&log->entries[1], &log->entries[0],
                      sizeof(FunfestMissionLogEntry) * (FUNFEST_MISSION_LOG_MAX - 1));
        log->entries[FUNFEST_MISSION_LOG_MAX - 1] = *entry;
    } else {
        log->entries[log->count++] = *entry;
    }
    return log->count - 1;
}

void FunfestMissionLog_AddBeacon(LinkFestival *festival, const GameBeacon *beacon, u32 score, u32 mode, u32 own) {
    FunfestMissionLogEntry entry;

    if (FunfestMissionLogEntry_FromBeacon(festival, &entry, beacon, score, mode, own)) {
        FunfestMissionLog_Add(&festival->log, &entry);
    }
}

void FunfestMissionLog_AddPlayer(FunfestMissionLog *log, GameData *gameData, u8 joined) {
    PlayerInfo *info = GetGameDataPlayerInfo(gameData);
    FunfestMissionLogEntry entry;

    FunfestMissionLogEntry_Clear(&entry);
    entry.kind = joined + 1;
    entry.own = TRUE;
    entry.trainerId = getTrainerID(info);
    entry.gender = getTrainerGender(info);
    entry.look = PlayerInfo_GetUnionView(info);
    if (entry.gender == GENDER_FEMALE) {
        entry.look -= 8;
    }
    copyName(info->name, entry.name, 8);
    FunfestMissionLog_Add(log, &entry);
}

void FunfestMissionPassPower_Clear(FunfestMissionPassPower *passPower) {
    MI_CpuFill8(passPower, 0, sizeof(FunfestMissionPassPower));
    passPower->passPower = GAME_BEACON_PASS_POWER_NONE;
    MIi_CpuClear16(GFL_StringBufGetTerminator(), passPower->name, sizeof(passPower->name));
}

void FunfestMissionPassPowers_Clear(FunfestMissionPassPowers *passPowers) {
    int i;

    FunfestMissionPassPower_Clear(&passPowers->own);
    for (i = 0; i < FUNFEST_MISSION_PASS_POWER_MAX; i++) {
        FunfestMissionPassPower_Clear(&passPowers->others[i]);
    }
    passPowers->count = 0;
}

BOOL FunfestMissionPassPowers_AddBeacon(FunfestMissionPassPowers *passPowers, const GameBeacon *beacon) {
    FunfestMissionPassPower passPower;
    u16 id;
    int i;

    if (passPowers->count == FUNFEST_MISSION_PASS_POWER_MAX) {
        return FALSE;
    }
    FunfestMissionPassPower_Clear(&passPower);
    switch (beacon->type) {
    case GAME_BEACON_TYPE_GIFT_PASS_POWER:
        id = beacon->payload.gift.passPower;
        passPower.received = TRUE;
        break;
    default:
        return FALSE;
    }
    for (i = 0; i < passPowers->count; i++) {
        if (id == passPowers->others[i].passPower) {
            return FALSE;
        }
    }
    MIi_CpuCopy16(beacon->name, passPower.name, sizeof(beacon->name));
    passPower.passPower = id;
    passPowers->others[passPowers->count++] = passPower;
    return TRUE;
}

u16 FunfestMissionPassPower_FromLogEntry(FunfestMissionPassPower *passPower, const FunfestMissionLogEntry *entry) {
    FunfestMissionPassPower_Clear(passPower);
    passPower->passPower = entry->value;
    passPower->received = FALSE;
    MIi_CpuCopy16(entry->name, passPower->name, 14);
    return passPower->passPower;
}

static void FunfestMissionOffer_Clear(FunfestMissionOffer *offer) {
    MI_CpuFill8(offer, 0, sizeof(FunfestMissionOffer));
    ClearFunfestMissionCfg(&offer->config);
    MIi_CpuClear16(GFL_StringBufGetTerminator(), offer->name, sizeof(offer->name));
}

void FunfestMissionOffers_AddBeacon(LinkFestival *festival, const GameBeacon *beacon) {
    FunfestMissionOffers *offers = &festival->offers;
    FunfestMissionOffer offer;
    int index;

    if (!GameBeacon_HasMissionInfo(beacon)) {
        return;
    }
    index = FunfestMissionOffers_Find(festival, beacon);
    if (index == FUNFEST_MISSION_OFFER_REJECT) {
        return;
    }
    FunfestMissionOffer_Clear(&offer);
    FunfestMissionConfig_FromBeacon(&offer.config, beacon);
    FetchFunfestMissionCfgGimmickID(festival, ((const FunfestMissionInfo *)&beacon->payload)->index,
                                    &offer.config.header);
    MIi_CpuCopy16(beacon->name, offer.name, sizeof(beacon->name));
    UpdateFunfestMissionConfigSecondsTime(&offer.config);
    if (index == FUNFEST_MISSION_OFFER_NEW) {
        offers->entries[offers->count++] = offer;
    } else {
        offers->entries[index] = offer;
    }
    GameBeaconSystem_SetNotice(GAME_BEACON_NOTICE_MISSION);
}

void FunfestMissionOffers_DropExpired(LinkFestival *festival) {
    int i;
    FunfestMissionOffers *offers = &festival->offers;
    int last;

    for (i = 0; i < offers->count; i++) {
        if (!FunfestMissionConfig_HasTimeLeft(&offers->entries[i].config)) {
            last = offers->count - 1;
            if (i < last) {
                MIi_CpuCopy32(&offers->entries[i + 1], &offers->entries[i], sizeof(FunfestMissionOffer) * (last - i));
                if (last > 0) {
                    i--;
                }
            }
            FunfestMissionOffer_Clear(&offers->entries[offers->count - 1]);
            offers->count--;
            if (offers->count == 0) {
                GameBeaconSystem_ClearNotice(GAME_BEACON_NOTICE_MISSION);
            }
        }
    }
}

void FunfestMissionOffers_Remove(LinkFestival *festival, FunfestMissionConfig *config) {
    int i;
    FunfestMissionOffers *offers = &festival->offers;
    int last;

    for (i = 0; i < offers->count; i++) {
        if (FunfestMissionConfig_IsSame(&offers->entries[i].config, config)) {
            last = offers->count - 1;
            if (i < last) {
                MIi_CpuCopy32(&offers->entries[i + 1], &offers->entries[i], sizeof(FunfestMissionOffer) * (last - i));
                if (last > 0) {
                    i--;
                }
            }
            FunfestMissionOffer_Clear(&offers->entries[offers->count - 1]);
            offers->count--;
            if (offers->count == 0) {
                GameBeaconSystem_ClearNotice(GAME_BEACON_NOTICE_MISSION);
            }
        }
    }
}

u8 FunfestMission_GetLogCategory(u32 kind) {
    if (kind >= LOG_KIND_MAX) {
        return 0;
    }
    return FunfestMission_LogCategories[kind];
}

BOOL FunfestMission_IsBeaconInvalid(LinkFestival *festival, const GameBeacon *beacon) {
    FunfestMissionConfig config;
    FunfestMissionInfo *info = &config.info;
    FunfestMissionHeader *header;
    u8 kind;

    FunfestMissionConfig_FromBeacon(&config, beacon);
    header = &config.header;
    if (info->index >= FUNFEST_MISSION_COUNT || info->level >= 4 || config.missionId > FUNFEST_MISSION_SCORE_MAX) {
        return TRUE;
    }
    FetchFunfestMissionCfgGimmickID(festival, info->index, header);
    if (header->version == 3 && !info->isSpecial) {
        return TRUE;
    }
    if (FunfestMission_CheckFuncs[header->kind](info)) {
        return TRUE;
    }
    if (!GameBeacon_HasMissionInfo(beacon)) {
        return FALSE;
    }
    if (info->seconds > FUNFEST_MISSION_SECONDS_MAX || info->count > FUNFEST_MISSION_SCORE_MAX ||
        info->bonusMode >= 3 || info->extraSecondsIndex >= 4 || info->rewardItemCount > 100 ||
        info->rewardItem2Count > 50) {
        return TRUE;
    }
    if (PML_ItemIsDummy(info->rewardItem) || PML_ItemIsUnholdable(info->rewardItem) ||
        info->rewardItem == ITEM_MASTER_BALL) {
        return TRUE;
    }
    if (info->rewardItem2 != 0) {
        if (PML_ItemIsDummy(info->rewardItem2) || PML_ItemIsUnholdable(info->rewardItem2)) {
            return TRUE;
        }
    }
    kind = FunfestMissionLog_GetKind(beacon, 2);
    if (kind == LOG_KIND_NONE) {
        return FALSE;
    }
    switch (FunfestMission_GetLogCategory(kind)) {
    case FUNFEST_MISSION_LOG_CATEGORY_ITEM:
        if (PML_ItemIsDummy(info->logValue)) {
            return TRUE;
        }
        break;
    case FUNFEST_MISSION_LOG_CATEGORY_MOVE:
        if (info->logValue == MOVE_NONE || info->logValue >= MOVE_COUNT) {
            return TRUE;
        }
        break;
    case FUNFEST_MISSION_LOG_CATEGORY_PASS_POWER:
        if (!PassPower_IsIDValid(info->logValue)) {
            return TRUE;
        }
        break;
    case FUNFEST_MISSION_LOG_CATEGORY_SPECIES:
        if (info->logValue == SPECIES_NONE || info->logValue > SPECIES_GENESECT) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static BOOL FunfestMission_IsKind1TargetInvalid(const FunfestMissionInfo *info) {
    if (info->target > SPECIES_GENESECT || info->targetVariant != 0) {
        return TRUE;
    }
    return FALSE;
}

static BOOL FunfestMission_IsKind2TargetInvalid(const FunfestMissionInfo *info) {
    // BUG: the target can't be both, so only a target of 0 is valid
#ifdef BUGFIX
    if (info->target != 0 && info->target != SPECIES_FOONGUS && info->target != SPECIES_AMOONGUSS) {
#else
    if (info->target != 0 && (info->target != SPECIES_FOONGUS || info->target != SPECIES_AMOONGUSS)) {
#endif
        return TRUE;
    }
    if (info->targetVariant != 0) {
        return TRUE;
    }
    return FALSE;
}

static BOOL FunfestMission_IsKind3TargetInvalid(const FunfestMissionInfo *info) {
    if (info->target >= 6) {
        return TRUE;
    }
    if (info->target == 5) {
        if (info->targetVariant >= 27) {
            return TRUE;
        }
    } else if (info->targetVariant != 0) {
        return TRUE;
    }
    return FALSE;
}

static BOOL FunfestMission_IsKind4TargetInvalid(const FunfestMissionInfo *info) {
    if (info->target >= 17 || info->targetVariant != 0) {
        return TRUE;
    }
    return FALSE;
}

static BOOL FunfestMission_IsKind5TargetInvalid(const FunfestMissionInfo *info) {
    u16 max;

    if (info->target >= 9) {
        return TRUE;
    }
    max = FunfestMission_Kind5Max[info->target];
    if (max != 0 && info->targetVariant >= max) {
        return TRUE;
    }
    return FALSE;
}

// The mode of a log entry: a player who joined the mission, a player met, or what a beacon's type says, for an event
// that the mission's target may count (2) or that improved a member's best (3)
enum {
    FUNFEST_MISSION_LOG_MODE_JOINED,
    FUNFEST_MISSION_LOG_MODE_MET,
    FUNFEST_MISSION_LOG_MODE_TARGET,
    FUNFEST_MISSION_LOG_MODE_BEST,
};

// The kind of a log entry
static u8 FunfestMissionLog_GetKind(const GameBeacon *beacon, u32 mode) {
    switch (mode) {
    case FUNFEST_MISSION_LOG_MODE_JOINED:
        return LOG_KIND_JOIN;
    case FUNFEST_MISSION_LOG_MODE_MET:
        return LOG_KIND_MEET;
    default:
        break;
    }
    if (beacon->type == GAME_BEACON_TYPE_MISSION || beacon->type == GAME_BEACON_TYPE_MISSION_OFFER) {
        return LOG_KIND_NONE;
    }
    return beacon->type - 0x3a;
}

// Fills a log entry from a beacon; FALSE when the beacon is not to be logged
static BOOL FunfestMissionLogEntry_FromBeacon(LinkFestival *festival, FunfestMissionLogEntry *entry,
                                              const GameBeacon *beacon, u32 score, u32 mode, u32 own) {
    u8 kind = FunfestMissionLog_GetKind(beacon, mode);

    if (kind == LOG_KIND_NONE) {
        return FALSE;
    }
    FunfestMissionLogEntry_Clear(entry);
    switch (kind) {
    case LOG_KIND_TEXT:
        MIi_CpuCopy16(beacon->payload.mission.text, entry->text, sizeof(beacon->payload.mission.text));
        entry->value = beacon->arg.mission.presetIndex;
        break;
    case LOG_KIND_MEET:
        entry->value = beacon->parentZoneId;
        break;
    default:
        entry->value = ((const FunfestMissionInfo *)&beacon->payload)->logValue;
        // What counts for the player's own mission is logged when the score is given
        if (!own && mode == FUNFEST_MISSION_LOG_MODE_TARGET &&
            FunfestMissionConfig_IsTarget(&festival->config, kind, entry->value)) {
            return FALSE;
        }
        break;
    }
    entry->kind = kind;
    entry->own = own;
    entry->trainerId = beacon->trainerId;
    entry->gender = beacon->gender;
    entry->look = beacon->trainerView;
    entry->score = score;
    MIi_CpuCopy16(beacon->name, entry->name, sizeof(beacon->name));
    return TRUE;
}

// Where the mission of a beacon goes in the offers: the index of its offer when the beacon is newer,
// FUNFEST_MISSION_OFFER_NEW, or FUNFEST_MISSION_OFFER_REJECT
static int FunfestMissionOffers_Find(LinkFestival *festival, const GameBeacon *beacon) {
    FunfestMissionOffers *offers = &festival->offers;
    FunfestMissionConfig config;
    int i;

    FunfestMissionConfig_FromBeacon(&config, beacon);
    for (i = 0; i < offers->count; i++) {
        if (FunfestMissionConfig_IsSame(&offers->entries[i].config, &config)) {
            if (offers->entries[i].config.info.seconds >= config.info.seconds) {
                i = FUNFEST_MISSION_OFFER_REJECT;
            }
            return i;
        }
    }
    if (offers->count >= FUNFEST_MISSION_OFFER_MAX) {
        return FUNFEST_MISSION_OFFER_REJECT;
    }
    if (getStatusOfFunfestMission(festival) != 0 && FunfestMissionConfig_IsSame(&festival->config, &config)) {
        return FUNFEST_MISSION_OFFER_REJECT;
    }
    if (LinkFestival_ShouldSkipOffer(festival, &config)) {
        return FUNFEST_MISSION_OFFER_REJECT;
    }
    return FUNFEST_MISSION_OFFER_NEW;
}
