#ifndef POKEBW2_BATTLE_VIEW_VIEW_LOWER_SCREEN_H
#define POKEBW2_BATTLE_VIEW_VIEW_LOWER_SCREEN_H

// Overlay 169's btlv_scd.c (named by the string "btlv_scd.c" it passes to GFL_HeapAllocate), the battle view's
// touch screen controller: it owns the BattleViewInput of overlay 168 (the battle's lower screen) and runs the command,
// move, rotation, target, yes/no and recorder screens on it for BattleViewCore (btlv_core.c), the only caller. The
// names are ours; swan has none for this file (its disassembly calls the two empty functions nullsub_34 and nullsub_33)

#include "types.h"
#include "battle/view/view_input.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// The cursor stops of btlv_input.c's target screen and their counts, by [pokemonIndex][range], for doubles and triples
extern const u8 BATTLE_VIEW_LOWER_SCREEN_TARGET_STOP_COUNTS_DOUBLE[2][15];
extern const u8 BATTLE_VIEW_LOWER_SCREEN_TARGET_STOP_COUNTS_TRIPLE[3][15];
extern const BattleViewInputKeyStop *BATTLE_VIEW_LOWER_SCREEN_TARGET_STOPS_DOUBLE[2][15];
extern const BattleViewInputKeyStop *BATTLE_VIEW_LOWER_SCREEN_TARGET_STOPS_TRIPLE[3][15];

// lowerScreenState is passed on to the input; the font is the one BattleViewCore made. The TCB manager is not used
BattleViewLowerScreen *BattleViewLowerScreen_Create(BattleViewCore *core, BattleMainModule *mainModule,
                                                    BattlePokemonCon *pokemonCon, TCBExManager *tcbManager, Font *font,
                                                    BattleClient *client, u32 lowerScreenState, HeapID heapId);
void BattleViewLowerScreen_Delete(BattleViewLowerScreen *lowerScreen);
// Creates the BattleViewInput and enables BG 4 of the lower screen
void BattleViewLowerScreen_CreateInput(BattleViewLowerScreen *lowerScreen);

// Fades the lower screen out and in; mode is passed to BattleViewInput_StartPaletteFade
void BattleViewLowerScreen_StartFadeOut(BattleViewLowerScreen *lowerScreen, u32 mode);
void BattleViewLowerScreen_StartFadeIn(BattleViewLowerScreen *lowerScreen);
BOOL BattleViewLowerScreen_IsFadeDone(BattleViewLowerScreen *lowerScreen);
// Empty, called when a fade out is done and right after a fade in starts
void BattleViewLowerScreen_OnFadeOutDone(BattleViewLowerScreen *lowerScreen);
void BattleViewLowerScreen_OnFadeInStart(BattleViewLowerScreen *lowerScreen);

// Goes back to the standby screen (no buttons), and does so only when another screen is shown
void BattleViewLowerScreen_ResetScreen(BattleViewLowerScreen *lowerScreen);
void BattleViewLowerScreen_ResetScreenIfShown(BattleViewLowerScreen *lowerScreen);
BOOL BattleViewLowerScreen_IsIdle(BattleViewLowerScreen *lowerScreen);

// The command screen of mon, which is the slot-th to choose this turn; the choice is the action's. The result is 0
// until the choice is made, then the command: 1 fight, 2 bag, 3 Pokémon, 4 run
void BattleViewLowerScreen_StartCommandSelect(BattleViewLowerScreen *lowerScreen, BattleMon *mon, u8 slot,
                                              u8 shooterEnergy, BattleAction *action);
// The same screen with the finger demo of the tutorial, whose result is 1 once it is done
void BattleViewLowerScreen_StartCommandDemo(BattleViewLowerScreen *lowerScreen, BattleMon *mon, u8 slot,
                                            BattleAction *action);
u32 BattleViewLowerScreen_GetCommandResult(BattleViewLowerScreen *lowerScreen);
// The move screen, and the same with the finger demo of the tutorial. They are done when BattleViewLowerScreen_IsDone
// says so
void BattleViewLowerScreen_StartMoveSelect(BattleViewLowerScreen *lowerScreen, BattleMon *mon, BattleAction *action);
void BattleViewLowerScreen_StartMoveDemo(BattleViewLowerScreen *lowerScreen, BattleMon *mon, BattleAction *action);
// The move screen of a rotation battle, with the moves of its three mons
void BattleViewLowerScreen_StartRotationSelect(BattleViewLowerScreen *lowerScreen, BattleViewSelectTargetParam *param,
                                               BattleAction *action);
// Goes back to the move screen that was started last, after the target screen was cancelled
void BattleViewLowerScreen_ResumeMoveSelect(BattleViewLowerScreen *lowerScreen);
BOOL BattleViewLowerScreen_IsDone(BattleViewLowerScreen *lowerScreen);
// The target screen of the move in action
void BattleViewLowerScreen_StartTargetSelect(BattleViewLowerScreen *lowerScreen, BattleMon *mon, BattleAction *action);
BOOL BattleViewLowerScreen_IsTargetSelectDone(BattleViewLowerScreen *lowerScreen);
// Whether the target was chosen and not cancelled
BOOL BattleViewLowerScreen_IsTargetChosen(BattleViewLowerScreen *lowerScreen);
// Drops the procedures that are running
void BattleViewLowerScreen_CancelProcs(BattleViewLowerScreen *lowerScreen);

// The rotation screen, and its input: the button pressed, if any
void BattleViewLowerScreen_ShowRotationScreen(BattleViewLowerScreen *lowerScreen, BattleViewInputRotationParam *param);
BOOL BattleViewLowerScreen_PollRotationInput(BattleViewLowerScreen *lowerScreen, u8 *button);
void BattleViewLowerScreen_HideRotationScreen(BattleViewLowerScreen *lowerScreen);

// The yes/no screen of a BattleViewInputYesNoParam, and its answer once it is given
void BattleViewLowerScreen_ShowYesNumber(BattleViewLowerScreen *lowerScreen, void *param);
BOOL BattleViewLowerScreen_PollYesNumber(BattleViewLowerScreen *lowerScreen, u32 *answer);

// Whether the player uses the keys, which the input sets; and ending the input at once (a forced quit)
u8 *BattleViewLowerScreen_GetKeyCursorFlag(BattleViewLowerScreen *lowerScreen);
void BattleViewLowerScreen_ForceQuitInput(BattleViewLowerScreen *lowerScreen);
BOOL BattleViewLowerScreen_IsForceQuitInputDone(BattleViewLowerScreen *lowerScreen);

// The recorder screen of a BattleViewInputRecorderParam and its buttons
void BattleViewLowerScreen_ShowRecorderScreen(BattleViewLowerScreen *lowerScreen, void *param);
u32 BattleViewLowerScreen_CheckRecorderInput(BattleViewLowerScreen *lowerScreen);

// The type icons that the move screen can show, and their animations (named after BattleViewInput's functions)
void BattleViewLowerScreen_SetTypeIconVisible(BattleViewLowerScreen *lowerScreen, BOOL visible, int index,
                                              int sequence);
u32 BattleViewLowerScreen_GetTypeMask(BattleViewLowerScreen *lowerScreen);
void BattleViewLowerScreen_StartTypeIconAnim(BattleViewLowerScreen *lowerScreen, int index);

#endif // POKEBW2_BATTLE_VIEW_VIEW_LOWER_SCREEN_H
