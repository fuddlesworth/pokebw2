#include "types.h"
#include "app/box/box_main.h"
#include "app/box/box_search.h"
#include "app/box/box_search_graphic.h"
#include "app/ui/ui_frame_list.h"
#include "app/ui/ui_scene.h"
#include "app/ui/ui_touch_bar.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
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
#include "pml/pml_pokemon_personal.h"
#include "system/game/game_data.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_cursor_move.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"
#include "text/system/box.h"

// The PC box's Pokémon search: lists to pick a species by its first letter, a nature, an ability by its first letter,
// the sex, the held item and the markings that the box's Pokémon are filtered by. Names are ours

// What the search's lists are of
// 6 and 7 are unused
enum {
    LIST_SPECIES,
    LIST_NATURE,
    LIST_ABILITY,
    LIST_SEX,
    LIST_ITEM,
    LIST_MARKING,
    LIST_SPECIES_LETTER = 8,
    LIST_LETTER,
    LIST_ABILITY_LETTER,
    LIST_LETTER_2,
};

// The criteria of Box2SearchParam that SetCriterion sets
enum {
    CRITERION_SPECIES,
    CRITERION_ITEM,
    CRITERION_NATURE,
    CRITERION_ABILITY,
    CRITERION_SEX,
    CRITERION_MARKS,
    CRITERION_ACTIVE,
};

// 6 to 8 and 18 to 20 have no sequence function
enum {
    BOX_SEARCH_SEQUENCE_MAIN_MENU_START = 0,
    BOX_SEARCH_SEQUENCE_MAIN_MENU = 1,
    BOX_SEARCH_SEQUENCE_UNUSED1 = 2,
    BOX_SEARCH_SEQUENCE_SPECIES_LETTER_OPEN = 3,
    BOX_SEARCH_SEQUENCE_SPECIES_LETTER_LIST = 4,
    BOX_SEARCH_SEQUENCE_SPECIES_LETTER_CLOSE = 5,
    BOX_SEARCH_SEQUENCE_SPECIES_OPEN = 9,
    BOX_SEARCH_SEQUENCE_SPECIES_LIST = 10,
    BOX_SEARCH_SEQUENCE_SPECIES_CLOSE = 11,
    BOX_SEARCH_SEQUENCE_NATURE_OPEN = 12,
    BOX_SEARCH_SEQUENCE_NATURE_LIST = 13,
    BOX_SEARCH_SEQUENCE_NATURE_CLOSE = 14,
    BOX_SEARCH_SEQUENCE_ABILITY_LETTER_OPEN = 15,
    BOX_SEARCH_SEQUENCE_ABILITY_LETTER_LIST = 16,
    BOX_SEARCH_SEQUENCE_ABILITY_LETTER_CLOSE = 17,
    BOX_SEARCH_SEQUENCE_ABILITY_OPEN = 21,
    BOX_SEARCH_SEQUENCE_ABILITY_LIST = 22,
    BOX_SEARCH_SEQUENCE_ABILITY_CLOSE = 23,
    BOX_SEARCH_SEQUENCE_SEX_OPEN = 24,
    BOX_SEARCH_SEQUENCE_SEX_LIST = 25,
    BOX_SEARCH_SEQUENCE_SEX_CLOSE = 26,
    BOX_SEARCH_SEQUENCE_ITEM_OPEN = 27,
    BOX_SEARCH_SEQUENCE_ITEM_LIST = 28,
    BOX_SEARCH_SEQUENCE_ITEM_CLOSE = 29,
    BOX_SEARCH_SEQUENCE_MARKING_OPEN = 30,
    BOX_SEARCH_SEQUENCE_MARKING_LIST = 31,
    BOX_SEARCH_SEQUENCE_MARKING_CLOSE = 32,
    BOX_SEARCH_SEQUENCE_SEARCH_ON = 33,
    BOX_SEARCH_SEQUENCE_SEARCH_OFF = 34,
    BOX_SEARCH_SEQUENCE_CLEAR_CRITERIA = 35,
    BOX_SEARCH_SEQUENCE_UNUSED2 = 36,
    BOX_SEARCH_SEQUENCE_LIST_WAIT = 37,
    BOX_SEARCH_SEQUENCE_LIST_ARROW_WAIT = 38,
    BOX_SEARCH_SEQUENCE_END = 39,
    BOX_SEARCH_SEQUENCE_BUTTON_ANIM_WAIT = 40,
    BOX_SEARCH_SEQUENCE_START_CHOSEN_LIST = 41,
};

typedef struct {
    u32 bg;
    u8 x;
    u8 y;
    u8 width;
    u8 height;
    u16 palette;
    u16 color;
} BoxSearchWindowData;

typedef struct {
    u8 x;
    u8 y;
    u8 anim;
    u8 bgPriority;
    u8 visible;
    u8 res;
    u8 unk6;
} BoxSearchActorData;

typedef int (*BoxSearchSequenceFunction)(BoxSearchWork *work, int seq);

// Positions in sMainMenuCursorData; Return is the touch-bar action.
enum {
    BOX_SEARCH_MENU_SPECIES = 0,
    BOX_SEARCH_MENU_NATURE = 1,
    BOX_SEARCH_MENU_ABILITY = 2,
    BOX_SEARCH_MENU_GENDER = 3,
    BOX_SEARCH_MENU_ITEM = 4,
    BOX_SEARCH_MENU_MARKINGS = 5,
    BOX_SEARCH_MENU_CLEAR = 6,
    BOX_SEARCH_MENU_SEARCH_ON = 7,
    BOX_SEARCH_MENU_SEARCH_OFF = 8,
    BOX_SEARCH_MENU_RETURN = 9,
};

// Indices in sWindowData
enum {
    BOX_SEARCH_WINDOW_TITLE = 0,
    BOX_SEARCH_WINDOW_SPECIES_BUTTON = 1,
    BOX_SEARCH_WINDOW_NATURE_BUTTON = 2,
    BOX_SEARCH_WINDOW_ABILITY_BUTTON = 3,
    BOX_SEARCH_WINDOW_GENDER_BUTTON = 4,
    BOX_SEARCH_WINDOW_ITEM_BUTTON = 5,
    BOX_SEARCH_WINDOW_MARKING_BUTTON = 6,
    BOX_SEARCH_WINDOW_SPECIES = 7,
    BOX_SEARCH_WINDOW_NATURE = 8,
    BOX_SEARCH_WINDOW_ABILITY = 9,
    BOX_SEARCH_WINDOW_GENDER = 10,
    BOX_SEARCH_WINDOW_ITEM = 11,
    BOX_SEARCH_WINDOW_MARKINGS = 12,
    BOX_SEARCH_WINDOW_FILTER_LABEL = 13,
    BOX_SEARCH_WINDOW_INFO = 14,
    BOX_SEARCH_WINDOW_LIST_TITLE = 15,
    BOX_SEARCH_WINDOW_CHOICE = 16,
};

// Indices into strings; the title depends on the PC mode.
enum {
    BOX_SEARCH_STRING_SPECIES = 0,
    BOX_SEARCH_STRING_NATURE = 1,
    BOX_SEARCH_STRING_ABILITY = 2,
    BOX_SEARCH_STRING_GENDER = 3,
    BOX_SEARCH_STRING_ITEM = 4,
    BOX_SEARCH_STRING_MARKINGS = 5,
    BOX_SEARCH_STRING_ANY = 6,
    BOX_SEARCH_STRING_FILTER_LABEL = 7,
    BOX_SEARCH_STRING_TITLE = 8,
};

// Actor groups in sSearchActorData; -1 selects the return touch bar.
// 12 to 19 are BOX_SEARCH_ACTOR_LIST_MARKER_FIRST + 1 to 8; 23 to 26 are BOX_SEARCH_ACTOR_CRITERION_MARK_FIRST + 1 to
// 4; 29 to 32 are BOX_SEARCH_ACTOR_LIST_MARK_FIRST + 1 to 4
enum {
    BOX_SEARCH_ACTOR_SPECIES_BUTTON = 0,
    BOX_SEARCH_ACTOR_NATURE_BUTTON = 1,
    BOX_SEARCH_ACTOR_ABILITY_BUTTON = 2,
    BOX_SEARCH_ACTOR_GENDER_BUTTON = 3,
    BOX_SEARCH_ACTOR_ITEM_BUTTON = 4,
    BOX_SEARCH_ACTOR_MARKING_BUTTON = 5,
    BOX_SEARCH_ACTOR_CLEAR_BUTTON = 6,
    BOX_SEARCH_ACTOR_ON_BUTTON = 7,
    BOX_SEARCH_ACTOR_OFF_BUTTON = 8,
    BOX_SEARCH_ACTOR_ON_INDICATOR = 9,
    BOX_SEARCH_ACTOR_OFF_INDICATOR = 10,
    BOX_SEARCH_ACTOR_LIST_MARKER_FIRST = 11,
    BOX_SEARCH_ACTOR_LIST_MARKER_LAST = 20,
    BOX_SEARCH_ACTOR_SCROLL_BAR = 21,
    BOX_SEARCH_ACTOR_CRITERION_MARK_FIRST = 22,
    BOX_SEARCH_ACTOR_CRITERION_MARK_LAST = 27,
    BOX_SEARCH_ACTOR_LIST_MARK_FIRST = 28,
    BOX_SEARCH_ACTOR_LIST_MARK_LAST = 33,
    BOX_SEARCH_ACTOR_ARROW_UP = 34,
    BOX_SEARCH_ACTOR_ARROW_DOWN = 35,
    BOX_SEARCH_ACTOR_RETURN = -1,
};

// Indices into sBg3Screens.
enum {
    BOX_SEARCH_SCREEN_MAIN_MENU = 0,
    BOX_SEARCH_SCREEN_LONG_LIST = 1,
    BOX_SEARCH_SCREEN_SHORT_LIST = 2,
};

// Placement of the horizontal criterion-mark group.
enum {
    BOX_SEARCH_MARK_LAYOUT_MAIN_MENU = 0,
    BOX_SEARCH_MARK_LAYOUT_LIST = 1,
};

// GameProc_Main phases around the search dispatcher.
enum {
    BOX_SEARCH_PROC_WAIT_FADE_IN = 0,
    BOX_SEARCH_PROC_MAIN = 1,
    BOX_SEARCH_PROC_START_FADE_OUT = 2,
    BOX_SEARCH_PROC_WAIT_FADE_OUT = 3,
};

// List-arrow animation phases.
enum {
    BOX_SEARCH_ARROW_WAIT_LIST = 0,
    BOX_SEARCH_ARROW_WAIT_ANIMATION = 1,
};

// List-arrow animations in the touch-bar resource.
enum {
    BOX_SEARCH_ARROW_UP_IDLE = TOUCHBAR_SEQUENCE_LEFT,
    BOX_SEARCH_ARROW_DOWN_IDLE = TOUCHBAR_SEQUENCE_RIGHT,
    BOX_SEARCH_ARROW_UP_PRESSED = TOUCHBAR_SEQUENCE_LEFT_PRESSED,
    BOX_SEARCH_ARROW_DOWN_PRESSED = TOUCHBAR_SEQUENCE_RIGHT_PRESSED,
    BOX_SEARCH_ARROW_UP_DISABLED = TOUCHBAR_SEQUENCE_LEFT_INACTIVE,
    BOX_SEARCH_ARROW_DOWN_DISABLED = TOUCHBAR_SEQUENCE_RIGHT_INACTIVE,
};

static BOOL BoxSearchProc_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BoxSearchProc_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BoxSearchProc_Main(GameProc *proc, u32 *state, void *param, void *work);
static void BoxSearch_LoadBgGraphics(HeapID heapId);
static TouchBar *BoxSearch_CreateTouchBar(BoxSearchWork *work, CellActorUnit *unit, HeapID heapId);
static void BoxSearch_FreeTouchBar(BoxSearchWork *work);
static void BoxSearch_UpdateTouchBar(TouchBar *bar);
static void BoxSearch_CreateWindows(BoxSearchWork *work);
static void BoxSearch_FreeWindows(BoxSearchWork *work);
static void BoxSearch_LoadObjs(BoxSearchWork *work, CellActorUnit *unit, HeapID heapId);
static void BoxSearch_FreeObjs(BoxSearchWork *work);
static void BoxSearch_PrintInfo(BoxSearchWork *work, int mode);
static void BoxSearch_PushWindowScreen(BmpWindow *window);
static void BoxSearch_PrintMainMenu(BoxSearchWork *work);
static void BoxSearch_PrintListTitle(BoxSearchWork *work, u32 index);
static void BoxSearch_PrintChoice(BoxSearchWork *work, MessageData *messageData, u32 messageId);
static void BoxSearch_ShowMainMenu(BoxSearchWork *work);
static void BoxSearch_HideMainMenu(BoxSearchWork *work);
static void BoxSearch_SetMainMenuActorsVisible(BoxSearchWork *work, BOOL visible);
static int BoxSearch_SequenceMainMenuStart(BoxSearchWork *work, int seq);
static int BoxSearch_ChooseMainMenuButton(BoxSearchWork *work, int seq, u32 pos);
static int BoxSearch_SequenceMainMenu(BoxSearchWork *work, int seq);
static int BoxSearch_SequenceUnused1(BoxSearchWork *work, int seq);
static int BoxSearch_SequenceSpeciesLetterOpen(BoxSearchWork *work, int seq);
static int BoxSearch_SequenceSpeciesLetterList(BoxSearchWork *work, int seq);
static int BoxSearch_SequenceSpeciesLetterClose(BoxSearchWork *work, int seq);
static int BoxSearch_SequenceSpeciesOpen(BoxSearchWork *work, int seq);
static int BoxSearch_SequenceSpeciesList(BoxSearchWork *work, int seq);
static int BoxSearch_SequenceSpeciesClose(BoxSearchWork *work, int seq);
static int BoxSearch_SequenceNatureOpen(BoxSearchWork *work, int seq);
static int BoxSearch_SequenceNatureList(BoxSearchWork *work, int seq);
static int BoxSearch_SequenceNatureClose(BoxSearchWork *work, int seq);
static int BoxSearch_SequenceAbilityLetterOpen(BoxSearchWork *work, int seq);
static int BoxSearch_SequenceAbilityLetterList(BoxSearchWork *work, int seq);
static int BoxSearch_SequenceAbilityLetterClose(BoxSearchWork *work, int seq);
static int BoxSearch_SequenceAbilityOpen(BoxSearchWork *work, int seq);
static int BoxSearch_SequenceAbilityList(BoxSearchWork *work, int seq);
static int BoxSearch_SequenceAbilityClose(BoxSearchWork *work, int seq);
static int BoxSearch_SequenceSexOpen(BoxSearchWork *work, int seq);
static int BoxSearch_SequenceSexList(BoxSearchWork *work, int seq);
static int BoxSearch_SequenceSexClose(BoxSearchWork *work, int seq);
static int BoxSearch_SequenceItemOpen(BoxSearchWork *work, int seq);
static int BoxSearch_SequenceItemList(BoxSearchWork *work, int seq);
static int BoxSearch_SequenceItemClose(BoxSearchWork *work, int seq);
static int BoxSearch_SequenceMarkingOpen(BoxSearchWork *work, int seq);
static int BoxSearch_SequenceMarkingList(BoxSearchWork *work, int seq);
static int BoxSearch_SequenceMarkingClose(BoxSearchWork *work, int seq);
static int BoxSearch_SequenceSearchOn(BoxSearchWork *work, int seq);
static int BoxSearch_SequenceSearchOff(BoxSearchWork *work, int seq);
static int BoxSearch_SequenceClearCriteria(BoxSearchWork *work, int seq);
static int BoxSearch_SequenceUnused2(BoxSearchWork *work, int seq);
static int BoxSearch_SequenceListWait(BoxSearchWork *work, int seq);
static int BoxSearch_SequenceListArrowWait(BoxSearchWork *work, int seq);
static int BoxSearch_SequenceUnused3(BoxSearchWork *work, int seq);
static int BoxSearch_SequenceButtonAnimWait(BoxSearchWork *work, int seq);
static int BoxSearch_SequenceStartChosenList(BoxSearchWork *work, int seq);
static void BoxSearch_SetNextSequence(BoxSearchWork *work, int seq);
static int BoxSearch_StartTouchBarAnim(BoxSearchWork *work, int actor, u32 anim, int next);
static int BoxSearch_StartButtonAnim(BoxSearchWork *work, int actor, u32 anim, int next);
static void BoxSearch_MainMenuCursorOn(void *work, int pos, int previousPosition);
static void BoxSearch_MainMenuCursorOff(void *work, int pos, int previousPosition);
static void BoxSearch_MainMenuCursorMove(void *work, int pos, int previousPosition);
static void BoxSearch_MainMenuCursorTouch(void *work, int pos, int previousPosition);
static void BoxSearch_SetSwitchAnims(BoxSearchWork *work, unsigned int type);
static void BoxSearch_ShowSwitch(BoxSearchWork *work);
static void BoxSearch_LoadStrings(BoxSearchWork *work);
static void BoxSearch_FreeStrings(BoxSearchWork *work);
static void BoxSearch_PrintString(BoxSearchWork *work, u32 win, u32 string, int x, int y);
static void BoxSearch_PrintMessage(BoxSearchWork *work, u32 win, u32 messageId, int x, int y);
static void AbilityLetterList_PrintRow(void *work, u32 index, PrintWindow *window, s16 y, BOOL firstBG);
static void SpeciesLetterList_PrintRow(void *work, u32 index, PrintWindow *window, s16 y, BOOL firstBG);
static void ListMoveNone(void *work, u32 index, BOOL moved);
static void ListScroll(void *work, s16 delta);
static void SpeciesList_PrintRow(void *work, u32 index, PrintWindow *window, s16 y, BOOL firstBG);
static void SpeciesList_Move(void *work, u32 index, BOOL moved);
static void SpeciesList_Scroll(void *work, s16 delta);
static void NatureList_PrintRow(void *work, u32 index, PrintWindow *window, s16 y, BOOL firstBG);
static void NatureList_Move(void *work, u32 index, BOOL moved);
static void NatureList_Scroll(void *work, s16 delta);
static void AbilityList_PrintRow(void *work, u32 index, PrintWindow *window, s16 y, BOOL firstBG);
static void AbilityList_Move(void *work, u32 index, BOOL moved);
static void AbilityList_Scroll(void *work, s16 delta);
static void SexList_PrintRow(void *work, u32 index, PrintWindow *window, s16 y, BOOL firstBG);
static void ItemList_PrintRow(void *work, u32 index, PrintWindow *window, s16 y, BOOL firstBG);
static void MarkingList_PrintRow(void *work, u32 index, PrintWindow *window, s16 y, BOOL firstBG);
static void PrintCenteredMessage(BoxSearchWork *work, PrintWindow *window, PrintQueue *queue, MessageData *messageData,
                                 u32 messageId, u16 color, int y);
