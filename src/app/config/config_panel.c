#include "types.h"
#include "app/config/config_panel.h"
#include "app/ui/ui_scene.h"
#include "app/ui/ui_touch_bar.h"
#include "constants/arc.h"
#include "constants/script_text_banks.h"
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
#include "gfl/graphics/graphics_fade.h"
#include "gfl/graphics/graphics_gx_layers.h"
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
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nitro/math.h"
#include "nnsys/g2d.h"
#include "nnsys/gfd.h"
#include "system/game/game_config.h"
#include "system/game/game_data.h"
#include "system/game/game_system.h"
#include "system/save_data/save_data_save_control.h"
#include "system/save_data/save_data_trainer_data.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_print_system_common.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "text/script/global_common.h"
#include "text/system/config_panel.h"

// The options screen of the menu: five options in rows that scroll, each with two or three values to pick with the
// keys or the touch screen, an explanation of the row under the cursor, and the buttons that confirm the changes or
// quit. The ROM has no name for this file; "config_panel.c" is a guess

#define BG_COUNT 6
#define BG_BAR 0
#define BG_TEXT 1
#define BG_ROWS 2
#define BG_CONFIRM 3
#define BG_MESSAGE 4

// The windows: the values, the options' names, the title, the explanation and the question
#define LABEL_COUNT 16
// 12 to 15 are WINDOW_OPTION + 1 to 4
enum {
    WINDOW_OPTION = 11,
    WINDOW_TITLE = 16,
    WINDOW_MESSAGE,
    WINDOW_CONFIRM,
    WINDOW_COUNT,
};

// The actors: the values' frames from ACTOR_ITEM on
#define ACTOR_COUNT 14
#define ACTOR_ITEM 2

// The knob actor; slots0 and13 are not created here
enum {
    ACTOR_KNOB = 1,
};

// Value-frame animation roles, separate from palette slots
enum {
    FRAME_ANIM_SET = 0,
    FRAME_ANIM_UNSET = 1,
    FRAME_ANIM_UNSET_CURSOR = 2,
    FRAME_ANIM_SET_CURSOR = 3,
};

// Palette roles selected by the text and cursor branches; no color names are inferred
enum {
    PALETTE_TEXT_NORMAL = 0,
    PALETTE_VALUE_UNSET = 3,
    PALETTE_CURSOR = 7,
    PALETTE_VALUE_UNSET_CURSOR = 12,
};

// The options and all their values
enum {
    OPTION_TEXT_SPEED,
    OPTION_BATTLE_SCENE,
    OPTION_BATTLE_STYLE,
    OPTION_SOUND,
    OPTION_SAVE_BEFORE_IR,
    OPTION_COUNT,
};
#define ITEM_COUNT 11

// The cursor: an option, or one of the buttons
enum {
    CURSOR_CONFIRM = OPTION_COUNT,
    CURSOR_QUIT,
    CURSOR_MAX = CURSOR_QUIT,
};

// The top and bottom of the rows on the screen
#define ROWS_TOP 24
#define ROWS_BOTTOM 168

// What the player did this frame
enum {
    INPUT_NONE,
    INPUT_SLIDE,
    INPUT_2,
    INPUT_TOUCH,
    INPUT_UP,
    INPUT_DOWN,
    INPUT_RIGHT,
    INPUT_LEFT,
    INPUT_DECIDE,
    INPUT_CANCEL,
    INPUT_UP_HELD,
    INPUT_DOWN_HELD,
    INPUT_Y,
    INPUT_X,
    // The first key after the touch screen, which only brings the cursor back
    INPUT_KEY_MODE,
};

// The points the input keeps: where the touch began, how far it moved this frame, and where it is
enum {
    POINT_START,
    POINT_SLIDE,
    POINT_NOW,
};

// The buttons of the bar. The touch bar's close icon is BUTTON_CLOSE
enum {
    BUTTON_CONFIRM,
    BUTTON_QUIT,
    BUTTON_CLOSE,
    BUTTON_NONE,
};

// How the message window prints
enum {
    MESSAGE_MODE_NONE,
    MESSAGE_MODE_STREAM,
    MESSAGE_MODE_QUEUE,
};

// The items that change the text speed: the first three
enum {
    ITEM_TEXT_SPEED_0,
    ITEM_TEXT_SPEED_1,
    ITEM_TEXT_SPEED_2,
    // The remaining option values, in the same order as their labels
    ITEM_BATTLE_SCENE_ON = 3,
    ITEM_BATTLE_SCENE_OFF = 4,
    ITEM_BATTLE_STYLE_SHIFT = 5,
    ITEM_BATTLE_STYLE_SET = 6,
    ITEM_SOUND_STEREO = 7,
    ITEM_SOUND_MONO = 8,
    ITEM_SAVE_BEFORE_IR_SAVE = 9,
    ITEM_SAVE_BEFORE_IR_NO_SAVE = 10,
};

// The steps of the fades
enum {
    FADE_STEP_START,
    FADE_STEP_WAIT,
    FADE_STEP_DONE,
};

// The steps of the input, the last of which waits for a message that the others print
enum {
    INPUT_STEP_MAIN,
    INPUT_STEP_PRINT_HAVE_SAVED,
    INPUT_STEP_PRINT_WIRELESS_OFF,
    INPUT_STEP_PRINT_WIRELESS_OFF_2,
    INPUT_STEP_PRINT_EMPTY,
    INPUT_STEP_WAIT_MESSAGE,
};

// The steps of the question about the changes
enum {
    CONFIRM_STEP_ASK,
    CONFIRM_STEP_WAIT_ANSWER,
    CONFIRM_STEP_SAVE,
    CONFIRM_STEP_QUIT,
};

// The steps of the question's window: its message, its menu and the choice
enum {
    CONFIRM_WINDOW_WAIT_MESSAGE,
    CONFIRM_WINDOW_CREATE_MENU,
    CONFIRM_WINDOW_WAIT_CHOICE,
    CONFIRM_WINDOW_DONE,
};

// The answer to the question
enum {
    CONFIRM_NONE,
    CONFIRM_YES,
    CONFIRM_COUNT,
};

typedef struct {
    s32 x;
    s32 y;
} ConfigPanelPoint;

typedef struct {
    s32 left;
    s32 top;
    s32 right;
    s32 bottom;
} ConfigPanelRect;

typedef struct {
    u32 bg;
    BGSetup setup;
    u32 mode;
} ConfigPanelBgSetup;

// A text of the screen: its message and its window, in tiles. The width is set from the text
typedef struct {
    u32 messageId;
    u8 x;
    u8 y;
    u8 width;
    u8 height;
} ConfigPanelLabel;

// An option: its explanation and its values
typedef struct {
    u16 messageId;
    u16 count;
    u8 items[4];
} ConfigPanelOption;

// A value of an option: where its frame is in the rows, and the area that picks it
typedef struct {
    u32 option;
    u32 value;
    s32 x;
    s32 y;
    s16 hitX;
    s16 hitY;
    s16 hitWidth;
    s16 hitHeight;
} ConfigPanelItem;

// The options as the screen edits them. changed is the value last picked, ITEM_COUNT when none
typedef struct {
    u8 values[OPTION_COUNT];
    u8 changed;
    Config *config;
} ConfigPanelOptions;

typedef struct {
    BmpWindow *windows[WINDOW_COUNT];
    u16 pulseAngle;
    u16 pad4E;
    u16 pulseColor;
    void *titleCharBuf;
    NNSG2dCharacterData *titleChars;
    u16 cursorPalette[16];
} ConfigPanelBg;

typedef struct {
    CellActorUnit *unit;
    u32 palette;
    u32 chars;
    u32 cellAnims;
    u32 knobChars;
    u32 knobCellAnims;
    CellActor *actors[ACTOR_COUNT];
    u16 frame;
} ConfigPanelObj;

typedef struct {
    ConfigPanelBg bg;
    ConfigPanelObj obj;
    TCB *vblankTcb;
} ConfigPanelGraphic;

typedef struct ConfigPanelSequence ConfigPanelSequence;
typedef void (*ConfigPanelSequenceFunction)(ConfigPanelSequence *seq, u32 *state, void *data);

struct ConfigPanelSequence {
    ConfigPanelSequenceFunction func;
    BOOL ended;
    u32 state;
    void *data;
};

typedef struct {
    u32 input;
    ConfigPanelPoint start;
    ConfigPanelPoint slide;
    ConfigPanelPoint now;
    BOOL touching;
} ConfigPanelUi;

typedef struct {
    MessageData *messageData;
    Font *font;
    PrintStream *stream;
    TCBExManager *tcbManager;
    BmpWindow *window;
    StringBuf *stringBuffer;
    u16 clearColor;
    u16 heapId;
    PrintWindow printWindow;
    PrintQueue *queue;
    u32 mode;
    AppPrintSystemCommon common;
    u32 unk34;
} ConfigPanelMessage;

typedef struct {
    Font *font;
    PrintQueue *queue;
    TouchBar *touchBar;
    s32 button;
    BOOL decided;
    AppTaskMenuResource *res;
    MessageData *messageData;
    AppTaskMenuItem items[2];
    AppTaskMenuWindow *wins[2];
    GameData *gameData;
    // Whether a button or an icon was touched this frame, which hides the cursor
    BOOL touched;
} ConfigPanelAppBar;

typedef struct {
    u16 textBg;
    u16 rowsBg;
    s32 cursor;
    CellActor *actors[ITEM_COUNT];
    s32 y;
    u32 repeat;
    u32 unk3C;
    u32 unk40;
    ConfigPanelOptions options;
    BOOL update;
    BOOL cursorVisible;
} ConfigPanelScroll;

typedef struct {
    ConfigPanelMessage msg;
    AppTaskMenu *menu;
    AppTaskMenuItem items[2];
    u16 result;
    u16 state;
    AppTaskMenuInit init;
    AppTaskMenuResource *res;
} ConfigPanelConfirm;

typedef struct {
    ConfigPanelGraphic graphic;
    ConfigPanelSequence seq;
    ConfigPanelUi ui;
    ConfigPanelAppBar appBar;
    ConfigPanelScroll scroll;
    ConfigPanelMessage msg;
    ConfigPanelConfirm confirm;
    // The options as they were
    ConfigPanelOptions saved;
    Font *font;
    PrintQueue *queue;
    MessageData *messageData;
    AppTaskMenuResource *buttonResource;
    AppTaskMenuResource *confirmResource;
    TCBExManager *tcbManager;
    ConfigPanelParam *param;
} ConfigPanelWork;

