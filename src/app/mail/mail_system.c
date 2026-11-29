// The ROM names this file mailsys.c.
#include "types.h"
#include "app/easy_chat/easy_chat_input.h"
#include "app/mail/mail_system.h"
#include "app/mail/mail_tool.h"
#include "app/mail/mail_view.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nitro/os.h"
#include "system/easy_chat/easy_chat_draw.h"
#include "system/easy_chat/easy_chat_input_param.h"
#include "system/game/game_record.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_palette_anim.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_wipe.h"
#include "text/system/mail_view.h"

// Key-cursor button positions; the touch buttons use the opposite order.
enum {
    MAIL_SYSTEM_KEY_CONFIRM = 4,
    MAIL_SYSTEM_KEY_CANCEL = 5,
};

// Touch button positions from sMailSystemTouchRects, distinct from key-cursor positions.
enum {
    MAIL_SYSTEM_TOUCH_CANCEL = 4,
    MAIL_SYSTEM_TOUCH_CONFIRM = 5,
};

// The mail screen's procs (overlay 215's mailsys.c): one runs the screen of the mail, and the sentence input when the
// player picks a sentence to write; the other is the screen itself, whose phases are the keys and touch input

// The record of mails written
#define RECORD_MAILS_WRITTEN 0x1d

// The phases of the screen, which the table runs
enum {
    MAIL_PHASE_NOTICE = 2,
    MAIL_PHASE_CANCEL = 3,
};

// The steps of MailSystem_Update
enum {
    MAIL_SEQUENCE_INIT,
    MAIL_SEQUENCE_LOAD,
    MAIL_SEQUENCE_FADE_IN,
    MAIL_SEQUENCE_PHASE,
    MAIL_SEQUENCE_FADE_OUT,
    MAIL_SEQUENCE_UNLOAD,
};

// The work of the screen's proc
typedef struct {
    u32 heapId;
    u32 padding4;
    EasyChatInputParam *easyChatInputParam;
    u32 paddingC;
    MailEdit *edit;
    EasyChatData sentence;
    GameProcManager *procManager;
} MailProcWork;

typedef BOOL (*MailSystemPhaseFunction)(MailSystemWork *work);

static void MailSystem_StartEasyChatInput(MailProcWork *work, MailParam *param);
static MailEdit *MailSystem_CreateEdit(MailData *mail, u32 heapId);
static void MailSystem_FreeEdit(MailEdit *edit);
static void MailSystem_ApplyEdit(MailData *mail, MailEdit *edit);
static void MailSystem_InitPresets(MailSystemWork *work, MailEdit *edit);
static BOOL MailSystem_EditInit(GameProc *proc, u32 *state, void *param, void *unused);
static BOOL MailSystem_EditMain(GameProc *proc, u32 *state, void *param, void *work);
static BOOL MailSystem_EditExit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL MailSystem_Update(MailSystemWork *work);
static BOOL MailSystem_IsIncomplete(MailSystemWork *work);
static void MailSystem_ResetBlink(MailSystemWork *work);
static BOOL MailSystem_CheckInputModeSwitch(MailSystemWork *work);
static BOOL MailSystem_PhaseView(MailSystemWork *work);
static BOOL MailSystem_PhaseKeys(MailSystemWork *work);
static BOOL MailSystem_PhaseTouch(MailSystemWork *work);
static BOOL MailSystem_PhaseWrite(MailSystemWork *work);
static void MailSystem_ShowMessage(MailSystemWork *work, u32 messageId);
static BOOL MailSystem_PhaseNotice(MailSystemWork *work);
static void MailSystem_OpenConfirmMenu(MailSystemWork *work);
static s32 MailSystem_GetMenuResult(MailSystemWork *work);
static BOOL MailSystem_PhaseCancel(MailSystemWork *work);
static void MailSystem_DisableAllBGs(void);
static void MailSystem_VBlank(TCB *tcb, void *data);

const GameProcFunctions MAIL_SYSTEM_PROC_FUNCTIONS = {
    MailSystem_ProcInit,
    MailSystem_ProcMain,
    MailSystem_ProcExit,
};

static const GameProcFunctions sMailSystemEditProc = {
    MailSystem_EditInit,
    MailSystem_EditMain,
    MailSystem_EditExit,
};

static const GameProcFunctions sMailSystemEasyChatInputProc = {
    EasyChatInput_Init,
    EasyChatInput_Main,
    EasyChatInput_Exit,
};

