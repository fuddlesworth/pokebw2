#include "types.h"
#include "wifi/2d_map/2d_map_map.h"
#include "wifi/battle_match/battle_match_p2p_match_room.h"
#include "wifi/battle_match/battle_match_p2p_match_room_map.h"

// The maps of the Wi-Fi Club match board's room: one more block of eight seats and a PC for every eight friends of the
// friend list. The ROM has no name for this file: it is named after the older games' wifi_p2pmatchroom_map.c

#define WIFI_MATCH_ROOM_MAP_GRID_Y 11

#define WIFI_MATCH_ROOM_MAP_DATA(hit, param) { ((param) << 1) | (hit) }

// Floor, wall, a PC, the squares that name a block, a block's seats and the exit
#define FL WIFI_MATCH_ROOM_MAP_DATA(FALSE, WIFI_MATCH_ROOM_MAPPM_NONE)
#define WL WIFI_MATCH_ROOM_MAP_DATA(TRUE, WIFI_MATCH_ROOM_MAPPM_WALL)
#define PC WIFI_MATCH_ROOM_MAP_DATA(TRUE, WIFI_MATCH_ROOM_MAPPM_PC)
#define B0 WIFI_MATCH_ROOM_MAP_DATA(FALSE, WIFI_MATCH_ROOM_MAPPM_BLOCK0)
#define B1 WIFI_MATCH_ROOM_MAP_DATA(FALSE, WIFI_MATCH_ROOM_MAPPM_BLOCK1)
#define B2 WIFI_MATCH_ROOM_MAP_DATA(FALSE, WIFI_MATCH_ROOM_MAPPM_BLOCK2)
#define B3 WIFI_MATCH_ROOM_MAP_DATA(FALSE, WIFI_MATCH_ROOM_MAPPM_BLOCK3)
#define F0 WIFI_MATCH_ROOM_MAP_DATA(FALSE, WIFI_MATCH_ROOM_MAPPM_FRIEND0)
#define F1 WIFI_MATCH_ROOM_MAP_DATA(FALSE, WIFI_MATCH_ROOM_MAPPM_FRIEND1)
#define F2 WIFI_MATCH_ROOM_MAP_DATA(FALSE, WIFI_MATCH_ROOM_MAPPM_FRIEND2)
#define F3 WIFI_MATCH_ROOM_MAP_DATA(FALSE, WIFI_MATCH_ROOM_MAPPM_FRIEND3)
#define F4 WIFI_MATCH_ROOM_MAP_DATA(FALSE, WIFI_MATCH_ROOM_MAPPM_FRIEND4)
#define F5 WIFI_MATCH_ROOM_MAP_DATA(FALSE, WIFI_MATCH_ROOM_MAPPM_FRIEND5)
#define F6 WIFI_MATCH_ROOM_MAP_DATA(FALSE, WIFI_MATCH_ROOM_MAPPM_FRIEND6)
#define F7 WIFI_MATCH_ROOM_MAP_DATA(FALSE, WIFI_MATCH_ROOM_MAPPM_FRIEND7)
#define EX WIFI_MATCH_ROOM_MAP_DATA(FALSE, WIFI_MATCH_ROOM_MAPPM_EXIT)

static const WifiMatchRoomMapSize sWifiMcrMapSizes[WIFI_MATCH_ROOM_MAP_NUMBER] = {
    { 16, WIFI_MATCH_ROOM_MAP_GRID_Y },
    { 16, WIFI_MATCH_ROOM_MAP_GRID_Y },
    { 22, WIFI_MATCH_ROOM_MAP_GRID_Y },
    { 28, WIFI_MATCH_ROOM_MAP_GRID_Y },
};