static BOOL ConfigPanel_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL ConfigPanel_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL ConfigPanel_Main(GameProc *proc, u32 *state, void *param, void *work);
static void ConfigPanelGraphic_Init(ConfigPanelGraphic *graphic, HeapID heapId);
static void ConfigPanelGraphic_Exit(ConfigPanelGraphic *graphic);
// Not static: overlay 169's data has two words equal to this function's address that dsd took for relocations
// (`overlays(140,167,...)`, really overlay 167's), and config_fixes.py can't resolve them in White 2, so the symbol
// must exist for the link.
void ConfigPanelGraphic_Main(ConfigPanelGraphic *graphic);
static CellActor *ConfigPanelGraphic_GetActor(ConfigPanelGraphic *graphic, u32 index);
static CellActorUnit *ConfigPanelGraphic_GetUnit(ConfigPanelGraphic *graphic);
static BmpWindow *ConfigPanelGraphic_GetWindow(ConfigPanelGraphic *graphic, u32 index);
static void ConfigPanelGraphic_ResetPulse(ConfigPanelGraphic *graphic);
static void ConfigPanelGraphic_VBlank(TCB *tcb, void *data);
static void ConfigPanelBg_Init(ConfigPanelBg *bg, HeapID heapId);
static void ConfigPanelBg_Exit(ConfigPanelBg *bg);
static void ConfigPanelBg_Main(ConfigPanelBg *bg);
static BmpWindow *ConfigPanelBg_GetWindow(ConfigPanelBg *bg, u32 index);
static void ConfigPanelBg_PrintLabels(ConfigPanelBg *bg);
static void ConfigPanelBg_ResetPulse(ConfigPanelBg *bg);
static void ConfigPanelBg_VBlank(ConfigPanelBg *bg);
static void ConfigPanel_PulseColor(u16 *dest, u16 *angle, u16 speed, u8 palette, u8 index, u16 from, u16 to);
static void ConfigPanelObj_Init(ConfigPanelObj *obj, const BGSystemVRAMConfig *vramConfig, HeapID heapId);
static void ConfigPanelObj_Exit(ConfigPanelObj *obj);
static void ConfigPanelObj_Main(ConfigPanelObj *obj);
static void ConfigPanelObj_VBlank(ConfigPanelObj *obj);
static CellActor *ConfigPanelObj_GetActor(ConfigPanelObj *obj, u32 index);
static CellActorUnit *ConfigPanelObj_GetUnit(ConfigPanelObj *obj);
static void ConfigPanelUi_Init(ConfigPanelUi *ui, HeapID heapId);
static void ConfigPanelUi_Exit(ConfigPanelUi *ui);
static void ConfigPanelUi_Main(ConfigPanelUi *ui);
static u32 ConfigPanelUi_GetInput(ConfigPanelUi *ui);
static void ConfigPanelUi_GetPoint(ConfigPanelUi *ui, u32 kind, ConfigPanelPoint *point);
static void ConfigPanelMessage_Init(ConfigPanelMessage *msg, BmpWindow *window, Font *font, MessageData *messageData,
                                    TCBExManager *tcbManager, PrintQueue *queue, u16 heapId);
static void ConfigPanelMessage_Exit(ConfigPanelMessage *msg);
static void ConfigPanelMessage_Print(ConfigPanelMessage *msg, u32 messageId, s32 wait, BOOL stream);
static void ConfigPanelMessage_PrintFrom(ConfigPanelMessage *msg, MessageData *messageData, u32 messageId, s32 wait,
                                         BOOL stream);
static BOOL ConfigPanelMessage_IsDone(ConfigPanelMessage *msg);
static void ConfigPanelAppBar_Init(ConfigPanelAppBar *appBar, CellActorUnit *unit, Font *font, PrintQueue *queue,
                                   MessageData *messageData, AppTaskMenuResource *res, GameData *gameData, u16 heapId);
static void ConfigPanelAppBar_Exit(ConfigPanelAppBar *appBar);
static void ConfigPanelAppBar_Main(ConfigPanelAppBar *appBar, ConfigPanelUi *ui, ConfigPanelScroll *scroll);
static void ConfigPanelAppBar_UpdateButtons(ConfigPanelAppBar *appBar);
static BOOL ConfigPanelAppBar_GetDecided(ConfigPanelAppBar *appBar, s32 *button);
static BOOL ConfigPanelAppBar_IsFlashFinished(ConfigPanelAppBar *appBar);
static void ConfigPanelAppBar_ResetButtons(ConfigPanelAppBar *appBar);
static void ConfigPanelAppBar_CreateButtons(ConfigPanelAppBar *appBar, u16 heapId);
static BOOL ConfigPanelAppBar_IsTouched(ConfigPanelAppBar *appBar);
static void ConfigPanelScroll_Init(ConfigPanelScroll *scroll, u16 textBg, u16 rowsBg, ConfigPanelGraphic *graphic,
                                   const ConfigPanelOptions *options, HeapID heapId);
static void ConfigPanelScroll_Exit(ConfigPanelScroll *scroll);
static void ConfigPanelScroll_Main(ConfigPanelScroll *scroll, ConfigPanelUi *ui, ConfigPanelMessage *msg,
                                   ConfigPanelGraphic *graphic, ConfigPanelAppBar *appBar);
static void ConfigPanelScroll_HideCursor(ConfigPanelScroll *scroll, ConfigPanelGraphic *graphic);
static s32 ConfigPanelScroll_GetCursor(ConfigPanelScroll *scroll);
static void ConfigPanelScroll_GetOptions(ConfigPanelScroll *scroll, ConfigPanelOptions *options);
static void ConfigPanelScroll_Redraw(ConfigPanelScroll *scroll, BOOL unused);
static void ConfigPanelScroll_SetSaveBeforeIr(ConfigPanelScroll *scroll, u8 value);
static void ConfigPanelScroll_Draw(ConfigPanelScroll *scroll, BOOL cursorVisible);
static void ConfigPanelScroll_Move(ConfigPanelScroll *scroll, int dy, int min, int max);
static void ConfigPanelScroll_TouchItems(ConfigPanelScroll *scroll, const ConfigPanelPoint *point);
static void ConfigPanelScroll_ApplySound(ConfigPanelScroll *scroll, s8 sound, BOOL force);
static void ConfigPanelScroll_Step(ConfigPanelScroll *scroll, int dir);
static s32 ConfigPanelScroll_GetTouchedRow(ConfigPanelScroll *scroll, const ConfigPanelPoint *point);
static void ConfigPanelScroll_Tick(ConfigPanelScroll *scroll);
static void ConfigPanelConfirm_Init(ConfigPanelConfirm *confirm, BmpWindow *window, Font *font,
                                    MessageData *messageData, TCBExManager *tcbManager, AppTaskMenuResource *res,
                                    PrintQueue *queue, u16 heapId);
static void ConfigPanelConfirm_Exit(ConfigPanelConfirm *confirm);
static void ConfigPanelConfirm_Main(ConfigPanelConfirm *confirm);
static void ConfigPanelConfirm_Start(ConfigPanelConfirm *confirm, s32 wait);
static u32 ConfigPanelConfirm_GetResult(ConfigPanelConfirm *confirm);
static void ConfigPanelConfirm_PrintScriptMessage(ConfigPanelConfirm *confirm, u32 messageId, s32 wait);
static void ConfigPanelConfirm_PrintMessage(ConfigPanelConfirm *confirm, u32 messageId, s32 wait);
static BOOL ConfigPanelConfirm_IsMessageDone(ConfigPanelConfirm *confirm);
static void ConfigPanelOptions_Init(ConfigPanelOptions *options, Config *config);
static void ConfigPanelOptions_Exit(ConfigPanelOptions *options);
static void ConfigPanelOptions_Apply(const ConfigPanelOptions *options);
static void ConfigPanelOptions_SetItem(ConfigPanelOptions *options, u32 item);
static void ConfigPanelOptions_Step(ConfigPanelOptions *options, unsigned int option, int dir);
static BOOL ConfigPanelOptions_IsSet(const ConfigPanelOptions *options, u32 item);
static s32 ConfigPanelOptions_GetTextWait(const ConfigPanelOptions *options);
static u32 ConfigPanelOptions_PopChanged(ConfigPanelOptions *options);
static BOOL ConfigPanelOptions_Equals(const ConfigPanelOptions *a, const ConfigPanelOptions *b);
static void ConfigPanelSequence_Init(ConfigPanelSequence *seq, void *data, ConfigPanelSequenceFunction func);
static void ConfigPanelSequence_Exit(ConfigPanelSequence *seq);
static void ConfigPanelSequence_Main(ConfigPanelSequence *seq);
static BOOL ConfigPanelSequence_IsEnded(ConfigPanelSequence *seq);
static void ConfigPanelSequence_SetNext(ConfigPanelSequence *seq, ConfigPanelSequenceFunction func);
static void ConfigPanelSequence_End(ConfigPanelSequence *seq);
static void ConfigPanelSequence_FadeIn(ConfigPanelSequence *seq, u32 *state, void *data);
static void ConfigPanelSequence_FadeOut(ConfigPanelSequence *seq, u32 *state, void *data);
static void ConfigPanelSequence_Input(ConfigPanelSequence *seq, u32 *state, void *data);
static void ConfigPanelSequence_Confirm(ConfigPanelSequence *seq, u32 *state, void *data);
static void ConfigPanelSequence_Quit(ConfigPanelSequence *seq, u32 *state, void *data);
static void ConfigPanelSequence_Save(ConfigPanelSequence *seq, u32 *state, void *data);
static BOOL ConfigPanel_IsInRect(const ConfigPanelRect *rect, const ConfigPanelPoint *point);

const GameProcFunctions CONFIG_PANEL_PROC_FUNCTIONS = { ConfigPanel_Init, ConfigPanel_Main, ConfigPanel_Exit };

static const BGSystemVRAMConfig sConfigPanelVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_16_I,        GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
};

static const BGSystemLCDConfig sConfigPanelLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };

static const ConfigPanelBgSetup sConfigPanelBgSetups[BG_COUNT] = {
    { 0,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x4000), 0x8000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT },
    { 1,
      { 0, 0, 0x1000, 0, BGRES_256x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0800), GX_BG_CHARBASE(0x8000), 0x8000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT },
    { 2,
      { 0, 0, 0x1000, 0, BGRES_256x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1800), GX_BG_CHARBASE(0x10000), 0x8000,
        GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT },
    { 3,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x2800), GX_BG_CHARBASE(0x14000), 0x8000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT },
    { 4,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x4000), 0x8000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT },
    { 5,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0800), GX_BG_CHARBASE(0x8000), 0x8000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, 0 },
      BGMODE_TEXT },
};

// The values' texts in the order of sConfigPanelItems, then the options' names
static ConfigPanelLabel sConfigPanelLabels[LABEL_COUNT] = {
    { ConfigPanel_Text_Slow, 14, 5, 6, 2 },        { ConfigPanel_Text_Mid, 20, 5, 6, 2 },
    { ConfigPanel_Text_Fast, 26, 5, 6, 2 },        { ConfigPanel_Text_On, 15, 8, 4, 2 },
    { ConfigPanel_Text_Off, 24, 8, 6, 2 },         { ConfigPanel_Text_Shift, 15, 11, 8, 2 },
    { ConfigPanel_Text_Set, 24, 11, 8, 2 },        { ConfigPanel_Text_Stereo, 15, 14, 6, 2 },
    { ConfigPanel_Text_Mono, 24, 14, 6, 2 },       { ConfigPanel_Text_Save, 15, 17, 6, 2 },
    { ConfigPanel_Text_NoSave, 24, 17, 7, 2 },     { ConfigPanel_Text_TextSpeed, 1, 5, 12, 2 },
    { ConfigPanel_Text_BattleScene, 1, 8, 10, 2 }, { ConfigPanel_Text_BattleStyle, 1, 11, 12, 2 },
    { ConfigPanel_Text_Sound, 1, 14, 6, 2 },       { ConfigPanel_Text_SaveBeforeIr, 1, 17, 10, 2 },
};

static const ConfigPanelItem sConfigPanelItems[ITEM_COUNT] = {
    { OPTION_TEXT_SPEED, CONFIG_TEXT_SPEED_SLOW, 120, 0, 112, 0, 48, 24 },
    { OPTION_TEXT_SPEED, CONFIG_TEXT_SPEED_MID, 165, 0, 160, 0, 48, 24 },
    { OPTION_TEXT_SPEED, CONFIG_TEXT_SPEED_FAST, 211, 0, 208, 0, 48, 24 },
    { OPTION_BATTLE_SCENE, CONFIG_BATTLE_SCENE_ON, 120, 24, 112, 24, 72, 24 },
    { OPTION_BATTLE_SCENE, CONFIG_BATTLE_SCENE_OFF, 192, 24, 184, 24, 72, 24 },
    { OPTION_BATTLE_STYLE, CONFIG_BATTLE_STYLE_SHIFT, 120, 48, 112, 48, 72, 24 },
    { OPTION_BATTLE_STYLE, CONFIG_BATTLE_STYLE_SET, 192, 48, 184, 48, 72, 24 },
    { OPTION_SOUND, CONFIG_SOUND_STEREO, 120, 72, 112, 72, 72, 24 },
    { OPTION_SOUND, CONFIG_SOUND_MONO, 192, 72, 184, 72, 72, 24 },
    { OPTION_SAVE_BEFORE_IR, CONFIG_SAVE_BEFORE_IR_SAVE, 120, 96, 112, 96, 72, 24 },
    { OPTION_SAVE_BEFORE_IR, CONFIG_SAVE_BEFORE_IR_NO_SAVE, 192, 96, 184, 96, 72, 24 },
};

