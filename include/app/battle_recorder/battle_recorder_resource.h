#ifndef POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_RESOURCE_H
#define POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_RESOURCE_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "struct_decls.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"

// The Battle Recorder's resources (br_res.c): the font, the messages, the BG and OBJ graphics, and the color the
// player chose for it

// The color of the Global Link's modes, which the player can't choose
#define BATTLE_RECORDER_RESOURCE_COLOR_GLOBAL 1

// The cell actor resources that BattleRecorderResource_LoadOBJ loads. The buttons are for the main screen and then the
// sub screen
enum {
    BATTLE_RECORDER_RESOURCE_OBJ_BROWSE_BUTTON_M,
    BATTLE_RECORDER_RESOURCE_OBJ_BROWSE_BUTTON_S,
    BATTLE_RECORDER_RESOURCE_OBJ_MUSICAL_BUTTON_M,
    BATTLE_RECORDER_RESOURCE_OBJ_MUSICAL_BUTTON_S,
    BATTLE_RECORDER_RESOURCE_OBJ_SIDEBAR_M,
    BATTLE_RECORDER_RESOURCE_OBJ_SIDEBAR_S,
    BATTLE_RECORDER_RESOURCE_OBJ_MAX = 14,
};

// The graphics resources of a cell actor, as they are loaded
typedef struct {
    u32 cell;
    u32 character;
    u32 plt;
} BattleRecorderResourceObjData;

// isUseColor is FALSE in the Global Link's modes, which have their own color
BattleRecorderResource *BattleRecorderResource_Init(u32 color, BOOL isUseColor, HeapID heapId);
void BattleRecorderResource_Exit(BattleRecorderResource *p_work);
void BattleRecorderResource_LoadBG(BattleRecorderResource *p_work, u32 bgID, HeapID heapId);
void BattleRecorderResource_UnloadBG(BattleRecorderResource *p_work, u32 bgID);
void BattleRecorderResource_LoadOBJ(BattleRecorderResource *p_work, u32 objID, HeapID heapId);
void BattleRecorderResource_UnloadOBJ(BattleRecorderResource *p_work, u32 objID);
// Whether the resource is loaded, and if it is, its data
BOOL BattleRecorderResource_GetObjData(const BattleRecorderResource *p_work, u32 objID,
                                       BattleRecorderResourceObjData *p_data);
// The palettes of the player's color, for CELL_ACTOR_VRAM_MAIN or CELL_ACTOR_VRAM_SUB
void BattleRecorderResource_LoadCommonPltt(BattleRecorderResource *p_work, u32 vramType, HeapID heapId);
void BattleRecorderResource_UnloadCommonPltt(BattleRecorderResource *p_work, u32 vramType);
Font *BattleRecorderResource_GetFont(const BattleRecorderResource *p_work);
MessageData *BattleRecorderResource_GetMessageData(const BattleRecorderResource *p_work);
WordSet *BattleRecorderResource_GetWordSet(const BattleRecorderResource *p_work);
// The fade color of the player's color
u16 BattleRecorderResource_GetFadeColor(const BattleRecorderResource *p_work);
void BattleRecorderResource_SetColor(BattleRecorderResource *p_work, u32 color);
u32 BattleRecorderResource_GetColor(const BattleRecorderResource *p_work);
void BattleRecorderResource_LoadColorPlttToFade(BattleRecorderResource *p_work, BattleRecorderFade *fade,
                                                HeapID heapId);

#define BATTLE_RECORDER_POKEMON_SEARCH_BG_LETTER 0x14

#define BATTLE_RECORDER_POKEMON_SEARCH_BG_LIST 0x15

#define BATTLE_RECORDER_RESOURCE_BG_MUSICAL_SEND 0x17

#define BATTLE_RECORDER_RESOURCE_BG_MUSICAL_LOOK 0x16

#define BATTLE_RECORDER_RESOURCE_OBJ_BTLSUBWAY_BP 13

enum {
    BATTLE_RECORDER_RESOURCE_BG_COMMON_M = 0,
    BATTLE_RECORDER_RESOURCE_BG_COMMON_S = 1,
    BATTLE_RECORDER_RESOURCE_BG_TEXT = 2,
    BATTLE_RECORDER_RESOURCE_BG_MENU_BROWSE = 3,
    BATTLE_RECORDER_RESOURCE_BG_MENU_ONLINE = 4,
    BATTLE_RECORDER_RESOURCE_BG_RECORD_CONTROLS = 5,
    BATTLE_RECORDER_RESOURCE_BG_RECORD_INFO = 6,
    BATTLE_RECORDER_RESOURCE_BG_RECORD_INFO_SMALL_TEAM = 7,
    BATTLE_RECORDER_RESOURCE_BG_PROFILE = 8,
    BATTLE_RECORDER_RESOURCE_BG_BTLSUBWAY_MENU = 9,
    BATTLE_RECORDER_RESOURCE_BG_BTLSUBWAY_SINGLE = 10,
    BATTLE_RECORDER_RESOURCE_BG_BTLSUBWAY_DOUBLE = 11,
    BATTLE_RECORDER_RESOURCE_BG_BTLSUBWAY_MULTI = 12,
    BATTLE_RECORDER_RESOURCE_BG_BTLSUBWAY_WIFI = 13,
    BATTLE_RECORDER_RESOURCE_BG_BTLSUBWAY_TOP = 14,
    BATTLE_RECORDER_RESOURCE_BG_RANDOM_MATCH_MENU = 15,
    BATTLE_RECORDER_RESOURCE_BG_RANDOM_MATCH_RATING = 16,
    BATTLE_RECORDER_RESOURCE_BG_RANDOM_MATCH_RECORDS = 17,
    BATTLE_RECORDER_RESOURCE_BG_BATTLE_VIDEO_LIST = 24,
    BATTLE_RECORDER_RESOURCE_BG_BATTLE_VIDEO_SEARCH_MAIN = 25,
    BATTLE_RECORDER_RESOURCE_BG_BATTLE_VIDEO_SEARCH_MENU = 26,
    BATTLE_RECORDER_RESOURCE_BG_BATTLE_VIDEO_SEARCH_MODE = 27,
    BATTLE_RECORDER_RESOURCE_BG_BATTLE_VIDEO_SEARCH_AREA = 28,
    BATTLE_RECORDER_RESOURCE_BG_CODE_INPUT = 29,
    BATTLE_RECORDER_RESOURCE_BG_CONFIRM = 30,
};

enum {
    BATTLE_RECORDER_RESOURCE_OBJ_CONTROLS_S = 6,
    BATTLE_RECORDER_RESOURCE_OBJ_SCROLL_ARROW_M = 7,
    BATTLE_RECORDER_RESOURCE_OBJ_SCROLL_ARROW_S = 8,
    BATTLE_RECORDER_RESOURCE_OBJ_BALL_M = 9,
    BATTLE_RECORDER_RESOURCE_OBJ_BALL_S = 10,
    BATTLE_RECORDER_RESOURCE_OBJ_CODE_INPUT_CODE = 11,
    BATTLE_RECORDER_RESOURCE_OBJ_CODE_INPUT_CURSOR = 12,
};

#endif // POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_RESOURCE_H
