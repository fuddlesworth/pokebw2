// The ROM names this file mystery.c.
#include "types.h"
#include "app/mystery_gift/mystery_gift.h"
#include "app/mystery_gift/mystery_gift_data.h"
#include "app/mystery_gift/mystery_gift_mystery_album.h"
#include "app/mystery_gift/mystery_gift_mystery_check.h"
#include "app/mystery_gift/mystery_gift_mystery_graphic.h"
#include "app/mystery_gift/mystery_gift_mystery_net.h"
#include "app/mystery_gift/mystery_gift_mystery_util.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "constants/script_text_banks.h"
#include "constants/sound.h"
#include "constants/species.h"
#include "constants/text_banks.h"
#include "constants/version.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/g3d/g3d_particle.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/gfl_random.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_fade.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/save/save_backup_system.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nitro/os.h"
#include "nitro/rtc.h"
#include "pml/pml_item.h"
#include "pml/pml_pokemon_graphic.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_species_names.h"
#include "system/game/game_data.h"
#include "system/game/game_dsi.h"
#include "system/game/game_version.h"
#include "system/player/player_my_status.h"
#include "system/player/player_mystery_data.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_bmp_oam.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"
#include "wifi/login/login.h"

enum {
    TOP_CHOICE_RECEIVE = 0,
    TOP_CHOICE_ALBUM = 1,
    TOP_CHOICE_INFO = 2,
    TOP_CHOICE_QUIT = 3,
    TOP_CHOICE_COUNT = 4,
};

enum {
    RECEIVE_CHOICE_WIRELESS = 0,
    RECEIVE_CHOICE_WIFI = 1,
    RECEIVE_CHOICE_INFRARED = 2,
    RECEIVE_CHOICE_BACK = 3,
    RECEIVE_CHOICE_COUNT = 4,
};

enum {
    ABOUT_CHOICE_GIFT = 0,
    ABOUT_CHOICE_ALBUM = 1,
    ABOUT_CHOICE_FULL_ALBUM = 2,
    ABOUT_CHOICE_BACK = 3,
    ABOUT_CHOICE_COUNT = 4,
};

enum {
    RECEIVED_CHOICE_CARD = 0,
    RECEIVED_CHOICE_COUNT = 1,
};

enum {
    FADE_IN_STATE_START = 0,
    FADE_IN_STATE_WAIT = 1,
    FADE_IN_STATE_FINISH = 2,
};

enum {
    FADE_OUT_STATE_START = 0,
    FADE_OUT_STATE_WAIT = 1,
    FADE_OUT_STATE_FINISH = 2,
};

enum {
    TOP_STATE_SHOW_MENU = 0,
    TOP_STATE_WAIT_MENU = 1,
    TOP_STATE_SHOW_RECEIVE_PROMPT = 2,
    TOP_STATE_OPEN_RECEIVE_CONFIRM = 3,
    TOP_STATE_WAIT_RECEIVE_CONFIRM = 4,
    TOP_STATE_START_WIRELESS = 5,
    TOP_STATE_WAIT_WIRELESS = 6,
    TOP_STATE_SHOW_METHOD_MENU = 7,
    TOP_STATE_WAIT_METHOD_MENU = 8,
    TOP_STATE_SHOW_METHOD_PROMPT = 9,
    TOP_STATE_OPEN_METHOD_CONFIRM = 10,
    TOP_STATE_WAIT_METHOD_CONFIRM = 11,
    TOP_STATE_STOP_WIRELESS = 12,
    TOP_STATE_WAIT_WIRELESS_STOP = 13,
    TOP_STATE_STOP_CANCELLED_WIRELESS = 14,
    TOP_STATE_WAIT_CANCELLED_STOP = 15,
    TOP_STATE_SHOW_FULL_PROMPT = 16,
    TOP_STATE_OPEN_FULL_CONFIRM = 17,
    TOP_STATE_WAIT_FULL_CONFIRM = 18,
    TOP_STATE_WAIT_MESSAGE = 19,
};

// 1 is unused
enum {
    ABOUT_STATE_SHOW_MENU = 0,
    ABOUT_STATE_WAIT_MENU = 2,
    ABOUT_STATE_WAIT_MESSAGE = 3,
};

enum {
    RECEIVE_STATE_START = 0,
    RECEIVE_STATE_WAIT_DATA = 1,
    RECEIVE_STATE_SHOW_STOPPING = 2,
    RECEIVE_STATE_WAIT_STOPPING = 3,
    RECEIVE_STATE_RETURN_TOP = 4,
    RECEIVE_STATE_SHOW_CARD = 5,
    RECEIVE_STATE_WAIT_CARD = 6,
    RECEIVE_STATE_OPEN_ACCEPT_CONFIRM = 7,
    RECEIVE_STATE_WAIT_ACCEPT_CONFIRM = 8,
    RECEIVE_STATE_OPEN_CANCEL_CONFIRM = 9,
    RECEIVE_STATE_WAIT_CANCEL_CONFIRM = 10,
    RECEIVE_STATE_SHOW_ALREADY_RECEIVED = 11,
    RECEIVE_STATE_SHOW_INVALID = 12,
    RECEIVE_STATE_CLEANUP = 13,
    RECEIVE_STATE_WAIT_MESSAGE = 14,
};

enum {
    RECEIVED_STATE_START_EFFECT = 0,
    RECEIVED_STATE_ENABLE_EFFECT_BG = 1,
    RECEIVED_STATE_WAIT_MESSAGE = 2,
    RECEIVED_STATE_RUN_EFFECT = 3,
    RECEIVED_STATE_START_SAVE = 4,
    RECEIVED_STATE_WAIT_SAVE = 5,
    RECEIVED_STATE_START_FADE_BACK = 6,
    RECEIVED_STATE_RUN_FADE_BACK = 7,
    RECEIVED_STATE_SHOW_SAVED = 8,
    RECEIVED_STATE_WAIT_SAVED = 9,
    RECEIVED_STATE_CLEANUP_EFFECT = 10,
    RECEIVED_STATE_RESTORE_MENU_BG = 11,
    RECEIVED_STATE_CREATE_ALBUM = 12,
    RECEIVED_STATE_OPEN_ALBUM = 13,
    RECEIVED_STATE_WAIT_ALBUM = 14,
    RECEIVED_STATE_WAIT_KEY = 15,
    RECEIVED_STATE_CREATE_KEY_HINT = 16,
    RECEIVED_STATE_WAIT_KEY_HINT = 17,
    RECEIVED_STATE_FINISH = 18,
};

enum {
    ALBUM_SEQUENCE_STATE_FADE_OUT = 0,
    ALBUM_SEQUENCE_STATE_CREATE_VIEW = 1,
    ALBUM_SEQUENCE_STATE_FADE_IN = 2,
    ALBUM_SEQUENCE_STATE_RUN_VIEW = 3,
    ALBUM_SEQUENCE_STATE_FADE_OUT_VIEW = 4,
    ALBUM_SEQUENCE_STATE_RESTORE_MENU = 5,
    ALBUM_SEQUENCE_STATE_FADE_IN_MENU = 6,
    ALBUM_SEQUENCE_STATE_RETURN_TOP = 7,
    ALBUM_SEQUENCE_STATE_WAIT_FADE = 8,
};

enum {
    FULL_ALBUM_SEQUENCE_STATE_FADE_OUT = 0,
    FULL_ALBUM_SEQUENCE_STATE_CREATE_VIEW = 1,
    FULL_ALBUM_SEQUENCE_STATE_FADE_IN = 2,
    FULL_ALBUM_SEQUENCE_STATE_RUN_VIEW = 3,
    FULL_ALBUM_SEQUENCE_STATE_FADE_OUT_VIEW = 4,
    FULL_ALBUM_SEQUENCE_STATE_RESTORE_MENU = 5,
    FULL_ALBUM_SEQUENCE_STATE_FADE_IN_MENU = 6,
    FULL_ALBUM_SEQUENCE_STATE_RESUME_RECEIVE = 7,
    FULL_ALBUM_SEQUENCE_STATE_WAIT_FADE = 8,
};

enum {
    WIFI_LOGIN_STATE_FADE_OUT = 0,
    WIFI_LOGIN_STATE_WAIT_FADE_OUT = 1,
    WIFI_LOGIN_STATE_FREE_GRAPHICS = 2,
    WIFI_LOGIN_STATE_QUEUE_LOGIN = 3,
    WIFI_LOGIN_STATE_RESUME = 4,
    WIFI_LOGIN_STATE_CREATE_GRAPHICS = 5,
    WIFI_LOGIN_STATE_FADE_IN = 6,
    WIFI_LOGIN_STATE_WAIT_FADE_IN = 7,
    WIFI_LOGIN_STATE_CHECK_RESULT = 8,
};

enum {
    WIRELESS_OFF_STATE_SHOW_MESSAGE = 0,
    WIRELESS_OFF_STATE_WAIT_MESSAGE = 1,
};

enum {
    MYSTERY_BG_MENU = 0,
    MYSTERY_BG_CARD_TEXT = 1,
    MYSTERY_BG_EFFECT = 2,
};

enum {
    MYSTERY_SCROLL_SLOW = 0,
    MYSTERY_SCROLL_FAST = 1,
};

enum {
    MYSTERY_EFFECT_FALL = 0,
    MYSTERY_EFFECT_FADE_BACK = 1,
};

enum {
    FALL_STATE_LOAD_BG = 0,
    FALL_STATE_SHOW_BG = 1,
    FALL_STATE_FADE_BG = 2,
    FALL_STATE_WAIT_FALL = 3,
    FALL_STATE_FALL_ICON = 4,
    FALL_STATE_WAIT_END = 5,
    FALL_STATE_END = 6,
};

enum {
    SPECIAL_FALL_STATE_LOAD_PARTICLES = 0,
    SPECIAL_FALL_STATE_SHOW_BG = 1,
    SPECIAL_FALL_STATE_FADE_BG = 2,
    SPECIAL_FALL_STATE_START_PARTICLES = 3,
    SPECIAL_FALL_STATE_SHOW_ICON = 4,
    SPECIAL_FALL_STATE_FADE_ICON = 5,
    SPECIAL_FALL_STATE_WAIT_PARTICLES = 6,
    SPECIAL_FALL_STATE_WAIT_ICON = 7,
    SPECIAL_FALL_STATE_WAIT_PALETTE = 8,
    SPECIAL_FALL_STATE_FADE_PALETTE = 9,
    SPECIAL_FALL_STATE_WAIT_END = 10,
    SPECIAL_FALL_STATE_END = 11,
};

enum {
    FADE_BACK_STATE_START = 0,
    FADE_BACK_STATE_FADE = 1,
    FADE_BACK_STATE_END = 2,
};

// Mystery Gift, from the start menu: receiving gifts by wireless, infrared or Wi-Fi, the effect of a received gift
// and the album of cards. Our names; swan has none for this overlay

// The menus of Mystery_CreateList
enum {
    LIST_TOP,
    LIST_RECEIVE,
    LIST_RECEIVED,
    LIST_ABOUT,
};

// How a gift is received, from the receive menu
enum {
    RECEIVE_WIRELESS,
    RECEIVE_WIFI,
    RECEIVE_INFRARED,
};

// The BGs' graphics: the main screens', the window of a received card's text, and the effect's
typedef struct {
    HeapID heapId;
} MysteryBg;

// The falling stars on both screens, the menu's cursor and the hint of the receive effect, and the colors the
// cursor's palette cycles through
typedef struct {
    u32 palette;
    u32 chars;
    u32 cellAnims;
    // The cursor, the stars, then the hint
    CellActor *actors[35];
    u16 paletteFrame;
    u16 colors[16];
    u16 toColors[16];
    u16 fromColors[16];
} MysteryActors;

#define STAR_COUNT 32
enum {
    ACTOR_CURSOR,
    ACTOR_STARS,
    ACTOR_HINT = 34,
};

// The particles of a special gift's effect
typedef struct {
    ParticleSystem *sys;
    u32 unk4;
    void *work;
    BOOL active;
} MysteryParticle;

typedef struct MysteryBgScroll MysteryBgScroll;

// Scrolls the BGs behind the menus and moves the stars with them
struct MysteryBgScroll {
    BOOL active;
    BOOL enabled;
    u16 frame;
    fx32 pos;
    fx32 speed;
    // The speed when it last changed, which the speed eases from
    fx32 startSpeed;
    fx32 starY[STAR_COUNT];
    fx32 starSpeed[STAR_COUNT];
    MysteryActors *actors;
    void (*func)(MysteryBgScroll *scroll);
    u32 unk120;
    HeapID heapId;
};

typedef struct MysteryEffect MysteryEffect;

// The effect of a received gift: its Pokémon, item or other icon falls from the top screen, and the album opens
struct MysteryEffect {
    HeapID heapId;
    CellActor *actor;
    BOOL done;
    u32 palette;
    u32 chars;
    u32 cellAnims;
    u32 frame;
    u32 subFrame;
    u32 state;
    MysteryBg *bg;
    MysteryBgScroll *scroll;
    void (*func)(MysteryEffect *effect);
    u16 blend;
    u16 bgFadeColors[16];
    u16 subFadeColors[16];
    // The palette of the gift's kind, and the normal one
    u16 kindColors[16];
    u16 baseColors[16];
    u16 objFadeColors[16];
    u16 whiteColors[16];
    u16 objColors[16];
    const MysteryGiftRecvData *recv;
    MysteryParticle particle;
    // Where the icon stops, from the bottom of the Pokémon's sprite
    s16 height;
    s16 offsetX;
};

