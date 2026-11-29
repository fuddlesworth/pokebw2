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
    PokemonSelectPokemon pokemon[POKEMON_SELECT_POKEMON_COUNT];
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
    MessageData *messageData;
    BmpWindow *win[3];
    BOOL windowDone[3];
    PrintStream *stream;
    TCBExManager *tcbManager;
    StringBuf *stringBuffer;
    AppTaskMenuResource *menuResource;
    AppTaskMenuWindow *button;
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
} PokemonSelectWork;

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

typedef s32 (*PokemonSelectSequenceFunction)(PokemonSelectWork *work, s32 *step);

static void PokemonSelectCurve_SetFrame(G3DCurve *curve, s32 frame);
static PokemonSelectObj *PokemonSelectObj_AllocAll(HeapID heapId, u16 count);
static void PokemonSelectObj_FreeAll(PokemonSelectObj *objs);
static BOOL PokemonSelectProc_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PokemonSelectProc_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PokemonSelectProc_Main(GameProc *proc, u32 *state, void *param, void *work);
static void PokemonSelect_VBlank(TCB *tcb, void *data);
static void PokemonSelect3D_Draw(PokemonSelectWork *work);
static void PokemonSelect3D_Init(PokemonSelectWork *work);
static void PokemonSelect3D_Free(PokemonSelectWork *work);
static void PokemonSelect3D_Load(PokemonSelectWork *work);
static void PokemonSelect3D_Unload(PokemonSelectWork *work);
static void PokemonSelect3D_UpdateIntro(PokemonSelectWork *work);
static void PokemonSelectCamera_StartZoom(PokemonSelectWork *work, s32 ball, BOOL reverse);
static BOOL PokemonSelectCamera_IsZoomDone(PokemonSelectWork *work);
static void PokemonSelectCamera_UpdateZoom(PokemonSelectWork *work);
static void PokemonSelectCamera_StartDecide(PokemonSelectWork *work, s32 ball);
static void PokemonSelectCamera_UpdateDecide(PokemonSelectWork *work);
static void PokemonSelectBall_Select(PokemonSelectWork *work, int ball);
static void PokemonSelectBall_Update(PokemonSelectWork *work);
static void PokemonSelectPokemon_Load(PokemonSelectWork *work);
static void PokemonSelectPokemon_Unload(PokemonSelectWork *work);
static s16 PokemonSelectPokemon_CalculationJump(CellActorPosition *pos, CellActorScale *scale, u8 x0, u8 y0, u8 x1,
                                                u8 y1, u8 scale0, u8 scale1, u32 duration, u8 height, u32 frame);
static void PokemonSelectPokemon_Update(PokemonSelectWork *work);
static void PokemonSelectPokemon_Select(PokemonSelectWork *work, s32 ball);
static void PokemonSelectPokemon_StartFadeIn(PokemonSelectWork *work);
static BOOL PokemonSelectPokemon_IsFadeInDone(PokemonSelectWork *work);
static void PokemonSelectPokemon_UpdateFadeIn(PokemonSelectWork *work);
static void PokemonSelectCursor_Load(PokemonSelectWork *work);
static void PokemonSelectCursor_Unload(PokemonSelectWork *work);
static void PokemonSelectCursor_Show(PokemonSelectWork *work, BOOL show);
static void PokemonSelectCursor_Move(PokemonSelectWork *work);
static void PokemonSelectBand_Init(PokemonSelectWork *work);
static void PokemonSelectBand_Free(PokemonSelectWork *work);
static void PokemonSelectBand_LoadScreens(PokemonSelectWork *work);
static void PokemonSelectBand_ClearScreens(PokemonSelectWork *work);
static void PokemonSelectSubBG_Load(PokemonSelectWork *work);
static void PokemonSelectSubBG_Unload(PokemonSelectWork *work);
static void PokemonSelectText_Init(PokemonSelectWork *work);
static void PokemonSelectText_Free(PokemonSelectWork *work);
static void PokemonSelectText_Update(PokemonSelectWork *work);
static BOOL PokemonSelectText_Flush(PokemonSelectWork *work);
static void PokemonSelectText_StartStream(PokemonSelectWork *work, u32 messageId);
static BOOL PokemonSelectText_UpdateStream(PokemonSelectWork *work);
static void PokemonSelectText_ClearStream(PokemonSelectWork *work);
static void PokemonSelectText_PrintType(PokemonSelectWork *work, s32 ball);
static void PokemonSelectText_ClearType(PokemonSelectWork *work);
static void PokemonSelectMenu_InitResource(PokemonSelectWork *work);
static void PokemonSelectMenu_FreeResource(PokemonSelectWork *work);
static void PokemonSelectButton_Create(PokemonSelectWork *work);
static void PokemonSelectButton_Free(PokemonSelectWork *work);
static void PokemonSelectButton_Update(PokemonSelectWork *work);
static void PokemonSelectButton_Decide(PokemonSelectWork *work);
static BOOL PokemonSelectButton_IsFlashFinished(PokemonSelectWork *work);
static void PokemonSelectYesNo_Create(PokemonSelectWork *work);
static void PokemonSelectYesNo_Free(PokemonSelectWork *work);
static void PokemonSelectYesNo_Update(PokemonSelectWork *work);
static BOOL PokemonSelectYesNo_IsFlashFinished(PokemonSelectWork *work);
static BOOL PokemonSelectYesNo_IsYes(PokemonSelectWork *work);
static void PokemonSelect_SplitColor(u16 color, u16 *r, u16 *g, u16 *b);
static void PokemonSelectPokemonPalette_Load(PokemonSelectWork *work);
static void PokemonSelectPokemonPalette_Free(PokemonSelectWork *work);
static void PokemonSelectPokemonPalette_Update(PokemonSelectWork *work);
static void PokemonSelectBGPalette_Load(PokemonSelectWork *work);
static void PokemonSelectBGPalette_Free(PokemonSelectWork *work);
static void PokemonSelectBGPalette_Update(PokemonSelectWork *work);
static void PokemonSelectPalette_Load(PokemonSelectWork *work);
static void PokemonSelectPalette_Free(PokemonSelectWork *work);
static void PokemonSelectPalette_Update(PokemonSelectWork *work);
static void PokemonSelectPokemonPalette_Request(PokemonSelectWork *work, u8 pokemon, u32 state);
static void PokemonSelectBGPalette_SetTarget(PokemonSelectWork *work, u8 target);
static s32 PokemonSelectSequence_Start(PokemonSelectWork *work, s32 *step);
static s32 PokemonSelectSequence_Init(PokemonSelectWork *work, s32 *step);
static s32 PokemonSelectSequence_Load(PokemonSelectWork *work, s32 *step);
static s32 PokemonSelectSequence_FadeIn(PokemonSelectWork *work, s32 *step);
static s32 PokemonSelectSequence_Main(PokemonSelectWork *work, s32 *step);
static s32 PokemonSelectSequence_FadeOut(PokemonSelectWork *work, s32 *step);
static s32 PokemonSelectSequence_Unload(PokemonSelectWork *work, s32 *step);
static s32 PokemonSelectSequence_Free(PokemonSelectWork *work, s32 *step);
static s32 PokemonSelectSequence_End(PokemonSelectWork *work, s32 *step);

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

static BOOL PokemonSelectProc_Init(GameProc *proc, u32 *state, void *param, void *data) {
    PokemonSelectWork *work;

    GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 16, 0);
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_POKEMON_SELECT, 0x100000);
    work = GFL_ProcInitSubsystem(proc, sizeof(PokemonSelectWork), HEAPID_POKEMON_SELECT);
    MI_CpuFill8(work, 0, sizeof(PokemonSelectWork));
    work->heapId = HEAPID_POKEMON_SELECT;
    work->param = param;
    work->fadeFreq = GFL_FadeGetUpdateFreq();
    GFL_FadeSetUpdateFreq(1);
    work->touchMode = GCTX_HIDIsUsingTouch();
    work->choice = POKEMON_SELECT_CHOICE_NONE;
    work->ball = POKEMON_SELECT_CHOICE_NONE;
    work->pokemonArrived = FALSE;
    work->step = 0;
    return TRUE;
}

static BOOL PokemonSelectProc_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    PokemonSelectWork *work = data;

    GFL_FadeSet(FADE_ENGINE_A_WHITE | FADE_ENGINE_B_WHITE, 16, 16, 0);
    GCTX_HIDSetUsingTouch(work->touchMode);
    GFL_FadeSetUpdateFreq(work->fadeFreq);
    switch (work->choice) {
    case POKEMON_SELECT_CHOICE_SNIVY:
        *work->param->result = 0;
        break;
    case POKEMON_SELECT_CHOICE_TEPIG:
        *work->param->result = 1;
        break;
    case POKEMON_SELECT_CHOICE_OSHAWOTT:
        *work->param->result = 2;
        break;
    default:
        *work->param->result = 0;
        break;
    }
    work->param->choice = work->choice;
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_POKEMON_SELECT);
    return TRUE;
}

static BOOL PokemonSelectProc_Main(GameProc *proc, u32 *state, void *param, void *data) {
    PokemonSelectWork *work = data;
    s32 *seq = (s32 *)state;
    s32 prev = *seq;

    *seq = sPokemonSelectSequenceFuncs[prev](work, &work->step);
    if (*seq != POKEMON_SELECT_SEQUENCE_END) {
        if (*seq != prev) {
            work->step = 0;
        }
    } else {
        return TRUE;
    }
    if (*seq >= POKEMON_SELECT_SEQUENCE_LOAD && *seq <= POKEMON_SELECT_SEQUENCE_UNLOAD) {
        PrintQueue_Main(work->printQueue);
        PokemonSelectText_Update(work);
        PokemonSelectGraphic_Update(work->graphic);
        PokemonSelectGraphic_Begin3D(work->graphic);
        PokemonSelect3D_Draw(work);
        PokemonSelectGraphic_End3D(work->graphic);
    }
    return FALSE;
}

