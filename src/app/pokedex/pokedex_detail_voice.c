// The ROM names this file zukan_detail_voice.c.
#include "types.h"
#include "app/pokedex/pokedex_detail.h"
#include "constants/arc.h"
#include "constants/species.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nitro/math.h"
#include "nitro/os.h"
#include "pml/pml_pokemon_graphic.h"
#include "pml/pml_species_names.h"
#include "system/game/game_data.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_print_system.h"

// The detail screen's cry page, pokedex_detail_voice.c, zukan_detail_voice.c by the ROM's own string: the Pokémon on
// the top screen, which stretches while its cry plays, with the cry's length and its wave scrolling by on the touch
// screen

enum {
    VOICE_SEQUENCE_INIT,
    VOICE_SEQUENCE_FADE_IN,
    VOICE_SEQUENCE_START_PALFADE,
    VOICE_SEQUENCE_WAIT_FADE_IN,
    VOICE_SEQUENCE_MAIN,
    VOICE_SEQUENCE_WAIT_FADE_OUT,
    VOICE_SEQUENCE_FADE_OUT,
    VOICE_SEQUENCE_EXIT,
};

// How the page ends
enum {
    VOICE_EXIT_NONE,
    VOICE_EXIT_PAGE,
    VOICE_EXIT_SCREEN,
};

// The background music fades out while the page is shown, so that the cries can be heard
enum {
    BGM_PLAYING,
    BGM_FADING_OUT,
    BGM_PAUSED,
    BGM_RESTORED,
};

// The Pokémon stretches up as its cry starts and back down once it ends
enum {
    STRETCH_NONE,
    STRETCH_GROWING,
    STRETCH_GROWN,
    STRETCH_SHRINKING,
};

// The resources of the actors, for each screen
enum {
    RESOURCE_MAIN_CHARS,
    RESOURCE_MAIN_PALETTE,
    RESOURCE_MAIN_CELL_ANIMS,
    RESOURCE_SUB_CHARS,
    RESOURCE_SUB_PALETTE,
    RESOURCE_SUB_CELL_ANIMS,
    RESOURCE_COUNT,
};

// The four digits of the time the cry has played, its point and its unit, and an animated icon on the top screen
#define ACTOR_COUNT 7
#define DIGIT_COUNT 4
#define ACTOR_ICON 6

// The longest length shown, 9.99 seconds
#define TIME_MAX 9990

// The cry's wave, drawn a column for every sample's half frame into a bitmap, and scrolled into a window of 31 by 15
// tiles of BG 3 two columns a frame
#define WAVE_BG 3
#define WAVE_WINDOW_WIDTH 31
#define WAVE_WINDOW_HEIGHT 15
#define WAVE_WIDTH (WAVE_WINDOW_WIDTH * 8)
// How much of the window shows, from its left edge, where the new columns are drawn
#define WAVE_SHOWN_WIDTH (WAVE_WIDTH - 10)
#define WAVE_HEIGHT (WAVE_WINDOW_HEIGHT * 8)
#define WAVE_COLUMNS 960
#define WAVE_STEP 2
// The middle line of the wave and the farthest it reaches either way
#define WAVE_CENTER 55
#define WAVE_COLOR 15

typedef struct {
    u8 x;
    u8 y;
    u8 anim;
    u8 priority;
    u8 bgPriority;
    // RES_*
    u8 chars;
    u8 palette;
    u8 cellAnims;
    u8 surface;
} ActorData;

typedef struct {
    CellActorUnit *unit;
    Font *font;
    PrintQueue *printQueue;
    BmpWindow *nameWindow;
    BOOL nameFlushPending;
    // The wave's window's screen, its scroll within a column and the column at its left edge
    u16 *waveScreen;
    s16 waveScroll;
    s16 waveColumn;
    BOOL waveScreenPending;
    BmpWindow *waveWindow;
    u8 waveWait;
    // The Pokémon whose cry the wave shows
    u16 waveSpecies;
    u16 waveForm;
    // The whole wave, its width in columns, and how many columns of it have scrolled into the window
    GFLBitmap *waveBitmap;
    s16 waveWidth;
    s16 waveShown;
    const s8 *samples;
    // The cry's length in milliseconds
    u32 duration;
    // Two Pokémon, the one shown and the one loaded when the list moves
    u32 pokemonPalettes[2];
    u32 pokemonChars[2];
    u32 pokemonCellAnims[2];
    CellActor *pokemonActors[2];
    int pokemon;
    int stretch;
    u32 voice;
    BOOL playing;
    u64 startTime;
    // The time played in milliseconds, and the time that the digits show
    u16 time;
    u16 shownTime;
    u32 bgChars;
    PokedexDetailBackground *backgroundMain;
    PokedexDetailBackground *backgroundSub;
    u32 resources[RESOURCE_COUNT];
    CellActor *actors[ACTOR_COUNT];
    int bgm;
    TCB *vblankTcb;
    PokedexDetailBlend *blendMain;
    PokedexDetailBlend *blendSub;
    PokedexDetailPaletteFade *paletteFade;
    int exit;
    BOOL inputEnabled;
} PokedexDetailVoiceWork;

// Not referenced: eight bytes and eighteen floats, which may belong to an unused 3D setup
typedef struct {
    u8 unk0[4];
    u16 unk4;
    u16 unk6;
    f32 unk8[6][3];
} PokedexDetailVoiceUnkData;

static BOOL PokedexDetailVoice_Init(PokedexDetailProcSystem *sys, int *seq, void *param, void *work,
                                    PokedexDetailCommon *common);
static BOOL PokedexDetailVoice_Main(PokedexDetailProcSystem *sys, int *seq, void *param, void *work,
                                    PokedexDetailCommon *common);
static BOOL PokedexDetailVoice_Exit(PokedexDetailProcSystem *sys, int *seq, void *param, void *work,
                                    PokedexDetailCommon *common);
static void PokedexDetailVoice_Command(PokedexDetailProcSystem *sys, int *seq, void *param, void *work,
                                       PokedexDetailCommon *common, int command);
