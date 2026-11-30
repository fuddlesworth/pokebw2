#include "types.h"
#include "app/name_input/name_input_setup.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "constants/script_text_banks.h"
#include "constants/sound.h"
#include "demo/egg/egg_demo.h"
#include "field/player/player_state.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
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
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/hw.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_data.h"
#include "system/game/game_record.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_bmp_menu.h"
#include "system/ui/ui_bmp_menu_list.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_word_set.h"
#include "system/zone/zone_data.h"

// The egg hatching process: its steps, the music, the message and the question whether to give a nickname

#define ACTOR_COUNT 6

// The records' entry that counts the Pokémon nicknamed
#define RECORD_NICKNAMES 30

// The steps of the process
enum {
    EGG_DEMO_WAIT,
    EGG_DEMO_FADE_IN,
    EGG_DEMO_WAIT_ACTORS,
    EGG_DEMO_WAIT_BGM,
    EGG_DEMO_WAIT_TRADE,
    EGG_DEMO_HATCH,
    EGG_DEMO_HATCHED,
    EGG_DEMO_WAIT_WHITE,
    EGG_DEMO_REVEAL,
    EGG_DEMO_SHOW_WINDOW,
    EGG_DEMO_PRINT_HATCHED,
    EGG_DEMO_WAIT_HATCHED,
    EGG_DEMO_WAIT_QUESTION,
    EGG_DEMO_WAIT_ANSWER,
    EGG_DEMO_WAIT_FADE_NAME,
    EGG_DEMO_NAME_ENTRY,
    EGG_DEMO_WAIT_BGM_NAMED,
    EGG_DEMO_END_NAMED,
    EGG_DEMO_WAIT_BGM_END,
    EGG_DEMO_WAIT_FADE_END,
    EGG_DEMO_END,
};

// What the music is doing
enum {
    BGM_IDLE,
    BGM_FADE_OUT,
    BGM_PLAY,
    BGM_LOAD_TRADE,
    BGM_TRADE,
    BGM_LOAD_FANFARE,
    BGM_FANFARE,
    BGM_FADE_OUT_END,
};

// The yes/no dialog
enum {
    DIALOG_CLOSED,
    DIALOG_OPEN,
    DIALOG_ANSWERED,
};

// The answer to whether to give a nickname
enum {
    ANSWER_NUMBER,
    ANSWER_YES,
    ANSWER_NONE,
};

typedef struct {
    HeapID heapId;
    EggDemoGraphic *graphic;
    Font *font;
    PrintQueue *printQueue;
    u32 state;
    u8 wait;
    u32 bgm;
    u32 unk1C;
    u32 dialogState;
    u32 bgmStep;
    TCB *vblankTask;
    u32 chars;
    u32 palette;
    u32 cellAnims;
    CellActor *actors[ACTOR_COUNT];
    PrintStream *printStream;
    TCBExManager *tcbManager;
    BmpWindow *window;
    BmpWindow *blankWindow;
    u32 frameChars;
    MessageData *messageData;
    StringBuf *message;
    // Enables BG 1 at the next VBlank
    BOOL showBG1;
    ConfirmDialogSetup dialogSetup;
    BmpMenu *dialog;
    u32 answer;
    EggDemoView *view;
    NameEntryParam *nameEntryParam;
    GameProcManager *procManager;
} EggDemoWork;

