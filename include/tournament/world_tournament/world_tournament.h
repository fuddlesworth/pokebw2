#ifndef POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_H
#define POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/math.h"
#include "pml/pml_pokemon_regulation.h"
#include "struct_decls.h"
#include "system/save_data/save_data_extra_block.h"

// The Pokémon World Tournament: overlay 55's wbt_system.c, wbt_tool.c, wbt_setup.c and wbt_party.c, and the script
// plugins 6 (the entrance, with overlay 56) and 7 (the stadium, with overlay 57) that share overlay 55

// Tournament IDs, in PWT_TOURNAMENT_INFO order; the first Driftveil visit uses a separate ID.
enum {
    WORLD_TOURNAMENT_TOURNAMENT_NONE = 0,
    WORLD_TOURNAMENT_TOURNAMENT_CHAMPIONS = 1,
    WORLD_TOURNAMENT_TOURNAMENT_TYPE_EXPERT = 2,
    WORLD_TOURNAMENT_TOURNAMENT_DOWNLOADED = 3,
    WORLD_TOURNAMENT_TOURNAMENT_DRIFTVEIL = 4,
    WORLD_TOURNAMENT_TOURNAMENT_UNOVA_LEADERS = 5,
    WORLD_TOURNAMENT_TOURNAMENT_KANTO_LEADERS = 6,
    WORLD_TOURNAMENT_TOURNAMENT_JOHTO_LEADERS = 7,
    WORLD_TOURNAMENT_TOURNAMENT_HOENN_LEADERS = 8,
    WORLD_TOURNAMENT_TOURNAMENT_SINNOH_LEADERS = 9,
    WORLD_TOURNAMENT_TOURNAMENT_WORLD_LEADERS = 10,
    WORLD_TOURNAMENT_TOURNAMENT_DRIFTVEIL_FIRST = 11,
    WORLD_TOURNAMENT_TOURNAMENT_RENTAL = 12,
    WORLD_TOURNAMENT_TOURNAMENT_RENTAL_MASTER = 13,
    WORLD_TOURNAMENT_TOURNAMENT_MIX = 14,
    WORLD_TOURNAMENT_TOURNAMENT_MIX_MASTER = 15,
    WORLD_TOURNAMENT_TOURNAMENT_MAX = 16,
};

// Save records 0 to 16 are the Type Expert Tournament's Pokemon types.
enum {
    WORLD_TOURNAMENT_RECORD_CHAMPIONS = 17,
    WORLD_TOURNAMENT_RECORD_DRIFTVEIL = 18,
    WORLD_TOURNAMENT_RECORD_UNOVA_LEADERS = 19,
    WORLD_TOURNAMENT_RECORD_KANTO_LEADERS = 20,
    WORLD_TOURNAMENT_RECORD_JOHTO_LEADERS = 21,
    WORLD_TOURNAMENT_RECORD_HOENN_LEADERS = 22,
    WORLD_TOURNAMENT_RECORD_SINNOH_LEADERS = 23,
    WORLD_TOURNAMENT_RECORD_WORLD_LEADERS = 24,
    WORLD_TOURNAMENT_RECORD_RENTAL = 25,
    WORLD_TOURNAMENT_RECORD_RENTAL_MASTER = 26,
    WORLD_TOURNAMENT_RECORD_MIX = 27,
    WORLD_TOURNAMENT_RECORD_MIX_MASTER = 28,
    WORLD_TOURNAMENT_RECORD_MAX = 29,
};

// Rule groups: the unrestricted and restricted regulation tables, type rules, or a download.
enum {
    WORLD_TOURNAMENT_TOURNAMENT_KIND_UNRESTRICTED = 0,
    WORLD_TOURNAMENT_TOURNAMENT_KIND_RESTRICTED = 1,
    WORLD_TOURNAMENT_TOURNAMENT_KIND_TYPE_EXPERT = 2,
    WORLD_TOURNAMENT_TOURNAMENT_KIND_DOWNLOADED = 4,
};

// The four battle styles; MAX is the initial, unselected value.
enum {
    WORLD_TOURNAMENT_STYLE_SINGLE = 0,
    WORLD_TOURNAMENT_STYLE_DOUBLE = 1,
    WORLD_TOURNAMENT_STYLE_TRIPLE = 2,
    WORLD_TOURNAMENT_STYLE_ROTATION = 3,
    WORLD_TOURNAMENT_STYLE_COUNT = 4,
};