// The VRAM banks of the screen, which mailview.c sets
// clang-format off
const BGSystemVRAMConfig MailSystem_VRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,  GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_64_E,  GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_16_I,  GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_32K, GX_OBJVRAMMODE_CHAR_1D_32K,
};

// clang-format on

static const MailSystemPhaseFunction sMailSystemPhaseFuncs[] = {
    MailSystem_PhaseView,
    MailSystem_PhaseWrite,
    MailSystem_PhaseNotice,
    MailSystem_PhaseCancel,
};

#define MAIL_SENTENCE_NONE 0xff

// The sentence, of sentence type 5, that a design gives each of its three sentences to start from, or
// MAIL_SENTENCE_NONE
static const u8 sMailSystemPresetSentences[MAIL_DESIGN_COUNT][MAIL_WORD_COUNT] = {
    { 0, 1, 2 },
    { 3, 4, 5 },
    { 6, 7, 8 },
    { 9, 10, 20 },
    { 11, 12, 13 },
    { 14, 15, 16 },
    { 17, 18, 19 },
    { MAIL_SENTENCE_NONE, MAIL_SENTENCE_NONE, MAIL_SENTENCE_NONE },
    { MAIL_SENTENCE_NONE, MAIL_SENTENCE_NONE, MAIL_SENTENCE_NONE },
    { MAIL_SENTENCE_NONE, MAIL_SENTENCE_NONE, MAIL_SENTENCE_NONE },
    { MAIL_SENTENCE_NONE, MAIL_SENTENCE_NONE, MAIL_SENTENCE_NONE },
    { MAIL_SENTENCE_NONE, MAIL_SENTENCE_NONE, MAIL_SENTENCE_NONE },
};

// The three sentences, the word, then Cancel and Confirm in the touch layout.
// clang-format off
static const TouchRect sMailSystemTouchRects[] = {
    { 0x18, 0x38, 0x18, 0xe8 }, { 0x40, 0x60, 0x18, 0xe8 }, { 0x68, 0x88, 0x18, 0xe8 },
    { 0x98, 0xa8, 0x40, 0x98 }, { 0xa8, 0xc0, 0xa8, 0xf8 }, { 0x90, 0xa8, 0xa8, 0xf8 },
    { TOUCH_RECT_END, 0, 0, 0 },
};

// clang-format on

BOOL MailSystem_ProcInit(GameProc *proc, u32 *state, void *param, void *unused) {
    MailParam *mailParam = param;
    MailProcWork *work;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_MAIL, 0x1000);
    work = GFL_ProcInitSubsystem(proc, sizeof(MailProcWork), HEAPID_MAIL);
    MIi_CpuClearFast(0, work, sizeof(MailProcWork));
    work->heapId = HEAPID_MAIL;
    work->edit = MailSystem_CreateEdit(mailParam->mail, HEAPID_MAIL);
    if (mailParam->mode == MAIL_PARAM_MODE_WRITE) {
        work->edit->design = mailParam->design;
    }
    if (work->edit->design >= MAIL_DESIGN_COUNT) {
        work->edit->design = 0;
    }
    work->edit->mode = mailParam->mode;
    work->procManager = CreateGameProcManager(HEAPID_MAIL);
    return TRUE;
}

enum {
    STEP_START_EDIT,
    STEP_WAIT_EDIT,
    STEP_FINISH_EDIT,
    STEP_START_EASY_CHAT_INPUT,
    STEP_WAIT_EASY_CHAT_INPUT,
};

