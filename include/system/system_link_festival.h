#ifndef POKEBW2_SYSTEM_SYSTEM_LINK_FESTIVAL_H
#define POKEBW2_SYSTEM_SYSTEM_LINK_FESTIVAL_H

#include "types.h"
#include "entralink/entralink_rival_select.h"
#include "entralink/funfest_mission/funfest_mission_gimmick.h"
#include "entralink/funfest_mission/funfest_mission_sparkle.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "nitro/math.h"
#include "struct_decls.h"
#include "system/net/net_funfest_mission_beacon.h"

// 8 bytes that the festival keeps in three ways
typedef union {
    // Unused: index is FUNFEST_MISSION_NONE
    struct {
        u32 index : 7;
    } header;
    // A mission the player has seen: its config's first info word and seed
    struct {
        u32 word0;
        u32 seed;
    } mission;
    // Another player in the current mission
    struct {
        u16 trainerId;
        u16 zoneId;
        u32 score;
    } member;
} LinkFestivalRecord;

#define LINK_FESTIVAL_RECORD_COUNT 99

// The player with the highest score of the current mission
typedef struct {
    StringBuf *name;
    u16 score;
    u16 trainerId;
} LinkFestivalBest;

// What LinkFestival_GetRanking tells of the current mission
typedef struct {
    // The players in the mission, with the player
    u8 count;
    // The player's place among them, from 1
    u8 rank;
    u16 score;
    u16 total;
} LinkFestivalRanking;

// The current mission's work, which the festival keeps and each kind of mission uses as its own: the hollows'
// rivals, the people's places and actors, or the sparkles' places
union LinkFestivalMissionWork {
    RivalEntry hollows[224];
    FunfestMissionWork people;
    FunfestSparkleWork sparkle;
};

// The Funfest's work, which the game system holds (GSYS_GetLinkFestival)
struct LinkFestival {
    GameSystem *gsys;
    GameData *gameData;
    // 0 with no mission, 1 once one starts, 2 while its time runs, 3 when it is over
    u8 state : 7;
    // Set when best changes
    u8 bestChanged : 1;
    u8 recordCount;
    // Where the next seen mission goes in records
    u8 recordIndex;
    // The frames between two calls of GameBeaconSystem_SendMission, and those left until the next
    u16 beaconInterval;
    u16 beaconTimer;
    // The total and the player's score that the field's mission panel shows, and the seconds gained that it has not
    // shown yet
    u16 shownTotal;
    u16 shownScore;
    u16 secondsGained;
    u16 zoneId;
    // The total that secondsGained was last raised for
    u16 lastTotal;
    ArcTool *archive;
    // File 0 of the archive: every mission's FunfestMissionHeader (field/fest_mission_data.h)
    FunfestMissionHeader *headers;
    FunfestMissionConfig config;
    // The two parts of config
    FunfestMissionInfo *info;
    // config's FunfestMissionHeader
    FunfestMissionHeader *missionHeader;
    LinkFestivalRecord records[LINK_FESTIVAL_RECORD_COUNT];
    // The current mission
    LinkFestivalRecord current;
    LinkFestivalBest *best;
    // The log that the mission viewer lists, which it moves the entries of log into
    FunfestMissionLog viewLog;
    FunfestMissionLog log;
    FunfestMissionPassPowers passPowers;
    FunfestMissionOffers offers;
    LinkFestivalMissionWork missionWork;
};

// A mission taken from a beacon (FunfestMissionEntry_Clear, FunfestMissionConfig_FromBeacon, LinkFestival_UpdateMember)
struct FunfestMissionEntry {
    FunfestMissionConfig config;
    // The sender, as a member
    LinkFestivalRecord record;
};

