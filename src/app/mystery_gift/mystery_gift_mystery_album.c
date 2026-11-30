// The ROM names this file mystery_album.c.
#include "types.h"
#include "app/mystery_gift/mystery_gift_data.h"
#include "app/mystery_gift/mystery_gift_mystery_album.h"
#include "app/mystery_gift/mystery_gift_mystery_util.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/save/save_backup_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nitro/math.h"
#include "pml/pml_item.h"
#include "pml/pml_pokemon_graphic.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_data.h"
#include "system/player/player_mystery_data.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"

enum {
    CARD_ACTION_SWAP = 0,
    CARD_ACTION_TRASH = 1,
    CARD_ACTION_BACK = 2,
    CARD_ACTION_COUNT = 3,
};

enum {
    CARD_VIEW_STATE_INPUT = 0,
    CARD_VIEW_STATE_SCROLL = 1,
};

enum {
    CARD_MENU_STATE_SHOW_PROMPT = 0,
    CARD_MENU_STATE_OPEN_MENU = 1,
    CARD_MENU_STATE_WAIT_MENU = 2,
    CARD_MENU_STATE_SHOW_UNDELIVERED = 3,
    CARD_MENU_STATE_WAIT_UNDELIVERED = 4,
    CARD_MENU_STATE_RETURN_MAIN = 5,
    CARD_MENU_STATE_START_MOVE = 6,
    CARD_MENU_STATE_START_TRASH = 7,
};

enum {
    CARD_TRASH_STATE_SHOW_PROMPT = 0,
    CARD_TRASH_STATE_WAIT_PROMPT = 1,
    CARD_TRASH_STATE_WAIT_CONFIRM = 2,
    CARD_TRASH_STATE_SET_WINDOW = 3,
    CARD_TRASH_STATE_FADE_OUT = 4,
    CARD_TRASH_STATE_REMOVE_CARD = 5,
    CARD_TRASH_STATE_FADE_IN = 6,
    CARD_TRASH_STATE_CLEAR_WINDOW = 7,
    CARD_TRASH_STATE_SHOW_REMOVED = 8,
    CARD_TRASH_STATE_WAIT_REMOVED = 9,
    CARD_TRASH_STATE_RETURN_MAIN = 10,
};

enum {
    CARD_MOVE_STATE_START = 0,
    CARD_MOVE_STATE_SET_WINDOWS = 1,
    CARD_MOVE_STATE_FADE_OUT = 2,
    CARD_MOVE_STATE_SWAP = 3,
    CARD_MOVE_STATE_FADE_IN = 4,
    CARD_MOVE_STATE_CLEAR_WINDOWS = 5,
    CARD_MOVE_STATE_END = 6,
};

enum {
    CARD_EXIT_STATE_START = 0,
    CARD_EXIT_STATE_CHECK_FULL = 1,
    CARD_EXIT_STATE_SHOW_FULL_PROMPT = 2,
    CARD_EXIT_STATE_WAIT_PROMPT = 3,
    CARD_EXIT_STATE_WAIT_CONFIRM = 4,
    CARD_EXIT_STATE_CHECK_CHANGED = 5,
    CARD_EXIT_STATE_SHOW_SAVING = 6,
    CARD_EXIT_STATE_WAIT_SAVING_MESSAGE = 7,
    CARD_EXIT_STATE_WAIT_OPEN_EFFECT = 8,
    CARD_EXIT_STATE_WAIT_SAVE = 9,
    CARD_EXIT_STATE_END = 10,
};

enum {
    CARD_FULL_STATE_SHOW_MESSAGE = 0,
    CARD_FULL_STATE_WAIT_MESSAGE = 1,
    CARD_FULL_STATE_RETURN_MAIN = 2,
};

enum {
    ALBUM_OPEN_STATE_IDLE = 0,
    ALBUM_OPEN_STATE_FRONT_PRIORITY = 1,
    ALBUM_OPEN_STATE_FADE_IN = 2,
    ALBUM_OPEN_STATE_START_DELAY = 3,
    ALBUM_OPEN_STATE_START_SHAKE = 4,
    ALBUM_OPEN_STATE_WAIT_SHAKE = 5,
    ALBUM_OPEN_STATE_FADE_OUT = 6,
    ALBUM_OPEN_STATE_END_DELAY = 7,
    ALBUM_OPEN_STATE_RESTORE_PRIORITY = 8,
};

enum {
    ALBUM_SHAKE_STATE_LOAD_STEP = 0,
    ALBUM_SHAKE_STATE_ANIMATE_STEP = 1,
    ALBUM_SHAKE_STATE_NEXT_STEP = 2,
    ALBUM_SHAKE_STATE_DONE = 3,
};

// Mystery Gift's cards: the album of saved cards, where they are looked at, moved and thrown away, and the card shown
// on the top screen, with the Pokémon of a Pokémon gift coming out of it. Our names; swan has none for this overlay

#define CARD_SLOTS 12
#define CARDS_PER_PAGE 4
// The cursor's position below the cards, on the button that leaves
enum {
    CURSOR_TOP_LEFT = 0,
    CURSOR_TOP_RIGHT = 1,
    CURSOR_BOTTOM_LEFT = 2,
    CURSOR_BOTTOM_RIGHT = 3,
    CURSOR_BACK = 4,
};

// A card of the album: a copy of the saved gift, and its date drawn into a bitmap
typedef struct {
    BOOL used;
    MysteryGift gift;
    GFLBitmap *dateBitmap;
    u8 unkD4[8];
} MysteryCard;

// Where a card of a page is drawn: its frame's tile, its date window's tile and its icon
typedef struct {
    u8 x;
    u8 y;
    u8 windowX;
    u8 windowY;
    s16 iconX;
    s16 iconY;
} MysteryCardPosition;

// The colors a palette cycles between
typedef struct {
    u16 colors[16];
    u16 from[16];
    u16 to[16];
} MysteryPaletteFade;

typedef struct {
    s32 x;
    s32 y;
} MysteryAlbumPosition;

// The card's shake when its Pokémon comes out: steps that each turn and move the Pokémon in some frames
typedef struct {
    u16 rotation;
    u16 fromRotation;
    u16 toRotation;
    s8 dir;
    u8 state;
    u16 step;
    u16 stepCount;
    u32 frame;
    u32 frames;
    MysteryAlbumPosition from;
    MysteryAlbumPosition to;
    MysteryAlbumPosition pos;
} MysteryAlbumShake;

struct MysteryCardView {
    MysteryCardViewSetup setup;
    HeapID heapId;
    MysteryCard cards[CARD_SLOTS];
    // Set when the cursor or the page changed, to show the card under the cursor
    BOOL moved;
    MysteryAlbum *albums[CARD_SLOTS];
    // The card whose Pokémon was brought out by a touch
    MysteryAlbum *opened;
    MysteryCardResource *res;
    MysteryTextLine *pageLine;
    MysteryTextWindow *textWindow;
    MysteryMessageWindow *messageWindow;
    MysteryYesNumber *yesNumber;
    MysterySequence *seq;
    int page;
    int cursor;
    // Which half of the 512-pixel BG shows the page
    BOOL bgHalf;
    // Set when a card was moved or thrown away, to save the album when leaving
    BOOL changed;
    u32 scrollFrame;
    s8 scrollDirection;
    // The card being moved
    u16 moveSlot;
    BOOL moving;
    // Whether the cursor went to the back button from the left column
    BOOL fromLeft;
    u32 fadeFrame;
    CellActor *cursorActor;
    CellActor *moveCursor;
    CellActor *arrows[2];
    u32 chars;
    u32 cellAnims;
    u32 palette;
    // The date windows of the cards, for both halves of the BG
    BmpWindow *windows[CARDS_PER_PAGE * 2];
    CellActor *icons[CARDS_PER_PAGE * 2];
    u32 iconChars[CARDS_PER_PAGE * 2];
    u32 iconCellAnims[CARDS_PER_PAGE * 2];
    u32 iconPalettes[CARDS_PER_PAGE * 2];
    u32 pokemonIconPalette;
    u16 paletteFrame;
    MysteryPaletteFade fades[2];
};

struct MysteryCardResource {
    MysteryTextWindow *textWindow;
    u32 palette;
    u32 chars;
    u32 cellAnims;
    u32 pokemonPalette;
    u32 pokemonChars;
    u32 pokemonCellAnims;
    CellActor *icon;
    CellActor *pokemon;
    MysteryPaletteFade fade;
    BOOL isMain;
    u32 pokemonPaletteNumber;
    u32 bgPriority;
    u32 textBgPriority;
    u16 bg;
    u16 textBg;
    u32 vramType;
    u32 paletteType;
    MysteryCardResourceSetup setup;
};

struct MysteryAlbum {
    MysteryCard card;
    u16 state;
    u16 frame;
    BOOL isEgg;
    u16 species;
    u16 form;
    u32 voice;
    MysteryAlbumShake shake;
    HeapID heapId;
    MysteryCardResource *res;
    MysteryGift *gift;
    GameData *gameData;
    TCB *tcb;
    BOOL loaded;
    BOOL paletteOnly;
    void *charBuf;
    NNSG2dCharacterData *chars;
    void *paletteBuf;
    NNSG2dPaletteData *palette;
    MysteryTextWindowCopy *textCopy;
};

static void MysteryCardView_LoadGraphics(MysteryCardView *view, HeapID heapId);
static void MysteryCardView_FreeGraphics(MysteryCardView *view);
static void MysteryCardView_DrawPage(MysteryCardView *view, BOOL shown, BOOL left, u32 page, HeapID heapId);
static void MysteryCardView_ClearPage(MysteryCardView *view, BOOL shown);
static void MysteryCardView_DrawCard(MysteryCardView *view, BOOL shown, BOOL left, u32 page, u16 index, HeapID heapId);
static void MysteryCardView_ClearCard(MysteryCardView *view, BOOL shown, u16 index);
static void MysteryCardView_StartScroll(MysteryCardView *view, BOOL left);
static BOOL MysteryCardView_Scroll(MysteryCardView *view);
static void MysteryCardView_ThrowAway(MysteryCardView *view, int slot);
static void MysteryCardView_Swap(MysteryCardView *view, u32 slot1, u32 slot2);
static int MysteryCardView_GetPageCount(MysteryCardView *view);
static u32 MysteryCardView_GetCardCount(MysteryCardView *view);
static void MysteryCard_Init(MysteryCard *card, const MysteryGift *gift, const MysteryCardViewSetup *setup,
                             HeapID heapId);
static void MysteryCard_Exit(MysteryCard *card);
static BOOL MysteryCard_IsUsed(MysteryCard *card);
static GFLBitmap *MysteryCard_GetDateBitmap(MysteryCard *card);
static ArcTool *MysteryCard_OpenIconArc(MysteryCard *card, HeapID heapId);
static u32 MysteryCard_GetIconPaletteFile(MysteryCard *card);
static u32 MysteryCard_GetPokemonIconPalette(MysteryCard *card);
static u32 MysteryCard_GetIconCharFile(MysteryCard *card);
static u32 MysteryCard_GetIconCellFile(MysteryCard *card);
static u32 MysteryCard_GetIconAnimFile(MysteryCard *card);
static u8 MysteryCard_GetKind(MysteryCard *card);
static MysteryGift *MysteryCard_GetGift(MysteryCard *card);
static BOOL MysteryCard_IsDelivered(MysteryCard *card);
static u32 MysteryCard_GetFramePalette(MysteryCard *card);
static u32 MysteryCard_GetBgPalette(MysteryCard *card);
static void MysteryCardView_SequenceMain(MysterySequence *seq, u32 *state, void *work);
static void MysteryCardView_SequenceMenu(MysterySequence *seq, u32 *state, void *work);
static void MysteryCardView_SequenceThrowAway(MysterySequence *seq, u32 *state, void *work);
static void MysteryCardView_SequenceMove(MysterySequence *seq, u32 *state, void *work);
static void MysteryCardView_SequenceExit(MysterySequence *seq, u32 *state, void *work);
static void MysteryCardView_SequenceFull(MysterySequence *seq, u32 *state, void *work);
static void MysteryPaletteFade_Init(MysteryPaletteFade *fade, ArcTool *arc, u32 fileId, u8 to, u8 from, HeapID heapId);
static void MysteryPaletteFade_Update(MysteryPaletteFade *fade, u32 type, u32 palette, u16 angle);
static void MysteryCardResource_Update(MysteryCardResource *res);
static void Mystery_SetBlendAlphaMain(int eva, int evb);
static void Mystery_SetBlendAlphaSub(int eva, int evb);
static void MysteryCardResource_LoadBg(const MysteryCardResourceSetup *setup, MysteryCard *card, HeapID heapId);
static void MysteryCardResource_LoadBgPalette(const MysteryCardResourceSetup *setup, MysteryCard *card, HeapID heapId);
static void MysteryAlbum_LoadIcon(MysteryAlbum *album, MysteryCardResource *res, HeapID heapId);
static void MysteryAlbum_Close(MysteryAlbum *album);
static void MysteryAlbum_VBlank(TCB *tcb, void *work);
static void MysteryCardResource_Clear(MysteryCardResource *res);
static void MysteryAlbumShake_Init(MysteryAlbumShake *shake, u16 rotation, s32 x, s32 y);
static BOOL MysteryAlbumShake_Update(MysteryAlbumShake *shake, u16 *rotation, MysteryAlbumPosition *pos);