static void PokemonSelect_VBlank(TCB *tcb, void *data) {
    PokemonSelectWork *work = data;

    if (work->bgRequest & POKEMON_SELECT_BG_REQUEST_MAIN_ON) {
        GFL_BGSystemSetBGEnabled(2, TRUE);
        GFL_BGSystemSetBGEnabled(1, TRUE);
    }
    if (work->bgRequest & POKEMON_SELECT_BG_REQUEST_MAIN_OFF) {
        GFL_BGSystemSetBGEnabled(2, FALSE);
        GFL_BGSystemSetBGEnabled(1, FALSE);
    }
    if (work->bgRequest & POKEMON_SELECT_BG_REQUEST_SUB_ON) {
        GFL_BGSystemSetBGEnabled(7, TRUE);
        GFL_BGSystemSetBGEnabled(6, TRUE);
        GFL_BGSystemSetBGEnabled(5, TRUE);
    }
    if (work->bgRequest & POKEMON_SELECT_BG_REQUEST_SUB_OFF) {
        GFL_BGSystemSetBGEnabled(7, FALSE);
        GFL_BGSystemSetBGEnabled(6, FALSE);
        GFL_BGSystemSetBGEnabled(5, FALSE);
    }
    if (work->bgRequest & POKEMON_SELECT_BG_REQUEST_MESSAGE_ON) {
        GFL_BGSystemSetBGEnabled(2, TRUE);
    }
    if (work->bgRequest & POKEMON_SELECT_BG_REQUEST_MESSAGE_OFF) {
        GFL_BGSystemSetBGEnabled(2, FALSE);
    }
    work->bgRequest = 0;
}

static void PokemonSelect3D_Draw(PokemonSelectWork *work) {
    u16 i;

    for (i = 0; i < work->objCount; i++) {
        PokemonSelectObj *obj = &work->objs[i];

        if (obj->draw) {
            GFL_G3DSystemDrawObj(GFL_G3DManagerGetActor(work->g3dManager, obj->actor), &obj->status);
        }
    }
}

static void PokemonSelect3D_Init(PokemonSelectWork *work) {
    work->g3dManager =
        GFL_G3DManagerCreate(NELEMS(sPokemonSelectSceneResources), POKEMON_SELECT_OBJ_COUNT, work->heapId);
    work->objCount = 0;
}

static void PokemonSelect3D_Free(PokemonSelectWork *work) {
    GFL_G3DManagerFree(work->g3dManager);
}

static void PokemonSelect3D_Load(PokemonSelectWork *work) {
    u16 first;
    u16 idx;
    u16 i;
    G3DActor *actor;
    u16 count;
    G3DCamera *camera;

    work->scene = GFL_G3DManagerNewScene(work->g3dManager, &sPokemonSelectScene);
    work->objCount = POKEMON_SELECT_OBJ_COUNT;
    work->objs = PokemonSelectObj_AllocAll(work->heapId, work->objCount);
    idx = 0;
    first = GFL_G3DManagerGetSceneFirstActorIdx(work->g3dManager, work->scene);
    for (i = 0; i < POKEMON_SELECT_OBJ_COUNT; i++) {
        PokemonSelectObj *obj;

        work->objIdx[i] = idx;
        obj = &work->objs[idx];
        obj->actor = first + i;
        obj->draw = TRUE;
        // The balls are hidden until the box opens. The casts give the original's signed compares
        if ((s32)i >= POKEMON_SELECT_OBJ_BALL_1 && (s32)i <= POKEMON_SELECT_OBJ_BALL_3) {
            obj->status.translation = sPokemonSelectBallPositions[i - POKEMON_SELECT_OBJ_BALL_1];
            obj->draw = FALSE;
        }
        idx++;
    }
    actor = GFL_G3DManagerGetActor(work->g3dManager, work->objs[work->objIdx[POKEMON_SELECT_OBJ_BOX]].actor);
    count = GFL_G3DActorGetAnimCount(actor);
    for (i = 0; i < count; i++) {
        GFL_G3DActorBindAnim(actor, i);
    }
    work->cameraCurve = GFL_G3DCurveLoadFileStream(work->heapId, ARCID_PSEL, POKEMON_SELECT_ARC_CAMERA_CURVE, 10);
    GFL_G3DCurveApplyCamera(PokemonSelectGraphic_GetCamera(work->graphic), work->cameraCurve);
    // The cosine and sine of 4 degrees, half the field of view
    camera = PokemonSelectGraphic_GetCamera(work->graphic);
    GFL_G3DCameraPerspectiveSetFOVCos(camera, FX_SinIdx(DEG_TO_IDX(86)));
    GFL_G3DCameraPerspectiveSetFOVSin(camera, FX_CosIdx(DEG_TO_IDX(86)));
    work->introFrame = 0;
}

static void PokemonSelect3D_Unload(PokemonSelectWork *work) {
    GFL_G3DManagerDeleteScene(work->g3dManager, work->scene);
    PokemonSelectObj_FreeAll(work->objs);
    work->objCount = 0;
    GFL_G3DCurveFree(work->cameraCurve);
}

// Plays the box's animations and moves the camera along its curve
static void PokemonSelect3D_UpdateIntro(PokemonSelectWork *work) {
    G3DActor *actor = GFL_G3DManagerGetActor(work->g3dManager, work->objs[work->objIdx[POKEMON_SELECT_OBJ_BOX]].actor);
    u16 count = GFL_G3DActorGetAnimCount(actor);
    u16 i;
    // The ROM keeps this constant in .rodata though the code has its value, as a function's static does; which function
    // had it is a guess
    static const fx32 speed = POKEMON_SELECT_ANIM_SPEED;

    for (i = 0; i < count; i++) {
        GFL_G3DActorStepAnimFrameLoop(actor, i, speed);
    }
    GFL_G3DCurveFrameStepLoop(work->cameraCurve, speed);
    GFL_G3DCurveApplyCamera(PokemonSelectGraphic_GetCamera(work->graphic), work->cameraCurve);
    work->introFrame++;
}

// Puts the camera at the start of its zoom on a ball, or at its end to play it backwards
static void PokemonSelectCamera_StartZoom(PokemonSelectWork *work, s32 ball, BOOL reverse) {
    u16 frame = sPokemonSelectCameraFrames[ball].zoom[reverse ? 1 : 0];

    PokemonSelectCurve_SetFrame(work->cameraCurve, FX32_CONST(frame));
    GFL_G3DCurveApplyCamera(PokemonSelectGraphic_GetCamera(work->graphic), work->cameraCurve);
    work->cameraBall = ball;
    work->cameraReverse = reverse;
    work->cameraFrame = frame;
}

static BOOL PokemonSelectCamera_IsZoomDone(PokemonSelectWork *work) {
    u8 end = 0;

    if (!work->cameraReverse) {
        end = 1;
    }
    if (work->cameraFrame == sPokemonSelectCameraFrames[work->cameraBall].zoom[end]) {
        return TRUE;
    }
    return FALSE;
}

static void PokemonSelectCamera_UpdateZoom(PokemonSelectWork *work) {
    u8 endIdx = 0;
    u16 end;

    if (!work->cameraReverse) {
        endIdx = 1;
    }
    end = sPokemonSelectCameraFrames[work->cameraBall].zoom[endIdx];
    if (work->cameraFrame != end) {
        GFL_G3DCurveFrameStepLoop(work->cameraCurve,
                                  work->cameraReverse ? -POKEMON_SELECT_ANIM_SPEED : POKEMON_SELECT_ANIM_SPEED);
        GFL_G3DCurveApplyCamera(PokemonSelectGraphic_GetCamera(work->graphic), work->cameraCurve);
        if (work->cameraReverse) {
            work->cameraFrame--;
        } else {
            work->cameraFrame++;
        }
        // Back at the view of the three balls, the end of the intro
        if (work->cameraFrame == end && work->cameraReverse) {
            PokemonSelectCurve_SetFrame(work->cameraCurve, POKEMON_SELECT_INTRO_FRAMES * FX32_ONE);
            GFL_G3DCurveApplyCamera(PokemonSelectGraphic_GetCamera(work->graphic), work->cameraCurve);
        }
    }
}

static void PokemonSelectCamera_StartDecide(PokemonSelectWork *work, s32 ball) {
    u16 frame = sPokemonSelectCameraFrames[ball].decideStart;

    PokemonSelectCurve_SetFrame(work->cameraCurve, FX32_CONST(frame));
    GFL_G3DCurveApplyCamera(PokemonSelectGraphic_GetCamera(work->graphic), work->cameraCurve);
    work->cameraBall = ball;
    work->cameraReverse = FALSE;
    work->cameraFrame = frame;
}

static void PokemonSelectCamera_UpdateDecide(PokemonSelectWork *work) {
    if (work->cameraFrame != sPokemonSelectCameraFrames[work->cameraBall].decideEnd) {
        GFL_G3DCurveFrameStepLoop(work->cameraCurve, POKEMON_SELECT_ANIM_SPEED);
        GFL_G3DCurveApplyCamera(PokemonSelectGraphic_GetCamera(work->graphic), work->cameraCurve);
        work->cameraFrame++;
    }
}

