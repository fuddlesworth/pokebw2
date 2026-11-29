#ifndef POKEBW2_BATTLE_VIEW_VIEW_LOWER_SCREEN_H
#define POKEBW2_BATTLE_VIEW_VIEW_LOWER_SCREEN_H

// Overlay 169's btlv_scd.c (named by the string "btlv_scd.c" it passes to GFL_HeapAllocate), the battle view's
// touch screen controller: it owns the BtlvInput of overlay 168 (the battle's lower screen) and runs the command,
// move, rotation, target, yes/no and recorder screens on it for BtlvCore (btlv_core.c), the only caller. The names
// are ours; swan has none for this file (its disassembly calls the two empty functions nullsub_34 and nullsub_33)

#include "types.h"
#include "battle/view/view_input.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// The cursor stops of btlv_input.c's target screen and their counts, by [pokemonIndex][range], for doubles and triples
extern const u8 BATTLE_VIEW_LOWER_SCREEN_TARGET_STOP_COUNTS_DOUBLE[2][15];
extern const u8 BATTLE_VIEW_LOWER_SCREEN_TARGET_STOP_COUNTS_TRIPLE[3][15];
extern const BtlvInputKeyStop *BATTLE_VIEW_LOWER_SCREEN_TARGET_STOPS_DOUBLE[2][15];
extern const BtlvInputKeyStop *BATTLE_VIEW_LOWER_SCREEN_TARGET_STOPS_TRIPLE[3][15];

// lowerScreenState is passed on to the input; the font is the one BtlvCore made. The TCB manager is not used
BtlvScd *BattleViewLowerScreen_Create(BtlvCore *core, BtlMainModule *mainModule, BtlPokeCon *pokemonCon,
                                      TCBExManager *tcbManager, Font *font, BtlClient *client, u32 lowerScreenState,
                                      HeapID heapId);
void BattleViewLowerScreen_Delete(BtlvScd *lowerScreen);
// Creates the BtlvInput and enables BG 4 of the lower screen
void BattleViewLowerScreen_CreateInput(BtlvScd *lowerScreen);

// Fades the lower screen out and in; mode is passed to BattleViewInput_StartPaletteFade
void BattleViewLowerScreen_StartFadeOut(BtlvScd *lowerScreen, u32 mode);
void BattleViewLowerScreen_StartFadeIn(BtlvScd *lowerScreen);
BOOL BattleViewLowerScreen_IsFadeDone(BtlvScd *lowerScreen);
// Empty, called when a fade out is done and right after a fade in starts
void BattleViewLowerScreen_OnFadeOutDone(BtlvScd *lowerScreen);
void BattleViewLowerScreen_OnFadeInStart(BtlvScd *lowerScreen);

// Goes back to the standby screen (no buttons), and does so only when another screen is shown
void BattleViewLowerScreen_ResetScreen(BtlvScd *lowerScreen);
void BattleViewLowerScreen_ResetScreenIfShown(BtlvScd *lowerScreen);
BOOL BattleViewLowerScreen_IsIdle(BtlvScd *lowerScreen);

// The command screen of mon, which is the slot-th to choose this turn; the choice is the action's. The result is 0
// until the choice is made, then the command: 1 fight, 2 bag, 3 Pokémon, 4 run
void BattleViewLowerScreen_StartCommandSelect(BtlvScd *lowerScreen, BattleMon *mon, u8 slot, u8 shooterEnergy,
                                              BattleAction *action);
// The same screen with the finger demo of the tutorial, whose result is 1 once it is done
void BattleViewLowerScreen_StartCommandDemo(BtlvScd *lowerScreen, BattleMon *mon, u8 slot, BattleAction *action);
u32 BattleViewLowerScreen_GetCommandResult(BtlvScd *lowerScreen);
// The move screen, and the same with the finger demo of the tutorial. They are done when BattleViewLowerScreen_IsDone
// says so
void BattleViewLowerScreen_StartMoveSelect(BtlvScd *lowerScreen, BattleMon *mon, BattleAction *action);
void BattleViewLowerScreen_StartMoveDemo(BtlvScd *lowerScreen, BattleMon *mon, BattleAction *action);
// The move screen of a rotation battle, with the moves of its three mons
void BattleViewLowerScreen_StartRotationSelect(BtlvScd *lowerScreen, BtlvSelectTargetParam *param,
                                               BattleAction *action);
// Goes back to the move screen that was started last, after the target screen was cancelled
void BattleViewLowerScreen_ResumeMoveSelect(BtlvScd *lowerScreen);
BOOL BattleViewLowerScreen_IsDone(BtlvScd *lowerScreen);
// The target screen of the move in action
void BattleViewLowerScreen_StartTargetSelect(BtlvScd *lowerScreen, BattleMon *mon, BattleAction *action);
BOOL BattleViewLowerScreen_IsTargetSelectDone(BtlvScd *lowerScreen);
// Whether the target was chosen and not cancelled
BOOL BattleViewLowerScreen_IsTargetChosen(BtlvScd *lowerScreen);
// Drops the procedures that are running
void BattleViewLowerScreen_CancelProcs(BtlvScd *lowerScreen);

// The rotation screen, and its input: the button pressed, if any
void BattleViewLowerScreen_ShowRotationScreen(BtlvScd *lowerScreen, BattleViewInputRotationParam *param);
BOOL BattleViewLowerScreen_PollRotationInput(BtlvScd *lowerScreen, u8 *button);
void BattleViewLowerScreen_HideRotationScreen(BtlvScd *lowerScreen);

// The yes/no screen of a BattleViewInputYesNoParam, and its answer once it is given
void BattleViewLowerScreen_ShowYesNumber(BtlvScd *lowerScreen, void *param);
BOOL BattleViewLowerScreen_PollYesNumber(BtlvScd *lowerScreen, u32 *answer);

// Whether the player uses the keys, which the input sets; and ending the input at once (a forced quit)
u8 *BattleViewLowerScreen_GetKeyCursorFlag(BtlvScd *lowerScreen);
void BattleViewLowerScreen_ForceQuitInput(BtlvScd *lowerScreen);
BOOL BattleViewLowerScreen_IsForceQuitInputDone(BtlvScd *lowerScreen);

// The recorder screen of a BattleViewInputRecorderParam and its buttons
void BattleViewLowerScreen_ShowRecorderScreen(BtlvScd *lowerScreen, void *param);
u32 BattleViewLowerScreen_CheckRecorderInput(BtlvScd *lowerScreen);

// The type icons that the move screen can show, and their animations (named after BtlvInput's functions)
void BattleViewLowerScreen_SetTypeIconVisible(BtlvScd *lowerScreen, BOOL visible, int index, int sequence);
u32 BattleViewLowerScreen_GetTypeMask(BtlvScd *lowerScreen);
void BattleViewLowerScreen_StartTypeIconAnim(BtlvScd *lowerScreen, int index);

#endif // POKEBW2_BATTLE_VIEW_VIEW_LOWER_SCREEN_H
