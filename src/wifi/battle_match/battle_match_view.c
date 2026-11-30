// The ROM names this file wifibattlematch_view.c.
#include "types.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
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
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nnsys/gfd.h"
#include "pml/pml_pokemon_icon.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_regulation.h"
#include "system/easy_chat/easy_chat_draw.h"
#include "system/game/game_record.h"
#include "system/save_data/save_data_box.h"
#include "system/save_data/save_data_unity_tower.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"
#include "wifi/battle_match/battle_match_live_battle_match_flow.h"
#include "wifi/battle_match/battle_match_view.h"

enum {
    RANK_WINDOW_MODE_TITLE = 0,
    RANK_WINDOW_BATTLE_STYLE = 1,
    RANK_WINDOW_PLAYER_NAME = 2,
    RANK_WINDOW_RATING_LABEL = 3,
    RANK_WINDOW_RATING = 4,
    RANK_WINDOW_MATCH_COUNT_LABEL = 5,
    RANK_WINDOW_MATCH_COUNT = 6,
    RANK_WINDOW_WINS_LABEL = 7,
    RANK_WINDOW_WINS = 8,
    RANK_WINDOW_LOSSES_LABEL = 9,
    RANK_WINDOW_LOSSES = 10,
    RANK_WINDOW_COUNT = 11,
};

enum {
    WIFI_CARD_WINDOW_COMPETITION_NAME = 0,
    WIFI_CARD_WINDOW_DATES = 1,
    WIFI_CARD_WINDOW_PLAYER_NAME = 2,
    WIFI_CARD_WINDOW_RATING_LABEL = 3,
    WIFI_CARD_WINDOW_RATING = 4,
    WIFI_CARD_WINDOW_MATCH_COUNT_LABEL = 5,
    WIFI_CARD_WINDOW_MATCH_COUNT = 6,
    WIFI_CARD_WINDOW_TEAM_LABEL = 7,
    WIFI_CARD_WINDOW_COUNT = 8,
};

enum {
    LIVE_CARD_WINDOW_COMPETITION_NAME = 0,
    LIVE_CARD_WINDOW_DATES = 1,
    LIVE_CARD_WINDOW_PLAYER_NAME = 2,
    LIVE_CARD_WINDOW_WINS_LABEL = 3,
    LIVE_CARD_WINDOW_WINS = 4,
    LIVE_CARD_WINDOW_LOSSES_LABEL = 5,
    LIVE_CARD_WINDOW_LOSSES = 6,
    LIVE_CARD_WINDOW_MATCH_COUNT_LABEL = 7,
    LIVE_CARD_WINDOW_MATCH_COUNT = 8,
    LIVE_CARD_WINDOW_TEAM_LABEL = 9,
    LIVE_CARD_WINDOW_COUNT = 10,
};

enum {
    PARTNER_WINDOW_PLAYER_NAME = 0,
    PARTNER_WINDOW_RECORD_LABEL = 1,
    PARTNER_WINDOW_RECORD = 2,
    PARTNER_WINDOW_LOCATION_LABEL = 3,
    PARTNER_WINDOW_COUNTRY = 4,
    PARTNER_WINDOW_PROVINCE = 5,
    PARTNER_WINDOW_GREETING_LABEL = 6,
    PARTNER_WINDOW_GREETING = 7,
    PARTNER_WINDOW_COUNT = 8,
};

// The backdrop of the Wi-Fi and live competition screens and what they show on it: the digital cards of the players,
// the other player's card, the icon of the link and the list of the team (the file name is the ROM's own string)

#define CARD_WINDOW_MAX 30
#define CARD_ACTOR_COUNT 22
#define CARD_PARTY_COUNT 6
#define CARD_STAR_MAX 5
// The frames that a card takes to slide in or out
#define SLIDE_FRAMES 20

// The cell actors of a card, by index: the Pokémon, the player's badge and mark, the stars of the rank, and the held
// items
// 10 to 13 are CARD_ACTOR_STAR + 1 to 4; 14 is unused
enum {
    CARD_ACTOR_BADGE = 7,
    CARD_ACTOR_MARK,
    CARD_ACTOR_STAR,
    CARD_ACTOR_ITEM = 15,
};

// The resources of the backdrop, by index: its palettes, characters and cells, of the main screen and then of the sub
// screen
enum {
    RESOURCE_PALETTE = 0,
    RESOURCE_CHARS = 2,
    RESOURCE_CELLS = 4,
};

#define TEAM_ACTOR_COUNT 14
#define TEAM_ACTOR_ITEM 7

struct WifiBattleMatchResource {
    u32 res[6];
    // The palette as it is now, and the two palettes that it goes between
    u16 colors[16];
    u16 colorsA[16];
    u16 colorsB[16];
    u16 angle;
};

struct WifiBattleMatchCard {
    u32 windowCount;
    BmpWindow *windows[CARD_WINDOW_MAX];
    PrintWindow printWindows[CARD_WINDOW_MAX];
    CellActor *actors[CARD_ACTOR_COUNT];
    u32 iconChars[CARD_PARTY_COUNT];
    u32 unk1DC;
    u32 iconCells;
    u32 iconPalette;
    u32 badgePalette;
    u32 badgeChars;
    u32 badgeCells;
    u32 itemPalette;
    u32 itemChars;
    u32 itemCells;
    u32 slideCount;
    s16 slideX[CARD_ACTOR_COUNT];
    // The BG of the card, which the one after it is the frame of, and its palettes
    u8 bg;
    u8 palette;
    u8 iconPaletteSlot;
    u8 itemPaletteSlot;
    // CELL_ACTOR_VRAM_MAIN or CELL_ACTOR_VRAM_SUB
    u32 surface;
    TournamentTeam *records;
    u16 heapId;
    CellActorUnit *unit;
};

struct WifiBattleMatchPartnerCard {
    BOOL shown;
    BmpWindow *windows[PARTNER_WINDOW_COUNT];
    PrintWindow printWindows[PARTNER_WINDOW_COUNT];
    CellActor *badge;
    CellActor *stars[CARD_STAR_MAX];
    EasyChatDraw *easyChatDraw;
    u16 badgePalette;
    u16 badgeChars;
    u16 badgeCells;
    u32 slideCount;
    u16 badgeX;
    u16 starX[CARD_STAR_MAX];
    u32 kind;
};

struct WifiBattleMatchLinkIcon {
    CellActor *actors[2];
};

struct WifiBattleMatchTeamList {
    u32 palette;
    u32 chars[CARD_PARTY_COUNT];
    u32 unk1C;
    u32 cells;
    u32 itemPalette;
    u32 itemChars;
    u32 itemCells;
    CellActor *actors[TEAM_ACTOR_COUNT];
    BmpWindow *windows[CARD_PARTY_COUNT];
    PrintWindow printWindows[CARD_PARTY_COUNT];
    u32 slideCount;
    s16 slideX[TEAM_ACTOR_COUNT];
};

static u32 WifiBattleMatchView_GetResource(WifiBattleMatchResource *res, u32 index);
static void WifiBattleMatchView_BlendColor(NNS_GFD_DST_TYPE type, u16 *dst, const u16 *angle, u32 a3, u8 row, u8 index,
                                           u16 colorA, u16 colorB);
static void WifiBattleMatchView_PrintCounts(PrintWindow *printWindow, PrintQueue *queue, Font *font, u32 count1,
                                            u32 count2, HeapID heapId);
static void WifiBattleMatchView_RankCardWindows(WifiBattleMatchCard *card, u32 titleMessage,
                                                const WifiBattleMatchRankInfo *info, PlayerInfo *playerInfo, Font *font,
                                                PrintQueue *printQueue, MessageData *messageData, WordSet *wordSet,
                                                u32 colorKind, HeapID heapId);
static void WifiBattleMatchView_WifiCardWindows(WifiBattleMatchCard *card, u32 ratio,
                                                const WifiBattleMatchWifiCardInfo *info, PlayerInfo *playerInfo,
                                                Font *font, PrintQueue *printQueue, MessageData *messageData,
                                                WordSet *wordSet, HeapID heapId);
static void WifiBattleMatchView_LiveCardWindows(WifiBattleMatchCard *card, const WifiBattleMatchLiveCardInfo *info,
                                                PlayerInfo *playerInfo, Font *font, PrintQueue *printQueue,
                                                MessageData *messageData, WordSet *wordSet, HeapID heapId);
static BOOL WifiBattleMatchView_CardFlush(WifiBattleMatchCard *card, PrintQueue *printQueue);
static void WifiBattleMatchView_CardFreeWindows(WifiBattleMatchCard *card);
static void WifiBattleMatchView_CardLoadIcons(WifiBattleMatchCard *card, CellActorUnit *unit, TournamentTeam *records,
                                              HeapID heapId);
static void WifiBattleMatchView_CardFreeIcons(WifiBattleMatchCard *card);
static void WifiBattleMatchView_CardLoadBadge(WifiBattleMatchCard *card, u32 look, CellActorUnit *unit, HeapID heapId);
static void WifiBattleMatchView_CardFreeBadge(WifiBattleMatchCard *card);
static void WifiBattleMatchView_CardLoadMark(WifiBattleMatchCard *card, CellActorUnit *unit,
                                             WifiBattleMatchResource *res, HeapID heapId);
static void WifiBattleMatchView_CardFreeMark(WifiBattleMatchCard *card);
static void WifiBattleMatchView_CardLoadStars(WifiBattleMatchCard *card, const WifiBattleMatchRankInfo *info,
                                              CellActorUnit *unit, WifiBattleMatchResource *res, HeapID heapId);
static void WifiBattleMatchView_CardFreeStars(WifiBattleMatchCard *card);
static void WifiBattleMatchView_PartnerWindows(WifiBattleMatchPartnerCard *card, const WifiBattleMatchPlayer *data,
                                               Font *font, PrintQueue *printQueue, MessageData *messageData,
                                               WordSet *wordSet, u32 colorKind, HeapID heapId);
static BOOL WifiBattleMatchView_PartnerFlush(WifiBattleMatchPartnerCard *card, PrintQueue *printQueue);
static void WifiBattleMatchView_PartnerFreeWindows(WifiBattleMatchPartnerCard *card);
static void WifiBattleMatchView_PartnerLoadBadge(WifiBattleMatchPartnerCard *card, u32 look, CellActorUnit *unit,
                                                 HeapID heapId);
static void WifiBattleMatchView_PartnerFreeBadge(WifiBattleMatchPartnerCard *card);
static void WifiBattleMatchView_PartnerLoadStars(WifiBattleMatchPartnerCard *card, const WifiBattleMatchPlayer *data,
                                                 CellActorUnit *unit, WifiBattleMatchResource *res, HeapID heapId);
static void WifiBattleMatchView_PartnerFreeStars(WifiBattleMatchPartnerCard *card);
static u32 WifiBattleMatchView_GetStarCount(u32 matchCount, u32 wins, u32 losses);

// The first palette of the badge's colors that each look uses
static const u8 sBadgePaletteStarts[16] = {
    2, 3, 6, 5, 4, 5, 2, 0, 1, 3, 6, 5, 4, 7, 7, 0,
};

// The windows of the Wi-Fi competition's card, of the other player's card, of the live one's card and of the rank
// card, each with its x, y, width and height
static const u8 sPartnerCardRects[8][4] = {
    { 8, 5, 8, 2 },   { 16, 5, 9, 2 },  { 25, 5, 5, 2 },  { 2, 9, 28, 2 },
    { 2, 11, 28, 2 }, { 2, 13, 28, 2 }, { 2, 16, 28, 2 }, { 2, 18, 28, 4 },
};

static const u8 sWifiCardRects[8][4] = {
    { 2, 1, 28, 4 }, { 2, 6, 28, 2 },  { 2, 9, 9, 2 },   { 11, 9, 13, 2 },
    { 25, 9, 5, 2 }, { 9, 12, 15, 2 }, { 24, 12, 6, 2 }, { 5, 18, 28, 2 },
};

