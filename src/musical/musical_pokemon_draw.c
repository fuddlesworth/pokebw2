// The ROM names this file mus_poke_draw.c.
#include "types.h"
#include "constants/arc.h"
#include "gfl/heap/heap.h"
#include "musical/musical_event.h"
#include "musical/musical_multi_cell_sprite.h"
#include "musical/musical_pokemon_draw.h"
#include "pml/pml_multi_cell_sprite.h"
#include "pml/pml_pokemon_graphic.h"
#include "pml/pml_pokemon_party.h"

// Overlay 209's mus_poke_draw.c: the musical's Pokémon, each a sprite of musical_mcss.c with its front and maybe its
// back, and the places of its props, which the sprite's marker cells give as it is drawn

static void MusicalPokemonDraw_CellCallback(u32 kind, MusicalMultiCellSpriteCellInfo *info, void *work);
static void MusicalPokemonDraw_GetLoadInfo(MusicalPoke *musicalPokemon, MCSSLoadInfo *info, BOOL back);

MusPokeDrawSys *MusPokeDraw_InitSystem(HeapID heapId) {
    int i;
    MusPokeDrawSys *sys = GFL_HeapAllocate(heapId, sizeof(MusPokeDrawSys), FALSE, "mus_poke_draw.c", 77);

    sys->heapId = heapId;
    sys->mcssSys = MusicalMultiCellSprite_InitSystem(8, heapId);
    for (i = 0; i < 8; i++) {
        sys->pokes[i].active = FALSE;
    }
    MusicalMultiCellSprite_SetOrthoMode(sys->mcssSys);
    return sys;
}

void MusPokeDraw_TermSystem(MusPokeDrawSys *sys) {
    int i;

    for (i = 0; i < 8; i++) {
        if (sys->pokes[i].active == TRUE) {
            MusPokeDraw_DelPoke(sys, &sys->pokes[i]);
        }
    }
    MusicalMultiCellSprite_TermSystem(sys->mcssSys);
    GFL_HeapFree(sys);
}

void MusPokeDraw_UpdateSystem(MusPokeDrawSys *sys) {
    MusicalMultiCellSprite_UpdateSystem(sys->mcssSys);
}

void MusPokeDraw_DrawSystem(MusPokeDrawSys *sys) {
    MusicalMultiCellSprite_DrawSystem(sys->mcssSys, MusicalPokemonDraw_CellCallback);
}

MusPokeDraw *MusPokeDraw_AddPoke(MusPokeDrawSys *sys, MusicalPoke *musicalPokemon, BOOL withBack) {
    int i;
    int j;
    MusPokeDraw *poke;
    VecFx32 scale;
    MCSSLoadInfo info;

    for (i = 0; i < 8; i++) {
        if (sys->pokes[i].active == FALSE) {
            break;
        }
    }
    sys->pokes[i].active = TRUE;
    poke = &sys->pokes[i];
    MusicalPokemonDraw_GetLoadInfo(musicalPokemon, &info, FALSE);
    sys->pokes[i].front = MusicalMultiCellSprite_Add(sys->mcssSys, 0, 0, 0, &info, poke, FALSE);
    if (withBack == TRUE) {
        MusicalPokemonDraw_GetLoadInfo(musicalPokemon, &info, TRUE);
        sys->pokes[i].back = MusicalMultiCellSprite_Add(sys->mcssSys, 0, 0, 0, &info, poke, FALSE);
        MusicalMultiCellSprite_Hide(sys->pokes[i].back);
    } else {
        sys->pokes[i].back = NULL;
    }
    sys->pokes[i].isFront = TRUE;
    sys->pokes[i].mcss = sys->pokes[i].front;
    scale.x = FX32_CONST(16);
    scale.y = FX32_CONST(16);
    scale.z = FX32_ONE;
    for (j = 0; j < 9; j++) {
        sys->pokes[i].equips[j].valid = FALSE;
    }
    sys->pokes[i].markValid4 = FALSE;
    sys->pokes[i].markValid5 = FALSE;
    sys->pokes[i].markPosition4.x = 0;
    sys->pokes[i].markPosition4.y = 0;
    sys->pokes[i].markPosition4.z = 0;
    sys->pokes[i].markPosition5.x = 0;
    sys->pokes[i].markPosition5.y = 0;
    sys->pokes[i].markPosition5.z = 0;
    MusicalPokemonDraw_SetScale(&sys->pokes[i], &scale);
    MusicalMultiCellSprite_StopAnim(sys->pokes[i].mcss);
    return &sys->pokes[i];
}

