#include "types.h"
#include "app/pokedex/pokedex_common.h"
#include "app/pokedex/pokedex_detail.h"
#include "app/town_map/town_map.h"
#include "app/town_map/town_map_data.h"
#include "app/town_map/town_map_util.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "field/player/player_state.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_calculation_tool.h"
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
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_data.h"
#include "system/game/game_event_work.h"
#include "system/player/player_medal_box.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"
#include "system/zone/zone_data.h"
#include "system/zone/zone_season.h"
#include "text/system/pokedex_detail.h"

// The detail screen's habitat map page, which the ROM does not name: the town map on the main screen with the areas
// where the Pokémon lives in each season, and a cursor to pick a place for the Pokédex's habitat list

// The Pokémon icons, and the habitats, a file per species

// The event flags that show the water and fishing habitats
#define FLAG_HABITAT_WATER 0x987
#define FLAG_HABITAT_FISHING 0x985

#define NO_PLACE 0xff

// The BG of the panel that slides over the map, with the place's name and the habitat icons
#define PANEL_BG 7

#define ALL_PLANES                                                                                                     \
    (GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2 | GX_BLEND_PLANEMASK_BG3 |               \
     GX_BLEND_PLANEMASK_OBJ | GX_BLEND_PLANEMASK_BD)

enum {
    MAP_SEQUENCE_INIT,
    MAP_SEQUENCE_FADE_IN_SUB,
    MAP_SEQUENCE_FADE_IN,
    MAP_SEQUENCE_WAIT_FADE_IN,
    MAP_SEQUENCE_WAIT_STEP,
    MAP_SEQUENCE_MAIN,
    MAP_SEQUENCE_WAIT_EXIT,
    MAP_SEQUENCE_WAIT_FADE_OUT,
    MAP_SEQUENCE_FADE_OUT_SUB,
    MAP_SEQUENCE_EXIT,
};

// How the page ends
enum {
    MAP_EXIT_NONE,
    MAP_EXIT_PAGE,
    MAP_EXIT_SCREEN,
};

// The steps of a change of the habitat, of the exit and of a change of the place: hide what is shown, request the
// blend or the reset, then show the areas or finish
enum {
    MAP_STEP_NONE,
    MAP_STEP_HIDE,
    MAP_STEP_REQUEST,
    MAP_STEP_FINISH,
};

// What the page is doing: showing the map, opening the panel to pick a place, picking one, closing the panel, or
// changing the habitat shown in either mode
enum {
    MAP_STATE_MAP,
    MAP_STATE_OPEN_START,
    MAP_STATE_OPEN,
    MAP_STATE_CHANGE,
    MAP_STATE_EXIT,
    MAP_STATE_PLACE,
    MAP_STATE_CLOSE_START,
    MAP_STATE_CLOSE,
    MAP_STATE_PLACE_CHANGE,
};

// How the panel and the Pokémon's icon slide
enum {
    SLIDE_NONE,
    SLIDE_IN,
    SLIDE_DONE,
    SLIDE_OUT,
};

// A place on the map: none, hidden as the player has not been there, or shown
enum {
    PLACE_NONE,
    PLACE_HIDDEN,
    PLACE_SHOWN,
};

// The cursor actors: the season's label and its arrows, the box saying the habitat is unknown, the button the touch
// bar's place button replaces, the cursor, the picked place's marker and the player's
enum {
    ACTOR_SEASON,
    ACTOR_SEASON_PREVIOUS,
    ACTOR_SEASON_NEXT,
    ACTOR_AREA_UNKNOWN,
    ACTOR_BUTTON,
    ACTOR_CURSOR,
    ACTOR_PLACE,
    ACTOR_PLAYER,
    ACTOR_COUNT,
};

// No season arrow is playing its animation
#define ACTOR_NONE ACTOR_COUNT

// The windows: the Pokémon's name, the place's name, the season, the unknown habitat's message and the place button
enum {
    WINDOW_NAME,
    WINDOW_PLACE,
    WINDOW_SEASON,
    WINDOW_AREA_UNKNOWN,
    WINDOW_BUTTON,
    WINDOW_COUNT,
};

// What a VBlank changes
enum {
    VBLANK_NONE,
    VBLANK_DIM,
    VBLANK_HIGHLIGHT,
    VBLANK_RESET,
};

// The kinds of habitat of a place in a season
#define HABITAT_LAND 0x07
#define HABITAT_WATER 0x18
#define HABITAT_FISHING 0x60

#define HABITAT_KIND_COUNT 3

// A Pokémon's habitat
typedef struct {
    // Whether it is the same all year, as the first season
    u8 allYear;
    struct {
        // Whether it lives nowhere in the season
        u8 none;
        // The HABITAT_* of each place, in the order of sPokedexDetailMapZones
        u8 places[TOWNMAP_PLACE_COUNT];
    } seasons[SEASON_COUNT];
} PokedexHabitat;

typedef struct {
    int state;
    CellActor *actor;
} MapPlace;

typedef struct {
    CellActorUnit *unit;
    Font *font;
    PokedexDetailBackground *background;
    MessageData *messageData[2];
    BmpWindow *windows[WINDOW_COUNT];
    BOOL transferPending[WINDOW_COUNT];
    PrintQueue *printQueues[WINDOW_COUNT];
    BmpWindow *bgWindows[2];
    // The Pokémon's icons, two to slide one in as the other leaves
    u32 iconChars[2];
    u32 iconPalette;
    u32 iconCellAnims;
    CellActor *icons[2];
    int icon;
    u32 panelChars;
    int state;
    int panelSlide;
    int iconSlide;
    u8 season;
    u8 place;
    // Whether the panel was opened by touching the map, and where
    BOOL touched;
    u8 touchX;
    u8 touchY;
    // The step of a state's change, done over frames
    int step;
    BOOL active;
    // Whether the habitat changes with the seasons, and whether the Pokémon lives anywhere in the season shown
    BOOL bySeason;
    BOOL found;
    PokedexHabitat *habitat;
    u32 mapChars;
    u32 mapPalette;
    u32 mapCellAnims;
    u32 seasonChars;
    u32 seasonPalette;
    u32 seasonCellAnims;
    u32 areaChars;
    u32 areaPalette;
    u32 areaCellAnims;
    CellActor *actors[ACTOR_COUNT];
    // The season arrow playing its animation
    u8 arrow;
    // Where the Pokémon lives
    CellActor *areas[TOWNMAP_PLACE_COUNT];
    CellActorUnit *unit2;
    CellActorRenderer *renderer;
    int glowEv;
    u16 glowPhase;
    MapPlace places[TOWNMAP_PLACE_COUNT];
    void *townmap;
    // Each place's index in sPokedexDetailMapZones
    u8 placeOrder[TOWNMAP_PLACE_COUNT];
    ArcTool *habitatArc;
    TCB *vblankTcb;
    u8 vblankRequest;
    PokedexDetailBlend *blendMain;
    PokedexDetailBlend *blendSub;
    PokedexDetailPaletteFade *paletteFade;
    int exit;
    BOOL inputEnabled;
    // An arrow of the touch bar was touched, the Pokémon it moved to is shown, and the arrow's animation has played
    BOOL arrowPushed;
    BOOL arrowLoaded;
    BOOL arrowDone;
} PokedexDetailMapWork;

// The event flag that the habitat list needs for a zone
#define PLACE_FLAG_COUNT 57

typedef struct {
    u16 flag;
    u16 zone;
    u16 id;
} MapPlaceFlag;

static BOOL PokedexDetailMap_Init(PokedexDetailProcSystem *sys, int *seq, void *param, void *work,
                                  PokedexDetailCommon *common);
static BOOL PokedexDetailMap_Exit(PokedexDetailProcSystem *sys, int *seq, void *param, void *work,
                                  PokedexDetailCommon *common);
static BOOL PokedexDetailMap_Main(PokedexDetailProcSystem *sys, int *seq, void *param, void *work,
                                  PokedexDetailCommon *common);
static void PokedexDetailMap_Command(PokedexDetailProcSystem *sys, int *seq, void *param, void *work,
                                     PokedexDetailCommon *common, int command);
static void PokedexDetailMap_VBlank(TCB *tcb, void *data);
static void PokedexDetailMap_InitPlaceOrder(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                            PokedexDetailCommon *common);
static void PokedexDetailMap_LoadMapBG(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                       PokedexDetailCommon *common);
static void PokedexDetailMap_FreeMapBG(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                       PokedexDetailCommon *common);
static void PokedexDetailMap_CreateActors(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                          PokedexDetailCommon *common);
static void PokedexDetailMap_FreeActors(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                        PokedexDetailCommon *common);
static void PokedexDetailMap_CreateAreas(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                         PokedexDetailCommon *common);
static void PokedexDetailMap_FreeAreas(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                       PokedexDetailCommon *common);
static void PokedexDetailMap_CreatePlaces(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                          PokedexDetailCommon *common);
static void PokedexDetailMap_FreePlaces(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                        PokedexDetailCommon *common);
static void PokedexDetailMap_CreatePrintQueues(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                               PokedexDetailCommon *common);
static void PokedexDetailMap_FreePrintQueues(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                             PokedexDetailCommon *common);
static void PokedexDetailMap_UpdatePrint(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                         PokedexDetailCommon *common);
static void PokedexDetailMap_TransferWindow(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                            PokedexDetailCommon *common, u8 window);
static void PokedexDetailMap_CreateWindows(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                           PokedexDetailCommon *common);
static void PokedexDetailMap_FreeWindows(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                         PokedexDetailCommon *common);
static void PokedexDetailMap_LoadPanelBG(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                         PokedexDetailCommon *common);
static void PokedexDetailMap_FreePanelBG(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                         PokedexDetailCommon *common);
static void PokedexDetailMap_UpdateSlide(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                         PokedexDetailCommon *common);
static void PokedexDetailMap_UpdateMainSlide(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                             PokedexDetailCommon *common);
static void PokedexDetailMap_UpdateSubSlide(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                            PokedexDetailCommon *common);
static void PokedexDetailMap_UpdateArrow(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                         PokedexDetailCommon *common);
static void PokedexDetailMap_LoadIconResources(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                               PokedexDetailCommon *common);
static void PokedexDetailMap_FreeIconResources(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                               PokedexDetailCommon *common);
static CellActor *PokedexDetailMap_CreateIcon(u32 *chars, u32 palette, u32 cellAnims, CellActorUnit *unit,
                                              HeapID heapId, u32 species, u32 form, u32 sex, BOOL egg, u8 x, u8 y);
static void PokedexDetailMap_FreeIcon(u32 chars, CellActor *actor);
static u8 PokedexDetailMap_GetPlayerPlace(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                          PokedexDetailCommon *common);
static void PokedexDetailMap_InitPlayerMarker(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                              PokedexDetailCommon *common);
static void PokedexDetailMap_SetPlayerMarkerVisible(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                                    PokedexDetailCommon *common, BOOL visible);
static BOOL PokedexDetailMap_IsPlayerMarkerVisible(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                                   PokedexDetailCommon *common);
static void PokedexDetailMap_ResetCursor(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                         PokedexDetailCommon *common);
static void PokedexDetailMap_SelectPlayerPlace(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                               PokedexDetailCommon *common);
static u8 PokedexDetailMap_FindTouchedPlace(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                            PokedexDetailCommon *common, u8 x, u8 y);
static BOOL PokedexDetailMap_IsNearPlace(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                         PokedexDetailCommon *common, u8 place, u8 x, u8 y, u32 *distanceSq);
static u8 PokedexDetailMap_FindNearestPlace(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                            PokedexDetailCommon *common, u8 x, u8 y);
static void PokedexDetailMap_HandleInput(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                         PokedexDetailCommon *common);
static void PokedexDetailMap_MoveCursor(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                        PokedexDetailCommon *common);
static BOOL PokedexDetailMap_SetHabitatKind(PokedexDetailMapWork *work, PokedexDetailCommon *common);
static void PokedexDetailMap_UpdateState(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                         PokedexDetailCommon *common);
static void PokedexDetailMap_SetState(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                      PokedexDetailCommon *common, int state);
static void PokedexDetailMap_LoadPokemon(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                         PokedexDetailCommon *common);
static void PokedexDetailMap_ShowHabitat(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                         PokedexDetailCommon *common);
static void PokedexDetailMap_StartExit(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                       PokedexDetailCommon *common);
static void PokedexDetailMap_PrintPlace(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                        PokedexDetailCommon *common);
static void PokedexDetailMap_ChangeSeason(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                          PokedexDetailCommon *common, BOOL next, BOOL touch);
static PokedexHabitat *PokedexDetailMap_LoadHabitat(u16 species, HeapID heapId, ArcTool *arc);
static void PokedexDetailMap_FreeHabitat(PokedexHabitat *habitat);
static void PokedexDetailMap_PrintSeason(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                         PokedexDetailCommon *common);
static void PokedexDetailMap_StartChange(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                         PokedexDetailCommon *common);
static void PokedexDetailMap_HideHabitat(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                         PokedexDetailCommon *common);
static void PokedexDetailMap_RequestHabitatBlend(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                                 PokedexDetailCommon *common);
static void PokedexDetailMap_ShowAreas(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                       PokedexDetailCommon *common);
static void PokedexDetailMap_PrintButton(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                         PokedexDetailCommon *common, BOOL active);
static void PokedexDetailMap_ClearButton(PokedexDetailMapWork *work);
static void PokedexDetailMap_HideAreas(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                       PokedexDetailCommon *common);
static void PokedexDetailMap_RequestReset(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                          PokedexDetailCommon *common);
static void PokedexDetailMap_FinishExit(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                        PokedexDetailCommon *common);
static void PokedexDetailMap_UpdateKinds(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                         PokedexDetailCommon *common);
static void PokedexDetailMap_SetDimBlend(PokedexDetailMapWork *work);
static void PokedexDetailMap_ResetBlend(PokedexDetailMapWork *work);
static void PokedexDetailMap_SetHighlight(PokedexDetailMapWork *work);
static void PokedexDetailMap_ClearHighlight(PokedexDetailMapWork *work);
static void PokedexDetailMap_UpdateGlow(PokedexDetailMapWork *work);
static void PokedexDetailMap_StartGlow(PokedexDetailMapWork *work);
static void PokedexDetailMap_SetActorsOpaque(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                             PokedexDetailCommon *common);
static void PokedexDetailMap_SetActorsBlended(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                              PokedexDetailCommon *common);
static void PokedexDetailMap_SetIconsOpaque(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                            PokedexDetailCommon *common);
static void PokedexDetailMap_SetIconsBlended(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                             PokedexDetailCommon *common);
static BOOL PokedexDetailMap_IsPlaceListed(PokedexDetailMapWork *work, PokedexDetailCommon *common);
static int PokedexDetailMap_GetPlaceFlag(u16 zone);
static void PokedexDetailMap_UpdateButton(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                          PokedexDetailCommon *common, BOOL show);

