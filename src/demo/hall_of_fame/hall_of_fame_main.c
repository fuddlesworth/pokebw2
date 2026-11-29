#include "types.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "constants/sound.h"
#include "constants/species.h"
#include "constants/text_banks.h"
#include "demo/hall_of_fame/hall_of_fame_demo.h"
#include "demo/hall_of_fame/hall_of_fame_main.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/g3d/g3d_double_3d_display.h"
#include "gfl/g3d/g3d_particle.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/gfl_calculation_tool.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nitro/os.h"
#include "pml/pml_multi_cell_sprite.h"
#include "pml/pml_pokemon_party.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_word_set.h"

// The Hall of Fame entry demo's set-up: the display, the texts, the sound, the team, the 3D of both scenes, the
// particles of the first and the Pokémon sprite of the second (overlay 265). The file's name is a guess, after the
// Hall of Fame PC's hall_of_fame_pc_main.c

static void HallOfFameDemoMain_VBlank1st(TCB *tcb, void *data);
static void HallOfFameDemoMain_VBlank2nd(TCB *tcb, void *data);
static void HallOfFameDemoMain_Setup3D(void);
static void HallOfFameDemoMain_SetParticleCamera(HallOfFameDemoWork *work, ParticleSystem *ptc, BOOL sub);
static void HallOfFameDemoMain_MultiCellSpriteCallBack(u32 param, fx32 frame);

// The first scene's banks, with 3D on both screens, and the second's
static const BGSystemVRAMConfig sHallOfFameDemoVramConfig1st = {
    GX_VRAM_BG_32_FG,
    GX_VRAM_BGEXTPLTT_NONE,
    GX_VRAM_NONE,
    GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B,
    GX_VRAM_OBJEXTPLTT_NONE,
    GX_VRAM_SUB_OBJ_NONE,
    GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_0_A,
    GX_VRAM_E,
    GX_OBJVRAMMODE_CHAR_1D_128K,
    GX_OBJVRAMMODE_CHAR_1D_128K,
};

static const BGSystemVRAMConfig sHallOfFameDemoVramConfig2nd = {
    GX_VRAM_BG_128_D,
    GX_VRAM_BGEXTPLTT_23_G,
    GX_VRAM_SUB_BG_128_C,
    GX_VRAM_SUB_BGEXTPLTT_0123_H,
    GX_VRAM_OBJ_128_B,
    GX_VRAM_OBJEXTPLTT_NONE,
    GX_VRAM_SUB_OBJ_16_I,
    GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_0_A,
    GX_VRAM_E,
    GX_OBJVRAMMODE_CHAR_1D_128K,
    GX_OBJVRAMMODE_CHAR_1D_32K,
};

static const u32 sHallOfFameDemoPreloadSE[] = { SEQ_SE_ROTATION_B };

static const Light sHallOfFameDemoLights[] = {
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
};

// The camera of the second scene's Pokémon
static const VecFx32 sHallOfFameDemoCameraUp = { 0, FX32_ONE, 0 };
static const VecFx32 sHallOfFameDemoCameraPosition = { 0, FX32_CONST(30), FX32_CONST(3000) };
static const VecFx32 sHallOfFameDemoCameraTarget = { 0, FX32_CONST(30), 0 };

// The particle file of each type
static const u32 sHallOfFameDemoTypeParticles[] = {
    45, 38, 40, 46, 43, 48, 34, 41, 49, 39, 50, 42, 37, 47, 44, 36, 35,
};

void HallOfFameDemoMain_InitVBlank1st(HallOfFameDemoWork *work) {
    work->vblankTask = GFL_VBlankTCBAdd(HallOfFameDemoMain_VBlank1st, work, 0);
}

void HallOfFameDemoMain_InitVBlank2nd(HallOfFameDemoWork *work) {
    work->vblankTask = GFL_VBlankTCBAdd(HallOfFameDemoMain_VBlank2nd, work, 0);
}

void HallOfFameDemoMain_ExitVBlank(HallOfFameDemoWork *work) {
    GFL_TCBRemove(work->vblankTask);
}

