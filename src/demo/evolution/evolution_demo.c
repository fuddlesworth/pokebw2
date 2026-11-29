// The ROM names this file shinka_demo.c.
#include "types.h"
#include "app/pokemon_status/pokemon_status.h"
#include "app/ui/ui_scene.h"
#include "app/ui/ui_yes_no_menu.h"
#include "battle/select/select_app_tool.h"
#include "battle/select/select_party_list_main.h"
#include "constants/arc.h"
#include "constants/battle.h"
#include "constants/items.h"
#include "constants/moves.h"
#include "constants/pokemon.h"
#include "constants/sound.h"
#include "constants/species.h"
#include "constants/text_banks.h"
#include "demo/evolution/evolution_demo.h"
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
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_species_names.h"
#include "system/game/game_data.h"
#include "system/game/game_record.h"
#include "system/game/game_system.h"
#include "system/net/net_game_beacon.h"
#include "system/player/player_mail.h"
#include "system/save_data/save_data_bag.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_key_cursor.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_palette_anim.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_word_set.h"
#include "text/system/evolution_demo.h"
#include "text/system/move_learning.h"
#include "text/system/yes_no.h"

// The evolution process: its steps, the music, the messages, learning the new form's moves and making a Shedinja

#define ACTOR_COUNT 6

// The move slot picked when no move is forgotten
#define FORGET_SLOT_NONE 4

// The events of the message that says a move was forgotten
enum {
    PRINT_EVENT_FORGET_SOUND = 3,
    PRINT_EVENT_WAIT_SOUND = 5,
};

// The steps of the process
enum {
    EVOLUTION_DEMO_WAIT,
    EVOLUTION_DEMO_FADE_IN,
    EVOLUTION_DEMO_WAIT_ACTORS,
    EVOLUTION_DEMO_SHOW_WINDOW,
    EVOLUTION_DEMO_PRINT_EVOLVING,
    EVOLUTION_DEMO_WAIT_EVOLVING,
    EVOLUTION_DEMO_WAIT_CRY,
    EVOLUTION_DEMO_WAIT_BGM,
    EVOLUTION_DEMO_EVOLVE,
    EVOLUTION_DEMO_EVOLVED,
    EVOLUTION_DEMO_SHOW_WINDOW_EVOLVED,
    EVOLUTION_DEMO_PRINT_EVOLVED,
    EVOLUTION_DEMO_WAIT_EVOLVED,
    EVOLUTION_DEMO_CANCELLED,
    EVOLUTION_DEMO_SHOW_WINDOW_CANCELLED,
    EVOLUTION_DEMO_PRINT_CANCELLED,
    EVOLUTION_DEMO_WAIT_CANCELLED,
    EVOLUTION_DEMO_AFTER_EVOLVING,
    EVOLUTION_DEMO_LEARN_MOVE,
    EVOLUTION_DEMO_WAIT_LEARNED,
    EVOLUTION_DEMO_PRINT_WANTS_MOVE,
    EVOLUTION_DEMO_WAIT_WANTS_MOVE,
    EVOLUTION_DEMO_WAIT_FORGET_ANSWER,
    EVOLUTION_DEMO_WAIT_FADE_OV207,
    EVOLUTION_DEMO_OV207,
    EVOLUTION_DEMO_OV207_END,
    EVOLUTION_DEMO_WAIT_FADE_OV207_END,
    EVOLUTION_DEMO_WAIT_FADE_OV287,
    EVOLUTION_DEMO_OV287,
    EVOLUTION_DEMO_WAIT_FADE_OV287_END,
    EVOLUTION_DEMO_OV287_END,
    EVOLUTION_DEMO_FORGET,
    EVOLUTION_DEMO_SHOW_WINDOW_FORGET,
    EVOLUTION_DEMO_PRINT_FORGOT,
    EVOLUTION_DEMO_WAIT_FORGOT,
    EVOLUTION_DEMO_WAIT_LEARNED_NEW,
    EVOLUTION_DEMO_GIVE_UP,
    EVOLUTION_DEMO_SHOW_WINDOW_GIVE_UP,
    EVOLUTION_DEMO_PRINT_GIVE_UP,
    EVOLUTION_DEMO_WAIT_GIVE_UP,
    EVOLUTION_DEMO_WAIT_GIVE_UP_ANSWER,
    EVOLUTION_DEMO_WAIT_NOT_LEARNED,
    EVOLUTION_DEMO_END,
    EVOLUTION_DEMO_WAIT_BGM_END,
    EVOLUTION_DEMO_WAIT_FADE_END,
    EVOLUTION_DEMO_DONE,
};

// What the music is doing
enum {
    BGM_IDLE,
    BGM_FADE_OUT,
    BGM_PLAY,
    BGM_LOAD_TRADE,
    BGM_TRADE,
    BGM_PUSHED,
    BGM_FADE_OUT_END,
    BGM_LOAD_FANFARE,
    BGM_FANFARE,
    BGM_LEVEL_UP,
};

// What to do with BG 1, the message window's, at the next VBlank
enum {
    BG1_NONE,
    BG1_SHOW,
    BG1_HIDE,
};

// The kinds of the words in a message
enum {
    WORD_STRING_BUFFER,
    WORD_SPECIES,
    WORD_NICKNAME,
    // A pointer to a u16 move
    WORD_MOVE,
    WORD_NONE,
};

typedef struct {
    u32 type;
    void *value;
} MessageWord;

typedef struct {
    HeapID heapId;
    HeapID graphicHeapId;
    EvolutionDemoGraphic *graphic;
    Font *font;
    PrintQueue *printQueue;
    PartyPkm *pkm;
    // The nickname before evolving
    StringBuf *nickname;
    u16 forgetMove;
    u8 slot;
    u16 move;
    u32 learnIndex;
    BOOL cancelled;
    u32 state;
    u32 wait;
    u32 bgm;
    u32 bgmStep;
    TCB *vblankTask;
    u32 chars;
    u32 palette;
    u32 cellAnims;
    CellActor *actors[ACTOR_COUNT];
    BOOL actorsCreated;
    PrintStream *printStream;
    TCBExManager *tcbExManager;
    BmpWindow *window;
    BmpWindow *blankWindow;
    u32 frameChars;
    MessageData *messageData;
    MessageData *moveMessageData;
    StringBuf *message;
    KeyCursor *keyCursor;
    u32 bg1Request;
    BOOL windowShown;
    MessageData *menuMessageData;
    StringBuf *choices[2];
    TwoChoiceMenu *menu;
    TCBManager *tcbManager;
    void *tcbBuffer;
    PaletteFade *paletteFade;
    // Whether the player was using the keys rather than the touch screen, for overlay 287's screen
    u8 usingKeys;
    BattlePartyListParam ov287Param;
    PokemonStatusParam *pstatusParam;
    EvolutionDemoView *view;
    EvolutionDemoEffect *effect;
    BOOL soundTimerOn;
    BOOL returnedSoundPlayed;
    BOOL reverseHandled;
    BOOL tradeSoundPlayed;
    GameProcManager *procManager;
} EvolutionDemoWork;