// The buttons' areas of the touch screen
static const ConfigPanelRect sConfigPanelConfirmRect = { 112, 168, 184, 192 };
static const ConfigPanelRect sConfigPanelQuitRect = { 184, 168, 256, 192 };

static const ConfigPanelOption sConfigPanelOptions[OPTION_COUNT] = {
    { ConfigPanel_Text_CanChooseFromThree, 3, { ITEM_TEXT_SPEED_0, ITEM_TEXT_SPEED_1, ITEM_TEXT_SPEED_2 } },
    { ConfigPanel_Text_CanChooseWhetherView, 2, { ITEM_BATTLE_SCENE_ON, ITEM_BATTLE_SCENE_OFF } },
    { ConfigPanel_Text_CanChooseSwitchPokemon, 2, { ITEM_BATTLE_STYLE_SHIFT, ITEM_BATTLE_STYLE_SET } },
    { ConfigPanel_Text_CanChooseWayGame, 2, { ITEM_SOUND_STEREO, ITEM_SOUND_MONO } },
    { ConfigPanel_Text_CanChooseSaveGame, 2, { ITEM_SAVE_BEFORE_IR_SAVE, ITEM_SAVE_BEFORE_IR_NO_SAVE } },
};

// The palettes of the rows on the screen, from the top
static const u8 sConfigPanelRowPalettes[OPTION_COUNT] = { 3, 1, 0, 1, 3 };

static BOOL ConfigPanel_Init(GameProc *proc, u32 *state, void *param, void *data) {
    ConfigPanelWork *work;
    GameData *gameData;

    GFL_OvlLoad(OVERLAY_APP_UI);
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_CONFIG_PANEL, 0x21000);
    work = GFL_ProcInitSubsystem(proc, sizeof(ConfigPanelWork), HEAPID_CONFIG_PANEL);
    MI_CpuFill8(work, 0, sizeof(ConfigPanelWork));
    work->param = param;
    work->param->result = FALSE;
    ConfigPanelGraphic_Init(&work->graphic, HEAPID_CONFIG_PANEL);
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, HEAPID_CONFIG_PANEL);
    work->queue = PrintQueue_CreateDefault(HEAPID_CONFIG_PANEL);
    work->buttonResource = AppTaskMenuResource_Create(BG_BAR, 13, work->font, work->queue, HEAPID_CONFIG_PANEL);
    work->confirmResource = AppTaskMenuResource_Create(BG_CONFIRM, 9, work->font, work->queue, HEAPID_CONFIG_PANEL);
    work->messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_CONFIG_PANEL, HEAPID_CONFIG_PANEL);
    work->tcbManager = GFL_TCBExManagerCreate(HEAPID_CONFIG_PANEL, HEAPID_CONFIG_PANEL, 32, 32);
    ConfigPanelOptions_Init(
        &work->saved, (Config *)getTrainerDataBlkAddress(GameData_GetSaveControl(GSYS_GetGameData(work->param->gsys))));
    ConfigPanelSequence_Init(&work->seq, work, ConfigPanelSequence_FadeIn);
    gameData = GSYS_GetGameData(work->param->gsys);
    ConfigPanelAppBar_Init(&work->appBar, ConfigPanelGraphic_GetUnit(&work->graphic), work->font, work->queue,
                           work->messageData, work->buttonResource, gameData, HEAPID_CONFIG_PANEL);
    ConfigPanelScroll_Init(&work->scroll, BG_TEXT, BG_ROWS, &work->graphic, &work->saved, HEAPID_CONFIG_PANEL);
    ConfigPanelUi_Init(&work->ui, HEAPID_CONFIG_PANEL);
    ConfigPanelMessage_Init(&work->msg, ConfigPanelGraphic_GetWindow(&work->graphic, WINDOW_MESSAGE), work->font,
                            work->messageData, work->tcbManager, work->queue, HEAPID_CONFIG_PANEL);
    ConfigPanelConfirm_Init(&work->confirm, ConfigPanelGraphic_GetWindow(&work->graphic, WINDOW_CONFIRM), work->font,
                            work->messageData, work->tcbManager, work->confirmResource, work->queue,
                            HEAPID_CONFIG_PANEL);
    return TRUE;
}

static BOOL ConfigPanel_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    ConfigPanelWork *work = data;

    ConfigPanelConfirm_Exit(&work->confirm);
    ConfigPanelMessage_Exit(&work->msg);
    ConfigPanelUi_Exit(&work->ui);
    ConfigPanelScroll_Exit(&work->scroll);
    ConfigPanelAppBar_Exit(&work->appBar);
    ConfigPanelSequence_Exit(&work->seq);
    ConfigPanelOptions_Exit(&work->saved);
    GFL_TCBExManagerFree(work->tcbManager);
    GFL_MessageDataFree(work->messageData);
    AppTaskMenuResource_Free(work->confirmResource);
    AppTaskMenuResource_Free(work->buttonResource);
    PrintQueue_Free(work->queue);
    GFL_FontFree(work->font);
    ConfigPanelGraphic_Exit(&work->graphic);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_CONFIG_PANEL);
    GFL_OvlUnload(OVERLAY_APP_UI);
    return TRUE;
}

static BOOL ConfigPanel_Main(GameProc *proc, u32 *state, void *param, void *data) {
    ConfigPanelWork *work = data;

    ConfigPanelSequence_Main(&work->seq);
    ConfigPanelGraphic_Main(&work->graphic);
    PrintQueue_Main(work->queue);
    GFL_TCBExManagerUpdate(work->tcbManager);
    ConfigPanelAppBar_UpdateButtons(&work->appBar);
    if (ConfigPanelSequence_IsEnded(&work->seq)) {
        return TRUE;
    }
    return FALSE;
}

static void ConfigPanelGraphic_Init(ConfigPanelGraphic *graphic, HeapID heapId) {
    MI_CpuFill8(graphic, 0, sizeof(ConfigPanelGraphic));
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GFL_BGSystemInitVRAM(GX_VRAM_NONE);
    GFL_BGSystemSetVRAMBanks(&sConfigPanelVRAMConfig);
    GFL_BGSystemSetDisplayLayout(GX_DISP_SELECT_SUB_MAIN);
    GFL_BGSystemEnableEngines();
    GFL_BGSystemDisableAllA();
    GFL_BGSystemDisableAllB();
    GFL_TextRndInitColorIndexLUT();
    GFL_TextRndUpdateColorIndexLUT(15, 14, 0);
    ConfigPanelBg_Init(&graphic->bg, heapId);
    ConfigPanelObj_Init(&graphic->obj, &sConfigPanelVRAMConfig, heapId);
    graphic->vblankTcb = GFL_VBlankTCBAdd(ConfigPanelGraphic_VBlank, graphic, 0);
}

static void ConfigPanelGraphic_Exit(ConfigPanelGraphic *graphic) {
    GFL_TCBRemove(graphic->vblankTcb);
    ConfigPanelObj_Exit(&graphic->obj);
    ConfigPanelBg_Exit(&graphic->bg);
    GFL_TextRndResetColorIndexLUT();
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    MI_CpuFill8(graphic, 0, sizeof(ConfigPanelGraphic));
}

void ConfigPanelGraphic_Main(ConfigPanelGraphic *graphic) {
    ConfigPanelObj_Main(&graphic->obj);
    ConfigPanelBg_Main(&graphic->bg);
}

static CellActor *ConfigPanelGraphic_GetActor(ConfigPanelGraphic *graphic, u32 index) {
    return ConfigPanelObj_GetActor(&graphic->obj, index);
}

static CellActorUnit *ConfigPanelGraphic_GetUnit(ConfigPanelGraphic *graphic) {
    return ConfigPanelObj_GetUnit(&graphic->obj);
}

static BmpWindow *ConfigPanelGraphic_GetWindow(ConfigPanelGraphic *graphic, u32 index) {
    return ConfigPanelBg_GetWindow(&graphic->bg, index);
}

static void ConfigPanelGraphic_ResetPulse(ConfigPanelGraphic *graphic) {
    ConfigPanelBg_ResetPulse(&graphic->bg);
}

static void ConfigPanelGraphic_VBlank(TCB *tcb, void *data) {
    ConfigPanelGraphic *graphic = data;

    ConfigPanelBg_VBlank(&graphic->bg);
    ConfigPanelObj_VBlank(&graphic->obj);
}

static void ConfigPanelBg_Init(ConfigPanelBg *bg, HeapID heapId) {
    int i;
    ArcTool *arc;
    NNSG2dPaletteData *palette;
    void *buf;

    MI_CpuFill8(bg, 0, sizeof(ConfigPanelBg));
    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_BGSystemSetLCDConfig(&sConfigPanelLCDConfig);
    for (i = 0; i < BG_COUNT; i++) {
        u32 index = sConfigPanelBgSetups[i].bg;

        GFL_BGSystemCreateBG(index, &sConfigPanelBgSetups[i].setup, sConfigPanelBgSetups[i].mode);
        GFL_BGSystemClearBG(index);
        GFL_BGSystemSetBGEnabled(index, TRUE);
    }
    GFL_BGSystemSetBGEnabled(BG_CONFIRM, FALSE);
    GFL_BGSystemFillChar(BG_MESSAGE, 0, 1, 0);
    GFL_BGSystemFillChar(BG_CONFIRM, 0, 1, 0);

    arc = GFL_ArcSystemCreateFileHandle(ARCID_CONFIG_PANEL, heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 1, PALTYPE_MAIN_BG, 0, 0, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 13, BG_BAR, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 14, BG_BAR, 0, 0, FALSE, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 0, BG_ROWS, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 2, BG_ROWS, 0, 0, FALSE, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 16, BG_CONFIRM, 1, 0, FALSE, heapId);
    GFL_G2DIOLoadArcNCLR(arc, 8, PALTYPE_MAIN_BG, 4 * 0x20, 15 * 0x20, 0x20, heapId);
    bg->titleCharBuf = GFL_G2DIOReadBGNCGRArc(arc, 15, FALSE, &bg->titleChars, heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 8, PALTYPE_SUB_BG, 0, 0, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 7, 5, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 9, 5, 0, 0, FALSE, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 16, BG_MESSAGE, 1, 0, FALSE, heapId);
    GFL_ArcToolFree(arc);

    buf = GFL_G2DIOReadNCLR(ARCID_CONFIG_PANEL, 1, &palette, heapId);
    MI_CpuCopy8((u16 *)palette->pRawData + PALETTE_CURSOR * 16, bg->cursorPalette, sizeof(bg->cursorPalette));
    GFL_HeapFree(buf);

    bg->windows[WINDOW_MESSAGE] = BmpWindow_CreateDynamic(BG_MESSAGE, 1, 19, 30, 4, 4, TRUE);
    bg->windows[WINDOW_CONFIRM] = BmpWindow_CreateDynamic(BG_CONFIRM, 1, 1, 30, 4, 15, TRUE);
    bg->windows[WINDOW_TITLE] = BmpWindow_CreateDynamic(BG_BAR, 0, 0, 16, 3, 8, TRUE);
    ConfigPanelBg_PrintLabels(bg);
    GFL_BGSystemSetBGEnabled(BG_MESSAGE, FALSE);
}