static void PokedexDetailVoice_VBlank(TCB *tcb, void *data);
static void PokedexDetailVoice_FadeOutBGM(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                          PokedexDetailCommon *common);
static void PokedexDetailVoice_RestoreBGM(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                          PokedexDetailCommon *common);
static void PokedexDetailVoice_UpdateBGM(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                         PokedexDetailCommon *common);
static void PokedexDetailVoice_CreateActors(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                            PokedexDetailCommon *common);
static void PokedexDetailVoice_FreeActors(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                          PokedexDetailCommon *common);
static void PokedexDetailVoice_SetTimeDigits(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                             PokedexDetailCommon *common, u16 seconds, u16 hundredths);
static void PokedexDetailVoice_CreatePokemon(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                             PokedexDetailCommon *common, int index);
static void PokedexDetailVoice_FreePokemon(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                           PokedexDetailCommon *common, int index);
static void PokedexDetailVoice_UpdateStretch(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                             PokedexDetailCommon *common);
static void PokedexDetailVoice_StartStretch(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                            PokedexDetailCommon *common);
static void PokedexDetailVoice_EndStretch(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                          PokedexDetailCommon *common);
static void PokedexDetailVoice_CreateName(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                          PokedexDetailCommon *common);
static void PokedexDetailVoice_FreeName(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                        PokedexDetailCommon *common);
static void PokedexDetailVoice_PrintName(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                         PokedexDetailCommon *common);
static void PokedexDetailVoice_ClearName(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                         PokedexDetailCommon *common);
static void PokedexDetailVoice_FlushName(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                         PokedexDetailCommon *common);
static void PokedexDetailVoice_CreateTime(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                          PokedexDetailCommon *common);
static void PokedexDetailVoice_FreeTime(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                        PokedexDetailCommon *common);
static void PokedexDetailVoice_PrintTime(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                         PokedexDetailCommon *common, u16 seconds, u16 hundredths);
static void PokedexDetailVoice_ClearTime(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                         PokedexDetailCommon *common);
static void PokedexDetailVoice_UpdateTime(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                          PokedexDetailCommon *common);
static void PokedexDetailVoice_StopVoice(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                         PokedexDetailCommon *common);
static void PokedexDetailVoice_ChangePokemon(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                             PokedexDetailCommon *common);
static void PokedexDetailVoice_CheckInput(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                          PokedexDetailCommon *common);
static void PokedexDetailVoice_CreateWave(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                          PokedexDetailCommon *common);
static void PokedexDetailVoice_FreeWave(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                        PokedexDetailCommon *common);
static void PokedexDetailVoice_UpdateWave(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                          PokedexDetailCommon *common);
static void PokedexDetailVoice_ResetWave(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                         PokedexDetailCommon *common);
static void PokedexDetailVoice_ScrollWave(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                          PokedexDetailCommon *common);
static void PokedexDetailVoice_DrawWave(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                        PokedexDetailCommon *common, u16 species, u16 form);
static void PokedexDetailVoice_LoadWaveScreen(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                              PokedexDetailCommon *common);
static void PokedexDetailVoice_SetActorsOpaque(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                               PokedexDetailCommon *common);
static void PokedexDetailVoice_SetActorsBlended(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                                PokedexDetailCommon *common);

const PokedexDetailProcFuncs POKEDEX_DETAIL_VOICE_PROC_FUNCS = {
    PokedexDetailVoice_Init, PokedexDetailVoice_Main, PokedexDetailVoice_Exit, PokedexDetailVoice_Command, NULL,
};

static const ActorData sPokedexDetailVoiceActors[ACTOR_COUNT] = {
    { 200, 120, 28, 0, 1, RESOURCE_MAIN_CHARS, RESOURCE_MAIN_PALETTE, RESOURCE_MAIN_CELL_ANIMS,
      CELL_ACTOR_SURFACE_MAIN },
    { 208, 120, 28, 0, 1, RESOURCE_MAIN_CHARS, RESOURCE_MAIN_PALETTE, RESOURCE_MAIN_CELL_ANIMS,
      CELL_ACTOR_SURFACE_MAIN },
    { 224, 120, 28, 0, 1, RESOURCE_MAIN_CHARS, RESOURCE_MAIN_PALETTE, RESOURCE_MAIN_CELL_ANIMS,
      CELL_ACTOR_SURFACE_MAIN },
    { 232, 120, 28, 0, 1, RESOURCE_MAIN_CHARS, RESOURCE_MAIN_PALETTE, RESOURCE_MAIN_CELL_ANIMS,
      CELL_ACTOR_SURFACE_MAIN },
    { 216, 120, 29, 0, 1, RESOURCE_MAIN_CHARS, RESOURCE_MAIN_PALETTE, RESOURCE_MAIN_CELL_ANIMS,
      CELL_ACTOR_SURFACE_MAIN },
    { 240, 120, 30, 0, 1, RESOURCE_MAIN_CHARS, RESOURCE_MAIN_PALETTE, RESOURCE_MAIN_CELL_ANIMS,
      CELL_ACTOR_SURFACE_MAIN },
    { 128, 96, 0, 0, 3, RESOURCE_SUB_CHARS, RESOURCE_SUB_PALETTE, RESOURCE_SUB_CELL_ANIMS, CELL_ACTOR_SURFACE_SUB },
};

const PokedexDetailVoiceUnkData POKEDEX_DETAIL_VOICE_UNK_DATA = {
    { 3, 2, 128, 128 },
    1,
    17,
    {
        { 16.0f, 0.0f, 64.0f },
        { -16.0f, -64.0f, 0.0f },
        { -64.0f, 0.0f, -16.0f },
        { 0.0f, 0.0f, 64.0f },
        { 0.0f, 16.0f, 64.0f },
        { 0.0f, 16.0f, 0.0f },
    },
};

void PokedexDetailVoice_InitParam(PokedexDetailVoiceParam *param, HeapID heapId) {
    param->heapId = heapId;
}

static BOOL PokedexDetailVoice_Init(PokedexDetailProcSystem *sys, int *seq, void *param_, void *data,
                                    PokedexDetailCommon *common) {
    PokedexDetailVoiceParam *param = param_;
    PokedexDetailVoiceWork *work =
        PokedexDetailProcSystem_AllocWork(sys, sizeof(PokedexDetailVoiceWork), param->heapId);
    u8 i;

    MI_CpuFill8(work, 0, sizeof(PokedexDetailVoiceWork));
    work->unit = PokedexDetailGraphic_GetCellActorUnit(PokedexDetailCommon_GetGraphic(common));
    work->font = PokedexDetailCommon_GetFont(common);
    work->printQueue = PokedexDetailCommon_GetPrintQueue(common);
    work->waveScreenPending = FALSE;
    work->playing = FALSE;
    work->time = 0;
    work->shownTime = 1;
    work->bgm = BGM_PLAYING;
    PokedexDetailVoice_FadeOutBGM(param, work, common);
    work->vblankTcb = GFL_VBlankTCBAdd(PokedexDetailVoice_VBlank, work, 1);
    work->blendMain = PokedexDetailBlend_Create(param->heapId);
    work->blendSub = PokedexDetailBlend_Create(param->heapId);
    PokedexDetailBlend_InitPlanes(work->blendMain);
    PokedexDetailBlend_InitPlanes(work->blendSub);
    PokedexDetailBlend_SetOut(0, work->blendMain);
    PokedexDetailBlend_SetOut(1, work->blendSub);
    work->paletteFade = PokedexDetailPaletteFade_Create(param->heapId);
    work->exit = VOICE_EXIT_NONE;
    work->inputEnabled = TRUE;
    for (i = 0; i < 2; i++) {
        work->pokemonActors[i] = NULL;
    }
    work->pokemon = 0;
    return TRUE;
}