const PokedexDetailProcFuncs POKEDEX_DETAIL_MAP_PROC_FUNCS = {
    PokedexDetailMap_Init, PokedexDetailMap_Main, PokedexDetailMap_Exit, PokedexDetailMap_Command, NULL,
};

// The zones of the places, in the order of the habitat files, and an unused 0
static const u16 sPokedexDetailMapZones[TOWNMAP_PLACE_COUNT + 1] = {
    0x185, 0x18d, 0x006, 0x010, 0x01c, 0x03e, 0x060, 0x06b, 0x071, 0x078, 0x088, 0x196, 0x19c, 0x1a2, 0x000,
    0x1a8, 0x093, 0x117, 0x17d, 0x098, 0x09a, 0x09d, 0x0a0, 0x0bf, 0x0c2, 0x0c6, 0x0cd, 0x0e6, 0x0eb, 0x0ee,
    0x144, 0x14d, 0x152, 0x15a, 0x178, 0x0f0, 0x181, 0x13d, 0x13f, 0x141, 0x146, 0x149, 0x14b, 0x151, 0x159,
    0x15c, 0x16d, 0x170, 0x172, 0x176, 0x17a, 0x17f, 0x1a7, 0x183, 0x0f9, 0x0fd, 0x0fe, 0x0ff, 0x107, 0x1ab,
    0x1b7, 0x1c0, 0x1ca, 0x1d1, 0x236, 0x1ea, 0x1b5, 0x1be, 0x1cf, 0x1da, 0x1ef, 0x1bc, 0x1c8, 0x1cd, 0x1ce,
    0x1db, 0x23d, 0x1f7, 0x203, 0x1fa, 0x205, 0x1d0, 0x108, 0x228, 0x0f1, 0x000,
};

// The map's BGs 2 and 3, 256-color bitmaps, and the BGs they replace
static const PokedexDetailBGSetup sPokedexDetailMapBGSetups[2] = {
    { 2,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_256, GX_BG_SCRBASE(0x2000), GX_BG_CHARBASE(0x10000), 0x4000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_EXTENDED,
      TRUE },
    { 3,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_256, GX_BG_SCRBASE(0x3000), GX_BG_CHARBASE(0x14000), 0x8000,
        GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_EXTENDED,
      TRUE },
};

static const PokedexDetailBGSetup sPokedexDetailMapDefaultBGSetups[2] = {
    { 2,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x2000), GX_BG_CHARBASE(0x10000), 0x8000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 3,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x3000), GX_BG_CHARBASE(0x18000), 0x8000,
        GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
};

static const MapPlaceFlag sPokedexDetailMapPlaceFlags[PLACE_FLAG_COUNT] = {
    { 0x9b8, 0x1ab, 24 }, { 0x9c0, 0x1b5, 23 }, { 0x9c1, 0x1be, 28 }, { 0x9c2, 0x1bc, 26 }, { 0x9b9, 0x1c0, 29 },
    { 0x9c3, 0x1c8, 32 }, { 0x9ac, 0x01c, 34 }, { 0x9c4, 0x1ef, 30 }, { 0x9c5, 0x146, 0 },  { 0x9c6, 0x09d, 41 },
    { 0x9c7, 0x0a0, 21 }, { 0x9c8, 0x149, 9 },  { 0x9c9, 0x17f, 8 },  { 0x9ca, 0x181, 55 }, { 0x9cb, 0x0fd, 53 },
    { 0x9cc, 0x14b, 13 }, { 0x9cd, 0x1f7, 7 },  { 0x9f0, 0x1fa, 3 },  { 0x9ce, 0x14d, 49 }, { 0x9cf, 0x0c2, 57 },
    { 0x9d0, 0x151, 19 }, { 0x9d1, 0x152, 39 }, { 0x9d2, 0x1cd, 37 }, { 0x9d3, 0x1ce, 27 }, { 0x9b5, 0x19c, 12 },
    { 0x9d4, 0x172, 50 }, { 0x9d5, 0x0f0, 14 }, { 0x9d6, 0x176, 56 }, { 0x9d7, 0x178, 11 }, { 0x9d8, 0x170, 47 },
    { 0x9d9, 0x0ff, 5 },  { 0x9da, 0x16d, 42 }, { 0x9db, 0x15c, 31 }, { 0x9dc, 0x203, 54 }, { 0x9dd, 0x1cf, 2 },
    { 0x9de, 0x17a, 1 },  { 0x9bf, 0x107, 10 }, { 0x9ba, 0x1d1, 36 }, { 0x9df, 0x1da, 40 }, { 0x9e0, 0x0e6, 18 },
    { 0x9e1, 0x1db, 45 }, { 0x9e2, 0x23d, 20 }, { 0x9e3, 0x159, 25 }, { 0x9e4, 0x15a, 46 }, { 0x9b0, 0x071, 52 },
    { 0x9e5, 0x0cd, 6 },  { 0x9e6, 0x0c6, 4 },  { 0x9e7, 0x09a, 35 }, { 0x9e8, 0x141, 51 }, { 0x9e9, 0x144, 15 },
    { 0x9aa, 0x006, 22 }, { 0x9ea, 0x098, 38 }, { 0x9ec, 0x13f, 48 }, { 0x9eb, 0x13d, 44 }, { 0x9ed, 0x1a7, 43 },
    { 0x9ee, 0x183, 17 }, { 0x9ef, 0x0ee, 33 },
};

// The palettes of the habitat kinds' icons on the panel, without and with the kind, and the icons' screen areas
static u8 sPokedexDetailMapKindPalettes[HABITAT_KIND_COUNT][2] = {
    { 5, 2 },
    { 6, 0 },
    { 7, 4 },
};

static u8 sPokedexDetailMapKindRects[HABITAT_KIND_COUNT][4] = {
    { 7, 28, 4, 3 },
    { 14, 28, 4, 3 },
    { 21, 28, 4, 3 },
};

void PokedexDetailMap_InitParam(PokedexDetailMapParam *param, HeapID heapId) {
    param->heapId = heapId;
    param->place = ZONE_MAX;
}

static BOOL PokedexDetailMap_Init(PokedexDetailProcSystem *sys, int *seq, void *param_, void *data,
                                  PokedexDetailCommon *common) {
    PokedexDetailMapParam *param = param_;
    GameData *gameData = PokedexDetailCommon_GetGameData(common);
    PokedexDetailMapWork *work;
    u8 i;

    GFL_OvlLoad(OVERLAY_TOWNMAP);
    work = PokedexDetailProcSystem_AllocWork(sys, sizeof(PokedexDetailMapWork), param->heapId);
    MI_CpuFill8(work, 0, sizeof(PokedexDetailMapWork));
    work->unit = PokedexDetailGraphic_GetCellActorUnit(PokedexDetailCommon_GetGraphic(common));
    work->font = PokedexDetailCommon_GetFont(common);
    for (i = 0; i < 2; i++) {
        work->icons[i] = NULL;
    }
    work->icon = 0;
    work->bySeason = FALSE;
    work->found = TRUE;
    work->habitat = NULL;
    work->state = MAP_STATE_MAP;
    work->panelSlide = SLIDE_NONE;
    work->iconSlide = SLIDE_NONE;
    work->season = GameData_GetSeason(gameData);
    work->place = NO_PLACE;
    work->step = MAP_STEP_NONE;
    work->active = TRUE;
    work->townmap = TownMapData_Load(param->heapId);
    PokedexDetailMap_InitPlaceOrder(param, work, common);
    work->habitatArc = GFL_ArcSystemCreateFileHandle(ARCID_POKEDEX_AREA, param->heapId);
    work->vblankTcb = GFL_VBlankTCBAdd(PokedexDetailMap_VBlank, work, 1);
    work->vblankRequest = VBLANK_NONE;
    PokedexDetailMap_CreatePrintQueues(param, work, common);
    work->blendMain = PokedexDetailBlend_Create(param->heapId);
    work->blendSub = PokedexDetailBlend_Create(param->heapId);
    PokedexDetailBlend_InitPlanes(work->blendMain);
    PokedexDetailBlend_InitPlanes(work->blendSub);
    PokedexDetailBlend_SetOut(0, work->blendMain);
    PokedexDetailBlend_SetOut(1, work->blendSub);
    work->paletteFade = PokedexDetailPaletteFade_CreateEx(param->heapId, POKEDEX_DETAIL_PALFADE_SUB_BG |
                                                                             POKEDEX_DETAIL_PALFADE_SUB_OBJ);
    work->exit = MAP_EXIT_NONE;
    work->inputEnabled = TRUE;
    work->arrowPushed = FALSE;
    work->arrowLoaded = TRUE;
    work->arrowDone = TRUE;
    return TRUE;
}

static BOOL PokedexDetailMap_Exit(PokedexDetailProcSystem *sys, int *seq, void *param_, void *data,
                                  PokedexDetailCommon *common) {
    PokedexDetailMapParam *param = param_;
    PokedexDetailMapWork *work = data;
    u8 i;

    PokedexDetailMap_FreeHabitat(work->habitat);
    for (i = 0; i < 2; i++) {
        if (work->icons[i] != NULL) {
            PokedexDetailMap_FreeIcon(work->iconChars[i], work->icons[i]);
        }
        work->icons[i] = NULL;
    }
    PokedexDetailMap_FreeIconResources(param, work, common);
    PokedexDetailMap_FreePanelBG(param, work, common);
    PokedexDetailMap_FreeWindows(param, work, common);
    PokedexDetailBackground_Free(work->background);
    PokedexDetailMap_FreePlaces(param, work, common);
    PokedexDetailMap_FreeAreas(param, work, common);
    PokedexDetailMap_FreeActors(param, work, common);
    PokedexDetailPaletteFade_Free(work->paletteFade);
    PokedexDetailBlend_Free(work->blendSub);
    PokedexDetailBlend_Free(work->blendMain);
    PokedexDetailMap_FreePrintQueues(param, work, common);
    GFL_TCBRemove(work->vblankTcb);
    GFL_ArcToolFree(work->habitatArc);
    TownMapData_Free(work->townmap);
    PokedexDetailProcSystem_FreeWork(sys);
    GFL_OvlUnload(OVERLAY_TOWNMAP);
    return TRUE;
}