// The BG palettes of the main and of the sub screen. No code loads from it: its reads have constant indices
static const u8 sBgPaletteTypes[2] = { PALTYPE_MAIN_BG, PALTYPE_SUB_BG };

// The shake's steps
static const s8 sShakeFrames[11] = { 2, 3, 3, 2, 2, 1, 1, 1, 0, 0, 10 };
static const s8 sShakeDirs[11] = { 1, -1, 1, 0, 0, 0, 0, 0, 0, 0, 0 };

// The BG palettes of a card's frame by the gift's kind, 5 palettes later for a gift not picked up yet
static const u32 sCardPalettes[5] = { 0, 0, 1, 2, 2 };
// The palettes of the card on the top screen by the gift's kind, 3 palettes later for a gift picked up
static const u32 sCardBgPalettes[5] = { 0, 0, 1, 2, 2 };

static const u16 sShakeRotations[11] = { 0x71c, 0xf8e2, 0xffff, 0, 0, 0, 0, 0, 0, 0, 0 };

static const MysteryCardPosition sCardPositions[CARDS_PER_PAGE] = {
    { 3, 4, 4, 8, 92, 45 },
    { 18, 4, 19, 8, 212, 45 },
    { 3, 12, 4, 16, 92, 110 },
    { 18, 12, 19, 16, 212, 110 },
};

// The texts of the album: its title, and the back button
static const MysteryTextWindowEntry sAlbumEmptyTexts[2] = {
    { 1, 1, 30, 2, 0x44, NULL, 1, 0, 0, PRINT_COLOR(14, 15, 0) },
    { 23, 20, 7, 2, 0x46, NULL, 1, 0, 0, PRINT_COLOR(14, 15, 2) },
};

// The same with the hint of the buttons, when the album has cards
static const MysteryTextWindowEntry sAlbumTexts[3] = {
    { 1, 1, 30, 2, 0x44, NULL, 1, 0, 0, PRINT_COLOR(14, 15, 0) },
    { 1, 22, 11, 2, 0x45, NULL, 0, 0, 0, PRINT_COLOR(14, 15, 10) },
    { 23, 20, 7, 2, 0x46, NULL, 1, 0, 0, PRINT_COLOR(14, 15, 2) },
};

static const MysteryAlbumPosition sShakePositions[11] = {
    { 189, 112 }, { 179, 112 }, { 187, 112 }, { 181, 112 }, { 186, 112 }, { 182, 112 },
    { 183, 112 }, { 185, 112 }, { 183, 112 }, { 184, 112 }, { 184, 112 },
};

MysteryCardView *MysteryCardView_Create(const MysteryCardViewSetup *setup, HeapID heapId) {
    MysteryCardView *view = GFL_HeapAllocate(heapId, sizeof(MysteryCardView), FALSE, "mystery_album.c", 415);
    u32 count = 0;
    int i;
    MysteryGift gift;
    MysteryCardResourceSetup resourceSetup;
    const MysteryTextWindowEntry *texts;
    u32 textCount;

    MI_CpuFill8(view, 0, sizeof(MysteryCardView));
    view->bgHalf = TRUE;
    view->setup = *setup;
    view->heapId = heapId;
    MIi_CpuClear32(-1, view->iconChars, sizeof(view->iconChars));
    MIi_CpuClear32(-1, view->iconPalettes, sizeof(view->iconPalettes));
    MIi_CpuClear32(-1, view->iconCellAnims, sizeof(view->iconCellAnims));
    for (i = 0; i < MysteryGiftSave_GetCardMax(view->setup.giftSave); i++) {
        if (MysteryGiftSave_IsSlotUsed(view->setup.giftSave, i)) {
            count++;
            MysteryGiftSave_GetCard(view->setup.giftSave, i, &gift);
            MysteryCard_Init(&view->cards[i], &gift, &view->setup, heapId);
        }
    }
    view->seq = MysterySequence_Create(view,
                                       view->setup.mode == MYSTERY_CARD_VIEW_MODE_ALBUM ? MysteryCardView_SequenceMain
                                                                                        : MysteryCardView_SequenceFull,
                                       heapId);
    MysteryCardView_LoadGraphics(view, heapId);
    MysteryCardView_DrawPage(view, TRUE, FALSE, view->page, heapId);
    if (count != 0) {
        texts = sAlbumTexts;
        textCount = 3;
    } else {
        texts = sAlbumEmptyTexts;
        textCount = 2;
    }
    view->textWindow = MysteryTextWindow_Create(FALSE, texts, textCount, 1, 3, view->setup.queue,
                                                view->setup.messageData, view->setup.font, heapId);
    MI_CpuFill8(&resourceSetup, 0, sizeof(MysteryCardResourceSetup));
    resourceSetup.bg = 6;
    resourceSetup.textBg = 4;
    resourceSetup.bgPalette = 14;
    resourceSetup.textPalette = 15;
    resourceSetup.iconPalette = 11;
    resourceSetup.pokemonPalette = 14;
    resourceSetup.unit = view->setup.unit;
    resourceSetup.giftSave = view->setup.giftSave;
    resourceSetup.messageData = view->setup.messageData;
    resourceSetup.font = view->setup.font;
    resourceSetup.queue = view->setup.queue;
    resourceSetup.wordSet = view->setup.wordSet;
    view->res = MysteryCardResource_Create(&resourceSetup, heapId);
    if (MysteryCardView_GetCardCount(view) != 0) {
        for (i = 0; i < CARD_SLOTS; i++) {
            if (MysteryCard_IsUsed(&view->cards[i])) {
                view->albums[i] = MysteryAlbum_CreateReceived(MysteryCard_GetGift(&view->cards[i]), view->res,
                                                              setup->gameData, heapId);
            }
        }
        MysteryAlbum_SetVisible(view->albums[0], FALSE);
        GFL_HeapStatusValidate(HEAPID_MYSTERY);
    }
    GFL_BGSystemMoveBG(3, BG_MOVE_SET_Y, 0);
    GFL_BGSystemMoveBG(7, BG_MOVE_SET_Y, 0);
    return view;
}

void MysteryCardView_Delete(MysteryCardView *view) {
    int i;

    for (i = 0; i < CARD_SLOTS; i++) {
        if (view->albums[i] != NULL) {
            MysteryAlbum_Delete(view->albums[i]);
            view->albums[i] = NULL;
        }
    }
    MysteryCardResource_Delete(view->res);
    if (view->messageWindow != NULL) {
        MysteryMessageWindow_Delete(view->messageWindow);
        view->messageWindow = NULL;
    }
    GFL_BGSystemMoveBG(3, BG_MOVE_SET_X, 0);
    GFL_BGSystemMoveBG(2, BG_MOVE_SET_X, 0);
    MysteryTextWindow_Clear(view->textWindow);
    MysteryTextWindow_Delete(view->textWindow);
    MysteryCardView_ClearPage(view, TRUE);
    MysteryCardView_ClearPage(view, FALSE);
    MysteryCardView_FreeGraphics(view);
    for (i = 0; i < MysteryGiftSave_GetCardMax(view->setup.giftSave); i++) {
        MysteryCard_Exit(&view->cards[i]);
    }
    GFL_BGSystemClearScript(4);
    GFL_BGSystemClearScript(6);
    GFL_BGSystemQueueScriptLoad(4);
    GFL_BGSystemQueueScriptLoad(6);
    MysterySequence_Delete(view->seq);
    GFL_HeapFree(view);
}

// The slot of the card under the cursor
static inline int MysteryCardView_GetSlot(const MysteryCardView *view) {
    return view->cursor + view->page * 4;
}

void MysteryCardView_Main(MysteryCardView *view) {
    BOOL shown;

    MysterySequence_Main(view->seq);
    MysteryCardResource_Update(view->res);
    if (view->moved) {
        shown = FALSE;
        if (view->opened != NULL) {
            MysteryAlbum_Close(view->opened);
            view->opened = NULL;
        }
        if (view->cursor < CURSOR_BACK && MysteryCard_IsUsed(&view->cards[MysteryCardView_GetSlot(view)])) {
            MysteryAlbum_SetVisible(view->albums[MysteryCardView_GetSlot(view)], TRUE);
            shown = TRUE;
        }
        if (!shown) {
            MysteryCardResource_Clear(view->res);
        }
        view->moved = FALSE;
    }
    if (view->paletteFrame + 0x400 >= 0x10000) {
        view->paletteFrame = view->paletteFrame + 0x400 - 0x10000;
    } else {
        view->paletteFrame += 0x400;
    }
    MysteryPaletteFade_Update(&view->fades[0], 14, 0, view->paletteFrame);
    MysteryPaletteFade_Update(&view->fades[1], 14, 2, view->paletteFrame);
}

void MysteryCardView_Draw(MysteryCardView *view) {
    int i;

    MysteryTextWindow_Update(view->textWindow);
    if (view->pageLine != NULL) {
        MysteryTextLine_Update(view->pageLine);
    }
    for (i = 0; i < CARD_SLOTS; i++) {
        if (view->albums[i] != NULL) {
            if (view->albums[i] != NULL) {
                MysteryAlbum_Main(view->albums[i]);
            }
        }
    }
}

BOOL MysteryCardView_IsEnd(MysteryCardView *view) {
    return MysterySequence_IsEnd(view->seq);
}

// Loads the album's BGs, its windows and its cursor and arrows
static void MysteryCardView_LoadGraphics(MysteryCardView *view, HeapID heapId) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_MYSTERY, heapId);
    int i;
    MysteryCardPosition pos;
    CellActorSetup actorSetup;

    GFL_G2DIOLoadArcNCLRDefault(arc, 1, sBgPaletteTypes[0], 0, 0x140, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 10, 3, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 17, 3, 0, 0, FALSE, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 10, 1, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 19, 1, 0, 0, FALSE, heapId);
    GFL_BGSystemLoadScript(3);
    GFL_G2DIOLoadArcNCLRDefault(arc, 1, sBgPaletteTypes[1], 0, 0x140, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 10, 7, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 18, 7, 0, 0, FALSE, heapId);
    GFL_ArcToolFree(arc);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_FONT, heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 5, sBgPaletteTypes[0], 0x1e0, 0x20, heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 5, sBgPaletteTypes[1], 0x1e0, 0x20, heapId);
    GFL_ArcToolFree(arc);
    GFL_BGSystemFillChar(1, 0, 1, 0);
    GFL_BGSystemFillChar(2, 0, 1, 0);
    LoadSystemMessageBox(0, 1, 13, 0, heapId);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEICON, heapId);
    view->pokemonIconPalette = CellActorSystem_LoadPlttEx(arc, PokemonIcon_GetPaletteFile(), 0, 0x180, heapId);
    GFL_ArcToolFree(arc);
    for (i = 0; i < CARDS_PER_PAGE * 2; i++) {
        if (i >= CARDS_PER_PAGE) {
            pos = sCardPositions[i - CARDS_PER_PAGE];
            pos.x += 32;
            pos.windowX += 32;
        } else {
            pos = sCardPositions[i];
        }
        view->windows[i] = BmpWindow_CreateDynamic(2, pos.windowX, pos.windowY, 10, 2, 15, FALSE);
        BmpWindow_FlushMap(view->windows[i]);
        GFL_BGSystemLoadScript(2);
    }
    view->pageLine = MysteryTextLine_Create(FALSE, 1, 13, 22, 6, 2, 3, view->setup.queue, heapId);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_MYSTERY, heapId);
    view->palette = CellActorSystem_LoadPlttRange(arc, 0, 0, 0, 0, 6, heapId);
    view->cellAnims = CellActorSystem_LoadCellAnims(arc, 32, 35, heapId);
    view->chars = CellActorSystem_LoadChars(arc, 9, FALSE, 0, heapId);
    MysteryPaletteFade_Init(&view->fades[0], arc, 0, 0, 1, heapId);
    MysteryPaletteFade_Init(&view->fades[1], arc, 0, 2, 3, heapId);
    GFL_ArcToolFree(arc);
    MI_CpuFill8(&actorSetup, 0, sizeof(CellActorSetup));
    actorSetup.x = 0;
    actorSetup.y = 24;
    actorSetup.bgPriority = 1;
    actorSetup.priority = 1;
    view->cursorActor =
        CellActor_Create(view->setup.unit, view->chars, view->palette, view->cellAnims, &actorSetup, 0, heapId);
    actorSetup.sequence = 2;
    view->moveCursor =
        CellActor_Create(view->setup.unit, view->chars, view->palette, view->cellAnims, &actorSetup, 0, heapId);
    CellActor_SetVisible(view->moveCursor, FALSE);
    actorSetup.priority = 0;
    for (i = 0; i < 2; i++) {
        if (i == 0) {
            actorSetup.x = 16;
            actorSetup.y = 16;
            actorSetup.sequence = 9;
        } else {
            actorSetup.x = 240;
            actorSetup.y = 16;
            actorSetup.sequence = 9;
        }
        view->arrows[i] =
            CellActor_Create(view->setup.unit, view->chars, view->palette, view->cellAnims, &actorSetup, 0, heapId);
        CellActor_SetAutoAnim(view->arrows[i], TRUE);
        CellActor_SetVisible(view->arrows[i], FALSE);
        if (i == 0) {
            CellActor_SetFlip(view->arrows[i], 1, TRUE);
        } else {
            CellActor_SetFlip(view->arrows[i], 1, FALSE);
        }
    }
    GFL_BGSystemSetBGEnabled(2, TRUE);
}

