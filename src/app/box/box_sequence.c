// The ROM names this file box2_seq.c.
#include "types.h"
#include "app/box/box_bg_window_frame.h"
#include "app/box/box_bmp.h"
#include "app/box/box_main.h"
#include "app/box/box_obj.h"
#include "app/box/box_sequence.h"
#include "app/box/box_ui.h"
#include "app/ui/ui_scene.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "constants/sound.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_tcb.h"
#include "nitro/gx.h"
#include "nitro/math.h"
#include "pml/pml_item.h"
#include "pml/pml_pokemon_party.h"
#include "system/save_data/save_data_bag.h"
#include "system/save_data/save_data_box.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_bg_window_frame.h"
#include "system/ui/ui_cursor_move.h"
#include "system/ui/ui_palette_anim.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_wipe.h"
#include "text/system/box.h"

// The PC box's sequences: one function per state of the box, run each frame by Box2Sequence_Main, each returning the
// next state. Names are ours

typedef int (*Box2SequenceFunction)(Box2SystemWork *syswk);

// What the yes/no menu's answers run, by the question asked
typedef struct {
    Box2SequenceFunction yes;
    Box2SequenceFunction no;
} Box2YesNoFuncs;

// The sub procs, with the state after each
typedef struct {
    Box2SequenceFunction call;
    Box2SequenceFunction exit;
    int nextSequence;
} Box2SubProc;

// Phases of Box2Sequence_OpenMenu.
enum {
    BOX2_OPEN_MENU_SHOW_MENU = 0,
    BOX2_OPEN_MENU_RESUME = 1,
};

// Phases of Box2Sequence_ArrangeMoveStart, Box2Sequence_RangeStart.
enum {
    BOX2_START_BOX_MOVE_CLOSE_MENU = 0,
    BOX2_START_BOX_MOVE_OPEN_BOX_LIST = 1,
    BOX2_START_BOX_MOVE_READY = 2,
};

// Phases of Box2Sequence_ArrangeMovePartyStart, Box2Sequence_RangePartyOut.
enum {
    BOX2_START_PARTY_MOVE_CLOSE_MENU = 0,
    BOX2_START_PARTY_MOVE_OPEN_PARTY = 1,
    BOX2_START_PARTY_MOVE_READY = 2,
};

// Phases of Box2Sequence_ArrangeMovePartyOut, Box2Sequence_RangePartyAway.
enum {
    BOX2_MOVE_TO_PARTY_CLOSE_BOX_LIST = 0,
    BOX2_MOVE_TO_PARTY_OPEN_PARTY = 1,
    BOX2_MOVE_TO_PARTY_READY = 2,
};

// Phases of Box2Sequence_RangePartyIn, Box2Sequence_MovePartyIn.
enum {
    BOX2_QUICK_PARTY_IN_PREPARE = 0,
    BOX2_QUICK_PARTY_IN_CHECK_AND_SLIDE = 1,
    BOX2_QUICK_PARTY_IN_READY = 2,
};

// Phases of Box2Sequence_RangePartySwitch, Box2Sequence_MovePartySwitch.
enum {
    BOX2_QUICK_PARTY_SWITCH_PREPARE = 0,
    BOX2_QUICK_PARTY_SWITCH_RESUME_PARTY = 1,
    BOX2_QUICK_PARTY_SWITCH_RESUME_TRAY = 2,
};

// Phases of Box2Sequence_RangePartyClose, Box2Sequence_MovePartyClose.
enum {
    BOX2_QUICK_PARTY_CLOSE_CLOSE_PARTY = 0,
    BOX2_QUICK_PARTY_CLOSE_OPEN_BOX_LIST = 1,
    BOX2_QUICK_PARTY_CLOSE_READY = 2,
};

// Phases of Box2Sequence_ArrangePartyOut, Box2Sequence_ArrangeBoxPartyOut.
enum {
    BOX2_MENU_PARTY_OUT_OPEN_PARTY = 0,
    BOX2_MENU_PARTY_OUT_READY = 1,
};

// Phases of Box2Sequence_ArrangePartyAway, Box2Sequence_ArrangeBoxPartyAway.
enum {
    BOX2_MENU_PARTY_AWAY_CLOSE_PARTY = 0,
    BOX2_MENU_PARTY_AWAY_READY = 1,
};

// Phases of Box2Sequence_WithdrawCheckParty.
enum {
    BOX2_WITHDRAW_CHECK_CLOSE_MENU = 0,
    BOX2_WITHDRAW_CHECK_CHECK_CAPACITY = 1,
};

// Phases of Box2Sequence_WithdrawTake.
enum {
    BOX2_WITHDRAW_TAKE_OPEN_PARTY = 0,
    BOX2_WITHDRAW_TAKE_MOVE_POKEMON = 1,
    BOX2_WITHDRAW_TAKE_COMMIT_AND_CLOSE_PARTY = 2,
    BOX2_WITHDRAW_TAKE_READY = 3,
};

// Phases of Box2Sequence_DepositPickParty.
enum {
    BOX2_DEPOSIT_PICK_CLOSE_MENU = 0,
    BOX2_DEPOSIT_PICK_CHECK_DEPOSIT = 1,
    BOX2_DEPOSIT_PICK_HIDE_PARTY = 2,
    BOX2_DEPOSIT_PICK_POSITION_CURSOR = 3,
    BOX2_DEPOSIT_PICK_CHOOSE_BOX = 4,
};

// Phases of Box2Sequence_DepositPut.
enum {
    BOX2_DEPOSIT_PUT_POSITION_CURSOR = 0,
    BOX2_DEPOSIT_PUT_REOPEN_PARTY = 1,
    BOX2_DEPOSIT_PUT_RETURN_POKEMON = 2,
    BOX2_DEPOSIT_PUT_SHOW_PARTY = 3,
    BOX2_DEPOSIT_PUT_PLACE_POKEMON = 4,
    BOX2_DEPOSIT_PUT_COMMIT = 5,
    BOX2_DEPOSIT_PUT_CANCEL = 6,
    BOX2_DEPOSIT_PUT_READY = 7,
};

// Phases of Box2Sequence_ItemPartyIn.
enum {
    BOX2_ITEM_PARTY_IN_PREPARE = 0,
    BOX2_ITEM_PARTY_IN_OPEN_PARTY = 1,
    BOX2_ITEM_PARTY_IN_READY = 2,
};

// Phases of Box2Sequence_ItemPartyAway.
enum {
    BOX2_ITEM_PARTY_AWAY_CLOSE_PARTY = 0,
    BOX2_ITEM_PARTY_AWAY_READY = 1,
};

// Phases of Box2Sequence_ItemPartyReturn.
enum {
    BOX2_ITEM_PARTY_RETURN_HIDE_ICON = 0,
    BOX2_ITEM_PARTY_RETURN_WAIT_ICON_HIDE = 1,
};

// Phases of Box2Sequence_DreamWorldPick.
enum {
    BOX2_DREAM_WORLD_PICK_CLOSE_MENU = 0,
    BOX2_DREAM_WORLD_PICK_CHECK_ELIGIBILITY = 1,
};

// Phases of Box2Sequence_TakeItem.
enum {
    BOX2_TAKE_ITEM_CHECK_ITEM = 0,
    BOX2_TAKE_ITEM_MAIL_ERROR = 1,
    BOX2_TAKE_ITEM_EGG_ERROR = 2,
    BOX2_TAKE_ITEM_BATTLE_BOX_LOCKED_ERROR = 3,
};

// Phases of Box2Sequence_MarkingOpen.
enum {
    BOX2_OPEN_MARKINGS_CLOSE_MENU = 0,
    BOX2_OPEN_MARKINGS_OPEN_MARKINGS = 1,
    BOX2_OPEN_MARKINGS_READY = 2,
};

// Phases of Box2Sequence_ReleaseCheck.
enum {
    BOX2_RELEASE_CHECK_CLOSE_MENU = 0,
    BOX2_RELEASE_CHECK_CHECK_ELIGIBILITY = 1,
};

// Phases of Box2Sequence_ReleaseDo.
enum {
    BOX2_RELEASE_POKEMON_PRINT_RELEASED = 0,
    BOX2_RELEASE_POKEMON_PRINT_BYE = 1,
    BOX2_RELEASE_POKEMON_CLEAR_POKEMON = 2,
    BOX2_RELEASE_POKEMON_FINISH_PARTY_SORT = 3,
};

// Phases of Box2Sequence_ReleaseMoveLocked.
enum {
    BOX2_RELEASE_BLOCKED_RESTORE_SIZE = 0,
    BOX2_RELEASE_BLOCKED_EXPLAIN_BLOCK = 1,
    BOX2_RELEASE_BLOCKED_RETURN_TO_MENU = 2,
};

// Phases of Box2Sequence_BoxMenuOpen.
enum {
    BOX2_OPEN_BOX_MENU_CLOSE_OLD_MENU = 0,
    BOX2_OPEN_BOX_MENU_OPEN_MENU = 1,
    BOX2_OPEN_BOX_MENU_READY = 2,
};

// Phases of Box2Sequence_BoxMenuClose.
enum {
    BOX2_CLOSE_BOX_MENU_CLOSE_MENU = 0,
    BOX2_CLOSE_BOX_MENU_RESTORE_CURSOR = 1,
};

// Phases of Box2Sequence_BoxJumpOpen.
enum {
    BOX2_OPEN_BOX_JUMP_CLOSE_MENU = 0,
    BOX2_OPEN_BOX_JUMP_OPEN_BOX_LIST = 1,
    BOX2_OPEN_BOX_JUMP_READY = 2,
};

// Phases of Box2Sequence_BoxJumpClose.
enum {
    BOX2_CLOSE_BOX_JUMP_CLOSE_BOX_LIST = 0,
    BOX2_CLOSE_BOX_JUMP_RESTORE_CURSOR = 1,
};

// Phases of Box2Sequence_WallpaperMenuOpen.
enum {
    BOX2_OPEN_WALLPAPER_MENU_CLOSE_OLD_MENU = 0,
    BOX2_OPEN_WALLPAPER_MENU_OPEN_MENU = 1,
    BOX2_OPEN_WALLPAPER_MENU_READY = 2,
};

// Phases of Box2Sequence_WallpaperChange.
enum {
    BOX2_CHANGE_WALLPAPER_FADE_OUT = 0,
    BOX2_CHANGE_WALLPAPER_APPLY_WALLPAPER = 1,
    BOX2_CHANGE_WALLPAPER_FADE_IN = 2,
    BOX2_CHANGE_WALLPAPER_READY = 3,
};

// Why a party Pokemon cannot be deposited.
enum {
    BOX2_DEPOSIT_ALLOWED = 0,
    BOX2_DEPOSIT_LAST_BATTLER = 1,
    BOX2_DEPOSIT_MAIL = 2,
};

static int Box2Sequence_Init(Box2SystemWork *syswk);
static int Box2Sequence_Release(Box2SystemWork *syswk);
static int Box2Sequence_Wipe(Box2SystemWork *syswk);
static int Box2Sequence_PaletteFade(Box2SystemWork *syswk);
static int Box2Sequence_Wait(Box2SystemWork *syswk);
static int Box2Sequence_VFunction(Box2SystemWork *syswk);
static int Box2Sequence_TrgWait(Box2SystemWork *syswk);
static int Box2Sequence_YesNumber(Box2SystemWork *syswk);
static int Box2Sequence_ButtonAnim(Box2SystemWork *syswk);
static int Box2Sequence_SubProcCall(Box2SystemWork *syswk);
static int Box2Sequence_SubProcMain(Box2SystemWork *syswk);
static int Box2Sequence_Start(Box2SystemWork *syswk);
static int Box2Sequence_StartWait(Box2SystemWork *syswk);
static int Box2Sequence_PokemonMoveEnd(Box2SystemWork *syswk);
static int Box2Sequence_OpenMenu(Box2SystemWork *syswk);
static int Box2Sequence_BoxListScrollTouch(Box2SystemWork *syswk);
static int Box2Sequence_LeaveState(Box2SystemWork *syswk);
static int Box2Sequence_ArrangeMain(Box2SystemWork *syswk);
static int Box2Sequence_ArrangeMoveToBoxList(Box2SystemWork *syswk);
static int Box2Sequence_ArrangeMenuClose(Box2SystemWork *syswk);
static int Box2Sequence_ArrangeMoveStart(Box2SystemWork *syswk);
static int Box2Sequence_ArrangeMoveMain(Box2SystemWork *syswk);
static int Box2Sequence_ArrangeMovePartyStart(Box2SystemWork *syswk);
static int Box2Sequence_ArrangeMoveEnd(Box2SystemWork *syswk);
static int Box2Sequence_ArrangeMoveErrClose(Box2SystemWork *syswk);
static int Box2Sequence_ArrangeMovePartyOut(Box2SystemWork *syswk);
static int Box2Sequence_RangeStart(Box2SystemWork *syswk);
static int Box2Sequence_RangeMain(Box2SystemWork *syswk);
static int Box2Sequence_RangePartyOut(Box2SystemWork *syswk);
static int Box2Sequence_RangeMoveEnd(Box2SystemWork *syswk);
static int Box2Sequence_RangeMoveErrClose(Box2SystemWork *syswk);
static int Box2Sequence_RangePartyAway(Box2SystemWork *syswk);
static int Box2Sequence_RangePartyIn(Box2SystemWork *syswk);
static int Box2Sequence_RangePartyMain(Box2SystemWork *syswk);
static int Box2Sequence_RangePartySwitch(Box2SystemWork *syswk);
static int Box2Sequence_RangePartyClose(Box2SystemWork *syswk);
static int Box2Sequence_ArrangePartyOut(Box2SystemWork *syswk);
static int Box2Sequence_ArrangePartyMain(Box2SystemWork *syswk);
static int Box2Sequence_ArrangePartyAway(Box2SystemWork *syswk);
static int Box2Sequence_ArrangePartyMenuClose(Box2SystemWork *syswk);
static int Box2Sequence_ArrangePartyMoveEnd(Box2SystemWork *syswk);
static int Box2Sequence_MovePartyIn(Box2SystemWork *syswk);
static int Box2Sequence_MovePartyMain(Box2SystemWork *syswk);
static int Box2Sequence_MovePartySwitch(Box2SystemWork *syswk);
static int Box2Sequence_MovePartyClose(Box2SystemWork *syswk);
static int Box2Sequence_ArrangeBoxMain(Box2SystemWork *syswk);
static int Box2Sequence_ArrangeBoxMoveEnd(Box2SystemWork *syswk);
static int Box2Sequence_ArrangeBoxMenuClose(Box2SystemWork *syswk);
static int Box2Sequence_ArrangeBoxPartyOut(Box2SystemWork *syswk);
static int Box2Sequence_ArrangeBoxPartyMain(Box2SystemWork *syswk);
static int Box2Sequence_ArrangeBoxPartyAway(Box2SystemWork *syswk);
static int Box2Sequence_ArrangeBoxPartyMenuClose(Box2SystemWork *syswk);
static int Box2Sequence_ArrangeBoxPartyMoveEnd(Box2SystemWork *syswk);
static int Box2Sequence_SubProcReturn(Box2SystemWork *syswk);
static int Box2Sequence_WithdrawMain(Box2SystemWork *syswk);
static int Box2Sequence_WithdrawMenuClose(Box2SystemWork *syswk);
static int Box2Sequence_WithdrawCheckParty(Box2SystemWork *syswk);
static int Box2Sequence_WithdrawTake(Box2SystemWork *syswk);
static int Box2Sequence_WithdrawEnd(Box2SystemWork *syswk);
static int Box2Sequence_DepositPartyMain(Box2SystemWork *syswk);
static int Box2Sequence_DepositPartyMenuClose(Box2SystemWork *syswk);
static int Box2Sequence_DepositPartyReturn(Box2SystemWork *syswk);
static int Box2Sequence_DepositPickParty(Box2SystemWork *syswk);
static int Box2Sequence_DepositPickBox(Box2SystemWork *syswk);
static int Box2Sequence_DepositPut(Box2SystemWork *syswk);
static int Box2Sequence_DepositFullClose(Box2SystemWork *syswk);
static int Box2Sequence_DepositEnd(Box2SystemWork *syswk);
static int Box2Sequence_ItemMain(Box2SystemWork *syswk);
static int Box2Sequence_ItemMenuClose(Box2SystemWork *syswk);
static int Box2Sequence_ItemToBag(Box2SystemWork *syswk);
static int Box2Sequence_ItemHideIcon(Box2SystemWork *syswk);
static int Box2Sequence_ItemBack(Box2SystemWork *syswk);
static int Box2Sequence_ItemBackToMenu(Box2SystemWork *syswk);
static int Box2Sequence_ItemPartyIn(Box2SystemWork *syswk);
static int Box2Sequence_ItemPartyOutMain(Box2SystemWork *syswk);
static int Box2Sequence_ItemPartyAway(Box2SystemWork *syswk);
static int Box2Sequence_ItemDropKey(Box2SystemWork *syswk);
static int Box2Sequence_ItemDropTouch(Box2SystemWork *syswk);
static int Box2Sequence_ItemMailClose(Box2SystemWork *syswk);
static int Box2Sequence_ItemDropKeyPartyOut(Box2SystemWork *syswk);
static int Box2Sequence_ItemPartyMain(Box2SystemWork *syswk);
static int Box2Sequence_ItemPartyMenuClose(Box2SystemWork *syswk);
static int Box2Sequence_ItemPartyDrop(Box2SystemWork *syswk);
static int Box2Sequence_ItemPartySwap(Box2SystemWork *syswk);
static int Box2Sequence_ItemPartyReturn(Box2SystemWork *syswk);
static int Box2Sequence_DreamWorldMain(Box2SystemWork *syswk);
static int Box2Sequence_DreamWorldMenuOpened(Box2SystemWork *syswk);
static int Box2Sequence_DreamWorldPick(Box2SystemWork *syswk);
static int Box2Sequence_DreamWorldMenuClose(Box2SystemWork *syswk);
static int Box2Sequence_CallPokemonStatus(Box2SystemWork *syswk);
static int Box2Sequence_TakeItem(Box2SystemWork *syswk);
static int Box2Sequence_CallBoxSearch(Box2SystemWork *syswk);
static int Box2Sequence_SummaryReturn(Box2SystemWork *syswk);
static int Box2Sequence_NameInputReturn(Box2SystemWork *syswk);
static int Box2Sequence_BagReturn(Box2SystemWork *syswk);
static int Box2Sequence_BoxSearchReturn(Box2SystemWork *syswk);
static int Box2Sequence_GivenItemMessage(Box2SystemWork *syswk);
static int Box2Sequence_MarkingOpen(Box2SystemWork *syswk);
static int Box2Sequence_MarkingMain(Box2SystemWork *syswk);
static int Box2Sequence_MarkingClose(Box2SystemWork *syswk);
static int Box2Sequence_MarkingCursorMoveEnd(Box2SystemWork *syswk);
static int Box2Sequence_ReleaseCheck(Box2SystemWork *syswk);
static int Box2Sequence_ReleaseCheckMoves(Box2SystemWork *syswk);
static int Box2Sequence_ReleaseDo(Box2SystemWork *syswk);
static int Box2Sequence_ReleaseMoveLocked(Box2SystemWork *syswk);
static int Box2Sequence_BoxMenuOpen(Box2SystemWork *syswk);
static int Box2Sequence_BoxMenuMain(Box2SystemWork *syswk);
static int Box2Sequence_BoxMenuClose(Box2SystemWork *syswk);
static int Box2Sequence_BoxJumpOpen(Box2SystemWork *syswk);
static int Box2Sequence_BoxJumpMain(Box2SystemWork *syswk);
static int Box2Sequence_BoxJumpClose(Box2SystemWork *syswk);
static int Box2Sequence_BoxJumpReturn(Box2SystemWork *syswk);
static int Box2Sequence_WallpaperMenuOpen(Box2SystemWork *syswk);
static int Box2Sequence_WallpaperMenuMain(Box2SystemWork *syswk);
static int Box2Sequence_WallpaperChange(Box2SystemWork *syswk);
static int Box2Sequence_CallNameInput(Box2SystemWork *syswk);
static int Box2Sequence_AskContinue(Box2SystemWork *syswk);
static int Box2Sequence_YesTakeItem(Box2SystemWork *syswk);
static int Box2Sequence_YesRelease(Box2SystemWork *syswk);
static int Box2Sequence_NoRelease(Box2SystemWork *syswk);
static int Box2Sequence_YesItemToBag(Box2SystemWork *syswk);
static int Box2Sequence_Leave(Box2SystemWork *syswk);
static int Box2Sequence_ReturnToMain(Box2SystemWork *syswk);
static int Box2Sequence_YesDreamWorldPick(Box2SystemWork *syswk);
static int Box2Sequence_NoDreamWorldPick(Box2SystemWork *syswk);
static int Box2Sequence_NoBackToMenu(Box2SystemWork *syswk);

static int Box2Sequence_Goto(Box2SystemWork *syswk, int seq);
static int Box2Sequence_WipeIn(Box2SystemWork *syswk, int nextSequence);
static int Box2Sequence_RunRequestedVFunction(Box2SystemWork *syswk, int seq);
static int Box2Sequence_PokemonMoveEndTo(Box2SystemWork *syswk, int seq);
static int Box2Sequence_OpenYesNumber(Box2SystemWork *syswk, u32 type);
static int Box2Sequence_AnimFrameButton(Box2SystemWork *syswk, u32 frame, int seq);
static int Box2Sequence_AnimActorButton(Box2SystemWork *syswk, u32 id, u32 anim, int seq);
static int Box2Sequence_AnimMarkButton(Box2SystemWork *syswk, u32 button, int seq);
static int Box2Sequence_WipeOutCallSubProc(Box2SystemWork *syswk, u32 type);
static int Box2Sequence_ArrangeGiveItemReturn(Box2SystemWork *syswk);
static int Box2Sequence_ItemGiveItemReturn(Box2SystemWork *syswk);
static int Box2Sequence_BattleBoxGiveItemReturn(Box2SystemWork *syswk);
static int Box2Sequence_WithdrawSummaryReturn(Box2SystemWork *syswk);
static int Box2Sequence_DepositSummaryReturn(Box2SystemWork *syswk);
static int Box2Sequence_ArrangeSummaryReturn(Box2SystemWork *syswk);
static int Box2Sequence_BattleBoxSummaryReturn(Box2SystemWork *syswk);
static int Box2Sequence_ArrangeMoveSummaryReturn(Box2SystemWork *syswk);
static int Box2Sequence_BattleBoxMoveSummaryReturn(Box2SystemWork *syswk);
static int Box2Sequence_ScrollTrayLeft(Box2SystemWork *syswk, u32 frameOut, int seq);
static int Box2Sequence_ScrollTrayRight(Box2SystemWork *syswk, u32 frameOut, int seq);
static int Box2Sequence_ArrangePickUpTouched(Box2SystemWork *syswk, u32 pos);
static int Box2Sequence_ArrangePartyPickUpTouched(Box2SystemWork *syswk, u32 pos);
static int Box2Sequence_ArrangeBoxPartyPickUpTouched(Box2SystemWork *syswk, u32 pos);
static int Box2Sequence_DepositPickUpTouched(Box2SystemWork *syswk, u32 pos);
static int Box2Sequence_OpenPartyPokemonMenu(Box2SystemWork *syswk, u32 pos, int seq);
static int Box2Sequence_MovePartyPickUpTouched(Box2SystemWork *syswk, u32 pos);
static int Box2Sequence_WithdrawPickUpTouched(Box2SystemWork *syswk, u32 pos);
static int Box2Sequence_OpenPokemonMenu(Box2SystemWork *syswk, u32 pos, int seq);
static int Box2Sequence_ArrangePickUpKey(Box2SystemWork *syswk, u32 pos);
static void AllocPokemonMoveWork(Box2SystemWork *syswk);
static void FreePokemonMoveWork(Box2SystemWork *syswk);
static int Box2Sequence_ItemTakeTouched(Box2SystemWork *syswk, u32 pos);
static int Box2Sequence_ItemOpenMenu(Box2SystemWork *syswk, u32 pos);
static int Box2Sequence_ItemPartyOutTakeTouched(Box2SystemWork *syswk, u32 pos);
static int Box2Sequence_ItemPartyOutTakeKey(Box2SystemWork *syswk, u32 pos);
static int Box2Sequence_ItemDropHeldKey(Box2SystemWork *syswk, u32 pos);
static int Box2Sequence_ItemPartyTakeTouched(Box2SystemWork *syswk, u32 pos);
static int Box2Sequence_ItemPartyOpenMenu(Box2SystemWork *syswk, u32 pos);
static int Box2Sequence_MovePartyFrame(Box2SystemWork *syswk, int seq);
static int Box2Sequence_NextMoveMode(Box2SystemWork *syswk, int seq);
static int Box2Sequence_SetMoveMode(Box2SystemWork *syswk, int seq);

static int Box2Sequence_MovePickUpTouched(Box2SystemWork *syswk, u32 pos, int seq);
static int Box2Sequence_MoveDropKey(Box2SystemWork *syswk, u32 pos, int seq);
static int Box2Sequence_ScrollToPickedBox(Box2SystemWork *syswk, int seq);
static void AllocBoxListDragWork(Box2SystemWork *syswk);
static int Box2Sequence_MovePartyFrameTo(Box2SystemWork *syswk, int seq);
static int Box2Sequence_RangePickUpTouched(Box2SystemWork *syswk, int seq);
static int Box2Sequence_MovePickUpKey(Box2SystemWork *syswk, u32 pos, int seq);
static int Box2Sequence_RangePickUpKey(Box2SystemWork *syswk, u32 pos, int seq);
static int Box2Sequence_RangeDropKey(Box2SystemWork *syswk, u32 pos, int seq);
static u32 GetDepositBlock(Box2SystemWork *syswk);
static void AllocItemMoveWork(Box2SystemWork *syswk);
static void FreeItemMoveWork(Box2SystemWork *syswk);
static void PutPartyLeft(Box2SystemWork *syswk);
static void PutPartyRight(Box2SystemWork *syswk);
static void ToggleMark(Box2SystemWork *syswk, u32 mark);
static int Box2Sequence_PickWallpaper(Box2SystemWork *syswk, u32 pos);
static void DimActorsForContinuePrompt(Box2SystemWork *syswk);
static void CancelRange(Box2SystemWork *syswk);
static void SortRangeEnds(Box2SystemWork *syswk);

// The menus' items: a message and whether the item closes the menu. MWCC sorts static data by size, unstably, so
// tables of one size are declared in the order that lays them out as the ROM has them
static const Box2MenuItem sGiveItemMenu[] = { { Box_Text_Give, BOX2_MENU_ITEM_PLAIN },
                                              { Box_Text_Cancel_2, BOX2_MENU_ITEM_ARROW } };
static const Box2MenuItem sDreamWorldMenu[] = { { Box_Text_Tuck, BOX2_MENU_ITEM_PLAIN },
                                                { Box_Text_Cancel_2, BOX2_MENU_ITEM_ARROW } };
static const Box2MenuItem sHeldItemMenu[] = { { Box_Text_Move_3, BOX2_MENU_ITEM_PLAIN },
                                              { Box_Text_Bag, BOX2_MENU_ITEM_PLAIN },
                                              { Box_Text_Cancel_2, BOX2_MENU_ITEM_ARROW } };
static const Box2MenuItem sBoxMenu[] = { { Box_Text_SwitchBox, BOX2_MENU_ITEM_PLAIN },
                                         { Box_Text_Wallpaper, BOX2_MENU_ITEM_PLAIN },
                                         { Box_Text_Name, BOX2_MENU_ITEM_PLAIN },
                                         { Box_Text_Cancel, BOX2_MENU_ITEM_ARROW } };
static const Box2MenuItem sBattleBoxMenu[] = { { Box_Text_Move_2, BOX2_MENU_ITEM_PLAIN },
                                               { Box_Text_Summary, BOX2_MENU_ITEM_PLAIN },
                                               { Box_Text_HeldItems, BOX2_MENU_ITEM_PLAIN },
                                               { Box_Text_Cancel_2, BOX2_MENU_ITEM_ARROW } };
static const Box2MenuItem sDepositMenu[] = { { Box_Text_Deposit, BOX2_MENU_ITEM_PLAIN },
                                             { Box_Text_Summary, BOX2_MENU_ITEM_PLAIN },
                                             { Box_Text_Marking, BOX2_MENU_ITEM_PLAIN },
                                             { Box_Text_Release, BOX2_MENU_ITEM_PLAIN },
                                             { Box_Text_Cancel_2, BOX2_MENU_ITEM_ARROW } };
// The wallpaper themes and their wallpapers, the special ones on two pages
static const Box2MenuItem sSpecialMenu[] = { { Box_Text_Monochrome, BOX2_MENU_ITEM_PLAIN },
                                             { Box_Text_TeamPlasma, BOX2_MENU_ITEM_PLAIN },
                                             { Box_Text_Movie, BOX2_MENU_ITEM_PLAIN },
                                             { Box_Text_Pwt, BOX2_MENU_ITEM_PLAIN },
                                             { Box_Text_Back, BOX2_MENU_ITEM_ARROW } };
static const Box2MenuItem sMiscMenu[] = { { Box_Text_PokeCenter, BOX2_MENU_ITEM_PLAIN },
                                          { Box_Text_Machine, BOX2_MENU_ITEM_PLAIN },
                                          { Box_Text_Checks, BOX2_MENU_ITEM_PLAIN },
                                          { Box_Text_Simple, BOX2_MENU_ITEM_PLAIN },
                                          { Box_Text_Back, BOX2_MENU_ITEM_ARROW } };
static const Box2MenuItem sThemeMenu[] = { { Box_Text_Scenery1, BOX2_MENU_ITEM_PLAIN },
                                           { Box_Text_Scenery2, BOX2_MENU_ITEM_PLAIN },
                                           { Box_Text_Scenery3, BOX2_MENU_ITEM_PLAIN },
                                           { Box_Text_Misc, BOX2_MENU_ITEM_PLAIN },
                                           { Box_Text_Back, BOX2_MENU_ITEM_ARROW } };
static const Box2MenuItem sScenery1Menu[] = { { Box_Text_Forest, BOX2_MENU_ITEM_PLAIN },
                                              { Box_Text_City, BOX2_MENU_ITEM_PLAIN },
                                              { Box_Text_Desert, BOX2_MENU_ITEM_PLAIN },
                                              { Box_Text_Savanna, BOX2_MENU_ITEM_PLAIN },
                                              { Box_Text_Back, BOX2_MENU_ITEM_ARROW } };
static const Box2MenuItem sScenery2Menu[] = { { Box_Text_Crag, BOX2_MENU_ITEM_PLAIN },
                                              { Box_Text_Volcano, BOX2_MENU_ITEM_PLAIN },
                                              { Box_Text_Snow, BOX2_MENU_ITEM_PLAIN },
                                              { Box_Text_Cave, BOX2_MENU_ITEM_PLAIN },
                                              { Box_Text_Back, BOX2_MENU_ITEM_ARROW } };
static const Box2MenuItem sScenery3Menu[] = { { Box_Text_Beach, BOX2_MENU_ITEM_PLAIN },
                                              { Box_Text_Seafloor, BOX2_MENU_ITEM_PLAIN },
                                              { Box_Text_River, BOX2_MENU_ITEM_PLAIN },
                                              { Box_Text_Sky, BOX2_MENU_ITEM_PLAIN },
                                              { Box_Text_Back, BOX2_MENU_ITEM_ARROW } };
static const Box2MenuItem sWithdrawMenu[] = { { Box_Text_Withdraw, BOX2_MENU_ITEM_PLAIN },
                                              { Box_Text_Summary, BOX2_MENU_ITEM_PLAIN },
                                              { Box_Text_Marking, BOX2_MENU_ITEM_PLAIN },
                                              { Box_Text_Release, BOX2_MENU_ITEM_PLAIN },
                                              { Box_Text_Cancel_2, BOX2_MENU_ITEM_ARROW } };
static const Box2MenuItem sThemeMenuSpecial[] = {
    { Box_Text_Special, BOX2_MENU_ITEM_PLAIN },  { Box_Text_Scenery1, BOX2_MENU_ITEM_PLAIN },
    { Box_Text_Scenery2, BOX2_MENU_ITEM_PLAIN }, { Box_Text_Scenery3, BOX2_MENU_ITEM_PLAIN },
    { Box_Text_Misc, BOX2_MENU_ITEM_PLAIN },     { Box_Text_Back, BOX2_MENU_ITEM_ARROW }
};
static const Box2MenuItem sSpecialMenuNext[] = {
    { Box_Text_Monochrome, BOX2_MENU_ITEM_PLAIN }, { Box_Text_TeamPlasma, BOX2_MENU_ITEM_PLAIN },
    { Box_Text_Movie, BOX2_MENU_ITEM_PLAIN },      { Box_Text_Pwt, BOX2_MENU_ITEM_PLAIN },
    { Box_Text_Next, BOX2_MENU_ITEM_PLAIN },       { Box_Text_Back, BOX2_MENU_ITEM_ARROW }
};
static const Box2MenuItem sSpecialMenu2[] = {
    { Box_Text_Kyurem1, BOX2_MENU_ITEM_PLAIN },  { Box_Text_Kyurem2, BOX2_MENU_ITEM_PLAIN },
    { Box_Text_Reshiram, BOX2_MENU_ITEM_PLAIN }, { Box_Text_Zekrom, BOX2_MENU_ITEM_PLAIN },
    { Box_Text_Previous, BOX2_MENU_ITEM_PLAIN }, { Box_Text_Back, BOX2_MENU_ITEM_ARROW }
};
static const Box2MenuItem sArrangeMenu[] = {
    { Box_Text_Move, BOX2_MENU_ITEM_PLAIN },      { Box_Text_Summary, BOX2_MENU_ITEM_PLAIN },
    { Box_Text_HeldItems, BOX2_MENU_ITEM_PLAIN }, { Box_Text_Marking, BOX2_MENU_ITEM_PLAIN },
    { Box_Text_Release, BOX2_MENU_ITEM_PLAIN },   { Box_Text_Cancel_2, BOX2_MENU_ITEM_ARROW }
};

static const Box2SubProc sSubProcs[] = {
    { Box2Main_PokemonStatusCall, Box2Main_PokemonStatusExit, BOX2_SEQUENCE_SUMMARY_RETURN },
    { Box2Main_BagCall, Box2Main_BagExit, BOX2_SEQUENCE_BAG_RETURN },
    { Box2Main_NameInputCall, Box2Main_NameInputExit, BOX2_SEQUENCE_NAME_INPUT_RETURN },
    { Box2Main_BoxSearchCall, Box2Main_BoxSearchExit, BOX2_SEQUENCE_BOX_SEARCH_RETURN },
};

// clang-format off
static const Box2SequenceFunction sMainSequence[] = {
    Box2Sequence_Init, Box2Sequence_Release, Box2Sequence_Wipe,
    Box2Sequence_PaletteFade, Box2Sequence_Wait, Box2Sequence_VFunction,
    Box2Sequence_TrgWait, Box2Sequence_YesNumber, Box2Sequence_ButtonAnim,
    Box2Sequence_SubProcCall, Box2Sequence_SubProcMain, Box2Sequence_Start,
    Box2Sequence_StartWait, Box2Sequence_PokemonMoveEnd, Box2Sequence_OpenMenu,
    Box2Sequence_BoxListScrollTouch, Box2Sequence_LeaveState, Box2Sequence_ArrangeMain,
    Box2Sequence_ArrangeMoveToBoxList, Box2Sequence_ArrangeMenuClose, Box2Sequence_ArrangeMoveStart,
    Box2Sequence_ArrangeMoveMain, Box2Sequence_ArrangeMovePartyStart, Box2Sequence_ArrangeMoveEnd,
    Box2Sequence_ArrangeMoveErrClose, Box2Sequence_ArrangeMovePartyOut, Box2Sequence_ArrangePartyOut,
    Box2Sequence_ArrangePartyMain, Box2Sequence_ArrangePartyAway, Box2Sequence_ArrangePartyMenuClose,
    Box2Sequence_ArrangePartyMoveEnd, Box2Sequence_MovePartyIn, Box2Sequence_MovePartyMain,
    Box2Sequence_MovePartySwitch, Box2Sequence_MovePartyClose, Box2Sequence_RangeStart,
    Box2Sequence_RangeMain, Box2Sequence_RangePartyOut, Box2Sequence_RangeMoveEnd,
    Box2Sequence_RangeMoveErrClose, Box2Sequence_RangePartyAway, Box2Sequence_RangePartyIn,
    Box2Sequence_RangePartyMain, Box2Sequence_RangePartySwitch, Box2Sequence_RangePartyClose,
    Box2Sequence_ArrangeBoxMain, Box2Sequence_ArrangeBoxMoveEnd, Box2Sequence_ArrangeBoxMenuClose,
    Box2Sequence_ArrangeBoxPartyOut, Box2Sequence_ArrangeBoxPartyMain, Box2Sequence_ArrangeBoxPartyAway,
    Box2Sequence_ArrangeBoxPartyMenuClose, Box2Sequence_ArrangeBoxPartyMoveEnd, Box2Sequence_SubProcReturn,
    Box2Sequence_WithdrawMain, Box2Sequence_WithdrawMenuClose, Box2Sequence_WithdrawCheckParty,
    Box2Sequence_WithdrawTake, Box2Sequence_WithdrawEnd, Box2Sequence_DepositPartyMain,
    Box2Sequence_DepositPartyMenuClose, Box2Sequence_DepositPartyReturn, Box2Sequence_DepositPickParty,
    Box2Sequence_DepositPickBox, Box2Sequence_DepositPut, Box2Sequence_DepositFullClose,
    Box2Sequence_DepositEnd, Box2Sequence_ItemMain, Box2Sequence_ItemMenuClose,
    Box2Sequence_ItemToBag, Box2Sequence_ItemHideIcon, Box2Sequence_ItemBack,
    Box2Sequence_ItemBackToMenu, Box2Sequence_ItemPartyIn, Box2Sequence_ItemPartyOutMain,
    Box2Sequence_ItemPartyAway, Box2Sequence_ItemDropKey, Box2Sequence_ItemDropTouch,
    Box2Sequence_ItemMailClose, Box2Sequence_ItemDropKeyPartyOut, Box2Sequence_ItemPartyMain,
    Box2Sequence_ItemPartyMenuClose, Box2Sequence_ItemPartyDrop, Box2Sequence_ItemPartySwap,
    Box2Sequence_ItemPartyReturn, Box2Sequence_DreamWorldMain, Box2Sequence_DreamWorldMenuOpened,
    Box2Sequence_DreamWorldPick, Box2Sequence_DreamWorldMenuClose, Box2Sequence_CallPokemonStatus,
    Box2Sequence_TakeItem, Box2Sequence_CallBoxSearch, Box2Sequence_SummaryReturn,
    Box2Sequence_NameInputReturn, Box2Sequence_BagReturn, Box2Sequence_BoxSearchReturn,
    Box2Sequence_GivenItemMessage, Box2Sequence_MarkingOpen, Box2Sequence_MarkingMain,
    Box2Sequence_MarkingClose, Box2Sequence_MarkingCursorMoveEnd, Box2Sequence_ReleaseCheck,
    Box2Sequence_ReleaseCheckMoves, Box2Sequence_ReleaseDo, Box2Sequence_ReleaseMoveLocked,
    Box2Sequence_BoxMenuOpen, Box2Sequence_BoxMenuMain, Box2Sequence_BoxMenuClose,
    Box2Sequence_BoxJumpOpen, Box2Sequence_BoxJumpMain, Box2Sequence_BoxJumpClose,
    Box2Sequence_BoxJumpReturn, Box2Sequence_WallpaperMenuOpen, Box2Sequence_WallpaperMenuMain,
    Box2Sequence_WallpaperChange, Box2Sequence_CallNameInput, Box2Sequence_AskContinue,
};

// clang-format on

// clang-format off
static const Box2YesNoFuncs sYesNoFuncs[] = {
    { Box2Sequence_YesTakeItem, Box2Sequence_NoBackToMenu },
    { Box2Sequence_YesRelease, Box2Sequence_NoRelease },
    { Box2Sequence_YesItemToBag, Box2Sequence_NoBackToMenu },
    { Box2Sequence_Leave, Box2Sequence_ReturnToMain },
    { Box2Sequence_ReturnToMain, Box2Sequence_Leave },
    { Box2Sequence_YesDreamWorldPick, Box2Sequence_NoDreamWorldPick },
};

// clang-format on

BOOL Box2Sequence_Main(Box2SystemWork *syswk, u32 *seq) {
    if (syswk->app == NULL || syswk->app->printQueue == NULL || PrintQueue_IsEmpty(syswk->app->printQueue) != FALSE) {
        if (syswk->app != NULL) {
            Box2Bmp_FlushTrayName(syswk);
        }
        *seq = sMainSequence[*seq](syswk);
    }
    if (*seq == BOX2_SEQUENCE_END) {
        return FALSE;
    }
    if (syswk->app != NULL) {
        Box2Bmp_UpdatePrint(syswk->app);
        Box2Obj_UpdateAnim(syswk->app);
        Box2Obj_UpdateRangeDots(syswk);
    }
    return TRUE;
}

static int Box2Sequence_Init(Box2SystemWork *syswk) {
    GFL_OvlLoad(OVERLAY_APP_UI);
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    G2_BlendNone();
    G2S_BlendNone();
    GFL_BGSystemSetDisplayLayout(0);
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_BOX2_APP, 0x80000);
    syswk->app = GFL_HeapAllocate(HEAPID_BOX2_APP, sizeof(Box2AppWork), TRUE, "box2_seq.c", 737);
    syswk->app->pokemonIconArc = GFL_ArcSystemCreateFileHandle(ARCID_POKEICON, HEAPID_BOX2_APP);
    GCTX_HIDGetRepeat(&syswk->app->keyRepeatWait, &syswk->app->keyRepeatStart);
    setKeypressFramecounts(6, 6);
    Box2Main_InitVramBanks();
    Box2Main_InitBg(syswk);
    Box2Main_InitPaletteFade(syswk);
    Box2Main_LoadBgGraphics(syswk);
    Box2Main_InitMessage(syswk);
    Box2Main_InitDexData(syswk);
    Box2Bmp_CreateWindows(syswk);
    Box2Obj_Init(syswk);
    Box2Obj_SetTrayPokemonIcons(syswk);
    Box2Obj_SetPartyPokemonIcons(syswk);
    Box2Main_WallPaperSet(syswk, Box2Main_GetWallPaperNumber(syswk, syswk->tray), BOX2_TRAY_SCROLL_NONE);
    Box2Frame_Init(syswk);
    Box2Bmp_PrintTitle(syswk);
    Box2Bmp_PrintInfoLabels(syswk);
    Box2Obj_MakeAllTrayIconChars(syswk);
    Box2Ui_CreateCursor(syswk);
    Box2Main_InitYesNumber(syswk);
    Box2Main_SetBlendAlpha(TRUE);
    GFL_NetSetIconScreen(TRUE, HEAPID_BOX2_APP);
    Box2Main_InitVBlank(syswk);
    return syswk->nextSequence;
}

static int Box2Sequence_Release(Box2SystemWork *syswk) {
    Box2Main_ExitVBlank(syswk);
    Box2Main_ExitYesNumber(syswk);
    Box2Ui_DeleteCursor(syswk);
    Box2Frame_Delete(syswk->app);
    Box2Obj_Exit(syswk->app);
    Box2Bmp_FreeWindows(syswk);
    Box2Main_ExitDexData(syswk);
    Box2Main_ExitMessage(syswk);
    Box2Main_ExitPaletteFade(syswk);
    Box2Main_ExitBg(syswk);
    setKeypressFramecounts(syswk->app->keyRepeatWait, syswk->app->keyRepeatStart);
    GFL_ArcToolFree(syswk->app->pokemonIconArc);
    GFL_HeapFree(syswk->app);
    GFL_HeapDelete(HEAPID_BOX2_APP);
    syswk->app = NULL;
    G2_BlendNone();
    G2S_BlendNone();
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    GFL_OvlUnload(OVERLAY_APP_UI);
    return syswk->nextSequence;
}

static int Box2Sequence_Wipe(Box2SystemWork *syswk) {
    if (GFL_WipeIsFinished() == TRUE) {
        return syswk->app->wipeSequence;
    }
    return BOX2_SEQUENCE_WIPE;
}

static int Box2Sequence_PaletteFade(Box2SystemWork *syswk) {
    if (PaletteFade_GetActiveMask(syswk->app->paletteFade) == FALSE) {
        return syswk->nextSequence;
    }
    return BOX2_SEQUENCE_PALETTE_FADE;
}

static int Box2Sequence_Wait(Box2SystemWork *syswk) {
    if (syswk->app->wait == 0) {
        return syswk->nextSequence;
    }
    syswk->app->wait--;
    return BOX2_SEQUENCE_WAIT;
}

static int Box2Sequence_VFunction(Box2SystemWork *syswk) {
    if (syswk->app->vfunk.func != NULL && syswk->app->vfunk.func(syswk) == FALSE) {
        syswk->app->vfunk.func = NULL;
        return syswk->app->vfuncNextSequence;
    }
    return BOX2_SEQUENCE_VFUNC;
}

static int Box2Sequence_TrgWait(Box2SystemWork *syswk) {
    if (GFL_HIDIsTouchPressed() == TRUE) {
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        GCTX_HIDSetUsingTouch(TRUE);
        return syswk->nextSequence;
    }
    if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        GCTX_HIDSetUsingTouch(FALSE);
        return syswk->nextSequence;
    }
    return BOX2_SEQUENCE_TRGWAIT;
}

static int Box2Sequence_YesNumber(Box2SystemWork *syswk) {
    u32 select;

    AppTaskMenu_Update(syswk->app->yesNoMenu);
    if (AppTaskMenu_IsFlashFinished(syswk->app->yesNoMenu) == TRUE) {
        select = AppTaskMenu_GetCursorPosition(syswk->app->yesNoMenu);
        AppTaskMenu_Free(syswk->app->yesNoMenu);
        setKeypressFramecounts(6, 6);
        if (select == 0) {
            return sYesNoFuncs[syswk->app->ynID].yes(syswk);
        }
        return sYesNoFuncs[syswk->app->ynID].no(syswk);
    }
    return BOX2_SEQUENCE_YESNO;
}

static int Box2Sequence_ButtonAnim(Box2SystemWork *syswk) {
    if (Box2Main_ButtonAnimMain(syswk) == FALSE) {
        return syswk->nextSequence;
    }
    return BOX2_SEQUENCE_BUTTON_ANIM;
}

static int Box2Sequence_SubProcCall(Box2SystemWork *syswk) {
    sSubProcs[syswk->subProcType].call(syswk);
    return BOX2_SEQUENCE_SUBPROC_MAIN;
}

static int Box2Sequence_SubProcMain(Box2SystemWork *syswk) {
    if (syswk->procManagerResult != TRUE) {
        sSubProcs[syswk->subProcType].exit(syswk);
        syswk->nextSequence = sSubProcs[syswk->subProcType].nextSequence;
        return BOX2_SEQUENCE_INIT;
    }
    return BOX2_SEQUENCE_SUBPROC_MAIN;
}

static int Box2Sequence_Start(Box2SystemWork *syswk) {
    GFL_SoundSEPlay(SEQ_SE_PC_LOGIN);
    switch (syswk->param->mode) {
    case BOX2_MODE_DEPOSIT:
        Box2Sequence_PutPartyLeft(syswk);
        Box2Obj_ShowScrollArrows(syswk->app, FALSE);
        Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, TRUE);
        Box2Main_PokemonInfoPut(syswk, BOX2_PARTY_POSITION);
        syswk->app->messageNextSequence = BOX2_SEQUENCE_DEPOSIT_PARTY_MAIN;
        break;
    case BOX2_MODE_WITHDRAW:
        Box2Main_PokemonInfoPut(syswk, 0);
        syswk->app->messageNextSequence = BOX2_SEQUENCE_WITHDRAW_MAIN;
        break;
    case BOX2_MODE_MOVE_POKEMON:
        Box2Main_PokemonInfoPut(syswk, 0);
        Box2Frame_ShowPartyButton(syswk->app);
        syswk->app->messageNextSequence = BOX2_SEQUENCE_ARRANGE_MAIN;
        break;
    case BOX2_MODE_MOVE_ITEMS:
        Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY | BOX2_ICON_CHECK_ELIGIBILITY, TRUE);
        Box2Main_PokemonInfoPut(syswk, 0);
        Box2Frame_ShowPartyButton(syswk->app);
        syswk->app->messageNextSequence = BOX2_SEQUENCE_ITEM_MAIN;
        break;
    case BOX2_MODE_BATTLE_BOX:
        if (PokemonParty_GetPkmCount(syswk->param->party) == 0) {
            Box2Frame_ShowPartyButton(syswk->app);
            Box2Main_PokemonInfoPut(syswk, 0);
            Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_BATTLE_BOX_TRAY, 0);
            syswk->app->messageNextSequence = BOX2_SEQUENCE_ARRANGE_BOX_MAIN;
        } else {
            Box2Sequence_PutPartyLeft(syswk);
            Box2Obj_ShowScrollArrows(syswk->app, FALSE);
            Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, TRUE);
            Box2Frame_ShowBoxListButton(syswk->app);
            Box2Main_PokemonInfoPut(syswk, BOX2_PARTY_POSITION);
            Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_BATTLE_BOX_PARTY, 0);
            syswk->app->messageNextSequence = BOX2_SEQUENCE_ARRANGE_BOX_PARTY_MAIN;
        }
        break;
    case BOX2_MODE_DREAM_WORLD:
        Box2Main_PokemonInfoPut(syswk, 0);
        Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY | BOX2_ICON_CHECK_ELIGIBILITY, TRUE);
        Box2Obj_SetButtons(syswk, BOX2_BUTTON_ENABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN);
        syswk->app->messageNextSequence = BOX2_SEQUENCE_DREAM_WORLD_MAIN;
        break;
    }
    return Box2Sequence_StartWait(syswk);
}

static int Box2Sequence_StartWait(Box2SystemWork *syswk) {
    if (PrintQueue_IsEmpty(syswk->app->printQueue) == FALSE) {
        return BOX2_SEQUENCE_START_WAIT;
    }
    return Box2Sequence_WipeOut(syswk, syswk->app->messageNextSequence);
}

static int Box2Sequence_PokemonMoveEnd(Box2SystemWork *syswk) {
    GFL_HeapFree(syswk->app->vfunk.work);
    if (syswk->app->menuMessagePending == 1) {
        if (syswk->param->mode == BOX2_MODE_MOVE_ITEMS) {
            if (syswk->app->getItem == 0) {
                Box2Bmp_PrintItemMessage(syswk, BOX2_ITEM_MESSAGE_CAN_HOLD, BOX2_WINDOW_MESSAGE);
            } else {
                Box2Bmp_PrintItemMessage(syswk, BOX2_ITEM_MESSAGE_SELECTED, BOX2_WINDOW_MESSAGE);
            }
        } else {
            Box2Bmp_PrintPokemonMoveMessage(syswk, syswk->pos, BOX2_POKEMOVE_MESSAGE_SELECTED, BOX2_WINDOW_MESSAGE);
        }
        syswk->app->menuMessagePending = 0;
    }
    return syswk->nextSequence;
}

static int Box2Sequence_OpenMenu(Box2SystemWork *syswk) {
    switch (syswk->app->subSequence) {
    case BOX2_OPEN_MENU_SHOW_MENU:
        switch (syswk->param->mode) {
        case BOX2_MODE_WITHDRAW:
            Box2Bmp_OpenMenu(syswk, sWithdrawMenu, 5);
            break;
        case BOX2_MODE_DEPOSIT:
            Box2Bmp_OpenMenu(syswk, sDepositMenu, 5);
            break;
        case BOX2_MODE_MOVE_POKEMON:
            Box2Bmp_OpenMenu(syswk, sArrangeMenu, 6);
            break;
        case BOX2_MODE_MOVE_ITEMS:
            Box2Sequence_OpenItemMenu(syswk, syswk->app->getItem);
            break;
        case BOX2_MODE_BATTLE_BOX:
            Box2Bmp_OpenMenu(syswk, sBattleBoxMenu, 4);
            break;
        case BOX2_MODE_DREAM_WORLD:
            Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE_TALL);
            Box2Bmp_OpenMenu(syswk, sDreamWorldMenu, 2);
            break;
        }
        if (syswk->app->iconsDimmed == 1) {
            syswk->app->iconsDimmed = 0;
            if (syswk->param->mode == BOX2_MODE_MOVE_ITEMS) {
                if (syswk->pos >= BOX2_PARTY_POSITION) {
                    Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_PARTY_AND_HELD | BOX2_ICON_CHECK_ELIGIBILITY, FALSE);
                } else {
                    Box2Obj_ShowScrollArrows(syswk->app, TRUE);
                    Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY | BOX2_ICON_CHECK_ELIGIBILITY, FALSE);
                }
            } else if (syswk->pos >= BOX2_PARTY_POSITION) {
                Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_PARTY_AND_HELD, FALSE);
            } else {
                Box2Obj_ShowScrollArrows(syswk->app, TRUE);
                Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, FALSE);
            }
        }
        Box2Frame_SlideMenuIn(syswk->app->bgWindowFrame);
        syswk->app->subSequence++;
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionFrameMove, BOX2_SEQUENCE_OPEN_MENU);
    case BOX2_OPEN_MENU_RESUME:
        syswk->app->subSequence = BOX2_OPEN_MENU_SHOW_MENU;
        Box2Obj_ShowCursor(syswk, TRUE);
        Box2Obj_SetToolButtons(syswk, BOX2_ACTOR_MENU_MODE, TRUE);
        switch (syswk->param->mode) {
        case BOX2_MODE_WITHDRAW:
            Box2Bmp_PrintPokemonMoveMessage(syswk, syswk->pos, BOX2_POKEMOVE_MESSAGE_SELECTED, BOX2_WINDOW_MESSAGE);
            return BOX2_SEQUENCE_WITHDRAW_MAIN;
        case BOX2_MODE_DEPOSIT:
            Box2Bmp_PrintPokemonMoveMessage(syswk, syswk->pos, BOX2_POKEMOVE_MESSAGE_SELECTED, BOX2_WINDOW_MESSAGE);
            return BOX2_SEQUENCE_DEPOSIT_PARTY_MAIN;
        case BOX2_MODE_MOVE_POKEMON:
            Box2Bmp_PrintPokemonMoveMessage(syswk, syswk->pos, BOX2_POKEMOVE_MESSAGE_SELECTED, BOX2_WINDOW_MESSAGE);
            if (syswk->pos < BOX2_PARTY_POSITION) {
                return BOX2_SEQUENCE_ARRANGE_MAIN;
            }
            return BOX2_SEQUENCE_ARRANGE_PARTY_MAIN;
        case BOX2_MODE_MOVE_ITEMS:
            if (syswk->app->getItem == 0) {
                Box2Bmp_PrintItemMessage(syswk, BOX2_ITEM_MESSAGE_CAN_HOLD, BOX2_WINDOW_MESSAGE);
            } else {
                Box2Bmp_PrintItemMessage(syswk, BOX2_ITEM_MESSAGE_SELECTED, BOX2_WINDOW_MESSAGE);
            }
            if (syswk->pos < BOX2_PARTY_POSITION) {
                return BOX2_SEQUENCE_ITEM_MAIN;
            }
            return BOX2_SEQUENCE_ITEM_PARTY_MAIN;
        case BOX2_MODE_BATTLE_BOX:
            Box2Bmp_PrintPokemonMoveMessage(syswk, syswk->pos, BOX2_POKEMOVE_MESSAGE_SELECTED, BOX2_WINDOW_MESSAGE);
            if (syswk->pos < BOX2_PARTY_POSITION) {
                return BOX2_SEQUENCE_ARRANGE_BOX_MAIN;
            }
            return BOX2_SEQUENCE_ARRANGE_BOX_PARTY_MAIN;
        case BOX2_MODE_DREAM_WORLD:
            Box2Bmp_PrintPokemonMoveMessage(syswk, syswk->pos, BOX2_POKEMOVE_MESSAGE_SELECTED, BOX2_WINDOW_MESSAGE);
            return BOX2_SEQUENCE_DREAM_WORLD_MAIN;
        }
    }
    return BOX2_SEQUENCE_OPEN_MENU;
}

// Scrolls the box list by touch
static int Box2Sequence_BoxListScrollTouch(Box2SystemWork *syswk) {
    u32 x, y;
    Box2BoxListDrag *data;
    u32 oldY;
    int diff;

    if (Box2Ui_GetBoxListTouch(&x, &y) == FALSE) {
        int pos;

        GFL_HeapFree(syswk->app->subWork);
        pos = Box2Ui_GetBoxListRowAt(syswk->app->tpx, syswk->app->tpy);
        if (pos >= 0) {
            Box2Obj_ShowBoxNameFrame(syswk, pos, TRUE);
        }
        return syswk->nextSequence;
    }
    data = syswk->app->subWork;
    oldY = syswk->app->tpy;
    syswk->app->tpy = y;
    diff = oldY - y;
    if (MATH_ABS(diff) >= 3) {
        data->cnt = MATH_ABS(diff) / 8;
        if (y < oldY) {
            data->dir = 1;
            Box2Main_StartBoxListScroll(syswk, 1);
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            if (syswk->nextSequence == BOX2_SEQUENCE_ARRANGE_MOVE_MAIN) {
                return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionBoxListScrollNext,
                                                 BOX2_SEQUENCE_BOX_LIST_SCROLL_TOUCH);
            }
            return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionBoxJumpScrollNext,
                                             BOX2_SEQUENCE_BOX_LIST_SCROLL_TOUCH);
        }
        if (y > oldY) {
            data->dir = -1;
            Box2Main_StartBoxListScroll(syswk, -1);
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            if (syswk->nextSequence == BOX2_SEQUENCE_ARRANGE_MOVE_MAIN) {
                return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionBoxListScrollPrevious,
                                                 BOX2_SEQUENCE_BOX_LIST_SCROLL_TOUCH);
            }
            return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionBoxJumpScrollPrevious,
                                             BOX2_SEQUENCE_BOX_LIST_SCROLL_TOUCH);
        }
    }
    if (data->cnt != 0) {
        data->cnt--;
        if (data->dir == 1) {
            Box2Main_StartBoxListScroll(syswk, 1);
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            if (syswk->nextSequence == BOX2_SEQUENCE_ARRANGE_MOVE_MAIN) {
                return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionBoxListScrollNext,
                                                 BOX2_SEQUENCE_BOX_LIST_SCROLL_TOUCH);
            }
            return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionBoxJumpScrollNext,
                                             BOX2_SEQUENCE_BOX_LIST_SCROLL_TOUCH);
        }
        if (data->dir == -1) {
            Box2Main_StartBoxListScroll(syswk, -1);
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            if (syswk->nextSequence == BOX2_SEQUENCE_ARRANGE_MOVE_MAIN) {
                return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionBoxListScrollPrevious,
                                                 BOX2_SEQUENCE_BOX_LIST_SCROLL_TOUCH);
            }
            return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionBoxJumpScrollPrevious,
                                             BOX2_SEQUENCE_BOX_LIST_SCROLL_TOUCH);
        }
    }
    return BOX2_SEQUENCE_BOX_LIST_SCROLL_TOUCH;
}

static int Box2Sequence_LeaveState(Box2SystemWork *syswk) {
    return Box2Sequence_Leave(syswk);
}

// The arrangement's main state: waits for a touch or for the cursor to pick something
static int Box2Sequence_ArrangeMain(Box2SystemWork *syswk) {
    u32 res;

    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_SELECT) {
        syswk->fromParty = 0;
        return Box2Sequence_NextMoveMode(syswk, BOX2_SEQUENCE_ARRANGE_MOVE_START);
    }
    if ((GCTX_HIDGetPressedKeys() & PAD_BUTTON_START) && Box2Frame_IsMenuOnScreen(syswk->app->bgWindowFrame) == FALSE) {
        syswk->getTray = syswk->tray;
        syswk->pos = CursorMove_GetPosition(syswk->app->cursorMove);
        syswk->subProcReturn = BOX2_SUBRETURN_MOVE_TRAY;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        Box2Main_ShowCursor(syswk);
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_SEARCH_BUTTON, 1, BOX2_SEQUENCE_CALL_BOX_SEARCH);
    }

    res = Box2Ui_GetTrayPokemonTrigger();
    if (res != CURSORMOVE_NONE) {
        CursorMove_SetCursorVisible(syswk->app->cursorMove, FALSE);
        if (Box2Main_GetPokemonParam(syswk, res, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) != 0) {
            GFL_SoundSEPlay(SEQ_SE_SYS_39);
            GFL_HIDGetTouchPressedPoint(&syswk->app->tpx, &syswk->app->tpy);
            if (Box2Frame_IsMenuOnScreen(syswk->app->bgWindowFrame) == FALSE) {
                Box2Bmp_OpenMenu(syswk, sArrangeMenu, 6);
            }
            Box2Main_PokemonInfoPut(syswk, res);
            return Box2Sequence_ArrangePickUpTouched(syswk, res);
        }
        CursorMove_SetPosition(syswk->app->cursorMove, res);
        Box2Ui_PlaceCursorActor(syswk, res);
        Box2Main_PokemonInfoOff(syswk);
        if (Box2Frame_IsMenuOnScreen(syswk->app->bgWindowFrame) == TRUE) {
            Box2Frame_SlideMenuOut(syswk->app->bgWindowFrame);
            Box2Obj_ShowPokemonOutline(syswk, FALSE);
            Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
            Box2Main_PutMessageFrame(syswk);
            Box2Frame_ShowPartyButton(syswk->app);
            return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionFrameMove, BOX2_SEQUENCE_ARRANGE_MAIN);
        }
        return BOX2_SEQUENCE_ARRANGE_MAIN;
    }

    res = Box2Ui_UpdateCursor3(syswk);
    switch (res) {
    case BOX2_ARRANGE_TRAY_INPUT_TITLE:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        Box2Main_PokemonInfoOff(syswk);
        return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_BOX_MENU_OPEN);
    case BOX2_ARRANGE_TRAY_INPUT_SCROLL_LEFT:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        Box2Main_PokemonSelectOff(syswk);
        CursorMove_SetPosition(syswk->app->cursorMove, BOX2_ARRANGE_TRAY_INPUT_TITLE);
        syswk->app->oldCurPosition = BOX2_ARRANGE_TRAY_INPUT_TITLE;
        Box2Ui_PlaceCursorActor(syswk, BOX2_ARRANGE_TRAY_INPUT_TITLE);
        return Box2Sequence_ScrollTrayLeft(syswk, 1, BOX2_SEQUENCE_ARRANGE_MAIN);
    case BOX2_ARRANGE_TRAY_INPUT_SCROLL_RIGHT:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        Box2Main_PokemonSelectOff(syswk);
        CursorMove_SetPosition(syswk->app->cursorMove, BOX2_ARRANGE_TRAY_INPUT_TITLE);
        syswk->app->oldCurPosition = BOX2_ARRANGE_TRAY_INPUT_TITLE;
        Box2Ui_PlaceCursorActor(syswk, BOX2_ARRANGE_TRAY_INPUT_TITLE);
        return Box2Sequence_ScrollTrayRight(syswk, 1, BOX2_SEQUENCE_ARRANGE_MAIN);
    case BOX2_ARRANGE_TRAY_INPUT_PARTY:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_PARTY_BUTTON,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_ARRANGE_PARTY_OUT));
    case BOX2_ARRANGE_TRAY_INPUT_CLOSE:
        GFL_SoundSEPlay(SEQ_SE_CLOSE1);
        syswk->param->closed = TRUE;
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_CLOSE_BUTTON, 8, BOX2_SEQUENCE_LEAVE_STATE);
    case BOX2_ARRANGE_TRAY_INPUT_BACK:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        syswk->param->closed = FALSE;
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_BACK_BUTTON, 9, BOX2_SEQUENCE_ASK_CONTINUE);
    case BOX2_ARRANGE_TRAY_INPUT_MOVE:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        syswk->fromParty = 0;
        syswk->moveMode = BOX2_MOVE_MODE_MENU;
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_FIRST,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_ARRANGE_MOVE_START));
    case BOX2_ARRANGE_TRAY_INPUT_SUMMARY:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        syswk->subProcReturn = BOX2_SUBRETURN_MENU_TRAY;
        syswk->getTray = syswk->tray;
        syswk->currentReceivePosition = 37;
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_SECOND, BOX2_SEQUENCE_CALL_POKEMON_STATUS);
    case BOX2_ARRANGE_TRAY_INPUT_HELD_ITEMS:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        syswk->subProcReturn = BOX2_SUBRETURN_MENU_TRAY;
        syswk->currentReceivePosition = 38;
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_THIRD,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_TAKE_ITEM));
    case BOX2_ARRANGE_TRAY_INPUT_MARKINGS:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_FOURTH,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_MARKING_OPEN));
    case BOX2_ARRANGE_TRAY_INPUT_RELEASE:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_FIFTH,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_RELEASE_CHECK));
    case BOX2_ARRANGE_TRAY_INPUT_CANCEL: {
        u8 pos;

        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        pos = syswk->pos;
        Box2Ui_StartCursorMove(syswk->app, pos, CursorMove_GetPosition(syswk->app->cursorMove));
        CursorMove_SetPosition(syswk->app->cursorMove, pos);
        syswk->app->oldCurPosition = pos;
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_LAST, BOX2_SEQUENCE_ARRANGE_MENU_CLOSE);
    }
    case BOX2_ARRANGE_TRAY_INPUT_MENU_MODE:
        break;
    case BOX2_ARRANGE_TRAY_INPUT_SINGLE_MODE:
        syswk->fromParty = 0;
        syswk->moveMode = BOX2_MOVE_MODE_SINGLE;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_SetMoveMode(syswk, BOX2_SEQUENCE_ARRANGE_MOVE_START);
    case BOX2_ARRANGE_TRAY_INPUT_RANGE_MODE:
        syswk->fromParty = 0;
        syswk->moveMode = BOX2_MOVE_MODE_RANGE;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_SetMoveMode(syswk, BOX2_SEQUENCE_RANGE_START);
    case BOX2_ARRANGE_TRAY_INPUT_SEARCH:
        syswk->getTray = syswk->tray;
        syswk->pos = CursorMove_GetPosition(syswk->app->cursorMove);
        syswk->subProcReturn = BOX2_SUBRETURN_MOVE_TRAY;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_SEARCH_BUTTON, 1, BOX2_SEQUENCE_CALL_BOX_SEARCH);
    case CURSORMOVE_SCROLL_L:
        if (CursorMove_GetPosition(syswk->app->cursorMove) == BOX2_ARRANGE_TRAY_INPUT_TITLE) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            Box2Main_PokemonSelectOff(syswk);
            return Box2Sequence_ScrollTrayLeft(syswk, 1, BOX2_SEQUENCE_ARRANGE_MAIN);
        }
        break;
    case CURSORMOVE_SCROLL_R:
        if (CursorMove_GetPosition(syswk->app->cursorMove) == BOX2_ARRANGE_TRAY_INPUT_TITLE) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            Box2Main_PokemonSelectOff(syswk);
            return Box2Sequence_ScrollTrayRight(syswk, 1, BOX2_SEQUENCE_ARRANGE_MAIN);
        }
        break;
    case CURSORMOVE_CURSOR_MOVE: {
        u8 pos = CursorMove_GetPosition(syswk->app->cursorMove);

        if (pos < BOX2_PARTY_POSITION) {
            Box2Main_PokemonInfoPut(syswk, pos);
        } else if (pos != BOX2_ARRANGE_TRAY_INPUT_MOVE && pos != BOX2_ARRANGE_TRAY_INPUT_SUMMARY &&
                   pos != BOX2_ARRANGE_TRAY_INPUT_HELD_ITEMS && pos != BOX2_ARRANGE_TRAY_INPUT_MARKINGS &&
                   pos != BOX2_ARRANGE_TRAY_INPUT_RELEASE && pos != BOX2_ARRANGE_TRAY_INPUT_CANCEL) {
            Box2Main_PokemonInfoOff(syswk);
        }
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        return Box2Sequence_RunRequestedVFunction(syswk,
                                                  Box2Sequence_PokemonMoveEndTo(syswk, BOX2_SEQUENCE_ARRANGE_MAIN));
    }
    case CURSORMOVE_CANCEL:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        if (Box2Frame_IsMenuOnScreen(syswk->app->bgWindowFrame) == TRUE) {
            u8 pos = syswk->pos;

            Box2Ui_StartCursorMove(syswk->app, pos, CursorMove_GetPosition(syswk->app->cursorMove));
            CursorMove_SetPosition(syswk->app->cursorMove, pos);
            syswk->app->oldCurPosition = pos;
            return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_LAST, BOX2_SEQUENCE_ARRANGE_MENU_CLOSE);
        }
        syswk->param->closed = FALSE;
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_BACK_BUTTON, 9, BOX2_SEQUENCE_ASK_CONTINUE);
    case CURSORMOVE_CURSOR_ON:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        break;
    case CURSORMOVE_NONE:
    case CURSORMOVE_SCROLL_D:
    case CURSORMOVE_SCROLL_U:
        break;
    default:
        if (Box2Main_GetPokemonParam(syswk, res, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) != 0) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            Box2Bmp_OpenMenu(syswk, sArrangeMenu, 6);
            Box2Main_PokemonInfoPut(syswk, res);
            Box2Ui_StartCursorMove(syswk->app, BOX2_BOXLIST_POSITION, CursorMove_GetPosition(syswk->app->cursorMove));
            CursorMove_SetPosition(syswk->app->cursorMove, BOX2_BOXLIST_POSITION);
            syswk->app->oldCurPosition = BOX2_BOXLIST_POSITION;
            return Box2Sequence_OpenPokemonMenu(syswk, res, BOX2_SEQUENCE_ARRANGE_MAIN);
        }
        break;
    }
    return BOX2_SEQUENCE_ARRANGE_MAIN;
}

static int Box2Sequence_ArrangeMoveToBoxList(Box2SystemWork *syswk) {
    Box2Main_PokemonDataMove(syswk);
    FreePokemonMoveWork(syswk);
    CursorMove_SetPosition(syswk->app->cursorMove, BOX2_BOXLIST_POSITION);
    syswk->app->oldCurPosition = BOX2_BOXLIST_POSITION;
    Box2Ui_PlaceCursorActor(syswk, BOX2_BOXLIST_POSITION);
    Box2Obj_ShowCursor(syswk, TRUE);
    Box2Obj_SetButtons(syswk, BOX2_BUTTON_ENABLED, BOX2_BUTTON_ENABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_ENABLED);
    Box2Bmp_PrintPokemonMoveMessage(syswk, syswk->pos, BOX2_POKEMOVE_MESSAGE_SELECTED, BOX2_WINDOW_MESSAGE);
    return BOX2_SEQUENCE_ARRANGE_MAIN;
}

static int Box2Sequence_ArrangeMenuClose(Box2SystemWork *syswk) {
    Box2Frame_SlideMenuOut(syswk->app->bgWindowFrame);
    Box2Obj_ShowPokemonOutline(syswk, FALSE);
    Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
    Box2Main_PutMessageFrame(syswk);
    Box2Frame_ShowPartyButton(syswk->app);
    return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionCursorMoveFrame,
                                     Box2Sequence_PokemonMoveEndTo(syswk, BOX2_SEQUENCE_ARRANGE_MAIN));
}

static int Box2Sequence_ArrangeMoveStart(Box2SystemWork *syswk) {
    switch (syswk->app->subSequence) {
    case BOX2_START_BOX_MOVE_CLOSE_MENU:
        if (Box2Frame_IsBoxListIn(syswk->app->bgWindowFrame) == FALSE) {
            syswk->trayScroll = syswk->tray;
        }
        if (syswk->moveMode == BOX2_MOVE_MODE_SINGLE && syswk->fromMenu == 0) {
            syswk->getTray = BOX2_GET_NONE;
            syswk->pos = CursorMove_GetPosition(syswk->app->cursorMove);
            if (syswk->pos >= BOX2_PARTY_POSITION) {
                syswk->pos = 0;
                Box2Main_PokemonInfoPut(syswk, syswk->pos);
            }
        } else {
            syswk->getTray = syswk->tray;
            Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
            Box2Main_PutMessageFrame(syswk);
            Box2Frame_ShowPartyButton(syswk->app);
            Box2Obj_PickUpRangeIcons(syswk, syswk->pos, 1, 1);
        }
        Box2Obj_ShowCursor(syswk, FALSE);
        Box2Frame_SlideMenuOut(syswk->app->bgWindowFrame);
        syswk->app->subSequence++;
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionFrameMove, BOX2_SEQUENCE_ARRANGE_MOVE_START);
    case BOX2_START_BOX_MOVE_OPEN_BOX_LIST:
        syswk->app->subSequence++;
        if (Box2Frame_IsBoxListIn(syswk->app->bgWindowFrame) == FALSE) {
            GFL_SoundSEPlay(SEQ_SE_SYS_42);
            return Box2Sequence_MovePartyFrame(syswk, BOX2_SEQUENCE_ARRANGE_MOVE_START);
        }
    case BOX2_START_BOX_MOVE_READY:
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_MOVE_BOXLIST, syswk->pos);
        Box2Obj_SetCursorAnim(syswk, BOX2_CURSOR_ANIM_READY);
        syswk->app->oldCurPosition = syswk->pos;
        syswk->app->subSequence = BOX2_START_BOX_MOVE_CLOSE_MENU;
        if (syswk->moveMode == BOX2_MOVE_MODE_SINGLE) {
            if (syswk->fromMenu == 0) {
                if (Box2Main_GetPokemonParam(syswk, syswk->pos, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) == 0) {
                    Box2Obj_SetButtons(syswk, BOX2_BUTTON_ENABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_DISABLED,
                                       BOX2_BUTTON_ENABLED);
                } else {
                    Box2Obj_SetButtons(syswk, BOX2_BUTTON_ENABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_ENABLED,
                                       BOX2_BUTTON_ENABLED);
                }
                Box2Obj_SetToolButtons(syswk, BOX2_ACTOR_SINGLE_MODE, TRUE);
                return BOX2_SEQUENCE_ARRANGE_MOVE_MAIN;
            }
            Box2Obj_SetToolButtons(syswk, BOX2_ACTOR_SINGLE_MODE, TRUE);
        } else {
            Box2Obj_SetToolButtons(syswk, BOX2_ACTOR_MENU_MODE, TRUE);
        }
        return Box2Sequence_ArrangePickUpKey(syswk, syswk->pos);
    }
    return BOX2_SEQUENCE_ARRANGE_MOVE_START;
}

// Sets the held Pokémon's position and tray
static inline void Box2Sequence_SetGetPosition(Box2SystemWork *syswk, u8 pos, u8 tray) {
    syswk->pos = pos;
    syswk->getTray = tray;
}

// Moving Pokémon: waits for a touch or for the cursor to pick one
static int Box2Sequence_ArrangeMoveMain(Box2SystemWork *syswk) {
    u32 x, y;
    u32 res;

    if (syswk->moveDone == 1) {
        syswk->moveMode = BOX2_MOVE_MODE_MENU;
        syswk->moveDone = 0;
        return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_ARRANGE_MOVE_PARTY_START);
    }
    if ((GCTX_HIDGetPressedKeys() & PAD_BUTTON_SELECT) && syswk->moveMode != BOX2_MOVE_MODE_MENU &&
        syswk->pickState == BOX2_PICK_NONE) {
        Box2Main_ShowCursor(syswk);
        syswk->moveMode = BOX2_MOVE_MODE_RANGE;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_ARRANGE_MOVE_PARTY_START);
    }
    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_START) {
        if (syswk->pickState == BOX2_PICK_NONE) {
            u8 pos = CursorMove_GetPosition(syswk->app->cursorMove);

            Box2Sequence_SetGetPosition(syswk, pos, syswk->tray);
            syswk->subProcReturn = BOX2_SUBRETURN_MOVE_TRAY;
        } else {
            syswk->subProcReturn = BOX2_SUBRETURN_MOVE_TRAY_HELD;
            syswk->subProcCursorPosition = CursorMove_GetPosition(syswk->app->cursorMove);
        }
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        Box2Main_ShowCursor(syswk);
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_SEARCH_BUTTON, 1, BOX2_SEQUENCE_CALL_BOX_SEARCH);
    }
    if (syswk->pickState == BOX2_PICK_NONE) {
        res = Box2Ui_GetTrayPokemonTrigger();
        if (res != CURSORMOVE_NONE) {
            CursorMove_SetCursorVisible(syswk->app->cursorMove, FALSE);
            Box2Obj_ShowBoxNameFrame(syswk, 0, FALSE);
            if (Box2Main_GetPokemonParam(syswk, res, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) != 0) {
                GFL_SoundSEPlay(SEQ_SE_SYS_39);
                GFL_HIDGetTouchPressedPoint(&syswk->app->tpx, &syswk->app->tpy);
                Box2Main_PokemonInfoPut(syswk, res);
                CursorMove_SetPosition(syswk->app->cursorMove, res);
                return Box2Sequence_MovePickUpTouched(syswk, res, BOX2_SEQUENCE_ARRANGE_MOVE_MAIN);
            }
            CursorMove_SetPosition(syswk->app->cursorMove, res);
            Box2Ui_SetButtonStates(syswk, res);
            syswk->app->oldCurPosition = res;
            Box2Ui_PlaceCursorActor(syswk, res);
            Box2Main_PokemonInfoOff(syswk);
            return BOX2_SEQUENCE_ARRANGE_MOVE_MAIN;
        }
    }
    if (Box2Ui_GetBoxListScrollTouch(&x, &y) == TRUE) {
        syswk->app->tpx = x;
        syswk->app->tpy = y;
        syswk->nextSequence = BOX2_SEQUENCE_ARRANGE_MOVE_MAIN;
        AllocBoxListDragWork(syswk);
        return BOX2_SEQUENCE_BOX_LIST_SCROLL_TOUCH;
    }

    res = Box2Ui_UpdateCursor4(syswk);
    switch (res) {
    case BOX2_MOVE_BOXLIST_INPUT_TITLE:
        Box2Obj_ShowBoxNameFrame(syswk, 0, FALSE);
        if (syswk->pickState != BOX2_PICK_NONE) {
            break;
        }
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        Box2Main_PokemonInfoOff(syswk);
        return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_BOX_MENU_OPEN);
    case BOX2_MOVE_BOXLIST_INPUT_SCROLL_LEFT:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        Box2Obj_ShowBoxNameFrame(syswk, 0, FALSE);
        CursorMove_SetPosition(syswk->app->cursorMove, BOX2_MOVE_BOXLIST_INPUT_TITLE);
        Box2Ui_PlaceCursorActor(syswk, BOX2_MOVE_BOXLIST_INPUT_TITLE);
        Box2Ui_SetButtonStates(syswk, 30);
        syswk->app->oldCurPosition = BOX2_MOVE_BOXLIST_INPUT_TITLE;
        if (syswk->pickState == BOX2_PICK_NONE) {
            Box2Main_PokemonSelectOff(syswk);
        } else {
            Box2Obj_MoveHeldIcons(syswk);
        }
        return Box2Sequence_ScrollTrayLeft(syswk, 0, BOX2_SEQUENCE_ARRANGE_MOVE_MAIN);
    case BOX2_MOVE_BOXLIST_INPUT_SCROLL_RIGHT:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        Box2Obj_ShowBoxNameFrame(syswk, 0, FALSE);
        CursorMove_SetPosition(syswk->app->cursorMove, BOX2_MOVE_BOXLIST_INPUT_TITLE);
        Box2Ui_PlaceCursorActor(syswk, BOX2_MOVE_BOXLIST_INPUT_TITLE);
        Box2Ui_SetButtonStates(syswk, 30);
        syswk->app->oldCurPosition = BOX2_MOVE_BOXLIST_INPUT_TITLE;
        if (syswk->pickState == BOX2_PICK_NONE) {
            Box2Main_PokemonSelectOff(syswk);
        } else {
            Box2Obj_MoveHeldIcons(syswk);
        }
        return Box2Sequence_ScrollTrayRight(syswk, 0, BOX2_SEQUENCE_ARRANGE_MOVE_MAIN);
    case BOX2_MOVE_BOXLIST_INPUT_PARTY:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        if (syswk->pickState == BOX2_PICK_NONE) {
            Box2Main_PokemonInfoOff(syswk);
        }
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_PARTY_BUTTON,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_ARRANGE_MOVE_PARTY_OUT));
    case BOX2_MOVE_BOXLIST_INPUT_SUMMARY:
        if (syswk->pickState == BOX2_PICK_NONE) {
            u8 pos = CursorMove_GetPosition(syswk->app->cursorMove);

            if (pos >= BOX2_PARTY_POSITION ||
                Box2Main_GetPokemonParam(syswk, pos, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) == 0) {
                break;
            }
            syswk->pos = pos;
            syswk->getTray = syswk->tray;
            syswk->subProcReturn = BOX2_SUBRETURN_MOVE_TRAY;
        } else {
            syswk->subProcReturn = BOX2_SUBRETURN_MOVE_TRAY_HELD;
            syswk->subProcCursorPosition = CursorMove_GetPosition(syswk->app->cursorMove);
        }
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_SUMMARY_BUTTON, 1, BOX2_SEQUENCE_CALL_POKEMON_STATUS);
    case BOX2_MOVE_BOXLIST_INPUT_BACK:
        if (syswk->pickState != BOX2_PICK_NONE) {
            break;
        }
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        syswk->moveMode = BOX2_MOVE_MODE_MENU;
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_BACK_BUTTON, 9,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_ARRANGE_MOVE_PARTY_START));
    case BOX2_MOVE_BOXLIST_INPUT_MENU_MODE:
        if (syswk->moveMode == BOX2_MOVE_MODE_MENU || syswk->pickState != BOX2_PICK_NONE) {
            break;
        }
        syswk->moveMode = BOX2_MOVE_MODE_MENU;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_ARRANGE_MOVE_PARTY_START);
    case BOX2_MOVE_BOXLIST_INPUT_SINGLE_MODE:
        break;
    case BOX2_MOVE_BOXLIST_INPUT_RANGE_MODE:
        if (syswk->moveMode == BOX2_MOVE_MODE_MENU || syswk->pickState != BOX2_PICK_NONE) {
            break;
        }
        syswk->moveMode = BOX2_MOVE_MODE_RANGE;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_ARRANGE_MOVE_PARTY_START);
    case BOX2_MOVE_BOXLIST_INPUT_SEARCH:
        if (syswk->pickState == BOX2_PICK_NONE) {
            u8 pos = CursorMove_GetPosition(syswk->app->cursorMove);

            Box2Sequence_SetGetPosition(syswk, pos, syswk->tray);
            syswk->subProcReturn = BOX2_SUBRETURN_MOVE_TRAY;
        } else {
            syswk->subProcReturn = BOX2_SUBRETURN_MOVE_TRAY_HELD;
            syswk->subProcCursorPosition = CursorMove_GetPosition(syswk->app->cursorMove);
        }
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_SEARCH_BUTTON, 1, BOX2_SEQUENCE_CALL_BOX_SEARCH);
    case CURSORMOVE_CANCEL:
        if (syswk->pickState == BOX2_PICK_KEY) {
            return Box2Sequence_MoveDropKey(syswk, BOX2_GET_NONE, BOX2_SEQUENCE_ARRANGE_MOVE_MAIN);
        }
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        syswk->moveMode = BOX2_MOVE_MODE_MENU;
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_BACK_BUTTON, 9,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_ARRANGE_MOVE_PARTY_START));
    case CURSORMOVE_SCROLL_U:
        if (CursorMove_GetPosition(syswk->app->cursorMove) == BOX2_MOVE_BOXLIST_INPUT_BOX_ROW_FIRST) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            Box2Main_StartBoxListScroll(syswk, -1);
            return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionBoxListScrollPrevious,
                                             BOX2_SEQUENCE_ARRANGE_MOVE_MAIN);
        }
        break;
    case CURSORMOVE_SCROLL_D:
        if (CursorMove_GetPosition(syswk->app->cursorMove) == BOX2_MOVE_BOXLIST_INPUT_BOX_ROW_LAST) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            Box2Main_StartBoxListScroll(syswk, 1);
            return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionBoxListScrollNext,
                                             BOX2_SEQUENCE_ARRANGE_MOVE_MAIN);
        }
        break;
    case CURSORMOVE_SCROLL_L:
        if (CursorMove_GetPosition(syswk->app->cursorMove) == BOX2_MOVE_BOXLIST_INPUT_TITLE) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            return Box2Sequence_ScrollTrayLeft(syswk, 0, BOX2_SEQUENCE_ARRANGE_MOVE_MAIN);
        }
        break;
    case CURSORMOVE_SCROLL_R:
        if (CursorMove_GetPosition(syswk->app->cursorMove) == BOX2_MOVE_BOXLIST_INPUT_TITLE) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            return Box2Sequence_ScrollTrayRight(syswk, 0, BOX2_SEQUENCE_ARRANGE_MOVE_MAIN);
        }
        break;
    case CURSORMOVE_CURSOR_MOVE: {
        u8 pos;

        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        pos = CursorMove_GetPosition(syswk->app->cursorMove);
        if (syswk->pickState == BOX2_PICK_NONE) {
            if (pos < BOX2_PARTY_POSITION) {
                Box2Main_PokemonInfoPut(syswk, pos);
            } else {
                Box2Main_PokemonInfoOff(syswk);
            }
        }
        if (pos >= BOX2_MOVE_BOXLIST_INPUT_BOX_ROW_FIRST && pos <= BOX2_MOVE_BOXLIST_INPUT_BOX_ROW_LAST) {
            Box2Obj_ShowBoxNameFrame(syswk, pos - 34, TRUE);
        } else {
            Box2Obj_ShowBoxNameFrame(syswk, 0, FALSE);
        }
        return Box2Sequence_RunRequestedVFunction(
            syswk, Box2Sequence_PokemonMoveEndTo(syswk, BOX2_SEQUENCE_ARRANGE_MOVE_MAIN));
    }
    case CURSORMOVE_CURSOR_ON:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        break;
    case BOX2_MOVE_BOXLIST_INPUT_LIST_SCROLL_UP:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        Box2Main_StartBoxListScroll(syswk, -1);
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionBoxListScrollPrevious,
                                         BOX2_SEQUENCE_ARRANGE_MOVE_MAIN);
    case BOX2_MOVE_BOXLIST_INPUT_LIST_SCROLL_DOWN:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        Box2Main_StartBoxListScroll(syswk, 1);
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionBoxListScrollNext, BOX2_SEQUENCE_ARRANGE_MOVE_MAIN);
    case BOX2_MOVE_BOXLIST_INPUT_BOX_ROW_FIRST:
    case BOX2_MOVE_BOXLIST_INPUT_BOX_ROW_SECOND:
    case BOX2_MOVE_BOXLIST_INPUT_BOX_ROW_THIRD:
    case BOX2_MOVE_BOXLIST_INPUT_BOX_ROW_LAST:
        Box2Obj_ShowBoxNameFrame(syswk, res - 34, TRUE);
        if (syswk->pickState == BOX2_PICK_KEY) {
            return Box2Sequence_MoveDropKey(syswk, res + 2, BOX2_SEQUENCE_ARRANGE_MOVE_MAIN);
        }
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        Box2Main_PokemonInfoOff(syswk);
        syswk->app->pickedTray = syswk->trayScroll + res - 34;
        if (syswk->app->pickedTray >= syswk->trayMax) {
            syswk->app->pickedTray -= syswk->trayMax;
        }
        if (syswk->app->pickedTray != syswk->tray) {
            return Box2Sequence_ScrollToPickedBox(syswk, BOX2_SEQUENCE_ARRANGE_MOVE_MAIN);
        }
        break;
    case CURSORMOVE_NONE:
        break;
    default:
        Box2Obj_ShowBoxNameFrame(syswk, 0, FALSE);
        if (syswk->pickState == BOX2_PICK_KEY) {
            return Box2Sequence_MoveDropKey(syswk, res, BOX2_SEQUENCE_ARRANGE_MOVE_MAIN);
        }
        if (Box2Main_GetPokemonParam(syswk, res, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) != 0) {
            Box2Sequence_SetGetPosition(syswk, res, syswk->tray);
            Box2Obj_PickUpRangeIcons(syswk, syswk->pos, 1, 1);
            return Box2Sequence_ArrangePickUpKey(syswk, syswk->pos);
        }
        break;
    }
    return BOX2_SEQUENCE_ARRANGE_MOVE_MAIN;
}

static int Box2Sequence_ArrangeMovePartyStart(Box2SystemWork *syswk) {
    u8 pos;

    switch (syswk->app->subSequence) {
    case BOX2_START_PARTY_MOVE_CLOSE_MENU:
        Box2Obj_ShowCursor(syswk, FALSE);
        Box2Obj_ShowBoxNameFrame(syswk, 0, FALSE);
        if (CursorMove_GetPosition(syswk->app->cursorMove) >= BOX2_PARTY_POSITION) {
            Box2Main_PokemonInfoOff(syswk);
        }
        if (syswk->moveMode != BOX2_MOVE_MODE_RANGE) {
            Box2Obj_SetButtons(syswk, BOX2_BUTTON_ENABLED, BOX2_BUTTON_ENABLED, BOX2_BUTTON_HIDDEN,
                               BOX2_BUTTON_ENABLED);
            GFL_SoundSEPlay(SEQ_SE_SYS_42);
            syswk->app->subSequence++;
            return Box2Sequence_MovePartyFrameTo(syswk, BOX2_SEQUENCE_ARRANGE_MOVE_PARTY_START);
        }
        return BOX2_SEQUENCE_RANGE_START;
    case BOX2_START_PARTY_MOVE_OPEN_PARTY:
        if (syswk->fromParty == 1) {
            Box2Frame_PutPartyRightBelow(syswk->app->bgWindowFrame);
            Box2Frame_SlidePartyUp(syswk->app->bgWindowFrame);
            syswk->app->subSequence++;
            return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionPartyFrameMove,
                                             BOX2_SEQUENCE_ARRANGE_MOVE_PARTY_START);
        }
        pos = CursorMove_GetPosition(syswk->app->cursorMove);
        if (pos >= BOX2_PARTY_POSITION) {
            pos = 0;
        }
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_ARRANGE_TRAY, pos);
        Box2Obj_SetCursorAnim(syswk, BOX2_CURSOR_ANIM_READY);
        Box2Main_PokemonInfoPut(syswk, pos);
        syswk->app->subSequence = BOX2_START_PARTY_MOVE_CLOSE_MENU;
        Box2Obj_SetToolButtons(syswk, BOX2_ACTOR_MENU_MODE, TRUE);
        return BOX2_SEQUENCE_ARRANGE_MAIN;
    case BOX2_START_PARTY_MOVE_READY:
        Box2Frame_ShowBoxListButton(syswk->app);
        syswk->app->subSequence = BOX2_START_PARTY_MOVE_CLOSE_MENU;
        return BOX2_SEQUENCE_MOVE_PARTY_SWITCH;
    }
    return BOX2_SEQUENCE_ARRANGE_MOVE_PARTY_START;
}

// After a move: puts the cursor back, and says why a move failed
static int Box2Sequence_ArrangeMoveEnd(Box2SystemWork *syswk) {
    u8 pos;
    u8 n;

    Box2Main_PokemonDataMove(syswk);
    syswk->pickState = BOX2_PICK_NONE;
    syswk->getTray = BOX2_GET_NONE;
    if (syswk->app->moveErr == BOX2_MOVE_ERR_NONE) {
        pos = CursorMove_GetPosition(syswk->app->cursorMove);
    } else {
        CursorMove_SetPosition(syswk->app->cursorMove, syswk->pos);
        Box2Ui_PlaceCursorActor(syswk, syswk->pos);
        Box2Obj_ShowCursor(syswk, TRUE);
        pos = syswk->pos;
    }
    syswk->app->oldCurPosition = pos;
    FreePokemonMoveWork(syswk);
    if (Box2Frame_IsBoxListIn(syswk->app->bgWindowFrame) == TRUE) {
        if (syswk->nextSequence == BOX2_SEQUENCE_MOVE_PARTY_MAIN) {
            Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_MOVE_BOXLIST, pos);
            Box2Main_PokemonInfoPut(syswk, pos);
            syswk->nextSequence = BOX2_SEQUENCE_ARRANGE_MOVE_MAIN;
            n = 0;
            if (Box2Main_GetPokemonParam(syswk, pos, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) == 0) {
                n = 2;
            }
        } else if (pos < BOX2_PARTY_POSITION &&
                   Box2Main_GetPokemonParam(syswk, pos, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) != 0) {
            Box2Main_PokemonInfoPut(syswk, pos);
            n = 0;
        } else {
            Box2Main_PokemonInfoOff(syswk);
            n = 2;
        }
    } else if (Box2Frame_IsPartyAtRight(syswk->app->bgWindowFrame) == TRUE) {
        if (syswk->nextSequence == BOX2_SEQUENCE_ARRANGE_MOVE_MAIN) {
            pos = CursorMove_GetPosition(syswk->app->cursorMove);
            if (pos > 32) {
                pos = syswk->pos;
            }
            Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_MOVE_PARTY, pos);
            Box2Main_PokemonInfoPut(syswk, pos);
            syswk->nextSequence = BOX2_SEQUENCE_MOVE_PARTY_MAIN;
            n = 0;
            if (Box2Main_GetPokemonParam(syswk, pos, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) == 0) {
                n = 2;
            }
        } else if (pos < BOX2_BOXLIST_POSITION &&
                   Box2Main_GetPokemonParam(syswk, pos, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) != 0) {
            Box2Main_PokemonInfoPut(syswk, pos);
            n = 0;
        } else {
            Box2Main_PokemonInfoOff(syswk);
            n = 2;
        }
    } else if (pos < BOX2_BOXLIST_POSITION &&
               Box2Main_GetPokemonParam(syswk, pos, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) != 0) {
        Box2Main_PokemonInfoPut(syswk, pos);
        n = 0;
    } else {
        Box2Main_PokemonInfoOff(syswk);
        n = 2;
    }
    if (syswk->moveMode == BOX2_MOVE_MODE_MENU) {
        syswk->moveDone = 1;
        n = syswk->summaryButtonState;
    }
    Box2Obj_SetButtons(syswk, BOX2_BUTTON_ENABLED, BOX2_BUTTON_HIDDEN, n, BOX2_BUTTON_ENABLED);
    switch (syswk->app->moveErr) {
    case BOX2_MOVE_ERR_MAIL:
        GFL_SoundSEPlay(SEQ_SE_BEEP);
        Box2Obj_ShowCursor(syswk, FALSE);
        Box2Bmp_PrintDenyMessage(syswk, BOX2_MOVE_ERR_MAIL, BOX2_WINDOW_MESSAGE);
        return BOX2_SEQUENCE_ARRANGE_MOVE_ERR_CLOSE;
    case BOX2_MOVE_ERR_LAST_BATTLER:
        GFL_SoundSEPlay(SEQ_SE_BEEP);
        Box2Obj_ShowCursor(syswk, FALSE);
        Box2Bmp_PrintDenyMessage(syswk, BOX2_MOVE_ERR_LAST_BATTLER, BOX2_WINDOW_MESSAGE);
        return BOX2_SEQUENCE_ARRANGE_MOVE_ERR_CLOSE;
    case BOX2_MOVE_ERR_EGG:
        GFL_SoundSEPlay(SEQ_SE_BEEP);
        Box2Obj_ShowCursor(syswk, FALSE);
        Box2Bmp_PrintDenyMessage(syswk, BOX2_MOVE_ERR_EGG, BOX2_WINDOW_MESSAGE);
        return BOX2_SEQUENCE_ARRANGE_MOVE_ERR_CLOSE;
    case BOX2_MOVE_ERR_BATTLE_BOX_LOCKED:
        GFL_SoundSEPlay(SEQ_SE_BEEP);
        Box2Obj_ShowCursor(syswk, FALSE);
        Box2Bmp_PrintBattleBoxLocked(syswk, FALSE);
        return BOX2_SEQUENCE_ARRANGE_MOVE_ERR_CLOSE;
    }
    if (syswk->param->mode == BOX2_MODE_MOVE_POKEMON) {
        if (Box2Frame_IsBoxListIn(syswk->app->bgWindowFrame) == TRUE) {
            Box2Frame_ShowPartyButton(syswk->app);
        } else {
            Box2Frame_ShowBoxListButton(syswk->app);
        }
    }
    return syswk->nextSequence;
}

// Closes the message about a move that failed
static int Box2Sequence_ArrangeMoveErrClose(Box2SystemWork *syswk) {
    if (Box2Sequence_TrgWait(syswk) == BOX2_SEQUENCE_TRGWAIT) {
        return BOX2_SEQUENCE_ARRANGE_MOVE_ERR_CLOSE;
    }
    if (CursorMove_IsCursorVisible(syswk->app->cursorMove) == TRUE) {
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_CURSOR, TRUE);
    }
    Box2Bmp_ClearMessageWindow(syswk->app, syswk->app->moveErr == BOX2_MOVE_ERR_BATTLE_BOX_LOCKED ? 27 : 24);
    Box2Main_PutMessageFrame(syswk);
    if (syswk->param->mode == BOX2_MODE_MOVE_POKEMON) {
        if (Box2Frame_IsBoxListIn(syswk->app->bgWindowFrame) == TRUE) {
            Box2Frame_ShowPartyButton(syswk->app);
        } else {
            Box2Frame_ShowBoxListButton(syswk->app);
        }
    }
    syswk->app->moveErr = BOX2_MOVE_ERR_NONE;
    return syswk->nextSequence;
}

static int Box2Sequence_ArrangeMovePartyOut(Box2SystemWork *syswk) {
    switch (syswk->app->subSequence) {
    case BOX2_MOVE_TO_PARTY_CLOSE_BOX_LIST:
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_CURSOR, FALSE);
        Box2Obj_ShowBoxNameFrame(syswk, 0, FALSE);
        GFL_SoundSEPlay(SEQ_SE_SYS_42);
        syswk->app->subSequence++;
        return Box2Sequence_MovePartyFrameTo(syswk, BOX2_SEQUENCE_ARRANGE_MOVE_PARTY_OUT);
    case BOX2_MOVE_TO_PARTY_OPEN_PARTY:
        Box2Frame_PutPartyRightBelow(syswk->app->bgWindowFrame);
        Box2Frame_SlidePartyUp(syswk->app->bgWindowFrame);
        if (syswk->pickState == BOX2_PICK_KEY) {
            Box2Obj_PutPartyIconsLeftBelow(syswk, TRUE);
        } else {
            Box2Obj_PutPartyIconsLeftBelow(syswk, FALSE);
        }
        GFL_SoundSEPlay(SEQ_SE_SYS_42);
        syswk->app->subSequence++;
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionPartyFrameMove, BOX2_SEQUENCE_ARRANGE_MOVE_PARTY_OUT);
    case BOX2_MOVE_TO_PARTY_READY:
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_MOVE_PARTY, BOX2_PARTY_POSITION);
        Box2Ui_SetButtonStates(syswk, BOX2_PARTY_POSITION);
        if (syswk->pickState == BOX2_PICK_NONE) {
            Box2Main_PokemonInfoPut(syswk, BOX2_PARTY_POSITION);
        }
        Box2Frame_ShowBoxListButton(syswk->app);
        syswk->app->oldCurPosition = BOX2_PARTY_POSITION;
        syswk->app->subSequence = BOX2_MOVE_TO_PARTY_CLOSE_BOX_LIST;
        return BOX2_SEQUENCE_MOVE_PARTY_MAIN;
    }
    return BOX2_SEQUENCE_ARRANGE_MOVE_PARTY_OUT;
}

// Starts picking a range
static int Box2Sequence_RangeStart(Box2SystemWork *syswk) {
    switch (syswk->app->subSequence) {
    case BOX2_START_BOX_MOVE_CLOSE_MENU:
        syswk->fromMenu = 0;
        if (Box2Frame_IsBoxListIn(syswk->app->bgWindowFrame) == FALSE) {
            syswk->trayScroll = syswk->tray;
        }
        syswk->getTray = BOX2_GET_NONE;
        syswk->pos = CursorMove_GetPosition(syswk->app->cursorMove);
        if (syswk->pos >= BOX2_PARTY_POSITION) {
            syswk->pos = 0;
            Box2Main_PokemonInfoPut(syswk, syswk->pos);
        }
        Box2Obj_ShowCursor(syswk, FALSE);
        syswk->app->subSequence++;
        if (Box2Frame_IsMenuOnScreen(syswk->app->bgWindowFrame) == TRUE) {
            Box2Obj_ShowPokemonOutline(syswk, FALSE);
            Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
            Box2Main_PutMessageFrame(syswk);
            Box2Frame_ShowPartyButton(syswk->app);
            Box2Frame_SlideMenuOut(syswk->app->bgWindowFrame);
            return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionFrameMove, BOX2_SEQUENCE_RANGE_START);
        }
    case BOX2_START_BOX_MOVE_OPEN_BOX_LIST:
        syswk->app->subSequence++;
        if (Box2Frame_IsBoxListIn(syswk->app->bgWindowFrame) == FALSE) {
            GFL_SoundSEPlay(SEQ_SE_SYS_42);
            return Box2Sequence_MovePartyFrame(syswk, BOX2_SEQUENCE_RANGE_START);
        }
    case BOX2_START_BOX_MOVE_READY:
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_MOVE_BOXLIST, syswk->pos);
        Box2Obj_SetCursorAnim(syswk, BOX2_CURSOR_ANIM_READY);
        syswk->app->oldCurPosition = syswk->pos;
        syswk->app->subSequence = BOX2_START_BOX_MOVE_CLOSE_MENU;
        if (Box2Main_GetPokemonParam(syswk, syswk->pos, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) == 0) {
            Box2Obj_SetButtons(syswk, BOX2_BUTTON_ENABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_DISABLED,
                               BOX2_BUTTON_ENABLED);
        } else {
            Box2Obj_SetButtons(syswk, BOX2_BUTTON_ENABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_ENABLED,
                               BOX2_BUTTON_ENABLED);
        }
        Box2Obj_SetToolButtons(syswk, BOX2_ACTOR_RANGE_MODE, TRUE);
        return BOX2_SEQUENCE_RANGE_MAIN;
    }
    return BOX2_SEQUENCE_RANGE_START;
}

// Picking a range: waits for a touch or for the cursor to pick or drop one
static int Box2Sequence_RangeMain(Box2SystemWork *syswk) {
    u32 x, y;
    u32 res;

    if ((GCTX_HIDGetPressedKeys() & PAD_BUTTON_SELECT) && syswk->moveMode != BOX2_MOVE_MODE_MENU &&
        syswk->pickState == BOX2_PICK_NONE) {
        Box2Main_ShowCursor(syswk);
        syswk->moveMode = BOX2_MOVE_MODE_MENU;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_RANGE_PARTY_OUT);
    }
    if ((GCTX_HIDGetPressedKeys() & PAD_BUTTON_START) && syswk->pickState == BOX2_PICK_NONE) {
        u8 pos = CursorMove_GetPosition(syswk->app->cursorMove);

        Box2Sequence_SetGetPosition(syswk, pos, syswk->tray);
        syswk->subProcReturn = BOX2_SUBRETURN_MOVE_TRAY;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        Box2Main_ShowCursor(syswk);
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_SEARCH_BUTTON, 1, BOX2_SEQUENCE_CALL_BOX_SEARCH);
    }

    if (syswk->pickState == BOX2_PICK_NONE) {
        res = Box2Ui_GetTrayPokemonTrigger();
        if (res != CURSORMOVE_NONE) {
            Box2Main_PokemonInfoPut(syswk, res);
            CursorMove_SetCursorVisible(syswk->app->cursorMove, FALSE);
            Box2Obj_ShowBoxNameFrame(syswk, 0, FALSE);
            Box2Obj_SetRangeAnim(syswk, 1);
            Box2Obj_SetRangeRect(syswk, res, res, 0);
            syswk->app->rangeSelect.startPosition = res;
            syswk->app->rangeSelect.endPosition = res;
            syswk->app->rangeByKey = FALSE;
            syswk->pickState = BOX2_PICK_TOUCH_TRAY;
            syswk->getTray = syswk->tray;
            Box2Ui_SetButtonStates(syswk, res);
            return BOX2_SEQUENCE_RANGE_MAIN;
        }
    } else if (syswk->pickState == BOX2_PICK_TOUCH_TRAY) {
        if (GFL_HIDIsTouchHeld() == TRUE) {
            res = Box2Ui_GetTrayPokemonHeld();
            if (res != CURSORMOVE_NONE) {
                Box2Obj_SetRangeRect(syswk, syswk->app->rangeSelect.startPosition, res, 0);
                syswk->app->rangeSelect.endPosition = res;
            }
        } else {
            u32 width, height;

            SortRangeEnds(syswk);
            syswk->pos =
                Box2Obj_GetTrayRangeStart(syswk->app->rangeSelect.startPosition, syswk->app->rangeSelect.endPosition);
            CursorMove_SetPosition(syswk->app->cursorMove, syswk->pos);
            Box2Ui_PlaceCursorActor(syswk, syswk->pos);
            Box2Obj_SetRangeRect(syswk, syswk->app->rangeSelect.startPosition, syswk->app->rangeSelect.endPosition, 0);
            Box2Obj_GetRangeSize(syswk->app->rangeSelect.startPosition, syswk->app->rangeSelect.endPosition, &width,
                                 &height);
            syswk->app->rangeWidth = width;
            syswk->app->rangeHeight = height;
            Box2Main_SetRangeFlags(syswk);
            if (Box2Main_GetRangeCount(syswk->app) != 0) {
                Box2Obj_PickUpRangeIcons(syswk, syswk->pos, width, height);
                Box2Obj_ResetRangeIconPriority(syswk->app, syswk->pos, width, height, FALSE);
                Box2Bmp_PutRangeCount(syswk);
                syswk->pickState = BOX2_PICK_RANGE_HELD;
                syswk->app->oldCurPosition = syswk->pos;
            } else {
                CancelRange(syswk);
            }
        }
        return BOX2_SEQUENCE_RANGE_MAIN;
    } else if (syswk->pickState == BOX2_PICK_RANGE_HELD && syswk->app->rangeByKey == FALSE) {
        res = Box2Ui_GetTrayPokemonTrigger();
        if (res != CURSORMOVE_NONE) {
            // The touch position's y doubles as the row counter
            for (y = 0; y < syswk->app->rangeHeight; y++) {
                if (res >= syswk->pos + y * 6 && res < syswk->app->rangeWidth + (syswk->pos + y * 6)) {
                    GFL_SoundSEPlay(SEQ_SE_SYS_39);
                    GFL_HIDGetTouchPressedPoint(&syswk->app->tpx, &syswk->app->tpy);
                    CursorMove_SetPosition(syswk->app->cursorMove, syswk->pos);
                    Box2Main_PokemonInfoPut(syswk, syswk->pos);
                    syswk->app->rangeByKey = TRUE;
                    return Box2Sequence_RangePickUpTouched(syswk, BOX2_SEQUENCE_RANGE_MAIN);
                }
            }
        }
    }

    if (Box2Ui_GetBoxListScrollTouch(&x, &y) == TRUE) {
        syswk->app->tpx = x;
        syswk->app->tpy = y;
        syswk->nextSequence = BOX2_SEQUENCE_RANGE_MAIN;
        AllocBoxListDragWork(syswk);
        return BOX2_SEQUENCE_BOX_LIST_SCROLL_TOUCH;
    }

    res = Box2Ui_UpdateCursor4(syswk);
    if (res != CURSORMOVE_NONE) {
        syswk->app->rangeByKey = TRUE;
    }
    switch (res) {
    case BOX2_MOVE_BOXLIST_INPUT_TITLE:
        Box2Obj_ShowBoxNameFrame(syswk, 0, FALSE);
        if (syswk->pickState == BOX2_PICK_NONE) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            Box2Main_PokemonInfoOff(syswk);
            return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_BOX_MENU_OPEN);
        }
        if (syswk->pickState == BOX2_PICK_KEY) {
            CancelRange(syswk);
            Box2Main_PokemonInfoOff(syswk);
        }
        break;
    case BOX2_MOVE_BOXLIST_INPUT_SCROLL_LEFT:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        Box2Obj_ShowBoxNameFrame(syswk, 0, FALSE);
        CursorMove_SetPosition(syswk->app->cursorMove, BOX2_MOVE_BOXLIST_INPUT_TITLE);
        Box2Ui_PlaceCursorActor(syswk, BOX2_MOVE_BOXLIST_INPUT_TITLE);
        Box2Ui_SetButtonStates(syswk, 30);
        syswk->app->oldCurPosition = BOX2_MOVE_BOXLIST_INPUT_TITLE;
        if (syswk->pickState == BOX2_PICK_NONE) {
            Box2Main_PokemonSelectOff(syswk);
        } else if (syswk->pickState == BOX2_PICK_KEY) {
            Box2Main_PokemonSelectOff(syswk);
            CancelRange(syswk);
        } else {
            Box2Obj_MoveHeldIcons(syswk);
        }
        return Box2Sequence_ScrollTrayLeft(syswk, 0, BOX2_SEQUENCE_RANGE_MAIN);
    case BOX2_MOVE_BOXLIST_INPUT_SCROLL_RIGHT:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        Box2Obj_ShowBoxNameFrame(syswk, 0, FALSE);
        CursorMove_SetPosition(syswk->app->cursorMove, BOX2_MOVE_BOXLIST_INPUT_TITLE);
        Box2Ui_PlaceCursorActor(syswk, BOX2_MOVE_BOXLIST_INPUT_TITLE);
        Box2Ui_SetButtonStates(syswk, 30);
        syswk->app->oldCurPosition = BOX2_MOVE_BOXLIST_INPUT_TITLE;
        if (syswk->pickState == BOX2_PICK_NONE) {
            Box2Main_PokemonSelectOff(syswk);
        } else if (syswk->pickState == BOX2_PICK_KEY) {
            Box2Main_PokemonSelectOff(syswk);
            CancelRange(syswk);
        } else {
            Box2Obj_MoveHeldIcons(syswk);
        }
        return Box2Sequence_ScrollTrayRight(syswk, 0, BOX2_SEQUENCE_RANGE_MAIN);
    case BOX2_MOVE_BOXLIST_INPUT_PARTY:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        if (syswk->pickState == BOX2_PICK_NONE) {
            Box2Main_PokemonInfoOff(syswk);
        } else if (syswk->pickState == BOX2_PICK_KEY) {
            CancelRange(syswk);
            Box2Main_PokemonInfoOff(syswk);
        }
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_PARTY_BUTTON,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_RANGE_PARTY_AWAY));
    case BOX2_MOVE_BOXLIST_INPUT_SUMMARY: {
        u8 pos;

        if (syswk->pickState != BOX2_PICK_NONE) {
            break;
        }
        pos = CursorMove_GetPosition(syswk->app->cursorMove);
        if (pos >= BOX2_PARTY_POSITION ||
            Box2Main_GetPokemonParam(syswk, pos, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) == 0) {
            break;
        }
        syswk->pos = pos;
        syswk->getTray = syswk->tray;
        syswk->subProcReturn = BOX2_SUBRETURN_MOVE_TRAY;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_SUMMARY_BUTTON, 1, BOX2_SEQUENCE_CALL_POKEMON_STATUS);
    }
    case BOX2_MOVE_BOXLIST_INPUT_BACK:
        if (syswk->pickState != BOX2_PICK_NONE) {
            break;
        }
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        syswk->moveMode = BOX2_MOVE_MODE_MENU;
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_BACK_BUTTON, 9,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_RANGE_PARTY_OUT));
    case BOX2_MOVE_BOXLIST_INPUT_MENU_MODE:
        if (syswk->pickState != BOX2_PICK_NONE) {
            break;
        }
        syswk->moveMode = BOX2_MOVE_MODE_MENU;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_RANGE_PARTY_OUT);
    case BOX2_MOVE_BOXLIST_INPUT_SINGLE_MODE:
        if (syswk->pickState != BOX2_PICK_NONE) {
            break;
        }
        syswk->moveMode = BOX2_MOVE_MODE_SINGLE;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_RANGE_PARTY_OUT);
    case BOX2_MOVE_BOXLIST_INPUT_RANGE_MODE:
        break;
    case BOX2_MOVE_BOXLIST_INPUT_SEARCH:
        if (syswk->pickState != BOX2_PICK_NONE) {
            break;
        }
        u8 pos = CursorMove_GetPosition(syswk->app->cursorMove);

        Box2Sequence_SetGetPosition(syswk, pos, syswk->tray);
        syswk->subProcReturn = BOX2_SUBRETURN_MOVE_TRAY;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_SEARCH_BUTTON, 1, BOX2_SEQUENCE_CALL_BOX_SEARCH);
    case CURSORMOVE_CANCEL:
        if (syswk->pickState == BOX2_PICK_KEY) {
            u8 pos = CursorMove_GetPosition(syswk->app->cursorMove);

            if (pos < BOX2_PARTY_POSITION) {
                Box2Main_PokemonInfoPut(syswk, pos);
            } else {
                Box2Main_PokemonInfoOff(syswk);
            }
            CancelRange(syswk);
            break;
        }
        if (syswk->pickState != BOX2_PICK_NONE) {
            Box2Obj_SetRangeAnim(syswk, 0);
            return Box2Sequence_RangeDropKey(syswk, BOX2_GET_NONE, BOX2_SEQUENCE_RANGE_MAIN);
        }
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        syswk->moveMode = BOX2_MOVE_MODE_MENU;
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_BACK_BUTTON, 9,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_RANGE_PARTY_OUT));
    case CURSORMOVE_SCROLL_U:
        if (CursorMove_GetPosition(syswk->app->cursorMove) == BOX2_MOVE_BOXLIST_INPUT_BOX_ROW_FIRST) {
            if (syswk->pickState == BOX2_PICK_KEY) {
                Box2Main_PokemonSelectOff(syswk);
                CancelRange(syswk);
            }
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            Box2Main_StartBoxListScroll(syswk, -1);
            return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionBoxListScrollPrevious, BOX2_SEQUENCE_RANGE_MAIN);
        }
        break;
    case CURSORMOVE_SCROLL_D:
        if (CursorMove_GetPosition(syswk->app->cursorMove) == BOX2_MOVE_BOXLIST_INPUT_BOX_ROW_LAST) {
            if (syswk->pickState == BOX2_PICK_KEY) {
                Box2Main_PokemonSelectOff(syswk);
                CancelRange(syswk);
            }
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            Box2Main_StartBoxListScroll(syswk, 1);
            return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionBoxListScrollNext, BOX2_SEQUENCE_RANGE_MAIN);
        }
        break;
    case CURSORMOVE_SCROLL_L:
        if (CursorMove_GetPosition(syswk->app->cursorMove) == BOX2_MOVE_BOXLIST_INPUT_TITLE) {
            if (syswk->pickState == BOX2_PICK_KEY) {
                CancelRange(syswk);
            }
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            return Box2Sequence_ScrollTrayLeft(syswk, 0, BOX2_SEQUENCE_RANGE_MAIN);
        }
        break;
    case CURSORMOVE_SCROLL_R:
        if (CursorMove_GetPosition(syswk->app->cursorMove) == BOX2_MOVE_BOXLIST_INPUT_TITLE) {
            if (syswk->pickState == BOX2_PICK_KEY) {
                CancelRange(syswk);
            }
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            return Box2Sequence_ScrollTrayRight(syswk, 0, BOX2_SEQUENCE_RANGE_MAIN);
        }
        break;
    case CURSORMOVE_CURSOR_MOVE: {
        u8 pos;

        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        pos = CursorMove_GetPosition(syswk->app->cursorMove);
        if (syswk->pickState == BOX2_PICK_NONE) {
            if (pos < BOX2_PARTY_POSITION) {
                Box2Main_PokemonInfoPut(syswk, pos);
            } else {
                Box2Main_PokemonInfoOff(syswk);
            }
        } else if (syswk->pickState == BOX2_PICK_KEY && pos < BOX2_PARTY_POSITION) {
            Box2Obj_SetRangeRect(syswk, syswk->app->rangeSelect.startPosition, pos, 0);
        }
        if (pos >= BOX2_MOVE_BOXLIST_INPUT_BOX_ROW_FIRST && pos <= BOX2_MOVE_BOXLIST_INPUT_BOX_ROW_LAST) {
            Box2Obj_ShowBoxNameFrame(syswk, pos - 34, TRUE);
        } else {
            Box2Obj_ShowBoxNameFrame(syswk, 0, FALSE);
        }
        return Box2Sequence_RunRequestedVFunction(syswk,
                                                  Box2Sequence_PokemonMoveEndTo(syswk, BOX2_SEQUENCE_RANGE_MAIN));
    }
    case CURSORMOVE_CURSOR_ON:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        break;
    case BOX2_MOVE_BOXLIST_INPUT_LIST_SCROLL_UP:
        if (syswk->pickState == BOX2_PICK_KEY) {
            CancelRange(syswk);
        }
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        Box2Main_StartBoxListScroll(syswk, -1);
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionBoxListScrollPrevious, BOX2_SEQUENCE_RANGE_MAIN);
    case BOX2_MOVE_BOXLIST_INPUT_LIST_SCROLL_DOWN:
        if (syswk->pickState == BOX2_PICK_KEY) {
            CancelRange(syswk);
        }
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        Box2Main_StartBoxListScroll(syswk, 1);
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionBoxListScrollNext, BOX2_SEQUENCE_RANGE_MAIN);
    case BOX2_MOVE_BOXLIST_INPUT_BOX_ROW_FIRST:
    case BOX2_MOVE_BOXLIST_INPUT_BOX_ROW_SECOND:
    case BOX2_MOVE_BOXLIST_INPUT_BOX_ROW_THIRD:
    case BOX2_MOVE_BOXLIST_INPUT_BOX_ROW_LAST: {
        // The button's slot in the box list
        u32 slot = res - 34;

        Box2Obj_ShowBoxNameFrame(syswk, slot, TRUE);
        if (syswk->pickState == BOX2_PICK_RANGE_HELD) {
            return Box2Sequence_RangeDropKey(syswk, slot + 36, BOX2_SEQUENCE_RANGE_MAIN);
        }
        if (syswk->pickState == BOX2_PICK_KEY) {
            CancelRange(syswk);
        }
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        Box2Main_PokemonInfoOff(syswk);
        syswk->app->pickedTray = syswk->trayScroll + slot;
        if (syswk->app->pickedTray >= syswk->trayMax) {
            syswk->app->pickedTray -= syswk->trayMax;
        }
        if (syswk->app->pickedTray != syswk->tray) {
            return Box2Sequence_ScrollToPickedBox(syswk, BOX2_SEQUENCE_RANGE_MAIN);
        }
        break;
    }
    case CURSORMOVE_NONE:
        break;
    default:
        Box2Obj_ShowBoxNameFrame(syswk, 0, FALSE);
        if (syswk->pickState == BOX2_PICK_KEY) {
            u32 width, height;

            syswk->app->rangeSelect.endPosition = res;
            SortRangeEnds(syswk);
            syswk->pos =
                Box2Obj_GetTrayRangeStart(syswk->app->rangeSelect.startPosition, syswk->app->rangeSelect.endPosition);
            CursorMove_SetPosition(syswk->app->cursorMove, syswk->pos);
            Box2Ui_PlaceCursorActor(syswk, syswk->pos);
            Box2Obj_SetRangeRect(syswk, syswk->app->rangeSelect.startPosition, syswk->app->rangeSelect.endPosition, 0);
            Box2Obj_GetRangeSize(syswk->app->rangeSelect.startPosition, syswk->app->rangeSelect.endPosition, &width,
                                 &height);
            syswk->app->rangeWidth = width;
            syswk->app->rangeHeight = height;
            Box2Main_SetRangeFlags(syswk);
            if (Box2Main_GetRangeCount(syswk->app) != 0) {
                Box2Obj_PickUpRangeIcons(syswk, syswk->pos, width, height);
                Box2Obj_ResetRangeIconPriority(syswk->app, syswk->pos, width, height, FALSE);
                Box2Bmp_PutRangeCount(syswk);
                syswk->pickState = BOX2_PICK_RANGE_HELD;
                syswk->app->oldCurPosition = syswk->pos;
                return Box2Sequence_RangePickUpKey(syswk, syswk->pos, BOX2_SEQUENCE_RANGE_MAIN);
            }
            CancelRange(syswk);
        } else if (syswk->pickState == BOX2_PICK_RANGE_HELD) {
            if (Box2Main_RangePutCheck(syswk, syswk->tray, res) != FALSE) {
                Box2Obj_SetRangeAnim(syswk, 0);
                return Box2Sequence_RangeDropKey(syswk, res, BOX2_SEQUENCE_RANGE_MAIN);
            }
            GFL_SoundSEPlay(SEQ_SE_BEEP);
        } else {
            syswk->getTray = syswk->tray;
            syswk->pos = res;
            syswk->app->rangeSelect.startPosition = res;
            syswk->app->rangeSelect.endPosition = res;
            syswk->app->rangeByKey = TRUE;
            Box2Obj_SetRangeRect(syswk, res, res, 0);
            Box2Obj_SetRangeAnim(syswk, 1);
            syswk->pickState = BOX2_PICK_KEY;
            syswk->app->rangeWidth = 1;
            syswk->app->rangeHeight = 1;
            Box2Ui_SetButtonStates(syswk, res);
        }
        break;
    }
    return BOX2_SEQUENCE_RANGE_MAIN;
}

// Range mode: brings the party's frame out
static int Box2Sequence_RangePartyOut(Box2SystemWork *syswk) {
    u8 pos;

    switch (syswk->app->subSequence) {
    case BOX2_START_PARTY_MOVE_CLOSE_MENU:
        Box2Main_ClearRangeFlags(syswk);
        Box2Obj_ShowCursor(syswk, FALSE);
        Box2Obj_ShowBoxNameFrame(syswk, 0, FALSE);
        if (CursorMove_GetPosition(syswk->app->cursorMove) >= BOX2_PARTY_POSITION) {
            Box2Main_PokemonInfoOff(syswk);
        }
        if (syswk->moveMode == BOX2_MOVE_MODE_MENU) {
            Box2Obj_SetButtons(syswk, BOX2_BUTTON_ENABLED, BOX2_BUTTON_ENABLED, BOX2_BUTTON_HIDDEN,
                               BOX2_BUTTON_ENABLED);
            GFL_SoundSEPlay(SEQ_SE_SYS_42);
            syswk->app->subSequence++;
            return Box2Sequence_MovePartyFrameTo(syswk, BOX2_SEQUENCE_RANGE_PARTY_OUT);
        }
        return BOX2_SEQUENCE_ARRANGE_MOVE_START;
    case BOX2_START_PARTY_MOVE_OPEN_PARTY:
        if (syswk->fromParty == 1) {
            Box2Frame_PutPartyRightBelow(syswk->app->bgWindowFrame);
            Box2Frame_SlidePartyUp(syswk->app->bgWindowFrame);
            syswk->app->subSequence++;
            return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionPartyFrameMove, BOX2_SEQUENCE_RANGE_PARTY_OUT);
        }
        pos = CursorMove_GetPosition(syswk->app->cursorMove);
        if (pos >= BOX2_PARTY_POSITION) {
            pos = 0;
        }
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_ARRANGE_TRAY, pos);
        Box2Obj_SetCursorAnim(syswk, BOX2_CURSOR_ANIM_READY);
        Box2Obj_SetToolButtons(syswk, BOX2_ACTOR_MENU_MODE, TRUE);
        Box2Main_PokemonInfoPut(syswk, pos);
        syswk->app->subSequence = BOX2_START_PARTY_MOVE_CLOSE_MENU;
        return BOX2_SEQUENCE_ARRANGE_MAIN;
    case BOX2_START_PARTY_MOVE_READY:
        Box2Frame_ShowBoxListButton(syswk->app);
        syswk->app->subSequence = BOX2_START_PARTY_MOVE_CLOSE_MENU;
        return BOX2_SEQUENCE_MOVE_PARTY_SWITCH;
    }
    return BOX2_SEQUENCE_RANGE_PARTY_OUT;
}

// After a move in range mode: puts the cursor back, and says why a move failed
static int Box2Sequence_RangeMoveEnd(Box2SystemWork *syswk) {
    u8 pos;
    u8 n;

    Box2Main_PokemonDataMove(syswk);
    syswk->pickState = BOX2_PICK_NONE;
    syswk->getTray = BOX2_GET_NONE;
    if (syswk->app->moveErr == BOX2_MOVE_ERR_NONE) {
        pos = CursorMove_GetPosition(syswk->app->cursorMove);
    } else {
        CursorMove_SetPosition(syswk->app->cursorMove, syswk->pos);
        Box2Ui_PlaceCursorActor(syswk, syswk->pos);
        Box2Obj_ShowCursor(syswk, TRUE);
        pos = syswk->pos;
    }
    syswk->app->oldCurPosition = pos;
    FreePokemonMoveWork(syswk);
    if (Box2Frame_IsBoxListIn(syswk->app->bgWindowFrame) == TRUE) {
        if (syswk->nextSequence == BOX2_SEQUENCE_RANGE_PARTY_MAIN) {
            Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_MOVE_BOXLIST, pos);
            Box2Main_PokemonInfoPut(syswk, pos);
            syswk->nextSequence = BOX2_SEQUENCE_RANGE_MAIN;
            n = 0;
            if (Box2Main_GetPokemonParam(syswk, pos, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) == 0) {
                n = 2;
            }
        } else if (pos < BOX2_PARTY_POSITION &&
                   Box2Main_GetPokemonParam(syswk, pos, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) != 0) {
            Box2Main_PokemonInfoPut(syswk, pos);
            n = 0;
        } else {
            Box2Main_PokemonInfoOff(syswk);
            n = 2;
        }
    } else if (Box2Frame_IsPartyAtRight(syswk->app->bgWindowFrame) == TRUE) {
        if (syswk->nextSequence == BOX2_SEQUENCE_RANGE_MAIN) {
            pos = CursorMove_GetPosition(syswk->app->cursorMove);
            if (pos > 32) {
                pos = syswk->pos;
            }
            Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_MOVE_PARTY, pos);
            Box2Main_PokemonInfoPut(syswk, pos);
            syswk->nextSequence = BOX2_SEQUENCE_RANGE_PARTY_MAIN;
            n = 0;
            if (Box2Main_GetPokemonParam(syswk, pos, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) == 0) {
                n = 2;
            }
        } else if (pos < BOX2_BOXLIST_POSITION &&
                   Box2Main_GetPokemonParam(syswk, pos, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) != 0) {
            Box2Main_PokemonInfoPut(syswk, pos);
            n = 0;
        } else {
            Box2Main_PokemonInfoOff(syswk);
            n = 2;
        }
    } else if (pos < BOX2_BOXLIST_POSITION &&
               Box2Main_GetPokemonParam(syswk, pos, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) != 0) {
        Box2Main_PokemonInfoPut(syswk, pos);
        n = 0;
    } else {
        Box2Main_PokemonInfoOff(syswk);
        n = 2;
    }
    if (syswk->moveMode == BOX2_MOVE_MODE_MENU) {
        syswk->moveDone = 1;
        n = syswk->summaryButtonState;
    }
    Box2Obj_SetButtons(syswk, BOX2_BUTTON_ENABLED, BOX2_BUTTON_HIDDEN, n, BOX2_BUTTON_ENABLED);
    Box2Obj_SetRangeAnim(syswk, 0);
    switch (syswk->app->moveErr) {
    case BOX2_MOVE_ERR_MAIL:
        GFL_SoundSEPlay(SEQ_SE_BEEP);
        Box2Obj_ShowCursor(syswk, FALSE);
        Box2Bmp_PrintDenyMessage(syswk, BOX2_MOVE_ERR_MAIL, BOX2_WINDOW_MESSAGE);
        return BOX2_SEQUENCE_RANGE_MOVE_ERR_CLOSE;
    case BOX2_MOVE_ERR_LAST_BATTLER:
        GFL_SoundSEPlay(SEQ_SE_BEEP);
        Box2Obj_ShowCursor(syswk, FALSE);
        Box2Bmp_PrintDenyMessage(syswk, BOX2_MOVE_ERR_LAST_BATTLER, BOX2_WINDOW_MESSAGE);
        return BOX2_SEQUENCE_RANGE_MOVE_ERR_CLOSE;
    case BOX2_MOVE_ERR_EGG:
        GFL_SoundSEPlay(SEQ_SE_BEEP);
        Box2Obj_ShowCursor(syswk, FALSE);
        Box2Bmp_PrintDenyMessage(syswk, BOX2_MOVE_ERR_EGG, BOX2_WINDOW_MESSAGE);
        return BOX2_SEQUENCE_RANGE_MOVE_ERR_CLOSE;
    case BOX2_MOVE_ERR_BATTLE_BOX_LOCKED:
        GFL_SoundSEPlay(SEQ_SE_BEEP);
        Box2Obj_ShowCursor(syswk, FALSE);
        Box2Bmp_PrintBattleBoxLocked(syswk, FALSE);
        return BOX2_SEQUENCE_RANGE_MOVE_ERR_CLOSE;
    }
    if (syswk->param->mode == BOX2_MODE_MOVE_POKEMON) {
        if (Box2Frame_IsBoxListIn(syswk->app->bgWindowFrame) == TRUE) {
            Box2Frame_ShowPartyButton(syswk->app);
        } else {
            Box2Frame_ShowBoxListButton(syswk->app);
        }
    }
    return syswk->nextSequence;
}

// Closes the message about a move in range mode that failed
static int Box2Sequence_RangeMoveErrClose(Box2SystemWork *syswk) {
    if (Box2Sequence_TrgWait(syswk) == BOX2_SEQUENCE_TRGWAIT) {
        return BOX2_SEQUENCE_RANGE_MOVE_ERR_CLOSE;
    }
    if (CursorMove_IsCursorVisible(syswk->app->cursorMove) == TRUE) {
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_CURSOR, TRUE);
    }
    Box2Bmp_ClearMessageWindow(syswk->app, syswk->app->moveErr == BOX2_MOVE_ERR_BATTLE_BOX_LOCKED ? 27 : 24);
    Box2Main_PutMessageFrame(syswk);
    if (syswk->param->mode == BOX2_MODE_MOVE_POKEMON) {
        if (Box2Frame_IsBoxListIn(syswk->app->bgWindowFrame) == TRUE) {
            Box2Frame_ShowPartyButton(syswk->app);
        } else {
            Box2Frame_ShowBoxListButton(syswk->app);
        }
    }
    syswk->app->moveErr = BOX2_MOVE_ERR_NONE;
    return syswk->nextSequence;
}

// Range mode: puts the party's frame away
static int Box2Sequence_RangePartyAway(Box2SystemWork *syswk) {
    switch (syswk->app->subSequence) {
    case BOX2_MOVE_TO_PARTY_CLOSE_BOX_LIST:
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_CURSOR, FALSE);
        Box2Obj_ShowBoxNameFrame(syswk, 0, FALSE);
        GFL_SoundSEPlay(SEQ_SE_SYS_42);
        syswk->app->subSequence++;
        return Box2Sequence_MovePartyFrameTo(syswk, BOX2_SEQUENCE_RANGE_PARTY_AWAY);
    case BOX2_MOVE_TO_PARTY_OPEN_PARTY:
        Box2Frame_PutPartyRightBelow(syswk->app->bgWindowFrame);
        Box2Frame_SlidePartyUp(syswk->app->bgWindowFrame);
        if (syswk->pickState == BOX2_PICK_RANGE_HELD) {
            Box2Obj_PutPartyIconsLeftBelow(syswk, TRUE);
            Box2Obj_HidePartyRangeIcons(syswk);
        } else if (syswk->pickState == BOX2_PICK_NONE) {
            Box2Obj_PutPartyIconsLeftBelow(syswk, FALSE);
        }
        GFL_SoundSEPlay(SEQ_SE_SYS_42);
        syswk->app->subSequence++;
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionPartyFrameMove, BOX2_SEQUENCE_RANGE_PARTY_AWAY);
    case BOX2_MOVE_TO_PARTY_READY:
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_MOVE_PARTY, BOX2_PARTY_POSITION);
        Box2Ui_SetButtonStates(syswk, BOX2_PARTY_POSITION);
        if (syswk->pickState == BOX2_PICK_NONE) {
            Box2Main_PokemonInfoPut(syswk, BOX2_PARTY_POSITION);
        }
        Box2Frame_ShowBoxListButton(syswk->app);
        syswk->app->oldCurPosition = BOX2_PARTY_POSITION;
        if (syswk->pickState == BOX2_PICK_RANGE_HELD) {
            Box2Obj_ShowRangeIcons(syswk, FALSE);
        }
        syswk->app->subSequence = BOX2_MOVE_TO_PARTY_CLOSE_BOX_LIST;
        return BOX2_SEQUENCE_RANGE_PARTY_MAIN;
    }
    return BOX2_SEQUENCE_RANGE_PARTY_AWAY;
}

// Range mode: brings the party's frame in and puts the menu away
static int Box2Sequence_RangePartyIn(Box2SystemWork *syswk) {
    switch (syswk->app->subSequence) {
    case BOX2_QUICK_PARTY_IN_PREPARE:
        syswk->fromMenu = 0;
        if (Box2Frame_IsPartyAtRight(syswk->app->bgWindowFrame) == TRUE) {
            syswk->pos = CursorMove_GetPosition(syswk->app->cursorMove);
            syswk->app->subSequence = BOX2_QUICK_PARTY_IN_READY;
            break;
        }
        if (Box2Frame_IsPartyAtLeft(syswk->app->bgWindowFrame) == TRUE) {
            if (syswk->pos >= 6) {
                syswk->pos = BOX2_PARTY_POSITION;
            } else {
                syswk->pos += BOX2_PARTY_POSITION;
            }
        } else if (syswk->pos >= BOX2_PARTY_POSITION) {
            syswk->pos = 0;
        }
        syswk->getTray = BOX2_GET_NONE;
        Box2Main_PokemonInfoPut(syswk, syswk->pos);
        Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
        Box2Main_PutMessageFrame(syswk);
        Box2Frame_ShowBoxListButton(syswk->app);
        Box2Obj_ShowPokemonOutline(syswk, FALSE);
        Box2Obj_ShowCursor(syswk, FALSE);
        Box2Frame_SlideMenuOut(syswk->app->bgWindowFrame);
        syswk->app->subSequence++;
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionFrameMove, BOX2_SEQUENCE_RANGE_PARTY_IN);
    case BOX2_QUICK_PARTY_IN_CHECK_AND_SLIDE:
        if (syswk->param->mode == BOX2_MODE_BATTLE_BOX && syswk->param->battleBoxLocked == 1) {
            GFL_SoundSEPlay(SEQ_SE_BEEP);
            Box2Bmp_PrintBattleBoxLocked(syswk, FALSE);
            syswk->moveMode = BOX2_MOVE_MODE_MENU;
            syswk->app->subSequence = BOX2_QUICK_PARTY_IN_PREPARE;
            syswk->nextSequence = BOX2_SEQUENCE_SUB_PROC_RETURN;
            return BOX2_SEQUENCE_TRGWAIT;
        }
        syswk->app->subSequence++;
        if (Box2Frame_IsPartyAtLeft(syswk->app->bgWindowFrame) == TRUE) {
            Box2Frame_SlidePartyRight(syswk->app->bgWindowFrame);
        } else {
            Box2Frame_PutPartyRightBelow(syswk->app->bgWindowFrame);
            Box2Frame_SlidePartyUp(syswk->app->bgWindowFrame);
            Box2Obj_PutPartyIconsLeftBelow(syswk, FALSE);
        }
        GFL_SoundSEPlay(SEQ_SE_SYS_42);
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionPartyFrameMove, BOX2_SEQUENCE_RANGE_PARTY_IN);
    case BOX2_QUICK_PARTY_IN_READY:
        Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, FALSE);
        Box2Obj_ShowScrollArrows(syswk->app, TRUE);
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_MOVE_PARTY, syswk->pos);
        Box2Obj_SetCursorAnim(syswk, BOX2_CURSOR_ANIM_READY);
        syswk->app->oldCurPosition = syswk->pos;
        syswk->app->subSequence = BOX2_QUICK_PARTY_IN_PREPARE;
        if (Box2Main_GetPokemonParam(syswk, syswk->pos, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) == 0) {
            Box2Obj_SetButtons(syswk, BOX2_BUTTON_ENABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_DISABLED,
                               BOX2_BUTTON_ENABLED);
        } else {
            Box2Obj_SetButtons(syswk, BOX2_BUTTON_ENABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_ENABLED,
                               BOX2_BUTTON_ENABLED);
        }
        if (syswk->param->mode == BOX2_MODE_BATTLE_BOX) {
            Box2Frame_HidePartyButton(syswk->app);
            Box2Frame_HideBoxListButton(syswk->app);
            CursorMove_DisablePosition(syswk->app->cursorMove, BOX2_MOVE_PARTY_INPUT_BOXES);
        }
        Box2Obj_SetToolButtons(syswk, BOX2_ACTOR_RANGE_MODE, TRUE);
        return BOX2_SEQUENCE_RANGE_PARTY_MAIN;
    }
    return BOX2_SEQUENCE_RANGE_PARTY_IN;
}

// Picking a range with the party out: waits for a touch or for the cursor to pick or drop one
static int Box2Sequence_RangePartyMain(Box2SystemWork *syswk) {
    u32 i;
    u32 res;

    if ((GCTX_HIDGetPressedKeys() & PAD_BUTTON_SELECT) && syswk->pickState == BOX2_PICK_NONE) {
        Box2Main_ShowCursor(syswk);
        syswk->moveMode = BOX2_MOVE_MODE_MENU;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_RANGE_PARTY_SWITCH);
    }
    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_START) {
        if (syswk->pickState == BOX2_PICK_NONE) {
            u8 pos = CursorMove_GetPosition(syswk->app->cursorMove);

            Box2Sequence_SetGetPosition(syswk, pos, syswk->tray);
            syswk->subProcReturn = BOX2_SUBRETURN_MOVE_PARTY;
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            Box2Main_ShowCursor(syswk);
            return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_SEARCH_BUTTON, 1, BOX2_SEQUENCE_CALL_BOX_SEARCH);
        }
        return BOX2_SEQUENCE_RANGE_PARTY_MAIN;
    }

    if (syswk->pickState == BOX2_PICK_NONE) {
        res = Box2Ui_GetTrayPokemonTrigger();
        if (res != CURSORMOVE_NONE) {
            Box2Main_PokemonInfoPut(syswk, res);
            CursorMove_SetCursorVisible(syswk->app->cursorMove, FALSE);
            Box2Obj_SetRangeAnim(syswk, 1);
            Box2Obj_SetRangeRect(syswk, res, res, 0);
            syswk->app->rangeSelect.startPosition = (u8)res;
            syswk->app->rangeSelect.endPosition = (u8)res;
            syswk->app->rangeByKey = FALSE;
            syswk->pickState = BOX2_PICK_TOUCH_TRAY;
            syswk->getTray = syswk->tray;
            Box2Ui_SetButtonStates(syswk, res);
            return BOX2_SEQUENCE_RANGE_PARTY_MAIN;
        }
        res = Box2Ui_GetPartyPokemonTrigger();
        if (res != CURSORMOVE_NONE) {
            Box2Main_PokemonInfoPut(syswk, res + BOX2_PARTY_POSITION);
            CursorMove_SetCursorVisible(syswk->app->cursorMove, FALSE);
            Box2Obj_SetRangeAnim(syswk, 1);
            Box2Obj_SetRangeRect(syswk, res + BOX2_PARTY_POSITION, res + BOX2_PARTY_POSITION, 0);
            res += BOX2_PARTY_POSITION;
            syswk->app->rangeSelect.startPosition = (u8)res;
            syswk->app->rangeSelect.endPosition = (u8)res;
            syswk->app->rangeByKey = FALSE;
            syswk->pickState = BOX2_PICK_TOUCH_PARTY;
            syswk->getTray = BOX2_GET_NONE;
            Box2Ui_SetButtonStates(syswk, res);
            return BOX2_SEQUENCE_RANGE_PARTY_MAIN;
        }
    } else if (syswk->pickState == BOX2_PICK_TOUCH_TRAY) {
        if (GFL_HIDIsTouchHeld() == TRUE) {
            res = Box2Ui_GetTrayPokemonHeld();
            if (res != CURSORMOVE_NONE) {
                Box2Obj_SetRangeRect(syswk, syswk->app->rangeSelect.startPosition, res, 0);
                syswk->app->rangeSelect.endPosition = res;
            }
        } else {
            u32 width, height;

            SortRangeEnds(syswk);
            syswk->pos =
                Box2Obj_GetTrayRangeStart(syswk->app->rangeSelect.startPosition, syswk->app->rangeSelect.endPosition);
            CursorMove_SetPosition(syswk->app->cursorMove, syswk->pos);
            Box2Ui_PlaceCursorActor(syswk, syswk->pos);
            Box2Obj_SetRangeRect(syswk, syswk->app->rangeSelect.startPosition, syswk->app->rangeSelect.endPosition, 0);
            Box2Obj_GetRangeSize(syswk->app->rangeSelect.startPosition, syswk->app->rangeSelect.endPosition, &width,
                                 &height);
            syswk->app->rangeWidth = width;
            syswk->app->rangeHeight = height;
            Box2Main_SetRangeFlags(syswk);
            if (Box2Main_GetRangeCount(syswk->app) != 0) {
                Box2Obj_PickUpRangeIcons(syswk, syswk->pos, width, height);
                Box2Obj_ResetRangeIconPriority(syswk->app, syswk->pos, width, height, FALSE);
                Box2Bmp_PutRangeCount(syswk);
                syswk->pickState = BOX2_PICK_RANGE_HELD;
                syswk->app->oldCurPosition = syswk->pos;
            } else {
                CancelRange(syswk);
            }
        }
        return BOX2_SEQUENCE_RANGE_PARTY_MAIN;
    } else if (syswk->pickState == BOX2_PICK_TOUCH_PARTY) {
        if (GFL_HIDIsTouchHeld() == TRUE) {
            if (Box2Ui_IsPartyRightHeld() == TRUE) {
                res = Box2Ui_GetPartyPokemonHeld();
                if (res != CURSORMOVE_NONE) {
                    Box2Obj_SetRangeRect(syswk, syswk->app->rangeSelect.startPosition, res + BOX2_PARTY_POSITION, 0);
                    syswk->app->rangeSelect.endPosition = res + BOX2_PARTY_POSITION;
                }
            }
        } else {
            u32 width, height;

            SortRangeEnds(syswk);
            syswk->pos =
                Box2Obj_GetPartyRangeStart(syswk->app->rangeSelect.startPosition, syswk->app->rangeSelect.endPosition);
            CursorMove_SetPosition(syswk->app->cursorMove, syswk->pos);
            Box2Ui_PlaceCursorActor(syswk, syswk->pos);
            Box2Obj_SetRangeRect(syswk, syswk->app->rangeSelect.startPosition, syswk->app->rangeSelect.endPosition, 0);
            Box2Obj_GetRangeSize(syswk->app->rangeSelect.startPosition, syswk->app->rangeSelect.endPosition, &width,
                                 &height);
            syswk->app->rangeWidth = width;
            syswk->app->rangeHeight = height;
            Box2Main_SetRangeFlags(syswk);
            if (Box2Main_GetRangeCount(syswk->app) != 0) {
                Box2Obj_PickUpRangeIcons(syswk, syswk->pos, width, height);
                Box2Obj_ResetRangeIconPriority(syswk->app, syswk->pos, width, height, FALSE);
                Box2Bmp_PutRangeCount(syswk);
                syswk->pickState = BOX2_PICK_RANGE_HELD;
                syswk->app->oldCurPosition = syswk->pos;
            } else {
                CancelRange(syswk);
            }
        }
        return BOX2_SEQUENCE_RANGE_PARTY_MAIN;
    } else if (syswk->pickState == BOX2_PICK_RANGE_HELD && syswk->app->rangeByKey == FALSE) {
        if (syswk->pos < BOX2_PARTY_POSITION) {
            res = Box2Ui_GetTrayPokemonTrigger();
            if (res != CURSORMOVE_NONE) {
                for (i = 0; i < syswk->app->rangeHeight; i++) {
                    if (res >= syswk->pos + i * 6 && res < syswk->app->rangeWidth + (syswk->pos + i * 6)) {
                        GFL_SoundSEPlay(SEQ_SE_SYS_39);
                        GFL_HIDGetTouchPressedPoint(&syswk->app->tpx, &syswk->app->tpy);
                        CursorMove_SetPosition(syswk->app->cursorMove, syswk->pos);
                        Box2Main_PokemonInfoPut(syswk, syswk->pos);
                        syswk->app->rangeByKey = TRUE;
                        return Box2Sequence_RangePickUpTouched(syswk, BOX2_SEQUENCE_RANGE_PARTY_MAIN);
                    }
                }
            }
        } else {
            res = Box2Ui_GetPartyPokemonTrigger();
            if (res != CURSORMOVE_NONE) {
                // The range's first slot in the party
                u32 top = syswk->pos - BOX2_PARTY_POSITION;

                for (i = 0; i < syswk->app->rangeHeight; i++) {
                    if (res >= top + i * 2 && res < syswk->app->rangeWidth + (top + i * 2)) {
                        GFL_SoundSEPlay(SEQ_SE_SYS_39);
                        Box2Obj_SetRangeRect(syswk, syswk->app->rangeSelect.startPosition,
                                             syswk->app->rangeSelect.endPosition, 1);
                        GFL_HIDGetTouchPressedPoint(&syswk->app->tpx, &syswk->app->tpy);
                        CursorMove_SetPosition(syswk->app->cursorMove, syswk->pos);
                        Box2Main_PokemonInfoPut(syswk, syswk->pos);
                        syswk->app->rangeByKey = TRUE;
                        return Box2Sequence_RangePickUpTouched(syswk, BOX2_SEQUENCE_RANGE_PARTY_MAIN);
                    }
                }
            }
        }
    }

    res = Box2Ui_UpdateCursor6(syswk);
    if (res != CURSORMOVE_NONE) {
        syswk->app->rangeByKey = TRUE;
    }
    switch (res) {
    case BOX2_MOVE_PARTY_INPUT_TITLE:
        if (syswk->pickState == BOX2_PICK_NONE) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            Box2Main_PokemonInfoOff(syswk);
            return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_BOX_MENU_OPEN);
        }
        if (syswk->pickState == BOX2_PICK_KEY) {
            CancelRange(syswk);
            Box2Main_PokemonInfoOff(syswk);
        }
        break;
    case BOX2_MOVE_PARTY_INPUT_SCROLL_LEFT:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        CursorMove_SetPosition(syswk->app->cursorMove, BOX2_BOXLIST_POSITION);
        Box2Ui_PlaceCursorActor(syswk, BOX2_BOXLIST_POSITION);
        Box2Ui_SetButtonStates(syswk, BOX2_BOXLIST_POSITION);
        syswk->app->oldCurPosition = BOX2_BOXLIST_POSITION;
        if (syswk->pickState == BOX2_PICK_NONE) {
            Box2Main_PokemonSelectOff(syswk);
        } else if (syswk->pickState == BOX2_PICK_KEY) {
            Box2Main_PokemonSelectOff(syswk);
            CancelRange(syswk);
        } else {
            Box2Obj_MoveHeldIcons(syswk);
        }
        return Box2Sequence_ScrollTrayLeft(syswk, 0, BOX2_SEQUENCE_RANGE_PARTY_MAIN);
    case BOX2_MOVE_PARTY_INPUT_SCROLL_RIGHT:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        CursorMove_SetPosition(syswk->app->cursorMove, BOX2_BOXLIST_POSITION);
        Box2Ui_PlaceCursorActor(syswk, BOX2_BOXLIST_POSITION);
        Box2Ui_SetButtonStates(syswk, BOX2_BOXLIST_POSITION);
        syswk->app->oldCurPosition = BOX2_BOXLIST_POSITION;
        if (syswk->pickState == BOX2_PICK_NONE) {
            Box2Main_PokemonSelectOff(syswk);
        } else if (syswk->pickState == BOX2_PICK_KEY) {
            Box2Main_PokemonSelectOff(syswk);
            CancelRange(syswk);
        } else {
            Box2Obj_MoveHeldIcons(syswk);
        }
        return Box2Sequence_ScrollTrayRight(syswk, 0, BOX2_SEQUENCE_RANGE_PARTY_MAIN);
    case BOX2_MOVE_PARTY_INPUT_BOXES:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        if (syswk->pickState == BOX2_PICK_NONE) {
            Box2Main_PokemonInfoOff(syswk);
        } else if (syswk->pickState == BOX2_PICK_KEY) {
            CancelRange(syswk);
            Box2Main_PokemonInfoOff(syswk);
        }
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_BOX_LIST_BUTTON,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_RANGE_PARTY_CLOSE));
    case BOX2_MOVE_PARTY_INPUT_SUMMARY: {
        u8 pos;

        if (syswk->pickState != BOX2_PICK_NONE) {
            break;
        }
        pos = CursorMove_GetPosition(syswk->app->cursorMove);
        if (pos >= BOX2_BOXLIST_POSITION ||
            Box2Main_GetPokemonParam(syswk, pos, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) == 0) {
            break;
        }
        syswk->pos = pos;
        syswk->getTray = syswk->tray;
        syswk->subProcReturn = BOX2_SUBRETURN_MOVE_PARTY;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_SUMMARY_BUTTON, 1, BOX2_SEQUENCE_CALL_POKEMON_STATUS);
    }
    case BOX2_MOVE_PARTY_INPUT_BACK:
        if (syswk->pickState != BOX2_PICK_NONE) {
            break;
        }
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        syswk->moveMode = BOX2_MOVE_MODE_MENU;
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_BACK_BUTTON, 9,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_RANGE_PARTY_SWITCH));
    case BOX2_MOVE_PARTY_INPUT_MENU_MODE:
        if (syswk->pickState != BOX2_PICK_NONE) {
            break;
        }
        syswk->moveMode = BOX2_MOVE_MODE_MENU;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_RANGE_PARTY_SWITCH);
    case BOX2_MOVE_PARTY_INPUT_SINGLE_MODE:
        if (syswk->pickState != BOX2_PICK_NONE) {
            break;
        }
        syswk->moveMode = BOX2_MOVE_MODE_SINGLE;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_RANGE_PARTY_SWITCH);
    case BOX2_MOVE_PARTY_INPUT_RANGE_MODE:
        break;
    case BOX2_MOVE_PARTY_INPUT_SEARCH: {
        u8 pos;

        if (syswk->pickState != BOX2_PICK_NONE) {
            break;
        }
        pos = CursorMove_GetPosition(syswk->app->cursorMove);
        Box2Sequence_SetGetPosition(syswk, pos, syswk->tray);
        syswk->subProcReturn = BOX2_SUBRETURN_MOVE_PARTY;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_SEARCH_BUTTON, 1, BOX2_SEQUENCE_CALL_BOX_SEARCH);
    }
    case CURSORMOVE_CANCEL:
        if (syswk->pickState == BOX2_PICK_KEY) {
            u8 pos = CursorMove_GetPosition(syswk->app->cursorMove);

            if (pos < BOX2_BOXLIST_POSITION) {
                Box2Main_PokemonInfoPut(syswk, pos);
            } else {
                Box2Main_PokemonInfoOff(syswk);
            }
            CancelRange(syswk);
            break;
        }
        if (syswk->pickState != BOX2_PICK_NONE) {
            Box2Obj_SetRangeAnim(syswk, 0);
            return Box2Sequence_RangeDropKey(syswk, BOX2_GET_NONE, BOX2_SEQUENCE_RANGE_PARTY_MAIN);
        }
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        syswk->moveMode = BOX2_MOVE_MODE_MENU;
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_BACK_BUTTON, 9,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_RANGE_PARTY_SWITCH));
    case CURSORMOVE_SCROLL_L:
        if (CursorMove_GetPosition(syswk->app->cursorMove) == BOX2_BOXLIST_POSITION) {
            if (syswk->pickState == BOX2_PICK_KEY) {
                Box2Main_PokemonSelectOff(syswk);
                CancelRange(syswk);
            }
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            return Box2Sequence_ScrollTrayLeft(syswk, 0, BOX2_SEQUENCE_RANGE_PARTY_MAIN);
        }
        break;
    case CURSORMOVE_SCROLL_R:
        if (CursorMove_GetPosition(syswk->app->cursorMove) == BOX2_BOXLIST_POSITION) {
            if (syswk->pickState == BOX2_PICK_KEY) {
                Box2Main_PokemonSelectOff(syswk);
                CancelRange(syswk);
            }
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            return Box2Sequence_ScrollTrayRight(syswk, 0, BOX2_SEQUENCE_RANGE_PARTY_MAIN);
        }
        break;
    case CURSORMOVE_CURSOR_ON:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        break;
    case CURSORMOVE_CURSOR_MOVE: {
        u8 pos;

        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        pos = CursorMove_GetPosition(syswk->app->cursorMove);
        if (syswk->pickState == BOX2_PICK_NONE) {
            if (pos < BOX2_BOXLIST_POSITION) {
                Box2Main_PokemonInfoPut(syswk, pos);
            } else {
                Box2Main_PokemonInfoOff(syswk);
            }
        } else if (syswk->pickState == BOX2_PICK_KEY) {
            // The range stays in the tray or in the party it started in
            if (syswk->app->rangeSelect.startPosition < BOX2_PARTY_POSITION) {
                if (pos < BOX2_PARTY_POSITION) {
                    Box2Obj_SetRangeRect(syswk, syswk->app->rangeSelect.startPosition, pos, 0);
                }
            } else if (pos >= BOX2_PARTY_POSITION && pos < BOX2_BOXLIST_POSITION) {
                Box2Obj_SetRangeRect(syswk, syswk->app->rangeSelect.startPosition, pos, 0);
            }
        }
        return Box2Sequence_RunRequestedVFunction(syswk,
                                                  Box2Sequence_PokemonMoveEndTo(syswk, BOX2_SEQUENCE_RANGE_PARTY_MAIN));
    }
    case CURSORMOVE_SCROLL_D:
    case CURSORMOVE_SCROLL_U:
    case CURSORMOVE_NONE:
        break;
    default:
        if (syswk->pickState == BOX2_PICK_KEY) {
            u32 width, height;

            if ((syswk->app->rangeSelect.endPosition < BOX2_PARTY_POSITION && res >= BOX2_PARTY_POSITION) ||
                (syswk->app->rangeSelect.endPosition >= BOX2_PARTY_POSITION && res < BOX2_PARTY_POSITION)) {
                CancelRange(syswk);
                Box2Main_PokemonInfoPut(syswk, CursorMove_GetPosition(syswk->app->cursorMove));
                break;
            }
            syswk->app->rangeSelect.endPosition = res;
            SortRangeEnds(syswk);
            if (syswk->app->rangeSelect.startPosition < BOX2_PARTY_POSITION) {
                syswk->pos = Box2Obj_GetTrayRangeStart(syswk->app->rangeSelect.startPosition,
                                                       syswk->app->rangeSelect.endPosition);
            } else {
                syswk->pos = Box2Obj_GetPartyRangeStart(syswk->app->rangeSelect.startPosition,
                                                        syswk->app->rangeSelect.endPosition);
            }
            CursorMove_SetPosition(syswk->app->cursorMove, syswk->pos);
            Box2Ui_PlaceCursorActor(syswk, syswk->pos);
            Box2Obj_SetRangeRect(syswk, syswk->app->rangeSelect.startPosition, syswk->app->rangeSelect.endPosition, 0);
            Box2Obj_GetRangeSize(syswk->app->rangeSelect.startPosition, syswk->app->rangeSelect.endPosition, &width,
                                 &height);
            syswk->app->rangeWidth = width;
            syswk->app->rangeHeight = height;
            Box2Main_SetRangeFlags(syswk);
            if (Box2Main_GetRangeCount(syswk->app) != 0) {
                Box2Obj_PickUpRangeIcons(syswk, syswk->pos, width, height);
                Box2Obj_ResetRangeIconPriority(syswk->app, syswk->pos, width, height, FALSE);
                Box2Bmp_PutRangeCount(syswk);
                syswk->pickState = BOX2_PICK_RANGE_HELD;
                syswk->app->oldCurPosition = syswk->pos;
                return Box2Sequence_RangePickUpKey(syswk, syswk->pos, BOX2_SEQUENCE_RANGE_PARTY_MAIN);
            }
            CancelRange(syswk);
        } else if (syswk->pickState == BOX2_PICK_RANGE_HELD) {
            if (Box2Main_RangePutCheck(syswk, syswk->tray, res) != FALSE) {
                Box2Obj_SetRangeAnim(syswk, 0);
                return Box2Sequence_RangeDropKey(syswk, res, BOX2_SEQUENCE_RANGE_PARTY_MAIN);
            }
            GFL_SoundSEPlay(SEQ_SE_BEEP);
        } else {
            if (res < BOX2_PARTY_POSITION) {
                syswk->getTray = syswk->tray;
            }
            syswk->pos = (u8)res;
            syswk->app->rangeSelect.startPosition = (u8)res;
            syswk->app->rangeSelect.endPosition = (u8)res;
            syswk->app->rangeByKey = TRUE;
            Box2Obj_SetRangeRect(syswk, res, res, 0);
            Box2Obj_SetRangeAnim(syswk, 1);
            syswk->pickState = BOX2_PICK_KEY;
            syswk->app->rangeWidth = 1;
            syswk->app->rangeHeight = 1;
            Box2Ui_SetButtonStates(syswk, res);
        }
        break;
    }
    return BOX2_SEQUENCE_RANGE_PARTY_MAIN;
}

// Range mode: puts the party's frame away or out
static int Box2Sequence_RangePartySwitch(Box2SystemWork *syswk) {
    u8 pos;

    switch (syswk->app->subSequence) {
    case BOX2_QUICK_PARTY_SWITCH_PREPARE:
        Box2Main_ClearRangeFlags(syswk);
        if (syswk->moveMode == BOX2_MOVE_MODE_MENU) {
            Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_CURSOR, FALSE);
            Box2Obj_SetButtons(syswk, BOX2_BUTTON_ENABLED, BOX2_BUTTON_ENABLED, BOX2_BUTTON_HIDDEN,
                               BOX2_BUTTON_ENABLED);
            if (syswk->fromParty == 0) {
                Box2Frame_SlidePartyDown(syswk->app->bgWindowFrame);
                syswk->app->subSequence = BOX2_QUICK_PARTY_SWITCH_RESUME_TRAY;
            } else {
                Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, TRUE);
                Box2Obj_ShowScrollArrows(syswk->app, FALSE);
                Box2Frame_SlidePartyLeft(syswk->app->bgWindowFrame);
                syswk->app->subSequence = BOX2_QUICK_PARTY_SWITCH_RESUME_PARTY;
            }
            GFL_SoundSEPlay(SEQ_SE_SYS_42);
            return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionPartyFrameMove, BOX2_SEQUENCE_RANGE_PARTY_SWITCH);
        }
        return BOX2_SEQUENCE_MOVE_PARTY_IN;
    case BOX2_QUICK_PARTY_SWITCH_RESUME_PARTY:
        syswk->app->subSequence = BOX2_QUICK_PARTY_SWITCH_PREPARE;
        pos = CursorMove_GetPosition(syswk->app->cursorMove);
        if (pos < BOX2_PARTY_POSITION || pos >= BOX2_BOXLIST_POSITION) {
            pos = 0;
        } else {
            pos -= BOX2_PARTY_POSITION;
        }
        Box2Main_PokemonInfoPut(syswk, pos + BOX2_PARTY_POSITION);
        Box2Obj_SetCursorAnim(syswk, BOX2_CURSOR_ANIM_READY);
        Box2Obj_SetToolButtons(syswk, BOX2_ACTOR_MENU_MODE, TRUE);
        if (syswk->param->mode == BOX2_MODE_MOVE_POKEMON) {
            Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_ARRANGE_PARTY, pos);
            return BOX2_SEQUENCE_ARRANGE_PARTY_MAIN;
        }
        Box2Frame_ShowBoxListButton(syswk->app);
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_BATTLE_BOX_PARTY, pos);
        return BOX2_SEQUENCE_ARRANGE_BOX_PARTY_MAIN;
    case BOX2_QUICK_PARTY_SWITCH_RESUME_TRAY:
        syswk->app->subSequence = BOX2_QUICK_PARTY_SWITCH_PREPARE;
        pos = CursorMove_GetPosition(syswk->app->cursorMove);
        if (pos >= BOX2_PARTY_POSITION) {
            pos = 0;
        }
        Box2Main_PokemonInfoPut(syswk, pos);
        Box2Frame_ShowPartyButton(syswk->app);
        Box2Obj_SetCursorAnim(syswk, BOX2_CURSOR_ANIM_READY);
        Box2Obj_SetToolButtons(syswk, BOX2_ACTOR_MENU_MODE, TRUE);
        if (syswk->param->mode == BOX2_MODE_BATTLE_BOX) {
            Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_BATTLE_BOX_TRAY, pos);
            return BOX2_SEQUENCE_ARRANGE_BOX_MAIN;
        }
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_ARRANGE_TRAY, pos);
        return BOX2_SEQUENCE_ARRANGE_MAIN;
    }
    return BOX2_SEQUENCE_RANGE_PARTY_SWITCH;
}

// Range mode: closes the party's frame
static int Box2Sequence_RangePartyClose(Box2SystemWork *syswk) {
    switch (syswk->app->subSequence) {
    case BOX2_QUICK_PARTY_CLOSE_CLOSE_PARTY:
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_CURSOR, FALSE);
        Box2Frame_SlidePartyDown(syswk->app->bgWindowFrame);
        GFL_SoundSEPlay(SEQ_SE_SYS_42);
        syswk->app->subSequence++;
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionPartyFrameMove, BOX2_SEQUENCE_RANGE_PARTY_CLOSE);
    case BOX2_QUICK_PARTY_CLOSE_OPEN_BOX_LIST:
        GFL_SoundSEPlay(SEQ_SE_SYS_42);
        if (Box2Frame_IsBoxListIn(syswk->app->bgWindowFrame) == FALSE) {
            syswk->trayScroll = syswk->tray;
        }
        syswk->app->subSequence++;
        return Box2Sequence_MovePartyFrame(syswk, BOX2_SEQUENCE_RANGE_PARTY_CLOSE);
    case BOX2_QUICK_PARTY_CLOSE_READY:
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_MOVE_BOXLIST, BOX2_MOVE_BOXLIST_INPUT_PARTY);
        Box2Frame_ShowPartyButton(syswk->app);
        syswk->app->oldCurPosition = 39;
        syswk->app->subSequence = BOX2_QUICK_PARTY_CLOSE_CLOSE_PARTY;
        return BOX2_SEQUENCE_RANGE_MAIN;
    }
    return BOX2_SEQUENCE_RANGE_PARTY_CLOSE;
}

// Brings the party's frame out
static int Box2Sequence_ArrangePartyOut(Box2SystemWork *syswk) {
    switch (syswk->app->subSequence) {
    case BOX2_MENU_PARTY_OUT_OPEN_PARTY:
        Box2Main_PokemonSelectOff(syswk);
        Box2Main_PutMessageFrame(syswk);
        Box2Obj_ShowScrollArrows(syswk->app, FALSE);
        Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, TRUE);
        Box2Obj_ShowCursor(syswk, FALSE);
        Box2Frame_PutPartyLeftBelow(syswk->app->bgWindowFrame);
        Box2Frame_SlidePartyUp(syswk->app->bgWindowFrame);
        Box2Obj_PutPartyIconsLeftBelow(syswk, FALSE);
        if (syswk->param->mode == BOX2_MODE_MOVE_ITEMS) {
            Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_PARTY_AND_HELD | BOX2_ICON_CHECK_ELIGIBILITY, TRUE);
        }
        GFL_SoundSEPlay(SEQ_SE_SYS_42);
        syswk->app->subSequence++;
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionPartyFrameMove, BOX2_SEQUENCE_ARRANGE_PARTY_OUT);
    case BOX2_MENU_PARTY_OUT_READY:
        syswk->app->subSequence = BOX2_MENU_PARTY_OUT_OPEN_PARTY;
        Box2Main_PokemonInfoPut(syswk, BOX2_PARTY_POSITION);
        Box2Frame_ShowBoxListButton(syswk->app);
        if (syswk->param->mode == BOX2_MODE_MOVE_ITEMS) {
            Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_ITEM_PARTY, 0);
            return BOX2_SEQUENCE_ITEM_PARTY_MAIN;
        }
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_ARRANGE_PARTY, 0);
        return BOX2_SEQUENCE_ARRANGE_PARTY_MAIN;
    }
    return BOX2_SEQUENCE_ARRANGE_PARTY_OUT;
}

// The party's main state: waits for a touch or for the cursor to pick something
static int Box2Sequence_ArrangePartyMain(Box2SystemWork *syswk) {
    u32 res;

    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_SELECT) {
        syswk->fromParty = 1;
        return Box2Sequence_NextMoveMode(syswk, BOX2_SEQUENCE_MOVE_PARTY_IN);
    }
    if ((GCTX_HIDGetPressedKeys() & PAD_BUTTON_START) && Box2Frame_IsMenuOnScreen(syswk->app->bgWindowFrame) == FALSE) {
        syswk->getTray = syswk->tray;
        syswk->pos = CursorMove_GetPosition(syswk->app->cursorMove) + BOX2_PARTY_POSITION;
        syswk->subProcReturn = BOX2_SUBRETURN_MOVE_PARTY;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        Box2Main_ShowCursor(syswk);
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_SEARCH_BUTTON, 1, BOX2_SEQUENCE_CALL_BOX_SEARCH);
    }

    res = Box2Ui_GetLeftPartyPokemonTrigger();
    if (res != CURSORMOVE_NONE) {
        CursorMove_SetCursorVisible(syswk->app->cursorMove, FALSE);
        if (Box2Main_GetPokemonParam(syswk, res + BOX2_PARTY_POSITION, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) !=
            0) {
            GFL_SoundSEPlay(SEQ_SE_SYS_39);
            GFL_HIDGetTouchPressedPoint(&syswk->app->tpx, &syswk->app->tpy);
            if (Box2Frame_IsMenuOnScreen(syswk->app->bgWindowFrame) == FALSE) {
                Box2Bmp_OpenMenu(syswk, sArrangeMenu, 6);
            }
            Box2Main_PokemonInfoPut(syswk, res + BOX2_PARTY_POSITION);
            return Box2Sequence_ArrangePartyPickUpTouched(syswk, res + BOX2_PARTY_POSITION);
        }
        CursorMove_SetPosition(syswk->app->cursorMove, res);
        Box2Ui_PlaceCursorActor(syswk, res);
        Box2Main_PokemonInfoOff(syswk);
        if (Box2Frame_IsMenuOnScreen(syswk->app->bgWindowFrame) == TRUE) {
            Box2Frame_SlideMenuOut(syswk->app->bgWindowFrame);
            Box2Obj_ShowPokemonOutline(syswk, FALSE);
            Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
            Box2Main_PutMessageFrame(syswk);
            Box2Frame_ShowBoxListButton(syswk->app);
            return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionFrameMove, BOX2_SEQUENCE_ARRANGE_PARTY_MAIN);
        }
        return BOX2_SEQUENCE_ARRANGE_PARTY_MAIN;
    }

    res = Box2Ui_UpdateCursor5(syswk);
    switch (res) {
    case BOX2_ARRANGE_PARTY_INPUT_BOXES:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_PARTY_BUTTON,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_ARRANGE_PARTY_AWAY));
    case BOX2_ARRANGE_PARTY_INPUT_CLOSE:
        GFL_SoundSEPlay(SEQ_SE_CLOSE1);
        syswk->param->closed = TRUE;
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_CLOSE_BUTTON, 8, BOX2_SEQUENCE_LEAVE_STATE);
    case BOX2_ARRANGE_PARTY_INPUT_BACK:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_BACK_BUTTON, 9,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_ARRANGE_PARTY_AWAY));
    case BOX2_ARRANGE_PARTY_INPUT_MOVE:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        syswk->fromParty = 1;
        syswk->moveMode = BOX2_MOVE_MODE_MENU;
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_FIRST,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_MOVE_PARTY_IN));
    case BOX2_ARRANGE_PARTY_INPUT_SUMMARY:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        syswk->getTray = syswk->tray;
        syswk->subProcReturn = BOX2_SUBRETURN_MENU_PARTY;
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_SECOND, BOX2_SEQUENCE_CALL_POKEMON_STATUS);
    case BOX2_ARRANGE_PARTY_INPUT_HELD_ITEMS:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        syswk->subProcReturn = BOX2_SUBRETURN_MENU_PARTY;
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_THIRD,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_TAKE_ITEM));
    case BOX2_ARRANGE_PARTY_INPUT_MARKINGS:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_FOURTH,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_MARKING_OPEN));
    case BOX2_ARRANGE_PARTY_INPUT_RELEASE:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_FIFTH,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_RELEASE_CHECK));
    case BOX2_ARRANGE_PARTY_INPUT_CANCEL: {
        u8 pos;

        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        pos = syswk->pos - BOX2_PARTY_POSITION;
        Box2Ui_StartCursorMove(syswk->app, pos, CursorMove_GetPosition(syswk->app->cursorMove));
        CursorMove_SetPosition(syswk->app->cursorMove, pos);
        syswk->app->oldCurPosition = pos;
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_LAST, BOX2_SEQUENCE_ARRANGE_PARTY_MENU_CLOSE);
    }
    case BOX2_ARRANGE_PARTY_INPUT_MENU_MODE:
        break;
    case BOX2_ARRANGE_PARTY_INPUT_SINGLE_MODE:
        syswk->fromParty = 1;
        syswk->moveMode = BOX2_MOVE_MODE_SINGLE;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_SetMoveMode(syswk, BOX2_SEQUENCE_MOVE_PARTY_IN);
    case BOX2_ARRANGE_PARTY_INPUT_RANGE_MODE:
        syswk->fromParty = 1;
        syswk->moveMode = BOX2_MOVE_MODE_RANGE;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_SetMoveMode(syswk, BOX2_SEQUENCE_RANGE_PARTY_IN);
    case BOX2_ARRANGE_PARTY_INPUT_SEARCH:
        syswk->getTray = syswk->tray;
        syswk->pos = CursorMove_GetPosition(syswk->app->cursorMove) + BOX2_PARTY_POSITION;
        syswk->subProcReturn = BOX2_SUBRETURN_MOVE_PARTY;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_SEARCH_BUTTON, 1, BOX2_SEQUENCE_CALL_BOX_SEARCH);
    case CURSORMOVE_CURSOR_ON:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        break;
    case CURSORMOVE_CURSOR_MOVE: {
        u8 pos = CursorMove_GetPosition(syswk->app->cursorMove);

        if (pos < PARTY_SIZE) {
            Box2Main_PokemonInfoPut(syswk, pos + BOX2_PARTY_POSITION);
        } else if (pos == BOX2_ARRANGE_PARTY_INPUT_BOXES) {
            Box2Main_PokemonInfoOff(syswk);
        }
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        return Box2Sequence_RunRequestedVFunction(
            syswk, Box2Sequence_PokemonMoveEndTo(syswk, BOX2_SEQUENCE_ARRANGE_PARTY_MAIN));
    }
    case CURSORMOVE_CANCEL:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        if (Box2Frame_IsMenuOnScreen(syswk->app->bgWindowFrame) == TRUE) {
            u8 pos = syswk->pos - BOX2_PARTY_POSITION;

            Box2Ui_StartCursorMove(syswk->app, pos, CursorMove_GetPosition(syswk->app->cursorMove));
            CursorMove_SetPosition(syswk->app->cursorMove, pos);
            syswk->app->oldCurPosition = pos;
            return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_LAST, BOX2_SEQUENCE_ARRANGE_PARTY_MENU_CLOSE);
        }
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_BACK_BUTTON, 9,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_ARRANGE_PARTY_AWAY));
    case CURSORMOVE_NONE:
    case CURSORMOVE_SCROLL_R:
    case CURSORMOVE_SCROLL_L:
    case CURSORMOVE_SCROLL_D:
    case CURSORMOVE_SCROLL_U:
        break;
    default:
        if (Box2Main_GetPokemonParam(syswk, res + BOX2_PARTY_POSITION, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) !=
            0) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            Box2Bmp_OpenMenu(syswk, sArrangeMenu, 6);
            Box2Main_PokemonInfoPut(syswk, res + BOX2_PARTY_POSITION);
            Box2Ui_StartCursorMove(syswk->app, BOX2_ARRANGE_PARTY_INPUT_MOVE,
                                   CursorMove_GetPosition(syswk->app->cursorMove));
            CursorMove_SetPosition(syswk->app->cursorMove, BOX2_ARRANGE_PARTY_INPUT_MOVE);
            syswk->app->oldCurPosition = BOX2_ARRANGE_PARTY_INPUT_MOVE;
            return Box2Sequence_OpenPartyPokemonMenu(syswk, res + BOX2_PARTY_POSITION,
                                                     BOX2_SEQUENCE_ARRANGE_PARTY_MAIN);
        }
        break;
    }
    return BOX2_SEQUENCE_ARRANGE_PARTY_MAIN;
}

// Puts the party's frame away
static int Box2Sequence_ArrangePartyAway(Box2SystemWork *syswk) {
    switch (syswk->app->subSequence) {
    case BOX2_MENU_PARTY_AWAY_CLOSE_PARTY:
        Box2Main_PokemonSelectOff(syswk);
        Box2Main_PutMessageFrame(syswk);
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_CURSOR, FALSE);
        Box2Frame_SlidePartyDown(syswk->app->bgWindowFrame);
        GFL_SoundSEPlay(SEQ_SE_SYS_42);
        syswk->app->subSequence++;
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionPartyFrameMove, BOX2_SEQUENCE_ARRANGE_PARTY_AWAY);
    case BOX2_MENU_PARTY_AWAY_READY:
        syswk->app->subSequence = BOX2_MENU_PARTY_AWAY_CLOSE_PARTY;
        Box2Obj_ShowScrollArrows(syswk->app, TRUE);
        Box2Frame_ShowPartyButton(syswk->app);
        if (syswk->param->mode == BOX2_MODE_MOVE_ITEMS) {
            Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY | BOX2_ICON_CHECK_ELIGIBILITY, TRUE);
            Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_ITEM_TRAY, BOX2_ITEM_TRAY_INPUT_PARTY);
            return BOX2_SEQUENCE_ITEM_MAIN;
        }
        Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, FALSE);
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_ARRANGE_TRAY, BOX2_ARRANGE_TRAY_INPUT_PARTY);
        return BOX2_SEQUENCE_ARRANGE_MAIN;
    }
    return BOX2_SEQUENCE_ARRANGE_PARTY_AWAY;
}

// Closes the party's menu
static int Box2Sequence_ArrangePartyMenuClose(Box2SystemWork *syswk) {
    Box2Frame_SlideMenuOut(syswk->app->bgWindowFrame);
    Box2Obj_ShowPokemonOutline(syswk, FALSE);
    Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
    Box2Main_PutMessageFrame(syswk);
    Box2Frame_ShowBoxListButton(syswk->app);
    return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionCursorMoveFrame,
                                     Box2Sequence_PokemonMoveEndTo(syswk, BOX2_SEQUENCE_ARRANGE_PARTY_MAIN));
}

// After a move in the party
static int Box2Sequence_ArrangePartyMoveEnd(Box2SystemWork *syswk) {
    GFL_SoundSEPlay(SEQ_SE_SYS_40);
    Box2Main_PokemonDataMove(syswk);
    FreePokemonMoveWork(syswk);
    CursorMove_SetPosition(syswk->app->cursorMove, BOX2_ARRANGE_PARTY_INPUT_MOVE);
    syswk->app->oldCurPosition = BOX2_ARRANGE_PARTY_INPUT_MOVE;
    Box2Ui_PlaceCursorActor(syswk, BOX2_ARRANGE_PARTY_INPUT_MOVE);
    Box2Obj_ShowCursor(syswk, TRUE);
    Box2Obj_SetButtons(syswk, BOX2_BUTTON_ENABLED, BOX2_BUTTON_ENABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_ENABLED);
    Box2Bmp_PrintPokemonMoveMessage(syswk, syswk->pos, BOX2_POKEMOVE_MESSAGE_SELECTED, BOX2_WINDOW_MESSAGE);
    return BOX2_SEQUENCE_ARRANGE_PARTY_MAIN;
}

// Moving Pokémon with the party out: brings the party's frame in
static int Box2Sequence_MovePartyIn(Box2SystemWork *syswk) {
    switch (syswk->app->subSequence) {
    case BOX2_QUICK_PARTY_IN_PREPARE:
        if (Box2Frame_IsPartyAtRight(syswk->app->bgWindowFrame) == TRUE) {
            syswk->pos = CursorMove_GetPosition(syswk->app->cursorMove);
            syswk->app->subSequence = BOX2_QUICK_PARTY_IN_READY;
            break;
        }
        if (syswk->moveMode == BOX2_MOVE_MODE_SINGLE && syswk->fromMenu == 0) {
            syswk->getTray = BOX2_GET_NONE;
            syswk->pos = CursorMove_GetPosition(syswk->app->cursorMove);
            if (Box2Frame_IsPartyAtLeft(syswk->app->bgWindowFrame) == TRUE) {
                if (syswk->pos >= 6) {
                    syswk->pos = BOX2_PARTY_POSITION;
                } else {
                    syswk->pos += BOX2_PARTY_POSITION;
                }
            } else if (syswk->pos >= BOX2_PARTY_POSITION) {
                syswk->pos = 0;
            }
            Box2Main_PokemonInfoPut(syswk, syswk->pos);
        } else {
            if (Box2Frame_IsPartyAtLeft(syswk->app->bgWindowFrame) == TRUE) {
                syswk->getTray = BOX2_GET_NONE;
            } else {
                syswk->getTray = syswk->tray;
            }
            Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
            Box2Main_PutMessageFrame(syswk);
            Box2Frame_ShowBoxListButton(syswk->app);
            Box2Obj_ShowPokemonOutline(syswk, FALSE);
        }
        Box2Obj_ShowCursor(syswk, FALSE);
        Box2Frame_SlideMenuOut(syswk->app->bgWindowFrame);
        syswk->app->subSequence++;
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionFrameMove, BOX2_SEQUENCE_MOVE_PARTY_IN);
    case BOX2_QUICK_PARTY_IN_CHECK_AND_SLIDE:
        if (syswk->param->mode == BOX2_MODE_BATTLE_BOX && syswk->param->battleBoxLocked == 1) {
            GFL_SoundSEPlay(SEQ_SE_BEEP);
            Box2Bmp_PrintBattleBoxLocked(syswk, FALSE);
            syswk->moveMode = BOX2_MOVE_MODE_MENU;
            syswk->app->subSequence = BOX2_QUICK_PARTY_IN_PREPARE;
            syswk->nextSequence = BOX2_SEQUENCE_SUB_PROC_RETURN;
            return BOX2_SEQUENCE_TRGWAIT;
        }
        syswk->app->subSequence++;
        if (Box2Frame_IsPartyAtLeft(syswk->app->bgWindowFrame) == TRUE) {
            Box2Frame_SlidePartyRight(syswk->app->bgWindowFrame);
        } else {
            Box2Frame_PutPartyRightBelow(syswk->app->bgWindowFrame);
            Box2Frame_SlidePartyUp(syswk->app->bgWindowFrame);
            Box2Obj_PutPartyIconsLeftBelow(syswk, FALSE);
        }
        GFL_SoundSEPlay(SEQ_SE_SYS_42);
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionPartyFrameMove, BOX2_SEQUENCE_MOVE_PARTY_IN);
    case BOX2_QUICK_PARTY_IN_READY:
        Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, FALSE);
        Box2Obj_ShowScrollArrows(syswk->app, TRUE);
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_MOVE_PARTY, syswk->pos);
        Box2Obj_SetCursorAnim(syswk, BOX2_CURSOR_ANIM_READY);
        syswk->app->oldCurPosition = syswk->pos;
        syswk->app->subSequence = BOX2_QUICK_PARTY_IN_PREPARE;
        if (syswk->moveMode == BOX2_MOVE_MODE_SINGLE) {
            if (syswk->fromMenu == 0) {
                if (Box2Main_GetPokemonParam(syswk, syswk->pos, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) == 0) {
                    Box2Obj_SetButtons(syswk, BOX2_BUTTON_ENABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_DISABLED,
                                       BOX2_BUTTON_ENABLED);
                } else {
                    Box2Obj_SetButtons(syswk, BOX2_BUTTON_ENABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_ENABLED,
                                       BOX2_BUTTON_ENABLED);
                }
                if (syswk->param->mode == BOX2_MODE_BATTLE_BOX) {
                    Box2Frame_HidePartyButton(syswk->app);
                    Box2Frame_HideBoxListButton(syswk->app);
                    CursorMove_DisablePosition(syswk->app->cursorMove, BOX2_MOVE_PARTY_INPUT_BOXES);
                }
                Box2Obj_SetToolButtons(syswk, BOX2_ACTOR_SINGLE_MODE, TRUE);
                return BOX2_SEQUENCE_MOVE_PARTY_MAIN;
            }
            Box2Obj_SetToolButtons(syswk, BOX2_ACTOR_SINGLE_MODE, TRUE);
        } else {
            Box2Obj_SetToolButtons(syswk, BOX2_ACTOR_MENU_MODE, TRUE);
        }
        Box2Obj_PickUpRangeIcons(syswk, syswk->pos, 1, 1);
        return Box2Sequence_MovePickUpKey(syswk, syswk->pos, BOX2_SEQUENCE_MOVE_PARTY_MAIN);
    }
    return BOX2_SEQUENCE_MOVE_PARTY_IN;
}

// Moving Pokémon with the party out: waits for a touch or for the cursor to pick one
static int Box2Sequence_MovePartyMain(Box2SystemWork *syswk) {
    u32 res;

    if (syswk->moveDone == 1) {
        syswk->moveMode = BOX2_MOVE_MODE_MENU;
        syswk->moveDone = 0;
        return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_MOVE_PARTY_SWITCH);
    }
    if ((GCTX_HIDGetPressedKeys() & PAD_BUTTON_SELECT) && syswk->moveMode != BOX2_MOVE_MODE_MENU &&
        syswk->pickState == BOX2_PICK_NONE) {
        Box2Main_ShowCursor(syswk);
        syswk->moveMode = BOX2_MOVE_MODE_RANGE;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_MOVE_PARTY_SWITCH);
    }
    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_START) {
        if (syswk->pickState == BOX2_PICK_NONE) {
            u8 pos = CursorMove_GetPosition(syswk->app->cursorMove);

            Box2Sequence_SetGetPosition(syswk, pos, syswk->tray);
            syswk->subProcReturn = BOX2_SUBRETURN_MOVE_PARTY;
        } else {
            syswk->subProcReturn = BOX2_SUBRETURN_MOVE_PARTY_HELD;
            syswk->subProcCursorPosition = CursorMove_GetPosition(syswk->app->cursorMove);
        }
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        Box2Main_ShowCursor(syswk);
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_SEARCH_BUTTON, 1, BOX2_SEQUENCE_CALL_BOX_SEARCH);
    }
    if (syswk->pickState == BOX2_PICK_NONE) {
        res = Box2Ui_GetTrayPokemonTrigger();
        if (res != CURSORMOVE_NONE) {
            CursorMove_SetCursorVisible(syswk->app->cursorMove, FALSE);
            if (Box2Main_GetPokemonParam(syswk, res, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) != 0) {
                GFL_SoundSEPlay(SEQ_SE_SYS_39);
                GFL_HIDGetTouchPressedPoint(&syswk->app->tpx, &syswk->app->tpy);
                Box2Main_PokemonInfoPut(syswk, res);
                return Box2Sequence_MovePickUpTouched(syswk, res, BOX2_SEQUENCE_MOVE_PARTY_MAIN);
            }
            CursorMove_SetPosition(syswk->app->cursorMove, res);
            Box2Ui_SetButtonStates(syswk, res);
            syswk->app->oldCurPosition = res;
            Box2Ui_PlaceCursorActor(syswk, res);
            Box2Main_PokemonInfoOff(syswk);
            return BOX2_SEQUENCE_MOVE_PARTY_MAIN;
        }
        res = Box2Ui_GetPartyPokemonTrigger();
        if (res != CURSORMOVE_NONE) {
            CursorMove_SetCursorVisible(syswk->app->cursorMove, FALSE);
            if (Box2Main_GetPokemonParam(syswk, res + BOX2_PARTY_POSITION, syswk->tray, PKM_PARAM_SPECIES_VALID,
                                         NULL) != 0) {
                GFL_SoundSEPlay(SEQ_SE_SYS_39);
                GFL_HIDGetTouchPressedPoint(&syswk->app->tpx, &syswk->app->tpy);
                Box2Main_PokemonInfoPut(syswk, res + BOX2_PARTY_POSITION);
                return Box2Sequence_MovePickUpTouched(syswk, res + BOX2_PARTY_POSITION, BOX2_SEQUENCE_MOVE_PARTY_MAIN);
            }
            CursorMove_SetPosition(syswk->app->cursorMove, res + BOX2_PARTY_POSITION);
            Box2Ui_SetButtonStates(syswk, res + BOX2_PARTY_POSITION);
            syswk->app->oldCurPosition = res + BOX2_PARTY_POSITION;
            Box2Ui_PlaceCursorActor(syswk, res + BOX2_PARTY_POSITION);
            Box2Main_PokemonInfoOff(syswk);
            return BOX2_SEQUENCE_MOVE_PARTY_MAIN;
        }
    }

    res = Box2Ui_UpdateCursor6(syswk);
    switch (res) {
    case BOX2_MOVE_PARTY_INPUT_TITLE:
        if (syswk->pickState != BOX2_PICK_NONE) {
            break;
        }
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        Box2Main_PokemonInfoOff(syswk);
        return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_BOX_MENU_OPEN);
    case BOX2_MOVE_PARTY_INPUT_SCROLL_LEFT:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        CursorMove_SetPosition(syswk->app->cursorMove, BOX2_BOXLIST_POSITION);
        Box2Ui_PlaceCursorActor(syswk, BOX2_BOXLIST_POSITION);
        Box2Ui_SetButtonStates(syswk, BOX2_BOXLIST_POSITION);
        syswk->app->oldCurPosition = BOX2_BOXLIST_POSITION;
        if (syswk->pickState == BOX2_PICK_NONE) {
            Box2Main_PokemonSelectOff(syswk);
        } else {
            Box2Obj_MoveHeldIcons(syswk);
        }
        return Box2Sequence_ScrollTrayLeft(syswk, 0, BOX2_SEQUENCE_MOVE_PARTY_MAIN);
    case BOX2_MOVE_PARTY_INPUT_SCROLL_RIGHT:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        CursorMove_SetPosition(syswk->app->cursorMove, BOX2_BOXLIST_POSITION);
        Box2Ui_PlaceCursorActor(syswk, BOX2_BOXLIST_POSITION);
        Box2Ui_SetButtonStates(syswk, BOX2_BOXLIST_POSITION);
        syswk->app->oldCurPosition = BOX2_BOXLIST_POSITION;
        if (syswk->pickState == BOX2_PICK_NONE) {
            Box2Main_PokemonSelectOff(syswk);
        } else {
            Box2Obj_MoveHeldIcons(syswk);
        }
        return Box2Sequence_ScrollTrayRight(syswk, 0, BOX2_SEQUENCE_MOVE_PARTY_MAIN);
    case BOX2_MOVE_PARTY_INPUT_BOXES:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        if (syswk->pickState == BOX2_PICK_NONE) {
            Box2Main_PokemonInfoOff(syswk);
        }
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_BOX_LIST_BUTTON,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_MOVE_PARTY_CLOSE));
    case BOX2_MOVE_PARTY_INPUT_SUMMARY:
        if (syswk->pickState == BOX2_PICK_NONE) {
            u8 pos = CursorMove_GetPosition(syswk->app->cursorMove);

            if (pos >= BOX2_BOXLIST_POSITION ||
                Box2Main_GetPokemonParam(syswk, pos, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) == 0) {
                break;
            }
            syswk->pos = pos;
            syswk->getTray = syswk->tray;
            syswk->subProcReturn = BOX2_SUBRETURN_MOVE_PARTY;
        } else {
            syswk->subProcReturn = BOX2_SUBRETURN_MOVE_PARTY_HELD;
            syswk->subProcCursorPosition = CursorMove_GetPosition(syswk->app->cursorMove);
        }
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_SUMMARY_BUTTON, 1, BOX2_SEQUENCE_CALL_POKEMON_STATUS);
    case BOX2_MOVE_PARTY_INPUT_BACK:
        if (syswk->pickState != BOX2_PICK_NONE) {
            break;
        }
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        syswk->moveMode = BOX2_MOVE_MODE_MENU;
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_BACK_BUTTON, 9,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_MOVE_PARTY_SWITCH));
    case BOX2_MOVE_PARTY_INPUT_MENU_MODE:
        if (syswk->pickState != BOX2_PICK_NONE) {
            break;
        }
        syswk->moveMode = BOX2_MOVE_MODE_MENU;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_MOVE_PARTY_SWITCH);
    case BOX2_MOVE_PARTY_INPUT_SINGLE_MODE:
        break;
    case BOX2_MOVE_PARTY_INPUT_RANGE_MODE:
        if (syswk->pickState != BOX2_PICK_NONE) {
            break;
        }
        syswk->moveMode = BOX2_MOVE_MODE_RANGE;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_MOVE_PARTY_SWITCH);
    case BOX2_MOVE_PARTY_INPUT_SEARCH:
        if (syswk->pickState == BOX2_PICK_NONE) {
            u8 pos = CursorMove_GetPosition(syswk->app->cursorMove);

            Box2Sequence_SetGetPosition(syswk, pos, syswk->tray);
            syswk->subProcReturn = BOX2_SUBRETURN_MOVE_PARTY;
        } else {
            syswk->subProcReturn = BOX2_SUBRETURN_MOVE_PARTY_HELD;
            syswk->subProcCursorPosition = CursorMove_GetPosition(syswk->app->cursorMove);
        }
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_SEARCH_BUTTON, 1, BOX2_SEQUENCE_CALL_BOX_SEARCH);
    case CURSORMOVE_CANCEL:
        if (syswk->pickState == BOX2_PICK_KEY) {
            return Box2Sequence_MoveDropKey(syswk, BOX2_GET_NONE, BOX2_SEQUENCE_MOVE_PARTY_MAIN);
        }
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        syswk->moveMode = BOX2_MOVE_MODE_MENU;
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_BACK_BUTTON, 9,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_MOVE_PARTY_SWITCH));
    case CURSORMOVE_SCROLL_L:
        if (CursorMove_GetPosition(syswk->app->cursorMove) == BOX2_BOXLIST_POSITION) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            return Box2Sequence_ScrollTrayLeft(syswk, 0, BOX2_SEQUENCE_MOVE_PARTY_MAIN);
        }
        break;
    case CURSORMOVE_SCROLL_R:
        if (CursorMove_GetPosition(syswk->app->cursorMove) == BOX2_BOXLIST_POSITION) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            return Box2Sequence_ScrollTrayRight(syswk, 0, BOX2_SEQUENCE_MOVE_PARTY_MAIN);
        }
        break;
    case CURSORMOVE_CURSOR_ON:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        break;
    case CURSORMOVE_CURSOR_MOVE:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        if (syswk->pickState == BOX2_PICK_NONE) {
            u8 pos = CursorMove_GetPosition(syswk->app->cursorMove);

            if (pos < BOX2_BOXLIST_POSITION) {
                Box2Main_PokemonInfoPut(syswk, pos);
            } else {
                Box2Main_PokemonInfoOff(syswk);
            }
        }
        return Box2Sequence_RunRequestedVFunction(syswk,
                                                  Box2Sequence_PokemonMoveEndTo(syswk, BOX2_SEQUENCE_MOVE_PARTY_MAIN));
    case CURSORMOVE_NONE:
    case CURSORMOVE_SCROLL_D:
    case CURSORMOVE_SCROLL_U:
        break;
    default:
        if (syswk->pickState == BOX2_PICK_KEY) {
            return Box2Sequence_MoveDropKey(syswk, res, BOX2_SEQUENCE_MOVE_PARTY_MAIN);
        }
        if (Box2Main_GetPokemonParam(syswk, res, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) != 0) {
            Box2Sequence_SetGetPosition(syswk, res, syswk->tray);
            Box2Obj_PickUpRangeIcons(syswk, syswk->pos, 1, 1);
            return Box2Sequence_MovePickUpKey(syswk, syswk->pos, BOX2_SEQUENCE_MOVE_PARTY_MAIN);
        }
        break;
    }
    return BOX2_SEQUENCE_MOVE_PARTY_MAIN;
}

// Moving Pokémon with the party out: puts the party's frame away or out
static int Box2Sequence_MovePartySwitch(Box2SystemWork *syswk) {
    u8 pos;

    switch (syswk->app->subSequence) {
    case BOX2_QUICK_PARTY_SWITCH_PREPARE:
        if (syswk->moveMode != BOX2_MOVE_MODE_RANGE) {
            Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_CURSOR, FALSE);
            Box2Obj_SetButtons(syswk, BOX2_BUTTON_ENABLED, BOX2_BUTTON_ENABLED, BOX2_BUTTON_HIDDEN,
                               BOX2_BUTTON_ENABLED);
            if (syswk->fromParty == 0) {
                Box2Frame_SlidePartyDown(syswk->app->bgWindowFrame);
                syswk->app->subSequence = BOX2_QUICK_PARTY_SWITCH_RESUME_TRAY;
            } else {
                Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, TRUE);
                Box2Obj_ShowScrollArrows(syswk->app, FALSE);
                Box2Frame_SlidePartyLeft(syswk->app->bgWindowFrame);
                syswk->app->subSequence = BOX2_QUICK_PARTY_SWITCH_RESUME_PARTY;
            }
            GFL_SoundSEPlay(SEQ_SE_SYS_42);
            return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionPartyFrameMove, BOX2_SEQUENCE_MOVE_PARTY_SWITCH);
        }
        return BOX2_SEQUENCE_RANGE_PARTY_IN;
    case BOX2_QUICK_PARTY_SWITCH_RESUME_PARTY:
        syswk->app->subSequence = BOX2_QUICK_PARTY_SWITCH_PREPARE;
        pos = CursorMove_GetPosition(syswk->app->cursorMove);
        if (pos < BOX2_PARTY_POSITION || pos >= BOX2_BOXLIST_POSITION) {
            pos = 0;
        } else {
            pos -= BOX2_PARTY_POSITION;
        }
        Box2Main_PokemonInfoPut(syswk, pos + BOX2_PARTY_POSITION);
        Box2Obj_SetCursorAnim(syswk, BOX2_CURSOR_ANIM_READY);
        Box2Obj_SetToolButtons(syswk, BOX2_ACTOR_MENU_MODE, TRUE);
        if (syswk->param->mode == BOX2_MODE_MOVE_POKEMON) {
            Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_ARRANGE_PARTY, pos);
            return BOX2_SEQUENCE_ARRANGE_PARTY_MAIN;
        }
        Box2Frame_ShowBoxListButton(syswk->app);
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_BATTLE_BOX_PARTY, pos);
        return BOX2_SEQUENCE_ARRANGE_BOX_PARTY_MAIN;
    case BOX2_QUICK_PARTY_SWITCH_RESUME_TRAY:
        syswk->app->subSequence = BOX2_QUICK_PARTY_SWITCH_PREPARE;
        pos = CursorMove_GetPosition(syswk->app->cursorMove);
        if (pos >= BOX2_PARTY_POSITION) {
            pos = 0;
        }
        Box2Main_PokemonInfoPut(syswk, pos);
        Box2Frame_ShowPartyButton(syswk->app);
        Box2Obj_SetCursorAnim(syswk, BOX2_CURSOR_ANIM_READY);
        Box2Obj_SetToolButtons(syswk, BOX2_ACTOR_MENU_MODE, TRUE);
        if (syswk->param->mode == BOX2_MODE_BATTLE_BOX) {
            Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_BATTLE_BOX_TRAY, pos);
            return BOX2_SEQUENCE_ARRANGE_BOX_MAIN;
        }
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_ARRANGE_TRAY, pos);
        return BOX2_SEQUENCE_ARRANGE_MAIN;
    }
    return BOX2_SEQUENCE_MOVE_PARTY_SWITCH;
}

// Moving Pokémon: closes the party's frame
static int Box2Sequence_MovePartyClose(Box2SystemWork *syswk) {
    switch (syswk->app->subSequence) {
    case BOX2_QUICK_PARTY_CLOSE_CLOSE_PARTY:
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_CURSOR, FALSE);
        Box2Frame_SlidePartyDown(syswk->app->bgWindowFrame);
        GFL_SoundSEPlay(SEQ_SE_SYS_42);
        syswk->app->subSequence++;
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionPartyFrameMove, BOX2_SEQUENCE_MOVE_PARTY_CLOSE);
    case BOX2_QUICK_PARTY_CLOSE_OPEN_BOX_LIST:
        GFL_SoundSEPlay(SEQ_SE_SYS_42);
        if (Box2Frame_IsBoxListIn(syswk->app->bgWindowFrame) == FALSE) {
            syswk->trayScroll = syswk->tray;
        }
        syswk->app->subSequence++;
        return Box2Sequence_MovePartyFrame(syswk, BOX2_SEQUENCE_MOVE_PARTY_CLOSE);
    case BOX2_QUICK_PARTY_CLOSE_READY:
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_MOVE_BOXLIST, BOX2_MOVE_BOXLIST_INPUT_PARTY);
        Box2Frame_ShowPartyButton(syswk->app);
        syswk->app->oldCurPosition = 39;
        syswk->app->subSequence = BOX2_QUICK_PARTY_CLOSE_CLOSE_PARTY;
        return BOX2_SEQUENCE_ARRANGE_MOVE_MAIN;
    }
    return BOX2_SEQUENCE_MOVE_PARTY_CLOSE;
}

// The box's main state while the party is out of the way: waits for a touch or for the cursor to pick something
static int Box2Sequence_ArrangeBoxMain(Box2SystemWork *syswk) {
    u32 res;

    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_SELECT) {
        syswk->fromParty = 0;
        return Box2Sequence_NextMoveMode(syswk, BOX2_SEQUENCE_MOVE_PARTY_IN);
    }
    if ((GCTX_HIDGetPressedKeys() & PAD_BUTTON_START) && Box2Frame_IsMenuOnScreen(syswk->app->bgWindowFrame) == FALSE) {
        syswk->getTray = syswk->tray;
        syswk->pos = CursorMove_GetPosition(syswk->app->cursorMove);
        syswk->subProcReturn = BOX2_SUBRETURN_MOVE_TRAY;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        Box2Main_ShowCursor(syswk);
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_SEARCH_BUTTON, 1, BOX2_SEQUENCE_CALL_BOX_SEARCH);
    }

    res = Box2Ui_GetTrayPokemonTrigger();
    if (res != CURSORMOVE_NONE) {
        CursorMove_SetCursorVisible(syswk->app->cursorMove, FALSE);
        if (Box2Main_GetPokemonParam(syswk, res, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) != 0) {
            GFL_SoundSEPlay(SEQ_SE_SYS_39);
            GFL_HIDGetTouchPressedPoint(&syswk->app->tpx, &syswk->app->tpy);
            if (Box2Frame_IsMenuOnScreen(syswk->app->bgWindowFrame) == FALSE) {
                Box2Bmp_OpenMenu(syswk, sBattleBoxMenu, 4);
            }
            Box2Main_PokemonInfoPut(syswk, res);
            syswk->fromParty = 0;
            return Box2Sequence_MovePartyPickUpTouched(syswk, res);
        }
        CursorMove_SetPosition(syswk->app->cursorMove, res);
        Box2Ui_PlaceCursorActor(syswk, res);
        Box2Main_PokemonInfoOff(syswk);
        if (Box2Frame_IsMenuOnScreen(syswk->app->bgWindowFrame) == TRUE) {
            Box2Frame_SlideMenuOut(syswk->app->bgWindowFrame);
            Box2Obj_ShowPokemonOutline(syswk, FALSE);
            Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
            Box2Main_PutMessageFrame(syswk);
            Box2Frame_ShowPartyButton(syswk->app);
            return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionFrameMove, BOX2_SEQUENCE_ARRANGE_BOX_MAIN);
        }
        return BOX2_SEQUENCE_ARRANGE_BOX_MAIN;
    }

    res = Box2Ui_UpdateCursor13(syswk);
    switch (res) {
    case BOX2_BATTLE_BOX_TRAY_INPUT_TITLE:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        Box2Main_PokemonInfoOff(syswk);
        return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_BOX_MENU_OPEN);
    case BOX2_BATTLE_BOX_TRAY_INPUT_SCROLL_LEFT:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        Box2Main_PokemonSelectOff(syswk);
        CursorMove_SetPosition(syswk->app->cursorMove, BOX2_BATTLE_BOX_TRAY_INPUT_TITLE);
        syswk->app->oldCurPosition = BOX2_BATTLE_BOX_TRAY_INPUT_TITLE;
        Box2Ui_PlaceCursorActor(syswk, BOX2_BATTLE_BOX_TRAY_INPUT_TITLE);
        return Box2Sequence_ScrollTrayLeft(syswk, 1, BOX2_SEQUENCE_ARRANGE_BOX_MAIN);
    case BOX2_BATTLE_BOX_TRAY_INPUT_SCROLL_RIGHT:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        Box2Main_PokemonSelectOff(syswk);
        CursorMove_SetPosition(syswk->app->cursorMove, BOX2_BATTLE_BOX_TRAY_INPUT_TITLE);
        syswk->app->oldCurPosition = BOX2_BATTLE_BOX_TRAY_INPUT_TITLE;
        Box2Ui_PlaceCursorActor(syswk, BOX2_BATTLE_BOX_TRAY_INPUT_TITLE);
        return Box2Sequence_ScrollTrayRight(syswk, 1, BOX2_SEQUENCE_ARRANGE_BOX_MAIN);
    case BOX2_BATTLE_BOX_TRAY_INPUT_PARTY:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_PARTY_BUTTON,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_ARRANGE_BOX_PARTY_OUT));
    case BOX2_BATTLE_BOX_TRAY_INPUT_CLOSE:
        GFL_SoundSEPlay(SEQ_SE_CLOSE1);
        syswk->param->closed = TRUE;
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_CLOSE_BUTTON, 8, BOX2_SEQUENCE_LEAVE_STATE);
    case BOX2_BATTLE_BOX_TRAY_INPUT_BACK:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        syswk->param->closed = FALSE;
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_BACK_BUTTON, 9, BOX2_SEQUENCE_ASK_CONTINUE);
    case BOX2_BATTLE_BOX_TRAY_INPUT_MOVE:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        syswk->fromParty = 0;
        syswk->moveMode = BOX2_MOVE_MODE_MENU;
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_THIRD,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_MOVE_PARTY_IN));
    case BOX2_BATTLE_BOX_TRAY_INPUT_SUMMARY:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        syswk->subProcReturn = BOX2_SUBRETURN_MENU_TRAY;
        syswk->getTray = syswk->tray;
        syswk->currentReceivePosition = 37;
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_FOURTH, BOX2_SEQUENCE_CALL_POKEMON_STATUS);
    case BOX2_BATTLE_BOX_TRAY_INPUT_HELD_ITEMS:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        syswk->subProcReturn = BOX2_SUBRETURN_MENU_TRAY;
        syswk->currentReceivePosition = 38;
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_FIFTH,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_TAKE_ITEM));
    case BOX2_BATTLE_BOX_TRAY_INPUT_CANCEL: {
        u8 pos;

        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        pos = syswk->pos;
        Box2Ui_StartCursorMove(syswk->app, pos, CursorMove_GetPosition(syswk->app->cursorMove));
        CursorMove_SetPosition(syswk->app->cursorMove, pos);
        syswk->app->oldCurPosition = pos;
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_LAST, BOX2_SEQUENCE_ARRANGE_BOX_MENU_CLOSE);
    }
    case BOX2_BATTLE_BOX_TRAY_INPUT_MENU_MODE:
        break;
    case BOX2_BATTLE_BOX_TRAY_INPUT_SINGLE_MODE:
        syswk->fromParty = 0;
        syswk->moveMode = BOX2_MOVE_MODE_SINGLE;
        return Box2Sequence_SetMoveMode(syswk, BOX2_SEQUENCE_MOVE_PARTY_IN);
    case BOX2_BATTLE_BOX_TRAY_INPUT_RANGE_MODE:
        syswk->fromParty = 0;
        syswk->moveMode = BOX2_MOVE_MODE_RANGE;
        return Box2Sequence_SetMoveMode(syswk, BOX2_SEQUENCE_RANGE_PARTY_IN);
    case BOX2_BATTLE_BOX_TRAY_INPUT_SEARCH:
        syswk->getTray = syswk->tray;
        syswk->pos = CursorMove_GetPosition(syswk->app->cursorMove);
        syswk->subProcReturn = BOX2_SUBRETURN_MOVE_TRAY;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_SEARCH_BUTTON, 1, BOX2_SEQUENCE_CALL_BOX_SEARCH);
    case CURSORMOVE_SCROLL_L:
        if (CursorMove_GetPosition(syswk->app->cursorMove) == BOX2_BATTLE_BOX_TRAY_INPUT_TITLE) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            Box2Main_PokemonSelectOff(syswk);
            return Box2Sequence_ScrollTrayLeft(syswk, 1, BOX2_SEQUENCE_ARRANGE_BOX_MAIN);
        }
        break;
    case CURSORMOVE_SCROLL_R:
        if (CursorMove_GetPosition(syswk->app->cursorMove) == BOX2_BATTLE_BOX_TRAY_INPUT_TITLE) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            Box2Main_PokemonSelectOff(syswk);
            return Box2Sequence_ScrollTrayRight(syswk, 1, BOX2_SEQUENCE_ARRANGE_BOX_MAIN);
        }
        break;
    case CURSORMOVE_CURSOR_MOVE: {
        u8 pos = CursorMove_GetPosition(syswk->app->cursorMove);

        if (pos < BOX2_PARTY_POSITION) {
            Box2Main_PokemonInfoPut(syswk, pos);
        } else if (pos != BOX2_BATTLE_BOX_TRAY_INPUT_MOVE && pos != BOX2_BATTLE_BOX_TRAY_INPUT_SUMMARY &&
                   pos != BOX2_BATTLE_BOX_TRAY_INPUT_HELD_ITEMS && pos != BOX2_BATTLE_BOX_TRAY_INPUT_CANCEL) {
            Box2Main_PokemonInfoOff(syswk);
        }
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        return Box2Sequence_RunRequestedVFunction(syswk,
                                                  Box2Sequence_PokemonMoveEndTo(syswk, BOX2_SEQUENCE_ARRANGE_BOX_MAIN));
    }
    case CURSORMOVE_CANCEL:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        if (Box2Frame_IsMenuOnScreen(syswk->app->bgWindowFrame) == TRUE) {
            u8 pos = syswk->pos;

            Box2Ui_StartCursorMove(syswk->app, pos, CursorMove_GetPosition(syswk->app->cursorMove));
            CursorMove_SetPosition(syswk->app->cursorMove, pos);
            syswk->app->oldCurPosition = pos;
            return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_LAST, BOX2_SEQUENCE_ARRANGE_BOX_MENU_CLOSE);
        }
        syswk->param->closed = FALSE;
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_BACK_BUTTON, 9, BOX2_SEQUENCE_ASK_CONTINUE);
    case CURSORMOVE_CURSOR_ON:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        break;
    case CURSORMOVE_NONE:
    case CURSORMOVE_SCROLL_D:
    case CURSORMOVE_SCROLL_U:
        break;
    default:
        if (Box2Main_GetPokemonParam(syswk, res, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) != 0) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            Box2Bmp_OpenMenu(syswk, sBattleBoxMenu, 4);
            Box2Main_PokemonInfoPut(syswk, res);
            Box2Ui_StartCursorMove(syswk->app, BOX2_BOXLIST_POSITION, CursorMove_GetPosition(syswk->app->cursorMove));
            CursorMove_SetPosition(syswk->app->cursorMove, BOX2_BOXLIST_POSITION);
            syswk->app->oldCurPosition = BOX2_BOXLIST_POSITION;
            return Box2Sequence_OpenPokemonMenu(syswk, res, BOX2_SEQUENCE_ARRANGE_BOX_MAIN);
        }
        break;
    }
    return BOX2_SEQUENCE_ARRANGE_BOX_MAIN;
}

// After a move while the party is out of the way
static int Box2Sequence_ArrangeBoxMoveEnd(Box2SystemWork *syswk) {
    GFL_SoundSEPlay(SEQ_SE_SYS_40);
    Box2Main_PokemonDataMove(syswk);
    FreePokemonMoveWork(syswk);
    CursorMove_SetPosition(syswk->app->cursorMove, BOX2_BOXLIST_POSITION);
    syswk->app->oldCurPosition = BOX2_BOXLIST_POSITION;
    Box2Ui_PlaceCursorActor(syswk, BOX2_BOXLIST_POSITION);
    Box2Obj_SetButtons(syswk, BOX2_BUTTON_ENABLED, BOX2_BUTTON_ENABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_ENABLED);
    Box2Bmp_PrintPokemonMoveMessage(syswk, syswk->pos, BOX2_POKEMOVE_MESSAGE_SELECTED, BOX2_WINDOW_MESSAGE);
    return BOX2_SEQUENCE_ARRANGE_BOX_MAIN;
}

// Closes the menu while the party is out of the way
static int Box2Sequence_ArrangeBoxMenuClose(Box2SystemWork *syswk) {
    Box2Frame_SlideMenuOut(syswk->app->bgWindowFrame);
    Box2Obj_ShowPokemonOutline(syswk, FALSE);
    Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
    Box2Main_PutMessageFrame(syswk);
    Box2Frame_ShowPartyButton(syswk->app);
    return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionCursorMoveFrame,
                                     Box2Sequence_PokemonMoveEndTo(syswk, BOX2_SEQUENCE_ARRANGE_BOX_MAIN));
}

// Brings the party's frame out from the box's main state
static int Box2Sequence_ArrangeBoxPartyOut(Box2SystemWork *syswk) {
    switch (syswk->app->subSequence) {
    case BOX2_MENU_PARTY_OUT_OPEN_PARTY:
        Box2Main_PokemonSelectOff(syswk);
        Box2Main_PutMessageFrame(syswk);
        Box2Obj_ShowScrollArrows(syswk->app, FALSE);
        Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, TRUE);
        Box2Obj_ShowCursor(syswk, FALSE);
        Box2Frame_PutPartyLeftBelow(syswk->app->bgWindowFrame);
        Box2Frame_SlidePartyUp(syswk->app->bgWindowFrame);
        Box2Obj_PutPartyIconsLeftBelow(syswk, FALSE);
        GFL_SoundSEPlay(SEQ_SE_SYS_42);
        syswk->app->subSequence++;
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionPartyFrameMove, BOX2_SEQUENCE_ARRANGE_BOX_PARTY_OUT);
    case BOX2_MENU_PARTY_OUT_READY:
        syswk->app->subSequence = BOX2_MENU_PARTY_OUT_OPEN_PARTY;
        Box2Main_PokemonInfoPut(syswk, BOX2_PARTY_POSITION);
        Box2Frame_ShowBoxListButton(syswk->app);
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_BATTLE_BOX_PARTY, 0);
        return BOX2_SEQUENCE_ARRANGE_BOX_PARTY_MAIN;
    }
    return BOX2_SEQUENCE_ARRANGE_BOX_PARTY_OUT;
}

// The party's main state from the box's main state: waits for a touch or for the cursor to pick something
static int Box2Sequence_ArrangeBoxPartyMain(Box2SystemWork *syswk) {
    u32 res;

    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_SELECT) {
        syswk->fromParty = 1;
        return Box2Sequence_NextMoveMode(syswk, BOX2_SEQUENCE_MOVE_PARTY_IN);
    }
    if ((GCTX_HIDGetPressedKeys() & PAD_BUTTON_START) && Box2Frame_IsMenuOnScreen(syswk->app->bgWindowFrame) == FALSE) {
        syswk->getTray = syswk->tray;
        syswk->pos = CursorMove_GetPosition(syswk->app->cursorMove) + BOX2_PARTY_POSITION;
        syswk->subProcReturn = BOX2_SUBRETURN_MOVE_PARTY;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        Box2Main_ShowCursor(syswk);
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_SEARCH_BUTTON, 1, BOX2_SEQUENCE_CALL_BOX_SEARCH);
    }

    res = Box2Ui_GetLeftPartyPokemonTrigger();
    if (res != CURSORMOVE_NONE) {
        CursorMove_SetCursorVisible(syswk->app->cursorMove, FALSE);
        if (Box2Main_GetPokemonParam(syswk, res + BOX2_PARTY_POSITION, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) !=
            0) {
            GFL_SoundSEPlay(SEQ_SE_SYS_39);
            GFL_HIDGetTouchPressedPoint(&syswk->app->tpx, &syswk->app->tpy);
            if (Box2Frame_IsMenuOnScreen(syswk->app->bgWindowFrame) == FALSE) {
                Box2Bmp_OpenMenu(syswk, sBattleBoxMenu, 4);
            }
            Box2Main_PokemonInfoPut(syswk, res + BOX2_PARTY_POSITION);
            return Box2Sequence_ArrangeBoxPartyPickUpTouched(syswk, res + BOX2_PARTY_POSITION);
        }
        CursorMove_SetPosition(syswk->app->cursorMove, res);
        Box2Ui_PlaceCursorActor(syswk, res);
        Box2Main_PokemonInfoOff(syswk);
        if (Box2Frame_IsMenuOnScreen(syswk->app->bgWindowFrame) == TRUE) {
            Box2Frame_SlideMenuOut(syswk->app->bgWindowFrame);
            Box2Obj_ShowPokemonOutline(syswk, FALSE);
            Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
            Box2Main_PutMessageFrame(syswk);
            Box2Frame_ShowBoxListButton(syswk->app);
            return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionFrameMove, BOX2_SEQUENCE_ARRANGE_BOX_PARTY_MAIN);
        }
        return BOX2_SEQUENCE_ARRANGE_BOX_PARTY_MAIN;
    }

    res = Box2Ui_UpdateCursor14(syswk);
    switch (res) {
    case BOX2_BATTLE_BOX_PARTY_INPUT_BOXES:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_PARTY_BUTTON,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_ARRANGE_BOX_PARTY_AWAY));
    case BOX2_BATTLE_BOX_PARTY_INPUT_CLOSE:
        GFL_SoundSEPlay(SEQ_SE_CLOSE1);
        syswk->param->closed = TRUE;
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_CLOSE_BUTTON, 8, BOX2_SEQUENCE_LEAVE_STATE);
    case BOX2_BATTLE_BOX_PARTY_INPUT_BACK:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_BACK_BUTTON, 9,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_ARRANGE_BOX_PARTY_AWAY));
    case BOX2_BATTLE_BOX_PARTY_INPUT_MOVE:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        syswk->fromParty = 1;
        syswk->moveMode = BOX2_MOVE_MODE_MENU;
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_THIRD,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_MOVE_PARTY_IN));
    case BOX2_BATTLE_BOX_PARTY_INPUT_SUMMARY:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        syswk->subProcReturn = BOX2_SUBRETURN_MENU_PARTY;
        syswk->getTray = syswk->tray;
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_FOURTH, BOX2_SEQUENCE_CALL_POKEMON_STATUS);
    case BOX2_BATTLE_BOX_PARTY_INPUT_HELD_ITEMS:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        syswk->subProcReturn = BOX2_SUBRETURN_MENU_PARTY;
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_FIFTH,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_TAKE_ITEM));
    case BOX2_BATTLE_BOX_PARTY_INPUT_CANCEL: {
        u8 pos;

        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        pos = syswk->pos - BOX2_PARTY_POSITION;
        Box2Ui_StartCursorMove(syswk->app, pos, CursorMove_GetPosition(syswk->app->cursorMove));
        CursorMove_SetPosition(syswk->app->cursorMove, pos);
        syswk->app->oldCurPosition = pos;
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_LAST, BOX2_SEQUENCE_ARRANGE_BOX_PARTY_MENU_CLOSE);
    }
    case BOX2_BATTLE_BOX_PARTY_INPUT_MENU_MODE:
        break;
    case BOX2_BATTLE_BOX_PARTY_INPUT_SINGLE_MODE:
        syswk->fromParty = 1;
        syswk->moveMode = BOX2_MOVE_MODE_SINGLE;
        return Box2Sequence_SetMoveMode(syswk, BOX2_SEQUENCE_MOVE_PARTY_IN);
    case BOX2_BATTLE_BOX_PARTY_INPUT_RANGE_MODE:
        syswk->fromParty = 1;
        syswk->moveMode = BOX2_MOVE_MODE_RANGE;
        return Box2Sequence_SetMoveMode(syswk, BOX2_SEQUENCE_RANGE_PARTY_IN);
    case BOX2_BATTLE_BOX_PARTY_INPUT_SEARCH:
        syswk->getTray = syswk->tray;
        syswk->pos = CursorMove_GetPosition(syswk->app->cursorMove) + BOX2_PARTY_POSITION;
        syswk->subProcReturn = BOX2_SUBRETURN_MOVE_PARTY;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_SEARCH_BUTTON, 1, BOX2_SEQUENCE_CALL_BOX_SEARCH);
    case CURSORMOVE_CANCEL:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        if (Box2Frame_IsMenuOnScreen(syswk->app->bgWindowFrame) == TRUE) {
            u8 pos = syswk->pos - BOX2_PARTY_POSITION;

            Box2Ui_StartCursorMove(syswk->app, pos, CursorMove_GetPosition(syswk->app->cursorMove));
            CursorMove_SetPosition(syswk->app->cursorMove, pos);
            syswk->app->oldCurPosition = pos;
            return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_LAST,
                                                BOX2_SEQUENCE_ARRANGE_BOX_PARTY_MENU_CLOSE);
        }
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_BACK_BUTTON, 9,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_ARRANGE_BOX_PARTY_AWAY));
    case CURSORMOVE_CURSOR_ON:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        break;
    case CURSORMOVE_CURSOR_MOVE: {
        u8 pos = CursorMove_GetPosition(syswk->app->cursorMove);

        if (pos < PARTY_SIZE) {
            Box2Main_PokemonInfoPut(syswk, pos + BOX2_PARTY_POSITION);
        } else if (pos == BOX2_BATTLE_BOX_PARTY_INPUT_BOXES) {
            Box2Main_PokemonInfoOff(syswk);
        }
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        return Box2Sequence_RunRequestedVFunction(
            syswk, Box2Sequence_PokemonMoveEndTo(syswk, BOX2_SEQUENCE_ARRANGE_BOX_PARTY_MAIN));
    }
    case CURSORMOVE_NONE:
    case CURSORMOVE_SCROLL_R:
    case CURSORMOVE_SCROLL_L:
    case CURSORMOVE_SCROLL_D:
    case CURSORMOVE_SCROLL_U:
        break;
    default:
        if (Box2Main_GetPokemonParam(syswk, res + BOX2_PARTY_POSITION, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) !=
            0) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            Box2Bmp_OpenMenu(syswk, sBattleBoxMenu, 4);
            Box2Main_PokemonInfoPut(syswk, res + BOX2_PARTY_POSITION);
            Box2Ui_StartCursorMove(syswk->app, BOX2_BATTLE_BOX_PARTY_INPUT_MOVE,
                                   CursorMove_GetPosition(syswk->app->cursorMove));
            CursorMove_SetPosition(syswk->app->cursorMove, BOX2_BATTLE_BOX_PARTY_INPUT_MOVE);
            syswk->app->oldCurPosition = BOX2_BATTLE_BOX_PARTY_INPUT_MOVE;
            return Box2Sequence_OpenPartyPokemonMenu(syswk, res + BOX2_PARTY_POSITION,
                                                     BOX2_SEQUENCE_ARRANGE_BOX_PARTY_MAIN);
        }
        break;
    }
    return BOX2_SEQUENCE_ARRANGE_BOX_PARTY_MAIN;
}

// Puts the party's frame away, back to the box's main state
static int Box2Sequence_ArrangeBoxPartyAway(Box2SystemWork *syswk) {
    switch (syswk->app->subSequence) {
    case BOX2_MENU_PARTY_AWAY_CLOSE_PARTY:
        Box2Main_PokemonSelectOff(syswk);
        Box2Main_PutMessageFrame(syswk);
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_CURSOR, FALSE);
        Box2Frame_SlidePartyDown(syswk->app->bgWindowFrame);
        GFL_SoundSEPlay(SEQ_SE_SYS_42);
        syswk->app->subSequence++;
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionPartyFrameMove, BOX2_SEQUENCE_ARRANGE_BOX_PARTY_AWAY);
    case BOX2_MENU_PARTY_AWAY_READY:
        syswk->app->subSequence = BOX2_MENU_PARTY_AWAY_CLOSE_PARTY;
        Box2Obj_ShowScrollArrows(syswk->app, TRUE);
        Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, FALSE);
        Box2Frame_ShowPartyButton(syswk->app);
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_BATTLE_BOX_TRAY, BOX2_BATTLE_BOX_TRAY_INPUT_PARTY);
        return BOX2_SEQUENCE_ARRANGE_BOX_MAIN;
    }
    return BOX2_SEQUENCE_ARRANGE_BOX_PARTY_AWAY;
}

// Closes the party's menu, from the box's main state
static int Box2Sequence_ArrangeBoxPartyMenuClose(Box2SystemWork *syswk) {
    Box2Frame_SlideMenuOut(syswk->app->bgWindowFrame);
    Box2Obj_ShowPokemonOutline(syswk, FALSE);
    Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
    Box2Main_PutMessageFrame(syswk);
    Box2Frame_ShowBoxListButton(syswk->app);
    return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionCursorMoveFrame,
                                     Box2Sequence_PokemonMoveEndTo(syswk, BOX2_SEQUENCE_ARRANGE_BOX_PARTY_MAIN));
}

// After a move in the party, from the box's main state
static int Box2Sequence_ArrangeBoxPartyMoveEnd(Box2SystemWork *syswk) {
    Box2Main_PokemonDataMove(syswk);
    FreePokemonMoveWork(syswk);
    CursorMove_SetPosition(syswk->app->cursorMove, BOX2_BATTLE_BOX_PARTY_INPUT_MOVE);
    syswk->app->oldCurPosition = BOX2_BATTLE_BOX_PARTY_INPUT_MOVE;
    Box2Ui_PlaceCursorActor(syswk, BOX2_BATTLE_BOX_PARTY_INPUT_MOVE);
    Box2Obj_SetButtons(syswk, BOX2_BUTTON_ENABLED, BOX2_BUTTON_ENABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_ENABLED);
    Box2Bmp_PrintPokemonMoveMessage(syswk, syswk->pos, BOX2_POKEMOVE_MESSAGE_SELECTED, BOX2_WINDOW_MESSAGE);
    return BOX2_SEQUENCE_ARRANGE_BOX_PARTY_MAIN;
}

// Back from a sub process to the box's main state or the party
static int Box2Sequence_SubProcReturn(Box2SystemWork *syswk) {
    Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE_TALL);
    Box2Obj_ShowPokemonOutline(syswk, FALSE);
    Box2Main_PutMessageFrame(syswk);
    if (GCTX_HIDIsUsingTouch() == FALSE) {
        CursorMove_SetCursorVisible(syswk->app->cursorMove, TRUE);
    }
    if (Box2Frame_IsPartyAtLeft(syswk->app->bgWindowFrame) == TRUE) {
        CursorMove_SetPosition(syswk->app->cursorMove, syswk->pos - BOX2_PARTY_POSITION);
        Box2Ui_PlaceCursorActor(syswk, syswk->pos - BOX2_PARTY_POSITION);
        Box2Frame_ShowBoxListButton(syswk->app);
        return BOX2_SEQUENCE_ARRANGE_BOX_PARTY_MAIN;
    }
    CursorMove_SetPosition(syswk->app->cursorMove, syswk->pos);
    Box2Ui_PlaceCursorActor(syswk, syswk->pos);
    Box2Frame_ShowPartyButton(syswk->app);
    return BOX2_SEQUENCE_ARRANGE_BOX_MAIN;
}

// The box's main state in the withdraw mode: waits for a touch or for the cursor to pick something
static int Box2Sequence_WithdrawMain(Box2SystemWork *syswk) {
    u32 res;

    res = Box2Ui_GetTrayPokemonTrigger();
    if (res != CURSORMOVE_NONE) {
        CursorMove_SetCursorVisible(syswk->app->cursorMove, FALSE);
        if (Box2Main_GetPokemonParam(syswk, res, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) != 0) {
            GFL_SoundSEPlay(SEQ_SE_SYS_39);
            GFL_HIDGetTouchPressedPoint(&syswk->app->tpx, &syswk->app->tpy);
            if (Box2Frame_IsMenuOnScreen(syswk->app->bgWindowFrame) == FALSE) {
                Box2Bmp_OpenMenu(syswk, sWithdrawMenu, 5);
            }
            Box2Main_PokemonInfoPut(syswk, res);
            return Box2Sequence_WithdrawPickUpTouched(syswk, res);
        }
        CursorMove_SetPosition(syswk->app->cursorMove, res);
        Box2Ui_PlaceCursorActor(syswk, res);
        Box2Main_PokemonInfoOff(syswk);
        if (Box2Frame_IsMenuOnScreen(syswk->app->bgWindowFrame) == TRUE) {
            Box2Frame_SlideMenuOut(syswk->app->bgWindowFrame);
            Box2Obj_ShowPokemonOutline(syswk, FALSE);
            Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
            Box2Main_PutMessageFrame(syswk);
            return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionFrameMove, BOX2_SEQUENCE_WITHDRAW_MAIN);
        }
        return BOX2_SEQUENCE_WITHDRAW_MAIN;
    }

    res = Box2Ui_UpdateCursor2(syswk);
    switch (res) {
    case BOX2_WITHDRAW_INPUT_TITLE:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        Box2Main_PokemonInfoOff(syswk);
        return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_BOX_MENU_OPEN);
    case BOX2_WITHDRAW_INPUT_SCROLL_LEFT:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        Box2Main_PokemonSelectOff(syswk);
        CursorMove_SetPosition(syswk->app->cursorMove, BOX2_WITHDRAW_INPUT_TITLE);
        Box2Ui_PlaceCursorActor(syswk, BOX2_WITHDRAW_INPUT_TITLE);
        return Box2Sequence_ScrollTrayLeft(syswk, 0, BOX2_SEQUENCE_WITHDRAW_MAIN);
    case BOX2_WITHDRAW_INPUT_SCROLL_RIGHT:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        Box2Main_PokemonSelectOff(syswk);
        CursorMove_SetPosition(syswk->app->cursorMove, BOX2_WITHDRAW_INPUT_TITLE);
        Box2Ui_PlaceCursorActor(syswk, BOX2_WITHDRAW_INPUT_TITLE);
        return Box2Sequence_ScrollTrayRight(syswk, 0, BOX2_SEQUENCE_WITHDRAW_MAIN);
    case BOX2_WITHDRAW_INPUT_CLOSE:
        GFL_SoundSEPlay(SEQ_SE_CLOSE1);
        syswk->param->closed = TRUE;
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_CLOSE_BUTTON, 8, BOX2_SEQUENCE_LEAVE_STATE);
    case BOX2_WITHDRAW_INPUT_BACK:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        syswk->param->closed = FALSE;
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_BACK_BUTTON, 9, BOX2_SEQUENCE_ASK_CONTINUE);
    case BOX2_WITHDRAW_INPUT_WITHDRAW:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_SECOND,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_WITHDRAW_CHECK_PARTY));
    case BOX2_WITHDRAW_INPUT_SUMMARY:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        syswk->getTray = syswk->tray;
        syswk->currentReceivePosition = 36;
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_THIRD, BOX2_SEQUENCE_CALL_POKEMON_STATUS);
    case BOX2_WITHDRAW_INPUT_MARKINGS:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_FOURTH,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_MARKING_OPEN));
    case BOX2_WITHDRAW_INPUT_RELEASE:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_FIFTH,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_RELEASE_CHECK));
    case BOX2_WITHDRAW_INPUT_CANCEL: {
        u8 pos;

        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        pos = syswk->pos;
        Box2Ui_StartCursorMove(syswk->app, pos, CursorMove_GetPosition(syswk->app->cursorMove));
        CursorMove_SetPosition(syswk->app->cursorMove, pos);
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_LAST, BOX2_SEQUENCE_WITHDRAW_MENU_CLOSE);
    }
    case CURSORMOVE_SCROLL_L:
        if (CursorMove_GetPosition(syswk->app->cursorMove) == BOX2_WITHDRAW_INPUT_TITLE) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            Box2Main_PokemonSelectOff(syswk);
            return Box2Sequence_ScrollTrayLeft(syswk, 0, BOX2_SEQUENCE_WITHDRAW_MAIN);
        }
        break;
    case CURSORMOVE_SCROLL_R:
        if (CursorMove_GetPosition(syswk->app->cursorMove) == BOX2_WITHDRAW_INPUT_TITLE) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            Box2Main_PokemonSelectOff(syswk);
            return Box2Sequence_ScrollTrayRight(syswk, 0, BOX2_SEQUENCE_WITHDRAW_MAIN);
        }
        break;
    case CURSORMOVE_CURSOR_MOVE: {
        u8 pos = CursorMove_GetPosition(syswk->app->cursorMove);

        if (pos < BOX2_PARTY_POSITION) {
            Box2Main_PokemonInfoPut(syswk, pos);
        } else if (pos != BOX2_WITHDRAW_INPUT_WITHDRAW && pos != BOX2_WITHDRAW_INPUT_SUMMARY &&
                   pos != BOX2_WITHDRAW_INPUT_MARKINGS && pos != BOX2_WITHDRAW_INPUT_RELEASE &&
                   pos != BOX2_WITHDRAW_INPUT_CANCEL) {
            Box2Main_PokemonInfoOff(syswk);
        }
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        return Box2Sequence_RunRequestedVFunction(syswk,
                                                  Box2Sequence_PokemonMoveEndTo(syswk, BOX2_SEQUENCE_WITHDRAW_MAIN));
    }
    case CURSORMOVE_CANCEL:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        if (Box2Frame_IsMenuOnScreen(syswk->app->bgWindowFrame) == TRUE) {
            u8 pos = syswk->pos;

            Box2Ui_StartCursorMove(syswk->app, pos, CursorMove_GetPosition(syswk->app->cursorMove));
            CursorMove_SetPosition(syswk->app->cursorMove, pos);
            return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_LAST, BOX2_SEQUENCE_WITHDRAW_MENU_CLOSE);
        }
        syswk->param->closed = FALSE;
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_BACK_BUTTON, 9, BOX2_SEQUENCE_ASK_CONTINUE);
    case CURSORMOVE_CURSOR_ON:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        break;
    case CURSORMOVE_NONE:
    case CURSORMOVE_SCROLL_D:
    case CURSORMOVE_SCROLL_U:
        break;
    default:
        if (Box2Main_GetPokemonParam(syswk, res, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) != 0) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            Box2Bmp_OpenMenu(syswk, sWithdrawMenu, 5);
            Box2Main_PokemonInfoPut(syswk, res);
            Box2Ui_StartCursorMove(syswk->app, BOX2_WITHDRAW_INPUT_WITHDRAW,
                                   CursorMove_GetPosition(syswk->app->cursorMove));
            CursorMove_SetPosition(syswk->app->cursorMove, BOX2_WITHDRAW_INPUT_WITHDRAW);
            return Box2Sequence_OpenPokemonMenu(syswk, res, BOX2_SEQUENCE_WITHDRAW_MAIN);
        }
        break;
    }
    return BOX2_SEQUENCE_WITHDRAW_MAIN;
}

// Closes the menu in the withdraw mode
static int Box2Sequence_WithdrawMenuClose(Box2SystemWork *syswk) {
    Box2Frame_SlideMenuOut(syswk->app->bgWindowFrame);
    Box2Obj_ShowPokemonOutline(syswk, FALSE);
    Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
    Box2Main_PutMessageFrame(syswk);
    return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionCursorMoveFrame,
                                     Box2Sequence_PokemonMoveEndTo(syswk, BOX2_SEQUENCE_WITHDRAW_MAIN));
}

// Withdraw mode: closes the menu before taking a Pokémon into the party, unless it is full
static int Box2Sequence_WithdrawCheckParty(Box2SystemWork *syswk) {
    switch (syswk->app->subSequence) {
    case BOX2_WITHDRAW_CHECK_CLOSE_MENU:
        Box2Obj_ShowCursor(syswk, FALSE);
        Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
        Box2Main_PutMessageFrame(syswk);
        Box2Frame_SlideMenuOut(syswk->app->bgWindowFrame);
        syswk->app->subSequence++;
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionFrameMove, BOX2_SEQUENCE_WITHDRAW_CHECK_PARTY);
    case BOX2_WITHDRAW_CHECK_CHECK_CAPACITY:
        if (PokemonParty_GetPkmCount(syswk->param->party) != PARTY_SIZE) {
            return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_WITHDRAW_TAKE);
        }
        GFL_SoundSEPlay(SEQ_SE_BEEP);
        Box2Bmp_PrintPokemonMoveMessage(syswk, 0, BOX2_POKEMOVE_MESSAGE_PARTY_FULL, BOX2_WINDOW_MESSAGE);
        syswk->nextSequence = BOX2_SEQUENCE_OPEN_MENU;
        return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_TRGWAIT);
    }
    return BOX2_SEQUENCE_WITHDRAW_CHECK_PARTY;
}

// Withdraw mode: takes a Pokémon into the party
static int Box2Sequence_WithdrawTake(Box2SystemWork *syswk) {
    switch (syswk->app->subSequence) {
    case BOX2_WITHDRAW_TAKE_OPEN_PARTY:
        GFL_SoundSEPlay(SEQ_SE_SYS_42);
        Box2Obj_PutPartyIconsRightBelow(syswk);
        Box2Frame_PutPartyRightBelow(syswk->app->bgWindowFrame);
        Box2Frame_SlidePartyUp(syswk->app->bgWindowFrame);
        syswk->iconPositionMode = BOX2_ICON_POSITION_PARTY_RIGHT;
        syswk->app->subSequence++;
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionPartyFrameMove, BOX2_SEQUENCE_WITHDRAW_TAKE);
    case BOX2_WITHDRAW_TAKE_MOVE_POKEMON:
        syswk->getTray = syswk->tray;
        Box2Obj_PickUpRangeIcons(syswk, syswk->pos, 1, 1);
        AllocPokemonMoveWork(syswk);
        syswk->app->subSequence++;
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionPartyInPokemonMove, BOX2_SEQUENCE_WITHDRAW_TAKE);
    case BOX2_WITHDRAW_TAKE_COMMIT_AND_CLOSE_PARTY:
        GFL_SoundSEPlay(SEQ_SE_SYS_42);
        Box2Main_PokemonDataMove(syswk);
        FreePokemonMoveWork(syswk);
        Box2Main_PokemonInfoOff(syswk);
        Box2Frame_SlidePartyDown(syswk->app->bgWindowFrame);
        syswk->app->subSequence++;
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionPartyFrameMove, BOX2_SEQUENCE_WITHDRAW_TAKE);
    case BOX2_WITHDRAW_TAKE_READY:
        CursorMove_SetPosition(syswk->app->cursorMove, syswk->pos);
        Box2Ui_PlaceCursorActor(syswk, syswk->pos);
        Box2Obj_ShowCursor(syswk, TRUE);
        syswk->pos = BOX2_GET_NONE;
        syswk->app->subSequence = BOX2_WITHDRAW_TAKE_OPEN_PARTY;
        return BOX2_SEQUENCE_WITHDRAW_MAIN;
    }
    return BOX2_SEQUENCE_WITHDRAW_TAKE;
}

// Withdraw mode: after a Pokémon was taken into the party
static int Box2Sequence_WithdrawEnd(Box2SystemWork *syswk) {
    Box2PokemonMoveWork *data = syswk->app->vfunk.work;
    u32 pos = data->getPosition;

    Box2Main_PokemonDataMove(syswk);
    FreePokemonMoveWork(syswk);
    Box2Obj_ShowScrollArrows(syswk->app, TRUE);
    Box2Obj_SetButtons(syswk, BOX2_BUTTON_ENABLED, BOX2_BUTTON_ENABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN);
    if (syswk->pos != BOX2_GET_NONE) {
        Box2Bmp_PrintPokemonMoveMessage(syswk, syswk->pos, BOX2_POKEMOVE_MESSAGE_SELECTED, BOX2_WINDOW_MESSAGE);
        pos = 35;
    }
    CursorMove_SetPosition(syswk->app->cursorMove, pos);
    Box2Ui_PlaceCursorActor(syswk, pos);
    return BOX2_SEQUENCE_WITHDRAW_MAIN;
}

// The party's main state in the deposit mode: waits for a touch or for the cursor to pick something
static int Box2Sequence_DepositPartyMain(Box2SystemWork *syswk) {
    u32 res;

    res = Box2Ui_GetLeftPartyPokemonTrigger();
    if (res != CURSORMOVE_NONE) {
        CursorMove_SetCursorVisible(syswk->app->cursorMove, FALSE);
        if (Box2Main_GetPokemonParam(syswk, res + BOX2_PARTY_POSITION, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) !=
            0) {
            GFL_SoundSEPlay(SEQ_SE_SYS_39);
            GFL_HIDGetTouchPressedPoint(&syswk->app->tpx, &syswk->app->tpy);
            if (Box2Frame_IsMenuOnScreen(syswk->app->bgWindowFrame) == FALSE) {
                Box2Bmp_OpenMenu(syswk, sDepositMenu, 5);
            }
            Box2Main_PokemonInfoPut(syswk, res + BOX2_PARTY_POSITION);
            return Box2Sequence_DepositPickUpTouched(syswk, res + BOX2_PARTY_POSITION);
        }
        CursorMove_SetPosition(syswk->app->cursorMove, res);
        Box2Ui_PlaceCursorActor(syswk, res + 60);
        Box2Main_PokemonInfoOff(syswk);
        if (Box2Frame_IsMenuOnScreen(syswk->app->bgWindowFrame) == TRUE) {
            Box2Frame_SlideMenuOut(syswk->app->bgWindowFrame);
            Box2Obj_ShowPokemonOutline(syswk, FALSE);
            Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
            Box2Main_PutMessageFrame(syswk);
            return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionFrameMove, BOX2_SEQUENCE_DEPOSIT_PARTY_MAIN);
        }
        return BOX2_SEQUENCE_DEPOSIT_PARTY_MAIN;
    }

    res = Box2Ui_UpdateCursor0(syswk);
    switch (res) {
    case BOX2_DEPOSIT_PARTY_INPUT_CLOSE:
        GFL_SoundSEPlay(SEQ_SE_CLOSE1);
        syswk->param->closed = TRUE;
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_CLOSE_BUTTON, 8, BOX2_SEQUENCE_LEAVE_STATE);
    case BOX2_DEPOSIT_PARTY_INPUT_BACK:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        syswk->param->closed = FALSE;
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_BACK_BUTTON, 9, BOX2_SEQUENCE_ASK_CONTINUE);
    case BOX2_DEPOSIT_PARTY_INPUT_DEPOSIT:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_SECOND,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_DEPOSIT_PICK_PARTY));
    case BOX2_DEPOSIT_PARTY_INPUT_SUMMARY:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        syswk->currentReceivePosition = 9;
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_THIRD, BOX2_SEQUENCE_CALL_POKEMON_STATUS);
    case BOX2_DEPOSIT_PARTY_INPUT_MARKINGS:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_FOURTH,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_MARKING_OPEN));
    case BOX2_DEPOSIT_PARTY_INPUT_RELEASE:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_FIFTH,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_RELEASE_CHECK));
    case BOX2_DEPOSIT_PARTY_INPUT_CANCEL: {
        u8 pos;

        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        pos = syswk->pos - BOX2_PARTY_POSITION;
        Box2Ui_StartCursorMove(syswk->app, pos, CursorMove_GetPosition(syswk->app->cursorMove));
        CursorMove_SetPosition(syswk->app->cursorMove, pos);
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_LAST, BOX2_SEQUENCE_DEPOSIT_PARTY_MENU_CLOSE);
    }
    case CURSORMOVE_CURSOR_ON:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        break;
    case CURSORMOVE_CURSOR_MOVE: {
        u8 pos = CursorMove_GetPosition(syswk->app->cursorMove);

        if (pos < PARTY_SIZE) {
            Box2Main_PokemonInfoPut(syswk, pos + BOX2_PARTY_POSITION);
        } else if (pos != BOX2_DEPOSIT_PARTY_INPUT_DEPOSIT && pos != BOX2_DEPOSIT_PARTY_INPUT_SUMMARY &&
                   pos != BOX2_DEPOSIT_PARTY_INPUT_MARKINGS && pos != BOX2_DEPOSIT_PARTY_INPUT_RELEASE &&
                   pos != BOX2_DEPOSIT_PARTY_INPUT_CANCEL) {
            Box2Main_PokemonInfoOff(syswk);
        }
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        return Box2Sequence_RunRequestedVFunction(
            syswk, Box2Sequence_PokemonMoveEndTo(syswk, BOX2_SEQUENCE_DEPOSIT_PARTY_MAIN));
    }
    case CURSORMOVE_CANCEL:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        if (Box2Frame_IsMenuOnScreen(syswk->app->bgWindowFrame) == TRUE) {
            u8 pos = syswk->pos - BOX2_PARTY_POSITION;

            Box2Ui_StartCursorMove(syswk->app, pos, CursorMove_GetPosition(syswk->app->cursorMove));
            CursorMove_SetPosition(syswk->app->cursorMove, pos);
            return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_LAST, BOX2_SEQUENCE_DEPOSIT_PARTY_MENU_CLOSE);
        }
        syswk->param->closed = FALSE;
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_BACK_BUTTON, 9, BOX2_SEQUENCE_ASK_CONTINUE);
    case CURSORMOVE_NONE:
    case CURSORMOVE_SCROLL_R:
    case CURSORMOVE_SCROLL_L:
    case CURSORMOVE_SCROLL_D:
    case CURSORMOVE_SCROLL_U:
        break;
    default:
        if (Box2Main_GetPokemonParam(syswk, res + BOX2_PARTY_POSITION, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) !=
            0) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            Box2Bmp_OpenMenu(syswk, sDepositMenu, 5);
            Box2Main_PokemonInfoPut(syswk, res + BOX2_PARTY_POSITION);
            Box2Ui_StartCursorMove(syswk->app, BOX2_DEPOSIT_PARTY_INPUT_DEPOSIT,
                                   CursorMove_GetPosition(syswk->app->cursorMove));
            CursorMove_SetPosition(syswk->app->cursorMove, BOX2_DEPOSIT_PARTY_INPUT_DEPOSIT);
            return Box2Sequence_OpenPartyPokemonMenu(syswk, res + BOX2_PARTY_POSITION,
                                                     BOX2_SEQUENCE_DEPOSIT_PARTY_MAIN);
        }
        break;
    }
    return BOX2_SEQUENCE_DEPOSIT_PARTY_MAIN;
}

// Closes the party's menu in the deposit mode
static int Box2Sequence_DepositPartyMenuClose(Box2SystemWork *syswk) {
    Box2Frame_SlideMenuOut(syswk->app->bgWindowFrame);
    Box2Obj_ShowPokemonOutline(syswk, FALSE);
    Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
    Box2Main_PutMessageFrame(syswk);
    return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionCursorMoveFrame,
                                     Box2Sequence_PokemonMoveEndTo(syswk, BOX2_SEQUENCE_DEPOSIT_PARTY_MAIN));
}

// Back to the party's main state in the deposit mode
static int Box2Sequence_DepositPartyReturn(Box2SystemWork *syswk) {
    CursorMove_SetPosition(syswk->app->cursorMove, syswk->pos - BOX2_PARTY_POSITION);
    Box2Ui_PlaceCursorActor(syswk, syswk->pos - BOX2_PARTY_POSITION);
    Box2Obj_ShowCursor(syswk, TRUE);
    Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
    Box2Main_PutMessageFrame(syswk);
    return BOX2_SEQUENCE_DEPOSIT_PARTY_MAIN;
}

// Deposit mode: picks a Pokémon of the party up to deposit it, unless it can't leave the party
static int Box2Sequence_DepositPickParty(Box2SystemWork *syswk) {
    switch (syswk->app->subSequence) {
    case BOX2_DEPOSIT_PICK_CLOSE_MENU:
        Box2Frame_SlideMenuOut(syswk->app->bgWindowFrame);
        Box2Obj_ShowCursor(syswk, FALSE);
        Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
        Box2Main_PutMessageFrame(syswk);
        syswk->app->subSequence++;
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionFrameMove, BOX2_SEQUENCE_DEPOSIT_PICK_PARTY);
    case BOX2_DEPOSIT_PICK_CHECK_DEPOSIT:
        switch (GetDepositBlock(syswk)) {
        case BOX2_DEPOSIT_ALLOWED:
            syswk->pickState = BOX2_PICK_KEY;
            Box2Obj_PickUpRangeIcons(syswk, syswk->pos, 1, 1);
            Box2Obj_SetIconPriority(syswk->app, BOX2_BOXLIST_POSITION, FALSE);
            Box2Obj_ShowCursor(syswk, TRUE);
            Box2Ui_PlaceCursorActor(syswk, syswk->pos - BOX2_PARTY_POSITION);
            syswk->app->subSequence++;
            return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionPokemonMoveGetKey,
                                             BOX2_SEQUENCE_DEPOSIT_PICK_PARTY);
        case BOX2_DEPOSIT_LAST_BATTLER:
            GFL_SoundSEPlay(SEQ_SE_BEEP);
            Box2Obj_ShowPokemonOutline(syswk, FALSE);
            Box2Bmp_PrintReleaseMessage(syswk, BOX2_RELEASE_MESSAGE_LAST_POKEMON, BOX2_WINDOW_MESSAGE);
            syswk->nextSequence = BOX2_SEQUENCE_DEPOSIT_PARTY_RETURN;
            syswk->app->subSequence = BOX2_DEPOSIT_PICK_CLOSE_MENU;
            return BOX2_SEQUENCE_TRGWAIT;
        case BOX2_DEPOSIT_MAIL:
            GFL_SoundSEPlay(SEQ_SE_BEEP);
            Box2Obj_ShowPokemonOutline(syswk, FALSE);
            Box2Bmp_PrintPokemonMoveMessage(syswk, 0, BOX2_POKEMOVE_MESSAGE_REMOVE_MAIL, BOX2_WINDOW_MESSAGE);
            syswk->nextSequence = BOX2_SEQUENCE_DEPOSIT_PARTY_RETURN;
            syswk->app->subSequence = BOX2_DEPOSIT_PICK_CLOSE_MENU;
            return BOX2_SEQUENCE_TRGWAIT;
        }
        break;
    case BOX2_DEPOSIT_PICK_HIDE_PARTY:
        GFL_SoundSEPlay(SEQ_SE_SYS_42);
        Box2Frame_SlidePartyDown(syswk->app->bgWindowFrame);
        syswk->app->subSequence++;
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionPartyFrameMove, BOX2_SEQUENCE_DEPOSIT_PICK_PARTY);
    case BOX2_DEPOSIT_PICK_POSITION_CURSOR:
        Box2Ui_StartMoveToPartyPosition(syswk, syswk->pos - BOX2_PARTY_POSITION);
        syswk->app->subSequence++;
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionCursorMove, BOX2_SEQUENCE_DEPOSIT_PICK_PARTY);
    case BOX2_DEPOSIT_PICK_CHOOSE_BOX:
        GFL_HeapFree(syswk->app->vfunk.work);
        Box2Obj_ShowScrollArrows(syswk->app, TRUE);
        Box2Bmp_PrintPokemonMoveMessage(syswk, 0, BOX2_POKEMOVE_MESSAGE_WHICH_BOX, BOX2_WINDOW_DEPOSIT_PROMPT);
        Box2Obj_SetButtons(syswk, BOX2_BUTTON_ENABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN);
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_DEPOSIT_BOX, BOX2_DEPOSIT_BOX_INPUT_TITLE);
        syswk->app->subSequence = BOX2_DEPOSIT_PICK_CLOSE_MENU;
        return BOX2_SEQUENCE_DEPOSIT_PICK_BOX;
    }
    return BOX2_SEQUENCE_DEPOSIT_PICK_PARTY;
}

// Deposit mode: picks the box to deposit the Pokémon in
static int Box2Sequence_DepositPickBox(Box2SystemWork *syswk) {
    u32 res = CursorMove_Update(syswk->app->cursorMove);

    if (res == CURSORMOVE_NONE) {
        if (GCTX_HIDGetTypedKeys() & PAD_BUTTON_L) {
            Box2Main_ShowCursor(syswk);
            res = BOX2_DEPOSIT_BOX_INPUT_SCROLL_LEFT;
        } else if (GCTX_HIDGetTypedKeys() & PAD_BUTTON_R) {
            Box2Main_ShowCursor(syswk);
            res = BOX2_DEPOSIT_BOX_INPUT_SCROLL_RIGHT;
        }
    }

    switch (res) {
    case BOX2_DEPOSIT_BOX_INPUT_TITLE:
    case BOX2_DEPOSIT_BOX_INPUT_BOX:
        CursorMove_SetPosition(syswk->app->cursorMove, BOX2_DEPOSIT_BOX_INPUT_TITLE);
        if (countEmptySlotsInBox(syswk->param->boxes, syswk->tray) == 0) {
            GFL_SoundSEPlay(SEQ_SE_BEEP);
            Box2Bmp_PrintPokemonMoveMessage(syswk, 0, BOX2_POKEMOVE_MESSAGE_BOX_FULL, BOX2_WINDOW_MESSAGE);
            syswk->nextSequence = BOX2_SEQUENCE_DEPOSIT_FULL_CLOSE;
            return BOX2_SEQUENCE_TRGWAIT;
        } else {
            int pos;
            int tray;

            tray = syswk->tray;
            pos = BOX2_DEPOSIT_BOX_INPUT_TITLE;

            BoxSaveAccessor_GetNextFreeBoxSlot(syswk->param->boxes, &tray, &pos);
            syswk->app->pokemonPutKey = pos;
            syswk->iconPositionMode = BOX2_ICON_POSITION_TRAY;
            syswk->getTray = syswk->tray;
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_DEPOSIT_PUT);
        }
    case BOX2_DEPOSIT_BOX_INPUT_SCROLL_LEFT:
        CursorMove_SetPosition(syswk->app->cursorMove, BOX2_DEPOSIT_BOX_INPUT_TITLE);
    case CURSORMOVE_SCROLL_L:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        return Box2Sequence_ScrollTrayLeft(syswk, 0, BOX2_SEQUENCE_DEPOSIT_PICK_BOX);
    case BOX2_DEPOSIT_BOX_INPUT_SCROLL_RIGHT:
        CursorMove_SetPosition(syswk->app->cursorMove, BOX2_DEPOSIT_BOX_INPUT_TITLE);
    case CURSORMOVE_SCROLL_R:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        return Box2Sequence_ScrollTrayRight(syswk, 0, BOX2_SEQUENCE_DEPOSIT_PICK_BOX);
    case BOX2_DEPOSIT_BOX_INPUT_BACK:
    case CURSORMOVE_CANCEL:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        syswk->app->pokemonPutKey = BOX2_GET_NONE;
        syswk->getTray = syswk->tray;
        syswk->iconPositionMode = BOX2_ICON_POSITION_PARTY_LEFT;
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_BACK_BUTTON, 9,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_DEPOSIT_PUT));
    case CURSORMOVE_CURSOR_ON:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        break;
    case CURSORMOVE_NONE:
    case CURSORMOVE_CURSOR_MOVE:
    case CURSORMOVE_SCROLL_D:
    case CURSORMOVE_SCROLL_U:
        break;
    }
    return BOX2_SEQUENCE_DEPOSIT_PICK_BOX;
}

// Deposit mode: deposits the Pokémon in the picked box, or puts it back in the party
static int Box2Sequence_DepositPut(Box2SystemWork *syswk) {
    switch (syswk->app->subSequence) {
    case BOX2_DEPOSIT_PUT_POSITION_CURSOR:
        if (syswk->app->pokemonPutKey == BOX2_GET_NONE) {
            Box2Ui_StartMoveToCursor1(syswk, syswk->pos);
            syswk->app->subSequence = BOX2_DEPOSIT_PUT_REOPEN_PARTY;
        } else {
            Box2Ui_StartMoveToCursor1(syswk, syswk->app->pokemonPutKey);
            syswk->app->subSequence = BOX2_DEPOSIT_PUT_PLACE_POKEMON;
        }
        Box2Obj_ShowScrollArrows(syswk->app, FALSE);
        Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
        Box2Main_PutMessageFrame(syswk);
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionCursorMove, BOX2_SEQUENCE_DEPOSIT_PUT);
    case BOX2_DEPOSIT_PUT_REOPEN_PARTY:
        GFL_HeapFree(syswk->app->vfunk.work);
        GFL_SoundSEPlay(SEQ_SE_SYS_42);
        Box2Frame_SlidePartyUp(syswk->app->bgWindowFrame);
        syswk->app->subSequence = BOX2_DEPOSIT_PUT_RETURN_POKEMON;
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionPartyFrameMove, BOX2_SEQUENCE_DEPOSIT_PUT);
    case BOX2_DEPOSIT_PUT_RETURN_POKEMON:
        AllocPokemonMoveWork(syswk);
        syswk->app->subSequence = BOX2_DEPOSIT_PUT_CANCEL;
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionPokemonMovePutKey, BOX2_SEQUENCE_DEPOSIT_PUT);
    case BOX2_DEPOSIT_PUT_SHOW_PARTY:
        GFL_SoundSEPlay(SEQ_SE_SYS_42);
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_CURSOR, FALSE);
        Box2Frame_SlidePartyUp(syswk->app->bgWindowFrame);
        syswk->app->subSequence = BOX2_DEPOSIT_PUT_READY;
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionPartyFrameMove, BOX2_SEQUENCE_DEPOSIT_PUT);
    case BOX2_DEPOSIT_PUT_PLACE_POKEMON:
        GFL_HeapFree(syswk->app->vfunk.work);
        AllocPokemonMoveWork(syswk);
        Box2Obj_ShowPokemonOutline(syswk, FALSE);
        syswk->app->subSequence = BOX2_DEPOSIT_PUT_COMMIT;
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionPartyOutPutKey, BOX2_SEQUENCE_DEPOSIT_PUT);
    case BOX2_DEPOSIT_PUT_COMMIT:
        Box2Main_PokemonDataMove(syswk);
        FreePokemonMoveWork(syswk);
        Box2Main_PokemonInfoOff(syswk);
        Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, TRUE);
        Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_PARTY_AND_HELD, FALSE);
        syswk->app->subSequence = BOX2_DEPOSIT_PUT_SHOW_PARTY;
        break;
    case BOX2_DEPOSIT_PUT_CANCEL:
        FreePokemonMoveWork(syswk);
    case BOX2_DEPOSIT_PUT_READY:
        syswk->pickState = BOX2_PICK_NONE;
        Box2Obj_ShowPokemonOutline(syswk, FALSE);
        Box2Obj_SetButtons(syswk, BOX2_BUTTON_ENABLED, BOX2_BUTTON_ENABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN);
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_DEPOSIT_PARTY, syswk->pos - BOX2_PARTY_POSITION);
        Box2Main_PokemonInfoPut(syswk, syswk->pos);
        syswk->app->subSequence = BOX2_DEPOSIT_PUT_POSITION_CURSOR;
        return BOX2_SEQUENCE_DEPOSIT_PARTY_MAIN;
    }
    return BOX2_SEQUENCE_DEPOSIT_PUT;
}

// Deposit mode: closes the message about a full box
static int Box2Sequence_DepositFullClose(Box2SystemWork *syswk) {
    Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
    Box2Main_PutMessageFrame(syswk);
    Box2Bmp_PrintPokemonMoveMessage(syswk, 0, BOX2_POKEMOVE_MESSAGE_WHICH_BOX, BOX2_WINDOW_DEPOSIT_PROMPT);
    Box2Obj_SetButtons(syswk, BOX2_BUTTON_ENABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN);
    return BOX2_SEQUENCE_DEPOSIT_PICK_BOX;
}

// Deposit mode: after a deposit
static int Box2Sequence_DepositEnd(Box2SystemWork *syswk) {
    Box2Main_PokemonDataMove(syswk);
    FreePokemonMoveWork(syswk);
    Box2Obj_SetButtons(syswk, BOX2_BUTTON_ENABLED, BOX2_BUTTON_ENABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN);
    if (syswk->pos == BOX2_GET_NONE) {
        CursorMove_SetPosition(syswk->app->cursorMove, 0);
        Box2Ui_PlaceCursorActor(syswk, 0);
        Box2Main_PokemonInfoPut(syswk, BOX2_PARTY_POSITION);
    } else {
        Box2Bmp_PrintPokemonMoveMessage(syswk, syswk->pos, BOX2_POKEMOVE_MESSAGE_SELECTED, BOX2_WINDOW_MESSAGE);
        CursorMove_SetPosition(syswk->app->cursorMove, BOX2_DEPOSIT_PARTY_INPUT_DEPOSIT);
        Box2Ui_PlaceCursorActor(syswk, BOX2_DEPOSIT_PARTY_INPUT_DEPOSIT);
    }
    return BOX2_SEQUENCE_DEPOSIT_PARTY_MAIN;
}

// The item arrangement's main state: waits for a touch or for the cursor to pick something
static int Box2Sequence_ItemMain(Box2SystemWork *syswk) {
    u32 res;

    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_SELECT) {
        res = Box2Sequence_NextMoveMode(syswk, BOX2_SEQUENCE_ITEM_PARTY_IN);
        if (syswk->moveMode == BOX2_MOVE_MODE_SINGLE && syswk->fromMenu == 0) {
            u8 pos = CursorMove_GetPosition(syswk->app->cursorMove);

            if (pos < BOX2_PARTY_POSITION) {
                syswk->pos = pos;
            } else {
                syswk->pos = 0;
            }
        }
        return res;
    }

    res = Box2Ui_GetTrayPokemonTrigger();
    if (res != CURSORMOVE_NONE) {
        CursorMove_SetCursorVisible(syswk->app->cursorMove, FALSE);
        if (Box2Main_GetPokemonParam(syswk, res, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) != 0) {
            GFL_SoundSEPlay(SEQ_SE_SYS_39);
            GFL_HIDGetTouchPressedPoint(&syswk->app->tpx, &syswk->app->tpy);
            Box2Main_PokemonInfoPut(syswk, res);
            return Box2Sequence_ItemTakeTouched(syswk, res);
        }
        Box2Main_PokemonInfoOff(syswk);
        if (Box2Frame_IsMenuOnScreen(syswk->app->bgWindowFrame) == TRUE) {
            Box2Ui_StartCursorMove(syswk->app, res, CursorMove_GetPosition(syswk->app->cursorMove));
            CursorMove_SetPosition(syswk->app->cursorMove, res);
            return Box2Sequence_ItemMenuClose(syswk);
        }
        CursorMove_SetPosition(syswk->app->cursorMove, res);
        Box2Ui_PlaceCursorActor(syswk, res);
        return BOX2_SEQUENCE_ITEM_MAIN;
    }

    res = Box2Ui_UpdateCursor7(syswk);
    switch (res) {
    case BOX2_ITEM_TRAY_INPUT_TITLE:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        Box2Main_PokemonInfoOff(syswk);
        return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_BOX_MENU_OPEN);
    case BOX2_ITEM_TRAY_INPUT_SCROLL_LEFT:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        Box2Main_PokemonSelectOff(syswk);
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_ITEM_ICON, FALSE);
        CursorMove_SetPosition(syswk->app->cursorMove, BOX2_ITEM_TRAY_INPUT_TITLE);
        Box2Ui_PlaceCursorActor(syswk, BOX2_ITEM_TRAY_INPUT_TITLE);
        return Box2Sequence_ScrollTrayLeft(syswk, 1, BOX2_SEQUENCE_ITEM_MAIN);
    case BOX2_ITEM_TRAY_INPUT_SCROLL_RIGHT:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        Box2Main_PokemonSelectOff(syswk);
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_ITEM_ICON, FALSE);
        CursorMove_SetPosition(syswk->app->cursorMove, BOX2_ITEM_TRAY_INPUT_TITLE);
        Box2Ui_PlaceCursorActor(syswk, BOX2_ITEM_TRAY_INPUT_TITLE);
        return Box2Sequence_ScrollTrayRight(syswk, 1, BOX2_SEQUENCE_ITEM_MAIN);
    case BOX2_ITEM_TRAY_INPUT_PARTY:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_PARTY_BUTTON,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_ARRANGE_PARTY_OUT));
    case BOX2_ITEM_TRAY_INPUT_CLOSE:
        GFL_SoundSEPlay(SEQ_SE_CLOSE1);
        syswk->param->closed = TRUE;
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_CLOSE_BUTTON, 8, BOX2_SEQUENCE_LEAVE_STATE);
    case BOX2_ITEM_TRAY_INPUT_BACK:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        syswk->param->closed = FALSE;
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_BACK_BUTTON, 9, BOX2_SEQUENCE_ASK_CONTINUE);
    case BOX2_ITEM_TRAY_INPUT_MOVE:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        syswk->moveMode = BOX2_MOVE_MODE_MENU;
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_FOURTH,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_ITEM_PARTY_IN));
    case BOX2_ITEM_TRAY_INPUT_BAG:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        if (syswk->app->getItem == 0) {
            syswk->subProcReturn = BOX2_SUBRETURN_MENU_TRAY;
            syswk->currentReceivePosition = 37;
            return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_FIFTH,
                                                Box2Sequence_Goto(syswk, BOX2_SEQUENCE_TAKE_ITEM));
        }
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_FIFTH,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_TAKE_ITEM));
    case BOX2_ITEM_TRAY_INPUT_CANCEL: {
        u8 pos;

        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        pos = syswk->pos;
        Box2Ui_StartCursorMove(syswk->app, pos, CursorMove_GetPosition(syswk->app->cursorMove));
        CursorMove_SetPosition(syswk->app->cursorMove, pos);
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_LAST, BOX2_SEQUENCE_ITEM_MENU_CLOSE);
    }
    case BOX2_ITEM_TRAY_INPUT_MENU_MODE:
        if (syswk->moveMode == BOX2_MOVE_MODE_SINGLE) {
            syswk->moveMode = BOX2_MOVE_MODE_MENU;
            return Box2Sequence_SetMoveMode(syswk, BOX2_SEQUENCE_ITEM_PARTY_IN);
        }
        break;
    case BOX2_ITEM_TRAY_INPUT_SINGLE_MODE:
        if (syswk->moveMode == BOX2_MOVE_MODE_MENU) {
            syswk->moveMode = BOX2_MOVE_MODE_SINGLE;
            res = Box2Sequence_SetMoveMode(syswk, BOX2_SEQUENCE_ITEM_PARTY_IN);
            if (syswk->fromMenu == 0) {
                u8 pos = CursorMove_GetPosition(syswk->app->cursorMove);

                if (pos < BOX2_PARTY_POSITION) {
                    syswk->pos = pos;
                } else {
                    syswk->pos = 0;
                }
            }
            return res;
        }
        break;
    case CURSORMOVE_SCROLL_L:
        if (CursorMove_GetPosition(syswk->app->cursorMove) == BOX2_ITEM_TRAY_INPUT_TITLE) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            Box2Main_PokemonSelectOff(syswk);
            return Box2Sequence_ScrollTrayLeft(syswk, 1, BOX2_SEQUENCE_ITEM_MAIN);
        }
        break;
    case CURSORMOVE_SCROLL_R:
        if (CursorMove_GetPosition(syswk->app->cursorMove) == BOX2_ITEM_TRAY_INPUT_TITLE) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            Box2Main_PokemonSelectOff(syswk);
            return Box2Sequence_ScrollTrayRight(syswk, 1, BOX2_SEQUENCE_ITEM_MAIN);
        }
        break;
    case CURSORMOVE_CURSOR_ON:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        break;
    case CURSORMOVE_CURSOR_MOVE: {
        u8 pos = CursorMove_GetPosition(syswk->app->cursorMove);

        if (pos < BOX2_PARTY_POSITION) {
            Box2Main_PokemonInfoPut(syswk, pos);
        } else if (pos != BOX2_ITEM_TRAY_INPUT_MOVE && pos != BOX2_ITEM_TRAY_INPUT_BAG &&
                   pos != BOX2_ITEM_TRAY_INPUT_CANCEL) {
            Box2Main_PokemonInfoOff(syswk);
        }
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        return Box2Sequence_RunRequestedVFunction(syswk, Box2Sequence_PokemonMoveEndTo(syswk, BOX2_SEQUENCE_ITEM_MAIN));
    }
    case CURSORMOVE_CANCEL:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        if (Box2Frame_IsMenuOnScreen(syswk->app->bgWindowFrame) == TRUE) {
            u8 pos = syswk->pos;

            Box2Ui_StartCursorMove(syswk->app, pos, CursorMove_GetPosition(syswk->app->cursorMove));
            CursorMove_SetPosition(syswk->app->cursorMove, pos);
            return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_LAST, BOX2_SEQUENCE_ITEM_MENU_CLOSE);
        }
        syswk->param->closed = FALSE;
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_BACK_BUTTON, 9, BOX2_SEQUENCE_ASK_CONTINUE);
    case CURSORMOVE_NONE:
    case CURSORMOVE_SCROLL_D:
    case CURSORMOVE_SCROLL_U:
        break;
    default:
        if (Box2Main_GetPokemonParam(syswk, res, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) != 0) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            return Box2Sequence_ItemOpenMenu(syswk, res);
        }
        break;
    }
    return BOX2_SEQUENCE_ITEM_MAIN;
}

// The item arrangement: closes the menu
static int Box2Sequence_ItemMenuClose(Box2SystemWork *syswk) {
    Box2Frame_SlideMenuOut(syswk->app->bgWindowFrame);
    Box2Obj_ShowPokemonOutline(syswk, FALSE);
    Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
    Box2Main_PutMessageFrame(syswk);
    Box2Frame_ShowPartyButton(syswk->app);
    return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionItemArrangeMenuOpen,
                                     Box2Sequence_PokemonMoveEndTo(syswk, BOX2_SEQUENCE_ITEM_MAIN));
}

// The item arrangement: puts the held item in the bag
static int Box2Sequence_ItemToBag(Box2SystemWork *syswk) {
    if (Box2Obj_IsAnimActive(syswk->app, BOX2_ACTOR_ITEM_ICON) == TRUE) {
        return BOX2_SEQUENCE_ITEM_TO_BAG;
    }
    Box2Sequence_OpenItemMenu(syswk, 0);
    Box2Obj_SetItemIconAffine(syswk->app, FALSE);
    Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_ITEM_ICON, FALSE);
    Box2Bmp_PrintItemMessage(syswk, BOX2_ITEM_MESSAGE_PLACED_IN_BAG, BOX2_WINDOW_MESSAGE);
    if (syswk->pos < BOX2_PARTY_POSITION) {
        Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY | BOX2_ICON_CHECK_ELIGIBILITY, TRUE);
        Box2Obj_ShowScrollArrows(syswk->app, TRUE);
    } else {
        Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_PARTY_AND_HELD | BOX2_ICON_CHECK_ELIGIBILITY, TRUE);
    }
    syswk->app->getItem = 0;
    syswk->nextSequence = BOX2_SEQUENCE_ITEM_BACK;
    return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_TRGWAIT);
}

// The item arrangement: hides the item icon
static int Box2Sequence_ItemHideIcon(Box2SystemWork *syswk) {
    Box2Obj_ShowPokemonOutline(syswk, FALSE);
    Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
    Box2Main_PutMessageFrame(syswk);
    if (syswk->pos < BOX2_PARTY_POSITION) {
        Box2Frame_ShowPartyButton(syswk->app);
    } else {
        Box2Frame_ShowBoxListButton(syswk->app);
    }
    return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionItemIconHide, BOX2_SEQUENCE_ITEM_BACK);
}

// The item arrangement: back to the box's or the party's main state
static int Box2Sequence_ItemBack(Box2SystemWork *syswk) {
    int seq;

    Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
    Box2Main_PutMessageFrame(syswk);
    if (syswk->pos < BOX2_PARTY_POSITION) {
        CursorMove_SetPosition(syswk->app->cursorMove, syswk->pos);
        Box2Ui_PlaceCursorActor(syswk, syswk->pos);
        Box2Frame_ShowPartyButton(syswk->app);
        seq = BOX2_SEQUENCE_ITEM_MAIN;
    } else {
        CursorMove_SetPosition(syswk->app->cursorMove, syswk->pos - BOX2_PARTY_POSITION);
        Box2Ui_PlaceCursorActor(syswk, syswk->pos - BOX2_PARTY_POSITION);
        Box2Frame_ShowBoxListButton(syswk->app);
        seq = BOX2_SEQUENCE_ITEM_PARTY_MAIN;
    }
    Box2Obj_ShowCursor(syswk, TRUE);
    Box2Obj_SetToolButtons(syswk, BOX2_ACTOR_MENU_MODE, TRUE);
    return seq;
}

// The item arrangement: back to the main state with the cursor on the menu's button
static int Box2Sequence_ItemBackToMenu(Box2SystemWork *syswk) {
    u32 pos = 37;

    if (syswk->app->getItem != 0) {
        pos = 36;
    }
    CursorMove_SetPosition(syswk->app->cursorMove, pos);
    syswk->app->oldCurPosition = pos;
    Box2Ui_PlaceCursorActor(syswk, pos);
    Box2Obj_ShowCursor(syswk, TRUE);
    return BOX2_SEQUENCE_ITEM_MAIN;
}

// The item arrangement: brings the party's frame in
static int Box2Sequence_ItemPartyIn(Box2SystemWork *syswk) {
    switch (syswk->app->subSequence) {
    case BOX2_ITEM_PARTY_IN_PREPARE:
        syswk->app->subSequence++;
        Box2Obj_ShowCursor(syswk, FALSE);
        if (Box2Frame_IsPartyAtLeft(syswk->app->bgWindowFrame) == TRUE) {
            syswk->partyWasLeft = 1;
        } else {
            syswk->partyWasLeft = 0;
        }
        if (syswk->moveMode == BOX2_MOVE_MODE_SINGLE) {
            if (syswk->fromMenu == 0) {
                syswk->getTray = BOX2_GET_NONE;
                syswk->app->getItem = 0;
                Box2Main_PutMessageFrame(syswk);
                Box2Main_PokemonInfoPut(syswk, syswk->pos);
            } else {
                if (syswk->app->getItem == 0) {
                    syswk->getTray = BOX2_GET_NONE;
                    syswk->fromMenu = 0;
                }
                Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
                Box2Main_PutMessageFrame(syswk);
                Box2Obj_ShowPokemonOutline(syswk, FALSE);
                Box2Frame_SlideMenuOut(syswk->app->bgWindowFrame);
                return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionItemArrangeFrameMove,
                                                 BOX2_SEQUENCE_ITEM_PARTY_IN);
            }
        } else {
            Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
            Box2Main_PutMessageFrame(syswk);
            Box2Obj_ShowPokemonOutline(syswk, FALSE);
            Box2Frame_SlideMenuOut(syswk->app->bgWindowFrame);
            return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionItemArrangeFrameMove,
                                             BOX2_SEQUENCE_ITEM_PARTY_IN);
        }
    case BOX2_ITEM_PARTY_IN_OPEN_PARTY:
        syswk->app->subSequence++;
        if (Box2Frame_IsPartyAtLeft(syswk->app->bgWindowFrame) == TRUE) {
            Box2Frame_SlidePartyRight(syswk->app->bgWindowFrame);
        } else {
            Box2Frame_PutPartyRightBelow(syswk->app->bgWindowFrame);
            Box2Frame_SlidePartyUp(syswk->app->bgWindowFrame);
            Box2Obj_PutPartyIconsLeftBelow(syswk, FALSE);
        }
        GFL_SoundSEPlay(SEQ_SE_SYS_42);
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionPartyFrameMove, BOX2_SEQUENCE_ITEM_PARTY_IN);
    case BOX2_ITEM_PARTY_IN_READY:
        syswk->app->subSequence = BOX2_ITEM_PARTY_IN_PREPARE;
        Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY | BOX2_ICON_CHECK_ELIGIBILITY, TRUE);
        Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_PARTY_AND_HELD | BOX2_ICON_CHECK_ELIGIBILITY, TRUE);
        Box2Obj_ShowScrollArrows(syswk->app, TRUE);
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_MOVE_PARTY, syswk->pos);
        Box2Obj_SetCursorAnim(syswk, BOX2_CURSOR_ANIM_READY);
        CursorMove_DisablePosition(syswk->app->cursorMove, BOX2_MOVE_PARTY_INPUT_BOXES);
        CursorMove_DisablePosition(syswk->app->cursorMove, BOX2_MOVE_PARTY_INPUT_SUMMARY);
        if (syswk->moveMode == BOX2_MOVE_MODE_SINGLE) {
            if (syswk->fromMenu == 0) {
                Box2Obj_SetButtons(syswk, BOX2_BUTTON_ENABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN,
                                   BOX2_BUTTON_HIDDEN);
                Box2Obj_SetToolButtons(syswk, BOX2_ACTOR_SINGLE_MODE, TRUE);
                return BOX2_SEQUENCE_ITEM_PARTY_OUT_MAIN;
            }
            Box2Obj_SetToolButtons(syswk, BOX2_ACTOR_SINGLE_MODE, TRUE);
        } else {
            Box2Obj_SetToolButtons(syswk, BOX2_ACTOR_MENU_MODE, TRUE);
        }
        Box2Obj_SetButtons(syswk, BOX2_BUTTON_DISABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN);
        return Box2Sequence_ItemPartyOutTakeKey(syswk, syswk->pos);
    }
    return BOX2_SEQUENCE_ITEM_PARTY_IN;
}

// The item arrangement with the party out: waits for a touch or for the cursor to pick something
static int Box2Sequence_ItemPartyOutMain(Box2SystemWork *syswk) {
    u32 res;

    if (syswk->moveDone == 1) {
        syswk->moveMode = BOX2_MOVE_MODE_MENU;
        syswk->moveDone = 0;
        return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_ITEM_PARTY_AWAY);
    }
    if ((GCTX_HIDGetPressedKeys() & PAD_BUTTON_SELECT) && syswk->moveMode != BOX2_MOVE_MODE_MENU &&
        syswk->pickState == BOX2_PICK_NONE) {
        Box2Main_ShowCursor(syswk);
        syswk->moveMode = BOX2_MOVE_MODE_MENU;
        return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_ITEM_PARTY_AWAY);
    }
    if (syswk->pickState == BOX2_PICK_NONE) {
        res = Box2Ui_GetPartyPokemonTrigger();
        if (res != CURSORMOVE_NONE) {
            CursorMove_SetCursorVisible(syswk->app->cursorMove, FALSE);
            if (Box2Main_GetPokemonParam(syswk, res + BOX2_PARTY_POSITION, syswk->tray, PKM_PARAM_SPECIES_VALID,
                                         NULL) != 0) {
                Box2Main_PokemonInfoPut(syswk, res + BOX2_PARTY_POSITION);
                Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_CURSOR, FALSE);
                return Box2Sequence_ItemPartyOutTakeTouched(syswk, res + BOX2_PARTY_POSITION);
            }
            Box2Main_PokemonInfoOff(syswk);
            CursorMove_SetPosition(syswk->app->cursorMove, res + BOX2_PARTY_POSITION);
            return BOX2_SEQUENCE_ITEM_PARTY_OUT_MAIN;
        }
        res = Box2Ui_GetTrayPokemonTrigger();
        if (res != CURSORMOVE_NONE) {
            CursorMove_SetCursorVisible(syswk->app->cursorMove, FALSE);
            if (Box2Main_GetPokemonParam(syswk, res, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) != 0) {
                Box2Main_PokemonInfoPut(syswk, res);
                Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_CURSOR, FALSE);
                return Box2Sequence_ItemPartyOutTakeTouched(syswk, res);
            }
            Box2Main_PokemonInfoOff(syswk);
            CursorMove_SetPosition(syswk->app->cursorMove, res);
            return BOX2_SEQUENCE_ITEM_PARTY_OUT_MAIN;
        }
    }

    res = Box2Ui_UpdateCursor6(syswk);
    switch (res) {
    case BOX2_MOVE_PARTY_INPUT_TITLE:
        if (syswk->pickState != BOX2_PICK_NONE) {
            break;
        }
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        Box2Main_PokemonInfoOff(syswk);
        return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_BOX_MENU_OPEN);
    case BOX2_MOVE_PARTY_INPUT_SCROLL_LEFT:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        CursorMove_SetPosition(syswk->app->cursorMove, BOX2_BOXLIST_POSITION);
        Box2Ui_PlaceCursorActor(syswk, BOX2_BOXLIST_POSITION);
        if (syswk->pickState == BOX2_PICK_NONE) {
            Box2Main_PokemonSelectOff(syswk);
        } else {
            Box2Obj_MoveHeldIcons(syswk);
        }
        return Box2Sequence_ScrollTrayLeft(syswk, 0, BOX2_SEQUENCE_ITEM_PARTY_OUT_MAIN);
    case BOX2_MOVE_PARTY_INPUT_SCROLL_RIGHT:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        CursorMove_SetPosition(syswk->app->cursorMove, BOX2_BOXLIST_POSITION);
        Box2Ui_PlaceCursorActor(syswk, BOX2_BOXLIST_POSITION);
        if (syswk->pickState == BOX2_PICK_NONE) {
            Box2Main_PokemonSelectOff(syswk);
        } else {
            Box2Obj_MoveHeldIcons(syswk);
        }
        return Box2Sequence_ScrollTrayRight(syswk, 0, BOX2_SEQUENCE_ITEM_PARTY_OUT_MAIN);
    case BOX2_MOVE_PARTY_INPUT_BOXES:
    case BOX2_MOVE_PARTY_INPUT_SUMMARY:
        break;
    case BOX2_MOVE_PARTY_INPUT_BACK:
        if (syswk->pickState != BOX2_PICK_NONE) {
            break;
        }
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        syswk->moveMode = BOX2_MOVE_MODE_MENU;
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_BACK_BUTTON, 9,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_ITEM_PARTY_AWAY));
    case BOX2_MOVE_PARTY_INPUT_MENU_MODE:
        if (syswk->moveMode == BOX2_MOVE_MODE_MENU || syswk->pickState != BOX2_PICK_NONE) {
            break;
        }
        syswk->moveMode = BOX2_MOVE_MODE_MENU;
        return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_ITEM_PARTY_AWAY);
    case BOX2_MOVE_PARTY_INPUT_SINGLE_MODE:
    case BOX2_MOVE_PARTY_INPUT_RANGE_MODE:
    case BOX2_MOVE_PARTY_INPUT_SEARCH:
        break;
    case CURSORMOVE_CANCEL:
        if (syswk->pickState == BOX2_PICK_KEY) {
            return Box2Sequence_ItemDropHeldKey(syswk, BOX2_GET_NONE);
        }
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        syswk->moveMode = BOX2_MOVE_MODE_MENU;
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_BACK_BUTTON, 9,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_ITEM_PARTY_AWAY));
    case CURSORMOVE_SCROLL_L:
        if (CursorMove_GetPosition(syswk->app->cursorMove) == BOX2_BOXLIST_POSITION) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            return Box2Sequence_ScrollTrayLeft(syswk, 0, BOX2_SEQUENCE_ITEM_PARTY_OUT_MAIN);
        }
        break;
    case CURSORMOVE_SCROLL_R:
        if (CursorMove_GetPosition(syswk->app->cursorMove) == BOX2_BOXLIST_POSITION) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            return Box2Sequence_ScrollTrayRight(syswk, 0, BOX2_SEQUENCE_ITEM_PARTY_OUT_MAIN);
        }
        break;
    case CURSORMOVE_CURSOR_ON:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        break;
    case CURSORMOVE_CURSOR_MOVE:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        if (syswk->pickState == BOX2_PICK_NONE) {
            u8 pos = CursorMove_GetPosition(syswk->app->cursorMove);

            if (pos < BOX2_BOXLIST_POSITION) {
                Box2Main_PokemonInfoPut(syswk, pos);
            } else {
                Box2Main_PokemonInfoOff(syswk);
            }
        }
        return Box2Sequence_RunRequestedVFunction(
            syswk, Box2Sequence_PokemonMoveEndTo(syswk, BOX2_SEQUENCE_ITEM_PARTY_OUT_MAIN));
    case CURSORMOVE_NONE:
    case CURSORMOVE_SCROLL_D:
    case CURSORMOVE_SCROLL_U:
        break;
    default:
        if (syswk->pickState == BOX2_PICK_KEY) {
            return Box2Sequence_ItemDropHeldKey(syswk, res);
        }
        return Box2Sequence_ItemPartyOutTakeKey(syswk, res);
    }
    return BOX2_SEQUENCE_ITEM_PARTY_OUT_MAIN;
}

// The item arrangement: puts the party's frame away
static int Box2Sequence_ItemPartyAway(Box2SystemWork *syswk) {
    u8 pos;

    switch (syswk->app->subSequence) {
    case BOX2_ITEM_PARTY_AWAY_CLOSE_PARTY:
        Box2Main_PokemonInfoOff(syswk);
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_CURSOR, FALSE);
        if (syswk->partyWasLeft == 0) {
            Box2Frame_SlidePartyDown(syswk->app->bgWindowFrame);
        } else {
            Box2Obj_ShowScrollArrows(syswk->app, FALSE);
            Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, TRUE);
            Box2Frame_SlidePartyLeft(syswk->app->bgWindowFrame);
        }
        GFL_SoundSEPlay(SEQ_SE_SYS_42);
        syswk->app->subSequence++;
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionPartyFrameMove, BOX2_SEQUENCE_ITEM_PARTY_AWAY);
    case BOX2_ITEM_PARTY_AWAY_READY:
        syswk->app->subSequence = BOX2_ITEM_PARTY_AWAY_CLOSE_PARTY;
        Box2Obj_SetCursorAnim(syswk, BOX2_CURSOR_ANIM_READY);
        Box2Obj_SetToolButtons(syswk, BOX2_ACTOR_MENU_MODE, TRUE);
        Box2Obj_SetButtons(syswk, BOX2_BUTTON_ENABLED, BOX2_BUTTON_ENABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN);
        if (syswk->partyWasLeft == 0) {
            pos = CursorMove_GetPosition(syswk->app->cursorMove);
            if (pos >= BOX2_BOXLIST_POSITION) {
                pos = 0;
            } else if (pos >= BOX2_PARTY_POSITION) {
                pos = 0;
            }
            Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_ITEM_TRAY, pos);
            Box2Main_PokemonInfoPut(syswk, pos);
            Box2Frame_ShowPartyButton(syswk->app);
            return BOX2_SEQUENCE_ITEM_MAIN;
        } else {
            u8 cur;

            pos = 0;
            cur = CursorMove_GetPosition(syswk->app->cursorMove);
            if (cur < BOX2_BOXLIST_POSITION && cur >= BOX2_PARTY_POSITION) {
                pos = cur - BOX2_PARTY_POSITION;
            }
            Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_ITEM_PARTY, pos);
            Box2Main_PokemonInfoPut(syswk, pos + BOX2_PARTY_POSITION);
            Box2Frame_ShowBoxListButton(syswk->app);
            return BOX2_SEQUENCE_ITEM_PARTY_MAIN;
        }
    }
    return BOX2_SEQUENCE_ITEM_PARTY_AWAY;
}

// The item arrangement: an item was dropped on a Pokémon by the cursor
static int Box2Sequence_ItemDropKey(Box2SystemWork *syswk) {
    Box2ItemMoveWork *data;
    u16 item;

    if (syswk->moveMode == BOX2_MOVE_MODE_MENU) {
        syswk->moveDone = 1;
    }
    Box2Obj_ShowPokemonOutline(syswk, FALSE);
    data = syswk->app->vfunk.work;
    if (data->putPosition == syswk->pos && (syswk->getTray == BOX2_GET_NONE || syswk->getTray == syswk->tray)) {
        u16 setPosition = data->setPosition;

        FreeItemMoveWork(syswk);
        Box2Obj_SetIconBlend(syswk->app, syswk->pos, FALSE);
        CursorMove_SetPosition(syswk->app->cursorMove, syswk->pos);
        Box2Obj_SetButtons(syswk, BOX2_BUTTON_ENABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN);
        if (PML_ItemIsMail(syswk->app->getItem) == TRUE && setPosition != syswk->pos) {
            GFL_SoundSEPlay(SEQ_SE_BEEP);
            Box2Bmp_PrintMailCantMove(syswk, BOX2_WINDOW_MESSAGE);
            syswk->nextSequence = BOX2_SEQUENCE_ITEM_MAIL_CLOSE;
            return BOX2_SEQUENCE_TRGWAIT;
        }
        return BOX2_SEQUENCE_ITEM_PARTY_OUT_MAIN;
    }

    if (syswk->getTray == syswk->tray || syswk->pos >= BOX2_PARTY_POSITION) {
        Box2Obj_SetIconBlend(syswk->app, syswk->pos, TRUE);
    }
    Box2Obj_SetIconBlend(syswk->app, data->putPosition, FALSE);
    item = Box2Main_GetPokemonParam(syswk, data->putPosition, syswk->tray, PKM_PARAM_ITEM, NULL);
    Box2Main_SetPokemonParam(syswk, data->putPosition, syswk->tray, PKM_PARAM_ITEM, syswk->app->getItem);
    if (Box2Main_PokemonItemFormChange(syswk, Box2Main_GetBoxPkm(syswk, syswk->tray, data->putPosition)) == TRUE) {
        Box2Main_RecalcPartyStats(syswk, data->putPosition);
        Box2Obj_SetTrayPokemonIcon(syswk, syswk->tray, data->putPosition, syswk->app->pokemonIconId[data->putPosition]);
    }
    Box2Main_PokemonInfoPut(syswk, data->putPosition);
    CursorMove_SetPosition(syswk->app->cursorMove, data->putPosition);

    syswk->app->getItem = item;
    Box2Main_SetPokemonParam(syswk, syswk->pos, syswk->getTray, PKM_PARAM_ITEM, syswk->app->getItem);
    if (Box2Main_PokemonItemFormChange(syswk, Box2Main_GetBoxPkm(syswk, syswk->getTray, syswk->pos)) == TRUE) {
        Box2Main_RecalcPartyStats(syswk, syswk->pos);
        if (syswk->getTray == BOX2_GET_NONE || syswk->getTray == syswk->tray) {
            Box2Obj_SetTrayPokemonIcon(syswk, syswk->tray, syswk->pos, syswk->app->pokemonIconId[syswk->pos]);
        }
    }

    if (syswk->app->getItem == 0) {
        syswk->pos = data->putPosition;
        FreeItemMoveWork(syswk);
        Box2Obj_SetButtons(syswk, BOX2_BUTTON_ENABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN);
        return BOX2_SEQUENCE_ITEM_PARTY_OUT_MAIN;
    }
    Box2Obj_SetItemIcon(syswk->app, syswk->app->getItem);
    Box2Obj_SetItemIconAffine(syswk->app, TRUE);
    Box2Obj_SetAnim(syswk->app, BOX2_ACTOR_ITEM_ICON, 1);
    Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_ITEM_ICON, TRUE);
    Box2Obj_InitItemOutline(syswk->app);
    GFL_SoundSEPlay(SEQ_SE_SYS_39);
    return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionItemIconPutBack, BOX2_SEQUENCE_ITEM_DROP_TOUCH);
}

// The item arrangement: an item was dropped on a Pokémon by touch
static int Box2Sequence_ItemDropTouch(Box2SystemWork *syswk) {
    Box2ItemMoveWork *data;
    u8 oldPosition;
    u16 setPosition;
    u16 item;
    u8 pos;

    if (syswk->moveMode == BOX2_MOVE_MODE_MENU) {
        syswk->moveDone = 1;
    }
    data = syswk->app->vfunk.work;
    Box2Obj_SetIconBlend(syswk->app, data->putPosition, FALSE);
    oldPosition = syswk->pos;
    setPosition = data->setPosition;
    syswk->pos = data->putPosition;
    FreeItemMoveWork(syswk);
    item = syswk->app->getItem;
    syswk->app->getItem = 0;
    if (PML_ItemIsMail(item) == TRUE && setPosition != oldPosition) {
        GFL_SoundSEPlay(SEQ_SE_BEEP);
        Box2Obj_ShowCursor(syswk, FALSE);
        Box2Bmp_PrintMailCantMove(syswk, BOX2_WINDOW_MESSAGE);
        syswk->nextSequence = BOX2_SEQUENCE_ITEM_MAIL_CLOSE;
        return BOX2_SEQUENCE_TRGWAIT;
    }
    Box2Obj_ShowCursor(syswk, TRUE);
    pos = CursorMove_GetPosition(syswk->app->cursorMove);
    if (pos < BOX2_BOXLIST_POSITION) {
        Box2Main_PokemonInfoPut(syswk, pos);
    }
    Box2Obj_SetButtons(syswk, BOX2_BUTTON_ENABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN);
    return BOX2_SEQUENCE_ITEM_PARTY_OUT_MAIN;
}

// The item arrangement: closes the message about mail
static int Box2Sequence_ItemMailClose(Box2SystemWork *syswk) {
    Box2Bmp_ClearMessageWindowNow(syswk->app, BOX2_WINDOW_MESSAGE);
    Box2Main_PutMessageFrame(syswk);
    if (CursorMove_IsCursorVisible(syswk->app->cursorMove) == TRUE) {
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_CURSOR, TRUE);
    }
    return BOX2_SEQUENCE_ITEM_PARTY_OUT_MAIN;
}

// The item arrangement: an item was dropped on a Pokémon by the cursor, with the party out
static int Box2Sequence_ItemDropKeyPartyOut(Box2SystemWork *syswk) {
    u16 item;

    if (syswk->moveMode == BOX2_MOVE_MODE_MENU) {
        syswk->moveDone = 1;
    }
    if (syswk->app->pokemonPutKey == syswk->app->getItemInitPosition &&
        (syswk->getTray == BOX2_GET_NONE || syswk->getTray == syswk->tray)) {
        syswk->app->getItem = 0;
        Box2Obj_SetButtons(syswk, BOX2_BUTTON_ENABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN);
        return BOX2_SEQUENCE_ITEM_PARTY_OUT_MAIN;
    }

    if (syswk->getTray == syswk->tray || syswk->app->getItemInitPosition >= BOX2_PARTY_POSITION) {
        Box2Obj_SetIconBlend(syswk->app, syswk->app->getItemInitPosition, TRUE);
    }
    Box2Obj_SetIconBlend(syswk->app, syswk->app->pokemonPutKey, FALSE);
    item = Box2Main_GetPokemonParam(syswk, syswk->app->pokemonPutKey, syswk->tray, PKM_PARAM_ITEM, NULL);
    Box2Main_SetPokemonParam(syswk, syswk->app->pokemonPutKey, syswk->tray, PKM_PARAM_ITEM, syswk->app->getItem);
    if (Box2Main_PokemonItemFormChange(syswk, Box2Main_GetBoxPkm(syswk, syswk->tray, syswk->app->pokemonPutKey)) ==
        TRUE) {
        Box2Main_RecalcPartyStats(syswk, syswk->app->pokemonPutKey);
        Box2Obj_SetTrayPokemonIcon(syswk, syswk->tray, syswk->app->pokemonPutKey,
                                   syswk->app->pokemonIconId[syswk->app->pokemonPutKey]);
    }
    Box2Main_PokemonInfoPut(syswk, syswk->app->pokemonPutKey);

    syswk->app->getItem = item;
    Box2Main_SetPokemonParam(syswk, syswk->app->getItemInitPosition, syswk->getTray, PKM_PARAM_ITEM,
                             syswk->app->getItem);
    if (Box2Main_PokemonItemFormChange(
            syswk, Box2Main_GetBoxPkm(syswk, syswk->getTray, syswk->app->getItemInitPosition)) == TRUE) {
        Box2Main_RecalcPartyStats(syswk, syswk->app->getItemInitPosition);
        if (syswk->getTray == BOX2_GET_NONE || syswk->getTray == syswk->tray) {
            Box2Obj_SetTrayPokemonIcon(syswk, syswk->tray, syswk->app->getItemInitPosition,
                                       syswk->app->pokemonIconId[syswk->app->getItemInitPosition]);
        }
    }

    if (syswk->app->getItem == 0) {
        Box2Obj_SetButtons(syswk, BOX2_BUTTON_ENABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN);
        return BOX2_SEQUENCE_ITEM_PARTY_OUT_MAIN;
    }
    AllocItemMoveWork(syswk);
    ((Box2ItemMoveWork *)syswk->app->vfunk.work)->putPosition = syswk->app->pokemonPutKey;
    Box2Obj_SetItemIcon(syswk->app, syswk->app->getItem);
    Box2Obj_SetItemIconAffine(syswk->app, TRUE);
    Box2Obj_SetAnim(syswk->app, BOX2_ACTOR_ITEM_ICON, 1);
    Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_ITEM_ICON, TRUE);
    Box2Obj_InitItemOutline(syswk->app);
    GFL_SoundSEPlay(SEQ_SE_SYS_39);
    return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionItemIconPutBack, BOX2_SEQUENCE_ITEM_DROP_TOUCH);
}

// The item arrangement in the party: waits for a touch or for the cursor to pick something
static int Box2Sequence_ItemPartyMain(Box2SystemWork *syswk) {
    u32 res;

    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_SELECT) {
        res = Box2Sequence_NextMoveMode(syswk, BOX2_SEQUENCE_ITEM_PARTY_IN);
        if (syswk->moveMode == BOX2_MOVE_MODE_SINGLE && syswk->fromMenu == 0) {
            u8 pos = CursorMove_GetPosition(syswk->app->cursorMove);

            if (pos < PARTY_SIZE) {
                syswk->pos = pos + BOX2_PARTY_POSITION;
            } else {
                syswk->pos = BOX2_PARTY_POSITION;
            }
        }
        return res;
    }

    res = Box2Ui_GetLeftPartyPokemonTrigger();
    if (res != CURSORMOVE_NONE) {
        CursorMove_SetCursorVisible(syswk->app->cursorMove, FALSE);
        if (Box2Main_GetPokemonParam(syswk, res + BOX2_PARTY_POSITION, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) !=
            0) {
            GFL_SoundSEPlay(SEQ_SE_SYS_39);
            GFL_HIDGetTouchPressedPoint(&syswk->app->tpx, &syswk->app->tpy);
            Box2Main_PokemonInfoPut(syswk, res + BOX2_PARTY_POSITION);
            return Box2Sequence_ItemPartyTakeTouched(syswk, res + BOX2_PARTY_POSITION);
        }
        Box2Main_PokemonInfoOff(syswk);
        if (Box2Frame_IsMenuOnScreen(syswk->app->bgWindowFrame) == TRUE) {
            Box2Ui_StartCursorMove(syswk->app, (u8)res, CursorMove_GetPosition(syswk->app->cursorMove));
            CursorMove_SetPosition(syswk->app->cursorMove, res + BOX2_PARTY_POSITION);
            return Box2Sequence_ItemPartyMenuClose(syswk);
        }
        CursorMove_SetPosition(syswk->app->cursorMove, res);
        Box2Ui_PlaceCursorActor(syswk, res);
        return BOX2_SEQUENCE_ITEM_PARTY_MAIN;
    }

    res = Box2Ui_UpdateCursor8(syswk);
    switch (res) {
    case BOX2_ITEM_PARTY_INPUT_BOXES:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_PARTY_BUTTON,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_ARRANGE_PARTY_AWAY));
    case BOX2_ITEM_PARTY_INPUT_CLOSE:
        GFL_SoundSEPlay(SEQ_SE_CLOSE1);
        syswk->param->closed = TRUE;
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_CLOSE_BUTTON, 8, BOX2_SEQUENCE_LEAVE_STATE);
    case BOX2_ITEM_PARTY_INPUT_BACK:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_BACK_BUTTON, 9,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_ARRANGE_PARTY_AWAY));
    case BOX2_ITEM_PARTY_INPUT_MOVE:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        syswk->moveMode = BOX2_MOVE_MODE_MENU;
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_FOURTH,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_ITEM_PARTY_IN));
    case BOX2_ITEM_PARTY_INPUT_BAG:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        if (syswk->app->getItem == 0) {
            syswk->subProcReturn = BOX2_SUBRETURN_MENU_PARTY;
            syswk->currentReceivePosition = 10;
            return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_FIFTH,
                                                Box2Sequence_Goto(syswk, BOX2_SEQUENCE_TAKE_ITEM));
        }
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_FIFTH,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_TAKE_ITEM));
    case BOX2_ITEM_PARTY_INPUT_CANCEL: {
        u8 pos;

        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        pos = syswk->pos - BOX2_PARTY_POSITION;
        Box2Ui_StartCursorMove(syswk->app, pos, CursorMove_GetPosition(syswk->app->cursorMove));
        CursorMove_SetPosition(syswk->app->cursorMove, pos);
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_LAST, BOX2_SEQUENCE_ITEM_PARTY_MENU_CLOSE);
    }
    case BOX2_ITEM_PARTY_INPUT_MENU_MODE:
        if (syswk->moveMode == BOX2_MOVE_MODE_SINGLE) {
            syswk->moveMode = BOX2_MOVE_MODE_MENU;
            return Box2Sequence_SetMoveMode(syswk, BOX2_SEQUENCE_ITEM_PARTY_IN);
        }
        break;
    case BOX2_ITEM_PARTY_INPUT_SINGLE_MODE:
        if (syswk->moveMode == BOX2_MOVE_MODE_MENU) {
            syswk->moveMode = BOX2_MOVE_MODE_SINGLE;
            res = Box2Sequence_SetMoveMode(syswk, BOX2_SEQUENCE_ITEM_PARTY_IN);
            if (syswk->fromMenu == 0) {
                u8 pos = CursorMove_GetPosition(syswk->app->cursorMove);

                if (pos < PARTY_SIZE) {
                    syswk->pos = pos + BOX2_PARTY_POSITION;
                } else {
                    syswk->pos = BOX2_PARTY_POSITION;
                }
            }
            return res;
        }
        break;
    case CURSORMOVE_CURSOR_ON:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        break;
    case CURSORMOVE_CURSOR_MOVE: {
        u8 pos = CursorMove_GetPosition(syswk->app->cursorMove);

        if (pos < PARTY_SIZE) {
            Box2Main_PokemonInfoPut(syswk, pos + BOX2_PARTY_POSITION);
        } else if (pos == BOX2_ITEM_PARTY_INPUT_BOXES) {
            Box2Main_PokemonInfoOff(syswk);
        }
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        return Box2Sequence_RunRequestedVFunction(syswk,
                                                  Box2Sequence_PokemonMoveEndTo(syswk, BOX2_SEQUENCE_ITEM_PARTY_MAIN));
    }
    case CURSORMOVE_CANCEL:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        if (Box2Frame_IsMenuOnScreen(syswk->app->bgWindowFrame) == TRUE) {
            u8 pos = syswk->pos - BOX2_PARTY_POSITION;

            Box2Ui_StartCursorMove(syswk->app, pos, CursorMove_GetPosition(syswk->app->cursorMove));
            CursorMove_SetPosition(syswk->app->cursorMove, pos);
            return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_LAST, BOX2_SEQUENCE_ITEM_PARTY_MENU_CLOSE);
        }
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_BACK_BUTTON, 9,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_ARRANGE_PARTY_AWAY));
    case CURSORMOVE_NONE:
    case CURSORMOVE_SCROLL_R:
    case CURSORMOVE_SCROLL_L:
    case CURSORMOVE_SCROLL_D:
    case CURSORMOVE_SCROLL_U:
        break;
    default:
        if (Box2Main_GetPokemonParam(syswk, res + BOX2_PARTY_POSITION, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) !=
            0) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            return Box2Sequence_ItemPartyOpenMenu(syswk, res + BOX2_PARTY_POSITION);
        }
        break;
    }
    return BOX2_SEQUENCE_ITEM_PARTY_MAIN;
}

// The item arrangement in the party: closes the menu
static int Box2Sequence_ItemPartyMenuClose(Box2SystemWork *syswk) {
    Box2Frame_SlideMenuOut(syswk->app->bgWindowFrame);
    Box2Obj_ShowPokemonOutline(syswk, FALSE);
    Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
    Box2Main_PutMessageFrame(syswk);
    Box2Frame_ShowBoxListButton(syswk->app);
    return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionItemArrangeMenuOpen,
                                     Box2Sequence_PokemonMoveEndTo(syswk, BOX2_SEQUENCE_ITEM_PARTY_MAIN));
}

// The item arrangement in the party: an item was dropped
static int Box2Sequence_ItemPartyDrop(Box2SystemWork *syswk) {
    Box2ItemMoveWork *data = syswk->app->vfunk.work;

    if (syswk->app->getItem == 0) {
        FreeItemMoveWork(syswk);
        Box2Bmp_PrintItemMessage(syswk, BOX2_ITEM_MESSAGE_CAN_HOLD, BOX2_WINDOW_MESSAGE);
        CursorMove_SetPosition(syswk->app->cursorMove, BOX2_ITEM_PARTY_INPUT_BAG);
        syswk->app->oldCurPosition = BOX2_ITEM_PARTY_INPUT_BAG;
        Box2Ui_PlaceCursorActor(syswk, BOX2_ITEM_PARTY_INPUT_BAG);
        Box2Obj_ShowCursor(syswk, TRUE);
        return BOX2_SEQUENCE_ITEM_PARTY_MAIN;
    }
    if (data->putPosition == syswk->pos) {
        u16 setPosition = data->setPosition;

        FreeItemMoveWork(syswk);
        CursorMove_SetPosition(syswk->app->cursorMove, BOX2_ITEM_PARTY_INPUT_MOVE);
        syswk->app->oldCurPosition = BOX2_ITEM_PARTY_INPUT_MOVE;
        Box2Ui_PlaceCursorActor(syswk, BOX2_ITEM_PARTY_INPUT_MOVE);
        if (PML_ItemIsMail(syswk->app->getItem) == TRUE && setPosition != syswk->pos) {
            Box2Obj_SetIconBlend(syswk->app, syswk->pos, FALSE);
            Box2Bmp_PrintItemMessage(syswk, BOX2_ITEM_MESSAGE_MAIL_CANT_MOVE, BOX2_WINDOW_MESSAGE);
            GFL_SoundSEPlay(SEQ_SE_BEEP);
            syswk->nextSequence = BOX2_SEQUENCE_OPEN_MENU;
            return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_TRGWAIT);
        }
        Box2Bmp_PrintItemMessage(syswk, BOX2_ITEM_MESSAGE_SELECTED, BOX2_WINDOW_MESSAGE);
        Box2Obj_ShowCursor(syswk, TRUE);
        return BOX2_SEQUENCE_ITEM_PARTY_MAIN;
    }
    if (PML_ItemIsMail(syswk->app->getItem) == TRUE) {
        FreeItemMoveWork(syswk);
        GFL_SoundSEPlay(SEQ_SE_BEEP);
        Box2Obj_SetIconBlend(syswk->app, syswk->pos, FALSE);
        Box2Bmp_PrintItemMessage(syswk, BOX2_ITEM_MESSAGE_MAIL_CANT_MOVE, BOX2_WINDOW_MESSAGE);
        GFL_SoundSEPlay(SEQ_SE_BEEP);
        CursorMove_SetPosition(syswk->app->cursorMove, BOX2_ITEM_PARTY_INPUT_MOVE);
        syswk->app->oldCurPosition = BOX2_ITEM_PARTY_INPUT_MOVE;
        Box2Ui_PlaceCursorActor(syswk, BOX2_ITEM_PARTY_INPUT_MOVE);
        Box2Obj_ShowCursor(syswk, TRUE);
        syswk->nextSequence = BOX2_SEQUENCE_OPEN_MENU;
        return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_TRGWAIT);
    }
    Box2Obj_SetIconBlend(syswk->app, data->putPosition, FALSE);
    Box2Obj_SetIconBlend(syswk->app, syswk->pos, TRUE);
    Box2Obj_ShowPokemonOutline(syswk, FALSE);
    Box2Obj_SetItemIconAffine(syswk->app, TRUE);
    Box2Obj_SetAnim(syswk->app, BOX2_ACTOR_ITEM_ICON, 2);
    return BOX2_SEQUENCE_ITEM_PARTY_SWAP;
}

// The item arrangement in the party: swaps the items once the icon has landed
static int Box2Sequence_ItemPartySwap(Box2SystemWork *syswk) {
    Box2ItemMoveWork *data;
    u16 item;

    if (Box2Obj_IsAnimActive(syswk->app, BOX2_ACTOR_ITEM_ICON) == TRUE) {
        return BOX2_SEQUENCE_ITEM_PARTY_SWAP;
    }
    Box2Obj_SetItemIconAffine(syswk->app, FALSE);
    Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_ITEM_ICON, FALSE);
    data = syswk->app->vfunk.work;
    item = Box2Main_GetPokemonParam(syswk, data->putPosition, syswk->tray, PKM_PARAM_ITEM, NULL);
    Box2Main_SetPokemonParam(syswk, data->putPosition, syswk->tray, PKM_PARAM_ITEM, syswk->app->getItem);
    if (Box2Main_PokemonItemFormChange(syswk, Box2Main_GetBoxPkm(syswk, syswk->tray, data->putPosition)) == TRUE) {
        Box2Main_RecalcPartyStats(syswk, data->putPosition);
        Box2Obj_SetTrayPokemonIcon(syswk, syswk->tray, data->putPosition, syswk->app->pokemonIconId[data->putPosition]);
    }
    Box2Main_PokemonInfoPut(syswk, data->putPosition);

    syswk->app->getItem = item;
    Box2Main_SetPokemonParam(syswk, syswk->pos, syswk->getTray, PKM_PARAM_ITEM, syswk->app->getItem);
    if (syswk->getTray == BOX2_GET_NONE || syswk->getTray == syswk->tray) {
        if (Box2Main_PokemonItemFormChange(syswk, Box2Main_GetBoxPkm(syswk, syswk->tray, syswk->pos)) == TRUE) {
            Box2Main_RecalcPartyStats(syswk, syswk->pos);
            Box2Obj_SetTrayPokemonIcon(syswk, syswk->tray, syswk->pos, syswk->app->pokemonIconId[syswk->pos]);
        }
    }

    if (syswk->app->getItem == 0) {
        syswk->pos = data->putPosition;
        FreeItemMoveWork(syswk);
        Box2Frame_ShowBoxListButton(syswk->app);
        CursorMove_SetPosition(syswk->app->cursorMove, syswk->pos - BOX2_PARTY_POSITION);
        syswk->app->oldCurPosition = syswk->pos - BOX2_PARTY_POSITION;
        Box2Main_PokemonInfoPut(syswk, syswk->pos);
        CursorMove_SetCursorVisible(syswk->app->cursorMove, TRUE);
        return BOX2_SEQUENCE_ITEM_PARTY_MAIN;
    }
    GFL_SoundSEPlay(SEQ_SE_SYS_39);
    Box2Obj_SetItemIcon(syswk->app, syswk->app->getItem);
    Box2Obj_SetItemIconAffine(syswk->app, TRUE);
    Box2Obj_SetAnim(syswk->app, BOX2_ACTOR_ITEM_ICON, 1);
    Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_ITEM_ICON, TRUE);
    Box2Obj_InitItemOutline(syswk->app);
    return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionItemArrangeMenuCancel,
                                     Box2Sequence_Goto(syswk, BOX2_SEQUENCE_ITEM_PARTY_RETURN));
}

// The item arrangement in the party: puts the item back where it was taken
static int Box2Sequence_ItemPartyReturn(Box2SystemWork *syswk) {
    switch (syswk->app->subSequence) {
    case BOX2_ITEM_PARTY_RETURN_HIDE_ICON:
        GFL_SoundSEPlay(SEQ_SE_SYS_40);
        Box2Obj_SetIconBlend(syswk->app, ((Box2ItemMoveWork *)syswk->app->vfunk.work)->putPosition, FALSE);
        Box2Obj_ShowPokemonOutline(syswk, FALSE);
        Box2Obj_SetItemIconAffine(syswk->app, TRUE);
        Box2Obj_SetAnim(syswk->app, BOX2_ACTOR_ITEM_ICON, 2);
        CursorMove_SetPosition(syswk->app->cursorMove, syswk->pos - BOX2_PARTY_POSITION);
        syswk->app->oldCurPosition = syswk->pos - BOX2_PARTY_POSITION;
        FreeItemMoveWork(syswk);
        syswk->app->subSequence++;
        break;
    case BOX2_ITEM_PARTY_RETURN_WAIT_ICON_HIDE:
        if (Box2Obj_IsAnimActive(syswk->app, BOX2_ACTOR_ITEM_ICON) != TRUE) {
            Box2Main_PokemonInfoPut(syswk, syswk->pos);
            CursorMove_SetCursorVisible(syswk->app->cursorMove, TRUE);
            Box2Frame_ShowBoxListButton(syswk->app);
            return BOX2_SEQUENCE_ITEM_PARTY_MAIN;
        }
        break;
    }
    return BOX2_SEQUENCE_ITEM_PARTY_RETURN;
}

// The Dream World mode's main state: waits for a touch or for the cursor to pick a Pokémon
static int Box2Sequence_DreamWorldMain(Box2SystemWork *syswk) {
    u32 res = Box2Ui_UpdateCursor15(syswk);

    switch (res) {
    case BOX2_DREAM_WORLD_INPUT_TITLE:
        Box2Main_PokemonSelectOff(syswk);
        break;
    case BOX2_DREAM_WORLD_INPUT_SCROLL_LEFT:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        Box2Main_PokemonSelectOff(syswk);
        CursorMove_SetPosition(syswk->app->cursorMove, BOX2_DREAM_WORLD_INPUT_TITLE);
        Box2Ui_PlaceCursorActor(syswk, BOX2_DREAM_WORLD_INPUT_TITLE);
        return Box2Sequence_ScrollTrayLeft(syswk, 0, BOX2_SEQUENCE_DREAM_WORLD_MAIN);
    case BOX2_DREAM_WORLD_INPUT_SCROLL_RIGHT:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        Box2Main_PokemonSelectOff(syswk);
        CursorMove_SetPosition(syswk->app->cursorMove, BOX2_DREAM_WORLD_INPUT_TITLE);
        Box2Ui_PlaceCursorActor(syswk, BOX2_DREAM_WORLD_INPUT_TITLE);
        return Box2Sequence_ScrollTrayRight(syswk, 0, BOX2_SEQUENCE_DREAM_WORLD_MAIN);
    case BOX2_DREAM_WORLD_INPUT_BACK:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        syswk->param->closed = FALSE;
        syswk->param->tray = BOX2_GET_NONE;
        syswk->param->position = BOX2_GET_NONE;
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_BACK_BUTTON, 9, BOX2_SEQUENCE_ASK_CONTINUE);
    case BOX2_DREAM_WORLD_INPUT_TUCK_IN:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_FIFTH,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_DREAM_WORLD_PICK));
    case BOX2_DREAM_WORLD_INPUT_CANCEL: {
        u8 pos;

        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        pos = syswk->pos;
        Box2Ui_StartCursorMove(syswk->app, pos, CursorMove_GetPosition(syswk->app->cursorMove));
        CursorMove_SetPosition(syswk->app->cursorMove, pos);
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_LAST, BOX2_SEQUENCE_DREAM_WORLD_MENU_CLOSE);
    }
    case CURSORMOVE_SCROLL_L:
        if (CursorMove_GetPosition(syswk->app->cursorMove) == BOX2_DREAM_WORLD_INPUT_TITLE) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            Box2Main_PokemonSelectOff(syswk);
            return Box2Sequence_ScrollTrayLeft(syswk, 0, BOX2_SEQUENCE_DREAM_WORLD_MAIN);
        }
        break;
    case CURSORMOVE_SCROLL_R:
        if (CursorMove_GetPosition(syswk->app->cursorMove) == BOX2_DREAM_WORLD_INPUT_TITLE) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            Box2Main_PokemonSelectOff(syswk);
            return Box2Sequence_ScrollTrayRight(syswk, 0, BOX2_SEQUENCE_DREAM_WORLD_MAIN);
        }
        break;
    case CURSORMOVE_CURSOR_ON:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        break;
    case CURSORMOVE_CURSOR_MOVE: {
        u8 pos = CursorMove_GetPosition(syswk->app->cursorMove);

        if (pos < BOX2_PARTY_POSITION) {
            Box2Main_PokemonInfoPut(syswk, pos);
        } else if (pos != BOX2_DREAM_WORLD_INPUT_TUCK_IN && pos != BOX2_DREAM_WORLD_INPUT_CANCEL) {
            Box2Main_PokemonInfoOff(syswk);
        }
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        return Box2Sequence_RunRequestedVFunction(syswk,
                                                  Box2Sequence_PokemonMoveEndTo(syswk, BOX2_SEQUENCE_DREAM_WORLD_MAIN));
    }
    case CURSORMOVE_CANCEL:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        if (Box2Frame_IsMenuOnScreen(syswk->app->bgWindowFrame) == TRUE) {
            u8 pos = syswk->pos;

            Box2Ui_StartCursorMove(syswk->app, pos, CursorMove_GetPosition(syswk->app->cursorMove));
            CursorMove_SetPosition(syswk->app->cursorMove, pos);
            return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_LAST, BOX2_SEQUENCE_DREAM_WORLD_MENU_CLOSE);
        }
        syswk->param->closed = FALSE;
        syswk->param->tray = BOX2_GET_NONE;
        syswk->param->position = BOX2_GET_NONE;
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_BACK_BUTTON, 9, BOX2_SEQUENCE_ASK_CONTINUE);
    case CURSORMOVE_NONE:
    case CURSORMOVE_SCROLL_D:
    case CURSORMOVE_SCROLL_U:
        break;
    default:
        if (Box2Main_GetPokemonParam(syswk, res, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) != 0) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            syswk->pos = res;
            Box2Bmp_OpenMenu(syswk, sDreamWorldMenu, 2);
            Box2Main_PokemonInfoPut(syswk, res);
            Box2Obj_PutPokemonOutline(syswk);
            CursorMove_SetPosition(syswk->app->cursorMove, BOX2_DREAM_WORLD_INPUT_TUCK_IN);
            if (Box2Frame_IsMenuOnScreen(syswk->app->bgWindowFrame) == TRUE) {
                return Box2Sequence_DreamWorldMenuOpened(syswk);
            }
            Box2Ui_StartCursorMove(syswk->app, BOX2_DREAM_WORLD_INPUT_TUCK_IN, res);
            Box2Frame_SlideMenuIn(syswk->app->bgWindowFrame);
            return Box2Sequence_RunVFunction(
                syswk, Box2Main_VFunctionCursorMoveFrame,
                Box2Sequence_PokemonMoveEndTo(syswk, BOX2_SEQUENCE_DREAM_WORLD_MENU_OPENED));
        }
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        Box2Main_PokemonInfoPut(syswk, res);
        if (Box2Frame_IsMenuOnScreen(syswk->app->bgWindowFrame) == TRUE) {
            Box2Frame_SlideMenuOut(syswk->app->bgWindowFrame);
            Box2Obj_ShowPokemonOutline(syswk, FALSE);
            Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
            Box2Main_PutMessageFrame(syswk);
            return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionFrameMove, BOX2_SEQUENCE_DREAM_WORLD_MAIN);
        }
        break;
    }
    return BOX2_SEQUENCE_DREAM_WORLD_MAIN;
}

// Dream World mode: the picked Pokémon's menu was already open
static int Box2Sequence_DreamWorldMenuOpened(Box2SystemWork *syswk) {
    Box2Bmp_PrintPokemonMoveMessage(syswk, syswk->pos, BOX2_POKEMOVE_MESSAGE_SELECTED, BOX2_WINDOW_MESSAGE);
    return BOX2_SEQUENCE_DREAM_WORLD_MAIN;
}

// Dream World mode: picks the Pokémon, unless it is an egg or can't be picked
static int Box2Sequence_DreamWorldPick(Box2SystemWork *syswk) {
    switch (syswk->app->subSequence) {
    case BOX2_DREAM_WORLD_PICK_CLOSE_MENU:
        Box2Obj_ShowCursor(syswk, FALSE);
        Box2Frame_SlideMenuOut(syswk->app->bgWindowFrame);
        syswk->app->subSequence++;
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionFrameMove, BOX2_SEQUENCE_DREAM_WORLD_PICK);
    case BOX2_DREAM_WORLD_PICK_CHECK_ELIGIBILITY:
        if (Box2Main_GetPokemonParam(syswk, syswk->pos, syswk->tray, PKM_PARAM_IS_EGG, NULL) != 0) {
            Box2Bmp_PrintDenyMessage(syswk, BOX2_MOVE_ERR_EGG, BOX2_WINDOW_MESSAGE);
            syswk->nextSequence = BOX2_SEQUENCE_OPEN_MENU;
            return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_TRGWAIT);
        }
        if (Box2Main_IsSpeciesSendable(syswk, syswk->pos) == FALSE) {
            Box2Bmp_PrintDenyMessage(syswk, BOX2_MOVE_ERR_NOT_SLEEPY, BOX2_WINDOW_MESSAGE_TALL);
            syswk->nextSequence = BOX2_SEQUENCE_OPEN_MENU;
            return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_TRGWAIT);
        }
        Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, TRUE);
        Box2Obj_SetIconBlend(syswk->app, syswk->pos, FALSE);
        Box2Bmp_PrintTuckIn(syswk);
        syswk->app->subSequence = BOX2_DREAM_WORLD_PICK_CLOSE_MENU;
        return Box2Sequence_OpenYesNumber(syswk, BOX2_YESNO_TUCK_IN);
    }
    return BOX2_SEQUENCE_DREAM_WORLD_PICK;
}

// Dream World mode: closes the menu
static int Box2Sequence_DreamWorldMenuClose(Box2SystemWork *syswk) {
    Box2Frame_SlideMenuOut(syswk->app->bgWindowFrame);
    Box2Obj_ShowPokemonOutline(syswk, FALSE);
    Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
    Box2Main_PutMessageFrame(syswk);
    return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionCursorMoveFrame,
                                     Box2Sequence_PokemonMoveEndTo(syswk, BOX2_SEQUENCE_DREAM_WORLD_MAIN));
}

static int Box2Sequence_CallPokemonStatus(Box2SystemWork *syswk) {
    return Box2Sequence_WipeOutCallSubProc(syswk, BOX2_SUBPROC_SUMMARY);
}

// Takes the held item into the bag, unless the Pokémon is an egg or holds mail
static int Box2Sequence_TakeItem(Box2SystemWork *syswk) {
    u32 item;

    switch (syswk->app->subSequence) {
    case BOX2_TAKE_ITEM_CHECK_ITEM:
        if (syswk->param->mode == BOX2_MODE_BATTLE_BOX && syswk->param->battleBoxLocked == 1) {
            Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_CURSOR, FALSE);
            Box2Frame_SlideMenuOut(syswk->app->bgWindowFrame);
            syswk->app->subSequence = BOX2_TAKE_ITEM_BATTLE_BOX_LOCKED_ERROR;
            return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionFrameMove, BOX2_SEQUENCE_TAKE_ITEM);
        }
        if (Box2Main_GetPokemonParam(syswk, syswk->pos, syswk->tray, PKM_PARAM_IS_EGG, NULL) == 0) {
            item = Box2Main_GetPokemonParam(syswk, syswk->pos, syswk->tray, PKM_PARAM_ITEM, NULL);
            if (item == 0) {
                return Box2Sequence_WipeOutCallSubProc(syswk, BOX2_SUBPROC_BAG);
            }
            Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_CURSOR, FALSE);
            Box2Obj_SetToolButtons(syswk, BOX2_ACTOR_MENU_MODE, FALSE);
            Box2Obj_ShowScrollArrows(syswk->app, FALSE);
            if (PML_ItemIsMail(item) == TRUE) {
                Box2Frame_SlideMenuOut(syswk->app->bgWindowFrame);
                syswk->app->subSequence = BOX2_TAKE_ITEM_MAIL_ERROR;
                return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionFrameMove, BOX2_SEQUENCE_TAKE_ITEM);
            }
            if (syswk->pos < BOX2_PARTY_POSITION) {
                Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, TRUE);
            } else {
                Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_PARTY_AND_HELD, TRUE);
            }
            Box2Obj_SetIconBlend(syswk->app, syswk->pos, FALSE);
            syswk->app->iconsDimmed = 1;
            Box2Frame_HideMenu(syswk->app->bgWindowFrame);
            Box2Bmp_PrintTakeItem(syswk, item, BOX2_WINDOW_MESSAGE);
            if (syswk->param->mode == BOX2_MODE_MOVE_ITEMS) {
                return Box2Sequence_OpenYesNumber(syswk, BOX2_YESNO_PUT_ITEM_IN_BAG);
            }
            return Box2Sequence_OpenYesNumber(syswk, BOX2_YESNO_TAKE_ITEM);
        }
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_CURSOR, FALSE);
        Box2Frame_SlideMenuOut(syswk->app->bgWindowFrame);
        syswk->app->subSequence = BOX2_TAKE_ITEM_EGG_ERROR;
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionFrameMove, BOX2_SEQUENCE_TAKE_ITEM);
    case BOX2_TAKE_ITEM_MAIL_ERROR:
        GFL_SoundSEPlay(SEQ_SE_BEEP);
        Box2Bmp_PrintMailCantTake(syswk, BOX2_WINDOW_MESSAGE);
        syswk->nextSequence = BOX2_SEQUENCE_OPEN_MENU;
        return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_TRGWAIT);
    case BOX2_TAKE_ITEM_EGG_ERROR:
        GFL_SoundSEPlay(SEQ_SE_BEEP);
        Box2Bmp_PrintItemMessage(syswk, BOX2_ITEM_MESSAGE_EGG_CANT_HOLD, BOX2_WINDOW_MESSAGE);
        syswk->nextSequence = BOX2_SEQUENCE_OPEN_MENU;
        return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_TRGWAIT);
    case BOX2_TAKE_ITEM_BATTLE_BOX_LOCKED_ERROR:
        GFL_SoundSEPlay(SEQ_SE_BEEP);
        Box2Bmp_PrintBattleBoxLocked(syswk, TRUE);
        syswk->nextSequence = BOX2_SEQUENCE_SUB_PROC_RETURN;
        return BOX2_SEQUENCE_TRGWAIT;
    }
    return BOX2_SEQUENCE_TAKE_ITEM;
}

static int Box2Sequence_CallBoxSearch(Box2SystemWork *syswk) {
    return Box2Sequence_WipeOutCallSubProc(syswk, BOX2_SUBPROC_SEARCH);
}

// Back from the summary: shows the Pokémon and fades in
static int Box2Sequence_SummaryReturn(Box2SystemWork *syswk) {
    if (syswk->getTray != BOX2_GET_NONE) {
        Box2Main_PokemonInfoPutCore(syswk, syswk->getTray, syswk->pos);
    } else {
        Box2Main_PokemonInfoPut(syswk, syswk->pos);
    }
    Box2Obj_SetCursorAnim(syswk, BOX2_CURSOR_ANIM_READY);
    Box2Obj_SetToolButtons(syswk, syswk->moveMode + 9, TRUE);
    switch (syswk->param->mode) {
    case BOX2_MODE_DEPOSIT:
        syswk->app->messageNextSequence = Box2Sequence_DepositSummaryReturn(syswk);
        break;
    case BOX2_MODE_WITHDRAW:
        syswk->app->messageNextSequence = Box2Sequence_WithdrawSummaryReturn(syswk);
        break;
    case BOX2_MODE_MOVE_POKEMON:
        syswk->app->messageNextSequence = Box2Sequence_ArrangeSummaryReturn(syswk);
        break;
    case BOX2_MODE_BATTLE_BOX:
        syswk->app->messageNextSequence = Box2Sequence_BattleBoxSummaryReturn(syswk);
        break;
    }
    return Box2Sequence_StartWait(syswk);
}

// Back from box name entry: puts the cursor on the box list and fades in
static int Box2Sequence_NameInputReturn(Box2SystemWork *syswk) {
    Box2Main_PokemonInfoOff(syswk);
    switch (syswk->param->mode) {
    case BOX2_MODE_WITHDRAW:
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_WITHDRAW, BOX2_PARTY_POSITION);
        syswk->app->oldCurPosition = BOX2_PARTY_POSITION;
        syswk->app->messageNextSequence = BOX2_SEQUENCE_WITHDRAW_MAIN;
        break;
    case BOX2_MODE_MOVE_POKEMON:
        Box2Frame_ShowPartyButton(syswk->app);
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_ARRANGE_TRAY, BOX2_PARTY_POSITION);
        syswk->app->oldCurPosition = BOX2_PARTY_POSITION;
        syswk->app->messageNextSequence = BOX2_SEQUENCE_ARRANGE_MAIN;
        break;
    case BOX2_MODE_MOVE_ITEMS:
        Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY | BOX2_ICON_CHECK_ELIGIBILITY, TRUE);
        Box2Frame_ShowPartyButton(syswk->app);
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_ITEM_TRAY, BOX2_PARTY_POSITION);
        syswk->app->oldCurPosition = BOX2_PARTY_POSITION;
        syswk->app->messageNextSequence = BOX2_SEQUENCE_ITEM_MAIN;
        break;
    case BOX2_MODE_BATTLE_BOX:
        Box2Frame_ShowPartyButton(syswk->app);
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_BATTLE_BOX_TRAY, BOX2_PARTY_POSITION);
        syswk->app->oldCurPosition = BOX2_PARTY_POSITION;
        syswk->app->messageNextSequence = BOX2_SEQUENCE_ARRANGE_BOX_MAIN;
        break;
    }
    return Box2Sequence_StartWait(syswk);
}

// Back from the Bag: fades in
static int Box2Sequence_BagReturn(Box2SystemWork *syswk) {
    switch (syswk->param->mode) {
    case BOX2_MODE_MOVE_POKEMON:
        syswk->app->messageNextSequence = Box2Sequence_ArrangeGiveItemReturn(syswk);
        break;
    case BOX2_MODE_MOVE_ITEMS:
        syswk->app->messageNextSequence = Box2Sequence_ItemGiveItemReturn(syswk);
        break;
    case BOX2_MODE_BATTLE_BOX:
        syswk->app->messageNextSequence = Box2Sequence_BattleBoxGiveItemReturn(syswk);
        break;
    }
    return Box2Sequence_StartWait(syswk);
}

// Back from Pokemon search: restores the moving layout and fades in
static int Box2Sequence_BoxSearchReturn(Box2SystemWork *syswk) {
    u32 max;

    if (syswk->subProcReturn == BOX2_SUBRETURN_MOVE_TRAY || syswk->subProcReturn == BOX2_SUBRETURN_MOVE_TRAY_HELD) {
        max = BOX2_PARTY_POSITION;
    } else {
        max = BOX2_BOXLIST_POSITION;
    }
    if (syswk->pos < max) {
        if (syswk->getTray != BOX2_GET_NONE) {
            Box2Main_PokemonInfoPutCore(syswk, syswk->getTray, syswk->pos);
        } else {
            Box2Main_PokemonInfoPut(syswk, syswk->pos);
        }
    } else {
        Box2Main_PokemonInfoOff(syswk);
    }
    Box2Obj_SetCursorAnim(syswk, BOX2_CURSOR_ANIM_READY);
    Box2Obj_SetToolButtons(syswk, syswk->moveMode + 9, TRUE);
    switch (syswk->param->mode) {
    case BOX2_MODE_MOVE_POKEMON:
        syswk->app->messageNextSequence = Box2Sequence_ArrangeMoveSummaryReturn(syswk);
        break;
    case BOX2_MODE_BATTLE_BOX:
        syswk->app->messageNextSequence = Box2Sequence_BattleBoxMoveSummaryReturn(syswk);
        break;
    }
    return Box2Sequence_StartWait(syswk);
}

// Says which item was given
static int Box2Sequence_GivenItemMessage(Box2SystemWork *syswk) {
    Box2Bmp_PrintGiveItem(syswk, syswk->subRet, BOX2_WINDOW_MESSAGE);
    if (syswk->param->mode == BOX2_MODE_MOVE_ITEMS) {
        syswk->nextSequence = BOX2_SEQUENCE_ITEM_HIDE_ICON;
    } else {
        syswk->nextSequence = BOX2_SEQUENCE_OPEN_MENU;
    }
    return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_TRGWAIT);
}

// Opens the markings
static int Box2Sequence_MarkingOpen(Box2SystemWork *syswk) {
    switch (syswk->app->subSequence) {
    case BOX2_OPEN_MARKINGS_CLOSE_MENU:
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_CURSOR, FALSE);
        Box2Obj_SetToolButtons(syswk, BOX2_ACTOR_MENU_MODE, FALSE);
        Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
        Box2Main_PutMessageFrame(syswk);
        Box2Frame_SlideMenuOut(syswk->app->bgWindowFrame);
        syswk->app->subSequence++;
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionFrameMove, BOX2_SEQUENCE_MARKING_OPEN);
    case BOX2_OPEN_MARKINGS_OPEN_MARKINGS:
        syswk->app->markings = Box2Main_GetPokemonParam(syswk, syswk->pos, syswk->tray, PKM_PARAM_MARKINGS, NULL);
        Box2Main_MarkingPutMain(syswk, syswk->app->markings);
        Box2Frame_SlideMarkingIn(syswk->app->bgWindowFrame);
        GFL_SoundSEPlay(SEQ_SE_SYS_42);
        syswk->app->subSequence++;
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionMarkingFrameMove, BOX2_SEQUENCE_MARKING_OPEN);
    case BOX2_OPEN_MARKINGS_READY:
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_MARKINGS, 0);
        Box2Obj_ShowScrollArrows(syswk->app, FALSE);
        Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, TRUE);
        Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_PARTY_AND_HELD, TRUE);
        Box2Obj_SetIconBlend(syswk->app, syswk->pos, FALSE);
        Box2Bmp_PrintTouchMark(syswk, BOX2_WINDOW_MESSAGE);
        return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_MARKING_MAIN);
    }
    return BOX2_SEQUENCE_MARKING_OPEN;
}

// The markings: toggles a mark, or sets or cancels them
static int Box2Sequence_MarkingMain(Box2SystemWork *syswk) {
    switch (CursorMove_Update(syswk->app->cursorMove)) {
    case 0:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        ToggleMark(syswk, 0);
        break;
    case 1:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        ToggleMark(syswk, 1);
        break;
    case 2:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        ToggleMark(syswk, 2);
        break;
    case 3:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        ToggleMark(syswk, 3);
        break;
    case 4:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        ToggleMark(syswk, 4);
        break;
    case 5:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        ToggleMark(syswk, 5);
        break;
    case BOX2_MARKINGS_INPUT_CONFIRM: {
        u8 mark = syswk->app->markings;

        Box2Main_SetPokemonParam(syswk, syswk->pos, syswk->tray, PKM_PARAM_MARKINGS, mark);
        Box2Main_MarkingPutSub(syswk, mark);
        Box2Obj_UpdatePokemonIconPalette(syswk, syswk->tray, syswk->pos);
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_AnimMarkButton(syswk, 0, BOX2_SEQUENCE_MARKING_CLOSE);
    }
    case BOX2_MARKINGS_INPUT_CANCEL:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        return Box2Sequence_AnimMarkButton(syswk, 1, BOX2_SEQUENCE_MARKING_CLOSE);
    case CURSORMOVE_CANCEL:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        return Box2Sequence_AnimMarkButton(syswk, 1, BOX2_SEQUENCE_MARKING_CLOSE);
    case CURSORMOVE_CURSOR_MOVE:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        return Box2Sequence_RunRequestedVFunction(syswk, BOX2_SEQUENCE_MARKING_CURSOR_MOVE_END);
    case CURSORMOVE_CURSOR_ON:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        break;
    }
    return BOX2_SEQUENCE_MARKING_MAIN;
}

// Closes the markings
static int Box2Sequence_MarkingClose(Box2SystemWork *syswk) {
    switch (syswk->param->mode) {
    case BOX2_MODE_DEPOSIT:
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_DEPOSIT_PARTY, BOX2_DEPOSIT_PARTY_INPUT_MARKINGS);
        break;
    case BOX2_MODE_WITHDRAW:
        Box2Obj_ShowScrollArrows(syswk->app, TRUE);
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_WITHDRAW, BOX2_WITHDRAW_INPUT_MARKINGS);
        break;
    case BOX2_MODE_MOVE_POKEMON:
    default:
        if (syswk->pos < BOX2_PARTY_POSITION) {
            Box2Obj_ShowScrollArrows(syswk->app, TRUE);
            Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_ARRANGE_TRAY, BOX2_ARRANGE_TRAY_INPUT_MARKINGS);
        } else {
            Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_ARRANGE_PARTY, BOX2_ARRANGE_PARTY_INPUT_MARKINGS);
        }
        break;
    }
    Box2Obj_ShowCursor(syswk, FALSE);
    Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
    Box2Main_PutMessageFrame(syswk);
    if (syswk->pos < BOX2_PARTY_POSITION) {
        Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, FALSE);
    }
    Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_PARTY_AND_HELD, FALSE);
    Box2Frame_SlideMarkingOut(syswk->app->bgWindowFrame);
    GFL_SoundSEPlay(SEQ_SE_SYS_42);
    return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionMarkingFrameMove,
                                     Box2Sequence_Goto(syswk, BOX2_SEQUENCE_OPEN_MENU));
}

static int Box2Sequence_MarkingCursorMoveEnd(Box2SystemWork *syswk) {
    GFL_HeapFree(syswk->app->vfunk.work);
    return BOX2_SEQUENCE_MARKING_MAIN;
}

// Releasing: checks the Pokémon can be released
static int Box2Sequence_ReleaseCheck(Box2SystemWork *syswk) {
    BoxPkm *pkm;
    u16 species;
    u8 form;
    u32 msg;

    switch (syswk->app->subSequence) {
    case BOX2_RELEASE_CHECK_CLOSE_MENU:
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_CURSOR, FALSE);
        Box2Obj_SetToolButtons(syswk, BOX2_ACTOR_MENU_MODE, FALSE);
        Box2Frame_SlideMenuOut(syswk->app->bgWindowFrame);
        syswk->app->subSequence++;
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionFrameMove, BOX2_SEQUENCE_RELEASE_CHECK);
    case BOX2_RELEASE_CHECK_CHECK_ELIGIBILITY:
        if (syswk->pos >= BOX2_PARTY_POSITION) {
            u32 partyPosition;

            Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_PARTY_AND_HELD, TRUE);
            Box2Obj_SetIconBlend(syswk->app, syswk->pos, FALSE);
            partyPosition = syswk->pos - BOX2_PARTY_POSITION;
            if (Box2Main_BattlePokemonCheck(syswk, partyPosition) == FALSE) {
                GFL_SoundSEPlay(SEQ_SE_BEEP);
                Box2Bmp_PrintReleaseMessage(syswk, BOX2_RELEASE_MESSAGE_LAST_POKEMON, BOX2_WINDOW_MESSAGE);
                syswk->app->iconsDimmed = 1;
                syswk->nextSequence = BOX2_SEQUENCE_OPEN_MENU;
                return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_TRGWAIT);
            }
            if (PML_ItemIsMail(PokemonParty_GetParam(PokemonParty_GetPkm(syswk->param->party, partyPosition),
                                                     PKM_PARAM_ITEM, NULL)) == TRUE) {
                GFL_SoundSEPlay(SEQ_SE_BEEP);
                Box2Bmp_PrintPokemonMoveMessage(syswk, 0, BOX2_POKEMOVE_MESSAGE_REMOVE_MAIL, BOX2_WINDOW_MESSAGE);
                syswk->app->iconsDimmed = 1;
                syswk->nextSequence = BOX2_SEQUENCE_OPEN_MENU;
                return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_TRGWAIT);
            }
        } else {
            Box2Obj_ShowScrollArrows(syswk->app, FALSE);
            Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, TRUE);
            Box2Obj_SetIconBlend(syswk->app, syswk->pos, FALSE);
        }
        pkm = Box2Main_GetBoxPkm(syswk, syswk->tray, syswk->pos);
        species = PML_PkmGetParam(pkm, PKM_PARAM_SPECIES, NULL);
        form = PML_PkmGetParam(pkm, PKM_PARAM_FORM, NULL);
        msg = BOX2_RELEASE_MESSAGE_NONE;
        if (PML_PkmGetParam(pkm, PKM_PARAM_IS_EGG, NULL) != 0) {
            msg = BOX2_RELEASE_MESSAGE_EGG;
        } else if (isKyuremTransformed(species, form)) {
            msg = BOX2_RELEASE_MESSAGE_FUSED_KYUREM;
        }
        if (msg != BOX2_RELEASE_MESSAGE_NONE) {
            GFL_SoundSEPlay(SEQ_SE_BEEP);
            Box2Bmp_PrintReleaseMessage(syswk, msg, BOX2_WINDOW_MESSAGE);
            syswk->app->iconsDimmed = 1;
            syswk->nextSequence = BOX2_SEQUENCE_OPEN_MENU;
            return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_TRGWAIT);
        }
        Box2Bmp_PrintReleaseMessage(syswk, BOX2_RELEASE_MESSAGE_ASK, BOX2_WINDOW_MESSAGE);
        return Box2Sequence_Goto(syswk, Box2Sequence_OpenYesNumber(syswk, BOX2_YESNO_RELEASE));
    }
    return BOX2_SEQUENCE_RELEASE_CHECK;
}

// Releasing: checks the moves the Pokémon takes away
static int Box2Sequence_ReleaseCheckMoves(Box2SystemWork *syswk) {
    Box2Main_PokemonFreeMoveCheck(syswk);
    if (Box2PokemonFree_Shrink(syswk->app->subWork) == FALSE) {
        if (((Box2PokemonFreeWork *)syswk->app->subWork)->checkFlag != 0) {
            return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_RELEASE_MOVE_LOCKED);
        }
        Box2PokemonFree_End(syswk->app->subWork);
        Box2Main_PokemonFreeExit(syswk);
        return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_RELEASE_DO);
    }
    return BOX2_SEQUENCE_RELEASE_CHECK_MOVES;
}

// Releasing: says goodbye and removes the Pokémon
static int Box2Sequence_ReleaseDo(Box2SystemWork *syswk) {
    switch (syswk->app->subSequence) {
    case BOX2_RELEASE_POKEMON_PRINT_RELEASED:
        Box2Bmp_PrintReleaseMessage(syswk, BOX2_RELEASE_MESSAGE_RELEASED, BOX2_WINDOW_MESSAGE);
        syswk->nextSequence = BOX2_SEQUENCE_RELEASE_DO;
        syswk->app->subSequence++;
        return BOX2_SEQUENCE_TRGWAIT;
    case BOX2_RELEASE_POKEMON_PRINT_BYE:
        Box2Bmp_PrintReleaseMessage(syswk, BOX2_RELEASE_MESSAGE_BYE_BYE, BOX2_WINDOW_MESSAGE);
        syswk->nextSequence = BOX2_SEQUENCE_RELEASE_DO;
        syswk->app->subSequence++;
        return BOX2_SEQUENCE_TRGWAIT;
    case BOX2_RELEASE_POKEMON_CLEAR_POKEMON:
        Box2Main_ClearPokemonData(syswk, syswk->tray, syswk->pos);
        Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
        Box2Main_PutMessageFrame(syswk);
        Box2Main_PokemonInfoOff(syswk);
        if (syswk->pos < BOX2_PARTY_POSITION) {
            Box2Obj_MakeTrayIconChar(syswk, syswk->tray);
            Box2Obj_RefreshTrayIcon(syswk, syswk->tray);
            if (syswk->param->mode == BOX2_MODE_WITHDRAW) {
                syswk->nextSequence = BOX2_SEQUENCE_WITHDRAW_MAIN;
            } else {
                syswk->nextSequence = BOX2_SEQUENCE_ARRANGE_MAIN;
                Box2Frame_ShowPartyButton(syswk->app);
            }
            CursorMove_SetPosition(syswk->app->cursorMove, syswk->pos);
            Box2Ui_PlaceCursorActor(syswk, syswk->pos);
            Box2Obj_ShowCursor(syswk, TRUE);
            Box2Obj_ShowScrollArrows(syswk->app, TRUE);
            Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, FALSE);
            Box2Obj_SetToolButtons(syswk, BOX2_ACTOR_MENU_MODE, TRUE);
            syswk->pos = BOX2_GET_NONE;
            syswk->app->subSequence = BOX2_RELEASE_POKEMON_PRINT_RELEASED;
            return syswk->nextSequence;
        }
        AllocPokemonMoveWork(syswk);
        syswk->iconPositionMode = BOX2_ICON_POSITION_PARTY_LEFT;
        Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_PARTY_AND_HELD, FALSE);
        syswk->app->subSequence++;
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionPartyPokemonFreeSort, BOX2_SEQUENCE_RELEASE_DO);
    case BOX2_RELEASE_POKEMON_FINISH_PARTY_SORT:
        syswk->app->subSequence = BOX2_RELEASE_POKEMON_PRINT_RELEASED;
        FreePokemonMoveWork(syswk);
        Box2Main_PokemonInfoPut(syswk, syswk->pos);
        CursorMove_SetPosition(syswk->app->cursorMove, syswk->pos - BOX2_PARTY_POSITION);
        Box2Ui_PlaceCursorActor(syswk, syswk->pos - BOX2_PARTY_POSITION);
        Box2Obj_ShowCursor(syswk, TRUE);
        syswk->pos = BOX2_GET_NONE;
        if (syswk->param->mode == BOX2_MODE_DEPOSIT) {
            return BOX2_SEQUENCE_DEPOSIT_PARTY_MAIN;
        }
        Box2Obj_SetToolButtons(syswk, BOX2_ACTOR_MENU_MODE, TRUE);
        Box2Frame_ShowBoxListButton(syswk->app);
        return BOX2_SEQUENCE_ARRANGE_PARTY_MAIN;
    }
    return BOX2_SEQUENCE_RELEASE_DO;
}

// Releasing: says the Pokémon's move can't be lost, and puts it back
static int Box2Sequence_ReleaseMoveLocked(Box2SystemWork *syswk) {
    switch (syswk->app->subSequence) {
    case BOX2_RELEASE_BLOCKED_RESTORE_SIZE:
        if (Box2PokemonFree_Grow(syswk->app->subWork) == FALSE) {
            Box2PokemonFree_ResetActor(syswk->app->subWork);
            Box2Main_PokemonFreeExit(syswk);
            Box2Obj_PutPokemonOutline(syswk);
            Box2Bmp_PrintReleaseMessage(syswk, BOX2_RELEASE_MESSAGE_CAME_BACK, BOX2_WINDOW_MESSAGE);
            syswk->nextSequence = BOX2_SEQUENCE_RELEASE_MOVE_LOCKED;
            syswk->app->subSequence++;
            return BOX2_SEQUENCE_TRGWAIT;
        }
        break;
    case BOX2_RELEASE_BLOCKED_EXPLAIN_BLOCK:
        Box2Bmp_PrintReleaseMessage(syswk, BOX2_RELEASE_MESSAGE_WORRIED, BOX2_WINDOW_MESSAGE);
        syswk->nextSequence = BOX2_SEQUENCE_RELEASE_MOVE_LOCKED;
        syswk->app->subSequence++;
        return BOX2_SEQUENCE_TRGWAIT;
    case BOX2_RELEASE_BLOCKED_RETURN_TO_MENU:
        syswk->app->subSequence = BOX2_RELEASE_BLOCKED_RESTORE_SIZE;
        return Box2Sequence_NoRelease(syswk);
    }
    return BOX2_SEQUENCE_RELEASE_MOVE_LOCKED;
}

// Opens the box menu
static int Box2Sequence_BoxMenuOpen(Box2SystemWork *syswk) {
    switch (syswk->app->subSequence) {
    case BOX2_OPEN_BOX_MENU_CLOSE_OLD_MENU:
        syswk->app->subSequence++;
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_CURSOR, FALSE);
        Box2Obj_SetToolButtons(syswk, BOX2_ACTOR_MENU_MODE, FALSE);
        Box2Obj_ShowScrollArrows(syswk->app, FALSE);
        if (Box2Frame_IsMenuOnScreen(syswk->app->bgWindowFrame) == TRUE) {
            if (Box2Obj_IsVisible(syswk->app, BOX2_ACTOR_ITEM_ICON) == TRUE) {
                Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_ITEM_ICON, FALSE);
            }
            Box2Obj_ShowPokemonOutline(syswk, FALSE);
            Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
            Box2Main_PutMessageFrame(syswk);
            Box2Frame_SlideMenuOut(syswk->app->bgWindowFrame);
            return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionFrameMove, BOX2_SEQUENCE_BOX_MENU_OPEN);
        }
        if (Box2Frame_IsBoxListIn(syswk->app->bgWindowFrame) == TRUE) {
            Box2Obj_ShowBoxNameFrame(syswk, 0, FALSE);
            Box2Frame_HidePartyButton(syswk->app);
            return Box2Sequence_MovePartyFrameTo(syswk, BOX2_SEQUENCE_BOX_MENU_OPEN);
        }
        if (Box2Frame_IsPartyAtRight(syswk->app->bgWindowFrame) == TRUE) {
            Box2Frame_HideBoxListButton(syswk->app);
            Box2Frame_SlidePartyDown(syswk->app->bgWindowFrame);
            return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionPartyFrameMove, BOX2_SEQUENCE_BOX_MENU_OPEN);
        }
        Box2Frame_HidePartyButton(syswk->app);
    case BOX2_OPEN_BOX_MENU_OPEN_MENU:
        Box2Bmp_OpenMenu(syswk, sBoxMenu, 4);
        Box2Frame_SlideMenuIn(syswk->app->bgWindowFrame);
        syswk->app->subSequence++;
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionFrameMove, BOX2_SEQUENCE_BOX_MENU_OPEN);
    case BOX2_OPEN_BOX_MENU_READY:
        syswk->app->subSequence = BOX2_OPEN_BOX_MENU_CLOSE_OLD_MENU;
        Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, TRUE);
        Box2Bmp_PrintPrompt(syswk, BOX2_PROMPT_WHAT_TO_DO, BOX2_WINDOW_MESSAGE);
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_BOX_MENU, BOX2_BOX_MENU_INPUT_SWITCH_BOX);
        syswk->moveMode = BOX2_MOVE_MODE_MENU;
        Box2Obj_SetCursorAnim(syswk, BOX2_CURSOR_ANIM_READY);
        return BOX2_SEQUENCE_BOX_MENU_MAIN;
    }
    return BOX2_SEQUENCE_BOX_MENU_OPEN;
}

// The box menu: picks a choice
static int Box2Sequence_BoxMenuMain(Box2SystemWork *syswk) {
    switch (CursorMove_Update(syswk->app->cursorMove)) {
    case BOX2_BOX_MENU_INPUT_SWITCH_BOX:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_THIRD,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_BOX_JUMP_OPEN));
    case BOX2_BOX_MENU_INPUT_WALLPAPER:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        syswk->app->wallpaperTheme = BOX2_WALLPAPER_THEME_MENU;
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_FOURTH,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_WALLPAPER_MENU_OPEN));
    case BOX2_BOX_MENU_INPUT_NAME:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_FIFTH, BOX2_SEQUENCE_CALL_NAME_INPUT);
    case BOX2_BOX_MENU_INPUT_CANCEL:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_LAST,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_BOX_MENU_CLOSE));
    case CURSORMOVE_CANCEL:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_LAST,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_BOX_MENU_CLOSE));
    case CURSORMOVE_CURSOR_MOVE:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        return Box2Sequence_RunRequestedVFunction(syswk,
                                                  Box2Sequence_PokemonMoveEndTo(syswk, BOX2_SEQUENCE_BOX_MENU_MAIN));
    }
    return BOX2_SEQUENCE_BOX_MENU_MAIN;
}

// Closes the box menu
static int Box2Sequence_BoxMenuClose(Box2SystemWork *syswk) {
    switch (syswk->app->subSequence) {
    case BOX2_CLOSE_BOX_MENU_CLOSE_MENU:
        Box2Obj_ShowCursor(syswk, FALSE);
        Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
        Box2Main_PutMessageFrame(syswk);
        if (syswk->param->mode == BOX2_MODE_MOVE_POKEMON || syswk->param->mode == BOX2_MODE_BATTLE_BOX) {
            Box2Obj_SetButtons(syswk, BOX2_BUTTON_ENABLED, BOX2_BUTTON_ENABLED, BOX2_BUTTON_HIDDEN,
                               BOX2_BUTTON_ENABLED);
        } else {
            Box2Obj_SetButtons(syswk, BOX2_BUTTON_ENABLED, BOX2_BUTTON_ENABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN);
        }
        Box2Frame_SlideMenuOut(syswk->app->bgWindowFrame);
        syswk->app->subSequence++;
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionFrameMove, BOX2_SEQUENCE_BOX_MENU_CLOSE);
    case BOX2_CLOSE_BOX_MENU_RESTORE_CURSOR:
        syswk->app->subSequence = BOX2_CLOSE_BOX_MENU_CLOSE_MENU;
        Box2Obj_ShowScrollArrows(syswk->app, TRUE);
        Box2Obj_SetToolButtons(syswk, BOX2_ACTOR_MENU_MODE, TRUE);
        if (syswk->param->mode == BOX2_MODE_MOVE_POKEMON) {
            Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, FALSE);
            Box2Frame_ShowPartyButton(syswk->app);
            Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_ARRANGE_TRAY, BOX2_PARTY_POSITION);
            return BOX2_SEQUENCE_ARRANGE_MAIN;
        }
        if (syswk->param->mode == BOX2_MODE_WITHDRAW) {
            Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, FALSE);
            Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_WITHDRAW, BOX2_PARTY_POSITION);
            return BOX2_SEQUENCE_WITHDRAW_MAIN;
        }
        if (syswk->param->mode == BOX2_MODE_MOVE_ITEMS) {
            Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY | BOX2_ICON_CHECK_ELIGIBILITY, TRUE);
            Box2Frame_ShowPartyButton(syswk->app);
            Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_ITEM_TRAY, BOX2_PARTY_POSITION);
            return BOX2_SEQUENCE_ITEM_MAIN;
        }
        if (syswk->param->mode == BOX2_MODE_BATTLE_BOX) {
            Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, FALSE);
            Box2Frame_ShowPartyButton(syswk->app);
            Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_BATTLE_BOX_TRAY, BOX2_PARTY_POSITION);
            return BOX2_SEQUENCE_ARRANGE_BOX_MAIN;
        }
    }
    return BOX2_SEQUENCE_BOX_MENU_CLOSE;
}

// Opens the box jump
static int Box2Sequence_BoxJumpOpen(Box2SystemWork *syswk) {
    switch (syswk->app->subSequence) {
    case BOX2_OPEN_BOX_JUMP_CLOSE_MENU:
        syswk->app->boxJumpOpen = 1;
        Box2Obj_ShowCursor(syswk, FALSE);
        Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
        Box2Main_PutMessageFrame(syswk);
        Box2Frame_SlideMenuOut(syswk->app->bgWindowFrame);
        syswk->app->subSequence++;
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionFrameMove, BOX2_SEQUENCE_BOX_JUMP_OPEN);
    case BOX2_OPEN_BOX_JUMP_OPEN_BOX_LIST:
        if (Box2Frame_IsBoxListIn(syswk->app->bgWindowFrame) == FALSE) {
            syswk->trayScroll = syswk->tray;
        }
        syswk->app->subSequence++;
        GFL_SoundSEPlay(SEQ_SE_SYS_42);
        return Box2Sequence_MovePartyFrame(syswk, BOX2_SEQUENCE_BOX_JUMP_OPEN);
    case BOX2_OPEN_BOX_JUMP_READY:
        syswk->app->subSequence = BOX2_OPEN_BOX_JUMP_CLOSE_MENU;
        Box2Obj_ShowBoxNameFrame(syswk, 0, TRUE);
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_BOX_JUMP, BOX2_BOX_JUMP_INPUT_BOX_ROW_FIRST);
        syswk->app->oldCurPosition = 1;
        Box2Bmp_PrintPrompt(syswk, BOX2_PROMPT_JUMP_TO_BOX, BOX2_WINDOW_MESSAGE_TALL_NARROW);
        Box2Obj_SetButtons(syswk, BOX2_BUTTON_ENABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN);
        return BOX2_SEQUENCE_BOX_JUMP_MAIN;
    }
    return BOX2_SEQUENCE_BOX_JUMP_OPEN;
}

// The box jump: picks a box in the list
static int Box2Sequence_BoxJumpMain(Box2SystemWork *syswk) {
    u32 x, y;
    u32 res;

    if (Box2Ui_GetBoxListScrollTouch(&x, &y) == TRUE) {
        syswk->app->tpy = y;
        syswk->nextSequence = BOX2_SEQUENCE_BOX_JUMP_MAIN;
        AllocBoxListDragWork(syswk);
        CursorMove_SetCursorVisible(syswk->app->cursorMove, FALSE);
        return BOX2_SEQUENCE_BOX_LIST_SCROLL_TOUCH;
    }

    res = CursorMove_Update(syswk->app->cursorMove);
    switch (res) {
    case BOX2_BOX_JUMP_INPUT_SCROLL_UP:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        Box2Main_StartBoxListScroll(syswk, -1);
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionBoxJumpScrollPrevious, BOX2_SEQUENCE_BOX_JUMP_MAIN);
    case BOX2_BOX_JUMP_INPUT_SCROLL_DOWN:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        Box2Main_StartBoxListScroll(syswk, 1);
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionBoxJumpScrollNext, BOX2_SEQUENCE_BOX_JUMP_MAIN);
    case BOX2_BOX_JUMP_INPUT_BOX_ROW_FIRST:
    case BOX2_BOX_JUMP_INPUT_BOX_ROW_SECOND:
    case BOX2_BOX_JUMP_INPUT_BOX_ROW_THIRD:
    case BOX2_BOX_JUMP_INPUT_BOX_ROW_LAST:
        syswk->app->pickedTray = syswk->trayScroll + res - 1;
        if (syswk->app->pickedTray >= syswk->trayMax) {
            syswk->app->pickedTray -= syswk->trayMax;
        }
        if (syswk->app->pickedTray != syswk->tray) {
            Box2Obj_ShowBoxNameFrame(syswk, 0, FALSE);
            return Box2Sequence_ScrollToPickedBox(syswk, BOX2_SEQUENCE_BOX_JUMP_RETURN);
        }
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        Box2Obj_ShowBoxNameFrame(syswk, res - 1, TRUE);
        break;
    case BOX2_BOX_JUMP_INPUT_BACK:
    case CURSORMOVE_CANCEL:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        return Box2Sequence_AnimActorButton(syswk, BOX2_ACTOR_BACK_BUTTON, 9,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_BOX_JUMP_CLOSE));
    case CURSORMOVE_CURSOR_MOVE:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        return Box2Sequence_RunRequestedVFunction(syswk,
                                                  Box2Sequence_PokemonMoveEndTo(syswk, BOX2_SEQUENCE_BOX_JUMP_MAIN));
    case CURSORMOVE_SCROLL_U:
        if (CursorMove_GetPosition(syswk->app->cursorMove) == BOX2_BOX_JUMP_INPUT_BOX_ROW_FIRST) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            Box2Main_StartBoxListScroll(syswk, -1);
            return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionBoxJumpScrollPrevious,
                                             BOX2_SEQUENCE_BOX_JUMP_MAIN);
        }
        break;
    case CURSORMOVE_SCROLL_D:
        if (CursorMove_GetPosition(syswk->app->cursorMove) == BOX2_BOX_JUMP_INPUT_BOX_ROW_LAST) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            Box2Main_StartBoxListScroll(syswk, 1);
            return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionBoxJumpScrollNext, BOX2_SEQUENCE_BOX_JUMP_MAIN);
        }
        break;
    }
    return BOX2_SEQUENCE_BOX_JUMP_MAIN;
}

// Closes the box jump
static int Box2Sequence_BoxJumpClose(Box2SystemWork *syswk) {
    switch (syswk->app->subSequence) {
    case BOX2_CLOSE_BOX_JUMP_CLOSE_BOX_LIST:
        syswk->app->boxJumpOpen = 0;
        Box2Obj_ShowCursor(syswk, FALSE);
        Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE_TALL_NARROW);
        Box2Main_PutMessageFrame(syswk);
        Box2Obj_ShowBoxNameFrame(syswk, 0, FALSE);
        GFL_SoundSEPlay(SEQ_SE_SYS_42);
        syswk->app->subSequence++;
        return Box2Sequence_MovePartyFrameTo(syswk, BOX2_SEQUENCE_BOX_JUMP_CLOSE);
    case BOX2_CLOSE_BOX_JUMP_RESTORE_CURSOR:
        syswk->app->subSequence = BOX2_CLOSE_BOX_JUMP_CLOSE_BOX_LIST;
        Box2Obj_ShowScrollArrows(syswk->app, TRUE);
        if (syswk->param->mode == BOX2_MODE_MOVE_POKEMON || syswk->param->mode == BOX2_MODE_BATTLE_BOX) {
            Box2Obj_SetButtons(syswk, BOX2_BUTTON_ENABLED, BOX2_BUTTON_ENABLED, BOX2_BUTTON_HIDDEN,
                               BOX2_BUTTON_ENABLED);
        } else {
            Box2Obj_SetButtons(syswk, BOX2_BUTTON_ENABLED, BOX2_BUTTON_ENABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN);
        }
        Box2Obj_SetToolButtons(syswk, BOX2_ACTOR_MENU_MODE, TRUE);
        if (syswk->param->mode == BOX2_MODE_MOVE_POKEMON) {
            Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, FALSE);
            Box2Frame_ShowPartyButton(syswk->app);
            Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_ARRANGE_TRAY, BOX2_PARTY_POSITION);
            return BOX2_SEQUENCE_ARRANGE_MAIN;
        }
        if (syswk->param->mode == BOX2_MODE_WITHDRAW) {
            Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, FALSE);
            Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_WITHDRAW, BOX2_PARTY_POSITION);
            return BOX2_SEQUENCE_WITHDRAW_MAIN;
        }
        if (syswk->param->mode == BOX2_MODE_MOVE_ITEMS) {
            Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY | BOX2_ICON_CHECK_ELIGIBILITY, TRUE);
            Box2Frame_ShowPartyButton(syswk->app);
            Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_ITEM_TRAY, BOX2_PARTY_POSITION);
            return BOX2_SEQUENCE_ITEM_MAIN;
        }
        if (syswk->param->mode == BOX2_MODE_BATTLE_BOX) {
            Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, FALSE);
            Box2Frame_ShowPartyButton(syswk->app);
            Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_BATTLE_BOX_TRAY, BOX2_PARTY_POSITION);
            return BOX2_SEQUENCE_ARRANGE_BOX_MAIN;
        }
    }
    return BOX2_SEQUENCE_BOX_JUMP_CLOSE;
}

// The box jump: back from showing a box
static int Box2Sequence_BoxJumpReturn(Box2SystemWork *syswk) {
    Box2Obj_ShowBoxNameFrame(syswk, CursorMove_GetPosition(syswk->app->cursorMove) - 1, TRUE);
    return BOX2_SEQUENCE_BOX_JUMP_MAIN;
}

// Opens a wallpaper menu: the themes, or a theme's wallpapers
static int Box2Sequence_WallpaperMenuOpen(Box2SystemWork *syswk) {
    u32 all;

    switch (syswk->app->subSequence) {
    case BOX2_OPEN_WALLPAPER_MENU_CLOSE_OLD_MENU:
        Box2Obj_ShowCursor(syswk, FALSE);
        Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
        Box2Main_PutMessageFrame(syswk);
        Box2Frame_SlideMenuOut(syswk->app->bgWindowFrame);
        syswk->app->subSequence++;
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionFrameMove, BOX2_SEQUENCE_WALLPAPER_MENU_OPEN);
    case BOX2_OPEN_WALLPAPER_MENU_OPEN_MENU:
        if (syswk->app->wallpaperTheme == BOX2_WALLPAPER_THEME_MENU) {
            if (BoxSaveAccessor_CheckFlags(syswk->param->boxes, BOX2_WALLPAPER_UNLOCK_SPECIAL_1) == TRUE) {
                Box2Bmp_OpenMenu(syswk, sThemeMenuSpecial, 6);
            } else {
                Box2Bmp_OpenMenu(syswk, sThemeMenu, 5);
            }
        } else if (syswk->app->wallpaperTheme == BOX2_WALLPAPER_SCENERY_1) {
            Box2Bmp_OpenMenu(syswk, sScenery1Menu, 5);
        } else if (syswk->app->wallpaperTheme == BOX2_WALLPAPER_SCENERY_2) {
            Box2Bmp_OpenMenu(syswk, sScenery2Menu, 5);
        } else if (syswk->app->wallpaperTheme == BOX2_WALLPAPER_SCENERY_3) {
            Box2Bmp_OpenMenu(syswk, sScenery3Menu, 5);
        } else if (syswk->app->wallpaperTheme == BOX2_WALLPAPER_MISC) {
            Box2Bmp_OpenMenu(syswk, sMiscMenu, 5);
        } else if (syswk->app->wallpaperTheme == BOX2_WALLPAPER_SPECIAL_1) {
            if (BoxSaveAccessor_CheckFlags(syswk->param->boxes, BOX2_WALLPAPER_UNLOCK_SPECIAL_2) == TRUE) {
                Box2Bmp_OpenMenu(syswk, sSpecialMenuNext, 6);
            } else {
                Box2Bmp_OpenMenu(syswk, sSpecialMenu, 5);
            }
        } else if (syswk->app->wallpaperTheme == BOX2_WALLPAPER_SPECIAL_2) {
            Box2Bmp_OpenMenu(syswk, sSpecialMenu2, 6);
        }
        Box2Frame_SlideMenuIn(syswk->app->bgWindowFrame);
        syswk->app->subSequence++;
        return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionFrameMove, BOX2_SEQUENCE_WALLPAPER_MENU_OPEN);
    case BOX2_OPEN_WALLPAPER_MENU_READY:
        syswk->app->subSequence = BOX2_OPEN_WALLPAPER_MENU_CLOSE_OLD_MENU;
        if (syswk->app->wallpaperTheme == BOX2_WALLPAPER_THEME_MENU) {
            Box2Bmp_PrintPrompt(syswk, BOX2_PROMPT_THEME, BOX2_WINDOW_MESSAGE);
        } else {
            Box2Bmp_PrintPrompt(syswk, BOX2_PROMPT_WALLPAPER, BOX2_WINDOW_MESSAGE);
        }
        all = FALSE;
        if (syswk->app->wallpaperTheme == BOX2_WALLPAPER_THEME_MENU) {
            if (BoxSaveAccessor_CheckFlags(syswk->param->boxes, BOX2_WALLPAPER_UNLOCK_SPECIAL_1) == FALSE) {
                all = TRUE;
            }
        } else if (syswk->app->wallpaperTheme == BOX2_WALLPAPER_SPECIAL_1) {
            if (BoxSaveAccessor_CheckFlags(syswk->param->boxes, BOX2_WALLPAPER_UNLOCK_SPECIAL_2) == FALSE) {
                all = TRUE;
            }
        } else if (syswk->app->wallpaperTheme != BOX2_WALLPAPER_SPECIAL_2) {
            all = TRUE;
        }
        if (all == TRUE) {
            Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_WALLPAPER_MENU, 1);
            CursorMove_DisablePosition(syswk->app->cursorMove, 0);
        } else {
            Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_WALLPAPER_MENU, 0);
        }
        return BOX2_SEQUENCE_WALLPAPER_MENU_MAIN;
    }
    return BOX2_SEQUENCE_WALLPAPER_MENU_OPEN;
}

// The wallpaper menu: picks a theme or a wallpaper
static int Box2Sequence_WallpaperMenuMain(Box2SystemWork *syswk) {
    switch (CursorMove_Update(syswk->app->cursorMove)) {
    case 0:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        if (syswk->app->wallpaperTheme == BOX2_WALLPAPER_THEME_MENU) {
            syswk->app->wallpaperTheme = BOX2_WALLPAPER_SPECIAL_1;
            return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_FIRST,
                                                Box2Sequence_Goto(syswk, BOX2_SEQUENCE_WALLPAPER_MENU_OPEN));
        }
        return Box2Sequence_PickWallpaper(syswk, 0);
    case 1:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        if (syswk->app->wallpaperTheme == BOX2_WALLPAPER_THEME_MENU) {
            syswk->app->wallpaperTheme = BOX2_WALLPAPER_SCENERY_1;
            return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_SECOND,
                                                Box2Sequence_Goto(syswk, BOX2_SEQUENCE_WALLPAPER_MENU_OPEN));
        }
        return Box2Sequence_PickWallpaper(syswk, 1);
    case 2:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        if (syswk->app->wallpaperTheme == BOX2_WALLPAPER_THEME_MENU) {
            syswk->app->wallpaperTheme = BOX2_WALLPAPER_SCENERY_2;
            return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_THIRD,
                                                Box2Sequence_Goto(syswk, BOX2_SEQUENCE_WALLPAPER_MENU_OPEN));
        }
        return Box2Sequence_PickWallpaper(syswk, 2);
    case 3:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        if (syswk->app->wallpaperTheme == BOX2_WALLPAPER_THEME_MENU) {
            syswk->app->wallpaperTheme = BOX2_WALLPAPER_SCENERY_3;
            return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_FOURTH,
                                                Box2Sequence_Goto(syswk, BOX2_SEQUENCE_WALLPAPER_MENU_OPEN));
        }
        return Box2Sequence_PickWallpaper(syswk, 3);
    case 4:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        if (syswk->app->wallpaperTheme == BOX2_WALLPAPER_THEME_MENU) {
            syswk->app->wallpaperTheme = BOX2_WALLPAPER_MISC;
            return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_FIFTH,
                                                Box2Sequence_Goto(syswk, BOX2_SEQUENCE_WALLPAPER_MENU_OPEN));
        }
        if (syswk->app->wallpaperTheme == BOX2_WALLPAPER_SPECIAL_1 &&
            BoxSaveAccessor_CheckFlags(syswk->param->boxes, BOX2_WALLPAPER_UNLOCK_SPECIAL_2) == TRUE) {
            syswk->app->wallpaperTheme = BOX2_WALLPAPER_SPECIAL_2;
            return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_FIFTH,
                                                Box2Sequence_Goto(syswk, BOX2_SEQUENCE_WALLPAPER_MENU_OPEN));
        }
        if (syswk->app->wallpaperTheme == BOX2_WALLPAPER_SPECIAL_2) {
            syswk->app->wallpaperTheme = BOX2_WALLPAPER_SPECIAL_1;
            return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_FIFTH,
                                                Box2Sequence_Goto(syswk, BOX2_SEQUENCE_WALLPAPER_MENU_OPEN));
        }
        return Box2Sequence_PickWallpaper(syswk, 4);
    case BOX2_WALLPAPER_MENU_INPUT_BACK:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        if (syswk->app->wallpaperTheme == BOX2_WALLPAPER_THEME_MENU) {
            return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_LAST,
                                                Box2Sequence_Goto(syswk, BOX2_SEQUENCE_BOX_MENU_CLOSE));
        }
        syswk->app->wallpaperTheme = BOX2_WALLPAPER_THEME_MENU;
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_LAST,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_WALLPAPER_MENU_OPEN));
    case CURSORMOVE_CANCEL:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        if (syswk->app->wallpaperTheme == BOX2_WALLPAPER_THEME_MENU) {
            return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_LAST,
                                                Box2Sequence_Goto(syswk, BOX2_SEQUENCE_BOX_MENU_CLOSE));
        }
        syswk->app->wallpaperTheme = BOX2_WALLPAPER_THEME_MENU;
        return Box2Sequence_AnimFrameButton(syswk, BOX2_FRAME_MENU_LAST,
                                            Box2Sequence_Goto(syswk, BOX2_SEQUENCE_WALLPAPER_MENU_OPEN));
    case CURSORMOVE_CURSOR_MOVE:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        return Box2Sequence_RunRequestedVFunction(
            syswk, Box2Sequence_PokemonMoveEndTo(syswk, BOX2_SEQUENCE_WALLPAPER_MENU_MAIN));
    }
    return BOX2_SEQUENCE_WALLPAPER_MENU_MAIN;
}

// Changes the box's wallpaper behind a fade to white
static int Box2Sequence_WallpaperChange(Box2SystemWork *syswk) {
    switch (syswk->app->subSequence) {
    case BOX2_CHANGE_WALLPAPER_FADE_OUT:
        Box2Obj_ShowCursor(syswk, FALSE);
        PaletteFade_LoadFromVRAM(syswk->app->paletteFade, 0, 0, 0x200);
        PaletteFade_StartFade(syswk->app->paletteFade, 1, 0xc000, 0, 0, 16, 0x7fff, GFL_VBlankGetTCBManager());
        syswk->nextSequence = BOX2_SEQUENCE_WALLPAPER_CHANGE;
        syswk->app->subSequence++;
        return BOX2_SEQUENCE_PALETTE_FADE;
    case BOX2_CHANGE_WALLPAPER_APPLY_WALLPAPER:
        Box2Main_WallPaperChange(syswk, syswk->app->wallpaperPosition);
        BoxSaveAccessor_SetWallpaper(syswk->param->boxes, syswk->tray, syswk->app->wallpaperPosition);
        Box2Obj_MakeTrayIconChar(syswk, syswk->tray);
        syswk->app->subSequence++;
        break;
    case BOX2_CHANGE_WALLPAPER_FADE_IN:
        PaletteFade_StartFade(syswk->app->paletteFade, 1, 0xc000, 0, 16, 0, 0x7fff, GFL_VBlankGetTCBManager());
        syswk->nextSequence = BOX2_SEQUENCE_WALLPAPER_CHANGE;
        syswk->app->subSequence++;
        return BOX2_SEQUENCE_PALETTE_FADE;
    case BOX2_CHANGE_WALLPAPER_READY:
        Box2Obj_ShowCursor(syswk, TRUE);
        syswk->app->subSequence = BOX2_CHANGE_WALLPAPER_FADE_OUT;
        return BOX2_SEQUENCE_WALLPAPER_MENU_MAIN;
    }
    return BOX2_SEQUENCE_WALLPAPER_CHANGE;
}

static int Box2Sequence_CallNameInput(Box2SystemWork *syswk) {
    return Box2Sequence_WipeOutCallSubProc(syswk, BOX2_SUBPROC_BOX_NAME);
}

// Opens the box's name entry
static int Box2Sequence_AskContinue(Box2SystemWork *syswk) {
    Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_CURSOR, FALSE);
    Box2Obj_SetToolButtons(syswk, BOX2_ACTOR_MENU_MODE, FALSE);
    Box2Bmp_PrintContinue(syswk, BOX2_WINDOW_MESSAGE);
    DimActorsForContinuePrompt(syswk);
    return Box2Sequence_OpenYesNumber(syswk, BOX2_YESNO_CONTINUE);
}

// Goes to another sequence from its first step
static int Box2Sequence_Goto(Box2SystemWork *syswk, int seq) {
    syswk->app->subSequence = 0;
    return seq;
}

// Wipes out, then goes to nextSequence
int Box2Sequence_WipeOut(Box2SystemWork *syswk, int nextSequence) {
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_BLACK, 6, 1, HEAPID_BOX2_APP);
    syswk->app->wipeSequence = nextSequence;
    return BOX2_SEQUENCE_WIPE;
}

// Wipes in, then goes to nextSequence
static int Box2Sequence_WipeIn(Box2SystemWork *syswk, int nextSequence) {
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_BLACK, 6, 1, HEAPID_BOX2_APP);
    syswk->app->wipeSequence = nextSequence;
    return BOX2_SEQUENCE_WIPE;
}

// Runs a function each frame until it ends, then goes to nextSequence
int Box2Sequence_RunVFunction(Box2SystemWork *syswk, Box2VFunction func, int nextSequence) {
    syswk->app->vfuncNextSequence = nextSequence;
    Box2Main_VFunctionSet(syswk->app, func);
    return BOX2_SEQUENCE_VFUNC;
}

// Runs the requested function each frame until it ends, then goes to nextSequence
static int Box2Sequence_RunRequestedVFunction(Box2SystemWork *syswk, int nextSequence) {
    syswk->app->vfuncNextSequence = nextSequence;
    Box2Main_VFunctionRequestSet(syswk->app);
    return BOX2_SEQUENCE_VFUNC;
}

static int Box2Sequence_PokemonMoveEndTo(Box2SystemWork *syswk, int seq) {
    syswk->nextSequence = seq;
    return BOX2_SEQUENCE_POKEMON_MOVE_END;
}

// Opens a yes/no question
static int Box2Sequence_OpenYesNumber(Box2SystemWork *syswk, u32 type) {
    syswk->app->ynID = type;
    if (type == BOX2_YESNO_RELEASE) {
        Box2Main_OpenYesNumber(syswk, 1);
    } else {
        Box2Main_OpenYesNumber(syswk, 0);
    }
    setKeypressFramecounts(syswk->app->keyRepeatWait, syswk->app->keyRepeatStart);
    return BOX2_SEQUENCE_YESNO;
}

// Takes the Pokémon's held item into the bag
static int Box2Sequence_YesTakeItem(Box2SystemWork *syswk) {
    u32 item = Box2Main_GetPokemonParam(syswk, syswk->pos, syswk->tray, PKM_PARAM_ITEM, NULL);

    if (BagSave_AddItem(syswk->param->bag, item, 1, HEAPID_BOX2_APP) == TRUE) {
        BoxPkm *pkm = Box2Main_GetBoxPkm(syswk, syswk->tray, syswk->pos);

        Box2Bmp_PrintTookItem(syswk, item, BOX2_WINDOW_MESSAGE);
        Box2Main_SetPokemonParam(syswk, syswk->pos, syswk->tray, PKM_PARAM_ITEM, 0);
        if (Box2Main_PokemonItemFormChange(syswk, pkm) == TRUE) {
            Box2Main_RecalcPartyStats(syswk, syswk->pos);
            Box2Obj_SetTrayPokemonIcon(syswk, syswk->tray, syswk->pos, syswk->app->pokemonIconId[syswk->pos]);
        }
        Box2Main_PokemonInfoRewrite(syswk, syswk->pos);
        Box2Obj_UpdatePokemonIconPalette(syswk, syswk->tray, syswk->pos);
    } else {
        GFL_SoundSEPlay(SEQ_SE_BEEP);
        Box2Bmp_PrintBagFull(syswk, BOX2_WINDOW_MESSAGE);
    }
    if (GCTX_HIDIsUsingTouch() == TRUE) {
        CursorMove_SetCursorVisible(syswk->app->cursorMove, FALSE);
    } else {
        CursorMove_SetCursorVisible(syswk->app->cursorMove, TRUE);
        Box2Obj_ShowCursor(syswk, FALSE);
    }
    syswk->nextSequence = BOX2_SEQUENCE_OPEN_MENU;
    return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_TRGWAIT);
}

// Releasing: starts the release
static int Box2Sequence_YesRelease(Box2SystemWork *syswk) {
    Box2Obj_ShowPokemonOutline(syswk, FALSE);
    Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
    Box2Main_PutMessageFrame(syswk);
    Box2Main_PokemonFreeCreate(syswk);
    Box2PokemonFree_Start(syswk->app->subWork);
    if (GCTX_HIDIsUsingTouch() == TRUE) {
        CursorMove_SetCursorVisible(syswk->app->cursorMove, FALSE);
    } else {
        CursorMove_SetCursorVisible(syswk->app->cursorMove, TRUE);
        Box2Obj_ShowCursor(syswk, FALSE);
    }
    return BOX2_SEQUENCE_RELEASE_CHECK_MOVES;
}

// Releasing: the release was cancelled
static int Box2Sequence_NoRelease(Box2SystemWork *syswk) {
    Box2Obj_ShowPokemonOutline(syswk, TRUE);
    Box2Bmp_ClearMessageWindowNow(syswk->app, BOX2_WINDOW_MESSAGE);
    Box2Main_PutMessageFrame(syswk);
    if (syswk->pos < BOX2_PARTY_POSITION) {
        Box2Obj_ShowScrollArrows(syswk->app, TRUE);
        Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, FALSE);
    } else {
        Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_PARTY_AND_HELD, FALSE);
    }
    if (GCTX_HIDIsUsingTouch() == TRUE) {
        CursorMove_SetCursorVisible(syswk->app->cursorMove, FALSE);
    } else {
        CursorMove_SetCursorVisible(syswk->app->cursorMove, TRUE);
        Box2Obj_ShowCursor(syswk, FALSE);
    }
    return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionFrameMove,
                                     Box2Sequence_Goto(syswk, BOX2_SEQUENCE_OPEN_MENU));
}

// The item arrangement: puts the held item in the bag
static int Box2Sequence_YesItemToBag(Box2SystemWork *syswk) {
    if (GCTX_HIDIsUsingTouch() == TRUE) {
        CursorMove_SetCursorVisible(syswk->app->cursorMove, FALSE);
    } else {
        CursorMove_SetCursorVisible(syswk->app->cursorMove, TRUE);
        Box2Obj_ShowCursor(syswk, FALSE);
    }
    if (BagSave_AddItem(syswk->param->bag, syswk->app->getItem, 1, HEAPID_BOX2_APP) == TRUE) {
        BoxPkm *pkm = Box2Main_GetBoxPkm(syswk, syswk->tray, syswk->pos);

        Box2Main_SetPokemonParam(syswk, syswk->pos, syswk->tray, PKM_PARAM_ITEM, 0);
        if (Box2Main_PokemonItemFormChange(syswk, pkm) == TRUE) {
            Box2Main_RecalcPartyStats(syswk, syswk->pos);
            Box2Obj_SetTrayPokemonIcon(syswk, syswk->tray, syswk->pos, syswk->app->pokemonIconId[syswk->pos]);
        }
        Box2Main_PokemonInfoPut(syswk, syswk->pos);
        Box2Obj_ShowPokemonOutline(syswk, FALSE);
        Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
        Box2Main_PutMessageFrame(syswk);
        Box2Frame_ShowPartyButton(syswk->app);
        Box2Obj_SetItemIconAffine(syswk->app, TRUE);
        Box2Obj_SetAnim(syswk->app, BOX2_ACTOR_ITEM_ICON, 2);
        return BOX2_SEQUENCE_ITEM_TO_BAG;
    }
    GFL_SoundSEPlay(SEQ_SE_BEEP);
    Box2Bmp_PrintItemMessage(syswk, BOX2_ITEM_MESSAGE_BAG_FULL, BOX2_WINDOW_MESSAGE);
    syswk->nextSequence = BOX2_SEQUENCE_OPEN_MENU;
    return Box2Sequence_Goto(syswk, BOX2_SEQUENCE_TRGWAIT);
}

// Leaves the box
static int Box2Sequence_Leave(Box2SystemWork *syswk) {
    GFL_SoundSEPlay(SEQ_SE_PC_LOGOFF);
    Box2Main_UpdateChatter(syswk);
    syswk->nextSequence = BOX2_SEQUENCE_END;
    return Box2Sequence_WipeIn(syswk, BOX2_SEQUENCE_RELEASE);
}

// Closes a message and goes back to the mode's main state
static int Box2Sequence_ReturnToMain(Box2SystemWork *syswk) {
    Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
    Box2Main_PutMessageFrame(syswk);
    if (GCTX_HIDIsUsingTouch() == TRUE) {
        CursorMove_SetCursorVisible(syswk->app->cursorMove, FALSE);
    } else {
        CursorMove_SetCursorVisible(syswk->app->cursorMove, TRUE);
    }
    Box2Obj_SetToolButtons(syswk, BOX2_ACTOR_MENU_MODE, TRUE);
    switch (syswk->param->mode) {
    case BOX2_MODE_DEPOSIT:
        Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_PARTY_AND_HELD, FALSE);
        return BOX2_SEQUENCE_DEPOSIT_PARTY_MAIN;
    case BOX2_MODE_WITHDRAW:
        Box2Obj_ShowScrollArrows(syswk->app, TRUE);
        Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, FALSE);
        return BOX2_SEQUENCE_WITHDRAW_MAIN;
    case BOX2_MODE_MOVE_POKEMON:
        if (Box2Frame_IsPartyAtLeft(syswk->app->bgWindowFrame) == TRUE) {
            Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_PARTY_AND_HELD, FALSE);
            Box2Frame_ShowBoxListButton(syswk->app);
            return BOX2_SEQUENCE_ARRANGE_PARTY_MAIN;
        }
        Box2Obj_ShowScrollArrows(syswk->app, TRUE);
        Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, FALSE);
        Box2Frame_ShowPartyButton(syswk->app);
        return BOX2_SEQUENCE_ARRANGE_MAIN;
    case BOX2_MODE_MOVE_ITEMS:
        if (Box2Frame_IsPartyAtLeft(syswk->app->bgWindowFrame) == TRUE) {
            Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_PARTY_AND_HELD | BOX2_ICON_CHECK_ELIGIBILITY, FALSE);
            Box2Frame_ShowBoxListButton(syswk->app);
            return BOX2_SEQUENCE_ITEM_PARTY_MAIN;
        }
        Box2Obj_ShowScrollArrows(syswk->app, TRUE);
        Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY | BOX2_ICON_CHECK_ELIGIBILITY, FALSE);
        Box2Frame_ShowPartyButton(syswk->app);
        return BOX2_SEQUENCE_ITEM_MAIN;
    case BOX2_MODE_BATTLE_BOX:
        if (Box2Frame_IsPartyAtLeft(syswk->app->bgWindowFrame) == TRUE) {
            Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_PARTY_AND_HELD, FALSE);
            Box2Frame_ShowBoxListButton(syswk->app);
            return BOX2_SEQUENCE_ARRANGE_BOX_PARTY_MAIN;
        }
        Box2Obj_ShowScrollArrows(syswk->app, TRUE);
        Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, FALSE);
        Box2Frame_ShowPartyButton(syswk->app);
        return BOX2_SEQUENCE_ARRANGE_BOX_MAIN;
    case BOX2_MODE_DREAM_WORLD:
        Box2Obj_ShowScrollArrows(syswk->app, TRUE);
        Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY | BOX2_ICON_CHECK_ELIGIBILITY, TRUE);
        return BOX2_SEQUENCE_DREAM_WORLD_MAIN;
    }
    return BOX2_SEQUENCE_ARRANGE_MAIN;
}

// Dream World mode: picks the Pokémon and leaves the box
static int Box2Sequence_YesDreamWorldPick(Box2SystemWork *syswk) {
    Box2Main_UpdateChatter(syswk);
    syswk->param->tray = syswk->tray;
    syswk->param->position = syswk->pos;
    syswk->nextSequence = BOX2_SEQUENCE_END;
    return Box2Sequence_WipeIn(syswk, BOX2_SEQUENCE_RELEASE);
}

// Dream World mode: the Pokémon wasn't picked
static int Box2Sequence_NoDreamWorldPick(Box2SystemWork *syswk) {
    Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE_TALL);
    Box2Main_PutMessageFrame(syswk);
    CursorMove_SetPosition(syswk->app->cursorMove, syswk->pos);
    Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY | BOX2_ICON_CHECK_ELIGIBILITY, TRUE);
    Box2Obj_ShowPokemonOutline(syswk, FALSE);
    if (GCTX_HIDIsUsingTouch() == TRUE) {
        CursorMove_SetCursorVisible(syswk->app->cursorMove, FALSE);
    } else {
        CursorMove_SetCursorVisible(syswk->app->cursorMove, TRUE);
    }
    return BOX2_SEQUENCE_DREAM_WORLD_MAIN;
}

static int Box2Sequence_NoBackToMenu(Box2SystemWork *syswk) {
    if (GCTX_HIDIsUsingTouch() == TRUE) {
        CursorMove_SetCursorVisible(syswk->app->cursorMove, FALSE);
    } else {
        CursorMove_SetCursorVisible(syswk->app->cursorMove, TRUE);
        Box2Obj_ShowCursor(syswk, FALSE);
    }
    return Box2Sequence_OpenMenu(syswk);
}

// Animates a frame's button, then goes to seq
static int Box2Sequence_AnimFrameButton(Box2SystemWork *syswk, u32 frame, int seq) {
    Box2Main_SetFrameButtonAnim(syswk, frame);
    syswk->nextSequence = seq;
    return BOX2_SEQUENCE_BUTTON_ANIM;
}

// Animates one of the markings' buttons, then goes to seq
static int Box2Sequence_AnimMarkButton(Box2SystemWork *syswk, u32 button, int seq) {
    syswk->app->bawk.mode = BOX2_BUTTON_ANIM_MODE_BG;
    syswk->app->bawk.id = BGWindowFrame_GetBG(syswk->app->bgWindowFrame, BOX2_FRAME_MARKINGS);
    syswk->app->bawk.palette1 = 13;
    syswk->app->bawk.palette2 = 12;
    syswk->app->bawk.seq = 0;
    syswk->app->bawk.cnt = 0;
    if (button == 0) {
        syswk->app->bawk.py = 14;
    } else {
        syswk->app->bawk.py = 17;
    }
    syswk->app->bawk.px = 21;
    syswk->app->bawk.sx = 11;
    syswk->app->bawk.sy = 3;
    syswk->nextSequence = seq;
    return BOX2_SEQUENCE_BUTTON_ANIM;
}

// Animates an actor's button, then goes to seq
static int Box2Sequence_AnimActorButton(Box2SystemWork *syswk, u32 id, u32 anim, int seq) {
    syswk->app->bawk.mode = BOX2_BUTTON_ANIM_MODE_OBJ;
    syswk->app->bawk.id = id;
    syswk->app->bawk.palette1 = anim;
    syswk->app->bawk.palette2 = 0;
    syswk->app->bawk.seq = 0;
    syswk->app->bawk.cnt = 0;
    syswk->app->bawk.px = 0;
    syswk->app->bawk.py = 0;
    syswk->app->bawk.sx = 0;
    syswk->app->bawk.sy = 0;
    syswk->nextSequence = seq;
    return BOX2_SEQUENCE_BUTTON_ANIM;
}

// Wipes out to call a sub process
static int Box2Sequence_WipeOutCallSubProc(Box2SystemWork *syswk, u32 type) {
    if (CursorMove_IsCursorVisible(syswk->app->cursorMove) == TRUE) {
        GCTX_HIDSetUsingTouch(FALSE);
    } else {
        GCTX_HIDSetUsingTouch(TRUE);
    }
    syswk->nextSequence = BOX2_SEQUENCE_SUBPROC_CALL;
    syswk->subProcType = type;
    return Box2Sequence_WipeIn(syswk, BOX2_SEQUENCE_RELEASE);
}

// Back from the bag after giving an item, in the arrangement
static int Box2Sequence_ArrangeGiveItemReturn(Box2SystemWork *syswk) {
    int seq;

    switch (syswk->subProcReturn) {
    case BOX2_SUBRETURN_MENU_TRAY:
        Box2Frame_ShowPartyButton(syswk->app);
        seq = BOX2_SEQUENCE_ARRANGE_MAIN;
        break;
    case BOX2_SUBRETURN_MENU_PARTY:
        PutPartyLeft(syswk);
        Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, TRUE);
        Box2Obj_ShowScrollArrows(syswk->app, FALSE);
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_ARRANGE_PARTY, BOX2_ARRANGE_PARTY_INPUT_HELD_ITEMS);
        Box2Frame_ShowBoxListButton(syswk->app);
        seq = BOX2_SEQUENCE_ARRANGE_PARTY_MAIN;
        break;
    }
    Box2Obj_PutPokemonOutline(syswk);
    if (syswk->subRet == 0) {
        Box2Main_PokemonInfoPut(syswk, syswk->pos);
        Box2Bmp_OpenMenu(syswk, sArrangeMenu, 6);
        Box2Frame_ShowMenu(syswk->app->bgWindowFrame);
        Box2Bmp_PrintPokemonMoveMessage(syswk, syswk->pos, BOX2_POKEMOVE_MESSAGE_SELECTED, BOX2_WINDOW_MESSAGE);
        return seq;
    }
    if (PML_ItemIsMail(syswk->subRet) == FALSE) {
        BoxPkm *pkm = Box2Main_GetBoxPkm(syswk, syswk->tray, syswk->pos);

        Box2Main_SetPokemonParam(syswk, syswk->pos, syswk->tray, PKM_PARAM_ITEM, syswk->subRet);
        Box2Obj_UpdatePokemonIconPalette(syswk, syswk->tray, syswk->pos);
        if (Box2Main_PokemonItemFormChange(syswk, pkm) == TRUE) {
            Box2Main_RecalcPartyStats(syswk, syswk->pos);
            Box2Obj_SetTrayPokemonIcon(syswk, syswk->tray, syswk->pos, syswk->app->pokemonIconId[syswk->pos]);
        }
        BagSave_SubItem(syswk->param->bag, syswk->subRet, 1, HEAPID_TAIL(HEAPID_BOX2_APP));
    }
    Box2Main_PokemonInfoPut(syswk, syswk->pos);
    Box2Obj_ShowCursor(syswk, FALSE);
    return BOX2_SEQUENCE_GIVEN_ITEM_MESSAGE;
}

// Back from the bag after giving an item, in the item arrangement
static int Box2Sequence_ItemGiveItemReturn(Box2SystemWork *syswk) {
    int seq;

    switch (syswk->subProcReturn) {
    case BOX2_SUBRETURN_MENU_TRAY:
        Box2Obj_PutItemIconAtIcon(syswk->app, syswk->pos, BOX2_ICON_POSITION_TRAY);
        seq = BOX2_SEQUENCE_ITEM_MAIN;
        break;
    case BOX2_SUBRETURN_MENU_PARTY:
        PutPartyLeft(syswk);
        Box2Obj_ShowScrollArrows(syswk->app, FALSE);
        Box2Obj_PutItemIconAtIcon(syswk->app, syswk->pos, BOX2_ICON_POSITION_PARTY_LEFT);
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_ITEM_PARTY, BOX2_ITEM_PARTY_INPUT_BAG);
        seq = BOX2_SEQUENCE_ITEM_PARTY_MAIN;
        break;
    }
    Box2Sequence_OpenItemMenu(syswk, (s16)syswk->subRet);
    if (syswk->subRet == 0) {
        Box2Main_PokemonInfoPut(syswk, syswk->pos);
        Box2Frame_ShowMenu(syswk->app->bgWindowFrame);
        Box2Bmp_PrintItemMessage(syswk, BOX2_ITEM_MESSAGE_CAN_HOLD, BOX2_WINDOW_MESSAGE);
        if (syswk->subProcReturn == BOX2_SUBRETURN_MENU_TRAY) {
            Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY | BOX2_ICON_CHECK_ELIGIBILITY, TRUE);
        } else {
            Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, TRUE);
            Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_PARTY_AND_HELD | BOX2_ICON_CHECK_ELIGIBILITY, TRUE);
        }
        return seq;
    }
    if (PML_ItemIsMail(syswk->subRet) == FALSE) {
        BoxPkm *pkm = Box2Main_GetBoxPkm(syswk, syswk->tray, syswk->pos);

        Box2Main_SetPokemonParam(syswk, syswk->pos, syswk->tray, PKM_PARAM_ITEM, syswk->subRet);
        if (Box2Main_PokemonItemFormChange(syswk, pkm) == TRUE) {
            Box2Main_RecalcPartyStats(syswk, syswk->pos);
            Box2Obj_SetTrayPokemonIcon(syswk, syswk->tray, syswk->pos, syswk->app->pokemonIconId[syswk->pos]);
        }
        BagSave_SubItem(syswk->param->bag, syswk->subRet, 1, HEAPID_TAIL(HEAPID_BOX2_APP));
        syswk->app->getItem = syswk->subRet;
        Box2Obj_SetItemIcon(syswk->app, syswk->app->getItem);
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_ITEM_ICON, TRUE);
        Box2Obj_InitItemOutline(syswk->app);
        Box2Obj_ShowItemOutline(syswk->app);
    }
    if (syswk->subProcReturn == BOX2_SUBRETURN_MENU_TRAY) {
        Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY | BOX2_ICON_CHECK_ELIGIBILITY, TRUE);
        Box2Frame_ShowPartyButton(syswk->app);
    } else {
        Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, TRUE);
        Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_PARTY_AND_HELD | BOX2_ICON_CHECK_ELIGIBILITY, TRUE);
        Box2Frame_ShowBoxListButton(syswk->app);
    }
    Box2Main_PokemonInfoPut(syswk, syswk->pos);
    Box2Obj_ShowCursor(syswk, FALSE);
    return BOX2_SEQUENCE_GIVEN_ITEM_MESSAGE;
}

// Back from the bag after giving an item, in the Battle Box mode
static int Box2Sequence_BattleBoxGiveItemReturn(Box2SystemWork *syswk) {
    int seq;

    switch (syswk->subProcReturn) {
    case BOX2_SUBRETURN_MENU_TRAY:
        Box2Frame_ShowPartyButton(syswk->app);
        seq = BOX2_SEQUENCE_ARRANGE_BOX_MAIN;
        break;
    case BOX2_SUBRETURN_MENU_PARTY:
        PutPartyLeft(syswk);
        Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, TRUE);
        Box2Obj_ShowScrollArrows(syswk->app, FALSE);
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_BATTLE_BOX_PARTY, BOX2_BATTLE_BOX_PARTY_INPUT_HELD_ITEMS);
        Box2Frame_ShowBoxListButton(syswk->app);
        seq = BOX2_SEQUENCE_ARRANGE_BOX_PARTY_MAIN;
        break;
    }
    Box2Obj_PutPokemonOutline(syswk);
    if (syswk->subRet == 0) {
        Box2Main_PokemonInfoPut(syswk, syswk->pos);
        Box2Bmp_OpenMenu(syswk, sBattleBoxMenu, 4);
        Box2Frame_ShowMenu(syswk->app->bgWindowFrame);
        Box2Bmp_PrintPokemonMoveMessage(syswk, syswk->pos, BOX2_POKEMOVE_MESSAGE_SELECTED, BOX2_WINDOW_MESSAGE);
        return seq;
    }
    if (PML_ItemIsMail(syswk->subRet) == FALSE) {
        BoxPkm *pkm = Box2Main_GetBoxPkm(syswk, syswk->tray, syswk->pos);

        Box2Main_SetPokemonParam(syswk, syswk->pos, syswk->tray, PKM_PARAM_ITEM, syswk->subRet);
        Box2Obj_UpdatePokemonIconPalette(syswk, syswk->tray, syswk->pos);
        if (Box2Main_PokemonItemFormChange(syswk, pkm) == TRUE) {
            Box2Main_RecalcPartyStats(syswk, syswk->pos);
            Box2Obj_SetTrayPokemonIcon(syswk, syswk->tray, syswk->pos, syswk->app->pokemonIconId[syswk->pos]);
        }
        BagSave_SubItem(syswk->param->bag, syswk->subRet, 1, HEAPID_TAIL(HEAPID_BOX2_APP));
    }
    Box2Main_PokemonInfoPut(syswk, syswk->pos);
    Box2Obj_ShowCursor(syswk, FALSE);
    return BOX2_SEQUENCE_GIVEN_ITEM_MESSAGE;
}

// Back from the summary in the withdraw mode
static int Box2Sequence_WithdrawSummaryReturn(Box2SystemWork *syswk) {
    Box2Bmp_OpenMenu(syswk, sWithdrawMenu, 5);
    Box2Frame_ShowMenu(syswk->app->bgWindowFrame);
    Box2Bmp_PrintPokemonMoveMessage(syswk, syswk->pos, BOX2_POKEMOVE_MESSAGE_SELECTED, BOX2_WINDOW_MESSAGE);
    Box2Obj_PutPokemonOutline(syswk);
    return BOX2_SEQUENCE_WITHDRAW_MAIN;
}

// Back from the summary in the deposit mode
static int Box2Sequence_DepositSummaryReturn(Box2SystemWork *syswk) {
    Box2Bmp_OpenMenu(syswk, sDepositMenu, 5);
    Box2Frame_ShowMenu(syswk->app->bgWindowFrame);
    Box2Bmp_PrintPokemonMoveMessage(syswk, syswk->pos, BOX2_POKEMOVE_MESSAGE_SELECTED, BOX2_WINDOW_MESSAGE);
    Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, TRUE);
    Box2Obj_ShowScrollArrows(syswk->app, FALSE);
    PutPartyLeft(syswk);
    Box2Obj_PutPokemonOutline(syswk);
    return BOX2_SEQUENCE_DEPOSIT_PARTY_MAIN;
}

// Back from the summary in the arrangement
static int Box2Sequence_ArrangeSummaryReturn(Box2SystemWork *syswk) {
    switch (syswk->subProcReturn) {
    case BOX2_SUBRETURN_MENU_TRAY:
        Box2Bmp_OpenMenu(syswk, sArrangeMenu, 6);
        Box2Frame_ShowMenu(syswk->app->bgWindowFrame);
        Box2Bmp_PrintPokemonMoveMessage(syswk, syswk->pos, BOX2_POKEMOVE_MESSAGE_SELECTED, BOX2_WINDOW_MESSAGE);
        Box2Obj_PutPokemonOutline(syswk);
        return BOX2_SEQUENCE_ARRANGE_MAIN;
    case BOX2_SUBRETURN_MENU_PARTY:
        Box2Bmp_OpenMenu(syswk, sArrangeMenu, 6);
        Box2Frame_ShowMenu(syswk->app->bgWindowFrame);
        Box2Bmp_PrintPokemonMoveMessage(syswk, syswk->pos, BOX2_POKEMOVE_MESSAGE_SELECTED, BOX2_WINDOW_MESSAGE);
        Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, TRUE);
        Box2Obj_ShowScrollArrows(syswk->app, FALSE);
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_ARRANGE_PARTY, BOX2_ARRANGE_PARTY_INPUT_SUMMARY);
        PutPartyLeft(syswk);
        Box2Obj_PutPokemonOutline(syswk);
        return BOX2_SEQUENCE_ARRANGE_PARTY_MAIN;
    case BOX2_SUBRETURN_MOVE_TRAY:
        if (syswk->fromParty == 1) {
            Box2Obj_PutPartyIconsRightBelow(syswk);
        }
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_MOVE_BOXLIST, syswk->pos);
        Box2Main_OpenBoxList(syswk);
        while (Box2Main_VFunctionBoxListSlideOut(syswk) != FALSE) {
        }
        Box2Obj_PlaceTrayHighlight(syswk);
        Box2Frame_ShowPartyButton(syswk->app);
        syswk->pos = BOX2_GET_NONE;
        if (syswk->moveMode == BOX2_MOVE_MODE_RANGE) {
            return BOX2_SEQUENCE_RANGE_MAIN;
        }
        return BOX2_SEQUENCE_ARRANGE_MOVE_MAIN;
    case BOX2_SUBRETURN_MOVE_TRAY_HELD:
        syswk->app->rangeHeight = 1;
        syswk->app->rangeWidth = 1;
        if (syswk->pos >= BOX2_PARTY_POSITION) {
            Box2Obj_PutPartyIconsRightBelow(syswk);
            Box2Obj_PickUpRangeIcons(syswk, syswk->pos, 1, 1);
        } else if (syswk->tray == syswk->getTray) {
            Box2Obj_PickUpRangeIcons(syswk, syswk->pos, 1, 1);
        } else {
            Box2Obj_SetTrayPokemonIcon(syswk, syswk->getTray, syswk->pos,
                                       syswk->app->pokemonIconId[BOX2_BOXLIST_POSITION]);
        }
        Box2Main_HandGetPokemonSet(syswk);
        Box2Obj_UpdateOutlinePriority(syswk, BOX2_BOXLIST_POSITION);
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_MOVE_BOXLIST, syswk->subProcCursorPosition);
        Box2Main_OpenBoxList(syswk);
        while (Box2Main_VFunctionBoxListSlideOut(syswk) != FALSE) {
        }
        Box2Obj_PlaceTrayHighlight(syswk);
        Box2Frame_ShowPartyButton(syswk->app);
        if (syswk->subProcCursorPosition >= BOX2_MOVE_BOXLIST_INPUT_BOX_ROW_FIRST &&
            syswk->subProcCursorPosition <= BOX2_MOVE_BOXLIST_INPUT_BOX_ROW_LAST) {
            Box2Obj_ShowBoxNameFrame(syswk, syswk->subProcCursorPosition - BOX2_MOVE_BOXLIST_INPUT_BOX_ROW_FIRST, TRUE);
        }
        Box2Obj_PutPokemonOutlineAt(syswk, BOX2_BOXLIST_POSITION);
        return BOX2_SEQUENCE_ARRANGE_MOVE_MAIN;
    case BOX2_SUBRETURN_MOVE_PARTY:
        PutPartyRight(syswk);
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_MOVE_PARTY, syswk->pos);
        Box2Frame_ShowBoxListButton(syswk->app);
        syswk->pos = BOX2_GET_NONE;
        if (syswk->moveMode == BOX2_MOVE_MODE_RANGE) {
            return BOX2_SEQUENCE_RANGE_PARTY_MAIN;
        }
        return BOX2_SEQUENCE_MOVE_PARTY_MAIN;
    case BOX2_SUBRETURN_MOVE_PARTY_HELD:
        syswk->app->rangeHeight = 1;
        syswk->app->rangeWidth = 1;
        PutPartyRight(syswk);
        if (syswk->pos < BOX2_PARTY_POSITION && syswk->tray != syswk->getTray) {
            Box2Obj_SetTrayPokemonIcon(syswk, syswk->getTray, syswk->pos,
                                       syswk->app->pokemonIconId[BOX2_BOXLIST_POSITION]);
        } else {
            Box2Obj_PickUpRangeIcons(syswk, syswk->pos, 1, 1);
        }
        Box2Main_HandGetPokemonSet(syswk);
        Box2Obj_UpdateOutlinePriority(syswk, BOX2_BOXLIST_POSITION);
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_MOVE_PARTY, syswk->subProcCursorPosition);
        Box2Frame_ShowBoxListButton(syswk->app);
        Box2Obj_PutPokemonOutlineAt(syswk, BOX2_BOXLIST_POSITION);
        return BOX2_SEQUENCE_MOVE_PARTY_MAIN;
    }
    return BOX2_SEQUENCE_INIT;
}

// Back from the summary in the Battle Box mode
static int Box2Sequence_BattleBoxSummaryReturn(Box2SystemWork *syswk) {
    switch (syswk->subProcReturn) {
    case BOX2_SUBRETURN_MENU_TRAY:
        Box2Bmp_OpenMenu(syswk, sBattleBoxMenu, 4);
        Box2Frame_ShowMenu(syswk->app->bgWindowFrame);
        Box2Bmp_PrintPokemonMoveMessage(syswk, syswk->pos, BOX2_POKEMOVE_MESSAGE_SELECTED, BOX2_WINDOW_MESSAGE);
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_BATTLE_BOX_TRAY, BOX2_BATTLE_BOX_TRAY_INPUT_SUMMARY);
        Box2Obj_PutPokemonOutline(syswk);
        return BOX2_SEQUENCE_ARRANGE_BOX_MAIN;
    case BOX2_SUBRETURN_MENU_PARTY:
        Box2Bmp_OpenMenu(syswk, sBattleBoxMenu, 4);
        Box2Frame_ShowMenu(syswk->app->bgWindowFrame);
        Box2Bmp_PrintPokemonMoveMessage(syswk, syswk->pos, BOX2_POKEMOVE_MESSAGE_SELECTED, BOX2_WINDOW_MESSAGE);
        Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, TRUE);
        Box2Obj_ShowScrollArrows(syswk->app, FALSE);
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_BATTLE_BOX_PARTY, BOX2_BATTLE_BOX_PARTY_INPUT_SUMMARY);
        PutPartyLeft(syswk);
        Box2Obj_PutPokemonOutline(syswk);
        return BOX2_SEQUENCE_ARRANGE_BOX_PARTY_MAIN;
    case BOX2_SUBRETURN_MOVE_PARTY:
        PutPartyRight(syswk);
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_MOVE_PARTY, syswk->pos);
        CursorMove_DisablePosition(syswk->app->cursorMove, BOX2_MOVE_PARTY_INPUT_BOXES);
        syswk->pos = BOX2_GET_NONE;
        if (syswk->moveMode == BOX2_MOVE_MODE_RANGE) {
            return BOX2_SEQUENCE_RANGE_PARTY_MAIN;
        }
        return BOX2_SEQUENCE_MOVE_PARTY_MAIN;
    case BOX2_SUBRETURN_MOVE_PARTY_HELD:
        syswk->app->rangeHeight = 1;
        syswk->app->rangeWidth = 1;
        PutPartyRight(syswk);
        if (syswk->pos < BOX2_PARTY_POSITION && syswk->tray != syswk->getTray) {
            Box2Obj_SetTrayPokemonIcon(syswk, syswk->getTray, syswk->pos,
                                       syswk->app->pokemonIconId[BOX2_BOXLIST_POSITION]);
        } else {
            Box2Obj_PickUpRangeIcons(syswk, syswk->pos, 1, 1);
        }
        Box2Main_HandGetPokemonSet(syswk);
        Box2Obj_UpdateOutlinePriority(syswk, BOX2_BOXLIST_POSITION);
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_MOVE_PARTY, syswk->subProcCursorPosition);
        CursorMove_DisablePosition(syswk->app->cursorMove, BOX2_MOVE_PARTY_INPUT_BOXES);
        Box2Obj_PutPokemonOutlineAt(syswk, BOX2_BOXLIST_POSITION);
        return BOX2_SEQUENCE_MOVE_PARTY_MAIN;
    }
    return BOX2_SEQUENCE_INIT;
}

// Back from the summary while moving Pokémon in the arrangement
static int Box2Sequence_ArrangeMoveSummaryReturn(Box2SystemWork *syswk) {
    switch (syswk->subProcReturn) {
    case BOX2_SUBRETURN_MOVE_TRAY:
        if (syswk->moveMode == BOX2_MOVE_MODE_MENU) {
            Box2Frame_ShowPartyButton(syswk->app);
            Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_ARRANGE_TRAY, syswk->pos);
            syswk->pos = BOX2_GET_NONE;
            return BOX2_SEQUENCE_ARRANGE_MAIN;
        }
        if (syswk->fromParty == 1) {
            Box2Obj_PutPartyIconsRightBelow(syswk);
        }
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_MOVE_BOXLIST, syswk->pos);
        Box2Main_OpenBoxList(syswk);
        while (Box2Main_VFunctionBoxListSlideOut(syswk) != FALSE) {
        }
        Box2Obj_PlaceTrayHighlight(syswk);
        Box2Frame_ShowPartyButton(syswk->app);
        syswk->pos = BOX2_GET_NONE;
        if (syswk->moveMode == BOX2_MOVE_MODE_RANGE) {
            return BOX2_SEQUENCE_RANGE_MAIN;
        }
        return BOX2_SEQUENCE_ARRANGE_MOVE_MAIN;
    case BOX2_SUBRETURN_MOVE_TRAY_HELD:
        syswk->app->rangeHeight = 1;
        syswk->app->rangeWidth = 1;
        if (syswk->pos >= BOX2_PARTY_POSITION) {
            Box2Obj_PutPartyIconsRightBelow(syswk);
            Box2Obj_PickUpRangeIcons(syswk, syswk->pos, 1, 1);
        } else if (syswk->tray == syswk->getTray) {
            Box2Obj_PickUpRangeIcons(syswk, syswk->pos, 1, 1);
        } else {
            Box2Obj_SetTrayPokemonIcon(syswk, syswk->getTray, syswk->pos,
                                       syswk->app->pokemonIconId[BOX2_BOXLIST_POSITION]);
        }
        Box2Main_HandGetPokemonSet(syswk);
        Box2Obj_UpdateOutlinePriority(syswk, BOX2_BOXLIST_POSITION);
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_MOVE_BOXLIST, syswk->subProcCursorPosition);
        Box2Main_OpenBoxList(syswk);
        while (Box2Main_VFunctionBoxListSlideOut(syswk) != FALSE) {
        }
        Box2Obj_PlaceTrayHighlight(syswk);
        Box2Frame_ShowPartyButton(syswk->app);
        if (syswk->subProcCursorPosition >= BOX2_MOVE_BOXLIST_INPUT_BOX_ROW_FIRST &&
            syswk->subProcCursorPosition <= BOX2_MOVE_BOXLIST_INPUT_BOX_ROW_LAST) {
            Box2Obj_ShowBoxNameFrame(syswk, syswk->subProcCursorPosition - BOX2_MOVE_BOXLIST_INPUT_BOX_ROW_FIRST, TRUE);
        }
        Box2Obj_PutPokemonOutlineAt(syswk, BOX2_BOXLIST_POSITION);
        return BOX2_SEQUENCE_ARRANGE_MOVE_MAIN;
    case BOX2_SUBRETURN_MOVE_PARTY:
        if (syswk->moveMode == BOX2_MOVE_MODE_MENU) {
            PutPartyLeft(syswk);
            Box2Frame_ShowBoxListButton(syswk->app);
            Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, TRUE);
            Box2Obj_ShowScrollArrows(syswk->app, FALSE);
            Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_ARRANGE_PARTY, syswk->pos - BOX2_PARTY_POSITION);
            syswk->pos = BOX2_GET_NONE;
            return BOX2_SEQUENCE_ARRANGE_PARTY_MAIN;
        }
        PutPartyRight(syswk);
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_MOVE_PARTY, syswk->pos);
        Box2Frame_ShowBoxListButton(syswk->app);
        syswk->pos = BOX2_GET_NONE;
        if (syswk->moveMode == BOX2_MOVE_MODE_RANGE) {
            return BOX2_SEQUENCE_RANGE_PARTY_MAIN;
        }
        return BOX2_SEQUENCE_MOVE_PARTY_MAIN;
    case BOX2_SUBRETURN_MOVE_PARTY_HELD:
        syswk->app->rangeHeight = 1;
        syswk->app->rangeWidth = 1;
        PutPartyRight(syswk);
        if (syswk->pos < BOX2_PARTY_POSITION && syswk->tray != syswk->getTray) {
            Box2Obj_SetTrayPokemonIcon(syswk, syswk->getTray, syswk->pos,
                                       syswk->app->pokemonIconId[BOX2_BOXLIST_POSITION]);
        } else {
            Box2Obj_PickUpRangeIcons(syswk, syswk->pos, 1, 1);
        }
        Box2Main_HandGetPokemonSet(syswk);
        Box2Obj_UpdateOutlinePriority(syswk, BOX2_BOXLIST_POSITION);
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_MOVE_PARTY, syswk->subProcCursorPosition);
        Box2Frame_ShowBoxListButton(syswk->app);
        Box2Obj_PutPokemonOutlineAt(syswk, BOX2_BOXLIST_POSITION);
        return BOX2_SEQUENCE_MOVE_PARTY_MAIN;
    }
    return BOX2_SEQUENCE_INIT;
}

// Back from the summary while moving Pokémon in the Battle Box mode
static int Box2Sequence_BattleBoxMoveSummaryReturn(Box2SystemWork *syswk) {
    switch (syswk->subProcReturn) {
    case BOX2_SUBRETURN_MOVE_TRAY:
        Box2Frame_ShowPartyButton(syswk->app);
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_BATTLE_BOX_TRAY, syswk->pos);
        syswk->pos = BOX2_GET_NONE;
        return BOX2_SEQUENCE_ARRANGE_BOX_MAIN;
    case BOX2_SUBRETURN_MOVE_PARTY:
        if (syswk->moveMode == BOX2_MOVE_MODE_MENU) {
            PutPartyLeft(syswk);
            Box2Frame_ShowBoxListButton(syswk->app);
            Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, TRUE);
            Box2Obj_ShowScrollArrows(syswk->app, FALSE);
            Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_BATTLE_BOX_PARTY, syswk->pos - BOX2_PARTY_POSITION);
            syswk->pos = BOX2_GET_NONE;
            return BOX2_SEQUENCE_ARRANGE_BOX_PARTY_MAIN;
        }
        PutPartyRight(syswk);
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_MOVE_PARTY, syswk->pos);
        CursorMove_DisablePosition(syswk->app->cursorMove, BOX2_MOVE_PARTY_INPUT_BOXES);
        syswk->pos = BOX2_GET_NONE;
        if (syswk->moveMode == BOX2_MOVE_MODE_RANGE) {
            return BOX2_SEQUENCE_RANGE_PARTY_MAIN;
        }
        return BOX2_SEQUENCE_MOVE_PARTY_MAIN;
    case BOX2_SUBRETURN_MOVE_PARTY_HELD:
        syswk->app->rangeHeight = 1;
        syswk->app->rangeWidth = 1;
        PutPartyRight(syswk);
        if (syswk->pos < BOX2_PARTY_POSITION && syswk->tray != syswk->getTray) {
            Box2Obj_SetTrayPokemonIcon(syswk, syswk->getTray, syswk->pos,
                                       syswk->app->pokemonIconId[BOX2_BOXLIST_POSITION]);
        } else {
            Box2Obj_PickUpRangeIcons(syswk, syswk->pos, 1, 1);
        }
        Box2Main_HandGetPokemonSet(syswk);
        Box2Obj_UpdateOutlinePriority(syswk, BOX2_BOXLIST_POSITION);
        Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_MOVE_PARTY, syswk->subProcCursorPosition);
        CursorMove_DisablePosition(syswk->app->cursorMove, BOX2_MOVE_PARTY_INPUT_BOXES);
        Box2Obj_PutPokemonOutlineAt(syswk, BOX2_BOXLIST_POSITION);
        return BOX2_SEQUENCE_MOVE_PARTY_MAIN;
    }
    return BOX2_SEQUENCE_INIT;
}

// Scrolls the tray left
static int Box2Sequence_ScrollTrayLeft(Box2SystemWork *syswk, u32 frameOut, int seq) {
    Box2Main_ScrollTray(syswk, FALSE);
    if (Box2Frame_IsMenuOnScreen(syswk->app->bgWindowFrame) == TRUE) {
        Box2Frame_SlideMenuOut(syswk->app->bgWindowFrame);
        Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
        Box2Main_PutMessageFrame(syswk);
        if (frameOut == 1) {
            Box2Frame_ShowPartyButton(syswk->app);
        }
    }
    return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionTrayScrollLeft, seq);
}

// Scrolls the tray right
static int Box2Sequence_ScrollTrayRight(Box2SystemWork *syswk, u32 frameOut, int seq) {
    Box2Main_ScrollTray(syswk, TRUE);
    if (Box2Frame_IsMenuOnScreen(syswk->app->bgWindowFrame) == TRUE) {
        Box2Frame_SlideMenuOut(syswk->app->bgWindowFrame);
        Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
        Box2Main_PutMessageFrame(syswk);
        if (frameOut == 1) {
            Box2Frame_ShowPartyButton(syswk->app);
        }
    }
    return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionTrayScrollRight, seq);
}

// Moving Pokémon: picks up a touched Pokémon
static int Box2Sequence_ArrangePickUpTouched(Box2SystemWork *syswk, u32 pos) {
    syswk->fromParty = 0;
    syswk->moveMode = BOX2_MOVE_MODE_MENU;
    syswk->pos = pos;
    syswk->getTray = syswk->tray;
    Box2Obj_SetIconPriority(syswk->app, syswk->pos, FALSE);
    Box2Obj_PickUpRangeIcons(syswk, syswk->pos, 1, 1);
    Box2Obj_PutPokemonOutlineAt(syswk, BOX2_BOXLIST_POSITION);
    AllocPokemonMoveWork(syswk);
    Box2Obj_SetButtons(syswk, BOX2_BUTTON_DISABLED, BOX2_BUTTON_DISABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN);
    Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
    Box2Main_PutMessageFrame(syswk);
    Box2Frame_ShowPartyButton(syswk->app);
    syswk->nextSequence = BOX2_SEQUENCE_ARRANGE_MOVE_MAIN;
    syswk->iconPositionMode = BOX2_ICON_POSITION_TRAY;
    return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionPokemonMoveTouch, BOX2_SEQUENCE_ARRANGE_MOVE_TO_BOX_LIST);
}

// Moving Pokémon with the party out: picks up a touched Pokémon
static int Box2Sequence_MovePartyPickUpTouched(Box2SystemWork *syswk, u32 pos) {
    syswk->pos = pos;
    syswk->getTray = syswk->tray;
    syswk->fromParty = 0;
    Box2Obj_SetIconPriority(syswk->app, syswk->pos, FALSE);
    Box2Obj_PickUpRangeIcons(syswk, syswk->pos, 1, 1);
    Box2Obj_PutPokemonOutlineAt(syswk, BOX2_BOXLIST_POSITION);
    AllocPokemonMoveWork(syswk);
    Box2Obj_SetButtons(syswk, BOX2_BUTTON_DISABLED, BOX2_BUTTON_DISABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN);
    Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
    Box2Main_PutMessageFrame(syswk);
    syswk->nextSequence = BOX2_SEQUENCE_MOVE_PARTY_MAIN;
    syswk->iconPositionMode = BOX2_ICON_POSITION_TRAY;
    return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionRangeMoveTouch, BOX2_SEQUENCE_ARRANGE_BOX_MOVE_END);
}

// Withdraw mode: picks up a touched Pokémon to take it into the party
static int Box2Sequence_WithdrawPickUpTouched(Box2SystemWork *syswk, u32 pos) {
    syswk->pos = pos;
    syswk->getTray = syswk->tray;
    Box2Obj_SetIconPriority(syswk->app, syswk->pos, FALSE);
    Box2Obj_PickUpRangeIcons(syswk, syswk->pos, 1, 1);
    Box2Obj_PutPokemonOutlineAt(syswk, BOX2_BOXLIST_POSITION);
    Box2Obj_ShowScrollArrows(syswk->app, FALSE);
    Box2Obj_PutPartyIconsRightBelow(syswk);
    Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, TRUE);
    Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_PARTY_AND_HELD, TRUE);
    Box2Obj_SetIconBlend(syswk->app, BOX2_BOXLIST_POSITION, FALSE);
    AllocPokemonMoveWork(syswk);
    Box2Obj_SetButtons(syswk, BOX2_BUTTON_DISABLED, BOX2_BUTTON_DISABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN);
    Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
    Box2Main_PutMessageFrame(syswk);
    syswk->iconPositionMode = BOX2_ICON_POSITION_PARTY_RIGHT;
    return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionPartyInTouch, BOX2_SEQUENCE_WITHDRAW_END);
}

// Opens a Pokémon's menu
static int Box2Sequence_OpenPokemonMenu(Box2SystemWork *syswk, u32 pos, int seq) {
    syswk->pos = pos;
    syswk->app->menuMessagePending = 1;
    Box2Obj_SetIconPriority(syswk->app, syswk->pos, TRUE);
    Box2Obj_PutPokemonOutline(syswk);
    Box2Frame_SlideMenuIn(syswk->app->bgWindowFrame);
    return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionCursorMoveFrame,
                                     Box2Sequence_PokemonMoveEndTo(syswk, seq));
}

// The party's main state: picks up a touched Pokémon
static int Box2Sequence_ArrangePartyPickUpTouched(Box2SystemWork *syswk, u32 pos) {
    syswk->pos = pos;
    syswk->moveMode = BOX2_MOVE_MODE_MENU;
    syswk->getTray = syswk->tray;
    syswk->fromParty = 1;
    Box2Obj_SetIconPriority(syswk->app, syswk->pos, FALSE);
    Box2Obj_PickUpRangeIcons(syswk, syswk->pos, 1, 1);
    Box2Obj_PutPokemonOutlineAt(syswk, BOX2_BOXLIST_POSITION);
    PokemonParty_GetPkm(syswk->param->party, pos - BOX2_PARTY_POSITION);
    AllocPokemonMoveWork(syswk);
    Box2Obj_SetButtons(syswk, BOX2_BUTTON_DISABLED, BOX2_BUTTON_DISABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN);
    Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
    Box2Main_PutMessageFrame(syswk);
    Box2Frame_ShowBoxListButton(syswk->app);
    syswk->nextSequence = BOX2_SEQUENCE_MOVE_PARTY_MAIN;
    syswk->iconPositionMode = BOX2_ICON_POSITION_PARTY_LEFT;
    return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionPokemonMoveTouchParty,
                                     BOX2_SEQUENCE_ARRANGE_PARTY_MOVE_END);
}

// The party's main state from the box's: picks up a touched Pokémon
static int Box2Sequence_ArrangeBoxPartyPickUpTouched(Box2SystemWork *syswk, u32 pos) {
    syswk->pos = pos;
    syswk->getTray = syswk->tray;
    syswk->fromParty = 1;
    Box2Obj_SetIconPriority(syswk->app, syswk->pos, FALSE);
    Box2Obj_PickUpRangeIcons(syswk, syswk->pos, 1, 1);
    Box2Obj_PutPokemonOutlineAt(syswk, BOX2_BOXLIST_POSITION);
    PokemonParty_GetPkm(syswk->param->party, pos - BOX2_PARTY_POSITION);
    AllocPokemonMoveWork(syswk);
    Box2Obj_SetButtons(syswk, BOX2_BUTTON_DISABLED, BOX2_BUTTON_DISABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN);
    Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
    Box2Main_PutMessageFrame(syswk);
    syswk->nextSequence = BOX2_SEQUENCE_MOVE_PARTY_MAIN;
    syswk->iconPositionMode = BOX2_ICON_POSITION_PARTY_LEFT;
    return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionPokemonMoveTouchParty,
                                     BOX2_SEQUENCE_ARRANGE_BOX_PARTY_MOVE_END);
}

// Deposit mode: picks up a touched Pokémon of the party to deposit it
static int Box2Sequence_DepositPickUpTouched(Box2SystemWork *syswk, u32 pos) {
    syswk->pos = pos;
    Box2Obj_SetIconPriority(syswk->app, syswk->pos, FALSE);
    Box2Obj_PickUpRangeIcons(syswk, syswk->pos, 1, 1);
    Box2Obj_PutPokemonOutlineAt(syswk, BOX2_BOXLIST_POSITION);
    Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_PARTY_AND_HELD, TRUE);
    Box2Obj_SetIconBlend(syswk->app, BOX2_BOXLIST_POSITION, FALSE);
    PokemonParty_GetPkm(syswk->param->party, pos - BOX2_PARTY_POSITION);
    AllocPokemonMoveWork(syswk);
    Box2Obj_SetButtons(syswk, BOX2_BUTTON_DISABLED, BOX2_BUTTON_DISABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN);
    Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
    Box2Main_PutMessageFrame(syswk);
    syswk->iconPositionMode = BOX2_ICON_POSITION_PARTY_LEFT;
    return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionPartyOutTouch, BOX2_SEQUENCE_DEPOSIT_END);
}

// Opens a party Pokémon's menu
static int Box2Sequence_OpenPartyPokemonMenu(Box2SystemWork *syswk, u32 pos, int seq) {
    syswk->pos = pos;
    syswk->app->menuMessagePending = 1;
    Box2Obj_SetIconPriority(syswk->app, syswk->pos, TRUE);
    Box2Obj_PutPokemonOutline(syswk);
    Box2Frame_SlideMenuIn(syswk->app->bgWindowFrame);
    return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionCursorMoveFrame,
                                     Box2Sequence_PokemonMoveEndTo(syswk, seq));
}

// Moving Pokémon: picks up a touched Pokémon
static int Box2Sequence_MovePickUpTouched(Box2SystemWork *syswk, u32 pos, int seq) {
    syswk->pos = pos;
    syswk->getTray = syswk->tray;
    syswk->app->oldCurPosition = pos;
    Box2Obj_PickUpRangeIcons(syswk, syswk->pos, 1, 1);
    Box2Obj_SetIconPriority(syswk->app, BOX2_BOXLIST_POSITION, FALSE);
    Box2Obj_PutPokemonOutlineAt(syswk, BOX2_BOXLIST_POSITION);
    Box2Obj_SetButtons(syswk, BOX2_BUTTON_DISABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_DISABLED, BOX2_BUTTON_HIDDEN);
    AllocPokemonMoveWork(syswk);
    syswk->nextSequence = seq;
    syswk->iconPositionMode = BOX2_ICON_POSITION_PARTY_RIGHT;
    return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionPokemonMoveTouch, BOX2_SEQUENCE_ARRANGE_MOVE_END);
}

// Picking a range: picks up the touched range
static int Box2Sequence_RangePickUpTouched(Box2SystemWork *syswk, int seq) {
    syswk->app->oldCurPosition = syswk->pos;
    Box2Obj_ResetRangeIconPriority(syswk->app, syswk->pos, syswk->app->rangeWidth, syswk->app->rangeHeight, FALSE);
    Box2Obj_PutPokemonOutlineAt(syswk, BOX2_BOXLIST_POSITION);
    Box2Obj_ShowPokemonOutline(syswk, FALSE);
    Box2Obj_SetButtons(syswk, BOX2_BUTTON_DISABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_DISABLED, BOX2_BUTTON_DISABLED);
    AllocPokemonMoveWork(syswk);
    syswk->nextSequence = seq;
    syswk->iconPositionMode = BOX2_ICON_POSITION_PARTY_RIGHT;
    return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionPokemonMoveTouch, BOX2_SEQUENCE_RANGE_MOVE_END);
}

// Moving Pokémon by the keys: picks up the Pokémon under the cursor
static int Box2Sequence_MovePickUpKey(Box2SystemWork *syswk, u32 pos, int seq) {
    syswk->pickState = BOX2_PICK_KEY;
    syswk->pos = pos;
    Box2Obj_SetIconPriority(syswk->app, BOX2_BOXLIST_POSITION, FALSE);
    Box2Obj_PutPokemonOutlineAt(syswk, BOX2_BOXLIST_POSITION);
    Box2Obj_SetButtons(syswk, BOX2_BUTTON_DISABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_ENABLED, BOX2_BUTTON_ENABLED);
    if (syswk->param->mode == BOX2_MODE_BATTLE_BOX) {
        Box2Frame_HidePartyButton(syswk->app);
        Box2Frame_HideBoxListButton(syswk->app);
        CursorMove_DisablePosition(syswk->app->cursorMove, BOX2_MOVE_PARTY_INPUT_BOXES);
    }
    return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionPokemonMoveGetKey, seq);
}

// Moving Pokémon by the keys in the arrangement: picks up the Pokémon under the cursor
static int Box2Sequence_ArrangePickUpKey(Box2SystemWork *syswk, u32 pos) {
    syswk->pickState = BOX2_PICK_KEY;
    syswk->pos = pos;
    Box2Obj_SetIconPriority(syswk->app, BOX2_BOXLIST_POSITION, FALSE);
    Box2Obj_PutPokemonOutlineAt(syswk, BOX2_BOXLIST_POSITION);
    Box2Obj_SetButtons(syswk, BOX2_BUTTON_DISABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_ENABLED, BOX2_BUTTON_ENABLED);
    return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionPokemonMoveGetKey, BOX2_SEQUENCE_ARRANGE_MOVE_MAIN);
}

// Picking a range: picks up the range by the keys
static int Box2Sequence_RangePickUpKey(Box2SystemWork *syswk, u32 pos, int seq) {
    syswk->pos = pos;
    Box2Obj_SetIconPriority(syswk->app, BOX2_BOXLIST_POSITION, FALSE);
    return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionPokemonMoveGetKey, seq);
}

// Moving Pokémon by the keys: drops the Pokémon, unless the box picked in the list is this one or full
static int Box2Sequence_MoveDropKey(Box2SystemWork *syswk, u32 pos, int seq) {
    if (pos >= BOX2_PARTY_POSITION) {
        // A box of the list
        if (pos >= BOX2_BOXLIST_POSITION && pos != BOX2_GET_NONE) {
            u32 tray = syswk->trayScroll + pos - BOX2_BOXLIST_POSITION;

            if (tray >= syswk->trayMax) {
                tray -= syswk->trayMax;
            }
            if (tray == syswk->tray) {
                GFL_SoundSEPlay(SEQ_SE_BEEP);
                return BOX2_SEQUENCE_ARRANGE_MOVE_MAIN;
            }
            if (countEmptySlotsInBox(syswk->param->boxes, tray) == 0) {
                GFL_SoundSEPlay(SEQ_SE_BEEP);
                return BOX2_SEQUENCE_ARRANGE_MOVE_MAIN;
            }
        }
    }
    syswk->app->pokemonPutKey = pos;
    syswk->iconPositionMode = BOX2_ICON_POSITION_PARTY_RIGHT;
    syswk->nextSequence = seq;
    AllocPokemonMoveWork(syswk);
    return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionPokemonMovePutKey, BOX2_SEQUENCE_ARRANGE_MOVE_END);
}

// Picking a range: drops the range, unless the box picked in the list is this one or has too little room
static int Box2Sequence_RangeDropKey(Box2SystemWork *syswk, u32 pos, int seq) {
    if (pos >= BOX2_PARTY_POSITION) {
        // A box of the list
        if (pos >= BOX2_BOXLIST_POSITION && pos != BOX2_GET_NONE) {
            u32 tray = syswk->trayScroll + pos - BOX2_BOXLIST_POSITION;

            if (tray >= syswk->trayMax) {
                tray -= syswk->trayMax;
            }
            if (tray == syswk->tray) {
                GFL_SoundSEPlay(SEQ_SE_BEEP);
                return BOX2_SEQUENCE_RANGE_MAIN;
            }
            if (countEmptySlotsInBox(syswk->param->boxes, tray) < Box2Main_GetRangeCount(syswk->app)) {
                GFL_SoundSEPlay(SEQ_SE_BEEP);
                return BOX2_SEQUENCE_RANGE_MAIN;
            }
        }
    }
    Box2Obj_SetRangeAnim(syswk, 0);
    syswk->app->pokemonPutKey = pos;
    syswk->iconPositionMode = BOX2_ICON_POSITION_PARTY_RIGHT;
    syswk->nextSequence = seq;
    AllocPokemonMoveWork(syswk);
    return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionPokemonMovePutKey, BOX2_SEQUENCE_RANGE_MOVE_END);
}

// Allocates the work of a Pokémon move
static void AllocPokemonMoveWork(Box2SystemWork *syswk) {
    syswk->app->vfunk.work = GFL_HeapAllocate(HEAPID_BOX2_APP, sizeof(Box2PokemonMoveWork), TRUE, "box2_seq.c", 10826);
}

static void FreePokemonMoveWork(Box2SystemWork *syswk) {
    GFL_HeapFree(syswk->app->vfunk.work);
}

// The item arrangement: takes the item of a touched Pokémon
static int Box2Sequence_ItemTakeTouched(Box2SystemWork *syswk, u32 pos) {
    s16 x, y;

    syswk->pos = pos;
    syswk->getTray = syswk->tray;
    syswk->app->menuMessagePending = 1;
    syswk->app->getItem = Box2Main_GetPokemonParam(syswk, syswk->pos, syswk->tray, PKM_PARAM_ITEM, NULL);
    Box2Frame_HideMenu(syswk->app->bgWindowFrame);
    Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
    Box2Main_PutMessageFrame(syswk);
    if (syswk->app->getItem != 0) {
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_ITEM_ICON, FALSE);
        Box2Obj_PutItemIconAtIcon(syswk->app, syswk->pos, BOX2_ICON_POSITION_TRAY);
        Box2Obj_SetItemIcon(syswk->app, syswk->app->getItem);
        Box2Obj_InitItemOutline(syswk->app);
        Box2Obj_SetButtons(syswk, BOX2_BUTTON_DISABLED, BOX2_BUTTON_DISABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN);
    } else if (Box2Obj_IsVisible(syswk->app, BOX2_ACTOR_ITEM_ICON) == TRUE) {
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_ITEM_ICON, FALSE);
        Box2Obj_ShowPokemonOutline(syswk, FALSE);
    }
    Box2Obj_GetIconPosition(syswk->pos, &x, &y, BOX2_ICON_POSITION_TRAY);
    syswk->app->tpx = x + 8;
    syswk->app->tpy = y + 8;
    AllocItemMoveWork(syswk);
    return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionItemArrangeGetTouch,
                                     Box2Sequence_PokemonMoveEndTo(syswk, BOX2_SEQUENCE_ITEM_BACK_TO_MENU));
}

// The item arrangement: opens the menu of a picked Pokémon
static int Box2Sequence_ItemOpenMenu(Box2SystemWork *syswk, u32 pos) {
    syswk->pos = pos;
    syswk->getTray = syswk->tray;
    syswk->app->menuMessagePending = 1;
    Box2Main_PokemonInfoPut(syswk, syswk->pos);
    syswk->app->getItem = Box2Main_GetPokemonParam(syswk, syswk->pos, syswk->tray, PKM_PARAM_ITEM, NULL);
    Box2Sequence_OpenItemMenu(syswk, (s16)syswk->app->getItem);
    Box2Frame_SlideMenuIn(syswk->app->bgWindowFrame);
    if (syswk->app->getItem != 0) {
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_ITEM_ICON, FALSE);
        Box2Obj_PutItemIconAtIcon(syswk->app, syswk->pos, BOX2_ICON_POSITION_TRAY);
        Box2Obj_SetItemIcon(syswk->app, syswk->app->getItem);
        Box2Obj_InitItemOutline(syswk->app);
        Box2Ui_StartCursorMove(syswk->app, BOX2_ITEM_TRAY_INPUT_MOVE, CursorMove_GetPosition(syswk->app->cursorMove));
        CursorMove_SetPosition(syswk->app->cursorMove, BOX2_ITEM_TRAY_INPUT_MOVE);
        syswk->app->oldCurPosition = BOX2_ITEM_TRAY_INPUT_MOVE;
    } else {
        Box2Ui_StartCursorMove(syswk->app, BOX2_ITEM_TRAY_INPUT_BAG, CursorMove_GetPosition(syswk->app->cursorMove));
        CursorMove_SetPosition(syswk->app->cursorMove, BOX2_ITEM_TRAY_INPUT_BAG);
        syswk->app->oldCurPosition = BOX2_ITEM_TRAY_INPUT_BAG;
    }
    return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionItemArrangeMenuClose,
                                     Box2Sequence_PokemonMoveEndTo(syswk, BOX2_SEQUENCE_ITEM_MAIN));
}

// The item arrangement with the party out: takes the item of a touched Pokémon
static int Box2Sequence_ItemPartyOutTakeTouched(Box2SystemWork *syswk, u32 pos) {
    s16 x, y;

    syswk->pos = pos;
    if (pos < BOX2_PARTY_POSITION) {
        syswk->getTray = syswk->tray;
    } else {
        syswk->getTray = BOX2_GET_NONE;
    }
    syswk->app->getItem = Box2Main_GetPokemonParam(syswk, syswk->pos, syswk->tray, PKM_PARAM_ITEM, NULL);
    if (syswk->app->getItem == 0) {
        CursorMove_SetPosition(syswk->app->cursorMove, syswk->pos);
        return BOX2_SEQUENCE_ITEM_PARTY_OUT_MAIN;
    }
    GFL_SoundSEPlay(SEQ_SE_SYS_39);
    Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_ITEM_ICON, FALSE);
    Box2Obj_PutItemIconAtIcon(syswk->app, syswk->pos, BOX2_ICON_POSITION_PARTY_RIGHT);
    Box2Obj_SetItemIcon(syswk->app, syswk->app->getItem);
    Box2Obj_InitItemOutline(syswk->app);
    Box2Obj_SetButtons(syswk, BOX2_BUTTON_DISABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN);
    Box2Obj_GetIconPosition(syswk->pos, &x, &y, BOX2_ICON_POSITION_PARTY_RIGHT);
    syswk->app->tpx = x + 8;
    syswk->app->tpy = y + 8;
    AllocItemMoveWork(syswk);
    return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionItemArrangePartyGetTouch, BOX2_SEQUENCE_ITEM_DROP_KEY);
}

// The item arrangement with the party out: takes the item of the Pokémon under the cursor
static int Box2Sequence_ItemPartyOutTakeKey(Box2SystemWork *syswk, u32 pos) {
    syswk->pos = pos;
    syswk->app->getItemInitPosition = pos;
    if (pos < BOX2_PARTY_POSITION) {
        syswk->getTray = syswk->tray;
    } else {
        syswk->getTray = BOX2_GET_NONE;
    }
    syswk->app->getItem = Box2Main_GetPokemonParam(syswk, syswk->pos, syswk->tray, PKM_PARAM_ITEM, NULL);
    if (syswk->app->getItem == 0) {
        return BOX2_SEQUENCE_ITEM_PARTY_OUT_MAIN;
    }
    syswk->pickState = BOX2_PICK_KEY;
    Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_ITEM_ICON, FALSE);
    Box2Obj_PutItemIconAtCursor(syswk->app, syswk->pos, BOX2_ICON_POSITION_PARTY_RIGHT);
    Box2Obj_SetItemIcon(syswk->app, syswk->app->getItem);
    Box2Obj_SetButtons(syswk, BOX2_BUTTON_DISABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN);
    return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionItemArrangeGetKey, BOX2_SEQUENCE_ITEM_PARTY_OUT_MAIN);
}

// The item arrangement: puts a held item back by the keys
static int Box2Sequence_ItemPutBackKey(Box2SystemWork *syswk) {
    u8 pos = CursorMove_GetPosition(syswk->app->cursorMove);

    if (pos < BOX2_BOXLIST_POSITION) {
        Box2Main_PokemonInfoPut(syswk, pos);
    } else {
        Box2Main_PokemonInfoOff(syswk);
    }
    AllocItemMoveWork(syswk);
    return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionItemArrangeKeyCancel, BOX2_SEQUENCE_ITEM_DROP_TOUCH);
}

// The item arrangement: drops a held item by the keys
static int Box2Sequence_ItemDropHeldKey(Box2SystemWork *syswk, u32 pos) {
    s16 x, y;

    syswk->app->pokemonPutKey = pos;
    syswk->pickState = BOX2_PICK_NONE;
    Box2Obj_GetPosition(syswk->app, BOX2_ACTOR_CURSOR, &x, &y, CELL_ACTOR_SURFACE_MAIN);
    Box2Obj_SetPosition(syswk->app, BOX2_ACTOR_ITEM_ICON, x, y + 8, CELL_ACTOR_SURFACE_MAIN);
    Box2Obj_ShowPokemonOutline(syswk, FALSE);
    if (syswk->app->pokemonPutKey == BOX2_GET_NONE) {
        return Box2Sequence_ItemPutBackKey(syswk);
    }
    if (Box2Main_PokemonItemMoveCheck(syswk, syswk->pos, pos) == FALSE) {
        return Box2Sequence_ItemPutBackKey(syswk);
    }
    return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionItemArrangePutKey, BOX2_SEQUENCE_ITEM_DROP_KEY_PARTY_OUT);
}

// The item arrangement in the party: takes the item of a touched Pokémon
static int Box2Sequence_ItemPartyTakeTouched(Box2SystemWork *syswk, u32 pos) {
    s16 x, y;

    syswk->pos = pos;
    syswk->getTray = BOX2_GET_NONE;
    syswk->app->getItem = Box2Main_GetPokemonParam(syswk, syswk->pos, syswk->tray, PKM_PARAM_ITEM, NULL);
    Box2Frame_HideMenu(syswk->app->bgWindowFrame);
    Box2Bmp_ClearMessageWindow(syswk->app, BOX2_WINDOW_MESSAGE);
    Box2Main_PutMessageFrame(syswk);
    if (syswk->app->getItem != 0) {
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_ITEM_ICON, FALSE);
        Box2Obj_PutItemIconAtIcon(syswk->app, syswk->pos, BOX2_ICON_POSITION_PARTY_LEFT);
        Box2Obj_SetItemIcon(syswk->app, syswk->app->getItem);
        Box2Obj_InitItemOutline(syswk->app);
        Box2Obj_SetButtons(syswk, BOX2_BUTTON_DISABLED, BOX2_BUTTON_DISABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN);
    } else if (Box2Obj_IsVisible(syswk->app, BOX2_ACTOR_ITEM_ICON) == TRUE) {
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_ITEM_ICON, FALSE);
        Box2Obj_ShowPokemonOutline(syswk, FALSE);
    }
    Box2Obj_GetIconPosition(syswk->pos, &x, &y, BOX2_ICON_POSITION_PARTY_LEFT);
    syswk->app->tpx = x + 8;
    syswk->app->tpy = y + 8;
    AllocItemMoveWork(syswk);
    return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionItemArrangeBoxPartyGetTouch,
                                     BOX2_SEQUENCE_ITEM_PARTY_DROP);
}

// The item arrangement in the party: opens the menu of a picked Pokémon
static int Box2Sequence_ItemPartyOpenMenu(Box2SystemWork *syswk, u32 pos) {
    syswk->pos = pos;
    syswk->getTray = syswk->tray;
    syswk->app->menuMessagePending = 1;
    Box2Main_PokemonInfoPut(syswk, syswk->pos);
    syswk->app->getItem = Box2Main_GetPokemonParam(syswk, syswk->pos, syswk->tray, PKM_PARAM_ITEM, NULL);
    Box2Sequence_OpenItemMenu(syswk, (s16)syswk->app->getItem);
    Box2Frame_SlideMenuIn(syswk->app->bgWindowFrame);
    if (syswk->app->getItem != 0) {
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_ITEM_ICON, FALSE);
        Box2Obj_PutItemIconAtIcon(syswk->app, syswk->pos, BOX2_ICON_POSITION_PARTY_LEFT);
        Box2Obj_SetItemIcon(syswk->app, syswk->app->getItem);
        Box2Obj_InitItemOutline(syswk->app);
        Box2Ui_StartCursorMove(syswk->app, BOX2_ITEM_PARTY_INPUT_MOVE, CursorMove_GetPosition(syswk->app->cursorMove));
        CursorMove_SetPosition(syswk->app->cursorMove, BOX2_ITEM_PARTY_INPUT_MOVE);
        syswk->app->oldCurPosition = BOX2_ITEM_PARTY_INPUT_MOVE;
    } else {
        Box2Ui_StartCursorMove(syswk->app, BOX2_ITEM_PARTY_INPUT_BAG, CursorMove_GetPosition(syswk->app->cursorMove));
        CursorMove_SetPosition(syswk->app->cursorMove, BOX2_ITEM_PARTY_INPUT_BAG);
        syswk->app->oldCurPosition = BOX2_ITEM_PARTY_INPUT_BAG;
    }
    return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionItemArrangeMenuClose,
                                     Box2Sequence_PokemonMoveEndTo(syswk, BOX2_SEQUENCE_ITEM_PARTY_MAIN));
}

// Allocates the work of an item icon's move
static void AllocItemMoveWork(Box2SystemWork *syswk) {
    syswk->app->vfunk.work = GFL_HeapAllocate(HEAPID_BOX2_APP, sizeof(Box2ItemMoveWork), FALSE, "box2_seq.c", 11181);
}

static void FreeItemMoveWork(Box2SystemWork *syswk) {
    GFL_HeapFree(syswk->app->vfunk.work);
}

static void PutPartyLeft(Box2SystemWork *syswk) {
    Box2Frame_PutPartyLeft(syswk->app->bgWindowFrame);
    Box2Obj_PutPartyIconsLeft(syswk);
}

static void PutPartyRight(Box2SystemWork *syswk) {
    Box2Frame_PutPartyRight(syswk->app->bgWindowFrame);
    Box2Obj_PutPartyIconsRight(syswk);
}

void Box2Sequence_PutPartyLeft(Box2SystemWork *syswk) {
    Box2Obj_PutPartyIconsLeft(syswk);
    Box2Frame_PutPartyLeft(syswk->app->bgWindowFrame);
}

// Scrolls to the box picked in the list
static int Box2Sequence_ScrollToPickedBox(Box2SystemWork *syswk, int seq) {
    BOOL right = Box2Main_IsTrayScrollRight(syswk, syswk->tray, syswk->app->pickedTray);
    Box2VFunction func;

    syswk->tray = syswk->app->pickedTray;
    Box2Obj_LoadTrayPokemonIcons(syswk, syswk->tray);
    Box2Main_WallPaperSet(syswk, Box2Main_GetWallPaperNumber(syswk, syswk->tray), right);
    if (right == TRUE) {
        func = Box2Main_VFunctionTrayScrollRight;
    } else {
        func = Box2Main_VFunctionTrayScrollLeft;
    }
    syswk->nextSequence = seq;
    GFL_SoundSEPlay(SEQ_SE_SELECT1);
    return Box2Sequence_RunVFunction(syswk, func, syswk->nextSequence);
}

// Allocates the work of a drag of the box list
static void AllocBoxListDragWork(Box2SystemWork *syswk) {
    Box2BoxListDrag *data =
        GFL_HeapAllocate(HEAPID_TAIL(HEAPID_BOX2_APP), sizeof(Box2BoxListDrag), FALSE, "box2_seq.c", 11290);

    data->cnt = 0;
    data->dir = 0;
    syswk->app->subWork = data;
}

// Moves the party's frame in or out, then goes to seq
static int Box2Sequence_MovePartyFrame(Box2SystemWork *syswk, int seq) {
    Box2Main_OpenBoxList(syswk);
    return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionBoxListSlideOut, seq);
}

// Moves the party's frame, then goes to seq
static int Box2Sequence_MovePartyFrameTo(Box2SystemWork *syswk, int seq) {
    Box2Frame_SlideBoxListOut(syswk->app->bgWindowFrame);
    return Box2Sequence_RunVFunction(syswk, Box2Main_VFunctionBoxListSlideIn, seq);
}

// Opens the item arrangement's menu, with or without a held item
void Box2Sequence_OpenItemMenu(Box2SystemWork *syswk, s16 item) {
    if (item != 0) {
        if (syswk->pos < BOX2_PARTY_POSITION) {
            CursorMove_EnablePosition(syswk->app->cursorMove, BOX2_ITEM_TRAY_INPUT_MOVE);
        } else {
            CursorMove_EnablePosition(syswk->app->cursorMove, BOX2_ITEM_PARTY_INPUT_MOVE);
        }
        Box2Bmp_OpenMenu(syswk, sHeldItemMenu, 3);
    } else {
        if (syswk->pos < BOX2_PARTY_POSITION) {
            CursorMove_DisablePosition(syswk->app->cursorMove, BOX2_ITEM_TRAY_INPUT_MOVE);
        } else {
            CursorMove_DisablePosition(syswk->app->cursorMove, BOX2_ITEM_PARTY_INPUT_MOVE);
        }
        Box2Bmp_OpenMenu(syswk, sGiveItemMenu, 2);
    }
}

// Deposit mode: whether the party Pokémon can be deposited: 0 if so, 1 for the last battler, 2 for mail
static u32 GetDepositBlock(Box2SystemWork *syswk) {
    // The party position, then the result
    u32 val = syswk->pos - BOX2_PARTY_POSITION;

    if (Box2Main_BattlePokemonCheck(syswk, val) == FALSE) {
        return BOX2_DEPOSIT_LAST_BATTLER;
    }
    if (PML_ItemIsMail(PokemonParty_GetParam(PokemonParty_GetPkm(syswk->param->party, val), PKM_PARAM_ITEM, NULL)) ==
        TRUE) {
        val = BOX2_DEPOSIT_MAIL;
    } else {
        val = BOX2_DEPOSIT_ALLOWED;
    }
    return val;
}

// Toggles a mark
static void ToggleMark(Box2SystemWork *syswk, u32 mark) {
    syswk->app->markings ^= 1 << mark;
    Box2Main_MarkingPutMain(syswk, syswk->app->markings);
}

// Picks a wallpaper of the theme's menu
static int Box2Sequence_PickWallpaper(Box2SystemWork *syswk, u32 pos) {
    if (syswk->app->wallpaperTheme <= BOX2_WALLPAPER_MISC ||
        (syswk->app->wallpaperTheme == BOX2_WALLPAPER_SPECIAL_1 &&
         BoxSaveAccessor_CheckFlags(syswk->param->boxes, BOX2_WALLPAPER_UNLOCK_SPECIAL_2) == FALSE)) {
        syswk->app->wallpaperPosition = pos + (syswk->app->wallpaperTheme - 1) * 4 - 1;
    } else {
        syswk->app->wallpaperPosition = pos + (syswk->app->wallpaperTheme - 1) * 4;
    }
    return Box2Sequence_AnimFrameButton(syswk, pos, Box2Sequence_Goto(syswk, BOX2_SEQUENCE_WALLPAPER_CHANGE));
}

// Dims the actors behind the continue-operations prompt
static void DimActorsForContinuePrompt(Box2SystemWork *syswk) {
    switch (syswk->param->mode) {
    case BOX2_MODE_DEPOSIT:
        Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_PARTY_AND_HELD, TRUE);
        break;
    case BOX2_MODE_WITHDRAW:
    case BOX2_MODE_MOVE_ITEMS:
        Box2Obj_ShowScrollArrows(syswk->app, FALSE);
        Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, TRUE);
        break;
    case BOX2_MODE_MOVE_POKEMON:
    case BOX2_MODE_BATTLE_BOX:
    case BOX2_MODE_DREAM_WORLD:
        Box2Obj_ShowScrollArrows(syswk->app, FALSE);
        if (Box2Frame_IsPartyAtLeft(syswk->app->bgWindowFrame) == TRUE) {
            Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_PARTY_AND_HELD, TRUE);
        } else {
            Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, TRUE);
        }
        break;
    }
}

// Switches to the next way of moving Pokémon, by Select
static int Box2Sequence_NextMoveMode(Box2SystemWork *syswk, int seq) {
    GFL_SoundSEPlay(SEQ_SE_DECIDE1);
    syswk->fromMenu = 0;
    if (syswk->moveMode == BOX2_MOVE_MODE_RANGE) {
        syswk->moveMode = BOX2_MOVE_MODE_MENU;
    } else {
        syswk->moveMode++;
        if (syswk->moveMode == BOX2_MOVE_MODE_RANGE && syswk->param->mode == BOX2_MODE_MOVE_ITEMS) {
            syswk->moveMode = BOX2_MOVE_MODE_MENU;
        }
    }
    if (syswk->moveMode == BOX2_MOVE_MODE_SINGLE && Box2Frame_IsMenuOnScreen(syswk->app->bgWindowFrame) == TRUE) {
        syswk->fromMenu = 1;
    }
    syswk->moveDone = 0;
    Box2Main_ShowCursor(syswk);
    return Box2Sequence_Goto(syswk, seq);
}

// Sets the way of moving Pokémon picked in the menu
static int Box2Sequence_SetMoveMode(Box2SystemWork *syswk, int seq) {
    GFL_SoundSEPlay(SEQ_SE_DECIDE1);
    syswk->fromMenu = 0;
    if (syswk->moveMode == BOX2_MOVE_MODE_SINGLE && Box2Frame_IsMenuOnScreen(syswk->app->bgWindowFrame) == TRUE) {
        syswk->fromMenu = 1;
    }
    syswk->moveDone = 0;
    return Box2Sequence_Goto(syswk, seq);
}

// Cancels a range pick
static void CancelRange(Box2SystemWork *syswk) {
    Box2Obj_SetRangeAnim(syswk, 0);
    syswk->pos = BOX2_GET_NONE;
    syswk->pickState = BOX2_PICK_NONE;
    Box2Ui_SetButtonStates(syswk, CursorMove_GetPosition(syswk->app->cursorMove));
}

// Puts a range's ends in order
static void SortRangeEnds(Box2SystemWork *syswk) {
    if (syswk->app->rangeSelect.startPosition > syswk->app->rangeSelect.endPosition) {
        u8 end = syswk->app->rangeSelect.endPosition;

        syswk->app->rangeSelect.endPosition = syswk->app->rangeSelect.startPosition;
        syswk->app->rangeSelect.startPosition = end;
    }
}