static BOOL EvolutionDemo_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL EvolutionDemo_Main(GameProc *proc, u32 *state, void *param, void *work);
static BOOL EvolutionDemo_Exit(GameProc *proc, u32 *state, void *param, void *work);
static void EvolutionDemo_InitGraphics(EvolutionDemoParam *param, EvolutionDemoWork *work);
static void EvolutionDemo_FreeGraphics(EvolutionDemoParam *param, EvolutionDemoWork *work);
static void EvolutionDemo_InitBGM(EvolutionDemoParam *param, EvolutionDemoWork *work);
static void EvolutionDemo_FreeBGM(EvolutionDemoParam *param, EvolutionDemoWork *work);
static void EvolutionDemo_UpdateBGM(EvolutionDemoParam *param, EvolutionDemoWork *work);
static BOOL EvolutionDemo_IsBGMFadingOut(EvolutionDemoParam *param, EvolutionDemoWork *work);
static void EvolutionDemo_RestoreBGM(EvolutionDemoParam *param, EvolutionDemoWork *work);
static void EvolutionDemo_PlayBGM(EvolutionDemoParam *param, EvolutionDemoWork *work);
static BOOL EvolutionDemo_IsBGMPlaying(EvolutionDemoParam *param, EvolutionDemoWork *work);
static void EvolutionDemo_PlayTrade(EvolutionDemoParam *param, EvolutionDemoWork *work);
static void EvolutionDemo_PushBGM(EvolutionDemoParam *param, EvolutionDemoWork *work);
static void EvolutionDemo_PopBGM(EvolutionDemoParam *param, EvolutionDemoWork *work);
static BOOL EvolutionDemo_IsTradePlaying(EvolutionDemoParam *param, EvolutionDemoWork *work);
static void EvolutionDemo_FadeOutBGM(EvolutionDemoParam *param, EvolutionDemoWork *work);
static BOOL EvolutionDemo_IsBGMFadingOutEnd(EvolutionDemoParam *param, EvolutionDemoWork *work);
static void EvolutionDemo_PlayFanfare(EvolutionDemoParam *param, EvolutionDemoWork *work);
static BOOL EvolutionDemo_IsFanfarePlaying(EvolutionDemoParam *param, EvolutionDemoWork *work);
static void EvolutionDemo_PlayLevelUp(EvolutionDemoParam *param, EvolutionDemoWork *work);
static void EvolutionDemo_DiscardBGM(EvolutionDemoParam *param, EvolutionDemoWork *work);
static void EvolutionDemo_InitBG(EvolutionDemoParam *param, EvolutionDemoWork *work);
static void EvolutionDemo_FreeBG(EvolutionDemoParam *param, EvolutionDemoWork *work);
static void EvolutionDemo_InitActors(EvolutionDemoParam *param, EvolutionDemoWork *work);
static void EvolutionDemo_FreeActors(EvolutionDemoParam *param, EvolutionDemoWork *work);
static void EvolutionDemo_StartActors(EvolutionDemoParam *param, EvolutionDemoWork *work);
static BOOL EvolutionDemo_AreActorsDone(EvolutionDemoParam *param, EvolutionDemoWork *work);
static void EvolutionDemo_VBlank(TCB *tcb, void *data);
static void EvolutionDemo_InitMessage(EvolutionDemoParam *param, EvolutionDemoWork *work);
static void EvolutionDemo_FreeMessage(EvolutionDemoParam *param, EvolutionDemoWork *work);
static void EvolutionDemo_UpdateMessage(EvolutionDemoParam *param, EvolutionDemoWork *work);
static BOOL EvolutionDemo_OnPrintEvent(u32 event);
static void EvolutionDemo_Print(EvolutionDemoWork *work, MessageData *messageData, u32 messageId,
                                PrintStreamCallback callback, u32 type0, void *word0, u32 type1, void *word1);
static BOOL EvolutionDemo_IsPrintDone(EvolutionDemoWork *work);
static BOOL EvolutionDemo_WaitButton(EvolutionDemoWork *work);
static void EvolutionDemo_ClearWindow(EvolutionDemoWork *work, u8 color);
static void EvolutionDemo_ShowWindow(EvolutionDemoParam *param, EvolutionDemoWork *work, BOOL show);
static void EvolutionDemo_InitMenu(EvolutionDemoParam *param, EvolutionDemoWork *work);
static void EvolutionDemo_FreeMenu(EvolutionDemoParam *param, EvolutionDemoWork *work);
static void EvolutionDemo_SetMenuChoices(EvolutionDemoWork *work, MessageData *messageData0, u32 messageId0, u32 type00,
                                         void *word00, u32 type10, void *word10, MessageData *messageData1,
                                         u32 messageId1, u32 type01, void *word01, u32 type11, void *word11);
static StringBuf *EvolutionDemo_FormatMessage(HeapID heapId, MessageData *messageData, u32 messageId, u32 type0,
                                              void *word0, u32 type1, void *word1);
static void EvolutionDemo_MakeShedinja(EvolutionDemoParam *param, EvolutionDemoWork *work);
static void EvolutionDemo_RemoveHeldItem(EvolutionDemoParam *param, EvolutionDemoWork *work);

const GameProcFunctions EVOLUTION_DEMO_PROC_FUNCTIONS = { EvolutionDemo_Init, EvolutionDemo_Main, EvolutionDemo_Exit };

static const CellActorSetup sActorSetups[ACTOR_COUNT] = {
    { 128, 96, 0, 0, 1 }, { 128, 96, 1, 0, 1 }, { 128, 96, 2, 0, 1 },
    { 128, 96, 3, 0, 1 }, { 128, 96, 4, 0, 1 }, { 128, 96, 5, 0, 1 },
};

static BOOL EvolutionDemo_Init(GameProc *proc, u32 *state, void *param, void *data) {
    EvolutionDemoParam *demoParam = param;
    EvolutionDemoWork *work;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_EVOLUTION_DEMO, 0x10000);
    work = GFL_ProcInitSubsystem(proc, sizeof(EvolutionDemoWork), HEAPID_EVOLUTION_DEMO);
    MI_CpuFill8(work, 0, sizeof(EvolutionDemoWork));
    work->heapId = HEAPID_EVOLUTION_DEMO;
    work->state = EVOLUTION_DEMO_WAIT;
    work->wait = 5;
    work->bgm = BGM_IDLE;
    work->pkm = PokemonParty_GetPkm(demoParam->party, demoParam->partyIndex);
    work->nickname = GFL_StringBufCreate(256, work->heapId);
    PokemonParty_GetParam(work->pkm, PKM_PARAM_NICKNAME, work->nickname);
    work->cancelled = FALSE;
    work->tcbManager = NULL;
    work->tcbBuffer = NULL;
    work->paletteFade = NULL;
    work->usingKeys = FALSE;
    work->pstatusParam = GFL_HeapAllocate(work->heapId, sizeof(PokemonStatusParam), TRUE, "shinka_demo.c", 578);
    GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 16, -16);
    EvolutionDemo_InitBGM(param, work);
    work->vblankTask = GFL_VBlankTCBAdd(EvolutionDemo_VBlank, work, 1);
    work->soundTimerOn = FALSE;
    work->returnedSoundPlayed = FALSE;
    work->reverseHandled = FALSE;
    work->tradeSoundPlayed = FALSE;
    work->procManager = CreateGameProcManager(work->heapId);
    EvolutionDemo_InitGraphics(param, work);
    GFL_NetSetIconScreen(0, work->heapId);
    return TRUE;
}

static BOOL EvolutionDemo_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    EvolutionDemoWork *work = data;

    EvolutionDemo_FreeGraphics(param, work);
    FreeGameProcManager(work->procManager);
    GFL_TCBRemove(work->vblankTask);
    EvolutionDemo_FreeBGM(param, work);
    GFL_HeapFree(work->pstatusParam);
    GFL_StringBufFree(work->nickname);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_EVOLUTION_DEMO);
    return TRUE;
}