static void PrintListMessage(BoxSearchWork *work, PrintWindow *window, PrintQueue *queue, MessageData *messageData,
                             u32 messageId);
static void PrintListRow(BoxSearchWork *work, u32 index, PrintWindow *window, MessageData *messageData);
static void PrintListRowGray(BoxSearchWork *work, u32 index, PrintWindow *window, MessageData *messageData);
static int GetSpeciesGroupSize(int letter, int group);
static void CountCaughtSpecies(BoxSearchWork *work);
static int GetCaughtGroupCount(BoxSearchWork *work, int letter, int group);
static int GetAbilityGroupSize(int letter, int group);
static void PrintAbilityInfo(BoxSearchWork *work, u32 ability);
static void PrintSpeciesInfo(BoxSearchWork *work, u32 species);
static void CreateList(BoxSearchWork *work, u32 mode, int pos);
static void ClearListScreens(BoxSearchWork *work);
static void HideListMarkers(BoxSearchWork *work);
static void PutListMarker(BoxSearchWork *work, u32 actor, s16 y);
static void PutListMarkerAtRow(BoxSearchWork *work, u32 actor, int row);
static void ScrollListMarkers(BoxSearchWork *work, s8 delta);
static void PutCursorAtValue(BoxSearchWork *work, u32 actor, int count, int value);
static u16 *LoadSpeciesOrder(u32 heapId, u32 *count);
static void LoadBg3Screen(BoxSearchWork *work, u32 screen);
static void PrintCriteria(BoxSearchWork *work, BOOL show);
static void SetCriterion(BoxSearchWork *work, u32 criterion, u32 value);
static void SetMark(BoxSearchWork *work, u32 mark, u32 on);
static u32 GetMark(BoxSearchWork *work, u32 mark);
static void SetActorAnim(BoxSearchWork *work, u32 actor, u32 anim);
static void ShowMarks(BoxSearchWork *work, u32 actor);
static void PutMarkActors(BoxSearchWork *work, u32 layout);
static void SetActorsVisible(BoxSearchWork *work, u32 actor, BOOL visible);
static void ShowScrollBar(BoxSearchWork *work);
static void MoveScrollBar(BoxSearchWork *work);
static void ShowListArrows(BoxSearchWork *work, BOOL keep);
static void ClearAllCriteria(BoxSearchWork *work);
static BOOL IsReturnPressed(BoxSearchWork *work);
static int GetTouchedRow(BoxSearchWork *work);

// The data is declared in the order that gives the ROM's layout once MWCC sorts it by size. The windows are listed in
// sWindowData, and the callbacks of each list are given in CreateList

// Where the scroll bar starts
static const CellActorPosition sScrollBarPosition = { 244, 12 };

// The messages of the held item's criterion
static const u16 sItemCriterionMsgs[] = { Box_Text_Empty_44, Box_Text_NotHoldingItem, Box_Text_HoldingItem };

// The screens of the lower screen's frame
static const u16 sBg3Screens[] = { 79, 81, 80 };

// The messages of the sex's criterion
static const u16 sSexCriterionMsgs[] = { Box_Text_Empty_44, Box_Text_Empty_45, Box_Text_Empty_46, Box_Text_Unknown };

static const BoxSearchWindowData sWindowMarks = { 0, 16, 15, 14, 3, 14, PRINT_COLOR(15, 2, 0) };

static const FrameListCallbacks sMarkingListCallbacks = {
    MarkingList_PrintRow,
    ListMoveNone,
    ListScroll,
};

static const BoxSearchWindowData sWindowAbility = { 0, 16, 6, 14, 3, 1, PRINT_COLOR(15, 2, 0) };

static const BoxSearchWindowData sWindowItemButton = { 0, 3, 12, 9, 3, 14, PRINT_COLOR(15, 2, 0) };

static const BoxSearchWindowData sWindowItem = { 0, 16, 12, 14, 3, 1, PRINT_COLOR(15, 2, 0) };

static const BoxSearchWindowData sWindowAbilityButton = { 0, 3, 6, 9, 3, 14, PRINT_COLOR(15, 2, 0) };

static const BoxSearchWindowData sWindowChoice = { 0, 1, 11, 12, 2, 14, PRINT_COLOR(1, 2, 0) };

static const BoxSearchWindowData sWindowSex = { 0, 16, 9, 14, 3, 1, PRINT_COLOR(15, 2, 0) };

static const FrameListCallbacks sAbilityLetterListCallbacks = {
    AbilityLetterList_PrintRow,
    ListMoveNone,
    ListScroll,
};

static const BoxSearchWindowData sWindowTitle = { 4, 1, 1, 20, 2, 14, PRINT_COLOR(1, 2, 0) };

static const BoxSearchWindowData sWindowGenderButton = { 0, 3, 9, 9, 3, 14, PRINT_COLOR(15, 2, 0) };

static const BoxSearchWindowData sWindowFilter = { 4, 1, 10, 30, 2, 14, PRINT_COLOR(1, 2, 0) };

static const BoxSearchWindowData sWindowSpecies = { 0, 16, 0, 14, 3, 1, PRINT_COLOR(15, 2, 0) };

static const FrameListCallbacks sItemListCallbacks = {
    ItemList_PrintRow,
    ListMoveNone,
    ListScroll,
};

static const FrameListCallbacks sSexListCallbacks = {
    SexList_PrintRow,
    ListMoveNone,
    ListScroll,
};

static const BoxSearchWindowData sWindowListTitle = { 0, 1, 8, 12, 2, 14, PRINT_COLOR(1, 2, 0) };

static const FrameListCallbacks sSpeciesListCallbacks = {
    SpeciesList_PrintRow,
    SpeciesList_Move,
    SpeciesList_Scroll,
};

static const FrameListCallbacks sSpeciesLetterListCallbacks = {
    SpeciesLetterList_PrintRow,
    ListMoveNone,
    ListScroll,
};

// The string of each list's title
static const u8 sListTitleStrings[] = {
    BOX_SEARCH_STRING_SPECIES, BOX_SEARCH_STRING_NATURE,   BOX_SEARCH_STRING_ABILITY, BOX_SEARCH_STRING_GENDER,
    BOX_SEARCH_STRING_ITEM,    BOX_SEARCH_STRING_MARKINGS, BOX_SEARCH_STRING_SPECIES, BOX_SEARCH_STRING_SPECIES,
    BOX_SEARCH_STRING_SPECIES, BOX_SEARCH_STRING_SPECIES,  BOX_SEARCH_STRING_ABILITY, BOX_SEARCH_STRING_ABILITY
};

static const BoxSearchWindowData sWindowNameButton = { 0, 3, 0, 9, 3, 14, PRINT_COLOR(15, 2, 0) };

static const FrameListCallbacks sNatureListCallbacks = {
    NatureList_PrintRow,
    NatureList_Move,
    NatureList_Scroll,
};

static const BoxSearchWindowData sWindowMarkButton = { 0, 3, 15, 9, 3, 14, PRINT_COLOR(15, 2, 0) };

static const BoxSearchWindowData sWindowInfo = { 4, 1, 13, 30, 10, 14, PRINT_COLOR(1, 2, 0) };

static const BoxSearchWindowData sWindowNature = { 0, 16, 3, 14, 3, 1, PRINT_COLOR(15, 2, 0) };

static const FrameListCallbacks sAbilityListCallbacks = {
    AbilityList_PrintRow,
    AbilityList_Move,
    AbilityList_Scroll,
};

static const BoxSearchWindowData sWindowNatureButton = { 0, 3, 3, 9, 3, 14, PRINT_COLOR(15, 2, 0) };

// The animations of the buttons that turn the search on and off
static const u32 sSwitchAnims[][2] = {
    { 5, 4 },
    { 4, 5 },
};

// The messages of BoxSearchWork's strings
static const u16 sStringMsgs[BOX_SEARCH_STRING_COUNT - 1] = { Box_Text_Name_2,    Box_Text_Nature_2,
                                                              Box_Text_Ability_2, Box_Text_Gender,
                                                              Box_Text_HeldItem,  Box_Text_Mark,
                                                              Box_Text_Empty_44,  Box_Text_FilterPokemon };

// The main menu's cursor
static const CursorMoveCallbacks sMainMenuCursorCallbacks = {
    BoxSearch_MainMenuCursorOn,
    BoxSearch_MainMenuCursorOff,
    BoxSearch_MainMenuCursorMove,
    BoxSearch_MainMenuCursorTouch,
};

// How many groups of species each first letter has
static const u8 sSpeciesGroupCounts[] = {
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
};

// The animations of the main menu's buttons, off and on
static const u8 sMainMenuButtonAnims[][3] = {
    { 6, 7, 8 }, { 6, 7, 8 },   { 6, 7, 8 },    { 6, 7, 8 },    { 6, 7, 8 },
    { 6, 7, 8 }, { 9, 10, 11 }, { 12, 13, 14 }, { 15, 16, 17 },
};

// The rows of a list of 7 items or fewer, and of a longer one with its scroll bar and arrows
// clang-format off
static const FrameListTouch sShortListTouch[] = {
    { { 0, 23, 184, 231 }, 8 },    { { 24, 47, 184, 231 }, 8 },   { { 48, 71, 184, 231 }, 8 },
    { { 72, 95, 184, 231 }, 8 },   { { 96, 119, 184, 231 }, 8 },  { { 120, 143, 184, 231 }, 8 },
    { { 144, 167, 184, 231 }, 8 }, { { TOUCH_RECT_END, 0, 0, 0 }, 0 },
};

// clang-format on

// clang-format off
static const FrameListTouch sLongListTouch[] = {
    { { 0, 23, 184, 231 }, 0 },    { { 24, 47, 184, 231 }, 0 },   { { 48, 71, 184, 231 }, 0 },
    { { 72, 95, 184, 231 }, 0 },   { { 96, 119, 184, 231 }, 0 },  { { 120, 143, 184, 231 }, 0 },
    { { 144, 167, 184, 231 }, 0 }, { { 0, 168, 232, 255 }, 1 },   { { 168, 191, 168, 191 }, 4 },
    { { 168, 191, 200, 223 }, 5 }, { { TOUCH_RECT_END, 0, 0, 0 }, 0 },
};

// clang-format on

static const UIObjResourceSetup sObjResourceSetup = { 0, 0, ARCID_BOX2, 93, 92, 90, 91, 3, 0, 6 };

// The rows of the lists
static const TouchRect sListRowRects[] = {
    { 0, 23, 112, 183 },   { 24, 47, 112, 183 },   { 48, 71, 112, 183 },   { 72, 95, 112, 183 },
    { 96, 119, 112, 183 }, { 120, 143, 112, 183 }, { 144, 167, 112, 183 }, { TOUCH_RECT_END, 0, 0, 0 },
};

static const FrameListSetup sFrameListSetup = {
    { 2, FRAMELIST_BG_NONE, 14, 0, 16, 3, 3, 0, 12, 3, 1, 24, 12, 8, 6, 4, 3, 5, 21, 0 },
    7,
    2,
    0,
    7,
    0,
    sLongListTouch,
    NULL,
    NULL,
};

// Where each group of species starts and ends in the Pokédex's order by name
static const u16 sSpeciesGroupStarts[] = {
    0,   28,  62,  112, 147, 167, 184, 226, 249, 253, 260, 282, 315,
    372, 386, 392, 435, 438, 463, 557, 590, 595, 615, 636, 637, 640,
};

static const u16 sSpeciesGroupEnds[] = {
    28,  62,  112, 147, 167, 184, 226, 249, 253, 260, 282, 315, 372,
    386, 392, 435, 438, 463, 557, 590, 595, 615, 636, 637, 640, 649,
};

// Where each group of abilities starts and ends in sAbilityOrder, from 1
// clang-format off
static const u8 sAbilityGroups[][2] = {
    { 1, 8 },     { 8, 12 },    { 12, 20 },   { 20, 27 },   { 27, 29 },   { 29, 38 },   { 38, 40 },
    { 40, 49 },   { 49, 60 },   { 60, 61 },   { 61, 63 },   { 63, 69 },   { 69, 82 },   { 82, 85 },
    { 85, 89 },   { 89, 98 },   { 98, 99 },   { 99, 107 },  { 107, 141 }, { 141, 152 }, { 152, 155 },
    { 155, 158 }, { 158, 164 }, { 0, 0 },     { 0, 0 },     { 164, 165 },
};

// clang-format on

// The messages of the first letters
static const u16 sLetterMsgs[] = {
    Box_Text_Empty_44, Box_Text_A, Box_Text_B, Box_Text_C, Box_Text_D, Box_Text_E, Box_Text_F, Box_Text_G, Box_Text_H,
    Box_Text_I,        Box_Text_J, Box_Text_K, Box_Text_L, Box_Text_M, Box_Text_N, Box_Text_O, Box_Text_P, Box_Text_Q,
    Box_Text_R,        Box_Text_S, Box_Text_T, Box_Text_U, Box_Text_V, Box_Text_W, Box_Text_X, Box_Text_Y, Box_Text_Z,
};

const GameProcFunctions BOX_SEARCH_PROC_FUNCTIONS = {
    BoxSearchProc_Init,
    BoxSearchProc_Main,
    BoxSearchProc_Exit,
};

// The first group of each first letter
static const u32 sLetterFirstGroups[] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25,
};

// The main menu
// clang-format off
static const CursorMoveData sMainMenuCursorData[] = {
    { 0, 0, 0, 0, 7, 1, 0, 0, { 0, 23, 120, 255 } },
    { 0, 0, 0, 0, 0, 2, 1, 1, { 24, 47, 120, 255 } },
    { 0, 0, 0, 0, 1, 3, 2, 2, { 48, 71, 120, 255 } },
    { 0, 0, 0, 0, 2, 4, 3, 3, { 72, 95, 120, 255 } },
    { 0, 0, 0, 0, 3, 5, 4, 4, { 96, 119, 120, 255 } },
    { 0, 0, 0, 0, 4, 7, 5, 5, { 120, 143, 120, 255 } },
    { 0, 0, 0, 0, 5, 0, 6, 7, { 142, 165, 18, 77 } },
    { 0, 0, 0, 0, 5, 0, 6, 8, { 142, 165, 92, 163 } },
    { 0, 0, 0, 0, 5, 0, 7, 8, { 142, 165, 172, 243 } },
    { 0, 0, 0, 0, 0, 0, 0, 0, { TOUCH_RECT_END, 0, 0, 0 } },
};

// clang-format on

// The abilities in the order of their names
static const u8 sAbilityOrder[] = {
    91,  106, 76,  148, 83,  107, 71,  123, 4,   145, 66,  34,  29,  13,  16,  14,  126, 130, 56,  6,   129,
    128, 88,  2,   70,  87,  48,  27,  111, 49,  138, 18,  122, 59,  108, 132, 119, 82,  62,  139, 131, 85,
    134, 118, 37,  55,  93,  52,  115, 35,  149, 17,  150, 151, 39,  15,  22,  160, 89,  154, 51,  103, 102,
    26,  135, 31,  7,   64,  156, 98,  40,  42,  63,  58,  104, 141, 78,  153, 136, 121, 152, 30,  99,  96,
    12,  142, 65,  20,  124, 53,  57,  90,  38,  143, 158, 46,  74,  95,  44,  155, 120, 144, 79,  69,  24,
    50,  159, 146, 45,  8,   157, 113, 32,  23,  61,  125, 75,  19,  86,  92,  112, 97,  81,  117, 94,  116,
    43,  3,   100, 9,   80,  1,   60,  114, 5,   21,  105, 68,  33,  28,  77,  101, 140, 164, 47,  110, 67,
    137, 36,  54,  163, 109, 84,  127, 162, 72,  10,  11,  41,  133, 73,  25,  147, 161,
};

