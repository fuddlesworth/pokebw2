#include "types.h"
#include "app/pokedex/pokedex_common.h"
#include "app/pokedex/pokedex_habitat.h"
#include "app/pokedex/pokedex_habitat_graphic.h"
#include "constants/arc.h"
#include "constants/flags.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "constants/zones.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "system/game/game_data.h"
#include "system/player/player_medal_box.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/save_data/save_data_pokedex_habitat.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"
#include "system/zone/zone_data.h"
#include "text/system/pokedex_habitat.h"

// The Pokédex's Habitat List: its process, its sequences and what they show. The ROM has no name for this file;
// pokedex_habitat.c is a guess after pokedex.c, which calls the screen the habitat list.
//
// An area has three kinds of habitat, the tall grass, the water and fishing, each with a tab, and four seasons. The
// screen lists the Pokémon of the area's kind of habitat and season that the player has seen, with the map of the
// region and the area on it on the other screen. Once all the Pokémon of a kind of habitat are seen or caught, and
// again once all those of the area are caught, it stamps the area

// How far the two screens slide in
#define SLIDE_DISTANCE 48
#define SLIDE_SPEED 3

// The Pokémon that the cursor's screen can touch: the rows that fit above its buttons
#define TOUCH_ICON_COUNT 20

#define SEASON_COUNT POKEDEX_SEASON_COUNT

// A species' status in PokedexHabitatSpecies
enum {
    STATUS_NONE,
    STATUS_UNSEEN,
    STATUS_SEEN,
    STATUS_CAUGHT,
};

// The stamps: for the Pokémon of a kind of habitat all seen or all caught, and for all those of the area caught
enum {
    AWARD_NONE,
    AWARD_SEEN,
    AWARD_CAUGHT,
    AWARD_AREA,
};

enum {
    SEQUENCE_INIT,
    SEQUENCE_FADE_IN,
    SEQUENCE_FADE_OUT,
    SEQUENCE_LIST,
    SEQUENCE_LEAVE_CURSOR,
    SEQUENCE_CHANGE_SEASON,
    SEQUENCE_CHANGE_AREA,
    SEQUENCE_CHANGE_TYPE,
    SEQUENCE_CURSOR,
    SEQUENCE_MOVE_CURSOR,
    SEQUENCE_AWARD,
    SEQUENCE_BUTTON,
    SEQUENCE_ALL_COMPLETE,
    SEQUENCE_COUNT,
};

// What a sequence is started with
enum {
    ACTION_LEFT,
    ACTION_RIGHT,
    ACTION_UP,
    ACTION_DOWN,
    ACTION_DECIDE,
    ACTION_RETURN,
    ACTION_EXIT,
    ACTION_TOUCH,
    ACTION_TOUCH_DECIDE,
    ACTION_INFO,
    ACTION_NONE,
    ACTION_TAB,
};

// What the list's screen touches
enum {
    LIST_TOUCH_SHORTCUT,
    LIST_TOUCH_EXIT,
    LIST_TOUCH_RETURN,
    LIST_TOUCH_TAB,
    LIST_TOUCH_AREA_UP = LIST_TOUCH_TAB + POKEDEX_HABITAT_KIND_COUNT,
    LIST_TOUCH_AREA_DOWN,
    LIST_TOUCH_SEASON_LEFT,
    LIST_TOUCH_SEASON_RIGHT,
    LIST_TOUCH_ICON,
    LIST_TOUCH_COUNT = LIST_TOUCH_ICON + TOUCH_ICON_COUNT,
};

// And the cursor's
enum {
    CURSOR_TOUCH_RETURN,
    CURSOR_TOUCH_INFO,
    CURSOR_TOUCH_ICON,
    CURSOR_TOUCH_COUNT = CURSOR_TOUCH_ICON + TOUCH_ICON_COUNT,
};

typedef struct {
    BOOL finished;
    u32 seq;
    u32 step;
    PokedexHabitatListParam *param;
    PokedexHabitatGraphic graphic;
    MessageData *messageData;
    TCB *vblankTask;
    // Whether the cursor is on a Pokémon
    BOOL cursorShown;
    int cursor;
    // The Pokémon that was touched
    int touched;
    int areaCount;
    int speciesCount;
    int area;
    int season;
    int type;
    WordSet *wordSet;
    // The stamp that the area is being given, an AWARD_*
    u32 award;
    // Whether each kind of habitat has Pokémon in the area, and how many of them the player has, as an AWARD_*
    BOOL typeShown[POKEDEX_HABITAT_KIND_COUNT];
    u32 typeState[POKEDEX_HABITAT_KIND_COUNT];
    u32 species[POKEDEX_HABITAT_ICON_COUNT];
    // An ACTION_*
    u32 action;
    PokemonDexSave *pokedex;
    PokedexHabitatSave *habitat;
    int slideMain;
    int slideSub;
    // The kind of habitat that the player last chose
    u32 chosenType;
    u32 timer;
    // Whether the kind of habitat has no Pokémon in this season
    BOOL empty;
} PokedexHabitatWork; // size: 0x94c

typedef void (*PokedexHabitatSequenceFunction)(PokedexHabitatWork *work);