// "Press A" shown as an OAM text over the album
typedef struct {
    BmpOamSystem *bmpOam;
    MysteryOamText *text;
    const MysteryActors *actors;
} MysteryOamMessage;

typedef struct {
    MysteryAlbum *album;
    MysteryCardResource *cardResource;
    MysteryCardView *cardView;
    MysteryEffect effect;
    MysteryBgScroll scroll;
    MysteryYesNumber *yesNumber;
    MysteryOamMessage oamMessage;
    MysteryList *list;
    u32 listCursors[4];
    MysteryMessageWindow *messageWindow;
    MysteryTextWindow *unk288;
    MysteryTextWindow *cardWindow;
    MysterySequence *seq;
    MysteryActors actors;
    MysteryBg bg;
    MysteryGraphic *graphic;
    Font *font;
    PrintQueue *queue;
    MessageData *scriptMessageData;
    MessageData *messageData;
    WordSet *wordSet;
    u32 receiveMode;
    MysteryNet *net;
    void *param;
    GameData *gameData;
    MysteryGiftSave *giftSave;
    WifiLoginParam *loginParam;
    u32 wait;
    // Set when the album was full and has a free slot again, to go on with receiving
    BOOL resumeReceive;
    MysteryGiftRecvData recv;
} MysteryWork;

static BOOL MysteryProc_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL MysteryProc_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL MysteryProc_Main(GameProc *proc, u32 *state, void *param, void *work);
static void MysteryBg_Init(MysteryBg *bg, HeapID heapId);
static void MysteryBg_Exit(MysteryBg *bg);
static void MysteryBg_Load(MysteryBg *bg, u32 mode);
static void MysteryActors_Init(MysteryActors *actors, CellActorUnit *unit, HeapID heapId);
static void MysteryActors_Exit(MysteryActors *actors);
static CellActor *MysteryActors_GetActor(const MysteryActors *actors, u32 index);
static void MysteryActors_LoadPalette(MysteryActors *actors, HeapID heapId);
static void MysteryActors_Update(MysteryActors *actors);
static void MysteryActors_ResetPaletteAnim(MysteryActors *actors);
static void MysteryParticle_Init(MysteryParticle *particle, HeapID heapId);
static void MysteryParticle_Exit(MysteryParticle *particle);
static void MysteryParticle_Load(MysteryParticle *particle, u32 arcId, u32 fileId, HeapID heapId);
static void MysteryParticle_Emit(MysteryParticle *particle, int emitter);
static BOOL MysteryParticle_IsActive(MysteryParticle *particle);
static void MysterySequence_Start(MysterySequence *seq, u32 *state, void *work);
static void MysterySequence_FadeIn(MysterySequence *seq, u32 *state, void *work);
static void MysterySequence_FadeOut(MysterySequence *seq, u32 *state, void *work);
static void MysterySequence_Top(MysterySequence *seq, u32 *state, void *work);
static void MysterySequence_About(MysterySequence *seq, u32 *state, void *work);
static void MysterySequence_Receive(MysterySequence *seq, u32 *state, void *work);
static void MysterySequence_Received(MysterySequence *seq, u32 *state, void *work);
static void MysterySequence_Album(MysterySequence *seq, u32 *state, void *work);
static void MysterySequence_AlbumFull(MysterySequence *seq, u32 *state, void *work);
static void MysterySequence_WifiLogin(MysterySequence *seq, u32 *state, void *work);
static void MysterySequence_Exit(MysterySequence *seq, u32 *state, void *work);
static void MysterySequence_WirelessOff(MysterySequence *seq, u32 *state, void *work);
static void Mystery_CreateYesNumber(MysteryWork *work, u32 unused, HeapID heapId);
static void Mystery_DeleteYesNumber(MysteryWork *work);
static void Mystery_CreateList(MysteryWork *work, u32 type, HeapID heapId);
static void Mystery_DeleteList(MysteryWork *work);
static u32 Mystery_UpdateList(MysteryWork *work);
static void Mystery_OnListMove(void *work);
static void Mystery_CreateCardWindow(MysteryWork *work, HeapID heapId);
static void Mystery_DeleteCardWindow(MysteryWork *work);
static void MysteryEffect_Init(MysteryEffect *effect, CellActorUnit *unit, const MysteryGiftRecvData *recv,
                               GameData *gameData, MysteryActors *actors, MysteryBg *bg, MysteryBgScroll *scroll,
                               HeapID heapId);
static void MysteryEffect_Start(MysteryEffect *effect, u32 mode);
static void MysteryEffect_Exit(MysteryEffect *effect);
static void MysteryEffect_Main(MysteryEffect *effect);
static BOOL MysteryEffect_IsEnd(MysteryEffect *effect);
static void MysteryEffect_Fall(MysteryEffect *effect);
static void MysteryEffect_FallSpecial(MysteryEffect *effect);
static void MysteryEffect_FadeBack(MysteryEffect *effect);
static void MysteryBgScroll_Init(MysteryBgScroll *scroll, MysteryActors *actors, HeapID heapId);
static void MysteryBgScroll_Exit(MysteryBgScroll *scroll);
static void MysteryBgScroll_Main(MysteryBgScroll *scroll);
static void MysteryBgScroll_SetSpeed(MysteryBgScroll *scroll, u32 mode);
static void MysteryBgScroll_SetEnabled(MysteryBgScroll *scroll, BOOL enabled);
static void MysteryBgScroll_Slow(MysteryBgScroll *scroll);
static void MysteryBgScroll_Fast(MysteryBgScroll *scroll);
static void MysteryOamMessage_Init(MysteryOamMessage *msg, const MysteryActors *actors, CellActorUnit *unit,
                                   PrintQueue *queue, MessageData *messageData, u32 messageId, Font *font,
                                   HeapID heapId);
static void MysteryOamMessage_Exit(MysteryOamMessage *msg);
static BOOL MysteryOamMessage_Update(MysteryOamMessage *msg);
static u32 Mystery_GetSpriteBottom(BoxPkm *pkm, HeapID heapId);
static BOOL Mystery_IsRecvDataValid(const MysteryGiftRecvData *recv, u32 errors);

// The BG palettes of the main and of the sub screen. No code loads from it: its reads have constant indices
static const u8 sBgPaletteTypes[2] = { PALTYPE_MAIN_BG, PALTYPE_SUB_BG };

// The palette of the stars and the effect for each kind of gift
static const u16 sKindPalettes[7] = { 0, 1, 2, 6, 6, 3, 0 };

const GameProcFunctions MYSTERY_GIFT_PROC_FUNCTIONS = {
    MysteryProc_Init,
    MysteryProc_Main,
    MysteryProc_Exit,
};

static BOOL MysteryProc_Init(GameProc *proc, u32 *state, void *param, void *data) {
    MysteryWork *work;

    GFL_OvlLoad(OVERLAY_ID(189));
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_MYSTERY, 0xa0000);
    work = GFL_ProcInitSubsystem(proc, sizeof(MysteryWork), HEAPID_MYSTERY);
    MI_CpuFill8(work, 0, sizeof(MysteryWork));
    work->param = param;
    work->gameData = GameData_Create(HEAPID_MYSTERY);
    work->giftSave = mysteryGiftBlock(GameData_GetSaveControl(work->gameData), 1, HEAPID_MYSTERY);
    work->graphic = MysteryGraphic_Create(1, HEAPID_MYSTERY);
    MysteryBg_Init(&work->bg, HEAPID_MYSTERY);
    MysteryActors_Init(&work->actors, MysteryGraphic_GetCellActorUnit(work->graphic), HEAPID_MYSTERY);
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, HEAPID_MYSTERY);
    work->queue = PrintQueue_CreateDefault(HEAPID_MYSTERY);
    work->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_MYSTERY_GIFT, HEAPID_MYSTERY);
    work->scriptMessageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SCRIPT_MESSAGE, SCRIPT_TEXT_GLOBAL_COMMON, HEAPID_MYSTERY);
    work->wordSet = GFL_WordSetSystemCreateDefault(HEAPID_MYSTERY);
    work->seq = MysterySequence_Create(work, MysterySequence_Start, HEAPID_MYSTERY);
    work->messageWindow = MysteryMessageWindow_Create(1, 15, work->queue, work->font, HEAPID_MYSTERY);
    MysteryMessageWindow_DrawFrame(work->messageWindow, 10, 14);
    work->net = MysteryNet_Create(GameData_GetSaveControl(work->gameData), HEAPID_MYSTERY);
    MysteryBgScroll_Init(&work->scroll, &work->actors, HEAPID_MYSTERY);
    MysteryBgScroll_SetSpeed(&work->scroll, MYSTERY_SCROLL_SLOW);
    MysteryBgScroll_SetEnabled(&work->scroll, TRUE);
    GFL_SoundBGMPlay(SEQ_BGM_WIFI_PRESENT, 0xffff);
    return TRUE;
}

static BOOL MysteryProc_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    MysteryWork *work = data;

    MysteryBgScroll_Exit(&work->scroll);
    MysteryNet_Delete(work->net);
    if (work->messageWindow != NULL) {
        MysteryMessageWindow_Delete(work->messageWindow);
    }
    MysterySequence_Delete(work->seq);
    GFL_WordSetSystemFree(work->wordSet);
    GFL_MessageDataFree(work->scriptMessageData);
    GFL_MessageDataFree(work->messageData);
    PrintQueue_Free(work->queue);
    GFL_FontFree(work->font);
    MysteryActors_Exit(&work->actors);
    MysteryBg_Exit(&work->bg);
    MysteryGraphic_Delete(work->graphic);
    MysteryGiftSave_Free(work->giftSave);
    GameData_Free(work->gameData);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_MYSTERY);
    OS_ResetSystem(0);
    GFL_OvlUnload(OVERLAY_ID(189));
    GFL_SoundBGMStopImmediate();
    return TRUE;
}

static BOOL MysteryProc_Main(GameProc *proc, u32 *state, void *param, void *data) {
    MysteryWork *work = data;

    MysteryNet_Main(work->net);
    MysterySequence_Main(work->seq);
    if (work->graphic != NULL) {
        MysteryGraphic_Update(work->graphic);
        MysteryGraphic_BeginFrame3D(work->graphic);
        MysteryGraphic_EndFrame3D(work->graphic);
    }
    MysteryBgScroll_Main(&work->scroll);
    PrintQueue_Main(work->queue);
    if (work->messageWindow != NULL) {
        MysteryMessageWindow_Update(work->messageWindow);
    }
    if (work->cardWindow != NULL) {
        MysteryTextWindow_Update(work->cardWindow);
    }
    if (work->unk288 != NULL) {
        MysteryTextWindow_Update(work->unk288);
    }
    if (work->list != NULL) {
        MysteryList_UpdatePrint(work->list);
    }
    if (MysterySequence_IsEnd(work->seq)) {
        return TRUE;
    }
    return FALSE;
}

static void MysteryBg_Init(MysteryBg *bg, HeapID heapId) {
    MI_CpuFill8(bg, 0, sizeof(MysteryBg));
    bg->heapId = heapId;
    MysteryBg_Load(bg, MYSTERY_BG_MENU);
    GFL_BGSystemSetBGEnabled(6, TRUE);
}

static void MysteryBg_Exit(MysteryBg *bg) {
}

