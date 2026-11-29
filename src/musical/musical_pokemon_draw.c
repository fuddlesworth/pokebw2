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
static void MusicalPokemonDraw_GetLoadInfo(MusicalPoke *musicalPokemon, MultiCellSpriteLoadInfo *info, BOOL back);

MusPokeDrawSys *MusicalPokemonDraw_InitSystem(HeapID heapId) {
    int i;
    MusPokeDrawSys *sys = GFL_HeapAllocate(heapId, sizeof(MusPokeDrawSys), FALSE, "mus_poke_draw.c", 77);

    sys->heapId = heapId;
    sys->multiCellSpriteSystem = MusicalMultiCellSprite_InitSystem(8, heapId);
    for (i = 0; i < 8; i++) {
        sys->pokes[i].active = FALSE;
    }
    MusicalMultiCellSprite_SetOrthoMode(sys->multiCellSpriteSystem);
    return sys;
}

void MusicalPokemonDraw_TermSystem(MusPokeDrawSys *sys) {
    int i;

    for (i = 0; i < 8; i++) {
        if (sys->pokes[i].active == TRUE) {
            MusicalPokemonDraw_DelPokemon(sys, &sys->pokes[i]);
        }
    }
    MusicalMultiCellSprite_TermSystem(sys->multiCellSpriteSystem);
    GFL_HeapFree(sys);
}

void MusicalPokemonDraw_UpdateSystem(MusPokeDrawSys *sys) {
    MusicalMultiCellSprite_UpdateSystem(sys->multiCellSpriteSystem);
}

void MusicalPokemonDraw_DrawSystem(MusPokeDrawSys *sys) {
    MusicalMultiCellSprite_DrawSystem(sys->multiCellSpriteSystem, MusicalPokemonDraw_CellCallback);
}

MusicalPokemonDraw *MusicalPokemonDraw_AddPokemon(MusPokeDrawSys *sys, MusicalPoke *musicalPokemon, BOOL withBack) {
    int i;
    int j;
    MusicalPokemonDraw *poke;
    VecFx32 scale;
    MultiCellSpriteLoadInfo info;

    for (i = 0; i < 8; i++) {
        if (sys->pokes[i].active == FALSE) {
            break;
        }
    }
    sys->pokes[i].active = TRUE;
    poke = &sys->pokes[i];
    MusicalPokemonDraw_GetLoadInfo(musicalPokemon, &info, FALSE);
    sys->pokes[i].front = MusicalMultiCellSprite_Add(sys->multiCellSpriteSystem, 0, 0, 0, &info, poke, FALSE);
    if (withBack == TRUE) {
        MusicalPokemonDraw_GetLoadInfo(musicalPokemon, &info, TRUE);
        sys->pokes[i].back = MusicalMultiCellSprite_Add(sys->multiCellSpriteSystem, 0, 0, 0, &info, poke, FALSE);
        MusicalMultiCellSprite_Hide(sys->pokes[i].back);
    } else {
        sys->pokes[i].back = NULL;
    }
    sys->pokes[i].isFront = TRUE;
    sys->pokes[i].multiCellSprite = sys->pokes[i].front;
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
    MusicalMultiCellSprite_StopAnim(sys->pokes[i].multiCellSprite);
    return &sys->pokes[i];
}

void MusicalPokemonDraw_DelPokemon(MusPokeDrawSys *sys, MusicalPokemonDraw *poke) {
    if (poke->back != NULL) {
        MusicalMultiCellSprite_Del(sys->multiCellSpriteSystem, poke->back);
    }
    MusicalMultiCellSprite_Del(sys->multiCellSpriteSystem, poke->front);
    poke->active = FALSE;
}

void MusicalPokemonDraw_SetPosition(MusicalPokemonDraw *poke, VecFx32 *pos) {
    MusicalMultiCellSprite_SetPosition(poke->multiCellSprite, pos);
}

void MusicalPokemonDraw_SetScale(MusicalPokemonDraw *poke, VecFx32 *scale) {
    MusicalMultiCellSprite_SetScale(poke->multiCellSprite, scale);
}

void MusicalPokemonDraw_SetRotation(MusicalPokemonDraw *poke, u16 rotation) {
    MusicalMultiCellSprite_SetRotation(poke->multiCellSprite, rotation);
}

void MusicalPokemonDraw_SetVisible(MusicalPokemonDraw *poke, BOOL visible) {
    if (visible == TRUE) {
        MusicalMultiCellSprite_Show(poke->multiCellSprite);
    } else {
        MusicalMultiCellSprite_Hide(poke->multiCellSprite);
    }
}

BOOL MusicalPokemonDraw_IsVisible(MusicalPokemonDraw *poke) {
    if (MusicalMultiCellSprite_IsHidden(poke->multiCellSprite) == TRUE) {
        return FALSE;
    }
    return TRUE;
}