void MusPokeDraw_DelPoke(MusPokeDrawSys *sys, MusPokeDraw *poke) {
    if (poke->back != NULL) {
        MusicalMultiCellSprite_Del(sys->mcssSys, poke->back);
    }
    MusicalMultiCellSprite_Del(sys->mcssSys, poke->front);
    poke->active = FALSE;
}

void MusPokeDraw_SetPosition(MusPokeDraw *poke, VecFx32 *pos) {
    MusicalMultiCellSprite_SetPosition(poke->mcss, pos);
}

void MusicalPokemonDraw_SetScale(MusPokeDraw *poke, VecFx32 *scale) {
    MusicalMultiCellSprite_SetScale(poke->mcss, scale);
}

void MusicalPokemonDraw_SetRotation(MusPokeDraw *poke, u16 rotation) {
    MusicalMultiCellSprite_SetRotation(poke->mcss, rotation);
}

void MusicalPokemonDraw_SetVisible(MusPokeDraw *poke, BOOL visible) {
    if (visible == TRUE) {
        MusicalMultiCellSprite_Show(poke->mcss);
    } else {
        MusicalMultiCellSprite_Hide(poke->mcss);
    }
}

BOOL MusicalPokemonDraw_IsVisible(MusPokeDraw *poke) {
    if (MusicalMultiCellSprite_IsHidden(poke->mcss) == TRUE) {
        return FALSE;
    }
    return TRUE;
}

void MusicalPokemonDraw_StartAnim(MusPokeDraw *poke) {
    MusicalMultiCellSprite_StartAnim(poke->front);
    if (poke->back != NULL) {
        MusicalMultiCellSprite_StartAnim(poke->back);
    }
}

void MusicalPokemonDraw_StopAnim(MusPokeDraw *poke) {
    MusicalMultiCellSprite_StopAnim(poke->front);
    if (poke->back != NULL) {
        MusicalMultiCellSprite_StopAnim(poke->back);
    }
}

void MusicalPokemonDraw_ChangeAnim(MusPokeDraw *poke, u16 anime) {
    MusicalMultiCellSprite_ChangeAnim(poke->mcss, anime);
}

void MusicalPokemonDraw_TurnAround(MusPokeDraw *poke) {
    if (poke->isFront == TRUE) {
        MusicalMultiCellSprite_CopyState(poke->front, poke->back);
        poke->mcss = poke->back;
        poke->isFront = FALSE;
        MusicalMultiCellSprite_Hide(poke->front);
    } else {
        MusicalMultiCellSprite_CopyState(poke->back, poke->front);
        poke->mcss = poke->front;
        poke->isFront = TRUE;
        MusicalMultiCellSprite_Hide(poke->back);
    }
}

void MusicalPokemonDraw_SetFront(MusPokeDraw *poke, BOOL front) {
    if (front != poke->isFront) {
        MusicalPokemonDraw_TurnAround(poke);
    }
}

void MusicalPokemonDraw_SetFlip(MusPokeDraw *poke, BOOL flip) {
    if (flip == TRUE) {
        MusicalMultiCellSprite_SetFlip(poke->mcss);
    } else {
        MusicalMultiCellSprite_ResetFlip(poke->mcss);
    }
}

void MusPokeDraw_SetTexBase(MusPokeDrawSys *sys, u32 base) {
    MusicalMultiCellSprite_SetTexBase(sys->mcssSys, base);
}

