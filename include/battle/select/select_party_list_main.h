#ifndef POKEBW2_BATTLE_SELECT_SELECT_PARTY_LIST_MAIN_H
#define POKEBW2_BATTLE_SELECT_SELECT_PARTY_LIST_MAIN_H

#include "types.h"
#include "battle/select/select_app_tool.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_tcb.h"
#include "struct_decls.h"
#include "system/ui/ui_print_system.h"

// The battle party list in overlay 287 (b_plist_main.c and the other b_plist_*.c files, the first named by the ROM's
// embedded string): the party shown during a battle to switch a Pokémon in, see its summary and moves, or pick a
// move to forget, which runs on the evolution demo's tasks with overlay 285 loaded. It sets done when it ends.
// Every name here is ours; swan has none for this overlay.

#define OVERLAY_OV285 OVERLAY_ID(285)
#define OVERLAY_OV287 OVERLAY_ID(287)

// What the list is opened for (BattlePartyListParam.mode, BattleViewPokemonListCommand.mode)
enum {
    // A Pokémon to switch in, from the action menu
    BATTLE_PARTY_LIST_MODE_SELECT,
    // One to switch in during a turn, which can't be cancelled
    BATTLE_PARTY_LIST_MODE_MID_TURN,
    // One to replace a fainted Pokémon
    BATTLE_PARTY_LIST_MODE_FAINTED,
    // The Pokémon to use an item on
    BATTLE_PARTY_LIST_MODE_ITEM,
    // The move to forget for a new one
    BATTLE_PARTY_LIST_MODE_FORGET_MOVE,
    // A Pokémon's moves
    BATTLE_PARTY_LIST_MODE_MOVE_INFO,
};

// No party slot, in BattlePartyListParam's chosen
#define BATTLE_PARTY_LIST_NONE 0xff

// Pages shared by the task, tilemaps, text, sprites and cursor layouts.
enum {
    BATTLE_PARTY_LIST_PAGE_PARTY = 0,
    BATTLE_PARTY_LIST_PAGE_SELECTED = 1,
    BATTLE_PARTY_LIST_PAGE_SUMMARY = 2,
    BATTLE_PARTY_LIST_PAGE_MOVES = 3,
    BATTLE_PARTY_LIST_PAGE_MOVE_INFO = 4,
    BATTLE_PARTY_LIST_PAGE_PP_RESTORE = 5,
    BATTLE_PARTY_LIST_PAGE_FORGET_MOVE = 6,
    BATTLE_PARTY_LIST_PAGE_CONFIRM_FORGET = 7,
    BATTLE_PARTY_LIST_PAGE_SWITCH_POSITION = 8,
};

