// The ROM names this file zukan_nickname.c.
#include "types.h"
#include "app/pokedex/pokedex_nickname.h"
#include "battle/view/view_input.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "pml/pml_pokemon_party.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_palette_anim.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_word_set.h"
#include "text/system/pokedex_detail.h"
#include "text/system/yes_no.h"

// The nickname question of the Pokédex registration

// The BG of the windows
#define BG_TEXT 3
// The palette of the message font, and of the frame
#define PALETTE_FONT 9
#define PALETTE_FRAME 8
// The text colors of the message: the letter, its shadow and the background
#define COLOR_LETTER 1
#define COLOR_SHADOW 2
#define COLOR_BACKGROUND 15
// The frames that the question waits after the message about the box
#define WAIT_FRAMES 60

// The steps of the question
enum {
    STEP_IDLE,
    STEP_ASK,
    STEP_ANSWER,
    STEP_BOX_MESSAGE,
    STEP_BOX_MESSAGE_WAIT,
    STEP_DONE,
};

// The steps of the yes or no
enum {
    INPUT_IDLE,
    INPUT_WAIT_MESSAGE,
    INPUT_SHOW,
    INPUT_ASK,
    INPUT_ANSWERED,
};

struct PokedexNickname {
    u16 heapId;
    PartyPkm *pkm;
    StringBuf *boxMessage;
    BoxSaveAccessor *boxes;
    u32 box;
    CellActorUnit *unit;
    Font *font;
    PrintQueue *printQueue;
    GameData *gameData;
    BmpWindow *messageWindow;
    PrintStream *stream;
    StringBuf *message;
    u32 frameChars;
    TCBExManager *tcbManager;
    BmpWindow *blankWindow;
    u32 step;
    u32 answer;
    u32 timer;
    u8 isNPokemon;
    TCB *vblankTask;
    u32 inputStep;
    u8 keyCursorFlag;
    BattleViewInput *input;
    PaletteFade *paletteFade;
};

static void PokedexNickname_VBlank(TCB *tcb, void *data);
static void PokedexNickname_InitInput(PokedexNickname *nickname);
static void PokedexNickname_FreeInput(PokedexNickname *nickname);
static void PokedexNickname_UpdateInput(PokedexNickname *nickname);

// Nothing refers to this, but the ROM has it before the other tables
const s32 POKEDEX_NICKNAME_UNUSED_BUTTON_FLAGS[2] = { 1, 0 };
static const s32 sPokedexNicknameButtonFlags[2] = { 0, 0 };
static const s32 sPokedexNicknameButtonFlashRows[2] = { 4, 8 };
static const TouchRect sPokedexNicknameButtonRects[3] = {
    { 32, 80, 0, 255 },
    { 80, 128, 0, 255 },
    { TOUCH_RECT_END, 0, 0, 0 },
};
static const BattleViewInputButtonSet sPokedexNicknameButtonSet = { sPokedexNicknameButtonRects,
                                                                    sPokedexNicknameButtonFlags,
                                                                    sPokedexNicknameButtonFlashRows };

static const BattleViewInputKeyStop sPokedexNicknameKeyStops[2] = {
    { { 0, 0, 0, 0, -1, -1 }, KEY_CURSOR_NONE, 1, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 0, 1 },
    { { 1, 1, 1, 1, -1, -1 }, 0, KEY_CURSOR_NONE, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 1, 1 },
};