static BOOL PokedexDetailVoice_Exit(PokedexDetailProcSystem *sys, int *seq, void *param_, void *data,
                                    PokedexDetailCommon *common) {
    PokedexDetailVoiceParam *param = param_;
    PokedexDetailVoiceWork *work = data;
    u8 i;

    if (PokemonVoice_IsPlayingAny()) {
        PokemonVoice_ReleaseAll();
    }
    PokedexDetailVoice_FreeWave(param, work, common);
    PokedexDetailBackground_Free(work->backgroundSub);
    PokedexDetailBackground_Free(work->backgroundMain);
    PokedexDetail_FreeBG(2, work->bgChars);
    for (i = 0; i < 2; i++) {
        PokedexDetailVoice_FreePokemon(param, work, common, i);
    }
    PokedexDetailVoice_ClearName(param, work, common);
    PokedexDetailVoice_FreeName(param, work, common);
    PokedexDetailVoice_ClearTime(param, work, common);
    PokedexDetailVoice_FreeTime(param, work, common);
    PokedexDetailVoice_FreeActors(param, work, common);
    PokedexDetailPaletteFade_Free(work->paletteFade);
    PokedexDetailBlend_Free(work->blendSub);
    PokedexDetailBlend_Free(work->blendMain);
    if (work->bgm != BGM_RESTORED) {
        PokedexDetailVoice_RestoreBGM(param, work, common);
    }
    GFL_TCBRemove(work->vblankTcb);
    PokedexDetailProcSystem_FreeWork(sys);
    return TRUE;
}

static BOOL PokedexDetailVoice_Main(PokedexDetailProcSystem *sys, int *seq, void *param_, void *data,
                                    PokedexDetailCommon *common) {
    PokedexDetailVoiceParam *param = param_;
    PokedexDetailVoiceWork *work = data;
    PokedexDetailTouchbar *touchbar = PokedexDetailCommon_GetTouchbar(common);
    PokedexDetailHeadbar *headbar = PokedexDetailCommon_GetHeadbar(common);

    switch (*seq) {
    case VOICE_SEQUENCE_INIT: {
        u8 bg;

        *seq = VOICE_SEQUENCE_FADE_IN;
        for (bg = 0; bg <= 7; bg++) {
            if (bg != 1 && bg != 5) {
                GFL_BGSystemMoveBG(bg, BG_MOVE_SET_X, 0);
                GFL_BGSystemMoveBG(bg, BG_MOVE_SET_Y, 0);
                GFL_BGSystemClearBG(bg);
            }
        }
        GFL_BGSystemSetBGPriority(2, 1);
        GFL_BGSystemSetBGPriority(WAVE_BG, 2);
        GFL_BGSystemSetBGPriority(0, 3);
        GFL_BGSystemSetBGPriority(6, 1);
        GFL_BGSystemSetBGPriority(4, 3);
        PokedexDetailVoice_CreateActors(param, work, common);
        PokedexDetailVoice_CreatePokemon(param, work, common, work->pokemon);
        CellActor_SetObjMode(work->pokemonActors[work->pokemon], 1);
        PokedexDetailVoice_CreateName(param, work, common);
        PokedexDetailVoice_PrintName(param, work, common);
        PokedexDetailVoice_CreateTime(param, work, common);
        PokedexDetailVoice_PrintTime(param, work, common, 0, 0);
        work->bgChars = PokedexDetail_LoadBG(FALSE, param->heapId, 2, 1, 0, 5, ARCID_POKEDEX_GRA, 1, 11, 43, 0);
        work->backgroundMain = PokedexDetailBackground_Create(param->heapId, POKEDEX_DETAIL_PAGE_VOICE - 1, 0, 2, 3);
        work->backgroundSub = PokedexDetailBackground_Create(param->heapId, POKEDEX_DETAIL_PAGE_VOICE - 1, 4, 1, 2);
        PokedexDetailVoice_SetTimeDigits(param, work, common, 0, 0);
        PokedexDetailVoice_CreateWave(param, work, common);
        PokedexDetailPaletteFade_ReadPalettes(work->paletteFade);
        PokedexDetailPaletteFade_SetHidden(work->paletteFade);
        break;
    }
    case VOICE_SEQUENCE_FADE_IN:
        *seq = VOICE_SEQUENCE_START_PALFADE;
        PokedexDetailBlend_SetIn(0, work->blendMain);
        PokedexDetailBlend_SetIn(1, work->blendSub);
        PokedexDetailVoice_SetActorsOpaque(param, work, common);
        break;
    case VOICE_SEQUENCE_START_PALFADE:
        *seq = VOICE_SEQUENCE_WAIT_FADE_IN;
        PokedexDetailPaletteFade_StartIn(work->paletteFade);
        if (PokedexDetailTouchbar_GetState(touchbar) != POKEDEX_DETAIL_TOUCHBAR_SHOWN) {
            PokedexDetailTouchbar_SetType(touchbar, POKEDEX_DETAIL_TOUCHBAR_GENERAL, POKEDEX_DETAIL_PAGE_VOICE - 1,
                                          PokedexDetailCommon_GetCount(common) > 1 ? TRUE : FALSE);
            PokedexDetailTouchbar_Appear(touchbar, 0);
        } else {
            PokedexDetailTouchbar_SetPage(touchbar, POKEDEX_DETAIL_PAGE_VOICE - 1);
        }
        PokedexDetailTouchbar_SetActive(touchbar, FALSE);
        PokedexDetailTouchbar_SetCheck(
            touchbar, GameData_IsShortcutRegistered(PokedexDetailCommon_GetGameData(common), SHORTCUT_POKEDEX_VOICE));
        if (PokedexDetailHeadbar_GetState(headbar) != POKEDEX_DETAIL_TOUCHBAR_SHOWN) {
            PokedexDetailHeadbar_SetTitle(headbar, 2);
            PokedexDetailHeadbar_Appear(headbar);
        }
        break;
    case VOICE_SEQUENCE_WAIT_FADE_IN:
        if (!PokedexDetailPaletteFade_IsFading(work->paletteFade) &&
            PokedexDetailTouchbar_GetState(touchbar) == POKEDEX_DETAIL_TOUCHBAR_SHOWN &&
            PokedexDetailHeadbar_GetState(headbar) == POKEDEX_DETAIL_TOUCHBAR_SHOWN) {
            PokedexDetailTouchbar_Unlock(touchbar);
            PokedexDetailTouchbar_SetActive(touchbar, TRUE);
            *seq = VOICE_SEQUENCE_MAIN;
        }
        break;
    case VOICE_SEQUENCE_MAIN:
        if (work->exit != VOICE_EXIT_NONE) {
            *seq = VOICE_SEQUENCE_WAIT_FADE_OUT;
            PokedexDetailPaletteFade_StartOut(work->paletteFade);
            PokedexDetailHeadbar_Disappear(headbar);
            if (work->exit == VOICE_EXIT_SCREEN) {
                PokedexDetailTouchbar_Disappear(touchbar, 0);
            }
            PokedexDetailVoice_RestoreBGM(param, work, common);
        } else {
            PokedexDetailVoice_CheckInput(param, work, common);
        }
        break;
    case VOICE_SEQUENCE_WAIT_FADE_OUT: {
        BOOL done = FALSE;

        if (!PokedexDetailPaletteFade_IsFading(work->paletteFade) &&
            PokedexDetailHeadbar_GetState(headbar) == POKEDEX_DETAIL_TOUCHBAR_HIDDEN) {
            if (work->exit == VOICE_EXIT_SCREEN) {
                if (PokedexDetailTouchbar_GetState(touchbar) == POKEDEX_DETAIL_TOUCHBAR_HIDDEN) {
                    done = TRUE;
                }
            } else {
                done = TRUE;
            }
        }
        if (done) {
            *seq = VOICE_SEQUENCE_FADE_OUT;
        }
        break;
    }
    case VOICE_SEQUENCE_FADE_OUT:
        *seq = VOICE_SEQUENCE_EXIT;
        PokedexDetailVoice_SetActorsBlended(param, work, common);
        PokedexDetailBlend_SetOut(0, work->blendMain);
        PokedexDetailBlend_SetOut(1, work->blendSub);
        break;
    case VOICE_SEQUENCE_EXIT:
        return TRUE;
    }

    if (*seq >= VOICE_SEQUENCE_WAIT_FADE_IN) {
        PokedexDetailVoice_UpdateTime(param, work, common);
        PokedexDetailVoice_UpdateWave(param, work, common);
        PokedexDetailVoice_UpdateStretch(param, work, common);
    }
    if (*seq >= VOICE_SEQUENCE_START_PALFADE) {
        PokedexDetailVoice_FlushName(param, work, common);
        PokedexDetailBackground_Update(work->backgroundMain);
        PokedexDetailBackground_Update(work->backgroundSub);
    }
    PokedexDetailBlend_Update(work->blendMain, work->blendSub);
    PokedexDetailPaletteFade_Update(work->paletteFade);
    PokedexDetailVoice_UpdateBGM(param, work, common);
    return FALSE;
}

