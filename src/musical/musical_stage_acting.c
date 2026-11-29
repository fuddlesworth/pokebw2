// The ROM names this file sta_acting.c.
#include "types.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/g3d/g3d_billboard.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/gfl_random.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "musical/musical_event.h"
#include "musical/musical_item_draw.h"
#include "musical/musical_pokemon_draw.h"
#include "musical/musical_program.h"
#include "musical/musical_stage_acting.h"
#include "musical/musical_stage_audience.h"
#include "musical/musical_stage_bg.h"
#include "musical/musical_stage_button.h"
#include "musical/musical_stage_effect.h"
#include "musical/musical_stage_light.h"
#include "musical/musical_stage_obj.h"
#include "musical/musical_stage_pokemon.h"
#include "musical/musical_stage_script.h"
#include "musical/musical_stage_system.h"
#include "musical/musical_system.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nitro/os.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_wipe.h"

// Print through the immediate queue instead of a timed stream
#define STAGE_ACTING_PRINT_NOW 0xff

// Overlay 209's sta_acting.c: the musical's stage. It plays the program's scripts with the Pokémon, the background,
// the objects, the effects, the lights and the audience, follows the Pokémon in the limelight, and runs the props
// the Pokémon use, the player's from the buttons and the others' at random or over the connection

// The Pokémon in the limelight and the light the stage follows, when there is none
#define STAGE_ACTING_NO_POKEMON 4
#define STAGE_ACTING_NO_LIGHT 4

// What the communication reports when a Pokémon uses no prop
#define STAGE_ACTING_EQUIP_NONE 10

// MusicalPokemon.handPropUse of a Pokémon that uses a hand prop when it appeals, and at random, often or now and then;
// smaller values are the frame to use it on
enum {
    STAGE_ACTING_USE_ON_APPEAL = 0xfffd,
    STAGE_ACTING_USE_SOMETIMES,
    STAGE_ACTING_USE_OFTEN,
};

// How far the stage scrolls, and the curtain opens
#define STAGE_ACTING_SCROLL_MAX 256
#define STAGE_ACTING_CURTAIN_OPEN 0xe0

// The frames a Pokémon stays in the limelight after it uses a prop
#define STAGE_ACTING_LIGHT_UP_FRAMES 180

enum {
    STAGE_ACTING_SEQUENCE_FADE_IN,
    STAGE_ACTING_SEQUENCE_WAIT_FADE_IN,
    STAGE_ACTING_SEQUENCE_FADE_OUT,
    STAGE_ACTING_SEQUENCE_WAIT_FADE_OUT,
    STAGE_ACTING_SEQUENCE_WAIT,
    STAGE_ACTING_SEQUENCE_START,
    STAGE_ACTING_SEQUENCE_PLAY,
    STAGE_ACTING_SEQUENCE_SYNC,
    STAGE_ACTING_SEQUENCE_END = 0xff,
};

struct StageActing {
    HeapID heapId;
    u16 waitCount;
    u16 scrollOffset;
    u16 scrollTarget;
    u16 curtainOffset;
    // The position of the player's Pokémon
    u8 playerPosition;
    // Until the curtain is open, the stage doesn't follow the Pokémon
    BOOL curtainClosed;
    BOOL scrollFixed;
    BOOL scriptScroll;
    ArcTool *arc;
    u32 seq;
    TCB *vblankTcb;
    BOOL streamPlaying;
    BOOL sequencePlaying;
    BOOL bgmPlaying;
    MusicalStageParam *param;
    MusicalPokemonDrawSystem *pokemonDraw;
    MusicalItemDrawSystem *itemDraw;
    StageBg *bg;
    StagePokemonSystem *pokemonSystem;
    StagePokemon *pokes[4];
    StageObjSystem *objSystem;
    StageObj *objs[5];
    StageEffectSystem *effectSystem;
    StageEffect *effects[8];
    StageLightSystem *lightSystem;
    StageLight *lights[4];
    StageButton *button;
    G3DCamera *camera;
    BillboardActorScene *billboardActor;
    StageScriptSystem *scriptSystem;
    u32 *script;
    StageAudience *audience;
    StageEffect *appealEffect;
    // Removed fields, never read
    u32 paddingC0[3];
    TCBExManager *tcbExManager;
    BmpWindow *messageWindow;
    Font *font;
    PrintStream *printStream;
    MessageData *messageData;
    StringBuf *messageString;
    // Whether a message waits in the print queue
    BOOL printing;
    PrintQueue *printQueue;
    // Whether the audience is to look again at what is happening
    BOOL audienceRefresh;
    u8 audienceFocusPosition;
    // The Pokémon or the light the stage and the audience follow
    u8 followPosition;
    u8 followLight;
    // How many Pokémon have more points than each
    u8 ranks[4];
    // The points each Pokémon won with its props during the show
    u8 bonusPoints[4];
    BOOL useRequest[4];
    u32 useEquip[4];
    // The Pokémon in the limelight after it used a prop, which one, for how long, and whether it scores then
    u8 lightUpPosition;
    u8 lightUpEquip;
    u16 lightUpTimer;
    BOOL lightUpScores;
    // The frames until each of the other Pokémon uses a prop, and which
    u16 npcUseWait[4];
    u32 npcUseEquip[4];
    BOOL handPropUsed[4][2];
    // The player's prop to send over the connection
    BOOL commSendPending;
    u32 commSendEquip;
    // Skips the scripts and goes straight to the show's end when set
    u32 abortRequested;
    // The shimmer of the sub screen's palette, between its colors and those of the next palette
    u16 paletteAnimPhase;
    u16 paletteBase[16];
    s8 paletteDiffR[16];
    s8 paletteDiffG[16];
    s8 paletteDiffB[16];
    u16 paletteWork[16];
    void *sound[3];
    // The frames since the last update
    u32 updateCount;
    u32 lastVBlankCount;
};

static void StageActing_VBlank(TCB *tcb, void *work);
static void StageActing_InitGraphics(StageActing *stage);
static void StageActing_InitBg(StageActing *stage);
static void StageActing_LoadBg(StageActing *stage, u32 unused);
static void StageActing_InitBG(const BGSetup *setup, u8 bg, u8 mode);
static void StageActing_InitPokemon(StageActing *stage);
static void StageActing_InitObj(StageActing *stage);
static void StageActing_InitEffect(StageActing *stage);
static void StageActing_UpdateScroll(StageActing *stage);
static void StageActing_StartScripts(StageActing *stage);
static void StageActing_UpdatePalette(StageActing *stage);
static void StageActing_InitMessage(StageActing *stage);
static void StageActing_UpdateMessage(StageActing *stage);
static void StageActing_UpdateAudience(StageActing *stage);
static void StageActing_UpdateRanks(StageActing *stage);
static void StageActing_RequestItemUse(StageActing *stage, u8 pos, u32 equip);
static BOOL StageActing_IsPokemonUsingItem(StageActing *stage, u8 pos);
static void StageActing_UpdateItemUse(StageActing *stage);
static u32 StageActing_ScoreItem(StageActing *stage, u8 pos, u8 equip);
static void StageActing_UpdateNpcItemUse(StageActing *stage);
static void StageActing_InitAppealEffect(StageActing *stage);
static void StageActing_TermAppealEffect(StageActing *stage);
static void StageActing_DrawDebug(StageActing *stage);