static void MysteryCardView_FreeGraphics(MysteryCardView *view) {
    int i;

    GFL_BGSystemFreeFilledChar(2, 1, 0);
    GFL_BGSystemFreeFilledChar(1, 1, 0);
    for (i = 0; i < 2; i++) {
        CellActor_Delete(view->arrows[i]);
    }
    CellActor_Delete(view->moveCursor);
    CellActor_Delete(view->cursorActor);
    CellActorSystem_FreeChars(view->chars);
    CellActorSystem_FreeCellAnims(view->cellAnims);
    CellActorSystem_FreePltt(view->palette);
    MysteryTextLine_Delete(view->pageLine);
    view->pageLine = NULL;
    CellActorSystem_FreePltt(view->pokemonIconPalette);
    for (i = 0; i < CARDS_PER_PAGE * 2; i++) {
        BmpWindow_Free(view->windows[i]);
    }
}

// Draws the cards of a page and its number, on the half of the BG that shows or on the other when the page scrolls
// in from the left or the right
static void MysteryCardView_DrawPage(MysteryCardView *view, BOOL shown, BOOL left, u32 page, HeapID heapId) {
    int i;
    StringBuf *str;
    StringBuf *fmt;

    for (i = 0; i < CARDS_PER_PAGE; i++) {
        MysteryCardView_DrawCard(view, shown, left, page, i, heapId);
    }
    str = GFL_StringBufCreate(128, heapId);
    fmt = GFL_MessageDataLoadStringBufferNew(view->setup.messageData, 0x47);
    WordSetNumber(view->setup.wordSet, 0, page + 1, 1, 1, TRUE);
    WordSetNumber(view->setup.wordSet, 1, MysteryCardView_GetPageCount(view), 1, 1, TRUE);
    GFL_WordSetFormatStringBuffer(view->setup.wordSet, str, fmt);
    MysteryTextLine_SetColor(view->pageLine, PRINT_COLOR(14, 15, 10));
    MysteryTextLine_SetPosition(view->pageLine, 0, 0, 1);
    MysteryTextLine_PrintString(view->pageLine, str, view->setup.font);
    GFL_StringBufFree(str);
    GFL_StringBufFree(fmt);
    GFL_BGSystemLoadScript(3);
}

static void MysteryCardView_ClearPage(MysteryCardView *view, BOOL shown) {
    int i;

    for (i = 0; i < CARDS_PER_PAGE; i++) {
        MysteryCardView_ClearCard(view, shown, i);
    }
    GFL_BGSystemLoadScript(3);
}

// Loads a card's icon (its palette, unless it's a Pokémon's, its cells and its characters) for a window's slot
static inline void MysteryCardView_LoadIcon(MysteryCardView *view, MysteryCard *card, u32 win, HeapID heapId) {
    ArcTool *arc = MysteryCard_OpenIconArc(card, heapId);

    if (MysteryCard_GetKind(card) != MYSTERY_GIFT_KIND_POKEMON) {
        view->iconPalettes[win] =
            CellActorSystem_LoadPlttRange(arc, MysteryCard_GetIconPaletteFile(card), 0, (win + 4) * 32, 0, 1, heapId);
    }
    view->iconCellAnims[win] = CellActorSystem_LoadCellAnims(arc, MysteryCard_GetIconCellFile(card),
                                                             MysteryCard_GetIconAnimFile(card), heapId);
    view->iconChars[win] = CellActorSystem_LoadChars(arc, MysteryCard_GetIconCharFile(card), FALSE, 0, heapId);
    GFL_ArcToolFree(arc);
}

static void MysteryCardView_DrawCard(MysteryCardView *view, BOOL shown, BOOL left, u32 page, u16 index, HeapID heapId) {
    MysteryCard *card = &view->cards[index + page * 4];
    u32 win = index;
    MysteryCardPosition pos = sCardPositions[index];
    GFLBitmap *date;
    CellActorSetup actorSetup;
    s16 dx;
    s16 dy;
    u32 palette;
    CellActorPosition cursorPos;

    if ((shown && !view->bgHalf) || (!shown && view->bgHalf)) {
        win += CARDS_PER_PAGE;
        pos.x += 32;
        pos.windowX += 32;
    }
    {
        int i;
        int j;

        for (j = 0; j < 2; j++) {
            for (i = 0; i < 2; i++) {
                u8 num = index + page * 4;

                GFL_BGSystemFillScriptArea(3, num % 3 * 64 + 0x58 + num / 3 * 2 + j * 32 + i, pos.x + i - 2, pos.y + j,
                                           1, 1, 3);
            }
        }
    }
    if (!MysteryCard_IsUsed(card)) {
        int i;
        int j;

        for (j = 0; j < 7; j++) {
            for (i = 0; i < 12; i++) {
                GFL_BGSystemFillScriptArea(3, 0x180 + j * 32 + i, pos.x + i, pos.y + j, 1, 1, 3);
            }
        }
        GFL_BitmapFill(BmpWindow_GetBitmap(view->windows[win]), 0);
        BmpWindow_FlushChar(view->windows[win]);
        return;
    }
    {
        int i;
        int j;

        for (j = 0; j < 7; j++) {
            for (i = 0; i < 12; i++) {
                GFL_BGSystemFillScriptArea(3, 0x40 + j * 32 + i, pos.x + i, pos.y + j, 1, 1, 5);
            }
        }
    }
    GFL_BGSystemSetScriptPaletteNumber(3, pos.x, pos.y, 12, 7, MysteryCard_GetFramePalette(card));
    date = MysteryCard_GetDateBitmap(card);
    GFL_BitmapCopy(date, BmpWindow_GetBitmap(view->windows[win]));
    BmpWindow_FlushChar(view->windows[win]);
    MysteryCardView_LoadIcon(view, card, win, heapId);
    dx = 0;
    dy = 0;
    MI_CpuFill8(&actorSetup, 0, sizeof(CellActorSetup));
    actorSetup.y = pos.iconY;
    actorSetup.bgPriority = 1;
    if (MysteryCard_GetKind(card) == MYSTERY_GIFT_KIND_ITEM) {
        dx = 4;
        dy = 8;
    }
    if (shown) {
        actorSetup.x = pos.iconX;
    } else if (left) {
        actorSetup.x = pos.iconX - 256;
    } else if (!left) {
        actorSetup.x = pos.iconX + 256;
    } else {
        actorSetup.x = pos.iconX;
    }
    actorSetup.x += dx;
    actorSetup.y += dy;
    if (MysteryCard_GetKind(card) == MYSTERY_GIFT_KIND_POKEMON) {
        palette = view->pokemonIconPalette;
    } else {
        palette = view->iconPalettes[win];
    }
    view->icons[win] = CellActor_Create(view->setup.unit, view->iconChars[win], palette, view->iconCellAnims[win],
                                        &actorSetup, 0, view->heapId);
    CellActor_SetPalette(view->icons[win], (u8)MysteryCard_GetPokemonIconPalette(card), 0);
    CellActor_SetVisible(view->icons[win], TRUE);
    if (view->moving && view->moveSlot == index + page * 4) {
        cursorPos.x = sCardPositions[index].x * 8 - 24;
        cursorPos.y = sCardPositions[index].y * 8 - 8;
        if (!shown) {
            if (left) {
                cursorPos.x -= 256;
            } else if (!left) {
                cursorPos.x += 256;
            }
        }
        CellActor_SetSurfacePosition(view->moveCursor, &cursorPos, 0);
    }
}

static void MysteryCardView_ClearCard(MysteryCardView *view, BOOL shown, u16 index) {
    MysteryCardPosition pos = sCardPositions[index];
    int i;
    int j;

    if ((shown && !view->bgHalf) || (!shown && view->bgHalf)) {
        index += CARDS_PER_PAGE;
        pos.x += 32;
        pos.windowX += 32;
    }
    for (j = 0; j < 7; j++) {
        for (i = 0; i < 12; i++) {
            GFL_BGSystemFillScriptArea(3, 0x180 + j * 32 + i, pos.x + i, pos.y + j, 1, 1, 3);
        }
    }
    GFL_BitmapFill(BmpWindow_GetBitmap(view->windows[index]), 0);
    BmpWindow_FlushChar(view->windows[index]);
    if (view->icons[index] != NULL) {
        CellActor_Delete(view->icons[index]);
        view->icons[index] = NULL;
        if (view->iconPalettes[index] != -1) {
            CellActorSystem_FreePltt(view->iconPalettes[index]);
            view->iconPalettes[index] = -1;
        }
        if (view->iconChars[index] != -1) {
            CellActorSystem_FreeChars(view->iconChars[index]);
            view->iconChars[index] = -1;
        }
        if (view->iconCellAnims[index] != -1) {
            CellActorSystem_FreeCellAnims(view->iconCellAnims[index]);
            view->iconCellAnims[index] = -1;
        }
    }
}

static void MysteryCardView_StartScroll(MysteryCardView *view, BOOL left) {
    view->scrollDirection = left ? -1 : 1;
    view->scrollFrame = 0;
}

// Scrolls the page out and the next in, and returns TRUE when they are done
static BOOL MysteryCardView_Scroll(MysteryCardView *view) {
    int speed;
    int i;
    CellActorPosition pos;
    CellActorPosition screenPosition;

    if (view->scrollDirection != 0) {
        speed = view->scrollDirection * 256 / 16;
        for (i = 0; i < CARDS_PER_PAGE * 2; i++) {
            if (view->icons[i] != NULL) {
                CellActor_GetSurfacePosition(view->icons[i], &pos, 0);
                pos.x -= speed;
                CellActor_SetSurfacePosition(view->icons[i], &pos, 0);
                CellActor_GetSurfacePosition(view->icons[i], &screenPosition, 0);
                if (screenPosition.x >= -16 && screenPosition.x <= 272 && screenPosition.y >= -16 &&
                    screenPosition.y <= 208) {
                    CellActor_SetVisible(view->icons[i], TRUE);
                } else {
                    CellActor_SetVisible(view->icons[i], FALSE);
                }
            }
        }
        if (view->moving) {
            CellActor_GetSurfacePosition(view->moveCursor, &pos, 0);
            pos.x -= speed;
            CellActor_SetSurfacePosition(view->moveCursor, &pos, 0);
            if (pos.x >= -96 && pos.x <= 352 && pos.y >= -96 && pos.y <= 288) {
                CellActor_SetVisible(view->moveCursor, TRUE);
            } else {
                CellActor_SetVisible(view->moveCursor, FALSE);
            }
        }
        GFL_BGSystemMoveBG(3, BG_MOVE_RIGHT, speed);
        GFL_BGSystemMoveBG(2, BG_MOVE_RIGHT, speed);
        if (view->scrollFrame++ >= 15) {
            view->bgHalf ^= TRUE;
            view->scrollDirection = 0;
        }
        return FALSE;
    }
    return TRUE;
}

// Throws away the card in the slot, and moves the cards after it up
static void MysteryCardView_ThrowAway(MysteryCardView *view, int slot) {
    MysteryGift gift;
    u32 i;
    MysteryAlbum *album;

    MysteryGiftSave_RemoveCard(view->setup.giftSave, slot);
    for (i = 0; i < MysteryGiftSave_GetCardMax(view->setup.giftSave); i++) {
        MysteryCard_Exit(&view->cards[i]);
    }
    for (i = 0; i < MysteryGiftSave_GetCardMax(view->setup.giftSave); i++) {
        if (MysteryGiftSave_IsSlotUsed(view->setup.giftSave, i)) {
            MysteryGiftSave_GetCard(view->setup.giftSave, i, &gift);
            MysteryCard_Init(&view->cards[i], &gift, &view->setup, view->heapId);
        }
    }
    if (view->albums[slot] != NULL) {
        MysteryAlbum_Delete(view->albums[slot]);
        view->albums[slot] = NULL;
    }
    for (; slot < CARD_SLOTS - 1; slot++) {
        album = view->albums[slot];
        if (album == NULL) {
            view->albums[slot] = view->albums[slot + 1];
            view->albums[slot + 1] = album;
        }
    }
    view->changed = TRUE;
}