static void PokedexDetailVoice_Command(PokedexDetailProcSystem *sys, int *seq, void *param, void *data,
                                       PokedexDetailCommon *common, int command) {
    PokedexDetailVoiceWork *work = data;

    if (work != NULL) {
        PokedexDetailTouchbar *touchbar = PokedexDetailCommon_GetTouchbar(common);
        BOOL unlock = FALSE;

        // Input waits while the bar's icons play their animations
        switch (command) {
        case POKEDEX_DETAIL_COMMAND_CLOSE_TOUCH:
        case POKEDEX_DETAIL_COMMAND_RETURN_TOUCH:
        case POKEDEX_DETAIL_COMMAND_CUR_D_TOUCH:
        case POKEDEX_DETAIL_COMMAND_CUR_U_TOUCH:
        case POKEDEX_DETAIL_COMMAND_CHECK_TOUCH:
        case POKEDEX_DETAIL_COMMAND_INFO_TOUCH:
        case POKEDEX_DETAIL_COMMAND_MAP_TOUCH:
        case POKEDEX_DETAIL_COMMAND_FORM_TOUCH:
            work->inputEnabled = FALSE;
            break;
        }
        switch (command) {
        case POKEDEX_DETAIL_COMMAND_CLOSE:
        case POKEDEX_DETAIL_COMMAND_RETURN:
        case POKEDEX_DETAIL_COMMAND_CUR_D:
        case POKEDEX_DETAIL_COMMAND_CUR_U:
        case POKEDEX_DETAIL_COMMAND_CHECK:
        case POKEDEX_DETAIL_COMMAND_INFO:
        case POKEDEX_DETAIL_COMMAND_MAP:
        case POKEDEX_DETAIL_COMMAND_FORM:
            unlock = TRUE;
            work->inputEnabled = TRUE;
            break;
        }

        switch (command) {
        case POKEDEX_DETAIL_COMMAND_CUR_D_TOUCH: {
            u16 species = PokedexDetailCommon_GetSpecies(common);

            PokedexDetailCommon_GoNext(common);
            if (species != PokedexDetailCommon_GetSpecies(common)) {
                PokedexDetailVoice_ChangePokemon(param, work, common);
            }
            break;
        }
        case POKEDEX_DETAIL_COMMAND_CUR_U_TOUCH: {
            u16 species = PokedexDetailCommon_GetSpecies(common);

            PokedexDetailCommon_GoPrevious(common);
            if (species != PokedexDetailCommon_GetSpecies(common)) {
                PokedexDetailVoice_ChangePokemon(param, work, common);
            }
            break;
        }
        }

        switch (command) {
        case POKEDEX_DETAIL_COMMAND_NONE:
            break;
        case POKEDEX_DETAIL_COMMAND_CLOSE:
        case POKEDEX_DETAIL_COMMAND_RETURN:
            work->exit = VOICE_EXIT_SCREEN;
            break;
        case POKEDEX_DETAIL_COMMAND_INFO:
        case POKEDEX_DETAIL_COMMAND_MAP:
        case POKEDEX_DETAIL_COMMAND_FORM:
            work->exit = VOICE_EXIT_PAGE;
            break;
        case POKEDEX_DETAIL_COMMAND_CUR_D:
            PokedexDetailTouchbar_Unlock(touchbar);
            break;
        case POKEDEX_DETAIL_COMMAND_CUR_U:
            PokedexDetailTouchbar_Unlock(touchbar);
            break;
        case POKEDEX_DETAIL_COMMAND_CHECK:
            GameData_SetKeyItemRegistration(PokedexDetailCommon_GetGameData(common), SHORTCUT_POKEDEX_VOICE,
                                            PokedexDetailTouchbar_GetCheck(touchbar));
            PokedexDetailTouchbar_Unlock(touchbar);
            break;
        default:
            if (unlock) {
                PokedexDetailTouchbar_Unlock(touchbar);
            }
            break;
        }
    }
}