// A button ID is distinct from the cursor index on any particular page.
enum {
    BATTLE_PARTY_LIST_BUTTON_PARTY_0 = 0,
    BATTLE_PARTY_LIST_BUTTON_PARTY_1 = 1,
    BATTLE_PARTY_LIST_BUTTON_PARTY_2 = 2,
    BATTLE_PARTY_LIST_BUTTON_PARTY_3 = 3,
    BATTLE_PARTY_LIST_BUTTON_PARTY_4 = 4,
    BATTLE_PARTY_LIST_BUTTON_PARTY_5 = 5,
    BATTLE_PARTY_LIST_BUTTON_BACK = 6,
    BATTLE_PARTY_LIST_BUTTON_SWITCH = 7,
    BATTLE_PARTY_LIST_BUTTON_SELECTED_SUMMARY = 8,
    BATTLE_PARTY_LIST_BUTTON_MOVES_SUMMARY = 9,
    BATTLE_PARTY_LIST_BUTTON_SELECTED_MOVES = 10,
    BATTLE_PARTY_LIST_BUTTON_SUMMARY_MOVES = 11,
    BATTLE_PARTY_LIST_BUTTON_PREVIOUS_POKEMON = 12,
    BATTLE_PARTY_LIST_BUTTON_NEXT_POKEMON = 13,
    BATTLE_PARTY_LIST_BUTTON_MOVE_INFO_0 = 14,
    BATTLE_PARTY_LIST_BUTTON_MOVE_INFO_1 = 15,
    BATTLE_PARTY_LIST_BUTTON_MOVE_INFO_2 = 16,
    BATTLE_PARTY_LIST_BUTTON_MOVE_INFO_3 = 17,
    BATTLE_PARTY_LIST_BUTTON_PP_RESTORE_0 = 18,
    BATTLE_PARTY_LIST_BUTTON_PP_RESTORE_1 = 19,
    BATTLE_PARTY_LIST_BUTTON_PP_RESTORE_2 = 20,
    BATTLE_PARTY_LIST_BUTTON_PP_RESTORE_3 = 21,
    BATTLE_PARTY_LIST_BUTTON_FORGET_0 = 22,
    BATTLE_PARTY_LIST_BUTTON_FORGET_1 = 23,
    BATTLE_PARTY_LIST_BUTTON_FORGET_2 = 24,
    BATTLE_PARTY_LIST_BUTTON_FORGET_3 = 25,
    BATTLE_PARTY_LIST_BUTTON_FORGET_NEW_MOVE = 26,
    BATTLE_PARTY_LIST_BUTTON_CONFIRM_FORGET = 27,
    BATTLE_PARTY_LIST_BUTTON_MOVE_TAB_0 = 28,
    BATTLE_PARTY_LIST_BUTTON_MOVE_TAB_1 = 29,
    BATTLE_PARTY_LIST_BUTTON_MOVE_TAB_2 = 30,
    BATTLE_PARTY_LIST_BUTTON_MOVE_TAB_3 = 31,
};

enum {
    BATTLE_PARTY_LIST_BUTTON_NORMAL = 0,
    BATTLE_PARTY_LIST_BUTTON_PRESSED = 1,
    BATTLE_PARTY_LIST_BUTTON_SELECTED = 2,
    BATTLE_PARTY_LIST_BUTTON_DISABLED = 3,
};

enum {
    BATTLE_PARTY_LIST_PLATE_IN_BATTLE = 0,
    BATTLE_PARTY_LIST_PLATE_RESERVE = 1,
};

// Cursor entries before the CURSOR_MOVE_* control results.
enum {
    BATTLE_PARTY_LIST_PARTY_CURSOR_0 = 0,
    BATTLE_PARTY_LIST_PARTY_CURSOR_1 = 1,
    BATTLE_PARTY_LIST_PARTY_CURSOR_2 = 2,
    BATTLE_PARTY_LIST_PARTY_CURSOR_3 = 3,
    BATTLE_PARTY_LIST_PARTY_CURSOR_4 = 4,
    BATTLE_PARTY_LIST_PARTY_CURSOR_5 = 5,
    BATTLE_PARTY_LIST_PARTY_CURSOR_BACK = 6,
};

enum {
    BATTLE_PARTY_LIST_SELECTED_CURSOR_SWITCH = 0,
    BATTLE_PARTY_LIST_SELECTED_CURSOR_SUMMARY = 1,
    BATTLE_PARTY_LIST_SELECTED_CURSOR_MOVES = 2,
    BATTLE_PARTY_LIST_SELECTED_CURSOR_BACK = 3,
};

enum {
    BATTLE_PARTY_LIST_SUMMARY_CURSOR_PREVIOUS = 0,
    BATTLE_PARTY_LIST_SUMMARY_CURSOR_NEXT = 1,
    BATTLE_PARTY_LIST_SUMMARY_CURSOR_MOVES = 2,
    BATTLE_PARTY_LIST_SUMMARY_CURSOR_BACK = 3,
};