// Swaps the cards of two slots
static void MysteryCardView_Swap(MysteryCardView *view, u32 slot1, u32 slot2) {
    MysteryGift gift;
    u32 i;

    MysteryGiftSave_SwapCards(view->setup.giftSave, slot1, slot2);
    for (i = 0; i < MysteryGiftSave_GetCardMax(view->setup.giftSave); i++) {
        MysteryCard_Exit(&view->cards[i]);
    }
    for (i = 0; i < MysteryGiftSave_GetCardMax(view->setup.giftSave); i++) {
        if (MysteryGiftSave_IsSlotUsed(view->setup.giftSave, i)) {
            MysteryGiftSave_GetCard(view->setup.giftSave, i, &gift);
            MysteryCard_Init(&view->cards[i], &gift, &view->setup, view->heapId);
        }
    }
    MysteryAlbum_Delete(view->albums[slot1]);
    MysteryAlbum_Delete(view->albums[slot2]);
    view->albums[slot1] = MysteryAlbum_CreateReceived(MysteryCard_GetGift(&view->cards[slot1]), view->res,
                                                      view->setup.gameData, view->heapId);
    view->albums[slot2] = MysteryAlbum_CreateReceived(MysteryCard_GetGift(&view->cards[slot2]), view->res,
                                                      view->setup.gameData, view->heapId);
    view->changed = TRUE;
}

// The number of pages
static int MysteryCardView_GetPageCount(MysteryCardView *view) {
    return CARD_SLOTS / CARDS_PER_PAGE;
}

// The number of cards
static u32 MysteryCardView_GetCardCount(MysteryCardView *view) {
    u32 i = 0;
    u32 count = 0;

    for (i = 0; i < MysteryGiftSave_GetCardMax(view->setup.giftSave); i++) {
        if (MysteryCard_IsUsed(&view->cards[i])) {
            count++;
        }
    }
    return count;
}

static void MysteryCard_Init(MysteryCard *card, const MysteryGift *gift, const MysteryCardViewSetup *setup,
                             HeapID heapId) {
    s32 date;
    StringBuf *str;
    StringBuf *fmt;
    s16 x;
    s16 y;

    MI_CpuFill8(card, 0, sizeof(MysteryCard));
    if (gift != NULL) {
        card->used = TRUE;
        card->gift = *gift;
        card->dateBitmap = GFL_BitmapCreate(10, 2, 32, heapId);
        date = gift->date;
        str = GFL_StringBufCreate(128, heapId);
        fmt = GFL_MessageDataLoadStringBufferNew(setup->messageData, 0x48);
        WordSetNumber(setup->wordSet, 0, (u16)(date >> 16), 4, 1, TRUE);
        WordSetNumber(setup->wordSet, 1, (u8)(date >> 8), 2, 0, TRUE);
        WordSetNumber(setup->wordSet, 2, (u8)date, 2, 0, TRUE);
        GFL_WordSetFormatStringBuffer(setup->wordSet, str, fmt);
        x = 40;
        x -= GFL_FontGetBlockWidth(str, setup->font, 0) / 2;
        y = 8;
        y -= GFL_FontGetBlockHeight(str, setup->font) / 2;
        GFL_TextRendererDrawToBitmap(card->dateBitmap, x, y, str, setup->font);
        GFL_StringBufFree(str);
        GFL_StringBufFree(fmt);
    }
}

static void MysteryCard_Exit(MysteryCard *card) {
    if (card->used) {
        GFL_BitmapFree(card->dateBitmap);
        MI_CpuFill8(card, 0, sizeof(MysteryCard));
    }
}

static BOOL MysteryCard_IsUsed(MysteryCard *card) {
    return card->used;
}

static GFLBitmap *MysteryCard_GetDateBitmap(MysteryCard *card) {
    return card->dateBitmap;
}

// The archive of the gift's icon
static ArcTool *MysteryCard_OpenIconArc(MysteryCard *card, HeapID heapId) {
    switch (MysteryCard_GetKind(card)) {
    case MYSTERY_GIFT_KIND_POKEMON:
        return GFL_ArcSystemCreateFileHandle(ARCID_POKEICON, heapId);
    case MYSTERY_GIFT_KIND_ITEM:
        return GFL_ArcSystemCreateFileHandle(ARCID_ITEMGRA, heapId);
    default:
        return GFL_ArcSystemCreateFileHandle(ARCID_MYSTERY, heapId);
    }
}

// The palette file of the gift's icon
static u32 MysteryCard_GetIconPaletteFile(MysteryCard *card) {
    switch (MysteryCard_GetKind(card)) {
    case MYSTERY_GIFT_KIND_POKEMON:
        return PokemonIcon_GetPaletteFile();
    case MYSTERY_GIFT_KIND_ITEM:
        return GetItemGraphicsDataID(MysteryCard_GetGift(card)->value, ITEM_FILE_ICON_PLTT);
    default:
        return 3;
    }
}

// The palette of a Pokémon gift's icon
static u32 MysteryCard_GetPokemonIconPalette(MysteryCard *card) {
    if (MysteryCard_GetKind(card) == MYSTERY_GIFT_KIND_POKEMON) {
        MysteryGiftPokemon *pokemon = (MysteryGiftPokemon *)MysteryCard_GetGift(card);

        return PokemonIcon_GetPalette(pokemon->species, pokemon->form, pokemon->gender, pokemon->isEgg);
    }
    return 0;
}

// The character file of the gift's icon
static u32 MysteryCard_GetIconCharFile(MysteryCard *card) {
    MysteryGiftPokemon *pokemon;

    switch (MysteryCard_GetKind(card)) {
    case MYSTERY_GIFT_KIND_POKEMON:
        pokemon = (MysteryGiftPokemon *)MysteryCard_GetGift(card);
        return PokemonParty_GetIconIndex(pokemon->species, pokemon->form, pokemon->gender, pokemon->isEgg);
    case MYSTERY_GIFT_KIND_ITEM:
        return GetItemGraphicsDataID(MysteryCard_GetGift(card)->value, ITEM_FILE_ICON_CHAR);
    default:
        return 12;
    }
}

// The cell file of the gift's icon
static u32 MysteryCard_GetIconCellFile(MysteryCard *card) {
    switch (MysteryCard_GetKind(card)) {
    case MYSTERY_GIFT_KIND_POKEMON:
        return PokemonIcon_GetCellFile_Main();
    case MYSTERY_GIFT_KIND_ITEM:
        return 1;
    default:
        return 0x21;
    }
}

// The animation file of the gift's icon
static u32 MysteryCard_GetIconAnimFile(MysteryCard *card) {
    switch (MysteryCard_GetKind(card)) {
    case MYSTERY_GIFT_KIND_POKEMON:
        return getOBJTileMapping_MainEng();
    case MYSTERY_GIFT_KIND_ITEM:
        return 0;
    default:
        return 0x24;
    }
}

static u8 MysteryCard_GetKind(MysteryCard *card) {
    return card->gift.kind;
}

static MysteryGift *MysteryCard_GetGift(MysteryCard *card) {
    return &card->gift;
}

static BOOL MysteryCard_IsDelivered(MysteryCard *card) {
    return card->gift.delivered;
}

static u32 MysteryCard_GetFramePalette(MysteryCard *card) {
    u8 kind = MysteryCard_GetKind(card);
    u32 offset = MysteryCard_IsDelivered(card) ? 0 : 5;

    return offset + sCardPalettes[kind];
}

static u32 MysteryCard_GetBgPalette(MysteryCard *card) {
    u8 kind = MysteryCard_GetKind(card);
    u32 offset = MysteryCard_IsDelivered(card) ? 3 : 0;

    return offset + sCardBgPalettes[kind];
}

// Moves the cursor and turns the pages
static void MysteryCardView_SequenceMain(MysterySequence *seq, u32 *state, void *work) {
    MysteryCardView *view = work;
    u32 typed;
    int dir;
    BOOL moved;
    int pages;
    int page;
    BOOL left;
    CellActorPosition pos;

    switch (*state) {
    case CARD_VIEW_STATE_INPUT:
        CellActor_SetVisible(view->arrows[0], TRUE);
        CellActor_SetVisible(view->arrows[1], TRUE);
        CellActor_SetVisible(view->cursorActor, TRUE);
        typed = GCTX_HIDGetTypedKeys();
        moved = FALSE;
        dir = 0;
        if (GFL_HIDIsTouchPressed()) {
            u16 slot = view->cursor + view->page * 4;

            view->opened = view->albums[slot];
            if (view->opened != NULL) {
                MysteryAlbum_StartOpen(view->opened);
            }
        }
        if (typed == PAD_BUTTON_L) {
            dir = -1;
        } else if (typed == PAD_BUTTON_R) {
            dir = 1;
        } else if (typed & PAD_KEY_UP) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            switch (view->cursor) {
            case CURSOR_TOP_LEFT:
                if (view->moving) {
                    view->cursor = CURSOR_BOTTOM_LEFT;
                } else {
                    view->fromLeft = TRUE;
                    view->cursor = CURSOR_BACK;
                }
                break;
            case CURSOR_TOP_RIGHT:
                if (view->moving) {
                    view->cursor = CURSOR_BOTTOM_RIGHT;
                } else {
                    view->fromLeft = FALSE;
                    view->cursor = CURSOR_BACK;
                }
                break;
            case CURSOR_BOTTOM_LEFT:
                view->cursor = CURSOR_TOP_LEFT;
                break;
            case CURSOR_BOTTOM_RIGHT:
                view->cursor = CURSOR_TOP_RIGHT;
                break;
            case CURSOR_BACK:
                if (view->fromLeft) {
                    view->cursor = CURSOR_BOTTOM_LEFT;
                } else {
                    view->cursor = CURSOR_BOTTOM_RIGHT;
                }
                break;
            }
            moved = TRUE;
        } else if (typed & PAD_KEY_DOWN) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            switch (view->cursor) {
            case CURSOR_TOP_LEFT:
                view->cursor = CURSOR_BOTTOM_LEFT;
                break;
            case CURSOR_TOP_RIGHT:
                view->cursor = CURSOR_BOTTOM_RIGHT;
                break;
            case CURSOR_BOTTOM_LEFT:
                if (view->moving) {
                    view->cursor = CURSOR_TOP_LEFT;
                } else {
                    view->fromLeft = TRUE;
                    view->cursor = CURSOR_BACK;
                }
                break;
            case CURSOR_BOTTOM_RIGHT:
                if (view->moving) {
                    view->cursor = CURSOR_TOP_RIGHT;
                } else {
                    view->fromLeft = FALSE;
                    view->cursor = CURSOR_BACK;
                }
                break;
            case CURSOR_BACK:
                if (view->fromLeft) {
                    view->cursor = CURSOR_TOP_LEFT;
                } else {
                    view->cursor = CURSOR_TOP_RIGHT;
                }
                break;
            }
            moved = TRUE;
        } else if (typed & PAD_KEY_LEFT) {
            MysteryCardView_GetPageCount(view);
            if (view->cursor == CURSOR_TOP_LEFT || view->cursor == CURSOR_BOTTOM_LEFT) {
                dir = -1;
            } else if (view->cursor != CURSOR_BACK) {
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
            }
            if (view->cursor != CURSOR_BACK) {
                if (view->cursor == CURSOR_TOP_LEFT || view->cursor == CURSOR_TOP_RIGHT) {
                    view->cursor = view->cursor - 1;
                    view->cursor = view->cursor > CURSOR_TOP_RIGHT
                                       ? CURSOR_TOP_LEFT
                                       : (view->cursor < CURSOR_TOP_LEFT ? CURSOR_TOP_RIGHT : view->cursor);
                } else {
                    view->cursor = view->cursor - 1;
                    view->cursor = view->cursor > CURSOR_BOTTOM_RIGHT
                                       ? CURSOR_BOTTOM_LEFT
                                       : (view->cursor < CURSOR_BOTTOM_LEFT ? CURSOR_BOTTOM_RIGHT : view->cursor);
                }
                moved = TRUE;
            }
        } else if (typed & PAD_KEY_RIGHT) {
            MysteryCardView_GetPageCount(view);
            if (view->cursor == CURSOR_TOP_RIGHT || view->cursor == CURSOR_BOTTOM_RIGHT) {
                dir = 1;
            } else if (view->cursor != CURSOR_BACK) {
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
            }
            if (view->cursor != CURSOR_BACK) {
                if (view->cursor == CURSOR_TOP_LEFT || view->cursor == CURSOR_TOP_RIGHT) {
                    view->cursor = view->cursor + 1;
                    view->cursor = view->cursor > CURSOR_TOP_RIGHT
                                       ? CURSOR_TOP_LEFT
                                       : (view->cursor < CURSOR_TOP_LEFT ? CURSOR_TOP_RIGHT : view->cursor);
                } else {
                    view->cursor = view->cursor + 1;
                    view->cursor = view->cursor > CURSOR_BOTTOM_RIGHT
                                       ? CURSOR_BOTTOM_LEFT
                                       : (view->cursor < CURSOR_BOTTOM_LEFT ? CURSOR_BOTTOM_RIGHT : view->cursor);
                }
                moved = TRUE;
            }
        } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
            if (view->cursor == CURSOR_BACK) {
                if (!view->moving) {
                    CellActor_SetVisible(view->arrows[0], FALSE);
                    CellActor_SetVisible(view->arrows[1], FALSE);
                    GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                    MysterySequence_SetNext(seq, MysteryCardView_SequenceExit);
                }
            } else if (MysteryCard_IsUsed(&view->cards[MysteryCardView_GetSlot(view)])) {
                CellActor_SetVisible(view->arrows[0], FALSE);
                CellActor_SetVisible(view->arrows[1], FALSE);
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                if (view->moving) {
                    MysterySequence_SetNext(seq, MysteryCardView_SequenceMove);
                } else {
                    MysterySequence_SetNext(seq, MysteryCardView_SequenceMenu);
                }
            }
        } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            if (view->moving) {
                if (view->messageWindow != NULL) {
                    MysteryMessageWindow_Delete(view->messageWindow);
                    view->messageWindow = NULL;
                }
                CellActor_SetVisible(view->moveCursor, FALSE);
                view->moving = FALSE;
            } else {
                CellActor_SetVisible(view->arrows[0], FALSE);
                CellActor_SetVisible(view->arrows[1], FALSE);
                MysterySequence_SetNext(seq, MysteryCardView_SequenceExit);
            }
        }
        if (dir != 0) {
            pages = MysteryCardView_GetPageCount(view);
            if (dir < 0) {
                if (view->page != 0) {
                    page = view->page - 1;
                } else {
                    page = pages - 1;
                }
                left = TRUE;
            } else if (dir > 0) {
                if (view->page < pages - 1) {
                    page = view->page + 1;
                } else {
                    page = 0;
                }
                left = FALSE;
            }
            GFL_SoundSEPlay(SEQ_SE_SYS_03);
            MysteryCardView_StartScroll(view, left);
            MysteryCardView_ClearPage(view, FALSE);
            MysteryCardView_DrawPage(view, FALSE, left, page, view->heapId);
            view->page = page;
            CellActor_SetVisible(view->cursorActor, FALSE);
            CellActor_SetVisible(view->arrows[0], FALSE);
            CellActor_SetVisible(view->arrows[1], FALSE);
            view->paletteFrame = 0;
            view->moved = TRUE;
            *state = CARD_VIEW_STATE_SCROLL;
        }
        if (moved) {
            if (view->cursor < CURSOR_BACK) {
                pos.x = sCardPositions[view->cursor].x * 8 - 24;
                pos.y = sCardPositions[view->cursor].y * 8 - 8;
                CellActor_SetSequence(view->cursorActor, 0);
            } else {
                pos.x = 176;
                pos.y = 152;
                CellActor_SetSequence(view->cursorActor, 11);
            }
            CellActor_SetSurfacePosition(view->cursorActor, &pos, 0);
            view->paletteFrame = 0;
            view->moved = TRUE;
        }
        break;
    case CARD_VIEW_STATE_SCROLL:
        if (MysteryCardView_Scroll(view)) {
            *state = CARD_VIEW_STATE_INPUT;
        }
        break;
    }
}

