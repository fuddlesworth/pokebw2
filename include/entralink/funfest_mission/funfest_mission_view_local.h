#ifndef POKEBW2_ENTRALINK_FUNFEST_MISSION_FUNFEST_MISSION_VIEW_LOCAL_H
#define POKEBW2_ENTRALINK_FUNFEST_MISSION_FUNFEST_MISSION_VIEW_LOCAL_H

#include "types.h"
#include "entralink/funfest_mission/funfest_mission_data.h"
#include "entralink/funfest_mission/funfest_mission_view.h"
#include "field/beacon/beacon_view_common.h"
#include "field/effect/effect_vblank_request.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nnsys/g2d.h"
#include "struct_decls.h"
#include "system/net/net_funfest_mission_beacon.h"
#include "system/save_data/save_data_high_link.h"
#include "system/system_funfest_mission.h"
#include "system/ui/ui_app_key_cursor.h"
#include "system/ui/ui_bmp_oam.h"
#include "system/ui/ui_palette_anim.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"

// What the two files of the Funfest mission's view share (fmission_view.c and fmission_view_setup.c). The header's
// name is a guess

// The log shows three entries at a time
#define FUNFEST_MISSION_VIEW_PANEL_COUNT 3
// The lines of a panel: the player's name, what the player did and the score
#define FUNFEST_MISSION_VIEW_PANEL_LINE_COUNT 3
#define FUNFEST_MISSION_VIEW_PANEL_NONE 0xff
// The looks a player's icon can have: eight for each gender
#define FUNFEST_MISSION_VIEW_LOOK_COUNT 16

#define FUNFEST_MISSION_VIEW_PANEL_X 8
#define FUNFEST_MISSION_VIEW_PANEL_Y 48
#define FUNFEST_MISSION_VIEW_PANEL_HEIGHT 40

// The buttons, which are actors. FUNFEST_MISSION_VIEW_BUTTON_ALL stands for all of them in
// FunfestMissionView_SetButtonState
enum {
    FUNFEST_MISSION_VIEW_BUTTON_PASS_POWER,
    FUNFEST_MISSION_VIEW_BUTTON_GREETING,
    FUNFEST_MISSION_VIEW_BUTTON_QUIT,
    FUNFEST_MISSION_VIEW_BUTTON_INFO,
    FUNFEST_MISSION_VIEW_BUTTON_UP,
    FUNFEST_MISSION_VIEW_BUTTON_DOWN,
    FUNFEST_MISSION_VIEW_BUTTON_COUNT,
    FUNFEST_MISSION_VIEW_BUTTON_ALL,
};

// A button's animations come in threes, from sequence 3 on
enum {
    FUNFEST_MISSION_VIEW_BUTTON_STATE_NORMAL,
    FUNFEST_MISSION_VIEW_BUTTON_STATE_PRESSED,
    FUNFEST_MISSION_VIEW_BUTTON_STATE_DISABLED,
    FUNFEST_MISSION_VIEW_BUTTON_STATE_COUNT,
};

// The screens a button leaves the view for, which the field asks for with FunfestMissionView_CheckEvent
enum {
    FUNFEST_MISSION_VIEW_EVENT_NONE,
    FUNFEST_MISSION_VIEW_EVENT_MENU,
    FUNFEST_MISSION_VIEW_EVENT_MENU_END_COMM,
    FUNFEST_MISSION_VIEW_EVENT_MENU_3,
    FUNFEST_MISSION_VIEW_EVENT_INFO,
    FUNFEST_MISSION_VIEW_EVENT_QUIT,
    FUNFEST_MISSION_VIEW_EVENT_USE_PASS_POWER,
    FUNFEST_MISSION_VIEW_EVENT_PASS_POWER,
    FUNFEST_MISSION_VIEW_EVENT_PASS_POWER_LIST,
    FUNFEST_MISSION_VIEW_EVENT_PASS_POWER_LIST_9,
    FUNFEST_MISSION_VIEW_EVENT_GREETING,
};

// The windows
enum {
    FUNFEST_MISSION_VIEW_WINDOW_MESSAGE,
    FUNFEST_MISSION_VIEW_WINDOW_MISSION,
    FUNFEST_MISSION_VIEW_WINDOW_GOAL,
    FUNFEST_MISSION_VIEW_WINDOW_MEMBERS,
    FUNFEST_MISSION_VIEW_WIN_COUNT,
};