enum {
    BATTLE_PARTY_LIST_MOVES_CURSOR_MOVE_0 = 0,
    BATTLE_PARTY_LIST_MOVES_CURSOR_MOVE_1 = 1,
    BATTLE_PARTY_LIST_MOVES_CURSOR_MOVE_2 = 2,
    BATTLE_PARTY_LIST_MOVES_CURSOR_MOVE_3 = 3,
    BATTLE_PARTY_LIST_MOVES_CURSOR_PREVIOUS = 4,
    BATTLE_PARTY_LIST_MOVES_CURSOR_NEXT = 5,
    BATTLE_PARTY_LIST_MOVES_CURSOR_SUMMARY = 6,
    BATTLE_PARTY_LIST_MOVES_CURSOR_BACK = 7,
};

enum {
    BATTLE_PARTY_LIST_MOVE_CURSOR_0 = 0,
    BATTLE_PARTY_LIST_MOVE_CURSOR_1 = 1,
    BATTLE_PARTY_LIST_MOVE_CURSOR_2 = 2,
    BATTLE_PARTY_LIST_MOVE_CURSOR_3 = 3,
    BATTLE_PARTY_LIST_MOVE_CURSOR_BACK = 4,
};

enum {
    BATTLE_PARTY_LIST_FORGET_CURSOR_MOVE_0 = 0,
    BATTLE_PARTY_LIST_FORGET_CURSOR_MOVE_1 = 1,
    BATTLE_PARTY_LIST_FORGET_CURSOR_MOVE_2 = 2,
    BATTLE_PARTY_LIST_FORGET_CURSOR_MOVE_3 = 3,
    BATTLE_PARTY_LIST_FORGET_CURSOR_NEW_MOVE = 4,
    BATTLE_PARTY_LIST_FORGET_CURSOR_BACK = 5,
};

enum {
    BATTLE_PARTY_LIST_CONFIRM_CURSOR_CONFIRM = 0,
    BATTLE_PARTY_LIST_CONFIRM_CURSOR_BACK = 1,
};

// The party position and switch checks return these value sets.
enum {
    BATTLE_PARTY_LIST_POSITION_EMPTY = 0,
    BATTLE_PARTY_LIST_POSITION_IN_BATTLE = 1,
    BATTLE_PARTY_LIST_POSITION_RESERVE = 2,
};

enum {
    BATTLE_PARTY_LIST_SWITCH_OK = 0,
    BATTLE_PARTY_LIST_SWITCH_PARTNER = 1,
    BATTLE_PARTY_LIST_SWITCH_FAINTED = 2,
    BATTLE_PARTY_LIST_SWITCH_IN_BATTLE = 3,
    BATTLE_PARTY_LIST_SWITCH_CHOSEN = 4,
    BATTLE_PARTY_LIST_SWITCH_EGG = 5,
    BATTLE_PARTY_LIST_SWITCH_TRAPPED = 6,
};

#define BATTLE_PARTY_LIST_PARTY_CANCEL 6
#define BATTLE_PARTY_LIST_MOVE_SLOT_NONE 4

typedef struct {
    GameData *gameData;
    PokemonParty *party;
    // The ally's party in a multi battle (GetAllyPokemonParty), else NULL
    PokemonParty *allyParty;
    Font *font;
    HeapID heapId;
    u32 battleStyle;
    BOOL isMulti;
    // The player's place among the multi battle's trainers (GetMultiTrainerIndex), which orders the list
    u8 multiTrainerIndex;
    // The party slots chosen before for the other positions this turn, 6 for none
    u8 alreadyChosen[2];
    // A BPLIST_MODE_*
    u8 mode;
    u8 partyIndex;
    // The position whose Pokémon is switched out, where the choice goes in chosen
    u8 switchOutPosition;
    // How many positions are in battle (GetClientBattlerCount, 3 in a rotation battle)
    u8 battlePositionCount;
    u8 padding23;
    u16 item;
    // The new move in forget mode; a nonzero switch-block flag in the battle party menu.
    u16 move;
    TCBManager *tcbManager;
    PaletteFade *paletteFade;
    // 1 leaves, choosing nothing (BattleClientCommand_QuitPokemonSelect)
    u32 quit;
    // 1 leaves at once
    u32 abort;
    // Whether each party slot's Pokémon is under Embargo, so no item can be used on it
    u8 embargo[6];
    u8 padding3E[2];
    // 1 plays the sound effects
    u32 playSound;
    u8 *usingKeys;
    // Out: the party slot chosen for each position, BATTLE_PARTY_LIST_NONE for none
    u8 chosen[3];
    // The slot of the move to forget, or 4 for none
    u8 slot;
    u8 done;
} BattlePartyListParam;

