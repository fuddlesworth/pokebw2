#ifndef POKEBW2_APP_MAIL_MAIL_SYSTEM_H
#define POKEBW2_APP_MAIL_MAIL_SYSTEM_H

#include "types.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_string_buffer.h"
#include "struct_decls.h"
#include "system/easy_chat/easy_chat_data.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_print_system.h"

// Yes/No menu item positions.
enum {
    MAIL_ANSWER_YES = 0,
    MAIL_ANSWER_COUNT = 1,
};

// Mail editor windows. The three sentence windows start at FIRST_SENTENCE.
// 2 and 3 are MAIL_SYSTEM_WINDOW_FIRST_SENTENCE + 1 and 2
enum {
    MAIL_SYSTEM_WINDOW_FIRST_SENTENCE = 1,
    MAIL_SYSTEM_WINDOW_STAMP = 4,
    MAIL_SYSTEM_WINDOW_AUTHOR = 5,
    MAIL_SYSTEM_WINDOW_MESSAGE = 6,
};

// Shared design-file offsets in ARCID_MAILBOX.
#define MAIL_FILE_CHAR_BASE 12
#define MAIL_FILE_SCREEN_BASE 24

// The mail screen (overlay 215's mailsys.c and mailview.c): shows a mail, or has the player write one. The names are
// ours, guessed

// Heaps of overlay 215 (not from swan): the screen's proc, and the mail screen itself
#define HEAPID_MAIL 0x63
#define HEAPID_MAIL_SCREEN 0x64

#define MAIL_WORD_COUNT 3

typedef struct MailSystemWork MailSystemWork;

// What a mail screen shows, and what it returns: the mail as a copy that the player edits
typedef struct MailEdit {
    // The MAIL_PARAM_MODE_* on entry. Then what the screen chose: a sentence from 0 to 2 or the word 3 to input,
    // MAIL_EDIT_DONE to keep the mail, or MAIL_EDIT_CANCEL
    u16 mode;
    // The sentence or word that the input screen edits, and the cursor to come back to
    u8 selected;
    u8 cursor;
    u32 trainerId;
    // The mail's author's gender, a MailData field this copy of the mail does not read back
    u8 trainerGender;
    u8 region;
    u8 gameVersion;
    u8 design;
    StringBuf *name;
    u8 padding10[6];
    EasyChatData words[MAIL_WORD_COUNT];
    // Whether the design gives the sentence a preset one to start from
    u8 hasPreset[MAIL_WORD_COUNT];
    u8 padding31;
    // The mail's easy word
    u16 word;
} MailEdit;

#define MAIL_EDIT_DONE 4
#define MAIL_EDIT_CANCEL 0xffff

// A touch or key mode change, called with the mail screen's work
typedef BOOL (*MailSystemModeFunction)(MailSystemWork *work);

typedef struct {
    BmpWindow *win;
    // Whether its text is drawn
    u8 drawn;
} MailSystemBmpWindow;

// The work of the mail screen's proc (mailsys.c's MailSystem_EditInit), whose screens mailview.c sets up
struct MailSystemWork {
    u32 heapId;
    // The step of MailSystem_Update
    u32 seq;
    // The step of the phase or of the loading
    u16 subSequence;
    // Whether the keys drive the cursor rather than the touch screen
    u8 keyMode;
    // MAIL_PHASE_*
    u8 phase;
    u8 initialPhase;
    u32 confirming;
    u8 padding14;
    s8 textSpeed;
    u8 cursor;
    u8 savedCursor;
    // The cursor's pulse, and whether it fades back
    u8 blinkLevel;
    u8 blinkFalling;
    u8 blinkTarget;
    u8 blinkCurrent;
    MailEdit *edit;
    MessageData *messageData;
    Font *font;
    u32 unk28[3];
    StringBuf *messageBuf;
    PaletteFade *paletteFade;
    MailSystemModeFunction onKeyMode;
    MailSystemModeFunction onTouchMode;
    BmpWindow *windows[7];
    MailSystemBmpWindow entries[6];
    u8 padding90[8];
    PrintQueue *printQueue;
    PrintStream *printStream;
    CellActorUnit *cellUnit;
    u8 paddinga4[0x50];
    void *tcbBuffer;
    TCBManager *tcbManager;
    TCB *blinkTask;
    TCBExManager *tcbEx;
    TCB *vblankTask;
    AppTaskMenuResource *menuResource;
    AppTaskMenu *menu;
    AppTaskMenuItem menuItems[2];
    AppTaskMenuWindow *confirmButton;
    AppTaskMenuWindow *cancelButton;
    AppTaskMenuItem buttonItems[2];
    EasyChatDraw *easyChatDraw;
    EasyChatData easyChatWord;
    CellActorUnit *easyChatCellUnit;
    PrintQueue *easyChatQueue;
};

// The phases: the mail only shown, and the mail written
enum {
    MAIL_PHASE_VIEW,
    MAIL_PHASE_WRITE,
};

// The mail screen's proc, which the field app call runs. It runs the screen of the mail as a child proc
extern const GameProcFunctions MAIL_SYSTEM_PROC_FUNCTIONS;

// The proc for the field app call's table (MWCC counts this read, ahead of the table's definition, as a reference,
// which puts the table among the other .rodata objects of mailsys.c as it is in the ROM)
static inline const GameProcFunctions *MailSystem_GetProcFunctions(void) {
    return &MAIL_SYSTEM_PROC_FUNCTIONS;
}

// The VRAM banks of the mail screen
extern const BGSystemVRAMConfig MailSystem_VRAMConfig;

BOOL MailSystem_ProcInit(GameProc *proc, u32 *state, void *param, void *work);
BOOL MailSystem_ProcMain(GameProc *proc, u32 *state, void *param, void *work);
BOOL MailSystem_ProcExit(GameProc *proc, u32 *state, void *param, void *work);
BOOL MailSystem_OnTouchMode(MailSystemWork *work);
BOOL MailSystem_OnKeyMode(MailSystemWork *work);
// The task that pulses the cursor's palette
void MailSystem_UpdateBlink(TCB *tcb, void *data);

#endif // POKEBW2_APP_MAIL_MAIL_SYSTEM_H
