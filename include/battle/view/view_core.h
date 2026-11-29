#ifndef POKEBW2_BATTLE_VIEW_VIEW_CORE_H
#define POKEBW2_BATTLE_VIEW_VIEW_CORE_H

#include "types.h"
#include "battle/battle_action.h"
#include "battle/battle_pokemon_param.h"
#include "battle/select/select_party_list_main.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "struct_decls.h"

// How a BtlvStringParam's message is made (BattleViewCore_MakeString): a standard message
// (BattleString_FormatStdMessageArgs), a message about Pokémon (BattleString_FormatSetMessage), a UI string, a move's
// use, a message of learning a move, a yes/no choice, a trainer's win or lose line, a Pokéstar Studios movie's script
// and its movie's message
enum {
    BATTLE_VIEW_STRING_STD = 1,
    BATTLE_VIEW_STRING_SET,
    BATTLE_VIEW_STRING_UI,
    BATTLE_VIEW_STRING_MOVE,
    BATTLE_VIEW_STRING_LEARN,
    BATTLE_VIEW_STRING_YES_NUMBER,
    BATTLE_VIEW_STRING_TRAINER_WIN_LOSE,
    BATTLE_VIEW_STRING_MOVIE_SCRIPT,
    BATTLE_VIEW_STRING_MOVIE,
};

struct BtlvStringParam {
    u16 message;
    u8 mode;
    u8 type : 4;
    u8 count : 4;
    u32 args[9];
};

// The display commands with a procedure of their own (BattleViewCore_StartCommand), and none running
enum {
    BATTLE_VIEW_COMMAND_BATTLE_START,
    BATTLE_VIEW_COMMAND_CAPTURE_DEMO,
    BATTLE_VIEW_COMMAND_IDLE = 4,
};

// The battle's display: the BG, 2D and 3D systems, and the battle view and AI overlays
extern const BGSystemLCDConfig BATTLE_VIEW_LCD_CONFIG;
extern const CellActorSystemSetup BATTLE_VIEW_CELL_ACTOR_SETUP;
extern const BGSystemVRAMConfig BATTLE_VIEW_VRAM_CONFIG;

void BattleViewCore_InitSystem(HeapID heapId);
void BattleViewCore_ExitSystem(void);
void BattleViewCore_ResetGraphics(HeapID heapId);
void BattleViewCore_InitGraphics(HeapID heapId);
void BattleViewCore_ExitGraphics(void);

void BattleView_StringParam_Setup(BtlvStringParam *param, u32 type, u16 message);
void BattleView_StringParam_AddArg(BtlvStringParam *param, u32 arg);

typedef BOOL (*BattleViewMainProc)(BtlvCore *core, s32 *seq, void *work);

// Called while a message prints
typedef BOOL (*BattleViewMessageCallback)(u32 arg);

// A procedure of the battle display, which btlv_core.c and btlv_scu.c run the same way: init until it returns TRUE,
// then main
typedef BOOL (*BattleViewSubProcFn)(s32 *seq, void *arg);

typedef struct BattleViewSubProc {
    BattleViewSubProcFn init;
    BattleViewSubProcFn main;
    void *arg;
    s32 seq;
} BattleViewSubProc;

// The mons a target is chosen among, which the client fills, and the action the display fills in
struct BtlvSelectTargetParam {
    struct {
        BattleMon *mon;
        u8 selectable[4];
    } mons[3];
    BattleAction rotateAction;
    BattleAction action;
};

// btlv_scu.c, the message and command unit of the battle display
BtlvScu *BattleViewUpperScreen_Create(BtlvCore *core, BtlMainModule *mainModule, BtlPokeCon *pokemonCon,
                                      TCBExManager *tcbManager, Font *font, Font *smallFont, u8 clientId,
                                      HeapID heapId);
void BattleViewUpperScreen_Setup(BtlvScu *upperScreen);
void BattleViewUpperScreen_Delete(BtlvScu *upperScreen);
void BattleViewUpperScreen_RestoreBG3(const BtlvScu *upperScreen);
void BattleViewUpperScreen_StartEncounter(BtlvScu *upperScreen, BOOL recordPlay);
BOOL BattleViewUpperScreen_WaitEncounter(BtlvScu *upperScreen);
void BattleViewUpperScreen_PrintMessageAtOnce(BtlvScu *upperScreen, const StrBuf *stringBuffer);
void BattleViewUpperScreen_StartMessage(BtlvScu *upperScreen, const StrBuf *stringBuffer, u16 wait,
                                        BattleViewMessageCallback callback);
