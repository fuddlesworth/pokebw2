#include "types.h"
#include "field/effect/effect_encounter_effect.h"
#include "field/encounter/encounter_event_encounter_cutin.h"
#include "field/map/map.h"
#include "gfl/graphics/graphics_fade.h"
#include "system/game/game_event.h"
#include "system/game/game_system.h"

// The steps of the event: the screens flash white, then the cut-in plays
enum {
    STEP_START_FLASH,
    STEP_WAIT_FADE_OUT,
    STEP_WAIT_FADE_IN,
    STEP_END,
};

// The steps of the fallback event, when there is no cut-in to play
enum {
    FALLBACK_STEP_START_FADE,
    FALLBACK_STEP_WAIT_FADE,
};

// How many times the screens flash
#define FLASH_COUNT 2

struct EncounterCutinWork {
    s32 flashes;
    u32 selection;
    u32 param;
};

// The create functions of the encounter effects that show a cut-in, by the cut-in they show
GameEvent *EventEncounterEffectCutin_Create01(GameSystem *gsys, Field *field, u32 param) {
    return EventEncounterEffectCutin_Create(gsys, field, 1, param);
}

GameEvent *EventEncounterEffectCutin_Create02(GameSystem *gsys, Field *field, u32 param) {
    return EventEncounterEffectCutin_Create(gsys, field, 2, param);
}

GameEvent *EventEncounterEffectCutin_Create03(GameSystem *gsys, Field *field, u32 param) {
    return EventEncounterEffectCutin_Create(gsys, field, 3, param);
}

GameEvent *EventEncounterEffectCutin_Create04(GameSystem *gsys, Field *field, u32 param) {
    return EventEncounterEffectCutin_Create(gsys, field, 4, param);
}

GameEvent *EventEncounterEffectCutin_Create05(GameSystem *gsys, Field *field, u32 param) {
    return EventEncounterEffectCutin_Create(gsys, field, 5, param);
}

GameEvent *EventEncounterEffectCutin_Create06(GameSystem *gsys, Field *field, u32 param) {
    return EventEncounterEffectCutin_Create(gsys, field, 6, param);
}

GameEvent *EventEncounterEffectCutin_Create07(GameSystem *gsys, Field *field, u32 param) {
    return EventEncounterEffectCutin_Create(gsys, field, 7, param);
}

GameEvent *EventEncounterEffectCutin_Create08(GameSystem *gsys, Field *field, u32 param) {
    return EventEncounterEffectCutin_Create(gsys, field, 8, param);
}

GameEvent *EventEncounterEffectCutin_Create09(GameSystem *gsys, Field *field, u32 param) {
    return EventEncounterEffectCutin_Create(gsys, field, 9, param);
}

GameEvent *EventEncounterEffectCutin_Create10(GameSystem *gsys, Field *field, u32 param) {
    return EventEncounterEffectCutin_Create(gsys, field, 10, param);
}

GameEvent *EventEncounterEffectCutin_Create11(GameSystem *gsys, Field *field, u32 param) {
    return EventEncounterEffectCutin_Create(gsys, field, 11, param);
}

GameEvent *EventEncounterEffectCutin_Create12(GameSystem *gsys, Field *field, u32 param) {
    return EventEncounterEffectCutin_Create(gsys, field, 12, param);
}

GameEvent *EventEncounterEffectCutin_Create00(GameSystem *gsys, Field *field, u32 param) {
    return EventEncounterEffectCutin_Create(gsys, field, 0, param);
}

GameEvent *EventEncounterEffectCutin_Create15(GameSystem *gsys, Field *field, u32 param) {
    return EventEncounterEffectCutin_Create(gsys, field, 15, param);
}

GameEvent *EventEncounterEffectCutin_Create14(GameSystem *gsys, Field *field, u32 param) {
    return EventEncounterEffectCutin_Create(gsys, field, 14, param);
}

GameEvent *EventEncounterEffectCutin_Create16(GameSystem *gsys, Field *field, u32 param) {
    return EventEncounterEffectCutin_Create(gsys, field, 16, param);
}

GameEvent *EventEncounterEffectCutin_Create13(GameSystem *gsys, Field *field, u32 param) {
    return EventEncounterEffectCutin_Create(gsys, field, 13, param);
}

GameEvent *EventEncounterEffectCutin_Create17(GameSystem *gsys, Field *field, u32 param) {
    return EventEncounterEffectCutin_Create(gsys, field, 17, param);
}

