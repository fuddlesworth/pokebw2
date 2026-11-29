#ifndef POKEBW2_COMMUNICATION_GTS_GTS_NEGOTIATION_LOCAL_H
#define POKEBW2_COMMUNICATION_GTS_GTS_NEGOTIATION_LOCAL_H

#include "types.h"
#include "app/ui/ui_touch_bar.h"
#include "communication/gts/gts_negotiation.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_button_manager.h"
#include "struct_decls.h"
#include "system/ui/ui_app_task_menu.h"

// GTS Negotiations' own declarations, shared by the files of overlay 195: the process (gtsnego_proc.c), its display
// (gtsnego_disp.c) and its messages (gtsnego_message.c). Our names

// The process's heap, which shares its number
#define HEAPID_GTS_NEGOTIATION HEAPID_IRC_BATTLE_MENU

// Where the cursor of the lower screen is: the two buttons of the main menu, the three settings of the search and its
// button, the three rows of the list of people to meet, or nowhere
enum {
    GTS_NEGOTIATION_CURSOR_ANYONE,
    GTS_NEGOTIATION_CURSOR_RENDEZVOUS,
    GTS_NEGOTIATION_CURSOR_LEVEL,
    GTS_NEGOTIATION_CURSOR_MY_KIND,
    GTS_NEGOTIATION_CURSOR_WANT_KIND,
    GTS_NEGOTIATION_CURSOR_SEARCH,
    GTS_NEGOTIATION_CURSOR_FRIEND_1,
    GTS_NEGOTIATION_CURSOR_FRIEND_2,
    GTS_NEGOTIATION_CURSOR_FRIEND_3,
    GTS_NEGOTIATION_CURSOR_NONE,
};

// What the lower screen's palettes are dimmed for, leaving these lit: nothing; the yes/no menu over the list of
// people; the search's top screen; the yes/no menu over the main menu
enum {
    GTS_NEGOTIATION_DIM_ALL,
    GTS_NEGOTIATION_DIM_LIST_MENU,
    GTS_NEGOTIATION_DIM_SEARCH,
    GTS_NEGOTIATION_DIM_MAIN_MENU,
};

// What moving in the list of people did: nothing, moved the cursor, or scrolled the list
enum {
    GTS_NEGOTIATION_SCROLL_NONE,
    GTS_NEGOTIATION_SCROLL_CURSOR,
    GTS_NEGOTIATION_SCROLL_LIST,
};

// The way the list of people scrolls
enum {
    GTS_NEGOTIATION_LIST_STILL,
    GTS_NEGOTIATION_LIST_DOWN,
    GTS_NEGOTIATION_LIST_UP,
};

// The rows of the list of people on the screen, and the rows kept, with the hidden ones above and below
#define GTS_NEGOTIATION_LIST_SHOWN 3
#define GTS_NEGOTIATION_LIST_ROWS 6

// The list of people to meet: how many there are, the row of the cursor and the person in the first row
typedef struct {
    int count;
    int cursor;
    int top;
} GtsNegotiationScroll;

typedef struct GtsNegotiationDisplay GtsNegotiationDisplay;
typedef struct GtsNegotiationMessage GtsNegotiationMessage;

// gtsnego_proc.c
// The person of the Pal Pad's list at index, or NULL past its ends
PlayerInfo *GtsNegotiation_GetFriend(GameData *gameData, int index);

