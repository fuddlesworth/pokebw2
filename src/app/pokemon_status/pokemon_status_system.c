#include "app/pokemon_status/pokemon_status_local.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nitro/os.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_data.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_wipe.h"

// The summary screen's core: setting up and tearing down the screens, the main loop, the buttons of the bottom
// screen, changing the page or the Pokémon behind a mosaic, and printing for the pages. The file's name is a guess

// The BG palettes of each screen, in the version's colors
#ifdef BLACK2
#define NCLR_MAIN_BG 1
#define NCLR_SUB_BG 3
#else
#define NCLR_MAIN_BG 0
#define NCLR_SUB_BG 2
#endif

static void PokemonStatus_VBlank(TCB *tcb, void *data);
static void PokemonStatus_InitGraphics(PokemonStatusWork *work);
static void PokemonStatus_ExitGraphics(PokemonStatusWork *work);
static void PokemonStatus_CreateBG(const BGSetup *setup, u8 bg, u8 mode);
static void PokemonStatus_LoadResources(PokemonStatusWork *work);
static void PokemonStatus_FreeResources(PokemonStatusWork *work);
static void PokemonStatus_CreateActors(PokemonStatusWork *work);
static void PokemonStatus_FreeActors(PokemonStatusWork *work);
static void PokemonStatus_InitText(PokemonStatusWork *work);
static void PokemonStatus_ExitText(PokemonStatusWork *work);
static void PokemonStatus_CheckTouch(PokemonStatusWork *work);
static void PokemonStatus_HandleInput(PokemonStatusWork *work);
static BOOL PokemonStatus_HandleKeys(PokemonStatusWork *work);
static void PokemonStatus_HandleTouch(PokemonStatusWork *work);
static void PokemonStatus_AnimatePalettes(PokemonStatusWork *work);
static BOOL PokemonStatus_ChangePokemon(PokemonStatusWork *work, u8 dir);
static BOOL PokemonStatus_FindPokemon(PokemonStatusWork *work, u8 dir, u16 *index);
static void PokemonStatus_LoadPokemon(PokemonStatusWork *work);
static void PokemonStatus_StartRedraw(PokemonStatusWork *work);
static void PokemonStatus_UpdateRedraw(PokemonStatusWork *work);
static BOOL PokemonStatus_IsFromFieldMenu(PokemonStatusWork *work);
static BOOL PokemonStatus_HasRibbon(PokemonStatusWork *work, BoxPkm *pkm);

static const BGSystemVRAMConfig sPokemonStatusVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_16_I,        GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_0_D,   GX_VRAM_TEXPLTT_0_F,     GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_32K,
};

static const BGSystemLCDConfig sPokemonStatusLCDConfig = { 1, 0, 0, 1 };

static const BGSetup sPokemonStatusBG1Setup = { 0, 0, 0x800, 0, 1, GX_BG_COLORMODE_16, 0xc, 2, 0x8000, 0, 1, 0, 0 };
static const BGSetup sPokemonStatusBG2Setup = { 0, 0, 0x800, 0, 1, GX_BG_COLORMODE_16, 0xd, 4, 0x8000, 0, 2, 1, 0 };
static const BGSetup sPokemonStatusBG3Setup = { 0, 0, 0x800, 0, 1, GX_BG_COLORMODE_16, 0xe, 4, 0, 1, 3, 0, 0 };
static const BGSetup sPokemonStatusBG4Setup = { 0, 0, 0x800, 0, 1, GX_BG_COLORMODE_16, 0xc, 0, 0x6000, 1, 0, 0, 0 };
static const BGSetup sPokemonStatusBG5Setup = { 0, 0, 0x800, 0, 1, GX_BG_COLORMODE_16, 0xd, 4, 0x8000, 1, 1, 0, 0 };
static const BGSetup sPokemonStatusBG6Setup = { 0, 0, 0x800, 0, 1, GX_BG_COLORMODE_16, 0xe, 2, 0, 1, 2, 0, 0 };
static const BGSetup sPokemonStatusBG7Setup = { 0, 0, 0x800, 0, 1, GX_BG_COLORMODE_16, 0xf, 2, 0, 1, 3, 0, 0 };

static const VecFx32 sPokemonStatusCameraPosition = { FX32_CONST(-41), 0, FX32_CONST(101) };
static const VecFx32 sPokemonStatusCameraTarget = { 0, 0, -FX32_ONE };
static const VecFx32 sPokemonStatusCameraUp = { 0, FX32_ONE, 0 };

static const GXRgb sPokemonStatusEdgeColors[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };

BOOL PokemonStatus_Init(PokemonStatusWork *work) {
    u8 i;

    work->partyIndex = work->param->partyIndex;
    work->shownPartyIndex = PSTATUS_PARTY_INDEX_NONE;
    work->bgScrollFrames = 0;
    work->lastVBlankCount = OS_GetVBlankCount();
    work->shownPage = PSTA_PAGE_NONE;
    work->isInputEnabled = TRUE;
    work->upPressed = FALSE;
    work->downPressed = FALSE;
    work->exitResult = 0;
    work->isRedrawing = TRUE;
    work->mosaicState = PSTA_MOSAIC_NONE;
    work->mosaicLevel = 0;
    work->seq = PSTA_SEQUENCE_FADE_IN;
    work->pressedButton = NULL;
    work->playCry = FALSE;
    work->canForgetHm = FALSE;
    work->isTouch = GCTX_HIDIsUsingTouch();
    if (work->param->mode == PSTATUS_MODE_FORGET_HM) {
        work->param->mode = PSTATUS_MODE_FORGET_MOVE;
        work->canForgetHm = TRUE;
    }
    if (work->param->dataType == PSTATUS_DATA_BOX) {
        work->boxPartyPkm = boxPkmRegenToPartyPkm(PokemonStatus_GetBoxPkm(work), work->heapId);
    } else {
        work->boxPartyPkm = NULL;
    }
    PokemonStatus_InitGraphics(work);
    work->sub = PokemonStatusSub_Create(work);
    work->info = PokemonStatusInfo_Create(work);
    work->skill = PokemonStatusSkill_Create(work);
    work->ribbon = PokemonStatusRibbon_Create(work);
    PokemonStatus_LoadResources(work);
    PokemonStatus_InitText(work);
    PokemonStatus_CreateActors(work);
    work->vblankTcb = GFL_VBlankTCBAdd(PokemonStatus_VBlank, work, 8);
    work->plttAnimPhase = 0;
    MIi_CpuCopy16((void *)(HW_OBJ_PLTT + 0x6c), work->cursorPlttSrc, 12);
    MIi_CpuCopy16((void *)(HW_OBJ_PLTT + 0x160), work->tabPlttSrc, sizeof(work->tabPlttSrc));
    MIi_CpuCopy16((void *)(HW_OBJ_PLTT + 0x1a0), work->buttonPltt, sizeof(work->buttonPltt));
    MIi_CpuCopy16((void *)(HW_OBJ_PLTT + 0x1a0), work->buttonPlttSrc, sizeof(work->buttonPlttSrc));
    PokemonStatus_LoadPokemon(work);
    if (work->param->mode == PSTATUS_MODE_FORGET_MOVE) {
        work->page = PSTATUS_PAGE_FORGET;
        PokemonStatusSub_Load(work, work->sub);
        PokemonStatusSkill_LoadForget(work, work->skill);
        PokemonStatusRibbon_LoadPokemon(work, work->ribbon);
    } else {
        work->page = work->param->page;
        if (work->page < PSTATUS_PAGE_FORGET) {
            for (i = 0; i < 3; i++) {
                work->shortcutRegistered[i] =
                    GameData_IsShortcutRegistered(work->param->gameData, SHORTCUT_PSTATUS_INFO + i);
            }
        }
        PokemonStatusSub_Load(work, work->sub);
        PokemonStatusRibbon_LoadPokemon(work, work->ribbon);
        switch (work->page) {
        case PSTATUS_PAGE_INFO:
            PokemonStatusInfo_Load(work, work->info);
            break;
        case PSTATUS_PAGE_SKILL:
            PokemonStatusSkill_Load(work, work->skill);
            break;
        case PSTATUS_PAGE_RIBBON:
            PokemonStatusRibbon_Load(work, work->ribbon);
            break;
        default:
            work->page = PSTATUS_PAGE_INFO;
            PokemonStatusInfo_Load(work, work->info);
            break;
        }
    }
    GFL_NetSetIconScreen(TRUE, work->heapId);
    return TRUE;
}

