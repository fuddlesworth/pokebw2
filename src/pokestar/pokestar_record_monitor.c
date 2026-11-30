#include "types.h"
#include "app/ui/ui_frame_list.h"
#include "app/ui/ui_print_message.h"
#include "app/ui/ui_scene.h"
#include "app/ui/ui_touch_bar.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/species.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "pml/pml_pokemon_icon.h"
#include "pml/pml_pokemon_party.h"
#include "pokestar/pokestar_record_monitor.h"
#include "pokestar/pokestar_record_monitor_graphic.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_pokestar.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"
#include "text/system/pokewood_lines.h"

// Pokéstar Studios' record monitor: the list of the movies the player has filmed on the lower screen and, on the
// upper one, the box office record of the movie under the cursor, its cast and its stars. The file has no name
// string; it is named after the overlay's other file, pkwd_record_monitor_graphic.c (a guess)

// The archive's file of the actors' positions, an x and a y each
#define POSITIONS_FILE 43
#define POSITION_COUNT 33
// The first of the positions of the list's marks
#define POSITION_LIST_MARK 17

#define CAST_COUNT 6
#define STAR_COUNT 3
#define WINDOW_MAX 13
#define LOAD_MAX 8
#define LIST_ROWS 7
#define LIST_ROW_HEIGHT 24

#define MOVIE_NONE (-1)
#define ENTRY_MOVIE_NONE 0xff
#define MODE_END (-1)

#define SCORE_MAX 9999
#define SCORE_MIN (-9998)

// What ends the tables of loads, of windows and of labels
#define LOAD_END 0xff
#define WINDOW_END 0xff
#define LABEL_END 0xffff

// The steps of the process
enum {
    MAIN_STEP_WAIT_FADE_IN,
    MAIN_STEP_WAIT_END,
    MAIN_STEP_FADE_OUT,
    MAIN_STEP_WAIT_FADE_OUT,
};

// What the list's input was: nothing, a move of the cursor, or a pick
enum {
    INPUT_NONE,
    INPUT_MOVE,
    INPUT_DECIDE,
};

// The groups of cell actors
enum {
    // The return button and the arrows of the list
    ACTOR_GROUP_BUTTON,
    ACTOR_GROUP_ICON,
    // The scroll bar and the marks of the list's rows
    ACTOR_GROUP_LIST,
    ACTOR_GROUP_MARK,
};

enum {
    BUTTON_RETURN,
    BUTTON_UP,
    BUTTON_DOWN,
    BUTTON_COUNT,
};

enum {
    LIST_ACTOR_BAR,
    // The marks of the rows shown, and of the row before them and the one after them
    LIST_ACTOR_MARK,
    LIST_MARK_COUNT = LIST_ROWS + 2,
    LIST_ACTOR_COUNT = LIST_ACTOR_MARK + LIST_MARK_COUNT,
};

// 1 is MARK_BEST's second half; the cast's and the cover's other marks follow MARK_CAST and MARK_COVER
enum {
    // The two halves of the mark of the highest grossing movie
    MARK_BEST,
    MARK_CAST = 2,
    // The three that cover the upper screen while the movie's details are put up
    MARK_COVER = MARK_CAST + CAST_COUNT,
    MARK_STAR = 11,
    MARK_COUNT = MARK_STAR + STAR_COUNT,
};

// The resources of the cell actors
enum {
    RESOURCE_COMMON_PALETTE,
    RESOURCE_COMMON_CHARS,
    RESOURCE_COMMON_CELL,
    RESOURCE_ICON_PALETTE,
    RESOURCE_ICON_CHARS,
    RESOURCE_ICON_CELL = RESOURCE_ICON_CHARS + CAST_COUNT,
    RESOURCE_MARK_PALETTE,
    RESOURCE_MARK_CHARS,
    RESOURCE_MARK_CELL,
    RESOURCE_COUNT,
};

// The screens that the windows are on
enum {
    SCREEN_MAIN,
    SCREEN_SUB,
};

enum {
    WINDOW_HEADING,
    WINDOW_GROSS_LABEL,
    WINDOW_CAST_LABEL,
    WINDOW_TITLE,
    WINDOW_TAGLINE,
    WINDOW_GROSS,
    WINDOW_PLAYER,
};

// The messages of the upper screen
enum {
    MOVIE_MESSAGE_TITLE,
    MOVIE_MESSAGE_TAGLINE_BOY,
    MOVIE_MESSAGE_TAGLINE_GIRL,
    MOVIE_MESSAGE_GROSS,
    MOVIE_MESSAGE_PLAYER,
    MOVIE_MESSAGE_COUNT,
};

// The entries of the label-message table, distinct from the windows they are printed in
enum {
    LABEL_HEADING = 0,
    LABEL_GROSS = 1,
    LABEL_CAST = 2,
};

// The list input's update: unchanged, new details, or a move still in progress
enum {
    REDRAW_NONE = 0,
    REDRAW_DETAILS = 1,
    REDRAW_MOVE = 2,
};

// The rectangle of the return button, distinct from the actor's button index
enum {
    TOUCH_RETURN = 0,
};

// The coordinate axis accepted by CellActor_SetFlip, distinct from ACTOR_FLIP_* flag bits
enum {
    FLIP_AXIS_VERTICAL = 0,
    FLIP_AXIS_HORIZONTAL = 1,
};

// The shared touch-bar animations selected for each button and its input state
enum {
    BUTTON_ANIM_RETURN = TOUCHBAR_SEQUENCE_RETURN,
    BUTTON_ANIM_UP = TOUCHBAR_SEQUENCE_LEFT,
    BUTTON_ANIM_DOWN = TOUCHBAR_SEQUENCE_RIGHT,
    BUTTON_ANIM_RETURN_PRESS = TOUCHBAR_SEQUENCE_RETURN_PRESSED,
    BUTTON_ANIM_UP_PRESS = TOUCHBAR_SEQUENCE_LEFT_PRESSED,
    BUTTON_ANIM_DOWN_PRESS = TOUCHBAR_SEQUENCE_RIGHT_PRESSED,
    BUTTON_ANIM_UP_DISABLED = TOUCHBAR_SEQUENCE_LEFT_INACTIVE,
    BUTTON_ANIM_DOWN_DISABLED = TOUCHBAR_SEQUENCE_RIGHT_INACTIVE,
};

// The record-list bar and marks in the Pokestar animation resource
// 2 is unused
enum {
    LIST_ANIM_BAR = 0,
    LIST_ANIM_NEW = 1,
    LIST_ANIM_NEW_RECORD = 3,
};

// The details' marks, covers and ending stars in the Pokestar animation resource
enum {
    MARK_ANIM_BEST_FIRST = 4,
    MARK_ANIM_BEST_SECOND = 5,
    MARK_ANIM_CAST = 6,
    MARK_ANIM_COVER_FIRST = 7,
    MARK_ANIM_COVER_SECOND = 8,
    MARK_ANIM_COVER_THIRD = 9,
    MARK_ANIM_HIT_ENDING = 10,
    MARK_ANIM_FLOP_ENDING = 11,
    MARK_ANIM_STRANGE_ENDING = 12,
};

// The states of the screen
enum {
    STATE_START = 0,
    STATE_WAIT_FADE_IN = 10,
    STATE_RUN = 100,
    STATE_END = 10000,
};

enum {
    MODE_INIT,
    MODE_MAIN,
    MODE_EXIT,
    MODE_COUNT,
};

// The states of the list
enum {
    LIST_STATE_DRAW = 0,
    LIST_STATE_OPEN_DETAILS = 1,
    LIST_STATE_WAIT_COVER = 2,
    LIST_STATE_CHECK_KEYS = 10,
    LIST_STATE_INPUT = 100,
    LIST_STATE_WAIT_RETURN = 200,
    LIST_STATE_WAIT_DOWN = 210,
    LIST_STATE_WAIT_UP = 220,
    LIST_STATE_WAIT_LIST = 300,
    LIST_STATE_WAIT_ARROW = 305,
    LIST_STATE_WAIT_PRINT = 310,
    LIST_STATE_END = 10000,
};

// What the list's result makes the screen do
enum {
    ACTION_NONE,
    ACTION_MOVE,
    ACTION_DECIDE,
    ACTION_DECIDE_TOUCH,
};

#define FLAG_FADED_IN 0x1
#define FLAG_LIST_READY 0x2
// Moves the BG of the upper screen's frame to the page once the text is printed
#define FLAG_MOVE_BG 0x4
#define FLAG_PAGE_UP 0x10
#define FLAG_PAGE_DOWN 0x20
#define FLAG_CURSOR_MOVED 0x40
#define FLAG_REDRAW 0x100
#define FLAG_LIST_DRAWN 0x1000
#define FLAG_CURSOR_SHOWN 0x2000
#define FLAG_DECIDED 0x10000
#define FLAG_DETAILS_OPEN 0x20000
#define FLAG_SHOW_DETAILS 0x40000

// What the list holds of a movie: a bit for each ending star, followed by its record flags
#define ENTRY_HIT_ENDING 0x1
#define ENTRY_FLOP_ENDING 0x2
#define ENTRY_STRANGE_ENDING 0x4
#define ENTRY_NEW 0x8
#define ENTRY_NEW_RECORD 0x10
#define ENTRY_SEEN 0x20

typedef struct {
    u8 movie;
    u8 series;
    u8 flags;
    u8 padding;
} PokestarRecordMonitorEntry;

// The resources of the cell actors, which the tables give by number
typedef union {
    u32 all[RESOURCE_COUNT];
    struct {
        u32 commonPalette;
        u32 commonChars;
        u32 commonCell;
        u32 iconPalette;
        u32 iconChars[CAST_COUNT];
        u32 iconCell;
        u32 markPalette;
        u32 markChars;
        u32 markCell;
    } of;
} PokestarRecordMonitorResource;

typedef struct {
    u16 heapId;
    PokestarRecordMonitorResource res;
    CellActor *buttons[BUTTON_COUNT];
    CellActor *icons[CAST_COUNT];
    CellActor *listActors[LIST_ACTOR_COUNT];
    CellActor *marks[MARK_COUNT];
    PokestarRecordMonitorGraphic *graphic;
    PokestarRecordMonitorParam *param;
    Font *font;
    PrintQueue *printQueue;
    PrintWindow subWindows[WINDOW_MAX];
    PrintWindow windows[WINDOW_MAX];
    MessageData *messageData;
    WordSet *wordSet;
    FrameList *list;
    s32 state;
    u32 mode;
    s32 listState;
    u32 page;
    s32 nextMode;
    u32 flags;
    // A bit for each window whose screen has been sent
    u32 subWindowsShown;
    u32 windowsShown;
    s32 selected;
    s32 count;
    s32 cursor;
    s32 scroll;
    // Only cleared
    u32 unk1DC;
    // The list's scroll that the marks of its rows were last put for
    s32 markScroll;
    s16 *positions;
    PokestarRecordMonitorEntry entries[POKESTAR_MOVIE_COUNT];
    // Whether each movie is the highest grossing one
    u8 best[POKESTAR_MOVIE_COUNT];
    // Whether the keys have been used, which puts up the details of the movie under the cursor
    BOOL keyMode;
} PokestarRecordMonitorWork;

// A file of the BGs: where it goes, the file, and as in pkwd_count.c the offset and the size
typedef struct {
    u8 target;
    u8 fileId;
    u8 offset;
    u8 size;
} PokestarRecordMonitorLoad;

typedef struct {
    u8 bg;
    u8 x;
    u8 y;
    u8 width;
    u8 height;
    u8 palette;
} PokestarRecordMonitorWindowSetup;

// A message of a page's labels and the window it goes in
typedef struct {
    u16 message;
    u16 window;
} PokestarRecordMonitorLabel;

typedef struct {
    s16 x;
    s16 y;
} PokestarRecordMonitorBGPosition;

// A file of the cell actors' resources and where the work keeps it
typedef struct {
    s16 fileId;
    s16 res;
    u16 offset;
    u16 count;
} PokestarRecordMonitorResourceFile;

typedef struct {
    PokestarRecordMonitorResourceFile palette;
    PokestarRecordMonitorResourceFile chars;
    PokestarRecordMonitorResourceFile cell;
    PokestarRecordMonitorResourceFile anim;
} PokestarRecordMonitorResourceSetup;

#define ACTOR_ANIMATE 0x1
#define ACTOR_FLIP_H 0x2
#define ACTOR_FLIP_V 0x4

#define ACTOR_END 0xff

typedef struct {
    u8 sequence;
    u8 priority;
    u8 bgPriority;
    u8 visible;
    u8 unk4;
    u8 flags;
    u8 position;
    u8 charsResource;
} PokestarRecordMonitorActorSetup;

