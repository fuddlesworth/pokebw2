#ifndef POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_BUTTON_DATA_H
#define POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_BUTTON_DATA_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// The Battle Recorder's menus and their buttons (br_btn_data.c)

// The menus. Five belong to the Battle Recorder in the bag, five to the Global Link's Battle Videos and two to its
// musical photos
enum {
    BATTLE_RECORDER_MENUID_BROWSE_TOP,
    BATTLE_RECORDER_MENUID_BROWSE_RECORD = 1,
    BATTLE_RECORDER_MENUID_BROWSE_OTHER = 2,
    BATTLE_RECORDER_MENUID_BROWSE_DELETE = 3,
    BATTLE_RECORDER_MENUID_BROWSE_DELETE_OTHER = 4,
    BATTLE_RECORDER_MENUID_GBV_TOP = 5,
    BATTLE_RECORDER_MENUID_GBV_BROWSE = 6,
    BATTLE_RECORDER_MENUID_GBV_LIST = 7,
    BATTLE_RECORDER_MENUID_GBV_UPLOAD_CONFIRM = 8,
    BATTLE_RECORDER_MENUID_GBV_EXIT_CONFIRM = 9,
    BATTLE_RECORDER_MENUID_MUSICAL_TOP = 10,
    BATTLE_RECORDER_MENUID_MUSICAL_EXIT_CONFIRM = 11,
    BATTLE_RECORDER_MENUID_MAX = 12,
};

// The parameters of a button
enum {
    BATTLE_RECORDER_BUTTON_DATA_PARAM_X,
    BATTLE_RECORDER_BUTTON_DATA_PARAM_Y,
    // The menu the button is in
    BATTLE_RECORDER_BUTTON_DATA_PARAM_MENUID,
    BATTLE_RECORDER_BUTTON_DATA_PARAM_MSGID,
    BATTLE_RECORDER_BUTTON_DATA_PARAM_ANMSEQ,
    // BR_BTN_TYPE_*
    BATTLE_RECORDER_BUTTON_DATA_PARAM_TYPE,
    // The menu or screen the button opens
    BATTLE_RECORDER_BUTTON_DATA_PARAM_DATA1,
    // A message the button shows, or the mode of its screen
    BATTLE_RECORDER_BUTTON_DATA_PARAM_DATA2,
    // Whether the button can be pressed
    BATTLE_RECORDER_BUTTON_DATA_PARAM_VALID,
    // What a button that can't be pressed does: 1 shows the message BATTLE_RECORDER_BUTTON_DATA_PARAM_UNVALID_DATA
    BATTLE_RECORDER_BUTTON_DATA_PARAM_UNVALID_TYPE,
    BATTLE_RECORDER_BUTTON_DATA_PARAM_UNVALID_DATA,
    // BR_BTN_VALID_TYPE_*
    BATTLE_RECORDER_BUTTON_DATA_PARAM_VALID_TYPE,
    BATTLE_RECORDER_BUTTON_DATA_PARAM_MAX,
};

// What a button does when pressed
enum {
    // Opens the menu BATTLE_RECORDER_BUTTON_DATA_PARAM_DATA1
    BATTLE_RECORDER_BUTTON_TYPE_SELECT,
    // Opens the menu BATTLE_RECORDER_BUTTON_DATA_PARAM_DATA1 and shows the message
    // BATTLE_RECORDER_BUTTON_DATA_PARAM_DATA2
    BATTLE_RECORDER_BUTTON_TYPE_MENU,
    // Returns to the menu before
    BATTLE_RECORDER_BUTTON_TYPE_RETURN,
    // Leaves the Battle Recorder
    BATTLE_RECORDER_BUTTON_TYPE_EXIT,
    // Starts the screen BATTLE_RECORDER_BUTTON_DATA_PARAM_DATA1
    BATTLE_RECORDER_BUTTON_TYPE_CHANGE_DISPLAY,
};

// What decides whether a button can be pressed: nothing, a saved video, or a saved musical photo
enum {
    BATTLE_RECORDER_BUTTON_VALID_TYPE_NONE,
    BATTLE_RECORDER_BUTTON_VALID_TYPE_MINE,
    BATTLE_RECORDER_BUTTON_VALID_TYPE_OTHER1,
    BATTLE_RECORDER_BUTTON_VALID_TYPE_OTHER2,
    BATTLE_RECORDER_BUTTON_VALID_TYPE_OTHER3,
    BATTLE_RECORDER_BUTTON_VALID_TYPE_MUSICAL,
};

typedef struct {
    u16 param[BATTLE_RECORDER_BUTTON_DATA_PARAM_MAX];
} BattleRecorderButtonData;

typedef struct {
    BattleRecorderRecordInfo *recordInfo;
} BattleRecorderButtonDataSetup;

BattleRecorderButtonDataSystem *BattleRecorderButtonData_Init(const BattleRecorderButtonDataSetup *cp_setup,
                                                              HeapID heapId);
void BattleRecorderButtonData_Exit(BattleRecorderButtonDataSystem *p_work);
const BattleRecorderButtonData *BattleRecorderButtonData_GetData(const BattleRecorderButtonDataSystem *cp_work,
                                                                 int menuID, u16 buttonID);
// The number of buttons of a menu, and the most any menu has
u16 BattleRecorderButtonData_GetNumber(const BattleRecorderButtonDataSystem *cp_work, int menuID);
u32 BattleRecorderButtonData_GetMaxNumber(const BattleRecorderButtonDataSystem *cp_work);
u16 BattleRecorderButtonData_GetParam(const BattleRecorderButtonData *cp_data, int paramID);
// The button's label, with the player's name for a saved video
StringBuf *BattleRecorderButtonData_CreateString(const BattleRecorderButtonDataSystem *cp_work,
                                                 const BattleRecorderButtonData *cp_data, MessageData *msg,
                                                 HeapID heapId);

enum {
    BATTLE_RECORDER_BUTTON_INVALID_TYPE_NONE = 0,
    BATTLE_RECORDER_BUTTON_INVALID_TYPE_INFO = 1,
};

#endif // POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_BUTTON_DATA_H