BOOL PokemonStatus_Exit(PokemonStatusWork *work) {
    u8 i;

    GFL_TCBRemove(work->vblankTcb);
    work->param->partyIndex = work->partyIndex;
    PokemonStatus_FreeActors(work);
    PokemonStatus_ExitText(work);
    PokemonStatus_FreeResources(work);
    PokemonStatusRibbon_UnloadPokemon(work, work->ribbon);
    PokemonStatusRibbon_Free(work, work->ribbon);
    PokemonStatusSkill_Free(work, work->skill);
    PokemonStatusInfo_Free(work, work->info);
    PokemonStatusSub_Free(work, work->sub);
    PokemonStatus_ExitGraphics(work);
    if (work->page < PSTATUS_PAGE_FORGET) {
        for (i = 0; i < 3; i++) {
            GameData_SetKeyItemRegistration(work->param->gameData, SHORTCUT_PSTATUS_INFO + i,
                                            work->shortcutRegistered[i]);
        }
    }
    if (work->canForgetHm == TRUE) {
        work->param->mode = PSTATUS_MODE_FORGET_HM;
        work->canForgetHm = FALSE;
    }
    GCTX_HIDSetUsingTouch(work->isTouch);
    if (work->boxPartyPkm != NULL) {
        GFL_HeapFree(work->boxPartyPkm);
    }
    return TRUE;
}

int PokemonStatus_Main(PokemonStatusWork *work) {
    u32 vblankCount;

    work->previousTouchX = work->touchX;
    work->previousTouchY = work->touchY;
    GFL_HIDGetTouchHeldPoint(&work->touchX, &work->touchY);
    switch (work->seq) {
    case PSTA_SEQUENCE_FADE_IN:
        if (work->isRedrawing == TRUE) {
            PokemonStatus_UpdateRedraw(work);
        } else {
            GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, work->heapId);
            work->seq = PSTA_SEQUENCE_WAIT_FADE_IN;
        }
        break;
    case PSTA_SEQUENCE_WAIT_FADE_IN:
        if (GFL_WipeIsFinished() == TRUE) {
            work->seq = PSTA_SEQUENCE_MAIN;
        }
        break;
    case PSTA_SEQUENCE_EXIT:
        if (work->pressedButton == NULL || CellActor_IsAnimActive(work->pressedButton) == FALSE ||
            work->param->forceExit == TRUE) {
            GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, work->heapId);
            work->seq = PSTA_SEQUENCE_WAIT_FADE_OUT;
        }
        break;
    case PSTA_SEQUENCE_WAIT_FADE_OUT:
        if (GFL_WipeIsFinished() == TRUE) {
            return work->exitResult;
        }
        break;
    case PSTA_SEQUENCE_MAIN:
        PokemonStatus_CheckTouch(work);
        if (work->isRedrawing == TRUE) {
            PokemonStatus_UpdateRedraw(work);
            break;
        }
        PokemonStatusSub_Main(work, work->sub);
        if (work->param->forceExit == TRUE) {
            work->exitResult = PSTATUS_RESULT_BACK;
            work->seq = PSTA_SEQUENCE_EXIT;
        }
        PokemonStatus_HandleInput(work);
        if (work->isRedrawing == FALSE) {
            switch (work->shownPage) {
            case PSTATUS_PAGE_INFO:
                PokemonStatusInfo_Main(work, work->info);
                break;
            case PSTATUS_PAGE_SKILL:
            case PSTATUS_PAGE_FORGET:
                PokemonStatusSkill_Main(work, work->skill);
                break;
            case PSTATUS_PAGE_RIBBON:
                PokemonStatusRibbon_Main(work, work->ribbon);
                break;
            }
        }
        break;
    }
    PrintQueue_Main(work->printQueue);
    CellActorSystem_Draw();
    MultiCellSpriteSystem_Update(work->multiCellSpriteSystem);
    GFL_G3DSystemReset();
    GFL_G3DSystemMtxViewFlush();
    MultiCellSpriteSystem_Draw(work->multiCellSpriteSystem);
    GFL_G3DSystemRequestSwapBuffers();
    vblankCount = OS_GetVBlankCount();
    work->bgScrollFrames += (u8)(vblankCount - work->lastVBlankCount);
    work->lastVBlankCount = vblankCount;
    while (work->bgScrollFrames >= 4) {
        GFL_BGSystemMoveBGRequest(3, BG_MOVE_RIGHT, 1);
        GFL_BGSystemMoveBGRequest(3, BG_MOVE_DOWN, 1);
        GFL_BGSystemMoveBGRequest(7, BG_MOVE_RIGHT, 1);
        GFL_BGSystemMoveBGRequest(7, BG_MOVE_DOWN, 1);
        work->bgScrollFrames -= 4;
    }
    if (work->upPressed == TRUE && CellActor_IsAnimActive(work->buttons[PSTA_BUTTON_UP]) == FALSE) {
        if (PokemonStatus_FindPokemon(work, PSTA_DIRECTION_UP, NULL) == TRUE) {
            CellActor_SetSequence(work->buttons[PSTA_BUTTON_UP], 3);
        } else {
            CellActor_SetSequence(work->buttons[PSTA_BUTTON_UP], 17);
        }
        work->upPressed = FALSE;
    }
    if (work->downPressed == TRUE && CellActor_IsAnimActive(work->buttons[PSTA_BUTTON_DOWN]) == FALSE) {
        if (PokemonStatus_FindPokemon(work, PSTA_DIRECTION_DOWN, NULL) == TRUE) {
            CellActor_SetSequence(work->buttons[PSTA_BUTTON_DOWN], 2);
        } else {
            CellActor_SetSequence(work->buttons[PSTA_BUTTON_DOWN], 16);
        }
        work->downPressed = FALSE;
    }
    PokemonStatus_AnimatePalettes(work);
    return 0;
}

static void PokemonStatus_VBlank(TCB *tcb, void *data) {
    CellActorSystem_VBlank();
}

static void PokemonStatus_InitGraphics(PokemonStatusWork *work) {
    CellActorSystemSetup cellActorSetup;

    GFL_BGSystemDisableAllA();
    GFL_BGSystemDisableAllB();
    GX_SetVisiblePlane(0);
    GXS_SetVisiblePlane(0);
    Wipe_SetScreenCovered(0, 0);
    Wipe_SetScreenCovered(1, 0);
    Wipe_HideWindows(0);
    Wipe_HideWindows(1);
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetDispSelect(GX_DISP_SELECT_SUB_MAIN);
    GFL_BGSystemSetVRAMBanks(&sPokemonStatusVRAMConfig);
    GFL_BGSystemCreate(work->heapId);
    BmpWindow_InitAllocator(work->heapId);
    GFL_BGSystemSetLCDConfig(&sPokemonStatusLCDConfig);
    PokemonStatus_CreateBG(&sPokemonStatusBG1Setup, 1, 0);
    PokemonStatus_CreateBG(&sPokemonStatusBG2Setup, 2, 0);
    PokemonStatus_CreateBG(&sPokemonStatusBG3Setup, 3, 0);
    GFL_BGSystemSetBGEnabled(0, TRUE);
    PokemonStatus_CreateBG(&sPokemonStatusBG4Setup, 4, 0);
    PokemonStatus_CreateBG(&sPokemonStatusBG5Setup, 5, 0);
    PokemonStatus_CreateBG(&sPokemonStatusBG6Setup, 6, 0);
    PokemonStatus_CreateBG(&sPokemonStatusBG7Setup, 7, 0);
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_PLANEMASK_BG2,
                       GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ, 13, 16);
    G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_PLANEMASK_BG2, GX_PLANEMASK_BG3, 13, 16);
    cellActorSetup = gCellActorSystemSetupSplitScreens;
    cellActorSetup.charCount = 110;
    CellActorSystem_Create(&cellActorSetup, &sPokemonStatusVRAMConfig, work->heapId);
    work->actorUnit = CellActorUnit_Create(96, 0, work->heapId);
    CellActorUnit_UseSystemRenderer(work->actorUnit);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
    GFL_G3DSystemCreate(FALSE, 2, FALSE, 1, 0, work->heapId, NULL);
    work->camera = GFL_G3DCameraCreate(G3DCAM_PROJECTION_ORTHO, FX32_CONST(192), 0, 0, FX32_CONST(256), FX32_CONST(128),
                                       FX32_CONST(512), 0, &sPokemonStatusCameraPosition, &sPokemonStatusCameraUp,
                                       &sPokemonStatusCameraTarget, work->heapId);
    GFL_G3DCameraFlush(work->camera);
    G3X_SetEdgeColorTable(sPokemonStatusEdgeColors);
    G3X_EdgeMarking(FALSE);
    GFL_G3DSystemSetSwapBufferParams(0, 0);
    GFL_BGSystemSet3DBGPriority(0);
    work->multiCellSpriteSystem = MultiCellSpriteSystem_Create(2, work->heapId);
    MultiCellSpriteSystem_SetTexBase(work->multiCellSpriteSystem, 0);
    MultiCellSpriteSystem_SetOffsetScale(work->multiCellSpriteSystem, 0x10000);
}

