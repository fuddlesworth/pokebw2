// The ROM names this file cdemo_main.c.
#include "constants/sound.h"
#include "demo/scripted_demo/scripted_demo.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_calculation_tool.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "nitro/os.h"
#include "system/ui/ui_wipe.h"

static BOOL CDemo_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL CDemo_Update(GameProc *proc, u32 *state, void *param, void *work);
static BOOL CDemo_Exit(GameProc *proc, u32 *state, void *param, void *work);
static void CDemo_VBlankCallback(TCB *tcb, void *data);

const GameProcFunctions SCRIPTED_DEMO_PROC_FUNCTIONS = { CDemo_Init, CDemo_Update, CDemo_Exit };
// Demo scripts are arrays of opcodes (CDEMO_CMD_*), each followed by its arguments.
static const u32 SCRIPTED_DEMO_SCRIPT_OPENING[] = { SCRIPTED_DEMO_COMMAND_FADE_IN_BLACK,
                                                    1,
                                                    1,
                                                    SCRIPTED_DEMO_COMMAND_WAIT_FADE,
                                                    SCRIPTED_DEMO_COMMAND_PLAY_BGM,
                                                    SEQ_BGM_TITLE01,
                                                    SCRIPTED_DEMO_COMMAND_NOP19,
                                                    0,
                                                    SCRIPTED_DEMO_COMMAND_START_MOVIE,
                                                    0,
                                                    SCRIPTED_DEMO_COMMAND_NOP19,
                                                    1,
                                                    SCRIPTED_DEMO_COMMAND_FADE_OUT_BLACK,
                                                    1,
                                                    1,
                                                    SCRIPTED_DEMO_COMMAND_WAIT_FADE,
                                                    SCRIPTED_DEMO_COMMAND_END };
static const u32 SCRIPTED_DEMO_SCRIPT_GF_LOGO[] = { SCRIPTED_DEMO_COMMAND_FADE_IN_BLACK,
                                                    1,
                                                    1,
                                                    SCRIPTED_DEMO_COMMAND_WAIT_FADE,
                                                    SCRIPTED_DEMO_COMMAND_PLAY_BGM,
                                                    SEQ_BGM_GF_LOGO,
                                                    SCRIPTED_DEMO_COMMAND_NOP19,
                                                    0,
                                                    SCRIPTED_DEMO_COMMAND_START_MOVIE,
                                                    0,
                                                    SCRIPTED_DEMO_COMMAND_NOP19,
                                                    1,
                                                    SCRIPTED_DEMO_COMMAND_WAIT_FRAMES,
                                                    42,
                                                    SCRIPTED_DEMO_COMMAND_FADE_OUT_BLACK,
                                                    1,
                                                    1,
                                                    SCRIPTED_DEMO_COMMAND_WAIT_FADE,
                                                    SCRIPTED_DEMO_COMMAND_END };
static const u32 SCRIPTED_DEMO_SCRIPT_1[] = { SCRIPTED_DEMO_COMMAND_FADE_IN_BLACK,
                                              1,
                                              1,
                                              SCRIPTED_DEMO_COMMAND_WAIT_FADE,
                                              SCRIPTED_DEMO_COMMAND_PLAY_BGM,
                                              SEQ_BGM_TITLE,
                                              SCRIPTED_DEMO_COMMAND_WAIT_FRAMES,
                                              80,
                                              SCRIPTED_DEMO_COMMAND_NOP19,
                                              0,
                                              SCRIPTED_DEMO_COMMAND_START_MOVIE,
                                              0,
                                              SCRIPTED_DEMO_COMMAND_NOP19,
                                              1,
                                              SCRIPTED_DEMO_COMMAND_WAIT_FRAMES,
                                              20,
                                              SCRIPTED_DEMO_COMMAND_FADE_OUT_BLACK,
                                              1,
                                              1,
                                              SCRIPTED_DEMO_COMMAND_WAIT_FADE,
                                              SCRIPTED_DEMO_COMMAND_END };
static const u32 *const SCRIPTED_DEMO_SCRIPTS[] = { SCRIPTED_DEMO_SCRIPT_GF_LOGO, SCRIPTED_DEMO_SCRIPT_1,
                                                    SCRIPTED_DEMO_SCRIPT_OPENING };
static const BGSystemVRAMConfig SCRIPTED_DEMO_VRAM_CONFIG = { 6, 0x10, 0x80, 0, 1, 0, 0x100, 0, 0, 0, 0, 0 };

