#ifndef POKEBW2_APP_MYSTERY_GIFT_MYSTERY_GIFT_MYSTERY_UTIL_H
#define POKEBW2_APP_MYSTERY_GIFT_MYSTERY_GIFT_MYSTERY_UTIL_H

// Mystery Gift's windows, menus and sequences (ov197, mystery_util.c). Our names; swan has none for this overlay

#include "types.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"
#include "system/ui/ui_print_system.h"

// A step of a sequence, called each frame with the sequence's state and work
typedef void (*MysterySequenceFunction)(MysterySequence *seq, u32 *state, void *work);

// Results of the two-option confirmation menus. Other menus use their own entries.
enum {
    MYSTERY_CONFIRM_YES = 0,
    MYSTERY_CONFIRM_NUMBER = 1,
    MYSTERY_CONFIRM_COUNT = 2,
};

// The last position of the four-entry lists, which goes back or leaves
#define MYSTERY_LIST_BACK 3

// The answers of the menus' updates while they wait
#define MYSTERY_MENU_NONE ((u32) - 1)
#define MYSTERY_MENU_CANCEL ((u32) - 2)

typedef struct {
    MessageData *messageData;
    Font *font;
    PrintQueue *queue;
    u32 messageIds[3];
    u32 count;
    u16 bg;
    u16 palette;
    u16 framePalette;
    u16 frameChar;
} MysteryYesNoSetup;

// A window of MysteryTextWindow, which prints a message or a string
typedef struct {
    u8 x;
    u8 y;
    u8 width;
    u8 height;
    u32 messageId;
    // Printed instead of the message when not NULL
    StringBuf *str;
    u32 align;
    s16 textX;
    s16 textY;
    u16 color;
} MysteryTextWindowEntry;

// A change of a MysteryTextWindow's window, which MysteryTextWindowCopy_Print makes when update is set
typedef struct {
    BOOL update;
    u32 messageId;
    StringBuf *str;
    u32 align;
    s16 textX;
    s16 textY;
    u16 color;
} MysteryTextWindowUpdate;

// The list menu of MysteryList: items are messages, or strings when msgData is NULL
typedef struct {
    MessageData *messageData;
    Font *font;
    PrintQueue *queue;
    CellActor *cursor;
    u32 items[4];
    u32 count;
    u16 bg;
    u16 palette;
    u16 unk28;
    // The BG palette whose colors 10 to 13 gray out disabled items
    u16 bgPalette;
    s16 offsetY;
    s16 offsetX;
    u16 cursorSequence;
    // Called when the cursor moves, with work
    void (*onMove)(void *work);
    void *work;
    // Where the cursor is kept
    u32 *cursorPos;
} MysteryListSetup;

// How a message window prints: all at once, a character at a time waiting for a key at the end, or all at once
// with the wait icon
enum {
    MYSTERY_PRINT_QUEUE,
    MYSTERY_PRINT_STREAM,
    MYSTERY_PRINT_WAIT_ICON,
    MYSTERY_PRINT_NONE,
};

MysteryMessageWindow *MysteryMessageWindow_Create(u16 bg, u8 palette, PrintQueue *queue, Font *font, HeapID heapId);
// A message window of one line, which waits for a key after its stream
MysteryMessageWindow *MysteryMessageWindow_CreateSmall(u16 bg, u8 palette, PrintQueue *queue, Font *font,
                                                       HeapID heapId);
void MysteryMessageWindow_Delete(MysteryMessageWindow *win);
void MysteryMessageWindow_Update(MysteryMessageWindow *win);
// mode is a MYSTERY_PRINT_*
void MysteryMessageWindow_Print(MysteryMessageWindow *win, MessageData *messageData, u32 messageId, u32 mode);
BOOL MysteryMessageWindow_IsDone(MysteryMessageWindow *win);
void MysteryMessageWindow_DrawFrame(MysteryMessageWindow *win, u16 frameChar, u8 framePalette);

MysteryYesNumber *MysteryYesNo_Create(const MysteryYesNoSetup *setup, HeapID heapId);
void MysteryYesNo_Delete(MysteryYesNumber *menu);
u32 MysteryYesNo_Update(MysteryYesNumber *menu);