BOOL BattleViewUpperScreen_IsMessageFinished(BtlvScu *upperScreen);
BOOL BattleViewUpperScreen_WaitMessage(BtlvScu *upperScreen);
void BattleViewUpperScreen_StartMoveEffect(BtlvScu *upperScreen, u8 attackerPosition, u8 targetPosition, u16 move,
                                           s32 moveTarget, u32 variant, u8 effectParam2);
BOOL BattleViewUpperScreen_WaitMoveEffect(BtlvScu *upperScreen);
void BattleViewUpperScreen_StartDamage(BtlvScu *upperScreen, u8 pos, u16 move, BOOL immediate);
BOOL BattleViewUpperScreen_WaitDamage(BtlvScu *upperScreen);
void BattleViewUpperScreen_StartDamageEffect(BtlvScu *upperScreen, u8 pos, u16 move);
BOOL BattleViewUpperScreen_WaitDamageEffect(BtlvScu *upperScreen);
void BattleViewUpperScreen_StartFaint(BtlvScu *upperScreen, u8 pos, BOOL immediate);
BOOL BattleViewUpperScreen_WaitFaint(BtlvScu *upperScreen);
void BattleViewUpperScreen_ShowMon(BtlvScu *upperScreen, u8 pos);
BOOL BattleViewUpperScreen_WaitShowMon(BtlvScu *upperScreen);
void BattleViewUpperScreen_StartMemberOut(BtlvScu *upperScreen, u8 pos, u16 effect, BOOL immediate);
BOOL BattleViewUpperScreen_WaitMemberOut(BtlvScu *upperScreen);
void BattleViewUpperScreen_StartMemberIn(BtlvScu *upperScreen, u8 pos, u8 clientId, u8 slot, BOOL noEffect);
BOOL BattleViewUpperScreen_WaitMemberIn(BtlvScu *upperScreen);
void BattleViewUpperScreen_StartGaugeHP(BtlvScu *upperScreen, u8 pos, BOOL immediate);
BOOL BattleViewUpperScreen_WaitGaugeHP(BtlvScu *upperScreen);
void BattleViewUpperScreen_HideGaugePair(BtlvScu *upperScreen, u8 position1, u8 pos2);
BOOL BattleViewUpperScreen_ShowGaugePair(BtlvScu *upperScreen, u8 position1, u8 pos2);
void BattleViewUpperScreen_HideGauge(BtlvScu *upperScreen, u8 pos);
BOOL BattleViewUpperScreen_ShowGauge(BtlvScu *upperScreen, u8 pos);
void BattleViewUpperScreen_StartPositionCueEffect(BtlvScu *upperScreen, u8 viewPosition);
BOOL BattleViewUpperScreen_IsPositionCueEffectDone(BtlvScu *upperScreen, u8 viewPosition);
void BattleViewUpperScreen_StartChangeMon(BtlvScu *upperScreen, u8 pos, u32 immediate);
BOOL BattleViewUpperScreen_WaitChangeMon(BtlvScu *upperScreen);
void BattleViewUpperScreen_StartTransform(BtlvScu *upperScreen, u32 viewPosition, u32 targetViewPosition,
                                          BOOL immediate);
