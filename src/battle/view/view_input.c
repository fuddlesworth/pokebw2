// The ROM names this file btlv_input.c.
// The battle's lower screen. The name is the ROM's string, from GFL_HeapAllocate's asserts. The names are ours; swan
// has none for this file

#include "battle/view/view_input.h"
#include "types.h"
#include "battle/battle_main.h"
#include "battle/battle_pokemon_param.h"
#include "battle/view/view_core.h"
#include "battle/view/view_finger_cursor.h"
#include "battle/view/view_gauge.h"
#include "battle/view/view_lower_screen.h"
#include "battle/view/view_multi_cell_sprite.h"
#include "constants/arc.h"
#include "constants/battle.h"
#include "constants/battle_view_effects.h"
#include "constants/moves.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/gfl_random.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_fade.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "move_effect/move_effect_battle_view_effect.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "pml/pml_move_tool.h"
#include "pml/pml_pokemon_party.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_info_window.h"
#include "system/ui/ui_palette_anim.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"
#include "text/system/battle_view_input.h"

// Slots of the input task registry; when full it replaces its first task.
#define INPUT_TASK_CAPACITY 8

// An actor slot; the second word is never touched
typedef struct {
    CellActor *actor;
    u32 padding4; // 0x04  never touched
} BattleViewInputActor;

// The lower screen's work, 0x36c bytes
struct BattleViewInput {
    TCBManager *tcbManager;                              // 0x000
    void *tcbManagerBuf;                                 // 0x004
    TCB *tasks[INPUT_TASK_CAPACITY];                     // 0x008
    void (*taskEndFuncs[INPUT_TASK_CAPACITY])(TCB *tcb); // 0x028
    ArcTool *arc;                                        // 0x048  archive 11
    GameData *gameData;                                  // 0x04c
    u32 rule;                                            // 0x050  BTL_STYLE_*
    u32 battleType;                                      // 0x054  BTL_TYPE_*
    u32 screen;                                          // 0x058  0..7
    MessageData *messageData;                            // 0x05c
    BattleViewFingerCursor *fingerCursor;                // 0x060
    PaletteFade *paletteFade;                            // 0x064
    // 0x068
    u32 busy : 1;           // bit 0: a screen change runs
    u32 subTaskCount : 3;   // bits 1-3: running sub tasks
    u32 laterPokemon : 1;   // bit 4: not the first mon to choose this turn
    u32 cursor : 4;         // bits 5-8: current button
    u32 previousCursor : 4; // bits 9-12: initialised to 0xf
    u32 cursorRefresh : 1;  // bit 13
    u32 secondRow : 1;      // bit 14
    u32 fadeMode : 2;       // bits 15-16
    u32 unused6817 : 2;     // bits 17-18: cleared with pokemonSlot, never read
    u32 pokemonSlot : 2;    // bits 19-20: index into mons[] and moveUsable[]
    u32 padding6821 : 2;    // bits 21-22: never touched
    u32 fingerSequence : 4; // bits 23-26: the finger cursor demonstration's step
    u32 fingerCount : 4;    // bits 27-30
    u32 inputLocked : 1;    // bit 31
    // 0x06c
    u32 canCancel : 1;                                // bit 0
    u32 selectionLocked : 1;                          // bit 1
    u32 targetRange : 8;                              // bits 2-9: the move's range, the column of ov169's target tables
    u32 padding6c10 : 8;                              // bits 10-17: never touched
    u32 noCancel : 1;                                 // bit 18: no cancel sound
    u32 padding6c19 : 13;                             // bits 19-31: never touched
    s32 pressedButton;                                // 0x070  -1 none; | 0x8000 when L is held
    BattleViewInputPokemonEntry pokemonEntries[2][6]; // 0x074
    u32 chars;                                        // 0x104
    u32 palette;                                      // 0x108
    u32 cellAnims;                                    // 0x10c
    u32 chars2;                                       // 0x110
    u32 cellAnims2;                                   // 0x114
    CellActorUnit *pokemonUnit;                       // 0x118
    BattleViewInputActor pokemonActors[2][6];         // 0x11c
    CellActorUnit *cursorUnit;                        // 0x17c
    BattleViewInputActor cursorActors[6];             // 0x180
    u32 iconChars[3];                                 // 0x1b0
    u32 iconPalette;                                  // 0x1bc
    u32 iconCellAnims;                                // 0x1c0
    CellActorUnit *iconUnit;                          // 0x1c4
    BattleViewInputActor iconActors[3];               // 0x1c8
    u32 moveChars[4];                                 // 0x1e0
    u32 movePalette;                                  // 0x1f0
    u32 moveCellAnims;                                // 0x1f4
    CellActorUnit *moveUnit;                          // 0x1f8
    CellActor *moveActors[4];                         // 0x1fc
    CellActorUnit *ballSlideUnit;                     // 0x20c
    CellActor *ballSlideActors[2];                    // 0x210
    CellActorUnit *struggleUnit;                      // 0x218
    CellActor *struggleActor;                         // 0x21c
    BOOL noUsableMove;                                // 0x220
    u32 typePalette;                                  // 0x224
    u32 typeCellAnims;                                // 0x228
    CellActorUnit *typeUnit;                          // 0x22c
    CellActor *typeActors[22];                        // 0x230
    BOOL typeLoaded;                                  // 0x288
    u8 *typePaletteBuf;                               // 0x28c  0x180 bytes
    u8 *typePaletteBuf2;                              // 0x290  0x1e0 bytes
    s32 typeAnimCounter;                              // 0x294  the position in the animation's palette list
    s32 typeAnimFrame;                                // 0x298  frames since the last palette, 0 to 4
    s32 typeAnimIndex;                                // 0x29c
    s32 typeAnimRepeat;                               // 0x2a0
    BOOL typePaletteLoaded;                           // 0x2a4
    Font *font;                                       // 0x2a8
    BmpWindow *messageWindow;                         // 0x2ac
    GFLBitmap *messageBitmap;                         // 0x2b0
    BmpWindow *subWindow;                             // 0x2b4
    GFLBitmap *subBitmap;                             // 0x2b8
    TCB *coreTask;                                    // 0x2bc
    BOOL inBattle;                                    // 0x2c0
    HeapID heapId;                                    // 0x2c4
    u8 lastCursor[3][8];                              // 0x2c6  [pokemonIndex][screen]
    u8 buttonEnabled[8];                              // 0x2de
    u8 moveExists[4];                                 // 0x2e6
    u16 lastMove[3];                                  // 0x2ea  [pokemonIndex]
    u16 moves[4];                                     // 0x2f0
    u8 *keyCursorFlag;                                // 0x2f8
    u32 pokemonPosition;                              // 0x2fc
    s32 pokemonIndex;                                 // 0x300
    BOOL noMoveInfo;                                  // 0x304  the move screen's parameter
    u16 savedPalette[16];                             // 0x308
    u8 multiMode;                                     // 0x328  GetMultiMode's
    u8 studioMode;                                    // 0x329  BTL_STUDIO_MODE_*: Pokéstar Studios have their own files
    u8 typeCount;                                     // 0x32a
    u32 typeMask;                                     // 0x32c
    BattleMon *mons[3];                               // 0x330
    BOOL moveUsable[3][4];                            // 0x33c
}; // 0x36c

#define BATTLE_VIEW_INPUT_TYPE_COUNT 22

// Archive 11's palette of the lower screen's BGs
#ifdef BLACK2
#define BATTLE_VIEW_INPUT_BG_PALETTE_FILE 0x168
#else
#define BATTLE_VIEW_INPUT_BG_PALETTE_FILE 0x167
#endif

// The work of a screen task, 0x24 bytes; the fields past seq are set by the task's starter
typedef struct {
    BattleViewInput *work;
    s32 seq;
    u32 pos;     // the battle position
    u32 mapFile; // the BG 4 map of the screen, BattleViewInput_ChooseButtonMap's or BattleViewInput_DrawTargetPanels's
    s32 x;       // the recorder's BG 4 scroll
    s32 y;
    s32 wait;
    StringBuf *stringBuffer; // the recorder's message
    u32 previousScreen;      // other to standby
} BattleViewInputScreenTask;

// The work of a task that needs at most one value
typedef struct {
    BattleViewInput *work;
    int value;
} BattleViewInputSimpleTask;

// The work of a task that needs only the lower screen's work
typedef struct {
    BattleViewInput *work;
} BattleViewInputWorkTask;

typedef struct {
    BattleViewInput *work;
    fx32 scale;
    fx32 target;
    fx32 step;
    int y;
} BattleViewInputBallScale;

typedef struct {
    BattleViewInput *work;
    int state;
    int x;
    int y;
    int step;
    int count;
} BattleViewInputButtonRise;

typedef struct {
    BattleViewInput *work;
    int step;
    int dir;
    int wait;
} BattleViewInputFieldFrames;

typedef struct {
    BattleViewInput *work;
    CellActorUnit *unit;
    CellActor *actors[6];
} BattleViewInputTileAnim;

typedef struct {
    BattleViewInput *work;
    int dir;
} BattleViewInputActorSlide;

typedef struct {
    BattleViewInput *work;
    int bg;
    int x;
    int y;
    int bg4;
    int bg5;
    int bg6;
    int bg7;
} BattleViewInputSetLayers;

// The press flash's task
typedef struct {
    BattleViewInput *work;
    s32 seq;
    u32 rows;
    BOOL objOnly; // flashes the OBJ palette, for Struggle
} BattleViewInputFlashWork;

// A BG to create, with its mode
typedef struct {
    BGSetup setup;
    u32 mode;
} BattleViewInputBGSetup;

typedef struct {
    u8 x;
    u8 y;
    u8 palette;
    u8 pad;
} BattleViewInputTypeIconPosition;

// An animation of the type icons' palettes: how many palettes it shows and how often it repeats at most
typedef struct {
    s16 frames;
    s16 repeatMax;
} BattleViewInputTypeAnim;

typedef struct {
    int x;
    int y;
} BattleViewInputScroll;

typedef struct {
    CellActorPosition pos[6];
    u32 sequences[2];
} BattleViewInputTileSet;

// MWCC lays out the shared .rodata section by size, and sorts the objects of one size (with a heap sort that is not
// stable) in an order that depends on where each object is declared. The tables below are declared in the order that
// gives the game's layout, which the functions address from the section's base; it is close to the address order.

// Phases of StandbyToCommand.
enum {
    INPUT_COMMAND_OPEN_START = 0,
    INPUT_COMMAND_OPEN_WAIT_ANIMATION = 1,
};

// Phases of StandbyToMoves.
enum {
    INPUT_MOVES_OPEN_START_BALL = 0,
    INPUT_MOVES_OPEN_START_BUTTONS = 1,
    INPUT_MOVES_OPEN_WAIT_TILE_DELAY = 2,
    INPUT_MOVES_OPEN_WAIT_ANIMATION = 3,
};

// Phases of CommandToMoves.
enum {
    INPUT_MOVES_ENTER_START_BUTTONS = 0,
    INPUT_MOVES_ENTER_WAIT_TILE_DELAY = 1,
    INPUT_MOVES_ENTER_WAIT_ANIMATION = 2,
};

// Phases of MovesToCommand.
enum {
    INPUT_COMMAND_RETURN_LOAD_MAPS = 0,
    INPUT_COMMAND_RETURN_SHRINK_TILES = 1,
    INPUT_COMMAND_RETURN_WAIT_BUTTON_DELAY = 2,
    INPUT_COMMAND_RETURN_WAIT_ANIMATION = 3,
};

// Phases of TargetToMoves.
enum {
    INPUT_TARGET_RETURN_LOAD_MAP = 0,
    INPUT_TARGET_RETURN_DRAW_MOVES = 1,
};

// Phases of CommandToStandby.
enum {
    INPUT_COMMAND_CLOSE_CLOSE_BALL = 0,
    INPUT_COMMAND_CLOSE_HIDE_LAYERS = 1,
    INPUT_COMMAND_CLOSE_WAIT_ANIMATION = 2,
};

// Phases of OtherToStandby.
enum {
    INPUT_SCREEN_CLOSE_LOAD_MAPS = 0,
    INPUT_SCREEN_CLOSE_SHRINK_TILES = 1,
    INPUT_SCREEN_CLOSE_WAIT_FRAME_DELAY = 2,
    INPUT_SCREEN_CLOSE_WAIT_FRAMES = 3,
    INPUT_SCREEN_CLOSE_HIDE_LAYERS = 4,
    INPUT_SCREEN_CLOSE_WAIT_BALL = 5,
};

// Phases of YesNo.
enum {
    INPUT_YES_NO_OPEN_OPEN_BALL = 0,
    INPUT_YES_NO_OPEN_WAIT_BALL = 1,
    INPUT_YES_NO_OPEN_WAIT_FRAMES = 2,
};

// Phases of StandbyToMovesSlot.
enum {
    INPUT_SLOT_OPEN_START_BALL = 0,
    INPUT_SLOT_OPEN_START_BUTTONS = 1,
    INPUT_SLOT_OPEN_WAIT_TILE_DELAY = 2,
    INPUT_SLOT_OPEN_WAIT_ANIMATION = 3,
};

// Phases of StandbyToMessage.
enum {
    INPUT_MESSAGE_OPEN_START = 0,
    INPUT_MESSAGE_OPEN_WAIT_ANIMATION = 1,
};

// Phases of RecorderOpen.
enum {
    INPUT_RECORDER_OPEN_START = 0,
    INPUT_RECORDER_OPEN_WAIT_ANIMATION = 1,
};

// Phases of RotationScreen.
enum {
    INPUT_ROTATION_OPEN_START_BUTTONS = 0,
    INPUT_ROTATION_OPEN_WAIT_TILE_DELAY = 1,
    INPUT_ROTATION_OPEN_WAIT_ANIMATION = 2,
};

// Phases of RotationSwitch.
enum {
    INPUT_ROTATION_SWITCH_CLEAR_SCREEN = 0,
    INPUT_ROTATION_SWITCH_DRAW_MOVES = 1,
    INPUT_ROTATION_SWITCH_WAIT_ANIMATION = 2,
};

// Phases of PressFlash.
enum {
    INPUT_PRESS_FLASH_START = 0,
    INPUT_PRESS_FLASH_WAIT_BRIGHT = 1,
    INPUT_PRESS_FLASH_WAIT_RESTORE = 2,
};

// Phases of FingerDemoMain.
enum {
    INPUT_FINGER_DEMO_START = 0,
    INPUT_FINGER_DEMO_WAIT_TOUCH = 1,
};

// Button-rise task: set the initial position, then scroll each frame.
enum {
    INPUT_BUTTON_RISE_POSITION = 0,
    INPUT_BUTTON_RISE_SCROLL = 1,
};

// Tile animation selectors.
enum {
    INPUT_TILE_GROW = 0,
    INPUT_TILE_SHRINK = 1,
};

// The field frames and party icons slide toward the move or command layout.
enum {
    INPUT_SLIDE_TO_MOVES = 0,
    INPUT_SLIDE_TO_COMMAND = 1,
};

// StartSetLayers leaves an enable flag unchanged for this value.
enum {
    INPUT_LAYER_KEEP = 2,
};

// The previous-cursor sentinel and the return-stop list terminator.
#define INPUT_CURSOR_UNSET 15
#define INPUT_RETURN_STOPS_END 255

// The six cursor actors, including a second pair of bottom corners for an extra rectangle.
enum {
    INPUT_CURSOR_TOP_LEFT = 0,
    INPUT_CURSOR_TOP_RIGHT = 1,
    INPUT_CURSOR_BOTTOM_LEFT = 2,
    INPUT_CURSOR_BOTTOM_RIGHT = 3,
    INPUT_CURSOR_EXTRA_BOTTOM_LEFT = 4,
    INPUT_CURSOR_EXTRA_BOTTOM_RIGHT = 5,
};

// The left, right and cancel results used by the recorder keys and touch buttons.
enum {
    INPUT_CHOICE_LEFT = 0,
    INPUT_CHOICE_RIGHT = 1,
    INPUT_CHOICE_CANCEL = 2,
};

// The move screen's slot of each party slot
static const u8 MOVE_SCREEN_SLOTS[3] = { 1, 2, 3 };
// The stops the move screen's key cursor may come back to
static const u8 MOVE_KEY_RETURN_STOPS[3] = { 5, 6, INPUT_RETURN_STOPS_END };
// A palette list of the type icons' animations
static const s16 TYPE_ANIM_PALETTES_2[2] = { 1, 0 };
// The pokemonSlot that rotate buttons 5 and 6 switch to, by slot and button
static const u8 ROTATION_SWITCH_SLOTS[3][2] = { { 2, 1 }, { 0, 3 }, { 3, 0 } };
// Which of the two extra buttons of the move screen each party slot gets
static const u8 ROTATE_BUTTONS_ENABLED[3][2] = { { 1, 1 }, { 1, 0 }, { 0, 1 } };
// The type icons' template, which BattleViewInput_LoadTypeIcons places and gives a priority per icon
static const CellActorSetup TYPE_ICON_SETUP = { 0, 0, 0, 2, 1 };
// The other palette lists of the type icons' animations
static const s16 TYPE_ANIM_PALETTES_1[4] = { 0, 0, 0, 0 };
static const s16 TYPE_ANIM_PALETTES_0[4] = { 1, 2, 1, 0 };
// The template of most actors, all zero: each actor is placed and animated after it is created
static const CellActorSetup ACTOR_SETUP = { 0, 0, 0, 0, 0 };
static const BattleViewInputTypeAnim TYPE_ANIMS[3] = { { 4, 4 }, { 4, 4 }, { 2, 2 } };
// The party icons' heights, by row and direction
static const int PARTY_ICON_SLIDE_Y[2][2] = { { 136, 136 }, { 24, 48 } };
// Where each move tile's type icon goes
static const CellActorPosition MOVE_TYPE_ICON_POSITION[4] = { { 34, 65 }, { 162, 65 }, { 34, 113 }, { 162, 113 } };
static const BGSystemLCDConfig LCD_CONFIG = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_3, GX_BG0_AS_3D };
static const u32 ROTATION_SWITCH_EFFECTS[3][2] = { { BATTLE_VIEW_EFFECT_ROTATION_ZOOM_ROTATE_LEFT,
                                                     BATTLE_VIEW_EFFECT_ROTATION_ZOOM_ROTATE_RIGHT },
                                                   { BATTLE_VIEW_EFFECT_ROTATION_ZOOM_FRONT, 0 },
                                                   { 0, BATTLE_VIEW_EFFECT_ROTATION_ZOOM_FRONT } };
static const s32 MOVE_FLASH_ROWS[7] = { 0x200, 0x400, 0x800, 0x1000, 0x10, 0x4, 0x8 };
static const s32 NO_MOVE_BUTTON_FLAGS[7] = { 0, 0, 0, 0, BATTLE_VIEW_INPUT_FLAG_CANCEL, 0, 0 };
static const s32 NO_MOVE_FLASH_ROWS[7] = { 0, 0, 0, 0, 0x10, 0x4, 0x8 };
static const TouchRect NO_MOVE_TOUCH_RECTS[8] = {
    { 0x38, 0x68, 0x40, 0xc0 }, { 0x38, 0x68, 0x40, 0xc0 }, { 0x38, 0x68, 0x40, 0xc0 }, { 0x38, 0x68, 0x40, 0xc0 },
    { 0x90, 0xc0, 0xb0, 0xff }, { 0x98, 0xc0, 0x00, 0x50 }, { 0x98, 0xc0, 0x50, 0xa0 }, { TOUCH_RECT_END, 0, 0, 0 },
};
// The move screen's buttons, without a usable move and with one
static const BattleViewInputButtonSet NO_MOVE_BUTTONS = { NO_MOVE_TOUCH_RECTS, NO_MOVE_BUTTON_FLAGS,
                                                          NO_MOVE_FLASH_ROWS };