static void HallOfFameDemoMain_VBlank1st(TCB *tcb, void *data) {
    CellActorSystem_VBlank();
    GFL_G3DDual3DExecVBlank();
    OS_SetIrqCheckFlag(OS_IE_V_BLANK);
}

static void HallOfFameDemoMain_VBlank2nd(TCB *tcb, void *data) {
    GFL_BGSystemUpdate();
    CellActorSystem_VBlank();
    OS_SetIrqCheckFlag(OS_IE_V_BLANK);
}

void HallOfFameDemoMain_InitVram(u32 scene) {
    GFL_BGSystemInitVRAM(GX_VRAM_NONE);
    if (scene == 0) {
        GFL_BGSystemSetVRAMBanks(&sHallOfFameDemoVramConfig1st);
    } else {
        GFL_BGSystemSetVRAMBanks(&sHallOfFameDemoVramConfig2nd);
    }
}

const BGSystemVRAMConfig *HallOfFameDemoMain_GetVramConfig(u32 scene) {
    if (scene == 0) {
        return &sHallOfFameDemoVramConfig1st;
    }
    return &sHallOfFameDemoVramConfig2nd;
}

void HallOfFameDemoMain_InitBg(void) {
    GFL_BGSystemCreate(HEAPID_HALL_OF_FAME_DEMO);
}

void HallOfFameDemoMain_ExitBg(void) {
    GFL_BGSystemFree();
}

void HallOfFameDemoMain_InitBgMode(void) {
    BGSystemLCDConfig config = { GX_DISPMODE_GRAPHICS, GX_BGMODE_3, GX_BGMODE_3, GX_BG0_AS_3D };

    GFL_BGSystemSetLCDConfig(&config);
    GFL_BGSystemResetStdPalette(0, GX_RGB(0, 0, 0));
    GFL_BGSystemResetStdPalette(BGSYS_BG_SUB, GX_RGB(0, 0, 0));
}

// The second scene's backgrounds: one 1024x1024 affine picture across both screens
void HallOfFameDemoMain_InitBg2nd(void) {
    BGSetup setup = {
        0,
        0,
        0x2000,
        0,
        BGRES_512x512,
        GX_BG_COLORMODE_256,
        GX_BG_SCRBASE(0x2000),
        GX_BG_CHARBASE(0x8000),
        0x10000,
        GX_BG_EXTPLTT_23,
        1,
        GX_BG_AREAOVER_XLU,
        FALSE,
    };
    MtxFx22 mtx;

    GFL_BGSystemCreateBG(3, &setup, BGMODE_EXTENDED);
    GFL_BGSystemCreateBG(BGSYS_BG_SUB + 3, &setup, BGMODE_EXTENDED);
    MAT2_SetScaleRot(&mtx, 0, FX32_ONE, FX32_ONE, MAT2_ROT_IDX);
    G2_SetBG3Affine(&mtx, 0, 0, 0, 0);
    G2S_SetBG3Affine(&mtx, 0, 0, 0, 0);
    GFL_BGSystemMoveBGRequest(3, BG_MOVE_SET_X, 160);
    GFL_BGSystemMoveBGRequest(3, BG_MOVE_SET_Y, 112);
    GFL_BGSystemMoveBGRequest(BGSYS_BG_SUB + 3, BG_MOVE_SET_X, 160);
    GFL_BGSystemMoveBGRequest(BGSYS_BG_SUB + 3, BG_MOVE_SET_Y, -152);
    GFL_BGSystemAdjustBGOriginRequest(3, BG_CENTER_SET_X, 160);
    GFL_BGSystemAdjustBGOriginRequest(3, BG_CENTER_SET_Y, 160);
    GFL_BGSystemAdjustBGOriginRequest(BGSYS_BG_SUB + 3, BG_CENTER_SET_X, 160);
    GFL_BGSystemAdjustBGOriginRequest(BGSYS_BG_SUB + 3, BG_CENTER_SET_Y, 160);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG3, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG3, TRUE);
    GFL_BGSystemResetStdPalette(0, GX_RGB(0, 0, 0));
    GFL_BGSystemResetStdPalette(BGSYS_BG_SUB, GX_RGB(0, 0, 0));
}

