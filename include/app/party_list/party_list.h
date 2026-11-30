#ifndef POKEBW2_APP_PARTY_LIST_PARTY_LIST_H
#define POKEBW2_APP_PARTY_LIST_PARTY_LIST_H

#include "types.h"
#include "app/pokemon_status/pokemon_status.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/g3d/g3d_particle.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/task/task_proc_system.h"
#include "struct_decls.h"
#include "system/player/player_action_perms.h"
#include "system/save_data/save_data_reshiram_zekrom.h"
#include "system/ui/ui_print_system.h"

// Overlay 165's party list, which EventPokemonList_Create runs, showing overlay 207's summary screen for a Pokémon
// when asked to. Its files: pokelist.c (the proc), plist_sys.c (the screen), plist_plate.c (a Pokémon's plate),
// plist_message.c, plist_menu.c, plist_item.c (using an item), plist_battle.c (the partners' teams and the timer of
// a link battle's team selection), plist_demo.c (form changes) and status_rcv.c (an item's effect on a Pokémon)

// A partner's team, shown beside the player's in a multi battle's selection
typedef struct {
    PokemonParty *party;
    u16 *name;
    u8 gender;
} PokemonListPartnerParam;

// 0xa8 bytes, which PokemonListParam_Setup (plist_data_setup.c) fills in
typedef struct {
    PokemonParty *party;
    BagSave *bag;
    MailData *mailbox;
    TrainerDataSave *trainerData;
    // The Pokémon fused with Kyurem (getReshiramZekromBlkAddress)
    ReshiramZekromSave *reshiramZekrom;
    Regulation *regulation;
    void *extraRule;
    PokemonDexSave *pokedex;
    ShortcutSave *shortcut;
    TrainerCardSave *trainerCard;
    PlayerInfo *playerInfo;
    PlayerActionPossibilities action;
    u16 zoneId;
    // What the screen is for
    int mode;
    u32 unk48;
    // The Pokémon whose summary to show, when result is 1
    u32 index;
    // 0 once the screen is done, and 1 to show a summary
    u32 result;
    u16 item;
    u16 move;
    // The move slot to teach the move to
    u8 moveSlot;
    // The party slots, from 1, of the Pokémon picked
    u8 picked[6];
    // Where to go on in the moves a Pokémon learns at its new level
    u32 learnIndex;
    u16 unk64;
    u32 unk68;
    u16 mailboxSlot;
    // A bit for each Pokémon of the party that can learn the move on offer
    u8 learnable;
    u8 season;
    // Seconds left to pick, counted down while timerEnabled is set
    u16 timeLeft;
    // The state and error of overlay 164's sync (net_sync.c), which takes the parameters as its NetSyncWork, and
    // the list ends once forceExit is 1
    u8 syncState;
    u8 forceExit;
    u32 partnerLayout;
    PokemonListPartnerParam partners[3];
    BOOL showPartners;
    BOOL timerEnabled;
    u8 battleMessage;
    // Whether key item 0x1e is registered to Y, and whether it is to be, once the screen is done
    u8 keyItemRegistered;
    u8 paddingA6[2];
} PokemonListParam;

// The party-icon and held-item resource sequences shared with the partner teams
enum {
    PARTY_LIST_PARTY_ICON_ANIM_FAINTED = 0,
    PARTY_LIST_PARTY_ICON_ANIM_DEFAULT = 1,
    PARTY_LIST_PARTY_ICON_ANIM_HP_GREEN = 2,
    PARTY_LIST_PARTY_ICON_ANIM_HP_YELLOW = 3,
    PARTY_LIST_PARTY_ICON_ANIM_HP_RED = 4,
    PARTY_LIST_PARTY_ICON_ANIM_STATUS = 5,
};

enum {
    PARTY_LIST_HELD_ITEM_ANIM_ITEM = 0,
    PARTY_LIST_HELD_ITEM_ANIM_MAIL = 1,
};

// Offsets from PartyList_Text_WontHaveAnyEffect in the item refusal messages
enum {
    PARTY_LIST_ITEM_MESSAGE_NO_EFFECT,
    PARTY_LIST_ITEM_MESSAGE_FAINTED,
    PARTY_LIST_ITEM_MESSAGE_NO_FUSION_SPACE,
};

// The moves to teach that stand for a set of moves: the ultimate moves, and the pledges
#define PARTY_LIST_MOVE_ULTIMATE 0xfffe
#define PARTY_LIST_MOVE_PLEDGE 0xfffd

#define PARTY_LIST_PLATE_COUNT 6