void BattleViewUpperScreen_StartChangeForm(BtlvScu *upperScreen, u32 viewPosition, BOOL immediate);
BOOL BattleViewUpperScreen_WaitChangeSprite(BtlvScu *upperScreen);
void BattleViewUpperScreen_StartMessageWindowHide(BtlvScu *upperScreen);
BOOL BattleViewUpperScreen_WaitMessageWindowHide(BtlvScu *upperScreen);
void BattleViewUpperScreen_StartAbilityWindowShow(BtlvScu *upperScreen, u8 pos, BOOL flash);
BOOL BattleViewUpperScreen_WaitAbilityWindowShow(BtlvScu *upperScreen, u8 pos);
void BattleViewUpperScreen_StartAbilityWindowHide(BtlvScu *upperScreen, u8 pos);
BOOL BattleViewUpperScreen_WaitAbilityWindowHide(BtlvScu *upperScreen, u8 pos);
void BattleViewUpperScreen_StartAbilityWindowChange(BtlvScu *upperScreen, u8 pos);
BOOL BattleViewUpperScreen_WaitAbilityWindowChange(BtlvScu *upperScreen, u8 pos);
void BattleViewUpperScreen_StartWaitMessage(BtlvScu *upperScreen);
BOOL BattleViewUpperScreen_WaitWaitMessage(BtlvScu *upperScreen);
void BattleViewUpperScreen_HideWaitMessage(BtlvScu *upperScreen);
void BattleViewUpperScreen_StartFadeOut(BtlvScu *upperScreen);
void BattleViewUpperScreen_StartFadeIn(BtlvScu *upperScreen);
BOOL BattleViewUpperScreen_IsFadeDone(BtlvScu *upperScreen);
void BattleViewUpperScreen_StartLevelUpWindowOpen(BtlvScu *upperScreen, BattleMon *mon,
                                                  const BattleMonLevelUp *levelUp);
BOOL BattleViewUpperScreen_WaitLevelUpWindowOpen(BtlvScu *upperScreen);
void BattleViewUpperScreen_StartLevelUpWindowStats(BtlvScu *upperScreen);
BOOL BattleViewUpperScreen_WaitLevelUpWindowStats(BtlvScu *upperScreen);
void BattleViewUpperScreen_StartLevelUpWindowClose(BtlvScu *upperScreen);
BOOL BattleViewUpperScreen_WaitLevelUpWindowClose(BtlvScu *upperScreen);

BtlvCore *BattleViewCore_Create(BtlMainModule *mainModule, BtlClient *client, BtlPokeCon *pokemonCon,
                                u32 commCompetitor, HeapID heapId);
void BattleViewCore_ResetGraphics(HeapID heapId);
void BattleViewCore_Delete(BtlvCore *viewCore);

void BattleViewCore_Update(BtlvCore *viewCore);

void BattleViewCore_StartCommand(BtlvCore *core, u32 cmd);
BOOL BattleViewCore_WaitCommand(BtlvCore *core);
void *BattleViewCore_GetWork(BtlvCore *core, u32 size);
BOOL BattleViewCore_CommandBattleStart(BtlvCore *core, s32 *seq, void *work);
BOOL BattleViewCore_CommandCaptureDemo(BtlvCore *core, s32 *seq, void *work);
BattleMon *BattleViewCore_GetMonAtViewPosition(BtlvCore *core, u32 index);
BOOL BattleViewCore_ProcCommandSelect(BtlvCore *core, s32 *seq, void *work);
BOOL BattleViewCore_ProcTargetSelect(BtlvCore *core, s32 *seq, void *work);
void BattleViewCore_SetMainProc(BtlvCore *core, BattleViewMainProc proc);
void BattleViewCore_ClearMainProc(BtlvCore *core);
BOOL BattleViewCore_RunMainProc(BtlvCore *core);
void BattleViewCore_StartCommandSelect(BtlvCore *core, BattleMon *mon, u32 laterMon, BattleAction *action);
void BattleViewCore_StopCommandSelect(BtlvCore *core);
// What the player picked on the command screen, BTLV_COMMAND_* (NONE while it waits)
enum {
    BATTLE_VIEW_COMMAND_NONE,
    BATTLE_VIEW_COMMAND_FIGHT,
    BATTLE_VIEW_COMMAND_BAG,
    BATTLE_VIEW_COMMAND_POKEMON,
    BATTLE_VIEW_COMMAND_RUN,
};

u32 BattleViewCore_WaitCommandSelect(BtlvCore *core);
void BattleViewCore_StartMoveSelect(BtlvCore *core, BattleMon *mon, BattleAction *action);
void BattleViewCore_StartRotationSelect(BtlvCore *core, BtlvSelectTargetParam *param, BattleAction *action);
void BattleViewCore_ResumeMoveSelect(BtlvCore *core);
BOOL BattleViewCore_ProcWaitSelect(BtlvCore *core, s32 *seq, void *work);
void BattleViewCore_StopMoveSelect(BtlvCore *core);
BOOL BattleViewCore_WaitMoveSelect(BtlvCore *core);
void BattleViewCore_StartTargetSelect(BtlvCore *core, BattleMon *mon, BattleAction *action);
// Whether the target screen is done: a target chosen, or back to the moves (NONE while it waits)
enum {
    BATTLE_VIEW_TARGET_SELECT_NONE,
    BATTLE_VIEW_TARGET_SELECT_CHOSEN,
    BATTLE_VIEW_TARGET_SELECT_BACK,
};