BOOL MailSystem_ProcMain(GameProc *proc, u32 *state, void *param, void *workPtr) {
    MailParam *mailParam = param;
    MailProcWork *work = workPtr;
    BOOL running = GFL_ProcManagerUpdate(work->procManager);

    switch (*state) {
    case STEP_START_EDIT:
        work->edit->mode = mailParam->mode;
        QueueGameProc(work->procManager, OVERLAY_NONE, &sMailSystemEditProc, work->edit);
        *state = STEP_WAIT_EDIT;
        break;
    case STEP_WAIT_EDIT:
        if (running == TRUE) {
            break;
        }
        switch (work->edit->mode) {
        case MAIL_EDIT_CANCEL:
            *state = STEP_FINISH_EDIT;
            break;
        case MAIL_EDIT_DONE:
            *state = STEP_FINISH_EDIT;
            break;
        default:
            *state = STEP_START_EASY_CHAT_INPUT;
            break;
        }
        break;
    case STEP_FINISH_EDIT:
        if (mailParam->mode == MAIL_PARAM_MODE_WRITE) {
            if (work->edit->mode == MAIL_EDIT_DONE) {
                MailSystem_ApplyEdit(mailParam->mail, work->edit);
                RecordAddOne(getTrainerCardInfoBlkAddress(mailParam->save), RECORD_MAILS_WRITTEN);
                mailParam->written = TRUE;
            } else {
                mailParam->written = FALSE;
            }
        }
        return TRUE;
    case STEP_START_EASY_CHAT_INPUT:
        GFL_OvlLoad(OVERLAY_ID(185));
        MailSystem_StartEasyChatInput(work, mailParam);
        QueueGameProc(work->procManager, OVERLAY_NONE, &sMailSystemEasyChatInputProc, work->easyChatInputParam);
        *state = STEP_WAIT_EASY_CHAT_INPUT;
        break;
    case STEP_WAIT_EASY_CHAT_INPUT:
        if (running == TRUE) {
            break;
        }
        if (!EasyChatInputParam_IsCanceled(work->easyChatInputParam)) {
            if (work->edit->selected < MAIL_WORD_COUNT) {
                EasyChatInputParam_GetSentence(work->easyChatInputParam, &work->edit->words[work->edit->selected]);
            } else {
                work->edit->word = EasyChatInputParam_GetWord(work->easyChatInputParam);
            }
        }
        EasyChatInputParam_Free(work->easyChatInputParam);
        GFL_OvlUnload(OVERLAY_ID(185));
        *state = STEP_START_EDIT;
        break;
    }
    return FALSE;
}

BOOL MailSystem_ProcExit(GameProc *proc, u32 *state, void *param, void *workPtr) {
    MailProcWork *work = workPtr;
    HeapID heapId;

    FreeGameProcManager(work->procManager);
    MailSystem_FreeEdit(work->edit);
    heapId = work->heapId;
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapStatusValidate(heapId);
    GFL_HeapDelete(heapId);
    return TRUE;
}

static void MailSystem_StartEasyChatInput(MailProcWork *work, MailParam *param) {
    if (work->edit->selected == MAIL_WORD_COUNT) {
        EasyChatData_Clear(&work->sentence);
        work->sentence.type = EASY_CHAT_SENTENCE_TYPE_WORD_FORMAT;
        work->sentence.id = 0;
        work->sentence.words[0] = work->edit->word;
        work->easyChatInputParam =
            EasyChatInputParam_Create(EASY_CHAT_INPUT_MODE_WORD, 0, NULL, TRUE, param->save, work->heapId);
        EasyChatInputParam_SetWord(work->easyChatInputParam, work->edit->word);
    } else if (work->edit->hasPreset[work->edit->selected] == TRUE) {
        EasyChatData_Copy(&work->sentence, &work->edit->words[work->edit->selected]);
        work->easyChatInputParam = EasyChatInputParam_Create(EASY_CHAT_INPUT_MODE_SENTENCE, 0, &work->sentence, TRUE,
                                                             param->save, work->heapId);
    } else {
        work->easyChatInputParam =
            EasyChatInputParam_Create(EASY_CHAT_INPUT_MODE_SENTENCE, 0, NULL, TRUE, param->save, work->heapId);
        if (EasyChatData_IsNotEmpty(&work->edit->words[work->edit->selected])) {
            EasyChatData_Copy(&work->sentence, &work->edit->words[work->edit->selected]);
        } else {
            EasyChatData_Init(&work->sentence, 0);
        }
        EasyChatInputParam_SetSentence(work->easyChatInputParam, &work->sentence);
    }
}

static MailEdit *MailSystem_CreateEdit(MailData *mail, u32 heapId) {
    MailEdit *edit = GFL_HeapAllocate(heapId, sizeof(MailEdit), FALSE, "mailsys.c", 0x147);
    u16 i;

    MIi_CpuClearFast(0, edit, sizeof(MailEdit));
    edit->mode = 0;
    edit->trainerId = MailData_GetTrainerID(mail);
    edit->name = GFL_StringBufCreate(16, heapId);
    GFL_StringBufLoadString(edit->name, MailData_GetTrainerName(mail));
    edit->design = MailData_GetDesign(mail);
    edit->region = MailData_GetRegion(mail);
    edit->gameVersion = MailData_GetGameVersion(mail);
    edit->word = MailData_GetStampWord(mail);
    for (i = 0; i < MAIL_WORD_COUNT; i++) {
        EasyChatData_Copy(&edit->words[i], MailData_GetMessage(mail, i));
    }
    return edit;
}