static BOOL EvolutionDemo_Main(GameProc *proc, u32 *state, void *param, void *data) {
    EvolutionDemoParam *demoParam = param;
    EvolutionDemoWork *work = data;
    BOOL procRunning;
    u32 keys;
    u32 result;
    PokemonDexSave *pokedex;
    GameRecords *records;
    SaveControl *save;

    procRunning = GFL_ProcManagerUpdate(work->procManager);
    if (procRunning == TRUE) {
        return FALSE;
    }
    if (work->state != EVOLUTION_DEMO_OV207 && work->state != EVOLUTION_DEMO_OV207_END && work->printStream != NULL) {
        KeyCursor_Update(work->keyCursor, work->printStream, work->window);
    }
    switch (work->state) {
    case EVOLUTION_DEMO_WAIT:
        if (work->wait == 0) {
            work->state = EVOLUTION_DEMO_FADE_IN;
            GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 0, -16);
        } else {
            work->wait--;
        }
        break;
    case EVOLUTION_DEMO_FADE_IN:
        if (GFL_FadeIsRunning() == FALSE) {
            work->state = EVOLUTION_DEMO_WAIT_ACTORS;
            EvolutionDemo_StartActors(param, work);
        }
        break;
    case EVOLUTION_DEMO_WAIT_ACTORS:
        if (EvolutionDemo_IsBGMFadingOut(param, work) == FALSE && EvolutionDemo_AreActorsDone(param, work)) {
            if (work->windowShown) {
                work->state = EVOLUTION_DEMO_PRINT_EVOLVING;
            } else {
                work->state = EVOLUTION_DEMO_SHOW_WINDOW;
                EvolutionDemo_ShowWindow(param, work, TRUE);
            }
        }
        break;
    case EVOLUTION_DEMO_SHOW_WINDOW:
        work->bg1Request = BG1_SHOW;
        work->state = EVOLUTION_DEMO_PRINT_EVOLVING;
        break;
    case EVOLUTION_DEMO_PRINT_EVOLVING:
        EvolutionDemo_Print(work, work->messageData, EvolutionDemo_Text_WhatEvolving, NULL, WORD_NICKNAME, work->pkm,
                            WORD_NONE, NULL);
        work->state = EVOLUTION_DEMO_WAIT_EVOLVING;
        break;
    case EVOLUTION_DEMO_WAIT_EVOLVING:
        if (EvolutionDemo_IsPrintDone(work) && EvolutionDemo_WaitButton(work)) {
            EvolutionDemo_ShowWindow(param, work, FALSE);
            work->state = EVOLUTION_DEMO_WAIT_CRY;
            EvolutionDemoView_Start(work->view);
        }
        break;
    case EVOLUTION_DEMO_WAIT_CRY:
        if (EvolutionDemoView_IsCryDone(work->view)) {
            work->state = EVOLUTION_DEMO_WAIT_BGM;
            EvolutionDemo_PlayBGM(param, work);
        }
        break;
    case EVOLUTION_DEMO_WAIT_BGM:
        if (EvolutionDemo_IsBGMPlaying(param, work) == FALSE) {
            work->state = EVOLUTION_DEMO_EVOLVE;
            EvolutionDemoView_Evolve(work->view);
            EvolutionDemoEffect_Start(work->effect);
            GFL_SoundSEPlay(SEQ_SE_SHDEMO_01);
            work->soundTimerOn = TRUE;
            work->wait = 0;
        }
        break;
    case EVOLUTION_DEMO_EVOLVE:
        keys = GCTX_HIDGetPressedKeys();
        if (EvolutionDemoView_IsDone(work->view)) {
            if (work->cancelled) {
                work->state = EVOLUTION_DEMO_CANCELLED;
            } else {
                work->state = EVOLUTION_DEMO_EVOLVED;
            }
            break;
        }
        if (EvolutionDemoView_HavePiecesStarted(work->view)) {
            EvolutionDemo_PlayTrade(param, work);
        }
        if (EvolutionDemoView_ShouldPushBGM(work->view)) {
            EvolutionDemo_PushBGM(param, work);
        }
        if (EvolutionDemoView_HavePiecesReturned(work->view)) {
            EvolutionDemoEffect_Start3D(work->effect);
            if (work->returnedSoundPlayed == FALSE) {
                GFL_SoundSEPlay(SEQ_SE_SHDEMO_04);
                work->soundTimerOn = FALSE;
                work->returnedSoundPlayed = TRUE;
            }
        }
        if (EvolutionDemoEffect_Is3DHeld(work->effect)) {
            EvolutionDemoView_Reveal(work->view);
        }
        if (EvolutionDemoEffect_Is3DReversing(work->effect)) {
            EvolutionDemoView_FadeIn(work->view);
            if (work->reverseHandled == FALSE) {
                if (work->cancelled == FALSE) {
                    work->soundTimerOn = TRUE;
                }
                work->reverseHandled = TRUE;
            }
        }
        if (work->soundTimerOn) {
            if (work->tradeSoundPlayed == FALSE && work->wait >= 90) {
                if (EvolutionDemo_IsTradePlaying(param, work)) {
                    GFL_SoundSEPlay(SEQ_SE_SHDEMO_02);
                    work->tradeSoundPlayed = TRUE;
                }
            } else if (work->wait == 530 || work->wait == 585 || work->wait == 640 || work->wait == 695) {
                GFL_SoundSEPlay(SEQ_SE_SHDEMO_03);
            } else if (work->wait == 740) {
                GFL_SoundSEPlay(SEQ_SE_SHDEMO_05);
            }
            work->wait++;
        }
        if (demoParam->canCancel && EvolutionDemo_IsTradePlaying(param, work) && work->cancelled == FALSE &&
            (keys & PAD_BUTTON_B) && EvolutionDemoView_Cancel(work->view)) {
            work->cancelled = TRUE;
            GCTX_HIDSetUsingTouch(FALSE);
            EvolutionDemoEffect_Cancel(work->effect);
        }
        break;
    case EVOLUTION_DEMO_EVOLVED:
        setChangedPkmSpecies(work->pkm, demoParam->species);
        if (demoParam->gameData != NULL) {
            pokedex = GameData_GetPokedex(demoParam->gameData);
            PokemonDex_RegistPkm(pokedex, work->pkm);
            addPkmToDex(pokedex, work->pkm);
        }
        GameBeaconSystem_SendEvolution(PokemonParty_GetParam(work->pkm, PKM_PARAM_SPECIES, NULL), work->nickname);
        EvolutionDemo_PlayFanfare(param, work);
        if (work->windowShown) {
            work->state = EVOLUTION_DEMO_PRINT_EVOLVED;
        } else {
            EvolutionDemo_ShowWindow(param, work, TRUE);
            work->state = EVOLUTION_DEMO_SHOW_WINDOW_EVOLVED;
        }
        break;
    case EVOLUTION_DEMO_SHOW_WINDOW_EVOLVED:
        work->bg1Request = BG1_SHOW;
        work->state = EVOLUTION_DEMO_PRINT_EVOLVED;
        break;
    case EVOLUTION_DEMO_PRINT_EVOLVED:
        EvolutionDemo_Print(work, work->messageData, EvolutionDemo_Text_CongratulationsEvolvedInto, NULL,
                            WORD_STRING_BUFFER, work->nickname, WORD_SPECIES, work->pkm);
        work->state = EVOLUTION_DEMO_WAIT_EVOLVED;
        break;
    case EVOLUTION_DEMO_WAIT_EVOLVED:
        if (EvolutionDemo_IsPrintDone(work) && EvolutionDemo_IsFanfarePlaying(param, work) == FALSE &&
            EvolutionDemo_WaitButton(work)) {
            records = GameData_GetRecords(demoParam->gameData);
            RecordAddOne(records, 10);
            RecordAddOne(records, 88);
            work->state = EVOLUTION_DEMO_AFTER_EVOLVING;
        }
        break;
    case EVOLUTION_DEMO_CANCELLED:
        if (work->cancelled) {
            EvolutionDemo_DiscardBGM(param, work);
        } else {
            EvolutionDemo_PopBGM(param, work);
        }
        if (work->windowShown) {
            work->state = EVOLUTION_DEMO_PRINT_CANCELLED;
        } else {
            EvolutionDemo_ShowWindow(param, work, TRUE);
            work->state = EVOLUTION_DEMO_SHOW_WINDOW_CANCELLED;
        }
        break;
    case EVOLUTION_DEMO_SHOW_WINDOW_CANCELLED:
        work->bg1Request = BG1_SHOW;
        work->state = EVOLUTION_DEMO_PRINT_CANCELLED;
        break;
    case EVOLUTION_DEMO_PRINT_CANCELLED:
        EvolutionDemo_Print(work, work->messageData, EvolutionDemo_Text_HuhStoppedEvolving, NULL, WORD_NICKNAME,
                            work->pkm, WORD_NONE, NULL);
        work->state = EVOLUTION_DEMO_WAIT_CANCELLED;
        break;
    case EVOLUTION_DEMO_WAIT_CANCELLED:
        if (EvolutionDemo_IsPrintDone(work) && EvolutionDemo_WaitButton(work)) {
            work->state = EVOLUTION_DEMO_END;
        }
        break;
    case EVOLUTION_DEMO_AFTER_EVOLVING:
        switch (demoParam->method) {
        case EVO_METHOD_SHEDINJA:
            EvolutionDemo_MakeShedinja(param, work);
            break;
        case EVO_METHOD_TRADE_WITH_ITEM:
        case EVO_METHOD_HELD_ITEM_DAY:
        case EVO_METHOD_HELD_ITEM_NIGHT:
            EvolutionDemo_RemoveHeldItem(param, work);
            break;
        }
        work->state = EVOLUTION_DEMO_LEARN_MOVE;
        work->learnIndex = 0;
        break;
    case EVOLUTION_DEMO_LEARN_MOVE:
        work->move = PokemonParty_LearnNextLevelMove(work->pkm, &work->learnIndex, work->heapId);
        if (work->move == MOVE_NONE) {
            work->state = EVOLUTION_DEMO_END;
        } else if (work->move != LEARN_MOVE_KNOWN) {
            if (work->move & LEARN_MOVE_NO_SLOT) {
                work->move &= 0x7fff;
                work->state = EVOLUTION_DEMO_PRINT_WANTS_MOVE;
            } else {
                work->state = EVOLUTION_DEMO_WAIT_LEARNED;
                EvolutionDemo_Print(work, work->moveMessageData, MoveLearning_Text_Learned, NULL, WORD_NICKNAME,
                                    work->pkm, WORD_MOVE, &work->move);
                EvolutionDemo_PlayLevelUp(param, work);
            }
        }
        break;
    case EVOLUTION_DEMO_WAIT_LEARNED:
        if (EvolutionDemo_IsPrintDone(work) && EvolutionDemo_WaitButton(work)) {
            work->state = EVOLUTION_DEMO_LEARN_MOVE;
        }
        break;
    case EVOLUTION_DEMO_PRINT_WANTS_MOVE:
        work->state = EVOLUTION_DEMO_WAIT_WANTS_MOVE;
        EvolutionDemo_Print(work, work->moveMessageData, MoveLearning_Text_WantsLearnMoveHowever, NULL, WORD_NICKNAME,
                            work->pkm, WORD_MOVE, &work->move);
        break;
    case EVOLUTION_DEMO_WAIT_WANTS_MOVE:
        if (EvolutionDemo_IsPrintDone(work)) {
            work->state = EVOLUTION_DEMO_WAIT_FORGET_ANSWER;
            EvolutionDemo_SetMenuChoices(work, work->menuMessageData, YesNo_Text_Forget, WORD_NONE, NULL, WORD_NONE,
                                         NULL, work->menuMessageData, YesNo_Text_KeepOldMoves, WORD_NONE, NULL,
                                         WORD_NONE, NULL);
            TwoChoiceMenu_Open(work->menu, work->choices[0], work->choices[1]);
        }
        break;
    case EVOLUTION_DEMO_WAIT_FORGET_ANSWER:
        result = TwoChoiceMenu_GetResult(work->menu);
        if (result == TWO_CHOICE_MENU_NONE) {
            break;
        }
        if (result == TWO_CHOICE_MENU_FIRST) {
            if (demoParam->fromField) {
                work->state = EVOLUTION_DEMO_WAIT_FADE_OV207;
                GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 0, 16, 0);
            } else {
                work->state = EVOLUTION_DEMO_WAIT_FADE_OV287;
                GFL_FadeSet(FADE_ENGINE_B_BLACK, 0, 16, 0);
            }
        } else if (result == TWO_CHOICE_MENU_SECOND) {
            work->state = EVOLUTION_DEMO_GIVE_UP;
        }
        TwoChoiceMenu_Close(work->menu);
        break;
    case EVOLUTION_DEMO_WAIT_FADE_OV207:
        if (GFL_FadeIsRunning() == FALSE) {
            EvolutionDemo_FreeGraphics(param, work);
            work->state = EVOLUTION_DEMO_OV207;
            save = GameData_GetSaveControl(demoParam->gameData);
            work->pstatusParam->dataType = PSTATUS_DATA_PARTY;
            work->pstatusParam->gameData = demoParam->gameData;
            work->pstatusParam->forceExit = FALSE;
            work->pstatusParam->party = demoParam->party;
            work->pstatusParam->trainerData = getTrainerDataBlkAddress(save);
            work->pstatusParam->partyCount = PokemonParty_GetPkmCount(demoParam->party);
            work->pstatusParam->partyIndex = demoParam->partyIndex;
            work->pstatusParam->move = work->move;
            work->pstatusParam->mode = PSTATUS_MODE_FORGET_MOVE;
            work->pstatusParam->page = PSTATUS_PAGE_SKILL;
            work->pstatusParam->fromFieldMenu = FALSE;
            GFL_OvlLoad(OVERLAY_PSTATUS);
            QueueGameProc(work->procManager, OVERLAY_NONE, &PSTATUS_PROC_FUNCTIONS, work->pstatusParam);
        }
        break;
    case EVOLUTION_DEMO_OV207:
        if (procRunning != TRUE) {
            work->state = EVOLUTION_DEMO_OV207_END;
            break;
        }
        return FALSE;
    case EVOLUTION_DEMO_OV207_END:
        GFL_OvlUnload(OVERLAY_PSTATUS);
        work->state = EVOLUTION_DEMO_WAIT_FADE_OV207_END;
        EvolutionDemo_InitGraphics(param, work);
        GFL_NetSetIconScreen(0, work->heapId);
        GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 0, 0);
        break;
    case EVOLUTION_DEMO_WAIT_FADE_OV207_END:
        if (GFL_FadeIsRunning() == FALSE) {
            switch (work->pstatusParam->result) {
            case PSTATUS_RESULT_FORGET:
                work->slot = work->pstatusParam->slot;
                work->forgetMove = PokemonParty_GetParam(work->pkm, PKM_PARAM_MOVE1 + work->slot, NULL);
                work->state = EVOLUTION_DEMO_FORGET;
                break;
            case PSTATUS_RESULT_BACK:
            case PSTATUS_RESULT_CLOSE:
            default:
                work->state = EVOLUTION_DEMO_GIVE_UP;
                break;
            }
        }
        break;
    case EVOLUTION_DEMO_WAIT_FADE_OV287:
        if (GFL_FadeIsRunning() == FALSE) {
            work->state = EVOLUTION_DEMO_OV287;
            TwoChoiceMenu_Free(work->menu);
            work->menu = NULL;
            EvolutionDemoGraphic_FreeSubBG(work->graphic);
            work->usingKeys = GCTX_HIDIsUsingTouch() == FALSE;
            work->tcbBuffer =
                GFL_HeapAllocate(work->heapId, GFL_TCBManagerCalculationAllocSize(8), FALSE, "shinka_demo.c", 1360);
            MI_CpuFill8(work->tcbBuffer, 0, GFL_TCBManagerCalculationAllocSize(8));
            work->tcbManager = GFL_TCBManagerCreate(8, work->tcbBuffer);
            work->paletteFade = PaletteFade_Create(work->heapId);
            PaletteFade_SetTransferAll(work->paletteFade, TRUE);
            PaletteFade_AllocBuffer(work->paletteFade, PALFADE_BUFFER_SUB_BG, 0x1e0, work->heapId);
            PaletteFade_AllocBuffer(work->paletteFade, PALFADE_BUFFER_SUB_OBJ, 0x1e0, work->heapId);
            work->ov287Param.gameData = demoParam->gameData;
            work->ov287Param.party = demoParam->party;
            work->ov287Param.font = work->font;
            work->ov287Param.heapId = work->heapId;
            work->ov287Param.mode = BATTLE_PARTY_LIST_MODE_FORGET_MOVE;
            work->ov287Param.done = FALSE;
            work->ov287Param.partyIndex = demoParam->partyIndex;
            work->ov287Param.move = work->move;
            work->ov287Param.battleStyle = BTL_STYLE_SINGLE;
            work->ov287Param.usingKeys = &work->usingKeys;
            work->ov287Param.tcbManager = work->tcbManager;
            work->ov287Param.paletteFade = work->paletteFade;
            work->ov287Param.playSound = TRUE;
            GFL_OvlLoad(OVERLAY_OV285);
            GFL_OvlLoad(OVERLAY_OV287);
            BattlePartyListMain_Start(&work->ov287Param);
            GFL_FadeSet(FADE_ENGINE_B_BLACK, 16, 0, 0);
        }
        break;
    case EVOLUTION_DEMO_OV287:
        GFL_TCBManagerUpdate(work->tcbManager);
        if (work->ov287Param.done) {
            work->state = EVOLUTION_DEMO_WAIT_FADE_OV287_END;
            GFL_FadeSet(FADE_ENGINE_B_BLACK, 0, 16, 0);
        }
        break;
    case EVOLUTION_DEMO_WAIT_FADE_OV287_END:
        if (GFL_FadeIsRunning() == FALSE) {
            work->state = EVOLUTION_DEMO_OV287_END;
            GFL_OvlUnload(OVERLAY_OV285);
            GFL_OvlUnload(OVERLAY_OV287);
            PaletteFade_FreeBuffer(work->paletteFade, PALFADE_BUFFER_SUB_BG);
            PaletteFade_FreeBuffer(work->paletteFade, PALFADE_BUFFER_SUB_OBJ);
            PaletteFade_Free(work->paletteFade);
            GFL_TCBManagerDelete(work->tcbManager);
            GFL_HeapFree(work->tcbBuffer);
            work->tcbManager = NULL;
            work->tcbBuffer = NULL;
            work->paletteFade = NULL;
            EvolutionDemoGraphic_InitSubBG(work->graphic);
            work->menu =
                TwoChoiceMenu_Create(work->heapId, 5, 0, 1, 0, EvolutionDemoGraphic_GetCellActorUnit(work->graphic),
                                     work->font, work->printQueue, 0);
            GFL_NetSetIconScreen(0, work->heapId);
            GFL_FadeSet(FADE_ENGINE_B_BLACK, 16, 0, 0);
        }
        break;
    case EVOLUTION_DEMO_OV287_END:
        if (GFL_FadeIsRunning() == FALSE) {
            work->slot = work->ov287Param.slot;
            if (work->slot == FORGET_SLOT_NONE) {
                work->state = EVOLUTION_DEMO_GIVE_UP;
            } else {
                work->forgetMove = PokemonParty_GetParam(work->pkm, PKM_PARAM_MOVE1 + work->slot, NULL);
                work->state = EVOLUTION_DEMO_FORGET;
            }
            GCTX_HIDSetUsingTouch(work->usingKeys ? FALSE : TRUE);
        }
        break;
    case EVOLUTION_DEMO_FORGET:
        if (work->windowShown) {
            work->state = EVOLUTION_DEMO_PRINT_FORGOT;
        } else {
            work->state = EVOLUTION_DEMO_SHOW_WINDOW_FORGET;
            EvolutionDemo_ShowWindow(param, work, TRUE);
        }
        break;
    case EVOLUTION_DEMO_SHOW_WINDOW_FORGET:
        work->bg1Request = BG1_SHOW;
        work->state = EVOLUTION_DEMO_PRINT_FORGOT;
        break;
    case EVOLUTION_DEMO_PRINT_FORGOT:
        EvolutionDemo_Print(work, work->moveMessageData, MoveLearning_Text_12TaDa, EvolutionDemo_OnPrintEvent,
                            WORD_NICKNAME, work->pkm, WORD_MOVE, &work->forgetMove);
        work->state = EVOLUTION_DEMO_WAIT_FORGOT;
        break;
    case EVOLUTION_DEMO_WAIT_FORGOT:
        if (EvolutionDemo_IsPrintDone(work)) {
            PokemonParty_SetMove(work->pkm, work->move, work->slot);
            work->state = EVOLUTION_DEMO_WAIT_LEARNED_NEW;
            EvolutionDemo_Print(work, work->moveMessageData, MoveLearning_Text_LearnedHowUse, NULL, WORD_NICKNAME,
                                work->pkm, WORD_MOVE, &work->move);
            EvolutionDemo_PlayLevelUp(param, work);
        }
        break;
    case EVOLUTION_DEMO_WAIT_LEARNED_NEW:
        if (EvolutionDemo_IsPrintDone(work)) {
            work->state = EVOLUTION_DEMO_LEARN_MOVE;
        }
        break;
    case EVOLUTION_DEMO_GIVE_UP:
        if (work->windowShown) {
            work->state = EVOLUTION_DEMO_PRINT_GIVE_UP;
        } else {
            work->state = EVOLUTION_DEMO_SHOW_WINDOW_GIVE_UP;
            EvolutionDemo_ShowWindow(param, work, TRUE);
        }
        break;
    case EVOLUTION_DEMO_SHOW_WINDOW_GIVE_UP:
        work->bg1Request = BG1_SHOW;
        work->state = EVOLUTION_DEMO_PRINT_GIVE_UP;
        break;
    case EVOLUTION_DEMO_PRINT_GIVE_UP:
        EvolutionDemo_Print(work, work->moveMessageData, MoveLearning_Text_GiveUpLearningMove, NULL, WORD_NONE, NULL,
                            WORD_MOVE, &work->move);
        work->state = EVOLUTION_DEMO_WAIT_GIVE_UP;
        break;
    case EVOLUTION_DEMO_WAIT_GIVE_UP:
        if (EvolutionDemo_IsPrintDone(work)) {
            work->state = EVOLUTION_DEMO_WAIT_GIVE_UP_ANSWER;
            EvolutionDemo_SetMenuChoices(work, work->menuMessageData, YesNo_Text_GiveUp, WORD_MOVE, &work->move,
                                         WORD_NONE, NULL, work->menuMessageData, YesNo_Text_DontGiveUp, WORD_MOVE,
                                         &work->move, WORD_NONE, NULL);
            TwoChoiceMenu_Open(work->menu, work->choices[0], work->choices[1]);
        }
        break;
    case EVOLUTION_DEMO_WAIT_GIVE_UP_ANSWER:
        result = TwoChoiceMenu_GetResult(work->menu);
        if (result == TWO_CHOICE_MENU_NONE) {
            break;
        }
        if (result == TWO_CHOICE_MENU_FIRST) {
            work->state = EVOLUTION_DEMO_WAIT_NOT_LEARNED;
            EvolutionDemo_Print(work, work->moveMessageData, MoveLearning_Text_DidNotLearn, NULL, WORD_NICKNAME,
                                work->pkm, WORD_MOVE, &work->move);
        } else if (result == TWO_CHOICE_MENU_SECOND) {
            work->state = EVOLUTION_DEMO_PRINT_WANTS_MOVE;
        }
        TwoChoiceMenu_Close(work->menu);
        break;
    case EVOLUTION_DEMO_WAIT_NOT_LEARNED:
        if (EvolutionDemo_IsPrintDone(work)) {
            work->state = EVOLUTION_DEMO_LEARN_MOVE;
        }
        break;
    case EVOLUTION_DEMO_END:
        if (work->cancelled) {
            GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 0, 16, 2);
            work->state = EVOLUTION_DEMO_WAIT_BGM_END;
        } else if (EvolutionDemo_IsTradePlaying(param, work)) {
            EvolutionDemo_FadeOutBGM(param, work);
            GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 0, 16, 2);
            work->state = EVOLUTION_DEMO_WAIT_BGM_END;
        }
        break;
    case EVOLUTION_DEMO_WAIT_BGM_END:
        if (EvolutionDemo_IsBGMFadingOutEnd(param, work) == FALSE) {
            work->state = EVOLUTION_DEMO_WAIT_FADE_END;
            EvolutionDemo_RestoreBGM(param, work);
        }
        break;
    case EVOLUTION_DEMO_WAIT_FADE_END:
        if (GFL_FadeIsRunning() == FALSE) {
            work->state = EVOLUTION_DEMO_DONE;
            return TRUE;
        }
        break;
    case EVOLUTION_DEMO_DONE:
        return TRUE;
    }
    EvolutionDemo_UpdateBGM(param, work);
    if (work->state != EVOLUTION_DEMO_OV207 && work->state != EVOLUTION_DEMO_OV207_END) {
        if (work->menu != NULL) {
            TwoChoiceMenu_Main(work->menu);
        }
        EvolutionDemo_UpdateMessage(param, work);
        PrintQueue_Main(work->printQueue);
        EvolutionDemoView_Update(work->view);
        EvolutionDemoEffect_Update(work->effect);
        EvolutionDemoGraphic_Update(work->graphic);
        EvolutionDemoGraphic_Begin3D(work->graphic);
        EvolutionDemoEffect_Draw(work->effect);
        EvolutionDemoView_Draw(work->view);
        EvolutionDemoGraphic_End3D(work->graphic);
    }
    return FALSE;
}

