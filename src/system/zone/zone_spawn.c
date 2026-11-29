#include "types.h"
#include "constants/directions.h"
#include "constants/zones.h"
#include "nitro/fx.h"
#include "system/zone/zone_data.h"

// The spawn info of a zone change: where the player arrives, by warp or by position, on the grid or on a rail.
// The file's name is a guess, from what it does: the ROM has no string for it. The functions' names are swan's

static u16 ConvWarpDirectionToDirection(s16 warpDirection);

void InitZoneSpawnInfo(ZoneSpawnInfo *spawn) {
    spawn->changeType = ZONE_SPAWN_CHANGE_TYPE_WARP;
    spawn->zoneId = 0;
    spawn->warpId = 0;
    spawn->warpDirection = 0;
    spawn->positionWeightBits = 0;
    spawn->isRail = FALSE;
    spawn->pos.vec.x = 0;
    spawn->pos.vec.y = 0;
    spawn->pos.vec.z = 0;
}

void SetupZoneWarpArrivalGrid(ZoneSpawnInfo *spawn, u16 zoneId, s16 warpId, s16 warpDirection, u16 positionWeightBits,
                              s32 x, s32 y, s32 z) {
    spawn->changeType = ZONE_SPAWN_CHANGE_TYPE_WARP;
    spawn->zoneId = zoneId;
    spawn->warpId = warpId;
    spawn->warpDirection = warpDirection;
    spawn->positionWeightBits = positionWeightBits;
    spawn->isRail = FALSE;
    VEC_Set(&spawn->pos.vec, x, y, z);
}

void SetupZoneWarpArrivalRail(ZoneSpawnInfo *spawn, u16 zoneId, s16 warpId, s16 warpDirection, u16 positionWeightBits,
                              u16 componentId, u16 positionFront, s16 positionSide) {
    spawn->changeType = ZONE_SPAWN_CHANGE_TYPE_WARP;
    spawn->zoneId = zoneId;
    spawn->warpId = warpId;
    spawn->warpDirection = warpDirection;
    spawn->positionWeightBits = positionWeightBits;
    spawn->isRail = TRUE;
    spawn->pos.rail.componentIsLine = TRUE;
    spawn->pos.rail.componentId = componentId;
    spawn->pos.rail.positionFront = positionFront;
    spawn->pos.rail.positionSide = positionSide;
    spawn->pos.rail.railDirection = ConvDirectionToRailDirection(ConvWarpDirectionToDirection(warpDirection));
}

void SetupZoneSpawnInfoWarp(ZoneSpawnInfo *spawn, u16 zoneId, u16 warpId, u32 positionWeightBits) {
    InitZoneSpawnInfo(spawn);
    spawn->zoneId = zoneId;
    spawn->warpId = warpId;
    spawn->positionWeightBits = positionWeightBits;
}

void CreateZoneChangeData(ZoneSpawnInfo *spawn, u32 zoneId, s16 warpDirection, s32 x, s32 y, s32 z) {
    spawn->changeType = ZONE_SPAWN_CHANGE_TYPE_POSITION;
    spawn->zoneId = zoneId;
    spawn->warpId = -1;
    spawn->warpDirection = warpDirection;
    spawn->positionWeightBits = 0;
    spawn->isRail = FALSE;
    VEC_Set(&spawn->pos.vec, x, y, z);
}

void CreateZoneChangeDataRail(ZoneSpawnInfo *spawn, u16 zoneId, s16 warpDirection, u16 componentId, u16 positionFront,
                              s16 positionSide) {
    spawn->changeType = ZONE_SPAWN_CHANGE_TYPE_POSITION;
    spawn->zoneId = zoneId;
    spawn->warpId = -1;
    spawn->warpDirection = warpDirection;
    spawn->positionWeightBits = 0;
    spawn->isRail = TRUE;
    spawn->pos.rail.componentIsLine = TRUE;
    spawn->pos.rail.componentId = componentId;
    spawn->pos.rail.positionFront = positionFront;
    spawn->pos.rail.positionSide = positionSide;
    spawn->pos.rail.railDirection = ConvDirectionToRailDirection(ConvWarpDirectionToDirection(warpDirection));
}

BOOL GetZoneSpawnInfoIsRail(ZoneSpawnInfo *spawn) {
    return spawn->isRail;
}

void GetPlayerZoneStateWPosition(const ZoneSpawnInfo *spawn, VecFx32 *pos) {
    VEC_Set(pos, spawn->pos.vec.x, spawn->pos.vec.y, spawn->pos.vec.z);
}

void SetPlayerZoneStateWPosition(ZoneSpawnInfo *spawn, const VecFx32 *pos) {
    spawn->isRail = FALSE;
    spawn->pos.vec = *pos;
}

// The spawn info of flying to a zone: its Fly position, facing down
void LoadZoneSpawnInfoCheckRail(ZoneSpawnInfo *spawn, u16 zoneId) {
    VecFx32 position;

    InitZoneSpawnInfo(spawn);
    spawn->changeType = ZONE_SPAWN_CHANGE_TYPE_POSITION;
    spawn->zoneId = zoneId;
    spawn->warpId = -1;
    spawn->warpDirection = WARP_DIRECTION_DOWN;
    spawn->positionWeightBits = 0;
    if (IsZonesWithRailsArrayHasZoneID(zoneId)) {
        LoadZoneFlyPositionRailCoords(zoneId, &position);
        spawn->isRail = TRUE;
        spawn->pos.rail.componentIsLine = TRUE;
        spawn->pos.rail.componentId = position.x;
        spawn->pos.rail.positionFront = position.y;
        spawn->pos.rail.positionSide = position.z;
    } else {
        LoadZoneFlyPositionToVecFx32(zoneId, &position);
        spawn->isRail = FALSE;
        spawn->pos.vec = position;
    }
}

// Where a new game starts
void LoadAspertiaCitySpawnInfo(ZoneSpawnInfo *spawn) {
    LoadZoneSpawnInfoCheckRail(spawn, ZONE_ASPERTIA_CITY);
}

static u16 ConvWarpDirectionToDirection(s16 warpDirection) {
    switch (warpDirection) {
    case WARP_DIRECTION_UP:
        return DIR_UP;
    case WARP_DIRECTION_DOWN:
        return DIR_DOWN;
    case WARP_DIRECTION_LEFT:
        return DIR_LEFT;
    case WARP_DIRECTION_RIGHT:
        return DIR_RIGHT;
    default:
        return DIR_DOWN;
    }
}

u16 ConvDirectionToWarpDirection(u16 dir) {
    switch (dir) {
    case DIR_UP:
        return WARP_DIRECTION_UP;
    case DIR_DOWN:
        return WARP_DIRECTION_DOWN;
    case DIR_LEFT:
        return WARP_DIRECTION_LEFT;
    case DIR_RIGHT:
        return WARP_DIRECTION_RIGHT;
    default:
        return WARP_DIRECTION_DOWN;
    }
}