// clang-format off
static const BoxSearchSequenceFunction sSequenceFuncs[] = {
    BoxSearch_SequenceMainMenuStart, BoxSearch_SequenceMainMenu, BoxSearch_SequenceUnused1, BoxSearch_SequenceSpeciesLetterOpen, BoxSearch_SequenceSpeciesLetterList,
    BoxSearch_SequenceSpeciesLetterClose, NULL,                NULL,                NULL,                BoxSearch_SequenceSpeciesOpen,
    BoxSearch_SequenceSpeciesList, BoxSearch_SequenceSpeciesClose, BoxSearch_SequenceNatureOpen, BoxSearch_SequenceNatureList, BoxSearch_SequenceNatureClose,
    BoxSearch_SequenceAbilityLetterOpen, BoxSearch_SequenceAbilityLetterList, BoxSearch_SequenceAbilityLetterClose, NULL,                NULL,
    NULL,                BoxSearch_SequenceAbilityOpen, BoxSearch_SequenceAbilityList, BoxSearch_SequenceAbilityClose, BoxSearch_SequenceSexOpen,
    BoxSearch_SequenceSexList, BoxSearch_SequenceSexClose, BoxSearch_SequenceItemOpen, BoxSearch_SequenceItemList, BoxSearch_SequenceItemClose,
    BoxSearch_SequenceMarkingOpen, BoxSearch_SequenceMarkingList, BoxSearch_SequenceMarkingClose, BoxSearch_SequenceSearchOn, BoxSearch_SequenceSearchOff,
    BoxSearch_SequenceClearCriteria, BoxSearch_SequenceUnused2, BoxSearch_SequenceListWait, BoxSearch_SequenceListArrowWait, BoxSearch_SequenceUnused3,
    BoxSearch_SequenceButtonAnimWait, BoxSearch_SequenceStartChosenList,
};

// clang-format on

// clang-format off
static const BoxSearchActorData sSearchActorData[BOX_SEARCH_ACTOR_COUNT] = {
    { 184, 12, 6, 1, TRUE, 0, 0 },    { 184, 36, 6, 1, TRUE, 0, 0 },    { 184, 60, 6, 1, TRUE, 0, 0 },
    { 184, 84, 6, 1, TRUE, 0, 0 },    { 184, 108, 6, 1, TRUE, 0, 0 },   { 184, 132, 6, 1, TRUE, 0, 0 },
    { 48, 154, 9, 1, TRUE, 0, 0 },    { 128, 154, 12, 1, TRUE, 0, 0 },  { 208, 154, 15, 1, TRUE, 0, 0 },
    { 108, 154, 4, 0, TRUE, 0, 0 },   { 188, 154, 5, 0, TRUE, 0, 0 },   { 64, 128, 5, 2, TRUE, 0, 0 },
    { 64, 128, 5, 2, TRUE, 0, 0 },    { 64, 128, 5, 2, TRUE, 0, 0 },    { 64, 128, 5, 2, TRUE, 0, 0 },
    { 64, 128, 5, 2, TRUE, 0, 0 },    { 64, 128, 5, 2, TRUE, 0, 0 },    { 64, 128, 5, 2, TRUE, 0, 0 },
    { 64, 128, 5, 2, TRUE, 0, 0 },    { 64, 128, 5, 2, TRUE, 0, 0 },    { 64, 128, 5, 2, TRUE, 0, 0 },
    { 244, 12, 0, 0, TRUE, 0, 0 },    { 136, 128, 0, 0, TRUE, 1, 0 },   { 152, 128, 2, 0, TRUE, 1, 0 },
    { 168, 128, 4, 0, TRUE, 1, 0 },   { 184, 128, 6, 0, TRUE, 1, 0 },   { 200, 128, 8, 0, TRUE, 1, 0 },
    { 216, 128, 10, 0, TRUE, 1, 0 },  { 176, 8, 0, 0, TRUE, 1, 0 },     { 176, 32, 2, 0, TRUE, 1, 0 },
    { 176, 56, 4, 0, TRUE, 1, 0 },    { 176, 80, 6, 0, TRUE, 1, 0 },    { 176, 104, 8, 0, TRUE, 1, 0 },
    { 176, 128, 10, 0, TRUE, 1, 0 },  { 168, 168, 4, 0, TRUE, 2, 0 },   { 200, 168, 5, 0, TRUE, 2, 0 },
};

// clang-format on

// The sequence that each button of the main menu starts
static u32 sMainMenuSeqs[] = { BOX_SEARCH_SEQUENCE_SPECIES_LETTER_OPEN, BOX_SEARCH_SEQUENCE_NATURE_OPEN,
                               BOX_SEARCH_SEQUENCE_ABILITY_LETTER_OPEN, BOX_SEARCH_SEQUENCE_SEX_OPEN,
                               BOX_SEARCH_SEQUENCE_ITEM_OPEN,           BOX_SEARCH_SEQUENCE_MARKING_OPEN };

static const BoxSearchWindowData *sWindowData[BOX_SEARCH_WINDOW_COUNT] = {
    &sWindowTitle,      &sWindowNameButton, &sWindowNatureButton, &sWindowAbilityButton, &sWindowGenderButton,
    &sWindowItemButton, &sWindowMarkButton, &sWindowSpecies,      &sWindowNature,        &sWindowAbility,
    &sWindowSex,        &sWindowItem,       &sWindowMarks,        &sWindowFilter,        &sWindowInfo,
    &sWindowListTitle,  &sWindowChoice,
};

static BOOL BoxSearchProc_Init(GameProc *proc, u32 *state, void *param, void *data) {
    BoxSearchParam *searchParam = param;
    BoxSearchWork *work;

    GFL_OvlLoad(OVERLAY_APP_UI);
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_BOX_SEARCH, 0x30000);
    work = GFL_ProcInitSubsystem(proc, sizeof(BoxSearchWork), HEAPID_BOX_SEARCH);
    MI_CpuFill8(work, 0, sizeof(BoxSearchWork));
    work->param = searchParam;
    work->heapId = HEAPID_BOX_SEARCH;
    work->pokedex = GameData_GetPokedex(searchParam->syswk->param->gameData);
    work->graphic = BoxSearchGraphic_Create(0, work->heapId);
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, work->heapId);
    work->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_BOX, work->heapId);
    work->natureNames = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_NATURES, work->heapId);
    work->abilityNames = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_ABILITY_NAMES, work->heapId);
    work->abilityInfo =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_ABILITY_DESCRIPTIONS, work->heapId);
    work->speciesNames = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_SPECIES_NAMES, work->heapId);
    work->printQueue = PrintQueue_CreateDefault(work->heapId);
    work->wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
    BoxSearch_LoadBgGraphics(work->heapId);
    BoxSearch_LoadStrings(work);
    work->touchBar = BoxSearch_CreateTouchBar(work, BoxSearchGraphic_GetCellActorUnit(work->graphic), work->heapId);
    BoxSearch_LoadObjs(work, BoxSearchGraphic_GetCellActorUnit(work->graphic), work->heapId);
    BoxSearch_CreateWindows(work);
    CountCaughtSpecies(work);
    BoxSearch_PrintMainMenu(work);
    BoxSearch_SequenceMainMenuStart(work, BOX_SEARCH_SEQUENCE_MAIN_MENU_START);
    GFL_NetSetIconScreen(TRUE, work->heapId);
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_BLACK, 6, 1, work->heapId);
    return TRUE;
}

static BOOL BoxSearchProc_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    BoxSearchWork *work = data;
    HeapID heapId;

    BoxSearch_FreeStrings(work);
    BoxSearch_FreeObjs(work);
    BoxSearch_FreeWindows(work);
    BoxSearch_FreeTouchBar(work);
    GFL_WordSetSystemFree(work->wordSet);
    GFL_MessageDataFree(work->speciesNames);
    GFL_MessageDataFree(work->natureNames);
    GFL_MessageDataFree(work->abilityNames);
    GFL_MessageDataFree(work->abilityInfo);
    GFL_MessageDataFree(work->messageData);
    PrintQueue_Free(work->printQueue);
    GFL_FontFree(work->font);
    BoxSearchGraphic_Delete(work->graphic);
    heapId = work->heapId;
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(heapId);
    GFL_OvlUnload(OVERLAY_APP_UI);
    return TRUE;
}

static BOOL BoxSearchProc_Main(GameProc *proc, u32 *state, void *param, void *data) {
    BoxSearchWork *work = data;
    u32 i;

    switch (*state) {
    case BOX_SEARCH_PROC_WAIT_FADE_IN:
        if (GFL_WipeIsFinished() == TRUE) {
            *state = BOX_SEARCH_PROC_MAIN;
            work->seq = BOX_SEARCH_SEQUENCE_MAIN_MENU;
        }
        break;
    case BOX_SEARCH_PROC_MAIN:
        if (PrintQueue_IsEmpty(work->printQueue)) {
            work->seq = sSequenceFuncs[work->seq](work, work->seq);
            if (work->seq == BOX_SEARCH_SEQUENCE_END) {
                *state = BOX_SEARCH_PROC_START_FADE_OUT;
            }
            BoxSearch_UpdateTouchBar(work->touchBar);
        }
        break;
    case BOX_SEARCH_PROC_START_FADE_OUT:
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_BLACK, 6, 1, work->heapId);
        *state = BOX_SEARCH_PROC_WAIT_FADE_OUT;
        break;
    case BOX_SEARCH_PROC_WAIT_FADE_OUT:
        if (GFL_WipeIsFinished() == TRUE) {
            return TRUE;
        }
        break;
    }
    PrintQueue_Main(work->printQueue);
    for (i = 0; i < BOX_SEARCH_WINDOW_COUNT; i++) {
        PrintWindow_Flush(&work->printWindows[i], work->printQueue);
    }
    BoxSearchGraphic_Update(work->graphic);
    BoxSearchGraphic_Begin3D(work->graphic);
    BoxSearchGraphic_End3D(work->graphic);
    return FALSE;
}

// Loads the BGs' graphics
static void BoxSearch_LoadBgGraphics(HeapID heapId) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_BOX2, heapId);

    GFL_G2DIOLoadArcNCLRDefault(arc, 84, 0, 0, 0x80, heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 86, 4, 0, 0x20, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 85, 6, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 82, 6, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 89, 5, 0, 0, FALSE, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 83, 3, 0, 0, FALSE, heapId);
    GFL_ArcToolFree(arc);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 14 * 0x20, 0x20, heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 4, 14 * 0x20, 0x20, heapId);
}

// Creates the bar at the bottom with its return button
static TouchBar *BoxSearch_CreateTouchBar(BoxSearchWork *work, CellActorUnit *unit, HeapID heapId) {
    TouchBarSetup setup;
    TouchBarItem item = { TOUCHBAR_ICON_RETURN, { 232, 168 } };

    MI_CpuFill8(&setup, 0, sizeof(TouchBarSetup));
    setup.items = &item;
    setup.count = 1;
    setup.unit = unit;
    setup.bg = 1;
    setup.bgPalette = 13;
    setup.objPalette = 0;
    setup.vramType = BOX_OBJ_MAPPING_128K;
    return TouchBar_Create(&setup, heapId);
}

static void BoxSearch_FreeTouchBar(BoxSearchWork *work) {
    TouchBar_Free(work->touchBar);
}

static void BoxSearch_UpdateTouchBar(TouchBar *bar) {
    TouchBar_Main(bar);
}

static void BoxSearch_CreateWindows(BoxSearchWork *work) {
    u32 i;

    for (i = 0; i < BOX_SEARCH_WINDOW_COUNT; i++) {
        const BoxSearchWindowData *data = sWindowData[i];

        work->windows[i] =
            BmpWindow_CreateDynamic(data->bg, data->x, data->y, data->width, data->height, data->palette, TRUE);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[i]), 0);
        work->printWindows[i].window = work->windows[i];
        work->printWindows[i].flushPending = FALSE;
    }
}

static void BoxSearch_FreeWindows(BoxSearchWork *work) {
    u32 i;

    for (i = 0; i < BOX_SEARCH_WINDOW_COUNT; i++) {
        BmpWindow_Free(work->windows[i]);
    }
}

// Loads the OBJs' resources and creates the actors
static void BoxSearch_LoadObjs(BoxSearchWork *work, CellActorUnit *unit, HeapID heapId) {
    UIObjResourceSetup setup = sObjResourceSetup;
    int i;

    UIObjResource_Load(&work->objResource[0], &setup, unit, heapId);
    setup.vramType = CELL_ACTOR_VRAM_MAIN;
    setup.flags = 0;
    setup.arcId = getUINarcIdx();
    setup.paletteFile = AppMenuCommon_GetMarkingIconPaletteFile();
    setup.charFile = AppMenuCommon_GetMarkingIconCharFile(BOX_OBJ_MAPPING_128K);
    setup.cellFile = AppMenuCommon_GetMarkingIconCellFile(BOX_OBJ_MAPPING_128K);
    setup.animFile = AppMenuCommon_GetMarkingIconAnimFile(BOX_OBJ_MAPPING_128K);
    setup.paletteOffset = 9;
    setup.paletteStart = 0;
    setup.paletteCount = 1;
    UIObjResource_Load(&work->objResource[1], &setup, unit, heapId);
    setup.paletteFile = AppMenuCommon_GetTouchBarPaletteFile();
    setup.charFile = AppMenuCommon_GetTouchBarCharFile();
    setup.cellFile = AppMenuCommon_GetTouchBarCellFile(BOX_OBJ_MAPPING_128K);
    setup.animFile = AppMenuCommon_GetTouchBarAnimFile(BOX_OBJ_MAPPING_128K);
    setup.paletteOffset = 10;
    setup.paletteStart = 0;
    setup.paletteCount = 3;
    UIObjResource_Load(&work->objResource[2], &setup, unit, heapId);
    for (i = 0; i < BOX_SEARCH_ACTOR_COUNT; i++) {
        const BoxSearchActorData *data = &sSearchActorData[i];

        work->actors[i] = UIObjResource_CreateActor(&work->objResource[data->res], unit, sSearchActorData[i].x, data->y,
                                                    data->anim, heapId);
        CellActor_SetBgPriority(work->actors[i], data->bgPriority);
        CellActor_SetVisible(work->actors[i], data->visible);
        CellActor_SetAutoAnim(work->actors[i], TRUE);
        CellActor_SetVisible(work->actors[i], FALSE);
    }
    GFL_BGSystemLoadNCLRDefault(ARCID_BOX2, 94, 1, 9 * 0x20, 0x20, heapId);
}

static void BoxSearch_FreeObjs(BoxSearchWork *work) {
    int i;

    for (i = 0; i < 3; i++) {
        UIObjResource_Free(&work->objResource[i]);
    }
}

// Prints the title of a list, or the explanation of the item under the cursor
static void BoxSearch_PrintInfo(BoxSearchWork *work, int mode) {
    GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[BOX_SEARCH_WINDOW_INFO]), 0);
    switch (mode) {
    case BOX_SEARCH_SEQUENCE_MAIN_MENU_START:
        BoxSearch_PrintMessage(work, BOX_SEARCH_WINDOW_INFO, Box_Text_ChooseConditionsSelectTurn, 1, 0);
        break;
    case BOX_SEARCH_SEQUENCE_SPECIES_LETTER_OPEN:
        BoxSearch_PrintMessage(work, BOX_SEARCH_WINDOW_INFO, Box_Text_ChooseFirstLetterPokemons, 1, 0);
        break;
    case BOX_SEARCH_SEQUENCE_SPECIES_OPEN:
        PrintSpeciesInfo(work, FrameList_GetValue(work->list, 0));
        break;
    case BOX_SEARCH_SEQUENCE_ABILITY_LETTER_OPEN:
        BoxSearch_PrintMessage(work, BOX_SEARCH_WINDOW_INFO, Box_Text_PleaseChooseFirstLetter, 1, 0);
        break;
    case BOX_SEARCH_SEQUENCE_ABILITY_OPEN:
        PrintAbilityInfo(work, FrameList_GetValue(work->list, 0));
        break;
    case BOX_SEARCH_SEQUENCE_SEX_OPEN:
        BoxSearch_PrintMessage(work, BOX_SEARCH_WINDOW_INFO, Box_Text_PleaseChooseGender, 1, 0);
        break;
    case BOX_SEARCH_SEQUENCE_ITEM_OPEN:
        BoxSearch_PrintMessage(work, BOX_SEARCH_WINDOW_INFO, Box_Text_PleaseIndicateWhetherPokemon, 1, 0);
        break;
    case BOX_SEARCH_SEQUENCE_MARKING_OPEN:
        BoxSearch_PrintMessage(work, BOX_SEARCH_WINDOW_INFO, Box_Text_PleaseChooseMark, 1, 0);
        break;
    }
    BoxSearch_PushWindowScreen(work->windows[BOX_SEARCH_WINDOW_INFO]);
}