static const s32 MOVE_BUTTON_FLAGS[7] = { 0, 0, 0, 0, BATTLE_VIEW_INPUT_FLAG_CANCEL, 0, 0 };
static const BattleViewInputScroll FIELD_FRAME_SCROLLS[2][2] = { { { 256, 0 }, { 0, 192 } }, { { 256, 0 }, { 0, 0 } } };
// Where each party icon goes, by rule
static const CellActorPosition PARTY_ICON_POSITION[4][3] = {
    { { 128, 112 }, { -1, -1 }, { -1, -1 } },
    { { 104, 112 }, { 152, 112 }, { -1, -1 } },
    { { 88, 112 }, { 128, 112 }, { 168, 112 } },
    { { 104, 112 }, { 152, 112 }, { -1, -1 } },
};
static const TouchRect MOVE_TOUCH_RECTS[8] = {
    { 0x20, 0x50, 0x00, 0x80 }, { 0x20, 0x50, 0x80, 0xff }, { 0x50, 0x80, 0x00, 0x80 }, { 0x50, 0x80, 0x80, 0xff },
    { 0x90, 0xc0, 0xb0, 0xff }, { 0x98, 0xc0, 0x00, 0x50 }, { 0x98, 0xc0, 0x50, 0xa0 }, { TOUCH_RECT_END, 0, 0, 0 },
};
// Where each move tile's name is centered
static const s32 MOVE_NAME_POSITION[4][2] = { { 64, 10 }, { 192, 10 }, { 64, 58 }, { 192, 58 } };
// The tile palette of each move type. The explicit alignment is a guess, from the code of
// BattleViewInput_DrawMoveTiles, the only function that reads the table: MWCC keeps the loop of a function that reads
// an aligned object entered at its test (docs/matching.md). An alignment of 1, 2 or 4 gives the same code and layout,
// and the table's address allows nothing above 4.
static const u32 MOVE_TYPE_TILE_PALETTES[17] ATTRIBUTE_ALIGN(4) = {
    464, 470, 473, 471, 472, 476, 475, 477, 479, 465, 466, 468, 467, 469, 478, 474, 480,
};
static const BattleViewInputButtonSet MOVE_BUTTONS = { MOVE_TOUCH_RECTS, MOVE_BUTTON_FLAGS, MOVE_FLASH_ROWS };
// The scroll of BG 4 for the button rise of each slot
static const BattleViewInputScroll BUTTON_RISE_SCROLLS[4] = { { 256, 448 }, { 256, 192 }, { 0, 192 }, { 0, 448 } };
// The key cursor's stops of the move screen, without a usable move and with one, per slot
static const BattleViewInputKeyStop NO_MOVE_KEY_STOPS_1[6] = {
    { { 0, 0, 0, 0, -1, -1 }, KEY_CURSOR_NONE, -5, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 0, 4 },
    { { 0, 0, 0, 0, -1, -1 }, KEY_CURSOR_NONE, -5, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 0, 4 },
    { { 0, 0, 0, 0, -1, -1 }, KEY_CURSOR_NONE, -5, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 0, 4 },
    { { 0, 0, 0, 0, -1, -1 }, KEY_CURSOR_NONE, -5, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 0, 4 },
    { { 4, 4, 4, 4, -1, -1 }, 0, KEY_CURSOR_NONE, 5, KEY_CURSOR_NONE, 4, 4 },
    { { 5, 5, 5, 5, -1, -1 }, 0, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 4, 5, 4 },
};
static const BattleViewInputKeyStop NO_MOVE_KEY_STOPS_2[6] = {
    { { 0, 0, 0, 0, -1, -1 }, KEY_CURSOR_NONE, -5, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 0, 4 },
    { { 0, 0, 0, 0, -1, -1 }, KEY_CURSOR_NONE, -5, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 0, 4 },
    { { 0, 0, 0, 0, -1, -1 }, KEY_CURSOR_NONE, -5, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 0, 4 },
    { { 0, 0, 0, 0, -1, -1 }, KEY_CURSOR_NONE, -5, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 0, 4 },
    { { 4, 4, 4, 4, -1, -1 }, 0, KEY_CURSOR_NONE, 5, KEY_CURSOR_NONE, 4, 4 },
    { { 6, 6, 6, 6, -1, -1 }, 0, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 4, 6, 4 },
};
static const BattleViewInputKeyStop MOVE_KEY_STOPS_1[6] = {
    { { 0, 0, 0, 0, -1, -1 }, KEY_CURSOR_NONE, 2, KEY_CURSOR_NONE, 1, 0, 4 },
    { { 1, 1, 1, 1, -1, -1 }, KEY_CURSOR_NONE, 3, 0, KEY_CURSOR_NONE, 1, 4 },
    { { 2, 2, 2, 2, -1, -1 }, 0, 5, KEY_CURSOR_NONE, 3, 2, 4 },
    { { 3, 3, 3, 3, -1, -1 }, 1, 4, 2, KEY_CURSOR_NONE, 3, 4 },
    { { 4, 4, 4, 4, -1, -1 }, 3, KEY_CURSOR_NONE, 5, KEY_CURSOR_NONE, 4, 4 },
    { { 5, 5, 5, 5, -1, -1 }, 2, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 4, 5, 4 },
};
static const BattleViewInputKeyStop MOVE_KEY_STOPS_2[6] = {
    { { 0, 0, 0, 0, -1, -1 }, KEY_CURSOR_NONE, 2, KEY_CURSOR_NONE, 1, 0, 4 },
    { { 1, 1, 1, 1, -1, -1 }, KEY_CURSOR_NONE, 3, 0, KEY_CURSOR_NONE, 1, 4 },
    { { 2, 2, 2, 2, -1, -1 }, 0, 5, KEY_CURSOR_NONE, 3, 2, 4 },
    { { 3, 3, 3, 3, -1, -1 }, 1, 4, 2, KEY_CURSOR_NONE, 3, 4 },
    { { 4, 4, 4, 4, -1, -1 }, 3, KEY_CURSOR_NONE, 5, KEY_CURSOR_NONE, 4, 4 },
    { { 6, 6, 6, 6, -1, -1 }, 2, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 4, 6, 4 },
};
static const BattleViewInputKeyStop NO_MOVE_KEY_STOPS_0[7] = {
    { { 0, 0, 0, 0, -1, -1 }, KEY_CURSOR_NONE, -5, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 0, 4 },
    { { 0, 0, 0, 0, -1, -1 }, KEY_CURSOR_NONE, -5, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 0, 4 },
    { { 0, 0, 0, 0, -1, -1 }, KEY_CURSOR_NONE, -5, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 0, 4 },
    { { 0, 0, 0, 0, -1, -1 }, KEY_CURSOR_NONE, -5, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 0, 4 },
    { { 4, 4, 4, 4, -1, -1 }, 0, KEY_CURSOR_NONE, 6, KEY_CURSOR_NONE, 4, 4 },
    { { 5, 5, 5, 5, -1, -1 }, 0, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 6, 5, 4 },
    { { 6, 6, 6, 6, -1, -1 }, 0, KEY_CURSOR_NONE, 5, 4, 6, 4 },
};
// Where each type icon goes, with its palette
static const BattleViewInputTypeIconPosition TYPE_ICON_POSITION[BATTLE_VIEW_INPUT_TYPE_COUNT] = {
    { 0x20, 0x68, 3 }, { 0x50, 0x68, 3 }, { 0x80, 0x68, 3 }, { 0xb0, 0x68, 3 }, { 0xe0, 0x68, 3 }, { 0x08, 0x88, 2 },
    { 0x38, 0x88, 2 }, { 0x68, 0x88, 2 }, { 0x98, 0x88, 2 }, { 0xc8, 0x88, 2 }, { 0xf8, 0x88, 2 }, { 0x20, 0xa8, 1 },
    { 0x50, 0xa8, 1 }, { 0x80, 0xa8, 1 }, { 0xb0, 0xa8, 1 }, { 0xe0, 0xa8, 1 }, { 0x08, 0xc8, 0 }, { 0x38, 0xc8, 0 },
    { 0x68, 0xc8, 0 }, { 0x98, 0xc8, 0 }, { 0xc8, 0xc8, 0 }, { 0xf8, 0xc8, 0 },
};
static const BattleViewInputKeyStop MOVE_KEY_STOPS_0[7] = {
    { { 0, 0, 0, 0, -1, -1 }, KEY_CURSOR_NONE, 2, KEY_CURSOR_NONE, 1, 0, 4 },
    { { 1, 1, 1, 1, -1, -1 }, KEY_CURSOR_NONE, 3, 0, KEY_CURSOR_NONE, 1, 4 },
    { { 2, 2, 2, 2, -1, -1 }, 0, KEY_CURSOR_LAST | 5, KEY_CURSOR_NONE, 3, 2, 4 },
    { { 3, 3, 3, 3, -1, -1 }, 1, 4, 2, KEY_CURSOR_NONE, 3, 4 },
    { { 4, 4, 4, 4, -1, -1 }, 3, KEY_CURSOR_NONE, 6, KEY_CURSOR_NONE, 4, 4 },
    { { 5, 5, 5, 5, -1, -1 }, 2, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 6, 5, 4 },
    { { 6, 6, 6, 6, -1, -1 }, 2, KEY_CURSOR_NONE, 5, 4, 6, 4 },
};
// Where each target panel's name is centered, by rule
static const s32 TARGET_NAME_POSITION[2][6][2] = {
    { { 64, 68 }, { 192, 20 }, { 192, 68 }, { 64, 20 }, { 0, 0 }, { 0, 0 } },
    { { 48, 68 }, { 208, 20 }, { 128, 68 }, { 128, 20 }, { 208, 68 }, { 48, 20 } },
};
// The tiles that grow or shrink, by set
static const BattleViewInputTileSet TILE_SETS[3] = {
    { { { 64, 56 }, { 192, 56 }, { 64, 104 }, { 192, 104 }, { -1, -1 }, { -1, -1 } }, { 8, 9 } },
    { { { 64, 56 }, { 192, 56 }, { 64, 104 }, { 192, 104 }, { 64, 104 }, { 192, 104 } }, { 8, 9 } },
    { { { 64, 56 }, { 192, 56 }, { -1, -1 }, { -1, -1 }, { -1, -1 }, { -1, -1 } }, { 8, 9 } },
};
static const BattleViewInputBGSetup BG_SETUPS[4] = {
    { { 0, 0, 0x2000, 0, BGRES_512x512, GX_BG_COLORMODE_16, 0, 4, 0x8000, 0, 1, 0, 0 }, BGMODE_TEXT },
    { { 0, 0, 0x2000, 0, BGRES_512x512, GX_BG_COLORMODE_16, 4, 4, 0x8000, 0, 1, 0, 0 }, BGMODE_TEXT },
    { { 0, 0, 0x1000, 0, BGRES_512x256, GX_BG_COLORMODE_16, 8, 6, 0x8000, 0, 0, 0, 0 }, BGMODE_TEXT },
    { { 0, 0, 0x2000, 0, BGRES_512x512, GX_BG_COLORMODE_256, 12, 2, 0x8000, 0, 1, 0, 0 }, BGMODE_EXTENDED },
};
// The target screen's BG 4 map, by rule, attacker and move range
static const u32 TARGET_MAPS[2][3][15] = {
    {
        { 418, 415, 414, 411, 416, 410, 412, 413, 409, 413, 409, 410, 412, 413, 418 },
        { 419, 415, 413, 411, 417, 410, 412, 414, 409, 414, 409, 410, 412, 414, 419 },
        { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 },
    },
    {
        { 404, 398, 407, 389, 401, 386, 393, 395, 384, 395, 384, 385, 393, 395, 391 },
        { 403, 397, 406, 388, 400, 385, 393, 394, 384, 394, 384, 385, 393, 394, 403 },
        { 405, 399, 408, 390, 402, 387, 393, 396, 384, 396, 384, 385, 393, 396, 392 },
    },
};
// The key cursor's stops of the move screen of each slot, without a usable move and with one
static const BattleViewInputKeyStop *NO_MOVE_KEY_STOPS[3] = { NO_MOVE_KEY_STOPS_0, NO_MOVE_KEY_STOPS_1,
                                                              NO_MOVE_KEY_STOPS_2 };
// The palette lists of the type icons' animations
static const s16 *TYPE_ANIM_PALETTE_LISTS[3] = { TYPE_ANIM_PALETTES_0, TYPE_ANIM_PALETTES_1, TYPE_ANIM_PALETTES_2 };
static const BattleViewInputKeyStop *MOVE_KEY_STOPS[3] = { MOVE_KEY_STOPS_0, MOVE_KEY_STOPS_1, MOVE_KEY_STOPS_2 };

static BattleViewInput *BattleViewInput_Create(GameData *gameData, u32 rule, u32 battleType, PaletteFade *paletteFade,
                                               Font *font, u8 *keyCursorFlag, u32 lowerScreenState, BOOL inBattle,
                                               u8 multiMode, u32 studioMode, u32 typeCount, u32 typeMask, BOOL noCancel,
                                               HeapID heapId);
static void BattleViewInput_CoreTask(TCB *tcb, void *data);
static void BattleViewInput_InitGraphics(BattleViewInput *work);
static void BattleViewInput_FreeGraphics(BattleViewInput *work);
static void BattleViewInput_CreateBGs(BattleViewInput *work);
static void BattleViewInput_ReleaseBGs(void);
static s32 BattleViewInput_CheckRecorderInput(BattleViewInput *work, const BattleViewInputButtonSet *set, s32 unused);
static s32 BattleViewInput_CheckRecorderCancel(BattleViewInput *work, const BattleViewInputButtonSet *set, s32 unused);
static u32 BattleViewInput_FileId(u32 fileId, BattleViewInput *work);
static void BattleViewInput_LoadGraphics(BattleViewInput *work);
static void BattleViewInput_StandbyToCommandTask(TCB *tcb, void *data);
static void BattleViewInput_StandbyToMovesTask(TCB *tcb, void *data);
static void BattleViewInput_CommandToMovesTask(TCB *tcb, void *data);
static void BattleViewInput_MovesToCommandTask(TCB *tcb, void *data);
static void BattleViewInput_ToTargetTask(TCB *tcb, void *data);
static void BattleViewInput_TargetToMovesTask(TCB *tcb, void *data);
static void BattleViewInput_CommandToStandbyTask(TCB *tcb, void *data);
static void BattleViewInput_OtherToStandbyTask(TCB *tcb, void *data);
static void BattleViewInput_YesNoTask(TCB *tcb, void *data);
static void BattleViewInput_StandbyToMovesSlotTask(TCB *tcb, void *data);
static void BattleViewInput_StandbyToMessageTask(TCB *tcb, void *data);
static void BattleViewInput_LoadTypeIcons(BattleViewInput *work);
static void BattleViewInput_FreeTypeIcons(BattleViewInput *work);
static BOOL BattleViewInput_TestTypeBit(u32 mask, int bit);
static void BattleViewInput_SetTypeBit(u32 *mask, int bit);
static void BattleViewInput_ApplyTypeMask(BattleViewInput *work);
static void BattleViewInput_ShowTypeScreen(BattleViewInput *work);
static void BattleViewInput_LoadTypePalettes(BattleViewInput *work);
static void BattleViewInput_LoadTypePalette(BattleViewInput *work, int palette);
static void BattleViewInput_UpdateTypePaletteAnim(BattleViewInput *work);
static void BattleViewInput_SetTypeAnimIndex(BattleViewInput *work, int index);
static int BattleViewInput_PickTypeAnimIndex(BattleViewInput *work, int current);
static u32 BattleViewInput_Random(BattleViewInput *work, u32 max);
static void BattleViewInput_RecorderOpenTask(TCB *tcb, void *data);
static void BattleViewInput_RotationScreenTask(TCB *tcb, void *data);
static void BattleViewInput_RotationSwitchTask(TCB *tcb, void *data);
static void BattleViewInput_ScreenTaskEnd(TCB *tcb);
static void BattleViewInput_StartBallScale(BattleViewInput *work, fx32 from, fx32 to, fx32 step, int y);
static void BattleViewInput_BallScaleTask(TCB *tcb, void *data);
static void BattleViewInput_BallScaleEnd(TCB *tcb);
static void BattleViewInput_StartButtonRise(BattleViewInput *work, int x, int y, int step, int count);
static void BattleViewInput_ButtonRiseTask(TCB *tcb, void *data);
static void BattleViewInput_ButtonRiseEnd(TCB *tcb);
static void BattleViewInput_StartFieldFrames(BattleViewInput *work, int unused, int dir);
static void BattleViewInput_FieldFramesTask(TCB *tcb, void *data);
static void BattleViewInput_FieldFramesEnd(TCB *tcb);
static void BattleViewInput_StartTileAnim(BattleViewInput *work, int set, int which);
static void BattleViewInput_TileAnimTask(TCB *tcb, void *data);
static void BattleViewInput_TileAnimEnd(TCB *tcb);
static void BattleViewInput_StartActorSlide(BattleViewInput *work, int dir);
static void BattleViewInput_ActorSlideTask(TCB *tcb, void *data);
static void BattleViewInput_ActorSlideEnd(TCB *tcb);
static void BattleViewInput_StartSetLayers(BattleViewInput *work, int bg, int x, int y, int bg4, int bg5, int bg6,
                                           int bg7);
static void BattleViewInput_SetLayersTask(TCB *tcb, void *data);
static void BattleViewInput_FadeWaitTask(TCB *tcb, void *data);
static void BattleViewInput_FadeWaitEnd(TCB *tcb);
static void BattleViewInput_SlideActorsLeftTask(TCB *tcb, void *data);
static void BattleViewInput_SlideActorsLeftEnd(TCB *tcb);
static void BattleViewInput_StartRotationSwitch(BattleViewInput *work, int button);
static void BattleViewInput_SetLowerScreenStateTask(TCB *tcb, void *data);
static void BattleViewInput_WindowDarkenTask(TCB *tcb, void *data);
static void BattleViewInput_WindowClearTask(TCB *tcb, void *data);
static void BattleViewInput_StartClearBlend(BattleViewInput *work);
static void BattleViewInput_ClearBlendTask(TCB *tcb, void *data);
static void BattleViewInput_GetStringWidth(const StringBuf *stringBuffer, Font *font, int *width, int *blocks);
static void BattleViewInput_DrawMoveTiles(BattleViewInput *work, const BattleViewInputMoveParam *param);
static void BattleViewInput_DrawTargetPanels(BattleViewInput *work, BattleViewInputScreenTask *task,
                                             const BattleViewInputTargetParam *param);
static void BattleViewInput_DrawYesNumber(BattleViewInput *work, const BattleViewInputYesNoParam *param);
static void BattleViewInput_SetupMoveScreen(BattleViewInput *work);
static void BattleViewInput_DrawRecorderCount(BattleViewInput *work, const BattleViewInputRecorderParam *param);
static void BattleViewInput_ClearScreen(BattleViewInput *work);
static s32 BattleViewInput_GetPPColor(s32 pp, s32 maxPP);
static void BattleViewInput_CreatePartyIcons(BattleViewInput *work, const BattleViewInputCommandParam *param);
static void BattleViewInput_DeletePartyIcons(BattleViewInput *work);
static void BattleViewInput_SetPartyIconsActive(BattleViewInput *work, BOOL active);
static void BattleViewInput_CreateBallSlideActors(BattleViewInput *work, int index);
static void BattleViewInput_DeleteBallSlideActors(BattleViewInput *work);
static void BattleViewInput_CreatePokemonListIcons(BattleViewInput *work, int side);
static void BattleViewInput_DeletePokemonListIcons(BattleViewInput *work);
static void BattleViewInput_CreateCursorActors(BattleViewInput *work);
static void BattleViewInput_DeleteCursorActors(BattleViewInput *work);
static void BattleViewInput_DeleteMoveTypeIcons(BattleViewInput *work);
static void BattleViewInput_CreateStruggleActor(BattleViewInput *work);
static void BattleViewInput_DeleteStruggleActor(BattleViewInput *work);
static s32 BattleViewInput_KeyInput(BattleViewInput *work, const BattleViewInputButtonSet *set,
                                    const BattleViewInputKeyStop *stops, const u8 *lastStops, s32 result,
                                    BOOL noMoveInfo);
static s32 BattleViewInput_YesNoKeyInput(BattleViewInput *work);
static void BattleViewInput_UpdateKeyCursorActors(BattleViewInput *work, const TouchRect *rects,
                                                  const BattleViewInputKeyStop *stops);
static s32 BattleViewInput_StartPressFlash(BattleViewInput *work, s32 index, s32 rows);
static void BattleViewInput_PressFlashTask(TCB *tcb, void *data);
static void BattleViewInput_PressFlashEnd(TCB *tcb);
static void BattleViewInput_PrintLauncherPoints(BattleViewInput *work, BattleViewInputCommandParam *param);
static void BattleViewInput_StartFingerCursor(BattleViewInput *work);
static void BattleViewInput_ForgetCursorOnPokemonChange(BattleViewInput *work);
static void BattleViewInput_AddTask(BattleViewInput *work, TCB *task, void (*endFunction)(TCB *tcb));
static int BattleViewInput_FindTask(BattleViewInput *work, TCB *task);
static void BattleViewInput_EndTask(BattleViewInput *work, TCB *task);
static int BattleViewInput_FreeTaskSlot(BattleViewInput *work);
static void BattleViewInput_EndAllTasks(BattleViewInput *work);
static BOOL BattleViewInput_IsCancelButton(BattleViewInput *work, const BattleViewInputButtonSet *set, u32 index);
static void BattleViewInput_RestoreKeyCursor(BattleViewInput *work);
static void BattleViewInput_LoadDarkPalette(BattleViewInput *work);
static void BattleViewInput_RestoreSavedPalette(BattleViewInput *work);
static u32 BattleViewInput_ChooseButtonMap(BattleViewInput *work);
static BOOL BattleViewInput_SoundsEnabled(BattleViewInput *work);
static void BattleViewInput_PlayOpenSE(BattleViewInput *work);
static void BattleViewInput_PlayCursorSE(BattleViewInput *work);
static void BattleViewInput_PlayDecideSE(BattleViewInput *work);
static void BattleViewInput_PlayCancelSE(BattleViewInput *work);
static void BattleViewInput_PlayRotationSE(BattleViewInput *work);
static void BattleViewInput_PlayDecideSE2(BattleViewInput *work);
static void BattleViewInput_PlayBeepSE(BattleViewInput *work);

BattleViewInput *BattleViewInput_CreateSimple(GameData *gameData, u32 rule, PaletteFade *paletteFade, Font *font,
                                              u8 *keyCursorFlag, HeapID heapId) {
    return BattleViewInput_Create(gameData, rule, 0, paletteFade, font, keyCursorFlag, 0, FALSE, 0, 0, 0, 0, FALSE,
                                  heapId);
}

BattleViewInput *BattleViewInput_CreateForBattle(GameData *gameData, u32 rule, u32 battleType, PaletteFade *paletteFade,
                                                 Font *font, u8 *keyCursorFlag, u32 lowerScreenState, u8 multiMode,
                                                 u32 studioMode, u32 typeCount, u32 typeMask, BOOL noCancel,
                                                 HeapID heapId) {
    return BattleViewInput_Create(gameData, rule, battleType, paletteFade, font, keyCursorFlag, lowerScreenState, TRUE,
                                  multiMode, studioMode, typeCount, typeMask, noCancel, heapId);
}

static BattleViewInput *BattleViewInput_Create(GameData *gameData, u32 rule, u32 battleType, PaletteFade *paletteFade,
                                               Font *font, u8 *keyCursorFlag, u32 lowerScreenState, BOOL inBattle,
                                               u8 multiMode, u32 studioMode, u32 typeCount, u32 typeMask, BOOL noCancel,
                                               HeapID heapId) {
    BattleViewInput *work;
    BattleViewInputSimpleTask *coreTask;
    int i;

    work = GFL_HeapAllocate(heapId, sizeof(BattleViewInput), TRUE, "btlv_input.c", 0x409);
    work->heapId = heapId;
    work->tcbManagerBuf = GFL_HeapAllocate(work->heapId, GFL_TCBManagerCalculationAllocSize(INPUT_TASK_CAPACITY), TRUE,
                                           "btlv_input.c", 0x40d);
    work->tcbManager = GFL_TCBManagerCreate(INPUT_TASK_CAPACITY, work->tcbManagerBuf);
    work->gameData = gameData;
    work->font = font;
    work->rule = rule;
    work->battleType = battleType;
    work->multiMode = multiMode;
    work->keyCursorFlag = keyCursorFlag;
    work->previousCursor = INPUT_CURSOR_UNSET;
    work->inBattle = inBattle;
    work->studioMode = studioMode;
    work->typeCount = typeCount;
    work->typeMask = typeMask;
    work->noCancel = noCancel;
    work->paletteFade = paletteFade;
    work->chars = -1;
    work->palette = -1;
    work->cellAnims = -1;
    work->chars2 = -1;
    work->cellAnims2 = -1;
    work->iconPalette = -1;
    work->iconCellAnims = -1;
    work->movePalette = -1;
    work->moveCellAnims = -1;
    for (i = 0; i < 3; i++) {
        work->iconChars[i] = -1;
    }
    for (i = 0; i < 4; i++) {
        work->moveChars[i] = -1;
    }
    work->messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_BATTLE_VIEW_INPUT, work->heapId);
    work->pressedButton = -1;
    work->typeLoaded = FALSE;
    work->typePaletteBuf = NULL;
    work->typePaletteBuf2 = NULL;
    work->typeAnimCounter = 0;
    work->typeAnimFrame = 0;
    work->typeAnimIndex = 0;
    work->typeAnimRepeat = 0;
    work->typePaletteLoaded = FALSE;
    BattleViewInput_InitGraphics(work);

    coreTask =
        GFL_HeapAllocate(HEAPID_TAIL(work->heapId), sizeof(BattleViewInputSimpleTask), FALSE, "btlv_input.c", 0x449);
    coreTask->work = work;
    coreTask->value = lowerScreenState;
    BattleViewInput_AddTask(
        work, GFL_TCBManagerAddTask(work->tcbManager, BattleViewInput_SetLowerScreenStateTask, coreTask, 0), NULL);
    return work;
}

void BattleViewInput_Delete(BattleViewInput *work) {
    if (work != NULL) {
        BattleViewInput_EndAllTasks(work);
        BattleViewInput_FreeGraphics(work);
        GFL_MessageDataFree(work->messageData);
        if (work->fingerCursor != NULL) {
            BattleViewFingerCursor_Delete(work->fingerCursor);
        }
        GFL_TCBManagerDelete(work->tcbManager);
        GFL_HeapFree(work->tcbManagerBuf);
        GFL_HeapFree(work);
    }
}

void BattleViewInput_Update(BattleViewInput *work) {
    GFL_TCBManagerUpdate(work->tcbManager);
    InfoWindow_Update();
}

static void BattleViewInput_CoreTask(TCB *tcb, void *data) {
    BattleViewInput *work = data;

    GFL_TCBManagerUpdate(work->tcbManager);
    InfoWindow_Update();
    BattleViewInput_UpdateTypePaletteAnim(work);
}

