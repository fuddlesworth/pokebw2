// The ROM names this file psel.c.
#include "types.h"
#include "app/pokemon_select/pokemon_select.h"
#include "app/pokemon_select/pokemon_select_graphic.h"
#include "constants/arc.h"
#include "constants/script_text_banks.h"
#include "constants/sound.h"
#include "constants/species.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_fade.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nnsys/g2d.h"
#include "nnsys/gfd.h"
#include "pml/pml_pokemon_graphic.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_word_set.h"
#include "text/script/aspertia_city.h"

// The choice of a starter Pokémon, named after the ROM's "psel.c": the gift box opens on the main screen, a 3D scene
// whose camera follows a curve, and the player picks one of its three Poké Balls with the keys or by touching it. The
// sub screen shows the three Pokémon, the picked one jumping to the front.

#define POKEMON_SELECT_POKEMON_COUNT 3
// No ball is picked
#define POKEMON_SELECT_CHOICE_NONE 4

// The three balls, in the order of sPokemonSelectSpecies
enum {
    POKEMON_SELECT_CHOICE_SNIVY,
    POKEMON_SELECT_CHOICE_TEPIG,
    POKEMON_SELECT_CHOICE_OSHAWOTT,
};

// The fade-in of the Pokemon
enum {
    POKEMON_SELECT_POKEMON_FADE_NONE,
    POKEMON_SELECT_POKEMON_FADE_SHOW,
    POKEMON_SELECT_POKEMON_FADE_ALPHA,
    POKEMON_SELECT_POKEMON_FADE_FINISH,
};

// The members of the archive (ARCID_PSEL) that the code names
enum {
    POKEMON_SELECT_ARC_SUB_BG_NCLR = 7,
    POKEMON_SELECT_ARC_CURSOR_NCLR = 11,
    POKEMON_SELECT_ARC_SUB_BG_NCGR = 16,
    POKEMON_SELECT_ARC_CURSOR_NCGR = 17,
    POKEMON_SELECT_ARC_SUB_BG_BACK_NSCR = 19,
    POKEMON_SELECT_ARC_SUB_BG_FRONT_NSCR = 20,
    POKEMON_SELECT_ARC_CURSOR_NCER = 24,
    POKEMON_SELECT_ARC_CURSOR_NANR = 28,
    POKEMON_SELECT_ARC_BOX_NSBMD = 34,
    POKEMON_SELECT_ARC_BOX_ANIM_1 = 35,
    POKEMON_SELECT_ARC_BOX_ANIM_2 = 36,
    POKEMON_SELECT_ARC_BOX_ANIM_3 = 37,
    POKEMON_SELECT_ARC_CAMERA_CURVE = 38,
    POKEMON_SELECT_ARC_BALL_NSBMD = 39,
    POKEMON_SELECT_ARC_BALL_ANIM_1 = 40,
    POKEMON_SELECT_ARC_BALL_ANIM_2 = 41,
};

// The sequences of the process, which sPokemonSelectSequenceFuncs runs
enum {
    POKEMON_SELECT_SEQUENCE_START,
    POKEMON_SELECT_SEQUENCE_INIT,
    POKEMON_SELECT_SEQUENCE_LOAD,
    POKEMON_SELECT_SEQUENCE_FADE_IN,
    POKEMON_SELECT_SEQUENCE_MAIN,
    POKEMON_SELECT_SEQUENCE_FADE_OUT,
    POKEMON_SELECT_SEQUENCE_UNLOAD,
    POKEMON_SELECT_SEQUENCE_FREE,
    POKEMON_SELECT_SEQUENCE_END,
};

// What the VBlank task is asked to show or hide: the main screen's text BGs, the sub screen's, and the message BG alone
#define POKEMON_SELECT_BG_REQUEST_MAIN_ON 0x4
#define POKEMON_SELECT_BG_REQUEST_MAIN_OFF 0x8
#define POKEMON_SELECT_BG_REQUEST_SUB_ON 0x10
#define POKEMON_SELECT_BG_REQUEST_SUB_OFF 0x20
#define POKEMON_SELECT_BG_REQUEST_MESSAGE_ON 0x40
#define POKEMON_SELECT_BG_REQUEST_MESSAGE_OFF 0x80

// The frames of the intro, the box opening: when the screen flashes white, when the balls appear, and its length
#define POKEMON_SELECT_INTRO_FLASH_FRAME 160
#define POKEMON_SELECT_INTRO_BALLS_FRAME 162
#define POKEMON_SELECT_INTRO_SE_FRAME 202
#define POKEMON_SELECT_INTRO_FRAMES 278

// The 3D objects' and the camera curve's animation speed: half a frame each frame
#define POKEMON_SELECT_ANIM_SPEED FX32_HALF

// A Pokémon's palette, and the background's: at its own colors, fading to the other ones, at them, and fading back
enum {
    POKEMON_SELECT_PALETTE_NORMAL,
    POKEMON_SELECT_PALETTE_TO_DARK,
    POKEMON_SELECT_PALETTE_DARK,
    POKEMON_SELECT_PALETTE_TO_NORMAL,
};

// The states of a Pokémon's picture: small at the back, jumping to the middle, waiting there, jumping to the front,
// and big at the front
enum {
    POKEMON_SELECT_POKEMON_BACK,
    POKEMON_SELECT_POKEMON_JUMP_1,
    POKEMON_SELECT_POKEMON_MIDDLE,
    POKEMON_SELECT_POKEMON_JUMP_2,
    POKEMON_SELECT_POKEMON_FRONT,
};

// What a Pokémon's picture is asked to do: come to the front, or go back
enum {
    POKEMON_SELECT_POKEMON_REQUEST_NONE,
    POKEMON_SELECT_POKEMON_REQUEST_FRONT,
    POKEMON_SELECT_POKEMON_REQUEST_BACK,
};

// The 3D objects
enum {
    POKEMON_SELECT_OBJ_BOX,
    POKEMON_SELECT_OBJ_BALL_1,
    POKEMON_SELECT_OBJ_BALL_2,
    POKEMON_SELECT_OBJ_BALL_3,
    POKEMON_SELECT_OBJ_COUNT,
};

typedef struct {
    u16 actor;
    SRTMatrix status;
    BOOL draw;
} PokemonSelectObj;

typedef struct {
    u32 chars;
    u32 pltt;
    u32 cellAnim;
} PokemonSelectPokemonResource;

// A Pokémon on the sub screen: its still picture (0), shown while it fades in, and the scaled one (1) that jumps
typedef struct {
    PokemonSelectPokemonResource res[2];
    CellActor *cellActor[2];
    u16 paletteNormal[16];
    u16 paletteDark[16];
    u16 paletteNow[16];
    u16 paletteState;
    u16 paletteStep;
    u16 frame;
    u32 state;
    u32 request;
    // Set with a request, and cleared once the picture moves
    BOOL unmoved;
} PokemonSelectPokemon;

typedef struct {
    HeapID heapId;
    PokemonSelectParam *param;
    BOOL touchMode;
    s32 step;
    u32 frame;
    PokemonSelectGraphic *graphic;
    Font *font;
    PrintQueue *printQueue;
    TCB *vblankTask;
    u32 bgRequest;
    G3DManager *g3dManager;
    u16 scene;
    // The box, then the three balls, as indices into objs
    u16 objIdx[POKEMON_SELECT_OBJ_COUNT];
    u16 objCount;
    PokemonSelectObj *objs;
    G3DCurve *cameraCurve;
    s32 cameraBall;
    BOOL cameraReverse;
    u32 cameraFrame;
    u32 introFrame;
    PokemonSelectPokemon poke[POKEMON_SELECT_POKEMON_COUNT];
    s32 fadeCount;
    u32 fadeState;
    u32 cursorChars;
    u32 cursorPltt;
    u32 cursorCellAnim;
    CellActor *cursor;
    s32 choice;
    // The ball whose animation plays
    int ball;
    // Set when the picked Pokémon reaches the front
    BOOL pokemonArrived;
    MsgData *msgData;
    BmpWin *win[3];
    BOOL windowDone[3];
    PrintStream *stream;
    TCBExManager *tcbMgr;
    StrBuf *stringBuffer;
    AppTaskMenuRes *menuResource;
    AppTaskMenuWin *button;
    AppTaskMenu *yesNumber;
    u16 unk264;
    // The sub screen's BG palettes of the three Pokémon and of no choice, the one the fade started from and the shown
    // one
    u16 bgPalette[4][0x80];
    u16 bgPaletteFrom[0x80];
    u16 bgPaletteNow[0x80];
    BOOL bgPaletteActive;
    u8 bgPaletteStep;
    u8 bgPaletteTarget;
    s32 fadeFreq;
} PselWork;

// The camera curve's frames of a ball: the zoom on it and its end, the picked ball's flight and its end, and when the
// screen starts to fade out
typedef struct {
    u16 zoom[2];
    u16 decideStart;
    u16 decideEnd;
    u16 fadeOut;
} PokemonSelectCameraFrames;

// A Pokémon's picture at the back, in the middle and at the front: its position, its scale in 16ths, how long it waits
// in the middle, and the length and height of its two jumps
typedef struct {
    u8 pos[3][2];
    u8 scale[3];
    u8 wait;
    u8 duration[2];
    u8 height[2];
} PokemonSelectPokemonMove;

// A Pokémon's files: the scaled picture's characters, cells and animation, and its two palettes
typedef struct {
    u8 chars;
    u8 pltt;
    u8 cell;
    u8 anim;
    u8 plttDark;
} PokemonSelectPokemonFiles;

typedef struct {
    u8 bg;
    u8 x;
    u8 y;
    u8 width;
    u8 height;
    u8 palette;
    u8 fromEnd;
    u8 unk7;
    u8 unk8;
} PokemonSelectWindowSetup;

typedef struct {
    u8 x;
    u8 y;
} PokemonSelectCursorPosition;

typedef s32 (*PokemonSelectSequenceFunction)(PselWork *wk, s32 *step);

static void PokemonSelectCurve_SetFrame(G3DCurve *curve, s32 frame);
static PokemonSelectObj *PokemonSelectObj_AllocAll(HeapID heapId, u16 count);
static void PokemonSelectObj_FreeAll(PokemonSelectObj *objs);
static BOOL PokemonSelectProc_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PokemonSelectProc_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PokemonSelectProc_Main(GameProc *proc, u32 *state, void *param, void *work);
static void PokemonSelect_VBlank(TCB *tcb, void *data);
static void PokemonSelect3D_Draw(PselWork *wk);
static void PokemonSelect3D_Init(PselWork *wk);
static void PokemonSelect3D_Free(PselWork *wk);
static void PokemonSelect3D_Load(PselWork *wk);
static void PokemonSelect3D_Unload(PselWork *wk);
static void PokemonSelect3D_UpdateIntro(PselWork *wk);
static void PokemonSelectCamera_StartZoom(PselWork *wk, s32 ball, BOOL reverse);
static BOOL PokemonSelectCamera_IsZoomDone(PselWork *wk);
static void PokemonSelectCamera_UpdateZoom(PselWork *wk);
static void PokemonSelectCamera_StartDecide(PselWork *wk, s32 ball);
static void PokemonSelectCamera_UpdateDecide(PselWork *wk);
static void PokemonSelectBall_Select(PselWork *wk, int ball);
static void PokemonSelectBall_Update(PselWork *wk);
static void PokemonSelectPokemon_Load(PselWork *wk);
static void PokemonSelectPokemon_Unload(PselWork *wk);
static s16 PokemonSelectPokemon_CalculationJump(CellActorPosition *pos, CellActorScale *scale, u8 x0, u8 y0, u8 x1,
                                                u8 y1, u8 scale0, u8 scale1, u32 duration, u8 height, u32 frame);
