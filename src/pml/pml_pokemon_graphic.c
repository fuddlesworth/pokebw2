// The ROM names this file pokegra.c.
#include "types.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "constants/species.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "pml/pml_pokemon_graphic.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_pokemon_personal.h"
#include "pml/pml_trainer_tool.h"
#include "system/ui/ui_app_menu_common.h"

// The files of Pokémon and trainer sprites, and loading them as cell actor resources. Named after the file name its
// allocations give. Names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0), except PokeGra_*, TrGra_*,
// MakeTrainerGraphicArcHandle, LoadSingleCellSpindaGraphicsByBoxData, the data and the constants

// Each species' files in ARCID_POKEGRA: the front's, then the back's, then the normal and the shiny palette
// The female files are + 1, the back's + 1 to 8 and the shiny palette + 1
enum {
    POKEMON_GRAPHIC_FILE_SINGLE_CELL_CHARS,
    POKEMON_GRAPHIC_FILE_CHARS = 2,
    POKEMON_GRAPHIC_FILE_CELLS = 4,
    POKEMON_GRAPHIC_FILE_CELL_ANIMS,
    POKEMON_GRAPHIC_FILE_MULTI_CELLS,
    POKEMON_GRAPHIC_FILE_MULTI_CELL_ANIMS,
    POKEMON_GRAPHIC_FILE_BIN,
    POKEMON_GRAPHIC_FILE_BACK,
    POKEMON_GRAPHIC_FILE_PALETTE = 18,
};
#define POKEMON_GRAPHIC_FILE_COUNT 20

// The sprites after the species': an egg's and a Manaphy egg's, then the forms' with sprites of their own, then the
// palettes (normal and shiny) of the forms that only change the palette
#define POKEMON_GRAPHIC_EGG 683
#define POKEMON_GRAPHIC_FORM_FILES 0x3584
#define POKEMON_GRAPHIC_FORM_PALETTES 0x3ab9

// The size of a single-cell sprite's characters, 96 by 96 pixels
#define POKEMON_GRAPHIC_CHARS_SIZE 0x1200

// Each trainer class's files in the trainer sprite archives
enum {
    TRGRA_FILE_CHARS_1,
    TRGRA_FILE_CHARS_2,
    TRGRA_FILE_CELLS,
    TRGRA_FILE_CELL_ANIMS,
    TRGRA_FILE_MULTI_CELLS,
    TRGRA_FILE_MULTI_CELL_ANIMS,
    TRGRA_FILE_BIN,
    TRGRA_FILE_PALETTE,
    TRGRA_FILE_COUNT,
};

static void PokemonGraphic_ImageToCellChars(NNSG2dCharacterData *chars, HeapID heapId);
static void PokemonGraphic_DrawSpindaSpots(NNSG2dCharacterData *chars, u32 personality);
static void GetPokemonDataIDBase(u32 arcId, int species, int form, u32 sex, BOOL rare, u32 dir, BOOL egg, u32 *base,
                                 u32 *directionOffset, u32 *sexOffset, u32 *rareOffset, u32 *formPalette,
                                 BOOL singleCell);
static u32 GetTrainerSpriteCharacter1DataID(u32 trainerClass, u32 flags);
static void *LoadSingleCellSpindaGraphics(NNSG2dCharacterData **chars, u32 species, u32 form, u32 sex, BOOL rare,
                                          u32 dir, BOOL egg, u32 personality, HeapID heapId);