// The second map is defined ahead of the first, which lays the two out in the order of the ROM
// clang-format off
static const Wifi2DMapMap sWifiMcrMap1[16 * WIFI_MATCH_ROOM_MAP_GRID_Y] = {
    WL, WL, WL, WL, WL, WL, WL, WL, WL, WL, WL, WL, WL, WL, WL, WL,
    WL, WL, WL, WL, PC, WL, WL, WL, WL, WL, PC, WL, WL, WL, WL, WL,
    WL, FL, F0, FL, FL, FL, F4, FL, F0, FL, FL, FL, F4, FL, WL, WL,
    FL, FL, B0, B0, B0, B0, B0, FL, B1, B1, B1, B1, B1, FL, FL, WL,
    WL, FL, F1, FL, FL, FL, F5, FL, F1, FL, FL, FL, F5, FL, WL, WL,
    WL, FL, B0, B0, B0, B0, B0, FL, B1, B1, B1, B1, B1, FL, WL, WL,
    WL, FL, F2, FL, FL, FL, F6, FL, F2, FL, FL, FL, F6, FL, WL, WL,
    WL, FL, B0, B0, B0, B0, B0, FL, B1, B1, B1, B1, B1, FL, WL, WL,
    WL, FL, F3, FL, FL, FL, F7, FL, F3, FL, FL, FL, F7, FL, WL, WL,
    FL, FL, B0, B0, B0, B0, B0, FL, B1, B1, B1, B1, B1, FL, FL, WL,
    WL, FL, FL, FL, FL, FL, FL, EX, FL, FL, FL, FL, FL, FL, WL, WL,
};

// clang-format on

// clang-format off
static const Wifi2DMapMap sWifiMcrMap0[16 * WIFI_MATCH_ROOM_MAP_GRID_Y] = {
    WL, WL, WL, WL, WL, WL, WL, WL, WL, WL, WL, WL, WL, WL, WL, WL,
    WL, WL, WL, WL, WL, WL, WL, PC, WL, WL, WL, WL, WL, WL, WL, WL,
    WL, FL, FL, FL, FL, F0, FL, FL, FL, F4, FL, FL, FL, FL, WL, WL,
    FL, FL, FL, FL, FL, B0, B0, B0, B0, B0, FL, FL, FL, FL, FL, WL,
    WL, FL, FL, FL, FL, F1, FL, FL, FL, F5, FL, FL, FL, FL, WL, WL,
    WL, FL, FL, FL, FL, B0, B0, B0, B0, B0, FL, FL, FL, FL, WL, WL,
    WL, FL, FL, FL, FL, F2, FL, FL, FL, F6, FL, FL, FL, FL, WL, WL,
    WL, FL, FL, FL, FL, B0, B0, B0, B0, B0, FL, FL, FL, FL, WL, WL,
    WL, FL, FL, FL, FL, F3, FL, FL, FL, F7, FL, FL, FL, FL, WL, WL,
    FL, FL, FL, FL, FL, B0, B0, B0, B0, B0, FL, FL, FL, FL, FL, WL,
    WL, FL, FL, FL, FL, FL, FL, EX, FL, FL, FL, FL, FL, FL, WL, WL,
};

// clang-format on

// clang-format off
static const Wifi2DMapMap sWifiMcrMap2[22 * WIFI_MATCH_ROOM_MAP_GRID_Y] = {
    WL, WL, WL, WL, WL, WL, WL, WL, WL, WL, WL, WL, WL, WL, WL, WL, WL, WL, WL, WL, WL, WL,
    WL, WL, WL, WL, PC, WL, WL, WL, WL, WL, PC, WL, WL, WL, WL, WL, PC, WL, WL, WL, WL, WL,
    WL, FL, F0, FL, FL, FL, F4, FL, F0, FL, FL, FL, F4, FL, F0, FL, FL, FL, F4, FL, WL, WL,
    FL, FL, B2, B2, B2, B2, B2, FL, B0, B0, B0, B0, B0, FL, B1, B1, B1, B1, B1, FL, FL, WL,
    WL, FL, F1, FL, FL, FL, F5, FL, F1, FL, FL, FL, F5, FL, F1, FL, FL, FL, F5, FL, WL, WL,
    WL, FL, B2, B2, B2, B2, B2, FL, B0, B0, B0, B0, B0, FL, B1, B1, B1, B1, B1, FL, WL, WL,
    WL, FL, F2, FL, FL, FL, F6, FL, F2, FL, FL, FL, F6, FL, F2, FL, FL, FL, F6, FL, WL, WL,
    WL, FL, B2, B2, B2, B2, B2, FL, B0, B0, B0, B0, B0, FL, B1, B1, B1, B1, B1, FL, WL, WL,
    WL, FL, F3, FL, FL, FL, F7, FL, F3, FL, FL, FL, F7, FL, F3, FL, FL, FL, F7, FL, WL, WL,
    FL, FL, B2, B2, B2, B2, B2, FL, B0, B0, B0, B0, B0, FL, B1, B1, B1, B1, B1, FL, FL, WL,
    WL, FL, FL, FL, FL, FL, FL, FL, FL, FL, EX, FL, FL, FL, FL, FL, FL, FL, FL, FL, WL, WL,
};