static void BoxSearch_PushWindowScreen(BmpWindow *window) {
    BmpWindow_FlushMap(window);
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(window));
}

// Prints the main menu
static void BoxSearch_PrintMainMenu(BoxSearchWork *work) {
    u32 i;

    BoxSearch_PrintString(work, BOX_SEARCH_WINDOW_TITLE, BOX_SEARCH_STRING_TITLE, 0, 0);
    BoxSearch_PushWindowScreen(work->windows[BOX_SEARCH_WINDOW_TITLE]);
    BoxSearch_PrintString(work, BOX_SEARCH_WINDOW_FILTER_LABEL, BOX_SEARCH_STRING_FILTER_LABEL, 1, 0);
    BoxSearch_PushWindowScreen(work->windows[BOX_SEARCH_WINDOW_FILTER_LABEL]);
    for (i = 0; i < 6; i++) {
        BoxSearch_PrintString(work, i + 1, i, 0, 4);
    }
}

static void BoxSearch_PrintListTitle(BoxSearchWork *work, u32 index) {
    GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[BOX_SEARCH_WINDOW_LIST_TITLE]), 0);
    BoxSearch_PrintString(work, BOX_SEARCH_WINDOW_LIST_TITLE, sListTitleStrings[index], 0, 0);
    BoxSearch_PushWindowScreen(work->windows[BOX_SEARCH_WINDOW_LIST_TITLE]);
}

static void BoxSearch_PrintChoice(BoxSearchWork *work, MessageData *messageData, u32 messageId) {
    GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[BOX_SEARCH_WINDOW_CHOICE]), 0);
    PrintCenteredMessage(work, &work->printWindows[BOX_SEARCH_WINDOW_CHOICE], work->printQueue, messageData, messageId,
                         PRINT_COLOR(15, 2, 0), 0);
    BoxSearch_PushWindowScreen(work->windows[BOX_SEARCH_WINDOW_CHOICE]);
}

// Shows the main menu
static void BoxSearch_ShowMainMenu(BoxSearchWork *work) {
    u32 i;

    BoxSearch_PrintInfo(work, BOX_SEARCH_SEQUENCE_MAIN_MENU_START);
    LoadBg3Screen(work, BOX_SEARCH_SCREEN_MAIN_MENU);
    for (i = 0; i < 6; i++) {
        BoxSearch_PushWindowScreen(work->windows[i + 1]);
    }
    PrintCriteria(work, TRUE);
    BoxSearch_ShowSwitch(work);
    ShowMarks(work, BOX_SEARCH_ACTOR_CRITERION_MARK_FIRST);
    PutMarkActors(work, BOX_SEARCH_MARK_LAYOUT_MAIN_MENU);
    BoxSearch_SetMainMenuActorsVisible(work, TRUE);
}

// Hides the main menu
static void BoxSearch_HideMainMenu(BoxSearchWork *work) {
    int i;

    BoxSearch_SetMainMenuActorsVisible(work, FALSE);
    for (i = BOX_SEARCH_ACTOR_CLEAR_BUTTON; i <= BOX_SEARCH_ACTOR_OFF_INDICATOR; i++) {
        CellActor_SetVisible(work->actors[i], FALSE);
    }
    for (i = BOX_SEARCH_WINDOW_SPECIES_BUTTON; i <= BOX_SEARCH_WINDOW_MARKING_BUTTON; i++) {
        BmpWindow *window = work->windows[i];

        BmpWindow_ClearScreen(window);
        GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(window));
    }
    PrintCriteria(work, FALSE);
}

static void BoxSearch_SetMainMenuActorsVisible(BoxSearchWork *work, BOOL visible) {
    u32 i;

    for (i = 0; i <= BOX_SEARCH_ACTOR_OFF_INDICATOR; i++) {
        CellActor_SetVisible(work->actors[i], visible);
    }
    SetActorsVisible(work, BOX_SEARCH_ACTOR_CRITERION_MARK_FIRST, visible);
}

// Starts the main menu
static int BoxSearch_SequenceMainMenuStart(BoxSearchWork *work, int seq) {
    if (GCTX_HIDIsUsingTouch() == FALSE) {
        work->cursorMove = CursorMove_Create(sMainMenuCursorData, &sMainMenuCursorCallbacks, work, TRUE,
                                             work->menuPosition, work->heapId);
        BoxSearch_MainMenuCursorOn(work, work->menuPosition, work->menuPosition);
    } else {
        work->cursorMove = CursorMove_Create(sMainMenuCursorData, &sMainMenuCursorCallbacks, work, FALSE,
                                             work->menuPosition, work->heapId);
    }
    CursorMove_SetHideOnTouch(work->cursorMove);
    ClearListScreens(work);
    BoxSearch_ShowMainMenu(work);
    return BOX_SEARCH_SEQUENCE_MAIN_MENU;
}

// A button of the main menu was chosen
static int BoxSearch_ChooseMainMenuButton(BoxSearchWork *work, int seq, u32 pos) {
    switch (pos) {
    case BOX_SEARCH_MENU_SEARCH_ON:
        CursorMove_Delete(work->cursorMove);
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        seq = BoxSearch_StartTouchBarAnim(work, BOX_SEARCH_ACTOR_ON_BUTTON, 14, BOX_SEARCH_SEQUENCE_SEARCH_ON);
        break;
    case BOX_SEARCH_MENU_SEARCH_OFF:
        CursorMove_Delete(work->cursorMove);
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        seq = BoxSearch_StartTouchBarAnim(work, BOX_SEARCH_ACTOR_OFF_BUTTON, 17, BOX_SEARCH_SEQUENCE_SEARCH_OFF);
        break;
    case BOX_SEARCH_MENU_SPECIES:
    case BOX_SEARCH_MENU_NATURE:
    case BOX_SEARCH_MENU_ABILITY:
    case BOX_SEARCH_MENU_GENDER:
    case BOX_SEARCH_MENU_ITEM:
    case BOX_SEARCH_MENU_MARKINGS:
        work->group = 0;
        CursorMove_Delete(work->cursorMove);
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        seq = BoxSearch_StartTouchBarAnim(work, pos, 8, BOX_SEARCH_SEQUENCE_START_CHOSEN_LIST);
        break;
    case BOX_SEARCH_MENU_CLEAR:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        seq = BoxSearch_StartTouchBarAnim(work, BOX_SEARCH_ACTOR_CLEAR_BUTTON, 11, BOX_SEARCH_SEQUENCE_CLEAR_CRITERIA);
        break;
    case BOX_SEARCH_MENU_RETURN:
        CursorMove_Delete(work->cursorMove);
        seq = BoxSearch_StartTouchBarAnim(work, BOX_SEARCH_ACTOR_RETURN, 0, BOX_SEARCH_SEQUENCE_END);
        break;
    }
    work->menuPosition = pos;
    return seq;
}

// The main menu
static int BoxSearch_SequenceMainMenu(BoxSearchWork *work, int seq) {
    u32 ret;

    if (IsReturnPressed(work) == TRUE) {
        CursorMove_Delete(work->cursorMove);
        return BoxSearch_StartTouchBarAnim(work, BOX_SEARCH_ACTOR_RETURN, 0, BOX_SEARCH_SEQUENCE_END);
    }
    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_SELECT) {
        GCTX_HIDSetUsingTouch(FALSE);
        CursorMove_SetPosition(work->cursorMove, BOX_SEARCH_MENU_CLEAR);
        CursorMove_SetCursorVisible(work->cursorMove, TRUE);
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return BoxSearch_StartTouchBarAnim(work, BOX_SEARCH_ACTOR_CLEAR_BUTTON, 11, BOX_SEARCH_SEQUENCE_CLEAR_CRITERIA);
    }
    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_START) {
        GCTX_HIDSetUsingTouch(FALSE);
        CursorMove_SetPosition(work->cursorMove, BOX_SEARCH_MENU_SEARCH_ON);
        CursorMove_SetCursorVisible(work->cursorMove, TRUE);
        CursorMove_Delete(work->cursorMove);
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return BoxSearch_StartTouchBarAnim(work, BOX_SEARCH_ACTOR_ON_BUTTON, 14, BOX_SEARCH_SEQUENCE_SEARCH_ON);
    }
    ret = CursorMove_Update(work->cursorMove);
    switch (ret) {
    case CURSOR_MOVE_EDGE_UP:
    case CURSOR_MOVE_EDGE_DOWN:
    case CURSOR_MOVE_EDGE_LEFT:
    case CURSOR_MOVE_EDGE_RIGHT:
    case CURSOR_MOVE_CANCEL:
    case CURSOR_MOVE_NONE:
        break;
    case CURSOR_MOVE_CURSOR_ON:
    case CURSOR_MOVE_MOVED:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        break;
    default:
        seq = BoxSearch_ChooseMainMenuButton(work, seq, ret);
        break;
    }
    return seq;
}

static int BoxSearch_SequenceUnused1(BoxSearchWork *work, int seq) {
    return seq;
}

// Opens the list of first letters of species
static int BoxSearch_SequenceSpeciesLetterOpen(BoxSearchWork *work, int seq) {
    BoxSearch_HideMainMenu(work);
    CreateList(work, LIST_SPECIES_LETTER, work->group);
    ShowListArrows(work, FALSE);
    BoxSearch_PrintInfo(work, BOX_SEARCH_SEQUENCE_SPECIES_LETTER_OPEN);
    LoadBg3Screen(work, BOX_SEARCH_SCREEN_LONG_LIST);
    BoxSearch_PrintListTitle(work, 8);
    if (work->param->syswk->search.species == 0) {
        BoxSearch_PrintChoice(work, work->messageData, Box_Text_Empty_44);
    } else {
        BoxSearch_PrintChoice(work, work->speciesNames, work->param->syswk->search.species);
    }
    ShowScrollBar(work);
    BoxSearch_SetNextSequence(work, BOX_SEARCH_SEQUENCE_SPECIES_LETTER_LIST);
    return BOX_SEARCH_SEQUENCE_LIST_WAIT;
}

// The list of first letters of species
static int BoxSearch_SequenceSpeciesLetterList(BoxSearchWork *work, int seq) {
    int pos;

    switch (FrameList_Main(work->list)) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        work->group = FrameList_GetSelected(work->list);
        if (work->group == 0) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            SetCriterion(work, CRITERION_SPECIES, 0);
            PutListMarkerAtRow(work, BOX_SEARCH_ACTOR_LIST_MARKER_FIRST, 0);
            BoxSearch_PrintChoice(work, work->messageData, Box_Text_Empty_44);
            return BOX_SEARCH_SEQUENCE_SPECIES_LETTER_CLOSE;
        }
        CellActor_SetVisible(work->actors[BOX_SEARCH_ACTOR_LIST_MARKER_FIRST], FALSE);
        if (GetCaughtGroupCount(work, work->group - 1, 0) != 0) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            return BOX_SEARCH_SEQUENCE_SPECIES_LETTER_CLOSE;
        }
        GFL_SoundSEPlay(SEQ_SE_BEEP);
        break;
    case FRAMELIST_CURSOR_MOVE:
    case FRAMELIST_SCROLL:
    case FRAMELIST_BAR:
    case FRAMELIST_DRAG:
        ShowListArrows(work, FALSE);
        break;
    case FRAMELIST_JUMP_TOP:
    case FRAMELIST_JUMP_BOTTOM:
        FrameList_SetCursor(work->list, FrameList_GetCursor(work->list));
        if (work->param->syswk->search.species == 0) {
            PutCursorAtValue(work, BOX_SEARCH_ACTOR_LIST_MARKER_FIRST, 8, 0);
        } else {
            CellActor_SetVisible(work->actors[BOX_SEARCH_ACTOR_LIST_MARKER_FIRST], FALSE);
        }
        break;
    case FRAMELIST_PAGE_UP:
        return BoxSearch_StartButtonAnim(work, BOX_SEARCH_ACTOR_ARROW_UP, BOX_SEARCH_ARROW_UP_PRESSED,
                                         BOX_SEARCH_SEQUENCE_SPECIES_LETTER_LIST);
    case FRAMELIST_PAGE_DOWN:
        return BoxSearch_StartButtonAnim(work, BOX_SEARCH_ACTOR_ARROW_DOWN, BOX_SEARCH_ARROW_DOWN_PRESSED,
                                         BOX_SEARCH_SEQUENCE_SPECIES_LETTER_LIST);
    case FRAMELIST_NONE:
        if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_SELECT) {
            SetCriterion(work, CRITERION_SPECIES, 0);
            if (FrameList_GetScroll(work->list) == 0) {
                PutListMarkerAtRow(work, BOX_SEARCH_ACTOR_LIST_MARKER_FIRST, 0);
            }
            BoxSearch_PrintChoice(work, work->messageData, Box_Text_Empty_44);
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        } else if (IsReturnPressed(work) == TRUE) {
            work->group = 0;
            seq =
                BoxSearch_StartTouchBarAnim(work, BOX_SEARCH_ACTOR_RETURN, 0, BOX_SEARCH_SEQUENCE_SPECIES_LETTER_CLOSE);
        } else {
            pos = GetTouchedRow(work);
            if (pos >= 0 && pos <= 6) {
                work->group = pos + FrameList_GetScroll(work->list);
                if (work->group == 0) {
                    GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                    SetCriterion(work, CRITERION_SPECIES, 0);
                    PutListMarkerAtRow(work, BOX_SEARCH_ACTOR_LIST_MARKER_FIRST, pos);
                    BoxSearch_PrintChoice(work, work->messageData, Box_Text_Empty_44);
                    FrameList_SetCursor(work->list, pos);
                    return BOX_SEARCH_SEQUENCE_SPECIES_LETTER_CLOSE;
                }
                CellActor_SetVisible(work->actors[BOX_SEARCH_ACTOR_LIST_MARKER_FIRST], FALSE);
                if (GetCaughtGroupCount(work, work->group - 1, 0) != 0) {
                    GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                    FrameList_SetCursor(work->list, pos);
                    return BOX_SEARCH_SEQUENCE_SPECIES_LETTER_CLOSE;
                }
                FrameList_SetCursor(work->list, pos);
                GFL_SoundSEPlay(SEQ_SE_BEEP);
            }
        }
        break;
    }
    MoveScrollBar(work);
    return seq;
}

static int BoxSearch_SequenceSpeciesLetterClose(BoxSearchWork *work, int seq) {
    FrameList_Free(work->list);
    if (work->group != 0) {
        work->subGroup = 0;
        return BOX_SEARCH_SEQUENCE_SPECIES_OPEN;
    }
    return BOX_SEARCH_SEQUENCE_MAIN_MENU_START;
}

// Opens the list of species of a first letter
static int BoxSearch_SequenceSpeciesOpen(BoxSearchWork *work, int seq) {
    u16 count;
    u16 i;

    HideListMarkers(work);
    CreateList(work, LIST_SPECIES, 0);
    BoxSearch_PrintInfo(work, BOX_SEARCH_SEQUENCE_SPECIES_OPEN);
    count = GetCaughtGroupCount(work, work->group - 1, work->subGroup);
    if (count <= 7) {
        LoadBg3Screen(work, BOX_SEARCH_SCREEN_SHORT_LIST);
    } else {
        LoadBg3Screen(work, BOX_SEARCH_SCREEN_LONG_LIST);
        ShowListArrows(work, FALSE);
        ShowScrollBar(work);
        count = 7;
    }
    for (i = 0; i < count; i++) {
        if (work->param->syswk->search.species == FrameList_GetValue(work->list, i)) {
            PutListMarkerAtRow(work, BOX_SEARCH_ACTOR_LIST_MARKER_FIRST, i);
            break;
        }
    }
    BoxSearch_SetNextSequence(work, BOX_SEARCH_SEQUENCE_SPECIES_LIST);
    return BOX_SEARCH_SEQUENCE_LIST_WAIT;
}

