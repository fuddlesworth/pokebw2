#include "types.h"
#include "app/ui/ui_frame_list.h"
#include "app/ui/ui_print_message.h"
#include "app/ui/ui_scene.h"
#include "constants/arc.h"
#include "constants/moves.h"
#include "constants/pokemon.h"
#include "constants/sound.h"
#include "constants/species.h"
#include "constants/text_banks.h"
#include "constants/types.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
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
#include "nnsys/g2d.h"
#include "nnsys/gfd.h"
#include "pml/pml_move_tool.h"
#include "pml/pml_pokemon_graphic.h"
#include "pml/pml_pokemon_party.h"
#include "pokestar/pokestar_book.h"
#include "pokestar/pokestar_book_graphic.h"
#include "pokestar/pokestar_event_pokestar.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_pokestar.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_blink_palette_anim.h"
#include "system/ui/ui_bmp_oam.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_string_tool.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"
#include "text/system/pokewood_cast_names.h"
#include "text/system/pokewood_lines.h"

// Pokéstar Studios' scenario book: the list of the movies that the player can film on the lower screen, and the
// poster, the title, the plot and the mission of the one under the cursor on the upper screen. Picking a movie asks
// whether to film it or to see its details, which are a page for the cast and a page for each of its Pokémon. The
// ROM names only the overlay's other file, "pkwd_book_graphic.c", so the name of this one is our guess

#define MOVIE_COUNT 41
// The movies that the book can list
#define LIST_MOVIE_COUNT 40
#define LIST_ROWS 7
#define CAST_COUNT 6
#define MOVE_COUNT 4
#define WINDOW_COUNT 16
#define MESSAGE_DATA_COUNT 4
#define TEXT_ACTOR_COUNT 3
#define MENU_ITEM_COUNT 3
#define LOAD_COUNT_MAX 8
// Ends a table of entries that is read until one starts with it
#define TABLE_END 0xff
#define LABEL_END 0xffff
#define POSITION_COUNT 34
// The first of the new marks' positions
#define POSITION_NEW_MARKS 25
#define NEW_MARK_COUNT 9

#define RESOURCE_COUNT 27
#define BAR_ACTOR_COUNT 3
#define POKEMON_ICON_COUNT 7
#define TYPE_ICON_COUNT 6
#define TRAINER_ACTOR_COUNT 1
#define MARK_ACTOR_COUNT 11

// The slots of the work's resources
enum {
    RESOURCE_BAR_PALETTE,
    RESOURCE_BAR_CHARS,
    RESOURCE_BAR_CELLS,
    RESOURCE_POKEMON_ICON_PALETTE,
    RESOURCE_POKEMON_ICON_CHARS,
    RESOURCE_POKEMON_ICON_CELLS = RESOURCE_POKEMON_ICON_CHARS + POKEMON_ICON_COUNT,
    RESOURCE_TYPE_ICON_PALETTE,
    RESOURCE_TYPE_ICON_CHARS,
    RESOURCE_TYPE_ICON_CELLS = RESOURCE_TYPE_ICON_CHARS + TYPE_ICON_COUNT,
    RESOURCE_TRAINER_PALETTE,
    RESOURCE_TRAINER_CHARS,
    RESOURCE_TRAINER_CELLS,
    RESOURCE_MARK_PALETTE,
    RESOURCE_MARK_CHARS,
    RESOURCE_MARK_CELLS,
    RESOURCE_FONT_PALETTE,
};

// The groups of cell actors
enum {
    GROUP_BAR,
    GROUP_POKEMON_ICON,
    GROUP_TYPE_ICON,
    GROUP_TRAINER,
    GROUP_MARK,
};

// The touch bar's buttons
enum {
    BAR_RETURN,
    BAR_LEFT,
    BAR_RIGHT,
};

// The marks: the page number's plate, the list's scroll bar, and the marks of the movies that were not filmed yet,
// one for each row of the list and for the rows above and below
enum {
    MARK_PAGE,
    MARK_SCROLL_BAR,
    MARK_NEW,
};

// The message files of the work
enum {
    MESSAGE_LINES,
    // A movie's script, while its role name is read
    MESSAGE_SCRIPT,
    MESSAGE_TRAINER_CLASSES,
    MESSAGE_COSTARS,
};

// The flags of the work
#define FLAG_WIPE_IN_DONE 0x1
// The list page was left, so entering it draws it again
#define FLAG_LIST_LEFT 0x2
// The lower BG scrolls to the page once its text is printed
#define FLAG_SCROLL_PENDING 0x4
#define FLAG_DETAILS 0x8
#define FLAG_PAGE_UP 0x10
#define FLAG_PAGE_DOWN 0x20
#define FLAG_MOVIE_CHANGED 0x40
#define FLAG_LIST_DRAWN 0x1000
#define FLAG_CURSOR_SHOWN 0x2000
#define FLAG_SHOW_MOVIE 0x10000

// The steps of the screen
enum {
    STEP_START = 0,
    STEP_WAIT_WIPE = 10,
    STEP_RUN = 100,
    STEP_END = 10000,
};

// The pages of the book
enum {
    PAGE_LIST,
    PAGE_CAST,
    PAGE_POKEMON,
};

// The states of the pages: each page has one to enter it, one to run it and one to leave it
enum {
    PAGE_STATE_ENTER_LIST,
    PAGE_STATE_LIST,
    PAGE_STATE_LEAVE_LIST,
    PAGE_STATE_ENTER_CAST,
    PAGE_STATE_CAST,
    PAGE_STATE_LEAVE_CAST,
    PAGE_STATE_ENTER_POKEMON,
    PAGE_STATE_POKEMON,
    PAGE_STATE_LEAVE_POKEMON,
    PAGE_STATE_COUNT,
};

#define PAGE_STATE_NONE (-1)

// The steps of a page
enum {
    PAGE_STEP_START = 0,
    PAGE_STEP_INPUT = 100,
    PAGE_STEP_WAIT_RETURN = 200,
    PAGE_STEP_WAIT_RIGHT = 210,
    PAGE_STEP_WAIT_LEFT = 220,
    PAGE_STEP_LIST_SCROLL = 300,
    PAGE_STEP_LIST_WAIT_ARROW = 305,
    PAGE_STEP_LIST_WAIT_PRINT = 310,
    PAGE_STEP_LIST_BLINK = 320,
    PAGE_STEP_LIST_MENU = 400,
    PAGE_STEP_END = 10000,
};

// The series of a movie, which gives the color of its row and of the upper screen
typedef enum {
    SERIES_0,
    SERIES_1,
    SERIES_2,
    SERIES_3,
    SERIES_COUNT,
} PokestarBookSeries;

// What the menu of a movie returns
enum {
    MENU_FILM,
    MENU_DETAILS,
    MENU_QUIT,
};

// The label and text-format table slots are separate domains.
enum {
    LABEL_TITLE = 0,
    LABEL_PLOT = 1,
    LABEL_MISSION = 2,
    LABEL_CAST = 3,
    LABEL_HELD_ITEMS = 4,
    LABEL_ABILITY = 5,
    LABEL_ROLE = 6,
    LABEL_EMPTY = 7,
    LABEL_COUNT = 8,
};

enum {
    POKEMON_TEXT_NAME = 0,
    POKEMON_TEXT_MALE = 1,
    POKEMON_TEXT_FEMALE = 2,
    POKEMON_TEXT_LEVEL = 3,
    POKEMON_TEXT_ITEM = 4,
    POKEMON_TEXT_ABILITY = 5,
    POKEMON_TEXT_MOVE_1 = 6,
    POKEMON_TEXT_MOVE_2 = 7,
    POKEMON_TEXT_MOVE_3 = 8,
    POKEMON_TEXT_MOVE_4 = 9,
    POKEMON_TEXT_PAGE_SLASH = 10,
    POKEMON_TEXT_COUNT = 11,
};

// What the list input handler needs to update this frame.
enum {
    LIST_INPUT_NONE = 0,
    LIST_INPUT_SHOW_MOVIE = 1,
    LIST_INPUT_MOVED = 2,
};

// Touch-bar sequence IDs, named for their callers rather than their appearance.
enum {
    BAR_ANIM_RETURN = 1,
    BAR_ANIM_LEFT = 4,
    BAR_ANIM_RIGHT = 5,
    BAR_ANIM_RETURN_SELECTED = 9,
    BAR_ANIM_LEFT_SELECTED = 12,
    BAR_ANIM_RIGHT_SELECTED = 13,
    BAR_ANIM_LEFT_AT_START = 18,
    BAR_ANIM_RIGHT_AT_END = 19,
};

// Movie-file trainer columns: filming and watching, separate from cast-party sides.
enum {
    MOVIE_TRAINER_CLASS_FILM = 0,
    MOVIE_TRAINER_CLASS_WATCH = 1,
    MOVIE_TRAINER_CLASS_KIND_COUNT = 2,
};

#define ACTOR_ENTRY_FLAG_AUTO_ANIM 0x1
#define ACTOR_ENTRY_FLAG_FLIP_H 0x2
#define ACTOR_ENTRY_FLAG_FLIP_V 0x4
// The menu has not produced a selection yet, separate from POKESTAR_BOOK_CANCEL.
#define MENU_RESULT_PENDING (-1)

// A file to load to a palette or BG: where, which file, the offset and, for the palettes, the size
typedef struct {
    u8 target;
    u8 fileId;
    u8 offset;
    u8 extra;
} PokestarBookLoad;

// A file of the cell actors' resources and where its load goes in the work
typedef struct {
    s16 fileId;
    s16 slot;
    u16 offset;
    u16 count;
} PokestarBookActorResourceFile;

typedef struct {
    PokestarBookActorResourceFile palette;
    PokestarBookActorResourceFile chars;
    PokestarBookActorResourceFile cells;
    PokestarBookActorResourceFile anims;
} PokestarBookActorResource;

// The resources that a group of cell actors share, and the group that holds them
typedef struct {
    s16 paletteSlot;
    s16 charsSlot;
    s16 cellSlot;
    s16 count;
    s16 group;
} PokestarBookActorGroup;

typedef struct {
    u8 sequence;
    u8 priority;
    u8 bgPriority;
    u8 visible;
    u8 unk4;
    u8 flags;
    u8 positionIdx;
    u8 charsSlot;
} PokestarBookActorEntry;

// A text that is drawn as cell actors
typedef struct {
    u8 width;
    u8 height;
    u8 priority;
    u8 bgPriority;
    u8 visible;
    u8 paletteOffset;
    u8 positionIdx;
    u8 unk7;
} PokestarBookTextActorEntry;

typedef struct {
    u8 bg;
    u8 x;
    u8 y;
    u8 width;
    u8 height;
    u8 palette;
} PokestarBookWindowSetup;

// A heading of a page: its message in sPokestarBookLabelMessages, its window, whether it is dark and its message file
typedef struct {
    u16 message;
    u16 window;
    u16 dark;
    u16 msgData;
} PokestarBookLabel;

// A movie's data in arc 269, of which only the trainer classes matter here: those of the side that films and of the
// one that watches, for each sex of the player
typedef struct {
    u8 unk0[0x18];
    s16 trainerClass[2][MOVIE_TRAINER_CLASS_KIND_COUNT];
} PokestarBookMovieFile;

// A movie of the list
typedef struct {
    u16 movie : 8;
    u16 series : 7;
    // Not filmed yet
    u16 isNew : 1;
} PokestarBookMovie;

// A Pokémon of a movie's cast
typedef struct {
    u32 species;
    u32 sex;
    u32 level;
    u32 item;
    u32 ability;
    u32 type1;
    u32 type2;
    u32 moves[MOVE_COUNT];
    u32 moveTypes[MOVE_COUNT];
} PokestarBookCastMember;

// The resources of the cell actors, by name and by slot
typedef union {
    struct {
        u32 barPalette;
        u32 barChars;
        u32 barCells;
        u32 pokemonIconPalette;
        u32 pokemonIconChars[POKEMON_ICON_COUNT];
        u32 pokemonIconCells;
        u32 typeIconPalette;
        u32 typeIconChars[TYPE_ICON_COUNT];
        u32 typeIconCells;
        u32 trainerPalette;
        u32 trainerChars;
        u32 trainerCells;
        u32 markPalette;
        u32 markChars;
        u32 markCells;
        u32 fontPalette;
    } named;
    u32 slots[RESOURCE_COUNT];
} PokestarBookResources;

typedef struct PokestarBookWork PokestarBookWork;

struct PokestarBookWork {
    u16 heapId;
    PokestarBookResources resources;
    CellActor *barActors[BAR_ACTOR_COUNT];
    CellActor *pokemonIcons[POKEMON_ICON_COUNT];
    CellActor *typeIcons[TYPE_ICON_COUNT];
    CellActor *trainerActors[TRAINER_ACTOR_COUNT];
    CellActor *markActors[MARK_ACTOR_COUNT];
    PokestarBookGraphic *graphic;
    PokestarBookParam *param;
    Font *font;
    Font *smallFont;
    PrintQueue *printQueue;
    // The windows of the lower screen, then those of the upper screen
    PrintWindow subWindows[WINDOW_COUNT];
    PrintWindow mainWindows[WINDOW_COUNT];
    MsgData *msgData[MESSAGE_DATA_COUNT];
    WordSet *wordSet;
    BmpOamSys *bmpOam;
    GFLBitmap *textBitmaps[TEXT_ACTOR_COUNT];
    BmpOamActor *textActors[TEXT_ACTOR_COUNT];
    FrameList *list;
    AppTaskMenu *menu;
    AppTaskMenuItem menuItems[MENU_ITEM_COUNT];
    AppTaskMenuRes *menuResource;
    s32 step;
    u32 pageState;
    s32 pageStep;
    s32 page;
    s32 nextPageState;
    u32 flags;
    // The windows that were put on their BG, a bit each
    u32 subShown;
    u32 mainShown;
    // The list's item under the cursor, the count of its items, its cursor's row and its first row
    s32 selected;
    s32 movieCount;
    s32 cursorPos;
    s32 scroll;
    // The page of the details: 0 for the cast, then a page for each Pokémon
    s32 castPage;
    s32 result;
    s32 trainerClass;
    // The new marks that show, a bit each
    u32 newMarks;
    s32 lastScroll;
    // The positions of the actors, an x and a y each
    s16 *positions;
    s32 castCount;
    s32 castIdx;
    PokeParty *party;
    PokestarBookCastMember cast[CAST_COUNT];
    PokestarBookMovie movies[LIST_MOVIE_COUNT];
    // The name of the player's role in each movie
    StrBuf *roleNames[LIST_MOVIE_COUNT];
    // The palettes of each series of movies, for the upper screen
    void *paletteFiles[SERIES_COUNT];
    NNSG2dPaletteData *palettes[SERIES_COUNT];
    void *textPaletteFiles[SERIES_COUNT];
    NNSG2dPaletteData *textPalettes[SERIES_COUNT];
    s32 blendAlpha1;
    s32 blendAlpha2;
    u32 unk548;
};

typedef void (*PokestarBookPageFunction)(PokestarBookWork *wk);

static BOOL PokestarBook_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PokestarBook_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PokestarBook_Main(GameProc *proc, u32 *state, void *param, void *work);
static void PokestarBook_InitScreen(PokestarBookWork *wk);
static void PokestarBook_Step(PokestarBookWork *wk);
static void PokestarBook_FreeScreen(PokestarBookWork *wk);
static void PokestarBook_StepSequence(PokestarBookWork *wk);
static void PokestarBook_RunSequence(PokestarBookWork *wk);
static s16 PokestarBook_GetPosition(PokestarBookWork *wk, u32 index);
static void PokestarBook_LoadGraphics(PokestarBookWork *wk);
static void PokestarBook_LoadTouchBarBG(PokestarBookWork *wk, u32 bg, u32 palette);
static void PokestarBook_LoadPoster(PokestarBookWork *wk, u32 graphicIdx, BOOL deferred);
static void PokestarBook_LoadFontPalette(PokestarBookWork *wk, u32 surface);
static void PokestarBook_LoadBarResource(PokestarBookWork *wk, u32 surface);
static void PokestarBook_LoadPokemonIconResource(PokestarBookWork *wk);
static void PokestarBook_SetPokemonIcon(PokestarBookWork *wk, u32 slot, u32 species, u32 sex);
static void PokestarBook_LoadTypeIconResource(PokestarBookWork *wk);
static void PokestarBook_SetTypeIcon(PokestarBookWork *wk, u32 slot, u32 unused, u32 type);
static void PokestarBook_LoadTrainerResource(PokestarBookWork *wk, u32 surface, u32 trainerClass);
static void PokestarBook_SetTrainer(PokestarBookWork *wk, u32 trainerClass);
static void PokestarBook_LoadActorResources(PokestarBookWork *wk, u32 surface, const PokestarBookActorResource *res);
static void PokestarBook_CreateActors(PokestarBookWork *wk, u32 surface, const PokestarBookActorEntry *entries,
                                      const PokestarBookActorGroup *group);
static void PokestarBook_InitActors(PokestarBookWork *wk);
static void PokestarBook_FreeActors(PokestarBookWork *wk);
static void PokestarBook_PlayAnim(PokestarBookWork *wk, int group, int index, u32 sequence);
static void PokestarBook_SetActorVisible(PokestarBookWork *wk, int group, int index, BOOL visible);
static BOOL PokestarBook_IsActorAnimating(PokestarBookWork *wk, int group, int index);
static void PokestarBook_CreateTextActors(PokestarBookWork *wk, u32 surface, const PokestarBookTextActorEntry *entries,
                                          u32 paletteSlot);
static void PokestarBook_PrintTextActor(PokestarBookWork *wk, int index, const StrBuf *stringBuffer, s32 x, s32 y);
static void PokestarBook_SetTextActorVisible(PokestarBookWork *wk, int index, BOOL visible);
static void PokestarBook_CreateWindows(PokestarBookWork *wk, BOOL isSub, u32 page);
static void PokestarBook_FreeWindows(PokestarBookWork *wk, BOOL isSub);
static void PokestarBook_UpdateText(PokestarBookWork *wk);
static void PokestarBook_PrintText(PokestarBookWork *wk, BOOL isSub, u32 window, s32 x, s32 y,
                                   const StrBuf *stringBuffer, u32 align, u16 color, BOOL keep);
