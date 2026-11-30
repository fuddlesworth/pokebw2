// The ROM names this file local_tvt_util.c.
#include "communication/xtransceiver/local/local_util.h"
#include "types.h"
#include "app/ui/ui_touch_bar.h"
#include "communication/xtransceiver/local/local_common.h"
#include "communication/xtransceiver/local/local_message.h"
#include "communication/xtransceiver/local/local_person.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "constants/sound.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/gfl_random.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_tcb.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nitro/rtc.h"
#include "nnsys/g2d.h"
#include "nnsys/gfd.h"
#include "pml/pml_pokemon_icon.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_data.h"
#include "system/game/game_rtc.h"
#include "system/player/player_my_status.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_bmp_window_frame.h"

// The steps of LocalXtransceiverPokemonSelect_Main
enum {
    LOCAL_XTRANSCEIVER_PARTY_INPUT,
    LOCAL_XTRANSCEIVER_PARTY_FLASH,
    LOCAL_XTRANSCEIVER_PARTY_CANCEL,
    LOCAL_XTRANSCEIVER_PARTY_FINISH,
};

// The steps of LocalXtransceiverMenu_Main
enum {
    LOCAL_XTRANSCEIVER_MENU_INPUT,
    LOCAL_XTRANSCEIVER_MENU_FLASH,
    LOCAL_XTRANSCEIVER_MENU_FINISH,
};

// What the parts of the Xtransceiver's calls with the game's characters share: the backgrounds, the return button, the
// sequences, the menu of topics, the list of the party and the input of the lists, named after the ROM's
// "local_tvt_util.c". That the first function is this file's is a guess: nothing ties it to a file

// The BGs of the lower screen
#define BG_SUB_WINDOW 4
#define BG_SUB_PANEL 5
#define BG_SUB_BACK 6
#define BG_SUB_NOISE 7
// The noise over the faces of the upper screen
#define BG_MAIN_NOISE 1

// The palettes of the lower screen's BGs
#define PALETTE_BAR 6
#define PALETTE_BACK 11
#define PALETTE_NORMAL 12
#define PALETTE_SELECTED 13
#define PALETTE_EGG 14
#define PALETTE_TEXT 15
#define PALETTE_EMPTY 16

// The touch bar is the three rows at the bottom
#define BAR_Y 21
#define BAR_HEIGHT 3

// The animations of the return button
enum {
    RETURN_SEQUENCE_ACTIVE = TOUCHBAR_SEQUENCE_RETURN,
    RETURN_SEQUENCE_PRESSED = TOUCHBAR_SEQUENCE_RETURN_PRESSED,
    RETURN_SEQUENCE_INACTIVE = TOUCHBAR_SEQUENCE_RETURN_INACTIVE,
};

// How fast the cursor's color pulses, and for how long the entry the player decided on flashes
#define PULSE_SPEED 0x400
#define FLASH_FRAMES 16

#define MENU_COLOR 0x3dc3

#define PARTY_MAX 6
#define PARTY_ROWS 3
#define PARTY_COLUMNS 2

// The return button of the touch bar
struct LocalXtransceiverReturnIcon {
    CellActor *actor;
    u32 palette;
    u32 chars;
    u32 cellAnims;
};

struct LocalXtransceiverBG {
    TCB *vblankTask;
};

struct LocalXtransceiverReturnBar {
    LocalXtransceiverReturnIcon icon;
    BOOL active;
    BOOL pressed;
    u32 chars;
};

struct LocalXtransceiverSequence {
    LocalXtransceiverSequenceFunction func;
    int step;
    void *work;
    u32 unk0c;
};

struct LocalXtransceiverMenu {
    LocalXtransceiverMenuSetup setup;
    BmpWindow *windows[LOCAL_XTRANSCEIVER_TOPIC_MAX];
    int selected;
    int seq;
    BOOL end;
    u16 palette[16];
    u16 paletteSelected[16];
    // The cursor's palette, which pulses between the two
    u16 paletteAnim[16];
    u16 timer;
    u16 angle;
    LocalXtransceiverReturnIcon icon;
    LocalXtransceiverKeyTouch *input;
};

struct LocalXtransceiverPokemonSelect {
    LocalXtransceiverPokemonSelectSetup setup;
    // LOCAL_TVT_POKE_SELECT_*
    u32 result;
    LocalXtransceiverReturnBar *returnBar;
    u32 chars;
    u16 palette[16];
    u16 paletteSelected[16];
    u16 paletteEgg[16];
    u16 paletteAnim[16];
    int seq;
    int cursor;
    u16 angle;
    u16 timer;
    BOOL active;
    // The player touched an egg, which shows the cursor on it for half a pulse
    BOOL touched;
    LocalXtransceiverKeyTouch *input;
    BmpWindow *windows[PARTY_MAX];
    CellActor *icons[PARTY_MAX];
    u16 iconCellAnims;
    u16 iconPalette;
    u16 iconChars[PARTY_MAX];
    u32 unkf0;
    TCB *vblankTask;
    // Shows the list at the next VBlank
    BOOL show;
};

struct LocalXtransceiverKeyTouch {
    u32 unk00;
    BOOL touchMode;
    BOOL decided;
    LocalXtransceiverKeyTouchSetup setup;
};

static void LocalXtransceiverBG_VBlank(TCB *tcb, void *data);
static void LocalXtransceiverReturnBar_SetVisible(LocalXtransceiverReturnBar *bar, BOOL visible);
static void LocalXtransceiverReturnBar_SetActive(LocalXtransceiverReturnBar *bar, BOOL active);
static int LocalXtransceiverMenu_Touch(void *work);
static int LocalXtransceiverMenu_Key(void *work);
static void LocalXtransceiverMenu_Draw(void *work, BOOL touchMode);
static void LocalXtransceiverPokemonSelect_DrawPanels(LocalXtransceiverPokemonSelect *select, BOOL cursor);
static void LocalXtransceiverPokemonSelect_GetGridPosition(int index, s16 *row, s16 *column);
static void LocalXtransceiverPokemonSelect_GetGridSize(int index, u32 count, s16 *rows, s16 *columns);
static int LocalXtransceiverPokemonSelect_Touch(void *work);
static int LocalXtransceiverPokemonSelect_Key(void *work);
static void LocalXtransceiverPokemonSelect_Draw(void *work, BOOL touchMode);
static void LocalXtransceiverPokemonSelect_VBlank(TCB *tcb, void *data);
static void LocalXtransceiverUtil_BlendPalette(NNS_GFD_DST_TYPE type, u16 *dest, u16 angle, u32 palette,
                                               const u16 *from, const u16 *to);
static void LocalXtransceiverReturnIcon_Init(LocalXtransceiverReturnIcon *icon, CellActorUnit *unit, HeapID heapId);
static void LocalXtransceiverReturnIcon_Exit(LocalXtransceiverReturnIcon *icon);
static CellActor *LocalXtransceiverReturnIcon_GetActor(LocalXtransceiverReturnIcon *icon);
static void LocalXtransceiverKeyTouch_Reset(LocalXtransceiverKeyTouch *input);
static int LocalXtransceiverKeyTouch_CallTouch(LocalXtransceiverKeyTouch *input);
static int LocalXtransceiverKeyTouch_CallKey(LocalXtransceiverKeyTouch *input);
static void LocalXtransceiverKeyTouch_CallDraw(LocalXtransceiverKeyTouch *input);

