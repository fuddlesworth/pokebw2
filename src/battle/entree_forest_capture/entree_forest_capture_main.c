// The ROM names this file pdc_main.c.
// The Entree Forest capture's scene (overlay 172): the battle view's graphics, the Pokémon of the dream appearing, the
// choice between the bag and leaving, and the throw of a Poké Ball. Its seq is the step of the current proc. The name
// is the ROM's string, from GFL_HeapAllocate's assert

#include "types.h"
#include "battle/entree_forest_capture/entree_forest_capture_main.h"
#include "battle/entree_forest_capture/entree_forest_capture_message.h"
#include "battle/select/select_bag_main.h"
#include "battle/view/view_input.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_fade.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_tcb_list.h"
#include "move_effect/move_effect_battle_view_effect.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "pml/pml_item.h"
#include "pml/pml_pokemon_party.h"
#include "system/save_data/save_data_bag.h"
#include "system/save_data/save_data_trainer_data.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_gf_font.h"

// The effects of the battle view that the scene plays: the Pokémon appearing, and its entrance
#define ENTREE_FOREST_CAPTURE_EFFECT_APPEAR 0x231
#define ENTREE_FOREST_CAPTURE_EFFECT_APPEAR_END 0x23e

// The proc's return when the player leaves
#define ENTREE_FOREST_CAPTURE_RESULT_CAUGHT 1
#define ENTREE_FOREST_CAPTURE_RESULT_LEFT 2

typedef u32 (*EntreeForestCaptureMainProc)(EntreeForestCaptureMain *work);

struct EntreeForestCaptureMain {
    EntreeForestCaptureWork *entreeForestCapture;
    PartyPkm *pkm;
    Font *font;
    Font *font2;
    BattleViewInput *input;
    EntreeForestCaptureMessage *msg;
    TCBExManager *tcbManager;
    BattleBagParam bag;
    u32 seq;
    s32 timer;
    EntreeForestCaptureMainProc proc;
    HeapID heapId;
    BagCursor *bagCursor;
    u8 keyCursorFlag;
};

// The steps of the intro proc
enum {
    ENTREE_FOREST_CAPTURE_INTRO_START,
    ENTREE_FOREST_CAPTURE_INTRO_WAIT_HIDE,
    ENTREE_FOREST_CAPTURE_INTRO_WAIT_APPEAR,
    ENTREE_FOREST_CAPTURE_INTRO_WAIT_MESSAGE,
    ENTREE_FOREST_CAPTURE_INTRO_WAIT_HIDE_GAUGE,
    ENTREE_FOREST_CAPTURE_INTRO_WAIT_ENTRANCE,
};

// The steps of the ask proc
enum {
    ENTREE_FOREST_CAPTURE_ASK_START,
    ENTREE_FOREST_CAPTURE_ASK_WAIT_MESSAGE,
    ENTREE_FOREST_CAPTURE_ASK_WAIT_BUTTON,
};

// The steps of the bag proc
enum {
    ENTREE_FOREST_CAPTURE_BAG_START,
    ENTREE_FOREST_CAPTURE_BAG_WAIT_FADE_OUT,
    ENTREE_FOREST_CAPTURE_BAG_WAIT_BAG,
    ENTREE_FOREST_CAPTURE_BAG_WAIT_FADE_IN_NO_BALL,
    ENTREE_FOREST_CAPTURE_BAG_WAIT_FADE_IN_BALL,
    ENTREE_FOREST_CAPTURE_BAG_WAIT_CALL,
    ENTREE_FOREST_CAPTURE_BAG_WAIT_THROW,
    ENTREE_FOREST_CAPTURE_BAG_WAIT_JOINED,
    ENTREE_FOREST_CAPTURE_BAG_WAIT_JINGLE,
    ENTREE_FOREST_CAPTURE_BAG_WAIT_JINGLE_END,
    ENTREE_FOREST_CAPTURE_BAG_WAIT_EFFECT_END,
    ENTREE_FOREST_CAPTURE_BAG_WAIT_KEY,
    ENTREE_FOREST_CAPTURE_BAG_WAIT_FADE_OUT_END,
};