// The menu of a card: move it, throw it away or cancel
static void MysteryCardView_SequenceMenu(MysterySequence *seq, u32 *state, void *work) {
    MysteryCardView *view = work;
    CellActorPosition pos;
    MysteryYesNoSetup setup;
    u32 result;

    switch (*state) {
    case CARD_MENU_STATE_SHOW_PROMPT:
        if (view->messageWindow == NULL) {
            view->messageWindow =
                MysteryMessageWindow_Create(0, 15, view->setup.queue, view->setup.font, HEAPID_MYSTERY);
            MysteryMessageWindow_DrawFrame(view->messageWindow, 1, 13);
        }
        MysteryMessageWindow_Print(view->messageWindow, view->setup.messageData, 0x25, MYSTERY_PRINT_QUEUE);
        *state = CARD_MENU_STATE_OPEN_MENU;
        break;
    case CARD_MENU_STATE_OPEN_MENU:
        MI_CpuFill8(&setup, 0, sizeof(MysteryYesNoSetup));
        setup.messageData = view->setup.messageData;
        setup.font = view->setup.font;
        setup.queue = view->setup.queue;
        setup.messageIds[CARD_ACTION_SWAP] = 0x26;
        setup.messageIds[CARD_ACTION_TRASH] = 0x27;
        setup.messageIds[CARD_ACTION_BACK] = 0x28;
        setup.count = CARD_ACTION_COUNT;
        setup.bg = 0;
        setup.palette = 15;
        setup.framePalette = 13;
        setup.frameChar = 1;
        view->yesNumber = MysteryYesNo_Create(&setup, view->heapId);
        *state = CARD_MENU_STATE_WAIT_MENU;
        break;
    case CARD_MENU_STATE_WAIT_MENU:
        result = MysteryYesNo_Update(view->yesNumber);
        view->paletteFrame = 0x7fff;
        if (result == MYSTERY_MENU_NONE) {
            break;
        }
        if (result == CARD_ACTION_SWAP) {
            view->moving = TRUE;
            pos.x = sCardPositions[view->cursor].x * 8 - 24;
            pos.y = sCardPositions[view->cursor].y * 8 - 8;
            CellActor_SetSurfacePosition(view->moveCursor, &pos, 0);
            CellActor_SetVisible(view->moveCursor, TRUE);
            view->moveSlot = view->cursor + view->page * 4;
            if (view->yesNumber != NULL) {
                MysteryYesNo_Delete(view->yesNumber);
                view->yesNumber = NULL;
            }
            if (view->messageWindow != NULL) {
                MysteryMessageWindow_Delete(view->messageWindow);
                view->messageWindow = NULL;
            }
            if (view->messageWindow == NULL) {
                view->messageWindow =
                    MysteryMessageWindow_CreateSmall(0, 15, view->setup.queue, view->setup.font, HEAPID_MYSTERY);
                MysteryMessageWindow_DrawFrame(view->messageWindow, 1, 13);
            }
            MysteryMessageWindow_Print(view->messageWindow, view->setup.messageData, 0x2b, MYSTERY_PRINT_QUEUE);
            *state = CARD_MENU_STATE_START_MOVE;
        } else if (result == CARD_ACTION_TRASH) {
            if (MysteryCard_IsDelivered(&view->cards[view->cursor + view->page * 4])) {
                *state = CARD_MENU_STATE_START_TRASH;
            } else {
                *state = CARD_MENU_STATE_SHOW_UNDELIVERED;
            }
        } else if (result == CARD_ACTION_BACK) {
            *state = CARD_MENU_STATE_RETURN_MAIN;
        }
        break;
    case CARD_MENU_STATE_SHOW_UNDELIVERED:
        if (view->yesNumber != NULL) {
            MysteryYesNo_Delete(view->yesNumber);
            view->yesNumber = NULL;
        }
        MysteryMessageWindow_Print(view->messageWindow, view->setup.messageData, 0x29, MYSTERY_PRINT_STREAM);
        *state = CARD_MENU_STATE_WAIT_UNDELIVERED;
        break;
    case CARD_MENU_STATE_WAIT_UNDELIVERED:
        if (MysteryMessageWindow_IsDone(view->messageWindow)) {
            *state = CARD_MENU_STATE_RETURN_MAIN;
        }
        break;
    case CARD_MENU_STATE_RETURN_MAIN:
        if (view->messageWindow != NULL) {
            MysteryMessageWindow_Delete(view->messageWindow);
            view->messageWindow = NULL;
        }
        if (view->yesNumber != NULL) {
            MysteryYesNo_Delete(view->yesNumber);
            view->yesNumber = NULL;
        }
        MysterySequence_SetNext(seq, MysteryCardView_SequenceMain);
        break;
    case CARD_MENU_STATE_START_MOVE:
        MysterySequence_SetNext(seq, MysteryCardView_SequenceMain);
        break;
    case CARD_MENU_STATE_START_TRASH:
        MysteryYesNo_Delete(view->yesNumber);
        view->yesNumber = NULL;
        MysterySequence_SetNext(seq, MysteryCardView_SequenceThrowAway);
        break;
    }
    if (view->messageWindow != NULL) {
        MysteryMessageWindow_Update(view->messageWindow);
    }
}

// Throws the card under the cursor away
static void MysteryCardView_SequenceThrowAway(MysterySequence *seq, u32 *state, void *work) {
    MysteryCardView *view = work;
    u32 slot = view->cursor + view->page * 4;
    MysteryYesNoSetup setup;
    u32 result;

    switch (*state) {
    case CARD_TRASH_STATE_SHOW_PROMPT:
        MysteryMessageWindow_Print(view->messageWindow, view->setup.messageData, 0x2c, MYSTERY_PRINT_STREAM);
        *state = CARD_TRASH_STATE_WAIT_PROMPT;
        break;
    case CARD_TRASH_STATE_WAIT_PROMPT:
        if (MysteryMessageWindow_IsDone(view->messageWindow)) {
            MI_CpuFill8(&setup, 0, sizeof(MysteryYesNoSetup));
            setup.messageData = view->setup.messageData;
            setup.font = view->setup.font;
            setup.queue = view->setup.queue;
            setup.messageIds[MYSTERY_CONFIRM_YES] = 0x2d;
            setup.messageIds[MYSTERY_CONFIRM_NUMBER] = 0x2e;
            setup.count = MYSTERY_CONFIRM_COUNT;
            setup.bg = 0;
            setup.palette = 15;
            setup.framePalette = 13;
            setup.frameChar = 1;
            view->yesNumber = MysteryYesNo_Create(&setup, view->heapId);
            *state = CARD_TRASH_STATE_WAIT_CONFIRM;
        }
        break;
    case CARD_TRASH_STATE_WAIT_CONFIRM:
        result = MysteryYesNo_Update(view->yesNumber);
        view->paletteFrame = 0x7fff;
        if (result == MYSTERY_MENU_NONE) {
            break;
        }
        MysteryYesNo_Delete(view->yesNumber);
        view->yesNumber = NULL;
        if (result == MYSTERY_CONFIRM_YES) {
            *state = CARD_TRASH_STATE_SET_WINDOW;
        } else {
            if (view->messageWindow != NULL) {
                MysteryMessageWindow_Delete(view->messageWindow);
                view->messageWindow = NULL;
            }
            MysterySequence_SetNext(seq, MysteryCardView_SequenceMain);
        }
        break;
    case CARD_TRASH_STATE_SET_WINDOW: {
        u8 pos;
        int x;
        int y;

        GX_SetVisibleWnd(GX_WNDMASK_W0);
        pos = slot % 4;
        x = sCardPositions[pos].x;
        y = sCardPositions[pos].y;
        G2_SetWnd0InsidePlane(0x1e, TRUE);
        G2_SetWnd0Position(x * 8, y * 8, (x + 12) * 8, (y + 7) * 8);
        G2_SetWndOutsidePlane(0x1e, FALSE);
        *state = CARD_TRASH_STATE_FADE_OUT;
        break;
    }
    case CARD_TRASH_STATE_FADE_OUT:
        G2x_SetBlendBrightness_(REG_BLDCNT_ADDR, 0x1e, view->fadeFrame * 16 / 30);
        if (view->fadeFrame++ > 30) {
            view->fadeFrame = 0;
            *state = CARD_TRASH_STATE_REMOVE_CARD;
        }
        break;
    case CARD_TRASH_STATE_REMOVE_CARD:
        MysteryCardView_ThrowAway(view, slot);
        MysteryCardView_ClearPage(view, TRUE);
        MysteryCardView_DrawPage(view, TRUE, FALSE, view->page, view->heapId);
        view->moved = TRUE;
        *state = CARD_TRASH_STATE_FADE_IN;
        break;
    case CARD_TRASH_STATE_FADE_IN:
        G2x_SetBlendBrightness_(REG_BLDCNT_ADDR, 0x1e, 16 - view->fadeFrame * 16 / 30);
        if (view->fadeFrame++ > 30) {
            view->fadeFrame = 0;
            *state = CARD_TRASH_STATE_CLEAR_WINDOW;
        }
        break;
    case CARD_TRASH_STATE_CLEAR_WINDOW:
        if (!MysteryGiftSave_HasAnyCard(view->setup.giftSave)) {
            MysteryTextWindow_ClearLine(view->textWindow, 1);
        }
        GX_SetVisibleWnd(GX_WNDMASK_NONE);
        *state = CARD_TRASH_STATE_SHOW_REMOVED;
        break;
    case CARD_TRASH_STATE_SHOW_REMOVED:
        MysteryMessageWindow_Print(view->messageWindow, view->setup.messageData, 0x2a, MYSTERY_PRINT_STREAM);
        *state = CARD_TRASH_STATE_WAIT_REMOVED;
        break;
    case CARD_TRASH_STATE_WAIT_REMOVED:
        if (MysteryMessageWindow_IsDone(view->messageWindow)) {
            *state = CARD_TRASH_STATE_RETURN_MAIN;
        }
        break;
    case CARD_TRASH_STATE_RETURN_MAIN:
        if (view->messageWindow != NULL) {
            MysteryMessageWindow_Delete(view->messageWindow);
            view->messageWindow = NULL;
        }
        MysterySequence_SetNext(seq, MysteryCardView_SequenceMain);
        break;
    }
    if (view->messageWindow != NULL) {
        MysteryMessageWindow_Update(view->messageWindow);
    }
}