// The pixels of Spinda's four spots, relative to the spot's place in the sprite, which the personality moves
static const SpindaSpotPixel sSpindaSpot1[] = {
    { 0x0b, 0x07 }, { 0x0c, 0x07 }, { 0x0d, 0x07 }, { 0x0e, 0x07 }, { 0x0a, 0x08 }, { 0x0b, 0x08 }, { 0x0c, 0x08 },
    { 0x0d, 0x08 }, { 0x0e, 0x08 }, { 0x0f, 0x08 }, { 0x09, 0x09 }, { 0x0a, 0x09 }, { 0x0b, 0x09 }, { 0x0c, 0x09 },
    { 0x0d, 0x09 }, { 0x0e, 0x09 }, { 0x0f, 0x09 }, { 0x10, 0x09 }, { 0x09, 0x0a }, { 0x0a, 0x0a }, { 0x0b, 0x0a },
    { 0x0c, 0x0a }, { 0x0d, 0x0a }, { 0x0e, 0x0a }, { 0x0f, 0x0a }, { 0x10, 0x0a }, { 0x09, 0x0b }, { 0x0a, 0x0b },
    { 0x0b, 0x0b }, { 0x0c, 0x0b }, { 0x0d, 0x0b }, { 0x0e, 0x0b }, { 0x0f, 0x0b }, { 0x10, 0x0b }, { 0x09, 0x0c },
    { 0x0a, 0x0c }, { 0x0b, 0x0c }, { 0x0c, 0x0c }, { 0x0d, 0x0c }, { 0x0e, 0x0c }, { 0x0f, 0x0c }, { 0x10, 0x0c },
    { 0x0a, 0x0d }, { 0x0b, 0x0d }, { 0x0c, 0x0d }, { 0x0d, 0x0d }, { 0x0e, 0x0d }, { 0x0f, 0x0d }, { 0x0b, 0x0e },
    { 0x0c, 0x0e }, { 0x0d, 0x0e }, { 0x0e, 0x0e }, { 0xff, 0xff },
};

static const SpindaSpotPixel sSpindaSpot2[] = {
    { 0x23, 0x09 }, { 0x24, 0x09 }, { 0x25, 0x09 }, { 0x26, 0x09 }, { 0x22, 0x0a }, { 0x23, 0x0a }, { 0x24, 0x0a },
    { 0x25, 0x0a }, { 0x26, 0x0a }, { 0x27, 0x0a }, { 0x21, 0x0b }, { 0x22, 0x0b }, { 0x23, 0x0b }, { 0x24, 0x0b },
    { 0x25, 0x0b }, { 0x26, 0x0b }, { 0x27, 0x0b }, { 0x28, 0x0b }, { 0x21, 0x0c }, { 0x22, 0x0c }, { 0x23, 0x0c },
    { 0x24, 0x0c }, { 0x25, 0x0c }, { 0x26, 0x0c }, { 0x27, 0x0c }, { 0x28, 0x0c }, { 0x21, 0x0d }, { 0x22, 0x0d },
    { 0x23, 0x0d }, { 0x24, 0x0d }, { 0x25, 0x0d }, { 0x26, 0x0d }, { 0x27, 0x0d }, { 0x28, 0x0d }, { 0x21, 0x0e },
    { 0x22, 0x0e }, { 0x23, 0x0e }, { 0x24, 0x0e }, { 0x25, 0x0e }, { 0x26, 0x0e }, { 0x27, 0x0e }, { 0x28, 0x0e },
    { 0x22, 0x0f }, { 0x23, 0x0f }, { 0x24, 0x0f }, { 0x25, 0x0f }, { 0x26, 0x0f }, { 0x27, 0x0f }, { 0x23, 0x10 },
    { 0x24, 0x10 }, { 0x25, 0x10 }, { 0x26, 0x10 }, { 0xff, 0xff },
};

static const SpindaSpotPixel sSpindaSpot3[] = {
    { 0x0e, 0x19 }, { 0x0f, 0x19 }, { 0x10, 0x19 }, { 0x0d, 0x1a }, { 0x0e, 0x1a }, { 0x0f, 0x1a }, { 0x10, 0x1a },
    { 0x11, 0x1a }, { 0x0c, 0x1b }, { 0x0d, 0x1b }, { 0x0e, 0x1b }, { 0x0f, 0x1b }, { 0x10, 0x1b }, { 0x11, 0x1b },
    { 0x12, 0x1b }, { 0x0c, 0x1c }, { 0x0d, 0x1c }, { 0x0e, 0x1c }, { 0x0f, 0x1c }, { 0x10, 0x1c }, { 0x11, 0x1c },
    { 0x12, 0x1c }, { 0x0c, 0x1d }, { 0x0d, 0x1d }, { 0x0e, 0x1d }, { 0x0f, 0x1d }, { 0x10, 0x1d }, { 0x11, 0x1d },
    { 0x12, 0x1d }, { 0x0c, 0x1e }, { 0x0d, 0x1e }, { 0x0e, 0x1e }, { 0x0f, 0x1e }, { 0x10, 0x1e }, { 0x11, 0x1e },
    { 0x12, 0x1e }, { 0x0c, 0x1f }, { 0x0d, 0x1f }, { 0x0e, 0x1f }, { 0x0f, 0x1f }, { 0x10, 0x1f }, { 0x11, 0x1f },
    { 0x12, 0x1f }, { 0x0d, 0x20 }, { 0x0e, 0x20 }, { 0x0f, 0x20 }, { 0x10, 0x20 }, { 0x11, 0x20 }, { 0x0e, 0x21 },
    { 0x0f, 0x21 }, { 0x10, 0x21 }, { 0xff, 0xff },
};