static void ConfigPanelBg_Exit(ConfigPanelBg *bg) {
    int i;

    for (i = 0; i < WINDOW_COUNT; i++) {
        if (bg->windows[i] != NULL) {
            BmpWindow_Free(bg->windows[i]);
        }
    }
    GFL_HeapFree(bg->titleCharBuf);
    GFL_BGSystemFreeFilledChar(BG_MESSAGE, 1, 0);
    GFL_BGSystemFreeFilledChar(BG_CONFIRM, 1, 0);
    for (i = 0; i < BG_COUNT; i++) {
        GFL_BGSystemReleaseBG(sConfigPanelBgSetups[i].bg);
    }
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    MI_CpuFill8(bg, 0, sizeof(ConfigPanelBg));
}

// Pulses the cursor's color
static void ConfigPanelBg_Main(ConfigPanelBg *bg) {
    ConfigPanel_PulseColor(&bg->pulseColor, &bg->pulseAngle, 0x400, PALETTE_CURSOR, 1, bg->cursorPalette[11],
                           bg->cursorPalette[12]);
}

static BmpWindow *ConfigPanelBg_GetWindow(ConfigPanelBg *bg, u32 index) {
    return bg->windows[index];
}

static void ConfigPanelBg_PrintLabels(ConfigPanelBg *bg) {
    int i;
    Font *font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, HEAPID_CONFIG_PANEL);
    MessageData *messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_CONFIG_PANEL, HEAPID_CONFIG_PANEL);
    StringBuf *str;
    int x;
    const void *chars;

    for (i = 0; i < LABEL_COUNT; i++) {
        ConfigPanelLabel *label;
        u8 width;

        x = 0;
        switch (i) {
        case ITEM_TEXT_SPEED_0:
            x = 7;
            break;
        case ITEM_TEXT_SPEED_1:
            x = 4;
            break;
        case ITEM_TEXT_SPEED_2:
            x = 2;
            break;
        }
        label = &sConfigPanelLabels[i];
        str = GFL_MessageDataLoadStringBufferNew(messageData, sConfigPanelLabels[i].messageId);
        width = (x + GFL_FontGetBlockWidth(str, font, 0) + 7) / 8;
        label->width = width;
        bg->windows[i] =
            BmpWindow_CreateDynamic(BG_TEXT, label->x, label->y, width, label->height, PALETTE_TEXT_NORMAL, TRUE);
        GFL_BitmapFill(BmpWindow_GetBitmap(bg->windows[i]), 0);
        GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(bg->windows[i]), x, 0, str, font);
        BmpWindow_Transfer(bg->windows[i]);
        GFL_StringBufFree(str);
    }

    // The title's window starts as the bar's graphic of it
    chars = bg->titleChars->pRawData;
    MIi_CpuCopy32(chars, GFL_BitmapGetPixelData(BmpWindow_GetBitmap(bg->windows[WINDOW_TITLE])), 16 * 3 * 0x20);
    str = GFL_MessageDataLoadStringBufferNew(messageData, ConfigPanel_Text_Options);
    x = BmpWindow_GetSizeX(bg->windows[WINDOW_TITLE]) * 4;
    x -= GFL_FontGetBlockWidth(str, font, 0) / 2;
    GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(bg->windows[WINDOW_TITLE]), x, 4, str, font,
                                   PRINT_COLOR(15, 14, 1));
    BmpWindow_Transfer(bg->windows[WINDOW_TITLE]);
    GFL_StringBufFree(str);
    GFL_MessageDataFree(messageData);
    GFL_FontFree(font);
}

static void ConfigPanelBg_ResetPulse(ConfigPanelBg *bg) {
    bg->pulseAngle = 0;
}

static void ConfigPanelBg_VBlank(ConfigPanelBg *bg) {
    GFL_BGSystemUpdate();
}

// Moves a color of a main engine BG palette between two colors, one way and back in a full turn of the angle
static void ConfigPanel_PulseColor(u16 *dest, u16 *angle, u16 speed, u8 palette, u8 index, u16 from, u16 to) {
    if (*angle + speed >= 0x10000) {
        *angle = *angle + speed - 0x10000;
    } else {
        *angle += speed;
    }
    {
        u8 fromG = (from & GX_RGB_G_MASK) >> GX_RGB_G_SHIFT;
        s16 t = (FX_CosIdx(*angle) + FX32_ONE) / 2;
        u8 fromR = (from & GX_RGB_R_MASK) >> GX_RGB_R_SHIFT;
        u8 fromB = (from & GX_RGB_B_MASK) >> GX_RGB_B_SHIFT;
        u8 toB = (to & GX_RGB_B_MASK) >> GX_RGB_B_SHIFT;
        u8 b = fromB + ((toB - fromB) * t >> FX32_SHIFT);
        u8 toR = (to & GX_RGB_R_MASK) >> GX_RGB_R_SHIFT;
        u8 r = fromR + ((toR - fromR) * t >> FX32_SHIFT);
        u8 toG = (to & GX_RGB_G_MASK) >> GX_RGB_G_SHIFT;
        u8 g = fromG + ((toG - fromG) * t >> FX32_SHIFT);

        *dest = GX_RGB(r, g, b);
        NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_BG_PLTT_MAIN, palette * 32 + index * 2, dest, sizeof(u16));
    }
}

static void ConfigPanelObj_Init(ConfigPanelObj *obj, const BGSystemVRAMConfig *vramConfig, HeapID heapId) {
    int i;
    ArcTool *arc;
    CellActorSetup setup;

    MI_CpuFill8(obj, 0, sizeof(ConfigPanelObj));
    CellActorSystem_Create(&gCellActorSystemSetupSplitScreens, vramConfig, heapId);
    obj->unit = CellActorUnit_Create(128, 0, heapId);
    CellActorUnit_UseSystemRenderer(obj->unit);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);

    arc = GFL_ArcSystemCreateFileHandle(ARCID_CONFIG_PANEL, heapId);
    obj->palette = CellActorSystem_LoadPltt(arc, 6, CELL_ACTOR_VRAM_MAIN, 0, heapId);
    obj->chars = CellActorSystem_LoadChars(arc, 5, FALSE, CELL_ACTOR_VRAM_MAIN, heapId);
    obj->cellAnims = CellActorSystem_LoadCellAnims(arc, 4, 3, heapId);
    obj->knobChars = CellActorSystem_LoadChars(arc, 12, FALSE, CELL_ACTOR_VRAM_MAIN, heapId);
    obj->knobCellAnims = CellActorSystem_LoadCellAnims(arc, 11, 10, heapId);
    GFL_ArcToolFree(arc);

    MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
    setup.bgPriority = 2;
    setup.priority = 2;
    for (i = ACTOR_ITEM; i < ACTOR_ITEM + ITEM_COUNT; i++) {
        setup.x = sConfigPanelItems[i - ACTOR_ITEM].x;
        setup.y = sConfigPanelItems[i - ACTOR_ITEM].y;
        obj->actors[i] = CellActor_Create(obj->unit, obj->chars, obj->palette, obj->cellAnims, &setup,
                                          CELL_ACTOR_SURFACE_MAIN, heapId);
        CellActor_SetAutoAnim(obj->actors[i], FALSE);
    }

    MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
    setup.x = 128;
    setup.y = 96;
    setup.bgPriority = 2;
    setup.priority = 1;
    obj->actors[ACTOR_KNOB] = CellActor_Create(obj->unit, obj->knobChars, obj->palette, obj->knobCellAnims, &setup,
                                               CELL_ACTOR_SURFACE_MAIN, heapId);
    CellActor_SetPalette(obj->actors[ACTOR_KNOB], 6, CELL_ACTOR_PALETTE_REPLACE);

    if (GFL_NetIsInitialized()) {
        GFL_NetSetIconScreen(TRUE, heapId);
    }
}

static void ConfigPanelObj_Exit(ConfigPanelObj *obj) {
    int i;

    for (i = 0; i < ACTOR_COUNT; i++) {
        if (obj->actors[i] != NULL) {
            CellActor_Delete(obj->actors[i]);
        }
    }
    CellActorSystem_FreePltt(obj->palette);
    CellActorSystem_FreeChars(obj->chars);
    CellActorSystem_FreeCellAnims(obj->cellAnims);
    CellActorSystem_FreeChars(obj->knobChars);
    CellActorSystem_FreeCellAnims(obj->knobCellAnims);
    CellActorUnit_Delete(obj->unit);
    CellActorSystem_Delete();
    MI_CpuFill8(obj, 0, sizeof(ConfigPanelObj));
}

// Animates the values' frames together
static void ConfigPanelObj_Main(ConfigPanelObj *obj) {
    int i;

    if (obj->frame++ > 96) {
        obj->frame = 0;
    }
    for (i = ACTOR_ITEM; i < ACTOR_ITEM + ITEM_COUNT; i++) {
        CellActor_SetAnimFrame(obj->actors[i], obj->frame / 12);
    }
    CellActorSystem_Draw();
}

static void ConfigPanelObj_VBlank(ConfigPanelObj *obj) {
    CellActorSystem_VBlank();
}

static CellActor *ConfigPanelObj_GetActor(ConfigPanelObj *obj, u32 index) {
    return obj->actors[index];
}

static CellActorUnit *ConfigPanelObj_GetUnit(ConfigPanelObj *obj) {
    return obj->unit;
}

static void ConfigPanelUi_Init(ConfigPanelUi *ui, HeapID heapId) {
    MI_CpuFill8(ui, 0, sizeof(ConfigPanelUi));
}

static void ConfigPanelUi_Exit(ConfigPanelUi *ui) {
    MI_CpuFill8(ui, 0, sizeof(ConfigPanelUi));
}

static void ConfigPanelUi_Main(ConfigPanelUi *ui) {
    u32 x;
    u32 y;
    u32 pressed;
    u32 held;

    ui->input = INPUT_NONE;
    if (GFL_HIDGetTouchPressedPoint(&x, &y)) {
        ui->input = INPUT_TOUCH;
        ui->start.x = x;
        ui->start.y = y;
        ui->now.x = x;
        ui->now.y = y;
        ui->touching = TRUE;
    } else if (GFL_HIDGetTouchHeldPoint(&x, &y) && ui->touching) {
        if (MATH_ABS((s32)y - ui->start.y) >= 1) {
            ui->input = INPUT_SLIDE;
            ui->slide.x = x - ui->now.x;
            ui->slide.y = y - ui->now.y;
            ui->now.x = x;
            ui->now.y = y;
        }
    } else {
        ui->touching = FALSE;
    }

    pressed = GCTX_HIDGetPressedKeys();
    held = GCTX_HIDGetHeldKeys();
    if (pressed != 0 && GCTX_HIDIsUsingTouch() == TRUE && !(pressed & (PAD_BUTTON_B | PAD_BUTTON_X | PAD_BUTTON_Y))) {
        GCTX_HIDSetUsingTouch(FALSE);
        ui->input = INPUT_KEY_MODE;
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        return;
    }
    if (pressed & PAD_BUTTON_A) {
        ui->input = INPUT_DECIDE;
    } else if (pressed & PAD_BUTTON_B) {
        GCTX_HIDSetUsingTouch(FALSE);
        ui->input = INPUT_CANCEL;
    } else if (pressed & PAD_BUTTON_Y) {
        GCTX_HIDSetUsingTouch(FALSE);
        ui->input = INPUT_Y;
    } else if (pressed & PAD_BUTTON_X) {
        GCTX_HIDSetUsingTouch(FALSE);
        ui->input = INPUT_X;
    } else if (pressed & PAD_KEY_UP) {
        ui->input = INPUT_UP;
    } else if (pressed & PAD_KEY_DOWN) {
        ui->input = INPUT_DOWN;
    } else if (pressed & PAD_KEY_LEFT) {
        ui->input = INPUT_LEFT;
    } else if (pressed & PAD_KEY_RIGHT) {
        ui->input = INPUT_RIGHT;
    } else if (held & PAD_KEY_UP) {
        ui->input = INPUT_UP_HELD;
    } else if (held & PAD_KEY_DOWN) {
        ui->input = INPUT_DOWN_HELD;
    }
}