static BOOL PokedexHabitat_ProcInit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PokedexHabitat_ProcMain(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PokedexHabitat_ProcEnd(GameProc *proc, u32 *state, void *param, void *work);
static void PokedexHabitat_AddVBlank(PokedexHabitatWork *work);
static void PokedexHabitat_RemoveVBlank(PokedexHabitatWork *work);
static void PokedexHabitat_VBlank(TCB *tcb, void *data);
static PokedexHabitatWork *PokedexHabitat_CreateWork(GameProc *proc, PokedexHabitatListParam *param);
static void PokedexHabitat_FreeWork(GameProc *proc, PokedexHabitatWork *work);
static BOOL PokedexHabitat_RunSequence(PokedexHabitatWork *work);
static void PokedexHabitat_SetSequence(PokedexHabitatWork *work, u32 seq, u32 action);
static void PokedexHabitat_SequenceFadeIn(PokedexHabitatWork *work);
static void PokedexHabitat_SequenceFadeOut(PokedexHabitatWork *work);
static void PokedexHabitat_SequenceList(PokedexHabitatWork *work);
static void PokedexHabitat_SelectType(PokedexHabitatWork *work, int type);
static void PokedexHabitat_ListKeys(PokedexHabitatWork *work);
static void PokedexHabitat_SequenceLeaveCursor(PokedexHabitatWork *work);
static void PokedexHabitat_SequenceCursor(PokedexHabitatWork *work);
static void PokedexHabitat_CursorKeys(PokedexHabitatWork *work);
static void PokedexHabitat_SequenceInit(PokedexHabitatWork *work);
static void PokedexHabitat_SequenceButton(PokedexHabitatWork *work);
static void PokedexHabitat_SequenceChangeSeason(PokedexHabitatWork *work);
static void PokedexHabitat_SequenceChangeArea(PokedexHabitatWork *work);
static void PokedexHabitat_UpdateStamp(PokedexHabitatWork *work);
static void PokedexHabitat_SequenceChangeType(PokedexHabitatWork *work);
static void PokedexHabitat_SkipType(PokedexHabitatWork *work, int forward);
static void PokedexHabitat_SequenceMoveCursor(PokedexHabitatWork *work);
static void PokedexHabitat_SequenceAward(PokedexHabitatWork *work);
static void PokedexHabitat_SequenceAllComplete(PokedexHabitatWork *work);
static void PokedexHabitat_PrintHabitat(PokedexHabitatWork *work);
static u32 PokedexHabitat_GetHabitatMessage(u32 type, u32 land);
static u32 PokedexHabitat_ChooseMessage(u32 type, u32 land, const u32 *landMessages, u32 water, u32 fishing);
static void PokedexHabitat_PrintInfoLabel(PokedexHabitatWork *work, u16 color);
static void PokedexHabitat_ClearInfoLabel(PokedexHabitatWork *work);
static void PokedexHabitat_PrintAreaName(PokedexHabitatWork *work);
static PokedexHabitatArea *PokedexHabitat_GetArea(PokedexHabitatWork *work);
static void PokedexHabitat_LoadSpecies(PokedexHabitatWork *work);
static void PokedexHabitat_UpdateTabs(PokedexHabitatWork *work);
static void PokedexHabitat_UpdateNewMarks(PokedexHabitatWork *work);
static void PokedexHabitat_UpdateNewMark(PokedexHabitatWork *work, u32 type, CellActor *actor);
static void PokedexHabitat_UpdateList(PokedexHabitatWork *work);
static void PokedexHabitat_SetCursor(PokedexHabitatWork *work, int cell, BOOL shown);
static void PokedexHabitat_CheckTypes(PokedexHabitatWork *work);
static void PokedexHabitat_HideListButtons(PokedexHabitatWork *work);
static void PokedexHabitat_ShowListButtons(PokedexHabitatWork *work);
static void PokedexHabitat_UpdateMap(PokedexHabitatWork *work);
static void PokedexHabitat_SetResult(PokedexHabitatWork *work, u32 result);
static void PokedexHabitat_LoadSave(PokedexHabitatWork *work);
static int PokedexHabitat_GetSpecies(PokedexHabitatWork *work, u8 cell);
static u32 PokedexHabitat_GetAward(PokedexHabitatWork *work);
static u32 PokedexHabitat_GetTypeAward(PokedexHabitatWork *work, u32 type);
static void PokedexHabitat_SetAward(PokedexHabitatWork *work, u32 award);
static int PokedexHabitat_GetHabitatIndex(u16 zone);
static void PokedexHabitat_ToggleShortcut(PokedexHabitatWork *work);
static void PokedexHabitat_UpdateShortcut(PokedexHabitatWork *work);
static BOOL PokedexHabitat_HasSeveralTypes(PokedexHabitatWork *work);
static void PokedexHabitat_ShowInfoButton(PokedexHabitatWork *work, BOOL known, BOOL shown);

// clang-format off
static const PokedexHabitatSequenceFunction sPokedexHabitatSequences[SEQUENCE_COUNT + 1] = {
    PokedexHabitat_SequenceInit,         PokedexHabitat_SequenceFadeIn,     PokedexHabitat_SequenceFadeOut,     PokedexHabitat_SequenceList,
    PokedexHabitat_SequenceLeaveCursor,  PokedexHabitat_SequenceChangeSeason, PokedexHabitat_SequenceChangeArea, PokedexHabitat_SequenceChangeType,
    PokedexHabitat_SequenceCursor,       PokedexHabitat_SequenceMoveCursor, PokedexHabitat_SequenceAward,       PokedexHabitat_SequenceButton,
    PokedexHabitat_SequenceAllComplete,  NULL,
};

// clang-format on

// BUG: neither table ends with TOUCH_RECT_END, so the search runs on into the data that follows them
// clang-format off
static const TouchRect sPokedexHabitatCursorTouchRects[CURSOR_TOUCH_COUNT] = {
    { 168, 191, 232, 255 }, { 168, 191, 96, 212 },
    { 48, 80, 32, 72 },     { 48, 80, 72, 112 },    { 48, 80, 112, 152 },   { 48, 80, 152, 192 },   { 48, 80, 192, 232 },
    { 80, 112, 32, 72 },    { 80, 112, 72, 112 },   { 80, 112, 112, 152 },  { 80, 112, 152, 192 },  { 80, 112, 192, 232 },
    { 112, 144, 32, 72 },   { 112, 144, 72, 112 },  { 112, 144, 112, 152 }, { 112, 144, 152, 192 }, { 112, 144, 192, 232 },
    { 144, 176, 32, 72 },   { 144, 176, 72, 112 },  { 144, 176, 112, 152 }, { 144, 176, 152, 192 }, { 144, 176, 192, 232 },
};

// clang-format on

// clang-format off
static const TouchRect sPokedexHabitatListTouchRects[LIST_TOUCH_COUNT] = {
    { 168, 191, 184, 207 }, { 168, 191, 208, 231 }, { 168, 191, 232, 255 }, { 168, 191, 68, 92 },   { 168, 191, 108, 132 },
    { 168, 191, 148, 172 }, { 168, 191, 0, 24 },    { 168, 191, 24, 48 },   { 52, 76, 12, 36 },     { 52, 76, 228, 244 },
    { 48, 80, 32, 72 },     { 48, 80, 72, 112 },    { 48, 80, 112, 152 },   { 48, 80, 152, 192 },   { 48, 80, 192, 232 },
    { 80, 112, 32, 72 },    { 80, 112, 72, 112 },   { 80, 112, 112, 152 },  { 80, 112, 152, 192 },  { 80, 112, 192, 232 },
    { 112, 144, 32, 72 },   { 112, 144, 72, 112 },  { 112, 144, 112, 152 }, { 112, 144, 152, 192 }, { 112, 144, 192, 232 },
    { 144, 176, 32, 72 },   { 144, 176, 72, 112 },  { 144, 176, 112, 152 }, { 144, 176, 152, 192 }, { 144, 176, 192, 232 },
};

// clang-format on

// The areas of the habitat list, as in pokedex_common.c. An area's place in it is its habitat in the save
static const PokedexHabitatTableEntry sPokedexHabitatAreas[] = {
    { EVENT_FLAG_ARRIVED_ASPERTIA_CITY, ZONE_ASPERTIA_CITY, 24, 0 },
    { EVENT_FLAG_0x09c0, ZONE_ROUTE_19, 23, 0 },
    { EVENT_FLAG_0x09c1, ZONE_ROUTE_20, 28, 0 },
    { EVENT_FLAG_0x09c2, ZONE_FLOCCESY_RANCH, 26, 0 },
    { EVENT_FLAG_ARRIVED_VIRBANK_CITY, ZONE_VIRBANK_CITY, 29, 0 },
    { EVENT_FLAG_0x09c3, ZONE_VIRBANK_COMPLEX, 32, 0 },
    { EVENT_FLAG_ARRIVED_CASTELIA_CITY, ZONE_CASTELIA_CITY, 34, 0 },
    { EVENT_FLAG_0x09c4, ZONE_CASTELIA_SEWERS, 30, 0 },
    { EVENT_FLAG_0x09c5, ZONE_ROUTE_4, 0, 0 },
    { EVENT_FLAG_0x09c6, ZONE_DESERT_RESORT, 41, 0 },
    { EVENT_FLAG_0x09c7, ZONE_RELIC_CASTLE, 21, 0 },
    { EVENT_FLAG_0x09c8, ZONE_ROUTE_5, 9, 0 },
    { EVENT_FLAG_0x09c9, ZONE_ROUTE_16, 8, 0 },
    { EVENT_FLAG_0x09ca, ZONE_LOSTLORN_FOREST, 55, 0 },
    { EVENT_FLAG_0x09cb, ZONE_DRIFTVEIL_DRAWBRIDGE, 53, 0 },
    { EVENT_FLAG_0x09cc, ZONE_ROUTE_6, 13, 0 },
    { EVENT_FLAG_0x09cd, ZONE_RELIC_PASSAGE, 7, 0 },
    { EVENT_FLAG_0x09f0, ZONE_CLAY_TUNNEL, 3, 0 },
    { EVENT_FLAG_0x09ce, ZONE_MISTRALTON_CAVE, 49, 0 },
    { EVENT_FLAG_0x09cf, ZONE_CHARGESTONE_CAVE, 57, 0 },
    { EVENT_FLAG_0x09d0, ZONE_ROUTE_7, 19, 0 },
    { EVENT_FLAG_0x09d1, ZONE_CELESTIAL_TOWER_2, 39, 0 },
    { EVENT_FLAG_0x09d2, ZONE_REVERSAL_MOUNTAIN, 37, 0 },
    { EVENT_FLAG_0x09d3, ZONE_STRANGE_HOUSE, 27, 0 },
    { EVENT_FLAG_ARRIVED_UNDELLA_TOWN, ZONE_UNDELLA_TOWN, 12, 0 },
    { EVENT_FLAG_0x09d4, ZONE_ROUTE_13, 50, 0 },
    { EVENT_FLAG_0x09d5, ZONE_UNDELLA_BAY, 14, 0 },
    { EVENT_FLAG_0x09d6, ZONE_ROUTE_14, 56, 0 },
    { EVENT_FLAG_0x09d7, ZONE_ABUNDANT_SHRINE, 11, 0 },
    { EVENT_FLAG_0x09d8, ZONE_ROUTE_12, 47, 0 },
    { EVENT_FLAG_0x09d9, ZONE_VILLAGE_BRIDGE, 5, 0 },
    { EVENT_FLAG_0x09da, ZONE_ROUTE_11, 42, 0 },
    { EVENT_FLAG_0x09db, ZONE_ROUTE_9, 31, 0 },
    { EVENT_FLAG_0x09dc, ZONE_SEASIDE_CAVE, 54, 0 },
    { EVENT_FLAG_0x09dd, ZONE_ROUTE_21, 2, 0 },
    { EVENT_FLAG_0x09de, ZONE_ROUTE_15, 1, 0 },
    { EVENT_FLAG_0x09bf, ZONE_MARVELOUS_BRIDGE, 10, 0 },
    { EVENT_FLAG_ARRIVED_HUMILAU_CITY, ZONE_HUMILAU_CITY, 36, 0 },
    { EVENT_FLAG_0x09df, ZONE_ROUTE_22, 40, 0 },
    { EVENT_FLAG_0x09e0, ZONE_GIANT_CHASM, 18, 0 },
    { EVENT_FLAG_0x09e1, ZONE_ROUTE_23, 45, 0 },
    { EVENT_FLAG_ARRIVED_VICTORY_ROAD, ZONE_VICTORY_ROAD, 20, 0 },
    { EVENT_FLAG_0x09e3, ZONE_ROUTE_8, 25, 0 },
    { EVENT_FLAG_0x09e4, ZONE_MOOR_OF_ICIRRUS, 46, 0 },
    { EVENT_FLAG_ARRIVED_ICIRRUS_CITY, ZONE_ICIRRUS_CITY, 52, 0 },
    { EVENT_FLAG_0x09e5, ZONE_DRAGONSPIRAL_TOWER, 6, 0 },
    { EVENT_FLAG_0x09e6, ZONE_TWIST_MOUNTAIN, 4, 0 },
    { EVENT_FLAG_0x09e7, ZONE_PINWHEEL_FOREST, 35, 0 },
    { EVENT_FLAG_0x09e8, ZONE_ROUTE_3, 51, 0 },
    { EVENT_FLAG_0x09e9, ZONE_WELLSPRING_CAVE, 15, 0 },
    { EVENT_FLAG_ARRIVED_STRIATON_CITY, ZONE_STRIATON_CITY, 22, 0 },
    { EVENT_FLAG_0x09ea, ZONE_DREAMYARD, 38, 0 },
    { EVENT_FLAG_0x09ec, ZONE_ROUTE_2, 48, 0 },
    { EVENT_FLAG_0x09eb, ZONE_ROUTE_1, 44, 0 },
    { EVENT_FLAG_0x09ed, ZONE_ROUTE_17, 43, 0 },
    { EVENT_FLAG_0x09ee, ZONE_ROUTE_18, 17, 0 },
    { EVENT_FLAG_0x09ef, ZONE_P2_LABORATORY, 33, 0 },
};

static BOOL PokedexHabitat_ProcInit(GameProc *proc, u32 *state, void *param, void *data) {
    PokedexHabitatWork *work;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_POKEDEX_HABITAT, 0x60000);
    work = PokedexHabitat_CreateWork(proc, param);
    PokedexHabitatGraphic_Init(&work->graphic, work->param->gameData);
    PokedexHabitat_AddVBlank(work);
    return TRUE;
}

static BOOL PokedexHabitat_ProcMain(GameProc *proc, u32 *state, void *param, void *data) {
    PokedexHabitatWork *work = data;

    if (PokedexHabitat_RunSequence(work)) {
        PokedexHabitatGraphic_Main(&work->graphic);
        return FALSE;
    }
    return TRUE;
}

static BOOL PokedexHabitat_ProcEnd(GameProc *proc, u32 *state, void *param, void *data) {
    PokedexHabitatWork *work = data;

    PokedexHabitat_RemoveVBlank(work);
    PokedexHabitatGraphic_Exit(&work->graphic);
    PokedexHabitat_FreeWork(proc, work);
    GFL_HeapDelete(HEAPID_POKEDEX_HABITAT);
    return TRUE;
}

static void PokedexHabitat_AddVBlank(PokedexHabitatWork *work) {
    work->vblankTask = GFL_VBlankTCBAdd(PokedexHabitat_VBlank, work, 0);
}

static void PokedexHabitat_RemoveVBlank(PokedexHabitatWork *work) {
    GFL_TCBRemove(work->vblankTask);
}

static void PokedexHabitat_VBlank(TCB *tcb, void *data) {
    PokedexHabitatWork *work = data;

    PokedexHabitatGraphic_VBlank(&work->graphic);
}