PokedexNickname *PokedexNickname_Create(HeapID heapId, PartyPkm *pkm, StringBuf *boxMessage, BoxSaveAccessor *boxes,
                                        u32 box, CellActorUnit *unit, Font *font, PrintQueue *printQueue,
                                        GameData *gameData) {
    PokedexNickname *nickname = GFL_HeapAllocate(heapId, sizeof(PokedexNickname), FALSE, "zukan_nickname.c", 209);
    WordSet *wordSet;
    MessageData *messageData;
    StringBuf *template;
    BOOL keyCursor;

    MI_CpuFill8(nickname, 0, sizeof(PokedexNickname));
    nickname->heapId = heapId;
    nickname->pkm = pkm;
    nickname->boxMessage = boxMessage;
    nickname->boxes = boxes;
    nickname->box = box;
    nickname->unit = unit;
    nickname->font = font;
    nickname->printQueue = printQueue;
    nickname->gameData = gameData;
    nickname->step = STEP_IDLE;
    nickname->answer = POKEDEX_NICKNAME_UNANSWERED;
    nickname->timer = 0;
    nickname->isNPokemon = PokemonParty_GetParam(pkm, PKM_PARAM_N_POKEMON, NULL);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 0x120, 0x20, nickname->heapId);

    wordSet = GFL_WordSetSystemCreateDefault(nickname->heapId);
    setPartyPokemonSpeciesNameToStringBuffer(wordSet, 0, nickname->pkm);
    messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_POKEDEX_DETAIL, nickname->heapId);
    template =
        GFL_MessageDataLoadStringBufferNew(messageData, PokedexDetail_Text_GiveNicknameCaught + nickname->isNPokemon);
    nickname->message = GFL_StringBufCreate(0x60, nickname->heapId);
    GFL_WordSetFormatStringBuffer(wordSet, nickname->message, template);
    GFL_StringBufFree(template);
    GFL_MessageDataFree(messageData);
    GFL_WordSetSystemFree(wordSet);

    nickname->blankWindow = BmpWindow_CreateDynamic(BG_TEXT, 0, 0, 1, 1, PALETTE_FONT, FALSE);
    GFL_BitmapFill(BmpWindow_GetBitmap(nickname->blankWindow), 0);
    BmpWindow_FlushChar(nickname->blankWindow);
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(nickname->blankWindow));
    nickname->tcbManager = GFL_TCBExManagerCreate(nickname->heapId, nickname->heapId, 1, 0);

    nickname->messageWindow = BmpWindow_CreateDynamic(BG_TEXT, 1, 19, 30, 4, PALETTE_FONT, TRUE);
    GFL_BitmapFill(BmpWindow_GetBitmap(nickname->messageWindow), COLOR_BACKGROUND);
    GFL_TextRndUpdateColorIndexLUT(COLOR_LETTER, COLOR_SHADOW, COLOR_BACKGROUND);
    nickname->stream =
        PrintStream_Create(nickname->messageWindow, 0, 0, nickname->message, nickname->font, TextSpeed_GetCurrentWait(),
                           nickname->tcbManager, 2, nickname->heapId, COLOR_BACKGROUND);
    nickname->frameChars = LoadCursorImageEndOfHeap(BG_TEXT, PALETTE_FRAME, 0, nickname->heapId);
    keyCursor = TRUE;
    if (GCTX_HIDIsUsingTouch()) {
        keyCursor = FALSE;
    }
    nickname->keyCursorFlag = keyCursor;
    PokedexNickname_InitInput(nickname);
    nickname->vblankTask = GFL_VBlankTCBAdd(PokedexNickname_VBlank, nickname, 1);
    return nickname;
}

void PokedexNickname_Free(PokedexNickname *nickname) {
    PokedexNickname_FreeInput(nickname);
    GFL_TCBRemove(nickname->vblankTask);
    PrintStream_Delete(nickname->stream);
    GFL_BGSystemFreeCharMemory(BG_TEXT, CHAR_POSITION(nickname->frameChars), CHAR_SIZE(nickname->frameChars));
    BmpWindow_Free(nickname->messageWindow);
    GFL_StringBufFree(nickname->message);
    GFL_TCBExManagerFree(nickname->tcbManager);
    BmpWindow_Free(nickname->blankWindow);
    GFL_HeapFree(nickname);
}

