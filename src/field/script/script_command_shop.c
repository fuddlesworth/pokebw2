// The ROM names this file scrcmd_shop.c.
// The shops: the command that opens a shop's menu over the field, and the menu, which sells items for money (Poké
// Marts), Battle Points (the BP shop) or shards (the move tutors, whose moves the menu lists). The name is the ROM's
// own, from GFL_HeapAllocate's file argument. Function names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)
// Additional helper and table names are our descriptive guesses.
#include "types.h"
#include "constants/arc.h"
#include "constants/field_script.h"
#include "constants/items.h"
#include "constants/moves.h"
#include "constants/script_text_banks.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "field/beacon/beacon_game_beacon_set.h"
#include "field/camera/camera.h"
#include "field/event/event_pokemon_status.h"
#include "field/map/map.h"
#include "field/menu/menu_message_bg.h"
#include "field/script/script.h"
#include "field/script/script_command_shop.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "musical/musical_event.h"
#include "nitro/gx.h"
#include "pml/pml_item.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_event_work.h"
#include "system/game/game_record.h"
#include "system/game/game_system.h"
#include "system/game/game_vm.h"
#include "system/save_data/save_data_bag.h"
#include "system/save_data/save_data_battle_subway.h"
#include "system/save_data/save_data_high_link.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_bmp_menu.h"
#include "system/ui/ui_bmp_menu_list.h"
#include "system/ui/ui_bmp_menu_work.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_string_tool.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_word_set.h"
#include "text/script/scrcmd_shop.h"

// The command's shop IDs past the Poké Marts', whose items are in file ID + 6 of ARCID_SHOP_ITEMS. The special marts'
// stock grows with a level that KeyDataSave_GetProgress keeps in the key system's data, its value 0 for 0xf7 to 0xfa
// and 1 for 0xef to 0xf2
// 240, 241, 248 and 249 are the special marts' FIRST + 1 and + 2; 251 and 252 are unused
enum {
    SHOP_ID_SPECIAL_MART_1_FIRST = 0xef,
    SHOP_ID_SPECIAL_MART_1_LAST = 0xf2,
    SHOP_ID_MOVE_TUTOR_NACRENE,
    SHOP_ID_MOVE_TUTOR_HUMILAU,
    SHOP_ID_MOVE_TUTOR_LENTIMAS,
    SHOP_ID_MOVE_TUTOR_DRIFTVEIL,
    SHOP_ID_SPECIAL_MART_0_FIRST,
    SHOP_ID_SPECIAL_MART_0_LAST = 0xfa,
    SHOP_ID_BP_TMS = 0xfd,
    SHOP_ID_BP_ITEMS,
    // The Poké Mart whose items grow with the badges
    SHOP_ID_BADGE_MART,
};

// What the menu lists: items, TMs with their numbers and moves, or a move tutor's moves
enum {
    SHOP_LIST_ITEMS,
    SHOP_LIST_TMS,
    SHOP_LIST_MOVES,
};

// What the menu sells for: money, Battle Points or a move tutor's shards
enum {
    SHOP_CURRENCY_MONEY,
    SHOP_CURRENCY_BP,
    SHOP_CURRENCY_SHARDS,
};

// The variables the move tutor's script reads once a move was bought: a MOVE_TUTOR_RESULT_*, then the move, the slot of
// the Pokémon that learns it and the price
#define SHOP_VAR_RESULT (VARS_START + 12)
#define SHOP_VAR_MOVE (VARS_START + 13)
#define SHOP_VAR_SLOT (VARS_START + 14)
#define SHOP_VAR_PRICE (VARS_START + 15)

// SHOP_VAR_RESULT: no Pokémon was chosen, the chosen one can't learn the move, or it can
enum {
    MOVE_TUTOR_RESULT_NONE,
    MOVE_TUTOR_RESULT_CANNOT_LEARN,
    MOVE_TUTOR_RESULT_CAN_LEARN,
};

// The records that buying adds to: the purchases, the money and the Battle Points spent, and the Premier Balls given
#define RECORD_SHOP_PURCHASES 21
#define RECORD_MONEY_SPENT 22
#define RECORD_PREMIER_BALLS 31
#define RECORD_BP_SPENT 34

// ScriptNative_UpdateShopUI's sequence: turn the camera to the counter, run the menu, turn it back and end, or, once
// a tutor's move was bought, choose the Pokémon that learns it
enum {
    SHOP_SEQUENCE_FINISH_CAMERA_DELAY,
    SHOP_SEQUENCE_WAIT_CAMERA_DELAY,
    SHOP_SEQUENCE_START_CAMERA,
    SHOP_SEQUENCE_WAIT_CAMERA,
    SHOP_SEQUENCE_UPDATE_UI,
    SHOP_SEQUENCE_RETURN_CAMERA,
    SHOP_SEQUENCE_WAIT_RETURN_CAMERA,
    SHOP_SEQUENCE_END,
    SHOP_SEQUENCE_CHOOSE_POKEMON,
    SHOP_SEQUENCE_SET_RESULT,
};

// ShopUI_Update's sequence: browse the list, choose an amount, confirm (showing the bag's count when only one can be
// bought), buy, and the message that every step waits on before its nextState
enum {
    SHOP_UI_SEQUENCE_INIT,
    SHOP_UI_SEQUENCE_BROWSE,
    SHOP_UI_SEQUENCE_SHOW_AMOUNT,
    SHOP_UI_SEQUENCE_CHOOSE_AMOUNT,
    SHOP_UI_SEQUENCE_RETURN_TO_LIST,
    SHOP_UI_SEQUENCE_CONFIRM_ONE,
    SHOP_UI_SEQUENCE_CONFIRM,
    SHOP_UI_SEQUENCE_WAIT_CONFIRM,
    SHOP_UI_SEQUENCE_BUY_ITEM,
    SHOP_UI_SEQUENCE_BUY_MOVE,
    SHOP_UI_SEQUENCE_TEACH_MOVE,
    SHOP_UI_SEQUENCE_PREMIER_BALL,
    SHOP_UI_SEQUENCE_WAIT_MESSAGE,
    SHOP_UI_SEQUENCE_EXIT,
};

// What ShopUI_ChangeItemAmount did to the amount
enum {
    SHOP_AMOUNT_UNCHANGED,
    SHOP_AMOUNT_MORE,
    SHOP_AMOUNT_LESS,
};

typedef struct {
    u16 item;
    u32 price;
} ShopItem;

typedef struct {
    ShopItem item;
    // The move's place in the tutor's list, where the menu shows it
    u16 index;
} MoveTutorShopItem;

typedef struct {
    u16 shopId;
    // The file of the items for each level
    u8 fileIds[6];
} SpecialPokemonMartHeader;

typedef struct {
    u32 bg;
    u8 x;
    u8 y;
    u8 width;
    u8 height;
    u16 palette;
    u16 baseTile;
} ShopWindowSetup;

typedef struct {
    u32 x;
    u32 y;
    u32 width;
    u32 height;
} ShopRect;

// Cell actor resources, as the CellActorSystem_LoadChars family returns them
typedef struct {
    u32 palette;
    u32 chars;
    u32 cellAnims;
} ShopCellActorResource;

// The arguments of overlay 20's party list, where the player chooses who learns a tutor's move
typedef struct {
    u16 *chosen;
    u16 *slot;
    // A bit for each Pokémon that can learn the move
    u8 learnable;
    u16 move;
} ShopMoveTutorListArgs;

typedef struct {
    u8 state;
    // The state after a message
    u8 nextState;
    u16 pad2;
    HeapID heapId;
    Font *font;
    TrainerCardSave *trainerCard;
    BagSave *bag;
    GameRecords *records;
    BSubwayScoreData *battleSubwayScore;
    KeyDataSave *keyData;
    ShopItem entries[45];
    u16 entryCount;
    u8 listMode;
    u8 currency;
    BmpWindow *windows[7];
    ListMenuOption *options;
    BmpMenu *confirmDialog;
    MessageData *messageData;
    MessageData *itemInfoMessageData;
    WordSet *wordSet;
    StringBuf *priceFormat;
    StringBuf *message;
    StringBuf *moveLabelFormat;
    StringBuf *ownedLabel;
    BmpMenuList *list;
    PrintWindow printWindow;
    PrintQueue *printQueue;
    TCBExManager *tcbManager;
    PrintStream *printStream;
    CellActorUnit *cellActorUnit;
    CellActor *actors[5];
    ShopCellActorResource res[3];
    ArcTool *iconArc;
    u16 item;
    u32 price;
    u32 maxAmount;
    s16 amount;
    u16 listShown;
    u32 tutorIndex;
    MessageData *moveInfoMessageData;
    BOOL boughtMove;
    u16 move;
    // Each entry's place in the tutor's list
    u16 tutorMoveIndices[45];
    u16 tutorMoveIndex;
} ShopUIWork;

typedef struct {
    u8 state;
    u8 unk1;
    u8 shopId;
    // The Poké Marts' list, the shop ID itself
    u8 subId;
    BOOL useBoundary;
    ShopUIWork work;
    // What overlay 20's party list returns
    u16 chosen;
    u16 slot;
} ShopScriptWork;

static void StartShopCameraAnim(ShopScriptWork *shop, Field *field, FieldCamera *camera);
static BOOL ScriptNative_UpdateShopUI(VM *vm, void *env);
static void ShopUI_Init(GameSystem *gsys, ShopUIWork *work, u32 shopId, u32 subId);
static void ShopUI_LoadCurrencyDisplayMessage(ShopUIWork *work, u8 currency);
static u32 ShopUI_GetBalance(ShopUIWork *work);
static void ShopUI_TryBuyItem(ShopUIWork *work);
static void ShopUI_TryBuyMove(ShopUIWork *work);
static void ShopUI_UpdateItemBrowse(ShopUIWork *work);
static u8 ShopUI_WaitAB(ShopUIWork *work);
static void ShopUI_SpendMoney(ShopUIWork *work, u32 amount);
static BOOL ShopUI_Update(GameSystem *gsys, ShopUIWork *work, u32 shopId, u32 subId);
static BOOL ShopUI_CheckSellingTMHM(ShopItem *items, int count);
static void ShopUI_AppendOption(ShopUIWork *work, u32 index, u8 mode, u32 item, MessageData *messageData);
static void ShopUI_LoadPokemonMartItems(ShopUIWork *work, u32 shopId, u32 fileId, u32 badges);
static void ShopUI_LoadBPShopItems(ShopUIWork *work, u32 index);
static void ShopUI_LoadSpecialPokemonMartItems(ShopUIWork *work, int shopId);
static void ShopUI_LoadMoveTutorItems(ShopUIWork *work, u32 tutor);
static void ShopUI_FreeListMenu(ShopUIWork *work);
static u32 ShopUI_LoadMessageData(ShopUIWork *work, u32 shopId);
static void ShopUI_FreeText(ShopUIWork *work);
static void ShopUI_LoadG2D(ShopUIWork *work);
static void ShopUI_FreeBG(ShopUIWork *work);
static void ShopUI_CreateCellActors(ShopUIWork *work);
static void ShopUI_LoadItemIconResources(ShopUIWork *work);
static void ShopUI_LoadItemSprite(ShopUIWork *work, u16 item);
static void ShopUI_CreateActors(ShopUIWork *work);
static void ShopUI_SetupSprites(ShopUIWork *work);
static void ShopUI_FreeCellActorResources(ShopUIWork *work);
static void ShopUI_SetupBmpWindow(ShopUIWork *work);
static void ShopUI_FreeSprites(ShopUIWork *work);
static void ShopUI_UpdateMoneyDisplay(ShopUIWork *work);
static void ShopUI_PrintBagCount(ShopUIWork *work, u16 item);
static void ShopUI_PrintDescription(ShopUIWork *work, u16 item);
static void ShopUI_UpdateItemAmountDisplay(ShopUIWork *work, u16 amount, u32 price);
static void ShopUI_SetupMenuList(ShopUIWork *work);
static void ShopUI_PrintToRow(PrintQueue *queue, GFLBitmap *bitmap, int x, int y, const StringBuf *stringBuffer,
                              Font *font, u16 color);