static BOOL PokedexDetailMap_Main(PokedexDetailProcSystem *sys, int *seq, void *param_, void *data,
                                  PokedexDetailCommon *common) {
    PokedexDetailMapParam *param = param_;
    PokedexDetailMapWork *work = data;
    PokedexDetailTouchbar *touchbar = PokedexDetailCommon_GetTouchbar(common);
    PokedexDetailHeadbar *headbar = PokedexDetailCommon_GetHeadbar(common);

    switch (*seq) {
    case MAP_SEQUENCE_INIT: {
        u32 i;
        u8 bg;

        *seq = MAP_SEQUENCE_FADE_IN_SUB;
        GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_5, GX_BG0_AS_2D);
        for (i = 0; i < NELEMS(sPokedexDetailMapBGSetups); i++) {
            GFL_BGSystemReleaseBG(sPokedexDetailMapBGSetups[i].bg);
            GFL_BGSystemCreateBG(sPokedexDetailMapBGSetups[i].bg, &sPokedexDetailMapBGSetups[i].setup,
                                 sPokedexDetailMapBGSetups[i].mode);
            GFL_BGSystemClearBG(sPokedexDetailMapBGSetups[i].bg);
            GFL_BGSystemSetBGEnabled(sPokedexDetailMapBGSetups[i].bg, sPokedexDetailMapBGSetups[i].enabled);
        }
        for (bg = 0; bg <= 7; bg++) {
            if (bg != 1 && bg != 5) {
                GFL_BGSystemMoveBG(bg, BG_MOVE_SET_X, 0);
                GFL_BGSystemMoveBG(bg, BG_MOVE_SET_Y, 0);
                GFL_BGSystemClearBG(bg);
            }
        }
        GFL_BGSystemSetBGPriority(2, 2);
        GFL_BGSystemSetBGPriority(3, 3);
        GFL_BGSystemSetBGPriority(0, 0);
        GFL_BGSystemSetBGPriority(6, 1);
        GFL_BGSystemSetBGPriority(PANEL_BG, 2);
        GFL_BGSystemSetBGPriority(4, 3);
        PokedexDetailTouchbar_SetBGPriority(touchbar, 1);
        PokedexDetailMap_LoadMapBG(param, work, common);
        PokedexDetailMap_CreateActors(param, work, common);
        PokedexDetailMap_CreateAreas(param, work, common);
        PokedexDetailMap_CreatePlaces(param, work, common);
        work->background = PokedexDetailBackground_Create(param->heapId, POKEDEX_DETAIL_PAGE_MAP - 1, 4, 9, 10);
        PokedexDetailMap_CreateWindows(param, work, common);
        PokedexDetailMap_LoadPanelBG(param, work, common);
        PokedexDetailMap_LoadIconResources(param, work, common);
        PokedexDetailMap_LoadPokemon(param, work, common);
        CellActor_SetObjMode(work->icons[work->icon], 1);
        PokedexDetailMap_InitPlayerMarker(param, work, common);
        if (work->found == TRUE) {
            PokedexDetailMap_SetPlayerMarkerVisible(param, work, common, TRUE);
        }
        PokedexDetailPaletteFade_ReadPalettes(work->paletteFade);
        PokedexDetailPaletteFade_SetHidden(work->paletteFade);
        break;
    }
    case MAP_SEQUENCE_FADE_IN_SUB:
        *seq = MAP_SEQUENCE_FADE_IN;
        PokedexDetailBlend_SetIn(1, work->blendSub);
        PokedexDetailMap_SetIconsOpaque(param, work, common);
        break;
    case MAP_SEQUENCE_FADE_IN:
        *seq = MAP_SEQUENCE_WAIT_FADE_IN;
        PokedexDetailBlend_StartIn(work->blendMain);
        PokedexDetailPaletteFade_StartIn(work->paletteFade);
        if (PokedexDetailTouchbar_GetState(touchbar) != POKEDEX_DETAIL_TOUCHBAR_SHOWN) {
            PokedexDetailTouchbar_SetType(touchbar, POKEDEX_DETAIL_TOUCHBAR_GENERAL, POKEDEX_DETAIL_PAGE_MAP - 1,
                                          PokedexDetailCommon_GetCount(common) > 1 ? TRUE : FALSE);
            PokedexDetailTouchbar_Appear(touchbar, 0);
        } else {
            PokedexDetailTouchbar_SetPage(touchbar, POKEDEX_DETAIL_PAGE_MAP - 1);
        }
        PokedexDetailTouchbar_SetActive(touchbar, FALSE);
        work->active = FALSE;
        PokedexDetailTouchbar_SetCheck(
            touchbar, GameData_IsShortcutRegistered(PokedexDetailCommon_GetGameData(common), SHORTCUT_POKEDEX_MAP));
        if (PokedexDetailHeadbar_GetState(headbar) != POKEDEX_DETAIL_TOUCHBAR_SHOWN) {
            PokedexDetailHeadbar_SetTitle(headbar, 1);
            PokedexDetailHeadbar_Appear(headbar);
        }
        break;
    case MAP_SEQUENCE_WAIT_FADE_IN:
        if (!PokedexDetailBlend_IsActive(work->blendMain) && !PokedexDetailPaletteFade_IsFading(work->paletteFade) &&
            PokedexDetailTouchbar_GetState(touchbar) == POKEDEX_DETAIL_TOUCHBAR_SHOWN &&
            PokedexDetailHeadbar_GetState(headbar) == POKEDEX_DETAIL_TOUCHBAR_SHOWN) {
            PokedexDetailTouchbar_Unlock(touchbar);
            PokedexDetailMap_SetActorsOpaque(param, work, common);
            PokedexDetailMap_ShowHabitat(param, work, common);
            *seq = MAP_SEQUENCE_WAIT_STEP;
        }
        break;
    case MAP_SEQUENCE_WAIT_STEP:
        if (work->step == MAP_STEP_NONE) {
            PokedexDetailTouchbar_SetActive(touchbar, TRUE);
            work->active = TRUE;
            *seq = MAP_SEQUENCE_MAIN;
        }
        break;
    case MAP_SEQUENCE_MAIN:
        if (work->exit != MAP_EXIT_NONE) {
            PokedexDetailMap_StartExit(param, work, common);
            *seq = MAP_SEQUENCE_WAIT_EXIT;
        } else {
            if (work->found == TRUE) {
                PokedexDetailMap_UpdateGlow(work);
            }
            PokedexDetailMap_HandleInput(param, work, common);
        }
        break;
    case MAP_SEQUENCE_WAIT_EXIT:
        if (work->step == MAP_STEP_NONE) {
            PokedexDetailMap_SetActorsBlended(param, work, common);
            *seq = MAP_SEQUENCE_WAIT_FADE_OUT;
            PokedexDetailBlend_StartOut(work->blendMain);
            PokedexDetailPaletteFade_StartOut(work->paletteFade);
            PokedexDetailHeadbar_Disappear(headbar);
            if (work->exit == MAP_EXIT_SCREEN) {
                PokedexDetailTouchbar_Disappear(touchbar, 0);
            }
        }
        break;
    case MAP_SEQUENCE_WAIT_FADE_OUT: {
        BOOL done = FALSE;

        if (!PokedexDetailBlend_IsActive(work->blendMain) && !PokedexDetailPaletteFade_IsFading(work->paletteFade) &&
            PokedexDetailHeadbar_GetState(headbar) == POKEDEX_DETAIL_TOUCHBAR_HIDDEN) {
            if (work->exit == MAP_EXIT_SCREEN) {
                if (PokedexDetailTouchbar_GetState(touchbar) == POKEDEX_DETAIL_TOUCHBAR_HIDDEN) {
                    done = TRUE;
                }
            } else {
                done = TRUE;
            }
        }
        if (done) {
            *seq = MAP_SEQUENCE_FADE_OUT_SUB;
        }
        break;
    }
    case MAP_SEQUENCE_FADE_OUT_SUB:
        *seq = MAP_SEQUENCE_EXIT;
        PokedexDetailMap_SetIconsBlended(param, work, common);
        PokedexDetailBlend_SetOut(1, work->blendSub);
        break;
    case MAP_SEQUENCE_EXIT: {
        u32 i;

        PokedexDetailMap_FreeMapBG(param, work, common);
        GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_2D);
        for (i = 0; i < NELEMS(sPokedexDetailMapDefaultBGSetups); i++) {
            GFL_BGSystemReleaseBG(sPokedexDetailMapDefaultBGSetups[i].bg);
            GFL_BGSystemCreateBG(sPokedexDetailMapDefaultBGSetups[i].bg, &sPokedexDetailMapDefaultBGSetups[i].setup,
                                 sPokedexDetailMapDefaultBGSetups[i].mode);
            GFL_BGSystemClearBG(sPokedexDetailMapDefaultBGSetups[i].bg);
            GFL_BGSystemSetBGEnabled(sPokedexDetailMapDefaultBGSetups[i].bg,
                                     sPokedexDetailMapDefaultBGSetups[i].enabled);
        }
        return TRUE;
    }
    }

    if (*seq >= MAP_SEQUENCE_FADE_IN) {
        PokedexDetailBackground_Update(work->background);
        PokedexDetailMap_UpdateSlide(param, work, common);
        PokedexDetailMap_UpdateArrow(param, work, common);
    }
    PokedexDetailMap_UpdateState(param, work, common);
    PokedexDetailBlend_Update(work->blendMain, work->blendSub);
    PokedexDetailPaletteFade_Update(work->paletteFade);
    PokedexDetailMap_UpdatePrint(param, work, common);
    return FALSE;
}

static void PokedexDetailMap_Command(PokedexDetailProcSystem *sys, int *seq, void *param, void *data,
                                     PokedexDetailCommon *common, int command) {
    PokedexDetailMapWork *work = data;

    if (work != NULL) {
        PokedexDetailTouchbar *touchbar = PokedexDetailCommon_GetTouchbar(common);
        BOOL unlock = FALSE;

        // Input waits while the bar's icons play their animations
        switch (command) {
        case POKEDEX_DETAIL_COMMAND_CLOSE_TOUCH:
        case POKEDEX_DETAIL_COMMAND_RETURN_TOUCH:
        case POKEDEX_DETAIL_COMMAND_CUR_D_TOUCH:
        case POKEDEX_DETAIL_COMMAND_CUR_U_TOUCH:
        case POKEDEX_DETAIL_COMMAND_CHECK_TOUCH:
        case POKEDEX_DETAIL_COMMAND_INFO_TOUCH:
        case POKEDEX_DETAIL_COMMAND_VOICE_TOUCH:
        case POKEDEX_DETAIL_COMMAND_FORM_TOUCH:
        case POKEDEX_DETAIL_COMMAND_MAP_RETURN_TOUCH:
        case POKEDEX_DETAIL_COMMAND_MAP_PLACE_TOUCH:
            work->inputEnabled = FALSE;
            break;
        case POKEDEX_DETAIL_COMMAND_MAP_TOUCH:
            break;
        }
        switch (command) {
        case POKEDEX_DETAIL_COMMAND_CLOSE:
        case POKEDEX_DETAIL_COMMAND_RETURN:
        case POKEDEX_DETAIL_COMMAND_CUR_D:
        case POKEDEX_DETAIL_COMMAND_CUR_U:
        case POKEDEX_DETAIL_COMMAND_CHECK:
        case POKEDEX_DETAIL_COMMAND_INFO:
        case POKEDEX_DETAIL_COMMAND_VOICE:
        case POKEDEX_DETAIL_COMMAND_FORM:
        case POKEDEX_DETAIL_COMMAND_MAP_RETURN:
            unlock = TRUE;
            work->inputEnabled = TRUE;
            break;
        }

        switch (command) {
        case POKEDEX_DETAIL_COMMAND_CUR_D_TOUCH: {
            u16 species = PokedexDetailCommon_GetSpecies(common);

            PokedexDetailCommon_GoNext(common);
            if (species != PokedexDetailCommon_GetSpecies(common)) {
                PokedexDetailMap_LoadPokemon(param, work, common);
                PokedexDetailMap_ShowHabitat(param, work, common);
                work->arrowPushed = TRUE;
                work->arrowLoaded = FALSE;
                work->arrowDone = FALSE;
            } else {
                work->arrowPushed = TRUE;
                work->arrowLoaded = TRUE;
                work->arrowDone = FALSE;
            }
            break;
        }
        case POKEDEX_DETAIL_COMMAND_CUR_U_TOUCH: {
            u16 species = PokedexDetailCommon_GetSpecies(common);

            PokedexDetailCommon_GoPrevious(common);
            if (species != PokedexDetailCommon_GetSpecies(common)) {
                PokedexDetailMap_LoadPokemon(param, work, common);
                PokedexDetailMap_ShowHabitat(param, work, common);
                work->arrowPushed = TRUE;
                work->arrowLoaded = FALSE;
                work->arrowDone = FALSE;
            } else {
                work->arrowPushed = TRUE;
                work->arrowLoaded = TRUE;
                work->arrowDone = FALSE;
            }
            break;
        }
        }

        switch (command) {
        case POKEDEX_DETAIL_COMMAND_NONE:
            break;
        case POKEDEX_DETAIL_COMMAND_CLOSE:
        case POKEDEX_DETAIL_COMMAND_RETURN:
            work->exit = MAP_EXIT_SCREEN;
            break;
        case POKEDEX_DETAIL_COMMAND_INFO:
        case POKEDEX_DETAIL_COMMAND_VOICE:
        case POKEDEX_DETAIL_COMMAND_FORM:
            work->exit = MAP_EXIT_PAGE;
            break;
        case POKEDEX_DETAIL_COMMAND_CUR_D:
            if (work->arrowPushed) {
                work->arrowDone = TRUE;
                if (work->arrowLoaded) {
                    work->arrowPushed = FALSE;
                    PokedexDetailTouchbar_Unlock(touchbar);
                }
            }
            break;
        case POKEDEX_DETAIL_COMMAND_CUR_U:
            if (work->arrowPushed) {
                work->arrowDone = TRUE;
                if (work->arrowLoaded) {
                    work->arrowPushed = FALSE;
                    PokedexDetailTouchbar_Unlock(touchbar);
                }
            }
            break;
        case POKEDEX_DETAIL_COMMAND_CHECK:
            GameData_SetKeyItemRegistration(PokedexDetailCommon_GetGameData(common), SHORTCUT_POKEDEX_MAP,
                                            PokedexDetailTouchbar_GetCheck(touchbar));
            PokedexDetailTouchbar_Unlock(touchbar);
            break;
        case POKEDEX_DETAIL_COMMAND_MAP_RETURN:
            PokedexDetailMap_SetState(param, work, common, MAP_STATE_CLOSE_START);
            break;
        case POKEDEX_DETAIL_COMMAND_MAP_PLACE: {
            PokedexHabitatSave *habitatList =
                SaveControl_GetPokedexHabitatSave(GameData_GetSaveControl(PokedexDetailCommon_GetGameData(common)));

            PokedexHabitatSave_SetZone(habitatList,
                                       TownMapData_GetParam(work->townmap, work->place, TOWNMAP_PARAM_ZONE));
            if (work->bySeason == TRUE) {
                PokedexHabitatSave_SetSeason(habitatList, work->season);
            }
            PokedexDetailTouchbar_SetMapPlaceVisible(touchbar, FALSE);
            PokedexDetailMap_ClearButton(work);
            work->exit = MAP_EXIT_SCREEN;
            break;
        }
        default:
            if (unlock) {
                PokedexDetailTouchbar_Unlock(touchbar);
            }
            break;
        }
    }
}

static void PokedexDetailMap_VBlank(TCB *tcb, void *data) {
    PokedexDetailMapWork *work = data;

    switch (work->vblankRequest) {
    case VBLANK_DIM:
        PokedexDetailMap_ClearHighlight(work);
        PokedexDetailMap_SetDimBlend(work);
        break;
    case VBLANK_HIGHLIGHT:
        PokedexDetailMap_ResetBlend(work);
        PokedexDetailMap_SetHighlight(work);
        break;
    case VBLANK_RESET:
        PokedexDetailMap_ClearHighlight(work);
        PokedexDetailMap_ResetBlend(work);
        PokedexDetailBlend_SetIn(0, work->blendMain);
        break;
    }
    work->vblankRequest = VBLANK_NONE;
    PokedexDetailPaletteFade_VBlank(work->paletteFade);
}

static void PokedexDetailMap_InitPlaceOrder(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                            PokedexDetailCommon *common) {
    u8 i;
    u8 j;

    for (i = 0; i < TOWNMAP_PLACE_COUNT; i++) {
        u16 zone = TownMapData_GetParam(work->townmap, i, TOWNMAP_PARAM_ZONE);

        for (j = 0; j < TOWNMAP_PLACE_COUNT; j++) {
            if (zone == sPokedexDetailMapZones[j]) {
                work->placeOrder[i] = j;
                break;
            }
        }
    }
}