// What the party list is opened for
// 2, 4, 13, 15, 17, 19 and 20 are unused
enum {
    PARTY_LIST_MODE_FIELD = 0,
    PARTY_LIST_MODE_BATTLE_TEAM = 1,
    PARTY_LIST_MODE_SELECT = 3,
    PARTY_LIST_MODE_USE_ITEM = 5,
    PARTY_LIST_MODE_TEACH_TM = 6,
    PARTY_LIST_MODE_REPLACE_TM_MOVE = 7,
    PARTY_LIST_MODE_REPLACE_LEVEL_MOVE = 8,
    PARTY_LIST_MODE_GIVE_ITEM = 9,
    PARTY_LIST_MODE_GIVE_FROM_BAG = 10,
    PARTY_LIST_MODE_GIVE_ITEM_EXIT = 11,
    PARTY_LIST_MODE_GIVE_ITEM_RETURN = 12,
    PARTY_LIST_MODE_GIVE_MAIL = 14,
    PARTY_LIST_MODE_EVOLUTION_ITEM = 16,
    PARTY_LIST_MODE_DAY_CARE = 18,
    PARTY_LIST_MODE_SELECT_EGG = 21,
    PARTY_LIST_MODE_BATTLE_TEAM_CANCEL = 22,
    PARTY_LIST_MODE_BATTLE_INSTITUTE = 23,
    PARTY_LIST_MODE_MOVE_TUTOR = 24,
    PARTY_LIST_MODE_MUSICAL = 25,
    PARTY_LIST_MODE_NETWORK_TEAM = 26,
    PARTY_LIST_MODE_SELECT_EGG_PROMPT = 27,
};

// Which other trainers' teams are shown beside the player's
enum {
    PARTY_LIST_PARTNER_LAYOUT_ONE_TEAM = 1,
    PARTY_LIST_PARTNER_LAYOUT_THREE_TEAMS = 2,
};

// The party list screen states
enum {
    PARTY_LIST_STATE_FADE_IN = 0,
    PARTY_LIST_STATE_WAIT_WIPE = 1,
    PARTY_LIST_STATE_SELECT = 2,
    PARTY_LIST_STATE_SELECT_SWAP = 3,
    PARTY_LIST_STATE_SELECT_HP_SHARE = 4,
    PARTY_LIST_STATE_SWAP = 5,
    PARTY_LIST_STATE_MENU = 6,
    PARTY_LIST_STATE_MESSAGE = 7,
    PARTY_LIST_STATE_IDLE = 8,
    PARTY_LIST_STATE_SUBMENU = 9,
    PARTY_LIST_STATE_HP_CHANGE_START = 10,
    PARTY_LIST_STATE_HP_CHANGE = 11,
    PARTY_LIST_STATE_WAIT_TEAM_BUTTON = 12,
    PARTY_LIST_STATE_LEVEL_UP = 13,
    PARTY_LIST_STATE_DEMO_START = 14,
    PARTY_LIST_STATE_DEMO_UPDATE = 15,
    PARTY_LIST_STATE_DEMO_END = 16,
    PARTY_LIST_STATE_SYNC_START = 17,
    PARTY_LIST_STATE_SYNC_WAIT = 18,
    PARTY_LIST_STATE_EXIT_WAIT_BUTTON = 19,
    PARTY_LIST_STATE_EXIT_FADE = 20,
    PARTY_LIST_STATE_EXIT_WAIT_WIPE = 21,
    PARTY_LIST_STATE_SELECT_ITEM_SWAP = 22,
    PARTY_LIST_STATE_SELECT_FUSION = 23,
};

// Selection, menu and swap substates
enum {
    PARTY_LIST_SUBSTATE_INIT = 0,
    PARTY_LIST_SUBSTATE_READ_INPUT = 1,
    PARTY_LIST_SUBSTATE_HANDLE_INPUT = 2,
    PARTY_LIST_SUBSTATE_SWAP_OUT = 3,
    PARTY_LIST_SUBSTATE_SWAP_IN = 4,
};

// The party list input actions
enum {
    PARTY_LIST_INPUT_CONFIRM = 0,
    PARTY_LIST_INPUT_CANCEL = 1,
    PARTY_LIST_INPUT_CLOSE = 2,
    PARTY_LIST_INPUT_SELECT_POKEMON = 3,
    PARTY_LIST_INPUT_NONE = 4,
};

// Cursor and returned button positions after the party slots
enum {
    PARTY_LIST_CURSOR_CONFIRM = 6,
    PARTY_LIST_CURSOR_CANCEL = 7,
    PARTY_LIST_CURSOR_CLOSE = 8,
    PARTY_LIST_CURSOR_NONE = 9,
};

