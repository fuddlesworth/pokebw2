// The ROM names this file field_wfbc.c.
#include "types.h"
#include "field/event/event_map_change.h"
#include "field/map/map.h"
#include "gfl/heap/heap.h"
#include "system/game/game_data.h"

struct FieldBlackCityWhiteForest {
    u8 city;
    u8 isOther;
    CityState *state;
};

static void FieldBlackCityWhiteForest_LoadResources(FieldBlackCityWhiteForest *blackCityWhiteForest, HeapID heapId);
static void FieldBlackCityWhiteForest_FreeResources(FieldBlackCityWhiteForest *blackCityWhiteForest);
static void FieldBlackCityWhiteForest_Clear(FieldBlackCityWhiteForest *blackCityWhiteForest);
static void FieldBlackCityWhiteForest_SetCityState(FieldBlackCityWhiteForest *work, CityState *city, BOOL isOther);

FieldBlackCityWhiteForest *FieldBlackCityWhiteForest_Create(HeapID heapId) {
    FieldBlackCityWhiteForest *blackCityWhiteForest =
        GFL_HeapAllocate(heapId, sizeof(FieldBlackCityWhiteForest), TRUE, "field_wfbc.c", 87);

    FieldBlackCityWhiteForest_Clear(blackCityWhiteForest);
    return blackCityWhiteForest;
}

void FieldBlackCityWhiteForest_Free(FieldBlackCityWhiteForest *blackCityWhiteForest) {
    FieldBlackCityWhiteForest_FreeResources(blackCityWhiteForest);
    GFL_HeapFree(blackCityWhiteForest);
}

void FieldBlackCityWhiteForest_Setup(FieldBlackCityWhiteForest *blackCityWhiteForest, CityState *city, BOOL isOther,
                                     HeapID heapId) {
    FieldBlackCityWhiteForest_LoadResources(blackCityWhiteForest, heapId);
    FieldBlackCityWhiteForest_SetCityState(blackCityWhiteForest, city, isOther);
}

// Empty in this game: Black and White's field_wfbc.c loads and frees the city's people data at these two calls
static void FieldBlackCityWhiteForest_LoadResources(FieldBlackCityWhiteForest *blackCityWhiteForest, HeapID heapId) {
}

static void FieldBlackCityWhiteForest_FreeResources(FieldBlackCityWhiteForest *blackCityWhiteForest) {
}

static void FieldBlackCityWhiteForest_Clear(FieldBlackCityWhiteForest *blackCityWhiteForest) {
    blackCityWhiteForest->city = 0;
    blackCityWhiteForest->isOther = FALSE;
    blackCityWhiteForest->state = NULL;
}

static void FieldBlackCityWhiteForest_SetCityState(FieldBlackCityWhiteForest *blackCityWhiteForest, CityState *city,
                                                   BOOL isOther) {
    CityState_IsSet(city);
    FieldBlackCityWhiteForest_Clear(blackCityWhiteForest);
    blackCityWhiteForest->city = city->city;
    blackCityWhiteForest->isOther = isOther;
    if (isOther == FALSE) {
        blackCityWhiteForest->state = city;
    } else {
        blackCityWhiteForest->state = NULL;
    }
}
