// The Battle Recorder's battle video search screen: the player chooses a battle mode, a Pokémon and whether the videos
// are of the player's own area, each on a page of the sub screen, with the choices on the main screen. The list
// screen then searches the Global Link with them. The name is a guess: the ROM gives none, and br_core.c runs it as
// BATTLE_RECORDER_PROCID_BATTLE_VIDEO_SEARCH

#include "types.h"
#include "app/battle_recorder/battle_recorder_battle_video_search_proc.h"
#include "app/battle_recorder/battle_recorder_button.h"
#include "app/battle_recorder/battle_recorder_core.h"
#include "app/battle_recorder/battle_recorder_fade.h"
#include "app/battle_recorder/battle_recorder_net.h"
#include "app/battle_recorder/battle_recorder_pokemon_search.h"
#include "app/battle_recorder/battle_recorder_proc_system.h"
#include "app/battle_recorder/battle_recorder_resource.h"
#include "app/battle_recorder/battle_recorder_util.h"
#include "constants/sound.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "pml/pml_country_region.h"
#include "pml/pml_species_names.h"
#include "system/game/game_data.h"
#include "system/save_data/save_data_unity_tower.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_bmp_menu_work.h"
#include "system/ui/ui_bmp_oam.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"

// The main display windows: each caption followed by its selected value.
enum {
    BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_WINDOW_MODE_CAPTION = 0,
    BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_WINDOW_MODE_CHOICE = 1,
    BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_WINDOW_POKEMON_CAPTION = 2,
    BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_WINDOW_POKEMON_CHOICE = 3,
    BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_WINDOW_AREA_CAPTION = 4,
    BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_WINDOW_AREA_CHOICE = 5,
};

// The pages of the sub screen
enum {
    BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_PAGE_MENU,
    BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_PAGE_MODE,
    BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_PAGE_POKEMON,
    BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_PAGE_AREA,
    BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_PAGE_COUNT,
};

// The next page when the screen ends instead
#define BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_PAGE_END (-1)

// The lines of the menu, which are the things to search by
enum {
    BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_MENU_MODE,
    BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_MENU_POKEMON,
    BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_MENU_AREA,
    BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_MENU_COUNT,
};

// The menu's buttons
enum {
    BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_BUTTON_RETURN,
    BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_BUTTON_SEARCH,
    BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_BUTTON_COUNT,
};

// The main screen's windows: a caption and the choice for each thing to search by
#define BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_MESSAGE_WINDOW_MAX (BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_MENU_COUNT * 2)

#define BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_PRINT_COLOR 0x3da0

typedef struct {
    BattleRecorderMessageWindow *menuWindow[BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_MENU_COUNT];
    BattleRecorderButton *button[BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_BUTTON_COUNT];
    ListMenuOption *listData;
    BattleRecorderList *p_list;
    BattleRecorderPokemonSearch *search;
    BattleRecorderMessageWindow *messageWindow[BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_MESSAGE_WINDOW_MAX];
    BattleRecorderMessageWindow *text;
    BattleRecorderBallEffect *ballEffect[2];
    BmpOamSystem *bmpoam;
    PrintQueue *que;
    u32 page;
    int nextPage;
    HeapID heapId;
} BattleRecorderBattleVideoSearchWork;

// A page of the sub screen. Each function returns TRUE once it is done
typedef BOOL (*BattleRecorderBattleVideoSearchPageFunction)(BattleRecorderBattleVideoSearchWork *work,
                                                            BattleRecorderBattleVideoSearchProcParam *param);

typedef struct {
    BattleRecorderBattleVideoSearchPageFunction init;
    BattleRecorderBattleVideoSearchPageFunction main;
    BattleRecorderBattleVideoSearchPageFunction exit;
} BattleRecorderBattleVideoSearchPageFuncs;

// Where a button is and its animation and message
typedef struct {
    u8 x;
    u8 y;
    u8 animSequence;
    u16 messageID;
} BattleRecorderBattleVideoSearchButtonData;

// Where a window is, in tiles, and its message
typedef struct {
    u8 x;
    u8 y;
    u8 w;
    u8 h;
    u32 messageID;
} BattleRecorderBattleVideoSearchMessageWindowData;

