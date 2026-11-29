// The gimmick of Nuvema Town (zones 389, 397 and 317 load it), a model standing in Nuvema Town. The name is a guess:
// the overlay embeds no file name
#include "types.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "field/gimmick/gimmick_nuvema.h"
#include "field/map/map.h"
#include "field/map/map_attribute.h"
#include "field/map/map_expansion_obj.h"
#include "gfl/g3d/g3d_system.h"
#include "nitro/fx.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_rtc.h"
#include "system/game/game_system.h"
#include "system/sound/sound_system.h"

typedef struct {
    BOOL playing;
    BOOL night;
} NuvemaGimmickWork;

static GameEventReturnCode GimmickNuvema_WaitEvent(GameEvent *event, u32 *state, void *data);

static const G3DSceneAnimationSetup sAnimations[] = { { 1, 0 }, { 2, 0 } };

static const G3DSceneResourceSetup sDayResources[] = { { ARCID_GIMMICK_NUVEMA, 0, 0 },
                                                       { ARCID_GIMMICK_NUVEMA, 1, 0 },
                                                       { ARCID_GIMMICK_NUVEMA, 2, 0 } };

static const G3DSceneActorSetup sActors[] = {
    { 0, 0, 0, 0, sAnimations, NELEMS(sAnimations) },
};

static const G3DSceneSetup sDaySceneSetup = { sDayResources, NELEMS(sDayResources), sActors, NELEMS(sActors) };

static const G3DSceneResourceSetup sNightResources[] = { { ARCID_GIMMICK_NUVEMA, 3, 0 },
                                                         { ARCID_GIMMICK_NUVEMA, 4, 0 },
                                                         { ARCID_GIMMICK_NUVEMA, 5, 0 } };

static const G3DSceneSetup sNightSceneSetup = { sNightResources, NELEMS(sNightResources), sActors, NELEMS(sActors) };

void GimmickNuvema_Init(Field *field) {
    u32 period;
    FieldExpObjAnim *anm;
    s32 i;
    NuvemaGimmickWork *work;
    FieldExpObjSystem *system;
    u32 *state;
    GameData *gameData;

    gameData = GSYS_GetGameData(Field_GetGameSystem(field));
    state = GimmickState_GetUserData(GameData_GetGimmickState(gameData), GIMMICK_NUVEMA);
    system = Field_GetExpObjSystem(field);
    Field_AllocGimmickWorkBlock(field, 1, Field_GetHeapID(field), sizeof(NuvemaGimmickWork));
    work = Field_GetGimmickWorkBlock(field, 1);
    work->playing = FALSE;
    period = GetRealTimeDayPeriod(GameData_GetSeason(gameData));
    if (period == DAY_PERIOD_NIGHT || period == DAY_PERIOD_MIDNIGHT) {
        LoadFieldExpandObjData(system, &sNightSceneSetup, 0);
        work->night = TRUE;
    } else {
        LoadFieldExpandObjData(system, &sDaySceneSetup, 0);
        work->night = FALSE;
    }
    {
        // Tile (784, 752), in Nuvema Town
        VecFx32 position = { FX32_CONST(784 * 16), 0, FX32_CONST(752 * 16) };

        FieldExpObj_GetActorMatrixPtr(system, 0, 0)->translation = position;
    }
    FieldExpObj_SetActorCulling(system, 0, 0, 1);
    FieldExpObj_SetActorHidden(system, 0, 0, *state ? FALSE : TRUE);
    for (i = 0; i < 2; i++) {
        anm = FieldExpObj_GetAnimInfo(system, 0, 0, i);
        FieldExpObjAnim_SetLooped(anm, FALSE);
        FieldExpObjAnim_SetPaused(anm, TRUE);
        FieldExpObj_SetAnim(system, 0, 0, i, *state ? TRUE : FALSE);
    }
}

void GimmickNuvema_End(Field *field) {
    FieldExpObj_FreeScene(Field_GetExpObjSystem(field), 0);
    Field_DeleteGimmickWorkBlock(field, 1);
}

void GimmickNuvema_Update(Field *field) {
    FieldExpObjSystem *system;
    NuvemaGimmickWork *work;
    u32 *state;

    system = Field_GetExpObjSystem(field);
    work = Field_GetGimmickWorkBlock(field, 1);
    if (work->playing) {
        FieldExpObj_StepAllAnimations(system);
        if (!work->night && FieldExpObj_GetAnimFrame(system, 0, 0, 0) == FX32_CONST(60)) {
            GFL_SoundSEPlay(SEQ_SE_OPEN_03);
        }
        if (FieldExpObjAnim_IsPlaybackFinished(FieldExpObj_GetAnimInfo(system, 0, 0, 0))) {
            FieldExpObj_SetActorHidden(system, 0, 0, TRUE);
            work->playing = FALSE;
            state = GimmickState_GetUserData(GameData_GetGimmickState(GSYS_GetGameData(Field_GetGameSystem(field))),
                                             GIMMICK_NUVEMA);
            *state = FALSE;
        }
    }
}

void GimmickNuvema_PlayModel(Field *field) {
    s32 i;
    NuvemaGimmickWork *work;
    FieldExpObjSystem *system;

    system = Field_GetExpObjSystem(field);
    work = Field_GetGimmickWorkBlock(field, 1);
    work->playing = TRUE;
    FieldExpObj_SetActorHidden(system, 0, 0, FALSE);
    for (i = 0; i < 2; i++) {
        FieldExpObjAnim_SetPaused(FieldExpObj_GetAnimInfo(system, 0, 0, i), FALSE);
    }
    if (work->night) {
        GFL_SoundSEPlay(SEQ_SE_OPEN_01);
    } else {
        GFL_SoundSEPlay(SEQ_SE_OPEN_02);
    }
}

GameEvent *GimmickNuvema_CreateWaitEvent(GameSystem *gsys) {
    return GameEvent_Create(gsys, NULL, GimmickNuvema_WaitEvent, 0);
}

static GameEventReturnCode GimmickNuvema_WaitEvent(GameEvent *event, u32 *state, void *data) {
    NuvemaGimmickWork *work = Field_GetGimmickWorkBlock(GSYS_GetField(GameEvent_GetGameSystem(event)), 1);

    if (work->playing) {
        return GAMEEVENT_CONTINUE;
    }
    return GAMEEVENT_DONE;
}