static const u8 sLiveCardRects[10][4] = {
    { 2, 1, 28, 4 },   { 2, 6, 28, 2 },  { 2, 9, 9, 2 },   { 10, 9, 12, 2 }, { 25, 9, 5, 2 },
    { 10, 12, 12, 2 }, { 25, 12, 5, 2 }, { 8, 15, 14, 2 }, { 25, 15, 5, 2 }, { 5, 18, 28, 2 },
};

static const u8 sRankCardRects[12][4] = {
    { 2, 4, 26, 2 },  { 9, 7, 21, 2 },  { 9, 9, 21, 2 },  { 2, 12, 20, 2 }, { 25, 12, 5, 2 }, { 2, 15, 20, 2 },
    { 23, 15, 7, 2 }, { 2, 18, 20, 2 }, { 25, 18, 5, 2 }, { 2, 21, 20, 2 }, { 25, 21, 5, 2 }, { 0, 0, 12, 19 },
};

WifiBattleMatchResource *WifiBattleMatchResource_Create(CellActorUnit *unit, u32 kind, HeapID heapId) {
    WifiBattleMatchResource *res =
        GFL_HeapAllocate(heapId, sizeof(WifiBattleMatchResource), FALSE, "wifibattlematch_view.c", 125);
    ArcTool *arc;
    NNSG2dPaletteData *palette;
    void *file;
    u8 *rawData;

    MI_CpuFill8(res, 0, sizeof(WifiBattleMatchResource));
    arc = GFL_ArcSystemCreateFileHandle(ARCID_WIFIBATTLEMATCH, HEAPID_TAIL(heapId));
    GFL_G2DIOLoadArcNCLRDefault(arc, 0, PALTYPE_MAIN_BG, 0, 0, HEAPID_TAIL(heapId));
    GFL_G2DIOLoadArcNCLRDefault(arc, 0, PALTYPE_SUB_BG, 0, 0, HEAPID_TAIL(heapId));
    GFL_BGSystemLoadArcNCGRStatic(arc, 2, 3, 0, 0, FALSE, HEAPID_TAIL(heapId));
    GFL_BGSystemLoadArcNCGRStatic(arc, 2, 7, 0, 0, FALSE, HEAPID_TAIL(heapId));
    WifiBattleMatchResource_LoadBG(res, kind, heapId);
    res->res[RESOURCE_PALETTE + CELL_ACTOR_VRAM_MAIN] =
        CellActorSystem_LoadPltt(arc, 1, CELL_ACTOR_VRAM_MAIN, 0, HEAPID_TAIL(heapId));
    res->res[RESOURCE_CHARS + CELL_ACTOR_VRAM_MAIN] =
        CellActorSystem_LoadChars(arc, 3, FALSE, CELL_ACTOR_VRAM_MAIN, HEAPID_TAIL(heapId));
    res->res[RESOURCE_CELLS + CELL_ACTOR_VRAM_MAIN] = CellActorSystem_LoadCellAnims(arc, 4, 11, HEAPID_TAIL(heapId));
    res->res[RESOURCE_PALETTE + CELL_ACTOR_VRAM_SUB] =
        CellActorSystem_LoadPltt(arc, 1, CELL_ACTOR_VRAM_SUB, 0, HEAPID_TAIL(heapId));
    res->res[RESOURCE_CHARS + CELL_ACTOR_VRAM_SUB] =
        CellActorSystem_LoadChars(arc, 3, FALSE, CELL_ACTOR_VRAM_SUB, HEAPID_TAIL(heapId));
    res->res[RESOURCE_CELLS + CELL_ACTOR_VRAM_SUB] = CellActorSystem_LoadCellAnims(arc, 4, 11, HEAPID_TAIL(heapId));
    file = GFL_G2DIOReadNCLRArc(arc, 0, &palette, heapId);
    rawData = palette->pRawData;
    MI_CpuCopy8(rawData, res->colorsA, sizeof(res->colorsA));
    MI_CpuCopy8(rawData + 0x120, res->colorsB, sizeof(res->colorsB));
    GFL_HeapFree(file);
    GFL_ArcToolFree(arc);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_MAIN_BG, 0x1e0, 0x20, HEAPID_TAIL(heapId));
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_SUB_BG, 0x1e0, 0x20, HEAPID_TAIL(heapId));
    GFL_BGSystemFillChar(0, 0, 1, 0);
    LoadSystemMessageBox(0, 1, 13, 0, HEAPID_TAIL(heapId));
    LoadSystemMessageBox(0, 10, 14, 0, HEAPID_TAIL(heapId));
    GFL_BGSystemMoveBG(2, BG_MOVE_SET_X, -256);
    GFL_BGSystemMoveBG(1, BG_MOVE_SET_X, -256);
    GFL_BGSystemMoveBG(6, BG_MOVE_SET_X, -256);
    GFL_BGSystemMoveBG(5, BG_MOVE_SET_X, -256);
    return res;
}

void WifiBattleMatchResource_Free(WifiBattleMatchResource *res) {
    CellActorSystem_FreePltt(res->res[RESOURCE_PALETTE + CELL_ACTOR_VRAM_MAIN]);
    CellActorSystem_FreeChars(res->res[RESOURCE_CHARS + CELL_ACTOR_VRAM_MAIN]);
    CellActorSystem_FreeCellAnims(res->res[RESOURCE_CELLS + CELL_ACTOR_VRAM_MAIN]);
    CellActorSystem_FreePltt(res->res[RESOURCE_PALETTE + CELL_ACTOR_VRAM_SUB]);
    CellActorSystem_FreeChars(res->res[RESOURCE_CHARS + CELL_ACTOR_VRAM_SUB]);
    CellActorSystem_FreeCellAnims(res->res[RESOURCE_CELLS + CELL_ACTOR_VRAM_SUB]);
    GFL_BGSystemFreeFilledChar(0, 1, 0);
    GFL_HeapFree(res);
}

void WifiBattleMatchResource_LoadBG(WifiBattleMatchResource *res, u32 kind, HeapID heapId) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_WIFIBATTLEMATCH, HEAPID_TAIL(heapId));

    loadBGScreenToVramByFileNoReserveNegAlign(arc, 5, 3, 0, 0, FALSE, HEAPID_TAIL(heapId));
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 6, 7, 0, 0, FALSE, HEAPID_TAIL(heapId));
    switch (kind) {
    case WIFIBATTLEMATCH_BG_RANDOM:
        loadBGScreenToVramByFileNoReserveNegAlign(arc, 8, 6, 0, 0, FALSE, HEAPID_TAIL(heapId));
        break;
    case WIFIBATTLEMATCH_BG_CARD:
        loadBGScreenToVramByFileNoReserveNegAlign(arc, 10, 2, 0, 0, FALSE, HEAPID_TAIL(heapId));
        break;
    case WIFIBATTLEMATCH_BG_WIFI_COMPETITION:
    case WIFIBATTLEMATCH_BG_CHAMPIONSHIP:
        loadBGScreenToVramByFileNoReserveNegAlign(arc, 10, 6, 0, 0, FALSE, HEAPID_TAIL(heapId));
        break;
    }
    GFL_BGSystemMoveBG(2, BG_MOVE_SET_X, -256);
    GFL_BGSystemMoveBG(1, BG_MOVE_SET_X, -256);
    GFL_BGSystemMoveBG(6, BG_MOVE_SET_X, -256);
    GFL_BGSystemMoveBG(5, BG_MOVE_SET_X, -256);
    GFL_ArcToolFree(arc);
}

static u32 WifiBattleMatchView_GetResource(WifiBattleMatchResource *res, u32 index) {
    return res->res[index];
}

void WifiBattleMatchResource_Update(WifiBattleMatchResource *res) {
    // The palette rows that are blended: the first of the BGs and the third of the main screen's OBJs
    static const u8 sRows[2] = { 0, 2 };
    int i;

    if (res->angle + 0x200 >= 0x10000) {
        res->angle = res->angle - 0xfe00;
    } else {
        res->angle += 0x200;
    }
    for (i = 0; i < 16; i++) {
        WifiBattleMatchView_BlendColor(NNS_GFD_DST_2D_BG_PLTT_MAIN, &res->colors[i], &res->angle, 0, sRows[0], i,
                                       res->colorsA[i], res->colorsB[i]);
        WifiBattleMatchView_BlendColor(NNS_GFD_DST_2D_BG_PLTT_SUB, &res->colors[i], &res->angle, 0, sRows[0], i,
                                       res->colorsA[i], res->colorsB[i]);
        WifiBattleMatchView_BlendColor(NNS_GFD_DST_2D_OBJ_PLTT_MAIN, &res->colors[i], &res->angle, 0, sRows[1], i,
                                       res->colorsA[i], res->colorsB[i]);
    }
}

// Blends two colors by the angle, and queues the result for a palette
static void WifiBattleMatchView_BlendColor(NNS_GFD_DST_TYPE type, u16 *dst, const u16 *angle, u32 a3, u8 row, u8 index,
                                           u16 colorA, u16 colorB) {
    fx16 ratio = (FX_CosIdx(*angle) + FX32_ONE) / 2;
    u8 redA = colorA & 0x1f;
    u8 greenA = (colorA & 0x3e0) >> 5;
    u8 blueA = (colorA & 0x7c00) >> 10;
    u8 redB = colorB & 0x1f;
    u8 greenB = (colorB & 0x3e0) >> 5;
    u8 blueB = (colorB & 0x7c00) >> 10;
    u8 red = redA + ((redB - redA) * ratio >> 12);
    u8 green = greenA + ((greenB - greenA) * ratio >> 12);
    u8 blue = blueA + ((blueB - blueA) * ratio >> 12);

    *dst = red | (green << 5) | (blue << 10);
    NNS_GfdRegisterNewVramTransferTask(type, row * 0x20 + index * 2, dst, 2);
}

// Prints two numbers with a message between them, ending at the right of the window
static void WifiBattleMatchView_PrintCounts(PrintWindow *printWindow, PrintQueue *queue, Font *font, u32 count1,
                                            u32 count2, HeapID heapId) {
    MessageData *messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_FRACTION, heapId);
    WordSet *wordSet = GFL_WordSetSystemCreateDefault(heapId);
    StringBuf *text = GFL_StringBufCreate(0x20, heapId);
    u16 right = BmpWindow_GetSizeX(printWindow->window) * 8;
    // Where the second number and the message between the numbers start
    int count2X;
    int middleX;
    u16 width;
    StringBuf *format;

    format = GFL_MessageDataLoadStringBufferNew(messageData, 2);
    WordSetNumber(wordSet, 0, count2, 8, 0, TRUE);
    GFL_WordSetFormatStringBuffer(wordSet, text, format);
    width = GFL_FontGetBlockWidth(text, font, 0);
    count2X = right - width;
    PrintWindow_PrintNoColor(printWindow, queue, count2X, 0, text, font);
    GFL_StringBufFree(format);

    format = GFL_MessageDataLoadStringBufferNew(messageData, 0);
    width = GFL_FontGetBlockWidth(format, font, 0);
    middleX = count2X - width;
    PrintWindow_PrintNoColor(printWindow, queue, middleX, 0, format, font);
    GFL_StringBufFree(format);

    format = GFL_MessageDataLoadStringBufferNew(messageData, 1);
    WordSetNumber(wordSet, 0, count1, 8, 0, TRUE);
    GFL_WordSetFormatStringBuffer(wordSet, text, format);
    width = GFL_FontGetBlockWidth(text, font, 0);
    PrintWindow_PrintNoColor(printWindow, queue, middleX - width, 0, text, font);
    GFL_StringBufFree(format);
    GFL_StringBufFree(text);
    GFL_WordSetSystemFree(wordSet);
    GFL_MessageDataFree(messageData);
}

