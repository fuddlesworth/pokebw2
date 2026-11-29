#ifndef POKEBW2_BATTLE_SELECT_SELECT_APP_TOOL_H
#define POKEBW2_BATTLE_SELECT_SELECT_APP_TOOL_H

#include "types.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"
#include "system/ui/ui_cursor_move.h"
#include "system/ui/ui_print_system.h"

// Tools shared by the battle's menus (b_app_tool.c, overlay 285), which overlays 286 and 287 call: a cursor of four
// corner actors that frames a CursorMove position, and the flushing of PrintWindows. The type names are ours

typedef struct {
    // Top left, bottom left, top right and bottom right
    CellActor *corners[4];
    u16 heapId;
    BOOL visible;
} BattleAppCursor;

// Ends the lists of window indices of BattleAppTool_QueueWindowScreens
#define BATTLE_APP_TOOL_WINDOW_LIST_END 0xff

BattleAppCursor *BattleAppCursor_Create(HeapID heapId);
void BattleAppCursor_Delete(BattleAppCursor *cursor);
// The corners use the animation sequences 0 to 3 of the resources
void BattleAppCursor_CreateActors(BattleAppCursor *cursor, CellActorUnit *unit, u32 chars, u32 palette, u32 cellAnims);
void BattleAppCursor_DeleteActors(BattleAppCursor *cursor);
void BattleAppCursor_SetVisible(BattleAppCursor *cursor, BOOL visible);
// Puts the corners around the position, x and y being its center
void BattleAppCursor_SetPosition(BattleAppCursor *cursor, const CursorMoveData *pos);
// Copies a window's screen at the next VBlank
void BattleAppTool_QueueWindowScreen(PrintWindow *printWindow);
// BattleAppTool_QueueWindowScreen on the windows of a list of indices that ends with BATTLE_APP_TOOL_WINDOW_LIST_END
void BattleAppTool_QueueWindowScreens(PrintWindow *printWindows, const u8 *list);
// Runs the print queue and flushes the count windows that it has printed
void BattleAppTool_FlushPrintWindows(PrintWindow *printWindows, PrintQueue *queue, u32 count);

#endif // POKEBW2_BATTLE_SELECT_SELECT_APP_TOOL_H