// The steps of the leave proc
enum {
    ENTREE_FOREST_CAPTURE_LEAVE_START,
    ENTREE_FOREST_CAPTURE_LEAVE_WAIT_MESSAGE,
    ENTREE_FOREST_CAPTURE_LEAVE_WAIT_FADE,
};

static void EntreeForestCaptureMain_SetProc(EntreeForestCaptureMain *work, EntreeForestCaptureMainProc proc);
static void EntreeForestCaptureMain_InitGraphics(HeapID heapId);
static void EntreeForestCaptureMain_ExitGraphics(void);
static u32 EntreeForestCaptureMain_ProcIntro(EntreeForestCaptureMain *work);
static u32 EntreeForestCaptureMain_ProcAsk(EntreeForestCaptureMain *work);
static u32 EntreeForestCaptureMain_ProcBag(EntreeForestCaptureMain *work);
static u32 EntreeForestCaptureMain_ProcLeave(EntreeForestCaptureMain *work);
static void EntreeForestCaptureMain_FadeIn(u32 slowness);

static const s32 sButtonFlags[2] = { 0, 0 };
static const s32 sButtonFlashRows[2] = { 4, 16 };
static const TouchRect sButtonRects[3] = {
    { 144, 192, 0, 80 },
    { 152, 192, 88, 168 },
    { TOUCH_RECT_END, 0, 0, 0 },
};
static const BattleViewInputButtonSet sButtonSet = { sButtonRects, sButtonFlags, sButtonFlashRows };

static const BattleViewInputKeyStop sKeyStops[2] = {
    { { 0, 0, 0, 0, -1, -1 }, KEY_CURSOR_NONE, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 1, 0, KEY_CURSOR_NONE },
    { { 1, 1, 1, 1, -1, -1 }, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 0, KEY_CURSOR_NONE, 1, KEY_CURSOR_NONE },
};

static const CellActorSystemSetup sCellActorSystemSetup = {
    0, 0, 0, 512, 4, 124, 4, 124, 0, 56, 48, 48, 48, 16, 16,
};

EntreeForestCaptureMain *EntreeForestCaptureMain_Create(EntreeForestCaptureWork *entreeForestCapture, HeapID heapId) {
    EntreeForestCaptureMain *work = GFL_HeapAllocate(heapId, sizeof(EntreeForestCaptureMain), TRUE, "pdc_main.c", 94);
    BattleViewEffectSetup *setup;
    GameData *gameData;

    work->heapId = heapId;
    work->entreeForestCapture = entreeForestCapture;
    EntreeForestCaptureMain_InitGraphics(work->heapId);
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, work->heapId);
    work->font2 = GFL_FontCreate(ARCID_FONT, 2, 0, FALSE, work->heapId);
    work->seq = 0;
    u16 trainerTypes[4] = { 0, 0, 0xffff, 0xffff };
    setup = BattleViewEffect_Create(0, 0,
                                    (const BattleFieldEnv *)EntreeForestCaptureWork_GetFieldStatus(entreeForestCapture),
                                    FALSE, trainerTypes, NULL, NULL, work->heapId);
    BattleViewEffect_Init(setup, work->font2, work->heapId);
    GFL_HeapFree(setup);
    gameData = EntreeForestCaptureWork_GetGameData(entreeForestCapture);
    work->input = BattleViewInput_CreateSimple(gameData, 0, BattleViewEffect_GetPaletteFade(), work->font,
                                               &work->keyCursorFlag, work->heapId);
    work->tcbManager = GFL_TCBExManagerCreate(heapId, heapId, 0x40, 0x80);
    work->pkm = EntreeForestCaptureWork_GetPkm(entreeForestCapture);
    work->msg = EntreeForestCaptureMessage_Create(work->font,
                                                  &EntreeForestCaptureWork_GetTrainerData(entreeForestCapture)->config,
                                                  work->tcbManager, work->heapId);
    work->bagCursor = BagCursor_Create(work->heapId);
    EntreeForestCaptureMain_SetProc(work, EntreeForestCaptureMain_ProcIntro);
    return work;
}