static u16 PokestarBook_GetAlignOffset(const StrBuf *stringBuffer, Font *font, u32 align);
static void PokestarBook_FillWindow(PokestarBookWork *wk, BOOL isSub, u32 window, u32 color);
static void PokestarBook_ScrollBG(PokestarBookWork *wk, u32 page);
static void PokestarBook_PrintLabels(PokestarBookWork *wk, BOOL isSub, u32 page);
static void PokestarBook_UpdateScroll(PokestarBookWork *wk);
static void PokestarBook_EnterList(PokestarBookWork *wk);
static void PokestarBook_RunList(PokestarBookWork *wk);
static void PokestarBook_LeaveList(PokestarBookWork *wk);
static void PokestarBook_ListInput(PokestarBookWork *wk);
static void PokestarBook_PrintMovie(PokestarBookWork *wk, BOOL keepLabels);
static void PokestarBook_SetArrows(PokestarBookWork *wk, s32 first, s32 last, s32 current);
static void PokestarBook_EnterCast(PokestarBookWork *wk);
static void PokestarBook_RunCast(PokestarBookWork *wk);
static void PokestarBook_LeaveCast(PokestarBookWork *wk);
static void PokestarBook_CastInput(PokestarBookWork *wk);
static void PokestarBook_PrintCast(PokestarBookWork *wk, BOOL keepLabels);
static void PokestarBook_ShowCast(PokestarBookWork *wk, u32 unused);
static void PokestarBook_EnterPokemon(PokestarBookWork *wk);
static void PokestarBook_RunPokemon(PokestarBookWork *wk);
static void PokestarBook_LeavePokemon(PokestarBookWork *wk);
static void PokestarBook_PokemonInput(PokestarBookWork *wk);
static void PokestarBook_PrintPokemon(PokestarBookWork *wk, BOOL keepLabels);
static void PokestarBook_ShowPokemon(PokestarBookWork *wk, u32 unused);
static void PokestarBook_HideActors(PokestarBookWork *wk, BOOL keepText);
static BOOL PokestarBook_RunPage(PokestarBookWork *wk);
static void PokestarBook_ChangePage(PokestarBookWork *wk);
static void PokestarBook_TurnCastPage(PokestarBookWork *wk, BOOL back);
static void PokestarBook_PrintPageNumber(PokestarBookWork *wk);
static void PokestarBook_PlaceArrows(PokestarBookWork *wk, u32 page);
static s32 PokestarBook_ReadTouch(PokestarBookWork *wk, u32 page);
static void PokestarBook_LoadCast(PokestarBookWork *wk, u32 movie);
static void PokestarBook_FreeCast(PokestarBookWork *wk);
static void PokestarBook_ReadCast(PokestarBookWork *wk);
static void PokestarBook_ListMovies(PokestarBookWork *wk);
static s32 PokestarBook_GetMovie(PokestarBookWork *wk, s32 index);
static void PokestarBook_TransferSeriesPalette(PokestarBookWork *wk, u32 series);
static void PokestarBook_LoadSeriesPalettes(PokestarBookWork *wk);
static void PokestarBook_FreeSeriesPalettes(PokestarBookWork *wk);
static void PokestarBook_ShowMovie(PokestarBookWork *wk, BOOL force);
static void PokestarBook_CreateList(PokestarBookWork *wk);
static s32 PokestarBook_UpdateList(PokestarBookWork *wk);
static s32 PokestarBook_HandleListResult(PokestarBookWork *wk, u32 result);
static void PokestarBook_FreeList(PokestarBookWork *wk);
static void PokestarBook_ClearList(PokestarBookWork *wk);
static void PokestarBook_RecreateList(PokestarBookWork *wk);
static void PokestarBook_SaveListPosition(PokestarBookWork *wk);
static void PokestarBookList_Print(void *work, u32 index, PrintWindow *window, s16 y, BOOL firstBG);
static void PokestarBookList_Select(void *work, u32 index, BOOL moved);
static void PokestarBookList_Scroll(void *work, s16 delta);
static void PokestarBook_PrintListItem(PokestarBookWork *wk, u32 index, PrintWindow *window, MsgData *msgData);
static void PokestarBook_PrintCentered(PokestarBookWork *wk, PrintWindow *window, PrintQueue *queue, MsgData *msgData,
                                       u32 messageId, u16 color, s32 y);
static void PokestarBook_PrintItemTitle(PokestarBookWork *wk, PrintWindow *window, PrintQueue *queue, MsgData *msgData,
                                        u32 messageId);
static void PokestarBook_PrintQuestion(PokestarBookWork *wk);
static void PokestarBook_ClearQuestion(PokestarBookWork *wk);
static void PokestarBook_CreateMenu(PokestarBookWork *wk);
static void PokestarBook_FreeMenu(PokestarBookWork *wk);
static s32 PokestarBook_UpdateMenu(PokestarBookWork *wk);
static void PokestarBook_LoadTrainerClass(PokestarBookWork *wk, u32 movie);
static void PokestarBook_ShowScrollBar(PokestarBookWork *wk);
static void PokestarBook_UpdateScrollBar(PokestarBookWork *wk);
static void PokestarBook_UpdateNewMarks(PokestarBookWork *wk, BOOL reset);
static void PokestarBook_ScrollNewMarks(PokestarBookWork *wk, s16 delta);
static void PokestarBook_LoadRoleNames(PokestarBookWork *wk);
static void PokestarBook_FreeRoleNames(PokestarBookWork *wk);
static u32 PokestarBook_GetPosterGraphicIdx(PokestarBookWork *wk, u32 movie);
static void PokestarBook_Unused1(PokestarBookWork *wk);
static void PokestarBook_Unused2(PokestarBookWork *wk);

// The list's setup names its touch table, which is defined after it
static const FrameListTouch sPokestarBookListTouch[11];

// The message of a script that is the name of the player's role
static const u32 sPokestarBookRoleNameMessage[1] = { 1 };

// The first movie's title, plot and mission, which the others follow
static const s16 sPokestarBookMovieMessages[3] = {
    PokewoodLines_Text_BrycenMan,
    PokewoodLines_Text_HeroBattlesMaskedMan,
    PokewoodLines_Text_KnockOutOpponentEvery,
};

// The positions of the touch bar's arrows on the list page and on the others
static const s16 sPokestarBookArrowPositions[2][2] = { { 0, 1 }, { 18, 19 } };

static const TouchRect sPokestarBookListTouchRects[2] = { { 168, 184, 232, 248 }, { TOUCH_RECT_END, 0, 0, 0 } };

// The question of the menu, then its items
static const s16 sPokestarBookMenuMessages[1 + MENU_ITEM_COUNT] = {
    PokewoodLines_Text_FilmScript,
    PokewoodLines_Text_Film,
    PokewoodLines_Text_SeeDetails,
    PokewoodLines_Text_Quit,
};

static const PokestarBookActorGroup sPokestarBookPokemonIconGroup = {
    RESOURCE_POKEMON_ICON_PALETTE, 0, RESOURCE_POKEMON_ICON_CELLS, POKEMON_ICON_COUNT, GROUP_POKEMON_ICON,
};

static const PokestarBookActorGroup sPokestarBookTypeIconGroup = {
    RESOURCE_TYPE_ICON_PALETTE, 0, RESOURCE_TYPE_ICON_CELLS, TYPE_ICON_COUNT, GROUP_TYPE_ICON,
};

static const PokestarBookActorGroup sPokestarBookBarGroup = {
    RESOURCE_BAR_PALETTE, RESOURCE_BAR_CHARS, RESOURCE_BAR_CELLS, BAR_ACTOR_COUNT, GROUP_BAR,
};

static const PokestarBookActorGroup sPokestarBookMarkGroup = {
    RESOURCE_MARK_PALETTE, RESOURCE_MARK_CHARS, RESOURCE_MARK_CELLS, MARK_ACTOR_COUNT, GROUP_MARK,
};

static const PokestarBookActorGroup sPokestarBookTrainerGroup = {
    RESOURCE_TRAINER_PALETTE, 0, RESOURCE_TRAINER_CELLS, TRAINER_ACTOR_COUNT, GROUP_TRAINER,
};

static const PokestarBookWindowSetup sPokestarBookListWindows[2] = {
    { 4, 2, 1, 28, 4, 10 },
    { TABLE_END, 0, 0, 0, 0, 0 },
};

// Where the lower screen's BG 3 goes for each page
static const CellActorPosition sPokestarBookPageScrolls[3] = { { 0, 192 }, { 256, 0 }, { 0, 0 } };

static const PokestarBookLoad sPokestarBookScreenLoads[3] = {
    { 3, 38, 0, 0 },
    { 7, 37, 0, 0 },
    { TABLE_END, 0, 0, 0 },
};

static const PokestarBookLoad sPokestarBookCharLoads[3] = {
    { 3, 25, 0, 0 },
    { 7, 24, 0, 0 },
    { TABLE_END, 0, 0, 0 },
};

static const FrameListCallbacks sPokestarBookListCallbacks = {
    PokestarBookList_Print,
    PokestarBookList_Select,
    PokestarBookList_Scroll,
};

// The files of each series' palettes: the upper screen's, then its text's
static const s16 sPokestarBookSeriesPalettes[SERIES_COUNT][2] = { { 6, 16 }, { 7, 17 }, { 8, 18 }, { 9, 19 } };

static const PokestarBookLabel sPokestarBookListLabels[2] = {
    { LABEL_EMPTY, 0, FALSE, MESSAGE_LINES },
    { LABEL_END, 0, 0, 0 },
};

static const PokestarBookActorEntry sPokestarBookTrainerActors[2] = {
    { 0, 0x30, 1, FALSE, 0, ACTOR_ENTRY_FLAG_AUTO_ANIM, 17, RESOURCE_TRAINER_CHARS },
    { TABLE_END, 0, 0, 0, 0, 0, 0, 0 },
};

static const TouchRect sPokestarBookCastTouchRects[4] = {
    { 168, 184, 96, 112 },
    { 168, 184, 148, 164 },
    { 168, 184, 232, 248 },
    { TOUCH_RECT_END, 0, 0, 0 },
};

static const TouchRect sPokestarBookPokemonTouchRects[4] = {
    { 168, 184, 96, 112 },
    { 168, 184, 148, 164 },
    { 168, 184, 232, 248 },
    { TOUCH_RECT_END, 0, 0, 0 },
};

static const s16 sPokestarBookLabelMessages[LABEL_COUNT] = {
    PokewoodLines_Text_Title,     PokewoodLines_Text_Plot,    PokewoodLines_Text_Mission, PokewoodLines_Text_Cast,
    PokewoodLines_Text_HeldItems, PokewoodLines_Text_Ability, PokewoodLines_Text_Role,    PokewoodLines_Text_Empty_3,
};

static const PokestarBookLoad sPokestarBookPaletteLoads[4] = {
    { PALTYPE_MAIN_BG, 9, 0, 0 },
    { PALTYPE_MAIN_BG, 44, 9, 1 },
    { PALTYPE_SUB_BG, 5, 6, 2 },
    { TABLE_END, 0, 0, 0 },
};

// The messages of a Pokémon's page: its name, the marks of its sex, its level, its item, its Ability, its moves and
// the slash of the page number
static const s16 sPokestarBookPokemonMessages[POKEMON_TEXT_COUNT] = {
    PokewoodLines_Text_Empty_3,  PokewoodLines_Text_Empty_4,  PokewoodLines_Text_Empty_5,  PokewoodLines_Text_Lv,
    PokewoodLines_Text_Empty_6,  PokewoodLines_Text_Empty_7,  PokewoodLines_Text_Empty_8,  PokewoodLines_Text_Empty_9,
    PokewoodLines_Text_Empty_10, PokewoodLines_Text_Empty_11, PokewoodLines_Text_Empty_12,
};

static const PokestarBookLabel sPokestarBookCastLabels[3] = {
    { LABEL_CAST, 0, FALSE, MESSAGE_LINES },
    { LABEL_ROLE, 1, TRUE, MESSAGE_LINES },
    { LABEL_END, 0, 0, 0 },
};

static const PokestarBookWindowSetup sPokestarBookCastWindows[5] = {
    { 4, 2, 1, 28, 2, 10 },  { 4, 1, 15, 15, 2, 13 },      { 4, 1, 17, 15, 2, 13 },
    { 4, 1, 19, 15, 2, 13 }, { TABLE_END, 0, 0, 0, 0, 0 },
};

static const PokestarBookLabel sPokestarBookMovieLabels[4] = {
    { LABEL_TITLE, 0, FALSE, MESSAGE_LINES },
    { LABEL_PLOT, 1, FALSE, MESSAGE_LINES },
    { LABEL_MISSION, 2, FALSE, MESSAGE_LINES },
    { LABEL_END, 0, 0, 0 },
};

static const PokestarBookLabel sPokestarBookPokemonLabels[4] = {
    { LABEL_CAST, 0, FALSE, MESSAGE_LINES },
    { LABEL_HELD_ITEMS, 3, TRUE, MESSAGE_LINES },
    { LABEL_ABILITY, 9, TRUE, MESSAGE_LINES },
    { LABEL_END, 0, 0, 0 },
};

static const PokestarBookActorEntry sPokestarBookBarActors[4] = {
    { BAR_ANIM_RETURN, 0x30, 1, TRUE, 0, ACTOR_ENTRY_FLAG_AUTO_ANIM, 3, RESOURCE_BAR_CHARS },
    { BAR_ANIM_LEFT, 0x30, 1, TRUE, 0, ACTOR_ENTRY_FLAG_AUTO_ANIM, 0, RESOURCE_BAR_CHARS },
    { BAR_ANIM_RIGHT, 0x30, 1, TRUE, 0, ACTOR_ENTRY_FLAG_AUTO_ANIM, 1, RESOURCE_BAR_CHARS },
    { TABLE_END, 0, 0, 0, 0, 0, 0, 0 },
};

static const PokestarBookActorResource sPokestarBookMarkResource = {
    { 2, RESOURCE_MARK_PALETTE, 0x1a0, 2 },
    { 21, RESOURCE_MARK_CHARS, 0, 0 },
    { 27, RESOURCE_MARK_CELLS, 0, 0 },
    { 39, -1, 0, 0 },
};

static const PokestarBookTextActorEntry sPokestarBookTextActors[TEXT_ACTOR_COUNT + 1] = {
    { 2, 2, 0x38, 1, TRUE, 0, 20, 0 },
    { 2, 2, 0x38, 1, TRUE, 0, 21, 0 },
    { 2, 2, 0x38, 1, TRUE, 0, 22, 0 },
    { TABLE_END, 0, 0, 0, 0, 0, 0, 0 },
};

static const FrameListSetup sPokestarBookListSetup = {
    { 6, FRAMELIST_BG_NONE, 2, 0, 28, 3, 2, 0, 26, 3, 0, { 24, 12, 8, 6, 4, 3 }, 1, 8, 0 },
    LIST_ROWS,
    4,
    0,
    LIST_ROWS,
    0,
    sPokestarBookListTouch,
    NULL,
    NULL,
};

// The series of each movie, which gives the color of its row and of the upper screen
static const u8 sPokestarBookSeries[MOVIE_COUNT] = {
    SERIES_0, SERIES_0, SERIES_0, SERIES_0, SERIES_0, SERIES_0, SERIES_0, SERIES_1, SERIES_1, SERIES_1, SERIES_1,
    SERIES_1, SERIES_1, SERIES_1, SERIES_1, SERIES_1, SERIES_1, SERIES_1, SERIES_2, SERIES_2, SERIES_2, SERIES_2,
    SERIES_2, SERIES_2, SERIES_2, SERIES_2, SERIES_2, SERIES_2, SERIES_3, SERIES_3, SERIES_3, SERIES_3, SERIES_3,
    SERIES_3, SERIES_3, SERIES_3, SERIES_3, SERIES_3, SERIES_3, SERIES_0, SERIES_0,
};

// The graphics of each movie's poster
static const u8 sPokestarBookPosterGraphics[MOVIE_COUNT] = {
    0, 11, 11, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3,  4,  4,  4,  5,  5, 5,
    6, 6,  6,  7, 7, 7, 7, 8, 8, 8, 9, 9, 9, 9, 10, 10, 10, 10, 12, 0,
};

static const PokestarBookWindowSetup sPokestarBookMainWindows[7] = {
    { 1, 2, 1, 28, 2, 5 }, { 1, 2, 5, 28, 2, 6 },  { 1, 2, 12, 28, 2, 6 },       { 1, 2, 3, 28, 2, 7 },
    { 1, 3, 7, 28, 4, 7 }, { 1, 3, 14, 28, 4, 7 }, { TABLE_END, 0, 0, 0, 0, 0 },
};

static const PokestarBookLoad sPokestarBookPosterChars[14] = {
    { 2, 0x2d, 0, 0 }, { 2, 0x2e, 0, 0 }, { 2, 0x2f, 0, 0 }, { 2, 0x30, 0, 0 },      { 2, 0x31, 0, 0 },
    { 2, 0x32, 0, 0 }, { 2, 0x33, 0, 0 }, { 2, 0x34, 0, 0 }, { 2, 0x35, 0, 0 },      { 2, 0x36, 0, 0 },
    { 2, 0x37, 0, 0 }, { 2, 0x38, 0, 0 }, { 2, 0x39, 0, 0 }, { TABLE_END, 0, 0, 0 },
};

static const PokestarBookLoad sPokestarBookPosterScreens[14] = {
    { 2, 0x3a, 0, 0 }, { 2, 0x3b, 0, 0 }, { 2, 0x3c, 0, 0 }, { 2, 0x3d, 0, 0 },      { 2, 0x3e, 0, 0 },
    { 2, 0x3f, 0, 0 }, { 2, 0x40, 0, 0 }, { 2, 0x41, 0, 0 }, { 2, 0x42, 0, 0 },      { 2, 0x43, 0, 0 },
    { 2, 0x44, 0, 0 }, { 2, 0x45, 0, 0 }, { 2, 0x46, 0, 0 }, { TABLE_END, 0, 0, 0 },
};

// clang-format off
static const PokestarBookActorEntry sPokestarBookTypeIconActors[TYPE_ICON_COUNT + 1] = {
    { 0, 0x30, 1, FALSE, 0, ACTOR_ENTRY_FLAG_AUTO_ANIM, 11, RESOURCE_TYPE_ICON_CHARS },     { 0, 0x30, 1, FALSE, 0, ACTOR_ENTRY_FLAG_AUTO_ANIM, 12, RESOURCE_TYPE_ICON_CHARS + 1 },
    { 0, 0x30, 1, FALSE, 0, ACTOR_ENTRY_FLAG_AUTO_ANIM, 13, RESOURCE_TYPE_ICON_CHARS + 2 }, { 0, 0x30, 1, FALSE, 0, ACTOR_ENTRY_FLAG_AUTO_ANIM, 14, RESOURCE_TYPE_ICON_CHARS + 3 },
    { 0, 0x30, 1, FALSE, 0, ACTOR_ENTRY_FLAG_AUTO_ANIM, 15, RESOURCE_TYPE_ICON_CHARS + 4 }, { 0, 0x30, 1, FALSE, 0, ACTOR_ENTRY_FLAG_AUTO_ANIM, 16, RESOURCE_TYPE_ICON_CHARS + 5 },
    { TABLE_END, 0, 0, 0, 0, 0, 0, 0 },
};

