// Overlay 71: the Funfest missions of type 4, where the player looks for sparkles hidden around the zones. Overlay
// 36's festival gimmick calls into it while such a mission runs. The file name is a guess
#include "types.h"
#include "entralink/funfest_mission/funfest_mission_gimmick.h"
#include "entralink/funfest_mission/funfest_mission_sparkle.h"
#include "field/actor/actor.h"
#include "field/effect/effect.h"
#include "field/map/map.h"
#include "field/rail/rail_field_rail.h"
#include "field/script/script.h"
#include "field/script/script_event.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "nitro/mi.h"
#include "system/system_link_festival.h"
#include "system/zone/zone_data.h"

#define POSITION_TO_GRID(pos) (((pos) >> 4) / FX32_ONE)
// How far above or below a sparkle the player still finds it
#define SPARKLE_HEIGHT_RANGE FX32_CONST(20)
// The script that gives what a sparkle hides
#define SCRID_FUNFEST_SPARKLE 0x2a21
#define SCRID_NONE 0xffff

static GameEvent *FunfestSparkle_PickUp(FunfestGimmick *gimmick, FunfestSparkleWork *work, u8 idx);
static BOOL FunfestSparkle_ShowAll(FunfestGimmick *gimmick, FunfestSparkleWork *work);
static BOOL FunfestSparkle_IsBlockedGrid(FunfestGimmick *gimmick, FunfestSparkleWork *work, const VecFx32 *position);
static BOOL FunfestSparkle_IsBlockedRail(FunfestGimmick *gimmick, FunfestSparkleWork *work,
                                         const RailPosition *position);
static FunfestSparkleZone *FunfestSparkle_GetZone(FunfestSparkleWork *work, u16 zoneId);

void FunfestSparkle_Show(FunfestGimmick *gimmick, FunfestSparkleWork *work) {
    FieldEffectFunfestSparkle_HideAll(gimmick->sparkles);
    if (work->count != 0) {
        FunfestSparkle_ShowAll(gimmick, work);
    }
}

BOOL FunfestSparkle_End(FunfestGimmick *gimmick, FunfestSparkleWork *work) {
    BOOL result;

    if (work->placeCount != 0) {
        result = TRUE;
    } else {
        result = FALSE;
    }
    FieldEffectFunfestSparkle_HideAll(gimmick->sparkles);
    MI_CpuClear32(work, sizeof(FunfestSparkleWork));
    return result;
}

GameEvent *FunfestSparkle_CheckPickUpGrid(FunfestGimmick *gimmick, const VecFx32 *position) {
    FunfestSparkleWork *work = &gimmick->work->sparkle;
    int i;
    ZoneBGEntity *place;

    for (i = 0; i < work->count; i++) {
        place = &work->places[work->placeIndex[i]];
        if (FieldEffectFunfestSparkle_IsShown(gimmick->sparkles, i) && place->isRail == FALSE &&
            CheckBGPositionMatchGrid(place, position)) {
            return FunfestSparkle_PickUp(gimmick, work, i);
        }
    }
    return NULL;
}

GameEvent *FunfestSparkle_CheckPickUpRail(FunfestGimmick *gimmick, const RailPosition *position) {
    FunfestSparkleWork *work = &gimmick->work->sparkle;
    int i;
    ZoneBGEntity *place;

    Field_GetResolvedControllerTypeID(gimmick->field);
    for (i = 0; i < work->count; i++) {
        place = &work->places[work->placeIndex[i]];
        if (FieldEffectFunfestSparkle_IsShown(gimmick->sparkles, i) && place->isRail == TRUE &&
            CheckBGPositionMatchRail(place, position)) {
            return FunfestSparkle_PickUp(gimmick, work, i);
        }
    }
    return NULL;
}