static void PokemonSelectPokemon_Update(PselWork *wk);
static void PokemonSelectPokemon_Select(PselWork *wk, s32 ball);
static void PokemonSelectPokemon_StartFadeIn(PselWork *wk);
static BOOL PokemonSelectPokemon_IsFadeInDone(PselWork *wk);
static void PokemonSelectPokemon_UpdateFadeIn(PselWork *wk);
static void PokemonSelectCursor_Load(PselWork *wk);
static void PokemonSelectCursor_Unload(PselWork *wk);
static void PokemonSelectCursor_Show(PselWork *wk, BOOL show);
static void PokemonSelectCursor_Move(PselWork *wk);
static void PokemonSelectBand_Init(PselWork *wk);
static void PokemonSelectBand_Free(PselWork *wk);
static void PokemonSelectBand_LoadScreens(PselWork *wk);
static void PokemonSelectBand_ClearScreens(PselWork *wk);
static void PokemonSelectSubBG_Load(PselWork *wk);
static void PokemonSelectSubBG_Unload(PselWork *wk);
static void PokemonSelectText_Init(PselWork *wk);
static void PokemonSelectText_Free(PselWork *wk);
static void PokemonSelectText_Update(PselWork *wk);
static BOOL PokemonSelectText_Flush(PselWork *wk);
static void PokemonSelectText_StartStream(PselWork *wk, u32 messageId);
static BOOL PokemonSelectText_UpdateStream(PselWork *wk);
static void PokemonSelectText_ClearStream(PselWork *wk);
static void PokemonSelectText_PrintType(PselWork *wk, s32 ball);
static void PokemonSelectText_ClearType(PselWork *wk);
static void PokemonSelectMenu_InitResource(PselWork *wk);
static void PokemonSelectMenu_FreeResource(PselWork *wk);
static void PokemonSelectButton_Create(PselWork *wk);
static void PokemonSelectButton_Free(PselWork *wk);
static void PokemonSelectButton_Update(PselWork *wk);
static void PokemonSelectButton_Decide(PselWork *wk);
static BOOL PokemonSelectButton_IsFlashFinished(PselWork *wk);
static void PokemonSelectYesNo_Create(PselWork *wk);
static void PokemonSelectYesNo_Free(PselWork *wk);
static void PokemonSelectYesNo_Update(PselWork *wk);
static BOOL PokemonSelectYesNo_IsFlashFinished(PselWork *wk);
static BOOL PokemonSelectYesNo_IsYes(PselWork *wk);
static void PokemonSelect_SplitColor(u16 color, u16 *r, u16 *g, u16 *b);
static void PokemonSelectPokemonPalette_Load(PselWork *wk);
static void PokemonSelectPokemonPalette_Free(PselWork *wk);
static void PokemonSelectPokemonPalette_Update(PselWork *wk);
static void PokemonSelectBGPalette_Load(PselWork *wk);
static void PokemonSelectBGPalette_Free(PselWork *wk);
static void PokemonSelectBGPalette_Update(PselWork *wk);
static void PokemonSelectPalette_Load(PselWork *wk);
static void PokemonSelectPalette_Free(PselWork *wk);
static void PokemonSelectPalette_Update(PselWork *wk);
static void PokemonSelectPokemonPalette_Request(PselWork *wk, u8 poke, u32 state);
static void PokemonSelectBGPalette_SetTarget(PselWork *wk, u8 target);
static s32 PokemonSelectSequence_Start(PselWork *wk, s32 *step);
static s32 PokemonSelectSequence_Init(PselWork *wk, s32 *step);
static s32 PokemonSelectSequence_Load(PselWork *wk, s32 *step);
static s32 PokemonSelectSequence_FadeIn(PselWork *wk, s32 *step);
static s32 PokemonSelectSequence_Main(PselWork *wk, s32 *step);
static s32 PokemonSelectSequence_FadeOut(PselWork *wk, s32 *step);
static s32 PokemonSelectSequence_Unload(PselWork *wk, s32 *step);
static s32 PokemonSelectSequence_Free(PselWork *wk, s32 *step);
static s32 PokemonSelectSequence_End(PselWork *wk, s32 *step);

// The OBJ palettes of the sub screen that the Pokémon take
static const u8 sPokemonSelectPokemonPaletteSlots[POKEMON_SELECT_POKEMON_COUNT] = { 0, 1, 2 };

// The sub screen's BG palettes of the three Pokémon, and of no choice
static const u8 sPokemonSelectBGPaletteFiles[4] = { 9, 8, 10, 7 };

static const PokemonSelectCursorPosition sPokemonSelectCursorPositions[POKEMON_SELECT_POKEMON_COUNT] = { { 42, 29 },
                                                                                                         { 128, 29 },
                                                                                                         { 211, 29 } };

static const u16 sPokemonSelectSpecies[POKEMON_SELECT_POKEMON_COUNT] = { SPECIES_SNIVY, SPECIES_TEPIG,
                                                                         SPECIES_OSHAWOTT };

static const G3DSceneAnimationSetup sPokemonSelectBallAnimations[] = { { 5, 0 }, { 6, 0 } };

static const u32 sPokemonSelectTypeMessages[POKEMON_SELECT_POKEMON_COUNT] = {
    AspertiaCity_Text_GrassTypePokemon,
    AspertiaCity_Text_FireTypePokemon,
    AspertiaCity_Text_WaterTypePokemon,
};

static const G3DSceneAnimationSetup sPokemonSelectBoxAnimations[] = { { 1, 0 }, { 2, 0 }, { 3, 0 } };

static const PokemonSelectPokemonFiles sPokemonSelectPokemonFiles[POKEMON_SELECT_POKEMON_COUNT] = {
    { 12, 0, 21, 25, 1 },
    { 13, 2, 22, 26, 3 },
    { 14, 4, 23, 27, 5 },
};

static const G3DSceneResourceSetup sPokemonSelectSceneResources[] = {
    { ARCID_PSEL, POKEMON_SELECT_ARC_BOX_NSBMD, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_PSEL, POKEMON_SELECT_ARC_BOX_ANIM_1, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_PSEL, POKEMON_SELECT_ARC_BOX_ANIM_2, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_PSEL, POKEMON_SELECT_ARC_BOX_ANIM_3, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_PSEL, POKEMON_SELECT_ARC_BALL_NSBMD, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_PSEL, POKEMON_SELECT_ARC_BALL_ANIM_1, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_PSEL, POKEMON_SELECT_ARC_BALL_ANIM_2, 0, G3D_SCENE_RESOURCE_ARCSYS },
};

static const G3DSceneActorSetup sPokemonSelectSceneActors[] = {
    { 0, 0, 0, 0, sPokemonSelectBoxAnimations, NELEMS(sPokemonSelectBoxAnimations) },
    { 4, 0, 4, 0, sPokemonSelectBallAnimations, NELEMS(sPokemonSelectBallAnimations) },
    { 4, 0, 4, 0, sPokemonSelectBallAnimations, NELEMS(sPokemonSelectBallAnimations) },
    { 4, 0, 4, 0, sPokemonSelectBallAnimations, NELEMS(sPokemonSelectBallAnimations) },
};

static const G3DSceneSetup sPokemonSelectScene = {
    sPokemonSelectSceneResources,
    NELEMS(sPokemonSelectSceneResources),
    sPokemonSelectSceneActors,
    NELEMS(sPokemonSelectSceneActors),
};

// The three balls, and the button that confirms the choice
#define POKEMON_SELECT_TOUCH_BUTTON 3
// clang-format off
static const TouchRect sPokemonSelectTouchRects[] = {
    { TOUCH_RECT_CIRCLE, 60, 90, 27 },
    { TOUCH_RECT_CIRCLE, 128, 90, 27 },
    { TOUCH_RECT_CIRCLE, 200, 90, 27 },
    { 168, 191, 72, 183 },
    { TOUCH_RECT_END, 0, 0, 0 },
};

// clang-format on

// The window behind the Pokémon's picture, the message window, and the sub screen's
static const PokemonSelectWindowSetup sPokemonSelectWindowSetups[3] = {
    { 2, 4, 5, 24, 14, 14, TRUE, 0, 0 },
    { 2, 1, 19, 30, 2, 14, TRUE, 0, 0 },
    { 7, 1, 18, 30, 4, 1, TRUE, 0, 0 },
};

static const PokemonSelectCameraFrames sPokemonSelectCameraFrames[POKEMON_SELECT_POKEMON_COUNT] = {
    { { 340, 358 }, 440, 558, 500 },
    { { 360, 378 }, 560, 678, 620 },
    { { 380, 398 }, 680, 798, 740 },
};

static const VecFx32 sPokemonSelectBallPositions[POKEMON_SELECT_POKEMON_COUNT] = {
    { FX32_CONST(-4.4), FX32_CONST(28.3), FX32_CONST(13.6) },
    { 0, FX32_CONST(28.3), FX32_CONST(13.6) },
    { FX32_CONST(4.4), FX32_CONST(28.3), FX32_CONST(13.6) },
};

static const PokemonSelectSequenceFunction sPokemonSelectSequenceFuncs[] = {
    PokemonSelectSequence_Start,  PokemonSelectSequence_Init, PokemonSelectSequence_Load,
    PokemonSelectSequence_FadeIn, PokemonSelectSequence_Main, PokemonSelectSequence_FadeOut,
    PokemonSelectSequence_Unload, PokemonSelectSequence_Free, PokemonSelectSequence_End,
};

static const PokemonSelectPokemonMove sPokemonSelectPokemonMoves[POKEMON_SELECT_POKEMON_COUNT] = {
    { { { 53, 73 }, { 90, 83 }, { 128, 94 } }, { 8, 12, 16 }, 8, { 4, 4 }, { 32, 32 } },
    { { { 128, 68 }, { 128, 81 }, { 128, 94 } }, { 8, 12, 16 }, 8, { 4, 4 }, { 32, 32 } },
    { { { 202, 73 }, { 165, 83 }, { 128, 94 } }, { 8, 12, 16 }, 8, { 4, 4 }, { 32, 32 } },
};

const GameProcFunctions PokemonSelectProcFunctions = { PokemonSelectProc_Init, PokemonSelectProc_Main,
                                                       PokemonSelectProc_Exit };

// The background's palette of a choice
#define POKEMON_SELECT_BG_PALETTE_OF(choice) ((choice) == POKEMON_SELECT_CHOICE_NONE ? 3 : (choice))

// The camera curve advances half a frame for each frame of the game
static void PokemonSelectCurve_SetFrame(G3DCurve *curve, s32 frame) {
    GFL_G3DCurveFrameSet(curve, frame / 2);
}

static PokemonSelectObj *PokemonSelectObj_AllocAll(HeapID heapId, u16 count) {
    PokemonSelectObj *objs = GFL_HeapAllocate(heapId, sizeof(PokemonSelectObj) * count, TRUE, "psel.c", 620);
    u16 i;

    for (i = 0; i < count; i++) {
        VEC_Set(&objs[i].status.translation, 0, 0, 0);
        VEC_Set(&objs[i].status.scale, FX32_ONE, FX32_ONE, FX32_ONE);
        MTX_Identity33_(&objs[i].status.rotation);
    }
    return objs;
}

static void PokemonSelectObj_FreeAll(PokemonSelectObj *objs) {
    GFL_HeapFree(objs);
}

static BOOL PokemonSelectProc_Init(GameProc *proc, u32 *state, void *param, void *work) {
    PselWork *wk;

    GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 16, 0);
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_POKEMON_SELECT, 0x100000);
    wk = GFL_ProcInitSubsystem(proc, sizeof(PselWork), HEAPID_POKEMON_SELECT);
    MI_CpuFill8(wk, 0, sizeof(PselWork));
    wk->heapId = HEAPID_POKEMON_SELECT;
    wk->param = param;
    wk->fadeFreq = GFL_FadeGetUpdateFreq();
    GFL_FadeSetUpdateFreq(1);
    wk->touchMode = GCTX_HIDIsUsingTouch();
    wk->choice = POKEMON_SELECT_CHOICE_NONE;
    wk->ball = POKEMON_SELECT_CHOICE_NONE;
    wk->pokemonArrived = FALSE;
    wk->step = 0;
    return TRUE;
}

static BOOL PokemonSelectProc_Exit(GameProc *proc, u32 *state, void *param, void *work) {
    PselWork *wk = work;

    GFL_FadeSet(FADE_ENGINE_A_WHITE | FADE_ENGINE_B_WHITE, 16, 16, 0);
    GCTX_HIDSetUsingTouch(wk->touchMode);
    GFL_FadeSetUpdateFreq(wk->fadeFreq);
    switch (wk->choice) {
    case POKEMON_SELECT_CHOICE_SNIVY:
        *wk->param->result = 0;
        break;
    case POKEMON_SELECT_CHOICE_TEPIG:
        *wk->param->result = 1;
        break;
    case POKEMON_SELECT_CHOICE_OSHAWOTT:
        *wk->param->result = 2;
        break;
    default:
        *wk->param->result = 0;
        break;
    }
    wk->param->choice = wk->choice;
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_POKEMON_SELECT);
    return TRUE;
}

