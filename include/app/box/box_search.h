#ifndef POKEBW2_APP_BOX_BOX_SEARCH_H
#define POKEBW2_APP_BOX_BOX_SEARCH_H

#include "types.h"
#include "app/box/box.h"
#include "app/box/box_search_graphic.h"
#include "app/ui/ui_frame_list.h"
#include "app/ui/ui_scene.h"
#include "app/ui/ui_touch_bar.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "struct_decls.h"
#include "system/ui/ui_cursor_move.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"

// The PC box's Pokémon search, a sub proc of the box in the same overlay. The ROM doesn't name its file;
// box_search.c is named after its box_search_graphic.c

typedef struct {
    u32 padding0;
    Box2SystemWork *syswk;
    Box2Param *param;
} BoxSearchParam;

#define BOX_SEARCH_WINDOW_COUNT 17
// The strings of the main menu's buttons, of "none", and two more
#define BOX_SEARCH_STRING_COUNT 9
#define BOX_SEARCH_ACTOR_COUNT 36
// The counts of the Pokémon caught, by group of species
#define BOX_SEARCH_GROUP_COUNT 50

typedef struct {
    HeapID heapId;
    BoxSearchParam *param;
    BoxSearchGraphic *graphic;
    TouchBar *touchBar;
    Font *font;
    PokemonDexSave *pokedex;
    PrintQueue *printQueue;
    MessageData *messageData;
    MessageData *speciesNames;
    MessageData *abilityNames;
    MessageData *abilityInfo;
    MessageData *natureNames;
    WordSet *wordSet;
    StringBuf *stringBuffer;
    StringBuf *strings[BOX_SEARCH_STRING_COUNT];
    BmpWindow *windows[BOX_SEARCH_WINDOW_COUNT];
    PrintWindow printWindows[BOX_SEARCH_WINDOW_COUNT];
    FrameList *list;
    // How many rows of the list show, and how many items it has
    u16 listRows;
    u16 listCount;
    UIObjResource objResource[3];
    CellActor *actors[BOX_SEARCH_ACTOR_COUNT];
    CursorMove *cursorMove;
    // The group of species or abilities chosen by first letter, from 1, and the group within it
    s16 group;
    s16 subGroup;
    // Whether an item of the list was chosen
    BOOL chosen;
    int seq;
    int nextSequence;
    // Where the main menu's cursor is
    u32 menuPosition;
    // The button whose animation plays before nextSequence, or -1 for the touch bar's
    int buttonActor;
    int buttonAnimSequence;
    u32 caughtCounts[BOX_SEARCH_GROUP_COUNT];
} BoxSearchWork;

extern const GameProcFunctions BOX_SEARCH_PROC_FUNCTIONS;

#endif // POKEBW2_APP_BOX_BOX_SEARCH_H