u32 BattleViewCore_WaitTargetSelect(BtlvCore *core);
void BattleViewCore_StopTargetSelect(BtlvCore *core);
void BattleViewCore_CancelSelect(BtlvCore *core);
void BattleViewCore_ResetScreenIfShown(BtlvCore *core);
void BattleViewCore_ResetScreen(BtlvCore *core);
BOOL BattleViewCore_IsScreenIdle(BtlvCore *core);
BOOL BattleViewCore_CanPlayListSE(BtlvCore *core);
void BattleViewCore_SetupPokemonListParam(BtlvCore *core, BattlePartyListParam *param, u8 mode, u8 partyIndex,
                                          u32 move);
void BattleClientCommand_StartPokemonList(BtlvCore *core, const BtlvPokeListCmd *cmd, s32 partyIndex, u16 move,
                                          BtlvPokeSelectParam *select);
void BattleClientCommand_QuitPokemonSelect(BtlvCore *core);
BOOL BattleClientCommand_WaitPokemonSelect(BtlvCore *core);
void BattleClientCommand_StartMoveInfoView(BtlvCore *core, u8 partyIndex, u8 slot);
void BattleClientCommand_StartItemSelect(BtlvCore *core, u32 mode, u8 shooterEnergy, u8 shooterSpent, u8 canUseItems,
                                         u8 targetHiding);
void BattleViewCore_QuitItemSelect(BtlvCore *core);
BOOL BattleViewCore_WaitItemSelect(BtlvCore *core);
u16 BattleViewCore_GetSelectedItem(BtlvCore *core);
u8 BattleViewCore_GetItemCost(BtlvCore *core);
u8 BattleViewCore_GetSelectedPartyIndex(BtlvCore *core);
u8 BattleViewCore_GetSelectedMoveSlot(BtlvCore *core);
void BattleViewCore_SaveBagCursor(BtlvCore *core);
void BattleViewCore_StartScenario(BtlvCore *core, u32 scene);
void BattleViewCore_QuitScenario(BtlvCore *core);
BOOL BattleViewCore_WaitScenario(BtlvCore *core);
void BattleViewCore_StartChoice(BtlvCore *core);
void BattleViewCore_SetupChoice(BtlvCore *core, u32 count, u32 *result);
void BattleViewCore_SetChoiceString(BtlvCore *core, u32 index, StrBuf *value);
BOOL BattleViewCore_WaitChoice(BtlvCore *core);
void BattleViewCore_StartMoveEffect(BtlvCore *core, u8 attackerPosition, u8 targetPosition, u16 move, s32 moveTarget,
                                    u32 variant, u8 effectParam2);