static void PokemonStatus_ExitGraphics(PokemonStatusWork *work) {
    NNS_GfdClearVramTransferManagerTask();
    MultiCellSpriteSystem_Free(work->multiCellSpriteSystem);
    GFL_G3DCameraFree(work->camera);
    GFL_G3DSystemFree();
    CellActorUnit_Delete(work->actorUnit);
    CellActorSystem_Delete();
    GFL_BGSystemReleaseBG(5);
    GFL_BGSystemReleaseBG(6);
    GFL_BGSystemReleaseBG(7);
    GFL_BGSystemReleaseBG(3);
    GFL_BGSystemReleaseBG(2);
    GFL_BGSystemReleaseBG(1);
    GFL_BGSystemReleaseBG(0);
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
}

static void PokemonStatus_CreateBG(const BGSetup *setup, u8 bg, u8 mode) {
    GFL_BGSystemCreateBG(bg, setup, mode);
    GFL_BGSystemSetBGEnabled(bg, TRUE);
    GFL_BGSystemClearBG(bg);
    GFL_BGSystemLoadScript(bg);
}

static void PokemonStatus_LoadResources(PokemonStatusWork *work) {
    u8 i;
    ArcTool *uiArc;
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_P_STATUS, work->heapId);

    GFL_G2DIOLoadArcNCLRDefault(arc, NCLR_MAIN_BG, 0, 0, 0, work->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 10, 2, 0, 0, FALSE, work->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 72, 3, 0, 0, FALSE, work->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, NCLR_SUB_BG, 4, 0, 0, work->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 12, 6, 0, 0, FALSE, work->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 11, 5, 0, 0, FALSE, work->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 73, 7, 0, 0, FALSE, work->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 67, 5, 0, 0, FALSE, work->heapId);
    work->clResources[PSTA_RESOURCE_PLTT(0)] = CellActorSystem_LoadPlttRange(arc, 5, 0, 0, 0, 4, work->heapId);
    work->clResources[PSTA_RESOURCE_PLTT(6)] = CellActorSystem_LoadPlttRange(arc, 7, 0, 0x160, 0, 2, work->heapId);
    work->clResources[PSTA_RESOURCE_PLTT(7)] = CellActorSystem_LoadPlttRange(arc, 8, 1, 0, 0, 5, work->heapId);
    work->clResources[PSTA_RESOURCE_PLTT(8)] = CellActorSystem_LoadPlttRange(arc, 6, 0, 0x1a0, 0, 1, work->heapId);
    work->clResources[PSTA_RESOURCE_PLTT(11)] = CellActorSystem_LoadPlttRange(arc, 4, 0, 0x1c0, 0, 1, work->heapId);
    work->clResources[PSTA_RESOURCE_CHAR(0)] = CellActorSystem_LoadChars(arc, 13, FALSE, 0, work->heapId);
    work->clResources[PSTA_RESOURCE_CHAR(8)] = CellActorSystem_LoadChars(arc, 17, FALSE, 0, work->heapId);
    work->clResources[PSTA_RESOURCE_CHAR(9)] = CellActorSystem_LoadChars(arc, 16, FALSE, 0, work->heapId);
    work->clResources[PSTA_RESOURCE_CHAR(12)] = CellActorSystem_LoadChars(arc, 15, FALSE, 0, work->heapId);
    work->clResources[PSTA_RESOURCE_CELL(0)] = CellActorSystem_LoadCellAnims(arc, 80, 131, work->heapId);
    work->clResources[PSTA_RESOURCE_CELL(7)] = CellActorSystem_LoadCellAnims(arc, 83, 134, work->heapId);
    work->clResources[PSTA_RESOURCE_CELL(8)] = CellActorSystem_LoadCellAnims(arc, 82, 133, work->heapId);
    work->clResources[PSTA_RESOURCE_CELL(11)] = CellActorSystem_LoadCellAnims(arc, 84, 135, work->heapId);
    work->clResources[PSTA_RESOURCE_CELL(12)] = CellActorSystem_LoadCellAnims(arc, 81, 132, work->heapId);

    uiArc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), work->heapId);
    GFL_G2DIOLoadArcNCLRDefault(uiArc, AppMenuCommon_GetBarBgPaletteFile(), 0, 0x120, 0x20, work->heapId);
    GFL_BGSystemLoadArcNCGRStatic(uiArc, AppMenuCommon_GetBarBgCharFile(), 1, 0, 0, FALSE, work->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(uiArc, AppMenuCommon_GetBarScreenFile(), 1, 0, 0, FALSE, work->heapId);
    GFL_BGSystemSetScriptPaletteNumber(1, 0, 21, 32, 3, 9);
    GFL_G2DIOLoadArcNCLRDefault(uiArc, 0, 4, 0x1a0, 0x20, work->heapId);
    work->clResources[PSTA_RESOURCE_PLTT(5)] = CellActorSystem_LoadPlttRange(uiArc, 1, 1, 0x100, 0, 1, work->heapId);
    work->clResources[PSTA_RESOURCE_CHAR(7)] = CellActorSystem_LoadChars(uiArc, 2, FALSE, 1, work->heapId);
    work->clResources[PSTA_RESOURCE_CELL(6)] = CellActorSystem_LoadCellAnims(uiArc, 5, 8, work->heapId);
    work->clResources[PSTA_RESOURCE_PLTT(3)] =
        CellActorSystem_LoadPlttRange(uiArc, AppMenuCommon_GetTypeIconPaletteFile(), 0, 0x100, 0, 3, work->heapId);
    work->clResources[PSTA_RESOURCE_PLTT(4)] =
        CellActorSystem_LoadPlttRange(uiArc, AppMenuCommon_GetTypeIconPaletteFile(), 1, 0xa0, 0, 3, work->heapId);
    work->clResources[PSTA_RESOURCE_CELL(4)] = CellActorSystem_LoadCellAnims(
        uiArc, AppMenuCommon_GetTypeIconCellFile(2), AppMenuCommon_GetTypeIconAnimFile(2), work->heapId);
    work->clResources[PSTA_RESOURCE_CELL(5)] = CellActorSystem_LoadCellAnims(
        uiArc, AppMenuCommon_GetTypeIconCellFile(0), AppMenuCommon_GetTypeIconAnimFile(0), work->heapId);
    for (i = 0; i < PSTA_TYPE_COUNT; i++) {
        work->typeIconChars[i] =
            CellActorSystem_LoadChars(uiArc, AppMenuCommon_GetTypeIconCharFile(i), FALSE, 0, work->heapId);
    }
    work->clResources[PSTA_RESOURCE_CHAR(4)] = CellActorSystem_LoadChars(uiArc, 56, FALSE, 1, work->heapId);
    work->clResources[PSTA_RESOURCE_CHAR(5)] = CellActorSystem_LoadChars(uiArc, 57, FALSE, 1, work->heapId);
    work->clResources[PSTA_RESOURCE_CHAR(6)] = CellActorSystem_LoadChars(uiArc, 58, FALSE, 1, work->heapId);
    work->clResources[PSTA_RESOURCE_CHAR(1)] =
        CellActorSystem_LoadChars(uiArc, AppMenuCommon_GetTouchBarCharFile(), FALSE, 0, work->heapId);
    work->clResources[PSTA_RESOURCE_CELL(1)] = CellActorSystem_LoadCellAnims(
        uiArc, AppMenuCommon_GetTouchBarCellFile(2), AppMenuCommon_GetTouchBarAnimFile(2), work->heapId);
    work->clResources[PSTA_RESOURCE_PLTT(9)] =
        CellActorSystem_LoadPlttRange(uiArc, AppMenuCommon_GetPokerusIconPaletteFile(), 0, 0xa0, 0, 1, work->heapId);
    work->clResources[PSTA_RESOURCE_CHAR(10)] =
        CellActorSystem_LoadChars(uiArc, AppMenuCommon_GetPokerusIconCharFile(2), FALSE, 0, work->heapId);
    work->clResources[PSTA_RESOURCE_CELL(9)] = CellActorSystem_LoadCellAnims(
        uiArc, AppMenuCommon_GetPokerusIconCellFile(2), AppMenuCommon_GetPokerusIconAnimFile(2), work->heapId);
    work->clResources[PSTA_RESOURCE_PLTT(2)] =
        CellActorSystem_LoadPlttRange(uiArc, AppMenuCommon_GetMarkingIconPaletteFile(), 0, 0xc0, 0, 1, work->heapId);
    work->clResources[PSTA_RESOURCE_CHAR(3)] =
        CellActorSystem_LoadChars(uiArc, AppMenuCommon_GetMarkingIconCharFile(2), FALSE, 0, work->heapId);
    work->clResources[PSTA_RESOURCE_CELL(3)] = CellActorSystem_LoadCellAnims(
        uiArc, AppMenuCommon_GetMarkingIconCellFile(2), AppMenuCommon_GetMarkingIconAnimFile(2), work->heapId);
    work->clResources[PSTA_RESOURCE_PLTT(10)] =
        CellActorSystem_LoadPlttRange(uiArc, AppMenuCommon_GetStatusIconPaletteFile(), 0, 0x80, 0, 1, work->heapId);
    work->clResources[PSTA_RESOURCE_CHAR(11)] =
        CellActorSystem_LoadChars(uiArc, AppMenuCommon_GetStatusIconCharFile(), FALSE, 0, work->heapId);
    work->clResources[PSTA_RESOURCE_CELL(10)] = CellActorSystem_LoadCellAnims(
        uiArc, AppMenuCommon_GetStatusIconCellFile(2), AppMenuCommon_GetStatusIconAnimFile(2), work->heapId);
    work->clResources[PSTA_RESOURCE_PLTT(1)] =
        CellActorSystem_LoadPlttRange(uiArc, AppMenuCommon_GetBallPaletteFile(1), 0, 0xe0, 0, 1, work->heapId);
    work->clResources[PSTA_RESOURCE_CHAR(2)] =
        CellActorSystem_LoadChars(uiArc, AppMenuCommon_GetBallCharFile(1), FALSE, 0, work->heapId);
    work->clResources[PSTA_RESOURCE_CELL(2)] = CellActorSystem_LoadCellAnims(
        uiArc, AppMenuCommon_GetBallCellFile(1, 2), AppMenuCommon_GetBallAnimFile(1, 2), work->heapId);
    GFL_ArcToolFree(uiArc);

    PokemonStatusSub_LoadResources(work, work->sub, arc);
    PokemonStatusInfo_LoadResources(work, work->info, arc);
    PokemonStatusSkill_LoadResources(work, work->skill, arc);
    PokemonStatusRibbon_LoadResources(work, work->ribbon, arc);
    GFL_ArcToolFree(arc);
}