void MusPokeDraw_SetPlttBase(MusPokeDrawSys *sys, u32 base) {
    MusicalMultiCellSprite_SetPlttBase(sys->mcssSys, base);
}

MusPokeDrawEquipPos *MusPokeDraw_GetEquipPos(MusPokeDraw *poke, int pos) {
    return &poke->equips[pos];
}

VecFx32 *MusPokeDraw_GetMarkPos4(MusPokeDraw *poke) {
    return &poke->markPosition4;
}

VecFx32 *MusicalPokemonDraw_GetMarkPosition5(MusPokeDraw *poke) {
    return &poke->markPosition5;
}

static void MusicalPokemonDraw_CellCallback(u32 kind, MusicalMultiCellSpriteCellInfo *info, void *work) {
    MusPokeDraw *poke = work;

    if (kind >= MUSICAL_POKEMON_DRAW_CELL_EQUIP) {
        MusicalPokemonDrawEquipNumber pos = kind - MUSICAL_POKEMON_DRAW_CELL_EQUIP;

        poke->equips[pos].valid = TRUE;
        poke->equips[pos].info.pos = info->pos;
        poke->equips[pos].info.offset = info->offset;
        poke->equips[pos].info.rotation = info->rotation;
        poke->equips[pos].info.cellRotation = info->cellRotation;
        poke->equips[pos].info.scale = info->scale;
        poke->equips[pos].info.center = info->center;
    } else if (kind == MUSICAL_POKEMON_DRAW_CELL_MARK4) {
        fx32 x = info->offset.x;
        fx32 y = info->offset.y;

        poke->markPosition4.x = x;
        poke->markPosition4.y = y;
        poke->markPosition4.z = 0;
        poke->markValid4 = TRUE;
    } else if (kind == MUSICAL_POKEMON_DRAW_CELL_MARK5) {
        fx32 x = info->offset.x;
        fx32 y = info->offset.y;

        poke->markPosition5.x = x;
        poke->markPosition5.y = y;
        poke->markPosition5.z = 0;
        poke->markValid5 = TRUE;
    }
}

static void MusicalPokemonDraw_GetLoadInfo(MusicalPoke *musicalPokemon, MCSSLoadInfo *info, BOOL back) {
    u32 species;
    u32 sex;
    u32 form;
    u8 rare;
    u32 dir;

    PokeParty_ToBoxPkm(musicalPokemon->pkm);
    species = musicalPokemon->species;
    form = PML_PkmSanitizeForme(species, musicalPokemon->form);
    sex = musicalPokemon->sex;
    rare = musicalPokemon->rare;
    dir = POKEGRA_DIR_FRONT;
    form = PML_PkmGetSpriteForme(musicalPokemon->species, form);
    if (back == TRUE) {
        dir = POKEGRA_DIR_BACK;
    }
    info->arcId = ARCID_MUSICAL_POKEGRA;
    info->character = MusicalMultiCellSprite_GetCharacterDataNumber(info->arcId, species, form, sex, rare, dir, FALSE);
    info->palette = MusicalMultiCellSprite_GetPaletteDataNumber(info->arcId, species, form, sex, rare, dir, FALSE);
    info->cells = MusicalMultiCellSprite_GetCellsDataNumber(info->arcId, species, form, sex, rare, dir, FALSE);
    info->cellAnime = MusicalMultiCellSprite_GetCellAnimDataNumber(info->arcId, species, form, sex, rare, dir, FALSE);
    info->multiCells =
        MusicalMultiCellSprite_GetMultiCellsDataNumber(info->arcId, species, form, sex, rare, dir, FALSE);
    info->multiCellAnime =
        MusicalMultiCellSprite_GetMultiCellAnimDataNumber(info->arcId, species, form, sex, rare, dir, FALSE);
    info->bin = MusicalMultiCellSprite_GetBinFileDataNumber(info->arcId, species, form, sex, rare, dir, FALSE);
    // This renderer uses the shared loader word as personality, unlike the standard MULTI_CELL_SPRITE heap selector.
    info->unk20 = musicalPokemon->personality;
}
