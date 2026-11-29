#include "types.h"
#include "app/pokedex/pokedex_detail.h"
#include "app/pokedex/pokedex_info.h"
#include "app/ui/ui_scene.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "nitro/fx.h"
#include "nnsys/g2d.h"
#include "system/game/game_data.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_gf_font.h"

// The detail screen's info page, which the ROM does not name: the Pokémon's entry on both screens, from overlay 296,
// with buttons for the languages it has been seen in, which show the entry on the sub screen in that language

#define LANGUAGE_BUTTON_COUNT 6
// No language button is pushed, or the entry is in the game's language
#define LANGUAGE_NONE LANGUAGE_BUTTON_COUNT

#define SPECIES_SPINDA 327

enum {
    INFO_SEQUENCE_INIT,
    INFO_SEQUENCE_FADE_IN,
    INFO_SEQUENCE_WAIT_FADE_IN,
    INFO_SEQUENCE_MAIN,
    INFO_SEQUENCE_WAIT_FADE_OUT,
    INFO_SEQUENCE_EXIT,
};

// How the page ends
enum {
    INFO_EXIT_NONE,
    INFO_EXIT_PAGE,
    INFO_EXIT_SCREEN,
};

// A language button's animation
enum {
    BUTTON_IDLE,
    BUTTON_PUSHED,
    BUTTON_WAIT_ANIM,
    BUTTON_DONE,
};

typedef struct {
    u8 x;
    u8 y;
    u8 rect[4];
    u8 anim;
    u8 pushedAnim;
    u8 language;
} LanguageButtonData;

typedef struct {
    CellActor *actor;
    // The touch area: x, y, width and height
    u8 rect[4];
    u16 anim;
    u16 pushedAnim;
    u8 language;
    int state;
} LanguageButton;

typedef struct {
    TCB *vblankTcb;
    PokedexInfo *infoMain;
    PokedexInfo *infoSub;
    PokedexDetailBlend *blendMain;
    PokedexDetailBlend *blendSub;
    int exit;
    BOOL inputEnabled;
    LanguageButton buttons[LANGUAGE_BUTTON_COUNT];
    // The button being pushed, and the button of the language shown
    int pushed;
    int language;
    u32 palette;
    u32 chars;
    u32 cellAnims;
    // The shown language's button glows between two palettes
    u16 glowPalettes[2][16];
    u16 glowPalette[16];
    int glowPhase;
    BOOL glowStart;
    Font *font;
    MessageData *messageData[3];
} PokedexDetailInfoWork;

static BOOL PokedexDetailInfo_Init(PokedexDetailProcSystem *sys, int *seq, void *param, void *work,
                                   PokedexDetailCommon *common);
static BOOL PokedexDetailInfo_Exit(PokedexDetailProcSystem *sys, int *seq, void *param, void *work,
                                   PokedexDetailCommon *common);
static BOOL PokedexDetailInfo_Main(PokedexDetailProcSystem *sys, int *seq, void *param, void *work,
                                   PokedexDetailCommon *common);
static void PokedexDetailInfo_Command(PokedexDetailProcSystem *sys, int *seq, void *param, void *work,
                                      PokedexDetailCommon *common, int command);
static void PokedexDetailInfo_VBlank(TCB *tcb, void *data);
static BOOL PokedexDetailInfo_CheckTouch(PokedexDetailInfoParam *param, PokedexDetailInfoWork *work,
                                         PokedexDetailCommon *common);
static BOOL PokedexDetailInfo_CheckKeys(PokedexDetailInfoParam *param, PokedexDetailInfoWork *work,
                                        PokedexDetailCommon *common);
static void PokedexDetailInfo_ChangePokemon(PokedexDetailInfoParam *param, PokedexDetailInfoWork *work,
                                            PokedexDetailCommon *common);
static void PokedexDetailInfo_SetLanguage(PokedexDetailInfoParam *param, PokedexDetailInfoWork *work,
                                          PokedexDetailCommon *common, int language);
static void PokedexDetailInfo_CreateButtons(PokedexDetailInfoParam *param, PokedexDetailInfoWork *work,
                                            PokedexDetailCommon *common);
static void PokedexDetailInfo_FreeButtons(PokedexDetailInfoParam *param, PokedexDetailInfoWork *work,
                                          PokedexDetailCommon *common);
static void PokedexDetailInfo_UpdateButton(PokedexDetailInfoParam *param, PokedexDetailInfoWork *work,
                                           PokedexDetailCommon *common);