static BOOL CDemo_Init(GameProc *proc, u32 *state, void *param, void *unused) {
    CDemoWork *work;
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_SCRIPTED_DEMO, 0x80000);
    work = GFL_ProcInitSubsystem(proc, sizeof(CDemoWork), HEAPID_SCRIPTED_DEMO);
    MI_CpuFill8(work, 0, sizeof(CDemoWork));
    work->param = param;
    work->initialized = FALSE;
    return TRUE;
}
static BOOL CDemo_Update(GameProc *proc, u32 *state, void *param, void *work) {
    return CDemo_Main(work) == FALSE;
}
static BOOL CDemo_Exit(GameProc *proc, u32 *state, void *param, void *work) {
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_SCRIPTED_DEMO);
    return TRUE;
}
void CDemo_ConfigureVRAM(void) {
    GFL_BGSystemSetVRAMBanks(&SCRIPTED_DEMO_VRAM_CONFIG);
}
void CDemo_InitGraphics(CDemoWork *work) {
    MtxFx22 matrix;
    void *screen;
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_5, GX_BG0_AS_2D);
    G2_SetBG2ControlDCBmp(GX_BG_SCRSIZE_DCBMP_256x256, GX_BG_AREAOVER_XLU, GX_BG_BMPSCRBASE_0x00000);
    G2_SetBG3ControlDCBmp(GX_BG_SCRSIZE_DCBMP_256x256, GX_BG_AREAOVER_XLU, (GXBGBmpScrBase)(0x20000 / 0x4000));
    MAT2_SetScaleRot(&matrix, 0, FX32_ONE, FX32_ONE, MAT2_ROT_IDX);
    G2_SetBG2Affine(&matrix, 0, 0, 0, 0);
    G2_SetBG3Affine(&matrix, 0, 0, 0, 0);
    screen = GFL_HeapAllocate(HEAPID_TAIL(HEAPID_SCRIPTED_DEMO), 0x18000, TRUE, "cdemo_main.c", 90);
    GX_LoadBG2Scr(screen, 0, 0x18000);
    GX_LoadBG3Scr(screen, 0, 0x18000);
    GFL_HeapFree(screen);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_OBJ, FALSE);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3, TRUE);
}
void CDemo_DisableGraphics(void) {
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3, FALSE);
}
void CDemo_InitScript(CDemoWork *work) {
    const u32 *script = SCRIPTED_DEMO_SCRIPTS[work->param->demo];
    work->scriptStart = script;
    work->scriptCursor = script;
}
void CDemo_FreeScript(CDemoWork *work) {
}
void CDemo_StartVBlank(CDemoWork *work) {
    work->vblankTask = GFL_VBlankTCBAdd(CDemo_VBlankCallback, work, 0);
}
void CDemo_StopVBlank(CDemoWork *work) {
    GFL_TCBRemove(work->vblankTask);
}
static void CDemo_VBlankCallback(TCB *tcb, void *data) {
    OS_SetIrqCheckFlag(OS_IE_V_BLANK);
}
void CDemo_FadeInBlack(CDemoWork *work, int division, int sync, u32 resumeState) {
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_BLACK, division, sync,
                HEAPID_SCRIPTED_DEMO);
    work->resumeState = resumeState;
}
void CDemo_FadeOutBlack(CDemoWork *work, int division, int sync, u32 resumeState) {
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_BLACK, division, sync,
                HEAPID_SCRIPTED_DEMO);
    work->resumeState = resumeState;
}
void CDemo_FadeInWhite(CDemoWork *work, int division, int sync, u32 resumeState) {
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_WHITE, division, sync,
                HEAPID_SCRIPTED_DEMO);
    work->resumeState = resumeState;
}
void CDemo_FadeOutWhite(CDemoWork *work, int division, int sync, u32 resumeState) {
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_WHITE, division, sync,
                HEAPID_SCRIPTED_DEMO);
    work->resumeState = resumeState;
}
void CDemo_LoadPalette(CDemoWork *work, u32 index, u32 fileId) {
    NNSG2dPaletteData *palette;
    void *file = GFL_G2DIOReadNCLRArc(work->arc, fileId, &palette, HEAPID_TAIL(HEAPID_SCRIPTED_DEMO));
    CDemoPalette *buffer = &work->palettes[index];
    buffer->size = palette->szByte;
    MIi_CpuCopy32(palette->pRawData, buffer->data, buffer->size);
    GFL_HeapFree(file);
}