static BOOL PokemonSelectProc_Main(GameProc *proc, u32 *state, void *param, void *work) {
    PselWork *wk = work;
    s32 *seq = (s32 *)state;
    s32 prev = *seq;

    *seq = sPokemonSelectSequenceFuncs[prev](wk, &wk->step);
    if (*seq != POKEMON_SELECT_SEQUENCE_END) {
        if (*seq != prev) {
            wk->step = 0;
        }
    } else {
        return TRUE;
    }
    if (*seq >= POKEMON_SELECT_SEQUENCE_LOAD && *seq <= POKEMON_SELECT_SEQUENCE_UNLOAD) {
        PrintQueue_Main(wk->printQueue);
        PokemonSelectText_Update(wk);
        PokemonSelectGraphic_Update(wk->graphic);
        PokemonSelectGraphic_Begin3D(wk->graphic);
        PokemonSelect3D_Draw(wk);
        PokemonSelectGraphic_End3D(wk->graphic);
    }
    return FALSE;
}

static void PokemonSelect_VBlank(TCB *tcb, void *data) {
    PselWork *wk = data;

    if (wk->bgRequest & POKEMON_SELECT_BG_REQUEST_MAIN_ON) {
        GFL_BGSystemSetBGEnabled(2, TRUE);
        GFL_BGSystemSetBGEnabled(1, TRUE);
    }
    if (wk->bgRequest & POKEMON_SELECT_BG_REQUEST_MAIN_OFF) {
        GFL_BGSystemSetBGEnabled(2, FALSE);
        GFL_BGSystemSetBGEnabled(1, FALSE);
    }
    if (wk->bgRequest & POKEMON_SELECT_BG_REQUEST_SUB_ON) {
        GFL_BGSystemSetBGEnabled(7, TRUE);
        GFL_BGSystemSetBGEnabled(6, TRUE);
        GFL_BGSystemSetBGEnabled(5, TRUE);
    }
    if (wk->bgRequest & POKEMON_SELECT_BG_REQUEST_SUB_OFF) {
        GFL_BGSystemSetBGEnabled(7, FALSE);
        GFL_BGSystemSetBGEnabled(6, FALSE);
        GFL_BGSystemSetBGEnabled(5, FALSE);
    }
    if (wk->bgRequest & POKEMON_SELECT_BG_REQUEST_MESSAGE_ON) {
        GFL_BGSystemSetBGEnabled(2, TRUE);
    }
    if (wk->bgRequest & POKEMON_SELECT_BG_REQUEST_MESSAGE_OFF) {
        GFL_BGSystemSetBGEnabled(2, FALSE);
    }
    wk->bgRequest = 0;
}

static void PokemonSelect3D_Draw(PselWork *wk) {
    u16 i;

    for (i = 0; i < wk->objCount; i++) {
        PokemonSelectObj *obj = &wk->objs[i];

        if (obj->draw) {
            GFL_G3DSystemDrawObj(GFL_G3DManagerGetActor(wk->g3dManager, obj->actor), &obj->status);
        }
    }
}

static void PokemonSelect3D_Init(PselWork *wk) {
    wk->g3dManager = GFL_G3DManagerCreate(NELEMS(sPokemonSelectSceneResources), POKEMON_SELECT_OBJ_COUNT, wk->heapId);
    wk->objCount = 0;
}

static void PokemonSelect3D_Free(PselWork *wk) {
    GFL_G3DManagerFree(wk->g3dManager);
}

static void PokemonSelect3D_Load(PselWork *wk) {
    u16 first;
    u16 idx;
    u16 i;
    G3DActor *actor;
    u16 count;
    G3DCamera *camera;

    wk->scene = GFL_G3DManagerNewScene(wk->g3dManager, &sPokemonSelectScene);
    wk->objCount = POKEMON_SELECT_OBJ_COUNT;
    wk->objs = PokemonSelectObj_AllocAll(wk->heapId, wk->objCount);
    idx = 0;
    first = GFL_G3DManagerGetSceneFirstActorIdx(wk->g3dManager, wk->scene);
    for (i = 0; i < POKEMON_SELECT_OBJ_COUNT; i++) {
        PokemonSelectObj *obj;

        wk->objIdx[i] = idx;
        obj = &wk->objs[idx];
        obj->actor = first + i;
        obj->draw = TRUE;
        // The balls are hidden until the box opens. The casts give the original's signed compares
        if ((s32)i >= POKEMON_SELECT_OBJ_BALL_1 && (s32)i <= POKEMON_SELECT_OBJ_BALL_3) {
            obj->status.translation = sPokemonSelectBallPositions[i - POKEMON_SELECT_OBJ_BALL_1];
            obj->draw = FALSE;
        }
        idx++;
    }
    actor = GFL_G3DManagerGetActor(wk->g3dManager, wk->objs[wk->objIdx[POKEMON_SELECT_OBJ_BOX]].actor);
    count = GFL_G3DActorGetAnimCount(actor);
    for (i = 0; i < count; i++) {
        GFL_G3DActorBindAnim(actor, i);
    }
    wk->cameraCurve = GFL_G3DCurveLoadFileStream(wk->heapId, ARCID_PSEL, POKEMON_SELECT_ARC_CAMERA_CURVE, 10);
    GFL_G3DCurveApplyCamera(PokemonSelectGraphic_GetCamera(wk->graphic), wk->cameraCurve);
    // The cosine and sine of 4 degrees, half the field of view
    camera = PokemonSelectGraphic_GetCamera(wk->graphic);
    GFL_G3DCameraPerspectiveSetFOVCos(camera, FX_SinIdx(DEG_TO_IDX(86)));
    GFL_G3DCameraPerspectiveSetFOVSin(camera, FX_CosIdx(DEG_TO_IDX(86)));
    wk->introFrame = 0;
}

static void PokemonSelect3D_Unload(PselWork *wk) {
    GFL_G3DManagerDeleteScene(wk->g3dManager, wk->scene);
    PokemonSelectObj_FreeAll(wk->objs);
    wk->objCount = 0;
    GFL_G3DCurveFree(wk->cameraCurve);
}

// Plays the box's animations and moves the camera along its curve
static void PokemonSelect3D_UpdateIntro(PselWork *wk) {
    G3DActor *actor = GFL_G3DManagerGetActor(wk->g3dManager, wk->objs[wk->objIdx[POKEMON_SELECT_OBJ_BOX]].actor);
    u16 count = GFL_G3DActorGetAnimCount(actor);
    u16 i;
    // The ROM keeps this constant in .rodata though the code has its value, as a function's static does; which function
    // had it is a guess
    static const fx32 speed = POKEMON_SELECT_ANIM_SPEED;

    for (i = 0; i < count; i++) {
        GFL_G3DActorStepAnimFrameLoop(actor, i, speed);
    }
    GFL_G3DCurveFrameStepLoop(wk->cameraCurve, speed);
    GFL_G3DCurveApplyCamera(PokemonSelectGraphic_GetCamera(wk->graphic), wk->cameraCurve);
    wk->introFrame++;
}

// Puts the camera at the start of its zoom on a ball, or at its end to play it backwards
static void PokemonSelectCamera_StartZoom(PselWork *wk, s32 ball, BOOL reverse) {
    u16 frame = sPokemonSelectCameraFrames[ball].zoom[reverse ? 1 : 0];

    PokemonSelectCurve_SetFrame(wk->cameraCurve, FX32_CONST(frame));
    GFL_G3DCurveApplyCamera(PokemonSelectGraphic_GetCamera(wk->graphic), wk->cameraCurve);
    wk->cameraBall = ball;
    wk->cameraReverse = reverse;
    wk->cameraFrame = frame;
}

static BOOL PokemonSelectCamera_IsZoomDone(PselWork *wk) {
    u8 end = 0;

    if (!wk->cameraReverse) {
        end = 1;
    }
    if (wk->cameraFrame == sPokemonSelectCameraFrames[wk->cameraBall].zoom[end]) {
        return TRUE;
    }
    return FALSE;
}

static void PokemonSelectCamera_UpdateZoom(PselWork *wk) {
    u8 endIdx = 0;
    u16 end;

    if (!wk->cameraReverse) {
        endIdx = 1;
    }
    end = sPokemonSelectCameraFrames[wk->cameraBall].zoom[endIdx];
    if (wk->cameraFrame != end) {
        GFL_G3DCurveFrameStepLoop(wk->cameraCurve,
                                  wk->cameraReverse ? -POKEMON_SELECT_ANIM_SPEED : POKEMON_SELECT_ANIM_SPEED);
        GFL_G3DCurveApplyCamera(PokemonSelectGraphic_GetCamera(wk->graphic), wk->cameraCurve);
        if (wk->cameraReverse) {
            wk->cameraFrame--;
        } else {
            wk->cameraFrame++;
        }
        // Back at the view of the three balls, the end of the intro
        if (wk->cameraFrame == end && wk->cameraReverse) {
            PokemonSelectCurve_SetFrame(wk->cameraCurve, POKEMON_SELECT_INTRO_FRAMES * FX32_ONE);
            GFL_G3DCurveApplyCamera(PokemonSelectGraphic_GetCamera(wk->graphic), wk->cameraCurve);
        }
    }
}

static void PokemonSelectCamera_StartDecide(PselWork *wk, s32 ball) {
    u16 frame = sPokemonSelectCameraFrames[ball].decideStart;

    PokemonSelectCurve_SetFrame(wk->cameraCurve, FX32_CONST(frame));
    GFL_G3DCurveApplyCamera(PokemonSelectGraphic_GetCamera(wk->graphic), wk->cameraCurve);
    wk->cameraBall = ball;
    wk->cameraReverse = FALSE;
    wk->cameraFrame = frame;
}

static void PokemonSelectCamera_UpdateDecide(PselWork *wk) {
    if (wk->cameraFrame != sPokemonSelectCameraFrames[wk->cameraBall].decideEnd) {
        GFL_G3DCurveFrameStepLoop(wk->cameraCurve, POKEMON_SELECT_ANIM_SPEED);
        GFL_G3DCurveApplyCamera(PokemonSelectGraphic_GetCamera(wk->graphic), wk->cameraCurve);
        wk->cameraFrame++;
    }
}

// Stops the animations of the ball that was picked and starts those of the new one
static void PokemonSelectBall_Select(PselWork *wk, int ball) {
    if (wk->ball != POKEMON_SELECT_CHOICE_NONE && wk->ball != ball) {
        G3DActor *actor = GFL_G3DManagerGetActor(wk->g3dManager, wk->objs[wk->objIdx[wk->ball + 1]].actor);
        u16 count = GFL_G3DActorGetAnimCount(actor);
        u16 i;

        for (i = 0; i < count; i++) {
            GFL_G3DActorUnbindAnim(actor, i);
        }
    }
    if (ball != POKEMON_SELECT_CHOICE_NONE && wk->ball != ball) {
        G3DActor *actor = GFL_G3DManagerGetActor(wk->g3dManager, wk->objs[wk->objIdx[ball + 1]].actor);
        u16 count = GFL_G3DActorGetAnimCount(actor);
        u16 i;
        fx32 frame = 0;

        for (i = 0; i < count; i++) {
            GFL_G3DActorBindAnim(actor, i);
            GFL_G3DActorSetAnimFrame(actor, i, &frame);
        }
        CellActor_SetAnimFrame(wk->cursor, 0);
    }
    wk->ball = ball;
}

static void PokemonSelectBall_Update(PselWork *wk) {
    if (wk->ball != POKEMON_SELECT_CHOICE_NONE) {
        G3DActor *actor = GFL_G3DManagerGetActor(wk->g3dManager, wk->objs[wk->objIdx[wk->ball + 1]].actor);
        u16 count = GFL_G3DActorGetAnimCount(actor);
        u16 i;

        for (i = 0; i < count; i++) {
            GFL_G3DActorStepAnimFrameLoop(actor, i, POKEMON_SELECT_ANIM_SPEED);
        }
    }
}