static void MysteryBg_Load(MysteryBg *bg, u32 mode) {
    HeapID heapId = HEAPID_TAIL(bg->heapId);
    ArcTool *arc;

    switch (mode) {
    case MYSTERY_BG_MENU:
        arc = GFL_ArcSystemCreateFileHandle(ARCID_MYSTERY, heapId);
        GFL_G2DIOLoadArcNCLRDefault(arc, 6, sBgPaletteTypes[0], 0, 0, heapId);
        GFL_G2DIOLoadArcNCLRDefault(arc, 6, sBgPaletteTypes[1], 0, 0x80, heapId);
        GFL_G2DIOLoadArcNCLRDefault(arc, 7, sBgPaletteTypes[1], 0x20, 0x20, heapId);
        GFL_BGSystemLoadArcNCGRStatic(arc, 15, 3, 0, 0, FALSE, heapId);
        GFL_BGSystemLoadArcNCGRStatic(arc, 15, 7, 0, 0, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(arc, 31, 3, 0, 0, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(arc, 31, 7, 0, 0, FALSE, heapId);
        GFL_ArcToolFree(arc);
        arc = GFL_ArcSystemCreateFileHandle(ARCID_FONT, heapId);
        GFL_G2DIOLoadArcNCLRDefault(arc, 5, sBgPaletteTypes[0], 15 * 0x20, 0x20, heapId);
        GFL_G2DIOLoadArcNCLRDefault(arc, 5, sBgPaletteTypes[1], 15 * 0x20, 0x20, heapId);
        GFL_ArcToolFree(arc);
        LoadSystemMessageBox(1, 10, 14, 0, heapId);
        LoadSystemMessageBox(0, 1, 13, 0, heapId);
        GFL_BGSystemClearCharCore(1, 0x20, 0, heapId);
        GFL_BGSystemClearCharCore(0, 0x20, 0, heapId);
        break;
    case MYSTERY_BG_CARD_TEXT:
        arc = GFL_ArcSystemCreateFileHandle(ARCID_MYSTERY, heapId);
        GFL_G2DIOLoadArcNCLRDefault(arc, 6, sBgPaletteTypes[1], 0, 0xc0, heapId);
        GFL_BGSystemLoadArcNCGRStatic(arc, 15, 6, 0, 0, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(arc, 21, 6, 0, 0, FALSE, heapId);
        GFL_ArcToolFree(arc);
        break;
    case MYSTERY_BG_EFFECT:
        arc = GFL_ArcSystemCreateFileHandle(ARCID_MYSTERY, heapId);
        GFL_BGSystemLoadArcNCGRStatic(arc, 11, 2, 0, 0, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(arc, 28, 2, 0, 0, FALSE, heapId);
        GFL_ArcToolFree(arc);
        break;
    }
}

static void MysteryActors_Init(MysteryActors *actors, CellActorUnit *unit, HeapID heapId) {
    ArcTool *arc;
    NNSG2dPaletteData *palette;
    void *buffer;
    u16 *colors;
    CellActorSetup setup;
    int i;

    arc = GFL_ArcSystemCreateFileHandle(ARCID_MYSTERY, heapId);
    actors->palette = CellActorSystem_LoadPltt(arc, 8, CELL_ACTOR_VRAM_BOTH, 0, heapId);
    actors->cellAnims = CellActorSystem_LoadCellAnims(arc, 34, 37, heapId);
    actors->chars = CellActorSystem_LoadChars(arc, 16, FALSE, CELL_ACTOR_VRAM_BOTH, heapId);
    buffer = GFL_G2DIOReadNCLRArc(arc, 8, &palette, heapId);
    colors = palette->pRawData;
    MI_CpuCopy8(colors, actors->fromColors, sizeof(actors->fromColors));
    colors += 16;
    MI_CpuCopy8(colors, actors->toColors, sizeof(actors->toColors));
    GFL_HeapFree(buffer);
    GFL_ArcToolFree(arc);
    MI_CpuFill8(&setup, 0, sizeof(setup));
    actors->actors[ACTOR_CURSOR] =
        CellActor_Create(unit, actors->chars, actors->palette, actors->cellAnims, &setup, 0, heapId);
    CellActor_SetVisible(actors->actors[ACTOR_CURSOR], FALSE);
    for (i = 0; i < STAR_COUNT; i++) {
        setup.x = GFL_RandomLCAlt(256);
        setup.y = GFL_RandomLCAlt(256) - 272;
        setup.bgPriority = 3;
        setup.sequence = GFL_RandomLCAlt(6) + 3;
        actors->actors[ACTOR_STARS + i] =
            CellActor_Create(unit, actors->chars, actors->palette, actors->cellAnims, &setup, 0, heapId);
        CellActor_SetVisible(actors->actors[ACTOR_STARS + i], FALSE);
    }
    setup.x = 128;
    setup.y = 177;
    setup.bgPriority = 0;
    setup.priority = 1;
    setup.sequence = 9;
    actors->actors[ACTOR_HINT] =
        CellActor_Create(unit, actors->chars, actors->palette, actors->cellAnims, &setup, 0, heapId);
    CellActor_SetVisible(actors->actors[ACTOR_HINT], FALSE);
}

static void MysteryActors_Exit(MysteryActors *actors) {
    int i;

    for (i = 0; i < 35; i++) {
        if (actors->actors[i] != NULL) {
            CellActor_Delete(actors->actors[i]);
        }
    }
    CellActorSystem_FreePltt(actors->palette);
    CellActorSystem_FreeChars(actors->chars);
    CellActorSystem_FreeCellAnims(actors->cellAnims);
}

static CellActor *MysteryActors_GetActor(const MysteryActors *actors, u32 index) {
    return actors->actors[index];
}

static void MysteryActors_LoadPalette(MysteryActors *actors, HeapID heapId) {
    NNSG2dPaletteData *palette;
    void *buffer = GFL_G2DIOReadNCLR(ARCID_MYSTERY, 8, &palette, heapId);

    CellActorSystem_ReplacePlttData(actors->palette, palette, 7);
    GFL_HeapFree(buffer);
}

static void MysteryActors_Update(MysteryActors *actors) {
    int i;

    if (actors->paletteFrame + 0x400 >= 0x10000) {
        actors->paletteFrame = actors->paletteFrame + 0x400 - 0x10000;
    } else {
        actors->paletteFrame += 0x400;
    }
    for (i = 0; i < 5; i++) {
        MysteryPalette_BlendOne(14, &actors->colors[i], actors->paletteFrame, 0, i, actors->toColors[i],
                                actors->fromColors[i]);
    }
}

static void MysteryActors_ResetPaletteAnim(MysteryActors *actors) {
    actors->paletteFrame = 0;
}

static void MysteryParticle_Init(MysteryParticle *particle, HeapID heapId) {
    MI_CpuFill8(particle, 0, sizeof(MysteryParticle));
    particle->active = TRUE;
    particle->work = GFL_HeapAllocate(heapId, 0x4800, FALSE, "mystery.c", 1154);
    particle->sys = Particle_CreateSystem(particle->work, 0x4800, TRUE, heapId);
}

static void MysteryParticle_Exit(MysteryParticle *particle) {
    GFL_HeapFree(particle->work);
    MI_CpuFill8(particle, 0, sizeof(MysteryParticle));
}

static void MysteryParticle_Load(MysteryParticle *particle, u32 arcId, u32 fileId, HeapID heapId) {
    Particle_SetResource(particle->sys, Particle_ReadResource(arcId, fileId, heapId), TRUE, NULL);
}

static void MysteryParticle_Emit(MysteryParticle *particle, int emitter) {
    Particle_CreateEmitterWithCallback(particle->sys, emitter, NULL, particle);
}

static BOOL MysteryParticle_IsActive(MysteryParticle *particle) {
    return particle->active;
}

static void MysterySequence_Start(MysterySequence *seq, u32 *state, void *data) {
    MysteryWork *work = data;

    MysteryMessageWindow_Print(work->messageWindow, work->messageData, 0, MYSTERY_PRINT_QUEUE);
    Mystery_CreateList(work, LIST_TOP, HEAPID_MYSTERY);
    MysterySequence_SetNext(seq, MysterySequence_FadeIn);
}

static void MysterySequence_FadeIn(MysterySequence *seq, u32 *state, void *data) {
    switch (*state) {
    case FADE_IN_STATE_START:
        GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 0, 0);
        *state = FADE_IN_STATE_WAIT;
        break;
    case FADE_IN_STATE_WAIT:
        if (!GFL_FadeIsRunning()) {
            *state = FADE_IN_STATE_FINISH;
        }
        break;
    case FADE_IN_STATE_FINISH:
        MysterySequence_SetNext(seq, MysterySequence_Top);
        break;
    }
}

static void MysterySequence_FadeOut(MysterySequence *seq, u32 *state, void *data) {
    switch (*state) {
    case FADE_OUT_STATE_START:
        GFL_FadeSet(FADE_ENGINE_A_WHITE | FADE_ENGINE_B_WHITE, 0, 16, 0);
        GFL_SoundBGMFadeOut(8);
        *state = FADE_OUT_STATE_WAIT;
        break;
    case FADE_OUT_STATE_WAIT:
        if (!GFL_FadeIsRunning()) {
            *state = FADE_OUT_STATE_FINISH;
        }
        break;
    case FADE_OUT_STATE_FINISH:
        MysterySequence_SetNext(seq, MysterySequence_Exit);
        break;
    }
}

static void MysterySequence_Top(MysterySequence *seq, u32 *state, void *data) {
    MysteryWork *work = data;
    u32 ret;

    switch (*state) {
    case TOP_STATE_SHOW_MENU:
        if (work->resumeReceive) {
            work->resumeReceive = FALSE;
            *state = TOP_STATE_SHOW_RECEIVE_PROMPT;
            break;
        }
        MysteryMessageWindow_Print(work->messageWindow, work->messageData, 0, MYSTERY_PRINT_QUEUE);
        if (work->list == NULL) {
            Mystery_CreateList(work, LIST_TOP, HEAPID_MYSTERY);
        }
        *state = TOP_STATE_WAIT_MENU;
        break;
    case TOP_STATE_WAIT_MENU:
        ret = Mystery_UpdateList(work);
        if (ret == MYSTERY_MENU_NONE) {
            break;
        }
        if (ret == TOP_CHOICE_RECEIVE) {
            // With the album full, a card can only be thrown away to make room once its gift was picked up
            BOOL noneDelivered = TRUE;
            BOOL full;
            u32 i;

            Mystery_DeleteList(work);
            full = MysteryGiftSave_HasFreeSlot(work->giftSave) == FALSE ? TRUE : FALSE;
            if (full) {
                for (i = 0; i < MysteryGiftSave_GetCardMax(work->giftSave); i++) {
                    if (MysteryGiftSave_IsCardDelivered(work->giftSave, i)) {
                        noneDelivered = FALSE;
                    }
                }
            }
            if (full) {
                if (noneDelivered) {
                    MysteryMessageWindow_Print(work->messageWindow, work->messageData,
                                               MysteryGiftSave_GetKind(work->giftSave) == MG_DATA_OUTSIDE ? 0x43 : 0x3a,
                                               MYSTERY_PRINT_STREAM);
                    MysterySequence_SetReturn(seq, TOP_STATE_SHOW_MENU);
                    *state = TOP_STATE_WAIT_MESSAGE;
                } else {
                    *state = TOP_STATE_SHOW_FULL_PROMPT;
                }
            } else if (!isWirelessEnabled()) {
                MysterySequence_SetNext(seq, MysterySequence_WirelessOff);
            } else {
                *state = TOP_STATE_SHOW_RECEIVE_PROMPT;
            }
        } else if (ret == TOP_CHOICE_ALBUM) {
            Mystery_DeleteList(work);
            MysterySequence_SetNext(seq, MysterySequence_Album);
        } else if (ret == TOP_CHOICE_INFO) {
            Mystery_DeleteList(work);
            MysterySequence_SetNext(seq, MysterySequence_About);
        } else if (ret == TOP_CHOICE_QUIT) {
            MysterySequence_SetNext(seq, MysterySequence_FadeOut);
        }
        break;
    case TOP_STATE_SHOW_RECEIVE_PROMPT:
        MysteryMessageWindow_Print(work->messageWindow, work->messageData, 4, MYSTERY_PRINT_STREAM);
        MysterySequence_SetReturn(seq, TOP_STATE_OPEN_RECEIVE_CONFIRM);
        *state = TOP_STATE_WAIT_MESSAGE;
        break;
    case TOP_STATE_OPEN_RECEIVE_CONFIRM:
        Mystery_CreateYesNumber(work, 0, HEAPID_MYSTERY);
        *state = TOP_STATE_WAIT_RECEIVE_CONFIRM;
        break;
    case TOP_STATE_WAIT_RECEIVE_CONFIRM:
        ret = MysteryYesNo_Update(work->yesNumber);
        if (ret == MYSTERY_MENU_NONE) {
            break;
        }
        Mystery_DeleteYesNumber(work);
        if (ret == MYSTERY_CONFIRM_YES) {
            *state = TOP_STATE_START_WIRELESS;
        } else if (ret == MYSTERY_CONFIRM_NUMBER) {
            *state = TOP_STATE_SHOW_MENU;
        }
        break;
    case TOP_STATE_START_WIRELESS:
        MysteryNet_ChangeState(work->net, MYSTERY_NET_STATE_WIRELESS_START);
        *state = TOP_STATE_WAIT_WIRELESS;
        break;
    case TOP_STATE_WAIT_WIRELESS:
        if (MysteryNet_GetState(work->net) == MYSTERY_NET_STATE_WIRELESS_READY) {
            *state = TOP_STATE_SHOW_METHOD_MENU;
        }
        break;
    case TOP_STATE_SHOW_METHOD_MENU:
        Mystery_DeleteList(work);
        Mystery_CreateList(work, LIST_RECEIVE, HEAPID_MYSTERY);
        MysteryMessageWindow_Print(work->messageWindow, work->messageData, 7, MYSTERY_PRINT_QUEUE);
        *state = TOP_STATE_WAIT_METHOD_MENU;
        break;
    case TOP_STATE_WAIT_METHOD_MENU:
        if (MysteryNet_GetBeaconFlags(work->net) & 0x20) {
            MysteryList_SetItemGrayed(work->list, 0, TRUE);
        } else {
            MysteryList_SetItemGrayed(work->list, 0, FALSE);
        }
        ret = Mystery_UpdateList(work);
        if (ret == MYSTERY_MENU_NONE) {
            break;
        }
        Mystery_DeleteList(work);
        switch (ret) {
        case RECEIVE_CHOICE_WIRELESS:
            work->receiveMode = RECEIVE_WIRELESS;
            *state = TOP_STATE_SHOW_METHOD_PROMPT;
            break;
        case RECEIVE_CHOICE_WIFI:
            work->receiveMode = RECEIVE_WIFI;
            *state = TOP_STATE_STOP_WIRELESS;
            break;
        case RECEIVE_CHOICE_INFRARED:
            work->receiveMode = RECEIVE_INFRARED;
            *state = TOP_STATE_SHOW_METHOD_PROMPT;
            break;
        case RECEIVE_CHOICE_BACK:
            *state = TOP_STATE_STOP_CANCELLED_WIRELESS;
            break;
        }
        break;
    case TOP_STATE_SHOW_METHOD_PROMPT:
        switch (work->receiveMode) {
        case RECEIVE_WIRELESS:
            MysteryMessageWindow_Print(work->messageWindow, work->messageData, 0x11, MYSTERY_PRINT_STREAM);
            MysterySequence_SetReturn(seq, TOP_STATE_OPEN_METHOD_CONFIRM);
            *state = TOP_STATE_WAIT_MESSAGE;
            break;
        case RECEIVE_WIFI:
            break;
        case RECEIVE_INFRARED:
            MysteryMessageWindow_Print(work->messageWindow, work->messageData, 0x17, MYSTERY_PRINT_STREAM);
            MysterySequence_SetReturn(seq, TOP_STATE_OPEN_METHOD_CONFIRM);
            *state = TOP_STATE_WAIT_MESSAGE;
            break;
        }
        break;
    case TOP_STATE_OPEN_METHOD_CONFIRM:
        Mystery_CreateYesNumber(work, 0, HEAPID_MYSTERY);
        *state = TOP_STATE_WAIT_METHOD_CONFIRM;
        break;
    case TOP_STATE_WAIT_METHOD_CONFIRM:
        ret = MysteryYesNo_Update(work->yesNumber);
        if (ret == MYSTERY_MENU_NONE) {
            break;
        }
        Mystery_DeleteYesNumber(work);
        if (ret == MYSTERY_CONFIRM_YES) {
            *state = TOP_STATE_STOP_WIRELESS;
        } else if (ret == MYSTERY_CONFIRM_NUMBER) {
            *state = TOP_STATE_SHOW_METHOD_MENU;
        }
        break;
    case TOP_STATE_STOP_WIRELESS:
        if (MysteryNet_GetState(work->net) == MYSTERY_NET_STATE_WIRELESS_READY) {
            MysteryNet_ChangeState(work->net, MYSTERY_NET_STATE_WIRELESS_END);
            *state = TOP_STATE_WAIT_WIRELESS_STOP;
        }
        break;
    case TOP_STATE_WAIT_WIRELESS_STOP:
        if (MysteryNet_GetState(work->net) == MYSTERY_NET_STATE_IDLE) {
            if (work->receiveMode == RECEIVE_WIFI) {
                MysterySequence_SetNext(seq, MysterySequence_WifiLogin);
            } else {
                MysterySequence_SetNext(seq, MysterySequence_Receive);
            }
        }
        break;
    case TOP_STATE_STOP_CANCELLED_WIRELESS:
        if (MysteryNet_GetState(work->net) == MYSTERY_NET_STATE_WIRELESS_READY) {
            MysteryNet_ChangeState(work->net, MYSTERY_NET_STATE_WIRELESS_END);
            *state = TOP_STATE_WAIT_CANCELLED_STOP;
        } else {
            *state = TOP_STATE_SHOW_MENU;
        }
        break;
    case TOP_STATE_WAIT_CANCELLED_STOP:
        if (MysteryNet_GetState(work->net) == MYSTERY_NET_STATE_IDLE) {
            *state = TOP_STATE_SHOW_MENU;
        }
        break;
    case TOP_STATE_SHOW_FULL_PROMPT:
        MysteryMessageWindow_Print(work->messageWindow, work->messageData, 0x3e, MYSTERY_PRINT_STREAM);
        MysterySequence_SetReturn(seq, TOP_STATE_OPEN_FULL_CONFIRM);
        *state = TOP_STATE_WAIT_MESSAGE;
        break;
    case TOP_STATE_OPEN_FULL_CONFIRM:
        Mystery_CreateYesNumber(work, 0, HEAPID_MYSTERY);
        *state = TOP_STATE_WAIT_FULL_CONFIRM;
        break;
    case TOP_STATE_WAIT_FULL_CONFIRM:
        ret = MysteryYesNo_Update(work->yesNumber);
        if (ret == MYSTERY_MENU_NONE) {
            break;
        }
        Mystery_DeleteYesNumber(work);
        if (ret == MYSTERY_CONFIRM_YES) {
            MysterySequence_SetNext(seq, MysterySequence_AlbumFull);
        } else if (ret == MYSTERY_CONFIRM_NUMBER) {
            *state = TOP_STATE_SHOW_MENU;
        }
        break;
    case TOP_STATE_WAIT_MESSAGE:
        if (MysteryMessageWindow_IsDone(work->messageWindow)) {
            MysterySequence_Return(seq);
        }
        break;
    }
}

static void MysterySequence_About(MysterySequence *seq, u32 *state, void *data) {
    MysteryWork *work = data;
    u32 ret;

    switch (*state) {
    case ABOUT_STATE_SHOW_MENU:
        MysteryMessageWindow_Print(work->messageWindow, work->messageData, 0x2f, MYSTERY_PRINT_QUEUE);
        Mystery_CreateList(work, LIST_ABOUT, HEAPID_MYSTERY);
        *state = ABOUT_STATE_WAIT_MENU;
        break;
    case ABOUT_STATE_WAIT_MENU:
        ret = Mystery_UpdateList(work);
        if (ret == MYSTERY_MENU_NONE) {
            break;
        }
        Mystery_DeleteList(work);
        if (ret == ABOUT_CHOICE_GIFT) {
            MysteryMessageWindow_Print(work->messageWindow, work->messageData, 0x35, MYSTERY_PRINT_STREAM);
            MysterySequence_SetReturn(seq, ABOUT_STATE_SHOW_MENU);
            *state = ABOUT_STATE_WAIT_MESSAGE;
        } else if (ret == ABOUT_CHOICE_ALBUM) {
            MysteryMessageWindow_Print(work->messageWindow, work->messageData, 0x36, MYSTERY_PRINT_STREAM);
            MysterySequence_SetReturn(seq, ABOUT_STATE_SHOW_MENU);
            *state = ABOUT_STATE_WAIT_MESSAGE;
        } else if (ret == ABOUT_CHOICE_FULL_ALBUM) {
            MysteryMessageWindow_Print(work->messageWindow, work->messageData, 0x37, MYSTERY_PRINT_STREAM);
            MysterySequence_SetReturn(seq, ABOUT_STATE_SHOW_MENU);
            *state = ABOUT_STATE_WAIT_MESSAGE;
        } else if (ret == ABOUT_CHOICE_BACK) {
            MysterySequence_SetNext(seq, MysterySequence_Top);
        }
        break;
    case ABOUT_STATE_WAIT_MESSAGE:
        if (MysteryMessageWindow_IsDone(work->messageWindow)) {
            MysterySequence_Return(seq);
        }
        break;
    }
}

static void MysterySequence_Receive(MysterySequence *seq, u32 *state, void *data) {
    MysteryWork *work = data;
    u32 ret;
    BOOL cancel;
    RTCDate date;

    switch (*state) {
    case RECEIVE_STATE_START:
        switch (work->receiveMode) {
        case RECEIVE_WIFI:
            MysteryNet_ChangeState(work->net, MYSTERY_NET_STATE_WIFI);
            break;
        case RECEIVE_WIRELESS:
            MysteryNet_ChangeState(work->net, MYSTERY_NET_STATE_BEACON_START);
            break;
        case RECEIVE_INFRARED:
            MysteryNet_ChangeState(work->net, MYSTERY_NET_STATE_IRC_START);
            break;
        }
        MysteryMessageWindow_Print(work->messageWindow, work->messageData, 0x1a, MYSTERY_PRINT_QUEUE);
        work->wait = 0;
        *state = RECEIVE_STATE_WAIT_DATA;
        break;
    case RECEIVE_STATE_WAIT_DATA:
        if (MysteryNet_GetState(work->net) == MYSTERY_NET_STATE_IDLE) {
            ret = MysteryNet_GetRecvData(work->net, &work->recv, sizeof(work->recv));
            if (ret == MYSTERY_NET_RECV_OK) {
                if (Mystery_IsRecvDataValid(&work->recv, MysteryCheck_CountErrors(&work->recv, work->gameData,
                                                                                  HEAPID_TAIL(HEAPID_MYSTERY)))) {
                    *state = RECEIVE_STATE_SHOW_CARD;
                } else {
                    *state = RECEIVE_STATE_SHOW_INVALID;
                }
            } else if (ret == MYSTERY_NET_RECV_ERROR) {
                *state = RECEIVE_STATE_SHOW_STOPPING;
            }
        }
        switch (MysteryNet_GetError(work->net)) {
        case MYSTERY_NET_ERROR_FATAL:
        case MYSTERY_NET_ERROR_DISCONNECT:
            MysteryNet_ClearError(work->net);
            MysterySequence_SetNext(seq, MysterySequence_Top);
            break;
        }
        if ((GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) || work->wait++ > 7200) {
            cancel = FALSE;
            switch (work->receiveMode) {
            case RECEIVE_WIFI:
                if (MysteryNet_GetState(work->net) == MYSTERY_NET_STATE_WIFI) {
                    MysteryNet_ChangeState(work->net, MYSTERY_NET_STATE_WIFI_CANCEL);
                    cancel = TRUE;
                }
                break;
            case RECEIVE_WIRELESS:
                if (MysteryNet_GetState(work->net) == MYSTERY_NET_STATE_BEACON_WAIT) {
                    MysteryNet_ChangeState(work->net, MYSTERY_NET_STATE_BEACON_END);
                    cancel = TRUE;
                }
                break;
            case RECEIVE_INFRARED:
                if (MysteryNet_GetState(work->net) == MYSTERY_NET_STATE_IRC_WAIT) {
                    MysteryNet_ChangeState(work->net, MYSTERY_NET_STATE_IRC_END);
                    cancel = TRUE;
                }
                break;
            }
            if (cancel) {
                *state = RECEIVE_STATE_SHOW_STOPPING;
                work->wait = 0;
            }
        }
        break;
    case RECEIVE_STATE_SHOW_STOPPING:
        MysteryMessageWindow_Print(work->messageWindow, work->messageData, 0x39, MYSTERY_PRINT_WAIT_ICON);
        MysterySequence_SetReturn(seq, RECEIVE_STATE_WAIT_STOPPING);
        *state = RECEIVE_STATE_WAIT_MESSAGE;
        break;
    case RECEIVE_STATE_WAIT_STOPPING:
        work->wait++;
        if (MysteryNet_GetState(work->net) == MYSTERY_NET_STATE_IDLE && work->wait > 30) {
            work->wait = 0;
            MysteryMessageWindow_Print(work->messageWindow, work->messageData, 0x3c, MYSTERY_PRINT_STREAM);
            MysterySequence_SetReturn(seq, RECEIVE_STATE_RETURN_TOP);
            *state = RECEIVE_STATE_WAIT_MESSAGE;
        }
        break;
    case RECEIVE_STATE_RETURN_TOP:
        MysterySequence_SetNext(seq, MysterySequence_Top);
        break;
    case RECEIVE_STATE_SHOW_CARD:
        Mystery_CreateList(work, LIST_RECEIVED, HEAPID_MYSTERY);
        Mystery_CreateCardWindow(work, HEAPID_MYSTERY);
        MysteryMessageWindow_Print(work->messageWindow, work->messageData, 0x1b, MYSTERY_PRINT_QUEUE);
        *state = RECEIVE_STATE_WAIT_CARD;
        break;
    case RECEIVE_STATE_WAIT_CARD:
        cancel = FALSE;
        ret = Mystery_UpdateList(work);
        if (ret != MYSTERY_MENU_NONE) {
            if (ret == RECEIVED_CHOICE_CARD) {
                MysteryMessageWindow_Print(work->messageWindow, work->messageData, 0x1f, MYSTERY_PRINT_STREAM);
                MysterySequence_SetReturn(seq, RECEIVE_STATE_OPEN_ACCEPT_CONFIRM);
                *state = RECEIVE_STATE_WAIT_MESSAGE;
            } else if (ret == MYSTERY_MENU_CANCEL) {
                cancel = TRUE;
            }
        } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
            cancel = TRUE;
        }
        if (cancel) {
            MysteryMessageWindow_Print(work->messageWindow, work->messageData, 0x1c, MYSTERY_PRINT_STREAM);
            MysterySequence_SetReturn(seq, RECEIVE_STATE_OPEN_CANCEL_CONFIRM);
            *state = RECEIVE_STATE_WAIT_MESSAGE;
        }
        break;
    case RECEIVE_STATE_OPEN_ACCEPT_CONFIRM:
        Mystery_CreateYesNumber(work, 0, HEAPID_MYSTERY);
        *state = RECEIVE_STATE_WAIT_ACCEPT_CONFIRM;
        break;
    case RECEIVE_STATE_WAIT_ACCEPT_CONFIRM:
        ret = MysteryYesNo_Update(work->yesNumber);
        if (ret == MYSTERY_MENU_NONE) {
            break;
        }
        Mystery_DeleteYesNumber(work);
        if (ret == MYSTERY_CONFIRM_YES) {
            Mystery_DeleteList(work);
            if (work->recv.gift.once && MysteryGiftSave_IsIdReceived(work->giftSave, work->recv.gift.id)) {
                *state = RECEIVE_STATE_SHOW_ALREADY_RECEIVED;
                break;
            }
            RTC_GetCachedDate(&date);
            work->recv.gift.date = ((date.year + 2000) << 16) | ((date.month & 0xff) << 8) | (date.day & 0xff);
            MysteryGiftSave_AddCard(work->giftSave, &work->recv.gift);
            MysteryGiftSave_SetIdReceived(work->giftSave, work->recv.gift.id);
            MysterySequence_SetNext(seq, MysterySequence_Received);
        } else if (ret == MYSTERY_CONFIRM_NUMBER) {
            *state = RECEIVE_STATE_SHOW_CARD;
        }
        break;
    case RECEIVE_STATE_OPEN_CANCEL_CONFIRM:
        Mystery_CreateYesNumber(work, 0, HEAPID_MYSTERY);
        *state = RECEIVE_STATE_WAIT_CANCEL_CONFIRM;
        break;
    case RECEIVE_STATE_WAIT_CANCEL_CONFIRM:
        ret = MysteryYesNo_Update(work->yesNumber);
        if (ret == MYSTERY_MENU_NONE) {
            break;
        }
        Mystery_DeleteYesNumber(work);
        if (ret == MYSTERY_CONFIRM_YES) {
            Mystery_DeleteList(work);
            Mystery_DeleteCardWindow(work);
            MysterySequence_SetNext(seq, MysterySequence_Top);
        } else if (ret == MYSTERY_CONFIRM_NUMBER) {
            *state = RECEIVE_STATE_SHOW_CARD;
        }
        break;
    case RECEIVE_STATE_SHOW_ALREADY_RECEIVED:
        MysteryMessageWindow_Print(work->messageWindow, work->messageData, 0x3b, MYSTERY_PRINT_STREAM);
        MysterySequence_SetReturn(seq, RECEIVE_STATE_CLEANUP);
        *state = RECEIVE_STATE_WAIT_MESSAGE;
        break;
    case RECEIVE_STATE_SHOW_INVALID:
        MysteryMessageWindow_Print(work->messageWindow, work->messageData, 0x41, MYSTERY_PRINT_STREAM);
        MysterySequence_SetReturn(seq, RECEIVE_STATE_CLEANUP);
        *state = RECEIVE_STATE_WAIT_MESSAGE;
        break;
    case RECEIVE_STATE_CLEANUP:
        Mystery_DeleteList(work);
        Mystery_DeleteCardWindow(work);
        MysterySequence_SetNext(seq, MysterySequence_Top);
        break;
    case RECEIVE_STATE_WAIT_MESSAGE:
        if (MysteryMessageWindow_IsDone(work->messageWindow)) {
            MysterySequence_Return(seq);
        }
        break;
    }
}

static void MysterySequence_Received(MysterySequence *seq, u32 *state, void *data) {
    MysteryWork *work = data;

    switch (*state) {
    case RECEIVED_STATE_START_EFFECT:
        MysteryGraphic_Start3D(work->graphic);
        GFL_BGSystemSetBGEnabled(1, TRUE);
        GFL_BGSystemSetBGEnabled(3, TRUE);
        MysteryEffect_Init(&work->effect, MysteryGraphic_GetCellActorUnit(work->graphic), &work->recv, work->gameData,
                           &work->actors, &work->bg, &work->scroll, HEAPID_MYSTERY);
        MysteryEffect_Start(&work->effect, MYSTERY_EFFECT_FALL);
        MysteryMessageWindow_Print(work->messageWindow, work->messageData, 0x22, MYSTERY_PRINT_WAIT_ICON);
        *state = RECEIVED_STATE_ENABLE_EFFECT_BG;
        break;
    case RECEIVED_STATE_ENABLE_EFFECT_BG:
        GFL_BGSystemSetBGEnabled(0, TRUE);
        *state = RECEIVED_STATE_WAIT_MESSAGE;
        break;
    case RECEIVED_STATE_WAIT_MESSAGE:
        if (MysteryMessageWindow_IsDone(work->messageWindow)) {
            *state = RECEIVED_STATE_RUN_EFFECT;
        }
        break;
    case RECEIVED_STATE_RUN_EFFECT:
        MysteryEffect_Main(&work->effect);
        if (MysteryEffect_IsEnd(&work->effect)) {
            *state = RECEIVED_STATE_START_SAVE;
        }
        break;
    case RECEIVED_STATE_START_SAVE:
        MysteryGiftSave_StartSave(work->giftSave, work->gameData);
        *state = RECEIVED_STATE_WAIT_SAVE;
        break;
    case RECEIVED_STATE_WAIT_SAVE:
        if (MysteryGiftSave_SaveStep(work->giftSave, work->gameData) == SAVE_RESULT_OK) {
            *state = RECEIVED_STATE_START_FADE_BACK;
        }
        break;
    case RECEIVED_STATE_START_FADE_BACK:
        MysteryEffect_Start(&work->effect, MYSTERY_EFFECT_FADE_BACK);
        *state = RECEIVED_STATE_RUN_FADE_BACK;
        break;
    case RECEIVED_STATE_RUN_FADE_BACK:
        MysteryEffect_Main(&work->effect);
        if (MysteryEffect_IsEnd(&work->effect)) {
            *state = RECEIVED_STATE_SHOW_SAVED;
        }
        break;
    case RECEIVED_STATE_SHOW_SAVED:
        MysteryMessageWindow_Print(work->messageWindow, work->messageData, 0x23, MYSTERY_PRINT_STREAM);
        *state = RECEIVED_STATE_WAIT_SAVED;
        break;
    case RECEIVED_STATE_WAIT_SAVED:
        if (MysteryMessageWindow_IsDone(work->messageWindow)) {
            *state = RECEIVED_STATE_CLEANUP_EFFECT;
        }
        break;
    case RECEIVED_STATE_CLEANUP_EFFECT:
        MysteryEffect_Exit(&work->effect);
        MysteryMessageWindow_Delete(work->messageWindow);
        work->messageWindow = NULL;
        Mystery_DeleteList(work);
        G2_BlendNone();
        MysteryGraphic_End3D(work->graphic);
        GFL_BGSystemSetBGEnabled(1, TRUE);
        GFL_BGSystemSetBGEnabled(3, TRUE);
        *state = RECEIVED_STATE_RESTORE_MENU_BG;
        break;
    case RECEIVED_STATE_RESTORE_MENU_BG:
        GFL_BGSystemSetBGEnabled(0, TRUE);
        *state = RECEIVED_STATE_CREATE_ALBUM;
        break;
    case RECEIVED_STATE_CREATE_ALBUM: {
        MysteryCardResourceSetup setup;

        GFL_BGSystemSetBGEnabled(1, FALSE);
        MI_CpuFill8(&setup, 0, sizeof(setup));
        setup.bg = 2;
        setup.textBg = 0;
        setup.bgPalette = 8;
        setup.textPalette = 15;
        setup.iconPalette = 10;
        setup.pokemonPalette = 13;
        setup.unit = MysteryGraphic_GetCellActorUnit(work->graphic);
        setup.giftSave = work->giftSave;
        setup.messageData = work->messageData;
        setup.font = work->font;
        setup.queue = work->queue;
        setup.wordSet = work->wordSet;
        work->cardResource = MysteryCardResource_Create(&setup, HEAPID_MYSTERY);
        work->album = MysteryAlbum_CreateReceived(&work->recv.gift, work->cardResource, work->gameData, HEAPID_MYSTERY);
        MysteryAlbum_SetVisible(work->album, FALSE);
        *state = RECEIVED_STATE_OPEN_ALBUM;
        break;
    }
    case RECEIVED_STATE_OPEN_ALBUM:
        MysteryAlbum_Main(work->album);
        MysteryAlbum_StartOpen(work->album);
        *state = RECEIVED_STATE_WAIT_ALBUM;
        break;
    case RECEIVED_STATE_WAIT_ALBUM:
        MysteryAlbum_Main(work->album);
        if (MysteryAlbum_IsOpened(work->album)) {
            work->wait = 0;
            *state = RECEIVED_STATE_WAIT_KEY;
        }
        break;
    case RECEIVED_STATE_WAIT_KEY:
        if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            *state = RECEIVED_STATE_FINISH;
        }
        if (work->wait++ > 240) {
            work->wait = 0;
            *state = RECEIVED_STATE_CREATE_KEY_HINT;
        }
        break;
    case RECEIVED_STATE_CREATE_KEY_HINT:
        MysteryOamMessage_Init(&work->oamMessage, &work->actors, MysteryGraphic_GetCellActorUnit(work->graphic),
                               work->queue, work->messageData, 0x4c, work->font, HEAPID_MYSTERY);
        MysteryOamMessage_Update(&work->oamMessage);
        *state = RECEIVED_STATE_WAIT_KEY_HINT;
        break;
    case RECEIVED_STATE_WAIT_KEY_HINT:
        MysteryOamMessage_Update(&work->oamMessage);
        if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            MysteryOamMessage_Exit(&work->oamMessage);
            *state = RECEIVED_STATE_FINISH;
        }
        break;
    case RECEIVED_STATE_FINISH:
        MysterySequence_SetNext(seq, MysterySequence_FadeOut);
        break;
    }
}