static void BattleViewInput_InitGraphics(BattleViewInput *work) {
    GFL_BGSystemSetLCDConfigForEngine(&LCD_CONFIG, BGSYS_ENGINE_SUB);
    work->arc = GFL_ArcSystemCreateFileHandle(ARCID_BTLV, work->heapId);
    work->moveUnit = CellActorUnit_Create(4, 2, work->heapId);
    work->pokemonUnit = CellActorUnit_Create(12, 2, work->heapId);
    work->cursorUnit = CellActorUnit_Create(6, 0, work->heapId);
    work->iconUnit = CellActorUnit_Create(3, 2, work->heapId);
    work->ballSlideUnit = CellActorUnit_Create(2, 2, work->heapId);
    work->struggleUnit = CellActorUnit_Create(1, 1, work->heapId);
    work->typeUnit = CellActorUnit_Create(22, 1, work->heapId);
    BattleViewInput_CreateBGs(work);
    BattleViewInput_LoadGraphics(work);
    BattleViewInput_CreateCursorActors(work);

    work->messageWindow = BmpWindow_CreateDynamic(6, 0, 4, 32, 12, 13, TRUE);
    work->messageBitmap = BmpWindow_GetBitmap(work->messageWindow);
    work->subWindow = BmpWindow_CreateDynamic(6, 3, 22, 3, 2, 13, TRUE);
    work->subBitmap = BmpWindow_GetBitmap(work->subWindow);
    GFL_BitmapFill(work->messageBitmap, 0);
    GFL_BitmapFill(work->subBitmap, 0);
    BmpWindow_FlushChar(work->messageWindow);
    BmpWindow_FlushChar(work->subWindow);
    BmpWindow_FlushMap(work->messageWindow);
    BmpWindow_FlushMap(work->subWindow);
    GFL_BGSystemLoadScript(6);
    InfoWindow_Init(6, 15, work->gameData, work->heapId);
    GFL_BGSystemSetBGEnabled(6, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
    GFL_NetSetIconScreen(FALSE, work->heapId);
    PaletteFade_LoadFromVRAM(work->paletteFade, PALFADE_VRAM_SUB_OBJ, 0xe0, 0x20);
    work->cursorRefresh = TRUE;
    if (work->inBattle == TRUE) {
        work->coreTask = GFL_TCBManagerAddTask(BattleViewEffect_GetTCBManager(), BattleViewInput_CoreTask, work, 0);
    }
    BattleViewInput_SetScreen(work, BATTLE_VIEW_INPUT_SCREEN_STANDBY, NULL);
}

static void BattleViewInput_FreeGraphics(BattleViewInput *work) {
    int i;

    BattleViewInput_DeleteMoveTypeIcons(work);
    BattleViewInput_DeletePokemonListIcons(work);
    BattleViewInput_DeleteCursorActors(work);
    BattleViewInput_DeletePartyIcons(work);
    BattleViewInput_DeleteBallSlideActors(work);
    if (work->chars != -1) {
        CellActorSystem_FreeChars(work->chars);
        work->chars = -1;
    }
    if (work->palette != -1) {
        CellActorSystem_FreePltt(work->palette);
        work->palette = -1;
    }
    if (work->cellAnims != -1) {
        CellActorSystem_FreeCellAnims(work->cellAnims);
        work->cellAnims = -1;
    }
    if (work->chars2 != -1) {
        CellActorSystem_FreeChars(work->chars2);
        work->chars2 = -1;
    }
    if (work->cellAnims2 != -1) {
        CellActorSystem_FreeCellAnims(work->cellAnims2);
        work->cellAnims2 = -1;
    }
    for (i = 0; i < 4; i++) {
        if (work->moveChars[i] != -1) {
            CellActorSystem_FreeChars(work->moveChars[i]);
            work->moveChars[i] = -1;
        }
    }
    if (work->moveCellAnims != -1) {
        CellActorSystem_FreeCellAnims(work->moveCellAnims);
        work->moveCellAnims = -1;
    }
    if (work->movePalette != -1) {
        CellActorSystem_FreePltt(work->movePalette);
        work->movePalette = -1;
    }
    if (work->typeLoaded) {
        BattleViewInput_FreeTypeIcons(work);
        work->typeLoaded = FALSE;
    }
    if (work->moveUnit != NULL) {
        CellActorUnit_Delete(work->moveUnit);
        work->moveUnit = NULL;
    }
    if (work->pokemonUnit != NULL) {
        CellActorUnit_Delete(work->pokemonUnit);
        work->pokemonUnit = NULL;
    }
    if (work->cursorUnit != NULL) {
        CellActorUnit_Delete(work->cursorUnit);
        work->cursorUnit = NULL;
    }
    if (work->iconUnit != NULL) {
        CellActorUnit_Delete(work->iconUnit);
        work->iconUnit = NULL;
    }
    if (work->ballSlideUnit != NULL) {
        CellActorUnit_Delete(work->ballSlideUnit);
        work->ballSlideUnit = NULL;
    }
    if (work->struggleUnit != NULL) {
        CellActorUnit_Delete(work->struggleUnit);
        work->struggleUnit = NULL;
    }
    if (work->typeUnit != NULL) {
        CellActorUnit_Delete(work->typeUnit);
    }
    if (work->typePaletteBuf != NULL) {
        GFL_HeapFree(work->typePaletteBuf);
        work->typePaletteBuf = NULL;
    }
    if (work->typePaletteBuf2 != NULL) {
        GFL_HeapFree(work->typePaletteBuf2);
        work->typePaletteBuf2 = NULL;
    }
    if (work->messageWindow != NULL) {
        BmpWindow_Free(work->messageWindow);
        work->messageWindow = NULL;
    }
    if (work->subWindow != NULL) {
        BmpWindow_Free(work->subWindow);
        work->subWindow = NULL;
    }
    InfoWindow_Exit();
    BattleViewInput_ReleaseBGs();
    if (work->coreTask != NULL) {
        GFL_TCBRemove(work->coreTask);
        work->coreTask = NULL;
    }
    if (work->arc != NULL) {
        GFL_ArcToolFree(work->arc);
        work->arc = NULL;
    }
    work->screen = BATTLE_VIEW_INPUT_SCREEN_STANDBY;
}

static void BattleViewInput_CreateBGs(BattleViewInput *work) {
    u32 i;

    for (i = 0; i < 4; i++) {
        GFL_BGSystemCreateBG(i + 4, &BG_SETUPS[i].setup, BG_SETUPS[i].mode);
        GFL_BGSystemFillScript(i + 4, 0x3ff);
        BattleViewInput_StartSetLayers(work, i + 4, 0, 0, INPUT_LAYER_KEEP, INPUT_LAYER_KEEP, INPUT_LAYER_KEEP,
                                       INPUT_LAYER_KEEP);
    }
}

static void BattleViewInput_ReleaseBGs(void) {
    u32 i;

    for (i = 0; i < 4; i++) {
        GFL_BGSystemSetBGEnabled(i + 4, FALSE);
        GFL_BGSystemReleaseBG(i + 4);
    }
}

void BattleViewInput_StartPaletteFade(BattleViewInput *work, u32 mode) {
    BattleViewInputWorkTask *task;

    task = GFL_HeapAllocate(HEAPID_TAIL(work->heapId), sizeof(BattleViewInputWorkTask), FALSE, "btlv_input.c", 0x58d);
    if (mode == 1) {
        PaletteFade_StartFade(work->paletteFade, 0xa, 0xffff, 1, 0, 16, 0, work->tcbManager);
    } else {
        PaletteFade_StartFade(work->paletteFade, 0xa, 0xffff, 1, 12, 16, 0, work->tcbManager);
    }
    work->fadeMode = BATTLE_VIEW_INPUT_FADE_OUT;
    task->work = work;
    BattleViewInput_AddTask(work, GFL_TCBManagerAddTask(work->tcbManager, BattleViewInput_FadeWaitTask, task, 0),
                            BattleViewInput_FadeWaitEnd);
}

void BattleViewInput_StartFadeInWithGraphics(BattleViewInput *work) {
    BattleViewInputWorkTask *task;

    task = GFL_HeapAllocate(HEAPID_TAIL(work->heapId), sizeof(BattleViewInputWorkTask), FALSE, "btlv_input.c", 0x5a2);
    if (GXS_GetMasterBrightness() <= 0) {
        GFL_FadeSet(FADE_ENGINE_B_BLACK, 16, 0, 0);
    } else {
        GFL_FadeSet(FADE_ENGINE_B_WHITE, 16, 0, 0);
    }
    BattleViewInput_InitGraphics(work);
    work->fadeMode = BATTLE_VIEW_INPUT_FADE_IN;
    task->work = work;
    BattleViewInput_AddTask(work, GFL_TCBManagerAddTask(work->tcbManager, BattleViewInput_FadeWaitTask, task, 0),
                            BattleViewInput_FadeWaitEnd);
}

BOOL BattleViewInput_IsFading(BattleViewInput *work) {
    if (work->fadeMode != BATTLE_VIEW_INPUT_FADE_NONE) {
        return TRUE;
    }
    return FALSE;
}

void BattleViewInput_SetScreen(BattleViewInput *work, u32 screen, void *param) {
    BattleViewInput_ClearScreen(work);
    work->fingerSequence = INPUT_FINGER_DEMO_START;
    work->canCancel = TRUE;

    switch (screen) {
    case BATTLE_VIEW_INPUT_SCREEN_STANDBY: {
        BattleViewInputScreenTask *task;

        work->pressedButton = -1;
        if (work->screen == BATTLE_VIEW_INPUT_SCREEN_STANDBY) {
            BattleViewInput_StartBallScale(work, 0x3000, 0x3000, 0, 0x98);
            BattleViewInput_StartSetLayers(work, -1, 0, 0, 0, 0, INPUT_LAYER_KEEP, 1);
            if (work->studioMode == BTL_STUDIO_MODE_PLAYBACK) {
                BattleViewInput_ShowTypeScreen(work);
            } else {
                PaletteFade_StartFade(work->paletteFade, 2, 3, 1, 12, 12, 0x842, work->tcbManager);
            }
        } else {
            task = GFL_HeapAllocate(HEAPID_TAIL(work->heapId), sizeof(BattleViewInputScreenTask), TRUE, "btlv_input.c",
                                    0x5e7);
            work->busy = TRUE;
            task->work = work;
            if (work->inBattle == TRUE) {
                BattleViewEffect_StopIdleEffect();
            }
            BattleViewInput_DeletePokemonListIcons(work);
            BattleViewInput_DeletePartyIcons(work);
            if (work->screen == BATTLE_VIEW_INPUT_SCREEN_COMMAND ||
                work->screen == BATTLE_VIEW_INPUT_SCREEN_YES_NUMBER) {
                BattleViewInput_AddTask(
                    work, GFL_TCBManagerAddTask(work->tcbManager, BattleViewInput_CommandToStandbyTask, task, 1),
                    BattleViewInput_ScreenTaskEnd);
            } else {
                task->previousScreen = work->screen;
                BattleViewInput_AddTask(
                    work, GFL_TCBManagerAddTask(work->tcbManager, BattleViewInput_OtherToStandbyTask, task, 1),
                    BattleViewInput_ScreenTaskEnd);
            }
            PaletteFade_RestartFade(work->paletteFade, 2, 3, 1, 0, 12, 0x842, work->tcbManager);
            if (CellActorUnit_IsActive(work->cursorUnit)) {
                work->cursor = 0;
                work->previousCursor = INPUT_CURSOR_UNSET;
                work->cursorRefresh = TRUE;
                CellActorUnit_SetActive(work->cursorUnit, FALSE);
            }
        }
        break;
    }
    case BATTLE_VIEW_INPUT_SCREEN_COMMAND: {
        BattleViewInputScreenTask *task;
        BattleViewInputCommandParam *cmd = param;
        int i;

        task =
            GFL_HeapAllocate(HEAPID_TAIL(work->heapId), sizeof(BattleViewInputScreenTask), TRUE, "btlv_input.c", 0x60e);
        work->pokemonPosition = cmd->pokemonPosition;
        BattleViewInput_StartFingerCursor(work);
        BattleViewEffect_SetIdleEffectMode(BATTLE_VIEW_IDLE_EFFECT_COMMAND);
        if (cmd->pokemonPosition >= 2) {
            cmd->pokemonPosition = (cmd->pokemonPosition - 2) / 2;
        }
        work->busy = TRUE;
        work->laterPokemon = cmd->laterPokemon;
        task->work = work;
        task->pos = cmd->pokemonPosition;
        work->pokemonIndex = cmd->pokemonPosition;
        if (work->screen == BATTLE_VIEW_INPUT_SCREEN_STANDBY) {
            BattleViewInput_ForgetCursorOnPokemonChange(work);
        }
        for (i = 0; i < 6; i++) {
            work->pokemonEntries[0][i] = cmd->entries[0][i];
            work->pokemonEntries[1][i] = cmd->entries[1][i];
        }
        for (i = 0; i < 4; i++) {
            work->buttonEnabled[i] = TRUE;
        }
        work->buttonEnabled[1] = BattleViewEffect_IsBagEnabled();
        BattleViewInput_DeletePartyIcons(work);
        BattleViewInput_CreatePartyIcons(work, cmd);
        BattleViewInput_CreateBallSlideActors(work, cmd->ballSlide);
        task->mapFile = BattleViewInput_ChooseButtonMap(work);
        BattleViewInput_PrintLauncherPoints(work, cmd);
        if (work->screen == BATTLE_VIEW_INPUT_SCREEN_MOVES || work->screen == BATTLE_VIEW_INPUT_SCREEN_ROTATION) {
            BattleViewInput_SetPartyIconsActive(work, 0);
            if (task->work->iconActors[0].actor != NULL) {
                BattleViewInput_StartClearBlend(work);
            }
            BattleViewInput_AddTask(
                work, GFL_TCBManagerAddTask(work->tcbManager, BattleViewInput_MovesToCommandTask, task, 1),
                BattleViewInput_ScreenTaskEnd);
        } else {
            BattleViewInput_CreatePokemonListIcons(work, FALSE);
            if (cmd->secondRow) {
                BattleViewInput_CreatePokemonListIcons(work, TRUE);
            }
            work->secondRow = cmd->secondRow;
            BattleViewInput_AddTask(
                work, GFL_TCBManagerAddTask(work->tcbManager, BattleViewInput_StandbyToCommandTask, task, 1),
                BattleViewInput_ScreenTaskEnd);
        }
        break;
    }
    case BATTLE_VIEW_INPUT_SCREEN_MOVES: {
        BattleViewInputScreenTask *task;
        const BattleViewInputMoveParam *mv = param;
        int i;

        task =
            GFL_HeapAllocate(HEAPID_TAIL(work->heapId), sizeof(BattleViewInputScreenTask), TRUE, "btlv_input.c", 0x660);
        BattleViewInput_DrawMoveTiles(work, mv);
        work->busy = TRUE;
        task->work = work;
        task->pos = mv->pos;
        work->noMoveInfo = mv->noMoveInfo;
        task->mapFile = BattleViewInput_ChooseButtonMap(work);
        for (i = 0; i < 4; i++) {
            work->moves[i] = mv->moves[i];
        }
        if (work->inBattle == TRUE && (work->rule == BTL_STYLE_DOUBLE || work->rule == BTL_STYLE_TRIPLE)) {
            BattleViewEffect_RestartIdleEffect(BATTLE_VIEW_IDLE_EFFECT_COMMAND);
            BattleViewEffect_Start(BATTLE_VIEW_EFFECT_MOVE_SELECT_ZOOM_OUT);
        }
        if (work->screen == BATTLE_VIEW_INPUT_SCREEN_TARGET) {
            BattleViewInput_AddTask(work,
                                    GFL_TCBManagerAddTask(work->tcbManager, BattleViewInput_TargetToMovesTask, task, 1),
                                    BattleViewInput_ScreenTaskEnd);
        } else if (work->screen == BATTLE_VIEW_INPUT_SCREEN_STANDBY) {
            BattleViewInput_CreatePokemonListIcons(work, FALSE);
            if (work->secondRow) {
                BattleViewInput_CreatePokemonListIcons(work, TRUE);
            }
            BattleViewInput_AddTask(
                work, GFL_TCBManagerAddTask(work->tcbManager, BattleViewInput_StandbyToMovesTask, task, 1),
                BattleViewInput_ScreenTaskEnd);
        } else {
            BattleViewInput_DeletePartyIcons(work);
            BattleViewInput_AddTask(
                work, GFL_TCBManagerAddTask(work->tcbManager, BattleViewInput_CommandToMovesTask, task, 1),
                BattleViewInput_ScreenTaskEnd);
        }
        break;
    }
    case BATTLE_VIEW_INPUT_SCREEN_TARGET: {
        BattleViewInputScreenTask *task;
        const BattleViewInputTargetParam *target = param;

        task =
            GFL_HeapAllocate(HEAPID_TAIL(work->heapId), sizeof(BattleViewInputScreenTask), TRUE, "btlv_input.c", 0x68f);
        BattleViewInput_DrawTargetPanels(work, task, target);
        work->busy = TRUE;
        task->work = work;
        task->pos = target->attackerPosition;
        BattleViewInput_AddTask(work, GFL_TCBManagerAddTask(work->tcbManager, BattleViewInput_ToTargetTask, task, 1),
                                BattleViewInput_ScreenTaskEnd);
        break;
    }
    case BATTLE_VIEW_INPUT_SCREEN_YES_NUMBER: {
        BattleViewInputScreenTask *task;
        const BattleViewInputYesNoParam *yesNumber = param;

        task =
            GFL_HeapAllocate(HEAPID_TAIL(work->heapId), sizeof(BattleViewInputScreenTask), TRUE, "btlv_input.c", 0x69b);
        BattleViewInput_DrawYesNumber(work, yesNumber);
        work->busy = TRUE;
        task->work = work;
        work->canCancel = yesNumber->canCancel;
        BattleViewInput_AddTask(work, GFL_TCBManagerAddTask(work->tcbManager, BattleViewInput_YesNoTask, task, 1),
                                BattleViewInput_ScreenTaskEnd);
        break;
    }
    case BATTLE_VIEW_INPUT_SCREEN_ROTATION: {
        BattleViewInputScreenTask *task;
        const BattleViewInputRotationParam *rotation = param;
        int i;
        int j;

        task =
            GFL_HeapAllocate(HEAPID_TAIL(work->heapId), sizeof(BattleViewInputScreenTask), TRUE, "btlv_input.c", 0x6a8);
        if (work->screen != BATTLE_VIEW_INPUT_SCREEN_STANDBY) {
            work->unused6817 = 0;
            work->pokemonSlot = 0;
        }
        for (i = 0; i < 3; i++) {
            work->mons[i] = rotation->mons[i];
            for (j = 0; j < 4; j++) {
                work->moveUsable[i][j] = rotation->moveUsable[i][j];
            }
        }
        BattleViewInput_SetupMoveScreen(work);
        work->busy = TRUE;
        task->work = work;
        if (work->screen == BATTLE_VIEW_INPUT_SCREEN_STANDBY) {
            BattleViewInput_CreatePokemonListIcons(work, FALSE);
            if (work->secondRow) {
                BattleViewInput_CreatePokemonListIcons(work, TRUE);
            }
            BattleViewInput_AddTask(
                work, GFL_TCBManagerAddTask(work->tcbManager, BattleViewInput_StandbyToMovesSlotTask, task, 1),
                BattleViewInput_ScreenTaskEnd);
        } else {
            BattleViewInput_AddTask(
                work, GFL_TCBManagerAddTask(work->tcbManager, BattleViewInput_RotationScreenTask, task, 1),
                BattleViewInput_ScreenTaskEnd);
        }
        break;
    }
    case BATTLE_VIEW_INPUT_SCREEN_RECORDER: {
        BattleViewInputScreenTask *task;
        const BattleViewInputRecorderParam *recorder = param;
        StringBuf *stringBuffer = NULL;
        // A Pokestar Studios movie's playback shows this screen without its count and animation
        BOOL studioPlayback = FALSE;
        int i;

        if (GetStudioMode(BattleViewEffect_GetMainModule()) == BTL_STUDIO_MODE_PLAYBACK) {
            studioPlayback = TRUE;
        }
        for (i = 0; i < 3; i++) {
            work->buttonEnabled[i] = TRUE;
        }
        if (!studioPlayback) {
            BattleViewInput_DrawRecorderCount(work, recorder);
        }
        switch (recorder->mode) {
        case BATTLE_VIEW_RECORDER_MESSAGE_NONE:
            break;
        case BATTLE_VIEW_RECORDER_MESSAGE_PAUSED:
        case BATTLE_VIEW_RECORDER_MESSAGE_DATA_CORRUPTED:
        case BATTLE_VIEW_RECORDER_MESSAGE_SKIPPING:
            GFL_TextRndUpdateColorIndexLUT(1, 2, 0);
            stringBuffer =
                GFL_MessageDataLoadStringBufferNew(work->messageData, recorder->mode + BattleViewInput_Text_Empty_8);
            break;
        }
        if (work->screen == BATTLE_VIEW_INPUT_SCREEN_STANDBY) {
            task = GFL_HeapAllocate(HEAPID_TAIL(work->heapId), sizeof(BattleViewInputScreenTask), TRUE, "btlv_input.c",
                                    0x70a);
            work->busy = TRUE;
            task->work = work;
            if (recorder->mode == BATTLE_VIEW_RECORDER_MESSAGE_NONE) {
                task->x = 0;
                task->y = 0x100;
            } else {
                task->x = 0x100;
                task->y = 0;
            }
            task->stringBuffer = stringBuffer;
            BattleViewInput_AddTask(
                work, GFL_TCBManagerAddTask(work->tcbManager, BattleViewInput_StandbyToMessageTask, task, 1),
                BattleViewInput_ScreenTaskEnd);
        } else {
            if (!studioPlayback) {
                if (recorder->mode == BATTLE_VIEW_RECORDER_MESSAGE_NONE) {
                    BattleViewInput_StartSetLayers(work, 4, 0, 0x100, INPUT_LAYER_KEEP, INPUT_LAYER_KEEP,
                                                   INPUT_LAYER_KEEP, INPUT_LAYER_KEEP);
                } else {
                    BattleViewInput_StartSetLayers(work, 4, 0x100, 0, INPUT_LAYER_KEEP, INPUT_LAYER_KEEP,
                                                   INPUT_LAYER_KEEP, INPUT_LAYER_KEEP);
                }
            }
            if (stringBuffer != NULL) {
                GFL_TextRendererDrawToBitmap(work->messageBitmap, 24, 56, stringBuffer, work->font);
                GFL_StringBufFree(stringBuffer);
            }
            BmpWindow_FlushMap(work->messageWindow);
            GFL_BGSystemLoadScript(6);
            BmpWindow_FlushChar(work->messageWindow);
        }
        break;
    }
    case BATTLE_VIEW_INPUT_SCREEN_RECORDER_BUTTONS: {
        BattleViewInputScreenTask *task;

        task =
            GFL_HeapAllocate(HEAPID_TAIL(work->heapId), sizeof(BattleViewInputScreenTask), TRUE, "btlv_input.c", 0x73a);
        work->busy = TRUE;
        task->work = work;
        BattleViewInput_AddTask(work,
                                GFL_TCBManagerAddTask(work->tcbManager, BattleViewInput_RecorderOpenTask, task, 1),
                                BattleViewInput_ScreenTaskEnd);
        work->buttonEnabled[0] = TRUE;
        work->buttonEnabled[1] = TRUE;
        break;
    }
    }
    work->screen = screen;
}

static s32 BattleViewInput_CheckRecorderInput(BattleViewInput *work, const BattleViewInputButtonSet *set, s32 unused) {
    s32 button = GFL_HIDGetTouchPressedRect(set->rects);

    if (button != -1) {
        if (!work->buttonEnabled[button]) {
            button = -1;
        } else if (button == INPUT_CHOICE_CANCEL) {
            BattleViewInput_PlayCancelSE(work);
        } else {
            BattleViewInput_PlayDecideSE(work);
        }
    } else {
        button = BattleViewInput_YesNoKeyInput(work);
    }
    if (button != -1) {
        button = BattleViewInput_StartPressFlash(work, button, set->flashRows[button]);
    }
    return button;
}

static s32 BattleViewInput_CheckRecorderCancel(BattleViewInput *work, const BattleViewInputButtonSet *set, s32 unused) {
    u32 keys = GCTX_HIDGetTypedKeys();
    s32 button = -1;

    if ((keys & PAD_BUTTON_B) && !work->noCancel) {
        BattleViewInput_PlayCancelSE(work);
        button = INPUT_CHOICE_CANCEL;
    }
    return button;
}

s32 BattleViewInput_CheckInput(BattleViewInput *work, const BattleViewInputButtonSet *set,
                               const BattleViewInputKeyStop *stops) {
    s32 button;
    s32 touched;
    u32 keys;

    if (work->busy || PaletteFade_GetActiveMask(work->paletteFade) != 0 || work->inputLocked) {
        return -1;
    }
    if (work->pressedButton != -1) {
        s32 pressed = work->pressedButton;

        work->selectionLocked = FALSE;
        work->pressedButton = -1;
        return pressed;
    }
    if ((GCTX_HIDGetPressedKeys() & PAD_BUTTON_START) &&
        (work->screen == BATTLE_VIEW_INPUT_SCREEN_COMMAND || work->screen == BATTLE_VIEW_INPUT_SCREEN_MOVES ||
         work->screen == BATTLE_VIEW_INPUT_SCREEN_TARGET)) {
        BattleViewEffect_SetGaugeFlag();
    }
    if (work->screen == BATTLE_VIEW_INPUT_SCREEN_RECORDER) {
        if (work->studioMode != BTL_STUDIO_MODE_PLAYBACK) {
            return BattleViewInput_CheckRecorderInput(work, set, -1);
        }
        return BattleViewInput_CheckRecorderCancel(work, set, -1);
    }

    touched = GFL_HIDGetTouchPressedRect(set->rects);
    button = BattleViewInput_KeyInput(work, set, stops, NULL, touched, work->noMoveInfo);
    if (button != -1) {
        keys = GCTX_HIDGetHeldKeys();
        if (!work->buttonEnabled[button] &&
            (!(keys & PAD_BUTTON_L) || work->screen != BATTLE_VIEW_INPUT_SCREEN_MOVES)) {
            if (work->moveExists[button] && work->screen == BATTLE_VIEW_INPUT_SCREEN_MOVES) {
                BattleViewInput_PlayBeepSE(work);
            }
            button = -1;
        } else if (button < 4 && (keys & PAD_BUTTON_L) && work->screen == BATTLE_VIEW_INPUT_SCREEN_MOVES &&
                   work->noMoveInfo == 1) {
            button = -1;
        } else if (button < 4 && (keys & PAD_BUTTON_L) && work->screen == BATTLE_VIEW_INPUT_SCREEN_MOVES &&
                   !work->moveExists[button]) {
            button = -1;
        } else if (touched != -1) {
            if (!BattleViewInput_IsCancelButton(work, set, button) && !work->selectionLocked) {
                BattleViewInput_PlayDecideSE(work);
                switch (work->screen) {
                case BATTLE_VIEW_INPUT_SCREEN_COMMAND:
                case BATTLE_VIEW_INPUT_SCREEN_MOVES:
                case BATTLE_VIEW_INPUT_SCREEN_ROTATION:
                    work->lastCursor[work->pokemonIndex][work->screen] = button;
                    break;
                case BATTLE_VIEW_INPUT_SCREEN_TARGET: {
                    u32 index = 0;
                    u8 count;
                    const BattleViewInputKeyStop *targetStops;
                    int i;

                    if (work->rule != BTL_STYLE_TRIPLE) {
                        count =
                            BATTLE_VIEW_LOWER_SCREEN_TARGET_STOP_COUNTS_DOUBLE[work->pokemonIndex][work->targetRange];
                    } else {
                        count =
                            BATTLE_VIEW_LOWER_SCREEN_TARGET_STOP_COUNTS_TRIPLE[work->pokemonIndex][work->targetRange];
                    }
                    if (work->rule != BTL_STYLE_TRIPLE) {
                        targetStops =
                            BATTLE_VIEW_LOWER_SCREEN_TARGET_STOPS_DOUBLE[work->pokemonIndex][work->targetRange];
                    } else {
                        targetStops =
                            BATTLE_VIEW_LOWER_SCREEN_TARGET_STOPS_TRIPLE[work->pokemonIndex][work->targetRange];
                    }
                    for (i = 0; i < count; i++) {
                        if (button == targetStops[i].a) {
                            index = i;
                            break;
                        }
                    }
                    work->lastCursor[work->pokemonIndex][work->screen] =
                        (work->lastCursor[work->pokemonIndex][BATTLE_VIEW_INPUT_SCREEN_MOVES] << 4) | index;
                    break;
                }
                }
            } else {
                BattleViewInput_PlayCancelSE(work);
            }
        }
    }
    if (button != -1) {
        button = BattleViewInput_StartPressFlash(work, button, set->flashRows[button]);
    }
    return button;
}

// Runs the finger cursor's demonstration of the move buttons; returns TRUE when it has ended
BOOL BattleViewInput_FingerDemoMain(BattleViewInput *work) {
    BOOL done = FALSE;

    switch (work->fingerSequence) {
    case INPUT_FINGER_DEMO_START: {
        const s32 pos[3][2] = { { 0x80, 0x48 }, { 0x40, 0x30 }, { 0x28, 0x98 } };

        if (work->fingerCursor == NULL) {
            work->fingerCursor = BattleViewFingerCursor_Create(work->paletteFade, 11, work->heapId);
        }
        if (BattleViewFingerCursor_Start(work->fingerCursor, pos[work->fingerCount][0], pos[work->fingerCount][1], 2, 7,
                                         16)) {
            work->fingerSequence++;
            work->fingerCount++;
        }
        break;
    }
    case INPUT_FINGER_DEMO_WAIT_TOUCH:
        done = BattleViewFingerCursor_IsTouched(work->fingerCursor);
        if (done == TRUE) {
            BattleViewInput_PlayDecideSE(work);
        }
        break;
    }
    return done;
}

// Reads the move screen's input; returns TRUE when a button was chosen, with the slot and the button
BOOL BattleViewInput_MoveScreenMain(BattleViewInput *work, u8 *outSlot, s32 *outButton) {
    s32 button;
    s32 touch;
    BOOL transformed;
    u32 held;
    s32 result;

    if (work->busy || PaletteFade_GetActiveMask(work->paletteFade) != 0 || work->inputLocked) {
        return FALSE;
    }
    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_START) {
        BattleViewEffect_SetGaugeFlag();
    }
    if (work->pressedButton != -1) {
        button = work->pressedButton & ~BATTLE_VIEW_INPUT_MOVE_INFO_FLAG;
        if (button < 5) {
            if (button < 4 && work->noUsableMove == TRUE) {
                work->pressedButton = BATTLE_VIEW_INPUT_MOVE_STRUGGLE;
            }
            *outButton = work->pressedButton;
            *outSlot = MOVE_SCREEN_SLOTS[work->pokemonSlot];
            work->pressedButton = -1;
            work->selectionLocked = 0;
            PaletteFade_RestartFade(work->paletteFade, 2, 0x3e00, 0, 0, 0, 0, work->tcbManager);
            PaletteFade_RestartFade(work->paletteFade, 8, 0x700, 0, 0, 0, 0, work->tcbManager);
            return TRUE;
        }
        work->cursor = 0;
        work->lastCursor[work->pokemonIndex][work->screen] = 0;
        work->selectionLocked = 0;
        BattleViewInput_PlayRotationSE(work);
        BattleViewInput_StartRotationSwitch(work, button);
        work->pressedButton = -1;
        return FALSE;
    }

    if (work->noUsableMove == TRUE) {
        touch = GFL_HIDGetTouchPressedRect(NO_MOVE_BUTTONS.rects);
        transformed = TransformCheck(work->mons[work->pokemonSlot]);
        button = BattleViewInput_KeyInput(work, &NO_MOVE_BUTTONS, NO_MOVE_KEY_STOPS[work->pokemonSlot], NULL, touch,
                                          transformed);
    } else {
        touch = GFL_HIDGetTouchPressedRect(MOVE_BUTTONS.rects);
        transformed = TransformCheck(work->mons[work->pokemonSlot]);
        button = BattleViewInput_KeyInput(work, &MOVE_BUTTONS, MOVE_KEY_STOPS[work->pokemonSlot], MOVE_KEY_RETURN_STOPS,
                                          touch, transformed);
    }
    if (button != -1) {
        u8 enabled;

        held = GCTX_HIDGetHeldKeys();
        enabled = work->buttonEnabled[button];
        if (enabled == 0 && !(held & PAD_BUTTON_L)) {
            if (work->moveExists[button] != 0) {
                BattleViewInput_PlayBeepSE(work);
            }
            button = -1;
        } else if (button > 4 && enabled == 0) {
            button = -1;
        } else if (button < 4 && (held & PAD_BUTTON_L) &&
                   (TransformCheck(work->mons[work->pokemonSlot]) == TRUE || work->noUsableMove == TRUE)) {
            button = -1;
        } else if (button < 4 && (held & PAD_BUTTON_L) && work->moveExists[button] == 0) {
            button = -1;
        }
    }
    if (button != -1) {
        if (work->noUsableMove == TRUE) {
            result = BattleViewInput_IsCancelButton(work, &NO_MOVE_BUTTONS, button);
            if (result == 0 && !work->selectionLocked) {
                work->lastCursor[work->pokemonIndex][work->screen] = button;
                BattleViewInput_PlayDecideSE2(work);
            } else if (result == 1 && !work->selectionLocked) {
                BattleViewInput_PlayCancelSE(work);
            }
            button = BattleViewInput_StartPressFlash(work, button, NO_MOVE_BUTTONS.flashRows[button]);
        } else {
            result = BattleViewInput_IsCancelButton(work, &MOVE_BUTTONS, button);
            if (result == 0 && !work->selectionLocked) {
                work->lastCursor[work->pokemonIndex][work->screen] = button;
                BattleViewInput_PlayDecideSE2(work);
            } else if (result == 1 && !work->selectionLocked) {
                BattleViewInput_PlayCancelSE(work);
            }
            button = BattleViewInput_StartPressFlash(work, button, MOVE_BUTTONS.flashRows[button]);
        }
    }
    if (button != -1) {
        return TRUE;
    }
    return FALSE;
}

