// The ROM names this file btlv_scd.c.
#include "battle/view/view_lower_screen.h"
#include "types.h"
#include "battle/battle_action.h"
#include "battle/battle_main.h"
#include "battle/battle_pokemon_param.h"
#include "battle/client/client.h"
#include "battle/select/select_position_pokemon.h"
#include "battle/view/view_core.h"
#include "battle/view/view_input.h"
#include "battle/view/view_multi_cell_sprite.h"
#include "constants/battle.h"
#include "constants/moves.h"
#include "constants/pokemon.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/text/text_string_buffer.h"
#include "move_effect/move_effect_battle_view_effect.h"
#include "nitro/mi.h"
#include "pml/pml_move_tool.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_data.h"
#include "system/ui/ui_print_system.h"

#define NUMBER_PROCS 4

// The target screen's range for MOVE_TARGET_SELECTED when a move with MOVE_FLAG_DISTANT is used in a triple battle,
// after the move data's ranges
#define TARGET_RANGE_DISTANT 14

// The steps of the command screen: wait for a command, then, after Run, for the screen to close
enum {
    COMMAND_SEQUENCE_SELECT,
    COMMAND_SEQUENCE_WAIT_CLOSE,
};

// The steps of the yes/no screen: wait for the answer, then for the screen to close
enum {
    YES_NO_SEQUENCE_SELECT,
    YES_NO_SEQUENCE_WAIT_CLOSE,
};

// The steps of a forced quit of the input: wait for it to be idle, close the screen, wait for that, and end
enum {
    FORCE_QUIT_STEP_WAIT_INPUT,
    FORCE_QUIT_STEP_CLOSE,
    FORCE_QUIT_STEP_WAIT_CLOSE,
    FORCE_QUIT_STEP_DONE,
};

// The move screen's buttons after the four moves (the rotation screen's are numbered the same), and the bit the input
// sets on the button pressed with L held, which marks the action with BattleAction_SetMoveInfoFlag
enum {
    MOVE_BUTTON_BACK = BATTLE_VIEW_INPUT_MOVE_CANCEL,
    MOVE_BUTTON_SHIFT,
    MOVE_BUTTON_STRUGGLE = BATTLE_VIEW_INPUT_MOVE_STRUGGLE,
};
#define MOVE_BUTTON_L_HELD BATTLE_VIEW_INPUT_MOVE_INFO_FLAG

// The target screen's back button, after the panels of a double and of a triple battle
enum {
    TARGET_BUTTON_BACK_DOUBLE = 4,
    TARGET_BUTTON_BACK_TRIPLE = 6,
};

// How the target screen offers its targets: the mons to choose among, or all of a group
enum {
    TARGETS_SELECT,
    TARGETS_GROUP,
    TARGETS_SIDE,
};

// The positions a move can aim at, which the target screen shows. When a choice is to be made the count is in
// selectCount, and the positions are what the choice is among; otherwise count is the number the move hits
typedef struct BattleViewLowerScreenTargetList {
    u8 selectCount;
    u8 count;
    u8 kind; // TARGETS_GROUP or TARGETS_SIDE, when selectCount is 0
    u8 pos[6];
} BattleViewLowerScreenTargetList;

struct BattleViewLowerScreen {
    u8 unk00[8];
    Font *font;                            // 0x08
    StringBuf *stringBuffer;               // 0x0C 0x80 characters, never used
    BattleClient *client;                  // 0x10
    PrintQueue *printQueue;                // 0x14
    u8 unk18[8];                           // 0x18
    BattleViewSubProc procs[NUMBER_PROCS]; // 0x20 a stack of the procedures that are running; the last one runs
    u32 numberProcs;                       // 0x60
    u8 unk64[4];
    BattleViewSubProcFn moveSelectMain; // 0x68 what the move screens run, to go back to them
    BattleMon *mon;                     // 0x6C
    BattleAction *action;               // 0x70 the choice of the player
    u32 unk74;                          // 0x74 only cleared
    u8 unk78[4];
    BattleViewSelectTargetParam *targetParam; // 0x7C the mons of a rotation battle
    BattleViewLowerScreenTargetList targets;  // 0x80
    u8 targetChosen;                          // 0x89
    u8 moveRange;                             // 0x8A the move's target type
    u8 slot;                                  // 0x8B the number of the mon choosing this turn
    s8 fadeFrom;                              // 0x8C the fade's brightness, which nothing reads
    s8 fadeTo;                                // 0x8D
    s8 fadeStep;                              // 0x8E
    u8 keyCursorFlag;                         // 0x8F set by the input when the player uses the keys
    u8 lowerScreenState;                      // 0x90
    u8 shooterEnergy;                         // 0x91 the Wonder Launcher's points
    u8 step : 7;                              // 0x92 the step of the forced quit
    u8 forceQuit : 1;                         //      set while it runs
    u8 yesNoSequence;                         // 0x93
    u8 typeCount;                             // 0x94
    u32 typeMask;                             // 0x98
    u32 answer;                               // 0x9C the answer of the yes/no screen
    BOOL noCancel;                            // 0xA0
    u32 result;                               // 0xA4 the command, or the demo's end
    BattleViewCore *core;                     // 0xA8 only stored
    BattleMainModule *mainModule;             // 0xAC
    BattlePokemonCon *pokemonCon;             // 0xB0
    BattleParty *party;                       // 0xB4 the client's own
    HeapID heapId;                            // 0xB8
    BattleViewInput *input;                   // 0xBC
}; // size 0xC0