// Read by StageActing_Main, which runs no script while it is set; nothing sets it
static BOOL sStageActingPause;

static const BGSystemVRAMConfig STAGE_ACTING_VRAM_CONFIG = {
    GX_VRAM_BG_128_D,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,       GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_16_F,  GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_16_I,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_01_AB, GX_VRAM_TEXPLTT_0123_E,  GX_OBJVRAMMODE_CHAR_1D_32K, GX_OBJVRAMMODE_CHAR_1D_32K,
};

static const VecFx32 STAGE_ACTING_CAMERA_UP = { 0, FX32_ONE, 0 };
static const VecFx32 STAGE_ACTING_CAMERA_TARGET = { 0, 0, 0 };
static const VecFx32 STAGE_ACTING_CAMERA_POSITION = { 0, 0, FX32_CONST(301) };

static const GXRgb STAGE_ACTING_EDGE_COLORS[8] = { 0 };

static const BGSystemLCDConfig STAGE_ACTING_LCD_CONFIG = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0,
                                                           GX_BG0_AS_3D };

static const BGSetup STAGE_ACTING_BG5_SETUP = {
    0,
    0,
    0x1000,
    0,
    BGRES_512x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x7000),
    GX_BG_CHARBASE(0x08000),
    0x8000,
    GX_BG_EXTPLTT_01,
    3,
    GX_BG_AREAOVER_XLU,
    FALSE,
};

static const BGSetup STAGE_ACTING_BG6_SETUP = {
    0,
    0,
    0x1000,
    0,
    BGRES_512x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x6000),
    GX_BG_CHARBASE(0x10000),
    0x8000,
    GX_BG_EXTPLTT_01,
    2,
    GX_BG_AREAOVER_XLU,
    FALSE,
};

static const BGSetup STAGE_ACTING_BG4_SETUP = {
    0,
    0,
    0x1000,
    0,
    BGRES_512x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x5000),
    GX_BG_CHARBASE(0x18000),
    0x8000,
    GX_BG_EXTPLTT_01,
    1,
    GX_BG_AREAOVER_XLU,
    FALSE,
};

static const BGSetup STAGE_ACTING_BG7_SETUP = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x4800),
    GX_BG_CHARBASE(0x00000),
    0x1000,
    GX_BG_EXTPLTT_01,
    0,
    GX_BG_AREAOVER_XLU,
    FALSE,
};

static const BGSetup STAGE_ACTING_BG1_SETUP = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x4800),
    GX_BG_CHARBASE(0x08000),
    0x8000,
    GX_BG_EXTPLTT_01,
    0,
    GX_BG_AREAOVER_XLU,
    FALSE,
};

static const BGSetup STAGE_ACTING_BG2_SETUP = {
    0,
    0,
    0x2000,
    0,
    BGRES_512x512,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x5000),
    GX_BG_CHARBASE(0x18000),
    0x8000,
    GX_BG_EXTPLTT_01,
    1,
    GX_BG_AREAOVER_REPEAT,
    FALSE,
};

static const BGSetup STAGE_ACTING_BG3_SETUP = {
    0,
    0,
    0x1000,
    0,
    BGRES_512x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x7000),
    GX_BG_CHARBASE(0x10000),
    0x8000,
    GX_BG_EXTPLTT_23,
    2,
    GX_BG_AREAOVER_XLU,
    FALSE,
};

StageActing *StageActing_Init(MusicalStageParam *param, HeapID heapId) {
    u8 i;
    StageActing *stage = GFL_HeapAllocate(heapId, sizeof(StageActing), TRUE, "sta_acting.c", 282);

    stage->heapId = heapId;
    stage->param = param;
    stage->waitCount = 0;
    stage->scrollOffset = 127;
    stage->scrollTarget = 128;
    stage->curtainOffset = 0;
    stage->script = NULL;
    stage->seq = STAGE_ACTING_SEQUENCE_FADE_IN;
    stage->abortRequested = 0;
    stage->curtainClosed = TRUE;
    stage->scriptScroll = FALSE;
    stage->scrollFixed = FALSE;
    stage->streamPlaying = FALSE;
    stage->sequencePlaying = FALSE;
    stage->bgmPlaying = FALSE;
    stage->vblankTcb = GFL_VBlankTCBAdd(StageActing_VBlank, stage, 64);
    if (stage->param->comm == NULL) {
        for (i = 0; i < 4; i++) {
            if (stage->param->pokes[i]->owner == MUSICAL_POKEMON_OWNER_EVENT) {
                stage->playerPosition = i;
                break;
            }
        }
        if (i == 4) {
            stage->playerPosition = 1;
        }
    } else {
        stage->playerPosition = MusicalComm_GetSelfPosition(stage->param->comm);
    }
    for (i = 0; i < 4; i++) {
        stage->bonusPoints[i] = 0;
    }
    StageActing_UpdateRanks(stage);
    stage->audienceRefresh = TRUE;
    stage->audienceFocusPosition = STAGE_ACTING_NO_POKEMON;
    stage->followPosition = STAGE_ACTING_NO_POKEMON;
    stage->followLight = STAGE_ACTING_NO_LIGHT;
    stage->lightUpPosition = STAGE_ACTING_NO_POKEMON;
    stage->lightUpTimer = 0;
    stage->commSendPending = FALSE;
    stage->paletteAnimPhase = 0;
    for (i = 0; i < 4; i++) {
        stage->useRequest[i] = FALSE;
        stage->npcUseWait[i] = 0;
        stage->handPropUsed[i][0] = FALSE;
        stage->handPropUsed[i][1] = FALSE;
    }
    stage->arc = GFL_ArcSystemCreateFileHandle(ARCID_MUSICAL, stage->heapId);
    StageActing_InitGraphics(stage);
    StageActing_InitBg(stage);
    StageActing_InitMessage(stage);
    StageActing_InitPokemon(stage);
    StageActing_InitObj(stage);
    StageActing_InitEffect(stage);
    stage->lightSystem = StageLight_InitSystem(stage->heapId, stage);
    stage->audience = StageAudience_InitSystem(stage->heapId, stage, stage->param);
    stage->button = StageButton_InitSystem(stage->heapId, stage, stage->param->pokes[stage->playerPosition]);
    stage->scriptSystem = StageScript_InitSystem(stage->heapId, stage);
    StageActing_InitAppealEffect(stage);
    GFL_NetSetIconScreen(FALSE, stage->heapId);
    StageActing_LoadBg(stage, 0);
    stage->sound[MUSICAL_SOUND_SEQUENCE] = stage->param->ov210->sound[MUSICAL_SOUND_SEQUENCE];
    stage->sound[MUSICAL_SOUND_BANK] = stage->param->ov210->sound[MUSICAL_SOUND_BANK];
    stage->sound[MUSICAL_SOUND_WAVE_ARCHIVE] = stage->param->ov210->sound[MUSICAL_SOUND_WAVE_ARCHIVE];
    stage->lastVBlankCount = OS_GetVBlankCount();
    return stage;
}