// Stops the animations of the ball that was picked and starts those of the new one
static void PokemonSelectBall_Select(PokemonSelectWork *work, int ball) {
    if (work->ball != POKEMON_SELECT_CHOICE_NONE && work->ball != ball) {
        G3DActor *actor = GFL_G3DManagerGetActor(work->g3dManager, work->objs[work->objIdx[work->ball + 1]].actor);
        u16 count = GFL_G3DActorGetAnimCount(actor);
        u16 i;

        for (i = 0; i < count; i++) {
            GFL_G3DActorUnbindAnim(actor, i);
        }
    }
    if (ball != POKEMON_SELECT_CHOICE_NONE && work->ball != ball) {
        G3DActor *actor = GFL_G3DManagerGetActor(work->g3dManager, work->objs[work->objIdx[ball + 1]].actor);
        u16 count = GFL_G3DActorGetAnimCount(actor);
        u16 i;
        fx32 frame = 0;

        for (i = 0; i < count; i++) {
            GFL_G3DActorBindAnim(actor, i);
            GFL_G3DActorSetAnimFrame(actor, i, &frame);
        }
        CellActor_SetAnimFrame(work->cursor, 0);
    }
    work->ball = ball;
}

static void PokemonSelectBall_Update(PokemonSelectWork *work) {
    if (work->ball != POKEMON_SELECT_CHOICE_NONE) {
        G3DActor *actor = GFL_G3DManagerGetActor(work->g3dManager, work->objs[work->objIdx[work->ball + 1]].actor);
        u16 count = GFL_G3DActorGetAnimCount(actor);
        u16 i;

        for (i = 0; i < count; i++) {
            GFL_G3DActorStepAnimFrameLoop(actor, i, POKEMON_SELECT_ANIM_SPEED);
        }
    }
}

static void PokemonSelectPokemon_Load(PokemonSelectWork *work) {
    ArcTool *pokemonArc;
    ArcTool *arc;
    u8 i;

    pokemonArc = MakePokemonGraphicArcHandle(work->heapId);
    for (i = 0; i < POKEMON_SELECT_POKEMON_COUNT; i++) {
        u32 species = sPokemonSelectSpecies[i];

        work->pokemon[i].res[0].chars =
            PokemonGraphic_LoadCellActorChars(pokemonArc, species, 0, 0, FALSE, 0, FALSE, 0, 1, work->heapId);
        work->pokemon[i].res[0].pltt = PokemonGraphic_LoadCellActorPalette(
            pokemonArc, species, 0, 0, FALSE, 0, FALSE, 1, sPokemonSelectPokemonPaletteSlots[i] * 32, work->heapId);
        work->pokemon[i].res[0].cellAnim =
            PokemonGraphic_LoadCellActorCellAnims(species, 0, 0, FALSE, 0, FALSE, 0, 1, work->heapId);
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
        work->pokemon[i].cellActor[0] =
            CellActor_Create(PokemonSelectGraphic_GetCellActorUnit(work->graphic), work->pokemon[i].res[0].chars,
                             work->pokemon[i].res[0].pltt, work->pokemon[i].res[0].cellAnim, &setup, 1, work->heapId);
        CellActor_SetVisible(work->pokemon[i].cellActor[0], FALSE);
    }

    arc = GFL_ArcSystemCreateFileHandle(ARCID_PSEL, work->heapId);
    for (i = 0; i < POKEMON_SELECT_POKEMON_COUNT; i++) {
        work->pokemon[i].res[1].chars =
            CellActorSystem_LoadChars(arc, sPokemonSelectPokemonFiles[i].chars, FALSE, 1, work->heapId);
        work->pokemon[i].res[1].cellAnim = CellActorSystem_LoadCellAnims(
            arc, sPokemonSelectPokemonFiles[i].cell, sPokemonSelectPokemonFiles[i].anim, work->heapId);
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
        work->pokemon[i].cellActor[1] =
            CellActor_CreateEx(PokemonSelectGraphic_GetCellActorUnit(work->graphic), work->pokemon[i].res[1].chars,
                               work->pokemon[i].res[0].pltt, work->pokemon[i].res[1].cellAnim, &setup, 1, work->heapId);
        CellActor_SetVisible(work->pokemon[i].cellActor[1], FALSE);
    }

    for (i = 0; i < POKEMON_SELECT_POKEMON_COUNT; i++) {
        work->pokemon[i].frame = 0;
        work->pokemon[i].state = POKEMON_SELECT_POKEMON_BACK;
        work->pokemon[i].request = POKEMON_SELECT_POKEMON_REQUEST_NONE;
        work->pokemon[i].unmoved = FALSE;
    }
    work->fadeCount = 0;
    work->fadeState = POKEMON_SELECT_POKEMON_FADE_NONE;
}