static void MysterySequence_Album(MysterySequence *seq, u32 *state, void *data) {
    MysteryWork *work = data;
    MysteryCardViewSetup setup;

    switch (*state) {
    case ALBUM_SEQUENCE_STATE_FADE_OUT:
        GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 0, 16, -1);
        MysterySequence_SetReturn(seq, ALBUM_SEQUENCE_STATE_CREATE_VIEW);
        *state = ALBUM_SEQUENCE_STATE_WAIT_FADE;
        break;
    case ALBUM_SEQUENCE_STATE_CREATE_VIEW:
        MysteryBgScroll_SetEnabled(&work->scroll, FALSE);
        Mystery_DeleteList(work);
        MysteryMessageWindow_Delete(work->messageWindow);
        work->messageWindow = NULL;
        MI_CpuFill8(&setup, 0, sizeof(setup));
        setup.mode = MYSTERY_CARD_VIEW_MODE_ALBUM;
        setup.unit = MysteryGraphic_GetCellActorUnit(work->graphic);
        setup.giftSave = work->giftSave;
        setup.font = work->font;
        setup.queue = work->queue;
        setup.wordSet = work->wordSet;
        setup.messageData = work->messageData;
        setup.gameData = work->gameData;
        work->cardView = MysteryCardView_Create(&setup, HEAPID_MYSTERY);
        *state = ALBUM_SEQUENCE_STATE_FADE_IN;
        break;
    case ALBUM_SEQUENCE_STATE_FADE_IN:
        GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 0, -1);
        MysterySequence_SetReturn(seq, ALBUM_SEQUENCE_STATE_RUN_VIEW);
        *state = ALBUM_SEQUENCE_STATE_WAIT_FADE;
        break;
    case ALBUM_SEQUENCE_STATE_RUN_VIEW:
        MysteryCardView_Main(work->cardView);
        if (MysteryCardView_IsEnd(work->cardView)) {
            *state = ALBUM_SEQUENCE_STATE_FADE_OUT_VIEW;
        }
        break;
    case ALBUM_SEQUENCE_STATE_FADE_OUT_VIEW:
        GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 0, 16, 0);
        MysterySequence_SetReturn(seq, ALBUM_SEQUENCE_STATE_RESTORE_MENU);
        *state = ALBUM_SEQUENCE_STATE_WAIT_FADE;
        break;
    case ALBUM_SEQUENCE_STATE_RESTORE_MENU:
        MysteryBgScroll_SetEnabled(&work->scroll, TRUE);
        MysteryCardView_Delete(work->cardView);
        work->cardView = NULL;
        MysteryBg_Load(&work->bg, MYSTERY_BG_MENU);
        MysteryActors_LoadPalette(&work->actors, HEAPID_MYSTERY);
        work->messageWindow = MysteryMessageWindow_Create(1, 15, work->queue, work->font, HEAPID_MYSTERY);
        MysteryMessageWindow_DrawFrame(work->messageWindow, 10, 14);
        Mystery_CreateList(work, LIST_TOP, HEAPID_MYSTERY);
        G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, 4, 0x18, 15, 3);
        *state = ALBUM_SEQUENCE_STATE_FADE_IN_MENU;
        break;
    case ALBUM_SEQUENCE_STATE_FADE_IN_MENU:
        GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 0, 0);
        MysterySequence_SetReturn(seq, ALBUM_SEQUENCE_STATE_RETURN_TOP);
        *state = ALBUM_SEQUENCE_STATE_WAIT_FADE;
        break;
    case ALBUM_SEQUENCE_STATE_RETURN_TOP:
        MysterySequence_SetNext(seq, MysterySequence_Top);
        break;
    case ALBUM_SEQUENCE_STATE_WAIT_FADE:
        if (!GFL_FadeIsRunning()) {
            MysterySequence_Return(seq);
        }
        break;
    }
    if (work->cardView != NULL) {
        MysteryCardView_Draw(work->cardView);
    }
}