// Scrolls the wave's BG to where its screen was moved to
static void PokedexDetailVoice_VBlank(TCB *tcb, void *data) {
    PokedexDetailVoiceWork *work = data;

    if (work->waveScreenPending) {
        GFL_BGSystemMoveBG(WAVE_BG, BG_MOVE_SET_X, work->waveScroll - 1);
        GFL_BGSystemMoveBG(WAVE_BG, BG_MOVE_SET_Y, 0);
        GFL_BGSystemLoadScript(WAVE_BG);
        work->waveScreenPending = FALSE;
    }
    PokedexDetailPaletteFade_VBlank(work->paletteFade);
}

static void PokedexDetailVoice_FadeOutBGM(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                          PokedexDetailCommon *common) {
    GFL_SoundBGMFadeOut(30);
    work->bgm = BGM_FADING_OUT;
}

static void PokedexDetailVoice_RestoreBGM(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                          PokedexDetailCommon *common) {
    if (work->bgm == BGM_PAUSED) {
        GFL_SoundBGMPop();
        GFL_SoundBGMSetPaused(FALSE);
    }
    GFL_SoundBGMFadeIn(60);
    work->bgm = BGM_RESTORED;
}

// Pauses the music once it has faded out
static void PokedexDetailVoice_UpdateBGM(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                         PokedexDetailCommon *common) {
    if (work->bgm == BGM_FADING_OUT && !GFL_SoundBGMIsFading()) {
        GFL_SoundBGMSetPaused(TRUE);
        GFL_SoundBGMPush();
        work->bgm = BGM_PAUSED;
    }
}

static void PokedexDetailVoice_CreateActors(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                            PokedexDetailCommon *common) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEDEX_GRA, param->heapId);
    CellActorSetup setup;
    u8 i;

    work->resources[RESOURCE_MAIN_PALETTE] =
        CellActorSystem_LoadPlttRange(arc, 3, CELL_ACTOR_VRAM_MAIN, 0, 0, 4, param->heapId);
    work->resources[RESOURCE_MAIN_CHARS] =
        CellActorSystem_LoadChars(arc, 13, FALSE, CELL_ACTOR_VRAM_MAIN, param->heapId);
    work->resources[RESOURCE_MAIN_CELL_ANIMS] = CellActorSystem_LoadCellAnims(arc, 28, 45, param->heapId);
    work->resources[RESOURCE_SUB_PALETTE] =
        CellActorSystem_LoadPlttRange(arc, 8, CELL_ACTOR_VRAM_SUB, 2 * 32, 0, 1, param->heapId);
    work->resources[RESOURCE_SUB_CHARS] = CellActorSystem_LoadChars(arc, 25, FALSE, CELL_ACTOR_VRAM_SUB, param->heapId);
    work->resources[RESOURCE_SUB_CELL_ANIMS] = CellActorSystem_LoadCellAnims(arc, 31, 48, param->heapId);
    GFL_ArcToolFree(arc);

    for (i = 0; i < ACTOR_COUNT; i++) {
        MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
        setup.x = sPokedexDetailVoiceActors[i].x;
        setup.y = sPokedexDetailVoiceActors[i].y;
        setup.sequence = sPokedexDetailVoiceActors[i].anim;
        setup.priority = sPokedexDetailVoiceActors[i].priority;
        setup.bgPriority = sPokedexDetailVoiceActors[i].bgPriority;
        work->actors[i] = CellActor_Create(work->unit, work->resources[sPokedexDetailVoiceActors[i].chars],
                                           work->resources[sPokedexDetailVoiceActors[i].palette],
                                           work->resources[sPokedexDetailVoiceActors[i].cellAnims], &setup,
                                           sPokedexDetailVoiceActors[i].surface, param->heapId);
        CellActor_SetVisible(work->actors[i], TRUE);
        CellActor_SetObjMode(work->actors[i], 1);
    }
    CellActor_SetAutoAnim(work->actors[ACTOR_ICON], TRUE);
}

static void PokedexDetailVoice_FreeActors(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                          PokedexDetailCommon *common) {
    u8 i;

    for (i = 0; i < ACTOR_COUNT; i++) {
        CellActor_Delete(work->actors[i]);
    }
    CellActorSystem_FreePltt(work->resources[RESOURCE_MAIN_PALETTE]);
    CellActorSystem_FreeChars(work->resources[RESOURCE_MAIN_CHARS]);
    CellActorSystem_FreeCellAnims(work->resources[RESOURCE_MAIN_CELL_ANIMS]);
    CellActorSystem_FreePltt(work->resources[RESOURCE_SUB_PALETTE]);
    CellActorSystem_FreeChars(work->resources[RESOURCE_SUB_CHARS]);
    CellActorSystem_FreeCellAnims(work->resources[RESOURCE_SUB_CELL_ANIMS]);
}

// Shows the time on the digits' frames, up to 99.99
static void PokedexDetailVoice_SetTimeDigits(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                             PokedexDetailCommon *common, u16 seconds, u16 hundredths) {
    u8 actors[DIGIT_COUNT] = { 0, 1, 2, 3 };
    u16 digits[DIGIT_COUNT];
    u8 i;

    digits[0] = seconds / 10;
    if (digits[0] > 9) {
        digits[0] = 9;
    }
    digits[1] = seconds % 10;
    digits[2] = hundredths / 10;
    if (digits[2] > 9) {
        digits[2] = 9;
    }
    digits[3] = hundredths % 10;
    for (i = 0; i < DIGIT_COUNT; i++) {
        CellActor_SetAnimFrame(work->actors[actors[i]], digits[i]);
    }
}

// Loads the Pokémon's sprite into one of the two slots, its palette into the palette fade's OBJ palette of the slot
static void PokedexDetailVoice_CreatePokemon(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                             PokedexDetailCommon *common, int index) {
    u16 species = PokedexDetailCommon_GetSpecies(common);
    u32 personality = 0;
    PokemonDexSave *pokedex = GameData_GetPokedex(PokedexDetailCommon_GetGameData(common));
    u32 sex;
    u32 rare;
    u32 form;
    ArcTool *arc;
    CellActorSetupEx setup;

    PokemonDex_GetShownSexRareForm(pokedex, species, &sex, &rare, &form, param->heapId);
    if (species == SPECIES_SPINDA) {
        personality = PokemonDex_GetSpindaPersonality(pokedex, personality);
    }
    arc = MakePokemonGraphicArcHandle(param->heapId);
    work->pokemonChars[index] = PokemonGraphic_LoadCellActorChars(arc, species, form, sex, rare, 0, 0, personality,
                                                                  CELL_ACTOR_VRAM_SUB, param->heapId);
    work->pokemonPalettes[index] = PokemonGraphic_LoadCellActorPalette(arc, species, form, sex, rare, 0, 0,
                                                                       CELL_ACTOR_VRAM_SUB, index * 32, param->heapId);
    work->pokemonCellAnims[index] =
        PokemonGraphic_LoadCellActorCellAnims(species, form, sex, rare, 0, 0, 2, CELL_ACTOR_VRAM_SUB, param->heapId);
    PokedexDetailPaletteFade_LoadPalette(
        work->paletteFade, arc, GetPokemonPaletteDataNumber(GetPokemonGraphicsARCID(), species, form, sex, rare, 0, 0),
        param->heapId, 3, 32, index * 16, 0);
    GFL_ArcToolFree(arc);

    MI_CpuFill8(&setup, 0, sizeof(CellActorSetupEx));
    setup.base.x = 128;
    setup.base.y = 128;
    setup.base.sequence = 0;
    setup.base.priority = 0;
    setup.base.bgPriority = 0;
    setup.affineCenter.x = 0;
    setup.affineCenter.y = 0;
    setup.scaleX = FX32_ONE;
    setup.scaleY = FX32_ONE;
    setup.rotation = 0;
    setup.affineMode = 2;
    work->pokemonActors[index] =
        CellActor_CreateEx(work->unit, work->pokemonChars[index], work->pokemonPalettes[index],
                           work->pokemonCellAnims[index], &setup, CELL_ACTOR_SURFACE_SUB, param->heapId);
    CellActor_SetObjMode(work->pokemonActors[index], 0);
    work->stretch = STRETCH_NONE;
}