static void MailSystem_FreeEdit(MailEdit *edit) {
    if (edit->name != NULL) {
        GFL_StringBufFree(edit->name);
    }
    GFL_HeapFree(edit);
}

static void MailSystem_ApplyEdit(MailData *mail, MailEdit *edit) {
    u16 i;

    for (i = 0; i < MAIL_WORD_COUNT; i++) {
        MailData_SetMessage(mail, &edit->words[i], i);
    }
    MailData_SetStampWord(mail, edit->word);
    MailData_SetDesign(mail, edit->design);
}

static void MailSystem_InitPresets(MailSystemWork *work, MailEdit *edit) {
    int i;

    for (i = 0; i < MAIL_WORD_COUNT; i++) {
        if (!EasyChatData_IsNotEmpty(&edit->words[i]) &&
            sMailSystemPresetSentences[edit->design][i] != MAIL_SENTENCE_NONE) {
            EasyChatData_InitWithSentence(&edit->words[i], EASY_CHAT_SENTENCE_TYPE_MAIL_TEMPLATES,
                                          sMailSystemPresetSentences[edit->design][i]);
        }
        if (sMailSystemPresetSentences[edit->design][i] == MAIL_SENTENCE_NONE) {
            edit->hasPreset[i] = FALSE;
        } else {
            edit->hasPreset[i] = TRUE;
        }
    }
}

static BOOL MailSystem_EditInit(GameProc *proc, u32 *state, void *param, void *unused) {
    MailEdit *edit = param;
    MailSystemWork *work;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_MAIL_SCREEN, 0x20000);
    work = GFL_ProcInitSubsystem(proc, sizeof(MailSystemWork), HEAPID_MAIL_SCREEN);
    MIi_CpuClearFast(0, work, sizeof(MailSystemWork));
    work->heapId = HEAPID_MAIL_SCREEN;
    work->edit = edit;
    work->phase = edit->mode;
    work->initialPhase = work->phase;
    work->cursor = edit->selected;
    work->savedCursor = edit->cursor;
    work->blinkCurrent = work->blinkTarget = work->cursor;
    edit->mode = MAIL_EDIT_CANCEL;
    work->textSpeed = TextSpeed_GetCurrentWait();
    MailSystem_InitPresets(work, work->edit);
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, work->heapId);
    work->tcbEx = GFL_TCBExManagerCreate(work->heapId, work->heapId, 32, 32);
    work->keyMode = TRUE;
    GFL_BGSystemCreate(work->heapId);
    return TRUE;
}

static BOOL MailSystem_EditMain(GameProc *proc, u32 *state, void *param, void *work) {
    if (MailSystem_Update(work)) {
        return TRUE;
    }
    return FALSE;
}

static BOOL MailSystem_EditExit(GameProc *proc, u32 *state, void *param, void *workPtr) {
    MailSystemWork *work = workPtr;
    u32 heapId;

    GFL_BGSystemFree();
    GFL_TCBExManagerFree(work->tcbEx);
    GFL_FontFree(work->font);
    heapId = work->heapId;
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapStatusValidate(heapId);
    GFL_HeapDelete(heapId);
    return TRUE;
}