static void PokemonSelectPokemon_Unload(PokemonSelectWork *work) {
    u8 i;
    u8 j;

    for (i = 0; i < POKEMON_SELECT_POKEMON_COUNT; i++) {
        for (j = 0; j < 2; j++) {
            CellActor_Delete(work->pokemon[i].cellActor[j]);
            CellActorSystem_FreeCellAnims(work->pokemon[i].res[j].cellAnim);
            CellActorSystem_FreeChars(work->pokemon[i].res[j].chars);
            // The scaled picture uses the still one's palette
            if (j != 1) {
                CellActorSystem_FreePltt(work->pokemon[i].res[j].pltt);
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

static void PokemonSelectPokemon_Update(PokemonSelectWork *work) {
    BOOL jumped[POKEMON_SELECT_POKEMON_COUNT] = { FALSE, FALSE, FALSE };
    s16 baseY[POKEMON_SELECT_POKEMON_COUNT];
    u8 i;
    u8 j;

    for (i = 0; i < POKEMON_SELECT_POKEMON_COUNT; i++) {
        PokemonSelectPokemon *pokemon = &work->pokemon[i];
        const PokemonSelectPokemonMove *move = &sPokemonSelectPokemonMoves[i];
        s32 dir = 0;

        if (pokemon->request != POKEMON_SELECT_POKEMON_REQUEST_NONE) {
            switch (pokemon->request) {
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
                pokemon->frame = 0;
                pokemon->state = POKEMON_SELECT_POKEMON_JUMP_1;
            }
            switch (pokemon->state) {
            case POKEMON_SELECT_POKEMON_BACK:
                if (dir > 0) {
                    CellActor_SetVisible(pokemon->cellActor[0], FALSE);
                    CellActor_SetVisible(pokemon->cellActor[1], TRUE);
                    pokemon->frame = 0;
                    pokemon->state = POKEMON_SELECT_POKEMON_JUMP_1;
                    pokemon->unmoved = FALSE;
                } else {
                    if (pokemon->request == POKEMON_SELECT_POKEMON_REQUEST_BACK) {
                        pokemon->request = POKEMON_SELECT_POKEMON_REQUEST_NONE;
                    }
                    break;
                }
                // fallthrough
            case POKEMON_SELECT_POKEMON_JUMP_1:
                if (pokemon->frame == 0) {
                    CellActorPosition pos;
                    CellActorScale scale;

                    pos.x = move->pos[0][0];
                    pos.y = move->pos[0][1];
                    scale.x = scale.y = FX32_CONST(move->scale[0] / 16.0f);
                    CellActor_SetSurfacePosition(pokemon->cellActor[1], &pos, 1);
                    CellActor_SetScale(pokemon->cellActor[1], &scale);
                } else {
                    CellActorPosition pos;
                    CellActorScale scale;

                    baseY[i] = PokemonSelectPokemon_CalculationJump(
                        &pos, &scale, move->pos[0][0], move->pos[0][1], move->pos[1][0], move->pos[1][1],
                        move->scale[0], move->scale[1], move->duration[0], move->height[0], pokemon->frame);
                    jumped[i] = TRUE;
                    CellActor_SetSurfacePosition(pokemon->cellActor[1], &pos, 1);
                    CellActor_SetScale(pokemon->cellActor[1], &scale);
                }
                if (pokemon->frame == 0 && dir < 0) {
                    CellActor_SetVisible(pokemon->cellActor[0], TRUE);
                    CellActor_SetVisible(pokemon->cellActor[1], FALSE);
                    pokemon->frame = 0;
                    pokemon->state = POKEMON_SELECT_POKEMON_BACK;
                    pokemon->unmoved = FALSE;
                } else {
                    pokemon->frame = pokemon->frame + dir;
                    pokemon->unmoved = FALSE;
                    if (pokemon->frame == move->duration[0]) {
                        pokemon->frame = 0;
                        pokemon->state = POKEMON_SELECT_POKEMON_MIDDLE;
                    }
                }
                break;
            case POKEMON_SELECT_POKEMON_MIDDLE: {
                CellActorPosition pos;
                CellActorScale scale;

                pos.x = move->pos[1][0];
                pos.y = move->pos[1][1];
                scale.x = scale.y = FX32_CONST(move->scale[1] / 16.0f);
                CellActor_SetSurfacePosition(pokemon->cellActor[1], &pos, 1);
                CellActor_SetScale(pokemon->cellActor[1], &scale);
                if (pokemon->frame == 0 && dir < 0) {
                    pokemon->frame = move->duration[0] - 1;
                    pokemon->state = POKEMON_SELECT_POKEMON_JUMP_1;
                    pokemon->unmoved = FALSE;
                } else {
                    pokemon->frame = pokemon->frame + dir;
                    pokemon->unmoved = FALSE;
                    if (pokemon->frame == move->wait) {
                        pokemon->frame = 0;
                        pokemon->state = POKEMON_SELECT_POKEMON_JUMP_2;
                    }
                }
                break;
            }
            case POKEMON_SELECT_POKEMON_JUMP_2:
                if (pokemon->frame == 0) {
                    CellActorPosition pos;
                    CellActorScale scale;

                    pos.x = move->pos[1][0];
                    pos.y = move->pos[1][1];
                    scale.x = scale.y = FX32_CONST(move->scale[1] / 16.0f);
                    CellActor_SetSurfacePosition(pokemon->cellActor[1], &pos, 1);
                    CellActor_SetScale(pokemon->cellActor[1], &scale);
                } else {
                    CellActorPosition pos;
                    CellActorScale scale;

                    baseY[i] = PokemonSelectPokemon_CalculationJump(
                        &pos, &scale, move->pos[1][0], move->pos[1][1], move->pos[2][0], move->pos[2][1],
                        move->scale[1], move->scale[2], move->duration[1], move->height[1], pokemon->frame);
                    jumped[i] = TRUE;
                    CellActor_SetSurfacePosition(pokemon->cellActor[1], &pos, 1);
                    CellActor_SetScale(pokemon->cellActor[1], &scale);
                }
                if (pokemon->frame == 0 && dir < 0) {
                    pokemon->frame = move->wait - 1;
                    pokemon->state = POKEMON_SELECT_POKEMON_MIDDLE;
                    pokemon->unmoved = FALSE;
                } else {
                    pokemon->frame = pokemon->frame + dir;
                    pokemon->unmoved = FALSE;
                    if (pokemon->frame == move->duration[1]) {
                        pokemon->frame = 0;
                        pokemon->state = POKEMON_SELECT_POKEMON_FRONT;
                    }
                }
                break;
            case POKEMON_SELECT_POKEMON_FRONT: {
                CellActorPosition pos;
                CellActorScale scale;

                pos.x = move->pos[2][0];
                pos.y = move->pos[2][1];
                scale.x = scale.y = FX32_CONST(move->scale[2] / 16.0f);
                CellActor_SetSurfacePosition(pokemon->cellActor[1], &pos, 1);
                CellActor_SetScale(pokemon->cellActor[1], &scale);
                if (dir < 0) {
                    CellActor_SetBgPriority(pokemon->cellActor[1], 3);
                    pokemon->frame = move->duration[1] - 1;
                    pokemon->state = POKEMON_SELECT_POKEMON_JUMP_2;
                    pokemon->unmoved = FALSE;
                } else if (pokemon->request == POKEMON_SELECT_POKEMON_REQUEST_FRONT) {
                    CellActor_SetBgPriority(pokemon->cellActor[1], 2);
                    pokemon->request = POKEMON_SELECT_POKEMON_REQUEST_NONE;
                    if (!pokemon->unmoved) {
                        work->pokemonArrived = TRUE;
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
                CellActor_GetSurfacePosition(work->pokemon[i].cellActor[1], &pos, 1);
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
            CellActor_SetPriority(work->pokemon[i].cellActor[1], priority);
        }
    }
}

// Brings a ball's Pokémon to the front and sends the others back
static void PokemonSelectPokemon_Select(PokemonSelectWork *work, s32 ball) {
    u8 i;

    for (i = 0; i < POKEMON_SELECT_POKEMON_COUNT; i++) {
        if (i == ball) {
            PokemonSelectPokemonPalette_Request(work, i, POKEMON_SELECT_PALETTE_NORMAL);
        } else {
            PokemonSelectPokemonPalette_Request(work, i, POKEMON_SELECT_PALETTE_DARK);
        }
        if (i == ball) {
            work->pokemon[i].request = POKEMON_SELECT_POKEMON_REQUEST_FRONT;
            work->pokemon[i].unmoved = TRUE;
        } else {
            work->pokemon[i].request = POKEMON_SELECT_POKEMON_REQUEST_BACK;
            work->pokemon[i].unmoved = TRUE;
        }
    }
}

static void PokemonSelectPokemon_StartFadeIn(PokemonSelectWork *work) {
    u8 i;

    for (i = 0; i < POKEMON_SELECT_POKEMON_COUNT; i++) {
        CellActor_SetObjMode(work->pokemon[i].cellActor[0], GX_OAM_MODE_XLU);
    }
    work->fadeCount = 0;
    work->fadeState = POKEMON_SELECT_POKEMON_FADE_SHOW;
    G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, 0, 0x3f, work->fadeCount, 16 - work->fadeCount);
}

static BOOL PokemonSelectPokemon_IsFadeInDone(PokemonSelectWork *work) {
    if (work->fadeState == POKEMON_SELECT_POKEMON_FADE_NONE) {
        return TRUE;
    }
    return FALSE;
}

static void PokemonSelectPokemon_UpdateFadeIn(PokemonSelectWork *work) {
    u8 i;

    switch (work->fadeState) {
    case POKEMON_SELECT_POKEMON_FADE_SHOW:
        for (i = 0; i < POKEMON_SELECT_POKEMON_COUNT; i++) {
            CellActor_SetVisible(work->pokemon[i].cellActor[0], TRUE);
        }
        work->fadeState = POKEMON_SELECT_POKEMON_FADE_ALPHA;
        break;
    case POKEMON_SELECT_POKEMON_FADE_ALPHA:
        if (work->fadeCount < 16) {
            work->fadeCount++;
            if (work->fadeCount == 16) {
                for (i = 0; i < POKEMON_SELECT_POKEMON_COUNT; i++) {
                    CellActor_SetObjMode(work->pokemon[i].cellActor[0], GX_OAM_MODE_NORMAL);
                }
                work->fadeState = POKEMON_SELECT_POKEMON_FADE_FINISH;
            }
            G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, 0, 0x3f, work->fadeCount, 16 - work->fadeCount);
        } else {
            work->fadeState = POKEMON_SELECT_POKEMON_FADE_FINISH;
        }
        break;
    case POKEMON_SELECT_POKEMON_FADE_FINISH:
        G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_PLANEMASK_BG2, 0x3f, 8, 8);
        work->fadeState = POKEMON_SELECT_POKEMON_FADE_NONE;
        break;
    }
}

static void PokemonSelectCursor_Load(PokemonSelectWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_PSEL, work->heapId);
    CellActorSetup setup;

    work->cursorPltt = CellActorSystem_LoadPlttRange(arc, POKEMON_SELECT_ARC_CURSOR_NCLR, 0, 0, 0, 1, work->heapId);
    work->cursorChars = CellActorSystem_LoadChars(arc, POKEMON_SELECT_ARC_CURSOR_NCGR, FALSE, 0, work->heapId);
    work->cursorCellAnim = CellActorSystem_LoadCellAnims(arc, POKEMON_SELECT_ARC_CURSOR_NCER,
                                                         POKEMON_SELECT_ARC_CURSOR_NANR, work->heapId);
    GFL_ArcToolFree(arc);
    MI_CpuFill8(&setup, 0, sizeof(setup));
    setup.x = 42;
    setup.y = 29;
    setup.sequence = 0;
    setup.priority = 0;
    setup.bgPriority = 2;
    work->cursor = CellActor_Create(PokemonSelectGraphic_GetCellActorUnit(work->graphic), work->cursorChars,
                                    work->cursorPltt, work->cursorCellAnim, &setup, 0, work->heapId);
    CellActor_SetAutoAnim(work->cursor, TRUE);
    PokemonSelectCursor_Show(work, FALSE);
}

static void PokemonSelectCursor_Unload(PokemonSelectWork *work) {
    CellActor_Delete(work->cursor);
    CellActorSystem_FreeCellAnims(work->cursorCellAnim);
    CellActorSystem_FreeChars(work->cursorChars);
    CellActorSystem_FreePltt(work->cursorPltt);
}

// Puts the cursor on the picked ball, or off the screen
static void PokemonSelectCursor_Show(PokemonSelectWork *work, BOOL show) {
    if (show) {
        PokemonSelectCursor_Move(work);
    } else {
        CellActorPosition pos;

        pos.x = 400;
        pos.y = 300;
        CellActor_SetSurfacePosition(work->cursor, &pos, 0);
    }
}

static void PokemonSelectCursor_Move(PokemonSelectWork *work) {
    CellActorPosition pos;

    pos.x = sPokemonSelectCursorPositions[work->choice].x;
    pos.y = sPokemonSelectCursorPositions[work->choice].y;
    CellActor_SetSurfacePosition(work->cursor, &pos, 0);
}

// The palette and the two characters of the black bands on BG1 and on the sub screen's BG2
static void PokemonSelectBand_Init(PokemonSelectWork *work) {
    u16 *palette = GFL_HeapAllocate(work->heapId, 0x20, TRUE, "psel.c", 2178);
    GFLBitmap *bitmap;

    palette[0] = GX_RGB(0, 0, 0);
    palette[1] = GX_RGB(0, 0, 0);
    palette[2] = GX_RGB(31, 31, 31);
    GFL_BGSystemUploadStdPalette(1, palette, 0x20, 13 * 0x20);
    GFL_BGSystemUploadStdPalette(6, palette, 0x20, 0);
    GFL_HeapFree(palette);

    bitmap = GFL_BitmapCreate(2, 1, 0x20, work->heapId);
    GFL_BitmapFillArea(bitmap, 0, 0, 8, 8, 0);
    GFL_BitmapFillArea(bitmap, 8, 0, 8, 8, 1);
    GFL_BGSystemLoadChar(1, GFL_BitmapGetPixelData(bitmap), GFL_BitmapCalculationPixelDataSize(bitmap), 0);
    GFL_BGSystemLoadChar(6, GFL_BitmapGetPixelData(bitmap), GFL_BitmapCalculationPixelDataSize(bitmap), 0);
    GFL_BitmapFree(bitmap);
}

static void PokemonSelectBand_Free(PokemonSelectWork *work) {
}

// A black band over rows 17 to 22 of both screens, behind the text
static void PokemonSelectBand_LoadScreens(PokemonSelectWork *work) {
    {
        u16 *screen = GFL_HeapAllocate(work->heapId, 32 * 24 * sizeof(u16), TRUE, "psel.c", 2217);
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
        u16 *screen = GFL_HeapAllocate(work->heapId, 32 * 24 * sizeof(u16), TRUE, "psel.c", 2242);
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

static void PokemonSelectBand_ClearScreens(PokemonSelectWork *work) {
    GFL_BGSystemFillScriptAsync(1, 13 << 12);
    GFL_BGSystemFillScriptAsync(6, 0);
}

static void PokemonSelectSubBG_Load(PokemonSelectWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_PSEL, work->heapId);

    GFL_G2DIOLoadArcNCLR(arc, POKEMON_SELECT_ARC_SUB_BG_NCLR, 4, 0x100, 0x100, 0x100, work->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, POKEMON_SELECT_ARC_SUB_BG_NCGR, 4, 0, 0, FALSE, work->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, POKEMON_SELECT_ARC_SUB_BG_BACK_NSCR, 4, 0, 0, FALSE, work->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, POKEMON_SELECT_ARC_SUB_BG_FRONT_NSCR, 5, 0, 0, FALSE, work->heapId);
    GFL_ArcToolFree(arc);
    GFL_BGSystemLoadScript(4);
    GFL_BGSystemLoadScript(5);
}

static void PokemonSelectSubBG_Unload(PokemonSelectWork *work) {
}

static void PokemonSelectText_Init(PokemonSelectWork *work) {
    u8 i;

    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 14 * 0x20, 0x20, work->heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 4, 1 * 0x20, 0x20, work->heapId);
    work->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SCRIPT_MESSAGE, SCRIPT_TEXT_ASPERTIA_CITY, work->heapId);
    work->tcbManager = GFL_TCBExManagerCreate(work->heapId, work->heapId, 1, 0);
    GFL_TextRndUpdateColorIndexLUT(15, 2, 0);
    for (i = 0; i < 3; i++) {
        work->win[i] = BmpWindow_CreateDynamic(
            sPokemonSelectWindowSetups[i].bg, sPokemonSelectWindowSetups[i].x, sPokemonSelectWindowSetups[i].y,
            sPokemonSelectWindowSetups[i].width, sPokemonSelectWindowSetups[i].height,
            sPokemonSelectWindowSetups[i].palette, sPokemonSelectWindowSetups[i].fromEnd);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->win[i]), 0);
        BmpWindow_FlushChar(work->win[i]);
        work->windowDone[i] = TRUE;
    }
    work->stream = NULL;
    work->stringBuffer = NULL;
}

static void PokemonSelectText_Free(PokemonSelectWork *work) {
    u8 i;

    if (work->stream != NULL) {
        PrintStream_Delete(work->stream);
    }
    if (work->stringBuffer != NULL) {
        GFL_StringBufFree(work->stringBuffer);
    }
    for (i = 0; i < 3; i++) {
        BmpWindow_Free(work->win[i]);
    }
    GFL_TCBExManagerFree(work->tcbManager);
    GFL_MessageDataFree(work->messageData);
}

static void PokemonSelectText_Update(PokemonSelectWork *work) {
    GFL_TCBExManagerUpdate(work->tcbManager);
    PokemonSelectText_Flush(work);
}

// Shows the windows whose text the print queue has finished. Returns whether none is left
static BOOL PokemonSelectText_Flush(PokemonSelectWork *work) {
    BOOL done = TRUE;
    u8 i;

    for (i = 0; i < 3; i++) {
        if (!work->windowDone[i]) {
            if (PrintQueue_IsBitmapPending(work->printQueue, BmpWindow_GetBitmap(work->win[i]))) {
                done = FALSE;
            } else {
                BmpWindow_Transfer(work->win[i]);
                work->windowDone[i] = TRUE;
            }
        }
    }
    return done;
}

// Starts a message in the message window, centered
static void PokemonSelectText_StartStream(PokemonSelectWork *work, u32 messageId) {
    BmpWindow *win = work->win[1];
    s16 x = 0;
    s16 y = 0;
    u16 width;
    u16 height;
    u16 windowWidth;
    u16 windowHeight;

    GFL_BitmapFill(BmpWindow_GetBitmap(win), 0);
    if (work->stream != NULL) {
        PrintStream_Delete(work->stream);
    }
    if (work->stringBuffer != NULL) {
        GFL_StringBufFree(work->stringBuffer);
    }
    work->stringBuffer = GFL_MessageDataLoadStringBufferNew(work->messageData, messageId);
    width = GFL_FontGetBlockWidth(work->stringBuffer, work->font, 0);
    height = GFL_FontGetBlockHeight(work->stringBuffer, work->font);
    windowWidth = GFL_BitmapGetWidth(BmpWindow_GetBitmap(win));
    windowHeight = GFL_BitmapGetHeight(BmpWindow_GetBitmap(win));
    if (windowWidth > width) {
        x = (windowWidth - width) / 2;
    }
    if (windowHeight > height) {
        y = (windowHeight - height) / 2;
    }
    work->stream = PrintStream_Create(win, x, y, work->stringBuffer, work->font, TextSpeed_GetCurrentWait(),
                                      work->tcbManager, 2, work->heapId, 0);
    BmpWindow_Transfer(win);
}

// Steps the message, which A, B or a touch speeds up and continues. Returns whether it has ended
static BOOL PokemonSelectText_UpdateStream(PokemonSelectWork *work) {
    BOOL done = FALSE;

    switch (PrintStream_GetState(work->stream)) {
    case PRINT_STREAM_RUNNING:
        if ((GCTX_HIDGetHeldKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchHeld()) {
            PrintStream_SkipWait(work->stream, 0);
            if (GCTX_HIDGetHeldKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
                work->touchMode = FALSE;
            } else {
                work->touchMode = TRUE;
            }
        }
        break;
    case PRINT_STREAM_PAUSED:
        if ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed()) {
            PrintStream_Continue(work->stream);
            if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
                work->touchMode = FALSE;
            } else {
                work->touchMode = TRUE;
            }
        }
        break;
    case PRINT_STREAM_DONE:
        done = TRUE;
        break;
    }
    return done;
}