static void ShopUI_PrintPrice(BmpMenuList *list, s32 value, u8 y);
static void ShopUI_PrintTMPrice(BmpMenuList *list, s32 value, u8 y);
static void ShopUI_CursorCallback(BmpMenuList *list, s32 value, u8 init);
static void ShopUI_FreeMenuList(ShopUIWork *work);
static BOOL ShopUI_PrintStreamCallback(u32 event);
static void ShopUI_SetStatusDialogue(ShopUIWork *work, u32 messageId, u16 item, BOOL plural);
static void ShopUI_SetBuyConfirmMessage(ShopUIWork *work, u8 listMode);
static void ShopUI_DrawMessageFrame(BmpWindow *window);
static void ShopUI_PrintMessageInFrame(ShopUIWork *work, u32 messageId);
static void ShopUI_PrintItemBuyMessage(ShopUIWork *work, u32 messageId, u16 item, u32 price, u16 amount);
static void ShopUI_PrintTMBuyMessage(ShopUIWork *work, u32 messageId, u16 item, u32 price);
static void ShopUI_SetupMoveBuyMessage(ShopUIWork *work, u32 messageId, u16 move, u32 price);
static u32 ShopUI_ChangeItemAmount(s16 *amount, u16 max, s32 delta);
static u8 ShopUI_UpdateInput(ShopUIWork *work);
static void ShopUI_ClearListScreen(u32 index);
static void GetMoveTutorShopSortimentBits(GameSystem *gsys, u32 moveIndex, u32 tutor, u8 *learnable);

static const u8 BP_SHOP_ITEM_COUNTS[] = { 42, 18 };

static const u8 MOVE_TUTOR_SHOP_ITEM_COUNTS[] = { 15, 17, 13, 15 };

static const ConfirmDialogSetup sConfirmDialogSetup = { 1, 24, 13, 11, 25 };

// The price's format for money and for Battle Points
static const u32 SHOP_UI_CURRENCY_MSGIDS[] = { ScrcmdShop_Text_Empty_10, ScrcmdShop_Text_Bp_3 };

static const u16 MOVE_TUTOR_CURRENCY_ITEMS[] = { ITEM_RED_SHARD, ITEM_BLUE_SHARD, ITEM_YELLOW_SHARD, ITEM_GREEN_SHARD };

// The list file of the badge Poké Mart for each number of badges
static const u8 BADGE_SHOP_DATA_IDS[] = { 0, 1, 1, 2, 2, 3, 3, 4, 5 };

static const ShopWindowSetup sWindowShards = { 1, 5, 2, 5, 2, 11, 38 };

static const ShopWindowSetup sWindowBP = { 1, 2, 2, 8, 2, 11, 38 };

static const ShopWindowSetup sWindowList = { 1, 12, 1, 19, 16, 2, 54 };

static const ShopWindowSetup sWindowInfo = { 1, 5, 18, 27, 6, 11, 469 };

static const ShopWindowSetup sWindowTitle = { 1, 1, 1, 9, 2, 11, 20 };

static const ShopWindowSetup sWindowMoney = { 1, 1, 3, 9, 2, 11, 38 };

static const ShopWindowSetup sWindowInBag = { 1, 1, 15, 15, 2, 11, 415 };

static const ShopWindowSetup sWindowAmount = { 1, 18, 15, 13, 2, 11, 447 };

static const ShopWindowSetup sWindowMoveInfo = { 1, 1, 18, 30, 6, 11, 469 };

static const ShopWindowSetup sWindowMessage = { 1, 1, 19, 30, 4, 11, 631 };

// The level of a special mart for each value of KeyDataSave_GetProgress
static const int sSpecialMartLevels[] = { 0, 2, 4, 6, 8, 10 };

// The areas of BG 1 that the list's windows cover: all of them, and those of the amount
static const ShopRect sListRects[] = {
    { 0, 12, 32, 12 },
    { 0, 12, 32, 6 },
};

// clang-format off
static const CellActorSetup sActorSetups[] = {
    { 172, 22, 0, 0, 1 },
    { 172, 92, 0, 0, 0 },
    { 172, 132, 1, 0, 0 },
    { 224, 128, 2, 0, 0 },
    { 21, 172, 0, 0, 1 },
};

// clang-format on

// Where the camera looks while the shop is open, from the target, for each way the player faces
static const VecFx32 sCameraTargetOffsets[] = {
    { FX32_CONST(64), 0, FX32_CONST(-16) },
    { FX32_CONST(64), FX32_CONST(-32), 0 },
    { FX32_CONST(64), 0, 0 },
    { FX32_CONST(80), FX32_CONST(-16), 0 },
};

// clang-format off
static const SpecialPokemonMartHeader SPECIAL_POKEMON_MART_HEADERS[] = {
    { SHOP_ID_SPECIAL_MART_0_FIRST, { 26, 27, 28, 29, 30, 31 } },
    { SHOP_ID_SPECIAL_MART_0_FIRST + 1, { 32, 33, 34, 35, 36, 37 } },
    { SHOP_ID_SPECIAL_MART_0_FIRST + 2, { 38, 39, 40, 41, 42, 43 } },
    { SHOP_ID_SPECIAL_MART_0_LAST, { 44, 45, 46, 47, 48, 49 } },
    { SHOP_ID_SPECIAL_MART_1_FIRST, { 50, 51, 52, 53, 54, 55 } },
    { SHOP_ID_SPECIAL_MART_1_FIRST + 1, { 56, 57, 58, 59, 60, 61 } },
    { SHOP_ID_SPECIAL_MART_1_FIRST + 2, { 62, 63, 64, 65, 66, 67 } },
    { SHOP_ID_SPECIAL_MART_1_LAST, { 68, 69, 70, 71, 72, 73 } },
};

// clang-format on

// clang-format off
static const ShopItem BP_SHOP_ITEMS_TMS[] = {
    { ITEM_TM17, 6 },
    { ITEM_TM20, 6 },
    { ITEM_TM32, 6 },
    { ITEM_TM59, 6 },
    { ITEM_TM31, 12 },
    { ITEM_TM79, 12 },
    { ITEM_TM89, 12 },
    { ITEM_TM10, 18 },
    { ITEM_TM23, 18 },
    { ITEM_TM48, 18 },
    { ITEM_TM75, 18 },
    { ITEM_TM87, 18 },
    { ITEM_TM88, 18 },
    { ITEM_TM34, 24 },
    { ITEM_TM51, 24 },
    { ITEM_TM60, 24 },
    { ITEM_TM64, 24 },
    { ITEM_TM77, 24 },
};

// clang-format on

// clang-format off
static const MoveTutorShopItem MOVE_TUTOR_ITEMS_HUMILAU_CITY[] = {
    { { MOVE_BIND, 2 }, 0 },
    { { MOVE_SNORE, 2 }, 1 },
    { { MOVE_KNOCK_OFF, 4 }, 3 },
    { { MOVE_SYNTHESIS, 6 }, 4 },
    { { MOVE_HEAT_WAVE, 10 }, 8 },
    { { MOVE_ROLE_PLAY, 8 }, 7 },
    { { MOVE_HEAL_BELL, 4 }, 2 },
    { { MOVE_TAILWIND, 10 }, 12 },
    { { MOVE_SKY_ATTACK, 8 }, 6 },
    { { MOVE_PAIN_SPLIT, 10 }, 11 },
    { { MOVE_GIGA_DRAIN, 10 }, 9 },
    { { MOVE_DRAIN_PUNCH, 10 }, 10 },
    { { MOVE_ROOST, 6 }, 5 },
};

// clang-format on

// clang-format off
static const MoveTutorShopItem MOVE_TUTOR_ITEMS_DRIFTVEIL_CITY[] = {
    { { MOVE_BUG_BITE, 2 }, 1 },
    { { MOVE_COVET, 2 }, 0 },
    { { MOVE_SUPER_FANG, 6 }, 6 },
    { { MOVE_DUAL_CHOP, 6 }, 9 },
    { { MOVE_SIGNAL_BEAM, 4 }, 4 },
    { { MOVE_IRON_HEAD, 4 }, 5 },
    { { MOVE_SEED_BOMB, 6 }, 8 },
    { { MOVE_DRILL_RUN, 4 }, 2 },
    { { MOVE_BOUNCE, 4 }, 3 },
    { { MOVE_LOW_KICK, 8 }, 10 },
    { { MOVE_GUNK_SHOT, 8 }, 11 },
    { { MOVE_UPROAR, 6 }, 7 },
    { { MOVE_THUNDER_PUNCH, 10 }, 13 },
    { { MOVE_FIRE_PUNCH, 10 }, 12 },
    { { MOVE_ICE_PUNCH, 10 }, 14 },
};

// clang-format on

// clang-format off
static const MoveTutorShopItem MOVE_TUTOR_ITEMS_NACRENE_CITY[] = {
    { { MOVE_GASTRO_ACID, 6 }, 1 },
    { { MOVE_WORRY_SEED, 6 }, 0 },
    { { MOVE_SPITE, 8 }, 6 },
    { { MOVE_AFTER_YOU, 8 }, 3 },
    { { MOVE_HELPING_HAND, 8 }, 2 },
    { { MOVE_TRICK, 10 }, 8 },
    { { MOVE_MAGIC_ROOM, 8 }, 4 },
    { { MOVE_WONDER_ROOM, 8 }, 5 },
    { { MOVE_ENDEAVOR, 12 }, 11 },
    { { MOVE_OUTRAGE, 10 }, 10 },
    { { MOVE_RECYCLE, 10 }, 7 },
    { { MOVE_SNATCH, 12 }, 14 },
    { { MOVE_STEALTH_ROCK, 10 }, 9 },
    { { MOVE_SLEEP_TALK, 12 }, 12 },
    { { MOVE_SKILL_SWAP, 12 }, 13 },
};

// clang-format on

