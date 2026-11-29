#include "types.h"
#include "field/event/event_pokemon_center.h"
#include "field/map/map.h"
#include "field/map/map_attribute.h"
#include "field/map/map_build_model.h"
#include "field/map/map_g3d_mapper.h"
#include "gfl/gfl_calculation_tool.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"
#include "system/game/game_event.h"
#include "system/game/game_system.h"
#include "system/sound/sound_event_sound.h"
#include "system/sound/sound_system.h"

// Where the balls go on the healing machine, from its position
// clang-format off
static const VecFx32 POKECEN_HEAL_MONSBALL_POSITIONS[6] = {
    { FX32_CONST(-4), FX32_CONST(14), FX32_CONST(-3) },
    { FX32_CONST(4), FX32_CONST(14), FX32_CONST(-3) },
    { FX32_CONST(9), FX32_CONST(14), FX32_CONST(4) },
    { FX32_CONST(4), FX32_CONST(14), FX32_CONST(8) },
    { FX32_CONST(-4), FX32_CONST(14), FX32_CONST(8) },
    { FX32_CONST(-9), FX32_CONST(14), FX32_CONST(4) },
};

// clang-format on

GameEvent *EventPokemonCenHeal_Create(GameSystem *gsys, GameEvent *parent, u8 ballCount) {
    GameEvent *event;

    event = GameEvent_Create(gsys, parent, EventPokemonCenHeal_Callback, sizeof(EventPokeCenHealData));
    EventPokemonCenHeal_Init(GameEvent_GetData(event), gsys, ballCount);
    return event;
}

// The healing-machine animations and restoration of the field music.
enum {
    POKECEN_HEAL_STEP_SPAWN_BALLS = 0,
    POKECEN_HEAL_STEP_START_ANIMATIONS = 1,
    POKECEN_HEAL_STEP_WAIT_ANIMATIONS = 2,
    POKECEN_HEAL_STEP_RESTORE_BGM = 3,
    POKECEN_HEAL_STEP_FINISH = 4,
};

GameEventReturnCode EventPokemonCenHeal_Callback(GameEvent *event, u32 *state, void *data) {
    EventPokeCenHealData *work;

    work = data;
    switch (*state) {
    case POKECEN_HEAL_STEP_SPAWN_BALLS:
        if (work->frameCounter % 15 == 0) {
            EventPokemonCenHeal_SpawnMonsBall(work);
            if (work->ballCount <= work->animationCount) {
                EventPokemonCenHeal_ChangeState(work, state, POKECEN_HEAL_STEP_START_ANIMATIONS);
            }
        }
        break;
    case POKECEN_HEAL_STEP_START_ANIMATIONS:
        if (work->frameCounter > 10) {
            EventPokemonCenHeal_StartAnimations(work);
            GameEvent_ChainNext(event, EventMEPlay_Create(Field_GetGameSystem(work->field), 0x514));
            EventPokemonCenHeal_ChangeState(work, state, POKECEN_HEAL_STEP_WAIT_ANIMATIONS);
        }
        break;
    case POKECEN_HEAL_STEP_WAIT_ANIMATIONS:
        if (EventPokemonCenHeal_IsAnimationDone(work)) {
            EventPokemonCenHeal_PauseAnimation(work);
            EventPokemonCenHeal_ChangeState(work, state, POKECEN_HEAL_STEP_RESTORE_BGM);
        }
        break;
    case POKECEN_HEAL_STEP_RESTORE_BGM:
        GameEvent_ChainNext(event, EventPushBGMFinish_Create(Field_GetGameSystem(work->field), 0, 6));
        EventPokemonCenHeal_ChangeState(work, state, POKECEN_HEAL_STEP_FINISH);
        break;
    case POKECEN_HEAL_STEP_FINISH:
        EventPokemonCenHeal_End(work);
        return GAMEEVENT_DONE;
    }
    work->frameCounter++;
    return GAMEEVENT_CONTINUE;
}

void EventPokemonCenHeal_Init(EventPokeCenHealData *work, GameSystem *gsys, u8 ballCount) {
    u32 count;
    VecFx32 playerPosition;
    FieldPropAreaBounds bounds;
    Field *field;
    u16 heapId;
    FieldG3DMapper *mapper;
    FieldChunkPropHolder **props;

    field = GSYS_GetField(gsys);
    heapId = Field_GetHeapID(field);
    mapper = Field_GetG3DMapper(field);
    work->heapId = heapId;
    work->ballCount = ballCount;
    work->field = field;
    work->animationCount = 0;
    work->propSystem = FieldG3DMapper_GetBMSystem(mapper);
    work->centerProp = NULL;
    if (work->ballCount > 6) {
        work->ballCount = 6;
    }

    FieldPlayer_GetWPosition(Field_GetPlayer(work->field), &playerPosition);
    bounds.minZ = playerPosition.z - (5 << 16);
    bounds.maxZ = playerPosition.z + (5 << 16);
    bounds.minX = playerPosition.x - (5 << 16);
    bounds.maxX = playerPosition.x + (5 << 16);
    props = FieldPropSystem_FindPropsInArea(work->propSystem, &bounds, 3, &count);
    if (props != NULL) {
        work->centerProp = props[0];
        FieldChunkPropHolder_GetPositionAbs(props[0], &work->basePosition);
    }
    GFL_HeapFree(props);
}

void EventPokemonCenHeal_End(EventPokeCenHealData *work) {
    s32 i;

    for (i = 0; i < work->ballCount; i++) {
        FieldPropHandle_Free(work->ballHandles[i]);
    }
}

void EventPokemonCenHeal_ChangeState(EventPokeCenHealData *work, u32 *state, u32 newState) {
    *state = newState;
    work->frameCounter = 0;
}

void EventPokemonCenHeal_SpawnMonsBall(EventPokeCenHealData *work) {
    SRTMatrix transform;
    u8 index;

    index = work->animationCount;
    if (work->ballCount > index) {
        VEC_Set(&transform.scale, FX32_ONE, FX32_ONE, FX32_ONE);
        MAT3_RotationEulerZYX(0, 0, 0, &transform.rotation);
        VEC_Add(&work->basePosition, &POKECEN_HEAL_MONSBALL_POSITIONS[index], &transform.translation);
        work->ballHandles[index] = FieldPropSystem_CreateHandleNew(work->propSystem, 0x62, &transform);
        work->animationCount++;
        GFL_SoundSEPlay(0x568);
    }
}

void EventPokemonCenHeal_StartAnimations(EventPokeCenHealData *work) {
    s32 i;

    for (i = 0; i < work->animationCount; i++) {
        FieldPropHandle_CallAnimCommand(work->ballHandles[i], 0, 0);
    }
    if (work->centerProp != NULL) {
        FieldChunkPropHolder_CallAnimCommand(work->propSystem, work->centerProp, 0, 0);
    }
}

void EventPokemonCenHeal_PauseAnimation(EventPokeCenHealData *work) {
    s32 i;

    for (i = 0; i < work->animationCount; i++) {
        FieldPropHandle_CallAnimCommand(work->ballHandles[i], 0, 3);
    }
}

BOOL EventPokemonCenHeal_IsAnimationDone(EventPokeCenHealData *work) {
    s32 i;

    for (i = 0; i < work->animationCount; i++) {
        if (FieldPropHandle_IsAnimIdle(work->ballHandles[i], 0) != TRUE) {
            return FALSE;
        }
    }
    return TRUE;
}