// gtsnego_disp.c
GtsNegotiationDisplay *GtsNegotiationDisplay_Create(HeapID heapId, GameData *gameData);
void GtsNegotiationDisplay_Main(GtsNegotiationDisplay *disp);
void GtsNegotiationDisplay_Free(GtsNegotiationDisplay *disp);
CellActorUnit *GtsNegotiationDisplay_GetCellActorUnit(GtsNegotiationDisplay *disp);
// Dims the lower screen's palettes for a GTSNEGO_DIM_*, or brings them back
void GtsNegotiationDisplay_SetDim(GtsNegotiationDisplay *disp, BOOL dim, u32 type);
void GtsNegotiationDisplay_Dummy(GtsNegotiationDisplay *disp, BOOL list);
// The search's settings on the lower screen, with their arrows
void GtsNegotiationDisplay_ShowSearchMenu(GtsNegotiationDisplay *disp);
void GtsNegotiationDisplay_HideSearchMenu(GtsNegotiationDisplay *disp);
void GtsNegotiationDisplay_CreateTouchBar(GtsNegotiationDisplay *disp, u32 objPalette);
TouchBar *GtsNegotiationDisplay_GetTouchBar(GtsNegotiationDisplay *disp);
void GtsNegotiationDisplay_FreeTouchBar(GtsNegotiationDisplay *disp);
// Puts the cursor at a GTSNEGO_CURSOR_*, the search button being lit instead of it
void GtsNegotiationDisplay_SetCursor(GtsNegotiationDisplay *disp, AppTaskMenuWindow *button, int cursor);
// Plays the cursor's animation of a press, and whether it has ended
BOOL GtsNegotiationDisplay_PressCursor(GtsNegotiationDisplay *disp, int cursor);
BOOL GtsNegotiationDisplay_IsCursorPressDone(GtsNegotiationDisplay *disp);
void GtsNegotiationDisplay_FreeArrows(GtsNegotiationDisplay *disp);
void GtsNegotiationDisplay_PressArrow(GtsNegotiationDisplay *disp, int arrow);
// The list of people to meet, with a scroll bar when there are more than its rows
void GtsNegotiationDisplay_ShowFriendList(GtsNegotiationDisplay *disp, BOOL scrollable);
void GtsNegotiationDisplay_FreeListScreen(GtsNegotiationDisplay *disp);
void GtsNegotiationDisplay_DrawListRows(GtsNegotiationDisplay *disp, GameData *gameData, int top);
void GtsNegotiationDisplay_LeaveFriendList(GtsNegotiationDisplay *disp);
void GtsNegotiationDisplay_HideFriendList(GtsNegotiationDisplay *disp);
// Move the cursor in the list, returning a GTSNEGO_SCROLL_*
int GtsNegotiationDisplay_ScrollDown(GtsNegotiationDisplay *disp, GtsNegotiationScroll *scroll);
int GtsNegotiationDisplay_ScrollUp(GtsNegotiationDisplay *disp, GtsNegotiationScroll *scroll);
void GtsNegotiationDisplay_SetScrollCursor(GtsNegotiationDisplay *disp, GtsNegotiationScroll *scroll, u32 row);
void GtsNegotiationDisplay_FreeListFooter(GtsNegotiationDisplay *disp);
void GtsNegotiationDisplay_FreeListActors(GtsNegotiationDisplay *disp);
void GtsNegotiationDisplay_SetKnobAnimating(GtsNegotiationDisplay *disp, BOOL animating);
// Starts scrolling the list by a row (GTSNEGO_LIST_*), stops it, and scrolls it for a frame: the way it still
// scrolls, and in done the way it has just ended
void GtsNegotiationDisplay_StartListScroll(GtsNegotiationDisplay *disp, int dir);
void GtsNegotiationDisplay_StopListScroll(GtsNegotiationDisplay *disp);
int GtsNegotiationDisplay_UpdateListScroll(GtsNegotiationDisplay *disp, int *done);
void GtsNegotiationDisplay_MoveFriendIcons(GtsNegotiationDisplay *disp, BOOL up);
void GtsNegotiationDisplay_ResetList(GtsNegotiationDisplay *disp);
void GtsNegotiationDisplay_CreateFriendIcon(GtsNegotiationDisplay *disp, int row, int avatar);
void GtsNegotiationDisplay_ShowFriendIcon(GtsNegotiationDisplay *disp, int row, int x, int y);
void GtsNegotiationDisplay_SetFriendIcon(GtsNegotiationDisplay *disp, PlayerInfo *friend, int row);
void GtsNegotiationDisplay_MoveFriendIcon(GtsNegotiationDisplay *disp, int row, int y);
// Move the icons a row up or down, the new person's taking the free row
void GtsNegotiationDisplay_ShiftFriendIconsUp(GtsNegotiationDisplay *disp, PlayerInfo *friend);
void GtsNegotiationDisplay_ShiftFriendIconsDown(GtsNegotiationDisplay *disp, PlayerInfo *friend);
void GtsNegotiationDisplay_SetFriendIcons(GtsNegotiationDisplay *disp, GameData *gameData, int top);
// The scroll bar's knob: puts it where a position of count is, and drags it to y, returning the position there
void GtsNegotiationDisplay_SetKnob(GtsNegotiationDisplay *disp, int pos, int count);
int GtsNegotiationDisplay_DragKnob(GtsNegotiationDisplay *disp, int y, int count);
// The top screen while it searches, and with the partner found
void GtsNegotiationDisplay_ShowPartner(GtsNegotiationDisplay *disp, int avatar);
void GtsNegotiationDisplay_ShowSearching(GtsNegotiationDisplay *disp);
// Back to the screens of the main menu
void GtsNegotiationDisplay_Reset(GtsNegotiationDisplay *disp);

// gtsnego_message.c
GtsNegotiationMessage *GtsNegotiationMessage_Create(HeapID heapId, u32 bank);
void GtsNegotiationMessage_Update(GtsNegotiationMessage *msg);
void GtsNegotiationMessage_Free(GtsNegotiationMessage *msg);
// Print a message in the top screen's window, four lines or two, and whether it is printed
void GtsNegotiationMessage_Print(GtsNegotiationMessage *msg, u32 messageNumber);
void GtsNegotiationMessage_PrintShort(GtsNegotiationMessage *msg, u32 messageNumber);
BOOL GtsNegotiationMessage_IsDone(GtsNegotiationMessage *msg);
void GtsNegotiationMessage_ClearWindow(GtsNegotiationMessage *msg);
// The heights that the yes/no menu is at
enum {
    GTS_NEGOTIATION_MENU_HIGH,
    GTS_NEGOTIATION_MENU_LOW,
};