static void PokemonSelectText_ClearStream(PokemonSelectWork *work) {
    GFL_BitmapFill(BmpWindow_GetBitmap(work->win[1]), 0);
    BmpWindow_Transfer(work->win[1]);
    if (work->stream != NULL) {
        PrintStream_Delete(work->stream);
    }
    work->stream = NULL;
    if (work->stringBuffer != NULL) {
        GFL_StringBufFree(work->stringBuffer);
    }
    work->stringBuffer = NULL;
}

// Prints the type and name of a ball's Pokémon on the sub screen
static void PokemonSelectText_PrintType(PokemonSelectWork *work, s32 ball) {
    BmpWindow *win = work->win[2];
    BOOL *done = &work->windowDone[2];
    u16 y = 0;
    WordSet *wordSet;
    StringBuf *src;
    StringBuf *str;
    u16 height;
    u16 windowHeight;

    wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
    src = GFL_MessageDataLoadStringBufferNew(work->messageData, sPokemonSelectTypeMessages[ball]);
    str = GFL_StringBufCreate(64, work->heapId);
    WordSet_LoadSpeciesName(wordSet, 1, sPokemonSelectSpecies[ball]);
    GFL_WordSetFormatStringBuffer(wordSet, str, src);
    GFL_StringBufFree(src);
    GFL_WordSetSystemFree(wordSet);
    GFL_BitmapFill(BmpWindow_GetBitmap(win), 0);
    // The widths are read and not used: the text is centered vertically only
    GFL_FontGetBlockWidth(str, work->font, 0);
    height = GFL_FontGetBlockHeight(str, work->font);
    GFL_BitmapGetWidth(BmpWindow_GetBitmap(win));
    windowHeight = GFL_BitmapGetHeight(BmpWindow_GetBitmap(win));
    if (windowHeight > height) {
        y = (windowHeight - height) / 2;
    }
    PrintQueue_PrintColor(work->printQueue, BmpWindow_GetBitmap(win), 0, y, str, work->font, PRINT_COLOR(15, 2, 0));
    GFL_StringBufFree(str);
    *done = FALSE;
    PokemonSelectText_Flush(work);
}

static void PokemonSelectText_ClearType(PokemonSelectWork *work) {
    GFL_BitmapFill(BmpWindow_GetBitmap(work->win[2]), 0);
    BmpWindow_Transfer(work->win[2]);
}

static void PokemonSelectMenu_InitResource(PokemonSelectWork *work) {
    work->menuResource = AppTaskMenuResource_Create(2, 11, work->font, work->printQueue, work->heapId);
}

static void PokemonSelectMenu_FreeResource(PokemonSelectWork *work) {
    AppTaskMenuResource_Free(work->menuResource);
}

// The button that confirms a ball picked by touch
static void PokemonSelectButton_Create(PokemonSelectWork *work) {
    AppTaskMenuItem item;

    item.str = GFL_MessageDataLoadStringBufferNew(work->messageData, AspertiaCity_Text_PickOne);
    item.color = PRINT_COLOR(14, 15, 3);
    item.type = 0;
    work->button = AppTaskMenuWindow_Create(work->menuResource, &item, 9, 21, 14, work->heapId);
    GFL_StringBufFree(item.str);
}