static u32 ConfigPanelUi_GetInput(ConfigPanelUi *ui) {
    return ui->input;
}

static void ConfigPanelUi_GetPoint(ConfigPanelUi *ui, u32 kind, ConfigPanelPoint *point) {
    if (point != NULL) {
        switch (kind) {
        case POINT_START:
            *point = ui->start;
            break;
        case POINT_SLIDE:
            *point = ui->slide;
            break;
        case POINT_NOW:
            *point = ui->now;
            break;
        }
    }
}

static void ConfigPanelMessage_Init(ConfigPanelMessage *msg, BmpWindow *window, Font *font, MessageData *messageData,
                                    TCBExManager *tcbManager, PrintQueue *queue, u16 heapId) {
    MI_CpuFill8(msg, 0, sizeof(ConfigPanelMessage));
    msg->clearColor = 4;
    msg->window = window;
    msg->heapId = heapId;
    msg->font = font;
    msg->messageData = messageData;
    msg->stringBuffer = GFL_StringBufCreate(255, heapId);
    msg->tcbManager = tcbManager;
    msg->stream = NULL;
    msg->queue = queue;
    msg->mode = MESSAGE_MODE_NONE;
    AppPrintSystemCommon_Init(&msg->common, APP_PRINT_SYSTEM_COMMON_KEYS | APP_PRINT_SYSTEM_COMMON_TOUCH |
                                                APP_PRINT_SYSTEM_COMMON_NO_SKIP);
    BmpWindow_DrawFrame(msg->window, 2, 1, BmpWindow_GetPalette(window));
    GFL_BitmapFill(BmpWindow_GetBitmap(msg->window), msg->clearColor);
    BmpWindow_TransferNow(msg->window);
    PrintWindow_Init(&msg->printWindow, msg->window);
}

static void ConfigPanelMessage_Exit(ConfigPanelMessage *msg) {
    if (msg->stream != NULL) {
        PrintStream_Delete(msg->stream);
        msg->stream = NULL;
    }
    GFL_StringBufFree(msg->stringBuffer);
    MI_CpuFill8(msg, 0, sizeof(ConfigPanelMessage));
}

static void ConfigPanelMessage_Print(ConfigPanelMessage *msg, u32 messageId, s32 wait, BOOL stream) {
    ConfigPanelMessage_PrintFrom(msg, msg->messageData, messageId, wait, stream);
}

// Prints a message at once, or a character at a time with the wait
static void ConfigPanelMessage_PrintFrom(ConfigPanelMessage *msg, MessageData *messageData, u32 messageId, s32 wait,
                                         BOOL stream) {
    GFL_BitmapFill(BmpWindow_GetBitmap(msg->window), msg->clearColor);
    GFL_MessageDataLoadStringBuffer(messageData, messageId, msg->stringBuffer);
    if (msg->stream != NULL) {
        PrintStream_Delete(msg->stream);
        msg->stream = NULL;
    }
    if (!stream) {
        PrintWindow_PrintNoColor(&msg->printWindow, msg->queue, 0, 0, msg->stringBuffer, msg->font);
        msg->mode = MESSAGE_MODE_QUEUE;
    } else {
        msg->stream = PrintStream_Create(msg->window, 0, 0, msg->stringBuffer, msg->font, wait, msg->tcbManager, 0,
                                         msg->heapId, msg->clearColor);
        msg->mode = MESSAGE_MODE_STREAM;
    }
}

static BOOL ConfigPanelMessage_IsDone(ConfigPanelMessage *msg) {
    switch (msg->mode) {
    case MESSAGE_MODE_NONE:
    default:
        return TRUE;
    case MESSAGE_MODE_QUEUE:
        PrintWindow_Flush(&msg->printWindow, msg->queue);
        return PrintWindow_IsPrinted(&msg->printWindow);
    case MESSAGE_MODE_STREAM:
        return AppPrintSystemCommon_Update(&msg->common, msg->stream);
    }
}

static void ConfigPanelAppBar_Init(ConfigPanelAppBar *appBar, CellActorUnit *unit, Font *font, PrintQueue *queue,
                                   MessageData *messageData, AppTaskMenuResource *res, GameData *gameData, u16 heapId) {
    MI_CpuFill8(appBar, 0, sizeof(ConfigPanelAppBar));
    appBar->button = BUTTON_NONE;
    appBar->font = font;
    appBar->res = res;
    appBar->messageData = messageData;
    appBar->queue = queue;
    appBar->gameData = gameData;

    {
        TouchBarItem items[2] = {
            { TOUCHBAR_ICON_CLOSE, { 80, 168 } },
            { TOUCHBAR_ICON_CHECK, { 48, 172 } },
        };
        TouchBarSetup setup;

        MI_CpuFill8(&setup, 0, sizeof(TouchBarSetup));
        setup.items = items;
        setup.count = 2;
        setup.unit = unit;
        setup.objPalette = 8;
        setup.vramType = CELL_ACTOR_VRAM_BOTH;
        setup.noBg = TRUE;
        appBar->touchBar = TouchBar_Create(&setup, heapId);
    }
    ConfigPanelAppBar_CreateButtons(appBar, heapId);

    if (GameData_IsShortcutRegistered(appBar->gameData, SHORTCUT_CONFIG_PANEL)) {
        TouchBar_SetIconPressed(appBar->touchBar, TOUCHBAR_ICON_CHECK, TRUE);
    } else {
        TouchBar_SetIconPressed(appBar->touchBar, TOUCHBAR_ICON_CHECK, FALSE);
    }
}

static void ConfigPanelAppBar_Exit(ConfigPanelAppBar *appBar) {
    int i;

    TouchBar_Free(appBar->touchBar);
    for (i = 0; i < 2; i++) {
        GFL_StringBufFree(appBar->items[i].str);
        AppTaskMenuWindow_Free(appBar->wins[i]);
    }
    MI_CpuFill8(appBar, 0, sizeof(ConfigPanelAppBar));
}

static void ConfigPanelAppBar_Main(ConfigPanelAppBar *appBar, ConfigPanelUi *ui, ConfigPanelScroll *scroll) {
    BOOL update = FALSE;
    u32 input;
    s32 cursor;
    ConfigPanelPoint point;

    appBar->touched = FALSE;
    if (appBar->decided) {
        input = INPUT_NONE;
    } else {
        input = ConfigPanelUi_GetInput(ui);
    }
    cursor = ConfigPanelScroll_GetCursor(scroll);

    switch (input) {
    case INPUT_KEY_MODE:
        return;
    case INPUT_TOUCH:
        ConfigPanelUi_GetPoint(ui, POINT_START, &point);
        if (ConfigPanel_IsInRect(&sConfigPanelConfirmRect, &point) && appBar->button != BUTTON_CONFIRM) {
            GFL_BGSystemSetBGEnabled(BG_MESSAGE, FALSE);
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            appBar->button = BUTTON_CONFIRM;
            appBar->decided = TRUE;
            appBar->touched = TRUE;
            if (!GCTX_HIDIsUsingTouch()) {
                GCTX_HIDSetUsingTouch(TRUE);
            }
        } else if (ConfigPanel_IsInRect(&sConfigPanelQuitRect, &point) && appBar->button != BUTTON_QUIT) {
            GFL_BGSystemSetBGEnabled(BG_MESSAGE, FALSE);
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            appBar->button = BUTTON_QUIT;
            appBar->decided = TRUE;
            appBar->touched = TRUE;
            if (!GCTX_HIDIsUsingTouch()) {
                GCTX_HIDSetUsingTouch(TRUE);
            }
        } else if (appBar->button != BUTTON_NONE) {
            appBar->button = BUTTON_NONE;
        }
        update = TRUE;
        break;
    case INPUT_UP:
    case INPUT_DOWN:
    case INPUT_RIGHT:
    case INPUT_LEFT:
    case INPUT_UP_HELD:
    case INPUT_DOWN_HELD:
        switch (cursor) {
        case CURSOR_CONFIRM:
            appBar->button = BUTTON_CONFIRM;
            break;
        case CURSOR_QUIT:
            appBar->button = BUTTON_QUIT;
            break;
        default:
            appBar->button = BUTTON_NONE;
            break;
        }
        update = TRUE;
        break;
    case INPUT_DECIDE:
        if (appBar->button != BUTTON_NONE) {
            if (appBar->button == BUTTON_QUIT) {
                GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            } else {
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            }
            update = TRUE;
            appBar->decided = TRUE;
        } else {
            appBar->button = BUTTON_CONFIRM;
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            update = TRUE;
            appBar->decided = TRUE;
        }
        break;
    case INPUT_CANCEL:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        update = TRUE;
        appBar->button = BUTTON_QUIT;
        appBar->decided = TRUE;
        break;
    }

    if (update) {
        if (appBar->button == BUTTON_NONE) {
            AppTaskMenuWindow_SetActive(appBar->wins[BUTTON_CONFIRM], FALSE);
            AppTaskMenuWindow_SetActive(appBar->wins[BUTTON_QUIT], FALSE);
        } else {
            if (appBar->decided) {
                AppTaskMenuWindow_SetActive(appBar->wins[appBar->button], FALSE);
                AppTaskMenuWindow_SetFlashing(appBar->wins[appBar->button], TRUE);
                AppTaskMenuWindow_SetActive(appBar->wins[appBar->button ^ 1], FALSE);
            } else {
                AppTaskMenuWindow_SetActive(appBar->wins[appBar->button], TRUE);
                AppTaskMenuWindow_SetActive(appBar->wins[appBar->button ^ 1], FALSE);
            }
        }
    }

    if (!appBar->decided) {
        TouchBar_Main(appBar->touchBar);
        switch (TouchBar_GetTouched(appBar->touchBar)) {
        case TOUCHBAR_ICON_CHECK:
            if (GCTX_HIDIsUsingTouch() == TRUE) {
                appBar->touched = TRUE;
            }
            break;
        case TOUCHBAR_ICON_CLOSE:
            if (GCTX_HIDIsUsingTouch() == TRUE) {
                appBar->touched = TRUE;
            }
            break;
        }
        switch (TouchBar_GetDecided(appBar->touchBar)) {
        case TOUCHBAR_ICON_CHECK:
            if (TouchBar_IsIconPressed(appBar->touchBar, TOUCHBAR_ICON_CHECK)) {
                GameData_SetKeyItemRegistration(appBar->gameData, SHORTCUT_CONFIG_PANEL, TRUE);
            } else {
                GameData_SetKeyItemRegistration(appBar->gameData, SHORTCUT_CONFIG_PANEL, FALSE);
            }
            appBar->button = BUTTON_NONE;
            break;
        case TOUCHBAR_ICON_CLOSE:
            appBar->button = BUTTON_CLOSE;
            appBar->decided = TRUE;
            break;
        }
    }
}

static void ConfigPanelAppBar_UpdateButtons(ConfigPanelAppBar *appBar) {
    int i;

    for (i = 0; i < 2; i++) {
        AppTaskMenuWindow_Update(appBar->wins[i]);
    }
}

// Returns whether a button was picked, and which
static BOOL ConfigPanelAppBar_GetDecided(ConfigPanelAppBar *appBar, s32 *button) {
    if (button != NULL) {
        *button = appBar->button;
    }
    return appBar->decided;
}