void StageActing_Term(StageActing *stage) {
    if (stage->bgmPlaying == TRUE) {
        GFL_SoundBGMStopImmediate();
    }
    if (stage->sequencePlaying == TRUE) {
        GFL_SoundBGMStopSequence();
    }
    if (stage->streamPlaying == TRUE) {
        GFL_SoundBGMClearLoadedData();
    }
    GX_SetMasterBrightness(-16);
    GXS_SetMasterBrightness(-16);
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, 0, 0, 31, 31);
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    StageActing_TermAppealEffect(stage);
    StageScript_TermSystem(stage->scriptSystem);
    if (stage->messageString != NULL) {
        GFL_StringBufFree(stage->messageString);
    }
    PrintQueue_Clear(stage->printQueue);
    PrintQueue_Free(stage->printQueue);
    GFL_MessageDataFree(stage->messageData);
    BmpWindow_Free(stage->messageWindow);
    GFL_FontFree(stage->font);
    GFL_TCBExManagerFree(stage->tcbExManager);
    StageButton_TermSystem(stage->button);
    StageAudience_TermSystem(stage->audience);
    StageBg_TermSystem(stage->bg);
    StageLight_TermSystem(stage->lightSystem);
    StageEffect_TermSystem(stage->effectSystem);
    StageObj_TermSystem(stage->objSystem);
    StagePokemon_TermSystem(stage->pokemonSystem);
    MusicalPokemonDraw_TermSystem(stage->pokemonDraw);
    MusicalItemDraw_TermSystem(stage->itemDraw);
    CellActorSystem_Delete();
    BillboardActorScene_Delete(stage->billboardActor);
    GFL_G3DCameraFree(stage->camera);
    GFL_G3DSystemFree();
    GFL_BGSystemReleaseBG(0);
    GFL_BGSystemReleaseBG(1);
    GFL_BGSystemReleaseBG(2);
    GFL_BGSystemReleaseBG(3);
    GFL_BGSystemReleaseBG(5);
    GFL_BGSystemReleaseBG(7);
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    GFL_TCBRemove(stage->vblankTcb);
    GFL_ArcToolFree(stage->arc);
    GFL_HeapFree(stage);
}

// TRUE once the stage has faded out at the end
BOOL StageActing_Main(StageActing *stage) {
    u32 vblankCount = OS_GetVBlankCount();

    stage->updateCount = vblankCount - stage->lastVBlankCount;
    stage->lastVBlankCount = vblankCount;
    switch (stage->seq) {
    case STAGE_ACTING_SEQUENCE_FADE_IN:
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_BLACK, 6, 1, stage->heapId);
        stage->seq = STAGE_ACTING_SEQUENCE_WAIT_FADE_IN;
        break;
    case STAGE_ACTING_SEQUENCE_WAIT_FADE_IN:
        if (GFL_WipeIsFinished() == TRUE) {
            if (stage->param->comm != NULL) {
                stage->seq = STAGE_ACTING_SEQUENCE_SYNC;
                MusicalComm_SendTiming(stage->param->comm, 200);
            } else {
                stage->seq = STAGE_ACTING_SEQUENCE_WAIT;
            }
        }
        break;
    case STAGE_ACTING_SEQUENCE_FADE_OUT:
        if (GFL_SoundPlayerIsActiveAny() == FALSE) {
            GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_BLACK, 6, 1, stage->heapId);
            stage->seq = STAGE_ACTING_SEQUENCE_WAIT_FADE_OUT;
        }
        break;
    case STAGE_ACTING_SEQUENCE_WAIT_FADE_OUT:
        if (GFL_WipeIsFinished() == TRUE) {
            return TRUE;
        }
        break;
    case STAGE_ACTING_SEQUENCE_WAIT:
        if (stage->waitCount++ >= 60) {
            stage->seq = STAGE_ACTING_SEQUENCE_START;
        }
        break;
    case STAGE_ACTING_SEQUENCE_START:
        if (stage->abortRequested == 0) {
            stage->script = stage->param->ov210->script;
            StageActing_StartScripts(stage);
            stage->seq = STAGE_ACTING_SEQUENCE_PLAY;
        }
        break;
    case STAGE_ACTING_SEQUENCE_PLAY:
        if (StageScript_GetScriptNumber(stage->scriptSystem) == 0) {
            stage->script = NULL;
            if (stage->abortRequested == 0) {
                stage->seq = STAGE_ACTING_SEQUENCE_FADE_OUT;
            } else {
                stage->seq = STAGE_ACTING_SEQUENCE_END;
            }
        }
        break;
    case STAGE_ACTING_SEQUENCE_SYNC:
        if (MusicalComm_IsTimingReached(stage->param->comm, 200) == TRUE) {
            stage->seq = STAGE_ACTING_SEQUENCE_WAIT;
        }
        break;
    }
    StageActing_UpdateScroll(stage);
    StageButton_UpdateSystem(stage->button);
    StageActing_UpdateItemUse(stage);
    if (sStageActingPause == FALSE) {
        StageScript_UpdateSystem(stage->scriptSystem);
    }
    StageBg_UpdateSystem(stage->bg);
    StagePokemon_UpdateSystem(stage->pokemonSystem);
    StageObj_UpdateSystem(stage->objSystem);
    StageEffect_UpdateSystem(stage->effectSystem);
    StageActing_UpdateMessage(stage);
    MusicalPokemonDraw_UpdateSystem(stage->pokemonDraw);
    StageLight_UpdateSystem(stage->lightSystem);
    StageActing_UpdateAudience(stage);
    StageAudience_UpdateSystem(stage->audience);
    StageActing_UpdatePalette(stage);
    GFL_G3DSystemReset();
    GFL_G3DSystemMtxViewFlush();
    StageLight_DrawSystem(stage->lightSystem);
    StagePokemon_DrawSystem(stage->pokemonSystem);
    MusicalPokemonDraw_DrawSystem(stage->pokemonDraw);
    StagePokemon_UpdateSystem_Item(stage->pokemonSystem);
    StageBg_DrawSystem(stage->bg);
    BillboardActorScene_Draw(stage->billboardActor, stage->camera, NULL);
    StageEffect_DrawSystem(stage->effectSystem);
    StageActing_DrawDebug(stage);
    GFL_G3DSystemRequestSwapBuffers();
    CellActorSystem_Draw();
    if (stage->param->comm != NULL && stage->seq != STAGE_ACTING_SEQUENCE_FADE_IN &&
        stage->seq != STAGE_ACTING_SEQUENCE_WAIT_FADE_IN && stage->seq != STAGE_ACTING_SEQUENCE_FADE_OUT &&
        stage->seq != STAGE_ACTING_SEQUENCE_WAIT_FADE_OUT && GFL_NetErrorCheck() != FALSE) {
        stage->seq = STAGE_ACTING_SEQUENCE_FADE_OUT;
    }
    return FALSE;
}

static void StageActing_VBlank(TCB *tcb, void *work) {
    CellActorSystem_VBlank();
}