BOOL FunfestSparkle_IsOnTile(FunfestGimmick *gimmick, u16 x, u16 z, fx32 height) {
    int i;
    FunfestSparkleWork *work = &gimmick->work->sparkle;
    FunfestSparkleZone *zone;
    ZoneBGEntity *place;
    RailPosition railPosition;
    VecFx32 pos;

    Field_GetResolvedControllerTypeID(gimmick->field);
    if (work->count == 0) {
        return FALSE;
    }
    zone = FunfestSparkle_GetZone(work, work->zoneId);
    for (i = 0; i < work->count; i++) {
        place = &work->places[work->placeIndex[i]];
        if (zone->found[i] == FALSE) {
            if (place->isRail == FALSE) {
                GetBGEntityCenterPositionGrid(place, &pos);
            } else {
                GetBGEntityPositionRail(place, &railPosition);
                FieldRailSystem_GetLocationPosition(gimmick->railSystem, &railPosition, &pos);
            }
            if (POSITION_TO_GRID(pos.x) == x && POSITION_TO_GRID(pos.z) == z &&
                pos.y - SPARKLE_HEIGHT_RANGE <= height && pos.y + SPARKLE_HEIGHT_RANGE >= height) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

static GameEvent *FunfestSparkle_PickUp(FunfestGimmick *gimmick, FunfestSparkleWork *work, u8 idx) {
    FunfestSparkleZone *zone = FunfestSparkle_GetZone(work, work->zoneId);
    u16 value = FieldEffectFunfestSparkle_GetValue(gimmick->sparkles, idx);
    GameEvent *event;

    FieldEffectFunfestSparkle_Hide(gimmick->sparkles, idx);
    zone->found[idx] = TRUE;
    if (value == 0) {
        return NULL;
    }
    event = EventScriptCall_Create(gimmick->gsys, SCRID_FUNFEST_SPARKLE, NULL, HEAPID_FIELD_MAP);
    ScriptWork_SetParams(EventScriptCall_GetWork(event), value, 0, 0, 0);
    return event;
}

static BOOL FunfestSparkle_ShowAll(FunfestGimmick *gimmick, FunfestSparkleWork *work) {
    FunfestSparkleZone *zone;
    ZoneBGEntity *place;
    RailPosition railPosition;
    VecFx32 pos;
    int i;

    Field_GetResolvedControllerTypeID(gimmick->field);
    zone = FunfestSparkle_GetZone(work, work->zoneId);
    for (i = 0; i < work->count; i++) {
        place = &work->places[work->placeIndex[i]];
        if (zone->found[i] != FALSE) {
            continue;
        }
        if (place->isRail == FALSE) {
            GetBGEntityCenterPositionGrid(place, &pos);
            if (FunfestSparkle_IsBlockedGrid(gimmick, work, &pos)) {
                zone->found[i] = TRUE;
                continue;
            }
        } else {
            GetBGEntityPositionRail(place, &railPosition);
            if (FunfestSparkle_IsBlockedRail(gimmick, work, &railPosition)) {
                zone->found[i] = TRUE;
                continue;
            }
            FieldRailSystem_GetLocationPosition(gimmick->railSystem, &railPosition, &pos);
        }
        FieldEffectFunfestSparkle_Show(gimmick->sparkles, i, work->values[i], &pos);
    }
    return TRUE;
}

// Whether something else is on the tile: an actor other than the player, or a trigger
static BOOL FunfestSparkle_IsBlockedGrid(FunfestGimmick *gimmick, FunfestSparkleWork *work, const VecFx32 *position) {
    FieldActor *actor = FindActorByGPosition(gimmick->actors, POSITION_TO_GRID(position->x),
                                             POSITION_TO_GRID(position->z), position->y, SPARKLE_HEIGHT_RANGE, FALSE);

    if (actor != NULL && actor != gimmick->playerActor) {
        return TRUE;
    }
    if (GetTriggerSCRIDAtPositionGrid(gimmick->eventData, gimmick->eventWork, position, 8) != SCRID_NONE) {
        return TRUE;
    }
    return FALSE;
}

static BOOL FunfestSparkle_IsBlockedRail(FunfestGimmick *gimmick, FunfestSparkleWork *work,
                                         const RailPosition *position) {
    FieldActor *actor = FindActorByRailPosition(gimmick->actors, position, FALSE);

    if (actor != NULL && actor != gimmick->playerActor) {
        return TRUE;
    }
    if (GetTriggerSCRIDAtPositionRail(gimmick->eventData, gimmick->eventWork, position) != SCRID_NONE) {
        return TRUE;
    }
    return FALSE;
}

// The zone's record, or the first one when the zone has none
static FunfestSparkleZone *FunfestSparkle_GetZone(FunfestSparkleWork *work, u16 zoneId) {
    int i;

    for (i = 0; i < work->zoneCount; i++) {
        if (work->zones[i].zoneId == zoneId) {
            return &work->zones[i];
        }
    }
    return &work->zones[0];
}
