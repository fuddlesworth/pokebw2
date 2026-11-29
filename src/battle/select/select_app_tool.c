// The ROM names this file b_app_tool.c.
#include "types.h"
#include "battle/select/select_app_tool.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "system/ui/ui_cursor_move.h"
#include "system/ui/ui_print_system.h"

BattleAppCursor *BattleAppCursor_Create(HeapID heapId) {
    BattleAppCursor *cursor = GFL_HeapAllocate(heapId, sizeof(BattleAppCursor), FALSE, "b_app_tool.c", 43);
    cursor->heapId = heapId;
    cursor->visible = TRUE;
    return cursor;
}

void BattleAppCursor_Delete(BattleAppCursor *cursor) {
    GFL_HeapFree(cursor);
}

void BattleAppCursor_CreateActors(BattleAppCursor *cursor, CellActorUnit *unit, u32 chars, u32 palette, u32 cellAnims) {
    CellActorSetup setup;
    u32 i;

    setup.x = 0;
    setup.y = 0;
    setup.priority = 0;
    setup.bgPriority = 1;
    for (i = 0; i < 4; i++) {
        setup.sequence = i;
        cursor->corners[i] = CellActor_Create(unit, chars, palette, cellAnims, &setup, 1, cursor->heapId);
        CellActor_SetPalette(cursor->corners[i], 0, 1);
        CellActor_SetAutoAnim(cursor->corners[i], TRUE);
    }
}

void BattleAppCursor_DeleteActors(BattleAppCursor *cursor) {
    u32 i;

    for (i = 0; i < 4; i++) {
        CellActor_Delete(cursor->corners[i]);
    }
}

void BattleAppCursor_SetVisible(BattleAppCursor *cursor, BOOL visible) {
    u32 i;

    if (cursor->visible == visible) {
        return;
    }
    for (i = 0; i < 4; i++) {
        CellActor_SetVisible(cursor->corners[i], visible);
    }
    cursor->visible = visible;
}

void BattleAppCursor_SetPosition(BattleAppCursor *cursor, const CursorMoveData *pos) {
    CellActorPosition actorPosition;
    u8 halfWidth = pos->width / 2;
    u8 halfHeight = pos->height / 2;

    actorPosition.x = pos->x - halfWidth;
    actorPosition.y = pos->y - halfHeight;
    CellActor_SetSurfacePosition(cursor->corners[0], &actorPosition, 1);
    actorPosition.x = pos->x - halfWidth;
    actorPosition.y = pos->y + halfHeight;
    CellActor_SetSurfacePosition(cursor->corners[1], &actorPosition, 1);
    actorPosition.x = pos->x + halfWidth;
    actorPosition.y = pos->y - halfHeight;
    CellActor_SetSurfacePosition(cursor->corners[2], &actorPosition, 1);
    actorPosition.x = pos->x + halfWidth;
    actorPosition.y = pos->y + halfHeight;
    CellActor_SetSurfacePosition(cursor->corners[3], &actorPosition, 1);
}

void BattleAppTool_QueueWindowScreen(PrintWindow *printWindow) {
    BmpWindow_FlushMap(printWindow->window);
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(printWindow->window));
}

void BattleAppTool_QueueWindowScreens(PrintWindow *printWindows, const u8 *list) {
    u32 i;

    i = 0;
    while (TRUE) {
        if (list[i] == BATTLE_APP_TOOL_WINDOW_LIST_END) {
            break;
        }
        BattleAppTool_QueueWindowScreen(&printWindows[list[i]]);
        i++;
    }
}

void BattleAppTool_FlushPrintWindows(PrintWindow *printWindows, PrintQueue *queue, u32 count) {
    u32 i;

    PrintQueue_Main(queue);
    for (i = 0; i < count; i++) {
        PrintWindow_Flush(&printWindows[i], queue);
    }
}
