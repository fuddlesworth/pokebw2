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
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0); the CheckerMessageWindow API names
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
FieldMessageBG *CreateFieldMessageBGSystem(HeapID heapId, G3DCamera *camera);
void MessageBGPrinter_SetupBg(FieldMessageBG *sys);
void MessageBGPrinter_SetupBgDelayed(FieldMessageBG *sys);
void MessageBGPrinter_LoadWindowGraphics(u32 bg, HeapID heapId);
// step is a MSGBG_LOAD_ step
void MessageBGPrinter_LoadWindowGraphicsStep(FieldMessageBG *sys, u32 step);
void MessageBGPrinter_Delete(FieldMessageBG *sys);
// Frees the talk windows and the first BG while an app uses the screen, releases the second BG (returning whether it
// had one), and sets up the first again, with the textures loaded in a VBlank task, and whether that task has finished
void MessageBGPrinter_ReleaseBg(FieldMessageBG *sys);
BOOL MessageBGPrinter_ReleaseSystemFrame(FieldMessageBG *sys);
void MessageBGPrinter_SetupBgSingle(FieldMessageBG *sys);
BOOL MessageBGPrinter_IsSetupDone(FieldMessageBG *sys);
// Once a frame: prints the queued messages and runs the windows; then draws the talk windows
void MessageBGPrinter_Main(FieldMessageBG *sys);
void MessageBGPrinter_DrawTalkSystem(FieldMessageBG *sys);
// Clears the print queue, whether it has printed everything, the queue, and the font
void MessageBGPrinter_ClearPrintQue(FieldMessageBG *sys);
BOOL MessageBGPrinter_IsPrintQueFinished(FieldMessageBG *sys);
PrintQueue *MessageBGPrinter_GetPrintQue(FieldMessageBG *sys);
Font *MessageBGPrinter_GetFont(FieldMessageBG *sys);
// Loads a file of the system messages, and frees it
MessageData *MessageBGPrinter_CreateMessageData(FieldMessageBG *sys, u32 fileId);
void MessageBGPrinter_DeleteMessageData(MessageData *messageData);
// Sets up the second BG again before the next window on it
void MessageBGPrinter_RequestSystemFrame(FieldMessageBG *sys);
// Whether the messages advance on their own, without the A or B button
void MessageBGPrinter_SetAutoMode(FieldMessageBG *sys, BOOL enable);

// The money window, framed on the second BG: create, free, print a message of its message data, a string, or a string
// in a color and a font, whether it has printed, clear all or an area, and its bitmap window
MoneyWindow *FieldMessageBG_CreateMoneyWindow(FieldMessageBG *sys, MessageData *messageData, u16 x, u16 y, u16 width,
                                              u16 height);
void MessageBGPrinter_DeleteMessageWindow(MoneyWindow *win);
void MessageBGPrinter_MessageWindowPrintMessage(MoneyWindow *win, u16 x, u16 y, u32 messageId);
void MessageBGPrinter_MessageWindowPrintString(MoneyWindow *win, u16 x, u16 y, StringBuf *stringBuffer);
void MessageBGPrinter_MessageWindowPrintStringColorFont(MoneyWindow *win, u16 x, u16 y, StringBuf *stringBuffer,
                                                        u16 color, Font *font);
BOOL MessageBGPrinter_IsMessageWindowTransDone(MoneyWindow *win);
void MessageBGPrinter_ClearMessageWindow(MoneyWindow *win);
void MessageBGPrinter_FillMessageWindow(MoneyWindow *win, u32 x, u32 y, u32 width, u32 height);
BmpWindow *MessageBGPrinter_GetMessageWindowBmpWindow(MoneyWindow *win);
// The list window, with the frame of the system message window: create, free, print a string, and clear
MoneyWindow *MessageBGPrinter_CreateInfoMessageWindow(FieldMessageBG *sys, MessageData *messageData, u16 x, u16 y,
                                                      u16 width, u16 height);