WifiBattleMatchCard *WifiBattleMatchRankCard_Create(const WifiBattleMatchRankInfo *info, u32 titleMessage,
                                                    PlayerInfo *playerInfo, CellActorUnit *unit,
                                                    WifiBattleMatchResource *res, Font *font, PrintQueue *printQueue,
                                                    MessageData *messageData, WordSet *wordSet, HeapID heapId) {
    WifiBattleMatchCard *card =
        GFL_HeapAllocate(heapId, sizeof(WifiBattleMatchCard), FALSE, "wifibattlematch_view.c", 553);
    CellActorPosition pos;
    u32 stars;
    u32 colorKind;

    MI_CpuFill8(card, 0, sizeof(WifiBattleMatchCard));
    card->bg = 5;
    card->palette = 15;
    card->iconPaletteSlot = 3;
    card->itemPaletteSlot = 7;
    card->surface = CELL_ACTOR_VRAM_SUB;
    G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_PLANEMASK_BG2, GX_PLANEMASK_BG3, 15, 3);
    colorKind = 1;
    stars = WifiBattleMatchView_GetStarCount(info->matchCount, info->wins, info->losses);
    if (stars != CARD_STAR_MAX) {
        colorKind = 0;
    }
    WifiBattleMatchView_RankCardWindows(card, titleMessage, info, playerInfo, font, printQueue, messageData, wordSet,
                                        colorKind, heapId);
    WifiBattleMatchView_CardLoadBadge(card, info->look, unit, heapId);
    pos.x = 0x120;
    pos.y = 0x44;
    CellActor_SetSurfacePosition(card->actors[CARD_ACTOR_BADGE], &pos, CELL_ACTOR_VRAM_SUB);
    WifiBattleMatchView_CardLoadStars(card, info, unit, res, heapId);
    GFL_BGSystemSetScriptPaletteNumber(6, 0, 0, 32, 6, 1);
    GFL_BGSystemSetScriptPaletteNumber(6, 0, 6, 32, 18, stars + 3);
    GFL_BGSystemLoadScript(6);
    G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_PLANEMASK_BG2, GX_PLANEMASK_BG3, 15, 3);
    return card;
}

void WifiBattleMatchRankCard_Free(WifiBattleMatchCard *card) {
    G2S_BlendNone();
    WifiBattleMatchView_CardFreeStars(card);
    WifiBattleMatchView_CardFreeBadge(card);
    WifiBattleMatchView_CardFreeWindows(card);
    GFL_HeapFree(card);
}

WifiBattleMatchCard *WifiBattleMatchWifiCard_Create(const WifiBattleMatchWifiCardInfo *info, u32 ratio,
                                                    PlayerInfo *playerInfo, CellActorUnit *unit,
                                                    WifiBattleMatchResource *res, Font *font, PrintQueue *printQueue,
                                                    MessageData *messageData, WordSet *wordSet, TournamentTeam *records,
                                                    BOOL main, HeapID heapId) {
    WifiBattleMatchCard *card =
        GFL_HeapAllocate(heapId, sizeof(WifiBattleMatchCard), FALSE, "wifibattlematch_view.c", 639);
    CellActorPosition pos;
    u32 frameBG;

    MI_CpuFill8(card, 0, sizeof(WifiBattleMatchCard));
    card->records = records;
    card->heapId = heapId;
    card->unit = unit;
    if (main) {
        frameBG = 2;
        card->bg = 1;
        card->palette = 15;
        card->iconPaletteSlot = 5;
        card->itemPaletteSlot = 9;
        card->surface = CELL_ACTOR_VRAM_MAIN;
        G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_PLANEMASK_BG2, GX_PLANEMASK_BG3, 15, 3);
    } else {
        frameBG = 6;
        card->bg = 5;
        card->palette = 15;
        card->iconPaletteSlot = 3;
        card->itemPaletteSlot = 7;
        card->surface = CELL_ACTOR_VRAM_SUB;
        G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_PLANEMASK_BG2, GX_PLANEMASK_BG3, 15, 3);
    }
    switch (info->variant) {
    case 0:
        GFL_BGSystemSetScriptPaletteNumber(frameBG, 0, 0, 32, 5, 1);
        GFL_BGSystemSetScriptPaletteNumber(frameBG, 0, 5, 32, 18, 3);
        GFL_BGSystemLoadScript(frameBG);
        break;
    case 1:
        GFL_BGSystemSetScriptPaletteNumber(frameBG, 0, 0, 32, 5, 1);
        GFL_BGSystemSetScriptPaletteNumber(frameBG, 0, 5, 32, 18, 7);
        GFL_BGSystemLoadScript(frameBG);
        break;
    }
    WifiBattleMatchView_WifiCardWindows(card, ratio, info, playerInfo, font, printQueue, messageData, wordSet, heapId);
    WifiBattleMatchView_CardLoadIcons(card, unit, records, heapId);
    WifiBattleMatchView_CardLoadBadge(card, info->look, unit, heapId);
    pos.x = 0x120;
    pos.y = 0x6e;
    CellActor_SetSurfacePosition(card->actors[CARD_ACTOR_BADGE], &pos, card->surface);
    WifiBattleMatchView_CardLoadMark(card, unit, res, heapId);
    return card;
}

void WifiBattleMatchWifiCard_Free(WifiBattleMatchCard *card) {
    G2S_BlendNone();
    WifiBattleMatchView_CardFreeMark(card);
    WifiBattleMatchView_CardFreeBadge(card);
    WifiBattleMatchView_CardFreeIcons(card);
    WifiBattleMatchView_CardFreeWindows(card);
    GFL_HeapFree(card);
}

void WifiBattleMatchWifiCard_ShowPage(WifiBattleMatchCard *card, u32 page, MessageData *messageData,
                                      PrintQueue *printQueue, Font *font, HeapID heapId) {
#ifdef BUGFIX
    StringBuf *text = NULL;
#else
    StringBuf *text;
#endif
    CellActorPosition pos;
    s32 x;
    int i;

    GFL_BitmapFill(BmpWindow_GetBitmap(card->windows[WIFI_CARD_WINDOW_TEAM_LABEL]), 0);
    WifiBattleMatchView_CardFreeIcons(card);
    WifiBattleMatchView_CardLoadIcons(card, card->unit, card->records, card->heapId);
    x = 32 - GFL_BGSystemGetBGOffsetX(card->bg);
    for (i = 0; i < CARD_PARTY_COUNT; i++) {
        pos.y = 168;
        pos.x = x + i * 32;
        if (card->actors[i] != NULL) {
            CellActor_SetSurfacePosition(card->actors[i], &pos, card->surface);
        }
        if (card->actors[CARD_ACTOR_ITEM + i] != NULL) {
            pos.x += 12;
            pos.y += 8;
            CellActor_SetSurfacePosition(card->actors[CARD_ACTOR_ITEM + i], &pos, card->surface);
        }
    }
    switch (page) {
    case WIFIBATTLEMATCH_CARD_PAGE_REGISTERED:
        for (i = 0; i < CARD_PARTY_COUNT; i++) {
            if (card->actors[CARD_ACTOR_ITEM + i] != NULL) {
                CellActor_SetVisible(card->actors[CARD_ACTOR_ITEM + i], TRUE);
            }
            if (card->actors[i] != NULL) {
                CellActor_SetVisible(card->actors[i], TRUE);
            }
        }
        CellActor_SetVisible(card->actors[CARD_ACTOR_MARK], TRUE);
        text = GFL_MessageDataLoadStringBufferNew(messageData, 17);
        PrintWindow_Print(&card->printWindows[WIFI_CARD_WINDOW_TEAM_LABEL], printQueue, 0, 0, text, font,
                          PRINT_COLOR(15, 2, 0));
        break;
    case WIFIBATTLEMATCH_CARD_PAGE_UNREGISTERED:
        for (i = 0; i < CARD_PARTY_COUNT; i++) {
            if (card->actors[CARD_ACTOR_ITEM + i] != NULL) {
                CellActor_SetVisible(card->actors[CARD_ACTOR_ITEM + i], TRUE);
            }
            if (card->actors[i] != NULL) {
                CellActor_SetVisible(card->actors[i], TRUE);
            }
        }
        CellActor_SetVisible(card->actors[CARD_ACTOR_MARK], FALSE);
        text = GFL_MessageDataLoadStringBufferNew(messageData, 18);
        PrintWindow_Print(&card->printWindows[WIFI_CARD_WINDOW_TEAM_LABEL], printQueue, 0, 0, text, font,
                          PRINT_COLOR(15, 2, 0));
        break;
    case WIFIBATTLEMATCH_CARD_PAGE_EMPTY:
        for (i = 0; i < CARD_PARTY_COUNT; i++) {
            if (card->actors[CARD_ACTOR_ITEM + i] != NULL) {
                CellActor_SetVisible(card->actors[CARD_ACTOR_ITEM + i], FALSE);
            }
            if (card->actors[i] != NULL) {
                CellActor_SetVisible(card->actors[i], FALSE);
            }
        }
        CellActor_SetVisible(card->actors[CARD_ACTOR_MARK], FALSE);
        text = GFL_MessageDataLoadStringBufferNew(messageData, 19);
        PrintWindow_Print(&card->printWindows[WIFI_CARD_WINDOW_TEAM_LABEL], printQueue, 0, 0, text, font,
                          PRINT_COLOR(15, 2, 0));
        break;
    }
#ifdef BUGFIX
    if (text != NULL) {
        GFL_StringBufFree(text);
    }
#else
    // BUG: text is not set when the page is not 0 to 2
    GFL_StringBufFree(text);
#endif
}

WifiBattleMatchCard *WifiBattleMatchLiveCard_Create(const WifiBattleMatchLiveCardInfo *info, PlayerInfo *playerInfo,
                                                    CellActorUnit *unit, WifiBattleMatchResource *res, Font *font,
                                                    PrintQueue *printQueue, MessageData *messageData, WordSet *wordSet,
                                                    TournamentTeam *records, BOOL main, HeapID heapId) {
    WifiBattleMatchCard *card =
        GFL_HeapAllocate(heapId, sizeof(WifiBattleMatchCard), FALSE, "wifibattlematch_view.c", 852);
    CellActorPosition pos;
    u32 frameBG;

    MI_CpuFill8(card, 0, sizeof(WifiBattleMatchCard));
    card->records = records;
    card->heapId = heapId;
    card->unit = unit;
    if (main) {
        frameBG = 2;
        card->bg = 1;
        card->palette = 15;
        card->iconPaletteSlot = 5;
        card->itemPaletteSlot = 9;
        card->surface = CELL_ACTOR_VRAM_MAIN;
        G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_PLANEMASK_BG2, GX_PLANEMASK_BG3, 15, 3);
    } else {
        frameBG = 6;
        card->bg = 5;
        card->palette = 15;
        card->iconPaletteSlot = 3;
        card->itemPaletteSlot = 7;
        card->surface = CELL_ACTOR_VRAM_SUB;
        G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_PLANEMASK_BG2, GX_PLANEMASK_BG3, 15, 3);
    }
    switch (info->variant) {
    case 0:
        GFL_BGSystemSetScriptPaletteNumber(frameBG, 0, 0, 32, 5, 1);
        GFL_BGSystemSetScriptPaletteNumber(frameBG, 0, 5, 32, 18, 3);
        GFL_BGSystemLoadScript(frameBG);
        break;
    case 1:
        GFL_BGSystemSetScriptPaletteNumber(frameBG, 0, 0, 32, 5, 1);
        GFL_BGSystemSetScriptPaletteNumber(frameBG, 0, 5, 32, 18, 7);
        GFL_BGSystemLoadScript(frameBG);
        break;
    }
    WifiBattleMatchView_LiveCardWindows(card, info, playerInfo, font, printQueue, messageData, wordSet, heapId);
    WifiBattleMatchView_CardLoadIcons(card, unit, records, heapId);
    WifiBattleMatchView_CardLoadBadge(card, info->look, unit, heapId);
    pos.x = 0x120;
    pos.y = 0x6e;
    CellActor_SetSurfacePosition(card->actors[CARD_ACTOR_BADGE], &pos, card->surface);
    WifiBattleMatchView_CardLoadMark(card, unit, res, heapId);
    return card;
}

void WifiBattleMatchLiveCard_Free(WifiBattleMatchCard *card) {
    G2S_BlendNone();
    WifiBattleMatchView_CardFreeMark(card);
    WifiBattleMatchView_CardFreeBadge(card);
    WifiBattleMatchView_CardFreeIcons(card);
    WifiBattleMatchView_CardFreeWindows(card);
    GFL_HeapFree(card);
}