static void PokemonSelectPokemon_Load(PselWork *wk) {
    ArcTool *pokemonArc;
    ArcTool *arc;
    u8 i;

    pokemonArc = MakePokemonGraphicArcHandle(wk->heapId);
    for (i = 0; i < POKEMON_SELECT_POKEMON_COUNT; i++) {
        u32 species = sPokemonSelectSpecies[i];

        wk->poke[i].res[0].chars =
            PokemonGraphic_LoadCellActorChars(pokemonArc, species, 0, 0, FALSE, 0, FALSE, 0, 1, wk->heapId);
        wk->poke[i].res[0].pltt = PokemonGraphic_LoadCellActorPalette(
            pokemonArc, species, 0, 0, FALSE, 0, FALSE, 1, sPokemonSelectPokemonPaletteSlots[i] * 32, wk->heapId);
        wk->poke[i].res[0].cellAnim =
            PokemonGraphic_LoadCellActorCellAnims(species, 0, 0, FALSE, 0, FALSE, 0, 1, wk->heapId);
    }
    GFL_ArcToolFree(pokemonArc);

    for (i = 0; i < POKEMON_SELECT_POKEMON_COUNT; i++) {
        CellActorSetup setup;

        MI_CpuFill8(&setup, 0, sizeof(setup));
        setup.x = sPokemonSelectPokemonMoves[i].pos[0][0];
        setup.y = sPokemonSelectPokemonMoves[i].pos[0][1];
        setup.sequence = 0;
        setup.priority = 2;
        setup.bgPriority = 3;
        wk->poke[i].cellActor[0] =
            CellActor_Create(PokemonSelectGraphic_GetCellActorUnit(wk->graphic), wk->poke[i].res[0].chars,
                             wk->poke[i].res[0].pltt, wk->poke[i].res[0].cellAnim, &setup, 1, wk->heapId);
        CellActor_SetVisible(wk->poke[i].cellActor[0], FALSE);
    }

    arc = GFL_ArcSystemCreateFileHandle(ARCID_PSEL, wk->heapId);
    for (i = 0; i < POKEMON_SELECT_POKEMON_COUNT; i++) {
        wk->poke[i].res[1].chars =
            CellActorSystem_LoadChars(arc, sPokemonSelectPokemonFiles[i].chars, FALSE, 1, wk->heapId);
        wk->poke[i].res[1].cellAnim = CellActorSystem_LoadCellAnims(arc, sPokemonSelectPokemonFiles[i].cell,
                                                                    sPokemonSelectPokemonFiles[i].anim, wk->heapId);
    }
    GFL_ArcToolFree(arc);

    for (i = 0; i < POKEMON_SELECT_POKEMON_COUNT; i++) {
        CellActorSetupEx setup;

        MI_CpuFill8(&setup, 0, sizeof(setup));
        setup.base.x = sPokemonSelectPokemonMoves[i].pos[0][0];
        setup.base.y = sPokemonSelectPokemonMoves[i].pos[0][1];
        setup.base.sequence = 0;
        setup.base.priority = 2;
        setup.base.bgPriority = 3;
        setup.affineCenter.x = 0;
        setup.affineCenter.y = 0;
        setup.scaleX = FX32_CONST(sPokemonSelectPokemonMoves[i].scale[0] / 16.0f);
        setup.scaleY = FX32_CONST(sPokemonSelectPokemonMoves[i].scale[0] / 16.0f);
        setup.rotation = 0;
        setup.affineMode = 1;
        wk->poke[i].cellActor[1] =
            CellActor_CreateEx(PokemonSelectGraphic_GetCellActorUnit(wk->graphic), wk->poke[i].res[1].chars,
                               wk->poke[i].res[0].pltt, wk->poke[i].res[1].cellAnim, &setup, 1, wk->heapId);
        CellActor_SetVisible(wk->poke[i].cellActor[1], FALSE);
    }

    for (i = 0; i < POKEMON_SELECT_POKEMON_COUNT; i++) {
        wk->poke[i].frame = 0;
        wk->poke[i].state = POKEMON_SELECT_POKEMON_BACK;
        wk->poke[i].request = POKEMON_SELECT_POKEMON_REQUEST_NONE;
        wk->poke[i].unmoved = FALSE;
    }
    wk->fadeCount = 0;
    wk->fadeState = POKEMON_SELECT_POKEMON_FADE_NONE;
}

static void PokemonSelectPokemon_Unload(PselWork *wk) {
    u8 i;
    u8 j;

    for (i = 0; i < POKEMON_SELECT_POKEMON_COUNT; i++) {
        for (j = 0; j < 2; j++) {
            CellActor_Delete(wk->poke[i].cellActor[j]);
            CellActorSystem_FreeCellAnims(wk->poke[i].res[j].cellAnim);
            CellActorSystem_FreeChars(wk->poke[i].res[j].chars);
            // The scaled picture uses the still one's palette
            if (j != 1) {
                CellActorSystem_FreePltt(wk->poke[i].res[j].pltt);
            }
        }
    }
}

// A frame of a jump from one place and scale to another, along a parabola. Returns the y without the jump's height,
// by which the pictures are sorted
static s16 PokemonSelectPokemon_CalculationJump(CellActorPosition *pos, CellActorScale *scale, u8 x0, u8 y0, u8 x1,
                                                u8 y1, u8 scale0, u8 scale1, u32 duration, u8 height, u32 frame) {
    f32 x = (f32)x0 + (f32)frame * ((f32)x1 - (f32)x0) / (f32)duration;
    f32 y = (f32)y0 + (f32)frame * ((f32)y1 - (f32)y0) / (f32)duration;
    f32 jump = (f32)height + -(f32)height * ((f32)frame - (f32)duration / 2.0f) * ((f32)frame - (f32)duration / 2.0f) *
                                 4.0f / (f32)duration / (f32)duration;
    f32 size = (f32)scale0 + (f32)frame * ((f32)scale1 - (f32)scale0) / (f32)duration;
    s16 posX = x;
    s16 posY = y - jump;
    fx32 fxSize = FX32_CONST(size / 16.0f);

    pos->x = posX;
    pos->y = posY;
    scale->x = scale->y = fxSize;
    return (s32)y;
}

static void PokemonSelectPokemon_Update(PselWork *wk) {
    BOOL jumped[POKEMON_SELECT_POKEMON_COUNT] = { FALSE, FALSE, FALSE };
    s16 baseY[POKEMON_SELECT_POKEMON_COUNT];
    u8 i;
    u8 j;

    for (i = 0; i < POKEMON_SELECT_POKEMON_COUNT; i++) {
        PokemonSelectPokemon *poke = &wk->poke[i];
        const PokemonSelectPokemonMove *move = &sPokemonSelectPokemonMoves[i];
        s32 dir = 0;

        if (poke->request != POKEMON_SELECT_POKEMON_REQUEST_NONE) {
            switch (poke->request) {
            case POKEMON_SELECT_POKEMON_REQUEST_NONE:
                break;
            case POKEMON_SELECT_POKEMON_REQUEST_FRONT:
                dir = 1;
                break;
            case POKEMON_SELECT_POKEMON_REQUEST_BACK:
                dir = -1;
                break;
            }
            if (dir < 0) {
                poke->frame = 0;
                poke->state = POKEMON_SELECT_POKEMON_JUMP_1;
            }
            switch (poke->state) {
            case POKEMON_SELECT_POKEMON_BACK:
                if (dir > 0) {
                    CellActor_SetVisible(poke->cellActor[0], FALSE);
                    CellActor_SetVisible(poke->cellActor[1], TRUE);
                    poke->frame = 0;
                    poke->state = POKEMON_SELECT_POKEMON_JUMP_1;
                    poke->unmoved = FALSE;
                } else {
                    if (poke->request == POKEMON_SELECT_POKEMON_REQUEST_BACK) {
                        poke->request = POKEMON_SELECT_POKEMON_REQUEST_NONE;
                    }
                    break;
                }
                // fallthrough
            case POKEMON_SELECT_POKEMON_JUMP_1:
                if (poke->frame == 0) {
                    CellActorPosition pos;
                    CellActorScale scale;

                    pos.x = move->pos[0][0];
                    pos.y = move->pos[0][1];
                    scale.x = scale.y = FX32_CONST(move->scale[0] / 16.0f);
                    CellActor_SetSurfacePosition(poke->cellActor[1], &pos, 1);
                    CellActor_SetScale(poke->cellActor[1], &scale);
                } else {
                    CellActorPosition pos;
                    CellActorScale scale;

                    baseY[i] = PokemonSelectPokemon_CalculationJump(
                        &pos, &scale, move->pos[0][0], move->pos[0][1], move->pos[1][0], move->pos[1][1],
                        move->scale[0], move->scale[1], move->duration[0], move->height[0], poke->frame);
                    jumped[i] = TRUE;
                    CellActor_SetSurfacePosition(poke->cellActor[1], &pos, 1);
                    CellActor_SetScale(poke->cellActor[1], &scale);
                }
                if (poke->frame == 0 && dir < 0) {
                    CellActor_SetVisible(poke->cellActor[0], TRUE);
                    CellActor_SetVisible(poke->cellActor[1], FALSE);
                    poke->frame = 0;
                    poke->state = POKEMON_SELECT_POKEMON_BACK;
                    poke->unmoved = FALSE;
                } else {
                    poke->frame = poke->frame + dir;
                    poke->unmoved = FALSE;
                    if (poke->frame == move->duration[0]) {
                        poke->frame = 0;
                        poke->state = POKEMON_SELECT_POKEMON_MIDDLE;
                    }
                }
                break;
            case POKEMON_SELECT_POKEMON_MIDDLE: {
                CellActorPosition pos;
                CellActorScale scale;

                pos.x = move->pos[1][0];
                pos.y = move->pos[1][1];
                scale.x = scale.y = FX32_CONST(move->scale[1] / 16.0f);
                CellActor_SetSurfacePosition(poke->cellActor[1], &pos, 1);
                CellActor_SetScale(poke->cellActor[1], &scale);
                if (poke->frame == 0 && dir < 0) {
                    poke->frame = move->duration[0] - 1;
                    poke->state = POKEMON_SELECT_POKEMON_JUMP_1;
                    poke->unmoved = FALSE;
                } else {
                    poke->frame = poke->frame + dir;
                    poke->unmoved = FALSE;
                    if (poke->frame == move->wait) {
                        poke->frame = 0;
                        poke->state = POKEMON_SELECT_POKEMON_JUMP_2;
                    }
                }
                break;
            }
            case POKEMON_SELECT_POKEMON_JUMP_2:
                if (poke->frame == 0) {
                    CellActorPosition pos;
                    CellActorScale scale;

                    pos.x = move->pos[1][0];
                    pos.y = move->pos[1][1];
                    scale.x = scale.y = FX32_CONST(move->scale[1] / 16.0f);
                    CellActor_SetSurfacePosition(poke->cellActor[1], &pos, 1);
                    CellActor_SetScale(poke->cellActor[1], &scale);
                } else {
                    CellActorPosition pos;
                    CellActorScale scale;

                    baseY[i] = PokemonSelectPokemon_CalculationJump(
                        &pos, &scale, move->pos[1][0], move->pos[1][1], move->pos[2][0], move->pos[2][1],
                        move->scale[1], move->scale[2], move->duration[1], move->height[1], poke->frame);
                    jumped[i] = TRUE;
                    CellActor_SetSurfacePosition(poke->cellActor[1], &pos, 1);
                    CellActor_SetScale(poke->cellActor[1], &scale);
                }
                if (poke->frame == 0 && dir < 0) {
                    poke->frame = move->wait - 1;
                    poke->state = POKEMON_SELECT_POKEMON_MIDDLE;
                    poke->unmoved = FALSE;
                } else {
                    poke->frame = poke->frame + dir;
                    poke->unmoved = FALSE;
                    if (poke->frame == move->duration[1]) {
                        poke->frame = 0;
                        poke->state = POKEMON_SELECT_POKEMON_FRONT;
                    }
                }
                break;
            case POKEMON_SELECT_POKEMON_FRONT: {
                CellActorPosition pos;
                CellActorScale scale;

                pos.x = move->pos[2][0];
                pos.y = move->pos[2][1];
                scale.x = scale.y = FX32_CONST(move->scale[2] / 16.0f);
                CellActor_SetSurfacePosition(poke->cellActor[1], &pos, 1);
                CellActor_SetScale(poke->cellActor[1], &scale);
                if (dir < 0) {
                    CellActor_SetBgPriority(poke->cellActor[1], 3);
                    poke->frame = move->duration[1] - 1;
                    poke->state = POKEMON_SELECT_POKEMON_JUMP_2;
                    poke->unmoved = FALSE;
                } else if (poke->request == POKEMON_SELECT_POKEMON_REQUEST_FRONT) {
                    CellActor_SetBgPriority(poke->cellActor[1], 2);
                    poke->request = POKEMON_SELECT_POKEMON_REQUEST_NONE;
                    if (!poke->unmoved) {
                        wk->pokemonArrived = TRUE;
                    }
                }
                break;
            }
            }
        }
    }

    // The lower a picture is, the nearer it is drawn
    {
        u8 order[POKEMON_SELECT_POKEMON_COUNT] = { 0, 1, 2 };
        s16 y[POKEMON_SELECT_POKEMON_COUNT];
        CellActorPosition pos;

        for (i = 0; i < POKEMON_SELECT_POKEMON_COUNT; i++) {
            if (jumped[i]) {
                y[i] = baseY[i];
            } else {
                CellActor_GetSurfacePosition(wk->poke[i].cellActor[1], &pos, 1);
                y[i] = pos.y;
            }
        }
        for (i = 0; i < POKEMON_SELECT_POKEMON_COUNT; i++) {
            for (j = POKEMON_SELECT_POKEMON_COUNT - 1; j > i; j--) {
                if (y[order[j]] > y[order[j - 1]]) {
                    u8 tmp = order[j - 1];

                    order[j - 1] = order[j];
                    order[j] = tmp;
                }
            }
        }
        for (i = 0; i < POKEMON_SELECT_POKEMON_COUNT; i++) {
            u8 priority;

            if (order[0] == i) {
                priority = 0;
            } else if (order[1] == i) {
                priority = 1;
            } else {
                priority = 2;
            }
            CellActor_SetPriority(wk->poke[i].cellActor[1], priority);
        }
    }
}