u32 EntreeForestCaptureMain_Update(EntreeForestCaptureMain *work) {
    GFL_TCBExManagerUpdate(work->tcbManager);
    BattleViewEffect_Main();
    BattleViewInput_Update(work->input);
    if (work->proc != NULL) {
        return work->proc(work);
    }
    return 0;
}

void EntreeForestCaptureMain_Free(EntreeForestCaptureMain *work) {
    GFL_TCBExManagerFree(work->tcbManager);
    EntreeForestCaptureMessage_Free(work->msg);
    BattleViewEffect_Exit();
    BattleViewInput_Delete(work->input);
    GFL_FontFree(work->font);
    GFL_FontFree(work->font2);
    EntreeForestCaptureMain_ExitGraphics();
    GFL_HeapFree(work->bagCursor);
    GFL_HeapFree(work);
}

static void EntreeForestCaptureMain_SetProc(EntreeForestCaptureMain *work, EntreeForestCaptureMainProc proc) {
    work->seq = 0;
    work->proc = proc;
}

static const BGSystemLCDConfig sLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_3, GX_BG0_AS_3D };
// clang-format off
static const BGSystemVRAMConfig sVRAMConfig = {
    GX_VRAM_BG_128_D,  GX_VRAM_BGEXTPLTT_NONE, GX_VRAM_SUB_BG_128_C,  GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_64_E,  GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_16_I, GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_01_AB, GX_VRAM_TEXPLTT_01_FG,  GX_OBJVRAMMODE_CHAR_1D_64K, GX_OBJVRAMMODE_CHAR_1D_32K,
};

// clang-format on

static void EntreeForestCaptureMain_InitGraphics(HeapID heapId) {
    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_TextRndInitColorIndexLUT();
    GFL_BGSystemSetVRAMBanks(&sVRAMConfig);
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetDispSelect(GX_DISP_SELECT_MAIN_SUB);
    GFL_BGSystemSetLCDConfig(&sLCDConfig);
    GFL_G3DSystemCreate(FALSE, 1, FALSE, 1, 0, heapId, NULL);
    GFL_G3DSystemSetSwapBufferParams(1, 0);
    G3X_AlphaBlend(TRUE);
    G3X_EdgeMarking(FALSE);
    G3X_AntiAlias(TRUE);
    G3X_SetFog(FALSE, GX_FOGBLEND_COLOR_ALPHA, GX_FOGSLOPE_0x8000, 0);
    G2_SetBG0Priority(1);
    CellActorSystem_Create(&sCellActorSystemSetup, &sVRAMConfig, heapId);
    GFL_BGSystemSet3DBGPriority(1);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
}

static void EntreeForestCaptureMain_ExitGraphics(void) {
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    CellActorSystem_Delete();
    GFL_G3DSystemFree();
}

// The Pokémon appears and the messages introduce it
static u32 EntreeForestCaptureMain_ProcIntro(EntreeForestCaptureMain *work) {
    switch (work->seq) {
    case ENTREE_FOREST_CAPTURE_INTRO_START:
        EntreeForestCaptureMessage_StartHide(work->msg);
        work->seq++;
        break;
    case ENTREE_FOREST_CAPTURE_INTRO_WAIT_HIDE:
        if (EntreeForestCaptureMessage_IsHideDone(work->msg)) {
            BattleViewEffect_AddPokemon(work->pkm, 1);
            BattleViewEffect_Start(ENTREE_FOREST_CAPTURE_EFFECT_APPEAR);
            EntreeForestCaptureMain_FadeIn(2);
            work->seq++;
        }
        break;
    case ENTREE_FOREST_CAPTURE_INTRO_WAIT_APPEAR:
        if (!BattleViewEffect_IsBusy()) {
            EntreeForestCaptureMessage_StartSawDream(work->msg, work->entreeForestCapture);
            work->seq++;
        }
        break;
    case ENTREE_FOREST_CAPTURE_INTRO_WAIT_MESSAGE:
        if (EntreeForestCaptureMessage_Step(work->msg)) {
            BattleViewEffect_AddGaugeByPkm(EntreeForestCaptureWork_GetPokedex(work->entreeForestCapture),
                                           EntreeForestCaptureWork_GetPkm(work->entreeForestCapture), 1);
            EntreeForestCaptureMessage_StartHide(work->msg);
            work->seq++;
        }
        break;
    case ENTREE_FOREST_CAPTURE_INTRO_WAIT_HIDE_GAUGE:
        if (EntreeForestCaptureMessage_IsHideDone(work->msg)) {
            BattleViewEffect_Start(ENTREE_FOREST_CAPTURE_EFFECT_APPEAR_END);
            work->seq++;
        }
        break;
    case ENTREE_FOREST_CAPTURE_INTRO_WAIT_ENTRANCE:
        if (!BattleViewEffect_IsBusy()) {
            EntreeForestCaptureMain_SetProc(work, EntreeForestCaptureMain_ProcAsk);
        }
        break;
    }
    return 0;
}

