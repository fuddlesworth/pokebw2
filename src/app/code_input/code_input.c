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

const GameProcFunctions CODE_INPUT_PROC_FUNCTIONS = { CodeInput_ProcInit, CodeInput_ProcMain, CodeInput_ProcExit };

static BGSystemVRAMConfig sCodeInputVRAMConfig = {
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

static BOOL CodeInput_ProcInit(GameProc *proc, u32 *state, void *param, void *data) {
    CodeInputWork *work;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_CODE_INPUT, 0x40000);
    work = GFL_ProcInitSubsystem(proc, sizeof(CodeInputWork), HEAPID_CODE_INPUT);
    MI_CpuFill8(work, 0, sizeof(CodeInputWork));
    if (param == NULL) {
        int blocks[CODE_INPUT_BLOCK_COUNT];
        CodeInputParam *friendCode;

        blocks[0] = CODE_INPUT_FRIEND_CODE_BLOCK;
        blocks[1] = CODE_INPUT_FRIEND_CODE_BLOCK;
        blocks[2] = CODE_INPUT_FRIEND_CODE_BLOCK;
        friendCode =
            CodeInputParam_Create(HEAPID_CODE_INPUT, CODE_INPUT_MODE_FRIEND_CODE, 0, FRIEND_CODE_LENGTH, blocks);
        work->param = *friendCode;
        GFL_HeapFree(friendCode);
    } else {
        work->param = *(CodeInputParam *)param;
    }
    GFL_BGSystemDisableAllA();
    GFL_BGSystemDisableAllB();
    GX_SetVisiblePlane(0);
    GXS_SetVisiblePlane(0);
    work->arc = GFL_ArcSystemCreateFileHandle(ARCID_CODEIN, HEAPID_CODE_INPUT);
    GFL_BGSystemCreate(HEAPID_CODE_INPUT);
    BmpWindow_InitAllocator(HEAPID_CODE_INPUT);
    work->fade = PaletteFade_Create(HEAPID_CODE_INPUT);
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, HEAPID_CODE_INPUT);
    PaletteFade_SetTransferAll(work->fade, TRUE);
    PaletteFade_AllocBuffer(work->fade, 0, 0x200, HEAPID_CODE_INPUT);
    CodeInput_InitBG();
    CodeInputDisplay_InitActors(work, &sCodeInputVRAMConfig);
    CodeInput_InitParam(work);
    CodeInput_InitButtons(work);
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, 0, GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2, 15, 7);
    G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, 0, GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3, 7, 8);
    work->vblankTask = GFL_VBlankTCBAdd(CodeInput_VBlank, work, 16);
    GFL_NetSetIconScreen(TRUE, HEAPID_CODE_INPUT);
    return TRUE;
}

static BOOL CodeInput_ProcMain(GameProc *proc, u32 *state, void *param, void *data) {
    BOOL done = CodeInput_Main(data);

    CellActorSystem_Draw();
    if (done) {
        return TRUE;
    }
    return FALSE;
}

static BOOL CodeInput_ProcExit(GameProc *proc, u32 *state, void *param, void *data) {
    CodeInputWork *work = data;

    GFL_TCBRemove(work->vblankTask);
    GFL_FontFree(work->font);
    CodeInputDisplay_Free(work);
    BmpWindow_FreeAllocator();
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG0, FALSE);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG1, FALSE);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG2, FALSE);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG3, FALSE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG0, FALSE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG1, FALSE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG2, FALSE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG3, FALSE);
    GFL_BGSystemReleaseBG(1);
    GFL_BGSystemReleaseBG(2);
    GFL_BGSystemReleaseBG(3);
    GFL_BGSystemReleaseBG(4);
    GFL_BGSystemReleaseBG(5);
    GFL_BGSystemReleaseBG(6);
    GFL_BGSystemReleaseBG(7);
    GFL_BGSystemFree();
    PaletteFade_FreeBuffer(work->fade, 0);
    PaletteFade_Free(work->fade);
    GFL_ArcToolFree(work->arc);
    GFL_BMN_Delete(work->buttons);
    // The screen's own parameter was freed without its string
    if (param == NULL) {
        GFL_StringBufFree(work->param.str);
    }
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_CODE_INPUT);
    return TRUE;
}

static void CodeInput_InitBG(void) {
    GFL_BGSystemDisableAllA();
    GFL_BGSystemSetVRAMBanks(&sCodeInputVRAMConfig);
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

        GFL_BGSystemCreateBG(1, &setups[0], BGMODE_TEXT);
        GFL_BGSystemCreateBG(2, &setups[1], BGMODE_TEXT);
        GFL_BGSystemCreateBG(3, &setups[2], BGMODE_TEXT);
        GFL_BGSystemClearScript(1);
        GFL_BGSystemClearScript(2);
        GFL_BGSystemClearScript(3);
    }
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG0, FALSE);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG1, TRUE);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG2, FALSE);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG3, FALSE);
    {
        BGSetup setups[] = {
            { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x6800), GX_BG_CHARBASE(0x00000), 0x4000,
              GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
            { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x7000), GX_BG_CHARBASE(0x04000), 0x2000,
              GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
            { 0 },
            { 0 },
        };

        GFL_BGSystemCreateBG(4, &setups[0], BGMODE_TEXT);
        GFL_BGSystemCreateBG(5, &setups[1], BGMODE_TEXT);
        GFL_BGSystemCreateBG(6, &setups[2], BGMODE_TEXT);
        GFL_BGSystemCreateBG(7, &setups[3], BGMODE_TEXT);
        GFL_BGSystemClearScript(4);
        GFL_BGSystemClearScript(5);
        GFL_BGSystemClearScript(6);
        GFL_BGSystemClearScript(7);
    }
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG0, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG1, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG2, FALSE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG3, FALSE);
    GFL_BGSystemSetDisplayLayout(0);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void CodeInput_VBlank(TCB *tcb, void *data) {
    CodeInputWork *work = data;

    PaletteFade_Transfer(work->fade);
    CellActorSystem_VBlank();
}