// clang-format off
static const MoveTutorShopItem MOVE_TUTOR_ITEMS_LENTIMAS_TOWN[] = {
    { { MOVE_MAGIC_COAT, 4 }, 3 },
    { { MOVE_BLOCK, 6 }, 4 },
    { { MOVE_EARTH_POWER, 8 }, 10 },
    { { MOVE_FOUL_PLAY, 8 }, 12 },
    { { MOVE_GRAVITY, 10 }, 14 },
    { { MOVE_MAGNET_RISE, 4 }, 2 },
    { { MOVE_IRON_DEFENSE, 2 }, 1 },
    { { MOVE_LAST_RESORT, 2 }, 0 },
    { { MOVE_SUPERPOWER, 10 }, 13 },
    { { MOVE_ELECTROWEB, 6 }, 6 },
    { { MOVE_ICY_WIND, 6 }, 7 },
    { { MOVE_AQUA_TAIL, 8 }, 9 },
    { { MOVE_DARK_PULSE, 10 }, 16 },
    { { MOVE_ZEN_HEADBUTT, 8 }, 11 },
    { { MOVE_DRAGON_PULSE, 10 }, 15 },
    { { MOVE_HYPER_VOICE, 6 }, 5 },
    { { MOVE_IRON_TAIL, 6 }, 8 },
};

// clang-format on

// clang-format off
static const ShopItem BP_SHOP_ITEMS_NORMAL[] = {
    { ITEM_PROTEIN, 1 },
    { ITEM_CALCIUM, 1 },
    { ITEM_IRON, 1 },
    { ITEM_ZINC, 1 },
    { ITEM_CARBOS, 1 },
    { ITEM_HP_UP, 1 },
    { ITEM_FIRE_STONE, 3 },
    { ITEM_THUNDERSTONE, 3 },
    { ITEM_WATER_STONE, 3 },
    { ITEM_LEAF_STONE, 3 },
    { ITEM_SCOPE_LENS, 8 },
    { ITEM_WIDE_LENS, 8 },
    { ITEM_MUSCLE_BAND, 8 },
    { ITEM_WISE_GLASSES, 8 },
    { ITEM_RAZOR_CLAW, 8 },
    { ITEM_RAZOR_FANG, 8 },
    { ITEM_BINDING_BAND, 8 },
    { ITEM_BRIGHT_POWDER, 12 },
    { ITEM_FOCUS_BAND, 12 },
    { ITEM_ZOOM_LENS, 12 },
    { ITEM_IRON_BALL, 12 },
    { ITEM_AIR_BALLOON, 12 },
    { ITEM_POWER_BRACER, 16 },
    { ITEM_POWER_BELT, 16 },
    { ITEM_POWER_LENS, 16 },
    { ITEM_POWER_BAND, 16 },
    { ITEM_POWER_ANKLET, 16 },
    { ITEM_POWER_WEIGHT, 16 },
    { ITEM_TOXIC_ORB, 16 },
    { ITEM_FLAME_ORB, 16 },
    { ITEM_WHITE_HERB, 16 },
    { ITEM_POWER_HERB, 16 },
    { ITEM_ABSORB_BULB, 16 },
    { ITEM_CELL_BATTERY, 16 },
    { ITEM_RED_CARD, 16 },
    { ITEM_EJECT_BUTTON, 16 },
    { ITEM_CHOICE_BAND, 24 },
    { ITEM_CHOICE_SPECS, 24 },
    { ITEM_CHOICE_SCARF, 24 },
    { ITEM_FOCUS_SASH, 24 },
    { ITEM_LIFE_ORB, 24 },
    { ITEM_RARE_CANDY, 24 },
};

// clang-format on

static const ShopItem *BP_SHOP_ITEMS[] = { BP_SHOP_ITEMS_NORMAL, BP_SHOP_ITEMS_TMS };

static const MoveTutorShopItem *MOVE_TUTOR_SHOP_ITEMS[] = {
    MOVE_TUTOR_ITEMS_DRIFTVEIL_CITY,
    MOVE_TUTOR_ITEMS_LENTIMAS_TOWN,
    MOVE_TUTOR_ITEMS_HUMILAU_CITY,
    MOVE_TUTOR_ITEMS_NACRENE_CITY,
};

// The windows: the title, the balance, the list, how many the bag holds, the amount, the description and messages
static const ShopWindowSetup *sBPShopWindows[] = {
    &sWindowTitle, &sWindowBP, &sWindowList, &sWindowInBag, &sWindowAmount, &sWindowInfo, &sWindowMessage,
};

static const ShopWindowSetup *sMoveTutorWindows[] = {
    &sWindowTitle, &sWindowShards, &sWindowList, &sWindowInBag, &sWindowAmount, &sWindowMoveInfo, &sWindowMessage,
};

static const ShopWindowSetup *sMartWindows[] = {
    &sWindowTitle, &sWindowMoney, &sWindowList, &sWindowInBag, &sWindowAmount, &sWindowInfo, &sWindowMessage,
};

BOOL ScriptCommand_Shop_CallFriendlyShopBuy(VM *vm, FieldScriptEnv *env) {
    u16 shopId = ScriptReadAny(vm, env);
    GameSystem *gsys;
    GameData *gameData;
    Field *field;
    void **heapPtr;
    FieldMessageBG *messageBGSystem;
    ShopScriptWork *shop;

    ScriptReadVar(vm, env);
    gsys = FieldScriptEnv_GetGameSystem(env);
    gameData = GSYS_GetGameData(gsys);
    field = GSYS_GetField(gsys);
    heapPtr = ScriptWork_GetUserHeapPtr(FieldScriptEnv_GetScriptWork(env));
    messageBGSystem = Field_GetMessageBGSystem(field);
    shop = GFL_HeapAllocate(HEAPID_GAME_EVENT, sizeof(ShopScriptWork), TRUE, "scrcmd_shop.c", 293);
    *heapPtr = shop;
    shop->work.font = MessageBGPrinter_GetFont(messageBGSystem);
    shop->work.trainerCard = getTrainerCardDataBlkAddress(gameData);
    shop->work.heapId = HEAPID_FIELD_MAP;
    shop->work.bag = GameData_GetBag(gameData);
    shop->work.battleSubwayScore =
        SaveControl_GetBlockPtr(GameData_GetSaveControl(gameData), SAVE_BLOCK_BATTLE_SUBWAY_SCORE);
    shop->work.records = GameData_GetRecords(gameData);
    shop->work.keyData = getKeyDataBlkAddress(GameData_GetSaveControl(gameData));
    switch (shopId) {
    case SHOP_ID_BADGE_MART:
        shop->shopId = shopId;
        break;
    case SHOP_ID_BP_ITEMS:
        shop->shopId = shopId;
        break;
    case SHOP_ID_BP_TMS:
        shop->shopId = shopId;
        break;
    case SHOP_ID_SPECIAL_MART_1_FIRST:
    case SHOP_ID_SPECIAL_MART_1_FIRST + 1:
    case SHOP_ID_SPECIAL_MART_1_FIRST + 2:
    case SHOP_ID_SPECIAL_MART_1_LAST:
    case SHOP_ID_SPECIAL_MART_0_FIRST:
    case SHOP_ID_SPECIAL_MART_0_FIRST + 1:
    case SHOP_ID_SPECIAL_MART_0_FIRST + 2:
    case SHOP_ID_SPECIAL_MART_0_LAST:
        shop->shopId = shopId;
        break;
    case SHOP_ID_MOVE_TUTOR_NACRENE:
    case SHOP_ID_MOVE_TUTOR_HUMILAU:
    case SHOP_ID_MOVE_TUTOR_LENTIMAS:
    case SHOP_ID_MOVE_TUTOR_DRIFTVEIL:
        shop->work.tutorIndex = 0;
        shop->shopId = shopId;
        break;
    default:
        // A Poké Mart's list
        shop->shopId = (u8)shopId;
        shop->subId = (u8)shopId;
        break;
    }
    switch (shopId) {
    case SHOP_ID_MOVE_TUTOR_DRIFTVEIL:
        shop->work.tutorIndex = 0;
        break;
    case SHOP_ID_MOVE_TUTOR_LENTIMAS:
        shop->work.tutorIndex = 1;
        break;
    case SHOP_ID_MOVE_TUTOR_HUMILAU:
        shop->work.tutorIndex = 2;
        break;
    case SHOP_ID_MOVE_TUTOR_NACRENE:
        shop->work.tutorIndex = 3;
        break;
    default:
        shop->work.tutorIndex = 0;
        break;
    }
    VM_SetNativeCallback(vm, ScriptNative_UpdateShopUI);
    if (shopId != SHOP_ID_BP_ITEMS && shopId != SHOP_ID_BP_TMS && shopId != SHOP_ID_MOVE_TUTOR_DRIFTVEIL &&
        shopId != SHOP_ID_MOVE_TUTOR_LENTIMAS && shopId != SHOP_ID_MOVE_TUTOR_HUMILAU &&
        shopId != SHOP_ID_MOVE_TUTOR_NACRENE) {
        GameBeacon_BroadcastShopping();
    }
    return TRUE;
}

// Turns the camera toward the counter, from the way the player faces
static void StartShopCameraAnim(ShopScriptWork *shop, Field *field, FieldCamera *camera) {
    FieldEvCameraAnimationSetup setup;
    u32 dir;

    shop->useBoundary = FieldCamera_IsUseBoundaryEnable(camera);
    FieldCamera_SetUseBoundaryEnable(camera, FALSE);
    FieldCameraAnim_EnsureInitDone(camera);
    dir = FieldPlayer_GetFaceDirection(Field_GetPlayer(field));
    FieldCamera_CoordsGetEye(camera, &setup.targetCoords.cameraPosition);
    FieldCamera_CoordsGetTarget(camera, &setup.targetCoords.targetPosition);
    FieldCamera_ClearBind(camera);
    setup.targetCoords.targetPosition.x += sCameraTargetOffsets[dir].x;
    setup.targetCoords.targetPosition.y += sCameraTargetOffsets[dir].y;
    setup.targetCoords.targetPosition.z += sCameraTargetOffsets[dir].z;
    setup.flags.animateExtraTranslation = FALSE;
    setup.flags.animatePitch = FALSE;
    setup.flags.animateYaw = FALSE;
    setup.flags.animateTargetDistance = FALSE;
    setup.flags.animateFOV = FALSE;
    setup.flags.animateTargetPosition = TRUE;
    FieldCameraAnim_SetAnimationRealTime(camera, &setup, 10);
}