static void PokedexDetailVoice_FreePokemon(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                           PokedexDetailCommon *common, int index) {
    if (work->pokemonActors[index] != NULL) {
        CellActor_Delete(work->pokemonActors[index]);
        work->pokemonActors[index] = NULL;
        CellActorSystem_FreePltt(work->pokemonPalettes[index]);
        CellActorSystem_FreeChars(work->pokemonChars[index]);
        CellActorSystem_FreeCellAnims(work->pokemonCellAnims[index]);
    }
}

// Stretches the Pokémon up by a hundredth a frame to 1.1 times its height, or back down, keeping its feet in place
static void PokedexDetailVoice_UpdateStretch(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                             PokedexDetailCommon *common) {
    CellActorPosition pos;
    CellActorScale scale;
    f32 scaleY;

    switch (work->stretch) {
    case STRETCH_NONE:
        break;
    case STRETCH_GROWING:
        CellActor_GetSurfacePosition(work->pokemonActors[work->pokemon], &pos, CELL_ACTOR_SURFACE_SUB);
        CellActor_GetScale(work->pokemonActors[work->pokemon], &scale);
        scaleY = scale.y / (f32)FX32_ONE;
        scaleY += 0.01f;
        if (scaleY >= 1.1f) {
            scaleY = 1.1f;
            work->stretch = STRETCH_GROWN;
        }
        pos.y = 128 - (int)((scaleY - 1.0f) * 96.0f / 2.0f);
        scale.y = FX32_CONST(scaleY);
        CellActor_SetSurfacePosition(work->pokemonActors[work->pokemon], &pos, CELL_ACTOR_SURFACE_SUB);
        CellActor_SetScale(work->pokemonActors[work->pokemon], &scale);
        break;
    case STRETCH_GROWN:
        break;
    case STRETCH_SHRINKING:
        CellActor_GetSurfacePosition(work->pokemonActors[work->pokemon], &pos, CELL_ACTOR_SURFACE_SUB);
        CellActor_GetScale(work->pokemonActors[work->pokemon], &scale);
        scaleY = scale.y / (f32)FX32_ONE;
        scaleY -= 0.01f;
        if (scaleY <= 1.0f) {
            scaleY = 1.0f;
            work->stretch = STRETCH_NONE;
            pos.y = 128;
        } else {
            pos.y = 128 - (int)((scaleY - 1.0f) * 96.0f / 2.0f);
        }
        scale.y = FX32_CONST(scaleY);
        CellActor_SetSurfacePosition(work->pokemonActors[work->pokemon], &pos, CELL_ACTOR_SURFACE_SUB);
        CellActor_SetScale(work->pokemonActors[work->pokemon], &scale);
        break;
    }
}

static void PokedexDetailVoice_StartStretch(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                            PokedexDetailCommon *common) {
    CellActorPosition pos;
    CellActorScale scale;

    pos.x = 128;
    pos.y = 128;
    scale.x = FX32_ONE;
    scale.y = FX32_ONE;
    CellActor_SetSurfacePosition(work->pokemonActors[work->pokemon], &pos, CELL_ACTOR_SURFACE_SUB);
    CellActor_SetScale(work->pokemonActors[work->pokemon], &scale);
    work->stretch = STRETCH_GROWING;
}

static void PokedexDetailVoice_EndStretch(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                          PokedexDetailCommon *common) {
    if (work->stretch == STRETCH_GROWING || work->stretch == STRETCH_GROWN) {
        work->stretch = STRETCH_SHRINKING;
    }
}

static void PokedexDetailVoice_CreateName(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                          PokedexDetailCommon *common) {
    GFL_G2DIOLoadNCLR(ARCID_FONT, 5, PALTYPE_SUB_BG, 0, 0, 0x20, param->heapId);
    work->nameWindow = BmpWindow_CreateDynamic(6, 10, 5, 12, 4, 0, 1);
    work->nameFlushPending = FALSE;
    PokedexDetailVoice_ClearName(param, work, common);
    BmpWindow_FlushChar(work->nameWindow);
}

static void PokedexDetailVoice_FreeName(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                        PokedexDetailCommon *common) {
    work->nameFlushPending = FALSE;
    PrintQueue_Clear(work->printQueue);
    BmpWindow_Free(work->nameWindow);
}

static void PokedexDetailVoice_PrintName(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                         PokedexDetailCommon *common) {
    StringBuf *name =
        GFL_MessageDataLoadStringBufferNew(g_PMLSpeciesNamesResident, PokedexDetailCommon_GetSpecies(common));
    u16 width = GFL_FontGetBlockWidth(name, work->font, 0);
    int windowWidth = GFL_BitmapGetWidth(BmpWindow_GetBitmap(work->nameWindow));
    u16 x = (windowWidth - width) / 2;

    PrintQueue_PrintColor(work->printQueue, BmpWindow_GetBitmap(work->nameWindow), x, 1, name, work->font,
                          PRINT_COLOR(15, 2, 0));
    GFL_StringBufFree(name);
    work->nameFlushPending = TRUE;
    PokedexDetailVoice_FlushName(param, work, common);
}

static void PokedexDetailVoice_ClearName(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                         PokedexDetailCommon *common) {
    work->nameFlushPending = FALSE;
    PrintQueue_Clear(work->printQueue);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->nameWindow), 0);
}

static void PokedexDetailVoice_FlushName(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                         PokedexDetailCommon *common) {
    if (work->nameFlushPending &&
        !PrintQueue_IsBitmapPending(work->printQueue, BmpWindow_GetBitmap(work->nameWindow))) {
        BmpWindow_Transfer(work->nameWindow);
        work->nameFlushPending = FALSE;
    }
}