// The menu entries and expanded move slots
// 24 is unused
enum {
    PARTY_LIST_MENU_SUMMARY = 0,
    PARTY_LIST_MENU_FIELD_MOVES = 1,
    PARTY_LIST_MENU_ITEM_MOVES = 2,
    PARTY_LIST_MENU_SWITCH = 3,
    PARTY_LIST_MENU_ITEM = 4,
    PARTY_LIST_MENU_MAIL = 5,
    PARTY_LIST_MENU_BACK = 6,
    PARTY_LIST_MENU_SELECT = 7,
    PARTY_LIST_MENU_BATTLE_ENTRY = 8,
    PARTY_LIST_MENU_GIVE = 9,
    PARTY_LIST_MENU_TAKE = 10,
    PARTY_LIST_MENU_CHOOSE = 11,
    PARTY_LIST_MENU_READ_MAIL = 12,
    PARTY_LIST_MENU_TAKE_MAIL = 13,
    PARTY_LIST_MENU_YES = 14,
    PARTY_LIST_MENU_NUMBER = 15,
    PARTY_LIST_MENU_MOVE1 = 16,
    PARTY_LIST_MENU_MOVE2 = 17,
    PARTY_LIST_MENU_MOVE3 = 18,
    PARTY_LIST_MENU_MOVE4 = 19,
    PARTY_LIST_MENU_ENTER = 20,
    PARTY_LIST_MENU_WITHDRAW = 21,
    PARTY_LIST_MENU_MOVE_ITEM = 22,
    PARTY_LIST_MENU_MOVE_MAIL = 23,
    PARTY_LIST_MENU_NONE = 25,
    PARTY_LIST_MENU_END = 16,
};

// What the party list returns to its caller
// 2 is unused
enum {
    PARTY_LIST_RESULT_DONE = 0,
    PARTY_LIST_RESULT_SUMMARY = 1,
    PARTY_LIST_RESULT_GIVE_ITEM = 3,
    PARTY_LIST_RESULT_REPLACE_TM_MOVE = 4,
    PARTY_LIST_RESULT_REPLACE_LEVEL_MOVE = 5,
    PARTY_LIST_RESULT_WRITE_MAIL = 6,
    PARTY_LIST_RESULT_READ_MAIL = 7,
    PARTY_LIST_RESULT_EVOLVE_ITEM = 8,
    PARTY_LIST_RESULT_EVOLVE_LEVEL = 9,
    PARTY_LIST_RESULT_ITEM_DONE = 10,
    PARTY_LIST_RESULT_CUT = 11,
    PARTY_LIST_RESULT_SURF = 12,
    PARTY_LIST_RESULT_WATERFALL = 13,
    PARTY_LIST_RESULT_STRENGTH = 14,
    PARTY_LIST_RESULT_FLY = 15,
    PARTY_LIST_RESULT_FLASH = 16,
    PARTY_LIST_RESULT_TELEPORT = 17,
    PARTY_LIST_RESULT_DIG = 18,
    PARTY_LIST_RESULT_SWEET_SCENT = 19,
    PARTY_LIST_RESULT_CHATTER = 20,
    PARTY_LIST_RESULT_DIVE = 21,
    PARTY_LIST_RESULT_MILK_DRINK = 22,
    PARTY_LIST_RESULT_SOFTBOILED = 23,
};

// Whether a move can be taught
enum {
    PARTY_LIST_LEARN_EMPTY_SLOT = 0,
    PARTY_LIST_LEARN_REPLACE_MOVE = 1,
    PARTY_LIST_LEARN_UNABLE = 2,
    PARTY_LIST_LEARN_KNOWN = 3,
};

// Whether a Pokemon may join the battle team
enum {
    PARTY_LIST_ENTRY_CHECK_ALLOWED = 0,
    PARTY_LIST_ENTRY_CHECK_REGULATION = 1,
    PARTY_LIST_ENTRY_CHECK_SAME_SPECIES = 2,
    PARTY_LIST_ENTRY_CHECK_SAME_ITEM = 3,
    PARTY_LIST_ENTRY_CHECK_FULL = 4,
};

