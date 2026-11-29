#include "types.h"
#include "constants/pokemon.h"
#include "field/actor/actor.h"
#include "field/camera/camera.h"
#include "field/effect/effect_encounter_effect.h"
#include "field/event/event_fly.h"
#include "field/event/event_map_change.h"
#include "field/map/map.h"
#include "field/map/map_no_grid_mapper.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_fade.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "struct_decls.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_field_event.h"
#include "system/game/game_system.h"
#include "system/player/player_my_status.h"
#include "system/zone/zone_data.h"

struct FlyEventWork {
    GameSystem *gsys;
    const VecFx32 *bind;
    u32 zoneId;
    ZoneSpawnInfo spawn;
    // The field effects of flying off and of landing, by the player's sex
    u32 effectOut;
    u32 effectIn;
};

GameEvent *EventFly_CreateMapChangeEvent(GameSystem *gsys, Field *field, u32 zoneId) {
    GameEvent *event;
    FlyEventWork *work;

    event = GameEvent_Create(gsys, NULL, EventFly_Callback, sizeof(FlyEventWork));
    work = GameEvent_GetData(event);
    MI_CpuFill8(work, 0, sizeof(FlyEventWork));
    work->gsys = gsys;
    work->zoneId = zoneId;
    if (getTrainerGender(GetGameDataPlayerInfo(GSYS_GetGameData(gsys))) == GENDER_MALE) {
        work->effectOut = FIELD_3D_CUTIN_FLY_OUT_MALE;
        work->effectIn = FIELD_3D_CUTIN_FLY_IN_MALE;
    } else {
        work->effectOut = FIELD_3D_CUTIN_FLY_OUT_FEMALE;
        work->effectIn = FIELD_3D_CUTIN_FLY_IN_FEMALE;
    }
    LoadZoneSpawnInfoCheckRail(&work->spawn, zoneId);
    return event;
}

// The takeoff, map change, landing effect and camera restoration.
enum {
    FLY_STEP_PREPARE_TAKEOFF = 0,
    FLY_STEP_START_TAKEOFF_CAMERA = 1,
    FLY_STEP_PLAY_TAKEOFF_EFFECT = 2,
    FLY_STEP_FADE_OUT = 3,
    FLY_STEP_CHANGE_MAP = 4,
    FLY_STEP_PREPARE_LANDING = 5,
    FLY_STEP_START_LANDING_CAMERA = 6,
    FLY_STEP_PREPARE_LANDING_SURFACE = 7,
    FLY_STEP_PLAY_LANDING_EFFECT = 8,
    FLY_STEP_RETURN_CAMERA = 9,
    FLY_STEP_WAIT_RETURN_CAMERA = 10,
};