void MessageBGPrinter_DeleteInfoMessageWindow(MoneyWindow *win);
void MessageBGPrinter_InfoMessageWindowPrintString(MoneyWindow *win, u16 x, u16 y, StringBuf *stringBuffer);
void MessageBGPrinter_ClearInfoMessageWindow(MoneyWindow *win);

// A list menu on the second BG: create, with a callback that prints each option or with the request's, or one that
// can't be cancelled, free it with its options, update (BMP_MENU_LIST_NULL until an option is chosen or the menu is
// cancelled), and redraw
ListMenuUI *MessageBGPrinter_CreateMenuFunctionCallback(FieldMessageBG *sys, const ListMenuRequest *request,
                                                        ListMenuOption *options, u16 listTop, u16 cursorRow,
                                                        BmpMenuListCursorCallback cursorCallback,
                                                        BmpMenuListPrintCallback printCallback, void *work);
ListMenuUI *MessageBGPrinter_CreateMenuFunction(FieldMessageBG *sys, const ListMenuRequest *request,
                                                ListMenuOption *options);
ListMenuUI *ListMenuUI_Create(FieldMessageBG *sys, ListMenuRequest *request, ListMenuOption *options,
                              BmpMenuListCursorCallback callback, void *work, u16 listTop, u16 cursorRow,
                              u32 cancelable);
void MessageBGPrinter_DeleteMenuFunction(ListMenuUI *menu);
s32 ListMenuUI_Update(ListMenuUI *menu);
void MessageBGPrinter_RewriteMenuFunction(ListMenuUI *menu);
// The menu's options: allocate them, add the rows' messages, add a string, free the strings, and count them
ListMenuOption *InitListMenuOptionHeap(u32 count, HeapID heapId);
ListMenuOption *MessageBGPrinter_CreateMenuItemsFromTable(const ListMenuRow *rows, s32 count, MessageData *messageData,
                                                          HeapID heapId);
void AppendListMenuOption(ListMenuOption *options, StringBuf *text, u32 value, HeapID heapId);
void MessageBGPrinter_DeleteMenuItems(ListMenuOption *options);
u32 ListMenuCore_GetOptionCount(ListMenuOption *options);
// The width and the height in tiles of a menu of the options
u32 CalculationListMenuWidth(FieldMessageBG *sys, ListMenuOption *options, u32 fontSizeX, u32 letterSpacing);
u32 CalculationListMenuHeight(u32 rows, u32 rowHeight, u32 lineSpacing, BOOL scrolls);
void ListMenuRequest_Set(ListMenuRequest *request, u16 count, u16 x, u16 y, u16 width, u16 height);
// Draws the frame of the system message window around the menu
void MessageBGPrinter_DrawMenuFunctionFrame(ListMenuUI *menu);
// The yes/no menu, with the cursor on a row, and its answer (MSGBG_YES_NO_)
ListMenuUI *MessageBGPrinter_CreateYesNoMenu(FieldMessageBG *sys, u32 cursorRow);
u32 MessageBGPrinter_YesNoMenuMain(ListMenuUI *menu);