FunfestGimmick *Field_GetFunfestGimmick(Field *field);
BOOL FunfestGimmick_IsCurrent(FunfestGimmick *gimmick, u32 type);
// Whether the Hidden Grotto has a Funfest mission
BOOL hollowFunfestMissions(FunfestGimmick *gimmick, u32 id);
// Whether the Funfest mission keeps phenomena off the tile
BOOL FunfestGimmick_IsSparkleOnTile(FunfestGimmick *gimmick, u16 x, u16 z, fx32 height);
// Changes the party of a Funfest mission's battle, when gimmick 5 is current
void FunfestGimmick_BoostPartyLevels(FunfestGimmick *gimmick, PokemonParty *party);
// The number the salesman's messages are offset by, when gimmick 5 is current
u32 FunfestGimmick_IsOnSale(FunfestGimmick *gimmick);
void DeleteFunfestActor(FunfestGimmick *gimmick, u16 zoneId, u8 actorIndex);
void FunfestGimmick_StartMission(FunfestGimmick *gimmick);
BOOL FunfestGimmick_EndMission(FunfestGimmick *gimmick);
// The event of the Funfest mission at a grid or rail position, or NULL
GameEvent *FunfestGimmick_CheckEventGrid(FunfestGimmick *gimmick, const VecFx32 *position);
GameEvent *FunfestGimmick_CheckEventRail(FunfestGimmick *gimmick, const RailPosition *position);
u32 LinkFestival_GetNormalChangeBGMID(LinkFestival *festival);
FunfestMissionConfig *GetFunfestMissionCfg(LinkFestival *festival);
// Overlay 12's fest_mission_field.c: the zone a mission uses in place of a zone, a random state seeded for the
// mission, a random number below max that the list doesn't have, and the mission's work on entering a zone
u16 FunfestMission_GetMissionZone(u16 zoneId);
void FunfestMission_InitRand(u32 seed, int skip, MATHRandContext32 *rand);
u32 FunfestMission_RandExcluding(MATHRandContext32 *rand, u32 max, const u32 *list, int count);
LinkFestival *CreateLinkFestival(HeapID heapId, GameSystem *gsys);
void FreeLinkFestival(LinkFestival *festival);
void LinkFestival_Update(LinkFestival *festival);
// Copies the current mission's beacon data to info, with value
void LinkFestival_FillMissionInfo(LinkFestival *festival, FunfestMissionInfo *info, u16 value);
// The player's score in the mission
u16 LinkFestival_GetScore(LinkFestival *festival);
// The mission's seconds left
u16 LinkFestival_GetSecondsLeft(LinkFestival *festival);
void LinkFestival_GetRanking(LinkFestival *festival, LinkFestivalRanking *ranking);
FunfestMissionLog *LinkFestival_GetLog(LinkFestival *festival);
FunfestMissionLog *LinkFestival_GetViewLog(LinkFestival *festival);
FunfestMissionPassPowers *LinkFestival_GetPassPowers(LinkFestival *festival);
// Copies a mission's FunfestMissionHeader to dest
void FetchFunfestMissionCfgGimmickID(LinkFestival *festival, u8 index, FunfestMissionHeader *dest);
void LinkFestival_StartMission(LinkFestival *festival, const FunfestMissionConfig *mission, u8 joined);
void LinkFestival_SetState(LinkFestival *festival, u32 state);
int LinkFestival_GetState(LinkFestival *festival);
u16 LinkFestival_GetShownTotal(LinkFestival *festival);
u16 LinkFestival_GetShownScore(LinkFestival *festival);
void LinkFestival_SetShownTotal(LinkFestival *festival, u16 value);
u16 LinkFestival_GetSecondsGained(LinkFestival *festival);
void LinkFestival_ClearSecondsGained(LinkFestival *festival);
BOOL LinkFestival_IsNewZoneFromOutside(LinkFestival *festival, u16 zoneId);
// Whether the festival's total has reached what the mission wants; total gets it
BOOL LinkFestival_IsTargetReached(LinkFestival *festival, u32 *total);
// Ends the mission when it is cleared or out of time, and says whether it did
BOOL LinkFestival_IsMissionOver(LinkFestival *festival);
u32 LinkFestival_AddMissionScore(GameSystem *gsys, u32 kind, u32 value);
// The players in the mission, or 0 without one
int LinkFestival_GetMemberCount(LinkFestival *festival);
// Remembers a mission seen while none is on
void LinkFestival_AddRecord(LinkFestival *festival, FunfestMissionConfig *config);
// Whether a mission of a beacon is not to be offered
BOOL LinkFestival_ShouldSkipOffer(LinkFestival *festival, FunfestMissionConfig *config);
// A score for best: the player's own when name is NULL
void LinkFestival_UpdateBest(LinkFestival *festival, u16 trainerId, u16 value, StringBuf *name);
BOOL LinkFestival_IsBestChanged(LinkFestival *festival);
BOOL LinkFestival_IsBestMine(LinkFestival *festival);
void LinkFestival_GetBest(LinkFestival *festival, LinkFestivalBest *dest);
LinkFestivalBest *LinkFestivalBest_Create(HeapID heapId);
void LinkFestivalBest_Free(LinkFestivalBest *best);
void FunfestMissionEntry_Clear(FunfestMissionEntry *entry);
int LinkFestival_UpdateMember(LinkFestival *festival, FunfestMissionEntry *entry, u32 *out);
void LinkFestival_StartTimer(LinkFestival *festival, u32 unused);
u32 Survey_GetRankMessageID(u32 rank);
FieldFunfestMissionInfo *FieldFunfestMissionInfo_Create(GameSystem *gsys, HeapID heapId);
void FieldFunfestMissionInfo_Free(FieldFunfestMissionInfo *work);
void FieldFunfestMissionInfo_Update(FieldFunfestMissionInfo *work);
void FieldFunfestMissionInfo_UpdateDisplay(FieldFunfestMissionInfo *work);
FunfestGimmick *FunfestGimmick_Create(GameSystem *gsys, Field *field, HeapID heapId);
void FunfestGimmick_Free(FunfestGimmick *gimmick);
void FunfestGimmick_BindActorSystem(FunfestGimmick *gimmick, MMSystem *actorSystem);
void FunfestGimmick_BindPlayer(FunfestGimmick *gimmick, FieldEffects *effects, FieldPlayer *player);
void FunfestGimmick_DeleteSparkles(FunfestGimmick *gimmick);
void FunfestGimmick_OnZoneEnter(FunfestGimmick *gimmick);

LinkFestivalMissionWork *LinkFestival_GetMissionWork(LinkFestival *festival);

// GetNormalChangeBGMID leaves the current music in place.
#define LINK_FESTIVAL_BGM_NO_CHANGE 0xffffffff

#endif // POKEBW2_SYSTEM_SYSTEM_LINK_FESTIVAL_H
