#ifndef POKEBW2_APP_POKEDEX_POKEDEX_SEARCH_MAIN_H
#define POKEBW2_APP_POKEDEX_POKEDEX_SEARCH_MAIN_H

#include "types.h"
#include "app/pokedex/pokedex_search.h"
#include "app/pokedex/pokedex_search_engine.h"
#include "app/ui/ui_frame_list.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_string_buffer.h"
#include "struct_decls.h"
#include "system/ui/ui_print_system.h"

// pokedex_search_main.c: the Pokédex's search screen: its work, its BGs and graphics, its fades and the frame of the
// touch bar that slides in. The names are ours

// Not from swan: the search screen's heap
#define HEAPID_POKEDEX_SEARCH 0x7b

#define POKEDEX_SEARCH_NONE 0xff

#define POKEDEX_SEARCH_SHAPE_COUNT 14
#define POKEDEX_SEARCH_TYPE_COUNT 17

// The actors
enum {
    POKEDEX_SEARCH_OBJ_SCROLL_BAR,
    POKEDEX_SEARCH_OBJ_SCROLL_RAIL,
    POKEDEX_SEARCH_OBJ_RETURN,
    POKEDEX_SEARCH_OBJ_EXIT,
    POKEDEX_SEARCH_OBJ_SHORTCUT,
    POKEDEX_SEARCH_OBJ_PAGE_DOWN,
    POKEDEX_SEARCH_OBJ_PAGE_UP,
    POKEDEX_SEARCH_OBJ_SHAPE,
    POKEDEX_SEARCH_OBJ_LOADING_BAR,
    // The marks of the list's chosen items: two on the first BG's rows, and two on the second's, with their windows
    POKEDEX_SEARCH_OBJ_MARK,
    POKEDEX_SEARCH_OBJ_MARK_SUB = POKEDEX_SEARCH_OBJ_MARK + 2,
    POKEDEX_SEARCH_OBJ_MARK_WINDOW = POKEDEX_SEARCH_OBJ_MARK_SUB + 2,
    // The icons of the shapes, in the same three kinds
    POKEDEX_SEARCH_OBJ_SHAPE_ICON = POKEDEX_SEARCH_OBJ_MARK_WINDOW + 2,
    POKEDEX_SEARCH_OBJ_SHAPE_ICON_SUB = POKEDEX_SEARCH_OBJ_SHAPE_ICON + POKEDEX_SEARCH_SHAPE_COUNT,
    POKEDEX_SEARCH_OBJ_SHAPE_ICON_WINDOW = POKEDEX_SEARCH_OBJ_SHAPE_ICON_SUB + POKEDEX_SEARCH_SHAPE_COUNT,
    POKEDEX_SEARCH_OBJ_COUNT = POKEDEX_SEARCH_OBJ_SHAPE_ICON_WINDOW + POKEDEX_SEARCH_SHAPE_COUNT,
};

#define POKEDEX_SEARCH_CHAR_RESOURCE_COUNT 6
#define POKEDEX_SEARCH_PALETTE_RESOURCE_COUNT 6
#define POKEDEX_SEARCH_CELL_RESOURCE_COUNT 4

// The windows
enum {
    POKEDEX_SEARCH_WINDOW_MODE,
    POKEDEX_SEARCH_WINDOW_INFO,
    POKEDEX_SEARCH_WINDOW_ORDER_LABEL,
    POKEDEX_SEARCH_WINDOW_INITIAL_LABEL,
    POKEDEX_SEARCH_WINDOW_TYPE_LABEL,
    POKEDEX_SEARCH_WINDOW_COLOR_LABEL,
    POKEDEX_SEARCH_WINDOW_SHAPE_LABEL,
    POKEDEX_SEARCH_WINDOW_ORDER,
    POKEDEX_SEARCH_WINDOW_INITIAL,
    POKEDEX_SEARCH_WINDOW_TYPE,
    POKEDEX_SEARCH_WINDOW_COLOR,
    POKEDEX_SEARCH_WINDOW_START,
    // On the top screen while a list is open: the criterion's name and its values
    POKEDEX_SEARCH_WINDOW_TOP_LABEL,
    POKEDEX_SEARCH_WINDOW_TOP_VALUE,
    POKEDEX_SEARCH_WINDOW_TOP_VALUE2,
    POKEDEX_SEARCH_WINDOW_MESSAGE,
    POKEDEX_SEARCH_WIN_COUNT,
};

// The pages: the main page's is POKEDEX_SEARCH_NONE before the first, else the criterion it came back from
enum {
    POKEDEX_SEARCH_PAGE_ORDER,
    POKEDEX_SEARCH_PAGE_INITIAL,
    POKEDEX_SEARCH_PAGE_TYPE,
    POKEDEX_SEARCH_PAGE_COLOR,
    POKEDEX_SEARCH_PAGE_SHAPE,
};

// What the VBlank task does with the BGs of the lists (bgRequest)
enum {
    POKEDEX_SEARCH_BG_REQUEST_NONE,
    POKEDEX_SEARCH_BG_REQUEST_ON,
    POKEDEX_SEARCH_BG_REQUEST_OFF,
};

#define POKEDEX_SEARCH_ITEM_NAME_COUNT 50