// Script stages: preview before the first match, the three matches, then completion.
enum {
    WORLD_TOURNAMENT_ROUND_NONE = 0,
    WORLD_TOURNAMENT_ROUND_PREVIEW = 1,
    WORLD_TOURNAMENT_ROUND_FIRST = 2,
    WORLD_TOURNAMENT_ROUND_SEMIFINAL = 3,
    WORLD_TOURNAMENT_ROUND_FINAL = 4,
    WORLD_TOURNAMENT_ROUND_COMPLETE = 5,
};

// Rental file pools; mixed mode takes three from the second pool before the first.
enum {
    WORLD_TOURNAMENT_RENTAL_MODE_FIRST_POOL = 0,
    WORLD_TOURNAMENT_RENTAL_MODE_SECOND_POOL = 1,
    WORLD_TOURNAMENT_RENTAL_MODE_MIXED_POOLS = 2,
};

// A Trainer of the tournaments, from arc 247
typedef struct {
    u8 type;
    u8 gender;
    u16 objCode;
    u8 trainerClass;
    // Whether the Trainer takes part in tournaments 11, 4, 10, 12, 14, 13 and 15, from bit 0
    u8 inTournament11 : 1;
    u8 inTournament4 : 1;
    u8 inTournament10 : 1;
    u8 inTournament12 : 1;
    u8 inTournament14 : 1;
    u8 inTournament13 : 1;
    u8 inTournament15 : 1;
    u8 padding : 1;
    // The tournament that only has this Trainer, for tournaments 1 and 5 to 9
    u8 tournament;
    // The type the Type Expert Tournament picks the Trainer for, where TYPE_NULL is any
    u8 expertType;
    u8 rank : 3;
    u8 iv : 5;
    u8 padding9;
    // The music of the battle against the Trainer and of winning it
    u16 bgm;
    u16 windowBgm;
    // Nonzero when the Trainer has a special Pokémon
    u16 specialPokemon;
} WorldTournamentTrainer;

typedef struct {
    u32 count;
    WorldTournamentTrainer trainers[];
} WorldTournamentTrainers;

// One of the eight Trainers of a tournament
typedef struct {
    u8 kind : 3;
    u8 gender : 1;
    u8 rank : 3; // The Trainer's rank, which decides a match between ranks that differ
    u8 hasSpecialPokemon : 1;
    u8 type;
    u8 trainerId;
    u8 iv : 6;
    u8 downloadedRound : 2;
    u16 objCode;
    u16 trainerClass : 12;
    // The battle's AI: bits 0 to 2 are AI flags 0 to 2, and bit 3 is AI flag 7
    u16 aiBits : 4;
    StringBuf *name;
    StringBuf *className;
} WorldTournamentEntrant;

// WorldTournamentEntrant's kind
enum {
    WORLD_TOURNAMENT_ENTRANT_KIND_TABLE,
    WORLD_TOURNAMENT_ENTRANT_KIND_DOWNLOADED,
    WORLD_TOURNAMENT_ENTRANT_KIND_DOWNLOADED_TABLE,
    WORLD_TOURNAMENT_ENTRANT_KIND_PLAYER,
};

// The result of a match of the bracket: whether the first Trainer won, and how
typedef struct {
    u8 firstWon;
    u8 score;
} WorldTournamentMatch;