static BOOL ConfigPanelAppBar_IsFlashFinished(ConfigPanelAppBar *appBar) {
    BOOL finished = FALSE;

    if (appBar->decided && appBar->button != BUTTON_NONE) {
        finished = AppTaskMenuWindow_IsFlashFinished(appBar->wins[appBar->button]);
        if (finished) {
            ConfigPanelAppBar_ResetButtons(appBar);
        }
    }
    return finished;
}

static void ConfigPanelAppBar_ResetButtons(ConfigPanelAppBar *appBar) {
    int i;

    for (i = 0; i < 2; i++) {
        AppTaskMenuWindow_ResetFlash(appBar->wins[i]);
        AppTaskMenuWindow_SetActive(appBar->wins[i], FALSE);
    }
}

static void ConfigPanelAppBar_CreateButtons(ConfigPanelAppBar *appBar, u16 heapId) {
    int i;

    for (i = 0; i < 2; i++) {
        if (appBar->items[i].str != NULL) {
            GFL_StringBufFree(appBar->items[i].str);
        }
        appBar->items[i].str = GFL_MessageDataLoadStringBufferNew(appBar->messageData, ConfigPanel_Text_Confirm + i);
        appBar->items[i].color = PRINT_COLOR(14, 15, 3);
        appBar->items[i].type = i;
        if (appBar->wins[i] != NULL) {
            AppTaskMenuWindow_Free(appBar->wins[i]);
        }
        appBar->wins[i] = AppTaskMenuWindow_Create(appBar->res, &appBar->items[i], 14 + i * 9, 21, 9, heapId);
    }
}

static BOOL ConfigPanelAppBar_IsTouched(ConfigPanelAppBar *appBar) {
    return appBar->touched;
}

static void ConfigPanelScroll_Init(ConfigPanelScroll *scroll, u16 textBg, u16 rowsBg, ConfigPanelGraphic *graphic,
                                   const ConfigPanelOptions *options, HeapID heapId) {
    int i;

    MI_CpuFill8(scroll, 0, sizeof(ConfigPanelScroll));
    scroll->textBg = textBg;
    scroll->rowsBg = rowsBg;
    scroll->y = 16;
    scroll->options = *options;
    for (i = 0; i < ITEM_COUNT; i++) {
        scroll->actors[i] = ConfigPanelGraphic_GetActor(graphic, ACTOR_ITEM + i);
    }
    ConfigPanelScroll_Move(scroll, -8, -192, 192);
    if (GCTX_HIDIsUsingTouch() == TRUE) {
        scroll->cursor = -1;
        ConfigPanelScroll_Draw(scroll, FALSE);
        scroll->update = FALSE;
    } else {
        scroll->cursor = OPTION_TEXT_SPEED;
        ConfigPanelScroll_Draw(scroll, TRUE);
        scroll->update = TRUE;
    }
}

static void ConfigPanelScroll_Exit(ConfigPanelScroll *scroll) {
    MI_CpuFill8(scroll, 0, sizeof(ConfigPanelScroll));
}

static void ConfigPanelScroll_Main(ConfigPanelScroll *scroll, ConfigPanelUi *ui, ConfigPanelMessage *msg,
                                   ConfigPanelGraphic *graphic, ConfigPanelAppBar *appBar) {
    u32 input = ConfigPanelUi_GetInput(ui);
    ConfigPanelPoint point;

    GFL_BGSystemGetBGOffsetY(scroll->rowsBg);
    switch (input) {
    case INPUT_KEY_MODE:
        scroll->cursor = MATH_CLAMP(scroll->cursor, 0, CURSOR_MAX);
        ConfigPanelScroll_Draw(scroll, TRUE);
        scroll->update = TRUE;
        break;
    case INPUT_UP_HELD:
        if (scroll->repeat++ < 10) {
            break;
        }
        // fallthrough
    case INPUT_UP:
        scroll->repeat = 0;
        if (scroll->cursor == OPTION_TEXT_SPEED) {
            scroll->cursor = CURSOR_MAX;
        } else {
            scroll->cursor--;
        }
        scroll->update = TRUE;
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        ConfigPanelScroll_Draw(scroll, TRUE);
        ConfigPanelGraphic_ResetPulse(graphic);
        break;
    case INPUT_DOWN_HELD:
        if (scroll->repeat++ < 10) {
            break;
        }
        // fallthrough
    case INPUT_DOWN:
        scroll->repeat = 0;
        if (scroll->cursor == CURSOR_MAX) {
            scroll->cursor = OPTION_TEXT_SPEED;
        } else {
            scroll->cursor++;
        }
        scroll->update = TRUE;
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        ConfigPanelScroll_Draw(scroll, TRUE);
        ConfigPanelGraphic_ResetPulse(graphic);
        break;
    case INPUT_TOUCH:
        ConfigPanelUi_GetPoint(ui, POINT_START, &point);
        if (point.y >= ROWS_TOP && point.y <= ROWS_BOTTOM) {
            scroll->cursor = ConfigPanelScroll_GetTouchedRow(scroll, &point);
            ConfigPanelScroll_TouchItems(scroll, &point);
            ConfigPanelScroll_Draw(scroll, FALSE);
            ConfigPanelGraphic_ResetPulse(graphic);
            scroll->update = TRUE;
            if (!GCTX_HIDIsUsingTouch()) {
                GCTX_HIDSetUsingTouch(TRUE);
            }
        }
        break;
    case INPUT_RIGHT:
        if (scroll->cursor < OPTION_COUNT) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            ConfigPanelScroll_Step(scroll, 1);
            ConfigPanelScroll_Draw(scroll, TRUE);
            ConfigPanelGraphic_ResetPulse(graphic);
        } else if (scroll->cursor == CURSOR_CONFIRM) {
            scroll->cursor++;
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            scroll->cursor = MATH_CLAMP(scroll->cursor, 0, CURSOR_MAX);
        }
        break;
    case INPUT_LEFT:
        if (scroll->cursor < OPTION_COUNT) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            ConfigPanelScroll_Step(scroll, -1);
            ConfigPanelScroll_Draw(scroll, TRUE);
            ConfigPanelGraphic_ResetPulse(graphic);
        } else if (scroll->cursor == CURSOR_QUIT) {
            scroll->cursor--;
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            scroll->cursor = MATH_CLAMP(scroll->cursor, 0, CURSOR_MAX);
        }
        break;
    case INPUT_X:
        scroll->cursor = MATH_CLAMP(scroll->cursor, 0, CURSOR_MAX);
        break;
    case INPUT_Y:
        scroll->cursor = MATH_CLAMP(scroll->cursor, 0, CURSOR_MAX);
        ConfigPanelScroll_Draw(scroll, TRUE);
        break;
    case INPUT_DECIDE:
    case INPUT_CANCEL:
        ConfigPanelScroll_Draw(scroll, FALSE);
        break;
    }

    // A new text speed shows in the explanation
    switch (ConfigPanelOptions_PopChanged(&scroll->options)) {
    case ITEM_TEXT_SPEED_0:
    case ITEM_TEXT_SPEED_1:
    case ITEM_TEXT_SPEED_2:
        scroll->update = TRUE;
        break;
    }

    if (scroll->update) {
        if (scroll->cursor >= 0 && scroll->cursor < OPTION_COUNT) {
            BOOL stream;
            s32 wait;

            if (scroll->cursor == OPTION_TEXT_SPEED) {
                stream = TRUE;
                wait = ConfigPanelOptions_GetTextWait(&scroll->options);
            } else {
                stream = FALSE;
                wait = 0;
            }
            GFL_BGSystemSetBGEnabled(BG_MESSAGE, TRUE);
            ConfigPanelMessage_Print(msg, sConfigPanelOptions[scroll->cursor].messageId, wait, stream);
        } else {
            GFL_BGSystemSetBGEnabled(BG_MESSAGE, FALSE);
        }
        scroll->update = FALSE;
    }
    ConfigPanelMessage_IsDone(msg);
    ConfigPanelScroll_Tick(scroll);
}

static void ConfigPanelScroll_HideCursor(ConfigPanelScroll *scroll, ConfigPanelGraphic *graphic) {
    ConfigPanelScroll_Draw(scroll, FALSE);
    GFL_BGSystemSetBGEnabled(BG_MESSAGE, FALSE);
    ConfigPanelGraphic_ResetPulse(graphic);
}

static s32 ConfigPanelScroll_GetCursor(ConfigPanelScroll *scroll) {
    return scroll->cursor;
}

static void ConfigPanelScroll_GetOptions(ConfigPanelScroll *scroll, ConfigPanelOptions *options) {
    *options = scroll->options;
}

static void ConfigPanelScroll_Redraw(ConfigPanelScroll *scroll, BOOL unused) {
    ConfigPanelScroll_Draw(scroll, scroll->cursorVisible);
}

static void ConfigPanelScroll_SetSaveBeforeIr(ConfigPanelScroll *scroll, u8 value) {
    scroll->options.values[OPTION_SAVE_BEFORE_IR] = value;
    ConfigPanelScroll_Draw(scroll, scroll->cursorVisible);
}

// Sets the palettes of the rows, the texts and the values' frames for the cursor and the values picked
static void ConfigPanelScroll_Draw(ConfigPanelScroll *scroll, BOOL cursorVisible) {
    int row;
    u32 j;
    int i;

    if (scroll->cursor >= OPTION_COUNT) {
        cursorVisible = FALSE;
    }
    scroll->cursorVisible = cursorVisible;

    row = (GFL_BGSystemGetBGOffsetY(scroll->rowsBg) + 20) / 24;
    GFL_BGSystemSetScriptPaletteNumber(scroll->rowsBg, 0, 0, 32, 32, 5);
    for (j = 0; j < OPTION_COUNT; j++) {
        GFL_BGSystemSetScriptPaletteNumber(scroll->rowsBg, 0, (row + j) * 3 + 2, 32, 3, sConfigPanelRowPalettes[j]);
    }

    for (i = 0; i < ITEM_COUNT; i++) {
        if (scroll->cursor == sConfigPanelItems[i].option && cursorVisible) {
            if (ConfigPanelOptions_IsSet(&scroll->options, i)) {
                GFL_BGSystemSetScriptPaletteNumber(scroll->textBg, sConfigPanelLabels[i].x, sConfigPanelLabels[i].y,
                                                   sConfigPanelLabels[i].width, sConfigPanelLabels[i].height,
                                                   PALETTE_CURSOR);
            } else {
                GFL_BGSystemSetScriptPaletteNumber(scroll->textBg, sConfigPanelLabels[i].x, sConfigPanelLabels[i].y,
                                                   sConfigPanelLabels[i].width, sConfigPanelLabels[i].height,
                                                   PALETTE_VALUE_UNSET_CURSOR);
            }
        } else {
            if (ConfigPanelOptions_IsSet(&scroll->options, i)) {
                GFL_BGSystemSetScriptPaletteNumber(scroll->textBg, sConfigPanelLabels[i].x, sConfigPanelLabels[i].y,
                                                   sConfigPanelLabels[i].width, sConfigPanelLabels[i].height,
                                                   PALETTE_TEXT_NORMAL);
            } else {
                GFL_BGSystemSetScriptPaletteNumber(scroll->textBg, sConfigPanelLabels[i].x, sConfigPanelLabels[i].y,
                                                   sConfigPanelLabels[i].width, sConfigPanelLabels[i].height,
                                                   PALETTE_VALUE_UNSET);
            }
        }
    }
    for (i = WINDOW_OPTION; i < LABEL_COUNT; i++) {
        if (i - WINDOW_OPTION == scroll->cursor && cursorVisible) {
            GFL_BGSystemSetScriptPaletteNumber(scroll->textBg, sConfigPanelLabels[i].x, sConfigPanelLabels[i].y,
                                               sConfigPanelLabels[i].width, sConfigPanelLabels[i].height,
                                               PALETTE_CURSOR);
        } else {
            GFL_BGSystemSetScriptPaletteNumber(scroll->textBg, sConfigPanelLabels[i].x, sConfigPanelLabels[i].y,
                                               sConfigPanelLabels[i].width, sConfigPanelLabels[i].height,
                                               PALETTE_TEXT_NORMAL);
        }
    }
    if (cursorVisible) {
        GFL_BGSystemSetScriptPaletteNumber(scroll->rowsBg, 0, scroll->cursor * 3 + 2, 32, 3, PALETTE_CURSOR);
    }
    GFL_BGSystemQueueScriptLoad(scroll->rowsBg);
    GFL_BGSystemQueueScriptLoad(scroll->textBg);

    for (i = 0; i < ITEM_COUNT; i++) {
        if (scroll->cursor == sConfigPanelItems[i].option && cursorVisible) {
            if (ConfigPanelOptions_IsSet(&scroll->options, i)) {
                CellActor_ChangeSequence(scroll->actors[i], FRAME_ANIM_SET_CURSOR);
            } else {
                CellActor_ChangeSequence(scroll->actors[i], FRAME_ANIM_UNSET_CURSOR);
            }
        } else {
            if (ConfigPanelOptions_IsSet(&scroll->options, i)) {
                CellActor_ChangeSequence(scroll->actors[i], FRAME_ANIM_SET);
            } else {
                CellActor_ChangeSequence(scroll->actors[i], FRAME_ANIM_UNSET);
            }
        }
    }
}

