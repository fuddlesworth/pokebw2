// The ROM names this file btl_field.c.
#include "types.h"
#include "battle/battle_field.h"
#include "battle/battle_main.h"
#include "battle/battle_pokemon_param.h"
#include "battle/handler/handler_field_handlers.h"
#include "gfl/heap/heap.h"

// Overlay 167's btl_field.c (named by its string): the weather and the effects of the whole field, such as Trick
// Room and Gravity. The battle server's flow uses the static copy here; the main module allocates another for the
// clients. Function names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0) where it has them.

#define FIELD_EFFECT_COUNT 8
// Effect 3 is Imprison, whose user is the first of its depending Pokemon
#define FIELD_EFFECT_IMPRISON 3
#define FIELD_DEPEND_POKEMON_MAX 6
#define WEATHER_TURNS_PERMANENT 0xff

struct BattleField {
    u32 weather;
    u32 weatherTurns;
    // The effect's event handlers, from overlay 169
    BattleEventItem *events[FIELD_EFFECT_COUNT];
    BattleCondition conditions[FIELD_EFFECT_COUNT];
    u32 turnCounts[FIELD_EFFECT_COUNT];
    // The Pokemon the effect lasts for
    u32 dependPokes[FIELD_EFFECT_COUNT][FIELD_DEPEND_POKEMON_MAX];
    u32 dependPokemonCounts[FIELD_EFFECT_COUNT];
    u32 active[FIELD_EFFECT_COUNT];
};

static void clearEffect(BattleField *field, u32 effect);
static void initField(BattleField *field, u32 weather);
static u32 getWeatherTurns(BattleField *field);
static u8 decWeatherTurns(BattleField *field);

static BattleField sField;

static void clearEffect(BattleField *field, u32 effect) {
    u32 i;

    field->events[effect] = NULL;
    field->conditions[effect] = ZeroConditionTurns();
    field->turnCounts[effect] = 0;
    field->dependPokemonCounts[effect] = 0;
    field->active[effect] = 0;
    for (i = 0; i < FIELD_DEPEND_POKEMON_MAX; i++) {
        field->dependPokes[effect][i] = BATTLE_MONID_NONE;
    }
}

void FieldStatusInit(u32 weather) {
    initField(&sField, weather);
}

// Function name from swan.
u8 GetFieldWeather(void) {
    return BattleField_GetWeather(&sField);
}

u32 FieldStatusGetWeatherTurns(void) {
    return getWeatherTurns(&sField);
}

// Function name from swan.
void FieldStatusSetWeather(u8 weather, u8 duration) {
    BattleField_SetWeather(&sField, weather, duration);
}

u8 FieldStatusDecWeatherTurns(void) {
    return decWeatherTurns(&sField);
}

// Function name from swan.
BOOL FieldStatusAddEffect(u32 effect, BattleCondition value) {
    return FieldStatusaddEffectCore(&sField, effect, value, TRUE);
}

// Function name from swan.
BOOL FieldStatusRemoveEffect(u32 effect) {
    return BattleField_RemoveEffect(&sField, effect);
}

// Function name from swan.
BOOL FieldStatusAddDependPokemon(u32 effect, u8 monId) {
    return BattleField_AddDependPokemon(&sField, effect, monId);
}

void FieldStatusRemoveDependPokemon(u8 monId) {
    BattleField_RemoveDependPokemon(&sField, monId);
}

BOOL FieldStatusCheckImprison(BattlePokemonCon *pokemonCon, BattleMon *mon, u16 move) {
    return CheckImprison(&sField, pokemonCon, mon, move);
}

void FieldStatusTurnCheck(void (*callback)(u32 effect, BattleServerFlow *flow), BattleServerFlow *flow) {
    BattleField_TurnCheck(&sField, callback, flow);
}

// Function name from swan.
u32 IsFieldEffectActive(u32 fieldEffect) {
    return CheckFieldEffect(&sField, fieldEffect);
}

BattleField *BattleField_Create(HeapID heapId) {
    BattleField *field = GFL_HeapAllocate(heapId, sizeof(BattleField), TRUE, "btl_field.c", 0x10c);

    initField(field, 0);
    return field;
}

void BattleField_Delete(BattleField *field) {
    GFL_HeapFree(field);
}

static void initField(BattleField *field, u32 weather) {
    u32 i;

    for (i = 0; i < FIELD_EFFECT_COUNT; i++) {
        clearEffect(field, i);
    }
    field->weather = weather;
    field->weatherTurns = WEATHER_TURNS_PERMANENT;
}

u8 BattleField_GetWeather(BattleField *field) {
    return field->weather;
}

static u32 getWeatherTurns(BattleField *field) {
    if (field->weather != 0) {
        return field->weatherTurns;
    }
    return 0;
}

void BattleField_SetWeather(BattleField *field, u8 weather, u16 turns) {
    field->weather = weather;
    field->weatherTurns = turns;
}

void BattleField_ClearWeather(BattleField *field) {
    field->weather = 0;
    field->weatherTurns = 0;
}