static BOOL MailSystem_Update(MailSystemWork *work) {
    BOOL done = FALSE;

    switch (work->seq) {
    case MAIL_SEQUENCE_INIT:
        MailSystem_DisableAllBGs();
        Wipe_SetScreenCovered(0, 0);
        Wipe_SetScreenCovered(1, 0);
        Wipe_HideWindows(0);
        Wipe_HideWindows(1);
        work->seq++;
        break;
    case MAIL_SEQUENCE_LOAD:
        if (MailView_Load(work)) {
            work->vblankTask = GFL_VBlankTCBAdd(MailSystem_VBlank, work, 16);
            GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
            killBrightnessEitherEngine(0);
            G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_PLANEMASK_BG2, GX_PLANEMASK_BG3, 28, 4);
            PaletteFade_StartFade(work->paletteFade, 5, 0xffff, -1, 16, 0, 0, GFL_VBlankGetTCBManager());
            work->seq++;
        }
        break;
    case MAIL_SEQUENCE_FADE_IN:
        if (PaletteFade_GetActiveMask(work->paletteFade) == 0) {
            work->seq++;
        }
        EasyChatDraw_Main(work->easyChatDraw);
        break;
    case MAIL_SEQUENCE_PHASE:
        if (sMailSystemPhaseFuncs[work->phase](work) == TRUE) {
            work->seq++;
            PaletteFade_StartFade(work->paletteFade, 5, 0xffff, -1, 0, 16, 0, GFL_VBlankGetTCBManager());
        }
        EasyChatDraw_Main(work->easyChatDraw);
        if (work->confirmButton != NULL) {
            AppTaskMenuWindow_Update(work->confirmButton);
            AppTaskMenuWindow_Update(work->cancelButton);
        }
        break;
    case MAIL_SEQUENCE_FADE_OUT:
        if (PaletteFade_GetActiveMask(work->paletteFade) == 0) {
            Wipe_SetScreenCovered(0, 0);
            Wipe_SetScreenCovered(1, 0);
            GFL_TCBRemove(work->vblankTask);
            MailSystem_DisableAllBGs();
            work->seq++;
        }
        EasyChatDraw_Main(work->easyChatDraw);
        break;
    case MAIL_SEQUENCE_UNLOAD:
        if (MailView_Unload(work)) {
            done = TRUE;
        }
        break;
    }
    if (work->cellUnit != NULL) {
        CellActorSystem_Draw();
    }
    if (work->tcbManager != NULL) {
        GFL_TCBManagerUpdate(work->tcbManager);
    }
    if (work->tcbEx != NULL) {
        GFL_TCBExManagerUpdate(work->tcbEx);
    }
    if (work->printQueue != NULL) {
        PrintQueue_Main(work->printQueue);
    }
    if (work->easyChatQueue != NULL) {
        PrintQueue_Main(work->easyChatQueue);
    }
    return done;
}

// Whether the mail can't be kept yet: the sentences that a design presets need all their words, and the others need
// one of them
static BOOL MailSystem_IsIncomplete(MailSystemWork *work) {
    int required = 1;
    int presetCount = 0;
    int freeFilled = 0;
    int presetComplete = 0;
    int i;

    for (i = 0; i < MAIL_WORD_COUNT; i++) {
        if (sMailSystemPresetSentences[work->edit->design][i] != MAIL_SENTENCE_NONE) {
            presetCount++;
        }
    }
    if (presetCount == MAIL_WORD_COUNT) {
        required = 0;
    }
    for (i = 0; i < MAIL_WORD_COUNT; i++) {
        if (sMailSystemPresetSentences[work->edit->design][i] != MAIL_SENTENCE_NONE) {
            if (EasyChatData_IsComplete(&work->edit->words[i], HEAPID_MAIL_SCREEN)) {
                presetComplete++;
            }
        } else if (EasyChatData_IsNotEmpty(&work->edit->words[i])) {
            freeFilled++;
        }
    }
    if (freeFilled < required || presetComplete < presetCount) {
        return TRUE;
    }
    return FALSE;
}

static void MailSystem_ResetBlink(MailSystemWork *work) {
    PaletteFade_BlendBuffer(work->paletteFade, 0, work->blinkCurrent + 0x21, 1, 0, 0x7fff);
    work->blinkFalling = 0;
    work->blinkLevel = 0;
}

BOOL MailSystem_OnTouchMode(MailSystemWork *work) {
    MailSystem_ResetBlink(work);
    return FALSE;
}

BOOL MailSystem_OnKeyMode(MailSystemWork *work) {
    return FALSE;
}

// Switches between the keys and the touch screen when the other one is used, and returns whether the keys took over
static BOOL MailSystem_CheckInputModeSwitch(MailSystemWork *work) {
    if (work->keyMode == FALSE) {
        if (GFL_HIDIsTouchHeld()) {
            return FALSE;
        }
        if (GCTX_HIDGetHeldKeys() != 0) {
            if (work->onKeyMode != NULL) {
                work->onKeyMode(work);
            }
            work->keyMode = TRUE;
            return TRUE;
        }
    } else {
        if (GCTX_HIDGetHeldKeys() != 0) {
            return FALSE;
        }
        if (GFL_HIDIsTouchHeld()) {
            if (work->onTouchMode != NULL) {
                work->onTouchMode(work);
            }
            work->keyMode = FALSE;
            return FALSE;
        }
    }
    return FALSE;
}

static BOOL MailSystem_PhaseView(MailSystemWork *work) {
    if (GCTX_HIDGetPressedKeys() != 0) {
        work->keyMode = TRUE;
    } else if (GFL_HIDIsTouchPressed()) {
        work->keyMode = FALSE;
    } else {
        return FALSE;
    }
    GFL_SoundSEPlay(SEQ_SE_DECIDE3);
    return TRUE;
}