// Puts the card being moved where the cursor is, swapping it with the card there
static void MysteryCardView_SequenceMove(MysterySequence *seq, u32 *state, void *work) {
    MysteryCardView *view = work;
    u32 slot = MysteryCardView_GetSlot(view);

    switch (*state) {
    case CARD_MOVE_STATE_START:
        if (view->messageWindow != NULL) {
            MysteryMessageWindow_Delete(view->messageWindow);
            view->messageWindow = NULL;
        }
        view->moving = FALSE;
        if (slot == view->moveSlot) {
            CellActor_SetVisible(view->moveCursor, FALSE);
            MysterySequence_SetNext(seq, MysteryCardView_SequenceMain);
        } else {
            *state = CARD_MOVE_STATE_SET_WINDOWS;
        }
        break;
    case CARD_MOVE_STATE_SET_WINDOWS: {
        u8 position1 = slot % 4;
        u8 pos2 = view->moveSlot % 4;
        BOOL shown1 = view->page == slot / 4;
        BOOL shown2 = view->page == view->moveSlot / 4;
        int windows = GX_WNDMASK_NONE;

        if (shown1) {
            windows |= GX_WNDMASK_W0;
        }
        if (shown2) {
            windows |= GX_WNDMASK_W1;
        }
        GX_SetVisibleWnd(windows);
        if (shown1) {
            int x = sCardPositions[position1].x;
            int y = sCardPositions[position1].y;

            G2_SetWnd0InsidePlane(0x1e, TRUE);
            G2_SetWnd0Position(x * 8, y * 8, (x + 12) * 8, (y + 7) * 8);
        }
        if (shown2) {
            int x = sCardPositions[pos2].x;
            int y = sCardPositions[pos2].y;

            G2_SetWnd1InsidePlane(0x1e, TRUE);
            G2_SetWnd1Position(x * 8, y * 8, (x + 12) * 8, (y + 7) * 8);
        }
        G2_SetWndOutsidePlane(0x1e, FALSE);
        *state = CARD_MOVE_STATE_FADE_OUT;
        break;
    }
    case CARD_MOVE_STATE_FADE_OUT:
        G2x_SetBlendBrightness_(REG_BLDCNT_ADDR, 0x1e, view->fadeFrame * 16 / 30);
        if (view->fadeFrame++ > 30) {
            view->fadeFrame = 0;
            *state = CARD_MOVE_STATE_SWAP;
        }
        break;
    case CARD_MOVE_STATE_SWAP: {
        int pos2;
        u32 page2;
        BOOL shown2;

        MysteryCardView_Swap(view, slot, view->moveSlot);
        GFL_SoundSEPlay(SEQ_SE_SYS_49);
        page2 = view->moveSlot / 4;
        pos2 = view->moveSlot % 4;
        shown2 = view->page == page2;
        if (view->page == slot / 4) {
            MysteryCardView_ClearCard(view, TRUE, view->cursor);
            MysteryCardView_DrawCard(view, TRUE, FALSE, view->page, view->cursor, view->heapId);
        }
        if (shown2) {
            MysteryCardView_ClearCard(view, TRUE, pos2);
            MysteryCardView_DrawCard(view, TRUE, FALSE, page2, pos2, view->heapId);
        }
        GFL_BGSystemLoadScript(3);
        view->moved = TRUE;
        *state = CARD_MOVE_STATE_FADE_IN;
        break;
    }
    case CARD_MOVE_STATE_FADE_IN:
        G2x_SetBlendBrightness_(REG_BLDCNT_ADDR, 0x1e, 16 - view->fadeFrame * 16 / 30);
        if (view->fadeFrame++ > 30) {
            view->fadeFrame = 0;
            *state = CARD_MOVE_STATE_CLEAR_WINDOWS;
        }
        break;
    case CARD_MOVE_STATE_CLEAR_WINDOWS:
        GX_SetVisibleWnd(GX_WNDMASK_NONE);
        *state = CARD_MOVE_STATE_END;
        break;
    case CARD_MOVE_STATE_END:
        view->moving = FALSE;
        CellActor_SetVisible(view->moveCursor, FALSE);
        if (view->messageWindow != NULL) {
            MysteryMessageWindow_Delete(view->messageWindow);
            view->messageWindow = NULL;
        }
        MysterySequence_SetNext(seq, MysteryCardView_SequenceMain);
        break;
    }
}

// Leaves the album, asking first when it is still full, and saves it when it changed
static void MysteryCardView_SequenceExit(MysterySequence *seq, u32 *state, void *work) {
    MysteryCardView *view = work;
    MysteryYesNoSetup setup;
    u32 result;
    BOOL done;

    switch (*state) {
    case CARD_EXIT_STATE_START:
        *state = CARD_EXIT_STATE_CHECK_FULL;
        break;
    case CARD_EXIT_STATE_CHECK_FULL:
        if (view->setup.mode == MYSTERY_CARD_VIEW_MODE_ALBUM) {
            *state = CARD_EXIT_STATE_CHECK_CHANGED;
        } else if (MysteryGiftSave_HasFreeSlot(view->setup.giftSave)) {
            *state = CARD_EXIT_STATE_CHECK_CHANGED;
        } else {
            *state = CARD_EXIT_STATE_SHOW_FULL_PROMPT;
        }
        break;
    case CARD_EXIT_STATE_SHOW_FULL_PROMPT:
        if (view->messageWindow == NULL) {
            view->messageWindow =
                MysteryMessageWindow_Create(0, 15, view->setup.queue, view->setup.font, HEAPID_MYSTERY);
            MysteryMessageWindow_DrawFrame(view->messageWindow, 1, 13);
        }
        MysteryMessageWindow_Print(view->messageWindow, view->setup.messageData, 0xe, MYSTERY_PRINT_STREAM);
        *state = CARD_EXIT_STATE_WAIT_PROMPT;
        break;
    case CARD_EXIT_STATE_WAIT_PROMPT:
        if (MysteryMessageWindow_IsDone(view->messageWindow)) {
            MI_CpuFill8(&setup, 0, sizeof(MysteryYesNoSetup));
            setup.messageData = view->setup.messageData;
            setup.font = view->setup.font;
            setup.queue = view->setup.queue;
            setup.messageIds[MYSTERY_CONFIRM_YES] = 0x2d;
            setup.messageIds[MYSTERY_CONFIRM_NUMBER] = 0x2e;
            setup.count = MYSTERY_CONFIRM_COUNT;
            setup.bg = 0;
            setup.palette = 15;
            setup.framePalette = 13;
            setup.frameChar = 1;
            view->yesNumber = MysteryYesNo_Create(&setup, view->heapId);
            *state = CARD_EXIT_STATE_WAIT_CONFIRM;
        }
        break;
    case CARD_EXIT_STATE_WAIT_CONFIRM:
        result = MysteryYesNo_Update(view->yesNumber);
        view->paletteFrame = 0x7fff;
        if (result == MYSTERY_MENU_NONE) {
            break;
        }
        MysteryYesNo_Delete(view->yesNumber);
        view->yesNumber = NULL;
        if (result == MYSTERY_CONFIRM_YES) {
            *state = CARD_EXIT_STATE_CHECK_CHANGED;
        } else {
            if (view->messageWindow != NULL) {
                MysteryMessageWindow_Delete(view->messageWindow);
                view->messageWindow = NULL;
            }
            MysterySequence_SetNext(seq, MysteryCardView_SequenceMain);
        }
        break;
    case CARD_EXIT_STATE_CHECK_CHANGED:
        if (view->changed) {
            *state = CARD_EXIT_STATE_SHOW_SAVING;
        } else {
            *state = CARD_EXIT_STATE_END;
        }
        break;
    case CARD_EXIT_STATE_SHOW_SAVING:
        if (view->messageWindow == NULL) {
            view->messageWindow =
                MysteryMessageWindow_Create(0, 15, view->setup.queue, view->setup.font, HEAPID_MYSTERY);
            MysteryMessageWindow_DrawFrame(view->messageWindow, 1, 13);
        }
        MysteryMessageWindow_Print(view->messageWindow, view->setup.messageData, 0x24, MYSTERY_PRINT_WAIT_ICON);
        *state = CARD_EXIT_STATE_WAIT_SAVING_MESSAGE;
        break;
    case CARD_EXIT_STATE_WAIT_SAVING_MESSAGE:
        if (MysteryMessageWindow_IsDone(view->messageWindow)) {
            *state = CARD_EXIT_STATE_WAIT_OPEN_EFFECT;
        }
        break;
    case CARD_EXIT_STATE_WAIT_OPEN_EFFECT:
        done = TRUE;
        if (view->opened != NULL && !MysteryAlbum_IsOpened(view->opened)) {
            done = FALSE;
        }
        if (done) {
            MysteryGiftSave_StartSave(view->setup.giftSave, view->setup.gameData);
            *state = CARD_EXIT_STATE_WAIT_SAVE;
        }
        break;
    case CARD_EXIT_STATE_WAIT_SAVE:
        if (MysteryGiftSave_SaveStep(view->setup.giftSave, view->setup.gameData) == SAVE_RESULT_OK) {
            *state = CARD_EXIT_STATE_END;
        }
        break;
    case CARD_EXIT_STATE_END:
        if (view->messageWindow != NULL) {
            MysteryMessageWindow_Delete(view->messageWindow);
            view->messageWindow = NULL;
        }
        MysterySequence_End(seq);
        break;
    }
    if (view->messageWindow != NULL) {
        MysteryMessageWindow_Update(view->messageWindow);
    }
}

// The album full: says so before the album
static void MysteryCardView_SequenceFull(MysterySequence *seq, u32 *state, void *work) {
    MysteryCardView *view = work;

    switch (*state) {
    case CARD_FULL_STATE_SHOW_MESSAGE:
        if (view->messageWindow == NULL) {
            view->messageWindow =
                MysteryMessageWindow_Create(0, 15, view->setup.queue, view->setup.font, HEAPID_MYSTERY);
        }
        MysteryMessageWindow_DrawFrame(view->messageWindow, 1, 13);
        MysteryMessageWindow_Print(view->messageWindow, view->setup.messageData, 0xd, MYSTERY_PRINT_STREAM);
        *state = CARD_FULL_STATE_WAIT_MESSAGE;
        break;
    case CARD_FULL_STATE_WAIT_MESSAGE:
        if (MysteryMessageWindow_IsDone(view->messageWindow)) {
            *state = CARD_FULL_STATE_RETURN_MAIN;
        }
        break;
    case CARD_FULL_STATE_RETURN_MAIN:
        if (view->messageWindow != NULL) {
            MysteryMessageWindow_Delete(view->messageWindow);
            view->messageWindow = NULL;
        }
        MysterySequence_SetNext(seq, MysteryCardView_SequenceMain);
        break;
    }
    if (view->messageWindow != NULL) {
        MysteryMessageWindow_Update(view->messageWindow);
    }
}

static void MysteryPaletteFade_Init(MysteryPaletteFade *fade, ArcTool *arc, u32 fileId, u8 to, u8 from, HeapID heapId) {
    NNSG2dPaletteData *palette;
    void *buf;
    u8 *data;

    MI_CpuFill8(fade, 0, sizeof(MysteryPaletteFade));
    buf = GFL_G2DIOReadNCLRArc(arc, fileId, &palette, heapId);
    data = palette->pRawData;
    MI_CpuCopy8(data + to * 32, fade->to, sizeof(fade->to));
    MI_CpuCopy8(data + from * 32, fade->from, sizeof(fade->from));
    GFL_HeapFree(buf);
}

static void MysteryPaletteFade_Update(MysteryPaletteFade *fade, u32 type, u32 palette, u16 angle) {
    MysteryPalette_Blend(type, fade->colors, angle, palette, fade->from, fade->to);
}

