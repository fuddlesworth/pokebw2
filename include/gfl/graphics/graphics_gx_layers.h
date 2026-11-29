#ifndef POKEBW2_GFL_GRAPHICS_GRAPHICS_GX_LAYERS_H
#define POKEBW2_GFL_GRAPHICS_GRAPHICS_GX_LAYERS_H

#include "types.h"

// The display layer: the VRAM banks, which BGs and OBJs of each engine are shown, and which engine drives which
// screen. The game names none of its files, so it is named after pokeplatinum's gx_layers.c, the same code in Gen 4

// The VRAM banks of each kind of data. Layout from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)
typedef struct {
    u32 bgMain;
    u32 bgExtPaletteMain;
    u32 bgSub;
    u32 bgExtPaletteSub;
    u32 objMain;
    u32 objExtPaletteMain;
    u32 objSub;
    u32 objExtPaletteSub;
    u32 texture;
    u32 texturePalette;
    u32 objMappingMain;
    u32 objMappingSub;
} BGSystemVRAMConfig;

// Clears VRAM other than the given banks, and the OAM and palettes of both engines
void GFL_BGSystemInitVRAM(u32 banks);
void GFL_BGSystemSetVRAMBanks(const BGSystemVRAMConfig *config);
// Hide the BGs, the OBJs or both of the main engine, at the next change of the planes shown
void GFL_BGSystemDisableBGsA(void);
void GFL_BGSystemDisableOBJA(void);
void GFL_BGSystemDisableAllA(void);
// Shows or hides the planes of GX_PLANEMASK on the main engine, or sets which are shown
void GFL_BGSystemSetBGEnabledA(u32 planes, BOOL enabled);
void GFL_BGSystemSetEnabledBGsA(u32 enabled);
// The same for the sub engine
void GFL_BGSystemDisableBGsB(void);
void GFL_BGSystemDisableOBJB(void);
void GFL_BGSystemDisableAllB(void);
void GFL_BGSystemSetBGEnabledB(u32 planes, BOOL enabled);
void GFL_BGSystemSetEnabledBGsB(u32 enabled);
// Turns on the output of both engines
void GFL_BGSystemEnableEngines(void);
// Sets which engine drives the top screen, GX_DISP_SELECT_*
void GFL_BGSystemSetDisplayLayout(u32 layout);
u32 GFL_BGSystemGetEnabledBGsA(void);
u32 GFL_BGSystemGetEnabledBGsB(void);

#endif // POKEBW2_GFL_GRAPHICS_GRAPHICS_GX_LAYERS_H
