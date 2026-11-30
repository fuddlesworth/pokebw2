// The ROM names this file br_res.c.
// The Battle Recorder's resources: the font, the messages and the word set, the BGs and cell actor graphics its
// screens load by ID, and the palettes of the color the player chose for it. The name is the ROM's string, from
// GFL_HeapAllocate's asserts

#include "types.h"
#include "app/battle_recorder/battle_recorder_fade.h"
#include "app/battle_recorder/battle_recorder_resource.h"
#include "constants/arc.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_word_set.h"

#define BATTLE_RECORDER_RESOURCE_COLOR_MAX 8

struct BattleRecorderResource {
    // The palette of the buttons and other common cell actors, for each screen
    u32 commonObjPalette[2];
    BattleRecorderResourceObjData obj[BATTLE_RECORDER_RESOURCE_OBJ_MAX];
    BOOL objFlag[BATTLE_RECORDER_RESOURCE_OBJ_MAX];
    Font *font;
    MessageData *msg;
    WordSet *wordset;
    // Whether the player's color is used, or the Global Link's
    BOOL isUseColor;
    u32 color;
};

static u16 BattleRecorderResource_GetCommonObjPltt(u32 color);
static u16 BattleRecorderResource_GetCommonBgPltt(u32 color);
static u16 BattleRecorderResource_GetCommonFontPltt(u32 color);
static u16 BattleRecorderResource_GetFadeColorByColor(u32 color);

// The palettes and the fade color of each color the Battle Recorder can have
static const u32 sCommonOBJPalette[BATTLE_RECORDER_RESOURCE_COLOR_MAX] = { 0x4f, 0x16, 0x50, 0x51,
                                                                           0x52, 0x53, 0x5b, 0x60 };
static const u32 sCommonBgPalette[BATTLE_RECORDER_RESOURCE_COLOR_MAX] = {
    0x4a, 0x18, 0x4b, 0x4c, 0x4d, 0x4e, 0x5a, 0x5f
};
static const u32 sCommonFontPalette[BATTLE_RECORDER_RESOURCE_COLOR_MAX] = { 0x40, 0x17, 0x41, 0x42,
                                                                            0x43, 0x44, 0x58, 0x5d };
static const u32 sFadeColor[BATTLE_RECORDER_RESOURCE_COLOR_MAX] = { 0x1642, 0x7e05, 0x357f, 0x3def,
                                                                    0x031f, 0x00bc, 0x0131, 0x023f };

BattleRecorderResource *BattleRecorderResource_Init(u32 color, BOOL isUseColor, HeapID heapId) {
    BattleRecorderResource *work = GFL_HeapAllocate(heapId, sizeof(BattleRecorderResource), FALSE, "br_res.c", 96);

    MI_CpuFill8(work, 0, sizeof(BattleRecorderResource));
    work->isUseColor = isUseColor;
    if (work->isUseColor) {
        work->color = color;
        // The Global Link's color isn't one the player can choose
        if (work->color == BATTLE_RECORDER_RESOURCE_COLOR_GLOBAL) {
            work->color = 0;
        }
    } else {
        work->color = BATTLE_RECORDER_RESOURCE_COLOR_GLOBAL;
    }

    work->font = GFL_FontCreate(23, 0, 0, FALSE, heapId);
    work->msg = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_BATTLE_RECORDER, heapId);
    work->wordset = GFL_WordSetSystemCreate(8, 64, heapId);
    BattleRecorderResource_LoadCommonPltt(work, CELL_ACTOR_VRAM_MAIN, heapId);
    BattleRecorderResource_LoadCommonPltt(work, CELL_ACTOR_VRAM_SUB, heapId);
    return work;
}

void BattleRecorderResource_Exit(BattleRecorderResource *work) {
    BattleRecorderResource_UnloadCommonPltt(work, CELL_ACTOR_VRAM_MAIN);
    BattleRecorderResource_UnloadCommonPltt(work, CELL_ACTOR_VRAM_SUB);
    GFL_WordSetSystemFree(work->wordset);
    GFL_MessageDataFree(work->msg);
    GFL_FontFree(work->font);
    GFL_HeapFree(work);
}