static void PokemonStatus_FreeResources(PokemonStatusWork *work) {
    u8 i;

    PokemonStatusRibbon_FreeResources(work, work->ribbon);
    PokemonStatusSkill_FreeResources(work, work->skill);
    PokemonStatusInfo_FreeResources(work, work->info);
    PokemonStatusSub_FreeResources(work, work->sub);
    for (i = PSTA_RESOURCE_PLTT(0); i <= PSTA_RESOURCE_PLTT(11); i++) {
        CellActorSystem_FreePltt(work->clResources[i]);
    }
    for (i = PSTA_RESOURCE_CHAR(0); i <= PSTA_RESOURCE_CHAR(12); i++) {
        CellActorSystem_FreeChars(work->clResources[i]);
    }
    for (i = PSTA_RESOURCE_CELL(0); i <= PSTA_RESOURCE_CELL(12); i++) {
        CellActorSystem_FreeCellAnims(work->clResources[i]);
    }
    for (i = 0; i < PSTA_TYPE_COUNT; i++) {
        CellActorSystem_FreeChars(work->typeIconChars[i]);
    }
}

static void PokemonStatus_CreateActors(PokemonStatusWork *work) {
    u8 sequences[PSTA_BUTTON_COUNT] = { 0, 1, 2, 6, 3, 2, 0, 1 };
    u8 xs[PSTA_BUTTON_COUNT] = { 0, 40, 80, 124, 144, 168, 200, 232 };
    CellActorSetup setup;
    u8 i;
    u32 chars;
    u32 cellAnims;

    setup.priority = 10;
    setup.bgPriority = 0;
    for (i = 0; i < PSTA_BUTTON_COUNT; i++) {
        if (i <= PSTA_BUTTON_RIBBON) {
            chars = work->clResources[PSTA_RESOURCE_CHAR(0)];
            cellAnims = work->clResources[PSTA_RESOURCE_CELL(0)];
        } else {
            chars = work->clResources[PSTA_RESOURCE_CHAR(1)];
            cellAnims = work->clResources[PSTA_RESOURCE_CELL(1)];
        }
        setup.x = xs[i];
        setup.y = i == PSTA_BUTTON_SHORTCUT ? 172 : 168;
        setup.sequence = sequences[i];
        work->buttons[i] = CellActor_Create(work->actorUnit, chars, work->clResources[PSTA_RESOURCE_PLTT(0)], cellAnims,
                                            &setup, 0, work->heapId);
        CellActor_SetAutoAnim(work->buttons[i], TRUE);
        CellActor_SetVisible(work->buttons[i], TRUE);
    }
    setup.x = 0;
    setup.y = 0;
    setup.sequence = 0;
    work->typeIcons[0] =
        CellActor_Create(work->actorUnit, work->typeIconChars[0], work->clResources[PSTA_RESOURCE_PLTT(3)],
                         work->clResources[PSTA_RESOURCE_CELL(4)], &setup, 0, work->heapId);
    work->typeIcons[1] =
        CellActor_Create(work->actorUnit, work->typeIconChars[0], work->clResources[PSTA_RESOURCE_PLTT(3)],
                         work->clResources[PSTA_RESOURCE_CELL(4)], &setup, 0, work->heapId);
    for (i = 0; i < 2; i++) {
        CellActor_SetVisible(work->typeIcons[i], FALSE);
    }
    if (work->param->mode == PSTATUS_MODE_FORGET_MOVE) {
        for (i = 0; i < PSTA_BUTTON_COUNT; i++) {
            if (i != PSTA_BUTTON_BACK) {
                CellActor_SetVisible(work->buttons[i], FALSE);
            }
        }
    }
    if (PokemonStatus_IsFromFieldMenu(work) == FALSE) {
        CellActor_SetVisible(work->buttons[PSTA_BUTTON_CLOSE], FALSE);
        CellActor_SetVisible(work->buttons[PSTA_BUTTON_SHORTCUT], FALSE);
    }
    PokemonStatusSub_CreateActors(work, work->sub);
    PokemonStatusRibbon_CreateActors(work, work->ribbon);
    PokemonStatusSkill_CreateActors(work, work->skill);
}

static void PokemonStatus_FreeActors(PokemonStatusWork *work) {
    u8 i;

    PokemonStatusRibbon_FreeActors(work, work->ribbon);
    PokemonStatusSkill_FreeActors(work, work->skill);
    PokemonStatusSub_FreeActors(work, work->sub);
    for (i = 0; i < PSTA_BUTTON_COUNT; i++) {
        CellActor_Delete(work->buttons[i]);
    }
    for (i = 0; i < 2; i++) {
        CellActor_Delete(work->typeIcons[i]);
    }
}