void HallOfFameDemoMain_ExitBg2nd(void) {
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG3, FALSE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG3, FALSE);
    GFL_BGSystemReleaseBG(BGSYS_BG_SUB + 3);
    GFL_BGSystemReleaseBG(3);
}

void HallOfFameDemoMain_LoadBg(void) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_HALL_OF_FAME_DEMO, HEAPID_HALL_OF_FAME_DEMO);

    GFL_G2DIOLoadArcNCLRDefault(arc, NARC_HALL_OF_FAME_DEMO_BG_NCLR, PALTYPE_MAIN_BG_EX, 0x6000, 0x20,
                                HEAPID_HALL_OF_FAME_DEMO);
    GFL_G2DIOLoadArcNCLRDefault(arc, NARC_HALL_OF_FAME_DEMO_BG_NCLR, PALTYPE_SUB_BG_EX, 0x6000, 0x20,
                                HEAPID_HALL_OF_FAME_DEMO);
    GFL_BGSystemLoadArcNCGRStatic(arc, NARC_HALL_OF_FAME_DEMO_BG_NCGR, 3, 0, 0, FALSE, HEAPID_HALL_OF_FAME_DEMO);
    GFL_BGSystemLoadArcNCGRStatic(arc, NARC_HALL_OF_FAME_DEMO_BG_NCGR, BGSYS_BG_SUB + 3, 0, 0, FALSE,
                                  HEAPID_HALL_OF_FAME_DEMO);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, NARC_HALL_OF_FAME_DEMO_BG_NSCR, 3, 0, 0, FALSE,
                                              HEAPID_HALL_OF_FAME_DEMO);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, NARC_HALL_OF_FAME_DEMO_BG_NSCR, BGSYS_BG_SUB + 3, 0, 0, FALSE,
                                              HEAPID_HALL_OF_FAME_DEMO);
    GFL_ArcToolFree(arc);
}

// Blends the 3D of the first scene over the actors and the backdrop
void HallOfFameDemoMain_SetBlendAlpha(void) {
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG0,
                       GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2 | GX_BLEND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_BD,
                       6, 10);
    G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG0,
                       GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2 | GX_BLEND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_BD,
                       6, 10);
}

void HallOfFameDemoMain_InitMessage(HallOfFameDemoWork *work) {
    work->messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_HALL_OF_FAME_DEMO, HEAPID_HALL_OF_FAME_DEMO);
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, HEAPID_HALL_OF_FAME_DEMO);
    work->fontSmall = GFL_FontCreate(ARCID_FONT, 3, 0, FALSE, HEAPID_HALL_OF_FAME_DEMO);
    work->wordSet = GFL_WordSetSystemCreateDefault(HEAPID_HALL_OF_FAME_DEMO);
    work->stringBuffer = GFL_StringBufCreate(0x400, HEAPID_HALL_OF_FAME_DEMO);
}

void HallOfFameDemoMain_ExitMessage(HallOfFameDemoWork *work) {
    GFL_StringBufFree(work->stringBuffer);
    GFL_WordSetSystemFree(work->wordSet);
    GFL_FontFree(work->fontSmall);
    GFL_FontFree(work->font);
    GFL_MessageDataFree(work->messageData);
}

void HallOfFameDemoMain_InitSound(HallOfFameDemoWork *work) {
    work->seHandle = GFL_SoundBGMStack_Preload(sHallOfFameDemoPreloadSE, NELEMS(sHallOfFameDemoPreloadSE));
    GFL_SoundBGMPlay(SEQ_BGM_E_DENDOUIRI, 0xffff);
}

void HallOfFameDemoMain_ExitSound(HallOfFameDemoWork *work) {
    GFL_SoundBGMStack_Unload(work->seHandle);
}

// Lists the team's Pokémon that are not Eggs
void HallOfFameDemoMain_GetPokemonMax(HallOfFameDemoWork *work) {
    u32 i;

    work->monCount = 0;
    for (i = 0; i < PokemonParty_GetPkmCount(work->param->party); i++) {
        PartyPkm *pkm = PokemonParty_GetPkm(work->param->party, i);
        BOOL wasEncrypted = PokemonParty_DecryptPkm(pkm);

        if (PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL) == FALSE) {
            work->mons[work->monCount] = pkm;
            work->monCount++;
        }
        PokemonParty_EncryptPkm(pkm, wasEncrypted);
    }
}