static PokedexHabitatWork *PokedexHabitat_CreateWork(GameProc *proc, PokedexHabitatListParam *param) {
    PokedexHabitatWork *work = GFL_ProcInitSubsystem(proc, sizeof(PokedexHabitatWork), HEAPID_POKEDEX_HABITAT);

    MI_CpuFill8(work, 0, sizeof(PokedexHabitatWork));
    work->param = param;
    work->messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_POKEDEX_HABITAT, HEAPID_POKEDEX_HABITAT);
    work->wordSet = GFL_WordSetSystemCreateDefault(HEAPID_POKEDEX_HABITAT);
    return work;
}

static void PokedexHabitat_FreeWork(GameProc *proc, PokedexHabitatWork *work) {
    GFL_WordSetSystemFree(work->wordSet);
    GFL_MessageDataFree(work->messageData);
    GFL_ProcReleaseSubsystem(proc);
}

// Returns whether the screen goes on
static BOOL PokedexHabitat_RunSequence(PokedexHabitatWork *work) {
    if (sPokedexHabitatSequences[work->seq] != NULL) {
        sPokedexHabitatSequences[work->seq](work);
    }
    if (work->finished) {
        return FALSE;
    }
    return TRUE;
}

static void PokedexHabitat_SetSequence(PokedexHabitatWork *work, u32 seq, u32 action) {
    work->seq = seq;
    work->action = action;
    work->step = 0;
}

enum {
    FADE_IN_STEP_WAIT_PRINT,
    FADE_IN_STEP_WAIT_FADE,
    FADE_IN_STEP_SLIDE,
};

static void PokedexHabitat_SequenceFadeIn(PokedexHabitatWork *work) {
    switch (work->step) {
    case FADE_IN_STEP_WAIT_PRINT:
        if (PokedexHabitatGraphic_IsPrinted(&work->graphic)) {
            work->slideMain = SLIDE_DISTANCE;
            work->slideSub = -SLIDE_DISTANCE;
            PokedexHabitatGraphic_StartFade(&work->graphic, 0, 0);
            PokedexHabitatGraphic_Scroll(&work->graphic, work->slideMain, TRUE);
            PokedexHabitatGraphic_Scroll(&work->graphic, work->slideSub, FALSE);
            work->step++;
        }
        break;
    case FADE_IN_STEP_WAIT_FADE:
        if (!PokedexHabitatGraphic_IsFading(&work->graphic)) {
            GX_SetMasterBrightness(0);
            GXS_SetMasterBrightness(0);
            work->step++;
        }
        break;
    case FADE_IN_STEP_SLIDE:
        if (!PokedexHabitatGraphic_IsFading(&work->graphic)) {
            GFL_BGSystemSetBGEnabled(6, TRUE);
            GFL_BGSystemSetBGEnabled(7, TRUE);
        }
        if (work->slideMain <= 0) {
            u32 award = PokedexHabitat_GetAward(work);

            if (award != AWARD_NONE) {
                PokedexHabitat_SetAward(work, award);
                PokedexHabitat_SetSequence(work, SEQUENCE_AWARD, ACTION_NONE);
            } else {
                PokedexHabitat_SetSequence(work, SEQUENCE_LIST, ACTION_NONE);
            }
        } else {
            PokedexHabitatGraphic_Scroll(&work->graphic, -SLIDE_SPEED, TRUE);
            PokedexHabitatGraphic_Scroll(&work->graphic, SLIDE_SPEED, FALSE);
            work->slideMain -= SLIDE_SPEED;
            work->slideSub += SLIDE_SPEED;
        }
        break;
    }
}

enum {
    FADE_OUT_STEP_START,
    FADE_OUT_STEP_SLIDE,
};

static void PokedexHabitat_SequenceFadeOut(PokedexHabitatWork *work) {
    switch (work->step) {
    case FADE_OUT_STEP_START:
        if (PokedexHabitatGraphic_IsPrinted(&work->graphic)) {
            u16 backdrop;

            PokedexHabitatGraphic_SetBlinkStopped(&work->graphic, TRUE);
            work->slideMain = 0;
            work->slideSub = 0;
            PokedexHabitatGraphic_StartFade(&work->graphic, 16, 16);
            PokedexHabitat_ClearInfoLabel(work);
            CellActor_SetVisible(PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_INFO), FALSE);
            PokedexHabitatGraphic_SetNewMarksVisible(&work->graphic, FALSE);
            backdrop = 0;
            GXS_LoadBGPltt(&backdrop, 0, sizeof(backdrop));
            GFL_BGSystemSetBGEnabled(6, FALSE);
            GFL_BGSystemSetBGEnabled(7, FALSE);
            work->step++;
        }
        break;
    case FADE_OUT_STEP_SLIDE:
        if (!PokedexHabitatGraphic_IsFading(&work->graphic)) {
            if (work->slideMain >= SLIDE_DISTANCE) {
                GX_SetMasterBrightness(-16);
                GXS_SetMasterBrightness(-16);
                work->finished = TRUE;
            } else {
                PokedexHabitatGraphic_Scroll(&work->graphic, SLIDE_SPEED, TRUE);
                PokedexHabitatGraphic_Scroll(&work->graphic, -SLIDE_SPEED, FALSE);
                work->slideMain += SLIDE_SPEED;
                work->slideSub -= SLIDE_SPEED;
            }
        }
        break;
    }
}

static void PokedexHabitat_SequenceList(PokedexHabitatWork *work) {
    PokedexHabitatArea *area = PokedexHabitat_GetArea(work);
    int hit = GFL_HIDGetTouchPressedRect(sPokedexHabitatListTouchRects);

    switch (hit) {
    case LIST_TOUCH_SHORTCUT:
        GFL_SoundSEPlay(SEQ_SE_SYS_07);
        PokedexHabitat_ToggleShortcut(work);
        break;
    case LIST_TOUCH_EXIT:
        PokedexHabitat_SetSequence(work, SEQUENCE_BUTTON, ACTION_EXIT);
        break;
    case LIST_TOUCH_RETURN:
        PokedexHabitat_SetSequence(work, SEQUENCE_BUTTON, ACTION_RETURN);
        break;
    case LIST_TOUCH_TAB + POKEDEX_HABITAT_KIND_LAND:
        PokedexHabitat_SelectType(work, POKEDEX_HABITAT_KIND_LAND);
        break;
    case LIST_TOUCH_TAB + POKEDEX_HABITAT_KIND_WATER:
        PokedexHabitat_SelectType(work, POKEDEX_HABITAT_KIND_WATER);
        break;
    case LIST_TOUCH_TAB + POKEDEX_HABITAT_KIND_FISHING:
        PokedexHabitat_SelectType(work, POKEDEX_HABITAT_KIND_FISHING);
        break;
    case LIST_TOUCH_AREA_UP:
        if (work->areaCount > 1) {
            PokedexHabitat_SetSequence(work, SEQUENCE_CHANGE_AREA, ACTION_UP);
        }
        break;
    case LIST_TOUCH_AREA_DOWN:
        if (work->areaCount > 1) {
            PokedexHabitat_SetSequence(work, SEQUENCE_CHANGE_AREA, ACTION_DOWN);
        }
        break;
    case LIST_TOUCH_SEASON_LEFT:
        if (area->values[work->type] == 1) {
            PokedexHabitat_SetSequence(work, SEQUENCE_CHANGE_SEASON, ACTION_LEFT);
        }
        break;
    case LIST_TOUCH_SEASON_RIGHT:
        if (area->values[work->type] == 1) {
            PokedexHabitat_SetSequence(work, SEQUENCE_CHANGE_SEASON, ACTION_RIGHT);
        }
        break;
    case LIST_TOUCH_ICON + 0:
    case LIST_TOUCH_ICON + 1:
    case LIST_TOUCH_ICON + 2:
    case LIST_TOUCH_ICON + 3:
    case LIST_TOUCH_ICON + 4:
    case LIST_TOUCH_ICON + 5:
    case LIST_TOUCH_ICON + 6:
    case LIST_TOUCH_ICON + 7:
    case LIST_TOUCH_ICON + 8:
    case LIST_TOUCH_ICON + 9:
    case LIST_TOUCH_ICON + 10:
    case LIST_TOUCH_ICON + 11:
    case LIST_TOUCH_ICON + 12:
    case LIST_TOUCH_ICON + 13:
    case LIST_TOUCH_ICON + 14:
    case LIST_TOUCH_ICON + 15:
    case LIST_TOUCH_ICON + 16:
    case LIST_TOUCH_ICON + 17:
    case LIST_TOUCH_ICON + 18:
    case LIST_TOUCH_ICON + 19:
        if (work->speciesCount > 0) {
            int cell = hit - LIST_TOUCH_ICON;

            if (cell < work->speciesCount && PokedexHabitat_GetSpecies(work, cell) >= 0) {
                work->touched = cell;
                PokedexHabitat_SetSequence(work, SEQUENCE_CURSOR, ACTION_TOUCH);
            }
        }
        break;
    case TOUCH_RECT_NONE:
        PokedexHabitat_ListKeys(work);
        break;
    }
}

static void PokedexHabitat_SelectType(PokedexHabitatWork *work, int type) {
    if (work->type != type && PokedexHabitat_HasSeveralTypes(work) && work->typeShown[type] == TRUE) {
        work->type = type;
        PokedexHabitat_SetSequence(work, SEQUENCE_CHANGE_TYPE, ACTION_TAB);
    }
}

static void PokedexHabitat_ListKeys(PokedexHabitatWork *work) {
    u32 repeat = GCTX_HIDGetTypedKeys();
    u32 pressed = GCTX_HIDGetPressedKeys();
    PokedexHabitatArea *area = PokedexHabitat_GetArea(work);

    if (repeat & PAD_BUTTON_L) {
        if (area->values[work->type] == 1) {
            PokedexHabitat_SetSequence(work, SEQUENCE_CHANGE_SEASON, ACTION_LEFT);
        }
    } else if (repeat & PAD_BUTTON_R) {
        if (area->values[work->type] == 1) {
            PokedexHabitat_SetSequence(work, SEQUENCE_CHANGE_SEASON, ACTION_RIGHT);
        }
    } else if (repeat & PAD_KEY_LEFT) {
        if (PokedexHabitat_HasSeveralTypes(work)) {
            PokedexHabitat_SetSequence(work, SEQUENCE_CHANGE_TYPE, ACTION_LEFT);
        }
    } else if (repeat & PAD_KEY_RIGHT) {
        if (PokedexHabitat_HasSeveralTypes(work)) {
            PokedexHabitat_SetSequence(work, SEQUENCE_CHANGE_TYPE, ACTION_RIGHT);
        }
    } else if (repeat & PAD_KEY_UP) {
        if (work->areaCount > 1) {
            PokedexHabitat_SetSequence(work, SEQUENCE_CHANGE_AREA, ACTION_UP);
        }
    } else if (repeat & PAD_KEY_DOWN) {
        if (work->areaCount > 1) {
            PokedexHabitat_SetSequence(work, SEQUENCE_CHANGE_AREA, ACTION_DOWN);
        }
    } else if (pressed & PAD_BUTTON_A) {
        if (work->speciesCount > 0) {
            int cell = 0;

            if (PokedexHabitat_GetSpecies(work, 0) >= 0) {
                work->cursor = cell;
                PokedexHabitat_SetSequence(work, SEQUENCE_CURSOR, ACTION_DECIDE);
            }
        }
    } else if (pressed & PAD_BUTTON_B) {
        PokedexHabitat_SetSequence(work, SEQUENCE_BUTTON, ACTION_RETURN);
    } else if (pressed & PAD_BUTTON_X) {
        PokedexHabitat_SetSequence(work, SEQUENCE_BUTTON, ACTION_EXIT);
    } else if (pressed & PAD_BUTTON_Y) {
        GFL_SoundSEPlay(SEQ_SE_SYS_07);
        PokedexHabitat_ToggleShortcut(work);
    }
}