static void PokedexDetailInfo_ResetButtons(PokedexDetailInfoParam *param, PokedexDetailInfoWork *work,
                                           PokedexDetailCommon *common, const BOOL *visible);
static void PokedexDetailInfo_GetPokemon(PokedexDetailInfoParam *param, PokedexDetailInfoWork *work,
                                         PokedexDetailCommon *common, u16 *species, u16 *form, u16 *sex, u16 *rare,
                                         u32 *personality, BOOL *caught, BOOL *languages);
static void PokedexDetailInfo_InitGlow(PokedexDetailInfoParam *param, PokedexDetailInfoWork *work,
                                       PokedexDetailCommon *common);
static void PokedexDetailInfo_FreeGlow(PokedexDetailInfoParam *param, PokedexDetailInfoWork *work,
                                       PokedexDetailCommon *common);
static void PokedexDetailInfo_StartGlow(PokedexDetailInfoParam *param, PokedexDetailInfoWork *work,
                                        PokedexDetailCommon *common);
static void PokedexDetailInfo_StopGlow(PokedexDetailInfoParam *param, PokedexDetailInfoWork *work,
                                       PokedexDetailCommon *common);
static void PokedexDetailInfo_UpdateGlow(PokedexDetailInfoParam *param, PokedexDetailInfoWork *work,
                                         PokedexDetailCommon *common);

const PokedexDetailProcFuncs POKEDEX_DETAIL_INFO_PROC_FUNCS = {
    PokedexDetailInfo_Init, PokedexDetailInfo_Main, PokedexDetailInfo_Exit, PokedexDetailInfo_Command, NULL,
};

// The buttons of Japanese, French, German, Italian, Spanish and Korean
static const LanguageButtonData sPokedexDetailInfoLanguageButtons[LANGUAGE_BUTTON_COUNT] = {
    { 2, 91, { 2, 91, 16, 15 }, 8, 15, 1 },    { 17, 91, { 19, 91, 20, 15 }, 9, 16, 3 },
    { 38, 91, { 40, 91, 20, 15 }, 10, 27, 5 }, { 59, 91, { 61, 91, 20, 15 }, 11, 17, 4 },
    { 80, 91, { 82, 91, 20, 15 }, 12, 18, 7 }, { 101, 91, { 103, 91, 20, 15 }, 13, 19, 8 },
};

void PokedexDetailInfo_InitParam(PokedexDetailInfoParam *param, HeapID heapId) {
    param->heapId = heapId;
}

static BOOL PokedexDetailInfo_Init(PokedexDetailProcSystem *sys, int *seq, void *param_, void *data,
                                   PokedexDetailCommon *common) {
    PokedexDetailInfoParam *param = param_;
    PokedexDetailInfoWork *work;

    GFL_OvlLoad(OVERLAY_APP_UI);
    GFL_OvlLoad(OVERLAY_POKEDEX_INFO);
    work = PokedexDetailProcSystem_AllocWork(sys, sizeof(PokedexDetailInfoWork), param->heapId);
    MI_CpuFill8(work, 0, sizeof(PokedexDetailInfoWork));
    work->vblankTcb = GFL_VBlankTCBAdd(PokedexDetailInfo_VBlank, work, 1);
    work->pushed = LANGUAGE_NONE;
    work->language = LANGUAGE_NONE;
    work->glowStart = FALSE;
    work->blendMain = PokedexDetailBlend_Create(param->heapId);
    work->blendSub = PokedexDetailBlend_Create(param->heapId);
    PokedexDetailBlend_InitPlanes(work->blendMain);
    PokedexDetailBlend_InitPlanes(work->blendSub);
    PokedexDetailBlend_SetOut(0, work->blendMain);
    PokedexDetailBlend_SetOut(1, work->blendSub);
    work->exit = INFO_EXIT_NONE;
    work->inputEnabled = TRUE;
    return TRUE;
}