static const TouchRect sLocalXtransceiverReturnBarRects[] = {
    { 168, 192, 224, 248 },
    { TOUCH_RECT_END, 0, 0, 0 },
};

static const TouchRect sLocalXtransceiverMenuRects[] = {
    { 16, 48, 32, 216 }, { 56, 88, 32, 216 }, { 96, 128, 32, 216 }, { 136, 168, 32, 216 }, { TOUCH_RECT_END, 0, 0, 0 },
};

// The panels of the party, which are the touch rectangles as well
// BUG: the table has no end, so the touch check reads on into the tables after it
static const TouchRect sLocalXtransceiverPokemonSelectRects[] = {
    { 8, 48, 0, 120 },           { 24, 64, 128, 248 }, { 56, 96, 0, 120 },
    { 72, 112, 128, 248 },       { 104, 144, 0, 120 }, { 120, 160, 128, 248 },
#ifdef BUGFIX
    { TOUCH_RECT_END, 0, 0, 0 },
#endif
};

// The party's members by row and column
static const u32 sLocalXtransceiverPokemonSelectGrid[PARTY_ROWS][PARTY_COLUMNS] = {
    { 0, 1 },
    { 2, 3 },
    { 4, 5 },
};

u32 LocalXtransceiverUtil_GetTime(GameData *gameData) {
    u32 season = GameData_GetSeason(gameData);
    u32 morning = GetLightChangeHoursForSeasons(season, DAY_PERIOD_MORNING);
    u32 evening = GetLightChangeHoursForSeasons(season, DAY_PERIOD_EVENING);
    u32 night = GetLightChangeHoursForSeasons(season, DAY_PERIOD_NIGHT);
    RTCTime time;

    RTC_GetCachedTime(&time);
    if (time.hour >= morning && time.hour < evening) {
        return LOCAL_XTRANSCEIVER_TIME_DAY;
    }
    if (time.hour >= evening && time.hour < night) {
        return LOCAL_XTRANSCEIVER_TIME_EVENING;
    }
    return LOCAL_XTRANSCEIVER_TIME_NIGHT;
}

LocalXtransceiverBG *LocalXtransceiverBG_Create(GameData *gameData, HeapID heapId, u32 swapPalette) {
    LocalXtransceiverBG *bg = GFL_HeapAllocate(heapId, sizeof(LocalXtransceiverBG), TRUE, "local_tvt_util.c", 126);
    BOOL isMale = TRUE;
    PlayerInfo *playerInfo = GetGameDataPlayerInfo(gameData);
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_TVT, heapId);

    if (getTrainerGender(playerInfo) != GENDER_MALE) {
        isMale = FALSE;
    }
    if (swapPalette ^ isMale) {
        GFL_G2DIOLoadArcNCLRDefault(arc, 7, PALTYPE_SUB_BG, 0, 3 * 0x20, heapId);
    } else {
        GFL_G2DIOLoadArcNCLRDefault(arc, 6, PALTYPE_SUB_BG, 0, 3 * 0x20, heapId);
    }
    GFL_BGSystemLoadArcNCGRStatic(arc, 12, BG_SUB_NOISE, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 14, BG_SUB_NOISE, 0, 0, FALSE, heapId);
    GFL_BGSystemLoadScript(BG_SUB_NOISE);
    GFL_G2DIOLoadArcNCLRDefault(arc, 0, PALTYPE_MAIN_BG, PALETTE_BACK * 0x20, 0x20, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 8, BG_MAIN_NOISE, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 13, BG_MAIN_NOISE, 0, 0, FALSE, heapId);
    GFL_BGSystemSetScriptPaletteNumber(BG_MAIN_NOISE, 0, 0, 32, 32, PALETTE_BACK);
    GFL_BGSystemLoadScript(BG_MAIN_NOISE);
    GFL_ArcToolFree(arc);
    bg->vblankTask = GFL_VBlankTCBAdd(LocalXtransceiverBG_VBlank, bg, 0);
    return bg;
}

void LocalXtransceiverBG_Free(LocalXtransceiverBG *bg) {
    GFL_TCBRemove(bg->vblankTask);
    GFL_HeapFree(bg);
}

// Moves the noise to a random place every frame
static void LocalXtransceiverBG_VBlank(TCB *tcb, void *data) {
    GFL_BGSystemMoveBG(BG_MAIN_NOISE, BG_MOVE_SET_X, GFL_RandomLCAlt(256));
    GFL_BGSystemMoveBG(BG_MAIN_NOISE, BG_MOVE_SET_Y, GFL_RandomLCAlt(256));
}

LocalXtransceiverReturnBar *LocalXtransceiverReturnBar_Create(CellActorUnit *unit, HeapID heapId) {
    LocalXtransceiverReturnBar *bar =
        GFL_HeapAllocate(heapId, sizeof(LocalXtransceiverReturnBar), TRUE, "local_tvt_util.c", 226);
    ArcTool *arc;
    NNSG2dScreenData *screen;
    void *file;
    int i;

    LocalXtransceiverReturnIcon_Init(&bar->icon, unit, heapId);
    arc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, AppMenuCommon_GetBarBgPaletteFile(), PALTYPE_SUB_BG, PALETTE_BAR * 0x20, 0x20,
                                heapId);
    bar->chars = GFL_BGSystemLoadArcNCGRDynamic(arc, AppMenuCommon_GetBarBgCharFile(), BG_SUB_PANEL, 0, FALSE, heapId);
    file = GFL_G2DIOReadNSCRArc(arc, AppMenuCommon_GetBarScreenFile(), FALSE, &screen, heapId);
    for (i = 0; i < 32 * 24; i++) {
        ((u16 *)screen->rawData)[i] += (u16)bar->chars;
    }
    GFL_BGSystemLoadScriptArea(BG_SUB_PANEL, 0, BAR_Y, 32, BAR_HEIGHT, screen->rawData, 0, BAR_Y, 32, 24);
    GFL_HeapFree(file);
    GFL_BGSystemSetScriptPaletteNumber(BG_SUB_PANEL, 0, BAR_Y, 32, BAR_HEIGHT, PALETTE_BAR);
    GFL_BGSystemLoadScript(BG_SUB_PANEL);
    GFL_ArcToolFree(arc);
    LocalXtransceiverReturnBar_SetActive(bar, TRUE);
    return bar;
}

void LocalXtransceiverReturnBar_Free(LocalXtransceiverReturnBar *bar) {
    GFL_BGSystemFreeCharMemory(BG_SUB_PANEL, (u16)bar->chars, (u16)(bar->chars >> 16));
    LocalXtransceiverReturnIcon_Exit(&bar->icon);
    GFL_BGSystemClearBG(BG_SUB_PANEL);
    GFL_BGSystemQueueScriptLoad(BG_SUB_PANEL);
    GFL_HeapFree(bar);
}