static void PokedexDetailMap_LoadMapBG(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                       PokedexDetailCommon *common) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_TOWNMAP_GRA, param->heapId);

    GFL_G2DIOLoadArcNCLRDefault(arc, 0, PALTYPE_MAIN_BG_EX, 0x6000, 0x2000, param->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 0, PALTYPE_MAIN_BG_EX, 0x4000, 0x2000, param->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 5, 2, 0, 0x4000, FALSE, param->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 7, 3, 0, 0xc000, FALSE, param->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 17, 2, 0, 0x800, FALSE, param->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 16, 3, 0, 0x800, FALSE, param->heapId);
    GFL_ArcToolFree(arc);
}

static void PokedexDetailMap_FreeMapBG(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                       PokedexDetailCommon *common) {
}

static void PokedexDetailMap_CreateActors(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                          PokedexDetailCommon *common) {
    CellActorSurfaceSetup surface = { 0, 0, 256, 192, 0, 0 };
    ArcTool *arc;
    u8 i;

    work->renderer = CellActorRenderer_Create(&surface, 1, param->heapId);
    work->unit2 = CellActorUnit_Create(16, 0, param->heapId);
    CellActorUnit_SetRenderer(work->unit2, work->renderer);

    arc = GFL_ArcSystemCreateFileHandle(ARCID_TOWNMAP_GRA, param->heapId);
    work->mapPalette = CellActorSystem_LoadPlttRange(arc, 2, CELL_ACTOR_VRAM_MAIN, 0, 0, 5, param->heapId);
    work->mapChars = CellActorSystem_LoadChars(arc, 8, FALSE, CELL_ACTOR_VRAM_MAIN, param->heapId);
    work->mapCellAnims = CellActorSystem_LoadCellAnims(arc, 12, 19, param->heapId);
    GFL_ArcToolFree(arc);

    arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEDEX_GRA, param->heapId);
    work->seasonPalette = CellActorSystem_LoadPlttRange(arc, 6, CELL_ACTOR_VRAM_MAIN, 0xa0, 0, 2, param->heapId);
    work->seasonChars = CellActorSystem_LoadChars(arc, 16, FALSE, CELL_ACTOR_VRAM_MAIN, param->heapId);
    work->seasonCellAnims = CellActorSystem_LoadCellAnims(arc, 30, 47, param->heapId);
    GFL_ArcToolFree(arc);

    arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEDEX_GRA, param->heapId);
    work->areaPalette = CellActorSystem_LoadPlttRange(arc, 5, CELL_ACTOR_VRAM_MAIN, 0xe0, 0, 1, param->heapId);
    work->areaChars = CellActorSystem_LoadChars(arc, 15, FALSE, CELL_ACTOR_VRAM_MAIN, param->heapId);
    work->areaCellAnims = CellActorSystem_LoadCellAnims(arc, 29, 46, param->heapId);
    GFL_ArcToolFree(arc);

    {
        u8 anims[ACTOR_COUNT] = { 1, 4, 2, 0, 6, 4, 5, 6 };
        u8 bgPriorities[ACTOR_COUNT] = { 2, 2, 2, 2, 0, 0, 0, 0 };
        u8 priorities[ACTOR_COUNT] = { 2, 1, 0, 3, 0, 0, 1, 2 };
        CellActorSetup setup;
        CellActorPosition pos;
        CellActorPosition buttonPosition;

        MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
        for (i = ACTOR_CURSOR; i < ACTOR_COUNT; i++) {
            work->actors[i] = CellActor_Create(work->unit2, work->mapChars, work->mapPalette, work->mapCellAnims,
                                               &setup, CELL_ACTOR_SURFACE_MAIN, param->heapId);
        }
        for (i = 0; i < ACTOR_CURSOR; i++) {
            work->actors[i] = CellActor_Create(work->unit2, work->seasonChars, work->seasonPalette,
                                               work->seasonCellAnims, &setup, CELL_ACTOR_SURFACE_MAIN, param->heapId);
        }
        for (i = 0; i < ACTOR_COUNT; i++) {
            CellActor_SetSequence(work->actors[i], anims[i]);
            CellActor_SetAutoAnim(work->actors[i], TRUE);
            CellActor_SetBgPriority(work->actors[i], bgPriorities[i]);
            CellActor_SetPriority(work->actors[i], priorities[i]);
            CellActor_SetVisible(work->actors[i], FALSE);
            CellActor_SetObjMode(work->actors[i], 1);
        }
        pos.x = 128;
        pos.y = 96;
        for (i = 0; i < ACTOR_CURSOR; i++) {
            CellActor_SetSurfacePosition(work->actors[i], &pos, CELL_ACTOR_SURFACE_MAIN);
        }
        buttonPosition.x = 132;
        buttonPosition.y = 176;
        CellActor_SetSurfacePosition(work->actors[ACTOR_BUTTON], &buttonPosition, CELL_ACTOR_SURFACE_MAIN);
    }
    work->arrow = ACTOR_NONE;
}

static void PokedexDetailMap_FreeActors(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                        PokedexDetailCommon *common) {
    u8 i;

    for (i = 0; i < ACTOR_COUNT; i++) {
        CellActor_Delete(work->actors[i]);
    }
    CellActorSystem_FreeCellAnims(work->areaCellAnims);
    CellActorSystem_FreeChars(work->areaChars);
    CellActorSystem_FreePltt(work->areaPalette);
    CellActorSystem_FreeCellAnims(work->seasonCellAnims);
    CellActorSystem_FreeChars(work->seasonChars);
    CellActorSystem_FreePltt(work->seasonPalette);
    CellActorSystem_FreeCellAnims(work->mapCellAnims);
    CellActorSystem_FreeChars(work->mapChars);
    CellActorSystem_FreePltt(work->mapPalette);
    CellActorUnit_Delete(work->unit2);
    CellActorRenderer_Delete(work->renderer);
}

static void PokedexDetailMap_CreateAreas(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                         PokedexDetailCommon *common) {
    CellActorSetup setup;
    u8 i;

    MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
    for (i = 0; i < TOWNMAP_PLACE_COUNT; i++) {
        setup.x = TownMapData_GetParam(work->townmap, i, TOWNMAP_PARAM_AREA_X);
        setup.y = TownMapData_GetParam(work->townmap, i, TOWNMAP_PARAM_AREA_Y);
        work->areas[i] = CellActor_Create(work->unit, work->areaChars, work->areaPalette, work->areaCellAnims, &setup,
                                          CELL_ACTOR_SURFACE_MAIN, param->heapId);
        CellActor_SetSequence(work->areas[i], TownMapData_GetParam(work->townmap, i, TOWNMAP_PARAM_AREA_ANIM));
        CellActor_SetAutoAnim(work->areas[i], TRUE);
        CellActor_SetBgPriority(work->areas[i], 2);
        CellActor_SetPriority(work->areas[i], 4);
        CellActor_SetVisible(work->areas[i], FALSE);
        CellActor_SetObjMode(work->areas[i], 1);
    }
}

static void PokedexDetailMap_FreeAreas(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                       PokedexDetailCommon *common) {
    u8 i;

    for (i = 0; i < TOWNMAP_PLACE_COUNT; i++) {
        CellActor_Delete(work->areas[i]);
    }
}

static inline BOOL PokedexDetailMap_IsPlaceHidden(GameData *gameData, u16 flag) {
    if (TownMap_CheckFlag(gameData, flag) == FALSE) {
        return TRUE;
    }
    return FALSE;
}

static void PokedexDetailMap_CreatePlaces(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                          PokedexDetailCommon *common) {
    GameData *gameData = PokedexDetailCommon_GetGameData(common);
    CellActorSetup setup;
    u8 i;

    for (i = 0; i < TOWNMAP_PLACE_COUNT; i++) {
        u16 flag = TownMapData_GetParam(work->townmap, i, TOWNMAP_PARAM_FLAG);

        if (flag != TOWNMAP_NO_FLAG) {
            if (PokedexDetailMap_IsPlaceHidden(gameData, flag)) {
                work->places[i].state = PLACE_HIDDEN;
                work->places[i].actor = NULL;
            } else {
                u16 type = TownMapData_GetParam(work->townmap, i, TOWNMAP_PARAM_TYPE);

                setup.x = TownMapData_GetParam(work->townmap, i, TOWNMAP_PARAM_X);
                setup.y = TownMapData_GetParam(work->townmap, i, TOWNMAP_PARAM_Y);
                setup.sequence = type == TOWNMAP_PLACE_TYPE_TOWN ? 14 : 16;
                setup.priority = 5;
                setup.bgPriority = 2;
                work->places[i].state = PLACE_SHOWN;
                work->places[i].actor =
                    CellActor_Create(work->unit2, work->mapChars, work->mapPalette, work->mapCellAnims, &setup,
                                     CELL_ACTOR_SURFACE_MAIN, param->heapId);
                CellActor_SetAutoAnim(work->places[i].actor, TRUE);
                CellActor_SetVisible(work->places[i].actor, TRUE);
                CellActor_SetObjMode(work->places[i].actor, 1);
            }
        } else {
            work->places[i].state = PLACE_NONE;
            work->places[i].actor = NULL;
        }
    }
}

static void PokedexDetailMap_FreePlaces(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                        PokedexDetailCommon *common) {
    u8 i;

    for (i = 0; i < TOWNMAP_PLACE_COUNT; i++) {
        if (work->places[i].state == PLACE_SHOWN) {
            CellActor_Delete(work->places[i].actor);
        }
    }
}

static void PokedexDetailMap_CreatePrintQueues(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                               PokedexDetailCommon *common) {
    u8 i;

    for (i = 0; i < WINDOW_COUNT; i++) {
        work->printQueues[i] = PrintQueue_CreateDefault(param->heapId);
        work->transferPending[i] = FALSE;
    }
}

static void PokedexDetailMap_FreePrintQueues(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                             PokedexDetailCommon *common) {
    u8 i;

    for (i = 0; i < WINDOW_COUNT; i++) {
        work->transferPending[i] = FALSE;
        PrintQueue_Clear(work->printQueues[i]);
        PrintQueue_Free(work->printQueues[i]);
    }
}

static void PokedexDetailMap_UpdatePrint(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                         PokedexDetailCommon *common) {
    u8 i;

    for (i = 0; i < WINDOW_COUNT; i++) {
        PrintQueue_Main(work->printQueues[i]);
        PokedexDetailMap_TransferWindow(param, work, common, i);
    }
}

// Loads a window once its text is printed
static void PokedexDetailMap_TransferWindow(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                            PokedexDetailCommon *common, u8 window) {
    if (work->transferPending[window] &&
        !PrintQueue_IsBitmapPending(work->printQueues[window], BmpWindow_GetBitmap(work->windows[window]))) {
        BmpWindow *bmpWindow = work->windows[window];

        BmpWindow_FlushChar(bmpWindow);
        BmpWindow_FlushMap(bmpWindow);
        GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(bmpWindow));
        work->transferPending[window] = FALSE;
    }
}

static void PokedexDetailMap_CreateWindows(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                           PokedexDetailCommon *common) {
    PokedexDetailWindowData bgWindows[2] = {
        { 6, 0, 0, 1, 1, 8, 0 },
        { 0, 0, 0, 1, 1, 0, 0 },
    };
    PokedexDetailWindowData windows[WINDOW_COUNT] = {
        { 6, 12, 21, 16, 3, 8, 0 }, { 6, 9, 25, 16, 2, 8, 0 },  { 0, 2, 0, 15, 2, 0, 0 },
        { 0, 8, 10, 16, 2, 0, 0 },  { 0, 10, 21, 16, 3, 0, 0 },
    };
    u8 i;

    GFL_G2DIOLoadNCLR(ARCID_FONT, 5, PALTYPE_SUB_BG, 0, 8 * 0x20, 0x20, param->heapId);
    GFL_G2DIOLoadNCLR(ARCID_FONT, 5, PALTYPE_MAIN_BG, 0, 0, 0x20, param->heapId);
    for (i = 0; i < 2; i++) {
        work->bgWindows[i] =
            BmpWindow_CreateDynamic(bgWindows[i].bg, bgWindows[i].x, bgWindows[i].y, bgWindows[i].width,
                                    bgWindows[i].height, bgWindows[i].palette, bgWindows[i].fromEnd);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->bgWindows[i]), 0);
        BmpWindow_FlushChar(work->bgWindows[i]);
    }
    for (i = 0; i < WINDOW_COUNT; i++) {
        work->windows[i] = BmpWindow_CreateDynamic(windows[i].bg, windows[i].x, windows[i].y, windows[i].width,
                                                   windows[i].height, windows[i].palette, windows[i].fromEnd);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[i]), 0);
        BmpWindow_FlushChar(work->windows[i]);
    }
    work->messageData[0] =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_POKEDEX_DETAIL, param->heapId);
    work->messageData[1] = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_PLACE_NAMES, param->heapId);
}

static void PokedexDetailMap_FreeWindows(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                         PokedexDetailCommon *common) {
    u8 i;

    for (i = 0; i < 2; i++) {
        GFL_MessageDataFree(work->messageData[i]);
    }
    for (i = 0; i < WINDOW_COUNT; i++) {
        work->transferPending[i] = FALSE;
        PrintQueue_Clear(work->printQueues[i]);
        BmpWindow_Free(work->windows[i]);
    }
    for (i = 0; i < 2; i++) {
        BmpWindow_Free(work->bgWindows[i]);
    }
}

static void PokedexDetailMap_LoadPanelBG(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                         PokedexDetailCommon *common) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEDEX_GRA, param->heapId);

    GFL_G2DIOLoadArcNCLR(arc, 2, PALTYPE_SUB_BG, 0, 0, 8 * 0x20, param->heapId);
    work->panelChars = GFL_BGSystemLoadArcNCGRDynamic(arc, 12, PANEL_BG, 0, FALSE, param->heapId);
    GFL_G2DIOLoadNSCRSync(arc, 39, PANEL_BG, 0, CHAR_POSITION(work->panelChars), 0, FALSE, param->heapId);
    GFL_ArcToolFree(arc);
}

