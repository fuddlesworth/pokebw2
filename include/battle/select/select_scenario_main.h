#ifndef POKEBW2_BATTLE_SELECT_SELECT_SCENARIO_MAIN_H
#define POKEBW2_BATTLE_SELECT_SELECT_SCENARIO_MAIN_H

#include "types.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"
#include "system/ui/ui_print_system.h"

// The scenario screen of a Pokéstar Studios filming battle in overlay 288 (b_scenario_main.c, the ROM's embedded
// string, and b_scenario_graphic.c, a guessed name): the film's summary, its script and its cast on the lower screen,
// three pages that the touch screen or the keys turn. It sets done when it ends. Every name here is ours; swan has
// none for this overlay.

// What the battle passes to the scenario screen, 0x1c bytes, inside BattleViewCore
typedef struct {
    Font *font;          // 0x00
    HeapID heapId;       // 0x04
    u8 done;             // 0x06
    u8 padding07;        // 0x07
    PokemonParty *party; // 0x08  the cast
    u32 scenario;        // 0x0c  the film, 0 to 40
    int scene;           // 0x10  the turn being filmed, from 1, which the script page marks
    BOOL close;          // 0x14  1 leaves with the fade
    BOOL abort;          // 0x18  1 leaves at once
} BattleScenarioParam;

#define BATTLE_SCENARIO_WINDOW_MAX 14
#define BATTLE_SCENARIO_SCENARIO_COUNT 41

// The groups of actors, as BattleScenarioGraphic_SetActorVisible takes them
enum {
    BATTLE_SCENARIO_ACTORS_TYPE,   // 0 and 1 the Pokémon's types, 2 to 5 its moves' types
    BATTLE_SCENARIO_ACTORS_ICON,   // the cast's icons
    BATTLE_SCENARIO_ACTORS_CURSOR, // the cursor's four corners
    BATTLE_SCENARIO_ACTORS_BUTTON, // BSCENARIO_BUTTON_*
};

// The actors of the buttons group
enum {
    BATTLE_SCENARIO_BUTTON_PREVIOUS,
    BATTLE_SCENARIO_BUTTON_NEXT,
    BATTLE_SCENARIO_BUTTON_BACK,
    BATTLE_SCENARIO_BUTTON_PLATE,  // shown on the script and cast pages
    BATTLE_SCENARIO_BUTTON_MARKER, // marks the scene being filmed on the script page
    BATTLE_SCENARIO_BUTTON_COUNT,
};

// The indices of the kinds of actors in BattleScenarioWork's palettes and cells
enum {
    BATTLE_SCENARIO_RESOURCE_TYPE,
    BATTLE_SCENARIO_RESOURCE_ICON,
    BATTLE_SCENARIO_RESOURCE_CURSOR,
    BATTLE_SCENARIO_RESOURCE_BUTTON,
    BATTLE_SCENARIO_RESOURCE_COUNT,
};

// The first of each kind of actor's characters in BattleScenarioWork's chars
#define BATTLE_SCENARIO_CHARS_TYPE 0
#define BATTLE_SCENARIO_CHARS_ICON 6
#define BATTLE_SCENARIO_CHARS_CURSOR 12
#define BATTLE_SCENARIO_CHARS_BUTTON 13
#define BATTLE_SCENARIO_CHARS_COUNT 14

typedef struct {
    BmpWindow *window;
    u8 dirty;
} BattleScenarioWindow;

// What the cast page shows of a Pokémon, 0x3c bytes
typedef struct {
    int species;
    int sex;
    int level;
    int item;
    int ability;
    int type1;
    int type2;
    int moves[4];
    int moveTypes[4];
} BattleScenarioMon;

// The scenario screen's work, 0x2fc bytes, shared by the overlay's files
typedef struct BattleScenarioWork {
    BattleScenarioParam *param;                               // 0x000
    TCBExManager *tcbManager;                                 // 0x004
    PaletteFade *paletteFade;                                 // 0x008
    Font *smallFont;                                          // 0x00c
    PrintQueue *printQueue;                                   // 0x010
    BattleScenarioWindow windows[BATTLE_SCENARIO_WINDOW_MAX]; // 0x014
    MessageData *messageData[2];                              // 0x084  the screen's texts, and the film's script
    WordSet *wordSet;                                         // 0x08c
    CellActorUnit *unit;                                      // 0x090
    CellActor *typeActors[6];                                 // 0x094
    CellActor *iconActors[6];                                 // 0x0ac
    CellActor *cursorActors[4];                               // 0x0c4
    CellActor *buttonActors[BATTLE_SCENARIO_BUTTON_COUNT];    // 0x0d4
    u32 palettes[BATTLE_SCENARIO_RESOURCE_COUNT];             // 0x0e8
    u32 chars[BATTLE_SCENARIO_CHARS_COUNT];                   // 0x0f8
    u32 cells[BATTLE_SCENARIO_RESOURCE_COUNT];                // 0x130
    int step;                                                 // 0x140
    u32 pageSequence;                                         // 0x144  the page function that runs
    int nextPageSequence;                                     // 0x148  taken when a page ends, -1 ends the screen
    u32 flags;                                                // 0x14c
    int pageStep;                                             // 0x150
    int page;                                                 // 0x154  0 the summary, 1 the script, 2 the cast
    u32 flashFlags;                                           // 0x158
    int flashStep;                                            // 0x15c
    int flashButton;                                          // 0x160
    u32 shownWindows;                                         // 0x164  a bit per window whose screen was copied
    u32 padding168;                                           // 0x168  never accessed
    int scenario;                                             // 0x16c
    int summaryCursor;                                        // 0x170
    int scriptPage;                                           // 0x174
    int scriptLines;                                          // 0x178
    int scriptCursor;                                         // 0x17c
    int castIndex;                                            // 0x180  the Pokémon shown
    int castCount;                                            // 0x184
    int castCursor;                                           // 0x188
    s16 flashFrame[2];                                        // 0x18c
    s16 *positions;                                           // 0x190  the actors' positions, in pairs of x and y
    BattleScenarioMon mons[6];                                // 0x194
} BattleScenarioWork;                                         // 0x2fc

// BattleScenarioWork's flags
#define BATTLE_SCENARIO_FLAG_REENTER 0x1
// The page changed, so its BG and actors are set at the task's end
#define BATTLE_SCENARIO_FLAG_PAGE 0x4
#define BATTLE_SCENARIO_FLAG_REFRESH 0x8
// The keys are used, so the cursor shows
#define BATTLE_SCENARIO_FLAG_KEYS 0x400
// The screen was left with the keys
#define BATTLE_SCENARIO_FLAG_KEY_CLOSE 0x800
// The previous and next arrows met the end, and their animations are to be set
#define BATTLE_SCENARIO_FLAG_PREVIOUS_BLOCKED 0x10000
#define BATTLE_SCENARIO_FLAG_NEXT_BLOCKED 0x20000
#define BATTLE_SCENARIO_FLAG_PREVIOUS_ANIM 0x40000
#define BATTLE_SCENARIO_FLAG_NEXT_ANIM 0x80000
// The previous and next arrows are greyed out
#define BATTLE_SCENARIO_FLAG_PREVIOUS_END 0x100000
#define BATTLE_SCENARIO_FLAG_NEXT_END 0x200000

// Starts the scenario screen, which runs as a task
void BattleScenarioMain_Start(BattleScenarioParam *param);

#endif // POKEBW2_BATTLE_SELECT_SELECT_SCENARIO_MAIN_H