// Scrolls the rows by dy, within min and max, and moves the values' frames with them
static void ConfigPanelScroll_Move(ConfigPanelScroll *scroll, int dy, int min, int max) {
    int i;
    CellActorPosition pos;
    int y = GFL_BGSystemGetBGOffsetY(scroll->rowsBg);

    y += dy;
    y = MATH_CLAMP(y, min, max);
    GFL_BGSystemMoveBGRequest(scroll->textBg, BG_MOVE_SET_Y, y + 20);
    GFL_BGSystemMoveBGRequest(scroll->rowsBg, BG_MOVE_SET_Y, y);

    scroll->y -= dy;
    scroll->y = MATH_CLAMP(scroll->y, 16 - max, 16 - min);
    for (i = 0; i < ITEM_COUNT; i++) {
        pos.x = sConfigPanelItems[i].x;
        pos.y = scroll->y + sConfigPanelItems[i].y;
        CellActor_SetSurfacePosition(scroll->actors[i], &pos, CELL_ACTOR_SURFACE_MAIN);
    }
}

// Picks the value at a point of the touch screen
static void ConfigPanelScroll_TouchItems(ConfigPanelScroll *scroll, const ConfigPanelPoint *point) {
    int i;
    ConfigPanelRect rect;

    for (i = 0; i < ITEM_COUNT; i++) {
        rect.top = scroll->y + sConfigPanelItems[i].hitY;
        rect.left = sConfigPanelItems[i].hitX;
        rect.bottom = rect.top + sConfigPanelItems[i].hitHeight;
        rect.right = rect.left + sConfigPanelItems[i].hitWidth;
        if (rect.top >= ROWS_TOP && rect.top <= ROWS_BOTTOM && rect.bottom >= ROWS_TOP && rect.bottom <= ROWS_BOTTOM &&
            ConfigPanel_IsInRect(&rect, point)) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            ConfigPanelOptions_SetItem(&scroll->options, i);
            ConfigPanelScroll_ApplySound(scroll, scroll->options.values[OPTION_SOUND], FALSE);
            return;
        }
    }
}

// Switches the sound output while the cursor is on the option, so the change is heard, or always when forced
static void ConfigPanelScroll_ApplySound(ConfigPanelScroll *scroll, s8 sound, BOOL force) {
    if (scroll->cursor == OPTION_SOUND || force == TRUE) {
        if (sound == CONFIG_SOUND_STEREO) {
            GFL_SoundSetStereo(TRUE);
        } else {
            GFL_SoundSetStereo(FALSE);
        }
    }
}

static void ConfigPanelScroll_Step(ConfigPanelScroll *scroll, int dir) {
    if (scroll->cursor < OPTION_COUNT) {
        ConfigPanelOptions_Step(&scroll->options, scroll->cursor, dir);
        ConfigPanelScroll_ApplySound(scroll, scroll->options.values[scroll->cursor], FALSE);
    }
}

// The row at a point of the touch screen, or the cursor when it is on none
static s32 ConfigPanelScroll_GetTouchedRow(ConfigPanelScroll *scroll, const ConfigPanelPoint *point) {
    int y = GFL_BGSystemGetBGOffsetY(scroll->rowsBg);
    u32 row = (y + point->y - 16) / 24;

    if (row >= OPTION_COUNT) {
        row = scroll->cursor;
    }
    return row;
}

static void ConfigPanelScroll_Tick(ConfigPanelScroll *scroll) {
    scroll->unk3C *= 2;
}

static void ConfigPanelConfirm_Init(ConfigPanelConfirm *confirm, BmpWindow *window, Font *font,
                                    MessageData *messageData, TCBExManager *tcbManager, AppTaskMenuResource *res,
                                    PrintQueue *queue, u16 heapId) {
    int i;

    MI_CpuFill8(confirm, 0, sizeof(ConfigPanelConfirm));
    confirm->result = CONFIRM_NONE;
    confirm->res = res;
    ConfigPanelMessage_Init(&confirm->msg, window, font, messageData, tcbManager, queue, heapId);
    for (i = 0; i < 2; i++) {
        confirm->items[i].str = GFL_MessageDataLoadStringBufferNew(messageData, ConfigPanel_Text_Yes + i);
        confirm->items[i].color = PRINT_COLOR(14, 15, 3);
        confirm->items[i].type = 0;
    }
    confirm->init.heapId = heapId;
    confirm->init.itemCount = 2;
    confirm->init.items = confirm->items;
    confirm->init.positionType = APP_TASKMENU_POSITION_BOTTOM_RIGHT;
    confirm->init.x = 32;
    confirm->init.y = 12;
    confirm->init.width = 13;
    confirm->init.height = 3;
}

static void ConfigPanelConfirm_Exit(ConfigPanelConfirm *confirm) {
    int i;

    for (i = 0; i < 2; i++) {
        GFL_StringBufFree(confirm->items[i].str);
    }
    ConfigPanelMessage_Exit(&confirm->msg);
    MI_CpuFill8(confirm, 0, sizeof(ConfigPanelConfirm));
}

static void ConfigPanelConfirm_Main(ConfigPanelConfirm *confirm) {
    switch (confirm->state) {
    case CONFIRM_WINDOW_WAIT_MESSAGE:
        if (ConfigPanelMessage_IsDone(&confirm->msg)) {
            confirm->state = CONFIRM_WINDOW_CREATE_MENU;
        }
        break;
    case CONFIRM_WINDOW_CREATE_MENU:
        confirm->menu = AppTaskMenu_Create(&confirm->init, confirm->res);
        confirm->state = CONFIRM_WINDOW_WAIT_CHOICE;
        break;
    case CONFIRM_WINDOW_WAIT_CHOICE:
        AppTaskMenu_Update(confirm->menu);
        if (AppTaskMenu_IsFlashFinished(confirm->menu)) {
            confirm->result = AppTaskMenu_GetCursorPosition(confirm->menu) + 1;
            confirm->state = CONFIRM_WINDOW_DONE;
            AppTaskMenu_Free(confirm->menu);
        }
        break;
    }
}

// Asks whether to make the changes
static void ConfigPanelConfirm_Start(ConfigPanelConfirm *confirm, s32 wait) {
    G2x_SetBlendBrightness_(
        REG_BLDCNT_ADDR,
        GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2 | GX_BLEND_PLANEMASK_OBJ, 8);
    GFL_BGSystemSetBGEnabled(BG_CONFIRM, TRUE);
    ConfigPanelMessage_Print(&confirm->msg, ConfigPanel_Text_WouldLikeMakeThese, wait, FALSE);
}

static u32 ConfigPanelConfirm_GetResult(ConfigPanelConfirm *confirm) {
    return confirm->result;
}

// Prints a message of the script's text over the faded screen
static void ConfigPanelConfirm_PrintScriptMessage(ConfigPanelConfirm *confirm, u32 messageId, s32 wait) {
    MessageData *messageData;

    G2x_SetBlendBrightness_(
        REG_BLDCNT_ADDR,
        GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2 | GX_BLEND_PLANEMASK_OBJ, 8);
    GFL_BGSystemSetBGEnabled(BG_CONFIRM, TRUE);
    messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SCRIPT_MESSAGE, SCRIPT_TEXT_GLOBAL_COMMON,
                                            HEAPID_CONFIG_PANEL | HEAPID_TAIL_BIT);
    ConfigPanelMessage_PrintFrom(&confirm->msg, messageData, messageId, wait, TRUE);
    GFL_MessageDataFree(messageData);
}

static void ConfigPanelConfirm_PrintMessage(ConfigPanelConfirm *confirm, u32 messageId, s32 wait) {
    G2x_SetBlendBrightness_(
        REG_BLDCNT_ADDR,
        GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2 | GX_BLEND_PLANEMASK_OBJ, 8);
    GFL_BGSystemSetBGEnabled(BG_CONFIRM, TRUE);
    ConfigPanelMessage_Print(&confirm->msg, messageId, wait, TRUE);
}

static BOOL ConfigPanelConfirm_IsMessageDone(ConfigPanelConfirm *confirm) {
    if (ConfigPanelMessage_IsDone(&confirm->msg)) {
        G2_BlendNone();
        GFL_BGSystemSetBGEnabled(BG_CONFIRM, FALSE);
        return TRUE;
    }
    return FALSE;
}

static void ConfigPanelOptions_Init(ConfigPanelOptions *options, Config *config) {
    MI_CpuFill8(options, 0, sizeof(ConfigPanelOptions));
    options->changed = ITEM_COUNT;
    options->config = config;
    options->values[OPTION_TEXT_SPEED] = Config_GetTextSpeed(config);
    options->values[OPTION_BATTLE_SCENE] = Config_GetBattleScene(config);
    options->values[OPTION_BATTLE_STYLE] = Config_GetBattleStyle(config);
    options->values[OPTION_SOUND] = getSoundFlags(config);
    options->values[OPTION_SAVE_BEFORE_IR] = Config_GetSaveBeforeIR(config);
}

static void ConfigPanelOptions_Exit(ConfigPanelOptions *options) {
    MI_CpuFill8(options, 0, sizeof(ConfigPanelOptions));
}

// Writes the options to the save's
static void ConfigPanelOptions_Apply(const ConfigPanelOptions *options) {
    Config_SetTextSpeed(options->config, options->values[OPTION_TEXT_SPEED]);
    Config_SetBattleScene(options->config, options->values[OPTION_BATTLE_SCENE]);
    Config_SetBattleStyle(options->config, options->values[OPTION_BATTLE_STYLE]);
    Config_SetSoundFlags(options->config, options->values[OPTION_SOUND]);
    Config_SetSaveBeforeIR(options->config, options->values[OPTION_SAVE_BEFORE_IR]);
}

static void ConfigPanelOptions_SetItem(ConfigPanelOptions *options, u32 item) {
    if (options->values[sConfigPanelItems[item].option] != sConfigPanelItems[item].value) {
        options->values[sConfigPanelItems[item].option] = sConfigPanelItems[item].value;
        options->changed = item;
        ConfigPanelOptions_Apply(options);
    }
}