static void PokedexDetailMap_FreePanelBG(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                         PokedexDetailCommon *common) {
    GFL_BGSystemFreeCharMemory(PANEL_BG, CHAR_POSITION(work->panelChars), CHAR_SIZE(work->panelChars));
}

static void PokedexDetailMap_UpdateSlide(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                         PokedexDetailCommon *common) {
    PokedexDetailMap_UpdateMainSlide(param, work, common);
    PokedexDetailMap_UpdateSubSlide(param, work, common);
}

// Slides the panel over the map and the Pokémon's icon up, and back
static void PokedexDetailMap_UpdateMainSlide(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                             PokedexDetailCommon *common) {
    switch (work->panelSlide) {
    case SLIDE_NONE:
        break;
    case SLIDE_IN:
        if (GFL_BGSystemGetBGOffsetY(PANEL_BG) >= 64) {
            GFL_BGSystemMoveBGRequest(PANEL_BG, BG_MOVE_SET_Y, 64);
            work->panelSlide = SLIDE_DONE;
        } else {
            GFL_BGSystemMoveBGRequest(PANEL_BG, BG_MOVE_DOWN, 8);
            GFL_BGSystemMoveBGRequest(6, BG_MOVE_DOWN, 8);
        }
        break;
    case SLIDE_DONE:
        break;
    case SLIDE_OUT:
        if (GFL_BGSystemGetBGOffsetY(PANEL_BG) <= 0) {
            GFL_BGSystemMoveBGRequest(PANEL_BG, BG_MOVE_SET_Y, 0);
            work->panelSlide = SLIDE_NONE;
        } else {
            GFL_BGSystemMoveBGRequest(PANEL_BG, BG_MOVE_UP, 8);
            GFL_BGSystemMoveBGRequest(6, BG_MOVE_UP, 8);
        }
        break;
    }

    if (work->icons[work->icon] != NULL) {
        CellActorPosition pos;

        switch (work->iconSlide) {
        case SLIDE_NONE:
            break;
        case SLIDE_IN:
            CellActor_GetSurfacePosition(work->icons[work->icon], &pos, CELL_ACTOR_SURFACE_SUB);
            if (pos.y <= 112) {
                pos.y = 112;
                work->iconSlide = SLIDE_DONE;
            } else {
                pos.y -= 8;
            }
            CellActor_SetSurfacePosition(work->icons[work->icon], &pos, CELL_ACTOR_SURFACE_SUB);
            break;
        case SLIDE_DONE:
            break;
        case SLIDE_OUT:
            CellActor_GetSurfacePosition(work->icons[work->icon], &pos, CELL_ACTOR_SURFACE_SUB);
            if (pos.y >= 176) {
                pos.y = 176;
                work->iconSlide = SLIDE_NONE;
            } else {
                pos.y += 8;
            }
            CellActor_SetSurfacePosition(work->icons[work->icon], &pos, CELL_ACTOR_SURFACE_SUB);
            break;
        }
    }
}

static void PokedexDetailMap_UpdateSubSlide(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                            PokedexDetailCommon *common) {
}

// Once the season arrow's pushed animation has played, shows both arrows again
static void PokedexDetailMap_UpdateArrow(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                         PokedexDetailCommon *common) {
    PokedexDetailTouchbar *touchbar = PokedexDetailCommon_GetTouchbar(common);
    u16 anim;
    u8 other;
    u16 otherAnim;

    if (work->arrow == ACTOR_SEASON_NEXT) {
        anim = 2;
        other = ACTOR_SEASON_PREVIOUS;
        otherAnim = 4;
    } else if (work->arrow == ACTOR_SEASON_PREVIOUS) {
        anim = 4;
        other = ACTOR_SEASON_NEXT;
        otherAnim = 2;
    }
    if (work->arrow != ACTOR_NONE && !CellActor_IsAnimActive(work->actors[work->arrow])) {
        CellActor_SetSequence(work->actors[work->arrow], anim);
        CellActor_SetAutoAnim(work->actors[other], TRUE);
        CellActor_SetSequence(work->actors[other], otherAnim);
        work->arrow = ACTOR_NONE;
        if (work->state == MAP_STATE_MAP || work->state == MAP_STATE_PLACE) {
            PokedexDetailTouchbar_SetActive(touchbar, TRUE);
        }
    }
}

static void PokedexDetailMap_LoadIconResources(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                               PokedexDetailCommon *common) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEICON, param->heapId);

    work->iconPalette =
        CellActorSystem_LoadPlttEx(arc, PokemonIcon_GetPaletteFile(), CELL_ACTOR_VRAM_SUB, 0, param->heapId);
    work->iconCellAnims =
        CellActorSystem_LoadCellAnims(arc, PokemonIcon_GetCellFile_Sub(), getOBJTileMapping_SubEng(), param->heapId);
    GFL_ArcToolFree(arc);
}

static void PokedexDetailMap_FreeIconResources(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                               PokedexDetailCommon *common) {
    CellActorSystem_FreeCellAnims(work->iconCellAnims);
    CellActorSystem_FreePltt(work->iconPalette);
}

static CellActor *PokedexDetailMap_CreateIcon(u32 *chars, u32 palette, u32 cellAnims, CellActorUnit *unit,
                                              HeapID heapId, u32 species, u32 form, u32 sex, BOOL egg, u8 x, u8 y) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEICON, heapId);
    CellActorSetup setup;
    CellActor *actor;

    setup.x = x;
    setup.y = y;
    setup.sequence = 1;
    setup.priority = 1;
    setup.bgPriority = 0;
    *chars = CellActorSystem_LoadChars(arc, PokemonParty_GetIconIndex(species, form, sex, egg), FALSE,
                                       CELL_ACTOR_VRAM_SUB, heapId);
    actor = CellActor_Create(unit, *chars, palette, cellAnims, &setup, CELL_ACTOR_SURFACE_SUB, heapId);
    CellActor_SetAutoAnim(actor, FALSE);
    CellActor_SetPalette(actor, PokemonIcon_GetPalette(species, form, sex, egg), 0);
    CellActor_SetObjMode(actor, 0);
    GFL_ArcToolFree(arc);
    return actor;
}

static void PokedexDetailMap_FreeIcon(u32 chars, CellActor *actor) {
    CellActor_Delete(actor);
    CellActorSystem_FreeChars(chars);
}

static u8 PokedexDetailMap_GetPlayerPlace(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                          PokedexDetailCommon *common) {
    GameData *gameData = PokedexDetailCommon_GetGameData(common);
    u16 zone = PlayerState_GetZoneID(GameData_GetPlayerState(gameData));
    u8 place = NO_PLACE;
    u16 found = TownMapData_GetPlaceByZone(work->townmap, TownMap_GetMapZone(gameData, zone));

    if (found != TOWNMAP_PLACE_NONE) {
        place = found;
    }
    return place;
}

static void PokedexDetailMap_InitPlayerMarker(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                              PokedexDetailCommon *common) {
    u8 place = PokedexDetailMap_GetPlayerPlace(param, work, common);

    if (place != NO_PLACE) {
        CellActorPosition pos;

        pos.x = TownMapData_GetParam(work->townmap, place, TOWNMAP_PARAM_X);
        pos.y = TownMapData_GetParam(work->townmap, place, TOWNMAP_PARAM_Y);
        CellActor_SetSurfacePosition(work->actors[ACTOR_PLAYER], &pos, CELL_ACTOR_SURFACE_MAIN);
    }
}

static void PokedexDetailMap_SetPlayerMarkerVisible(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                                    PokedexDetailCommon *common, BOOL visible) {
    if (visible) {
        if (PokedexDetailMap_GetPlayerPlace(param, work, common) != NO_PLACE) {
            CellActor_SetSequence(work->actors[ACTOR_PLAYER], 6);
            CellActor_SetVisible(work->actors[ACTOR_PLAYER], TRUE);
        }
    } else {
        CellActor_SetVisible(work->actors[ACTOR_PLAYER], FALSE);
    }
}

static BOOL PokedexDetailMap_IsPlayerMarkerVisible(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                                   PokedexDetailCommon *common) {
    return CellActor_IsVisible(work->actors[ACTOR_PLAYER]);
}

// Shows the cursor at the picked place, or at the player's, or else at the middle of the map
static void PokedexDetailMap_ResetCursor(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                         PokedexDetailCommon *common) {
    CellActorPosition pos = { 128, 96 };

    if (work->place == NO_PLACE) {
        work->place = PokedexDetailMap_GetPlayerPlace(param, work, common);
    }
    if (work->place != NO_PLACE) {
        pos.x = TownMapData_GetParam(work->townmap, work->place, TOWNMAP_PARAM_X);
        pos.y = TownMapData_GetParam(work->townmap, work->place, TOWNMAP_PARAM_Y);
    }
    CellActor_SetSurfacePosition(work->actors[ACTOR_CURSOR], &pos, CELL_ACTOR_SURFACE_MAIN);
    CellActor_SetVisible(work->actors[ACTOR_CURSOR], TRUE);
}

static void PokedexDetailMap_SelectPlayerPlace(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                               PokedexDetailCommon *common) {
    work->place = PokedexDetailMap_GetPlayerPlace(param, work, common);
    PokedexDetailMap_ResetCursor(param, work, common);
}

// The shown place whose capsule a touch at x, y hits, the nearest if several do, or NO_PLACE
static u8 PokedexDetailMap_FindTouchedPlace(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                            PokedexDetailCommon *common, u8 x, u8 y) {
    CalculationSphere sphere;
    VecFx32 center;
    CalculationCapsule capsule;
    VecFx32 start;
    VecFx32 end;
    CalculationHitResult result;
    fx32 minDistance;
    u8 place = NO_PLACE;
    u8 i;

    center.x = FX32_CONST(x);
    center.y = FX32_CONST(y);
    center.z = 0;
    CalculationSphere_Set(&sphere, &center, 0);
    for (i = 0; i < TOWNMAP_PLACE_COUNT; i++) {
        if (work->places[i].state != PLACE_HIDDEN) {
            start.x = FX32_CONST(TownMapData_GetParam(work->townmap, i, TOWNMAP_PARAM_HIT_START_X));
            start.y = FX32_CONST(TownMapData_GetParam(work->townmap, i, TOWNMAP_PARAM_HIT_START_Y));
            start.z = 0;
            end.x = FX32_CONST(TownMapData_GetParam(work->townmap, i, TOWNMAP_PARAM_HIT_END_X));
            end.y = FX32_CONST(TownMapData_GetParam(work->townmap, i, TOWNMAP_PARAM_HIT_END_Y));
            end.z = 0;
            CalculationCapsule_Set(&capsule, &start, &end,
                                   FX32_CONST(TownMapData_GetParam(work->townmap, i, TOWNMAP_PARAM_HIT_RADIUS)));
            if (CalculationCapsule_HitSphere(&capsule, &sphere, &result)) {
                if (place == NO_PLACE) {
                    minDistance = result.distance;
                    place = i;
                } else if (minDistance > result.distance) {
                    minDistance = result.distance;
                    place = i;
                }
            }
        }
    }
    return place;
}

// Whether a shown place's cursor point is within 12 pixels of x, y, and the square of the distance
static BOOL PokedexDetailMap_IsNearPlace(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                         PokedexDetailCommon *common, u8 place, u8 x, u8 y, u32 *distanceSq) {
    u16 placeX;
    u16 placeY;
    u32 distance;

    if (work->places[place].state == PLACE_HIDDEN) {
        return FALSE;
    }
    placeX = TownMapData_GetParam(work->townmap, place, TOWNMAP_PARAM_CURSOR_X);
    placeY = TownMapData_GetParam(work->townmap, place, TOWNMAP_PARAM_CURSOR_Y);
    distance = (placeX - x) * (placeX - x) + (placeY - y) * (placeY - y);
    if (distance < 12 * 12) {
        if (distanceSq != NULL) {
            *distanceSq = distance;
        }
        return TRUE;
    }
    return FALSE;
}

static u8 PokedexDetailMap_FindNearestPlace(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                            PokedexDetailCommon *common, u8 x, u8 y) {
    u8 place = NO_PLACE;
    u32 minDistance;
    u32 distance;
    u8 i;

    for (i = 0; i < TOWNMAP_PLACE_COUNT; i++) {
        if (PokedexDetailMap_IsNearPlace(param, work, common, i, x, y, &distance)) {
            if (place == NO_PLACE) {
                place = i;
                minDistance = distance;
            } else if (minDistance > distance) {
                place = i;
                minDistance = distance;
            }
        }
    }
    return place;
}

