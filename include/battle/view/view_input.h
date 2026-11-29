#ifndef POKEBW2_BATTLE_VIEW_VIEW_INPUT_H
#define POKEBW2_BATTLE_VIEW_VIEW_INPUT_H

// Overlay 168's btlv_input.c (named by its string), the battle's lower screen: the command, move, target, yes/no,
// rotation and recorder screens, their transitions and their touch and key input. The names are ours; swan has none
// for this file. Another session's notes, ~/Projects/White2Decomp/docs/battle-ui-spec.md (White 2 addresses, +0x40),
// were the source of our understanding of the screens and their transitions, not of names or code

#include "types.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_touch_panel.h"
#include "struct_decls.h"

// Flags shared by input button sets and their producers.
enum {
    BATTLE_VIEW_INPUT_FLAG_CANCEL = 1,
    BATTLE_VIEW_INPUT_FLAG_LATER_CANCEL = 2,
};

// A screen's buttons: their touch rectangles, a flag word per button (bit 0: a cancel, bit 1: a cancel for a later
// Pokémon on the command screen) and the palette rows a press flashes (-1: none, bit 16: the input stays unlocked)
typedef struct {
    const TouchRect *rects;
    const s32 *flags;
    const s32 *flashRows;
} BattleViewInputButtonSet;

// A stop of the key cursor, 12 bytes
struct BattleViewInputKeyStop {
    s8 corners[6]; // the rectangle each cursor actor sits on a corner of, -1 to hide it
    s8 up;         // the stop each key moves to, KEY_CURSOR_NONE for none; -n is the stop the cursor came from, or n
    s8 down;
    s8 left;
    s8 right;
    s8 a; // the result of A
    s8 b; // the result of B; -n presses stop n, only for a later Pokémon
};

#define KEY_CURSOR_NONE (-128)
// Set on a stop: the stop the cursor came from, if it is in the list the caller passes
#define KEY_CURSOR_LAST 0x40

// A party slot of the command screen; only the icon animation byte is read
typedef struct {
    u8 unk0;
    u8 iconAnim; // added to the actor's base sequence
    u16 unk2;
    u32 unk4;
    u32 unk8;
} BattleViewInputPokemonEntry;

// Screen 1, the command screen
typedef struct {
    BattleViewInputPokemonEntry entries[2][6]; // 0x00
    BOOL laterPokemon;                         // 0x90  not the first mon to choose this turn
    BOOL secondRow;                            // 0x94
    u32 species[3];                            // 0x98  the party icons of the mons on the field
    u32 forms[3];                              // 0xa4
    u32 sexes[3];                              // 0xb0
    s32 pokemonPosition;                       // 0xbc  the battle position, halved in place from 2 on into a slot
    u32 lowerScreenState;                      // 0xc0  the creator's lowerScreenState, which nothing reads
    u8 launcherPoints;                         // 0xc4  the Wonder Launcher's points
    u8 ballSlide;                              // 0xc5  the ball count's slide, 0 for none
} BattleViewInputCommandParam;

// Screen 2, the move screen
typedef struct {
    u16 moves[4];    // 0x00
    u8 pp[4];        // 0x08
    u8 maxPP[4];     // 0x0c
    u32 pos;         // 0x10  the battle position
    BOOL noMoveInfo; // 0x14  a move's information can't be shown with L held
} BattleViewInputMoveParam;

// A panel of the target screen, 12 bytes
typedef struct {
    u8 messageForm : 2; // the name's message, by sex mark
    u8 selectable : 1;
    u8 iconAnim; // set as the command screen's is (1, 2 fainted, 3 a status condition), but nothing reads it
    u16 unk2;
    s16 hp; // 0: no mon in that position, or it has fainted
    s16 maxHp;
    PartyPkm *pkm;
} BattleViewInputTargetEntry;

// Screen 3, the target screen
typedef struct {
    BattleViewInputTargetEntry mons[6];
    u8 attackerPosition; // 0x48
    u8 range;            // 0x49  the move's range
} BattleViewInputTargetParam;

// Screen 4, yes or no
typedef struct {
    StringBuf *strs[2];
    BOOL canCancel;
} BattleViewInputYesNoParam;

// Screen 5, the rotation screen
typedef struct {
    BattleMon *mons[3];
    BOOL moveUsable[3][4];
} BattleViewInputRotationParam;

