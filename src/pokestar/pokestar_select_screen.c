// The ROM names this file pkwd_selectscreen.c.
#include "types.h"
#include "app/ui/ui_scene.h"
#include "app/ui/ui_touch_bar.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "constants/sound.h"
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
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_species_names.h"
#include "pokestar/pokestar_select_screen.h"
#include "pokestar/pokestar_select_screen_graphic.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_pokestar.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_blink_palette_anim.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"
#include "text/system/pokewood_lines.h"

// Pokéstar Studios' movie select screen: the eight screens of the theater, four to a page, with the poster, the
// tagline and the release date of the movie under the cursor on the top screen. Picking a movie asks whether to watch
// it or, when the screen was opened to make room, to remove it; its details list the cast and the box office. Named
// after the ROM's "pkwd_selectscreen.c" (the other file of the overlay is pkwd_selectscreen_graphic.c)

#define SCREEN_COUNT 8
#define PAGE_SIZE 4
#define CAST_COUNT 6
#define MENU_ITEM_MAX 3
#define MARK_COUNT 1

// The poster and the frame color of a screen with no movie
#define MOVIE_NONE (-1)
#define FRAME_COLOR_EMPTY 4

#define CURSOR_NONE (-1)

// The files of the poster of a screen with no movie
#define POSTER_PALETTE_FILE_NONE 49
#define POSTER_CHARS_FILE_NONE 63
#define POSTER_SCREEN_FILE_NONE 78

enum {
    WINDOW_SCREEN,
    WINDOW_TITLE = PAGE_SIZE,
    WINDOW_TAGLINE,
    WINDOW_RELEASE,
    // The windows that stay
    WINDOW_STATIC_COUNT,
    WINDOW_MESSAGE = WINDOW_STATIC_COUNT,
    WINDOW_DETAILS,
    WINDOW_COUNT,
};

enum {
    MENU_WATCH,
    MENU_REMOVE,
    MENU_YES_NUMBER,
};

enum {
    STATE_FADE_IN,
    STATE_WAIT_FADE_IN,
    STATE_START_INPUT,
    STATE_INPUT,
    STATE_WAIT_BLINK,
    STATE_WAIT_MESSAGE,
    STATE_ASK_REMOVE_SURE,
    STATE_OPEN_WATCH_MENU,
    STATE_WATCH_MENU,
    STATE_OPEN_REMOVE_MENU,
    STATE_REMOVE_MENU,
    STATE_OPEN_YES_NO_MENU,
    STATE_YES_NO_MENU,
    STATE_FADE_OUT,
    STATE_WAIT_FADE_OUT,
    STATE_OPEN_DETAILS,
    STATE_DETAILS,
};

typedef struct {
    // The BG system's state: never read or written
    u32 state;
} PokestarSelectScreenBG;

// The resources of a group of cell actors
typedef struct {
    u32 chars;
    u32 palette;
    u32 cellAnims;
} PokestarSelectScreenActorResource;

// A screen of the theater and its movie: the fields of the downloaded movie in its slot
typedef struct {
    u32 screen;
    // Pokestar_LoadDownloadedMovie's result, 1 when the slot has a movie
    u32 loaded;
    s32 movie;
    // In tenths of a billion
    s32 gross;
    u32 rank;
    // The year since 2000, the month and the day in the three high bytes
    u32 date;
    // The hour and the minute in the two middle bytes
    u32 time;
    u16 cast[CAST_COUNT];
    WordSet *wordSet;
    u32 watched;
} PokestarSelectScreenMovie;

typedef struct {
    u16 heapId;
    PokestarSelectScreenBG bg;
    PokestarSelectScreenParam *param;
    StringBuf *stringBuffer;
    PokestarSelectScreenGraphic *graphic;
    TouchBar *touchBar;
    PokestarSelectScreenActorResource touchBarResource;
    Font *font;
    WordSet *wordSet;
    PrintQueue *printQueue;
    PrintStream *stream;
    MessageData *messageData;
    TCBExManager *tcbManager;
    u32 state;
    u32 nextState;
    TCB *vblankTask;
    // Set to have the VBlank load the poster of the movie under the cursor
    BOOL posterDirty;
    AppTaskMenuResource *menuResource;
    AppTaskMenu *menu;
    PokestarSelectScreenActorResource newResource;
    // The marks of the screens whose movie has not been watched
    CellActor *newMarks[PAGE_SIZE];
    PokestarSelectScreenActorResource markResource;
    // The upper screen's mark of the movie's rank
    CellActor *marks[MARK_COUNT];
    PrintWindow windows[WINDOW_COUNT];
    s16 cursor;
    s16 lastCursor;
    // Whether the cursor was put by a touch, which the keys take back to the first screen
    BOOL touched;
    BlinkPaletteAnim *blinks[PAGE_SIZE];
    u32 page;
    // Never read or written
    u32 unkE4;
    PokestarSelectScreenMovie movies[SCREEN_COUNT];
    // The screens with a movie first
    PokestarSelectScreenMovie *sorted[SCREEN_COUNT];
} PokestarSelectScreenWork;

// A file of a poster: where it goes, the file, and as in pkwd_count.c the offset and the size or palette
typedef struct {
    u8 target;
    u8 fileId;
    u8 offset;
    u8 extra;
} PokestarSelectScreenLoad;

typedef struct {
    u8 x;
    u8 y;
} PokestarSelectScreenPosition;

typedef struct {
    u32 x;
    u32 y;
} PokestarSelectScreenTextPosition;

typedef struct {
    u16 bg;
    u16 palette;
    u8 x;
    u8 y;
    u8 width;
    u8 height;
} PokestarSelectScreenWindowSetup;

// A menu: the messages and types of its items, and its width in tiles
typedef struct {
    u32 *messages;
    s32 count;
    u32 width;
    u32 types[4];
} PokestarSelectScreenMenu;

typedef BOOL (*PokestarSelectScreenStateFunction)(PokestarSelectScreenWork *work);

static BOOL PokestarSelectScreen_Init(GameProc *proc, u32 *state, void *param, void *work);
static int PokestarSelectScreen_GetScreen(PokestarSelectScreenWork *work, s32 cursor);
static void PokestarSelectScreen_CreateBlinks(PokestarSelectScreenWork *work);
static void PokestarSelectScreen_FreeBlinks(PokestarSelectScreenWork *work);
static BOOL PokestarSelectScreen_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PokestarSelectScreen_Main(GameProc *proc, u32 *state, void *param, void *work);
static void PokestarSelectScreen_VBlank(TCB *tcb, void *data);
static void PokestarSelectScreenBG_Load(PokestarSelectScreenBG *bg, HeapID heapId);
static void PokestarSelectScreenBG_LoadPoster(PokestarSelectScreenBG *bg, s32 movie, s32 cursor);
static TouchBar *PokestarSelectScreen_CreateTouchBar(PokestarSelectScreenWork *work, CellActorUnit *unit,
                                                     HeapID heapId);
static void PokestarSelectScreen_FreeTouchBar(PokestarSelectScreenWork *work);
static void PokestarSelectScreen_UpdateTouchBar(TouchBar *touchBar);
static AppTaskMenu *PokestarSelectScreen_CreateMenu(AppTaskMenuResource *res, MessageData *messageData, HeapID heapId,
                                                    u32 kind);
static void PokestarSelectScreen_FreeMenu(AppTaskMenu *menu);
static void PokestarSelectScreen_UpdateMenu(AppTaskMenu *menu);
static void PokestarSelectScreen_LoadNewMarkResource(PokestarSelectScreenWork *work);
static void PokestarSelectScreen_FreeNewMarkResource(PokestarSelectScreenWork *work);
static void PokestarSelectScreen_CreateNewMarks(PokestarSelectScreenWork *work);
static void PokestarSelectScreen_ShowNewMarks(PokestarSelectScreenWork *work, u32 page);
static void PokestarSelectScreen_FreeNewMarks(PokestarSelectScreenWork *work);
static void PokestarSelectScreen_LoadMarkResource(PokestarSelectScreenWork *work);
static void PokestarSelectScreen_FreeMarkResource(PokestarSelectScreenWork *work);
static void PokestarSelectScreen_CreateMarks(PokestarSelectScreenWork *work);
static void PokestarSelectScreen_FreeMarks(PokestarSelectScreenWork *work);
static void PokestarSelectScreen_SetMarkVisible(PokestarSelectScreenWork *work, u32 mark, BOOL visible);
static void PokestarSelectScreen_SetMarkSequence(PokestarSelectScreenWork *work, u32 mark, s32 sequence);
static BOOL PokestarSelectScreen_FlushWindows(PokestarSelectScreenWork *work);
static void PokestarSelectScreen_CreateWindows(PokestarSelectScreenWork *work);
static void PokestarSelectScreen_FreeWindows(PokestarSelectScreenWork *work);
static void PokestarSelectScreen_ShowWindow(PokestarSelectScreenWork *work, u32 window);
static void PokestarSelectScreen_LoadMovies(PokestarSelectScreenWork *work, PokestarSelectScreenParam *param);
static s32 PokestarSelectScreen_ReadTouch(PokestarSelectScreenWork *work);
static s32 PokestarSelectScreen_ReadKeys(PokestarSelectScreenWork *work);
static void PokestarSelectScreen_InitText(PokestarSelectScreenWork *work);
static void PokestarSelectScreen_FreeText(PokestarSelectScreenWork *work);
static void PokestarSelectScreen_PrintScreens(PokestarSelectScreenWork *work);
static void PokestarSelectScreen_PrintCentered(PrintWindow *window, PrintQueue *queue, StringBuf *stringBuffer, s32 y,
                                               Font *font, u16 color);