// A move of a BattlePartyListPokemon
struct BattlePartyListMove {
    u16 move;
    u8 pp;
    u8 maxPp;
    u8 type;
    u8 category;
    u8 accuracy; // 0 when the move always hits
    u8 power;
};

// One Pokémon as the list shows it
struct BattlePartyListPokemon {
    PartyPkm *pkm;      // 0x00  NULL for an empty slot
    u16 species;        // 0x04  0 for an empty slot
    u16 attack;         // 0x06
    u16 defense;        // 0x08
    u16 speed;          // 0x0a
    u16 specialAttack;  // 0x0c
    u16 specialDefense; // 0x0e
    u16 hp;             // 0x10
    u16 maxHp;          // 0x12
    u8 type1;           // 0x14
    u8 type2;           // 0x15
    u8 level : 7;       // 0x16
    u8 hideSex : 1;
    u8 sex : 3; // 0x17
    u8 status : 4;
    u8 isEgg : 1;
    u16 ability;                  // 0x18
    u16 item;                     // 0x1a
    u32 exp;                      // 0x1c
    u32 levelExp;                 // 0x20
    u32 nextLevelExp;             // 0x24
    u32 form;                     // 0x28
    BattlePartyListMove moves[4]; // 0x2c
}; // 0x4c

// The first of each kind of actor in BattlePartyListWork's actors, which overlays its arrays of them
enum {
    BATTLE_PARTY_LIST_ACTOR_ITEM = 0,
    BATTLE_PARTY_LIST_ACTOR_POKEMON = 7,
    BATTLE_PARTY_LIST_ACTOR_STATUS = 13,
    BATTLE_PARTY_LIST_ACTOR_HP_BAR = 19,
    BATTLE_PARTY_LIST_ACTOR_POKEMON_TYPE = 25,
    BATTLE_PARTY_LIST_ACTOR_MOVE_TYPE = 29,
    BATTLE_PARTY_LIST_ACTOR_CATEGORY = 39,
    BATTLE_PARTY_LIST_ACTOR_MAX = 41,
};