BOOL PokedexNickname_Update(PokedexNickname *nickname) {
    BOOL done = FALSE;
    BOOL pressed;
    u32 state;
    WordSet *wordSet;

    switch (nickname->step) {
    case STEP_IDLE:
        break;
    case STEP_ASK:
        GFL_TCBExManagerUpdate(nickname->tcbManager);
        state = PrintStream_GetState(nickname->stream);
        if (state == PRINT_STREAM_DONE) {
            nickname->step = STEP_ANSWER;
            if (nickname->isNPokemon) {
                nickname->inputStep = INPUT_WAIT_MESSAGE;
            } else {
                nickname->inputStep = INPUT_SHOW;
            }
            break;
        }
        switch (state) {
        case PRINT_STREAM_RUNNING:
            pressed = FALSE;
            if (GCTX_HIDGetHeldKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
                GCTX_HIDSetUsingTouch(FALSE);
                pressed = TRUE;
            } else if (GFL_HIDIsTouchHeld()) {
                pressed = TRUE;
                GCTX_HIDSetUsingTouch(TRUE);
            }
            if (pressed) {
                PrintStream_SkipWait(nickname->stream, 0);
            }
            break;
        case PRINT_STREAM_PAUSED:
            pressed = FALSE;
            if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
                GCTX_HIDSetUsingTouch(FALSE);
                pressed = TRUE;
            } else if (GFL_HIDIsTouchPressed()) {
                pressed = TRUE;
                GCTX_HIDSetUsingTouch(TRUE);
            }
            if (pressed) {
                PrintStream_Continue(nickname->stream);
                GFL_SoundSEPlay(SEQ_SE_MESSAGE);
            }
            break;
        }
        break;
    case STEP_ANSWER:
        if (nickname->answer == POKEDEX_NICKNAME_UNANSWERED) {
            break;
        }
        if (nickname->answer == POKEDEX_NICKNAME_NUMBER) {
            if (nickname->boxMessage == NULL) {
                nickname->step = STEP_DONE;
                break;
            }
            GFL_BitmapFill(BmpWindow_GetBitmap(nickname->messageWindow), COLOR_BACKGROUND);
            PrintStream_Delete(nickname->stream);
            GFL_StringBufFree(nickname->message);
            wordSet = GFL_WordSetSystemCreateDefault(nickname->heapId);
            loadPokemonNicknameToStringBuffer(wordSet, 0, nickname->pkm);
            loadBoxNameForDisplay(wordSet, 1, nickname->boxes, nickname->box);
            nickname->message = GFL_StringBufCreate(0x60, nickname->heapId);
            GFL_WordSetFormatStringBuffer(wordSet, nickname->message, nickname->boxMessage);
            GFL_WordSetSystemFree(wordSet);
            nickname->stream = PrintStream_Create(nickname->messageWindow, 0, 0, nickname->message, nickname->font,
                                                  TextSpeed_GetCurrentWait(), nickname->tcbManager, 2, nickname->heapId,
                                                  COLOR_BACKGROUND);
            nickname->step = STEP_BOX_MESSAGE;
        } else {
            nickname->step = STEP_DONE;
        }
        break;
    case STEP_BOX_MESSAGE:
        GFL_TCBExManagerUpdate(nickname->tcbManager);
        state = PrintStream_GetState(nickname->stream);
        if (state == PRINT_STREAM_DONE) {
            nickname->step = STEP_BOX_MESSAGE_WAIT;
            break;
        }
        switch (state) {
        case PRINT_STREAM_RUNNING:
            pressed = FALSE;
            if (GCTX_HIDGetHeldKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
                GCTX_HIDSetUsingTouch(FALSE);
                pressed = TRUE;
            } else if (GFL_HIDIsTouchHeld()) {
                pressed = TRUE;
                GCTX_HIDSetUsingTouch(TRUE);
            }
            if (pressed) {
                PrintStream_SkipWait(nickname->stream, 0);
            }
            break;
        case PRINT_STREAM_PAUSED:
            pressed = FALSE;
            if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
                GCTX_HIDSetUsingTouch(FALSE);
                pressed = TRUE;
            } else if (GFL_HIDIsTouchPressed()) {
                pressed = TRUE;
                GCTX_HIDSetUsingTouch(TRUE);
            }
            if (pressed) {
                PrintStream_Continue(nickname->stream);
                GFL_SoundSEPlay(SEQ_SE_MESSAGE);
            }
            break;
        }
        break;
    case STEP_BOX_MESSAGE_WAIT:
        nickname->timer++;
        if (nickname->timer == WAIT_FRAMES) {
            nickname->step = STEP_DONE;
        }
        break;
    case STEP_DONE:
        done = TRUE;
        break;
    }
    PokedexNickname_UpdateInput(nickname);
    return done;
}

void PokedexNickname_Start(PokedexNickname *nickname) {
    if (nickname->step == STEP_IDLE) {
        BmpWindow *window;

        BmpWindow_DrawFrame(nickname->messageWindow, 1, CHAR_POSITION(nickname->frameChars), PALETTE_FRAME);
        window = nickname->messageWindow;
        BmpWindow_FlushChar(window);
        BmpWindow_FlushMap(window);
        GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(window));
        nickname->step = STEP_ASK;
    }
}