static void PokemonStatus_InitText(PokemonStatusWork *work) {
    GXRgb *pltt;

    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, work->heapId);
    work->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_POKEMON_SUMMARY, work->heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 0x1c0, 0x20, work->heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 4, 0x1c0, 0x20, work->heapId);
    pltt = (GXRgb *)(HW_DB_BG_PLTT + 0x1c0);
    pltt[9] = GX_RGB(25, 18, 19);
    pltt[10] = GX_RGB(18, 18, 26);
    work->printQueue = PrintQueue_Create(0x1000, work->heapId);
}

static void PokemonStatus_ExitText(PokemonStatusWork *work) {
    PrintQueue_Clear(work->printQueue);
    PrintQueue_Free(work->printQueue);
    GFL_MessageDataFree(work->messageData);
    GFL_FontFree(work->font);
}

static void PokemonStatus_CheckTouch(PokemonStatusWork *work) {
    TouchRect rects[PSTA_BUTTON_COUNT + 1] = {
        { 168, 192, 0, 40 },
        { 168, 192, 40, 80 },
        { 168, 192, 80, 120 },
        { 168, 192, 120, 144 },
        { 168, 192, 144, 168 },
        { 168, 192, 168, 192 },
        // The last button's right edge is 256, which wraps to 0
        { 168, 192, 200, 224 },
        { 168, 192, 232, 0 },
        { TOUCH_RECT_END, 0, 0, 0 },
    };

    work->touchHit = GFL_HIDGetTouchPressedRect(rects);
}

static void PokemonStatus_HandleInput(PokemonStatusWork *work) {
    if (work->isInputEnabled == TRUE && PrintQueue_IsEmpty(work->printQueue) == TRUE &&
        PokemonStatus_HandleKeys(work) == FALSE) {
        PokemonStatus_HandleTouch(work);
    }
}

static BOOL PokemonStatus_HandleKeys(PokemonStatusWork *work) {
    int lastPage;

    if (GCTX_HIDGetTypedKeys() & PAD_KEY_DOWN) {
        if (PokemonStatus_ChangePokemon(work, PSTA_DIRECTION_DOWN) == TRUE) {
            PokemonStatus_StartRedraw(work);
            CellActor_SetSequence(work->buttons[PSTA_BUTTON_UP], 3);
            CellActor_SetSequence(work->buttons[PSTA_BUTTON_DOWN], 10);
            work->upPressed = FALSE;
            work->downPressed = TRUE;
            GFL_SoundSEPlay(SEQ_SE_SYS_37);
            work->isTouch = FALSE;
            return TRUE;
        }
    } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_UP) {
        if (PokemonStatus_ChangePokemon(work, PSTA_DIRECTION_UP) == TRUE) {
            PokemonStatus_StartRedraw(work);
            CellActor_SetSequence(work->buttons[PSTA_BUTTON_UP], 11);
            CellActor_SetSequence(work->buttons[PSTA_BUTTON_DOWN], 2);
            work->upPressed = TRUE;
            work->downPressed = FALSE;
            GFL_SoundSEPlay(SEQ_SE_SYS_37);
            work->isTouch = FALSE;
            return TRUE;
        }
    } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_RIGHT) {
        lastPage = PSTATUS_PAGE_RIBBON;
        if (work->hasRibbon == FALSE) {
            lastPage = PSTATUS_PAGE_SKILL;
        }
        if (work->page < lastPage && work->isEgg == FALSE) {
            work->page++;
            PokemonStatus_StartRedraw(work);
            GFL_SoundSEPlay(SEQ_SE_SYS_38);
            work->isTouch = FALSE;
            return TRUE;
        }
    } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_LEFT) {
        if (work->page > PSTATUS_PAGE_INFO && work->isEgg == FALSE) {
            work->page--;
            PokemonStatus_StartRedraw(work);
            GFL_SoundSEPlay(SEQ_SE_SYS_38);
            work->isTouch = FALSE;
            return TRUE;
        }
    } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        work->exitResult = PSTATUS_RESULT_BACK;
        work->param->result = PSTATUS_RESULT_BACK;
        work->seq = PSTA_SEQUENCE_EXIT;
        CellActor_SetSequence(work->buttons[PSTA_BUTTON_BACK], 9);
        work->pressedButton = work->buttons[PSTA_BUTTON_BACK];
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        work->isTouch = FALSE;
        return TRUE;
    } else if ((GCTX_HIDGetPressedKeys() & PAD_BUTTON_X) && PokemonStatus_IsFromFieldMenu(work) == TRUE) {
        work->exitResult = PSTATUS_RESULT_CLOSE;
        work->param->result = PSTATUS_RESULT_CLOSE;
        work->seq = PSTA_SEQUENCE_EXIT;
        CellActor_SetSequence(work->buttons[PSTA_BUTTON_CLOSE], 8);
        work->pressedButton = work->buttons[PSTA_BUTTON_CLOSE];
        GFL_SoundSEPlay(SEQ_SE_CLOSE1);
        work->isTouch = FALSE;
        return TRUE;
    } else if ((GCTX_HIDGetPressedKeys() & PAD_BUTTON_Y) && PokemonStatus_IsFromFieldMenu(work) == TRUE) {
        if (work->page < PSTATUS_PAGE_FORGET) {
            if (work->shortcutRegistered[work->page] == TRUE) {
                work->shortcutRegistered[work->page] = FALSE;
                CellActor_SetSequence(work->buttons[PSTA_BUTTON_SHORTCUT], 6);
            } else {
                work->shortcutRegistered[work->page] = TRUE;
                CellActor_SetSequence(work->buttons[PSTA_BUTTON_SHORTCUT], 7);
            }
            GFL_SoundSEPlay(SEQ_SE_SYS_07);
            work->isTouch = FALSE;
        }
        return TRUE;
    }
    return FALSE;
}

static void PokemonStatus_HandleTouch(PokemonStatusWork *work) {
    switch (work->touchHit) {
    case PSTA_BUTTON_INFO:
        if (work->page != PSTATUS_PAGE_INFO) {
            work->page = PSTATUS_PAGE_INFO;
            PokemonStatus_StartRedraw(work);
            GFL_SoundSEPlay(SEQ_SE_SYS_38);
            work->isTouch = TRUE;
        }
        break;
    case PSTA_BUTTON_SKILL:
        if (work->page != PSTATUS_PAGE_SKILL && work->isEgg == FALSE) {
            work->page = PSTATUS_PAGE_SKILL;
            PokemonStatus_StartRedraw(work);
            GFL_SoundSEPlay(SEQ_SE_SYS_38);
            work->isTouch = TRUE;
        }
        break;
    case PSTA_BUTTON_RIBBON:
        if (work->page != PSTATUS_PAGE_RIBBON && work->isEgg == FALSE && work->hasRibbon == TRUE) {
            work->page = PSTATUS_PAGE_RIBBON;
            PokemonStatus_StartRedraw(work);
            GFL_SoundSEPlay(SEQ_SE_SYS_38);
            work->isTouch = TRUE;
        }
        break;
    case PSTA_BUTTON_SHORTCUT:
        if (work->page < PSTATUS_PAGE_FORGET && PokemonStatus_IsFromFieldMenu(work) == TRUE) {
            if (work->shortcutRegistered[work->page] == TRUE) {
                work->shortcutRegistered[work->page] = FALSE;
                CellActor_SetSequence(work->buttons[PSTA_BUTTON_SHORTCUT], 6);
            } else {
                work->shortcutRegistered[work->page] = TRUE;
                CellActor_SetSequence(work->buttons[PSTA_BUTTON_SHORTCUT], 7);
            }
            GFL_SoundSEPlay(SEQ_SE_SYS_07);
            work->isTouch = TRUE;
        }
        break;
    case PSTA_BUTTON_UP:
        if (PokemonStatus_ChangePokemon(work, PSTA_DIRECTION_UP) == TRUE) {
            PokemonStatus_StartRedraw(work);
            CellActor_SetSequence(work->buttons[PSTA_BUTTON_UP], 11);
            CellActor_SetSequence(work->buttons[PSTA_BUTTON_DOWN], 2);
            work->upPressed = TRUE;
            work->downPressed = FALSE;
            GFL_SoundSEPlay(SEQ_SE_SYS_37);
            work->isTouch = TRUE;
        }
        break;
    case PSTA_BUTTON_DOWN:
        if (PokemonStatus_ChangePokemon(work, PSTA_DIRECTION_DOWN) == TRUE) {
            PokemonStatus_StartRedraw(work);
            CellActor_SetSequence(work->buttons[PSTA_BUTTON_UP], 3);
            CellActor_SetSequence(work->buttons[PSTA_BUTTON_DOWN], 10);
            work->upPressed = FALSE;
            work->downPressed = TRUE;
            GFL_SoundSEPlay(SEQ_SE_SYS_37);
            work->isTouch = TRUE;
        }
        break;
    case PSTA_BUTTON_CLOSE:
        if (PokemonStatus_IsFromFieldMenu(work) == TRUE) {
            work->exitResult = PSTATUS_RESULT_CLOSE;
            work->param->result = PSTATUS_RESULT_CLOSE;
            work->seq = PSTA_SEQUENCE_EXIT;
            CellActor_SetSequence(work->buttons[PSTA_BUTTON_CLOSE], 8);
            work->pressedButton = work->buttons[PSTA_BUTTON_CLOSE];
            GFL_SoundSEPlay(SEQ_SE_CLOSE1);
            work->isTouch = TRUE;
        }
        break;
    case PSTA_BUTTON_BACK:
        work->exitResult = PSTATUS_RESULT_BACK;
        work->param->result = PSTATUS_RESULT_BACK;
        work->seq = PSTA_SEQUENCE_EXIT;
        CellActor_SetSequence(work->buttons[PSTA_BUTTON_BACK], 9);
        work->pressedButton = work->buttons[PSTA_BUTTON_BACK];
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        work->isTouch = TRUE;
        break;
    }
}