// What the item does on the party list
enum {
    PARTY_LIST_ITEM_EFFECT_NONE = 0,
    PARTY_LIST_ITEM_EFFECT_REVIVE_ALL = 1,
    PARTY_LIST_ITEM_EFFECT_LEVEL_UP = 2,
    PARTY_LIST_ITEM_EFFECT_CURE_SLEEP = 3,
    PARTY_LIST_ITEM_EFFECT_CURE_POISON = 4,
    PARTY_LIST_ITEM_EFFECT_CURE_BURN = 5,
    PARTY_LIST_ITEM_EFFECT_CURE_FREEZE = 6,
    PARTY_LIST_ITEM_EFFECT_CURE_PARALYSIS = 7,
    PARTY_LIST_ITEM_EFFECT_CURE_CONFUSION = 8,
    PARTY_LIST_ITEM_EFFECT_CURE_ALL_STATUS = 9,
    PARTY_LIST_ITEM_EFFECT_CURE_INFATUATION = 10,
    PARTY_LIST_ITEM_EFFECT_RESTORE_HP = 11,
    PARTY_LIST_ITEM_EFFECT_REVIVE = 12,
    PARTY_LIST_ITEM_EFFECT_RAISE_HP_EV = 13,
    PARTY_LIST_ITEM_EFFECT_RAISE_ATTACK_EV = 14,
    PARTY_LIST_ITEM_EFFECT_RAISE_DEFENSE_EV = 15,
    PARTY_LIST_ITEM_EFFECT_RAISE_SPEED_EV = 16,
    PARTY_LIST_ITEM_EFFECT_RAISE_SPECIAL_ATTACK_EV = 17,
    PARTY_LIST_ITEM_EFFECT_RAISE_SPECIAL_DEFENSE_EV = 18,
    PARTY_LIST_ITEM_EFFECT_LOWER_HP_EV = 19,
    PARTY_LIST_ITEM_EFFECT_LOWER_ATTACK_EV = 20,
    PARTY_LIST_ITEM_EFFECT_LOWER_DEFENSE_EV = 21,
    PARTY_LIST_ITEM_EFFECT_LOWER_SPEED_EV = 22,
    PARTY_LIST_ITEM_EFFECT_LOWER_SPECIAL_ATTACK_EV = 23,
    PARTY_LIST_ITEM_EFFECT_LOWER_SPECIAL_DEFENSE_EV = 24,
    PARTY_LIST_ITEM_EFFECT_EVOLVE = 25,
    PARTY_LIST_ITEM_EFFECT_PP_UP = 26,
    PARTY_LIST_ITEM_EFFECT_PP_MAX = 27,
    PARTY_LIST_ITEM_EFFECT_RESTORE_PP = 28,
    PARTY_LIST_ITEM_EFFECT_UNUSABLE = 29,
};

// The form change being shown
enum {
    PARTY_LIST_DEMO_NONE = 0,
    PARTY_LIST_DEMO_GIRATINA_ORIGIN = 1,
    PARTY_LIST_DEMO_GIRATINA_ALTERED = 2,
    PARTY_LIST_DEMO_SHAYMIN_SKY = 3,
    PARTY_LIST_DEMO_KYUREM_FUSE = 4,
    PARTY_LIST_DEMO_KYUREM_SEPARATE = 5,
    PARTY_LIST_DEMO_TOGGLE_THERIAN = 6,
};

// One-Pokemon form-change steps
enum {
    PARTY_LIST_FORM_STEP_START = 0,
    PARTY_LIST_FORM_STEP_WAIT_DELAY = 1,
    PARTY_LIST_FORM_STEP_WAIT_EFFECT = 2,
    PARTY_LIST_FORM_STEP_WAIT_CRY = 3,
    PARTY_LIST_DEMO_STEP_START = PARTY_LIST_FORM_STEP_START,
};

// Kyurem fusion and separation steps
enum {
    PARTY_LIST_FUSION_STEP_START = 0,
    PARTY_LIST_FUSION_STEP_WAIT_DELAY = 1,
    PARTY_LIST_FUSION_STEP_APPLY = 2,
    PARTY_LIST_FUSION_STEP_WAIT_TEXT = 3,
    PARTY_LIST_FUSION_STEP_WAIT_CRY = 4,
    PARTY_LIST_FUSION_STEP_WAIT_FADE = 5,
};

// The level-up display and move-learning steps
enum {
    PARTY_LIST_LEVELUP_DRAW_GAINS = 0,
    PARTY_LIST_LEVELUP_TRANSFER_GAINS = 1,
    PARTY_LIST_LEVELUP_WAIT_GAINS = 2,
    PARTY_LIST_LEVELUP_DRAW_STATS = 3,
    PARTY_LIST_LEVELUP_TRANSFER_STATS = 4,
    PARTY_LIST_LEVELUP_WAIT_STATS = 5,
    PARTY_LIST_LEVELUP_LEARN_MOVES = 6,
    PARTY_LIST_LEVELUP_CHECK_EVOLUTION = 7,
};

// The checks for using the DNA Splicers
enum {
    PARTY_LIST_FUSION_CHECK_CAN_FUSE = 0,
    PARTY_LIST_FUSION_CHECK_CAN_SEPARATE = 1,
    PARTY_LIST_FUSION_CHECK_NOT_KYUREM = 2,
    PARTY_LIST_FUSION_CHECK_FAINTED = 3,
    PARTY_LIST_FUSION_CHECK_WRONG_FORM = 4,
    PARTY_LIST_FUSION_CHECK_PARTY_FULL = 5,
};

