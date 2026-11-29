#ifndef POKEBW2_SYSTEM_JOIN_AVENUE_JOIN_AVENUE_BINARY_H
#define POKEBW2_SYSTEM_JOIN_AVENUE_JOIN_AVENUE_BINARY_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// The Join Avenue's tables (resort_binary.c): files of archive ARCID_RESORT_BINARY holding rows of u16 columns, and
// the pair of them that describes the shops and what they sell.
// Names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0): join_ave_raffle_shop. The rest are ours

// The prizes of a raffle row: pairs of {weight, prize} from column 2
#define JOIN_AVENUE_RAFFLE_PRIZE_COUNT 10
// The goods a shop sells: the rows of the goods table that its columns 9 to 24 give
#define JOIN_AVENUE_SHOP_GOODS_MAX 16

struct JoinAvenueBinary {
    u32 columns;
    // In bytes
    u32 size;
    u16 *data;
};

struct JoinAvenueShopData {
    // File 1, 25 columns a row: column 0 is the shop's kind, then its map patches and the goods it sells
    JoinAvenueBinary *shops;
    // File 2, 10 columns a row
    JoinAvenueBinary *goods;
};

JoinAvenueBinary *JoinAvenueBinary_Load(u32 fileId, u32 columns, HeapID heapId);
void JoinAvenueBinary_Free(JoinAvenueBinary *table);
u16 JoinAvenueBinary_Get(JoinAvenueBinary *table, u32 row, u32 column);
u32 JoinAvenueBinary_GetRowCount(JoinAvenueBinary *table);
// Column 3 of a row that JoinAvenueBinary_FindRow returns
u16 JoinAvenueBinary_GetFoundValue(const u16 *row);
// The row whose columns 0 to 2 are key0 to key2, or NULL
const u16 *JoinAvenueBinary_FindRow(JoinAvenueBinary *table, u32 key0, u32 key1, u16 key2);
// The first row whose columns 0 and 1 hold the value between them, or 0
u32 JoinAvenueBinary_FindRange(JoinAvenueBinary *table, u32 value);
// Column 1 of the last row: the end of the last range
u16 JoinAvenueBinary_GetLastRangeEnd(JoinAvenueBinary *table);

JoinAvenueShopData *JoinAvenueShopData_Load(HeapID heapId);
void JoinAvenueShopData_Free(JoinAvenueShopData *data);
// The first shop from row 1 whose columns 0 to 2 are key0, key1 and key2, or 0
u32 JoinAvenueShopData_FindShop(JoinAvenueShopData *data, u16 key0, u16 key2, u16 key1);
// The shop a person runs
const u16 *JoinAvenueShopData_GetPersonShop(JoinAvenueShopData *data, JoinAvenuePerson *person);
const u16 *JoinAvenueShopData_GetShop(JoinAvenueShopData *data, u32 id);
u16 JoinAvenueShopData_GetShopParam(const u16 *shop, u32 column);
// The goods of a shop, or NULL past its last
const u16 *JoinAvenueShopData_GetGoods(JoinAvenueShopData *data, const u16 *shop, u16 index);
u32 JoinAvenueShopData_GetGoodsCount(JoinAvenueShopData *data, const u16 *shop);
u16 JoinAvenueShopData_GetGoodsParam(const u16 *goods, u32 column);
// The prize a raffle draw of value wins: the first whose weights summed pass it, or JOIN_AVENUE_RAFFLE_PRIZE_COUNT
u16 join_ave_raffle_shop(JoinAvenueBinary *table, u32 row, u32 value);

#endif // POKEBW2_SYSTEM_JOIN_AVENUE_JOIN_AVENUE_BINARY_H
