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
static void MusicalPokemonDraw_GetLoadInfo(MusicalPokemon *musicalPokemon, MultiCellSpriteLoadInfo *info, BOOL back);

MusicalPokemonDrawSystem *MusicalPokemonDraw_InitSystem(HeapID heapId) {
    int i;
    MusicalPokemonDrawSystem *sys =
        GFL_HeapAllocate(heapId, sizeof(MusicalPokemonDrawSystem), FALSE, "mus_poke_draw.c", 77);

    sys->heapId = heapId;
    sys->multiCellSpriteSystem = MusicalMultiCellSprite_InitSystem(8, heapId);
    for (i = 0; i < 8; i++) {
        sys->pokes[i].active = FALSE;
    }
    MusicalMultiCellSprite_SetOrthoMode(sys->multiCellSpriteSystem);
    return sys;
}

void MusicalPokemonDraw_TermSystem(MusicalPokemonDrawSystem *sys) {
    int i;

    for (i = 0; i < 8; i++) {
        if (sys->pokes[i].active == TRUE) {
            MusicalPokemonDraw_DelPokemon(sys, &sys->pokes[i]);
        }
    }
    MusicalMultiCellSprite_TermSystem(sys->multiCellSpriteSystem);
    GFL_HeapFree(sys);
}

void MusicalPokemonDraw_UpdateSystem(MusicalPokemonDrawSystem *sys) {
    MusicalMultiCellSprite_UpdateSystem(sys->multiCellSpriteSystem);
}

void MusicalPokemonDraw_DrawSystem(MusicalPokemonDrawSystem *sys) {
    MusicalMultiCellSprite_DrawSystem(sys->multiCellSpriteSystem, MusicalPokemonDraw_CellCallback);
}