// On the map, A or a touch on it opens the panel to pick a place, and L and R or the arrows change the season. On the
// panel, B closes it, and the rest moves the cursor
static void PokedexDetailMap_HandleInput(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                         PokedexDetailCommon *common) {
    PokedexDetailTouchbar *touchbar = PokedexDetailCommon_GetTouchbar(common);
    PokemonDexSave *pokedex = GameData_GetPokedex(PokedexDetailCommon_GetGameData(common));

    if (!work->inputEnabled || work->arrow != ACTOR_NONE) {
        return;
    }
    if (PokedexDetailTouchbar_IsMapPlaceTriggered(touchbar) == TRUE) {
        // The touch bar opens the habitat list itself
        PokemonDex_IsHabitatListEnabled(pokedex);
        return;
    }

    switch (work->state) {
    case MAP_STATE_MAP: {
        BOOL handled = FALSE;
        BOOL open = FALSE;

        if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
            open = TRUE;
            handled = TRUE;
        } else if (work->bySeason) {
            if (GCTX_HIDGetTypedKeys() & PAD_BUTTON_R) {
                work->season++;
                if (work->season >= SEASON_COUNT) {
                    work->season = 0;
                }
                PokedexDetailMap_ChangeSeason(param, work, common, TRUE, FALSE);
                GFL_SoundSEPlay(SEQ_SE_SELECT3);
                handled = TRUE;
            } else if (GCTX_HIDGetTypedKeys() & PAD_BUTTON_L) {
                if (work->season == 0) {
                    work->season = SEASON_COUNT - 1;
                } else {
                    work->season--;
                }
                PokedexDetailMap_ChangeSeason(param, work, common, FALSE, FALSE);
                GFL_SoundSEPlay(SEQ_SE_SELECT3);
                handled = TRUE;
            }
        }
        if (handled) {
            GCTX_HIDSetUsingTouch(FALSE);
            if (open) {
                work->touched = FALSE;
            }
        }
        if (!handled) {
            u32 x;
            u32 y;

            if (GFL_HIDGetTouchPressedPoint(&x, &y)) {
                if (!work->bySeason) {
                    if (y < 168) {
                        open = TRUE;
                        handled = TRUE;
                    }
                } else if (x >= 136 && x < 160 && y < 16) {
                    work->season++;
                    if (work->season >= SEASON_COUNT) {
                        work->season = 0;
                    }
                    handled = TRUE;
                    PokedexDetailMap_ChangeSeason(param, work, common, TRUE, TRUE);
                    GFL_SoundSEPlay(SEQ_SE_SELECT3);
                } else if (x < 24 && y < 16) {
                    if (work->season == 0) {
                        work->season = SEASON_COUNT - 1;
                    } else {
                        work->season--;
                    }
                    handled = TRUE;
                    PokedexDetailMap_ChangeSeason(param, work, common, FALSE, TRUE);
                    GFL_SoundSEPlay(SEQ_SE_SELECT3);
                } else if ((x >= 160 || y >= 24) && y < 168) {
                    open = TRUE;
                    handled = TRUE;
                }
            }
            if (handled) {
                GCTX_HIDSetUsingTouch(TRUE);
                if (open) {
                    work->touched = TRUE;
                    work->touchX = x;
                    work->touchY = y;
                }
            }
        }
        if (open && (work->bySeason || work->found)) {
            PokedexDetailMap_SetState(param, work, common, MAP_STATE_OPEN_START);
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            PokedexDetailTouchbar_SetActive(touchbar, FALSE);
        }
        break;
    }
    case MAP_STATE_PLACE: {
        BOOL handled = FALSE;
        BOOL move = TRUE;

        if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
            work->inputEnabled = FALSE;
            handled = TRUE;
            move = FALSE;
        } else if (work->bySeason) {
            if (GCTX_HIDGetTypedKeys() & PAD_BUTTON_R) {
                work->season++;
                if (work->season >= SEASON_COUNT) {
                    work->season = 0;
                }
                move = FALSE;
                PokedexDetailMap_ChangeSeason(param, work, common, TRUE, FALSE);
                GFL_SoundSEPlay(SEQ_SE_SELECT3);
                handled = TRUE;
            } else if (GCTX_HIDGetTypedKeys() & PAD_BUTTON_L) {
                if (work->season == 0) {
                    work->season = SEASON_COUNT - 1;
                } else {
                    work->season--;
                }
                move = FALSE;
                PokedexDetailMap_ChangeSeason(param, work, common, FALSE, FALSE);
                GFL_SoundSEPlay(SEQ_SE_SELECT3);
                handled = TRUE;
            }
        }
        if (handled) {
            GCTX_HIDSetUsingTouch(FALSE);
        }
        if (!handled) {
            u32 x;
            u32 y;

            if (GFL_HIDGetTouchPressedPoint(&x, &y)) {
                if (work->bySeason == FALSE) {
                    if (y >= 168) {
                        move = FALSE;
                    }
                } else if (work->bySeason == TRUE) {
                    if (x >= 136 && x < 160 && y < 16) {
                        work->season++;
                        if (work->season >= SEASON_COUNT) {
                            work->season = 0;
                        }
                        handled = TRUE;
                        PokedexDetailMap_ChangeSeason(param, work, common, TRUE, TRUE);
                        GFL_SoundSEPlay(SEQ_SE_SELECT3);
                        move = FALSE;
                    } else if (x < 24 && y < 16) {
                        if (work->season == 0) {
                            work->season = SEASON_COUNT - 1;
                        } else {
                            work->season--;
                        }
                        handled = TRUE;
                        PokedexDetailMap_ChangeSeason(param, work, common, FALSE, TRUE);
                        move = FALSE;
                        GFL_SoundSEPlay(SEQ_SE_SELECT3);
                    } else if (x < 160 && y < 24) {
                        move = FALSE;
                    } else if (y >= 168) {
                        move = FALSE;
                    }
                }
            }
            if (handled) {
                GCTX_HIDSetUsingTouch(TRUE);
            }
        }
        if (move) {
            PokedexDetailMap_MoveCursor(param, work, common);
        }
        break;
    }
    }
}

// The D-pad moves the cursor, drawn to the nearest place and snapping onto it, and a touch picks the place touched,
// which a second touch confirms
static void PokedexDetailMap_MoveCursor(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                        PokedexDetailCommon *common) {
    u32 x;
    u32 y;

    if (!work->found) {
        return;
    }
    if (!GCTX_HIDIsUsingTouch()) {
        if (GFL_HIDGetTouchPressedPoint(&x, &y)) {
            GCTX_HIDSetUsingTouch(TRUE);
            CellActor_SetVisible(work->actors[ACTOR_CURSOR], FALSE);
        }
    } else if (GCTX_HIDGetPressedKeys()) {
        GCTX_HIDSetUsingTouch(FALSE);
        PokedexDetailMap_ResetCursor(param, work, common);
        PokedexDetailMap_PrintPlace(param, work, common);
        PokedexDetailMap_UpdateKinds(param, work, common);
        return;
    }

    if (!GCTX_HIDIsUsingTouch()) {
        u8 previousPlace = work->place;
        BOOL moved = FALSE;
        BOOL nearFound = FALSE;
        BOOL snap = FALSE;
        VecFx32 dir = { 0, 0, 0 };
        VecFx32 toPlace = { 0, 0, 0 };
        VecFx32 placeVec;
        VecFx32 cursorVec;
        CellActorPosition cursorPos;
        CellActorPosition placePosition;
        u8 nearPlace;
        u32 held;

        CellActor_GetSurfacePosition(work->actors[ACTOR_CURSOR], &cursorPos, CELL_ACTOR_SURFACE_MAIN);
        held = GCTX_HIDGetHeldKeys();
        if ((held & PAD_KEY_RIGHT) || (held & PAD_KEY_LEFT) || (held & PAD_KEY_UP) || (held & PAD_KEY_DOWN)) {
            moved = TRUE;
            if (held & PAD_KEY_RIGHT) {
                dir.x += FX32_ONE;
            }
            if (held & PAD_KEY_LEFT) {
                dir.x -= FX32_ONE;
            }
            if (held & PAD_KEY_UP) {
                dir.y -= FX32_ONE;
            }
            if (held & PAD_KEY_DOWN) {
                dir.y += FX32_ONE;
            }
        }
        nearPlace = PokedexDetailMap_FindNearestPlace(param, work, common, cursorPos.x, cursorPos.y);
        if (nearPlace != NO_PLACE) {
            nearFound = TRUE;
            placePosition.x = TownMapData_GetParam(work->townmap, nearPlace, TOWNMAP_PARAM_CURSOR_X);
            placePosition.y = TownMapData_GetParam(work->townmap, nearPlace, TOWNMAP_PARAM_CURSOR_Y);
            placeVec.x = FX32_CONST(placePosition.x);
            placeVec.y = FX32_CONST(placePosition.y);
            placeVec.z = 0;
            cursorVec.x = FX32_CONST(cursorPos.x);
            cursorVec.y = FX32_CONST(cursorPos.y);
            cursorVec.z = 0;
            VEC_Subtract(&placeVec, &cursorVec, &toPlace);
            if (VEC_Mag(&toPlace) < FX32_CONST(1.732f)) {
                snap = TRUE;
            }
            if (VEC_Mag(&toPlace) > FX32_ONE) {
                VEC_Normalize(&toPlace, &toPlace);
                vecfx_mul(&toPlace, FX32_ONE, &toPlace);
            }
        }
        if (!moved && !nearFound) {
            return;
        }
        if (!moved && nearFound && snap) {
            cursorPos = placePosition;
        } else {
            fx32 dx;
            fx32 dy;

            VEC_Normalize(&dir, &dir);
            dx = toPlace.x + dir.x * 3;
            dy = toPlace.y + dir.y * 3;
            if (dx > 0 && dx < FX32_ONE) {
                dx = FX32_ONE;
            } else if (dx > -FX32_ONE && dx < 0) {
                dx = -FX32_ONE;
            }
            if (dy > 0 && dy < FX32_ONE) {
                dy = FX32_ONE;
            } else if (dy > -FX32_ONE && dy < 0) {
                dy = -FX32_ONE;
            }
            cursorPos.x += (s16)(dx >> FX32_SHIFT);
            cursorPos.y += (s16)(dy >> FX32_SHIFT);
        }
        cursorPos.x = MATH_CLAMP(cursorPos.x, 0, 248);
        cursorPos.y = MATH_CLAMP(cursorPos.y, 8, 168);
        CellActor_SetSurfacePosition(work->actors[ACTOR_CURSOR], &cursorPos, CELL_ACTOR_SURFACE_MAIN);
        work->place = PokedexDetailMap_FindTouchedPlace(param, work, common, cursorPos.x, cursorPos.y);
        if (work->place != previousPlace) {
            PokedexDetailMap_PrintPlace(param, work, common);
            PokedexDetailMap_UpdateKinds(param, work, common);
            if (work->place != NO_PLACE) {
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
            }
        }
    } else if (GFL_HIDGetTouchPressedPoint(&x, &y)) {
        u8 previousPlace = work->place;

        work->place = PokedexDetailMap_FindTouchedPlace(param, work, common, x, y);
        PokedexDetailMap_PrintPlace(param, work, common);
        PokedexDetailMap_UpdateKinds(param, work, common);
        if (previousPlace == work->place) {
            PokedexDetailTouchbar_PushMapPlace(PokedexDetailCommon_GetTouchbar(common));
            return;
        }
        if (work->place != NO_PLACE) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        }
    }
}

// Picks the kind of habitat for the habitat list of the picked place, and returns whether it has one the player can
// see there
static BOOL PokedexDetailMap_SetHabitatKind(PokedexDetailMapWork *work, PokedexDetailCommon *common) {
    // BUG: With no place picked, this reads past placeOrder. The value is not used then
#ifdef BUGFIX
    u8 order = work->place != NO_PLACE ? work->placeOrder[work->place] : 0;
#else
    u8 order = work->placeOrder[work->place];
#endif

    if (work->found == TRUE && work->place != NO_PLACE) {
        int season = work->bySeason == FALSE ? 0 : work->season;
        u8 kinds = work->habitat->seasons[season].places[order];

        if (kinds != 0 && PokedexDetailMap_IsPlaceListed(work, common) == TRUE) {
            GameData *gameData = PokedexDetailCommon_GetGameData(common);
            PokedexHabitatSave *habitatList = SaveControl_GetPokedexHabitatSave(GameData_GetSaveControl(gameData));
            EventWork *eventWork = GameData_GetEventWork(gameData);

            if (kinds & HABITAT_LAND) {
                PokedexHabitatSave_SetType(habitatList, 0);
                return TRUE;
            }
            if ((kinds & HABITAT_WATER) && EventWork_FlagGet(eventWork, FLAG_HABITAT_WATER) == TRUE) {
                PokedexHabitatSave_SetType(habitatList, 1);
                return TRUE;
            }
            if ((kinds & HABITAT_FISHING) && EventWork_FlagGet(eventWork, FLAG_HABITAT_FISHING) == TRUE) {
                PokedexHabitatSave_SetType(habitatList, 2);
                return TRUE;
            }
        }
    }
    return FALSE;
}

static void PokedexDetailMap_UpdateState(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                         PokedexDetailCommon *common) {
    switch (work->state) {
    case MAP_STATE_MAP:
        break;
    case MAP_STATE_OPEN_START:
        PokedexDetailMap_SetState(param, work, common, MAP_STATE_OPEN);
        break;
    case MAP_STATE_OPEN:
        PokedexDetailMap_SetState(param, work, common, MAP_STATE_PLACE);
        break;
    case MAP_STATE_CHANGE:
        switch (work->step) {
        case MAP_STEP_HIDE:
            PokedexDetailMap_HideHabitat(param, work, common);
            work->step = MAP_STEP_REQUEST;
            break;
        case MAP_STEP_REQUEST:
            PokedexDetailMap_RequestHabitatBlend(param, work, common);
            work->step = MAP_STEP_FINISH;
            break;
        case MAP_STEP_FINISH:
            PokedexDetailMap_ShowAreas(param, work, common);
            work->step = MAP_STEP_NONE;
            PokedexDetailMap_SetState(param, work, common, MAP_STATE_MAP);
            break;
        }
        break;
    case MAP_STATE_EXIT:
        switch (work->step) {
        case MAP_STEP_HIDE:
            PokedexDetailMap_HideAreas(param, work, common);
            work->step = MAP_STEP_REQUEST;
            break;
        case MAP_STEP_REQUEST:
            PokedexDetailMap_RequestReset(param, work, common);
            work->step = MAP_STEP_FINISH;
            break;
        case MAP_STEP_FINISH:
            PokedexDetailMap_FinishExit(param, work, common);
            work->step = MAP_STEP_NONE;
            break;
        }
        break;
    case MAP_STATE_PLACE:
        break;
    case MAP_STATE_CLOSE_START:
        PokedexDetailMap_SetState(param, work, common, MAP_STATE_CLOSE);
        break;
    case MAP_STATE_CLOSE:
        PokedexDetailMap_SetState(param, work, common, MAP_STATE_MAP);
        break;
    case MAP_STATE_PLACE_CHANGE:
        switch (work->step) {
        case MAP_STEP_HIDE:
            PokedexDetailMap_HideHabitat(param, work, common);
            work->step = MAP_STEP_REQUEST;
            break;
        case MAP_STEP_REQUEST:
            PokedexDetailMap_RequestHabitatBlend(param, work, common);
            work->step = MAP_STEP_FINISH;
            break;
        case MAP_STEP_FINISH:
            PokedexDetailMap_ShowAreas(param, work, common);
            work->step = MAP_STEP_NONE;
            PokedexDetailMap_SetState(param, work, common, MAP_STATE_PLACE);
            break;
        }
        break;
    }
}

