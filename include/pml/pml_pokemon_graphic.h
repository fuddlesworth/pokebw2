#ifndef POKEBW2_PML_PML_POKEMON_GRAPHIC_H
#define POKEBW2_PML_PML_POKEMON_GRAPHIC_H

#include "types.h"
#include "gfl/archive/archive_arc_tool.h"
#include "nnsys/g2d.h"
#include "struct_decls.h"

// The files of Pokémon and trainer sprites, and loading them as cell actor resources (pokegra.c). Names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0), except POKEGRA_DIR_*, PokeGra_*, TrGra_*, MakeTrGraArcHandle
// and LoadSingleCellSpindaGraphicsByBoxData

// Which side of a Pokémon a sprite shows; anything but the front is the back
enum {
    POKEGRA_DIR_FRONT,
    POKEGRA_DIR_BACK,
};

// The files of a Pokémon's sprite in GetPokemonGraphicsARCID's archive. Each takes the species, its form and sex,
// whether it is shiny, the direction (POKEGRA_DIR_*) and whether it is an egg. A form or sex without files of its own
// gets the species' files
u32 GetPokemonGraphicsARCID(void);
// The characters of the whole sprite as one cell
u32 GetPokemonSingleCellCharacterDataNo(u32 arcId, u32 species, u32 form, u32 sex, BOOL rare, u32 dir, BOOL egg);
// The characters of the sprite's parts, which GetPokemonMultiCellsDataNumber puts together
u32 GetPokemonCharacterDataNumber(u32 arcId, u32 species, u32 form, u32 sex, BOOL rare, u32 dir, BOOL egg);
u32 GetPokemonPaletteDataNo(u32 arcId, u32 species, u32 form, u32 sex, BOOL rare, u32 dir, BOOL egg);
u32 GetPokemonCellsDataNumber(u32 arcId, u32 species, u32 form, u32 sex, BOOL rare, u32 dir, BOOL egg);
u32 GetPokemonCellAnimDataNumber(u32 arcId, u32 species, u32 form, u32 sex, BOOL rare, u32 dir, BOOL egg);
u32 GetPokemonMultiCellsDataNumber(u32 arcId, u32 species, u32 form, u32 sex, BOOL rare, u32 dir, BOOL egg);
u32 GetPokemonMultiCellAnimDataNumber(u32 arcId, u32 species, u32 form, u32 sex, BOOL rare, u32 dir, BOOL egg);
u32 GetPokemonBinFileDataNumber(u32 arcId, u32 species, u32 form, u32 sex, BOOL rare, u32 dir, BOOL egg);
// Rearranges a single-cell sprite's characters, its four OBJs one after the other, into one image 12 characters wide
void PokeGra_CellCharsToImage(NNSG2dCharacterData *chars, HeapID heapId);

// The files of a trainer class's sprite in GetTrainerSpriteARCID's archive, with the flags of
// GetTrainerSpriteBaseDataID
u32 GetTrainerSpriteARCID(BOOL back);
u32 GetTrainerSpriteCharacter2DataID(u32 trainerClass, u32 flags);
u32 GetTrainerSpritePaletteDataID(u32 trainerClass, u32 flags);
u32 GetTrainerSpriteCellDataID(u32 trainerClass, u32 flags);
u32 GetTrainerSpriteCellAnimDataID(u32 trainerClass, u32 flags);
u32 GetTrainerSpriteMultiCellDataID(u32 trainerClass, u32 flags);
u32 GetTrainerSpriteMultiCellAnimDataID(u32 trainerClass, u32 flags);
u32 GetTrainerSpriteBinDataID(u32 trainerClass, u32 flags);

// Loads a Pokémon's sprite as characters of one cell, with a Spinda's spots drawn from its personality, returning the
// file to free
void *LoadSingleCellSpindaGraphicsByBoxData(NNSG2dCharacterData **chars, BoxPkm *pkm, u32 dir, HeapID heapId);
ArcTool *MakePokeGraArcHandle(HeapID heapId);
// Load a Pokémon's palette, its characters (with a Spinda's spots drawn from personality) and its cells with their
// animations as cell actor resources, from the archive MakePokeGraArcHandle opens. The cells are the common ones of
// the app archive for the OBJ mapping
u32 PokeGra_LoadClActPalette(ArcTool *arc, u32 species, u32 form, u32 sex, BOOL rare, u32 dir, BOOL egg, u32 vramType,
                             u16 offset, HeapID heapId);
u32 PokeGra_LoadClActChars(ArcTool *arc, u32 species, u32 form, u32 sex, BOOL rare, u32 dir, BOOL egg, u32 personality,
                           u32 vramType, HeapID heapId);
u32 PokeGra_LoadClActCellAnims(u32 species, u32 form, u32 sex, BOOL rare, u32 dir, BOOL egg, u32 mapping, u32 vramType,
                               HeapID heapId);
// The same for a Pokémon's data
u32 PokeGra_LoadClActPaletteByBoxData(ArcTool *arc, BoxPkm *pkm, u32 dir, u32 vramType, u16 offset, HeapID heapId);
u32 PokeGra_LoadClActCharsByBoxData(ArcTool *arc, BoxPkm *pkm, u32 dir, u32 vramType, HeapID heapId);
u32 PokeGra_LoadClActCellAnimsByBoxData(BoxPkm *pkm, u32 dir, u32 mapping, u32 vramType, HeapID heapId);

// The same for a trainer class's front sprite
ArcTool *MakeTrGraArcHandle(HeapID heapId);
u32 TrGra_LoadClActPalette(ArcTool *arc, u32 trainerClass, u32 vramType, u16 offset, HeapID heapId);
u32 TrGra_LoadClActChars(ArcTool *arc, u32 trainerClass, u32 vramType, HeapID heapId);
u32 TrGra_LoadClActCellAnims(u32 trainerClass, u32 mapping, u32 vramType, HeapID heapId);
// Replaces the data of loaded characters and palette with a trainer class's front sprite
void TrGra_ReplaceClActCharsAndPalette(ArcTool *arc, u32 trainerClass, u32 chars, u32 palette, HeapID heapId);

#endif // POKEBW2_PML_PML_POKEMON_GRAPHIC_H