// A group of cell actors: its resources, how many it has and which of the work's groups it is
typedef struct {
    s16 paletteResource;
    s16 charsResource;
    s16 cellResource;
    s16 count;
    s16 group;
} PokestarRecordMonitorActorGroup;

typedef void (*PokestarRecordMonitorModeFunction)(PokestarRecordMonitorWork *work);

static BOOL PokestarRecordMonitor_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PokestarRecordMonitor_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PokestarRecordMonitor_Main(GameProc *proc, u32 *state, void *param, void *work);
static void PokestarRecordMonitor_Setup(PokestarRecordMonitorWork *work);
static void PokestarRecordMonitor_Update(PokestarRecordMonitorWork *work);
static void PokestarRecordMonitor_Cleanup(PokestarRecordMonitorWork *work);
static void PokestarRecordMonitor_RunState(PokestarRecordMonitorWork *work);
static void PokestarRecordMonitor_RunStateCore(PokestarRecordMonitorWork *work);
static s16 PokestarRecordMonitor_GetPosition(PokestarRecordMonitorWork *work, u32 index);
static void PokestarRecordMonitor_LoadBG(PokestarRecordMonitorWork *work);
static void PokestarRecordMonitor_LoadTouchBarBG(PokestarRecordMonitorWork *work, u32 bg, u32 palette);
static void PokestarRecordMonitor_LoadCommonResource(PokestarRecordMonitorWork *work, u32 vramType);
static void PokestarRecordMonitor_LoadIconResource(PokestarRecordMonitorWork *work);
static void PokestarRecordMonitor_SetIcon(PokestarRecordMonitorWork *work, u32 index, u32 species, u32 sex,
                                          const u32 form);
static void PokestarRecordMonitor_LoadResource(PokestarRecordMonitorWork *work, u32 vramType,
                                               const PokestarRecordMonitorResourceSetup *setup);
static void PokestarRecordMonitor_CreateActors(PokestarRecordMonitorWork *work, u32 surface,
                                               const PokestarRecordMonitorActorSetup *setup,
                                               const PokestarRecordMonitorActorGroup *group);
static void PokestarRecordMonitor_InitActors(PokestarRecordMonitorWork *work);
static void PokestarRecordMonitor_FreeActors(PokestarRecordMonitorWork *work);
static void PokestarRecordMonitor_SetActorSequence(PokestarRecordMonitorWork *work, u32 group, s32 index, u32 sequence);
static void PokestarRecordMonitor_SetActorVisible(PokestarRecordMonitorWork *work, u32 group, s32 index, BOOL visible);
static BOOL PokestarRecordMonitor_IsActorAnimating(PokestarRecordMonitorWork *work, u32 group, s32 index);
static void PokestarRecordMonitor_CreateWindows(PokestarRecordMonitorWork *work, u32 screen, u32 page);
static void PokestarRecordMonitor_FreeWindows(PokestarRecordMonitorWork *work, u32 screen);
static void PokestarRecordMonitor_FlushWindows(PokestarRecordMonitorWork *work);
static void PokestarRecordMonitor_Print(PokestarRecordMonitorWork *work, u32 screen, u32 window, s32 x, s32 y,
                                        StringBuf *stringBuffer, u32 align, u16 color);
static u16 PokestarRecordMonitor_GetAlignedX(PokestarRecordMonitorWork *work, StringBuf *stringBuffer, Font *font,
                                             u32 align, u32 window);
static void PokestarRecordMonitor_FillWindow(PokestarRecordMonitorWork *work, u32 screen, u32 window, u32 color);
static void PokestarRecordMonitor_SetBGPosition(PokestarRecordMonitorWork *work, u32 page);
static void PokestarRecordMonitor_PrintLabels(PokestarRecordMonitorWork *work, u32 screen, u32 page);
static void PokestarRecordMonitor_UpdateBGPosition(PokestarRecordMonitorWork *work);
static void PokestarRecordMonitor_InitMode(PokestarRecordMonitorWork *work);
static void PokestarRecordMonitor_MainMode(PokestarRecordMonitorWork *work);
static void PokestarRecordMonitor_ExitMode(PokestarRecordMonitorWork *work);
static void PokestarRecordMonitor_Input(PokestarRecordMonitorWork *work);
static void PokestarRecordMonitor_PrintMovie(PokestarRecordMonitorWork *work, BOOL movieOnly);
static void PokestarRecordMonitor_SetArrows(PokestarRecordMonitorWork *work, s32 first, s32 last, s32 selected);
static void PokestarRecordMonitor_ShowMovie(PokestarRecordMonitorWork *work);
static void PokestarRecordMonitor_HideActors(PokestarRecordMonitorWork *work, u32 unused);
static BOOL PokestarRecordMonitor_RunMode(PokestarRecordMonitorWork *work);
static void PokestarRecordMonitor_ChangeMode(PokestarRecordMonitorWork *work);
static s32 PokestarRecordMonitor_ReadTouch(PokestarRecordMonitorWork *work, u32 page);
static void PokestarRecordMonitor_LoadMovies(PokestarRecordMonitorWork *work);
static void PokestarRecordMonitor_MarkRecordsSeen(PokestarRecordMonitorWork *work);
static s32 PokestarRecordMonitor_GetMovie(PokestarRecordMonitorWork *work, s32 index);
static void PokestarRecordMonitor_ShowDetails(PokestarRecordMonitorWork *work, BOOL show);
static BOOL PokestarRecordMonitor_CheckKeyMode(PokestarRecordMonitorWork *work);
static void PokestarRecordMonitor_CreateList(PokestarRecordMonitorWork *work);
static u32 PokestarRecordMonitor_UpdateList(PokestarRecordMonitorWork *work);
static u32 PokestarRecordMonitor_HandleListResult(PokestarRecordMonitorWork *work, u32 result);
static void PokestarRecordMonitor_FreeList(PokestarRecordMonitorWork *work);
static void PokestarRecordMonitor_ClearList(PokestarRecordMonitorWork *work);
static void PokestarRecordMonitor_StoreListPosition(PokestarRecordMonitorWork *work);
static void PokestarRecordMonitor_PrintListItem(void *work, u32 index, PrintWindow *window, s16 y, BOOL firstBG);
static void PokestarRecordMonitor_OnListSelect(void *work, u32 index, BOOL moved);
static void PokestarRecordMonitor_OnListScroll(void *work, s16 delta);
static void PokestarRecordMonitor_PrintItem(PokestarRecordMonitorWork *work, u32 index, PrintWindow *window,
                                            MessageData *messageData);
static void PokestarRecordMonitor_PrintCentered(PokestarRecordMonitorWork *work, PrintWindow *window, PrintQueue *queue,
                                                MessageData *messageData, u32 message, u16 color, s32 y);
static void PokestarRecordMonitor_PrintTitle(PokestarRecordMonitorWork *work, PrintWindow *window, PrintQueue *queue,
                                             MessageData *messageData, u32 message);
static void PokestarRecordMonitor_ShowScrollBar(PokestarRecordMonitorWork *work);
static void PokestarRecordMonitor_UpdateScrollBar(PokestarRecordMonitorWork *work);
static void PokestarRecordMonitor_UpdateListMarks(PokestarRecordMonitorWork *work, BOOL reset);
static void PokestarRecordMonitor_MoveListMarks(PokestarRecordMonitorWork *work, s16 delta);
static void PokestarRecordMonitor_SetStar(PokestarRecordMonitorWork *work, BOOL visible, s32 sequence, s32 star);
static void PokestarRecordMonitor_HideDetails(PokestarRecordMonitorWork *work);
static void PokestarRecordMonitor_Dummy(PokestarRecordMonitorWork *work);

static const s16 sPokestarRecordMonitorLabelMessages[] = {
    PokewoodLines_Text_HighestGrossingFilm,
    PokewoodLines_Text_RecordBoxOfficeGross,
    PokewoodLines_Text_Featuring_2,
    PokewoodLines_Text_Empty_3,
};

static const PokestarRecordMonitorActorGroup sPokestarRecordMonitorButtonGroup = {
    RESOURCE_COMMON_PALETTE, RESOURCE_COMMON_CHARS, RESOURCE_COMMON_CELL, BUTTON_COUNT, ACTOR_GROUP_BUTTON,
};

static const PokestarRecordMonitorActorGroup sPokestarRecordMonitorListGroup = {
    RESOURCE_MARK_PALETTE, RESOURCE_MARK_CHARS, RESOURCE_MARK_CELL, LIST_ACTOR_COUNT, ACTOR_GROUP_LIST,
};

// The messages of the upper screen: the first of the titles, of the taglines for a boy and for a girl, the gross and
// the player's name. The reads are folded, so the table is only in the ROM's data, as in pkwd_selectscreen.c
static const u16 sPokestarRecordMonitorMovieMessages[MOVIE_MESSAGE_COUNT] = {
    PokewoodLines_Text_BrycenMan, PokewoodLines_Text_KidVsBrycenMan, PokewoodLines_Text_GirlVsBrycenMan,
    PokewoodLines_Text_Billion,   PokewoodLines_Text_Empty_13,
};

static const PokestarRecordMonitorActorGroup sPokestarRecordMonitorIconGroup = {
    RESOURCE_ICON_PALETTE, 0, RESOURCE_ICON_CELL, CAST_COUNT, ACTOR_GROUP_ICON,
};

static const PokestarRecordMonitorActorGroup sPokestarRecordMonitorMarkGroup = {
    RESOURCE_MARK_PALETTE, RESOURCE_MARK_CHARS, RESOURCE_MARK_CELL, MARK_COUNT, ACTOR_GROUP_MARK,
};

// The return button
static const TouchRect sPokestarRecordMonitorTouchRects[] = {
    { 168, 184, 232, 248 },
    { TOUCH_RECT_END, 0, 0, 0 },
};

// Where the BG of the upper screen's frame is for each page
static const PokestarRecordMonitorBGPosition sPokestarRecordMonitorBGPosition[] = {
    { 0, 192 },
    { 256, 0 },
    { 0, 0 },
};

static const PokestarRecordMonitorLoad sPokestarRecordMonitorChars[] = {
    { 1, 22, 0, 0 },
    { 7, 24, 0, 0 },
    { LOAD_END, 0, 0, 0 },
};

static const PokestarRecordMonitorLoad sPokestarRecordMonitorPalettes[] = {
    { 0, 3, 0, 0 },
    { 4, 5, 6, 2 },
    { LOAD_END, 0, 0, 0 },
};

static const PokestarRecordMonitorWindowSetup sPokestarRecordMonitorSubWindows[] = {
    { 4, 2, 1, 28, 4, 10 },
    { WINDOW_END, 0, 0, 0, 0, 0 },
};

// The windows of the upper screen's pages
static const PokestarRecordMonitorWindowSetup *sPokestarRecordMonitorSubWindowPages[] = {
    sPokestarRecordMonitorSubWindows
};

static const TouchRect *sPokestarRecordMonitorTouchRectPages[] = { sPokestarRecordMonitorTouchRects };

static const FrameListCallbacks sPokestarRecordMonitorListCallbacks = {
    PokestarRecordMonitor_PrintListItem,
    PokestarRecordMonitor_OnListSelect,
    PokestarRecordMonitor_OnListScroll,
};

static const PokestarRecordMonitorLabel sPokestarRecordMonitorLabels[] = {
    { LABEL_HEADING, WINDOW_HEADING },
    { LABEL_GROSS, WINDOW_GROSS_LABEL },
    { LABEL_CAST, WINDOW_CAST_LABEL },
    { LABEL_END, 0 },
};

static const PokestarRecordMonitorLabel *sPokestarRecordMonitorLabelPages[] = { sPokestarRecordMonitorLabels };

static PokestarRecordMonitorModeFunction sPokestarRecordMonitorModes[MODE_COUNT] = {
    PokestarRecordMonitor_InitMode,
    PokestarRecordMonitor_MainMode,
    PokestarRecordMonitor_ExitMode,
};

static const PokestarRecordMonitorLoad sPokestarRecordMonitorScreens[] = {
    { 1, 33, 0, 0 }, { 2, 34, 0, 0 }, { 3, 35, 0, 0 }, { 7, 37, 0, 0 }, { LOAD_END, 0, 0, 0 },
};