// clang-format on

const GameProcFunctions POKESTAR_BOOK_PROC_FUNCTIONS = { PokestarBook_Init, PokestarBook_Main, PokestarBook_Exit };

static const PokestarBookActorEntry sPokestarBookPokemonIconActors[POKEMON_ICON_COUNT + 1] = {
    { 1, 0x28, 1, FALSE, 0, 0, 4, RESOURCE_POKEMON_ICON_CHARS },
    { 1, 0x28, 1, FALSE, 0, 0, 5, RESOURCE_POKEMON_ICON_CHARS + 1 },
    { 1, 0x28, 1, FALSE, 0, 0, 6, RESOURCE_POKEMON_ICON_CHARS + 2 },
    { 1, 0x28, 1, FALSE, 0, 0, 7, RESOURCE_POKEMON_ICON_CHARS + 3 },
    { 1, 0x28, 1, FALSE, 0, 0, 8, RESOURCE_POKEMON_ICON_CHARS + 4 },
    { 1, 0x28, 1, FALSE, 0, 0, 9, RESOURCE_POKEMON_ICON_CHARS + 5 },
    { 1, 0x28, 1, FALSE, 0, 0, 10, RESOURCE_POKEMON_ICON_CHARS + 6 },
    { TABLE_END, 0, 0, 0, 0, 0, 0, 0 },
};

// clang-format off
static const PokestarBookWindowSetup sPokestarBookPokemonWindows[12] = {
    { 4, 2, 1, 28, 2, 10 },  { 4, 1, 6, 10, 2, 13 },  { 4, 2, 11, 10, 2, 13 }, { 4, 4, 15, 12, 2, 13 },
    { 4, 13, 15, 12, 2, 13 }, { 4, 16, 4, 12, 2, 13 }, { 4, 16, 7, 12, 2, 13 }, { 4, 16, 10, 12, 2, 13 },
    { 4, 16, 13, 12, 2, 13 }, { 4, 4, 17, 12, 2, 13 }, { 4, 13, 17, 12, 2, 13 }, { TABLE_END, 0, 0, 0, 0, 0 },
};

// clang-format on

// The list's touch table when all its movies fit, with no scroll bar
// clang-format off
static const FrameListTouch sPokestarBookShortListTouch[10] = {
    { { 0, 23, 16, 231 }, FRAMELIST_TOUCH_ITEM_DECIDE },
    { { 24, 47, 16, 231 }, FRAMELIST_TOUCH_ITEM_DECIDE },
    { { 48, 71, 16, 231 }, FRAMELIST_TOUCH_ITEM_DECIDE },
    { { 72, 95, 16, 231 }, FRAMELIST_TOUCH_ITEM_DECIDE },
    { { 96, 119, 16, 231 }, FRAMELIST_TOUCH_ITEM_DECIDE },
    { { 120, 143, 16, 231 }, FRAMELIST_TOUCH_ITEM_DECIDE },
    { { 144, 167, 16, 231 }, FRAMELIST_TOUCH_ITEM_DECIDE },
    { { 168, 192, 136, 160 }, FRAMELIST_TOUCH_PAGE_UP },
    { { 168, 192, 168, 192 }, FRAMELIST_TOUCH_PAGE_DOWN },
    { { TOUCH_RECT_END, 0, 0, 0 }, 0 },
};

// clang-format on

static const FrameListTouch sPokestarBookListTouch[11] = {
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

static const PokestarBookActorEntry sPokestarBookMarkActors[MARK_ACTOR_COUNT + 1] = {
    { 2, 0x30, 1, FALSE, 0, ACTOR_ENTRY_FLAG_AUTO_ANIM, 23, RESOURCE_MARK_CHARS },
    { 0, 0x30, 1, FALSE, 0, ACTOR_ENTRY_FLAG_AUTO_ANIM, 24, RESOURCE_MARK_CHARS },
    { 1, 0x30, 2, FALSE, 0, ACTOR_ENTRY_FLAG_AUTO_ANIM, 25, RESOURCE_MARK_CHARS },
    { 1, 0x30, 2, FALSE, 0, ACTOR_ENTRY_FLAG_AUTO_ANIM, 26, RESOURCE_MARK_CHARS },
    { 1, 0x30, 2, FALSE, 0, ACTOR_ENTRY_FLAG_AUTO_ANIM, 27, RESOURCE_MARK_CHARS },
    { 1, 0x30, 2, FALSE, 0, ACTOR_ENTRY_FLAG_AUTO_ANIM, 28, RESOURCE_MARK_CHARS },
    { 1, 0x30, 2, FALSE, 0, ACTOR_ENTRY_FLAG_AUTO_ANIM, 29, RESOURCE_MARK_CHARS },
    { 1, 0x30, 2, FALSE, 0, ACTOR_ENTRY_FLAG_AUTO_ANIM, 30, RESOURCE_MARK_CHARS },
    { 1, 0x30, 2, FALSE, 0, ACTOR_ENTRY_FLAG_AUTO_ANIM, 31, RESOURCE_MARK_CHARS },
    { 1, 0x30, 2, FALSE, 0, ACTOR_ENTRY_FLAG_AUTO_ANIM, 32, RESOURCE_MARK_CHARS },
    { 1, 0x30, 2, FALSE, 0, ACTOR_ENTRY_FLAG_AUTO_ANIM, 33, RESOURCE_MARK_CHARS },
    { TABLE_END, 0, 0, 0, 0, 0, 0, 0 },
};

// The scripts of each movie, for a boy and then for a girl
// clang-format off
static const u16 sPokestarBookScriptBanks[MOVIE_COUNT * 2] = {
    TEXT_BANK_POKEWOOD_BOOK_MOVIE_00_BOY, TEXT_BANK_POKEWOOD_BOOK_MOVIE_00_GIRL,
    TEXT_BANK_POKEWOOD_BOOK_MOVIE_01_BOY, TEXT_BANK_POKEWOOD_BOOK_MOVIE_01_GIRL,
    TEXT_BANK_POKEWOOD_BOOK_MOVIE_02_BOY, TEXT_BANK_POKEWOOD_BOOK_MOVIE_02_GIRL,
    TEXT_BANK_POKEWOOD_BOOK_MOVIE_03_BOY, TEXT_BANK_POKEWOOD_BOOK_MOVIE_03_GIRL,
    TEXT_BANK_POKEWOOD_BOOK_MOVIE_04_BOY, TEXT_BANK_POKEWOOD_BOOK_MOVIE_04_GIRL,
    TEXT_BANK_POKEWOOD_BOOK_MOVIE_05_BOY, TEXT_BANK_POKEWOOD_BOOK_MOVIE_05_GIRL,
    TEXT_BANK_POKEWOOD_BOOK_MOVIE_06_BOY, TEXT_BANK_POKEWOOD_BOOK_MOVIE_06_GIRL,
    TEXT_BANK_POKEWOOD_BOOK_MOVIE_07_BOY, TEXT_BANK_POKEWOOD_BOOK_MOVIE_07_GIRL,
    TEXT_BANK_POKEWOOD_BOOK_MOVIE_08_BOY, TEXT_BANK_POKEWOOD_BOOK_MOVIE_08_GIRL,
    TEXT_BANK_POKEWOOD_BOOK_MOVIE_09_BOY, TEXT_BANK_POKEWOOD_BOOK_MOVIE_09_GIRL,
    TEXT_BANK_POKEWOOD_BOOK_MOVIE_10_BOY, TEXT_BANK_POKEWOOD_BOOK_MOVIE_10_GIRL,
    TEXT_BANK_POKEWOOD_BOOK_MOVIE_11_BOY, TEXT_BANK_POKEWOOD_BOOK_MOVIE_11_GIRL,
    TEXT_BANK_POKEWOOD_BOOK_MOVIE_12_BOY, TEXT_BANK_POKEWOOD_BOOK_MOVIE_12_GIRL,
    TEXT_BANK_POKEWOOD_BOOK_MOVIE_13_BOY, TEXT_BANK_POKEWOOD_BOOK_MOVIE_13_GIRL,
    TEXT_BANK_POKEWOOD_BOOK_MOVIE_14_BOY, TEXT_BANK_POKEWOOD_BOOK_MOVIE_14_GIRL,
    TEXT_BANK_POKEWOOD_BOOK_MOVIE_15_BOY, TEXT_BANK_POKEWOOD_BOOK_MOVIE_15_GIRL,
    TEXT_BANK_POKEWOOD_BOOK_MOVIE_16_BOY, TEXT_BANK_POKEWOOD_BOOK_MOVIE_16_GIRL,
    TEXT_BANK_POKEWOOD_BOOK_MOVIE_17_BOY, TEXT_BANK_POKEWOOD_BOOK_MOVIE_17_GIRL,
    TEXT_BANK_POKEWOOD_BOOK_MOVIE_18_BOY, TEXT_BANK_POKEWOOD_BOOK_MOVIE_18_GIRL,
    TEXT_BANK_POKEWOOD_BOOK_MOVIE_19_BOY, TEXT_BANK_POKEWOOD_BOOK_MOVIE_19_GIRL,
    TEXT_BANK_POKEWOOD_BOOK_MOVIE_20_BOY, TEXT_BANK_POKEWOOD_BOOK_MOVIE_20_GIRL,
    TEXT_BANK_POKEWOOD_BOOK_MOVIE_21_BOY, TEXT_BANK_POKEWOOD_BOOK_MOVIE_21_GIRL,
    TEXT_BANK_POKEWOOD_BOOK_MOVIE_22_BOY, TEXT_BANK_POKEWOOD_BOOK_MOVIE_22_GIRL,
    TEXT_BANK_POKEWOOD_BOOK_MOVIE_23_BOY, TEXT_BANK_POKEWOOD_BOOK_MOVIE_23_GIRL,
    TEXT_BANK_POKEWOOD_BOOK_MOVIE_24_BOY, TEXT_BANK_POKEWOOD_BOOK_MOVIE_24_GIRL,
    TEXT_BANK_POKEWOOD_BOOK_MOVIE_25_BOY, TEXT_BANK_POKEWOOD_BOOK_MOVIE_25_GIRL,
    TEXT_BANK_POKEWOOD_BOOK_MOVIE_26_BOY, TEXT_BANK_POKEWOOD_BOOK_MOVIE_26_GIRL,
    TEXT_BANK_POKEWOOD_BOOK_MOVIE_27_BOY, TEXT_BANK_POKEWOOD_BOOK_MOVIE_27_GIRL,
    TEXT_BANK_POKEWOOD_BOOK_MOVIE_28_BOY, TEXT_BANK_POKEWOOD_BOOK_MOVIE_28_GIRL,
    TEXT_BANK_POKEWOOD_BOOK_MOVIE_29_BOY, TEXT_BANK_POKEWOOD_BOOK_MOVIE_29_GIRL,
    TEXT_BANK_POKEWOOD_BOOK_MOVIE_30_BOY, TEXT_BANK_POKEWOOD_BOOK_MOVIE_30_GIRL,
    TEXT_BANK_POKEWOOD_BOOK_MOVIE_31_BOY, TEXT_BANK_POKEWOOD_BOOK_MOVIE_31_GIRL,
    TEXT_BANK_POKEWOOD_BOOK_MOVIE_32_BOY, TEXT_BANK_POKEWOOD_BOOK_MOVIE_32_GIRL,
    TEXT_BANK_POKEWOOD_BOOK_MOVIE_33_GIRL, TEXT_BANK_POKEWOOD_BOOK_MOVIE_33_BOY,
    TEXT_BANK_POKEWOOD_BOOK_MOVIE_34_GIRL, TEXT_BANK_POKEWOOD_BOOK_MOVIE_34_BOY,
    TEXT_BANK_POKEWOOD_BOOK_MOVIE_35_GIRL, TEXT_BANK_POKEWOOD_BOOK_MOVIE_35_BOY,
    TEXT_BANK_POKEWOOD_BOOK_MOVIE_36_GIRL, TEXT_BANK_POKEWOOD_BOOK_MOVIE_36_BOY,
    TEXT_BANK_POKEWOOD_BOOK_MOVIE_37_GIRL, TEXT_BANK_POKEWOOD_BOOK_MOVIE_37_BOY,
    TEXT_BANK_POKEWOOD_BOOK_MOVIE_38_GIRL, TEXT_BANK_POKEWOOD_BOOK_MOVIE_38_BOY,
    TEXT_BANK_POKEWOOD_BOOK_MOVIE_39_GIRL, TEXT_BANK_POKEWOOD_BOOK_MOVIE_39_BOY,
    TEXT_BANK_POKEWOOD_BOOK_MOVIE_40_GIRL, TEXT_BANK_POKEWOOD_BOOK_MOVIE_40_BOY,
};

// clang-format on

static const PokestarBookWindowSetup *sPokestarBookSubWindows[3] = {
    sPokestarBookListWindows,
    sPokestarBookCastWindows,
    sPokestarBookPokemonWindows,
};

static const TouchRect *sPokestarBookTouchRects[3] = {
    sPokestarBookListTouchRects,
    sPokestarBookCastTouchRects,
    sPokestarBookPokemonTouchRects,
};

// The headings of the upper screen, then those of each page of the lower screen
static const PokestarBookLabel *sPokestarBookLabels[4] = {
    sPokestarBookMovieLabels,
    sPokestarBookListLabels,
    sPokestarBookCastLabels,
    sPokestarBookPokemonLabels,
};

// clang-format off
static PokestarBookPageFunction sPokestarBookPageFuncs[PAGE_STATE_COUNT] = {
    PokestarBook_EnterList,    PokestarBook_RunList,    PokestarBook_LeaveList,
    PokestarBook_EnterCast,    PokestarBook_RunCast,    PokestarBook_LeaveCast,
    PokestarBook_EnterPokemon, PokestarBook_RunPokemon, PokestarBook_LeavePokemon,
};

// clang-format on

static BOOL PokestarBook_Init(GameProc *proc, u32 *state, void *param, void *work) {
    PokestarBookWork *wk;

    GFL_OvlLoad(OVERLAY_APP_UI);
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_POKESTAR_BOOK, 0x38000);
    wk = GFL_ProcInitSubsystem(proc, sizeof(PokestarBookWork), HEAPID_POKESTAR_BOOK);
    MI_CpuFill8(wk, 0, sizeof(PokestarBookWork));
    wk->heapId = HEAPID_POKESTAR_BOOK;
    wk->param = param;
    wk->graphic = PokestarBookGraphic_Create(GX_DISP_SELECT_MAIN_SUB, wk->heapId);
    wk->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, wk->heapId);
    wk->smallFont = GFL_FontCreate(ARCID_FONT, 3, 0, FALSE, wk->heapId);
    wk->printQueue = PrintQueue_CreateDefault(wk->heapId);
    wk->wordSet = GFL_WordSetSystemCreate(8, 64, wk->heapId);
    wk->menu = NULL;
    wk->menuResource = AppTaskMenuResource_Create(4, 11, wk->font, wk->printQueue, wk->heapId);
    PokestarBook_InitScreen(wk);
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_BLACK, 6, 1, wk->heapId);
    return TRUE;
}

static BOOL PokestarBook_Exit(GameProc *proc, u32 *state, void *param, void *work) {
    PokestarBookWork *wk = work;
    HeapID heapId;

    if (!PrintQueue_IsEmpty(wk->printQueue)) {
        return FALSE;
    }
    if (wk->param->result != NULL) {
        *wk->param->result = wk->result;
    }
    PokestarBook_FreeScreen(wk);
    AppTaskMenuResource_Free(wk->menuResource);
    GFL_WordSetSystemFree(wk->wordSet);
    PrintQueue_Free(wk->printQueue);
    GFL_FontFree(wk->font);
    GFL_FontFree(wk->smallFont);
    PokestarBookGraphic_Free(wk->graphic);
    heapId = wk->heapId;
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(heapId);
    GFL_OvlUnload(OVERLAY_APP_UI);
    return TRUE;
}

enum {
    MAIN_STATE_WIPE_IN,
    MAIN_STATE_RUN,
    MAIN_STATE_START_WIPE_OUT,
    MAIN_STATE_WIPE_OUT,
};

static BOOL PokestarBook_Main(GameProc *proc, u32 *state, void *param, void *work) {
    PokestarBookWork *wk = work;

    switch (*state) {
    case MAIN_STATE_WIPE_IN:
        if (GFL_WipeIsFinished()) {
            (*state)++;
            wk->flags |= FLAG_WIPE_IN_DONE;
        }
        break;
    case MAIN_STATE_RUN:
        if (wk->step == STEP_END) {
            (*state)++;
        }
        break;
    case MAIN_STATE_START_WIPE_OUT:
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_BLACK, 6, 1, wk->heapId);
        (*state)++;
        break;
    case MAIN_STATE_WIPE_OUT:
        if (GFL_WipeIsFinished()) {
            return TRUE;
        }
        break;
    }
    PokestarBook_Step(wk);
    PokestarBook_UpdateText(wk);
    PokestarBookGraphic_Update(wk->graphic);
    PokestarBookGraphic_Begin3D(wk->graphic);
    PokestarBookGraphic_End3D(wk->graphic);
    return FALSE;
}

