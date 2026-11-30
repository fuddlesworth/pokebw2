// The ROM names this file scrcmd_resort_shop.c.
#include "types.h"
#include "constants/arc.h"
#include "constants/items.h"
#include "constants/script_text_banks.h"
#include "constants/text_banks.h"
#include "field/actor/actor.h"
#include "field/actor/actor_draw_data.h"
#include "field/beacon/beacon_game_beacon_set.h"
#include "field/camera/camera.h"
#include "field/join_avenue/join_avenue.h"
#include "field/map/map.h"
#include "field/menu/menu_message_bg.h"
#include "field/script/script.h"
#include "field/script_facility/script_facility_script_command_join_avenue_shop.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_fade.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "pml/pml_item.h"
#include "system/game/game_data.h"
#include "system/game/game_record.h"
#include "system/game/game_system.h"
#include "system/game/game_vm.h"
#include "system/join_avenue/join_avenue_binary.h"
#include "system/join_avenue/join_avenue_data.h"
#include "system/save_data/save_data_bag.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_key_cursor.h"
#include "system/ui/ui_bmp_menu.h"
#include "system/ui/ui_bmp_menu_list.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_nsbtx_to_cell_actor.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_word_set.h"
#include "text/script/scrcmd_resort_shop.h"

// The Join Avenue's shops (plugin 8's command 1000 while this overlay takes overlay 59's place). The command opens a
// menu over the field: mode 0 is a shop's items, mode 1 the four records, and mode 2 the order of the records (sub
// mode 0) or of the avenue's people (sub mode 1)

// The outer callback lifecycle.
enum {
    JOIN_AVENUE_SHOP_STATE_FADE_IN = 0,
    JOIN_AVENUE_SHOP_STATE_UPDATE = 1,
    JOIN_AVENUE_SHOP_STATE_FADE_OUT = 2,
    JOIN_AVENUE_SHOP_STATE_FREE = 3,
};

// The initial work state is shared by the three mode-specific state machines.
enum {
    JOIN_AVENUE_SHOP_WORK_INITIAL = 0,
};

// The buying state machine.
enum {
    JOIN_AVENUE_BUY_STATE_LIST = 0,
    JOIN_AVENUE_BUY_STATE_UNUSED = 1,
    JOIN_AVENUE_BUY_STATE_RESTORE_LIST = 2,
    JOIN_AVENUE_BUY_STATE_CONFIRM = 3,
    JOIN_AVENUE_BUY_STATE_CONFIRM_WITHOUT_COUNT = 4,
    JOIN_AVENUE_BUY_STATE_WAIT_CONFIRM = 5,
    JOIN_AVENUE_BUY_STATE_BUY = 6,
    JOIN_AVENUE_BUY_STATE_GIVE_RANDOM_ITEM = 7,
    JOIN_AVENUE_BUY_STATE_MESSAGE = 8,
    JOIN_AVENUE_BUY_STATE_FINISH = 9,
};

// The record/person selection state machine.
enum {
    JOIN_AVENUE_SELECT_STATE_LIST = 0,
    JOIN_AVENUE_SELECT_STATE_UNUSED = 1,
    JOIN_AVENUE_SELECT_STATE_RESTORE_LIST = 2,
    JOIN_AVENUE_SELECT_STATE_CONFIRM = 3,
    JOIN_AVENUE_SELECT_STATE_CONFIRM_DUPLICATE = 4,
    JOIN_AVENUE_SELECT_STATE_WAIT_CONFIRM = 5,
    JOIN_AVENUE_SELECT_STATE_ACCEPT = 6,
    JOIN_AVENUE_SELECT_STATE_MESSAGE = 7,
    JOIN_AVENUE_SELECT_STATE_FINISH = 8,
};

// The reordering state machine.
enum {
    JOIN_AVENUE_REORDER_STATE_PROMPT = 0,
    JOIN_AVENUE_REORDER_STATE_LIST = 1,
    JOIN_AVENUE_REORDER_STATE_UNUSED = 2,
    JOIN_AVENUE_REORDER_STATE_RESTORE_LIST = 3,
    JOIN_AVENUE_REORDER_STATE_SWAP = 4,
    JOIN_AVENUE_REORDER_STATE_CONFIRM = 5,
    JOIN_AVENUE_REORDER_STATE_CONFIRM_DUPLICATE = 6,
    JOIN_AVENUE_REORDER_STATE_WAIT_CONFIRM = 7,
    JOIN_AVENUE_REORDER_STATE_MESSAGE = 8,
    JOIN_AVENUE_REORDER_STATE_FINISH = 9,
};

// The fade-in sequence.
enum {
    JOIN_AVENUE_SHOP_FADE_IN_BLACKEN = 0,
    JOIN_AVENUE_SHOP_FADE_IN_WAIT_BLACK = 1,
    JOIN_AVENUE_SHOP_FADE_IN_POSITION = 2,
    JOIN_AVENUE_SHOP_FADE_IN_CREATE = 3,
    JOIN_AVENUE_SHOP_FADE_IN_WAIT_LIST = 4,
    JOIN_AVENUE_SHOP_FADE_IN_REVEAL = 5,
    JOIN_AVENUE_SHOP_FADE_IN_WAIT_REVEAL = 6,
};

// The fade-out sequence.
enum {
    JOIN_AVENUE_SHOP_FADE_OUT_BLACKEN = 0,
    JOIN_AVENUE_SHOP_FADE_OUT_WAIT_BLACK = 1,
    JOIN_AVENUE_SHOP_FADE_OUT_RESTORE = 2,
    JOIN_AVENUE_SHOP_FADE_OUT_WAIT_REVEAL = 3,
};

// The windows with a known role; slot 4 is created but unused.
// Window 4 is made and freed but nothing is drawn in it
enum {
    JOIN_AVENUE_SHOP_WINDOW_MONEY_LABEL = 0,
    JOIN_AVENUE_SHOP_WINDOW_MONEY = 1,
    JOIN_AVENUE_SHOP_WINDOW_LIST = 2,
    JOIN_AVENUE_SHOP_WINDOW_BAG_COUNT = 3,
    JOIN_AVENUE_SHOP_WINDOW_DESCRIPTION = 5,
    JOIN_AVENUE_SHOP_WINDOW_MESSAGE = 6,
};

// A row of the menu. For the people, item is the object code
typedef struct {
    u16 id;
    u16 kind;
    u16 item;
    u16 count;
    u32 price;
    StringBuf *label;
    StringBuf *name;
    StringBuf *description;
    void *person;
} JoinAvenueShopEntry;

// Cell actor resources, as the CellActorSystem_LoadChars family returns them
typedef struct {
    u32 palette;
    u32 chars;
    u32 cellAnims;
} JoinAvenueShopCellActorResource;

typedef BOOL (*JoinAvenueShopUpdateFunction)(GameSystem *gsys, JoinAvenueShopWork *work, u8 mode, u8 subMode);
typedef void (*JoinAvenueShopFunction)(GameSystem *gsys, JoinAvenueShopWork *work, u8 mode, u8 subMode);
typedef void (*JoinAvenueShopListFunction)(JoinAvenueShopWork *work, u8 mode, u8 subMode);
typedef BOOL (*JoinAvenueShopFadeFunction)(JoinAvenueShopCommand *shop, Field *field, int *seq);

struct JoinAvenueShopWork {
    u8 state;
    u8 nextState;
    u16 padding2;
    HeapID heapId;
    Font *font;
    TrainerCardSave *trainerCard;
    BagSave *bag;
    GameRecords *records;
    JoinAvenueShopEntry entries[17];
    u16 entryCount;
    BmpWindow *windows[7];
    ListMenuOption *options;
    BmpMenu *confirmDialog;
    MessageData *messageData;
    WordSet *wordSet;
    StringBuf *priceFormat;
    StringBuf *message;
    StringBuf *boughtLabel;
    BmpMenuList *list;
    PrintWindow printWindow;
    PrintQueue *printQueue;
    TCBExManager *tcbManager;
    PrintStream *printStream;
    KeyCursor *keyCursor;
    CellActorUnit *cellActorUnit;
    CellActor *actors[6];
    JoinAvenueShopCellActorResource res[3];
    ArcTool *iconArc;
    JoinAvenueShopEntry *selected;
    u16 listShown;
    JoinAvenueShopUpdateFunction update;
    JoinAvenuePeople *people;
    JoinAvenueNPC *npc;
    JoinAvenueSystem *sys;
    JoinAvenueShopData *shops;
    const u16 *row;
    JoinAvenueBinary *table;
    JoinAvenueShop *flags;
    JoinAvenueOccupants *occupants;
    JoinAvenuePersonData **datas;
    JoinAvenueFieldPerson *person;
    JoinAvenueInfo *info;
    u16 *vars[5];
    u16 cameraMode;
    // Added to the messages' IDs
    u16 messageBase;
    JoinAvenueShopFunction create;
    JoinAvenueShopFunction destroy;
    JoinAvenueShopListFunction swapEntries;
    JoinAvenueShopListFunction applyOrder;
    BmpMenuListCursorCallback cursorCallback;
    BmpMenuListPrintCallback printCallback;
    u16 mode;
    u16 msgs[3];
    BOOL restrictedGoodsUnlocked;
    u8 moveFrom;
    u8 moveTo;
    BOOL moving;
    u16 moveTop;
    u16 moveCursor;
    BOOL moved;
    u16 initialOrder[8];
    u16 order[8];
};

struct JoinAvenueShopCommand {
    u8 state;
    u8 unk1;
    u8 mode;
    u8 subMode;
    BOOL useBoundary;
    JoinAvenueShopWork work;
    int seq;
    JoinAvenueShopFadeFunction fadeIn;
    JoinAvenueShopFadeFunction fadeOut;
    GameSystem *gsys;
};

static inline JoinAvenueShopEntry *JoinAvenueShop_GetEntry(JoinAvenueShopWork *work, u32 index) {
    return &work->entries[index];
}

typedef struct {
    u32 bg;
    u8 x;
    u8 y;
    u8 width;
    u8 height;
    u16 palette;
    u16 baseTile;
} JoinAvenueShopWindowSetup;

// An area of the avenue in grid coordinates, and the camera setup for it
typedef struct {
    s16 xMin;
    s16 xMax;
    s16 zMin;
    s16 zMax;
    u32 camera;
} JoinAvenueShopArea;

typedef struct {
    u16 yaw;
    fx32 dx;
    fx32 dz;
} JoinAvenueShopCamera;

typedef struct {
    u32 x;
    u32 y;
    u32 width;
    u32 height;
} JoinAvenueShopRect;

// Reading the layouts before their definitions keeps the unused entries in MWCC's
// shared constant pool, as in the original. This inline accessor emits no code.
const JoinAvenueShopWindowSetup sUnk021e8a6c;
const JoinAvenueShopWindowSetup sMoneyLabelWindowSetup;
const JoinAvenueShopWindowSetup sListWindowSetup;
const JoinAvenueShopWindowSetup sBagCountWindowSetup;
const JoinAvenueShopWindowSetup sUnk021e8a60;
const JoinAvenueShopWindowSetup sMessageWindowSetup;
const JoinAvenueShopWindowSetup sDescriptionWindowSetup;
const JoinAvenueShopWindowSetup sUnk021e8ab4;
const JoinAvenueShopWindowSetup sMoneyWindowSetup;
const JoinAvenueShopWindowSetup sWindow4;
const u8 sUnk021e8acc[16];

static inline u32 JoinAvenueShop_GetLayoutBG(u32 index) {
    switch (index) {
    case 0:
        return sUnk021e8a6c.bg;
    case 1:
        return sMoneyLabelWindowSetup.bg;
    case 2:
        return sListWindowSetup.bg;
    case 3:
        return sBagCountWindowSetup.bg;
    case 4:
        return sUnk021e8a60.bg;
    case 5:
        return sMessageWindowSetup.bg;
    case 6:
        return sDescriptionWindowSetup.bg;
    case 7:
        return sUnk021e8ab4.bg;
    case 8:
        return sMoneyWindowSetup.bg;
    case 9:
        return sWindow4.bg;
    default:
        return sUnk021e8acc[0];
    }
}

static const ConfirmDialogSetup sConfirmDialogSetup = { 1, 24, 13, 11, 25 };

const JoinAvenueShopWindowSetup sUnk021e8a6c = { 1, 1, 18, 30, 6, 11, 469 };

const JoinAvenueShopWindowSetup sListWindowSetup = { 1, 12, 1, 19, 16, 2, 54 };

const JoinAvenueShopWindowSetup sMessageWindowSetup = { 1, 1, 19, 30, 4, 11, 631 };

const JoinAvenueShopWindowSetup sWindow4 = { 1, 18, 15, 13, 2, 11, 447 };

const JoinAvenueShopWindowSetup sMoneyWindowSetup = { 1, 1, 3, 9, 2, 11, 38 };

const JoinAvenueShopWindowSetup sUnk021e8ab4 = { 1, 2, 2, 8, 2, 11, 38 };

const JoinAvenueShopWindowSetup sDescriptionWindowSetup = { 1, 5, 18, 27, 6, 11, 469 };

const JoinAvenueShopWindowSetup sMoneyLabelWindowSetup = { 1, 1, 1, 9, 2, 11, 20 };

const JoinAvenueShopWindowSetup sUnk021e8a60 = { 1, 5, 2, 5, 2, 11, 38 };

const JoinAvenueShopWindowSetup sBagCountWindowSetup = { 1, 1, 15, 15, 2, 11, 415 };

const u8 sUnk021e8acc[] = { 2, 3, 6, 5, 4, 5, 2, 0, 1, 3, 6, 5, 4, 7, 7, 0 };

static const JoinAvenueShopRect sListRects[] = {
    { 0, 12, 32, 12 },
    { 0, 12, 32, 6 },
};

static const JoinAvenueShopArea sAreas[] = {
    { 17, 32, 0, 65, 3 },
    { 0, 17, 0, 80, 1 },
    { 17, 32, 65, 80, 1 },
};

