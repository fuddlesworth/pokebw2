#ifndef POKEBW2_APP_EASY_CHAT_EASY_CHAT_INPUT_VIEW_H
#define POKEBW2_APP_EASY_CHAT_EASY_CHAT_INPUT_VIEW_H

#include "types.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/task/task_tcb.h"
#include "struct_decls.h"
#include "system/ui/ui_print_system.h"

// The phrase input's screens, overlay 185's pms_input_view.c: the commands that the input sends them, run as tasks,
// and the graphics its parts share. The names are ours, guessed

// The commands
enum {
    EASY_CHAT_INPUT_VIEW_COMMAND_INIT,
    EASY_CHAT_INPUT_VIEW_COMMAND_QUIT,
    EASY_CHAT_INPUT_VIEW_COMMAND_FADEIN,
    EASY_CHAT_INPUT_VIEW_COMMAND_UPDATE_EDITAREA,
    EASY_CHAT_INPUT_VIEW_COMMAND_KTCHANGE_EDITAREA,
    EASY_CHAT_INPUT_VIEW_COMMAND_KTCHANGE_CATEGORY,
    EASY_CHAT_INPUT_VIEW_COMMAND_KTCHANGE_WORD_WINDOW,
    EASY_CHAT_INPUT_VIEW_COMMAND_EDITAREA_TO_BUTTON,
    EASY_CHAT_INPUT_VIEW_COMMAND_BUTTON_TO_EDITAREA,
    EASY_CHAT_INPUT_VIEW_COMMAND_BUTTON_TO_EDITAREA_SELECT,
    EASY_CHAT_INPUT_VIEW_COMMAND_EDITAREA_TO_CATEGORY,
    EASY_CHAT_INPUT_VIEW_COMMAND_CATEGORY_TO_EDITAREA,
    EASY_CHAT_INPUT_VIEW_COMMAND_CATEGORY_TO_WORD_WINDOW,
    EASY_CHAT_INPUT_VIEW_COMMAND_WORD_WINDOW_TO_CATEGORY,
    EASY_CHAT_INPUT_VIEW_COMMAND_WORD_WINDOW_TO_EDITAREA,
    EASY_CHAT_INPUT_VIEW_COMMAND_WORD_WINDOW_TO_BUTTON,
    EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_EDITAREA_CURSOR,
    EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_BUTTON_CURSOR,
    EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_CATEGORY_CURSOR,
    EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_WORD_WINDOW_CURSOR,
    EASY_CHAT_INPUT_VIEW_COMMAND_SCROLL_WORD_WINDOW,
    EASY_CHAT_INPUT_VIEW_COMMAND_PUSH_BUTTON,
    EASY_CHAT_INPUT_VIEW_COMMAND_NOP_22,
    EASY_CHAT_INPUT_VIEW_COMMAND_UPDATE_EDITAREA_CURSOR,
    EASY_CHAT_INPUT_VIEW_COMMAND_CHANGE_CATEGORY_MODE_DISABLE,
    EASY_CHAT_INPUT_VIEW_COMMAND_CHANGE_CATEGORY_MODE_ENABLE,
    EASY_CHAT_INPUT_VIEW_COMMAND_NOP_26,
    EASY_CHAT_INPUT_VIEW_COMMAND_NOP_27,
    EASY_CHAT_INPUT_VIEW_COMMAND_NOP_28,
    EASY_CHAT_INPUT_VIEW_COMMAND_NOP_29,
    EASY_CHAT_INPUT_VIEW_COMMAND_CHANGE_CATEGORY_MODE,
    EASY_CHAT_INPUT_VIEW_COMMAND_REDRAW_WORD_WINDOW,
    EASY_CHAT_INPUT_VIEW_COMMAND_FLASH_SEARCH_ERASE,
    EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_CATEGORY,
    EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_WORD_WINDOW,
    EASY_CHAT_INPUT_VIEW_COMMAND_COUNT,
};

// The resources of a set of OBJ graphics, loaded for each screen
typedef struct {
    u32 palette;
    u32 chars;
    u32 cellAnims;
} EasyChatInputViewObjResource;