static void PokestarBook_InitScreen(PokestarBookWork *wk) {
    int i;
    ArcTool *arc;

    wk->step = STEP_START;
    wk->pageState = PAGE_STATE_ENTER_LIST;
    wk->pageStep = PAGE_STEP_START;
    wk->page = PAGE_LIST;
    wk->nextPageState = PAGE_STATE_ENTER_LIST;
    wk->flags = 0;
    wk->subShown = 0;
    wk->mainShown = 0;
    wk->selected = 0;
    wk->movieCount = 20;
    wk->cursorPos = 0;
    wk->scroll = 0;
    wk->castPage = 0;
    wk->result = POKESTAR_BOOK_CANCEL;
    wk->trainerClass = 0;
    wk->newMarks = 0;
    wk->lastScroll = -1;
    wk->castCount = 1;
    wk->castIdx = 0;
    wk->party = NULL;
    wk->list = NULL;
    wk->unk548 = 0;
    for (i = 0; i < LIST_MOVIE_COUNT; i++) {
        wk->movies[i].movie = 0xff;
        wk->movies[i].series = 0;
        wk->movies[i].isNew = FALSE;
    }
    for (i = 0; i < WINDOW_COUNT; i++) {
        wk->subWindows[i].window = NULL;
        wk->mainWindows[i].window = NULL;
    }
    for (i = 0; i < SERIES_COUNT; i++) {
        wk->paletteFiles[i] = NULL;
        wk->textPaletteFiles[i] = NULL;
    }
    wk->positions = GFL_ArcSystemReadHeapNew(ARCID_PKWD, 42, wk->heapId);
    wk->msgData[MESSAGE_LINES] =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_POKEWOOD_LINES, wk->heapId);
    wk->msgData[MESSAGE_SCRIPT] = NULL;
    wk->msgData[MESSAGE_TRAINER_CLASSES] =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_TRAINER_CLASS_NAMES, wk->heapId);
    wk->msgData[MESSAGE_COSTARS] =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_POKEWOOD_CAST_NAMES, wk->heapId);
    PokestarBook_LoadRoleNames(wk);
    PokestarBook_Unused2(wk);
    PokestarBook_ListMovies(wk);
    PokestarBook_LoadCast(wk, PokestarBook_GetMovie(wk, wk->selected));
    PokestarBook_LoadGraphics(wk);
    PokestarBook_LoadTouchBarBG(wk, 5, 8);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_FONT, wk->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 6, PALTYPE_SUB_BG, 10 * 0x20, 0x20, wk->heapId);
    GFL_ArcToolFree(arc);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_PKWD, wk->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 15, PALTYPE_SUB_BG, 13 * 0x20, 0x20, wk->heapId);
    GFL_ArcToolFree(arc);
    PokestarBook_CreateWindows(wk, FALSE, PAGE_LIST);
    PokestarBook_CreateWindows(wk, TRUE, PAGE_LIST);
    PokestarBook_PrintLabels(wk, FALSE, PAGE_LIST);
    PokestarBook_PrintMovie(wk, FALSE);
    PokestarBook_InitActors(wk);
    PokestarBook_LoadSeriesPalettes(wk);
    PokestarBook_TransferSeriesPalette(wk, wk->movies[wk->selected].series);
    PokestarBook_CreateList(wk);
    PokestarBook_SetArrows(wk, 0, wk->movieCount - 1, wk->selected);
    PokestarBook_ScrollBG(wk, PAGE_LIST);
    PokestarBook_ShowMovie(wk, FALSE);
    G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_BLEND_PLANEMASK_NONE,
                       GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2 |
                           GX_BLEND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_OBJ | GX_BLEND_PLANEMASK_BD,
                       8, 3);
    wk->blendAlpha1 = 3;
    wk->blendAlpha2 = 15;
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG2,
                       GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_OBJ | GX_BLEND_PLANEMASK_BD,
                       wk->blendAlpha1, wk->blendAlpha2);
}

static void PokestarBook_Step(PokestarBookWork *wk) {
    PokestarBook_StepSequence(wk);
    PokestarBook_Unused1(wk);
}

static void PokestarBook_FreeScreen(PokestarBookWork *wk) {
    int i;

    PokestarBook_FreeSeriesPalettes(wk);
    PokestarBook_FreeCast(wk);
    PokestarBook_FreeRoleNames(wk);
    GFL_HeapFree(wk->positions);
    PokestarBook_FreeWindows(wk, FALSE);
    PokestarBook_FreeWindows(wk, TRUE);
    for (i = 0; i < MESSAGE_DATA_COUNT; i++) {
        if (wk->msgData[i] != NULL) {
            GFL_MessageDataFree(wk->msgData[i]);
            wk->msgData[i] = NULL;
        }
    }
    PokestarBook_FreeList(wk);
    PokestarBook_FreeActors(wk);
}

static void PokestarBook_StepSequence(PokestarBookWork *wk) {
    PokestarBook_RunSequence(wk);
}

static void PokestarBook_RunSequence(PokestarBookWork *wk) {
    switch (wk->step) {
    case STEP_START:
        wk->step = STEP_WAIT_WIPE;
        PokestarBook_LoadPoster(wk, 0, TRUE);
        break;
    case STEP_WAIT_WIPE:
        if (wk->flags & FLAG_WIPE_IN_DONE) {
            wk->step = STEP_RUN;
        }
        break;
    case STEP_RUN:
        if (!PokestarBook_RunPage(wk)) {
            wk->step = STEP_END;
        }
        break;
    case STEP_END:
        break;
    }
}

// The x or the y of a position that the screen's file holds, or 0 past its positions
static s16 PokestarBook_GetPosition(PokestarBookWork *wk, u32 index) {
    if (index >= POSITION_COUNT * 2) {
        return 0;
    }
    return wk->positions[index];
}

static void PokestarBook_LoadGraphics(PokestarBookWork *wk) {
    const PokestarBookLoad *palette = sPokestarBookPaletteLoads;
    const PokestarBookLoad *chars = sPokestarBookCharLoads;
    const PokestarBookLoad *screen = sPokestarBookScreenLoads;
    int col;
    u16 *rowBuf;
    int row;
    u16 *pageBuf;
    u16 *screenBuf;
    int i;
    int page;
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_PKWD, wk->heapId);

    for (i = 0; i < LOAD_COUNT_MAX; palette++, i++) {
        if (palette->target == TABLE_END) {
            break;
        }
        GFL_G2DIOLoadArcNCLRDefault(arc, palette->fileId, palette->target, palette->offset << 5, palette->extra << 5,
                                    wk->heapId);
    }
    for (i = 0; i < LOAD_COUNT_MAX; i++, chars++) {
        if (chars->target == TABLE_END) {
            break;
        }
        GFL_BGSystemLoadArcNCGRStatic(arc, chars->fileId, chars->target, chars->offset, 0, FALSE, wk->heapId);
    }
    for (i = 0; i < LOAD_COUNT_MAX; i++, screen++) {
        if (screen->target == TABLE_END) {
            break;
        }
        loadBGScreenToVramByFileNoReserveNegAlign(arc, screen->fileId, screen->target, screen->offset, 0, FALSE,
                                                  wk->heapId);
    }
    GFL_ArcToolFree(arc);
    // The three pages of the lower screen's BG 3 are in palette 6
    screenBuf = GFL_BGSystemIsScriptHeapExists(7);
    for (page = 0; page < 3; page++) {
        pageBuf = &screenBuf[page * 0x400];
        for (row = 0; row < 32; row++) {
            for (col = 0, rowBuf = &pageBuf[row * 32]; col < 32; col++) {
                rowBuf[col] += 6 << 12;
            }
        }
    }
    GFL_BGSystemLoadScript(7);
}

// Loads the touch bar's BG in a palette
static void PokestarBook_LoadTouchBarBG(PokestarBookWork *wk, u32 bg, u32 palette) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), wk->heapId);
    u16 *screenBuf;
    int row;
    int col;

    GFL_G2DIOLoadArcNCLRDefault(arc, AppMenuCommon_GetBarBgPaletteFile(), PALTYPE_SUB_BG, palette << 5, 0x20,
                                wk->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, AppMenuCommon_GetBarBgCharFile(), bg, 0, 0, FALSE, wk->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, AppMenuCommon_GetBarScreenFile(), bg, 0, 0, FALSE, wk->heapId);
    screenBuf = GFL_BGSystemIsScriptHeapExists(bg);
    for (row = 0; row < 24; row++) {
        for (col = 0; col < 32; col++) {
            screenBuf[row * 32 + col] += (palette & 0xf) << 12;
        }
    }
    GFL_BGSystemLoadScript(bg);
    GFL_ArcToolFree(arc);
}

// Loads a poster to the upper screen, at once or in the next VBlank
static void PokestarBook_LoadPoster(PokestarBookWork *wk, u32 graphicIdx, BOOL deferred) {
    const PokestarBookLoad *chars = sPokestarBookPosterChars;
    const PokestarBookLoad *screen = sPokestarBookPosterScreens;
    ArcTool *arc;

    if (deferred == TRUE) {
        NNSG2dCharacterData *charData;
        NNSG2dScreenData *screenData;
        void *screenFile;
        void *charFile;

        arc = GFL_ArcSystemCreateFileHandle(ARCID_PKWD, wk->heapId);
        screen += graphicIdx;
        screenFile = GFL_G2DIOReadNSCRArc(arc, screen->fileId, FALSE, &screenData, wk->heapId);
        GFL_BGSystemBufferScriptDefault(2, screenData->rawData, 0x800);
        GFL_BGSystemSetScriptPaletteNumber(2, 0, 0, 32, 24, 9);
        GFL_BGSystemQueueScriptLoad(2);
        chars += graphicIdx;
        charFile = GFL_G2DIOReadBGNCGRArc(arc, chars->fileId, FALSE, &charData, wk->heapId);
        NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_BG2_CHAR_MAIN, 0, charData->pRawData, 0x4000);
        GFL_ArcToolFree(arc);
        GFL_HeapFree(screenFile);
        GFL_HeapFree(charFile);
    } else {
        arc = GFL_ArcSystemCreateFileHandle(ARCID_PKWD, wk->heapId);
        chars += graphicIdx;
        GFL_BGSystemLoadArcNCGRStatic(arc, chars->fileId, chars->target, chars->offset, 0, FALSE, wk->heapId);
        screen += graphicIdx;
        loadBGScreenToVramByFileNoReserveNegAlign(arc, screen->fileId, screen->target, screen->offset, 0, FALSE,
                                                  wk->heapId);
        GFL_ArcToolFree(arc);
        GFL_BGSystemSetScriptPaletteNumber(2, 0, 0, 32, 24, 9);
        GFL_BGSystemLoadScript(2);
    }
}

// Loads the font's palette for the texts that are drawn as cell actors
static void PokestarBook_LoadFontPalette(PokestarBookWork *wk, u32 surface) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_FONT, wk->heapId);

    wk->resources.named.fontPalette = CellActorSystem_LoadPlttEx(arc, 6, surface, 12 * 0x20, wk->heapId);
    GFL_ArcToolFree(arc);
}

// Loads the resources of the touch bar's buttons
static void PokestarBook_LoadBarResource(PokestarBookWork *wk, u32 surface) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), wk->heapId);
    u32 paletteFile;
    u32 charsFile;
    u32 cellFile;
    u32 animFile;

    PokestarBookGraphic_GetCellActorUnit(wk->graphic);
    paletteFile = AppMenuCommon_GetTouchBarPaletteFile();
    charsFile = AppMenuCommon_GetTouchBarCharFile();
    cellFile = AppMenuCommon_GetTouchBarCellFile(2);
    animFile = AppMenuCommon_GetTouchBarAnimFile(2);
    wk->resources.named.barPalette =
        CellActorSystem_LoadPlttRange(arc, paletteFile, surface, 4 * 0x20, 0, 4, wk->heapId);
    wk->resources.named.barChars = CellActorSystem_LoadChars(arc, charsFile, FALSE, surface, wk->heapId);
    wk->resources.named.barCells = CellActorSystem_LoadCellAnims(arc, cellFile, animFile, wk->heapId);
    GFL_ArcToolFree(arc);
}

static void PokestarBook_LoadPokemonIconResource(PokestarBookWork *wk) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEICON, HEAPID_TAIL(wk->heapId));
    u32 i;

    wk->resources.named.pokemonIconPalette =
        CellActorSystem_LoadPlttEx(arc, PokemonIcon_GetPaletteFile(), CELL_ACTOR_VRAM_SUB, 0, wk->heapId);
    wk->resources.named.pokemonIconCells =
        CellActorSystem_LoadCellAnims(arc, PokemonIcon_GetCellFile_Sub(), getOBJTileMapping_SubEng(), wk->heapId);
    for (i = 0; i < POKEMON_ICON_COUNT; i++) {
        wk->resources.named.pokemonIconChars[i] =
            CellActorSystem_LoadChars(arc, PokemonParty_GetIconIndex(SPECIES_NONE, 0, GENDER_MALE, FALSE), FALSE,
                                      CELL_ACTOR_VRAM_SUB, wk->heapId);
    }
    GFL_ArcToolFree(arc);
}

// Gives an icon the graphics of a species
static void PokestarBook_SetPokemonIcon(PokestarBookWork *wk, u32 slot, u32 species, u32 sex) {
    u32 palette = PokemonIcon_GetPalette(species, 0, sex, FALSE);
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEICON, HEAPID_TAIL(wk->heapId));
    NNSG2dCharacterData *charData;
    void *file = GFL_G2DIOReadOBJNCGRArc(arc, PokemonParty_GetIconIndex(species, 1, sex, FALSE), FALSE, &charData,
                                         HEAPID_TAIL(wk->heapId));

    CellActorSystem_ReplaceCharData(wk->resources.named.pokemonIconChars[slot], charData);
    GFL_HeapFree(file);
    GFL_ArcToolFree(arc);
    CellActor_SetPalette(wk->pokemonIcons[slot], palette, 1);
}

static void PokestarBook_LoadTypeIconResource(PokestarBookWork *wk) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_APP_MENU_COMMON, HEAPID_TAIL(wk->heapId));
    u32 i;

    wk->resources.named.typeIconPalette =
        CellActorSystem_LoadPlttRange(arc, 33, CELL_ACTOR_VRAM_SUB, 8 * 0x20, 0, 3, wk->heapId);
    wk->resources.named.typeIconCells = CellActorSystem_LoadCellAnims(arc, 61, 64, wk->heapId);
    for (i = 0; i < TYPE_ICON_COUNT; i++) {
        wk->resources.named.typeIconChars[i] = CellActorSystem_LoadChars(
            arc, AppMenuCommon_GetTypeIconCharFile(TYPE_NORMAL), FALSE, CELL_ACTOR_VRAM_SUB, wk->heapId);
    }
    GFL_ArcToolFree(arc);
}

// Gives an icon the graphics of a type
static void PokestarBook_SetTypeIcon(PokestarBookWork *wk, u32 slot, u32 unused, u32 type) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_APP_MENU_COMMON, HEAPID_TAIL(wk->heapId));
    NNSG2dCharacterData *charData;
    void *file = GFL_G2DIOReadOBJNCGRArc(arc, AppMenuCommon_GetTypeIconCharFile(type), FALSE, &charData,
                                         HEAPID_TAIL(wk->heapId));

    CellActorSystem_ReplaceCharData(wk->resources.named.typeIconChars[slot], charData);
    GFL_HeapFree(file);
    GFL_ArcToolFree(arc);
    CellActor_SetPalette(wk->typeIcons[slot], AppMenuCommon_GetTypeIconPaletteIndex(type), 1);
}

static void PokestarBook_LoadTrainerResource(PokestarBookWork *wk, u32 surface, u32 trainerClass) {
    ArcTool *arc = MakeTrainerGraphicArcHandle(wk->heapId);

    wk->resources.named.trainerPalette =
        TrainerGraphic_LoadCellActorPalette(arc, trainerClass, surface, 11 * 0x20, wk->heapId);
    wk->resources.named.trainerChars = TrainerGraphic_LoadCellActorChars(arc, trainerClass, surface, wk->heapId);
    wk->resources.named.trainerCells = TrainerGraphic_LoadCellActorCellAnims(trainerClass, 2, surface, wk->heapId);
    GFL_ArcToolFree(arc);
}

// Gives the trainer's actor the graphics of a trainer class
static void PokestarBook_SetTrainer(PokestarBookWork *wk, u32 trainerClass) {
    ArcTool *arc = MakeTrainerGraphicArcHandle(wk->heapId);

    TrainerGraphic_ReplaceCellActorCharsAndPalette(arc, trainerClass, wk->resources.named.trainerChars,
                                                   wk->resources.named.trainerPalette, wk->heapId);
    GFL_ArcToolFree(arc);
}

static void PokestarBook_LoadActorResources(PokestarBookWork *wk, u32 surface, const PokestarBookActorResource *res) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_PKWD, wk->heapId);

    PokestarBookGraphic_GetCellActorUnit(wk->graphic);
    wk->resources.slots[res->palette.slot] = CellActorSystem_LoadPlttRange(
        arc, res->palette.fileId, surface, res->palette.offset, 0, res->palette.count, wk->heapId);
    wk->resources.slots[res->chars.slot] =
        CellActorSystem_LoadChars(arc, res->chars.fileId, FALSE, surface, wk->heapId);
    wk->resources.slots[res->cells.slot] =
        CellActorSystem_LoadCellAnims(arc, res->cells.fileId, res->anims.fileId, wk->heapId);
    GFL_ArcToolFree(arc);
}

static void PokestarBook_CreateActors(PokestarBookWork *wk, u32 surface, const PokestarBookActorEntry *entries,
                                      const PokestarBookActorGroup *group) {
    int i;
    CellActorUnit *unit = PokestarBookGraphic_GetCellActorUnit(wk->graphic);
    CellActorSetup setup;
    CellActor **actors;
    s16 count;
    s16 groupIdx;
    s16 paletteSlot;
    s16 cellSlot;

    MI_CpuFill8(&setup, 0, sizeof(setup));
    paletteSlot = group->paletteSlot;
    cellSlot = group->cellSlot;
    count = group->count;
    groupIdx = group->group;
    if (groupIdx == GROUP_TRAINER) {
        actors = wk->trainerActors;
    } else if (groupIdx == GROUP_BAR) {
        actors = wk->barActors;
    } else if (groupIdx == GROUP_POKEMON_ICON) {
        actors = wk->pokemonIcons;
    } else if (groupIdx == GROUP_TYPE_ICON) {
        actors = wk->typeIcons;
    } else if (groupIdx == GROUP_MARK) {
        actors = wk->markActors;
    }
    for (i = 0; i < count; entries++, i++) {
        u32 positionIdx;
        s16 x;
        s16 y;
        BOOL visible;
        BOOL animated;

        if (entries->sequence == TABLE_END) {
            break;
        }
        positionIdx = entries->positionIdx * 2;
        x = PokestarBook_GetPosition(wk, positionIdx);
        y = PokestarBook_GetPosition(wk, positionIdx + 1);
        setup.x = x;
        setup.y = y;
        setup.sequence = entries->sequence;
        setup.priority = entries->priority;
        setup.bgPriority = entries->bgPriority;
        actors[i] = CellActor_Create(unit, wk->resources.slots[entries->charsSlot], wk->resources.slots[paletteSlot],
                                     wk->resources.slots[cellSlot], &setup, surface, wk->heapId);
        visible = FALSE;
        if (entries->visible == TRUE) {
            visible = TRUE;
        }
        CellActor_SetVisible(actors[i], visible);
        animated = FALSE;
        if (entries->flags & ACTOR_ENTRY_FLAG_AUTO_ANIM) {
            animated = TRUE;
        }
        CellActor_SetAutoAnim(actors[i], animated);
        if (entries->flags & ACTOR_ENTRY_FLAG_FLIP_H) {
            CellActor_SetFlip(actors[i], 1, TRUE);
        }
        if (entries->flags & ACTOR_ENTRY_FLAG_FLIP_V) {
            CellActor_SetFlip(actors[i], 0, TRUE);
        }
    }
}

