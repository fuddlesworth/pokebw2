// The ROM names this file eventdata_system.c.
#include "types.h"
#include "constants/arc.h"
#include "constants/directions.h"
#include "field/actor/actor.h"
#include "field/encounter/encounter.h"
#include "field/event/event_data.h"
#include "field/event/event_hidden_item.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "system/game/game_event_work.h"
#include "system/zone/zone_data.h"

EventData *EventData_Create(HeapID heapId) {
    EventData *data;

    data = GFL_HeapAllocate(heapId, sizeof(EventData), TRUE, "eventdata_system.c", 0xae);
    data->entityArc = GFL_ArcSystemCreateFileHandle(ARCID_ZONE_ENTITIES, heapId);
    data->encounterArc = GFL_ArcSystemCreateFileHandle(ARCID_ENCOUNTDATA, heapId);
    data->otherArc = GFL_ArcSystemCreateFileHandle(ARCID_EVENT_SCRIPT, heapId);
    return data;
}

void EventData_Free(EventData *data) {
    GFL_ArcToolFree(data->entityArc);
    GFL_ArcToolFree(data->encounterArc);
    GFL_ArcToolFree(data->otherArc);
    GFL_HeapFree(data);
}

void EventData_Reset(EventData *data) {
    EventData_Clear(data);
    // 0x2200 bytes into the entity file, far past the end of EventData, until LoadZoneEntities points it at the
    // file's init script
    data->initScript = data->cache + 0x2200;
    data->encounterLoaded = 0;
    data->encounterData.fishingEnable = 0;
}

void EventData_LoadZone(EventData *data, u16 zoneId, u8 season) {
    EventData_Reset(data);
    EventData_LoadEntities(data, zoneId, season);
    EventData_LoadEncounterData(data, zoneId, season);
}

void EventData_LoadEntities(EventData *data, u16 zoneId, u8 season) {
    data->zoneId = zoneId;
    LoadZoneEntities(data, zoneId, season);
}

void EventData_LoadEncounterData(EventData *data, u16 zoneId, u8 season) {
    EncounterData_Load(&data->encounterData, data->encounterArc, zoneId, season);
    data->encounterLoaded = 1;
}

void *GetZoneInitScriptPointer(EventData *data) {
    return data->initScript;
}

u32 IsEncounterDataLoaded(EventData *data) {
    return data->encounterLoaded;
}

void LoadZoneEntities(EventData *data, u16 zoneId, u8 season) {
    u32 fileId = GetZoneEntitiesID(zoneId);
    u32 size = GFL_ArcToolGetDataLength(data->entityArc, fileId);
    u8 *counts;
    u8 *entries;
    u32 offset;

    GFL_ArcToolReadRange(data->entityArc, fileId, 0, size, &data->initScriptOffset);
    offset = 0;
    counts = data->cache;
    entries = counts + 4;
    data->initScript = counts + data->initScriptOffset;
    data->entityCount = counts[0];
    data->entities = (ZoneBGEntity *)(entries + offset);
    offset += counts[0] * sizeof(ZoneBGEntity);
    data->npcCount = counts[1];
    data->npcs = (ZoneNPC *)(entries + offset);
    offset += counts[1] * sizeof(ZoneNPC);
    data->warpCount = counts[2];
    data->warps = (ZoneWarp *)(entries + offset);
    offset += counts[2] * sizeof(ZoneWarp);
    data->triggerCount = counts[3];
    data->triggers = (ZoneTrigger *)(entries + offset);
    data->previousEntityCount = data->entityCount;
    data->previousNpcCount = data->npcCount;
    data->previousWarpCount = data->warpCount;
    data->previousTriggerCount = data->triggerCount;
}