static void EvolutionDemo_InitGraphics(EvolutionDemoParam *param, EvolutionDemoWork *work) {
    u8 i;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_EVOLUTION_DEMO_GRAPHIC, 0x70000);
    work->graphicHeapId = HEAPID_EVOLUTION_DEMO_GRAPHIC;
    GFL_OvlLoad(OVERLAY_APP_UI);
    for (i = 0; i <= 7; i++) {
        GFL_BGSystemSetBGEnabled(i, FALSE);
    }
    work->graphic = EvolutionDemoGraphic_Create(GX_DISP_SELECT_MAIN_SUB, work->graphicHeapId);
    EvolutionDemoGraphic_InitSubBG(work->graphic);
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, 0, work->graphicHeapId);
    work->printQueue = PrintQueue_CreateDefault(work->graphicHeapId);
    EvolutionDemo_InitMessage(param, work);
    work->menu = NULL;
    EvolutionDemo_InitMenu(param, work);
    EvolutionDemo_InitBG(param, work);
    work->actorsCreated = FALSE;
    if (work->state == EVOLUTION_DEMO_WAIT) {
        EvolutionDemo_InitActors(param, work);
    }
    GFL_BGSystemSetBGPriority(0, 2);
    GFL_BGSystemSetBGPriority(2, 1);
    GFL_BGSystemSetBGPriority(1, 0);
    GFL_BGSystemSetBGPriority(4, 2);
    GFL_BGSystemSetBGEnabled(0, TRUE);
    GFL_BGSystemSetBGEnabled(2, TRUE);
    GFL_BGSystemSetBGEnabled(4, TRUE);
    GFL_BGSystemResetStdPalette(0, GX_RGB(0, 0, 0));
    GFL_BGSystemResetStdPalette(4, GX_RGB(0, 0, 0));
    if (work->state == EVOLUTION_DEMO_WAIT) {
        if (param->method == EVO_METHOD_ITEM || param->method == EVO_METHOD_ITEM_MALE ||
            param->method == EVO_METHOD_ITEM_FEMALE) {
            param->canCancel = FALSE;
        }
    }
    if (work->state == EVOLUTION_DEMO_WAIT) {
        work->view = EvolutionDemoView_Create(work->graphicHeapId, FALSE, work->pkm, param->species);
    } else {
        work->view = EvolutionDemoView_Create(work->graphicHeapId, TRUE, work->pkm, param->species);
    }
    if (work->state == EVOLUTION_DEMO_WAIT) {
        work->effect = EvolutionDemoEffect_Create(work->graphicHeapId, FALSE);
    } else {
        work->effect = EvolutionDemoEffect_Create(work->graphicHeapId, TRUE);
    }
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG0,
                       GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2 | GX_BLEND_PLANEMASK_BG3 |
                           GX_BLEND_PLANEMASK_OBJ | GX_BLEND_PLANEMASK_BD,
                       0, 0);
}