static BOOL BattleRecorderBattleVideoSearch_ProcInit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleRecorderBattleVideoSearch_ProcExit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleRecorderBattleVideoSearch_ProcMain(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleRecorderBattleVideoSearch_MenuInit(BattleRecorderBattleVideoSearchWork *work,
                                                     BattleRecorderBattleVideoSearchProcParam *param);
static BOOL BattleRecorderBattleVideoSearch_MenuExit(BattleRecorderBattleVideoSearchWork *work,
                                                     BattleRecorderBattleVideoSearchProcParam *param);
static BOOL BattleRecorderBattleVideoSearch_MenuMain(BattleRecorderBattleVideoSearchWork *work,
                                                     BattleRecorderBattleVideoSearchProcParam *param);
static BOOL BattleRecorderBattleVideoSearch_ModeInit(BattleRecorderBattleVideoSearchWork *work,
                                                     BattleRecorderBattleVideoSearchProcParam *param);
static BOOL BattleRecorderBattleVideoSearch_ModeExit(BattleRecorderBattleVideoSearchWork *work,
                                                     BattleRecorderBattleVideoSearchProcParam *param);
static BOOL BattleRecorderBattleVideoSearch_ModeMain(BattleRecorderBattleVideoSearchWork *work,
                                                     BattleRecorderBattleVideoSearchProcParam *param);
static BOOL BattleRecorderBattleVideoSearch_PokemonInit(BattleRecorderBattleVideoSearchWork *work,
                                                        BattleRecorderBattleVideoSearchProcParam *param);
static BOOL BattleRecorderBattleVideoSearch_PokemonExit(BattleRecorderBattleVideoSearchWork *work,
                                                        BattleRecorderBattleVideoSearchProcParam *param);
static BOOL BattleRecorderBattleVideoSearch_PokemonMain(BattleRecorderBattleVideoSearchWork *work,
                                                        BattleRecorderBattleVideoSearchProcParam *param);
static BOOL BattleRecorderBattleVideoSearch_AreaInit(BattleRecorderBattleVideoSearchWork *work,
                                                     BattleRecorderBattleVideoSearchProcParam *param);
static BOOL BattleRecorderBattleVideoSearch_AreaExit(BattleRecorderBattleVideoSearchWork *work,
                                                     BattleRecorderBattleVideoSearchProcParam *param);
static BOOL BattleRecorderBattleVideoSearch_AreaMain(BattleRecorderBattleVideoSearchWork *work,
                                                     BattleRecorderBattleVideoSearchProcParam *param);
static void BattleRecorderBattleVideoSearch_CreateMainDisplay(BattleRecorderBattleVideoSearchWork *work,
                                                              BattleRecorderBattleVideoSearchProcParam *param);
static void BattleRecorderBattleVideoSearch_DeleteMainDisplay(BattleRecorderBattleVideoSearchWork *work,
                                                              BattleRecorderBattleVideoSearchProcParam *param);
static void BattleRecorderBattleVideoSearch_PrintMainDisplay(BattleRecorderBattleVideoSearchWork *work,
                                                             BattleRecorderBattleVideoSearchProcParam *param, u32 menu);
static u32 BattleRecorderBattleVideoSearch_GetTrgMenu(void);

static const BattleRecorderBattleVideoSearchButtonData sBattleRecorderBattleVideoSearchModeBtns[] = {
    { 80, 168, 0, 4 },
};

static const BattleRecorderBattleVideoSearchButtonData sBattleRecorderBattleVideoSearchAreaBtns[] = {
    { 80, 168, 0, 4 },
};

static const BattleRecorderBattleVideoSearchButtonData
    sBattleRecorderBattleVideoSearchMenuBtns[BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_BUTTON_COUNT] = {
        { 32, 168, 0, 4 },
        { 128, 168, 1, 0x67 },
    };

static const BattleRecorderBattleVideoSearchMessageWindowData
    sBattleRecorderBattleVideoSearchMenuWins[BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_MENU_COUNT] = {
        { 7, 3, 17, 2, 0x64 },
        { 7, 8, 17, 2, 0x65 },
        { 7, 13, 17, 2, 0x66 },
    };

static const BattleRecorderListParam sBattleRecorderBattleVideoSearchModeListParam = {
    NULL, 0, 5, 3, 22, 12, 14, 4, 4, BATTLE_RECORDER_LIST_TYPE_TOUCH, NULL, NULL, NULL, NULL, NULL,
};

static const BattleRecorderListParam sBattleRecorderBattleVideoSearchAreaListParam = {
    NULL, 0, 5, 3, 22, 12, 14, 4, 4, BATTLE_RECORDER_LIST_TYPE_TOUCH, NULL, NULL, NULL, NULL, NULL,
};

static const BattleRecorderBattleVideoSearchMessageWindowData
    sBattleRecorderBattleVideoSearchMessageWins[BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_MESSAGE_WINDOW_MAX] = {
        { 4, 3, 16, 2, 0x24 },  { 5, 5, 22, 4, 0x75 },  { 4, 9, 16, 2, 0x25 },
        { 5, 11, 22, 4, 0x75 }, { 4, 13, 16, 2, 0x26 }, { 5, 15, 24, 4, 0x75 },
    };

static const BattleRecorderBattleVideoSearchPageFuncs
    sBattleRecorderBattleVideoSearchPageFuncs[BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_PAGE_COUNT] = {
        { BattleRecorderBattleVideoSearch_MenuInit, BattleRecorderBattleVideoSearch_MenuMain,
          BattleRecorderBattleVideoSearch_MenuExit },
        { BattleRecorderBattleVideoSearch_ModeInit, BattleRecorderBattleVideoSearch_ModeMain,
          BattleRecorderBattleVideoSearch_ModeExit },
        { BattleRecorderBattleVideoSearch_PokemonInit, BattleRecorderBattleVideoSearch_PokemonMain,
          BattleRecorderBattleVideoSearch_PokemonExit },
        { BattleRecorderBattleVideoSearch_AreaInit, BattleRecorderBattleVideoSearch_AreaMain,
          BattleRecorderBattleVideoSearch_AreaExit },
    };

static const BattleRecorderRect
    sBattleRecorderBattleVideoSearchMenuRects[BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_MENU_COUNT] = {
        { 24, 16, 232, 40 },
        { 24, 56, 232, 80 },
        { 24, 96, 232, 120 },
    };

const GameProcFunctions BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_PROC_FUNCTIONS = {
    BattleRecorderBattleVideoSearch_ProcInit,
    BattleRecorderBattleVideoSearch_ProcMain,
    BattleRecorderBattleVideoSearch_ProcExit,
};

static BOOL BattleRecorderBattleVideoSearch_ProcInit(GameProc *proc, u32 *state, void *param, void *work) {
    BattleRecorderBattleVideoSearchProcParam *p_param = param;
    BattleRecorderBattleVideoSearchWork *p_work;
    int i;

    p_work = GFL_ProcInitSubsystem(proc, sizeof(BattleRecorderBattleVideoSearchWork),
                                   BattleRecorderProcSystem_GetHeapID(p_param->procSystem));
    MI_CpuFill8(p_work, 0, sizeof(BattleRecorderBattleVideoSearchWork));
    p_work->heapId = BattleRecorderProcSystem_GetHeapID(p_param->procSystem);

    p_work->que = PrintQueue_CreateDefault(p_work->heapId);
    p_work->bmpoam = BmpOam_Init(p_work->heapId, p_param->unit);
    p_work->text = BattleRecorderText_Init(p_param->res, p_work->que, p_work->heapId);
    BattleRecorderText_Print(p_work->text, p_param->res, 0x6b);
    for (i = 0; i < 2; i++) {
        p_work->ballEffect[i] = BattleRecorderBallEffect_Init(p_param->unit, p_param->res, i, p_work->heapId);
    }

    p_param->search.monsno = BATTLE_RECORDER_NET_VIDEO_SEARCH_MONSNO_NONE;
    p_param->search.country = BATTLE_RECORDER_NET_VIDEO_SEARCH_AREA_NONE;
    p_param->search.area = BATTLE_RECORDER_NET_VIDEO_SEARCH_AREA_NONE;
    p_param->search.mode = BATTLE_RECORDER_NET_VIDEO_SEARCH_MODE_NONE;

    BattleRecorderResource_LoadOBJ(p_param->res, BATTLE_RECORDER_RESOURCE_OBJ_CONTROLS_S, p_work->heapId);
    BattleRecorderBattleVideoSearch_CreateMainDisplay(p_work, p_param);
    return TRUE;
}

static BOOL BattleRecorderBattleVideoSearch_ProcExit(GameProc *proc, u32 *state, void *param, void *work) {
    BattleRecorderBattleVideoSearchProcParam *p_param = param;
    BattleRecorderBattleVideoSearchWork *p_work = work;
    int i;

    BattleRecorderBattleVideoSearch_DeleteMainDisplay(p_work, p_param);
    BattleRecorderResource_UnloadOBJ(p_param->res, BATTLE_RECORDER_RESOURCE_OBJ_CONTROLS_S);
    for (i = 0; i < 2; i++) {
        BattleRecorderBallEffect_Exit(p_work->ballEffect[i]);
    }
    BattleRecorderText_Exit(p_work->text, p_param->res);
    BmpOam_Exit(p_work->bmpoam);
    PrintQueue_Free(p_work->que);
    GFL_ProcReleaseSubsystem(proc);
    return TRUE;
}

static BOOL BattleRecorderBattleVideoSearch_ProcMain(GameProc *proc, u32 *state, void *param, void *work) {
    enum {
        SEQUENCE_INIT,
        SEQUENCE_FADEIN_START,
        SEQUENCE_FADEIN_WAIT,
        SEQUENCE_MAIN,
        SEQUENCE_CHANGE_FADEOUT_START,
        SEQUENCE_CHANGE_FADEOUT_WAIT,
        SEQUENCE_CHANGE_EXIT,
        SEQUENCE_CHANGE_INIT,
        SEQUENCE_CHANGE_FADEIN_START,
        SEQUENCE_CHANGE_FADEIN_WAIT,
        SEQUENCE_FADEOUT_START,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_EXIT,
    };
    BattleRecorderBattleVideoSearchProcParam *p_param = param;
    BattleRecorderBattleVideoSearchWork *p_work = work;
    int i;

    switch (*state) {
    case SEQUENCE_INIT:
        if (sBattleRecorderBattleVideoSearchPageFuncs[p_work->page].init(p_work, p_param)) {
            (*state)++;
        }
        break;
    case SEQUENCE_FADEIN_START:
        BattleRecorderFade_StartFade(p_param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_IN);
        (*state)++;
        break;
    case SEQUENCE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(p_param->fade)) {
            *state = SEQUENCE_MAIN;
        }
        break;
    case SEQUENCE_MAIN:
        if (sBattleRecorderBattleVideoSearchPageFuncs[p_work->page].main(p_work, p_param)) {
            if (p_work->nextPage == BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_PAGE_END) {
                *state = SEQUENCE_FADEOUT_START;
            } else {
                *state = SEQUENCE_CHANGE_FADEOUT_START;
            }
        }
        break;
    case SEQUENCE_CHANGE_FADEOUT_START:
        BattleRecorderFade_StartFade(p_param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_SUB, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        (*state)++;
        break;
    case SEQUENCE_CHANGE_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(p_param->fade)) {
            (*state)++;
        }
        break;
    case SEQUENCE_CHANGE_EXIT:
        if (sBattleRecorderBattleVideoSearchPageFuncs[p_work->page].exit(p_work, p_param)) {
            p_work->page = p_work->nextPage;
            (*state)++;
        }
        break;
    case SEQUENCE_CHANGE_INIT:
        if (sBattleRecorderBattleVideoSearchPageFuncs[p_work->page].init(p_work, p_param)) {
            (*state)++;
        }
        break;
    case SEQUENCE_CHANGE_FADEIN_START:
        BattleRecorderFade_StartFade(p_param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_SUB, BATTLE_RECORDER_FADE_DIRECTION_IN);
        (*state)++;
        break;
    case SEQUENCE_CHANGE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(p_param->fade)) {
            *state = SEQUENCE_MAIN;
        }
        break;
    case SEQUENCE_FADEOUT_START:
        BattleRecorderFade_StartFade(p_param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        (*state)++;
        break;
    case SEQUENCE_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(p_param->fade)) {
            *state = SEQUENCE_EXIT;
        }
        break;
    case SEQUENCE_EXIT:
        if (sBattleRecorderBattleVideoSearchPageFuncs[p_work->page].exit(p_work, p_param)) {
            return TRUE;
        }
        break;
    }

    for (i = 0; i < BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_MENU_COUNT; i++) {
        if (p_work->menuWindow[i] != NULL) {
            BattleRecorderMessageWindow_Main(p_work->menuWindow[i]);
        }
    }
    for (i = 0; i < BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_MESSAGE_WINDOW_MAX; i++) {
        if (p_work->messageWindow[i] != NULL) {
            BattleRecorderMessageWindow_Main(p_work->messageWindow[i]);
        }
    }
    if (p_work->text != NULL) {
        BattleRecorderText_Main(p_work->text);
    }
    PrintQueue_Main(p_work->que);
    for (i = 0; i < 2; i++) {
        BattleRecorderBallEffect_Main(p_work->ballEffect[i]);
    }
    return FALSE;
}

