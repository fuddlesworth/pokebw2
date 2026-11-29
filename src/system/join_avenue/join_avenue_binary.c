// The ROM names this file resort_binary.c.
#include "system/join_avenue/join_avenue_binary.h"
#include "types.h"
#include "constants/arc.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/heap/heap.h"
#include "system/join_avenue/join_avenue_data.h"

// The Join Avenue's tables of u16 rows. Names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0):
// join_ave_raffle_shop. The rest are ours

static const u16 *JoinAvenueBinary_GetRow(ResortBinary *table, u32 row);
static u32 JoinAvenueShopData_GetShopCount(ResortShopData *data);

ResortBinary *JoinAvenueBinary_Load(u32 fileId, u32 columns, HeapID heapId) {
    ResortBinary *table = GFL_HeapAllocate(heapId, sizeof(ResortBinary), TRUE, "resort_binary.c", 58);

    table->data = GFL_ArcSystemReadHeapNewLZGetLen(ARCID_RESORT_BINARY, fileId, FALSE, heapId, &table->size);
    table->columns = columns;
    return table;
}

void JoinAvenueBinary_Free(ResortBinary *table) {
    GFL_HeapFree(table->data);
    GFL_HeapFree(table);
}

u16 JoinAvenueBinary_Get(ResortBinary *table, u32 row, u32 column) {
    return table->data[table->columns * row + column];
}

u32 JoinAvenueBinary_GetRowCount(ResortBinary *table) {
    return table->size / (table->columns * sizeof(u16));
}

static const u16 *JoinAvenueBinary_GetRow(ResortBinary *table, u32 row) {
    return &table->data[table->columns * row];
}

u16 JoinAvenueBinary_GetFoundValue(const u16 *row) {
    return row[3];
}

const u16 *JoinAvenueBinary_FindRow(ResortBinary *table, u32 key0, u32 key1, u16 key2) {
    u32 i;

    for (i = 0; i < JoinAvenueBinary_GetRowCount(table); i++) {
        const u16 *row = JoinAvenueBinary_GetRow(table, i);

        if (key0 == JoinAvenueBinary_Get(table, i, 0) && key1 == JoinAvenueBinary_Get(table, i, 1) &&
            key2 == JoinAvenueBinary_Get(table, i, 2)) {
            return row;
        }
    }
    return NULL;
}

u32 JoinAvenueBinary_FindRange(ResortBinary *table, u32 value) {
    u32 i;

    for (i = 0; i < JoinAvenueBinary_GetRowCount(table); i++) {
        u16 start = JoinAvenueBinary_Get(table, i, 0);
        u16 end = JoinAvenueBinary_Get(table, i, 1);

        if (start <= value && value <= end) {
            return i;
        }
    }
    return 0;
}

u16 JoinAvenueBinary_GetLastRangeEnd(ResortBinary *table) {
    return JoinAvenueBinary_Get(table, JoinAvenueBinary_GetRowCount(table) - 1, 1);
}

ResortShopData *JoinAvenueShopData_Load(HeapID heapId) {
    ResortShopData *data = GFL_HeapAllocate(heapId, sizeof(ResortShopData), TRUE, "resort_binary.c", 261);

    data->shops = JoinAvenueBinary_Load(1, 25, heapId);
    data->goods = JoinAvenueBinary_Load(2, 10, heapId);
    return data;
}

void JoinAvenueShopData_Free(ResortShopData *data) {
    JoinAvenueBinary_Free(data->goods);
    JoinAvenueBinary_Free(data->shops);
    GFL_HeapFree(data);
}

u32 JoinAvenueShopData_FindShop(ResortShopData *data, u16 key0, u16 key2, u16 key1) {
    u32 i;

    for (i = 1; i < JoinAvenueShopData_GetShopCount(data); i++) {
        const u16 *shop = JoinAvenueBinary_GetRow(data->shops, i);

        if (key0 == JoinAvenueShopData_GetShopParam(shop, 0) && key1 == JoinAvenueShopData_GetShopParam(shop, 1) &&
            key2 == JoinAvenueShopData_GetShopParam(shop, 2)) {
            return i;
        }
    }
    return 0;
}

const u16 *JoinAvenueShopData_GetPersonShop(ResortShopData *data, JoinAvenuePerson *person) {
    u16 id = JoinAvenueShop_GetField(JoinAvenuePerson_GetShop(person), 0);

    return JoinAvenueBinary_GetRow(data->shops, id);
}

const u16 *JoinAvenueShopData_GetShop(ResortShopData *data, u32 id) {
    return JoinAvenueBinary_GetRow(data->shops, id);
}

static u32 JoinAvenueShopData_GetShopCount(ResortShopData *data) {
    return JoinAvenueBinary_GetRowCount(data->shops);
}

u16 JoinAvenueShopData_GetShopParam(const u16 *shop, u32 column) {
    return shop[column];
}

const u16 *JoinAvenueShopData_GetGoods(ResortShopData *data, const u16 *shop, u16 index) {
    u16 row = shop[9 + index];

    if (row < JoinAvenueBinary_GetRowCount(data->goods)) {
        return JoinAvenueBinary_GetRow(data->goods, row);
    }
    return NULL;
}

u32 JoinAvenueShopData_GetGoodsCount(ResortShopData *data, const u16 *shop) {
    int i;

    for (i = 0; i < JOIN_AVENUE_SHOP_GOODS_MAX; i++) {
        if (JoinAvenueShopData_GetGoods(data, shop, i) == NULL) {
            break;
        }
    }
    return i;
}

u16 JoinAvenueShopData_GetGoodsParam(const u16 *goods, u32 column) {
    return goods[column];
}

u16 join_ave_raffle_shop(ResortBinary *table, u32 row, u32 value) {
    u32 sum = 0;
    int i;

    for (i = 0; i < JOIN_AVENUE_RAFFLE_PRIZE_COUNT; i++) {
        // The prize is read but not used: the callers read it again from the index this returns
        JoinAvenueBinary_Get(table, row, i * 2 + 3);
        sum += JoinAvenueBinary_Get(table, row, i * 2 + 2);
        if (value < sum) {
            return i;
        }
    }
    return JOIN_AVENUE_RAFFLE_PRIZE_COUNT;
}