static const JoinAvenueShopCamera sCameras[] = {
    { 0x8000, FX32_CONST(-70), 0 },
    { 0, FX32_CONST(70), 0 },
    { 0x3fff, 0, FX32_CONST(-70) },
    { 0xc000, 0, FX32_CONST(70) },
};

// clang-format off
static const CellActorSetup sActorSetups[] = {
    { 172, 22, 0, 0, 1 },
    { 172, 92, 0, 0, 0 },
    { 172, 132, 1, 0, 0 },
    { 224, 128, 2, 0, 0 },
    { 21, 172, 0, 0, 1 },
    { 18, 168, 0, 0, 1 },
    { 18, 168, 1, 0, 1 },
};

// clang-format on

static const JoinAvenueShopWindowSetup *sWindowSetups[] = {
    &sMoneyLabelWindowSetup,  &sMoneyWindowSetup,   &sListWindowSetup, &sBagCountWindowSetup, &sWindow4,
    &sDescriptionWindowSetup, &sMessageWindowSetup,
};

static BOOL JoinAvenueShop_Run(VM *vm, void *env);
static void JoinAvenueShop_LoadPriceStrings(JoinAvenueShopWork *work);
static void JoinAvenueShop_Create(JoinAvenueShopCommand *shop);
static BOOL JoinAvenueShop_ShowList(JoinAvenueShopCommand *shop);
static void JoinAvenueShop_Destroy(JoinAvenueShopCommand *shop);
static BOOL JoinAvenueShop_UpdateShop(GameSystem *gsys, JoinAvenueShopWork *work, u8 mode, u8 subMode);
static BOOL JoinAvenueShop_UpdateRecords(GameSystem *gsys, JoinAvenueShopWork *work, u8 mode, u8 subMode);
static BOOL JoinAvenueShop_UpdateOrder(GameSystem *gsys, JoinAvenueShopWork *work, u8 mode, u8 subMode);
static void JoinAvenueShop_MakeItemEntries(JoinAvenueShopWork *work, u8 mode, u8 subMode);
static void JoinAvenueShop_MakeRecordEntries(JoinAvenueShopWork *work, u8 mode, u8 subMode);
static void JoinAvenueShop_MakePersonEntries(JoinAvenueShopWork *work, u8 mode, u8 subMode);
static void JoinAvenueShop_SwapRecordEntries(JoinAvenueShopWork *work, u8 mode, u8 subMode);
static void JoinAvenueShop_SwapPersonEntries(JoinAvenueShopWork *work, u8 mode, u8 subMode);
static void JoinAvenueShop_FreeEntries(JoinAvenueShopWork *work);
static u8 JoinAvenueShop_InitMessages(JoinAvenueShopWork *work, u8 mode);
static void JoinAvenueShop_FreeMessages(JoinAvenueShopWork *work);
static void JoinAvenueShop_LoadBG(JoinAvenueShopWork *work, u32 mode);
static void JoinAvenueShop_ClearBG(JoinAvenueShopWork *work);
static void JoinAvenueShop_LoadCursorResources(JoinAvenueShopWork *work);
static void JoinAvenueShop_LoadItemIconResources(JoinAvenueShopWork *work);
static void JoinAvenueShop_ShowItemIcon(JoinAvenueShopWork *work, u16 item);
static void JoinAvenueShop_ShowPersonModel(JoinAvenueShopWork *work, u16 objCode);
static void JoinAvenueShop_CreateActors(JoinAvenueShopWork *work, const CellActorSetup *iconSetup);
static void JoinAvenueShop_CreateCellActorUnit(JoinAvenueShopWork *work);
static void JoinAvenueShop_CreateItemActors(JoinAvenueShopWork *work);
static void JoinAvenueShop_CreatePersonActors(JoinAvenueShopWork *work);
static void JoinAvenueShop_FreeActors(JoinAvenueShopWork *work);
static void JoinAvenueShop_CreateWindows(JoinAvenueShopWork *work);
static void JoinAvenueShop_PrintMoneyLabel(JoinAvenueShopWork *work);
static void JoinAvenueShop_FreeWindows(JoinAvenueShopWork *work);
static void JoinAvenueShop_PrintMoney(JoinAvenueShopWork *work);
static void JoinAvenueShop_PrintBagCount(JoinAvenueShopWork *work, u16 item);
static void JoinAvenueShop_PrintDescription(JoinAvenueShopWork *work, StringBuf *stringBuffer);
static void JoinAvenueShop_CreateList(JoinAvenueShopWork *work, BmpMenuListCursorCallback cursorCallback,
                                      BmpMenuListPrintCallback printCallback);
static void JoinAvenueShop_PrintPrice(BmpMenuList *list, s32 value, u8 y);
static void JoinAvenueShop_FreeList(JoinAvenueShopWork *work);
static BOOL JoinAvenueShop_PrintStreamCallback(u32 event);
static void JoinAvenueShop_PrintItemMessage(JoinAvenueShopWork *work, u32 messageId, u16 item, u16 count);
static void JoinAvenueShop_PrintMessage(JoinAvenueShopWork *work, u32 messageId);
static void JoinAvenueShop_PrintMessageNoWait(JoinAvenueShopWork *work, u32 messageId);
static void JoinAvenueShop_DrawMessageFrame(BmpWindow *window);
static void JoinAvenueShop_PrintMessageInFrame(JoinAvenueShopWork *work, u32 messageId);
static void JoinAvenueShop_PrintEntryMessage(JoinAvenueShopWork *work, u32 messageId, JoinAvenueShopEntry *entry);
static void JoinAvenueShop_ClearListScreen(u32 which);
static JoinAvenuePeople *JoinAvenueShop_GetPeople(Field *field);
static JoinAvenueNPC *JoinAvenueShop_GetNPC(Field *field);
static void JoinAvenueShop_CreateItemList(GameSystem *gsys, JoinAvenueShopWork *work, u8 mode, u8 subMode);
static void JoinAvenueShop_DestroyItemList(GameSystem *gsys, JoinAvenueShopWork *work, u8 mode, u8 subMode);
static void JoinAvenueShop_ItemCursorCallback(BmpMenuList *list, s32 value, u8 init);
static void JoinAvenueShop_CreateRecordList(GameSystem *gsys, JoinAvenueShopWork *work, u8 mode, u8 subMode);
static void JoinAvenueShop_DestroyRecordList(GameSystem *gsys, JoinAvenueShopWork *work, u8 mode, u8 subMode);
static void JoinAvenueShop_CreatePersonList(GameSystem *gsys, JoinAvenueShopWork *work, u8 mode, u8 subMode);
static void JoinAvenueShop_DestroyPersonList(GameSystem *gsys, JoinAvenueShopWork *work, u8 mode, u8 subMode);
static StringBuf *JoinAvenueShop_MakePersonDescription(JoinAvenueShopWork *work, JoinAvenuePerson *person);
static void JoinAvenueShop_MakePersonEntry(JoinAvenueShopWork *work, JoinAvenuePersonData *data, u32 index,
                                           JoinAvenueShopEntry *entry);
static void JoinAvenueShop_ModelCursorCallback(BmpMenuList *list, s32 value, u8 init);
static void JoinAvenueShop_OrderCursorCallback(BmpMenuList *list, s32 value, u8 init);
static void JoinAvenueShop_UpdateMoveArrow(JoinAvenueShopWork *work);
static void JoinAvenueShop_ApplyRecordOrder(JoinAvenueShopWork *work, u8 mode, u8 subMode);
static void JoinAvenueShop_ApplyPersonOrder(JoinAvenueShopWork *work, u8 mode, u8 subMode);
static u8 JoinAvenueShop_GetTextureIndex(u32 index);
static void JoinAvenueShop_GetModelTexture(ArcTool *handle, u16 objCode, u8 *texture, u16 *fileId);
static u32 JoinAvenueShop_GetDiscountedPrice(JoinAvenueShopWork *work, u32 price);
static void JoinAvenueShop_SetCamera(JoinAvenueShopCommand *shop, Field *field, u16 cameraMode);
static BOOL JoinAvenueShop_FadeIn(JoinAvenueShopCommand *shop, Field *field, int *seq);
static BOOL JoinAvenueShop_FadeOut(JoinAvenueShopCommand *shop, Field *field, int *seq);