// The menu of the things to search by, with the return and search buttons
static BOOL BattleRecorderBattleVideoSearch_MenuInit(BattleRecorderBattleVideoSearchWork *work,
                                                     BattleRecorderBattleVideoSearchProcParam *param) {
    Font *font;
    MessageData *msg;
    CellActorSetup setup;
    BattleRecorderResourceObjData obj;
    int i;

    font = BattleRecorderResource_GetFont(param->res);
    msg = BattleRecorderResource_GetMessageData(param->res);
    BattleRecorderResource_LoadBG(param->res, BATTLE_RECORDER_RESOURCE_BG_BATTLE_VIDEO_SEARCH_MENU, work->heapId);

    MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
    BattleRecorderResource_GetObjData(param->res, BATTLE_RECORDER_RESOURCE_OBJ_CONTROLS_S, &obj);
    for (i = 0; i < BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_BUTTON_COUNT; i++) {
        setup.x = sBattleRecorderBattleVideoSearchMenuBtns[i].x;
        setup.y = sBattleRecorderBattleVideoSearchMenuBtns[i].y;
        setup.sequence = sBattleRecorderBattleVideoSearchMenuBtns[i].animSequence;
        setup.priority = 1;
        work->button[i] = BattleRecorderButton_InitEx(&setup, sBattleRecorderBattleVideoSearchMenuBtns[i].messageID, 96,
                                                      CELL_ACTOR_SURFACE_SUB, param->unit, work->bmpoam, font, msg,
                                                      &obj, work->heapId);
    }

    for (i = 0; i < BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_MENU_COUNT; i++) {
        const BattleRecorderBattleVideoSearchMessageWindowData *data = &sBattleRecorderBattleVideoSearchMenuWins[i];

        work->menuWindow[i] =
            BattleRecorderMessageWindow_Init(4, data->x, data->y, data->w, data->h, 14, work->que, work->heapId);
        BattleRecorderMessageWindow_Print(work->menuWindow[i], msg, data->messageID, font,
                                          BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_PRINT_COLOR);
    }

    BattleRecorderText_Print(work->text, param->res, 0x6b);
    return TRUE;
}