void EventData_Clear(EventData *data) {
    data->previousEntityCount = 0;
    data->previousNpcCount = 0;
    data->previousWarpCount = 0;
    data->previousTriggerCount = 0;
    data->entityCount = 0;
    data->npcCount = 0;
    data->warpCount = 0;
    data->triggerCount = 0;
    data->entities = NULL;
    data->npcs = NULL;
    data->warps = NULL;
    data->triggers = NULL;
    MI_CpuFill8(data->cache, 0, sizeof(data->cache));
}

EncounterData *GetEncounterData(EventData *data) {
    return &data->encounterData;
}

s32 GetWarpAtPosition(EventData *data, const VecFx32 *position) {
    s32 index;
    ZoneWarp *warp = data->warps;

    for (index = 0; index < data->warpCount; index++, warp++) {
        if (CheckWarpPositionMatch(warp, position)) {
            return index;
        }
    }
    return 0xffff;
}

s32 GetWarpIDByPlayerPosition(EventData *data, const VecFx32 *position, u8 direction) {
    VecFx32 front = *position;
    s32 index;
    ZoneWarp *warp = data->warps;

    ExpandVecInGridDirection(direction, &front, 0x10000);
    for (index = 0; index < data->warpCount; index++, warp++) {
        if (warp->transitionType == WARP_TRANSITION_MAT) {
            if (!IsWarpZoneOrWarpID0xFFFF(warp) && CheckWarpPositionMatch(warp, position) == TRUE) {
                return index;
            }
        } else {
            if (CheckWarpDirectionMatch(warp, direction) == TRUE && CheckWarpPositionMatch(warp, &front) == TRUE) {
                return 1;
            }
        }
    }
    return 0xffff;
}

s32 GetWarpIDByPlayerPositionRail(EventData *data, const RailPosition *position) {
    s32 index;
    ZoneWarp *warp = data->warps;

    for (index = 0; index < data->warpCount; index++, warp++) {
        if (CheckWarpPositionMatchRail(warp, position)) {
            return index;
        }
    }
    return 0xffff;
}

ZoneWarp *GetZoneWarpByID(const EventData *data, u16 warpId) {
    ZoneWarp *warps = data->warps;

    if (warps == NULL) {
        return NULL;
    }
    if (warpId >= data->warpCount) {
        return NULL;
    }
    return &warps[warpId];
}

BOOL IsWarpDestId256(ZoneWarp *warp) {
    return warp->destId == WARP_DEST_ID_NEXT_ZONE;
}

BOOL SetupZoneWarpArrival(const EventData *eventData, ZoneSpawnInfo *spawn, u16 warpId, u16 positionWeightBits) {
    ZoneWarp *warp = GetZoneWarpByID(eventData, warpId);
    VecFx32 position;
    RailPosition railPosition;

    if (warp == NULL) {
        return FALSE;
    }
    InitZoneSpawnInfo(spawn);
    if (warp->destId == WARP_DEST_ID_NEXT_ZONE) {
        spawn->changeType = ZONE_SPAWN_CHANGE_TYPE_3;
    } else {
        spawn->changeType = ZONE_SPAWN_CHANGE_TYPE_WARP_ARRIVAL;
    }
    if (warp->isRail == FALSE) {
        GetGridWarpOutPosition(warp, positionWeightBits, &position);
        SetupZoneWarpArrivalGrid(spawn, eventData->zoneId, warpId, warp->direction, positionWeightBits, position.x,
                                 position.y, position.z);
    } else {
        GetRailWarpOutPosition(warp, positionWeightBits, &railPosition);
        SetupZoneWarpArrivalRail(spawn, eventData->zoneId, warpId, warp->direction, positionWeightBits,
                                 railPosition.componentId, railPosition.positionFront, railPosition.positionSide);
    }
    return TRUE;
}

void SetupWarpParamByWarp(ZoneWarp *warp, ZoneSpawnInfo *spawn, u32 direction) {
    SetupZoneSpawnInfoWarp(spawn, warp->destZoneId, warp->destId, direction);
}