static void EvolutionDemo_FreeGraphics(EvolutionDemoParam *param, EvolutionDemoWork *work) {
    EvolutionDemoEffect_Free(work->effect);
    EvolutionDemoView_Free(work->view);
    EvolutionDemo_FreeActors(param, work);
    EvolutionDemo_FreeBG(param, work);
    EvolutionDemo_FreeMenu(param, work);
    EvolutionDemo_FreeMessage(param, work);
    PrintQueue_Clear(work->printQueue);
    PrintQueue_Free(work->printQueue);
    GFL_FontFree(work->font);
    EvolutionDemoGraphic_FreeSubBG(work->graphic);
    EvolutionDemoGraphic_Free(work->graphic);
    GFL_OvlUnload(OVERLAY_APP_UI);
    GFL_HeapDelete(HEAPID_EVOLUTION_DEMO_GRAPHIC);
}

// Fades out the music that was playing, to push it once it is quiet
static void EvolutionDemo_InitBGM(EvolutionDemoParam *param, EvolutionDemoWork *work) {
    if (param->fromField) {
        GFL_SoundBGMFadeOut(30);
    }
    work->bgm = BGM_FADE_OUT;
}

static void EvolutionDemo_FreeBGM(EvolutionDemoParam *param, EvolutionDemoWork *work) {
}

