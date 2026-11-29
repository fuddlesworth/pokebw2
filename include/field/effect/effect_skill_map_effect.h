#ifndef POKEBW2_FIELD_EFFECT_EFFECT_SKILL_MAP_EFFECT_H
#define POKEBW2_FIELD_EFFECT_EFFECT_SKILL_MAP_EFFECT_H

// Overlay 36's fieldskill_mapeff.c: the map effects of the field moves, Flash's darkness

#include "types.h"
#include "field/weather/weather_flash.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

FieldSkillMapEffect *Field_GetSkillMapEffect(Field *field);
FieldFlash *FieldSkillMapEffect_GetFlash(FieldSkillMapEffect *effect);
FieldSkillMapEffect *FieldSkillMapEffect_Create(u32 flashPerms, HeapID heapId);
void FieldSkillMapEffect_Free(FieldSkillMapEffect *effect);
void FieldSkillMapEffect_Update(FieldSkillMapEffect *effect);
void FieldSkillMapEffect_Draw(FieldSkillMapEffect *effect);

#endif // POKEBW2_FIELD_EFFECT_EFFECT_SKILL_MAP_EFFECT_H
