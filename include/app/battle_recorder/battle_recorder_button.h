#ifndef POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_BUTTON_H
#define POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_BUTTON_H

#include "types.h"
#include "app/battle_recorder/battle_recorder_resource.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "struct_decls.h"
#include "system/ui/ui_bmp_oam.h"
#include "system/ui/ui_print_system.h"

// The Battle Recorder's menu buttons (br_btn.c), and the button objects its screens use

#define BATTLE_RECORDER_BUTTON_SYSTEM_STACK_MAX 6

typedef struct {
    u16 menuID;
    u16 buttonID;
} BattleRecorderButtonStack;

// The menus that were open, kept while another screen runs
typedef struct {
    BattleRecorderButtonStack stack[BATTLE_RECORDER_BUTTON_SYSTEM_STACK_MAX];
    u32 stack_number;
} BattleRecorderButtonRecovery;

// What BattleRecorderButtonSystem_GetInput returns once a button has been pressed
enum {
    BATTLE_RECORDER_BUTTON_INPUT_NONE,
    // A button that starts a screen
    BATTLE_RECORDER_BUTTON_INPUT_SELECT,
    // The button that leaves the Battle Recorder
    BATTLE_RECORDER_BUTTON_INPUT_EXIT,
};

// A button: a cell actor with its label in a bitmap OAM
struct BrBtn {
    CellActor *cellActorWork;
    BmpOamActor *oam;
    GFLBitmap *bmp;
    u32 paddingC;
    u32 display;
    u32 width;
};

BrBtnSys *BattleRecorderButtonSystem_Init(int menuID, CellActorUnit *unit, BrRes *res, BrRecordInfo *recordInfo,
                                          BattleRecorderButtonRecovery *recovery, BrBallEffect *ballEffect,
                                          HeapID heapId);
void BattleRecorderButtonSystem_Exit(BrBtnSys *p_work);
void BattleRecorderButtonSystem_Main(BrBtnSys *p_work);
// BR_BTN_INPUT_*, with the pressed button's BATTLE_RECORDER_BUTTON_DATA_PARAM_DATA1 and DATA2
u32 BattleRecorderButtonSystem_GetInput(const BrBtnSys *cp_work, u32 *p_data1, u32 *p_data2);
BOOL BattleRecorderButtonSystem_IsBusy(const BrBtnSys *cp_work);
u32 BattleRecorderButtonSystem_GetExitResult(const BrBtnSys *cp_work);

// A button labelled with the message messageID of msg
BrBtn *BattleRecorderButton_InitEx(const CellActorSetup *setup, u16 messageID, u16 width, u32 display,
                                   CellActorUnit *unit, BmpOamSys *bmpoam, Font *font, MsgData *msg,
                                   const BattleRecorderResourceObjData *obj, HeapID heapId);
BrBtn *BattleRecorderButton_Init(const CellActorSetup *setup, const StrBuf *str, u16 width, u32 display,
                                 CellActorUnit *unit, BmpOamSys *bmpoam, Font *font,
                                 const BattleRecorderResourceObjData *obj, HeapID heapId);
void BattleRecorderButton_Exit(BrBtn *p_work);
// Whether the touch is on the button, playing the press sound if it is
BOOL BattleRecorderButton_GetTrg(const BrBtn *cp_work, u32 x, u32 y);
BOOL BattleRecorderButton_GetHit(const BrBtn *cp_work, u32 x, u32 y);

#endif // POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_BUTTON_H