static void PokestarBook_InitActors(PokestarBookWork *wk) {
    CellActorUnit *unit = PokestarBookGraphic_GetCellActorUnit(wk->graphic);

    PokestarBook_LoadBarResource(wk, CELL_ACTOR_VRAM_SUB);
    PokestarBook_LoadPokemonIconResource(wk);
    PokestarBook_LoadTypeIconResource(wk);
    PokestarBook_LoadTrainerResource(wk, CELL_ACTOR_VRAM_SUB, 1);
    PokestarBook_LoadFontPalette(wk, CELL_ACTOR_VRAM_SUB);
    PokestarBook_LoadActorResources(wk, CELL_ACTOR_VRAM_SUB, &sPokestarBookMarkResource);
    PokestarBook_CreateActors(wk, CELL_ACTOR_SURFACE_SUB, sPokestarBookBarActors, &sPokestarBookBarGroup);
    PokestarBook_CreateActors(wk, CELL_ACTOR_SURFACE_SUB, sPokestarBookPokemonIconActors,
                              &sPokestarBookPokemonIconGroup);
    PokestarBook_CreateActors(wk, CELL_ACTOR_SURFACE_SUB, sPokestarBookTypeIconActors, &sPokestarBookTypeIconGroup);
    PokestarBook_CreateActors(wk, CELL_ACTOR_SURFACE_SUB, sPokestarBookTrainerActors, &sPokestarBookTrainerGroup);
    PokestarBook_CreateActors(wk, CELL_ACTOR_SURFACE_SUB, sPokestarBookMarkActors, &sPokestarBookMarkGroup);
    GFL_NetSetIconScreen(TRUE, wk->heapId);
    wk->bmpOam = BmpOam_Init(wk->heapId, unit);
    PokestarBook_CreateTextActors(wk, CELL_ACTOR_SURFACE_SUB, sPokestarBookTextActors, RESOURCE_FONT_PALETTE);
    CellActor_SetObjMode(wk->markActors[MARK_PAGE], GX_OAM_MODE_XLU);
}

static void PokestarBook_FreeActors(PokestarBookWork *wk) {
    int i;

    for (i = 0; i < BAR_ACTOR_COUNT; i++) {
        CellActor_Delete(wk->barActors[i]);
    }
    for (i = 0; i < POKEMON_ICON_COUNT; i++) {
        CellActor_Delete(wk->pokemonIcons[i]);
    }
    for (i = 0; i < TYPE_ICON_COUNT; i++) {
        CellActor_Delete(wk->typeIcons[i]);
    }
    CellActor_Delete(wk->trainerActors[0]);
    for (i = 0; i < MARK_ACTOR_COUNT; i++) {
        CellActor_Delete(wk->markActors[i]);
    }
    CellActorSystem_FreePltt(wk->resources.named.barPalette);
    CellActorSystem_FreeChars(wk->resources.named.barChars);
    CellActorSystem_FreeCellAnims(wk->resources.named.barCells);
    CellActorSystem_FreePltt(wk->resources.named.pokemonIconPalette);
    for (i = 0; i < POKEMON_ICON_COUNT; i++) {
        CellActorSystem_FreeChars(wk->resources.named.pokemonIconChars[i]);
    }
    CellActorSystem_FreeCellAnims(wk->resources.named.pokemonIconCells);
    CellActorSystem_FreePltt(wk->resources.named.typeIconPalette);
    for (i = 0; i < TYPE_ICON_COUNT; i++) {
        CellActorSystem_FreeChars(wk->resources.named.typeIconChars[i]);
    }
    CellActorSystem_FreeCellAnims(wk->resources.named.typeIconCells);
    CellActorSystem_FreePltt(wk->resources.named.trainerPalette);
    CellActorSystem_FreeChars(wk->resources.named.trainerChars);
    CellActorSystem_FreeCellAnims(wk->resources.named.trainerCells);
    CellActorSystem_FreePltt(wk->resources.named.markPalette);
    CellActorSystem_FreeChars(wk->resources.named.markChars);
    CellActorSystem_FreeCellAnims(wk->resources.named.markCells);
    CellActorSystem_FreePltt(wk->resources.named.fontPalette);
    for (i = 0; i < TEXT_ACTOR_COUNT; i++) {
        BmpOam_ActorDel(wk->textActors[i]);
        GFL_BitmapFree(wk->textBitmaps[i]);
    }
    BmpOam_Exit(wk->bmpOam);
}

static void PokestarBook_PlayAnim(PokestarBookWork *wk, int group, int index, u32 sequence) {
    if (group == GROUP_TRAINER) {
        if (index < TRAINER_ACTOR_COUNT) {
            CellActor_SetSequence(wk->trainerActors[index], (u16)sequence);
            CellActor_SetAutoAnim(wk->trainerActors[index], TRUE);
        }
    } else if (group == GROUP_BAR) {
        if (index < BAR_ACTOR_COUNT) {
            CellActor_SetSequence(wk->barActors[index], (u16)sequence);
            CellActor_SetAutoAnim(wk->barActors[index], TRUE);
        }
    } else if (group == GROUP_POKEMON_ICON) {
        if (index < POKEMON_ICON_COUNT) {
            CellActor_SetSequence(wk->pokemonIcons[index], (u16)sequence);
            CellActor_SetAutoAnim(wk->pokemonIcons[index], TRUE);
        }
    } else if (group == GROUP_TYPE_ICON) {
        if (index < TYPE_ICON_COUNT) {
            CellActor_SetSequence(wk->typeIcons[index], (u16)sequence);
            CellActor_SetAutoAnim(wk->typeIcons[index], TRUE);
        }
    } else if (group == GROUP_MARK) {
        if (index < MARK_ACTOR_COUNT) {
            CellActor_SetSequence(wk->markActors[index], (u16)sequence);
            CellActor_SetAutoAnim(wk->markActors[index], TRUE);
        }
    }
}

static void PokestarBook_SetActorVisible(PokestarBookWork *wk, int group, int index, BOOL visible) {
    if (group == GROUP_TRAINER) {
        if (index < TRAINER_ACTOR_COUNT) {
            CellActor_SetVisible(wk->trainerActors[index], visible);
        }
    } else if (group == GROUP_BAR) {
        if (index < BAR_ACTOR_COUNT) {
            CellActor_SetVisible(wk->barActors[index], visible);
        }
    } else if (group == GROUP_POKEMON_ICON) {
        if (index < POKEMON_ICON_COUNT) {
            CellActor_SetVisible(wk->pokemonIcons[index], visible);
        }
    } else if (group == GROUP_TYPE_ICON) {
        if (index < TYPE_ICON_COUNT) {
            CellActor_SetVisible(wk->typeIcons[index], visible);
        }
    } else if (group == GROUP_MARK) {
        if (index < MARK_ACTOR_COUNT) {
            CellActor_SetVisible(wk->markActors[index], visible);
        }
    }
}

static BOOL PokestarBook_IsActorAnimating(PokestarBookWork *wk, int group, int index) {
    BOOL result = TRUE;

    if (group == GROUP_TRAINER) {
        if (index >= TRAINER_ACTOR_COUNT) {
            return FALSE;
        }
        if (!CellActor_IsAnimActive(wk->trainerActors[index])) {
            result = FALSE;
        }
    } else if (group == GROUP_BAR) {
        if (index >= BAR_ACTOR_COUNT) {
            return FALSE;
        }
        if (!CellActor_IsAnimActive(wk->barActors[index])) {
            result = FALSE;
        }
    } else if (group == GROUP_POKEMON_ICON) {
        if (index >= POKEMON_ICON_COUNT) {
            return FALSE;
        }
        if (!CellActor_IsAnimActive(wk->pokemonIcons[index])) {
            result = FALSE;
        }
    } else if (group == GROUP_TYPE_ICON) {
        if (index >= TYPE_ICON_COUNT) {
            return FALSE;
        }
        if (!CellActor_IsAnimActive(wk->typeIcons[index])) {
            result = FALSE;
        }
    } else if (group == GROUP_MARK) {
        if (index >= MARK_ACTOR_COUNT) {
            return FALSE;
        }
        if (!CellActor_IsAnimActive(wk->markActors[index])) {
            result = FALSE;
        }
    }
    return result;
}

// Creates the texts that are drawn as cell actors, which are the page number's
static void PokestarBook_CreateTextActors(PokestarBookWork *wk, u32 surface, const PokestarBookTextActorEntry *entries,
                                          u32 paletteSlot) {
    int i;

    // BUG: the entries are never stepped through, so the three texts are created from the first one. It only shows
    // in where they are until PokestarBook_PrintTextActor places them
    for (i = 0; i < TEXT_ACTOR_COUNT; i++) {
        BmpOamActorSetup setup;
        u32 positionIdx;
        s16 x;
        s16 y;

        if (entries->width == TABLE_END) {
            break;
        }
        wk->textBitmaps[i] = GFL_BitmapCreate(entries->width, entries->height, 0x20, wk->heapId);
        positionIdx = entries->positionIdx;
        x = PokestarBook_GetPosition(wk, positionIdx * 2);
        y = PokestarBook_GetPosition(wk, positionIdx * 2 + 1);
        MI_CpuFill8(&setup, 0, sizeof(setup));
        setup.bitmap = wk->textBitmaps[i];
        setup.x = x;
        setup.y = y;
        setup.palette = wk->resources.slots[paletteSlot];
        setup.priority = entries->priority;
        setup.bgPriority = entries->bgPriority;
        setup.paletteOffset = entries->paletteOffset;
        setup.surface = surface;
        setup.vramType = surface;
        wk->textActors[i] = BmpOam_ActorAdd(wk->bmpOam, &setup);
        if (entries->visible == FALSE) {
            BmpOam_ActorSetDrawEnable(wk->textActors[i], FALSE);
        }
#ifdef BUGFIX
        entries++;
#endif
    }
}

// Draws a text of the page number, off its position by x and y
static void PokestarBook_PrintTextActor(PokestarBookWork *wk, int index, const StrBuf *stringBuffer, s32 x, s32 y) {
    if (index < TEXT_ACTOR_COUNT) {
        const PokestarBookTextActorEntry *entry;
        u32 positionIdx;
        s16 baseX;
        s16 baseY;

        GFL_BitmapFill(wk->textBitmaps[index], 0);
        GFL_TextRendererDrawToBitmapEx(wk->textBitmaps[index], 0, 0, stringBuffer, wk->smallFont,
                                       PRINT_COLOR(15, 2, 0));
        BmpOam_ActorBmpTrans(wk->textActors[index]);
        entry = &sPokestarBookTextActors[index];
        positionIdx = entry->positionIdx * 2;
        baseX = PokestarBook_GetPosition(wk, positionIdx);
        baseY = PokestarBook_GetPosition(wk, positionIdx + 1);
        baseX += (s16)x;
        baseY += (s16)y;
        BmpOam_ActorSetPosition(wk->textActors[index], baseX, baseY);
        BmpOam_ActorSetDrawEnable(wk->textActors[index], TRUE);
    }
}

static void PokestarBook_SetTextActorVisible(PokestarBookWork *wk, int index, BOOL visible) {
    BmpOam_ActorSetDrawEnable(wk->textActors[index], visible);
}

// Creates the windows of the upper screen, or those of a page of the lower screen
static void PokestarBook_CreateWindows(PokestarBookWork *wk, BOOL isSub, u32 page) {
    int i;
    const PokestarBookWindowSetup *setup;

    if (!isSub) {
        setup = sPokestarBookMainWindows;
        wk->mainShown = 0;
    } else {
        setup = sPokestarBookSubWindows[page];
        wk->subShown = 0;
        PokestarBook_FreeWindows(wk, TRUE);
    }
    for (i = 0; i < WINDOW_COUNT; i++, setup++) {
        if (setup->bg == TABLE_END) {
            break;
        }
        if (!isSub) {
            wk->mainWindows[i].window = BmpWindow_CreateDynamic(setup->bg, setup->x, setup->y, setup->width,
                                                                setup->height, setup->palette, TRUE);
        } else {
            wk->subWindows[i].window = BmpWindow_CreateDynamic(setup->bg, setup->x, setup->y, setup->width,
                                                               setup->height, setup->palette, TRUE);
        }
        PokestarBook_FillWindow(wk, isSub, i, 0);
    }
}

static void PokestarBook_FreeWindows(PokestarBookWork *wk, BOOL isSub) {
    int i;

    if (!isSub) {
        for (i = 0; i < WINDOW_COUNT; i++) {
            if (wk->mainWindows[i].window != NULL) {
                GFL_BitmapFill(BmpWindow_GetBitmap(wk->mainWindows[i].window), 0);
                BmpWindow_ClearScreen(wk->mainWindows[i].window);
                BmpWindow_Free(wk->mainWindows[i].window);
                wk->mainWindows[i].window = NULL;
            }
        }
    } else {
        for (i = 0; i < WINDOW_COUNT; i++) {
            if (wk->subWindows[i].window != NULL) {
                GFL_BitmapFill(BmpWindow_GetBitmap(wk->subWindows[i].window), 0);
                BmpWindow_ClearScreen(wk->subWindows[i].window);
                BmpWindow_Free(wk->subWindows[i].window);
                wk->subWindows[i].window = NULL;
            }
        }
    }
}

// Sends the windows whose text is printed to VRAM, and puts them on their BG the first time
static void PokestarBook_UpdateText(PokestarBookWork *wk) {
    int i;

    PrintQueue_Main(wk->printQueue);
    for (i = 0; i < WINDOW_COUNT; i++) {
        if (wk->subWindows[i].window != NULL) {
            PrintWindow_Flush(&wk->subWindows[i], wk->printQueue);
            if (PrintWindow_IsPrinted(&wk->subWindows[i]) == TRUE) {
                if (!(wk->subShown & (1 << i))) {
                    BmpWindow_FlushMap(wk->subWindows[i].window);
                    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(wk->subWindows[i].window));
                    wk->subShown |= 1 << i;
                }
            }
        }
        if (wk->mainWindows[i].window != NULL) {
            PrintWindow_Flush(&wk->mainWindows[i], wk->printQueue);
            if (PrintWindow_IsPrinted(&wk->mainWindows[i]) == TRUE) {
                if (!(wk->mainShown & (1 << i))) {
                    BmpWindow_FlushMap(wk->mainWindows[i].window);
                    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(wk->mainWindows[i].window));
                    wk->mainShown |= 1 << i;
                }
            }
        }
    }
    PokestarBook_UpdateScroll(wk);
}

// Prints a text so that its left, right or center is at x, after clearing the window unless keep is set
static void PokestarBook_PrintText(PokestarBookWork *wk, BOOL isSub, u32 window, s32 x, s32 y,
                                   const StrBuf *stringBuffer, u32 align, u16 color, BOOL keep) {
    u16 offset;

    if (!keep) {
        PokestarBook_FillWindow(wk, isSub, window, 0);
    }
    offset = PokestarBook_GetAlignOffset(stringBuffer, wk->font, align);
    if (!isSub) {
        PrintWindow_Print(&wk->mainWindows[window], wk->printQueue, x - offset, y, stringBuffer, wk->font, color);
    } else {
        PrintWindow_Print(&wk->subWindows[window], wk->printQueue, x - offset, y, stringBuffer, wk->font, color);
    }
}

static u16 PokestarBook_GetAlignOffset(const StrBuf *stringBuffer, Font *font, u32 align) {
    if (align == PRINT_ALIGN_RIGHT) {
        return GFL_FontGetBlockWidth(stringBuffer, font, 0);
    } else if (align == PRINT_ALIGN_CENTER) {
        return GFL_FontGetBlockWidth(stringBuffer, font, 0) / 2;
    }
    return 0;
}

static void PokestarBook_FillWindow(PokestarBookWork *wk, BOOL isSub, u32 window, u32 color) {
    if (!isSub) {
        if (wk->mainWindows[window].window != NULL) {
            GFL_BitmapFill(BmpWindow_GetBitmap(wk->mainWindows[window].window), color);
            wk->mainWindows[window].flushPending = TRUE;
        }
    } else {
        if (wk->subWindows[window].window != NULL) {
            GFL_BitmapFill(BmpWindow_GetBitmap(wk->subWindows[window].window), color);
            wk->subWindows[window].flushPending = TRUE;
        }
    }
}

// Scrolls the lower screen's BG 3 to a page
static void PokestarBook_ScrollBG(PokestarBookWork *wk, u32 page) {
    GFL_BGSystemMoveBG(7, BG_MOVE_SET_X, sPokestarBookPageScrolls[page].x);
    GFL_BGSystemMoveBG(7, BG_MOVE_SET_Y, sPokestarBookPageScrolls[page].y);
}

// Prints the headings of the upper screen, or those of a page of the lower screen
static void PokestarBook_PrintLabels(PokestarBookWork *wk, BOOL isSub, u32 page) {
    const PokestarBookLabel *labels = sPokestarBookLabels[isSub + page];
    u16 color;
    int i;

    for (i = 0; i < WINDOW_COUNT; i++) {
        u16 message = labels[i].message;
        u32 align;
        u16 window;
        u16 msgData;
        s32 x;
        StrBuf *stringBuffer;

        if (message == LABEL_END) {
            break;
        }
        window = labels[i].window;
        msgData = labels[i].msgData;
        align = PRINT_ALIGN_LEFT;
        x = 0;
        color = PRINT_COLOR(15, 2, 0);
        if (labels[i].dark == TRUE) {
            color = PRINT_COLOR(1, 2, 0);
        }
        if (!isSub) {
            color = PRINT_COLOR(1, 2, 0);
            if (i == 0) {
                align = PRINT_ALIGN_CENTER;
                x = 112;
            }
        }
        if (message == LABEL_ROLE) {
            x = 1;
        }
        stringBuffer = GFL_MessageDataLoadStringBufferNew(wk->msgData[msgData], sPokestarBookLabelMessages[message]);
        PokestarBook_PrintText(wk, isSub, window, x, 0, stringBuffer, align, color, FALSE);
        GFL_StringBufFree(stringBuffer);
    }
}

// Scrolls the lower screen's BG to the page once its text is printed
static void PokestarBook_UpdateScroll(PokestarBookWork *wk) {
    if (wk->flags & FLAG_SCROLL_PENDING) {
        if (PrintQueue_IsEmpty(wk->printQueue) == TRUE) {
            PokestarBook_ScrollBG(wk, wk->page);
            wk->flags &= ~FLAG_SCROLL_PENDING;
        }
    }
}

