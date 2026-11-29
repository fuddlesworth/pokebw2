#include "types.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "nitro/gx.h"
#include "nitro/hw.h"

// The planes shown on each engine, GX_PLANEMASK_*, kept so that one can be shown or hidden without the others
static struct {
    u32 sub;
    u32 main;
} sEnabledPlanes;

void GFL_BGSystemInitVRAM(u32 banks) {
    GX_SetBankForLCDC(GX_VRAM_LCDC_ALL & (banks ^ 0xffff));
    MIi_CpuClearFast(0, (void *)HW_LCDC_VRAM, HW_LCDC_VRAM_SIZE);
    GX_DisableBankForLCDC();
    MIi_CpuClearFast(0xc0, (void *)HW_OAM, HW_OAM_SIZE);
    MIi_CpuClearFast(0, (void *)HW_BG_PLTT, HW_PLTT_SIZE);
    MIi_CpuClearFast(0xc0, (void *)HW_DB_OAM, HW_OAM_SIZE);
    MIi_CpuClearFast(0, (void *)HW_DB_BG_PLTT, HW_PLTT_SIZE);
}

void GFL_BGSystemSetVRAMBanks(const BGSystemVRAMConfig *config) {
    GX_ResetBankForBG();
    GX_ResetBankForBGExtPltt();
    GX_ResetBankForSubBG();
    GX_ResetBankForSubBGExtPltt();
    GX_ResetBankForOBJ();
    GX_ResetBankForOBJExtPltt();
    GX_ResetBankForSubOBJ();
    GX_ResetBankForSubOBJExtPltt();
    GX_ResetBankForTex();
    GX_ResetBankForTexPltt();
    GX_SetBankForBG(config->bgMain);
    GX_SetBankForBGExtPltt(config->bgExtPaletteMain);
    GX_SetBankForSubBG(config->bgSub);
    GX_SetBankForSubBGExtPltt(config->bgExtPaletteSub);
    GX_SetBankForOBJ(config->objMain);
    GX_SetBankForOBJExtPltt(config->objExtPaletteMain);
    GX_SetBankForSubOBJ(config->objSub);
    GX_SetBankForSubOBJExtPltt(config->objExtPaletteSub);
    GX_SetBankForTex(config->texture);
    GX_SetBankForTexPltt(config->texturePalette);
    GX_SetOBJVRamModeChar(config->objMappingMain);
    GXS_SetOBJVRamModeChar(config->objMappingSub);
}

void GFL_BGSystemDisableBGsA(void) {
    sEnabledPlanes.main &= GX_PLANEMASK_OBJ;
}

void GFL_BGSystemDisableOBJA(void) {
    sEnabledPlanes.main &= GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3;
}

void GFL_BGSystemDisableAllA(void) {
    GFL_BGSystemDisableBGsA();
    GFL_BGSystemDisableOBJA();
}

void GFL_BGSystemSetBGEnabledA(u32 planes, BOOL enabled) {
    if (enabled == TRUE) {
        if (sEnabledPlanes.main & planes) {
            return;
        }
    } else {
        if (!(sEnabledPlanes.main & planes)) {
            return;
        }
    }
    sEnabledPlanes.main ^= planes;
    GX_SetVisiblePlane(sEnabledPlanes.main);
}

void GFL_BGSystemSetEnabledBGsA(u32 enabled) {
    sEnabledPlanes.main = enabled;
    GX_SetVisiblePlane(sEnabledPlanes.main);
}

void GFL_BGSystemDisableBGsB(void) {
    sEnabledPlanes.sub &= GX_PLANEMASK_OBJ;
}

void GFL_BGSystemDisableOBJB(void) {
    sEnabledPlanes.sub &= GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3;
}

void GFL_BGSystemDisableAllB(void) {
    GFL_BGSystemDisableBGsB();
    GFL_BGSystemDisableOBJB();
}

void GFL_BGSystemSetBGEnabledB(u32 planes, BOOL enabled) {
    if (enabled == TRUE) {
        if (sEnabledPlanes.sub & planes) {
            return;
        }
    } else {
        if (!(sEnabledPlanes.sub & planes)) {
            return;
        }
    }
    sEnabledPlanes.sub ^= planes;
    GXS_SetVisiblePlane(sEnabledPlanes.sub);
}

void GFL_BGSystemSetEnabledBGsB(u32 enabled) {
    sEnabledPlanes.sub = enabled;
    GXS_SetVisiblePlane(sEnabledPlanes.sub);
}

void GFL_BGSystemEnableEngines(void) {
    GX_DispOn();
    GXS_DispOn();
}

void GFL_BGSystemSetDisplayLayout(u32 layout) {
    GX_SetDispSelect(layout);
}

u32 GFL_BGSystemGetEnabledBGsA(void) {
    return sEnabledPlanes.main;
}

u32 GFL_BGSystemGetEnabledBGsB(void) {
    return sEnabledPlanes.sub;
}