u16 ZoneWarp_CalculationPositionWeightBitsGrid(ZoneWarp *warp, const VecFx32 *position) {
    return ZoneWarp_CalculationPositionWeightBitsGrid_(warp, position);
}

u16 ZoneWarp_CalculationPositionWeightBitsRail(ZoneWarp *warp, const RailPosition *position) {
    return ZoneWarp_CalculationPositionWeightBitsRail_(warp, position);
}

BOOL CheckWarpDirectionMatch(const ZoneWarp *warp, u16 direction) {
    if ((direction == DIR_UP && warp->direction == WARP_DIRECTION_DOWN) ||
        (direction == DIR_DOWN && warp->direction == WARP_DIRECTION_UP) ||
        (direction == DIR_LEFT && warp->direction == WARP_DIRECTION_RIGHT) ||
        (direction == DIR_RIGHT && warp->direction == WARP_DIRECTION_LEFT)) {
        return TRUE;
    }
    return FALSE;
}

u32 GetWarpTransitionType(ZoneWarp *warp) {
    return warp->transitionType;
}

BOOL IsWarpZoneOrWarpID0xFFFF(const ZoneWarp *warp) {
    return warp->destZoneId == WARP_DEST_NONE || warp->destId == WARP_DEST_NONE;
}

void SetZoneWarpLocation(EventData *data, u16 warpId, u16 x, u16 y, u16 z) {
    ZoneWarp *warps;
    ZoneWarpGridPosition *pos;

    if (data->warpCount < warpId) {
        return;
    }
    warps = data->warps;
    if (warps == NULL) {
        return;
    }
    warps = &warps[warpId];
    if (warps->isRail != 0) {
        return;
    }
    pos = &warps->pos.grid;
    pos->x = x * 16 + 8;
    pos->y = y * 16;
    pos->z = z * 16 + 8;
}

ZoneNPC *GetZoneNPCs(EventData *data) {
    return data->npcs;
}

u32 GetZoneNPCsCount(EventData *data) {
    return data->npcCount;
}

void SetZoneNPCLocation(EventData *data, u32 npcId, u16 direction, u16 x, s32 y, u16 z) {
    ZoneNPC *npc;
    ZoneNPCGridPosition *pos;

    if (npcId >= data->npcCount) {
        return;
    }
    if (data->npcs[npcId].isRail != 0) {
        return;
    }
    npc = &data->npcs[npcId];
    pos = &npc->pos.grid;
    npc->direction = direction;
    pos->x = x;
    pos->y = y;
    pos->z = z;
}

void SetZoneNPCMdlID(EventData *data, u16 npcId, u16 modelId) {
    if (npcId < data->npcCount) {
        data->npcs[npcId].modelId = modelId;
    }
}

void SetZoneNPCSCRID(EventData *data, u16 npcId, u16 scriptId) {
    if (npcId < data->npcCount) {
        data->npcs[npcId].scriptId = scriptId;
    }
}

u32 ConvDirectionToTriggerDirection(u32 dir) {
    switch (dir) {
    case DIR_UP:
        return 1;
    case DIR_DOWN:
        return 2;
    case DIR_LEFT:
        return 3;
    case DIR_RIGHT:
        return 4;
    default:
        return 0;
    }
}

ZoneTrigger *FindTriggerAtPositionGrid(EventData *data, EventWork *eventWork, const VecFx32 *position, u32 direction) {
    ZoneTrigger *trigger;
    u32 triggerDirection;
    u16 count;
    u16 i;
    u16 *work;

    trigger = data->triggers;
    if (trigger != NULL) {
        triggerDirection = ConvDirectionToTriggerDirection(direction);
        i = 0;
        count = data->triggerCount;
        if (i < count) {
            do {
                if (CheckTriggerPositionMatchXYZ(trigger, position)) {
                    if (trigger->type < 5) {
                        if (direction == TRIGGER_DIRECTION_ANY || trigger->type == triggerDirection) {
                            if (trigger->workId == 0) {
                                return trigger;
                            }
                            work = EventWork_GetWorkPtr(eventWork, trigger->workId);
                            if (*work == trigger->workValue) {
                                return trigger;
                            }
                        }
                    }
                }
                i++;
                trigger++;
            } while (i < count);
        }
    }
    return NULL;
}

