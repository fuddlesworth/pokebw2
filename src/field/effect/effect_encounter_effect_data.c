// The table of overlay 36's encounter effects, which EncounterEffect_StartEvent (enceff.c) reads. The file name is a
// guess. The ROM has the table ahead of enceff.c's own two tables, and no layout of one file gives that: a table of 64
// bytes or more gets a section of its own after the shared one, whether static or global, declared before or after
// them. It is no end of comm_entry_menu.c, which nothing of this table uses, so it is a file of its own. Table name
// from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)
#include "types.h"
#include "field/effect/effect_encounter_effect.h"
#include "field/encounter/encounter_effect_model.h"
#include "field/encounter/encounter_effect_ripple.h"
#include "field/encounter/encounter_effect_spread.h"
#include "field/encounter/encounter_event_encounter_cutin.h"

const EncounterEffectInfo ENCOUNTER_EFFECT_CONTROLLERS[ENCOUNTER_EFFECT_COUNT] = {
    /* 0 */ { (EncounterEffectCreateFunction)EncounterEffectModel_CreateModel7, EncounterEffectModel_Render, 149, 1,
              0x13010 },
    /* 1 */
    { (EncounterEffectCreateFunction)EncounterEffectModel_CreateModel9, EncounterEffectModel_Render, 149, 1, 0x131a4 },
    /* 2 */
    { (EncounterEffectCreateFunction)EncounterEffectRipple_CreateWhite, EncounterEffectRipple_ClearAndDraw, 151, 1,
      0x0 },
    /* 3 */ { EventEncounterEffectCutin_Create25, NULL, 146, 0, 0x1e04 },
    /* 4 */ { EventEncounterEffectCutin_Create26, NULL, 146, 1, 0x14bc8 },
    /* 5 */
    { (EncounterEffectCreateFunction)EncounterEffectModel_CreateModel5, EncounterEffectModel_Render, 149, 1, 0x12fbc },
    /* 6 */
    { (EncounterEffectCreateFunction)EncounterEffectModel_CreateModel3, EncounterEffectModel_Render, 149, 1, 0x13b20 },
    /* 7 */
    { (EncounterEffectCreateFunction)EncounterEffectCells_Create, EncounterEffectGrid_ClearAndDraw, 152, 0, 0x0 },
    /* 8 */
    { (EncounterEffectCreateFunction)EncounterEffectSpread_Create, EncounterEffectGrid_ClearAndDraw, 154, 1, 0x0 },
    /* 9 */
    { (EncounterEffectCreateFunction)EncounterEffectColumns_Create, EncounterEffectGrid_ClearAndDraw, 153, 1, 0x0 },
    /* 10 */ { EventEncounterEffectCutin_Create00, NULL, 146, 0, 0xe570 },
    /* 11 */ { EventEncounterEffectCutin_Create01, NULL, 146, 0, 0xe570 },
    /* 12 */ { EventEncounterEffectCutin_Create02, NULL, 146, 0, 0xe570 },
    /* 13 */ { EventEncounterEffectCutin_Create03, NULL, 146, 0, 0xe570 },
    /* 14 */ { EventEncounterEffectCutin_Create04, NULL, 146, 0, 0xe570 },
    /* 15 */ { EventEncounterEffectCutin_Create05, NULL, 146, 0, 0xe570 },
    /* 16 */ { EventEncounterEffectCutin_Create06, NULL, 146, 0, 0xe570 },
    /* 17 */ { EventEncounterEffectCutin_Create07, NULL, 146, 0, 0xe570 },
    /* 18 */ { EventEncounterEffectCutin_Create08, NULL, 146, 0, 0xe570 },
    /* 19 */ { EventEncounterEffectCutin_Create09, NULL, 146, 0, 0x12a68 },
    /* 20 */ { EventEncounterEffectCutin_Create10, NULL, 146, 0, 0x12a68 },
    /* 21 */ { EventEncounterEffectCutin_Create11, NULL, 146, 0, 0x12a68 },
    /* 22 */ { EventEncounterEffectCutin_Create12, NULL, 146, 0, 0x12a68 },
    /* 23 */ { EventEncounterEffectCutin_Create13, NULL, 146, 0, 0x12a68 },
    /* 24 */ { EventEncounterEffectCutin_Create15, NULL, 146, 0, 0xe570 },
    /* 25 */ { EventEncounterEffectCutin_Create14, NULL, 146, 0, 0xe570 },
    /* 26 */ { EventEncounterEffectCutin_Create16, NULL, 146, 0, 0xcf20 },
    /* 27 */ { EventEncounterEffectCutin_Create17, NULL, 146, 0, 0xd530 },
    /* 28 */ { EventEncounterEffectCutin_Create18, NULL, 146, 0, 0xcf20 },
    /* 29 */ { EventEncounterEffectCutin_Create19, NULL, 146, 0, 0xcf20 },
    /* 30 */ { EventEncounterEffectCutin_Create20, NULL, 146, 0, 0xe570 },
    /* 31 */ { EventEncounterEffectCutin_Create21, NULL, 146, 0, 0xe570 },
    /* 32 */
    { (EncounterEffectCreateFunction)EncounterEffectModel_CreateModel1, EncounterEffectModel_Render, 149, 1, 0x132e8 },
    /* 33 */ { EventEncounterEffectCutin_Create22, NULL, 146, 1, 0x80e0 },
    /* 34 */ { EventEncounterEffectCutin_Create23, NULL, 146, 1, 0x619c },
    /* 35 */ { EventEncounterEffectCutin_Create24, NULL, 146, 1, 0xac88 },
    /* 36 */
    { (EncounterEffectCreateFunction)EncounterEffectModel_CreateZoroark, EncounterEffectModel_Render, 149, 1, 0x12dc0 },
    /* 37 */
    { (EncounterEffectCreateFunction)EncounterEffectRipple_CreateBlack, EncounterEffectRipple_ClearAndDraw, 151, 0,
      0x0 },
};