static BOOL PokedexDetailInfo_Exit(PokedexDetailProcSystem *sys, int *seq, void *param_, void *data,
                                   PokedexDetailCommon *common) {
    PokedexDetailInfoParam *param = param_;
    PokedexDetailInfoWork *work = data;

    PokedexDetailInfo_StopGlow(param, work, common);
    PokedexDetailInfo_FreeGlow(param, work, common);
    PokedexInfo_Free(work->infoSub);
    PokedexInfo_Free(work->infoMain);
    PokedexDetailInfo_FreeButtons(param, work, common);
    GFL_FontFree(work->font);
    GFL_MessageDataFree(work->messageData[2]);
    GFL_MessageDataFree(work->messageData[1]);
    GFL_MessageDataFree(work->messageData[0]);
    PokedexDetailBlend_Free(work->blendSub);
    PokedexDetailBlend_Free(work->blendMain);
    GFL_TCBRemove(work->vblankTcb);
    PokedexDetailProcSystem_FreeWork(sys);
    GFL_OvlUnload(OVERLAY_POKEDEX_INFO);
    GFL_OvlUnload(OVERLAY_APP_UI);
    return TRUE;
}

static BOOL PokedexDetailInfo_Main(PokedexDetailProcSystem *sys, int *seq, void *param_, void *data,
                                   PokedexDetailCommon *common) {
    PokedexDetailInfoParam *param = param_;
    PokedexDetailInfoWork *work = data;
    PokedexDetailTouchbar *touchbar = PokedexDetailCommon_GetTouchbar(common);
    PokedexDetailHeadbar *headbar = PokedexDetailCommon_GetHeadbar(common);

    switch (*seq) {
    case INFO_SEQUENCE_INIT: {
        u8 bg;
        PokemonDexSave *pokedex;
        CellActorUnit *unit;
        BOOL national;
        u16 species;
        u16 form;
        u16 sex;
        u16 rare;
        u32 personality;
        BOOL caught;
        BOOL languages[LANGUAGE_BUTTON_COUNT];

        *seq = INFO_SEQUENCE_FADE_IN;
        work->font = GFL_FontCreate(ARCID_FONT, 0, 1, FALSE, param->heapId);
        work->messageData[0] =
            GFL_MessageSystemLoadData(TRUE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_SPECIES_CATEGORIES, param->heapId);
        work->messageData[1] =
            GFL_MessageSystemLoadData(TRUE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_POKEDEX_HEIGHTS, param->heapId);
        work->messageData[2] =
            GFL_MessageSystemLoadData(TRUE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_POKEDEX_WEIGHTS, param->heapId);
        for (bg = 0; bg <= 7; bg++) {
            if (bg != 1 && bg != 5) {
                GFL_BGSystemMoveBG(bg, BG_MOVE_SET_X, 0);
                GFL_BGSystemMoveBG(bg, BG_MOVE_SET_Y, 0);
                GFL_BGSystemClearBG(bg);
            }
        }

        if (PokedexDetailTouchbar_GetState(touchbar) != POKEDEX_DETAIL_TOUCHBAR_SHOWN) {
            PokedexDetailTouchbar_SetType(touchbar, POKEDEX_DETAIL_TOUCHBAR_GENERAL, POKEDEX_DETAIL_PAGE_INFO - 1,
                                          PokedexDetailCommon_GetCount(common) > 1 ? TRUE : FALSE);
            PokedexDetailTouchbar_Appear(touchbar, 0);
        } else {
            PokedexDetailTouchbar_SetPage(touchbar, POKEDEX_DETAIL_PAGE_INFO - 1);
        }
        PokedexDetailTouchbar_SetActive(touchbar, FALSE);
        PokedexDetailTouchbar_SetCheck(
            touchbar, GameData_IsShortcutRegistered(PokedexDetailCommon_GetGameData(common), SHORTCUT_POKEDEX_INFO));
        if (PokedexDetailHeadbar_GetState(headbar) != POKEDEX_DETAIL_TOUCHBAR_SHOWN) {
            PokedexDetailHeadbar_SetTitle(headbar, 0);
            PokedexDetailHeadbar_Appear(headbar);
        }

        PokedexDetailInfo_CreateButtons(param, work, common);
        pokedex = GameData_GetPokedex(PokedexDetailCommon_GetGameData(common));
        unit = PokedexDetailGraphic_GetCellActorUnit(PokedexDetailCommon_GetGraphic(common));
        switch (PokemonDex_GetMode(pokedex)) {
        case DEX_REGIONAL:
            national = FALSE;
            break;
        case DEX_NATIONAL:
            national = TRUE;
            break;
        case DEX_HABITAT:
            national = PokemonDex_IsNationalObtained(pokedex);
            break;
        }
        PokedexDetailInfo_GetPokemon(param, work, common, &species, &form, &sex, &rare, &personality, &caught,
                                     languages);
        work->infoMain = PokedexInfo_Create(param->heapId, species, form, sex, rare, personality, national, caught, 2,
                                            0, 1, unit, work->font, PokedexDetailCommon_GetPrintQueue(common),
                                            work->messageData[0], work->messageData[1], work->messageData[2]);
        work->infoSub = PokedexInfo_Create(param->heapId, species, form, sex, rare, personality, national, caught, 2, 1,
                                           1, unit, work->font, PokedexDetailCommon_GetPrintQueue(common),
                                           work->messageData[0], work->messageData[1], work->messageData[2]);
        PokedexInfo_Hide(work->infoSub);
        PokedexDetailInfo_ResetButtons(param, work, common, languages);
        PokedexDetailInfo_InitGlow(param, work, common);
        PokedexDetailInfo_StartGlow(param, work, common);
        break;
    }
    case INFO_SEQUENCE_FADE_IN:
        *seq = INFO_SEQUENCE_WAIT_FADE_IN;
        PokedexDetailBlend_StartIn(work->blendMain);
        PokedexDetailBlend_StartIn(work->blendSub);
        break;
    case INFO_SEQUENCE_WAIT_FADE_IN:
        if (!PokedexDetailBlend_IsActive(work->blendMain) &&
            PokedexDetailTouchbar_GetState(touchbar) == POKEDEX_DETAIL_TOUCHBAR_SHOWN &&
            PokedexDetailHeadbar_GetState(headbar) == POKEDEX_DETAIL_TOUCHBAR_SHOWN) {
            PokedexDetailTouchbar_Unlock(touchbar);
            PokedexDetailTouchbar_SetActive(touchbar, TRUE);
            *seq = INFO_SEQUENCE_MAIN;
        }
        break;
    case INFO_SEQUENCE_MAIN:
        if (work->exit != INFO_EXIT_NONE) {
            *seq = INFO_SEQUENCE_WAIT_FADE_OUT;
            PokedexDetailBlend_StartOut(work->blendMain);
            PokedexDetailBlend_StartOut(work->blendSub);
            PokedexDetailHeadbar_Disappear(headbar);
            if (work->exit == INFO_EXIT_SCREEN) {
                PokedexDetailTouchbar_Disappear(touchbar, 0);
            }
        } else if (!PokedexDetailTouchbar_IsArrowTriggered(touchbar) && work->inputEnabled) {
            if (!PokedexDetailInfo_CheckTouch(param, work, common)) {
                PokedexDetailInfo_CheckKeys(param, work, common);
            }
        }
        break;
    case INFO_SEQUENCE_WAIT_FADE_OUT:
        if (!PokedexDetailBlend_IsActive(work->blendMain) && !PokedexDetailBlend_IsActive(work->blendSub) &&
            PokedexDetailHeadbar_GetState(headbar) == POKEDEX_DETAIL_TOUCHBAR_HIDDEN) {
            if (work->exit == INFO_EXIT_SCREEN) {
                if (PokedexDetailTouchbar_GetState(touchbar) == POKEDEX_DETAIL_TOUCHBAR_HIDDEN) {
                    *seq = INFO_SEQUENCE_EXIT;
                }
            } else {
                *seq = INFO_SEQUENCE_EXIT;
            }
        }
        break;
    case INFO_SEQUENCE_EXIT:
        return TRUE;
    }

    if (*seq >= INFO_SEQUENCE_WAIT_FADE_IN) {
        PokedexDetailInfo_UpdateButton(param, work, common);
        PokedexInfo_Update(work->infoMain);
        PokedexInfo_Update(work->infoSub);
        if (work->pushed == LANGUAGE_NONE) {
            PokedexDetailInfo_UpdateGlow(param, work, common);
        }
    }
    PokedexDetailBlend_Update(work->blendMain, work->blendSub);
    return FALSE;
}