BOOL BattleViewCore_WaitMoveEffect(BtlvCore *core);
void BattleViewCore_StartDamage(BtlvCore *core, u16 move, u8 pos, u8 type);
BOOL BattleViewCore_WaitDamage(BtlvCore *core);
BOOL BattleViewCore_ProcDamage(s32 *seq, void *arg);
void BattleViewCore_StartDamageEffect(BtlvCore *core, u16 move, u8 pos, u32 type);
BOOL BattleViewCore_WaitDamageEffect(BtlvCore *core);
BOOL BattleViewCore_ProcDamageEffect(s32 *seq, void *arg);
void BattleViewCore_StartMultiDamage(BtlvCore *core, u16 count, u32 type, const u8 *monIds, u16 move);
BOOL BattleViewCore_WaitMultiDamage(BtlvCore *core);
void BattleViewCore_PlayDamageSE(BtlvCore *core, u32 type);
void BattleViewCore_SetMonVisible(BtlvCore *core, u8 pos, u32 visible);
void BattleViewCore_StartGaugeHP(BtlvCore *core, u8 pos);
BOOL BattleViewCore_WaitGaugeHP(BtlvCore *core);
void BattleViewCore_StartPositionEffect(BtlvCore *core, u32 pos, u16 effect);
BOOL BattleViewCore_WaitPositionEffect(BtlvCore *core);
void BattleViewCore_StartAtkDefEffect(BtlvCore *core, u32 atkPosition, u32 defPosition, u16 effect);
BOOL BattleViewCore_WaitAtkDefEffect(BtlvCore *core);
void BattleViewCore_StartFaint(BtlvCore *core, u8 pos);
BOOL BattleViewCore_WaitFaint(BtlvCore *core);
void BattleViewCore_StartShowMon(BtlvCore *core, u8 pos);
BOOL BattleViewCore_WaitShowMon(BtlvCore *core);
void BattleViewCore_StartSwitchOut(BtlvCore *core, u8 pos, u16 effect);
BOOL BattleViewCore_WaitSwitchOut(BtlvCore *core);
void BattleViewCore_StartSwitchIn(BtlvCore *core, u8 pos, u8 clientId, u8 slot);
BOOL BattleViewCore_WaitSwitchIn(BtlvCore *core);
BOOL BattleViewCore_ProcSwitchIn(s32 *seq, void *arg);
void BattleViewCore_MakeString(const BtlvStringParam *param, StrBuf *stringBuffer);
void BattleViewCore_CopyMessageString(BtlvCore *core, const StrBuf *src);
void BattleViewCore_MakeMessage(BtlvCore *core, const BtlvStringParam *param);
void BattleViewCore_StartMadeMessage(BtlvCore *core);
void BattleViewCore_StartMessage(BtlvCore *core, const BtlvStringParam *param);
void BattleViewCore_StartMessageCallback(BtlvCore *core, const BtlvStringParam *param,
                                         BattleViewMessageCallback callback);
void BattleViewCore_PrintMessage(BtlvCore *core, const BtlvStringParam *param);
void BattleViewCore_StartMessageStd(BtlvCore *core, u16 message, const u32 *args);
void BattleViewCore_StartMessageSet(BtlvCore *core, u16 message, const u32 *args);
BOOL BattleViewCore_StartMessageTrainer(BtlvCore *core, u32 trainerId, u32 messageId);
void BattleViewCore_StartMessageMove(BtlvCore *core, u8 monId, u16 move);
BOOL BattleViewCore_WaitMessage(BtlvCore *core);
BOOL BattleViewCore_IsMessageJustDone(BtlvCore *core);
void BattleViewCore_StartMessageString(BtlvCore *core, const StrBuf *stringBuffer, u16 wait,
                                       BattleViewMessageCallback callback);
void BattleViewCore_PrintMessageString(BtlvCore *core, const StrBuf *stringBuffer);
void BattleViewCore_ShowAbilityWindow(BtlvCore *core, u8 pos, BOOL flash);
BOOL BattleViewCore_WaitShowAbilityWindow(BtlvCore *core, u8 pos);
void BattleViewCore_HideAbilityWindow(BtlvCore *core, u8 pos);
BOOL BattleViewCore_WaitHideAbilityWindow(BtlvCore *core, u8 pos);
void BattleViewCore_UpdateAbilityWindow(BtlvCore *core, u8 pos);
BOOL BattleViewCore_WaitUpdateAbilityWindow(BtlvCore *core, u8 pos);
void BattleViewCore_StartRankDownEffect(BtlvCore *core, u32 pos);
void BattleViewCore_StartRankUpEffect(BtlvCore *core, u32 pos);
BOOL BattleViewCore_WaitRankEffect(BtlvCore *core, u32 pos);
void BattleViewCore_StartWaitMessage(BtlvCore *core);
BOOL BattleViewCore_IsWaitMessageDone(BtlvCore *core);
void BattleViewCore_EndWaitMessage(BtlvCore *core);
void BattleViewCore_StartUseItemEffect(BtlvCore *core, u8 pos);
BOOL BattleViewCore_WaitUseItemEffect(BtlvCore *core, u8 pos);
void BattleViewCore_StartIllusionBreak(BtlvCore *core, u8 pos, u32 skip);
BOOL BattleViewCore_WaitIllusionBreak(BtlvCore *core);
void BattleViewCore_StartFormChange(BtlvCore *core, u32 pos);
BOOL BattleViewCore_WaitFormChange(BtlvCore *core);
void BattleViewCore_StartTransform(BtlvCore *core, u32 pos, u32 targetPosition);
BOOL BattleViewCore_WaitTransform(BtlvCore *core);
void BattleViewCore_StartHideMessageWindow(BtlvCore *core);
BOOL BattleViewCore_WaitHideMessageWindow(BtlvCore *core);
void BattleViewCore_StartSwapPokemon(BtlvCore *core, u8 clientId, u8 viewPosition1, u8 viewPosition2, u8 slot1,
                                     u8 slot2);