// Moves an option to the value before or after its own
static void ConfigPanelOptions_Step(ConfigPanelOptions *options, unsigned int option, int dir) {
    int i;
    int item = -1;
    s8 pos;

    for (i = 0; i < sConfigPanelOptions[option].count; i++) {
        item = sConfigPanelOptions[option].items[i];
        if (sConfigPanelItems[item].value == options->values[option]) {
            break;
        }
    }
    pos = item - sConfigPanelOptions[option].items[0];
    pos = pos + dir;
    pos = MATH_CLAMP(pos, 0, sConfigPanelOptions[option].count - 1);
    item = sConfigPanelOptions[option].items[pos];
    if (options->values[option] != sConfigPanelItems[item].value) {
        options->values[option] = sConfigPanelItems[item].value;
        options->changed = item;
        ConfigPanelOptions_Apply(options);
    }
}

static BOOL ConfigPanelOptions_IsSet(const ConfigPanelOptions *options, u32 item) {
    if (options->values[sConfigPanelItems[item].option] == sConfigPanelItems[item].value) {
        return TRUE;
    }
    return FALSE;
}

// The wait between characters of the text speed, which ConfigPanelOptions_Apply has already written to the save
static s32 ConfigPanelOptions_GetTextWait(const ConfigPanelOptions *options) {
    return TextSpeed_GetCurrentWait();
}

static u32 ConfigPanelOptions_PopChanged(ConfigPanelOptions *options) {
    u32 changed = options->changed;

    options->changed = ITEM_COUNT;
    return changed;
}

static BOOL ConfigPanelOptions_Equals(const ConfigPanelOptions *a, const ConfigPanelOptions *b) {
    if (GFL_STD_MemCmp(a, b, OPTION_COUNT) == 0) {
        return TRUE;
    }
    return FALSE;
}

static void ConfigPanelSequence_Init(ConfigPanelSequence *seq, void *data, ConfigPanelSequenceFunction func) {
    MI_CpuFill8(seq, 0, sizeof(ConfigPanelSequence));
    seq->data = data;
    ConfigPanelSequence_SetNext(seq, func);
}

static void ConfigPanelSequence_Exit(ConfigPanelSequence *seq) {
    MI_CpuFill8(seq, 0, sizeof(ConfigPanelSequence));
}

static void ConfigPanelSequence_Main(ConfigPanelSequence *seq) {
    if (!seq->ended) {
        seq->func(seq, &seq->state, seq->data);
    }
}

static BOOL ConfigPanelSequence_IsEnded(ConfigPanelSequence *seq) {
    return seq->ended;
}

static void ConfigPanelSequence_SetNext(ConfigPanelSequence *seq, ConfigPanelSequenceFunction func) {
    seq->func = func;
    seq->state = 0;
}

static void ConfigPanelSequence_End(ConfigPanelSequence *seq) {
    seq->ended = TRUE;
}

static void ConfigPanelSequence_FadeIn(ConfigPanelSequence *seq, u32 *state, void *data) {
    switch (*state) {
    case FADE_STEP_START:
        GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 0, 0);
        *state = FADE_STEP_WAIT;
        break;
    case FADE_STEP_WAIT:
        if (!GFL_FadeIsRunning()) {
            *state = FADE_STEP_DONE;
        }
        break;
    case FADE_STEP_DONE:
        ConfigPanelSequence_SetNext(seq, ConfigPanelSequence_Input);
        break;
    }
}

static void ConfigPanelSequence_FadeOut(ConfigPanelSequence *seq, u32 *state, void *data) {
    switch (*state) {
    case FADE_STEP_START:
        GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 0, 16, 0);
        *state = FADE_STEP_WAIT;
        break;
    case FADE_STEP_WAIT:
        if (!GFL_FadeIsRunning()) {
            *state = FADE_STEP_DONE;
        }
        break;
    case FADE_STEP_DONE:
        ConfigPanelSequence_End(seq);
        break;
    }
}

static void ConfigPanelSequence_Input(ConfigPanelSequence *seq, u32 *state, void *data) {
    ConfigPanelWork *work = data;
    s32 button;

    if (!PrintQueue_IsEmpty(work->queue)) {
        return;
    }

    switch (*state) {
    case INPUT_STEP_MAIN:
        ConfigPanelUi_Main(&work->ui);
        if (!ConfigPanelAppBar_GetDecided(&work->appBar, NULL)) {
            ConfigPanelScroll_Main(&work->scroll, &work->ui, &work->msg, &work->graphic, &work->appBar);
        }
        ConfigPanelAppBar_Main(&work->appBar, &work->ui, &work->scroll);
        if (ConfigPanelAppBar_IsTouched(&work->appBar)) {
            ConfigPanelScroll_HideCursor(&work->scroll, &work->graphic);
        }

        if (ConfigPanelAppBar_GetDecided(&work->appBar, &button)) {
            switch (button) {
            case BUTTON_CONFIRM:
                if (ConfigPanelAppBar_IsFlashFinished(&work->appBar)) {
                    ConfigPanelSequence_SetNext(seq, ConfigPanelSequence_Save);
                }
                break;
            case BUTTON_CLOSE: {
                ConfigPanelOptions options;

                work->param->result = TRUE;
                ConfigPanelScroll_GetOptions(&work->scroll, &options);
                if (ConfigPanelOptions_Equals(&work->saved, &options)) {
                    ConfigPanelSequence_SetNext(seq, ConfigPanelSequence_Quit);
                } else {
                    ConfigPanelAppBar_ResetButtons(&work->appBar);
                    ConfigPanelSequence_SetNext(seq, ConfigPanelSequence_Confirm);
                }
                break;
            }
            case BUTTON_QUIT:
                if (ConfigPanelAppBar_IsFlashFinished(&work->appBar)) {
                    ConfigPanelOptions options;

                    ConfigPanelScroll_GetOptions(&work->scroll, &options);
                    if (ConfigPanelOptions_Equals(&work->saved, &options)) {
                        ConfigPanelSequence_SetNext(seq, ConfigPanelSequence_Quit);
                    } else {
                        ConfigPanelAppBar_ResetButtons(&work->appBar);
                        ConfigPanelSequence_SetNext(seq, ConfigPanelSequence_Confirm);
                    }
                }
                break;
            }
        }

        // The save of another game can't be overwritten, so there is nothing to save before infrared
        {
            BOOL otherSave =
                SaveControl_IsNewGameOverSave(GameData_GetSaveControl(GSYS_GetGameData(work->param->gsys)));
            ConfigPanelOptions options;

            ConfigPanelScroll_GetOptions(&work->scroll, &options);
            if (options.values[OPTION_SAVE_BEFORE_IR] == CONFIG_SAVE_BEFORE_IR_NO_SAVE && otherSave) {
                *state = INPUT_STEP_PRINT_HAVE_SAVED;
            }
        }
        break;
    case INPUT_STEP_PRINT_HAVE_SAVED: {
        ConfigPanelOptions options;

        ConfigPanelScroll_GetOptions(&work->scroll, &options);
        ConfigPanelConfirm_PrintMessage(&work->confirm, ConfigPanel_Text_HaveSavedDataAlready,
                                        ConfigPanelOptions_GetTextWait(&options));
        ConfigPanelScroll_SetSaveBeforeIr(&work->scroll, CONFIG_SAVE_BEFORE_IR_SAVE);
        *state = INPUT_STEP_WAIT_MESSAGE;
        break;
    }
    case INPUT_STEP_PRINT_WIRELESS_OFF: {
        ConfigPanelOptions options;

        ConfigPanelScroll_GetOptions(&work->scroll, &options);
        ConfigPanelConfirm_PrintScriptMessage(&work->confirm, GlobalCommon_Text_WirelessCommunicationsTurnedOff,
                                              ConfigPanelOptions_GetTextWait(&options));
        ConfigPanelScroll_Redraw(&work->scroll, FALSE);
        *state = INPUT_STEP_WAIT_MESSAGE;
        break;
    }
    case INPUT_STEP_PRINT_WIRELESS_OFF_2: {
        ConfigPanelOptions options;

        ConfigPanelScroll_GetOptions(&work->scroll, &options);
        ConfigPanelConfirm_PrintScriptMessage(&work->confirm, GlobalCommon_Text_WirelessCommunicationsTurnedOff,
                                              ConfigPanelOptions_GetTextWait(&options));
        ConfigPanelScroll_Redraw(&work->scroll, FALSE);
        *state = INPUT_STEP_WAIT_MESSAGE;
        break;
    }
    case INPUT_STEP_PRINT_EMPTY: {
        ConfigPanelOptions options;

        ConfigPanelScroll_GetOptions(&work->scroll, &options);
        ConfigPanelConfirm_PrintMessage(&work->confirm, ConfigPanel_Text_Empty_8,
                                        ConfigPanelOptions_GetTextWait(&options));
        ConfigPanelScroll_Redraw(&work->scroll, TRUE);
        *state = INPUT_STEP_WAIT_MESSAGE;
        break;
    }
    case INPUT_STEP_WAIT_MESSAGE:
        if (ConfigPanelConfirm_IsMessageDone(&work->confirm)) {
            *state = INPUT_STEP_MAIN;
        }
        break;
    }
}

// Asks whether to make the changes, then saves them or quits
static void ConfigPanelSequence_Confirm(ConfigPanelSequence *seq, u32 *state, void *data) {
    ConfigPanelWork *work = data;

    switch (*state) {
    case CONFIRM_STEP_ASK: {
        ConfigPanelOptions options;

        ConfigPanelScroll_GetOptions(&work->scroll, &options);
        ConfigPanelConfirm_Start(&work->confirm, ConfigPanelOptions_GetTextWait(&options));
        GFL_BGSystemSetBGEnabled(BG_MESSAGE, FALSE);
        *state = CONFIRM_STEP_WAIT_ANSWER;
        break;
    }
    case CONFIRM_STEP_WAIT_ANSWER:
        switch (ConfigPanelConfirm_GetResult(&work->confirm)) {
        case CONFIRM_YES:
            *state = CONFIRM_STEP_SAVE;
            break;
        case CONFIRM_COUNT:
            *state = CONFIRM_STEP_QUIT;
            break;
        }
        break;
    case CONFIRM_STEP_SAVE:
        ConfigPanelSequence_SetNext(seq, ConfigPanelSequence_Save);
        break;
    case CONFIRM_STEP_QUIT:
        ConfigPanelSequence_SetNext(seq, ConfigPanelSequence_Quit);
        break;
    }
    ConfigPanelConfirm_Main(&work->confirm);
}

// Puts the options back as they were
static void ConfigPanelSequence_Quit(ConfigPanelSequence *seq, u32 *state, void *data) {
    ConfigPanelWork *work = data;

    ConfigPanelOptions_Apply(&work->saved);
    ConfigPanelScroll_ApplySound(&work->scroll, work->saved.values[OPTION_SOUND], TRUE);
    ConfigPanelSequence_SetNext(seq, ConfigPanelSequence_FadeOut);
}

static void ConfigPanelSequence_Save(ConfigPanelSequence *seq, u32 *state, void *data) {
    ConfigPanelWork *work = data;
    ConfigPanelOptions options;

    ConfigPanelScroll_GetOptions(&work->scroll, &options);
    ConfigPanelOptions_Apply(&options);
    GFL_SoundSEPlay(SEQ_SE_SAVE);
    ConfigPanelSequence_SetNext(seq, ConfigPanelSequence_FadeOut);
}

static BOOL ConfigPanel_IsInRect(const ConfigPanelRect *rect, const ConfigPanelPoint *point) {
    return ((u32)(point->x - rect->left) <= (u32)(rect->right - rect->left)) &
           ((u32)(point->y - rect->top) <= (u32)(rect->bottom - rect->top));
}