static BOOL ScriptNative_UpdateShopUI(VM *vm, void *env) {
    ScriptWork *scriptWork = FieldScriptEnv_GetScriptWork(env);
    void **heapPtr = ScriptWork_GetUserHeapPtr(scriptWork);
    ShopScriptWork *shop = *heapPtr;
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    Field *field = GSYS_GetField(gsys);
    FieldCamera *camera = Field_GetCameraSystem(field);

    switch (shop->state) {
    case SHOP_SEQUENCE_FINISH_CAMERA_DELAY:
        FieldCamera_FinishDelay(camera);
        shop->state++;
        break;
    case SHOP_SEQUENCE_WAIT_CAMERA_DELAY:
        if (!FieldCamera_IsDelayActive(camera)) {
            shop->state++;
        }
        break;
    case SHOP_SEQUENCE_START_CAMERA:
        StartShopCameraAnim(shop, field, camera);
        shop->state++;
        break;
    case SHOP_SEQUENCE_WAIT_CAMERA:
        if (!FieldCamera_IsAnimating(camera)) {
            shop->state++;
            shop->work.state = SHOP_UI_SEQUENCE_INIT;
            setAlphaBlend_wrapper(FALSE);
        }
        break;
    case SHOP_SEQUENCE_UPDATE_UI:
        if (ShopUI_Update(gsys, &shop->work, shop->shopId, shop->subId)) {
            if (shop->work.boughtMove == TRUE) {
                shop->state = SHOP_SEQUENCE_CHOOSE_POKEMON;
            } else {
                shop->state++;
            }
        }
        break;
    case SHOP_SEQUENCE_RETURN_CAMERA: {
        FieldEvCameraAnimationFlags flags = { FALSE, FALSE, FALSE, FALSE, FALSE, TRUE };

        FieldCameraAnim_SetReturnAnimation(camera, &flags, 8);
        shop->state++;
        shop->unk1 = 0;
        break;
    }
    case SHOP_SEQUENCE_WAIT_RETURN_CAMERA:
        if (!FieldCamera_IsAnimating(camera)) {
            FieldCamera_ResetBind(camera);
            FieldCamera_SetUseBoundaryEnable(camera, shop->useBoundary);
            FieldCamera_EnableDelay(camera);
            FieldCameraAnim_EVCameraEnd(camera);
            setAlphaBlend_wrapper(TRUE);
            shop->state++;
        }
        break;
    case SHOP_SEQUENCE_END:
        GFL_HeapFree(*heapPtr);
        return TRUE;
    case SHOP_SEQUENCE_CHOOSE_POKEMON: {
        GameEvent *event = ScriptWork_GetEvent(scriptWork);
        ShopMoveTutorListArgs args;

        args.chosen = &shop->chosen;
        args.slot = &shop->slot;
        GetMoveTutorShopSortimentBits(gsys, shop->work.tutorMoveIndex, shop->work.tutorIndex, &args.learnable);
        args.move = shop->work.move;
        GameEvent_ChainNext(event, GameEvent_CreateOverlayDelegate(gsys, OVERLAY_EVENT_POKEMON_STATUS,
                                                                   EventMoveTutorPokemonSelect_Create, &args));
        shop->state++;
        break;
    }
    case SHOP_SEQUENCE_SET_RESULT: {
        EventWork *eventWork = GameData_GetEventWork(GSYS_GetGameData(gsys));
        u16 *result = EventWork_GetWorkPtr(eventWork, SHOP_VAR_RESULT);
        u16 *move = EventWork_GetWorkPtr(eventWork, SHOP_VAR_MOVE);
        u16 *slot = EventWork_GetWorkPtr(eventWork, SHOP_VAR_SLOT);
        u16 *price = EventWork_GetWorkPtr(eventWork, SHOP_VAR_PRICE);
        u8 learnable;

        *move = shop->work.move;
        *slot = shop->slot;
        *price = shop->work.price;
        if (shop->chosen != 0) {
            GetMoveTutorShopSortimentBits(gsys, shop->work.tutorMoveIndex, shop->work.tutorIndex, &learnable);
            if (learnable & (1 << shop->slot)) {
                *result = MOVE_TUTOR_RESULT_CAN_LEARN;
            } else {
                *result = MOVE_TUTOR_RESULT_CANNOT_LEARN;
            }
        } else {
            *result = MOVE_TUTOR_RESULT_NONE;
        }
        shop->state = SHOP_SEQUENCE_END;
        break;
    }
    }
    return FALSE;
}

static void ShopUI_Init(GameSystem *gsys, ShopUIWork *work, u32 shopId, u32 subId) {
    GameData *gameData = GSYS_GetGameData(gsys);

    // The player's info goes unused
    GetGameDataPlayerInfo(gameData);
    work->listMode = SHOP_LIST_ITEMS;
    shopId = ShopUI_LoadMessageData(work, shopId);
    switch (shopId) {
    case SHOP_ID_BADGE_MART:
        ShopUI_LoadPokemonMartItems(work, shopId, subId, getBadgeCount(getTrainerCardDataBlkAddress(gameData)));
        break;
    case SHOP_ID_BP_ITEMS:
        ShopUI_LoadBPShopItems(work, 0);
        work->currency = SHOP_CURRENCY_BP;
        break;
    case SHOP_ID_BP_TMS:
        work->currency = SHOP_CURRENCY_BP;
        work->listMode = SHOP_LIST_TMS;
        ShopUI_LoadBPShopItems(work, 1);
        break;
    case SHOP_ID_SPECIAL_MART_1_FIRST:
    case SHOP_ID_SPECIAL_MART_1_FIRST + 1:
    case SHOP_ID_SPECIAL_MART_1_FIRST + 2:
    case SHOP_ID_SPECIAL_MART_1_LAST:
    case SHOP_ID_SPECIAL_MART_0_FIRST:
    case SHOP_ID_SPECIAL_MART_0_FIRST + 1:
    case SHOP_ID_SPECIAL_MART_0_FIRST + 2:
    case SHOP_ID_SPECIAL_MART_0_LAST:
        ShopUI_LoadSpecialPokemonMartItems(work, shopId);
        break;
    case SHOP_ID_MOVE_TUTOR_NACRENE:
    case SHOP_ID_MOVE_TUTOR_HUMILAU:
    case SHOP_ID_MOVE_TUTOR_LENTIMAS:
    case SHOP_ID_MOVE_TUTOR_DRIFTVEIL:
        work->currency = SHOP_CURRENCY_SHARDS;
        work->listMode = SHOP_LIST_MOVES;
        ShopUI_LoadMoveTutorItems(work, work->tutorIndex);
        break;
    default:
        ShopUI_LoadPokemonMartItems(work, shopId, subId, 0);
        break;
    }
    ShopUI_LoadCurrencyDisplayMessage(work, work->currency);
    ShopUI_LoadG2D(work);
    ShopUI_SetupBmpWindow(work);
    ShopUI_SetupSprites(work);
    ShopUI_UpdateMoneyDisplay(work);
    ShopUI_SetupMenuList(work);
    if (work->listMode == SHOP_LIST_MOVES) {
        ShopUI_LoadItemSprite(work, MOVE_TUTOR_CURRENCY_ITEMS[work->tutorIndex]);
    }
}

static void ShopUI_LoadCurrencyDisplayMessage(ShopUIWork *work, u8 currency) {
    if (currency == SHOP_CURRENCY_SHARDS) {
        work->priceFormat = GFL_MessageDataLoadStringBufferNew(work->messageData, ScrcmdShop_Text_Shards);
    } else if (currency == SHOP_CURRENCY_BP) {
        work->priceFormat = GFL_MessageDataLoadStringBufferNew(work->messageData, ScrcmdShop_Text_Bp);
    } else {
        work->priceFormat = GFL_MessageDataLoadStringBufferNew(work->messageData, ScrcmdShop_Text_Empty_4);
    }
    work->ownedLabel = GFL_MessageDataLoadStringBufferNew(work->messageData, ScrcmdShop_Text_Empty_5);
}

static u32 ShopUI_GetBalance(ShopUIWork *work) {
    if (work->currency == SHOP_CURRENCY_SHARDS) {
        return BagSave_GetItemCountByID(work->bag, MOVE_TUTOR_CURRENCY_ITEMS[work->tutorIndex], work->heapId);
    }
    if (work->currency == SHOP_CURRENCY_BP) {
        return BSubwayScoreData_GetBattlePoints(work->battleSubwayScore);
    }
    return getCash(work->trainerCard);
}

// Chooses an item: says why it can't be bought, or asks for the amount, or asks whether to buy one
static void ShopUI_TryBuyItem(ShopUIWork *work) {
    u32 balance = ShopUI_GetBalance(work);
    u16 owned = BagSave_GetItemCountByID(work->bag, work->item, work->heapId);

    if (!BagSave_CheckAvailItemSpace(work->bag, work->item, 1, work->heapId)) {
        ShopUI_SetStatusDialogue(work, ScrcmdShop_Text_CantTakeAnyMore, work->item, FALSE);
        work->state = SHOP_UI_SEQUENCE_WAIT_MESSAGE;
        work->nextState = SHOP_UI_SEQUENCE_RETURN_TO_LIST;
        return;
    }
    if (balance < work->price) {
        if (work->currency == SHOP_CURRENCY_MONEY) {
            ShopUI_SetStatusDialogue(work, ScrcmdShop_Text_DontHaveEnoughMoney, work->item, FALSE);
        } else {
            ShopUI_SetStatusDialogue(work, ScrcmdShop_Text_DontHaveEnoughBp, work->item, FALSE);
        }
        work->state = SHOP_UI_SEQUENCE_WAIT_MESSAGE;
        work->nextState = SHOP_UI_SEQUENCE_RETURN_TO_LIST;
        return;
    }
    if (balance >= work->price && balance < work->price * 2) {
        ShopUI_SetBuyConfirmMessage(work, work->listMode);
        work->state = SHOP_UI_SEQUENCE_WAIT_MESSAGE;
        work->nextState = SHOP_UI_SEQUENCE_CONFIRM_ONE;
        return;
    }
    if (work->listMode == SHOP_LIST_ITEMS) {
        ShopUI_SetStatusDialogue(work, ScrcmdShop_Text_CertainlyHowManyWould, work->item, FALSE);
        work->state = SHOP_UI_SEQUENCE_WAIT_MESSAGE;
        work->nextState = SHOP_UI_SEQUENCE_SHOW_AMOUNT;
        work->maxAmount = balance / work->price;
        if (work->maxAmount > 99) {
            work->maxAmount = 99;
        }
        if (work->maxAmount + owned > PML_ItemGetMaxStorageCount(work->item)) {
            work->maxAmount = PML_ItemGetMaxStorageCount(work->item) - owned;
        }
    } else {
        ShopUI_SetBuyConfirmMessage(work, work->listMode);
        work->state = SHOP_UI_SEQUENCE_WAIT_MESSAGE;
        work->nextState = SHOP_UI_SEQUENCE_CONFIRM;
    }
}

// The same for a move
static void ShopUI_TryBuyMove(ShopUIWork *work) {
    if (ShopUI_GetBalance(work) < work->price) {
        ShopUI_SetStatusDialogue(work, ScrcmdShop_Text_DontHaveEnough, MOVE_TUTOR_CURRENCY_ITEMS[work->tutorIndex],
                                 TRUE);
        work->state = SHOP_UI_SEQUENCE_WAIT_MESSAGE;
        work->nextState = SHOP_UI_SEQUENCE_RETURN_TO_LIST;
        return;
    }
    ShopUI_SetBuyConfirmMessage(work, work->listMode);
    work->state = SHOP_UI_SEQUENCE_WAIT_MESSAGE;
    work->nextState = SHOP_UI_SEQUENCE_CONFIRM;
}