static const PokestarRecordMonitorActorSetup sPokestarRecordMonitorButtonActors[] = {
    { BUTTON_ANIM_RETURN, 48, 1, 1, 0, ACTOR_ANIMATE, 3, RESOURCE_COMMON_CHARS },
    { BUTTON_ANIM_UP, 48, 1, 1, 0, ACTOR_ANIMATE, 0, RESOURCE_COMMON_CHARS },
    { BUTTON_ANIM_DOWN, 48, 1, 1, 0, ACTOR_ANIMATE, 1, RESOURCE_COMMON_CHARS },
    { ACTOR_END, 0, 0, 0, 0, 0, 0, 0 },
};

static const PokestarRecordMonitorResourceSetup sPokestarRecordMonitorMarkResource = {
    { 2, RESOURCE_MARK_PALETTE, 0x100, 6 },
    { 21, RESOURCE_MARK_CHARS, 0, 0 },
    { 27, RESOURCE_MARK_CELL, 0, 0 },
    { 39, -1, 0, 0 },
};

static const u8 sPokestarRecordMonitorSeries[POKESTAR_MOVIE_TABLE_COUNT] = {
    0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2,
    2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 0, 0,
};

static const PokestarRecordMonitorWindowSetup sPokestarRecordMonitorWindows[] = {
    { 0, 2, 1, 27, 2, 1 },  { 0, 2, 11, 28, 2, 2 },  { 0, 2, 17, 18, 2, 3 },   { 0, 3, 4, 27, 2, 10 },
    { 0, 3, 6, 27, 4, 10 }, { 0, 9, 14, 21, 2, 10 }, { 0, 20, 17, 10, 2, 10 }, { WINDOW_END, 0, 0, 0, 0, 0 },
};

static const PokestarRecordMonitorActorSetup sPokestarRecordMonitorIconActors[] = {
    { 1, 40, 1, 0, 0, 0, 4, RESOURCE_ICON_CHARS + 0 },
    { 1, 40, 1, 0, 0, 0, 5, RESOURCE_ICON_CHARS + 1 },
    { 1, 40, 1, 0, 0, 0, 6, RESOURCE_ICON_CHARS + 2 },
    { 1, 40, 1, 0, 0, 0, 7, RESOURCE_ICON_CHARS + 3 },
    { 1, 40, 1, 0, 0, 0, 8, RESOURCE_ICON_CHARS + 4 },
    { 1, 40, 1, 0, 0, 0, 9, RESOURCE_ICON_CHARS + 5 },
    { ACTOR_END, 0, 0, 0, 0, 0, 0, 0 },
};

const GameProcFunctions POKESTAR_RECORD_MONITOR_PROC_FUNCTIONS = {
    PokestarRecordMonitor_Init,
    PokestarRecordMonitor_Main,
    PokestarRecordMonitor_Exit,
};

// The list's rows and buttons when it has no more movies than rows, and so no scroll bar
static const FrameListTouch sPokestarRecordMonitorListTouchShort[] = {
    { { 0, 23, 16, 231 }, FRAMELIST_TOUCH_ITEM_DECIDE },    { { 24, 47, 16, 231 }, FRAMELIST_TOUCH_ITEM_DECIDE },
    { { 48, 71, 16, 231 }, FRAMELIST_TOUCH_ITEM_DECIDE },   { { 72, 95, 16, 231 }, FRAMELIST_TOUCH_ITEM_DECIDE },
    { { 96, 119, 16, 231 }, FRAMELIST_TOUCH_ITEM_DECIDE },  { { 120, 143, 16, 231 }, FRAMELIST_TOUCH_ITEM_DECIDE },
    { { 144, 167, 16, 231 }, FRAMELIST_TOUCH_ITEM_DECIDE }, { { 168, 192, 136, 160 }, FRAMELIST_TOUCH_PAGE_UP },
    { { 168, 192, 168, 192 }, FRAMELIST_TOUCH_PAGE_DOWN },  { { TOUCH_RECT_END, 0, 0, 0 }, 0 },
};

static const FrameListTouch sPokestarRecordMonitorListTouch[] = {
    { { 0, 23, 16, 231 }, FRAMELIST_TOUCH_ITEM_DECIDE },
    { { 24, 47, 16, 231 }, FRAMELIST_TOUCH_ITEM_DECIDE },
    { { 48, 71, 16, 231 }, FRAMELIST_TOUCH_ITEM_DECIDE },
    { { 72, 95, 16, 231 }, FRAMELIST_TOUCH_ITEM_DECIDE },
    { { 96, 119, 16, 231 }, FRAMELIST_TOUCH_ITEM_DECIDE },
    { { 120, 143, 16, 231 }, FRAMELIST_TOUCH_ITEM_DECIDE },
    { { 144, 167, 16, 231 }, FRAMELIST_TOUCH_ITEM_DECIDE },
    { { 4, 164, 232, 255 }, FRAMELIST_TOUCH_BAR },
    { { 168, 192, 136, 160 }, FRAMELIST_TOUCH_PAGE_UP },
    { { 168, 192, 168, 192 }, FRAMELIST_TOUCH_PAGE_DOWN },
    { { TOUCH_RECT_END, 0, 0, 0 }, 0 },
};

// The list, which is given its callbacks, the work and the movies when it is created
static const FrameListSetup sPokestarRecordMonitorListSetup = {
    { 6, FRAMELIST_BG_NONE, 2, 0, 28, LIST_ROW_HEIGHT / 8, 2, 0, 26, 3, 0, { 24, 12, 8, 6, 4, 3 }, 1, 8, 0 },
    LIST_ROWS,
    4,
    0,
    LIST_ROWS,
    0,
    sPokestarRecordMonitorListTouch,
    NULL,
    NULL,
};

static const PokestarRecordMonitorActorSetup sPokestarRecordMonitorListActors[] = {
    { LIST_ANIM_BAR, 48, 1, 0, 0, ACTOR_ANIMATE, 16, RESOURCE_MARK_CHARS },
    { LIST_ANIM_NEW, 48, 2, 0, 0, ACTOR_ANIMATE, 17, RESOURCE_MARK_CHARS },
    { LIST_ANIM_NEW, 48, 2, 0, 0, ACTOR_ANIMATE, 18, RESOURCE_MARK_CHARS },
    { LIST_ANIM_NEW, 48, 2, 0, 0, ACTOR_ANIMATE, 19, RESOURCE_MARK_CHARS },
    { LIST_ANIM_NEW, 48, 2, 0, 0, ACTOR_ANIMATE, 20, RESOURCE_MARK_CHARS },
    { LIST_ANIM_NEW, 48, 2, 0, 0, ACTOR_ANIMATE, 21, RESOURCE_MARK_CHARS },
    { LIST_ANIM_NEW, 48, 2, 0, 0, ACTOR_ANIMATE, 22, RESOURCE_MARK_CHARS },
    { LIST_ANIM_NEW, 48, 2, 0, 0, ACTOR_ANIMATE, 23, RESOURCE_MARK_CHARS },
    { LIST_ANIM_NEW, 48, 2, 0, 0, ACTOR_ANIMATE, 24, RESOURCE_MARK_CHARS },
    { LIST_ANIM_NEW, 48, 2, 0, 0, ACTOR_ANIMATE, 25, RESOURCE_MARK_CHARS },
    { ACTOR_END, 0, 0, 0, 0, 0, 0, 0 },
};

static const PokestarRecordMonitorActorSetup sPokestarRecordMonitorMarkActors[] = {
    { MARK_ANIM_BEST_FIRST, 48, 1, 0, 0, ACTOR_ANIMATE, 26, RESOURCE_MARK_CHARS },
    { MARK_ANIM_BEST_SECOND, 48, 0, 0, 0, ACTOR_ANIMATE, 26, RESOURCE_MARK_CHARS },
    { MARK_ANIM_CAST, 48, 0, 0, 0, ACTOR_ANIMATE, 10, RESOURCE_MARK_CHARS },
    { MARK_ANIM_CAST, 48, 0, 0, 0, ACTOR_ANIMATE, 11, RESOURCE_MARK_CHARS },
    { MARK_ANIM_CAST, 48, 0, 0, 0, ACTOR_ANIMATE, 12, RESOURCE_MARK_CHARS },
    { MARK_ANIM_CAST, 48, 0, 0, 0, ACTOR_ANIMATE, 13, RESOURCE_MARK_CHARS },
    { MARK_ANIM_CAST, 48, 0, 0, 0, ACTOR_ANIMATE, 14, RESOURCE_MARK_CHARS },
    { MARK_ANIM_CAST, 48, 0, 0, 0, ACTOR_ANIMATE, 15, RESOURCE_MARK_CHARS },
    { MARK_ANIM_COVER_FIRST, 48, 2, 0, 0, 0, 27, RESOURCE_MARK_CHARS },
    { MARK_ANIM_COVER_SECOND, 48, 2, 0, 0, 0, 28, RESOURCE_MARK_CHARS },
    { MARK_ANIM_COVER_THIRD, 48, 2, 0, 0, 0, 29, RESOURCE_MARK_CHARS },
    { MARK_ANIM_HIT_ENDING, 48, 0, 0, 0, ACTOR_ANIMATE, 30, RESOURCE_MARK_CHARS },
    { MARK_ANIM_FLOP_ENDING, 48, 0, 0, 0, ACTOR_ANIMATE, 31, RESOURCE_MARK_CHARS },
    { MARK_ANIM_STRANGE_ENDING, 48, 0, 0, 0, ACTOR_ANIMATE, 32, RESOURCE_MARK_CHARS },
    { ACTOR_END, 0, 0, 0, 0, 0, 0, 0 },
};

static BOOL PokestarRecordMonitor_Init(GameProc *proc, u32 *state, void *param, void *data) {
    PokestarRecordMonitorWork *work;

    GFL_OvlLoad(OVERLAY_APP_UI);
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_POKESTAR_RECORD_MONITOR, 0x30000);
    work = GFL_ProcInitSubsystem(proc, sizeof(PokestarRecordMonitorWork), HEAPID_POKESTAR_RECORD_MONITOR);
    MI_CpuFill8(work, 0, sizeof(PokestarRecordMonitorWork));
    work->heapId = HEAPID_POKESTAR_RECORD_MONITOR;
    work->param = param;
    work->graphic = PokestarRecordMonitorGraphic_Create(GX_DISP_SELECT_MAIN_SUB, work->heapId);
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, work->heapId);
    work->printQueue = PrintQueue_CreateDefault(work->heapId);
    work->wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
    PokestarRecordMonitor_Setup(work);
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_BLACK, 6, 1, work->heapId);
    return TRUE;
}

static BOOL PokestarRecordMonitor_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    PokestarRecordMonitorWork *work = data;
    HeapID heapId;

    PokestarRecordMonitor_Cleanup(work);
    GFL_WordSetSystemFree(work->wordSet);
    PrintQueue_Free(work->printQueue);
    GFL_FontFree(work->font);
    PokestarRecordMonitorGraphic_Free(work->graphic);
    heapId = work->heapId;
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(heapId);
    GFL_OvlUnload(OVERLAY_APP_UI);
    return TRUE;
}

static BOOL PokestarRecordMonitor_Main(GameProc *proc, u32 *state, void *param, void *data) {
    PokestarRecordMonitorWork *work = data;

    switch (*state) {
    case MAIN_STEP_WAIT_FADE_IN:
        if (GFL_WipeIsFinished()) {
            (*state)++;
            work->flags |= FLAG_FADED_IN;
        }
        break;
    case MAIN_STEP_WAIT_END:
        if (work->state == STATE_END) {
            (*state)++;
        }
        break;
    case MAIN_STEP_FADE_OUT:
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_BLACK, 6, 1, work->heapId);
        (*state)++;
        break;
    case MAIN_STEP_WAIT_FADE_OUT:
        if (GFL_WipeIsFinished()) {
            return TRUE;
        }
        break;
    }
    PokestarRecordMonitor_Update(work);
    PokestarRecordMonitor_FlushWindows(work);
    PokestarRecordMonitorGraphic_Update(work->graphic);
    PokestarRecordMonitorGraphic_Begin3D(work->graphic);
    PokestarRecordMonitorGraphic_End3D(work->graphic);
    return FALSE;
}