// The list's work, 0x2544 bytes, shared by the overlay's files
struct BattlePartyListWork {
    BattlePartyListParam *param;       // 0x0000
    BattlePartyListPokemon pokemon[6]; // 0x0004
    u8 partyOrder[6];                  // 0x01cc  the party slot at each list position
    TCBExManager *tcbExManager;        // 0x01d4
    PaletteFade *paletteFade;          // 0x01d8
    // Screen pieces cut from the list's tilemaps, by button
    u16 plateScrn[2][4][16 * 6];   // 0x01dc  buttons 0-5: [source column][state]
    u16 moveButtonScrn[4][13 * 5]; // 0x07dc  buttons 8-11
    u16 button12Scrn[4][5 * 5];    // 0x09e4
    u16 button13Scrn[4][5 * 5];    // 0x0aac
    u16 button6Scrn[4][5 * 5];     // 0x0b74
    u16 button7Scrn[3][30 * 17];   // 0x0c3c
    u16 button14Scrn[4][16 * 6];   // 0x1830  buttons 14-26
    u16 button27Scrn[3][26 * 5];   // 0x1b30
    u16 button28Scrn[3][5 * 2];    // 0x1e3c  buttons 28-31
    u16 savedPalette[16];          // 0x1e78
    u8 animSequence;               // 0x1e98  also the swap animation's
    u8 animCount;                  // 0x1e99
    u8 animButton;                 // 0x1e9a
    u8 : 4;                        // 0x1e9b
    u8 animMode : 3;
    u8 animActive : 1;
    Font *smallFont;          // 0x1e9c
    MessageData *messageData; // 0x1ea0
    WordSet *wordSet;         // 0x1ea4
    StringBuf *stringBuf;     // 0x1ea8
    PrintQueue *printQueue;   // 0x1eac
    PrintStream *printStream; // 0x1eb0
    BOOL streamAdvanced;      // 0x1eb4
    CellActorUnit *actorUnit; // 0x1eb8
    union {
        CellActor *actors[BATTLE_PARTY_LIST_ACTOR_MAX]; // 0x1ebc  all of them, created, hidden and freed as one
        struct {
            CellActor *itemIcons[7];        // 0x1ebc  by party slot, then one more for page 2
            CellActor *pokemonIcons[6];     // 0x1ed8
            CellActor *statusIcons[6];      // 0x1ef0
            CellActor *hpBarActors[6];      // 0x1f08  the common HP-bar actors, one per party member
            CellActor *pokemonTypeIcons[4]; // 0x1f20  two pairs, by pokemonTypeIconBuf
            CellActor *moveTypeIcons[10];   // 0x1f30  two sets of five, by typeIconBuf
            CellActor *categoryIcons[2];    // 0x1f58  by categoryIconBuf
        };
    };
    PrintWindow messageWins[2]; // 0x1f60  the info line and the message window
    PrintWindow windows[64];    // 0x1f70  at most 22 used
    BmpWindow *dummyWindow;     // 0x2170
    u8 windowCount;             // 0x2174
    u8 windowSwap : 5;          // 0x2175
    u8 pokemonTypeIconBuf : 1;  // which pair of Pokémon type icons
    u8 typeIconBuf : 1;         // which set of move type icons
    u8 categoryIconBuf : 1;     // which category icon
    u8 startPosition;           // 0x2176  the party index at entry
    u8 pageChangeSequence : 4;  // 0x2177
    u8 infoWindowFramePending : 4;
    int seq;                    // 0x2178  the state, 0x21 ends
    int nextSequence;           // 0x217c  taken once the button animation ends
    u8 page;                    // 0x2180
    CursorMove *cursorMove;     // 0x2184
    BattleAppCursor *cursor;    // 0x2188
    BOOL cursorVisible;         // 0x218c
    u8 page1Position;           // 0x2190
    u8 page6Position;           // 0x2191
    u8 page7Position;           // 0x2192
    u8 messageWindowOpen;       // 0x2193
    BGWindowFrame *plateFrames; // 0x2194
    u8 padding2198[0x300];      // 0x2198  never accessed
    u8 swapPosition;            // 0x2498
    u8 swapAnimPosition[2];     // 0x2499
    u16 swaps[2][2];            // 0x249c  swapped position pairs, 0xff when empty
    u32 charResource[26];       // 0x24a4
    u32 plttResource[6];        // 0x250c
    u32 cellResource[6];        // 0x2524
    const u8 *flushList;        // 0x253c  window indices ending in 0xff
    BOOL initialized;           // 0x2540
}; // 0x2544

void BattlePartyListMain_Start(BattlePartyListParam *param);

int BattlePartyListMain_CheckPosition(BattlePartyListWork *work, int pos);
int BattlePartyListMain_GetSwitchError(BattlePartyListWork *work);
BOOL BattlePartyListMain_IsPartnerSlot(BattlePartyListWork *work, u32 idx);
u8 BattlePartyListMain_GetPartySlot(BattlePartyListWork *work, int pos); // the party slot at a list position
BOOL BattlePartyListMain_PopSwap(BattlePartyListWork *work, u8 *position1, u8 *pos2, BOOL clear);

#endif // POKEBW2_BATTLE_SELECT_SELECT_PARTY_LIST_MAIN_H
