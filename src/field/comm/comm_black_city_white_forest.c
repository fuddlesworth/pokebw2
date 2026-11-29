// The ROM names this file field_wfbc.c.
#include "types.h"
#include "field/event/event_map_change.h"
#include "field/map/map.h"
#include "gfl/heap/heap.h"
#include "system/game/game_data.h"

struct FieldWFBC {
    u8 city;
    u8 isOther;
    CityState *state;
};

static void FieldBlackCityWhiteForest_LoadResources(FieldWFBC *blackCityWhiteForest, HeapID heapId);
static void FieldBlackCityWhiteForest_FreeResources(FieldWFBC *blackCityWhiteForest);
static void FieldBlackCityWhiteForest_Clear(FieldWFBC *blackCityWhiteForest);
static void FieldBlackCityWhiteForest_SetCityState(FieldWFBC *work, CityState *city, BOOL isOther);

FieldWFBC *FieldBlackCityWhiteForest_Create(HeapID heapId) {
    FieldWFBC *blackCityWhiteForest = GFL_HeapAllocate(heapId, sizeof(FieldWFBC), TRUE, "field_wfbc.c", 87);

    FieldBlackCityWhiteForest_Clear(blackCityWhiteForest);
    return blackCityWhiteForest;
}

void FieldBlackCityWhiteForest_Free(FieldWFBC *blackCityWhiteForest) {
    FieldBlackCityWhiteForest_FreeResources(blackCityWhiteForest);
    GFL_HeapFree(blackCityWhiteForest);
}

void FieldBlackCityWhiteForest_Setup(FieldWFBC *blackCityWhiteForest, CityState *city, BOOL isOther, HeapID heapId) {
    FieldBlackCityWhiteForest_LoadResources(blackCityWhiteForest, heapId);
    FieldBlackCityWhiteForest_SetCityState(blackCityWhiteForest, city, isOther);
}

// Empty in this game: Black and White's field_wfbc.c loads and frees the city's people data at these two calls
static void FieldBlackCityWhiteForest_LoadResources(FieldWFBC *blackCityWhiteForest, HeapID heapId) {
}

static void FieldBlackCityWhiteForest_FreeResources(FieldWFBC *blackCityWhiteForest) {
}

static void FieldBlackCityWhiteForest_Clear(FieldWFBC *blackCityWhiteForest) {
    blackCityWhiteForest->city = 0;
    blackCityWhiteForest->isOther = FALSE;
    blackCityWhiteForest->state = NULL;
}

static void FieldBlackCityWhiteForest_SetCityState(FieldWFBC *blackCityWhiteForest, CityState *city, BOOL isOther) {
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