void LocalXtransceiverReturnBar_Main(LocalXtransceiverReturnBar *bar) {
    if (bar->active) {
        int touched = GFL_HIDGetTouchPressedRect(sLocalXtransceiverReturnBarRects);
        BOOL pressed = FALSE;

        if (touched == 0) {
            pressed = TRUE;
            GCTX_HIDSetUsingTouch(TRUE);
        } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
            GCTX_HIDSetUsingTouch(FALSE);
            pressed = TRUE;
        }
        if (pressed) {
            CellActor_SetSequence(LocalXtransceiverReturnIcon_GetActor(&bar->icon), RETURN_SEQUENCE_PRESSED);
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            bar->pressed = TRUE;
        }
    }
}

static void LocalXtransceiverReturnBar_SetVisible(LocalXtransceiverReturnBar *bar, BOOL visible) {
    CellActor_SetVisible(LocalXtransceiverReturnIcon_GetActor(&bar->icon), visible);
    GFL_BGSystemSetBGEnabled(BG_SUB_PANEL, visible);
}

BOOL LocalXtransceiverReturnBar_IsPressed(LocalXtransceiverReturnBar *bar) {
    return bar->pressed;
}

BOOL LocalXtransceiverReturnBar_IsAnimEnd(LocalXtransceiverReturnBar *bar) {
    return !CellActor_IsAnimActive(LocalXtransceiverReturnIcon_GetActor(&bar->icon));
}

static void LocalXtransceiverReturnBar_SetActive(LocalXtransceiverReturnBar *bar, BOOL active) {
    bar->active = active;
    if (active) {
        CellActor_SetSequence(LocalXtransceiverReturnIcon_GetActor(&bar->icon), RETURN_SEQUENCE_ACTIVE);
    } else {
        CellActor_SetSequence(LocalXtransceiverReturnIcon_GetActor(&bar->icon), RETURN_SEQUENCE_INACTIVE);
    }
}

LocalXtransceiverSequence *LocalXtransceiverSequence_Create(void *work, LocalXtransceiverSequenceFunction func,
                                                            HeapID heapId) {
    LocalXtransceiverSequence *seq =
        GFL_HeapAllocate(heapId, sizeof(LocalXtransceiverSequence), TRUE, "local_tvt_util.c", 428);

    seq->work = work;
    LocalXtransceiverSequence_SetNext(seq, func);
    return seq;
}

void LocalXtransceiverSequence_Free(LocalXtransceiverSequence *seq) {
    GFL_HeapFree(seq);
}

void LocalXtransceiverSequence_Main(LocalXtransceiverSequence *seq) {
    if (seq->func != NULL) {
        seq->func(seq, &seq->step, seq->work);
    }
}

BOOL LocalXtransceiverSequence_IsEnd(LocalXtransceiverSequence *seq) {
    return seq->func == NULL;
}

void LocalXtransceiverSequence_SetNext(LocalXtransceiverSequence *seq, LocalXtransceiverSequenceFunction func) {
    seq->func = func;
    seq->step = 0;
}

void LocalXtransceiverSequence_End(LocalXtransceiverSequence *seq) {
    LocalXtransceiverSequence_SetNext(seq, NULL);
}

LocalXtransceiverMenu *LocalXtransceiverMenu_Create(const LocalXtransceiverMenuSetup *setup, HeapID heapId) {
    LocalXtransceiverMenu *menu =
        GFL_HeapAllocate(heapId, sizeof(LocalXtransceiverMenu), TRUE, "local_tvt_util.c", 545);
    ArcTool *arc;
    NNSG2dPaletteData *paletteData;
    void *file;
    const u16 *colors;
    CellActorPosition pos;
    LocalXtransceiverKeyTouchSetup inputSetup;
    int i;

    menu->setup = *setup;
    menu->selected = setup->cursor;
    arc = GFL_ArcSystemCreateFileHandle(ARCID_LOCAL_TVT, heapId);
    GFL_BGSystemClearCharCore(BG_SUB_WINDOW, 0x20, 0, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 122, BG_SUB_WINDOW, 1, 0, FALSE, heapId);
    file = GFL_G2DIOReadNCLRArc(arc, 121, &paletteData, heapId);
    colors = paletteData->pRawData;
    MI_CpuCopy8(colors, menu->palette, sizeof(menu->palette));
    colors += 16;
    MI_CpuCopy8(colors, menu->paletteSelected, sizeof(menu->paletteSelected));
    GFL_BGSystemUploadStdPalette(BG_SUB_WINDOW, menu->palette, sizeof(menu->palette), PALETTE_NORMAL * 0x20);
    GFL_BGSystemUploadStdPalette(BG_SUB_WINDOW, menu->paletteSelected, sizeof(menu->paletteSelected),
                                 PALETTE_SELECTED * 0x20);
    GFL_HeapFree(file);
    GFL_ArcToolFree(arc);
    // The return button is on the last topic, which says goodbye
    LocalXtransceiverReturnIcon_Init(&menu->icon, menu->setup.unit, heapId);
    pos.x = 184;
    pos.y = (menu->setup.count - 1) * 40 + 20;
    CellActor_SetSurfacePosition(LocalXtransceiverReturnIcon_GetActor(&menu->icon), &pos, 1);
    CellActor_SetSequence(LocalXtransceiverReturnIcon_GetActor(&menu->icon), RETURN_SEQUENCE_ACTIVE);
    for (i = 0; i < menu->setup.count; i++) {
        menu->windows[i] = BmpWindow_CreateDynamic(BG_SUB_WINDOW, 5, i * 5 + 3, 21, 2, PALETTE_NORMAL, TRUE);
        LocalXtransceiverMessage_SetColor(menu->setup.message, MENU_COLOR);
        LocalXtransceiverMessage_SetPosition(menu->setup.message, 0, 0, LOCAL_XTRANSCEIVER_ALIGN_CENTER);
        LocalXtransceiverMessage_PrintMessage(menu->setup.message, menu->windows[i], menu->setup.messageData,
                                              (u16)menu->setup.items[i]);
        BmpWindow_Transfer(menu->windows[i]);
        BmpWindow_DrawFrame(menu->windows[i], TRUE, 1, PALETTE_NORMAL);
    }
    MI_CpuFill8(&inputSetup, 0, sizeof(inputSetup));
    inputSetup.work = menu;
    inputSetup.touch = LocalXtransceiverMenu_Touch;
    inputSetup.key = LocalXtransceiverMenu_Key;
    inputSetup.draw = LocalXtransceiverMenu_Draw;
    menu->input = LocalXtransceiverKeyTouch_Create(&inputSetup, heapId);
    return menu;
}

void LocalXtransceiverMenu_Free(LocalXtransceiverMenu *menu) {
    int i;

    LocalXtransceiverKeyTouch_Free(menu->input);
    for (i = 0; i < menu->setup.count; i++) {
        BmpWindow_Free(menu->windows[i]);
    }
    GFL_BGSystemClearScript(BG_SUB_WINDOW);
    GFL_BGSystemQueueScriptLoad(BG_SUB_WINDOW);
    LocalXtransceiverReturnIcon_Exit(&menu->icon);
    GFL_HeapFree(menu);
}