static void ShopUI_UpdateItemBrowse(ShopUIWork *work) {
    s32 index;

    if (!PrintQueue_IsEmpty(work->printQueue)) {
        return;
    }
    if (work->listShown == 0) {
        BmpWindow_TransferNow(work->windows[2]);
        work->listShown++;
    }
    index = BmpMenuList_Update(work->list);
    if (index == BMP_MENU_LIST_NULL) {
        return;
    }
    if (index == BMP_MENU_LIST_CANCEL) {
        work->state = SHOP_UI_SEQUENCE_EXIT;
        return;
    }
    work->item = work->entries[index].item;
    work->price = work->entries[index].price;
    work->tutorMoveIndex = work->tutorMoveIndices[index];
    work->amount = 1;
    if (work->currency == SHOP_CURRENCY_SHARDS) {
        ShopUI_TryBuyMove(work);
    } else {
        ShopUI_TryBuyItem(work);
    }
}

static u8 ShopUI_WaitAB(ShopUIWork *work) {
    u32 state = PrintStream_GetState(work->printStream);

    if (state == PRINT_STREAM_DONE) {
        PrintStream_Delete(work->printStream);
        return work->nextState;
    } else if (state == PRINT_STREAM_RUNNING) {
        if ((GCTX_HIDGetHeldKeys() & PAD_BUTTON_A) || (GCTX_HIDGetHeldKeys() & PAD_BUTTON_B)) {
            PrintStream_SkipWait(work->printStream, 0);
        }
    } else if (state == PRINT_STREAM_PAUSED) {
        if ((GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) || (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B)) {
            PrintStream_Continue(work->printStream);
            GFL_SoundSEPlay(SEQ_SE_MESSAGE);
        }
    }
    return work->state;
}

static void ShopUI_SpendMoney(ShopUIWork *work, u32 amount) {
    if (work->currency == SHOP_CURRENCY_MONEY) {
        subCashFromTotal(work->trainerCard, amount);
        RecordAdd(work->records, RECORD_MONEY_SPENT, amount);
    } else {
        BSubwayScoreData_SubBattlePoints(work->battleSubwayScore, amount);
        RecordAdd(work->records, RECORD_BP_SPENT, amount);
    }
    RecordAddOne(work->records, RECORD_SHOP_PURCHASES);
}

static BOOL ShopUI_Update(GameSystem *gsys, ShopUIWork *work, u32 shopId, u32 subId) {
    // Six unused bytes retained with the shop menu resources.
    static const u8 sUnk021d091e[6] = { 0 };

    u32 result;

    switch (work->state) {
    case SHOP_UI_SEQUENCE_INIT:
        ShopUI_Init(gsys, work, shopId, subId);
        work->state++;
        break;
    case SHOP_UI_SEQUENCE_BROWSE:
        ShopUI_UpdateItemBrowse(work);
        break;
    case SHOP_UI_SEQUENCE_SHOW_AMOUNT:
        ShopUI_PrintBagCount(work, work->item);
        ShopUI_UpdateItemAmountDisplay(work, work->amount, work->price);
        CellActor_SetVisible(work->actors[3], TRUE);
        work->state = SHOP_UI_SEQUENCE_CHOOSE_AMOUNT;
        break;
    case SHOP_UI_SEQUENCE_CHOOSE_AMOUNT:
        work->state = ShopUI_UpdateInput(work);
        break;
    case SHOP_UI_SEQUENCE_RETURN_TO_LIST:
        ShopUI_ClearListScreen(0);
        BmpWindow_FlushMap(work->windows[2]);
        BmpWindow_FlushMap(work->windows[5]);
        GFL_BGSystemQueueScriptLoad(1);
        CellActor_SetVisible(work->actors[3], FALSE);
        BmpMenuList_Redraw(work->list);
        work->state = SHOP_UI_SEQUENCE_BROWSE;
        break;
    case SHOP_UI_SEQUENCE_CONFIRM_ONE:
        ShopUI_ClearListScreen(1);
        BmpWindow_FlushMap(work->windows[2]);
        CellActor_SetVisible(work->actors[3], FALSE);
        work->confirmDialog = ShopUI_CreateConfirmDialog(&sConfirmDialogSetup, 1, 9, 0, work->heapId);
        if (work->listMode != SHOP_LIST_TMS) {
            ShopUI_PrintBagCount(work, work->item);
        }
        work->state = SHOP_UI_SEQUENCE_WAIT_CONFIRM;
        break;
    case SHOP_UI_SEQUENCE_CONFIRM:
        ShopUI_ClearListScreen(1);
        BmpWindow_FlushMap(work->windows[2]);
        CellActor_SetVisible(work->actors[3], FALSE);
        work->confirmDialog = ShopUI_CreateConfirmDialog(&sConfirmDialogSetup, 1, 9, 0, work->heapId);
        work->state = SHOP_UI_SEQUENCE_WAIT_CONFIRM;
        break;
    case SHOP_UI_SEQUENCE_WAIT_CONFIRM:
        result = ConfirmDialog_Update(work->confirmDialog);
        if (result == BMP_MENU_NULL) {
            break;
        }
        if (result == CONFIRM_DIALOG_RESULT_YES) {
            if (work->listMode == SHOP_LIST_MOVES) {
                work->state = SHOP_UI_SEQUENCE_BUY_MOVE;
            } else {
                work->state = SHOP_UI_SEQUENCE_BUY_ITEM;
            }
            ShopUI_ClearListScreen(1);
            BmpMenuList_Redraw(work->list);
            BmpWindow_FlushMap(work->windows[2]);
            GFL_BGSystemQueueScriptLoad(1);
        } else if (result == BMP_MENU_CANCEL) {
            work->state = SHOP_UI_SEQUENCE_RETURN_TO_LIST;
        }
        break;
    case SHOP_UI_SEQUENCE_BUY_ITEM:
        GFL_SoundSEPlay(SEQ_SE_SYS_22);
        ShopUI_SetStatusDialogue(work, ScrcmdShop_Text_HereThankPutAway, work->item, work->amount > 1);
        ShopUI_SpendMoney(work, work->price * work->amount);
        ShopUI_UpdateMoneyDisplay(work);
        BagSave_AddItem(work->bag, work->item, work->amount, work->heapId);
        work->state = SHOP_UI_SEQUENCE_WAIT_MESSAGE;
        work->nextState = SHOP_UI_SEQUENCE_PREMIER_BALL;
        break;
    case SHOP_UI_SEQUENCE_BUY_MOVE:
        ShopUI_SetStatusDialogue(work, ScrcmdShop_Text_PickPokemonWantLearn, work->item, FALSE);
        work->state = SHOP_UI_SEQUENCE_WAIT_MESSAGE;
        work->nextState = SHOP_UI_SEQUENCE_TEACH_MOVE;
        break;
    case SHOP_UI_SEQUENCE_TEACH_MOVE:
        work->boughtMove = TRUE;
        work->move = work->item;
        work->state = SHOP_UI_SEQUENCE_EXIT;
        break;
    case SHOP_UI_SEQUENCE_PREMIER_BALL:
        // A Premier Ball for ten Poké Balls
        if (work->item == ITEM_POKE_BALL && work->amount >= 10) {
            ShopUI_SetStatusDialogue(work, ScrcmdShop_Text_AlsoGetPremierBall, work->item, FALSE);
            BagSave_AddItem(work->bag, ITEM_PREMIER_BALL, 1, work->heapId);
            RecordAddOne(work->records, RECORD_PREMIER_BALLS);
            work->state = SHOP_UI_SEQUENCE_WAIT_MESSAGE;
            work->nextState = SHOP_UI_SEQUENCE_RETURN_TO_LIST;
        } else {
            work->state = SHOP_UI_SEQUENCE_RETURN_TO_LIST;
        }
        break;
    case SHOP_UI_SEQUENCE_WAIT_MESSAGE:
        work->state = ShopUI_WaitAB(work);
        break;
    case SHOP_UI_SEQUENCE_EXIT:
        ShopUI_FreeMenuList(work);
        ShopUI_FreeCellActorResources(work);
        ShopUI_FreeSprites(work);
        ShopUI_FreeBG(work);
        ShopUI_FreeListMenu(work);
        ShopUI_FreeText(work);
        return TRUE;
    }
    PrintQueue_Main(work->printQueue);
    PrintWindow_Flush(&work->printWindow, work->printQueue);
    GFL_TCBExManagerUpdate(work->tcbManager);
    GFL_TCBExManagerUpdate(work->tcbManager);
    return FALSE;
}

static BOOL ShopUI_CheckSellingTMHM(ShopItem *items, int count) {
    BOOL tmhm = PML_ItemIsTMHM(items[0].item);
    int i;

    // Each item's result is dropped: a check that a list doesn't mix TMs with other items, without its assert
    for (i = 0; i < count; i++) {
        PML_ItemIsTMHM(items[i].item);
    }
    return tmhm;
}

static void ShopUI_AppendOption(ShopUIWork *work, u32 index, u8 mode, u32 item, MessageData *messageData) {
    if (mode == SHOP_LIST_MOVES) {
        loadMoveNameToStringBuffer(work->wordSet, 1, item);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->message, work->moveLabelFormat);
        ListMenuCore_AppendStringBufOption(&work->options[index], work->message, index, work->heapId);
    } else if (mode == SHOP_LIST_TMS) {
        WordSetNumber(work->wordSet, 0, item - ITEM_TM01 + 1, 2, NUMBER_PAD_ZERO, 1);
        loadMoveNameToStringBuffer(work->wordSet, 1, PML_ItemGetTMMoveID(item));
        GFL_WordSetFormatStringBuffer(work->wordSet, work->message, work->moveLabelFormat);
        ListMenuCore_AppendStringBufOption(&work->options[index], work->message, index, work->heapId);
    } else {
        ListMenuCore_AppendMessageOption(&work->options[index], messageData, item, index, work->heapId);
    }
}

static void ShopUI_LoadPokemonMartItems(ShopUIWork *work, u32 shopId, u32 fileId, u32 badges) {
    int count;
    MessageData *messageData;
    u8 *counts;
    u16 *items;
    u32 file;
    int i;

    messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_ITEM_NAMES, work->heapId);
    counts = GFL_ArcSystemReadHeapNew(ARCID_SHOP_ITEM_COUNTS, 0, HEAPID_TAIL(work->heapId));
    if (shopId == SHOP_ID_BADGE_MART) {
        file = BADGE_SHOP_DATA_IDS[badges];
    } else {
        file = fileId + 6;
    }
    items = GFL_ArcSystemReadHeapNew(ARCID_SHOP_ITEMS, file, HEAPID_TAIL(work->heapId));
    if (PML_ItemIsTMHM(items[0])) {
        work->listMode = SHOP_LIST_TMS;
    }
    count = counts[file];
    work->options = ListMenuCore_CreateOptionList(count + 1, work->heapId);
    for (i = 0; i < count; i++) {
        u16 item = items[i];

        ShopUI_AppendOption(work, i, work->listMode, item, messageData);
        work->entries[i].item = item;
        work->entries[i].price = PassPower_ApplyBargain(GetItemParam(item, ITEM_PARAM_PRICE, work->heapId));
    }
    work->entryCount = i;
    ShopUI_CheckSellingTMHM(work->entries, work->entryCount);
    ListMenuCore_AppendMessageOption(&work->options[i], work->messageData, ScrcmdShop_Text_Cancel, BMP_MENU_LIST_CANCEL,
                                     work->heapId);
    GFL_HeapFree(items);
    GFL_HeapFree(counts);
    GFL_MessageDataFree(messageData);
}