void BattleRecorderResource_LoadBG(BattleRecorderResource *work, u32 bgID, HeapID heapId) {
    ArcTool *handle = GFL_ArcSystemCreateFileHandle(ARCID_BR_RES, heapId);

    switch (bgID) {
    case BATTLE_RECORDER_RESOURCE_BG_COMMON_M:
        GFL_BGSystemLoadArcNCGRStatic(handle, 38, 3, 0, 0, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(handle, 40, 3, 0, 0, FALSE, heapId);
        break;
    case BATTLE_RECORDER_RESOURCE_BG_COMMON_S:
        GFL_BGSystemLoadArcNCGRStatic(handle, 38, 6, 0, 0, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(handle, 40, 6, 0, 0, FALSE, heapId);
        break;
    case BATTLE_RECORDER_RESOURCE_BG_TEXT:
        GFL_BGSystemLoadArcNCGRStatic(handle, 107, 0, 0, 0, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(handle, 2, 0, 0, 0, FALSE, heapId);
        break;
    case BATTLE_RECORDER_RESOURCE_BG_MENU_BROWSE:
        GFL_BGSystemLoadArcNCGRStatic(handle, 38, 2, 0, 0, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(handle, 39, 2, 0, 0, FALSE, heapId);
        break;
    case BATTLE_RECORDER_RESOURCE_BG_MENU_ONLINE:
        GFL_BGSystemLoadArcNCGRStatic(handle, 38, 2, 0, 0, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(handle, 26, 2, 0, 0, FALSE, heapId);
        break;
    case BATTLE_RECORDER_RESOURCE_BG_RECORD_CONTROLS:
        GFL_BGSystemLoadArcNCGRStatic(handle, 33, 5, 0, 0, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(handle, 5, 5, 0, 0, FALSE, heapId);
        break;
    case BATTLE_RECORDER_RESOURCE_BG_RECORD_INFO:
        GFL_BGSystemLoadArcNCGRStatic(handle, 33, 2, 0, 0, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(handle, 45, 2, 0, 0, FALSE, heapId);
        break;
    case BATTLE_RECORDER_RESOURCE_BG_RECORD_INFO_SMALL_TEAM:
        GFL_BGSystemLoadArcNCGRStatic(handle, 33, 2, 0, 0, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(handle, 44, 2, 0, 0, FALSE, heapId);
        break;
    case BATTLE_RECORDER_RESOURCE_BG_PROFILE:
        GFL_BGSystemLoadArcNCGRStatic(handle, 33, 2, 0, 0, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(handle, 43, 2, 0, 0, FALSE, heapId);
        break;
    case BATTLE_RECORDER_RESOURCE_BG_BATTLE_SUBWAY_MENU:
        GFL_BGSystemLoadArcNCGRStatic(handle, 33, 5, 0, 0, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(handle, 97, 5, 0, 0, FALSE, heapId);
        break;
    case BATTLE_RECORDER_RESOURCE_BG_BATTLE_SUBWAY_SINGLE:
        GFL_BGSystemLoadArcNCGRStatic(handle, 33, 2, 0, 0, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(handle, 99, 2, 0, 0, FALSE, heapId);
        break;
    case BATTLE_RECORDER_RESOURCE_BG_BATTLE_SUBWAY_DOUBLE:
        GFL_BGSystemLoadArcNCGRStatic(handle, 33, 2, 0, 0, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(handle, 100, 2, 0, 0, FALSE, heapId);
        break;
    case BATTLE_RECORDER_RESOURCE_BG_BATTLE_SUBWAY_MULTI:
        GFL_BGSystemLoadArcNCGRStatic(handle, 33, 2, 0, 0, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(handle, 101, 2, 0, 0, FALSE, heapId);
        break;
    case BATTLE_RECORDER_RESOURCE_BG_BATTLE_SUBWAY_WIFI:
        GFL_BGSystemLoadArcNCGRStatic(handle, 33, 2, 0, 0, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(handle, 102, 2, 0, 0, FALSE, heapId);
        break;
    case 19:
        GFL_BGSystemLoadArcNCGRStatic(handle, 107, 2, 0, 0, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(handle, 2, 2, 0, 0, FALSE, heapId);
        break;
    case BATTLE_RECORDER_RESOURCE_BG_BATTLE_SUBWAY_TOP:
        GFL_BGSystemLoadArcNCGRStatic(handle, 33, 2, 0, 0, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(handle, 98, 2, 0, 0, FALSE, heapId);
        break;
    case BATTLE_RECORDER_RESOURCE_BG_RANDOM_MATCH_MENU:
        GFL_BGSystemLoadArcNCGRStatic(handle, 33, 5, 0, 0, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(handle, 103, 5, 0, 0, FALSE, heapId);
        break;
    case 18:
        GFL_BGSystemLoadArcNCGRStatic(handle, 33, 2, 0, 0, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(handle, 104, 2, 0, 0, FALSE, heapId);
        break;
    case BATTLE_RECORDER_RESOURCE_BG_RANDOM_MATCH_RECORDS:
        GFL_BGSystemLoadArcNCGRStatic(handle, 33, 2, 0, 0, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(handle, 105, 2, 0, 0, FALSE, heapId);
        break;
    case BATTLE_RECORDER_RESOURCE_BG_RANDOM_MATCH_RATING:
        GFL_BGSystemLoadArcNCGRStatic(handle, 33, 2, 0, 0, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(handle, 106, 2, 0, 0, FALSE, heapId);
        break;
    case BATTLE_RECORDER_RESOURCE_BG_POKEMON_SEARCH_LETTER:
        GFL_BGSystemLoadArcNCGRStatic(handle, 33, 5, 0, 0, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(handle, 31, 5, 0, 0, FALSE, heapId);
        break;
    case BATTLE_RECORDER_RESOURCE_BG_POKEMON_SEARCH_LIST:
        GFL_BGSystemLoadArcNCGRStatic(handle, 33, 5, 0, 0, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(handle, 29, 5, 0, 0, FALSE, heapId);
        break;
    case BATTLE_RECORDER_RESOURCE_BG_MUSICAL_LOOK:
        GFL_BGSystemLoadArcNCGRStatic(handle, 33, 5, 0, 0, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(handle, 13, 5, 0, 0, FALSE, heapId);
        break;
    case BATTLE_RECORDER_RESOURCE_BG_MUSICAL_SEND:
        GFL_BGSystemLoadArcNCGRStatic(handle, 33, 5, 0, 0, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(handle, 14, 5, 0, 0, FALSE, heapId);
        break;
    case BATTLE_RECORDER_RESOURCE_BG_BATTLE_VIDEO_LIST:
        GFL_BGSystemLoadArcNCGRStatic(handle, 33, 2, 0, 0, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(handle, 3, 2, 0, 0, FALSE, heapId);
        GFL_BGSystemLoadArcNCGRStatic(handle, 33, 5, 0, 0, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(handle, 6, 5, 0, 0, FALSE, heapId);
        break;
    case BATTLE_RECORDER_RESOURCE_BG_BATTLE_VIDEO_SEARCH_MAIN:
        GFL_BGSystemLoadArcNCGRStatic(handle, 33, 2, 0, 0, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(handle, 27, 2, 0, 0, FALSE, heapId);
        break;
    case BATTLE_RECORDER_RESOURCE_BG_BATTLE_VIDEO_SEARCH_MENU:
        GFL_BGSystemLoadArcNCGRStatic(handle, 33, 5, 0, 0, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(handle, 30, 5, 0, 0, FALSE, heapId);
        break;
    case BATTLE_RECORDER_RESOURCE_BG_BATTLE_VIDEO_SEARCH_AREA:
        GFL_BGSystemLoadArcNCGRStatic(handle, 33, 5, 0, 0, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(handle, 28, 5, 0, 0, FALSE, heapId);
        break;
    case BATTLE_RECORDER_RESOURCE_BG_BATTLE_VIDEO_SEARCH_MODE:
        GFL_BGSystemLoadArcNCGRStatic(handle, 33, 5, 0, 0, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(handle, 32, 5, 0, 0, FALSE, heapId);
        break;
    case BATTLE_RECORDER_RESOURCE_BG_CODE_INPUT:
        GFL_BGSystemLoadArcNCGRStatic(handle, 38, 5, 0, 0, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(handle, 18, 5, 0, 0, FALSE, heapId);
        break;
    case BATTLE_RECORDER_RESOURCE_BG_CONFIRM:
        GFL_BGSystemLoadArcNCGRStatic(handle, 33, 5, 0, 0, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(handle, 47, 5, 0, 0, FALSE, heapId);
        break;
    }
    GFL_ArcToolFree(handle);
}

void BattleRecorderResource_UnloadBG(BattleRecorderResource *work, u32 bgID) {
    switch (bgID) {
    case BATTLE_RECORDER_RESOURCE_BG_BATTLE_VIDEO_LIST:
        GFL_BGSystemClearScript(2);
        GFL_BGSystemLoadScript(2);
        GFL_BGSystemClearScript(5);
        GFL_BGSystemLoadScript(5);
        break;
    case BATTLE_RECORDER_RESOURCE_BG_COMMON_M:
        GFL_BGSystemClearScript(3);
        GFL_BGSystemLoadScript(3);
        break;
    case BATTLE_RECORDER_RESOURCE_BG_COMMON_S:
        GFL_BGSystemClearScript(6);
        GFL_BGSystemLoadScript(6);
        break;
    case BATTLE_RECORDER_RESOURCE_BG_TEXT:
        GFL_BGSystemClearScript(0);
        GFL_BGSystemLoadScript(0);
        break;
    case BATTLE_RECORDER_RESOURCE_BG_RECORD_CONTROLS:
    case BATTLE_RECORDER_RESOURCE_BG_BATTLE_SUBWAY_MENU:
    case BATTLE_RECORDER_RESOURCE_BG_RANDOM_MATCH_MENU:
    case BATTLE_RECORDER_RESOURCE_BG_POKEMON_SEARCH_LETTER:
    case BATTLE_RECORDER_RESOURCE_BG_POKEMON_SEARCH_LIST:
    case BATTLE_RECORDER_RESOURCE_BG_MUSICAL_LOOK:
    case BATTLE_RECORDER_RESOURCE_BG_MUSICAL_SEND:
    case BATTLE_RECORDER_RESOURCE_BG_BATTLE_VIDEO_SEARCH_MENU:
    case BATTLE_RECORDER_RESOURCE_BG_BATTLE_VIDEO_SEARCH_MODE:
    case BATTLE_RECORDER_RESOURCE_BG_BATTLE_VIDEO_SEARCH_AREA:
    case BATTLE_RECORDER_RESOURCE_BG_CODE_INPUT:
    case BATTLE_RECORDER_RESOURCE_BG_CONFIRM:
        GFL_BGSystemClearScript(5);
        GFL_BGSystemLoadScript(5);
        break;
    case BATTLE_RECORDER_RESOURCE_BG_MENU_BROWSE:
    case BATTLE_RECORDER_RESOURCE_BG_MENU_ONLINE:
    case BATTLE_RECORDER_RESOURCE_BG_RECORD_INFO:
    case BATTLE_RECORDER_RESOURCE_BG_RECORD_INFO_SMALL_TEAM:
    case BATTLE_RECORDER_RESOURCE_BG_PROFILE:
    case BATTLE_RECORDER_RESOURCE_BG_BATTLE_SUBWAY_SINGLE:
    case BATTLE_RECORDER_RESOURCE_BG_BATTLE_SUBWAY_DOUBLE:
    case BATTLE_RECORDER_RESOURCE_BG_BATTLE_SUBWAY_MULTI:
    case BATTLE_RECORDER_RESOURCE_BG_BATTLE_SUBWAY_WIFI:
    case BATTLE_RECORDER_RESOURCE_BG_RANDOM_MATCH_RATING:
    case BATTLE_RECORDER_RESOURCE_BG_RANDOM_MATCH_RECORDS:
    case 18:
    case 19:
    case BATTLE_RECORDER_RESOURCE_BG_BATTLE_VIDEO_SEARCH_MAIN:
        GFL_BGSystemClearScript(2);
        GFL_BGSystemLoadScript(2);
        break;
    }
}

void BattleRecorderResource_LoadOBJ(BattleRecorderResource *work, u32 objID, HeapID heapId) {
    BattleRecorderResourceObjData *data = &work->obj[objID];
    ArcTool *handle;

    // clang-format off
    // GFL_ASSERT written out: the game prints the names this code had before, for p_work (p_wk)
    if (!(work->objFlag[ objID ] == FALSE)) {
        GFL_DebugAssertFail("", 0, "p_wk->obj_flag[ objID ] == FALSE");
    }
    // clang-format on

    switch (objID) {
    case BATTLE_RECORDER_RESOURCE_OBJ_SIDEBAR_M:
        handle = GFL_ArcSystemCreateFileHandle(ARCID_BR_RES, heapId);
        data->plt = work->commonObjPalette[CELL_ACTOR_VRAM_MAIN];
        data->character = CellActorSystem_LoadChars(handle, 36, FALSE, CELL_ACTOR_VRAM_MAIN, heapId);
        data->cell = CellActorSystem_LoadCellAnims(handle, 21, 20, heapId);
        GFL_ArcToolFree(handle);
        break;
    case BATTLE_RECORDER_RESOURCE_OBJ_SIDEBAR_S:
        handle = GFL_ArcSystemCreateFileHandle(ARCID_BR_RES, heapId);
        data->plt = work->commonObjPalette[CELL_ACTOR_VRAM_SUB];
        data->character = CellActorSystem_LoadChars(handle, 36, FALSE, CELL_ACTOR_VRAM_SUB, heapId);
        data->cell = CellActorSystem_LoadCellAnims(handle, 21, 20, heapId);
        GFL_ArcToolFree(handle);
        break;
    case BATTLE_RECORDER_RESOURCE_OBJ_BROWSE_BUTTON_M:
        handle = GFL_ArcSystemCreateFileHandle(ARCID_BR_RES, heapId);
        data->plt = work->commonObjPalette[CELL_ACTOR_VRAM_MAIN];
        data->character = CellActorSystem_LoadChars(handle, 34, FALSE, CELL_ACTOR_VRAM_MAIN, heapId);
        data->cell = CellActorSystem_LoadCellAnims(handle, 9, 10, heapId);
        GFL_ArcToolFree(handle);
        break;
    case BATTLE_RECORDER_RESOURCE_OBJ_BROWSE_BUTTON_S:
        handle = GFL_ArcSystemCreateFileHandle(ARCID_BR_RES, heapId);
        data->plt = work->commonObjPalette[CELL_ACTOR_VRAM_SUB];
        data->character = CellActorSystem_LoadChars(handle, 34, FALSE, CELL_ACTOR_VRAM_SUB, heapId);
        data->cell = CellActorSystem_LoadCellAnims(handle, 9, 10, heapId);
        GFL_ArcToolFree(handle);
        break;
    case BATTLE_RECORDER_RESOURCE_OBJ_MUSICAL_BUTTON_M:
        handle = GFL_ArcSystemCreateFileHandle(ARCID_BR_RES, heapId);
        data->plt = work->commonObjPalette[CELL_ACTOR_VRAM_MAIN];
        data->character = CellActorSystem_LoadChars(handle, 63, FALSE, CELL_ACTOR_VRAM_MAIN, heapId);
        data->cell = CellActorSystem_LoadCellAnims(handle, 61, 62, heapId);
        GFL_ArcToolFree(handle);
        break;
    case BATTLE_RECORDER_RESOURCE_OBJ_MUSICAL_BUTTON_S:
        handle = GFL_ArcSystemCreateFileHandle(ARCID_BR_RES, heapId);
        data->plt = work->commonObjPalette[CELL_ACTOR_VRAM_SUB];
        data->character = CellActorSystem_LoadChars(handle, 63, FALSE, CELL_ACTOR_VRAM_SUB, heapId);
        data->cell = CellActorSystem_LoadCellAnims(handle, 61, 62, heapId);
        GFL_ArcToolFree(handle);
        break;
    case BATTLE_RECORDER_RESOURCE_OBJ_CONTROLS_S:
        handle = GFL_ArcSystemCreateFileHandle(ARCID_BR_RES, heapId);
        data->plt = work->commonObjPalette[CELL_ACTOR_VRAM_SUB];
        data->character = CellActorSystem_LoadChars(handle, 35, FALSE, CELL_ACTOR_VRAM_SUB, heapId);
        data->cell = CellActorSystem_LoadCellAnims(handle, 7, 8, heapId);
        GFL_ArcToolFree(handle);
        break;
    case BATTLE_RECORDER_RESOURCE_OBJ_SCROLL_ARROW_S:
        handle = GFL_ArcSystemCreateFileHandle(ARCID_BR_RES, heapId);
        data->plt = work->commonObjPalette[CELL_ACTOR_VRAM_SUB];
        data->character = CellActorSystem_LoadChars(handle, 86, FALSE, CELL_ACTOR_VRAM_SUB, heapId);
        data->cell = CellActorSystem_LoadCellAnims(handle, 85, 84, heapId);
        GFL_ArcToolFree(handle);
        break;
    case BATTLE_RECORDER_RESOURCE_OBJ_SCROLL_ARROW_M:
        handle = GFL_ArcSystemCreateFileHandle(ARCID_BR_RES, heapId);
        data->plt = work->commonObjPalette[CELL_ACTOR_VRAM_MAIN];
        data->character = CellActorSystem_LoadChars(handle, 86, FALSE, CELL_ACTOR_VRAM_MAIN, heapId);
        data->cell = CellActorSystem_LoadCellAnims(handle, 85, 84, heapId);
        GFL_ArcToolFree(handle);
        break;
    case BATTLE_RECORDER_RESOURCE_OBJ_CODE_INPUT_CODE:
        handle = GFL_ArcSystemCreateFileHandle(ARCID_BR_RES, heapId);
        data->plt = CellActorSystem_LoadPlttRange(handle, 19, CELL_ACTOR_VRAM_SUB, 0x80, 0, 1, heapId);
        data->character = CellActorSystem_LoadChars(handle, 15, FALSE, CELL_ACTOR_VRAM_SUB, heapId);
        data->cell = CellActorSystem_LoadCellAnims(handle, 16, 17, heapId);
        GFL_ArcToolFree(handle);
        break;
    case BATTLE_RECORDER_RESOURCE_OBJ_CODE_INPUT_CURSOR:
        handle = GFL_ArcSystemCreateFileHandle(ARCID_BR_RES, heapId);
        data->plt = CellActorSystem_LoadPlttRange(handle, 51, CELL_ACTOR_VRAM_SUB, 0xa0, 0, 1, heapId);
        data->character = CellActorSystem_LoadChars(handle, 50, FALSE, CELL_ACTOR_VRAM_SUB, heapId);
        data->cell = CellActorSystem_LoadCellAnims(handle, 48, 49, heapId);
        GFL_ArcToolFree(handle);
        break;
    case BATTLE_RECORDER_RESOURCE_OBJ_BALL_M:
        handle = GFL_ArcSystemCreateFileHandle(ARCID_BR_RES, heapId);
        data->plt = work->commonObjPalette[CELL_ACTOR_VRAM_MAIN];
        data->character = CellActorSystem_LoadChars(handle, 54, FALSE, CELL_ACTOR_VRAM_MAIN, heapId);
        data->cell = CellActorSystem_LoadCellAnims(handle, 52, 53, heapId);
        GFL_ArcToolFree(handle);
        break;
    case BATTLE_RECORDER_RESOURCE_OBJ_BALL_S:
        handle = GFL_ArcSystemCreateFileHandle(ARCID_BR_RES, heapId);
        data->plt = work->commonObjPalette[CELL_ACTOR_VRAM_SUB];
        data->character = CellActorSystem_LoadChars(handle, 54, FALSE, CELL_ACTOR_VRAM_SUB, heapId);
        data->cell = CellActorSystem_LoadCellAnims(handle, 52, 53, heapId);
        GFL_ArcToolFree(handle);
        break;
    case BATTLE_RECORDER_RESOURCE_OBJ_BATTLE_SUBWAY_BP:
        handle = GFL_ArcSystemCreateFileHandle(ARCID_BR_RES, heapId);
        data->plt = work->commonObjPalette[CELL_ACTOR_VRAM_MAIN];
        data->cell = CellActorSystem_LoadCellAnims(handle, 41, 42, heapId);
        data->character = CellActorSystem_LoadChars(handle, 37, FALSE, CELL_ACTOR_VRAM_MAIN, heapId);
        GFL_ArcToolFree(handle);
        break;
    }
    work->objFlag[objID] = TRUE;
}

// The sidebars' objects are only marked unloaded; their graphics stay in VRAM
void BattleRecorderResource_UnloadOBJ(BattleRecorderResource *work, u32 objID) {
    BattleRecorderResourceObjData *data = &work->obj[objID];

    switch (objID) {
    case BATTLE_RECORDER_RESOURCE_OBJ_CODE_INPUT_CODE:
    case BATTLE_RECORDER_RESOURCE_OBJ_CODE_INPUT_CURSOR:
        CellActorSystem_FreePltt(data->plt);
        CellActorSystem_FreeChars(data->character);
        CellActorSystem_FreeCellAnims(data->cell);
        break;
    case BATTLE_RECORDER_RESOURCE_OBJ_BROWSE_BUTTON_M:
    case BATTLE_RECORDER_RESOURCE_OBJ_BROWSE_BUTTON_S:
    case BATTLE_RECORDER_RESOURCE_OBJ_MUSICAL_BUTTON_M:
    case BATTLE_RECORDER_RESOURCE_OBJ_MUSICAL_BUTTON_S:
    case BATTLE_RECORDER_RESOURCE_OBJ_CONTROLS_S:
    case BATTLE_RECORDER_RESOURCE_OBJ_SCROLL_ARROW_M:
    case BATTLE_RECORDER_RESOURCE_OBJ_SCROLL_ARROW_S:
    case BATTLE_RECORDER_RESOURCE_OBJ_BALL_M:
    case BATTLE_RECORDER_RESOURCE_OBJ_BALL_S:
    case BATTLE_RECORDER_RESOURCE_OBJ_BATTLE_SUBWAY_BP:
        CellActorSystem_FreeChars(data->character);
        CellActorSystem_FreeCellAnims(data->cell);
        break;
    }
    work->objFlag[objID] = FALSE;
}

BOOL BattleRecorderResource_GetObjData(const BattleRecorderResource *work, u32 objID,
                                       BattleRecorderResourceObjData *data) {
    if (work->objFlag[objID]) {
        *data = work->obj[objID];
    }
    return work->objFlag[objID];
}

void BattleRecorderResource_LoadCommonPltt(BattleRecorderResource *work, u32 vramType, HeapID heapId) {
    ArcTool *handle = GFL_ArcSystemCreateFileHandle(ARCID_BR_RES, heapId);

    work->commonObjPalette[vramType] = CellActorSystem_LoadPlttRange(
        handle, BattleRecorderResource_GetCommonObjPltt(work->color), vramType, 0, 0, 13, heapId);
    if (vramType == CELL_ACTOR_VRAM_MAIN) {
        GFL_G2DIOLoadArcNCLRDefault(handle, BattleRecorderResource_GetCommonBgPltt(work->color), 0, 0, 0, heapId);
        GFL_G2DIOLoadArcNCLRDefault(handle, BattleRecorderResource_GetCommonFontPltt(work->color), 0, 0x1c0, 0x20,
                                    heapId);
    } else {
        GFL_G2DIOLoadArcNCLRDefault(handle, BattleRecorderResource_GetCommonBgPltt(work->color), 4, 0, 0, heapId);
        GFL_G2DIOLoadArcNCLRDefault(handle, BattleRecorderResource_GetCommonFontPltt(work->color), 4, 0x1c0, 0x20,
                                    heapId);
    }
    GFL_ArcToolFree(handle);
}

void BattleRecorderResource_UnloadCommonPltt(BattleRecorderResource *work, u32 vramType) {
    CellActorSystem_FreePltt(work->commonObjPalette[vramType]);
    work->commonObjPalette[vramType] = 0xffffffff;
}

Font *BattleRecorderResource_GetFont(const BattleRecorderResource *work) {
    return work->font;
}

MessageData *BattleRecorderResource_GetMessageData(const BattleRecorderResource *work) {
    return work->msg;
}

WordSet *BattleRecorderResource_GetWordSet(const BattleRecorderResource *work) {
    return work->wordset;
}

u16 BattleRecorderResource_GetFadeColor(const BattleRecorderResource *work) {
    return BattleRecorderResource_GetFadeColorByColor(work->color);
}

void BattleRecorderResource_SetColor(BattleRecorderResource *work, u32 color) {
    work->color = color;
}

u32 BattleRecorderResource_GetColor(const BattleRecorderResource *work) {
    return work->color;
}

// Loads the palettes of the color into the fade's buffers, to change the color with a fade
void BattleRecorderResource_LoadColorPlttToFade(BattleRecorderResource *work, BattleRecorderFade *fade, HeapID heapId) {
    ArcTool *handle = GFL_ArcSystemCreateFileHandle(ARCID_BR_RES, heapId);

    BattleRecorderFade_LoadPlttArc(fade, handle, BattleRecorderResource_GetCommonObjPltt(work->color), 2, 0, 0x1c0,
                                   heapId);
    BattleRecorderFade_LoadPlttArc(fade, handle, BattleRecorderResource_GetCommonObjPltt(work->color), 3, 0, 0x1c0,
                                   heapId);
    BattleRecorderFade_LoadPlttArc(fade, handle, BattleRecorderResource_GetCommonBgPltt(work->color), 0, 0, 0, heapId);
    BattleRecorderFade_LoadPlttArc(fade, handle, BattleRecorderResource_GetCommonBgPltt(work->color), 1, 0, 0, heapId);
    BattleRecorderFade_LoadPlttArc(fade, handle, BattleRecorderResource_GetCommonFontPltt(work->color), 0, 0xe0, 0x20,
                                   heapId);
    BattleRecorderFade_LoadPlttArc(fade, handle, BattleRecorderResource_GetCommonFontPltt(work->color), 1, 0xe0, 0x20,
                                   heapId);
    GFL_ArcToolFree(handle);
}

static u16 BattleRecorderResource_GetCommonObjPltt(u32 color) {
    // GFL_ASSERT written out: the game prints the names this code had before, for sCommonOBJPalette (sc_common_obj_plt)
    if (!(color < NELEMS(sCommonOBJPalette))) {
        GFL_DebugAssertFail("", 0, "color < NELEMS(sc_common_obj_plt)");
    }
    return sCommonOBJPalette[color];
}

static u16 BattleRecorderResource_GetCommonBgPltt(u32 color) {
    // GFL_ASSERT written out: the game prints the names this code had before, for sCommonBgPalette (sc_common_bg_plt)
    if (!(color < NELEMS(sCommonBgPalette))) {
        GFL_DebugAssertFail("", 0, "color < NELEMS(sc_common_bg_plt)");
    }
    return sCommonBgPalette[color];
}

static u16 BattleRecorderResource_GetCommonFontPltt(u32 color) {
    // GFL_ASSERT written out: the game prints the names this code had before, for sCommonFontPalette
    // (sc_common_font_plt)
    if (!(color < NELEMS(sCommonFontPalette))) {
        GFL_DebugAssertFail("", 0, "color < NELEMS(sc_common_font_plt)");
    }
    return sCommonFontPalette[color];
}

static u16 BattleRecorderResource_GetFadeColorByColor(u32 color) {
    // GFL_ASSERT written out: the game prints the names this code had before, for sFadeColor (sc_fade_color)
    if (!(color < NELEMS(sFadeColor))) {
        GFL_DebugAssertFail("", 0, "color < NELEMS(sc_fade_color)");
    }
    return sFadeColor[color];
}
