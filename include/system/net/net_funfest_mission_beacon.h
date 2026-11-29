#ifndef POKEBW2_SYSTEM_NET_NET_FUNFEST_MISSION_BEACON_H
#define POKEBW2_SYSTEM_NET_NET_FUNFEST_MISSION_BEACON_H

#include "types.h"
#include "gfl/text/text_string_buffer.h"
#include "struct_decls.h"
#include "system/system_funfest_mission.h"

// The lists the festival keeps of a Funfest mission (fest_mission_beacon.c, a guessed name): the log of what its
// players did, the Pass Powers they gave and the missions that other players offer

// A line of the mission's log: what a player did
typedef struct {
    u16 name[8];
    // The text of a LOG_KIND_TEXT
    u16 text[9];
    u16 trainerId;
    // Whether the player is the one who started the mission, or this game's player
    u8 own : 1;
    u8 gender : 1;
    u8 look : 6;
    // A LOG_KIND_*: the beacon's type - 0x3a for the rest
    u8 kind;
    // What the line is about, by FunfestMission_LogCategories
    u16 value;
    u16 score;
} FunfestMissionLogEntry;

// The kinds of a log entry: the player started or joined the mission, a player was met, a Pass Power was used, a
// player's words
enum {
    LOG_KIND_NONE,
    LOG_KIND_START,
    LOG_KIND_JOIN,
    LOG_KIND_MEET,
    LOG_KIND_PASS_POWER = 15,
    // Pokémon defeated and caught, the targets of the missions of kind 1 and of MISSION_FLAGS
    LOG_KIND_KIND1_DEFEATED = 19,
    LOG_KIND_KIND1_CAUGHT,
    LOG_KIND_FLAGS_DEFEATED,
    LOG_KIND_FLAGS_CAUGHT,
    // An item found, MISSION_SPARKLE's target
    LOG_KIND_SPARKLE_FOUND,
    // The bell rung, the first of MISSION_HOLLOW's targets, which the mission's target counts from
    LOG_KIND_RANG_BELL,
    // A lost child helped, the first of MISSION_PEOPLE's targets, which the mission's target counts from
    LOG_KIND_HELPED_LOST_CHILD = 30,
    LOG_KIND_TEXT = 45,
    LOG_KIND_MAX,
};

#define FUNFEST_MISSION_LOG_MAX 30

typedef struct {
    FunfestMissionLogEntry entries[FUNFEST_MISSION_LOG_MAX];
    u8 newestIndex;
    u8 count;
    u8 top;
} FunfestMissionLog;

// A Pass Power a player gave during the mission
typedef struct {
    u16 name[8];
    u16 passPower;
    // Whether a beacon gave it
    u16 received;
} FunfestMissionPassPower;

#define FUNFEST_MISSION_PASS_POWER_MAX 2

typedef struct {
    FunfestMissionPassPower own;
    FunfestMissionPassPower others[FUNFEST_MISSION_PASS_POWER_MAX];
    s32 count;
} FunfestMissionPassPowers;

// A mission another player is running, which the player can join
typedef struct {
    u16 name[8];
    FunfestMissionConfig config;
} FunfestMissionOffer;

#define FUNFEST_MISSION_OFFER_MAX 3

typedef struct {
    FunfestMissionOffer entries[FUNFEST_MISSION_OFFER_MAX];
    s32 count;
} FunfestMissionOffers;

void FunfestMissionLogEntry_Clear(FunfestMissionLogEntry *entry);
void FunfestMissionLogEntry_GetName(const FunfestMissionLogEntry *entry, StringBuf *dest);
void FunfestMissionLog_Clear(FunfestMissionLog *log);
// Logs what a beacon says its player did
void FunfestMissionLog_AddBeacon(LinkFestival *festival, const GameBeacon *beacon, u32 score, u32 mode, u32 own);
// Logs that the player started or joined the mission
void FunfestMissionLog_AddPlayer(FunfestMissionLog *log, GameData *gameData, u8 joined);

void FunfestMissionPassPower_Clear(FunfestMissionPassPower *passPower);
void FunfestMissionPassPowers_Clear(FunfestMissionPassPowers *passPowers);
// Takes the Pass Power of a beacon of type 0x32, once
BOOL FunfestMissionPassPowers_AddBeacon(FunfestMissionPassPowers *passPowers, const GameBeacon *beacon);
// The Pass Power of a log entry
u16 FunfestMissionPassPower_FromLogEntry(FunfestMissionPassPower *passPower, const FunfestMissionLogEntry *entry);

// Keeps the mission of a beacon as an offer
void FunfestMissionOffers_AddBeacon(LinkFestival *festival, const GameBeacon *beacon);
// Drops the offers that are running out of time
void FunfestMissionOffers_DropExpired(LinkFestival *festival);
// Drops the offer of a mission
void FunfestMissionOffers_Remove(LinkFestival *festival, FunfestMissionConfig *config);
// What a log entry's value is, by its kind
u8 FunfestMission_GetLogCategory(u32 kind);
// Whether a beacon's mission is not a valid one
BOOL FunfestMission_IsBeaconInvalid(LinkFestival *festival, const GameBeacon *beacon);

#endif // POKEBW2_SYSTEM_NET_NET_FUNFEST_MISSION_BEACON_H