// The time was once printed as text, which the digits' actors replaced: only the palette is left
static void PokedexDetailVoice_CreateTime(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                          PokedexDetailCommon *common) {
    GFL_G2DIOLoadNCLR(ARCID_FONT, 5, PALTYPE_MAIN_BG, 0, 0x20, 0x20, param->heapId);
}

static void PokedexDetailVoice_FreeTime(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                        PokedexDetailCommon *common) {
}

static void PokedexDetailVoice_PrintTime(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                         PokedexDetailCommon *common, u16 seconds, u16 hundredths) {
}

static void PokedexDetailVoice_ClearTime(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                         PokedexDetailCommon *common) {
}

// Counts the time the cry has played, up to its length, and shows it rounded to hundredths of a second
static void PokedexDetailVoice_UpdateTime(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                          PokedexDetailCommon *common) {
    if (work->playing) {
        u64 now = OS_GetTick();
        u64 elapsed;
        u64 time;

        if (now >= work->startTime) {
            elapsed = now - work->startTime;
        } else {
            elapsed = now + (0xffffffffffffffff - work->startTime);
        }
        time = OS_TicksToMilliSeconds(elapsed);
        if (time > TIME_MAX) {
            time = TIME_MAX;
        }
        work->time = time;
        if (work->time >= work->duration) {
            work->time = work->duration;
            work->playing = FALSE;
            PokedexDetailVoice_EndStretch(param, work, common);
        }
    }

    if (work->time != work->shownTime) {
        u16 seconds = work->time / 1000;
        u16 milliseconds = work->time % 1000;
        u16 hundredths = milliseconds / 10 + (milliseconds % 10 >= 5 ? 1 : 0);

        PokedexDetailVoice_ClearTime(param, work, common);
        PokedexDetailVoice_PrintTime(param, work, common, seconds, hundredths);
        PokedexDetailVoice_SetTimeDigits(param, work, common, seconds, hundredths);
        work->shownTime = work->time;
    }
}

static void PokedexDetailVoice_StopVoice(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                         PokedexDetailCommon *common) {
    if (work->playing) {
        if (PokemonVoice_IsPlayingAny()) {
            PokemonVoice_ReleaseAll();
        }
        work->playing = FALSE;
    }
    work->time = 0;
}

// Loads the Pokémon the list moved to into the other slot
static void PokedexDetailVoice_ChangePokemon(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                             PokedexDetailCommon *common) {
    if (work->pokemonActors[work->pokemon] != NULL) {
        CellActor_SetVisible(work->pokemonActors[work->pokemon], FALSE);
    }
    work->pokemon = (work->pokemon + 1) % 2;
    PokedexDetailVoice_ClearName(param, work, common);
    PokedexDetailVoice_FreePokemon(param, work, common, work->pokemon);
    PokedexDetailVoice_CreatePokemon(param, work, common, work->pokemon);
    PokedexDetailVoice_PrintName(param, work, common);
    PokedexDetailVoice_StopVoice(param, work, common);
    PokedexDetailVoice_ResetWave(param, work, common);
}

// A or a touch above the touch bar plays the cry
static void PokedexDetailVoice_CheckInput(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                          PokedexDetailCommon *common) {
    BOOL play = FALSE;

    if (work->inputEnabled) {
        if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
            GCTX_HIDSetUsingTouch(FALSE);
            play = TRUE;
        } else {
            u32 x;
            u32 y;

            if (GFL_HIDGetTouchPressedPoint(&x, &y) && x < 256 && y < 168) {
                play = TRUE;
                GCTX_HIDSetUsingTouch(TRUE);
            }
        }
    }

    if (play) {
        PokemonDexSave *pokedex = GameData_GetPokedex(PokedexDetailCommon_GetGameData(common));
        u16 species = PokedexDetailCommon_GetSpecies(common);
        u32 form;
        u32 sex;
        u32 rare;

        PokemonDex_GetShownSexRareForm(pokedex, species, &sex, &rare, &form, param->heapId);
        work->voice = PokemonVoice_Play(species, form, 64, 0, 0, 0, 0, NULL);
        work->time = 0;
        work->startTime = OS_GetTick();
        work->playing = TRUE;
        PokedexDetailVoice_DrawWave(param, work, common, species, form);
        PokedexDetailVoice_StartStretch(param, work, common);
    }
}

static void PokedexDetailVoice_CreateWave(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                          PokedexDetailCommon *common) {
    work->waveScreen = GFL_HeapAllocate(param->heapId, WAVE_WINDOW_WIDTH * WAVE_WINDOW_HEIGHT * sizeof(u16), TRUE,
                                        "zukan_detail_voice.c", 2209);
    work->waveWindow = BmpWindow_CreateDynamic(WAVE_BG, 1, 2, WAVE_WINDOW_WIDTH, WAVE_WINDOW_HEIGHT, 1, 1);
    PokedexDetailVoice_ResetWave(param, work, common);
    work->waveBitmap = GFL_BitmapCreate(WAVE_COLUMNS / 8 + 1, WAVE_WINDOW_HEIGHT, 0x20, param->heapId);
}

static void PokedexDetailVoice_FreeWave(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                        PokedexDetailCommon *common) {
    GFL_BitmapFree(work->waveBitmap);
    BmpWindow_Free(work->waveWindow);
    GFL_HeapFree(work->waveScreen);
}

static void PokedexDetailVoice_UpdateWave(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                          PokedexDetailCommon *common) {
    if (work->waveWait != 0) {
        work->waveWait--;
    } else {
        PokedexDetailVoice_ScrollWave(param, work, common);
        work->waveWait = 0;
    }
}

// Clears the window to the middle line
static void PokedexDetailVoice_ResetWave(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                         PokedexDetailCommon *common) {
    GFLBitmap *bitmap;

    work->waveWait = 0;
    work->waveScroll = 0;
    work->waveColumn = 0;
    work->waveSpecies = 0;
    work->waveForm = 0;
    work->waveWidth = 0;
    work->waveShown = work->waveWidth;
    work->duration = 0;
    bitmap = BmpWindow_GetBitmap(work->waveWindow);
    GFL_BitmapFill(bitmap, 0);
    GFL_BitmapFillArea(bitmap, 0, WAVE_CENTER, WAVE_SHOWN_WIDTH, 1, WAVE_COLOR);
    PokedexDetailVoice_LoadWaveScreen(param, work, common);
}