static void MysterySequence_AlbumFull(MysterySequence *seq, u32 *state, void *data) {
    MysteryWork *work = data;
    MysteryCardViewSetup setup;

    switch (*state) {
    case FULL_ALBUM_SEQUENCE_STATE_FADE_OUT:
        GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 0, 16, -1);
        MysterySequence_SetReturn(seq, FULL_ALBUM_SEQUENCE_STATE_CREATE_VIEW);
        *state = FULL_ALBUM_SEQUENCE_STATE_WAIT_FADE;
        break;
    case FULL_ALBUM_SEQUENCE_STATE_CREATE_VIEW:
        MysteryBgScroll_SetEnabled(&work->scroll, FALSE);
        Mystery_DeleteList(work);
        MysteryMessageWindow_Delete(work->messageWindow);
        work->messageWindow = NULL;
        MI_CpuFill8(&setup, 0, sizeof(setup));
        setup.mode = MYSTERY_CARD_VIEW_MODE_MAKE_ROOM;
        setup.unit = MysteryGraphic_GetCellActorUnit(work->graphic);
        setup.giftSave = work->giftSave;
        setup.font = work->font;
        setup.queue = work->queue;
        setup.wordSet = work->wordSet;
        setup.messageData = work->messageData;
        setup.gameData = work->gameData;
        work->cardView = MysteryCardView_Create(&setup, HEAPID_MYSTERY);
        *state = FULL_ALBUM_SEQUENCE_STATE_FADE_IN;
        break;
    case FULL_ALBUM_SEQUENCE_STATE_FADE_IN:
        GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 0, -1);
        MysterySequence_SetReturn(seq, FULL_ALBUM_SEQUENCE_STATE_RUN_VIEW);
        *state = FULL_ALBUM_SEQUENCE_STATE_WAIT_FADE;
        break;
    case FULL_ALBUM_SEQUENCE_STATE_RUN_VIEW:
        MysteryCardView_Main(work->cardView);
        if (MysteryCardView_IsEnd(work->cardView)) {
            *state = FULL_ALBUM_SEQUENCE_STATE_FADE_OUT_VIEW;
        }
        break;
    case FULL_ALBUM_SEQUENCE_STATE_FADE_OUT_VIEW:
        GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 0, 16, 0);
        MysterySequence_SetReturn(seq, FULL_ALBUM_SEQUENCE_STATE_RESTORE_MENU);
        *state = FULL_ALBUM_SEQUENCE_STATE_WAIT_FADE;
        break;
    case FULL_ALBUM_SEQUENCE_STATE_RESTORE_MENU:
        MysteryBgScroll_SetEnabled(&work->scroll, TRUE);
        MysteryCardView_Delete(work->cardView);
        work->cardView = NULL;
        MysteryBg_Load(&work->bg, MYSTERY_BG_MENU);
        MysteryActors_LoadPalette(&work->actors, HEAPID_MYSTERY);
        work->messageWindow = MysteryMessageWindow_Create(1, 15, work->queue, work->font, HEAPID_MYSTERY);
        MysteryMessageWindow_DrawFrame(work->messageWindow, 10, 14);
        G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, 4, 0x18, 15, 3);
        *state = FULL_ALBUM_SEQUENCE_STATE_FADE_IN_MENU;
        break;
    case FULL_ALBUM_SEQUENCE_STATE_FADE_IN_MENU:
        GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 0, 0);
        MysterySequence_SetReturn(seq, FULL_ALBUM_SEQUENCE_STATE_RESUME_RECEIVE);
        *state = FULL_ALBUM_SEQUENCE_STATE_WAIT_FADE;
        break;
    case FULL_ALBUM_SEQUENCE_STATE_RESUME_RECEIVE:
        work->resumeReceive = MysteryGiftSave_HasFreeSlot(work->giftSave);
        MysterySequence_SetNext(seq, MysterySequence_Top);
        break;
    case FULL_ALBUM_SEQUENCE_STATE_WAIT_FADE:
        if (!GFL_FadeIsRunning()) {
            MysterySequence_Return(seq);
        }
        break;
    }
    if (work->cardView != NULL) {
        MysteryCardView_Draw(work->cardView);
    }
}

