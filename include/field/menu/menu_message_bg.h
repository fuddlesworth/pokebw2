#ifndef POKEBW2_FIELD_MENU_MENU_MESSAGE_BG_H
#define POKEBW2_FIELD_MENU_MENU_MESSAGE_BG_H

#include "types.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "struct_decls.h"
#include "system/ui/ui_bmp_menu_list.h"
#include "system/ui/ui_print_system.h"

// The field's message BG (field_msgbg.c, overlay 36): the two BGs the field prints its messages on, and the windows,
// list menus, message balloons over actors and wait-for-input cursors on them. The talk windows of talkmsgwin.h draw
// the balloons and the windows framed like them. Existing names are from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0); the CheckerMsgWin API names
// are our descriptive guesses.

// A list menu's layout. ListMenuRequest_Set completes it with the number of options, the position and the size, which
// CalculationListMenuWidth and CalculationListMenuHeight give in tiles. The fields up to rowHeight are
// BmpMenuListHeader's
typedef struct {
    u16 count;
    u16 maxShown;
    u8 labelX;
    u8 itemX;
    u8 cursorX;
    u8 listY : 4;
    u8 fgColor : 4;
    u8 bgColor : 4;
    u8 shadowColor : 4;
    u16 letterSpacing : 3;
    u16 lineSpacing : 4;
    u16 padding : 9;
    s32 pageSkip : 2;
    u16 fontSizeX;
    // The height of a row, in pixels
    u16 rowHeight;
    u16 x;
    u16 y;
    u16 width;
    u16 height;
    BmpMenuListPrintCallback printCallback;
} ListMenuRequest;

// A row of a list menu that MessageBGPrinter_CreateMenuItemsFromTable makes: its message, and the value the menu
// returns when it is chosen. The Union Room's menus return the rows of the menu that a row opens
typedef struct ListMenuRow {
    u32 messageId;
    union {
        s32 value;
        const struct ListMenuRow *sub;
    };
} ListMenuRow;

// What MessageBGPrinter_YesNoMenuMain returns for the yes/no menu: the answer, which is no when the menu is cancelled,
// or WAITING
enum {
    MESSAGE_BG_YES_NO_YES,
    MESSAGE_BG_YES_NO_NUMBER,
    MESSAGE_BG_YES_NO_WAITING,
};

// The message balloons over actors, which ActorMessageWindow_CheckAndCreate takes as its type: across the top or the
// bottom of the screen, or where the actor leaves room. Each is the talk window of its index
enum {
    ACTOR_MESSAGE_WINDOW_TOP,
    ACTOR_MESSAGE_WINDOW_BOTTOM,
    ACTOR_MESSAGE_WINDOW_AUTO,
    ACTOR_MESSAGE_WIN_COUNT,
};

// The steps of MessageBGPrinter_LoadWindowGraphicsStep, which loads the frames one at a time: the palettes, the system
// message window's frame, and the list window's
enum {
    MESSAGE_BG_LOAD_PALETTES,
    MESSAGE_BG_LOAD_SYSTEM_FRAME,
    MESSAGE_BG_LOAD_LIST_FRAME,
};

// Creates the system, sets up its BGs, either with the talk windows' textures or loading them in a VBlank task, loads
// the frames' characters and palettes to a BG, all at once or one step at a time, and frees the system
FieldMsgBG *CreateFieldMessageBGSystem(HeapID heapId, G3DCamera *camera);
void MessageBGPrinter_SetupBg(FieldMsgBG *sys);
void MessageBGPrinter_SetupBgDelayed(FieldMsgBG *sys);
void MessageBGPrinter_LoadWindowGraphics(u32 bg, HeapID heapId);
// step is a MSGBG_LOAD_ step
void MessageBGPrinter_LoadWindowGraphicsStep(FieldMsgBG *sys, u32 step);
void MessageBGPrinter_Delete(FieldMsgBG *sys);
// Frees the talk windows and the first BG while an app uses the screen, releases the second BG (returning whether it
// had one), and sets up the first again, with the textures loaded in a VBlank task, and whether that task has finished
void MessageBGPrinter_ReleaseBg(FieldMsgBG *sys);
BOOL MessageBGPrinter_ReleaseSystemFrame(FieldMsgBG *sys);
void MessageBGPrinter_SetupBgSingle(FieldMsgBG *sys);
BOOL MessageBGPrinter_IsSetupDone(FieldMsgBG *sys);
// Once a frame: prints the queued messages and runs the windows; then draws the talk windows
void MessageBGPrinter_Main(FieldMsgBG *sys);
void MessageBGPrinter_DrawTalkSystem(FieldMsgBG *sys);
// Clears the print queue, whether it has printed everything, the queue, and the font
void MessageBGPrinter_ClearPrintQue(FieldMsgBG *sys);
BOOL MessageBGPrinter_IsPrintQueFinished(FieldMsgBG *sys);
PrintQueue *MessageBGPrinter_GetPrintQue(FieldMsgBG *sys);
Font *MessageBGPrinter_GetFont(FieldMsgBG *sys);
// Loads a file of the system messages, and frees it
MsgData *MessageBGPrinter_CreateMessageData(FieldMsgBG *sys, u32 fileId);
void MessageBGPrinter_DeleteMessageData(MsgData *messageData);
// Sets up the second BG again before the next window on it
void MessageBGPrinter_RequestSystemFrame(FieldMsgBG *sys);
// Whether the messages advance on their own, without the A or B button
void MessageBGPrinter_SetAutoMode(FieldMsgBG *sys, BOOL enable);