ZoneTrigger *FindQuicksandTrigger(EventData *data, EventWork *eventWork, const VecFx32 *position, u32 direction) {
    ZoneTrigger *trigger;
    u32 triggerDirection;
    u16 count;
    u16 i;
    u16 *work;

    trigger = data->triggers;
    if (trigger != NULL) {
        triggerDirection = ConvDirectionToTriggerDirection(direction);
        i = 0;
        count = data->triggerCount;
        if (i < count) {
            do {
                if (CheckTriggerPositionMatchXZ(trigger, position)) {
                    if (trigger->type == triggerDirection) {
                        if (trigger->workId == 0) {
                            return trigger;
                        }
                        work = EventWork_GetWorkPtr(eventWork, trigger->workId);
                        if (*work == trigger->workValue) {
                            return trigger;
                        }
                    }
                }
                i++;
                trigger++;
            } while (i < count);
        }
    }
    return NULL;
}

ZoneTrigger *FindCollidingZoneTriggerAtLocation(EventData *data, EventWork *eventWork, const VecFx32 *position) {
    ZoneTrigger *trigger;
    u16 count;
    u16 i;
    u16 *work;

    trigger = data->triggers;
    if (trigger != NULL) {
        count = data->triggerCount;
        for (i = 0; i < count; i++, trigger++) {
            if (CheckTriggerPositionMatchXYZ(trigger, position)) {
                if (trigger->type == ZONE_TRIGGER_TYPE_COLLISION) {
                    if (trigger->workId == 0) {
                        return trigger;
                    }
                    work = EventWork_GetWorkPtr(eventWork, trigger->workId);
                    if (*work == trigger->workValue) {
                        return trigger;
                    }
                }
            }
        }
    }
    return NULL;
}

ZoneTrigger *FindTriggerAtPositionRail(EventData *data, EventWork *eventWork, const RailPosition *position) {
    ZoneTrigger *trigger;
    u16 count;
    u16 i;
    u16 *work;

    trigger = data->triggers;
    if (trigger != NULL) {
        count = data->triggerCount;
        for (i = 0; i < count; i++, trigger++) {
            if (CheckTriggerPositionMatchRail(trigger, position)) {
                work = EventWork_GetWorkPtr(eventWork, trigger->workId);
                if (*work == trigger->workValue) {
                    return trigger;
                }
            }
        }
    }
    return NULL;
}

u16 GetTriggerSCRIDAtPositionGrid(EventData *data, EventWork *eventWork, const VecFx32 *position, u32 direction) {
    ZoneTrigger *trigger = FindTriggerAtPositionGrid(data, eventWork, position, direction);
    if (trigger != NULL) {
        return trigger->scriptId;
    }
    return 0xffff;
}

u16 GetSCRIDOfCollidingTriggerAtLocation(EventData *data, EventWork *eventWork, const VecFx32 *position) {
    ZoneTrigger *trigger = FindCollidingZoneTriggerAtLocation(data, eventWork, position);
    if (trigger != NULL) {
        return trigger->scriptId;
    }
    return 0xffff;
}

u16 GetTriggerSCRIDAtPositionRail(EventData *data, EventWork *eventWork, const RailPosition *position) {
    ZoneTrigger *trigger = FindTriggerAtPositionRail(data, eventWork, position);
    if (trigger != NULL) {
        return trigger->scriptId;
    }
    return 0xffff;
}

ZoneBGEntity *GetZoneProxiesAndCount(EventData *data, u32 *restrict count) {
    *count = data->entityCount;
    return data->entities;
}