// Brings a ball's Pokémon to the front and sends the others back
static void PokemonSelectPokemon_Select(PselWork *wk, s32 ball) {
    u8 i;

    for (i = 0; i < POKEMON_SELECT_POKEMON_COUNT; i++) {
        if (i == ball) {
            PokemonSelectPokemonPalette_Request(wk, i, POKEMON_SELECT_PALETTE_NORMAL);
        } else {
            PokemonSelectPokemonPalette_Request(wk, i, POKEMON_SELECT_PALETTE_DARK);
        }
        if (i == ball) {
            wk->poke[i].request = POKEMON_SELECT_POKEMON_REQUEST_FRONT;
            wk->poke[i].unmoved = TRUE;
        } else {
            wk->poke[i].request = POKEMON_SELECT_POKEMON_REQUEST_BACK;
            wk->poke[i].unmoved = TRUE;
        }
    }
}

static void PokemonSelectPokemon_StartFadeIn(PselWork *wk) {
    u8 i;

    for (i = 0; i < POKEMON_SELECT_POKEMON_COUNT; i++) {
        CellActor_SetObjMode(wk->poke[i].cellActor[0], GX_OAM_MODE_XLU);
    }
    wk->fadeCount = 0;
    wk->fadeState = POKEMON_SELECT_POKEMON_FADE_SHOW;
    G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, 0, 0x3f, wk->fadeCount, 16 - wk->fadeCount);
}

static BOOL PokemonSelectPokemon_IsFadeInDone(PselWork *wk) {
    if (wk->fadeState == POKEMON_SELECT_POKEMON_FADE_NONE) {
        return TRUE;
    }
    return FALSE;
}

static void PokemonSelectPokemon_UpdateFadeIn(PselWork *wk) {
    u8 i;

    switch (wk->fadeState) {
    case POKEMON_SELECT_POKEMON_FADE_SHOW:
        for (i = 0; i < POKEMON_SELECT_POKEMON_COUNT; i++) {
            CellActor_SetVisible(wk->poke[i].cellActor[0], TRUE);
        }
        wk->fadeState = POKEMON_SELECT_POKEMON_FADE_ALPHA;
        break;
    case POKEMON_SELECT_POKEMON_FADE_ALPHA:
        if (wk->fadeCount < 16) {
            wk->fadeCount++;
            if (wk->fadeCount == 16) {
                for (i = 0; i < POKEMON_SELECT_POKEMON_COUNT; i++) {
                    CellActor_SetObjMode(wk->poke[i].cellActor[0], GX_OAM_MODE_NORMAL);
                }
                wk->fadeState = POKEMON_SELECT_POKEMON_FADE_FINISH;
            }
            G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, 0, 0x3f, wk->fadeCount, 16 - wk->fadeCount);
        } else {
            wk->fadeState = POKEMON_SELECT_POKEMON_FADE_FINISH;
        }
        break;
    case POKEMON_SELECT_POKEMON_FADE_FINISH:
        G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_PLANEMASK_BG2, 0x3f, 8, 8);
        wk->fadeState = POKEMON_SELECT_POKEMON_FADE_NONE;
        break;
    }
}

static void PokemonSelectCursor_Load(PselWork *wk) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_PSEL, wk->heapId);
    CellActorSetup setup;

    wk->cursorPltt = CellActorSystem_LoadPlttRange(arc, POKEMON_SELECT_ARC_CURSOR_NCLR, 0, 0, 0, 1, wk->heapId);
    wk->cursorChars = CellActorSystem_LoadChars(arc, POKEMON_SELECT_ARC_CURSOR_NCGR, FALSE, 0, wk->heapId);
    wk->cursorCellAnim =
        CellActorSystem_LoadCellAnims(arc, POKEMON_SELECT_ARC_CURSOR_NCER, POKEMON_SELECT_ARC_CURSOR_NANR, wk->heapId);
    GFL_ArcToolFree(arc);
    MI_CpuFill8(&setup, 0, sizeof(setup));
    setup.x = 42;
    setup.y = 29;
    setup.sequence = 0;
    setup.priority = 0;
    setup.bgPriority = 2;
    wk->cursor = CellActor_Create(PokemonSelectGraphic_GetCellActorUnit(wk->graphic), wk->cursorChars, wk->cursorPltt,
                                  wk->cursorCellAnim, &setup, 0, wk->heapId);
    CellActor_SetAutoAnim(wk->cursor, TRUE);
    PokemonSelectCursor_Show(wk, FALSE);
}

static void PokemonSelectCursor_Unload(PselWork *wk) {
    CellActor_Delete(wk->cursor);
    CellActorSystem_FreeCellAnims(wk->cursorCellAnim);
    CellActorSystem_FreeChars(wk->cursorChars);
    CellActorSystem_FreePltt(wk->cursorPltt);
}

// Puts the cursor on the picked ball, or off the screen
static void PokemonSelectCursor_Show(PselWork *wk, BOOL show) {
    if (show) {
        PokemonSelectCursor_Move(wk);
    } else {
        CellActorPosition pos;

        pos.x = 400;
        pos.y = 300;
        CellActor_SetSurfacePosition(wk->cursor, &pos, 0);
    }
}

static void PokemonSelectCursor_Move(PselWork *wk) {
    CellActorPosition pos;

    pos.x = sPokemonSelectCursorPositions[wk->choice].x;
    pos.y = sPokemonSelectCursorPositions[wk->choice].y;
    CellActor_SetSurfacePosition(wk->cursor, &pos, 0);
}

// The palette and the two characters of the black bands on BG1 and on the sub screen's BG2
static void PokemonSelectBand_Init(PselWork *wk) {
    u16 *palette = GFL_HeapAllocate(wk->heapId, 0x20, TRUE, "psel.c", 2178);
    GFLBitmap *bitmap;

    palette[0] = GX_RGB(0, 0, 0);
    palette[1] = GX_RGB(0, 0, 0);
    palette[2] = GX_RGB(31, 31, 31);
    GFL_BGSystemUploadStdPalette(1, palette, 0x20, 13 * 0x20);
    GFL_BGSystemUploadStdPalette(6, palette, 0x20, 0);
    GFL_HeapFree(palette);

    bitmap = GFL_BitmapCreate(2, 1, 0x20, wk->heapId);
    GFL_BitmapFillArea(bitmap, 0, 0, 8, 8, 0);
    GFL_BitmapFillArea(bitmap, 8, 0, 8, 8, 1);
    GFL_BGSystemLoadChar(1, GFL_BitmapGetPixelData(bitmap), GFL_BitmapCalculationPixelDataSize(bitmap), 0);
    GFL_BGSystemLoadChar(6, GFL_BitmapGetPixelData(bitmap), GFL_BitmapCalculationPixelDataSize(bitmap), 0);
    GFL_BitmapFree(bitmap);
}

static void PokemonSelectBand_Free(PselWork *wk) {
}

// A black band over rows 17 to 22 of both screens, behind the text
static void PokemonSelectBand_LoadScreens(PselWork *wk) {
    {
        u16 *screen = GFL_HeapAllocate(wk->heapId, 32 * 24 * sizeof(u16), TRUE, "psel.c", 2217);
        u8 x;
        u8 y;
        u16 tile = 0;

        for (y = 0; y < 24; y++) {
            for (x = 0; x < 32; x++) {
                u16 character = (y >= 17 && y < 23) ? 1 : 0;

                screen[tile] = character | (13 << 12);
                tile++;
            }
        }
        GFL_BGSystemLoadScriptAreaAll(1, screen, 0, 0, 32, 24);
        GFL_BGSystemQueueScriptLoad(1);
        GFL_HeapFree(screen);
    }
    {
        u16 *screen = GFL_HeapAllocate(wk->heapId, 32 * 24 * sizeof(u16), TRUE, "psel.c", 2242);
        u8 x;
        u8 y;
        u16 tile = 0;

        for (y = 0; y < 24; y++) {
            for (x = 0; x < 32; x++) {
                u16 character = (y >= 17 && y < 23) ? 1 : 0;

                screen[tile] = character;
                tile++;
            }
        }
        GFL_BGSystemLoadScriptAreaAll(6, screen, 0, 0, 32, 24);
        GFL_BGSystemQueueScriptLoad(6);
        GFL_HeapFree(screen);
    }
}

static void PokemonSelectBand_ClearScreens(PselWork *wk) {
    GFL_BGSystemFillScriptAsync(1, 13 << 12);
    GFL_BGSystemFillScriptAsync(6, 0);
}

static void PokemonSelectSubBG_Load(PselWork *wk) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_PSEL, wk->heapId);

    GFL_G2DIOLoadArcNCLR(arc, POKEMON_SELECT_ARC_SUB_BG_NCLR, 4, 0x100, 0x100, 0x100, wk->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, POKEMON_SELECT_ARC_SUB_BG_NCGR, 4, 0, 0, FALSE, wk->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, POKEMON_SELECT_ARC_SUB_BG_BACK_NSCR, 4, 0, 0, FALSE, wk->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, POKEMON_SELECT_ARC_SUB_BG_FRONT_NSCR, 5, 0, 0, FALSE, wk->heapId);
    GFL_ArcToolFree(arc);
    GFL_BGSystemLoadScript(4);
    GFL_BGSystemLoadScript(5);
}

static void PokemonSelectSubBG_Unload(PselWork *wk) {
}

static void PokemonSelectText_Init(PselWork *wk) {
    u8 i;

    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 14 * 0x20, 0x20, wk->heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 4, 1 * 0x20, 0x20, wk->heapId);
    wk->msgData = GFL_MessageSystemLoadData(FALSE, ARCID_SCRIPT_MESSAGE, SCRIPT_TEXT_ASPERTIA_CITY, wk->heapId);
    wk->tcbMgr = GFL_TCBExManagerCreate(wk->heapId, wk->heapId, 1, 0);
    GFL_TextRndUpdateColorIndexLUT(15, 2, 0);
    for (i = 0; i < 3; i++) {
        wk->win[i] = BmpWindow_CreateDynamic(
            sPokemonSelectWindowSetups[i].bg, sPokemonSelectWindowSetups[i].x, sPokemonSelectWindowSetups[i].y,
            sPokemonSelectWindowSetups[i].width, sPokemonSelectWindowSetups[i].height,
            sPokemonSelectWindowSetups[i].palette, sPokemonSelectWindowSetups[i].fromEnd);
        GFL_BitmapFill(BmpWindow_GetBitmap(wk->win[i]), 0);
        BmpWindow_FlushChar(wk->win[i]);
        wk->windowDone[i] = TRUE;
    }
    wk->stream = NULL;
    wk->stringBuffer = NULL;
}