// The talk window across the bottom of the screen, on the second BG: free, print a message of its message data or a
// string a character at a time, update it (TRUE once printed), create, clear, and its bitmap window
void MessageBGPrinter_DeleteSystemWindow(FieldMessageWindow *win);
void MessageBGPrinter_SystemWindowPrintMessage(FieldMessageWindow *win, u16 x, u16 y, u32 messageId);
void MessageBGPrinter_SystemWindowPrintString(FieldMessageWindow *win, u16 x, u16 y, StringBuf *stringBuffer);
BOOL MessageBGPrinter_SystemWindowMain(FieldMessageWindow *win);
FieldMessageWindow *MessageBGPrinter_CreateBottomSystemWindow(FieldMessageBG *sys, MessageData *messageData);
void MessageBGPrinter_ClearSystemWindow(FieldMessageWindow *win);
BmpWindow *MessageBGPrinter_GetSystemWindowBmpWindow(FieldMessageWindow *win);
// The system message window at a row of the screen, with the list window's frame: create, free, print a message or a
// string a character at a time, update it (TRUE once printed), draw the wait-for-input cursor, clear, print a string at
// once, and its bitmap window
FieldMessageWindow *MessageBGPrinter_CreateInfoSystemWindow(FieldMessageBG *sys, MessageData *messageData, u32 y);
void MessageBGPrinter_DeleteInfoSystemWindow(FieldMessageWindow *win);
void MessageBGPrinter_InfoSystemWindowPrintMessage(FieldMessageWindow *win, u16 x, u16 y, u32 messageId);
void MessageBGPrinter_InfoSystemWindowPrintString(FieldMessageWindow *win, u16 x, u16 y, StringBuf *stringBuffer);
BOOL MessageBGPrinter_InfoSystemWindowMain(FieldMessageWindow *win);
void MessageBGPrinter_SystemWindowDrawCursor(FieldMessageWindow *win);
void MessageBGPrinter_ClearInfoSystemWindow(FieldMessageWindow *win);
void MessageBGPrinter_InfoSystemWindowPrintStringNow(FieldMessageWindow *win, u16 x, u16 y, StringBuf *stringBuffer);
BmpWindow *MessageBGPrinter_GetInfoSystemWindowBmpWindow(FieldMessageWindow *win);

// A message balloon over an actor at pos, of an ACTOR_MSG_WIN_ type: create it, or NULL when that one is in use, close
// it, whether it has closed, free it at once, print another string in it, update it (TRUE once printed), and draw the
// wait-for-input cursor. A frameType is a TALKMSG_WIN_FRAME_ style; the spiky one shakes as it opens. tail is a
// TALKMSG_WIN_TAIL_ corner for the top and bottom balloons
ActorMessageWindow *ActorMessageWindow_CheckAndCreate(FieldMessageBG *sys, s32 type, const VecFx32 *pos,
                                                      StringBuf *stringBuffer, u32 frameType, u32 tail);
void MessageBGPrinter_DeleteTalkWindow(ActorMessageWindow *win);
BOOL MessageBGPrinter_WaitTalkWindowClose(ActorMessageWindow *win);
void MessageBGPrinter_ClearTalkWindow(ActorMessageWindow *win);
void MessageBGPrinter_TalkWindowPrintString(ActorMessageWindow *actorWindow, StringBuf *stringBuffer);
BOOL MessageBGPrinter_TalkWindowMain(ActorMessageWindow *actorWindow);
void MessageBGPrinter_TalkWindowDrawCursor(ActorMessageWindow *actorWindow);

// The info window, framed like the talk windows: create, free, clear, clear its frame, print a message of its message
// data, a string or a string in a color at once, or a string a character at a time, update it (TRUE once printed), draw
// the wait-for-input cursor, and its print stream's state (PRINT_STREAM_), which fld_faceup.c moves a mouth with
InfoMessageWindow *MessageBGPrinter_CreatePlainWindow(FieldMessageBG *sys, MessageData *messageData, u32 frameType,
                                                      u16 x, u16 y, u16 width, u16 height);
void MessageBGPrinter_DeletePlainWindow(InfoMessageWindow *win);
void MessageBGPrinter_ClearPlainWindow(InfoMessageWindow *win);
void MessageBGPrinter_OpenPlainWindow(InfoMessageWindow *win);
void MessageBGPrinter_PlainWindowPrintMessage(InfoMessageWindow *win, u16 x, u16 y, u32 messageId);
void MessageBGPrinter_PlainWindowPrintString(InfoMessageWindow *win, u16 x, u16 y, StringBuf *stringBuffer);
void MessageBGPrinter_PlainWindowPrintStringColor(InfoMessageWindow *win, u16 x, u16 y, StringBuf *stringBuffer,
                                                  u16 color);