static const SpindaSpotPixel sSpindaSpot4[] = {
    { 0x1b, 0x19 }, { 0x1c, 0x19 }, { 0x1d, 0x19 }, { 0x19, 0x1a }, { 0x1a, 0x1a }, { 0x1b, 0x1a }, { 0x1c, 0x1a },
    { 0x1d, 0x1a }, { 0x1e, 0x1a }, { 0x1f, 0x1a }, { 0x18, 0x1b }, { 0x19, 0x1b }, { 0x1a, 0x1b }, { 0x1b, 0x1b },
    { 0x1c, 0x1b }, { 0x1d, 0x1b }, { 0x1e, 0x1b }, { 0x1f, 0x1b }, { 0x20, 0x1b }, { 0x18, 0x1c }, { 0x19, 0x1c },
    { 0x1a, 0x1c }, { 0x1b, 0x1c }, { 0x1c, 0x1c }, { 0x1d, 0x1c }, { 0x1e, 0x1c }, { 0x1f, 0x1c }, { 0x20, 0x1c },
    { 0x18, 0x1d }, { 0x19, 0x1d }, { 0x1a, 0x1d }, { 0x1b, 0x1d }, { 0x1c, 0x1d }, { 0x1d, 0x1d }, { 0x1e, 0x1d },
    { 0x1f, 0x1d }, { 0x20, 0x1d }, { 0x18, 0x1e }, { 0x19, 0x1e }, { 0x1a, 0x1e }, { 0x1b, 0x1e }, { 0x1c, 0x1e },
    { 0x1d, 0x1e }, { 0x1e, 0x1e }, { 0x1f, 0x1e }, { 0x20, 0x1e }, { 0x18, 0x1f }, { 0x19, 0x1f }, { 0x1a, 0x1f },
    { 0x1b, 0x1f }, { 0x1c, 0x1f }, { 0x1d, 0x1f }, { 0x1e, 0x1f }, { 0x1f, 0x1f }, { 0x20, 0x1f }, { 0x18, 0x20 },
    { 0x19, 0x20 }, { 0x1a, 0x20 }, { 0x1b, 0x20 }, { 0x1c, 0x20 }, { 0x1d, 0x20 }, { 0x1e, 0x20 }, { 0x1f, 0x20 },
    { 0x20, 0x20 }, { 0x19, 0x21 }, { 0x1a, 0x21 }, { 0x1b, 0x21 }, { 0x1c, 0x21 }, { 0x1d, 0x21 }, { 0x1e, 0x21 },
    { 0x1f, 0x21 }, { 0x1b, 0x22 }, { 0x1c, 0x22 }, { 0x1d, 0x22 }, { 0xff, 0xff },
};

static const SpindaSpotPixel *sSpindaSpots[] = { sSpindaSpot1, sSpindaSpot2, sSpindaSpot3, sSpindaSpot4 };

u32 GetPokemonGraphicsARCID(void) {
    return ARCID_POKEGRA;
}

u32 GetPokemonSingleCellCharacterDataNumber(u32 arcId, u32 species, u32 form, u32 sex, BOOL rare, u32 dir, BOOL egg) {
    u32 base, directionOffset, sexOffset;

    GetPokemonDataIDBase(arcId, species, form, sex, rare, dir, egg, &base, &directionOffset, &sexOffset, NULL, NULL,
                         TRUE);
    return base + directionOffset + sexOffset;
}