static void PokestarRecordMonitor_Setup(PokestarRecordMonitorWork *work) {
    s32 i;
    ArcTool *arc;

    work->state = STATE_START;
    work->mode = MODE_INIT;
    work->listState = LIST_STATE_DRAW;
    work->page = 0;
    work->nextMode = MODE_INIT;
    work->flags = 0;
    work->subWindowsShown = 0;
    work->windowsShown = 0;
    work->selected = 0;
    work->count = 20;
    work->cursor = 0;
    work->scroll = 0;
    work->unk1DC = 0;
    work->markScroll = -1;
    work->list = NULL;
    work->keyMode = FALSE;
    for (i = 0; i < POKESTAR_MOVIE_COUNT; i++) {
        work->entries[i].movie = ENTRY_MOVIE_NONE;
        work->entries[i].series = 0;
        work->entries[i].flags = 0;
        work->best[i] = FALSE;
    }
    for (i = 0; i < WINDOW_MAX; i++) {
        work->subWindows[i].window = NULL;
        work->windows[i].window = NULL;
    }
    work->positions = GFL_ArcSystemReadHeapNew(ARCID_PKWD, POSITIONS_FILE, work->heapId);
    work->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_POKEWOOD_LINES, work->heapId);
    PokestarRecordMonitor_LoadMovies(work);
    PokestarRecordMonitor_GetMovie(work, work->selected);
    PokestarRecordMonitor_LoadBG(work);
    PokestarRecordMonitor_LoadTouchBarBG(work, 5, 8);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_FONT, work->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 6, 4, 10 * 0x20, 0x20, work->heapId);
    GFL_ArcToolFree(arc);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_PKWD, work->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 1, 0, 10 * 0x20, 0x20, work->heapId);
    GFL_ArcToolFree(arc);
    PokestarRecordMonitor_InitActors(work);
    PokestarRecordMonitor_CreateWindows(work, SCREEN_MAIN, 0);
    PokestarRecordMonitor_CreateWindows(work, SCREEN_SUB, 0);
    PokestarRecordMonitor_PrintLabels(work, SCREEN_MAIN, 0);
    PokestarRecordMonitor_PrintMovie(work, FALSE);
    PokestarRecordMonitor_CreateList(work);
    PokestarRecordMonitor_SetArrows(work, 0, work->count - 1, work->selected);
    PokestarRecordMonitor_SetBGPosition(work, 0);
    GFL_BGSystemSetBGEnabled(0, FALSE);
}

static void PokestarRecordMonitor_Update(PokestarRecordMonitorWork *work) {
    PokestarRecordMonitor_RunState(work);
    PokestarRecordMonitor_Dummy(work);
}

static void PokestarRecordMonitor_Cleanup(PokestarRecordMonitorWork *work) {
    PokestarRecordMonitor_MarkRecordsSeen(work);
    GFL_HeapFree(work->positions);
    PokestarRecordMonitor_FreeWindows(work, SCREEN_MAIN);
    PokestarRecordMonitor_FreeWindows(work, SCREEN_SUB);
    if (work->messageData != NULL) {
        GFL_MessageDataFree(work->messageData);
        work->messageData = NULL;
    }
    PokestarRecordMonitor_FreeList(work);
    PokestarRecordMonitor_FreeActors(work);
}

static void PokestarRecordMonitor_RunState(PokestarRecordMonitorWork *work) {
    PokestarRecordMonitor_RunStateCore(work);
}

static void PokestarRecordMonitor_RunStateCore(PokestarRecordMonitorWork *work) {
    switch (work->state) {
    case STATE_START:
        work->state = STATE_WAIT_FADE_IN;
        break;
    case STATE_WAIT_FADE_IN:
        if (work->flags & FLAG_FADED_IN) {
            work->state = STATE_RUN;
        }
        break;
    case STATE_RUN:
        if (!PokestarRecordMonitor_RunMode(work)) {
            work->state = STATE_END;
        }
        break;
    case STATE_END:
        break;
    }
}

// A coordinate from the file of the actors' positions
static s16 PokestarRecordMonitor_GetPosition(PokestarRecordMonitorWork *work, u32 index) {
    if (index >= POSITION_COUNT * 2) {
        return 0;
    }
    return work->positions[index];
}

static void PokestarRecordMonitor_LoadBG(PokestarRecordMonitorWork *work) {
    const PokestarRecordMonitorLoad *palette = sPokestarRecordMonitorPalettes;
    const PokestarRecordMonitorLoad *chars = sPokestarRecordMonitorChars;
    const PokestarRecordMonitorLoad *screen = sPokestarRecordMonitorScreens;
    u16 *buffer;
    s32 i;
    s32 page;
    s32 j;
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_PKWD, work->heapId);

    for (i = 0; i < LOAD_MAX; i++) {
        if (palette->target == LOAD_END) {
            break;
        }
        GFL_G2DIOLoadArcNCLRDefault(arc, palette->fileId, palette->target, palette->offset * 0x20, palette->size * 0x20,
                                    work->heapId);
        palette++;
    }
    for (i = 0; i < LOAD_MAX; i++) {
        if (chars->target == LOAD_END) {
            break;
        }
        GFL_BGSystemLoadArcNCGRStatic(arc, chars->fileId, chars->target, chars->offset, 0, FALSE, work->heapId);
        chars++;
    }
    for (i = 0; i < LOAD_MAX; i++) {
        if (screen->target == LOAD_END) {
            break;
        }
        loadBGScreenToVramByFileNoReserveNegAlign(arc, screen->fileId, screen->target, screen->offset, 0, FALSE,
                                                  work->heapId);
        screen++;
    }
    GFL_ArcToolFree(arc);
    // Gives the three pages of the upper screen's frame their palette
    buffer = GFL_BGSystemIsScriptHeapExists(7);
    for (page = 0; page < 3; page++) {
        for (i = 0; i < 32; i++) {
            for (j = 0; j < 32; j++) {
                buffer[page * 0x400 + i * 32 + j] += 6 << 12;
            }
        }
    }
    GFL_BGSystemLoadScript(7);
}

// Loads the touch bar of the lower screen and gives it its palette
static void PokestarRecordMonitor_LoadTouchBarBG(PokestarRecordMonitorWork *work, u32 bg, u32 palette) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), work->heapId);
    u16 *buffer;
    u32 tiles;
    s32 x;
    s32 y;

    GFL_G2DIOLoadArcNCLRDefault(arc, AppMenuCommon_GetBarBgPaletteFile(), 4, palette * 0x20, 0x20, work->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, AppMenuCommon_GetBarBgCharFile(), bg, 0, 0, FALSE, work->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, AppMenuCommon_GetBarScreenFile(), bg, 0, 0, FALSE, work->heapId);
    buffer = GFL_BGSystemIsScriptHeapExists(bg);
    tiles = (u16)(palette << 12);
    for (y = 0; y < 24; y++) {
        for (x = 0; x < 32; x++) {
            buffer[y * 32 + x] += tiles;
        }
    }
    GFL_BGSystemLoadScript(bg);
    GFL_ArcToolFree(arc);
}

// Loads the touch bar's buttons
static void PokestarRecordMonitor_LoadCommonResource(PokestarRecordMonitorWork *work, u32 vramType) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), work->heapId);
    u32 paletteFile;
    u32 charsFile;
    u32 cellFile;
    u32 animFile;

    PokestarRecordMonitorGraphic_GetCellActorUnit(work->graphic);
    paletteFile = AppMenuCommon_GetTouchBarPaletteFile();
    charsFile = AppMenuCommon_GetTouchBarCharFile();
    cellFile = AppMenuCommon_GetTouchBarCellFile(2);
    animFile = AppMenuCommon_GetTouchBarAnimFile(2);
    work->res.of.commonPalette =
        CellActorSystem_LoadPlttRange(arc, paletteFile, vramType, 4 * 0x20, 0, 4, work->heapId);
    work->res.of.commonChars = CellActorSystem_LoadChars(arc, charsFile, FALSE, vramType, work->heapId);
    work->res.of.commonCell = CellActorSystem_LoadCellAnims(arc, cellFile, animFile, work->heapId);
    GFL_ArcToolFree(arc);
}

// Loads what the icons of the cast share, and a first icon for each to have its characters replaced
static void PokestarRecordMonitor_LoadIconResource(PokestarRecordMonitorWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEICON, HEAPID_TAIL(work->heapId));
    u32 i;

    work->res.of.iconPalette =
        CellActorSystem_LoadPlttEx(arc, PokemonIcon_GetPaletteFile(), CELL_ACTOR_VRAM_MAIN, 5 * 0x20, work->heapId);
    work->res.of.iconCell =
        CellActorSystem_LoadCellAnims(arc, PokemonIcon_GetCellFile_Sub(), getOBJTileMapping_SubEng(), work->heapId);
    for (i = 0; i < CAST_COUNT; i++) {
        work->res.of.iconChars[i] = CellActorSystem_LoadChars(arc, PokemonParty_GetIconIndex(SPECIES_NONE, 0, 0, FALSE),
                                                              FALSE, CELL_ACTOR_VRAM_MAIN, work->heapId);
    }
    GFL_ArcToolFree(arc);
}

// Gives an icon of the cast the characters and the palette of a Pokémon
static void PokestarRecordMonitor_SetIcon(PokestarRecordMonitorWork *work, u32 index, u32 species, u32 sex,
                                          const u32 form) {
    u32 palette = PokemonIcon_GetPalette(species, form, sex, FALSE);
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEICON, HEAPID_TAIL(work->heapId));
    NNSG2dCharacterData *character;
    void *buffer = GFL_G2DIOReadOBJNCGRArc(arc, PokemonParty_GetIconIndex(species, form, sex, FALSE), FALSE, &character,
                                           HEAPID_TAIL(work->heapId));

    CellActorSystem_ReplaceCharData(work->res.of.iconChars[index], character);
    GFL_HeapFree(buffer);
    GFL_ArcToolFree(arc);
    CellActor_SetPalette(work->icons[index], palette, 1);
}

static void PokestarRecordMonitor_LoadResource(PokestarRecordMonitorWork *work, u32 vramType,
                                               const PokestarRecordMonitorResourceSetup *setup) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_PKWD, work->heapId);

    PokestarRecordMonitorGraphic_GetCellActorUnit(work->graphic);
    work->res.all[setup->palette.res] = CellActorSystem_LoadPlttRange(
        arc, setup->palette.fileId, vramType, setup->palette.offset, 0, setup->palette.count, work->heapId);
    work->res.all[setup->chars.res] =
        CellActorSystem_LoadChars(arc, setup->chars.fileId, FALSE, vramType, work->heapId);
    work->res.all[setup->cell.res] =
        CellActorSystem_LoadCellAnims(arc, setup->cell.fileId, setup->anim.fileId, work->heapId);
    GFL_ArcToolFree(arc);
}

// Creates a group's actors at their positions from the file
static void PokestarRecordMonitor_CreateActors(PokestarRecordMonitorWork *work, u32 surface,
                                               const PokestarRecordMonitorActorSetup *setup,
                                               const PokestarRecordMonitorActorGroup *group) {
    s32 i;
    CellActorUnit *unit = PokestarRecordMonitorGraphic_GetCellActorUnit(work->graphic);
    CellActorSetup actorSetup;
    CellActor **actors;
    s16 paletteResource;
    s16 cellResource;
    s16 count;
    s16 kind;
    u32 position;
    s16 x;
    s16 y;
    BOOL flag;

    MI_CpuFill8(&actorSetup, 0, sizeof(CellActorSetup));
    paletteResource = group->paletteResource;
    cellResource = group->cellResource;
    count = group->count;
    kind = group->group;
    if (kind == ACTOR_GROUP_BUTTON) {
        actors = work->buttons;
    } else if (kind == ACTOR_GROUP_ICON) {
        actors = work->icons;
    } else if (kind == ACTOR_GROUP_LIST) {
        actors = work->listActors;
    } else if (kind == ACTOR_GROUP_MARK) {
        actors = work->marks;
    }
    for (i = 0; i < count; i++) {
        if (setup->sequence == ACTOR_END) {
            break;
        }
        position = setup->position * 2;
        x = PokestarRecordMonitor_GetPosition(work, position);
        y = PokestarRecordMonitor_GetPosition(work, position + 1);
        actorSetup.x = x;
        actorSetup.y = y;
        actorSetup.sequence = setup->sequence;
        actorSetup.priority = setup->priority;
        actorSetup.bgPriority = setup->bgPriority;
        actors[i] = CellActor_Create(unit, work->res.all[setup->charsResource], work->res.all[paletteResource],
                                     work->res.all[cellResource], &actorSetup, surface, work->heapId);
        flag = FALSE;
        if (setup->visible == TRUE) {
            flag = TRUE;
        }
        CellActor_SetVisible(actors[i], flag);
        flag = FALSE;
        if (setup->flags & ACTOR_ANIMATE) {
            flag = TRUE;
        }
        CellActor_SetAutoAnim(actors[i], flag);
        if (setup->flags & ACTOR_FLIP_H) {
            CellActor_SetFlip(actors[i], FLIP_AXIS_HORIZONTAL, TRUE);
        }
        if (setup->flags & ACTOR_FLIP_V) {
            CellActor_SetFlip(actors[i], FLIP_AXIS_VERTICAL, TRUE);
        }
        setup++;
    }
}

