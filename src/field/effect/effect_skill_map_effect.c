// The ROM names this file fieldskill_mapeff.c.
// The map effects of the field moves, of which there is only Flash's darkness. The name is the ROM's string
#include "types.h"
#include "field/effect/effect_skill_map_effect.h"
#include "field/weather/weather_flash.h"
#include "gfl/heap/heap.h"

struct FieldSkillMapEffect {
    FieldFlash *flash;
};

void FieldSkillMapEffect_SetupFlash(FieldSkillMapEffect *effect, u32 flashPerms, HeapID heapId);
void FieldSkillMapEffect_FreeFlash(FieldSkillMapEffect *effect);
void FieldSkillMapEffect_UpdateCore(FieldSkillMapEffect *effect);
void FieldSkillMapEffect_DrawCore(FieldSkillMapEffect *effect);

FieldSkillMapEffect *FieldSkillMapEffect_Create(u32 flashPerms, HeapID heapId) {
    FieldSkillMapEffect *effect =
        GFL_HeapAllocate(heapId, sizeof(FieldSkillMapEffect), TRUE, "fieldskill_mapeff.c", 73);

    FieldSkillMapEffect_SetupFlash(effect, flashPerms, heapId);
    return effect;
}

void FieldSkillMapEffect_Free(FieldSkillMapEffect *effect) {
    FieldSkillMapEffect_FreeFlash(effect);
    GFL_HeapFree(effect);
}

void FieldSkillMapEffect_Update(FieldSkillMapEffect *effect) {
    FieldSkillMapEffect_UpdateCore(effect);
}

void FieldSkillMapEffect_Draw(FieldSkillMapEffect *effect) {
    FieldSkillMapEffect_DrawCore(effect);
}

FieldFlash *FieldSkillMapEffect_GetFlash(FieldSkillMapEffect *effect) {
    return effect->flash;
}

void FieldSkillMapEffect_SetupFlash(FieldSkillMapEffect *effect, u32 flashPerms, HeapID heapId) {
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

void FieldSkillMapEffect_FreeFlash(FieldSkillMapEffect *effect) {
    FieldFlash_Free(effect->flash);
    effect->flash = NULL;
}

void FieldSkillMapEffect_UpdateCore(FieldSkillMapEffect *effect) {
    FieldFlash_Update(effect->flash);
}

void FieldSkillMapEffect_DrawCore(FieldSkillMapEffect *effect) {
    FieldFlash_Draw(effect->flash);
}