void HallOfFameDemoMain_GetPokemonData(HallOfFameDemoWork *work) {
    PartyPkm *pkm = work->mons[work->monIndex];
    BOOL wasEncrypted = PokemonParty_DecryptPkm(pkm);

    work->species = PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
    work->type = PokemonParty_GetParam(pkm, PKM_PARAM_TYPE1, NULL);
    work->form = PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL);
    PokemonParty_EncryptPkm(pkm, wasEncrypted);
}

void HallOfFameDemoMain_LoadPokemonVoice(HallOfFameDemoWork *work) {
    if (work->species == SPECIES_CHATOT) {
        PokemonVoiceChatterInfo chatter;

        PokemonVoice_CreateChatterInfo(&chatter);
        work->voice = PokemonVoice_Load(work->species, work->form, 64, FALSE, 0, 0, FALSE, &chatter);
    } else {
        work->voice = PokemonVoice_Load(work->species, work->form, 64, FALSE, 0, 0, FALSE, NULL);
    }
}

// The 3D system calls this once it is set up
static void HallOfFameDemoMain_Setup3D(void) {
    u32 i;

    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG0, TRUE);
    G2_SetBG0Priority(0);
    G3X_SetShading(GX_SHADING_HIGHLIGHT);
    G3X_AntiAlias(FALSE);
    G3X_AlphaTest(FALSE, 0);
    G3X_AlphaBlend(TRUE);
    G3X_EdgeMarking(FALSE);
    G3X_SetFog(FALSE, GX_FOGBLEND_COLOR_ALPHA, GX_FOGSLOPE_0x8000, 0);
    G3X_SetClearColor(GX_RGB(0, 0, 0), 0, 0x7fff, 63, FALSE);
    G3_ViewPort(0, 0, 255, 191);
    for (i = 0; i < NELEMS(sHallOfFameDemoLights); i++) {
        GFL_G3DSystemLightSet(i, &sHallOfFameDemoLights[i]);
    }
    GFL_G3DSystemSetSwapBufferParams(GX_SORTMODE_MANUAL, GX_BUFFERMODE_Z);
}

void HallOfFameDemoMain_Init3D(HallOfFameDemoWork *work) {
    GFL_G3DSystemCreate(FALSE, 1, FALSE, 1, 0x1000, HEAPID_HALL_OF_FAME_DEMO, HallOfFameDemoMain_Setup3D);
    work->g3dManager = GFL_G3DManagerCreate(32, 32, HEAPID_HALL_OF_FAME_DEMO);
}

void HallOfFameDemoMain_Exit3D(HallOfFameDemoWork *work) {
    GFL_G3DManagerFree(work->g3dManager);
    GFL_G3DSystemFree();
}

// Draws the second scene's Pokémon
void HallOfFameDemoMain_Main3D(HallOfFameDemoWork *work) {
    GFL_G3DSystemReset();
    GFL_G3DSystemMtxViewFlush();
    MultiCellSpriteSystem_Update(work->multiCellSpriteSystem);
    MultiCellSpriteSystem_Draw(work->multiCellSpriteSystem);
    GFL_G3DSystemRequestSwapBuffers();
}

// Draws the first scene's particles for the screen whose turn it is
void HallOfFameDemoMain_MainDouble3D(HallOfFameDemoWork *work) {
    GFL_G3DSystemReset();
    GFL_G3DSystemMtxViewFlush();
    if (GFL_G3DDual3DGetRenderDisplay() == TRUE) {
        HallOfFameDemoMain_SetParticleCamera(work, work->ptc[HALL_OF_FAME_DEMO_PTC_TYPE], TRUE);
        HallOfFameDemoMain_SetParticleCamera(work, work->ptc[HALL_OF_FAME_DEMO_PTC_NAME], TRUE);
    } else {
        HallOfFameDemoMain_SetParticleCamera(work, work->ptc[HALL_OF_FAME_DEMO_PTC_TYPE], FALSE);
        HallOfFameDemoMain_SetParticleCamera(work, work->ptc[HALL_OF_FAME_DEMO_PTC_NAME], FALSE);
    }
    Particle_DrawAndUpdateAll();
    GFL_G3DSystemRequestSwapBuffers();
    GFL_G3DDual3DRaiseNeedRenderFlag();
}

