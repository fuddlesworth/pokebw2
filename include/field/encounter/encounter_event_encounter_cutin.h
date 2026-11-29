#ifndef POKEBW2_FIELD_ENCOUNTER_ENCOUNTER_EVENT_ENCOUNTER_CUTIN_H
#define POKEBW2_FIELD_ENCOUNTER_ENCOUNTER_EVENT_ENCOUNTER_CUTIN_H

// Event function names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0).

#include "types.h"
#include "struct_decls.h"
#include "system/game/game_event.h"

GameEvent *EventFieldEffect_CreateBattleCutin(GameSystem *gsys, Field3DCutin *ci, u32 selection, u32 param);

// The encounter effects' create functions, called with the field
GameEvent *EventEncounterEffectCutin_Create01(GameSystem *gsys, Field *field, u32 param);
GameEvent *EventEncounterEffectCutin_Create02(GameSystem *gsys, Field *field, u32 param);
GameEvent *EventEncounterEffectCutin_Create03(GameSystem *gsys, Field *field, u32 param);
GameEvent *EventEncounterEffectCutin_Create04(GameSystem *gsys, Field *field, u32 param);
GameEvent *EventEncounterEffectCutin_Create05(GameSystem *gsys, Field *field, u32 param);
GameEvent *EventEncounterEffectCutin_Create06(GameSystem *gsys, Field *field, u32 param);
GameEvent *EventEncounterEffectCutin_Create07(GameSystem *gsys, Field *field, u32 param);
GameEvent *EventEncounterEffectCutin_Create08(GameSystem *gsys, Field *field, u32 param);
GameEvent *EventEncounterEffectCutin_Create09(GameSystem *gsys, Field *field, u32 param);
GameEvent *EventEncounterEffectCutin_Create10(GameSystem *gsys, Field *field, u32 param);
GameEvent *EventEncounterEffectCutin_Create11(GameSystem *gsys, Field *field, u32 param);
GameEvent *EventEncounterEffectCutin_Create12(GameSystem *gsys, Field *field, u32 param);
GameEvent *EventEncounterEffectCutin_Create00(GameSystem *gsys, Field *field, u32 param);
GameEvent *EventEncounterEffectCutin_Create15(GameSystem *gsys, Field *field, u32 param);
GameEvent *EventEncounterEffectCutin_Create14(GameSystem *gsys, Field *field, u32 param);
GameEvent *EventEncounterEffectCutin_Create16(GameSystem *gsys, Field *field, u32 param);
GameEvent *EventEncounterEffectCutin_Create13(GameSystem *gsys, Field *field, u32 param);
GameEvent *EventEncounterEffectCutin_Create17(GameSystem *gsys, Field *field, u32 param);
GameEvent *EventEncounterEffectCutin_Create18(GameSystem *gsys, Field *field, u32 param);
GameEvent *EventEncounterEffectCutin_Create19(GameSystem *gsys, Field *field, u32 param);
GameEvent *EventEncounterEffectCutin_Create20(GameSystem *gsys, Field *field, u32 param);
GameEvent *EventEncounterEffectCutin_Create21(GameSystem *gsys, Field *field, u32 param);
GameEvent *EventEncounterEffectCutin_Create22(GameSystem *gsys, Field *field, u32 param);
GameEvent *EventEncounterEffectCutin_Create23(GameSystem *gsys, Field *field, u32 param);
GameEvent *EventEncounterEffectCutin_Create24(GameSystem *gsys, Field *field, u32 param);
GameEvent *EventEncounterEffectCutin_Create25(GameSystem *gsys, Field *field, u32 param);
GameEvent *EventEncounterEffectCutin_Create26(GameSystem *gsys, Field *field, u32 param);
GameEvent *EventEncounterEffectCutin_Create(GameSystem *gsys, Field *field, u32 selection, u32 param);
GameEventReturnCode EventEncounterEffectCutin_Callback(GameEvent *event, u32 *state, void *data);
GameEventReturnCode EventEncounterEffectCutinFallback_Callback(GameEvent *event, u32 *state, void *data);

#endif // POKEBW2_FIELD_ENCOUNTER_ENCOUNTER_EVENT_ENCOUNTER_CUTIN_H