static BOOL EggDemo_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL EggDemo_Main(GameProc *proc, u32 *state, void *param, void *work);
static BOOL EggDemo_Exit(GameProc *proc, u32 *state, void *param, void *work);
static void EggDemo_VBlank(TCB *tcb, void *data);
static void EggDemo_InitGraphics(EggDemoParam *param, EggDemoWork *work);
static void EggDemo_FreeGraphics(EggDemoParam *param, EggDemoWork *work);
static void EggDemo_InitBG(EggDemoParam *param, EggDemoWork *work);
static void EggDemo_FreeBG(EggDemoParam *param, EggDemoWork *work);
static void EggDemo_InitActors(EggDemoParam *param, EggDemoWork *work);
static void EggDemo_FreeActors(EggDemoParam *param, EggDemoWork *work);
static void EggDemo_StartActors(EggDemoParam *param, EggDemoWork *work);
static BOOL EggDemo_AreActorsDone(EggDemoParam *param, EggDemoWork *work);
static void EggDemo_InitBGM(EggDemoParam *param, EggDemoWork *work);
static void EggDemo_FreeBGM(EggDemoParam *param, EggDemoWork *work);
static void EggDemo_UpdateBGM(EggDemoParam *param, EggDemoWork *work);
static BOOL EggDemo_IsBGMFadingOut(EggDemoParam *param, EggDemoWork *work);
static void EggDemo_PlayBGM(EggDemoParam *param, EggDemoWork *work);
static BOOL EggDemo_IsBGMPlaying(EggDemoParam *param, EggDemoWork *work);
static void EggDemo_PlayTrade(EggDemoParam *param, EggDemoWork *work);
static BOOL EggDemo_IsTradePlaying(EggDemoParam *param, EggDemoWork *work);
static void EggDemo_PushBGM(EggDemoParam *param, EggDemoWork *work);
static void EggDemo_PopBGM(EggDemoParam *param, EggDemoWork *work);
static void EggDemo_PlayFanfare(EggDemoParam *param, EggDemoWork *work);
static BOOL EggDemo_IsFanfarePlaying(EggDemoParam *param, EggDemoWork *work);
static void EggDemo_FadeOutBGM(EggDemoParam *param, EggDemoWork *work);
static BOOL EggDemo_IsBGMFadingOutEnd(EggDemoParam *param, EggDemoWork *work);
static void EggDemo_RestoreBGM(EggDemoParam *param, EggDemoWork *work);
static void EggDemo_InitMessage(EggDemoParam *param, EggDemoWork *work);
static void EggDemo_FreeMessage(EggDemoParam *param, EggDemoWork *work);
static void EggDemo_UpdateMessage(EggDemoParam *param, EggDemoWork *work);
static void EggDemo_ShowWindow(EggDemoParam *param, EggDemoWork *work);
static void EggDemo_Print(EggDemoParam *param, EggDemoWork *work, u32 messageId);
static BOOL EggDemo_IsPrintDone(EggDemoParam *param, EggDemoWork *work);
static void EggDemo_InitDialog(EggDemoParam *param, EggDemoWork *work);
static void EggDemo_FreeDialog(EggDemoParam *param, EggDemoWork *work);
static void EggDemo_UpdateDialog(EggDemoParam *param, EggDemoWork *work);
static void EggDemo_OpenDialog(EggDemoParam *param, EggDemoWork *work);
static u32 EggDemo_GetAnswer(EggDemoParam *param, EggDemoWork *work);

const GameProcFunctions EGG_DEMO_PROC_FUNCTIONS = { EggDemo_Init, EggDemo_Main, EggDemo_Exit };

static const CellActorSetup sActorSetups[ACTOR_COUNT] = {
    { 128, 96, 0, 0, 1 }, { 128, 96, 1, 0, 1 }, { 128, 96, 2, 0, 1 },
    { 128, 96, 3, 0, 1 }, { 128, 96, 4, 0, 1 }, { 128, 96, 5, 0, 1 },
};

static BOOL EggDemo_Init(GameProc *proc, u32 *state, void *param, void *data) {
    EggDemoWork *work;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_EGG_DEMO, 0x50000);
    work = GFL_ProcInitSubsystem(proc, sizeof(EggDemoWork), HEAPID_EGG_DEMO);
    MI_CpuFill8(work, 0, sizeof(EggDemoWork));
    work->heapId = HEAPID_EGG_DEMO;
    work->state = EGG_DEMO_WAIT;
    work->wait = 5;
    work->bgm = BGM_IDLE;
    work->unk1C = 0;
    work->dialogState = DIALOG_CLOSED;
    EggDemo_InitGraphics(param, work);
    EggDemo_InitBGM(param, work);
    GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 16, 0);
    work->procManager = CreateGameProcManager(work->heapId);
    GFL_NetSetIconScreen(0, work->heapId);
    return TRUE;
}