// The yes/no menu, at one of two heights
AppTaskMenu *GtsNegotiationMessage_CreateYesNumber(GtsNegotiationMessage *msg, u32 layout);
void GtsNegotiationMessage_UpdateButtons(GtsNegotiationMessage *msg);
// The lower screen's labels
void GtsNegotiationMessage_FreeLabels(GtsNegotiationMessage *msg);
int GtsNegotiationMessage_AddLabel(GtsNegotiationMessage *msg, u32 messageNumber, int x, int y, int width, int bg);
int GtsNegotiationMessage_AddMenuLabel(GtsNegotiationMessage *msg, u32 messageNumber, int x, int y);
void GtsNegotiationMessage_SetLabel(GtsNegotiationMessage *msg, u32 messageNumber, int label);
void GtsNegotiationMessage_QueueLabelsLoad(GtsNegotiationMessage *msg);
void GtsNegotiationMessage_ClearLabels(GtsNegotiationMessage *msg);
// The labels and touch buttons of the main menu and of the search's settings
void GtsNegotiationMessage_ShowMainMenu(GtsNegotiationMessage *msg, ButtonManagerCallback callback, void *work);
void GtsNegotiationMessage_ShowSearchMenu(GtsNegotiationMessage *msg, ButtonManagerCallback callback, void *work,
                                          int level, int myKind, int wantKind);
void GtsNegotiationMessage_SetLevel(GtsNegotiationMessage *msg, int level);
void GtsNegotiationMessage_SetMyKind(GtsNegotiationMessage *msg, int kind);
void GtsNegotiationMessage_SetWantKind(GtsNegotiationMessage *msg, int kind);
void GtsNegotiationMessage_HideMenu(GtsNegotiationMessage *msg);
// A button at the bottom of the lower screen
AppTaskMenuWindow *GtsNegotiationMessage_CreateButton(GtsNegotiationMessage *msg, u32 messageNumber);
void GtsNegotiationMessage_PrintHeading(GtsNegotiationMessage *msg, u32 messageNumber);
void GtsNegotiationMessage_PrintLocation(GtsNegotiationMessage *msg, PlayerInfo *partner);
void GtsNegotiationMessage_ClearLocation(GtsNegotiationMessage *msg);
// The names of the list of people to meet
int GtsNegotiationMessage_PrintFriend(GtsNegotiationMessage *msg, PlayerInfo *friend, int row);
void GtsNegotiationMessage_ShowFriendList(GtsNegotiationMessage *msg, GameData *gameData);
void GtsNegotiationMessage_PrintLastFriend(GtsNegotiationMessage *msg, GameData *gameData, int index);
void GtsNegotiationMessage_ShiftFriendsUp(GtsNegotiationMessage *msg);
void GtsNegotiationMessage_PrintFriends(GtsNegotiationMessage *msg, GameData *gameData, int top);
void GtsNegotiationMessage_PrintFirstFriend(GtsNegotiationMessage *msg, GameData *gameData, int index);
void GtsNegotiationMessage_ShiftFriendsDown(GtsNegotiationMessage *msg);
// The menu that confirms the person to meet
AppTaskMenu *GtsNegotiationMessage_CreateConfirm(GtsNegotiationMessage *msg, u32 layout);
void GtsNegotiationMessage_FreeMenu(AppTaskMenu *menu);
// The partner's greeting
void GtsNegotiationMessage_CreateEasyChatDraw(GtsNegotiationMessage *msg, GtsNegotiationDisplay *disp);
void GtsNegotiationMessage_FreeEasyChatDraw(GtsNegotiationMessage *msg);
void GtsNegotiationMessage_PrintPhrase(GtsNegotiationMessage *msg, EasyChatData *phrase);
void GtsNegotiationMessage_PrintTitle(GtsNegotiationMessage *msg, u32 messageNumber);
// The search's cancel button
void GtsNegotiationMessage_CreateCancelButton(GtsNegotiationMessage *msg, ButtonManagerCallback callback, void *work);
void GtsNegotiationMessage_PressCancelButton(GtsNegotiationMessage *msg);
void GtsNegotiationMessage_FreeCancelButton(GtsNegotiationMessage *msg);
BOOL GtsNegotiationMessage_IsCancelPressDone(GtsNegotiationMessage *msg);
void GtsNegotiationMessage_PrintTradeCount(GtsNegotiationMessage *msg, u32 messageNumber, int count);
void GtsNegotiationMessage_PrintPartnerName(GtsNegotiationMessage *msg, PlayerInfo *partner);
// The partner found, on the top screen: name, trades, place
void GtsNegotiationMessage_ShowPartner(GtsNegotiationMessage *msg, PlayerInfo *partner, int count);
void GtsNegotiationMessage_Reset(GtsNegotiationMessage *msg);

#endif // POKEBW2_COMMUNICATION_GTS_GTS_NEGOTIATION_LOCAL_H
