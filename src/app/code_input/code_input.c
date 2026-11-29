#include "types.h"
#include "app/code_input/code_input.h"
#include "app/code_input/code_input_private.h"
#include "constants/arc.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_button_manager.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "system/player/player_code_input_param.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_palette_anim.h"

// The code input screen's process. The ROM has no name for this file; "codein.c" is a guess from pokeplatinum, whose
// code input screen has the same three files. Our names

#define FRIEND_CODE_LENGTH 12

static BOOL CodeInput_ProcInit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL CodeInput_ProcMain(GameProc *proc, u32 *state, void *param, void *work);
static BOOL CodeInput_ProcExit(GameProc *proc, u32 *state, void *param, void *work);
static void CodeInput_InitBG(void);
static void CodeInput_VBlank(TCB *tcb, void *data);

const GameProcFunctions CODEIN_PROC_FUNCTIONS = { CodeInput_ProcInit, CodeInput_ProcMain, CodeInput_ProcExit };

static BGSysVRAMConfig sCodeInputVRAMConfig = {
    GX_VRAM_BG_128_A,
    GX_VRAM_BGEXTPLTT_NONE,
    GX_VRAM_H,
    GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_64_E,
    GX_VRAM_OBJEXTPLTT_NONE,
    GX_VRAM_SUB_OBJ_16_I,
    GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_B | GX_VRAM_C,
    GX_VRAM_F | GX_VRAM_G,
    GX_OBJVRAMMODE_CHAR_1D_64K,
    GX_OBJVRAMMODE_CHAR_1D_32K,
};

static BOOL CodeInput_ProcInit(GameProc *proc, u32 *state, void *param, void *work) {
    CodeInputWork *wk;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_CODE_INPUT, 0x40000);
    wk = GFL_ProcInitSubsystem(proc, sizeof(CodeInputWork), HEAPID_CODE_INPUT);
    MI_CpuFill8(wk, 0, sizeof(CodeInputWork));
    if (param == NULL) {
        int blocks[CODEIN_BLOCK_COUNT];
        CodeInParam *friendCode;

        blocks[0] = CODE_INPUT_FRIEND_CODE_BLOCK;
        blocks[1] = CODE_INPUT_FRIEND_CODE_BLOCK;
        blocks[2] = CODE_INPUT_FRIEND_CODE_BLOCK;
        friendCode = CodeInParam_Create(HEAPID_CODE_INPUT, CODEIN_MODE_FRIEND_CODE, 0, FRIEND_CODE_LENGTH, blocks);
        wk->param = *friendCode;
        GFL_HeapFree(friendCode);
    } else {
        wk->param = *(CodeInParam *)param;
    }
    GFL_BGSysDisableAllA();
    GFL_BGSysDisableAllB();
    GX_SetVisiblePlane(0);
    GXS_SetVisiblePlane(0);
    wk->arc = GFL_ArcSysCreateFileHandle(ARCID_CODEIN, HEAPID_CODE_INPUT);
    GFL_BGSysCreate(HEAPID_CODE_INPUT);
    BmpWin_InitAllocator(HEAPID_CODE_INPUT);
    wk->fade = PaletteFade_Create(HEAPID_CODE_INPUT);
    wk->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, HEAPID_CODE_INPUT);
    PaletteFade_SetTransferAll(wk->fade, TRUE);
    PaletteFade_AllocBuffer(wk->fade, 0, 0x200, HEAPID_CODE_INPUT);
    CodeInput_InitBG();
    CodeInputDisplay_InitActors(wk, &sCodeInputVRAMConfig);
    CodeInput_InitParam(wk);
    CodeInput_InitButtons(wk);
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, 0, GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2, 15, 7);
    G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, 0, GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3, 7, 8);
    wk->vblankTask = GFL_VBlankTCBAdd(CodeInput_VBlank, wk, 16);
    GFL_NetSetIconScreen(TRUE, HEAPID_CODE_INPUT);
    return TRUE;
}

static BOOL CodeInput_ProcMain(GameProc *proc, u32 *state, void *param, void *work) {
    BOOL done = CodeInput_Main(work);

    ClActSys_Draw();
    if (done) {
        return TRUE;
    }
    return FALSE;
}