static void PokestarRecordMonitor_InitActors(PokestarRecordMonitorWork *work) {
    PokestarRecordMonitorGraphic_GetCellActorUnit(work->graphic);
    PokestarRecordMonitor_LoadCommonResource(work, CELL_ACTOR_VRAM_SUB);
    PokestarRecordMonitor_LoadIconResource(work);
    PokestarRecordMonitor_LoadResource(work, CELL_ACTOR_VRAM_BOTH, &sPokestarRecordMonitorMarkResource);
    PokestarRecordMonitor_CreateActors(work, CELL_ACTOR_SURFACE_SUB, sPokestarRecordMonitorButtonActors,
                                       &sPokestarRecordMonitorButtonGroup);
    PokestarRecordMonitor_CreateActors(work, CELL_ACTOR_SURFACE_MAIN, sPokestarRecordMonitorIconActors,
                                       &sPokestarRecordMonitorIconGroup);
    PokestarRecordMonitor_CreateActors(work, CELL_ACTOR_SURFACE_SUB, sPokestarRecordMonitorListActors,
                                       &sPokestarRecordMonitorListGroup);
    PokestarRecordMonitor_CreateActors(work, CELL_ACTOR_SURFACE_MAIN, sPokestarRecordMonitorMarkActors,
                                       &sPokestarRecordMonitorMarkGroup);
    GFL_NetSetIconScreen(TRUE, work->heapId);
    CellActor_SetObjMode(work->marks[MARK_COVER + 0], GX_OAM_MODE_XLU);
    CellActor_SetObjMode(work->marks[MARK_COVER + 1], GX_OAM_MODE_XLU);
    CellActor_SetObjMode(work->marks[MARK_COVER + 2], GX_OAM_MODE_XLU);
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG3,
                       GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2 |
                           GX_BLEND_PLANEMASK_OBJ | GX_BLEND_PLANEMASK_BD,
                       8, 8);
}

static void PokestarRecordMonitor_FreeActors(PokestarRecordMonitorWork *work) {
    s32 i;

    for (i = 0; i < BUTTON_COUNT; i++) {
        CellActor_Delete(work->buttons[i]);
    }
    for (i = 0; i < CAST_COUNT; i++) {
        CellActor_Delete(work->icons[i]);
    }
    for (i = 0; i < LIST_ACTOR_COUNT; i++) {
        CellActor_Delete(work->listActors[i]);
    }
    for (i = 0; i < MARK_COUNT; i++) {
        CellActor_Delete(work->marks[i]);
    }
    CellActorSystem_FreePltt(work->res.of.commonPalette);
    CellActorSystem_FreeChars(work->res.of.commonChars);
    CellActorSystem_FreeCellAnims(work->res.of.commonCell);
    CellActorSystem_FreePltt(work->res.of.iconPalette);
    for (i = 0; i < CAST_COUNT; i++) {
        CellActorSystem_FreeChars(work->res.of.iconChars[i]);
    }
    CellActorSystem_FreeCellAnims(work->res.of.iconCell);
    CellActorSystem_FreePltt(work->res.of.markPalette);
    CellActorSystem_FreeChars(work->res.of.markChars);
    CellActorSystem_FreeCellAnims(work->res.of.markCell);
}

// Plays an animation of an actor
static void PokestarRecordMonitor_SetActorSequence(PokestarRecordMonitorWork *work, u32 group, s32 index,
                                                   u32 sequence) {
    CellActor **actors;

    if (group == ACTOR_GROUP_BUTTON) {
        if (index < BUTTON_COUNT) {
            actors = work->buttons;
            CellActor_SetSequence(actors[index], sequence);
            CellActor_SetAutoAnim(actors[index], TRUE);
        }
    } else if (group == ACTOR_GROUP_ICON) {
        if (index < CAST_COUNT) {
            actors = work->icons;
            CellActor_SetSequence(actors[index], sequence);
            CellActor_SetAutoAnim(actors[index], TRUE);
        }
    } else if (group == ACTOR_GROUP_LIST) {
        if (index < LIST_ACTOR_COUNT) {
            actors = work->listActors;
            CellActor_SetSequence(actors[index], sequence);
            CellActor_SetAutoAnim(actors[index], TRUE);
        }
    } else if (group == ACTOR_GROUP_MARK) {
        if (index < MARK_COUNT) {
            actors = work->marks;
            CellActor_SetSequence(actors[index], sequence);
            CellActor_SetAutoAnim(actors[index], TRUE);
            CellActor_RestartAnim(actors[index]);
        }
    }
}

static void PokestarRecordMonitor_SetActorVisible(PokestarRecordMonitorWork *work, u32 group, s32 index, BOOL visible) {
    if (group == ACTOR_GROUP_BUTTON) {
        if (index < BUTTON_COUNT) {
            CellActor_SetVisible(work->buttons[index], visible);
        }
    } else if (group == ACTOR_GROUP_ICON) {
        if (index < CAST_COUNT) {
            CellActor_SetVisible(work->icons[index], visible);
        }
    } else if (group == ACTOR_GROUP_LIST) {
        if (index < LIST_ACTOR_COUNT) {
            CellActor_SetVisible(work->listActors[index], visible);
        }
    } else if (group == ACTOR_GROUP_MARK) {
        if (index < MARK_COUNT) {
            CellActor_SetVisible(work->marks[index], visible);
        }
    }
}

static BOOL PokestarRecordMonitor_IsActorAnimating(PokestarRecordMonitorWork *work, u32 group, s32 index) {
    BOOL animating = TRUE;

    if (group == ACTOR_GROUP_BUTTON) {
        if (index >= BUTTON_COUNT) {
            return FALSE;
        }
        if (!CellActor_IsAnimActive(work->buttons[index])) {
            animating = FALSE;
        }
    } else if (group == ACTOR_GROUP_ICON) {
        if (index >= CAST_COUNT) {
            return FALSE;
        }
        if (!CellActor_IsAnimActive(work->icons[index])) {
            animating = FALSE;
        }
    } else if (group == ACTOR_GROUP_LIST) {
        if (index >= LIST_ACTOR_COUNT) {
            return FALSE;
        }
        if (!CellActor_IsAnimActive(work->listActors[index])) {
            animating = FALSE;
        }
    } else if (group == ACTOR_GROUP_MARK) {
        if (index >= MARK_COUNT) {
            return FALSE;
        }
        if (!CellActor_IsAnimActive(work->marks[index])) {
            animating = FALSE;
        }
    }
    return animating;
}

// Creates the windows of a screen, for the upper one those of a page
static void PokestarRecordMonitor_CreateWindows(PokestarRecordMonitorWork *work, u32 screen, u32 page) {
    s32 i;
    const PokestarRecordMonitorWindowSetup *setup;

    if (screen == SCREEN_MAIN) {
        setup = sPokestarRecordMonitorWindows;
        work->windowsShown = 0;
    } else {
        setup = sPokestarRecordMonitorSubWindowPages[page];
        work->subWindowsShown = 0;
        PokestarRecordMonitor_FreeWindows(work, SCREEN_SUB);
    }
    for (i = 0; i < WINDOW_MAX; i++) {
        if (setup->bg == WINDOW_END) {
            break;
        }
        if (screen == SCREEN_MAIN) {
            work->windows[i].window =
                BmpWindow_CreateDynamic(setup->bg, setup->x, setup->y, setup->width, setup->height, setup->palette, 1);
        } else {
            work->subWindows[i].window =
                BmpWindow_CreateDynamic(setup->bg, setup->x, setup->y, setup->width, setup->height, setup->palette, 1);
        }
        PokestarRecordMonitor_FillWindow(work, screen, i, 0);
        setup++;
    }
}

static void PokestarRecordMonitor_FreeWindows(PokestarRecordMonitorWork *work, u32 screen) {
    s32 i;

    if (screen == SCREEN_MAIN) {
        for (i = 0; i < WINDOW_MAX; i++) {
            if (work->windows[i].window != NULL) {
                GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[i].window), 0);
                BmpWindow_ClearScreen(work->windows[i].window);
                BmpWindow_Free(work->windows[i].window);
                work->windows[i].window = NULL;
            }
        }
    } else {
        for (i = 0; i < WINDOW_MAX; i++) {
            if (work->subWindows[i].window != NULL) {
                GFL_BitmapFill(BmpWindow_GetBitmap(work->subWindows[i].window), 0);
                BmpWindow_ClearScreen(work->subWindows[i].window);
                BmpWindow_Free(work->subWindows[i].window);
                work->subWindows[i].window = NULL;
            }
        }
    }
}

// Sends the windows whose text is printed to VRAM, and their screens the first time
static void PokestarRecordMonitor_FlushWindows(PokestarRecordMonitorWork *work) {
    s32 i;

    PrintQueue_Main(work->printQueue);
    for (i = 0; i < WINDOW_MAX; i++) {
        if (work->subWindows[i].window != NULL) {
            PrintWindow_Flush(&work->subWindows[i], work->printQueue);
            if (PrintWindow_IsPrinted(&work->subWindows[i]) == TRUE) {
                if (!(work->subWindowsShown & (1 << i))) {
                    BmpWindow_FlushMap(work->subWindows[i].window);
                    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(work->subWindows[i].window));
                    work->subWindowsShown |= 1 << i;
                }
            }
        }
        if (work->windows[i].window != NULL) {
            PrintWindow_Flush(&work->windows[i], work->printQueue);
            if (PrintWindow_IsPrinted(&work->windows[i]) == TRUE) {
                if (!(work->windowsShown & (1 << i))) {
                    BmpWindow_FlushMap(work->windows[i].window);
                    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(work->windows[i].window));
                    work->windowsShown |= 1 << i;
                }
            }
        }
    }
    PokestarRecordMonitor_UpdateBGPosition(work);
}

// Prints a string into a window of a screen, aligned in it
static void PokestarRecordMonitor_Print(PokestarRecordMonitorWork *work, u32 screen, u32 window, s32 x, s32 y,
                                        StringBuf *stringBuffer, u32 align, u16 color) {
    u16 offset;

    PokestarRecordMonitor_FillWindow(work, screen, window, 0);
    offset = PokestarRecordMonitor_GetAlignedX(work, stringBuffer, work->font, align, window);
    if (screen == SCREEN_MAIN) {
        PrintWindow_Print(&work->windows[window], work->printQueue, x + offset, y, stringBuffer, work->font, color);
    } else {
        PrintWindow_Print(&work->subWindows[window], work->printQueue, x + offset, y, stringBuffer, work->font, color);
    }
}

// Where a string starts in a window for an alignment. It measures the lower screen's window for either screen, and
// the upper screen's strings are never aligned
static u16 PokestarRecordMonitor_GetAlignedX(PokestarRecordMonitorWork *work, StringBuf *stringBuffer, Font *font,
                                             u32 align, u32 window) {
    u32 spacing = 0;
    u32 x = 0;

    if (align == PRINT_ALIGN_RIGHT) {
        x = GFL_BitmapGetWidth(BmpWindow_GetBitmap(work->windows[window].window));
        x -= GFL_FontGetBlockWidth(stringBuffer, font, spacing);
    } else if (align == PRINT_ALIGN_CENTER) {
        x = GFL_BitmapGetWidth(BmpWindow_GetBitmap(work->windows[window].window)) / 2;
        x -= GFL_FontGetBlockWidth(stringBuffer, font, spacing) / 2;
    }
    return x;
}

static void PokestarRecordMonitor_FillWindow(PokestarRecordMonitorWork *work, u32 screen, u32 window, u32 color) {
    if (screen == SCREEN_MAIN) {
        if (work->windows[window].window != NULL) {
            GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[window].window), color);
            work->windows[window].flushPending = TRUE;
        }
    } else {
        if (work->subWindows[window].window != NULL) {
            GFL_BitmapFill(BmpWindow_GetBitmap(work->subWindows[window].window), color);
            work->subWindows[window].flushPending = TRUE;
        }
    }
}

// Moves the BG of the upper screen's frame to a page
static void PokestarRecordMonitor_SetBGPosition(PokestarRecordMonitorWork *work, u32 page) {
    GFL_BGSystemMoveBG(7, BG_MOVE_SET_X, sPokestarRecordMonitorBGPosition[page].x);
    GFL_BGSystemMoveBG(7, BG_MOVE_SET_Y, sPokestarRecordMonitorBGPosition[page].y);
}