// The list of species of a first letter
static int BoxSearch_SequenceSpeciesList(BoxSearchWork *work, int seq) {
    u32 ret;
    int i, count, scroll;

    ret = FrameList_Main(work->list);
    switch (ret) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        if (work->listCount > 7 || GCTX_HIDIsUsingTouch() == FALSE) {
            SetCriterion(work, CRITERION_SPECIES, FrameList_GetValue(work->list, FrameList_GetSelected(work->list)));
            PutListMarkerAtRow(work, BOX_SEARCH_ACTOR_LIST_MARKER_FIRST, ret);
            BoxSearch_PrintChoice(work, work->speciesNames, work->param->syswk->search.species);
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            work->chosen = TRUE;
            seq = BOX_SEARCH_SEQUENCE_SPECIES_CLOSE;
        }
        break;
    case FRAMELIST_CURSOR_MOVE:
    case FRAMELIST_SCROLL:
    case FRAMELIST_BAR:
    case FRAMELIST_DRAG:
        if (GetCaughtGroupCount(work, work->group - 1, work->subGroup) > 7) {
            ShowListArrows(work, FALSE);
        }
        break;
    case FRAMELIST_JUMP_TOP:
    case FRAMELIST_JUMP_BOTTOM:
        FrameList_SetCursor(work->list, FrameList_GetCursor(work->list));
        CellActor_SetVisible(work->actors[BOX_SEARCH_ACTOR_LIST_MARKER_FIRST], FALSE);
        scroll = FrameList_GetScroll(work->list);
        count = GetCaughtGroupCount(work, work->group - 1, work->subGroup);
        if (count > 8) {
            count = 8;
        }
        for (i = 0; i < count; i++) {
            if (work->param->syswk->search.species == FrameList_GetValue(work->list, scroll + i)) {
                PutListMarkerAtRow(work, BOX_SEARCH_ACTOR_LIST_MARKER_FIRST, i);
                break;
            }
        }
        break;
    case FRAMELIST_PAGE_UP:
        if (GetCaughtGroupCount(work, work->group - 1, work->subGroup) > 7) {
            return BoxSearch_StartButtonAnim(work, BOX_SEARCH_ACTOR_ARROW_UP, BOX_SEARCH_ARROW_UP_PRESSED,
                                             BOX_SEARCH_SEQUENCE_SPECIES_LIST);
        }
        break;
    case FRAMELIST_PAGE_DOWN:
        if (GetCaughtGroupCount(work, work->group - 1, work->subGroup) > 7) {
            return BoxSearch_StartButtonAnim(work, BOX_SEARCH_ACTOR_ARROW_DOWN, BOX_SEARCH_ARROW_DOWN_PRESSED,
                                             BOX_SEARCH_SEQUENCE_SPECIES_LIST);
        }
        break;
    case FRAMELIST_NONE:
        if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_SELECT) {
            SetCriterion(work, CRITERION_SPECIES, 0);
            CellActor_SetVisible(work->actors[BOX_SEARCH_ACTOR_LIST_MARKER_FIRST], FALSE);
            BoxSearch_PrintChoice(work, work->messageData, Box_Text_Empty_44);
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        } else if (IsReturnPressed(work) == TRUE) {
            work->chosen = FALSE;
            seq = BoxSearch_StartTouchBarAnim(work, BOX_SEARCH_ACTOR_RETURN, 0, BOX_SEARCH_SEQUENCE_SPECIES_CLOSE);
        } else {
            i = GetTouchedRow(work);
            if (i >= 0 && i <= 6 && i < work->listRows) {
                SetCriterion(work, CRITERION_SPECIES,
                             FrameList_GetValue(work->list, i + FrameList_GetScroll(work->list)));
                PutListMarkerAtRow(work, BOX_SEARCH_ACTOR_LIST_MARKER_FIRST, i);
                BoxSearch_PrintChoice(work, work->speciesNames, work->param->syswk->search.species);
                FrameList_SetCursor(work->list, i);
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                work->chosen = TRUE;
                seq = BOX_SEARCH_SEQUENCE_SPECIES_CLOSE;
            }
        }
        break;
    }
    if (GetCaughtGroupCount(work, work->group - 1, work->subGroup) > 7) {
        MoveScrollBar(work);
    }
    return seq;
}

static int BoxSearch_SequenceSpeciesClose(BoxSearchWork *work, int seq) {
    FrameList_Free(work->list);
    if (work->chosen == FALSE) {
        return BOX_SEARCH_SEQUENCE_SPECIES_LETTER_OPEN;
    }
    return BOX_SEARCH_SEQUENCE_MAIN_MENU_START;
}

// Opens the list of natures
static int BoxSearch_SequenceNatureOpen(BoxSearchWork *work, int seq) {
    BoxSearch_HideMainMenu(work);
    CreateList(work, LIST_NATURE, 0);
    ShowListArrows(work, FALSE);
    BoxSearch_PrintInfo(work, BOX_SEARCH_SEQUENCE_NATURE_OPEN);
    LoadBg3Screen(work, BOX_SEARCH_SCREEN_LONG_LIST);
    BoxSearch_PrintListTitle(work, 1);
    if (work->param->syswk->search.nature == 0) {
        BoxSearch_PrintChoice(work, work->messageData, Box_Text_Empty_44);
    } else {
        BoxSearch_PrintChoice(work, work->natureNames, work->param->syswk->search.nature - 1);
    }
    ShowScrollBar(work);
    BoxSearch_SetNextSequence(work, BOX_SEARCH_SEQUENCE_NATURE_LIST);
    return BOX_SEARCH_SEQUENCE_LIST_WAIT;
}

// The list of natures
static int BoxSearch_SequenceNatureList(BoxSearchWork *work, int seq) {
    u32 ret;
    int pos;

    ret = FrameList_Main(work->list);
    switch (ret) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        SetCriterion(work, CRITERION_NATURE, FrameList_GetSelected(work->list));
        PutListMarkerAtRow(work, BOX_SEARCH_ACTOR_LIST_MARKER_FIRST, ret);
        if (work->param->syswk->search.nature == 0) {
            BoxSearch_PrintChoice(work, work->messageData, Box_Text_Empty_44);
        } else {
            BoxSearch_PrintChoice(work, work->natureNames, work->param->syswk->search.nature - 1);
        }
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        seq = BOX_SEARCH_SEQUENCE_NATURE_CLOSE;
        break;
    case FRAMELIST_CURSOR_MOVE:
    case FRAMELIST_SCROLL:
    case FRAMELIST_BAR:
    case FRAMELIST_DRAG:
        ShowListArrows(work, FALSE);
        break;
    case FRAMELIST_JUMP_TOP:
    case FRAMELIST_JUMP_BOTTOM:
        FrameList_SetCursor(work->list, FrameList_GetCursor(work->list));
        PutCursorAtValue(work, BOX_SEARCH_ACTOR_LIST_MARKER_FIRST, 8, work->param->syswk->search.nature);
        break;
    case FRAMELIST_PAGE_UP:
        return BoxSearch_StartButtonAnim(work, BOX_SEARCH_ACTOR_ARROW_UP, BOX_SEARCH_ARROW_UP_PRESSED,
                                         BOX_SEARCH_SEQUENCE_NATURE_LIST);
    case FRAMELIST_PAGE_DOWN:
        return BoxSearch_StartButtonAnim(work, BOX_SEARCH_ACTOR_ARROW_DOWN, BOX_SEARCH_ARROW_DOWN_PRESSED,
                                         BOX_SEARCH_SEQUENCE_NATURE_LIST);
    case FRAMELIST_NONE:
        if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_SELECT) {
            SetCriterion(work, CRITERION_NATURE, 0);
            if (FrameList_GetScroll(work->list) == 0) {
                PutListMarkerAtRow(work, BOX_SEARCH_ACTOR_LIST_MARKER_FIRST, 0);
            } else {
                CellActor_SetVisible(work->actors[BOX_SEARCH_ACTOR_LIST_MARKER_FIRST], FALSE);
            }
            BoxSearch_PrintChoice(work, work->messageData, Box_Text_Empty_44);
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        } else if (IsReturnPressed(work) == TRUE) {
            seq = BoxSearch_StartTouchBarAnim(work, BOX_SEARCH_ACTOR_RETURN, 0, BOX_SEARCH_SEQUENCE_NATURE_CLOSE);
        } else {
            pos = GetTouchedRow(work);
            if (pos >= 0 && pos <= 6) {
                SetCriterion(work, CRITERION_NATURE, pos + FrameList_GetScroll(work->list));
                PutListMarkerAtRow(work, BOX_SEARCH_ACTOR_LIST_MARKER_FIRST, pos);
                if (work->param->syswk->search.nature == 0) {
                    BoxSearch_PrintChoice(work, work->messageData, Box_Text_Empty_44);
                } else {
                    BoxSearch_PrintChoice(work, work->natureNames, work->param->syswk->search.nature - 1);
                }
                FrameList_SetCursor(work->list, pos);
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                seq = BOX_SEARCH_SEQUENCE_NATURE_CLOSE;
            }
        }
        break;
    }
    MoveScrollBar(work);
    return seq;
}

static int BoxSearch_SequenceNatureClose(BoxSearchWork *work, int seq) {
    FrameList_Free(work->list);
    return BOX_SEARCH_SEQUENCE_MAIN_MENU_START;
}

// Opens the list of first letters of abilities
static int BoxSearch_SequenceAbilityLetterOpen(BoxSearchWork *work, int seq) {
    BoxSearch_HideMainMenu(work);
    CreateList(work, LIST_ABILITY_LETTER, work->group);
    ShowListArrows(work, FALSE);
    BoxSearch_PrintInfo(work, BOX_SEARCH_SEQUENCE_ABILITY_LETTER_OPEN);
    LoadBg3Screen(work, BOX_SEARCH_SCREEN_LONG_LIST);
    BoxSearch_PrintListTitle(work, 10);
    if (work->param->syswk->search.ability == 0) {
        BoxSearch_PrintChoice(work, work->messageData, Box_Text_Empty_44);
    } else {
        BoxSearch_PrintChoice(work, work->abilityNames, work->param->syswk->search.ability);
    }
    ShowScrollBar(work);
    BoxSearch_SetNextSequence(work, BOX_SEARCH_SEQUENCE_ABILITY_LETTER_LIST);
    return BOX_SEARCH_SEQUENCE_LIST_WAIT;
}

// The list of first letters of abilities
static int BoxSearch_SequenceAbilityLetterList(BoxSearchWork *work, int seq) {
    int pos;

    switch (FrameList_Main(work->list)) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        work->group = FrameList_GetSelected(work->list);
        if (work->group == 0) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            SetCriterion(work, CRITERION_ABILITY, 0);
            PutListMarkerAtRow(work, BOX_SEARCH_ACTOR_LIST_MARKER_FIRST, 0);
            BoxSearch_PrintChoice(work, work->messageData, Box_Text_Empty_44);
            return BOX_SEARCH_SEQUENCE_ABILITY_LETTER_CLOSE;
        }
        CellActor_SetVisible(work->actors[BOX_SEARCH_ACTOR_LIST_MARKER_FIRST], FALSE);
        if (GetAbilityGroupSize(work->group - 1, 0) != 0) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            return BOX_SEARCH_SEQUENCE_ABILITY_LETTER_CLOSE;
        }
        GFL_SoundSEPlay(SEQ_SE_BEEP);
        break;
    case FRAMELIST_CURSOR_MOVE:
    case FRAMELIST_SCROLL:
    case FRAMELIST_BAR:
    case FRAMELIST_DRAG:
        ShowListArrows(work, FALSE);
        break;
    case FRAMELIST_JUMP_TOP:
    case FRAMELIST_JUMP_BOTTOM:
        FrameList_SetCursor(work->list, FrameList_GetCursor(work->list));
        if (work->param->syswk->search.ability == 0) {
            PutCursorAtValue(work, BOX_SEARCH_ACTOR_LIST_MARKER_FIRST, 8, 0);
        } else {
            CellActor_SetVisible(work->actors[BOX_SEARCH_ACTOR_LIST_MARKER_FIRST], FALSE);
        }
        break;
    case FRAMELIST_PAGE_UP:
        return BoxSearch_StartButtonAnim(work, BOX_SEARCH_ACTOR_ARROW_UP, BOX_SEARCH_ARROW_UP_PRESSED,
                                         BOX_SEARCH_SEQUENCE_ABILITY_LETTER_LIST);
    case FRAMELIST_PAGE_DOWN:
        return BoxSearch_StartButtonAnim(work, BOX_SEARCH_ACTOR_ARROW_DOWN, BOX_SEARCH_ARROW_DOWN_PRESSED,
                                         BOX_SEARCH_SEQUENCE_ABILITY_LETTER_LIST);
    case FRAMELIST_NONE:
        if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_SELECT) {
            SetCriterion(work, CRITERION_ABILITY, 0);
            if (FrameList_GetScroll(work->list) == 0) {
                PutListMarkerAtRow(work, BOX_SEARCH_ACTOR_LIST_MARKER_FIRST, 0);
            }
            BoxSearch_PrintChoice(work, work->messageData, Box_Text_Empty_44);
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        } else if (IsReturnPressed(work) == TRUE) {
            work->group = 0;
            seq =
                BoxSearch_StartTouchBarAnim(work, BOX_SEARCH_ACTOR_RETURN, 0, BOX_SEARCH_SEQUENCE_ABILITY_LETTER_CLOSE);
        } else {
            pos = GetTouchedRow(work);
            if (pos >= 0 && pos <= 6) {
                work->group = pos + FrameList_GetScroll(work->list);
                if (work->group == 0) {
                    SetCriterion(work, CRITERION_ABILITY, 0);
                    PutListMarkerAtRow(work, BOX_SEARCH_ACTOR_LIST_MARKER_FIRST, pos);
                    BoxSearch_PrintChoice(work, work->messageData, Box_Text_Empty_44);
                    FrameList_SetCursor(work->list, pos);
                    return BOX_SEARCH_SEQUENCE_ABILITY_LETTER_CLOSE;
                }
                CellActor_SetVisible(work->actors[BOX_SEARCH_ACTOR_LIST_MARKER_FIRST], FALSE);
                if (GetAbilityGroupSize(work->group - 1, 0) != 0) {
                    GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                    FrameList_SetCursor(work->list, pos);
                    return BOX_SEARCH_SEQUENCE_ABILITY_LETTER_CLOSE;
                }
                FrameList_SetCursor(work->list, pos);
                GFL_SoundSEPlay(SEQ_SE_BEEP);
            }
        }
        break;
    }
    MoveScrollBar(work);
    return seq;
}

static int BoxSearch_SequenceAbilityLetterClose(BoxSearchWork *work, int seq) {
    FrameList_Free(work->list);
    if (work->group != 0) {
        work->subGroup = 0;
        return BOX_SEARCH_SEQUENCE_ABILITY_OPEN;
    }
    return BOX_SEARCH_SEQUENCE_MAIN_MENU_START;
}

// Opens the list of abilities of a first letter
static int BoxSearch_SequenceAbilityOpen(BoxSearchWork *work, int seq) {
    u16 count;
    u16 i;

    HideListMarkers(work);
    CreateList(work, LIST_ABILITY, 0);
    BoxSearch_PrintInfo(work, BOX_SEARCH_SEQUENCE_ABILITY_OPEN);
    count = GetAbilityGroupSize(work->group - 1, work->subGroup);
    if (count <= 7) {
        LoadBg3Screen(work, BOX_SEARCH_SCREEN_SHORT_LIST);
    } else {
        LoadBg3Screen(work, BOX_SEARCH_SCREEN_LONG_LIST);
        ShowListArrows(work, FALSE);
        ShowScrollBar(work);
        count = 7;
    }
    for (i = 0; i < count; i++) {
        if (work->param->syswk->search.ability == FrameList_GetValue(work->list, i)) {
            PutListMarkerAtRow(work, BOX_SEARCH_ACTOR_LIST_MARKER_FIRST, i);
            break;
        }
    }
    BoxSearch_SetNextSequence(work, BOX_SEARCH_SEQUENCE_ABILITY_LIST);
    return BOX_SEARCH_SEQUENCE_LIST_WAIT;
}