// The palettes, characters and cells with animations of an archive, as the cell actor system's resources
enum {
    FUNFEST_MISSION_VIEW_RESOURCE_PALETTE,
    FUNFEST_MISSION_VIEW_RESOURCE_CHARS,
    FUNFEST_MISSION_VIEW_RESOURCE_CELL_ANIMS,
    FUNFEST_MISSION_VIEW_RESOURCE_TYPE_COUNT,
};

typedef struct {
    u32 count;
    u32 *ids;
} FunfestMissionViewResourceList;

typedef struct {
    FunfestMissionViewResourceList lists[FUNFEST_MISSION_VIEW_RESOURCE_TYPE_COUNT];
} FunfestMissionViewResource;

// The view's own resources, and those of the players' icons
enum {
    FUNFEST_MISSION_VIEW_RESOURCE_MAIN,
    FUNFEST_MISSION_VIEW_RESOURCE_ICON,
    FUNFEST_MISSION_VIEW_RESOURCE_COUNT,
};

// A window of the view. The view's windows are 0x20 bytes apart, four more than beacon_view_common.h's BeaconViewWindow
typedef struct {
    BeaconViewWindow win;
    u32 unk1C;
} FunfestMissionViewWindow;

// The frame selected from the log kind and the mission target; constructor animations are separate.
enum {
    FUNFEST_MISSION_VIEW_FRAME_DEFAULT = 0,
    FUNFEST_MISSION_VIEW_FRAME_START_JOIN_OR_TARGET = 1,
    FUNFEST_MISSION_VIEW_FRAME_PLAYER_TEXT = 2,
};

// The three fixed text slots of each log panel.
enum {
    FUNFEST_MISSION_VIEW_PANEL_LINE_NAME = 0,
    FUNFEST_MISSION_VIEW_PANEL_LINE_MESSAGE = 1,
    FUNFEST_MISSION_VIEW_PANEL_LINE_SCORE = 2,
};

// A line of the log on screen
typedef struct {
    u8 index;
    // Which entry of the log it shows, or FUNFEST_MISSION_VIEW_PANEL_NONE
    u8 logIndex;
    // Set when the lines' bitmaps are to be copied to VRAM at the next VBlank
    u8 dirty : 1;
    // Its place on screen, from the top
    u8 slot : 2;
    u8 look : 5;
    u8 gender : 1;
    u8 own : 1;
    // A FMISSION_VIEW_FRAME_*; start/join notices and matching targets share frame 1
    u8 frameKind : 2;
    // The mark that pops up next to a player's words, or 0
    u8 mark : 4;
    u16 unk4;
    // The entry's value, which for a player's words picks the mark
    u16 value;
    s16 x;
    s16 y;
    CellActor *frame;
    CellActor *markActor;
    CellActor *icon;
    BeaconViewOam lines[FUNFEST_MISSION_VIEW_PANEL_LINE_COUNT];
    StringBuf *strs[FUNFEST_MISSION_VIEW_PANEL_LINE_COUNT];
    // The task that takes the mark away again
    TCBEx *markTask;
    PrintQueue *queue;
} FunfestMissionViewPanel;

// The characters of a look's icon
typedef struct {
    NNSG2dCharacterData *data;
    void *file;
} FunfestMissionViewIconChars;