void WifiBattleMatchLiveCard_ShowPage(WifiBattleMatchCard *card, u32 page, MessageData *messageData,
                                      PrintQueue *printQueue, Font *font, HeapID heapId) {
#ifdef BUGFIX
    StringBuf *text = NULL;
#else
    StringBuf *text;
#endif
    CellActorPosition pos;
    s32 x;
    int i;

    GFL_BitmapFill(BmpWindow_GetBitmap(card->windows[LIVE_CARD_WINDOW_TEAM_LABEL]), 0);
    WifiBattleMatchView_CardFreeIcons(card);
    WifiBattleMatchView_CardLoadIcons(card, card->unit, card->records, card->heapId);
    x = 32 - GFL_BGSystemGetBGOffsetX(card->bg);
    for (i = 0; i < CARD_PARTY_COUNT; i++) {
        pos.y = 168;
        pos.x = x + i * 32;
        if (card->actors[i] != NULL) {
            CellActor_SetSurfacePosition(card->actors[i], &pos, card->surface);
        }
        if (card->actors[CARD_ACTOR_ITEM + i] != NULL) {
            pos.x += 12;
            pos.y += 8;
            CellActor_SetSurfacePosition(card->actors[CARD_ACTOR_ITEM + i], &pos, card->surface);
        }
    }
    switch (page) {
    case WIFIBATTLEMATCH_CARD_PAGE_REGISTERED:
        for (i = 0; i < CARD_PARTY_COUNT; i++) {
            if (card->actors[CARD_ACTOR_ITEM + i] != NULL) {
                CellActor_SetVisible(card->actors[CARD_ACTOR_ITEM + i], TRUE);
            }
            if (card->actors[i] != NULL) {
                CellActor_SetVisible(card->actors[i], TRUE);
            }
        }
        CellActor_SetVisible(card->actors[CARD_ACTOR_MARK], TRUE);
        text = GFL_MessageDataLoadStringBufferNew(messageData, 17);
        PrintWindow_Print(&card->printWindows[LIVE_CARD_WINDOW_TEAM_LABEL], printQueue, 0, 0, text, font,
                          PRINT_COLOR(15, 2, 0));
        break;
    case WIFIBATTLEMATCH_CARD_PAGE_UNREGISTERED:
        for (i = 0; i < CARD_PARTY_COUNT; i++) {
            if (card->actors[CARD_ACTOR_ITEM + i] != NULL) {
                CellActor_SetVisible(card->actors[CARD_ACTOR_ITEM + i], TRUE);
            }
            if (card->actors[i] != NULL) {
                CellActor_SetVisible(card->actors[i], TRUE);
            }
        }
        CellActor_SetVisible(card->actors[CARD_ACTOR_MARK], FALSE);
        text = GFL_MessageDataLoadStringBufferNew(messageData, 18);
        PrintWindow_Print(&card->printWindows[LIVE_CARD_WINDOW_TEAM_LABEL], printQueue, 0, 0, text, font,
                          PRINT_COLOR(15, 2, 0));
        break;
    case WIFIBATTLEMATCH_CARD_PAGE_EMPTY:
        for (i = 0; i < CARD_PARTY_COUNT; i++) {
            if (card->actors[CARD_ACTOR_ITEM + i] != NULL) {
                CellActor_SetVisible(card->actors[CARD_ACTOR_ITEM + i], FALSE);
            }
            if (card->actors[i] != NULL) {
                CellActor_SetVisible(card->actors[i], FALSE);
            }
        }
        CellActor_SetVisible(card->actors[CARD_ACTOR_MARK], FALSE);
        text = GFL_MessageDataLoadStringBufferNew(messageData, 19);
        PrintWindow_Print(&card->printWindows[LIVE_CARD_WINDOW_TEAM_LABEL], printQueue, 0, 0, text, font,
                          PRINT_COLOR(15, 2, 0));
        break;
    }
#ifdef BUGFIX
    if (text != NULL) {
        GFL_StringBufFree(text);
    }
#else
    // BUG: text is not set when the page is not 0 to 2
    GFL_StringBufFree(text);
#endif
}

BOOL WifiBattleMatchCard_Flush(WifiBattleMatchCard *card, PrintQueue *printQueue) {
    return WifiBattleMatchView_CardFlush(card, printQueue);
}

BOOL WifiBattleMatchCard_SlideIn(WifiBattleMatchCard *card) {
    BOOL done;
    s32 offset;
    CellActorPosition start;
    CellActorPosition pos;
    int i;

    if (GFL_BGSystemGetBGOffsetX(card->bg) == 0) {
        return TRUE;
    }
    done = FALSE;
    if (card->slideCount == 0) {
        for (i = 0; i < CARD_ACTOR_COUNT; i++) {
            if (card->actors[i] != NULL) {
                CellActor_GetSurfacePosition(card->actors[i], &start, card->surface);
                card->slideX[i] = start.x;
            }
        }
        GFL_SoundSEPlay(SEQ_SE_SYS_75);
    }
    offset = (card->slideCount << 8) / SLIDE_FRAMES - 256;
    for (i = 0; i < CARD_ACTOR_COUNT; i++) {
        if (card->actors[i] != NULL) {
            CellActor_GetSurfacePosition(card->actors[i], &pos, card->surface);
            pos.x = card->slideX[i] - (card->slideCount << 8) / SLIDE_FRAMES;
            CellActor_SetSurfacePosition(card->actors[i], &pos, card->surface);
        }
    }
    if (card->slideCount++ >= SLIDE_FRAMES) {
        offset = 0;
        card->slideCount = 0;
        done = TRUE;
    }
    GFL_BGSystemMoveBGRequest(card->bg + 1, BG_MOVE_SET_X, offset);
    GFL_BGSystemMoveBGRequest(card->bg, BG_MOVE_SET_X, offset);
    return done;
}

BOOL WifiBattleMatchCard_SlideOut(WifiBattleMatchCard *card) {
    BOOL done = FALSE;
    s32 offset;
    CellActorPosition start;
    CellActorPosition pos;
    int i;

    if (card->slideCount == 0) {
        for (i = 0; i < CARD_ACTOR_COUNT; i++) {
            if (card->actors[i] != NULL) {
                CellActor_GetSurfacePosition(card->actors[i], &start, card->surface);
                card->slideX[i] = start.x;
            }
        }
        GFL_SoundSEPlay(SEQ_SE_SYS_75);
    }
    offset = (card->slideCount << 8) / SLIDE_FRAMES;
    for (i = 0; i < CARD_ACTOR_COUNT; i++) {
        if (card->actors[i] != NULL) {
            CellActor_GetSurfacePosition(card->actors[i], &pos, card->surface);
            pos.x = card->slideX[i] - (card->slideCount << 8) / SLIDE_FRAMES;
            CellActor_SetSurfacePosition(card->actors[i], &pos, card->surface);
        }
    }
    if (card->slideCount++ >= SLIDE_FRAMES) {
        offset = 256;
        card->slideCount = 0;
        done = TRUE;
    }
    GFL_BGSystemMoveBGRequest(card->bg + 1, BG_MOVE_SET_X, offset);
    GFL_BGSystemMoveBGRequest(card->bg, BG_MOVE_SET_X, offset);
    return done;
}

static void WifiBattleMatchView_RankCardWindows(WifiBattleMatchCard *card, u32 titleMessage,
                                                const WifiBattleMatchRankInfo *info, PlayerInfo *playerInfo, Font *font,
                                                PrintQueue *printQueue, MessageData *messageData, WordSet *wordSet,
                                                u32 colorKind, HeapID heapId) {
    StringBuf *format;
    StringBuf *text;
    u32 i;
    int j;
    BOOL draw;
    u16 color;
    BmpWindow *window;

    card->windowCount = RANK_WINDOW_COUNT;
    for (i = 0; i < card->windowCount; i++) {
        card->windows[i] = BmpWindow_CreateDynamic(5, sRankCardRects[i][0], sRankCardRects[i][1], sRankCardRects[i][2],
                                                   sRankCardRects[i][3], 15, TRUE);
        GFL_BitmapFill(BmpWindow_GetBitmap(card->windows[i]), 0);
        window = card->windows[i];
        BmpWindow_FlushChar(window);
        BmpWindow_FlushMap(window);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(window));
        if (card->windows[i] != NULL) {
            PrintWindow_Init(&card->printWindows[i], card->windows[i]);
        }
    }
    format = GFL_StringBufCreate(128, heapId);
    text = GFL_StringBufCreate(128, heapId);
    for (j = 0; j < RANK_WINDOW_COUNT; j++) {
        color = colorKind == 1 ? PRINT_COLOR(15, 2, 0) : PRINT_COLOR(1, 2, 0);
        draw = TRUE;

        switch (j) {
        case RANK_WINDOW_MODE_TITLE:
            GFL_MessageDataLoadStringBuffer(messageData, titleMessage, text);
            color = PRINT_COLOR(15, 2, 0);
            break;
        case RANK_WINDOW_BATTLE_STYLE:
            GFL_MessageDataLoadStringBuffer(messageData, info->titleMessage + 2, text);
            color = PRINT_COLOR(15, 2, 0);
            break;
        case RANK_WINDOW_PLAYER_NAME:
            GFL_MessageDataLoadStringBuffer(messageData, 7, format);
            copyVarForText(wordSet, 0, playerInfo);
            GFL_WordSetFormatStringBuffer(wordSet, text, format);
            color = PRINT_COLOR(15, 2, 0);
            break;
        case RANK_WINDOW_RATING_LABEL:
            if (titleMessage != 0) {
                GFL_MessageDataLoadStringBuffer(messageData, 8, text);
            } else {
                draw = FALSE;
            }
            break;
        case RANK_WINDOW_RATING:
            if (titleMessage != 0) {
                GFL_MessageDataLoadStringBuffer(messageData, 9, format);
                WordSetNumber(wordSet, 0, info->rating, 4, 1, TRUE);
                GFL_WordSetFormatStringBuffer(wordSet, text, format);
            } else {
                draw = FALSE;
            }
            break;
        case RANK_WINDOW_MATCH_COUNT_LABEL:
            GFL_MessageDataLoadStringBuffer(messageData, 10, text);
            break;
        case RANK_WINDOW_MATCH_COUNT:
            GFL_MessageDataLoadStringBuffer(messageData, 11, format);
            WordSetNumber(wordSet, 0, info->matchCount, 6, 1, TRUE);
            GFL_WordSetFormatStringBuffer(wordSet, text, format);
            break;
        case RANK_WINDOW_WINS_LABEL:
            GFL_MessageDataLoadStringBuffer(messageData, 12, text);
            break;
        case RANK_WINDOW_WINS:
            GFL_MessageDataLoadStringBuffer(messageData, 13, format);
            WordSetNumber(wordSet, 0, info->wins, 5, 1, TRUE);
            GFL_WordSetFormatStringBuffer(wordSet, text, format);
            break;
        case RANK_WINDOW_LOSSES_LABEL:
            GFL_MessageDataLoadStringBuffer(messageData, 14, text);
            break;
        case RANK_WINDOW_LOSSES:
            GFL_MessageDataLoadStringBuffer(messageData, 15, format);
            WordSetNumber(wordSet, 0, info->losses, 5, 1, TRUE);
            GFL_WordSetFormatStringBuffer(wordSet, text, format);
            break;
        }
        if (draw) {
            PrintWindow_Print(&card->printWindows[j], printQueue, 0, 0, text, font, color);
        }
    }
    GFL_StringBufFree(format);
    GFL_StringBufFree(text);
}