// The fusion partner, or why it cannot be used
enum {
    PARTY_LIST_FUSION_PARTNER_RESHIRAM = 0,
    PARTY_LIST_FUSION_PARTNER_ZEKROM = 1,
    PARTY_LIST_FUSION_PARTNER_SEPARATE = 2,
    PARTY_LIST_FUSION_PARTNER_WRONG_SPECIES = 3,
    PARTY_LIST_FUSION_PARTNER_FAINTED = 4,
    PARTY_LIST_FUSION_PARTNER_EGG = 5,
};

// Why a field move cannot be used
enum {
    PARTY_LIST_HM_CHECK_ALLOWED = 0,
    PARTY_LIST_HM_CHECK_UNAVAILABLE = 1,
    PARTY_LIST_HM_CHECK_BADGE_REQUIRED = 2,
    PARTY_LIST_HM_CHECK_WITH_PARTNER = 3,
    PARTY_LIST_HM_CHECK_ALREADY_SURFING = 4,
};

// The party plate palettes
enum {
    PARTY_LIST_PLATE_PALETTE_NORMAL = 3,
    PARTY_LIST_PLATE_PALETTE_FAINTED = 4,
    PARTY_LIST_PLATE_PALETTE_MARKED = 5,
    PARTY_LIST_PLATE_PALETTE_SELECTED = 6,
    PARTY_LIST_PLATE_PALETTE_SELECTED_FAINTED = 7,
    PARTY_LIST_PLATE_PALETTE_MARKED_SELECTED = 8,
};

// The message control-code events this screen handles
// 4 is unused
enum {
    PARTY_LIST_MESSAGE_EVENT_LEVEL_UP = 2,
    PARTY_LIST_MESSAGE_EVENT_SOUND = 3,
    PARTY_LIST_MESSAGE_EVENT_WAIT_LEVEL_UP = 5,
    PARTY_LIST_MESSAGE_EVENT_WAIT_SOUND = 6,
};

// The message window's shapes
enum {
    PARTY_LIST_MESSAGE_WINDOW_SHORT,
    PARTY_LIST_MESSAGE_WINDOW_SHORTER,
    PARTY_LIST_MESSAGE_WINDOW_MENU,
    PARTY_LIST_MESSAGE_WINDOW_WIDE,
    PARTY_LIST_MESSAGE_WINDOW_NONE,
};

// A plate's entry in a battle's selection, when it is not one of the order's places from 0
enum {
    PARTY_LIST_ENTRY_ABLE = 6,
    PARTY_LIST_ENTRY_UNABLE,
    // Not a battle's selection, or an empty slot
    PARTY_LIST_ENTRY_EMPTY,
};
#define PARTY_LIST_CELL_RESOURCE_COUNT 23
#define CELL_RESOURCE_NONE 0xffffffff
// The palettes, characters and cell animations in PokemonListWork's clResources
#define CELL_RESOURCE_PLTT(i) (i)
#define CELL_RESOURCE_CHAR(i) (8 + (i))
#define CELL_RESOURCE_CELL(i) (15 + (i))
#define CELL_RESOURCE_PLTT_COUNT 8
#define CELL_RESOURCE_CHAR_COUNT 7
#define CELL_RESOURCE_CELL_COUNT 8

// The list's work, which every file of the overlay shares
struct PokemonListWork {
    u16 heapId;
    TCB *vblankTask;
    BOOL touch;
    u8 state;
    // The state to go to once the wipe is done
    u8 nextState;
    u8 subState;
    u8 input;
    // Holds the glow of the selected plate
    BOOL glowPaused;
    BOOL showCloseAndShortcut;
    // The modes restored when the list ends
    BOOL wasTutorMode;
    BOOL wasMusicalMode;
    BOOL wasNetworkTeamMode;
    BOOL playHealSe;
    BOOL allowEggs;
    BOOL wasEggPromptMode;
    // 0 to 5 for the plates, then the buttons
    s32 cursorPos;
    // 9 when nothing is selected
    s32 selectPosition;
    s32 selectPosition2;
    PartyPkm *pkm;
    u32 menuItem;
    // The palettes that glow, as loaded, and as blended
    u16 baseColors[3][16];
    u16 colors[3][16];
    u8 flashTimer;
    u16 glowAngle;
    u8 swapStep;
    u8 enteredCount;
    AppTaskMenuWindow *buttons[2];
    u16 unk114;
    u16 padding116;
    u8 waitTimer;
    BOOL decided;
    u16 previousHp;
    s8 hpStep;
    // Called once a plate's HP is done changing
    void (*hpDoneFunction)(PokemonListWork *work);
    // The stats before a level up
    u16 previousStats[6];
    BmpWindow *statsWindow;
    MessageData *messageData;
    Font *font;
    Font *smallFont;
    PrintQueue *printQueue;
    BOOL messageWaitInput;
    // Called once a message is done
    void (*messageDoneFunction)(PokemonListWork *work);
    // Called with the item picked in the menu
    void (*menuFunction)(PokemonListWork *work, u32 item);
    PokemonListMessage *message;
    PokemonListMenu *menu;
    void *plateScreenFile;
    NNSG2dScreenData *plateScreen;
    PokemonListPlate *plates[PARTY_LIST_PLATE_COUNT];
    // Palettes, then characters, then cell animations
    u32 clResources[PARTY_LIST_CELL_RESOURCE_COUNT];
    CellActorUnit *actorUnit;
    CellActor *cursor;
    CellActor *subCursor;
    CellActor *backButton;
    CellActor *closeButton;
    CellActor *shortcutMark;
    CellActor *pressedButton;
    CellActorUnit *partnerUnit;
    PokemonListPartner *partners[3];
    BmpWindow *timerWindows[2];
    BOOL timerWindowDirty[2];
    u8 shownBattleMessage;
    u8 shownTime;
    u16 timerBaseColors[16];
    u16 timerColors[16];
    u16 timerBlink;
    BOOL timeUp;
    AppTaskMenuResource *taskMenuResource;
    G3DCamera *camera;
    void *particleHeaps[2];
    ParticleSystem *particles[2];
    // The form change shown
    u32 demo;
    u8 demoTimer;
    u8 demoLength;
    u8 demoStep;
    u8 demoForm;
    u16 demoSe;
    u32 voice;
    // Whether PokemonList_TimeUp waits for network sync before exit; this overlay leaves it FALSE.
    BOOL syncOnTimeUp;
    u32 padding288;
    PokemonListParam *param;
};