static BOOL BattleRecorderBattleVideoSearch_MenuExit(BattleRecorderBattleVideoSearchWork *work,
                                                     BattleRecorderBattleVideoSearchProcParam *param) {
    int i;

    for (i = 0; i < BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_MENU_COUNT; i++) {
        if (work->menuWindow[i] != NULL) {
            BattleRecorderMessageWindow_Exit(work->menuWindow[i]);
            work->menuWindow[i] = NULL;
        }
    }
    for (i = 0; i < BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_BUTTON_COUNT; i++) {
        if (work->button[i] != NULL) {
            BattleRecorderButton_Exit(work->button[i]);
            work->button[i] = NULL;
        }
    }
    GFL_BGSystemLoadScript(4);
    BattleRecorderResource_UnloadBG(param->res, BATTLE_RECORDER_RESOURCE_BG_BATTLE_VIDEO_SEARCH_MENU);
    return TRUE;
}

static BOOL BattleRecorderBattleVideoSearch_MenuMain(BattleRecorderBattleVideoSearchWork *work,
                                                     BattleRecorderBattleVideoSearchProcParam *param) {
    u32 menu = BattleRecorderBattleVideoSearch_GetTrgMenu();

    if (menu != BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_MENU_COUNT) {
        switch (menu) {
        case BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_MENU_MODE: {
            u32 x;
            u32 y;
            BattleRecorderPoint pos;

            GFL_HIDGetTouchPressedPoint(&x, &y);
            pos.x = x;
            pos.y = y;
            BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_SPREAD,
                                           &pos);
            GFL_SoundSEPlay(SEQ_SE_BREC_06);
            // Choosing a thing again clears it
            param->search.mode = BATTLE_RECORDER_NET_VIDEO_SEARCH_MODE_NONE;
            BattleRecorderBattleVideoSearch_PrintMainDisplay(work, param,
                                                             BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_MENU_MODE);
            BattleRecorderText_Print(work->text, param->res, 0x69);
            work->nextPage = BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_PAGE_MODE;
            return TRUE;
        }
        case BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_MENU_POKEMON: {
            u32 x;
            u32 y;
            BattleRecorderPoint pos;

            GFL_HIDGetTouchPressedPoint(&x, &y);
            pos.x = x;
            pos.y = y;
            BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_SPREAD,
                                           &pos);
            GFL_SoundSEPlay(SEQ_SE_BREC_06);
            param->search.monsno = BATTLE_RECORDER_NET_VIDEO_SEARCH_MONSNO_NONE;
            BattleRecorderBattleVideoSearch_PrintMainDisplay(work, param,
                                                             BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_MENU_POKEMON);
            BattleRecorderText_Print(work->text, param->res, 0x6a);
            work->nextPage = BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_PAGE_POKEMON;
            return TRUE;
        }
        case BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_MENU_AREA: {
            PlayerInfo *player = GetGameDataPlayerInfo(param->gameData);
            u32 country = UnityTowerVisitor_GetCountry(player);
            u32 area = UnityTowerVisitor_GetProvince(player);

            if (country == 0 && area == 0) {
                // The player hasn't registered where they live
                BattleRecorderText_Print(work->text, param->res, 0x78);
                GFL_SoundSEPlay(SEQ_SE_BREC_07);
            } else {
                u32 x;
                u32 y;
                BattleRecorderPoint pos;

                GFL_HIDGetTouchPressedPoint(&x, &y);
                pos.x = x;
                pos.y = y;
                BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_SUB],
                                               BATTLE_RECORDER_BALL_EFFECT_SPREAD, &pos);
                GFL_SoundSEPlay(SEQ_SE_BREC_06);
                // The area is set or cleared here, without its page
                if (param->search.country == BATTLE_RECORDER_NET_VIDEO_SEARCH_AREA_NONE) {
                    param->search.country = country;
                    param->search.area = area;
                } else {
                    param->search.country = BATTLE_RECORDER_NET_VIDEO_SEARCH_AREA_NONE;
                    param->search.area = BATTLE_RECORDER_NET_VIDEO_SEARCH_AREA_NONE;
                }
                BattleRecorderBattleVideoSearch_PrintMainDisplay(work, param,
                                                                 BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_MENU_AREA);
                return FALSE;
            }
            break;
        }
        }
    }

    {
        u32 x;
        u32 y;

        if (GFL_HIDGetTouchPressedPoint(&x, &y)) {
            if (BattleRecorderButton_GetTrg(work->button[BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_BUTTON_RETURN], x, y)) {
                BattleRecorderPoint pos;

                pos.x = x;
                pos.y = y;
                BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_SUB],
                                               BATTLE_RECORDER_BALL_EFFECT_SPREAD, &pos);
                work->nextPage = BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_PAGE_END;
                BattleRecorderProcSystem_Pop(param->procSystem);
                return TRUE;
            }
            if (BattleRecorderButton_GetHit(work->button[BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_BUTTON_SEARCH], x, y)) {
                if (param->search.monsno != BATTLE_RECORDER_NET_VIDEO_SEARCH_MONSNO_NONE ||
                    param->search.area != BATTLE_RECORDER_NET_VIDEO_SEARCH_AREA_NONE ||
                    param->search.mode != BATTLE_RECORDER_NET_VIDEO_SEARCH_MODE_NONE) {
                    BattleRecorderPoint pos;

                    pos.x = x;
                    pos.y = y;
                    GFL_SoundSEPlay(SEQ_SE_BREC_06);
                    BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_SUB],
                                                   BATTLE_RECORDER_BALL_EFFECT_SPREAD, &pos);
                    work->nextPage = BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_PAGE_END;
                    BattleRecorderProcSystem_Push(param->procSystem, BATTLE_RECORDER_PROCID_BATTLE_VIDEO_RANK);
                    return TRUE;
                } else {
                    // Nothing to search by
                    GFL_SoundSEPlay(SEQ_SE_BREC_07);
                    BattleRecorderText_Print(work->text, param->res, 0x6c);
                }
            }
        }
    }
    return FALSE;
}