enum {
    LEAVE_CURSOR_STEP_PRESS,
    LEAVE_CURSOR_STEP_WAIT,
};

// Back from the cursor to the list
static void PokedexHabitat_SequenceLeaveCursor(PokedexHabitatWork *work) {
    CellActor *actor = PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_RETURN);

    switch (work->step) {
    case LEAVE_CURSOR_STEP_PRESS:
        CellActor_SetAnimTime(actor, 0);
        CellActor_SetSequence(actor, 9);
        CellActor_SetAutoAnim(actor, TRUE);
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        work->step++;
        break;
    case LEAVE_CURSOR_STEP_WAIT:
        if (!GFL_SoundPlayerIsActiveAny() && !CellActor_IsAnimActive(actor)) {
            PokedexHabitat_SetCursor(work, work->cursor, FALSE);
            PokedexHabitat_ShowListButtons(work);
            CellActor_SetSequence(actor, 1);
            CellActor_SetAutoAnim(actor, TRUE);
            CellActor_SetAnimTime(actor, 0);
            PokedexHabitat_SetSequence(work, SEQUENCE_LIST, ACTION_NONE);
        }
        break;
    }
}

enum {
    CURSOR_STEP_START,
    CURSOR_STEP_WAIT_SOUND,
    CURSOR_STEP_INPUT,
};

// The cursor on the Pokémon, which chooses one to see in the Pokédex
static void PokedexHabitat_SequenceCursor(PokedexHabitatWork *work) {
    PokedexHabitatArea *area = PokedexHabitat_GetArea(work);
    int hit = GFL_HIDGetTouchPressedRect(sPokedexHabitatCursorTouchRects);

    switch (work->step) {
    case CURSOR_STEP_START:
        PokedexHabitat_HideListButtons(work);
        if (work->action == ACTION_DECIDE) {
            PokedexHabitat_SetSequence(work, SEQUENCE_MOVE_CURSOR, ACTION_NONE);
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        } else if (work->action == ACTION_TOUCH) {
            PokedexHabitat_SetSequence(work, SEQUENCE_MOVE_CURSOR, ACTION_TOUCH_DECIDE);
        } else {
            work->step++;
        }
        break;
    case CURSOR_STEP_WAIT_SOUND:
        if (!GFL_SoundPlayerIsActiveAny()) {
            work->step++;
        }
        break;
    case CURSOR_STEP_INPUT:
        switch (hit) {
        case CURSOR_TOUCH_RETURN:
            PokedexHabitat_SetSequence(work, SEQUENCE_LEAVE_CURSOR, ACTION_RETURN);
            break;
        case CURSOR_TOUCH_INFO:
            if (PokedexHabitat_GetSpecies(work, work->cursor) >= 0) {
                PokedexHabitat_SetSequence(work, SEQUENCE_BUTTON, ACTION_INFO);
            }
            break;
        case CURSOR_TOUCH_ICON + 0:
        case CURSOR_TOUCH_ICON + 1:
        case CURSOR_TOUCH_ICON + 2:
        case CURSOR_TOUCH_ICON + 3:
        case CURSOR_TOUCH_ICON + 4:
        case CURSOR_TOUCH_ICON + 5:
        case CURSOR_TOUCH_ICON + 6:
        case CURSOR_TOUCH_ICON + 7:
        case CURSOR_TOUCH_ICON + 8:
        case CURSOR_TOUCH_ICON + 9:
        case CURSOR_TOUCH_ICON + 10:
        case CURSOR_TOUCH_ICON + 11:
        case CURSOR_TOUCH_ICON + 12:
        case CURSOR_TOUCH_ICON + 13:
        case CURSOR_TOUCH_ICON + 14:
        case CURSOR_TOUCH_ICON + 15:
        case CURSOR_TOUCH_ICON + 16:
        case CURSOR_TOUCH_ICON + 17:
        case CURSOR_TOUCH_ICON + 18:
        case CURSOR_TOUCH_ICON + 19:
            if (hit - CURSOR_TOUCH_ICON < work->speciesCount) {
                work->touched = hit - CURSOR_TOUCH_ICON;
                PokedexHabitat_SetSequence(work, SEQUENCE_MOVE_CURSOR, ACTION_TOUCH);
            }
            break;
        case TOUCH_RECT_NONE:
            PokedexHabitat_CursorKeys(work);
            break;
        }
        break;
    }
}

static void PokedexHabitat_CursorKeys(PokedexHabitatWork *work) {
    u32 pressed = GCTX_HIDGetPressedKeys();
    u32 repeat = GCTX_HIDGetTypedKeys();

    if (work->cursorShown == TRUE) {
        if (repeat & PAD_KEY_LEFT) {
            PokedexHabitat_SetSequence(work, SEQUENCE_MOVE_CURSOR, ACTION_LEFT);
        } else if (repeat & PAD_KEY_RIGHT) {
            PokedexHabitat_SetSequence(work, SEQUENCE_MOVE_CURSOR, ACTION_RIGHT);
        } else if (repeat & PAD_KEY_UP) {
            PokedexHabitat_SetSequence(work, SEQUENCE_MOVE_CURSOR, ACTION_UP);
        } else if (repeat & PAD_KEY_DOWN) {
            PokedexHabitat_SetSequence(work, SEQUENCE_MOVE_CURSOR, ACTION_DOWN);
        } else if (pressed & PAD_BUTTON_B) {
            PokedexHabitat_SetSequence(work, SEQUENCE_LEAVE_CURSOR, ACTION_RETURN);
        } else if (pressed & PAD_BUTTON_A) {
            if (PokedexHabitat_GetSpecies(work, work->cursor) >= 0) {
                PokedexHabitat_SetSequence(work, SEQUENCE_BUTTON, ACTION_INFO);
            }
        }
    } else {
        // After a touch, any key brings the cursor back
        if (pressed & PAD_BUTTON_B) {
            PokedexHabitat_SetSequence(work, SEQUENCE_LEAVE_CURSOR, ACTION_RETURN);
        } else if (pressed) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            PokedexHabitat_SetSequence(work, SEQUENCE_MOVE_CURSOR, ACTION_NONE);
        }
    }
}

enum {
    INIT_STEP_LOAD,
    INIT_STEP_WAIT_ICONS,
};

static void PokedexHabitat_SequenceInit(PokedexHabitatWork *work) {
    switch (work->step) {
    case INIT_STEP_LOAD:
        PokedexHabitatGraphic_FillWindow(POKEDEX_HABITAT_WINDOW_MAIN, 0, &work->graphic);
        GFL_NetSetIconScreen(TRUE, HEAPID_POKEDEX_HABITAT);
        PokedexHabitat_LoadSave(work);
        PokedexHabitat_CheckTypes(work);
        PokedexHabitat_UpdateList(work);
        PokedexHabitat_UpdateTabs(work);
        PokedexHabitat_UpdateMap(work);
        PokedexHabitat_UpdateStamp(work);
        PokedexHabitat_UpdateShortcut(work);
        work->step++;
        break;
    case INIT_STEP_WAIT_ICONS:
        if (PokedexHabitatGraphic_AreIconsLoaded(&work->graphic) &&
            !PokedexHabitatGraphic_IsPaletteRequested(&work->graphic)) {
            PokedexHabitat_SetSequence(work, SEQUENCE_FADE_IN, ACTION_NONE);
            work->finished = FALSE;
        }
        break;
    }
}

enum {
    BUTTON_STEP_PRESS,
    BUTTON_STEP_WAIT,
};

// A button that leaves the screen: it sets the result, and saves what the list showed
static void PokedexHabitat_SequenceButton(PokedexHabitatWork *work) {
    CellActor *actor;

    if (work->action == ACTION_EXIT) {
        actor = PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_EXIT);
        PokedexHabitat_SetResult(work, POKEDEX_HABITAT_RESULT_EXIT);
    } else if (work->action == ACTION_RETURN) {
        actor = PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_RETURN);
        PokedexHabitat_SetResult(work, POKEDEX_HABITAT_RESULT_RETURN);
    } else if (work->action == ACTION_INFO) {
        actor = PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_INFO);
        PokedexHabitat_SetResult(work, POKEDEX_HABITAT_RESULT_INFO);
        PokedexHabitatSave_SetType(work->habitat, (u16)work->type);
        PokedexHabitatSave_SetSeason(work->habitat, (u16)work->season);
    }

    switch (work->step) {
    case BUTTON_STEP_PRESS:
        PokedexHabitatSave_SetZone(work->habitat, PokedexHabitat_GetArea(work)->zone);
        if (work->action == ACTION_EXIT) {
            CellActor_SetSequence(actor, 8);
            GFL_SoundSEPlay(SEQ_SE_CLOSE1);
        } else if (work->action == ACTION_RETURN) {
            CellActor_SetSequence(actor, 9);
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        } else if (work->action == ACTION_INFO) {
            int species = PokedexHabitat_GetSpecies(work, work->cursor);

            if (species >= 0) {
                PokemonDex_SetLastSpecies(work->pokedex, species);
            }
            CellActor_SetSequence(actor, 29);
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        }
        CellActor_SetAnimTime(actor, 0);
        CellActor_SetAutoAnim(actor, TRUE);
        work->step++;
        break;
    case BUTTON_STEP_WAIT:
        if (!CellActor_IsAnimActive(actor)) {
            PokedexHabitat_SetSequence(work, SEQUENCE_FADE_OUT, ACTION_NONE);
        }
        break;
    }
}