// Whether a screen change, a palette fade or a lock blocks the input
BOOL BattleViewInput_IsBusy(BattleViewInput *work) {
    if (work->busy || PaletteFade_GetActiveMask(work->paletteFade) != 0 || work->inputLocked) {
        return TRUE;
    }
    return FALSE;
}

u32 BattleViewInput_GetScreen(BattleViewInput *work) {
    return work->screen;
}

// Archive 11's Pokéstar Studios set of the lower screen's files follows the first
static u32 BattleViewInput_FileId(u32 fileId, BattleViewInput *work) {
    if (work->studioMode != BTL_STUDIO_MODE_NONE) {
        fileId += 0x86;
    }
    return fileId;
}

// Loads the lower screen's characters, maps and palettes, and the button and move type actors' resources
static void BattleViewInput_LoadGraphics(BattleViewInput *work) {
    ArcTool *arc;
    u32 paletteFile;
    s32 i;

    if (work->studioMode != BTL_STUDIO_MODE_PLAYBACK) {
        paletteFile = BattleViewInput_FileId(BATTLE_VIEW_INPUT_BG_PALETTE_FILE, work);
        GFL_BGSystemLoadArcNCGRStatic(work->arc, BattleViewInput_FileId(0x166, work), 4, 0, 0, FALSE, work->heapId);
        GFL_BGSystemLoadArcNCGRStatic(work->arc, BattleViewInput_FileId(0x17d, work), 7, 0, 0x8000, FALSE,
                                      work->heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(work->arc, BattleViewInput_FileId(0x17e, work), 7, 0, 0, FALSE,
                                                  work->heapId);
        PaletteFade_LoadArcNCLR(work->paletteFade, work->arc, paletteFile, work->heapId, PALFADE_BUFFER_SUB_BG, 0x1e0,
                                0);
        if (work->inBattle == TRUE) {
            MIi_CpuCopy16(PaletteFade_GetUnfadedBuffer(BattleViewEffect_GetPaletteFade(), PALFADE_BUFFER_SUB_BG) + 0x20,
                          work->savedPalette, 0x20);
        }
    }
    work->chars = CellActorSystem_LoadChars(work->arc, 0x1a4, FALSE, CELL_ACTOR_VRAM_SUB, work->heapId);
    work->cellAnims = CellActorSystem_LoadCellAnims(work->arc, 0x1a6, 0x1a7, work->heapId);
    work->palette = CellActorSystem_LoadPltt(work->arc, 0x1a5, CELL_ACTOR_VRAM_SUB, 0, work->heapId);
    PaletteFade_LoadFromVRAM(work->paletteFade, PALFADE_VRAM_SUB_OBJ,
                             CellActorSystem_GetPlttVramAddr(work->palette, TRUE) / 2, 0x100);
    work->chars2 = CellActorSystem_LoadChars(work->arc, 0x1a8, FALSE, CELL_ACTOR_VRAM_SUB, work->heapId);
    work->cellAnims2 = CellActorSystem_LoadCellAnims(work->arc, 0x1a9, 0x1aa, work->heapId);

    arc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), HEAPID_TAIL(work->heapId));
    work->moveCellAnims = CellActorSystem_LoadCellAnims(arc, AppMenuCommon_GetTypeIconCellFile(0),
                                                        AppMenuCommon_GetTypeIconAnimFile(0), work->heapId);
    work->movePalette =
        CellActorSystem_LoadPltt(arc, AppMenuCommon_GetTypeIconPaletteFile(), CELL_ACTOR_VRAM_SUB, 0x100, work->heapId);
    PaletteFade_LoadFromVRAM(work->paletteFade, PALFADE_VRAM_SUB_OBJ,
                             CellActorSystem_GetPlttVramAddr(work->movePalette, TRUE) / 2, 0x60);
    for (i = 0; i < 4; i++) {
        work->moveChars[i] = CellActorSystem_LoadChars(arc, AppMenuCommon_GetTypeIconCharFile(0), FALSE,
                                                       CELL_ACTOR_VRAM_SUB, work->heapId);
    }
    GFL_ArcToolFree(arc);
}