// The list of the battle modes
static BOOL BattleRecorderBattleVideoSearch_ModeInit(BattleRecorderBattleVideoSearchWork *work,
                                                     BattleRecorderBattleVideoSearchProcParam *p_param) {
    Font *font;
    MessageData *msg;
    BattleRecorderListParam param;
    CellActorSetup setup;
    BattleRecorderResourceObjData obj;
    int i;

    font = BattleRecorderResource_GetFont(p_param->res);
    msg = BattleRecorderResource_GetMessageData(p_param->res);
    BattleRecorderResource_LoadBG(p_param->res, BATTLE_RECORDER_RESOURCE_BG_BATTLE_VIDEO_SEARCH_MODE, work->heapId);

    work->listData = ListMenuCore_CreateOptionList(BATTLE_RECORDER_NET_VIDEO_SEARCH_MODE_NONE, work->heapId);
    for (i = 0; i < BATTLE_RECORDER_NET_VIDEO_SEARCH_MODE_NONE; i++) {
        ListMenuCore_AppendMessageOption(&work->listData[i], msg, 0xcd + i, i, work->heapId);
    }

    param = sBattleRecorderBattleVideoSearchModeListParam;
    param.list = (const BattleRecorderListItem *)work->listData;
    param.listMax = BATTLE_RECORDER_NET_VIDEO_SEARCH_MODE_NONE;
    param.res = p_param->res;
    param.unit = p_param->unit;
    work->p_list = BattleRecorderList_Init(&param, work->heapId);

    MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
    BattleRecorderResource_GetObjData(p_param->res, BATTLE_RECORDER_RESOURCE_OBJ_CONTROLS_S, &obj);
    for (i = 0; i < 1; i++) {
        setup.x = sBattleRecorderBattleVideoSearchModeBtns[i].x;
        setup.y = sBattleRecorderBattleVideoSearchModeBtns[i].y;
        setup.sequence = sBattleRecorderBattleVideoSearchModeBtns[i].animSequence;
        setup.priority = 1;
        work->button[i] = BattleRecorderButton_InitEx(&setup, sBattleRecorderBattleVideoSearchModeBtns[i].messageID, 96,
                                                      CELL_ACTOR_SURFACE_SUB, p_param->unit, work->bmpoam, font, msg,
                                                      &obj, work->heapId);
    }
    return TRUE;
}