static void PokedexDetailMap_SetState(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                      PokedexDetailCommon *common, int state) {
    PokedexDetailTouchbar *touchbar = PokedexDetailCommon_GetTouchbar(common);

    switch (work->state) {
    case MAP_STATE_MAP:
        if (state == MAP_STATE_OPEN_START) {
        } else if (state == MAP_STATE_CHANGE) {
            work->step = MAP_STEP_HIDE;
        } else if (state == MAP_STATE_EXIT) {
            work->step = MAP_STEP_HIDE;
        }
        break;
    case MAP_STATE_OPEN_START:
        if (state == MAP_STATE_OPEN) {
            PokedexDetailTouchbar_SetVisibleAll(touchbar, FALSE);
        }
        break;
    case MAP_STATE_OPEN:
        if (state == MAP_STATE_PLACE) {
            work->panelSlide = SLIDE_IN;
            work->iconSlide = SLIDE_IN;
            if (work->found == TRUE) {
                if (!work->touched) {
                    PokedexDetailMap_SelectPlayerPlace(param, work, common);
                } else {
                    work->place = PokedexDetailMap_FindTouchedPlace(param, work, common, work->touchX, work->touchY);
                    if (work->place != NO_PLACE) {
                        CellActor_SetVisible(work->actors[ACTOR_PLACE], TRUE);
                    }
                }
                PokedexDetailMap_PrintPlace(param, work, common);
                PokedexDetailMap_UpdateKinds(param, work, common);
            }
            PokedexDetailTouchbar_SetType(touchbar, POKEDEX_DETAIL_TOUCHBAR_MAP, POKEDEX_DETAIL_PAGE_MAP - 1,
                                          PokedexDetailCommon_GetCount(common) > 1 ? TRUE : FALSE);
            work->place = NO_PLACE;
            PokedexDetailMap_UpdateButton(param, work, common, TRUE);
        }
        break;
    case MAP_STATE_CHANGE:
        if (state == MAP_STATE_MAP) {
            if (work->arrowPushed) {
                work->arrowLoaded = TRUE;
                if (work->arrowDone) {
                    work->arrowPushed = FALSE;
                    PokedexDetailTouchbar_Unlock(touchbar);
                }
            }
            if (work->arrow == ACTOR_NONE && work->active) {
                PokedexDetailTouchbar_SetActive(touchbar, TRUE);
            }
        }
        break;
    case MAP_STATE_EXIT:
        break;
    case MAP_STATE_PLACE:
        if (state == MAP_STATE_CLOSE_START) {
        } else if (state == MAP_STATE_PLACE_CHANGE) {
            work->step = MAP_STEP_HIDE;
        }
        break;
    case MAP_STATE_CLOSE_START:
        if (state == MAP_STATE_CLOSE) {
            PokedexDetailTouchbar_SetVisibleAll(touchbar, FALSE);
            PokedexDetailMap_UpdateButton(param, work, common, FALSE);
            PokedexDetailMap_ClearButton(work);
        }
        break;
    case MAP_STATE_CLOSE:
        if (state == MAP_STATE_MAP) {
            BOOL showArrows;

            work->iconSlide = SLIDE_OUT;
            work->panelSlide = SLIDE_OUT;
            CellActor_SetVisible(work->actors[ACTOR_CURSOR], FALSE);
            CellActor_SetVisible(work->actors[ACTOR_PLACE], FALSE);
            showArrows = FALSE;
            if (PokedexDetailCommon_GetCount(common) > 1) {
                showArrows = TRUE;
            }
            PokedexDetailTouchbar_SetType(touchbar, POKEDEX_DETAIL_TOUCHBAR_GENERAL, POKEDEX_DETAIL_PAGE_MAP - 1,
                                          showArrows);
            PokedexDetailTouchbar_SetCheck(
                touchbar, GameData_IsShortcutRegistered(PokedexDetailCommon_GetGameData(common), SHORTCUT_POKEDEX_MAP));
        }
        break;
    case MAP_STATE_PLACE_CHANGE:
        if (state == MAP_STATE_PLACE) {
            PokedexDetailTouchbar_Unlock(touchbar);
            if (work->arrow == ACTOR_NONE && work->active) {
                PokedexDetailTouchbar_SetActive(touchbar, TRUE);
            }
        }
        break;
    }
    work->state = state;
}

// Shows the Pokémon the list is at: its icon slides in on the sub screen, with its name
static void PokedexDetailMap_LoadPokemon(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                         PokedexDetailCommon *common) {
    BOOL wasBySeason = work->bySeason;
    u16 species = PokedexDetailCommon_GetSpecies(common);
    WordSet *wordSet;
    StringBuf *format;
    StringBuf *name;
    u32 sex;
    u32 rare;
    u32 form;

    PokedexDetailMap_FreeHabitat(work->habitat);
    work->habitat = PokedexDetailMap_LoadHabitat(species, param->heapId, work->habitatArc);
    work->bySeason = work->habitat->allYear == FALSE ? TRUE : FALSE;
    if (!work->bySeason) {
        work->found = work->habitat->seasons[0].none == FALSE ? TRUE : FALSE;
    } else {
        work->found = work->habitat->seasons[work->season].none == FALSE ? TRUE : FALSE;
    }

    if (work->icons[work->icon] != NULL) {
        CellActor_SetVisible(work->icons[work->icon], FALSE);
    }
    work->icon = (work->icon + 1) % 2;
    if (work->icons[work->icon] != NULL) {
        // The same release as the exit's, as if from a helper
        if (work->icons[work->icon] != NULL) {
            PokedexDetailMap_FreeIcon(work->iconChars[work->icon], work->icons[work->icon]);
        }
        work->icons[work->icon] = NULL;
    }
    PokemonDex_GetShownSexRareForm(GameData_GetPokedex(PokedexDetailCommon_GetGameData(common)), species, &sex, &rare,
                                   &form, param->heapId);
    work->icons[work->icon] =
        PokedexDetailMap_CreateIcon(&work->iconChars[work->icon], work->iconPalette, work->iconCellAnims, work->unit,
                                    param->heapId, species, form, sex, FALSE, 56, 176);

    work->transferPending[WINDOW_NAME] = FALSE;
    PrintQueue_Clear(work->printQueues[WINDOW_NAME]);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[WINDOW_NAME]), 0);
    wordSet = GFL_WordSetSystemCreateDefault(param->heapId);
    format = GFL_MessageDataLoadStringBufferNew(work->messageData[0], PokedexDetail_Text_SArea);
    name = GFL_StringBufCreate(64, param->heapId);
    WordSet_LoadSpeciesName(wordSet, 0, species);
    GFL_WordSetFormatStringBuffer(wordSet, name, format);
    GFL_StringBufFree(format);
    GFL_WordSetSystemFree(wordSet);
    PrintQueue_PrintColor(work->printQueues[WINDOW_NAME], BmpWindow_GetBitmap(work->windows[WINDOW_NAME]), 0, 5, name,
                          work->font, PRINT_COLOR(15, 2, 0));
    GFL_StringBufFree(name);
    work->transferPending[WINDOW_NAME] = TRUE;
    PokedexDetailMap_TransferWindow(param, work, common, WINDOW_NAME);

    if (!work->bySeason) {
        if (wasBySeason == TRUE) {
            work->transferPending[WINDOW_SEASON] = FALSE;
            PrintQueue_Clear(work->printQueues[WINDOW_SEASON]);
            GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[WINDOW_SEASON]), 0);
            BmpWindow_FlushChar(work->windows[WINDOW_SEASON]);
            CellActor_SetVisible(work->actors[ACTOR_SEASON], FALSE);
            CellActor_SetVisible(work->actors[ACTOR_SEASON_NEXT], FALSE);
            CellActor_SetVisible(work->actors[ACTOR_SEASON_PREVIOUS], FALSE);
        }
    } else if (wasBySeason == FALSE) {
        PokedexDetailMap_PrintSeason(param, work, common);
        CellActor_SetVisible(work->actors[ACTOR_SEASON], TRUE);
        CellActor_SetSequence(work->actors[ACTOR_SEASON_NEXT], 2);
        CellActor_SetVisible(work->actors[ACTOR_SEASON_NEXT], TRUE);
        CellActor_SetSequence(work->actors[ACTOR_SEASON_PREVIOUS], 4);
        CellActor_SetVisible(work->actors[ACTOR_SEASON_PREVIOUS], TRUE);
    }
}

static void PokedexDetailMap_ShowHabitat(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                         PokedexDetailCommon *common) {
    PokedexDetailMap_StartChange(param, work, common);
    PokedexDetailMap_UpdateKinds(param, work, common);
}

static void PokedexDetailMap_StartExit(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                       PokedexDetailCommon *common) {
    PokedexDetailMap_SetState(param, work, common, MAP_STATE_EXIT);
}

// Prints the picked place's name, and marks it on the map
static void PokedexDetailMap_PrintPlace(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                        PokedexDetailCommon *common) {
    work->transferPending[WINDOW_PLACE] = FALSE;
    PrintQueue_Clear(work->printQueues[WINDOW_PLACE]);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[WINDOW_PLACE]), 0);
    if (work->place != NO_PLACE) {
        StringBuf *stringBuffer = GFL_MessageDataLoadStringBufferNew(
            work->messageData[1],
            ZoneData_GetPlaceNameID(TownMapData_GetParam(work->townmap, work->place, TOWNMAP_PARAM_ZONE)));
        CellActorPosition pos;

        PrintQueue_PrintColor(work->printQueues[WINDOW_PLACE], BmpWindow_GetBitmap(work->windows[WINDOW_PLACE]), 0, 1,
                              stringBuffer, work->font, PRINT_COLOR(15, 2, 0));
        GFL_StringBufFree(stringBuffer);
        work->transferPending[WINDOW_PLACE] = TRUE;
        PokedexDetailMap_TransferWindow(param, work, common, WINDOW_PLACE);
        pos.x = TownMapData_GetParam(work->townmap, work->place, TOWNMAP_PARAM_X);
        pos.y = TownMapData_GetParam(work->townmap, work->place, TOWNMAP_PARAM_Y);
        CellActor_SetSequence(work->actors[ACTOR_PLACE], 5);
        CellActor_SetSurfacePosition(work->actors[ACTOR_PLACE], &pos, CELL_ACTOR_SURFACE_MAIN);
        CellActor_SetVisible(work->actors[ACTOR_PLACE], TRUE);
    } else {
        BmpWindow_FlushChar(work->windows[WINDOW_PLACE]);
        CellActor_SetVisible(work->actors[ACTOR_PLACE], FALSE);
    }
}

static void PokedexDetailMap_ChangeSeason(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                          PokedexDetailCommon *common, BOOL next, BOOL touch) {
    PokedexDetailTouchbar *touchbar = PokedexDetailCommon_GetTouchbar(common);
    u16 anim;
    u8 other;

    if (!work->bySeason) {
        work->found = work->habitat->seasons[0].none == FALSE ? TRUE : FALSE;
    } else {
        work->found = work->habitat->seasons[work->season].none == FALSE ? TRUE : FALSE;
    }
    work->transferPending[WINDOW_SEASON] = FALSE;
    PrintQueue_Clear(work->printQueues[WINDOW_SEASON]);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[WINDOW_SEASON]), 0);
    PokedexDetailMap_PrintSeason(param, work, common);
    if (next) {
        work->arrow = ACTOR_SEASON_NEXT;
        anim = 3;
        other = ACTOR_SEASON_PREVIOUS;
    } else {
        work->arrow = ACTOR_SEASON_PREVIOUS;
        anim = 5;
        other = ACTOR_SEASON_NEXT;
    }
    CellActor_SetSequence(work->actors[work->arrow], anim);
    CellActor_SetAutoAnim(work->actors[other], FALSE);
    CellActor_SetAnimTime(work->actors[other], 0);
    PokedexDetailTouchbar_SetActive(touchbar, FALSE);
    if (touch == TRUE) {
        CellActor_SetVisible(work->actors[ACTOR_CURSOR], FALSE);
    } else if (work->state == MAP_STATE_PLACE && work->found == TRUE) {
        PokedexDetailMap_ResetCursor(param, work, common);
        PokedexDetailMap_PrintPlace(param, work, common);
    }
    PokedexDetailMap_StartChange(param, work, common);
    PokedexDetailMap_UpdateKinds(param, work, common);
}

static PokedexHabitat *PokedexDetailMap_LoadHabitat(u16 species, HeapID heapId, ArcTool *arc) {
    u32 size;

    return GFL_ArcToolReadHeapNewLZGetLen(arc, species - 1, FALSE, heapId, &size);
}

static void PokedexDetailMap_FreeHabitat(PokedexHabitat *habitat) {
    if (habitat != NULL) {
        GFL_HeapFree(habitat);
    }
}

static void PokedexDetailMap_PrintSeason(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                         PokedexDetailCommon *common) {
    StringBuf *stringBuffer =
        GFL_MessageDataLoadStringBufferNew(work->messageData[0], PokedexDetail_Text_Spring + work->season);
    u16 width = GFL_FontGetBlockWidth(stringBuffer, work->font, 0);
    int windowWidth = GFL_BitmapGetWidth(BmpWindow_GetBitmap(work->windows[WINDOW_SEASON]));
    u16 x = (windowWidth - width) / 2;

    PrintQueue_PrintColor(work->printQueues[WINDOW_SEASON], BmpWindow_GetBitmap(work->windows[WINDOW_SEASON]), x, 1,
                          stringBuffer, work->font, PRINT_COLOR(15, 2, 0));
    GFL_StringBufFree(stringBuffer);
    work->transferPending[WINDOW_SEASON] = TRUE;
    PokedexDetailMap_TransferWindow(param, work, common, WINDOW_SEASON);
}