// Standby to command: the ball opens while the buttons rise
static void BattleViewInput_StandbyToCommandTask(TCB *tcb, void *data) {
    BattleViewInputScreenTask *param = data;

    switch (param->seq) {
    case INPUT_COMMAND_OPEN_START:
        loadBGScreenToVramByFileNoReserveNegAlign(param->work->arc, param->mapFile, 4, 0, 0, FALSE,
                                                  param->work->heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(param->work->arc, BattleViewInput_FileId(0x174, param->work), 5, 0, 0,
                                                  FALSE, param->work->heapId);
        BattleViewInput_PlayOpenSE(param->work);
        BattleViewInput_StartSetLayers(param->work, 5, 0, 0, 1, 0, INPUT_LAYER_KEEP, 1);
        BattleViewInput_StartBallScale(param->work, 0x3000, 0x1000, -0x400, 0x98);
        BattleViewInput_StartButtonRise(param->work, 0, 0x1c0, 8, 8);
        BattleViewInput_LoadDarkPalette(param->work);
        BmpWindow_FlushMap(param->work->subWindow);
        GFL_BGSystemLoadScript(6);
        PaletteFade_RestartFade(param->work->paletteFade, 2, 3, 1, 12, 0, 0x842, param->work->tcbManager);
        param->seq++;
        break;
    case INPUT_COMMAND_OPEN_WAIT_ANIMATION:
    default:
        if (param->work->subTaskCount == 0) {
            BmpWindow_FlushChar(param->work->subWindow);
            GFL_BGSystemSetBGEnabled(4, 1);
            GFL_BGSystemSetBGEnabled(5, 1);
            GFL_BGSystemSetBGEnabled(7, 0);
            BattleViewInput_EndTask(param->work, tcb);
        }
        break;
    }
}

// Standby to moves: the ball opens, then the command to moves sequence runs
static void BattleViewInput_StandbyToMovesTask(TCB *tcb, void *data) {
    BattleViewInputScreenTask *param = data;

    switch (param->seq) {
    case INPUT_MOVES_OPEN_START_BALL:
        loadBGScreenToVramByFileNoReserveNegAlign(param->work->arc, BattleViewInput_FileId(0x169, param->work), 4, 0, 0,
                                                  FALSE, param->work->heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(param->work->arc, BattleViewInput_FileId(0x17b, param->work), 5, 0, 0,
                                                  FALSE, param->work->heapId);
        BattleViewInput_PlayOpenSE(param->work);
        BattleViewInput_StartSetLayers(param->work, 5, 0, 0, 0, 0, INPUT_LAYER_KEEP, 1);
        BattleViewInput_StartBallScale(param->work, 0x3000, 0x1000, -0x400, 0x98);
        GFL_BGSystemLoadScript(6);
        PaletteFade_RestartFade(param->work->paletteFade, 2, 3, 1, 12, 0, 0x842, param->work->tcbManager);
        param->seq++;
        break;
    case INPUT_MOVES_OPEN_START_BUTTONS:
        if (param->work->subTaskCount != 0) {
            break;
        }
        if (param->work->rule == BTL_STYLE_TRIPLE && param->pos != BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_PLAYER_2) {
            loadBGScreenToVramByFileNoReserveNegAlign(param->work->arc, BattleViewInput_FileId(0x16a, param->work), 4,
                                                      0, 0, FALSE, param->work->heapId);
        } else {
            loadBGScreenToVramByFileNoReserveNegAlign(param->work->arc, BattleViewInput_FileId(0x169, param->work), 4,
                                                      0, 0, FALSE, param->work->heapId);
        }
        BmpWindow_FlushMap(param->work->messageWindow);
        GFL_BGSystemLoadScript(6);
        BattleViewInput_StartButtonRise(param->work, 0x100, 0x1c0, 8, 8);
        BattleViewInput_StartFieldFrames(param->work, 0, INPUT_SLIDE_TO_MOVES);
        BattleViewInput_StartActorSlide(param->work, INPUT_SLIDE_TO_MOVES);
        BattleViewInput_StartSetLayers(param->work, -1, 0, 0, 1, 1, INPUT_LAYER_KEEP, 0);
        param->wait = 4;
        param->seq++;
        break;
    case INPUT_MOVES_OPEN_WAIT_TILE_DELAY:
        param->wait--;
        if (param->wait == 0) {
            BattleViewInput_StartTileAnim(param->work, 0, INPUT_TILE_GROW);
            param->seq++;
        }
        break;
    case INPUT_MOVES_OPEN_WAIT_ANIMATION:
    default:
        if (param->work->subTaskCount == 0) {
            BmpWindow_FlushChar(param->work->messageWindow);
            CellActorUnit_SetActive(param->work->moveUnit, TRUE);
            BattleViewInput_StartSetLayers(param->work, 5, 0x100, 0xc0, INPUT_LAYER_KEEP, INPUT_LAYER_KEEP,
                                           INPUT_LAYER_KEEP, INPUT_LAYER_KEEP);
            BattleViewInput_EndTask(param->work, tcb);
        }
        break;
    }
}

// Command to moves: the cancel button rises, the field frames and the actors slide in, then the tiles grow
static void BattleViewInput_CommandToMovesTask(TCB *tcb, void *data) {
    BattleViewInputScreenTask *param = data;

    switch (param->seq) {
    case INPUT_MOVES_ENTER_START_BUTTONS:
        loadBGScreenToVramByFileNoReserveNegAlign(param->work->arc, param->mapFile, 4, 0, 0, FALSE,
                                                  param->work->heapId);
        BmpWindow_FlushMap(param->work->messageWindow);
        GFL_BGSystemLoadScript(6);
        BattleViewInput_StartButtonRise(param->work, 0x100, 0x1c0, 8, 8);
        BattleViewInput_StartFieldFrames(param->work, 0, INPUT_SLIDE_TO_MOVES);
        BattleViewInput_StartActorSlide(param->work, INPUT_SLIDE_TO_MOVES);
        BattleViewInput_RestoreSavedPalette(param->work);
        BattleViewInput_StartSetLayers(param->work, -1, 0, 0, 1, 1, INPUT_LAYER_KEEP, 0);
        param->wait = 4;
        param->seq++;
        break;
    case INPUT_MOVES_ENTER_WAIT_TILE_DELAY:
        param->wait--;
        if (param->wait == 0) {
            BattleViewInput_StartTileAnim(param->work, 0, INPUT_TILE_GROW);
            param->seq++;
        }
        break;
    case INPUT_MOVES_ENTER_WAIT_ANIMATION:
    default:
        if (param->work->subTaskCount == 0) {
            BmpWindow_FlushChar(param->work->messageWindow);
            CellActorUnit_SetActive(param->work->moveUnit, TRUE);
            BattleViewInput_StartSetLayers(param->work, 5, 0x100, 0xc0, INPUT_LAYER_KEEP, INPUT_LAYER_KEEP,
                                           INPUT_LAYER_KEEP, INPUT_LAYER_KEEP);
            BattleViewInput_EndTask(param->work, tcb);
        }
        break;
    }
}

// Moves to command: the tiles shrink, then the buttons rise while the field frames and the actors slide back
static void BattleViewInput_MovesToCommandTask(TCB *tcb, void *data) {
    BattleViewInputScreenTask *param = data;

    switch (param->seq) {
    case INPUT_COMMAND_RETURN_LOAD_MAPS:
        loadBGScreenToVramByFileNoReserveNegAlign(param->work->arc, param->mapFile, 4, 0, 0, FALSE,
                                                  param->work->heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(param->work->arc, BattleViewInput_FileId(0x174, param->work), 5, 0, 0,
                                                  FALSE, param->work->heapId);
        BmpWindow_FlushMap(param->work->subWindow);
        BattleViewInput_LoadDarkPalette(param->work);
        GFL_BGSystemLoadScript(6);
        BattleViewInput_StartSetLayers(param->work, 5, 0, 0xc0, 1, 1, INPUT_LAYER_KEEP, 0);
        param->seq++;
        break;
    case INPUT_COMMAND_RETURN_SHRINK_TILES:
        BattleViewInput_StartTileAnim(param->work, 0, INPUT_TILE_SHRINK);
        param->wait = 4;
        param->seq++;
        break;
    case INPUT_COMMAND_RETURN_WAIT_BUTTON_DELAY:
        param->wait--;
        if (param->wait == 0) {
            BattleViewInput_StartButtonRise(param->work, 0, 0x1c0, 8, 8);
            BattleViewInput_StartFieldFrames(param->work, 0, INPUT_SLIDE_TO_COMMAND);
            BattleViewInput_StartActorSlide(param->work, INPUT_SLIDE_TO_COMMAND);
            param->seq++;
        }
        break;
    case INPUT_COMMAND_RETURN_WAIT_ANIMATION:
    default:
        if (param->work->subTaskCount == 0) {
            BattleViewInput_SetPartyIconsActive(param->work, TRUE);
            if (param->work->iconActors[0].actor != NULL) {
                G2x_SetBlendBrightness_(REG_DB_BLDCNT_ADDR, GX_PLANEMASK_OBJ, -8);
            }
            BmpWindow_FlushChar(param->work->subWindow);
            BattleViewInput_EndTask(param->work, tcb);
        }
        break;
    }
}

// To target: the target panel is copied over the right-hand screen of the move map
static void BattleViewInput_ToTargetTask(TCB *tcb, void *data) {
    BattleViewInputScreenTask *param = data;

    loadBGScreenToVramByFileNoReserveNegAlign(param->work->arc, BattleViewInput_FileId(0x169, param->work), 4, 0, 0,
                                              FALSE, param->work->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(param->work->arc, param->mapFile, 4, 0x440, 0x380, FALSE,
                                              param->work->heapId);
    BmpWindow_FlushMap(param->work->messageWindow);
    GFL_BGSystemLoadScript(6);
    if (param->work->rule == BTL_STYLE_TRIPLE) {
        loadBGScreenToVramByFileNoReserveNegAlign(param->work->arc, BattleViewInput_FileId(0x176, param->work), 5, 0, 0,
                                                  FALSE, param->work->heapId);
    } else {
        loadBGScreenToVramByFileNoReserveNegAlign(param->work->arc, BattleViewInput_FileId(0x175, param->work), 5, 0, 0,
                                                  FALSE, param->work->heapId);
    }
    BmpWindow_FlushChar(param->work->messageWindow);
    BattleViewInput_EndTask(param->work, tcb);
}

// Target to moves
static void BattleViewInput_TargetToMovesTask(TCB *tcb, void *data) {
    BattleViewInputScreenTask *param = data;

    switch (param->seq) {
    case INPUT_TARGET_RETURN_LOAD_MAP:
        loadBGScreenToVramByFileNoReserveNegAlign(param->work->arc, param->mapFile, 4, 0, 0, FALSE,
                                                  param->work->heapId);
        BattleViewInput_StartSetLayers(param->work, 5, 0, 0xc0, INPUT_LAYER_KEEP, INPUT_LAYER_KEEP, INPUT_LAYER_KEEP,
                                       INPUT_LAYER_KEEP);
        param->seq++;
        break;
    case INPUT_TARGET_RETURN_DRAW_MOVES:
        BmpWindow_FlushMap(param->work->messageWindow);
        GFL_BGSystemLoadScript(6);
        loadBGScreenToVramByFileNoReserveNegAlign(param->work->arc, BattleViewInput_FileId(0x174, param->work), 5, 0, 0,
                                                  FALSE, param->work->heapId);
        BmpWindow_FlushChar(param->work->messageWindow);
        CellActorUnit_SetActive(param->work->moveUnit, TRUE);
        BattleViewInput_StartSetLayers(param->work, 5, 0x100, 0xc0, INPUT_LAYER_KEEP, INPUT_LAYER_KEEP,
                                       INPUT_LAYER_KEEP, INPUT_LAYER_KEEP);
        BattleViewInput_EndTask(param->work, tcb);
        break;
    }
}

// Command to standby: the ball closes over the buttons
static void BattleViewInput_CommandToStandbyTask(TCB *tcb, void *data) {
    BattleViewInputScreenTask *param = data;

    switch (param->seq) {
    case INPUT_COMMAND_CLOSE_CLOSE_BALL:
        BattleViewInput_StartBallScale(param->work, 0x1000, 0x3000, 0x400, 0xa8);
        param->seq++;
        break;
    case INPUT_COMMAND_CLOSE_HIDE_LAYERS:
        GFL_BGSystemSetBGEnabled(4, 0);
        GFL_BGSystemSetBGEnabled(5, 0);
        GFL_BGSystemSetBGEnabled(7, 1);
        param->seq++;
        break;
    case INPUT_COMMAND_CLOSE_WAIT_ANIMATION:
    default:
        if (param->work->subTaskCount == 0) {
            BattleViewInput_EndTask(param->work, tcb);
        }
        break;
    }
}

// Another screen to standby: the tiles shrink and the field frames go back, then the ball closes
static void BattleViewInput_OtherToStandbyTask(TCB *tcb, void *data) {
    BattleViewInputScreenTask *param = data;

    switch (param->seq) {
    case INPUT_SCREEN_CLOSE_LOAD_MAPS:
        loadBGScreenToVramByFileNoReserveNegAlign(param->work->arc, BattleViewInput_FileId(0x169, param->work), 4, 0, 0,
                                                  FALSE, param->work->heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(param->work->arc, BattleViewInput_FileId(0x17a, param->work), 5, 0, 0,
                                                  FALSE, param->work->heapId);
        BattleViewInput_StartSetLayers(param->work, 5, 0, 0xc0, 1, 1, INPUT_LAYER_KEEP, 0);
        param->seq++;
        break;
    case INPUT_SCREEN_CLOSE_SHRINK_TILES:
        if (param->previousScreen == BATTLE_VIEW_INPUT_SCREEN_MOVES ||
            param->previousScreen == BATTLE_VIEW_INPUT_SCREEN_ROTATION) {
            BattleViewInput_StartTileAnim(param->work, 0, INPUT_TILE_SHRINK);
        }
        param->seq++;
        param->wait = 4;
        break;
    case INPUT_SCREEN_CLOSE_WAIT_FRAME_DELAY:
        param->wait--;
        if (param->wait == 0) {
            BattleViewInput_StartFieldFrames(param->work, 0, INPUT_SLIDE_TO_COMMAND);
            param->seq++;
        }
        break;
    case INPUT_SCREEN_CLOSE_WAIT_FRAMES:
        if (param->work->subTaskCount == 0) {
            BattleViewInput_StartBallScale(param->work, 0x1000, 0x3000, 0x400, 0xa8);
            param->seq++;
        }
        break;
    case INPUT_SCREEN_CLOSE_HIDE_LAYERS:
        GFL_BGSystemSetBGEnabled(4, 0);
        GFL_BGSystemSetBGEnabled(5, 0);
        GFL_BGSystemSetBGEnabled(7, 1);
        param->seq++;
        break;
    case INPUT_SCREEN_CLOSE_WAIT_BALL:
    default:
        if (param->work->subTaskCount == 0) {
            BattleViewInput_EndTask(param->work, tcb);
        }
        break;
    }
}

// Yes or no: the ball opens on the question
static void BattleViewInput_YesNoTask(TCB *tcb, void *data) {
    BattleViewInputScreenTask *param = data;

    switch (param->seq) {
    case INPUT_YES_NO_OPEN_OPEN_BALL:
        BattleViewInput_PlayOpenSE(param->work);
        BattleViewInput_StartSetLayers(param->work, 5, 0, 0, 0, 0, INPUT_LAYER_KEEP, 1);
        BattleViewInput_StartBallScale(param->work, 0x3000, 0x1000, -0x400, 0x98);
        BattleViewInput_RestoreSavedPalette(param->work);
        PaletteFade_StartFade(param->work->paletteFade, 2, 3, 1, 12, 0, 0x842, param->work->tcbManager);
        param->seq++;
        break;
    case INPUT_YES_NO_OPEN_WAIT_BALL:
        if (param->work->subTaskCount == 0) {
            BattleViewInput_StartFieldFrames(param->work, 0, INPUT_SLIDE_TO_MOVES);
            GFL_BGSystemSetBGEnabled(5, 1);
            GFL_BGSystemSetBGEnabled(7, 0);
            param->seq++;
        }
        break;
    case INPUT_YES_NO_OPEN_WAIT_FRAMES:
    default:
        if (param->work->subTaskCount == 0) {
            BmpWindow_FlushMap(param->work->messageWindow);
            GFL_BGSystemLoadScript(6);
            BmpWindow_FlushChar(param->work->messageWindow);
            BattleViewInput_StartSetLayers(param->work, 5, 0x100, 0xc0, INPUT_LAYER_KEEP, INPUT_LAYER_KEEP,
                                           INPUT_LAYER_KEEP, INPUT_LAYER_KEEP);
            BattleViewInput_EndTask(param->work, tcb);
        }
        break;
    }
}

// Standby to the second move layout: the ball opens, then the buttons rise from the slot's position
static void BattleViewInput_StandbyToMovesSlotTask(TCB *tcb, void *data) {
    BattleViewInputScreenTask *param = data;

    switch (param->seq) {
    case INPUT_SLOT_OPEN_START_BALL:
        loadBGScreenToVramByFileNoReserveNegAlign(param->work->arc, BattleViewInput_FileId(0x169, param->work), 4, 0, 0,
                                                  FALSE, param->work->heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(param->work->arc, BattleViewInput_FileId(0x17b, param->work), 5, 0, 0,
                                                  FALSE, param->work->heapId);
        BattleViewInput_PlayOpenSE(param->work);
        BattleViewInput_StartSetLayers(param->work, 5, 0, 0, 0, 0, INPUT_LAYER_KEEP, 1);
        BattleViewInput_StartBallScale(param->work, 0x3000, 0x1000, -0x400, 0x98);
        GFL_BGSystemLoadScript(6);
        PaletteFade_RestartFade(param->work->paletteFade, 2, 3, 1, 12, 0, 0x842, param->work->tcbManager);
        param->seq++;
        break;
    case INPUT_SLOT_OPEN_START_BUTTONS:
        if (param->work->subTaskCount != 0) {
            break;
        }
        loadBGScreenToVramByFileNoReserveNegAlign(param->work->arc, BattleViewInput_FileId(0x170, param->work), 4, 0, 0,
                                                  FALSE, param->work->heapId);
        BmpWindow_FlushMap(param->work->messageWindow);
        GFL_BGSystemLoadScript(6);
        BattleViewInput_StartButtonRise(param->work, BUTTON_RISE_SCROLLS[param->work->pokemonSlot].x,
                                        BUTTON_RISE_SCROLLS[param->work->pokemonSlot].y, 8, 8);
        BattleViewInput_StartFieldFrames(param->work, 0, INPUT_SLIDE_TO_MOVES);
        BattleViewInput_StartActorSlide(param->work, INPUT_SLIDE_TO_MOVES);
        BattleViewInput_StartSetLayers(param->work, -1, 0, 0, 1, 1, INPUT_LAYER_KEEP, 0);
        param->wait = 4;
        param->seq++;
        break;
    case INPUT_SLOT_OPEN_WAIT_TILE_DELAY:
        param->wait--;
        if (param->wait == 0) {
            BattleViewInput_StartTileAnim(param->work, 0, INPUT_TILE_GROW);
            param->seq++;
        }
        break;
    case INPUT_SLOT_OPEN_WAIT_ANIMATION:
    default:
        if (param->work->subTaskCount == 0) {
            BmpWindow_FlushChar(param->work->messageWindow);
            CellActorUnit_SetActive(param->work->moveUnit, TRUE);
            BattleViewInput_StartSetLayers(param->work, 5, 0x100, 0xc0, INPUT_LAYER_KEEP, INPUT_LAYER_KEEP,
                                           INPUT_LAYER_KEEP, INPUT_LAYER_KEEP);
            BattleViewInput_EndTask(param->work, tcb);
        }
        break;
    }
}

// Standby to a message screen: the ball opens while the buttons rise, then the text is drawn
static void BattleViewInput_StandbyToMessageTask(TCB *tcb, void *data) {
    BattleViewInputScreenTask *param = data;
    BOOL studioPlayback = FALSE;

    if (GetStudioMode(BattleViewEffect_GetMainModule()) == BTL_STUDIO_MODE_PLAYBACK) {
        studioPlayback = TRUE;
    }
    switch (param->seq) {
    case INPUT_MESSAGE_OPEN_START:
        if (!studioPlayback) {
            loadBGScreenToVramByFileNoReserveNegAlign(param->work->arc, BattleViewInput_FileId(0x16e, param->work), 4,
                                                      0, 0, FALSE, param->work->heapId);
            loadBGScreenToVramByFileNoReserveNegAlign(param->work->arc, BattleViewInput_FileId(0x179, param->work), 5,
                                                      0, 0, FALSE, param->work->heapId);
            BattleViewInput_PlayOpenSE(param->work);
            BattleViewInput_StartSetLayers(param->work, 5, 0, 0, 1, 0, INPUT_LAYER_KEEP, 1);
            BattleViewInput_StartBallScale(param->work, 0x3000, 0x1000, -0x400, 0x98);
            BattleViewInput_StartButtonRise(param->work, 0, 0x1c0, 8, 8);
            PaletteFade_StartFade(param->work->paletteFade, 2, 3, 1, 12, 0, 0x842, param->work->tcbManager);
        }
        param->seq++;
        break;
    case INPUT_MESSAGE_OPEN_WAIT_ANIMATION:
    default:
        if (param->work->subTaskCount == 0) {
            if (param->stringBuffer != NULL) {
                GFL_TextRendererDrawToBitmap(param->work->messageBitmap, 0x18, 0x38, param->stringBuffer,
                                             param->work->font);
                GFL_StringBufFree(param->stringBuffer);
            }
            BmpWindow_FlushMap(param->work->messageWindow);
            GFL_BGSystemLoadScript(6);
            BmpWindow_FlushChar(param->work->messageWindow);
            if (!studioPlayback) {
                BattleViewInput_StartSetLayers(param->work, 4, param->x, param->y, 1, 1, INPUT_LAYER_KEEP, 0);
            }
            BattleViewInput_EndTask(param->work, tcb);
            GetStudioMode(BattleViewEffect_GetMainModule());
        }
        break;
    }
}

// Loads the type icons' actors
static void BattleViewInput_LoadTypeIcons(BattleViewInput *work) {
    NNSG2dCharacterData *character;
    void *buf;
    CellActorSetup s;
    CellActorSetup setup;
    int i;

    work->typeCellAnims = CellActorSystem_LoadCellAnims(work->arc, 0x238, 0x239, work->heapId);
    work->typePalette = CellActorSystem_LoadPlttRange(work->arc, 0x23a, CELL_ACTOR_VRAM_SUB, 0, 0, 4, work->heapId);
    buf = GFL_G2DIOReadOBJNCGRArc(work->arc, 0x237, FALSE, &character, work->heapId);
    CellActorSystem_ReplaceCharData(work->chars, character);
    GFL_HeapFree(buf);
    PaletteFade_LoadFromVRAM(work->paletteFade, PALFADE_VRAM_SUB_OBJ, 0, 0x1e0);

    setup = TYPE_ICON_SETUP;
    for (i = 0; i < BATTLE_VIEW_INPUT_TYPE_COUNT; i++) {
        s = setup;
        s.x = TYPE_ICON_POSITION[i].x;
        s.y = TYPE_ICON_POSITION[i].y;
        s.priority = 0x80 - i;
        work->typeActors[i] = CellActor_Create(work->typeUnit, work->chars, work->typePalette, work->typeCellAnims, &s,
                                               CELL_ACTOR_SURFACE_SUB, work->heapId);
        CellActor_SetAutoAnim(work->typeActors[i], FALSE);
        CellActor_SetVisible(work->typeActors[i], TRUE);
        CellActor_SetPalette(work->typeActors[i], TYPE_ICON_POSITION[i].palette, 1);
    }
    work->typeLoaded = TRUE;
    BattleViewInput_LoadTypePalettes(work);
}

// Frees them
static void BattleViewInput_FreeTypeIcons(BattleViewInput *work) {
    int i;

    for (i = 0; i < BATTLE_VIEW_INPUT_TYPE_COUNT; i++) {
        if (work->typeActors[i] != NULL) {
            CellActor_Delete(work->typeActors[i]);
            work->typeActors[i] = NULL;
        }
    }
    CellActorSystem_FreeCellAnims(work->typeCellAnims);
    CellActorSystem_FreePltt(work->typePalette);
}

static BOOL BattleViewInput_TestTypeBit(u32 mask, int bit) {
    return (mask >> bit) & 1;
}

static void BattleViewInput_SetTypeBit(u32 *mask, int bit) {
    *mask |= 1 << bit;
}

// Hides the type icons the mask leaves out, after setting every type's bit when it is empty
static void BattleViewInput_ApplyTypeMask(BattleViewInput *work) {
    int i;

    if (work->typeMask == 0) {
        for (i = 0; i < work->typeCount; i++) {
            BattleViewInput_SetTypeBit(&work->typeMask, i);
        }
    }
    for (i = 0; i < BATTLE_VIEW_INPUT_TYPE_COUNT; i++) {
        if (!BattleViewInput_TestTypeBit(work->typeMask, i)) {
            BattleViewInput_SetTypeIconVisible(work, FALSE, i, 0);
        }
    }
}

// Shows the type icon screen
static void BattleViewInput_ShowTypeScreen(BattleViewInput *work) {
    if (work->studioMode != BTL_STUDIO_MODE_PLAYBACK || work->typeLoaded == TRUE) {
        return;
    }
    BattleViewInput_LoadTypeIcons(work);
    BattleViewInput_ApplyTypeMask(work);
    GFL_BGSystemSetBGEnabled(4, FALSE);
    GFL_BGSystemSetBGEnabled(5, TRUE);
    GFL_BGSystemSetBGEnabled(6, TRUE);
    GFL_BGSystemSetBGEnabled(7, FALSE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemLoadArcNCGRStatic(work->arc, 0x231, 5, 0, 0, FALSE, work->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(work->arc, 0x235, 5, 0, 0, FALSE, work->heapId);
    GFL_G2DIOLoadArcNCLRDefault(work->arc, 0x230, 4, 0, 0xa0, work->heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 7, 4, 0x1a0, 0x20, work->heapId);
    PaletteFade_LoadFromVRAM(work->paletteFade, PALFADE_VRAM_SUB_BG, 0, 0x1e0);
    BattleViewInput_StartSetLayers(work, -1, 0, 0, FALSE, TRUE, TRUE, FALSE);
}

// Shows or hides one type icon, with its animation
void BattleViewInput_SetTypeIconVisible(BattleViewInput *work, BOOL visible, int index, int sequence) {
    CellActor_SetVisible(work->typeActors[index], visible);
    if (visible) {
        CellActor_SetSequence(work->typeActors[index], sequence);
        CellActor_SetAutoAnim(work->typeActors[index], TRUE);
        CellActor_SetPalette(work->typeActors[index], TYPE_ICON_POSITION[index].palette, 1);
    }
}

void BattleViewInput_StartTypeIconAnim(BattleViewInput *work, int index) {
    CellActor_SetAutoAnim(work->typeActors[index], TRUE);
}

u32 BattleViewInput_GetTypeMask(BattleViewInput *work) {
    return work->typeMask;
}

// Keeps copies of the type icons' palettes for their animation
static void BattleViewInput_LoadTypePalettes(BattleViewInput *work) {
    NNSG2dPaletteData *palette;
    NNSG2dPaletteData *palette2;
    void *buf;

    work->typePaletteBuf = GFL_HeapAllocate(work->heapId, 0x180, FALSE, "btlv_input.c", 3411);
    MI_CpuFill8(work->typePaletteBuf, 0, 0x180);
    work->typePaletteBuf2 = GFL_HeapAllocate(work->heapId, 0x1e0, FALSE, "btlv_input.c", 3414);
    MI_CpuFill8(work->typePaletteBuf2, 0, 0x1e0);

    buf = GFL_G2DIOReadNCLRArc(work->arc, 0x23a, &palette, work->heapId);
    MI_CpuCopy8(palette->pRawData, work->typePaletteBuf, 0x180);
    GFL_HeapFree(buf);
    buf = GFL_G2DIOReadNCLRArc(work->arc, 0x230, &palette2, work->heapId);
    MI_CpuCopy8(palette2->pRawData, work->typePaletteBuf2, 0x1e0);
    GFL_HeapFree(buf);
    work->typePaletteLoaded = TRUE;
}

// Loads one of the copied palettes into the fade buffers
static void BattleViewInput_LoadTypePalette(BattleViewInput *work, int palette) {
    const u8 *src;

    src = work->typePaletteBuf;
    src += palette * 0x80;
    PaletteFade_LoadData(work->paletteFade, src, PALFADE_BUFFER_SUB_OBJ, 0, 0x80);
    src = work->typePaletteBuf2;
    src += palette * 0xa0;
    PaletteFade_LoadData(work->paletteFade, src, PALFADE_BUFFER_SUB_BG, 0, 0xa0);
}

// Animates the type icons' palettes: every 5 frames the next palette of the current step, a new random step when
// it has repeated enough
static void BattleViewInput_UpdateTypePaletteAnim(BattleViewInput *work) {
    int index;

    if (work->studioMode != BTL_STUDIO_MODE_PLAYBACK || !work->typePaletteLoaded) {
        return;
    }
    work->typeAnimFrame++;
    if (work->typeAnimFrame <= 4) {
        return;
    }
    work->typeAnimFrame = 0;
    work->typeAnimCounter++;
    if (work->typeAnimCounter >= TYPE_ANIMS[work->typeAnimIndex].frames) {
        work->typeAnimCounter = 0;
        work->typeAnimRepeat--;
        if (work->typeAnimRepeat <= 0) {
            index = BattleViewInput_PickTypeAnimIndex(work, work->typeAnimIndex);
            BattleViewInput_SetTypeAnimIndex(work, index);
            work->typeAnimRepeat = BattleViewInput_Random(work, TYPE_ANIMS[work->typeAnimIndex].repeatMax) + 1;
        }
    }
    BattleViewInput_LoadTypePalette(work, TYPE_ANIM_PALETTE_LISTS[work->typeAnimIndex][work->typeAnimCounter]);
}

static void BattleViewInput_SetTypeAnimIndex(BattleViewInput *work, int index) {
    work->typeAnimIndex = index;
    work->typeAnimFrame = 0;
    work->typeAnimCounter = 0;
}

// A random step other than the current one, the next one when ten tries fail
static int BattleViewInput_PickTypeAnimIndex(BattleViewInput *work, int current) {
    BOOL found = FALSE;
    int i;
    int index;

    for (i = 0; i < 10; i++) {
        index = BattleViewInput_Random(work, 3);
        if (index != current) {
            found = TRUE;
            break;
        }
    }
    if (!found) {
        index = current + 1;
        if (index > 2) {
            index = 0;
        }
    }
    return index;
}

static u32 BattleViewInput_Random(BattleViewInput *work, u32 max) {
    return GFL_RandomLC(max);
}

// The screen task that opens the ball onto the recorder's buttons
static void BattleViewInput_RecorderOpenTask(TCB *tcb, void *data) {
    BattleViewInputScreenTask *task = data;

    switch (task->seq) {
    case INPUT_RECORDER_OPEN_START:
        loadBGScreenToVramByFileNoReserveNegAlign(task->work->arc, BattleViewInput_FileId(0x16f, task->work), 4, 0, 0,
                                                  FALSE, task->work->heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(task->work->arc, BattleViewInput_FileId(0x177, task->work), 5, 0, 0,
                                                  FALSE, task->work->heapId);
        BattleViewInput_PlayOpenSE(task->work);
        BattleViewInput_StartSetLayers(task->work, 5, 0, 0, TRUE, FALSE, INPUT_LAYER_KEEP, TRUE);
        BattleViewInput_StartBallScale(task->work, FX32_CONST(3), FX32_ONE, -FX32_CONST(0.25), 152);
        BattleViewInput_StartButtonRise(task->work, 0, 0x1c0, 8, 8);
        PaletteFade_StartFade(task->work->paletteFade, 2, 3, 1, 12, 0, 0x842, task->work->tcbManager);
        task->seq++;
        break;
    case INPUT_RECORDER_OPEN_WAIT_ANIMATION:
    default:
        if (task->work->subTaskCount == 0) {
            GFL_BGSystemSetBGEnabled(4, TRUE);
            GFL_BGSystemSetBGEnabled(5, TRUE);
            GFL_BGSystemSetBGEnabled(7, FALSE);
            BattleViewInput_EndTask(task->work, tcb);
        }
        break;
    }
}

// The rotation screen's task: the buttons rise with the field frames and the icons slide, then the tiles grow
static void BattleViewInput_RotationScreenTask(TCB *tcb, void *data) {
    BattleViewInputScreenTask *task = data;

    switch (task->seq) {
    case INPUT_ROTATION_OPEN_START_BUTTONS:
        if (BattleViewEffect_GetState() == 1) {
            loadBGScreenToVramByFileNoReserveNegAlign(task->work->arc, BattleViewInput_FileId(0x23b, task->work), 4, 0,
                                                      0, FALSE, task->work->heapId);
        } else {
            loadBGScreenToVramByFileNoReserveNegAlign(task->work->arc, BattleViewInput_FileId(0x170, task->work), 4, 0,
                                                      0, FALSE, task->work->heapId);
        }
        BmpWindow_FlushMap(task->work->messageWindow);
        BattleViewInput_RestoreSavedPalette(task->work);
        GFL_BGSystemLoadScript(6);
        BattleViewInput_StartButtonRise(task->work, BUTTON_RISE_SCROLLS[task->work->pokemonSlot].x,
                                        BUTTON_RISE_SCROLLS[task->work->pokemonSlot].y, 8, 8);
        BattleViewInput_StartFieldFrames(task->work, 0, INPUT_SLIDE_TO_MOVES);
        BattleViewInput_StartActorSlide(task->work, INPUT_SLIDE_TO_MOVES);
        BattleViewInput_StartSetLayers(task->work, -1, 0, 0, TRUE, TRUE, INPUT_LAYER_KEEP, FALSE);
        task->wait = 4;
        task->seq++;
        break;
    case INPUT_ROTATION_OPEN_WAIT_TILE_DELAY:
        task->wait--;
        if (task->wait == 0) {
            BattleViewInput_StartTileAnim(task->work, 0, INPUT_TILE_GROW);
            task->seq++;
        }
        break;
    case INPUT_ROTATION_OPEN_WAIT_ANIMATION:
    default:
        if (task->work->subTaskCount == 0) {
            BmpWindow_FlushChar(task->work->messageWindow);
            CellActorUnit_SetActive(task->work->moveUnit, TRUE);
            BattleViewInput_StartSetLayers(task->work, 5, 256, 192, INPUT_LAYER_KEEP, INPUT_LAYER_KEEP,
                                           INPUT_LAYER_KEEP, INPUT_LAYER_KEEP);
            BattleViewInput_EndTask(task->work, tcb);
        }
        break;
    }
}

// The rotation switch's task: the move screen is redrawn for the new slot, its buttons rising from the slot's position
static void BattleViewInput_RotationSwitchTask(TCB *tcb, void *data) {
    BattleViewInputScreenTask *task = data;

    switch (task->seq) {
    case INPUT_ROTATION_SWITCH_CLEAR_SCREEN:
        BattleViewInput_ClearScreen(task->work);
        task->seq++;
        break;
    case INPUT_ROTATION_SWITCH_DRAW_MOVES:
        BattleViewInput_SetupMoveScreen(task->work);
        BmpWindow_FlushMap(task->work->messageWindow);
        GFL_BGSystemLoadScript(6);
        BattleViewInput_StartButtonRise(task->work, BUTTON_RISE_SCROLLS[task->work->pokemonSlot].x,
                                        BUTTON_RISE_SCROLLS[task->work->pokemonSlot].y, 8, 8);
        BattleViewInput_StartSetLayers(task->work, -1, 0, 0, TRUE, TRUE, INPUT_LAYER_KEEP, FALSE);
        task->seq++;
        break;
    case INPUT_ROTATION_SWITCH_WAIT_ANIMATION:
    default:
        if (task->work->subTaskCount == 0) {
            BmpWindow_FlushChar(task->work->messageWindow);
            CellActorUnit_SetActive(task->work->moveUnit, TRUE);
            BattleViewInput_StartSetLayers(task->work, 5, 256, 192, INPUT_LAYER_KEEP, INPUT_LAYER_KEEP,
                                           INPUT_LAYER_KEEP, INPUT_LAYER_KEEP);
            BattleViewInput_EndTask(task->work, tcb);
        }
        break;
    }
}

// The end of a screen task
static void BattleViewInput_ScreenTaskEnd(TCB *tcb) {
    BattleViewInputScreenTask *task = GFL_TCBGetData(tcb);
    task->work->busy = FALSE;
}

// Scales the ball picture of BG 7 from one scale to another, moving it by two pixels a frame
static void BattleViewInput_StartBallScale(BattleViewInput *work, fx32 from, fx32 to, fx32 step, int y) {
    BattleViewInputBallScale *param =
        GFL_HeapAllocate(HEAPID_TAIL(work->heapId), sizeof(BattleViewInputBallScale), FALSE, "btlv_input.c", 3819);
    param->work = work;
    param->scale = from;
    param->target = to;
    param->step = step;
    param->y = y;
    BattleViewInput_AddTask(work, GFL_VBlankTCBAdd(BattleViewInput_BallScaleTask, param, 0),
                            BattleViewInput_BallScaleEnd);
    work->subTaskCount++;
}

static void BattleViewInput_BallScaleTask(TCB *tcb, void *data) {
    BattleViewInputBallScale *param = data;
    MtxFx22 mtx;

    param->scale += param->step;
    if (param->step > 0) {
        param->y -= 2;
    } else if (param->step < 0) {
        param->y += 2;
    }
    MTX_Scale22_(&mtx, param->scale, param->scale);
    GFL_BGSystemSetBGTransformEx(7, BG_MOVE_SET_X, 128, &mtx, 256, 256);
    GFL_BGSystemSetBGTransformEx(7, BG_MOVE_SET_Y, param->y, &mtx, 256, 256);
    if (param->scale == param->target) {
        BattleViewInput_EndTask(param->work, tcb);
    }
}

static void BattleViewInput_BallScaleEnd(TCB *tcb) {
    BattleViewInputBallScale *param = GFL_TCBGetData(tcb);
    param->work->subTaskCount--;
}

// Scrolls BG 4 to (x, y), then by step for count frames
static void BattleViewInput_StartButtonRise(BattleViewInput *work, int x, int y, int step, int count) {
    BattleViewInputButtonRise *param =
        GFL_HeapAllocate(HEAPID_TAIL(work->heapId), sizeof(BattleViewInputButtonRise), FALSE, "btlv_input.c", 3881);
    param->work = work;
    param->state = INPUT_BUTTON_RISE_POSITION;
    param->x = x;
    param->y = y;
    param->step = step;
    param->count = count;
    BattleViewInput_AddTask(work, GFL_VBlankTCBAdd(BattleViewInput_ButtonRiseTask, param, 0),
                            BattleViewInput_ButtonRiseEnd);
    work->subTaskCount++;
}

static void BattleViewInput_ButtonRiseTask(TCB *tcb, void *data) {
    BattleViewInputButtonRise *param = data;

    if (param->state == INPUT_BUTTON_RISE_POSITION) {
        GFL_BGSystemMoveBG(4, BG_MOVE_SET_X, param->x);
        GFL_BGSystemMoveBG(4, BG_MOVE_SET_Y, param->y);
        param->state++;
        return;
    }
    param->y += param->step;
    GFL_BGSystemMoveBG(4, BG_MOVE_SET_Y, param->y);
    param->count--;
    if (param->count == 0) {
        BattleViewInput_EndTask(param->work, tcb);
    }
}

static void BattleViewInput_ButtonRiseEnd(TCB *tcb) {
    BattleViewInputButtonRise *param = GFL_TCBGetData(tcb);
    param->work->subTaskCount--;
}

// Scrolls BG 5 through the two positions of a table, one every two frames
static void BattleViewInput_StartFieldFrames(BattleViewInput *work, int unused, int dir) {
    BattleViewInputFieldFrames *param =
        GFL_HeapAllocate(HEAPID_TAIL(work->heapId), sizeof(BattleViewInputFieldFrames), FALSE, "btlv_input.c", 3940);
    param->work = work;
    param->step = 0;
    param->dir = dir;
    param->wait = 2;
    BattleViewInput_AddTask(work, GFL_VBlankTCBAdd(BattleViewInput_FieldFramesTask, param, 0),
                            BattleViewInput_FieldFramesEnd);
    work->subTaskCount++;
}

static void BattleViewInput_FieldFramesTask(TCB *tcb, void *data) {
    BattleViewInputFieldFrames *param = data;

    param->wait--;
    if (param->wait != 0) {
        return;
    }
    param->wait = 2;
    GFL_BGSystemMoveBG(5, BG_MOVE_SET_X, FIELD_FRAME_SCROLLS[param->dir][param->step].x);
    GFL_BGSystemMoveBG(5, BG_MOVE_SET_Y, FIELD_FRAME_SCROLLS[param->dir][param->step++].y);
    if (param->step >= 2) {
        BattleViewInput_EndTask(param->work, tcb);
    }
}

static void BattleViewInput_FieldFramesEnd(TCB *tcb) {
    BattleViewInputFieldFrames *param = GFL_TCBGetData(tcb);
    param->work->subTaskCount--;
}

// Plays the grow (which 0) or shrink (1) animation on an actor at each tile of the set
static void BattleViewInput_StartTileAnim(BattleViewInput *work, int set, int which) {
    BattleViewInputTileAnim *param =
        GFL_HeapAllocate(HEAPID_TAIL(work->heapId), sizeof(BattleViewInputTileAnim), FALSE, "btlv_input.c", 4007);
    CellActorSetup setup = { 0, 0, 0, 0, 2 };
    int i;

    param->work = work;
    param->unit = CellActorUnit_Create(6, 0, work->heapId);
    for (i = 0; i < 6; i++) {
        if (TILE_SETS[set].pos[i].x == -1) {
            param->actors[i] = NULL;
            continue;
        }
        param->actors[i] = CellActor_Create(param->unit, work->chars, work->palette, work->cellAnims, &setup,
                                            CELL_ACTOR_SURFACE_SUB, work->heapId);
        CellActor_SetSurfacePosition(param->actors[i], &TILE_SETS[set].pos[i], CELL_ACTOR_SURFACE_SUB);
        CellActor_SetAffineMode(param->actors[i], 2);
        CellActor_SetAutoAnim(param->actors[i], TRUE);
        CellActor_SetSequence(param->actors[i], TILE_SETS[set].sequences[which]);
    }
    BattleViewInput_AddTask(work, GFL_TCBManagerAddTask(work->tcbManager, BattleViewInput_TileAnimTask, param, 0),
                            BattleViewInput_TileAnimEnd);
    work->subTaskCount++;
}

static void BattleViewInput_TileAnimTask(TCB *tcb, void *data) {
    BattleViewInputTileAnim *param = data;
    int i;

    for (i = 0; i < 6; i++) {
        if (param->actors[i] != NULL && CellActor_IsAnimActive(param->actors[i])) {
            return;
        }
    }
    BattleViewInput_EndTask(param->work, tcb);
}

static void BattleViewInput_TileAnimEnd(TCB *tcb) {
    BattleViewInputTileAnim *param = GFL_TCBGetData(tcb);
    int i;

    for (i = 0; i < 6; i++) {
        if (param->actors[i] != NULL) {
            CellActor_Delete(param->actors[i]);
        }
    }
    CellActorUnit_Delete(param->unit);
    param->work->subTaskCount--;
}

// Slides the party icons to the row's height for the direction, four pixels a frame
static void BattleViewInput_StartActorSlide(BattleViewInput *work, int dir) {
    BattleViewInputActorSlide *param =
        GFL_HeapAllocate(HEAPID_TAIL(work->heapId), sizeof(BattleViewInputActorSlide), FALSE, "btlv_input.c", 4125);
    param->work = work;
    param->dir = dir;
    BattleViewInput_AddTask(work, GFL_TCBManagerAddTask(work->tcbManager, BattleViewInput_ActorSlideTask, param, 0),
                            BattleViewInput_ActorSlideEnd);
    work->subTaskCount++;
}

static void BattleViewInput_ActorSlideTask(TCB *tcb, void *data) {
    BattleViewInputActorSlide *param = data;
    int row;
    BOOL moving = FALSE;
    BattleViewInputActor *actors;
    int i;
    CellActorPosition pos;

    for (row = 0; row < 2; row++) {
        int target = PARTY_ICON_SLIDE_Y[row][param->dir];

        if (row == 0) {
            actors = param->work->pokemonActors[0];
        } else if (param->work->secondRow) {
            actors = param->work->pokemonActors[1];
        } else {
            break;
        }
        for (i = 0; i < 6; i++) {
            CellActor_GetSurfacePosition(actors[i].actor, &pos, CELL_ACTOR_SURFACE_SUB);
            if (pos.y > target) {
                pos.y -= 4;
                moving = TRUE;
            } else if (pos.y < target) {
                pos.y += 4;
                moving = TRUE;
            }
            CellActor_SetSurfacePosition(actors[i].actor, &pos, CELL_ACTOR_SURFACE_SUB);
        }
    }
    if (!moving) {
        BattleViewInput_EndTask(param->work, tcb);
    }
}

static void BattleViewInput_ActorSlideEnd(TCB *tcb) {
    BattleViewInputActorSlide *param = GFL_TCBGetData(tcb);
    param->work->subTaskCount--;
}

// Next frame, scrolls a BG (none with -1) and switches BGs 4 to 7 on (TRUE), off (FALSE) or leaves them (2)
static void BattleViewInput_StartSetLayers(BattleViewInput *work, int bg, int x, int y, int bg4, int bg5, int bg6,
                                           int bg7) {
    BattleViewInputSetLayers *param =
        GFL_HeapAllocate(HEAPID_TAIL(work->heapId), sizeof(BattleViewInputSetLayers), FALSE, "btlv_input.c", 4209);
    param->work = work;
    param->bg = bg;
    param->x = x;
    param->y = y;
    param->bg4 = bg4;
    param->bg5 = bg5;
    param->bg6 = bg6;
    param->bg7 = bg7;
    BattleViewInput_AddTask(work, GFL_VBlankTCBAdd(BattleViewInput_SetLayersTask, param, 0), NULL);
}

static void BattleViewInput_SetLayersTask(TCB *tcb, void *data) {
    BattleViewInputSetLayers *param = data;

    if (param->bg != -1) {
        GFL_BGSystemMoveBG(param->bg, BG_MOVE_SET_X, param->x);
        GFL_BGSystemMoveBG(param->bg, BG_MOVE_SET_Y, param->y);
    }
    if (param->bg4 != INPUT_LAYER_KEEP) {
        GFL_BGSystemSetBGEnabled(4, param->bg4);
    }
    if (param->bg5 != INPUT_LAYER_KEEP) {
        GFL_BGSystemSetBGEnabled(5, param->bg5);
    }
    if (param->bg6 != INPUT_LAYER_KEEP) {
        GFL_BGSystemSetBGEnabled(6, param->bg6);
    }
    if (param->bg7 != INPUT_LAYER_KEEP) {
        GFL_BGSystemSetBGEnabled(7, param->bg7);
    }
    BattleViewInput_EndTask(param->work, tcb);
}

// Waits for the fades to end, freeing the graphics when the fade was one out of the screen
static void BattleViewInput_FadeWaitTask(TCB *tcb, void *data) {
    BattleViewInputWorkTask *param = data;

    if (PaletteFade_GetActiveMask(param->work->paletteFade) == 0 && !GFL_FadeIsRunning()) {
        if (param->work->fadeMode == BATTLE_VIEW_INPUT_FADE_OUT) {
            BattleViewInput_FreeGraphics(param->work);
        }
        BattleViewInput_EndTask(param->work, tcb);
    }
}

static void BattleViewInput_FadeWaitEnd(TCB *tcb) {
    BattleViewInputWorkTask *param = GFL_TCBGetData(tcb);
    param->work->fadeMode = BATTLE_VIEW_INPUT_FADE_NONE;
}

// Slides the two actors left eight pixels a frame until they reach x 224
static void BattleViewInput_SlideActorsLeftTask(TCB *tcb, void *data) {
    BattleViewInputWorkTask *param = data;
    CellActorPosition pos;

    CellActor_GetSurfacePosition(param->work->ballSlideActors[0], &pos, CELL_ACTOR_SURFACE_SUB);
    pos.x -= 8;
    CellActor_SetSurfacePosition(param->work->ballSlideActors[0], &pos, CELL_ACTOR_SURFACE_SUB);
    CellActor_GetSurfacePosition(param->work->ballSlideActors[1], &pos, CELL_ACTOR_SURFACE_SUB);
    pos.x -= 8;
    CellActor_SetSurfacePosition(param->work->ballSlideActors[1], &pos, CELL_ACTOR_SURFACE_SUB);
    if (pos.x == 224) {
        BattleViewInput_EndTask(param->work, tcb);
    }
}

static void BattleViewInput_SlideActorsLeftEnd(TCB *tcb) {
    BattleViewInputWorkTask *param = GFL_TCBGetData(tcb);
    param->work->subTaskCount--;
}

// Starts the rotation switch for rotate button 5 or 6, which rotates another mon to the front
static void BattleViewInput_StartRotationSwitch(BattleViewInput *work, int button) {
    BattleViewInputScreenTask *task =
        GFL_HeapAllocate(HEAPID_TAIL(work->heapId), sizeof(BattleViewInputScreenTask), TRUE, "btlv_input.c", 4320);
    int slot = work->pokemonSlot;
    int index = button - BATTLE_VIEW_INPUT_MOVE_ROTATE_LEFT;

    work->pokemonSlot = ROTATION_SWITCH_SLOTS[slot][index];
    work->busy = TRUE;
    task->work = work;
    BattleViewInput_AddTask(work, GFL_TCBManagerAddTask(work->tcbManager, BattleViewInput_RotationSwitchTask, task, 1),
                            BattleViewInput_ScreenTaskEnd);
    BattleViewEffect_RestartIdleEffect(BATTLE_VIEW_IDLE_EFFECT_COMMAND);
    BattleViewEffect_Start(ROTATION_SWITCH_EFFECTS[slot][index]);
}

// Waits for the touch screen's work and sets its state
static void BattleViewInput_SetLowerScreenStateTask(TCB *tcb, void *data) {
    BattleViewInputSimpleTask *param = data;

    if (BattleViewEffect_GetWork()) {
        BattleViewEffect_SetState(param->value);
        BattleViewInput_EndTask(param->work, tcb);
    }
}

// Darkens the sub screen's OBJ outside the windows, window 1 only with three or more of them
static void BattleViewInput_WindowDarkenTask(TCB *tcb, void *data) {
    BattleViewInputSimpleTask *param = data;

    GXS_SetVisibleWnd(GX_WNDMASK_W0 | GX_WNDMASK_W1);
    G2S_SetWnd0InsidePlane(0x1f, param->value > 1);
    G2S_SetWnd1InsidePlane(0x1f, param->value == 3);
    G2S_SetWndOutsidePlane(0x1f, FALSE);
    G2x_SetBlendBrightness_(REG_DB_BLDCNT_ADDR, GX_PLANEMASK_OBJ, -8);
    BattleViewInput_EndTask(param->work, tcb);
}

// Undoes it
static void BattleViewInput_WindowClearTask(TCB *tcb, void *data) {
    BattleViewInputSimpleTask *param = data;

    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    G2S_SetWnd0InsidePlane(0, FALSE);
    G2S_SetWnd1InsidePlane(0, FALSE);
    G2S_SetWndOutsidePlane(0, FALSE);
    G2x_SetBlendBrightness_(REG_DB_BLDCNT_ADDR, 0, 0);
    BattleViewInput_EndTask(param->work, tcb);
}

// Clears the sub screen's blend next frame
static void BattleViewInput_StartClearBlend(BattleViewInput *work) {
    BattleViewInputSimpleTask *param =
        GFL_HeapAllocate(HEAPID_TAIL(work->heapId), sizeof(BattleViewInputSimpleTask), FALSE, "btlv_input.c", 4504);
    param->work = work;
    BattleViewInput_AddTask(work, GFL_VBlankTCBAdd(BattleViewInput_ClearBlendTask, param, 0), NULL);
}

static void BattleViewInput_ClearBlendTask(TCB *tcb, void *data) {
    BattleViewInputSimpleTask *param = data;

    G2x_SetBlendBrightness_(REG_DB_BLDCNT_ADDR, 0, 0);
    BattleViewInput_EndTask(param->work, tcb);
}

// A string's width in pixels and in 8-pixel blocks
static void BattleViewInput_GetStringWidth(const StringBuf *stringBuffer, Font *font, int *width, int *blocks) {
    int w = GFL_FontGetBlockWidth(stringBuffer, font, 0);
    int b = w / 8;

    if (FX_ModS32(w, 8) != 0) {
        b++;
    }
    *width = w;
    *blocks = b;
}

// The letter, shadow and background colors of a PP color, 5 bits each, as printsys.c's TEXT_COLOR_* macros read a
// PRINT_COLOR. Getters rather than the shifts in the arguments: in BattleViewInput_DrawMoveTiles the original computes
// the three from the background back to the letter, each narrowed to u8, as these give
static inline u8 BattleViewInput_ColorLetter(s32 color) {
    return (color >> 10) & 0x1f;
}

static inline u8 BattleViewInput_ColorShadow(s32 color) {
    return (color >> 5) & 0x1f;
}

static inline u8 BattleViewInput_ColorBackground(s32 color) {
    return color & 0x1f;
}

// The heap ID that allocates from the tail of the heap, for temporary buffers. A getter rather than HEAPID_TAIL in the
// arguments: in BattleViewInput_DrawMoveTiles the original computes it and spills it before the getUINarcIdx call of an
// earlier argument, as an inline argument is
static inline HeapID BattleViewInput_TempHeapId(const BattleViewInput *work) {
    return HEAPID_TAIL(work->heapId);
}

// Draws the four move tiles' text and type icons
static void BattleViewInput_DrawMoveTiles(BattleViewInput *work, const BattleViewInputMoveParam *param) {
    const s32 ppLabelPosition[4][2] = { { 53, 26 }, { 181, 26 }, { 53, 74 }, { 181, 74 } };
    const s32 ppPosition[4][2] = { { 90, 26 }, { 218, 26 }, { 90, 74 }, { 218, 74 } };
    NNSG2dImageProxy proxy;
    s32 width;
    s32 blocks;
    NNSG2dCharacterData *character;
    NNSG2dPaletteData *paletteData;
    u8 letter;
    u8 shadow;
    u8 background;
    WordSet *wordSet;
    u32 palette;
    StringBuf *nameBuf;
    StringBuf *nameFmt;
    StringBuf *ppBuf;
    StringBuf *ppFmt;
    StringBuf *ppLabel;
    void *charBuf;
    void *paletteBuf;
    s32 type;
    s32 color;
    int i;

    nameBuf = GFL_StringBufCreate(16, work->heapId);
    nameFmt = GFL_MessageDataLoadStringBufferNew(work->messageData, BattleViewInput_Text_Empty);
    ppLabel = GFL_MessageDataLoadStringBufferNew(work->messageData, BattleViewInput_Text_Pp);
    wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
    ppBuf = GFL_StringBufCreate(16, work->heapId);
    ppFmt = GFL_MessageDataLoadStringBufferNew(work->messageData, BattleViewInput_Text_Empty_2);
    CellActorUnit_SetActive(work->moveUnit, FALSE);

    for (i = 0; i < 4; i++) {
        if (param->moves[i] != MOVE_NONE) {
            type = PML_MoveGetParam(param->moves[i], MOVE_PARAM_TYPE);
            palette = MOVE_TYPE_TILE_PALETTES[type];
            work->moveActors[i] =
                CellActor_Create(work->moveUnit, work->moveChars[i], work->movePalette, work->moveCellAnims,
                                 &ACTOR_SETUP, CELL_ACTOR_SURFACE_SUB, work->heapId);
            CellActor_SetSurfacePosition(work->moveActors[i], &MOVE_TYPE_ICON_POSITION[i], CELL_ACTOR_SURFACE_SUB);
            charBuf = GFL_G2DIOReadOBJNCGR(getUINarcIdx(), AppMenuCommon_GetTypeIconCharFile(type), FALSE, &character,
                                           BattleViewInput_TempHeapId(work));
            CellActor_SetPalette(work->moveActors[i], AppMenuCommon_GetTypeIconPaletteIndex(type), 1);
            CellActor_GetImageProxy(work->moveActors[i], &proxy);
            MI_CpuCopy16(character->pRawData,
                         (u8 *)G2S_GetOBJCharPtr() + proxy.vramLocation.baseAddrOfVram[NNS_G2D_VRAM_TYPE_2DSUB], 0x100);
            GFL_HeapFree(charBuf);

            GFL_TextRndGetGlobalColors(&letter, &shadow, &background);
            GFL_TextRndUpdateColorIndexLUT(1, 2, 0);
            loadMoveNameToStringBuffer(wordSet, 0, param->moves[i]);
            GFL_WordSetFormatStringBuffer(wordSet, nameBuf, nameFmt);
            BattleViewInput_GetStringWidth(nameBuf, work->font, &width, &blocks);
            GFL_TextRendererDrawToBitmap(work->messageBitmap, MOVE_NAME_POSITION[i][0] - width / 2,
                                         MOVE_NAME_POSITION[i][1], nameBuf, work->font);

            WordSetNumber(wordSet, 0, param->pp[i], 2, 1, TRUE);
            WordSetNumber(wordSet, 1, param->maxPP[i], 2, 1, TRUE);
            GFL_WordSetFormatStringBuffer(wordSet, ppBuf, ppFmt);
            color = BattleViewInput_GetPPColor(param->pp[i], param->maxPP[i]);
            GFL_TextRndUpdateColorIndexLUT(BattleViewInput_ColorLetter(color), BattleViewInput_ColorShadow(color),
                                           BattleViewInput_ColorBackground(color));
            GFL_TextRendererDrawToBitmap(work->messageBitmap, ppLabelPosition[i][0], ppLabelPosition[i][1], ppLabel,
                                         work->font);
            BattleViewInput_GetStringWidth(ppBuf, work->font, &width, &blocks);
            GFL_TextRendererDrawToBitmap(work->messageBitmap, ppPosition[i][0] - width / 2, ppPosition[i][1], ppBuf,
                                         work->font);
            GFL_TextRndUpdateColorIndexLUT(letter, shadow, background);

            work->buttonEnabled[i] = param->pp[i] != 0;
            work->moveExists[i] = param->moves[i] != MOVE_NONE;
        } else {
            palette = 463;
        }
        paletteBuf = GFL_G2DIOReadNCLR(ARCID_BTLV, palette, &paletteData, BattleViewInput_TempHeapId(work));
        PaletteFade_LoadData(work->paletteFade, paletteData->pRawData, PALFADE_BUFFER_SUB_BG, i * 16 + 0x90, 0x20);
        GFL_HeapFree(paletteBuf);
    }
    work->buttonEnabled[i] = TRUE;
    if (work->rule == BTL_STYLE_TRIPLE) {
        work->buttonEnabled[i + 1] = TRUE;
    }

    GFL_WordSetSystemFree(wordSet);
    GFL_StringBufFree(nameBuf);
    GFL_StringBufFree(ppLabel);
    GFL_StringBufFree(nameFmt);
    GFL_StringBufFree(ppFmt);
    GFL_StringBufFree(ppBuf);
}

// Draws the target panels' names, picks the screen's layout and loads the panel palettes
static void BattleViewInput_DrawTargetPanels(BattleViewInput *work, BattleViewInputScreenTask *task,
                                             const BattleViewInputTargetParam *param) {
    s32 width;
    s32 blocks;
    NNSG2dPaletteData *paletteData;
    u8 letter;
    u8 shadow;
    u8 background;
    StringBuf *buf;
    StringBuf *fmt;
    WordSet *wordSet;
    void *paletteBuf;
    int count;
    BOOL triple;
    int attacker;
    int i;

    count = (work->rule == BTL_STYLE_TRIPLE) ? 6 : 4;
    triple = (work->rule == BTL_STYLE_TRIPLE) ? TRUE : FALSE;
    GFL_TextRndGetGlobalColors(&letter, &shadow, &background);
    buf = GFL_StringBufCreate(12, HEAPID_TAIL(work->heapId));
    wordSet = GFL_WordSetSystemCreateDefault(HEAPID_TAIL(work->heapId));
    GFL_TextRndUpdateColorIndexLUT(1, 2, 0);
    for (i = 0; i < count; i++) {
        if (param->mons[i].hp != 0) {
            fmt = GFL_MessageDataLoadStringBufferNew(work->messageData,
                                                     param->mons[i].messageForm + BattleViewInput_Text_Empty_3);
            loadPokemonNicknameToStringBuffer(wordSet, 0, param->mons[i].pkm);
            GFL_WordSetFormatStringBuffer(wordSet, buf, fmt);
            BattleViewInput_GetStringWidth(buf, work->font, &width, &blocks);
            GFL_TextRendererDrawToBitmap(work->messageBitmap, TARGET_NAME_POSITION[triple][i][0] - width / 2,
                                         TARGET_NAME_POSITION[triple][i][1], buf, work->font);
            GFL_StringBufFree(fmt);
        }
        work->buttonEnabled[i] = param->mons[i].selectable;
    }
    work->buttonEnabled[i] = TRUE;
    GFL_TextRndUpdateColorIndexLUT(letter, shadow, background);
    GFL_WordSetSystemFree(wordSet);
    GFL_StringBufFree(buf);

    attacker = (param->attackerPosition - 2) / 2;
    work->targetRange = param->range;
    task->mapFile = BattleViewInput_FileId(TARGET_MAPS[triple][attacker][param->range], work);

    count = (work->rule == BTL_STYLE_TRIPLE) ? 3 : 2;
    for (i = 0; i < count; i++) {
        paletteBuf = GFL_G2DIOReadNCLR(ARCID_BTLV, 481, &paletteData, HEAPID_TAIL(work->heapId));
        PaletteFade_LoadData(work->paletteFade, paletteData->pRawData, PALFADE_BUFFER_SUB_BG, i * 16 + 0x70, 0x20);
        GFL_HeapFree(paletteBuf);
    }
    for (; i < count * 2; i++) {
        paletteBuf = GFL_G2DIOReadNCLR(ARCID_BTLV, 482, &paletteData, HEAPID_TAIL(work->heapId));
        PaletteFade_LoadData(work->paletteFade, paletteData->pRawData, PALFADE_BUFFER_SUB_BG, i * 16 + 0x70, 0x20);
        GFL_HeapFree(paletteBuf);
    }
}

// Draws the two strings of the Yes / No screen and loads its BG screen
static void BattleViewInput_DrawYesNumber(BattleViewInput *work, const BattleViewInputYesNoParam *param) {
    s32 width;
    s32 blocks;

    GFL_TextRndUpdateColorIndexLUT(1, 2, 0);
    BattleViewInput_GetStringWidth(param->strs[0], work->font, &width, &blocks);
    GFL_TextRendererDrawToBitmap(work->messageBitmap, 128 - width / 2, 16, param->strs[0], work->font);
    BattleViewInput_GetStringWidth(param->strs[1], work->font, &width, &blocks);
    GFL_TextRendererDrawToBitmap(work->messageBitmap, 128 - width / 2, 64, param->strs[1], work->font);
    work->buttonEnabled[0] = TRUE;
    work->buttonEnabled[1] = TRUE;
    loadBGScreenToVramByFileNoReserveNegAlign(work->arc, BattleViewInput_FileId(375, work), 5, 0, 0, FALSE,
                                              work->heapId);
}

// Draws the move screen for the current mon and starts its fade
static void BattleViewInput_SetupMoveScreen(BattleViewInput *work) {
    BattleViewInputMoveParam param;
    BattleMon *mon;
    int i;

    for (i = 0; i < 4; i++) {
        param.moves[i] = 0;
        param.pp[i] = 0;
        param.maxPP[i] = 0;
    }
    for (i = 0; i < GetBattleMonMoveCount(work->mons[work->pokemonSlot]); i++) {
        param.moves[i] = BattleMon_GetMoveInfo(work->mons[work->pokemonSlot], i, &param.pp[i], &param.maxPP[i]);
    }
    BattleViewInput_DrawMoveTiles(work, &param);
    work->buttonEnabled[BATTLE_VIEW_INPUT_MOVE_ROTATE_LEFT] = ROTATE_BUTTONS_ENABLED[work->pokemonSlot][0];
    work->buttonEnabled[BATTLE_VIEW_INPUT_MOVE_ROTATE_RIGHT] = ROTATE_BUTTONS_ENABLED[work->pokemonSlot][1];
    work->noUsableMove = TRUE;
    for (i = 0; i < 4; i++) {
        if (work->moveUsable[work->pokemonSlot][i] == TRUE) {
            work->noUsableMove = FALSE;
        }
    }
    if (IsFainted(work->mons[work->pokemonSlot])) {
        for (i = 0; i < 4; i++) {
            work->buttonEnabled[i] = FALSE;
        }
        work->noUsableMove = FALSE;
        PaletteFade_RestartFade(work->paletteFade, 2, 0x3e00, 0, 8, 8, 0, work->tcbManager);
        PaletteFade_RestartFade(work->paletteFade, 8, 0x700, 0, 8, 8, 0, work->tcbManager);
    } else if (work->noUsableMove == TRUE) {
        work->buttonEnabled[0] = TRUE;
        BattleViewInput_CreateStruggleActor(work);
        PaletteFade_RestartFade(work->paletteFade, 2, 0x3e00, 0, 8, 8, 0, work->tcbManager);
        PaletteFade_RestartFade(work->paletteFade, 8, 0x700, 0, 8, 8, 0, work->tcbManager);
    } else {
        PaletteFade_RestartFade(work->paletteFade, 2, 0x3e00, 0, 0, 0, 0, work->tcbManager);
        PaletteFade_RestartFade(work->paletteFade, 8, 0x700, 0, 0, 0, 0, work->tcbManager);
    }
}

// Draws the recorder screen's count line, the target chapter / the last one, in red when it isn't the chapter played
static void BattleViewInput_DrawRecorderCount(BattleViewInput *work, const BattleViewInputRecorderParam *param) {
    u8 letter;
    u8 shadow;
    u8 background;
    StringBuf *buf;
    WordSet *wordSet;
    StringBuf *fmt;
    StringBuf *label;

    wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
    buf = GFL_StringBufCreate(8, work->heapId);
    fmt = GFL_MessageDataLoadStringBufferNew(work->messageData, BattleViewInput_Text_Empty_6);
    GFL_TextRndGetGlobalColors(&letter, &shadow, &background);
    GFL_TextRndUpdateColorIndexLUT(9, 10, 0);
    WordSetNumber(wordSet, 0, param->maxChapter, 3, 2, TRUE);
    GFL_WordSetFormatStringBuffer(wordSet, buf, fmt);
    GFL_TextRendererDrawToBitmap(work->messageBitmap, 140, 8, buf, work->font);
    if (param->chapter != param->targetChapter) {
        GFL_TextRndUpdateColorIndexLUT(7, 8, 0);
    }
    WordSetNumber(wordSet, 0, param->targetChapter, 3, 2, TRUE);
    GFL_WordSetFormatStringBuffer(wordSet, buf, fmt);
    GFL_TextRendererDrawToBitmap(work->messageBitmap, 96, 8, buf, work->font);
    GFL_TextRndUpdateColorIndexLUT(1, 2, 0);
    label = GFL_MessageDataLoadStringBufferNew(work->messageData, BattleViewInput_Text_Empty_7);
    GFL_TextRendererDrawToBitmap(work->messageBitmap, 124, 8, label, work->font);
    GFL_StringBufFree(label);
    GFL_TextRndUpdateColorIndexLUT(letter, shadow, background);
    GFL_WordSetSystemFree(wordSet);
    GFL_StringBufFree(fmt);
    GFL_StringBufFree(buf);
    PaletteFade_LoadData(work->paletteFade,
                         PaletteFade_GetUnfadedBuffer(BattleViewEffect_GetPaletteFade(), PALFADE_BUFFER_SUB_BG) + 0x20,
                         PALFADE_BUFFER_SUB_BG, 0x70, 0x20);
}

// Clears the screen's text, buttons and actors and fades its palettes out
static void BattleViewInput_ClearScreen(BattleViewInput *work) {
    int i;

    work->selectionLocked = FALSE;
    for (i = 0; i < 8; i++) {
        work->buttonEnabled[i] = FALSE;
    }
    for (i = 0; i < 4; i++) {
        work->moveExists[i] = FALSE;
    }
    GFL_BitmapFill(work->messageBitmap, 0);
    BmpWindow_FlushChar(work->messageWindow);
    GFL_BitmapFill(work->subBitmap, 0);
    BmpWindow_FlushChar(work->subWindow);
    BattleViewInput_DeleteMoveTypeIcons(work);
    BattleViewInput_DeleteStruggleActor(work);
    BattleViewInput_DeleteBallSlideActors(work);
    GFL_BGSystemFillScriptArea(4, 0, 32, 2, 32, 32, 0);
    PaletteFade_RestartFade(work->paletteFade, 2, 0x3e00, 0, 0, 0, 0, work->tcbManager);
    PaletteFade_RestartFade(work->paletteFade, 8, 0x700, 0, 0, 0, 0, work->tcbManager);
}

// The text color of a move's PP count
static s32 BattleViewInput_GetPPColor(s32 pp, s32 maxPP) {
    if (pp == 0) {
        return PRINT_COLOR(7, 8, 0);
    }
    if (maxPP == pp) {
        return PRINT_COLOR(1, 2, 0);
    }
    if (maxPP <= 2) {
        if (pp == 1) {
            return PRINT_COLOR(5, 6, 0);
        }
    } else if (maxPP <= 7) {
        switch (pp) {
        case 1:
            return PRINT_COLOR(5, 6, 0);
        case 2:
            return PRINT_COLOR(3, 4, 0);
        }
    } else {
        if (pp <= maxPP / 4) {
            return PRINT_COLOR(5, 6, 0);
        }
        if (pp <= maxPP / 2) {
            return PRINT_COLOR(3, 4, 0);
        }
    }
    return PRINT_COLOR(1, 2, 0);
}

// Creates the party icons of the mons on the field, with windows around the ones not selected
static void BattleViewInput_CreatePartyIcons(BattleViewInput *work, const BattleViewInputCommandParam *param) {
    int count;
    ArcTool *arc;
    int i;
    int windows;
    BattleViewInputSimpleTask *data;
    s16 x;
    s16 y;

    count = (work->rule == BTL_STYLE_ROTATION) ? 2 : work->rule + 1;
    windows = 0;
    if (work->rule == BTL_STYLE_SINGLE || work->rule == BTL_STYLE_ROTATION) {
        return;
    }
    arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEICON, HEAPID_TAIL(work->heapId));
    work->iconCellAnims =
        CellActorSystem_LoadCellAnims(arc, PokemonIcon_GetCellFile_Sub(), getOBJTileMapping_SubEng(), work->heapId);
    work->iconPalette =
        CellActorSystem_LoadPlttEx(arc, PokemonIcon_GetPaletteFile(), CELL_ACTOR_VRAM_SUB, 0x160, work->heapId);
    PaletteFade_LoadFromVRAM(work->paletteFade, PALFADE_VRAM_SUB_OBJ,
                             (u16)(CellActorSystem_GetPlttVramAddr(work->iconPalette, TRUE) >> 1), 0x60);
    G2S_SetWnd0Position(1, 0, 0, 0);
    G2S_SetWnd1Position(1, 0, 0, 0);
    if (count > 1) {
        data =
            GFL_HeapAllocate(HEAPID_TAIL(work->heapId), sizeof(BattleViewInputSimpleTask), FALSE, "btlv_input.c", 5294);
        data->work = work;
        data->value = count;
        BattleViewInput_AddTask(work, GFL_VBlankTCBAdd(BattleViewInput_WindowDarkenTask, data, 0), NULL);
    }
    for (i = 0; i < count; i++) {
        if (param->species[i] == 0) {
            continue;
        }
        work->iconChars[i] = CellActorSystem_LoadChars(
            arc, PokemonParty_GetIconIndex(param->species[i], param->forms[i], param->sexes[i], FALSE), FALSE,
            CELL_ACTOR_VRAM_SUB, work->heapId);
        work->iconActors[i].actor =
            CellActor_Create(work->iconUnit, work->iconChars[i], work->iconPalette, work->iconCellAnims, &ACTOR_SETUP,
                             CELL_ACTOR_SURFACE_SUB, work->heapId);
        CellActor_SetSurfacePosition(work->iconActors[i].actor, &PARTY_ICON_POSITION[work->rule][i],
                                     CELL_ACTOR_SURFACE_SUB);
        CellActor_SetAutoAnim(work->iconActors[i].actor, TRUE);
        if (param->pokemonPosition == i) {
            CellActor_SetSequence(work->iconActors[i].actor, 1);
        } else if (windows == 0) {
            x = PARTY_ICON_POSITION[work->rule][i].x;
            y = PARTY_ICON_POSITION[work->rule][i].y;
            G2S_SetWnd0Position(x - 16, y - 16, x + 16, y + 16);
            windows++;
        } else {
            x = PARTY_ICON_POSITION[work->rule][i].x;
            y = PARTY_ICON_POSITION[work->rule][i].y;
            G2S_SetWnd1Position(x - 16, y - 16, x + 16, y + 16);
        }
        CellActor_SetPalette(work->iconActors[i].actor,
                             PokemonIcon_GetPalette(param->species[i], param->forms[i], param->sexes[i], FALSE), 0);
    }
    GFL_ArcToolFree(arc);
}

// Frees the party icons and their resources; a task clears their windows when any was freed
static void BattleViewInput_DeletePartyIcons(BattleViewInput *work) {
    BattleViewInputSimpleTask *data;
    BOOL none;
    int i;

    none = TRUE;
    for (i = 0; i < 3; i++) {
        if (work->iconActors[i].actor != NULL) {
            CellActor_Delete(work->iconActors[i].actor);
            CellActorSystem_FreeChars(work->iconChars[i]);
            work->iconActors[i].actor = NULL;
            work->iconChars[i] = -1;
            none = FALSE;
        }
    }
    if (work->iconCellAnims != -1) {
        CellActorSystem_FreeCellAnims(work->iconCellAnims);
        work->iconCellAnims = -1;
    }
    if (work->iconPalette != -1) {
        CellActorSystem_FreePltt(work->iconPalette);
        work->iconPalette = -1;
    }
    if (!none) {
        data =
            GFL_HeapAllocate(HEAPID_TAIL(work->heapId), sizeof(BattleViewInputSimpleTask), FALSE, "btlv_input.c", 5403);
        data->work = work;
        BattleViewInput_AddTask(work, GFL_VBlankTCBAdd(BattleViewInput_WindowClearTask, data, 0), NULL);
    }
}

// Shows or hides the party icons
static void BattleViewInput_SetPartyIconsActive(BattleViewInput *work, BOOL active) {
    CellActorUnit_SetActive(work->iconUnit, active);
}

// Creates the two actors of the ball count's slide for the ball index and starts its task
static void BattleViewInput_CreateBallSlideActors(BattleViewInput *work, int index) {
    const u32 palettes[5] = { 0, 1, 3, 2, 1 };
    const u32 xs[5] = { 5, 5, 1, 1, 1 };
    const u32 ys[5] = { -12, -12, -8, -8, -12 };
    CellActorPosition pos;
    BattleViewInputWorkTask *data;

    if (index == 0) {
        return;
    }
    work->ballSlideActors[0] = CellActor_Create(work->ballSlideUnit, work->chars, work->palette, work->cellAnims,
                                                &ACTOR_SETUP, CELL_ACTOR_SURFACE_SUB, work->heapId);
    pos.x = xs[index - 1] + 304;
    pos.y = ys[index - 1] + 32;
    CellActor_SetSurfacePosition(work->ballSlideActors[0], &pos, CELL_ACTOR_SURFACE_SUB);
    CellActor_SetAutoAnim(work->ballSlideActors[0], TRUE);
    CellActor_SetSequence(work->ballSlideActors[0], index + 14);
    work->ballSlideActors[1] = CellActor_Create(work->ballSlideUnit, work->chars, work->palette, work->cellAnims,
                                                &ACTOR_SETUP, CELL_ACTOR_SURFACE_SUB, work->heapId);
    pos.x = 304;
    pos.y = 32;
    CellActor_SetSurfacePosition(work->ballSlideActors[1], &pos, CELL_ACTOR_SURFACE_SUB);
    CellActor_SetAutoAnim(work->ballSlideActors[1], TRUE);
    CellActor_SetSequence(work->ballSlideActors[1], 14);
    CellActor_SetPalette(work->ballSlideActors[1], (u8)palettes[index - 1], 0);
    data = GFL_HeapAllocate(HEAPID_TAIL(work->heapId), sizeof(BattleViewInputWorkTask), FALSE, "btlv_input.c", 5461);
    data->work = work;
    BattleViewInput_AddTask(work, GFL_TCBManagerAddTask(work->tcbManager, BattleViewInput_SlideActorsLeftTask, data, 0),
                            BattleViewInput_SlideActorsLeftEnd);
    work->subTaskCount++;
}

// Frees the slide's actors
static void BattleViewInput_DeleteBallSlideActors(BattleViewInput *work) {
    int i;

    for (i = 0; i < 2; i++) {
        if (work->ballSlideActors[i] != NULL) {
            CellActor_Delete(work->ballSlideActors[i]);
            work->ballSlideActors[i] = NULL;
        }
    }
}

// Creates the six party icons of one side of the party screen, in a row
static void BattleViewInput_CreatePokemonListIcons(BattleViewInput *work, int side) {
    BattleViewInputActor *actors;
    CellActorPosition pos;
    int step;
    int base;
    int i;

    if (side == 1) {
        actors = work->pokemonActors[1];
        pos.x = 148;
        pos.y = 48;
        step = -8;
        base = 4;
    } else {
        actors = work->pokemonActors[0];
        pos.x = 88;
        pos.y = 136;
        step = 16;
        base = 0;
    }
    for (i = 0; i < 6; i++) {
        actors[i].actor = CellActor_Create(work->pokemonUnit, work->chars, work->palette, work->cellAnims, &ACTOR_SETUP,
                                           CELL_ACTOR_SURFACE_SUB, work->heapId);
        CellActor_SetSurfacePosition(actors[i].actor, &pos, CELL_ACTOR_SURFACE_SUB);
        CellActor_SetAutoAnim(actors[i].actor, TRUE);
        CellActor_SetSequence(actors[i].actor, base + work->pokemonEntries[side][i].iconAnim);
        pos.x += step;
    }
}

// Frees both sides' party icons
static void BattleViewInput_DeletePokemonListIcons(BattleViewInput *work) {
    BattleViewInputActor *actors;
    int side;
    int i;

    for (side = 0; side < 2; side++) {
        actors = (side != 0) ? work->pokemonActors[1] : work->pokemonActors[0];
        for (i = 0; i < 6; i++) {
            if (actors[i].actor != NULL) {
                CellActor_Delete(actors[i].actor);
                actors[i].actor = NULL;
            }
        }
    }
}

// Creates the six hidden cursor actors
static void BattleViewInput_CreateCursorActors(BattleViewInput *work) {
    const u32 sequences[6] = { 0, 2, 1, 3, 1, 3 };
    int i;

    for (i = 0; i < 6; i++) {
        work->cursorActors[i].actor = CellActor_Create(work->cursorUnit, work->chars2, work->palette, work->cellAnims2,
                                                       &ACTOR_SETUP, CELL_ACTOR_SURFACE_SUB, work->heapId);
        CellActor_SetAutoAnim(work->cursorActors[i].actor, TRUE);
        CellActor_SetSequence(work->cursorActors[i].actor, sequences[i]);
        CellActor_SetVisible(work->cursorActors[i].actor, FALSE);
    }
}

// Frees the cursor actors
static void BattleViewInput_DeleteCursorActors(BattleViewInput *work) {
    int i;

    for (i = 0; i < 6; i++) {
        if (work->cursorActors[i].actor != NULL) {
            CellActor_Delete(work->cursorActors[i].actor);
            work->cursorActors[i].actor = NULL;
        }
    }
}

// Frees the move tiles' type icons
static void BattleViewInput_DeleteMoveTypeIcons(BattleViewInput *work) {
    int i;

    for (i = 0; i < 4; i++) {
        if (work->moveActors[i] != NULL) {
            CellActor_Delete(work->moveActors[i]);
            work->moveActors[i] = NULL;
        }
    }
}

static void BattleViewInput_CreateStruggleActor(BattleViewInput *work) {
    CellActorPosition pos;
    NNSG2dImageProxy proxy;
    u8 letter, shadow, background;
    s32 width, tiles;
    StringBuf *stringBuffer;
    StringBuf *src;
    WordSet *wordSet;
    GFLBitmap *bitmap;
    u8 *pixels;
    int i;
    void *vram = G2S_GetOBJCharPtr();

    work->struggleActor = CellActor_Create(work->struggleUnit, work->chars, work->palette, work->cellAnims,
                                           &ACTOR_SETUP, CELL_ACTOR_SURFACE_SUB, work->heapId);
    pos.x = 128;
    pos.y = 80;
    CellActor_SetSurfacePosition(work->struggleActor, &pos, CELL_ACTOR_SURFACE_SUB);
    CellActor_SetAutoAnim(work->struggleActor, TRUE);
    CellActor_SetSequence(work->struggleActor, 20);

    stringBuffer = GFL_StringBufCreate(16, work->heapId);
    src = GFL_MessageDataLoadStringBufferNew(work->messageData, BattleViewInput_Text_Empty);
    wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
    bitmap = GFL_BitmapCreate(14, 4, 0x20, work->heapId);
    GFL_BitmapFill(bitmap, 0);
    GFL_TextRndGetGlobalColors(&letter, &shadow, &background);
    GFL_TextRndUpdateColorIndexLUT(14, 10, 0);
    loadMoveNameToStringBuffer(wordSet, 0, MOVE_STRUGGLE);
    GFL_WordSetFormatStringBuffer(wordSet, stringBuffer, src);
    BattleViewInput_GetStringWidth(stringBuffer, work->font, &width, &tiles);
    GFL_TextRendererDrawToBitmap(bitmap, 56 - width / 2, 8, stringBuffer, work->font);
    GFL_TextRndUpdateColorIndexLUT(letter, shadow, background);

    pixels = GFL_BitmapGetPixelData(bitmap);
    CellActor_GetImageProxy(work->struggleActor, &proxy);
    for (i = 0; i < 4; i++) {
        MI_CpuCopy16(
            &pixels[i * 0x1c0],
            (void *)((u32)vram + (0xde + i * 8) * 0x20 + proxy.vramLocation.baseAddrOfVram[NNS_G2D_VRAM_TYPE_2DSUB]),
            0x100);
        MI_CpuCopy16(
            &pixels[i * 0x1c0 + 0x100],
            (void *)((u32)vram + (0xfe + i * 4) * 0x20 + proxy.vramLocation.baseAddrOfVram[NNS_G2D_VRAM_TYPE_2DSUB]),
            0x80);
        MI_CpuCopy16(
            &pixels[i * 0x1c0 + 0x180],
            (void *)((u32)vram + (0x10e + i * 2) * 0x20 + proxy.vramLocation.baseAddrOfVram[NNS_G2D_VRAM_TYPE_2DSUB]),
            0x40);
    }

    GFL_StringBufFree(stringBuffer);
    GFL_StringBufFree(src);
    GFL_WordSetSystemFree(wordSet);
    GFL_BitmapFree(bitmap);
}

static void BattleViewInput_DeleteStruggleActor(BattleViewInput *work) {
    if (work->struggleActor != NULL) {
        CellActor_Delete(work->struggleActor);
        work->struggleActor = NULL;
    }
}

// Reads the keys for a screen: moves the cursor along its stops and returns the stop's result when A or B is
// pressed, or result as it came in. lastStops lists the stops the cursor may come back to. noMoveInfo says that a
// move's information can't be shown with L held
static s32 BattleViewInput_KeyInput(BattleViewInput *work, const BattleViewInputButtonSet *set,
                                    const BattleViewInputKeyStop *stops, const u8 *lastStops, s32 result,
                                    BOOL noMoveInfo) {
    int pressed = GCTX_HIDGetPressedKeys();
    u32 held = GCTX_HIDGetHeldKeys();
    BOOL decided = FALSE;
    s8 next;

    if (!work->canCancel) {
        pressed &= ~PAD_BUTTON_B;
    }
    if (work->cursorRefresh) {
        work->cursorRefresh = 0;
        BattleViewInput_RestoreKeyCursor(work);
        BattleViewInput_UpdateKeyCursorActors(work, set->rects, stops);
        CellActorUnit_SetActive(work->cursorUnit, TRUE);
    }
    if (result != -1) {
        *work->keyCursorFlag = 0;
        work->cursor = 0;
        work->previousCursor = INPUT_CURSOR_UNSET;
        BattleViewInput_UpdateKeyCursorActors(work, set->rects, stops);
        return result;
    }

    if (pressed != 0) {
        if (*work->keyCursorFlag != 0) {
            const BattleViewInputKeyStop *stop;

            next = KEY_CURSOR_NONE;
            stop = &stops[work->cursor];

            switch (pressed) {
            case PAD_KEY_UP:
                next = stop->up;
                break;
            case PAD_KEY_DOWN:
                next = stop->down;
                break;
            case PAD_KEY_LEFT:
                next = stop->left;
                break;
            case PAD_KEY_RIGHT:
                next = stop->right;
                break;
            case PAD_BUTTON_B:
                if (stop->b < 0) {
                    if (work->laterPokemon == 1) {
                        next = -stop->b;
                    }
                } else {
                    next = stop->b;
                }
                break;
            }

            if (pressed == PAD_BUTTON_A) {
                result = stop->a;
                if (!(result < 4 && (held & PAD_BUTTON_L) && work->screen == BATTLE_VIEW_INPUT_SCREEN_ROTATION &&
                      (noMoveInfo == 1 || work->noUsableMove == 1)) &&
                    !(result < 4 && (held & PAD_BUTTON_L) && work->screen == BATTLE_VIEW_INPUT_SCREEN_MOVES &&
                      noMoveInfo == 1)) {
                    if (work->buttonEnabled[result] == 1) {
                        if (!BattleViewInput_IsCancelButton(work, set, result)) {
                            BattleViewInput_PlayDecideSE(work);
                        } else {
                            BattleViewInput_PlayCancelSE(work);
                        }
                        decided = TRUE;
                    } else if (result < 4 && (held & PAD_BUTTON_L) && work->screen == BATTLE_VIEW_INPUT_SCREEN_MOVES &&
                               work->moveExists[result] == 1) {
                        BattleViewInput_PlayDecideSE(work);
                    }
                }
            } else if (next != KEY_CURSOR_NONE) {
                BattleViewInput_PlayCursorSE(work);
                if (next < 0) {
                    if (-next != work->previousCursor && work->previousCursor != INPUT_CURSOR_UNSET) {
                        next = work->previousCursor;
                    } else {
                        next *= -1;
                    }
                } else if (next & KEY_CURSOR_LAST) {
                    int i = 0;

                    next &= ~KEY_CURSOR_LAST;
                    for (; lastStops[i] != INPUT_RETURN_STOPS_END; i++) {
                        if (work->previousCursor == lastStops[i]) {
                            next = work->previousCursor;
                            break;
                        }
                    }
                }
                work->previousCursor = work->cursor;
                work->cursor = next;
                if (pressed == PAD_BUTTON_B) {
                    if (next != INPUT_CURSOR_UNSET) {
                        BattleViewInput_PlayCancelSE(work);
                    }
                    result = next;
                    decided = TRUE;
                }
            }
        } else if (pressed & (PAD_BUTTON_A | PAD_BUTTON_B | PAD_BUTTON_X | PAD_BUTTON_Y | PAD_PLUS_KEY_MASK)) {
            *work->keyCursorFlag = 1;
            BattleViewInput_RestoreKeyCursor(work);
            BattleViewInput_PlayCursorSE(work);
        }
        BattleViewInput_UpdateKeyCursorActors(work, set->rects, stops);
    }

    if (decided == TRUE) {
        switch (work->screen) {
        case BATTLE_VIEW_INPUT_SCREEN_MOVES:
            if (!BattleViewInput_IsCancelButton(work, set, work->cursor)) {
                work->lastMove[work->pokemonIndex] = work->moves[work->cursor];
            }
            // fallthrough
        case BATTLE_VIEW_INPUT_SCREEN_COMMAND:
        case BATTLE_VIEW_INPUT_SCREEN_ROTATION:
            if (!BattleViewInput_IsCancelButton(work, set, work->cursor)) {
                work->lastCursor[work->pokemonIndex][work->screen] = work->cursor;
            }
            work->selectionLocked = 1;
            break;
        case BATTLE_VIEW_INPUT_SCREEN_TARGET:
            if (!BattleViewInput_IsCancelButton(work, set, result)) {
                work->lastCursor[work->pokemonIndex][work->screen] =
                    work->cursor | (work->lastCursor[work->pokemonIndex][BATTLE_VIEW_INPUT_SCREEN_MOVES] << 4);
            }
            work->selectionLocked = 1;
            break;
        }
        work->cursor = 0;
        work->previousCursor = INPUT_CURSOR_UNSET;
        work->cursorRefresh = 1;
        CellActorUnit_SetActive(work->cursorUnit, FALSE);
    }
    return result;
}

// Keys of the yes / no screen: 0 for left, 1 for right, 2 for B
static s32 BattleViewInput_YesNoKeyInput(BattleViewInput *work) {
    u32 keys = GCTX_HIDGetTypedKeys();

    if (keys & PAD_BUTTON_B) {
        BattleViewInput_PlayCancelSE(work);
        return INPUT_CHOICE_CANCEL;
    }
    if (keys & PAD_KEY_LEFT) {
        BattleViewInput_PlayDecideSE(work);
        return INPUT_CHOICE_LEFT;
    }
    if (keys & PAD_KEY_RIGHT) {
        BattleViewInput_PlayDecideSE(work);
        return INPUT_CHOICE_RIGHT;
    }
    return -1;
}

// Puts the cursor actors on the corners of the current stop's rectangles
static void BattleViewInput_UpdateKeyCursorActors(BattleViewInput *work, const TouchRect *rects,
                                                  const BattleViewInputKeyStop *stops) {
    CellActorPosition pos;
    int i;

    for (i = 0; i < 6; i++) {
        s8 corner = stops[work->cursor].corners[i];

        if (corner >= 0) {
            const TouchRect *rect = &rects[corner];

            switch (i) {
            case INPUT_CURSOR_TOP_LEFT:
                pos.x = rect->left;
                pos.y = rect->top;
                break;
            case INPUT_CURSOR_TOP_RIGHT:
                pos.x = rect->right;
                pos.y = rect->top;
                break;
            case INPUT_CURSOR_BOTTOM_LEFT:
                pos.x = rect->left;
                pos.y = rect->bottom;
                break;
            case INPUT_CURSOR_BOTTOM_RIGHT:
                pos.x = rect->right;
                pos.y = rect->bottom;
                break;
            case INPUT_CURSOR_EXTRA_BOTTOM_LEFT:
                pos.x = rect->left;
                pos.y = rect->bottom;
                break;
            case INPUT_CURSOR_EXTRA_BOTTOM_RIGHT:
                pos.x = rect->right;
                pos.y = rect->bottom;
                break;
            }
            CellActor_SetVisible(work->cursorActors[i].actor, *work->keyCursorFlag);
            CellActor_SetSurfacePosition(work->cursorActors[i].actor, &pos, CELL_ACTOR_SURFACE_SUB);
        } else {
            CellActor_SetVisible(work->cursorActors[i].actor, FALSE);
        }
    }
}

// Starts the flash of a pressed button and locks the input until it ends. Returns -1, or index when there are no
// rows to flash
static s32 BattleViewInput_StartPressFlash(BattleViewInput *work, s32 index, s32 rows) {
    BattleViewInputFlashWork *flash;
    TCB *task;
    BOOL lock;

    if (rows < 0) {
        return index;
    }
    if ((GCTX_HIDGetHeldKeys() & PAD_BUTTON_L) && index < 4 &&
        (work->screen == BATTLE_VIEW_INPUT_SCREEN_MOVES || work->screen == BATTLE_VIEW_INPUT_SCREEN_ROTATION)) {
        work->pressedButton = index | BATTLE_VIEW_INPUT_MOVE_INFO_FLAG;
    } else {
        work->pressedButton = index;
    }

    flash = GFL_HeapAllocate(HEAPID_TAIL(work->heapId), sizeof(BattleViewInputFlashWork), FALSE, "btlv_input.c", 6107);
    lock = FALSE;
    if (!(rows & 0x10000)) {
        lock = TRUE;
    }
    work->inputLocked = lock;
    flash->work = work;
    flash->seq = INPUT_PRESS_FLASH_START;
    flash->rows = rows & 0xffff;
    if (work->noUsableMove == 1 && flash->rows == 0) {
        flash->objOnly = TRUE;
    } else {
        flash->objOnly = FALSE;
    }
    task = GFL_TCBManagerAddTask(work->tcbManager, BattleViewInput_PressFlashTask, flash, 0);
    BattleViewInput_AddTask(work, task, BattleViewInput_PressFlashEnd);
    return -1;
}

static void BattleViewInput_PressFlashTask(TCB *tcb, void *data) {
    BattleViewInputFlashWork *flash = data;

    switch (flash->seq) {
    case INPUT_PRESS_FLASH_START:
        if (flash->objOnly == 1) {
            PaletteFade_StartFade(flash->work->paletteFade, 8, 2, 0, 0, 8, 0x7fff, flash->work->tcbManager);
        } else {
            PaletteFade_StartFade(flash->work->paletteFade, 2, flash->rows, 0, 0, 8, 0x7fff, flash->work->tcbManager);
        }
        flash->seq++;
        break;
    case INPUT_PRESS_FLASH_WAIT_BRIGHT:
        if (PaletteFade_GetActiveMask(flash->work->paletteFade) == 0) {
            if (flash->objOnly == 1) {
                PaletteFade_StartFade(flash->work->paletteFade, 8, 2, 0, 8, 0, 0x7fff, flash->work->tcbManager);
            } else {
                PaletteFade_StartFade(flash->work->paletteFade, 2, flash->rows, 0, 8, 0, 0x7fff,
                                      flash->work->tcbManager);
            }
            flash->seq++;
        }
        break;
    case INPUT_PRESS_FLASH_WAIT_RESTORE:
        if (PaletteFade_GetActiveMask(flash->work->paletteFade) == 0) {
            BattleViewInput_EndTask(flash->work, tcb);
        }
        break;
    }
}

static void BattleViewInput_PressFlashEnd(TCB *tcb) {
    BattleViewInputFlashWork *flash = GFL_TCBGetData(tcb);

    flash->work->inputLocked = 0;
}

// Prints the Wonder Launcher's points, from the command's parameter, into the small window
static void BattleViewInput_PrintLauncherPoints(BattleViewInput *work, BattleViewInputCommandParam *param) {
    u8 letter, shadow, background;
    s32 width, tiles;
    WordSet *wordSet;
    StringBuf *stringBuffer;
    StringBuf *src;

    if (!BattleViewEffect_IsShooterEnabled()) {
        return;
    }
    wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
    stringBuffer = GFL_StringBufCreate(6, work->heapId);
    src = GFL_MessageDataLoadStringBufferNew(work->messageData, BattleViewInput_Text_Empty_8);
    GFL_TextRndGetGlobalColors(&letter, &shadow, &background);
    GFL_TextRndUpdateColorIndexLUT(1, 2, 0);
    WordSetNumber(wordSet, 0, param->launcherPoints, 2, 0, TRUE);
    GFL_WordSetFormatStringBuffer(wordSet, stringBuffer, src);
    BattleViewInput_GetStringWidth(stringBuffer, work->font, &width, &tiles);
    GFL_TextRendererDrawToBitmap(work->subBitmap, 12 - width / 2, 0, stringBuffer, work->font);
    GFL_TextRndUpdateColorIndexLUT(letter, shadow, background);
    GFL_WordSetSystemFree(wordSet);
    GFL_StringBufFree(src);
    GFL_StringBufFree(stringBuffer);
}

static void BattleViewInput_StartFingerCursor(BattleViewInput *work) {
    BattleViewEffect_RestartIdleEffect(BATTLE_VIEW_IDLE_EFFECT_COMMAND);
    BattleViewEffect_ZoomCamera(work->pokemonPosition, BATTLE_VIEW_EFFECT_ZOOM_MOVE, 10, 0, 8);
}

// Forgets the Pokémon's cursor stops when it changed
static void BattleViewInput_ForgetCursorOnPokemonChange(BattleViewInput *work) {
    BOOL changed = BattleViewGauge_CheckChanged(BattleViewEffect_GetGauge(), work->pokemonPosition);

    if ((changed | BattleViewMultiCellSprite_CheckChanged(BattleViewEffect_GetMultiCellSprite(),
                                                          work->pokemonPosition)) == TRUE) {
        int i;

        for (i = 0; i < 8; i++) {
            work->lastCursor[work->pokemonIndex][i] = 0;
        }
    }
}

static void BattleViewInput_AddTask(BattleViewInput *work, TCB *task, void (*endFunction)(TCB *tcb)) {
    int slot = BattleViewInput_FreeTaskSlot(work);

    work->tasks[slot] = task;
    work->taskEndFuncs[slot] = endFunction;
}

static int BattleViewInput_FindTask(BattleViewInput *work, TCB *task) {
    int i;

    for (i = 0; i < INPUT_TASK_CAPACITY; i++) {
        if (work->tasks[i] == task) {
            break;
        }
    }
    return i;
}

static void BattleViewInput_EndTask(BattleViewInput *work, TCB *task) {
    int slot = BattleViewInput_FindTask(work, task);
    void *data;

    if (task == NULL) {
        return;
    }
    data = GFL_TCBGetData(task);
    if (work->taskEndFuncs[slot] != NULL) {
        work->taskEndFuncs[slot](task);
    }
    if (data != NULL) {
        GFL_HeapFree(data);
    }
    GFL_TCBRemove(task);
    work->tasks[slot] = NULL;
    work->taskEndFuncs[slot] = NULL;
}

// A free slot, ending the first task when there is none
static int BattleViewInput_FreeTaskSlot(BattleViewInput *work) {
    int i;

    for (i = 0; i < INPUT_TASK_CAPACITY; i++) {
        if (work->tasks[i] == NULL) {
            break;
        }
    }
    if (i == INPUT_TASK_CAPACITY) {
        BattleViewInput_EndTask(work, work->tasks[0]);
        i = 0;
    }
    return i;
}

static void BattleViewInput_EndAllTasks(BattleViewInput *work) {
    int i;

    for (i = 0; i < INPUT_TASK_CAPACITY; i++) {
        if (work->tasks[i] != NULL) {
            BattleViewInput_EndTask(work, work->tasks[i]);
        }
    }
}

// Whether a rectangle is a cancel, which forgets the cursor stop of a later Pokémon's command screen
static BOOL BattleViewInput_IsCancelButton(BattleViewInput *work, const BattleViewInputButtonSet *set, u32 index) {
    BOOL cancel;

    if (!work->laterPokemon || work->screen != BATTLE_VIEW_INPUT_SCREEN_COMMAND) {
        return set->flags[index] & BATTLE_VIEW_INPUT_FLAG_CANCEL;
    }
    cancel = (set->flags[index] & BATTLE_VIEW_INPUT_FLAG_LATER_CANCEL) >> 1;
    if (cancel == 1) {
        work->lastCursor[work->pokemonIndex][work->screen] = 0;
    }
    return cancel;
}

// Puts the cursor on the stop remembered for the screen
static void BattleViewInput_RestoreKeyCursor(BattleViewInput *work) {
    switch (work->screen) {
    case BATTLE_VIEW_INPUT_SCREEN_MOVES:
        if (work->lastMove[work->pokemonIndex] != work->moves[work->lastCursor[work->pokemonIndex][work->screen]]) {
            work->lastCursor[work->pokemonIndex][BATTLE_VIEW_INPUT_SCREEN_TARGET] = 0;
        }
        // fallthrough
    case BATTLE_VIEW_INPUT_SCREEN_COMMAND:
    case BATTLE_VIEW_INPUT_SCREEN_ROTATION:
        work->cursor = work->lastCursor[work->pokemonIndex][work->screen];
        break;
    case BATTLE_VIEW_INPUT_SCREEN_TARGET:
        if ((work->lastCursor[work->pokemonIndex][work->screen] & 0xf0) >> 4 ==
            work->lastCursor[work->pokemonIndex][BATTLE_VIEW_INPUT_SCREEN_MOVES]) {
            work->cursor = work->lastCursor[work->pokemonIndex][work->screen];
        } else {
            work->cursor = 0;
        }
        break;
    default:
        work->cursor = 0;
        break;
    }
}

// Loads the saved palette row darkened when the bag can't be used, except in the capture demo
static void BattleViewInput_LoadDarkPalette(BattleViewInput *work) {
    u16 colors[16];

    if (BattleSetup_GetBattleType(BattleViewEffect_GetMainModule()) != BTL_TYPE_CAPTURE_DEMO &&
        !BattleViewEffect_IsBagEnabled()) {
        BlendColors(work->savedPalette, colors, 16, 8, 0);
        PaletteFade_LoadData(BattleViewEffect_GetPaletteFade(), colors, PALFADE_BUFFER_SUB_BG, 0x20, 0x20);
    }
}

static void BattleViewInput_RestoreSavedPalette(BattleViewInput *work) {
    if (work->inBattle == 1) {
        PaletteFade_LoadData(BattleViewEffect_GetPaletteFade(), work->savedPalette, PALFADE_BUFFER_SUB_BG, 0x20, 0x20);
    }
}

// The command screen's button map: with a back button for a later Pokémon, with SHIFT on a triple battle's side
// position, with LAUNCHER when the Wonder Launcher is on
static u32 BattleViewInput_ChooseButtonMap(BattleViewInput *work) {
    if (!work->laterPokemon) {
        if (work->rule == BTL_STYLE_TRIPLE) {
            if (BattleViewEffect_GetState() == 1) {
                if (work->pokemonPosition == BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_PLAYER_2) {
                    return BattleViewInput_FileId(369, work);
                }
                return BattleViewInput_FileId(363, work);
            }
            if (work->pokemonPosition == BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_PLAYER_2) {
                return BattleViewInput_FileId(361, work);
            }
            return BattleViewInput_FileId(362, work);
        }
        if (BattleViewEffect_GetState() == 1) {
            return BattleViewInput_FileId(369, work);
        }
        return BattleViewInput_FileId(361, work);
    }
    if (work->rule == BTL_STYLE_TRIPLE && work->pokemonPosition != BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_PLAYER_2) {
        if (BattleViewEffect_GetState() == 1) {
            return BattleViewInput_FileId(371, work);
        }
        return BattleViewInput_FileId(365, work);
    }
    if (BattleViewEffect_GetState() == 1) {
        return BattleViewInput_FileId(370, work);
    }
    return BattleViewInput_FileId(364, work);
}

// Whether sounds play
static BOOL BattleViewInput_SoundsEnabled(BattleViewInput *work) {
    if (work->screen != BATTLE_VIEW_INPUT_SCREEN_RECORDER && work->battleType == BTL_TYPE_COMM) {
        if (work->multiMode == BATTLE_MULTI_MODE_NET_VS_AI) {
            return TRUE;
        }
        return FALSE;
    }
    return TRUE;
}

static void BattleViewInput_PlayOpenSE(BattleViewInput *work) {
    if (BattleViewInput_SoundsEnabled(work)) {
        GFL_SoundSEPlay(SEQ_SE_OPEN2);
    }
}

static void BattleViewInput_PlayCursorSE(BattleViewInput *work) {
    if (BattleViewInput_SoundsEnabled(work)) {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
    }
}

static void BattleViewInput_PlayDecideSE(BattleViewInput *work) {
    if (BattleViewInput_SoundsEnabled(work)) {
        GFL_SoundSEPlay(SEQ_SE_DECIDE2);
    }
}

static void BattleViewInput_PlayCancelSE(BattleViewInput *work) {
    if (BattleViewInput_SoundsEnabled(work)) {
        GFL_SoundSEPlay(SEQ_SE_CANCEL2);
    }
}

static void BattleViewInput_PlayRotationSE(BattleViewInput *work) {
    if (BattleViewInput_SoundsEnabled(work)) {
        GFL_SoundSEPlay(SEQ_SE_ROTATION_S);
    }
}

static void BattleViewInput_PlayDecideSE2(BattleViewInput *work) {
    if (BattleViewInput_SoundsEnabled(work)) {
        GFL_SoundSEPlay(SEQ_SE_DECIDE2);
    }
}

static void BattleViewInput_PlayBeepSE(BattleViewInput *work) {
    if (BattleViewInput_SoundsEnabled(work)) {
        GFL_SoundSEPlay(SEQ_SE_BEEP);
    }
}
