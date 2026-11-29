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

static void StagePokemon_UpdatePokemon(StaActPokeSys *sys, StaActPoke *poke);
static void StagePokemon_UpdateItems(StaActPokeSys *sys, StaActPoke *poke);
static void StagePokemon_DrawPokemon(StaActPokeSys *sys, StaActPoke *poke);
static void StagePokemon_SetScaleBySpecies(StaActPokeSys *sys, StaActPoke *poke, u16 species);
static void StagePokemon_ItemSpinInit(StaActPokeSys *sys, StaActPoke *poke);
static void StagePokemon_ItemSpin(StaActPokeSys *sys, StaActPoke *poke);
static void StagePokemon_ItemParticleInit(StaActPokeSys *sys, StaActPoke *poke);
static void StagePokemon_ItemParticle(StaActPokeSys *sys, StaActPoke *poke);
static void StagePokemon_ItemFallInit(StaActPokeSys *sys, StaActPoke *poke);
static void StagePokemon_ItemFall(StaActPokeSys *sys, StaActPoke *poke);
static void StagePokemon_ItemThrowInit(StaActPokeSys *sys, StaActPoke *poke);
static void StagePokemon_ItemThrow(StaActPokeSys *sys, StaActPoke *poke);
static void StagePokemon_ItemPulseInit(StaActPokeSys *sys, StaActPoke *poke);
static void StagePokemon_ItemPulse(StaActPokeSys *sys, StaActPoke *poke);

static const u32 STAGE_POKEMON_ITEM_SE[] = {
    SEQ_SE_MSCL_16, SEQ_SE_MSCL_17, SEQ_SE_MSCL_18, SEQ_SE_W319_02, SEQ_SE_MSCL_19,
};