static void PokemonSelectButton_Free(PokemonSelectWork *work) {
    AppTaskMenuWindow_Free(work->button);
}

static void PokemonSelectButton_Update(PokemonSelectWork *work) {
    AppTaskMenuWindow_Update(work->button);
}

static void PokemonSelectButton_Decide(PokemonSelectWork *work) {
    AppTaskMenuWindow_SetActive(work->button, TRUE);
    AppTaskMenuWindow_SetFlashing(work->button, TRUE);
}

static BOOL PokemonSelectButton_IsFlashFinished(PokemonSelectWork *work) {
    return AppTaskMenuWindow_IsFlashFinished(work->button);
}

static void PokemonSelectYesNo_Create(PokemonSelectWork *work) {
    AppTaskMenuInit init;
    AppTaskMenuItem items[2];
    u32 i;

    for (i = 0; i < NELEMS(items); i++) {
        items[i].str = GFL_MessageDataLoadStringBufferNew(work->messageData, AspertiaCity_Text_Yes + i);
        items[i].color = PRINT_COLOR(14, 15, 3);
        u32 type = 0;

        if (i != 0) {
            type = APP_TASKMENU_ITEM_RETURN;
        }
        items[i].type = type;
    }
    init.heapId = work->heapId;
    init.itemCount = NELEMS(items);
    init.items = items;
    init.positionType = APP_TASKMENU_POSITION_BOTTOM_RIGHT;
    init.x = 32;
    init.y = 17;
    init.width = 9;
    init.height = 3;
    work->yesNumber = AppTaskMenu_Create(&init, work->menuResource);
    for (i = 0; i < NELEMS(items); i++) {
        GFL_StringBufFree(items[i].str);
    }
}

static void PokemonSelectYesNo_Free(PokemonSelectWork *work) {
    AppTaskMenu_Free(work->yesNumber);
}

static void PokemonSelectYesNo_Update(PokemonSelectWork *work) {
    AppTaskMenu_Update(work->yesNumber);
}

static BOOL PokemonSelectYesNo_IsFlashFinished(PokemonSelectWork *work) {
    return AppTaskMenu_IsFlashFinished(work->yesNumber);
}

static BOOL PokemonSelectYesNo_IsYes(PokemonSelectWork *work) {
    if (AppTaskMenu_GetCursorPosition(work->yesNumber) == 0) {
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

static void PokemonSelectPokemonPalette_Load(PokemonSelectWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_PSEL, work->heapId);
    u8 i;

    for (i = 0; i < POKEMON_SELECT_POKEMON_COUNT; i++) {
        NNSG2dPaletteData *palette;
        void *normal;
        void *dark;

        normal = GFL_G2DIOReadNCLRArc(arc, sPokemonSelectPokemonFiles[i].pltt, &palette, work->heapId);
        MI_CpuCopy8(palette->pRawData, work->pokemon[i].paletteNormal, sizeof(work->pokemon[i].paletteNormal));
        GFL_HeapFree(normal);
        dark = GFL_G2DIOReadNCLRArc(arc, sPokemonSelectPokemonFiles[i].plttDark, &palette, work->heapId);
        MI_CpuCopy8(palette->pRawData, work->pokemon[i].paletteDark, sizeof(work->pokemon[i].paletteDark));
        GFL_HeapFree(dark);
    }
    GFL_ArcToolFree(arc);

    for (i = 0; i < POKEMON_SELECT_POKEMON_COUNT; i++) {
        work->pokemon[i].paletteState = POKEMON_SELECT_PALETTE_DARK;
        work->pokemon[i].paletteStep = 16;
    }
    for (i = 0; i < POKEMON_SELECT_POKEMON_COUNT; i++) {
        MI_CpuCopy8(work->pokemon[i].paletteDark, work->pokemon[i].paletteNow, sizeof(work->pokemon[i].paletteNow));
        NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_OBJ_PLTT_SUB, sPokemonSelectPokemonPaletteSlots[i] * 0x20,
                                           work->pokemon[i].paletteNow, sizeof(work->pokemon[i].paletteNow));
    }
}

static void PokemonSelectPokemonPalette_Free(PokemonSelectWork *work) {
}

static void PokemonSelectPokemonPalette_Update(PokemonSelectWork *work) {
    u8 i;
    u8 j;

    for (i = 0; i < POKEMON_SELECT_POKEMON_COUNT; i++) {
        BOOL changed = FALSE;

        switch (work->pokemon[i].paletteState) {
        case POKEMON_SELECT_PALETTE_TO_DARK:
            if (work->pokemon[i].paletteStep == 16) {
                work->pokemon[i].paletteState = POKEMON_SELECT_PALETTE_DARK;
            } else {
                // The step is overwritten, so the palette darkens at once
                work->pokemon[i].paletteStep++;
                work->pokemon[i].paletteStep = 16;
                changed = TRUE;
            }
            break;
        case POKEMON_SELECT_PALETTE_TO_NORMAL:
            if (work->pokemon[i].paletteStep == 0) {
                work->pokemon[i].paletteState = POKEMON_SELECT_PALETTE_NORMAL;
            } else {
                work->pokemon[i].paletteStep--;
                changed = TRUE;
            }
            break;
        }
        if (changed) {
            if (work->pokemon[i].paletteState == POKEMON_SELECT_PALETTE_TO_DARK ||
                work->pokemon[i].paletteState == POKEMON_SELECT_PALETTE_TO_NORMAL) {
                for (j = 0; j < 16; j++) {
                    u16 step = work->pokemon[i].paletteStep;
                    u16 from = work->pokemon[i].paletteNormal[j];
                    u16 to = work->pokemon[i].paletteDark[j];
                    u16 fromR, fromG, fromB;
                    u16 toR, toG, toB;
                    u16 r, g, b;

                    PokemonSelect_SplitColor(from, &fromR, &fromG, &fromB);
                    PokemonSelect_SplitColor(to, &toR, &toG, &toB);
                    r = POKEMON_SELECT_BLEND(fromR, toR, step);
                    g = POKEMON_SELECT_BLEND(fromG, toG, step);
                    b = POKEMON_SELECT_BLEND(fromB, toB, step);
                    work->pokemon[i].paletteNow[j] = r | (g << 5) | (b << 10);
                }
            }
            NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_OBJ_PLTT_SUB, sPokemonSelectPokemonPaletteSlots[i] * 0x20,
                                               work->pokemon[i].paletteNow, sizeof(work->pokemon[i].paletteNow));
        }
    }
}

static void PokemonSelectBGPalette_Load(PokemonSelectWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_PSEL, work->heapId);
    u8 i;

    for (i = 0; i < 4; i++) {
        NNSG2dPaletteData *palette;
        void *file = GFL_G2DIOReadNCLRArc(arc, sPokemonSelectBGPaletteFiles[i], &palette, work->heapId);

        MI_CpuCopy8(&((u16 *)palette->pRawData)[0x80], work->bgPalette[i], sizeof(work->bgPalette[i]));
        GFL_HeapFree(file);
    }
    GFL_ArcToolFree(arc);
    work->bgPaletteActive = FALSE;
    work->bgPaletteStep = 16;
    work->bgPaletteTarget = 3;
    MI_CpuCopy8(work->bgPalette[3], work->bgPaletteNow, sizeof(work->bgPaletteNow));
    NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_BG_PLTT_SUB, 0x100, work->bgPaletteNow,
                                       sizeof(work->bgPaletteNow));
}

static void PokemonSelectBGPalette_Free(PokemonSelectWork *work) {
}

static void PokemonSelectBGPalette_Update(PokemonSelectWork *work) {
    BOOL changed = FALSE;
    u8 i;

    if (work->bgPaletteActive == TRUE) {
        if (work->bgPaletteStep == 16) {
            work->bgPaletteActive = FALSE;
        } else {
            work->bgPaletteStep++;
            changed = TRUE;
        }
        if (changed) {
            for (i = 0; i < 0x80; i++) {
                u8 step = work->bgPaletteStep;
                u16 from = work->bgPaletteFrom[i];
                u16 to = work->bgPalette[work->bgPaletteTarget][i];
                u16 fromR, fromG, fromB;
                u16 toR, toG, toB;
                u16 r, g, b;

                PokemonSelect_SplitColor(from, &fromR, &fromG, &fromB);
                PokemonSelect_SplitColor(to, &toR, &toG, &toB);
                r = POKEMON_SELECT_BLEND(fromR, toR, step);
                g = POKEMON_SELECT_BLEND(fromG, toG, step);
                b = POKEMON_SELECT_BLEND(fromB, toB, step);
                work->bgPaletteNow[i] = r | (g << 5) | (b << 10);
            }
            NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_BG_PLTT_SUB, 0x100, work->bgPaletteNow,
                                               sizeof(work->bgPaletteNow));
        }
    }
}

static void PokemonSelectPalette_Load(PokemonSelectWork *work) {
    PokemonSelectPokemonPalette_Load(work);
    PokemonSelectBGPalette_Load(work);
}

static void PokemonSelectPalette_Free(PokemonSelectWork *work) {
    PokemonSelectPokemonPalette_Free(work);
    PokemonSelectBGPalette_Free(work);
}

static void PokemonSelectPalette_Update(PokemonSelectWork *work) {
    PokemonSelectPokemonPalette_Update(work);
    PokemonSelectBGPalette_Update(work);
}