u32 PokedexNickname_GetAnswer(PokedexNickname *nickname) {
    return nickname->answer;
}

static void PokedexNickname_VBlank(TCB *tcb, void *data) {
    PokedexNickname *nickname = data;

    if (nickname->paletteFade != NULL) {
        PaletteFade_Transfer(nickname->paletteFade);
    }
}

static void PokedexNickname_InitInput(PokedexNickname *nickname) {
    GFL_OvlLoad(OVERLAY_ID(168));
    nickname->paletteFade = PaletteFade_Create(nickname->heapId);
    PaletteFade_SetTransferAll(nickname->paletteFade, TRUE);
    PaletteFade_AllocBuffer(nickname->paletteFade, 1, 0x1e0, nickname->heapId);
    PaletteFade_AllocBuffer(nickname->paletteFade, 3, 0x1e0, nickname->heapId);
    nickname->input = BattleViewInput_CreateSimple(nickname->gameData, 0, nickname->paletteFade, nickname->font,
                                                   &nickname->keyCursorFlag, nickname->heapId);
    nickname->inputStep = INPUT_IDLE;
}

static void PokedexNickname_FreeInput(PokedexNickname *nickname) {
    BattleViewInput_Delete(nickname->input);
    PaletteFade_FreeBuffer(nickname->paletteFade, 1);
    PaletteFade_FreeBuffer(nickname->paletteFade, 3);
    PaletteFade_Free(nickname->paletteFade);
    nickname->paletteFade = NULL;
    GFL_OvlUnload(OVERLAY_ID(168));
}

static void PokedexNickname_UpdateInput(PokedexNickname *nickname) {
    switch (nickname->inputStep) {
    case INPUT_IDLE:
        break;
    case INPUT_WAIT_MESSAGE: {
        BOOL pressed = FALSE;

        if (GCTX_HIDGetHeldKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
            GCTX_HIDSetUsingTouch(FALSE);
            pressed = TRUE;
        } else if (GFL_HIDIsTouchHeld()) {
            pressed = TRUE;
            GCTX_HIDSetUsingTouch(TRUE);
        }
        if (pressed) {
            GFL_SoundSEPlay(SEQ_SE_MESSAGE);
            nickname->answer = POKEDEX_NICKNAME_NUMBER;
            nickname->inputStep = INPUT_ANSWERED;
        }
        break;
    }
    case INPUT_SHOW: {
        MessageData *messageData;
        BattleViewInputYesNoParam param;
        nickname->keyCursorFlag = GCTX_HIDIsUsingTouch() ? FALSE : TRUE;
        messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_YES_NO, nickname->heapId);
        param.strs[0] = GFL_MessageDataLoadStringBufferNew(messageData, YesNo_Text_Yes);
        param.strs[1] = GFL_MessageDataLoadStringBufferNew(messageData, YesNo_Text_No);
        param.canCancel = TRUE;
        BattleViewInput_SetScreen(nickname->input, BATTLE_VIEW_INPUT_SCREEN_YES_NUMBER, &param);
        GFL_StringBufFree(param.strs[0]);
        GFL_StringBufFree(param.strs[1]);
        GFL_MessageDataFree(messageData);
        nickname->inputStep = INPUT_ASK;
        break;
    }
    case INPUT_ASK: {
        s32 button = BattleViewInput_CheckInput(nickname->input, &sPokedexNicknameButtonSet, sPokedexNicknameKeyStops);

        if (button != -1) {
            BattleViewInput_SetScreen(nickname->input, BATTLE_VIEW_INPUT_SCREEN_STANDBY, NULL);
            nickname->inputStep = INPUT_ANSWERED;
            if (button == 0) {
                nickname->answer = POKEDEX_NICKNAME_YES;
            } else {
                nickname->answer = POKEDEX_NICKNAME_NUMBER;
            }
            GCTX_HIDSetUsingTouch(nickname->keyCursorFlag == FALSE);
        }
        break;
    }
    case INPUT_ANSWERED:
        break;
    }
    BattleViewInput_Update(nickname->input);
}