static void StageActing_InitGraphics(StageActing *stage) {
    GFL_BGSystemDisableAllA();
    GFL_BGSystemDisableAllB();
    GX_SetVisiblePlane(0);
    GXS_SetVisiblePlane(0);
    Wipe_SetScreenCovered(0, WIPE_COLOR_BLACK);
    Wipe_SetScreenCovered(1, WIPE_COLOR_BLACK);
    Wipe_HideWindows(0);
    Wipe_HideWindows(1);
    GX_SetDispSelect(GX_DISP_SELECT_MAIN_SUB);
    GFL_BGSystemSetVRAMBanks(&STAGE_ACTING_VRAM_CONFIG);
    GFL_BGSystemCreate(stage->heapId);
    BmpWindow_InitAllocator(stage->heapId);
    GFL_BGSystemSetLCDConfig(&STAGE_ACTING_LCD_CONFIG);
    StageActing_InitBG(&STAGE_ACTING_BG1_SETUP, 1, 0);
    StageActing_InitBG(&STAGE_ACTING_BG2_SETUP, 2, 0);
    StageActing_InitBG(&STAGE_ACTING_BG3_SETUP, 3, 0);
    StageActing_InitBG(&STAGE_ACTING_BG5_SETUP, 5, 0);
    StageActing_InitBG(&STAGE_ACTING_BG6_SETUP, 6, 0);
    StageActing_InitBG(&STAGE_ACTING_BG4_SETUP, 4, 0);
    StageActing_InitBG(&STAGE_ACTING_BG7_SETUP, 7, 0);
    GFL_BGSystemSetBGEnabled(0, TRUE);
    GFL_G3DSystemCreate(FALSE, 2, FALSE, 4, 0, stage->heapId, NULL);
    GFL_BGSystemSet3DBGPriority(3);
    GFL_G3DSystemSetSwapBufferParams(0, 1);
    stage->camera = GFL_G3DCameraCreate(G3DCAM_PROJECTION_ORTHO, FX32_CONST(12), 0, 0, FX32_CONST(16), FX32_ONE,
                                        FX32_CONST(1000), 0, &STAGE_ACTING_CAMERA_POSITION, &STAGE_ACTING_CAMERA_UP,
                                        &STAGE_ACTING_CAMERA_TARGET, stage->heapId);
    GFL_G3DCameraFlush(stage->camera);
    G3X_SetEdgeColorTable(STAGE_ACTING_EDGE_COLORS);
    G3X_EdgeMarking(FALSE);
    G3X_AntiAlias(TRUE);
    G3X_AlphaBlend(TRUE);
    GFL_G3DSystemSetSwapBufferParams(0, 0);
    {
        BillboardActorSceneSetup setup = { 128, 128, { FX32_ONE, FX32_ONE, FX32_ONE }, 0, 0, 0, 0, 63, 0 };
        VecFx32 scale = { FX32_CONST(4), FX32_CONST(4), FX32_ONE };

        stage->billboardActor = BillboardActorScene_Create(&setup, stage->heapId);
        BillboardActorScene_SetScale(stage->billboardActor, &scale);
    }
    CellActorSystem_Create(&gCellActorSystemSetupSplitScreens, &STAGE_ACTING_VRAM_CONFIG, stage->heapId);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG3, GX_BLEND_PLANEMASK_BG0, 0, 10);
    GX_SetVisibleWnd(GX_WNDMASK_OW);
    G2_SetWndOBJInsidePlane(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_OBJ, TRUE);
    G2_SetWndOutsidePlane(GX_PLANEMASK_ALL, TRUE);
}

