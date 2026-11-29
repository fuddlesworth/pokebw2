// The ROM names this file btlv_field.c.
// The battle view's field: the ground and weather model around the stage, with its animations and palette fade. The
// name is the ROM's string, from GFL_HeapAllocate's asserts. BattleViewField_Create is swan's name; the others are ours

#include "battle/view/view_field.h"
#include "types.h"
#include "battle/view/view_stage.h"
#include "constants/arc.h"
#include "constants/battle.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "move_effect/move_effect_battle_view_effect.h"
#include "nitro/fx.h"
#include "nnsys/g3d.h"

#define BATTLE_VIEW_FIELD_RESOURCE_NONE 0xffff

// A field's resources in file 1 of archive 0x97: the model, then three animations, each by variant, the season or a
// special form; BATTLE_VIEW_FIELD_RESOURCE_NONE for none
typedef u16 BattleViewFieldResourceIds[4][8];

// How an animation runs; the field's are all FIELD_ANIM_LOOP
enum {
    FIELD_ANIM_LOOP,  // every frame, at normal speed
    FIELD_ANIM_STEPS, // by speed while playing, for its frames
};

// An animation's playback, 0x10 bytes
typedef struct {
    u32 mode;    // 0x0  FIELD_ANM_*
    u32 playing; // 0x4
    fx32 speed;  // 0x8
    s32 frames;  // 0xc  FIELD_ANIM_STEPS: the steps left
} BattleViewFieldAnim;

// The field's work, 0x7c bytes
struct BattleViewField {
    G3DResource *res;                     // 0x00  the model and its textures
    s32 animCount;                        // 0x04
    BattleViewFieldAnim *animParams;      // 0x08
    G3DResource **animResource;           // 0x0c
    G3DAnimation **anms;                  // 0x10
    G3DModel *mdl;                        // 0x14
    G3DActor *actor;                      // 0x18
    SRTMatrix status;                     // 0x1c
    BattleViewTexPaletteFade paletteFade; // 0x58
    // 0x68
    u32 hidden : 1;
    u32 pauseAnim : 1; // skips one animation step
    u32 fieldId;       // 0x6c
    HeapID heapId;     // 0x70
    TCB *uploadTask;   // 0x74
    u16 fieldParam;    // 0x78  the field in the low byte, the variant in the high one
};

static void BattleViewField_FreeAnms(BattleViewField *field);
static void BattleViewField_UploadTexTask(TCB *tcb, void *data);
static void BattleViewField_FreeResources(BattleViewField *field);

// The variant of each value of a field parameter's high byte, as BattleViewField_Create makes it: 0 for none, the
// others 3 more
static const u8 FIELD_PARAM_VARIANTS[] = { 0, 4, 5, 6, 7 };