void LocalXtransceiverMenu_Main(LocalXtransceiverMenu *menu) {
    int i;

    switch (menu->seq) {
    case LOCAL_XTRANSCEIVER_MENU_INPUT:
        LocalXtransceiverKeyTouch_Main(menu->input);
        if (LocalXtransceiverKeyTouch_IsDecided(menu->input)) {
            menu->timer = 0;
            menu->angle = 0;
            menu->seq = LOCAL_XTRANSCEIVER_MENU_FLASH;
            GFL_BGSystemUploadStdPalette(BG_SUB_WINDOW, menu->paletteSelected, sizeof(menu->paletteSelected),
                                         PALETTE_SELECTED * 0x20);
            for (i = 0; i < menu->setup.count; i++) {
                BmpWindow *window = menu->windows[i];
                u8 x = BmpWindow_GetPositionX(window) - 1;
                u8 y = BmpWindow_GetPositionY(window) - 1;
                u8 width = BmpWindow_GetSizeX(window) + 2;
                u8 height = BmpWindow_GetSizeY(window) + 2;

                GFL_BGSystemSetScriptPaletteNumber(BG_SUB_WINDOW, x, y, width, height, PALETTE_NORMAL);
            }
            break;
        }
        if (menu->angle + PULSE_SPEED >= 0x10000) {
            menu->angle = menu->angle + PULSE_SPEED - 0x10000;
        } else {
            menu->angle += PULSE_SPEED;
        }
        LocalXtransceiverUtil_BlendPalette(NNS_GFD_DST_2D_BG_PLTT_SUB, menu->paletteAnim, menu->angle, PALETTE_SELECTED,
                                           menu->palette, menu->paletteSelected);
        break;
    case LOCAL_XTRANSCEIVER_MENU_FLASH: {
        BmpWindow *window = menu->windows[menu->selected];
        u8 x = BmpWindow_GetPositionX(window) - 1;
        u8 y = BmpWindow_GetPositionY(window) - 1;
        u8 width = BmpWindow_GetSizeX(window) + 2;
        u8 height = BmpWindow_GetSizeY(window) + 2;
        u8 palette;

        if ((menu->timer / 4) % 2) {
            palette = PALETTE_SELECTED;
        } else {
            palette = PALETTE_NORMAL;
        }
        GFL_BGSystemSetScriptPaletteNumber(BG_SUB_WINDOW, x, y, width, height, palette);
        GFL_BGSystemLoadScript(BG_SUB_WINDOW);
        if (menu->timer++ > FLASH_FRAMES) {
            menu->seq = LOCAL_XTRANSCEIVER_MENU_FINISH;
        }
        break;
    }
    case LOCAL_XTRANSCEIVER_MENU_FINISH:
        menu->end = TRUE;
        break;
    }
}

BOOL LocalXtransceiverMenu_IsEnd(LocalXtransceiverMenu *menu) {
    return menu->end;
}

u32 LocalXtransceiverMenu_GetSelected(LocalXtransceiverMenu *menu) {
    return menu->selected;
}

static int LocalXtransceiverMenu_Touch(void *work) {
    LocalXtransceiverMenu *menu = work;
    int index = GFL_HIDGetTouchPressedRect(sLocalXtransceiverMenuRects);

    if (index != TOUCH_RECT_NONE && index < menu->setup.count) {
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        menu->selected = index;
        return LOCAL_XTRANSCEIVER_INPUT_DECIDE;
    }
    return LOCAL_XTRANSCEIVER_INPUT_NONE;
}

// The B button picks the last topic, which says goodbye
static int LocalXtransceiverMenu_Key(void *work) {
    LocalXtransceiverMenu *menu = work;
    BOOL moved = FALSE;
    BOOL decided = FALSE;
    int i;

    if (GCTX_HIDGetTypedKeys() & PAD_KEY_UP) {
        menu->selected--;
        if (menu->selected < 0) {
            menu->selected = menu->setup.count - 1;
        }
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        moved = TRUE;
    } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_DOWN) {
        menu->selected++;
        menu->selected %= menu->setup.count;
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        moved = TRUE;
    }
    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        decided = TRUE;
    } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        decided = TRUE;
        menu->selected = menu->setup.count - 1;
    }
    if (moved) {
        for (i = 0; i < menu->setup.count; i++) {
            u8 palette = PALETTE_SELECTED;
            BmpWindow *window;
            u8 x;
            u8 y;
            u8 width;
            u8 height;

            if (i != menu->selected) {
                palette = PALETTE_NORMAL;
            }
            window = menu->windows[i];
            x = BmpWindow_GetPositionX(window) - 1;
            y = BmpWindow_GetPositionY(window) - 1;
            width = BmpWindow_GetSizeX(window) + 2;
            height = BmpWindow_GetSizeY(window) + 2;
            GFL_BGSystemSetScriptPaletteNumber(BG_SUB_WINDOW, x, y, width, height, palette);
        }
        menu->angle = 0;
        GFL_BGSystemQueueScriptLoad(BG_SUB_WINDOW);
    }
    if (decided) {
        return LOCAL_XTRANSCEIVER_INPUT_DECIDE;
    }
    if (moved) {
        return LOCAL_XTRANSCEIVER_INPUT_MOVE;
    }
    return LOCAL_XTRANSCEIVER_INPUT_NONE;
}

static void LocalXtransceiverMenu_Draw(void *work, BOOL touchMode) {
    LocalXtransceiverMenu *menu = work;
    int i;

    if (touchMode == TRUE) {
        for (i = 0; i < menu->setup.count; i++) {
            BmpWindow *window = menu->windows[i];
            u8 x = BmpWindow_GetPositionX(window) - 1;
            u8 y = BmpWindow_GetPositionY(window) - 1;
            u8 width = BmpWindow_GetSizeX(window) + 2;
            u8 height = BmpWindow_GetSizeY(window) + 2;

            GFL_BGSystemSetScriptPaletteNumber(BG_SUB_WINDOW, x, y, width, height, PALETTE_NORMAL);
        }
        GFL_BGSystemQueueScriptLoad(BG_SUB_WINDOW);
    } else {
        BmpWindow *window = menu->windows[menu->selected];
        u8 x = BmpWindow_GetPositionX(window) - 1;
        u8 y = BmpWindow_GetPositionY(window) - 1;
        u8 width = BmpWindow_GetSizeX(window) + 2;
        u8 height = BmpWindow_GetSizeY(window) + 2;

        GFL_BGSystemSetScriptPaletteNumber(BG_SUB_WINDOW, x, y, width, height, PALETTE_SELECTED);
        GFL_BGSystemQueueScriptLoad(BG_SUB_WINDOW);
    }
}