// The screens' buttons (the command screen's, the move screen's, its Shift variant for the side mons of a triple
// battle, yes or no, the recorder's, and the target screen's, by the user's position and the move's range), the
// cursor stops that go with them, and the tables of both by position and range. The target screen's are named after
// the battle, the range (as MOVE_TARGET_*: Single flashes each panel alone, Distant is TARGET_RANGE_DISTANT) and the
// user's place on the player's side, Left, Center or Right, where they differ by it. They are declared in the order
// that makes MWCC's size sort lay .rodata out as the game's
static const BattleViewInputKeyStop sTargetStopsTripleAll[2] = {
    { { 5, 1, 0, 4, -1, -1 }, KEY_CURSOR_NONE, 1, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 5, 6 },
    { { 6, 6, 6, 6, -1, -1 }, 0, KEY_CURSOR_NONE, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 6, 6 },
};
static const BattleViewInputKeyStop sTargetStopsDoubleUserOrAlly[3] = {
    { { 0, 0, 0, 0, -1, -1 }, KEY_CURSOR_NONE, 2, KEY_CURSOR_NONE, 1, 0, 4 },
    { { 2, 2, 2, 2, -1, -1 }, KEY_CURSOR_NONE, 2, 0, KEY_CURSOR_NONE, 2, 4 },
    { { 4, 4, 4, 4, -1, -1 }, -1, KEY_CURSOR_NONE, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 4, 4 },
};
static const BattleViewInputKeyStop sTargetStopsDoubleUserSide[2] = {
    { { 0, 2, 0, 2, -1, -1 }, KEY_CURSOR_NONE, 1, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 0, 4 },
    { { 4, 4, 4, 4, -1, -1 }, 0, KEY_CURSOR_NONE, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 4, 4 },
};
static const BattleViewInputKeyStop sTargetStopsTripleAllyCenter[3] = {
    { { 0, 0, 0, 0, -1, -1 }, KEY_CURSOR_NONE, 2, KEY_CURSOR_NONE, 1, 0, 6 },
    { { 4, 4, 4, 4, -1, -1 }, KEY_CURSOR_NONE, 2, 0, KEY_CURSOR_NONE, 4, 6 },
    { { 6, 6, 6, 6, -1, -1 }, -1, KEY_CURSOR_NONE, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 6, 6 },
};
static const BattleViewInputKeyStop sTargetStopsTripleAllAdjacentCenter[2] = {
    { { 5, 1, 0, 4, 4, 0 }, KEY_CURSOR_NONE, 1, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 5, 6 },
    { { 6, 6, 6, 6, -1, -1 }, 0, KEY_CURSOR_NONE, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 6, 6 },
};
static const BattleViewInputKeyStop sTargetStopsTripleFoes[2] = {
    { { 5, 1, 5, 1, -1, -1 }, KEY_CURSOR_NONE, 1, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 5, 6 },
    { { 6, 6, 6, 6, -1, -1 }, 0, KEY_CURSOR_NONE, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 6, 6 },
};
static const BattleViewInputKeyStop sTargetStopsTripleFoeLeft[3] = {
    { { 5, 5, 5, 5, -1, -1 }, KEY_CURSOR_NONE, 2, KEY_CURSOR_NONE, 1, 5, 6 },
    { { 3, 3, 3, 3, -1, -1 }, KEY_CURSOR_NONE, 2, 0, KEY_CURSOR_NONE, 3, 6 },
    { { 6, 6, 6, 6, -1, -1 }, -1, KEY_CURSOR_NONE, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 6, 6 },
};
static const BattleViewInputKeyStop sTargetStopsTripleAllAdjacentRight[2] = {
    { { 3, 1, 2, 2, -1, 1 }, KEY_CURSOR_NONE, 1, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 3, 6 },
    { { 6, 6, 6, 6, -1, -1 }, 0, KEY_CURSOR_NONE, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 6, 6 },
};
static const BattleViewInputKeyStop sTargetStopsTripleFoeCenter[4] = {
    { { 5, 5, 5, 5, -1, -1 }, KEY_CURSOR_NONE, 3, KEY_CURSOR_NONE, 1, 5, 6 },
    { { 3, 3, 3, 3, -1, -1 }, KEY_CURSOR_NONE, 3, 0, 2, 3, 6 },
    { { 1, 1, 1, 1, -1, -1 }, KEY_CURSOR_NONE, 3, 1, KEY_CURSOR_NONE, 1, 6 },
    { { 6, 6, 6, 6, -1, -1 }, -1, KEY_CURSOR_NONE, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 6, 6 },
};
static const BattleViewInputKeyStop sCommandStops[4] = {
    { { 0, 0, 0, 0, -1, -1 }, KEY_CURSOR_NONE, -1, 1, 2, 0, -3 },
    { { 1, 1, 1, 1, -1, -1 }, 0, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 3, 1, -3 },
    { { 2, 2, 2, 2, -1, -1 }, 0, KEY_CURSOR_NONE, 3, KEY_CURSOR_NONE, 2, -3 },
    { { 3, 3, 3, 3, -1, -1 }, 0, KEY_CURSOR_NONE, 1, 2, 3, -3 },
};
static const BattleViewInputKeyStop sTargetStopsTripleUserSide[2] = {
    { { 0, 4, 0, 4, -1, -1 }, KEY_CURSOR_NONE, 1, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 0, 6 },
    { { 6, 6, 6, 6, -1, -1 }, 0, KEY_CURSOR_NONE, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 6, 6 },
};
static const BattleViewInputKeyStop sTargetStopsTripleLeft[2] = {
    { { 0, 0, 0, 0, -1, -1 }, KEY_CURSOR_NONE, 1, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 0, 6 },
    { { 6, 6, 6, 6, -1, -1 }, 0, KEY_CURSOR_NONE, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 6, 6 },
};
static const BattleViewInputKeyStop sTargetStopsTripleAdjacentFoesRight[2] = {
    { { 3, 1, 3, 1, -1, -1 }, KEY_CURSOR_NONE, 1, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 3, 6 },
    { { 6, 6, 6, 6, -1, -1 }, 0, KEY_CURSOR_NONE, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 6, 6 },
};
static const BattleViewInputKeyStop sTargetStopsTripleAdjacentFoesLeft[2] = {
    { { 5, 3, 5, 3, -1, -1 }, KEY_CURSOR_NONE, 1, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 5, 6 },
    { { 6, 6, 6, 6, -1, -1 }, 0, KEY_CURSOR_NONE, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 6, 6 },
};
static const TouchRect sMoveRects[6] = {
    { 0x20, 0x50, 0x00, 0x80 }, { 0x20, 0x50, 0x80, 0xff }, { 0x50, 0x80, 0x00, 0x80 },
    { 0x50, 0x80, 0x80, 0xff }, { 0x90, 0xc0, 0xb0, 0xff }, { TOUCH_RECT_END, 0x00, 0x00, 0x00 },
};
static const TouchRect sCommandRects[5] = {
    { 0x18, 0x90, 0x00, 0xff }, { 0x90, 0xc0, 0x00, 0x50 },           { 0x90, 0xc0, 0xb0, 0xff },
    { 0x98, 0xc0, 0x58, 0xa8 }, { TOUCH_RECT_END, 0x00, 0x00, 0x00 },
};
static const TouchRect sTargetRectsDouble[6] = {
    { 0x58, 0x80, 0x00, 0x80 }, { 0x20, 0x58, 0x80, 0xff }, { 0x58, 0x80, 0x80, 0xff },
    { 0x20, 0x58, 0x00, 0x80 }, { 0x90, 0xc0, 0xb0, 0xff }, { TOUCH_RECT_END, 0x00, 0x00, 0x00 },
};
static const BattleViewInputKeyStop sTargetStopsDoubleSelectedLeft[4] = {
    { { 3, 3, 3, 3, -1, -1 }, KEY_CURSOR_NONE, 3, KEY_CURSOR_NONE, 1, 3, 4 },
    { { 1, 1, 1, 1, -1, -1 }, KEY_CURSOR_NONE, 2, 0, KEY_CURSOR_NONE, 1, 4 },
    { { 2, 2, 2, 2, -1, -1 }, 1, 3, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 2, 4 },
    { { 4, 4, 4, 4, -1, -1 }, -2, KEY_CURSOR_NONE, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 4, 4 },
};
static const BattleViewInputKeyStop sTargetStopsTripleAllAdjacentLeft[2] = {
    { { 5, 3, 5, 2, 2, -1 }, KEY_CURSOR_NONE, 1, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 5, 6 },
    { { 6, 6, 6, 6, -1, -1 }, 0, KEY_CURSOR_NONE, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 6, 6 },
};
static const s32 sTargetFlashRowsTripleSingle[7] = { 0x400, 0x200, 0x800, 0x100, 0x1000, 0x80, 0x10 };
static const s32 sTargetFlashRowsTripleAllAdjacentLeft[7] = { 0x980, 0x980, 0x980, 0x980, 0x980, 0x980, 0x10 };
static const s32 sTargetFlashRowsTripleAllAdjacentCenter[7] = { 0x1780, 0x1780, 0x1780, 0x1780, 0x1780, 0x1780, 0x10 };
static const BattleViewInputKeyStop sTargetStopsTripleCenter[2] = {
    { { 2, 2, 2, 2, -1, -1 }, KEY_CURSOR_NONE, 1, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 2, 6 },
    { { 6, 6, 6, 6, -1, -1 }, 0, KEY_CURSOR_NONE, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 6, 6 },
};
static const BattleViewInputKeyStop sTargetStopsDoubleFoes[2] = {
    { { 3, 1, 3, 1, -1, -1 }, KEY_CURSOR_NONE, 1, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 3, 4 },
    { { 4, 4, 4, 4, -1, -1 }, 0, KEY_CURSOR_NONE, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 4, 4 },
};
static const BattleViewInputKeyStop sTargetStopsTripleRight[2] = {
    { { 4, 4, 4, 4, -1, -1 }, KEY_CURSOR_NONE, 1, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 4, 6 },
    { { 6, 6, 6, 6, -1, -1 }, 0, KEY_CURSOR_NONE, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 6, 6 },
};
static const BattleViewInputKeyStop sTargetStopsDoubleSelectedRight[4] = {
    { { 3, 3, 3, 3, -1, -1 }, KEY_CURSOR_NONE, 2, KEY_CURSOR_NONE, 1, 3, 4 },
    { { 1, 1, 1, 1, -1, -1 }, KEY_CURSOR_NONE, 3, 0, KEY_CURSOR_NONE, 1, 4 },
    { { 0, 0, 0, 0, -1, -1 }, 0, 3, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 0, 4 },
    { { 4, 4, 4, 4, -1, -1 }, -2, KEY_CURSOR_NONE, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 4, 4 },
};
static const BattleViewInputKeyStop sTargetStopsTripleUserOrAllyLeft[3] = {
    { { 0, 0, 0, 0, -1, -1 }, KEY_CURSOR_NONE, 2, KEY_CURSOR_NONE, 1, 0, 6 },
    { { 2, 2, 2, 2, -1, -1 }, KEY_CURSOR_NONE, 2, 0, KEY_CURSOR_NONE, 2, 6 },
    { { 6, 6, 6, 6, -1, -1 }, -1, KEY_CURSOR_NONE, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 6, 6 },
};
static const BattleViewInputKeyStop sTargetStopsTripleSelectedLeft[4] = {
    { { 5, 5, 5, 5, -1, -1 }, KEY_CURSOR_NONE, 3, KEY_CURSOR_NONE, 1, 5, 6 },
    { { 3, 3, 3, 3, -1, -1 }, KEY_CURSOR_NONE, 2, 0, KEY_CURSOR_NONE, 3, 6 },
    { { 2, 2, 2, 2, -1, -1 }, 1, 3, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 2, 6 },
    { { 6, 6, 6, 6, -1, -1 }, -2, KEY_CURSOR_NONE, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 6, 6 },
};
static const BattleViewInputKeyStop sYesNoStops[2] = {
    { { 0, 0, 0, 0, -1, -1 }, KEY_CURSOR_NONE, 1, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 0, 1 },
    { { 1, 1, 1, 1, -1, -1 }, 0, KEY_CURSOR_NONE, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 1, 1 },
};
const u8 BATTLE_VIEW_LOWER_SCREEN_TARGET_STOP_COUNTS_DOUBLE[2][15] = {
    { 4, 3, 2, 3, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 4 },
    { 4, 3, 2, 3, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 4 },
};
static const u8 sCommandResults[4] = { BATTLE_VIEW_COMMAND_FIGHT, BATTLE_VIEW_COMMAND_BAG, BATTLE_VIEW_COMMAND_POKEMON,
                                       BATTLE_VIEW_COMMAND_RUN };