static void StageActing_InitBg(StageActing *stage) {
    u16 palette[16];
    u8 i;

    GFL_G2DIOLoadArcNCLR(stage->arc, 2, 0, 0x20, 0x20, 0x20, stage->heapId);
    GFL_BGSystemLoadArcNCGRStatic(stage->arc, 8, 3, 0, 0, FALSE, stage->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(stage->arc, 14, 3, 0, 0, FALSE, stage->heapId);
    GFL_G2DIOLoadArcNCLR(stage->arc, 3, 0, 0, 0, 0x20, stage->heapId);
    GFL_BGSystemLoadArcNCGRStatic(stage->arc, 9, 2, 0, 0, FALSE, stage->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(stage->arc, 15, 2, 0, 0, FALSE, stage->heapId);
    GFL_G2DIOLoadArcNCLRDefault(stage->arc, 5, 4, 0, 0, stage->heapId);
    GFL_BGSystemLoadArcNCGRStatic(stage->arc, 13, 5, 0, 0, FALSE, stage->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(stage->arc, 17, 5, 0, 0, FALSE, stage->heapId);
    GFL_BGSystemLoadArcNCGRStatic(stage->arc, 12, 6, 0, 0, FALSE, stage->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(stage->arc, 16, 6, 0, 0, FALSE, stage->heapId);
    GFL_BGSystemLoadArcNCGRStatic(stage->arc, 11, 4, 0, 0, FALSE, stage->heapId);
    // The sub screen's first palette shimmers toward its second
    MI_CpuCopy16((void *)HW_DB_BG_PLTT, stage->paletteBase, 0x20);
    MI_CpuCopy16((void *)(HW_DB_BG_PLTT + 0x20), palette, 0x20);
    for (i = 0; i < 16; i++) {
        u16 base = stage->paletteBase[i];
        u16 color = palette[i];

        stage->paletteDiffR[i] =
            (u8)((color & GX_RGB_R_MASK) >> GX_RGB_R_SHIFT) - (u8)((base & GX_RGB_R_MASK) >> GX_RGB_R_SHIFT);
        stage->paletteDiffG[i] =
            (u8)((color & GX_RGB_G_MASK) >> GX_RGB_G_SHIFT) - (u8)((base & GX_RGB_G_MASK) >> GX_RGB_G_SHIFT);
        stage->paletteDiffB[i] =
            (u8)((color & GX_RGB_B_MASK) >> GX_RGB_B_SHIFT) - (u8)((base & GX_RGB_B_MASK) >> GX_RGB_B_SHIFT);
    }
    GFL_BGSystemLoadScript(3);
    GFL_BGSystemLoadScript(5);
    stage->bg = StageBg_InitSystem(stage->heapId, stage);
}

static void StageActing_LoadBg(StageActing *stage, u32 unused) {
    StageBg_LoadBg(stage->bg, MusicalProgram_GetBaseProgramId(stage->param->program));
}

static void StageActing_InitBG(const BGSetup *setup, u8 bg, u8 mode) {
    GFL_BGSystemCreateBG(bg, setup, mode);
    GFL_BGSystemSetBGEnabled(bg, TRUE);
    GFL_BGSystemClearBG(bg);
    GFL_BGSystemLoadScript(bg);
}

static void StageActing_InitPokemon(StageActing *stage) {
    VecFx32 pos = { FX32_CONST(256), FX32_CONST(160), FX32_CONST(170) };
    u8 i;

    stage->pokemonDraw = MusicalPokemonDraw_InitSystem(stage->heapId);
    MusicalPokemonDraw_SetTexBase(stage->pokemonDraw, 0x20000);
    stage->itemDraw = MusicalItemDraw_InitSystem(stage->billboardActor, 36, stage->heapId);
    stage->pokemonSystem =
        StagePokemon_InitSystem(stage->heapId, stage, stage->pokemonDraw, stage->itemDraw, stage->billboardActor);
    for (i = 0; i < 4; i++) {
        stage->pokes[i] = NULL;
    }
    for (i = 0; i < 4; i++) {
        stage->pokes[i] = StagePokemon_CreatePokemon(stage->pokemonSystem, stage->param->pokes[i]);
        StagePokemon_SetPosition(stage->pokemonSystem, stage->pokes[i], &pos);
        pos.z -= FX32_CONST(30);
    }
}

static void StageActing_InitObj(StageActing *stage) {
    VecFx32 unused = { 0, 0, 0 };
    int i;

    for (i = 0; i < 5; i++) {
        stage->objs[i] = NULL;
    }
    stage->objSystem = StageObj_InitSystem(stage->heapId, stage->billboardActor);
}

static void StageActing_InitEffect(StageActing *stage) {
    int i;

    stage->effectSystem = StageEffect_InitSystem(stage->heapId);
    for (i = 0; i < 8; i++) {
        stage->effects[i] = NULL;
    }
}

// The stage follows the Pokémon in the limelight, or the player's, or the light the audience looks at, unless a
// script scrolls it; left and right scroll it by hand
static void StageActing_UpdateScroll(StageActing *stage) {
    s16 target;
    VecFx32 pos;

    if (GCTX_HIDGetHeldKeys() & PAD_KEY_RIGHT) {
        if (stage->scrollTarget + 2 < STAGE_ACTING_SCROLL_MAX) {
            stage->scrollTarget += 2;
        } else {
            stage->scrollTarget = STAGE_ACTING_SCROLL_MAX;
        }
    }
    if (GCTX_HIDGetHeldKeys() & PAD_KEY_LEFT) {
        if (stage->scrollTarget - 2 > 0) {
            stage->scrollTarget -= 2;
        } else {
            stage->scrollTarget = 0;
        }
    }
    if (!(GCTX_HIDGetHeldKeys() & (PAD_KEY_RIGHT | PAD_KEY_LEFT)) && stage->scriptScroll == FALSE &&
        stage->scrollFixed == FALSE && stage->curtainClosed == FALSE) {
        if (stage->followLight == STAGE_ACTING_NO_LIGHT) {
            u8 followPosition = stage->followPosition;

            if (followPosition == STAGE_ACTING_NO_POKEMON) {
                followPosition = stage->playerPosition;
            }
            if (stage->pokes[followPosition] != NULL) {
                StagePokemon_GetPosition(stage->pokemonSystem, stage->pokes[followPosition], &pos);
                target = FX_FX32_TO_F32(pos.x) - 128.0f;
            }
        } else {
            StageLight_GetPosition(stage->lightSystem, stage->lights[stage->followLight], &pos);
            target = FX_FX32_TO_F32(pos.x) - 128.0f;
        }
        if (target > STAGE_ACTING_SCROLL_MAX) {
            target = STAGE_ACTING_SCROLL_MAX;
        } else if (target < 0) {
            target = 0;
        }
        if (target != stage->scrollOffset) {
            stage->scrollTarget = target;
        }
    }
    if (stage->scrollTarget != stage->scrollOffset) {
        VecFx32 camPos = { 0, 0, FX32_CONST(301) };
        VecFx32 camTarget = { 0, 0, 0 };

        if (stage->scrollOffset > stage->scrollTarget) {
            if (stage->scrollOffset > 4 && stage->scrollOffset - 4 > stage->scrollTarget) {
                stage->scrollOffset -= 4;
            } else {
                stage->scrollOffset = stage->scrollTarget;
            }
        } else if (stage->scrollOffset < stage->scrollTarget) {
            if (stage->scrollOffset + 4 < stage->scrollTarget) {
                stage->scrollOffset += 4;
            } else {
                stage->scrollOffset = stage->scrollTarget;
            }
        }
        camPos.x = FX_F32_TO_FX32(stage->scrollOffset / 16.0f);
        camTarget.x = FX_F32_TO_FX32(stage->scrollOffset / 16.0f);
        GFL_G3DCameraSetLookatPosition(stage->camera, &camPos);
        GFL_G3DCameraSetLookatTarget(stage->camera, &camTarget);
        GFL_G3DCameraFlush(stage->camera);
        GFL_BGSystemMoveBG(2, BG_MOVE_SET_X, stage->scrollOffset);
        StageBg_SetScrollOffset(stage->bg, stage->scrollOffset);
        StagePokemon_SetScrollOffset(stage->pokemonSystem, stage->scrollOffset);
        StageObj_SetScrollOffset(stage->objSystem, stage->scrollOffset);
        StageAudience_SetScrollOffset(stage->audience, stage->scrollOffset);
    }
    if (stage->curtainOffset == STAGE_ACTING_CURTAIN_OPEN) {
        stage->curtainClosed = FALSE;
    }
    GFL_BGSystemMoveBG(2, BG_MOVE_SET_Y, stage->curtainOffset);
}

// Read only by StageActing_GetUnused. Defined after StageActing_UpdateScroll, with STAGE_ACTING_VRAM_CONFIG first among
// the tables: one of the orders that lay out the file's data as the original does
const u32 STAGE_ACTING_UNUSED = 0x01600002;

// Runs the program's first script, synced with the scripts of the four positions that differ from it
static void StageActing_StartScripts(StageActing *stage) {
    u8 i;
    u32 *script = stage->script;
    u8 indexes[4] = { 2, 3, 4, 5 };

    StageScript_CreateScript(stage->scriptSystem, (u8 *)script + script[0], TRUE);
    for (i = 0; i < 4; i++) {
        if (script[0] != script[indexes[i]]) {
            StageScript_CreateScript(stage->scriptSystem, (u8 *)stage->script + script[indexes[i]], TRUE);
        }
    }
}

void StageActing_StartAppealScript(StageActing *stage, u8 file, u8 pos) {
    u32 *script = GFL_ArcToolReadHeapNewLZ(stage->arc, file + 55, FALSE, stage->heapId);

    if (stage->param->pokes[pos]->points >= 70) {
        StageScript_CreateScriptFile(stage->scriptSystem, script, 0, 1 << pos);
    } else if (stage->param->pokes[pos]->points >= 40) {
        StageScript_CreateScriptFile(stage->scriptSystem, script, 1, 1 << pos);
    } else {
        StageScript_CreateScriptFile(stage->scriptSystem, script, 2, 1 << pos);
    }
}

void StageActing_StartPokemonScript(StageActing *stage, u8 file, u8 pokemonMask) {
    u32 *script = GFL_ArcToolReadHeapNewLZ(stage->arc, file + 75, FALSE, stage->heapId);

    StageScript_CreateScriptFile(stage->scriptSystem, script, 0, pokemonMask);
}

static void StageActing_UpdatePalette(StageActing *stage) {
    u8 i;
    fx32 ratio;

    if (stage->paletteAnimPhase + 0x160 >= 0x10000) {
        stage->paletteAnimPhase = stage->paletteAnimPhase + 0x160 - 0x10000;
    } else {
        stage->paletteAnimPhase += 0x160;
    }
    ratio = (FX_SinIdx(stage->paletteAnimPhase) + FX32_ONE) / 2;
    for (i = 0; i < 16; i++) {
        stage->paletteWork[i] = GX_RGB((u8)((stage->paletteBase[i] & GX_RGB_R_MASK) >> GX_RGB_R_SHIFT) +
                                           (s8)((stage->paletteDiffR[i] * ratio) >> FX32_SHIFT),
                                       (u8)((stage->paletteBase[i] & GX_RGB_G_MASK) >> GX_RGB_G_SHIFT) +
                                           (s8)((stage->paletteDiffG[i] * ratio) >> FX32_SHIFT),
                                       (u8)((stage->paletteBase[i] & GX_RGB_B_MASK) >> GX_RGB_B_SHIFT) +
                                           (s8)((stage->paletteDiffB[i] * ratio) >> FX32_SHIFT));
    }
    NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_BG_PLTT_SUB, 0, stage->paletteWork, 0x20);
}

static void StageActing_InitMessage(StageActing *stage) {
    stage->messageWindow = BmpWindow_CreateDynamic(1, 4, 20, 24, 4, 15, 1);
    BmpWindow_FlushChar(stage->messageWindow);
    BmpWindow_FlushMap(stage->messageWindow);
    GFL_BGSystemLoadScript(1);
    stage->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, stage->heapId);
    stage->messageData = GFL_MessageDataCreateFromHandle(stage->param->ov210->messageArc, stage->heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 15 * 0x20, 0x20, stage->heapId);
    stage->tcbExManager = GFL_TCBExManagerCreate(stage->heapId, stage->heapId, 3, 0x100);
    stage->printStream = NULL;
    stage->messageString = NULL;
    stage->printing = FALSE;
    stage->printQueue = PrintQueue_CreateDefault(stage->heapId);
}

static void StageActing_UpdateMessage(StageActing *stage) {
    GFL_TCBExManagerUpdate(stage->tcbExManager);
    if (stage->printStream != NULL && PrintStream_GetState(stage->printStream) == PRINT_STREAM_DONE) {
        PrintStream_Delete(stage->printStream);
        stage->printStream = NULL;
    }
    if (stage->printing == TRUE) {
        PrintQueue_Main(stage->printQueue);
        if (PrintQueue_IsEmpty(stage->printQueue) == TRUE) {
            BmpWindow_FlushChar(stage->messageWindow);
            stage->printing = FALSE;
        }
    }
}

void StageActing_PrintMessage(StageActing *stage, u16 messageId, u32 wait) {
    if (stage->printStream != NULL) {
        PrintStream_Delete(stage->printStream);
        stage->printStream = NULL;
    }
    if (stage->messageString != NULL) {
        GFL_StringBufFree(stage->messageString);
        stage->messageString = NULL;
    }
    GFL_BitmapFill(BmpWindow_GetBitmap(stage->messageWindow), 0);
    stage->messageString = GFL_MessageDataLoadStringBufferNew(stage->messageData, messageId);
    if (wait != STAGE_ACTING_PRINT_NOW) {
        stage->printStream = PrintStream_Create(stage->messageWindow, 0, 0, stage->messageString, stage->font, wait,
                                                stage->tcbExManager, 2, stage->heapId, 0);
    } else {
        PrintQueue_Print(stage->printQueue, BmpWindow_GetBitmap(stage->messageWindow), 0, 0, stage->messageString,
                         stage->font);
        stage->printing = TRUE;
        GFL_StringBufFree(stage->messageString);
        stage->messageString = NULL;
    }
}

void StageActing_ClearMessage(StageActing *stage) {
    if (stage->printStream != NULL) {
        PrintStream_Delete(stage->printStream);
        stage->printStream = NULL;
    }
    if (stage->messageString != NULL) {
        GFL_StringBufFree(stage->messageString);
        stage->messageString = NULL;
    }
    GFL_BitmapFill(BmpWindow_GetBitmap(stage->messageWindow), 0);
    BmpWindow_FlushChar(stage->messageWindow);
}

// The audience cheers the Pokémon in the limelight or in focus, or looks at the only light, or cheers the leaders
static void StageActing_UpdateAudience(StageActing *stage) {
    if (stage->audienceRefresh == TRUE) {
        u8 lightCount = 0;
        u8 light;
        u8 i;

        for (i = 0; i < 4; i++) {
            StageAudience_SetCheerPokemon(stage->audience, i, FALSE);
        }
        StageAudience_SetLookLight(stage->audience, STAGE_AUDIENCE_NONE);
        stage->followPosition = STAGE_ACTING_NO_POKEMON;
        stage->followLight = STAGE_ACTING_NO_LIGHT;
        for (i = 0; i < 4; i++) {
            if (stage->lights[i] != NULL) {
                light = i;
                lightCount++;
            }
        }
        if (stage->lightUpPosition < STAGE_ACTING_NO_POKEMON) {
            stage->followPosition = stage->lightUpPosition;
            StageAudience_SetCheerPokemon(stage->audience, stage->lightUpPosition, TRUE);
        } else if (stage->audienceFocusPosition < STAGE_ACTING_NO_POKEMON) {
            stage->followPosition = stage->audienceFocusPosition;
            StageAudience_SetCheerPokemon(stage->audience, stage->audienceFocusPosition, TRUE);
        } else if (lightCount == 1) {
            stage->followLight = light;
            StageAudience_SetLookLight(stage->audience, light);
        } else {
            for (i = 0; i < 4; i++) {
                if (stage->ranks[i] == 0) {
                    StageAudience_SetCheerPokemon(stage->audience, i, TRUE);
                }
            }
        }
        stage->audienceRefresh = FALSE;
    }
}

void StageActing_SetAudienceFocus(StageActing *stage, u8 pos, BOOL focus) {
    if (focus == TRUE) {
        stage->audienceFocusPosition = pos;
    } else {
        stage->audienceFocusPosition = STAGE_ACTING_NO_POKEMON;
    }
    stage->audienceRefresh = TRUE;
}

void StageActing_RefreshAudience(StageActing *stage) {
    stage->audienceRefresh = TRUE;
}

static void StageActing_UpdateRanks(StageActing *stage) {
    u8 i;
    u8 j;

    for (i = 0; i < 4; i++) {
        stage->ranks[i] = 0;
    }
    for (i = 0; i < 4; i++) {
        u16 points = stage->param->pokes[i]->points + stage->bonusPoints[i];

        for (j = 0; j < 4; j++) {
            if (i != j && (u16)(stage->param->pokes[j]->points + stage->bonusPoints[j]) > points) {
                stage->ranks[i]++;
            }
        }
    }
}

void StageActing_PlayStream(StageActing *stage, u16 seq) {
    stage->streamPlaying = TRUE;
    GFL_SoundBGMSetLoadedData(stage->sound[MUSICAL_SOUND_SEQUENCE], stage->sound[MUSICAL_SOUND_BANK], seq);
}

void StageActing_PlaySequence(StageActing *stage, u16 seq) {
    stage->sequencePlaying = TRUE;
    GFL_SoundBGMStartSequence(seq);
}

void StageActing_StopSequence(StageActing *stage) {
    stage->sequencePlaying = FALSE;
    GFL_SoundBGMStopSequence();
}

void StageActing_PlayWave(StageActing *stage, u16 waveArc, u16 index, u16 srcIndex) {
    GFL_SoundReplaceWave(waveArc, index, stage->sound[MUSICAL_SOUND_WAVE_ARCHIVE], srcIndex);
}

void StageActing_PlayBgm(StageActing *stage, u32 bgm) {
    stage->bgmPlaying = TRUE;
    GFL_SoundBGMPlay(bgm, SND_CHANNEL_MASK_ALL);
}

void StageActing_StopBgm(StageActing *stage) {
    stage->bgmPlaying = FALSE;
    GFL_SoundBGMStopImmediate();
}

void StageActing_PlayApplause(StageActing *stage) {
    u8 i;
    u8 minPoints = 0xff;

    for (i = 0; i < 4; i++) {
        u16 points = stage->param->pokes[i]->points + stage->bonusPoints[i];

        if (minPoints > points) {
            minPoints = points;
        }
    }
    if (minPoints >= 70) {
        GFL_SoundSEPlay(SEQ_SE_MSCL_09);
    } else if (minPoints >= 30) {
        GFL_SoundSEPlay(SEQ_SE_MSCL_10);
    } else if (minPoints >= 1) {
        GFL_SoundSEPlay(SEQ_SE_MSCL_11);
    }
}

void StageActing_UseItem(StageActing *stage, u32 equipPosition) {
    if (stage->param->comm == NULL) {
        StageActing_RequestItemUse(stage, stage->playerPosition, equipPosition);
    } else {
        stage->commSendPending = TRUE;
        stage->commSendEquip = equipPosition;
    }
}

static void StageActing_RequestItemUse(StageActing *stage, u8 pos, u32 equip) {
    stage->useRequest[pos] = TRUE;
    stage->useEquip[pos] = equip;
}

BOOL StageActing_IsUsingItem(StageActing *stage) {
    return StageActing_IsPokemonUsingItem(stage, stage->playerPosition);
}

static BOOL StageActing_IsPokemonUsingItem(StageActing *stage, u8 pos) {
    if (StagePokemon_IsItemEffect(stage->pokemonSystem, stage->pokes[pos]) == TRUE) {
        return TRUE;
    }
    return stage->useRequest[pos];
}

// Starts the props the Pokémon asked to use, puts one of them in the limelight, and when its time ends scores it
static void StageActing_UpdateItemUse(StageActing *stage) {
    u8 userCount = 0;
    u8 users[4];
    u8 i;

    StageActing_UpdateNpcItemUse(stage);
    if (stage->param->comm != NULL && stage->commSendPending == TRUE &&
        MusicalComm_RequestEquip(stage->param->comm, stage->commSendEquip) == TRUE) {
        stage->commSendPending = FALSE;
    }
    if (stage->param->comm == NULL) {
        for (i = 0; i < 4; i++) {
            if (stage->useRequest[i] == TRUE) {
                StagePokemon_StartItemEffect(stage->pokemonSystem, stage->pokes[i], stage->useEquip[i]);
                users[userCount] = i;
                userCount++;
                stage->useRequest[i] = FALSE;
                if (stage->useEquip[i] == MUSICAL_POKEMON_DRAW_EQUIP_HAND_R) {
                    stage->handPropUsed[i][0] = TRUE;
                } else if (stage->useEquip[i] == MUSICAL_POKEMON_DRAW_EQUIP_HAND_L) {
                    stage->handPropUsed[i][1] = TRUE;
                }
                StageActing_SetNpcItemTiming(stage, STAGE_ACTING_NPC_TIMING_ON_ITEM_USE, i);
            }
        }
        if (userCount != 0) {
            if (stage->lightUpPosition == STAGE_ACTING_NO_POKEMON) {
                stage->lightUpScores = TRUE;
            } else {
                stage->lightUpScores = FALSE;
            }
            stage->lightUpTimer = STAGE_ACTING_LIGHT_UP_FRAMES;
            stage->lightUpPosition = users[GFL_RandomLCAlt(userCount)];
            stage->lightUpEquip = stage->useEquip[stage->lightUpPosition];
            stage->audienceRefresh = TRUE;
        }
    } else {
        u8 lightUpPosition = MusicalComm_GetLimelightPosition(stage->param->comm);

        if (lightUpPosition < STAGE_ACTING_NO_POKEMON) {
            if (stage->lightUpPosition == STAGE_ACTING_NO_POKEMON) {
                stage->lightUpScores = TRUE;
            } else {
                stage->lightUpScores = FALSE;
            }
            stage->lightUpTimer = STAGE_ACTING_LIGHT_UP_FRAMES;
            stage->lightUpPosition = lightUpPosition;
            stage->lightUpEquip = MusicalComm_GetEquipUsed(stage->param->comm, lightUpPosition);
            stage->audienceRefresh = TRUE;
            MusicalComm_ClearLimelightPosition(stage->param->comm);
        }
        for (i = 0; i < 4; i++) {
            u8 equip = MusicalComm_GetEquipUsed(stage->param->comm, i);

            if (equip != STAGE_ACTING_EQUIP_NONE) {
                StagePokemon_StartItemEffect(stage->pokemonSystem, stage->pokes[i], equip);
                MusicalComm_ClearEquipUsed(stage->param->comm, i);
                if (equip == MUSICAL_POKEMON_DRAW_EQUIP_HAND_R) {
                    stage->handPropUsed[i][0] = TRUE;
                } else if (equip == MUSICAL_POKEMON_DRAW_EQUIP_HAND_L) {
                    stage->handPropUsed[i][1] = TRUE;
                }
                StageActing_SetNpcItemTiming(stage, STAGE_ACTING_NPC_TIMING_ON_ITEM_USE, i);
            }
        }
    }
    if (stage->lightUpTimer != 0) {
        if (stage->lightUpTimer > stage->updateCount) {
            stage->lightUpTimer -= (u16)stage->updateCount;
        } else {
            stage->lightUpTimer = 0;
            if (stage->lightUpScores == TRUE) {
                if (stage->param->comm == NULL) {
                    u32 se = StageActing_ScoreItem(stage, stage->lightUpPosition, stage->lightUpEquip);

                    stage->param->pokes[stage->lightUpPosition]->likedEquips[stage->lightUpEquip] = TRUE;
                    GFL_SoundSEPlay(se);
                } else if (GFL_NetIsParent() == TRUE) {
                    if (StageActing_ScoreItem(stage, stage->lightUpPosition, stage->lightUpEquip) == SEQ_SE_MSCL_11) {
                        MusicalComm_QueueEquipResult(stage->param->comm, stage->lightUpPosition, stage->lightUpEquip,
                                                     1);
                    } else {
                        MusicalComm_QueueEquipResult(stage->param->comm, stage->lightUpPosition, stage->lightUpEquip,
                                                     2);
                    }
                }
            }
            stage->lightUpPosition = STAGE_ACTING_NO_POKEMON;
            stage->audienceRefresh = TRUE;
        }
    }
}

// Adds the points of a prop to the Pokémon's, and returns the sound of the audience's reaction
static u32 StageActing_ScoreItem(StageActing *stage, u8 pos, u8 equip) {
    u8 points = MusicalProgram_GetPropPoints(
        stage->param->program,
        MusicalItemData_GetKind(StageActing_GetItemData(stage), stage->param->pokes[pos]->equips[equip].itemId));

    stage->bonusPoints[pos] += points;
    StageActing_UpdateRanks(stage);
    if (points >= 7) {
        return SEQ_SE_MSCL_10;
    }
    return SEQ_SE_MSCL_11;
}

static void StageActing_UpdateNpcItemUse(StageActing *stage) {
    u8 i;

    if (stage->param->comm == NULL || GFL_NetIsParent() == TRUE) {
        for (i = 0; i < 4; i++) {
            if (stage->npcUseWait[i] != 0) {
                stage->npcUseWait[i]--;
                if (stage->npcUseWait[i] == 0) {
                    if (stage->param->comm == NULL) {
                        StageActing_RequestItemUse(stage, i, stage->npcUseEquip[i]);
                    } else {
                        MusicalComm_SetEquipRequest(stage->param->comm, i, stage->npcUseEquip[i]);
                    }
                }
            }
        }
    }
}

static inline u8 StageActing_RandomHand(void) {
    if ((u8)GFL_RandomMTRange(2) == 0) {
        return MUSICAL_POKEMON_DRAW_EQUIP_HAND_R;
    }
    return MUSICAL_POKEMON_DRAW_EQUIP_HAND_L;
}

void StageActing_SetNpcItemTiming(StageActing *stage, u32 timing, u8 pos) {
    u8 i;

    if (stage->param->comm == NULL || GFL_NetIsParent() == TRUE) {
        for (i = 0; i < 4; i++) {
            BOOL hand[2] = { FALSE, FALSE };
            MusicalPokemon *pokemon = stage->param->pokes[i];

            if (pokemon->owner == MUSICAL_POKEMON_OWNER_STAGE && StageActing_IsPokemonUsingItem(stage, i) != TRUE &&
                stage->npcUseWait[i] == 0) {
                if (pokemon->equips[MUSICAL_POKEMON_DRAW_EQUIP_HAND_R].itemId != MUSICAL_ITEM_NONE &&
                    stage->handPropUsed[i][0] == FALSE) {
                    hand[0] = TRUE;
                }
                if (pokemon->equips[MUSICAL_POKEMON_DRAW_EQUIP_HAND_L].itemId != MUSICAL_ITEM_NONE &&
                    stage->handPropUsed[i][1] == FALSE) {
                    hand[1] = TRUE;
                }
                if (hand[0] != FALSE || hand[1] != FALSE) {
                    u8 equip;

                    if (hand[0] == TRUE && hand[1] == FALSE) {
                        equip = MUSICAL_POKEMON_DRAW_EQUIP_HAND_R;
                    } else if (hand[1] == TRUE && hand[0] == FALSE) {
                        equip = MUSICAL_POKEMON_DRAW_EQUIP_HAND_L;
                    } else {
                        equip = StageActing_RandomHand();
                    }
                    switch (timing) {
                    case STAGE_ACTING_NPC_TIMING_ON_APPEAL:
                        if (pokemon->handPropUse == STAGE_ACTING_USE_ON_APPEAL && i == pos) {
                            stage->npcUseWait[i] = 30 + GFL_RandomMTRange(30);
                            stage->npcUseEquip[i] = equip;
                        }
                        break;
                    case STAGE_ACTING_NPC_TIMING_ON_ITEM_USE:
                        if (pokemon->handPropUse == STAGE_ACTING_USE_OFTEN && GFL_RandomMTRange(100) < 50) {
                            stage->npcUseWait[i] = 60 + GFL_RandomMTRange(60);
                            stage->npcUseEquip[i] = equip;
                        }
                        if (pokemon->handPropUse == STAGE_ACTING_USE_SOMETIMES && GFL_RandomMTRange(100) < 25) {
                            stage->npcUseWait[i] = 60 + GFL_RandomMTRange(60);
                            stage->npcUseEquip[i] = equip;
                        }
                        break;
                    case STAGE_ACTING_NPC_TIMING_PROGRAMMED_DELAY:
                        if (pokemon->handPropUse != 0 && pokemon->handPropUse < STAGE_ACTING_USE_ON_APPEAL) {
                            s8 jitter = GFL_RandomMTRange(121) - 60;
                            int wait = pokemon->handPropUse + jitter;

                            if (wait < 0) {
                                stage->npcUseWait[i] = 0;
                            } else {
                                stage->npcUseWait[i] = wait;
                            }
                            stage->npcUseEquip[i] = equip;
                        }
                        break;
                    }
                }
            }
        }
    }
}

static void StageActing_InitAppealEffect(StageActing *stage) {
    stage->appealEffect = StageEffect_AddEffect(stage->effectSystem, 54);
}

static void StageActing_TermAppealEffect(StageActing *stage) {
    StageEffect_DelEffect(stage->effectSystem, stage->appealEffect);
}

void StageActing_StartAppealEffect(StageActing *stage, u8 pos) {
    VecFx32 pokemonPosition;
    u8 i;

    StagePokemon_GetPosition(stage->pokemonSystem, stage->pokes[pos], &pokemonPosition);
    pokemonPosition.x = pokemonPosition.x / 16;
    pokemonPosition.y = (FX32_CONST(192) - (pokemonPosition.y - FX32_CONST(32))) / 16;
    pokemonPosition.z = FX32_CONST(180);
    for (i = 0; i < 3; i++) {
        StageEffect_CreateEmitter(stage->appealEffect, i, &pokemonPosition);
    }
    GFL_SoundSEPlay(SEQ_SE_MSCL_20);
}

void StageActing_EnableButtons(StageActing *stage) {
    StageButton_SetShowFlag(stage->button, TRUE);
}

void StageActing_DisableButtons(StageActing *stage) {
    StageButton_SetShowFlag(stage->button, FALSE);
}

StagePokemonSystem *StageActing_GetPokemonSystem(StageActing *stage) {
    return stage->pokemonSystem;
}

StagePokemon *StageActing_GetPokemon(StageActing *stage, u8 pos) {
    return stage->pokes[pos];
}

StageObjSystem *StageActing_GetObjSystem(StageActing *stage) {
    return stage->objSystem;
}

StageObj *StageActing_GetObj(StageActing *stage, u8 index) {
    return stage->objs[index];
}

void StageActing_SetObj(StageActing *stage, StageObj *obj, u8 index) {
    stage->objs[index] = obj;
}

StageEffectSystem *StageActing_GetEffectSystem(StageActing *stage) {
    return stage->effectSystem;
}

StageEffect *StageActing_GetEffect(StageActing *stage, u8 index) {
    return stage->effects[index];
}

void StageActing_SetEffect(StageActing *stage, StageEffect *effect, u8 index) {
    stage->effects[index] = effect;
}

StageLightSystem *StageActing_GetLightSystem(StageActing *stage) {
    return stage->lightSystem;
}

StageLight *StageActing_GetLight(StageActing *stage, u8 index) {
    return stage->lights[index];
}

void StageActing_SetLight(StageActing *stage, StageLight *light, u8 index) {
    stage->lights[index] = light;
}

StageAudience *StageActing_GetAudience(StageActing *stage) {
    return stage->audience;
}

u16 StageActing_GetCurtainOffset(StageActing *stage) {
    return stage->curtainOffset;
}

void StageActing_SetCurtainOffset(StageActing *stage, u16 offset) {
    stage->curtainOffset = offset;
}

u16 StageActing_GetScrollOffset(StageActing *stage) {
    return stage->scrollOffset;
}

void StageActing_SetScrollTarget(StageActing *stage, u16 target) {
    stage->scrollTarget = target;
}

MusicalItemTable *StageActing_GetItemData(StageActing *stage) {
    return MusicalItemDraw_GetItemData(stage->itemDraw);
}

u8 StageActing_GetLightUpPokemon(StageActing *stage) {
    return stage->lightUpPosition;
}

u8 StageActing_GetPoints(StageActing *stage, u8 pos) {
    return stage->param->pokes[pos]->points;
}

u8 StageActing_GetBonusPoints(StageActing *stage, u8 pos) {
    return stage->bonusPoints[pos];
}

void StageActing_SetScrollFixed(StageActing *stage, BOOL fixed) {
    stage->scrollFixed = fixed;
}

void StageActing_SetScriptScroll(StageActing *stage, BOOL scroll) {
    stage->scriptScroll = scroll;
}

u32 StageActing_GetUpdateCount(StageActing *stage) {
    return stage->updateCount;
}

static void StageActing_DrawDebug(StageActing *stage) {
}