static void PokestarBook_EnterList(PokestarBookWork *wk) {
    wk->pageState = PAGE_STATE_LIST;
    wk->pageStep = PAGE_STEP_START;
    wk->page = PAGE_LIST;
    if (wk->flags & FLAG_LIST_LEFT) {
        GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG2, FALSE);
        PokestarBook_CreateWindows(wk, TRUE, PAGE_LIST);
        PokestarBook_PrintMovie(wk, FALSE);
        wk->flags |= FLAG_SCROLL_PENDING;
        PokestarBook_PlaceArrows(wk, PAGE_LIST);
        PokestarBook_SetArrows(wk, 0, wk->movieCount - 1, wk->selected);
        PokestarBook_RecreateList(wk);
        PokestarBook_ScrollBG(wk, wk->page);
        wk->flags &= ~FLAG_SCROLL_PENDING;
    }
    PokestarBook_HideActors(wk, FALSE);
    PokestarBook_ShowScrollBar(wk);
    PokestarBook_UpdateNewMarks(wk, TRUE);
    PokestarBook_ScrollNewMarks(wk, 0);
    PokestarBook_ShowMovie(wk, FALSE);
    wk->flags = (wk->flags | FLAG_LIST_LEFT) & ~FLAG_CURSOR_SHOWN;
}

static void PokestarBook_RunList(PokestarBookWork *wk) {
    switch (wk->pageStep) {
    case PAGE_STEP_START:
        if (!(wk->flags & FLAG_LIST_DRAWN)) {
            if (!FrameList_Draw(wk->list)) {
                wk->flags |= FLAG_LIST_DRAWN;
                wk->pageStep = PAGE_STEP_INPUT;
                GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG2, TRUE);
            }
        } else {
            wk->pageStep = PAGE_STEP_INPUT;
            GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG2, TRUE);
        }
        break;
    case PAGE_STEP_INPUT:
        PokestarBook_ListInput(wk);
        break;
    case PAGE_STEP_WAIT_RETURN:
        if (!PokestarBook_IsActorAnimating(wk, GROUP_BAR, BAR_RETURN)) {
            wk->pageState++;
            wk->nextPageState = PAGE_STATE_NONE;
        }
        break;
    case PAGE_STEP_WAIT_RIGHT:
        if (!PokestarBook_IsActorAnimating(wk, GROUP_BAR, BAR_RIGHT)) {
            wk->pageStep = PAGE_STEP_INPUT;
            wk->pageState++;
        }
        break;
    case PAGE_STEP_WAIT_LEFT:
        if (!PokestarBook_IsActorAnimating(wk, GROUP_BAR, BAR_LEFT)) {
            wk->pageStep = PAGE_STEP_INPUT;
            wk->pageState++;
        }
        break;
    case PAGE_STEP_LIST_SCROLL:
        if (PokestarBook_UpdateList(wk) == FRAMELIST_NONE) {
            PokestarBook_SaveListPosition(wk);
            wk->flags |= FLAG_MOVIE_CHANGED;
            wk->pageStep = PAGE_STEP_LIST_WAIT_ARROW;
        }
        break;
    case PAGE_STEP_LIST_WAIT_ARROW:
        if (wk->flags & FLAG_PAGE_UP) {
            if (!PokestarBook_IsActorAnimating(wk, GROUP_BAR, BAR_LEFT)) {
                wk->pageStep = PAGE_STEP_INPUT;
                wk->flags &= ~(FLAG_PAGE_UP | FLAG_PAGE_DOWN);
                PokestarBook_SetArrows(wk, 0, wk->movieCount - 1, wk->selected);
            }
        } else if (wk->flags & FLAG_PAGE_DOWN) {
            if (!PokestarBook_IsActorAnimating(wk, GROUP_BAR, BAR_RIGHT)) {
                wk->pageStep = PAGE_STEP_INPUT;
                wk->flags &= ~(FLAG_PAGE_UP | FLAG_PAGE_DOWN);
                PokestarBook_SetArrows(wk, 0, wk->movieCount - 1, wk->selected);
            }
        } else {
            wk->pageStep = PAGE_STEP_INPUT;
            PokestarBook_SetArrows(wk, 0, wk->movieCount - 1, wk->selected);
        }
        break;
    case PAGE_STEP_LIST_WAIT_PRINT:
        if (PrintQueue_IsEmpty(wk->printQueue) == TRUE) {
            if (wk->flags & FLAG_SHOW_MOVIE) {
                PokestarBook_ShowMovie(wk, TRUE);
                wk->flags &= ~FLAG_SHOW_MOVIE;
            }
            wk->pageStep = PAGE_STEP_LIST_BLINK;
            BlinkPaletteAnim_StartBlink(FrameList_GetBlinkAnim(wk->list));
        }
        break;
    case PAGE_STEP_LIST_BLINK:
        BlinkPaletteAnim_Main(FrameList_GetBlinkAnim(wk->list));
        if (BlinkPaletteAnim_IsBlinkEnd(FrameList_GetBlinkAnim(wk->list)) == TRUE) {
            BlinkPaletteAnim_SetAnimCount(FrameList_GetBlinkAnim(wk->list), 0);
            BlinkPaletteAnim_Main(FrameList_GetBlinkAnim(wk->list));
            PokestarBook_PrintQuestion(wk);
            PokestarBook_CreateMenu(wk);
            wk->pageStep = PAGE_STEP_LIST_MENU;
        }
        break;
    case PAGE_STEP_LIST_MENU: {
        s32 result = PokestarBook_UpdateMenu(wk);

        if (result != MENU_RESULT_PENDING) {
            if (result == MENU_FILM) {
                wk->pageState++;
                wk->nextPageState = PAGE_STATE_NONE;
                wk->result = PokestarBook_GetMovie(wk, wk->selected);
            } else if (result == MENU_DETAILS) {
                s32 movie;

                wk->nextPageState = PAGE_STATE_ENTER_CAST;
                wk->pageState++;
                wk->flags |= FLAG_DETAILS;
                movie = PokestarBook_GetMovie(wk, wk->selected);
                PokestarBook_LoadCast(wk, movie);
                wk->castPage = 0;
                PokestarBook_LoadTrainerClass(wk, movie);
            } else {
                wk->pageStep = PAGE_STEP_INPUT;
                PokestarBook_ShowMovie(wk, FALSE);
                BlinkPaletteAnim_InitAnim(FrameList_GetBlinkAnim(wk->list));
                if (GCTX_HIDIsUsingTouch() == TRUE) {
                    FrameList_SetRowPalette(wk->list, (u16)wk->cursorPos, 0);
                }
            }
            PokestarBook_ClearQuestion(wk);
            PokestarBook_FreeMenu(wk);
        }
        break;
    }
    case PAGE_STEP_END:
        break;
    }
}

static void PokestarBook_LeaveList(PokestarBookWork *wk) {
    PokestarBook_ChangePage(wk);
    PokestarBook_ClearList(wk);
}

// What PokestarBook_HandleListResult returns
enum {
    LIST_RESULT_NONE,
    LIST_RESULT_MOVED,
    LIST_RESULT_PICKED,
    LIST_RESULT_CURSOR_SHOWN,
};

// The list page's touch: the return button
#define LIST_TOUCH_RETURN 0

// The touch of the cast and Pokemon pages, and what their input does
enum {
    PAGE_TOUCH_LEFT,
    PAGE_TOUCH_RIGHT,
    PAGE_TOUCH_RETURN,
};

enum {
    PAGE_ACTION_NONE,
    PAGE_ACTION_LEFT,
    PAGE_ACTION_RIGHT,
    PAGE_ACTION_RETURN,
};

static void PokestarBook_ListInput(PokestarBookWork *wk) {
    s32 action = LIST_INPUT_NONE;
    BOOL cancel = FALSE;
    s32 result;

    if (!PrintQueue_IsEmpty(wk->printQueue)) {
        return;
    }
    result = PokestarBook_HandleListResult(wk, PokestarBook_UpdateList(wk));
    if (result == LIST_RESULT_MOVED) {
        action = LIST_INPUT_MOVED;
    } else if (result == LIST_RESULT_PICKED) {
        action = LIST_INPUT_SHOW_MOVIE;
    }
    if (wk->flags & FLAG_MOVIE_CHANGED) {
        action = LIST_INPUT_SHOW_MOVIE;
        wk->flags &= ~FLAG_MOVIE_CHANGED;
    }
    if (action == LIST_INPUT_NONE) {
        s32 touch = PokestarBook_ReadTouch(wk, wk->page);

        if (touch == LIST_TOUCH_RETURN) {
            cancel = TRUE;
        }
        if (!cancel) {
            if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
                cancel = TRUE;
            }
        }
        if (cancel == TRUE) {
            PokestarBook_PlayAnim(wk, GROUP_BAR, BAR_RETURN, BAR_ANIM_RETURN_SELECTED);
            wk->pageStep = PAGE_STEP_WAIT_RETURN;
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            if (touch == LIST_TOUCH_RETURN) {
                GCTX_HIDSetUsingTouch(TRUE);
            } else {
                GCTX_HIDSetUsingTouch(FALSE);
            }
        }
    }
    if (action == LIST_INPUT_SHOW_MOVIE) {
        PokestarBookSeries series;

        PokestarBook_PrintLabels(wk, FALSE, PAGE_LIST);
        PokestarBook_PrintMovie(wk, TRUE);
        series = wk->movies[wk->selected].series;
        PokestarBook_TransferSeriesPalette(wk, series);
        PokestarBook_LoadPoster(wk, PokestarBook_GetPosterGraphicIdx(wk, wk->movies[wk->selected].movie), TRUE);
    }
    if (!(wk->flags & FLAG_CURSOR_SHOWN)) {
        FrameList_ShowCursor(wk->list);
        wk->flags |= FLAG_CURSOR_SHOWN;
    }
    PokestarBook_UpdateScrollBar(wk);
}

// Prints the title, the plot and the mission of the movie under the cursor on the upper screen
static void PokestarBook_PrintMovie(PokestarBookWork *wk, BOOL keepLabels) {
    s32 movie = PokestarBook_GetMovie(wk, wk->selected);
    int i;

    if (!keepLabels) {
        PokestarBook_PrintLabels(wk, TRUE, PAGE_LIST);
    }
    for (i = 0; i < 3; i++) {
        StrBuf *stringBuffer =
            GFL_MessageDataLoadStringBufferNew(wk->msgData[MESSAGE_LINES], movie + sPokestarBookMovieMessages[i]);
        u32 align;
        s32 x;
        u16 color;

        if (i == 0) {
            align = PRINT_ALIGN_CENTER;
            x = 112;
            color = PRINT_COLOR(1, 3, 0);
        } else {
            align = PRINT_ALIGN_LEFT;
            x = 0;
            color = PRINT_COLOR(1, 2, 0);
        }
        PokestarBook_PrintText(wk, FALSE, i + 3, x, 0, stringBuffer, align, color, FALSE);
        GFL_StringBufFree(stringBuffer);
    }
}

// Has the touch bar's arrows show whether the current item is the first or the last
static void PokestarBook_SetArrows(PokestarBookWork *wk, s32 first, s32 last, s32 current) {
    if (last >= 0) {
        if (first >= current) {
            PokestarBook_PlayAnim(wk, GROUP_BAR, BAR_LEFT, BAR_ANIM_LEFT_AT_START);
        } else {
            PokestarBook_PlayAnim(wk, GROUP_BAR, BAR_LEFT, BAR_ANIM_LEFT);
        }
        if (current >= last) {
            PokestarBook_PlayAnim(wk, GROUP_BAR, BAR_RIGHT, BAR_ANIM_RIGHT_AT_END);
        } else {
            PokestarBook_PlayAnim(wk, GROUP_BAR, BAR_RIGHT, BAR_ANIM_RIGHT);
        }
    }
}

static void PokestarBook_EnterCast(PokestarBookWork *wk) {
    wk->pageState = PAGE_STATE_CAST;
    wk->pageStep = PAGE_STEP_INPUT;
    wk->page = PAGE_CAST;
    PokestarBook_CreateWindows(wk, TRUE, PAGE_CAST);
    PokestarBook_PrintCast(wk, FALSE);
    PokestarBook_HideActors(wk, TRUE);
    PokestarBook_ShowCast(wk, 0);
    PokestarBook_PlaceArrows(wk, PAGE_CAST);
    PokestarBook_PlayAnim(wk, GROUP_BAR, BAR_LEFT, BAR_ANIM_LEFT);
    PokestarBook_PlayAnim(wk, GROUP_BAR, BAR_RIGHT, BAR_ANIM_RIGHT);
    wk->flags |= FLAG_SCROLL_PENDING;
}

static void PokestarBook_RunCast(PokestarBookWork *wk) {
    switch (wk->pageStep) {
    case PAGE_STEP_START:
        wk->pageStep = PAGE_STEP_INPUT;
        // fallthrough
    case PAGE_STEP_INPUT:
        PokestarBook_CastInput(wk);
        break;
    case PAGE_STEP_WAIT_RETURN:
        if (!PokestarBook_IsActorAnimating(wk, GROUP_BAR, BAR_RETURN)) {
            wk->pageState++;
            wk->pageStep = PAGE_STEP_INPUT;
            wk->flags &= ~FLAG_DETAILS;
        }
        break;
    case PAGE_STEP_WAIT_RIGHT:
        if (!PokestarBook_IsActorAnimating(wk, GROUP_BAR, BAR_RIGHT)) {
            wk->pageStep = PAGE_STEP_INPUT;
            wk->pageState++;
            PokestarBook_TurnCastPage(wk, FALSE);
        }
        break;
    case PAGE_STEP_WAIT_LEFT:
        if (!PokestarBook_IsActorAnimating(wk, GROUP_BAR, BAR_LEFT)) {
            wk->pageStep = PAGE_STEP_INPUT;
            wk->pageState++;
            PokestarBook_TurnCastPage(wk, TRUE);
        }
        break;
    case PAGE_STEP_END:
        break;
    }
}

static void PokestarBook_LeaveCast(PokestarBookWork *wk) {
    PokestarBook_ChangePage(wk);
}

static void PokestarBook_CastInput(PokestarBookWork *wk) {
    s32 action = PAGE_ACTION_NONE;
    s32 touch;

    if (!PrintQueue_IsEmpty(wk->printQueue)) {
        return;
    }
    touch = PokestarBook_ReadTouch(wk, wk->page);
    if (touch == PAGE_TOUCH_LEFT) {
        action = PAGE_ACTION_LEFT;
    } else if (touch == PAGE_TOUCH_RIGHT) {
        action = PAGE_ACTION_RIGHT;
    } else if (touch == PAGE_TOUCH_RETURN) {
        action = PAGE_ACTION_RETURN;
    }
    if (action == PAGE_ACTION_NONE) {
        if (GCTX_HIDGetPressedKeys() & PAD_KEY_LEFT) {
            action = PAGE_ACTION_LEFT;
        } else if (GCTX_HIDGetPressedKeys() & PAD_KEY_RIGHT) {
            action = PAGE_ACTION_RIGHT;
        } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
            action = PAGE_ACTION_RETURN;
        }
    }
    if (action == PAGE_ACTION_LEFT) {
        wk->nextPageState = PAGE_STATE_ENTER_POKEMON;
        PokestarBook_PlayAnim(wk, GROUP_BAR, BAR_LEFT, BAR_ANIM_LEFT_SELECTED);
        wk->pageStep = PAGE_STEP_WAIT_LEFT;
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
    } else if (action == PAGE_ACTION_RIGHT) {
        wk->nextPageState = PAGE_STATE_ENTER_POKEMON;
        PokestarBook_PlayAnim(wk, GROUP_BAR, BAR_RIGHT, BAR_ANIM_RIGHT_SELECTED);
        wk->pageStep = PAGE_STEP_WAIT_RIGHT;
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
    } else if (action == PAGE_ACTION_RETURN) {
        wk->nextPageState = PAGE_STATE_ENTER_LIST;
        PokestarBook_PlayAnim(wk, GROUP_BAR, BAR_RETURN, BAR_ANIM_RETURN_SELECTED);
        wk->pageStep = PAGE_STEP_WAIT_RETURN;
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        if (touch == PAGE_TOUCH_RETURN) {
            GCTX_HIDSetUsingTouch(TRUE);
        } else {
            GCTX_HIDSetUsingTouch(FALSE);
        }
    }
}

// Prints the cast page's texts: the names of the player's role and of the costar
static void PokestarBook_PrintCast(PokestarBookWork *wk, BOOL keepLabels) {
    u32 gender = getTrainerGender(wk->param->playerInfo);

    if (!keepLabels) {
        s32 movie;
        StrBuf *costar;
        StrBuf *buf;

        PokestarBook_PrintLabels(wk, TRUE, PAGE_CAST);
        movie = PokestarBook_GetMovie(wk, wk->selected);
        PokestarBook_PrintText(wk, TRUE, 2, 1, 0, wk->roleNames[movie], PRINT_ALIGN_LEFT, PRINT_COLOR(1, 2, 0), FALSE);
        if (gender == GENDER_MALE) {
            costar = GFL_MessageDataLoadStringBufferNew(wk->msgData[MESSAGE_COSTARS],
                                                        movie + PokewoodCastNames_Text_BrycenMan);
        } else {
            costar = GFL_MessageDataLoadStringBufferNew(wk->msgData[MESSAGE_COSTARS],
                                                        movie + PokewoodCastNames_Text_BrycenMan_5);
        }
        buf = GFL_StringBufCreate(16, wk->heapId);
        GFL_StringBufUncompress(buf, costar);
        PokestarBook_PrintText(wk, TRUE, 3, 1, 0, buf, PRINT_ALIGN_LEFT, PRINT_COLOR(1, 2, 0), FALSE);
        GFL_StringBufFree(buf);
        GFL_StringBufFree(costar);
    }
}

// Shows the cast page's actors: the icons of the cast, the costar and the page number
static void PokestarBook_ShowCast(PokestarBookWork *wk, u32 unused) {
    int i;

    for (i = 0; i < CAST_COUNT; i++) {
        BOOL visible;

        if (i < wk->castCount) {
            PokestarBook_SetPokemonIcon(wk, i, wk->cast[i].species, wk->cast[i].sex);
            visible = TRUE;
        } else {
            visible = FALSE;
        }
        PokestarBook_SetActorVisible(wk, GROUP_POKEMON_ICON, i, visible);
    }
    PokestarBook_SetTrainer(wk, wk->trainerClass);
    PokestarBook_SetActorVisible(wk, GROUP_TRAINER, 0, TRUE);
    PokestarBook_PrintPageNumber(wk);
    PokestarBook_SetActorVisible(wk, GROUP_MARK, MARK_PAGE, TRUE);
}

static void PokestarBook_EnterPokemon(PokestarBookWork *wk) {
    wk->pageState = PAGE_STATE_POKEMON;
    wk->pageStep = PAGE_STEP_INPUT;
    wk->page = PAGE_POKEMON;
    PokestarBook_CreateWindows(wk, TRUE, PAGE_POKEMON);
    PokestarBook_PrintPokemon(wk, FALSE);
    PokestarBook_HideActors(wk, TRUE);
    PokestarBook_ShowPokemon(wk, 0);
    wk->flags |= FLAG_SCROLL_PENDING;
}