static void EvolutionDemo_UpdateBGM(EvolutionDemoParam *param, EvolutionDemoWork *work) {
    switch (work->bgm) {
    case BGM_FADE_OUT:
        if (GFL_SoundBGMIsFading() == FALSE) {
            if (param->fromField) {
                GFL_SoundBGMSetPaused(TRUE);
                GFL_SoundBGMPush();
            }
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
    case BGM_FADE_OUT_END:
        if (GFL_SoundBGMIsFading() == FALSE) {
            GFL_SoundBGMStopImmediate();
            work->bgm = BGM_IDLE;
        }
        break;
    case BGM_LOAD_FANFARE:
        if (GFL_SoundBGMLoadStep(SEQ_ME_SHINKAOME, &work->bgmStep, FALSE)) {
            work->bgm = BGM_FANFARE;
        }
        break;
    case BGM_FANFARE:
        if (GFL_SoundBGMIsPlaying() == FALSE) {
            EvolutionDemo_PopBGM(param, work);
        }
        break;
    case BGM_LEVEL_UP:
        if (GFL_SoundBGMIsPlaying() == FALSE) {
            EvolutionDemo_PopBGM(param, work);
        }
        break;
    }
}

static BOOL EvolutionDemo_IsBGMFadingOut(EvolutionDemoParam *param, EvolutionDemoWork *work) {
    return work->bgm == BGM_FADE_OUT;
}

// Brings back the music that was playing
static void EvolutionDemo_RestoreBGM(EvolutionDemoParam *param, EvolutionDemoWork *work) {
    if (work->bgm == BGM_IDLE && param->fromField) {
        GFL_SoundBGMPop();
        GFL_SoundBGMSetPaused(FALSE);
        GFL_SoundBGMFadeIn(60);
    }
}

static void EvolutionDemo_PlayBGM(EvolutionDemoParam *param, EvolutionDemoWork *work) {
    if (work->bgm == BGM_IDLE) {
        GFL_SoundBGMPlay(SEQ_BGM_SHINKA, SND_CHANNEL_MASK_ALL);
        work->bgm = BGM_PLAY;
    }
}

static BOOL EvolutionDemo_IsBGMPlaying(EvolutionDemoParam *param, EvolutionDemoWork *work) {
    return work->bgm == BGM_PLAY;
}

static void EvolutionDemo_PlayTrade(EvolutionDemoParam *param, EvolutionDemoWork *work) {
    if (work->bgm == BGM_IDLE) {
        work->bgmStep = 0;
        GFL_SoundBGMLoadStep(SEQ_BGM_KOUKAN, &work->bgmStep, TRUE);
        work->bgm = BGM_LOAD_TRADE;
    }
}

static void EvolutionDemo_PushBGM(EvolutionDemoParam *param, EvolutionDemoWork *work) {
    if (work->bgm == BGM_TRADE) {
        GFL_SoundBGMSetPaused(TRUE);
        GFL_SoundBGMPush();
        work->bgm = BGM_PUSHED;
    }
}

static void EvolutionDemo_PopBGM(EvolutionDemoParam *param, EvolutionDemoWork *work) {
    if (work->bgm == BGM_PUSHED || work->bgm == BGM_FANFARE || work->bgm == BGM_LEVEL_UP) {
        GFL_SoundBGMPop();
        GFL_SoundBGMSetPaused(FALSE);
        GFL_SoundBGMFadeIn(6);
        work->bgm = BGM_TRADE;
    }
}

static BOOL EvolutionDemo_IsTradePlaying(EvolutionDemoParam *param, EvolutionDemoWork *work) {
    return work->bgm == BGM_TRADE;
}

static void EvolutionDemo_FadeOutBGM(EvolutionDemoParam *param, EvolutionDemoWork *work) {
    if (work->bgm == BGM_TRADE) {
        GFL_SoundBGMFadeOut(60);
        work->bgm = BGM_FADE_OUT_END;
    }
}

static BOOL EvolutionDemo_IsBGMFadingOutEnd(EvolutionDemoParam *param, EvolutionDemoWork *work) {
    return work->bgm == BGM_FADE_OUT_END;
}

static void EvolutionDemo_PlayFanfare(EvolutionDemoParam *param, EvolutionDemoWork *work) {
    if (work->bgm == BGM_PUSHED) {
        work->bgmStep = 0;
        GFL_SoundBGMLoadStep(SEQ_ME_SHINKAOME, &work->bgmStep, TRUE);
        work->bgm = BGM_LOAD_FANFARE;
    }
}

static BOOL EvolutionDemo_IsFanfarePlaying(EvolutionDemoParam *param, EvolutionDemoWork *work) {
    return work->bgm == BGM_LOAD_FANFARE || work->bgm == BGM_FANFARE;
}

static void EvolutionDemo_PlayLevelUp(EvolutionDemoParam *param, EvolutionDemoWork *work) {
    if (work->bgm == BGM_TRADE) {
        EvolutionDemo_PushBGM(param, work);
        GFL_SoundBGMPlay(SEQ_ME_LVUP, SND_CHANNEL_MASK_ALL);
        work->bgm = BGM_LEVEL_UP;
    }
}

// Drops the pushed music, when the evolution has been stopped
static void EvolutionDemo_DiscardBGM(EvolutionDemoParam *param, EvolutionDemoWork *work) {
    if (work->bgm == BGM_PUSHED) {
        GFL_SoundBGMPop();
        GFL_SoundBGMStopImmediate();
        work->bgm = BGM_IDLE;
    }
}

static void EvolutionDemo_InitBG(EvolutionDemoParam *param, EvolutionDemoWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_EVOLUTION_DEMO, work->graphicHeapId);

    GFL_G2DIOLoadArcNCLRDefault(arc, 3, PALTYPE_MAIN_BG, 0, 0x20, work->graphicHeapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 5, 2, 0, 0, FALSE, work->graphicHeapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 4, 2, 0, 0, FALSE, work->graphicHeapId);
    GFL_ArcToolFree(arc);
    GFL_BGSystemLoadScript(2);
}