// The work, 0x2d4 bytes
typedef struct {
    PokedexSearchParam *param;
    TCB *vblankTask;
    TCB *hblankTask;
    PaletteFade *paletteFade;
    int seq;
    int subSequence;
    // The sequences after the page's end or the list's scroll, and after a button's animation
    int nextSequence;
    int buttonNextSequence;
    BGWindowFrame *bgWindowFrame;
    CellActorUnit *actorUnit;
    CellActor *actors[POKEDEX_SEARCH_OBJ_COUNT];
    u32 charResource[POKEDEX_SEARCH_CHAR_RESOURCE_COUNT];
    u32 paletteResource[POKEDEX_SEARCH_PALETTE_RESOURCE_COUNT];
    u32 cellResource[POKEDEX_SEARCH_CELL_RESOURCE_COUNT];
    PrintWindow windows[POKEDEX_SEARCH_WIN_COUNT];
    Font *font;
    MessageData *messageData;
    WordSet *wordSet;
    StringBuf *stringBuffer;
    PrintQueue *printQueue;
    FrameList *frameList;
    StringBuf *itemNames[POKEDEX_SEARCH_ITEM_NAME_COUNT];
    u32 listRows;
    CursorMove *cursorMove;
    BlinkPaletteAnim *blinkAnim;
    u8 bgRequest;
    u8 page;
    u8 initSequence;
    u8 timer;
    // The screen of the search's progress bar
    u16 *loadingScreen;
    // A button's animation: of the cursor's palette (0) or of an actor (1), which one, and its progress
    u8 buttonIsActor;
    u8 buttonId;
    u8 buttonSequence;
    u8 buttonTimer;
    int scrollTimer;
    // The touch bar's slide: the pixels left and the pixels a frame
    u16 frameMoveLeft;
    s16 frameMoveSpeed;
    PokedexSearchEngine *engine;
    BOOL searchDone;
} PokedexSearchWork;

void PokedexSearchMain_InitVBlank(PokedexSearchWork *work);
void PokedexSearchMain_ExitVBlank(PokedexSearchWork *work);
void PokedexSearchMain_InitHBlank(PokedexSearchWork *work);
void PokedexSearchMain_ExitHBlank(PokedexSearchWork *work);
void PokedexSearchMain_InitVRAM(void);
const BGSystemVRAMConfig *PokedexSearchMain_GetVRAMConfig(void);
void PokedexSearchMain_InitBG(void);
void PokedexSearchMain_ExitBG(void);
// Put the main page's frame over its text, or a list's text over its frame
void PokedexSearchMain_SetMainBGPriority(void);
void PokedexSearchMain_SetListBGPriority(void);
void PokedexSearchMain_LoadGraphics(void);
void PokedexSearchMain_InitPaletteFade(PokedexSearchWork *work);
void PokedexSearchMain_ExitPaletteFade(PokedexSearchWork *work);
void PokedexSearchMain_StartFade(PokedexSearchWork *work, u8 start, u8 end);
void PokedexSearchMain_SetBlend(BOOL enabled);
void PokedexSearchMain_InitWindow(void);
void PokedexSearchMain_ExitWindow(void);
void PokedexSearchMain_InitMessage(PokedexSearchWork *work);
void PokedexSearchMain_ExitMessage(PokedexSearchWork *work);
void PokedexSearchMain_InitBlinkAnim(PokedexSearchWork *work);
void PokedexSearchMain_ExitBlinkAnim(PokedexSearchWork *work);
void PokedexSearchMain_InitBGWindowFrame(PokedexSearchWork *work);
void PokedexSearchMain_ExitBGWindowFrame(PokedexSearchWork *work);
void PokedexSearchMain_LoadMainScreen(PokedexSearchWork *work);
void PokedexSearchMain_LoadOrderScreen(PokedexSearchWork *work);
void PokedexSearchMain_LoadInitialScreen(PokedexSearchWork *work);
void PokedexSearchMain_LoadTypeScreen(PokedexSearchWork *work);
void PokedexSearchMain_LoadColorScreen(PokedexSearchWork *work);
void PokedexSearchMain_LoadShapeScreen(PokedexSearchWork *work);
void PokedexSearchMain_LoadLoadingScreen(PokedexSearchWork *work);
void PokedexSearchMain_FreeLoadingScreen(PokedexSearchWork *work);
// Show and hide the search's progress bar and its message
void PokedexSearchMain_ShowLoading(PokedexSearchWork *work);
void PokedexSearchMain_HideLoading(PokedexSearchWork *work);
void PokedexSearchMain_RequestBGOn(PokedexSearchWork *work);
// Hides the page's BGs and clears their screens
void PokedexSearchMain_ClearPage(PokedexSearchWork *work);
// The touch bar and its buttons, below the screen at first, slide by speed pixels a frame
void PokedexSearchMain_InitFramePosition(PokedexSearchWork *work);
void PokedexSearchMain_StartFrameMove(PokedexSearchWork *work, s16 speed);
BOOL PokedexSearchMain_UpdateFrameMove(PokedexSearchWork *work);
// A type from its position in the list, its position, and the message of the type at a position or of a type
u32 PokedexSearchMain_ListPositionToType(PokedexSearchWork *work, u32 pos);
u32 PokedexSearchMain_TypeToListPosition(PokedexSearchWork *work, u32 type);
u32 PokedexSearchMain_GetListPositionTypeMessage(PokedexSearchWork *work, u32 pos);
u32 PokedexSearchMain_GetTypeMessage(PokedexSearchWork *work, u32 type);
// The criteria's shape is its position in the list while the screen runs
void PokedexSearchMain_ShapeToListPosition(PokedexSearchWork *work);
void PokedexSearchMain_ListPositionToShape(PokedexSearchWork *work);

#endif // POKEBW2_APP_POKEDEX_POKEDEX_SEARCH_MAIN_H