static BOOL EggDemo_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    EggDemoWork *work = data;

    FreeGameProcManager(work->procManager);
    EggDemo_FreeBGM(param, work);
    if (work->state != EGG_DEMO_END_NAMED) {
        EggDemo_FreeGraphics(param, work);
    }
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_EGG_DEMO);
    return TRUE;
}

static BOOL EggDemo_Main(GameProc *proc, u32 *state, void *param, void *data) {
    EggDemoParam *demoParam = param;
    EggDemoWork *work = data;
    PlayerState *playerState;
    PlayerInfo *playerInfo;
    PokemonDexSave *pokedex;
    TrainerGameInfoSave *gameInfo;
    StringBuf *name;
    StringBuf *oldName;
    BOOL procRunning;
    u32 answer;

    GCTX_HIDGetPressedKeys();
    procRunning = GFL_ProcManagerUpdate(work->procManager);
    if (procRunning == TRUE) {
        return FALSE;
    }
    switch (work->state) {
    case EGG_DEMO_WAIT:
        if (work->wait == 0) {
            work->state = EGG_DEMO_FADE_IN;
            GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 0, -16);
        } else {
            work->wait--;
        }
        break;
    case EGG_DEMO_FADE_IN:
        if (GFL_FadeIsRunning() == FALSE) {
            work->state = EGG_DEMO_WAIT_ACTORS;
            EggDemo_StartActors(param, work);
        }
        break;
    case EGG_DEMO_WAIT_ACTORS:
        if (EggDemo_IsBGMFadingOut(param, work) == FALSE && EggDemo_AreActorsDone(param, work)) {
            work->state = EGG_DEMO_WAIT_BGM;
            EggDemo_PlayBGM(param, work);
        }
        break;
    case EGG_DEMO_WAIT_BGM:
        if (EggDemo_IsBGMPlaying(param, work) == FALSE) {
            work->state = EGG_DEMO_WAIT_TRADE;
            EggDemo_PlayTrade(param, work);
        }
        break;
    case EGG_DEMO_WAIT_TRADE:
        if (EggDemo_IsTradePlaying(param, work)) {
            work->state = EGG_DEMO_HATCH;
            EggDemoView_Start(work->view);
        }
        break;
    case EGG_DEMO_HATCH:
        if (EggDemoView_IsHatched(work->view)) {
            work->state = EGG_DEMO_HATCHED;
            EggDemo_PushBGM(param, work);
        }
        break;
    case EGG_DEMO_HATCHED:
        work->state = EGG_DEMO_WAIT_WHITE;
        playerState = GameData_GetPlayerState(demoParam->gameData);
        playerInfo = GetGameDataPlayerInfo(demoParam->gameData);
        hatchEgg(demoParam->pkm, playerInfo, ZoneData_GetPlaceNameID(PlayerState_GetZoneID(playerState)), work->heapId);
        pokedex = GameData_GetPokedex(demoParam->gameData);
        PokemonDex_RegistPkm(pokedex, demoParam->pkm);
        addPkmToDex(pokedex, demoParam->pkm);
        EggDemoView_ShowPokemon(work->view, demoParam->pkm);
        break;
    case EGG_DEMO_WAIT_WHITE:
        if (EggDemoView_IsWhite(work->view)) {
            work->state = EGG_DEMO_REVEAL;
            EggDemoView_Reveal(work->view);
        }
        break;
    case EGG_DEMO_REVEAL:
        if (EggDemoView_IsDone(work->view)) {
            work->state = EGG_DEMO_SHOW_WINDOW;
            EggDemo_ShowWindow(param, work);
            EggDemo_PlayFanfare(param, work);
        }
        break;
    case EGG_DEMO_SHOW_WINDOW:
        work->showBG1 = TRUE;
        work->state = EGG_DEMO_PRINT_HATCHED;
        break;
    case EGG_DEMO_PRINT_HATCHED:
        EggDemo_Print(param, work, 1);
        work->state = EGG_DEMO_WAIT_HATCHED;
        break;
    case EGG_DEMO_WAIT_HATCHED:
        if (EggDemo_IsPrintDone(param, work) && EggDemo_IsFanfarePlaying(param, work) == FALSE) {
            work->state = EGG_DEMO_WAIT_QUESTION;
            EggDemo_Print(param, work, 2);
        }
        break;
    case EGG_DEMO_WAIT_QUESTION:
        if (EggDemo_IsPrintDone(param, work)) {
            work->state = EGG_DEMO_WAIT_ANSWER;
            EggDemo_OpenDialog(param, work);
        }
        break;
    case EGG_DEMO_WAIT_ANSWER:
        answer = EggDemo_GetAnswer(param, work);
        if (answer == ANSWER_NUMBER) {
            work->state = EGG_DEMO_WAIT_BGM_END;
            GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 0, 16, 2);
            EggDemo_FadeOutBGM(param, work);
            GCTX_HIDSetUsingTouch(0);
        } else if (answer == ANSWER_YES) {
            work->state = EGG_DEMO_WAIT_FADE_NAME;
            GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 0, 16, 0);
            GCTX_HIDSetUsingTouch(0);
        }
        break;
    case EGG_DEMO_WAIT_FADE_NAME:
        if (GFL_FadeIsRunning() == FALSE) {
            gameInfo = getTrainerGameInfoAddress(GameData_GetSaveControl(demoParam->gameData));
            EggDemo_FreeGraphics(param, work);
            work->state = EGG_DEMO_NAME_ENTRY;
            work->nameEntryParam = setupPokemonNameEntry(work->heapId, demoParam->pkm, 10, 0, gameInfo);
            QueueGameProc(work->procManager, OVERLAY_ID(280), &NAME_ENTRY_PROC_FUNCTIONS, work->nameEntryParam);
        }
        break;
    case EGG_DEMO_NAME_ENTRY:
        if (procRunning != TRUE) {
            if (NameEntryParam_IsCanceled(work->nameEntryParam) == FALSE) {
                name = GFL_StringBufCreate(32, work->heapId);
                oldName = GFL_StringBufCreate(32, work->heapId);
                NameEntryParam_GetName(work->nameEntryParam, name);
                PokemonParty_GetParam(demoParam->pkm, PKM_PARAM_NICKNAME, oldName);
                PokemonParty_SetParam(demoParam->pkm, PKM_PARAM_NICKNAME, (u32)name);
                if (NameEntryParam_CompareName(work->nameEntryParam, oldName) == FALSE) {
                    RecordAddOne(GameData_GetRecords(demoParam->gameData), RECORD_NICKNAMES);
                }
                GFL_StringBufFree(oldName);
                GFL_StringBufFree(name);
            }
            NameEntryParam_Free(work->nameEntryParam);
            work->state = EGG_DEMO_WAIT_BGM_NAMED;
            EggDemo_FadeOutBGM(param, work);
            break;
        }
        return FALSE;
    case EGG_DEMO_WAIT_BGM_NAMED:
        if (EggDemo_IsBGMFadingOutEnd(param, work) == FALSE) {
            work->state = EGG_DEMO_END_NAMED;
            EggDemo_RestoreBGM(param, work);
            return TRUE;
        }
        break;
    case EGG_DEMO_END_NAMED:
        break;
    case EGG_DEMO_WAIT_BGM_END:
        if (EggDemo_IsBGMFadingOutEnd(param, work) == FALSE) {
            work->state = EGG_DEMO_WAIT_FADE_END;
            EggDemo_RestoreBGM(param, work);
        }
        break;
    case EGG_DEMO_WAIT_FADE_END:
        if (GFL_FadeIsRunning() == FALSE) {
            work->state = EGG_DEMO_END;
            return TRUE;
        }
        break;
    }
    EggDemo_UpdateBGM(param, work);
    if (work->state != EGG_DEMO_NAME_ENTRY && work->state != EGG_DEMO_WAIT_BGM_NAMED &&
        work->state != EGG_DEMO_END_NAMED && work->state != EGG_DEMO_END) {
        EggDemo_UpdateMessage(param, work);
        EggDemo_UpdateDialog(param, work);
        EggDemoView_Update(work->view);
        PrintQueue_Main(work->printQueue);
        EggDemoGraphic_Update(work->graphic);
        EggDemoGraphic_Begin3D(work->graphic);
        EggDemoView_Draw(work->view);
        EggDemoGraphic_End3D(work->graphic);
    }
    return FALSE;
}