static BOOL BattleRecorderBattleVideoSearch_ModeExit(BattleRecorderBattleVideoSearchWork *work,
                                                     BattleRecorderBattleVideoSearchProcParam *param) {
    if (work->button[BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_BUTTON_RETURN] != NULL) {
        BattleRecorderButton_Exit(work->button[BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_BUTTON_RETURN]);
        work->button[BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_BUTTON_RETURN] = NULL;
    }
    BattleRecorderList_Exit(work->p_list);
    work->p_list = NULL;
    ListMenuCore_FreeOptionList(work->listData);
    work->listData = NULL;
    BattleRecorderResource_UnloadBG(param->res, BATTLE_RECORDER_RESOURCE_BG_BATTLE_VIDEO_SEARCH_MODE);
    GFL_BGSystemLoadScript(4);
    return TRUE;
}

static BOOL BattleRecorderBattleVideoSearch_ModeMain(BattleRecorderBattleVideoSearchWork *work,
                                                     BattleRecorderBattleVideoSearchProcParam *param) {
    u32 select;
    u32 x;
    u32 y;
    BOOL isReturn;

    BattleRecorderList_Main(work->p_list);
    select = BattleRecorderList_GetSelect(work->p_list);
    isReturn = GFL_HIDGetTouchPressedPoint(&x, &y);
    isReturn &= BattleRecorderButton_GetTrg(work->button[BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_BUTTON_RETURN], x, y);

    if (select != BATTLE_RECORDER_LIST_SELECT_NONE) {
        u32 x;
        u32 y;
        BattleRecorderPoint pos;

        GFL_HIDGetTouchPressedPoint(&x, &y);
        pos.x = x;
        pos.y = y;
        BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_SPREAD,
                                       &pos);
        param->search.mode = select;
        BattleRecorderBattleVideoSearch_PrintMainDisplay(work, param, BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_MENU_MODE);
        work->nextPage = BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_PAGE_MENU;
        return TRUE;
    } else if (isReturn) {
        u32 x;
        u32 y;
        BattleRecorderPoint pos;

        GFL_HIDGetTouchPressedPoint(&x, &y);
        pos.x = x;
        pos.y = y;
        BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_SPREAD,
                                       &pos);
        work->nextPage = BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_PAGE_MENU;
        return TRUE;
    }
    return FALSE;
}

// The Pokémon search
static BOOL BattleRecorderBattleVideoSearch_PokemonInit(BattleRecorderBattleVideoSearchWork *work,
                                                        BattleRecorderBattleVideoSearchProcParam *param) {
    work->search = BattleRecorderPokemonSearch_Init(
        GameData_GetPokedex(param->gameData), param->res, param->unit, work->bmpoam, param->fade,
        work->ballEffect[CELL_ACTOR_SURFACE_MAIN], work->ballEffect[CELL_ACTOR_SURFACE_SUB], work->heapId);
    BattleRecorderPokemonSearch_StartUp(work->search);
    return BattleRecorderPokemonSearch_PrintMain(work->search);
}

static BOOL BattleRecorderBattleVideoSearch_PokemonExit(BattleRecorderBattleVideoSearchWork *work,
                                                        BattleRecorderBattleVideoSearchProcParam *param) {
    BattleRecorderPokemonSearch_CleanUp(work->search);
    BattleRecorderPokemonSearch_Exit(work->search);
    GFL_BGSystemLoadScript(4);
    return TRUE;
}

static BOOL BattleRecorderBattleVideoSearch_PokemonMain(BattleRecorderBattleVideoSearchWork *work,
                                                        BattleRecorderBattleVideoSearchProcParam *param) {
    u32 select;
    u16 monsno;

    BattleRecorderPokemonSearch_Main(work->search);
    select = BattleRecorderPokemonSearch_GetSelect(work->search, &monsno);
    if (select != BATTLE_RECORDER_POKEMON_SEARCH_SELECT_NONE) {
        if (select == BATTLE_RECORDER_POKEMON_SEARCH_SELECT_DECIDE) {
            param->search.monsno = monsno;
            BattleRecorderBattleVideoSearch_PrintMainDisplay(work, param,
                                                             BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_MENU_POKEMON);
            work->nextPage = BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_PAGE_MENU;
        } else {
            work->nextPage = BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_PAGE_MENU;
        }
        return TRUE;
    }
    return FALSE;
}