EasyChatInputView *EasyChatInputView_Create(const EasyChatInputWork *mwk, const EasyChatInputData *dwk);
void EasyChatInputView_Delete(EasyChatInputView *vwk);
TCB *EasyChatInputView_AddVTask(TCBFunction func, void *work, u32 priority);
void EasyChatInputView_SetCommand(EasyChatInputView *vwk, int cmd);
BOOL EasyChatInputView_WaitCommandAll(EasyChatInputView *vwk);
BOOL EasyChatInputView_WaitCommand(EasyChatInputView *vwk, int cmd);
u32 EasyChatInputView_GetSentenceEditPositionMax(EasyChatInputView *vwk);
u16 EasyChatInputView_GetSentenceWord(EasyChatInputView *vwk, u32 index);
void EasyChatInputView_GetSentenceWordArea(EasyChatInputView *vwk, TouchRect *rect, u8 index);
// Returns 1 when the edit button flash ends, otherwise -1.
int EasyChatInputView_GetButtonFlashResult(EasyChatInputView *vwk);
void EasyChatInputView_SetSentenceArrow(EasyChatInputView *vwk, u32 which);
EasyChatInputViewMenu *EasyChatInputView_GetMenu(EasyChatInputView *vwk);
CellActorUnit *EasyChatInputView_GetActorUnit(EasyChatInputView *vwk);
Font *EasyChatInputView_GetFont(EasyChatInputView *vwk);
PrintQueue *EasyChatInputView_GetPrintQueue(EasyChatInputView *vwk);
void EasyChatInputView_GetObjResource2(EasyChatInputView *vwk, EasyChatInputViewObjResource *res, u32 lcd);
// The resources of a screen's OBJ graphics. bgPriority is not used
void EasyChatInputView_GetObjResource(EasyChatInputView *vwk, EasyChatInputViewObjResource *res, u32 lcd,
                                      u32 bgPriority);
CellActor *EasyChatInputView_AddActor(EasyChatInputView *vwk, const EasyChatInputViewObjResource *res, u32 x, u32 y,
                                      u32 priority, int drawArea);
int EasyChatInputView_GetWordWindowScrollDirection(EasyChatInputView *vwk, u32 unused, u32 pos);
void EasyChatInputView_SetWordWindowScrollBarY(EasyChatInputView *vwk, u32 y);
u32 EasyChatInputView_GetWordWindowScrollBarPosition(EasyChatInputView *vwk, u32 count);
// Loads the lower screen's background, the one with the category buttons or the plain one
void EasyChatInputView_SetLowerScreen(EasyChatInputView *vwk, BOOL categories);
void EasyChatInputView_ChangeKTEditArea(EasyChatInputView *vwk, const EasyChatInputWork *mwk,
                                        const EasyChatInputData *dwk);
void EasyChatInputView_ChangeKTCategory(EasyChatInputView *vwk, const EasyChatInputWork *mwk,
                                        const EasyChatInputData *dwk);
void EasyChatInputView_ChangeKTWordWindow(EasyChatInputView *vwk, const EasyChatInputWork *mwk,
                                          const EasyChatInputData *dwk);

// The flash-result provider returns only these two values; 0 is not produced.
enum {
    EASY_CHAT_INPUT_VIEW_BUTTON_FLASH_PENDING = -1,
    EASY_CHAT_INPUT_VIEW_BUTTON_FLASH_DONE = 1,
};

// Pointer Y compared with the scroll bar Y; EQUAL is exact equality, not a thumb-extent hit.
enum {
    EASY_CHAT_INPUT_VIEW_SCROLL_Y_EQUAL = 0,
    EASY_CHAT_INPUT_VIEW_SCROLL_Y_ABOVE = 1,
    EASY_CHAT_INPUT_VIEW_SCROLL_Y_BELOW = 2,
    EASY_CHAT_INPUT_VIEW_SCROLL_Y_UNAVAILABLE = 3,
};

#endif // POKEBW2_APP_EASY_CHAT_EASY_CHAT_INPUT_VIEW_H