static void PokestarSelectScreen_PrintMovie(PokestarSelectScreenWork *work, s32 screen);
static void PokestarSelectScreen_SetBlink(PokestarSelectScreenWork *work, s32 cursor);
static void PokestarSelectScreen_UpdateCursor(PokestarSelectScreenWork *work);
static void PokestarSelectScreen_PrintMessage(PokestarSelectScreenWork *work, u32 messageId);
static void PokestarSelectScreen_PrintDetails(PokestarSelectScreenWork *work, int screen);
static BOOL PokestarSelectScreen_RunState(PokestarSelectScreenWork *work);
static BOOL PokestarSelectScreen_FadeIn(PokestarSelectScreenWork *work);
static BOOL PokestarSelectScreen_WaitFadeIn(PokestarSelectScreenWork *work);
static BOOL PokestarSelectScreen_StartInput(PokestarSelectScreenWork *work);
static s32 PokestarSelectScreen_GetLastCursor(PokestarSelectScreenWork *work);
static BOOL PokestarSelectScreen_Input(PokestarSelectScreenWork *work);
static BOOL PokestarSelectScreen_WaitBlink(PokestarSelectScreenWork *work);
static BOOL PokestarSelectScreen_WaitMessage(PokestarSelectScreenWork *work);
static BOOL PokestarSelectScreen_AskRemoveSure(PokestarSelectScreenWork *work);
static s32 PokestarSelectScreen_GetMenuResult(PokestarSelectScreenWork *work);
static BOOL PokestarSelectScreen_OpenWatchMenu(PokestarSelectScreenWork *work);
static BOOL PokestarSelectScreen_WatchMenu(PokestarSelectScreenWork *work);
static BOOL PokestarSelectScreen_OpenRemoveMenu(PokestarSelectScreenWork *work);
static BOOL PokestarSelectScreen_RemoveMenu(PokestarSelectScreenWork *work);
static BOOL PokestarSelectScreen_OpenYesNoMenu(PokestarSelectScreenWork *work);
static BOOL PokestarSelectScreen_YesNoMenu(PokestarSelectScreenWork *work);
static BOOL PokestarSelectScreen_FadeOut(PokestarSelectScreenWork *work);
static BOOL PokestarSelectScreen_WaitFadeOut(PokestarSelectScreenWork *work);
static BOOL PokestarSelectScreen_OpenDetails(PokestarSelectScreenWork *work);
static BOOL PokestarSelectScreen_Details(PokestarSelectScreenWork *work);
static void PokestarSelectScreen_ShowPageIcons(PokestarSelectScreenWork *work, BOOL visible);

static u32 sPokestarSelectScreenYesNoMessages[2] = { PokewoodLines_Text_Yes, PokewoodLines_Text_No };

static u32 sPokestarSelectScreenWatchMessages[3] = {
    PokewoodLines_Text_Watch,
    PokewoodLines_Text_Details,
    PokewoodLines_Text_Back,
};

static u32 sPokestarSelectScreenRemoveMessages[3] = {
    PokewoodLines_Text_Remove,
    PokewoodLines_Text_Details,
    PokewoodLines_Text_Back,
};

// clang-format off
static PokestarSelectScreenStateFunction sPokestarSelectScreenStates[] = {
    PokestarSelectScreen_FadeIn,        PokestarSelectScreen_WaitFadeIn,     PokestarSelectScreen_StartInput,
    PokestarSelectScreen_Input,         PokestarSelectScreen_WaitBlink,      PokestarSelectScreen_WaitMessage,
    PokestarSelectScreen_AskRemoveSure, PokestarSelectScreen_OpenWatchMenu,  PokestarSelectScreen_WatchMenu,
    PokestarSelectScreen_OpenRemoveMenu, PokestarSelectScreen_RemoveMenu,    PokestarSelectScreen_OpenYesNoMenu,
    PokestarSelectScreen_YesNoMenu,     PokestarSelectScreen_FadeOut,        PokestarSelectScreen_WaitFadeOut,
    PokestarSelectScreen_OpenDetails,   PokestarSelectScreen_Details,
};

// clang-format on

// Where the upper screen's rank mark goes
static const PokestarSelectScreenPosition sPokestarSelectScreenMarkPosition[MARK_COUNT] = { { 240, 152 } };

// The rank mark's animation for each rank
static const s16 sPokestarSelectScreenRankSequences[4] = { 11, 10, 12, 12 };

// The messages of the release date: the date, the time and, twice, the heading. The reads are folded, so the table
// is only in the ROM's data
static const u16 sPokestarSelectScreenReleaseMessages[4] = {
    PokewoodLines_Text_Empty_14,
    PokewoodLines_Text_Empty_15,
    PokewoodLines_Text_ReleaseDate,
    PokewoodLines_Text_ReleaseDate,
};

static const PokestarSelectScreenPosition sPokestarSelectScreenNewMarkPosition[PAGE_SIZE] = {
    { 14, 20 },
    { 14, 60 },
    { 14, 100 },
    { 14, 140 },
};

static const TouchRect sPokestarSelectScreenTouchRects[PAGE_SIZE + 1] = {
    { 0, 40, 0, 255 }, { 0, 80, 0, 255 }, { 0, 120, 0, 255 }, { 0, 160, 0, 255 }, { TOUCH_RECT_END, 0, 0, 0 },
};

// The color of each movie's frame in the list, by its series
static const u8 sPokestarSelectScreenFrameColors[POKESTAR_MOVIE_TABLE_COUNT] = {
    0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2,
    2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 0, 0,
};

// The graphics of each movie's poster
static const u8 sPokestarSelectScreenPosterGraphics[POKESTAR_MOVIE_TABLE_COUNT] = {
    0, 11, 11, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3,  4,  4,  4,  5,  5, 5,
    6, 6,  6,  7, 7, 7, 7, 8, 8, 8, 9, 9, 9, 9, 10, 10, 10, 10, 12, 0,
};

// Where the details put the names of the cast
static const PokestarSelectScreenTextPosition sPokestarSelectScreenCastPosition[CAST_COUNT] = {
    { 8, 16 }, { 72, 16 }, { 144, 16 }, { 8, 32 }, { 72, 32 }, { 144, 32 },
};

static const PokestarSelectScreenLoad sPokestarSelectScreenPosterChars[14] = {
    { 1, 0x32, 0, 0 }, { 1, 0x33, 0, 0 }, { 1, 0x34, 0, 0 }, { 1, 0x35, 0, 0 }, { 1, 0x36, 0, 0 },
    { 1, 0x37, 0, 0 }, { 1, 0x38, 0, 0 }, { 1, 0x39, 0, 0 }, { 1, 0x3a, 0, 0 }, { 1, 0x3b, 0, 0 },
    { 1, 0x3c, 0, 0 }, { 1, 0x3d, 0, 0 }, { 1, 0x3e, 0, 0 }, { 0xff, 0, 0, 0 },
};

static const PokestarSelectScreenLoad sPokestarSelectScreenPosterPalettes[14] = {
    { 0, 0x24, 0, 1 }, { 0, 0x25, 0, 1 }, { 0, 0x26, 0, 1 }, { 0, 0x27, 0, 1 }, { 0, 0x28, 0, 1 },
    { 0, 0x29, 0, 1 }, { 0, 0x2a, 0, 1 }, { 0, 0x2b, 0, 1 }, { 0, 0x2c, 0, 1 }, { 0, 0x2d, 0, 1 },
    { 0, 0x2e, 0, 1 }, { 0, 0x2f, 0, 1 }, { 0, 0x30, 0, 1 }, { 0xff, 0, 0, 0 },
};

static const PokestarSelectScreenLoad sPokestarSelectScreenPosterScreens[14] = {
    { 1, 0x40, 0, 0 }, { 1, 0x41, 0, 0 }, { 1, 0x43, 0, 0 }, { 1, 0x44, 0, 0 }, { 1, 0x45, 0, 0 },
    { 1, 0x46, 0, 0 }, { 1, 0x47, 0, 0 }, { 1, 0x48, 0, 0 }, { 1, 0x49, 0, 0 }, { 1, 0x4a, 0, 0 },
    { 1, 0x4b, 0, 0 }, { 1, 0x4c, 0, 0 }, { 1, 0x4d, 0, 0 }, { 0xff, 0, 0, 0 },
};