// Prints the labels of a screen's page
static void PokestarRecordMonitor_PrintLabels(PokestarRecordMonitorWork *work, u32 screen, u32 page) {
    const PokestarRecordMonitorLabel *labels = sPokestarRecordMonitorLabelPages[screen + page];
    s32 i;

    for (i = 0; i < WINDOW_MAX; i++) {
        u16 message;
        u16 window;
        StringBuf *stringBuffer;

        if (labels[i].message == LABEL_END) {
            break;
        }
        message = labels[i].message;
        window = labels[i].window;
        stringBuffer =
            GFL_MessageDataLoadStringBufferNew(work->messageData, sPokestarRecordMonitorLabelMessages[message]);
        if (message == LABEL_HEADING) {
            PokestarRecordMonitor_Print(work, screen, window, 0, 0, stringBuffer, PRINT_ALIGN_CENTER,
                                        PRINT_COLOR(1, 2, 0));
        } else {
            PokestarRecordMonitor_Print(work, screen, window, 0, 0, stringBuffer, PRINT_ALIGN_LEFT,
                                        PRINT_COLOR(1, 2, 0));
        }
        GFL_StringBufFree(stringBuffer);
    }
}

static void PokestarRecordMonitor_UpdateBGPosition(PokestarRecordMonitorWork *work) {
    if (work->flags & FLAG_MOVE_BG) {
        if (PrintQueue_IsEmpty(work->printQueue) == TRUE) {
            PokestarRecordMonitor_SetBGPosition(work, work->page);
            work->flags &= ~FLAG_MOVE_BG;
        }
    }
}

static void PokestarRecordMonitor_InitMode(PokestarRecordMonitorWork *work) {
    work->mode = MODE_MAIN;
    work->page = 0;
    PokestarRecordMonitor_HideActors(work, 0);
    PokestarRecordMonitor_ShowScrollBar(work);
    PokestarRecordMonitor_UpdateListMarks(work, TRUE);
    PokestarRecordMonitor_MoveListMarks(work, 0);
    work->flags |= FLAG_LIST_READY;
    work->flags |= FLAG_CURSOR_MOVED;
}

static void PokestarRecordMonitor_MainMode(PokestarRecordMonitorWork *work) {
    switch (work->listState) {
    case LIST_STATE_DRAW:
        if (!(work->flags & FLAG_LIST_DRAWN)) {
            if (!FrameList_Draw(work->list)) {
                work->listState = LIST_STATE_CHECK_KEYS;
                work->flags |= FLAG_LIST_DRAWN;
            }
        } else {
            work->listState = LIST_STATE_CHECK_KEYS;
        }
        break;
    case LIST_STATE_CHECK_KEYS:
        if (PokestarRecordMonitor_CheckKeyMode(work) == TRUE) {
            work->listState = LIST_STATE_OPEN_DETAILS;
        } else {
            work->listState = LIST_STATE_INPUT;
        }
        break;
    case LIST_STATE_OPEN_DETAILS:
        GFL_BGSystemSetBGEnabled(0, FALSE);
        GFL_BGSystemSetBGEnabled(1, TRUE);
        GFL_BGSystemSetBGEnabled(2, FALSE);
        GFL_BGSystemSetBGEnabled(3, FALSE);
        PokestarRecordMonitor_SetActorVisible(work, ACTOR_GROUP_MARK, MARK_COVER + 0, TRUE);
        PokestarRecordMonitor_SetActorVisible(work, ACTOR_GROUP_MARK, MARK_COVER + 1, TRUE);
        PokestarRecordMonitor_SetActorVisible(work, ACTOR_GROUP_MARK, MARK_COVER + 2, TRUE);
        PokestarRecordMonitor_SetActorSequence(work, ACTOR_GROUP_MARK, MARK_COVER + 0, MARK_ANIM_COVER_FIRST);
        PokestarRecordMonitor_SetActorSequence(work, ACTOR_GROUP_MARK, MARK_COVER + 1, MARK_ANIM_COVER_SECOND);
        PokestarRecordMonitor_SetActorSequence(work, ACTOR_GROUP_MARK, MARK_COVER + 2, MARK_ANIM_COVER_THIRD);
        work->listState = LIST_STATE_WAIT_COVER;
        break;
    case LIST_STATE_WAIT_COVER:
        if (!PokestarRecordMonitor_IsActorAnimating(work, ACTOR_GROUP_MARK, MARK_COVER + 0) &&
            !PokestarRecordMonitor_IsActorAnimating(work, ACTOR_GROUP_MARK, MARK_COVER + 1) &&
            !PokestarRecordMonitor_IsActorAnimating(work, ACTOR_GROUP_MARK, MARK_COVER + 2)) {
            GFL_BGSystemSetBGEnabled(1, FALSE);
            GFL_BGSystemSetBGEnabled(2, TRUE);
            GFL_BGSystemSetBGEnabled(3, TRUE);
            PokestarRecordMonitor_PrintMovie(work, TRUE);
            PokestarRecordMonitor_ShowMovie(work);
            work->entries[work->selected].flags |= ENTRY_SEEN;
            work->listState = LIST_STATE_WAIT_PRINT;
            work->flags |= FLAG_SHOW_DETAILS;
            work->flags |= FLAG_DETAILS_OPEN;
        }
        break;
    case LIST_STATE_INPUT:
        PokestarRecordMonitor_Input(work);
        break;
    case LIST_STATE_WAIT_RETURN:
        if (!PokestarRecordMonitor_IsActorAnimating(work, ACTOR_GROUP_BUTTON, BUTTON_RETURN)) {
            work->mode++;
            work->nextMode = MODE_END;
        }
        break;
    case LIST_STATE_WAIT_DOWN:
        if (!PokestarRecordMonitor_IsActorAnimating(work, ACTOR_GROUP_BUTTON, BUTTON_DOWN)) {
            work->listState = LIST_STATE_INPUT;
            work->mode++;
        }
        break;
    case LIST_STATE_WAIT_UP:
        if (!PokestarRecordMonitor_IsActorAnimating(work, ACTOR_GROUP_BUTTON, BUTTON_UP)) {
            work->listState = LIST_STATE_INPUT;
            work->mode++;
        }
        break;
    case LIST_STATE_WAIT_LIST:
        if (PokestarRecordMonitor_UpdateList(work) == FRAMELIST_NONE) {
            PokestarRecordMonitor_StoreListPosition(work);
            work->flags |= FLAG_CURSOR_MOVED;
            work->listState = LIST_STATE_WAIT_ARROW;
        }
        break;
    case LIST_STATE_WAIT_ARROW:
        if (work->flags & FLAG_PAGE_UP) {
            if (!PokestarRecordMonitor_IsActorAnimating(work, ACTOR_GROUP_BUTTON, BUTTON_UP)) {
                work->listState = LIST_STATE_INPUT;
                work->flags &= ~(FLAG_PAGE_UP | FLAG_PAGE_DOWN);
                PokestarRecordMonitor_SetArrows(work, 0, work->count - 1, work->selected);
            }
        } else if (work->flags & FLAG_PAGE_DOWN) {
            if (!PokestarRecordMonitor_IsActorAnimating(work, ACTOR_GROUP_BUTTON, BUTTON_DOWN)) {
                work->listState = LIST_STATE_INPUT;
                work->flags &= ~(FLAG_PAGE_UP | FLAG_PAGE_DOWN);
                PokestarRecordMonitor_SetArrows(work, 0, work->count - 1, work->selected);
            }
        } else {
            work->listState = LIST_STATE_INPUT;
            PokestarRecordMonitor_SetArrows(work, 0, work->count - 1, work->selected);
        }
        break;
    case LIST_STATE_WAIT_PRINT:
        if (PrintQueue_IsEmpty(work->printQueue) == TRUE) {
            if (work->flags & FLAG_SHOW_DETAILS) {
                PokestarRecordMonitor_ShowDetails(work, TRUE);
                work->flags &= ~FLAG_SHOW_DETAILS;
            }
            work->listState = LIST_STATE_INPUT;
        }
        break;
    case LIST_STATE_END:
        break;
    }
}

static void PokestarRecordMonitor_ExitMode(PokestarRecordMonitorWork *work) {
    PokestarRecordMonitor_ChangeMode(work);
    PokestarRecordMonitor_ClearList(work);
}

// Runs the list and the return button
static void PokestarRecordMonitor_Input(PokestarRecordMonitorWork *work) {
    u32 redraw = REDRAW_NONE;
    BOOL cancel = FALSE;
    u32 input = INPUT_NONE;
    u32 action;
    s32 touch;

    if (!PrintQueue_IsEmpty(work->printQueue)) {
        return;
    }
    action = PokestarRecordMonitor_HandleListResult(work, PokestarRecordMonitor_UpdateList(work));
    if (action == ACTION_MOVE) {
        redraw = REDRAW_MOVE;
        input = INPUT_MOVE;
    } else if (action == ACTION_DECIDE || action == ACTION_DECIDE_TOUCH) {
        redraw = REDRAW_DETAILS;
        input = INPUT_DECIDE;
    }
    if (work->flags & FLAG_CURSOR_MOVED) {
        redraw = REDRAW_DETAILS;
        work->flags &= ~FLAG_CURSOR_MOVED;
    }
    if (redraw == REDRAW_NONE) {
        touch = PokestarRecordMonitor_ReadTouch(work, work->page);
        if (touch == TOUCH_RETURN) {
            cancel = TRUE;
        }
        if (cancel == FALSE) {
            if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
                cancel = TRUE;
            }
        }
        if (cancel == TRUE) {
            PokestarRecordMonitor_SetActorSequence(work, ACTOR_GROUP_BUTTON, BUTTON_RETURN, BUTTON_ANIM_RETURN_PRESS);
            work->listState = LIST_STATE_WAIT_RETURN;
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            if (touch == TOUCH_RETURN) {
                GCTX_HIDSetUsingTouch(TRUE);
            } else {
                GCTX_HIDSetUsingTouch(FALSE);
            }
        }
    }
    if (redraw == REDRAW_DETAILS) {
        work->flags |= FLAG_REDRAW;
    }
    if (!work->keyMode) {
        if (GCTX_HIDGetPressedKeys() != 0 || input == INPUT_DECIDE) {
            work->listState = LIST_STATE_OPEN_DETAILS;
            work->keyMode = TRUE;
        }
    }
    if (work->flags & FLAG_REDRAW) {
        if (work->flags & FLAG_DETAILS_OPEN) {
            BOOL show = FALSE;

            if (!GCTX_HIDIsUsingTouch()) {
                show = TRUE;
            }
            if (work->flags & FLAG_DECIDED) {
                show = TRUE;
            }
            if (show == TRUE) {
                PokestarRecordMonitor_PrintMovie(work, TRUE);
                PokestarRecordMonitor_ShowMovie(work);
                work->entries[work->selected].flags |= ENTRY_SEEN;
                work->listState = LIST_STATE_WAIT_PRINT;
                work->flags |= FLAG_SHOW_DETAILS;
                work->flags &= ~FLAG_DECIDED;
            }
        }
        work->flags &= ~FLAG_REDRAW;
    }
    if (!(work->flags & FLAG_CURSOR_SHOWN)) {
        FrameList_ShowCursor(work->list);
        work->flags |= FLAG_CURSOR_SHOWN;
    }
    PokestarRecordMonitor_UpdateScrollBar(work);
}