BOOL BattleViewCore_WaitSwapPokemon(BtlvCore *core);
BOOL BattleViewCore_ProcSwapPokemon(s32 *seq, void *arg);
void BattleViewCore_ShowRotationScreen(BtlvCore *core, u8 dir);
BOOL BattleViewCore_PollRotationInput(BtlvCore *core, u8 *out);
void BattleViewCore_HideRotationScreen(BtlvCore *core);
void BattleViewCore_StartRotation(BtlvCore *core, u8 clientId, u8 dir);
BOOL BattleViewCore_WaitRotation(BtlvCore *core);
BOOL BattleViewCore_ProcRotation(s32 *seq, void *arg);
void BattleViewCore_ShowYesNumber(BtlvCore *core, const BtlvStringParam *yes, const BtlvStringParam *no, u32 canCancel);
BOOL BattleViewCore_PollYesNumber(BtlvCore *core, u32 *answer);
void BattleViewCore_StartForgetMoveSelect(BtlvCore *core, u8 partyIndex, u16 move);
BOOL BattleViewCore_WaitForgetMoveSelect(BtlvCore *core, u8 *slot);
void BattleViewCore_StartLevelUpWindow(BtlvCore *core, BattleMon *mon, const BattleMonLevelUp *levelUp);
BOOL BattleViewCore_WaitLevelUpWindow(BtlvCore *core);
void BattleViewCore_StartLevelUpStats(BtlvCore *core);
BOOL BattleViewCore_WaitLevelUpStats(BtlvCore *core);
void BattleViewCore_StartCloseLevelUpWindow(BtlvCore *core);
BOOL BattleViewCore_WaitCloseLevelUpWindow(BtlvCore *core);
void BattleViewCore_StartFadeOut(BtlvCore *core);
BOOL BattleViewCore_WaitFadeOut(BtlvCore *core);
void BattleViewCore_StartFadeIn(BtlvCore *core);
BOOL BattleViewCore_WaitFadeIn(BtlvCore *core);
void BattleClientCommand_ForceQuitInputNotify(BtlvCore *core);
BOOL BattleClientCommand_ForceQuitInputWait(BtlvCore *core);
// The recorder's buttons during a playback: the previous chapter, the next one, and quit
enum {
    BATTLE_VIEW_RECORDER_PREVIOUS,
    BATTLE_VIEW_RECORDER_NEXT,
    BATTLE_VIEW_RECORDER_QUIT,
};

u32 BattleViewCore_CheckRecorderInput(BtlvCore *core);
void BattleViewCore_ShowRecorderChapter(BtlvCore *core, u16 chapter, u16 targetChapter);
void BattleViewCore_ShowRecorderSkipping(BtlvCore *core, u16 chapter);
void BattleViewCore_ShowRecorderMessage(BtlvCore *core, u32 chapter, u32 mode);
void BattleViewCore_PlaySE(BtlvCore *core, u32 se);
void BattleView_StringParam_SetWait(BtlvStringParam *param, u8 mode);
void BattleViewCore_SetCellActorGauge(BtlvCore *core, u32 count, u32 pos);
void BattleViewCore_ShowCellActorPopup(BtlvCore *core, u32 number);
BOOL BattleViewCore_IsCellActorPopupShowing(BtlvCore *core);
void BattleViewCore_SetTypeIconVisible(BtlvCore *core, u32 visible, u32 index, u32 sequence);
u32 BattleViewCore_GetTypeMask(BtlvCore *core);
void BattleViewCore_StartTypeIconAnim(BtlvCore *core, u32 index);

#endif // POKEBW2_BATTLE_VIEW_VIEW_CORE_H