static void EggDemo_VBlank(TCB *tcb, void *data) {
    EggDemoWork *work = data;

    if (work->showBG1) {
        GFL_BGSystemSetBGEnabled(1, TRUE);
        work->showBG1 = FALSE;
    }
}

static void EggDemo_InitGraphics(EggDemoParam *param, EggDemoWork *work) {
    u8 i;

    for (i = 0; i <= 7; i++) {
        GFL_BGSystemSetBGEnabled(i, FALSE);
    }
    work->graphic = EggDemoGraphic_Create(1, work->heapId);
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, 0, work->heapId);
    work->printQueue = PrintQueue_CreateDefault(work->heapId);
    work->vblankTask = GFL_VBlankTCBAdd(EggDemo_VBlank, work, 1);
    EggDemo_InitBG(param, work);
    EggDemo_InitActors(param, work);
    EggDemo_InitMessage(param, work);
    EggDemo_InitDialog(param, work);
    GFL_BGSystemSetBGPriority(0, 2);
    GFL_BGSystemSetBGPriority(2, 1);
    GFL_BGSystemSetBGPriority(1, 0);
    GFL_BGSystemSetBGPriority(4, 0);
    GFL_BGSystemSetBGEnabled(0, TRUE);
    GFL_BGSystemSetBGEnabled(2, TRUE);
    GFL_BGSystemSetBGEnabled(4, TRUE);
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG0,
                       GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2 |
                           GX_BLEND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_BD,
                       0, 0);
    GFL_BGSystemResetStdPalette(0, GX_RGB(16, 16, 16));
    GFL_BGSystemResetStdPalette(4, GX_RGB(0, 0, 0));
    work->view = EggDemoView_Create(work->heapId, param->pkm);
}