MysteryCardResource *MysteryCardResource_Create(const MysteryCardResourceSetup *setup, HeapID heapId) {
    MysteryCardResource *res = GFL_HeapAllocate(heapId, sizeof(MysteryCardResource), FALSE, "mystery_album.c", 3329);
    ArcTool *arc;
    ArcTool *pokemonArc;
    CellActorSetup iconSetup;
    CellActorSetup pokemonSetup;

    res->pokemonPaletteNumber = setup->pokemonPalette;
    res->bg = setup->bg;
    res->textBg = setup->textBg;
    res->setup = *setup;
    if (setup->bg < 4) {
        res->paletteType = PALTYPE_MAIN_BG;
        res->vramType = 0;
        res->isMain = TRUE;
    } else {
        res->paletteType = PALTYPE_SUB_BG;
        res->vramType = 1;
        res->isMain = FALSE;
    }
    {
        MysteryTextWindowEntry entries[5] = {
            { 6, 2, 13, 2, 0, NULL, 0, 0, 0, PRINT_COLOR(15, 2, 0) },
            { 2, 6, 28, 2, 0, NULL, 0, 0, 0, PRINT_COLOR(1, 2, 0) },
            { 2, 9, 28, 10, 0, NULL, 0, 0, 0, PRINT_COLOR(1, 2, 0) },
            { 4, 20, 14, 2, 0, NULL, 0, 0, 0, PRINT_COLOR(15, 2, 0) },
            { 18, 20, 11, 2, 0, NULL, 3, 0, 0, PRINT_COLOR(15, 2, 0) },
        };

        res->textWindow = MysteryTextWindow_Create(TRUE, entries, 5, res->setup.textBg, res->setup.textPalette,
                                                   res->setup.queue, res->setup.messageData, res->setup.font, heapId);
    }
    arc = GFL_ArcSystemCreateFileHandle(ARCID_MYSTERY, heapId);
    res->palette = CellActorSystem_LoadPltt(arc, 3, res->vramType, setup->iconPalette * 32, heapId);
    res->cellAnims = CellActorSystem_LoadCellAnims(arc, 33, 36, heapId);
    res->chars = CellActorSystem_LoadChars(arc, 12, FALSE, res->vramType, heapId);
    GFL_ArcToolFree(arc);
    MI_CpuFill8(&iconSetup, 0, sizeof(CellActorSetup));
    iconSetup.x = 216;
    iconSetup.y = 22;
    res->icon =
        CellActor_Create(setup->unit, res->chars, res->palette, res->cellAnims, &iconSetup, res->vramType, heapId);
    CellActor_SetObjMode(res->icon, 0);
    CellActor_SetVisible(res->icon, FALSE);
    pokemonArc = MakePokemonGraphicArcHandle(heapId);
    res->pokemonPalette = PokemonGraphic_LoadCellActorPalette(pokemonArc, 1, 0, 0, FALSE, 0, FALSE, res->vramType,
                                                              setup->pokemonPalette * 32, heapId);
    res->pokemonCellAnims = PokemonGraphic_LoadCellActorCellAnims(1, 0, 0, FALSE, 0, FALSE, 2, res->vramType, heapId);
    res->pokemonChars =
        PokemonGraphic_LoadCellActorChars(pokemonArc, 1, 0, 0, FALSE, 0, FALSE, 0, res->vramType, heapId);
    GFL_ArcToolFree(pokemonArc);
    MI_CpuFill8(&pokemonSetup, 0, sizeof(CellActorSetup));
    pokemonSetup.x = 184;
    pokemonSetup.y = 112;
    res->bgPriority = pokemonSetup.bgPriority = setup->bg & 3;
    res->textBgPriority = setup->textBg & 3;
    res->pokemon = CellActor_Create(setup->unit, res->pokemonChars, res->pokemonPalette, res->pokemonCellAnims,
                                    &pokemonSetup, res->vramType, heapId);
    CellActor_SetAffineMode(res->pokemon, 2);
    CellActor_SetObjMode(res->pokemon, 1);
    CellActor_SetVisible(res->pokemon, FALSE);
    return res;
}

void MysteryCardResource_Delete(MysteryCardResource *res) {
    CellActor_Delete(res->pokemon);
    CellActorSystem_FreeChars(res->pokemonChars);
    CellActorSystem_FreeCellAnims(res->pokemonCellAnims);
    CellActorSystem_FreePltt(res->pokemonPalette);
    CellActor_Delete(res->icon);
    CellActorSystem_FreeChars(res->chars);
    CellActorSystem_FreeCellAnims(res->cellAnims);
    CellActorSystem_FreePltt(res->palette);
    MysteryTextWindow_Delete(res->textWindow);
    GFL_HeapFree(res);
}

static void MysteryCardResource_Update(MysteryCardResource *res) {
    MysteryTextWindow_Update(res->textWindow);
}

MysteryAlbum *MysteryAlbum_CreateReceived(MysteryGift *gift, MysteryCardResource *res, GameData *gameData,
                                          HeapID heapId) {
    MysteryAlbum *album = GFL_HeapAllocate(heapId, sizeof(MysteryAlbum), FALSE, "mystery_album.c", 3542);
    MysteryCardViewSetup setup;

    MI_CpuFill8(album, 0, sizeof(MysteryAlbum));
    album->heapId = heapId;
    album->gift = gift;
    album->res = res;
    album->gameData = gameData;
    MI_CpuFill8(&setup, 0, sizeof(MysteryCardViewSetup));
    setup.mode = MYSTERY_CARD_VIEW_MODE_ALBUM;
    setup.unit = res->setup.unit;
    setup.giftSave = res->setup.giftSave;
    setup.font = res->setup.font;
    setup.queue = res->setup.queue;
    setup.wordSet = res->setup.wordSet;
    setup.messageData = res->setup.messageData;
    setup.gameData = gameData;
    MysteryCard_Init(&album->card, gift, &setup, heapId);
    {
        MysteryTextWindowUpdate updates[5] = {
            { TRUE, 0x49, NULL, 0, 0, 0, PRINT_COLOR(15, 2, 0) }, { TRUE, 0, NULL, 0, 1, 0, PRINT_COLOR(1, 2, 0) },
            { TRUE, 0, NULL, 0, 1, 0, PRINT_COLOR(1, 2, 0) },     { TRUE, 0x4a, NULL, 0, 1, 0, PRINT_COLOR(15, 2, 0) },
            { TRUE, 0, NULL, 0, 0, 0, PRINT_COLOR(15, 2, 0) },
        };
        u16 messageId;
        StringBuf *fmt;
        s32 date;

        updates[1].str = GFL_StringBufCreate(37, HEAPID_TAIL(heapId));
        GFL_StringBufLoadFixedString(updates[1].str, album->gift->title, 36);
        if (album->gift->delivered) {
            messageId = album->gift->msgIndex + 0x14e;
        } else {
            messageId = album->gift->msgIndex + 0x4e;
        }
        updates[2].str = GFL_MessageDataLoadStringBufferNew(res->setup.messageData, messageId);
        updates[4].str = GFL_StringBufCreate(128, heapId);
        date = album->gift->date;
        fmt = GFL_MessageDataLoadStringBufferNew(res->setup.messageData, 0x4b);
        WordSetNumber(res->setup.wordSet, 0, (u16)(date >> 16), 4, 1, TRUE);
        WordSetNumber(res->setup.wordSet, 1, (u8)(date >> 8), 2, 0, TRUE);
        WordSetNumber(res->setup.wordSet, 2, (u8)date, 2, 0, TRUE);
        GFL_WordSetFormatStringBuffer(res->setup.wordSet, updates[4].str, fmt);
        album->textCopy = MysteryTextWindowCopy_Create(res->textWindow, heapId);
        MysteryTextWindowCopy_Print(album->textCopy, updates, res->setup.queue);
        GFL_StringBufFree(updates[1].str);
        GFL_StringBufFree(updates[2].str);
        GFL_StringBufFree(updates[4].str);
        GFL_StringBufFree(fmt);
    }
    if (MysteryCard_GetKind(&album->card) == MYSTERY_GIFT_KIND_POKEMON) {
        MysteryGiftPokemon *pokemon = (MysteryGiftPokemon *)album->gift;
        u16 paletteFile;
        PartyPkm *pkm = Mystery_CreateGiftPokemon(album->gift, HEAPID_TAIL(heapId), album->gameData);
        ArcTool *arc = MakePokemonGraphicArcHandle(HEAPID_TAIL(heapId));

        album->species = pokemon->species;
        album->form = pokemon->form;
        album->isEgg = pokemon->isEgg;
        paletteFile = GetPokemonPaletteDataNumber(
            GetPokemonGraphicsARCID(), PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL),
            PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL), PokemonParty_GetParam(pkm, PKM_PARAM_SEX, NULL),
            PokemonParty_IsRare(pkm), 0, PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL));
        album->paletteBuf = GFL_G2DIOReadNCLRArc(arc, paletteFile, &album->palette, album->heapId);
        album->charBuf = LoadSingleCellSpindaGraphicsByBoxData(&album->chars, PokemonParty_ToBoxPkm(pkm),
                                                               POKEMON_GRAPHIC_DIRECTION_FRONT, album->heapId);
        GFL_HeapFree(pkm);
        GFL_ArcToolFree(arc);
    }
    return album;
}

void MysteryAlbum_Delete(MysteryAlbum *album) {
    if (album->tcb != NULL) {
        GFL_TCBRemove(album->tcb);
        album->tcb = NULL;
    }
    if (album->paletteBuf != NULL) {
        GFL_HeapFree(album->paletteBuf);
    }
    if (album->charBuf != NULL) {
        GFL_HeapFree(album->charBuf);
    }
    MysteryTextWindowCopy_Delete(album->textCopy);
    MysteryCard_Exit(&album->card);
    GFL_HeapFree(album);
}

void MysteryAlbum_Main(MysteryAlbum *album) {
    MysteryCardResource *res = album->res;
    void (*setBlend)(int eva, int evb);
    u32 type;
    BOOL done;
    BOOL voiceDone;
    CellActorPosition actorPosition;
    MysteryAlbumPosition shakePosition;
    CellActorPosition pos;
    u16 rotation;

    if (res->isMain) {
        type = 14;
        setBlend = Mystery_SetBlendAlphaMain;
    } else {
        setBlend = Mystery_SetBlendAlphaSub;
        type = 30;
    }
    switch (album->state) {
    case ALBUM_OPEN_STATE_IDLE:
        break;
    case ALBUM_OPEN_STATE_FRONT_PRIORITY:
        CellActor_SetBgPriority(res->pokemon, (u8)res->textBgPriority);
        album->state = ALBUM_OPEN_STATE_FADE_IN;
        break;
    case ALBUM_OPEN_STATE_FADE_IN:
        MysteryPalette_Blend(type, res->fade.colors, album->frame * 0x7fff / 60, (u8)res->pokemonPaletteNumber,
                             res->fade.to, res->fade.from);
        setBlend(2 + album->frame * (16 - 2) / 60, 12 + album->frame * (0 - 12) / 60);
        if (album->frame++ > 60) {
            album->frame = 0;
            album->state = ALBUM_OPEN_STATE_START_DELAY;
        }
        break;
    case ALBUM_OPEN_STATE_START_DELAY:
        album->state = ALBUM_OPEN_STATE_START_SHAKE;
        break;
    case ALBUM_OPEN_STATE_START_SHAKE:
        if (!album->isEgg) {
            album->voice = PokemonVoice_Play(album->species, album->form, 64, 0, 0, 0, 0, NULL);
        }
        CellActor_GetSurfacePosition(res->pokemon, &actorPosition, res->vramType);
        MysteryAlbumShake_Init(&album->shake, CellActor_GetRotation(res->pokemon), actorPosition.x, actorPosition.y);
        album->state = ALBUM_OPEN_STATE_WAIT_SHAKE;
        break;
    case ALBUM_OPEN_STATE_WAIT_SHAKE:
        voiceDone = TRUE;
        done = TRUE;
        done &= MysteryAlbumShake_Update(&album->shake, &rotation, &shakePosition);
        pos.x = shakePosition.x;
        pos.y = shakePosition.y;
        CellActor_SetSurfacePosition(res->pokemon, &pos, res->vramType);
        if (!album->isEgg) {
            if (PokemonVoice_IsPlaying(album->voice)) {
                voiceDone = FALSE;
            }
            done &= voiceDone;
        }
        if (done) {
            album->state = ALBUM_OPEN_STATE_FADE_OUT;
        }
        break;
    case ALBUM_OPEN_STATE_FADE_OUT:
        MysteryPalette_Blend(type, res->fade.colors, 0x7fff - album->frame * 0x7fff / 60, (u8)res->pokemonPaletteNumber,
                             res->fade.to, res->fade.from);
        setBlend(16 + (2 - 16) * album->frame / 60, 0 + (12 - 0) * album->frame / 60);
        if (album->frame++ > 60) {
            album->frame = 0;
            album->state = ALBUM_OPEN_STATE_END_DELAY;
        }
        break;
    case ALBUM_OPEN_STATE_END_DELAY:
        album->state = ALBUM_OPEN_STATE_RESTORE_PRIORITY;
        break;
    case ALBUM_OPEN_STATE_RESTORE_PRIORITY:
        CellActor_SetBgPriority(res->pokemon, (u8)res->bgPriority);
        album->state = ALBUM_OPEN_STATE_IDLE;
        break;
    }
}