extern GameProcFunctions PARTY_LIST_PROC_FUNCTIONS;

void PokemonListParam_Setup(PokemonListParam *param, GameData *gameData, u32 mode, PokemonParty *party);
// Allocates the parameters and fills them in with PokemonListParam_Setup
PokemonListParam *PokemonListParam_Create(GameData *gameData, u32 mode, PokemonParty *party, HeapID heapId);
GameEvent *EventPokemonList_Create(GameSystem *gsys, Field *field, PokemonListParam *param,
                                   PokemonStatusParam *summaryParam);

// plist_sys.c
BOOL PokemonList_Init(PokemonListWork *work);
BOOL PokemonList_Exit(PokemonListWork *work);
BOOL PokemonList_Main(PokemonListWork *work);
// BG 0 as a text BG, or as the 3D BG with the camera and particles of plist_demo.c's form changes
void PokemonList_CreateBG0(PokemonListWork *work);
void PokemonList_Init3D(PokemonListWork *work);
void PokemonList_ReleaseBG0(PokemonListWork *work);
void PokemonList_Exit3D(PokemonListWork *work);
void PokemonList_ShowMessage(PokemonListWork *work, u32 messageId, BOOL waitInput,
                             void (*doneFunction)(PokemonListWork *work));
u32 PokemonList_GetHMResult(PartyPkm *pkm, u8 slot);
BOOL PokemonList_IsBattle(PokemonListWork *work);
u32 PokemonList_CheckLearnMove(PokemonListWork *work, PartyPkm *pkm, u8 pos);
BOOL PokemonList_CanEvolveWithItem(PokemonListWork *work, PartyPkm *pkm, u16 item);
void PokemonList_PrintString(PokemonListWork *work, BmpWindow *window, u16 messageId, u16 x, s16 y, u16 color);
void PokemonList_PrintStringSmall(PokemonListWork *work, BmpWindow *window, u32 messageId, int x, s16 y, u16 color);
void PokemonList_DrawStringSmall(PokemonListWork *work, BmpWindow *window, u32 messageId, int x, s16 y, u16 color);
void PokemonList_PrintWordSetString(PokemonListWork *work, BmpWindow *window, WordSet *wordSet, u32 messageId, s16 x,
                                    s16 y, u16 color);
void PokemonList_PrintWordSetStringSmall(PokemonListWork *work, BmpWindow *window, WordSet *wordSet, u32 messageId,
                                         s16 x, s16 y, u16 color);
void PokemonList_DrawWordSetStringSmall(PokemonListWork *work, BmpWindow *window, WordSet *wordSet, u32 messageId,
                                        s16 x, s16 y, u16 color);
void PokemonList_MessageDoneSelect(PokemonListWork *work);
void PokemonList_MessageDoneExit(PokemonListWork *work);
void PokemonList_MessageDoneItem(PokemonListWork *work);
void PokemonList_AskReplaceMove(PokemonListWork *work);
void PokemonList_TimeUp(PokemonListWork *work);