static void PokemonSelectText_Free(PselWork *wk) {
    u8 i;

    if (wk->stream != NULL) {
        PrintStream_Delete(wk->stream);
    }
    if (wk->stringBuffer != NULL) {
        GFL_StringBufFree(wk->stringBuffer);
    }
    for (i = 0; i < 3; i++) {
        BmpWindow_Free(wk->win[i]);
    }
    GFL_TCBExManagerFree(wk->tcbMgr);
    GFL_MessageDataFree(wk->msgData);
}

static void PokemonSelectText_Update(PselWork *wk) {
    GFL_TCBExManagerUpdate(wk->tcbMgr);
    PokemonSelectText_Flush(wk);
}

// Shows the windows whose text the print queue has finished. Returns whether none is left
static BOOL PokemonSelectText_Flush(PselWork *wk) {
    BOOL done = TRUE;
    u8 i;

    for (i = 0; i < 3; i++) {
        if (!wk->windowDone[i]) {
            if (PrintQueue_IsBitmapPending(wk->printQueue, BmpWindow_GetBitmap(wk->win[i]))) {
                done = FALSE;
            } else {
                BmpWindow_Transfer(wk->win[i]);
                wk->windowDone[i] = TRUE;
            }
        }
    }
    return done;
}

// Starts a message in the message window, centered
static void PokemonSelectText_StartStream(PselWork *wk, u32 messageId) {
    BmpWin *win = wk->win[1];
    s16 x = 0;
    s16 y = 0;
    u16 width;
    u16 height;
    u16 windowWidth;
    u16 windowHeight;

    GFL_BitmapFill(BmpWindow_GetBitmap(win), 0);
    if (wk->stream != NULL) {
        PrintStream_Delete(wk->stream);
    }
    if (wk->stringBuffer != NULL) {
        GFL_StringBufFree(wk->stringBuffer);
    }
    wk->stringBuffer = GFL_MessageDataLoadStringBufferNew(wk->msgData, messageId);
    width = GFL_FontGetBlockWidth(wk->stringBuffer, wk->font, 0);
    height = GFL_FontGetBlockHeight(wk->stringBuffer, wk->font);
    windowWidth = GFL_BitmapGetWidth(BmpWindow_GetBitmap(win));
    windowHeight = GFL_BitmapGetHeight(BmpWindow_GetBitmap(win));
    if (windowWidth > width) {
        x = (windowWidth - width) / 2;
    }
    if (windowHeight > height) {
        y = (windowHeight - height) / 2;
    }
    wk->stream = PrintStream_Create(win, x, y, wk->stringBuffer, wk->font, TextSpeed_GetCurrentWait(), wk->tcbMgr, 2,
                                    wk->heapId, 0);
    BmpWindow_Transfer(win);
}

// Steps the message, which A, B or a touch speeds up and continues. Returns whether it has ended
static BOOL PokemonSelectText_UpdateStream(PselWork *wk) {
    BOOL done = FALSE;

    switch (PrintStream_GetState(wk->stream)) {
    case PRINT_STREAM_RUNNING:
        if ((GCTX_HIDGetHeldKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchHeld()) {
            PrintStream_SkipWait(wk->stream, 0);
            if (GCTX_HIDGetHeldKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
                wk->touchMode = FALSE;
            } else {
                wk->touchMode = TRUE;
            }
        }
        break;
    case PRINT_STREAM_PAUSED:
        if ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed()) {
            PrintStream_Continue(wk->stream);
            if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
                wk->touchMode = FALSE;
            } else {
                wk->touchMode = TRUE;
            }
        }
        break;
    case PRINT_STREAM_DONE:
        done = TRUE;
        break;
    }
    return done;
}

static void PokemonSelectText_ClearStream(PselWork *wk) {
    GFL_BitmapFill(BmpWindow_GetBitmap(wk->win[1]), 0);
    BmpWindow_Transfer(wk->win[1]);
    if (wk->stream != NULL) {
        PrintStream_Delete(wk->stream);
    }
    wk->stream = NULL;
    if (wk->stringBuffer != NULL) {
        GFL_StringBufFree(wk->stringBuffer);
    }
    wk->stringBuffer = NULL;
}

// Prints the type and name of a ball's Pokémon on the sub screen
static void PokemonSelectText_PrintType(PselWork *wk, s32 ball) {
    BmpWin *win = wk->win[2];
    BOOL *done = &wk->windowDone[2];
    u16 y = 0;
    WordSet *wordSet;
    StrBuf *src;
    StrBuf *str;
    u16 height;
    u16 windowHeight;

    wordSet = GFL_WordSetSystemCreateDefault(wk->heapId);
    src = GFL_MessageDataLoadStringBufferNew(wk->msgData, sPokemonSelectTypeMessages[ball]);
    str = GFL_StringBufCreate(64, wk->heapId);
    WordSet_LoadSpeciesName(wordSet, 1, sPokemonSelectSpecies[ball]);
    GFL_WordSetFormatStringBuffer(wordSet, str, src);
    GFL_StringBufFree(src);
    GFL_WordSetSystemFree(wordSet);
    GFL_BitmapFill(BmpWindow_GetBitmap(win), 0);
    // The widths are read and not used: the text is centered vertically only
    GFL_FontGetBlockWidth(str, wk->font, 0);
    height = GFL_FontGetBlockHeight(str, wk->font);
    GFL_BitmapGetWidth(BmpWindow_GetBitmap(win));
    windowHeight = GFL_BitmapGetHeight(BmpWindow_GetBitmap(win));
    if (windowHeight > height) {
        y = (windowHeight - height) / 2;
    }
    PrintQueue_PrintColor(wk->printQueue, BmpWindow_GetBitmap(win), 0, y, str, wk->font, PRINT_COLOR(15, 2, 0));
    GFL_StringBufFree(str);
    *done = FALSE;
    PokemonSelectText_Flush(wk);
}

static void PokemonSelectText_ClearType(PselWork *wk) {
    GFL_BitmapFill(BmpWindow_GetBitmap(wk->win[2]), 0);
    BmpWindow_Transfer(wk->win[2]);
}

static void PokemonSelectMenu_InitResource(PselWork *wk) {
    wk->menuResource = AppTaskMenuResource_Create(2, 11, wk->font, wk->printQueue, wk->heapId);
}

static void PokemonSelectMenu_FreeResource(PselWork *wk) {
    AppTaskMenuResource_Free(wk->menuResource);
}

// The button that confirms a ball picked by touch
static void PokemonSelectButton_Create(PselWork *wk) {
    AppTaskMenuItem item;

    item.str = GFL_MessageDataLoadStringBufferNew(wk->msgData, AspertiaCity_Text_PickOne);
    item.color = PRINT_COLOR(14, 15, 3);
    item.type = 0;
    wk->button = AppTaskMenuWindow_Create(wk->menuResource, &item, 9, 21, 14, wk->heapId);
    GFL_StringBufFree(item.str);
}

static void PokemonSelectButton_Free(PselWork *wk) {
    AppTaskMenuWindow_Free(wk->button);
}

static void PokemonSelectButton_Update(PselWork *wk) {
    AppTaskMenuWindow_Update(wk->button);
}

static void PokemonSelectButton_Decide(PselWork *wk) {
    AppTaskMenuWindow_SetActive(wk->button, TRUE);
    AppTaskMenuWindow_SetFlashing(wk->button, TRUE);
}

static BOOL PokemonSelectButton_IsFlashFinished(PselWork *wk) {
    return AppTaskMenuWindow_IsFlashFinished(wk->button);
}

static void PokemonSelectYesNo_Create(PselWork *wk) {
    AppTaskMenuInit init;
    AppTaskMenuItem items[2];
    u32 i;

    for (i = 0; i < NELEMS(items); i++) {
        items[i].str = GFL_MessageDataLoadStringBufferNew(wk->msgData, AspertiaCity_Text_Yes + i);
        items[i].color = PRINT_COLOR(14, 15, 3);
        u32 type = 0;

        if (i != 0) {
            type = APP_TASKMENU_ITEM_RETURN;
        }
        items[i].type = type;
    }
    init.heapId = wk->heapId;
    init.itemCount = NELEMS(items);
    init.items = items;
    init.positionType = APP_TASKMENU_POSITION_BOTTOM_RIGHT;
    init.x = 32;
    init.y = 17;
    init.width = 9;
    init.height = 3;
    wk->yesNumber = AppTaskMenu_Create(&init, wk->menuResource);
    for (i = 0; i < NELEMS(items); i++) {
        GFL_StringBufFree(items[i].str);
    }
}

static void PokemonSelectYesNo_Free(PselWork *wk) {
    AppTaskMenu_Free(wk->yesNumber);
}

static void PokemonSelectYesNo_Update(PselWork *wk) {
    AppTaskMenu_Update(wk->yesNumber);
}

static BOOL PokemonSelectYesNo_IsFlashFinished(PselWork *wk) {
    return AppTaskMenu_IsFlashFinished(wk->yesNumber);
}

static BOOL PokemonSelectYesNo_IsYes(PselWork *wk) {
    if (AppTaskMenu_GetCursorPosition(wk->yesNumber) == 0) {
        return TRUE;
    }
    return FALSE;
}

static void PokemonSelect_SplitColor(u16 color, u16 *r, u16 *g, u16 *b) {
    *r = color & 0x1f;
    *g = (color & 0x3e0) >> 5;
    *b = (color & 0x7c00) >> 10;
}

// A color `step` 16ths of the way from one to another
#define POKEMON_SELECT_BLEND(from, to, step) (((from) * (16 - (step)) + (to) * (step)) / 16)

static void PokemonSelectPokemonPalette_Load(PselWork *wk) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_PSEL, wk->heapId);
    u8 i;

    for (i = 0; i < POKEMON_SELECT_POKEMON_COUNT; i++) {
        NNSG2dPaletteData *palette;
        void *normal;
        void *dark;

        normal = GFL_G2DIOReadNCLRArc(arc, sPokemonSelectPokemonFiles[i].pltt, &palette, wk->heapId);
        MI_CpuCopy8(palette->pRawData, wk->poke[i].paletteNormal, sizeof(wk->poke[i].paletteNormal));
        GFL_HeapFree(normal);
        dark = GFL_G2DIOReadNCLRArc(arc, sPokemonSelectPokemonFiles[i].plttDark, &palette, wk->heapId);
        MI_CpuCopy8(palette->pRawData, wk->poke[i].paletteDark, sizeof(wk->poke[i].paletteDark));
        GFL_HeapFree(dark);
    }
    GFL_ArcToolFree(arc);

    for (i = 0; i < POKEMON_SELECT_POKEMON_COUNT; i++) {
        wk->poke[i].paletteState = POKEMON_SELECT_PALETTE_DARK;
        wk->poke[i].paletteStep = 16;
    }
    for (i = 0; i < POKEMON_SELECT_POKEMON_COUNT; i++) {
        MI_CpuCopy8(wk->poke[i].paletteDark, wk->poke[i].paletteNow, sizeof(wk->poke[i].paletteNow));
        NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_OBJ_PLTT_SUB, sPokemonSelectPokemonPaletteSlots[i] * 0x20,
                                           wk->poke[i].paletteNow, sizeof(wk->poke[i].paletteNow));
    }
}

static void PokemonSelectPokemonPalette_Free(PselWork *wk) {
}

static void PokemonSelectPokemonPalette_Update(PselWork *wk) {
    u8 i;
    u8 j;

    for (i = 0; i < POKEMON_SELECT_POKEMON_COUNT; i++) {
        BOOL changed = FALSE;

        switch (wk->poke[i].paletteState) {
        case POKEMON_SELECT_PALETTE_TO_DARK:
            if (wk->poke[i].paletteStep == 16) {
                wk->poke[i].paletteState = POKEMON_SELECT_PALETTE_DARK;
            } else {
                // The step is overwritten, so the palette darkens at once
                wk->poke[i].paletteStep++;
                wk->poke[i].paletteStep = 16;
                changed = TRUE;
            }
            break;
        case POKEMON_SELECT_PALETTE_TO_NORMAL:
            if (wk->poke[i].paletteStep == 0) {
                wk->poke[i].paletteState = POKEMON_SELECT_PALETTE_NORMAL;
            } else {
                wk->poke[i].paletteStep--;
                changed = TRUE;
            }
            break;
        }
        if (changed) {
            if (wk->poke[i].paletteState == POKEMON_SELECT_PALETTE_TO_DARK ||
                wk->poke[i].paletteState == POKEMON_SELECT_PALETTE_TO_NORMAL) {
                for (j = 0; j < 16; j++) {
                    u16 step = wk->poke[i].paletteStep;
                    u16 from = wk->poke[i].paletteNormal[j];
                    u16 to = wk->poke[i].paletteDark[j];
                    u16 fromR, fromG, fromB;
                    u16 toR, toG, toB;
                    u16 r, g, b;

                    PokemonSelect_SplitColor(from, &fromR, &fromG, &fromB);
                    PokemonSelect_SplitColor(to, &toR, &toG, &toB);
                    r = POKEMON_SELECT_BLEND(fromR, toR, step);
                    g = POKEMON_SELECT_BLEND(fromG, toG, step);
                    b = POKEMON_SELECT_BLEND(fromB, toB, step);
                    wk->poke[i].paletteNow[j] = r | (g << 5) | (b << 10);
                }
            }
            NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_OBJ_PLTT_SUB, sPokemonSelectPokemonPaletteSlots[i] * 0x20,
                                               wk->poke[i].paletteNow, sizeof(wk->poke[i].paletteNow));
        }
    }
}