const GameProcFunctions POKESTAR_SELECTSCREEN_PROC_FUNCTIONS = {
    PokestarSelectScreen_Init,
    PokestarSelectScreen_Main,
    PokestarSelectScreen_Exit,
};

static const PokestarSelectScreenWindowSetup sPokestarSelectScreenWindows[WINDOW_COUNT] = {
    { 2, 13, 5, 0, 25, 5 },  { 2, 13, 5, 5, 25, 5 },  { 2, 13, 5, 10, 25, 5 },
    { 2, 13, 5, 15, 25, 5 }, { 4, 14, 3, 13, 26, 3 }, { 4, 14, 3, 16, 26, 5 },
    { 4, 14, 2, 22, 28, 2 }, { 0, 15, 2, 1, 28, 4 },  { 0, 15, 2, 2, 28, 16 },
};

static const PokestarSelectScreenMenu sPokestarSelectScreenMenus[3] = {
    { sPokestarSelectScreenWatchMessages, 3, 12, { 0, 0, APP_TASKMENU_ITEM_RETURN, 0 } },
    { sPokestarSelectScreenRemoveMessages, 3, 14, { 0, 0, APP_TASKMENU_ITEM_RETURN, 0 } },
    { sPokestarSelectScreenYesNoMessages, 2, 8, { 0, 0, 0, 0 } },
};

// The lines that the upper screen shows under each movie's title for a boy and a girl, as in pkwd_count.c
static const s16 sPokestarSelectScreenTaglines[POKESTAR_MOVIE_TABLE_COUNT][2] = {
    { PokewoodLines_Text_KidVsBrycenMan, PokewoodLines_Text_GirlVsBrycenMan },
    { PokewoodLines_Text_KidFacesReturnBrycen, PokewoodLines_Text_GirlFacesReturnBrycen },
    { PokewoodLines_Text_KidEndBrycenMan, PokewoodLines_Text_GirlEndBrycenMan },
    { PokewoodLines_Text_EnterNinja, PokewoodLines_Text_EnterNinja_2 },
    { PokewoodLines_Text_NinjasTrap, PokewoodLines_Text_NinjasTrap_2 },
    { PokewoodLines_Text_LittleSisterVsNinja, PokewoodLines_Text_LittleSisterVsNinja_2 },
    { PokewoodLines_Text_NinjaFinalCase, PokewoodLines_Text_NinjaFinalCase_2 },
    { PokewoodLines_Text_TerrorFromSky, PokewoodLines_Text_TerrorFromSky_2 },
    { PokewoodLines_Text_UfoMysteriousWoman, PokewoodLines_Text_UfoMysteriousWoman_2 },
    { PokewoodLines_Text_DecoyPlan, PokewoodLines_Text_DecoyPlan_2 },
    { PokewoodLines_Text_HumanitysUltimateStruggle, PokewoodLines_Text_HumanitysUltimateStruggle_2 },
    { PokewoodLines_Text_TitanicTyranitar, PokewoodLines_Text_TitanicTyranitar_2 },
    { PokewoodLines_Text_MechanicalMenace, PokewoodLines_Text_MechanicalMenace_2 },
    { PokewoodLines_Text_MysteriousBeach, PokewoodLines_Text_MysteriousBeach_2 },
    { PokewoodLines_Text_ReturnMechaTyranitar, PokewoodLines_Text_ReturnMechaTyranitar_2 },
    { PokewoodLines_Text_GlassesDestiny, PokewoodLines_Text_GlassesDestiny_2 },
    { PokewoodLines_Text_PokemonPlanet, PokewoodLines_Text_PokemonPlanet_2 },
    { PokewoodLines_Text_EscapeFromPokemonPlanet, PokewoodLines_Text_EscapeFromPokemonPlanet_2 },
    { PokewoodLines_Text_PenelopesStory, PokewoodLines_Text_MiguelsStory },
    { PokewoodLines_Text_BarbarasStory, PokewoodLines_Text_CamilosStory },
    { PokewoodLines_Text_MariasStory, PokewoodLines_Text_AntoniosStory },
    { PokewoodLines_Text_BeyondDoor, PokewoodLines_Text_BeyondDoor_2 },
    { PokewoodLines_Text_DoorsSecrets, PokewoodLines_Text_DoorsSecrets_2 },
    { PokewoodLines_Text_OpenDoor, PokewoodLines_Text_OpenDoor_2 },
    { PokewoodLines_Text_QuarrelEndsTroubleBegins, PokewoodLines_Text_QuarrelEndsTroubleBegins_2 },
    { PokewoodLines_Text_MysteriousCaller, PokewoodLines_Text_MysteriousCaller_2 },
    { PokewoodLines_Text_TrialsGiantWoman, PokewoodLines_Text_TrialsGiantWoman_2 },
    { PokewoodLines_Text_FarewellDearGiant, PokewoodLines_Text_FarewellDearGiant_2 },
    { PokewoodLines_Text_HorrificMotel, PokewoodLines_Text_HorrificMotel_2 },
    { PokewoodLines_Text_WanderersPark, PokewoodLines_Text_WanderersPark_2 },
    { PokewoodLines_Text_CryFromBeyond, PokewoodLines_Text_CryFromBeyond_2 },
    { PokewoodLines_Text_Initiate, PokewoodLines_Text_Initiate_2 },
    { PokewoodLines_Text_Connect, PokewoodLines_Text_Connect_2 },
    { PokewoodLines_Text_RuntimeException, PokewoodLines_Text_RuntimeException_2 },
    { PokewoodLines_Text_Shutdown, PokewoodLines_Text_Shutdown_2 },
    { PokewoodLines_Text_File1VillageGhosts, PokewoodLines_Text_File1VillageGhosts_2 },
    { PokewoodLines_Text_File2CuriousPossession, PokewoodLines_Text_File2CuriousPossession_2 },
    { PokewoodLines_Text_File3PhantomTreasure, PokewoodLines_Text_File3PhantomTreasure_2 },
    { PokewoodLines_Text_File4MajinMayhem, PokewoodLines_Text_File4MajinMayhem_2 },
    { PokewoodLines_Text_FinalShowdown, PokewoodLines_Text_FinalShowdown_2 },
    { PokewoodLines_Text_MidlifeManJusticeVs, PokewoodLines_Text_MidlifeManJusticeVs_2 },
};

static BOOL PokestarSelectScreen_Init(GameProc *proc, u32 *state, void *param, void *data) {
    PokestarSelectScreenWork *work;

    GFL_OvlLoad(OVERLAY_APP_UI);
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_POKESTAR_SELECTSCREEN, 0x60000);
    work = GFL_ProcInitSubsystem(proc, sizeof(PokestarSelectScreenWork), HEAPID_POKESTAR_SELECTSCREEN);
    MI_CpuFill8(work, 0, sizeof(PokestarSelectScreenWork));
    work->heapId = HEAPID_POKESTAR_SELECTSCREEN;
    work->param = param;
    work->graphic = PokestarSelectScreenGraphic_Create(0, work->heapId);
    PokestarSelectScreen_InitText(work);
    PokestarSelectScreenBG_Load(&work->bg, work->heapId);
    work->touchBar = PokestarSelectScreen_CreateTouchBar(
        work, PokestarSelectScreenGraphic_GetCellActorUnit(work->graphic), work->heapId);
    TouchBar_SetBgPriority(work->touchBar, 1);
    work->menuResource = AppTaskMenuResource_Create(0, 11, work->font, work->printQueue, work->heapId);
    PokestarSelectScreen_LoadNewMarkResource(work);
    PokestarSelectScreen_LoadMarkResource(work);
    PokestarSelectScreen_LoadMovies(work, param);
    PokestarSelectScreen_CreateWindows(work);
    PokestarSelectScreen_CreateNewMarks(work);
    PokestarSelectScreen_ShowNewMarks(work, work->page);
    PokestarSelectScreen_CreateMarks(work);
    PokestarSelectScreen_ShowPageIcons(work, TRUE);
    PokestarSelectScreen_PrintScreens(work);
    PokestarSelectScreen_CreateBlinks(work);
    work->cursor = 0;
    if (GCTX_HIDIsUsingTouch() == TRUE) {
        work->cursor = CURSOR_NONE;
        work->touched = TRUE;
        PokestarSelectScreen_SetMarkVisible(work, 0, FALSE);
    } else {
        PokestarSelectScreen_PrintMovie(work, PokestarSelectScreen_GetScreen(work, work->cursor));
        work->touched = FALSE;
    }
    work->state = STATE_FADE_IN;
    work->vblankTask = GFL_VBlankTCBAdd(PokestarSelectScreen_VBlank, work, 1);
    GFL_BGSystemMoveBG(6, BG_MOVE_SET_Y, 16);
    GFL_NetSetIconScreen(FALSE, HEAPID_POKESTAR_SELECTSCREEN);
    return TRUE;
}

// The screen of the theater at a row of the page
static int PokestarSelectScreen_GetScreen(PokestarSelectScreenWork *work, s32 cursor) {
    return cursor + work->page * PAGE_SIZE;
}