// Fades a Pokémon's palette to its own colors (POKEMON_SELECT_PALETTE_NORMAL) or to the dark ones
// (POKEMON_SELECT_PALETTE_DARK)
static void PokemonSelectPokemonPalette_Request(PokemonSelectWork *work, u8 pokemon, u32 state) {
    switch (state) {
    case POKEMON_SELECT_PALETTE_NORMAL:
        if (work->pokemon[pokemon].paletteState != POKEMON_SELECT_PALETTE_NORMAL) {
            work->pokemon[pokemon].paletteState = POKEMON_SELECT_PALETTE_TO_NORMAL;
        }
        break;
    case POKEMON_SELECT_PALETTE_DARK:
        if (work->pokemon[pokemon].paletteState != POKEMON_SELECT_PALETTE_DARK) {
            work->pokemon[pokemon].paletteState = POKEMON_SELECT_PALETTE_TO_DARK;
        }
        break;
    }
}

// Fades the sub screen's BG palette from what it shows to another one
static void PokemonSelectBGPalette_SetTarget(PokemonSelectWork *work, u8 target) {
    if (work->bgPaletteTarget != target) {
        work->bgPaletteActive = TRUE;
        work->bgPaletteStep = 0;
        work->bgPaletteTarget = target;
        MI_CpuCopy8(work->bgPaletteNow, work->bgPaletteFrom, sizeof(work->bgPaletteFrom));
    }
}

static s32 PokemonSelectSequence_Start(PokemonSelectWork *work, s32 *step) {
    return POKEMON_SELECT_SEQUENCE_INIT;
}

static s32 PokemonSelectSequence_Init(PokemonSelectWork *work, s32 *step) {
    work->graphic = PokemonSelectGraphic_Create(1, work->heapId);
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, work->heapId);
    work->printQueue = PrintQueue_CreateDefault(work->heapId);
    GFL_BGSystemSetBGPriority(0, 2);
    GFL_BGSystemSetBGPriority(3, 3);
    GFL_BGSystemSetBGPriority(1, 1);
    GFL_BGSystemSetBGPriority(2, 0);
    GFL_BGSystemSetBGPriority(4, 3);
    GFL_BGSystemSetBGPriority(5, 2);
    GFL_BGSystemSetBGPriority(6, 1);
    GFL_BGSystemSetBGPriority(7, 0);
    work->vblankTask = GFL_VBlankTCBAdd(PokemonSelect_VBlank, work, 1);
    work->bgRequest = 0;
    PokemonSelect3D_Init(work);
    PokemonSelectBand_Init(work);
    PokemonSelectText_Init(work);
    PokemonSelectMenu_InitResource(work);
    return POKEMON_SELECT_SEQUENCE_LOAD;
}

static s32 PokemonSelectSequence_Load(PokemonSelectWork *work, s32 *step) {
    GFL_BGSystemSetDisplayLayout(0);
    GFL_BGSystemResetStdPalette(0, GX_RGB(0, 0, 0));
    GFL_BGSystemResetStdPalette(4, GX_RGB(0, 0, 0));
    PokemonSelect3D_Load(work);
    PokemonSelectPokemon_Load(work);
    PokemonSelectCursor_Load(work);
    PokemonSelectBand_LoadScreens(work);
    PokemonSelectSubBG_Load(work);
    PokemonSelectPalette_Load(work);
    work->bgRequest |= POKEMON_SELECT_BG_REQUEST_MAIN_OFF;
    work->bgRequest |= POKEMON_SELECT_BG_REQUEST_SUB_OFF;
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1, 0x3f, 8, 8);
    G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_PLANEMASK_BG2, 0x3f, 8, 8);
    work->frame = 0;
    return POKEMON_SELECT_SEQUENCE_FADE_IN;
}

enum {
    POKEMON_SELECT_FADE_IN_STEP_START,
    POKEMON_SELECT_FADE_IN_STEP_WAIT,
};