// Prints the title, the tagline and the record of the movie under the cursor, and with them the player's name
static void PokestarRecordMonitor_PrintMovie(PokestarRecordMonitorWork *work, BOOL movieOnly) {
    s32 movie = PokestarRecordMonitor_GetMovie(work, work->selected);
    PokestarRecord *record;
    StringBuf *stringBuffer;
    StringBuf *format;
    s32 score;
    s32 tenths;
    u32 message;
    u32 species;
    u32 form;
    u32 sex;

    if (!movieOnly) {
        format = GFL_MessageDataLoadStringBufferNew(work->messageData,
                                                    sPokestarRecordMonitorMovieMessages[MOVIE_MESSAGE_PLAYER]);
        stringBuffer = GFL_StringBufCreate(8, work->heapId);
        copyVarForText(work->wordSet, 1, work->param->playerInfo);
        GFL_WordSetFormatStringBuffer(work->wordSet, stringBuffer, format);
        GFL_StringBufFree(format);
        PokestarRecordMonitor_Print(work, SCREEN_MAIN, WINDOW_PLAYER, 0, 0, stringBuffer, PRINT_ALIGN_RIGHT,
                                    PRINT_COLOR(13, 10, 11));
        GFL_StringBufFree(stringBuffer);
    }
    record = PokestarSave_GetRecord(work->param->save, movie);
    stringBuffer = GFL_MessageDataLoadStringBufferNew(work->messageData,
                                                      movie + sPokestarRecordMonitorMovieMessages[MOVIE_MESSAGE_TITLE]);
    PokestarRecordMonitor_Print(work, SCREEN_MAIN, WINDOW_TITLE, 0, 0, stringBuffer, PRINT_ALIGN_LEFT,
                                PRINT_COLOR(13, 10, 11));
    GFL_StringBufFree(stringBuffer);
    if (getTrainerGender(work->param->playerInfo) == GENDER_MALE) {
        message = movie + sPokestarRecordMonitorMovieMessages[MOVIE_MESSAGE_TAGLINE_BOY];
    } else {
        message = movie + sPokestarRecordMonitorMovieMessages[MOVIE_MESSAGE_TAGLINE_GIRL];
    }
    stringBuffer = GFL_StringBufCreate(0x80, work->heapId);
    format = GFL_MessageDataLoadStringBufferNew(work->messageData, message);
    PokemonIcon_UnpackSpecies(record->cast[0], &species, &form, &sex);
    WordSet_LoadSpeciesName(work->wordSet, 0, (u16)species);
    copyVarForText(work->wordSet, 1, work->param->playerInfo);
    GFL_WordSetFormatStringBuffer(work->wordSet, stringBuffer, format);
    GFL_StringBufFree(format);
    PokestarRecordMonitor_Print(work, SCREEN_MAIN, WINDOW_TAGLINE, 0, 0, stringBuffer, PRINT_ALIGN_LEFT,
                                PRINT_COLOR(13, 10, 11));
    GFL_StringBufFree(stringBuffer);
    format =
        GFL_MessageDataLoadStringBufferNew(work->messageData, sPokestarRecordMonitorMovieMessages[MOVIE_MESSAGE_GROSS]);
    stringBuffer = GFL_StringBufCreate(0x80, work->heapId);
    score = record->score;
    if (score > SCORE_MAX) {
        score = SCORE_MAX;
    } else if (score < SCORE_MIN) {
        score = SCORE_MIN;
    }
    // The gross in tenths of a billion: its whole part, its tenths, and all of it
    WordSetNumber(work->wordSet, 3, score / 10, 3, 0, TRUE);
    if (score >= 0) {
        tenths = score % 10;
    } else {
        tenths = -score % 10;
    }
    WordSetNumber(work->wordSet, 4, tenths, 1, 2, TRUE);
    WordSetNumber(work->wordSet, 2, score, 4, 0, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, stringBuffer, format);
    GFL_StringBufFree(format);
    PokestarRecordMonitor_Print(work, SCREEN_MAIN, WINDOW_GROSS, 0, 0, stringBuffer, PRINT_ALIGN_RIGHT,
                                PRINT_COLOR(13, 10, 11));
    GFL_StringBufFree(stringBuffer);
}

// Lights the arrows of the list that have movies to go to
static void PokestarRecordMonitor_SetArrows(PokestarRecordMonitorWork *work, s32 first, s32 last, s32 selected) {
    if (last >= 0) {
        if (first >= selected) {
            PokestarRecordMonitor_SetActorSequence(work, ACTOR_GROUP_BUTTON, BUTTON_UP, BUTTON_ANIM_UP_DISABLED);
        } else {
            PokestarRecordMonitor_SetActorSequence(work, ACTOR_GROUP_BUTTON, BUTTON_UP, BUTTON_ANIM_UP);
        }
        if (selected >= last) {
            PokestarRecordMonitor_SetActorSequence(work, ACTOR_GROUP_BUTTON, BUTTON_DOWN, BUTTON_ANIM_DOWN_DISABLED);
        } else {
            PokestarRecordMonitor_SetActorSequence(work, ACTOR_GROUP_BUTTON, BUTTON_DOWN, BUTTON_ANIM_DOWN);
        }
    }
}

// Shows the cast of the movie under the cursor, with the marks of its famous Pokémon, and the movie's marks
static void PokestarRecordMonitor_ShowMovie(PokestarRecordMonitorWork *work) {
    s32 movie = PokestarRecordMonitor_GetMovie(work, work->selected);
    PokestarRecord *record = PokestarSave_GetRecord(work->param->save, movie);
    s32 i;
    u32 species;
    u32 form;
    u32 sex;

    for (i = 0; i < CAST_COUNT; i++) {
        PokemonIcon_UnpackSpecies(record->cast[i], &species, &form, &sex);
        if (species != SPECIES_NONE) {
            PokestarRecordMonitor_SetIcon(work, i, species, sex, form);
            PokestarRecordMonitor_SetActorVisible(work, ACTOR_GROUP_ICON, i, TRUE);
            if (record->famousCast & (1 << i)) {
                PokestarRecordMonitor_SetActorVisible(work, ACTOR_GROUP_MARK, MARK_CAST + i, TRUE);
            } else {
                PokestarRecordMonitor_SetActorVisible(work, ACTOR_GROUP_MARK, MARK_CAST + i, FALSE);
            }
        } else {
            PokestarRecordMonitor_SetActorVisible(work, ACTOR_GROUP_ICON, i, FALSE);
            PokestarRecordMonitor_SetActorVisible(work, ACTOR_GROUP_MARK, MARK_CAST + i, FALSE);
        }
    }
    if (work->best[movie] == TRUE) {
        PokestarRecordMonitor_SetActorVisible(work, ACTOR_GROUP_MARK, MARK_BEST + 0, TRUE);
        PokestarRecordMonitor_SetActorVisible(work, ACTOR_GROUP_MARK, MARK_BEST + 1, TRUE);
    } else {
        PokestarRecordMonitor_SetActorVisible(work, ACTOR_GROUP_MARK, MARK_BEST + 0, FALSE);
        PokestarRecordMonitor_SetActorVisible(work, ACTOR_GROUP_MARK, MARK_BEST + 1, FALSE);
    }
    for (i = 0; i < STAR_COUNT; i++) {
        BOOL visible = FALSE;

        if (work->entries[work->selected].flags & (1 << i)) {
            visible = TRUE;
        }
        PokestarRecordMonitor_SetStar(work, visible, i, i);
    }
}

static void PokestarRecordMonitor_HideActors(PokestarRecordMonitorWork *work, u32 unused) {
    s32 i;

    for (i = 0; i < CAST_COUNT; i++) {
        PokestarRecordMonitor_SetActorVisible(work, ACTOR_GROUP_ICON, i, FALSE);
    }
    for (i = 0; i < LIST_ACTOR_COUNT; i++) {
        PokestarRecordMonitor_SetActorVisible(work, ACTOR_GROUP_LIST, i, FALSE);
    }
    for (i = 0; i < MARK_COUNT; i++) {
        PokestarRecordMonitor_SetActorVisible(work, ACTOR_GROUP_MARK, i, FALSE);
    }
}

// Runs the mode, and gives whether the screen goes on
static BOOL PokestarRecordMonitor_RunMode(PokestarRecordMonitorWork *work) {
    BOOL running = TRUE;

    if (work->mode >= MODE_COUNT) {
        return FALSE;
    }
    sPokestarRecordMonitorModes[work->mode](work);
    if (work->nextMode == MODE_END) {
        running = FALSE;
    }
    return running;
}

static void PokestarRecordMonitor_ChangeMode(PokestarRecordMonitorWork *work) {
    if (work->nextMode != MODE_END) {
        work->mode = work->nextMode;
    }
}

static s32 PokestarRecordMonitor_ReadTouch(PokestarRecordMonitorWork *work, u32 page) {
    return GFL_HIDGetTouchPressedRect(sPokestarRecordMonitorTouchRectPages[page]);
}

// Lists the movies that have been filmed, and finds the highest grossing ones
static void PokestarRecordMonitor_LoadMovies(PokestarRecordMonitorWork *work) {
    u16 best[POKESTAR_MOVIE_COUNT];
    s32 count;
    u16 bestScore = 0;
    u8 bestCount = 0;
    s32 movie;
    s32 i;

    count = 0;

    for (movie = 0; movie < POKESTAR_MOVIE_COUNT; movie++) {
        if (PokestarSave_CheckFlag(work->param->save, POKESTAR_FLAG_LIST_WATCHED, movie) == TRUE) {
            PokestarRecord *record = PokestarSave_GetRecord(work->param->save, movie);

            work->entries[count].movie = movie;
            if (!record->hasRecord) {
                work->entries[count].flags |= ENTRY_NEW;
            }
            if (record->isNewRecord == TRUE) {
                work->entries[count].flags |= ENTRY_NEW_RECORD;
            }
            if (record->score >= bestScore) {
                if (record->score > bestScore) {
                    bestCount = 0;
                }
                bestScore = record->score;
                best[bestCount] = movie;
                bestCount++;
            }
            if (PokestarSave_CheckFlag(work->param->save, POKESTAR_FLAG_LIST_HIT_ENDING, movie) == TRUE) {
                work->entries[count].flags |= ENTRY_HIT_ENDING;
            }
            if (PokestarSave_CheckFlag(work->param->save, POKESTAR_FLAG_LIST_FLOP_ENDING, movie) == TRUE) {
                work->entries[count].flags |= ENTRY_FLOP_ENDING;
            }
            if (PokestarSave_CheckFlag(work->param->save, POKESTAR_FLAG_LIST_STRANGE_ENDING, movie) == TRUE) {
                work->entries[count].flags |= ENTRY_STRANGE_ENDING;
            }
            work->entries[count].series = sPokestarRecordMonitorSeries[movie] & 3;
            count++;
        }
    }
    work->count = count;
    for (i = 0; i < bestCount; i++) {
        work->best[best[i]] = TRUE;
    }
}

// Marks the records of the movies that were looked at as seen
static void PokestarRecordMonitor_MarkRecordsSeen(PokestarRecordMonitorWork *work) {
    s32 i;

    for (i = 0; i < work->count; i++) {
        if (work->entries[i].flags & ENTRY_SEEN) {
            PokestarSave_MarkRecordSeen(work->param->save, work->entries[i].movie);
        }
    }
}

// The movie of an item of the list
static s32 PokestarRecordMonitor_GetMovie(PokestarRecordMonitorWork *work, s32 index) {
    if (index >= work->count) {
        return MOVIE_NONE;
    }
    return work->entries[index].movie;
}

// Shows the text of the movie's details, or hides it and the actors when the cursor moves in touch mode
static void PokestarRecordMonitor_ShowDetails(PokestarRecordMonitorWork *work, BOOL show) {
    u8 enabled = TRUE;

    if (!show) {
        if (GCTX_HIDIsUsingTouch() == TRUE) {
            enabled = FALSE;
        }
        GFL_BGSystemSetBGEnabled(0, enabled);
    } else {
        GFL_BGSystemSetBGEnabled(0, TRUE);
    }
    if (!enabled) {
        PokestarRecordMonitor_HideDetails(work);
    }
}

// Whether the screen starts with the keys in use, which it only checks once
static BOOL PokestarRecordMonitor_CheckKeyMode(PokestarRecordMonitorWork *work) {
    BOOL keyMode = FALSE;

    if (work->keyMode == TRUE) {
        return FALSE;
    }
    if (!GCTX_HIDIsUsingTouch()) {
        keyMode = TRUE;
        work->keyMode = TRUE;
    }
    return keyMode;
}

static void PokestarRecordMonitor_CreateList(PokestarRecordMonitorWork *work) {
    FrameListSetup setup = sPokestarRecordMonitorListSetup;
    ArcTool *arc;
    s32 i;

    setup.work = work;
    PokestarRecordMonitor_FreeList(work);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_PKWD, work->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 20, 6, 0, 0, FALSE, work->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 0, 4, 0, 0x20, work->heapId);
    setup.callbacks = &sPokestarRecordMonitorListCallbacks;
    setup.count = work->count;
    setup.cursorPos = work->cursor;
    setup.scroll = work->scroll;
    if (work->count <= LIST_ROWS) {
        setup.touch = sPokestarRecordMonitorListTouchShort;
    }
    work->list = FrameList_Create(&setup, work->heapId);
    FrameList_LoadScreen(work->list, arc, 29, FALSE, 0);
    FrameList_LoadScreen(work->list, arc, 30, FALSE, 1);
    FrameList_LoadScreen(work->list, arc, 31, FALSE, 2);
    FrameList_LoadScreen(work->list, arc, 32, FALSE, 3);
    FrameList_LoadCursorPalette(work->list, arc, 0, 0, 1);
    GFL_ArcToolFree(arc);
    // Each movie is drawn in the frame of its series and holds the message of its title
    for (i = 0; i < setup.count; i++) {
        FrameList_AddItem(work->list, work->entries[i].series, work->entries[i].movie + PokewoodLines_Text_BrycenMan);
    }
    work->flags &= ~FLAG_LIST_DRAWN;
    if (!FrameList_Draw(work->list)) {
        work->flags |= FLAG_LIST_DRAWN;
    }
    GFL_BGSystemResetStdPalette(4, GX_RGB(29, 28, 25));
}