enum {
    CHANGE_SEASON_STEP_START,
    CHANGE_SEASON_STEP_WAIT,
};

static void PokedexHabitat_SequenceChangeSeason(PokedexHabitatWork *work) {
    CellActor *pressed;
    CellActor *other;
    PokedexHabitatArea *area = PokedexHabitat_GetArea(work);

    if (work->action == ACTION_LEFT) {
        pressed = PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_SEASON_LEFT);
        other = PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_SEASON_RIGHT);
    } else if (work->action == ACTION_RIGHT) {
        pressed = PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_SEASON_RIGHT);
        other = PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_SEASON_LEFT);
    }

    switch (work->step) {
    case CHANGE_SEASON_STEP_START:
        CellActor_RestartAnim(other);
        CellActor_StopAnim(other);
        if (work->action == ACTION_LEFT) {
            CellActor_SetSequence(pressed, 25);
            work->season--;
            if (work->season < 0) {
                work->season = SEASON_COUNT - 1;
            }
        } else if (work->action == ACTION_RIGHT) {
            CellActor_SetSequence(pressed, 23);
            work->season++;
            if (work->season >= SEASON_COUNT) {
                work->season = 0;
            }
        }
        CellActor_SetAnimFrame(pressed, 0);
        CellActor_SetAutoAnim(pressed, TRUE);
        PokedexHabitat_UpdateList(work);
        PokedexHabitat_UpdateTabs(work);
        GFL_SoundSEPlay(SEQ_SE_SELECT3);
        work->step++;
        // fallthrough
    case CHANGE_SEASON_STEP_WAIT:
        if (PokedexHabitatGraphic_AreIconsLoaded(&work->graphic) &&
            !PokedexHabitatGraphic_IsPaletteRequested(&work->graphic) && !CellActor_IsAnimActive(pressed)) {
            if (work->action == ACTION_LEFT) {
                CellActor *right = PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_SEASON_RIGHT);

                CellActor_SetSequence(pressed, 24);
                CellActor_RestartAnim(pressed);
                CellActor_RestartAnim(right);
            } else if (work->action == ACTION_RIGHT) {
                CellActor *left = PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_SEASON_LEFT);

                CellActor_SetSequence(pressed, 22);
                CellActor_RestartAnim(pressed);
                CellActor_RestartAnim(left);
            }
            CellActor_StartAnim(other);
            PokedexHabitat_SetSequence(work, SEQUENCE_LIST, ACTION_NONE);
        }
        break;
    }
}

enum {
    CHANGE_AREA_STEP_START,
    CHANGE_AREA_STEP_UPDATE,
    CHANGE_AREA_STEP_WAIT,
};

static void PokedexHabitat_SequenceChangeArea(PokedexHabitatWork *work) {
    CellActor *actor;
    int anim;

    if (work->action == ACTION_UP) {
        actor = PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_AREA_UP);
        anim = 11;
    } else if (work->action == ACTION_DOWN) {
        actor = PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_AREA_DOWN);
        anim = 10;
    }

    switch (work->step) {
    case CHANGE_AREA_STEP_START:
        work->season = PokedexHabitatSave_GetSeason(work->habitat);
        work->type = work->chosenType;
        if (work->action == ACTION_UP) {
            work->area--;
            if (work->area < 0) {
                work->area = work->areaCount - 1;
            }
        } else if (work->action == ACTION_DOWN) {
            work->area++;
            if (work->area >= work->areaCount) {
                work->area = 0;
            }
        }
        CellActor_SetAnimTime(actor, 0);
        CellActor_SetSequence(actor, anim);
        CellActor_SetAutoAnim(actor, TRUE);
        CellActor_StartAnim(actor);
        work->step++;
        // fallthrough
    case CHANGE_AREA_STEP_UPDATE:
        PokedexHabitat_CheckTypes(work);
        PokedexHabitat_UpdateList(work);
        PokedexHabitat_UpdateTabs(work);
        PokedexHabitat_UpdateMap(work);
        PokedexHabitat_UpdateStamp(work);
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        work->step++;
        // fallthrough
    case CHANGE_AREA_STEP_WAIT:
        if (PokedexHabitatGraphic_AreIconsLoaded(&work->graphic) &&
            !PokedexHabitatGraphic_IsPaletteRequested(&work->graphic) &&
            PokedexHabitatGraphic_IsPrinted(&work->graphic)) {
            u32 award = PokedexHabitat_GetAward(work);

            if (award != AWARD_NONE) {
                PokedexHabitat_SetAward(work, award);
                PokedexHabitat_SetSequence(work, SEQUENCE_AWARD, ACTION_NONE);
            } else {
                PokedexHabitat_SetSequence(work, SEQUENCE_LIST, ACTION_NONE);
            }
        }
        break;
    }
}

// Shows the stamp that the area's kind of habitat has
static void PokedexHabitat_UpdateStamp(PokedexHabitatWork *work) {
    PokedexHabitatArea *area = PokedexHabitat_GetArea(work);
    CellActor *actor = PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_STAMP);

    switch (PokedexHabitatSave_GetHabitatField(work->habitat, PokedexHabitat_GetHabitatIndex(area->zone), work->type)) {
    case AWARD_NONE:
        CellActor_SetVisible(actor, FALSE);
        break;
    case AWARD_SEEN:
        PokedexHabitatGraphic_StartActorAnim(&work->graphic, POKEDEX_HABITAT_OBJ_STAMP, 39);
        CellActor_SetBgPriority(actor, 1);
        break;
    case AWARD_CAUGHT:
        PokedexHabitatGraphic_StartActorAnim(&work->graphic, POKEDEX_HABITAT_OBJ_STAMP, 38);
        CellActor_SetBgPriority(actor, 1);
        break;
    }
}

enum {
    CHANGE_TYPE_STEP_START,
    CHANGE_TYPE_STEP_WAIT_ANIM,
    CHANGE_TYPE_STEP_WAIT_LOAD,
};

static void PokedexHabitat_SequenceChangeType(PokedexHabitatWork *work) {
    u32 anims[POKEDEX_HABITAT_KIND_COUNT] = { 19, 20, 21 };
    CellActor *actor;

    switch (work->step) {
    case CHANGE_TYPE_STEP_START:
        if (work->action == ACTION_LEFT) {
            work->type--;
            if (work->type < 0) {
                work->type = POKEDEX_HABITAT_KIND_COUNT - 1;
            }
            if (work->typeShown[work->type] == FALSE) {
                PokedexHabitat_SkipType(work, FALSE);
            }
        } else if (work->action == ACTION_RIGHT) {
            work->type++;
            if (work->type >= POKEDEX_HABITAT_KIND_COUNT) {
                work->type = 0;
            }
            if (work->typeShown[work->type] == FALSE) {
                PokedexHabitat_SkipType(work, TRUE);
            }
        }
        PokedexHabitat_UpdateList(work);
        PokedexHabitat_UpdateTabs(work);
        PokedexHabitat_UpdateStamp(work);
        GFL_SoundSEPlay(SEQ_SE_SELECT3);
        actor = PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_TAB + work->type);
        CellActor_SetAnimTime(actor, 0);
        CellActor_SetSequence(actor, anims[work->type]);
        CellActor_SetAutoAnim(actor, TRUE);
        work->step++;
        break;
    case CHANGE_TYPE_STEP_WAIT_ANIM:
        actor = PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_TAB + work->type);
        if (!CellActor_IsAnimActive(actor)) {
            CellActor_SetAutoAnim(actor, FALSE);
            CellActor_SetSequence(actor, anims[work->type]);
            CellActor_SetAnimTime(actor, 0);
            work->step++;
        }
        break;
    case CHANGE_TYPE_STEP_WAIT_LOAD:
        if (PokedexHabitatGraphic_AreIconsLoaded(&work->graphic) &&
            !PokedexHabitatGraphic_IsPaletteRequested(&work->graphic) &&
            PokedexHabitatGraphic_IsPrinted(&work->graphic)) {
            u32 award = PokedexHabitat_GetAward(work);

            if (award != AWARD_NONE) {
                PokedexHabitat_SetAward(work, award);
                PokedexHabitat_SetSequence(work, SEQUENCE_AWARD, ACTION_NONE);
            } else {
                PokedexHabitat_SetSequence(work, SEQUENCE_LIST, ACTION_NONE);
            }
            work->chosenType = work->type;
        }
        break;
    }
}

// Goes on to the next kind of habitat that the area has
static void PokedexHabitat_SkipType(PokedexHabitatWork *work, int forward) {
    int i;

    if (forward == TRUE) {
        for (i = 0; i < POKEDEX_HABITAT_KIND_COUNT; i++) {
            work->type++;
            if (work->type >= POKEDEX_HABITAT_KIND_COUNT) {
                work->type = 0;
            }
            if (work->typeShown[work->type] == TRUE) {
                return;
            }
        }
    } else {
        for (i = 0; i < POKEDEX_HABITAT_KIND_COUNT; i++) {
            work->type--;
            if (work->type < 0) {
                work->type = POKEDEX_HABITAT_KIND_COUNT - 1;
            }
            if (work->typeShown[work->type] == TRUE) {
                return;
            }
        }
    }
}

enum {
    MOVE_CURSOR_STEP_MOVE,
    MOVE_CURSOR_STEP_DONE,
};