BattleViewField *BattleViewField_Create(BOOL unused, u8 fieldId, u8 variant, HeapID heapId, u32 studioMode,
                                        s32 fieldParam, BOOL alternateFieldVariant) {
    BattleViewField *field;
    BattleViewFieldResourceIds *table;
    u32 paletteSize;
    int i;
    int j;

    field = GFL_HeapAllocate(heapId, sizeof(BattleViewField), TRUE, "btlv_field.c", 0x76);
    table = GFL_ArcSystemReadHeapNew(ARCID_BATTLE_BG_DATA, 1, HEAPID_TAIL(heapId));

    // Pokéstar Studios' movies have their own fields; a playback's is fieldParam, or 0x15 when that is 0
    if (studioMode == BTL_STUDIO_MODE_FILM) {
        fieldId = 0x14;
    } else if (studioMode == BTL_STUDIO_MODE_PLAYBACK) {
        if (fieldParam == 0) {
            fieldId = 0x15;
            variant = 0;
        } else {
            fieldId = fieldParam;
            variant = fieldParam >> 8;
            if (variant != 0) {
                variant += 3;
            }
        }
        field->fieldParam = fieldId | (variant << 8);
    }
    if (alternateFieldVariant && fieldId == 0x2e) {
        variant = 4;
    }

    field->heapId = heapId;
    field->fieldId = fieldId;
    if (table[fieldId][0][variant] != BATTLE_VIEW_FIELD_RESOURCE_NONE) {
        field->res = GFL_G3DSystemReadArcSystemResource(ARCID_BTLV, table[fieldId][0][variant]);
    } else {
        field->res = GFL_G3DSystemReadArcSystemResource(ARCID_BTLV, table[fieldId][0][0]);
    }
    GFL_G3DResourceUploadTexData(field->res);

    field->animCount = 0;
    for (i = 1; i < 4; i++) {
        if (table[fieldId][i][variant] != BATTLE_VIEW_FIELD_RESOURCE_NONE) {
            field->animCount++;
        }
    }

    j = 0;
    field->mdl = GFL_G3DMdlCreate(field->res, 0, field->res);
    if (field->animCount != 0) {
        field->animResource =
            GFL_HeapAllocate(field->heapId, field->animCount * sizeof(G3DResource *), FALSE, "btlv_field.c", 0xc0);
        field->anms =
            GFL_HeapAllocate(field->heapId, field->animCount * sizeof(G3DAnimation *), FALSE, "btlv_field.c", 0xc1);
        field->animParams =
            GFL_HeapAllocate(field->heapId, field->animCount * sizeof(BattleViewFieldAnim), TRUE, "btlv_field.c", 0xc2);
        for (i = 1; i < 4; i++) {
            if (table[fieldId][i][variant] != BATTLE_VIEW_FIELD_RESOURCE_NONE) {
                field->animResource[j] = GFL_G3DSystemReadArcSystemResource(ARCID_BTLV, table[fieldId][i][variant]);
                field->anms[j] = GFL_G3DAnimCreate(field->mdl, field->animResource[j], 0);
                field->animParams[j].mode = FIELD_ANIM_LOOP;
                j++;
            }
        }
        // GFL_G3DActorCreate's count is a u16
        field->actor = GFL_G3DActorCreate(field->mdl, field->anms, (u16)field->animCount);
        for (i = 0; i < field->animCount; i++) {
            GFL_G3DActorBindAnim(field->actor, i);
        }
    } else {
        field->actor = GFL_G3DActorCreate(field->mdl, NULL, 0);
    }

    field->status.translation.x = 0;
    field->status.translation.y = 0;
    field->status.translation.z = 0;
    field->status.scale.x = FX32_ONE;
    field->status.scale.y = FX32_ONE;
    field->status.scale.z = FX32_ONE;
    MTX_Identity33_(&field->status.rotation);

    paletteSize = NNS_G3dGetTex(GFL_G3DResourceGetResourceData(field->res))->plttInfo.sizePltt << 3;
    field->paletteFade.resources = GFL_HeapAllocate(field->heapId, sizeof(G3DResource *), FALSE, "btlv_field.c", 0xea);
    field->paletteFade.palettes = GFL_HeapAllocate(field->heapId, sizeof(void *), FALSE, "btlv_field.c", 0xeb);
    field->paletteFade.resources[0] = field->res;
    field->paletteFade.palettes[0] = GFL_HeapAllocate(field->heapId, paletteSize, FALSE, "btlv_field.c", 0xee);
    field->paletteFade.active = FALSE;
    field->paletteFade.count = 1;

    GFL_HeapFree(table);
    return field;
}

static void BattleViewField_FreeAnms(BattleViewField *field) {
    int i;

    GFL_G3DActorFree(field->actor);
    if (field->animCount != 0) {
        for (i = 0; i < field->animCount; i++) {
            GFL_G3DAnimFree(field->anms[i]);
            GFL_G3DResourceFree(field->animResource[i]);
        }
        GFL_HeapFree(field->animParams);
        GFL_HeapFree(field->anms);
        GFL_HeapFree(field->animResource);
    }
}