MusicalPokemonDraw *MusicalPokemonDraw_AddPokemon(MusicalPokemonDrawSystem *sys, MusicalPokemon *musicalPokemon,
                                                  BOOL withBack) {
    int i;
    int j;
    MusicalPokemonDraw *pokemon;
    VecFx32 scale;
    MultiCellSpriteLoadInfo info;

    for (i = 0; i < 8; i++) {
        if (sys->pokes[i].active == FALSE) {
            break;
        }
    }
    sys->pokes[i].active = TRUE;
    pokemon = &sys->pokes[i];
    MusicalPokemonDraw_GetLoadInfo(musicalPokemon, &info, FALSE);
    sys->pokes[i].front = MusicalMultiCellSprite_Add(sys->multiCellSpriteSystem, 0, 0, 0, &info, pokemon, FALSE);
    if (withBack == TRUE) {
        MusicalPokemonDraw_GetLoadInfo(musicalPokemon, &info, TRUE);
        sys->pokes[i].back = MusicalMultiCellSprite_Add(sys->multiCellSpriteSystem, 0, 0, 0, &info, pokemon, FALSE);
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

void MusicalPokemonDraw_DelPokemon(MusicalPokemonDrawSystem *sys, MusicalPokemonDraw *pokemon) {
    if (pokemon->back != NULL) {
        MusicalMultiCellSprite_Del(sys->multiCellSpriteSystem, pokemon->back);
    }
    MusicalMultiCellSprite_Del(sys->multiCellSpriteSystem, pokemon->front);
    pokemon->active = FALSE;
}

void MusicalPokemonDraw_SetPosition(MusicalPokemonDraw *pokemon, VecFx32 *pos) {
    MusicalMultiCellSprite_SetPosition(pokemon->multiCellSprite, pos);
}

void MusicalPokemonDraw_SetScale(MusicalPokemonDraw *pokemon, VecFx32 *scale) {
    MusicalMultiCellSprite_SetScale(pokemon->multiCellSprite, scale);
}

void MusicalPokemonDraw_SetRotation(MusicalPokemonDraw *pokemon, u16 rotation) {
    MusicalMultiCellSprite_SetRotation(pokemon->multiCellSprite, rotation);
}

void MusicalPokemonDraw_SetVisible(MusicalPokemonDraw *pokemon, BOOL visible) {
    if (visible == TRUE) {
        MusicalMultiCellSprite_Show(pokemon->multiCellSprite);
    } else {
        MusicalMultiCellSprite_Hide(pokemon->multiCellSprite);
    }
}

BOOL MusicalPokemonDraw_IsVisible(MusicalPokemonDraw *pokemon) {
    if (MusicalMultiCellSprite_IsHidden(pokemon->multiCellSprite) == TRUE) {
        return FALSE;
    }
    return TRUE;
}

void MusicalPokemonDraw_StartAnim(MusicalPokemonDraw *pokemon) {
    MusicalMultiCellSprite_StartAnim(pokemon->front);
    if (pokemon->back != NULL) {
        MusicalMultiCellSprite_StartAnim(pokemon->back);
    }
}

void MusicalPokemonDraw_StopAnim(MusicalPokemonDraw *pokemon) {
    MusicalMultiCellSprite_StopAnim(pokemon->front);
    if (pokemon->back != NULL) {
        MusicalMultiCellSprite_StopAnim(pokemon->back);
    }
}

void MusicalPokemonDraw_ChangeAnim(MusicalPokemonDraw *pokemon, u16 anim) {
    MusicalMultiCellSprite_ChangeAnim(pokemon->multiCellSprite, anim);
}

void MusicalPokemonDraw_TurnAround(MusicalPokemonDraw *pokemon) {
    if (pokemon->isFront == TRUE) {
        MusicalMultiCellSprite_CopyState(pokemon->front, pokemon->back);
        pokemon->multiCellSprite = pokemon->back;
        pokemon->isFront = FALSE;
        MusicalMultiCellSprite_Hide(pokemon->front);
    } else {
        MusicalMultiCellSprite_CopyState(pokemon->back, pokemon->front);
        pokemon->multiCellSprite = pokemon->front;
        pokemon->isFront = TRUE;
        MusicalMultiCellSprite_Hide(pokemon->back);
    }
}

void MusicalPokemonDraw_SetFront(MusicalPokemonDraw *pokemon, BOOL front) {
    if (front != pokemon->isFront) {
        MusicalPokemonDraw_TurnAround(pokemon);
    }
}

void MusicalPokemonDraw_SetFlip(MusicalPokemonDraw *pokemon, BOOL flip) {
    if (flip == TRUE) {
        MusicalMultiCellSprite_SetFlip(pokemon->multiCellSprite);
    } else {
        MusicalMultiCellSprite_ResetFlip(pokemon->multiCellSprite);
    }
}

void MusicalPokemonDraw_SetTexBase(MusicalPokemonDrawSystem *sys, u32 base) {
    MusicalMultiCellSprite_SetTexBase(sys->multiCellSpriteSystem, base);
}

void MusicalPokemonDraw_SetPlttBase(MusicalPokemonDrawSystem *sys, u32 base) {
    MusicalMultiCellSprite_SetPlttBase(sys->multiCellSpriteSystem, base);
}

MusicalPokemonDrawEquipPosition *MusicalPokemonDraw_GetEquipPosition(MusicalPokemonDraw *pokemon, int pos) {
    return &pokemon->equips[pos];
}

VecFx32 *MusicalPokemonDraw_GetMarkPosition4(MusicalPokemonDraw *pokemon) {
    return &pokemon->markPosition4;
}

VecFx32 *MusicalPokemonDraw_GetMarkPosition5(MusicalPokemonDraw *pokemon) {
    return &pokemon->markPosition5;
}

static void MusicalPokemonDraw_CellCallback(u32 kind, MusicalMultiCellSpriteCellInfo *info, void *work) {
    MusicalPokemonDraw *pokemon = work;

    if (kind >= MUSICAL_POKEMON_DRAW_CELL_EQUIP) {
        MusicalPokemonDrawEquipNumber pos = kind - MUSICAL_POKEMON_DRAW_CELL_EQUIP;

        pokemon->equips[pos].valid = TRUE;
        pokemon->equips[pos].info.pos = info->pos;
        pokemon->equips[pos].info.offset = info->offset;
        pokemon->equips[pos].info.rotation = info->rotation;
        pokemon->equips[pos].info.cellRotation = info->cellRotation;
        pokemon->equips[pos].info.scale = info->scale;
        pokemon->equips[pos].info.center = info->center;
    } else if (kind == MUSICAL_POKEMON_DRAW_CELL_MARK4) {
        fx32 x = info->offset.x;
        fx32 y = info->offset.y;

        pokemon->markPosition4.x = x;
        pokemon->markPosition4.y = y;
        pokemon->markPosition4.z = 0;
        pokemon->markValid4 = TRUE;
    } else if (kind == MUSICAL_POKEMON_DRAW_CELL_MARK5) {
        fx32 x = info->offset.x;
        fx32 y = info->offset.y;

        pokemon->markPosition5.x = x;
        pokemon->markPosition5.y = y;
        pokemon->markPosition5.z = 0;
        pokemon->markValid5 = TRUE;
    }
}

static void MusicalPokemonDraw_GetLoadInfo(MusicalPokemon *musicalPokemon, MultiCellSpriteLoadInfo *info, BOOL back) {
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
    info->cellAnim = MusicalMultiCellSprite_GetCellAnimDataNumber(info->arcId, species, form, sex, rare, dir, FALSE);
    info->multiCells =
        MusicalMultiCellSprite_GetMultiCellsDataNumber(info->arcId, species, form, sex, rare, dir, FALSE);
    info->multiCellAnim =
        MusicalMultiCellSprite_GetMultiCellAnimDataNumber(info->arcId, species, form, sex, rare, dir, FALSE);
    info->bin = MusicalMultiCellSprite_GetBinFileDataNumber(info->arcId, species, form, sex, rare, dir, FALSE);
    // This renderer uses the shared loader word as personality, unlike the standard MULTI_CELL_SPRITE heap selector.
    info->unk20 = musicalPokemon->personality;
}