// Counts down a weather that lasts some turns, and returns the weather that ended, or 0
static u8 decWeatherTurns(BattleField *field) {
    if (field->weather != 0 && field->weatherTurns != WEATHER_TURNS_PERMANENT) {
        if (--field->weatherTurns == 0) {
            u8 weather = field->weather;

            field->weather = 0;
            return weather;
        }
    }
    return 0;
}

// Function name from swan.
BOOL FieldStatusaddEffectCore(BattleField *field, unsigned int effect, BattleCondition value, BOOL addEvent) {
    u32 i;
    u8 monId;

    if (field->active[effect] == 0) {
        if (addEvent) {
            field->events[effect] = FieldEffectEventAdd(effect, 0);
            if (field->events[effect] == NULL) {
                return FALSE;
            }
        }
        field->active[effect] = 1;
        field->conditions[effect] = value;
        field->turnCounts[effect] = 0;
        field->dependPokemonCounts[effect] = 0;
        for (i = 0; i < FIELD_DEPEND_POKEMON_MAX; i++) {
            field->dependPokes[effect][i] = BATTLE_MONID_NONE;
        }
        monId = Condition_GetMonID(value);
        if (monId != BATTLE_MONID_NONE) {
            BattleField_AddDependPokemon(field, effect, monId);
        }
        return TRUE;
    }
    return FALSE;
}

BOOL BattleField_RemoveEffect(BattleField *field, u32 effect) {
    if (CheckFieldEffect(field, effect)) {
        if (field->events[effect] != NULL) {
            FieldEffectEventRemove(field->events[effect]);
            field->events[effect] = NULL;
        }
        clearEffect(field, effect);
        return TRUE;
    }
    return FALSE;
}

BOOL BattleField_AddDependPokemon(BattleField *field, u32 effect, u8 monId) {
    u32 count;
    u32 i;

    if (CheckFieldEffect(field, effect)) {
        count = field->dependPokemonCounts[effect];
        if (count < FIELD_DEPEND_POKEMON_MAX) {
            for (i = 0; i < count; i++) {
                if (field->dependPokes[effect][i] == monId) {
                    return FALSE;
                }
            }
            field->dependPokes[effect][count] = monId;
            field->dependPokemonCounts[effect] = count + 1;
            return TRUE;
        }
    }
    return FALSE;
}

// Removes a Pokemon from every effect that depends on it, ending the effects that no other Pokemon keeps up
void BattleField_RemoveDependPokemon(BattleField *field, u8 monId) {
    u32 effect;
    u32 i;
    BOOL found;

    for (effect = 0; effect < FIELD_EFFECT_COUNT; effect++) {
        if (CheckFieldEffect(field, effect) && field->dependPokemonCounts[effect] != 0) {
            found = FALSE;
            for (i = 0; i < field->dependPokemonCounts[effect]; i++) {
                if (field->dependPokes[effect][i] == monId) {
                    found = TRUE;
                    break;
                }
            }
            if (found) {
                for (; i < FIELD_DEPEND_POKEMON_MAX - 1; i++) {
                    field->dependPokes[effect][i] = field->dependPokes[effect][i + 1];
                }
                field->dependPokes[effect][i] = BATTLE_MONID_NONE;
                if (--field->dependPokemonCounts[effect] == 0) {
                    if (field->events[effect] != NULL) {
                        FieldEffectEventRemove(field->events[effect]);
                        field->events[effect] = NULL;
                    }
                    clearEffect(field, effect);
                } else if (monId == Condition_GetMonID(field->conditions[effect])) {
                    Condition_SetMonID(&field->conditions[effect], (u8)field->dependPokes[effect][0]);
                }
            }
        }
    }
}

// Function name from swan.
BOOL CheckImprison(BattleField *field, BattlePokemonCon *pokemonCon, BattleMon *mon, u16 move) {
    u8 attackerId = GetMonID(mon);
    u8 monId;
    u32 count = field->dependPokemonCounts[FIELD_EFFECT_IMPRISON];
    u32 i;

    for (i = 0; i < count; i++) {
        monId = field->dependPokes[FIELD_EFFECT_IMPRISON][i];
        if (!IsAllyMonID(attackerId, monId) && MoveIsUsable(GetPokemonParamConst(pokemonCon, monId), move)) {
            return TRUE;
        }
    }
    return FALSE;
}

// Counts the turns of the timed effects, ending those whose turns ran out
void BattleField_TurnCheck(BattleField *field, void (*callback)(u32 effect, BattleServerFlow *flow),
                           BattleServerFlow *flow) {
    u32 effect;
    u8 turns;

    for (effect = 1; effect < FIELD_EFFECT_COUNT; effect++) {
        if (CheckFieldEffect(field, effect)) {
            turns = Condition_GetTurns(field->conditions[effect]);
            if (turns != 0 && ++field->turnCounts[effect] >= turns) {
                if (field->events[effect] != NULL) {
                    FieldEffectEventRemove(field->events[effect]);
                    field->events[effect] = NULL;
                }
                clearEffect(field, effect);
                if (callback != NULL) {
                    callback(effect, flow);
                }
            }
        }
    }
}

// Function name from swan.
BOOL CheckFieldEffect(BattleField *field, u32 effect) {
    return field->active[effect];
}