static u32 PokestarRecordMonitor_UpdateList(PokestarRecordMonitorWork *work) {
    u32 result = FRAMELIST_NONE;

    if (work->list != NULL) {
        result = FrameList_Main(work->list);
    }
    return result;
}

// Acts on what the list did, and gives the ACTION_* of it
static u32 PokestarRecordMonitor_HandleListResult(PokestarRecordMonitorWork *work, u32 result) {
    s16 action = ACTION_NONE;
    BOOL jumped = FALSE;

    switch (result) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        action = ACTION_DECIDE;
        break;
    case FRAMELIST_PAGE_UP:
    case FRAMELIST_CURSOR_TOP:
        work->flags |= FLAG_PAGE_UP;
        action = ACTION_MOVE;
        break;
    case FRAMELIST_PAGE_DOWN:
    case FRAMELIST_CURSOR_BOTTOM:
        work->flags |= FLAG_PAGE_DOWN;
        action = ACTION_MOVE;
        break;
    case FRAMELIST_JUMP_TOP:
    case FRAMELIST_JUMP_BOTTOM:
        action = ACTION_MOVE;
        jumped = TRUE;
        break;
    case FRAMELIST_CURSOR_MOVE:
    case FRAMELIST_SCROLL:
    case FRAMELIST_BAR:
        action = ACTION_MOVE;
        break;
    case FRAMELIST_CURSOR_SHOWN:
        action = ACTION_DECIDE_TOUCH;
        break;
    }
    if (action == ACTION_MOVE) {
        work->listState = LIST_STATE_WAIT_LIST;
        if (work->flags & FLAG_PAGE_UP) {
            PokestarRecordMonitor_SetActorSequence(work, ACTOR_GROUP_BUTTON, BUTTON_UP, BUTTON_ANIM_UP_PRESS);
        } else if (work->flags & FLAG_PAGE_DOWN) {
            PokestarRecordMonitor_SetActorSequence(work, ACTOR_GROUP_BUTTON, BUTTON_DOWN, BUTTON_ANIM_DOWN_PRESS);
        }
        if (jumped == TRUE) {
            FrameList_SetCursor(work->list, FrameList_GetCursor(work->list));
            PokestarRecordMonitor_UpdateListMarks(work, TRUE);
        }
    } else if (action == ACTION_DECIDE || action == ACTION_DECIDE_TOUCH) {
        PokestarRecordMonitor_StoreListPosition(work);
        if (GCTX_HIDIsUsingTouch() == TRUE) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
        }
        FrameList_SetRowPalette(work->list, (u16)work->cursor, 1);
        if (action == ACTION_DECIDE) {
            GCTX_HIDSetUsingTouch(FALSE);
        }
        if (work->keyMode == TRUE) {
            work->flags |= FLAG_DECIDED;
        }
        PokestarRecordMonitor_SetArrows(work, 0, work->count - 1, work->selected);
    }
    if (action == ACTION_MOVE) {
        PokestarRecordMonitor_ShowDetails(work, FALSE);
    }
    return action;
}

static void PokestarRecordMonitor_FreeList(PokestarRecordMonitorWork *work) {
    if (work->list != NULL) {
        FrameList_Free(work->list);
        work->list = NULL;
    }
}

static void PokestarRecordMonitor_ClearList(PokestarRecordMonitorWork *work) {
    GFL_BGSystemClearScript(6);
    GFL_BGSystemQueueScriptLoad(6);
    PokestarRecordMonitor_StoreListPosition(work);
}

static void PokestarRecordMonitor_StoreListPosition(PokestarRecordMonitorWork *work) {
    if (work->list != NULL) {
        work->selected = FrameList_GetSelected(work->list);
        work->cursor = FrameList_GetCursor(work->list);
        work->scroll = FrameList_GetScroll(work->list);
    }
}

// The list's callback that prints an item, the title of its movie
static void PokestarRecordMonitor_PrintListItem(void *data, u32 index, PrintWindow *window, s16 y, BOOL firstBG) {
    PokestarRecordMonitorWork *work = data;

    PokestarRecordMonitor_PrintItem(work, index, window, work->messageData);
}

static void PokestarRecordMonitor_OnListSelect(void *data, u32 index, BOOL moved) {
}

// The list's callback for its scrolling, which the marks of its rows follow
static void PokestarRecordMonitor_OnListScroll(void *data, s16 delta) {
    PokestarRecordMonitorWork *work = data;

    PokestarRecordMonitor_UpdateListMarks(work, FALSE);
    PokestarRecordMonitor_MoveListMarks(work, delta);
}

static void PokestarRecordMonitor_PrintItem(PokestarRecordMonitorWork *work, u32 index, PrintWindow *window,
                                            MessageData *messageData) {
    PrintQueue *queue = FrameList_GetPrintQueue(work->list);

    PokestarRecordMonitor_PrintTitle(work, window, queue, messageData, FrameList_GetValue(work->list, index));
}

// Prints a message in the middle of a window
static void PokestarRecordMonitor_PrintCentered(PokestarRecordMonitorWork *work, PrintWindow *window, PrintQueue *queue,
                                                MessageData *messageData, u32 message, u16 color, s32 y) {
    StringBuf *stringBuffer = GFL_MessageDataLoadStringBufferNew(messageData, message);
    s32 width = GFL_FontGetBlockWidth(stringBuffer, work->font, 0);
    s32 windowWidth = BmpWindow_GetSizeX(window->window) * 8;

    PrintWindow_Print(window, queue, (windowWidth - width) / 2 + 3, y, stringBuffer, work->font, color);
    GFL_StringBufFree(stringBuffer);
}

static void PokestarRecordMonitor_PrintTitle(PokestarRecordMonitorWork *work, PrintWindow *window, PrintQueue *queue,
                                             MessageData *messageData, u32 message) {
    PokestarRecordMonitor_PrintCentered(work, window, queue, messageData, message, PRINT_COLOR(15, 14, 0), 4);
}

// Shows the scroll bar when the list has more movies than rows
static void PokestarRecordMonitor_ShowScrollBar(PokestarRecordMonitorWork *work) {
    BOOL visible = TRUE;

    if (work->count <= LIST_ROWS) {
        visible = FALSE;
    }
    PokestarRecordMonitor_SetActorVisible(work, ACTOR_GROUP_LIST, LIST_ACTOR_BAR, visible);
}

static void PokestarRecordMonitor_UpdateScrollBar(PokestarRecordMonitorWork *work) {
    CellActorPosition pos;

    if (work->count > LIST_ROWS) {
        CellActor_GetSurfacePosition(work->listActors[LIST_ACTOR_BAR], &pos, CELL_ACTOR_SURFACE_SUB);
        pos.y = FrameList_ClampBarPosition(work->list, pos.y);
        if (pos.y < 8) {
            pos.y = 8;
        } else if (pos.y > 160) {
            pos.y = 160;
        }
        CellActor_SetSurfacePosition(work->listActors[LIST_ACTOR_BAR], &pos, CELL_ACTOR_SURFACE_SUB);
    }
}

// Puts the marks of the new movies and the new records by the list's rows after it scrolled, a row off when it is
// still scrolling there
static void PokestarRecordMonitor_UpdateListMarks(PokestarRecordMonitorWork *work, BOOL reset) {
    BOOL visible;
    u32 newBits = 0;
    u32 recordBits = 0;
    s32 scroll;
    s32 direction;
    s32 i;

    if (reset == TRUE) {
        work->markScroll = -1;
    }
    scroll = FrameList_GetScroll(work->list);
    if (scroll == work->markScroll) {
        return;
    }
    if (scroll > work->markScroll) {
        direction = 1;
    } else {
        direction = -1;
    }
    if (reset == TRUE) {
        direction = 0;
    }
    for (i = 0; i < LIST_ROWS; i++) {
        u8 flags = work->entries[scroll + i].flags;

        if (flags & ENTRY_NEW) {
            newBits |= 1 << i;
        }
        if (flags & ENTRY_NEW_RECORD) {
            recordBits |= 1 << i;
        }
    }
    if (scroll > 0) {
        u8 flags = (work->entries + scroll - 1)->flags;

        if (flags & ENTRY_NEW) {
            newBits |= 1 << LIST_ROWS;
        }
        if (flags & ENTRY_NEW_RECORD) {
            recordBits |= 1 << LIST_ROWS;
        }
    }
    if (scroll + LIST_ROWS < work->count) {
        u8 flags = (work->entries + scroll + LIST_ROWS)->flags;

        if (flags & ENTRY_NEW) {
            newBits |= 1 << (LIST_ROWS + 1);
        }
        if (flags & ENTRY_NEW_RECORD) {
            recordBits |= 1 << (LIST_ROWS + 1);
        }
    }
    for (i = 0; i < LIST_MARK_COUNT; i++) {
        visible = FALSE;
        if (newBits & (1 << i)) {
            visible = TRUE;
            PokestarRecordMonitor_SetActorSequence(work, ACTOR_GROUP_LIST, LIST_ACTOR_MARK + i, LIST_ANIM_NEW);
        } else if (recordBits & (1 << i)) {
            visible = TRUE;
            PokestarRecordMonitor_SetActorSequence(work, ACTOR_GROUP_LIST, LIST_ACTOR_MARK + i, LIST_ANIM_NEW_RECORD);
        }
        PokestarRecordMonitor_SetActorVisible(work, ACTOR_GROUP_LIST, LIST_ACTOR_MARK + i, visible);
    }
    for (i = 0; i < LIST_MARK_COUNT; i++) {
        CellActorPosition pos;

        CellActor_GetSurfacePosition(work->listActors[LIST_ACTOR_MARK + i], &pos, CELL_ACTOR_SURFACE_SUB);
        pos.x = PokestarRecordMonitor_GetPosition(work, (POSITION_LIST_MARK + i) * 2);
        // The two indexes differ in signedness: the original computes the product twice
        pos.y = PokestarRecordMonitor_GetPosition(work, (u32)(POSITION_LIST_MARK + i) * 2 + 1);
        pos.y += (s16)(direction * LIST_ROW_HEIGHT);
        CellActor_SetSurfacePosition(work->listActors[LIST_ACTOR_MARK + i], &pos, CELL_ACTOR_SURFACE_SUB);
    }
    work->markScroll = scroll;
}

static void PokestarRecordMonitor_MoveListMarks(PokestarRecordMonitorWork *work, s16 delta) {
    s32 i;

    for (i = 0; i < LIST_MARK_COUNT; i++) {
        CellActorPosition pos;

        CellActor_GetSurfacePosition(work->listActors[LIST_ACTOR_MARK + i], &pos, CELL_ACTOR_SURFACE_SUB);
        pos.y -= delta;
        CellActor_SetSurfacePosition(work->listActors[LIST_ACTOR_MARK + i], &pos, CELL_ACTOR_SURFACE_SUB);
    }
}

// Shows a star of the movie in an animation, or hides it
static void PokestarRecordMonitor_SetStar(PokestarRecordMonitorWork *work, BOOL visible, s32 sequence, s32 star) {
    PokestarRecordMonitor_SetActorVisible(work, ACTOR_GROUP_MARK, MARK_STAR + star, visible);
    if (visible == TRUE) {
        PokestarRecordMonitor_SetActorSequence(work, ACTOR_GROUP_MARK, MARK_STAR + star,
                                               sequence + MARK_ANIM_HIT_ENDING);
    }
}

static void PokestarRecordMonitor_HideDetails(PokestarRecordMonitorWork *work) {
    s32 i;

    for (i = 0; i < CAST_COUNT; i++) {
        PokestarRecordMonitor_SetActorVisible(work, ACTOR_GROUP_ICON, i, FALSE);
        PokestarRecordMonitor_SetActorVisible(work, ACTOR_GROUP_MARK, MARK_CAST + i, FALSE);
    }
    PokestarRecordMonitor_SetActorVisible(work, ACTOR_GROUP_MARK, MARK_BEST + 0, FALSE);
    PokestarRecordMonitor_SetActorVisible(work, ACTOR_GROUP_MARK, MARK_BEST + 1, FALSE);
    for (i = 0; i < STAR_COUNT; i++) {
        PokestarRecordMonitor_SetStar(work, FALSE, i, i);
    }
}

static void PokestarRecordMonitor_Dummy(PokestarRecordMonitorWork *work) {
}