static void PokestarBook_RunPokemon(PokestarBookWork *wk) {
    switch (wk->pageStep) {
    case PAGE_STEP_START:
        wk->pageStep = PAGE_STEP_INPUT;
        // fallthrough
    case PAGE_STEP_INPUT:
        PokestarBook_PokemonInput(wk);
        break;
    case PAGE_STEP_WAIT_RETURN:
        if (!PokestarBook_IsActorAnimating(wk, GROUP_BAR, BAR_RETURN)) {
            wk->pageState++;
            wk->pageStep = PAGE_STEP_INPUT;
            wk->flags &= ~FLAG_DETAILS;
        }
        break;
    case PAGE_STEP_WAIT_RIGHT:
        if (!PokestarBook_IsActorAnimating(wk, GROUP_BAR, BAR_RIGHT)) {
            wk->pageStep = PAGE_STEP_INPUT;
            wk->pageState++;
            PokestarBook_TurnCastPage(wk, FALSE);
            if (wk->castPage != 0) {
                wk->nextPageState = PAGE_STATE_ENTER_POKEMON;
            }
        }
        break;
    case PAGE_STEP_WAIT_LEFT:
        if (!PokestarBook_IsActorAnimating(wk, GROUP_BAR, BAR_LEFT)) {
            wk->pageStep = PAGE_STEP_INPUT;
            wk->pageState++;
            PokestarBook_TurnCastPage(wk, TRUE);
            if (wk->castPage != 0) {
                wk->nextPageState = PAGE_STATE_ENTER_POKEMON;
            }
        }
        break;
    case PAGE_STEP_END:
        break;
    }
}

static void PokestarBook_LeavePokemon(PokestarBookWork *wk) {
    PokestarBook_ChangePage(wk);
}

static void PokestarBook_PokemonInput(PokestarBookWork *wk) {
    s32 action = PAGE_ACTION_NONE;
    s32 touch;

    if (!PrintQueue_IsEmpty(wk->printQueue)) {
        return;
    }
    touch = PokestarBook_ReadTouch(wk, wk->page);
    if (touch == PAGE_TOUCH_LEFT) {
        action = PAGE_ACTION_LEFT;
    } else if (touch == PAGE_TOUCH_RIGHT) {
        action = PAGE_ACTION_RIGHT;
    } else if (touch == PAGE_TOUCH_RETURN) {
        action = PAGE_ACTION_RETURN;
    }
    if (action == PAGE_ACTION_NONE) {
        if (GCTX_HIDGetPressedKeys() & PAD_KEY_LEFT) {
            action = PAGE_ACTION_LEFT;
        } else if (GCTX_HIDGetPressedKeys() & PAD_KEY_RIGHT) {
            action = PAGE_ACTION_RIGHT;
        } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
            action = PAGE_ACTION_RETURN;
        }
    }
    if (action == PAGE_ACTION_LEFT) {
        wk->nextPageState = PAGE_STATE_ENTER_CAST;
        PokestarBook_PlayAnim(wk, GROUP_BAR, BAR_LEFT, BAR_ANIM_LEFT_SELECTED);
        wk->pageStep = PAGE_STEP_WAIT_LEFT;
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
    } else if (action == PAGE_ACTION_RIGHT) {
        wk->nextPageState = PAGE_STATE_ENTER_CAST;
        PokestarBook_PlayAnim(wk, GROUP_BAR, BAR_RIGHT, BAR_ANIM_RIGHT_SELECTED);
        wk->pageStep = PAGE_STEP_WAIT_RIGHT;
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
    } else if (action == PAGE_ACTION_RETURN) {
        wk->nextPageState = PAGE_STATE_ENTER_LIST;
        PokestarBook_PlayAnim(wk, GROUP_BAR, BAR_RETURN, BAR_ANIM_RETURN_SELECTED);
        wk->pageStep = PAGE_STEP_WAIT_RETURN;
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        if (touch == PAGE_TOUCH_RETURN) {
            GCTX_HIDSetUsingTouch(TRUE);
        } else {
            GCTX_HIDSetUsingTouch(FALSE);
        }
    }
}

// Prints the texts of the page of the cast's current Pokémon
static void PokestarBook_PrintPokemon(PokestarBookWork *wk, BOOL keepLabels) {
    StrBuf *buf;
    u32 value;
    s32 sexMessage;
    u32 color;
    StrBuf *nameFormat;
    StrBuf *levelFormat;
    StrBuf *itemFormat;
    StrBuf *abilityFormat;
    int i;

    if (!keepLabels) {
        PokestarBook_PrintLabels(wk, TRUE, PAGE_POKEMON);
    }
    PokemonParty_GetPkm(wk->party, wk->castIdx);
    buf = GFL_StringBufCreate(0x80, wk->heapId);
    value = wk->cast[wk->castIdx].species;
    nameFormat =
        GFL_MessageDataLoadStringBufferNew(wk->msgData[MESSAGE_LINES], sPokestarBookPokemonMessages[POKEMON_TEXT_NAME]);
    WordSet_LoadSpeciesName(wk->wordSet, 0, (u16)value);
    GFL_WordSetFormatStringBuffer(wk->wordSet, buf, nameFormat);
    PokestarBook_PrintText(wk, TRUE, 1, 0, 0, buf, PRINT_ALIGN_LEFT, PRINT_COLOR(1, 2, 0), FALSE);
    GFL_StringBufFree(nameFormat);
    sexMessage = POKEMON_TEXT_MALE;
    color = PRINT_COLOR(6, 5, 0);
    if (wk->cast[wk->castIdx].sex == GENDER_FEMALE) {
        sexMessage = POKEMON_TEXT_FEMALE;
        color = PRINT_COLOR(4, 3, 0);
    }
    if (wk->cast[wk->castIdx].sex != GENDER_UNKNOWN) {
        StrBuf *mark =
            GFL_MessageDataLoadStringBufferNew(wk->msgData[MESSAGE_LINES], sPokestarBookPokemonMessages[sexMessage]);

        PokestarBook_PrintText(wk, TRUE, 1, 62, 0, mark, PRINT_ALIGN_LEFT, (u16)color, TRUE);
        GFL_StringBufFree(mark);
    }
    value = wk->cast[wk->castIdx].level;
    levelFormat = GFL_MessageDataLoadStringBufferNew(wk->msgData[MESSAGE_LINES],
                                                     sPokestarBookPokemonMessages[POKEMON_TEXT_LEVEL]);
    WordSetNumber(wk->wordSet, 0, value, 3, 0, TRUE);
    GFL_WordSetFormatStringBuffer(wk->wordSet, buf, levelFormat);
    PokestarBook_PrintText(wk, TRUE, 2, 0, 0, buf, PRINT_ALIGN_LEFT, PRINT_COLOR(1, 2, 0), FALSE);
    GFL_StringBufFree(levelFormat);
    value = wk->cast[wk->castIdx].item;
    itemFormat =
        GFL_MessageDataLoadStringBufferNew(wk->msgData[MESSAGE_LINES], sPokestarBookPokemonMessages[POKEMON_TEXT_ITEM]);
    loadItemNameToStringBuffer(wk->wordSet, 0, value);
    GFL_WordSetFormatStringBuffer(wk->wordSet, buf, itemFormat);
    PokestarBook_PrintText(wk, TRUE, 4, 0, 0, buf, PRINT_ALIGN_LEFT, PRINT_COLOR(1, 2, 0), FALSE);
    GFL_StringBufFree(itemFormat);
    for (i = 0; i < MOVE_COUNT; i++) {
        u32 move = wk->cast[wk->castIdx].moves[i];

        if (move != MOVE_NONE) {
            StrBuf *moveFormat = GFL_MessageDataLoadStringBufferNew(
                wk->msgData[MESSAGE_LINES], sPokestarBookPokemonMessages[POKEMON_TEXT_MOVE_1 + i]);

            loadMoveNameToStringBuffer(wk->wordSet, 0, move);
            GFL_WordSetFormatStringBuffer(wk->wordSet, buf, moveFormat);
            PokestarBook_PrintText(wk, TRUE, i + 5, 0, 0, buf, PRINT_ALIGN_LEFT, PRINT_COLOR(1, 2, 0), FALSE);
            GFL_StringBufFree(moveFormat);
        } else {
            PokestarBook_FillWindow(wk, TRUE, i + 5, 0);
        }
    }
    value = wk->cast[wk->castIdx].ability;
    abilityFormat = GFL_MessageDataLoadStringBufferNew(wk->msgData[MESSAGE_LINES],
                                                       sPokestarBookPokemonMessages[POKEMON_TEXT_ABILITY]);
    loadAbilityNameToStringBuffer(wk->wordSet, 0, value);
    GFL_WordSetFormatStringBuffer(wk->wordSet, buf, abilityFormat);
    PokestarBook_PrintText(wk, TRUE, 10, 0, 0, buf, PRINT_ALIGN_LEFT, PRINT_COLOR(1, 2, 0), FALSE);
    GFL_StringBufFree(abilityFormat);
    GFL_StringBufFree(buf);
}

// Shows the actors of the page of the cast's current Pokémon: its icon, its types, those of its moves and the page
// number
static void PokestarBook_ShowPokemon(PokestarBookWork *wk, u32 unused) {
    u32 type1;
    u32 type2;
    BOOL visible;
    int i;

    PokemonParty_GetPkm(wk->party, wk->castIdx);
    PokestarBook_SetPokemonIcon(wk, CAST_COUNT, wk->cast[wk->castIdx].species, wk->cast[wk->castIdx].sex);
    PokestarBook_SetActorVisible(wk, GROUP_POKEMON_ICON, CAST_COUNT, TRUE);
    type1 = wk->cast[wk->castIdx].type1;
    PokestarBook_SetTypeIcon(wk, 0, 0, type1);
    PokestarBook_SetActorVisible(wk, GROUP_TYPE_ICON, 0, TRUE);
    visible = TRUE;
    type2 = wk->cast[wk->castIdx].type2;
    if (type1 != type2) {
        PokestarBook_SetTypeIcon(wk, 1, 0, type2);
    } else {
        visible = FALSE;
    }
    PokestarBook_SetActorVisible(wk, GROUP_TYPE_ICON, 1, visible);
    for (i = 0; i < MOVE_COUNT; i++) {
        if (wk->cast[wk->castIdx].moves[i] != MOVE_NONE) {
            PokestarBook_SetTypeIcon(wk, i + 2, 1, wk->cast[wk->castIdx].moveTypes[i]);
            visible = TRUE;
        } else {
            visible = FALSE;
        }
        PokestarBook_SetActorVisible(wk, GROUP_TYPE_ICON, i + 2, visible);
    }
    PokestarBook_PrintPageNumber(wk);
    PokestarBook_SetActorVisible(wk, GROUP_MARK, MARK_PAGE, TRUE);
}

// Hides the actors of the pages, and the page number unless keepText is set
static void PokestarBook_HideActors(PokestarBookWork *wk, BOOL keepText) {
    int i;

    for (i = 0; i < POKEMON_ICON_COUNT; i++) {
        PokestarBook_SetActorVisible(wk, GROUP_POKEMON_ICON, i, FALSE);
    }
    for (i = 0; i < TYPE_ICON_COUNT; i++) {
        PokestarBook_SetActorVisible(wk, GROUP_TYPE_ICON, i, FALSE);
    }
    PokestarBook_SetActorVisible(wk, GROUP_TRAINER, 0, FALSE);
    for (i = 0; i < MARK_ACTOR_COUNT; i++) {
        PokestarBook_SetActorVisible(wk, GROUP_MARK, i, FALSE);
    }
    if (!keepText) {
        for (i = 0; i < TEXT_ACTOR_COUNT; i++) {
            PokestarBook_SetTextActorVisible(wk, i, FALSE);
        }
    }
}

// Runs the page's state. Returns whether the book is still open
static BOOL PokestarBook_RunPage(PokestarBookWork *wk) {
    BOOL running = TRUE;

    if (wk->pageState >= PAGE_STATE_COUNT) {
        return FALSE;
    }
    sPokestarBookPageFuncs[wk->pageState](wk);
    if (wk->nextPageState == PAGE_STATE_NONE) {
        running = FALSE;
    }
    return running;
}

static void PokestarBook_ChangePage(PokestarBookWork *wk) {
    if (wk->nextPageState != PAGE_STATE_NONE) {
        wk->pageState = wk->nextPageState;
    }
}

// Turns to the next page of the details, or to the one before
static void PokestarBook_TurnCastPage(PokestarBookWork *wk, BOOL back) {
    if (!back) {
        wk->castPage++;
        if (wk->castPage >= wk->castCount + 1) {
            wk->castPage = 0;
        }
    } else {
        wk->castPage--;
        if (wk->castPage < 0) {
            wk->castPage = wk->castCount;
        }
    }
    if (wk->castPage == 0) {
        wk->castIdx = 0;
    } else {
        wk->castIdx = wk->castPage - 1;
    }
}

// Draws the page number of the details and the count of their pages, with a slash between
static void PokestarBook_PrintPageNumber(PokestarBookWork *wk) {
    StrBuf *buf = GFL_StringBufCreate(0x40, wk->heapId);
    StrBuf *slash;

    GFL_WordSetFormatNumber(buf, wk->castPage + 1, 1, 2, TRUE);
    PokestarBook_PrintTextActor(wk, 0, buf, 0, 0);
    GFL_WordSetFormatNumber(buf, wk->castCount + 1, 1, 2, TRUE);
    PokestarBook_PrintTextActor(wk, 2, buf, 0, 0);
    GFL_StringBufFree(buf);
    slash = GFL_MessageDataLoadStringBufferNew(wk->msgData[MESSAGE_LINES],
                                               sPokestarBookPokemonMessages[POKEMON_TEXT_PAGE_SLASH]);
    PokestarBook_PrintTextActor(wk, 1, slash, 0, 0);
    GFL_StringBufFree(slash);
}

// Puts the touch bar's arrows where a page has them
static void PokestarBook_PlaceArrows(PokestarBookWork *wk, u32 page) {
    s16 positions[2];
    CellActorPosition pos;
    s16 i;

    positions[0] = sPokestarBookArrowPositions[page][0];
    positions[1] = sPokestarBookArrowPositions[page][1];
    for (i = 0; i < 2; i++) {
        u32 positionIdx = positions[i] * 2;

        pos.x = PokestarBook_GetPosition(wk, positionIdx);
        pos.y = PokestarBook_GetPosition(wk, positionIdx + 1);
        CellActor_SetSurfacePosition(wk->barActors[BAR_LEFT + i], &pos, CELL_ACTOR_SURFACE_SUB);
    }
}

// The button of a page's touch bar that was touched this frame, or TOUCH_RECT_NONE
static s32 PokestarBook_ReadTouch(PokestarBookWork *wk, u32 page) {
    return GFL_HIDGetTouchPressedRect(sPokestarBookTouchRects[page]);
}

// Makes the party of a movie's cast
static void PokestarBook_LoadCast(PokestarBookWork *wk, u32 movie) {
    PokestarBook_FreeCast(wk);
    wk->party = PokemonParty_Create(wk->heapId);
    EventPokestar_CreateCastPartyFromSave(wk->param->playerInfo, wk->party, wk->heapId, movie,
                                          POKESTAR_CAST_SIDE_OPPONENT);
    PokestarBook_ReadCast(wk);
}

static void PokestarBook_FreeCast(PokestarBookWork *wk) {
    if (wk->party != NULL) {
        GFL_HeapFree(wk->party);
        wk->party = NULL;
    }
}

// Reads what the pages show of the cast's Pokémon
static void PokestarBook_ReadCast(PokestarBookWork *wk) {
    int i;
    int j;

    wk->castCount = PokemonParty_GetPkmCount(wk->party);
    for (i = 0; i < CAST_COUNT; i++) {
        wk->cast[i].species = 0;
        wk->cast[i].sex = 0;
        wk->cast[i].level = 0;
        wk->cast[i].item = 0;
        wk->cast[i].type1 = 0;
        wk->cast[i].type2 = 0;
        for (j = 0; j < MOVE_COUNT; j++) {
            wk->cast[i].moves[j] = 0;
            wk->cast[i].moveTypes[j] = 0;
        }
    }
    for (i = 0; i < wk->castCount; i++) {
        PartyPkm *pkm = PokemonParty_GetPkm(wk->party, i);

        wk->cast[i].species = PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
        wk->cast[i].sex = PokemonParty_GetSex(pkm);
        wk->cast[i].level = PokemonParty_GetParam(pkm, PKM_PARAM_LEVEL, NULL);
        wk->cast[i].item = PokemonParty_GetParam(pkm, PKM_PARAM_ITEM, NULL);
        wk->cast[i].ability = PokemonParty_GetParam(pkm, PKM_PARAM_ABILITY, NULL);
        wk->cast[i].type1 = PokemonParty_GetParam(pkm, PKM_PARAM_TYPE1, NULL);
        wk->cast[i].type2 = PokemonParty_GetParam(pkm, PKM_PARAM_TYPE2, NULL);
        for (j = 0; j < MOVE_COUNT; j++) {
            wk->cast[i].moves[j] = PokemonParty_GetParam(pkm, PKM_PARAM_MOVE1 + j, NULL);
            if (wk->cast[i].moves[j] != MOVE_NONE) {
                wk->cast[i].moveTypes[j] = PML_MoveGetParam(wk->cast[i].moves[j], MOVE_PARAM_TYPE);
            }
        }
    }
}

// Lists the movies that the player can film
static void PokestarBook_ListMovies(PokestarBookWork *wk) {
    int count = 0;
    int i;

    for (i = 0; i < LIST_MOVIE_COUNT; i++) {
        if (PokestarSave_IsMovieUnlocked(wk->param->save, i) == TRUE) {
            wk->movies[count].movie = i;
            if (!PokestarSave_IsMovieFilmed(wk->param->save, i)) {
                wk->movies[count].isNew = TRUE;
            }
            wk->movies[count].series = sPokestarBookSeries[i] & 3;
            count++;
        }
    }
    wk->movieCount = count;
}

// The movie of an item of the list, or POKESTAR_BOOK_CANCEL past its end
static s32 PokestarBook_GetMovie(PokestarBookWork *wk, s32 index) {
    if (index >= wk->movieCount) {
        return POKESTAR_BOOK_CANCEL;
    }
    return wk->movies[index].movie;
}