BOOL ScriptCommand_JoinAvenueShop_Open(VM *vm, FieldScriptEnv *env) {
    u16 mode = ScriptReadAny(vm, env);
    u16 subMode = ScriptReadAny(vm, env);
    u16 cameraMode = ScriptReadAny(vm, env);
    u16 *resultOut = ScriptReadVar(vm, env);
    u16 *itemOut = ScriptReadVar(vm, env);
    u16 *countOut = ScriptReadVar(vm, env);
    u16 *entryIdOut = ScriptReadVar(vm, env);
    u16 *priceOut = ScriptReadVar(vm, env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    GameData *gameData = GSYS_GetGameData(gsys);
    Field *field = GSYS_GetField(gsys);
    void **ptr = ScriptWork_GetUserHeapPtr(FieldScriptEnv_GetScriptWork(env));
    FieldMessageBG *messageBGSystem = Field_GetMessageBGSystem(field);
    JoinAvenueSystem *sys = JoinAvenueSystem_Get(field);
    JoinAvenueShopCommand *shop =
        GFL_HeapAllocate(HEAPID_GAME_EVENT, sizeof(JoinAvenueShopCommand), TRUE, "scrcmd_resort_shop.c", 375);

    *ptr = shop;
    shop->work.font = MessageBGPrinter_GetFont(messageBGSystem);
    shop->work.trainerCard = getTrainerCardDataBlkAddress(gameData);
    shop->work.heapId = HEAPID_FIELD_MAP;
    shop->work.bag = GameData_GetBag(gameData);
    shop->work.records = GameData_GetRecords(gameData);
    shop->work.vars[JOIN_AVENUE_SHOP_OUT_RESULT] = resultOut;
    shop->work.vars[JOIN_AVENUE_SHOP_OUT_ITEM] = itemOut;
    shop->work.vars[JOIN_AVENUE_SHOP_OUT_COUNT] = countOut;
    shop->work.vars[JOIN_AVENUE_SHOP_OUT_ENTRY_ID] = entryIdOut;
    shop->work.vars[JOIN_AVENUE_SHOP_OUT_PRICE] = priceOut;
    shop->work.shops = JoinAvenueSystem_GetShopData(sys);
    shop->work.table = JoinAvenueSystem_GetRaffles(sys);
    shop->work.occupants = JoinAvenueSystem_GetOccupants(sys);
    shop->work.datas = JoinAvenueSystem_GetDatas(sys);
    shop->work.info = JoinAvenueSystem_GetInfo(sys);
    shop->work.sys = sys;
    shop->work.cameraMode = cameraMode;
    shop->work.people = JoinAvenueShop_GetPeople(field);
    shop->work.npc = JoinAvenueShop_GetNPC(field);
    shop->gsys = gsys;
    shop->work.person = JoinAvenueSystem_GetScriptPerson(env, shop->work.people);
    if (JoinAvenue_GetParam(shop->work.info, JOIN_AVENUE_INFO_UNLOCKED_6, 0) != 0) {
        shop->work.restrictedGoodsUnlocked = TRUE;
    } else {
        shop->work.restrictedGoodsUnlocked = FALSE;
    }
    shop->fadeIn = JoinAvenueShop_FadeIn;
    shop->fadeOut = JoinAvenueShop_FadeOut;
    shop->work.messageBase = JoinAvenuePerson_GetParam(shop->work.person, JOIN_AVENUE_PARAM_GENDER, NULL);
    *shop->work.vars[JOIN_AVENUE_SHOP_OUT_RESULT] = 0;
    shop->work.mode = mode;
    switch (mode) {
    case JOIN_AVENUE_SHOP_MODE_BUY:
    default:
        GameBeacon_BroadcastJoinAvenueShopping();
        shop->mode = mode;
        shop->subMode = 0;
        shop->work.update = JoinAvenueShop_UpdateShop;
        shop->work.create = JoinAvenueShop_CreateItemList;
        shop->work.destroy = JoinAvenueShop_DestroyItemList;
        shop->work.cursorCallback = JoinAvenueShop_ItemCursorCallback;
        shop->work.printCallback = JoinAvenueShop_PrintPrice;
        shop->work.flags = JoinAvenuePerson_GetShop(JoinAvenuePerson_GetJoinAvenuePerson(shop->work.person));
        shop->work.row =
            JoinAvenueShopData_GetPersonShop(shop->work.shops, JoinAvenuePerson_GetJoinAvenuePerson(shop->work.person));
        break;
    case JOIN_AVENUE_SHOP_MODE_SELECT:
        shop->mode = mode;
        shop->subMode = subMode;
        shop->work.update = JoinAvenueShop_UpdateRecords;
        switch (subMode) {
        case JOIN_AVENUE_SHOP_SELECT_RECORD:
        default:
            shop->work.create = JoinAvenueShop_CreateRecordList;
            shop->work.destroy = JoinAvenueShop_DestroyRecordList;
            shop->work.msgs[1] = 52;
            shop->work.msgs[2] = 53;
            shop->work.cursorCallback = JoinAvenueShop_ModelCursorCallback;
            shop->work.printCallback = NULL;
            break;
        case JOIN_AVENUE_SHOP_SELECT_RECORD_ALT:
            shop->work.create = JoinAvenueShop_CreateRecordList;
            shop->work.destroy = JoinAvenueShop_DestroyRecordList;
            shop->work.msgs[1] = 50;
            shop->work.msgs[2] = 51;
            shop->work.cursorCallback = JoinAvenueShop_ModelCursorCallback;
            shop->work.printCallback = NULL;
            break;
        case JOIN_AVENUE_SHOP_SELECT_PERSON:
            shop->work.create = JoinAvenueShop_CreatePersonList;
            shop->work.destroy = JoinAvenueShop_DestroyPersonList;
            shop->work.msgs[1] = 54;
            shop->work.msgs[2] = 55;
            shop->work.cursorCallback = JoinAvenueShop_ModelCursorCallback;
            shop->work.printCallback = NULL;
            break;
        case JOIN_AVENUE_SHOP_SELECT_PERSON_ALT:
            shop->work.create = JoinAvenueShop_CreatePersonList;
            shop->work.destroy = JoinAvenueShop_DestroyPersonList;
            shop->work.msgs[1] = 56;
            shop->work.msgs[2] = 57;
            shop->work.cursorCallback = JoinAvenueShop_ModelCursorCallback;
            shop->work.printCallback = NULL;
            break;
        }
        break;
    case JOIN_AVENUE_SHOP_MODE_REORDER:
        shop->mode = mode;
        shop->subMode = subMode;
        shop->work.update = JoinAvenueShop_UpdateOrder;
        switch (subMode) {
        case JOIN_AVENUE_SHOP_REORDER_RECORDS:
            shop->work.create = JoinAvenueShop_CreateRecordList;
            shop->work.destroy = JoinAvenueShop_DestroyRecordList;
            shop->work.swapEntries = JoinAvenueShop_SwapRecordEntries;
            shop->work.applyOrder = JoinAvenueShop_ApplyRecordOrder;
            shop->work.msgs[0] = 67;
            shop->work.msgs[1] = 59;
            shop->work.msgs[2] = 68;
            shop->work.cursorCallback = JoinAvenueShop_OrderCursorCallback;
            shop->work.printCallback = NULL;
            break;
        case JOIN_AVENUE_SHOP_REORDER_PEOPLE:
            shop->work.create = JoinAvenueShop_CreatePersonList;
            shop->work.destroy = JoinAvenueShop_DestroyPersonList;
            shop->work.swapEntries = JoinAvenueShop_SwapPersonEntries;
            shop->work.applyOrder = JoinAvenueShop_ApplyPersonOrder;
            shop->work.msgs[0] = 58;
            shop->work.msgs[1] = 59;
            shop->work.msgs[2] = 60;
            shop->work.cursorCallback = JoinAvenueShop_OrderCursorCallback;
            shop->work.printCallback = NULL;
            break;
        }
        break;
    }
    VM_SetNativeCallback(vm, JoinAvenueShop_Run);
    return TRUE;
}

static BOOL JoinAvenueShop_Run(VM *vm, void *env) {
    void **ptr = ScriptWork_GetUserHeapPtr(FieldScriptEnv_GetScriptWork(env));
    JoinAvenueShopCommand *shop = *ptr;
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    Field *field = GSYS_GetField(gsys);

    Field_GetCameraSystem(field);
    switch (shop->state) {
    case JOIN_AVENUE_SHOP_STATE_FADE_IN:
        if (shop->fadeIn(shop, field, &shop->seq)) {
            setAlphaBlend_wrapper(FALSE);
            shop->work.state = JOIN_AVENUE_SHOP_WORK_INITIAL;
            shop->state++;
        }
        break;
    case JOIN_AVENUE_SHOP_STATE_UPDATE:
        if (shop->work.update(gsys, &shop->work, shop->mode, shop->subMode)) {
            shop->state++;
        }
        break;
    case JOIN_AVENUE_SHOP_STATE_FADE_OUT:
        if (shop->fadeOut(shop, field, &shop->seq)) {
            setAlphaBlend_wrapper(TRUE);
            shop->state++;
        }
        break;
    case JOIN_AVENUE_SHOP_STATE_FREE:
        GFL_HeapFree(*ptr);
        return TRUE;
    }
    return FALSE;
}

static void JoinAvenueShopCommand_Init(GameSystem *gsys, JoinAvenueShopWork *work, u8 mode, u8 subMode) {
    GetGameDataPlayerInfo(GSYS_GetGameData(gsys));
    JoinAvenueShop_InitMessages(work, mode);
    JoinAvenueShop_LoadPriceStrings(work);
    JoinAvenueShop_CreateWindows(work);
    JoinAvenueShop_CreateCellActorUnit(work);
}

static void JoinAvenueShop_LoadPriceStrings(JoinAvenueShopWork *work) {
    work->priceFormat = GFL_MessageDataLoadStringBufferNew(work->messageData, ScrcmdResortShop_Text_Empty);
    work->boughtLabel = GFL_MessageDataLoadStringBufferNew(work->messageData, ScrcmdResortShop_Text_Empty_2);
}

static u32 JoinAvenueShop_GetCash(JoinAvenueShopWork *work) {
    return getCash(work->trainerCard);
}

// Buying the chosen item: the answers when it was bought already, does not fit in the bag or costs too much, and else
// the question
static void JoinAvenueShop_TryBuy(JoinAvenueShopWork *work) {
    u32 cash = JoinAvenueShop_GetCash(work);

    if (JoinAvenueShop_GetFlag(work->flags, work->selected->id) == TRUE) {
        if (work->selected->kind == JOIN_AVENUE_SHOP_GOODS_ITEM) {
            JoinAvenueShop_PrintMessage(work, work->messageBase + 17);
        } else {
            JoinAvenueShop_PrintMessage(work, work->messageBase + 21);
        }
        work->state = JOIN_AVENUE_BUY_STATE_MESSAGE;
        work->nextState = JOIN_AVENUE_BUY_STATE_RESTORE_LIST;
        return;
    }
    if (work->selected->kind == JOIN_AVENUE_SHOP_GOODS_ITEM &&
        !BagSave_CheckAvailItemSpace(work->bag, work->selected->item, work->selected->count, work->heapId)) {
        JoinAvenueShop_PrintMessage(work, work->messageBase + 10);
        work->state = JOIN_AVENUE_BUY_STATE_MESSAGE;
        work->nextState = JOIN_AVENUE_BUY_STATE_RESTORE_LIST;
        return;
    }
    if (cash < work->selected->price) {
        JoinAvenueShop_PrintMessage(work, work->messageBase);
        work->state = JOIN_AVENUE_BUY_STATE_MESSAGE;
        work->nextState = JOIN_AVENUE_BUY_STATE_RESTORE_LIST;
        return;
    }
    if (work->selected->kind == JOIN_AVENUE_SHOP_GOODS_ITEM) {
        JoinAvenueShop_PrintEntryMessage(work, work->messageBase + 4, work->selected);
    } else {
        JoinAvenueShop_PrintEntryMessage(work, work->messageBase + 6, work->selected);
    }
    work->state = JOIN_AVENUE_BUY_STATE_MESSAGE;
    work->nextState = JOIN_AVENUE_BUY_STATE_CONFIRM;
}

static void JoinAvenueShop_UpdateItemList(JoinAvenueShopWork *work) {
    s32 result = BmpMenuList_Update(work->list);

    if (result == BMP_MENU_LIST_NULL) {
        return;
    }
    if (result == BMP_MENU_LIST_CANCEL) {
        work->selected = NULL;
        work->state = JOIN_AVENUE_BUY_STATE_FINISH;
        return;
    }
    work->selected = &work->entries[result];
    JoinAvenueShop_TryBuy(work);
}

static void JoinAvenueShop_UpdateRecordList(JoinAvenueShopWork *work) {
    s32 result = BmpMenuList_Update(work->list);

    if (result == BMP_MENU_LIST_NULL) {
        return;
    }
    if (result == BMP_MENU_LIST_CANCEL) {
        work->selected = NULL;
        work->state = JOIN_AVENUE_SELECT_STATE_FINISH;
        return;
    }
    work->selected = &work->entries[result];
    JoinAvenueShop_PrintEntryMessage(work, work->msgs[1], work->selected);
    work->state = JOIN_AVENUE_SELECT_STATE_MESSAGE;
    work->nextState = JOIN_AVENUE_SELECT_STATE_CONFIRM;
}

// The list of mode 2, where the first choice picks an entry up and the second puts it down
static void JoinAvenueShop_UpdateOrderList(JoinAvenueShopWork *work) {
    s32 result = BmpMenuList_Update(work->list);

    if (result == BMP_MENU_LIST_NULL) {
        return;
    }
    if (result == BMP_MENU_LIST_CANCEL) {
        if (!work->moving) {
            work->selected = NULL;
            work->state = JOIN_AVENUE_REORDER_STATE_FINISH;
            return;
        }
        work->moving = FALSE;
        CellActor_SetVisible(work->actors[5], FALSE);
        return;
    }
    if (work->moving) {
        work->moveTo = result;
        if (work->moveTo != work->moveFrom) {
            work->moved = TRUE;
            work->state = JOIN_AVENUE_REORDER_STATE_SWAP;
        }
        return;
    }
    work->moveFrom = result;
    work->moving = TRUE;
    work->selected = &work->entries[result];
    BmpMenuList_GetPosition(work->list, &work->moveTop, &work->moveCursor);
    JoinAvenueShop_UpdateMoveArrow(work);
}

// Prints the message, returning the next state once it is done
static u8 JoinAvenueShop_UpdateMessage(JoinAvenueShopWork *work) {
    u32 state = PrintStream_GetState(work->printStream);

    if (work->keyCursor != NULL) {
        KeyCursor_Update(work->keyCursor, work->printStream, work->windows[JOIN_AVENUE_SHOP_WINDOW_MESSAGE]);
    }
    if (state == PRINT_STREAM_DONE) {
        PrintStream_Delete(work->printStream);
        return work->nextState;
    }
    if (state == PRINT_STREAM_RUNNING) {
        if ((GCTX_HIDGetHeldKeys() & PAD_BUTTON_A) || (GCTX_HIDGetHeldKeys() & PAD_BUTTON_B)) {
            PrintStream_SkipWait(work->printStream, 0);
        }
    } else if (state == PRINT_STREAM_PAUSED) {
        BOOL next = FALSE;

        if (work->keyCursor != NULL) {
            if ((GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) || (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B)) {
                next = TRUE;
            }
        } else if ((GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) || (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) ||
                   (GCTX_HIDGetPressedKeys() & PAD_PLUS_KEY_MASK)) {
            next = TRUE;
        }
        if (next) {
            PrintStream_Continue(work->printStream);
            GFL_SoundSEPlay(1351);
        }
    }
    return work->state;
}

static void JoinAvenueShop_Pay(JoinAvenueShopWork *work, u32 price) {
    subCashFromTotal(work->trainerCard, price);
    RecordAdd(work->records, 22, price);
    RecordAddOne(work->records, 21);
}

static void JoinAvenueShop_Create(JoinAvenueShopCommand *shop) {
    JoinAvenueShopWork *work = &shop->work;

    JoinAvenueShopCommand_Init(shop->gsys, work, shop->mode, shop->subMode);
    JoinAvenueShop_LoadBG(work, shop->mode);
    if (shop->mode == JOIN_AVENUE_SHOP_MODE_BUY) {
        JoinAvenueShop_PrintMoneyLabel(work);
        JoinAvenueShop_PrintMoney(work);
    }
    work->create(shop->gsys, work, shop->mode, shop->subMode);
}

// Shows the list's window once everything is printed
static BOOL JoinAvenueShop_ShowList(JoinAvenueShopCommand *shop) {
    JoinAvenueShopWork *work = &shop->work;

    if (!PrintQueue_IsEmpty(work->printQueue)) {
        return FALSE;
    }
    if (work->listShown == 0) {
        BmpWindow_TransferNow(work->windows[JOIN_AVENUE_SHOP_WINDOW_LIST]);
        work->listShown++;
        return TRUE;
    }
    return FALSE;
}

static void JoinAvenueShop_Destroy(JoinAvenueShopCommand *shop) {
    JoinAvenueShopWork *work = &shop->work;

    work->destroy(shop->gsys, work, shop->mode, shop->subMode);
    JoinAvenueShop_FreeList(work);
    JoinAvenueShop_FreeActors(work);
    JoinAvenueShop_FreeWindows(work);
    JoinAvenueShop_ClearBG(work);
    JoinAvenueShop_FreeEntries(work);
    JoinAvenueShop_FreeMessages(work);
}

// Mode 0, a shop
static BOOL JoinAvenueShop_UpdateShop(GameSystem *gsys, JoinAvenueShopWork *work, u8 mode, u8 subMode) {
    u32 result;

    switch (work->state) {
    case JOIN_AVENUE_BUY_STATE_LIST:
        JoinAvenueShop_UpdateItemList(work);
        break;
    case JOIN_AVENUE_BUY_STATE_UNUSED:
        break;
    case JOIN_AVENUE_BUY_STATE_RESTORE_LIST:
        JoinAvenueShop_ClearListScreen(0);
        BmpWindow_FlushMap(work->windows[JOIN_AVENUE_SHOP_WINDOW_LIST]);
        BmpWindow_FlushMap(work->windows[JOIN_AVENUE_SHOP_WINDOW_DESCRIPTION]);
        GFL_BGSystemQueueScriptLoad(1);
        CellActor_SetVisible(work->actors[3], FALSE);
        BmpMenuList_Redraw(work->list);
        work->state = JOIN_AVENUE_BUY_STATE_LIST;
        break;
    case JOIN_AVENUE_BUY_STATE_CONFIRM:
        JoinAvenueShop_ClearListScreen(1);
        BmpWindow_FlushMap(work->windows[JOIN_AVENUE_SHOP_WINDOW_LIST]);
        CellActor_SetVisible(work->actors[3], FALSE);
        work->confirmDialog = ShopUI_CreateConfirmDialog(&sConfirmDialogSetup, 1, 9, 0, work->heapId);
        if (work->selected->kind == JOIN_AVENUE_SHOP_GOODS_ITEM) {
            JoinAvenueShop_PrintBagCount(work, work->selected->item);
        }
        work->state = JOIN_AVENUE_BUY_STATE_WAIT_CONFIRM;
        break;
    case JOIN_AVENUE_BUY_STATE_CONFIRM_WITHOUT_COUNT:
        JoinAvenueShop_ClearListScreen(1);
        BmpWindow_FlushMap(work->windows[JOIN_AVENUE_SHOP_WINDOW_LIST]);
        CellActor_SetVisible(work->actors[3], FALSE);
        work->confirmDialog = ShopUI_CreateConfirmDialog(&sConfirmDialogSetup, 1, 9, 0, work->heapId);
        work->state = JOIN_AVENUE_BUY_STATE_WAIT_CONFIRM;
        break;
    case JOIN_AVENUE_BUY_STATE_WAIT_CONFIRM:
        result = ConfirmDialog_Update(work->confirmDialog);
        if (result != BMP_MENU_NULL) {
            if (result == CONFIRM_DIALOG_RESULT_YES) {
                work->state = JOIN_AVENUE_BUY_STATE_BUY;
                JoinAvenueShop_ClearListScreen(1);
                BmpMenuList_Redraw(work->list);
                BmpWindow_FlushMap(work->windows[JOIN_AVENUE_SHOP_WINDOW_LIST]);
                GFL_BGSystemQueueScriptLoad(1);
            } else if (result == BMP_MENU_CANCEL) {
                work->state = JOIN_AVENUE_BUY_STATE_RESTORE_LIST;
            }
        }
        break;
    case JOIN_AVENUE_BUY_STATE_BUY:
        if (work->selected->kind == JOIN_AVENUE_SHOP_GOODS_ITEM) {
            GFL_SoundSEPlay(1621);
            JoinAvenueShop_PrintItemMessage(work, work->messageBase + 8, work->selected->item, work->selected->count);
            JoinAvenueShop_Pay(work, work->selected->price);
            JoinAvenueShop_PrintMoney(work);
            BagSave_AddItem(work->bag, work->selected->item, work->selected->count, work->heapId);
            JoinAvenueShop_SetFlag(work->flags, work->selected->id, TRUE);
            work->state = JOIN_AVENUE_BUY_STATE_MESSAGE;
            work->nextState = JOIN_AVENUE_BUY_STATE_RESTORE_LIST;
        } else if (work->selected->kind == JOIN_AVENUE_SHOP_GOODS_RANDOM_ITEM) {
            GFL_SoundSEPlay(1621);
            JoinAvenueShop_PrintEntryMessage(work, work->messageBase + 61, work->selected);
            JoinAvenueShop_Pay(work, work->selected->price);
            JoinAvenueShop_PrintMoney(work);
            JoinAvenueShop_SetFlag(work->flags, work->selected->id, TRUE);
            work->state = JOIN_AVENUE_BUY_STATE_MESSAGE;
            work->nextState = JOIN_AVENUE_BUY_STATE_GIVE_RANDOM_ITEM;
        } else {
            JoinAvenueShop_PrintMessage(work, work->messageBase + 15);
            work->state = JOIN_AVENUE_BUY_STATE_MESSAGE;
            work->nextState = JOIN_AVENUE_BUY_STATE_FINISH;
        }
        break;
    case JOIN_AVENUE_BUY_STATE_GIVE_RANDOM_ITEM: {
        u16 row = work->selected->item;
        JoinAvenuePersonData *data = JoinAvenuePerson_GetData(work->person);
        u32 prize =
            JoinAvenueBinary_Get(work->table, row,
                                 JoinAvenueRaffleShop(work->table, row,
                                                      JoinAvenueData_Roll(data, work->selected->id + 5,
                                                                          JoinAvenueBinary_Get(work->table, row, 0))) *
                                         2 +
                                     3);

        GFL_WordSetSetStringBuffer(work->wordSet, 2, work->selected->name, 2, 1, 2);
        if (BagSave_CheckAvailItemSpace(work->bag, prize, 1, work->heapId)) {
            JoinAvenueShop_PrintItemMessage(work, work->messageBase + 63, prize, 1);
            BagSave_AddItem(work->bag, prize, 1, work->heapId);
        } else {
            JoinAvenueShop_PrintItemMessage(work, work->messageBase + 65, prize, 1);
        }
        work->state = JOIN_AVENUE_BUY_STATE_MESSAGE;
        work->nextState = JOIN_AVENUE_BUY_STATE_RESTORE_LIST;
        break;
    }
    case JOIN_AVENUE_BUY_STATE_MESSAGE:
        work->state = JoinAvenueShop_UpdateMessage(work);
        break;
    case JOIN_AVENUE_BUY_STATE_FINISH:
        if (work->selected != NULL) {
            *work->vars[JOIN_AVENUE_SHOP_OUT_RESULT] = work->selected->kind;
            *work->vars[JOIN_AVENUE_SHOP_OUT_ITEM] = work->selected->item;
            *work->vars[JOIN_AVENUE_SHOP_OUT_COUNT] = work->selected->count;
            *work->vars[JOIN_AVENUE_SHOP_OUT_ENTRY_ID] = work->selected->id;
            *work->vars[JOIN_AVENUE_SHOP_OUT_PRICE] = work->selected->price / 10;
        } else {
            *work->vars[JOIN_AVENUE_SHOP_OUT_RESULT] = JOIN_AVENUE_SHOP_SELECTION_CANCEL;
            *work->vars[JOIN_AVENUE_SHOP_OUT_ITEM] = 0;
            *work->vars[JOIN_AVENUE_SHOP_OUT_COUNT] = 0;
            *work->vars[JOIN_AVENUE_SHOP_OUT_ENTRY_ID] = 0;
            *work->vars[JOIN_AVENUE_SHOP_OUT_PRICE] = 0;
        }
        return TRUE;
    }
    PrintQueue_Main(work->printQueue);
    PrintWindow_Flush(&work->printWindow, work->printQueue);
    GFL_TCBExManagerUpdate(work->tcbManager);
    GFL_TCBExManagerUpdate(work->tcbManager);
    return FALSE;
}

// Mode 1, the records
static BOOL JoinAvenueShop_UpdateRecords(GameSystem *gsys, JoinAvenueShopWork *work, u8 mode, u8 subMode) {
    u32 result;

    switch (work->state) {
    case JOIN_AVENUE_SELECT_STATE_LIST:
        JoinAvenueShop_UpdateRecordList(work);
        break;
    case JOIN_AVENUE_SELECT_STATE_UNUSED:
        break;
    case JOIN_AVENUE_SELECT_STATE_RESTORE_LIST:
        JoinAvenueShop_ClearListScreen(0);
        BmpWindow_FlushMap(work->windows[JOIN_AVENUE_SHOP_WINDOW_LIST]);
        BmpWindow_FlushMap(work->windows[JOIN_AVENUE_SHOP_WINDOW_DESCRIPTION]);
        GFL_BGSystemQueueScriptLoad(1);
        CellActor_SetVisible(work->actors[3], FALSE);
        BmpMenuList_Redraw(work->list);
        work->state = JOIN_AVENUE_SELECT_STATE_LIST;
        break;
    case JOIN_AVENUE_SELECT_STATE_CONFIRM:
        JoinAvenueShop_ClearListScreen(1);
        BmpWindow_FlushMap(work->windows[JOIN_AVENUE_SHOP_WINDOW_LIST]);
        CellActor_SetVisible(work->actors[3], FALSE);
        work->confirmDialog = ShopUI_CreateConfirmDialog(&sConfirmDialogSetup, 1, 9, 0, work->heapId);
        work->state = JOIN_AVENUE_SELECT_STATE_WAIT_CONFIRM;
        break;
    case JOIN_AVENUE_SELECT_STATE_CONFIRM_DUPLICATE:
        JoinAvenueShop_ClearListScreen(1);
        BmpWindow_FlushMap(work->windows[JOIN_AVENUE_SHOP_WINDOW_LIST]);
        CellActor_SetVisible(work->actors[3], FALSE);
        work->confirmDialog = ShopUI_CreateConfirmDialog(&sConfirmDialogSetup, 1, 9, 0, work->heapId);
        work->state = JOIN_AVENUE_SELECT_STATE_WAIT_CONFIRM;
        break;
    case JOIN_AVENUE_SELECT_STATE_WAIT_CONFIRM:
        result = ConfirmDialog_Update(work->confirmDialog);
        if (result != BMP_MENU_NULL) {
            if (result == CONFIRM_DIALOG_RESULT_YES) {
                work->state = JOIN_AVENUE_SELECT_STATE_ACCEPT;
                JoinAvenueShop_ClearListScreen(1);
                BmpMenuList_Redraw(work->list);
                BmpWindow_FlushMap(work->windows[JOIN_AVENUE_SHOP_WINDOW_LIST]);
                GFL_BGSystemQueueScriptLoad(1);
            } else if (result == BMP_MENU_CANCEL) {
                work->state = JOIN_AVENUE_SELECT_STATE_RESTORE_LIST;
            }
        }
        break;
    case JOIN_AVENUE_SELECT_STATE_ACCEPT: {
        StringBuf *stringBuffer = GFL_StringBufCreate(64, work->heapId);
        u16 name[8];
        u8 gender;

        joinAveTextHandler(work->selected->person, JOIN_AVENUE_PARAM_NAME, name);
        GFL_StringBufLoadString(stringBuffer, name);
        gender = joinAveTextHandler(work->selected->person, JOIN_AVENUE_PARAM_GENDER, NULL);
        GFL_WordSetSetStringBuffer(work->wordSet, 2, stringBuffer, gender, 1, 2);
        GFL_StringBufFree(stringBuffer);
        JoinAvenueShop_PrintMessage(work, work->msgs[2]);
        work->state = JOIN_AVENUE_SELECT_STATE_MESSAGE;
        work->nextState = JOIN_AVENUE_SELECT_STATE_FINISH;
        break;
    }
    case JOIN_AVENUE_SELECT_STATE_MESSAGE:
        work->state = JoinAvenueShop_UpdateMessage(work);
        break;
    case JOIN_AVENUE_SELECT_STATE_FINISH:
        if (work->selected != NULL) {
            *work->vars[JOIN_AVENUE_SHOP_OUT_RESULT] = work->selected->kind;
            *work->vars[JOIN_AVENUE_SHOP_OUT_ITEM] = 0;
            *work->vars[JOIN_AVENUE_SHOP_OUT_COUNT] = 0;
            *work->vars[JOIN_AVENUE_SHOP_OUT_ENTRY_ID] = work->selected->id;
            *work->vars[JOIN_AVENUE_SHOP_OUT_PRICE] = work->selected->price;
        } else {
            *work->vars[JOIN_AVENUE_SHOP_OUT_RESULT] = JOIN_AVENUE_SHOP_SELECTION_CANCEL;
            *work->vars[JOIN_AVENUE_SHOP_OUT_ITEM] = 0;
            *work->vars[JOIN_AVENUE_SHOP_OUT_COUNT] = 0;
            *work->vars[JOIN_AVENUE_SHOP_OUT_ENTRY_ID] = 0;
            *work->vars[JOIN_AVENUE_SHOP_OUT_PRICE] = 0;
        }
        return TRUE;
    }
    PrintQueue_Main(work->printQueue);
    PrintWindow_Flush(&work->printWindow, work->printQueue);
    GFL_TCBExManagerUpdate(work->tcbManager);
    GFL_TCBExManagerUpdate(work->tcbManager);
    return FALSE;
}

// Mode 2, the order of the records or the people
static BOOL JoinAvenueShop_UpdateOrder(GameSystem *gsys, JoinAvenueShopWork *work, u8 mode, u8 subMode) {
    u32 result;

    switch (work->state) {
    case JOIN_AVENUE_REORDER_STATE_PROMPT:
        JoinAvenueShop_PrintMessageNoWait(work, work->msgs[0]);
        work->state = JOIN_AVENUE_REORDER_STATE_MESSAGE;
        work->nextState = JOIN_AVENUE_REORDER_STATE_RESTORE_LIST;
        break;
    case JOIN_AVENUE_REORDER_STATE_LIST:
        JoinAvenueShop_UpdateOrderList(work);
        break;
    case JOIN_AVENUE_REORDER_STATE_UNUSED:
        break;
    case JOIN_AVENUE_REORDER_STATE_RESTORE_LIST:
        JoinAvenueShop_ClearListScreen(0);
        BmpWindow_FlushMap(work->windows[JOIN_AVENUE_SHOP_WINDOW_LIST]);
        BmpWindow_FlushMap(work->windows[JOIN_AVENUE_SHOP_WINDOW_DESCRIPTION]);
        GFL_BGSystemQueueScriptLoad(1);
        CellActor_SetVisible(work->actors[3], FALSE);
        BmpMenuList_Redraw(work->list);
        work->state = JOIN_AVENUE_REORDER_STATE_LIST;
        break;
    case JOIN_AVENUE_REORDER_STATE_SWAP:
        work->swapEntries(work, mode, subMode);
        work->moving = FALSE;
        CellActor_SetVisible(work->actors[5], FALSE);
        JoinAvenueShop_FreeList(work);
        JoinAvenueShop_CreateList(work, work->cursorCallback, work->printCallback);
        BmpWindow_FlushMap(work->windows[JOIN_AVENUE_SHOP_WINDOW_LIST]);
        GFL_BGSystemQueueScriptLoad(1);
        JoinAvenueShop_PrintMessage(work, work->msgs[2]);
        work->state = JOIN_AVENUE_REORDER_STATE_MESSAGE;
        work->nextState = JOIN_AVENUE_REORDER_STATE_RESTORE_LIST;
        break;
    case JOIN_AVENUE_REORDER_STATE_CONFIRM:
        JoinAvenueShop_ClearListScreen(1);
        BmpWindow_FlushMap(work->windows[JOIN_AVENUE_SHOP_WINDOW_LIST]);
        CellActor_SetVisible(work->actors[3], FALSE);
        work->confirmDialog = ShopUI_CreateConfirmDialog(&sConfirmDialogSetup, 1, 9, 0, work->heapId);
        work->state = JOIN_AVENUE_REORDER_STATE_WAIT_CONFIRM;
        break;
    case JOIN_AVENUE_REORDER_STATE_CONFIRM_DUPLICATE:
        JoinAvenueShop_ClearListScreen(1);
        BmpWindow_FlushMap(work->windows[JOIN_AVENUE_SHOP_WINDOW_LIST]);
        CellActor_SetVisible(work->actors[3], FALSE);
        work->confirmDialog = ShopUI_CreateConfirmDialog(&sConfirmDialogSetup, 1, 9, 0, work->heapId);
        work->state = JOIN_AVENUE_REORDER_STATE_WAIT_CONFIRM;
        break;
    case JOIN_AVENUE_REORDER_STATE_WAIT_CONFIRM:
        result = ConfirmDialog_Update(work->confirmDialog);
        if (result != BMP_MENU_NULL) {
            if (result == CONFIRM_DIALOG_RESULT_YES) {
                work->state = JOIN_AVENUE_REORDER_STATE_SWAP;
            } else if (result == BMP_MENU_CANCEL) {
                work->state = JOIN_AVENUE_REORDER_STATE_RESTORE_LIST;
            }
        }
        break;
    case JOIN_AVENUE_REORDER_STATE_MESSAGE:
        work->state = JoinAvenueShop_UpdateMessage(work);
        break;
    case JOIN_AVENUE_REORDER_STATE_FINISH:
        work->applyOrder(work, mode, subMode);
        *work->vars[JOIN_AVENUE_SHOP_OUT_RESULT] =
            GFL_STD_MemCmp(work->order, work->initialOrder, sizeof(work->order)) != 0 ? TRUE : FALSE;
        return TRUE;
    }
    PrintQueue_Main(work->printQueue);
    PrintWindow_Flush(&work->printWindow, work->printQueue);
    GFL_TCBExManagerUpdate(work->tcbManager);
    GFL_TCBExManagerUpdate(work->tcbManager);
    return FALSE;
}

// The shop's items
static void JoinAvenueShop_MakeItemEntries(JoinAvenueShopWork *work, u8 mode, u8 subMode) {
    int i;
    int count;
    MessageData *itemNames;
    MessageData *scriptMessageData;
    MessageData *itemDescriptions;
    int n = 0;

    itemNames = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_ITEM_NAMES, work->heapId);
    scriptMessageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SCRIPT_MESSAGE, SCRIPT_TEXT_GLOBAL_JOIN_AVENUE_SHOP, work->heapId);
    itemDescriptions =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_ITEM_DESCRIPTIONS, work->heapId);
    count = JoinAvenueShopData_GetGoodsCount(work->shops, work->row);
    work->options = ListMenuCore_CreateOptionList(count + 1, work->heapId);
    for (i = 0; i < count; i++) {
        const u16 *item = JoinAvenueShopData_GetGoods(work->shops, work->row, i);
        u16 price = JoinAvenueShopData_GetGoodsParam(item, 4);

        if (JoinAvenueShopData_GetGoodsParam(item, 0) != 0 && !work->restrictedGoodsUnlocked) {
            continue;
        }
        work->entries[n].id = i;
        work->entries[n].kind = JoinAvenueShopData_GetGoodsParam(item, 5);
        work->entries[n].price = JoinAvenueShop_GetDiscountedPrice(work, price * 10);
        work->entries[n].item = JoinAvenueShopData_GetGoodsParam(item, 6);
        work->entries[n].count = JoinAvenueShopData_GetGoodsParam(item, 7);
        if (JoinAvenueShopData_GetGoodsParam(item, 1) != 0) {
            u16 nameId = JoinAvenueShopData_GetGoodsParam(item, 2);
            u16 descriptionId = JoinAvenueShopData_GetGoodsParam(item, 3);

            work->entries[n].label = GFL_MessageDataLoadStringBufferNew(scriptMessageData, nameId);
            work->entries[n].name = GFL_MessageDataLoadStringBufferNew(scriptMessageData, nameId);
            work->entries[n].description = GFL_MessageDataLoadStringBufferNew(scriptMessageData, descriptionId);
        } else {
            work->entries[n].label = GFL_MessageDataLoadStringBufferNew(itemNames, work->entries[n].item);
            work->entries[n].name = GFL_MessageDataLoadStringBufferNew(itemNames, work->entries[n].item);
            work->entries[n].description = GFL_MessageDataLoadStringBufferNew(itemDescriptions, work->entries[n].item);
        }
        ListMenuCore_AppendStringBufOption(&work->options[n], work->entries[n].label, n, work->heapId);
        n++;
    }
    work->entryCount = n;
    ListMenuCore_AppendMessageOption(&work->options[n], work->messageData, 12, BMP_MENU_LIST_CANCEL, work->heapId);
    GFL_MessageDataFree(itemDescriptions);
    GFL_MessageDataFree(scriptMessageData);
    GFL_MessageDataFree(itemNames);
}