static BOOL MailSystem_PhaseKeys(MailSystemWork *work) {
    BOOL moved;

    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
        if (work->cursor == MAIL_SYSTEM_KEY_CONFIRM) {
            if (MailSystem_IsIncomplete(work)) {
                GFL_SoundSEPlay(SEQ_SE_CANCEL1);
                work->phase = MAIL_PHASE_NOTICE;
                return FALSE;
            }
            work->edit->mode = MAIL_EDIT_DONE;
            GFL_SoundSEPlay(SEQ_SE_DECIDE3);
            work->edit->selected = 0;
            work->edit->cursor = 0;
            AppTaskMenuWindow_SetFlashing(work->confirmButton, TRUE);
            return TRUE;
        } else if (work->cursor == MAIL_SYSTEM_KEY_CANCEL) {
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            work->phase = MAIL_PHASE_CANCEL;
            return FALSE;
        } else {
            work->edit->selected = work->cursor;
            work->edit->mode = work->edit->selected;
            work->edit->cursor = work->savedCursor;
            GFL_SoundSEPlay(SEQ_SE_DECIDE2);
            return TRUE;
        }
    } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        work->cursor = MAIL_SYSTEM_KEY_CANCEL;
        work->blinkTarget = work->cursor;
        work->phase = MAIL_PHASE_CANCEL;
        return FALSE;
    } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_START) {
        work->cursor = MAIL_SYSTEM_KEY_CONFIRM;
        work->savedCursor = 0;
        moved = TRUE;
    } else if (GCTX_HIDGetPressedKeys() & PAD_KEY_DOWN) {
        work->cursor = (work->cursor + 1) % 6;
        moved = TRUE;
    } else if (GCTX_HIDGetPressedKeys() & PAD_KEY_UP) {
        work->cursor = (work->cursor + 5) % 6;
        moved = TRUE;
    } else {
        return FALSE;
    }
    if (!moved) {
        return FALSE;
    }
    GFL_SoundSEPlay(SEQ_SE_DECIDE1);
    if (work->cursor < MAIL_SYSTEM_KEY_CONFIRM) {
        AppTaskMenuWindow_SetActive(work->confirmButton, FALSE);
        AppTaskMenuWindow_SetActive(work->cancelButton, FALSE);
    } else if (work->cursor == MAIL_SYSTEM_KEY_CONFIRM) {
        AppTaskMenuWindow_SetActive(work->confirmButton, TRUE);
        AppTaskMenuWindow_SetActive(work->cancelButton, FALSE);
    } else if (work->cursor == MAIL_SYSTEM_KEY_CANCEL) {
        AppTaskMenuWindow_SetActive(work->confirmButton, FALSE);
        AppTaskMenuWindow_SetActive(work->cancelButton, TRUE);
    }
    work->blinkTarget = work->cursor;
    return FALSE;
}

static BOOL MailSystem_PhaseTouch(MailSystemWork *work) {
    s32 touched = GFL_HIDGetTouchPressedRect(sMailSystemTouchRects);

    if (touched == TOUCH_RECT_NONE) {
        return FALSE;
    }
    if (touched == MAIL_SYSTEM_TOUCH_CANCEL) {
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        work->phase = MAIL_PHASE_CANCEL;
        return FALSE;
    } else if (touched < MAIL_SYSTEM_TOUCH_CANCEL) {
        work->edit->selected = touched;
        work->edit->mode = work->edit->selected;
        work->edit->cursor = work->savedCursor;
        GFL_SoundSEPlay(SEQ_SE_DECIDE2);
        return TRUE;
    }
    if (MailSystem_IsIncomplete(work)) {
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        work->phase = MAIL_PHASE_NOTICE;
        return FALSE;
    }
    work->edit->mode = MAIL_EDIT_DONE;
    GFL_SoundSEPlay(SEQ_SE_DECIDE3);
    work->edit->selected = 0;
    work->edit->cursor = 0;
    AppTaskMenuWindow_SetFlashing(work->confirmButton, TRUE);
    AppTaskMenuWindow_SetActive(work->cancelButton, FALSE);
    return TRUE;
}

static BOOL MailSystem_PhaseWrite(MailSystemWork *work) {
    if (MailSystem_CheckInputModeSwitch(work)) {
        return FALSE;
    }
    if (work->keyMode == TRUE) {
        return MailSystem_PhaseKeys(work);
    }
    return MailSystem_PhaseTouch(work);
}