static void PokedexHabitat_SequenceMoveCursor(PokedexHabitatWork *work) {
    switch (work->step) {
    case MOVE_CURSOR_STEP_MOVE: {
        int column = 0;
        int row = 0;
        int old = work->cursor;
        int lastRow;

        if (work->cursor < work->speciesCount) {
            PokedexHabitat_SetCursor(work, work->cursor, FALSE);
        }
        if (work->cursor != 0) {
            column = work->cursor % POKEDEX_HABITAT_COLUMNS;
            row = work->cursor / POKEDEX_HABITAT_COLUMNS;
        }
        lastRow = (work->speciesCount - 1) / POKEDEX_HABITAT_COLUMNS;

        if (work->action == ACTION_LEFT) {
            column--;
            if (column < 0) {
                column = POKEDEX_HABITAT_COLUMNS - 1;
            }
        } else if (work->action == ACTION_RIGHT) {
            column++;
            if (column > POKEDEX_HABITAT_COLUMNS - 1) {
                column = 0;
            }
        } else if (work->action == ACTION_UP) {
            row--;
            if (row < 0) {
                row = lastRow;
            }
        } else if (work->action == ACTION_DOWN) {
            row++;
            if (row > lastRow) {
                row = 0;
            }
        } else if (work->action == ACTION_NONE) {
        } else if (work->action == ACTION_TOUCH) {
            column = work->touched % POKEDEX_HABITAT_COLUMNS;
            row = work->touched / POKEDEX_HABITAT_COLUMNS;
        } else if (work->action == ACTION_TOUCH_DECIDE) {
            column = work->touched % POKEDEX_HABITAT_COLUMNS;
            row = work->touched / POKEDEX_HABITAT_COLUMNS;
        }

        work->cursor = column + row * POKEDEX_HABITAT_COLUMNS;
        if (work->cursor >= work->speciesCount) {
            // The last row is not full
            if (work->action == ACTION_RIGHT) {
                work->cursor = row * POKEDEX_HABITAT_COLUMNS;
            } else if (work->action == ACTION_LEFT) {
                work->cursor = work->speciesCount - 1;
            } else if (work->action == ACTION_UP) {
                work->cursor = column + (row - 1) * POKEDEX_HABITAT_COLUMNS;
            } else if (work->action == ACTION_DOWN) {
                work->cursor = column;
            } else {
                work->cursor = work->speciesCount - 1;
            }
        }

        if (work->action == ACTION_TOUCH) {
            if (PokedexHabitat_GetSpecies(work, work->cursor) >= 0) {
                PokedexHabitatGraphic_AnimateIcon(&work->graphic, work->cursor, TRUE);
                if (old != work->cursor) {
                    GFL_SoundSEPlay(SEQ_SE_SELECT1);
                }
            }
            work->cursorShown = FALSE;
        } else if (work->action == ACTION_TOUCH_DECIDE) {
            if (PokedexHabitat_GetSpecies(work, work->cursor) >= 0) {
                PokedexHabitatGraphic_AnimateIcon(&work->graphic, work->cursor, TRUE);
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            }
            work->cursorShown = FALSE;
        } else {
            PokedexHabitat_SetCursor(work, work->cursor, TRUE);
            if (work->action != ACTION_NONE && old != work->cursor) {
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
            }
        }

        if (PokedexHabitat_GetSpecies(work, work->cursor) >= 0) {
            PokedexHabitat_ShowInfoButton(work, TRUE, TRUE);
        } else {
            PokedexHabitat_ShowInfoButton(work, FALSE, TRUE);
        }
        work->step++;
    }
        // fallthrough
    case MOVE_CURSOR_STEP_DONE:
        PokedexHabitat_SetSequence(work, SEQUENCE_CURSOR, ACTION_NONE);
        break;
    }
}

enum {
    AWARD_STEP_AREA_MESSAGE,
    AWARD_STEP_WAIT_JINGLE,
    AWARD_STEP_WAIT_INPUT,
    AWARD_STEP_STAMP,
    AWARD_STEP_WAIT_STAMP,
    AWARD_STEP_SAVE,
    AWARD_STEP_DONE,
};

// Stamps the area: with the message and the jingle for the whole area, then the stamp of the kind of habitat
static void PokedexHabitat_SequenceAward(PokedexHabitatWork *work) {
    PokedexHabitatArea *area;
    CellActor *actor;

    switch (work->step) {
    case AWARD_STEP_AREA_MESSAGE:
        if (work->award == AWARD_AREA) {
            StringBuf *stringBuffer;
            StringBuf *format;

            area = PokedexHabitat_GetArea(work);
            loadLocationNameToStringBuffer(work->wordSet, 0,
                                           ZoneData_GetPlaceNameID(PokedexHabitat_GetArea(work)->zone));
            stringBuffer = GFL_StringBufCreate(0x100, HEAPID_POKEDEX_HABITAT);
            format =
                GFL_MessageDataLoadStringBufferNew(work->messageData, PokedexHabitat_Text_YouveRegisteredEveryPokemon);
            GFL_WordSetFormatStringBuffer(work->wordSet, stringBuffer, format);
            PokedexHabitatSave_SetCaughtMessageShown(work->habitat);
            PokedexHabitatGraphic_CreateMessageWindow(&work->graphic, 10, 5);
            PokedexHabitatGraphic_StartMessage(stringBuffer, &work->graphic);
            GFL_StringBufFree(format);
            GFL_StringBufFree(stringBuffer);
            GFL_SoundBGMPush();
            GFL_SoundBGMPlay(SEQ_ME_ZUKAN_01, 0xffff);
            PokedexHabitatSave_SetHabitatFlag(work->habitat, PokedexHabitat_GetHabitatIndex(area->zone));
            work->step++;
        } else {
            work->step = AWARD_STEP_STAMP;
        }
        break;
    case AWARD_STEP_WAIT_JINGLE:
        if (!GFL_SoundBGMIsPlaying() && PokedexHabitatGraphic_GetMessageState(&work->graphic) == PRINT_STREAM_DONE) {
            PokedexHabitatGraphic_WaitMessage(&work->graphic);
            work->step++;
        }
        break;
    case AWARD_STEP_WAIT_INPUT:
        if ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed() == TRUE) {
            u32 award;
            int habitat;
            PokedexHabitatType type;

            area = PokedexHabitat_GetArea(work);
            GFL_SoundBGMPop();
            PokedexHabitatGraphic_CloseMessage(&work->graphic);
            award = PokedexHabitat_GetAward(work);
            habitat = PokedexHabitat_GetHabitatIndex(area->zone);
            for (type = POKEDEX_HABITAT_KIND_LAND; type < POKEDEX_HABITAT_KIND_COUNT; type++) {
                PokedexHabitatSave_SetHabitatField(work->habitat, habitat, type, AWARD_CAUGHT);
            }
            if (award != AWARD_NONE) {
                work->step++;
            } else {
                PokedexHabitat_UpdateNewMarks(work);
                PokedexHabitat_SetSequence(work, SEQUENCE_LIST, ACTION_NONE);
                work->step = AWARD_STEP_DONE;
            }
        }
        break;
    case AWARD_STEP_STAMP:
        actor = PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_STAMP);
        if (work->award == AWARD_CAUGHT || work->award == AWARD_AREA) {
            PokedexHabitatGraphic_StartActorAnim(&work->graphic, POKEDEX_HABITAT_OBJ_STAMP, 26);
        } else {
            PokedexHabitatGraphic_StartActorAnim(&work->graphic, POKEDEX_HABITAT_OBJ_STAMP, 27);
        }
        CellActor_SetBgPriority(actor, 0);
        work->timer = 0;
        work->step++;
        break;
    case AWARD_STEP_WAIT_STAMP:
        actor = PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_STAMP);
        if (work->timer == 19) {
            GFL_SoundSEPlay(SEQ_SE_SW_ZUKANSTUMP_01);
        }
        work->timer++;
        if (!CellActor_IsAnimActive(actor)) {
            CellActor_SetBgPriority(actor, 1);
            work->step++;
        }
        break;
    case AWARD_STEP_SAVE:
        area = PokedexHabitat_GetArea(work);
        if (work->award != AWARD_AREA) {
            int habitat = PokedexHabitat_GetHabitatIndex(area->zone);

            PokedexHabitatSave_SetHabitatField(work->habitat, habitat, work->type, work->award);
        }
        PokedexHabitat_UpdateNewMarks(work);
        work->step++;
        if (work->award == AWARD_CAUGHT && PokedexHabitatSave_IsCaughtMessageShown(work->habitat) != TRUE) {
            PokedexHabitat_SetSequence(work, SEQUENCE_ALL_COMPLETE, ACTION_NONE);
        } else if (work->award == AWARD_SEEN && PokedexHabitatSave_IsSeenMessageShown(work->habitat) != TRUE) {
            PokedexHabitat_SetSequence(work, SEQUENCE_ALL_COMPLETE, ACTION_NONE);
        } else {
            PokedexHabitat_SetSequence(work, SEQUENCE_LIST, ACTION_NONE);
        }
        break;
    }
}

enum {
    ALL_COMPLETE_STEP_PRINT,
    ALL_COMPLETE_STEP_WAIT,
    ALL_COMPLETE_STEP_CLOSE,
};

// The message of the first stamp of each kind
static void PokedexHabitat_SequenceAllComplete(PokedexHabitatWork *work) {
    StringBuf *stringBuffer;

    switch (work->step) {
    case ALL_COMPLETE_STEP_PRINT:
        if (work->award == AWARD_CAUGHT) {
            stringBuffer =
                GFL_MessageDataLoadStringBufferNew(work->messageData, PokedexHabitat_Text_WhenAllPokemonHabitat_2);
            PokedexHabitatSave_SetCaughtMessageShown(work->habitat);
        } else {
            stringBuffer =
                GFL_MessageDataLoadStringBufferNew(work->messageData, PokedexHabitat_Text_WhenAllPokemonHabitat);
            PokedexHabitatSave_SetSeenMessageShown(work->habitat);
        }
        PokedexHabitatGraphic_CreateMessageWindow(&work->graphic, 8, 9);
        PokedexHabitatGraphic_StartMessage(stringBuffer, &work->graphic);
        GFL_StringBufFree(stringBuffer);
        work->step++;
        break;
    case ALL_COMPLETE_STEP_WAIT:
        if (PokedexHabitatGraphic_GetMessageState(&work->graphic) == PRINT_STREAM_DONE) {
            PokedexHabitatGraphic_WaitMessage(&work->graphic);
            work->step++;
        }
        break;
    case ALL_COMPLETE_STEP_CLOSE: {
        PokedexHabitatArea *area = PokedexHabitat_GetArea(work);

        PokedexHabitatGraphic_CloseMessage(&work->graphic);
        PokedexHabitat_SetSequence(work, SEQUENCE_LIST, ACTION_NONE);
        work->step++;
        break;
    }
    }
}

// Prints what lives in the area's kind of habitat, and in which season if they differ
static void PokedexHabitat_PrintHabitat(PokedexHabitatWork *work) {
    PokedexHabitatArea *area = PokedexHabitat_GetArea(work);
    u16 placeName = ZoneData_GetPlaceNameID(area->zone);
    u32 message;
    StringBuf *stringBuffer;
    StringBuf *format;

    if (work->empty == FALSE) {
        message = PokedexHabitat_GetHabitatMessage(work->type, area->landKind);
    } else {
        message = PokedexHabitat_Text_NoPokemonLivesHere;
    }
    if (area->values[work->type] == 1) {
        message += work->season + 1;
    }
    loadLocationNameToStringBuffer(work->wordSet, 0, placeName);
    stringBuffer = GFL_StringBufCreate(0x100, HEAPID_POKEDEX_HABITAT);
    format = GFL_MessageDataLoadStringBufferNew(work->messageData, message);
    GFL_WordSetFormatStringBuffer(work->wordSet, stringBuffer, format);
    PokedexHabitatGraphic_Print(POKEDEX_HABITAT_WINDOW_MAIN, stringBuffer, &work->graphic, 12, 4, 240, 32,
                                PRINT_COLOR(1, 2, 15));
    GFL_StringBufFree(format);
    GFL_StringBufFree(stringBuffer);
}