static void MysterySequence_WifiLogin(MysterySequence *seq, u32 *state, void *data) {
    MysteryWork *work = data;

    switch (MysteryNet_GetError(work->net)) {
    case MYSTERY_NET_ERROR_FATAL:
    case MYSTERY_NET_ERROR_DISCONNECT:
        MysteryNet_ClearError(work->net);
        MysterySequence_SetNext(seq, MysterySequence_Top);
        break;
    }
    switch (*state) {
    case WIFI_LOGIN_STATE_FADE_OUT:
        GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 0, 16, 0);
        *state = WIFI_LOGIN_STATE_WAIT_FADE_OUT;
        break;
    case WIFI_LOGIN_STATE_WAIT_FADE_OUT:
        if (!GFL_FadeIsRunning()) {
            MysteryBgScroll_SetEnabled(&work->scroll, FALSE);
            *state = WIFI_LOGIN_STATE_FREE_GRAPHICS;
        }
        break;
    case WIFI_LOGIN_STATE_FREE_GRAPHICS:
        if (work->messageWindow != NULL) {
            MysteryMessageWindow_Delete(work->messageWindow);
            work->messageWindow = NULL;
        }
        MysteryActors_Exit(&work->actors);
        MysteryBg_Exit(&work->bg);
        MysteryGraphic_Delete(work->graphic);
        work->graphic = NULL;
        *state = WIFI_LOGIN_STATE_QUEUE_LOGIN;
        break;
    case WIFI_LOGIN_STATE_QUEUE_LOGIN:
        work->loginParam = GFL_HeapAllocate(HEAPID_MYSTERY, sizeof(WifiLoginParam), FALSE, "mystery.c", 2666);
        MI_CpuFill8(work->loginParam, 0, sizeof(WifiLoginParam));
        work->loginParam->gameData = work->gameData;
        work->loginParam->displayStyle = WIFILOGIN_DISPLAY_STYLE_PDW_ACCOUNT;
        work->loginParam->messageStyle = WIFILOGIN_MESSAGE_STYLE_GAME_SYNC;
        work->loginParam->buffer = NULL;
        work->loginParam->keepBgm = 0;
        work->loginParam->serviceId = WIFILOGIN_SERVICE_MYSTERY_GIFT;
        if (MysteryGiftSave_GetKind(work->giftSave) == MG_DATA_OUTSIDE) {
            work->loginParam->mode = WIFILOGIN_MODE_NO_SAVE;
        } else {
            work->loginParam->mode = WIFILOGIN_MODE_NORMAL;
        }
        GCTX_ProcManagerQueueProc(OVERLAY_WIFILOGIN, &WIFILOGIN_PROC_FUNCTIONS, work->loginParam);
        *state = WIFI_LOGIN_STATE_CREATE_GRAPHICS;
        break;
    case WIFI_LOGIN_STATE_CREATE_GRAPHICS:
        work->graphic = MysteryGraphic_Create(1, HEAPID_MYSTERY);
        MysteryBg_Init(&work->bg, HEAPID_MYSTERY);
        MysteryActors_Init(&work->actors, MysteryGraphic_GetCellActorUnit(work->graphic), HEAPID_MYSTERY);
        work->messageWindow = MysteryMessageWindow_Create(1, 15, work->queue, work->font, HEAPID_MYSTERY);
        MysteryMessageWindow_DrawFrame(work->messageWindow, 10, 14);
        G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, 4, 0x18, 15, 3);
        GFL_NetSetIconScreen(TRUE, HEAPID_MYSTERY);
        GFL_SoundBGMPlay(SEQ_BGM_WIFI_PRESENT, 0xffff);
        MysteryBgScroll_SetEnabled(&work->scroll, TRUE);
        *state = WIFI_LOGIN_STATE_RESUME;
        break;
    case WIFI_LOGIN_STATE_RESUME:
        *state = WIFI_LOGIN_STATE_FADE_IN;
        break;
    case WIFI_LOGIN_STATE_FADE_IN:
        GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 0, 0);
        *state = WIFI_LOGIN_STATE_WAIT_FADE_IN;
        break;
    case WIFI_LOGIN_STATE_WAIT_FADE_IN:
        if (!GFL_FadeIsRunning()) {
            *state = WIFI_LOGIN_STATE_CHECK_RESULT;
        }
        break;
    case WIFI_LOGIN_STATE_CHECK_RESULT:
        if (work->loginParam->result == WIFILOGIN_RESULT_OK) {
            MysterySequence_SetNext(seq, MysterySequence_Receive);
        } else {
            MysterySequence_SetNext(seq, MysterySequence_Top);
        }
        GFL_HeapFree(work->loginParam);
        break;
    }
}

static void MysterySequence_Exit(MysterySequence *seq, u32 *state, void *data) {
    MysteryWork *work = data;

    Mystery_DeleteYesNumber(work);
    Mystery_DeleteList(work);
    Mystery_DeleteCardWindow(work);
    if (work->album != NULL) {
        MysteryAlbum_Delete(work->album);
        MysteryCardResource_Delete(work->cardResource);
    }
    MysterySequence_End(seq);
}

static void MysterySequence_WirelessOff(MysterySequence *seq, u32 *state, void *data) {
    MysteryWork *work = data;

    switch (*state) {
    case WIRELESS_OFF_STATE_SHOW_MESSAGE:
        MysteryMessageWindow_Print(work->messageWindow, work->scriptMessageData, 0x16, MYSTERY_PRINT_STREAM);
        *state = WIRELESS_OFF_STATE_WAIT_MESSAGE;
        break;
    case WIRELESS_OFF_STATE_WAIT_MESSAGE:
        if (MysteryMessageWindow_IsDone(work->messageWindow)) {
            MysterySequence_SetNext(seq, MysterySequence_Top);
        }
        break;
    }
}

static void Mystery_CreateYesNumber(MysteryWork *work, u32 unused, HeapID heapId) {
    MysteryYesNoSetup setup;

    if (work->yesNumber == NULL) {
        MI_CpuFill8(&setup, 0, sizeof(setup));
        setup.messageData = work->messageData;
        setup.font = work->font;
        setup.queue = work->queue;
        setup.messageIds[MYSTERY_CONFIRM_YES] = 5;
        setup.messageIds[MYSTERY_CONFIRM_NUMBER] = 6;
        setup.count = MYSTERY_CONFIRM_COUNT;
        setup.bg = 0;
        setup.palette = 15;
        setup.framePalette = 14;
        setup.frameChar = 1;
        work->yesNumber = MysteryYesNo_Create(&setup, heapId);
    }
}

static void Mystery_DeleteYesNumber(MysteryWork *work) {
    if (work->yesNumber != NULL) {
        MysteryYesNo_Delete(work->yesNumber);
        work->yesNumber = NULL;
    }
}

static void Mystery_CreateList(MysteryWork *work, u32 type, HeapID heapId) {
    MysteryListSetup setup;
    ArcTool *arc;
    int i;

    if (work->list == NULL) {
        MI_CpuFill8(&setup, 0, sizeof(setup));
        setup.font = work->font;
        setup.queue = work->queue;
        setup.cursor = MysteryActors_GetActor(&work->actors, ACTOR_CURSOR);
        setup.bg = 1;
        setup.palette = 15;
        setup.unk28 = 2;
        setup.bgPalette = 4;
        setup.onMove = Mystery_OnListMove;
        setup.work = work;
        setup.offsetY = 0;
        setup.offsetX = 0;
        setup.cursorSequence = 0;
        setup.cursorPos = &work->listCursors[type];
        switch (type) {
        case LIST_TOP:
            setup.messageData = work->messageData;
            setup.items[TOP_CHOICE_RECEIVE] = 1;
            setup.items[TOP_CHOICE_ALBUM] = 2;
            setup.items[TOP_CHOICE_INFO] = 0x34;
            setup.items[TOP_CHOICE_QUIT] = 3;
            setup.count = TOP_CHOICE_COUNT;
            break;
        case LIST_RECEIVE:
            setup.messageData = work->messageData;
            setup.items[RECEIVE_CHOICE_WIRELESS] = 8;
            setup.items[RECEIVE_CHOICE_WIFI] = 9;
            setup.items[RECEIVE_CHOICE_INFRARED] = 10;
            setup.items[RECEIVE_CHOICE_BACK] = 11;
            setup.count = RECEIVE_CHOICE_COUNT;
            break;
        case LIST_RECEIVED:
            setup.messageData = NULL;
            setup.items[RECEIVED_CHOICE_CARD] = (u32)GFL_StringBufCreate(37, heapId);
            GFL_StringBufLoadFixedString((StringBuf *)setup.items[RECEIVED_CHOICE_CARD], work->recv.gift.title, 37);
            setup.count = RECEIVED_CHOICE_COUNT;
            setup.offsetY = -1;
            setup.offsetX = -2;
            setup.cursorSequence = 10;
            break;
        case LIST_ABOUT:
            setup.messageData = work->messageData;
            setup.items[ABOUT_CHOICE_GIFT] = 0x30;
            setup.items[ABOUT_CHOICE_ALBUM] = 0x31;
            setup.items[ABOUT_CHOICE_FULL_ALBUM] = 0x32;
            setup.items[ABOUT_CHOICE_BACK] = 0x33;
            setup.count = ABOUT_CHOICE_COUNT;
            break;
        }
        arc = GFL_ArcSystemCreateFileHandle(ARCID_MYSTERY, heapId);
        GFL_G2DIOLoadArcNCLRDefault(arc, 6, 0, 0, 0xa0, heapId);
        GFL_BGSystemLoadArcNCGRStatic(arc, 15, 2, 0, 0, FALSE, heapId);
        if (type == LIST_RECEIVED) {
            loadBGScreenToVramByNarcNoReserveNegAlign(ARCID_MYSTERY, 30, 2, 0, 0, FALSE, heapId);
        } else {
            loadBGScreenToVramByNarcNoReserveNegAlign(ARCID_MYSTERY, 29, 2, 0, 0, FALSE, heapId);
        }
        GFL_ArcToolFree(arc);
        GFL_BGSystemSetScriptPaletteNumber(2, 0, 0, 32, 24, 4);
        GFL_BGSystemLoadScript(2);
        GFL_BGSystemSetBGEnabled(2, TRUE);
        work->list = MysteryList_Create(&setup, heapId);
        if (setup.messageData == NULL) {
            for (i = 0; i < 4; i++) {
                if (setup.items[i] != 0) {
                    GFL_StringBufFree((StringBuf *)setup.items[i]);
                }
            }
        }
        G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, 4, 0x18, 15, 3);
        MysteryActors_ResetPaletteAnim(&work->actors);
    }
}