static void MailSystem_ShowMessage(MailSystemWork *work, u32 messageId) {
    BmpWindow_DrawFrame(work->windows[MAIL_SYSTEM_WINDOW_MESSAGE], WINDOW_FRAME_TRANSFER_NONE, 0xd, 4);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[MAIL_SYSTEM_WINDOW_MESSAGE]), 0xff);
    GFL_MessageDataLoadStringBuffer(work->messageData, messageId, work->messageBuf);
    work->printStream = PrintStream_Create(work->windows[MAIL_SYSTEM_WINDOW_MESSAGE], 0, 0, work->messageBuf,
                                           work->font, work->textSpeed, work->tcbEx, 4, work->heapId, 15);
    BmpWindow_TransferNow(work->windows[MAIL_SYSTEM_WINDOW_MESSAGE]);
}

enum {
    STEP_FLASH_CONFIRM,
    STEP_WAIT_FLASH_CONFIRM,
    STEP_WAIT_NOTICE_KEY,
    STEP_RESET_NOTICE,
};

// Tells that the mail is not finished, once its button has flashed
static BOOL MailSystem_PhaseNotice(MailSystemWork *work) {
    switch (work->subSequence) {
    case STEP_FLASH_CONFIRM:
        AppTaskMenuWindow_SetFlashing(work->confirmButton, TRUE);
        AppTaskMenuWindow_SetActive(work->cancelButton, FALSE);
        work->subSequence = STEP_WAIT_FLASH_CONFIRM;
        break;
    case STEP_WAIT_FLASH_CONFIRM:
        if (AppTaskMenuWindow_IsFlashFinished(work->confirmButton)) {
            AppTaskMenuWindow_ResetFlash(work->confirmButton);
            AppTaskMenuWindow_SetActive(work->confirmButton, TRUE);
            MailSystem_ShowMessage(work, MailView_Text_PleaseEnterPhraseWord);
            work->subSequence = STEP_WAIT_NOTICE_KEY;
        }
        break;
    case STEP_WAIT_NOTICE_KEY:
        if (PrintStream_GetState(work->printStream) == PRINT_STREAM_DONE) {
            if ((GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) || GFL_HIDIsTouchPressed()) {
                PrintStream_Delete(work->printStream);
                work->subSequence = STEP_RESET_NOTICE;
            }
        }
        break;
    case STEP_RESET_NOTICE:
        BmpWindow_ClearFrame(work->windows[MAIL_SYSTEM_WINDOW_MESSAGE], WINDOW_FRAME_TRANSFER_NONE);
        BmpWindow_ClearScreenNow(work->windows[MAIL_SYSTEM_WINDOW_MESSAGE]);
        MailSystem_ResetBlink(work);
        work->subSequence = STEP_FLASH_CONFIRM;
        work->phase = work->initialPhase;
        break;
    }
    return FALSE;
}

static void MailSystem_OpenConfirmMenu(MailSystemWork *work) {
    AppTaskMenuInit init;

    work->menuItems[MAIL_ANSWER_YES].str = GFL_MessageDataLoadStringBufferNew(work->messageData, MailView_Text_Yes);
    work->menuItems[MAIL_ANSWER_YES].color = PRINT_COLOR(14, 15, 3);
    work->menuItems[MAIL_ANSWER_YES].type = 0;
    work->menuItems[MAIL_ANSWER_NUMBER].str = GFL_MessageDataLoadStringBufferNew(work->messageData, MailView_Text_No);
    work->menuItems[MAIL_ANSWER_NUMBER].color = PRINT_COLOR(14, 15, 3);
    work->menuItems[MAIL_ANSWER_NUMBER].type = 0;
    init.heapId = work->heapId;
    init.itemCount = 2;
    init.items = work->menuItems;
    init.positionType = APP_TASKMENU_POSITION_TOP_LEFT;
    init.x = 23;
    init.y = 6;
    init.width = 8;
    init.height = 3;
    work->menu = AppTaskMenu_Create(&init, work->menuResource);
    PaletteFade_BlendBuffer(work->paletteFade, 0, 0, 0x30, 10, 0);
    AppTaskMenuWindow_ClearScreen(work->confirmButton);
    AppTaskMenuWindow_ClearScreen(work->cancelButton);
}

