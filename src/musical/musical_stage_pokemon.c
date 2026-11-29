// The ROM names this file sta_act_poke.c.
#include "types.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/species.h"
#include "gfl/g3d/g3d_billboard.h"
#include "gfl/gfl_random.h"
#include "gfl/heap/heap.h"
#include "musical/musical_event.h"
#include "musical/musical_item_draw.h"
#include "musical/musical_pokemon_draw.h"
#include "musical/musical_stage_acting.h"
#include "musical/musical_stage_effect.h"
#include "musical/musical_stage_pokemon.h"
#include "musical/musical_system.h"
#include "nitro/fx.h"
#include "pml/pml_pokemon_personal.h"
#include "system/sound/sound_system.h"

// Overlay 209's sta_act_poke.c: the Pokémon on the stage. Positions are in fixed point pixels, y down, which the
// sprites and the props get scaled down by 16 and y up

// The kinds of a prop's effect, as overlay 210's table gives them
enum {
    STAGE_POKEMON_ITEM_SPIN,
    STAGE_POKEMON_ITEM_PARTICLE,
    STAGE_POKEMON_ITEM_FALL,
    STAGE_POKEMON_ITEM_THROW,
    STAGE_POKEMON_ITEM_PULSE,
};

// How many frames a prop's effect lasts
#define STAGE_POKEMON_ITEM_FRAMES 180

static void StagePokemon_UpdatePokemon(StagePokemonSystem *sys, StagePokemon *pokemon);
static void StagePokemon_UpdateItems(StagePokemonSystem *sys, StagePokemon *pokemon);
static void StagePokemon_DrawPokemon(StagePokemonSystem *sys, StagePokemon *pokemon);
static void StagePokemon_SetScaleBySpecies(StagePokemonSystem *sys, StagePokemon *pokemon, u16 species);
static void StagePokemon_ItemSpinInit(StagePokemonSystem *sys, StagePokemon *pokemon);
static void StagePokemon_ItemSpin(StagePokemonSystem *sys, StagePokemon *pokemon);
static void StagePokemon_ItemParticleInit(StagePokemonSystem *sys, StagePokemon *pokemon);
static void StagePokemon_ItemParticle(StagePokemonSystem *sys, StagePokemon *pokemon);
static void StagePokemon_ItemFallInit(StagePokemonSystem *sys, StagePokemon *pokemon);
static void StagePokemon_ItemFall(StagePokemonSystem *sys, StagePokemon *pokemon);
static void StagePokemon_ItemThrowInit(StagePokemonSystem *sys, StagePokemon *pokemon);
static void StagePokemon_ItemThrow(StagePokemonSystem *sys, StagePokemon *pokemon);
static void StagePokemon_ItemPulseInit(StagePokemonSystem *sys, StagePokemon *pokemon);
static void StagePokemon_ItemPulse(StagePokemonSystem *sys, StagePokemon *pokemon);

static const u32 STAGE_POKEMON_ITEM_SE[] = {
    SEQ_SE_MSCL_16, SEQ_SE_MSCL_17, SEQ_SE_MSCL_18, SEQ_SE_W319_02, SEQ_SE_MSCL_19,
};

StagePokemonSystem *StagePokemon_InitSystem(HeapID heapId, StageActing *stage, MusicalPokemonDrawSystem *pokemonDraw,
                                            MusicalItemDrawSystem *itemDraw, BillboardActorScene *billboardActor) {
    u8 i;
    StagePokemonSystem *sys = GFL_HeapAllocate(heapId, sizeof(StagePokemonSystem), FALSE, "sta_act_poke.c", 147);

    sys->heapId = heapId;
    sys->stage = stage;
    sys->pokemonDraw = pokemonDraw;
    sys->itemDraw = itemDraw;
    sys->scroll = 0;
    sys->billboardActor = billboardActor;
    sys->effectCount = 0;
    for (i = 0; i < 4; i++) {
        sys->pokes[i].active = FALSE;
        sys->pokes[i].update = FALSE;
    }
    sys->shadowMaterial = BillboardActorScene_AddMaterialArcTex(sys->billboardActor, ARCID_MUSICAL, 29, 3,
                                                                BILLBOARD_ACTOR_TEXSIZE_64X64, 64, 64);
    return sys;
}

