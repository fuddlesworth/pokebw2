// The ROM names this file fes_gimmick.c.
// The Funfest's field gimmick: loads the overlay of the festival's current mission when the field starts and hands
// the mission its calls. The name is the ROM's own, from GFL_HeapAllocate's file argument. Names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)
#include "types.h"
#include "entralink/entralink_rival_select.h"
#include "entralink/funfest_mission/funfest_mission_data.h"
#include "entralink/funfest_mission/funfest_mission_gimmick.h"
#include "entralink/funfest_mission/funfest_mission_hollow.h"
#include "entralink/funfest_mission/funfest_mission_people.h"
#include "entralink/funfest_mission/funfest_mission_sparkle.h"
#include "field/effect/effect.h"
#include "field/map/map.h"
#include "field/map/map_no_grid_mapper.h"
#include "field/player/player.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_gf_overlay.h"
#include "system/game/game_data.h"
#include "system/game/game_event_work.h"
#include "system/game/game_system.h"
#include "system/system_funfest_mission.h"
#include "system/system_link_festival.h"

// The event flags that the first kind of mission clears when it ends
#define FIRST_MISSION_FLAG 0x3a1
#define MISSION_FLAG_COUNT 12

static void FunfestGimmick_SetEnabled(FunfestGimmick *gimmick, BOOL enabled);
static void ClearFunfestEventFlags(FunfestGimmick *gimmick);

FunfestGimmick *FunfestGimmick_Create(GameSystem *gsys, Field *field, HeapID heapId) {
    FunfestGimmick *gimmick = GFL_HeapAllocate(heapId, sizeof(FunfestGimmick), TRUE, "fes_gimmick.c", 74);
    NoGridMapper *mapper;

    gimmick->gsys = gsys;
    gimmick->gameData = GSYS_GetGameData(gsys);
    gimmick->festival = GSYS_GetLinkFestival(gsys);
    gimmick->mission = GetFunfestMissionCfg(gimmick->festival);
    gimmick->work = LinkFestival_GetMissionWork(gimmick->festival);
    gimmick->field = field;
    gimmick->eventData = GameData_GetEventData(gimmick->gameData);
    gimmick->eventWork = GameData_GetEventWork(gimmick->gameData);
    mapper = Field_GetNoGridMapper(field);
    if (mapper != NULL) {
        gimmick->railSystem = FieldNoGridMapper_GetRailSystem(mapper);
    }
    FunfestGimmick_SetEnabled(gimmick, TRUE);
    return gimmick;
}

void FunfestGimmick_Free(FunfestGimmick *gimmick) {
    FunfestGimmick_SetEnabled(gimmick, FALSE);
    MI_CpuFill8(gimmick, 0, sizeof(FunfestGimmick));
    GFL_HeapFree(gimmick);
}

static void FunfestGimmick_SetEnabled(FunfestGimmick *gimmick, BOOL enabled) {
    if (enabled) {
        u32 overlayId;

        if (getStatusOfFunfestMission(gimmick->festival)) {
            switch (gimmick->mission->header.kind) {
            case MISSION_SPARKLE:
                overlayId = OVERLAY_ID(71);
                break;
            case MISSION_PEOPLE:
                overlayId = OVERLAY_ID(72);
                break;
            case MISSION_HOLLOW:
                overlayId = OVERLAY_ID(73);
                break;
            default:
                return;
            }
            gimmick->overlayLoaded = TRUE;
            gimmick->overlayId = overlayId;
            GFL_OvlLoad(overlayId);
        }
    } else if (gimmick->overlayLoaded) {
        GFL_OvlUnload(gimmick->overlayId);
        gimmick->overlayLoaded = FALSE;
    }
}

void FunfestGimmick_BindActorSystem(FunfestGimmick *funfest, MMSystem *actorSystem) {
    funfest->actors = actorSystem;
    if (getStatusOfFunfestMission(funfest->festival)) {
        if (funfest->mission->header.kind == MISSION_PEOPLE) {
            FunfestMissionGimmick_LoadActorResource(funfest, &funfest->work->people);
        }
    }
}

void FunfestGimmick_BindPlayer(FunfestGimmick *funfest, FieldEffects *effects, FieldPlayer *player) {
    funfest->effects = effects;
    funfest->player = player;
    funfest->playerActor = FieldPlayer_GetActor(player);
    funfest->sparkles = FieldEffectFunfestSparkle_Start(funfest->effects);
}

void FunfestGimmick_DeleteSparkles(FunfestGimmick *funfest) {
    if (funfest->sparkles != NULL) {
        FieldEffects_DeleteObject(funfest->sparkles);
        funfest->sparkles = NULL;
    }
}