// The four records
static void JoinAvenueShop_MakeRecordEntries(JoinAvenueShopWork *work, u8 mode, u8 subMode) {
    int i;
    int count;
    int n;
    u16 name[8];

    count = JoinAvenueOccupants_CountRecords(work->occupants);
    work->options = ListMenuCore_CreateOptionList(count + 1, work->heapId);
    n = 0;
    for (i = 0; i < 4; i++) {
        void *record = JoinAvenueOccupants_GetRecord(work->occupants, i);
        u16 year;
        u16 month;
        u16 day;
        StringBuf *labelFormat;
        StringBuf *descriptionFormat;
        u8 gender;
        StringBuf *nameBuf;
        StringBuf *label;
        StringBuf *description;

        work->initialOrder[i] = i;
        work->order[i] = i;
        if (JoinAvenueRecord_IsEmpty(record)) {
            continue;
        }
        work->entries[n].id = i;
        work->entries[n].kind = 0;
        work->entries[n].price = 0;
        work->entries[n].item = JoinAvenueRecord_GetParam(record, JOIN_AVENUE_PARAM_TRAINER_TYPE, NULL);
        work->entries[n].count = 0;
        work->entries[n].person = record;
        year = JoinAvenueRecord_GetParam(record, JOIN_AVENUE_PARAM_YEAR, NULL);
        month = JoinAvenueRecord_GetParam(record, JOIN_AVENUE_PARAM_MONTH, NULL);
        day = JoinAvenueRecord_GetParam(record, JOIN_AVENUE_PARAM_DAY, NULL);
        labelFormat = GFL_MessageDataLoadStringBufferNew(work->messageData, ScrcmdResortShop_Text_Empty_10);
        descriptionFormat = GFL_MessageDataLoadStringBufferNew(work->messageData, n + 37);
        gender = JoinAvenueRecord_GetParam(record, JOIN_AVENUE_PARAM_GENDER, NULL);
        JoinAvenueRecord_GetParam(record, JOIN_AVENUE_PARAM_NAME, name);
        nameBuf = GFL_StringBufCreate(8, work->heapId);
        GFL_StringBufLoadString(nameBuf, name);
        label = GFL_StringBufCreate(64, work->heapId);
        description = GFL_StringBufCreate(128, work->heapId);
        WordSetNumber(work->wordSet, 1, n + 1, 1, NUMBER_PAD_NONE, 1);
        GFL_WordSetSetStringBuffer(work->wordSet, 0, nameBuf, gender, 1, 2);
        GFL_WordSetFormatStringBuffer(work->wordSet, label, labelFormat);
        WordSetNumber(work->wordSet, 4, year, 2, NUMBER_PAD_ZERO, 1);
        WordSetNumber(work->wordSet, 5, month, 2, NUMBER_PAD_NONE, 1);
        WordSetNumber(work->wordSet, 6, day, 2, NUMBER_PAD_NONE, 1);
        GFL_WordSetFormatStringBuffer(work->wordSet, description, descriptionFormat);
        work->entries[n].label = label;
        work->entries[n].name = GFL_StringBufClone(nameBuf, work->heapId);
        work->entries[n].description = description;
        GFL_StringBufFree(nameBuf);
        GFL_StringBufFree(descriptionFormat);
        GFL_StringBufFree(labelFormat);
        ListMenuCore_AppendStringBufOption(&work->options[n], work->entries[n].label, n, work->heapId);
        n++;
    }
    work->entryCount = count;
    ListMenuCore_AppendMessageOption(&work->options[n], work->messageData, 12, BMP_MENU_LIST_CANCEL, work->heapId);
}