#pragma thumb off

static void Mystery_SetBlendAlphaMain(int eva, int evb) {
    reg_G2_BLDALPHA = eva | (evb << 8);
}

static void Mystery_SetBlendAlphaSub(int eva, int evb) {
    *(vu16 *)REG_DB_BLDALPHA_ADDR = eva | (evb << 8);
}

#pragma thumb reset

// Loads the card's BG with its palette
static void MysteryCardResource_LoadBg(const MysteryCardResourceSetup *setup, MysteryCard *card, HeapID heapId) {
    u32 paletteType = PALTYPE_MAIN_BG;
    u32 scriptFile;
    u16 palette;
    ArcTool *arc;

    if (setup->bg >= 4) {
        paletteType = PALTYPE_SUB_BG;
    }
    scriptFile = 26;
    if (setup->bg <= 3) {
        scriptFile = 27;
    }
    palette = MysteryCard_GetBgPalette(card);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_MYSTERY, heapId);
    GFL_G2DIOLoadArcNCLR(arc, 4, paletteType, palette * 32, setup->bgPalette * 32, 32, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 13, setup->bg, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, (u16)scriptFile, setup->bg, 0, 0, FALSE, heapId);
    GFL_BGSystemSetScriptPaletteNumber(setup->bg, 0, 0, 34, 24, setup->bgPalette);
    GFL_BGSystemLoadScript(setup->bg);
    GFL_ArcToolFree(arc);
}

// Loads only the palette of the card's BG
static void MysteryCardResource_LoadBgPalette(const MysteryCardResourceSetup *setup, MysteryCard *card, HeapID heapId) {
    u32 paletteType = PALTYPE_MAIN_BG;
    u16 palette;
    ArcTool *arc;

    if (setup->bg >= 4) {
        paletteType = PALTYPE_SUB_BG;
    }
    palette = MysteryCard_GetBgPalette(card);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_MYSTERY, heapId);
    GFL_G2DIOLoadArcNCLR(arc, 4, paletteType, palette * 32, setup->bgPalette * 32, 32, heapId);
    GFL_BGSystemSetScriptPaletteNumber(setup->bg, 0, 0, 34, 24, setup->bgPalette);
    GFL_BGSystemLoadScript(setup->bg);
    GFL_ArcToolFree(arc);
}

// Loads the gift's icon, and a Pokémon gift's Pokémon, hidden in the card
static void MysteryAlbum_LoadIcon(MysteryAlbum *album, MysteryCardResource *res, HeapID heapId) {
    ArcTool *arc = MysteryCard_OpenIconArc(&album->card, heapId);
    void *buf;
    NNSG2dPaletteData *palette;
    NNSG2dCharacterData *chars;
    CellActorPosition pos;
    u16 *pltt;
    u32 dst;
    int i;

    buf = GFL_G2DIOReadNCLRArc(arc, MysteryCard_GetIconPaletteFile(&album->card), &palette, album->heapId);
    dst = res->setup.iconPalette * 32;
    if (res->vramType == 0) {
        dst += HW_OBJ_PLTT;
    } else {
        dst += HW_DB_OBJ_PLTT;
    }
    MI_CpuCopy8(palette->pRawData, (void *)dst, 0x60);
    GFL_HeapFree(buf);
    buf = GFL_G2DIOReadOBJNCGRArc(arc, MysteryCard_GetIconCharFile(&album->card), FALSE, &chars, album->heapId);
    CellActorSystem_WriteCharData(res->chars, chars->pRawData, 0x200, 0, res->vramType);
    GFL_HeapFree(buf);
    GFL_ArcToolFree(arc);
    pos.x = 216;
    pos.y = 22;
    if (MysteryCard_GetKind(&album->card) == MYSTERY_GIFT_KIND_ITEM) {
        pos.x += 4;
        pos.y += 8;
    }
    CellActor_SetPalette(res->icon, (u8)MysteryCard_GetPokemonIconPalette(&album->card), 0);
    CellActor_SetSurfacePosition(res->icon, &pos, res->vramType);
    CellActor_SetVisible(res->icon, TRUE);
    if (MysteryCard_GetKind(&album->card) == MYSTERY_GIFT_KIND_POKEMON) {
        // BUG: this passes the palette's colors where the palette data goes, so it uploads 32 bytes from wherever its
        // seventh and eighth colors point, read as the data's pointer. The colors written to the palette below hide it
#ifdef BUGFIX
        CellActorSystem_ReplacePlttData(res->pokemonPalette, album->palette, 1);
#else
        CellActorSystem_ReplacePlttData(res->pokemonPalette, album->palette->pRawData, 1);
#endif
        MI_CpuCopy8(album->palette->pRawData, res->fade.to, sizeof(res->fade.to));
        MIi_CpuClear16(0, res->fade.from, sizeof(res->fade.from));
        CellActorSystem_WriteCharData(res->pokemonChars, album->chars->pRawData, 0x1200, 0, res->vramType);
        CellActor_SetRotation(res->pokemon, 0);
        CellActor_SetVisible(res->pokemon, TRUE);
        if (res->setup.bg < 4) {
            pltt = (u16 *)(CellActorSystem_GetPlttVramAddr(res->pokemonPalette, res->vramType) + HW_OBJ_PLTT);
        } else {
            pltt = (u16 *)(CellActorSystem_GetPlttVramAddr(res->pokemonPalette, res->vramType) + HW_DB_OBJ_PLTT);
        }
        for (i = 0; i < 16; i++) {
            pltt[i] = res->fade.from[i];
        }
        if (res->setup.bg < 4) {
            G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, 0, (1 << (u8)res->setup.bg) | (1 << (u8)res->setup.textBg), 2, 12);
        } else {
            G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, 0,
                               (1 << (u8)(res->setup.bg - 4)) | (1 << (u8)(res->setup.textBg - 4)), 2, 12);
        }
    } else {
        CellActor_SetVisible(res->pokemon, FALSE);
    }
}

void MysteryAlbum_StartOpen(MysteryAlbum *album) {
    if (MysteryCard_GetKind(&album->card) == MYSTERY_GIFT_KIND_POKEMON && album->state == ALBUM_OPEN_STATE_IDLE) {
        album->state = ALBUM_OPEN_STATE_FRONT_PRIORITY;
        album->frame = 0;
    }
}

// Puts a Pokémon gift's Pokémon back into the card at once
static void MysteryAlbum_Close(MysteryAlbum *album) {
    u16 *pltt;
    void (*setBlend)(int eva, int evb);

    if (MysteryCard_GetKind(&album->card) == MYSTERY_GIFT_KIND_POKEMON) {
        album->state = ALBUM_OPEN_STATE_IDLE;
        album->frame = 0;
        CellActor_SetBgPriority(album->res->pokemon, (u8)album->res->bgPriority);
        if (album->res->isMain) {
            pltt = (u16 *)(CellActorSystem_GetPlttVramAddr(album->res->pokemonPalette, album->res->vramType) +
                           HW_OBJ_PLTT);
            setBlend = Mystery_SetBlendAlphaMain;
        } else {
            pltt = (u16 *)(CellActorSystem_GetPlttVramAddr(album->res->pokemonPalette, album->res->vramType) +
                           HW_DB_OBJ_PLTT);
            setBlend = Mystery_SetBlendAlphaSub;
        }
        setBlend(2, 12);
        MIi_CpuClear16(0, album->res->fade.from, sizeof(album->res->fade.from));
        MIi_CpuCopy16(album->res->fade.from, pltt, sizeof(album->res->fade.from));
    }
}

BOOL MysteryAlbum_IsOpened(MysteryAlbum *album) {
    if (album->state == ALBUM_OPEN_STATE_IDLE) {
        return TRUE;
    }
    return FALSE;
}

static void MysteryAlbum_VBlank(TCB *tcb, void *work) {
    MysteryAlbum *album = work;

    if (!album->loaded) {
        album->loaded = TRUE;
        switch (album->paletteOnly) {
        case FALSE:
            MysteryCardResource_LoadBg(&album->res->setup, &album->card, album->heapId);
            break;
        case TRUE:
            MysteryCardResource_LoadBgPalette(&album->res->setup, &album->card, album->heapId);
            break;
        }
        MysteryAlbum_LoadIcon(album, album->res, album->heapId);
        MysteryTextWindowCopy_Apply(album->textCopy);
        MysteryTextWindow_Flush(album->res->textWindow);
        GFL_BGSystemSetBGEnabled(album->res->textBg, TRUE);
        GFL_BGSystemSetBGEnabled(album->res->bg, TRUE);
    }
}

void MysteryAlbum_SetVisible(MysteryAlbum *album, BOOL paletteOnly) {
    album->paletteOnly = paletteOnly;
    if (album->tcb == NULL) {
        album->tcb = GFL_VBlankTCBAdd(MysteryAlbum_VBlank, album, 0);
    } else {
        album->loaded = FALSE;
    }
}

// Hides the card on the top screen
static void MysteryCardResource_Clear(MysteryCardResource *res) {
    CellActorPosition pos;

    GFL_BGSystemClearScript(4);
    GFL_BGSystemLoadScript(4);
    CellActor_SetVisible(res->icon, FALSE);
    pos.x = 184;
    pos.y = 112;
    CellActor_SetSurfacePosition(res->pokemon, &pos, res->vramType);
    CellActor_SetVisible(res->pokemon, FALSE);
    GFL_BGSystemSetBGEnabled(6, FALSE);
}

static void MysteryAlbumShake_Init(MysteryAlbumShake *shake, u16 rotation, s32 x, s32 y) {
    MI_CpuFill8(shake, 0, sizeof(MysteryAlbumShake));
    shake->fromRotation = rotation;
    shake->toRotation = rotation;
    shake->stepCount = 11;
    shake->from.x = x;
    shake->from.y = y;
    shake->to.x = x;
    shake->to.y = y;
    shake->rotation = shake->fromRotation;
    shake->pos.x = shake->to.x;
    shake->pos.y = shake->to.y;
}

// Advances the shake, and returns TRUE once it is done
static BOOL MysteryAlbumShake_Update(MysteryAlbumShake *shake, u16 *rotation, MysteryAlbumPosition *pos) {
    BOOL done = FALSE;
    s32 fromX;
    s32 dx;
    s32 sign;

    switch (shake->state) {
    case ALBUM_SHAKE_STATE_LOAD_STEP:
        shake->frame = 0;
        shake->fromRotation = shake->toRotation;
        shake->toRotation = sShakeRotations[shake->step];
        shake->dir = sShakeDirs[shake->step];
        shake->frames = sShakeFrames[shake->step];
        shake->from = shake->to;
        shake->to = sShakePositions[shake->step];
        if (shake->dir > 0) {
            shake->fromRotation = shake->fromRotation == 0xffff ? 0 : shake->fromRotation;
            shake->toRotation = shake->toRotation == 0 ? 0xffff : shake->toRotation;
        } else {
            shake->fromRotation = shake->fromRotation == 0 ? 0xffff : shake->fromRotation;
            shake->toRotation = shake->toRotation == 0xffff ? 0 : shake->toRotation;
        }
        shake->state++;
        break;
    case ALBUM_SHAKE_STATE_ANIMATE_STEP:
        // The direction of x is also used for y, which no step moves
        fromX = shake->from.x;
        dx = shake->to.x - fromX;
        sign = MATH_ABS(dx) / dx;
        if (dx < 0) {
            dx = -dx;
        }
        shake->pos.x = fromX + sign * (shake->frame * dx / shake->frames);
        shake->pos.y = shake->from.y + MATH_ABS(shake->to.y - shake->from.y) * shake->frame / shake->frames * sign;
        if (shake->frame++ >= shake->frames) {
            shake->rotation = shake->toRotation;
            shake->pos = shake->to;
            shake->state++;
        }
        break;
    case ALBUM_SHAKE_STATE_NEXT_STEP:
        shake->step++;
        if (shake->step < shake->stepCount) {
            shake->state = ALBUM_SHAKE_STATE_LOAD_STEP;
        } else {
            shake->state++;
        }
        break;
    case ALBUM_SHAKE_STATE_DONE:
        done = TRUE;
        break;
    }
    if (rotation != NULL) {
        *rotation = shake->rotation;
    }
    if (pos != NULL) {
        *pos = shake->pos;
    }
    return done;
}