// The list of abilities of a first letter
static int BoxSearch_SequenceAbilityList(BoxSearchWork *work, int seq) {
    u32 ret;
    int i, count, scroll;

    ret = FrameList_Main(work->list);
    switch (ret) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        if (work->listCount > 7 || GCTX_HIDIsUsingTouch() == FALSE) {
            SetCriterion(work, CRITERION_ABILITY, FrameList_GetValue(work->list, FrameList_GetSelected(work->list)));
            PutListMarkerAtRow(work, BOX_SEARCH_ACTOR_LIST_MARKER_FIRST, ret);
            BoxSearch_PrintChoice(work, work->abilityNames, work->param->syswk->search.ability);
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            work->chosen = TRUE;
            seq = BOX_SEARCH_SEQUENCE_ABILITY_CLOSE;
        }
        break;
    case FRAMELIST_CURSOR_MOVE:
    case FRAMELIST_SCROLL:
    case FRAMELIST_BAR:
    case FRAMELIST_DRAG:
        if (GetAbilityGroupSize(work->group - 1, work->subGroup) > 7) {
            ShowListArrows(work, FALSE);
        }
        break;
    case FRAMELIST_JUMP_TOP:
    case FRAMELIST_JUMP_BOTTOM:
        FrameList_SetCursor(work->list, FrameList_GetCursor(work->list));
        CellActor_SetVisible(work->actors[BOX_SEARCH_ACTOR_LIST_MARKER_FIRST], FALSE);
        scroll = FrameList_GetScroll(work->list);
        count = GetAbilityGroupSize(work->group - 1, work->subGroup);
        if (count > 8) {
            count = 8;
        }
        for (i = 0; i < count; i++) {
            if (work->param->syswk->search.ability == FrameList_GetValue(work->list, scroll + i)) {
                PutListMarkerAtRow(work, BOX_SEARCH_ACTOR_LIST_MARKER_FIRST, i);
                break;
            }
        }
        break;
    case FRAMELIST_PAGE_UP:
        if (GetAbilityGroupSize(work->group - 1, work->subGroup) > 7) {
            return BoxSearch_StartButtonAnim(work, BOX_SEARCH_ACTOR_ARROW_UP, BOX_SEARCH_ARROW_UP_PRESSED,
                                             BOX_SEARCH_SEQUENCE_ABILITY_LIST);
        }
        break;
    case FRAMELIST_PAGE_DOWN:
        if (GetAbilityGroupSize(work->group - 1, work->subGroup) > 7) {
            return BoxSearch_StartButtonAnim(work, BOX_SEARCH_ACTOR_ARROW_DOWN, BOX_SEARCH_ARROW_DOWN_PRESSED,
                                             BOX_SEARCH_SEQUENCE_ABILITY_LIST);
        }
        break;
    case FRAMELIST_NONE:
        if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_SELECT) {
            SetCriterion(work, CRITERION_ABILITY, 0);
            CellActor_SetVisible(work->actors[BOX_SEARCH_ACTOR_LIST_MARKER_FIRST], FALSE);
            BoxSearch_PrintChoice(work, work->messageData, Box_Text_Empty_44);
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        } else if (IsReturnPressed(work) == TRUE) {
            work->chosen = FALSE;
            seq = BoxSearch_StartTouchBarAnim(work, BOX_SEARCH_ACTOR_RETURN, 0, BOX_SEARCH_SEQUENCE_ABILITY_CLOSE);
        } else {
            i = GetTouchedRow(work);
            if (i >= 0 && i <= 6 && i < work->listRows) {
                SetCriterion(work, CRITERION_ABILITY,
                             FrameList_GetValue(work->list, i + FrameList_GetScroll(work->list)));
                PutListMarkerAtRow(work, BOX_SEARCH_ACTOR_LIST_MARKER_FIRST, i);
                BoxSearch_PrintChoice(work, work->abilityNames, work->param->syswk->search.ability);
                FrameList_SetCursor(work->list, i);
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                work->chosen = TRUE;
                seq = BOX_SEARCH_SEQUENCE_ABILITY_CLOSE;
            }
        }
        break;
    }
    if (GetAbilityGroupSize(work->group - 1, work->subGroup) > 7) {
        MoveScrollBar(work);
    }
    return seq;
}

static int BoxSearch_SequenceAbilityClose(BoxSearchWork *work, int seq) {
    FrameList_Free(work->list);
    if (work->chosen == FALSE) {
        return BOX_SEARCH_SEQUENCE_ABILITY_LETTER_OPEN;
    }
    return BOX_SEARCH_SEQUENCE_MAIN_MENU_START;
}

// Opens the list of sexes
static int BoxSearch_SequenceSexOpen(BoxSearchWork *work, int seq) {
    BoxSearch_HideMainMenu(work);
    CreateList(work, LIST_SEX, 0);
    BoxSearch_PrintInfo(work, BOX_SEARCH_SEQUENCE_SEX_OPEN);
    LoadBg3Screen(work, BOX_SEARCH_SCREEN_SHORT_LIST);
    BoxSearch_PrintListTitle(work, 3);
    BoxSearch_PrintChoice(work, work->messageData, sSexCriterionMsgs[work->param->syswk->search.sex]);
    PutListMarkerAtRow(work, BOX_SEARCH_ACTOR_LIST_MARKER_FIRST, work->param->syswk->search.sex);
    BoxSearch_SetNextSequence(work, BOX_SEARCH_SEQUENCE_SEX_LIST);
    return BOX_SEARCH_SEQUENCE_LIST_WAIT;
}

// The list of sexes
static int BoxSearch_SequenceSexList(BoxSearchWork *work, int seq) {
    u32 ret;
    int pos;

    ret = FrameList_Main(work->list);
    switch (ret) {
    case BOX_SEARCH_GENDER_ANY:
    case BOX_SEARCH_GENDER_MALE:
    case BOX_SEARCH_GENDER_FEMALE:
    case BOX_SEARCH_GENDER_UNKNOWN:
        if (GCTX_HIDIsUsingTouch() == FALSE) {
            SetCriterion(work, CRITERION_SEX, ret);
            PutListMarkerAtRow(work, BOX_SEARCH_ACTOR_LIST_MARKER_FIRST, ret);
            BoxSearch_PrintChoice(work, work->messageData, sSexCriterionMsgs[work->param->syswk->search.sex]);
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            seq = BOX_SEARCH_SEQUENCE_SEX_CLOSE;
        }
        break;
    case FRAMELIST_JUMP_TOP:
    case FRAMELIST_JUMP_BOTTOM:
        FrameList_SetCursor(work->list, FrameList_GetCursor(work->list));
        break;
    case FRAMELIST_NONE:
        if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_SELECT) {
            SetCriterion(work, CRITERION_SEX, BOX_SEARCH_GENDER_ANY);
            PutListMarkerAtRow(work, BOX_SEARCH_ACTOR_LIST_MARKER_FIRST, 0);
            BoxSearch_PrintChoice(work, work->messageData, sSexCriterionMsgs[work->param->syswk->search.sex]);
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        } else if (IsReturnPressed(work) == TRUE) {
            seq = BoxSearch_StartTouchBarAnim(work, BOX_SEARCH_ACTOR_RETURN, 0, BOX_SEARCH_SEQUENCE_SEX_CLOSE);
        } else {
            pos = GetTouchedRow(work);
            if (pos >= 0 && pos <= 3) {
                SetCriterion(work, CRITERION_SEX, pos);
                PutListMarkerAtRow(work, BOX_SEARCH_ACTOR_LIST_MARKER_FIRST, pos);
                BoxSearch_PrintChoice(work, work->messageData, sSexCriterionMsgs[work->param->syswk->search.sex]);
                FrameList_SetCursor(work->list, pos);
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                seq = BOX_SEARCH_SEQUENCE_SEX_CLOSE;
            }
        }
        break;
    }
    return seq;
}

static int BoxSearch_SequenceSexClose(BoxSearchWork *work, int seq) {
    FrameList_Free(work->list);
    return BOX_SEARCH_SEQUENCE_MAIN_MENU_START;
}

// Opens the list of held item choices
static int BoxSearch_SequenceItemOpen(BoxSearchWork *work, int seq) {
    BoxSearch_HideMainMenu(work);
    CreateList(work, LIST_ITEM, 0);
    BoxSearch_PrintInfo(work, BOX_SEARCH_SEQUENCE_ITEM_OPEN);
    LoadBg3Screen(work, BOX_SEARCH_SCREEN_SHORT_LIST);
    BoxSearch_PrintListTitle(work, 4);
    BoxSearch_PrintChoice(work, work->messageData, sItemCriterionMsgs[work->param->syswk->search.item]);
    PutListMarkerAtRow(work, BOX_SEARCH_ACTOR_LIST_MARKER_FIRST, work->param->syswk->search.item);
    BoxSearch_SetNextSequence(work, BOX_SEARCH_SEQUENCE_ITEM_LIST);
    return BOX_SEARCH_SEQUENCE_LIST_WAIT;
}

// The list of held item choices
static int BoxSearch_SequenceItemList(BoxSearchWork *work, int seq) {
    u32 ret;
    int pos;

    ret = FrameList_Main(work->list);
    switch (ret) {
    case BOX_SEARCH_ITEM_ANY:
    case BOX_SEARCH_ITEM_WITHOUT:
    case BOX_SEARCH_ITEM_WITH:
        if (GCTX_HIDIsUsingTouch() == FALSE) {
            SetCriterion(work, CRITERION_ITEM, ret);
            PutListMarkerAtRow(work, BOX_SEARCH_ACTOR_LIST_MARKER_FIRST, ret);
            BoxSearch_PrintChoice(work, work->messageData, sItemCriterionMsgs[work->param->syswk->search.item]);
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            seq = BOX_SEARCH_SEQUENCE_ITEM_CLOSE;
        }
        break;
    case FRAMELIST_JUMP_TOP:
    case FRAMELIST_JUMP_BOTTOM:
        FrameList_SetCursor(work->list, FrameList_GetCursor(work->list));
        break;
    case FRAMELIST_NONE:
        if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_SELECT) {
            SetCriterion(work, CRITERION_ITEM, BOX_SEARCH_ITEM_ANY);
            PutListMarkerAtRow(work, BOX_SEARCH_ACTOR_LIST_MARKER_FIRST, 0);
            BoxSearch_PrintChoice(work, work->messageData, sItemCriterionMsgs[work->param->syswk->search.item]);
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        } else if (IsReturnPressed(work) == TRUE) {
            seq = BoxSearch_StartTouchBarAnim(work, BOX_SEARCH_ACTOR_RETURN, 0, BOX_SEARCH_SEQUENCE_ITEM_CLOSE);
        } else {
            pos = GetTouchedRow(work);
            if (pos >= 0 && pos <= 2) {
                SetCriterion(work, CRITERION_ITEM, pos);
                PutListMarkerAtRow(work, BOX_SEARCH_ACTOR_LIST_MARKER_FIRST, pos);
                BoxSearch_PrintChoice(work, work->messageData, sItemCriterionMsgs[work->param->syswk->search.item]);
                FrameList_SetCursor(work->list, pos);
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                seq = BOX_SEARCH_SEQUENCE_ITEM_CLOSE;
            }
        }
        break;
    }
    return seq;
}

static int BoxSearch_SequenceItemClose(BoxSearchWork *work, int seq) {
    FrameList_Free(work->list);
    return BOX_SEARCH_SEQUENCE_MAIN_MENU_START;
}

// Opens the list of markings
static int BoxSearch_SequenceMarkingOpen(BoxSearchWork *work, int seq) {
    int i;

    BoxSearch_HideMainMenu(work);
    CreateList(work, LIST_MARKING, 0);
    BoxSearch_PrintInfo(work, BOX_SEARCH_SEQUENCE_MARKING_OPEN);
    LoadBg3Screen(work, BOX_SEARCH_SCREEN_SHORT_LIST);
    BoxSearch_PrintListTitle(work, 5);
    for (i = 0; i < BOX_MARK_COUNT; i++) {
        PutListMarkerAtRow(work, i + BOX_SEARCH_ACTOR_LIST_MARKER_FIRST, i);
        CellActor_SetVisible(work->actors[i + BOX_SEARCH_ACTOR_LIST_MARKER_FIRST], GetMark(work, i));
    }
    ShowMarks(work, BOX_SEARCH_ACTOR_CRITERION_MARK_FIRST);
    ShowMarks(work, BOX_SEARCH_ACTOR_LIST_MARK_FIRST);
    PutMarkActors(work, BOX_SEARCH_MARK_LAYOUT_LIST);
    SetActorsVisible(work, BOX_SEARCH_ACTOR_CRITERION_MARK_FIRST, TRUE);
    SetActorsVisible(work, BOX_SEARCH_ACTOR_LIST_MARK_FIRST, TRUE);
    BoxSearch_SetNextSequence(work, BOX_SEARCH_SEQUENCE_MARKING_LIST);
    return BOX_SEARCH_SEQUENCE_LIST_WAIT;
}

// The list of markings, which turns each on and off
static int BoxSearch_SequenceMarkingList(BoxSearchWork *work, int seq) {
    u32 ret;
    u32 i;
    int pos;
    u32 on;

    ret = FrameList_Main(work->list);
    switch (ret) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        if (GCTX_HIDIsUsingTouch() != FALSE) {
            break;
        }
        on = GetMark(work, ret) ^ 1;
        SetMark(work, ret, on);
        CellActor_SetVisible(work->actors[ret + BOX_SEARCH_ACTOR_LIST_MARKER_FIRST], on);
        ShowMarks(work, BOX_SEARCH_ACTOR_CRITERION_MARK_FIRST);
        ShowMarks(work, BOX_SEARCH_ACTOR_LIST_MARK_FIRST);
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        break;
    case FRAMELIST_JUMP_TOP:
    case FRAMELIST_JUMP_BOTTOM:
        FrameList_SetCursor(work->list, FrameList_GetCursor(work->list));
        break;
    case FRAMELIST_NONE:
        if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_SELECT) {
            for (i = 0; i < BOX_MARK_COUNT; i++) {
                SetMark(work, i, FALSE);
                CellActor_SetVisible(work->actors[i + BOX_SEARCH_ACTOR_LIST_MARKER_FIRST], FALSE);
            }
            ShowMarks(work, BOX_SEARCH_ACTOR_CRITERION_MARK_FIRST);
            ShowMarks(work, BOX_SEARCH_ACTOR_LIST_MARK_FIRST);
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        } else if (IsReturnPressed(work) == TRUE) {
            seq = BoxSearch_StartTouchBarAnim(work, BOX_SEARCH_ACTOR_RETURN, 0, BOX_SEARCH_SEQUENCE_SEX_CLOSE);
        } else {
            pos = GetTouchedRow(work);
            if (pos >= 0 && pos <= 5) {
                on = GetMark(work, pos) ^ 1;
                SetMark(work, pos, on);
                CellActor_SetVisible(work->actors[pos + BOX_SEARCH_ACTOR_LIST_MARKER_FIRST], on);
                FrameList_SetCursor(work->list, pos);
                ShowMarks(work, BOX_SEARCH_ACTOR_CRITERION_MARK_FIRST);
                ShowMarks(work, BOX_SEARCH_ACTOR_LIST_MARK_FIRST);
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            }
        }
        break;
    }
    return seq;
}

static int BoxSearch_SequenceMarkingClose(BoxSearchWork *work, int seq) {
    FrameList_Free(work->list);
    return BOX_SEARCH_SEQUENCE_MAIN_MENU_START;
}

// Turns the search on
static int BoxSearch_SequenceSearchOn(BoxSearchWork *work, int seq) {
    BoxSearch_SetSwitchAnims(work, BOX_SEARCH_MENU_SEARCH_ON);
    SetCriterion(work, CRITERION_ACTIVE, TRUE);
    if (CursorMove_IsCursorVisible(work->cursorMove) == TRUE) {
        CellActor_SetSequence(work->actors[BOX_SEARCH_ACTOR_ON_BUTTON], 13);
    }
    return BOX_SEARCH_SEQUENCE_END;
}

// Turns the search off
static int BoxSearch_SequenceSearchOff(BoxSearchWork *work, int seq) {
    BoxSearch_SetSwitchAnims(work, BOX_SEARCH_MENU_SEARCH_OFF);
    SetCriterion(work, CRITERION_ACTIVE, FALSE);
    if (CursorMove_IsCursorVisible(work->cursorMove) == TRUE) {
        CellActor_SetSequence(work->actors[BOX_SEARCH_ACTOR_OFF_BUTTON], 16);
    }
    return BOX_SEARCH_SEQUENCE_END;
}

// Clears the criteria
static int BoxSearch_SequenceClearCriteria(BoxSearchWork *work, int seq) {
    ClearAllCriteria(work);
    PrintCriteria(work, TRUE);
    ShowMarks(work, BOX_SEARCH_ACTOR_CRITERION_MARK_FIRST);
    if (CursorMove_IsCursorVisible(work->cursorMove) == TRUE) {
        CellActor_SetSequence(work->actors[BOX_SEARCH_ACTOR_CLEAR_BUTTON], 10);
    }
    return BOX_SEARCH_SEQUENCE_MAIN_MENU;
}

static int BoxSearch_SequenceUnused2(BoxSearchWork *work, int seq) {
    return seq;
}

// Waits for a list to be drawn
static int BoxSearch_SequenceListWait(BoxSearchWork *work, int seq) {
    if (FrameList_Draw(work->list) == FALSE) {
        if (GCTX_HIDIsUsingTouch() == FALSE) {
            FrameList_ShowCursor(work->list);
        }
        seq = work->nextSequence;
    }
    return seq;
}

// Waits for a list's arrow to be animated
static int BoxSearch_SequenceListArrowWait(BoxSearchWork *work, int seq) {
    switch (work->buttonAnimSequence) {
    case BOX_SEARCH_ARROW_WAIT_LIST:
        if (FrameList_Main(work->list) == FRAMELIST_NONE) {
            work->buttonAnimSequence++;
        }
        MoveScrollBar(work);
        break;
    case BOX_SEARCH_ARROW_WAIT_ANIMATION:
        if (CellActor_IsAnimActive(work->actors[work->buttonActor]) == FALSE) {
            work->buttonAnimSequence = BOX_SEARCH_ARROW_WAIT_LIST;
            ShowListArrows(work, FALSE);
            return work->nextSequence;
        }
        break;
    }
    return BOX_SEARCH_SEQUENCE_LIST_ARROW_WAIT;
}

static int BoxSearch_SequenceUnused3(BoxSearchWork *work, int seq) {
    return seq;
}

// Waits for a button to be animated
static int BoxSearch_SequenceButtonAnimWait(BoxSearchWork *work, int seq) {
    if (work->buttonActor == BOX_SEARCH_ACTOR_RETURN) {
        if (TouchBar_GetDecided(work->touchBar) == TOUCHBAR_ICON_RETURN) {
            return work->nextSequence;
        }
    } else if (CellActor_IsAnimActive(work->actors[work->buttonActor]) == FALSE) {
        return work->nextSequence;
    }
    return seq;
}