// clang-format on

static const Wifi2DMapMap sWifiMcrMap3[28 * WIFI_MATCH_ROOM_MAP_GRID_Y] = {
    WL, WL, WL, WL, WL, WL, WL, WL, WL, WL, WL, WL, WL, WL, WL, WL, WL, WL, WL, WL, WL, WL, WL, WL, WL, WL, WL, WL,
    WL, WL, WL, WL, PC, WL, WL, WL, WL, WL, PC, WL, WL, WL, WL, WL, PC, WL, WL, WL, WL, WL, PC, WL, WL, WL, WL, WL,
    WL, FL, F0, FL, FL, FL, F4, FL, F0, FL, FL, FL, F4, FL, F0, FL, FL, FL, F4, FL, F0, FL, FL, FL, F4, FL, WL, WL,
    FL, FL, B2, B2, B2, B2, B2, FL, B0, B0, B0, B0, B0, FL, B1, B1, B1, B1, B1, FL, B3, B3, B3, B3, B3, FL, FL, WL,
    WL, FL, F1, FL, FL, FL, F5, FL, F1, FL, FL, FL, F5, FL, F1, FL, FL, FL, F5, FL, F1, FL, FL, FL, F5, FL, WL, WL,
    WL, FL, B2, B2, B2, B2, B2, FL, B0, B0, B0, B0, B0, FL, B1, B1, B1, B1, B1, FL, B3, B3, B3, B3, B3, FL, WL, WL,
    WL, FL, F2, FL, FL, FL, F6, FL, F2, FL, FL, FL, F6, FL, F2, FL, FL, FL, F6, FL, F2, FL, FL, FL, F6, FL, WL, WL,
    WL, FL, B2, B2, B2, B2, B2, FL, B0, B0, B0, B0, B0, FL, B1, B1, B1, B1, B1, FL, B3, B3, B3, B3, B3, FL, WL, WL,
    WL, FL, F3, FL, FL, FL, F7, FL, F3, FL, FL, FL, F7, FL, F3, FL, FL, FL, F7, FL, F3, FL, FL, FL, F7, FL, WL, WL,
    FL, FL, B2, B2, B2, B2, B2, FL, B0, B0, B0, B0, B0, FL, B1, B1, B1, B1, B1, FL, B3, B3, B3, B3, B3, FL, FL, WL,
    WL, FL, FL, FL, FL, FL, FL, FL, FL, FL, FL, FL, FL, EX, FL, FL, FL, FL, FL, FL, FL, FL, FL, FL, FL, FL, WL, WL,
};

static const Wifi2DMapMap *sWifiMcrMaps[WIFI_MATCH_ROOM_MAP_NUMBER] = {
    sWifiMcrMap0,
    sWifiMcrMap1,
    sWifiMcrMap2,
    sWifiMcrMap3,
};

WifiMatchRoomMapSize WifiMatchRoom_MapSizeGet(u32 mapNumber) {
    return sWifiMcrMapSizes[mapNumber];
}

const Wifi2DMapMap *WifiMatchRoom_MapDataGet(u32 mapNumber) {
    return sWifiMcrMaps[mapNumber];
}