// Creates the blinking frames of the page's rows, in the colors of their movies
static void PokestarSelectScreen_CreateBlinks(PokestarSelectScreenWork *work) {
    s32 i;
    u32 color;

    for (i = 0; i < PAGE_SIZE; i++) {
        PokestarSelectScreenMovie *movie = work->sorted[i + work->page * PAGE_SIZE];

        if (movie->loaded) {
            color = sPokestarSelectScreenFrameColors[movie->movie];
        } else {
            color = FRAME_COLOR_EMPTY;
        }
        work->blinks[i] = BlinkPaletteAnim_Create(i * 16, 16, 3, HEAPID_POKESTAR_SELECTSCREEN);
        BlinkPaletteAnim_SetPaletteBufferArc(work->blinks[i], ARCID_PKWD_COUNT, 6, color * 16, (color + 5) * 16);
        BlinkPaletteAnim_SetAnimCount(work->blinks[i], 0x4000);
        BlinkPaletteAnim_Main(work->blinks[i]);
    }
}

static void PokestarSelectScreen_FreeBlinks(PokestarSelectScreenWork *work) {
    s32 i;

    for (i = 0; i < PAGE_SIZE; i++) {
        BlinkPaletteAnim_Free(work->blinks[i]);
    }
}

static BOOL PokestarSelectScreen_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    PokestarSelectScreenWork *work = data;
    HeapID heapId;

    GFL_TCBRemove(work->vblankTask);
    PokestarSelectScreen_FreeWindows(work);
    PokestarSelectScreen_FreeBlinks(work);
    PokestarSelectScreen_FreeNewMarks(work);
    PokestarSelectScreen_FreeNewMarkResource(work);
    PokestarSelectScreen_FreeMarks(work);
    PokestarSelectScreen_FreeMarkResource(work);
    AppTaskMenuResource_Free(work->menuResource);
    PokestarSelectScreen_FreeTouchBar(work);
    GFL_StringBufFree(work->stringBuffer);
    PokestarSelectScreen_FreeText(work);
    PokestarSelectScreenGraphic_Free(work->graphic);
    heapId = work->heapId;
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(heapId);
    GFL_OvlUnload(OVERLAY_APP_UI);
    return TRUE;
}

static BOOL PokestarSelectScreen_Main(GameProc *proc, u32 *state, void *param, void *data) {
    PokestarSelectScreenWork *work = data;

    if (PokestarSelectScreen_RunState(work)) {
        return TRUE;
    }
    PokestarSelectScreen_UpdateTouchBar(work->touchBar);
    if (work->menu != NULL) {
        PokestarSelectScreen_UpdateMenu(work->menu);
    }
    if (work->tcbManager != NULL) {
        GFL_TCBExManagerUpdate(work->tcbManager);
    }
    PrintQueue_Main(work->printQueue);
    PokestarSelectScreen_FlushWindows(work);
    if (work->cursor >= 0) {
        BlinkPaletteAnim_Main(work->blinks[work->cursor]);
    }
    PokestarSelectScreenGraphic_Update(work->graphic);
    return FALSE;
}

static void PokestarSelectScreen_VBlank(TCB *tcb, void *data) {
    PokestarSelectScreenWork *work = data;

    if (work->posterDirty) {
        s32 screen = PokestarSelectScreen_GetScreen(work, work->cursor);

        if (screen < 0) {
            PokestarSelectScreenBG_LoadPoster(&work->bg, MOVIE_NONE, CURSOR_NONE);
        } else {
            PokestarSelectScreenBG_LoadPoster(&work->bg, work->sorted[screen]->movie, work->cursor);
        }
        work->posterDirty = FALSE;
    }
}

static void PokestarSelectScreenBG_Load(PokestarSelectScreenBG *bg, HeapID heapId) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_PKWD_COUNT, heapId);

    GFL_G2DIOLoadArcNCLRDefault(arc, 6, 0, 0, 11 * 0x20, heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 7, 4, 0, 15 * 0x20, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 16, 5, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 31, 5, 0, 0, FALSE, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 15, 3, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 29, 3, 0, 0, FALSE, heapId);
    GFL_ArcToolFree(arc);
}

// Loads the poster of a movie to the upper screen while it is blacked out, or the empty one
static void PokestarSelectScreenBG_LoadPoster(PokestarSelectScreenBG *bg, s32 movie, s32 cursor) {
    ArcTool *arc;

    G2x_SetBlendBrightness_(REG_DB_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG2, 16);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_PKWD_COUNT, HEAPID_POKESTAR_SELECTSCREEN);
    if (cursor == CURSOR_NONE || movie == MOVIE_NONE) {
        GFL_G2DIOLoadArcNCLRDefault(arc, POSTER_PALETTE_FILE_NONE, 4, 0, 0x20, HEAPID_POKESTAR_SELECTSCREEN);
        loadBGScreenToVramByFileNoReserveNegAlign(arc, POSTER_SCREEN_FILE_NONE, 6, 0, 0, FALSE,
                                                  HEAPID_POKESTAR_SELECTSCREEN);
        GFL_BGSystemLoadArcNCGRStatic(arc, POSTER_CHARS_FILE_NONE, 6, 0, 0, FALSE, HEAPID_POKESTAR_SELECTSCREEN);
    } else {
        u32 graphics;

        GFL_BGSystemFillScript(6, 1);
        GFL_BGSystemLoadScript(6);
        graphics = sPokestarSelectScreenPosterGraphics[movie];
        GFL_G2DIOLoadArcNCLRDefault(arc, sPokestarSelectScreenPosterPalettes[graphics].fileId, 4, 0, 0x20,
                                    HEAPID_POKESTAR_SELECTSCREEN);
        GFL_BGSystemLoadArcNCGRStatic(arc, sPokestarSelectScreenPosterChars[graphics].fileId, 6, 0, 0, FALSE,
                                      HEAPID_POKESTAR_SELECTSCREEN);
        loadBGScreenToVramByFileNoReserveNegAlign(arc, sPokestarSelectScreenPosterScreens[graphics].fileId, 6, 0, 0,
                                                  FALSE, HEAPID_POKESTAR_SELECTSCREEN);
    }
    GFL_ArcToolFree(arc);
    G2S_BlendNone();
}

// Creates the bar at the bottom with its page arrows and its return button
static TouchBar *PokestarSelectScreen_CreateTouchBar(PokestarSelectScreenWork *work, CellActorUnit *unit,
                                                     HeapID heapId) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_TOWNMAP_GRA, heapId);

    work->touchBarResource.chars = CellActorSystem_LoadChars(arc, 8, FALSE, 0, heapId);
    work->touchBarResource.palette = CellActorSystem_LoadPlttRange(arc, 0, 0, 14 * 0x20, 2, 2, heapId);
    work->touchBarResource.cellAnims = CellActorSystem_LoadCellAnims(arc, 12, 19, heapId);
    GFL_ArcToolFree(arc);
    {
        TouchBarItem items[3] = {
            { TOUCHBAR_ICON_LEFT, { 168, 168 } },
            { TOUCHBAR_ICON_RIGHT, { 200, 168 } },
            { TOUCHBAR_ICON_RETURN, { 232, 168 } },
        };
        TouchBarSetup setup;

        MI_CpuFill8(&setup, 0, sizeof(TouchBarSetup));
        setup.items = items;
        setup.count = NELEMS(items);
        setup.unit = unit;
        setup.bg = 1;
        setup.bgPalette = 13;
        setup.objPalette = 0;
        setup.vramType = 2;
        return TouchBar_Create(&setup, heapId);
    }
}

static void PokestarSelectScreen_FreeTouchBar(PokestarSelectScreenWork *work) {
    TouchBar_Free(work->touchBar);
    CellActorSystem_FreePltt(work->touchBarResource.palette);
    CellActorSystem_FreeChars(work->touchBarResource.chars);
    CellActorSystem_FreeCellAnims(work->touchBarResource.cellAnims);
}

static void PokestarSelectScreen_UpdateTouchBar(TouchBar *touchBar) {
    TouchBar_Main(touchBar);
}

// Creates a menu at the bottom right
static AppTaskMenu *PokestarSelectScreen_CreateMenu(AppTaskMenuResource *res, MessageData *messageData, HeapID heapId,
                                                    u32 kind) {
    AppTaskMenuInit init;
    AppTaskMenuItem items[MENU_ITEM_MAX];
    const PokestarSelectScreenMenu *setup = &sPokestarSelectScreenMenus[kind];
    AppTaskMenu *menu;
    s32 i;

    for (i = 0; i < setup->count; i++) {
        items[i].str = GFL_MessageDataLoadStringBufferNew(messageData, setup->messages[i]);
        items[i].color = PRINT_COLOR(14, 15, 3);
        items[i].type = setup->types[i];
    }
    init.heapId = heapId;
    init.itemCount = setup->count;
    init.items = items;
    init.positionType = APP_TASKMENU_POSITION_BOTTOM_RIGHT;
    init.x = 32;
    init.y = 23;
    init.width = setup->width;
    init.height = 3;
    menu = AppTaskMenu_Create(&init, res);
    for (i = 0; i < setup->count; i++) {
        GFL_StringBufFree(items[i].str);
    }
    return menu;
}