static void PokemonSelectBGPalette_Load(PselWork *wk) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_PSEL, wk->heapId);
    u8 i;

    for (i = 0; i < 4; i++) {
        NNSG2dPaletteData *palette;
        void *file = GFL_G2DIOReadNCLRArc(arc, sPokemonSelectBGPaletteFiles[i], &palette, wk->heapId);

        MI_CpuCopy8(&((u16 *)palette->pRawData)[0x80], wk->bgPalette[i], sizeof(wk->bgPalette[i]));
        GFL_HeapFree(file);
    }
    GFL_ArcToolFree(arc);
    wk->bgPaletteActive = FALSE;
    wk->bgPaletteStep = 16;
    wk->bgPaletteTarget = 3;
    MI_CpuCopy8(wk->bgPalette[3], wk->bgPaletteNow, sizeof(wk->bgPaletteNow));
    NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_BG_PLTT_SUB, 0x100, wk->bgPaletteNow, sizeof(wk->bgPaletteNow));
}

static void PokemonSelectBGPalette_Free(PselWork *wk) {
}

static void PokemonSelectBGPalette_Update(PselWork *wk) {
    BOOL changed = FALSE;
    u8 i;

    if (wk->bgPaletteActive == TRUE) {
        if (wk->bgPaletteStep == 16) {
            wk->bgPaletteActive = FALSE;
        } else {
            wk->bgPaletteStep++;
            changed = TRUE;
        }
        if (changed) {
            for (i = 0; i < 0x80; i++) {
                u8 step = wk->bgPaletteStep;
                u16 from = wk->bgPaletteFrom[i];
                u16 to = wk->bgPalette[wk->bgPaletteTarget][i];
                u16 fromR, fromG, fromB;
                u16 toR, toG, toB;
                u16 r, g, b;

                PokemonSelect_SplitColor(from, &fromR, &fromG, &fromB);
                PokemonSelect_SplitColor(to, &toR, &toG, &toB);
                r = POKEMON_SELECT_BLEND(fromR, toR, step);
                g = POKEMON_SELECT_BLEND(fromG, toG, step);
                b = POKEMON_SELECT_BLEND(fromB, toB, step);
                wk->bgPaletteNow[i] = r | (g << 5) | (b << 10);
            }
            NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_BG_PLTT_SUB, 0x100, wk->bgPaletteNow,
                                               sizeof(wk->bgPaletteNow));
        }
    }
}

static void PokemonSelectPalette_Load(PselWork *wk) {
    PokemonSelectPokemonPalette_Load(wk);
    PokemonSelectBGPalette_Load(wk);
}

static void PokemonSelectPalette_Free(PselWork *wk) {
    PokemonSelectPokemonPalette_Free(wk);
    PokemonSelectBGPalette_Free(wk);
}

static void PokemonSelectPalette_Update(PselWork *wk) {
    PokemonSelectPokemonPalette_Update(wk);
    PokemonSelectBGPalette_Update(wk);
}

// Fades a Pokémon's palette to its own colors (POKEMON_SELECT_PALETTE_NORMAL) or to the dark ones
// (POKEMON_SELECT_PALETTE_DARK)
static void PokemonSelectPokemonPalette_Request(PselWork *wk, u8 poke, u32 state) {
    switch (state) {
    case POKEMON_SELECT_PALETTE_NORMAL:
        if (wk->poke[poke].paletteState != POKEMON_SELECT_PALETTE_NORMAL) {
            wk->poke[poke].paletteState = POKEMON_SELECT_PALETTE_TO_NORMAL;
        }
        break;
    case POKEMON_SELECT_PALETTE_DARK:
        if (wk->poke[poke].paletteState != POKEMON_SELECT_PALETTE_DARK) {
            wk->poke[poke].paletteState = POKEMON_SELECT_PALETTE_TO_DARK;
        }
        break;
    }
}

// Fades the sub screen's BG palette from what it shows to another one
static void PokemonSelectBGPalette_SetTarget(PselWork *wk, u8 target) {
    if (wk->bgPaletteTarget != target) {
        wk->bgPaletteActive = TRUE;
        wk->bgPaletteStep = 0;
        wk->bgPaletteTarget = target;
        MI_CpuCopy8(wk->bgPaletteNow, wk->bgPaletteFrom, sizeof(wk->bgPaletteFrom));
    }
}

static s32 PokemonSelectSequence_Start(PselWork *wk, s32 *step) {
    return POKEMON_SELECT_SEQUENCE_INIT;
}

static s32 PokemonSelectSequence_Init(PselWork *wk, s32 *step) {
    wk->graphic = PokemonSelectGraphic_Create(1, wk->heapId);
    wk->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, wk->heapId);
    wk->printQueue = PrintQueue_CreateDefault(wk->heapId);
    GFL_BGSystemSetBGPriority(0, 2);
    GFL_BGSystemSetBGPriority(3, 3);
    GFL_BGSystemSetBGPriority(1, 1);
    GFL_BGSystemSetBGPriority(2, 0);
    GFL_BGSystemSetBGPriority(4, 3);
    GFL_BGSystemSetBGPriority(5, 2);
    GFL_BGSystemSetBGPriority(6, 1);
    GFL_BGSystemSetBGPriority(7, 0);
    wk->vblankTask = GFL_VBlankTCBAdd(PokemonSelect_VBlank, wk, 1);
    wk->bgRequest = 0;
    PokemonSelect3D_Init(wk);
    PokemonSelectBand_Init(wk);
    PokemonSelectText_Init(wk);
    PokemonSelectMenu_InitResource(wk);
    return POKEMON_SELECT_SEQUENCE_LOAD;
}

static s32 PokemonSelectSequence_Load(PselWork *wk, s32 *step) {
    GFL_BGSystemSetDisplayLayout(0);
    GFL_BGSystemResetStdPalette(0, GX_RGB(0, 0, 0));
    GFL_BGSystemResetStdPalette(4, GX_RGB(0, 0, 0));
    PokemonSelect3D_Load(wk);
    PokemonSelectPokemon_Load(wk);
    PokemonSelectCursor_Load(wk);
    PokemonSelectBand_LoadScreens(wk);
    PokemonSelectSubBG_Load(wk);
    PokemonSelectPalette_Load(wk);
    wk->bgRequest |= POKEMON_SELECT_BG_REQUEST_MAIN_OFF;
    wk->bgRequest |= POKEMON_SELECT_BG_REQUEST_SUB_OFF;
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1, 0x3f, 8, 8);
    G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_PLANEMASK_BG2, 0x3f, 8, 8);
    wk->frame = 0;
    return POKEMON_SELECT_SEQUENCE_FADE_IN;
}

enum {
    POKEMON_SELECT_FADE_IN_STEP_START,
    POKEMON_SELECT_FADE_IN_STEP_WAIT,
};

static s32 PokemonSelectSequence_FadeIn(PselWork *wk, s32 *step) {
    if (wk->frame >= 16) {
        PokemonSelect3D_UpdateIntro(wk);
    }
    PokemonSelectBall_Update(wk);
    PokemonSelectPokemon_Update(wk);
    PokemonSelectPalette_Update(wk);
    switch (*step) {
    case POKEMON_SELECT_FADE_IN_STEP_START:
        GFL_FadeSet(FADE_ENGINE_A_WHITE, 16, 0, 2);
        (*step)++;
        break;
    case POKEMON_SELECT_FADE_IN_STEP_WAIT:
        if (!GFL_FadeIsRunning()) {
            wk->frame = 0;
            return POKEMON_SELECT_SEQUENCE_MAIN;
        }
        break;
    }
    wk->frame++;
    return POKEMON_SELECT_SEQUENCE_FADE_IN;
}

enum {
    POKEMON_SELECT_MAIN_STEP_INTRO,
    POKEMON_SELECT_MAIN_STEP_INTRO_FADE,
    POKEMON_SELECT_MAIN_STEP_WAIT_TEXT,
    POKEMON_SELECT_MAIN_STEP_START_CHOICE,
    POKEMON_SELECT_MAIN_STEP_CHOOSE,
    POKEMON_SELECT_MAIN_STEP_SHOW_BUTTON,
    POKEMON_SELECT_MAIN_STEP_CHOOSE_BUTTON,
    POKEMON_SELECT_MAIN_STEP_BUTTON_FLASH,
    POKEMON_SELECT_MAIN_STEP_ASK,
    POKEMON_SELECT_MAIN_STEP_ASK_ZOOM,
    POKEMON_SELECT_MAIN_STEP_OPEN_YES_NUMBER,
    POKEMON_SELECT_MAIN_STEP_YES_NUMBER,
    POKEMON_SELECT_MAIN_STEP_ZOOM_OUT,
    POKEMON_SELECT_MAIN_STEP_ZOOM_OUT_WAIT,
    POKEMON_SELECT_MAIN_STEP_DECIDE,
    POKEMON_SELECT_MAIN_STEP_DECIDE_WAIT,
    POKEMON_SELECT_MAIN_STEP_END,
};

