#ifndef POKEBW2_SYSTEM_SAVE_DATA_SAVE_DATA_POKESTAR_H
#define POKEBW2_SYSTEM_SAVE_DATA_SAVE_DATA_POKESTAR_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"
#include "system/battle/battle_record.h"
#include <stddef.h>

// Pokéstar Studios, which the game calls Pokewood. Its progress is save block 0x47 (PokestarSave), and the movies
// downloaded into it are extra save data, which the Pokewood block is loaded from

// The number of movies. Each of the save's flag lists has a flag for each
#define POKESTAR_MOVIE_COUNT 40

// A movie's best result, which the save keeps for each movie
typedef struct {
    s32 score;
    // PokemonIcon_PackSpecies of each Pokémon of the cast: its species, form and sex
    u16 cast[6];
    // Set once the movie has a record, and whether that record was beaten and PokestarSave_MarkRecordSeen has not seen
    // it yet
    u8 hasRecord;
    u8 isNewRecord;
    // A bit for each Pokémon of the cast whose Pokéstar fame is at level 2 or more
    u8 famousCast;
    u8 padding13;
} PokestarRecord;

// BattleSetup fields that only Pokéstar Studios' block keeps
typedef struct {
    u32 movie;
    u32 ending;
    u8 studioChoices[0x14];
} PokestarBattleInfo;

// The setup of a Pokéstar Studios battle, which getPokestarBlock returns.
typedef struct {
    BattleRecordSetup setup;
    PokestarBattleInfo info;
    u32 dataSize;
    u8 data[0x164];
    BattleRecordParty party;
    BattleRecordClient client;
    u16 trainerClass;
    // The battle setup's audienceCount and studioCast
    u8 audienceCount;
    u8 studioCast;
    // When the movie was saved: the year, month, day and day of the week, and the hour, minute and second, a byte
    // each from the top
    u32 date;
    u32 time;
    u32 score;
    // getCRC16 of everything before it
    u32 crc;
} PokestarBlock; // size: 0x4b4

// The size that the block's CRC covers
#define POKESTAR_BLOCK_CRC_SIZE offsetof(PokestarBlock, crc)
// The size of the extra save block that holds a movie, and of the buffer the block is loaded into
#define POKESTAR_EXTRA_BLOCK_SIZE 0x600
// The downloaded movies the save has room for
#define POKESTAR_DOWNLOAD_SLOT_COUNT 8

// The fields of the loaded movie that Pokestar_GetLoadedMovieField gives
enum {
    POKESTAR_BLOCK_FIELD_MOVIE,
    POKESTAR_BLOCK_FIELD_ENDING,
    // Makes the party Pokémon that the second argument points to of a Pokémon of the cast, and gives 1
    POKESTAR_BLOCK_FIELD_PKM_0,
    POKESTAR_BLOCK_FIELD_PKM_5 = POKESTAR_BLOCK_FIELD_PKM_0 + 5,
    POKESTAR_BLOCK_FIELD_AUDIENCE_COUNT,
    POKESTAR_BLOCK_FIELD_STUDIO_CAST,
    POKESTAR_BLOCK_FIELD_DATE,
    POKESTAR_BLOCK_FIELD_TIME,
    POKESTAR_BLOCK_FIELD_SCORE,
};

// The flag lists of the save, with a flag for each movie
enum {
    POKESTAR_FLAG_LIST_UNLOCKED = 0,
    POKESTAR_FLAG_LIST_FILMED = 1,
    POKESTAR_FLAG_LIST_HIT_ENDING = 2,
    POKESTAR_FLAG_LIST_ANNOUNCED = 3,
    POKESTAR_FLAG_LIST_STRANGE_ENDING = 4,
    POKESTAR_FLAG_LIST_WATCHED = 5,
    POKESTAR_FLAG_LIST_FLOP_ENDING = 6,
};

#define POKESTAR_FLAG_LIST_COUNT 7
#define POKESTAR_FLAG_WORDS ((POKESTAR_MOVIE_COUNT + 31) / 32)
#define POKESTAR_SLOT_COUNT 8
#define POKESTAR_LAST_SERIES_COUNT 4

// Block 0x47 (pokewood_savedata.c, a descriptive name)
struct PokestarSave {
    // Flag list 0, the movies that can be filmed
    u32 unlockedMovies[POKESTAR_FLAG_WORDS];
    // Flag list 1, the movies that have been filmed
    u32 filmedMovies[POKESTAR_FLAG_WORDS];
    u32 hitEndings[POKESTAR_FLAG_WORDS];
    // Flag list 3, the unlocked movies that the scripts have announced
    u32 announcedMovies[POKESTAR_FLAG_WORDS];
    // Whether the movie of each slot has been watched, cleared when a new one is filmed into it
    u8 slotWatched[POKESTAR_SLOT_COUNT];
    PokestarRecord records[POKESTAR_MOVIE_COUNT];
    // The points, 0 to 99, that give the level from 0 to 4
    s16 levelPoints;
    // A bit for each of those levels
    s16 levelBits;
    // The series (plus 1, 0 for none) of the last movies filmed, from the newest
    u8 lastSeries[POKESTAR_LAST_SERIES_COUNT];
    u32 strangeEndings[POKESTAR_FLAG_WORDS];
    u32 watchedMovies[POKESTAR_FLAG_WORDS];
    u32 flopEndings[POKESTAR_FLAG_WORDS];
    u8 padding368[0x7c];
}; // size: 0x3e4