// A window that prints one string, the line of a MysteryTextWindow
MysteryTextLine *MysteryTextLine_Create(BOOL deferFlush, u16 bg, u8 x, u8 y, u8 width, u8 height, u8 palette,
                                        PrintQueue *queue, HeapID heapId);
void MysteryTextLine_Delete(MysteryTextLine *line);
void MysteryTextLine_PrintString(MysteryTextLine *line, const StringBuf *str, Font *font);
void MysteryTextLine_SetColor(MysteryTextLine *line, u16 color);
void MysteryTextLine_SetPosition(MysteryTextLine *line, s32 x, s32 y, u32 align);
BOOL MysteryTextLine_Update(MysteryTextLine *line);

MysteryTextWindow *MysteryTextWindow_Create(BOOL deferFlush, const MysteryTextWindowEntry *entries, u32 count, u16 bg,
                                            u8 palette, PrintQueue *queue, MessageData *messageData, Font *font,
                                            HeapID heapId);
void MysteryTextWindow_Delete(MysteryTextWindow *win);
void MysteryTextWindow_Clear(MysteryTextWindow *win);
BOOL MysteryTextWindow_Update(MysteryTextWindow *win);
void MysteryTextWindow_ClearLine(MysteryTextWindow *win, u32 index);
void MysteryTextWindow_Flush(MysteryTextWindow *win);
MysteryTextWindowCopy *MysteryTextWindowCopy_Create(MysteryTextWindow *textWindow, HeapID heapId);
void MysteryTextWindowCopy_Delete(MysteryTextWindowCopy *copy);
void MysteryTextWindowCopy_Print(MysteryTextWindowCopy *copy, const MysteryTextWindowUpdate *updates,
                                 PrintQueue *queue);
void MysteryTextWindowCopy_Apply(MysteryTextWindowCopy *copy);

MysteryList *MysteryList_Create(const MysteryListSetup *setup, HeapID heapId);
void MysteryList_Delete(MysteryList *list);
u32 MysteryList_Update(MysteryList *list);
void MysteryList_UpdatePrint(MysteryList *list);
void MysteryList_SetItemGrayed(MysteryList *list, u32 item, BOOL grayed);

MysterySequence *MysterySequence_Create(void *work, MysterySequenceFunction func, HeapID heapId);
void MysterySequence_Delete(MysterySequence *seq);
void MysterySequence_Main(MysterySequence *seq);
BOOL MysterySequence_IsEnd(MysterySequence *seq);
void MysterySequence_SetNext(MysterySequence *seq, MysterySequenceFunction func);
void MysterySequence_End(MysterySequence *seq);
// Sets the state that MysterySequence_Return goes back to, after a step such as a message
void MysterySequence_SetReturn(MysterySequence *seq, u32 state);
void MysterySequence_Return(MysterySequence *seq);

MysteryOamText *MysteryOamText_Create(const CellActorSetup *setup, u16 width, u16 height, u32 palette, u8 paletteOffset,
                                      u32 surface, BmpOamSystem *bmpOam, PrintQueue *queue, HeapID heapId);
void MysteryOamText_Delete(MysteryOamText *oamText);
void MysteryOamText_Clear(MysteryOamText *oamText);
void MysteryOamText_Print(MysteryOamText *oamText, MessageData *messageData, u32 messageId, Font *font);
void MysteryOamText_SetColor(MysteryOamText *oamText, u16 color);
void MysteryOamText_SetAlign(MysteryOamText *oamText, s32 x, s32 y, u32 align);
BOOL MysteryOamText_Update(MysteryOamText *oamText);

void MysteryPalette_Blend(u32 type, u16 *dest, u16 angle, u32 palette, const u16 *from, const u16 *to);
void MysteryPalette_BlendOne(u32 type, u16 *dest, u16 angle, u8 palette, u8 index, u16 from, u16 to);

#endif // POKEBW2_APP_MYSTERY_GIFT_MYSTERY_GIFT_MYSTERY_UTIL_H