GameEvent *EventEncounterEffectCutin_Create18(GameSystem *gsys, Field *field, u32 param) {
    return EventEncounterEffectCutin_Create(gsys, field, 18, param);
}

GameEvent *EventEncounterEffectCutin_Create19(GameSystem *gsys, Field *field, u32 param) {
    return EventEncounterEffectCutin_Create(gsys, field, 19, param);
}

GameEvent *EventEncounterEffectCutin_Create20(GameSystem *gsys, Field *field, u32 param) {
    return EventEncounterEffectCutin_Create(gsys, field, 20, param);
}

GameEvent *EventEncounterEffectCutin_Create21(GameSystem *gsys, Field *field, u32 param) {
    return EventEncounterEffectCutin_Create(gsys, field, 21, param);
}

GameEvent *EventEncounterEffectCutin_Create22(GameSystem *gsys, Field *field, u32 param) {
    return EventEncounterEffectCutin_Create(gsys, field, 22, param);
}

GameEvent *EventEncounterEffectCutin_Create23(GameSystem *gsys, Field *field, u32 param) {
    return EventEncounterEffectCutin_Create(gsys, field, 23, param);
}

GameEvent *EventEncounterEffectCutin_Create24(GameSystem *gsys, Field *field, u32 param) {
    return EventEncounterEffectCutin_Create(gsys, field, 24, param);
}

GameEvent *EventEncounterEffectCutin_Create25(GameSystem *gsys, Field *field, u32 param) {
    return EventEncounterEffectCutin_Create(gsys, field, 25, param);
}

GameEvent *EventEncounterEffectCutin_Create26(GameSystem *gsys, Field *field, u32 param) {
    return EventEncounterEffectCutin_Create(gsys, field, 26, param);
}

GameEvent *EventEncounterEffectCutin_Create(GameSystem *gsys, Field *field, u32 selection, u32 param) {
    EncounterCutinWork *work;

    work =
        EncounterEffect_AllocWorkArea(Field_GetEncounterEffect(GSYS_GetField(gsys)), sizeof(EncounterCutinWork), 0x50);
    work->flashes = 0;
    work->selection = selection;
    work->param = param;
    return GameEvent_Create(gsys, NULL, EventEncounterEffectCutin_Callback, 0);
}

GameEventReturnCode EventEncounterEffectCutin_Callback(GameEvent *event, u32 *state, void *data) {
    GameSystem *gsys;
    Field *field;
    EncounterCutinWork *work;
    GameEvent *next;

    gsys = GameEvent_GetGameSystem(event);
    field = GSYS_GetField(gsys);
    work = EncounterEffect_GetWorkArea(Field_GetEncounterEffect(field));

    switch (*state) {
    case STEP_START_FLASH:
        GFL_FadeSet(FADE_ENGINE_A_WHITE, 0, 0x10, 0);
        (*state)++;
        // Fall through to check the fade in the same frame.
    case STEP_WAIT_FADE_OUT:
        if (!GFL_FadeIsRunning()) {
            GFL_FadeSet(FADE_ENGINE_A_WHITE, 0x10, 0, 0);
            (*state)++;
        }
        break;
    case STEP_WAIT_FADE_IN:
        if (!GFL_FadeIsRunning()) {
            work->flashes++;
            if (work->flashes < FLASH_COUNT) {
                GFL_FadeSet(FADE_ENGINE_A_WHITE, 0, 0x10, 0);
                *state = STEP_WAIT_FADE_OUT;
            } else {
                next = EventFieldEffect_CreateBattleCutin(gsys, Field_Get3DCi(field), work->selection, work->param);
                if (next != NULL) {
                    GameEvent_ChainNext(event, next);
                } else {
                    next = GameEvent_Create(gsys, event, EventEncounterEffectCutinFallback_Callback, 0);
                    GameEvent_ChainNext(event, next);
                }
                (*state)++;
            }
        }
        break;
    case STEP_END:
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

GameEventReturnCode EventEncounterEffectCutinFallback_Callback(GameEvent *event, u32 *state, void *data) {
    GSYS_GetField(GameEvent_GetGameSystem(event));
    switch (*state) {
    case FALLBACK_STEP_START_FADE:
        GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 0, 0x10, 3);
        (*state)++;
        break;
    case FALLBACK_STEP_WAIT_FADE:
        if (!GFL_FadeIsRunning()) {
            return GAMEEVENT_DONE;
        }
        break;
    }
    return GAMEEVENT_CONTINUE;
}