// The block's size and its initial state
u32 PokestarSave_GetSize(void);
void PokestarSave_Init(PokestarSave *save);
PokestarSave *PokestarSave_Get(GameData *gameData);
// Flag lists 0 to 6 of the save, with a flag for each movie
BOOL PokestarSave_CheckFlag(PokestarSave *save, u32 list, u32 movie);
void PokestarSave_SetFlag(PokestarSave *save, u32 list, u32 movie);
// PokestarSave_CheckFlag for list 0, whether a movie is unlocked, and for list 1, whether it has been filmed
BOOL PokestarSave_IsMovieUnlocked(PokestarSave *save, u32 movie);
BOOL PokestarSave_IsMovieFilmed(PokestarSave *save, u32 movie);
// PokestarSave_SetFlag for list 1
void PokestarSave_SetMovieFilmed(PokestarSave *save, u32 movie);
// Keeps record as the movie's best if it scored at least as much
void PokestarSave_UpdateRecord(PokestarSave *save, u32 movie, const PokestarRecord *record);
// Marks a movie's record as there and as seen
void PokestarSave_MarkRecordSeen(PokestarSave *save, u32 movie);
PokestarRecord *PokestarSave_GetRecord(PokestarSave *save, u32 movie);
// Whether the movie of a slot has been watched
u8 PokestarSave_IsSlotWatched(PokestarSave *save, u32 slot);
void PokestarSave_SetSlotWatched(PokestarSave *save, u32 slot, u8 value);
// The level points, 0 to 99, adding to them, and the level from 0 to 4 that points give
s16 PokestarSave_GetLevelPoints(PokestarSave *save);
void PokestarSave_AddLevelPoints(PokestarSave *save, int amount);
int PokestarSave_GetLevelOfPoints(int value);
// A bit for each of those levels
BOOL PokestarSave_GetLevelBit(PokestarSave *save, u32 bit);
void PokestarSave_SetLevelBit(PokestarSave *save, u32 bit, u32 value);
// The series (plus 1, 0 for none) of the last four movies filmed, from the newest (0) to the oldest (3), which
// PokestarSave_PushLastSeries pushes a series onto, keeping only those still in a slot of slotSeries
u8 PokestarSave_GetLastSeries(PokestarSave *save, u32 index);
void PokestarSave_PushLastSeries(PokestarSave *save, u32 slot, u32 series, u8 *slotSeries);
// How many movies have their flag set in a list
u32 PokestarSave_CountFlags(PokestarSave *save, u32 list);

// The Pokewood block is the buffer that a downloaded movie is loaded into (pokewood_rec.c). The size of the block
// and its initial state, as an extra save block
void clearPokestarBlock(PokestarBlock *block);
u32 getSizeOfPokestarBlock(void);
void allocatePokestarBlk(HeapID heapId);
void freeAndClearPokestarBlk(void);
void setPokestarBlk(const PokestarBlock *src);
// Loads the downloaded movie of a slot (0 to 7): 1 when it loaded and its checksum is right, 2 when the checksum is
// wrong, 0 when the slot is empty and 4 when it failed
u32 Pokestar_LoadDownloadedMovie(SaveControl *save, HeapID heapId, u32 slot);
// Whether the loaded movie has data and its checksum is right
BOOL Pokestar_IsLoadedMovieValid(void);
PokestarBlock *getPokestarBlock(void);
// A field of the loaded movie, and the destination of a Pokémon field
u32 Pokestar_GetLoadedMovieField(u32 field, PartyPkm *pkm);
// Loads the default movie into the Pokewood block and checks its checksum, whatever the arguments are
u32 loadPokestarAndCheck(SaveControl *save, HeapID heapId, u32 slot);
// Copies the Pokewood block to dest
void savePokestarBlk(PokestarBlock *dest);
// Saves the Pokewood block to a slot, a step each call, with state starting at 0; 2 and 3 are the results once done
u32 Pokestar_SaveDownloadedMovie(GameData *gameData, HeapID heapId, u32 slot, u16 *state);

// The entries of the screens' movie tables, one more than the movies the save keeps (POKESTAR_MOVIE_COUNT)
#define POKESTAR_MOVIE_TABLE_COUNT 41

#endif // POKEBW2_SYSTEM_SAVE_DATA_SAVE_DATA_POKESTAR_H