StaActPokeSys *StagePokemon_InitSystem(HeapID heapId, StaActing *stage, MusPokeDrawSys *pokemonDraw,
                                       MusItemDrawSys *itemDraw, BillboardActorScene *billboardActor) {
    u8 i;
    StaActPokeSys *sys = GFL_HeapAllocate(heapId, sizeof(StaActPokeSys), FALSE, "sta_act_poke.c", 147);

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

void StagePokemon_TermSystem(StaActPokeSys *sys) {
    int i;

    for (i = 0; i < 4; i++) {
        if (sys->pokes[i].active == TRUE) {
            StagePokemon_DeletePokemon(sys, &sys->pokes[i]);
        }
    }
    BillboardActorScene_FreeMaterial(sys->billboardActor, sys->shadowMaterial);
    GFL_HeapFree(sys);
}

void StagePokemon_UpdateSystem(StaActPokeSys *sys) {
    int i;

    for (i = 0; i < 4; i++) {
        if (sys->pokes[i].active == TRUE) {
            StagePokemon_UpdatePokemon(sys, &sys->pokes[i]);
        }
    }
}

void StagePokemon_UpdateSystem_Item(StaActPokeSys *sys) {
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

static void StagePokemon_UpdatePokemon(StaActPokeSys *sys, StaActPoke *poke) {
    VecFx32 *mark4 = MusicalPokemonDraw_GetMarkPosition4(poke->draw);
    VecFx32 *mark5 = MusicalPokemonDraw_GetMarkPosition5(poke->draw);
    VecFx32 pos;
    VecFx32 scale;
    VecFx32 center;
    MtxFx33 rotation;
    u16 angle;

    VEC_Add(&poke->pos, &poke->offset, &pos);
    angle = poke->rotation;
    center.x = 0;
    center.y = mark5->y;
    MTX_RotZ33_(&rotation, -FX_SinIdx(angle), FX_CosIdx(angle));
    MTX_MultVec33(&center, &rotation, &poke->rotOffset);
    VEC_Subtract(&center, &poke->rotOffset, &poke->rotOffset);
    pos.x = (pos.x - mark4->x - poke->rotOffset.x) / 16;
    pos.y = (FX32_CONST(192) - (poke->rotOffset.y + (pos.y - mark4->y))) / 16;
    MusicalPokemonDraw_SetPosition(poke->draw, &pos);
    MusicalPokemonDraw_SetRotation(poke->draw, poke->rotation);
    scale.x = poke->scale.x * 16;
    scale.y = poke->scale.y * 16;
    scale.z = poke->scale.z * 16;
    if (poke->flip == TRUE) {
        scale.x *= -1;
    }
    MusicalPokemonDraw_SetScale(poke->draw, &scale);
    poke->update = FALSE;
    if (poke->animating == TRUE) {
        poke->blinkTimer += GFL_RandomLC(2);
        if (poke->blinkTimer > 120) {
            MusicalPokemonDraw_SetFlip(poke->draw, TRUE);
        } else {
            MusicalPokemonDraw_SetFlip(poke->draw, FALSE);
        }
        if (poke->blinkTimer > 125) {
            poke->blinkTimer = GFL_RandomLC(120) / 3;
        }
    }
}

static void StagePokemon_UpdateItems(StaActPokeSys *sys, StaActPoke *poke) {
    int i;
    VecFx32 pos;

    for (i = 0; i < 9; i++) {
        u32 equipPosition = i;

        // A Pokémon facing the other way wears its left props on the right
        if (poke->flip == TRUE) {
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
        if (poke->items[i] != NULL && poke->showItem[i] == TRUE) {
            if (poke->showItems == TRUE && poke->isFront == TRUE) {
                MusicalPokemonDrawEquipPosition *equip = MusicalPokemonDraw_GetEquipPosition(poke->draw, equipPosition);

                if (equip->valid == TRUE) {
                    BOOL flipped = equip->info.scale.x < 0 ? TRUE : FALSE;
                    u16 rot = 0x10000 - equip->info.rotation;
                    u16 itemRot = (0x10000 + equip->info.cellRotation + poke->equips[i]->rotation) % 0x10000;
                    fx32 scaleX;
                    MtxFx33 rotation;
                    VecFx32 center;
                    VecFx32 offset;

                    MusicalPokemonDraw_GetMarkPosition4(poke->draw);
                    scaleX = equip->info.scale.x;
                    MTX_RotZ33_(&rotation, -FX_SinIdx(rot), FX_CosIdx(rot));
                    MTX_MultVec33(&equip->info.offset, &rotation, &offset);
                    if (flipped == TRUE) {
                        itemRot = 0x10000 - itemRot;
                    }
                    if (MusicalItemDraw_UsesMarkerFlip(poke->items[i]) == FALSE && flipped == TRUE) {
                        scaleX = -scaleX;
                    }
                    MTX_MultVec33(&equip->info.center, &rotation, &center);
                    VEC_Subtract(&equip->info.center, &center, &center);
                    pos.x = equip->info.pos.x + offset.x + FX32_CONST(128) + FX32_CONST(sys->scroll);
                    pos.y = equip->info.pos.y + offset.y + FX32_CONST(96);
                    if (MusicalItemDraw_UsesLowerDrawDepth(poke->items[i]) == TRUE) {
                        pos.z = poke->pos.z - FX32_CONST(20);
                    } else {
                        if (equipPosition == MUSICAL_POKEMON_DRAW_EQUIP_HAND_R ||
                            equipPosition == MUSICAL_POKEMON_DRAW_EQUIP_HAND_L) {
                            pos.z = poke->pos.z + FX32_CONST(10) - (poke->equips[i]->slot << 11);
                        } else {
                            pos.z = poke->pos.z + FX32_CONST(5) - (poke->equips[i]->slot << 11);
                        }
                    }
                    MusicalItemDraw_SetPosition(sys->itemDraw, poke->items[i], &pos);
                    MusicalItemDraw_SetRotation(sys->itemDraw, poke->items[i], itemRot - rot);
                    MusicalItemDraw_SetSize(sys->itemDraw, poke->items[i], scaleX / 16 / 4,
                                            equip->info.scale.y / 16 / 4);
                    MusicalItemDraw_SetVisible(sys->itemDraw, poke->items[i], TRUE);
                }
            } else {
                MusicalItemDraw_SetVisible(sys->itemDraw, poke->items[i], FALSE);
            }
        }
    }
    MusicalPokemonDraw_GetMarkPosition4(poke->draw);
    pos.x = poke->pos.x / 16;
    pos.y = (FX32_CONST(192) - poke->pos.y) / 16;
    pos.z = 50;
    BillboardActorScene_SetActorPosition(sys->billboardActor, poke->shadowActor, &pos);
}

void StagePokemon_DrawSystem(StaActPokeSys *sys) {
    int i;

    for (i = 0; i < 4; i++) {
        if (sys->pokes[i].active == TRUE && StagePokemon_GetShowFlag(sys, &sys->pokes[i]) == TRUE) {
            StagePokemon_DrawPokemon(sys, &sys->pokes[i]);
        }
    }
}

static void StagePokemon_DrawPokemon(StaActPokeSys *sys, StaActPoke *poke) {
}

void StagePokemon_SetScrollOffset(StaActPokeSys *sys, u16 scroll) {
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

StaActPoke *StagePokemon_CreatePokemon(StaActPokeSys *sys, MusicalPoke *musicalPokemon) {
    u8 i;
    StaActPoke *poke;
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
    poke = &sys->pokes[i];
    sys->pokes[i].active = TRUE;
    poke->update = TRUE;
    poke->isFront = TRUE;
    poke->showItems = FALSE;
    poke->noBounce = FALSE;
    poke->noFlip = FALSE;
    poke->itemFunction = NULL;
    poke->draw = MusicalPokemonDraw_AddPokemon(sys->pokemonDraw, musicalPokemon, TRUE);
    personal = PML_PersonalLoad(musicalPokemon->species, musicalPokemon->form, sys->heapId);
    if (PML_PersonalGetParam(personal, PERSONAL_NO_BOUNCE) == TRUE) {
        poke->noBounce = TRUE;
    }
    if (PML_PersonalGetParam(personal, PERSONAL_NO_FLIP) == TRUE) {
        poke->noFlip = TRUE;
    }
    PML_PersonalFree(personal);
    poke->pos.x = 0;
    poke->pos.y = 0;
    poke->pos.z = 0;
    poke->offset.x = 0;
    poke->offset.y = 0;
    poke->offset.z = 0;
    poke->scale.x = FX32_ONE;
    poke->scale.y = FX32_ONE;
    poke->scale.z = FX32_ONE;
    StagePokemon_SetScaleBySpecies(sys, poke, musicalPokemon->species);
    poke->rotation = 0;
    for (i = 0; i < 9; i++) {
        u16 itemId = musicalPokemon->equips[i].itemId;

        poke->equips[i] = &musicalPokemon->equips[i];
        if (itemId != MUSICAL_ITEM_NONE) {
            poke->showItem[i] = TRUE;
            poke->itemResource[i] = MusicalItemDraw_LoadTexResource(itemId);
            poke->items[i] = MusicalItemDraw_AddItem(sys->itemDraw, itemId, poke->itemResource[i], &poke->pos);
            MusicalItemDraw_SetSize(sys->itemDraw, poke->items[i], FX32_ONE / 4, FX32_ONE / 4);
            MusicalItemDraw_SetVisible(sys->itemDraw, poke->items[i], FALSE);
        } else {
            poke->showItem[i] = FALSE;
            poke->itemResource[i] = NULL;
            poke->items[i] = NULL;
        }
    }
    poke->shadowActor =
        BillboardActorScene_AddNewActor(sys->billboardActor, sys->shadowMaterial, 0x400, 0x300, &poke->pos, 30, 0, 0);
    show = TRUE;
    BillboardActorScene_SetActorHidden(sys->billboardActor, poke->shadowActor, &show);
    poke->blinkTimer = GFL_RandomLC(150) / 2;
    poke->animating = TRUE;
    return poke;
}

void StagePokemon_DeletePokemon(StaActPokeSys *sys, StaActPoke *poke) {
    u8 i;

    BillboardActorScene_ClearActorMaterial(sys->billboardActor, poke->shadowActor);
    for (i = 0; i < 9; i++) {
        if (poke->items[i] != NULL) {
            MusicalItemDraw_DelItem(sys->itemDraw, poke->items[i]);
            MusicalItemDraw_FreeTexResource(poke->itemResource[i]);
            poke->itemResource[i] = NULL;
            poke->items[i] = NULL;
        }
    }
    MusicalPokemonDraw_DelPokemon(sys->pokemonDraw, poke->draw);
    poke->active = FALSE;
}

// The species whose sprites are drawn a little narrower, wider or shorter
static void StagePokemon_SetScaleBySpecies(StaActPokeSys *sys, StaActPoke *poke, u16 species) {
    if (species == SPECIES_DONPHAN) {
        poke->scale.x = 0xfb3;
    } else if (species == SPECIES_GROTLE || species == SPECIES_STOUTLAND) {
        poke->scale.x = 0xfc0;
    } else if (species == SPECIES_GRAVELER || species == SPECIES_FORRETRESS || species == SPECIES_SUICUNE) {
        poke->scale.x = 0xfcc;
    } else if (species == SPECIES_VILEPLUME || species == SPECIES_NUMEL) {
        poke->scale.x = 0x1040;
    } else if (species == SPECIES_BLASTOISE || species == SPECIES_NIDORINO || species == SPECIES_POLIWHIRL ||
               species == SPECIES_ALAKAZAM || species == SPECIES_GOLEM || species == SPECIES_MR_MIME ||
               species == SPECIES_SCYTHER || species == SPECIES_KABUTOPS || species == SPECIES_HERACROSS ||
               species == SPECIES_SMEARGLE || species == SPECIES_GROVYLE || species == SPECIES_COMBUSKEN ||
               species == SPECIES_LINOONE || species == SPECIES_SWELLOW || species == SPECIES_BRELOOM ||
               species == SPECIES_ROSELIA || species == SPECIES_ANORITH || species == SPECIES_STUNKY ||
               species == SPECIES_GABITE || species == SPECIES_MANDIBUZZ) {
        poke->scale.y = 0xfcc;
    } else if (species == SPECIES_VULPIX || species == SPECIES_SNEASEL || species == SPECIES_MAGCARGO ||
               species == SPECIES_GLALIE || species == SPECIES_FRILLISH || species == SPECIES_HAXORUS) {
        poke->scale.y = 0xfd9;
    } else if (species == SPECIES_PIDGEOT || species == SPECIES_PERSIAN || species == SPECIES_MAGMAR ||
               species == SPECIES_TAUROS || species == SPECIES_QUILAVA || species == SPECIES_TYPHLOSION ||
               species == SPECIES_AMPHAROS || species == SPECIES_STEELIX || species == SPECIES_LARVITAR ||
               species == SPECIES_TYRANITAR || species == SPECIES_MEDICHAM || species == SPECIES_BANETTE ||
               species == SPECIES_REGICE || species == SPECIES_PIPLUP || species == SPECIES_STARAPTOR ||
               species == SPECIES_FLOATZEL || species == SPECIES_ABOMASNOW || species == SPECIES_COTTONEE ||
               species == SPECIES_SIGILYPH || species == SPECIES_GOLURK || species == SPECIES_RESHIRAM) {
        poke->scale.y = 0xfe6;
    } else if (species == SPECIES_NINETALES || species == SPECIES_VIGOROTH) {
        poke->scale.y = 0xff3;
    } else if (species == SPECIES_HIPPOPOTAS) {
        poke->scale.x = 0x1040;
        poke->scale.y = 0xfcc;
    } else if (species == SPECIES_GOLETT) {
        poke->scale.x = 0xfc0;
        poke->scale.y = 0xfcc;
    }
}

void StagePokemon_StartItemEffect(StaActPokeSys *sys, StaActPoke *poke, u32 pos) {
    if (poke->items[pos] != NULL && poke->itemFunction == NULL) {
        u8 type = MusicalItemData_GetEffect(MusicalItemDraw_GetItemData(sys->itemDraw), poke->equips[pos]->itemId);

        poke->itemWork.timer = 0;
        poke->itemWork.pos = pos;
        poke->itemWork.effect = NULL;
        GFL_SEPlayKeepVol(STAGE_POKEMON_ITEM_SE[type], 2);
        sys->effectCount++;
        switch (type) {
        case STAGE_POKEMON_ITEM_SPIN:
            StagePokemon_ItemSpinInit(sys, poke);
            poke->itemFunction = StagePokemon_ItemSpin;
            break;
        case STAGE_POKEMON_ITEM_PARTICLE:
            StagePokemon_ItemParticleInit(sys, poke);
            poke->itemFunction = StagePokemon_ItemParticle;
            break;
        case STAGE_POKEMON_ITEM_FALL:
            StagePokemon_ItemFallInit(sys, poke);
            poke->itemFunction = StagePokemon_ItemFall;
            break;
        case STAGE_POKEMON_ITEM_THROW:
            StagePokemon_ItemThrowInit(sys, poke);
            poke->itemFunction = StagePokemon_ItemThrow;
            break;
        case STAGE_POKEMON_ITEM_PULSE:
            StagePokemon_ItemPulseInit(sys, poke);
            poke->itemFunction = StagePokemon_ItemPulse;
            break;
        }
    }
}

BOOL StagePokemon_IsItemEffect(StaActPokeSys *sys, StaActPoke *poke) {
    if (poke->itemFunction != NULL) {
        return TRUE;
    }
    return FALSE;
}

static void StagePokemon_ItemSpinInit(StaActPokeSys *sys, StaActPoke *poke) {
}

static void StagePokemon_ItemSpin(StaActPokeSys *sys, StaActPoke *poke) {
    StagePokemonItemWork *work = &poke->itemWork;
    poke->equips[work->pos]->rotation += 0x1000;
    work->timer++;
    if (work->timer >= 192) {
        poke->itemFunction = NULL;
        sys->effectCount--;
        if (sys->effectCount == 0) {
            GFL_SoundPlayerStop(2);
        }
    }
}

static void StagePokemon_ItemParticleInit(StaActPokeSys *sys, StaActPoke *poke) {
    StagePokemonItemWork *work = &poke->itemWork;
    VecFx32 pos;
    StaActEffectSys *effectSystem = StageActing_GetEffectSystem(sys->stage);
    MusicalPokemonDrawEquipPosition *equip = MusicalPokemonDraw_GetEquipPosition(poke->draw, poke->itemWork.pos);

    work->effect = StageEffect_AddEffect(effectSystem, 53);
    if (poke->isFront == TRUE && equip->valid == TRUE) {
        MusicalItemDraw_GetPosition(sys->itemDraw, poke->items[work->pos], &pos);
        pos.x = pos.x / 16;
        pos.y = (FX32_CONST(192) - pos.y) / 16;
        pos.z = pos.z + FX32_ONE;
    } else {
        VEC_Add(&poke->pos, MusicalPokemonDraw_GetMarkPosition5(poke->draw), &pos);
        pos.x = pos.x / 16;
        pos.y = (FX32_CONST(192) - pos.y) / 16;
        pos.z = pos.z - FX32_CONST(28);
    }
    StageEffect_CreateEmitter(work->effect, 0, &pos);
}

static void StagePokemon_ItemParticle(StaActPokeSys *sys, StaActPoke *poke) {
    StagePokemonItemWork *work = &poke->itemWork;
    VecFx32 pos;
    MusicalPokemonDrawEquipPosition *equip = MusicalPokemonDraw_GetEquipPosition(poke->draw, poke->itemWork.pos);

    if (poke->isFront == TRUE && equip->valid == TRUE) {
        MusicalItemDraw_GetPosition(sys->itemDraw, poke->items[work->pos], &pos);
        pos.x = pos.x / 16;
        pos.y = (FX32_CONST(192) - pos.y) / 16;
        pos.z = pos.z + FX32_ONE;
    } else {
        VEC_Add(&poke->pos, MusicalPokemonDraw_GetMarkPosition5(poke->draw), &pos);
        pos.x = pos.x / 16;
        pos.y = (FX32_CONST(192) - pos.y) / 16;
        pos.z = pos.z - FX32_CONST(28);
    }
    StageEffect_SetPosition(work->effect, 0, &pos);
    work->timer++;
    if (work->timer >= STAGE_POKEMON_ITEM_FRAMES) {
        StaActEffectSys *effectSystem = StageActing_GetEffectSystem(sys->stage);

        StageEffect_DeleteEmitter(work->effect, 0);
        StageEffect_DelEffect(effectSystem, work->effect);
        poke->itemFunction = NULL;
        sys->effectCount--;
        if (sys->effectCount == 0) {
            GFL_SoundPlayerStop(2);
        }
    }
}

static void StagePokemon_ItemFallInit(StaActPokeSys *sys, StaActPoke *poke) {
    StagePokemonItemWork *work = &poke->itemWork;
    MusicalPokemonDrawEquipPosition *equip = MusicalPokemonDraw_GetEquipPosition(poke->draw, poke->itemWork.pos);

    poke->showItem[poke->itemWork.pos] = FALSE;
    if (poke->isFront == FALSE || equip->valid == FALSE) {
        VecFx32 pos;

        VEC_Add(&poke->pos, MusicalPokemonDraw_GetMarkPosition5(poke->draw), &pos);
        pos.z -= FX32_CONST(28);
        MusicalItemDraw_SetPosition(sys->itemDraw, poke->items[work->pos], &pos);
    }
    MusicalItemDraw_SetVisible(sys->itemDraw, poke->items[work->pos], TRUE);
    MusicalItemDraw_SetRotation(sys->itemDraw, poke->items[work->pos], 0);
    MusicalItemDraw_SetSize(sys->itemDraw, poke->items[work->pos], FX32_ONE / 4, FX32_ONE / 4);
}

static void StagePokemon_ItemFall(StaActPokeSys *sys, StaActPoke *poke) {
    StagePokemonItemWork *work = &poke->itemWork;
    u16 timer = work->timer;
    fx16 sin = FX_SinIdx((timer * 0x200) % 0x10000);
    VecFx32 pos;

    MusicalItemDraw_GetPosition(sys->itemDraw, poke->items[work->pos], &pos);
    pos.x += FX_Mul(timer / 3 * 205, sin);
    pos.y -= FX32_CONST(0.75);
    MusicalItemDraw_SetPosition(sys->itemDraw, poke->items[work->pos], &pos);
    MusicalItemDraw_SetRotation(sys->itemDraw, poke->items[work->pos], sin >> 1);
    work->timer++;
    if (work->timer >= STAGE_POKEMON_ITEM_FRAMES) {
        MusicalItemDraw_SetVisible(sys->itemDraw, poke->items[work->pos], FALSE);
        poke->itemFunction = NULL;
        sys->effectCount--;
        if (sys->effectCount == 0) {
            GFL_SoundPlayerStop(2);
        }
    }
}

static void StagePokemon_ItemThrowInit(StaActPokeSys *sys, StaActPoke *poke) {
    StagePokemonItemWork *work = &poke->itemWork;
    MusicalPokemonDrawEquipPosition *equip = MusicalPokemonDraw_GetEquipPosition(poke->draw, poke->itemWork.pos);

    poke->showItem[poke->itemWork.pos] = FALSE;
    if (poke->isFront == FALSE || equip->valid == FALSE) {
        VecFx32 pos;

        VEC_Add(&poke->pos, MusicalPokemonDraw_GetMarkPosition5(poke->draw), &pos);
        MusicalItemDraw_SetPosition(sys->itemDraw, poke->items[work->pos], &pos);
    }
    work->speed = FX32_CONST(-3);
    MusicalItemDraw_SetVisible(sys->itemDraw, poke->items[work->pos], TRUE);
    MusicalItemDraw_SetRotation(sys->itemDraw, poke->items[work->pos], 0);
    MusicalItemDraw_SetSize(sys->itemDraw, poke->items[work->pos], FX32_ONE / 4, FX32_ONE / 4);
}

static void StagePokemon_ItemThrow(StaActPokeSys *sys, StaActPoke *poke) {
    StagePokemonItemWork *work = &poke->itemWork;
    VecFx32 pos;
    s16 scaleX;
    s16 scaleY;

    MusicalItemDraw_GetPosition(sys->itemDraw, poke->items[work->pos], &pos);
    work->speed += 0xa4;
    pos.x -= 0xb33;
    pos.y += work->speed;
    pos.z = FX32_CONST(200);
    MusicalItemDraw_SetPosition(sys->itemDraw, poke->items[work->pos], &pos);
    MusicalItemDraw_GetSize(sys->itemDraw, poke->items[work->pos], &scaleX, &scaleY);
    scaleX += 12;
    scaleY += 12;
    MusicalItemDraw_SetSize(sys->itemDraw, poke->items[work->pos], scaleX, scaleY);
    work->timer++;
    if (work->timer >= STAGE_POKEMON_ITEM_FRAMES) {
        MusicalItemDraw_SetVisible(sys->itemDraw, poke->items[work->pos], FALSE);
        poke->itemFunction = NULL;
        sys->effectCount--;
        if (sys->effectCount == 0) {
            GFL_SoundPlayerStop(2);
        }
    }
}

static void StagePokemon_ItemPulseInit(StaActPokeSys *sys, StaActPoke *poke) {
}

static void StagePokemon_ItemPulse(StaActPokeSys *sys, StaActPoke *poke) {
    StagePokemonItemWork *work = &poke->itemWork;
    u16 idx = (work->timer * 0x800) % 0x10000;

    work->timer++;
    if (work->timer >= STAGE_POKEMON_ITEM_FRAMES) {
        poke->itemFunction = NULL;
        sys->effectCount--;
        if (sys->effectCount == 0) {
            GFL_SoundPlayerStop(2);
        }
    } else {
        MusicalItemDraw_SetSize(sys->itemDraw, poke->items[work->pos], FX_SinIdx(idx) / 8 + FX32_ONE / 4,
                                FX_CosIdx(idx) / 8 + FX32_ONE / 4);
    }
}

void StagePokemon_GetPosition(StaActPokeSys *sys, StaActPoke *poke, VecFx32 *pos) {
    pos->x = poke->pos.x;
    pos->y = poke->pos.y;
    pos->z = poke->pos.z;
}

void StagePokemon_SetPosition(StaActPokeSys *sys, StaActPoke *poke, VecFx32 *pos) {
    poke->pos.x = pos->x;
    poke->pos.y = pos->y;
    poke->pos.z = pos->z;
    poke->update = TRUE;
}

void StagePokemon_SetRotate(StaActPokeSys *sys, StaActPoke *poke, u16 rotation) {
    poke->rotation = rotation;
    if (poke->noBounce == TRUE) {
        poke->rotation = 0;
    }
    poke->update = TRUE;
}

void StagePokemon_SetPositionOffset(StaActPokeSys *sys, StaActPoke *poke, VecFx32 *offset) {
    poke->offset.x = offset->x;
    poke->offset.y = offset->y;
    poke->offset.z = offset->z;
    if (poke->noBounce == TRUE) {
        poke->offset.y = 0;
    }
    poke->update = TRUE;
}

void StagePokemon_StartAnim(StaActPokeSys *sys, StaActPoke *poke) {
    MusicalPokemonDraw_StartAnim(poke->draw);
    poke->animating = TRUE;
}

void StagePokemon_StopAnim(StaActPokeSys *sys, StaActPoke *poke) {
    MusicalPokemonDraw_StopAnim(poke->draw);
    poke->animating = FALSE;
    MusicalPokemonDraw_SetFlip(poke->draw, FALSE);
}

void StagePokemon_ChangeAnim(StaActPokeSys *sys, StaActPoke *poke, u8 anime) {
    MusicalPokemonDraw_ChangeAnim(poke->draw, anime);
}

void StagePokemon_SetShowFlag(StaActPokeSys *sys, StaActPoke *poke, const BOOL show) {
    int i;

    MusicalPokemonDraw_SetVisible(poke->draw, show);
    for (i = 0; i < 9; i++) {
        if (poke->items[i] != NULL && poke->showItem[i] == TRUE) {
            MusicalItemDraw_SetVisible(sys->itemDraw, poke->items[i], show);
        }
    }
    BillboardActorScene_SetActorHidden(sys->billboardActor, poke->shadowActor, &show);
}

BOOL StagePokemon_GetShowFlag(StaActPokeSys *sys, StaActPoke *poke) {
    return MusicalPokemonDraw_IsVisible(poke->draw);
}

void StagePokemon_SetFlip(StaActPokeSys *sys, StaActPoke *poke, BOOL flip) {
    if (poke->noFlip == TRUE) {
        poke->flip = FALSE;
    } else {
        poke->flip = flip;
    }
    poke->update = TRUE;
}

void StagePokemon_SetFront(StaActPokeSys *sys, StaActPoke *poke, BOOL front) {
    poke->isFront = front;
    MusicalPokemonDraw_SetFront(poke->draw, front);
    poke->update = TRUE;
}

void StagePokemon_SetShowItem(StaActPokeSys *sys, StaActPoke *poke, BOOL show) {
    poke->showItems = show;
    poke->update = TRUE;
}