static const s32 sMoveFlagsShift[6] = { 0, 0, 0, 0, BATTLE_VIEW_INPUT_FLAG_CANCEL, 0 };
static const s32 sTargetFlashRowsTripleFoes[7] = { 0x380, 0x380, 0x380, 0x380, 0x380, 0x380, 0x10 };
static const s32 sTargetFlashRowsDoubleAll[5] = { 0x780, 0x780, 0x780, 0x780, 0x10 };
static const s32 sTargetFlashRowsTripleAdjacentFoesRight[7] = { 0x300, 0x300, 0x300, 0x300, 0x300, 0x300, 0x10 };
static const s32 sMoveFlashRows[5] = { 0x200, 0x400, 0x800, 0x1000, 0x10 };
static const s32 sTargetFlashRowsTripleUserSide[7] = { 0x1c00, 0x1c00, 0x1c00, 0x1c00, 0x1c00, 0x1c00, 0x10 };
static const s32 sCommandFlashRows[4] = { 0x10003, 4, 8, 0x10 };
static const s32 sTargetFlashRowsTripleAll[7] = { 0x1f80, 0x1f80, 0x1f80, 0x1f80, 0x1f80, 0x1f80, 0x10 };
static const s32 sTargetFlashRowsDoubleSingle[5] = { 0x200, 0x100, 0x400, 0x80, 0x10 };
static const s32 sRecorderFlashRows[3] = { 4, 8, 0x10 };
static const s32 sTargetFlashRowsDoubleAllAdjacentRight[5] = { 0x380, 0x380, 0x380, 0x380, 0x10 };
static const s32 sYesNoFlashRows[2] = { 4, 8 };
static const TouchRect sTargetRectsTriple[8] = {
    { 0x58, 0x80, 0x08, 0x58 }, { 0x20, 0x58, 0xa8, 0xf8 },           { 0x58, 0x80, 0x58, 0xa8 },
    { 0x20, 0x58, 0x58, 0xa8 }, { 0x58, 0x80, 0xa8, 0xf8 },           { 0x20, 0x58, 0x08, 0x58 },
    { 0x90, 0xc0, 0xb0, 0xff }, { TOUCH_RECT_END, 0x00, 0x00, 0x00 },
};
static const BattleViewInputKeyStop sMoveStops[5] = {
    { { 0, 0, 0, 0, -1, -1 }, KEY_CURSOR_NONE, 2, KEY_CURSOR_NONE, 1, 0, 4 },
    { { 1, 1, 1, 1, -1, -1 }, KEY_CURSOR_NONE, 3, 0, KEY_CURSOR_NONE, 1, 4 },
    { { 2, 2, 2, 2, -1, -1 }, 0, 4, KEY_CURSOR_NONE, 3, 2, 4 },
    { { 3, 3, 3, 3, -1, -1 }, 1, 4, 2, KEY_CURSOR_NONE, 3, 4 },
    { { 4, 4, 4, 4, -1, -1 }, -2, KEY_CURSOR_NONE, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 4, 4 },
};
static const BattleViewInputKeyStop sTargetStopsDoubleAllAdjacentRight[2] = {
    { { 3, 1, 0, 1, -1, 0 }, KEY_CURSOR_NONE, 1, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 3, 4 },
    { { 4, 4, 4, 4, -1, -1 }, 0, KEY_CURSOR_NONE, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 4, 4 },
};
static const BattleViewInputKeyStop sTargetStopsDoubleFoe[3] = {
    { { 3, 3, 3, 3, -1, -1 }, KEY_CURSOR_NONE, 2, KEY_CURSOR_NONE, 1, 3, 4 },
    { { 1, 1, 1, 1, -1, -1 }, KEY_CURSOR_NONE, 2, 0, KEY_CURSOR_NONE, 1, 4 },
    { { 4, 4, 4, 4, -1, -1 }, -1, KEY_CURSOR_NONE, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 4, 4 },
};
static const BattleViewInputKeyStop sTargetStopsDoubleLeft[2] = {
    { { 0, 0, 0, 0, -1, -1 }, KEY_CURSOR_NONE, 1, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 0, 4 },
    { { 4, 4, 4, 4, -1, -1 }, 0, KEY_CURSOR_NONE, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 4, 4 },
};
static const BattleViewInputKeyStop sTargetStopsTripleAllyOuter[2] = {
    { { 2, 2, 2, 2, -1, -1 }, KEY_CURSOR_NONE, 1, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 2, 6 },
    { { 6, 6, 6, 6, -1, -1 }, 0, KEY_CURSOR_NONE, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 6, 6 },
};
static const BattleViewInputKeyStop sTargetStopsTripleSelectedRight[4] = {
    { { 3, 3, 3, 3, -1, -1 }, KEY_CURSOR_NONE, 2, KEY_CURSOR_NONE, 1, 3, 6 },
    { { 1, 1, 1, 1, -1, -1 }, KEY_CURSOR_NONE, 3, 0, KEY_CURSOR_NONE, 1, 6 },
    { { 2, 2, 2, 2, -1, -1 }, 0, 3, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 2, 6 },
    { { 6, 6, 6, 6, -1, -1 }, -1, KEY_CURSOR_NONE, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 6, 6 },
};
static const BattleViewInputKeyStop sTargetStopsTripleUserOrAllyRight[3] = {
    { { 2, 2, 2, 2, -1, -1 }, KEY_CURSOR_NONE, 2, KEY_CURSOR_NONE, 1, 2, 6 },
    { { 4, 4, 4, 4, -1, -1 }, KEY_CURSOR_NONE, 2, 0, KEY_CURSOR_NONE, 4, 6 },
    { { 6, 6, 6, 6, -1, -1 }, -1, KEY_CURSOR_NONE, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 6, 6 },
};
static const BattleViewInputKeyStop sTargetStopsTripleSelectedCenter[6] = {
    { { 5, 5, 5, 5, -1, -1 }, KEY_CURSOR_NONE, 3, KEY_CURSOR_NONE, 1, 5, 6 },
    { { 3, 3, 3, 3, -1, -1 }, KEY_CURSOR_NONE, 5, 0, 2, 3, 6 },
    { { 1, 1, 1, 1, -1, -1 }, KEY_CURSOR_NONE, 4, 1, KEY_CURSOR_NONE, 1, 6 },
    { { 0, 0, 0, 0, -1, -1 }, 0, 5, KEY_CURSOR_NONE, 4, 0, 6 },
    { { 4, 4, 4, 4, -1, -1 }, 2, 5, 3, KEY_CURSOR_NONE, 4, 6 },
    { { 6, 6, 6, 6, -1, -1 }, -1, KEY_CURSOR_NONE, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 6, 6 },
};
static const BattleViewInputKeyStop sTargetStopsDoubleAllAdjacentLeft[2] = {
    { { 3, 1, 3, 2, 2, -1 }, KEY_CURSOR_NONE, 1, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 3, 4 },
    { { 4, 4, 4, 4, -1, -1 }, 0, KEY_CURSOR_NONE, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 4, 4 },
};
static const BattleViewInputKeyStop sTargetStopsDoubleRight[2] = {
    { { 2, 2, 2, 2, -1, -1 }, KEY_CURSOR_NONE, 1, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 2, 4 },
    { { 4, 4, 4, 4, -1, -1 }, 0, KEY_CURSOR_NONE, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 4, 4 },
};
static const BattleViewInputKeyStop sMoveStopsShift[6] = {
    { { 0, 0, 0, 0, -1, -1 }, KEY_CURSOR_NONE, 2, KEY_CURSOR_NONE, 1, 0, 4 },
    { { 1, 1, 1, 1, -1, -1 }, KEY_CURSOR_NONE, 3, 0, KEY_CURSOR_NONE, 1, 4 },
    { { 2, 2, 2, 2, -1, -1 }, 0, 5, KEY_CURSOR_NONE, 3, 2, 4 },
    { { 3, 3, 3, 3, -1, -1 }, 1, 4, 2, KEY_CURSOR_NONE, 3, 4 },
    { { 4, 4, 4, 4, -1, -1 }, 3, KEY_CURSOR_NONE, 5, KEY_CURSOR_NONE, 4, 4 },
    { { 5, 5, 5, 5, -1, -1 }, 2, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 4, 5, 4 },
};
static const BattleViewInputKeyStop sTargetStopsTripleDistantLeft[6] = {
    { { 5, 5, 5, 5, -1, -1 }, KEY_CURSOR_NONE, 5, KEY_CURSOR_NONE, 1, 5, 6 },
    { { 3, 3, 3, 3, -1, -1 }, KEY_CURSOR_NONE, 3, 0, 2, 3, 6 },
    { { 1, 1, 1, 1, -1, -1 }, KEY_CURSOR_NONE, 4, 1, KEY_CURSOR_NONE, 1, 6 },
    { { 2, 2, 2, 2, -1, -1 }, 1, 5, KEY_CURSOR_NONE, 4, 2, 6 },
    { { 4, 4, 4, 4, -1, -1 }, 2, 5, 3, KEY_CURSOR_NONE, 4, 6 },
    { { 6, 6, 6, 6, -1, -1 }, -1, KEY_CURSOR_NONE, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 6, 6 },
};
static const BattleViewInputKeyStop sTargetStopsTripleUserOrAllyCenter[4] = {
    { { 0, 0, 0, 0, -1, -1 }, KEY_CURSOR_NONE, 3, KEY_CURSOR_NONE, 1, 0, 6 },
    { { 2, 2, 2, 2, -1, -1 }, KEY_CURSOR_NONE, 3, 0, 2, 2, 6 },
    { { 4, 4, 4, 4, -1, -1 }, KEY_CURSOR_NONE, 3, 1, KEY_CURSOR_NONE, 4, 6 },
    { { 6, 6, 6, 6, -1, -1 }, -1, KEY_CURSOR_NONE, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 6, 6 },
};
static const BattleViewInputKeyStop sTargetStopsTripleDistantRight[6] = {
    { { 5, 5, 5, 5, -1, -1 }, KEY_CURSOR_NONE, 3, KEY_CURSOR_NONE, 1, 5, 6 },
    { { 3, 3, 3, 3, -1, -1 }, KEY_CURSOR_NONE, 4, 0, 2, 3, 6 },
    { { 1, 1, 1, 1, -1, -1 }, KEY_CURSOR_NONE, 5, 1, KEY_CURSOR_NONE, 1, 6 },
    { { 0, 0, 0, 0, -1, -1 }, 0, 5, KEY_CURSOR_NONE, 4, 0, 6 },
    { { 2, 2, 2, 2, -1, -1 }, 2, 5, 3, KEY_CURSOR_NONE, 2, 6 },
    { { 6, 6, 6, 6, -1, -1 }, -1, KEY_CURSOR_NONE, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 6, 6 },
};
static const BattleViewInputKeyStop sTargetStopsTripleFoeRight[3] = {
    { { 3, 3, 3, 3, -1, -1 }, KEY_CURSOR_NONE, 2, KEY_CURSOR_NONE, 1, 3, 6 },
    { { 1, 1, 1, 1, -1, -1 }, KEY_CURSOR_NONE, 2, 0, KEY_CURSOR_NONE, 1, 6 },
    { { 6, 6, 6, 6, -1, -1 }, -1, KEY_CURSOR_NONE, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 6, 6 },
};
static const BattleViewInputKeyStop sTargetStopsDoubleAll[2] = {
    { { 3, 1, 0, 2, -1, -1 }, KEY_CURSOR_NONE, 1, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 3, 4 },
    { { 4, 4, 4, 4, -1, -1 }, 0, KEY_CURSOR_NONE, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 4, 4 },
};
static const BattleViewInputKeyStop sRecorderStops[3] = {
    { { 0, 0, 0, 0, -1, -1 }, KEY_CURSOR_NONE, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 2, 0, KEY_CURSOR_NONE },
    { { 1, 1, 1, 1, -1, -1 }, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 2, KEY_CURSOR_NONE, 1, KEY_CURSOR_NONE },
    { { 2, 2, 2, 2, -1, -1 }, KEY_CURSOR_NONE, KEY_CURSOR_NONE, 0, 1, 2, KEY_CURSOR_NONE },
};
static const s32 sTargetFlashRowsDoubleAllAdjacentLeft[5] = { 0x580, 0x580, 0x580, 0x580, 0x10 };
static const s32 sMoveFlashRowsShift[6] = { 0x200, 0x400, 0x800, 0x1000, 0x10, 4 };
static const s32 sTargetFlashRowsDoubleUserSide[5] = { 0x600, 0x600, 0x600, 0x600, 0x10 };
static const s32 sTargetFlashRowsDoubleFoes[5] = { 0x180, 0x180, 0x180, 0x180, 0x10 };
static const s32 sTargetFlashRowsTripleAllAdjacentRight[7] = { 0xb00, 0xb00, 0xb00, 0xb00, 0xb00, 0xb00, 0x10 };
static const s32 sTargetFlashRowsTripleAdjacentFoesLeft[7] = { 0x180, 0x180, 0x180, 0x180, 0x180, 0x180, 0x10 };
static const TouchRect sMoveRectsShift[7] = {
    { 0x20, 0x50, 0x00, 0x80 },           { 0x20, 0x50, 0x80, 0xff }, { 0x50, 0x80, 0x00, 0x80 },
    { 0x50, 0x80, 0x80, 0xff },           { 0x90, 0xc0, 0xb0, 0xff }, { 0x90, 0xc0, 0x00, 0x50 },
    { TOUCH_RECT_END, 0x00, 0x00, 0x00 },
};
static const TouchRect sYesNoRects[3] = {
    { 0x20, 0x50, 0x00, 0xff },
    { 0x50, 0x80, 0x00, 0xff },
    { TOUCH_RECT_END, 0x00, 0x00, 0x00 },
};
static const TouchRect sRecorderRects[4] = {
    { 0x90, 0xc0, 0x00, 0x50 },
    { 0x90, 0xc0, 0xb0, 0xff },
    { 0x98, 0xc0, 0x58, 0xa8 },
    { TOUCH_RECT_END, 0x00, 0x00, 0x00 },
};
static const s32 sCommandFlags[4] = { 0, 0, 0, BATTLE_VIEW_INPUT_FLAG_LATER_CANCEL };
static const s32 sRecorderFlags[3] = { 0, 0, 0 };
static const s32 sYesNoFlags[2] = { 0, 0 };
static const s32 sTargetFlagsTriple[7] = {
    0, 0, 0, 0, 0, 0, BATTLE_VIEW_INPUT_FLAG_CANCEL | BATTLE_VIEW_INPUT_FLAG_LATER_CANCEL
};
static const s32 sTargetFlagsDouble[5] = { 0, 0, 0, 0, BATTLE_VIEW_INPUT_FLAG_CANCEL };
static const BattleViewInputButtonSet sTargetButtonsDoubleAll = { sTargetRectsDouble, sTargetFlagsDouble,
                                                                  sTargetFlashRowsDoubleAll };
static const BattleViewInputButtonSet sTargetButtonsTripleAllAdjacentLeft = { sTargetRectsTriple, sTargetFlagsTriple,
                                                                              sTargetFlashRowsTripleAllAdjacentLeft };
static const BattleViewInputButtonSet sTargetButtonsDoubleAllAdjacentRight = { sTargetRectsDouble, sTargetFlagsDouble,
                                                                               sTargetFlashRowsDoubleAllAdjacentRight };
