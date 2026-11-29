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
    u32 common_obj_plt[2];
    BattleRecorderResourceObjData obj[BATTLE_RECORDER_RESOURCE_OBJ_MAX];
    BOOL obj_flag[BATTLE_RECORDER_RESOURCE_OBJ_MAX];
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
static const u32 sc_common_obj_plt[BATTLE_RECORDER_RESOURCE_COLOR_MAX] = { 0x4f, 0x16, 0x50, 0x51,
                                                                           0x52, 0x53, 0x5b, 0x60 };
static const u32 sc_common_bg_plt[BATTLE_RECORDER_RESOURCE_COLOR_MAX] = {
    0x4a, 0x18, 0x4b, 0x4c, 0x4d, 0x4e, 0x5a, 0x5f
};
static const u32 sc_common_font_plt[BATTLE_RECORDER_RESOURCE_COLOR_MAX] = { 0x40, 0x17, 0x41, 0x42,
                                                                            0x43, 0x44, 0x58, 0x5d };
static const u32 sc_fade_color[BATTLE_RECORDER_RESOURCE_COLOR_MAX] = { 0x1642, 0x7e05, 0x357f, 0x3def,
                                                                       0x031f, 0x00bc, 0x0131, 0x023f };

BattleRecorderResource *BattleRecorderResource_Init(u32 color, BOOL isUseColor, HeapID heapId) {
    BattleRecorderResource *p_work = GFL_HeapAllocate(heapId, sizeof(BattleRecorderResource), FALSE, "br_res.c", 96);

    MI_CpuFill8(p_work, 0, sizeof(BattleRecorderResource));
    p_work->isUseColor = isUseColor;
    if (p_work->isUseColor) {
        p_work->color = color;
        // The Global Link's color isn't one the player can choose
        if (p_work->color == BATTLE_RECORDER_RESOURCE_COLOR_GLOBAL) {
            p_work->color = 0;
        }
    } else {
        p_work->color = BATTLE_RECORDER_RESOURCE_COLOR_GLOBAL;
    }

    p_work->font = GFL_FontCreate(23, 0, 0, FALSE, heapId);
    p_work->msg = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_BATTLE_RECORDER, heapId);
    p_work->wordset = GFL_WordSetSystemCreate(8, 64, heapId);
    BattleRecorderResource_LoadCommonPltt(p_work, CELL_ACTOR_VRAM_MAIN, heapId);
    BattleRecorderResource_LoadCommonPltt(p_work, CELL_ACTOR_VRAM_SUB, heapId);
    return p_work;
}

void BattleRecorderResource_Exit(BattleRecorderResource *p_work) {
    BattleRecorderResource_UnloadCommonPltt(p_work, CELL_ACTOR_VRAM_MAIN);
    BattleRecorderResource_UnloadCommonPltt(p_work, CELL_ACTOR_VRAM_SUB);
    GFL_WordSetSystemFree(p_work->wordset);
    GFL_MessageDataFree(p_work->msg);
    GFL_FontFree(p_work->font);
    GFL_HeapFree(p_work);
}