// The list of the areas, which only has the player's own
static BOOL BattleRecorderBattleVideoSearch_AreaInit(BattleRecorderBattleVideoSearchWork *work,
                                                     BattleRecorderBattleVideoSearchProcParam *p_param) {
    Font *font;
    MessageData *msg;
    StringBuf *str;
    PlayerInfo *player;
    u32 country;
    u32 area;
    WordSet *wordSet;
    StringBuf *src;
    BattleRecorderListParam param;
    CellActorSetup setup;
    BattleRecorderResourceObjData obj;
    int i;

    font = BattleRecorderResource_GetFont(p_param->res);
    msg = BattleRecorderResource_GetMessageData(p_param->res);
    BattleRecorderResource_LoadBG(p_param->res, BATTLE_RECORDER_RESOURCE_BG_BATTLE_VIDEO_SEARCH_AREA, work->heapId);

    str = GFL_StringBufCreate(0x80, work->heapId);
    player = GetGameDataPlayerInfo(p_param->gameData);
    country = UnityTowerVisitor_GetCountry(player);
    area = UnityTowerVisitor_GetProvince(player);
    wordSet = BattleRecorderResource_GetWordSet(p_param->res);
    src = GFL_MessageDataLoadStringBufferNew(msg, 0x7d);
    if (!CountryHasProvinces(country)) {
        loadCountryToStringBuffer(wordSet, 0, country);
    } else {
        loadCountryAreaToStringBuffer(wordSet, 0, country, area);
    }
    GFL_WordSetFormatStringBuffer(wordSet, str, src);
    GFL_StringBufFree(src);

    work->listData = ListMenuCore_CreateOptionList(1, work->heapId);
    ListMenuCore_AppendStringBufOption(work->listData, str, 0, work->heapId);
    GFL_StringBufFree(str);

    param = sBattleRecorderBattleVideoSearchAreaListParam;
    param.list = (const BattleRecorderListItem *)work->listData;
    param.listMax = 1;
    param.res = p_param->res;
    param.unit = p_param->unit;
    work->p_list = BattleRecorderList_Init(&param, work->heapId);

    MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
    BattleRecorderResource_GetObjData(p_param->res, BATTLE_RECORDER_RESOURCE_OBJ_CONTROLS_S, &obj);
    for (i = 0; i < 1; i++) {
        setup.x = sBattleRecorderBattleVideoSearchAreaBtns[i].x;
        setup.y = sBattleRecorderBattleVideoSearchAreaBtns[i].y;
        setup.sequence = sBattleRecorderBattleVideoSearchAreaBtns[i].animSequence;
        setup.priority = 1;
        work->button[i] = BattleRecorderButton_InitEx(&setup, sBattleRecorderBattleVideoSearchAreaBtns[i].messageID, 96,
                                                      CELL_ACTOR_SURFACE_SUB, p_param->unit, work->bmpoam, font, msg,
                                                      &obj, work->heapId);
    }
    return TRUE;
}

static BOOL BattleRecorderBattleVideoSearch_AreaExit(BattleRecorderBattleVideoSearchWork *work,
                                                     BattleRecorderBattleVideoSearchProcParam *param) {
    if (work->button[BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_BUTTON_RETURN] != NULL) {
        BattleRecorderButton_Exit(work->button[BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_BUTTON_RETURN]);
        work->button[BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_BUTTON_RETURN] = NULL;
    }
    BattleRecorderList_Exit(work->p_list);
    work->p_list = NULL;
    ListMenuCore_FreeOptionList(work->listData);
    work->listData = NULL;
    BattleRecorderResource_UnloadBG(param->res, BATTLE_RECORDER_RESOURCE_BG_BATTLE_VIDEO_SEARCH_AREA);
    GFL_BGSystemLoadScript(4);
    return TRUE;
}

static BOOL BattleRecorderBattleVideoSearch_AreaMain(BattleRecorderBattleVideoSearchWork *work,
                                                     BattleRecorderBattleVideoSearchProcParam *param) {
    u32 select;
    u32 x;
    u32 y;
    BOOL isReturn;

    BattleRecorderList_Main(work->p_list);
    select = BattleRecorderList_GetSelect(work->p_list);
    isReturn = GFL_HIDGetTouchPressedPoint(&x, &y);
    isReturn &= BattleRecorderButton_GetTrg(work->button[BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_BUTTON_RETURN], x, y);

    if (select != BATTLE_RECORDER_LIST_SELECT_NONE) {
        u32 x;
        u32 y;
        BattleRecorderPoint pos;
        PlayerInfo *player;
        u32 country;

        GFL_HIDGetTouchPressedPoint(&x, &y);
        pos.x = x;
        pos.y = y;
        BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_SPREAD,
                                       &pos);
        player = GetGameDataPlayerInfo(param->gameData);
        country = UnityTowerVisitor_GetCountry(player);
        param->search.area = UnityTowerVisitor_GetProvince(player);
        param->search.country = country;
        BattleRecorderBattleVideoSearch_PrintMainDisplay(work, param, BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_MENU_AREA);
        work->nextPage = BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_PAGE_MENU;
        return TRUE;
    } else if (isReturn) {
        u32 x;
        u32 y;
        BattleRecorderPoint pos;

        GFL_HIDGetTouchPressedPoint(&x, &y);
        pos.x = x;
        pos.y = y;
        BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_SPREAD,
                                       &pos);
        work->nextPage = BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_PAGE_MENU;
        return TRUE;
    }
    return FALSE;
}