u16 CheckProxyEntityEvent(EventData *data, EventWork *eventWork, const void *position, u16 direction) {
    ZoneBGEntity *entity;
    u32 count;
    u16 i;
    u16 flag;

    entity = data->entities;
    if (entity != NULL) {
        count = data->entityCount;
        for (i = 0; i < count; i++, entity++) {
            if (entity->condition >= 3) {
                continue;
            }
            if (entity->isRail == 0) {
                if (!CheckBGPositionMatchGrid(entity, position)) {
                    continue;
                }
            } else if (!CheckBGPositionMatchRail(entity, position)) {
                continue;
            }
            if (entity->condition == BG_ENTITY_CONDITION_HIDDEN_ITEM) {
                flag = GetHiddenItemEventFlagNoBySCRID(entity->scriptId);
                if (EventWork_FlagGet(eventWork, flag)) {
                    continue;
                }
                return entity->scriptId;
            }
            switch (entity->direction) {
            case BG_ENTITY_DIRECTION_DOWN:
                if (direction == DIR_UP) {
                    return entity->scriptId;
                }
                break;
            case BG_ENTITY_DIRECTION_LEFT:
                if (direction == DIR_RIGHT) {
                    return entity->scriptId;
                }
                break;
            case BG_ENTITY_DIRECTION_RIGHT:
                if (direction == DIR_LEFT) {
                    return entity->scriptId;
                }
                break;
            case BG_ENTITY_DIRECTION_UP:
                if (direction == DIR_DOWN) {
                    return entity->scriptId;
                }
                break;
            case BG_ENTITY_DIRECTION_ANY:
                return entity->scriptId;
            case BG_ENTITY_DIRECTION_LEFT_RIGHT:
                if (direction == DIR_LEFT || direction == DIR_RIGHT) {
                    return entity->scriptId;
                }
                break;
            case BG_ENTITY_DIRECTION_UP_DOWN:
                if (direction <= DIR_DOWN) {
                    return entity->scriptId;
                }
                break;
            }
        }
    }
    return 0xffff;
}

u16 CheckProxyEntityEventGrid(EventData *data, EventWork *eventWork, const VecFx32 *position, u16 direction) {
    return CheckProxyEntityEvent(data, eventWork, position, direction);
}

u16 CheckProxyEntityEventRail(EventData *data, EventWork *eventWork, const RailPosition *position, u16 direction) {
    return CheckProxyEntityEvent(data, eventWork, position, direction);
}

void GetBGEntityCenterPositionGrid(const ZoneBGEntity *entity, VecFx32 *position) {
    GetBGEntityPositionGrid_(entity, position);
    position->x += 0x8000;
    position->z += 0x8000;
}

void GetBGEntityPositionRail(const ZoneBGEntity *entity, RailPosition *position) {
    GetBGEntityPositionRail_(entity, position);
}

void GetTriggerCenterPosition(const ZoneTrigger *trigger, VecFx32 *position) {
    GetTriggerCenterPosition_(trigger, position);
}

void SetBGEntityLocation(EventData *data, u32 index, u16 x, u16 z, u16 y) {
    ZoneBGEntity *entities;
    ZoneBGEntity *entity;
    s32 *coords;

    if (data->entityCount >= index && data->entities != NULL) {
        entities = data->entities;
        entity = &entities[index];
        if (entity->isRail == 0) {
            coords = (s32 *)entity->pos.grid;
            coords[0] = x;
            coords[1] = y;
            coords[2] = z << 4;
        }
    }
}