u32 GetPokemonCharacterDataNumber(u32 arcId, u32 species, u32 form, u32 sex, BOOL rare, u32 dir, BOOL egg) {
    u32 base, directionOffset, sexOffset;

    GetPokemonDataIDBase(arcId, species, form, sex, rare, dir, egg, &base, &directionOffset, &sexOffset, NULL, NULL,
                         FALSE);
    return base + directionOffset + POKEMON_GRAPHIC_FILE_CHARS + sexOffset;
}

u32 GetPokemonPaletteDataNumber(u32 arcId, u32 species, u32 form, u32 sex, BOOL rare, u32 dir, BOOL egg) {
    u32 base, rareOffset;
    u32 formPalette = 0;

    GetPokemonDataIDBase(arcId, species, form, sex, rare, dir, egg, &base, NULL, NULL, &rareOffset, &formPalette,
                         FALSE);
    if (formPalette == 0) {
        formPalette = base + POKEMON_GRAPHIC_FILE_PALETTE + rareOffset;
    }
    return formPalette;
}

u32 GetPokemonCellsDataNumber(u32 arcId, u32 species, u32 form, u32 sex, BOOL rare, u32 dir, BOOL egg) {
    u32 base, directionOffset;

    GetPokemonDataIDBase(arcId, species, form, sex, rare, dir, egg, &base, &directionOffset, NULL, NULL, NULL, FALSE);
    return base + directionOffset + POKEMON_GRAPHIC_FILE_CELLS;
}

u32 GetPokemonCellAnimDataNumber(u32 arcId, u32 species, u32 form, u32 sex, BOOL rare, u32 dir, BOOL egg) {
    u32 base, directionOffset;

    GetPokemonDataIDBase(arcId, species, form, sex, rare, dir, egg, &base, &directionOffset, NULL, NULL, NULL, FALSE);
    return base + directionOffset + POKEMON_GRAPHIC_FILE_CELL_ANIMS;
}

u32 GetPokemonMultiCellsDataNumber(u32 arcId, u32 species, u32 form, u32 sex, BOOL rare, u32 dir, BOOL egg) {
    u32 base, directionOffset;

    GetPokemonDataIDBase(arcId, species, form, sex, rare, dir, egg, &base, &directionOffset, NULL, NULL, NULL, FALSE);
    return base + directionOffset + POKEMON_GRAPHIC_FILE_MULTI_CELLS;
}

u32 GetPokemonMultiCellAnimDataNumber(u32 arcId, u32 species, u32 form, u32 sex, BOOL rare, u32 dir, BOOL egg) {
    u32 base, directionOffset;

    GetPokemonDataIDBase(arcId, species, form, sex, rare, dir, egg, &base, &directionOffset, NULL, NULL, NULL, FALSE);
    return base + directionOffset + POKEMON_GRAPHIC_FILE_MULTI_CELL_ANIMS;
}

u32 GetPokemonBinFileDataNumber(u32 arcId, u32 species, u32 form, u32 sex, BOOL rare, u32 dir, BOOL egg) {
    u32 base, directionOffset;

    GetPokemonDataIDBase(arcId, species, form, sex, rare, dir, egg, &base, &directionOffset, NULL, NULL, NULL, FALSE);
    return base + directionOffset + POKEMON_GRAPHIC_FILE_BIN;
}

void PokemonGraphic_CellCharsToImage(NNSG2dCharacterData *chars, HeapID heapId) {
    u8 *raw = chars->pRawData;
    u8 *buf = GFL_HeapAllocate(HEAPID_TAIL(heapId), POKEMON_GRAPHIC_CHARS_SIZE, TRUE, "pokegra.c", 256);
    u32 offset;
    int i;

    MIi_CpuCopyFast(raw, buf, POKEMON_GRAPHIC_CHARS_SIZE);
    offset = 0;
    for (i = 0; i < 8; i++) {
        MIi_CpuCopyFast(buf + offset, raw + i * 0x180, 0x100);
        offset += 0x100;
    }
    for (i = 0; i < 8; i++) {
        MIi_CpuCopyFast(buf + offset, raw + (i * 12 + 8) * 32, 0x80);
        offset += 0x80;
    }
    for (i = 0; i < 4; i++) {
        MIi_CpuCopyFast(buf + offset, raw + (i * 0x180 + 0xc00), 0x100);
        offset += 0x100;
    }
    for (i = 0; i < 4; i++) {
        MIi_CpuCopyFast(buf + offset, raw + (i * 12 + 104) * 32, 0x80);
        offset += 0x80;
    }
    GFL_HeapFree(buf);
}

