// The ROM names this file sta_act_light.c.
#include "types.h"
#include "constants/arc.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "musical/musical_stage_acting.h"
#include "musical/musical_stage_light.h"
#include "musical/musical_stage_pokemon.h"
#include "nitro/fx.h"

// Overlay 209's sta_act_light.c: the stage's spotlights, 2D cell actors over the 3D stage, placed in fixed point
// pixels and scrolled with the stage

// The position of StageActing_GetLightUpPokemon when no Pokémon is in the limelight
#define STAGE_LIGHT_NO_POKEMON 4

static void StageLight_UpdateLight(StageLightSystem *sys, StageLight *light);
static void StageLight_UpdateFollowLight(StageLightSystem *sys);

StageLightSystem *StageLight_InitSystem(HeapID heapId, StageActing *stage) {
    u8 i;
    ArcTool *arc;
    StageLightSystem *sys = GFL_HeapAllocate(heapId, sizeof(StageLightSystem), FALSE, "sta_act_light.c", 87);

    sys->heapId = heapId;
    sys->stage = stage;
    for (i = 0; i < 4; i++) {
        sys->lights[i].type = 0;
    }
    sys->followActive = FALSE;
    sys->cellActorUnit = CellActorUnit_Create(5, 0, sys->heapId);
    CellActorUnit_UseSystemRenderer(sys->cellActorUnit);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_MUSICAL, sys->heapId);
    sys->palette = CellActorSystem_LoadPltt(arc, 4, CELL_ACTOR_VRAM_MAIN, 0, sys->heapId);
    sys->chars = CellActorSystem_LoadChars(arc, 10, FALSE, CELL_ACTOR_VRAM_MAIN, sys->heapId);
    sys->cellAnims = CellActorSystem_LoadCellAnims(arc, 20, 23, sys->heapId);
    GFL_ArcToolFree(arc);
    return sys;
}

void StageLight_TermSystem(StageLightSystem *sys) {
    CellActorSystem_FreePltt(sys->palette);
    CellActorSystem_FreeChars(sys->chars);
    CellActorSystem_FreeCellAnims(sys->cellAnims);
    CellActorUnit_Delete(sys->cellActorUnit);
    GFL_HeapFree(sys);
}

void StageLight_UpdateSystem(StageLightSystem *sys) {
    int i;

    for (i = 0; i < 4; i++) {
        if (sys->lights[i].type != 0) {
            StageLight_UpdateLight(sys, &sys->lights[i]);
        }
    }
    if (sys->stage != NULL) {
        StageLight_UpdateFollowLight(sys);
    }
}

static void StageLight_UpdateLight(StageLightSystem *sys, StageLight *light) {
    u16 scroll = sys->stage == NULL ? 128 : StageActing_GetScrollOffset(sys->stage);

    if (light->type == 1) {
        CellActorPosition pos;

        pos.x = FX_FX32_TO_F32(light->pos.x) - scroll;
        pos.y = FX_FX32_TO_F32(light->pos.y);
        CellActor_SetSurfacePosition(light->actor, &pos, CELL_ACTOR_SURFACE_MAIN);
        if (sys->stage != NULL && StageActing_GetLightUpPokemon(sys->stage) != STAGE_LIGHT_NO_POKEMON) {
            CellActor_SetVisible(light->actor, FALSE);
        } else {
            CellActor_SetVisible(light->actor, TRUE);
        }
    }
}

static void StageLight_UpdateFollowLight(StageLightSystem *sys) {
    if (sys->followActive == FALSE && StageActing_GetLightUpPokemon(sys->stage) != STAGE_LIGHT_NO_POKEMON) {
        CellActorSetup setup;

        sys->followActive = TRUE;
        setup.x = 128;
        setup.y = 96;
        setup.sequence = 0;
        setup.priority = 0;
        setup.bgPriority = 2;
        sys->followActor = CellActor_Create(sys->cellActorUnit, sys->chars, sys->palette, sys->cellAnims, &setup,
                                            CELL_ACTOR_SURFACE_MAIN, sys->heapId);
        CellActor_SetVisible(sys->followActor, TRUE);
    }
    if (sys->followActive == TRUE) {
        StagePokemonSystem *pokemonSystem;
        StagePokemon *pokemon;
        u16 scroll;
        VecFx32 pokemonPosition;
        CellActorPosition pos;

        if (StageActing_GetLightUpPokemon(sys->stage) == STAGE_LIGHT_NO_POKEMON) {
            CellActor_Delete(sys->followActor);
            sys->followActive = FALSE;
            return;
        }
        pokemonSystem = StageActing_GetPokemonSystem(sys->stage);
        pokemon = StageActing_GetPokemon(sys->stage, StageActing_GetLightUpPokemon(sys->stage));
        scroll = StageActing_GetScrollOffset(sys->stage);
        StagePokemon_GetPosition(pokemonSystem, pokemon, &pokemonPosition);
        pos.x = FX_FX32_TO_F32(pokemonPosition.x) - scroll;
        pos.y = FX_FX32_TO_F32(pokemonPosition.y) - 32.0f;
        CellActor_SetSurfacePosition(sys->followActor, &pos, CELL_ACTOR_SURFACE_MAIN);
    }
}

void StageLight_DrawSystem(StageLightSystem *sys) {
}

StageLight *StageLight_AddLight(StageLightSystem *sys, u32 type) {
    u8 i;
    StageLight *light;
    CellActorSetup setup;

    for (i = 0; i < 4; i++) {
        if (sys->lights[i].type == 0) {
            break;
        }
    }
    sys->lights[i].type = type;
    light = &sys->lights[i];
    setup.x = 128;
    setup.y = 96;
    setup.sequence = 0;
    setup.priority = 0;
    setup.bgPriority = 2;
    light->actor = CellActor_Create(sys->cellActorUnit, sys->chars, sys->palette, sys->cellAnims, &setup,
                                    CELL_ACTOR_SURFACE_MAIN, sys->heapId);
    CellActor_SetVisible(light->actor, TRUE);
    return light;
}

void StageLight_DelLight(StageLightSystem *sys, StageLight *light) {
    CellActor_Delete(light->actor);
    light->type = 0;
}

void StageLight_SetPosition(StageLightSystem *sys, StageLight *light, VecFx32 *pos) {
    light->pos.x = pos->x;
    light->pos.y = pos->y;
    light->pos.z = pos->z;
}

void StageLight_GetPosition(StageLightSystem *sys, StageLight *light, VecFx32 *pos) {
    pos->x = light->pos.x;
    pos->y = light->pos.y;
    pos->z = light->pos.z;
}

void StageLight_SetColor(StageLightSystem *sys, StageLight *light, GXRgb color, u8 alpha) {
    light->color = color;
    light->alpha = alpha;
}

void StageLight_SetElemB(StageLightSystem *sys, StageLight *light, u32 paramA, u32 paramB) {
    // The script supplies these values, but the current light implementation has no reader for them.
    light->paramA = paramA;
    light->paramB = paramB;
}