void BattleViewField_Reload(BattleViewField *field, s32 fieldParam) {
    BattleViewFieldResourceIds *table;
    u8 variant;
    u32 paletteSize;
    int i;
    int j;

    BattleViewField_FreeResources(field);
    table = GFL_ArcSystemReadHeapNew(ARCID_BATTLE_BG_DATA, 1, HEAPID_TAIL(field->heapId));
    variant = FIELD_PARAM_VARIANTS[(fieldParam >> 8) & 0xff];
    if (table[fieldParam & 0xff][0][variant] != BATTLE_VIEW_FIELD_RESOURCE_NONE) {
        field->res = GFL_G3DSystemReadArcSystemResource(ARCID_BTLV, table[fieldParam & 0xff][0][variant]);
    }
    GFL_G3DResourceSetupTexData(field->res);
    field->uploadTask = GFL_VBlankTCBAdd(BattleViewField_UploadTexTask, field, 10);

    field->animCount = 0;
    for (i = 1; i < 4; i++) {
        if (table[fieldParam & 0xff][i][variant] != BATTLE_VIEW_FIELD_RESOURCE_NONE) {
            field->animCount++;
        }
    }

    j = 0;
    field->mdl = GFL_G3DMdlCreate(field->res, 0, field->res);
    if (field->animCount != 0) {
        field->animResource =
            GFL_HeapAllocate(field->heapId, field->animCount * sizeof(G3DResource *), FALSE, "btlv_field.c", 0x1ca);
        field->anms =
            GFL_HeapAllocate(field->heapId, field->animCount * sizeof(G3DAnimation *), FALSE, "btlv_field.c", 0x1cb);
        field->animParams = GFL_HeapAllocate(field->heapId, field->animCount * sizeof(BattleViewFieldAnim), TRUE,
                                             "btlv_field.c", 0x1cc);
        for (i = 1; i < 4; i++) {
            if (table[fieldParam & 0xff][i][variant] != BATTLE_VIEW_FIELD_RESOURCE_NONE) {
                field->animResource[j] =
                    GFL_G3DSystemReadArcSystemResource(ARCID_BTLV, table[fieldParam & 0xff][i][variant]);
                field->anms[j] = GFL_G3DAnimCreate(field->mdl, field->animResource[j], 0);
                field->animParams[j].mode = FIELD_ANIM_LOOP;
                j++;
            }
        }
        field->actor = GFL_G3DActorCreate(field->mdl, field->anms, (u16)field->animCount);
        for (i = 0; i < field->animCount; i++) {
            GFL_G3DActorBindAnim(field->actor, i);
        }
    } else {
        field->actor = GFL_G3DActorCreate(field->mdl, NULL, 0);
    }

    field->status.translation.x = 0;
    field->status.translation.y = 0;
    field->status.translation.z = 0;
    field->status.scale.x = FX32_ONE;
    field->status.scale.y = FX32_ONE;
    field->status.scale.z = FX32_ONE;
    MTX_Identity33_(&field->status.rotation);

    paletteSize = NNS_G3dGetTex(GFL_G3DResourceGetResourceData(field->res))->plttInfo.sizePltt << 3;
    field->paletteFade.resources = GFL_HeapAllocate(field->heapId, sizeof(G3DResource *), FALSE, "btlv_field.c", 0x1f4);
    field->paletteFade.palettes = GFL_HeapAllocate(field->heapId, sizeof(void *), FALSE, "btlv_field.c", 0x1f5);
    field->paletteFade.resources[0] = field->res;
    field->paletteFade.palettes[0] = GFL_HeapAllocate(field->heapId, paletteSize, FALSE, "btlv_field.c", 0x1f8);
    field->paletteFade.active = FALSE;
    field->paletteFade.count = 1;

    GFL_HeapFree(table);
    field->fieldParam = fieldParam;
}

static void BattleViewField_UploadTexTask(TCB *tcb, void *data) {
    BattleViewField *field = data;

    GFL_G3DResourceUploadTexDataCore(field->res);
    GFL_TCBRemove(tcb);
}

static void BattleViewField_FreeResources(BattleViewField *field) {
    GFL_HeapFree(field->paletteFade.palettes[0]);
    GFL_HeapFree(field->paletteFade.palettes);
    GFL_HeapFree(field->paletteFade.resources);
    BattleViewField_FreeAnms(field);
    GFL_G3DResourceFreeTexData(field->res);
    GFL_G3DMdlFree(field->mdl);
    GFL_G3DResourceFree(field->res);
}

void BattleViewField_Delete(BattleViewField *field) {
    BattleViewField_FreeAnms(field);
    GFL_G3DMdlFree(field->mdl);
    GFL_G3DResourceFree(field->res);
    GFL_HeapFree(field->paletteFade.palettes[0]);
    GFL_HeapFree(field->paletteFade.palettes);
    GFL_HeapFree(field->paletteFade.resources);
    GFL_HeapFree(field);
}

void BattleViewField_Main(BattleViewField *field) {
    int i;
    fx32 step;

    if (field->pauseAnim) {
        field->pauseAnim = FALSE;
        return;
    }
    if (field->animCount != 0) {
        for (i = 0; i < field->animCount; i++) {
            step = 0;
            switch (field->animParams[i].mode) {
            case FIELD_ANIM_LOOP:
                step = FX32_ONE;
                break;
            case FIELD_ANIM_STEPS:
                if (field->animParams[i].playing == TRUE) {
                    step = field->animParams[i].speed;
                    field->animParams[i].frames--;
                    if (field->animParams[i].frames == 0) {
                        field->animParams[i].playing = FALSE;
                    }
                }
                break;
            }
            if (step != 0) {
                GFL_G3DActorStepAnimFrameLoop(field->actor, i, step);
            }
        }
    }
    BattleViewEffect_UpdateTexPaletteFade(&field->paletteFade);
}

void BattleViewField_Draw(BattleViewField *field) {
    if (!field->hidden) {
        GFL_G3DSystemDrawObj(field->actor, &field->status);
    }
}

void BattleViewField_StartPaletteFade(BattleViewField *field, u8 evy, u8 targetEvy, u8 waitFrames, u16 color) {
    field->paletteFade.active = TRUE;
    field->paletteFade.evy = evy;
    field->paletteFade.targetEvy = targetEvy;
    field->paletteFade.wait = 0;
    field->paletteFade.waitFrames = waitFrames;
    field->paletteFade.color = color;
}

BOOL BattleViewField_IsPaletteFading(BattleViewField *field) {
    if (field->paletteFade.active) {
        return TRUE;
    }
    return FALSE;
}

void BattleViewField_SetHidden(BattleViewField *field, BOOL hide) {
    field->hidden = hide;
}