// Has the VBlank send the palettes of a series to the upper screen
static void PokestarBook_TransferSeriesPalette(PokestarBookWork *wk, u32 series) {
    NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_BG_PLTT_MAIN, 0, wk->palettes[series]->pRawData, 5 * 0x20);
    NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_BG_PLTT_MAIN, 5 * 0x20, wk->textPalettes[series]->pRawData,
                                       3 * 0x20);
}

static void PokestarBook_LoadSeriesPalettes(PokestarBookWork *wk) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_PKWD, wk->heapId);
    int i;

    for (i = 0; i < SERIES_COUNT; i++) {
        wk->paletteFiles[i] =
            GFL_G2DIOReadNCLRArc(arc, sPokestarBookSeriesPalettes[i][0], &wk->palettes[i], wk->heapId);
    }
    for (i = 0; i < SERIES_COUNT; i++) {
        wk->textPaletteFiles[i] =
            GFL_G2DIOReadNCLRArc(arc, sPokestarBookSeriesPalettes[i][1], &wk->textPalettes[i], wk->heapId);
    }
    GFL_ArcToolFree(arc);
}

static void PokestarBook_FreeSeriesPalettes(PokestarBookWork *wk) {
    int i;

    for (i = 0; i < SERIES_COUNT; i++) {
        if (wk->paletteFiles[i] != NULL) {
            GFL_HeapFree(wk->paletteFiles[i]);
            wk->paletteFiles[i] = NULL;
        }
        if (wk->textPaletteFiles[i] != NULL) {
            GFL_HeapFree(wk->textPaletteFiles[i]);
            wk->textPaletteFiles[i] = NULL;
        }
    }
}

// Shows the upper screen's poster and texts, which stay hidden in touch mode unless force is set
static void PokestarBook_ShowMovie(PokestarBookWork *wk, BOOL force) {
    BOOL visible = TRUE;

    if (!force) {
        if (GCTX_HIDIsUsingTouch() == TRUE) {
            visible = FALSE;
        }
        GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG1, visible);
        GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG2, visible);
    } else {
        GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG1, visible);
        GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG2, visible);
    }
}

static void PokestarBook_CreateList(PokestarBookWork *wk) {
    FrameListSetup setup = sPokestarBookListSetup;
    ArcTool *arc;
    int i;

    setup.work = wk;
    PokestarBook_FreeList(wk);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_PKWD, wk->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 20, 6, 0, 0, FALSE, wk->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 0, PALTYPE_SUB_BG, 0, 0x20, wk->heapId);
    setup.callbacks = &sPokestarBookListCallbacks;
    setup.count = wk->movieCount;
    setup.cursorPos = wk->cursorPos;
    setup.scroll = wk->scroll;
    if (wk->movieCount <= LIST_ROWS) {
        setup.touch = sPokestarBookShortListTouch;
    }
    wk->list = FrameList_Create(&setup, wk->heapId);
    FrameList_LoadScreen(wk->list, arc, 29, FALSE, 0);
    FrameList_LoadScreen(wk->list, arc, 30, FALSE, 1);
    FrameList_LoadScreen(wk->list, arc, 31, FALSE, 2);
    FrameList_LoadScreen(wk->list, arc, 32, FALSE, 3);
    FrameList_LoadCursorPalette(wk->list, arc, 0, 0, 1);
    GFL_ArcToolFree(arc);
    for (i = 0; i < setup.count; i++) {
        FrameList_AddItem(wk->list, wk->movies[i].series, wk->movies[i].movie + PokewoodLines_Text_BrycenMan);
    }
    wk->flags &= ~FLAG_LIST_DRAWN;
    if (!FrameList_Draw(wk->list)) {
        wk->flags |= FLAG_LIST_DRAWN;
    }
    GFL_BGSystemResetStdPalette(4, GX_RGB(29, 28, 25));
}

static s32 PokestarBook_UpdateList(PokestarBookWork *wk) {
    s32 result = FRAMELIST_NONE;

    if (wk->list != NULL) {
        result = FrameList_Main(wk->list);
    }
    return result;
}

// Acts on what the list returned. Returns 1 when the cursor moved or the list scrolled, 2 when a movie was picked
// and 3 for FRAMELIST_CURSOR_SHOWN, else 0
static s32 PokestarBook_HandleListResult(PokestarBookWork *wk, u32 result) {
    s32 action = LIST_RESULT_NONE;
    BOOL moved = FALSE;

    switch (result) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        action = LIST_RESULT_PICKED;
        break;
    case FRAMELIST_PAGE_UP:
    case FRAMELIST_CURSOR_TOP:
        wk->flags |= FLAG_PAGE_UP;
        action = LIST_RESULT_MOVED;
        break;
    case FRAMELIST_PAGE_DOWN:
    case FRAMELIST_CURSOR_BOTTOM:
        wk->flags |= FLAG_PAGE_DOWN;
        action = LIST_RESULT_MOVED;
        break;
    case FRAMELIST_JUMP_TOP:
    case FRAMELIST_JUMP_BOTTOM:
        action = LIST_RESULT_MOVED;
        moved = TRUE;
        break;
    case FRAMELIST_BAR:
    case FRAMELIST_SCROLL:
    case FRAMELIST_CURSOR_MOVE:
        action = LIST_RESULT_MOVED;
        break;
    case FRAMELIST_CURSOR_SHOWN:
        action = LIST_RESULT_CURSOR_SHOWN;
        break;
    }
    if (action == LIST_RESULT_MOVED) {
        wk->pageStep = PAGE_STEP_LIST_SCROLL;
        if (wk->flags & FLAG_PAGE_UP) {
            PokestarBook_PlayAnim(wk, GROUP_BAR, BAR_LEFT, BAR_ANIM_LEFT_SELECTED);
        } else if (wk->flags & FLAG_PAGE_DOWN) {
            PokestarBook_PlayAnim(wk, GROUP_BAR, BAR_RIGHT, BAR_ANIM_RIGHT_SELECTED);
        }
        if (moved == TRUE) {
            FrameList_SetCursor(wk->list, FrameList_GetCursor(wk->list));
            PokestarBook_UpdateNewMarks(wk, TRUE);
        }
    } else if (action == LIST_RESULT_PICKED) {
        PokestarBook_SaveListPosition(wk);
        wk->pageStep = PAGE_STEP_LIST_WAIT_PRINT;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        wk->flags |= FLAG_SHOW_MOVIE;
        FrameList_SetRowPalette(wk->list, (u16)wk->cursorPos, 1);
        PokestarBook_SetArrows(wk, 0, wk->movieCount - 1, wk->selected);
    }
    if (action != LIST_RESULT_NONE && action != LIST_RESULT_PICKED) {
        PokestarBook_ShowMovie(wk, FALSE);
    }
    return action;
}

static void PokestarBook_FreeList(PokestarBookWork *wk) {
    if (wk->list != NULL) {
        FrameList_Free(wk->list);
        wk->list = NULL;
    }
}

static void PokestarBook_ClearList(PokestarBookWork *wk) {
    GFL_BGSystemClearScript(6);
    GFL_BGSystemQueueScriptLoad(6);
    PokestarBook_SaveListPosition(wk);
}

static void PokestarBook_RecreateList(PokestarBookWork *wk) {
    if (wk->list != NULL) {
        PokestarBook_CreateList(wk);
    }
}

static void PokestarBook_SaveListPosition(PokestarBookWork *wk) {
    if (wk->list != NULL) {
        wk->selected = FrameList_GetSelected(wk->list);
        wk->cursorPos = FrameList_GetCursor(wk->list);
        wk->scroll = FrameList_GetScroll(wk->list);
    }
}

static void PokestarBookList_Print(void *work, u32 index, PrintWindow *window, s16 y, BOOL firstBG) {
    PokestarBookWork *wk = work;

    PokestarBook_PrintListItem(wk, index, window, wk->msgData[MESSAGE_LINES]);
}

static void PokestarBookList_Select(void *work, u32 index, BOOL moved) {
}

static void PokestarBookList_Scroll(void *work, s16 delta) {
    PokestarBookWork *wk = work;

    PokestarBook_UpdateNewMarks(wk, FALSE);
    PokestarBook_ScrollNewMarks(wk, delta);
}

// Prints an item of the list, whose value is the message of its movie's title
static void PokestarBook_PrintListItem(PokestarBookWork *wk, u32 index, PrintWindow *window, MsgData *msgData) {
    PrintQueue *queue = FrameList_GetPrintQueue(wk->list);

    PokestarBook_PrintItemTitle(wk, window, queue, msgData, FrameList_GetValue(wk->list, index));
}

// Prints a message in the middle of a window
static void PokestarBook_PrintCentered(PokestarBookWork *wk, PrintWindow *window, PrintQueue *queue, MsgData *msgData,
                                       u32 messageId, u16 color, s32 y) {
    StrBuf *stringBuffer = GFL_MessageDataLoadStringBufferNew(msgData, messageId);
    s32 width = GFL_FontGetBlockWidth(stringBuffer, wk->font, 0);
    s32 windowWidth = BmpWindow_GetSizeX(window->window) * 8;

    PrintWindow_Print(window, queue, (windowWidth - width) / 2 + 3, y, stringBuffer, wk->font, color);
    GFL_StringBufFree(stringBuffer);
}

static void PokestarBook_PrintItemTitle(PokestarBookWork *wk, PrintWindow *window, PrintQueue *queue, MsgData *msgData,
                                        u32 messageId) {
    PokestarBook_PrintCentered(wk, window, queue, msgData, messageId, PRINT_COLOR(15, 14, 0), 4);
}

// Asks what to do with the movie that was picked, in a message box on the lower screen
static void PokestarBook_PrintQuestion(PokestarBookWork *wk) {
    s32 movie;
    StrBuf *buf;
    StrBuf *format;

    LoadSystemMessageBox(4, 1, 9, 0, wk->heapId);
    BmpWindow_DrawFrame(wk->subWindows[0].window, FALSE, 1, 9);
    BmpWindow_FlushMap(wk->subWindows[0].window);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(wk->subWindows[0].window));
    GFL_BitmapFill(BmpWindow_GetBitmap(wk->subWindows[0].window), 15);
    BmpWindow_FlushChar(wk->subWindows[0].window);
    PokestarBook_FillWindow(wk, TRUE, 0, 15);
    movie = PokestarBook_GetMovie(wk, wk->selected);
    buf = GFL_StringBufCreate(0x80, wk->heapId);
    loadPokestarLineToStringBuffer(wk->wordSet, 0, movie);
    format = GFL_MessageDataLoadStringBufferNew(wk->msgData[MESSAGE_LINES], sPokestarBookMenuMessages[0]);
    GFL_WordSetFormatStringBuffer(wk->wordSet, buf, format);
    PrintWindow_Print(&wk->subWindows[0], wk->printQueue, 0, 0, buf, wk->font, PRINT_COLOR(1, 2, 15));
    GFL_StringBufFree(format);
    GFL_StringBufFree(buf);
}

static void PokestarBook_ClearQuestion(PokestarBookWork *wk) {
    GFL_BGSystemClearBG(4);
}

// Creates the menu of a movie: to film it, to see its details or to quit
static void PokestarBook_CreateMenu(PokestarBookWork *wk) {
    AppTaskMenuInit init;
    int i;

    init.heapId = wk->heapId;
    init.itemCount = MENU_ITEM_COUNT;
    init.items = wk->menuItems;
    init.positionType = APP_TASKMENU_POSITION_BOTTOM_RIGHT;
    init.x = 32;
    init.y = 24;
    init.width = 13;
    init.height = 3;
    for (i = 0; i < MENU_ITEM_COUNT; i++) {
        wk->menuItems[i].str = GFL_StringBufCreate(100, wk->heapId);
        GFL_MessageDataLoadStringBuffer(wk->msgData[MESSAGE_LINES], sPokestarBookMenuMessages[1 + i],
                                        wk->menuItems[i].str);
        wk->menuItems[i].color = PRINT_COLOR(14, 15, 0);
        if (i == MENU_QUIT) {
            wk->menuItems[i].type = APP_TASKMENU_ITEM_RETURN;
        } else {
            wk->menuItems[i].type = 0;
        }
    }
    wk->menu = AppTaskMenu_Create(&init, wk->menuResource);
    for (i = 0; i < MENU_ITEM_COUNT; i++) {
        GFL_StringBufFree(wk->menuItems[i].str);
    }
}

static void PokestarBook_FreeMenu(PokestarBookWork *wk) {
    if (wk->menu != NULL) {
        AppTaskMenu_Free(wk->menu);
        wk->menu = NULL;
    }
}

// The item of the menu that was picked, once it has flashed, or -1
static s32 PokestarBook_UpdateMenu(PokestarBookWork *wk) {
    if (wk->menu == NULL) {
        return MENU_RESULT_PENDING;
    }
    AppTaskMenu_Update(wk->menu);
    if (AppTaskMenu_IsFlashFinished(wk->menu)) {
        return AppTaskMenu_GetCursorPosition(wk->menu);
    }
    return MENU_RESULT_PENDING;
}

// Reads the trainer class of a movie's costar for the player's sex
static void PokestarBook_LoadTrainerClass(PokestarBookWork *wk, u32 movie) {
    s32 gender = GENDER_MALE;
    PokestarBookMovieFile *file;

    if (getTrainerGender(wk->param->playerInfo) == GENDER_FEMALE) {
        gender = GENDER_FEMALE;
    }
    file = GFL_ArcSystemReadHeapNew(ARCID_POKEWOOD_MOVIE, movie, wk->heapId);
    wk->trainerClass = file->trainerClass[gender][MOVIE_TRAINER_CLASS_FILM];
    GFL_HeapFree(file);
}

// Shows the list's scroll bar when the list scrolls
static void PokestarBook_ShowScrollBar(PokestarBookWork *wk) {
    BOOL visible = TRUE;

    if (wk->movieCount <= LIST_ROWS) {
        visible = FALSE;
    }
    PokestarBook_SetActorVisible(wk, GROUP_MARK, MARK_SCROLL_BAR, visible);
}

static void PokestarBook_UpdateScrollBar(PokestarBookWork *wk) {
    CellActorPosition pos;

    if (wk->movieCount > LIST_ROWS) {
        CellActor_GetSurfacePosition(wk->markActors[MARK_SCROLL_BAR], &pos, CELL_ACTOR_SURFACE_SUB);
        pos.y = FrameList_ClampBarPosition(wk->list, pos.y);
        if (pos.y < 8) {
            pos.y = 8;
        } else if (pos.y > 160) {
            pos.y = 160;
        }
        CellActor_SetSurfacePosition(wk->markActors[MARK_SCROLL_BAR], &pos, CELL_ACTOR_SURFACE_SUB);
    }
}

// Shows the marks of the list's rows whose movie was not filmed yet, a row off when the list starts scrolling. reset
// puts them on their rows
static void PokestarBook_UpdateNewMarks(PokestarBookWork *wk, BOOL reset) {
    CellActorPosition pos;
    s32 scroll;
    s32 dir;
    int i;

    wk->newMarks = 0;
    if (reset == TRUE) {
        wk->lastScroll = -1;
    }
    scroll = FrameList_GetScroll(wk->list);
    if (scroll == wk->lastScroll) {
        return;
    }
    if (scroll > wk->lastScroll) {
        dir = 1;
    } else {
        dir = -1;
    }
    if (reset == TRUE) {
        dir = 0;
    }
    for (i = 0; i < LIST_ROWS; i++) {
        if (wk->movies[scroll + i].isNew) {
            wk->newMarks |= 1 << i;
        }
    }
    if (scroll > 0 && wk->movies[scroll - 1].isNew) {
        wk->newMarks |= 1 << LIST_ROWS;
    }
    if (scroll + LIST_ROWS < wk->movieCount && wk->movies[scroll + LIST_ROWS].isNew) {
        wk->newMarks |= 1 << (LIST_ROWS + 1);
    }
    for (i = 0; i < NEW_MARK_COUNT; i++) {
        BOOL visible = FALSE;

        if (wk->newMarks & (1 << i)) {
            visible = TRUE;
        }
        PokestarBook_SetActorVisible(wk, GROUP_MARK, MARK_NEW + i, visible);
    }
    for (i = 0; i < NEW_MARK_COUNT; i++) {
        CellActor_GetSurfacePosition(wk->markActors[MARK_NEW + i], &pos, CELL_ACTOR_SURFACE_SUB);
        pos.x = PokestarBook_GetPosition(wk, (u32)(i + POSITION_NEW_MARKS) * 2);
        pos.y = PokestarBook_GetPosition(wk, (i + POSITION_NEW_MARKS) * 2 + 1);
        pos.y += (s16)(dir * 24);
        CellActor_SetSurfacePosition(wk->markActors[MARK_NEW + i], &pos, CELL_ACTOR_SURFACE_SUB);
    }
    wk->lastScroll = scroll;
}

static void PokestarBook_ScrollNewMarks(PokestarBookWork *wk, s16 delta) {
    CellActorPosition pos;
    int i;

    for (i = 0; i < NEW_MARK_COUNT; i++) {
        CellActor_GetSurfacePosition(wk->markActors[MARK_NEW + i], &pos, CELL_ACTOR_SURFACE_SUB);
        pos.y -= delta;
        CellActor_SetSurfacePosition(wk->markActors[MARK_NEW + i], &pos, CELL_ACTOR_SURFACE_SUB);
    }
}

// Reads the name of the player's role from each movie's script
static void PokestarBook_LoadRoleNames(PokestarBookWork *wk) {
    s32 gender = GENDER_MALE;
    int i;

    if (getTrainerGender(wk->param->playerInfo) == GENDER_FEMALE) {
        gender = GENDER_FEMALE;
    }
    for (i = 0; i < LIST_MOVIE_COUNT; i++) {
        wk->msgData[MESSAGE_SCRIPT] = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE,
                                                                sPokestarBookScriptBanks[i * 2 + gender], wk->heapId);
        wk->roleNames[i] =
            GFL_MessageDataLoadStringBufferNew(wk->msgData[MESSAGE_SCRIPT], sPokestarBookRoleNameMessage[0]);
        GFL_MessageDataFree(wk->msgData[MESSAGE_SCRIPT]);
    }
    wk->msgData[MESSAGE_SCRIPT] = NULL;
}

static void PokestarBook_FreeRoleNames(PokestarBookWork *wk) {
    int i;

    for (i = 0; i < LIST_MOVIE_COUNT; i++) {
        GFL_StringBufFree(wk->roleNames[i]);
        wk->roleNames[i] = NULL;
    }
}

static u32 PokestarBook_GetPosterGraphicIdx(PokestarBookWork *wk, u32 movie) {
    return sPokestarBookPosterGraphics[movie];
}

static void PokestarBook_Unused1(PokestarBookWork *wk) {
}

static void PokestarBook_Unused2(PokestarBookWork *wk) {
}