static int BoxSearch_SequenceStartChosenList(BoxSearchWork *work, int seq) {
    return sMainMenuSeqs[work->menuPosition];
}

static void BoxSearch_SetNextSequence(BoxSearchWork *work, int seq) {
    work->nextSequence = seq;
}

// Animates a button, then goes on to next
static int BoxSearch_StartTouchBarAnim(BoxSearchWork *work, int actor, u32 anim, int next) {
    if (actor != -1) {
        SetActorAnim(work, actor, anim);
    }
    work->buttonActor = actor;
    BoxSearch_SetNextSequence(work, next);
    return BOX_SEARCH_SEQUENCE_BUTTON_ANIM_WAIT;
}

static int BoxSearch_StartButtonAnim(BoxSearchWork *work, int actor, u32 anim, int next) {
    SetActorAnim(work, actor, anim);
    work->buttonActor = actor;
    work->buttonAnimSequence = BOX_SEARCH_ARROW_WAIT_LIST;
    BoxSearch_SetNextSequence(work, next);
    return BOX_SEARCH_SEQUENCE_LIST_ARROW_WAIT;
}

// The main menu's cursor shows on a button
static void BoxSearch_MainMenuCursorOn(void *data, int pos, int previousPosition) {
    BoxSearchWork *work = data;
    int i;

    for (i = 0; i <= BOX_SEARCH_ACTOR_OFF_BUTTON; i++) {
        if (pos == i) {
            CellActor_SetSequence(work->actors[i], sMainMenuButtonAnims[i][1]);
        } else {
            CellActor_SetSequence(work->actors[i], sMainMenuButtonAnims[i][0]);
        }
    }
}

static void BoxSearch_MainMenuCursorOff(void *data, int pos, int previousPosition) {
    BoxSearchWork *work = data;
    int i;

    for (i = 0; i <= BOX_SEARCH_ACTOR_OFF_BUTTON; i++) {
        CellActor_SetSequence(work->actors[i], sMainMenuButtonAnims[i][0]);
    }
}

static void BoxSearch_MainMenuCursorMove(void *data, int pos, int previousPosition) {
    BoxSearchWork *work = data;
    int i;

    for (i = 0; i <= BOX_SEARCH_ACTOR_OFF_BUTTON; i++) {
        if (pos == i) {
            CellActor_SetSequence(work->actors[i], sMainMenuButtonAnims[i][1]);
        } else {
            CellActor_SetSequence(work->actors[i], sMainMenuButtonAnims[i][0]);
        }
    }
}

static void BoxSearch_MainMenuCursorTouch(void *data, int pos, int previousPosition) {
}

static void BoxSearch_SetSwitchAnims(BoxSearchWork *work, unsigned int type) {
    CellActor_SetSequence(work->actors[BOX_SEARCH_ACTOR_ON_INDICATOR],
                          sSwitchAnims[type - BOX_SEARCH_MENU_SEARCH_ON][0]);
    CellActor_SetSequence(work->actors[BOX_SEARCH_ACTOR_OFF_INDICATOR],
                          sSwitchAnims[type - BOX_SEARCH_MENU_SEARCH_ON][1]);
}

static void BoxSearch_ShowSwitch(BoxSearchWork *work) {
    if (work->param->syswk->search.active) {
        BoxSearch_SetSwitchAnims(work, BOX_SEARCH_MENU_SEARCH_ON);
    } else {
        BoxSearch_SetSwitchAnims(work, BOX_SEARCH_MENU_SEARCH_OFF);
    }
}

static void BoxSearch_LoadStrings(BoxSearchWork *work) {
    int i;

    for (i = 0; i < BOX_SEARCH_STRING_COUNT - 1; i++) {
        work->strings[i] = GFL_MessageDataLoadStringBufferNew(work->messageData, sStringMsgs[i]);
    }
    if (work->param->param->mode == BOX_MODE_MOVE_POKEMON) {
        work->strings[BOX_SEARCH_STRING_TITLE] =
            GFL_MessageDataLoadStringBufferNew(work->messageData, Box_Text_OrganizeBoxEs);
    } else {
        work->strings[BOX_SEARCH_STRING_TITLE] =
            GFL_MessageDataLoadStringBufferNew(work->messageData, Box_Text_BattleBox_2);
    }
    work->stringBuffer = GFL_StringBufCreate(128, work->heapId);
}

static void BoxSearch_FreeStrings(BoxSearchWork *work) {
    int i;

    GFL_StringBufFree(work->stringBuffer);
    for (i = 0; i < BOX_SEARCH_STRING_COUNT; i++) {
        GFL_StringBufFree(work->strings[i]);
    }
}

static void BoxSearch_PrintString(BoxSearchWork *work, u32 win, u32 string, int x, int y) {
    PrintWindow_Print(&work->printWindows[win], work->printQueue, x, y, work->strings[string], work->font,
                      sWindowData[win]->color);
}

static void BoxSearch_PrintMessage(BoxSearchWork *work, u32 win, u32 messageId, int x, int y) {
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(work->messageData, messageId);

    PrintWindow_Print(&work->printWindows[win], work->printQueue, x, y, str, work->font, sWindowData[win]->color);
    GFL_StringBufFree(str);
}

// Prints a first letter of abilities, grayed out when no ability starts with it
static void AbilityLetterList_PrintRow(void *data, u32 index, PrintWindow *window, s16 y, BOOL firstBG) {
    BoxSearchWork *work = data;

    if (index == 0 || GetAbilityGroupSize(index - 1, 0) != 0) {
        PrintListRow(work, index, window, work->messageData);
    } else {
        PrintListRowGray(work, index, window, work->messageData);
    }
    if (index == 0 && work->param->syswk->search.ability == 0) {
        PutListMarker(work, BOX_SEARCH_ACTOR_LIST_MARKER_FIRST, y + 12);
    }
}

// Prints a first letter of species, grayed out when no species caught starts with it
static void SpeciesLetterList_PrintRow(void *data, u32 index, PrintWindow *window, s16 y, BOOL firstBG) {
    BoxSearchWork *work = data;

    if (index == 0 || GetCaughtGroupCount(work, index - 1, 0) != 0) {
        PrintListRow(work, index, window, work->messageData);
    } else {
        PrintListRowGray(work, index, window, work->messageData);
    }
    if (index == 0 && work->param->syswk->search.species == 0) {
        PutListMarker(work, BOX_SEARCH_ACTOR_LIST_MARKER_FIRST, y + 12);
    }
}

static void ListMoveNone(void *data, u32 index, BOOL moved) {
}

static void ListScroll(void *data, s16 delta) {
    BoxSearchWork *work = data;

    ScrollListMarkers(work, -delta);
    ShowListArrows(work, TRUE);
}

static void SpeciesList_PrintRow(void *data, u32 index, PrintWindow *window, s16 y, BOOL firstBG) {
    BoxSearchWork *work = data;

    PrintListRow(work, index, window, work->speciesNames);
    if (work->param->syswk->search.species == FrameList_GetValue(work->list, index)) {
        PutListMarker(work, BOX_SEARCH_ACTOR_LIST_MARKER_FIRST, y + 12);
    }
}

static void SpeciesList_Move(void *data, u32 index, BOOL moved) {
    BoxSearchWork *work = data;

    PrintSpeciesInfo(work, FrameList_GetValue(work->list, index));
}

static void SpeciesList_Scroll(void *data, s16 delta) {
    BoxSearchWork *work = data;

    if (GetCaughtGroupCount(work, work->group - 1, work->subGroup) > 7) {
        ScrollListMarkers(work, -delta);
        ShowListArrows(work, TRUE);
    }
}

static void NatureList_PrintRow(void *data, u32 index, PrintWindow *window, s16 y, BOOL firstBG) {
    BoxSearchWork *work = data;
    int width, windowWidth;
    PrintQueue *queue = FrameList_GetPrintQueue(work->list);
    u32 nature = FrameList_GetValue(work->list, index);
    StringBuf *str;

    if (nature == 0) {
        str = work->strings[BOX_SEARCH_STRING_ANY];
    } else {
        str = GFL_MessageDataLoadStringBufferNew(work->natureNames, nature - 1);
    }
    width = GFL_FontGetBlockWidth(str, work->font, 0);
    windowWidth = BmpWindow_GetSizeX(window->window) * 8;
    PrintWindow_Print(window, queue, (windowWidth - width) / 2, 4, str, work->font, PRINT_COLOR(15, 14, 0));
    if (nature != 0) {
        GFL_StringBufFree(str);
    }
    if (work->param->syswk->search.nature == nature) {
        PutListMarker(work, BOX_SEARCH_ACTOR_LIST_MARKER_FIRST, y + 12);
    }
}

static void NatureList_Move(void *data, u32 index, BOOL moved) {
    BoxSearchWork *work = data;
    StringBuf *str;

    GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[BOX_SEARCH_WINDOW_INFO]), 0);
    if (index != 0) {
        str = GFL_MessageDataLoadStringBufferNew(work->messageData, index + 118);
        PrintWindow_Print(&work->printWindows[BOX_SEARCH_WINDOW_INFO], work->printQueue, 1, 0, str, work->font,
                          sWindowData[BOX_SEARCH_WINDOW_INFO]->color);
        GFL_StringBufFree(str);
        BoxSearch_PushWindowScreen(work->windows[BOX_SEARCH_WINDOW_INFO]);
    } else {
        BmpWindow_Transfer(work->windows[BOX_SEARCH_WINDOW_INFO]);
    }
}

static void NatureList_Scroll(void *data, s16 delta) {
    BoxSearchWork *work = data;

    ScrollListMarkers(work, -delta);
    ShowListArrows(work, TRUE);
}

static void AbilityList_PrintRow(void *data, u32 index, PrintWindow *window, s16 y, BOOL firstBG) {
    BoxSearchWork *work = data;

    PrintListRow(work, index, window, work->abilityNames);
    if (work->param->syswk->search.ability == FrameList_GetValue(work->list, index)) {
        PutListMarker(work, BOX_SEARCH_ACTOR_LIST_MARKER_FIRST, y + 12);
    }
}

static void AbilityList_Move(void *data, u32 index, BOOL moved) {
    BoxSearchWork *work = data;

    PrintAbilityInfo(work, FrameList_GetValue(work->list, index));
}

static void AbilityList_Scroll(void *data, s16 delta) {
    BoxSearchWork *work = data;

    if (GetAbilityGroupSize(work->group - 1, work->subGroup) > 7) {
        ScrollListMarkers(work, -delta);
        ShowListArrows(work, TRUE);
    }
}

static void SexList_PrintRow(void *data, u32 index, PrintWindow *window, s16 y, BOOL firstBG) {
    BoxSearchWork *work = data;

    PrintListRow(work, index, window, work->messageData);
}

static void ItemList_PrintRow(void *data, u32 index, PrintWindow *window, s16 y, BOOL firstBG) {
    BoxSearchWork *work = data;

    PrintListRow(work, index, window, work->messageData);
}

static void MarkingList_PrintRow(void *data, u32 index, PrintWindow *window, s16 y, BOOL firstBG) {
    BoxSearchWork *work = data;
    PrintQueue *queue = FrameList_GetPrintQueue(work->list);

    PrintQueue_PrintColor(queue, BmpWindow_GetBitmap(window->window), 0, 4, work->strings[BOX_SEARCH_STRING_ANY],
                          work->font, 0);
    window->flushPending = TRUE;
}

// Prints a message centered in a list's row
static void PrintCenteredMessage(BoxSearchWork *work, PrintWindow *window, PrintQueue *queue, MessageData *messageData,
                                 u32 messageId, u16 color, int y) {
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(messageData, messageId);
    int width = GFL_FontGetBlockWidth(str, work->font, 0);
    int windowWidth = BmpWindow_GetSizeX(window->window) * 8;

    PrintWindow_Print(window, queue, (windowWidth - width) / 2, y, str, work->font, color);
    GFL_StringBufFree(str);
}

static void PrintListMessage(BoxSearchWork *work, PrintWindow *window, PrintQueue *queue, MessageData *messageData,
                             u32 messageId) {
    PrintCenteredMessage(work, window, queue, messageData, messageId, PRINT_COLOR(15, 14, 0), 4);
}

static void PrintListRow(BoxSearchWork *work, u32 index, PrintWindow *window, MessageData *messageData) {
    PrintQueue *queue = FrameList_GetPrintQueue(work->list);

    PrintListMessage(work, window, queue, messageData, FrameList_GetValue(work->list, index));
}

// Prints an item grayed out
static void PrintListRowGray(BoxSearchWork *work, u32 index, PrintWindow *window, MessageData *messageData) {
    PrintQueue *queue = FrameList_GetPrintQueue(work->list);

    PrintCenteredMessage(work, window, queue, messageData, FrameList_GetValue(work->list, index),
                         PRINT_COLOR(13, 12, 0), 4);
}

// How many species a group has
static int GetSpeciesGroupSize(int letter, int group) {
    return sSpeciesGroupEnds[sLetterFirstGroups[letter] + group] -
           sSpeciesGroupStarts[sLetterFirstGroups[letter] + group];
}

// Counts the species caught of each group
static void CountCaughtSpecies(BoxSearchWork *work) {
    u32 letter, i;
    u32 len;
    u16 *species;
    u32 group;

    MI_CpuFill8(work->caughtCounts, 0, sizeof(work->caughtCounts));
    species = LoadSpeciesOrder(work->heapId, &len);
    for (letter = 0; letter < 26; letter++) {
        for (group = 0; group < sSpeciesGroupCounts[letter]; group++) {
            u32 count = GetSpeciesGroupSize(letter, group);
            u16 start = sSpeciesGroupStarts[sLetterFirstGroups[letter] + group];
            u32 *caught = &work->caughtCounts[group + sLetterFirstGroups[letter]];

            *caught = 0;
            for (i = 0; i < count; i++) {
                if (PokemonDex_IsCaught(work->pokedex, species[start + i])) {
                    (*caught)++;
                }
            }
        }
    }
    GFL_HeapFree(species);
}

static int GetCaughtGroupCount(BoxSearchWork *work, int letter, int group) {
    return work->caughtCounts[sLetterFirstGroups[letter] + group];
}

// How many abilities a group has
static int GetAbilityGroupSize(int letter, int group) {
    return sAbilityGroups[sLetterFirstGroups[letter] + group][1] -
           sAbilityGroups[sLetterFirstGroups[letter] + group][0];
}

// Prints an ability's name and explanation
static void PrintAbilityInfo(BoxSearchWork *work, u32 ability) {
    StringBuf *fmt;
    StringBuf *str;

    GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[BOX_SEARCH_WINDOW_INFO]), 0);
    fmt = GFL_MessageDataLoadStringBufferNew(work->messageData, Box_Text_PleaseChooseAbilityAbility);
    loadAbilityNameToStringBuffer(work->wordSet, 0, ability);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->stringBuffer, fmt);
    PrintWindow_Print(&work->printWindows[BOX_SEARCH_WINDOW_INFO], work->printQueue, 1, 0, work->stringBuffer,
                      work->font, sWindowData[BOX_SEARCH_WINDOW_INFO]->color);
    GFL_StringBufFree(fmt);
    str = GFL_MessageDataLoadStringBufferNew(work->abilityInfo, ability);
    PrintWindow_Print(&work->printWindows[BOX_SEARCH_WINDOW_INFO], work->printQueue, 1, 48, str, work->font,
                      sWindowData[BOX_SEARCH_WINDOW_INFO]->color);
    GFL_StringBufFree(str);
    BoxSearch_PushWindowScreen(work->windows[BOX_SEARCH_WINDOW_INFO]);
}

// Prints a species' name and types
static void PrintSpeciesInfo(BoxSearchWork *work, u32 species) {
    PersonalData *personal = PML_PersonalLoad(species, 0, work->heapId);
    u32 type1 = PML_PersonalGetParam(personal, PERSONAL_TYPE_1);
    u32 type2 = PML_PersonalGetParam(personal, PERSONAL_TYPE_2);
    StringBuf *fmt;

    PML_PersonalFree(personal);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[BOX_SEARCH_WINDOW_INFO]), 0);
    if (type1 != type2) {
        fmt = GFL_MessageDataLoadStringBufferNew(work->messageData, Box_Text_PleaseChoosePokemonName);
        loadTypeTextToStringBuffer(work->wordSet, 2, type2);
    } else {
        fmt = GFL_MessageDataLoadStringBufferNew(work->messageData, Box_Text_PleaseChoosePokemonName_2);
    }
    WordSet_LoadSpeciesName(work->wordSet, 0, (u16)species);
    loadTypeTextToStringBuffer(work->wordSet, 1, type1);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->stringBuffer, fmt);
    PrintWindow_Print(&work->printWindows[BOX_SEARCH_WINDOW_INFO], work->printQueue, 1, 0, work->stringBuffer,
                      work->font, sWindowData[BOX_SEARCH_WINDOW_INFO]->color);
    GFL_StringBufFree(fmt);
    BoxSearch_PushWindowScreen(work->windows[BOX_SEARCH_WINDOW_INFO]);
}