LocalXtransceiverPokemonSelect *LocalXtransceiverPokemonSelect_Create(const LocalXtransceiverPokemonSelectSetup *setup,
                                                                      HeapID heapId) {
    LocalXtransceiverPokemonSelect *select =
        GFL_HeapAllocate(heapId, sizeof(LocalXtransceiverPokemonSelect), TRUE, "local_tvt_util.c", 1076);
    ArcTool *arc;
    NNSG2dPaletteData *paletteData;
    void *file;
    const u16 *colors;
    LocalXtransceiverKeyTouchSetup inputSetup;
    int i;

    select->setup = *setup;
    select->cursor = 0;
    select->active = TRUE;
    GFL_BGSystemSetBGEnabled(BG_SUB_PANEL, FALSE);
    GFL_BGSystemSetBGEnabled(BG_SUB_BACK, FALSE);
    GFL_BGSystemSetBGEnabled(BG_SUB_WINDOW, FALSE);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_LOCAL_TVT, heapId);
    file = GFL_G2DIOReadNCLRArc(arc, 123, &paletteData, heapId);
    colors = paletteData->pRawData;
    MI_CpuCopy8(&colors[0], select->palette, sizeof(select->palette));
    MI_CpuCopy8(&colors[16], select->paletteSelected, sizeof(select->paletteSelected));
    MI_CpuCopy8(&colors[32], select->paletteEgg, sizeof(select->paletteEgg));
    GFL_BGSystemUploadStdPalette(BG_SUB_PANEL, select->palette, sizeof(select->palette), PALETTE_NORMAL * 0x20);
    GFL_BGSystemUploadStdPalette(BG_SUB_PANEL, select->paletteSelected, sizeof(select->paletteSelected),
                                 PALETTE_SELECTED * 0x20);
    GFL_BGSystemUploadStdPalette(BG_SUB_PANEL, select->paletteEgg, sizeof(select->paletteEgg), PALETTE_EGG * 0x20);
    GFL_HeapFree(file);
    select->chars = GFL_BGSystemLoadArcNCGRDynamic(arc, 124, BG_SUB_PANEL, 0, FALSE, heapId);
    GFL_G2DIOLoadNSCRSync(arc, 125, BG_SUB_PANEL, 0, (u16)select->chars, 0, FALSE, heapId);
    LocalXtransceiverPokemonSelect_DrawPanels(select, FALSE);
    GFL_G2DIOLoadArcNCLRDefault(arc, 126, PALTYPE_SUB_BG, PALETTE_BACK * 0x20, 0x20, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 127, BG_SUB_BACK, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 128, BG_SUB_BACK, 0, 0, FALSE, heapId);
    GFL_BGSystemSetScriptPaletteNumber(BG_SUB_BACK, 0, 0, 32, 24, PALETTE_BACK);
    GFL_BGSystemLoadScript(BG_SUB_BACK);
    GFL_ArcToolFree(arc);
    select->returnBar = LocalXtransceiverReturnBar_Create(select->setup.unit, heapId);
    LocalXtransceiverReturnBar_SetVisible(select->returnBar, FALSE);
    MI_CpuFill8(&inputSetup, 0, sizeof(inputSetup));
    inputSetup.work = select;
    inputSetup.touch = LocalXtransceiverPokemonSelect_Touch;
    inputSetup.key = LocalXtransceiverPokemonSelect_Key;
    inputSetup.draw = LocalXtransceiverPokemonSelect_Draw;
    select->input = LocalXtransceiverKeyTouch_Create(&inputSetup, heapId);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEICON, heapId);
    select->iconPalette = CellActorSystem_LoadPlttEx(arc, PokemonIcon_GetPaletteFile(), 1, 8 * 0x20, heapId);
    select->iconCellAnims =
        CellActorSystem_LoadCellAnims(arc, PokemonIcon_GetCellFile_Sub(), getOBJTileMapping_SubEng(), heapId);
    for (i = 0; i < PokemonParty_GetPkmCount(select->setup.party); i++) {
        PartyPkm *pkm = PokemonParty_GetPkm(select->setup.party, i);
        u32 iconFile = PokemonIcon_GetFileOfPkm(PokemonParty_ToBoxPkm(pkm));
        u32 iconPalette = PokemonIcon_GetPaletteOfPkm(PokemonParty_ToBoxPkm(pkm));
        CellActorSetup actorSetup;

        MI_CpuFill8(&actorSetup, 0, sizeof(actorSetup));
        actorSetup.sequence = 1;
        actorSetup.x = sLocalXtransceiverPokemonSelectRects[i].left + 24;
        actorSetup.y = sLocalXtransceiverPokemonSelectRects[i].top + 16;
        select->iconChars[i] = CellActorSystem_LoadChars(arc, iconFile, FALSE, 1, heapId);
        select->icons[i] = CellActor_Create(select->setup.unit, select->iconChars[i], select->iconPalette,
                                            select->iconCellAnims, &actorSetup, 1, heapId);
        CellActor_SetPalette(select->icons[i], iconPalette, 1);
        CellActor_SetVisible(select->icons[i], FALSE);
    }
    GFL_ArcToolFree(arc);
    for (i = 0; i < PokemonParty_GetPkmCount(select->setup.party); i++) {
        PartyPkm *pkm = PokemonParty_GetPkm(select->setup.party, i);
        u8 y = (u32)sLocalXtransceiverPokemonSelectRects[i].top / 8;
        u8 x = (u32)sLocalXtransceiverPokemonSelectRects[i].left / 8;

        select->windows[i] = BmpWindow_CreateDynamic(
            BG_SUB_WINDOW, x + 1, y + 1, (u32)sLocalXtransceiverPokemonSelectRects[i].right / 8 - x,
            (u32)sLocalXtransceiverPokemonSelectRects[i].bottom / 8 - y, PALETTE_TEXT, TRUE);
        BmpWindow_Transfer(select->windows[i]);
        LocalXtransceiverMessage_PrintPokemon(select->setup.message, select->windows[i], pkm);
    }
    GFL_BGSystemQueueScriptLoad(BG_SUB_WINDOW);
    select->vblankTask = GFL_VBlankTCBAdd(LocalXtransceiverPokemonSelect_VBlank, select, 0);
    select->show = TRUE;
    return select;
}

void LocalXtransceiverPokemonSelect_Free(LocalXtransceiverPokemonSelect *select) {
    int i;

    GFL_TCBRemove(select->vblankTask);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    G2S_BlendNone();
    for (i = 0; i < PARTY_MAX; i++) {
        if (select->windows[i] != NULL) {
            BmpWindow_Free(select->windows[i]);
        }
    }
    for (i = 0; i < PARTY_MAX; i++) {
        if (select->icons[i] != NULL) {
            CellActor_Delete(select->icons[i]);
            CellActorSystem_FreeChars(select->iconChars[i]);
        }
    }
    CellActorSystem_FreePltt(select->iconPalette);
    CellActorSystem_FreeCellAnims(select->iconCellAnims);
    LocalXtransceiverKeyTouch_Free(select->input);
    LocalXtransceiverReturnBar_Free(select->returnBar);
    GFL_BGSystemFreeCharMemory(BG_SUB_PANEL, (u16)select->chars, (u16)(select->chars >> 16));
    GFL_BGSystemClearBG(BG_SUB_BACK);
    GFL_BGSystemQueueScriptLoad(BG_SUB_BACK);
    GFL_BGSystemClearBG(BG_SUB_PANEL);
    GFL_BGSystemQueueScriptLoad(BG_SUB_PANEL);
    GFL_BGSystemClearBG(BG_SUB_WINDOW);
    GFL_BGSystemQueueScriptLoad(BG_SUB_WINDOW);
    GFL_HeapFree(select);
}