// Puts an image that PokemonGraphic_CellCharsToImage made back as the four OBJs' characters
static void PokemonGraphic_ImageToCellChars(NNSG2dCharacterData *chars, HeapID heapId) {
    u8 *raw = chars->pRawData;
    u8 *buf = GFL_HeapAllocate(HEAPID_TAIL(heapId), POKEMON_GRAPHIC_CHARS_SIZE, TRUE, "pokegra.c", 313);
    u32 offset;
    int i;

    MIi_CpuCopyFast(raw, buf, POKEMON_GRAPHIC_CHARS_SIZE);
    offset = 0;
    for (i = 0; i < 8; i++) {
        MIi_CpuCopyFast(buf + i * 0x180, raw + offset, 0x100);
        offset += 0x100;
    }
    for (i = 0; i < 8; i++) {
        MIi_CpuCopyFast(buf + (i * 12 + 8) * 32, raw + offset, 0x80);
        offset += 0x80;
    }
    for (i = 0; i < 4; i++) {
        MIi_CpuCopyFast(buf + (i * 0x180 + 0xc00), raw + offset, 0x100);
        offset += 0x100;
    }
    for (i = 0; i < 4; i++) {
        MIi_CpuCopyFast(buf + (i * 12 + 104) * 32, raw + offset, 0x80);
        offset += 0x80;
    }
    GFL_HeapFree(buf);
}

// Draws Spinda's spots on an image that PokemonGraphic_CellCharsToImage made, each moved by a byte of the personality:
// its low nibble across and its high nibble down, from -8 to 7 pixels. Only the pixels of the face's colors (1 to 3)
// are spotted
static void PokemonGraphic_DrawSpindaSpots(NNSG2dCharacterData *chars, u32 personality) {
    u8 *raw = chars->pRawData;
    int i, j;
    for (i = 0; i < 4; i++) {
        const SpindaSpotPixel *spot = sSpindaSpots[i];
        for (j = 0; spot[j].x != 0xff; j++) {
            int x = spot[j].x + 22 + ((personality & 0xf) - 8);
            int y = spot[j].y + 16 + (((personality & 0xf0) >> 4) - 8);
            int pos = ((x % 8) + (y % 8) * 8 + (x / 8 + (y / 8) * 12) * 64) / 2;

            if (x & 1) {
                if ((raw[pos] & 0xf0) >= 0x10 && (raw[pos] & 0xf0) <= 0x30) {
                    raw[pos] += 0x50;
                }
            } else {
                if ((raw[pos] & 0xf) >= 1 && (raw[pos] & 0xf) <= 3) {
                    raw[pos] += 5;
                }
            }
        }
        personality >>= 8;
    }
}