static void Mystery_DeleteList(MysteryWork *work) {
    if (work->list != NULL) {
        GFL_BGSystemClearScript(2);
        GFL_BGSystemLoadScript(2);
        GFL_BGSystemSetBGEnabled(2, FALSE);
        MysteryList_Delete(work->list);
        work->list = NULL;
    }
}

static u32 Mystery_UpdateList(MysteryWork *work) {
    u32 ret = MysteryList_Update(work->list);

    MysteryActors_Update(&work->actors);
    return ret;
}

static void Mystery_OnListMove(void *data) {
    MysteryWork *work = data;

    MysteryActors_ResetPaletteAnim(&work->actors);
}

static void Mystery_CreateCardWindow(MysteryWork *work, HeapID heapId) {
    if (work->cardWindow == NULL) {
        MysteryTextWindowEntry entries[2] = {
            { 1, 2, 30, 2, 0, NULL, TRUE, 0, 0, PRINT_COLOR(15, 2, 0) },
            { 2, 6, 28, 15, 0, NULL, FALSE, 0, 4, PRINT_COLOR(15, 2, 0) },
        };

        entries[0].str = GFL_StringBufCreate(37, heapId);
        GFL_StringBufLoadFixedString(entries[0].str, work->recv.gift.title, 37);
        entries[1].str = GFL_StringBufCreate(253, heapId);
        GFL_StringBufLoadFixedString(entries[1].str, work->recv.text, 253);
        work->cardWindow =
            MysteryTextWindow_Create(0, entries, 2, 4, 15, work->queue, work->messageData, work->font, heapId);
        GFL_StringBufFree(entries[0].str);
        GFL_StringBufFree(entries[1].str);
        MysteryBg_Load(&work->bg, MYSTERY_BG_CARD_TEXT);
        GFL_BGSystemLoadScript(6);
        GFL_BGSystemSetBGEnabled(6, TRUE);
        G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, 4, 0x18, 15, 3);
    }
}

static void Mystery_DeleteCardWindow(MysteryWork *work) {
    if (work->cardWindow != NULL) {
        G2S_BlendNone();
        MysteryTextWindow_Clear(work->cardWindow);
        MysteryTextWindow_Delete(work->cardWindow);
        work->cardWindow = NULL;
        GFL_BGSystemLoadScript(4);
        GFL_BGSystemSetBGEnabled(6, FALSE);
    }
}

static void MysteryEffect_Init(MysteryEffect *effect, CellActorUnit *unit, const MysteryGiftRecvData *recv,
                               GameData *gameData, MysteryActors *actors, MysteryBg *bg, MysteryBgScroll *scroll,
                               HeapID heapId) {
    u32 paletteNumber;
    NNSG2dPaletteData *palette;
    void *buffer;
    u16 *colors;
    int i;
    PartyPkm *pkm;
    ArcTool *arc;
    s16 height;
    CellActorSetup setup;

    MI_CpuFill8(effect, 0, sizeof(MysteryEffect));
    effect->scroll = scroll;
    effect->bg = bg;
    effect->heapId = heapId;
    effect->recv = recv;
    effect->height = 0;
    effect->offsetX = 0;
    if (recv->special) {
        paletteNumber = 3;
    } else {
        paletteNumber = sKindPalettes[recv->gift.kind];
    }
    buffer = GFL_G2DIOReadNCLR(ARCID_MYSTERY, 2, &palette, heapId);
    colors = palette->pRawData;
    MI_CpuCopy8(colors, effect->baseColors, sizeof(effect->baseColors));
    MI_CpuCopy8(colors + paletteNumber * 16, effect->kindColors, sizeof(effect->kindColors));
    GFL_HeapFree(buffer);
    for (i = 0; i < STAR_COUNT; i++) {
        CellActor_SetPalette(MysteryActors_GetActor(actors, ACTOR_STARS + i), (u8)paletteNumber, 0);
    }
    switch (recv->gift.kind) {
    case MYSTERY_GIFT_KIND_NONE:
        break;
    case MYSTERY_GIFT_KIND_POKEMON:
        pkm = Mystery_CreateGiftPokemon(&recv->gift, HEAPID_TAIL(heapId), gameData);
        arc = MakePokemonGraphicArcHandle(heapId);
        effect->palette = PokemonGraphic_LoadCellActorPaletteByBoxData(
            arc, PokemonParty_ToBoxPkm(pkm), POKEMON_GRAPHIC_DIRECTION_FRONT, 0, 0x1c0, heapId);
        effect->cellAnims = PokemonGraphic_LoadCellActorCellAnimsByBoxData(
            PokemonParty_ToBoxPkm(pkm), POKEMON_GRAPHIC_DIRECTION_FRONT, 2, 0, heapId);
        effect->chars = PokemonGraphic_LoadCellActorCharsByBoxData(arc, PokemonParty_ToBoxPkm(pkm),
                                                                   POKEMON_GRAPHIC_DIRECTION_FRONT, 0, heapId);
        effect->height = Mystery_GetSpriteBottom(PokemonParty_ToBoxPkm(pkm), heapId) - 48;
        effect->height = MATH_CLAMP(effect->height, 0, 48);
        GFL_ArcToolFree(arc);
        GFL_HeapFree(pkm);
        break;
    case MYSTERY_GIFT_KIND_ITEM:
        arc = GFL_ArcSystemCreateFileHandle(ARCID_ITEMGRA, heapId);
        effect->palette = CellActorSystem_LoadPltt(arc, GetItemGraphicsDataID(recv->gift.value, ITEM_FILE_ICON_PLTT),
                                                   CELL_ACTOR_VRAM_MAIN, 0x1c0, heapId);
        effect->cellAnims = CellActorSystem_LoadCellAnims(arc, 1, 0, heapId);
        effect->chars = CellActorSystem_LoadChars(arc, GetItemGraphicsDataID(recv->gift.value, ITEM_FILE_ICON_CHAR),
                                                  FALSE, CELL_ACTOR_VRAM_MAIN, heapId);
        GFL_ArcToolFree(arc);
        effect->offsetX = 4;
        effect->height = 8;
        break;
    case MYSTERY_GIFT_KIND_PASS_POWER:
    case MYSTERY_GIFT_KIND_ONE_SHOT:
        arc = GFL_ArcSystemCreateFileHandle(ARCID_MYSTERY, heapId);
        effect->palette = CellActorSystem_LoadPltt(arc, 3, CELL_ACTOR_VRAM_MAIN, 0x1c0, heapId);
        effect->cellAnims = CellActorSystem_LoadCellAnims(arc, 33, 36, heapId);
        effect->chars = CellActorSystem_LoadChars(arc, 12, FALSE, CELL_ACTOR_VRAM_MAIN, heapId);
        GFL_ArcToolFree(arc);
        effect->height = 8;
        break;
    }
    if (recv->special) {
        MI_CpuCopy8((void *)(HW_OBJ_PLTT + 14 * 0x20), effect->objColors, sizeof(effect->objColors));
        MIi_CpuClear16(0x7fff, (void *)(HW_OBJ_PLTT + 14 * 0x20), 0x20);
        MI_CpuCopy8((void *)(HW_OBJ_PLTT + 14 * 0x20), effect->whiteColors, sizeof(effect->whiteColors));
    }
    MI_CpuFill8(&setup, 0, sizeof(setup));
    setup.x = effect->offsetX + 128;
    setup.y = -96;
    setup.bgPriority = 2;
    effect->actor = CellActor_Create(unit, effect->chars, effect->palette, effect->cellAnims, &setup, 0, heapId);
    CellActor_SetVisible(effect->actor, FALSE);
    if (recv->special) {
        CellActor_SetObjMode(effect->actor, 1);
    }
}

static void MysteryEffect_Start(MysteryEffect *effect, u32 mode) {
    effect->done = FALSE;
    effect->state = 0;
    effect->frame = 0;
    switch (mode) {
    case MYSTERY_EFFECT_FALL:
        if (effect->recv->special) {
            effect->func = MysteryEffect_FallSpecial;
        } else {
            effect->func = MysteryEffect_Fall;
        }
        break;
    case MYSTERY_EFFECT_FADE_BACK:
        effect->func = MysteryEffect_FadeBack;
        break;
    }
    GX_SetVisibleWnd(GX_WNDMASK_W0);
    G2_SetWnd0InsidePlane(15, TRUE);
    G2_SetWndOutsidePlane(31, TRUE);
    G2_SetWnd0Position(0, 168, 255, 192);
}

static void MysteryEffect_Exit(MysteryEffect *effect) {
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    if (MysteryParticle_IsActive(&effect->particle)) {
        MysteryParticle_Exit(&effect->particle);
    }
    GFL_BGSystemSetBGEnabled(2, FALSE);
    CellActor_Delete(effect->actor);
    CellActorSystem_FreePltt(effect->palette);
    CellActorSystem_FreeChars(effect->chars);
    CellActorSystem_FreeCellAnims(effect->cellAnims);
    MI_CpuFill8(effect, 0, sizeof(MysteryEffect));
}

static void MysteryEffect_Main(MysteryEffect *effect) {
    if (effect->func != NULL) {
        effect->func(effect);
        if (effect->done) {
            effect->func = NULL;
        }
    }
}

static BOOL MysteryEffect_IsEnd(MysteryEffect *effect) {
    return effect->done;
}

static inline void Mystery_SetBlendAlpha(s16 ev1, s16 ev2) {
    reg_G2_BLDALPHA = ev1 | (ev2 << 8);
}

static void MysteryEffect_Fall(MysteryEffect *effect) {
    u32 alpha;
    s16 y;

    switch (effect->state) {
    case FALL_STATE_LOAD_BG:
        GFL_BGSystemSetBGEnabled(2, FALSE);
        MysteryBg_Load(effect->bg, MYSTERY_BG_EFFECT);
        effect->state = FALL_STATE_SHOW_BG;
        break;
    case FALL_STATE_SHOW_BG:
        G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, 4, 8, 0, 16);
        GFL_BGSystemSetBGEnabled(2, TRUE);
        effect->frame = 0;
        effect->state = FALL_STATE_FADE_BG;
        break;
    case FALL_STATE_FADE_BG:
        alpha = effect->frame * 16 / 120;
        Mystery_SetBlendAlpha(alpha, 16 - alpha);
        effect->blend = effect->frame * 0x7fff / 120;
        MysteryPalette_Blend(15, effect->bgFadeColors, effect->blend, 0, effect->kindColors, effect->baseColors);
        MysteryPalette_Blend(31, effect->subFadeColors, effect->blend, 0, effect->kindColors, effect->baseColors);
        if (effect->frame++ > 120) {
            G2_BlendNone();
            MysteryBgScroll_SetSpeed(effect->scroll, MYSTERY_SCROLL_FAST);
            effect->frame = 0;
            effect->state = FALL_STATE_WAIT_FALL;
        }
        break;
    case FALL_STATE_WAIT_FALL:
        if (effect->frame++ > 180) {
            effect->frame = 0;
            effect->state = FALL_STATE_FALL_ICON;
        }
        break;
    case FALL_STATE_FALL_ICON:
        y = (214 - effect->height) * effect->frame / 60 - 96;
        CellActor_SetSurfacePositionAxis(effect->actor, y, 0, 1);
        if (y >= -48 && y <= 192) {
            CellActor_SetVisible(effect->actor, TRUE);
        }
        if (effect->frame++ >= 60) {
            GFL_SoundSEPlay(SEQ_SE_SYS_50);
            MysteryBgScroll_SetSpeed(effect->scroll, MYSTERY_SCROLL_SLOW);
            effect->frame = 0;
            effect->state = FALL_STATE_WAIT_END;
        }
        break;
    case FALL_STATE_WAIT_END:
        if (effect->frame++ > 60) {
            effect->frame = 0;
            effect->state = FALL_STATE_END;
        }
        break;
    case FALL_STATE_END:
        effect->done = TRUE;
        break;
    }
}