GameEventReturnCode EventFly_Callback(GameEvent *event, u32 *state, void *data) {
    FlyEventWork *work = data;
    Field *field = GSYS_GetField(work->gsys);
    FieldCamera *camera = Field_GetCameraSystem(field);
    void *g3dCutin = Field_Get3DCi(field);
    NoGridMapper *mapper = Field_GetNoGridMapper(field);
    GameEvent *next;
    FieldActor *actor;
    u32 enabled;

    switch (*state) {
    case FLY_STEP_PREPARE_TAKEOFF:
        FieldCamera_SetUseBoundaryEnable(camera, FALSE);
        work->bind = FieldCamera_GetBind(camera);
        FieldCamera_FinishDelay(camera);
        (*state)++;
        break;
    case FLY_STEP_START_TAKEOFF_CAMERA: {
        VecFx32 takeoffPosition;
        FieldEvCameraAnimationSetup takeoffSetup;

        if (work->bind != NULL && FieldCamera_IsDelayActive(camera)) {
            break;
        }
        FieldNoGridMapper_SetCameraAreaEnabled(mapper, FALSE);
        FieldCamera_ClearBind(camera);
        FieldCamera_EVCameraInit(camera);
        FieldPlayer_GetWPosition(Field_GetPlayer(field), &takeoffPosition);
        takeoffSetup.targetCoords.pitch = 0x25d8;
        takeoffSetup.targetCoords.yaw = 0;
        takeoffSetup.targetCoords.distance = 0xed000;
        takeoffSetup.targetCoords.extraTranslation.x = 0;
        takeoffSetup.targetCoords.extraTranslation.y = 4 * FX32_ONE;
        takeoffSetup.targetCoords.extraTranslation.z = 0;
        takeoffSetup.targetCoords.targetPosition = takeoffPosition;
        takeoffSetup.targetCoords.fov = 0xe38;
        takeoffSetup.flags.animateExtraTranslation = TRUE;
        takeoffSetup.flags.animatePitch = TRUE;
        takeoffSetup.flags.animateYaw = FALSE;
        takeoffSetup.flags.animateTargetDistance = TRUE;
        takeoffSetup.flags.animateFOV = TRUE;
        takeoffSetup.flags.animateTargetPosition = TRUE;
        FieldCameraAnim_SetAnimation(camera, &takeoffSetup, 10);
        (*state)++;
    }
    case FLY_STEP_PLAY_TAKEOFF_EFFECT:
        if (FieldCamera_IsAnimating(camera)) {
            break;
        }
        DisableAllActorsMovement(Field_GetActorSystem(field));
        next = EventFieldEffect_Create(work->gsys, g3dCutin, work->effectOut);
        if (next != NULL) {
            GameEvent_ChainNext(event, next);
        }
        (*state)++;
        break;
    case FLY_STEP_FADE_OUT:
        EnableAllActorsMovement(Field_GetActorSystem(field));
        SetActorHidden(FieldPlayer_GetActor(Field_GetPlayer(field)), TRUE);
        FieldCameraAnim_EVCameraEnd(camera);
        GameEvent_ChainNext(event,
                            EventGameTransition_CreateFadeOutEvent(work->gsys, field, FIELD_TRANSITION_FADE_BLACK, 0));
        (*state)++;
        break;
    case FLY_STEP_CHANGE_MAP:
        GameEvent_ChainNext(event, EventMapChange_CreateForFly(work->gsys, field, (u16)work->zoneId, &work->spawn, 1));
        (*state)++;
        break;
    case FLY_STEP_PREPARE_LANDING:
        PlaceName_Cancel(Field_GetPlaceName(field));
        work->bind = FieldCamera_GetBind(camera);
        FieldCamera_FinishDelay(camera);
        (*state)++;
        break;
    case FLY_STEP_START_LANDING_CAMERA: {
        VecFx32 landingPosition;
        FieldEvCameraAnimationSetup landingSetup;

        if (work->bind != NULL && FieldCamera_IsDelayActive(camera)) {
            break;
        }
        FieldNoGridMapper_SetCameraAreaEnabled(mapper, FALSE);
        FieldCamera_ClearBind(camera);
        FieldCameraAnim_EnsureInitDone(camera);
        FieldCamera_SetUseBoundaryEnable(camera, FALSE);
        FieldPlayer_GetWPosition(Field_GetPlayer(field), &landingPosition);
        landingSetup.targetCoords.pitch = 0x25d8;
        landingSetup.targetCoords.yaw = 0;
        landingSetup.targetCoords.distance = 0xed000;
        landingSetup.targetCoords.extraTranslation.x = 0;
        landingSetup.targetCoords.extraTranslation.y = 4 * FX32_ONE;
        landingSetup.targetCoords.extraTranslation.z = 0;
        landingSetup.targetCoords.targetPosition = landingPosition;
        landingSetup.targetCoords.fov = 0xe38;
        landingSetup.flags.animateExtraTranslation = TRUE;
        landingSetup.flags.animatePitch = TRUE;
        landingSetup.flags.animateYaw = FALSE;
        landingSetup.flags.animateTargetDistance = TRUE;
        landingSetup.flags.animateFOV = TRUE;
        landingSetup.flags.animateTargetPosition = TRUE;
        FieldCameraAnim_SetAnimation(camera, &landingSetup, 1);
        (*state)++;
    }
    case FLY_STEP_PREPARE_LANDING_SURFACE:
        if (FieldCamera_IsAnimating(camera)) {
            break;
        }
        SetActorHidden(FieldPlayer_GetActor(Field_GetPlayer(field)), TRUE);
        enabled = GFL_BGSystemGetEnabledBGsA();
        FieldG2D_SetLCDConfig();
        GFL_BGSystemSetEnabledBGsA(enabled);
        FieldG2D_Prepare3DSurface(field);
        (*state)++;
        break;
    case FLY_STEP_PLAY_LANDING_EFFECT:
        DisableAllActorsMovement(Field_GetActorSystem(field));
        next = EventFieldEffect_Create(work->gsys, g3dCutin, work->effectIn);
        if (next != NULL) {
            GameEvent_ChainNext(event, next);
        } else {
            actor = FieldPlayer_GetActor(Field_GetPlayer(field));
            SetActorHidden(actor, FALSE);
            CheckSetActorFaceDirection(actor, 1);
            next = GameEvent_Create(work->gsys, event, EventFly_FadeOutEventMain, 0);
            GameEvent_ChainNext(event, next);
        }
        (*state)++;
        break;
    case FLY_STEP_RETURN_CAMERA: {
        FieldEvCameraAnimationFlags returnFlags;

        EnableAllActorsMovement(Field_GetActorSystem(field));
        PlaceName_ShowForZone(Field_GetPlaceName(field), work->zoneId);
        returnFlags.animateExtraTranslation = TRUE;
        returnFlags.animatePitch = TRUE;
        returnFlags.animateYaw = FALSE;
        returnFlags.animateTargetDistance = TRUE;
        returnFlags.animateFOV = TRUE;
        returnFlags.animateTargetPosition = TRUE;
        FieldCameraAnim_SetReturnAnimation(camera, &returnFlags, 10);
        (*state)++;
    }
    case FLY_STEP_WAIT_RETURN_CAMERA:
        if (FieldCamera_IsAnimating(camera)) {
            break;
        }
        if (work->bind != NULL) {
            FieldCamera_SetBind(camera, work->bind);
        }
        FieldCamera_EnableDelay(camera);
        FieldNoGridMapper_SetCameraAreaEnabled(mapper, TRUE);
        FieldCameraAnim_EVCameraEnd(camera);
        FieldCamera_SetUseBoundaryEnable(camera, TRUE);
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

// The fallback fade when the landing effect could not be created.
enum {
    FLY_FALLBACK_FADE_STEP_START = 0,
    FLY_FALLBACK_FADE_STEP_WAIT = 1,
};

GameEventReturnCode EventFly_FadeOutEventMain(GameEvent *event, u32 *state, void *data) {
    GameSystem *gsys;

    gsys = GameEvent_GetGameSystem(event);
    GSYS_GetField(gsys);
    switch (*state) {
    case FLY_FALLBACK_FADE_STEP_START:
        GFL_FadeSet(3, 16, 0, 0);
        ++*state;
        break;
    case FLY_FALLBACK_FADE_STEP_WAIT:
        if (!GFL_FadeIsRunning()) {
            return GAMEEVENT_DONE;
        }
        break;
    }
    return GAMEEVENT_CONTINUE;
}