struct WorldTournamentSystem {
    HeapID heapId;
    u8 padding2[2];
    // Clear the saved opponent slots even when the player wins.
    BOOL clearOpponentSlots;
    WorldTournamentTrainers *trainers;
    u32 tournament;
    // The battle style, which starts out as 4, out of range
    u32 style;
    u32 category;
    u32 round;
    // The Type Expert Tournament's type
    u8 type;
    u8 downloadSlot;
    // The map's season, rolled when the tournament starts
    u8 season;
    u8 padding1F;
    u64 seed;
    MATHRandContext32 rand;
    WorldTournamentEntrant entrants[8];
    WorldTournamentMatch matches[7];
    Regulation regulation;
    // The rule WorldTournamentSystem_GetExtraRule makes for the party screen
    RegulationExtraRule extraRule;
    u8 padding18E[2];
    // Whether the downloaded tournament of the slot downloadSlot is in the save and its checksum holds
    BOOL downloadValid;
    // The downloaded tournament, copied from the save: its entrant slots are the kind and rank of the seven Trainers it
    // picks, from the second
    WorldTournamentDownloadNetData download;
    u8 useBattleBox;
    u8 padding13A9[3];
    // The Battle Box's party
    PokemonParty *battleBoxParty;
    u8 castSlots[6];
    // The Pokémon the party screen showed the summary of, and how it ended
    u16 listIndex;
    u16 listResult;
    u8 padding13BA[2];
    PokemonParty *playerParty;
    PokemonParty *opponentParty;
    // All rental candidates before entry, then the original selected team restored when picks reset.
    PokemonParty *initialParty;
    u8 picks[4];
    WorldTournamentPartyList *partyList;
    u8 padding13d0[4];
    // The opponent's lines when it loses and when it wins, which the battle shows
    StringBuf *trainerLoseMessage;
    StringBuf *trainerWinMessage;
    // One for each round. Tournaments 1 and 10 award their total as Battle Points
    u8 roundRemaining[3];
    u8 padding13DF;
    // The script variable that plugin 6 passes with EventWorldTournamentPokemonSelect_Create's event
    u16 *resultVar;
    u32 rentalMode;
};

// A tournament's type, from overlay 36's table of tournaments 1 to 15
typedef struct {
    u16 name;
    // Which of the save's 29 counts the tournament's wins go to. The Type Expert Tournament, tournament 2, counts
    // each of the 17 types in 0 to 16 instead
    u8 record;
    u8 category;
    u8 kind;
    // Which of the arcs of Trainers the tournament takes its Trainers from
    u8 trainerArc;
    // The Battle Points for winning, by battle style
    u8 battlePoints[4];
} WorldTournamentTournamentInfo;

extern const WorldTournamentTournamentInfo PWT_TOURNAMENT_INFO[15];

const WorldTournamentTournamentInfo *GetPWTTournamentInfo(s32 tournament);

void LoadPWTTournamentTypeText(HeapID heapId, u32 tournament, StringBuf *stringBuffer);

// The overworld setup of the tournament's Trainers, which overlay 22 shows
typedef struct {
    StringBuf *name;
    s16 resourceIndex;
    u8 face;
    u8 gender;
    u8 rank;
    u8 type;
    u8 isPlayer;
    u8 padB;
} WorldTournamentSetupEntrant;

typedef struct {
    u32 firstWon;
    u8 message;
    u8 pad5[3];
} WorldTournamentSetupMatch;

typedef struct {
    GameSystem *gsys;
    u32 mode;
    WorldTournamentSetupEntrant entrants[8];
    WorldTournamentSetupMatch firstRound[4];
    WorldTournamentSetupMatch secondRound[2];
    StringBuf *tournamentName;
    StringBuf *styleName;
    // Whether the list screen runs through EventFieldSubprocessTransition_Create
    u32 useTransition;
} WorldTournamentSetup;

