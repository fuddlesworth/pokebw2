// The ROM names this file fld_wipe_3dobj.c.
// The sphere model of the darkness of a dark cave, which field_flash.c scales and fades, and the script commands that
// play a field effect. The name is the ROM's string
#include "types.h"
#include "constants/arc.h"
#include "constants/field_3d_cutins.h"
#include "constants/items.h"
#include "field/effect/effect_encounter_effect.h"
#include "field/effect/effect_wipe_3d_obj.h"
#include "field/map/map.h"
#include "field/script/script.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "nitro/mi.h"
#include "nnsys/g3d.h"
#include "system/game/game_field_event.h"
#include "system/game/game_system.h"

struct FieldFlashG3D {
    G3DResource *resource;
    G3DActor *actor;
};

// The scripts' ID of a field effect and the field effect it starts
typedef struct {
    u16 itemId;
    u16 effectId;
} FieldEffectScriptEntry;

static const FieldEffectScriptEntry FIELD_EFFECT_SCRIPT_ENTRIES[31] = {
    { ITEM_LIGHT_STONE, FIELD_3D_CUTIN_ITEM_LIGHT_STONE },  { ITEM_DARK_STONE, FIELD_3D_CUTIN_ITEM_DARK_STONE }, { ITEM_UNUSED_622, FIELD_3D_CUTIN_ITEM_UNUSED_622 }, { ITEM_GRACIDEA, FIELD_3D_CUTIN_ITEM_GRACIDEA }, { ITEM_PAL_PAD, FIELD_3D_CUTIN_ITEM_PAL_PAD },  { ITEM_TOWN_MAP, FIELD_3D_CUTIN_ITEM_TOWN_MAP },
    { ITEM_SUPER_ROD, FIELD_3D_CUTIN_ITEM_SUPER_ROD }, { ITEM_BICYCLE, FIELD_3D_CUTIN_ITEM_BICYCLE }, { ITEM_VS_RECORDER, FIELD_3D_CUTIN_ITEM_VS_RECORDER }, { ITEM_DOWSING_MCHN, FIELD_3D_CUTIN_ITEM_DOWSING_MCHN }, { ITEM_XTRANSCEIVER_MALE, FIELD_3D_CUTIN_ITEM_XTRANSCEIVER_MALE }, { ITEM_XTRANSCEIVER_FEMALE, FIELD_3D_CUTIN_ITEM_XTRANSCEIVER_FEMALE },
    { ITEM_PROP_CASE, FIELD_3D_CUTIN_ITEM_PROP_CASE }, { ITEM_GRAM_1, FIELD_3D_CUTIN_ITEM_GRAM_1 }, { ITEM_GRAM_2, FIELD_3D_CUTIN_ITEM_GRAM_2 }, { ITEM_GRAM_3, FIELD_3D_CUTIN_ITEM_GRAM_3 }, { ITEM_DRAGON_SKULL, FIELD_3D_CUTIN_ITEM_DRAGON_SKULL }, { ITEM_MEDAL_BOX, FIELD_3D_CUTIN_ITEM_MEDAL_BOX },
    { ITEM_PERMIT, FIELD_3D_CUTIN_ITEM_PERMIT }, { ITEM_OVAL_CHARM, FIELD_3D_CUTIN_ITEM_OVAL_CHARM }, { ITEM_SHINY_CHARM, FIELD_3D_CUTIN_ITEM_SHINY_CHARM }, { ITEM_PLASMA_CARD, FIELD_3D_CUTIN_ITEM_PLASMA_CARD }, { ITEM_GRUBBY_HANKY, FIELD_3D_CUTIN_ITEM_GRUBBY_HANKY }, { ITEM_COLRESS_MCHN, FIELD_3D_CUTIN_ITEM_COLRESS_MCHN },
    { ITEM_DNA_SPLICERS_FUSE, FIELD_3D_CUTIN_ITEM_DNA_SPLICERS_FUSE }, { ITEM_DNA_SPLICERS_SEPARATE, FIELD_3D_CUTIN_ITEM_DNA_SPLICERS_SEPARATE }, { ITEM_DROPPED_ITEM_MALE, FIELD_3D_CUTIN_ITEM_XTRANSCEIVER_MALE }, { ITEM_DROPPED_ITEM_FEMALE, FIELD_3D_CUTIN_ITEM_XTRANSCEIVER_FEMALE }, { ITEM_LUNAR_WING, FIELD_3D_CUTIN_ITEM_LUNAR_WING }, { ITEM_MAGMA_STONE, FIELD_3D_CUTIN_ITEM_MAGMA_STONE },
    { ITEM_REVEAL_GLASS, FIELD_3D_CUTIN_ITEM_REVEAL_GLASS },
};