static BOOL CodeInput_ProcExit(GameProc *proc, u32 *state, void *param, void *work) {
    CodeInputWork *wk = work;

    GFL_TCBRemove(wk->vblankTask);
    GFL_FontFree(wk->font);
    CodeInputDisplay_Free(wk);
    BmpWin_FreeAllocator();
    GFL_BGSysSetBGEnabledA(GX_PLANEMASK_BG0, FALSE);
    GFL_BGSysSetBGEnabledA(GX_PLANEMASK_BG1, FALSE);
    GFL_BGSysSetBGEnabledA(GX_PLANEMASK_BG2, FALSE);
    GFL_BGSysSetBGEnabledA(GX_PLANEMASK_BG3, FALSE);
    GFL_BGSysSetBGEnabledB(GX_PLANEMASK_BG0, FALSE);
    GFL_BGSysSetBGEnabledB(GX_PLANEMASK_BG1, FALSE);
    GFL_BGSysSetBGEnabledB(GX_PLANEMASK_BG2, FALSE);
    GFL_BGSysSetBGEnabledB(GX_PLANEMASK_BG3, FALSE);
    GFL_BGSysReleaseBG(1);
    GFL_BGSysReleaseBG(2);
    GFL_BGSysReleaseBG(3);
    GFL_BGSysReleaseBG(4);
    GFL_BGSysReleaseBG(5);
    GFL_BGSysReleaseBG(6);
    GFL_BGSysReleaseBG(7);
    GFL_BGSysFree();
    PaletteFade_FreeBuffer(wk->fade, 0);
    PaletteFade_Free(wk->fade);
    GFL_ArcToolFree(wk->arc);
    GFL_BMN_Delete(wk->buttons);
    // The screen's own parameter was freed without its string
    if (param == NULL) {
        GFL_StrBufFree(wk->param.str);
    }
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_CODE_INPUT);
    return TRUE;
}

static void CodeInput_InitBG(void) {
    GFL_BGSysDisableAllA();
    GFL_BGSysSetVRAMBanks(&sCodeInputVRAMConfig);
    MIi_CpuClear32(0, (void *)HW_BG_VRAM, HW_BG_VRAM_SIZE);
    MIi_CpuClear32(0, (void *)HW_DB_BG_VRAM, HW_DB_BG_VRAM_SIZE);
    MIi_CpuClear32(0, (void *)HW_OBJ_VRAM, HW_OBJ_VRAM_SIZE);
    MIi_CpuClear32(0, (void *)HW_DB_OBJ_VRAM, HW_DB_OBJ_VRAM_SIZE);
    {
        BGSetup setups[] = {
            { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x04000), 0x8000,
              GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
            { 0, 0, 0x1000, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x0c000),
              0x4000, GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
            { 0, 0, 0x1800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x3000), GX_BG_CHARBASE(0x10000),
              0x8000, GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, FALSE },
        };

        GFL_BGSysCreateBG(1, &setups[0], BGMODE_TEXT);
        GFL_BGSysCreateBG(2, &setups[1], BGMODE_TEXT);
        GFL_BGSysCreateBG(3, &setups[2], BGMODE_TEXT);
        GFL_BGSysClearScr(1);
        GFL_BGSysClearScr(2);
        GFL_BGSysClearScr(3);
    }
    GFL_BGSysSetBGEnabledA(GX_PLANEMASK_BG0, FALSE);
    GFL_BGSysSetBGEnabledA(GX_PLANEMASK_BG1, TRUE);
    GFL_BGSysSetBGEnabledA(GX_PLANEMASK_BG2, FALSE);
    GFL_BGSysSetBGEnabledA(GX_PLANEMASK_BG3, FALSE);
    {
        BGSetup setups[] = {
            { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x6800), GX_BG_CHARBASE(0x00000), 0x4000,
              GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
            { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x7000), GX_BG_CHARBASE(0x04000), 0x2000,
              GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
            { 0 },
            { 0 },
        };

        GFL_BGSysCreateBG(4, &setups[0], BGMODE_TEXT);
        GFL_BGSysCreateBG(5, &setups[1], BGMODE_TEXT);
        GFL_BGSysCreateBG(6, &setups[2], BGMODE_TEXT);
        GFL_BGSysCreateBG(7, &setups[3], BGMODE_TEXT);
        GFL_BGSysClearScr(4);
        GFL_BGSysClearScr(5);
        GFL_BGSysClearScr(6);
        GFL_BGSysClearScr(7);
    }
    GFL_BGSysSetBGEnabledB(GX_PLANEMASK_BG0, TRUE);
    GFL_BGSysSetBGEnabledB(GX_PLANEMASK_BG1, TRUE);
    GFL_BGSysSetBGEnabledB(GX_PLANEMASK_BG2, FALSE);
    GFL_BGSysSetBGEnabledB(GX_PLANEMASK_BG3, FALSE);
    GFL_BGSysSetDisplayLayout(0);
    GFL_BGSysSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSysSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void CodeInput_VBlank(TCB *tcb, void *data) {
    CodeInputWork *wk = data;

    PaletteFade_Transfer(wk->fade);
    ClActSys_VBlank();
}