void HallOfFameDemoMain_InitDouble3D(void) {
    GFL_G3DDual3DInit(HEAPID_HALL_OF_FAME_DEMO);
}

void HallOfFameDemoMain_ExitDouble3D(void) {
    GFL_G3DDual3DFree();
}

void HallOfFameDemoMain_InitParticle(void) {
    Particle_Init(HEAPID_HALL_OF_FAME_DEMO);
}

void HallOfFameDemoMain_ExitParticle(void) {
    Particle_Free();
}

void HallOfFameDemoMain_CreateTypeParticle(HallOfFameDemoWork *work) {
    work->ptc[HALL_OF_FAME_DEMO_PTC_TYPE] = Particle_CreateSystem(
        work->ptcWork[HALL_OF_FAME_DEMO_PTC_TYPE], HALL_OF_FAME_DEMO_PTC_WORK_SIZE, TRUE, HEAPID_HALL_OF_FAME_DEMO);
    Particle_SetResource(work->ptc[HALL_OF_FAME_DEMO_PTC_TYPE],
                         Particle_ReadResource(ARCID_HALL_OF_FAME_DEMO, sHallOfFameDemoTypeParticles[work->type],
                                               HEAPID_HALL_OF_FAME_DEMO),
                         TRUE, NULL);
}

void HallOfFameDemoMain_DeleteTypeParticle(HallOfFameDemoWork *work) {
    Particle_DeleteSystem(work->ptc[HALL_OF_FAME_DEMO_PTC_TYPE]);
    work->ptc[HALL_OF_FAME_DEMO_PTC_TYPE] = NULL;
}

void HallOfFameDemoMain_SetTypeParticle(HallOfFameDemoWork *work, u32 id) {
    VecFx32 pos = { 0, 0, 0x19a };

    Particle_CreateEmitter(work->ptc[HALL_OF_FAME_DEMO_PTC_TYPE], id, &pos);
}

void HallOfFameDemoMain_CreateNameParticle(HallOfFameDemoWork *work) {
    work->ptc[HALL_OF_FAME_DEMO_PTC_NAME] = Particle_CreateSystem(
        work->ptcWork[HALL_OF_FAME_DEMO_PTC_NAME], HALL_OF_FAME_DEMO_PTC_WORK_SIZE, TRUE, HEAPID_HALL_OF_FAME_DEMO);
    Particle_SetResource(
        work->ptc[HALL_OF_FAME_DEMO_PTC_NAME],
        Particle_ReadResource(ARCID_HALL_OF_FAME_DEMO, NARC_HALL_OF_FAME_DEMO_NAME_SPA, HEAPID_HALL_OF_FAME_DEMO), TRUE,
        NULL);
}

void HallOfFameDemoMain_DeleteNameParticle(HallOfFameDemoWork *work) {
    Particle_DeleteSystem(work->ptc[HALL_OF_FAME_DEMO_PTC_NAME]);
    work->ptc[HALL_OF_FAME_DEMO_PTC_NAME] = NULL;
}

void HallOfFameDemoMain_SetNameParticle(HallOfFameDemoWork *work, u32 id) {
    VecFx32 pos = { 0, 0, 0 };

    Particle_CreateEmitter(work->ptc[HALL_OF_FAME_DEMO_PTC_NAME], id, &pos);
}