void StagePokemon_TermSystem(StagePokemonSystem *sys) {
    int i;

    for (i = 0; i < 4; i++) {
        if (sys->pokes[i].active == TRUE) {
            StagePokemon_DeletePokemon(sys, &sys->pokes[i]);
        }
    }
    BillboardActorScene_FreeMaterial(sys->billboardActor, sys->shadowMaterial);
    GFL_HeapFree(sys);
}

void StagePokemon_UpdateSystem(StagePokemonSystem *sys) {
    int i;

    for (i = 0; i < 4; i++) {
        if (sys->pokes[i].active == TRUE) {
            StagePokemon_UpdatePokemon(sys, &sys->pokes[i]);
        }
    }
}

void StagePokemon_UpdateSystem_Item(StagePokemonSystem *sys) {
    int i;

    for (i = 0; i < 4; i++) {
        if (sys->pokes[i].active == TRUE) {
            StagePokemon_UpdateItems(sys, &sys->pokes[i]);
            if (sys->stage != NULL) {
                u32 j;

                for (j = 0; j < StageActing_GetUpdateCount(sys->stage); j++) {
                    if (sys->pokes[i].itemFunction != NULL) {
                        sys->pokes[i].itemFunction(sys, &sys->pokes[i]);
                    }
                }
            }
        }
    }
    MusicalItemDraw_UpdateSystem(sys->itemDraw);
}

static void StagePokemon_UpdatePokemon(StagePokemonSystem *sys, StagePokemon *pokemon) {
    VecFx32 *mark4 = MusicalPokemonDraw_GetMarkPosition4(pokemon->draw);
    VecFx32 *mark5 = MusicalPokemonDraw_GetMarkPosition5(pokemon->draw);
    VecFx32 pos;
    VecFx32 scale;
    VecFx32 center;
    MtxFx33 rotation;
    u16 angle;

    VEC_Add(&pokemon->pos, &pokemon->offset, &pos);
    angle = pokemon->rotation;
    center.x = 0;
    center.y = mark5->y;
    MTX_RotZ33_(&rotation, -FX_SinIdx(angle), FX_CosIdx(angle));
    MTX_MultVec33(&center, &rotation, &pokemon->rotOffset);
    VEC_Subtract(&center, &pokemon->rotOffset, &pokemon->rotOffset);
    pos.x = (pos.x - mark4->x - pokemon->rotOffset.x) / 16;
    pos.y = (FX32_CONST(192) - (pokemon->rotOffset.y + (pos.y - mark4->y))) / 16;
    MusicalPokemonDraw_SetPosition(pokemon->draw, &pos);
    MusicalPokemonDraw_SetRotation(pokemon->draw, pokemon->rotation);
    scale.x = pokemon->scale.x * 16;
    scale.y = pokemon->scale.y * 16;
    scale.z = pokemon->scale.z * 16;
    if (pokemon->flip == TRUE) {
        scale.x *= -1;
    }
    MusicalPokemonDraw_SetScale(pokemon->draw, &scale);
    pokemon->update = FALSE;
    if (pokemon->animating == TRUE) {
        pokemon->blinkTimer += GFL_RandomLC(2);
        if (pokemon->blinkTimer > 120) {
            MusicalPokemonDraw_SetFlip(pokemon->draw, TRUE);
        } else {
            MusicalPokemonDraw_SetFlip(pokemon->draw, FALSE);
        }
        if (pokemon->blinkTimer > 125) {
            pokemon->blinkTimer = GFL_RandomLC(120) / 3;
        }
    }
}