void FunfestGimmick_StartMission(FunfestGimmick *funfest) {
    if (getStatusOfFunfestMission(funfest->festival)) {
        MI_CpuFill8(&LinkFestival_GetMissionWork(funfest->festival)->people, 0, sizeof(FunfestMissionWork));
        switch (funfest->mission->header.kind) {
        case MISSION_FLAGS:
            ClearFunfestEventFlags(funfest);
            break;
        case MISSION_HOLLOW:
            if (FunfestMissionHollow_IsActive(funfest)) {
                FunfestMissionHollow_Setup(funfest);
            }
            break;
        case MISSION_PEOPLE:
            FunfestMissionPeople_LoadSpecies(funfest, &funfest->work->people);
            break;
        }
    }
}

static void ClearFunfestEventFlags(FunfestGimmick *gimmick) {
    int flag;

    for (flag = FIRST_MISSION_FLAG; flag <= FIRST_MISSION_FLAG + MISSION_FLAG_COUNT - 1; flag++) {
        EventWork_FlagReset(gimmick->eventWork, flag);
    }
}

void FunfestGimmick_OnZoneEnter(FunfestGimmick *funfest) {
    if (getStatusOfFunfestMission(funfest->festival)) {
        switch (funfest->mission->header.kind) {
        case MISSION_SPARKLE:
            FunfestMissionGimmick_LoadActorResource(funfest, &funfest->work->people);
            break;
        case MISSION_PEOPLE:
            FunfestMissionGimmick_RemoveBlockedPeople(funfest, &funfest->work->people);
            break;
        }
    }
}

BOOL FunfestGimmick_EndMission(FunfestGimmick *funfest) {
    LinkFestivalMissionWork *work = LinkFestival_GetMissionWork(funfest->festival);

    if (!getStatusOfFunfestMission(funfest->festival)) {
        return FALSE;
    }
    switch (funfest->mission->header.kind) {
    case MISSION_SPARKLE:
        return FunfestSparkle_End(funfest, &work->sparkle);
    case MISSION_PEOPLE:
        return FunfestMissionGimmick_End(funfest, &work->people);
    case MISSION_HOLLOW:
        return RivalSelect_RemoveHollowActorIfMission(funfest);
    default:
        return FALSE;
    }
}

BOOL FunfestGimmick_IsCurrent(FunfestGimmick *funfest, u32 type) {
    if (getStatusOfFunfestMission(funfest->festival)) {
        if (funfest->mission->header.kind == type) {
            return TRUE;
        }
        return FALSE;
    }
    return FALSE;
}

GameEvent *FunfestGimmick_CheckEventGrid(FunfestGimmick *funfest, const VecFx32 *position) {
    if (!getStatusOfFunfestMission(funfest->festival)) {
        return NULL;
    }
    if (funfest->mission->header.kind == MISSION_SPARKLE) {
        return FunfestSparkle_CheckPickUpGrid(funfest, position);
    }
    return NULL;
}

GameEvent *FunfestGimmick_CheckEventRail(FunfestGimmick *funfest, const RailPosition *position) {
    if (!getStatusOfFunfestMission(funfest->festival)) {
        return NULL;
    }
    if (funfest->mission->header.kind == MISSION_SPARKLE) {
        return FunfestSparkle_CheckPickUpRail(funfest, position);
    }
    return NULL;
}

BOOL FunfestGimmick_IsSparkleOnTile(FunfestGimmick *funfest, u16 x, u16 z, fx32 height) {
    if (!getStatusOfFunfestMission(funfest->festival)) {
        return FALSE;
    }
    if (funfest->mission->header.kind == MISSION_SPARKLE) {
        return FunfestSparkle_IsOnTile(funfest, x, z, height);
    }
    return FALSE;
}

void DeleteFunfestActor(FunfestGimmick *funfest, u16 zoneId, u8 actorIndex) {
    LinkFestivalMissionWork *work = LinkFestival_GetMissionWork(funfest->festival);

    if (getStatusOfFunfestMission(funfest->festival)) {
        if (funfest->mission->header.kind == MISSION_PEOPLE) {
            FunfestMissionGimmick_RemovePerson(funfest, &work->people, zoneId, actorIndex);
        }
    }
}

u32 FunfestGimmick_IsOnSale(FunfestGimmick *funfest) {
    if (FunfestGimmick_IsCurrent(funfest, MISSION_PEOPLE)) {
        return FunfestMissionPeople_IsOnSale(funfest->mission);
    }
    return 0;
}

void FunfestGimmick_BoostPartyLevels(FunfestGimmick *gimmick, PokemonParty *party) {
    if (FunfestGimmick_IsCurrent(gimmick, MISSION_PEOPLE)) {
        FunfestMissionGimmick_BoostPartyLevels(gimmick, party);
    }
}

BOOL hollowFunfestMissions(FunfestGimmick *gimmick, u32 id) {
    if (FunfestGimmick_IsCurrent(gimmick, MISSION_HOLLOW) && FunfestMissionHollow_IsActive(gimmick) &&
        RivalSelect_FindEntryIndex(gimmick, id) != RIVAL_ENTRY_NONE) {
        return TRUE;
    }
    return FALSE;
}