FieldFlashG3D *FieldFlashG3D_Create(HeapID heapId) {
    FieldFlashG3D *flash = GFL_HeapAllocate(heapId, sizeof(FieldFlashG3D), TRUE, "fld_wipe_3dobj.c", 36);

    flash->resource = GFL_G3DSystemReadArcSystemResource(ARCID_FIELD_WIPE_3DOBJ, 0);
    flash->actor = GFL_G3DActorCreate(GFL_G3DMdlCreate(flash->resource, 0, NULL), NULL, 0);
    return flash;
}

void FieldFlashG3D_Free(FieldFlashG3D *flash) {
    GFL_G3DMdlFree(GFL_G3DActorGetMdl(flash->actor));
    GFL_G3DActorFree(flash->actor);
    GFL_G3DResourceFree(flash->resource);
    GFL_HeapFree(flash);
}

void FieldFlashG3D_Draw(FieldFlashG3D *flash, fx32 scale, u32 alpha) {
    SRTMatrix transform;
    FxLookAt lookAt;
    VecFx32 dir;
    NNSG3dResMdl *mdl;
    fx32 height;

    if (scale != 0) {
        GFL_G3DSystemMtxGetViewLookAt(&lookAt);
        transform.translation = lookAt.position;
        VEC_Subtract(&lookAt.target, &lookAt.position, &dir);
        VEC_Normalize(&dir, &dir);
        height = dir.y > 0 ? dir.y : -dir.y;
        transform.scale.x = scale;
        transform.scale.y = FX_Mul(scale, height);
        transform.scale.z = FX32_CONST(4);
        MI_Copy36B(NNS_G3dGlbGetInvV(), &transform.rotation);
        mdl = GFL_G3DMdlGetEngineModel(GFL_G3DActorGetMdl(flash->actor))->resMdl;
        NNS_G3dMdlSetMdlLightEnableFlag(mdl, 0, 0);
        NNS_G3dMdlSetMdlPolygonID(mdl, 0, 0);
        NNS_G3dMdlSetMdlCullMode(mdl, 0, GX_CULL_BACK);
        NNS_G3dMdlSetMdlAlpha(mdl, 0, alpha);
        NNS_G3dMdlSetMdlPolygonMode(mdl, 0, GX_POLYGONMODE_MODULATE);
        GFL_G3DSystemDrawObj(flash->actor, &transform);
    }
}

BOOL ScriptCommand_FieldWipe3dobj_PlayFieldEffect(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    void *g3dCutin = Field_Get3DCi(GSYS_GetField(gsys));
    u16 effectId = ScriptReadAny(vm, env);
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameEvent *event = EventFieldEffect_Create(gsys, g3dCutin, effectId);

    if (event != NULL) {
        ScriptWork_CallEvent(work, event);
    }
    return TRUE;
}

BOOL ScriptCommand_FieldWipe3dobj_PlayHMCutInEffect(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    void *g3dCutin = Field_Get3DCi(GSYS_GetField(gsys));
    u16 partySlot = ScriptReadAny(vm, env);
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameEvent *event = EventFieldEffect_CreatePokemonSprite(gsys, g3dCutin, partySlot);

    if (event != NULL) {
        ScriptWork_CallEvent(work, event);
    }
    return TRUE;
}

BOOL ScriptCommand_FieldWipe3dobj_PlayAlderFlyEffect(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    void *g3dCutin = Field_Get3DCi(GSYS_GetField(gsys));
    u16 param = ScriptReadAny(vm, env);
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameEvent *event = EventFieldEffect_CreateAlderFly(gsys, g3dCutin, param);

    if (event != NULL) {
        ScriptWork_CallEvent(work, event);
    }
    return TRUE;
}

BOOL ScriptCommand_FieldWipe3dobj_FieldEffect(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    void *g3dCutin = Field_Get3DCi(GSYS_GetField(gsys));
    u16 itemId = ScriptReadAny(vm, env);
    BOOL found = FALSE;
    u16 effectId;
    u32 i;

    for (i = 0; i < 31; i++) {
        if (itemId == FIELD_EFFECT_SCRIPT_ENTRIES[i].itemId) {
            found = TRUE;
            effectId = FIELD_EFFECT_SCRIPT_ENTRIES[i].effectId;
            break;
        }
    }
    if (found) {
        ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
        GameEvent *event = EventFieldEffect_Create(gsys, g3dCutin, effectId);

        if (event != NULL) {
            ScriptWork_CallEvent(work, event);
        }
    }
    return TRUE;
}