static void MysteryEffect_FallSpecial(MysteryEffect *effect) {
    u32 alpha;
    CellActorPosition pos;

    switch (effect->state) {
    case SPECIAL_FALL_STATE_LOAD_PARTICLES:
        MysteryParticle_Init(&effect->particle, effect->heapId);
        MysteryParticle_Load(&effect->particle, ARCID_MYSTERY, 38, effect->heapId);
        GFL_BGSystemSetBGEnabled(2, FALSE);
        MysteryBg_Load(effect->bg, MYSTERY_BG_EFFECT);
        effect->state = SPECIAL_FALL_STATE_SHOW_BG;
        break;
    case SPECIAL_FALL_STATE_SHOW_BG:
        G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, 4, 8, 0, 16);
        GFL_BGSystemSetBGEnabled(2, TRUE);
        effect->frame = 0;
        effect->state = SPECIAL_FALL_STATE_FADE_BG;
        break;
    case SPECIAL_FALL_STATE_FADE_BG:
        alpha = effect->frame * 16 / 120;
        Mystery_SetBlendAlpha(alpha, 16 - alpha);
        effect->blend = effect->frame * 0x7fff / 120;
        MysteryPalette_Blend(15, effect->bgFadeColors, effect->blend, 0, effect->kindColors, effect->baseColors);
        MysteryPalette_Blend(31, effect->subFadeColors, effect->blend, 0, effect->kindColors, effect->baseColors);
        if (effect->frame++ > 120) {
            G2_BlendNone();
            effect->frame = 0;
            effect->state = SPECIAL_FALL_STATE_START_PARTICLES;
        }
        break;
    case SPECIAL_FALL_STATE_START_PARTICLES:
        if (effect->frame++ > 180) {
            effect->frame = 0;
            effect->state = SPECIAL_FALL_STATE_WAIT_PARTICLES;
            G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, 1, 31, 0, 16);
            MysteryParticle_Emit(&effect->particle, 0);
            MysteryParticle_Emit(&effect->particle, 1);
            MysteryParticle_Emit(&effect->particle, 2);
            GFL_SoundSEPlay(SEQ_SE_SYS_88);
        }
        break;
    case SPECIAL_FALL_STATE_WAIT_PARTICLES:
        if (effect->frame++ > 120) {
            GFL_SoundSEPlay(SEQ_SE_SYS_89);
            effect->frame = 0;
            effect->state = SPECIAL_FALL_STATE_SHOW_ICON;
            MysteryBgScroll_SetSpeed(effect->scroll, MYSTERY_SCROLL_FAST);
        }
        break;
    case SPECIAL_FALL_STATE_SHOW_ICON:
        pos.x = 128;
        pos.y = 118 - effect->height;
        CellActor_SetSurfacePosition(effect->actor, &pos, 0);
        CellActor_SetVisible(effect->actor, TRUE);
        effect->subFrame = 0;
        effect->state = SPECIAL_FALL_STATE_FADE_ICON;
        break;
    case SPECIAL_FALL_STATE_FADE_ICON:
        alpha = effect->subFrame * 16 / 10;
        Mystery_SetBlendAlpha(alpha, 16 - alpha);
        effect->frame++;
        if (effect->subFrame++ > 10) {
            effect->subFrame = 0;
            effect->state = SPECIAL_FALL_STATE_WAIT_ICON;
        }
        break;
    case SPECIAL_FALL_STATE_WAIT_ICON:
        if (effect->frame++ > 90) {
            G2_BlendNone();
            effect->frame = 0;
            effect->state = SPECIAL_FALL_STATE_WAIT_PALETTE;
        }
        break;
    case SPECIAL_FALL_STATE_WAIT_PALETTE:
        if (effect->frame++ > 10) {
            effect->frame = 0;
            effect->state = SPECIAL_FALL_STATE_FADE_PALETTE;
        }
        break;
    case SPECIAL_FALL_STATE_FADE_PALETTE:
        effect->blend = effect->frame * 0x7fff / 120;
        MysteryPalette_Blend(14, effect->objFadeColors, effect->blend, 14, effect->objColors, effect->whiteColors);
        if (effect->frame++ > 120) {
            MysteryBgScroll_SetSpeed(effect->scroll, MYSTERY_SCROLL_SLOW);
            effect->frame = 0;
            effect->state = SPECIAL_FALL_STATE_WAIT_END;
        }
        break;
    case SPECIAL_FALL_STATE_WAIT_END:
        if (effect->frame++ > 60) {
            GFL_SoundSEPlay(SEQ_SE_SYS_50);
            effect->frame = 0;
            effect->state = SPECIAL_FALL_STATE_END;
        }
        break;
    case SPECIAL_FALL_STATE_END:
        G2_BlendNone();
        effect->done = TRUE;
        break;
    }
}

static void MysteryEffect_FadeBack(MysteryEffect *effect) {
    switch (effect->state) {
    case FADE_BACK_STATE_START:
        effect->state = FADE_BACK_STATE_FADE;
        break;
    case FADE_BACK_STATE_FADE:
        effect->blend = effect->frame * 0x7fff / 60;
        MysteryPalette_Blend(15, effect->bgFadeColors, effect->blend, 0, effect->baseColors, effect->kindColors);
        MysteryPalette_Blend(31, effect->subFadeColors, effect->blend, 0, effect->baseColors, effect->kindColors);
        if (effect->frame++ > 60) {
            effect->frame = 0;
            effect->state = FADE_BACK_STATE_END;
        }
        break;
    case FADE_BACK_STATE_END:
        effect->done = TRUE;
        break;
    }
}

static void MysteryBgScroll_Init(MysteryBgScroll *scroll, MysteryActors *actors, HeapID heapId) {
    int i;
    CellActorPosition pos;

    MI_CpuFill8(scroll, 0, sizeof(MysteryBgScroll));
    scroll->speed = -FX32_CONST(0.2);
    scroll->actors = actors;
    scroll->startSpeed = -FX32_CONST(0.2);
    scroll->heapId = heapId;
    for (i = 0; i < STAR_COUNT; i++) {
        CellActor_GetPosition(MysteryActors_GetActor(scroll->actors, ACTOR_STARS + i), &pos);
        scroll->starY[i] = pos.y << FX32_SHIFT;
        scroll->starSpeed[i] = GFL_RandomLCAlt(FX32_ONE) + FX32_CONST(1.6);
    }
}

static void MysteryBgScroll_Exit(MysteryBgScroll *scroll) {
    MI_CpuFill8(scroll, 0, sizeof(MysteryBgScroll));
}

static void MysteryBgScroll_Main(MysteryBgScroll *scroll) {
    if (scroll->enabled && scroll->active && scroll->func != NULL) {
        scroll->func(scroll);
    }
}

static void MysteryBgScroll_SetSpeed(MysteryBgScroll *scroll, u32 mode) {
    scroll->active = TRUE;
    scroll->frame = 0;
    scroll->startSpeed = scroll->speed;
    switch (mode) {
    case MYSTERY_SCROLL_SLOW:
        scroll->func = MysteryBgScroll_Slow;
        break;
    case MYSTERY_SCROLL_FAST:
        scroll->func = MysteryBgScroll_Fast;
        break;
    }
}

static void MysteryBgScroll_SetEnabled(MysteryBgScroll *scroll, BOOL enabled) {
    scroll->enabled = enabled;
}

static void MysteryBgScroll_Slow(MysteryBgScroll *scroll) {
    int i;
    CellActor *actor;
    CellActorPosition pos;

    if (scroll->speed != -FX32_CONST(0.2)) {
        scroll->speed = scroll->startSpeed + (-FX32_CONST(0.2) - scroll->startSpeed) * scroll->frame / 60;
        if (scroll->frame++ > 60) {
            scroll->speed = -FX32_CONST(0.2);
        }
    }
    for (i = 0; i < STAR_COUNT; i++) {
        actor = MysteryActors_GetActor(scroll->actors, ACTOR_STARS + i);
        if (CellActor_IsVisible(actor)) {
            scroll->starY[i] += scroll->starSpeed[i];
            CellActor_GetPosition(actor, &pos);
            pos.y = scroll->starY[i] >> FX32_SHIFT;
            CellActor_SetPosition(actor, &pos);
            if (pos.y >= 0 && pos.y <= 208) {
                CellActor_SetVisible(actor, TRUE);
            } else {
                CellActor_SetVisible(actor, FALSE);
            }
        }
    }
    scroll->pos += scroll->speed;
    GFL_BGSystemMoveBGRequest(3, BG_MOVE_SET_Y, scroll->pos >> FX32_SHIFT);
    GFL_BGSystemMoveBGRequest(7, BG_MOVE_SET_Y, scroll->pos >> FX32_SHIFT);
}

static void MysteryBgScroll_Fast(MysteryBgScroll *scroll) {
    int i;
    CellActor *actor;
    CellActorPosition pos;

    if (scroll->speed != -FX32_CONST(4)) {
        scroll->speed = scroll->startSpeed + (-FX32_CONST(4) - scroll->startSpeed) * scroll->frame / 60;
        if (scroll->frame++ > 60) {
            scroll->speed = -FX32_CONST(4);
        }
    }
    for (i = 0; i < STAR_COUNT; i++) {
        scroll->starY[i] += scroll->starSpeed[i];
        if (scroll->starY[i] >= FX32_CONST(208)) {
            scroll->starY[i] = -FX32_CONST(16);
        }
        actor = MysteryActors_GetActor(scroll->actors, ACTOR_STARS + i);
        CellActor_GetPosition(actor, &pos);
        pos.y = scroll->starY[i] >> FX32_SHIFT;
        CellActor_SetPosition(actor, &pos);
        if (pos.y >= 0 && pos.y <= 208) {
            CellActor_SetVisible(actor, TRUE);
        } else {
            CellActor_SetVisible(actor, FALSE);
        }
    }
    scroll->pos += scroll->speed;
    GFL_BGSystemMoveBGRequest(3, BG_MOVE_SET_Y, scroll->pos >> FX32_SHIFT);
    GFL_BGSystemMoveBGRequest(7, BG_MOVE_SET_Y, scroll->pos >> FX32_SHIFT);
}

static void MysteryOamMessage_Init(MysteryOamMessage *msg, const MysteryActors *actors, CellActorUnit *unit,
                                   PrintQueue *queue, MessageData *messageData, u32 messageId, Font *font,
                                   HeapID heapId) {
    CellActorSetup setup;

    MI_CpuFill8(msg, 0, sizeof(MysteryOamMessage));
    msg->actors = actors;
    msg->bmpOam = BmpOam_Init(heapId, unit);
    MI_CpuFill8(&setup, 0, sizeof(setup));
    setup.x = 96;
    setup.y = 169;
    setup.priority = 0;
    setup.bgPriority = 0;
    msg->text = MysteryOamText_Create(&setup, 8, 2, actors->palette, 3, 0, msg->bmpOam, queue, heapId);
    MysteryOamText_SetColor(msg->text, PRINT_COLOR(1, 3, 0));
    MysteryOamText_SetAlign(msg->text, 0, 0, 1);
    MysteryOamText_Print(msg->text, messageData, messageId, font);
    CellActor_SetVisible(MysteryActors_GetActor(actors, ACTOR_HINT), TRUE);
}

static void MysteryOamMessage_Exit(MysteryOamMessage *msg) {
    MysteryOamText_Clear(msg->text);
    CellActor_SetVisible(MysteryActors_GetActor(msg->actors, ACTOR_HINT), FALSE);
    MysteryOamText_Delete(msg->text);
    BmpOam_Exit(msg->bmpOam);
    MI_CpuFill8(msg, 0, sizeof(MysteryOamMessage));
}

static BOOL MysteryOamMessage_Update(MysteryOamMessage *msg) {
    return MysteryOamText_Update(msg->text);
}

// The lowest row of the Pokémon's front sprite that has a pixel
static u32 Mystery_GetSpriteBottom(BoxPkm *pkm, HeapID heapId) {
    NNSG2dCharacterData *charData;
    void *buffer;
    u32 bottom = 48;
    BOOL found = FALSE;
    int row;
    int col;
    int y;
    u32 *tile;

    buffer =
        LoadSingleCellSpindaGraphicsByBoxData(&charData, pkm, POKEMON_GRAPHIC_DIRECTION_FRONT, HEAPID_TAIL(heapId));
    PokemonGraphic_CellCharsToImage(charData, HEAPID_TAIL(heapId));
    for (row = 11; row >= 0; row--) {
        for (col = 0; col < 12; col++) {
            tile = (u32 *)charData->pRawData + (row * 12 + col) * 8;
            for (y = 7; y >= 0; y--) {
                if (tile[y] != 0) {
                    if (bottom < y + row * 8) {
                        bottom = y + row * 8;
                    }
                    found = TRUE;
                }
            }
        }
        if (found) {
            break;
        }
    }
    GFL_HeapFree(buffer);
    return bottom;
}

static BOOL Mystery_IsRecvDataValid(const MysteryGiftRecvData *recv, u32 errors) {
    if (MysteryGiftRecvData_CheckCRC(recv) && errors == 0 &&
        (recv->versions == 0 || (recv->versions & (1 << GAME_VERSION)))) {
        return TRUE;
    }
    return FALSE;
}