static void EggDemo_FreeGraphics(EggDemoParam *param, EggDemoWork *work) {
    EggDemoView_Free(work->view);
    EggDemo_FreeDialog(param, work);
    EggDemo_FreeMessage(param, work);
    EggDemo_FreeActors(param, work);
    EggDemo_FreeBG(param, work);
    GFL_TCBRemove(work->vblankTask);
    PrintQueue_Clear(work->printQueue);
    PrintQueue_Free(work->printQueue);
    GFL_FontFree(work->font);
    EggDemoGraphic_Free(work->graphic);
}

static void EggDemo_InitBG(EggDemoParam *param, EggDemoWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_EGG_DEMO, work->heapId);

    GFL_G2DIOLoadArcNCLRDefault(arc, 3, 0, 0, 0x20, work->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 5, 2, 0, 0, FALSE, work->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 4, 2, 0, 0, FALSE, work->heapId);
    GFL_ArcToolFree(arc);
    GFL_BGSystemLoadScript(2);
}

static void EggDemo_FreeBG(EggDemoParam *param, EggDemoWork *work) {
}

static void EggDemo_InitActors(EggDemoParam *param, EggDemoWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_EGG_DEMO, work->heapId);
    u8 i;

    work->palette = CellActorSystem_LoadPlttRange(arc, 3, 0, 0, 0, 1, work->heapId);
    work->chars = CellActorSystem_LoadChars(arc, 2, 0, 0, work->heapId);
    work->cellAnims = CellActorSystem_LoadCellAnims(arc, 1, 0, work->heapId);
    GFL_ArcToolFree(arc);
    for (i = 0; i < ACTOR_COUNT; i++) {
        work->actors[i] = CellActor_Create(EggDemoGraphic_GetCellActorUnit(work->graphic), work->chars, work->palette,
                                           work->cellAnims, &sActorSetups[i], 0, work->heapId);
        CellActor_SetAutoAnim(work->actors[i], FALSE);
    }
}