static void PokemonStatus_AnimatePalettes(PokemonStatusWork *work) {
    f32 ratio;
    u8 i;

    if (work->plttAnimPhase + 0x400 >= 0x10000) {
        work->plttAnimPhase = work->plttAnimPhase + 0x400 - 0x10000;
    } else {
        work->plttAnimPhase += 0x400;
    }
    {
        u16 startColors[4] = { GX_RGB(20, 20, 22), GX_RGB(16, 16, 18), GX_RGB(12, 12, 14), GX_RGB(13, 13, 14) };
        u16 endColors[4] = { GX_RGB(31, 31, 31), GX_RGB(31, 31, 31), GX_RGB(18, 18, 23), GX_RGB(17, 17, 20) };

        ratio = (f32)((FX_SinIdx(work->plttAnimPhase) + FX32_ONE) / 2) / 4096.0f;

        for (i = 0; i < 4; i++) {
            s8 r;
            s8 g;
            s8 b;

            r = startColors[i] & GX_RGB_R_MASK;
            g = (startColors[i] & GX_RGB_G_MASK) >> GX_RGB_G_SHIFT;
            b = (startColors[i] & GX_RGB_B_MASK) >> GX_RGB_B_SHIFT;
            r = r + ratio * ((s8)(endColors[i] & GX_RGB_R_MASK) - r);
            g = g + ratio * ((s8)((endColors[i] & GX_RGB_G_MASK) >> GX_RGB_G_SHIFT) - g);
            b = b + ratio * ((s8)((endColors[i] & GX_RGB_B_MASK) >> GX_RGB_B_SHIFT) - b);
            if (r < 0) {
                r = 0;
            }
            if (g < 0) {
                g = 0;
            }
            if (b < 0) {
                b = 0;
            }
            if (r > 31) {
                r = 31;
            }
            if (g > 31) {
                g = 31;
            }
            if (b > 31) {
                b = 31;
            }
            work->cursorPltt[i] = GX_RGB(r, g, b);
        }
        NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_OBJ_PLTT_MAIN, 0x6c, work->cursorPltt,
                                           sizeof(work->cursorPltt));
    }
    for (i = 0; i < 16; i++) {
        s8 r;
        s8 g;
        s8 b;

        r = work->tabPlttSrc[0][i] & GX_RGB_R_MASK;
        g = (work->tabPlttSrc[0][i] & GX_RGB_G_MASK) >> GX_RGB_G_SHIFT;
        b = (work->tabPlttSrc[0][i] & GX_RGB_B_MASK) >> GX_RGB_B_SHIFT;
        r = r + ratio * ((s8)(work->tabPlttSrc[1][i] & GX_RGB_R_MASK) - r);
        g = g + ratio * ((s8)((work->tabPlttSrc[1][i] & GX_RGB_G_MASK) >> GX_RGB_G_SHIFT) - g);
        b = b + ratio * ((s8)((work->tabPlttSrc[1][i] & GX_RGB_B_MASK) >> GX_RGB_B_SHIFT) - b);
        if (r < 0) {
            r = 0;
        }
        if (g < 0) {
            g = 0;
        }
        if (b < 0) {
            b = 0;
        }
        if (r > 31) {
            r = 31;
        }
        if (g > 31) {
            g = 31;
        }
        if (b > 31) {
            b = 31;
        }
        work->tabPltt[i] = GX_RGB(r, g, b);
    }
    NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_OBJ_PLTT_MAIN, 0x180, work->tabPltt, sizeof(work->tabPltt));

    for (i = 12; i <= 14; i++) {
        s8 r;
        s8 g;
        s8 b;
        s8 endR;
        s8 endG;
        s8 endB;

        r = work->buttonPlttSrc[i] & GX_RGB_R_MASK;
        g = (work->buttonPlttSrc[i] & GX_RGB_G_MASK) >> GX_RGB_G_SHIFT;
        b = (work->buttonPlttSrc[i] & GX_RGB_B_MASK) >> GX_RGB_B_SHIFT;
        endR = (work->buttonPlttSrc[i] & GX_RGB_R_MASK) + 10;
        endG = ((work->buttonPlttSrc[i] & GX_RGB_G_MASK) >> GX_RGB_G_SHIFT) + 10;
        endB = ((work->buttonPlttSrc[i] & GX_RGB_B_MASK) >> GX_RGB_B_SHIFT) + 10;
        if (endR > 31) {
            endR = 31;
        }
        if (endG > 31) {
            endG = 31;
        }
        if (endB > 31) {
            endB = 31;
        }
        r = r + ratio * (endR - r);
        g = g + ratio * (endG - g);
        b = b + ratio * (endB - b);
        if (r < 0) {
            r = 0;
        }
        if (g < 0) {
            g = 0;
        }
        if (b < 0) {
            b = 0;
        }
        if (r > 31) {
            r = 31;
        }
        if (g > 31) {
            g = 31;
        }
        if (b > 31) {
            b = 31;
        }
        work->buttonPltt[i] = GX_RGB(r, g, b);
    }
    NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_OBJ_PLTT_MAIN, 0x1a0, work->buttonPltt, sizeof(work->buttonPltt));
}

void PokemonStatus_EnableInput(PokemonStatusWork *work, BOOL enable) {
    work->isInputEnabled = enable;
    if (enable == FALSE) {
        CellActor_SetVisible(work->buttons[PSTA_BUTTON_INFO], FALSE);
        CellActor_SetVisible(work->buttons[PSTA_BUTTON_SKILL], FALSE);
        CellActor_SetVisible(work->buttons[PSTA_BUTTON_RIBBON], FALSE);
        CellActor_SetVisible(work->buttons[PSTA_BUTTON_SHORTCUT], FALSE);
        CellActor_SetVisible(work->buttons[PSTA_BUTTON_UP], FALSE);
        CellActor_SetVisible(work->buttons[PSTA_BUTTON_DOWN], FALSE);
        CellActor_SetVisible(work->buttons[PSTA_BUTTON_CLOSE], FALSE);
    } else {
        CellActor_SetVisible(work->buttons[PSTA_BUTTON_INFO], TRUE);
        CellActor_SetVisible(work->buttons[PSTA_BUTTON_SKILL], TRUE);
        if (work->hasRibbon == TRUE) {
            CellActor_SetVisible(work->buttons[PSTA_BUTTON_RIBBON], TRUE);
        }
        CellActor_SetVisible(work->buttons[PSTA_BUTTON_UP], TRUE);
        CellActor_SetVisible(work->buttons[PSTA_BUTTON_DOWN], TRUE);
        if (PokemonStatus_IsFromFieldMenu(work) == TRUE) {
            CellActor_SetVisible(work->buttons[PSTA_BUTTON_SHORTCUT], TRUE);
            CellActor_SetVisible(work->buttons[PSTA_BUTTON_CLOSE], TRUE);
        }
    }
}