void LocalXtransceiverPokemonSelect_Main(LocalXtransceiverPokemonSelect *select) {
    if (!select->active) {
        return;
    }
    switch (select->seq) {
    case LOCAL_XTRANSCEIVER_PARTY_INPUT: {
        const u16 *from;

        LocalXtransceiverKeyTouch_Main(select->input);
        LocalXtransceiverReturnBar_Main(select->returnBar);
        if (LocalXtransceiverKeyTouch_IsDecided(select->input)) {
            select->timer = 0;
            select->angle = 0;
            select->seq = LOCAL_XTRANSCEIVER_PARTY_FLASH;
            GFL_BGSystemUploadStdPalette(BG_SUB_PANEL, select->paletteSelected, sizeof(select->paletteSelected),
                                         PALETTE_SELECTED * 0x20);
            LocalXtransceiverPokemonSelect_DrawPanels(select, FALSE);
            break;
        }
        if (LocalXtransceiverReturnBar_IsPressed(select->returnBar)) {
            select->seq = LOCAL_XTRANSCEIVER_PARTY_CANCEL;
        }
        if (select->touched) {
            if (select->angle + PULSE_SPEED >= 0x8000) {
                LocalXtransceiverPokemonSelect_DrawPanels(select, FALSE);
                select->touched = FALSE;
            }
        }
        if (select->angle + PULSE_SPEED >= 0x10000) {
            select->angle = select->angle + PULSE_SPEED - 0x10000;
        } else {
            select->angle += PULSE_SPEED;
        }
        if (PokemonParty_GetParam(PokemonParty_GetPkm(select->setup.party, select->cursor), PKM_PARAM_IS_EGG, NULL)) {
            from = select->paletteEgg;
        } else {
            from = select->palette;
        }
        LocalXtransceiverUtil_BlendPalette(NNS_GFD_DST_2D_BG_PLTT_SUB, select->paletteAnim, select->angle,
                                           PALETTE_SELECTED, from, select->paletteSelected);
        break;
    }
    case LOCAL_XTRANSCEIVER_PARTY_FLASH: {
        u8 x = (u32)sLocalXtransceiverPokemonSelectRects[select->cursor].left / 8;
        u8 y = (u32)sLocalXtransceiverPokemonSelectRects[select->cursor].top / 8;
        u8 width = (u32)sLocalXtransceiverPokemonSelectRects[select->cursor].right / 8 - x + 1;
        u8 height = (u32)sLocalXtransceiverPokemonSelectRects[select->cursor].bottom / 8 - y + 1;
        u8 palette;

        if ((select->timer / 4) % 2) {
            palette = PALETTE_SELECTED;
        } else {
            palette = PALETTE_NORMAL;
        }
        GFL_BGSystemSetScriptPaletteNumber(BG_SUB_PANEL, x, y, width, height, palette);
        if (select->timer++ > FLASH_FRAMES) {
            GFL_BGSystemSetScriptPaletteNumber(BG_SUB_PANEL, x, y, width, height, PALETTE_SELECTED);
            select->result = LOCAL_XTRANSCEIVER_POKEMON_SELECT_DECIDE;
            select->seq = LOCAL_XTRANSCEIVER_PARTY_FINISH;
        }
        GFL_BGSystemLoadScript(BG_SUB_PANEL);
        break;
    }
    case LOCAL_XTRANSCEIVER_PARTY_CANCEL:
        if (LocalXtransceiverReturnBar_IsAnimEnd(select->returnBar)) {
            select->result = LOCAL_XTRANSCEIVER_POKEMON_SELECT_CANCEL;
            select->seq = LOCAL_XTRANSCEIVER_PARTY_FINISH;
        }
        break;
    case LOCAL_XTRANSCEIVER_PARTY_FINISH:
        break;
    }
}

// The list darkens while a face talks. The windows keep the touch bar, and the communication icon at the top
// right when it shows, as they are
void LocalXtransceiverPokemonSelect_SetActive(LocalXtransceiverPokemonSelect *select, BOOL active) {
    select->active = active;
    if (active) {
        G2x_SetBlendBrightness_(REG_DB_BLDCNT_ADDR, GX_PLANEMASK_ALL, 0);
        G2S_SetWnd0Position(0, BAR_Y * 8, 255, 192);
        G2S_SetWnd1Position(1, BAR_Y * 8, 256, 192);
        G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG1, GX_BLEND_PLANEMASK_BG2, 13, 3);
    } else {
        if (GFL_NetIsInitialized()) {
            G2S_SetWnd0Position(240, 0, 256, 16);
            G2S_SetWnd1Position(240, 0, 256, 16);
        } else {
            G2S_SetWnd0Position(0, 0, 0, 0);
            G2S_SetWnd1Position(0, 0, 0, 0);
        }
        G2x_SetBlendBrightness_(REG_DB_BLDCNT_ADDR, GX_PLANEMASK_ALL, 8);
    }
}

void LocalXtransceiverPokemonSelect_Restart(LocalXtransceiverPokemonSelect *select) {
    select->result = LOCAL_XTRANSCEIVER_POKEMON_SELECT_NONE;
    select->seq = LOCAL_XTRANSCEIVER_PARTY_INPUT;
    LocalXtransceiverKeyTouch_Reset(select->input);
}

u32 LocalXtransceiverPokemonSelect_GetResult(LocalXtransceiverPokemonSelect *select) {
    return select->result;
}

PartyPkm *LocalXtransceiverPokemonSelect_GetPkm(LocalXtransceiverPokemonSelect *select) {
    return PokemonParty_GetPkm(select->setup.party, select->cursor);
}