// The avenue's people, from the last
static void JoinAvenueShop_MakePersonEntries(JoinAvenueShopWork *work, u8 mode, u8 subMode) {
    int count = JoinAvenueOccupants_CountPeople(work->occupants);
    int n;
    int i;

    work->options = ListMenuCore_CreateOptionList(count + 1, work->heapId);
    n = 0;
    for (i = 7; i >= 0; i--) {
        JoinAvenuePerson *person = JoinAvenueOccupants_GetPerson(work->occupants, i);
        JoinAvenuePersonData *data;

        if (JoinAvenuePerson_IsEmpty(person)) {
            continue;
        }
        data = JoinAvenueDatas_FindByPerson(work->datas, person);
        work->initialOrder[n] = i;
        work->order[n] = i;
        work->entries[n].id = i;
        work->entries[n].kind = 0;
        work->entries[n].price = 0;
        work->entries[n].item = joinAveTextHandler(person, JOIN_AVENUE_PARAM_TRAINER_TYPE, NULL);
        work->entries[n].count = 0;
        work->entries[n].person = person;
        JoinAvenueShop_MakePersonEntry(work, data, n, &work->entries[n]);
        ListMenuCore_AppendStringBufOption(&work->options[n], work->entries[n].label, n, work->heapId);
        n++;
    }
    work->entryCount = count;
    ListMenuCore_AppendMessageOption(&work->options[n], work->messageData, 12, BMP_MENU_LIST_CANCEL, work->heapId);
}

// Swaps the moved record with the one it was put on, and remakes the list
static void JoinAvenueShop_SwapRecordEntries(JoinAvenueShopWork *work, u8 mode, u8 subMode) {
    JoinAvenueShopEntry entry;
    int i;
    u16 name[8];

    entry = work->entries[work->moveFrom];
    work->entries[work->moveFrom] = work->entries[work->moveTo];
    work->entries[work->moveTo] = entry;
    work->selected = NULL;
    ListMenuCore_FreeOptionList(work->options);
    work->options = ListMenuCore_CreateOptionList(work->entryCount + 1, work->heapId);
    for (i = 0; i < work->entryCount; i++) {
        void *record = work->entries[i].person;
        StringBuf *labelFormat = GFL_MessageDataLoadStringBufferNew(work->messageData, ScrcmdResortShop_Text_Empty_10);
        StringBuf *descriptionFormat = GFL_MessageDataLoadStringBufferNew(work->messageData, i + 37);
        u8 gender = JoinAvenueRecord_GetParam(record, JOIN_AVENUE_PARAM_GENDER, NULL);
        u16 year = JoinAvenueRecord_GetParam(record, JOIN_AVENUE_PARAM_YEAR, NULL);
        u16 month = JoinAvenueRecord_GetParam(record, JOIN_AVENUE_PARAM_MONTH, NULL);
        u16 day = JoinAvenueRecord_GetParam(record, JOIN_AVENUE_PARAM_DAY, NULL);
        StringBuf *nameBuf;

        JoinAvenueRecord_GetParam(record, JOIN_AVENUE_PARAM_NAME, name);
        nameBuf = GFL_StringBufCreate(8, work->heapId);
        GFL_StringBufLoadString(nameBuf, name);
        WordSetNumber(work->wordSet, 1, i + 1, 1, NUMBER_PAD_NONE, 1);
        GFL_WordSetSetStringBuffer(work->wordSet, 0, nameBuf, gender, 1, 2);
        WordSetNumber(work->wordSet, 4, year, 2, NUMBER_PAD_ZERO, 1);
        WordSetNumber(work->wordSet, 5, month, 2, NUMBER_PAD_NONE, 1);
        WordSetNumber(work->wordSet, 6, day, 2, NUMBER_PAD_NONE, 1);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->entries[i].label, labelFormat);
        // The copy goes into the new name, rather than from it
        GFL_StringBufCopy(nameBuf, work->entries[i].name);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->entries[i].description, descriptionFormat);
        GFL_StringBufFree(nameBuf);
        GFL_StringBufFree(descriptionFormat);
        GFL_StringBufFree(labelFormat);
        ListMenuCore_AppendStringBufOption(&work->options[i], work->entries[i].label, i, work->heapId);
    }
    ListMenuCore_AppendMessageOption(&work->options[i], work->messageData, 12, BMP_MENU_LIST_CANCEL, work->heapId);
}

// The same for the people
static void JoinAvenueShop_SwapPersonEntries(JoinAvenueShopWork *work, u8 mode, u8 subMode) {
    JoinAvenueShopEntry entry;
    int i;

    entry = work->entries[work->moveFrom];
    work->entries[work->moveFrom] = work->entries[work->moveTo];
    work->entries[work->moveTo] = entry;
    work->selected = NULL;
    ListMenuCore_FreeOptionList(work->options);
    work->options = ListMenuCore_CreateOptionList(work->entryCount + 1, work->heapId);
    for (i = 0; i < work->entryCount; i++) {
        JoinAvenueShop_MakePersonEntry(work, JoinAvenueDatas_FindByPerson(work->datas, work->entries[i].person), i,
                                       &work->entries[i]);
        ListMenuCore_AppendStringBufOption(&work->options[i], work->entries[i].label, i, work->heapId);
    }
    ListMenuCore_AppendMessageOption(&work->options[i], work->messageData, 12, BMP_MENU_LIST_CANCEL, work->heapId);
}

static void JoinAvenueShop_FreeEntries(JoinAvenueShopWork *work) {
    int i;

    ListMenuCore_FreeOptionList(work->options);
    for (i = 0; i < 17; i++) {
        if (work->entries[i].description != NULL) {
            GFL_StringBufFree(work->entries[i].description);
            work->entries[i].description = NULL;
        }
        if (work->entries[i].name != NULL) {
            GFL_StringBufFree(work->entries[i].name);
            work->entries[i].name = NULL;
        }
        if (work->entries[i].label != NULL) {
            GFL_StringBufFree(work->entries[i].label);
            work->entries[i].label = NULL;
        }
    }
}

static u8 JoinAvenueShop_InitMessages(JoinAvenueShopWork *work, u8 mode) {
    work->messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SCRIPT_MESSAGE, SCRIPT_TEXT_SCRCMD_RESORT_SHOP, work->heapId);
    work->wordSet = GFL_WordSetSystemCreate(8, 64, work->heapId);
    work->message = GFL_StringBufCreate(200, work->heapId);
    work->tcbManager = GFL_TCBExManagerCreate(work->heapId, work->heapId, 32, 32);
    return mode;
}