// The main screen: the captions of the things to search by, and nothing chosen
static void BattleRecorderBattleVideoSearch_CreateMainDisplay(BattleRecorderBattleVideoSearchWork *work,
                                                              BattleRecorderBattleVideoSearchProcParam *param) {
    Font *font;
    MessageData *msg;
    int i;

    font = BattleRecorderResource_GetFont(param->res);
    msg = BattleRecorderResource_GetMessageData(param->res);
    BattleRecorderResource_LoadBG(param->res, BATTLE_RECORDER_RESOURCE_BG_BATTLE_VIDEO_SEARCH_MAIN, work->heapId);

    for (i = 0; i < BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_MESSAGE_WINDOW_MAX; i++) {
        const BattleRecorderBattleVideoSearchMessageWindowData *data = &sBattleRecorderBattleVideoSearchMessageWins[i];

        work->messageWindow[i] =
            BattleRecorderMessageWindow_Init(1, data->x, data->y, data->w, data->h, 14, work->que, work->heapId);
        BattleRecorderMessageWindow_SetPosition(work->messageWindow[i], 0, 1,
                                                BATTLE_RECORDER_MESSAGE_WINDOW_POSITION_ABSOLUTE);
        BattleRecorderMessageWindow_Print(work->messageWindow[i], msg, data->messageID, font,
                                          BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_PRINT_COLOR);
    }
}

static void BattleRecorderBattleVideoSearch_DeleteMainDisplay(BattleRecorderBattleVideoSearchWork *work,
                                                              BattleRecorderBattleVideoSearchProcParam *param) {
    int i;

    for (i = 0; i < BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_MESSAGE_WINDOW_MAX; i++) {
        if (work->messageWindow[i] != NULL) {
            BattleRecorderMessageWindow_Exit(work->messageWindow[i]);
            work->messageWindow[i] = NULL;
        }
    }
    BattleRecorderResource_UnloadBG(param->res, BATTLE_RECORDER_RESOURCE_BG_BATTLE_VIDEO_SEARCH_MAIN);
    GFL_BGSystemLoadScript(1);
}

// Prints the choice of a thing to search by on the main screen
static void BattleRecorderBattleVideoSearch_PrintMainDisplay(BattleRecorderBattleVideoSearchWork *work,
                                                             BattleRecorderBattleVideoSearchProcParam *param,
                                                             u32 menu) {
    Font *font;
    MessageData *msg;

    font = BattleRecorderResource_GetFont(param->res);
    msg = BattleRecorderResource_GetMessageData(param->res);

    switch (menu) {
    case BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_MENU_MODE:
        if (param->search.mode != BATTLE_RECORDER_NET_VIDEO_SEARCH_MODE_NONE) {
            BattleRecorderMessageWindow_Print(
                work->messageWindow[BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_WINDOW_MODE_CHOICE], msg,
                0xcd + param->search.mode, font, BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_PRINT_COLOR);
        } else {
            BattleRecorderMessageWindow_Print(
                work->messageWindow[BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_WINDOW_MODE_CHOICE], msg, 0x75, font,
                BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_PRINT_COLOR);
        }
        break;
    case BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_MENU_POKEMON:
        if (param->search.monsno != BATTLE_RECORDER_NET_VIDEO_SEARCH_MONSNO_NONE) {
            BattleRecorderMessageWindow_Print(
                work->messageWindow[BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_WINDOW_POKEMON_CHOICE],
                g_PMLSpeciesNamesResident, param->search.monsno, font, BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_PRINT_COLOR);
        } else {
            BattleRecorderMessageWindow_Print(
                work->messageWindow[BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_WINDOW_POKEMON_CHOICE], msg, 0x75, font,
                BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_PRINT_COLOR);
        }
        break;
    case BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_MENU_AREA:
        if (param->search.country == BATTLE_RECORDER_NET_VIDEO_SEARCH_AREA_NONE &&
            param->search.area == BATTLE_RECORDER_NET_VIDEO_SEARCH_AREA_NONE) {
            BattleRecorderMessageWindow_Print(
                work->messageWindow[BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_WINDOW_AREA_CHOICE], msg, 0x75, font,
                BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_PRINT_COLOR);
        } else {
            WordSet *wordSet = BattleRecorderResource_GetWordSet(param->res);
            StringBuf *src = GFL_MessageDataLoadStringBufferNew(msg, 0x18);
            StringBuf *str = GFL_StringBufCreate(0x80, work->heapId);

            if (!CountryHasProvinces(param->search.country)) {
                loadCountryToStringBuffer(wordSet, 0, param->search.country);
            } else {
                loadCountryAreaToStringBuffer(wordSet, 0, param->search.country, param->search.area);
            }
            GFL_WordSetFormatStringBuffer(wordSet, str, src);
            BattleRecorderMessageWindow_PrintBuf(
                work->messageWindow[BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_WINDOW_AREA_CHOICE], str, font,
                BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_PRINT_COLOR);
            GFL_StringBufFree(src);
            GFL_StringBufFree(str);
        }
        break;
    }
}

// The line of the menu that the touch is on, or BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_MENU_COUNT
static u32 BattleRecorderBattleVideoSearch_GetTrgMenu(void) {
    u32 x;
    u32 y;
    int i;

    if (GFL_HIDGetTouchPressedPoint(&x, &y)) {
        for (i = 0; i < BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_MENU_COUNT; i++) {
            const BattleRecorderRect *rect = &sBattleRecorderBattleVideoSearchMenuRects[i];

            if ((u32)(x - rect->left) <= (u32)(rect->right - rect->left) &&
                (u32)(y - rect->top) <= (u32)(rect->bottom - rect->top)) {
                return i;
            }
        }
    }
    return BATTLE_RECORDER_BATTLE_VIDEO_SEARCH_MENU_COUNT;
}