static void WifiBattleMatchView_WifiCardWindows(WifiBattleMatchCard *card, u32 ratio,
                                                const WifiBattleMatchWifiCardInfo *info, PlayerInfo *playerInfo,
                                                Font *font, PrintQueue *printQueue, MessageData *messageData,
                                                WordSet *wordSet, HeapID heapId) {
    StringBuf *format;
    StringBuf *text;
    u32 i;
    int j;
    BOOL draw;
    u16 color;
    BmpWindow *window;

    card->windowCount = WIFI_CARD_WINDOW_COUNT;
    for (i = 0; i < card->windowCount; i++) {
        card->windows[i] = BmpWindow_CreateDynamic(card->bg, sWifiCardRects[i][0], sWifiCardRects[i][1],
                                                   sWifiCardRects[i][2], sWifiCardRects[i][3], card->palette, TRUE);
        GFL_BitmapFill(BmpWindow_GetBitmap(card->windows[i]), 0);
        window = card->windows[i];
        BmpWindow_FlushChar(window);
        BmpWindow_FlushMap(window);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(window));
        if (card->windows[i] != NULL) {
            PrintWindow_Init(&card->printWindows[i], card->windows[i]);
        }
    }
    format = GFL_StringBufCreate(128, heapId);
    text = GFL_StringBufCreate(128, heapId);
    for (j = 0; j < WIFI_CARD_WINDOW_COUNT; j++) {
        draw = TRUE;
        color = PRINT_COLOR(1, 2, 0);

        switch (j) {
        case WIFI_CARD_WINDOW_COMPETITION_NAME:
            GFL_StringBufLoadString(text, (const u16 *)info->data);
            color = PRINT_COLOR(15, 2, 0);
            break;
        case WIFI_CARD_WINDOW_DATES: {
            u32 start = info->startDate;
            u32 end = info->endDate;

            GFL_MessageDataLoadStringBuffer(messageData, 16, format);
            WordSetNumber(wordSet, 0, (u16)(2000 + (u8)(start >> 24)), 4, 0, TRUE);
            loadMonthToStringBuffer(wordSet, 1, (u8)(start >> 16));
            WordSetNumber(wordSet, 2, (u8)(start >> 8), 2, 0, TRUE);
            WordSetNumber(wordSet, 3, (u16)(2000 + (u8)(end >> 24)), 4, 0, TRUE);
            loadMonthToStringBuffer(wordSet, 4, (u8)(end >> 16));
            WordSetNumber(wordSet, 5, (u8)(end >> 8), 2, 0, TRUE);
            GFL_WordSetFormatStringBuffer(wordSet, text, format);
            color = PRINT_COLOR(15, 2, 0);
            break;
        }
        case WIFI_CARD_WINDOW_PLAYER_NAME:
            textCopy(playerInfo->name, text);
            color = PRINT_COLOR(15, 2, 0);
            break;
        case WIFI_CARD_WINDOW_RATING_LABEL:
            GFL_MessageDataLoadStringBuffer(messageData, 8, text);
            break;
        case WIFI_CARD_WINDOW_RATING:
            GFL_MessageDataLoadStringBuffer(messageData, 9, format);
            WordSetNumber(wordSet, 0, info->rating, 4, 1, TRUE);
            GFL_WordSetFormatStringBuffer(wordSet, text, format);
            break;
        case WIFI_CARD_WINDOW_MATCH_COUNT_LABEL:
            GFL_MessageDataLoadStringBuffer(messageData, 10, text);
            break;
        case WIFI_CARD_WINDOW_MATCH_COUNT:
            if (ratio != 0) {
                WifiBattleMatchView_PrintCounts(&card->printWindows[j], printQueue, font, info->matchCount,
                                                info->maxBattles, heapId);
                draw = FALSE;
            } else {
                GFL_MessageDataLoadStringBuffer(messageData, 11, format);
                WordSetNumber(wordSet, 0, info->matchCount, 6, 1, TRUE);
                GFL_WordSetFormatStringBuffer(wordSet, text, format);
            }
            break;
        case WIFI_CARD_WINDOW_TEAM_LABEL:
            GFL_MessageDataLoadStringBuffer(messageData, 17, text);
            color = PRINT_COLOR(15, 2, 0);
            break;
        }
        if (draw) {
            PrintWindow_Print(&card->printWindows[j], printQueue, 0, 0, text, font, color);
        }
    }
    GFL_StringBufFree(format);
    GFL_StringBufFree(text);
}

static void WifiBattleMatchView_LiveCardWindows(WifiBattleMatchCard *card, const WifiBattleMatchLiveCardInfo *info,
                                                PlayerInfo *playerInfo, Font *font, PrintQueue *printQueue,
                                                MessageData *messageData, WordSet *wordSet, HeapID heapId) {
    StringBuf *format;
    StringBuf *text;
    u32 i;
    int j;
    BOOL draw;
    u16 color;
    BmpWindow *window;

    card->windowCount = LIVE_CARD_WINDOW_COUNT;
    for (i = 0; i < card->windowCount; i++) {
        card->windows[i] = BmpWindow_CreateDynamic(card->bg, sLiveCardRects[i][0], sLiveCardRects[i][1],
                                                   sLiveCardRects[i][2], sLiveCardRects[i][3], card->palette, TRUE);
        GFL_BitmapFill(BmpWindow_GetBitmap(card->windows[i]), 0);
        window = card->windows[i];
        BmpWindow_FlushChar(window);
        BmpWindow_FlushMap(window);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(window));
        if (card->windows[i] != NULL) {
            PrintWindow_Init(&card->printWindows[i], card->windows[i]);
        }
    }
    format = GFL_StringBufCreate(128, heapId);
    text = GFL_StringBufCreate(128, heapId);
    for (j = 0; j < LIVE_CARD_WINDOW_COUNT; j++) {
        draw = TRUE;
        color = PRINT_COLOR(1, 2, 0);

        switch (j) {
        case LIVE_CARD_WINDOW_COMPETITION_NAME:
            GFL_StringBufLoadString(text, (const u16 *)info->data);
            color = PRINT_COLOR(15, 2, 0);
            break;
        case LIVE_CARD_WINDOW_DATES: {
            u32 start = info->startDate;
            u32 end = info->endDate;

            GFL_MessageDataLoadStringBuffer(messageData, 16, format);
            WordSetNumber(wordSet, 0, (u16)(2000 + (u8)(start >> 24)), 4, 0, TRUE);
            loadMonthToStringBuffer(wordSet, 1, (u8)(start >> 16));
            WordSetNumber(wordSet, 2, (u8)(start >> 8), 2, 0, TRUE);
            WordSetNumber(wordSet, 3, (u16)(2000 + (u8)(end >> 24)), 4, 0, TRUE);
            loadMonthToStringBuffer(wordSet, 4, (u8)(end >> 16));
            WordSetNumber(wordSet, 5, (u8)(end >> 8), 2, 0, TRUE);
            GFL_WordSetFormatStringBuffer(wordSet, text, format);
            color = PRINT_COLOR(15, 2, 0);
            break;
        }
        case LIVE_CARD_WINDOW_PLAYER_NAME:
            textCopy(playerInfo->name, text);
            color = PRINT_COLOR(15, 2, 0);
            break;
        case LIVE_CARD_WINDOW_WINS_LABEL:
            GFL_MessageDataLoadStringBuffer(messageData, 12, text);
            break;
        case LIVE_CARD_WINDOW_WINS:
            GFL_MessageDataLoadStringBuffer(messageData, 13, format);
            WordSetNumber(wordSet, 0, info->wins, 5, 1, TRUE);
            GFL_WordSetFormatStringBuffer(wordSet, text, format);
            break;
        case LIVE_CARD_WINDOW_LOSSES_LABEL:
            GFL_MessageDataLoadStringBuffer(messageData, 14, text);
            break;
        case LIVE_CARD_WINDOW_LOSSES:
            GFL_MessageDataLoadStringBuffer(messageData, 15, format);
            WordSetNumber(wordSet, 0, info->losses, 5, 1, TRUE);
            GFL_WordSetFormatStringBuffer(wordSet, text, format);
            break;
        case LIVE_CARD_WINDOW_MATCH_COUNT_LABEL:
            GFL_MessageDataLoadStringBuffer(messageData, 10, text);
            break;
        case LIVE_CARD_WINDOW_MATCH_COUNT:
            WifiBattleMatchView_PrintCounts(&card->printWindows[j], printQueue, font, info->matchCount,
                                            info->maxBattles, heapId);
            draw = FALSE;
            break;
        case LIVE_CARD_WINDOW_TEAM_LABEL:
            GFL_MessageDataLoadStringBuffer(messageData, 17, text);
            color = PRINT_COLOR(15, 2, 0);
            break;
        }
        if (draw) {
            PrintWindow_Print(&card->printWindows[j], printQueue, 0, 0, text, font, color);
        }
    }
    GFL_StringBufFree(format);
    GFL_StringBufFree(text);
}

static BOOL WifiBattleMatchView_CardFlush(WifiBattleMatchCard *card, PrintQueue *printQueue) {
    BOOL done = TRUE;
    unsigned int i;

    for (i = 0; i < card->windowCount; i++) {
        if (card->windows[i] != NULL) {
            PrintWindow_Flush(&card->printWindows[i], printQueue);
            done &= !card->printWindows[i].flushPending;
        }
    }
    return done;
}

static void WifiBattleMatchView_CardFreeWindows(WifiBattleMatchCard *card) {
    u32 i;

    for (i = 0; i < card->windowCount; i++) {
        if (card->windows[i] != NULL) {
            BmpWindow_Free(card->windows[i]);
        }
    }
}

static void WifiBattleMatchView_CardLoadIcons(WifiBattleMatchCard *card, CellActorUnit *unit, TournamentTeam *records,
                                              HeapID heapId) {
    u8 form;
    u8 gender;
    u8 hasItem;
    ArcTool *arc;
    u16 species;
    CellActorSetup setup;
    CellActorSetup itemSetup;
    int i;

    arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEICON, heapId);
    card->iconPalette = CellActorSystem_LoadPlttEx(arc, PokemonIcon_GetPaletteFile(), card->surface,
                                                   card->iconPaletteSlot << 5, HEAPID_TAIL(heapId));
    card->iconCells =
        CellActorSystem_LoadCellAnims(arc, PokemonIcon_GetCellFile_Main(), getOBJTileMapping_MainEng(), heapId);
    for (i = 0; i < CARD_PARTY_COUNT; i++) {
        species = TournamentTeam_GetField(records, TOURNAMENT_TEAM_SPECIES, i);
        form = TournamentTeam_GetField(records, TOURNAMENT_TEAM_FORM, i);
        gender = TournamentTeam_GetField(records, TOURNAMENT_TEAM_GENDER, i);

        species = species == 0 ? 1 : species;
        card->iconChars[i] = CellActorSystem_LoadChars(arc, PokemonParty_GetIconIndex(species, form, gender, FALSE),
                                                       FALSE, card->surface, HEAPID_TAIL(heapId));
    }
    GFL_ArcToolFree(arc);
    arc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), heapId);
    card->itemPalette = CellActorSystem_LoadPlttRange(arc, AppMenuCommon_GetItemIconPaletteFile(), card->surface,
                                                      (card->iconPaletteSlot + 3) << 5, 0, 1, HEAPID_TAIL(heapId));
    card->itemChars =
        CellActorSystem_LoadChars(arc, AppMenuCommon_GetItemIconCharFile(), FALSE, card->surface, HEAPID_TAIL(heapId));
    card->itemCells = CellActorSystem_LoadCellAnims(arc, AppMenuCommon_GetItemIconCellFile(2),
                                                    AppMenuCommon_GetItemIconAnimFile(2), heapId);
    GFL_ArcToolFree(arc);
    MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
    setup.y = 168;
    setup.sequence = 1;
    setup.bgPriority = 1;
    setup.priority = 1;
    for (i = 0; i < CARD_PARTY_COUNT; i++) {
        species = TournamentTeam_GetField(records, TOURNAMENT_TEAM_SPECIES, i);
        form = TournamentTeam_GetField(records, TOURNAMENT_TEAM_FORM, i);
        gender = TournamentTeam_GetField(records, TOURNAMENT_TEAM_GENDER, i);
        hasItem = TournamentTeam_GetField(records, TOURNAMENT_TEAM_HAS_ITEM, i);

        if (species != 0) {
            setup.x = i * 32 + 288;
            card->actors[i] = CellActor_Create(unit, card->iconChars[i], card->iconPalette, card->iconCells, &setup,
                                               card->surface, heapId);
            CellActor_SetPalette(card->actors[i], PokemonIcon_GetPalette(species, form, gender, FALSE), 0);
            if (hasItem) {
                itemSetup = setup;
                itemSetup.x += 12;
                itemSetup.y += 8;
                itemSetup.priority = 0;
                itemSetup.sequence = 0;
                card->actors[CARD_ACTOR_ITEM + i] = CellActor_Create(
                    unit, card->itemChars, card->itemPalette, card->itemCells, &itemSetup, card->surface, heapId);
            } else {
                card->actors[CARD_ACTOR_ITEM + i] = NULL;
            }
        } else {
            card->actors[i] = NULL;
            card->actors[CARD_ACTOR_ITEM + i] = NULL;
        }
    }
}