// Scrolls the window by two columns, and draws the wave's next two columns at its right edge, or the middle line once
// the wave has been shown.
static void PokedexDetailVoice_ScrollWave(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                          PokedexDetailCommon *common) {
    GFLBitmap *bitmap = BmpWindow_GetBitmap(work->waveWindow);
    s16 left = work->waveScroll + work->waveColumn * 8;
    s16 x = (left + WAVE_SHOWN_WIDTH) % WAVE_WIDTH;
    s16 drawn = 0;
    s16 end;
    int width;

    work->waveScroll += WAVE_STEP;
    while (work->waveScroll >= 8) {
        GFL_BitmapFillArea(bitmap, work->waveColumn * 8, 0, 8, WAVE_HEIGHT, 0);
        work->waveColumn = (work->waveColumn + 1) % WAVE_WINDOW_WIDTH;
        work->waveScroll -= 8;
    }
    if (work->waveScroll > 0) {
        GFL_BitmapFillArea(bitmap, work->waveColumn * 8, 0, work->waveScroll, WAVE_HEIGHT, 0);
    }

    while (drawn < WAVE_STEP) {
        s16 rest = work->waveWidth - work->waveShown;

        end = x + WAVE_STEP - drawn;
        if (rest <= 0) {
            break;
        }
        if (end > WAVE_WIDTH) {
            end = WAVE_WIDTH;
        }
        if (end - x > rest) {
            end = x + rest;
        }
        width = end - x;
        GFL_BitmapCopyArea(work->waveBitmap, bitmap, work->waveShown, 0, x, 0, width, WAVE_HEIGHT,
                           GFL_BITMAP_NO_COLOR_KEY);
        drawn += width;
        x = end % WAVE_WIDTH;
#ifdef BUGFIX
        work->waveShown += width;
#else
        // BUG: Adds all the columns drawn this frame, so a frame whose two columns are split at the window's edge
        // skips a column of the wave
        work->waveShown += drawn;
#endif
    }
    while (drawn < WAVE_STEP) {
        end = x + WAVE_STEP - drawn;
        if (end > WAVE_WIDTH) {
            end = WAVE_WIDTH;
        }
        width = end - x;
        GFL_BitmapFillArea(bitmap, x, WAVE_CENTER, width, 1, WAVE_COLOR);
        drawn += width;
        x = end % WAVE_WIDTH;
    }
    PokedexDetailVoice_LoadWaveScreen(param, work, common);
}

// Draws the cry's whole wave into the bitmap, a column of the samples' range for every half frame
static void PokedexDetailVoice_DrawWave(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                        PokedexDetailCommon *common, u16 species, u16 form) {
    u32 column;
    u32 end;
    u32 i;

    work->samples = PokemonVoice_GetSamples(work->voice);
    work->waveShown = 0;
    if (species == work->waveSpecies && form == work->waveForm) {
        return;
    }
    work->waveSpecies = species;
    work->waveForm = form;
    {
        int rate = PokemonVoice_GetSampleRate(work->voice);
        int speed = PokemonVoice_GetSpeed(work->voice);

        work->duration = PokemonVoice_GetSampleCount(work->voice) * 32768.0f / rate / speed * 1000.0f + 0.5f;
    }

    GFL_BitmapFill(work->waveBitmap, 0);
    column = 0;
    i = 0;
    while (i < PokemonVoice_GetSampleCount(work->voice)) {
        int speed = PokemonVoice_GetSpeed(work->voice);
        int rate = PokemonVoice_GetSampleRate(work->voice);

        end = (column + 1) * ((f32)rate * speed / 32768.0f / 60.0f / 2.0f);
        if (end > PokemonVoice_GetSampleCount(work->voice)) {
            end = PokemonVoice_GetSampleCount(work->voice);
        }
        if (column < WAVE_COLUMNS) {
            s16 min = 500;
            s16 max = -500;

            for (; i < end; i++) {
                s16 sample = work->samples[i] * 47 * PokemonVoice_GetVolume(work->voice) / 128 / 128;

                sample = MATH_CLAMP(sample, -500, 500);
                if (sample < min) {
                    min = sample;
                }
                if (sample > max) {
                    max = sample;
                }
            }
            if (min <= max) {
                if (min < -WAVE_CENTER) {
                    min = -WAVE_CENTER;
                }
                if (max > WAVE_CENTER) {
                    max = WAVE_CENTER;
                }
                GFL_BitmapFillArea(work->waveBitmap, column, WAVE_CENTER - max, 1, max - min + 1, WAVE_COLOR);
            }
        }
        column++;
        i = end + 1;
    }
    if (column > WAVE_COLUMNS) {
        column = WAVE_COLUMNS;
    }
    work->waveWidth = column;
}

// Points the window's screen at its characters from the column at its left edge on, with BG 3 scrolled at VBlank
static void PokedexDetailVoice_LoadWaveScreen(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                              PokedexDetailCommon *common) {
    u16 chars = BmpWindow_GetCharPosition(work->waveWindow);
    u16 n = 0;
    u16 y;
    u16 x;

    for (y = 0; y < WAVE_WINDOW_HEIGHT; y++) {
        for (x = 0; x < WAVE_WINDOW_WIDTH; x++) {
            work->waveScreen[n] =
                (u16)(chars + y * WAVE_WINDOW_WIDTH + (x + work->waveColumn) % WAVE_WINDOW_WIDTH) | (1 << 12);
            n++;
        }
    }
    GFL_BGSystemLoadScriptAreaAll(WAVE_BG, work->waveScreen, 1, 2, WAVE_WINDOW_WIDTH, WAVE_WINDOW_HEIGHT);
    work->waveScreenPending = TRUE;
    BmpWindow_FlushChar(work->waveWindow);
}

static void PokedexDetailVoice_SetActorsOpaque(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                               PokedexDetailCommon *common) {
    u8 i;

    for (i = 0; i < 2; i++) {
        if (work->pokemonActors[i] != NULL) {
            CellActor_SetObjMode(work->pokemonActors[i], 0);
        }
    }
    for (i = 0; i < ACTOR_ICON; i++) {
        CellActor_SetObjMode(work->actors[i], 0);
    }
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG2,
                       GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2 |
                           GX_BLEND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_OBJ | GX_BLEND_PLANEMASK_BD,
                       16, 8);
    G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, 0,
                       GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2 |
                           GX_BLEND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_OBJ | GX_BLEND_PLANEMASK_BD,
                       12, 4);
}

static void PokedexDetailVoice_SetActorsBlended(PokedexDetailVoiceParam *param, PokedexDetailVoiceWork *work,
                                                PokedexDetailCommon *common) {
    u8 i;

    for (i = 0; i < 2; i++) {
        if (work->pokemonActors[i] != NULL) {
            CellActor_SetObjMode(work->pokemonActors[i], 1);
        }
    }
    for (i = 0; i < ACTOR_ICON; i++) {
        CellActor_SetObjMode(work->actors[i], 1);
    }
    PokedexDetailBlend_InitPlanes(work->blendMain);
    PokedexDetailBlend_InitPlanes(work->blendSub);
}