static void PokestarSelectScreen_FreeMenu(AppTaskMenu *menu) {
    AppTaskMenu_Free(menu);
}

static void PokestarSelectScreen_UpdateMenu(AppTaskMenu *menu) {
    AppTaskMenu_Update(menu);
}

static void PokestarSelectScreen_LoadNewMarkResource(PokestarSelectScreenWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_PKWD, HEAPID_POKESTAR_SELECTSCREEN);

    work->newResource.chars = CellActorSystem_LoadChars(arc, 21, FALSE, 0, HEAPID_POKESTAR_SELECTSCREEN);
    work->newResource.palette = CellActorSystem_LoadPlttRange(arc, 2, 0, 5 * 0x20, 0, 1, HEAPID_POKESTAR_SELECTSCREEN);
    work->newResource.cellAnims = CellActorSystem_LoadCellAnims(arc, 27, 39, HEAPID_POKESTAR_SELECTSCREEN);
    GFL_ArcToolFree(arc);
}

static void PokestarSelectScreen_FreeNewMarkResource(PokestarSelectScreenWork *work) {
    CellActorSystem_FreePltt(work->newResource.palette);
    CellActorSystem_FreeChars(work->newResource.chars);
    CellActorSystem_FreeCellAnims(work->newResource.cellAnims);
}

static void PokestarSelectScreen_CreateNewMarks(PokestarSelectScreenWork *work) {
    CellActorSetup setup;
    s32 i;

    MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
    for (i = 0; i < PAGE_SIZE; i++) {
        setup.x = sPokestarSelectScreenNewMarkPosition[i].x;
        setup.y = sPokestarSelectScreenNewMarkPosition[i].y;
        setup.sequence = 1;
        setup.bgPriority = 2;
        work->newMarks[i] = CellActor_Create(PokestarSelectScreenGraphic_GetCellActorUnit(work->graphic),
                                             work->newResource.chars, work->newResource.palette,
                                             work->newResource.cellAnims, &setup, 0, HEAPID_POKESTAR_SELECTSCREEN);
        CellActor_SetAutoAnim(work->newMarks[i], TRUE);
    }
}

// Shows the marks of the page's movies that have not been watched
static void PokestarSelectScreen_ShowNewMarks(PokestarSelectScreenWork *work, u32 page) {
    s32 i;

    for (i = 0; i < PAGE_SIZE; i++) {
        s32 screen = i + page * PAGE_SIZE;

        if (!PokestarSave_IsSlotWatched(work->param->save, screen)) {
            CellActor_SetVisible(work->newMarks[i], work->sorted[screen]->loaded);
        } else {
            CellActor_SetVisible(work->newMarks[i], FALSE);
        }
    }
}

static void PokestarSelectScreen_FreeNewMarks(PokestarSelectScreenWork *work) {
    s32 i;

    for (i = 0; i < PAGE_SIZE; i++) {
        CellActor_Delete(work->newMarks[i]);
    }
}

static void PokestarSelectScreen_LoadMarkResource(PokestarSelectScreenWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_PKWD, HEAPID_POKESTAR_SELECTSCREEN);

    work->markResource.chars = CellActorSystem_LoadChars(arc, 21, FALSE, 1, HEAPID_POKESTAR_SELECTSCREEN);
    work->markResource.palette = CellActorSystem_LoadPlttRange(arc, 2, 1, 0, 0, 3, HEAPID_POKESTAR_SELECTSCREEN);
    work->markResource.cellAnims = CellActorSystem_LoadCellAnims(arc, 27, 39, HEAPID_POKESTAR_SELECTSCREEN);
    GFL_ArcToolFree(arc);
}

static void PokestarSelectScreen_FreeMarkResource(PokestarSelectScreenWork *work) {
    CellActorSystem_FreePltt(work->markResource.palette);
    CellActorSystem_FreeChars(work->markResource.chars);
    CellActorSystem_FreeCellAnims(work->markResource.cellAnims);
}

static void PokestarSelectScreen_CreateMarks(PokestarSelectScreenWork *work) {
    CellActorSetup setup;
    s32 i;

    MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
    for (i = 0; i < MARK_COUNT; i++) {
        setup.x = sPokestarSelectScreenMarkPosition[i].x;
        setup.y = sPokestarSelectScreenMarkPosition[i].y;
        setup.sequence = 10;
        setup.bgPriority = 1;
        work->marks[i] = CellActor_Create(PokestarSelectScreenGraphic_GetCellActorUnit(work->graphic),
                                          work->markResource.chars, work->markResource.palette,
                                          work->markResource.cellAnims, &setup, 1, HEAPID_POKESTAR_SELECTSCREEN);
        CellActor_SetAutoAnim(work->marks[i], TRUE);
    }
}

static void PokestarSelectScreen_FreeMarks(PokestarSelectScreenWork *work) {
    s32 i;

    for (i = 0; i < MARK_COUNT; i++) {
        CellActor_Delete(work->marks[i]);
    }
}

static void PokestarSelectScreen_SetMarkVisible(PokestarSelectScreenWork *work, u32 mark, BOOL visible) {
    CellActor_SetVisible(work->marks[mark], visible);
}

static void PokestarSelectScreen_SetMarkSequence(PokestarSelectScreenWork *work, u32 mark, s32 sequence) {
    CellActor_SetSequence(work->marks[mark], sequence);
    CellActor_SetAutoAnim(work->marks[mark], TRUE);
}

// Sends the windows whose text is printed to VRAM
static BOOL PokestarSelectScreen_FlushWindows(PokestarSelectScreenWork *work) {
    s32 i;

    for (i = 0; i < WINDOW_COUNT; i++) {
        PrintWindow_Flush(&work->windows[i], work->printQueue);
    }
    return TRUE;
}

static void PokestarSelectScreen_CreateWindows(PokestarSelectScreenWork *work) {
    s32 i;

    for (i = 0; i < WINDOW_STATIC_COUNT; i++) {
        const PokestarSelectScreenWindowSetup *setup = &sPokestarSelectScreenWindows[i];

        work->windows[i].window =
            BmpWindow_CreateDynamic(setup->bg, setup->x, setup->y, setup->width, setup->height, setup->palette, TRUE);
    }
    LoadSystemMessageBoxPalette(0, 14, 0, HEAPID_POKESTAR_SELECTSCREEN);
    LoadSystemMessageBox(0, 0x20, 14, 0, HEAPID_POKESTAR_SELECTSCREEN);
}

static void PokestarSelectScreen_FreeWindows(PokestarSelectScreenWork *work) {
    s32 i;

    for (i = 0; i < WINDOW_STATIC_COUNT; i++) {
        BmpWindow_Free(work->windows[i].window);
    }
}

// Puts a window on its BG, to be sent to VRAM once its text is printed
static void PokestarSelectScreen_ShowWindow(PokestarSelectScreenWork *work, u32 window) {
    BmpWindow_FlushMap(work->windows[window].window);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(work->windows[window].window));
    work->windows[window].flushPending = TRUE;
}

// Reads the movie of each screen from the save, and sorts the screens with a movie first
static void PokestarSelectScreen_LoadMovies(PokestarSelectScreenWork *work, PokestarSelectScreenParam *param) {
    int i;
    s32 j;
    s32 loadedCount = 0;
    s32 emptyIdx = SCREEN_COUNT - 1;

    BattleRecord_LoadToolOverlay();
    allocatePokestarBlk(HEAPID_POKESTAR_SELECTSCREEN);
    for (i = 0; i < SCREEN_COUNT; i++) {
        work->movies[i].screen = i;
        work->movies[i].loaded = Pokestar_LoadDownloadedMovie(param->saveControl, HEAPID_POKESTAR_SELECTSCREEN, i);
        if (work->movies[i].loaded == 1) {
            PartyPkm *pkm = GFL_HeapAllocate(HEAPID_POKESTAR_SELECTSCREEN, PokemonParty_GetPkmRawSize(), FALSE,
                                             "pkwd_selectscreen.c", 1570);

            work->movies[i].movie = Pokestar_GetLoadedMovieField(POKESTAR_BLOCK_FIELD_MOVIE, 0);
            work->movies[i].gross = Pokestar_GetLoadedMovieField(POKESTAR_BLOCK_FIELD_SCORE, 0);
            work->movies[i].rank = Pokestar_GetLoadedMovieField(POKESTAR_BLOCK_FIELD_ENDING, 0);
            work->movies[i].date = Pokestar_GetLoadedMovieField(POKESTAR_BLOCK_FIELD_DATE, 0);
            work->movies[i].time = Pokestar_GetLoadedMovieField(POKESTAR_BLOCK_FIELD_TIME, 0);
            work->movies[i].watched = PokestarSave_IsSlotWatched(param->save, i);
            for (j = 0; j < CAST_COUNT; j++) {
                Pokestar_GetLoadedMovieField(POKESTAR_BLOCK_FIELD_PKM_0 + j, pkm);
                work->movies[i].cast[j] = PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
            }
            Pokestar_GetLoadedMovieField(POKESTAR_BLOCK_FIELD_PKM_0, pkm);
            setPartyPokemonSpeciesNameToStringBuffer(work->movies[i].wordSet, 0, pkm);
            GFL_HeapFree(pkm);
        } else {
            work->movies[i].movie = MOVIE_NONE;
        }
    }
    for (i = 0; i < SCREEN_COUNT; i++) {
        if (work->movies[i].loaded == 1) {
            work->sorted[loadedCount] = &work->movies[i];
            loadedCount++;
        } else {
            work->sorted[emptyIdx] = &work->movies[i];
            emptyIdx--;
        }
    }
    freeAndClearPokestarBlk();
    BattleRecord_UnloadToolOverlay();
}