static void WifiBattleMatchView_CardFreeIcons(WifiBattleMatchCard *card) {
    int i;

    for (i = 0; i < CARD_PARTY_COUNT; i++) {
        if (card->actors[i] != NULL) {
            CellActor_Delete(card->actors[i]);
            card->actors[i] = NULL;
        }
        if (card->actors[CARD_ACTOR_ITEM + i] != NULL) {
            CellActor_Delete(card->actors[CARD_ACTOR_ITEM + i]);
            card->actors[CARD_ACTOR_ITEM + i] = NULL;
        }
    }
    for (i = 0; i < CARD_PARTY_COUNT; i++) {
        CellActorSystem_FreeChars(card->iconChars[i]);
    }
    CellActorSystem_FreeCellAnims(card->iconCells);
    CellActorSystem_FreePltt(card->iconPalette);
    CellActorSystem_FreeChars(card->itemChars);
    CellActorSystem_FreePltt(card->itemPalette);
    CellActorSystem_FreeCellAnims(card->itemCells);
}

static void WifiBattleMatchView_CardLoadBadge(WifiBattleMatchCard *card, u32 look, CellActorUnit *unit, HeapID heapId) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_WIFI_UNIONCHAR, heapId);
    CellActorSetup setup;

    card->badgePalette = CellActorSystem_LoadPlttRange(arc, 0, card->surface, card->itemPaletteSlot << 5,
                                                       sBadgePaletteStarts[look], 1, heapId);
    card->badgeChars = CellActorSystem_LoadChars(arc, look + 49, FALSE, card->surface, heapId);
    card->badgeCells = CellActorSystem_LoadCellAnims(arc, 65, 66, heapId);
    GFL_ArcToolFree(arc);
    MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
    setup.y = 0;
    setup.x = 0;
    setup.bgPriority = 1;
    card->actors[CARD_ACTOR_BADGE] =
        CellActor_Create(unit, card->badgeChars, card->badgePalette, card->badgeCells, &setup, card->surface, heapId);
    CellActor_SetPalette(card->actors[CARD_ACTOR_BADGE], 0, 1);
}

static void WifiBattleMatchView_CardFreeBadge(WifiBattleMatchCard *card) {
    CellActor_Delete(card->actors[CARD_ACTOR_BADGE]);
    CellActorSystem_FreeChars(card->badgeChars);
    CellActorSystem_FreeCellAnims(card->badgeCells);
    CellActorSystem_FreePltt(card->badgePalette);
}

static void WifiBattleMatchView_CardLoadMark(WifiBattleMatchCard *card, CellActorUnit *unit,
                                             WifiBattleMatchResource *res, HeapID heapId) {
    CellActorSetup setup;

    MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
    setup.x = 280;
    setup.y = 152;
    setup.sequence = 7;
    setup.bgPriority = 1;
    card->actors[CARD_ACTOR_MARK] = CellActor_Create(
        unit, WifiBattleMatchView_GetResource(res, RESOURCE_CHARS + card->surface),
        WifiBattleMatchView_GetResource(res, RESOURCE_PALETTE + card->surface),
        WifiBattleMatchView_GetResource(res, RESOURCE_CELLS + card->surface), &setup, card->surface, heapId);
}

static void WifiBattleMatchView_CardFreeMark(WifiBattleMatchCard *card) {
    CellActor_Delete(card->actors[CARD_ACTOR_MARK]);
}

static void WifiBattleMatchView_CardLoadStars(WifiBattleMatchCard *card, const WifiBattleMatchRankInfo *info,
                                              CellActorUnit *unit, WifiBattleMatchResource *res, HeapID heapId) {
    u32 count = WifiBattleMatchView_GetStarCount(info->matchCount, info->wins, info->losses);
    CellActorSetup setup;
    u32 i;

    MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
    setup.x = 256;
    setup.y = 16;
    for (i = 0; i < count; i++) {
        setup.x += 16;
        setup.sequence = i + 2;
        card->actors[CARD_ACTOR_STAR + i] =
            CellActor_Create(unit, WifiBattleMatchView_GetResource(res, RESOURCE_CHARS + CELL_ACTOR_VRAM_SUB),
                             WifiBattleMatchView_GetResource(res, RESOURCE_PALETTE + CELL_ACTOR_VRAM_SUB),
                             WifiBattleMatchView_GetResource(res, RESOURCE_CELLS + CELL_ACTOR_VRAM_SUB), &setup,
                             CELL_ACTOR_VRAM_SUB, heapId);
    }
}

static void WifiBattleMatchView_CardFreeStars(WifiBattleMatchCard *card) {
    int i;

    for (i = CARD_ACTOR_STAR; i < CARD_ACTOR_STAR + CARD_STAR_MAX; i++) {
        if (card->actors[i] != NULL) {
            CellActor_Delete(card->actors[i]);
            card->actors[i] = NULL;
        }
    }
}

WifiBattleMatchPartnerCard *WifiBattleMatchPartnerCard_Create(const WifiBattleMatchPlayer *data, CellActorUnit *unit,
                                                              WifiBattleMatchResource *res, Font *font,
                                                              PrintQueue *printQueue, MessageData *messageData,
                                                              WordSet *wordSet, u32 kind, u32 shown, u32 variant,
                                                              HeapID heapId) {
    WifiBattleMatchPartnerCard *card =
        GFL_HeapAllocate(heapId, sizeof(WifiBattleMatchPartnerCard), FALSE, "wifibattlematch_view.c", 2386);
    u32 stars;
    u32 colorKind = 0;

    MI_CpuFill8(card, 0, sizeof(WifiBattleMatchPartnerCard));
    card->shown = shown;
    card->kind = kind;
    card->easyChatDraw = EasyChatDraw_Create(unit, CELL_ACTOR_VRAM_MAIN, printQueue, font, 5, 1, heapId);
    EasyChatDraw_SetFollowScroll(card->easyChatDraw, TRUE);
    EasyChatDraw_SetBackColor(card->easyChatDraw, 0);
    stars = WifiBattleMatchView_GetStarCount(data->record0, data->record1, data->record2);
    if (kind == WIFIBATTLEMATCH_PARTNER_CARD_RATING || kind == WIFIBATTLEMATCH_PARTNER_CARD_FREE) {
        colorKind = stars == CARD_STAR_MAX;
    }
    WifiBattleMatchView_PartnerWindows(card, data, font, printQueue, messageData, wordSet, colorKind, heapId);
    WifiBattleMatchView_PartnerLoadBadge(card, PlayerInfo_GetUnionView((PlayerInfo *)&data->info), unit, heapId);
    loadBGScreenToVramByNarcNoReserveNegAlign(ARCID_WIFIBATTLEMATCH, 9, 2, 0, 0, FALSE, HEAPID_TAIL(heapId));
    switch (kind) {
    case WIFIBATTLEMATCH_PARTNER_CARD_RATING:
    case WIFIBATTLEMATCH_PARTNER_CARD_FREE:
        WifiBattleMatchView_PartnerLoadStars(card, data, unit, res, heapId);
        GFL_BGSystemSetScriptPaletteNumber(2, 0, 0, 32, 2, 1);
        GFL_BGSystemSetScriptPaletteNumber(2, 0, 3, 32, 32, stars + 3);
        GFL_BGSystemSetScriptPaletteNumber(2, 0, 3, 1, 2, 1);
        GFL_BGSystemSetScriptPaletteNumber(2, 31, 3, 1, 2, 1);
        break;
    case WIFIBATTLEMATCH_PARTNER_CARD_WIFI_COMPETITION:
    case WIFIBATTLEMATCH_PARTNER_CARD_LIVE:
        GFL_BGSystemLoadScriptArea(2, 0, 0, 32, 2, GFL_BGSystemIsScriptHeapExists(2), 0, 24, 32, 32);
        switch (variant) {
        case 0:
            GFL_BGSystemSetScriptPaletteNumber(2, 0, 0, 32, 2, 1);
            GFL_BGSystemSetScriptPaletteNumber(2, 0, 3, 32, 32, 3);
            GFL_BGSystemSetScriptPaletteNumber(2, 0, 3, 1, 2, 1);
            GFL_BGSystemSetScriptPaletteNumber(2, 31, 3, 1, 2, 1);
            break;
        case 1:
            GFL_BGSystemSetScriptPaletteNumber(2, 0, 0, 32, 2, 1);
            GFL_BGSystemSetScriptPaletteNumber(2, 0, 3, 32, 32, 7);
            GFL_BGSystemSetScriptPaletteNumber(2, 0, 3, 1, 2, 1);
            GFL_BGSystemSetScriptPaletteNumber(2, 31, 3, 1, 2, 1);
            break;
        }
        break;
    }
    GFL_BGSystemLoadScript(2);
    GFL_BGSystemMoveBG(2, BG_MOVE_SET_X, -256);
    GFL_BGSystemMoveBG(1, BG_MOVE_SET_X, -256);
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_PLANEMASK_BG2, GX_PLANEMASK_BG3, 15, 3);
    return card;
}

void WifiBattleMatchPartnerCard_Free(WifiBattleMatchPartnerCard *card) {
    G2_BlendNone();
    switch (card->kind) {
    case WIFIBATTLEMATCH_PARTNER_CARD_WIFI_COMPETITION:
    case WIFIBATTLEMATCH_PARTNER_CARD_LIVE:
        break;
    case WIFIBATTLEMATCH_PARTNER_CARD_RATING:
    case WIFIBATTLEMATCH_PARTNER_CARD_FREE:
        WifiBattleMatchView_PartnerFreeStars(card);
        break;
    }
    WifiBattleMatchView_PartnerFreeBadge(card);
    WifiBattleMatchView_PartnerFreeWindows(card);
    EasyChatDraw_Delete(card->easyChatDraw);
    GFL_BGSystemMoveBG(2, BG_MOVE_SET_X, -256);
    GFL_BGSystemMoveBG(1, BG_MOVE_SET_X, -256);
    GFL_HeapFree(card);
}

BOOL WifiBattleMatchPartnerCard_Flush(WifiBattleMatchPartnerCard *card, PrintQueue *printQueue) {
    return WifiBattleMatchView_PartnerFlush(card, printQueue);
}

BOOL WifiBattleMatchPartnerCard_SlideIn(WifiBattleMatchPartnerCard *card) {
    BOOL done = FALSE;
    s32 offset;
    CellActorPosition start;
    CellActorPosition pos;
    int i;

    if (card->slideCount == 0) {
        if (card->badge != NULL) {
            CellActor_GetSurfacePosition(card->badge, &start, CELL_ACTOR_VRAM_MAIN);
            card->badgeX = start.x;
        }
        for (i = 0; i < CARD_STAR_MAX; i++) {
            if (card->stars[i] != NULL) {
                CellActor_GetSurfacePosition(card->stars[i], &start, CELL_ACTOR_VRAM_MAIN);
                card->starX[i] = start.x;
            }
        }
        GFL_SoundSEPlay(SEQ_SE_SYS_75);
    }
    offset = (card->slideCount << 8) / SLIDE_FRAMES - 256;
    if (card->badge != NULL) {
        CellActor_GetSurfacePosition(card->badge, &pos, CELL_ACTOR_VRAM_MAIN);
        pos.x = card->badgeX - (card->slideCount << 8) / SLIDE_FRAMES;
        CellActor_SetSurfacePosition(card->badge, &pos, CELL_ACTOR_VRAM_MAIN);
    }
    for (i = 0; i < CARD_STAR_MAX; i++) {
        if (card->stars[i] != NULL) {
            CellActor_GetSurfacePosition(card->stars[i], &pos, CELL_ACTOR_VRAM_MAIN);
            pos.x = card->starX[i] - (card->slideCount << 8) / SLIDE_FRAMES;
            CellActor_SetSurfacePosition(card->stars[i], &pos, CELL_ACTOR_VRAM_MAIN);
        }
    }
    if (card->slideCount++ >= SLIDE_FRAMES) {
        offset = 0;
        card->slideCount = 0;
        done = TRUE;
    }
    GFL_BGSystemMoveBGRequest(2, BG_MOVE_SET_X, offset);
    GFL_BGSystemMoveBGRequest(1, BG_MOVE_SET_X, offset);
    return done;
}