static void ShopUI_LoadBPShopItems(ShopUIWork *work, u32 index) {
    int count;
    int i = 0;
    MessageData *messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_ITEM_NAMES, work->heapId);
    const ShopItem *items = BP_SHOP_ITEMS[index];

    count = BP_SHOP_ITEM_COUNTS[index];
    work->options = ListMenuCore_CreateOptionList(count + 1, work->heapId);
    for (; i < count; i++) {
        ShopUI_AppendOption(work, i, work->listMode, items[i].item, messageData);
        work->entries[i].item = items[i].item;
        work->entries[i].price = items[i].price;
    }
    work->entryCount = i;
    ListMenuCore_AppendMessageOption(&work->options[i], work->messageData, ScrcmdShop_Text_Cancel, BMP_MENU_LIST_CANCEL,
                                     work->heapId);
    GFL_MessageDataFree(messageData);
}

static void ShopUI_LoadSpecialPokemonMartItems(ShopUIWork *work, int shopId) {
    u32 fileId = 0;
    u32 level = 0;
    int value;
    u32 i;

    if (shopId >= SHOP_ID_SPECIAL_MART_0_FIRST && shopId <= SHOP_ID_SPECIAL_MART_0_LAST) {
        value = KeyDataSave_GetProgress(work->keyData, 0);
    } else {
        value = KeyDataSave_GetProgress(work->keyData, 1);
    }
    for (i = 0; i < NELEMS(sSpecialMartLevels); i++) {
        if (value >= sSpecialMartLevels[i]) {
            level = i;
        }
    }
    for (i = 0; i < NELEMS(SPECIAL_POKEMON_MART_HEADERS); i++) {
        if (shopId == SPECIAL_POKEMON_MART_HEADERS[i].shopId) {
            fileId = SPECIAL_POKEMON_MART_HEADERS[i].fileIds[level];
            break;
        }
    }
    ShopUI_LoadPokemonMartItems(work, shopId, fileId, 8);
}

static void ShopUI_LoadMoveTutorItems(ShopUIWork *work, u32 tutor) {
    int i = 0;
    MessageData *messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_ITEM_NAMES, work->heapId);
    const MoveTutorShopItem *items = MOVE_TUTOR_SHOP_ITEMS[tutor];
    int count = MOVE_TUTOR_SHOP_ITEM_COUNTS[tutor];

    work->options = ListMenuCore_CreateOptionList(count + 1, work->heapId);
    for (; i < count; i++) {
        ShopItem item = items[i].item;
        u16 index = items[i].index;

        ShopUI_AppendOption(work, index, work->listMode, item.item, messageData);
        work->entries[index].item = item.item;
        work->entries[index].price = item.price;
        work->tutorMoveIndices[index] = i;
    }
    work->entryCount = i;
    ListMenuCore_AppendMessageOption(&work->options[i], work->messageData, ScrcmdShop_Text_Cancel, BMP_MENU_LIST_CANCEL,
                                     work->heapId);
    GFL_MessageDataFree(messageData);
}

static void ShopUI_FreeListMenu(ShopUIWork *work) {
    ListMenuCore_FreeOptionList(work->options);
}

static u32 ShopUI_LoadMessageData(ShopUIWork *work, u32 shopId) {
    work->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SCRIPT_MESSAGE, SCRIPT_TEXT_SCRCMD_SHOP, work->heapId);
    work->itemInfoMessageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_ITEM_DESCRIPTIONS, work->heapId);
    work->moveInfoMessageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_MOVE_DESCRIPTIONS, work->heapId);
    work->wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
    work->message = GFL_StringBufCreate(200, work->heapId);
    work->tcbManager = GFL_TCBExManagerCreate(work->heapId, work->heapId, 32, 32);
    work->moveLabelFormat = GFL_MessageDataLoadStringBufferNew(work->messageData, ScrcmdShop_Text_Empty_13);
    return shopId;
}

static void ShopUI_FreeText(ShopUIWork *work) {
    GFL_TCBExManagerFree(work->tcbManager);
    GFL_WordSetSystemFree(work->wordSet);
    GFL_StringBufFree(work->moveLabelFormat);
    GFL_StringBufFree(work->message);
    GFL_StringBufFree(work->ownedLabel);
    GFL_StringBufFree(work->priceFormat);
    GFL_MessageDataFree(work->messageData);
    GFL_MessageDataFree(work->itemInfoMessageData);
    GFL_MessageDataFree(work->moveInfoMessageData);
}

static void ShopUI_LoadG2D(ShopUIWork *work) {
    ArcTool *arc;

    G2_BlendNone();
    arc = GFL_ArcSystemCreateFileHandle(ARCID_SCRCMD_SHOP, work->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 1, 0, 0, 0x60, work->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 0, 2, 100, 0, FALSE, work->heapId);
    if (work->listMode == SHOP_LIST_MOVES) {
        GFL_G2DIOLoadNSCRSync(arc, 4, 2, 0, 100, 0, FALSE, work->heapId);
    } else {
        GFL_G2DIOLoadNSCRSync(arc, 2, 2, 0, 100, 0, FALSE, work->heapId);
    }
    GFL_ArcToolFree(arc);
    LoadSystemMessageBox(1, 228, 9, 0, work->heapId);
    GFL_BGSystemClearScript(1);
    GFL_BGSystemSetBGPriority(2, 1);
}

static void ShopUI_FreeBG(ShopUIWork *work) {
    GFL_BGSystemClearScript(1);
    GFL_BGSystemClearScript(2);
    GFL_BGSystemSetBGPriority(2, 0);
    setAlphaBlend_wrapper(TRUE);
}

static void ShopUI_CreateCellActors(ShopUIWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_SCRCMD_SHOP, work->heapId);

    work->res[0].palette = CellActorSystem_LoadPlttRange(arc, 11, 0, 0, 0, 1, work->heapId);
    work->res[0].chars = CellActorSystem_LoadChars(arc, 8, 0, 0, work->heapId);
    work->res[1].chars = CellActorSystem_LoadChars(arc, 5, 0, 0, work->heapId);
    work->res[0].cellAnims = CellActorSystem_LoadCellAnims(arc, 9, 10, work->heapId);
    work->res[1].cellAnims = CellActorSystem_LoadCellAnims(arc, 6, 7, work->heapId);
    GFL_ArcToolFree(arc);
}

static void ShopUI_LoadItemIconResources(ShopUIWork *work) {
    work->res[2].palette = CellActorSystem_LoadPlttRange(
        work->iconArc, GetItemGraphicsDataID(ITEM_MASTER_BALL, ITEM_FILE_ICON_PLTT), 0, 32, 0, 1, work->heapId);
    work->res[2].chars = CellActorSystem_LoadChars(
        work->iconArc, GetItemGraphicsDataID(ITEM_MASTER_BALL, ITEM_FILE_ICON_CHAR), 0, 0, work->heapId);
    work->res[2].cellAnims = CellActorSystem_LoadCellAnims(work->iconArc, 1, 0, work->heapId);
}

// Shows an item's icon, or hides it for anything past the last item. The move tutors show their shard's
static void ShopUI_LoadItemSprite(ShopUIWork *work, u16 item) {
    NNSG2dCharacterData *character;
    NNSG2dPaletteData *palette;
    void *nclr;
    void *ncgr;

    if (item <= ITEM_LAST) {
        nclr = GFL_G2DIOReadNCLRArc(work->iconArc, GetItemGraphicsDataID(item, ITEM_FILE_ICON_PLTT), &palette,
                                    work->heapId);
        ncgr = GFL_G2DIOReadOBJNCGRArc(work->iconArc, GetItemGraphicsDataID(item, ITEM_FILE_ICON_CHAR), FALSE,
                                       &character, work->heapId);
        CellActorSystem_ReplacePlttData(work->res[2].palette, palette, 1);
        CellActorSystem_ReplaceCharData(work->res[2].chars, character);
        GFL_HeapFree(nclr);
        GFL_HeapFree(ncgr);
        CellActor_SetVisible(work->actors[4], TRUE);
    } else {
        CellActor_SetVisible(work->actors[4], FALSE);
    }
    if (work->listMode == SHOP_LIST_MOVES) {
        CellActorPosition pos;

        pos.x = 22;
        pos.y = 28;
        CellActor_SetVisible(work->actors[4], TRUE);
        CellActor_SetSurfacePosition(work->actors[4], &pos, 0);
    }
}

static void ShopUI_CreateActors(ShopUIWork *work) {
    work->actors[0] = CellActor_Create(work->cellActorUnit, work->res[0].chars, work->res[0].palette,
                                       work->res[0].cellAnims, &sActorSetups[0], 0, work->heapId);
    work->actors[1] = CellActor_Create(work->cellActorUnit, work->res[1].chars, work->res[0].palette,
                                       work->res[1].cellAnims, &sActorSetups[1], 0, work->heapId);
    work->actors[2] = CellActor_Create(work->cellActorUnit, work->res[1].chars, work->res[0].palette,
                                       work->res[1].cellAnims, &sActorSetups[2], 0, work->heapId);
    work->actors[3] = CellActor_Create(work->cellActorUnit, work->res[1].chars, work->res[0].palette,
                                       work->res[1].cellAnims, &sActorSetups[3], 0, work->heapId);
    CellActor_SetAutoAnim(work->actors[3], TRUE);
    work->actors[4] = CellActor_Create(work->cellActorUnit, work->res[2].chars, work->res[2].palette,
                                       work->res[2].cellAnims, &sActorSetups[4], 0, work->heapId);
    CellActor_SetVisible(work->actors[1], FALSE);
    CellActor_SetVisible(work->actors[2], FALSE);
    CellActor_SetVisible(work->actors[3], FALSE);
}

static void ShopUI_SetupSprites(ShopUIWork *work) {
    work->cellActorUnit = CellActorUnit_Create(5, 1, work->heapId);
    CellActorUnit_SetActive(work->cellActorUnit, TRUE);
    ShopUI_CreateCellActors(work);
    work->iconArc = GFL_ArcSystemCreateFileHandle(ARCID_ITEMGRA, work->heapId);
    ShopUI_LoadItemIconResources(work);
    ShopUI_CreateActors(work);
}