static BOOL PokemonStatus_ChangePokemon(PokemonStatusWork *work, u8 dir) {
    u16 index;
    BOOL found = PokemonStatus_FindPokemon(work, dir, &index);

    if (found == TRUE) {
        work->partyIndex = index;
        if (work->param->dataType == PSTATUS_DATA_BOX) {
            if (work->boxPartyPkm != NULL) {
                PokemonParty_ClearPkm(work->boxPartyPkm);
                GFL_HeapFree(work->boxPartyPkm);
            }
            work->boxPartyPkm = boxPkmRegenToPartyPkm(PokemonStatus_GetBoxPkm(work), work->heapId);
        }
        PokemonStatus_LoadPokemon(work);
    }
    return found;
}

static BOOL PokemonStatus_FindPokemon(PokemonStatusWork *work, u8 dir, u16 *index) {
    BOOL done = FALSE;
    BOOL found = FALSE;
    u16 start = work->partyIndex;
    BoxPkm *pkm;

    while (done == FALSE) {
        if (dir == PSTA_DIRECTION_DOWN && work->partyIndex >= work->param->partyCount - 1) {
            done = TRUE;
        } else if (dir == PSTA_DIRECTION_UP && work->partyIndex == 0) {
            done = TRUE;
        } else {
            if (dir == PSTA_DIRECTION_DOWN) {
                work->partyIndex++;
            } else {
                work->partyIndex--;
            }
            pkm = PokemonStatus_GetBoxPkm(work);
            if (PML_PkmGetParam(pkm, PKM_PARAM_SPECIES_VALID, NULL) != 0) {
                if (PML_PkmGetParam(pkm, PKM_PARAM_IS_EGG, NULL) != TRUE || work->page == PSTATUS_PAGE_INFO) {
                    if (work->page != PSTATUS_PAGE_RIBBON || PokemonStatus_HasRibbon(work, pkm) != FALSE) {
                        done = TRUE;
                        found = TRUE;
                    }
                }
            }
        }
    }
    if (index != NULL) {
        *index = work->partyIndex;
    }
    work->partyIndex = start;
    return found;
}

static void PokemonStatus_LoadPokemon(PokemonStatusWork *work) {
    PartyPkm *pkm = PokemonStatus_GetPartyPkm(work);
    BoxPkm *boxPkm = PokemonStatus_GetBoxPkm(work);

    PokemonStatus_SetDecrypted(work, TRUE);
    work->isEgg = PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL);
    work->happiness = PokemonParty_GetParam(pkm, PKM_PARAM_HAPPINESS, NULL);
    work->hasRibbon = PokemonStatus_HasRibbon(work, boxPkm);
    PokemonStatus_SetDecrypted(work, FALSE);
    work->playCry = TRUE;
}

static void PokemonStatus_StartRedraw(PokemonStatusWork *work) {
    PokemonStatus_SetDecrypted(work, TRUE);
    if (work->shownPartyIndex != work->partyIndex) {
        if (work->shownPartyIndex != PSTATUS_PARTY_INDEX_NONE) {
            PokemonStatusSub_Unload(work, work->sub);
            PokemonStatusRibbon_UnloadPokemon(work, work->ribbon);
        }
        PokemonStatusSub_Load(work, work->sub);
        PokemonStatusRibbon_LoadPokemon(work, work->ribbon);
    }
    switch (work->shownPage) {
    case PSTATUS_PAGE_INFO:
        PokemonStatusInfo_Unload(work, work->info);
        break;
    case PSTATUS_PAGE_SKILL:
        PokemonStatusSkill_Unload(work, work->skill);
        break;
    case PSTATUS_PAGE_RIBBON:
        PokemonStatusRibbon_Unload(work, work->ribbon);
        break;
    case PSTATUS_PAGE_FORGET:
        PokemonStatusSkill_UnloadForget(work, work->skill);
        break;
    }
    switch (work->page) {
    case PSTATUS_PAGE_INFO:
        PokemonStatusInfo_Load(work, work->info);
        break;
    case PSTATUS_PAGE_SKILL:
        PokemonStatusSkill_Load(work, work->skill);
        break;
    case PSTATUS_PAGE_RIBBON:
        PokemonStatusRibbon_Load(work, work->ribbon);
        break;
    case PSTATUS_PAGE_FORGET:
        PokemonStatusSkill_LoadForget(work, work->skill);
        break;
    }
    if (work->shownPage != work->page) {
        work->mosaicState = PSTA_MOSAIC_IN;
        work->mosaicLevel = 0;
        G2_BG2Mosaic(TRUE);
        G2S_BG1Mosaic(TRUE);
        G2S_BG2Mosaic(TRUE);
    }
    PokemonStatus_SetDecrypted(work, FALSE);
    work->isRedrawing = TRUE;
}

static void PokemonStatus_UpdateRedraw(PokemonStatusWork *work) {
    PartyPkm *pkm;
    u32 species;
    u32 form;
    PokemonVoiceChatterInfo chatter;

    if (work->mosaicState == PSTA_MOSAIC_IN) {
        work->mosaicLevel++;
        G2_SetBGMosaicSize(work->mosaicLevel, work->mosaicLevel * 2);
        G2S_SetBGMosaicSize(work->mosaicLevel, work->mosaicLevel * 2);
        if (work->mosaicLevel >= 3) {
            work->mosaicState = PSTA_MOSAIC_REDRAW;
        }
    }
    if (work->mosaicState == PSTA_MOSAIC_OUT) {
        work->mosaicLevel--;
        G2_SetBGMosaicSize(work->mosaicLevel, work->mosaicLevel * 2);
        G2S_SetBGMosaicSize(work->mosaicLevel, work->mosaicLevel * 2);
        if (work->mosaicLevel == 0) {
            work->isRedrawing = FALSE;
            work->mosaicState = PSTA_MOSAIC_NONE;
            return;
        }
    }
    if (PrintQueue_IsEmpty(work->printQueue) != TRUE ||
        (work->mosaicState != PSTA_MOSAIC_REDRAW && work->mosaicState != PSTA_MOSAIC_NONE)) {
        return;
    }
    if (work->shownPartyIndex != work->partyIndex) {
        if (work->shownPartyIndex != PSTATUS_PARTY_INDEX_NONE) {
            PokemonStatusSub_Clear(work, work->sub);
        }
        PokemonStatusSub_Draw(work, work->sub);
        work->shownPartyIndex = work->partyIndex;
    }
    switch (work->shownPage) {
    case PSTATUS_PAGE_INFO:
        PokemonStatusInfo_Clear(work, work->info);
        break;
    case PSTATUS_PAGE_SKILL:
        PokemonStatusSkill_Clear(work, work->skill);
        break;
    case PSTATUS_PAGE_RIBBON:
        PokemonStatusRibbon_Clear(work, work->ribbon);
        break;
    case PSTATUS_PAGE_FORGET:
        PokemonStatusSkill_ClearForget(work, work->skill);
        break;
    }
    switch (work->page) {
    case PSTATUS_PAGE_INFO:
        PokemonStatusInfo_Draw(work, work->info);
        break;
    case PSTATUS_PAGE_SKILL:
        PokemonStatusSkill_Draw(work, work->skill);
        break;
    case PSTATUS_PAGE_RIBBON:
        PokemonStatusRibbon_Draw(work, work->ribbon);
        break;
    case PSTATUS_PAGE_FORGET:
        PokemonStatusSkill_DrawForget(work, work->skill);
        break;
    }
    if (work->isEgg == FALSE && work->param->mode != PSTATUS_MODE_FORGET_MOVE) {
        CellActor_SetVisible(work->buttons[PSTA_BUTTON_SKILL], TRUE);
        if (work->hasRibbon == FALSE) {
            CellActor_SetVisible(work->buttons[PSTA_BUTTON_RIBBON], FALSE);
        } else {
            CellActor_SetVisible(work->buttons[PSTA_BUTTON_RIBBON], TRUE);
        }
    } else {
        CellActor_SetVisible(work->buttons[PSTA_BUTTON_SKILL], FALSE);
        CellActor_SetVisible(work->buttons[PSTA_BUTTON_RIBBON], FALSE);
    }
    if (work->upPressed == FALSE) {
        if (PokemonStatus_FindPokemon(work, PSTA_DIRECTION_UP, NULL) == TRUE) {
            CellActor_SetSequence(work->buttons[PSTA_BUTTON_UP], 3);
        } else {
            CellActor_SetSequence(work->buttons[PSTA_BUTTON_UP], 17);
        }
    }
    if (work->downPressed == FALSE) {
        if (PokemonStatus_FindPokemon(work, PSTA_DIRECTION_DOWN, NULL) == TRUE) {
            CellActor_SetSequence(work->buttons[PSTA_BUTTON_DOWN], 2);
        } else {
            CellActor_SetSequence(work->buttons[PSTA_BUTTON_DOWN], 16);
        }
    }
    if (work->page < PSTATUS_PAGE_FORGET && PokemonStatus_IsFromFieldMenu(work) == TRUE) {
        if (work->shortcutRegistered[work->page] == TRUE) {
            CellActor_SetSequence(work->buttons[PSTA_BUTTON_SHORTCUT], 7);
        } else {
            CellActor_SetSequence(work->buttons[PSTA_BUTTON_SHORTCUT], 6);
        }
    }
    if (work->playCry == TRUE) {
        work->playCry = FALSE;
        PokemonVoice_Release(0);
        if (work->isEgg == FALSE) {
            pkm = PokemonStatus_GetPartyPkm(work);
            species = PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
            form = PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL);
            PokemonVoice_CreateChatterInfo(&chatter);
            PokemonVoice_Play(species, form, 64, 0, 0, 0, 0, &chatter);
        }
    }
    if (work->mosaicState == PSTA_MOSAIC_REDRAW) {
        work->mosaicState = PSTA_MOSAIC_OUT;
        work->shownPage = work->page;
    } else {
        work->isRedrawing = FALSE;
        work->shownPage = work->page;
    }
}