static void WifiBattleMatchView_PartnerWindows(WifiBattleMatchPartnerCard *card, const WifiBattleMatchPlayer *data,
                                               Font *font, PrintQueue *printQueue, MessageData *messageData,
                                               WordSet *wordSet, u32 colorKind, HeapID heapId) {
    StringBuf *format;
    StringBuf *text;
    int i;
    int j;
    u16 color;
    BOOL draw;
    BmpWindow *window;

    for (i = 0; i < PARTNER_WINDOW_COUNT; i++) {
        card->windows[i] = BmpWindow_CreateDynamic(1, sPartnerCardRects[i][0], sPartnerCardRects[i][1],
                                                   sPartnerCardRects[i][2], sPartnerCardRects[i][3], 15, TRUE);
        GFL_BitmapFill(BmpWindow_GetBitmap(card->windows[i]), 0);
        window = card->windows[i];
        BmpWindow_FlushChar(window);
        BmpWindow_FlushMap(window);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(window));
        if (i != PARTNER_WINDOW_GREETING) {
            PrintWindow_Init(&card->printWindows[i], card->windows[i]);
        }
    }
    format = GFL_StringBufCreate(128, heapId);
    text = GFL_StringBufCreate(128, heapId);
    for (j = 0; j < PARTNER_WINDOW_COUNT; j++) {
        color = colorKind == 1 ? PRINT_COLOR(15, 2, 0) : PRINT_COLOR(1, 2, 0);
        draw = TRUE;

        switch (j) {
        case PARTNER_WINDOW_PLAYER_NAME:
            GFL_StringBufLoadString(text, GetPlayerName((PlayerInfo *)&data->info));
            color = PRINT_COLOR(15, 2, 0);
            break;
        case PARTNER_WINDOW_RECORD_LABEL:
            if (card->kind == WIFIBATTLEMATCH_PARTNER_CARD_FREE) {
                GFL_MessageDataLoadStringBuffer(messageData, 12, text);
                color = PRINT_COLOR(15, 2, 0);
            } else if (card->shown != 0) {
                GFL_MessageDataLoadStringBuffer(messageData, 8, text);
                color = PRINT_COLOR(15, 2, 0);
            } else {
                draw = FALSE;
            }
            break;
        case PARTNER_WINDOW_RECORD:
            if (card->kind == WIFIBATTLEMATCH_PARTNER_CARD_FREE) {
                GFL_MessageDataLoadStringBuffer(messageData, 13, format);
                WordSetNumber(wordSet, 0, data->record1, 5, 1, TRUE);
                GFL_WordSetFormatStringBuffer(wordSet, text, format);
                color = PRINT_COLOR(15, 2, 0);
            } else if (card->shown != 0) {
                GFL_MessageDataLoadStringBuffer(messageData, 9, format);
                WordSetNumber(wordSet, 0, data->rating, 4, 1, TRUE);
                GFL_WordSetFormatStringBuffer(wordSet, text, format);
                color = PRINT_COLOR(15, 2, 0);
            } else {
                draw = FALSE;
            }
            break;
        case PARTNER_WINDOW_LOCATION_LABEL:
            GFL_MessageDataLoadStringBuffer(messageData, 20, text);
            color = PRINT_COLOR(15, 2, 0);
            break;
        case PARTNER_WINDOW_COUNTRY:
            GFL_MessageDataLoadStringBuffer(messageData, 22, format);
            loadCountryToStringBuffer(wordSet, 0, UnityTowerVisitor_GetCountry((PlayerInfo *)&data->info));
            GFL_WordSetFormatStringBuffer(wordSet, text, format);
            break;
        case PARTNER_WINDOW_PROVINCE: {
            u32 country;

            GFL_MessageDataLoadStringBuffer(messageData, 23, format);
            country = UnityTowerVisitor_GetCountry((PlayerInfo *)&data->info);
            loadCountryAreaToStringBuffer(wordSet, 0, country,
                                          UnityTowerVisitor_GetProvince((PlayerInfo *)&data->info));
            GFL_WordSetFormatStringBuffer(wordSet, text, format);
            break;
        }
        case PARTNER_WINDOW_GREETING_LABEL:
            GFL_MessageDataLoadStringBuffer(messageData, 21, text);
            color = PRINT_COLOR(15, 2, 0);
            break;
        case PARTNER_WINDOW_GREETING:
            EasyChatDraw_SetColor(card->easyChatDraw, color);
            EasyChatDraw_Print(card->easyChatDraw, card->windows[j], &data->sentence, 0);
            draw = FALSE;
            break;
        }
        if (draw) {
            PrintWindow_Print(&card->printWindows[j], printQueue, 0, 0, text, font, color);
        }
    }
    GFL_StringBufFree(format);
    GFL_StringBufFree(text);
}

static BOOL WifiBattleMatchView_PartnerFlush(WifiBattleMatchPartnerCard *card, PrintQueue *printQueue) {
    BOOL done = TRUE;
    int i;

    for (i = 0; i < PARTNER_WINDOW_COUNT; i++) {
        if (i != PARTNER_WINDOW_GREETING) {
            PrintWindow_Flush(&card->printWindows[i], printQueue);
            done &= !card->printWindows[i].flushPending;
        } else {
            EasyChatDraw_Main(card->easyChatDraw);
            done &= EasyChatDraw_IsPrintEnd(card->easyChatDraw);
        }
    }
    return done;
}

static void WifiBattleMatchView_PartnerFreeWindows(WifiBattleMatchPartnerCard *card) {
    int i;

    for (i = 0; i < PARTNER_WINDOW_COUNT; i++) {
        if (card->windows[i] != NULL) {
            BmpWindow_ClearScreen(card->windows[i]);
            BmpWindow_Free(card->windows[i]);
        }
    }
}

static void WifiBattleMatchView_PartnerLoadBadge(WifiBattleMatchPartnerCard *card, u32 look, CellActorUnit *unit,
                                                 HeapID heapId) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_WIFI_UNIONCHAR, heapId);
    CellActorSetup setup;

    card->badgePalette =
        CellActorSystem_LoadPlttRange(arc, 0, CELL_ACTOR_VRAM_MAIN, 320, sBadgePaletteStarts[look], 1, heapId);
    card->badgeChars = CellActorSystem_LoadChars(arc, look + 49, FALSE, CELL_ACTOR_VRAM_MAIN, heapId);
    card->badgeCells = CellActorSystem_LoadCellAnims(arc, 65, 66, heapId);
    GFL_ArcToolFree(arc);
    MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
    setup.x = 288;
    setup.y = 44;
    card->badge = CellActor_Create(unit, card->badgeChars, card->badgePalette, card->badgeCells, &setup,
                                   CELL_ACTOR_VRAM_MAIN, heapId);
    CellActor_SetPalette(card->badge, 0, 1);
}

static void WifiBattleMatchView_PartnerFreeBadge(WifiBattleMatchPartnerCard *card) {
    CellActor_Delete(card->badge);
    CellActorSystem_FreeChars(card->badgeChars);
    CellActorSystem_FreeCellAnims(card->badgeCells);
    CellActorSystem_FreePltt(card->badgePalette);
}

static void WifiBattleMatchView_PartnerLoadStars(WifiBattleMatchPartnerCard *card, const WifiBattleMatchPlayer *data,
                                                 CellActorUnit *unit, WifiBattleMatchResource *res, HeapID heapId) {
    u32 count = WifiBattleMatchView_GetStarCount(data->record0, data->record1, data->record2);
    CellActorSetup setup;
    u32 i;

    MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
    setup.x = 256;
    setup.y = 16;
    for (i = 0; i < count; i++) {
        setup.x += 16;
        setup.sequence = i + 2;
        card->stars[i] =
            CellActor_Create(unit, WifiBattleMatchView_GetResource(res, RESOURCE_CHARS + CELL_ACTOR_VRAM_MAIN),
                             WifiBattleMatchView_GetResource(res, RESOURCE_PALETTE + CELL_ACTOR_VRAM_MAIN),
                             WifiBattleMatchView_GetResource(res, RESOURCE_CELLS + CELL_ACTOR_VRAM_MAIN), &setup,
                             CELL_ACTOR_VRAM_MAIN, heapId);
    }
}

static void WifiBattleMatchView_PartnerFreeStars(WifiBattleMatchPartnerCard *card) {
    int i;

    for (i = 0; i < CARD_STAR_MAX; i++) {
        if (card->stars[i] != NULL) {
            CellActor_Delete(card->stars[i]);
            card->stars[i] = NULL;
        }
    }
}

// The number of stars of a rank, by its wins; the other two record counts are unused
static u32 WifiBattleMatchView_GetStarCount(u32 matchCount, u32 wins, u32 losses) {
    if (wins >= 1000) {
        return 5;
    }
    if (wins >= 500) {
        return 4;
    }
    if (wins >= 200) {
        return 3;
    }
    if (wins >= 100) {
        return 2;
    }
    if (wins >= 50) {
        return 1;
    }
    return 0;
}

WifiBattleMatchLinkIcon *WifiBattleMatchLinkIcon_Create(CellActorUnit *unit, WifiBattleMatchResource *res,
                                                        HeapID heapId) {
    WifiBattleMatchLinkIcon *icon =
        GFL_HeapAllocate(heapId, sizeof(WifiBattleMatchLinkIcon), FALSE, "wifibattlematch_view.c", 3055);
    CellActorSetup setup;

    MI_CpuFill8(icon, 0, sizeof(WifiBattleMatchLinkIcon));
    MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
    setup.x = 128;
    setup.y = 96;
    setup.sequence = 1;
    setup.priority = 1;
    setup.bgPriority = 1;
    icon->actors[0] =
        CellActor_Create(unit, WifiBattleMatchView_GetResource(res, RESOURCE_CHARS + CELL_ACTOR_VRAM_MAIN),
                         WifiBattleMatchView_GetResource(res, RESOURCE_PALETTE + CELL_ACTOR_VRAM_MAIN),
                         WifiBattleMatchView_GetResource(res, RESOURCE_CELLS + CELL_ACTOR_VRAM_MAIN), &setup,
                         CELL_ACTOR_VRAM_MAIN, heapId);
    CellActor_SetAutoAnim(icon->actors[0], TRUE);
    setup.sequence = 0;
    setup.priority = 0;
    setup.bgPriority = 1;
    icon->actors[1] =
        CellActor_Create(unit, WifiBattleMatchView_GetResource(res, RESOURCE_CHARS + CELL_ACTOR_VRAM_MAIN),
                         WifiBattleMatchView_GetResource(res, RESOURCE_PALETTE + CELL_ACTOR_VRAM_MAIN),
                         WifiBattleMatchView_GetResource(res, RESOURCE_CELLS + CELL_ACTOR_VRAM_MAIN), &setup,
                         CELL_ACTOR_VRAM_MAIN, heapId);
    CellActor_SetAutoAnim(icon->actors[1], TRUE);
    return icon;
}

void WifiBattleMatchLinkIcon_Free(WifiBattleMatchLinkIcon *icon) {
    CellActor_Delete(icon->actors[1]);
    CellActor_Delete(icon->actors[0]);
    GFL_HeapFree(icon);
}