// The first file of the species' sprite, or of the form's, and the offsets of the direction's and the sex's files,
// which are the male's when the sex has none of its own. A form whose sprite is only a palette gives the palette's file
static void GetPokemonDataIDBase(u32 arcId, int species, int form, u32 sex, BOOL rare, u32 dir, BOOL egg, u32 *base,
                                 u32 *directionOffset, u32 *sexOffset, u32 *rareOffset, u32 *formPalette,
                                 BOOL singleCell) {
    u32 file = species * POKEMON_GRAPHIC_FILE_COUNT;
    u32 directionFile = dir == POKEMON_GRAPHIC_DIRECTION_FRONT ? 0 : POKEMON_GRAPHIC_FILE_BACK;
    u32 charsFile;

    if (singleCell) {
        charsFile = dir == POKEMON_GRAPHIC_DIRECTION_FRONT
                        ? POKEMON_GRAPHIC_FILE_SINGLE_CELL_CHARS
                        : POKEMON_GRAPHIC_FILE_BACK + POKEMON_GRAPHIC_FILE_SINGLE_CELL_CHARS;
    } else {
        charsFile = dir == POKEMON_GRAPHIC_DIRECTION_FRONT ? POKEMON_GRAPHIC_FILE_CHARS
                                                           : POKEMON_GRAPHIC_FILE_BACK + POKEMON_GRAPHIC_FILE_CHARS;
    }

    if (egg) {
        file = (POKEMON_GRAPHIC_EGG + (species == SPECIES_MANAPHY)) * POKEMON_GRAPHIC_FILE_COUNT;
    } else if (form != 0) {
        u32 spriteOffset = PML_PersonalGetParamSingle(species, 0, PERSONAL_FORM_SPRITE_OFFSET);
        u32 paletteForms = PML_PersonalGetParamSingle(species, 0, PERSONAL_PALETTE_FORMS);
        int formCount = PML_PersonalGetParamSingle(species, 0, PERSONAL_FORM_COUNT);

        if (form >= formCount) {
            form = 0;
        }
        if (paletteForms) {
            if (formPalette != NULL && form != 0) {
                *formPalette = POKEMON_GRAPHIC_FORM_PALETTES + (spriteOffset + form - 1) * 2 + rare;
            }
        } else if (form != 0) {
            file = POKEMON_GRAPHIC_FORM_FILES + (spriteOffset + form - 1) * POKEMON_GRAPHIC_FILE_COUNT;
        }
    } else if (species > SPECIES_EGG + 1) {
        // No sprites for the egg and the bad egg
        file = (species - 2) * POKEMON_GRAPHIC_FILE_COUNT;
    }

    switch (sex) {
    case GENDER_MALE:
        break;
    case GENDER_FEMALE:
        sex = GFL_ArcSystemGetDataLength(arcId, file + charsFile + 1) != 0 ? GENDER_FEMALE : GENDER_MALE;
        break;
    case GENDER_UNKNOWN:
        sex = GENDER_MALE;
        break;
    }

    if (base != NULL) {
        *base = file;
    }
    if (directionOffset != NULL) {
        *directionOffset = directionFile;
    }
    if (sexOffset != NULL) {
        *sexOffset = sex;
    }
    if (rareOffset != NULL) {
        *rareOffset = rare;
    }
}

u32 GetTrainerSpriteARCID(BOOL back) {
    if (back) {
        return ARCID_TRSPRITE_BACK;
    }
    return ARCID_TRSPRITE_FRONT;
}

static u32 GetTrainerSpriteCharacter1DataID(u32 trainerClass, u32 flags) {
    return GetTrainerSpriteBaseDataID(trainerClass, flags) * TRGRA_FILE_COUNT + TRGRA_FILE_CHARS_1;
}

u32 GetTrainerSpriteCharacter2DataID(u32 trainerClass, u32 flags) {
    return GetTrainerSpriteBaseDataID(trainerClass, flags) * TRGRA_FILE_COUNT + TRGRA_FILE_CHARS_2;
}

u32 GetTrainerSpritePaletteDataID(u32 trainerClass, u32 flags) {
    return GetTrainerSpriteBaseDataID(trainerClass, flags) * TRGRA_FILE_COUNT + TRGRA_FILE_PALETTE;
}

u32 GetTrainerSpriteCellDataID(u32 trainerClass, u32 flags) {
    return GetTrainerSpriteBaseDataID(trainerClass, flags) * TRGRA_FILE_COUNT + TRGRA_FILE_CELLS;
}

u32 GetTrainerSpriteCellAnimDataID(u32 trainerClass, u32 flags) {
    return GetTrainerSpriteBaseDataID(trainerClass, flags) * TRGRA_FILE_COUNT + TRGRA_FILE_CELL_ANIMS;
}

u32 GetTrainerSpriteMultiCellDataID(u32 trainerClass, u32 flags) {
    return GetTrainerSpriteBaseDataID(trainerClass, flags) * TRGRA_FILE_COUNT + TRGRA_FILE_MULTI_CELLS;
}

u32 GetTrainerSpriteMultiCellAnimDataID(u32 trainerClass, u32 flags) {
    return GetTrainerSpriteBaseDataID(trainerClass, flags) * TRGRA_FILE_COUNT + TRGRA_FILE_MULTI_CELL_ANIMS;
}

u32 GetTrainerSpriteBinDataID(u32 trainerClass, u32 flags) {
    return GetTrainerSpriteBaseDataID(trainerClass, flags) * TRGRA_FILE_COUNT + TRGRA_FILE_BIN;
}