static void ShopUI_FreeCellActorResources(ShopUIWork *work) {
    CellActorSystem_FreeCellAnims(work->res[2].cellAnims);
    CellActorSystem_FreeCellAnims(work->res[1].cellAnims);
    CellActorSystem_FreeCellAnims(work->res[0].cellAnims);
    CellActorSystem_FreeChars(work->res[2].chars);
    CellActorSystem_FreeChars(work->res[1].chars);
    CellActorSystem_FreeChars(work->res[0].chars);
    CellActorSystem_FreePltt(work->res[2].palette);
    CellActorSystem_FreePltt(work->res[0].palette);
    GFL_ArcToolFree(work->iconArc);
    CellActorUnit_Delete(work->cellActorUnit);
}

static void ShopUI_SetupBmpWindow(ShopUIWork *work) {
    const ShopWindowSetup **setups;
    StringBuf *stringBuffer;
    int i;

    if (work->currency == SHOP_CURRENCY_SHARDS) {
        setups = sMoveTutorWindows;
    } else if (work->currency == SHOP_CURRENCY_BP) {
        setups = sBPShopWindows;
    } else {
        setups = sMartWindows;
    }
    for (i = 0; i < 7; i++) {
        const ShopWindowSetup *setup = setups[i];

        work->windows[i] =
            BmpWindow_CreateDynamic(setup->bg, setup->x, setup->y, setup->width, setup->height, setup->palette, 1);
    }
    stringBuffer = GFL_MessageDataLoadStringBufferNew(work->messageData, ScrcmdShop_Text_Money);
    GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(work->windows[0]), 0, 0, stringBuffer, work->font,
                                   PRINT_COLOR(15, 2, 15));
    GFL_StringBufFree(stringBuffer);
    PrintWindow_Init(&work->printWindow, work->windows[2]);
    work->printQueue = PrintQueue_CreateDefault(work->heapId);
    if (work->currency == SHOP_CURRENCY_BP || work->currency == SHOP_CURRENCY_SHARDS) {
        BmpWindow_TransferNow(work->windows[1]);
    } else {
        BmpWindow_TransferNow(work->windows[0]);
        BmpWindow_TransferNow(work->windows[1]);
    }
}

static void ShopUI_FreeSprites(ShopUIWork *work) {
    int i;

    PrintQueue_Clear(work->printQueue);
    PrintQueue_Free(work->printQueue);
    for (i = 0; i < 7; i++) {
        BmpWindow_Free(work->windows[i]);
    }
}

static void ShopUI_UpdateMoneyDisplay(ShopUIWork *work) {
    StringBuf *format;
    StringBuf *stringBuffer;
    GFLBitmap *bitmap;

    if (work->currency == SHOP_CURRENCY_SHARDS) {
        format = GFL_MessageDataLoadStringBufferNew(work->messageData, ScrcmdShop_Text_X_2);
        stringBuffer = GFL_StringBufCreate(10, work->heapId);
        WordSetNumber(work->wordSet, 0,
                      BagSave_GetItemCountByID(work->bag, MOVE_TUTOR_CURRENCY_ITEMS[work->tutorIndex], work->heapId), 3,
                      NUMBER_PAD_SPACE, 1);
    } else if (work->currency == SHOP_CURRENCY_BP) {
        format = GFL_MessageDataLoadStringBufferNew(work->messageData, ScrcmdShop_Text_Bp_2);
        stringBuffer = GFL_StringBufCreate(10, work->heapId);
        WordSetNumber(work->wordSet, 0, BSubwayScoreData_GetBattlePoints(work->battleSubwayScore), 4, NUMBER_PAD_SPACE,
                      1);
    } else {
        format = GFL_MessageDataLoadStringBufferNew(work->messageData, ScrcmdShop_Text_Empty_9);
        stringBuffer = GFL_StringBufCreate(10, work->heapId);
        WordSetNumber(work->wordSet, 0, getCash(work->trainerCard), 7, NUMBER_PAD_SPACE, 1);
    }
    GFL_WordSetFormatStringBuffer(work->wordSet, stringBuffer, format);
    bitmap = BmpWindow_GetBitmap(work->windows[1]);
    GFL_BitmapFill(bitmap, 0);
    GFL_TextRendererDrawToBitmapEx(bitmap, 0, 0, stringBuffer, work->font, PRINT_COLOR(15, 2, 15));
    BmpWindow_TransferNow(work->windows[1]);
    GFL_StringBufFree(stringBuffer);
    GFL_StringBufFree(format);
}

// How many of the item the bag holds
static void ShopUI_PrintBagCount(ShopUIWork *work, u16 item) {
    StringBuf *format = GFL_MessageDataLoadStringBufferNew(work->messageData, ScrcmdShop_Text_Bag);
    StringBuf *stringBuffer = GFL_StringBufCreate(20, work->heapId);
    GFLBitmap *bitmap;

    BmpWindow_DrawFrame(work->windows[3], WINDOW_FRAME_TRANSFER_NONE, 228, 9);
    WordSetNumber(work->wordSet, 0, BagSave_GetItemCountByID(work->bag, item, work->heapId), 3, NUMBER_PAD_NONE, 1);
    GFL_WordSetFormatStringBuffer(work->wordSet, stringBuffer, format);
    bitmap = BmpWindow_GetBitmap(work->windows[3]);
    GFL_BitmapFill(bitmap, 15);
    GFL_TextRendererDrawToBitmapEx(bitmap, 0, 0, stringBuffer, work->font, PRINT_COLOR(1, 2, 15));
    BmpWindow_TransferNow(work->windows[3]);
    GFL_StringBufFree(stringBuffer);
    GFL_StringBufFree(format);
}

// The description of the item or move at the cursor
static void ShopUI_PrintDescription(ShopUIWork *work, u16 item) {
    GFLBitmap *bitmap = BmpWindow_GetBitmap(work->windows[5]);

    GFL_BitmapFill(bitmap, 0);
    if (item <= ITEM_LAST) {
        StringBuf *stringBuffer;

        if (work->listMode == SHOP_LIST_MOVES) {
            stringBuffer = GFL_MessageDataLoadStringBufferNew(work->moveInfoMessageData, item);
        } else {
            stringBuffer = GFL_MessageDataLoadStringBufferNew(work->itemInfoMessageData, item);
        }
        GFL_TextRendererDrawToBitmapEx(bitmap, 0, 0, stringBuffer, work->font, PRINT_COLOR(15, 2, 0));
        GFL_StringBufFree(stringBuffer);
    }
    BmpWindow_TransferNow(work->windows[5]);
}

static void ShopUI_UpdateItemAmountDisplay(ShopUIWork *work, u16 amount, u32 price) {
    StringBuf *amountFormat = GFL_MessageDataLoadStringBufferNew(work->messageData, ScrcmdShop_Text_X);
    StringBuf *priceFormat =
        GFL_MessageDataLoadStringBufferNew(work->messageData, SHOP_UI_CURRENCY_MSGIDS[work->currency]);
    StringBuf *stringBuffer = GFL_StringBufCreate(20, work->heapId);
    GFLBitmap *bitmap = BmpWindow_GetBitmap(work->windows[4]);

    GFL_BitmapFill(bitmap, 15);
    BmpWindow_DrawFrame(work->windows[4], WINDOW_FRAME_TRANSFER_NONE, 228, 9);
    WordSetNumber(work->wordSet, 0, amount, 2, NUMBER_PAD_NONE, 1);
    GFL_WordSetFormatStringBuffer(work->wordSet, stringBuffer, amountFormat);
    GFL_TextRendererDrawToBitmapEx(bitmap, 0, 0, stringBuffer, work->font, PRINT_COLOR(1, 2, 15));
    WordSetNumber(work->wordSet, 0, amount * price, 7, NUMBER_PAD_SPACE, 1);
    GFL_WordSetFormatStringBuffer(work->wordSet, stringBuffer, priceFormat);
    if (work->currency == SHOP_CURRENCY_MONEY) {
        GFL_TextRendererDrawToBitmapEx(bitmap, 35, 0, stringBuffer, work->font, PRINT_COLOR(1, 2, 15));
    } else {
        GFL_TextRendererDrawToBitmapEx(bitmap, 29, 0, stringBuffer, work->font, PRINT_COLOR(1, 2, 15));
    }
    BmpWindow_TransferNow(work->windows[4]);
    GFL_StringBufFree(stringBuffer);
    GFL_StringBufFree(priceFormat);
    GFL_StringBufFree(amountFormat);
}

static void ShopUI_SetupMenuList(ShopUIWork *work) {
    BmpMenuListHeader header;

    header.options = work->options;
    header.cursorCallback = ShopUI_CursorCallback;
    if (work->listMode == SHOP_LIST_ITEMS || work->listMode == SHOP_LIST_MOVES) {
        header.printCallback = ShopUI_PrintPrice;
    } else {
        header.printCallback = ShopUI_PrintTMPrice;
    }
    header.count = ListMenuCore_GetFirstFreeIndex(work->options);
    header.maxShown = 7;
    header.labelX = 0;
    header.itemX = 0;
    header.cursorX = 0;
    header.y = 8;
    header.fgColor = 12;
    header.bgColor = 0;
    header.shadowColor = 13;
    header.letterSpacing = 0;
    header.lineSpacing = 0;
    header.pageSkip = BMP_MENU_LIST_SKIP_LR_KEY;
    header.fontId = 0;
    header.cursorDisplay = BMP_MENU_LIST_CURSOR_HIDE;
    header.work = work;
    header.fontSizeX = 12;
    header.fontSizeY = 16;
    header.messageData = NULL;
    header.printWindow = &work->printWindow;
    header.queue = work->printQueue;
    header.font = work->font;
    header.wait = 0;
    work->list = BmpMenuList_Create(&header, 0, 0, work->heapId);
}

// Prints straight to the bitmap in the first row, and through the print queue below it
static void ShopUI_PrintToRow(PrintQueue *queue, GFLBitmap *bitmap, int x, int y, const StringBuf *stringBuffer,
                              Font *font, u16 color) {
    if (y <= 8) {
        GFL_TextRendererDrawToBitmapEx(bitmap, x, y, stringBuffer, font, color);
    } else {
        PrintQueue_PrintColor(queue, bitmap, x, y, stringBuffer, font, color);
    }
}

// Prints an item's price at the right of its row
static void ShopUI_PrintPrice(BmpMenuList *list, s32 value, u8 y) {
    ShopUIWork *work = BmpMenuList_GetWork(list);
    s32 width;
    u32 windowWidth;

    if (value == BMP_MENU_LIST_CANCEL) {
        return;
    }
    WordSetNumber(work->wordSet, 1, work->entries[value].price, 5, NUMBER_PAD_NONE, 1);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->message, work->priceFormat);
    width = GFL_FontGetBlockWidth(work->message, work->font, 0);
    windowWidth = GFL_BitmapGetWidth(BmpWindow_GetBitmap(work->windows[2]));
    ShopUI_PrintToRow(work->printQueue, BmpWindow_GetBitmap(work->windows[2]), windowWidth - width, y, work->message,
                      work->font, PRINT_COLOR(12, 13, 0));
}