// The item picked in the confirm menu once it has flashed, or -1
static s32 MailSystem_GetMenuResult(MailSystemWork *work) {
    s32 result = -1;

    if (AppTaskMenu_IsFlashFinished(work->menu)) {
        result = AppTaskMenu_GetCursorPosition(work->menu);
        AppTaskMenu_Free(work->menu);
        GFL_StringBufFree(work->menuItems[MAIL_ANSWER_YES].str);
        GFL_StringBufFree(work->menuItems[MAIL_ANSWER_NUMBER].str);
    }
    return result;
}

enum {
    STEP_FLASH_CANCEL,
    STEP_WAIT_FLASH_CANCEL,
    STEP_WAIT_CANCEL_PRINT,
    STEP_WAIT_CANCEL_MENU,
};

// Asks whether to stop writing the mail
static BOOL MailSystem_PhaseCancel(MailSystemWork *work) {
    s32 result;

    switch (work->subSequence) {
    case STEP_FLASH_CANCEL:
        AppTaskMenuWindow_SetActive(work->confirmButton, FALSE);
        AppTaskMenuWindow_SetFlashing(work->cancelButton, TRUE);
        break;
    case STEP_WAIT_FLASH_CANCEL:
        if (AppTaskMenuWindow_IsFlashFinished(work->cancelButton)) {
            AppTaskMenuWindow_ResetFlash(work->cancelButton);
            AppTaskMenuWindow_SetActive(work->cancelButton, TRUE);
            work->confirming = TRUE;
            MailSystem_ShowMessage(work, MailView_Text_StopGivingPokemonMail);
            MailSystem_ResetBlink(work);
            work->blinkCurrent = work->blinkTarget;
            break;
        }
        return FALSE;
    case STEP_WAIT_CANCEL_PRINT:
        if (PrintStream_GetState(work->printStream) == PRINT_STREAM_DONE) {
            PrintStream_Delete(work->printStream);
            MailSystem_OpenConfirmMenu(work);
            work->subSequence = STEP_WAIT_CANCEL_MENU;
        }
        return FALSE;
    case STEP_WAIT_CANCEL_MENU:
        AppTaskMenu_Update(work->menu);
        result = MailSystem_GetMenuResult(work);
        if (result < 0) {
            return FALSE;
        }
        BmpWindow_ClearFrame(work->windows[MAIL_SYSTEM_WINDOW_MESSAGE], WINDOW_FRAME_TRANSFER_NONE);
        BmpWindow_ClearScreenNow(work->windows[MAIL_SYSTEM_WINDOW_MESSAGE]);
        work->subSequence = STEP_FLASH_CANCEL;
        if (result == MAIL_ANSWER_YES) {
            work->edit->mode = MAIL_EDIT_CANCEL;
            work->phase = work->initialPhase;
            return TRUE;
        }
        work->phase = work->initialPhase;
        work->confirming = FALSE;
        PaletteFade_BlendBuffer(work->paletteFade, 0, 0, 0x30, 0, 0);
        AppTaskMenuWindow_FlushMap(work->confirmButton);
        AppTaskMenuWindow_FlushMap(work->cancelButton);
        return FALSE;
    }
    work->subSequence++;
    return FALSE;
}

static void MailSystem_DisableAllBGs(void) {
    GFL_BGSystemDisableAllA();
    GFL_BGSystemDisableAllB();
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG0, FALSE);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG1, FALSE);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG2, FALSE);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG3, FALSE);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, FALSE);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG0, FALSE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG0, FALSE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG1, FALSE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG2, FALSE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG3, FALSE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, FALSE);
}

static void MailSystem_VBlank(TCB *tcb, void *data) {
    MailSystemWork *work = data;

    if (work->paletteFade != NULL) {
        PaletteFade_Transfer(work->paletteFade);
    }
    CellActorSystem_VBlank();
    GFL_BGSystemUpdate();
    OS_SetIrqCheckFlag(OS_IE_V_BLANK);
}

void MailSystem_UpdateBlink(TCB *tcb, void *data) {
    MailSystemWork *work = data;

    if (work->confirming == 0 && work->keyMode != 0) {
        if (work->blinkCurrent != work->blinkTarget) {
            MailSystem_ResetBlink(work);
            work->blinkCurrent = work->blinkTarget;
        }
        PaletteFade_BlendBuffer(work->paletteFade, 0, work->blinkTarget + 0x21, 1, work->blinkLevel >> 1, 0x7fff);
        if (work->blinkFalling) {
            if (work->blinkLevel-- == 1) {
                work->blinkFalling ^= 1;
            }
        } else {
            if (work->blinkLevel++ == 24) {
                work->blinkFalling ^= 1;
            }
        }
    }
}