// The recorder screen's message, BattleViewInputRecorderParam's mode: none, or the message 8 after it, with BG 4
// scrolled
enum {
    BATTLE_VIEW_RECORDER_MESSAGE_NONE,
    BATTLE_VIEW_RECORDER_MESSAGE_PAUSED,
    BATTLE_VIEW_RECORDER_MESSAGE_DATA_CORRUPTED,
    BATTLE_VIEW_RECORDER_MESSAGE_SKIPPING,
};

// Screen 6, the recorder screen
typedef struct {
    // The chapter played, the one skipped to (printed left of the slash, in red when it differs) and the last one
    // (printed right of it)
    s32 chapter;
    s32 targetChapter;
    s32 maxChapter;
    u32 mode;
} BattleViewInputRecorderParam;

BattleViewInput *BattleViewInput_CreateSimple(GameData *gameData, u32 rule, PaletteFade *paletteFade, Font *font,
                                              u8 *keyCursorFlag, HeapID heapId);
BattleViewInput *BattleViewInput_CreateForBattle(GameData *gameData, u32 rule, u32 battleType, PaletteFade *paletteFade,
                                                 Font *font, u8 *keyCursorFlag, u32 lowerScreenState, u8 multiMode,
                                                 u32 studioMode, u32 typeCount, u32 typeMask, BOOL noCancel,
                                                 HeapID heapId);
void BattleViewInput_Delete(BattleViewInput *work);
void BattleViewInput_Update(BattleViewInput *work);
void BattleViewInput_StartPaletteFade(BattleViewInput *work, u32 mode);
void BattleViewInput_StartFadeInWithGraphics(BattleViewInput *work);
BOOL BattleViewInput_IsFading(BattleViewInput *work);
// screen: 0 standby, 1 command, 2 moves, 3 target, 4 yes/no, 5 rotation, 6 recorder, 7 the recorder's buttons; param
// is that screen's parameter struct
void BattleViewInput_SetScreen(BattleViewInput *work, u32 screen, void *param);
s32 BattleViewInput_CheckInput(BattleViewInput *work, const BattleViewInputButtonSet *set,
                               const BattleViewInputKeyStop *stops);
BOOL BattleViewInput_FingerDemoMain(BattleViewInput *work);
BOOL BattleViewInput_MoveScreenMain(BattleViewInput *work, u8 *outSlot, s32 *outButton);
BOOL BattleViewInput_IsBusy(BattleViewInput *work);
u32 BattleViewInput_GetScreen(BattleViewInput *work);
void BattleViewInput_SetTypeIconVisible(BattleViewInput *work, BOOL visible, int index, int sequence);
void BattleViewInput_StartTypeIconAnim(BattleViewInput *work, int index);
u32 BattleViewInput_GetTypeMask(BattleViewInput *work);

// The screen selected by SetScreen and returned by GetScreen; param is the matching screen parameter struct.
enum {
    BATTLE_VIEW_INPUT_SCREEN_STANDBY = 0,
    BATTLE_VIEW_INPUT_SCREEN_COMMAND = 1,
    BATTLE_VIEW_INPUT_SCREEN_MOVES = 2,
    BATTLE_VIEW_INPUT_SCREEN_TARGET = 3,
    BATTLE_VIEW_INPUT_SCREEN_YES_NUMBER = 4,
    BATTLE_VIEW_INPUT_SCREEN_ROTATION = 5,
    BATTLE_VIEW_INPUT_SCREEN_RECORDER = 6,
    BATTLE_VIEW_INPUT_SCREEN_RECORDER_BUTTONS = 7,
};

// Fade state maintained by the input fade starters and cleared by their task end.
enum {
    BATTLE_VIEW_INPUT_FADE_NONE = 0,
    BATTLE_VIEW_INPUT_FADE_OUT = 1,
    BATTLE_VIEW_INPUT_FADE_IN = 2,
};

// MoveScreenMain results beyond the four move slots; the rotation buttons are ordered by their touch rectangles.
enum {
    BATTLE_VIEW_INPUT_MOVE_CANCEL = 4,
    BATTLE_VIEW_INPUT_MOVE_ROTATE_LEFT = 5,
    BATTLE_VIEW_INPUT_MOVE_ROTATE_RIGHT = 6,
    BATTLE_VIEW_INPUT_MOVE_STRUGGLE = 7,
};

// The selected move is requested with L held.
#define BATTLE_VIEW_INPUT_MOVE_INFO_FLAG 0x8000

#endif // POKEBW2_BATTLE_VIEW_VIEW_INPUT_H