// The row with a movie that was touched this frame, which takes the cursor, or CURSOR_NONE
static s32 PokestarSelectScreen_ReadTouch(PokestarSelectScreenWork *work) {
    s32 row = GFL_HIDGetTouchPressedRect(sPokestarSelectScreenTouchRects);

    if (row != TOUCH_RECT_NONE) {
        if (work->sorted[PokestarSelectScreen_GetScreen(work, row)]->loaded) {
            work->touched = TRUE;
            work->cursor = row;
            work->posterDirty = TRUE;
            PokestarSelectScreen_PrintMovie(work, PokestarSelectScreen_GetScreen(work, work->cursor));
            return row;
        }
    }
    return CURSOR_NONE;
}

// Moves the cursor with the keys. Returns the row that A picks, or CURSOR_NONE
static s32 PokestarSelectScreen_ReadKeys(PokestarSelectScreenWork *work) {
    if (work->touched == TRUE && GCTX_HIDGetPressedKeys()) {
        work->touched = FALSE;
        work->cursor = 0;
    } else if (GCTX_HIDGetPressedKeys() & PAD_KEY_UP) {
        if (work->cursor != 0 && work->sorted[PokestarSelectScreen_GetScreen(work, work->cursor) - 1]->loaded) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            work->cursor--;
        }
    } else if (GCTX_HIDGetPressedKeys() & PAD_KEY_DOWN) {
        if (work->cursor < PAGE_SIZE - 1 &&
            work->sorted[PokestarSelectScreen_GetScreen(work, work->cursor) + 1]->loaded) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            work->cursor++;
        }
    } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
        return work->cursor;
    }
    return CURSOR_NONE;
}

static void PokestarSelectScreen_InitText(PokestarSelectScreenWork *work) {
    s32 i;

    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, work->heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 15 * 0x20, 0x20, HEAPID_POKESTAR_SELECTSCREEN);
    work->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_POKEWOOD_LINES, work->heapId);
    work->stringBuffer = GFL_StringBufCreate(104, HEAPID_POKESTAR_SELECTSCREEN);
    for (i = 0; i < SCREEN_COUNT; i++) {
        work->movies[i].wordSet = GFL_WordSetSystemCreateDefault(HEAPID_POKESTAR_SELECTSCREEN);
    }
    work->wordSet = GFL_WordSetSystemCreateDefault(HEAPID_POKESTAR_SELECTSCREEN);
    work->printQueue = PrintQueue_CreateDefault(work->heapId);
    work->tcbManager = GFL_TCBExManagerCreate(work->heapId, work->heapId, 32, 32);
}

static void PokestarSelectScreen_FreeText(PokestarSelectScreenWork *work) {
    s32 i;

    GFL_TCBExManagerFree(work->tcbManager);
    GFL_MessageDataFree(work->messageData);
    PrintQueue_Free(work->printQueue);
    GFL_FontFree(work->font);
    for (i = 0; i < SCREEN_COUNT; i++) {
        GFL_WordSetSystemFree(work->sorted[i]->wordSet);
    }
    GFL_WordSetSystemFree(work->wordSet);
}

// Prints the page's rows: the screen's name and the title of its movie
static void PokestarSelectScreen_PrintScreens(PokestarSelectScreenWork *work) {
    StringBuf *stringBuffer = GFL_StringBufCreate(104, HEAPID_POKESTAR_SELECTSCREEN | HEAPID_TAIL_BIT);
    s32 i;

    for (i = 0; i < PAGE_SIZE; i++) {
        s32 screen = i + work->page * PAGE_SIZE;

        GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[WINDOW_SCREEN + i].window), 0);
        if (work->sorted[screen]->loaded) {
            GFL_MessageDataLoadStringBuffer(work->messageData, PokewoodLines_Text_Screen1 + screen, stringBuffer);
            PrintWindow_Print(&work->windows[WINDOW_SCREEN + i], work->printQueue, 0, 4, stringBuffer, work->font,
                              PRINT_COLOR(1, 2, 0));
            GFL_MessageDataLoadStringBuffer(work->messageData,
                                            PokewoodLines_Text_BrycenMan + work->sorted[screen]->movie, stringBuffer);
            PrintWindow_Print(&work->windows[WINDOW_SCREEN + i], work->printQueue, 0, 20, stringBuffer, work->font,
                              PRINT_COLOR(1, 2, 0));
        }
        PokestarSelectScreen_ShowWindow(work, WINDOW_SCREEN + i);
    }
    GFL_StringBufFree(stringBuffer);
}

static void PokestarSelectScreen_PrintCentered(PrintWindow *window, PrintQueue *queue, StringBuf *stringBuffer, s32 y,
                                               Font *font, u16 color) {
    s32 textWidth = GFL_FontGetBlockWidth(stringBuffer, font, 0);
    s32 width = BmpWindow_GetSizeX(window->window) * 8;

    PrintWindow_Print(window, queue, width / 2 - textWidth / 2, y, stringBuffer, font, color);
}

// Prints the upper screen's text for the movie of a screen: its title, tagline and release date
static void PokestarSelectScreen_PrintMovie(PokestarSelectScreenWork *work, s32 screen) {
    StringBuf *stringBuffer = GFL_StringBufCreate(104, HEAPID_POKESTAR_SELECTSCREEN | HEAPID_TAIL_BIT);
    StringBuf *formatted = GFL_StringBufCreate(104, HEAPID_POKESTAR_SELECTSCREEN | HEAPID_TAIL_BIT);
    u32 gender = getTrainerGender(work->param->playerInfo);
    BOOL empty = FALSE;

    if (screen == CURSOR_NONE || work->cursor == CURSOR_NONE) {
        empty = TRUE;
    } else if (!work->sorted[screen]->loaded) {
        empty = TRUE;
    }
    if (empty) {
        GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[WINDOW_TITLE].window), 0);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[WINDOW_TAGLINE].window), 0);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[WINDOW_RELEASE].window), 0);
        PokestarSelectScreen_SetMarkVisible(work, 0, FALSE);
        work->posterDirty = TRUE;
    } else {
        GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[WINDOW_TITLE].window), 0);
        GFL_MessageDataLoadStringBuffer(work->messageData, PokewoodLines_Text_BrycenMan + work->sorted[screen]->movie,
                                        stringBuffer);
        PokestarSelectScreen_PrintCentered(&work->windows[WINDOW_TITLE], work->printQueue, stringBuffer, 8, work->font,
                                           PRINT_COLOR(13, 12, 0));
        GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[WINDOW_TAGLINE].window), 0);
        GFL_MessageDataLoadStringBuffer(
            work->messageData, sPokestarSelectScreenTaglines[work->sorted[screen]->movie][gender], stringBuffer);
        GFL_WordSetFormatStringBuffer(work->sorted[screen]->wordSet, formatted, stringBuffer);
        PokestarSelectScreen_PrintCentered(&work->windows[WINDOW_TAGLINE], work->printQueue, formatted, 6, work->font,
                                           PRINT_COLOR(13, 12, 0));
        GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[WINDOW_RELEASE].window), 0);
        GFL_MessageDataLoadStringBuffer(work->messageData, sPokestarSelectScreenReleaseMessages[2], stringBuffer);
        PrintWindow_Print(&work->windows[WINDOW_RELEASE], work->printQueue, 0, 0, stringBuffer, work->font,
                          PRINT_COLOR(15, 14, 0));
        GFL_MessageDataLoadStringBuffer(work->messageData, sPokestarSelectScreenReleaseMessages[0], stringBuffer);
        WordSetNumber(work->wordSet, 0, 2000 + (u8)(work->sorted[screen]->date >> 24), 4, 0, TRUE);
        WordSetNumber(work->wordSet, 1, (u8)(work->sorted[screen]->date >> 16), 2, 2, TRUE);
        WordSetNumber(work->wordSet, 2, (u8)(work->sorted[screen]->date >> 8), 2, 2, TRUE);
        GFL_WordSetFormatStringBuffer(work->wordSet, formatted, stringBuffer);
        PrintWindow_Print(&work->windows[WINDOW_RELEASE], work->printQueue, 96, 0, formatted, work->font,
                          PRINT_COLOR(15, 14, 0));
        GFL_MessageDataLoadStringBuffer(work->messageData, sPokestarSelectScreenReleaseMessages[1], stringBuffer);
        WordSetNumber(work->wordSet, 0, (u8)(work->sorted[screen]->time >> 16), 2, 2, TRUE);
        WordSetNumber(work->wordSet, 1, (u8)(work->sorted[screen]->time >> 8), 2, 2, TRUE);
        GFL_WordSetFormatStringBuffer(work->wordSet, formatted, stringBuffer);
        PrintWindow_Print(&work->windows[WINDOW_RELEASE], work->printQueue, 184, 0, formatted, work->font,
                          PRINT_COLOR(15, 14, 0));
        PokestarSelectScreen_SetMarkSequence(work, 0, sPokestarSelectScreenRankSequences[work->sorted[screen]->rank]);
        if (work->sorted[screen]->watched == TRUE) {
            PokestarSelectScreen_SetMarkVisible(work, 0, TRUE);
        } else {
            PokestarSelectScreen_SetMarkVisible(work, 0, FALSE);
        }
        work->posterDirty = TRUE;
    }
    GFL_StringBufFree(formatted);
    GFL_StringBufFree(stringBuffer);
    PokestarSelectScreen_ShowWindow(work, WINDOW_TITLE);
    PokestarSelectScreen_ShowWindow(work, WINDOW_TAGLINE);
    PokestarSelectScreen_ShowWindow(work, WINDOW_RELEASE);
}

