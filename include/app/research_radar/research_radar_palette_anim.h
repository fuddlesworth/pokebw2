#ifndef POKEBW2_APP_RESEARCH_RADAR_RESEARCH_RADAR_PALETTE_ANIM_H
#define POKEBW2_APP_RESEARCH_RADAR_RESEARCH_RADAR_PALETTE_ANIM_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// Animates colors of a palette in palette RAM, such as the flashing of a selected button (palette_anime.c)
// The names of these functions and types are ours

PaletteAnime *PaletteAnim_Create(HeapID heapId);
void PaletteAnim_Delete(PaletteAnime *anime);
// Animates count colors at dst, from the colors at src, which it copies
void PaletteAnim_Setup(PaletteAnime *anime, u16 *dst, const u16 *src, u8 count);
void PaletteAnim_Update(PaletteAnime *anime);
// Starts an animation of the colors toward color; the modes pulse, flash or fade in different ways
void PaletteAnim_Start(PaletteAnime *anime, u32 mode, u16 color);
void PaletteAnim_Stop(PaletteAnime *anime);
// Puts back the colors that were copied
void PaletteAnim_Restore(PaletteAnime *anime);
BOOL PaletteAnim_IsActive(PaletteAnime *anime);

#endif // POKEBW2_APP_RESEARCH_RADAR_RESEARCH_RADAR_PALETTE_ANIM_H