static void StagePokemon_UpdateItems(StagePokemonSystem *sys, StagePokemon *pokemon) {
    int i;
    VecFx32 pos;

    for (i = 0; i < 9; i++) {
        u32 equipPosition = i;

        // A Pokémon facing the other way wears its left props on the right
        if (pokemon->flip == TRUE) {
            if (i == MUSICAL_POKEMON_DRAW_EQUIP_HAND_R) {
                equipPosition = MUSICAL_POKEMON_DRAW_EQUIP_HAND_L;
            } else if (i == MUSICAL_POKEMON_DRAW_EQUIP_HAND_L) {
                equipPosition = MUSICAL_POKEMON_DRAW_EQUIP_HAND_R;
            } else if (i == MUSICAL_POKEMON_DRAW_EQUIP_EAR) {
                equipPosition = MUSICAL_POKEMON_DRAW_EQUIP_EAR_2;
            } else if (i == MUSICAL_POKEMON_DRAW_EQUIP_EAR_2) {
                equipPosition = MUSICAL_POKEMON_DRAW_EQUIP_EAR;
            }
        }
        if (pokemon->items[i] != NULL && pokemon->showItem[i] == TRUE) {
            if (pokemon->showItems == TRUE && pokemon->isFront == TRUE) {
                MusicalPokemonDrawEquipPosition *equip =
                    MusicalPokemonDraw_GetEquipPosition(pokemon->draw, equipPosition);

                if (equip->valid == TRUE) {
                    BOOL flipped = equip->info.scale.x < 0 ? TRUE : FALSE;
                    u16 rot = 0x10000 - equip->info.rotation;
                    u16 itemRot = (0x10000 + equip->info.cellRotation + pokemon->equips[i]->rotation) % 0x10000;
                    fx32 scaleX;
                    MtxFx33 rotation;
                    VecFx32 center;
                    VecFx32 offset;

                    MusicalPokemonDraw_GetMarkPosition4(pokemon->draw);
                    scaleX = equip->info.scale.x;
                    MTX_RotZ33_(&rotation, -FX_SinIdx(rot), FX_CosIdx(rot));
                    MTX_MultVec33(&equip->info.offset, &rotation, &offset);
                    if (flipped == TRUE) {
                        itemRot = 0x10000 - itemRot;
                    }
                    if (MusicalItemDraw_UsesMarkerFlip(pokemon->items[i]) == FALSE && flipped == TRUE) {
                        scaleX = -scaleX;
                    }
                    MTX_MultVec33(&equip->info.center, &rotation, &center);
                    VEC_Subtract(&equip->info.center, &center, &center);
                    pos.x = equip->info.pos.x + offset.x + FX32_CONST(128) + FX32_CONST(sys->scroll);
                    pos.y = equip->info.pos.y + offset.y + FX32_CONST(96);
                    if (MusicalItemDraw_UsesLowerDrawDepth(pokemon->items[i]) == TRUE) {
                        pos.z = pokemon->pos.z - FX32_CONST(20);
                    } else {
                        if (equipPosition == MUSICAL_POKEMON_DRAW_EQUIP_HAND_R ||
                            equipPosition == MUSICAL_POKEMON_DRAW_EQUIP_HAND_L) {
                            pos.z = pokemon->pos.z + FX32_CONST(10) - (pokemon->equips[i]->slot << 11);
                        } else {
                            pos.z = pokemon->pos.z + FX32_CONST(5) - (pokemon->equips[i]->slot << 11);
                        }
                    }
                    MusicalItemDraw_SetPosition(sys->itemDraw, pokemon->items[i], &pos);
                    MusicalItemDraw_SetRotation(sys->itemDraw, pokemon->items[i], itemRot - rot);
                    MusicalItemDraw_SetSize(sys->itemDraw, pokemon->items[i], scaleX / 16 / 4,
                                            equip->info.scale.y / 16 / 4);
                    MusicalItemDraw_SetVisible(sys->itemDraw, pokemon->items[i], TRUE);
                }
            } else {
                MusicalItemDraw_SetVisible(sys->itemDraw, pokemon->items[i], FALSE);
            }
        }
    }
    MusicalPokemonDraw_GetMarkPosition4(pokemon->draw);
    pos.x = pokemon->pos.x / 16;
    pos.y = (FX32_CONST(192) - pokemon->pos.y) / 16;
    pos.z = 50;
    BillboardActorScene_SetActorPosition(sys->billboardActor, pokemon->shadowActor, &pos);
}

void StagePokemon_DrawSystem(StagePokemonSystem *sys) {
    int i;

    for (i = 0; i < 4; i++) {
        if (sys->pokes[i].active == TRUE && StagePokemon_GetShowFlag(sys, &sys->pokes[i]) == TRUE) {
            StagePokemon_DrawPokemon(sys, &sys->pokes[i]);
        }
    }
}

static void StagePokemon_DrawPokemon(StagePokemonSystem *sys, StagePokemon *pokemon) {
}