// plist_plate.c
PokemonListPlate *PokemonListPlate_Create(PokemonListWork *work, u8 index, PartyPkm *pkm);
PokemonListPlate *PokemonListPlate_CreateEmpty(PokemonListWork *work, u8 index);
void PokemonListPlate_Free(PokemonListWork *work, PokemonListPlate *plate);
BOOL PokemonListPlate_IsPrinting(PokemonListPlate *plate);
void PokemonListPlate_Update(PokemonListWork *work, PokemonListPlate *plate);
void PokemonListPlate_SetSelected(PokemonListWork *work, PokemonListPlate *plate, BOOL selected);
void PokemonListPlate_SetPalette(PokemonListWork *work, PokemonListPlate *plate, u32 palette);
void PokemonListPlate_DrawSlid(PokemonListWork *work, PokemonListPlate *plate, int step);
void PokemonListPlate_ClearSlid(PokemonListWork *work, PokemonListPlate *plate, int step);
void PokemonListPlate_SetPkm(PokemonListWork *work, PokemonListPlate *plate, PartyPkm *pkm, int step);
void PokemonListPlate_Redraw(PokemonListWork *work, PokemonListPlate *plate);
void PokemonListPlate_StartHpChange(PokemonListWork *work, PokemonListPlate *plate);
BOOL PokemonListPlate_UpdateHpChange(PokemonListWork *work, PokemonListPlate *plate);
BOOL PokemonListPlate_IsValid(PokemonListWork *work, PokemonListPlate *plate);
void PokemonListPlate_GetCursorPosition(PokemonListWork *work, PokemonListPlate *plate, CellActorPosition *pos);
void PokemonListPlate_GetTouchRect(PokemonListWork *work, PokemonListPlate *plate, TouchRect *rect);
int PokemonListPlate_GetEntry(PokemonListPlate *plate);
void PokemonListPlate_SetEntry(PokemonListWork *work, PokemonListPlate *plate, int entry);
u16 PokemonListPlate_GetHp(PokemonListWork *work, PokemonListPlate *plate);
BOOL PokemonListPlate_IsEgg(PokemonListWork *work, PokemonListPlate *plate);
u32 PokemonListPlate_CheckEntry(PokemonListWork *work, PokemonListPlate *plate);

// plist_message.c
PokemonListMessage *PokemonListMessage_Create(PokemonListWork *work);
void PokemonListMessage_Free(PokemonListWork *work, PokemonListMessage *msg);
void PokemonListMessage_Update(PokemonListWork *work, PokemonListMessage *msg);
// windowType is a POKELIST_MESSAGE_WINDOW_*
void PokemonListMessage_Open(PokemonListWork *work, PokemonListMessage *msg, u32 windowType);
void PokemonListMessage_Close(PokemonListWork *work, PokemonListMessage *msg);
BOOL PokemonListMessage_IsOpen(PokemonListWork *work, PokemonListMessage *msg);
void PokemonListMessage_Print(PokemonListWork *work, PokemonListMessage *msg, u32 messageId);
void PokemonListMessage_PrintStream(PokemonListWork *work, PokemonListMessage *msg, u32 messageId, BOOL waitInput);
BOOL PokemonListMessage_IsDone(PokemonListWork *work, PokemonListMessage *msg);
// The word set that the messages printed are expanded with, and its words
void PokemonListMessage_CreateWordSet(PokemonListWork *work, PokemonListMessage *msg);
void PokemonListMessage_FreeWordSet(PokemonListWork *work, PokemonListMessage *msg);
void PokemonListMessage_SetPkmName(PokemonListWork *work, PokemonListMessage *msg, u32 index, PartyPkm *pkm);
void PokemonListMessage_SetItemName(PokemonListWork *work, PokemonListMessage *msg, u32 index, u16 item);
void PokemonListMessage_SetItemTextName(PokemonListWork *work, PokemonListMessage *msg, u32 index, u16 item);
void PokemonListMessage_SetMoveName(PokemonListWork *work, PokemonListMessage *msg, u32 index, u16 move);
void PokemonListMessage_SetStatName(PokemonListWork *work, PokemonListMessage *msg, u32 index, u32 stat);
void PokemonListMessage_SetNumber(PokemonListWork *work, PokemonListMessage *msg, u32 index, u16 number, u8 digits);
void PokemonListMessage_SetString(PokemonListWork *work, PokemonListMessage *msg, u32 index, const StringBuf *str,
                                  u32 gender);
void PokemonListMessage_LoadFrame(PokemonListWork *work, PokemonListMessage *msg);
void PokemonListMessage_ShowWaitIcon(PokemonListWork *work, PokemonListMessage *msg);
void PokemonListMessage_DrawKeyCursor(PokemonListWork *work, PokemonListMessage *msg);