static const BattleViewInputButtonSet sTargetButtonsTripleAllAdjacentRight = { sTargetRectsTriple, sTargetFlagsTriple,
                                                                               sTargetFlashRowsTripleAllAdjacentRight };
static const BattleViewInputButtonSet sTargetButtonsDoubleFoes = { sTargetRectsDouble, sTargetFlagsDouble,
                                                                   sTargetFlashRowsDoubleFoes };
static const BattleViewInputButtonSet sTargetButtonsTripleSingle = { sTargetRectsTriple, sTargetFlagsTriple,
                                                                     sTargetFlashRowsTripleSingle };
static const BattleViewInputButtonSet sTargetButtonsTripleAdjacentFoesLeft = { sTargetRectsTriple, sTargetFlagsTriple,
                                                                               sTargetFlashRowsTripleAdjacentFoesLeft };
static const BattleViewInputButtonSet sTargetButtonsTripleUserSide = { sTargetRectsTriple, sTargetFlagsTriple,
                                                                       sTargetFlashRowsTripleUserSide };
static const BattleViewInputButtonSet sTargetButtonsTripleFoes = { sTargetRectsTriple, sTargetFlagsTriple,
                                                                   sTargetFlashRowsTripleFoes };
const u8 BATTLE_VIEW_LOWER_SCREEN_TARGET_STOP_COUNTS_TRIPLE[3][15] = {
    { 4, 3, 2, 3, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 6 },
    { 6, 4, 3, 4, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 6 },
    { 4, 3, 2, 3, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 6 },
};
static const u8 sTargetButtonViewPosition[6] = { 2, 3, 4, 5, 6, 7 };
const BattleViewInputKeyStop *BATTLE_VIEW_LOWER_SCREEN_TARGET_STOPS_DOUBLE[2][15] = {
    { sTargetStopsDoubleSelectedLeft, sTargetStopsDoubleUserOrAlly, sTargetStopsDoubleRight, sTargetStopsDoubleFoe,
      sTargetStopsDoubleAllAdjacentLeft, sTargetStopsDoubleFoes, sTargetStopsDoubleUserSide, sTargetStopsDoubleLeft,
      sTargetStopsDoubleAll, sTargetStopsDoubleLeft, sTargetStopsDoubleAll, sTargetStopsDoubleFoes,
      sTargetStopsDoubleUserSide, sTargetStopsDoubleLeft, sTargetStopsDoubleSelectedLeft },
    { sTargetStopsDoubleSelectedRight, sTargetStopsDoubleUserOrAlly, sTargetStopsDoubleLeft, sTargetStopsDoubleFoe,
      sTargetStopsDoubleAllAdjacentRight, sTargetStopsDoubleFoes, sTargetStopsDoubleUserSide, sTargetStopsDoubleRight,
      sTargetStopsDoubleAll, sTargetStopsDoubleRight, sTargetStopsDoubleAll, sTargetStopsDoubleFoes,
      sTargetStopsDoubleUserSide, sTargetStopsDoubleRight, sTargetStopsDoubleSelectedRight },
};
static const s32 sMoveFlags[5] = { 0, 0, 0, 0, BATTLE_VIEW_INPUT_FLAG_CANCEL };
static const BattleViewInputButtonSet sTargetButtonsDoubleAllAdjacentLeft = { sTargetRectsDouble, sTargetFlagsDouble,
                                                                              sTargetFlashRowsDoubleAllAdjacentLeft };
static const BattleViewInputButtonSet sCommandButtons = { sCommandRects, sCommandFlags, sCommandFlashRows };
static const BattleViewInputButtonSet sRecorderButtons = { sRecorderRects, sRecorderFlags, sRecorderFlashRows };
static const BattleViewInputButtonSet sYesNoButtons = { sYesNoRects, sYesNoFlags, sYesNoFlashRows };
static const BattleViewInputButtonSet sTargetButtonsTripleAllAdjacentCenter = {
    sTargetRectsTriple, sTargetFlagsTriple, sTargetFlashRowsTripleAllAdjacentCenter
};
static const BattleViewInputButtonSet sMoveButtons = { sMoveRects, sMoveFlags, sMoveFlashRows };
static const BattleViewInputButtonSet sMoveButtonsShift = { sMoveRectsShift, sMoveFlagsShift, sMoveFlashRowsShift };
static const BattleViewInputButtonSet sTargetButtonsDoubleUserSide = { sTargetRectsDouble, sTargetFlagsDouble,
                                                                       sTargetFlashRowsDoubleUserSide };
static const BattleViewInputButtonSet sTargetButtonsDoubleSingle = { sTargetRectsDouble, sTargetFlagsDouble,
                                                                     sTargetFlashRowsDoubleSingle };
static const BattleViewInputButtonSet sTargetButtonsTripleAll = { sTargetRectsTriple, sTargetFlagsTriple,
                                                                  sTargetFlashRowsTripleAll };
static const BattleViewInputButtonSet sTargetButtonsTripleAdjacentFoesRight = {
    sTargetRectsTriple, sTargetFlagsTriple, sTargetFlashRowsTripleAdjacentFoesRight
};
static const BattleViewInputButtonSet *sTargetButtonSetsTriple[3][15] = {
    { &sTargetButtonsTripleSingle, &sTargetButtonsTripleSingle, &sTargetButtonsTripleSingle,
      &sTargetButtonsTripleSingle, &sTargetButtonsTripleAllAdjacentLeft, &sTargetButtonsTripleAdjacentFoesLeft,
      &sTargetButtonsTripleUserSide, &sTargetButtonsTripleSingle, &sTargetButtonsTripleAll, &sTargetButtonsTripleSingle,
      &sTargetButtonsTripleAll, &sTargetButtonsTripleFoes, &sTargetButtonsTripleUserSide, &sTargetButtonsTripleSingle,
      &sTargetButtonsTripleSingle },
    { &sTargetButtonsTripleSingle, &sTargetButtonsTripleSingle, &sTargetButtonsTripleSingle,
      &sTargetButtonsTripleSingle, &sTargetButtonsTripleAllAdjacentCenter, &sTargetButtonsTripleFoes,
      &sTargetButtonsTripleUserSide, &sTargetButtonsTripleSingle, &sTargetButtonsTripleAll, &sTargetButtonsTripleSingle,
      &sTargetButtonsTripleAll, &sTargetButtonsTripleFoes, &sTargetButtonsTripleUserSide, &sTargetButtonsTripleSingle,
      &sTargetButtonsTripleSingle },
    { &sTargetButtonsTripleSingle, &sTargetButtonsTripleSingle, &sTargetButtonsTripleSingle,
      &sTargetButtonsTripleSingle, &sTargetButtonsTripleAllAdjacentRight, &sTargetButtonsTripleAdjacentFoesRight,
      &sTargetButtonsTripleUserSide, &sTargetButtonsTripleSingle, &sTargetButtonsTripleAll, &sTargetButtonsTripleSingle,
      &sTargetButtonsTripleAll, &sTargetButtonsTripleFoes, &sTargetButtonsTripleUserSide, &sTargetButtonsTripleSingle,
      &sTargetButtonsTripleSingle },
};
const BattleViewInputKeyStop *BATTLE_VIEW_LOWER_SCREEN_TARGET_STOPS_TRIPLE[3][15] = {
    { sTargetStopsTripleSelectedLeft, sTargetStopsTripleUserOrAllyLeft, sTargetStopsTripleAllyOuter,
      sTargetStopsTripleFoeLeft, sTargetStopsTripleAllAdjacentLeft, sTargetStopsTripleAdjacentFoesLeft,
      sTargetStopsTripleUserSide, sTargetStopsTripleLeft, sTargetStopsTripleAll, sTargetStopsTripleLeft,
      sTargetStopsTripleAll, sTargetStopsTripleFoes, sTargetStopsTripleUserSide, sTargetStopsTripleLeft,
      sTargetStopsTripleDistantLeft },
    { sTargetStopsTripleSelectedCenter, sTargetStopsTripleUserOrAllyCenter, sTargetStopsTripleAllyCenter,
      sTargetStopsTripleFoeCenter, sTargetStopsTripleAllAdjacentCenter, sTargetStopsTripleFoes,
      sTargetStopsTripleUserSide, sTargetStopsTripleCenter, sTargetStopsTripleAll, sTargetStopsTripleCenter,
      sTargetStopsTripleAll, sTargetStopsTripleFoes, sTargetStopsTripleUserSide, sTargetStopsTripleCenter,
      sTargetStopsTripleSelectedCenter },
    { sTargetStopsTripleSelectedRight, sTargetStopsTripleUserOrAllyRight, sTargetStopsTripleAllyOuter,
      sTargetStopsTripleFoeRight, sTargetStopsTripleAllAdjacentRight, sTargetStopsTripleAdjacentFoesRight,
      sTargetStopsTripleUserSide, sTargetStopsTripleRight, sTargetStopsTripleAll, sTargetStopsTripleRight,
      sTargetStopsTripleAll, sTargetStopsTripleFoes, sTargetStopsTripleUserSide, sTargetStopsTripleRight,
      sTargetStopsTripleDistantRight },
};
static const BattleViewInputButtonSet *sTargetButtonSetsDouble[2][15] = {
    { &sTargetButtonsDoubleSingle, &sTargetButtonsDoubleSingle, &sTargetButtonsDoubleSingle,
      &sTargetButtonsDoubleSingle, &sTargetButtonsDoubleAllAdjacentLeft, &sTargetButtonsDoubleFoes,
      &sTargetButtonsDoubleUserSide, &sTargetButtonsDoubleSingle, &sTargetButtonsDoubleAll, &sTargetButtonsDoubleSingle,
      &sTargetButtonsDoubleAll, &sTargetButtonsDoubleFoes, &sTargetButtonsDoubleUserSide, &sTargetButtonsDoubleSingle,
      &sTargetButtonsDoubleSingle },
    { &sTargetButtonsDoubleSingle, &sTargetButtonsDoubleSingle, &sTargetButtonsDoubleSingle,
      &sTargetButtonsDoubleSingle, &sTargetButtonsDoubleAllAdjacentRight, &sTargetButtonsDoubleFoes,
      &sTargetButtonsDoubleUserSide, &sTargetButtonsDoubleSingle, &sTargetButtonsDoubleAll, &sTargetButtonsDoubleSingle,
      &sTargetButtonsDoubleAll, &sTargetButtonsDoubleFoes, &sTargetButtonsDoubleUserSide, &sTargetButtonsDoubleSingle,
      &sTargetButtonsDoubleSingle },
};

static void BattleViewLowerScreen_Nop(BattleViewLowerScreen *lowerScreen);
static void BattleViewLowerScreen_ClearProcs(BattleViewLowerScreen *lowerScreen);
static void BattleViewLowerScreen_PushProc(BattleViewLowerScreen *lowerScreen, BattleViewSubProcFn init,
                                           BattleViewSubProcFn main);