void StagePokemon_SetScrollOffset(StagePokemonSystem *sys, u16 scroll) {
    u8 i;

    sys->scroll = scroll;
    // BUG: The loop runs over 9 Pokémon, where the system has 4
#ifdef BUGFIX
    for (i = 0; i < 4; i++) {
#else
    for (i = 0; i < 9; i++) {
#endif
        if (sys->pokes[i].active == TRUE) {
            sys->pokes[i].update = TRUE;
        }
    }
}

StagePokemon *StagePokemon_CreatePokemon(StagePokemonSystem *sys, MusicalPokemon *musicalPokemon) {
    u8 i;
    StagePokemon *pokemon;
    PersonalData *personal;
    BOOL show;

    // BUG: The search runs over 9 Pokémon, where the system has 4
#ifdef BUGFIX
    for (i = 0; i < 4; i++) {
#else
    for (i = 0; i < 9; i++) {
#endif
        if (sys->pokes[i].active == FALSE) {
            break;
        }
    }
    pokemon = &sys->pokes[i];
    sys->pokes[i].active = TRUE;
    pokemon->update = TRUE;
    pokemon->isFront = TRUE;
    pokemon->showItems = FALSE;
    pokemon->noBounce = FALSE;
    pokemon->noFlip = FALSE;
    pokemon->itemFunction = NULL;
    pokemon->draw = MusicalPokemonDraw_AddPokemon(sys->pokemonDraw, musicalPokemon, TRUE);
    personal = PML_PersonalLoad(musicalPokemon->species, musicalPokemon->form, sys->heapId);
    if (PML_PersonalGetParam(personal, PERSONAL_NO_BOUNCE) == TRUE) {
        pokemon->noBounce = TRUE;
    }
    if (PML_PersonalGetParam(personal, PERSONAL_NO_FLIP) == TRUE) {
        pokemon->noFlip = TRUE;
    }
    PML_PersonalFree(personal);
    pokemon->pos.x = 0;
    pokemon->pos.y = 0;
    pokemon->pos.z = 0;
    pokemon->offset.x = 0;
    pokemon->offset.y = 0;
    pokemon->offset.z = 0;
    pokemon->scale.x = FX32_ONE;
    pokemon->scale.y = FX32_ONE;
    pokemon->scale.z = FX32_ONE;
    StagePokemon_SetScaleBySpecies(sys, pokemon, musicalPokemon->species);
    pokemon->rotation = 0;
    for (i = 0; i < 9; i++) {
        u16 itemId = musicalPokemon->equips[i].itemId;

        pokemon->equips[i] = &musicalPokemon->equips[i];
        if (itemId != MUSICAL_ITEM_NONE) {
            pokemon->showItem[i] = TRUE;
            pokemon->itemResource[i] = MusicalItemDraw_LoadTexResource(itemId);
            pokemon->items[i] = MusicalItemDraw_AddItem(sys->itemDraw, itemId, pokemon->itemResource[i], &pokemon->pos);
            MusicalItemDraw_SetSize(sys->itemDraw, pokemon->items[i], FX32_ONE / 4, FX32_ONE / 4);
            MusicalItemDraw_SetVisible(sys->itemDraw, pokemon->items[i], FALSE);
        } else {
            pokemon->showItem[i] = FALSE;
            pokemon->itemResource[i] = NULL;
            pokemon->items[i] = NULL;
        }
    }
    pokemon->shadowActor = BillboardActorScene_AddNewActor(sys->billboardActor, sys->shadowMaterial, 0x400, 0x300,
                                                           &pokemon->pos, 30, 0, 0);
    show = TRUE;
    BillboardActorScene_SetActorHidden(sys->billboardActor, pokemon->shadowActor, &show);
    pokemon->blinkTimer = GFL_RandomLC(150) / 2;
    pokemon->animating = TRUE;
    return pokemon;
}

void StagePokemon_DeletePokemon(StagePokemonSystem *sys, StagePokemon *pokemon) {
    u8 i;

    BillboardActorScene_ClearActorMaterial(sys->billboardActor, pokemon->shadowActor);
    for (i = 0; i < 9; i++) {
        if (pokemon->items[i] != NULL) {
            MusicalItemDraw_DelItem(sys->itemDraw, pokemon->items[i]);
            MusicalItemDraw_FreeTexResource(pokemon->itemResource[i]);
            pokemon->itemResource[i] = NULL;
            pokemon->items[i] = NULL;
        }
    }
    MusicalPokemonDraw_DelPokemon(sys->pokemonDraw, pokemon->draw);
    pokemon->active = FALSE;
}

// The species whose sprites are drawn a little narrower, wider or shorter
static void StagePokemon_SetScaleBySpecies(StagePokemonSystem *sys, StagePokemon *pokemon, u16 species) {
    if (species == SPECIES_DONPHAN) {
        pokemon->scale.x = 0xfb3;
    } else if (species == SPECIES_GROTLE || species == SPECIES_STOUTLAND) {
        pokemon->scale.x = 0xfc0;
    } else if (species == SPECIES_GRAVELER || species == SPECIES_FORRETRESS || species == SPECIES_SUICUNE) {
        pokemon->scale.x = 0xfcc;
    } else if (species == SPECIES_VILEPLUME || species == SPECIES_NUMEL) {
        pokemon->scale.x = 0x1040;
    } else if (species == SPECIES_BLASTOISE || species == SPECIES_NIDORINO || species == SPECIES_POLIWHIRL ||
               species == SPECIES_ALAKAZAM || species == SPECIES_GOLEM || species == SPECIES_MR_MIME ||
               species == SPECIES_SCYTHER || species == SPECIES_KABUTOPS || species == SPECIES_HERACROSS ||
               species == SPECIES_SMEARGLE || species == SPECIES_GROVYLE || species == SPECIES_COMBUSKEN ||
               species == SPECIES_LINOONE || species == SPECIES_SWELLOW || species == SPECIES_BRELOOM ||
               species == SPECIES_ROSELIA || species == SPECIES_ANORITH || species == SPECIES_STUNKY ||
               species == SPECIES_GABITE || species == SPECIES_MANDIBUZZ) {
        pokemon->scale.y = 0xfcc;
    } else if (species == SPECIES_VULPIX || species == SPECIES_SNEASEL || species == SPECIES_MAGCARGO ||
               species == SPECIES_GLALIE || species == SPECIES_FRILLISH || species == SPECIES_HAXORUS) {
        pokemon->scale.y = 0xfd9;
    } else if (species == SPECIES_PIDGEOT || species == SPECIES_PERSIAN || species == SPECIES_MAGMAR ||
               species == SPECIES_TAUROS || species == SPECIES_QUILAVA || species == SPECIES_TYPHLOSION ||
               species == SPECIES_AMPHAROS || species == SPECIES_STEELIX || species == SPECIES_LARVITAR ||
               species == SPECIES_TYRANITAR || species == SPECIES_MEDICHAM || species == SPECIES_BANETTE ||
               species == SPECIES_REGICE || species == SPECIES_PIPLUP || species == SPECIES_STARAPTOR ||
               species == SPECIES_FLOATZEL || species == SPECIES_ABOMASNOW || species == SPECIES_COTTONEE ||
               species == SPECIES_SIGILYPH || species == SPECIES_GOLURK || species == SPECIES_RESHIRAM) {
        pokemon->scale.y = 0xfe6;
    } else if (species == SPECIES_NINETALES || species == SPECIES_VIGOROTH) {
        pokemon->scale.y = 0xff3;
    } else if (species == SPECIES_HIPPOPOTAS) {
        pokemon->scale.x = 0x1040;
        pokemon->scale.y = 0xfcc;
    } else if (species == SPECIES_GOLETT) {
        pokemon->scale.x = 0xfc0;
        pokemon->scale.y = 0xfcc;
    }
}

void StagePokemon_StartItemEffect(StagePokemonSystem *sys, StagePokemon *pokemon, u32 pos) {
    if (pokemon->items[pos] != NULL && pokemon->itemFunction == NULL) {
        u8 type = MusicalItemData_GetEffect(MusicalItemDraw_GetItemData(sys->itemDraw), pokemon->equips[pos]->itemId);

        pokemon->itemWork.timer = 0;
        pokemon->itemWork.pos = pos;
        pokemon->itemWork.effect = NULL;
        GFL_SEPlayKeepVol(STAGE_POKEMON_ITEM_SE[type], 2);
        sys->effectCount++;
        switch (type) {
        case STAGE_POKEMON_ITEM_SPIN:
            StagePokemon_ItemSpinInit(sys, pokemon);
            pokemon->itemFunction = StagePokemon_ItemSpin;
            break;
        case STAGE_POKEMON_ITEM_PARTICLE:
            StagePokemon_ItemParticleInit(sys, pokemon);
            pokemon->itemFunction = StagePokemon_ItemParticle;
            break;
        case STAGE_POKEMON_ITEM_FALL:
            StagePokemon_ItemFallInit(sys, pokemon);
            pokemon->itemFunction = StagePokemon_ItemFall;
            break;
        case STAGE_POKEMON_ITEM_THROW:
            StagePokemon_ItemThrowInit(sys, pokemon);
            pokemon->itemFunction = StagePokemon_ItemThrow;
            break;
        case STAGE_POKEMON_ITEM_PULSE:
            StagePokemon_ItemPulseInit(sys, pokemon);
            pokemon->itemFunction = StagePokemon_ItemPulse;
            break;
        }
    }
}

BOOL StagePokemon_IsItemEffect(StagePokemonSystem *sys, StagePokemon *pokemon) {
    if (pokemon->itemFunction != NULL) {
        return TRUE;
    }
    return FALSE;
}

static void StagePokemon_ItemSpinInit(StagePokemonSystem *sys, StagePokemon *pokemon) {
}

static void StagePokemon_ItemSpin(StagePokemonSystem *sys, StagePokemon *pokemon) {
    StagePokemonItemWork *work = &pokemon->itemWork;
    pokemon->equips[work->pos]->rotation += 0x1000;
    work->timer++;
    if (work->timer >= 192) {
        pokemon->itemFunction = NULL;
        sys->effectCount--;
        if (sys->effectCount == 0) {
            GFL_SoundPlayerStop(2);
        }
    }
}

static void StagePokemon_ItemParticleInit(StagePokemonSystem *sys, StagePokemon *pokemon) {
    StagePokemonItemWork *work = &pokemon->itemWork;
    VecFx32 pos;
    StageEffectSystem *effectSystem = StageActing_GetEffectSystem(sys->stage);
    MusicalPokemonDrawEquipPosition *equip = MusicalPokemonDraw_GetEquipPosition(pokemon->draw, pokemon->itemWork.pos);

    work->effect = StageEffect_AddEffect(effectSystem, 53);
    if (pokemon->isFront == TRUE && equip->valid == TRUE) {
        MusicalItemDraw_GetPosition(sys->itemDraw, pokemon->items[work->pos], &pos);
        pos.x = pos.x / 16;
        pos.y = (FX32_CONST(192) - pos.y) / 16;
        pos.z = pos.z + FX32_ONE;
    } else {
        VEC_Add(&pokemon->pos, MusicalPokemonDraw_GetMarkPosition5(pokemon->draw), &pos);
        pos.x = pos.x / 16;
        pos.y = (FX32_CONST(192) - pos.y) / 16;
        pos.z = pos.z - FX32_CONST(28);
    }
    StageEffect_CreateEmitter(work->effect, 0, &pos);
}

static void StagePokemon_ItemParticle(StagePokemonSystem *sys, StagePokemon *pokemon) {
    StagePokemonItemWork *work = &pokemon->itemWork;
    VecFx32 pos;
    MusicalPokemonDrawEquipPosition *equip = MusicalPokemonDraw_GetEquipPosition(pokemon->draw, pokemon->itemWork.pos);

    if (pokemon->isFront == TRUE && equip->valid == TRUE) {
        MusicalItemDraw_GetPosition(sys->itemDraw, pokemon->items[work->pos], &pos);
        pos.x = pos.x / 16;
        pos.y = (FX32_CONST(192) - pos.y) / 16;
        pos.z = pos.z + FX32_ONE;
    } else {
        VEC_Add(&pokemon->pos, MusicalPokemonDraw_GetMarkPosition5(pokemon->draw), &pos);
        pos.x = pos.x / 16;
        pos.y = (FX32_CONST(192) - pos.y) / 16;
        pos.z = pos.z - FX32_CONST(28);
    }
    StageEffect_SetPosition(work->effect, 0, &pos);
    work->timer++;
    if (work->timer >= STAGE_POKEMON_ITEM_FRAMES) {
        StageEffectSystem *effectSystem = StageActing_GetEffectSystem(sys->stage);

        StageEffect_DeleteEmitter(work->effect, 0);
        StageEffect_DelEffect(effectSystem, work->effect);
        pokemon->itemFunction = NULL;
        sys->effectCount--;
        if (sys->effectCount == 0) {
            GFL_SoundPlayerStop(2);
        }
    }
}

static void StagePokemon_ItemFallInit(StagePokemonSystem *sys, StagePokemon *pokemon) {
    StagePokemonItemWork *work = &pokemon->itemWork;
    MusicalPokemonDrawEquipPosition *equip = MusicalPokemonDraw_GetEquipPosition(pokemon->draw, pokemon->itemWork.pos);

    pokemon->showItem[pokemon->itemWork.pos] = FALSE;
    if (pokemon->isFront == FALSE || equip->valid == FALSE) {
        VecFx32 pos;

        VEC_Add(&pokemon->pos, MusicalPokemonDraw_GetMarkPosition5(pokemon->draw), &pos);
        pos.z -= FX32_CONST(28);
        MusicalItemDraw_SetPosition(sys->itemDraw, pokemon->items[work->pos], &pos);
    }
    MusicalItemDraw_SetVisible(sys->itemDraw, pokemon->items[work->pos], TRUE);
    MusicalItemDraw_SetRotation(sys->itemDraw, pokemon->items[work->pos], 0);
    MusicalItemDraw_SetSize(sys->itemDraw, pokemon->items[work->pos], FX32_ONE / 4, FX32_ONE / 4);
}

static void StagePokemon_ItemFall(StagePokemonSystem *sys, StagePokemon *pokemon) {
    StagePokemonItemWork *work = &pokemon->itemWork;
    u16 timer = work->timer;
    fx16 sin = FX_SinIdx((timer * 0x200) % 0x10000);
    VecFx32 pos;

    MusicalItemDraw_GetPosition(sys->itemDraw, pokemon->items[work->pos], &pos);
    pos.x += FX_Mul(timer / 3 * 205, sin);
    pos.y -= FX32_CONST(0.75);
    MusicalItemDraw_SetPosition(sys->itemDraw, pokemon->items[work->pos], &pos);
    MusicalItemDraw_SetRotation(sys->itemDraw, pokemon->items[work->pos], sin >> 1);
    work->timer++;
    if (work->timer >= STAGE_POKEMON_ITEM_FRAMES) {
        MusicalItemDraw_SetVisible(sys->itemDraw, pokemon->items[work->pos], FALSE);
        pokemon->itemFunction = NULL;
        sys->effectCount--;
        if (sys->effectCount == 0) {
            GFL_SoundPlayerStop(2);
        }
    }
}

static void StagePokemon_ItemThrowInit(StagePokemonSystem *sys, StagePokemon *pokemon) {
    StagePokemonItemWork *work = &pokemon->itemWork;
    MusicalPokemonDrawEquipPosition *equip = MusicalPokemonDraw_GetEquipPosition(pokemon->draw, pokemon->itemWork.pos);

    pokemon->showItem[pokemon->itemWork.pos] = FALSE;
    if (pokemon->isFront == FALSE || equip->valid == FALSE) {
        VecFx32 pos;

        VEC_Add(&pokemon->pos, MusicalPokemonDraw_GetMarkPosition5(pokemon->draw), &pos);
        MusicalItemDraw_SetPosition(sys->itemDraw, pokemon->items[work->pos], &pos);
    }
    work->speed = FX32_CONST(-3);
    MusicalItemDraw_SetVisible(sys->itemDraw, pokemon->items[work->pos], TRUE);
    MusicalItemDraw_SetRotation(sys->itemDraw, pokemon->items[work->pos], 0);
    MusicalItemDraw_SetSize(sys->itemDraw, pokemon->items[work->pos], FX32_ONE / 4, FX32_ONE / 4);
}

static void StagePokemon_ItemThrow(StagePokemonSystem *sys, StagePokemon *pokemon) {
    StagePokemonItemWork *work = &pokemon->itemWork;
    VecFx32 pos;
    s16 scaleX;
    s16 scaleY;

    MusicalItemDraw_GetPosition(sys->itemDraw, pokemon->items[work->pos], &pos);
    work->speed += 0xa4;
    pos.x -= 0xb33;
    pos.y += work->speed;
    pos.z = FX32_CONST(200);
    MusicalItemDraw_SetPosition(sys->itemDraw, pokemon->items[work->pos], &pos);
    MusicalItemDraw_GetSize(sys->itemDraw, pokemon->items[work->pos], &scaleX, &scaleY);
    scaleX += 12;
    scaleY += 12;
    MusicalItemDraw_SetSize(sys->itemDraw, pokemon->items[work->pos], scaleX, scaleY);
    work->timer++;
    if (work->timer >= STAGE_POKEMON_ITEM_FRAMES) {
        MusicalItemDraw_SetVisible(sys->itemDraw, pokemon->items[work->pos], FALSE);
        pokemon->itemFunction = NULL;
        sys->effectCount--;
        if (sys->effectCount == 0) {
            GFL_SoundPlayerStop(2);
        }
    }
}

static void StagePokemon_ItemPulseInit(StagePokemonSystem *sys, StagePokemon *pokemon) {
}

static void StagePokemon_ItemPulse(StagePokemonSystem *sys, StagePokemon *pokemon) {
    StagePokemonItemWork *work = &pokemon->itemWork;
    u16 idx = (work->timer * 0x800) % 0x10000;

    work->timer++;
    if (work->timer >= STAGE_POKEMON_ITEM_FRAMES) {
        pokemon->itemFunction = NULL;
        sys->effectCount--;
        if (sys->effectCount == 0) {
            GFL_SoundPlayerStop(2);
        }
    } else {
        MusicalItemDraw_SetSize(sys->itemDraw, pokemon->items[work->pos], FX_SinIdx(idx) / 8 + FX32_ONE / 4,
                                FX_CosIdx(idx) / 8 + FX32_ONE / 4);
    }
}

void StagePokemon_GetPosition(StagePokemonSystem *sys, StagePokemon *pokemon, VecFx32 *pos) {
    pos->x = pokemon->pos.x;
    pos->y = pokemon->pos.y;
    pos->z = pokemon->pos.z;
}

void StagePokemon_SetPosition(StagePokemonSystem *sys, StagePokemon *pokemon, VecFx32 *pos) {
    pokemon->pos.x = pos->x;
    pokemon->pos.y = pos->y;
    pokemon->pos.z = pos->z;
    pokemon->update = TRUE;
}

void StagePokemon_SetRotate(StagePokemonSystem *sys, StagePokemon *pokemon, u16 rotation) {
    pokemon->rotation = rotation;
    if (pokemon->noBounce == TRUE) {
        pokemon->rotation = 0;
    }
    pokemon->update = TRUE;
}

void StagePokemon_SetPositionOffset(StagePokemonSystem *sys, StagePokemon *pokemon, VecFx32 *offset) {
    pokemon->offset.x = offset->x;
    pokemon->offset.y = offset->y;
    pokemon->offset.z = offset->z;
    if (pokemon->noBounce == TRUE) {
        pokemon->offset.y = 0;
    }
    pokemon->update = TRUE;
}

void StagePokemon_StartAnim(StagePokemonSystem *sys, StagePokemon *pokemon) {
    MusicalPokemonDraw_StartAnim(pokemon->draw);
    pokemon->animating = TRUE;
}

void StagePokemon_StopAnim(StagePokemonSystem *sys, StagePokemon *pokemon) {
    MusicalPokemonDraw_StopAnim(pokemon->draw);
    pokemon->animating = FALSE;
    MusicalPokemonDraw_SetFlip(pokemon->draw, FALSE);
}

void StagePokemon_ChangeAnim(StagePokemonSystem *sys, StagePokemon *pokemon, u8 anim) {
    MusicalPokemonDraw_ChangeAnim(pokemon->draw, anim);
}

void StagePokemon_SetShowFlag(StagePokemonSystem *sys, StagePokemon *pokemon, const BOOL show) {
    int i;

    MusicalPokemonDraw_SetVisible(pokemon->draw, show);
    for (i = 0; i < 9; i++) {
        if (pokemon->items[i] != NULL && pokemon->showItem[i] == TRUE) {
            MusicalItemDraw_SetVisible(sys->itemDraw, pokemon->items[i], show);
        }
    }
    BillboardActorScene_SetActorHidden(sys->billboardActor, pokemon->shadowActor, &show);
}

BOOL StagePokemon_GetShowFlag(StagePokemonSystem *sys, StagePokemon *pokemon) {
    return MusicalPokemonDraw_IsVisible(pokemon->draw);
}

void StagePokemon_SetFlip(StagePokemonSystem *sys, StagePokemon *pokemon, BOOL flip) {
    if (pokemon->noFlip == TRUE) {
        pokemon->flip = FALSE;
    } else {
        pokemon->flip = flip;
    }
    pokemon->update = TRUE;
}

void StagePokemon_SetFront(StagePokemonSystem *sys, StagePokemon *pokemon, BOOL front) {
    pokemon->isFront = front;
    MusicalPokemonDraw_SetFront(pokemon->draw, front);
    pokemon->update = TRUE;
}

void StagePokemon_SetShowItem(StagePokemonSystem *sys, StagePokemon *pokemon, BOOL show) {
    pokemon->showItems = show;
    pokemon->update = TRUE;
}