static void PokedexDetailInfo_Command(PokedexDetailProcSystem *sys, int *seq, void *param, void *data,
                                      PokedexDetailCommon *common, int command) {
    PokedexDetailInfoWork *work = data;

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
        case POKEDEX_DETAIL_COMMAND_MAP_TOUCH:
        case POKEDEX_DETAIL_COMMAND_VOICE_TOUCH:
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
        case POKEDEX_DETAIL_COMMAND_MAP:
        case POKEDEX_DETAIL_COMMAND_VOICE:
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
                PokedexDetailInfo_ChangePokemon(param, work, common);
            }
            break;
        }
        case POKEDEX_DETAIL_COMMAND_CUR_U_TOUCH: {
            u16 species = PokedexDetailCommon_GetSpecies(common);

            PokedexDetailCommon_GoPrevious(common);
            if (species != PokedexDetailCommon_GetSpecies(common)) {
                PokedexDetailInfo_ChangePokemon(param, work, common);
            }
            break;
        }
        }

        switch (command) {
        case POKEDEX_DETAIL_COMMAND_NONE:
            break;
        case POKEDEX_DETAIL_COMMAND_CLOSE:
        case POKEDEX_DETAIL_COMMAND_RETURN:
            work->exit = INFO_EXIT_SCREEN;
            break;
        case POKEDEX_DETAIL_COMMAND_MAP:
        case POKEDEX_DETAIL_COMMAND_VOICE:
        case POKEDEX_DETAIL_COMMAND_FORM:
            work->exit = INFO_EXIT_PAGE;
            break;
        case POKEDEX_DETAIL_COMMAND_CUR_D:
            PokedexDetailTouchbar_Unlock(touchbar);
            break;
        case POKEDEX_DETAIL_COMMAND_CUR_U:
            PokedexDetailTouchbar_Unlock(touchbar);
            break;
        case POKEDEX_DETAIL_COMMAND_CHECK:
            GameData_SetKeyItemRegistration(PokedexDetailCommon_GetGameData(common), SHORTCUT_POKEDEX_INFO,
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

static void PokedexDetailInfo_VBlank(TCB *tcb, void *data) {
}

static BOOL PokedexDetailInfo_CheckTouch(PokedexDetailInfoParam *param, PokedexDetailInfoWork *work,
                                         PokedexDetailCommon *common) {
    PokedexDetailTouchbar *touchbar = PokedexDetailCommon_GetTouchbar(common);
    BOOL pushed = FALSE;

    if (work->pushed == LANGUAGE_NONE) {
        u32 x;
        u32 y;

        if (GFL_HIDGetTouchPressedPoint(&x, &y)) {
            u8 i;

            for (i = 0; i < LANGUAGE_BUTTON_COUNT; i++) {
                if (CellActor_IsVisible(work->buttons[i].actor) && work->buttons[i].rect[0] <= x &&
                    x < work->buttons[i].rect[0] + work->buttons[i].rect[2] && work->buttons[i].rect[1] <= y &&
                    y < work->buttons[i].rect[1] + work->buttons[i].rect[3]) {
                    if (work->language != i) {
                        work->pushed = i;
                        pushed = TRUE;
                    }
                    break;
                }
            }
        }
    }

    if (pushed) {
        PokedexDetailInfo_SetLanguage(param, work, common, work->pushed);
        work->buttons[work->pushed].state = BUTTON_PUSHED;
        CellActor_SetSequence(work->buttons[work->pushed].actor, work->buttons[work->pushed].pushedAnim);
        GFL_SoundSEPlay(SEQ_SE_SELECT3);
        GCTX_HIDSetUsingTouch(TRUE);
        PokedexDetailTouchbar_SetActive(touchbar, FALSE);
    }
    return pushed;
}

// L and R move to the previous and next language seen, and with none chosen yet, A or either of them to the first
static BOOL PokedexDetailInfo_CheckKeys(PokedexDetailInfoParam *param, PokedexDetailInfoWork *work,
                                        PokedexDetailCommon *common) {
    PokedexDetailTouchbar *touchbar = PokedexDetailCommon_GetTouchbar(common);
    BOOL pushed = FALSE;

    if (work->pushed == LANGUAGE_NONE) {
        u32 typed = GCTX_HIDGetTypedKeys();
        u32 pressed = GCTX_HIDGetPressedKeys();
        u8 i;

        if (work->language == LANGUAGE_NONE) {
            if ((typed & (PAD_BUTTON_L | PAD_BUTTON_R)) || (pressed & PAD_BUTTON_A)) {
                for (i = 0; i < LANGUAGE_BUTTON_COUNT; i++) {
                    if (CellActor_IsVisible(work->buttons[i].actor)) {
                        work->pushed = i;
                        pushed = TRUE;
                        break;
                    }
                }
            }
        } else if ((typed & PAD_BUTTON_R) || (pressed & PAD_BUTTON_A)) {
            for (i = 1; i < LANGUAGE_BUTTON_COUNT; i++) {
                u8 button = (work->language + i) % LANGUAGE_BUTTON_COUNT;

                if (CellActor_IsVisible(work->buttons[button].actor)) {
                    work->pushed = button;
                    pushed = TRUE;
                    break;
                }
            }
        } else if (typed & PAD_BUTTON_L) {
            for (i = 1; i < LANGUAGE_BUTTON_COUNT; i++) {
                u8 button = (work->language + LANGUAGE_BUTTON_COUNT - i) % LANGUAGE_BUTTON_COUNT;

                if (CellActor_IsVisible(work->buttons[button].actor)) {
                    work->pushed = button;
                    pushed = TRUE;
                    break;
                }
            }
        }
    }

    if (pushed) {
        PokedexDetailInfo_SetLanguage(param, work, common, work->pushed);
        work->buttons[work->pushed].state = BUTTON_PUSHED;
        CellActor_SetSequence(work->buttons[work->pushed].actor, work->buttons[work->pushed].pushedAnim);
        GFL_SoundSEPlay(SEQ_SE_SELECT3);
        GCTX_HIDSetUsingTouch(FALSE);
        PokedexDetailTouchbar_SetActive(touchbar, FALSE);
    }
    return pushed;
}

// Shows the Pokémon the list moved to, in the game's language unless it has been seen in the one shown
static void PokedexDetailInfo_ChangePokemon(PokedexDetailInfoParam *param, PokedexDetailInfoWork *work,
                                            PokedexDetailCommon *common) {
    BOOL ownLanguage;
    u16 species;
    u16 form;
    u16 sex;
    u16 rare;
    u32 personality;
    BOOL caught;
    BOOL languages[LANGUAGE_BUTTON_COUNT];

    PokedexDetailInfo_GetPokemon(param, work, common, &species, &form, &sex, &rare, &personality, &caught, languages);
    ownLanguage = TRUE;
    PokedexInfo_SetPokemon(work->infoMain, species, form, sex, rare, personality, caught);
    if (work->language != LANGUAGE_NONE) {
        if (languages[work->language]) {
            ownLanguage = FALSE;
        } else {
            PokedexDetailInfo_StopGlow(param, work, common);
            work->language = LANGUAGE_NONE;
        }
    }
    if (ownLanguage) {
        PokedexInfo_Hide(work->infoSub);
    } else {
        PokedexInfo_SetPokemonInLanguage(work->infoSub, species, form, sex, rare, personality, caught, work->language);
    }
    PokedexDetailInfo_ResetButtons(param, work, common, languages);
}

static void PokedexDetailInfo_SetLanguage(PokedexDetailInfoParam *param, PokedexDetailInfoWork *work,
                                          PokedexDetailCommon *common, int language) {
    if (work->language != language) {
        if (work->language == LANGUAGE_NONE) {
            u16 species;
            u16 form;
            u16 sex;
            u16 rare;
            u32 personality;
            BOOL caught;
            BOOL languages[LANGUAGE_BUTTON_COUNT];

            PokedexDetailInfo_GetPokemon(param, work, common, &species, &form, &sex, &rare, &personality, &caught,
                                         languages);
            PokedexInfo_SetPokemonInLanguage(work->infoSub, species, form, sex, rare, personality, caught, language);
            PokedexInfo_Show(work->infoSub);
        } else {
            PokedexInfo_SetLanguage(work->infoSub, language);
        }
        PokedexDetailInfo_StopGlow(param, work, common);
        work->language = language;
        PokedexDetailInfo_StartGlow(param, work, common);
    }
}

static void PokedexDetailInfo_CreateButtons(PokedexDetailInfoParam *param, PokedexDetailInfoWork *work,
                                            PokedexDetailCommon *common) {
    PokedexDetailTouchbar *touchbar = PokedexDetailCommon_GetTouchbar(common);
    CellActorUnit *unit = PokedexDetailGraphic_GetCellActorUnit(PokedexDetailCommon_GetGraphic(common));
    CellActorSurface surface = CELL_ACTOR_SURFACE_MAIN;
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEDEX_GRA, param->heapId);
    CellActorSetup setup;
    u8 i;

    work->palette = PokedexDetailTouchbar_GetIconPalette(touchbar);
    work->chars = CellActorSystem_LoadChars(arc, 13, FALSE, CELL_ACTOR_VRAM_MAIN, param->heapId);
    work->cellAnims = CellActorSystem_LoadCellAnims(arc, 28, 45, param->heapId);
    GFL_ArcToolFree(arc);

    for (i = 0; i < LANGUAGE_BUTTON_COUNT; i++) {
        MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
        work->buttons[i].rect[0] = sPokedexDetailInfoLanguageButtons[i].rect[0];
        work->buttons[i].rect[1] = sPokedexDetailInfoLanguageButtons[i].rect[1];
        work->buttons[i].rect[2] = sPokedexDetailInfoLanguageButtons[i].rect[2];
        work->buttons[i].rect[3] = sPokedexDetailInfoLanguageButtons[i].rect[3];
        work->buttons[i].anim = sPokedexDetailInfoLanguageButtons[i].anim;
        work->buttons[i].pushedAnim = sPokedexDetailInfoLanguageButtons[i].pushedAnim;
        work->buttons[i].language = sPokedexDetailInfoLanguageButtons[i].language;
        work->buttons[i].state = BUTTON_IDLE;
        setup.x = sPokedexDetailInfoLanguageButtons[i].x;
        setup.y = sPokedexDetailInfoLanguageButtons[i].y;
        setup.sequence = work->buttons[i].anim;
        work->buttons[i].actor =
            CellActor_Create(unit, work->chars, work->palette, work->cellAnims, &setup, surface, param->heapId);
        CellActor_SetAutoAnim(work->buttons[i].actor, TRUE);
        CellActor_SetObjMode(work->buttons[i].actor, 1);
    }
}

static void PokedexDetailInfo_FreeButtons(PokedexDetailInfoParam *param, PokedexDetailInfoWork *work,
                                          PokedexDetailCommon *common) {
    u8 i;

    for (i = 0; i < LANGUAGE_BUTTON_COUNT; i++) {
        CellActor_Delete(work->buttons[i].actor);
    }
    CellActorSystem_FreeChars(work->chars);
    CellActorSystem_FreeCellAnims(work->cellAnims);
}

static void PokedexDetailInfo_UpdateButton(PokedexDetailInfoParam *param, PokedexDetailInfoWork *work,
                                           PokedexDetailCommon *common) {
    PokedexDetailTouchbar *touchbar = PokedexDetailCommon_GetTouchbar(common);

    if (work->pushed != LANGUAGE_NONE) {
        u8 i = work->pushed;

        switch (work->buttons[i].state) {
        case BUTTON_IDLE:
            break;
        case BUTTON_PUSHED:
            work->buttons[i].state = BUTTON_WAIT_ANIM;
            break;
        case BUTTON_WAIT_ANIM:
            if (!CellActor_IsAnimActive(work->buttons[i].actor)) {
                work->buttons[i].state = BUTTON_DONE;
            }
            break;
        case BUTTON_DONE:
            CellActor_SetSequence(work->buttons[i].actor, work->buttons[i].anim);
            work->buttons[i].state = BUTTON_IDLE;
            work->pushed = LANGUAGE_NONE;
            PokedexDetailTouchbar_SetActive(touchbar, TRUE);
            break;
        }
    }
}

// Shows the buttons of the languages the Pokémon has been seen in
static void PokedexDetailInfo_ResetButtons(PokedexDetailInfoParam *param, PokedexDetailInfoWork *work,
                                           PokedexDetailCommon *common, const BOOL *visible) {
    u8 i;

    for (i = 0; i < LANGUAGE_BUTTON_COUNT; i++) {
        CellActor_SetVisible(work->buttons[i].actor, visible[i]);
        work->buttons[i].state = BUTTON_IDLE;
        CellActor_SetSequence(work->buttons[i].actor, work->buttons[i].anim);
    }
    work->pushed = LANGUAGE_NONE;
}

static void PokedexDetailInfo_GetPokemon(PokedexDetailInfoParam *param, PokedexDetailInfoWork *work,
                                         PokedexDetailCommon *common, u16 *species, u16 *form, u16 *sex, u16 *rare,
                                         u32 *personality, BOOL *caught, BOOL *languages) {
    PokemonDexSave *pokedex = GameData_GetPokedex(PokedexDetailCommon_GetGameData(common));
    u16 shown = PokedexDetailCommon_GetSpecies(common);
    u32 shownForm;
    u32 shownSex;
    u32 shownRare;
    u32 shownPersonality = 0;
    BOOL shownCaught;
    BOOL seenLanguages[LANGUAGE_BUTTON_COUNT];
    u8 i;

    PokemonDex_GetShownSexRareForm(pokedex, shown, &shownSex, &shownRare, &shownForm, param->heapId);
    if (shown == SPECIES_SPINDA) {
        shownPersonality = PokemonDex_GetSpindaPersonality(pokedex, shownPersonality);
    }
    shownCaught = PokemonDex_IsCaught(pokedex, shown);
    for (i = 0; i < LANGUAGE_BUTTON_COUNT; i++) {
        seenLanguages[i] = PokemonDex_HasLanguage(pokedex, shown, work->buttons[i].language);
    }

    *species = shown;
    *form = shownForm;
    *sex = shownSex;
    *rare = shownRare;
    *personality = shownPersonality;
    *caught = shownCaught;
    for (i = 0; i < LANGUAGE_BUTTON_COUNT; i++) {
        languages[i] = seenLanguages[i];
    }
}

// Reads the two palettes that the shown language's button glows between
static void PokedexDetailInfo_InitGlow(PokedexDetailInfoParam *param, PokedexDetailInfoWork *work,
                                       PokedexDetailCommon *common) {
    NNSG2dPaletteData *palette;
    void *file = GFL_G2DIOReadNCLR(ARCID_POKEDEX_GRA, 3, &palette, param->heapId);
    u16 *data = palette->pRawData;

    MI_CpuCopy8(data + 16, work->glowPalettes[0], 32);
    MI_CpuCopy8(data + 48, work->glowPalettes[1], 32);
    GFL_HeapFree(file);
    work->glowPhase = 0;
    MI_CpuCopy8(work->glowPalettes[0], work->glowPalette, 32);
    NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_OBJ_PLTT_MAIN, 6 * 32, work->glowPalette, 32);
}