static s32 PokemonSelectSequence_FadeIn(PokemonSelectWork *work, s32 *step) {
    if (work->frame >= 16) {
        PokemonSelect3D_UpdateIntro(work);
    }
    PokemonSelectBall_Update(work);
    PokemonSelectPokemon_Update(work);
    PokemonSelectPalette_Update(work);
    switch (*step) {
    case POKEMON_SELECT_FADE_IN_STEP_START:
        GFL_FadeSet(FADE_ENGINE_A_WHITE, 16, 0, 2);
        (*step)++;
        break;
    case POKEMON_SELECT_FADE_IN_STEP_WAIT:
        if (!GFL_FadeIsRunning()) {
            work->frame = 0;
            return POKEMON_SELECT_SEQUENCE_MAIN;
        }
        break;
    }
    work->frame++;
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

static s32 PokemonSelectSequence_Main(PokemonSelectWork *work, s32 *step) {
    // Set when the Pokémon at the front changes, to clear its name
    BOOL changed = FALSE;

    PokemonSelectBall_Update(work);
    PokemonSelectPokemon_Update(work);
    PokemonSelectPokemon_UpdateFadeIn(work);
    PokemonSelectPalette_Update(work);
    switch (*step) {
    case POKEMON_SELECT_MAIN_STEP_INTRO:
        PokemonSelect3D_UpdateIntro(work);
        if (work->introFrame == POKEMON_SELECT_INTRO_FLASH_FRAME) {
            GFL_SoundSEPlay(SEQ_SE_SW_BELLBOX_01);
            GFL_SoundSEPlay(SEQ_SE_SW_BELLBOX_02);
            GFL_FadeSet(FADE_ENGINE_B_WHITE, 16, 0, 2);
        } else if (work->introFrame == POKEMON_SELECT_INTRO_SE_FRAME) {
            GFL_SoundSEPlay(SEQ_SE_SW_BELLBOX_03);
        }
        if (work->introFrame == POKEMON_SELECT_INTRO_BALLS_FRAME) {
            s32 i;

            for (i = 1; i <= 3; i++) {
                work->objs[i].draw = TRUE;
            }
        } else if (work->introFrame == POKEMON_SELECT_INTRO_FRAMES) {
            *step = POKEMON_SELECT_MAIN_STEP_INTRO_FADE;
        }
        break;
    case POKEMON_SELECT_MAIN_STEP_INTRO_FADE:
        if (GFL_FadeIsRunning() == TRUE) {
            return POKEMON_SELECT_SEQUENCE_MAIN;
        }
        work->bgRequest |= POKEMON_SELECT_BG_REQUEST_MAIN_ON;
        PokemonSelectText_StartStream(work, AspertiaCity_Text_ChoosePokemon);
        *step = POKEMON_SELECT_MAIN_STEP_WAIT_TEXT;
        PokemonSelectPokemon_StartFadeIn(work);
        break;
    case POKEMON_SELECT_MAIN_STEP_WAIT_TEXT:
        if (PokemonSelectText_UpdateStream(work) && PokemonSelectPokemon_IsFadeInDone(work)) {
            *step = POKEMON_SELECT_MAIN_STEP_START_CHOICE;
            work->touchMode = TRUE;
        }
        break;
    case POKEMON_SELECT_MAIN_STEP_START_CHOICE:
        if (!work->touchMode) {
            if (work->choice == POKEMON_SELECT_CHOICE_NONE) {
                changed = TRUE;
                work->choice = 1;
            }
            PokemonSelectCursor_Show(work, TRUE);
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            PokemonSelectCursor_Move(work);
            PokemonSelectBall_Select(work, work->choice);
            PokemonSelectPokemon_Select(work, work->choice);
            PokemonSelectBGPalette_SetTarget(work, POKEMON_SELECT_BG_PALETTE_OF(work->choice));
        } else {
            PokemonSelectCursor_Show(work, FALSE);
            PokemonSelectBall_Select(work, POKEMON_SELECT_CHOICE_NONE);
            PokemonSelectPokemon_Select(work, POKEMON_SELECT_CHOICE_NONE);
            PokemonSelectBGPalette_SetTarget(work, 3);
            changed = TRUE;
        }
        *step = POKEMON_SELECT_MAIN_STEP_CHOOSE;
        break;
    case POKEMON_SELECT_MAIN_STEP_CHOOSE:
        if (!work->touchMode) {
            if (GCTX_HIDGetPressedKeys()) {
                BOOL moved = FALSE;

                if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
                    GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                    PokemonSelectCursor_Show(work, FALSE);
                    *step = POKEMON_SELECT_MAIN_STEP_ASK;
                } else if (GCTX_HIDGetPressedKeys() & PAD_KEY_LEFT) {
                    if (work->choice > 0) {
                        work->choice--;
                        moved = TRUE;
                    }
                } else if (GCTX_HIDGetPressedKeys() & PAD_KEY_RIGHT) {
                    if (work->choice < 2) {
                        work->choice++;
                        moved = TRUE;
                    }
                }
                if (moved) {
                    GFL_SoundSEPlay(SEQ_SE_SELECT1);
                    PokemonSelectCursor_Move(work);
                    PokemonSelectBall_Select(work, work->choice);
                    PokemonSelectPokemon_Select(work, work->choice);
                    PokemonSelectBGPalette_SetTarget(work, POKEMON_SELECT_BG_PALETTE_OF(work->choice));
                    changed = TRUE;
                }
            } else if (GFL_HIDIsTouchPressed()) {
                s32 hit = GFL_HIDGetTouchPressedRect(sPokemonSelectTouchRects);

                if (hit >= 0 && hit <= 2) {
                    if (work->choice != hit) {
                        changed = TRUE;
                    }
                    GFL_SoundSEPlay(SEQ_SE_SELECT1);
                    PokemonSelectCursor_Show(work, FALSE);
                    work->choice = hit;
                    PokemonSelectBall_Select(work, hit);
                    PokemonSelectPokemon_Select(work, work->choice);
                    PokemonSelectBGPalette_SetTarget(work, POKEMON_SELECT_BG_PALETTE_OF(work->choice));
                    work->touchMode = TRUE;
                    *step = POKEMON_SELECT_MAIN_STEP_SHOW_BUTTON;
                }
            }
        } else {
            if (GCTX_HIDGetPressedKeys()) {
                work->touchMode = FALSE;
                *step = POKEMON_SELECT_MAIN_STEP_START_CHOICE;
            } else if (GFL_HIDIsTouchPressed()) {
                s32 hit = GFL_HIDGetTouchPressedRect(sPokemonSelectTouchRects);

                if (hit >= 0 && hit <= 2) {
                    GFL_SoundSEPlay(SEQ_SE_SELECT1);
                    work->choice = hit;
                    PokemonSelectBall_Select(work, hit);
                    PokemonSelectPokemon_Select(work, work->choice);
                    PokemonSelectBGPalette_SetTarget(work, POKEMON_SELECT_BG_PALETTE_OF(work->choice));
                    changed = TRUE;
                    *step = POKEMON_SELECT_MAIN_STEP_SHOW_BUTTON;
                }
            }
        }
        break;
    case POKEMON_SELECT_MAIN_STEP_SHOW_BUTTON:
        PokemonSelectButton_Create(work);
        *step = POKEMON_SELECT_MAIN_STEP_CHOOSE_BUTTON;
        break;
    case POKEMON_SELECT_MAIN_STEP_CHOOSE_BUTTON:
        PokemonSelectButton_Update(work);
        if (GCTX_HIDGetPressedKeys()) {
            work->touchMode = FALSE;
            if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                PokemonSelectButton_Decide(work);
                *step = POKEMON_SELECT_MAIN_STEP_BUTTON_FLASH;
            } else {
                PokemonSelectButton_Free(work);
                GFL_BGSystemQueueScriptLoad(2);
                *step = POKEMON_SELECT_MAIN_STEP_START_CHOICE;
            }
        } else if (GFL_HIDIsTouchPressed()) {
            s32 hit = GFL_HIDGetTouchPressedRect(sPokemonSelectTouchRects);

            if (hit == POKEMON_SELECT_TOUCH_BUTTON) {
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                PokemonSelectButton_Decide(work);
                *step = POKEMON_SELECT_MAIN_STEP_BUTTON_FLASH;
            } else if (hit >= 0 && hit <= 2) {
                if (work->choice != hit) {
                    GFL_SoundSEPlay(SEQ_SE_SELECT1);
                    work->choice = hit;
                    PokemonSelectBall_Select(work, hit);
                    PokemonSelectPokemon_Select(work, work->choice);
                    PokemonSelectBGPalette_SetTarget(work, POKEMON_SELECT_BG_PALETTE_OF(work->choice));
                    changed = TRUE;
                }
            }
        }
        break;
    case POKEMON_SELECT_MAIN_STEP_BUTTON_FLASH:
        PokemonSelectButton_Update(work);
        if (PokemonSelectButton_IsFlashFinished(work)) {
            PokemonSelectButton_Free(work);
            GFL_BGSystemQueueScriptLoad(2);
            *step = POKEMON_SELECT_MAIN_STEP_ASK;
        }
        break;
    case POKEMON_SELECT_MAIN_STEP_ASK:
        PokemonSelectText_StartStream(work, AspertiaCity_Text_PokemonWant);
        PokemonSelectCamera_StartZoom(work, work->choice, FALSE);
        *step = POKEMON_SELECT_MAIN_STEP_ASK_ZOOM;
        break;
    case POKEMON_SELECT_MAIN_STEP_ASK_ZOOM:
        PokemonSelectCamera_UpdateZoom(work);
        if (PokemonSelectText_UpdateStream(work) && PokemonSelectCamera_IsZoomDone(work)) {
            *step = POKEMON_SELECT_MAIN_STEP_OPEN_YES_NUMBER;
        }
        break;
    case POKEMON_SELECT_MAIN_STEP_OPEN_YES_NUMBER:
        GCTX_HIDSetUsingTouch(work->touchMode);
        PokemonSelectYesNo_Create(work);
        *step = POKEMON_SELECT_MAIN_STEP_YES_NUMBER;
        break;
    case POKEMON_SELECT_MAIN_STEP_YES_NUMBER:
        PokemonSelectYesNo_Update(work);
        if (PokemonSelectYesNo_IsFlashFinished(work)) {
            BOOL yes = PokemonSelectYesNo_IsYes(work);

            PokemonSelectYesNo_Free(work);
            work->touchMode = GCTX_HIDIsUsingTouch();
            if (yes) {
                work->bgRequest |= POKEMON_SELECT_BG_REQUEST_MAIN_OFF;
                PokemonSelectText_ClearStream(work);
                *step = POKEMON_SELECT_MAIN_STEP_DECIDE;
            } else {
                PokemonSelectText_StartStream(work, AspertiaCity_Text_ChoosePokemon);
                *step = POKEMON_SELECT_MAIN_STEP_ZOOM_OUT;
            }
        }
        break;
    case POKEMON_SELECT_MAIN_STEP_ZOOM_OUT:
        PokemonSelectCamera_StartZoom(work, work->choice, TRUE);
        *step = POKEMON_SELECT_MAIN_STEP_ZOOM_OUT_WAIT;
        break;
    case POKEMON_SELECT_MAIN_STEP_ZOOM_OUT_WAIT:
        PokemonSelectCamera_UpdateZoom(work);
        if (PokemonSelectCamera_IsZoomDone(work)) {
            *step = POKEMON_SELECT_MAIN_STEP_START_CHOICE;
        }
        break;
    case POKEMON_SELECT_MAIN_STEP_DECIDE:
        PokemonSelectCamera_StartDecide(work, work->choice);
        GFL_SoundSEPlay(SEQ_SE_SDEMO_03);
        *step = POKEMON_SELECT_MAIN_STEP_DECIDE_WAIT;
        break;
    case POKEMON_SELECT_MAIN_STEP_DECIDE_WAIT:
        PokemonSelectCamera_UpdateDecide(work);
        if (work->cameraFrame == sPokemonSelectCameraFrames[work->cameraBall].fadeOut - 2) {
            *step = POKEMON_SELECT_MAIN_STEP_END;
        }
        break;
    case POKEMON_SELECT_MAIN_STEP_END:
        PokemonSelectCamera_UpdateDecide(work);
        work->frame = 0;
        return POKEMON_SELECT_SEQUENCE_FADE_OUT;
    }

    if (changed) {
        work->bgRequest |= POKEMON_SELECT_BG_REQUEST_SUB_OFF;
        PokemonSelectText_ClearType(work);
    } else if (work->pokemonArrived) {
        work->bgRequest |= POKEMON_SELECT_BG_REQUEST_SUB_ON;
        PokemonSelectText_PrintType(work, work->choice);
        PokemonVoice_Play(sPokemonSelectSpecies[work->choice], 0, 64, FALSE, 0, 0, FALSE, NULL);
    }
    work->pokemonArrived = FALSE;
    work->frame++;
    return POKEMON_SELECT_SEQUENCE_MAIN;
}

enum {
    POKEMON_SELECT_FADE_OUT_STEP_START,
    POKEMON_SELECT_FADE_OUT_STEP_WAIT,
};

static s32 PokemonSelectSequence_FadeOut(PokemonSelectWork *work, s32 *step) {
    PokemonSelectCamera_UpdateDecide(work);
    PokemonSelectBall_Update(work);
    PokemonSelectPokemon_Update(work);
    PokemonSelectPalette_Update(work);
    switch (*step) {
    case POKEMON_SELECT_FADE_OUT_STEP_START:
        GFL_FadeSet(FADE_ENGINE_A_WHITE | FADE_ENGINE_B_WHITE, 0, 16, 2);
        (*step)++;
        break;
    case POKEMON_SELECT_FADE_OUT_STEP_WAIT:
        if (!GFL_FadeIsRunning()) {
            work->frame = 0;
            return POKEMON_SELECT_SEQUENCE_UNLOAD;
        }
        break;
    }
    work->frame++;
    return POKEMON_SELECT_SEQUENCE_FADE_OUT;
}

static s32 PokemonSelectSequence_Unload(PokemonSelectWork *work, s32 *step) {
    G2_BlendNone();
    G2S_BlendNone();
    PokemonSelectPalette_Free(work);
    PokemonSelectSubBG_Unload(work);
    PokemonSelectBand_ClearScreens(work);
    PokemonSelectCursor_Unload(work);
    PokemonSelectPokemon_Unload(work);
    PokemonSelect3D_Unload(work);
    work->frame = 0;
    return POKEMON_SELECT_SEQUENCE_FREE;
}

static s32 PokemonSelectSequence_Free(PokemonSelectWork *work, s32 *step) {
    PokemonSelectMenu_FreeResource(work);
    PokemonSelectText_Free(work);
    PokemonSelectBand_Free(work);
    PokemonSelect3D_Free(work);
    GFL_TCBRemove(work->vblankTask);
    PrintQueue_Clear(work->printQueue);
    PrintQueue_Free(work->printQueue);
    GFL_FontFree(work->font);
    PokemonSelectGraphic_Free(work->graphic);
    return POKEMON_SELECT_SEQUENCE_END;
}

static s32 PokemonSelectSequence_End(PokemonSelectWork *work, s32 *step) {
    return POKEMON_SELECT_SEQUENCE_END;
}