static void PokedexDetailMap_StartChange(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                         PokedexDetailCommon *common) {
    if (work->state == MAP_STATE_MAP) {
        PokedexDetailMap_SetState(param, work, common, MAP_STATE_CHANGE);
    } else if (work->state == MAP_STATE_PLACE) {
        PokedexDetailMap_SetState(param, work, common, MAP_STATE_PLACE_CHANGE);
    }
}

static void PokedexDetailMap_HideHabitat(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                         PokedexDetailCommon *common) {
    u8 i;

    if (CellActor_IsVisible(work->actors[ACTOR_AREA_UNKNOWN])) {
        if (work->found == TRUE) {
            work->transferPending[WINDOW_AREA_UNKNOWN] = FALSE;
            PrintQueue_Clear(work->printQueues[WINDOW_AREA_UNKNOWN]);
            GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[WINDOW_AREA_UNKNOWN]), 0);
            BmpWindow_FlushChar(work->windows[WINDOW_AREA_UNKNOWN]);
            CellActor_SetVisible(work->actors[ACTOR_AREA_UNKNOWN], FALSE);
        }
    } else {
        for (i = 0; i < TOWNMAP_PLACE_COUNT; i++) {
            CellActor_SetVisible(work->areas[i], FALSE);
        }
        if (work->found == FALSE) {
            PokedexDetailMap_SetPlayerMarkerVisible(param, work, common, FALSE);
            work->place = NO_PLACE;
            CellActor_SetVisible(work->actors[ACTOR_CURSOR], FALSE);
            CellActor_SetVisible(work->actors[ACTOR_PLACE], FALSE);
            PokedexDetailMap_PrintPlace(param, work, common);
            PokedexDetailMap_UpdateKinds(param, work, common);
        }
    }
}

static void PokedexDetailMap_RequestHabitatBlend(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                                 PokedexDetailCommon *common) {
    if (!CellActor_IsVisible(work->actors[ACTOR_AREA_UNKNOWN])) {
        if (work->found == FALSE) {
            work->vblankRequest = VBLANK_DIM;
        } else {
            work->vblankRequest = VBLANK_HIGHLIGHT;
        }
    }
}

static void PokedexDetailMap_ShowAreas(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                       PokedexDetailCommon *common) {
    BOOL unknownShown = CellActor_IsVisible(work->actors[ACTOR_AREA_UNKNOWN]);

    if (work->found == FALSE) {
        if (!unknownShown) {
            StringBuf *stringBuffer =
                GFL_MessageDataLoadStringBufferNew(work->messageData[0], PokedexDetail_Text_AreaUnknown);
            u16 width = GFL_FontGetBlockWidth(stringBuffer, work->font, 0);
            int windowWidth = GFL_BitmapGetWidth(BmpWindow_GetBitmap(work->windows[WINDOW_AREA_UNKNOWN]));
            u16 x = (windowWidth - width) / 2;

            PrintQueue_PrintColor(work->printQueues[WINDOW_AREA_UNKNOWN],
                                  BmpWindow_GetBitmap(work->windows[WINDOW_AREA_UNKNOWN]), x, 1, stringBuffer,
                                  work->font, PRINT_COLOR(15, 2, 0));
            GFL_StringBufFree(stringBuffer);
            work->transferPending[WINDOW_AREA_UNKNOWN] = TRUE;
            PokedexDetailMap_TransferWindow(param, work, common, WINDOW_AREA_UNKNOWN);
            CellActor_SetVisible(work->actors[ACTOR_AREA_UNKNOWN], TRUE);
        }
    } else {
        u8 season = work->bySeason == FALSE ? 0 : work->season;
        u8 i;

        for (i = 0; i < TOWNMAP_PLACE_COUNT; i++) {
            if (work->habitat->seasons[season].places[work->placeOrder[i]] != 0 &&
                work->places[i].state != PLACE_HIDDEN) {
                CellActor_SetVisible(work->areas[i], TRUE);
            }
        }
        if (!PokedexDetailMap_IsPlayerMarkerVisible(param, work, common)) {
            PokedexDetailMap_SetPlayerMarkerVisible(param, work, common, TRUE);
        }
    }
}

static void PokedexDetailMap_PrintButton(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                         PokedexDetailCommon *common, BOOL active) {
    StringBuf *stringBuffer = GFL_MessageDataLoadStringBufferNew(work->messageData[0], PokedexDetail_Text_ViewDetails);

    if (active == TRUE) {
        PrintQueue_PrintColor(work->printQueues[WINDOW_BUTTON], BmpWindow_GetBitmap(work->windows[WINDOW_BUTTON]), 0, 5,
                              stringBuffer, work->font, PRINT_COLOR(15, 2, 0));
    } else {
        PrintQueue_PrintColor(work->printQueues[WINDOW_BUTTON], BmpWindow_GetBitmap(work->windows[WINDOW_BUTTON]), 0, 5,
                              stringBuffer, work->font, PRINT_COLOR(2, 1, 0));
    }
    GFL_StringBufFree(stringBuffer);
    work->transferPending[WINDOW_BUTTON] = TRUE;
    PokedexDetailMap_TransferWindow(param, work, common, WINDOW_BUTTON);
}

static void PokedexDetailMap_ClearButton(PokedexDetailMapWork *work) {
    PrintQueue_Clear(work->printQueues[WINDOW_BUTTON]);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[WINDOW_BUTTON]), 0);
    BmpWindow_FlushChar(work->windows[WINDOW_BUTTON]);
    work->transferPending[WINDOW_BUTTON] = TRUE;
}

static void PokedexDetailMap_HideAreas(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                       PokedexDetailCommon *common) {
    u8 i;

    if (CellActor_IsVisible(work->actors[ACTOR_AREA_UNKNOWN])) {
        work->transferPending[WINDOW_AREA_UNKNOWN] = FALSE;
        PrintQueue_Clear(work->printQueues[WINDOW_AREA_UNKNOWN]);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[WINDOW_AREA_UNKNOWN]), 0);
        BmpWindow_FlushChar(work->windows[WINDOW_AREA_UNKNOWN]);
        CellActor_SetVisible(work->actors[ACTOR_AREA_UNKNOWN], FALSE);
    } else {
        for (i = 0; i < TOWNMAP_PLACE_COUNT; i++) {
            CellActor_SetVisible(work->areas[i], FALSE);
        }
    }
}

static void PokedexDetailMap_RequestReset(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                          PokedexDetailCommon *common) {
    work->vblankRequest = VBLANK_RESET;
}

static void PokedexDetailMap_FinishExit(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                        PokedexDetailCommon *common) {
}

// Lights the panel's icons of the kinds of habitat at the picked place
static void PokedexDetailMap_UpdateKinds(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                         PokedexDetailCommon *common) {
    u8 kinds[HABITAT_KIND_COUNT] = { FALSE, FALSE, FALSE };
    u8 i;

    if (work->found == TRUE && work->place != NO_PLACE) {
        u8 season = work->bySeason ? work->season : 0;
        u8 order = work->placeOrder[work->place];

        if (work->habitat->seasons[season].places[order] & HABITAT_LAND) {
            kinds[0] = TRUE;
        }
        if (work->habitat->seasons[season].places[order] & HABITAT_WATER) {
            kinds[1] = TRUE;
        }
        if (work->habitat->seasons[season].places[order] & HABITAT_FISHING) {
            kinds[2] = TRUE;
        }
    }
    for (i = 0; i < HABITAT_KIND_COUNT; i++) {
        GFL_BGSystemSetScriptPaletteNumber(PANEL_BG, sPokedexDetailMapKindRects[i][0], sPokedexDetailMapKindRects[i][1],
                                           sPokedexDetailMapKindRects[i][2], sPokedexDetailMapKindRects[i][3],
                                           sPokedexDetailMapKindPalettes[i][kinds[i]]);
    }
    if (work->state == MAP_STATE_PLACE || work->state == MAP_STATE_PLACE_CHANGE) {
        PokedexDetailMap_UpdateButton(param, work, common, TRUE);
    }
    GFL_BGSystemQueueScriptLoad(PANEL_BG);
}

// Darkens the map when the Pokémon lives nowhere
static void PokedexDetailMap_SetDimBlend(PokedexDetailMapWork *work) {
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, 0, ALL_PLANES, 12, 4);
}

static void PokedexDetailMap_ResetBlend(PokedexDetailMapWork *work) {
    PokedexDetailBlend_InitPlanes(work->blendMain);
}

// Two windows over the map, out of which the blend's glow applies
static void PokedexDetailMap_SetHighlight(PokedexDetailMapWork *work) {
    GX_SetVisibleWnd(GX_WNDMASK_W0 | GX_WNDMASK_W1);
    G2_SetWnd0Position(0, 0, 160, 168);
    G2_SetWnd1Position(160, 0, 0, 168);
    G2_SetWnd0InsidePlane(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ,
                          TRUE);
    G2_SetWnd1InsidePlane(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ,
                          TRUE);
    G2_SetWndOutsidePlane(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ,
                          FALSE);
    PokedexDetailMap_StartGlow(work);
}

static void PokedexDetailMap_ClearHighlight(PokedexDetailMapWork *work) {
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    PokedexDetailBlend_InitPlanes(work->blendMain);
}

static void PokedexDetailMap_UpdateGlow(PokedexDetailMapWork *work) {
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, 0, ALL_PLANES, work->glowEv, 16 - work->glowEv);
    PokedexCommon_StepGlow(&work->glowPhase, &work->glowEv);
}

static void PokedexDetailMap_StartGlow(PokedexDetailMapWork *work) {
    PokedexCommon_StartGlow(&work->glowPhase, &work->glowEv);
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, 0, ALL_PLANES, work->glowEv, 16 - work->glowEv);
}

static void PokedexDetailMap_SetActorsOpaque(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                             PokedexDetailCommon *common) {
    u8 i;

    for (i = 0; i < ACTOR_COUNT; i++) {
        if (i != ACTOR_AREA_UNKNOWN) {
            CellActor_SetObjMode(work->actors[i], 0);
        }
    }
    for (i = 0; i < TOWNMAP_PLACE_COUNT; i++) {
        if (work->places[i].state == PLACE_SHOWN) {
            CellActor_SetObjMode(work->places[i].actor, 0);
        }
    }
}

static void PokedexDetailMap_SetActorsBlended(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                              PokedexDetailCommon *common) {
    u8 i;

    for (i = 0; i < ACTOR_COUNT; i++) {
        if (i != ACTOR_AREA_UNKNOWN) {
            CellActor_SetObjMode(work->actors[i], 1);
        }
    }
    for (i = 0; i < TOWNMAP_PLACE_COUNT; i++) {
        if (work->places[i].state == PLACE_SHOWN) {
            CellActor_SetObjMode(work->places[i].actor, 1);
        }
    }
}

static void PokedexDetailMap_SetIconsOpaque(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                            PokedexDetailCommon *common) {
    u8 i;

    for (i = 0; i < 2; i++) {
        if (work->icons[i] != NULL) {
            CellActor_SetObjMode(work->icons[i], 0);
        }
    }
    G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG3, ALL_PLANES, 12, 4);
}

static void PokedexDetailMap_SetIconsBlended(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                             PokedexDetailCommon *common) {
    u8 i;

    for (i = 0; i < 2; i++) {
        if (work->icons[i] != NULL) {
            CellActor_SetObjMode(work->icons[i], 1);
        }
    }
    PokedexDetailBlend_InitPlanes(work->blendSub);
}

// Whether the player has the event flag that the habitat list needs for the picked place
static BOOL PokedexDetailMap_IsPlaceListed(PokedexDetailMapWork *work, PokedexDetailCommon *common) {
    GameData *gameData = PokedexDetailCommon_GetGameData(common);
    EventWork *eventWork;
    u16 zone;
    BOOL listed;
    int flag;

    SaveControl_GetPokedexHabitatSave(GameData_GetSaveControl(gameData));
    eventWork = GameData_GetEventWork(gameData);
    zone = TownMapData_GetParam(work->townmap, work->place, TOWNMAP_PARAM_ZONE);
    listed = FALSE;
    flag = PokedexDetailMap_GetPlaceFlag(zone);
    if (flag >= 0) {
        listed = EventWork_FlagGet(eventWork, flag);
    }
    return listed;
}

static int PokedexDetailMap_GetPlaceFlag(u16 zone) {
    int i;

    for (i = 0; i < PLACE_FLAG_COUNT; i++) {
        if (zone == sPokedexDetailMapPlaceFlags[i].zone) {
            return sPokedexDetailMapPlaceFlags[i].flag;
        }
    }
    return -1;
}

// The touch bar's button that opens the habitat list of the picked place
static void PokedexDetailMap_UpdateButton(PokedexDetailMapParam *param, PokedexDetailMapWork *work,
                                          PokedexDetailCommon *common, BOOL show) {
    PokemonDexSave *pokedex = GameData_GetPokedex(PokedexDetailCommon_GetGameData(common));
    PokedexDetailTouchbar *touchbar = PokedexDetailCommon_GetTouchbar(common);

    param->place = ZONE_MAX;
    if (show == TRUE) {
        if (PokemonDex_IsHabitatListEnabled(pokedex) == TRUE) {
            CellActor_SetVisible(work->actors[ACTOR_BUTTON], FALSE);
            PokedexDetailTouchbar_SetMapPlaceVisible(touchbar, TRUE);
            if (PokedexDetailMap_SetHabitatKind(work, common) == TRUE) {
                param->place = TownMapData_GetParam(work->townmap, work->place, TOWNMAP_PARAM_ZONE);
                PokedexDetailTouchbar_SetMapPlaceActive(touchbar, TRUE);
                PokedexDetailMap_PrintButton(param, work, common, TRUE);
            } else {
                PokedexDetailTouchbar_SetMapPlaceActive(touchbar, FALSE);
                PokedexDetailMap_PrintButton(param, work, common, FALSE);
            }
        } else {
            PokedexDetailTouchbar_SetMapPlaceVisible(touchbar, FALSE);
        }
    } else {
        PokedexDetailTouchbar_SetMapPlaceVisible(touchbar, FALSE);
    }
}