// Blinks the frame of the cursor's row, and stills the others
static void PokestarSelectScreen_SetBlink(PokestarSelectScreenWork *work, s32 cursor) {
    s32 i;

    for (i = 0; i < PAGE_SIZE; i++) {
        if (i == cursor) {
            BlinkPaletteAnim_InitAnim(work->blinks[cursor]);
        } else {
            BlinkPaletteAnim_SetAnimCount(work->blinks[i], 0x4000);
            BlinkPaletteAnim_Main(work->blinks[i]);
        }
    }
}

// Shows the movie under the cursor when the cursor has moved
static void PokestarSelectScreen_UpdateCursor(PokestarSelectScreenWork *work) {
    if (work->lastCursor != work->cursor && work->cursor >= 0) {
        work->posterDirty = TRUE;
        PokestarSelectScreen_PrintMovie(work, PokestarSelectScreen_GetScreen(work, work->cursor));
        PokestarSelectScreen_SetBlink(work, work->cursor);
    }
    work->lastCursor = work->cursor;
}

// Opens the message window and starts printing a message in it
static void PokestarSelectScreen_PrintMessage(PokestarSelectScreenWork *work, u32 messageId) {
    const PokestarSelectScreenWindowSetup *setup = &sPokestarSelectScreenWindows[WINDOW_MESSAGE];
    BmpWindow *window =
        BmpWindow_CreateDynamic(setup->bg, setup->x, setup->y, setup->width, setup->height, setup->palette, TRUE);

    work->windows[WINDOW_MESSAGE].window = window;
    BmpWindow_DrawFrame(window, 2, 0x20, 14);
    GFL_BitmapFill(BmpWindow_GetBitmap(window), 0xff);
    GFL_MessageDataLoadStringBuffer(work->messageData, messageId, work->stringBuffer);
    work->stream = PrintStream_Create(window, 0, 0, work->stringBuffer, work->font, TextSpeed_GetCurrentWait(),
                                      work->tcbManager, 4, HEAPID_POKESTAR_SELECTSCREEN, 15);
    BmpWindow_TransferNow(window);
}

// Opens the details of a screen's movie: its cast, its box office gross and its summary
static void PokestarSelectScreen_PrintDetails(PokestarSelectScreenWork *work, int screen) {
    const PokestarSelectScreenWindowSetup *setup = &sPokestarSelectScreenWindows[WINDOW_DETAILS];
    BmpWindow *window =
        BmpWindow_CreateDynamic(setup->bg, setup->x, setup->y, setup->width, setup->height, setup->palette, TRUE);
    StringBuf *featuring;
    StringBuf *grosses;
    StringBuf *summary;
    StringBuf *summaryText;
    StringBuf *gross;
    s32 width;
    s32 i;

    work->windows[WINDOW_DETAILS].window = window;
    BmpWindow_DrawFrame(window, 2, 0x20, 14);
    GFL_BitmapFill(BmpWindow_GetBitmap(window), 0xff);
    featuring = GFL_MessageDataLoadStringBufferNew(work->messageData, PokewoodLines_Text_Featuring);
    PrintWindow_PrintNoColor(&work->windows[WINDOW_DETAILS], work->printQueue, 4, 0, featuring, work->font);
    grosses = GFL_MessageDataLoadStringBufferNew(work->messageData, PokewoodLines_Text_BoxOfficeGrosses);
    PrintWindow_PrintNoColor(&work->windows[WINDOW_DETAILS], work->printQueue, 4, 56, grosses, work->font);
    summary = GFL_MessageDataLoadStringBufferNew(work->messageData, PokewoodLines_Text_Summary);
    PrintWindow_PrintNoColor(&work->windows[WINDOW_DETAILS], work->printQueue, 4, 80, summary, work->font);
    summaryText = GFL_MessageDataLoadStringBufferNew(work->messageData, work->sorted[screen]->movie);
    PrintWindow_PrintNoColor(&work->windows[WINDOW_DETAILS], work->printQueue, 8, 96, summaryText, work->font);
    if (work->sorted[screen]->watched) {
        s32 amount = work->sorted[screen]->gross;
        s32 tenths;

        gross = GFL_MessageDataLoadStringBufferNew(work->messageData, PokewoodLines_Text_Billion);
        WordSetNumber(work->sorted[screen]->wordSet, 3, amount / 10, 3, 0, TRUE);
        if (amount >= 0) {
            tenths = amount % 10;
        } else {
            tenths = -amount % 10;
        }
        WordSetNumber(work->sorted[screen]->wordSet, 4, tenths, 1, 2, TRUE);
        WordSetNumber(work->sorted[screen]->wordSet, 2, amount, 4, 0, TRUE);
        GFL_WordSetFormatStringBuffer(work->sorted[screen]->wordSet, work->stringBuffer, gross);
    } else {
        gross = GFL_MessageDataLoadStringBufferNew(work->messageData, PokewoodLines_Text_Billion_2);
        GFL_StringBufCopy(work->stringBuffer, gross);
    }
    width = GFL_FontGetBlockWidth(work->stringBuffer, work->font, 0);
    PrintWindow_PrintNoColor(&work->windows[WINDOW_DETAILS], work->printQueue, 216 - width, 56, work->stringBuffer,
                             work->font);
    for (i = 0; i < CAST_COUNT; i++) {
        if (work->sorted[screen]->cast[i] != 0) {
            StringBuf *name =
                GFL_MessageDataLoadStringBufferNew(g_PMLSpeciesNamesResident, work->sorted[screen]->cast[i]);

            PrintWindow_PrintNoColor(&work->windows[WINDOW_DETAILS], work->printQueue,
                                     sPokestarSelectScreenCastPosition[i].x, sPokestarSelectScreenCastPosition[i].y,
                                     name, work->font);
            GFL_StringBufFree(name);
        }
    }
    GFL_StringBufFree(gross);
    GFL_StringBufFree(summaryText);
    GFL_StringBufFree(summary);
    GFL_StringBufFree(grosses);
    GFL_StringBufFree(featuring);
    BmpWindow_TransferNow(window);
}

// Runs the state. Returns TRUE once the screen is done
static BOOL PokestarSelectScreen_RunState(PokestarSelectScreenWork *work) {
    return sPokestarSelectScreenStates[work->state](work);
}

static BOOL PokestarSelectScreen_FadeIn(PokestarSelectScreenWork *work) {
    work->posterDirty = TRUE;
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_BLACK, 8, 1,
                HEAPID_POKESTAR_SELECTSCREEN);
    work->state = STATE_WAIT_FADE_IN;
    return FALSE;
}

static BOOL PokestarSelectScreen_WaitFadeIn(PokestarSelectScreenWork *work) {
    if (GFL_WipeIsFinished()) {
        work->state = STATE_START_INPUT;
    }
    return FALSE;
}

static BOOL PokestarSelectScreen_StartInput(PokestarSelectScreenWork *work) {
    work->state = STATE_INPUT;
    return FALSE;
}

// The cursor's row, or the last row above it that has a movie
static s32 PokestarSelectScreen_GetLastCursor(PokestarSelectScreenWork *work) {
    s32 cursor;

    for (cursor = work->cursor; cursor >= 0; cursor--) {
        if (work->sorted[PokestarSelectScreen_GetScreen(work, cursor)]->loaded == 1) {
            break;
        }
    }
    return cursor;
}