static void PokedexDetailInfo_FreeGlow(PokedexDetailInfoParam *param, PokedexDetailInfoWork *work,
                                       PokedexDetailCommon *common) {
}

static void PokedexDetailInfo_StartGlow(PokedexDetailInfoParam *param, PokedexDetailInfoWork *work,
                                        PokedexDetailCommon *common) {
    if (work->language != LANGUAGE_NONE) {
        work->glowPhase = 0;
        work->glowStart = TRUE;
    }
}

static void PokedexDetailInfo_StopGlow(PokedexDetailInfoParam *param, PokedexDetailInfoWork *work,
                                       PokedexDetailCommon *common) {
    if (work->language != LANGUAGE_NONE) {
        CellActor_SetPalette(work->buttons[work->language].actor, 0, 0);
        work->glowStart = FALSE;
    }
}

// Blends the glowing palette between the two palettes with a cosine, and loads it into OBJ palette 6
static void PokedexDetailInfo_UpdateGlow(PokedexDetailInfoParam *param, PokedexDetailInfoWork *work,
                                         PokedexDetailCommon *common) {
    s16 ratio;
    u8 i;

    if (work->glowStart) {
        if (work->language != LANGUAGE_NONE) {
            CellActor_SetPalette(work->buttons[work->language].actor, 2, 0);
        }
        work->glowStart = FALSE;
    }

    if (work->glowPhase + 0x400 >= 0x10000) {
        work->glowPhase = work->glowPhase + 0x400 - 0x10000;
    } else {
        work->glowPhase += 0x400;
    }
    ratio = (FX_CosIdx(work->glowPhase) + FX32_ONE) / 2;

    for (i = 0; i < 16; i++) {
        u16 from = work->glowPalettes[0][i];
        u16 to = work->glowPalettes[1][i];
        u8 r0 = from & 0x1f;
        u8 g0 = (from & 0x3e0) >> 5;
        u8 b0 = (from & 0x7c00) >> 10;
        u8 r1 = to & 0x1f;
        u8 g1 = (to & 0x3e0) >> 5;
        u8 b1 = (to & 0x7c00) >> 10;
        u8 r = r0 + (((r1 - r0) * ratio) >> FX32_SHIFT);
        u8 g = g0 + (((g1 - g0) * ratio) >> FX32_SHIFT);
        u8 b = b0 + (((b1 - b0) * ratio) >> FX32_SHIFT);

        work->glowPalette[i] = r | (g << 5) | (b << 10);
    }
    NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_OBJ_PLTT_MAIN, 6 * 32, work->glowPalette, 32);
}