static void EggDemo_FreeActors(EggDemoParam *param, EggDemoWork *work) {
    u8 i;

    for (i = 0; i < ACTOR_COUNT; i++) {
        CellActor_Delete(work->actors[i]);
    }
    CellActorSystem_FreeCellAnims(work->cellAnims);
    CellActorSystem_FreeChars(work->chars);
    CellActorSystem_FreePltt(work->palette);
}

static void EggDemo_StartActors(EggDemoParam *param, EggDemoWork *work) {
    u8 i;

    for (i = 0; i < ACTOR_COUNT; i++) {
        CellActor_SetAnimFrame(work->actors[i], 0);
        CellActor_SetAutoAnim(work->actors[i], TRUE);
    }
}

static BOOL EggDemo_AreActorsDone(EggDemoParam *param, EggDemoWork *work) {
    BOOL done = TRUE;
    u8 i;

    for (i = 0; i < ACTOR_COUNT; i++) {
        if (CellActor_IsAnimActive(work->actors[i])) {
            done = FALSE;
            break;
        }
    }
    return done;
}

// Fades out the field's music, to push it once it is quiet
static void EggDemo_InitBGM(EggDemoParam *param, EggDemoWork *work) {
    GFL_SoundBGMFadeOut(30);
    work->bgm = BGM_FADE_OUT;
}

static void EggDemo_FreeBGM(EggDemoParam *param, EggDemoWork *work) {
}

static void EggDemo_UpdateBGM(EggDemoParam *param, EggDemoWork *work) {
    switch (work->bgm) {
    case BGM_FADE_OUT:
        if (GFL_SoundBGMIsFading() == FALSE) {
            GFL_SoundBGMSetPaused(TRUE);
            GFL_SoundBGMPush();
            work->bgm = BGM_IDLE;
        }
        break;
    case BGM_PLAY:
        if (GFL_SoundBGMIsPlaying() == FALSE) {
            work->bgm = BGM_IDLE;
        }
        break;
    case BGM_LOAD_TRADE:
        if (GFL_SoundBGMLoadStep(SEQ_BGM_KOUKAN, &work->bgmStep, FALSE)) {
            work->bgm = BGM_TRADE;
        }
        break;
    case BGM_LOAD_FANFARE:
        if (GFL_SoundBGMLoadStep(SEQ_ME_SHINKAOME, &work->bgmStep, FALSE)) {
            work->bgm = BGM_FANFARE;
        }
        break;
    case BGM_FANFARE:
        if (GFL_SoundBGMIsPlaying() == FALSE) {
            EggDemo_PopBGM(param, work);
            work->bgm = BGM_TRADE;
        }
        break;
    case BGM_FADE_OUT_END:
        if (GFL_SoundBGMIsFading() == FALSE) {
            GFL_SoundBGMStopImmediate();
            work->bgm = BGM_IDLE;
        }
        break;
    }
}

static BOOL EggDemo_IsBGMFadingOut(EggDemoParam *param, EggDemoWork *work) {
    return work->bgm == BGM_FADE_OUT;
}

static void EggDemo_PlayBGM(EggDemoParam *param, EggDemoWork *work) {
    GFL_SoundBGMPlay(SEQ_BGM_SHINKA, SND_CHANNEL_MASK_ALL);
    work->bgm = BGM_PLAY;
}