void *LoadSingleCellSpindaGraphicsByBoxData(NNSG2dCharacterData **chars, BoxPkm *pkm, u32 dir, HeapID heapId) {
    u32 species = PML_PkmGetParam(pkm, PKM_PARAM_SPECIES, NULL);
    u32 form = PML_PkmGetParam(pkm, PKM_PARAM_FORM, NULL);
    u32 sex = PML_PkmGetParam(pkm, PKM_PARAM_SEX, NULL);
    BOOL rare = PML_PkmIsRare(pkm);
    BOOL egg = PML_PkmGetParam(pkm, PKM_PARAM_IS_EGG, NULL);
    u32 personality = PML_PkmGetParam(pkm, PKM_PARAM_PID, NULL);

    return LoadSingleCellSpindaGraphics(chars, species, form, sex, rare, dir, egg, personality, heapId);
}

// Loads a Pokémon's sprite as characters of one cell, and draws a Spinda's spots on them, returning the file to free
static void *LoadSingleCellSpindaGraphics(NNSG2dCharacterData **chars, u32 species, u32 form, u32 sex, BOOL rare,
                                          u32 dir, BOOL egg, u32 personality, HeapID heapId) {
    u32 fileId = GetPokemonSingleCellCharacterDataNumber(GetPokemonGraphicsARCID(), species, form, sex, rare, dir, egg);
    void *file = GFL_G2DIOReadOBJNCGR(GetPokemonGraphicsARCID(), fileId, TRUE, chars, heapId);

    if (species == SPECIES_SPINDA) {
        PokemonGraphic_CellCharsToImage(*chars, heapId);
        PokemonGraphic_DrawSpindaSpots(*chars, personality);
        PokemonGraphic_ImageToCellChars(*chars, heapId);
    }
    return file;
}

ArcTool *MakePokemonGraphicArcHandle(HeapID heapId) {
    return GFL_ArcSystemCreateFileHandle(GetPokemonGraphicsARCID(), heapId);
}

u32 PokemonGraphic_LoadCellActorPalette(ArcTool *arc, u32 species, u32 form, u32 sex, BOOL rare, u32 dir, BOOL egg,
                                        u32 vramType, u16 offset, HeapID heapId) {
    return CellActorSystem_LoadPlttRange(
        arc, GetPokemonPaletteDataNumber(GetPokemonGraphicsARCID(), species, form, sex, rare, dir, egg), vramType,
        offset, 0, 1, heapId);
}

u32 PokemonGraphic_LoadCellActorChars(ArcTool *arc, u32 species, u32 form, u32 sex, BOOL rare, u32 dir, BOOL egg,
                                      u32 personality, u32 vramType, HeapID heapId) {
    u32 chars = CellActorSystem_LoadChars(
        arc, GetPokemonSingleCellCharacterDataNumber(GetPokemonGraphicsARCID(), species, form, sex, rare, dir, egg),
        TRUE, vramType, heapId);

    if (species == SPECIES_SPINDA) {
        NNSG2dCharacterData *charData;
        void *file = LoadSingleCellSpindaGraphics(&charData, species, form, sex, rare, dir, egg, personality, heapId);

        CellActorSystem_ReplaceCharData(chars, charData);
        GFL_HeapFree(file);
    }
    return chars;
}

u32 PokemonGraphic_LoadCellActorCellAnims(u32 species, u32 form, u32 sex, BOOL rare, u32 dir, BOOL egg, u32 mapping,
                                          u32 vramType, HeapID heapId) {
    u32 cellFile = AppMenuCommon_GetPokemonSpriteCellFile(mapping);
    u32 animFile = AppMenuCommon_GetPokemonSpriteAnimFile(mapping);
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), heapId);
    u32 cellAnims = CellActorSystem_LoadCellAnims(arc, cellFile, animFile, heapId);

    GFL_ArcToolFree(arc);
    return cellAnims;
}

u32 PokemonGraphic_LoadCellActorPaletteByBoxData(ArcTool *arc, BoxPkm *pkm, u32 dir, u32 vramType, u16 offset,
                                                 HeapID heapId) {
    u32 species = PML_PkmGetParam(pkm, PKM_PARAM_SPECIES, NULL);
    u32 form = PML_PkmGetParam(pkm, PKM_PARAM_FORM, NULL);
    u32 sex = PML_PkmGetParam(pkm, PKM_PARAM_SEX, NULL);
    BOOL rare = PML_PkmIsRare(pkm);
    BOOL egg = PML_PkmGetParam(pkm, PKM_PARAM_IS_EGG, NULL);

    return PokemonGraphic_LoadCellActorPalette(arc, species, form, sex, rare, dir, egg, vramType, offset, heapId);
}