void BattleRecorderResource_LoadBG(BattleRecorderResource *p_work, u32 bgID, HeapID heapId) {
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
    case BATTLE_RECORDER_RESOURCE_BG_BTLSUBWAY_MENU:
        GFL_BGSystemLoadArcNCGRStatic(handle, 33, 5, 0, 0, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(handle, 97, 5, 0, 0, FALSE, heapId);
        break;
    case BATTLE_RECORDER_RESOURCE_BG_BTLSUBWAY_SINGLE:
        GFL_BGSystemLoadArcNCGRStatic(handle, 33, 2, 0, 0, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(handle, 99, 2, 0, 0, FALSE, heapId);
        break;
    case BATTLE_RECORDER_RESOURCE_BG_BTLSUBWAY_DOUBLE:
        GFL_BGSystemLoadArcNCGRStatic(handle, 33, 2, 0, 0, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(handle, 100, 2, 0, 0, FALSE, heapId);
        break;
    case BATTLE_RECORDER_RESOURCE_BG_BTLSUBWAY_MULTI:
        GFL_BGSystemLoadArcNCGRStatic(handle, 33, 2, 0, 0, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(handle, 101, 2, 0, 0, FALSE, heapId);
        break;
    case BATTLE_RECORDER_RESOURCE_BG_BTLSUBWAY_WIFI:
        GFL_BGSystemLoadArcNCGRStatic(handle, 33, 2, 0, 0, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(handle, 102, 2, 0, 0, FALSE, heapId);
        break;
    case 19:
        GFL_BGSystemLoadArcNCGRStatic(handle, 107, 2, 0, 0, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(handle, 2, 2, 0, 0, FALSE, heapId);
        break;
    case BATTLE_RECORDER_RESOURCE_BG_BTLSUBWAY_TOP:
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
    case BATTLE_RECORDER_POKEMON_SEARCH_BG_LETTER:
        GFL_BGSystemLoadArcNCGRStatic(handle, 33, 5, 0, 0, FALSE, heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(handle, 31, 5, 0, 0, FALSE, heapId);
        break;
    case BATTLE_RECORDER_POKEMON_SEARCH_BG_LIST:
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

void BattleRecorderResource_UnloadBG(BattleRecorderResource *p_work, u32 bgID) {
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
    case BATTLE_RECORDER_RESOURCE_BG_BTLSUBWAY_MENU:
    case BATTLE_RECORDER_RESOURCE_BG_RANDOM_MATCH_MENU:
    case BATTLE_RECORDER_POKEMON_SEARCH_BG_LETTER:
    case BATTLE_RECORDER_POKEMON_SEARCH_BG_LIST:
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
    case BATTLE_RECORDER_RESOURCE_BG_BTLSUBWAY_SINGLE:
    case BATTLE_RECORDER_RESOURCE_BG_BTLSUBWAY_DOUBLE:
    case BATTLE_RECORDER_RESOURCE_BG_BTLSUBWAY_MULTI:
    case BATTLE_RECORDER_RESOURCE_BG_BTLSUBWAY_WIFI:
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

void BattleRecorderResource_LoadOBJ(BattleRecorderResource *p_work, u32 objID, HeapID heapId) {
    BattleRecorderResourceObjData *p_data = &p_work->obj[objID];
    ArcTool *handle;

    // clang-format off
    // GFL_ASSERT written out: the game prints the names this code had before, for p_work (p_wk)
    if (!(p_work->obj_flag[ objID ] == FALSE)) {
        GFL_DebugAssertFail("", 0, "p_wk->obj_flag[ objID ] == FALSE");
    }
    // clang-format on

    switch (objID) {
    case BATTLE_RECORDER_RESOURCE_OBJ_SIDEBAR_M:
        handle = GFL_ArcSystemCreateFileHandle(ARCID_BR_RES, heapId);
        p_data->plt = p_work->common_obj_plt[CELL_ACTOR_VRAM_MAIN];
        p_data->character = CellActorSystem_LoadChars(handle, 36, FALSE, CELL_ACTOR_VRAM_MAIN, heapId);
        p_data->cell = CellActorSystem_LoadCellAnims(handle, 21, 20, heapId);
        GFL_ArcToolFree(handle);
        break;
    case BATTLE_RECORDER_RESOURCE_OBJ_SIDEBAR_S:
        handle = GFL_ArcSystemCreateFileHandle(ARCID_BR_RES, heapId);
        p_data->plt = p_work->common_obj_plt[CELL_ACTOR_VRAM_SUB];
        p_data->character = CellActorSystem_LoadChars(handle, 36, FALSE, CELL_ACTOR_VRAM_SUB, heapId);
        p_data->cell = CellActorSystem_LoadCellAnims(handle, 21, 20, heapId);
        GFL_ArcToolFree(handle);
        break;
    case BATTLE_RECORDER_RESOURCE_OBJ_BROWSE_BUTTON_M:
        handle = GFL_ArcSystemCreateFileHandle(ARCID_BR_RES, heapId);
        p_data->plt = p_work->common_obj_plt[CELL_ACTOR_VRAM_MAIN];
        p_data->character = CellActorSystem_LoadChars(handle, 34, FALSE, CELL_ACTOR_VRAM_MAIN, heapId);
        p_data->cell = CellActorSystem_LoadCellAnims(handle, 9, 10, heapId);
        GFL_ArcToolFree(handle);
        break;
    case BATTLE_RECORDER_RESOURCE_OBJ_BROWSE_BUTTON_S:
        handle = GFL_ArcSystemCreateFileHandle(ARCID_BR_RES, heapId);
        p_data->plt = p_work->common_obj_plt[CELL_ACTOR_VRAM_SUB];
        p_data->character = CellActorSystem_LoadChars(handle, 34, FALSE, CELL_ACTOR_VRAM_SUB, heapId);
        p_data->cell = CellActorSystem_LoadCellAnims(handle, 9, 10, heapId);
        GFL_ArcToolFree(handle);
        break;
    case BATTLE_RECORDER_RESOURCE_OBJ_MUSICAL_BUTTON_M:
        handle = GFL_ArcSystemCreateFileHandle(ARCID_BR_RES, heapId);
        p_data->plt = p_work->common_obj_plt[CELL_ACTOR_VRAM_MAIN];
        p_data->character = CellActorSystem_LoadChars(handle, 63, FALSE, CELL_ACTOR_VRAM_MAIN, heapId);
        p_data->cell = CellActorSystem_LoadCellAnims(handle, 61, 62, heapId);
        GFL_ArcToolFree(handle);
        break;
    case BATTLE_RECORDER_RESOURCE_OBJ_MUSICAL_BUTTON_S:
        handle = GFL_ArcSystemCreateFileHandle(ARCID_BR_RES, heapId);
        p_data->plt = p_work->common_obj_plt[CELL_ACTOR_VRAM_SUB];
        p_data->character = CellActorSystem_LoadChars(handle, 63, FALSE, CELL_ACTOR_VRAM_SUB, heapId);
        p_data->cell = CellActorSystem_LoadCellAnims(handle, 61, 62, heapId);
        GFL_ArcToolFree(handle);
        break;
    case BATTLE_RECORDER_RESOURCE_OBJ_CONTROLS_S:
        handle = GFL_ArcSystemCreateFileHandle(ARCID_BR_RES, heapId);
        p_data->plt = p_work->common_obj_plt[CELL_ACTOR_VRAM_SUB];
        p_data->character = CellActorSystem_LoadChars(handle, 35, FALSE, CELL_ACTOR_VRAM_SUB, heapId);
        p_data->cell = CellActorSystem_LoadCellAnims(handle, 7, 8, heapId);
        GFL_ArcToolFree(handle);
        break;
    case BATTLE_RECORDER_RESOURCE_OBJ_SCROLL_ARROW_S:
        handle = GFL_ArcSystemCreateFileHandle(ARCID_BR_RES, heapId);
        p_data->plt = p_work->common_obj_plt[CELL_ACTOR_VRAM_SUB];
        p_data->character = CellActorSystem_LoadChars(handle, 86, FALSE, CELL_ACTOR_VRAM_SUB, heapId);
        p_data->cell = CellActorSystem_LoadCellAnims(handle, 85, 84, heapId);
        GFL_ArcToolFree(handle);
        break;
    case BATTLE_RECORDER_RESOURCE_OBJ_SCROLL_ARROW_M:
        handle = GFL_ArcSystemCreateFileHandle(ARCID_BR_RES, heapId);
        p_data->plt = p_work->common_obj_plt[CELL_ACTOR_VRAM_MAIN];
        p_data->character = CellActorSystem_LoadChars(handle, 86, FALSE, CELL_ACTOR_VRAM_MAIN, heapId);
        p_data->cell = CellActorSystem_LoadCellAnims(handle, 85, 84, heapId);
        GFL_ArcToolFree(handle);
        break;
    case BATTLE_RECORDER_RESOURCE_OBJ_CODE_INPUT_CODE:
        handle = GFL_ArcSystemCreateFileHandle(ARCID_BR_RES, heapId);
        p_data->plt = CellActorSystem_LoadPlttRange(handle, 19, CELL_ACTOR_VRAM_SUB, 0x80, 0, 1, heapId);
        p_data->character = CellActorSystem_LoadChars(handle, 15, FALSE, CELL_ACTOR_VRAM_SUB, heapId);
        p_data->cell = CellActorSystem_LoadCellAnims(handle, 16, 17, heapId);
        GFL_ArcToolFree(handle);
        break;
    case BATTLE_RECORDER_RESOURCE_OBJ_CODE_INPUT_CURSOR:
        handle = GFL_ArcSystemCreateFileHandle(ARCID_BR_RES, heapId);
        p_data->plt = CellActorSystem_LoadPlttRange(handle, 51, CELL_ACTOR_VRAM_SUB, 0xa0, 0, 1, heapId);
        p_data->character = CellActorSystem_LoadChars(handle, 50, FALSE, CELL_ACTOR_VRAM_SUB, heapId);
        p_data->cell = CellActorSystem_LoadCellAnims(handle, 48, 49, heapId);
        GFL_ArcToolFree(handle);
        break;
    case BATTLE_RECORDER_RESOURCE_OBJ_BALL_M:
        handle = GFL_ArcSystemCreateFileHandle(ARCID_BR_RES, heapId);
        p_data->plt = p_work->common_obj_plt[CELL_ACTOR_VRAM_MAIN];
        p_data->character = CellActorSystem_LoadChars(handle, 54, FALSE, CELL_ACTOR_VRAM_MAIN, heapId);
        p_data->cell = CellActorSystem_LoadCellAnims(handle, 52, 53, heapId);
        GFL_ArcToolFree(handle);
        break;
    case BATTLE_RECORDER_RESOURCE_OBJ_BALL_S:
        handle = GFL_ArcSystemCreateFileHandle(ARCID_BR_RES, heapId);
        p_data->plt = p_work->common_obj_plt[CELL_ACTOR_VRAM_SUB];
        p_data->character = CellActorSystem_LoadChars(handle, 54, FALSE, CELL_ACTOR_VRAM_SUB, heapId);
        p_data->cell = CellActorSystem_LoadCellAnims(handle, 52, 53, heapId);
        GFL_ArcToolFree(handle);
        break;
    case BATTLE_RECORDER_RESOURCE_OBJ_BTLSUBWAY_BP:
        handle = GFL_ArcSystemCreateFileHandle(ARCID_BR_RES, heapId);
        p_data->plt = p_work->common_obj_plt[CELL_ACTOR_VRAM_MAIN];
        p_data->cell = CellActorSystem_LoadCellAnims(handle, 41, 42, heapId);
        p_data->character = CellActorSystem_LoadChars(handle, 37, FALSE, CELL_ACTOR_VRAM_MAIN, heapId);
        GFL_ArcToolFree(handle);
        break;
    }
    p_work->obj_flag[objID] = TRUE;
}

// The sidebars' objects are only marked unloaded; their graphics stay in VRAM
void BattleRecorderResource_UnloadOBJ(BattleRecorderResource *p_work, u32 objID) {
    BattleRecorderResourceObjData *p_data = &p_work->obj[objID];

    switch (objID) {
    case BATTLE_RECORDER_RESOURCE_OBJ_CODE_INPUT_CODE:
    case BATTLE_RECORDER_RESOURCE_OBJ_CODE_INPUT_CURSOR:
        CellActorSystem_FreePltt(p_data->plt);
        CellActorSystem_FreeChars(p_data->character);
        CellActorSystem_FreeCellAnims(p_data->cell);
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
    case BATTLE_RECORDER_RESOURCE_OBJ_BTLSUBWAY_BP:
        CellActorSystem_FreeChars(p_data->character);
        CellActorSystem_FreeCellAnims(p_data->cell);
        break;
    }
    p_work->obj_flag[objID] = FALSE;
}

BOOL BattleRecorderResource_GetObjData(const BattleRecorderResource *p_work, u32 objID,
                                       BattleRecorderResourceObjData *p_data) {
    if (p_work->obj_flag[objID]) {
        *p_data = p_work->obj[objID];
    }
    return p_work->obj_flag[objID];
}

void BattleRecorderResource_LoadCommonPltt(BattleRecorderResource *p_work, u32 vramType, HeapID heapId) {
    ArcTool *handle = GFL_ArcSystemCreateFileHandle(ARCID_BR_RES, heapId);

    p_work->common_obj_plt[vramType] = CellActorSystem_LoadPlttRange(
        handle, BattleRecorderResource_GetCommonObjPltt(p_work->color), vramType, 0, 0, 13, heapId);
    if (vramType == CELL_ACTOR_VRAM_MAIN) {
        GFL_G2DIOLoadArcNCLRDefault(handle, BattleRecorderResource_GetCommonBgPltt(p_work->color), 0, 0, 0, heapId);
        GFL_G2DIOLoadArcNCLRDefault(handle, BattleRecorderResource_GetCommonFontPltt(p_work->color), 0, 0x1c0, 0x20,
                                    heapId);
    } else {
        GFL_G2DIOLoadArcNCLRDefault(handle, BattleRecorderResource_GetCommonBgPltt(p_work->color), 4, 0, 0, heapId);
        GFL_G2DIOLoadArcNCLRDefault(handle, BattleRecorderResource_GetCommonFontPltt(p_work->color), 4, 0x1c0, 0x20,
                                    heapId);
    }
    GFL_ArcToolFree(handle);
}

void BattleRecorderResource_UnloadCommonPltt(BattleRecorderResource *p_work, u32 vramType) {
    CellActorSystem_FreePltt(p_work->common_obj_plt[vramType]);
    p_work->common_obj_plt[vramType] = 0xffffffff;
}

Font *BattleRecorderResource_GetFont(const BattleRecorderResource *p_work) {
    return p_work->font;
}

MessageData *BattleRecorderResource_GetMessageData(const BattleRecorderResource *p_work) {
    return p_work->msg;
}

WordSet *BattleRecorderResource_GetWordSet(const BattleRecorderResource *p_work) {
    return p_work->wordset;
}

u16 BattleRecorderResource_GetFadeColor(const BattleRecorderResource *p_work) {
    return BattleRecorderResource_GetFadeColorByColor(p_work->color);
}

void BattleRecorderResource_SetColor(BattleRecorderResource *p_work, u32 color) {
    p_work->color = color;
}

u32 BattleRecorderResource_GetColor(const BattleRecorderResource *p_work) {
    return p_work->color;
}

// Loads the palettes of the color into the fade's buffers, to change the color with a fade
void BattleRecorderResource_LoadColorPlttToFade(BattleRecorderResource *p_work, BattleRecorderFade *fade,
                                                HeapID heapId) {
    ArcTool *handle = GFL_ArcSystemCreateFileHandle(ARCID_BR_RES, heapId);

    BattleRecorderFade_LoadPlttArc(fade, handle, BattleRecorderResource_GetCommonObjPltt(p_work->color), 2, 0, 0x1c0,
                                   heapId);
    BattleRecorderFade_LoadPlttArc(fade, handle, BattleRecorderResource_GetCommonObjPltt(p_work->color), 3, 0, 0x1c0,
                                   heapId);
    BattleRecorderFade_LoadPlttArc(fade, handle, BattleRecorderResource_GetCommonBgPltt(p_work->color), 0, 0, 0,
                                   heapId);
    BattleRecorderFade_LoadPlttArc(fade, handle, BattleRecorderResource_GetCommonBgPltt(p_work->color), 1, 0, 0,
                                   heapId);
    BattleRecorderFade_LoadPlttArc(fade, handle, BattleRecorderResource_GetCommonFontPltt(p_work->color), 0, 0xe0, 0x20,
                                   heapId);
    BattleRecorderFade_LoadPlttArc(fade, handle, BattleRecorderResource_GetCommonFontPltt(p_work->color), 1, 0xe0, 0x20,
                                   heapId);
    GFL_ArcToolFree(handle);
}

static u16 BattleRecorderResource_GetCommonObjPltt(u32 color) {
    GFL_ASSERT(color < NELEMS(sc_common_obj_plt));
    return sc_common_obj_plt[color];
}

static u16 BattleRecorderResource_GetCommonBgPltt(u32 color) {
    GFL_ASSERT(color < NELEMS(sc_common_bg_plt));
    return sc_common_bg_plt[color];
}

static u16 BattleRecorderResource_GetCommonFontPltt(u32 color) {
    GFL_ASSERT(color < NELEMS(sc_common_font_plt));
    return sc_common_font_plt[color];
}

static u16 BattleRecorderResource_GetFadeColorByColor(u32 color) {
    GFL_ASSERT(color < NELEMS(sc_fade_color));
    return sc_fade_color[color];
}
