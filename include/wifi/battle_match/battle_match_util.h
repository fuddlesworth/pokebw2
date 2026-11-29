#ifndef POKEBW2_WIFI_BATTLE_MATCH_BATTLE_MATCH_UTIL_H
#define POKEBW2_WIFI_BATTLE_MATCH_BATTLE_MATCH_UTIL_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "struct_decls.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"

// Overlay 262's wifibattlematch_util.c, named after the ROM's string: a task runner, a message box, a list menu and the
// records that the matches add to. See wifibattlematch_graphic.h for the overlay

typedef struct WifiBattleMatchTask WifiBattleMatchTask;
typedef struct WifiBattleMatchMessageBox WifiBattleMatchMessageBox;
typedef struct WifiBattleMatchMenu WifiBattleMatchMenu;

// A step of a task: seq is the step it is in, and work is the work that the task was created with
typedef void (*WifiBattleMatchTaskFunction)(WifiBattleMatchTask *task, u32 *seq, void *work);

// How the message box prints its message
enum {
    WIFIBATTLEMATCH_MESSAGE_QUEUE,
    WIFIBATTLEMATCH_MESSAGE_STREAM_KEY,
    WIFIBATTLEMATCH_MESSAGE_QUEUE_WAIT_ICON,
    WIFIBATTLEMATCH_MESSAGE_STREAM,
};

// What WifiBattleMatchMenu is made from: a list of messages of msgData, with the cursor and its window
typedef struct {
    MessageData *messageData;
    Font *font;
    PrintQueue *printQueue;
    u32 messageIds[4];
    u32 count;
    u16 bg;
    u16 palette;
    u16 framePalette;
    u16 frameChar;
    // Whether B cancels the menu
    u32 canCancel;
    // What WifiBattleMatchMenu's update returns when B cancels it
    u16 cancelValue;
    u16 cursorRow;
} WifiBattleMatchMenuParam;

// Tasks
WifiBattleMatchTask *WifiBattleMatchTask_Create(void *work, WifiBattleMatchTaskFunction func, HeapID heapId);
void WifiBattleMatchTask_Free(WifiBattleMatchTask *task);
// Runs the current step
void WifiBattleMatchTask_Run(WifiBattleMatchTask *task);
// Is TRUE once the task has ended
BOOL WifiBattleMatchTask_IsEnded(WifiBattleMatchTask *task);
// Makes func the step that runs next
void WifiBattleMatchTask_SetFunction(WifiBattleMatchTask *task, WifiBattleMatchTaskFunction func);
// Ends the task
void WifiBattleMatchTask_End(WifiBattleMatchTask *task);
// Remembers the step to go back to, which WifiBattleMatchTask_ReturnToSequence goes to
void WifiBattleMatchTask_SetReturnSequence(WifiBattleMatchTask *task, u32 seq);
void WifiBattleMatchTask_ReturnToSequence(WifiBattleMatchTask *task);

// The message box, at the bottom of BG bg. The frame is drawn with frameChar and framePalette
WifiBattleMatchMessageBox *WifiBattleMatchMessageBox_Create(u32 bg, u32 palette, u16 framePalette, u16 frameChar,
                                                            PrintQueue *printQueue, Font *font, HeapID heapId);
void WifiBattleMatchMessageBox_Free(WifiBattleMatchMessageBox *box);
void WifiBattleMatchMessageBox_Update(WifiBattleMatchMessageBox *box);
// Prints a message of msgData, or a string, with a WIFIBATTLEMATCH_MSG_* way of printing it
void WifiBattleMatchMessageBox_Print(WifiBattleMatchMessageBox *box, MessageData *messageData, u32 messageId, u32 mode);
void WifiBattleMatchMessageBox_PrintString(WifiBattleMatchMessageBox *box, StringBuf *text, u32 mode);
// Gives the box a key cursor, if it has none
void WifiBattleMatchMessageBox_EnableKeyCursor(WifiBattleMatchMessageBox *box);
// Is TRUE once the message is printed
BOOL WifiBattleMatchMessageBox_IsDone(WifiBattleMatchMessageBox *box);
// Clears the message
void WifiBattleMatchMessageBox_Clear(WifiBattleMatchMessageBox *box);

// The list menu. WifiBattleMatchMenu_CreateBottomRight puts it at the bottom right
WifiBattleMatchMenu *WifiBattleMatchMenu_CreateBottomRight(const WifiBattleMatchMenuParam *param, HeapID heapId);
WifiBattleMatchMenu *WifiBattleMatchMenu_Create(const WifiBattleMatchMenuParam *param, u8 x, u8 y, u8 width, u8 height,
                                                HeapID heapId);
void WifiBattleMatchMenu_Free(WifiBattleMatchMenu *menu);
// The item picked, or -1 while none is
s32 WifiBattleMatchMenu_Update(WifiBattleMatchMenu *menu);

// Count a match in the records. mode is the kind of match
void WifiBattleMatch_RecordResult(GameData *gameData, u32 mode);
void WifiBattleMatch_RecordBattleTime(GameData *gameData, u32 mode);

#endif // POKEBW2_WIFI_BATTLE_MATCH_BATTLE_MATCH_UTIL_H