// wbt_system.c
WorldTournamentSystem *WorldTournamentSystem_Create(HeapID heapId, BOOL clearOpponentSlots);
void WorldTournamentSystem_Free(WorldTournamentSystem *sys);
void WorldTournamentSystem_SetTournament(WorldTournamentSystem *sys, u32 tournament);
u32 WorldTournamentSystem_GetTournament(WorldTournamentSystem *sys);
void WorldTournamentSystem_SetStyle(WorldTournamentSystem *sys, u32 style);
u32 WorldTournamentSystem_GetStyle(WorldTournamentSystem *sys);
void WorldTournamentSystem_SetType(WorldTournamentSystem *sys, u8 type);
u8 WorldTournamentSystem_GetType(WorldTournamentSystem *sys);
void WorldTournamentSystem_SetCategory(WorldTournamentSystem *sys, u32 value);
u32 WorldTournamentSystem_GetCategory(WorldTournamentSystem *sys);
void WorldTournamentSystem_SetRound(WorldTournamentSystem *sys, u32 round);
u32 WorldTournamentSystem_GetRound(WorldTournamentSystem *sys);
u64 WorldTournamentSystem_GetSeed(WorldTournamentSystem *sys);
void WorldTournamentSystem_SetDownloadSlot(WorldTournamentSystem *sys, u8 value);
u8 WorldTournamentSystem_GetDownloadSlot(WorldTournamentSystem *sys);
void WorldTournamentSystem_SetResultVar(WorldTournamentSystem *sys, u16 *var);
u16 *WorldTournamentSystem_GetResultVar(WorldTournamentSystem *sys);
void WorldTournamentSystem_SetUseBattleBox(WorldTournamentSystem *sys, u8 value);
void WorldTournamentSystem_SetPartyList(WorldTournamentSystem *sys, WorldTournamentPartyList *list);
WorldTournamentPartyList *WorldTournamentSystem_GetPartyList(WorldTournamentSystem *sys);
void WorldTournamentSystem_SetRentalMode(WorldTournamentSystem *sys, u32 value);
WorldTournamentEntrant *WorldTournamentSystem_GetEntrant(WorldTournamentSystem *sys, u32 index);
WorldTournamentEntrant *WorldTournamentSystem_GetPlayerEntrant(WorldTournamentSystem *sys);
void WorldTournamentSystem_LoadTournamentName(WorldTournamentSystem *sys, u32 tournament, StringBuf *stringBuffer);
PokemonParty *WorldTournamentSystem_GetPlayerParty(WorldTournamentSystem *sys);
PokemonParty *WorldTournamentSystem_GetOpponentParty(WorldTournamentSystem *sys);
// The number of Pokémon each Trainer enters with, by the battle style
u32 WorldTournamentSystem_GetEntryCount(WorldTournamentSystem *sys);
u32 WorldTournamentEntrant_GetRank(WorldTournamentEntrant *entrant);
u8 WorldTournamentEntrant_GetIv(WorldTournamentEntrant *entrant);
u32 WorldTournamentEntrant_GetDownloadedRound(WorldTournamentEntrant *entrant);
u8 WorldTournamentEntrant_GetTrainerId(WorldTournamentEntrant *entrant);
u16 WorldTournamentEntrant_GetTrainerClass(WorldTournamentEntrant *entrant);
u32 WorldTournamentEntrant_GetKind(WorldTournamentEntrant *entrant);
void WorldTournamentEntrant_GetName(const WorldTournamentEntrant *entrant, StringBuf *dest);
u32 WorldTournamentEntrant_HasSpecialPokemon(WorldTournamentEntrant *entrant);
void WorldTournamentSystem_SetPickedParty(WorldTournamentSystem *sys, GameData *gameData);
u8 WorldTournamentSystem_GetRegulationId(WorldTournamentSystem *sys);
Regulation *WorldTournamentSystem_GetRegulation(WorldTournamentSystem *sys);
RegulationExtraRule *WorldTournamentSystem_GetExtraRule(WorldTournamentSystem *sys);
u32 WorldTournamentSystem_GetOpponentSeat(WorldTournamentSystem *sys);
void WorldTournamentSystem_PlayFirstRounds(WorldTournamentSystem *sys, MATHRandContext32 *rand);

// wbt_tool.c
// Load a Trainer's name and Trainer class from message files 409 and 410
void WorldTournamentTool_LoadTrainerName(HeapID heapId, u32 message, StringBuf *stringBuffer);
void WorldTournamentTool_LoadTrainerClassName(HeapID heapId, u32 message, StringBuf *stringBuffer);
WorldTournamentTrainers *WorldTournamentTrainers_Load(HeapID heapId);
void WorldTournamentTrainers_Free(WorldTournamentTrainers *trainers);
void WorldTournamentTrainers_Get(WorldTournamentTrainers *trainers, u32 index, WorldTournamentTrainer *dest);
BOOL WorldTournamentTrainers_IsValid(WorldTournamentTrainers *trainers, u8 index);
u16 WorldTournamentTrainers_GetObjCode(WorldTournamentTrainers *trainers, u8 index);
int WorldTournamentTrainers_GetRank(WorldTournamentTrainers *trainers, u8 index);
// The battle styles: single, double, triple and rotation
void WorldTournamentStyle_LoadName(int style, StringBuf *stringBuffer);
u8 WorldTournamentStyle_GetPokemonCount(int style);
u32 WorldTournamentStyle_GetBattleMode(int style);
int WorldTournamentStyle_Clamp(int style);
// The type that most of the party's Pokémon have, or a random one of those that tie
u8 WorldTournamentTool_GetPartyMainType(PokemonParty *party, u64 seed);
// Whether the tournament is open, by the wins that the save counts
BOOL WorldTournamentTournament_IsOpen(GameData *gameData, u32 tournament);
// Whether winning the tournament would open another
BOOL WorldTournamentTournament_WouldOpen(GameData *gameData, u32 won, u32 tournament);
// The save's count of the tournament, where type is the Type Expert Tournament's
u32 WorldTournamentTournament_GetRecord(u32 tournament, u32 type);
// The tournament whose wins a count of the save counts
u32 WorldTournamentTournament_FromRecord(int record);
u32 WorldTournamentTournament_GetKind(u32 tournament);
BOOL WorldTournamentTournament_IsInCategory(u32 tournament, u32 value);
u16 WorldTournamentTournament_GetTrainerArc(u32 tournament);
// The Battle Points for winning the tournament in the battle style
u32 WorldTournamentTournament_GetBattlePoints(u32 tournament, int style);
u8 WorldTournamentTool_GetDownloadedTrainerClass(u32 index);

