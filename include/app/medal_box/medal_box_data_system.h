#ifndef POKEBW2_APP_MEDAL_BOX_MEDAL_BOX_DATA_SYSTEM_H
#define POKEBW2_APP_MEDAL_BOX_MEDAL_BOX_DATA_SYSTEM_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"
#include "system/player/player_medal_box.h"

// The medals that the Medal Box screen (overlay 145) shows, and their order. Named after the ROM's
// "medalbox_data_sys.c"; the function names are ours

// The medals of a column of the screen
#define MEDALBOX_COLUMN_SIZE 5
// The fewest columns the box has
#define MEDALBOX_COLUMN_MIN 10

// The orders the medals can be shown in
enum {
    // By the day they were obtained, the oldest first
    MEDALBOX_SORT_OLDEST,
    MEDALBOX_SORT_NEWEST,
    MEDALBOX_SORT_MEDALS_ONLY,
    MEDALBOX_SORT_HINTS_ONLY,
    MEDALBOX_SORT_NAME,
    // By number, the hint medals last
    MEDALBOX_SORT_TYPE,
};

// A medal of the box: one the player has (MEDAL_STATUS_OBTAINED) or a hint medal (MEDAL_STATUS_DISCOVERED)
typedef struct {
    u16 id;
    u8 status;
    u8 year;
    u8 month;
    u8 day;
    // The sequence of the medal's cell actor
    u8 sequence;
    // Where the medal's name comes in the alphabet
    u8 nameOrder;
    // Not looked at yet
    BOOL special;
} MedalBoxEntry;

typedef struct {
    MedalBoxEntry *medals[MEDALBOX_COLUMN_SIZE];
    u8 count;
    u8 column;
} MedalBoxColumn;

typedef struct {
    int sort;
    // Indexes into entries in the order shown, 0xff after the last
    u16 order[510];
    // The medal the player registered as the favorite, or 0xff
    u16 favoriteMedal;
    MedalBoxEntry *entries;
    u8 padding408;
    u8 count;
    u8 columnCount;
} MedalBoxDataSystem;

void MedalBoxDataSystem_Init(MedalBoxDataSystem *data, GameData *gameData, HeapID heapId);
void MedalBoxDataSystem_Free(MedalBoxDataSystem *data);
// Writes the favorite medal to the save
void MedalBoxDataSystem_SaveFavorite(MedalBoxDataSystem *data, GameData *gameData, HeapID heapId);
// Fills in a column of the order
void MedalBoxDataSystem_GetColumn(MedalBoxDataSystem *data, MedalBoxColumn *column, int index);
void MedalBoxDataSystem_Sort(MedalBoxDataSystem *data, int sort);
// Where a medal is in the order, or 0xff
u8 MedalBoxDataSystem_FindMedal(MedalBoxDataSystem *data, int medal);

#endif // POKEBW2_APP_MEDAL_BOX_MEDAL_BOX_DATA_SYSTEM_H