// plist_menu.c
PokemonListMenu *PokemonListMenu_Create(PokemonListWork *work);
void PokemonListMenu_Free(PokemonListWork *work, PokemonListMenu *menu);
void PokemonListMenu_Open(PokemonListWork *work, PokemonListMenu *menu, const u32 *items);
void PokemonListMenu_OpenYesNumber(PokemonListWork *work, PokemonListMenu *menu);
void PokemonListMenu_Close(PokemonListWork *work, PokemonListMenu *menu);
void PokemonListMenu_Update(PokemonListWork *work, PokemonListMenu *menu);
u32 PokemonListMenu_GetPicked(PokemonListWork *work, PokemonListMenu *menu);
AppTaskMenuWindow *PokemonListMenu_CreateButton(PokemonListWork *work, PokemonListMenu *menu, u32 messageId, u8 x, u8 y,
                                                BOOL isBack);
void PokemonListMenu_FreeButton(AppTaskMenuWindow *button);
void PokemonListMenu_UpdateButton(AppTaskMenuWindow *button);
void PokemonListMenu_SetButtonActive(AppTaskMenuWindow *button, BOOL active);
void PokemonListMenu_SetButtonPressed(AppTaskMenuWindow *button, BOOL pressed);

// plist_item.c
BOOL PokemonList_IsItemForMove(PokemonListWork *work, u16 item);
BOOL PokemonList_IsItemForParty(PokemonListWork *work, u16 item);
s32 PokemonList_FindItemTarget(PokemonListWork *work);
u32 PokemonList_GetItemMenuMessage(PokemonListWork *work, u16 item);
void PokemonList_UpdateArceusForm(PokemonListWork *work, PartyPkm *pkm, u16 item);
void PokemonList_UpdateGenesectForm(PokemonListWork *work, PartyPkm *pkm, u16 item);
void PokemonList_ShowItemUselessExit(PokemonListWork *work);
void PokemonList_ShowItemUseless(PokemonListWork *work);
void PokemonList_ShowItemMessageSelect(PokemonListWork *work, u32 offset);
u32 PokemonList_ShowItemResult(PokemonListWork *work, u32 move);
void PokemonList_LearnMessageDone(PokemonListWork *work);
void PokemonList_UpdateLevelUp(PokemonListWork *work);

// plist_battle.c
void PokemonListBattle_Init(PokemonListWork *work);
void PokemonListBattle_Exit(PokemonListWork *work);
void PokemonListBattle_Update(PokemonListWork *work);
void PokemonListBattle_ShowMessage(PokemonListWork *work);

// plist_demo.c
// The form change shown, wk->demo: 1 Giratina's Origin Forme, 2 its Altered Forme, 3 Shaymin's Sky Forme, 4 Kyurem
// fusing, 5 Kyurem separating, 6 the Therian or Incarnate Forme of Tornadus, Thundurus or Landorus
void PokemonListDemo_Start(PokemonListWork *work);
void PokemonListDemo_End(PokemonListWork *work);
void PokemonListDemo_Update(PokemonListWork *work);
BOOL PokemonListDemo_CanBecomeOrigin(PokemonListWork *work, PartyPkm *pkm);
void PokemonListDemo_SetOrigin(PokemonListWork *work, PartyPkm *pkm);
BOOL PokemonListDemo_CanBecomeAltered(PokemonListWork *work, PartyPkm *pkm);
void PokemonListDemo_SetAltered(PokemonListWork *work, PartyPkm *pkm);
BOOL PokemonListDemo_CanBecomeSky(PokemonListWork *work, PartyPkm *pkm);
void PokemonListDemo_SetSky(PokemonListWork *work, PartyPkm *pkm);
// 0 if the DNA Splicers can fuse the Pokémon, 2 if it isn't Kyurem, 3 if it has fainted and 4 if it is fused
u32 PokemonListDemo_CheckFuse(PokemonListWork *work, PartyPkm *pkm);
// 1 if the DNA Splicers can separate the Pokémon, 2 if it isn't Kyurem, 4 if it isn't fused and 5 if the party is
// full
u32 PokemonListDemo_CheckSeparate(PokemonListWork *work, PartyPkm *pkm);
BOOL PokemonListDemo_CanBecomeTherian(PokemonListWork *work, PartyPkm *pkm);
void PokemonListDemo_ToggleTherian(PokemonListWork *work, PartyPkm *pkm);

// status_rcv.c
// Whether the item would do anything to the Pokémon, pos being the move slot for items that act on one move
BOOL StatusRecover_CanUseItem(PartyPkm *pkm, u16 item, u16 pos, u32 heapId);
// Uses the item on the Pokémon, and whether it changed anything
BOOL StatusRecover_UseItem(PartyPkm *pkm, u16 item, u16 pos, u16 zoneId, u32 heapId);

#endif // POKEBW2_APP_PARTY_LIST_PARTY_LIST_H