static void EvolutionDemo_FreeBG(EvolutionDemoParam *param, EvolutionDemoWork *work) {
}

static void EvolutionDemo_InitActors(EvolutionDemoParam *param, EvolutionDemoWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_EVOLUTION_DEMO, work->graphicHeapId);
    u8 i;

    work->palette = CellActorSystem_LoadPlttRange(arc, 3, CELL_ACTOR_VRAM_MAIN, 0, 0, 1, work->graphicHeapId);
    work->chars = CellActorSystem_LoadChars(arc, 2, FALSE, CELL_ACTOR_VRAM_MAIN, work->graphicHeapId);
    work->cellAnims = CellActorSystem_LoadCellAnims(arc, 1, 0, work->graphicHeapId);
    GFL_ArcToolFree(arc);
    for (i = 0; i < ACTOR_COUNT; i++) {
        work->actors[i] =
            CellActor_Create(EvolutionDemoGraphic_GetCellActorUnit(work->graphic), work->chars, work->palette,
                             work->cellAnims, &sActorSetups[i], CELL_ACTOR_SURFACE_MAIN, work->graphicHeapId);
        CellActor_SetAutoAnim(work->actors[i], FALSE);
    }
    work->actorsCreated = TRUE;
}

static void EvolutionDemo_FreeActors(EvolutionDemoParam *param, EvolutionDemoWork *work) {
    u8 i;

    if (work->actorsCreated) {
        for (i = 0; i < ACTOR_COUNT; i++) {
            CellActor_Delete(work->actors[i]);
        }
        CellActorSystem_FreeCellAnims(work->cellAnims);
        CellActorSystem_FreeChars(work->chars);
        CellActorSystem_FreePltt(work->palette);
        work->actorsCreated = FALSE;
    }
}

static void EvolutionDemo_StartActors(EvolutionDemoParam *param, EvolutionDemoWork *work) {
    u8 i;

    if (work->actorsCreated) {
        for (i = 0; i < ACTOR_COUNT; i++) {
            CellActor_SetAnimFrame(work->actors[i], 0);
            CellActor_SetAutoAnim(work->actors[i], TRUE);
        }
    }
}

// Frees the actors once they are done
static BOOL EvolutionDemo_AreActorsDone(EvolutionDemoParam *param, EvolutionDemoWork *work) {
    BOOL done;
    u8 i;

    if (work->actorsCreated) {
        done = TRUE;
        for (i = 0; i < ACTOR_COUNT; i++) {
            if (CellActor_IsAnimActive(work->actors[i])) {
                done = FALSE;
                break;
            }
        }
        if (done) {
            EvolutionDemo_FreeActors(param, work);
        }
        return done;
    }
    return TRUE;
}

static void EvolutionDemo_VBlank(TCB *tcb, void *data) {
    EvolutionDemoWork *work = data;

    switch (work->bg1Request) {
    case BG1_SHOW:
        GFL_BGSystemSetBGEnabled(1, TRUE);
        work->windowShown = TRUE;
        work->bg1Request = BG1_NONE;
        break;
    case BG1_HIDE:
        GFL_BGSystemSetBGEnabled(1, FALSE);
        work->windowShown = FALSE;
        work->bg1Request = BG1_NONE;
        break;
    }
    if (work->paletteFade != NULL) {
        PaletteFade_Transfer(work->paletteFade);
    }
}

static void EvolutionDemo_InitMessage(EvolutionDemoParam *param, EvolutionDemoWork *work) {
    BmpWindow *window;

    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_MAIN_BG, 0x20, 0x20, work->graphicHeapId);
    work->blankWindow = BmpWindow_CreateDynamic(1, 0, 0, 1, 1, 1, 0);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->blankWindow), 0);
    BmpWindow_FlushChar(work->blankWindow);
    work->window = BmpWindow_CreateDynamic(1, 1, 19, 30, 4, 1, 1);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->window), 0);
    window = work->window;
    BmpWindow_FlushChar(window);
    BmpWindow_FlushMap(window);
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(window));
    work->frameChars = LoadCursorImageEndOfHeap(1, 2, 0, work->graphicHeapId);
    work->messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_EVOLUTION_DEMO, work->graphicHeapId);
    work->moveMessageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_MOVE_LEARNING, work->graphicHeapId);
    work->tcbExManager = GFL_TCBExManagerCreate(work->graphicHeapId, work->graphicHeapId, 1, 0);
    GFL_TextRndUpdateColorIndexLUT(1, 2, 15);
    work->message = NULL;
    work->printStream = NULL;
    work->keyCursor = KeyCursor_Create(15, TRUE, TRUE, work->graphicHeapId);
    work->bg1Request = BG1_NONE;
    GFL_BGSystemSetBGEnabled(1, FALSE);
    work->windowShown = FALSE;
}

static void EvolutionDemo_FreeMessage(EvolutionDemoParam *param, EvolutionDemoWork *work) {
    KeyCursor_Free(work->keyCursor);
    if (work->printStream != NULL) {
        PrintStream_Delete(work->printStream);
    }
    GFL_TCBExManagerFree(work->tcbExManager);
    if (work->message != NULL) {
        GFL_StringBufFree(work->message);
    }
    GFL_MessageDataFree(work->messageData);
    GFL_MessageDataFree(work->moveMessageData);
    GFL_BGSystemFreeCharMemory(1, CHAR_POSITION(work->frameChars), CHAR_SIZE(work->frameChars));
    BmpWindow_Free(work->window);
    BmpWindow_Free(work->blankWindow);
}

static void EvolutionDemo_UpdateMessage(EvolutionDemoParam *param, EvolutionDemoWork *work) {
    GFL_TCBExManagerUpdate(work->tcbExManager);
}

// Plays the sounds of the message that the Pokémon forgot a move
static BOOL EvolutionDemo_OnPrintEvent(u32 event) {
    switch (event) {
    case PRINT_EVENT_FORGET_SOUND:
        GFL_SoundSEPlay(SEQ_SE_KON);
        break;
    case PRINT_EVENT_WAIT_SOUND:
        return GFL_SoundPlayerIsActiveAny();
    }
    return FALSE;
}

// Prints a message with up to two words, WORD_*
static void EvolutionDemo_Print(EvolutionDemoWork *work, MessageData *messageData, u32 messageId,
                                PrintStreamCallback callback, u32 type0, void *word0, u32 type1, void *word1) {
    EvolutionDemo_ClearWindow(work, 15);
    work->message =
        EvolutionDemo_FormatMessage(work->graphicHeapId, messageData, messageId, type0, word0, type1, word1);
    work->printStream =
        PrintStream_CreateWithCallback(work->window, 0, 0, work->message, work->font, TextSpeed_GetCurrentWait(),
                                       work->tcbExManager, 2, work->graphicHeapId, 15, callback);
}

static BOOL EvolutionDemo_IsPrintDone(EvolutionDemoWork *work) {
    BOOL done = FALSE;

    switch (PrintStream_GetState(work->printStream)) {
    case PRINT_STREAM_RUNNING:
        if ((GCTX_HIDGetHeldKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchHeld()) {
            PrintStream_SkipWait(work->printStream, 0);
            if (GCTX_HIDGetHeldKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
                GCTX_HIDSetUsingTouch(FALSE);
            } else {
                GCTX_HIDSetUsingTouch(TRUE);
            }
        }
        break;
    case PRINT_STREAM_PAUSED:
        if ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed()) {
            GFL_SoundSEPlay(SEQ_SE_MESSAGE);
            PrintStream_Continue(work->printStream);
            if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
                GCTX_HIDSetUsingTouch(FALSE);
            } else {
                GCTX_HIDSetUsingTouch(TRUE);
            }
        }
        break;
    case PRINT_STREAM_DONE:
        done = TRUE;
        break;
    }
    return done;
}