static u32 PokedexHabitat_GetHabitatMessage(u32 type, u32 land) {
    u32 landMessages[] = {
        PokedexHabitat_Text_PokemonLivingTallGrass, PokedexHabitat_Text_PokemonLivingSand,
        PokedexHabitat_Text_PokemonLivingSwamp,     PokedexHabitat_Text_PokemonLivingPlace,
        PokedexHabitat_Text_PokemonLivingPlace_2,   PokedexHabitat_Text_PokemonLivingLand,
        PokedexHabitat_Text_NoPokemonLivesHere,
    };

    return PokedexHabitat_ChooseMessage(type, land, landMessages, PokedexHabitat_Text_PokemonCatchWhileSurfing,
                                        PokedexHabitat_Text_PokemonCatchByFishing);
}

static u32 PokedexHabitat_ChooseMessage(u32 type, u32 land, const u32 *landMessages, u32 water, u32 fishing) {
    u32 message = 0;

    if (type == POKEDEX_HABITAT_KIND_LAND) {
        message = landMessages[land];
    } else if (type == POKEDEX_HABITAT_KIND_WATER) {
        message = water;
    } else if (type == POKEDEX_HABITAT_KIND_FISHING) {
        message = fishing;
    }
    return message;
}

static void PokedexHabitat_PrintInfoLabel(PokedexHabitatWork *work, u16 color) {
    StringBuf *stringBuffer = GFL_MessageDataLoadStringBufferNew(work->messageData, PokedexHabitat_Text_Info);

    PokedexHabitatGraphic_Print(POKEDEX_HABITAT_WINDOW_MAIN, stringBuffer, &work->graphic, 124, 172, 96, 16, color);
    GFL_StringBufFree(stringBuffer);
}

static void PokedexHabitat_ClearInfoLabel(PokedexHabitatWork *work) {
    PokedexHabitatGraphic_ClearArea(POKEDEX_HABITAT_WINDOW_MAIN, &work->graphic, 124, 172, 96, 16);
}

static void PokedexHabitat_PrintAreaName(PokedexHabitatWork *work) {
    StringBuf *stringBuffer;
    StringBuf *format;

    loadLocationNameToStringBuffer(work->wordSet, 0, ZoneData_GetPlaceNameID(PokedexHabitat_GetArea(work)->zone));
    stringBuffer = GFL_StringBufCreate(0x100, HEAPID_POKEDEX_HABITAT);
    format = GFL_MessageDataLoadStringBufferNew(work->messageData, PokedexHabitat_Text_Empty_6);
    GFL_WordSetFormatStringBuffer(work->wordSet, stringBuffer, format);
    PokedexHabitatGraphic_Print(POKEDEX_HABITAT_WINDOW_SUB, stringBuffer, &work->graphic, 8, 4, 256, 16,
                                PRINT_COLOR(14, 15, 0));
    GFL_StringBufFree(format);
    GFL_StringBufFree(stringBuffer);
}

static PokedexHabitatArea *PokedexHabitat_GetArea(PokedexHabitatWork *work) {
    return &work->param->areas[work->area];
}

// Lists the Pokémon of the area's kind of habitat and season that the player has seen, and asks for their icons
static void PokedexHabitat_LoadSpecies(PokedexHabitatWork *work) {
    u8 count = 0;
    int i;
    u8 unseen = 0;
    PokedexHabitatArea *area = PokedexHabitat_GetArea(work);
    PokedexHabitatSpecies *list;

    MI_CpuFill8(work->species, 0, sizeof(work->species));
    list = area->species;
    for (i = 0; i < POKEDEX_HABITAT_ICON_COUNT; i++) {
        PokedexHabitatSpecies *species = &list[i];

        if (species->status != STATUS_NONE && species->present[work->season][work->type] != 0) {
            if (species->status >= STATUS_SEEN) {
                u32 sex;
                u32 form;
                u32 rare;

                PokemonDex_GetShownSexRareForm(work->pokedex, species->species, &sex, &rare, &form,
                                               HEAPID_POKEDEX_HABITAT);
                if (PokemonDex_HasSeenVariant(work->pokedex, species->species, sex, rare,
                                              species->other[work->season][work->type]) == TRUE) {
                    form = species->other[work->season][work->type];
                }
                PokedexHabitatGraphic_RequestIcon(&work->graphic, species->species, form, sex, count);
                PokedexHabitatGraphic_SetCellPalette(&work->graphic, count, POKEDEX_HABITAT_CELL_FILLED);
                work->species[count] = species->species;
                if (species->status == STATUS_SEEN) {
                    PokedexHabitatGraphic_SetMark(&work->graphic, count, POKEDEX_HABITAT_MARK_SEEN);
                } else if (species->status == STATUS_CAUGHT) {
                    PokedexHabitatGraphic_SetMark(&work->graphic, count, POKEDEX_HABITAT_MARK_CAUGHT);
                }
                count++;
            } else {
                unseen++;
            }
        }
    }
    if (unseen == 0 && count == 0) {
        work->empty = TRUE;
    } else {
        work->empty = FALSE;
    }
    for (i = count; i < POKEDEX_HABITAT_ICON_COUNT; i++) {
        PokedexHabitatGraphic_SetIconVisible(&work->graphic, i, FALSE);
        PokedexHabitatGraphic_SetCellPalette(&work->graphic, i, POKEDEX_HABITAT_CELL_EMPTY);
        PokedexHabitatGraphic_SetMark(&work->graphic, i, POKEDEX_HABITAT_MARK_NONE);
    }
    work->speciesCount = count;
}

static void PokedexHabitat_UpdateTabs(PokedexHabitatWork *work) {
    if (work->type == POKEDEX_HABITAT_KIND_LAND) {
        PokedexHabitatGraphic_SetTab(&work->graphic, POKEDEX_HABITAT_KIND_LAND, POKEDEX_HABITAT_TAB_CHOSEN);
    } else if (work->typeShown[POKEDEX_HABITAT_KIND_LAND] == TRUE) {
        PokedexHabitatGraphic_SetTab(&work->graphic, POKEDEX_HABITAT_KIND_LAND, POKEDEX_HABITAT_TAB_SHOWN);
    } else {
        PokedexHabitatGraphic_SetTab(&work->graphic, POKEDEX_HABITAT_KIND_LAND, POKEDEX_HABITAT_TAB_HIDDEN);
    }
    if (work->type == POKEDEX_HABITAT_KIND_WATER) {
        PokedexHabitatGraphic_SetTab(&work->graphic, POKEDEX_HABITAT_KIND_WATER, POKEDEX_HABITAT_TAB_CHOSEN);
    } else if (work->typeShown[POKEDEX_HABITAT_KIND_WATER] == TRUE) {
        PokedexHabitatGraphic_SetTab(&work->graphic, POKEDEX_HABITAT_KIND_WATER, POKEDEX_HABITAT_TAB_SHOWN);
    } else {
        PokedexHabitatGraphic_SetTab(&work->graphic, POKEDEX_HABITAT_KIND_WATER, POKEDEX_HABITAT_TAB_HIDDEN);
    }
    if (work->type == POKEDEX_HABITAT_KIND_FISHING) {
        PokedexHabitatGraphic_SetTab(&work->graphic, POKEDEX_HABITAT_KIND_FISHING, POKEDEX_HABITAT_TAB_CHOSEN);
    } else if (work->typeShown[POKEDEX_HABITAT_KIND_FISHING] == TRUE) {
        PokedexHabitatGraphic_SetTab(&work->graphic, POKEDEX_HABITAT_KIND_FISHING, POKEDEX_HABITAT_TAB_SHOWN);
    } else {
        PokedexHabitatGraphic_SetTab(&work->graphic, POKEDEX_HABITAT_KIND_FISHING, POKEDEX_HABITAT_TAB_HIDDEN);
    }
    PokedexHabitatGraphic_RequestPalette(&work->graphic, work->type);
    PokedexHabitat_UpdateNewMarks(work);
    PokedexHabitat_PrintHabitat(work);
}

static void PokedexHabitat_UpdateNewMarks(PokedexHabitatWork *work) {
    PokedexHabitat_UpdateNewMark(work, POKEDEX_HABITAT_KIND_LAND,
                                 PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_NEW));
    PokedexHabitat_UpdateNewMark(work, POKEDEX_HABITAT_KIND_WATER,
                                 PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_NEW + 1));
    PokedexHabitat_UpdateNewMark(work, POKEDEX_HABITAT_KIND_FISHING,
                                 PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_NEW + 2));
}

// Marks the tab of a kind of habitat that has a stamp to give
static void PokedexHabitat_UpdateNewMark(PokedexHabitatWork *work, u32 type, CellActor *actor) {
    if (work->typeShown[type] == TRUE) {
        if (PokedexHabitat_GetTypeAward(work, type) != AWARD_NONE) {
            CellActor_SetVisible(actor, TRUE);
        } else {
            CellActor_SetVisible(actor, FALSE);
        }
    } else {
        CellActor_SetVisible(actor, FALSE);
    }
}

static void PokedexHabitat_UpdateList(PokedexHabitatWork *work) {
    PokedexHabitatArea *area = PokedexHabitat_GetArea(work);

    if (work->typeShown[work->type] == FALSE) {
        PokedexHabitat_SkipType(work, TRUE);
    }
    PokedexHabitat_LoadSpecies(work);
    // The seasons' arrows show only where the seasons differ
    CellActor_SetVisible(PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_SEASON_LEFT),
                         area->values[work->type]);
    CellActor_SetVisible(PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_SEASON_RIGHT),
                         area->values[work->type]);
}

// Takes the cursor off its cell, and shows or hides it on another
static void PokedexHabitat_SetCursor(PokedexHabitatWork *work, int cell, BOOL shown) {
    if (shown == TRUE) {
        PokedexHabitatGraphic_SetCellPalette(&work->graphic, work->cursor, POKEDEX_HABITAT_CELL_CURSOR);
    } else {
        PokedexHabitatGraphic_SetCellPalette(&work->graphic, work->cursor, POKEDEX_HABITAT_CELL_FILLED);
    }
    if (PokedexHabitat_GetSpecies(work, cell) >= 0) {
        PokedexHabitatGraphic_AnimateIcon(&work->graphic, cell, shown);
    }
    work->cursorShown = shown;
}