static BOOL BattleViewLowerScreen_RunProcs(BattleViewLowerScreen *lowerScreen);
static BOOL BattleViewLowerScreen_CommandInit(s32 *seq, void *arg);
static BOOL BattleViewLowerScreen_CommandMain(s32 *seq, void *arg);
static BOOL BattleViewLowerScreen_FingerDemoMain(s32 *seq, void *arg);
static BOOL BattleViewLowerScreen_MoveInit(s32 *seq, void *arg);
static BOOL BattleViewLowerScreen_MoveMain(s32 *seq, void *arg);
static BOOL BattleViewLowerScreen_RotationInit(s32 *seq, void *arg);
static BOOL BattleViewLowerScreen_RotationMain(s32 *seq, void *arg);
static void BattleViewLowerScreen_ClearTargetList(BattleViewLowerScreenTargetList *list);
static void BattleViewLowerScreen_FillSelectTargets(BattleViewLowerScreenTargetList *list, BattleMainModule *mainModule,
                                                    u16 positionFlags);
static void BattleViewLowerScreen_FillGroupTargets(BattleViewLowerScreenTargetList *list, BattleMainModule *mainModule,
                                                   u16 positionFlags);
static void BattleViewLowerScreen_FillSideTargets(BattleViewLowerScreenTargetList *list, BattleMainModule *mainModule,
                                                  u16 positionFlags);
static void BattleViewLowerScreen_AddFarTargets(BattleViewLowerScreenTargetList *list, BattleMainModule *mainModule,
                                                u16 move, u8 pos);
static BOOL BattleViewLowerScreen_GetTargetPosition(BattleViewLowerScreenTargetList *list, u32 button,
                                                    BattleMainModule *mainModule, u8 *outPosition);
static void BattleViewLowerScreen_SetTargetScreen(const u8 *positions, u8 count, u32 kind,
                                                  BattleViewLowerScreen *lowerScreen);
static void BattleViewLowerScreen_ShowTargetScreen(BattleViewLowerScreenTargetList *list,
                                                   BattleViewLowerScreen *lowerScreen);
static BOOL BattleViewLowerScreen_TargetInit(s32 *seq, void *arg);
static BOOL BattleViewLowerScreen_TargetMain(s32 *seq, void *arg);
static void BattleViewLowerScreen_BuildTargetList(BattleViewLowerScreenTargetList *list,
                                                  BattleViewLowerScreen *lowerScreen);

BattleViewLowerScreen *BattleViewLowerScreen_Create(BattleViewCore *core, BattleMainModule *mainModule,
                                                    BattlePokemonCon *pokemonCon, TCBExManager *tcbManager, Font *font,
                                                    BattleClient *client, u32 lowerScreenState, HeapID heapId) {
    BattleViewLowerScreen *lowerScreen =
        GFL_HeapAllocate(heapId, sizeof(BattleViewLowerScreen), TRUE, "btlv_scd.c", 204);

    lowerScreen->core = core;
    lowerScreen->mainModule = mainModule;
    lowerScreen->pokemonCon = pokemonCon;
    lowerScreen->heapId = heapId;
    lowerScreen->font = font;
    lowerScreen->client = client;
    lowerScreen->party = GetClientParty(pokemonCon, BattleClient_GetClientId(client));
    lowerScreen->stringBuffer = GFL_StringBufCreate(0x80, heapId);
    lowerScreen->unk74 = 0;
    lowerScreen->lowerScreenState = lowerScreenState;
    lowerScreen->shooterEnergy = 0;
    lowerScreen->step = FORCE_QUIT_STEP_WAIT_INPUT;
    lowerScreen->forceQuit = FALSE;
    lowerScreen->typeCount = BattleClient_GetAudienceSize(client);
    lowerScreen->typeMask = BattleClient_GetAudienceMask(client);
    lowerScreen->noCancel = IsStudioSkipDisabled(mainModule);
    lowerScreen->keyCursorFlag = GameData_GetBattleKeyCursorFlag(GetGameData(lowerScreen->mainModule));
    lowerScreen->printQueue = PrintQueue_CreateDefault(lowerScreen->heapId);
    BattleViewLowerScreen_ClearProcs(lowerScreen);
    return lowerScreen;
}

void BattleViewLowerScreen_CreateInput(BattleViewLowerScreen *lowerScreen) {
    GameData *gameData = GetGameData(lowerScreen->mainModule);
    u32 rule = BattleSetup_GetBattleStyle(lowerScreen->mainModule);
    u32 battleType = BattleSetup_GetBattleType(lowerScreen->mainModule);
    PaletteFade *paletteFade = BattleViewEffect_GetPaletteFade();
    u8 multiMode = GetMultiMode(lowerScreen->mainModule);
    u32 studioMode = GetStudioMode(lowerScreen->mainModule);

    lowerScreen->input = BattleViewInput_CreateForBattle(
        gameData, rule, battleType, paletteFade, lowerScreen->font, &lowerScreen->keyCursorFlag,
        lowerScreen->lowerScreenState, multiMode, studioMode, lowerScreen->typeCount, lowerScreen->typeMask,
        lowerScreen->noCancel, lowerScreen->heapId);
    GFL_BGSystemSetBGEnabledB(0x10, TRUE);
    BattleViewLowerScreen_Nop(lowerScreen);
}

void BattleViewLowerScreen_StartFadeOut(BattleViewLowerScreen *lowerScreen, u32 mode) {
    lowerScreen->fadeFrom = 0;
    lowerScreen->fadeTo = -16;
    lowerScreen->fadeStep = -1;
    BattleViewInput_StartPaletteFade(lowerScreen->input, mode);
}

void BattleViewLowerScreen_StartFadeIn(BattleViewLowerScreen *lowerScreen) {
    lowerScreen->fadeFrom = -16;
    lowerScreen->fadeTo = 0;
    lowerScreen->fadeStep = 1;
    BattleViewInput_StartFadeInWithGraphics(lowerScreen->input);
}

BOOL BattleViewLowerScreen_IsFadeDone(BattleViewLowerScreen *lowerScreen) {
    if (!BattleViewInput_IsFading(lowerScreen->input)) {
        return TRUE;
    }
    return FALSE;
}

void BattleViewLowerScreen_OnFadeOutDone(BattleViewLowerScreen *lowerScreen) {
}

void BattleViewLowerScreen_OnFadeInStart(BattleViewLowerScreen *lowerScreen) {
    BattleViewLowerScreen_Nop(lowerScreen);
}

static void BattleViewLowerScreen_Nop(BattleViewLowerScreen *lowerScreen) {
}

void BattleViewLowerScreen_ResetScreenIfShown(BattleViewLowerScreen *lowerScreen) {
    if (BattleViewInput_GetScreen(lowerScreen->input) != BATTLE_VIEW_INPUT_SCREEN_STANDBY) {
        BattleViewLowerScreen_ResetScreen(lowerScreen);
    }
}

void BattleViewLowerScreen_ResetScreen(BattleViewLowerScreen *lowerScreen) {
    BattleViewInput_SetScreen(lowerScreen->input, BATTLE_VIEW_INPUT_SCREEN_STANDBY, NULL);
    BattleViewEffect_GaugeAction(8);
    BattleViewEffect_StopIdleEffect();
}

BOOL BattleViewLowerScreen_IsIdle(BattleViewLowerScreen *lowerScreen) {
    if (!BattleViewInput_IsBusy(lowerScreen->input)) {
        return TRUE;
    }
    return FALSE;
}

void BattleViewLowerScreen_Delete(BattleViewLowerScreen *lowerScreen) {
    GameData_SetBattleKeyCursorFlag(GetGameData(lowerScreen->mainModule), lowerScreen->keyCursorFlag);
    PrintQueue_Free(lowerScreen->printQueue);
    GFL_StringBufFree(lowerScreen->stringBuffer);
    BattleViewInput_Delete(lowerScreen->input);
    GFL_HeapFree(lowerScreen);
}

static void BattleViewLowerScreen_ClearProcs(BattleViewLowerScreen *lowerScreen) {
    int i;

    for (i = 0; i < NUMBER_PROCS; i++) {
        lowerScreen->procs[i].init = NULL;
        lowerScreen->procs[i].main = NULL;
        lowerScreen->procs[i].arg = NULL;
        lowerScreen->procs[i].seq = 0;
    }
    lowerScreen->numberProcs = 0;
}

static void BattleViewLowerScreen_PushProc(BattleViewLowerScreen *lowerScreen, BattleViewSubProcFn init,
                                           BattleViewSubProcFn main) {
    BattleViewSubProc *proc = &lowerScreen->procs[lowerScreen->numberProcs++];

    proc->init = init;
    proc->main = main;
    proc->arg = lowerScreen;
    proc->seq = 0;
}

// Runs the procedure on top of the stack, and returns TRUE only when there is none
static BOOL BattleViewLowerScreen_RunProcs(BattleViewLowerScreen *lowerScreen) {
    BattleViewSubProc *proc;
    BOOL done;

    if (lowerScreen->numberProcs != 0) {
        proc = &lowerScreen->procs[lowerScreen->numberProcs - 1];
        if (proc->init != NULL) {
            if (proc->init(&proc->seq, proc->arg)) {
                proc->init = NULL;
                proc->seq = 0;
            }
            done = FALSE;
        } else if (proc->main != NULL) {
            if (proc->main(&proc->seq, proc->arg)) {
                proc->main = NULL;
                done = TRUE;
            } else {
                done = FALSE;
            }
        } else {
            done = TRUE;
        }
        if (done) {
            proc->init = NULL;
            proc->main = NULL;
            proc->arg = NULL;
            proc->seq = 0;
            lowerScreen->numberProcs--;
        }
        return FALSE;
    }
    return TRUE;
}

void BattleViewLowerScreen_StartCommandSelect(BattleViewLowerScreen *lowerScreen, BattleMon *mon, u8 slot,
                                              u8 shooterEnergy, BattleAction *action) {
    lowerScreen->mon = mon;
    lowerScreen->action = action;
    lowerScreen->result = BATTLE_VIEW_COMMAND_NONE;
    lowerScreen->slot = slot;
    lowerScreen->shooterEnergy = shooterEnergy;
    BattleViewLowerScreen_PushProc(lowerScreen, BattleViewLowerScreen_CommandInit, BattleViewLowerScreen_CommandMain);
}

void BattleViewLowerScreen_StartCommandDemo(BattleViewLowerScreen *lowerScreen, BattleMon *mon, u8 slot,
                                            BattleAction *action) {
    lowerScreen->mon = mon;
    lowerScreen->action = action;
    lowerScreen->result = BATTLE_VIEW_COMMAND_NONE;
    lowerScreen->slot = slot;
    BattleViewLowerScreen_PushProc(lowerScreen, BattleViewLowerScreen_CommandInit,
                                   BattleViewLowerScreen_FingerDemoMain);
}

u32 BattleViewLowerScreen_GetCommandResult(BattleViewLowerScreen *lowerScreen) {
    if (BattleViewLowerScreen_RunProcs(lowerScreen)) {
        return lowerScreen->result;
    }
    return BATTLE_VIEW_COMMAND_NONE;
}

void BattleViewLowerScreen_StartMoveSelect(BattleViewLowerScreen *lowerScreen, BattleMon *mon, BattleAction *action) {
    lowerScreen->mon = mon;
    lowerScreen->action = action;
    lowerScreen->result = 0;
    lowerScreen->moveSelectMain = BattleViewLowerScreen_MoveMain;
    BattleViewLowerScreen_PushProc(lowerScreen, BattleViewLowerScreen_MoveInit, BattleViewLowerScreen_MoveMain);
}