static s32 PokemonSelectSequence_Main(PselWork *wk, s32 *step) {
    // Set when the Pokémon at the front changes, to clear its name
    BOOL changed = FALSE;

    PokemonSelectBall_Update(wk);
    PokemonSelectPokemon_Update(wk);
    PokemonSelectPokemon_UpdateFadeIn(wk);
    PokemonSelectPalette_Update(wk);
    switch (*step) {
    case POKEMON_SELECT_MAIN_STEP_INTRO:
        PokemonSelect3D_UpdateIntro(wk);
        if (wk->introFrame == POKEMON_SELECT_INTRO_FLASH_FRAME) {
            GFL_SoundSEPlay(SEQ_SE_SW_BELLBOX_01);
            GFL_SoundSEPlay(SEQ_SE_SW_BELLBOX_02);
            GFL_FadeSet(FADE_ENGINE_B_WHITE, 16, 0, 2);
        } else if (wk->introFrame == POKEMON_SELECT_INTRO_SE_FRAME) {
            GFL_SoundSEPlay(SEQ_SE_SW_BELLBOX_03);
        }
        if (wk->introFrame == POKEMON_SELECT_INTRO_BALLS_FRAME) {
            s32 i;

            for (i = 1; i <= 3; i++) {
                wk->objs[i].draw = TRUE;
            }
        } else if (wk->introFrame == POKEMON_SELECT_INTRO_FRAMES) {
            *step = POKEMON_SELECT_MAIN_STEP_INTRO_FADE;
        }
        break;
    case POKEMON_SELECT_MAIN_STEP_INTRO_FADE:
        if (GFL_FadeIsRunning() == TRUE) {
            return POKEMON_SELECT_SEQUENCE_MAIN;
        }
        wk->bgRequest |= POKEMON_SELECT_BG_REQUEST_MAIN_ON;
        PokemonSelectText_StartStream(wk, AspertiaCity_Text_ChoosePokemon);
        *step = POKEMON_SELECT_MAIN_STEP_WAIT_TEXT;
        PokemonSelectPokemon_StartFadeIn(wk);
        break;
    case POKEMON_SELECT_MAIN_STEP_WAIT_TEXT:
        if (PokemonSelectText_UpdateStream(wk) && PokemonSelectPokemon_IsFadeInDone(wk)) {
            *step = POKEMON_SELECT_MAIN_STEP_START_CHOICE;
            wk->touchMode = TRUE;
        }
        break;
    case POKEMON_SELECT_MAIN_STEP_START_CHOICE:
        if (!wk->touchMode) {
            if (wk->choice == POKEMON_SELECT_CHOICE_NONE) {
                changed = TRUE;
                wk->choice = 1;
            }
            PokemonSelectCursor_Show(wk, TRUE);
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            PokemonSelectCursor_Move(wk);
            PokemonSelectBall_Select(wk, wk->choice);
            PokemonSelectPokemon_Select(wk, wk->choice);
            PokemonSelectBGPalette_SetTarget(wk, POKEMON_SELECT_BG_PALETTE_OF(wk->choice));
        } else {
            PokemonSelectCursor_Show(wk, FALSE);
            PokemonSelectBall_Select(wk, POKEMON_SELECT_CHOICE_NONE);
            PokemonSelectPokemon_Select(wk, POKEMON_SELECT_CHOICE_NONE);
            PokemonSelectBGPalette_SetTarget(wk, 3);
            changed = TRUE;
        }
        *step = POKEMON_SELECT_MAIN_STEP_CHOOSE;
        break;
    case POKEMON_SELECT_MAIN_STEP_CHOOSE:
        if (!wk->touchMode) {
            if (GCTX_HIDGetPressedKeys()) {
                BOOL moved = FALSE;

                if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
                    GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                    PokemonSelectCursor_Show(wk, FALSE);
                    *step = POKEMON_SELECT_MAIN_STEP_ASK;
                } else if (GCTX_HIDGetPressedKeys() & PAD_KEY_LEFT) {
                    if (wk->choice > 0) {
                        wk->choice--;
                        moved = TRUE;
                    }
                } else if (GCTX_HIDGetPressedKeys() & PAD_KEY_RIGHT) {
                    if (wk->choice < 2) {
                        wk->choice++;
                        moved = TRUE;
                    }
                }
                if (moved) {
                    GFL_SoundSEPlay(SEQ_SE_SELECT1);
                    PokemonSelectCursor_Move(wk);
                    PokemonSelectBall_Select(wk, wk->choice);
                    PokemonSelectPokemon_Select(wk, wk->choice);
                    PokemonSelectBGPalette_SetTarget(wk, POKEMON_SELECT_BG_PALETTE_OF(wk->choice));
                    changed = TRUE;
                }
            } else if (GFL_HIDIsTouchPressed()) {
                s32 hit = GFL_HIDGetTouchPressedRect(sPokemonSelectTouchRects);

                if (hit >= 0 && hit <= 2) {
                    if (wk->choice != hit) {
                        changed = TRUE;
                    }
                    GFL_SoundSEPlay(SEQ_SE_SELECT1);
                    PokemonSelectCursor_Show(wk, FALSE);
                    wk->choice = hit;
                    PokemonSelectBall_Select(wk, hit);
                    PokemonSelectPokemon_Select(wk, wk->choice);
                    PokemonSelectBGPalette_SetTarget(wk, POKEMON_SELECT_BG_PALETTE_OF(wk->choice));
                    wk->touchMode = TRUE;
                    *step = POKEMON_SELECT_MAIN_STEP_SHOW_BUTTON;
                }
            }
        } else {
            if (GCTX_HIDGetPressedKeys()) {
                wk->touchMode = FALSE;
                *step = POKEMON_SELECT_MAIN_STEP_START_CHOICE;
            } else if (GFL_HIDIsTouchPressed()) {
                s32 hit = GFL_HIDGetTouchPressedRect(sPokemonSelectTouchRects);

                if (hit >= 0 && hit <= 2) {
                    GFL_SoundSEPlay(SEQ_SE_SELECT1);
                    wk->choice = hit;
                    PokemonSelectBall_Select(wk, hit);
                    PokemonSelectPokemon_Select(wk, wk->choice);
                    PokemonSelectBGPalette_SetTarget(wk, POKEMON_SELECT_BG_PALETTE_OF(wk->choice));
                    changed = TRUE;
                    *step = POKEMON_SELECT_MAIN_STEP_SHOW_BUTTON;
                }
            }
        }
        break;
    case POKEMON_SELECT_MAIN_STEP_SHOW_BUTTON:
        PokemonSelectButton_Create(wk);
        *step = POKEMON_SELECT_MAIN_STEP_CHOOSE_BUTTON;
        break;
    case POKEMON_SELECT_MAIN_STEP_CHOOSE_BUTTON:
        PokemonSelectButton_Update(wk);
        if (GCTX_HIDGetPressedKeys()) {
            wk->touchMode = FALSE;
            if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                PokemonSelectButton_Decide(wk);
                *step = POKEMON_SELECT_MAIN_STEP_BUTTON_FLASH;
            } else {
                PokemonSelectButton_Free(wk);
                GFL_BGSystemQueueScriptLoad(2);
                *step = POKEMON_SELECT_MAIN_STEP_START_CHOICE;
            }
        } else if (GFL_HIDIsTouchPressed()) {
            s32 hit = GFL_HIDGetTouchPressedRect(sPokemonSelectTouchRects);

            if (hit == POKEMON_SELECT_TOUCH_BUTTON) {
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                PokemonSelectButton_Decide(wk);
                *step = POKEMON_SELECT_MAIN_STEP_BUTTON_FLASH;
            } else if (hit >= 0 && hit <= 2) {
                if (wk->choice != hit) {
                    GFL_SoundSEPlay(SEQ_SE_SELECT1);
                    wk->choice = hit;
                    PokemonSelectBall_Select(wk, hit);
                    PokemonSelectPokemon_Select(wk, wk->choice);
                    PokemonSelectBGPalette_SetTarget(wk, POKEMON_SELECT_BG_PALETTE_OF(wk->choice));
                    changed = TRUE;
                }
            }
        }
        break;
    case POKEMON_SELECT_MAIN_STEP_BUTTON_FLASH:
        PokemonSelectButton_Update(wk);
        if (PokemonSelectButton_IsFlashFinished(wk)) {
            PokemonSelectButton_Free(wk);
            GFL_BGSystemQueueScriptLoad(2);
            *step = POKEMON_SELECT_MAIN_STEP_ASK;
        }
        break;
    case POKEMON_SELECT_MAIN_STEP_ASK:
        PokemonSelectText_StartStream(wk, AspertiaCity_Text_PokemonWant);
        PokemonSelectCamera_StartZoom(wk, wk->choice, FALSE);
        *step = POKEMON_SELECT_MAIN_STEP_ASK_ZOOM;
        break;
    case POKEMON_SELECT_MAIN_STEP_ASK_ZOOM:
        PokemonSelectCamera_UpdateZoom(wk);
        if (PokemonSelectText_UpdateStream(wk) && PokemonSelectCamera_IsZoomDone(wk)) {
            *step = POKEMON_SELECT_MAIN_STEP_OPEN_YES_NUMBER;
        }
        break;
    case POKEMON_SELECT_MAIN_STEP_OPEN_YES_NUMBER:
        GCTX_HIDSetUsingTouch(wk->touchMode);
        PokemonSelectYesNo_Create(wk);
        *step = POKEMON_SELECT_MAIN_STEP_YES_NUMBER;
        break;
    case POKEMON_SELECT_MAIN_STEP_YES_NUMBER:
        PokemonSelectYesNo_Update(wk);
        if (PokemonSelectYesNo_IsFlashFinished(wk)) {
            BOOL yes = PokemonSelectYesNo_IsYes(wk);

            PokemonSelectYesNo_Free(wk);
            wk->touchMode = GCTX_HIDIsUsingTouch();
            if (yes) {
                wk->bgRequest |= POKEMON_SELECT_BG_REQUEST_MAIN_OFF;
                PokemonSelectText_ClearStream(wk);
                *step = POKEMON_SELECT_MAIN_STEP_DECIDE;
            } else {
                PokemonSelectText_StartStream(wk, AspertiaCity_Text_ChoosePokemon);
                *step = POKEMON_SELECT_MAIN_STEP_ZOOM_OUT;
            }
        }
        break;
    case POKEMON_SELECT_MAIN_STEP_ZOOM_OUT:
        PokemonSelectCamera_StartZoom(wk, wk->choice, TRUE);
        *step = POKEMON_SELECT_MAIN_STEP_ZOOM_OUT_WAIT;
        break;
    case POKEMON_SELECT_MAIN_STEP_ZOOM_OUT_WAIT:
        PokemonSelectCamera_UpdateZoom(wk);
        if (PokemonSelectCamera_IsZoomDone(wk)) {
            *step = POKEMON_SELECT_MAIN_STEP_START_CHOICE;
        }
        break;
    case POKEMON_SELECT_MAIN_STEP_DECIDE:
        PokemonSelectCamera_StartDecide(wk, wk->choice);
        GFL_SoundSEPlay(SEQ_SE_SDEMO_03);
        *step = POKEMON_SELECT_MAIN_STEP_DECIDE_WAIT;
        break;
    case POKEMON_SELECT_MAIN_STEP_DECIDE_WAIT:
        PokemonSelectCamera_UpdateDecide(wk);
        if (wk->cameraFrame == sPokemonSelectCameraFrames[wk->cameraBall].fadeOut - 2) {
            *step = POKEMON_SELECT_MAIN_STEP_END;
        }
        break;
    case POKEMON_SELECT_MAIN_STEP_END:
        PokemonSelectCamera_UpdateDecide(wk);
        wk->frame = 0;
        return POKEMON_SELECT_SEQUENCE_FADE_OUT;
    }

    if (changed) {
        wk->bgRequest |= POKEMON_SELECT_BG_REQUEST_SUB_OFF;
        PokemonSelectText_ClearType(wk);
    } else if (wk->pokemonArrived) {
        wk->bgRequest |= POKEMON_SELECT_BG_REQUEST_SUB_ON;
        PokemonSelectText_PrintType(wk, wk->choice);
        PokemonVoice_Play(sPokemonSelectSpecies[wk->choice], 0, 64, FALSE, 0, 0, FALSE, NULL);
    }
    wk->pokemonArrived = FALSE;
    wk->frame++;
    return POKEMON_SELECT_SEQUENCE_MAIN;
}

enum {
    POKEMON_SELECT_FADE_OUT_STEP_START,
    POKEMON_SELECT_FADE_OUT_STEP_WAIT,
};

static s32 PokemonSelectSequence_FadeOut(PselWork *wk, s32 *step) {
    PokemonSelectCamera_UpdateDecide(wk);
    PokemonSelectBall_Update(wk);
    PokemonSelectPokemon_Update(wk);
    PokemonSelectPalette_Update(wk);
    switch (*step) {
    case POKEMON_SELECT_FADE_OUT_STEP_START:
        GFL_FadeSet(FADE_ENGINE_A_WHITE | FADE_ENGINE_B_WHITE, 0, 16, 2);
        (*step)++;
        break;
    case POKEMON_SELECT_FADE_OUT_STEP_WAIT:
        if (!GFL_FadeIsRunning()) {
            wk->frame = 0;
            return POKEMON_SELECT_SEQUENCE_UNLOAD;
        }
        break;
    }
    wk->frame++;
    return POKEMON_SELECT_SEQUENCE_FADE_OUT;
}

static s32 PokemonSelectSequence_Unload(PselWork *wk, s32 *step) {
    G2_BlendNone();
    G2S_BlendNone();
    PokemonSelectPalette_Free(wk);
    PokemonSelectSubBG_Unload(wk);
    PokemonSelectBand_ClearScreens(wk);
    PokemonSelectCursor_Unload(wk);
    PokemonSelectPokemon_Unload(wk);
    PokemonSelect3D_Unload(wk);
    wk->frame = 0;
    return POKEMON_SELECT_SEQUENCE_FREE;
}

static s32 PokemonSelectSequence_Free(PselWork *wk, s32 *step) {
    PokemonSelectMenu_FreeResource(wk);
    PokemonSelectText_Free(wk);
    PokemonSelectBand_Free(wk);
    PokemonSelect3D_Free(wk);
    GFL_TCBRemove(wk->vblankTask);
    PrintQueue_Clear(wk->printQueue);
    PrintQueue_Free(wk->printQueue);
    GFL_FontFree(wk->font);
    PokemonSelectGraphic_Free(wk->graphic);
    return POKEMON_SELECT_SEQUENCE_END;
}

static s32 PokemonSelectSequence_End(PselWork *wk, s32 *step) {
    return POKEMON_SELECT_SEQUENCE_END;
}