// Creates a list, with the cursor on pos
static void CreateList(BoxSearchWork *work, u32 mode, int pos) {
    FrameListSetup setup = sFrameListSetup;
    u32 len;
    ArcTool *arc;
    int i;
    u16 start;
    int first;
    u16 *species;
    int j;

    setup.work = work;
    arc = GFL_ArcSystemCreateFileHandle(ARCID_BOX2, work->heapId);
    work->listRows = 7;
    switch (mode) {
    case LIST_SPECIES_LETTER:
        setup.count = 27;
        setup.callbacks = &sSpeciesLetterListCallbacks;
        break;
    case LIST_SPECIES:
        setup.count = GetCaughtGroupCount(work, work->group - 1, work->subGroup);
        setup.callbacks = &sSpeciesListCallbacks;
        if (setup.count < work->listRows) {
            work->listRows = setup.count;
        }
        break;
    case LIST_NATURE:
        setup.callbacks = &sNatureListCallbacks;
        setup.count = 26;
        break;
    case LIST_ABILITY_LETTER:
        setup.callbacks = &sAbilityLetterListCallbacks;
        setup.count = 27;
        break;
    case LIST_ABILITY:
        setup.callbacks = &sAbilityListCallbacks;
        setup.count = GetAbilityGroupSize(work->group - 1, work->subGroup);
        if (setup.count < work->listRows) {
            work->listRows = setup.count;
        }
        break;
    case LIST_SEX:
        setup.callbacks = &sSexListCallbacks;
        setup.count = 4;
        work->listRows = 4;
        break;
    case LIST_ITEM:
        setup.callbacks = &sItemListCallbacks;
        setup.count = 3;
        work->listRows = 3;
        break;
    case LIST_MARKING:
        setup.callbacks = &sMarkingListCallbacks;
        setup.count = 6;
        work->listRows = 6;
        break;
    case LIST_LETTER:
    case LIST_LETTER_2:
        break;
    }
    if (setup.count <= 7) {
        setup.touch = sShortListTouch;
    }
    if (pos >= work->listRows) {
        setup.scroll = pos - (work->listRows - 1);
        setup.cursorPos = pos - setup.scroll;
    } else {
        setup.scroll = 0;
        setup.cursorPos = pos;
    }
    work->list = FrameList_Create(&setup, work->heapId);
    work->listCount = setup.count;
    FrameList_LoadScreen(work->list, arc, 88, FALSE, 0);
    FrameList_LoadScreen(work->list, arc, 87, FALSE, 1);
    FrameList_LoadCursorPalette(work->list, arc, 84, 1, 5);
    GFL_ArcToolFree(arc);
    switch (mode) {
    case LIST_SPECIES_LETTER:
        FrameList_AddItem(work->list, 0, 199);
        for (j = 1; j < setup.count; j++) {
            FrameList_AddItem(work->list, 1, sLetterMsgs[j]);
        }
        break;
    case LIST_LETTER:
        for (i = 0; i < setup.count; i++) {
            FrameList_AddItem(work->list, 1, i + sLetterMsgs[work->group]);
        }
        break;
    case LIST_SPECIES:
        start = sSpeciesGroupStarts[sLetterFirstGroups[work->group - 1] + work->subGroup];
        species = LoadSpeciesOrder(work->heapId, &len);
        for (i = 0; i < GetSpeciesGroupSize(work->group - 1, work->subGroup); i++) {
            if (PokemonDex_IsCaught(work->pokedex, species[start + i])) {
                FrameList_AddItem(work->list, 0, species[start + i]);
            }
        }
        GFL_HeapFree(species);
        break;
    case LIST_NATURE:
        for (i = 0; i < setup.count; i++) {
            FrameList_AddItem(work->list, 0, i);
        }
        break;
    case LIST_ABILITY_LETTER:
        FrameList_AddItem(work->list, 0, 199);
        for (j = 1; j < setup.count; j++) {
            FrameList_AddItem(work->list, 1, sLetterMsgs[j]);
        }
        break;
    case LIST_LETTER_2:
        for (i = 0; i < setup.count; i++) {
            FrameList_AddItem(work->list, 1, i + sLetterMsgs[work->group]);
        }
        break;
    case LIST_ABILITY:
        first = sAbilityGroups[sLetterFirstGroups[work->group - 1] + work->subGroup][0] - 1;
        for (i = 0; i < setup.count; i++) {
            FrameList_AddItem(work->list, 0, sAbilityOrder[first + i]);
        }
        break;
    case LIST_SEX:
        for (i = 0; i < setup.count; i++) {
            FrameList_AddItem(work->list, 0, sSexCriterionMsgs[i]);
        }
        break;
    case LIST_ITEM:
        for (i = 0; i < setup.count; i++) {
            FrameList_AddItem(work->list, 0, sItemCriterionMsgs[i]);
        }
        break;
    case LIST_MARKING:
        for (i = 0; i < setup.count; i++) {
            FrameList_AddItem(work->list, 0, 0);
        }
        break;
    }
}

static void ClearListScreens(BoxSearchWork *work) {
    GFL_BGSystemClearScript(0);
    GFL_BGSystemQueueScriptLoad(0);
    HideListMarkers(work);
}

// Hides the list's cursor, markings and arrows
static void HideListMarkers(BoxSearchWork *work) {
    u32 i;

    GFL_BGSystemClearScript(2);
    GFL_BGSystemQueueScriptLoad(2);
    for (i = BOX_SEARCH_ACTOR_LIST_MARKER_FIRST; i <= BOX_SEARCH_ACTOR_SCROLL_BAR; i++) {
        CellActor_SetVisible(work->actors[i], FALSE);
    }
    SetActorsVisible(work, BOX_SEARCH_ACTOR_CRITERION_MARK_FIRST, FALSE);
    SetActorsVisible(work, BOX_SEARCH_ACTOR_LIST_MARK_FIRST, FALSE);
    CellActor_SetVisible(work->actors[BOX_SEARCH_ACTOR_ARROW_UP], FALSE);
    CellActor_SetVisible(work->actors[BOX_SEARCH_ACTOR_ARROW_DOWN], FALSE);
}

static void PutListMarker(BoxSearchWork *work, u32 actor, s16 y) {
    CellActorPosition pos;

    pos.x = 127;
    pos.y = y;
    CellActor_SetPosition(work->actors[actor], &pos);
    CellActor_SetVisible(work->actors[actor], TRUE);
}

static void PutListMarkerAtRow(BoxSearchWork *work, u32 actor, int row) {
    PutListMarker(work, actor, row * 24 + 12);
}

// Scrolls the list's cursor and markings, hiding them off the list
static void ScrollListMarkers(BoxSearchWork *work, s8 delta) {
    CellActorPosition pos;
    u32 i;

    for (i = BOX_SEARCH_ACTOR_LIST_MARKER_FIRST; i <= BOX_SEARCH_ACTOR_LIST_MARKER_LAST; i++) {
        if (CellActor_IsVisible(work->actors[i])) {
            CellActor_GetPosition(work->actors[i], &pos);
            pos.y += delta;
            CellActor_SetPosition(work->actors[i], &pos);
            if (pos.y <= -12 || pos.y >= 204) {
                CellActor_SetVisible(work->actors[i], FALSE);
            }
        }
    }
}

// Puts the cursor on the row of value, if it shows
static void PutCursorAtValue(BoxSearchWork *work, u32 actor, int count, int value) {
    int scroll = FrameList_GetScroll(work->list);
    int i;

    for (i = 0; i < count; i++) {
        if (value == scroll + i) {
            PutListMarkerAtRow(work, actor, i);
            return;
        }
    }
    CellActor_SetVisible(work->actors[actor], FALSE);
}

// Loads the species in the order of their names
static u16 *LoadSpeciesOrder(u32 heapId, u32 *count) {
    u32 size;
    u16 *species = GFL_ArcSystemReadHeapNewLZGetLen(ARCID_POKEDEX_DATA, 5, FALSE, heapId, &size);

    *count = size / 2;
    return species;
}

static void LoadBg3Screen(BoxSearchWork *work, u32 screen) {
    NNSG2dScreenData *script;
    void *buf = GFL_G2DIOReadNSCR(ARCID_BOX2, sBg3Screens[screen], FALSE, &script, work->heapId);

    GFL_BGSystemLoadScriptAreaAll(3, script->rawData, 0, 0, 32, 24);
    GFL_HeapFree(buf);
    GFL_BGSystemQueueScriptLoad(3);
}

// Prints the criteria of the main menu, or clears them
static void PrintCriteria(BoxSearchWork *work, BOOL show) {
    Box2SearchParam *search = &work->param->syswk->search;
    int i;

    if (show == FALSE) {
        for (i = BOX_SEARCH_WINDOW_SPECIES; i <= BOX_SEARCH_WINDOW_ITEM; i++) {
            BmpWindow_ClearScreen(work->windows[i]);
        }
    } else {
        for (i = BOX_SEARCH_WINDOW_SPECIES; i <= BOX_SEARCH_WINDOW_ITEM; i++) {
            GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[i]), 0);
        }
        if (search->species == 0) {
            PrintListMessage(work, &work->printWindows[BOX_SEARCH_WINDOW_SPECIES], work->printQueue, work->messageData,
                             Box_Text_Empty_44);
        } else {
            PrintListMessage(work, &work->printWindows[BOX_SEARCH_WINDOW_SPECIES], work->printQueue, work->speciesNames,
                             search->species);
        }
        if (search->nature == 0) {
            PrintListMessage(work, &work->printWindows[BOX_SEARCH_WINDOW_NATURE], work->printQueue, work->messageData,
                             Box_Text_Empty_44);
        } else {
            PrintListMessage(work, &work->printWindows[BOX_SEARCH_WINDOW_NATURE], work->printQueue, work->natureNames,
                             search->nature - 1);
        }
        if (search->ability == 0) {
            PrintListMessage(work, &work->printWindows[BOX_SEARCH_WINDOW_ABILITY], work->printQueue, work->messageData,
                             Box_Text_Empty_44);
        } else {
            PrintListMessage(work, &work->printWindows[BOX_SEARCH_WINDOW_ABILITY], work->printQueue, work->abilityNames,
                             search->ability);
        }
        PrintListMessage(work, &work->printWindows[BOX_SEARCH_WINDOW_GENDER], work->printQueue, work->messageData,
                         sSexCriterionMsgs[search->sex]);
        PrintListMessage(work, &work->printWindows[BOX_SEARCH_WINDOW_ITEM], work->printQueue, work->messageData,
                         sItemCriterionMsgs[search->item]);
        for (i = BOX_SEARCH_WINDOW_SPECIES; i <= BOX_SEARCH_WINDOW_ITEM; i++) {
            BmpWindow_FlushMap(work->windows[i]);
        }
    }
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(work->windows[BOX_SEARCH_WINDOW_SPECIES]));
}

static void SetCriterion(BoxSearchWork *work, u32 criterion, u32 value) {
    Box2SearchParam *search = &work->param->syswk->search;

    switch (criterion) {
    case CRITERION_SPECIES:
        search->species = value;
        break;
    case CRITERION_ITEM:
        search->item = value;
        break;
    case CRITERION_NATURE:
        search->nature = value;
        break;
    case CRITERION_ABILITY:
        search->ability = value;
        break;
    case CRITERION_SEX:
        search->sex = value;
        break;
    case CRITERION_MARKS:
        search->marks = value;
        break;
    case CRITERION_ACTIVE:
        search->active = value;
        break;
    }
}

static void SetMark(BoxSearchWork *work, u32 mark, u32 on) {
    Box2SearchParam *search = &work->param->syswk->search;

    search->marks = (u8)(search->marks & (0xff ^ (1 << mark))) | (on << mark);
}

static u32 GetMark(BoxSearchWork *work, u32 mark) {
    return (work->param->syswk->search.marks >> mark) & 1;
}

static void SetActorAnim(BoxSearchWork *work, u32 actor, u32 anim) {
    CellActor_SetAnimTime(work->actors[actor], 0);
    CellActor_SetSequence(work->actors[actor], anim);
    CellActor_SetAutoAnim(work->actors[actor], TRUE);
}

// Shows each marking on or off
static void ShowMarks(BoxSearchWork *work, u32 actor) {
    int i;

    for (i = 0; i < BOX_MARK_COUNT; i++) {
        u32 on = GetMark(work, i);

        CellActor_SetSequence(work->actors[actor + i], on + i * 2);
    }
}

static void PutMarkActors(BoxSearchWork *work, u32 layout) {
    CellActorPosition pos;
    u32 i;

    if (layout == BOX_SEARCH_MARK_LAYOUT_MAIN_MENU) {
        pos.x = 136;
        pos.y = 128;
    } else {
        pos.x = 12;
        pos.y = 92;
    }
    for (i = BOX_SEARCH_ACTOR_CRITERION_MARK_FIRST; i <= BOX_SEARCH_ACTOR_CRITERION_MARK_LAST; i++) {
        CellActor_SetSurfacePosition(work->actors[i], &pos, CELL_ACTOR_SURFACE_MAIN);
        pos.x += 16;
    }
}

static void SetActorsVisible(BoxSearchWork *work, u32 actor, BOOL visible) {
    int i;

    for (i = 0; i < BOX_MARK_COUNT; i++) {
        CellActor_SetVisible(work->actors[actor + i], visible);
    }
}

// Shows the scroll bar
static void ShowScrollBar(BoxSearchWork *work) {
    CellActorPosition pos = sScrollBarPosition;

    CellActor_SetSurfacePosition(work->actors[BOX_SEARCH_ACTOR_SCROLL_BAR], &pos, CELL_ACTOR_SURFACE_MAIN);
    CellActor_SetVisible(work->actors[BOX_SEARCH_ACTOR_SCROLL_BAR], TRUE);
}

// Moves the scroll bar
static void MoveScrollBar(BoxSearchWork *work) {
    CellActorPosition pos;

    CellActor_GetPosition(work->actors[BOX_SEARCH_ACTOR_SCROLL_BAR], &pos);
    pos.y = FrameList_ClampBarPosition(work->list, pos.y);
    if (pos.y < 12) {
        pos.y = 12;
    } else if (pos.y > 156) {
        pos.y = 156;
    }
    CellActor_SetPosition(work->actors[BOX_SEARCH_ACTOR_SCROLL_BAR], &pos);
}

// Shows the list's arrows, grayed out at its ends
static void ShowListArrows(BoxSearchWork *work, BOOL keep) {
    int pos = FrameList_GetCursor(work->list);

    if (keep == FALSE) {
        CellActor_SetVisible(work->actors[BOX_SEARCH_ACTOR_ARROW_UP], TRUE);
        CellActor_SetVisible(work->actors[BOX_SEARCH_ACTOR_ARROW_DOWN], TRUE);
    }
    if (CellActor_GetSequence(work->actors[BOX_SEARCH_ACTOR_ARROW_UP]) != BOX_SEARCH_ARROW_UP_PRESSED ||
        keep == FALSE) {
        if (FrameList_GetScroll(work->list) == 0 && pos == 0) {
            SetActorAnim(work, BOX_SEARCH_ACTOR_ARROW_UP, BOX_SEARCH_ARROW_UP_DISABLED);
        } else {
            SetActorAnim(work, BOX_SEARCH_ACTOR_ARROW_UP, BOX_SEARCH_ARROW_UP_IDLE);
        }
    }
    if (CellActor_GetSequence(work->actors[BOX_SEARCH_ACTOR_ARROW_DOWN]) != BOX_SEARCH_ARROW_DOWN_PRESSED ||
        keep == FALSE) {
        if (FrameList_CanScrollDown(work->list) == FALSE && pos == work->listRows - 1) {
            SetActorAnim(work, BOX_SEARCH_ACTOR_ARROW_DOWN, BOX_SEARCH_ARROW_DOWN_DISABLED);
        } else {
            SetActorAnim(work, BOX_SEARCH_ACTOR_ARROW_DOWN, BOX_SEARCH_ARROW_DOWN_IDLE);
        }
    }
}

static void ClearAllCriteria(BoxSearchWork *work) {
    SetCriterion(work, CRITERION_SPECIES, 0);
    SetCriterion(work, CRITERION_ITEM, BOX_SEARCH_ITEM_ANY);
    SetCriterion(work, CRITERION_NATURE, 0);
    SetCriterion(work, CRITERION_ABILITY, 0);
    SetCriterion(work, CRITERION_SEX, BOX_SEARCH_GENDER_ANY);
    SetCriterion(work, CRITERION_MARKS, 0);
}

// Whether the return button or B was pressed
static BOOL IsReturnPressed(BoxSearchWork *work) {
    if (TouchBar_GetTouched(work->touchBar) == TOUCHBAR_ICON_RETURN) {
        return TRUE;
    }
    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        return TRUE;
    }
    return FALSE;
}

// The row of the list touched, or TOUCH_RECT_NONE
static int GetTouchedRow(BoxSearchWork *work) {
    int pos = GFL_HIDGetTouchPressedRect(sListRowRects);

    if (pos >= 0 && pos < work->listRows && GCTX_HIDIsUsingTouch() == FALSE) {
        GCTX_HIDSetUsingTouch(TRUE);
    }
    return pos;
}