// The same for a TM, or that the bag holds it
static void ShopUI_PrintTMPrice(BmpMenuList *list, s32 value, u8 y) {
    ShopUIWork *work = BmpMenuList_GetWork(list);
    s32 width;
    u32 windowWidth;

    if (value == BMP_MENU_LIST_CANCEL) {
        return;
    }
    if (BagSave_CheckAmount(work->bag, work->entries[value].item, 1, work->heapId)) {
        width = GFL_FontGetBlockWidth(work->ownedLabel, work->font, 0);
        windowWidth = GFL_BitmapGetWidth(BmpWindow_GetBitmap(work->windows[2]));
        ShopUI_PrintToRow(work->printQueue, BmpWindow_GetBitmap(work->windows[2]), windowWidth - width, y,
                          work->ownedLabel, work->font, PRINT_COLOR(12, 13, 0));
        return;
    }
    WordSetNumber(work->wordSet, 1, work->entries[value].price, 5, NUMBER_PAD_SPACE, 1);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->message, work->priceFormat);
    width = GFL_FontGetBlockWidth(work->message, work->font, 0);
    windowWidth = GFL_BitmapGetWidth(BmpWindow_GetBitmap(work->windows[2]));
    ShopUI_PrintToRow(work->printQueue, BmpWindow_GetBitmap(work->windows[2]), windowWidth - width, y, work->message,
                      work->font, PRINT_COLOR(12, 13, 0));
}

// Moves the cursor's arrow, and shows the description and icon of the entry at the cursor
static void ShopUI_CursorCallback(BmpMenuList *list, s32 value, u8 init) {
    ShopUIWork *work = BmpMenuList_GetWork(list);
    CellActorPosition pos;
    u16 listTop;
    u16 cursorRow;

    BmpMenuList_GetPosition(list, &listTop, &cursorRow);
    pos.x = 172;
    pos.y = cursorRow * 16 + 22;
    CellActor_SetSurfacePosition(work->actors[0], &pos, 0);
    if (value < NELEMS(work->entries)) {
        ShopUI_PrintDescription(work, work->entries[value].item);
        if (work->listMode != SHOP_LIST_MOVES) {
            ShopUI_LoadItemSprite(work, work->entries[value].item);
        }
    } else {
        ShopUI_PrintDescription(work, 0xffff);
        if (work->listMode != SHOP_LIST_MOVES) {
            ShopUI_LoadItemSprite(work, 0xffff);
        }
    }
}

static void ShopUI_FreeMenuList(ShopUIWork *work) {
    u16 listTop;
    u16 cursorRow;

    BmpMenuList_Free(work->list, &listTop, &cursorRow);
}

static BOOL ShopUI_PrintStreamCallback(u32 event) {
    return FALSE;
}

// Puts an item's name and pocket in the word set, and prints a message in a new frame
static void ShopUI_SetStatusDialogue(ShopUIWork *work, u32 messageId, u16 item, BOOL plural) {
    u32 pocket = BagSave_GetActualItemPocket(work->bag, item);
    StringBuf *stringBuffer;

    GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[6]), 15);
    BmpWindow_DrawFrame(work->windows[6], WINDOW_FRAME_TRANSFER_NOW, 228, 9);
    loadItemText(work->wordSet, 0, item, plural, FALSE);
    loadBagPocketNameToStringBuffer(work->wordSet, 1, pocket);
    stringBuffer = GFL_MessageDataLoadStringBufferNew(work->messageData, messageId);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->message, stringBuffer);
    GFL_StringBufFree(stringBuffer);
    work->printStream =
        PrintStream_CreateWithCallback(work->windows[6], 0, 0, work->message, work->font, TextSpeed_GetCurrentWait(),
                                       work->tcbManager, 0, work->heapId, 0xffff, ShopUI_PrintStreamCallback);
    BmpWindow_TransferNow(work->windows[6]);
}

// Asks whether to buy the item, the TM or the move. The callers pass the list mode, which the menu's own replaces
static void ShopUI_SetBuyConfirmMessage(ShopUIWork *work, u8 listMode) {
    if (work->listMode == SHOP_LIST_MOVES) {
        ShopUI_SetupMoveBuyMessage(work, ScrcmdShop_Text_GotWillOk, work->item, work->price);
    } else if (work->listMode == SHOP_LIST_TMS) {
        if (work->currency == SHOP_CURRENCY_BP) {
            ShopUI_PrintTMBuyMessage(work, ScrcmdShop_Text_NoWillBpOk, work->item, work->price);
        } else {
            ShopUI_PrintTMBuyMessage(work, ScrcmdShop_Text_NoWillOk, work->item, work->price);
        }
    } else {
        if (work->currency == SHOP_CURRENCY_BP) {
            ShopUI_PrintItemBuyMessage(work, ScrcmdShop_Text_WillCostBpOk, work->item, work->price, work->amount);
        } else {
            ShopUI_PrintItemBuyMessage(work, ScrcmdShop_Text_WantWillOk, work->item, work->price, work->amount);
        }
    }
}

static void ShopUI_DrawMessageFrame(BmpWindow *window) {
    GFL_BitmapFill(BmpWindow_GetBitmap(window), 15);
    BmpWindow_DrawFrame(window, WINDOW_FRAME_TRANSFER_NOW, 228, 9);
}

// Prints a message in the frame that is there already
static void ShopUI_PrintMessageInFrame(ShopUIWork *work, u32 messageId) {
    StringBuf *stringBuffer = GFL_MessageDataLoadStringBufferNew(work->messageData, messageId);

    GFL_WordSetFormatStringBuffer(work->wordSet, work->message, stringBuffer);
    GFL_StringBufFree(stringBuffer);
    work->printStream =
        PrintStream_CreateWithCallback(work->windows[6], 0, 0, work->message, work->font, TextSpeed_GetCurrentWait(),
                                       work->tcbManager, 0, work->heapId, 0xffff, NULL);
    BmpWindow_TransferNow(work->windows[6]);
}

// Asks whether to buy an amount of an item
static void ShopUI_PrintItemBuyMessage(ShopUIWork *work, u32 messageId, u16 item, u32 price, u16 amount) {
    ShopUI_DrawMessageFrame(work->windows[6]);
    loadItemText(work->wordSet, 0, item, FALSE, FALSE);
    WordSetNumber(work->wordSet, 1, amount, 2, NUMBER_PAD_NONE, 1);
    WordSetNumber(work->wordSet, 2, (u32)amount * price, 7, NUMBER_PAD_NONE, 1);
    ShopUI_PrintMessageInFrame(work, messageId);
}

// Asks whether to buy a TM
static void ShopUI_PrintTMBuyMessage(ShopUIWork *work, u32 messageId, u16 item, u32 price) {
    ShopUI_DrawMessageFrame(work->windows[6]);
    WordSetNumber(work->wordSet, 0, item - ITEM_TM01 + 1, 2, NUMBER_PAD_ZERO, 1);
    loadMoveNameToStringBuffer(work->wordSet, 1, PML_ItemGetTMMoveID(item));
    WordSetNumber(work->wordSet, 2, price, 5, NUMBER_PAD_NONE, 1);
    ShopUI_PrintMessageInFrame(work, messageId);
}

static void ShopUI_SetupMoveBuyMessage(ShopUIWork *work, u32 messageId, u16 move, u32 price) {
    ShopUI_DrawMessageFrame(work->windows[6]);
    loadMoveNameToStringBuffer(work->wordSet, 0, move);
    loadItemText(work->wordSet, 1, MOVE_TUTOR_CURRENCY_ITEMS[work->tutorIndex], price != 1, FALSE);
    WordSetNumber(work->wordSet, 2, price, 2, NUMBER_PAD_NONE, 1);
    ShopUI_PrintMessageInFrame(work, messageId);
}

// Changes the amount by delta, wrapping around by one and stopping at the ends by ten. Returns a SHOP_AMOUNT_*
static u32 ShopUI_ChangeItemAmount(s16 *amount, u16 max, s32 delta) {
    s16 old = *amount;

    switch (delta) {
    case -1:
        *amount = old - 1;
        if (*amount <= 0) {
            *amount = max;
        }
        if (*amount == old) {
            return SHOP_AMOUNT_UNCHANGED;
        }
        return SHOP_AMOUNT_LESS;
    case -10:
        *amount = old - 10;
        if (*amount <= 0) {
            *amount = 1;
        }
        if (*amount == old) {
            return SHOP_AMOUNT_UNCHANGED;
        }
        return SHOP_AMOUNT_LESS;
    case 1:
        *amount = old + 1;
        if (*amount > max) {
            *amount = 1;
        }
        if (*amount == old) {
            return SHOP_AMOUNT_UNCHANGED;
        }
        return SHOP_AMOUNT_MORE;
    case 10:
        *amount = old + 10;
        if (*amount > max) {
            *amount = max;
        }
        if (*amount == old) {
            return SHOP_AMOUNT_UNCHANGED;
        }
        return SHOP_AMOUNT_MORE;
    }
    return SHOP_AMOUNT_UNCHANGED;
}

static u8 ShopUI_UpdateInput(ShopUIWork *work) {
    if (GCTX_HIDGetTypedKeys() & PAD_KEY_UP) {
        if (ShopUI_ChangeItemAmount(&work->amount, work->maxAmount, 1)) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            ShopUI_UpdateItemAmountDisplay(work, work->amount, work->price);
        }
    } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_DOWN) {
        if (ShopUI_ChangeItemAmount(&work->amount, work->maxAmount, -1)) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            ShopUI_UpdateItemAmountDisplay(work, work->amount, work->price);
        }
    } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_LEFT) {
        if (ShopUI_ChangeItemAmount(&work->amount, work->maxAmount, -10)) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            ShopUI_UpdateItemAmountDisplay(work, work->amount, work->price);
        }
    } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_RIGHT) {
        if (ShopUI_ChangeItemAmount(&work->amount, work->maxAmount, 10)) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            ShopUI_UpdateItemAmountDisplay(work, work->amount, work->price);
        }
    }
    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        ShopUI_SetBuyConfirmMessage(work, work->listMode);
        work->nextState = SHOP_UI_SEQUENCE_CONFIRM;
        return SHOP_UI_SEQUENCE_WAIT_MESSAGE;
    }
    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        return SHOP_UI_SEQUENCE_RETURN_TO_LIST;
    }
    return SHOP_UI_SEQUENCE_CHOOSE_AMOUNT;
}

static void ShopUI_ClearListScreen(u32 index) {
    GFL_BGSystemFillScriptArea(1, 0, sListRects[index].x, sListRects[index].y, sListRects[index].width,
                               sListRects[index].height, 0);
}

static void GetMoveTutorShopSortimentBits(GameSystem *gsys, u32 moveIndex, u32 tutor, u8 *learnable) {
    PokemonParty *party = GameData_GetParty(GSYS_GetGameData(gsys));
    int count = PokemonParty_GetPkmCount(party);
    int i;

    *learnable = 0;
    for (i = 0; i < count; i++) {
        if (PokemonParty_CheckMoveTutorPaid(PokemonParty_GetPkm(party, i), moveIndex, tutor) == TRUE) {
            *learnable |= 1 << i;
        }
    }
}