void BattleViewLowerScreen_StartRotationSelect(BattleViewLowerScreen *lowerScreen, BattleViewSelectTargetParam *param,
                                               BattleAction *action) {
    lowerScreen->result = 0;
    lowerScreen->targetParam = param;
    lowerScreen->action = action;
    lowerScreen->moveSelectMain = BattleViewLowerScreen_RotationMain;
    BattleAction_SetNull(action);
    BattleAction_SetNull(&param->rotateAction);
    BattleAction_SetNull(&param->action);
    BattleViewLowerScreen_PushProc(lowerScreen, BattleViewLowerScreen_RotationInit, BattleViewLowerScreen_RotationMain);
}

BOOL BattleViewLowerScreen_IsDone(BattleViewLowerScreen *lowerScreen) {
    return BattleViewLowerScreen_RunProcs(lowerScreen);
}

void BattleViewLowerScreen_ResumeMoveSelect(BattleViewLowerScreen *lowerScreen) {
    BattleViewLowerScreen_PushProc(lowerScreen, NULL, lowerScreen->moveSelectMain);
}

void BattleViewLowerScreen_StartMoveDemo(BattleViewLowerScreen *lowerScreen, BattleMon *mon, BattleAction *action) {
    lowerScreen->mon = mon;
    lowerScreen->action = action;
    lowerScreen->result = 0;
    BattleViewLowerScreen_PushProc(lowerScreen, BattleViewLowerScreen_MoveInit, BattleViewLowerScreen_FingerDemoMain);
}

void BattleViewLowerScreen_StartTargetSelect(BattleViewLowerScreen *lowerScreen, BattleMon *mon, BattleAction *action) {
    lowerScreen->mon = mon;
    lowerScreen->action = action;
    BattleViewLowerScreen_PushProc(lowerScreen, BattleViewLowerScreen_TargetInit, BattleViewLowerScreen_TargetMain);
}

BOOL BattleViewLowerScreen_IsTargetSelectDone(BattleViewLowerScreen *lowerScreen) {
    return BattleViewLowerScreen_RunProcs(lowerScreen);
}

void BattleViewLowerScreen_CancelProcs(BattleViewLowerScreen *lowerScreen) {
    BattleViewLowerScreen_ClearProcs(lowerScreen);
}

// Sets up the command screen: which of the mons on the field can battle, and the party icons
static BOOL BattleViewLowerScreen_CommandInit(s32 *seq, void *arg) {
    BattleViewLowerScreen *lowerScreen = arg;
    BattleViewInputCommandParam param;
    BattleParty *parties[2] = { NULL, NULL };
    u16 counts[2] = { 0, 0 };
    BattleMon *mon;
    u16 total;
    u16 side = 0;
    u32 style;

    MI_CpuClear16(&param, sizeof(param));
    param.lowerScreenState = lowerScreen->lowerScreenState;
    param.launcherPoints = lowerScreen->shooterEnergy;
    param.pokemonPosition = BattlePositionToViewPosition(
        lowerScreen->mainModule,
        MonIDToBattlePosition(lowerScreen->mainModule, lowerScreen->pokemonCon, GetMonID(lowerScreen->mon)));
    BattleViewEffect_GaugeAction(param.pokemonPosition);
    style = BattleSetup_GetBattleStyle(lowerScreen->mainModule);
    for (; side < 2; side++) {
        u8 playerClient;
        u8 otherClient;
        u16 i;

        parties[0] = NULL;
        parties[1] = NULL;
        if (side == 0) {
            playerClient = GetPlayerClientID(lowerScreen->mainModule);
            otherClient = GetPlayerAllyClientID(lowerScreen->mainModule);
            if (style == BTL_STYLE_DOUBLE && otherClient != BATTLE_CLIENT_NONE) {
                if (playerClient < otherClient) {
                    parties[0] = GetClientParty(lowerScreen->pokemonCon, playerClient);
                    counts[0] = GetNumberMonsInParty(parties[0]);
                    parties[1] = GetClientParty(lowerScreen->pokemonCon, otherClient);
                    counts[1] = GetNumberMonsInParty(parties[1]);
                } else {
                    parties[0] = GetClientParty(lowerScreen->pokemonCon, otherClient);
                    counts[0] = GetNumberMonsInParty(parties[0]);
                    parties[1] = GetClientParty(lowerScreen->pokemonCon, playerClient);
                    counts[1] = GetNumberMonsInParty(parties[1]);
                }
            } else {
                parties[0] = lowerScreen->party;
                counts[0] = GetNumberMonsInParty(parties[0]);
            }
            switch (style) {
            case BTL_STYLE_SINGLE:
                mon = PokemonCon_GetPositionMonInner(lowerScreen->pokemonCon,
                                                     ViewPositionToBattlePosition(lowerScreen->mainModule, 0));
                if (!IsFainted(mon)) {
                    param.species[0] = GetBattleMonSpecies(mon);
                    param.forms[0] = PokemonParty_GetParam(BattleMon_GetViewSrcData(mon), PKM_PARAM_FORM, NULL);
                    param.sexes[0] = GetBattleMonStat(mon, BATTLEMON_GENDER);
                }
                break;
            case BTL_STYLE_TRIPLE:
                mon = PokemonCon_GetPositionMonInner(lowerScreen->pokemonCon,
                                                     ViewPositionToBattlePosition(lowerScreen->mainModule, 6));
                if (!IsFainted(mon)) {
                    param.species[2] = GetBattleMonSpecies(mon);
                    param.forms[2] = PokemonParty_GetParam(BattleMon_GetViewSrcData(mon), PKM_PARAM_FORM, NULL);
                    param.sexes[2] = GetBattleMonStat(mon, BATTLEMON_GENDER);
                }
                // fall through
            case BTL_STYLE_DOUBLE:
            case BTL_STYLE_ROTATION:
                mon = PokemonCon_GetPositionMonInner(lowerScreen->pokemonCon,
                                                     ViewPositionToBattlePosition(lowerScreen->mainModule, 2));
                if (!IsFainted(mon)) {
                    param.species[0] = GetBattleMonSpecies(mon);
                    param.forms[0] = PokemonParty_GetParam(BattleMon_GetViewSrcData(mon), PKM_PARAM_FORM, NULL);
                    param.sexes[0] = GetBattleMonStat(mon, BATTLEMON_GENDER);
                }
                mon = PokemonCon_GetPositionMonInner(lowerScreen->pokemonCon,
                                                     ViewPositionToBattlePosition(lowerScreen->mainModule, 4));
                if (!IsFainted(mon)) {
                    param.species[1] = GetBattleMonSpecies(mon);
                    param.forms[1] = PokemonParty_GetParam(BattleMon_GetViewSrcData(mon), PKM_PARAM_FORM, NULL);
                    param.sexes[1] = GetBattleMonStat(mon, BATTLEMON_GENDER);
                }
                break;
            }
        } else {
            u8 firstClient;
            u8 secondClient;

            if (BattleSetup_GetBattleType(lowerScreen->mainModule) == BTL_TYPE_WILD ||
                BattleSetup_GetBattleType(lowerScreen->mainModule) == BTL_TYPE_CAPTURE_DEMO) {
                break;
            }
            firstClient = GetPlayerOpponentClientID(lowerScreen->mainModule, 0);
            secondClient = GetPlayerOpponentClientID(lowerScreen->mainModule, 1);
            param.secondRow = TRUE;
            parties[0] = GetClientParty(lowerScreen->pokemonCon, firstClient);
            counts[0] = GetNumberMonsInParty(parties[0]);
            if (style == BTL_STYLE_DOUBLE && firstClient != secondClient) {
                parties[1] = GetClientParty(lowerScreen->pokemonCon, secondClient);
                counts[1] = GetNumberMonsInParty(parties[1]);
            }
        }
        if (parties[1] == NULL) {
            total = counts[0];
        } else {
            if (counts[0] > 3) {
                counts[0] = 3;
            }
            if (counts[1] > 3) {
                counts[1] = 3;
            }
            total = counts[0] + counts[1];
        }
        for (i = 0; i < total; i++) {
            u32 party;
            u32 slot;

            if (i < counts[0]) {
                party = 0;
                slot = i;
            } else {
                party = 1;
                slot = i - counts[0];
            }
            mon = GetBattleMonFromParty(parties[party], slot);
            if (!IsFainted(mon)) {
                if (GetBattleMonStatus(mon) != 0) {
                    param.entries[side][party * 3 + slot].iconAnim = 3;
                } else if (!CanPokemonBattle(mon)) {
                    param.entries[side][party * 3 + slot].iconAnim = 0;
                } else {
                    param.entries[side][party * 3 + slot].iconAnim = 1;
                }
            } else {
                param.entries[side][party * 3 + slot].iconAnim = 2;
            }
        }
    }
    param.laterPokemon = lowerScreen->slot;
    param.ballSlide = BattleClient_GetWeather(lowerScreen->client);
    BattleViewInput_SetScreen(lowerScreen->input, BATTLE_VIEW_INPUT_SCREEN_COMMAND, &param);
    return TRUE;
}