struct FunfestMissionView {
    GameSystem *gsys;
    GameData *gameData;
    Field *field;
    FieldSubscreen *subscreen;
    FieldDisplayControl *displayControl;
    TrainerCardSave *trainerCard;
    BagSave *bag;
    GameCommSystem *commSystem;
    WifiList *wifiList;
    LinkFestival *festival;
    FunfestMissionConfig *config;
    PassPowerData *passPowerData;
    FestivalText *funfestText;
    // The Pass Power of the player's first slot
    u32 passPower;
    u32 trainerId;
    u8 gender;
    u8 unionView;
    u8 version;
    BeaconStatus *beaconStatus;
    // The festival's queue of new entries, the log the view shows, and the Pass Powers the players gave
    FunfestMissionLog *newLog;
    FunfestMissionLog *log;
    FunfestMissionPassPowers *passPowers;
    // Buffers for an entry: one for drawing and one for the entry being added
    FunfestMissionLogEntry *entry;
    FunfestMissionLogEntry *unk54;
    FunfestMissionLogEntry *newEntry;
    u32 unk5C;
    // Where the new entry is in the log: its offset from the newest, and its index
    u8 newOffset;
    u8 newIndex;
    u8 unk62;
    u8 previousCount;
    u32 unk64;
    BOOL active;
    u32 unk6C;
    int seq;
    int subSequence;
    // The FMISSION_VIEW_EVENT_ that is asked for, whether its event runs, and whether it has run
    u16 eventRequest;
    u8 eventRunning;
    u8 eventDone;
    // The frames until the next entry may be added
    int wait;
    u8 unk80;
    // Set to draw text at once instead of through the print queue
    u8 printNow;
    u8 unk82[2];
    // The log's entries, the offset of the one at the top of the list, and how many are on screen
    u8 logCount;
    u8 logTop;
    u8 logVisible;
    u8 unk87;
    // The Pass Power that the player chose to use, or PASS_POWER_NONE
    u8 usePassPower;
    // Passed to PassPower_Activate as its paid flag; this view only assigns zero
    u8 paidPassPower;
    // The players in the mission
    u8 memberCount;
    u8 unk8B[0x2d];
    // The list scrolls while an arrow is held
    u8 scrolling;
    u8 scrollEnd;
    u8 scrollNextSequence;
    int scrollDirection;
    int scrollFrames;
    u32 unkC4[2];
    HeapID fieldHeapId;
    HeapID tmpHeapId;
    HeapID heapId;
    ArcTool *archive;
    TCBExManager *tcbManager;
    TCB *vblankTask;
    // The tasks that still run
    int pending;
    int memberPending;
    PaletteFade *fade;
    Font *font;
    PrintQueue *printQueue;
    u32 unkF4;
    KeyCursor *keyCursor;
    BeaconViewMenu *menu;
    WordSet *wordSet;
    MessageData *messageData;
    StringBuf *tmpString;
    StringBuf *message;
    StringBuf *messageCopy;
    BmpOamSystem *bmpOam;
    CellActorUnit *cellUnit;
    CellActorRenderer *renderer;
    u32 unk120;
    FunfestMissionViewResource res[FUNFEST_MISSION_VIEW_RESOURCE_COUNT];
    u8 unk154[0x18];
    FunfestMissionViewWindow wins[FUNFEST_MISSION_VIEW_WIN_COUNT];
    FunfestMissionViewPanel panels[FUNFEST_MISSION_VIEW_PANEL_COUNT];
    CellActor *buttons[FUNFEST_MISSION_VIEW_BUTTON_COUNT];
    u32 passerbyCount;
    u8 unk340[0x60];
    // The icons' characters and palettes, which are copied into a panel's own
    FunfestMissionViewIconChars iconChars[FUNFEST_MISSION_VIEW_LOOK_COUNT];
    NNSG2dPaletteData *iconPaletteData;
    u16 *iconPalettes;
    void *iconPaletteFile;
    u8 unk42C[0xc];
};

// fmission_view.c
void FunfestMissionView_SetButtonState(FunfestMissionView *view, u32 button, u32 state);
BOOL FunfestMissionView_IsButtonAnimating(FunfestMissionView *view, int button);
// Copies the panels' bitmaps that changed to VRAM
void FunfestMissionView_TransferPanels(FunfestMissionView *view);

// fmission_view_setup.c
FunfestMissionView *FunfestMissionViewSetup_Create(GameSystem *gsys, FieldSubscreen *subscreen);
void FunfestMissionViewSetup_Free(FunfestMissionView *view);
void FunfestMissionViewSetup_RequestEvent(FunfestMissionView *view, u16 request);
void FunfestMissionViewSetup_ClearEventRequest(FunfestMissionView *view);
GameEvent *FunfestMissionViewSetup_CheckEvent(FunfestMissionView *view, BOOL enabled);

#endif // POKEBW2_ENTRALINK_FUNFEST_MISSION_FUNFEST_MISSION_VIEW_LOCAL_H