static void JoinAvenueShop_FreeMessages(JoinAvenueShopWork *work) {
    GFL_TCBExManagerFree(work->tcbManager);
    GFL_WordSetSystemFree(work->wordSet);
    if (work->keyCursor != NULL) {
        KeyCursor_Free(work->keyCursor);
        work->keyCursor = NULL;
    }
    GFL_StringBufFree(work->message);
    GFL_StringBufFree(work->boughtLabel);
    GFL_StringBufFree(work->priceFormat);
    GFL_MessageDataFree(work->messageData);
}

static void JoinAvenueShop_LoadBG(JoinAvenueShopWork *work, u32 mode) {
    ArcTool *arc;

    G2_BlendNone();
    arc = GFL_ArcSystemCreateFileHandle(ARCID_SCRCMD_SHOP, work->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 1, 0, 0, 0x60, work->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 0, 2, 100, 0, FALSE, work->heapId);
    GFL_G2DIOLoadNSCRSync(arc, 2, 2, 0, 100, 0, FALSE, work->heapId);
    GFL_ArcToolFree(arc);
    LoadSystemMessageBox(1, 228, 9, 0, work->heapId);
    GFL_BGSystemClearScript(1);
    GFL_BGSystemSetBGPriority(2, 1);
    if (mode == JOIN_AVENUE_SHOP_MODE_SELECT || mode == JOIN_AVENUE_SHOP_MODE_REORDER) {
        GFL_BGSystemFillScriptArea(2, 0, 0, 0, 11, 17, 16);
        GFL_BGSystemLoadScript(2);
    }
}

static void JoinAvenueShop_ClearBG(JoinAvenueShopWork *work) {
    GFL_BGSystemClearScript(1);
    GFL_BGSystemClearScript(2);
    GFL_BGSystemSetBGPriority(2, 0);
    setAlphaBlend_wrapper(TRUE);
}

static void JoinAvenueShop_LoadCursorResources(JoinAvenueShopWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_SCRCMD_SHOP, work->heapId);

    work->res[0].palette = CellActorSystem_LoadPlttRange(arc, 11, 0, 0, 0, 2, work->heapId);
    work->res[0].chars = CellActorSystem_LoadChars(arc, 8, 0, 0, work->heapId);
    work->res[1].chars = CellActorSystem_LoadChars(arc, 5, 0, 0, work->heapId);
    work->res[0].cellAnims = CellActorSystem_LoadCellAnims(arc, 9, 10, work->heapId);
    work->res[1].cellAnims = CellActorSystem_LoadCellAnims(arc, 6, 7, work->heapId);
    GFL_ArcToolFree(arc);
}

static void JoinAvenueShop_LoadItemIconResources(JoinAvenueShopWork *work) {
    work->res[2].palette = CellActorSystem_LoadPlttRange(
        work->iconArc, GetItemGraphicsDataID(ITEM_MASTER_BALL, ITEM_FILE_ICON_PLTT), 0, 64, 0, 1, work->heapId);
    work->res[2].chars = CellActorSystem_LoadChars(
        work->iconArc, GetItemGraphicsDataID(ITEM_MASTER_BALL, ITEM_FILE_ICON_CHAR), 0, 0, work->heapId);
    work->res[2].cellAnims = CellActorSystem_LoadCellAnims(work->iconArc, 1, 0, work->heapId);
}

// Shows an item's icon, or hides the icon for anything past the last item
static void JoinAvenueShop_ShowItemIcon(JoinAvenueShopWork *work, u16 item) {
    NNSG2dCharacterData *character;
    NNSG2dPaletteData *palette;
    void *nclr;
    void *ncgr;

    if (item <= ITEM_REVEAL_GLASS) {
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
}

// Shows a person's model as the icon, or hides it for 0xffff
static void JoinAvenueShop_ShowPersonModel(JoinAvenueShopWork *work, u16 objCode) {
    ArcTool *arc;
    u8 texture;
    u16 fileId;

    if (objCode != JOIN_AVENUE_SHOP_ICON_NONE) {
        arc = GFL_ArcSystemCreateFileHandle(ARCID_MMODEL_TBL, work->heapId);
        JoinAvenueShop_GetModelTexture(arc, objCode, &texture, &fileId);
        GFL_ArcToolFree(arc);
        NsbtxToCellActorWork_LoadTexture(work->actors[4], ARCID_MMODEL_GRA, fileId, texture, 4, 4, 0, 0, work->heapId);
        CellActor_SetVisible(work->actors[4], TRUE);
    } else {
        CellActor_SetVisible(work->actors[4], FALSE);
    }
}

static void JoinAvenueShop_CreateActors(JoinAvenueShopWork *work, const CellActorSetup *iconSetup) {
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
                                       work->res[2].cellAnims, iconSetup, 0, work->heapId);
    CellActor_SetPalette(work->actors[4], 0, 1);
    work->actors[5] = CellActor_Create(work->cellActorUnit, work->res[0].chars, work->res[0].palette,
                                       work->res[0].cellAnims, &sActorSetups[6], 0, work->heapId);
    CellActor_SetVisible(work->actors[5], FALSE);
    CellActor_SetVisible(work->actors[1], FALSE);
    CellActor_SetVisible(work->actors[2], FALSE);
    CellActor_SetVisible(work->actors[3], FALSE);
}

static void JoinAvenueShop_CreateCellActorUnit(JoinAvenueShopWork *work) {
    work->cellActorUnit = CellActorUnit_Create(6, 1, work->heapId);
    CellActorUnit_SetActive(work->cellActorUnit, TRUE);
    JoinAvenueShop_LoadCursorResources(work);
}

static void JoinAvenueShop_CreateItemActors(JoinAvenueShopWork *work) {
    work->iconArc = GFL_ArcSystemCreateFileHandle(ARCID_ITEMGRA, work->heapId);
    JoinAvenueShop_LoadItemIconResources(work);
    JoinAvenueShop_CreateActors(work, &sActorSetups[4]);
}

static void JoinAvenueShop_CreatePersonActors(JoinAvenueShopWork *work) {
    work->iconArc = GFL_ArcSystemCreateFileHandle(ARCID_WIFI_UNIONCHAR, work->heapId);
    work->res[2].palette = CellActorSystem_LoadPlttRange(work->iconArc, 0, 0, 64, 2, 1, work->heapId);
    work->res[2].chars = CellActorSystem_LoadChars(work->iconArc, 49, 0, 0, work->heapId);
    work->res[2].cellAnims = CellActorSystem_LoadCellAnims(work->iconArc, 65, 66, work->heapId);
    JoinAvenueShop_CreateActors(work, &sActorSetups[5]);
}

static void JoinAvenueShop_FreeActors(JoinAvenueShopWork *work) {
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

static void JoinAvenueShop_CreateWindows(JoinAvenueShopWork *work) {
    int i;

    for (i = 0; i < 7; i++) {
        const JoinAvenueShopWindowSetup *setup = sWindowSetups[i];

        work->windows[i] =
            BmpWindow_CreateDynamic(setup->bg, setup->x, setup->y, setup->width, setup->height, setup->palette, 1);
    }
    work->printWindow.window = work->windows[JOIN_AVENUE_SHOP_WINDOW_LIST];
    work->printWindow.flushPending = FALSE;
    work->printQueue = PrintQueue_CreateDefault(work->heapId);
    BmpWindow_TransferNow(work->windows[JOIN_AVENUE_SHOP_WINDOW_MONEY]);
}

static void JoinAvenueShop_PrintMoneyLabel(JoinAvenueShopWork *work) {
    StringBuf *stringBuffer = GFL_MessageDataLoadStringBufferNew(work->messageData, ScrcmdResortShop_Text_Money);

    GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(work->windows[JOIN_AVENUE_SHOP_WINDOW_MONEY_LABEL]), 0, 0,
                                   stringBuffer, work->font, PRINT_COLOR(15, 2, 15));
    GFL_StringBufFree(stringBuffer);
    BmpWindow_TransferNow(work->windows[JOIN_AVENUE_SHOP_WINDOW_MONEY_LABEL]);
}

static void JoinAvenueShop_FreeWindows(JoinAvenueShopWork *work) {
    int i;

    PrintQueue_Clear(work->printQueue);
    PrintQueue_Free(work->printQueue);
    for (i = 0; i < 7; i++) {
        BmpWindow_Free(work->windows[i]);
    }
}

// The player's money
static void JoinAvenueShop_PrintMoney(JoinAvenueShopWork *work) {
    StringBuf *format = GFL_MessageDataLoadStringBufferNew(work->messageData, ScrcmdResortShop_Text_Empty_6);
    StringBuf *stringBuffer = GFL_StringBufCreate(10, work->heapId);
    GFLBitmap *bitmap;

    WordSetNumber(work->wordSet, 0, getCash(work->trainerCard), 7, 1, 1);
    GFL_WordSetFormatStringBuffer(work->wordSet, stringBuffer, format);
    bitmap = BmpWindow_GetBitmap(work->windows[JOIN_AVENUE_SHOP_WINDOW_MONEY]);
    GFL_BitmapFill(bitmap, 0);
    GFL_TextRendererDrawToBitmapEx(bitmap, 0, 0, stringBuffer, work->font, PRINT_COLOR(15, 2, 15));
    BmpWindow_TransferNow(work->windows[JOIN_AVENUE_SHOP_WINDOW_MONEY]);
    GFL_StringBufFree(stringBuffer);
    GFL_StringBufFree(format);
}

// How many of the item the bag holds
static void JoinAvenueShop_PrintBagCount(JoinAvenueShopWork *work, u16 item) {
    StringBuf *format = GFL_MessageDataLoadStringBufferNew(work->messageData, ScrcmdResortShop_Text_Bag);
    StringBuf *stringBuffer = GFL_StringBufCreate(20, work->heapId);
    GFLBitmap *bitmap;

    BmpWindow_DrawFrame(work->windows[JOIN_AVENUE_SHOP_WINDOW_BAG_COUNT], WINDOW_FRAME_TRANSFER_NONE, 228, 9);
    WordSetNumber(work->wordSet, 0, BagSave_GetItemCountByID(work->bag, item, work->heapId), 3, NUMBER_PAD_NONE, 1);
    GFL_WordSetFormatStringBuffer(work->wordSet, stringBuffer, format);
    bitmap = BmpWindow_GetBitmap(work->windows[JOIN_AVENUE_SHOP_WINDOW_BAG_COUNT]);
    GFL_BitmapFill(bitmap, 15);
    GFL_TextRendererDrawToBitmapEx(bitmap, 0, 0, stringBuffer, work->font, PRINT_COLOR(1, 2, 15));
    BmpWindow_TransferNow(work->windows[JOIN_AVENUE_SHOP_WINDOW_BAG_COUNT]);
    GFL_StringBufFree(stringBuffer);
    GFL_StringBufFree(format);
}

// The description of the entry at the cursor
static void JoinAvenueShop_PrintDescription(JoinAvenueShopWork *work, StringBuf *stringBuffer) {
    GFLBitmap *bitmap = BmpWindow_GetBitmap(work->windows[JOIN_AVENUE_SHOP_WINDOW_DESCRIPTION]);

    GFL_BitmapFill(bitmap, 0);
    if (stringBuffer != NULL) {
        GFL_TextRendererDrawToBitmapEx(bitmap, 0, 0, stringBuffer, work->font, PRINT_COLOR(15, 2, 0));
    }
    BmpWindow_TransferNow(work->windows[JOIN_AVENUE_SHOP_WINDOW_DESCRIPTION]);
}

static void JoinAvenueShop_CreateList(JoinAvenueShopWork *work, BmpMenuListCursorCallback cursorCallback,
                                      BmpMenuListPrintCallback printCallback) {
    BmpMenuListHeader header;

    header.options = work->options;
    header.cursorCallback = cursorCallback;
    header.printCallback = printCallback;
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
static void JoinAvenueShop_PrintToRow(PrintQueue *queue, GFLBitmap *bitmap, int x, int y, const StringBuf *stringBuffer,
                                      Font *font, u16 color) {
    if (y <= 8) {
        GFL_TextRendererDrawToBitmapEx(bitmap, x, y, stringBuffer, font, color);
    } else {
        PrintQueue_PrintColor(queue, bitmap, x, y, stringBuffer, font, color);
    }
}

// Prints an item's price, or that it was bought, at the right of its row
static void JoinAvenueShop_PrintPrice(BmpMenuList *list, s32 value, u8 y) {
    JoinAvenueShopWork *work = BmpMenuList_GetWork(list);
    s32 width;
    u32 windowWidth;

    if (value == BMP_MENU_LIST_CANCEL) {
        return;
    }
    if (JoinAvenueShop_GetFlag(work->flags, work->entries[value].id)) {
        width = GFL_FontGetBlockWidth(work->boughtLabel, work->font, 0);
        windowWidth = GFL_BitmapGetWidth(BmpWindow_GetBitmap(work->windows[JOIN_AVENUE_SHOP_WINDOW_LIST]));
        JoinAvenueShop_PrintToRow(work->printQueue, BmpWindow_GetBitmap(work->windows[JOIN_AVENUE_SHOP_WINDOW_LIST]),
                                  windowWidth - width, y, work->boughtLabel, work->font, PRINT_COLOR(12, 13, 0));
        return;
    }
    WordSetNumber(work->wordSet, 1, work->entries[value].price, 5, 1, 1);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->message, work->priceFormat);
    width = GFL_FontGetBlockWidth(work->message, work->font, 0);
    windowWidth = GFL_BitmapGetWidth(BmpWindow_GetBitmap(work->windows[JOIN_AVENUE_SHOP_WINDOW_LIST]));
    JoinAvenueShop_PrintToRow(work->printQueue, BmpWindow_GetBitmap(work->windows[JOIN_AVENUE_SHOP_WINDOW_LIST]),
                              windowWidth - width, y, work->message, work->font, PRINT_COLOR(12, 13, 0));
}