// Colors the panels: none where the party has no Pokémon, and the cursor's with the color that pulses
static void LocalXtransceiverPokemonSelect_DrawPanels(LocalXtransceiverPokemonSelect *select, BOOL cursor) {
    u8 x;
    u8 y;
    u8 width;
    u8 height;
    PartyPkm *pkm;
    int i;

    for (i = 0; i < PokemonParty_GetCapacity(select->setup.party); i++) {
        x = (u32)sLocalXtransceiverPokemonSelectRects[i].left / 8;
        y = (u32)sLocalXtransceiverPokemonSelectRects[i].top / 8;
        width = (u32)sLocalXtransceiverPokemonSelectRects[i].right / 8 - x + 1;
        height = (u32)sLocalXtransceiverPokemonSelectRects[i].bottom / 8 - y + 1;
        pkm = NULL;
        if (i < PokemonParty_GetPkmCount(select->setup.party)) {
            pkm = PokemonParty_GetPkm(select->setup.party, i);
        }
        if (pkm == NULL || !PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES_VALID, NULL)) {
            GFL_BGSystemFillScriptArea(BG_SUB_PANEL, 0, x, y, width, height, PALETTE_EMPTY);
        } else if (PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL)) {
            GFL_BGSystemSetScriptPaletteNumber(BG_SUB_PANEL, x, y, width, height, PALETTE_EGG);
        } else {
            GFL_BGSystemSetScriptPaletteNumber(BG_SUB_PANEL, x, y, width, height, PALETTE_NORMAL);
        }
        if (cursor && i == select->cursor) {
            GFL_BGSystemSetScriptPaletteNumber(BG_SUB_PANEL, x, y, width, height, PALETTE_SELECTED);
        }
    }
    GFL_BGSystemQueueScriptLoad(BG_SUB_PANEL);
}

// The row and column of a party member
static void LocalXtransceiverPokemonSelect_GetGridPosition(int index, s16 *row, s16 *column) {
    for (*row = 0; *row < PARTY_ROWS; (*row)++) {
        for (*column = 0; *column < PARTY_COLUMNS; (*column)++) {
            if (index-- == 0) {
                return;
            }
        }
    }
}

// How many rows the column of a party member has, and how many columns its row has, in a party of count
static void LocalXtransceiverPokemonSelect_GetGridSize(int index, u32 count, s16 *rows, s16 *columns) {
    s16 row;
    s16 column;

    LocalXtransceiverPokemonSelect_GetGridPosition(index, &row, &column);
    for (*rows = 0; *rows < PARTY_ROWS; (*rows)++) {
        if (sLocalXtransceiverPokemonSelectGrid[*rows][column] >= count) {
            break;
        }
    }
    for (*columns = 0; *columns < PARTY_COLUMNS; (*columns)++) {
        if (sLocalXtransceiverPokemonSelectGrid[row][*columns] >= count) {
            break;
        }
    }
}

// An egg cannot be picked: the touch only shows the cursor on it
static int LocalXtransceiverPokemonSelect_Touch(void *work) {
    LocalXtransceiverPokemonSelect *select = work;
    int index = GFL_HIDGetTouchPressedRect(sLocalXtransceiverPokemonSelectRects);

    if (index != TOUCH_RECT_NONE && index < PokemonParty_GetPkmCount(select->setup.party)) {
        PartyPkm *pkm = PokemonParty_GetPkm(select->setup.party, index);

        LocalXtransceiverPokemonSelect_DrawPanels(select, FALSE);
        if (PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL)) {
            GFL_SoundSEPlay(SEQ_SE_BEEP);
            select->cursor = index;
            select->angle = 0;
            select->touched = TRUE;
            LocalXtransceiverPokemonSelect_DrawPanels(select, TRUE);
            return LOCAL_XTRANSCEIVER_INPUT_MOVE;
        }
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        select->cursor = index;
        return LOCAL_XTRANSCEIVER_INPUT_DECIDE;
    }
    return LOCAL_XTRANSCEIVER_INPUT_NONE;
}

static int LocalXtransceiverPokemonSelect_Key(void *work) {
    LocalXtransceiverPokemonSelect *select = work;
    BOOL moved = FALSE;
    BOOL decided = FALSE;
    int cursor = select->cursor;
    int count = PokemonParty_GetPkmCount(select->setup.party);
    s16 row;
    s16 column;
    s16 rows;
    s16 columns;

    LocalXtransceiverPokemonSelect_GetGridPosition(cursor, &row, &column);
    LocalXtransceiverPokemonSelect_GetGridSize(cursor, count, &rows, &columns);
    if (GCTX_HIDGetTypedKeys() & PAD_KEY_UP) {
        row--;
        if (row < 0) {
            row = rows - 1;
        }
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        moved = TRUE;
    } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_DOWN) {
        row++;
        row %= rows;
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        moved = TRUE;
    } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_LEFT) {
        int index = cursor - 1;

        if (index < 0) {
            index = count - 1;
        }
        LocalXtransceiverPokemonSelect_GetGridPosition(index, &row, &column);
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        moved = TRUE;
    } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_RIGHT) {
        int index = cursor + 1;

        if (index >= count) {
            index = 0;
        }
        LocalXtransceiverPokemonSelect_GetGridPosition(index, &row, &column);
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        moved = TRUE;
    }
    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
        decided = TRUE;
    }
    if (moved) {
        select->cursor = sLocalXtransceiverPokemonSelectGrid[row][column];
        LocalXtransceiverPokemonSelect_DrawPanels(select, TRUE);
        select->angle = 0;
        GFL_BGSystemQueueScriptLoad(BG_SUB_PANEL);
    }
    if (decided) {
        if (PokemonParty_GetParam(PokemonParty_GetPkm(select->setup.party, select->cursor), PKM_PARAM_IS_EGG, NULL)) {
            GFL_SoundSEPlay(SEQ_SE_BEEP);
            select->angle = 0;
            return LOCAL_XTRANSCEIVER_INPUT_NONE;
        }
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return LOCAL_XTRANSCEIVER_INPUT_DECIDE;
    }
    if (moved) {
        return LOCAL_XTRANSCEIVER_INPUT_MOVE;
    }
    return LOCAL_XTRANSCEIVER_INPUT_NONE;
}

static void LocalXtransceiverPokemonSelect_Draw(void *work, BOOL touchMode) {
    LocalXtransceiverPokemonSelect *select = work;

    if (touchMode == TRUE) {
        if (!select->touched) {
            LocalXtransceiverPokemonSelect_DrawPanels(select, FALSE);
        }
    } else {
        select->touched = FALSE;
        LocalXtransceiverPokemonSelect_DrawPanels(select, TRUE);
    }
}

// Shows the list once it is drawn, with the upper screen's face showing through the panels
static void LocalXtransceiverPokemonSelect_VBlank(TCB *tcb, void *data) {
    LocalXtransceiverPokemonSelect *select = data;
    int i;

    if (select->show) {
        for (i = 0; i < PARTY_MAX; i++) {
            if (select->icons[i] != NULL) {
                CellActor_SetVisible(select->icons[i], TRUE);
            }
        }
        select->show = FALSE;
        LocalXtransceiverReturnBar_SetVisible(select->returnBar, TRUE);
        GFL_BGSystemSetBGEnabled(BG_SUB_PANEL, TRUE);
        GFL_BGSystemSetBGEnabled(BG_SUB_BACK, TRUE);
        GFL_BGSystemSetBGEnabled(BG_SUB_WINDOW, TRUE);
        G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG1, GX_BLEND_PLANEMASK_BG2, 13, 3);
        GXS_SetVisibleWnd(GX_WNDMASK_W0 | GX_WNDMASK_W1);
        G2S_SetWnd0Position(0, BAR_Y * 8, 255, 192);
        G2S_SetWnd1Position(1, BAR_Y * 8, 256, 192);
        G2S_SetWnd0InsidePlane(GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 | GX_WND_PLANEMASK_OBJ, FALSE);
        G2S_SetWnd1InsidePlane(GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 | GX_WND_PLANEMASK_OBJ, FALSE);
        G2S_SetWndOutsidePlane(GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 |
                                   GX_WND_PLANEMASK_BG3 | GX_WND_PLANEMASK_OBJ,
                               TRUE);
    }
}