// Finds which kinds of habitat the area has, and how many of each one's Pokémon the player has
static void PokedexHabitat_CheckTypes(PokedexHabitatWork *work) {
    int type;
    int i;
    int season;
    PokedexHabitatSpecies *species = PokedexHabitat_GetArea(work)->species;

    MI_CpuFill8(work->typeShown, 0, sizeof(work->typeShown));
    for (type = 0; type < POKEDEX_HABITAT_KIND_COUNT; type++) {
        BOOL seen = TRUE;
        BOOL caught = TRUE;

        for (i = 0; i < POKEDEX_HABITAT_ICON_COUNT; i++) {
            if (species[i].status >= STATUS_UNSEEN) {
                for (season = 0; season < SEASON_COUNT; season++) {
                    if (species[i].present[season][type] == 1) {
                        work->typeShown[type] = TRUE;
                        if (species[i].status == STATUS_UNSEEN) {
                            seen = FALSE;
                            caught = FALSE;
                        } else if (species[i].status == STATUS_SEEN) {
                            caught = FALSE;
                        }
                    }
                }
            }
        }
        if (caught == TRUE) {
            work->typeState[type] = AWARD_CAUGHT;
        } else if (seen == TRUE) {
            work->typeState[type] = AWARD_SEEN;
        } else {
            work->typeState[type] = AWARD_NONE;
        }
    }
    if (work->areaCount <= 1) {
        CellActor_SetVisible(PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_AREA_UP), FALSE);
        CellActor_SetVisible(PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_AREA_DOWN), FALSE);
    }
}

static void PokedexHabitat_HideListButtons(PokedexHabitatWork *work) {
    CellActor *actor;

    actor = PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_TAB + POKEDEX_HABITAT_KIND_LAND);
    CellActor_SetVisible(actor, FALSE);
    actor = PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_TAB + POKEDEX_HABITAT_KIND_WATER);
    CellActor_SetVisible(actor, FALSE);
    actor = PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_TAB + POKEDEX_HABITAT_KIND_FISHING);
    CellActor_SetVisible(actor, FALSE);
    actor = PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_AREA_UP);
    CellActor_SetVisible(actor, FALSE);
    actor = PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_AREA_DOWN);
    CellActor_SetVisible(actor, FALSE);
    actor = PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_SHORTCUT);
    CellActor_SetVisible(actor, FALSE);
    actor = PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_EXIT);
    CellActor_SetVisible(actor, FALSE);
    PokedexHabitatGraphic_SetNewMarksVisible(&work->graphic, FALSE);
    actor = PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_INFO);
    CellActor_SetVisible(actor, TRUE);
    actor = PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_SEASON_LEFT);
    CellActor_SetVisible(actor, FALSE);
    actor = PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_SEASON_RIGHT);
    CellActor_SetVisible(actor, FALSE);
}

static void PokedexHabitat_ShowListButtons(PokedexHabitatWork *work) {
    PokedexHabitatArea *area = PokedexHabitat_GetArea(work);

    CellActor_SetVisible(
        PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_TAB + POKEDEX_HABITAT_KIND_LAND),
        work->typeShown[POKEDEX_HABITAT_KIND_LAND]);
    CellActor_SetVisible(
        PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_TAB + POKEDEX_HABITAT_KIND_WATER),
        work->typeShown[POKEDEX_HABITAT_KIND_WATER]);
    CellActor_SetVisible(
        PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_TAB + POKEDEX_HABITAT_KIND_FISHING),
        work->typeShown[POKEDEX_HABITAT_KIND_FISHING]);
    if (work->areaCount > 1) {
        CellActor_SetVisible(PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_AREA_UP), TRUE);
        CellActor_SetVisible(PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_AREA_DOWN), TRUE);
    } else {
        CellActor_SetVisible(PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_AREA_UP), FALSE);
        CellActor_SetVisible(PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_AREA_DOWN), FALSE);
    }
    CellActor_SetVisible(PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_SHORTCUT), TRUE);
    CellActor_SetVisible(PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_EXIT), TRUE);
    CellActor_SetVisible(PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_SEASON_LEFT),
                         area->values[work->type]);
    CellActor_SetVisible(PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_SEASON_RIGHT),
                         area->values[work->type]);
    CellActor_SetVisible(PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_INFO), FALSE);
    PokedexHabitat_UpdateNewMarks(work);
    PokedexHabitat_ClearInfoLabel(work);
}

static void PokedexHabitat_UpdateMap(PokedexHabitatWork *work) {
    PokedexHabitatGraphic_SetArea(&work->graphic, PokedexHabitat_GetArea(work)->zone);
    PokedexHabitatGraphic_UpdatePlayerMarker(&work->graphic);
    PokedexHabitat_PrintAreaName(work);
}

static void PokedexHabitat_SetResult(PokedexHabitatWork *work, u32 result) {
    work->param->result = result;
}

// Starts on the area, the season and the kind of habitat that the save has
static void PokedexHabitat_LoadSave(PokedexHabitatWork *work) {
    int i;
    GameData *gameData = work->param->gameData;
    PokemonDexSave *pokedex = GameData_GetPokedex(gameData);
    PokedexHabitatSave *habitat = SaveControl_GetPokedexHabitatSave(GameData_GetSaveControl(gameData));
    u16 zone = PokedexHabitatSave_GetZone(habitat);

    work->pokedex = pokedex;
    work->habitat = habitat;
    work->areaCount = work->param->count;
    work->area = 0;
    for (i = 0; i < work->areaCount; i++) {
        if (zone == work->param->areas[i].zone) {
            work->area = i;
        }
    }
    work->chosenType = PokedexHabitatSave_GetType(work->habitat);
    work->season = PokedexHabitatSave_GetSeason(work->habitat);
    work->type = work->chosenType;
}

// The species in a cell, or -1
static int PokedexHabitat_GetSpecies(PokedexHabitatWork *work, u8 cell) {
    PokedexHabitatArea *area = PokedexHabitat_GetArea(work);
    int species = work->species[cell];

    if (species == 0) {
        species = -1;
    }
    return species;
}

// The stamp that the area has yet to be given, an AWARD_*
static u32 PokedexHabitat_GetAward(PokedexHabitatWork *work) {
    PokedexHabitatArea *area = PokedexHabitat_GetArea(work);

    if (area->complete == TRUE &&
        PokedexHabitatSave_IsHabitatFlagSet(work->habitat, PokedexHabitat_GetHabitatIndex(area->zone)) == FALSE) {
        return AWARD_AREA;
    }
    return PokedexHabitat_GetTypeAward(work, work->type);
}

static u32 PokedexHabitat_GetTypeAward(PokedexHabitatWork *work, u32 type) {
    PokedexHabitatArea *area = PokedexHabitat_GetArea(work);
    int done = PokedexHabitatSave_GetHabitatField(work->habitat, PokedexHabitat_GetHabitatIndex(area->zone), type);
    u32 *state = area->states;

    state += type;
    if (done < (int)*state) {
        return *state;
    }
    return AWARD_NONE;
}

static void PokedexHabitat_SetAward(PokedexHabitatWork *work, u32 award) {
    work->award = award;
}

static int PokedexHabitat_GetHabitatIndex(u16 zone) {
    int i;

    // POKEDEX_HABITAT_COUNT areas; save/pokedex_habitat_savedata.h defines that name again, as the save's 70 slots
    for (i = 0; i < (int)NELEMS(sPokedexHabitatAreas); i++) {
        if (zone == sPokedexHabitatAreas[i].zone) {
            return i;
        }
    }
    return 0;
}

static void PokedexHabitat_ToggleShortcut(PokedexHabitatWork *work) {
    GameData *gameData = work->param->gameData;

    if (GameData_IsShortcutRegistered(gameData, SHORTCUT_POKEDEX_HABITAT) == TRUE) {
        GameData_SetKeyItemRegistration(gameData, SHORTCUT_POKEDEX_HABITAT, FALSE);
        PokedexHabitatGraphic_StartActorAnim(&work->graphic, POKEDEX_HABITAT_OBJ_SHORTCUT, 6);
    } else {
        GameData_SetKeyItemRegistration(gameData, SHORTCUT_POKEDEX_HABITAT, TRUE);
        PokedexHabitatGraphic_StartActorAnim(&work->graphic, POKEDEX_HABITAT_OBJ_SHORTCUT, 7);
    }
}

static void PokedexHabitat_UpdateShortcut(PokedexHabitatWork *work) {
    if (GameData_IsShortcutRegistered(work->param->gameData, SHORTCUT_POKEDEX_HABITAT) == TRUE) {
        PokedexHabitatGraphic_StartActorAnim(&work->graphic, POKEDEX_HABITAT_OBJ_SHORTCUT, 7);
    } else {
        PokedexHabitatGraphic_StartActorAnim(&work->graphic, POKEDEX_HABITAT_OBJ_SHORTCUT, 6);
    }
}

static BOOL PokedexHabitat_HasSeveralTypes(PokedexHabitatWork *work) {
    int count = 0;
    int i;

    for (i = 0; i < POKEDEX_HABITAT_KIND_COUNT; i++) {
        if (work->typeShown[i] == TRUE) {
            count++;
        }
    }
    return count > 1 ? TRUE : FALSE;
}

// Shows the button that opens the Pokédex on the cursor's Pokémon, or hides it
static void PokedexHabitat_ShowInfoButton(PokedexHabitatWork *work, BOOL known, BOOL shown) {
    CellActor *actor = PokedexHabitatGraphic_GetActor(&work->graphic, POKEDEX_HABITAT_OBJ_INFO);

    if (shown == FALSE) {
        PokedexHabitat_ClearInfoLabel(work);
        CellActor_SetVisible(actor, FALSE);
    } else {
        CellActor_SetVisible(actor, TRUE);
        if (known == TRUE) {
            PokedexHabitat_PrintInfoLabel(work, PRINT_COLOR(15, 1, 2));
            PokedexHabitatGraphic_StartActorAnim(&work->graphic, POKEDEX_HABITAT_OBJ_INFO, 28);
        } else {
            PokedexHabitat_PrintInfoLabel(work, PRINT_COLOR(2, 1, 0));
            PokedexHabitatGraphic_StartActorAnim(&work->graphic, POKEDEX_HABITAT_OBJ_INFO, 41);
        }
    }
}

// Defined after the functions: the ROM has it ahead of PokedexHabitat_SequenceChangeType's table of the same size
const GameProcFunctions PokedexHabitat_ProcFunctions = {
    PokedexHabitat_ProcInit,
    PokedexHabitat_ProcMain,
    PokedexHabitat_ProcEnd,
};