void MusicalPokemonDraw_StartAnim(MusicalPokemonDraw *poke) {
    MusicalMultiCellSprite_StartAnim(poke->front);
    if (poke->back != NULL) {
        MusicalMultiCellSprite_StartAnim(poke->back);
    }
}

void MusicalPokemonDraw_StopAnim(MusicalPokemonDraw *poke) {
    MusicalMultiCellSprite_StopAnim(poke->front);
    if (poke->back != NULL) {
        MusicalMultiCellSprite_StopAnim(poke->back);
    }
}

void MusicalPokemonDraw_ChangeAnim(MusicalPokemonDraw *poke, u16 anime) {
    MusicalMultiCellSprite_ChangeAnim(poke->multiCellSprite, anime);
}

void MusicalPokemonDraw_TurnAround(MusicalPokemonDraw *poke) {
    if (poke->isFront == TRUE) {
        MusicalMultiCellSprite_CopyState(poke->front, poke->back);
        poke->multiCellSprite = poke->back;
        poke->isFront = FALSE;
        MusicalMultiCellSprite_Hide(poke->front);
    } else {
        MusicalMultiCellSprite_CopyState(poke->back, poke->front);
        poke->multiCellSprite = poke->front;
        poke->isFront = TRUE;
        MusicalMultiCellSprite_Hide(poke->back);
    }
}

void MusicalPokemonDraw_SetFront(MusicalPokemonDraw *poke, BOOL front) {
    if (front != poke->isFront) {
        MusicalPokemonDraw_TurnAround(poke);
    }
}

void MusicalPokemonDraw_SetFlip(MusicalPokemonDraw *poke, BOOL flip) {
    if (flip == TRUE) {
        MusicalMultiCellSprite_SetFlip(poke->multiCellSprite);
    } else {
        MusicalMultiCellSprite_ResetFlip(poke->multiCellSprite);
    }
}

void MusicalPokemonDraw_SetTexBase(MusPokeDrawSys *sys, u32 base) {
    MusicalMultiCellSprite_SetTexBase(sys->multiCellSpriteSystem, base);
}

void MusicalPokemonDraw_SetPlttBase(MusPokeDrawSys *sys, u32 base) {
    MusicalMultiCellSprite_SetPlttBase(sys->multiCellSpriteSystem, base);
}

MusicalPokemonDrawEquipPosition *MusicalPokemonDraw_GetEquipPosition(MusicalPokemonDraw *poke, int pos) {
    return &poke->equips[pos];
}

VecFx32 *MusicalPokemonDraw_GetMarkPosition4(MusicalPokemonDraw *poke) {
    return &poke->markPosition4;
}

VecFx32 *MusicalPokemonDraw_GetMarkPosition5(MusicalPokemonDraw *poke) {
    return &poke->markPosition5;
}

static void MusicalPokemonDraw_CellCallback(u32 kind, MusicalMultiCellSpriteCellInfo *info, void *work) {
    MusicalPokemonDraw *poke = work;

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

static void MusicalPokemonDraw_GetLoadInfo(MusicalPoke *musicalPokemon, MultiCellSpriteLoadInfo *info, BOOL back) {
    u32 species;
    u32 sex;
    u32 form;
    u8 rare;
    u32 dir;

    PokemonParty_ToBoxPkm(musicalPokemon->pkm);
    species = musicalPokemon->species;
    form = PML_PkmSanitizeForme(species, musicalPokemon->form);
    sex = musicalPokemon->sex;
    rare = musicalPokemon->rare;
    dir = POKEMON_GRAPHIC_DIRECTION_FRONT;
    form = PML_PkmGetSpriteForme(musicalPokemon->species, form);
    if (back == TRUE) {
        dir = POKEMON_GRAPHIC_DIRECTION_BACK;
    }
    info->arcId = ARCID_MUSICAL_POKEGRA;
    info->character = MusicalMultiCellSprite_GetCharacterDataNumber(info->arcId, species, form, sex, rare, dir, FALSE);
    info->palette = MusicalMultiCellSprite_GetPaletteDataNumber(info->arcId, species, form, sex, rare, dir, FALSE);
    info->cells = MusicalMultiCellSprite_GetCellsDataNumber(info->arcId, species, form, sex, rare, dir, FALSE);
    info->cellAnime = MusicalMultiCellSprite_GetCellAnimDataNumber(info->arcId, species, form, sex, rare, dir, FALSE);
    info->multiCells =
        MusicalMultiCellSprite_GetMultiCellsDataNumber(info->arcId, species, form, sex, rare, dir, FALSE);
    info->multiCellAnim =
        MusicalMultiCellSprite_GetMultiCellAnimDataNumber(info->arcId, species, form, sex, rare, dir, FALSE);
    info->bin = MusicalMultiCellSprite_GetBinFileDataNumber(info->arcId, species, form, sex, rare, dir, FALSE);
    // This renderer uses the shared loader word as personality, unlike the standard MULTI_CELL_SPRITE heap selector.
    info->unk20 = musicalPokemon->personality;
}