void MessageBGPrinter_PlainWindowPrintStream(InfoMessageWindow *win, u16 x, u16 y, StringBuf *stringBuffer);
BOOL MessageBGPrinter_PlainWindowMain(InfoMessageWindow *win);
void MessageBGPrinter_PlainWindowDrawCursor(InfoMessageWindow *win);
u32 MessageBGPrinter_GetPlainWindowStreamState(InfoMessageWindow *win);

// The size in tiles of a window for a message
void CalculationMessageWindowDimensions(FieldMessageBG *sys, StringBuf *str, u8 *width, u8 *height);
// The numbered talk windows, up to eight, each with a user's ID: create one with a message or a string, the latter in
// a frame style (TALKMSG_WIN_FRAME_), close the user's, close all, and whether any is open
void MessageBGPrinter_AddSubMessageWindowMessage(FieldMessageBG *sys, MessageData *messageData, u32 messageId,
                                                 u16 userId, u8 x, u8 y, u8 width, u8 height);
void MessageBGPrinter_AddSubMessageWindowString(FieldMessageBG *sys, StringBuf *stringBuffer, u16 userId, u8 x, u8 y,
                                                u8 width, u8 height);
void MessageBGPrinter_AddSubMessageWindowStringFrame(FieldMessageBG *sys, StringBuf *stringBuffer, u16 userId, u8 x,
                                                     u8 y, u8 width, u8 height, u32 frameType);
void MessageBGPrinter_DeleteSubMessageWindow(FieldMessageBG *sys, u16 userId);
void MessageBGPrinter_DeleteAllSubMessageWindow(FieldMessageBG *sys);
BOOL MessageBGPrinter_ExistsSubMessageWindow(FieldMessageBG *sys);

// The sign window in one of four styles, which scrolls in from below: create it with the system's font or another,
// free it, and print, which returns TRUE once the player has read every page
SignMessageWindow *MessageBGPrinter_CreateBgWindow(FieldMessageBG *sys, u16 style);
SignMessageWindow *MessageBGPrinter_CreateBgWindowFont(FieldMessageBG *sys, u16 style, Font *font);
void MessageBGPrinter_DeleteBgWindow(SignMessageWindow *win);
BOOL MessageBGPrinter_BgWindowMain(SignMessageWindow *win, StringBuf *text);

// The checker window draws its frame in its own bitmap. Position and dimensions are in tiles;
// style is retained by the interface but does not change the frame.
CheckerMessageWindow *CheckerMessageWindow_Create(FieldMessageBG *sys, u16 style, u16 x, u16 y, u16 width, u16 height);
void CheckerMessageWindow_Free(CheckerMessageWindow *win);
// Prints every line immediately at pixel coordinates.
void CheckerMessageWindow_PrintStringBuf(CheckerMessageWindow *win, u16 x, u16 y, StringBuf *text);
// Returns TRUE for newly pressed A/B; otherwise advances the wait-for-input cursor.
BOOL CheckerMessageWindow_Update(CheckerMessageWindow *win);
// Returns the required width or height in tiles; margin is in pixels on each side.
u32 CheckerMessageWindow_CalculationWidth(FieldMessageBG *sys, StringBuf *str, u32 margin);
u32 CheckerMessageWindow_CalculationHeight(FieldMessageBG *sys, StringBuf *str, u32 margin);

// A wait-for-input cursor: create, free, and draw its next frame in a bitmap over the color
MessageBGCursor *MessageBGPrinter_CreateCursor(FieldMessageBG *sys);
void MessageBGPrinter_DeleteCursor(MessageBGCursor *cursor);
void MessageBGPrinter_AnimateCursor(MessageBGCursor *cursor, GFLBitmap *bitmap, u32 color);

// Blends the second BG over the others when on is TRUE
void setAlphaBlend_wrapper(BOOL on);
// Loads the first BG's frames again, and the talk windows'
void MessageBGPrinter_ReloadBg(FieldMessageBG *sys);

#endif // POKEBW2_FIELD_MENU_MENU_MESSAGE_BG_H