static void JoinAvenueShop_FreeList(JoinAvenueShopWork *work) {
    u16 listTop;
    u16 cursorRow;

    BmpMenuList_Free(work->list, &listTop, &cursorRow);
}

static BOOL JoinAvenueShop_PrintStreamCallback(u32 event) {
    return FALSE;
}

// Puts an item's name and pocket in the word set, and prints a message
static void JoinAvenueShop_PrintItemMessage(JoinAvenueShopWork *work, u32 messageId, u16 item, u16 count) {
    u32 pocket = BagSave_GetActualItemPocket(work->bag, item);

    loadItemText(work->wordSet, 0, item, count != 1, FALSE);
    loadBagPocketNameToStringBuffer(work->wordSet, 1, pocket);
    JoinAvenueShop_PrintMessage(work, messageId);
}

// Prints a message in a new frame, waiting for a button at its end
static void JoinAvenueShop_PrintMessage(JoinAvenueShopWork *work, u32 messageId) {
    StringBuf *stringBuffer;
    BmpWindow *window;

    GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[JOIN_AVENUE_SHOP_WINDOW_MESSAGE]), 15);
    BmpWindow_DrawFrame(work->windows[JOIN_AVENUE_SHOP_WINDOW_MESSAGE], WINDOW_FRAME_TRANSFER_NOW, 228, 9);
    stringBuffer = GFL_MessageDataLoadStringBufferNew(work->messageData, messageId);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->message, stringBuffer);
    GFL_StringBufFree(stringBuffer);
    work->printStream = PrintStream_CreateWithCallback(
        work->windows[JOIN_AVENUE_SHOP_WINDOW_MESSAGE], 0, 0, work->message, work->font, TextSpeed_GetCurrentWait(),
        work->tcbManager, 0, work->heapId, 0xffff, JoinAvenueShop_PrintStreamCallback);
    if (work->keyCursor != NULL) {
        KeyCursor_Free(work->keyCursor);
        work->keyCursor = NULL;
    }
    work->keyCursor = KeyCursor_Create(15, TRUE, FALSE, work->heapId);
    BmpWindow_TransferNow(work->windows[JOIN_AVENUE_SHOP_WINDOW_MESSAGE]);
}

// The same without waiting for a button
static void JoinAvenueShop_PrintMessageNoWait(JoinAvenueShopWork *work, u32 messageId) {
    StringBuf *stringBuffer;

    GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[JOIN_AVENUE_SHOP_WINDOW_MESSAGE]), 15);
    BmpWindow_DrawFrame(work->windows[JOIN_AVENUE_SHOP_WINDOW_MESSAGE], WINDOW_FRAME_TRANSFER_NOW, 228, 9);
    stringBuffer = GFL_MessageDataLoadStringBufferNew(work->messageData, messageId);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->message, stringBuffer);
    GFL_StringBufFree(stringBuffer);
    work->printStream = PrintStream_CreateWithCallback(
        work->windows[JOIN_AVENUE_SHOP_WINDOW_MESSAGE], 0, 0, work->message, work->font, TextSpeed_GetCurrentWait(),
        work->tcbManager, 0, work->heapId, 0xffff, JoinAvenueShop_PrintStreamCallback);
    BmpWindow_TransferNow(work->windows[JOIN_AVENUE_SHOP_WINDOW_MESSAGE]);
}

static void JoinAvenueShop_DrawMessageFrame(BmpWindow *window) {
    GFL_BitmapFill(BmpWindow_GetBitmap(window), 15);
    BmpWindow_DrawFrame(window, WINDOW_FRAME_TRANSFER_NOW, 228, 9);
}

// JoinAvenueShop_PrintMessage in the frame that is there already
static void JoinAvenueShop_PrintMessageInFrame(JoinAvenueShopWork *work, u32 messageId) {
    StringBuf *stringBuffer = GFL_MessageDataLoadStringBufferNew(work->messageData, messageId);

    GFL_WordSetFormatStringBuffer(work->wordSet, work->message, stringBuffer);
    GFL_StringBufFree(stringBuffer);
    work->printStream =
        PrintStream_CreateWithCallback(work->windows[JOIN_AVENUE_SHOP_WINDOW_MESSAGE], 0, 0, work->message, work->font,
                                       TextSpeed_GetCurrentWait(), work->tcbManager, 0, work->heapId, 0xffff, NULL);
    if (work->keyCursor != NULL) {
        KeyCursor_Free(work->keyCursor);
        work->keyCursor = NULL;
    }
    work->keyCursor = KeyCursor_Create(15, TRUE, FALSE, work->heapId);
    BmpWindow_TransferNow(work->windows[JOIN_AVENUE_SHOP_WINDOW_MESSAGE]);
}

// A message about an entry, with its name, count and price in the word set
static void JoinAvenueShop_PrintEntryMessage(JoinAvenueShopWork *work, u32 messageId, JoinAvenueShopEntry *entry) {
    JoinAvenueShop_DrawMessageFrame(work->windows[JOIN_AVENUE_SHOP_WINDOW_MESSAGE]);
    if (entry->kind == JOIN_AVENUE_SHOP_GOODS_ITEM && work->mode == JOIN_AVENUE_SHOP_MODE_BUY) {
        loadItemNameToStringBuffer(work->wordSet, 0, entry->item);
    } else {
        GFL_WordSetSetStringBuffer(work->wordSet, 0, entry->name, 2, 1, 2);
    }
    WordSetNumber(work->wordSet, 1, entry->count, 2, NUMBER_PAD_NONE, 1);
    WordSetNumber(work->wordSet, 2, entry->price, 7, NUMBER_PAD_NONE, 1);
    JoinAvenueShop_PrintMessageInFrame(work, messageId);
}

static void JoinAvenueShop_ClearListScreen(u32 which) {
    GFL_BGSystemFillScriptArea(1, 0, sListRects[which].x, sListRects[which].y, sListRects[which].width,
                               sListRects[which].height, 0);
}

static JoinAvenuePeople *JoinAvenueShop_GetPeople(Field *field) {
    JoinAvenuePeople *people = NULL;

    if (Field_CheckGimmickWorkPassword(field, 0)) {
        people = JoinAvenueField0_GetPeople(field);
    } else if (Field_CheckGimmickWorkPassword(field, 1)) {
        people = JoinAvenueField_GetPeople(field);
    }
    return people;
}

static JoinAvenueNPC *JoinAvenueShop_GetNPC(Field *field) {
    void *npc = NULL;

    if (Field_CheckGimmickWorkPassword(field, 0)) {
        npc = JoinAvenueField0_GetNPC(field);
    } else if (Field_CheckGimmickWorkPassword(field, 1)) {
        npc = JoinAvenueField_GetNPC(field);
    }
    return npc;
}

static void JoinAvenueShop_CreateItemList(GameSystem *gsys, JoinAvenueShopWork *work, u8 mode, u8 subMode) {
    JoinAvenueShop_CreateItemActors(work);
    JoinAvenueShop_MakeItemEntries(work, mode, subMode);
    JoinAvenueShop_CreateList(work, work->cursorCallback, work->printCallback);
}

static void JoinAvenueShop_DestroyItemList(GameSystem *gsys, JoinAvenueShopWork *work, u8 mode, u8 subMode) {
}

// Moves the cursor's arrow, and shows the entry's description and icon
static void JoinAvenueShop_ItemCursorCallback(BmpMenuList *list, s32 value, u8 init) {
    JoinAvenueShopWork *work = BmpMenuList_GetWork(list);
    u16 top;
    u16 cursor;
    CellActorPosition pos;

    BmpMenuList_GetPosition(list, &top, &cursor);
    pos.x = 172;
    pos.y = cursor * 16 + 22;
    CellActor_SetSurfacePosition(work->actors[0], &pos, 0);
    if (value < NELEMS(work->entries)) {
        JoinAvenueShop_PrintDescription(work, work->entries[value].description);
        if (work->entries[value].kind == JOIN_AVENUE_SHOP_GOODS_ITEM) {
            JoinAvenueShop_ShowItemIcon(work, work->entries[value].item);
        } else {
            JoinAvenueShop_ShowItemIcon(work, JOIN_AVENUE_SHOP_ICON_NONE);
        }
    } else {
        JoinAvenueShop_PrintDescription(work, NULL);
        JoinAvenueShop_ShowItemIcon(work, JOIN_AVENUE_SHOP_ICON_NONE);
    }
}

static void JoinAvenueShop_CreateRecordList(GameSystem *gsys, JoinAvenueShopWork *work, u8 mode, u8 subMode) {
    JoinAvenueShop_CreatePersonActors(work);
    JoinAvenueShop_MakeRecordEntries(work, mode, subMode);
    JoinAvenueShop_CreateList(work, work->cursorCallback, work->printCallback);
}

static void JoinAvenueShop_DestroyRecordList(GameSystem *gsys, JoinAvenueShopWork *work, u8 mode, u8 subMode) {
}

static void JoinAvenueShop_CreatePersonList(GameSystem *gsys, JoinAvenueShopWork *work, u8 mode, u8 subMode) {
    JoinAvenueShop_CreatePersonActors(work);
    JoinAvenueShop_MakePersonEntries(work, mode, subMode);
    JoinAvenueShop_CreateList(work, work->cursorCallback, work->printCallback);
}

static void JoinAvenueShop_DestroyPersonList(GameSystem *gsys, JoinAvenueShopWork *work, u8 mode, u8 subMode) {
}

// A person's shop, its level and the date, as the description of the person
static StringBuf *JoinAvenueShop_MakePersonDescription(JoinAvenueShopWork *work, JoinAvenuePerson *person) {
    void *flags = JoinAvenuePerson_GetShop(person);
    StringBuf *stringBuffer = GFL_StringBufCreate(128, work->heapId);
    u16 shop = JoinAvenueShopData_GetShopParam(JoinAvenueShopData_GetPersonShop(work->shops, person), 0);
    MessageData *messageData = GFL_MessageSystemLoadData(
        FALSE, ARCID_SCRIPT_MESSAGE, SCRIPT_TEXT_GLOBAL_JOIN_AVENUE_SHOP, HEAPID_TAIL(work->heapId));
    StringBuf *format = GFL_MessageDataLoadStringBufferNew(work->messageData, shop + 42);
    u16 year = joinAveTextHandler(person, JOIN_AVENUE_PARAM_YEAR, NULL);
    u16 month = joinAveTextHandler(person, JOIN_AVENUE_PARAM_MONTH, NULL);
    u16 day = joinAveTextHandler(person, JOIN_AVENUE_PARAM_DAY, NULL);
    u32 level = JoinAvenueShop_GetField(flags, 1);
    StringBuf *shopName = GFL_MessageDataLoadStringBufferNew(messageData, shop + 280);

    GFL_WordSetSetStringBuffer(work->wordSet, 1, shopName, 2, 1, 2);
    WordSetNumber(work->wordSet, 2, level + 1, 2, NUMBER_PAD_NONE, 1);
    WordSetNumber(work->wordSet, 4, year, 2, NUMBER_PAD_ZERO, 1);
    WordSetNumber(work->wordSet, 5, month, 2, NUMBER_PAD_NONE, 1);
    WordSetNumber(work->wordSet, 6, day, 2, NUMBER_PAD_NONE, 1);
    GFL_WordSetFormatStringBuffer(work->wordSet, stringBuffer, format);
    GFL_WordSetFormatStringBuffer(work->wordSet, stringBuffer, format);
    GFL_StringBufFree(shopName);
    GFL_StringBufFree(format);
    GFL_MessageDataFree(messageData);
    return stringBuffer;
}

// Makes a person's entry's strings, or remakes them
static void JoinAvenueShop_MakePersonEntry(JoinAvenueShopWork *work, JoinAvenuePersonData *data, u32 index,
                                           JoinAvenueShopEntry *entry) {
    JoinAvenuePerson *person = JoinAvenueData_GetPerson(data);
    u16 flag = JoinAvenueShop_GetField(JoinAvenuePerson_GetShop(person), 0);
    StringBuf *label = GFL_StringBufCreate(64, work->heapId);
    StringBuf *name = JoinAvenueSystem_FormatShopText(work->shops, data, flag, work->heapId);
    StringBuf *description = JoinAvenueShop_MakePersonDescription(work, person);
    StringBuf *format = GFL_MessageDataLoadStringBufferNew(work->messageData, ScrcmdResortShop_Text_Empty_11);
    u8 gender = joinAveTextHandler(person, JOIN_AVENUE_PARAM_GENDER, NULL);

    WordSetNumber(work->wordSet, 1, index + 1, 1, NUMBER_PAD_NONE, 1);
    GFL_WordSetSetStringBuffer(work->wordSet, 0, name, gender, 1, 2);
    GFL_WordSetFormatStringBuffer(work->wordSet, label, format);
    GFL_StringBufFree(format);
    if (entry->label == NULL) {
        entry->label = label;
        entry->name = name;
        entry->description = description;
    } else {
        GFL_StringBufCopy(entry->label, label);
        GFL_StringBufCopy(entry->name, name);
        GFL_StringBufCopy(entry->description, description);
        GFL_StringBufFree(label);
        GFL_StringBufFree(name);
        GFL_StringBufFree(description);
    }
}

// Moves the cursor's arrow, and shows the entry's description and model
static void JoinAvenueShop_ModelCursorCallback(BmpMenuList *list, s32 value, u8 init) {
    JoinAvenueShopWork *work = BmpMenuList_GetWork(list);
    u16 top;
    u16 cursor;
    CellActorPosition pos;

    BmpMenuList_GetPosition(list, &top, &cursor);
    pos.x = 172;
    pos.y = cursor * 16 + 22;
    CellActor_SetSurfacePosition(work->actors[0], &pos, 0);
    if (value < NELEMS(work->entries)) {
        JoinAvenueShop_PrintDescription(work, work->entries[value].description);
        JoinAvenueShop_ShowPersonModel(work, work->entries[value].item);
    } else {
        JoinAvenueShop_PrintDescription(work, NULL);
        JoinAvenueShop_ShowPersonModel(work, JOIN_AVENUE_SHOP_ICON_NONE);
    }
}