// Whether A or B was pressed or the touch screen touched
static BOOL EvolutionDemo_WaitButton(EvolutionDemoWork *work) {
    if ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed()) {
        if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
            GCTX_HIDSetUsingTouch(FALSE);
        } else {
            GCTX_HIDSetUsingTouch(TRUE);
        }
        return TRUE;
    }
    return FALSE;
}

static void EvolutionDemo_ClearWindow(EvolutionDemoWork *work, u8 color) {
    BmpWindow *window;

    GFL_BitmapFill(BmpWindow_GetBitmap(work->window), color);
    window = work->window;
    BmpWindow_FlushChar(window);
    BmpWindow_FlushMap(window);
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(window));
    if (work->printStream != NULL) {
        PrintStream_Delete(work->printStream);
    }
    if (work->message != NULL) {
        GFL_StringBufFree(work->message);
    }
    work->printStream = NULL;
    work->message = NULL;
}

// Draws the message window, or hides it at the next VBlank
static void EvolutionDemo_ShowWindow(EvolutionDemoParam *param, EvolutionDemoWork *work, BOOL show) {
    BmpWindow *window;

    if (show) {
        BmpWindow_DrawFrame(work->window, WINDOW_FRAME_TRANSFER_NOW, CHAR_POSITION(work->frameChars), 2);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->window), 15);
        window = work->window;
        BmpWindow_FlushChar(window);
        BmpWindow_FlushMap(window);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(window));
    } else {
        work->bg1Request = BG1_HIDE;
    }
}

static void EvolutionDemo_InitMenu(EvolutionDemoParam *param, EvolutionDemoWork *work) {
    work->menuMessageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_YES_NO, work->graphicHeapId);
    work->menu =
        TwoChoiceMenu_Create(work->graphicHeapId, 5, 0, 1, 0, EvolutionDemoGraphic_GetCellActorUnit(work->graphic),
                             work->font, work->printQueue, 0);
    work->choices[0] = NULL;
    work->choices[1] = NULL;
}

static void EvolutionDemo_FreeMenu(EvolutionDemoParam *param, EvolutionDemoWork *work) {
    TwoChoiceMenu_Free(work->menu);
    work->menu = NULL;
    if (work->choices[0] != NULL) {
        GFL_StringBufFree(work->choices[0]);
    }
    if (work->choices[1] != NULL) {
        GFL_StringBufFree(work->choices[1]);
    }
    GFL_MessageDataFree(work->menuMessageData);
}

static void EvolutionDemo_SetMenuChoices(EvolutionDemoWork *work, MessageData *messageData0, u32 messageId0, u32 type00,
                                         void *word00, u32 type10, void *word10, MessageData *messageData1,
                                         u32 messageId1, u32 type01, void *word01, u32 type11, void *word11) {
    if (work->choices[0] != NULL) {
        GFL_StringBufFree(work->choices[0]);
    }
    if (work->choices[1] != NULL) {
        GFL_StringBufFree(work->choices[1]);
    }
    work->choices[0] =
        EvolutionDemo_FormatMessage(work->graphicHeapId, messageData0, messageId0, type00, word00, type10, word10);
    work->choices[1] =
        EvolutionDemo_FormatMessage(work->graphicHeapId, messageData1, messageId1, type01, word01, type11, word11);
}

static StringBuf *EvolutionDemo_FormatMessage(HeapID heapId, MessageData *messageData, u32 messageId, u32 type0,
                                              void *word0, u32 type1, void *word1) {
    StringBuf *message;
    StringBuf *format;
    WordSet *wordSet;
    MessageWord words[2];
    u32 i;

    if (type0 == WORD_NONE && type1 == WORD_NONE) {
        message = GFL_MessageDataLoadStringBufferNew(messageData, messageId);
    } else {
        format = GFL_MessageDataLoadStringBufferNew(messageData, messageId);
        wordSet = GFL_WordSetSystemCreateDefault(heapId);
        words[0].type = type0;
        words[0].value = word0;
        words[1].type = type1;
        words[1].value = word1;
        for (i = 0; i < NELEMS(words); i++) {
            switch (words[i].type) {
            case WORD_STRING_BUFFER:
                GFL_WordSetSetStringBuffer(wordSet, i, words[i].value, 0, 1, 0);
                break;
            case WORD_SPECIES:
                setPartyPokemonSpeciesNameToStringBuffer(wordSet, i, words[i].value);
                break;
            case WORD_NICKNAME:
                loadPokemonNicknameToStringBuffer(wordSet, i, words[i].value);
                break;
            case WORD_MOVE:
                loadMoveNameToStringBuffer(wordSet, i, *(u16 *)words[i].value);
                break;
            }
        }
        message = GFL_StringBufCreate(256, heapId);
        GFL_WordSetFormatStringBuffer(wordSet, message, format);
        GFL_StringBufFree(format);
        GFL_WordSetSystemFree(wordSet);
    }
    return message;
}

// Adds a Shedinja to the party, using up a Poké Ball, if there is room in the party and a Poké Ball in the bag
static void EvolutionDemo_MakeShedinja(EvolutionDemoParam *param, EvolutionDemoWork *work) {
    BagSave *bag = GameData_GetBag(param->gameData);
    PartyPkm *shedinja;
    StringBuf *name;
    MailData *mail;
    PokemonDexSave *pokedex;
    GameRecords *records;
    int i;

    if (PokemonParty_GetPkmCount(param->party) < PokemonParty_GetCapacity(param->party) &&
        BagSave_CheckAmount(bag, ITEM_POKE_BALL, 1, work->heapId)) {
        shedinja = GFL_HeapAllocate(work->heapId, PokemonParty_GetPkmRawSize(), TRUE, "shinka_demo.c", 2815);
        copyPartyPkm(work->pkm, shedinja);
        setChangedPkmSpecies(shedinja, SPECIES_SHEDINJA);
        PokemonParty_SetParam(shedinja, PKM_PARAM_POKEBALL, ITEM_POKE_BALL);
        PokemonParty_SetParam(shedinja, PKM_PARAM_ITEM, ITEM_NONE);
        PokemonParty_SetParam(shedinja, PKM_PARAM_MARKINGS, 0);
        for (i = PKM_PARAM_RIBBON_CHAMPION_SINNOH; i < PKM_PARAM_MOVE1; i++) {
            PokemonParty_SetParam(shedinja, i, 0);
        }
        for (i = PKM_PARAM_RIBBON_G3_COOL; i < PKM_PARAM_FATEFUL_ENCOUNTER; i++) {
            PokemonParty_SetParam(shedinja, i, 0);
        }
        for (i = PKM_PARAM_RIBBON_G4_COOL; i < PKM_PARAM_OT_NAME; i++) {
            PokemonParty_SetParam(shedinja, i, 0);
        }
        name = GFL_MessageDataLoadStringBufferNew(g_PMLSpeciesNamesResident,
                                                  PokemonParty_GetParam(shedinja, PKM_PARAM_SPECIES, NULL));
        PokemonParty_SetParam(shedinja, PKM_PARAM_NICKNAME, (u32)name);
        GFL_StringBufFree(name);
        PokemonParty_SetParam(shedinja, PKM_PARAM_STATUS, 0);
        mail = CreateMailData(work->heapId);
        PokemonParty_SetParam(shedinja, PKM_PARAM_MAIL, (u32)mail);
        GFL_HeapFree(mail);
        PokemonParty_SetParam(shedinja, PKM_PARAM_CAPSULE_INDEX, 0);
        PokemonParty_SetParam(shedinja, PKM_PARAM_POKESTAR_FAME, 0);
        PokemonParty_AddPkm(param->party, shedinja);
        BagSave_SubItem(bag, ITEM_POKE_BALL, 1, work->heapId);
        GFL_HeapFree(shedinja);
        // Registers the Shedinja after freeing it
        pokedex = GameData_GetPokedex(param->gameData);
        PokemonDex_RegistPkm(pokedex, shedinja);
        addPkmToDex(pokedex, shedinja);
        records = GameData_GetRecords(param->gameData);
        RecordAddOne(records, 10);
        RecordAddOne(records, 88);
    }
}

// The held item that the Pokémon evolved with is used up
static void EvolutionDemo_RemoveHeldItem(EvolutionDemoParam *param, EvolutionDemoWork *work) {
    PokemonParty_SetParam(work->pkm, PKM_PARAM_ITEM, ITEM_NONE);
}