static BOOL BattleViewLowerScreen_CommandMain(s32 *seq, void *arg) {
    BattleViewLowerScreen *lowerScreen = arg;
    s32 input;

    switch (*seq) {
    case COMMAND_SEQUENCE_SELECT:
        input = BattleViewInput_CheckInput(lowerScreen->input, &sCommandButtons, sCommandStops);
        if (input != TOUCH_RECT_NONE) {
            lowerScreen->result = sCommandResults[input];
            if (lowerScreen->result == BATTLE_VIEW_COMMAND_RUN) {
                BattleAction_SetEscape(lowerScreen->action);
                BattleViewInput_SetScreen(lowerScreen->input, BATTLE_VIEW_INPUT_SCREEN_STANDBY, NULL);
                BattleViewEffect_GaugeAction(8);
                BattleViewEffect_StopIdleEffect();
                (*seq)++;
            } else {
                return TRUE;
            }
        }
        break;
    case COMMAND_SEQUENCE_WAIT_CLOSE:
        if (!BattleViewInput_IsBusy(lowerScreen->input)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static BOOL BattleViewLowerScreen_FingerDemoMain(s32 *seq, void *arg) {
    BattleViewLowerScreen *lowerScreen = arg;
    BOOL done = BattleViewInput_FingerDemoMain(lowerScreen->input);

    if (done == TRUE) {
        lowerScreen->result = 1;
    }
    return done;
}

static BOOL BattleViewLowerScreen_MoveInit(s32 *seq, void *arg) {
    BattleViewLowerScreen *lowerScreen = arg;
    BattleViewInputMoveParam param;
    u16 count;
    u16 i;
    u8 pp;
    u8 maxPP;

    count = GetBattleMonMoveCount(lowerScreen->mon);
    param.noMoveInfo = TransformCheck(lowerScreen->mon);
    for (i = 0; i < count; i++) {
        param.moves[i] = BattleMon_GetMoveInfo(lowerScreen->mon, i, &pp, &maxPP);
        param.pp[i] = pp;
        param.maxPP[i] = maxPP;
    }
    for (; i < 4; i++) {
        param.moves[i] = 0;
        param.pp[i] = 0;
        param.maxPP[i] = 0;
    }
    param.pos = BattlePositionToViewPosition(
        lowerScreen->mainModule,
        MonIDToBattlePosition(lowerScreen->mainModule, lowerScreen->pokemonCon, GetMonID(lowerScreen->mon)));
    BattleViewInput_SetScreen(lowerScreen->input, BATTLE_VIEW_INPUT_SCREEN_MOVES, &param);
    return TRUE;
}

static BOOL BattleViewLowerScreen_MoveMain(s32 *seq, void *arg) {
    BattleViewLowerScreen *lowerScreen = arg;
    const BattleViewInputButtonSet *set;
    const BattleViewInputKeyStop *stops;
    s32 input;
    u8 pos;
    BOOL flagged;

    pos = BattlePositionToViewPosition(
        lowerScreen->mainModule,
        MonIDToBattlePosition(lowerScreen->mainModule, lowerScreen->pokemonCon, GetMonID(lowerScreen->mon)));
    if (BattleSetup_GetBattleStyle(lowerScreen->mainModule) == BTL_STYLE_TRIPLE &&
        pos != BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_PLAYER_2) {
        set = &sMoveButtonsShift;
    } else {
        set = &sMoveButtons;
    }
    if (BattleSetup_GetBattleStyle(lowerScreen->mainModule) == BTL_STYLE_TRIPLE &&
        pos != BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_PLAYER_2) {
        stops = sMoveStopsShift;
    } else {
        stops = sMoveStops;
    }
    input = BattleViewInput_CheckInput(lowerScreen->input, set, stops);
    if (input != TOUCH_RECT_NONE) {
        flagged = (input & MOVE_BUTTON_L_HELD) != 0;
        input &= ~MOVE_BUTTON_L_HELD;
        if (input == MOVE_BUTTON_BACK) {
            BattleAction_SetNull(lowerScreen->action);
            return TRUE;
        }
        if (input < GetBattleMonMoveCount(lowerScreen->mon)) {
            BattleAction_SetFightParam(lowerScreen->action, MoveGetID(lowerScreen->mon, input), BATTLE_POSITION_NONE);
            if (flagged) {
                BattleAction_SetMoveInfoFlag(lowerScreen->action);
            }
            return TRUE;
        }
        if (BattleSetup_GetBattleStyle(lowerScreen->mainModule) == BTL_STYLE_TRIPLE && input == MOVE_BUTTON_SHIFT) {
            BattleAction_SetShift(lowerScreen->action);
            return TRUE;
        }
    }
    return FALSE;
}

static BOOL BattleViewLowerScreen_RotationInit(s32 *seq, void *arg) {
    BattleViewLowerScreen *lowerScreen = arg;
    BattleViewInputRotationParam param;
    int i;
    int j;

    for (i = 0; i < 3; i++) {
        param.mons[i] = lowerScreen->targetParam->mons[i].mon;
        for (j = 0; j < 4; j++) {
            param.moveUsable[i][j] = lowerScreen->targetParam->mons[i].selectable[j];
        }
    }
    BattleViewInput_SetScreen(lowerScreen->input, BATTLE_VIEW_INPUT_SCREEN_ROTATION, &param);
    return TRUE;
}

static BOOL BattleViewLowerScreen_RotationMain(s32 *seq, void *arg) {
    BattleViewLowerScreen *lowerScreen = arg;
    u8 slot;
    s32 button;
    u16 move;
    BOOL flagged;
    BattleMon *mon;

    if (BattleViewInput_MoveScreenMain(lowerScreen->input, &slot, &button)) {
        flagged = (button & MOVE_BUTTON_L_HELD) != 0;
        button &= ~MOVE_BUTTON_L_HELD;
        if (button != MOVE_BUTTON_BACK) {
            if (slot == 0) {
                slot = 1;
            }
            if (button != MOVE_BUTTON_STRUGGLE) {
                mon = lowerScreen->targetParam->mons[GetRotationInSlot(slot)].mon;
                move = MoveGetID(mon, button);
            } else {
                move = MOVE_STRUGGLE;
            }
            BattleAction_SetRotationParam(&lowerScreen->targetParam->rotateAction, slot);
            BattleAction_SetFightParam(&lowerScreen->targetParam->action, move, BATTLE_POSITION_NONE);
            BattleAction_SetFightParam(lowerScreen->action, move, BATTLE_POSITION_NONE);
            if (flagged) {
                BattleAction_SetMoveInfoFlag(lowerScreen->action);
            }
        } else if (button == MOVE_BUTTON_BACK) { // tested again, as the original does
            BattleAction_SetNull(lowerScreen->action);
        }
        return TRUE;
    }
    return FALSE;
}

static void BattleViewLowerScreen_ClearTargetList(BattleViewLowerScreenTargetList *list) {
    MI_CpuFill8(list, 0, sizeof(*list));
}

static void BattleViewLowerScreen_FillSelectTargets(BattleViewLowerScreenTargetList *list, BattleMainModule *mainModule,
                                                    u16 positionFlags) {
    list->selectCount = ExpandPositionFlags(mainModule, positionFlags, list->pos);
}

static void BattleViewLowerScreen_FillGroupTargets(BattleViewLowerScreenTargetList *list, BattleMainModule *mainModule,
                                                   u16 positionFlags) {
    list->count = ExpandPositionFlags(mainModule, positionFlags, list->pos);
    list->kind = TARGETS_GROUP;
}

static void BattleViewLowerScreen_FillSideTargets(BattleViewLowerScreenTargetList *list, BattleMainModule *mainModule,
                                                  u16 positionFlags) {
    list->count = ExpandPositionFlags(mainModule, positionFlags, list->pos);
    list->kind = TARGETS_SIDE;
}

// Adds the far positions that a move of a triple battle reaches
static void BattleViewLowerScreen_AddFarTargets(BattleViewLowerScreenTargetList *list, BattleMainModule *mainModule,
                                                u16 move, u8 pos) {
    u8 far;

    if (BattleSetup_GetBattleStyle(mainModule) == BTL_STYLE_TRIPLE && getMoveFlag(move, 0xb) &&
        GetNonAdjacentOpponentPosition(pos, &far)) {
        list->pos[list->selectCount++] = far;
        list->pos[list->selectCount++] = GetFacingPosition(BTL_STYLE_TRIPLE, far);
    }
}

// Whether the target screen's button is one of the targets, and its position
static BOOL BattleViewLowerScreen_GetTargetPosition(BattleViewLowerScreenTargetList *list, u32 button,
                                                    BattleMainModule *mainModule, u8 *outPosition) {
    u8 i;

    if (list->selectCount != 0) {
        *outPosition = ViewPositionToBattlePosition(mainModule, sTargetButtonViewPosition[button]);
        for (i = 0; i < list->selectCount; i++) {
            if (*outPosition == list->pos[i]) {
                return TRUE;
            }
        }
        return FALSE;
    }
    *outPosition = BATTLE_POSITION_NONE;
    return TRUE;
}

// The callers pass the list's kind, which the code doesn't read
static void BattleViewLowerScreen_SetTargetScreen(const u8 *positions, u8 count, u32 kind,
                                                  BattleViewLowerScreen *lowerScreen) {
    BattleViewInputTargetParam param;
    u16 move = lowerScreen->action->bits.move;

    MI_CpuClear16(&param, sizeof(param));
    param.attackerPosition = BattlePositionToViewPosition(
        lowerScreen->mainModule,
        MonIDToBattlePosition(lowerScreen->mainModule, lowerScreen->pokemonCon, GetMonID(lowerScreen->mon)));
    param.range = PML_MoveGetParam(move, MOVE_PARAM_TARGET);
    if (move == MOVE_CURSE) {
        param.range = BattleCalculation_GetCurseTarget(lowerScreen->mon);
    }
    if (param.range == MOVE_TARGET_SELECTED && getMoveFlag(move, 0xb)) {
        param.range = TARGET_RANGE_DISTANT;
    }
    while (count-- != 0) {
        BattleMon *mon = PokemonCon_GetPositionMonInner(lowerScreen->pokemonCon, *positions);
        PartyPkm *pkm = BattleMon_GetViewSrcData(mon);
        u8 index = BattlePositionToViewPosition(lowerScreen->mainModule, *positions) - 2;
        BattleViewInputTargetEntry *entry = &param.mons[index];

        entry->hp = GetBattleMonStat(mon, BATTLEMON_HP);
        entry->selectable = TRUE;
        if (entry->hp != 0) {
            GetBattleMonSpecies(mon); // the original reads the species and drops it
            entry->pkm = pkm;
            entry->maxHp = GetBattleMonStat(mon, BATTLEMON_HP + 1);
            if (PokemonParty_GetParam(BattleMon_GetViewSrcData(mon), PKM_PARAM_SHOW_SEX, NULL) == 0) {
                entry->messageForm = 2;
            } else {
                entry->messageForm = PokemonParty_GetSex(BattleMon_GetViewSrcData(mon));
            }
            if (GetBattleMonStatus(mon) != 0) {
                entry->iconAnim = 3;
            } else {
                entry->iconAnim = 1;
            }
        } else {
            entry->iconAnim = 2;
        }
        positions++;
    }
    BattleViewInput_SetScreen(lowerScreen->input, BATTLE_VIEW_INPUT_SCREEN_TARGET, &param);
}

static void BattleViewLowerScreen_ShowTargetScreen(BattleViewLowerScreenTargetList *list,
                                                   BattleViewLowerScreen *lowerScreen) {
    if (list->selectCount != 0) {
        BattleViewLowerScreen_SetTargetScreen(list->pos, list->selectCount, TARGETS_SELECT, lowerScreen);
    } else if (list->kind == TARGETS_GROUP) {
        BattleViewLowerScreen_SetTargetScreen(list->pos, list->count, TARGETS_GROUP, lowerScreen);
    } else {
        BattleViewLowerScreen_SetTargetScreen(list->pos, list->count, TARGETS_SIDE, lowerScreen);
    }
}

BOOL BattleViewLowerScreen_IsTargetChosen(BattleViewLowerScreen *lowerScreen) {
    return lowerScreen->targetChosen;
}

static BOOL BattleViewLowerScreen_TargetInit(s32 *seq, void *arg) {
    BattleViewLowerScreen *lowerScreen = arg;

    BattleViewLowerScreen_BuildTargetList(&lowerScreen->targets, lowerScreen);
    if (BattleSetup_GetBattleStyle(lowerScreen->mainModule) == BTL_STYLE_TRIPLE) {
        u8 target = BATTLE_POSITION_NONE;

        if (lowerScreen->targets.selectCount != 0) {
            target = GetAdjacentOpponentData(MonIDToBattlePosition(lowerScreen->mainModule, lowerScreen->pokemonCon,
                                                                   GetMonID(lowerScreen->mon)))
                         ->list1[0];
        }
        BattleAction_SetFightParam(lowerScreen->action, lowerScreen->action->bits.move, target);
        lowerScreen->targetChosen = TRUE;
    }
    BattleViewLowerScreen_ShowTargetScreen(&lowerScreen->targets, lowerScreen);
    lowerScreen->targetChosen = FALSE;
    lowerScreen->moveRange = PML_MoveGetParam(lowerScreen->action->bits.move, MOVE_PARAM_TARGET);
    if (lowerScreen->action->bits.move == MOVE_CURSE) {
        lowerScreen->moveRange = BattleCalculation_GetCurseTarget(lowerScreen->mon);
    }
    return TRUE;
}

static BOOL BattleViewLowerScreen_TargetMain(s32 *seq, void *arg) {
    BattleViewLowerScreen *lowerScreen = arg;
    const BattleViewInputButtonSet *set;
    const BattleViewInputKeyStop *stops;
    u8 pos;
    u8 index;
    u8 range;
    u8 cancel;
    u8 target;
    s32 input;

    if (*seq == 0) {
        pos = BattlePositionToViewPosition(
            lowerScreen->mainModule,
            MonIDToBattlePosition(lowerScreen->mainModule, lowerScreen->pokemonCon, GetMonID(lowerScreen->mon)));
        range = lowerScreen->moveRange;
        index = (pos - 2) / 2;
        if (BattleSetup_GetBattleStyle(lowerScreen->mainModule) != BTL_STYLE_TRIPLE) {
            set = sTargetButtonSetsDouble[index][range];
            stops = BATTLE_VIEW_LOWER_SCREEN_TARGET_STOPS_DOUBLE[index][range];
            cancel = TARGET_BUTTON_BACK_DOUBLE;
        } else {
            if (range == MOVE_TARGET_SELECTED && getMoveFlag(lowerScreen->action->bits.move, 0xb)) {
                range = TARGET_RANGE_DISTANT;
            }
            set = sTargetButtonSetsTriple[index][range];
            stops = BATTLE_VIEW_LOWER_SCREEN_TARGET_STOPS_TRIPLE[index][range];
            cancel = TARGET_BUTTON_BACK_TRIPLE;
        }
        input = BattleViewInput_CheckInput(lowerScreen->input, set, stops);
        if (input != -1) {
            if (input != cancel) {
                if (BattleViewLowerScreen_GetTargetPosition(&lowerScreen->targets, input, lowerScreen->mainModule,
                                                            &target)) {
                    BattleAction_SetFightParam(lowerScreen->action, lowerScreen->action->bits.move, target);
                    lowerScreen->targetChosen = TRUE;
                    return TRUE;
                }
            } else {
                lowerScreen->targetChosen = FALSE;
                return TRUE;
            }
        }
    }
    return FALSE;
}

static void BattleViewLowerScreen_BuildTargetList(BattleViewLowerScreenTargetList *list,
                                                  BattleViewLowerScreen *lowerScreen) {
    u16 move = lowerScreen->action->bits.move;
    u32 range = PML_MoveGetParam(move, MOVE_PARAM_TARGET);
    u8 pos = MonIDToBattlePosition(lowerScreen->mainModule, lowerScreen->pokemonCon, GetMonID(lowerScreen->mon));

    BattleViewLowerScreen_ClearTargetList(list);
    if (move == MOVE_CURSE) {
        range = BattleCalculation_GetCurseTarget(lowerScreen->mon);
    }
    switch (range) {
    case MOVE_TARGET_SELECTED:
        BattleViewLowerScreen_FillSelectTargets(list, lowerScreen->mainModule,
                                                BATTLE_EXPOS_FLAGS(BATTLE_EXPOS_ADJACENT_OTHERS, pos));
        BattleViewLowerScreen_AddFarTargets(list, lowerScreen->mainModule, move, pos);
        break;
    case MOVE_TARGET_FOE:
        BattleViewLowerScreen_FillSelectTargets(list, lowerScreen->mainModule,
                                                BATTLE_EXPOS_FLAGS(BATTLE_EXPOS_ADJACENT_FOES, pos));
        BattleViewLowerScreen_AddFarTargets(list, lowerScreen->mainModule, move, pos);
        break;
    case MOVE_TARGET_USER_OR_ALLY:
        BattleViewLowerScreen_FillSelectTargets(list, lowerScreen->mainModule,
                                                BATTLE_EXPOS_FLAGS(BATTLE_EXPOS_ADJACENT_SIDE, pos));
        break;
    case MOVE_TARGET_ALLY:
        BattleViewLowerScreen_FillSelectTargets(list, lowerScreen->mainModule,
                                                BATTLE_EXPOS_FLAGS(BATTLE_EXPOS_ADJACENT_ALLIES, pos));
        break;
    case MOVE_TARGET_ADJACENT_FOES:
        BattleViewLowerScreen_FillGroupTargets(list, lowerScreen->mainModule,
                                               BATTLE_EXPOS_FLAGS(BATTLE_EXPOS_ADJACENT_FOES, pos));
        break;
    case MOVE_TARGET_ALL_ADJACENT:
        BattleViewLowerScreen_FillGroupTargets(list, lowerScreen->mainModule,
                                               BATTLE_EXPOS_FLAGS(BATTLE_EXPOS_ADJACENT_OTHERS, pos));
        break;
    case MOVE_TARGET_USER:
    case MOVE_TARGET_RANDOM_FOE:
        BattleViewLowerScreen_FillGroupTargets(list, lowerScreen->mainModule,
                                               BATTLE_EXPOS_FLAGS(BATTLE_EXPOS_SELF, pos));
        break;
    case MOVE_TARGET_USER_PARTY:
    case MOVE_TARGET_USER_SIDE:
        BattleViewLowerScreen_FillSideTargets(list, lowerScreen->mainModule,
                                              BATTLE_EXPOS_FLAGS(BATTLE_EXPOS_ALL_SIDE, pos));
        break;
    case MOVE_TARGET_FOE_SIDE:
        BattleViewLowerScreen_FillSideTargets(list, lowerScreen->mainModule,
                                              BATTLE_EXPOS_FLAGS(BATTLE_EXPOS_ALL_FOES, pos));
        break;
    case MOVE_TARGET_ALL:
    case MOVE_TARGET_FIELD:
        BattleViewLowerScreen_FillSideTargets(list, lowerScreen->mainModule, BATTLE_EXPOS_FLAGS(BATTLE_EXPOS_ALL, pos));
        break;
    case MOVE_TARGET_DEPENDS:
        BattleViewLowerScreen_FillGroupTargets(list, lowerScreen->mainModule,
                                               BATTLE_EXPOS_FLAGS(BATTLE_EXPOS_SELF, pos));
        break;
    }
}

void BattleViewLowerScreen_ShowRotationScreen(BattleViewLowerScreen *lowerScreen, BattleViewInputRotationParam *param) {
    BattleViewInput_SetScreen(lowerScreen->input, BATTLE_VIEW_INPUT_SCREEN_ROTATION, param);
}

BOOL BattleViewLowerScreen_PollRotationInput(BattleViewLowerScreen *lowerScreen, u8 *button) {
    s32 input = BattleViewInput_CheckInput(lowerScreen->input, NULL, NULL);

    if (input != -1) {
        *button = input;
        return TRUE;
    }
    return FALSE;
}

void BattleViewLowerScreen_HideRotationScreen(BattleViewLowerScreen *lowerScreen) {
    BattleViewInput_SetScreen(lowerScreen->input, BATTLE_VIEW_INPUT_SCREEN_STANDBY, NULL);
    BattleViewEffect_GaugeAction(8);
    BattleViewEffect_StopIdleEffect();
}

void BattleViewLowerScreen_ShowYesNumber(BattleViewLowerScreen *lowerScreen, void *param) {
    BattleViewInput_SetScreen(lowerScreen->input, BATTLE_VIEW_INPUT_SCREEN_YES_NUMBER, param);
    lowerScreen->yesNoSequence = YES_NO_SEQUENCE_SELECT;
}

BOOL BattleViewLowerScreen_PollYesNumber(BattleViewLowerScreen *lowerScreen, u32 *answer) {
    s32 input;

    switch (lowerScreen->yesNoSequence) {
    case YES_NO_SEQUENCE_SELECT:
        input = BattleViewInput_CheckInput(lowerScreen->input, &sYesNoButtons, sYesNoStops);
        if (input != -1) {
            lowerScreen->answer = input;
            BattleViewInput_SetScreen(lowerScreen->input, BATTLE_VIEW_INPUT_SCREEN_STANDBY, NULL);
            lowerScreen->yesNoSequence++;
        }
        break;
    case YES_NO_SEQUENCE_WAIT_CLOSE:
        if (!BattleViewInput_IsBusy(lowerScreen->input)) {
            *answer = lowerScreen->answer;
            return TRUE;
        }
        break;
    }
    return FALSE;
}

u8 *BattleViewLowerScreen_GetKeyCursorFlag(BattleViewLowerScreen *lowerScreen) {
    return &lowerScreen->keyCursorFlag;
}

void BattleViewLowerScreen_ForceQuitInput(BattleViewLowerScreen *lowerScreen) {
    if (!lowerScreen->forceQuit) {
        lowerScreen->step = FORCE_QUIT_STEP_WAIT_INPUT;
        lowerScreen->forceQuit = TRUE;
    }
}

BOOL BattleViewLowerScreen_IsForceQuitInputDone(BattleViewLowerScreen *lowerScreen) {
    switch (lowerScreen->step) {
    case FORCE_QUIT_STEP_WAIT_INPUT:
        if (!BattleViewInput_IsBusy(lowerScreen->input)) {
            lowerScreen->step++;
        }
        break;
    case FORCE_QUIT_STEP_CLOSE:
        BattleViewInput_SetScreen(lowerScreen->input, BATTLE_VIEW_INPUT_SCREEN_STANDBY, NULL);
        BattleViewEffect_GaugeAction(8);
        BattleViewEffect_StopIdleEffect();
        lowerScreen->step++;
        break;
    case FORCE_QUIT_STEP_WAIT_CLOSE:
        if (!BattleViewInput_IsBusy(lowerScreen->input)) {
            lowerScreen->step++;
        }
        break;
    case FORCE_QUIT_STEP_DONE:
        lowerScreen->forceQuit = FALSE;
        return TRUE;
    }
    return FALSE;
}

void BattleViewLowerScreen_ShowRecorderScreen(BattleViewLowerScreen *lowerScreen, void *param) {
    BattleViewInput_SetScreen(lowerScreen->input, BATTLE_VIEW_INPUT_SCREEN_RECORDER, param);
}

u32 BattleViewLowerScreen_CheckRecorderInput(BattleViewLowerScreen *lowerScreen) {
    return BattleViewInput_CheckInput(lowerScreen->input, &sRecorderButtons, sRecorderStops);
}

void BattleViewLowerScreen_SetTypeIconVisible(BattleViewLowerScreen *lowerScreen, BOOL visible, int index,
                                              int sequence) {
    BattleViewInput_SetTypeIconVisible(lowerScreen->input, visible, index, sequence);
}

u32 BattleViewLowerScreen_GetTypeMask(BattleViewLowerScreen *lowerScreen) {
    return BattleViewInput_GetTypeMask(lowerScreen->input);
}

void BattleViewLowerScreen_StartTypeIconAnim(BattleViewLowerScreen *lowerScreen, int index) {
    BattleViewInput_StartTypeIconAnim(lowerScreen->input, index);
}