void WifiBattleMatchLinkIcon_Update(WifiBattleMatchLinkIcon *icon) {
}

void WifiBattleMatchLinkIcon_SetShown(WifiBattleMatchLinkIcon *icon, BOOL shown) {
    if (shown == TRUE) {
        GFL_SoundSEPlay(SEQ_SE_SYS_102);
    } else {
        GFL_SoundPlayerStop(2);
    }
    CellActor_SetVisible(icon->actors[0], shown);
    CellActor_SetVisible(icon->actors[1], shown);
}

WifiBattleMatchTeamList *WifiBattleMatchTeamList_Create(BattleBoxSave *battleBox, CellActorUnit *unit,
                                                        WifiBattleMatchResource *res, Font *font,
                                                        PrintQueue *printQueue, MessageData *messageData,
                                                        HeapID heapId) {
    WifiBattleMatchTeamList *list =
        GFL_HeapAllocate(heapId, sizeof(WifiBattleMatchTeamList), FALSE, "wifibattlematch_view.c", 3210);
    PokemonParty *party;
    ArcTool *arc;
    CellActorSetup setup;
    CellActorSetup itemSetup;
    CellActorPosition pos;
    u8 x;
    u8 level;
    WordSet *wordSet;
    StringBuf *text;
    StringBuf *levelFormat;
    StringBuf *maleText;
    StringBuf *femaleText;
    PartyPkm *pkm;
    int i;

    MI_CpuFill8(list, 0, sizeof(WifiBattleMatchTeamList));
    party = convertBoxedPokemonSetToParty(battleBox, HEAPID_TAIL(heapId));
    loadBGScreenToVramByNarcNoReserveNegAlign(ARCID_WIFIBATTLEMATCH, 7, 2, 0, 0, FALSE, HEAPID_TAIL(heapId));
    arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEICON, heapId);
    list->palette =
        CellActorSystem_LoadPlttEx(arc, PokemonIcon_GetPaletteFile(), CELL_ACTOR_VRAM_MAIN, 160, HEAPID_TAIL(heapId));
    list->cells = CellActorSystem_LoadCellAnims(arc, PokemonIcon_GetCellFile_Main(), getOBJTileMapping_MainEng(),
                                                HEAPID_TAIL(heapId));
    for (i = 0; i < PokemonParty_GetPkmCount(party); i++) {
        pkm = PokemonParty_GetPkm(party, i);
        if (PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES_VALID, NULL)) {
            list->chars[i] = CellActorSystem_LoadChars(arc, PokemonIcon_GetFileOfPkm(PokemonParty_ToBoxPkm(pkm)), FALSE,
                                                       CELL_ACTOR_VRAM_MAIN, HEAPID_TAIL(heapId));
        }
    }
    GFL_ArcToolFree(arc);
    arc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), heapId);
    i = 0;
    list->itemPalette = CellActorSystem_LoadPlttRange(arc, AppMenuCommon_GetItemIconPaletteFile(), CELL_ACTOR_VRAM_MAIN,
                                                      256, i, 1, HEAPID_TAIL(heapId));
    list->itemCells = CellActorSystem_LoadCellAnims(arc, AppMenuCommon_GetItemIconCellFile(2),
                                                    AppMenuCommon_GetItemIconAnimFile(2), HEAPID_TAIL(heapId));
    list->itemChars = CellActorSystem_LoadChars(arc, AppMenuCommon_GetItemIconCharFile(), FALSE, CELL_ACTOR_VRAM_MAIN,
                                                HEAPID_TAIL(heapId));
    GFL_ArcToolFree(arc);
    MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
    setup.x = 24;
    setup.y = 44;
    setup.sequence = 1;
    setup.priority = 1;
    for (i = 0; i < PokemonParty_GetPkmCount(party); i++) {
        pkm = PokemonParty_GetPkm(party, i);
        if (PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES_VALID, NULL)) {
            setup.x = i * 40 + 24;
            list->actors[i] = CellActor_Create(unit, list->chars[i], list->palette, list->cells, &setup,
                                               CELL_ACTOR_VRAM_MAIN, heapId);
            CellActor_SetPalette(list->actors[i], PokemonIcon_GetPaletteOfPkm(PokemonParty_ToBoxPkm(pkm)), 0);
            if (PokemonParty_GetParam(pkm, PKM_PARAM_ITEM, NULL)) {
                itemSetup = setup;
                itemSetup.x += 12;
                itemSetup.y += 8;
                itemSetup.priority = 0;
                itemSetup.sequence = 0;
                list->actors[TEAM_ACTOR_ITEM + i] =
                    CellActor_Create(unit, list->itemChars, list->itemPalette, list->itemCells, &itemSetup,
                                     CELL_ACTOR_VRAM_MAIN, heapId);
            }
        }
    }
    wordSet = GFL_WordSetSystemCreateDefault(HEAPID_TAIL(heapId));
    text = GFL_StringBufCreate(128, HEAPID_TAIL(heapId));
    levelFormat = GFL_MessageDataLoadStringBufferNew(messageData, 99);
    maleText = GFL_MessageDataLoadStringBufferNew(messageData, 100);
    femaleText = GFL_MessageDataLoadStringBufferNew(messageData, 101);
    for (i = 0; i < PokemonParty_GetPkmCount(party); i++) {
        pkm = PokemonParty_GetPkm(party, i);
        if (PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES_VALID, NULL)) {
            BmpWindow *window;

            list->windows[i] = BmpWindow_CreateDynamic(1, i * 5 + 1, 4, 5, 6, 15, TRUE);
            window = list->windows[i];
            BmpWindow_FlushChar(window);
            BmpWindow_FlushMap(window);
            GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(window));
            PrintWindow_Init(&list->printWindows[i], list->windows[i]);
            if (PokemonParty_GetParam(pkm, PKM_PARAM_SEX, NULL) == 0) {
                PrintWindow_Print(&list->printWindows[i], printQueue, 32, 0, maleText, font, PRINT_COLOR(5, 6, 0));
            } else if (PokemonParty_GetParam(pkm, PKM_PARAM_SEX, NULL) == 1) {
                PrintWindow_Print(&list->printWindows[i], printQueue, 32, 0, femaleText, font, PRINT_COLOR(3, 4, 0));
            }
            level = PokemonParty_GetParam(pkm, PKM_PARAM_LEVEL, NULL);
            WordSetNumber(wordSet, 0, level, 3, 1, TRUE);
            GFL_WordSetFormatStringBuffer(wordSet, text, levelFormat);
            x = 20 - GFL_FontGetBlockWidth(text, font, 0) / 2;
            PrintWindow_Print(&list->printWindows[i], printQueue, x, 36, text, font, PRINT_COLOR(1, 2, 0));
        }
    }
    GFL_StringBufFree(femaleText);
    GFL_StringBufFree(maleText);
    GFL_StringBufFree(levelFormat);
    GFL_StringBufFree(text);
    GFL_WordSetSystemFree(wordSet);
    for (i = 0; i < TEAM_ACTOR_COUNT; i++) {
        if (list->actors[i] != NULL) {
            CellActor_GetSurfacePosition(list->actors[i], &pos, CELL_ACTOR_VRAM_MAIN);
            pos.x += 256;
            CellActor_SetSurfacePosition(list->actors[i], &pos, CELL_ACTOR_VRAM_MAIN);
        }
    }
    GFL_BGSystemMoveBG(2, BG_MOVE_SET_X, -256);
    GFL_BGSystemMoveBG(1, BG_MOVE_SET_X, -256);
    GFL_HeapFree(party);
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_PLANEMASK_BG2, GX_PLANEMASK_BG3, 15, 3);
    return list;
}

void WifiBattleMatchTeamList_Free(WifiBattleMatchTeamList *list) {
    int i;

    G2_BlendNone();
    for (i = 0; i < CARD_PARTY_COUNT; i++) {
        if (list->windows[i] != NULL) {
            BmpWindow_ClearScreen(list->windows[i]);
            BmpWindow_Free(list->windows[i]);
        }
    }
    for (i = 0; i < TEAM_ACTOR_COUNT; i++) {
        if (list->actors[i] != NULL) {
            CellActor_Delete(list->actors[i]);
        }
    }
    CellActorSystem_FreeChars(list->itemChars);
    CellActorSystem_FreeCellAnims(list->itemCells);
    CellActorSystem_FreePltt(list->itemPalette);
    for (i = 0; i < CARD_PARTY_COUNT; i++) {
        if (list->actors[i] != NULL) {
            CellActorSystem_FreeChars(list->chars[i]);
        }
    }
    CellActorSystem_FreeCellAnims(list->cells);
    CellActorSystem_FreePltt(list->palette);
    GFL_HeapFree(list);
}

BOOL WifiBattleMatchTeamList_SlideIn(WifiBattleMatchTeamList *list) {
    BOOL done;
    s32 offset;
    CellActorPosition start;
    CellActorPosition pos;
    int i;

    if (GFL_BGSystemGetBGOffsetX(2) == 0) {
        return TRUE;
    }
    done = FALSE;
    if (list->slideCount == 0) {
        for (i = 0; i < TEAM_ACTOR_COUNT; i++) {
            if (list->actors[i] != NULL) {
                CellActor_GetSurfacePosition(list->actors[i], &start, CELL_ACTOR_VRAM_MAIN);
                list->slideX[i] = start.x;
            }
        }
    }
    offset = (list->slideCount << 8) / SLIDE_FRAMES - 256;
    for (i = 0; i < TEAM_ACTOR_COUNT; i++) {
        if (list->actors[i] != NULL) {
            CellActor_GetSurfacePosition(list->actors[i], &pos, CELL_ACTOR_VRAM_MAIN);
            pos.x = list->slideX[i] - (list->slideCount << 8) / SLIDE_FRAMES;
            CellActor_SetSurfacePosition(list->actors[i], &pos, CELL_ACTOR_VRAM_MAIN);
        }
    }
    if (list->slideCount++ >= SLIDE_FRAMES) {
        offset = 0;
        list->slideCount = 0;
        done = TRUE;
    }
    GFL_BGSystemMoveBGRequest(2, BG_MOVE_SET_X, offset);
    GFL_BGSystemMoveBGRequest(1, BG_MOVE_SET_X, offset);
    return done;
}

BOOL WifiBattleMatchTeamList_SlideOut(WifiBattleMatchTeamList *list) {
    BOOL done = FALSE;
    s32 offset;
    CellActorPosition start;
    CellActorPosition pos;
    int i;

    if (list->slideCount == 0) {
        for (i = 0; i < TEAM_ACTOR_COUNT; i++) {
            if (list->actors[i] != NULL) {
                CellActor_GetSurfacePosition(list->actors[i], &start, CELL_ACTOR_VRAM_MAIN);
                list->slideX[i] = start.x;
            }
        }
    }
    offset = (list->slideCount << 8) / SLIDE_FRAMES;
    for (i = 0; i < TEAM_ACTOR_COUNT; i++) {
        if (list->actors[i] != NULL) {
            CellActor_GetSurfacePosition(list->actors[i], &pos, CELL_ACTOR_VRAM_MAIN);
            pos.x = list->slideX[i] - (list->slideCount << 8) / SLIDE_FRAMES;
            CellActor_SetSurfacePosition(list->actors[i], &pos, CELL_ACTOR_VRAM_MAIN);
        }
    }
    if (list->slideCount++ >= SLIDE_FRAMES) {
        offset = 256;
        list->slideCount = 0;
        done = TRUE;
    }
    GFL_BGSystemMoveBGRequest(2, BG_MOVE_SET_X, offset);
    GFL_BGSystemMoveBGRequest(1, BG_MOVE_SET_X, offset);
    return done;
}

BOOL WifiBattleMatchTeamList_Flush(WifiBattleMatchTeamList *list, PrintQueue *printQueue) {
    BOOL done = TRUE;
    int i;

    for (i = 0; i < CARD_PARTY_COUNT; i++) {
        if (list->windows[i] != NULL) {
            PrintWindow_Flush(&list->printWindows[i], printQueue);
            done &= !list->printWindows[i].flushPending;
        }
    }
    return done;
}