// The choice between the bag and leaving
static u32 EntreeForestCaptureMain_ProcAsk(EntreeForestCaptureMain *work) {
    switch (work->seq) {
    case ENTREE_FOREST_CAPTURE_ASK_START:
        EntreeForestCaptureMessage_StartWhatWill(work->msg, work->entreeForestCapture);
        work->seq++;
        break;
    case ENTREE_FOREST_CAPTURE_ASK_WAIT_MESSAGE:
        if (EntreeForestCaptureMessage_Step(work->msg)) {
            BattleViewInput_SetScreen(work->input, BATTLE_VIEW_INPUT_SCREEN_RECORDER_BUTTONS, NULL);
            work->seq++;
        }
        break;
    case ENTREE_FOREST_CAPTURE_ASK_WAIT_BUTTON: {
        s32 button = BattleViewInput_CheckInput(work->input, &sButtonSet, sKeyStops);

        if (button != -1) {
            if (button != 0) {
                EntreeForestCaptureMain_SetProc(work, EntreeForestCaptureMain_ProcLeave);
            } else {
                EntreeForestCaptureMain_SetProc(work, EntreeForestCaptureMain_ProcBag);
            }
        }
        break;
    }
    }
    return 0;
}

// The bag, the throw of the ball and the Pokémon joining the party
static u32 EntreeForestCaptureMain_ProcBag(EntreeForestCaptureMain *work) {
    switch (work->seq) {
    case ENTREE_FOREST_CAPTURE_BAG_START:
        work->bag.bag = EntreeForestCaptureWork_GetBag(work->entreeForestCapture);
        work->bag.bagCursor = work->bagCursor;
        work->bag.mode = BATTLE_BAG_MODE_BALLS;
        work->bag.font = work->font;
        work->bag.heapId = work->heapId;
        work->bag.item = 0;
        work->bag.quit = FALSE;
        work->bag.shooterEnergy = 0;
        work->bag.shooterSpent = 0;
        work->bag.done = FALSE;
        work->bag.usingKeys = &work->keyCursorFlag;
        work->bag.playSound = TRUE;
        BattleViewInput_StartPaletteFade(work->input, 1);
        GFL_OvlLoad(OVERLAY_ID(285));
        work->seq++;
        break;
    case ENTREE_FOREST_CAPTURE_BAG_WAIT_FADE_OUT:
        if (!BattleViewInput_IsFading(work->input)) {
            GFL_OvlLoad(OVERLAY_ID(286));
            BattleBagMain_Start(&work->bag);
            work->seq++;
        }
        break;
    case ENTREE_FOREST_CAPTURE_BAG_WAIT_BAG:
        if (work->bag.done) {
            GFL_OvlUnload(OVERLAY_ID(285));
            GFL_OvlUnload(OVERLAY_ID(286));
            BattleViewInput_StartFadeInWithGraphics(work->input);
            if (work->bag.item == 0) {
                work->seq = ENTREE_FOREST_CAPTURE_BAG_WAIT_FADE_IN_NO_BALL;
            } else {
                BagSave_SubItem(EntreeForestCaptureWork_GetBag(work->entreeForestCapture), work->bag.item, 1,
                                work->heapId);
                work->seq = ENTREE_FOREST_CAPTURE_BAG_WAIT_FADE_IN_BALL;
            }
        }
        break;
    case ENTREE_FOREST_CAPTURE_BAG_WAIT_FADE_IN_NO_BALL:
        if (!BattleViewInput_IsFading(work->input)) {
            EntreeForestCaptureMain_SetProc(work, EntreeForestCaptureMain_ProcAsk);
        }
        break;
    case ENTREE_FOREST_CAPTURE_BAG_WAIT_FADE_IN_BALL:
        if (!BattleViewInput_IsFading(work->input)) {
            EntreeForestCaptureMessage_StartComeHere(work->msg, work->entreeForestCapture);
            work->seq++;
        }
        break;
    case ENTREE_FOREST_CAPTURE_BAG_WAIT_CALL:
        if (EntreeForestCaptureMessage_Step(work->msg)) {
            BattleViewEffect_StartBallThrow(1, work->bag.item, 4, 1, 0);
            work->seq++;
        }
        break;
    case ENTREE_FOREST_CAPTURE_BAG_WAIT_THROW:
        if (!BattleViewEffect_IsBusy()) {
            EntreeForestCaptureMessage_StartJoinedParty(work->msg, work->entreeForestCapture);
            work->seq++;
        }
        break;
    case ENTREE_FOREST_CAPTURE_BAG_WAIT_JOINED:
        if (EntreeForestCaptureMessage_ConsumeFinished(work->msg)) {
            GFL_SoundBGMPlay(SEQ_ME_POKEGET, 0xffff);
        }
        if (EntreeForestCaptureMessage_Step(work->msg)) {
            work->seq++;
        }
        break;
    case ENTREE_FOREST_CAPTURE_BAG_WAIT_JINGLE:
        if (!GFL_SoundBGMIsPlaying()) {
            BattleViewEffect_Resume();
            GFL_SoundBGMPlay(SEQ_BGM_WIN1, 0xffff);
            work->seq++;
        }
        break;
    case ENTREE_FOREST_CAPTURE_BAG_WAIT_JINGLE_END:
        if (!BattleViewEffect_IsBusy()) {
            work->timer = 80;
            work->seq++;
        }
        break;
    case ENTREE_FOREST_CAPTURE_BAG_WAIT_EFFECT_END:
        if ((GCTX_HIDGetPressedKeys() & 3) || GFL_HIDIsTouchPressed() || --work->timer == 0) {
            GFL_FadeSet(3, 0, 16, 2);
            work->seq++;
        }
        break;
    case ENTREE_FOREST_CAPTURE_BAG_WAIT_KEY:
        if (!GFL_FadeIsRunning()) {
            u16 ball = PML_ItemGetMonsBallID(work->bag.item);

            PokemonParty_SetParam(EntreeForestCaptureWork_GetPkm(work->entreeForestCapture), 0x98, ball);
            return ENTREE_FOREST_CAPTURE_RESULT_CAUGHT;
        }
        break;
    }
    return 0;
}

// The player leaves
static u32 EntreeForestCaptureMain_ProcLeave(EntreeForestCaptureMain *work) {
    switch (work->seq) {
    case ENTREE_FOREST_CAPTURE_LEAVE_START:
        EntreeForestCaptureMessage_StartLeft(work->msg, work->entreeForestCapture);
        work->seq++;
        break;
    case ENTREE_FOREST_CAPTURE_LEAVE_WAIT_MESSAGE:
        if (EntreeForestCaptureMessage_Step(work->msg)) {
            GFL_FadeSet(3, 0, 16, 2);
            GFL_SoundBGMFadeOut(8);
            work->seq++;
        }
        break;
    case ENTREE_FOREST_CAPTURE_LEAVE_WAIT_FADE:
        if (!GFL_FadeIsRunning()) {
            return ENTREE_FOREST_CAPTURE_RESULT_LEFT;
        }
        break;
    }
    return 0;
}

// Fades in from black, or from white if the screens were white
static void EntreeForestCaptureMain_FadeIn(u32 slowness) {
    if (GX_GetMasterBrightness() <= 0) {
        GFL_FadeSet(3, 16, 0, slowness);
    } else {
        GFL_FadeSet(12, 16, 0, slowness);
    }
}