// The money window, framed on the second BG: create, free, print a message of its message data, a string, or a string
// in a color and a font, whether it has printed, clear all or an area, and its bitmap window
MoneyWin *FieldMessageBG_CreateMoneyWindow(FieldMsgBG *sys, MsgData *messageData, u16 x, u16 y, u16 width, u16 height);
void MessageBGPrinter_DeleteMessageWindow(MoneyWin *win);
void MessageBGPrinter_MessageWindowPrintMessage(MoneyWin *win, u16 x, u16 y, u32 messageId);
void MessageBGPrinter_MessageWindowPrintString(MoneyWin *win, u16 x, u16 y, StrBuf *stringBuffer);
void MessageBGPrinter_MessageWindowPrintStringColorFont(MoneyWin *win, u16 x, u16 y, StrBuf *stringBuffer, u16 color,
                                                        Font *font);
BOOL MessageBGPrinter_IsMessageWindowTransDone(MoneyWin *win);
void MessageBGPrinter_ClearMessageWindow(MoneyWin *win);
void MessageBGPrinter_FillMessageWindow(MoneyWin *win, u32 x, u32 y, u32 width, u32 height);
BmpWin *MessageBGPrinter_GetMessageWindowBmpWindow(MoneyWin *win);
// The list window, with the frame of the system message window: create, free, print a string, and clear
MoneyWin *MessageBGPrinter_CreateInfoMessageWindow(FieldMsgBG *sys, MsgData *messageData, u16 x, u16 y, u16 width,
                                                   u16 height);
void MessageBGPrinter_DeleteInfoMessageWindow(MoneyWin *win);
void MessageBGPrinter_InfoMessageWindowPrintString(MoneyWin *win, u16 x, u16 y, StrBuf *stringBuffer);
void MessageBGPrinter_ClearInfoMessageWindow(MoneyWin *win);

// A list menu on the second BG: create, with a callback that prints each option or with the request's, or one that
// can't be cancelled, free it with its options, update (BMPMENULIST_NULL until an option is chosen or the menu is
// cancelled), and redraw
ListMenuUI *MessageBGPrinter_CreateMenuFunctionCallback(FieldMsgBG *sys, const ListMenuRequest *request,
                                                        ListMenuOption *options, u16 listTop, u16 cursorRow,
                                                        BmpMenuListCursorCallback cursorCallback,
                                                        BmpMenuListPrintCallback printCallback, void *work);
ListMenuUI *MessageBGPrinter_CreateMenuFunction(FieldMsgBG *sys, const ListMenuRequest *request,
                                                ListMenuOption *options);
ListMenuUI *ListMenuUI_Create(FieldMsgBG *sys, ListMenuRequest *request, ListMenuOption *options,
                              BmpMenuListCursorCallback callback, void *work, u16 listTop, u16 cursorRow,
                              u32 cancelable);
void MessageBGPrinter_DeleteMenuFunction(ListMenuUI *menu);
s32 ListMenuUI_Update(ListMenuUI *menu);
void MessageBGPrinter_RewriteMenuFunction(ListMenuUI *menu);
// The menu's options: allocate them, add the rows' messages, add a string, free the strings, and count them
ListMenuOption *InitListMenuOptionHeap(u32 count, HeapID heapId);
ListMenuOption *MessageBGPrinter_CreateMenuItemsFromTable(const ListMenuRow *rows, s32 count, MsgData *messageData,
                                                          HeapID heapId);
