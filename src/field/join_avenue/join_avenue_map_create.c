// The ROM names this file resort_mapcreate.c.
#include "types.h"
#include "field/event/event_data.h"
#include "field/join_avenue/join_avenue_map_create.h"
#include "field/map/map_attribute.h"
#include "gfl/heap/heap.h"
#include "system/join_avenue/join_avenue_binary.h"
#include "system/join_avenue/join_avenue_data.h"
#include "system/join_avenue/join_avenue_layout.h"
#include "system/zone/zone_data.h"

JoinAvenueMapCreateWork *JoinAvenueMapCreate_Create(HeapID heapId) {
    JoinAvenueMapCreateWork *work;

    work = GFL_HeapAllocate(heapId, sizeof(JoinAvenueMapCreateWork), TRUE, "resort_mapcreate.c", 73);
    work->heapId = heapId;
    work->zoneId = 0xffff;
    return work;
}

void JoinAvenueMapCreate_Free(JoinAvenueMapCreateWork *work) {
    GFL_HeapFree(work);
}

void JoinAvenueMapCreate_Setup(JoinAvenueMapCreateWork *work, u16 zoneId, JoinAvenueInfo *info,
                               JoinAvenueOccupants *occupants) {
    work->zoneId = zoneId;
    work->info = info;
    work->occupants = occupants;
}

u32 JoinAvenueMapCreate_PatchChunk(JoinAvenueMapCreateWork *work, void *map, FieldPropSystem *propSystem,
                                   FieldChunk *fieldChunk, u32 propCount, u32 chunkIndex, HeapID heapId) {
    if (IsZoneJoinAvenue(work->zoneId)) {
        return JoinAvenueMapCreate_PatchShops(work, map, propSystem, fieldChunk, propCount, chunkIndex, heapId);
    }
    return propCount;
}

u32 JoinAvenueMapCreate_PatchShops(JoinAvenueMapCreateWork *work, void *map, FieldPropSystem *propSystem,
                                   FieldChunk *fieldChunk, u32 propCount, u32 chunkIndex, HeapID heapId) {
    JoinAvenueShopData *shops = JoinAvenueShopData_Load(HEAPID_TAIL(work->heapId));
    JoinAvenueBinary *table = JoinAvenueBinary_Load(3, 4, HEAPID_TAIL(work->heapId));
    s32 i;
    u16 column;
    u16 row;
    u16 rows;
    JoinAvenuePerson *person;
    const u16 *shop;
    u32 x;
    u32 y;
    u32 srcY;
    BOOL addBuildings;
    LandDataPatch *patch;

    for (i = 0; i < JOIN_AVENUE_OCCUPANT_COUNT; i++) {
        column = JoinAvenueBinary_Get(table, i, 1);
        row = JoinAvenueBinary_Get(table, i, 2);
        rows = 7;
        if (chunkIndex == row / 32 || chunkIndex == (row + 7) / 32) {
            person = JoinAvenueOccupants_GetPerson(work->occupants, i);
            if (!JoinAvenuePerson_IsEmpty(person)) {
                shop = JoinAvenueShopData_GetPersonShop(shops, person);
                x = column % 32;
                y = row % 32;
                srcY = 0;
                addBuildings = TRUE;
                if (i % 2 == 1) {
                    patch = ReadLandDataPatchA154Data(JoinAvenueShopData_GetShopParam(shop, 6), HEAPID_TAIL(heapId));
                } else {
                    patch = ReadLandDataPatchA154Data(JoinAvenueShopData_GetShopParam(shop, 7), HEAPID_TAIL(heapId));
                }
                if (chunkIndex == row / 32) {
                    if (y + 7 >= 32) {
                        rows = 32 - y;
                    }
                } else {
                    srcY = 32 - y;
                    rows = 7 - srcY;
                    y = 0;
                    addBuildings = FALSE;
                }
                LandDataPatch_OverwriteAttribute(patch, map, 0, srcY, x, y, 6, rows);
                if (addBuildings) {
                    propCount = LoadLandDataPatchBuildings(patch, propSystem, fieldChunk, propCount, x, y);
                }
                FreeLandDataPatch(patch);
            }
        }
    }
    JoinAvenueBinary_Free(table);
    JoinAvenueShopData_Free(shops);
    return propCount;
}

void JoinAvenueMapCreate_MoveShopEntities(JoinAvenueMapCreateWork *work, EventData *eventData) {
    JoinAvenueShopData *shops = JoinAvenueShopData_Load(HEAPID_TAIL(work->heapId));
    JoinAvenueBinary *table = JoinAvenueBinary_Load(3, 4, HEAPID_TAIL(work->heapId));
    s32 i;
    JoinAvenuePerson *person;
    u16 entity;
    u16 shopId;
    const u16 *shop;
    u16 position[2];

    for (i = 0; i < JOIN_AVENUE_OCCUPANT_COUNT; i++) {
        person = JoinAvenueOccupants_GetPerson(work->occupants, i);
        entity = JoinAvenueBinary_Get(table, i, 3);
        if (JoinAvenuePerson_IsEmpty(person)) {
            SetBGEntityLocation(eventData, entity, 0, 0, 0);
        } else {
            shopId = JoinAvenueShop_GetField(JoinAvenuePerson_GetShop(person), 0);
            shop = JoinAvenueShopData_GetShop(shops, shopId);
            JoinAvenueLayout_GetShopOffset(JoinAvenueShopData_GetShopParam(shop, (i % 2 == 0 ? 1 : 0) + 6),
                                           &position[1], &position[0]);
            position[1] += JoinAvenueBinary_Get(table, i, 1);
            position[0] += JoinAvenueBinary_Get(table, i, 2);
            SetBGEntityLocation(eventData, entity, position[1], 0, position[0]);
        }
    }
    JoinAvenueBinary_Free(table);
    JoinAvenueShopData_Free(shops);
}