u16 CalculationWarpTransferAddend(u32 positionWeightBits, u32 warpDirection, BOOL isRail, u32 railParam, u16 span) {
    u32 width;
    s32 index;
    s32 direction;
    u32 halfWidth;
    u32 halfSpan;
    s32 difference;

    if (positionWeightBits == 0) {
        return 0;
    }
    width = (s32)(positionWeightBits & 0xf0) >> 4;
    index = positionWeightBits & 0xf;
    direction = (s32)(positionWeightBits & 0xf00) >> 8;
    if ((direction == DIR_UP && warpDirection == DIR_RIGHT) || (direction == DIR_DOWN && warpDirection == DIR_LEFT) ||
        (direction == DIR_RIGHT && warpDirection == DIR_UP) || (direction == DIR_LEFT && warpDirection == DIR_DOWN)) {
        index = width - 1 - index;
    }
    if (isRail) {
        switch (railParam) {
        case ZONE_WARP_RAIL_FLIP_FRONT:
            if (direction == DIR_LEFT || direction == DIR_RIGHT) {
                index = width - 1 - index;
            }
            break;
        case ZONE_WARP_RAIL_FLIP_SIDE:
            if (direction == DIR_UP || direction == DIR_DOWN) {
                index = width - 1 - index;
            }
            break;
        case ZONE_WARP_RAIL_FLIP_BOTH:
            index = width - 1 - index;
            break;
        }
    }
    halfWidth = width / 2;
    difference = span - width;
    halfSpan = span / 2;
    if (difference != 0) {
        if (difference % 2 != 0) {
            if (span % 2 != 0) {
                if (index < halfWidth) {
                    index = halfSpan + (index - (halfWidth - 1));
                } else {
                    index = halfSpan + (index - halfWidth);
                }
            } else if (index <= halfWidth) {
                index = halfSpan - 1 + (index - halfWidth);
            } else {
                index = halfSpan + (index - halfWidth);
            }
        } else {
            index = halfSpan + (index - halfWidth);
        }
    }
    if (index < 0) {
        index = 0;
    } else if (index >= span) {
        index = span - 1;
    }
    return index;
}

u16 ZoneWarp_CalculationPositionWeightBitsGrid_(ZoneWarp *warp, const VecFx32 *position) {
    ZoneWarpGridPosition *grid;
    u32 direction;

    direction = ZoneWarp_GetDirection(warp);
    grid = &warp->pos.grid;
    if (grid->width > 1) {
        return ((grid->width << 4) | (((position->x >> 12) - (s16)grid->x) / 16)) | (direction << 8);
    }
    if (grid->height > 1) {
        return ((grid->height << 4) | (((position->z >> 12) - (s16)grid->z) / 16)) | (direction << 8);
    }
    return (direction << 8) | 0x10;
}

u16 ZoneWarp_CalculationPositionWeightBitsRail_(ZoneWarp *warp, const RailPosition *position) {
    const ZoneWarpRailPosition *rail;
    u32 direction;
    BOOL frontFlip;
    BOOL sideFlip;
    s32 offset;

    rail = &warp->pos.rail;
    frontFlip = FALSE;
    sideFlip = FALSE;
    direction = ZoneWarp_GetDirection(warp);
    switch (rail->param) {
    case ZONE_WARP_RAIL_FLIP_FRONT:
        frontFlip = TRUE;
        break;
    case ZONE_WARP_RAIL_FLIP_SIDE:
        sideFlip = TRUE;
        break;
    case ZONE_WARP_RAIL_FLIP_BOTH:
        frontFlip = TRUE;
        sideFlip = TRUE;
        break;
    case ZONE_WARP_RAIL_FLIP_NONE:
        break;
    }
    if (rail->sideSpan > 1) {
        offset = position->positionSide - rail->positionSide;
        if (sideFlip) {
            offset = (rail->sideSpan - 1) - offset;
        }
        return ((rail->sideSpan << 4) | offset) | (direction << 8);
    }
    if (rail->frontSpan > 1) {
        offset = position->positionFront - rail->positionFront;
        if (frontFlip) {
            offset = (rail->frontSpan - 1) - offset;
        }
        return ((rail->frontSpan << 4) | offset) | (direction << 8);
    }
    return (direction << 8) | 0x10;
}