// What wbt_setup.c fills in for overlay 326's screens
typedef struct {
    u32 unk0;
    // TRUE when the record screen closes with X, FALSE when it closes with Return or B.
    u16 *closedWithXVar;
    WorldTournamentSave *save;
    PlayerInfo *playerInfo;
    // Whether the tournament of each of the save's counts is open
    u8 open[29];
} WorldTournamentOv326Param;

typedef struct {
    GameSystem *gsys;
    // Address of the twelve received tournament records; its original integer type is retained.
    u32 downloadBuffer;
    u32 mode;
    // The script variables that get whether the player answered yes, and the slot picked from 1, or 0
    u16 *yesVar;
    u16 *slotVar;
} WorldTournamentOv326Param2;

// wbt_setup.c
WorldTournamentSetup *WorldTournamentSetup_Create(HeapID heapId, GameSystem *gsys);
void WorldTournamentSetup_Free(WorldTournamentSetup *setup);
void WorldTournamentSetup_Load(GameSystem *gsys, WorldTournamentSystem *sys, WorldTournamentSetup *setup);
WorldTournamentOv326Param *WorldTournamentSetup_CreateWinRecordParam(HeapID heapId, GameSystem *gsys, u16 *var);
void WorldTournamentSetup_FreeWinRecordParam(WorldTournamentOv326Param *param);
WorldTournamentOv326Param2 *WorldTournamentSetup_CreateDownloadParam(HeapID heapId, GameSystem *gsys, u32 mode,
                                                                     u16 *yesVar, u16 *slotVar);
void WorldTournamentSetup_FreeDownloadParam(WorldTournamentOv326Param2 *param);

// wbt_party.c
// What a party picked from the Battle Subway's Pokémon may not repeat: the species, unless allowSameSpecies is set, the
// held items and the Pokémon files, each a list of 12
typedef struct {
    u32 allowSameSpecies;
    u16 speciesCount;
    u16 itemCount;
    u16 fileCount;
    u16 *species;
    u16 *items;
    // 0xffff for none
    u16 *files;
} WorldTournamentPartyFilter;

WorldTournamentPartyFilter *WorldTournamentPartyFilter_Create(HeapID heapId, u32 tournament);
void WorldTournamentPartyFilter_Free(WorldTournamentPartyFilter *filter);
void WorldTournamentPartyFilter_AddItem(WorldTournamentPartyFilter *filter, u16 item);
void WorldTournamentPartyFilter_AddSpecies(WorldTournamentPartyFilter *filter, u16 species);
void WorldTournamentPartyFilter_AddFile(WorldTournamentPartyFilter *filter, s16 file);
// Picks count of the files at random, as the filter allows, and adds them to the filter
void WorldTournamentParty_PickFiles(u16 *dest, WorldTournamentPartyFilter *filter, HeapID heapId, u16 fileCount,
                                    const u16 *files, u32 arcId, u8 count, MATHRandContext32 *rand);
void WorldTournamentParty_MakeRentalParty(WorldTournamentSystem *sys, u32 rentalMode, PlayerInfo *playerInfo,
                                          u16 placeName);
void WorldTournamentParty_MakeOpponentParty(WorldTournamentSystem *sys);

#endif // POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_H