// Blends two palettes of 16 colors by the cosine of an angle, and copies the result to a palette at the next VBlank
static void LocalXtransceiverUtil_BlendPalette(NNS_GFD_DST_TYPE type, u16 *dest, u16 angle, u32 palette,
                                               const u16 *from, const u16 *to) {
    int i;

    for (i = 0; i < 16; i++) {
        fx16 cosine = FX_CosIdx(angle);
        fx16 rate = (cosine + FX16_ONE) / 2;
        u8 fromR = from[i] & GX_RGB_R_MASK;
        u8 fromG = (from[i] & GX_RGB_G_MASK) >> GX_RGB_G_SHIFT;
        u8 fromB = (from[i] & GX_RGB_B_MASK) >> GX_RGB_B_SHIFT;
        u8 toR = to[i] & GX_RGB_R_MASK;
        u8 toG = (to[i] & GX_RGB_G_MASK) >> GX_RGB_G_SHIFT;
        u8 toB = (to[i] & GX_RGB_B_MASK) >> GX_RGB_B_SHIFT;
        u8 r = fromR + (((toR - fromR) * rate) >> FX32_SHIFT);
        u8 g = fromG + (((toG - fromG) * rate) >> FX32_SHIFT);
        u8 b = fromB + (((toB - fromB) * rate) >> FX32_SHIFT);

        dest[i] = GX_RGB(r, g, b);
    }
    NNS_GfdRegisterNewVramTransferTask(type, palette * 0x20, dest, 0x20);
}

static void LocalXtransceiverReturnIcon_Init(LocalXtransceiverReturnIcon *icon, CellActorUnit *unit, HeapID heapId) {
    ArcTool *arc;
    CellActorSetup setup;

    MI_CpuFill8(icon, 0, sizeof(LocalXtransceiverReturnIcon));
    arc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), heapId);
    icon->palette =
        CellActorSystem_LoadPlttRange(arc, AppMenuCommon_GetTouchBarPaletteFile(), 1, 11 * 0x20, 0, 3, heapId);
    icon->chars = CellActorSystem_LoadChars(arc, AppMenuCommon_GetTouchBarCharFile(), FALSE, 1, heapId);
    icon->cellAnims = CellActorSystem_LoadCellAnims(arc, AppMenuCommon_GetTouchBarCellFile(2),
                                                    AppMenuCommon_GetTouchBarAnimFile(2), heapId);
    GFL_ArcToolFree(arc);
    MI_CpuFill8(&setup, 0, sizeof(setup));
    setup.x = 224;
    setup.y = BAR_Y * 8;
    icon->actor = CellActor_Create(unit, icon->chars, icon->palette, icon->cellAnims, &setup, 1, heapId);
    CellActor_SetVisible(icon->actor, TRUE);
    CellActor_SetAutoAnim(icon->actor, TRUE);
}

static void LocalXtransceiverReturnIcon_Exit(LocalXtransceiverReturnIcon *icon) {
    CellActor_Delete(icon->actor);
    CellActorSystem_FreePltt(icon->palette);
    CellActorSystem_FreeChars(icon->chars);
    CellActorSystem_FreeCellAnims(icon->cellAnims);
    MI_CpuFill8(icon, 0, sizeof(LocalXtransceiverReturnIcon));
}

static CellActor *LocalXtransceiverReturnIcon_GetActor(LocalXtransceiverReturnIcon *icon) {
    return icon->actor;
}

LocalXtransceiverKeyTouch *LocalXtransceiverKeyTouch_Create(const LocalXtransceiverKeyTouchSetup *setup,
                                                            HeapID heapId) {
    LocalXtransceiverKeyTouch *input =
        GFL_HeapAllocate(heapId, sizeof(LocalXtransceiverKeyTouch), TRUE, "local_tvt_util.c", 1991);

    input->setup = *setup;
    input->touchMode = GCTX_HIDIsUsingTouch();
    LocalXtransceiverKeyTouch_CallDraw(input);
    return input;
}

void LocalXtransceiverKeyTouch_Free(LocalXtransceiverKeyTouch *input) {
    GFL_HeapFree(input);
}

// With the touch screen in use, any key brings the cursor back; with the keys, a touch hides it
void LocalXtransceiverKeyTouch_Main(LocalXtransceiverKeyTouch *input) {
    if (input->touchMode == TRUE) {
        if (GCTX_HIDGetPressedKeys()) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            input->touchMode = FALSE;
            LocalXtransceiverKeyTouch_CallDraw(input);
        } else if (LocalXtransceiverKeyTouch_CallTouch(input) == LOCAL_XTRANSCEIVER_INPUT_DECIDE) {
            GCTX_HIDSetUsingTouch(TRUE);
            input->decided = TRUE;
        }
    } else {
        switch (LocalXtransceiverKeyTouch_CallTouch(input)) {
        case LOCAL_XTRANSCEIVER_INPUT_DECIDE:
            GCTX_HIDSetUsingTouch(TRUE);
            input->decided = TRUE;
            break;
        case LOCAL_XTRANSCEIVER_INPUT_MOVE:
            input->touchMode = TRUE;
            LocalXtransceiverKeyTouch_CallDraw(input);
            break;
        case LOCAL_XTRANSCEIVER_INPUT_NONE:
            if (LocalXtransceiverKeyTouch_CallKey(input) == LOCAL_XTRANSCEIVER_INPUT_DECIDE) {
                GCTX_HIDSetUsingTouch(FALSE);
                input->decided = TRUE;
            }
            break;
        }
    }
}

BOOL LocalXtransceiverKeyTouch_IsDecided(LocalXtransceiverKeyTouch *input) {
    return input->decided;
}

static void LocalXtransceiverKeyTouch_Reset(LocalXtransceiverKeyTouch *input) {
    input->decided = FALSE;
    input->touchMode = GCTX_HIDIsUsingTouch();
    LocalXtransceiverKeyTouch_CallDraw(input);
}

static int LocalXtransceiverKeyTouch_CallTouch(LocalXtransceiverKeyTouch *input) {
    if (input->setup.touch != NULL) {
        return input->setup.touch(input->setup.work);
    }
    return LOCAL_XTRANSCEIVER_INPUT_NONE;
}

static int LocalXtransceiverKeyTouch_CallKey(LocalXtransceiverKeyTouch *input) {
    if (input->setup.key != NULL) {
        return input->setup.key(input->setup.work);
    }
    return LOCAL_XTRANSCEIVER_INPUT_NONE;
}

static void LocalXtransceiverKeyTouch_CallDraw(LocalXtransceiverKeyTouch *input) {
    if (input->setup.draw != NULL) {
        input->setup.draw(input->setup.work, input->touchMode);
    }
}
