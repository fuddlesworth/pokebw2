// The ROM names this file fieldskill_mapeff.c.
// The map effects of the field moves, of which there is only Flash's darkness. The name is the ROM's string
#include "types.h"
#include "field/effect/effect_skill_map_effect.h"
#include "field/weather/weather_flash.h"
#include "gfl/heap/heap.h"

struct FieldSkillMapEff {
    FieldFlash *flash;
};

void FieldSkillMapEffect_SetupFlash(FieldSkillMapEff *effect, u32 flashPerms, HeapID heapId);
void FieldSkillMapEffect_FreeFlash(FieldSkillMapEff *effect);
void FieldSkillMapEffect_UpdateCore(FieldSkillMapEff *effect);
void FieldSkillMapEffect_DrawCore(FieldSkillMapEff *effect);

FieldSkillMapEff *FieldSkillMapEffect_Create(u32 flashPerms, HeapID heapId) {
    FieldSkillMapEff *effect = GFL_HeapAllocate(heapId, sizeof(FieldSkillMapEff), TRUE, "fieldskill_mapeff.c", 73);

    FieldSkillMapEffect_SetupFlash(effect, flashPerms, heapId);
    return effect;
}

void FieldSkillMapEffect_Free(FieldSkillMapEff *effect) {
    FieldSkillMapEffect_FreeFlash(effect);
    GFL_HeapFree(effect);
}

void FieldSkillMapEffect_Update(FieldSkillMapEff *effect) {
    FieldSkillMapEffect_UpdateCore(effect);
}

void FieldSkillMapEffect_Draw(FieldSkillMapEff *effect) {
    FieldSkillMapEffect_DrawCore(effect);
}

FieldFlash *FieldSkillMapEffect_GetFlash(FieldSkillMapEff *effect) {
    return effect->flash;
}

void FieldSkillMapEffect_SetupFlash(FieldSkillMapEff *effect, u32 flashPerms, HeapID heapId) {
    if (flashPerms & 3) {
        effect->flash = FieldFlash_Create(heapId);
        if (flashPerms & 2) {
            FieldFlash_RequestState(effect->flash, FIELD_FLASH_REQUEST_LIT);
        } else {
            FieldFlash_RequestState(effect->flash, FIELD_FLASH_REQUEST_DARK);
        }
    } else {
        effect->flash = NULL;
    }
}

void FieldSkillMapEffect_FreeFlash(FieldSkillMapEff *effect) {
    FieldFlash_Free(effect->flash);
    effect->flash = NULL;
}

void FieldSkillMapEffect_UpdateCore(FieldSkillMapEff *effect) {
    FieldFlash_Update(effect->flash);
}

void FieldSkillMapEffect_DrawCore(FieldSkillMapEff *effect) {
    FieldFlash_Draw(effect->flash);
}