// The same, and moves the arrow of the entry being moved
static void JoinAvenueShop_OrderCursorCallback(BmpMenuList *list, s32 value, u8 init) {
    JoinAvenueShopWork *work = BmpMenuList_GetWork(list);
    u16 top;
    u16 cursor;
    CellActorPosition pos;

    BmpMenuList_GetPosition(list, &top, &cursor);
    pos.x = 172;
    pos.y = cursor * 16 + 22;
    CellActor_SetSurfacePosition(work->actors[0], &pos, 0);
    if (value < NELEMS(work->entries)) {
        JoinAvenueShop_PrintDescription(work, work->entries[value].description);
        JoinAvenueShop_ShowPersonModel(work, work->entries[value].item);
    } else {
        JoinAvenueShop_PrintDescription(work, NULL);
        JoinAvenueShop_ShowPersonModel(work, JOIN_AVENUE_SHOP_ICON_NONE);
    }
    if (work->moving) {
        JoinAvenueShop_UpdateMoveArrow(work);
    } else {
        CellActor_SetVisible(work->actors[5], FALSE);
    }
}

// Puts the arrow of the entry being moved at its row, showing it while the row is on the screen
static void JoinAvenueShop_UpdateMoveArrow(JoinAvenueShopWork *work) {
    u16 top;
    u16 cursor;
    CellActorPosition pos;
    u32 rowHeight;
    int row;
    int y;

    BmpMenuList_GetPosition(work->list, &top, &cursor);
    rowHeight = BmpMenuList_GetParam(work->list, BMP_MENU_LIST_PARAM_ROW_HEIGHT);
    row = work->moveCursor + work->moveTop - top;
    y = row * rowHeight;
    pos.x = 172;
    pos.y = y + 22;
    CellActor_SetSurfacePosition(work->actors[5], &pos, 0);
    if (pos.y == 6) {
        CellActor_SetSequence(work->actors[5], 3);
    } else if (pos.y == 134) {
        CellActor_SetSequence(work->actors[5], 2);
    } else {
        CellActor_SetSequence(work->actors[5], 1);
    }
    if (pos.y > 0 && pos.y < 192) {
        CellActor_SetVisible(work->actors[5], TRUE);
    } else {
        CellActor_SetVisible(work->actors[5], FALSE);
    }
}

// Puts the records in the new order, keeping fields 0, 1 and 31 in their places
static void JoinAvenueShop_ApplyRecordOrder(JoinAvenueShopWork *work, u8 mode, u8 subMode) {
    int pass;
    int i;
    u16 tmp;
    u8 record[0x58];

    if (!work->moved) {
        return;
    }
    for (pass = 0; pass < work->entryCount; pass++) {
        for (i = 0; i < work->entryCount; i++) {
            if (i != work->entries[i].id) {
                u16 otherId = work->entries[work->entries[i].id].id;
                void *recordA = JoinAvenueOccupants_GetRecord(work->occupants, work->entries[i].id);
                u32 rowA = JoinAvenueRecord_GetParam(recordA, JOIN_AVENUE_PARAM_ROW, NULL);
                u16 slotA = JoinAvenueRecord_GetParam(recordA, JOIN_AVENUE_PARAM_SLOT, NULL);
                u16 shopKindA = JoinAvenueRecord_GetParam(recordA, JOIN_AVENUE_PARAM_SHOP_KIND, NULL);
                void *recordB = JoinAvenueOccupants_GetRecord(work->occupants, otherId);
                u32 rowB = JoinAvenueRecord_GetParam(recordB, JOIN_AVENUE_PARAM_ROW, NULL);
                u16 slotB = JoinAvenueRecord_GetParam(recordB, JOIN_AVENUE_PARAM_SLOT, NULL);
                u16 shopKindB = JoinAvenueRecord_GetParam(recordB, JOIN_AVENUE_PARAM_SHOP_KIND, NULL);

                JoinAvenueRecord_SetParam(recordA, JOIN_AVENUE_PARAM_SLOT, slotB);
                JoinAvenueRecord_SetParam(recordA, JOIN_AVENUE_PARAM_ROW, rowB);
                JoinAvenueRecord_SetParam(recordA, JOIN_AVENUE_PARAM_SHOP_KIND, shopKindB);
                JoinAvenueRecord_SetParam(recordB, JOIN_AVENUE_PARAM_SLOT, slotA);
                JoinAvenueRecord_SetParam(recordB, JOIN_AVENUE_PARAM_ROW, rowA);
                JoinAvenueRecord_SetParam(recordB, JOIN_AVENUE_PARAM_SHOP_KIND, shopKindA);
                MI_CpuCopy8(recordA, record, sizeof(record));
                MI_CpuCopy8(recordB, recordA, sizeof(record));
                MI_CpuCopy8(record, recordB, sizeof(record));
                tmp = work->order[i];
                work->order[i] = work->order[work->entries[i].id];
                work->order[work->entries[i].id] = tmp;
                tmp = work->entries[work->entries[i].id].id;
                work->entries[work->entries[i].id].id = work->entries[i].id;
                work->entries[i].id = tmp;
            }
        }
    }
}

// Puts the people in the new order, keeping fields 0 and 1 in their places. The list runs from the last person
static void JoinAvenueShop_ApplyPersonOrder(JoinAvenueShopWork *work, u8 mode, u8 subMode) {
    int pass;
    int i;
    u16 tmp;
    u8 person[0xc4];

    if (!work->moved) {
        return;
    }
    for (pass = 0; pass < work->entryCount; pass++) {
        for (i = 0; i < work->entryCount; i++) {
            int j = work->entryCount - 1 - work->entries[i].id;

            if (i != j) {
                u16 otherId = JoinAvenueShop_GetEntry(work, j)->id;
                JoinAvenuePerson *personA = JoinAvenueOccupants_GetPerson(work->occupants, work->entries[i].id);
                u32 rowA = joinAveTextHandler(personA, JOIN_AVENUE_PARAM_ROW, NULL);
                u16 slotA = joinAveTextHandler(personA, JOIN_AVENUE_PARAM_SLOT, NULL);
                JoinAvenuePerson *personB = JoinAvenueOccupants_GetPerson(work->occupants, otherId);
                u32 rowB = joinAveTextHandler(personB, JOIN_AVENUE_PARAM_ROW, NULL);
                u16 slotB = joinAveTextHandler(personB, JOIN_AVENUE_PARAM_SLOT, NULL);

                JoinAvenuePerson_SetParam(personA, JOIN_AVENUE_PARAM_SLOT, slotB);
                JoinAvenuePerson_SetParam(personA, JOIN_AVENUE_PARAM_ROW, rowB);
                JoinAvenuePerson_SetParam(personB, JOIN_AVENUE_PARAM_SLOT, slotA);
                JoinAvenuePerson_SetParam(personB, JOIN_AVENUE_PARAM_ROW, rowA);
                MI_CpuCopy8(personA, person, sizeof(person));
                MI_CpuCopy8(personB, personA, sizeof(person));
                MI_CpuCopy8(person, personB, sizeof(person));
                tmp = work->order[i];
                work->order[i] = work->order[j];
                work->order[j] = tmp;
                tmp = work->entries[j].id;
                work->entries[j].id = work->entries[i].id;
                work->entries[i].id = tmp;
            }
        }
    }
}

static u8 JoinAvenueShop_GetTextureIndex(u32 index) {
    return FIELD_BILLBOARD_ANIM_SETS[index].animations[1]->face;
}

static void JoinAvenueShop_GetModelTexture(ArcTool *handle, u16 objCode, u8 *texture, u16 *fileId) {
    FieldActorConfig record;
    u32 offset = GetIndexOfObjID(objCode) * sizeof(FieldActorConfig) + 4;

    GFL_ArcToolReadRange(handle, 0, offset, sizeof(record), &record);
    *texture = JoinAvenueShop_GetTextureIndex(record.spriteControllerType);
    *fileId = record.rscIndices.resource1;
}

// A price with the avenue's discount, which grows with its rank up to 39 and is 40% from rank 40, 75% more with
// JoinAvenueSystem_GetMaxLevelWeek, and rounded to 10
static u32 JoinAvenueShop_GetDiscountedPrice(JoinAvenueShopWork *work, u32 price) {
    fx32 rate;
    u32 rank;
    u32 discount;

    if (JoinAvenueSystem_GetMaxLevelWeek(work->sys)) {
        rate = FX32_CONST(1.75);
    } else {
        rate = FX32_ONE;
    }
    rank = JoinAvenue_GetParam(work->info, JOIN_AVENUE_INFO_RANK, 0);
    if (rank > 40) {
        rank = 40;
    }
    if (rank != 0 && rank < 40) {
        rank--;
    } else {
        rank = 40;
    }
    discount = price * rank / 100;
    price -= FX_Whole(FX_Mul(FX32_CONST(discount), rate));
    discount = price % 10;
    if (discount != 0) {
        if (discount >= 5) {
            price += 10 - discount;
        } else {
            price -= discount;
        }
    }
    return price;
}

// Points the camera at the shop, from the side of the avenue the player is on or the person's side
static void JoinAvenueShop_SetCamera(JoinAvenueShopCommand *shop, Field *field, u16 cameraMode) {
    FieldCamera *camera = Field_GetCameraSystem(field);
    int cameraIndex = 0;
    VecFx32 target;

    shop->useBoundary = FieldCamera_IsUseBoundaryEnable(camera);
    FieldCamera_SetUseBoundaryEnable(camera, FALSE);
    FieldCamera_ClearBind(camera);
    switch (cameraMode) {
    case JOIN_AVENUE_SHOP_CAMERA_SHOP_SIDE: {
        JoinAvenuePerson *person = JoinAvenuePerson_GetJoinAvenuePerson(shop->work.person);

        for (cameraIndex = 0; cameraIndex < 8; cameraIndex++) {
            if (JoinAvenueOccupants_GetPerson(shop->work.occupants, cameraIndex) == person) {
                break;
            }
        }
        if (cameraIndex % 2) {
            cameraIndex = 2;
        } else {
            cameraIndex = 3;
        }
        break;
    }
    case JOIN_AVENUE_SHOP_CAMERA_PLAYER_AREA:
    default: {
        FieldPlayer *player = Field_GetPlayer(field);
        u32 dir = FieldPlayer_GetFaceDirection(player);
        s16 x;
        s16 y;
        s16 z;
        u32 i;

        GetPlayerGPositionPlusDirection(player, dir, &x, &y, &z);
        for (i = 0; i < NELEMS(sAreas); i++) {
            if (sAreas[i].xMin <= x && x < sAreas[i].xMax && sAreas[i].zMin <= z && z < sAreas[i].zMax) {
                cameraIndex = sAreas[i].camera;
                break;
            }
        }
        break;
    }
    case JOIN_AVENUE_SHOP_CAMERA_FIXED:
        cameraIndex = 1;
        break;
    }
    FieldCamera_CoordsSetYaw(camera, sCameras[cameraIndex].yaw);
    FieldCamera_CoordsGetTarget(camera, &target);
    target.x += sCameras[cameraIndex].dx;
    target.z += sCameras[cameraIndex].dz;
    FieldCamera_CoordsSetTarget(camera, &target);
}

static BOOL JoinAvenueShop_FadeIn(JoinAvenueShopCommand *shop, Field *field, int *seq) {
    switch (*seq) {
    case JOIN_AVENUE_SHOP_FADE_IN_BLACKEN:
        GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 0, 16, 1);
        (*seq)++;
        break;
    case JOIN_AVENUE_SHOP_FADE_IN_WAIT_BLACK:
        if (!GFL_FadeIsRunning()) {
            (*seq)++;
        }
        break;
    case JOIN_AVENUE_SHOP_FADE_IN_POSITION:
        JoinAvenueShop_SetCamera(shop, field, shop->work.cameraMode);
        JoinAvenueSystem_HideOverlappingActors(shop->work.people, shop->work.npc, field, shop->work.person,
                                               JOIN_AVENUE_HIDE_WALKERS);
        (*seq)++;
        break;
    case JOIN_AVENUE_SHOP_FADE_IN_CREATE:
        JoinAvenueShop_Create(shop);
        (*seq)++;
        break;
    case JOIN_AVENUE_SHOP_FADE_IN_WAIT_LIST:
        if (JoinAvenueShop_ShowList(shop)) {
            (*seq)++;
        }
        break;
    case JOIN_AVENUE_SHOP_FADE_IN_REVEAL:
        GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 0, 1);
        (*seq)++;
        break;
    case JOIN_AVENUE_SHOP_FADE_IN_WAIT_REVEAL:
        if (!GFL_FadeIsRunning()) {
            *seq = JOIN_AVENUE_SHOP_FADE_IN_BLACKEN;
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static BOOL JoinAvenueShop_FadeOut(JoinAvenueShopCommand *shop, Field *field, int *seq) {
    FieldCamera *camera = Field_GetCameraSystem(field);

    switch (*seq) {
    case JOIN_AVENUE_SHOP_FADE_OUT_BLACKEN:
        GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 0, 16, 1);
        (*seq)++;
        break;
    case JOIN_AVENUE_SHOP_FADE_OUT_WAIT_BLACK:
        if (!GFL_FadeIsRunning()) {
            (*seq)++;
        }
        break;
    case JOIN_AVENUE_SHOP_FADE_OUT_RESTORE:
        JoinAvenuePeople_ApplyVisibility(shop->work.people);
        JoinAvenueNPC_SetVisible(shop->work.npc, 1);
        JoinAvenueShop_Destroy(shop);
        FieldCamera_LoadDefaults(camera);
        FieldCamera_ResetBind(camera);
        FieldCamera_SetUseBoundaryEnable(camera, shop->useBoundary);
        GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 0, 1);
        (*seq)++;
        break;
    case JOIN_AVENUE_SHOP_FADE_OUT_WAIT_REVEAL:
        if (!GFL_FadeIsRunning()) {
            *seq = JOIN_AVENUE_SHOP_FADE_OUT_BLACKEN;
            return TRUE;
        }
        break;
    }
    return FALSE;
}