BoxPkm *PokemonStatus_GetBoxPkm(PokemonStatusWork *work) {
    switch (work->param->dataType) {
    case PSTATUS_DATA_PARTY_PKM:
        return PokemonParty_GetBoxPkm(work->param->party);
    case PSTATUS_DATA_PARTY:
        return PokemonParty_GetBoxPkm(PokemonParty_GetPkm(work->param->party, work->partyIndex));
    case PSTATUS_DATA_BOX:
        return (BoxPkm *)((u8 *)work->param->party + PML_GetPkmRawSize() * work->partyIndex);
    }
    return NULL;
}

PartyPkm *PokemonStatus_GetPartyPkm(PokemonStatusWork *work) {
    switch (work->param->dataType) {
    case PSTATUS_DATA_PARTY_PKM:
        return work->param->party;
    case PSTATUS_DATA_PARTY:
        return PokemonParty_GetPkm(work->param->party, work->partyIndex);
    case PSTATUS_DATA_BOX:
        return work->boxPartyPkm;
    }
    return NULL;
}

void PokemonStatus_SetDecrypted(PokemonStatusWork *work, BOOL decrypt) {
    PartyPkm *pkm;
    BoxPkm *boxPkm;

    switch (work->param->dataType) {
    case PSTATUS_DATA_PARTY_PKM:
        pkm = work->param->party;
        if (decrypt == TRUE) {
            PokemonParty_DecryptPkm(pkm);
        } else {
            PokemonParty_EncryptPkm(pkm, TRUE);
        }
        break;
    case PSTATUS_DATA_PARTY:
        pkm = PokemonParty_GetPkm(work->param->party, work->partyIndex);
        if (decrypt == TRUE) {
            PokemonParty_DecryptPkm(pkm);
        } else {
            PokemonParty_EncryptPkm(pkm, TRUE);
        }
        break;
    case PSTATUS_DATA_BOX:
        boxPkm = PokemonStatus_GetBoxPkm(work);
        if (decrypt == TRUE) {
            PokemonParty_DecryptPkm(work->boxPartyPkm);
            PML_PkmDecrypt(boxPkm);
        } else {
            PokemonParty_EncryptPkm(work->boxPartyPkm, TRUE);
            PML_PkmReEncrypt(boxPkm, TRUE);
        }
        break;
    }
}

void PokemonStatus_Print(PokemonStatusWork *work, GFLBitmap *bitmap, u32 messageId, u16 x, u16 y, u16 color) {
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(work->messageData, messageId);

    PrintQueue_PrintColor(work->printQueue, bitmap, x, y, str, work->font, color);
    GFL_StringBufFree(str);
}

void PokemonStatus_PrintToWindow(PokemonStatusWork *work, BmpWindow *window, u32 messageId, u16 x, u16 y, u16 color) {
    PokemonStatus_Print(work, BmpWindow_GetBitmap(window), messageId, x, y, color);
}

void PokemonStatus_PrintCentered(PokemonStatusWork *work, GFLBitmap *bitmap, u32 messageId, u16 x, u16 y, u16 color) {
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(work->messageData, messageId);
    u32 width = GFL_FontGetBlockWidth(str, work->font, 0);

    PrintQueue_PrintColor(work->printQueue, bitmap, x - width / 2, y, str, work->font, color);
    GFL_StringBufFree(str);
}

void PokemonStatus_PrintFormatted(PokemonStatusWork *work, GFLBitmap *bitmap, WordSet *wordSet, u32 messageId, u16 x,
                                  u16 y, u16 color) {
    StringBuf *str = GFL_StringBufCreate(16, work->heapId);
    StringBuf *format = GFL_MessageDataLoadStringBufferNew(work->messageData, messageId);

    GFL_WordSetFormatStringBuffer(wordSet, str, format);
    PrintQueue_PrintColor(work->printQueue, bitmap, x, y, str, work->font, color);
    GFL_StringBufFree(format);
    GFL_StringBufFree(str);
}

void PokemonStatus_PrintFormattedToWindow(PokemonStatusWork *work, BmpWindow *window, WordSet *wordSet, u32 messageId,
                                          u16 x, u16 y, u16 color) {
    PokemonStatus_PrintFormatted(work, BmpWindow_GetBitmap(window), wordSet, messageId, x, y, color);
}

void PokemonStatus_PrintFormattedRight(PokemonStatusWork *work, GFLBitmap *bitmap, WordSet *wordSet, u32 messageId,
                                       u16 x, u16 y, u16 color) {
    StringBuf *str = GFL_StringBufCreate(16, work->heapId);
    StringBuf *format = GFL_MessageDataLoadStringBufferNew(work->messageData, messageId);
    u32 width;

    GFL_WordSetFormatStringBuffer(wordSet, str, format);
    width = GFL_FontGetBlockWidth(str, work->font, 0);
    PrintQueue_PrintColor(work->printQueue, bitmap, x - width, y, str, work->font, color);
    GFL_StringBufFree(format);
    GFL_StringBufFree(str);
}

void PokemonStatus_PrintFormattedRightToWindow(PokemonStatusWork *work, BmpWindow *window, WordSet *wordSet,
                                               u32 messageId, u16 x, u16 y, u16 color) {
    PokemonStatus_PrintFormattedRight(work, BmpWindow_GetBitmap(window), wordSet, messageId, x, y, color);
}

static BOOL PokemonStatus_IsFromFieldMenu(PokemonStatusWork *work) {
    if (work->param->fromFieldMenu == TRUE) {
        return TRUE;
    }
    return FALSE;
}

static BOOL PokemonStatus_HasRibbon(PokemonStatusWork *work, BoxPkm *pkm) {
    u8 i;

    for (i = 0; i < RIBBON_COUNT; i++) {
        if (PML_PkmGetParam(pkm, Ribbon_GetData(i, RIBBON_DATA_PARAM), NULL) == TRUE) {
            return TRUE;
        }
    }
    return FALSE;
}