u32 PokemonGraphic_LoadCellActorCharsByBoxData(ArcTool *arc, BoxPkm *pkm, u32 dir, u32 vramType, HeapID heapId) {
    u32 species = PML_PkmGetParam(pkm, PKM_PARAM_SPECIES, NULL);
    u32 form = PML_PkmGetParam(pkm, PKM_PARAM_FORM, NULL);
    u32 sex = PML_PkmGetParam(pkm, PKM_PARAM_SEX, NULL);
    BOOL rare = PML_PkmIsRare(pkm);
    BOOL egg = PML_PkmGetParam(pkm, PKM_PARAM_IS_EGG, NULL);
    u32 personality = PML_PkmGetParam(pkm, PKM_PARAM_PID, NULL);

    return PokemonGraphic_LoadCellActorChars(arc, species, form, sex, rare, dir, egg, personality, vramType, heapId);
}

u32 PokemonGraphic_LoadCellActorCellAnimsByBoxData(BoxPkm *pkm, u32 dir, u32 mapping, u32 vramType, HeapID heapId) {
    u32 species = PML_PkmGetParam(pkm, PKM_PARAM_SPECIES, NULL);
    u32 form = PML_PkmGetParam(pkm, PKM_PARAM_FORM, NULL);
    u32 sex = PML_PkmGetParam(pkm, PKM_PARAM_SEX, NULL);
    BOOL rare = PML_PkmIsRare(pkm);
    BOOL egg = PML_PkmGetParam(pkm, PKM_PARAM_IS_EGG, NULL);

    return PokemonGraphic_LoadCellActorCellAnims(species, form, sex, rare, dir, egg, mapping, vramType, heapId);
}

ArcTool *MakeTrainerGraphicArcHandle(HeapID heapId) {
    return GFL_ArcSystemCreateFileHandle(GetTrainerSpriteARCID(FALSE), heapId);
}

u32 TrainerGraphic_LoadCellActorPalette(ArcTool *arc, u32 trainerClass, u32 vramType, u16 offset, HeapID heapId) {
    return CellActorSystem_LoadPlttRange(arc, GetTrainerSpritePaletteDataID(trainerClass, 0), vramType, offset, 0, 1,
                                         heapId);
}

u32 TrainerGraphic_LoadCellActorChars(ArcTool *arc, u32 trainerClass, u32 vramType, HeapID heapId) {
    return CellActorSystem_LoadChars(arc, GetTrainerSpriteCharacter1DataID(trainerClass, 0), TRUE, vramType, heapId);
}

u32 TrainerGraphic_LoadCellActorCellAnims(u32 trainerClass, u32 mapping, u32 vramType, HeapID heapId) {
    u32 cellFile = AppMenuCommon_GetTrainerSpriteCellFile(mapping);
    u32 animFile = AppMenuCommon_GetTrainerSpriteAnimFile(mapping);
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), heapId);
    u32 cellAnims = CellActorSystem_LoadCellAnims(arc, cellFile, animFile, heapId);

    GFL_ArcToolFree(arc);
    return cellAnims;
}

void TrainerGraphic_ReplaceCellActorCharsAndPalette(ArcTool *arc, u32 trainerClass, u32 chars, u32 palette,
                                                    HeapID heapId) {
    void *file;
    NNSG2dPaletteData *paletteData;
    NNSG2dCharacterData *charData;

    file = GFL_ArcToolReadHeapNew(arc, GetTrainerSpritePaletteDataID(trainerClass, 0), heapId);
    NNS_G2dGetUnpackedPaletteData(file, &paletteData);
    CellActorSystem_ReplacePlttData(palette, paletteData, 1);
    GFL_HeapFree(file);

    file = GFL_G2DIOReadOBJNCGRArc(arc, GetTrainerSpriteCharacter1DataID(trainerClass, 0), TRUE, &charData, heapId);
    CellActorSystem_ReplaceCharData(chars, charData);
    GFL_HeapFree(file);
}