static BOOL EggDemo_IsBGMPlaying(EggDemoParam *param, EggDemoWork *work) {
    return work->bgm == BGM_PLAY;
}

static void EggDemo_PlayTrade(EggDemoParam *param, EggDemoWork *work) {
    work->bgmStep = 0;
    GFL_SoundBGMLoadStep(SEQ_BGM_KOUKAN, &work->bgmStep, TRUE);
    work->bgm = BGM_LOAD_TRADE;
}

static BOOL EggDemo_IsTradePlaying(EggDemoParam *param, EggDemoWork *work) {
    return work->bgm == BGM_TRADE;
}

static void EggDemo_PushBGM(EggDemoParam *param, EggDemoWork *work) {
    GFL_SoundBGMSetPaused(TRUE);
    GFL_SoundBGMPush();
}

static void EggDemo_PopBGM(EggDemoParam *param, EggDemoWork *work) {
    GFL_SoundBGMPop();
    GFL_SoundBGMSetPaused(FALSE);
    GFL_SoundBGMFadeIn(6);
}

static void EggDemo_PlayFanfare(EggDemoParam *param, EggDemoWork *work) {
    work->bgmStep = 0;
    GFL_SoundBGMLoadStep(SEQ_ME_SHINKAOME, &work->bgmStep, TRUE);
    work->bgm = BGM_LOAD_FANFARE;
}

static BOOL EggDemo_IsFanfarePlaying(EggDemoParam *param, EggDemoWork *work) {
    return work->bgm == BGM_LOAD_FANFARE || work->bgm == BGM_FANFARE;
}

static void EggDemo_FadeOutBGM(EggDemoParam *param, EggDemoWork *work) {
    GFL_SoundBGMFadeOut(60);
    work->bgm = BGM_FADE_OUT_END;
}

static BOOL EggDemo_IsBGMFadingOutEnd(EggDemoParam *param, EggDemoWork *work) {
    return work->bgm == BGM_FADE_OUT_END;
}

// Brings back the field's music
static void EggDemo_RestoreBGM(EggDemoParam *param, EggDemoWork *work) {
    GFL_SoundBGMPop();
    GFL_SoundBGMSetPaused(FALSE);
    GFL_SoundBGMFadeIn(60);
}

static void EggDemo_InitMessage(EggDemoParam *param, EggDemoWork *work) {
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 0x20, 0x20, work->heapId);
    work->blankWindow = BmpWindow_CreateDynamic(1, 0, 0, 1, 1, 1, 0);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->blankWindow), 0);
    BmpWindow_FlushChar(work->blankWindow);
    work->window = BmpWindow_CreateDynamic(1, 1, 19, 30, 4, 1, 0);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->window), 15);
    BmpWindow_FlushChar(work->window);
    work->frameChars = LoadCursorImageEndOfHeap(1, 2, 0, work->heapId);
    work->messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SCRIPT_MESSAGE, SCRIPT_TEXT_GLOBAL_EGG_HATCH, work->heapId);
    work->tcbManager = GFL_TCBExManagerCreate(work->heapId, work->heapId, 1, 0);
    GFL_TextRndUpdateColorIndexLUT(1, 2, 15);
    GFL_BGSystemQueueScriptLoad(1);
    work->printStream = NULL;
    work->message = NULL;
    work->showBG1 = FALSE;
    GFL_BGSystemSetBGEnabled(1, FALSE);
}

static void EggDemo_FreeMessage(EggDemoParam *param, EggDemoWork *work) {
    if (work->printStream != NULL) {
        PrintStream_Delete(work->printStream);
    }
    if (work->message != NULL) {
        GFL_StringBufFree(work->message);
    }
    GFL_TCBExManagerFree(work->tcbManager);
    GFL_MessageDataFree(work->messageData);
    GFL_BGSystemFreeCharMemory(1, CHAR_POSITION(work->frameChars), CHAR_SIZE(work->frameChars));
    BmpWindow_Free(work->window);
    BmpWindow_Free(work->blankWindow);
}