u32 ZoneWarp_GetDirection(const ZoneWarp *warp) {
    switch (warp->direction) {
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

void GetGridWarpOutPosition(ZoneWarp *warp, u32 direction, VecFx32 *position) {
    ZoneWarpGridPosition *grid = &warp->pos.grid;
    u32 warpDirection = ZoneWarp_GetDirection(warp);

    position->x = (s16)grid->x << 12;
    position->y = (s16)grid->y << 12;
    position->z = (s16)grid->z << 12;
    if (grid->width > 1) {
        position->x += CalculationWarpTransferAddend(direction, warpDirection, 0, 0, grid->width) << 16;
    } else if (grid->height > 1) {
        position->z += CalculationWarpTransferAddend(direction, warpDirection, 0, 0, grid->height) << 16;
    }
}

BOOL CheckWarpPositionMatch(const ZoneWarp *warp, const VecFx32 *position) {
    s32 x;
    s32 y;
    s32 z;
    const ZoneWarpGridPosition *grid;
    s32 warpX;
    s32 warpY;
    s32 warpZ;
    if (warp->isRail == 1) {
        return FALSE;
    }
    grid = &warp->pos.grid;
    x = position->x >> 12;
    y = position->y >> 12;
    z = position->z >> 12;
    warpX = (s16)grid->x;
    if (warpX <= x) {
        if (warpX + ((grid->width - 1) << 4) >= x) {
            warpY = (s16)grid->y;
            if (warpY - 2 <= y) {
                if (warpY + 2 >= y) {
                    warpZ = (s16)grid->z;
                    if (warpZ <= z) {
                        if (warpZ + ((grid->height - 1) << 4) >= z) {
                            return TRUE;
                        }
                    }
                }
            }
        }
    }
    return FALSE;
}

void GetRailWarpOutPosition(const ZoneWarp *warp, u32 direction, RailPosition *position) {
    const ZoneWarpRailPosition *rail = &warp->pos.rail;
    u32 warpDirection = ZoneWarp_GetDirection(warp);
    u16 param;

    position->componentId = rail->componentId;
    position->componentIsLine = 1;
    position->railDirection = ConvDirectionToRailDirection(warpDirection);
    position->positionSide = rail->positionSide;
    position->positionFront = rail->positionFront;
    param = rail->param;
    if (rail->sideSpan > 1) {
        position->positionSide +=
            (s16)CalculationWarpTransferAddend(direction, warpDirection, 1, param, rail->sideSpan);
    } else if (rail->frontSpan > 1) {
        position->positionFront += CalculationWarpTransferAddend(direction, warpDirection, 1, param, rail->frontSpan);
    }
}

BOOL CheckWarpPositionMatchRail(const ZoneWarp *warp, const RailPosition *position) {
    const ZoneWarpRailPosition *rail;

    if (warp->isRail == 0) {
        return FALSE;
    }
    rail = &warp->pos.rail;
    if (rail->componentId == position->componentId && rail->positionFront <= position->positionFront &&
        rail->positionFront + rail->frontSpan > position->positionFront &&
        rail->positionSide <= position->positionSide && rail->positionSide + rail->sideSpan > position->positionSide) {
        return TRUE;
    }
    return FALSE;
}

void GetBGEntityPositionGrid_(const ZoneBGEntity *entity, VecFx32 *position) {
    const s32 *coords;
    s32 x;
    s32 y;
    s32 z;

    coords = (const s32 *)entity->pos.grid;
    z = coords[1] << 16;
    x = coords[0] << 16;
    y = coords[2] << 12;
    position->x = x;
    position->y = y;
    position->z = z;
}

BOOL CheckBGPositionMatchGrid(const ZoneBGEntity *entity, const VecFx32 *position) {
    const s32 *coords;
    s32 zRaw;
    s32 x;
    s32 y;
    s32 z;

    if (entity->isRail == 1) {
        return FALSE;
    }
    zRaw = position->z;
    coords = (const s32 *)entity->pos.grid;
    z = (zRaw >> 4) / 4096;
    x = (position->x >> 4) / 4096;
    y = position->y >> 12;
    if (coords[0] == x && coords[1] == z && coords[2] - 2 <= y && coords[2] + 2 > y) {
        return TRUE;
    }
    return FALSE;
}

void GetBGEntityPositionRail_(const ZoneBGEntity *entity, RailPosition *position) {
    u32 direction;
    const u16 *values;

    values = &entity->pos.rail.componentId;
    switch (entity->direction) {
    case BG_ENTITY_DIRECTION_DOWN:
        direction = DIR_DOWN;
        break;
    case BG_ENTITY_DIRECTION_LEFT:
        direction = DIR_LEFT;
        break;
    case BG_ENTITY_DIRECTION_RIGHT:
        direction = DIR_RIGHT;
        break;
    case BG_ENTITY_DIRECTION_UP:
        direction = DIR_UP;
        break;
    default:
        direction = DIR_UP;
        break;
    }
    position->componentId = values[0];
    position->componentIsLine = 1;
    position->railDirection = ConvDirectionToRailDirection(direction);
    position->positionSide = ((const s16 *)values)[2];
    position->positionFront = values[1];
}

BOOL CheckBGPositionMatchRail(const ZoneBGEntity *entity, const RailPosition *position) {
    const u16 *values;

    if (entity->isRail == 0) {
        return FALSE;
    }
    values = &entity->pos.rail.componentId;
    if (values[0] == position->componentId && values[1] == position->positionFront &&
        (s16)values[2] == position->positionSide) {
        return TRUE;
    }
    return FALSE;
}

void GetTriggerCenterPosition_(const ZoneTrigger *trigger, VecFx32 *position) {
    const u16 *values;
    fx32 y;
    fx32 x;
    fx32 z;

    values = &trigger->pos.grid.x;
    z = (values[1] << 16) + FX_Div(values[3] << 16, 2 << 12);
    y = ((const s16 *)values)[4] << 12;
    x = (values[0] << 16) + FX_Div(values[2] << 16, 2 << 12);
    position->z = z;
    position->x = x;
    position->y = y;
}

BOOL CheckTriggerPositionMatchXYZ(const ZoneTrigger *trigger, const VecFx32 *position) {
    const u16 *values;
    s32 x;
    s32 y;
    s32 z;

    if (trigger->isRail == 1) {
        return FALSE;
    }
    values = &trigger->pos.grid.x;
    x = (position->x >> 4) / 4096;
    z = (position->z >> 4) / 4096;
    y = position->y >> 12;
    if (values[0] <= x && values[0] + values[2] > x && values[1] <= z && values[1] + values[3] > z &&
        ((const s16 *)values)[4] - 2 <= y && ((const s16 *)values)[4] + 2 > y) {
        return TRUE;
    }
    return FALSE;
}

BOOL CheckTriggerPositionMatchXZ(const ZoneTrigger *trigger, const VecFx32 *position) {
    s32 x;
    s32 z;
    const u16 *values;

    if (trigger->isRail == 1) {
        return FALSE;
    }
    values = &trigger->pos.grid.x;
    x = (position->x >> 4) / 4096;
    z = (position->z >> 4) / 4096;
    if (values[0] <= x && values[0] + values[2] > x && values[1] <= z && values[1] + values[3] > z) {
        return TRUE;
    }
    return FALSE;
}

BOOL CheckTriggerPositionMatchRail(const ZoneTrigger *trigger, const RailPosition *position) {
    const u16 *values;

    if (trigger->isRail == 0) {
        return FALSE;
    }
    values = &trigger->pos.rail.componentId;
    if (values[0] == position->componentId && values[1] <= position->positionFront &&
        values[1] + values[3] > position->positionFront && ((const s16 *)values)[2] <= position->positionSide &&
        ((const s16 *)values)[2] + values[4] > position->positionSide) {
        return TRUE;
    }
    return FALSE;
}