// Picks a movie, turns the page or backs out
static BOOL PokestarSelectScreen_Input(PokestarSelectScreenWork *work) {
    s32 picked = CURSOR_NONE;

    if (!PrintQueue_IsEmpty(work->printQueue)) {
        return FALSE;
    }
    if (!TouchBar_IsTouching(work->touchBar)) {
        picked = PokestarSelectScreen_ReadTouch(work);
        if (picked == CURSOR_NONE) {
            picked = PokestarSelectScreen_ReadKeys(work);
        }
    }
    PokestarSelectScreen_UpdateCursor(work);
    if (picked != CURSOR_NONE) {
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        BlinkPaletteAnim_StartBlink(work->blinks[work->cursor]);
        TouchBar_SetActive(work->touchBar, FALSE);
        work->state = STATE_WAIT_BLINK;
    } else if (TouchBar_GetDecided(work->touchBar) == TOUCHBAR_ICON_RETURN) {
        TouchBar_SetActive(work->touchBar, FALSE);
        work->state = STATE_FADE_OUT;
        *work->param->result = POKESTAR_SELECTSCREEN_CANCEL;
    } else if (TouchBar_GetDecided(work->touchBar) == TOUCHBAR_ICON_LEFT ||
               TouchBar_GetDecided(work->touchBar) == TOUCHBAR_ICON_RIGHT) {
        work->page ^= 1;
        work->cursor = PokestarSelectScreen_GetLastCursor(work);
        PokestarSelectScreen_PrintScreens(work);
        PokestarSelectScreen_PrintMovie(work, PokestarSelectScreen_GetScreen(work, work->cursor));
        PokestarSelectScreen_FreeBlinks(work);
        PokestarSelectScreen_CreateBlinks(work);
        PokestarSelectScreen_ShowNewMarks(work, work->page);
    }
    return FALSE;
}

// Once the picked row has blinked, asks what to do with its movie
static BOOL PokestarSelectScreen_WaitBlink(PokestarSelectScreenWork *work) {
    if (BlinkPaletteAnim_IsBlinkEnd(work->blinks[work->cursor])) {
        if (work->param->mode == POKESTAR_SELECTSCREEN_MODE_WATCH) {
            PokestarSelectScreen_PrintMessage(work, PokewoodLines_Text_WatchMovie);
            work->state = STATE_WAIT_MESSAGE;
            work->nextState = STATE_OPEN_WATCH_MENU;
        } else {
            PokestarSelectScreen_PrintMessage(work, PokewoodLines_Text_RemoveMovieFromTheaters);
            work->state = STATE_WAIT_MESSAGE;
            work->nextState = STATE_OPEN_REMOVE_MENU;
        }
    }
    return FALSE;
}

static BOOL PokestarSelectScreen_WaitMessage(PokestarSelectScreenWork *work) {
    switch (PrintStream_GetState(work->stream)) {
    case PRINT_STREAM_DONE:
        PrintStream_Delete(work->stream);
        work->state = work->nextState;
        break;
    case PRINT_STREAM_RUNNING:
        if ((GCTX_HIDGetHeldKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchHeld()) {
            PrintStream_SkipWait(work->stream, 0);
        }
        break;
    }
    return FALSE;
}

static BOOL PokestarSelectScreen_AskRemoveSure(PokestarSelectScreenWork *work) {
    PokestarSelectScreen_PrintMessage(work, PokewoodLines_Text_IfRemoveMovieWill);
    work->state = STATE_WAIT_MESSAGE;
    work->nextState = STATE_OPEN_YES_NO_MENU;
    return FALSE;
}

// Once an item of the menu is picked, closes the menu and the message. Returns the item, or -1 until then
static s32 PokestarSelectScreen_GetMenuResult(PokestarSelectScreenWork *work) {
    s32 result = -1;

    if (AppTaskMenu_IsFlashFinished(work->menu)) {
        result = AppTaskMenu_GetCursorPosition(work->menu);
        PokestarSelectScreen_FreeMenu(work->menu);
        work->menu = NULL;
        BmpWindow_ClearFrame(work->windows[WINDOW_MESSAGE].window, 2);
        BmpWindow_ClearScreenNow(work->windows[WINDOW_MESSAGE].window);
        BmpWindow_Free(work->windows[WINDOW_MESSAGE].window);
    }
    return result;
}

static BOOL PokestarSelectScreen_OpenWatchMenu(PokestarSelectScreenWork *work) {
    work->menu = PokestarSelectScreen_CreateMenu(work->menuResource, work->messageData, work->heapId, MENU_WATCH);
    work->state = STATE_WATCH_MENU;
    return FALSE;
}

static BOOL PokestarSelectScreen_WatchMenu(PokestarSelectScreenWork *work) {
    s32 result = PokestarSelectScreen_GetMenuResult(work);

    if (result >= 0) {
        if (result == 0) {
            work->state = STATE_FADE_OUT;
            *work->param->result = work->sorted[PokestarSelectScreen_GetScreen(work, work->cursor)]->screen;
        } else if (result == 1) {
            TouchBar_SetActive(work->touchBar, TRUE);
            work->state = STATE_OPEN_DETAILS;
        } else {
            work->state = STATE_START_INPUT;
            TouchBar_SetActive(work->touchBar, TRUE);
            PokestarSelectScreen_SetBlink(work, work->cursor);
        }
    }
    return FALSE;
}

static BOOL PokestarSelectScreen_OpenRemoveMenu(PokestarSelectScreenWork *work) {
    work->menu = PokestarSelectScreen_CreateMenu(work->menuResource, work->messageData, work->heapId, MENU_REMOVE);
    work->state = STATE_REMOVE_MENU;
    return FALSE;
}

static BOOL PokestarSelectScreen_RemoveMenu(PokestarSelectScreenWork *work) {
    s32 result = PokestarSelectScreen_GetMenuResult(work);

    if (result >= 0) {
        if (result == 0) {
            work->state = STATE_ASK_REMOVE_SURE;
        } else if (result == 1) {
            TouchBar_SetActive(work->touchBar, TRUE);
            work->state = STATE_OPEN_DETAILS;
        } else {
            work->state = STATE_START_INPUT;
            TouchBar_SetActive(work->touchBar, TRUE);
            PokestarSelectScreen_SetBlink(work, work->cursor);
        }
    }
    return FALSE;
}

static BOOL PokestarSelectScreen_OpenYesNoMenu(PokestarSelectScreenWork *work) {
    work->menu = PokestarSelectScreen_CreateMenu(work->menuResource, work->messageData, work->heapId, MENU_YES_NUMBER);
    work->state = STATE_YES_NO_MENU;
    return FALSE;
}

static BOOL PokestarSelectScreen_YesNoMenu(PokestarSelectScreenWork *work) {
    s32 result = PokestarSelectScreen_GetMenuResult(work);

    if (result >= 0) {
        if (result == 0) {
            work->state = STATE_FADE_OUT;
            *work->param->result = work->sorted[PokestarSelectScreen_GetScreen(work, work->cursor)]->screen;
        } else {
            work->state = STATE_START_INPUT;
            TouchBar_SetActive(work->touchBar, TRUE);
            PokestarSelectScreen_SetBlink(work, work->cursor);
        }
    }
    return FALSE;
}

static BOOL PokestarSelectScreen_FadeOut(PokestarSelectScreenWork *work) {
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_BLACK, 8, 1,
                HEAPID_POKESTAR_SELECTSCREEN);
    work->state = STATE_WAIT_FADE_OUT;
    return FALSE;
}

static BOOL PokestarSelectScreen_WaitFadeOut(PokestarSelectScreenWork *work) {
    if (GFL_WipeIsFinished()) {
        return TRUE;
    }
    return FALSE;
}

static BOOL PokestarSelectScreen_OpenDetails(PokestarSelectScreenWork *work) {
    PokestarSelectScreen_PrintDetails(work, PokestarSelectScreen_GetScreen(work, work->cursor));
    PokestarSelectScreen_ShowPageIcons(work, FALSE);
    work->state = STATE_DETAILS;
    return FALSE;
}

// Closes the details when the return button is picked
static BOOL PokestarSelectScreen_Details(PokestarSelectScreenWork *work) {
    if (TouchBar_GetDecided(work->touchBar) == TOUCHBAR_ICON_RETURN) {
        BmpWindow_ClearFrame(work->windows[WINDOW_DETAILS].window, 2);
        BmpWindow_ClearScreenNow(work->windows[WINDOW_DETAILS].window);
        BmpWindow_Free(work->windows[WINDOW_DETAILS].window);
        PokestarSelectScreen_ShowPageIcons(work, TRUE);
        PokestarSelectScreen_SetBlink(work, work->cursor);
        work->state = STATE_START_INPUT;
    }
    return FALSE;
}

// Shows the page arrows, which stay hidden while no more than a page of screens has a movie
static void PokestarSelectScreen_ShowPageIcons(PokestarSelectScreenWork *work, BOOL visible) {
    if (!work->sorted[PAGE_SIZE]->loaded) {
        visible = FALSE;
    }
    TouchBar_SetIconVisible(work->touchBar, TOUCHBAR_ICON_LEFT, visible);
    TouchBar_SetIconVisible(work->touchBar, TOUCHBAR_ICON_RIGHT, visible);
}