void AppendListMenuOption(ListMenuOption *options, StrBuf *text, u32 value, HeapID heapId);
void MessageBGPrinter_DeleteMenuItems(ListMenuOption *options);
u32 ListMenuCore_GetOptionCount(ListMenuOption *options);
// The width and the height in tiles of a menu of the options
u32 CalculationListMenuWidth(FieldMsgBG *sys, ListMenuOption *options, u32 fontSizeX, u32 letterSpacing);
u32 CalculationListMenuHeight(u32 rows, u32 rowHeight, u32 lineSpacing, BOOL scrolls);
void ListMenuRequest_Set(ListMenuRequest *request, u16 count, u16 x, u16 y, u16 width, u16 height);
// Draws the frame of the system message window around the menu
void MessageBGPrinter_DrawMenuFunctionFrame(ListMenuUI *menu);
// The yes/no menu, with the cursor on a row, and its answer (MSGBG_YES_NO_)
ListMenuUI *MessageBGPrinter_CreateYesNoMenu(FieldMsgBG *sys, u32 cursorRow);
u32 MessageBGPrinter_YesNoMenuMain(ListMenuUI *menu);

// The talk window across the bottom of the screen, on the second BG: free, print a message of its message data or a
// string a character at a time, update it (TRUE once printed), create, clear, and its bitmap window
void MessageBGPrinter_DeleteSystemWindow(FieldMsgWin *win);
void MessageBGPrinter_SystemWindowPrintMessage(FieldMsgWin *win, u16 x, u16 y, u32 messageId);
void MessageBGPrinter_SystemWindowPrintString(FieldMsgWin *win, u16 x, u16 y, StrBuf *stringBuffer);
BOOL MessageBGPrinter_SystemWindowMain(FieldMsgWin *win);
FieldMsgWin *MessageBGPrinter_CreateBottomSystemWindow(FieldMsgBG *sys, MsgData *messageData);
void MessageBGPrinter_ClearSystemWindow(FieldMsgWin *win);
BmpWin *MessageBGPrinter_GetSystemWindowBmpWindow(FieldMsgWin *win);
// The system message window at a row of the screen, with the list window's frame: create, free, print a message or a
// string a character at a time, update it (TRUE once printed), draw the wait-for-input cursor, clear, print a string at
// once, and its bitmap window
FieldMsgWin *MessageBGPrinter_CreateInfoSystemWindow(FieldMsgBG *sys, MsgData *messageData, u32 y);
void MessageBGPrinter_DeleteInfoSystemWindow(FieldMsgWin *win);
void MessageBGPrinter_InfoSystemWindowPrintMessage(FieldMsgWin *win, u16 x, u16 y, u32 messageId);
void MessageBGPrinter_InfoSystemWindowPrintString(FieldMsgWin *win, u16 x, u16 y, StrBuf *stringBuffer);
BOOL MessageBGPrinter_InfoSystemWindowMain(FieldMsgWin *win);
void MessageBGPrinter_SystemWindowDrawCursor(FieldMsgWin *win);
void MessageBGPrinter_ClearInfoSystemWindow(FieldMsgWin *win);
void MessageBGPrinter_InfoSystemWindowPrintStringNow(FieldMsgWin *win, u16 x, u16 y, StrBuf *stringBuffer);
BmpWin *MessageBGPrinter_GetInfoSystemWindowBmpWindow(FieldMsgWin *win);

// A message balloon over an actor at pos, of an ACTOR_MSG_WIN_ type: create it, or NULL when that one is in use, close
// it, whether it has closed, free it at once, print another string in it, update it (TRUE once printed), and draw the
// wait-for-input cursor. A frameType is a TALKMSG_WIN_FRAME_ style; the spiky one shakes as it opens. tail is a
// TALKMSG_WIN_TAIL_ corner for the top and bottom balloons
ActorMsgWin *ActorMessageWindow_CheckAndCreate(FieldMsgBG *sys, s32 type, const VecFx32 *pos, StrBuf *stringBuffer,
                                               u32 frameType, u32 tail);
void MessageBGPrinter_DeleteTalkWindow(ActorMsgWin *win);
BOOL MessageBGPrinter_WaitTalkWindowClose(ActorMsgWin *win);
void MessageBGPrinter_ClearTalkWindow(ActorMsgWin *win);
void MessageBGPrinter_TalkWindowPrintString(ActorMsgWin *actorWindow, StrBuf *stringBuffer);
BOOL MessageBGPrinter_TalkWindowMain(ActorMsgWin *actorWindow);
void MessageBGPrinter_TalkWindowDrawCursor(ActorMsgWin *actorWindow);

// The info window, framed like the talk windows: create, free, clear, clear its frame, print a message of its message
// data, a string or a string in a color at once, or a string a character at a time, update it (TRUE once printed), draw
// the wait-for-input cursor, and its print stream's state (PRINT_STREAM_), which fld_faceup.c moves a mouth with
InfoMsgWin *MessageBGPrinter_CreatePlainWindow(FieldMsgBG *sys, MsgData *messageData, u32 frameType, u16 x, u16 y,
                                               u16 width, u16 height);