static void EggDemo_UpdateMessage(EggDemoParam *param, EggDemoWork *work) {
    GFL_TCBExManagerUpdate(work->tcbManager);
}

static void EggDemo_ShowWindow(EggDemoParam *param, EggDemoWork *work) {
    BmpWindow *window;

    BmpWindow_DrawFrame(work->window, WINDOW_FRAME_TRANSFER_NOW, CHAR_POSITION(work->frameChars), 2);
    window = work->window;
    BmpWindow_FlushChar(window);
    BmpWindow_FlushMap(window);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(window));
}

// Prints a message with the Pokémon's species name
static void EggDemo_Print(EggDemoParam *param, EggDemoWork *work, u32 messageId) {
    StringBuf *format;
    WordSet *wordSet;

    GFL_BitmapFill(BmpWindow_GetBitmap(work->window), 15);
    if (work->printStream != NULL) {
        PrintStream_Delete(work->printStream);
    }
    if (work->message != NULL) {
        GFL_StringBufFree(work->message);
    }
    format = GFL_MessageDataLoadStringBufferNew(work->messageData, messageId);
    wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
    setPartyPokemonSpeciesNameToStringBuffer(wordSet, 0, param->pkm);
    work->message = GFL_StringBufCreate(256, work->heapId);
    GFL_WordSetFormatStringBuffer(wordSet, work->message, format);
    GFL_WordSetSystemFree(wordSet);
    GFL_StringBufFree(format);
    work->printStream = PrintStream_Create(work->window, 0, 0, work->message, work->font, TextSpeed_GetCurrentWait(),
                                           work->tcbManager, 2, work->heapId, 15);
}

static BOOL EggDemo_IsPrintDone(EggDemoParam *param, EggDemoWork *work) {
    BOOL done = FALSE;

    switch (PrintStream_GetState(work->printStream)) {
    case PRINT_STREAM_RUNNING:
        if ((GCTX_HIDGetHeldKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchHeld()) {
            PrintStream_SkipWait(work->printStream, 0);
        }
        break;
    case PRINT_STREAM_PAUSED:
        if ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed()) {
            PrintStream_Continue(work->printStream);
        }
        break;
    case PRINT_STREAM_DONE:
        done = TRUE;
        break;
    }
    return done;
}

// The yes/no dialog goes where some characters are free
static void EggDemo_InitDialog(EggDemoParam *param, EggDemoWork *work) {
    u32 pos = GFL_BGSystemAllocChar(1, 0x500, 1);

    GFL_BGSystemFreeCharMemory(1, pos, 0x500);
    work->dialogSetup.bg = 1;
    work->dialogSetup.x = 24;
    work->dialogSetup.y = 13;
    work->dialogSetup.palette = 1;
    work->dialogSetup.frameChar = pos;
    work->answer = ANSWER_NONE;
}

static void EggDemo_FreeDialog(EggDemoParam *param, EggDemoWork *work) {
}

static void EggDemo_UpdateDialog(EggDemoParam *param, EggDemoWork *work) {
    u32 result;

    switch (work->dialogState) {
    case DIALOG_CLOSED:
        break;
    case DIALOG_OPEN:
        result = ConfirmDialog_Update(work->dialog);
        if (result != BMP_MENU_NULL) {
            work->answer = result == CONFIRM_DIALOG_RESULT_YES ? ANSWER_YES : ANSWER_NUMBER;
            work->dialogState = DIALOG_ANSWERED;
        }
        break;
    }
}

static void EggDemo_OpenDialog(EggDemoParam *param, EggDemoWork *work) {
    work->dialog = ShopUI_CreateConfirmDialog(&work->dialogSetup, CHAR_POSITION(work->frameChars), 2, 0, work->heapId);
    work->answer = ANSWER_NONE;
    work->dialogState = DIALOG_OPEN;
}

static u32 EggDemo_GetAnswer(EggDemoParam *param, EggDemoWork *work) {
    return work->answer;
}