// Gives a particle system the half of the view that a screen shows: the particles are laid out over both screens
static void HallOfFameDemoMain_SetParticleCamera(HallOfFameDemoWork *work, ParticleSystem *ptc, BOOL sub) {
    G3DCameraProjection projection;

    if (ptc == NULL) {
        return;
    }
    if (sub == TRUE) {
        projection.param1 = FX32_CONST(4);
        projection.param2 = -FX32_CONST(4);
    } else {
        projection.param1 = FX32_CONST(14);
        projection.param2 = FX32_CONST(6);
    }
    projection.param3 = -0x5548;
    projection.param4 = 0x5548;
    projection.type = G3DCAM_PROJECTION_ORTHO;
    projection.far = FX32_CONST(1024);
    projection.near = 0;
    projection.ndcRangeOverride = 0;
    Particle_FreeCamera(ptc);
    Particle_SetCamera(ptc, &projection, 0x2000, NULL, NULL, NULL, HEAPID_HALL_OF_FAME_DEMO);
}

void HallOfFameDemoMain_InitMultiCellSprite(HallOfFameDemoWork *work) {
    work->multiCellSpriteSystem = MultiCellSpriteSystem_Create(1, HEAPID_HALL_OF_FAME_DEMO);
    MultiCellSpriteSystem_SetTexBase(work->multiCellSpriteSystem, 0);
    MultiCellSpriteSystem_EnableOrtho(work->multiCellSpriteSystem);
    work->camera =
        GFL_G3DCameraCreate(G3DCAM_PROJECTION_ORTHO, FX32_CONST(96), -FX32_CONST(96), -FX32_CONST(128), FX32_CONST(128),
                            FX32_ONE, FX32_CONST(1024), 0, &sHallOfFameDemoCameraPosition, &sHallOfFameDemoCameraTarget,
                            &sHallOfFameDemoCameraUp, HEAPID_HALL_OF_FAME_DEMO);
    GFL_G3DCameraFlush(work->camera);
}

void HallOfFameDemoMain_ExitMultiCellSprite(HallOfFameDemoWork *work) {
    HallOfFameDemoMain_DelMultiCellSprite(work);
    GFL_G3DCameraFree(work->camera);
    MultiCellSpriteSystem_Free(work->multiCellSpriteSystem);
}

// Adds the sprite of the Pokémon being shown to the right of the screen, still
void HallOfFameDemoMain_AddMultiCellSprite(HallOfFameDemoWork *work) {
    MultiCellSpriteLoadInfo info;
    VecFx32 scale = { FX32_CONST(16), FX32_CONST(16), FX32_ONE };

    SetupPokemonLoaderByPartyPkm(work->mons[work->monIndex], &info, 0);
    work->multiCellSprite =
        MultiCellSpriteSystem_Add(work->multiCellSpriteSystem, FX32_CONST(176), -FX32_CONST(48), 0, &info);
    MultiCellSprite_SetScale(work->multiCellSprite, &scale);
    MultiCellSprite_PauseAnimation(work->multiCellSprite);
}

void HallOfFameDemoMain_DelMultiCellSprite(HallOfFameDemoWork *work) {
    if (work->multiCellSprite != NULL) {
        MultiCellSpriteSystem_Remove(work->multiCellSpriteSystem, work->multiCellSprite);
        work->multiCellSprite = NULL;
    }
}

void HallOfFameDemoMain_MoveMultiCellSprite(HallOfFameDemoWork *work, s32 move) {
    VecFx32 pos;

    MultiCellSprite_GetPosition(work->multiCellSprite, &pos);
    pos.x += FX32_CONST(move);
    MultiCellSprite_SetPosition(work->multiCellSprite, &pos);
}

static void HallOfFameDemoMain_MultiCellSpriteCallBack(u32 param, fx32 frame) {
    HallOfFameDemoWork *work = (HallOfFameDemoWork *)param;

    MultiCellSprite_PauseAnimation(work->multiCellSprite);
    work->multiCellSpriteAnimEnd = TRUE;
}

// Has the Pokémon's animation stop at its end, which sets multiCellSpriteAnimEnd
void HallOfFameDemoMain_SetMultiCellSpriteCallBack(HallOfFameDemoWork *work) {
    work->multiCellSpriteAnimEnd = FALSE;
    MultiCellSprite_SetAnimationEndCallback(work->multiCellSprite, (u32)work,
                                            HallOfFameDemoMain_MultiCellSpriteCallBack, 0);
}