void MessageBGPrinter_DeletePlainWindow(InfoMsgWin *win);
void MessageBGPrinter_ClearPlainWindow(InfoMsgWin *win);
void MessageBGPrinter_OpenPlainWindow(InfoMsgWin *win);
void MessageBGPrinter_PlainWindowPrintMessage(InfoMsgWin *win, u16 x, u16 y, u32 messageId);
void MessageBGPrinter_PlainWindowPrintString(InfoMsgWin *win, u16 x, u16 y, StrBuf *stringBuffer);
void MessageBGPrinter_PlainWindowPrintStringColor(InfoMsgWin *win, u16 x, u16 y, StrBuf *stringBuffer, u16 color);
void MessageBGPrinter_PlainWindowPrintStream(InfoMsgWin *win, u16 x, u16 y, StrBuf *stringBuffer);
BOOL MessageBGPrinter_PlainWindowMain(InfoMsgWin *win);
void MessageBGPrinter_PlainWindowDrawCursor(InfoMsgWin *win);
u32 MessageBGPrinter_GetPlainWindowStreamState(InfoMsgWin *win);

// The size in tiles of a window for a message
void CalculationMessageWindowDimensions(FieldMsgBG *sys, StrBuf *str, u8 *width, u8 *height);
// The numbered talk windows, up to eight, each with a user's ID: create one with a message or a string, the latter in
// a frame style (TALKMSG_WIN_FRAME_), close the user's, close all, and whether any is open
void MessageBGPrinter_AddSubMessageWindowMessage(FieldMsgBG *sys, MsgData *messageData, u32 messageId, u16 userId, u8 x,
                                                 u8 y, u8 width, u8 height);
void MessageBGPrinter_AddSubMessageWindowString(FieldMsgBG *sys, StrBuf *stringBuffer, u16 userId, u8 x, u8 y, u8 width,
                                                u8 height);
void MessageBGPrinter_AddSubMessageWindowStringFrame(FieldMsgBG *sys, StrBuf *stringBuffer, u16 userId, u8 x, u8 y,
                                                     u8 width, u8 height, u32 frameType);
void MessageBGPrinter_DeleteSubMessageWindow(FieldMsgBG *sys, u16 userId);
void MessageBGPrinter_DeleteAllSubMessageWindow(FieldMsgBG *sys);
BOOL MessageBGPrinter_ExistsSubMessageWindow(FieldMsgBG *sys);

// The sign window in one of four styles, which scrolls in from below: create it with the system's font or another,
// free it, and print, which returns TRUE once the player has read every page
SignMsgWin *MessageBGPrinter_CreateBgWindow(FieldMsgBG *sys, u16 style);
SignMsgWin *MessageBGPrinter_CreateBgWindowFont(FieldMsgBG *sys, u16 style, Font *font);
void MessageBGPrinter_DeleteBgWindow(SignMsgWin *win);
BOOL MessageBGPrinter_BgWindowMain(SignMsgWin *win, StrBuf *text);

// The checker window draws its frame in its own bitmap. Position and dimensions are in tiles;
// style is retained by the interface but does not change the frame.
CheckerMsgWin *CheckerMessageWindow_Create(FieldMsgBG *sys, u16 style, u16 x, u16 y, u16 width, u16 height);
void CheckerMessageWindow_Free(CheckerMsgWin *win);
// Prints every line immediately at pixel coordinates.
void CheckerMessageWindow_PrintStringBuf(CheckerMsgWin *win, u16 x, u16 y, StrBuf *text);
// Returns TRUE for newly pressed A/B; otherwise advances the wait-for-input cursor.
BOOL CheckerMessageWindow_Update(CheckerMsgWin *win);
// Returns the required width or height in tiles; margin is in pixels on each side.
u32 CheckerMessageWindow_CalculationWidth(FieldMsgBG *sys, StrBuf *str, u32 margin);
u32 CheckerMessageWindow_CalculationHeight(FieldMsgBG *sys, StrBuf *str, u32 margin);

// A wait-for-input cursor: create, free, and draw its next frame in a bitmap over the color
MsgBGCursor *MessageBGPrinter_CreateCursor(FieldMsgBG *sys);
void MessageBGPrinter_DeleteCursor(MsgBGCursor *cursor);
void MessageBGPrinter_AnimateCursor(MsgBGCursor *cursor, GFLBitmap *bitmap, u32 color);

// Blends the second BG over the others when on is TRUE
void setAlphaBlend_wrapper(BOOL on);
// Loads the first BG's frames again, and the talk windows'
void MessageBGPrinter_ReloadBg(FieldMsgBG *sys);

#endif // POKEBW2_FIELD_MENU_MENU_MESSAGE_BG_H
