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

// How a BattleViewStringParam's message is made (BattleViewCore_MakeString): a standard message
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

struct BattleViewStringParam {
    u16 message;
    u8 mode;
    u8 type : 4;
    u8 count : 4;
    u32 args[9];
};

// The display commands with a procedure of their own (BattleViewCore_StartCommand), and none running
// 2 and 3 have no command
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

void BattleView_StringParam_Setup(BattleViewStringParam *param, u32 type, u16 message);
void BattleView_StringParam_AddArg(BattleViewStringParam *param, u32 arg);

typedef BOOL (*BattleViewMainProc)(BattleViewCore *core, s32 *seq, void *work);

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
struct BattleViewSelectTargetParam {
    struct {
        BattleMon *mon;
        u8 selectable[4];
    } mons[3];
    BattleAction rotateAction;
    BattleAction action;
};

// btlv_scu.c, the message and command unit of the battle display
BattleViewUpperScreen *BattleViewUpperScreen_Create(BattleViewCore *core, BattleMainModule *mainModule,
                                                    BattlePokemonCon *pokemonCon, TCBExManager *tcbManager, Font *font,
                                                    Font *smallFont, u8 clientId, HeapID heapId);
void BattleViewUpperScreen_Setup(BattleViewUpperScreen *upperScreen);
void BattleViewUpperScreen_Delete(BattleViewUpperScreen *upperScreen);
void BattleViewUpperScreen_RestoreBG3(const BattleViewUpperScreen *upperScreen);
void BattleViewUpperScreen_StartEncounter(BattleViewUpperScreen *upperScreen, BOOL recordPlay);
BOOL BattleViewUpperScreen_WaitEncounter(BattleViewUpperScreen *upperScreen);
void BattleViewUpperScreen_PrintMessageAtOnce(BattleViewUpperScreen *upperScreen, const StringBuf *stringBuffer);
void BattleViewUpperScreen_StartMessage(BattleViewUpperScreen *upperScreen, const StringBuf *stringBuffer, u16 wait,
                                        BattleViewMessageCallback callback);
BOOL BattleViewUpperScreen_IsMessageFinished(BattleViewUpperScreen *upperScreen);
BOOL BattleViewUpperScreen_WaitMessage(BattleViewUpperScreen *upperScreen);
void BattleViewUpperScreen_StartMoveEffect(BattleViewUpperScreen *upperScreen, u8 attackerPosition, u8 targetPosition,
                                           u16 move, s32 moveTarget, u32 variant, u8 effectParam2);
BOOL BattleViewUpperScreen_WaitMoveEffect(BattleViewUpperScreen *upperScreen);
void BattleViewUpperScreen_StartDamage(BattleViewUpperScreen *upperScreen, u8 pos, u16 move, BOOL immediate);
BOOL BattleViewUpperScreen_WaitDamage(BattleViewUpperScreen *upperScreen);
void BattleViewUpperScreen_StartDamageEffect(BattleViewUpperScreen *upperScreen, u8 pos, u16 move);
BOOL BattleViewUpperScreen_WaitDamageEffect(BattleViewUpperScreen *upperScreen);
void BattleViewUpperScreen_StartFaint(BattleViewUpperScreen *upperScreen, u8 pos, BOOL immediate);
BOOL BattleViewUpperScreen_WaitFaint(BattleViewUpperScreen *upperScreen);
void BattleViewUpperScreen_ShowMon(BattleViewUpperScreen *upperScreen, u8 pos);
BOOL BattleViewUpperScreen_WaitShowMon(BattleViewUpperScreen *upperScreen);
void BattleViewUpperScreen_StartMemberOut(BattleViewUpperScreen *upperScreen, u8 pos, u16 effect, BOOL immediate);
BOOL BattleViewUpperScreen_WaitMemberOut(BattleViewUpperScreen *upperScreen);
void BattleViewUpperScreen_StartMemberIn(BattleViewUpperScreen *upperScreen, u8 pos, u8 clientId, u8 slot,
                                         BOOL noEffect);
BOOL BattleViewUpperScreen_WaitMemberIn(BattleViewUpperScreen *upperScreen);
void BattleViewUpperScreen_StartGaugeHP(BattleViewUpperScreen *upperScreen, u8 pos, BOOL immediate);
BOOL BattleViewUpperScreen_WaitGaugeHP(BattleViewUpperScreen *upperScreen);
void BattleViewUpperScreen_HideGaugePair(BattleViewUpperScreen *upperScreen, u8 position1, u8 pos2);
BOOL BattleViewUpperScreen_ShowGaugePair(BattleViewUpperScreen *upperScreen, u8 position1, u8 pos2);
void BattleViewUpperScreen_HideGauge(BattleViewUpperScreen *upperScreen, u8 pos);
BOOL BattleViewUpperScreen_ShowGauge(BattleViewUpperScreen *upperScreen, u8 pos);
void BattleViewUpperScreen_StartPositionCueEffect(BattleViewUpperScreen *upperScreen, u8 viewPosition);
BOOL BattleViewUpperScreen_IsPositionCueEffectDone(BattleViewUpperScreen *upperScreen, u8 viewPosition);
void BattleViewUpperScreen_StartChangeMon(BattleViewUpperScreen *upperScreen, u8 pos, u32 immediate);
BOOL BattleViewUpperScreen_WaitChangeMon(BattleViewUpperScreen *upperScreen);
void BattleViewUpperScreen_StartTransform(BattleViewUpperScreen *upperScreen, u32 viewPosition, u32 targetViewPosition,
                                          BOOL immediate);
void BattleViewUpperScreen_StartChangeForm(BattleViewUpperScreen *upperScreen, u32 viewPosition, BOOL immediate);
BOOL BattleViewUpperScreen_WaitChangeSprite(BattleViewUpperScreen *upperScreen);
void BattleViewUpperScreen_StartMessageWindowHide(BattleViewUpperScreen *upperScreen);
BOOL BattleViewUpperScreen_WaitMessageWindowHide(BattleViewUpperScreen *upperScreen);
void BattleViewUpperScreen_StartAbilityWindowShow(BattleViewUpperScreen *upperScreen, u8 pos, BOOL flash);
BOOL BattleViewUpperScreen_WaitAbilityWindowShow(BattleViewUpperScreen *upperScreen, u8 pos);
void BattleViewUpperScreen_StartAbilityWindowHide(BattleViewUpperScreen *upperScreen, u8 pos);
BOOL BattleViewUpperScreen_WaitAbilityWindowHide(BattleViewUpperScreen *upperScreen, u8 pos);
void BattleViewUpperScreen_StartAbilityWindowChange(BattleViewUpperScreen *upperScreen, u8 pos);
BOOL BattleViewUpperScreen_WaitAbilityWindowChange(BattleViewUpperScreen *upperScreen, u8 pos);
void BattleViewUpperScreen_StartWaitMessage(BattleViewUpperScreen *upperScreen);
BOOL BattleViewUpperScreen_WaitWaitMessage(BattleViewUpperScreen *upperScreen);
void BattleViewUpperScreen_HideWaitMessage(BattleViewUpperScreen *upperScreen);
void BattleViewUpperScreen_StartFadeOut(BattleViewUpperScreen *upperScreen);
void BattleViewUpperScreen_StartFadeIn(BattleViewUpperScreen *upperScreen);
BOOL BattleViewUpperScreen_IsFadeDone(BattleViewUpperScreen *upperScreen);
void BattleViewUpperScreen_StartLevelUpWindowOpen(BattleViewUpperScreen *upperScreen, BattleMon *mon,
                                                  const BattleMonLevelUp *levelUp);
BOOL BattleViewUpperScreen_WaitLevelUpWindowOpen(BattleViewUpperScreen *upperScreen);
void BattleViewUpperScreen_StartLevelUpWindowStats(BattleViewUpperScreen *upperScreen);
BOOL BattleViewUpperScreen_WaitLevelUpWindowStats(BattleViewUpperScreen *upperScreen);
void BattleViewUpperScreen_StartLevelUpWindowClose(BattleViewUpperScreen *upperScreen);
BOOL BattleViewUpperScreen_WaitLevelUpWindowClose(BattleViewUpperScreen *upperScreen);

BattleViewCore *BattleViewCore_Create(BattleMainModule *mainModule, BattleClient *client, BattlePokemonCon *pokemonCon,
                                      u32 commCompetitor, HeapID heapId);
void BattleViewCore_ResetGraphics(HeapID heapId);
void BattleViewCore_Delete(BattleViewCore *viewCore);

void BattleViewCore_Update(BattleViewCore *viewCore);

void BattleViewCore_StartCommand(BattleViewCore *core, u32 cmd);
BOOL BattleViewCore_WaitCommand(BattleViewCore *core);
void *BattleViewCore_GetWork(BattleViewCore *core, u32 size);
BOOL BattleViewCore_CommandBattleStart(BattleViewCore *core, s32 *seq, void *work);
BOOL BattleViewCore_CommandCaptureDemo(BattleViewCore *core, s32 *seq, void *work);
BattleMon *BattleViewCore_GetMonAtViewPosition(BattleViewCore *core, u32 index);
BOOL BattleViewCore_ProcCommandSelect(BattleViewCore *core, s32 *seq, void *work);
BOOL BattleViewCore_ProcTargetSelect(BattleViewCore *core, s32 *seq, void *work);
void BattleViewCore_SetMainProc(BattleViewCore *core, BattleViewMainProc proc);
void BattleViewCore_ClearMainProc(BattleViewCore *core);
BOOL BattleViewCore_RunMainProc(BattleViewCore *core);
void BattleViewCore_StartCommandSelect(BattleViewCore *core, BattleMon *mon, u32 laterMon, BattleAction *action);
void BattleViewCore_StopCommandSelect(BattleViewCore *core);
// What the player picked on the command screen, BTLV_COMMAND_* (NONE while it waits)
enum {
    BATTLE_VIEW_COMMAND_NONE,
    BATTLE_VIEW_COMMAND_FIGHT,
    BATTLE_VIEW_COMMAND_BAG,
    BATTLE_VIEW_COMMAND_POKEMON,
    BATTLE_VIEW_COMMAND_RUN,
};

u32 BattleViewCore_WaitCommandSelect(BattleViewCore *core);
void BattleViewCore_StartMoveSelect(BattleViewCore *core, BattleMon *mon, BattleAction *action);
void BattleViewCore_StartRotationSelect(BattleViewCore *core, BattleViewSelectTargetParam *param, BattleAction *action);
void BattleViewCore_ResumeMoveSelect(BattleViewCore *core);
BOOL BattleViewCore_ProcWaitSelect(BattleViewCore *core, s32 *seq, void *work);
void BattleViewCore_StopMoveSelect(BattleViewCore *core);
BOOL BattleViewCore_WaitMoveSelect(BattleViewCore *core);
void BattleViewCore_StartTargetSelect(BattleViewCore *core, BattleMon *mon, BattleAction *action);
// Whether the target screen is done: a target chosen, or back to the moves (NONE while it waits)
enum {
    BATTLE_VIEW_TARGET_SELECT_NONE,
    BATTLE_VIEW_TARGET_SELECT_CHOSEN,
    BATTLE_VIEW_TARGET_SELECT_BACK,
};

u32 BattleViewCore_WaitTargetSelect(BattleViewCore *core);
void BattleViewCore_StopTargetSelect(BattleViewCore *core);
void BattleViewCore_CancelSelect(BattleViewCore *core);
void BattleViewCore_ResetScreenIfShown(BattleViewCore *core);
void BattleViewCore_ResetScreen(BattleViewCore *core);
BOOL BattleViewCore_IsScreenIdle(BattleViewCore *core);
BOOL BattleViewCore_CanPlayListSE(BattleViewCore *core);
void BattleViewCore_SetupPokemonListParam(BattleViewCore *core, BattlePartyListParam *param, u8 mode, u8 partyIndex,
                                          u32 move);
void BattleClientCommand_StartPokemonList(BattleViewCore *core, const BattleViewPokemonListCommand *cmd, s32 partyIndex,
                                          u16 move, BattleViewPokemonSelectParam *select);
void BattleClientCommand_QuitPokemonSelect(BattleViewCore *core);
BOOL BattleClientCommand_WaitPokemonSelect(BattleViewCore *core);
void BattleClientCommand_StartMoveInfoView(BattleViewCore *core, u8 partyIndex, u8 slot);
void BattleClientCommand_StartItemSelect(BattleViewCore *core, u32 mode, u8 shooterEnergy, u8 shooterSpent,
                                         u8 canUseItems, u8 targetHiding);
void BattleViewCore_QuitItemSelect(BattleViewCore *core);
BOOL BattleViewCore_WaitItemSelect(BattleViewCore *core);
u16 BattleViewCore_GetSelectedItem(BattleViewCore *core);
u8 BattleViewCore_GetItemCost(BattleViewCore *core);
u8 BattleViewCore_GetSelectedPartyIndex(BattleViewCore *core);
u8 BattleViewCore_GetSelectedMoveSlot(BattleViewCore *core);
void BattleViewCore_SaveBagCursor(BattleViewCore *core);
void BattleViewCore_StartScenario(BattleViewCore *core, u32 scene);
void BattleViewCore_QuitScenario(BattleViewCore *core);
BOOL BattleViewCore_WaitScenario(BattleViewCore *core);
void BattleViewCore_StartChoice(BattleViewCore *core);
void BattleViewCore_SetupChoice(BattleViewCore *core, u32 count, u32 *result);
void BattleViewCore_SetChoiceString(BattleViewCore *core, u32 index, StringBuf *value);
BOOL BattleViewCore_WaitChoice(BattleViewCore *core);
void BattleViewCore_StartMoveEffect(BattleViewCore *core, u8 attackerPosition, u8 targetPosition, u16 move,
                                    s32 moveTarget, u32 variant, u8 effectParam2);
BOOL BattleViewCore_WaitMoveEffect(BattleViewCore *core);
void BattleViewCore_StartDamage(BattleViewCore *core, u16 move, u8 pos, u8 type);
BOOL BattleViewCore_WaitDamage(BattleViewCore *core);
BOOL BattleViewCore_ProcDamage(s32 *seq, void *arg);
void BattleViewCore_StartDamageEffect(BattleViewCore *core, u16 move, u8 pos, u32 type);
BOOL BattleViewCore_WaitDamageEffect(BattleViewCore *core);
BOOL BattleViewCore_ProcDamageEffect(s32 *seq, void *arg);
void BattleViewCore_StartMultiDamage(BattleViewCore *core, u16 count, u32 type, const u8 *monIds, u16 move);
BOOL BattleViewCore_WaitMultiDamage(BattleViewCore *core);
void BattleViewCore_PlayDamageSE(BattleViewCore *core, u32 type);
void BattleViewCore_SetMonVisible(BattleViewCore *core, u8 pos, u32 visible);
void BattleViewCore_StartGaugeHP(BattleViewCore *core, u8 pos);
BOOL BattleViewCore_WaitGaugeHP(BattleViewCore *core);
void BattleViewCore_StartPositionEffect(BattleViewCore *core, u32 pos, u16 effect);
BOOL BattleViewCore_WaitPositionEffect(BattleViewCore *core);
void BattleViewCore_StartAtkDefEffect(BattleViewCore *core, u32 atkPosition, u32 defPosition, u16 effect);
BOOL BattleViewCore_WaitAtkDefEffect(BattleViewCore *core);
void BattleViewCore_StartFaint(BattleViewCore *core, u8 pos);
BOOL BattleViewCore_WaitFaint(BattleViewCore *core);
void BattleViewCore_StartShowMon(BattleViewCore *core, u8 pos);
BOOL BattleViewCore_WaitShowMon(BattleViewCore *core);
void BattleViewCore_StartSwitchOut(BattleViewCore *core, u8 pos, u16 effect);
BOOL BattleViewCore_WaitSwitchOut(BattleViewCore *core);
void BattleViewCore_StartSwitchIn(BattleViewCore *core, u8 pos, u8 clientId, u8 slot);
BOOL BattleViewCore_WaitSwitchIn(BattleViewCore *core);
BOOL BattleViewCore_ProcSwitchIn(s32 *seq, void *arg);
void BattleViewCore_MakeString(const BattleViewStringParam *param, StringBuf *stringBuffer);
void BattleViewCore_CopyMessageString(BattleViewCore *core, const StringBuf *src);
void BattleViewCore_MakeMessage(BattleViewCore *core, const BattleViewStringParam *param);
void BattleViewCore_StartMadeMessage(BattleViewCore *core);
void BattleViewCore_StartMessage(BattleViewCore *core, const BattleViewStringParam *param);
void BattleViewCore_StartMessageCallback(BattleViewCore *core, const BattleViewStringParam *param,
                                         BattleViewMessageCallback callback);
void BattleViewCore_PrintMessage(BattleViewCore *core, const BattleViewStringParam *param);
void BattleViewCore_StartMessageStd(BattleViewCore *core, u16 message, const u32 *args);
void BattleViewCore_StartMessageSet(BattleViewCore *core, u16 message, const u32 *args);
BOOL BattleViewCore_StartMessageTrainer(BattleViewCore *core, u32 trainerId, u32 messageId);
void BattleViewCore_StartMessageMove(BattleViewCore *core, u8 monId, u16 move);
BOOL BattleViewCore_WaitMessage(BattleViewCore *core);
BOOL BattleViewCore_IsMessageJustDone(BattleViewCore *core);
void BattleViewCore_StartMessageString(BattleViewCore *core, const StringBuf *stringBuffer, u16 wait,
                                       BattleViewMessageCallback callback);
void BattleViewCore_PrintMessageString(BattleViewCore *core, const StringBuf *stringBuffer);
void BattleViewCore_ShowAbilityWindow(BattleViewCore *core, u8 pos, BOOL flash);
BOOL BattleViewCore_WaitShowAbilityWindow(BattleViewCore *core, u8 pos);
void BattleViewCore_HideAbilityWindow(BattleViewCore *core, u8 pos);
BOOL BattleViewCore_WaitHideAbilityWindow(BattleViewCore *core, u8 pos);
void BattleViewCore_UpdateAbilityWindow(BattleViewCore *core, u8 pos);
BOOL BattleViewCore_WaitUpdateAbilityWindow(BattleViewCore *core, u8 pos);
void BattleViewCore_StartRankDownEffect(BattleViewCore *core, u32 pos);
void BattleViewCore_StartRankUpEffect(BattleViewCore *core, u32 pos);
BOOL BattleViewCore_WaitRankEffect(BattleViewCore *core, u32 pos);
void BattleViewCore_StartWaitMessage(BattleViewCore *core);
BOOL BattleViewCore_IsWaitMessageDone(BattleViewCore *core);
void BattleViewCore_EndWaitMessage(BattleViewCore *core);
void BattleViewCore_StartUseItemEffect(BattleViewCore *core, u8 pos);
BOOL BattleViewCore_WaitUseItemEffect(BattleViewCore *core, u8 pos);
void BattleViewCore_StartIllusionBreak(BattleViewCore *core, u8 pos, u32 skip);
BOOL BattleViewCore_WaitIllusionBreak(BattleViewCore *core);
void BattleViewCore_StartFormChange(BattleViewCore *core, u32 pos);
BOOL BattleViewCore_WaitFormChange(BattleViewCore *core);
void BattleViewCore_StartTransform(BattleViewCore *core, u32 pos, u32 targetPosition);
BOOL BattleViewCore_WaitTransform(BattleViewCore *core);
void BattleViewCore_StartHideMessageWindow(BattleViewCore *core);
BOOL BattleViewCore_WaitHideMessageWindow(BattleViewCore *core);
void BattleViewCore_StartSwapPokemon(BattleViewCore *core, u8 clientId, u8 viewPosition1, u8 viewPosition2, u8 slot1,
                                     u8 slot2);
BOOL BattleViewCore_WaitSwapPokemon(BattleViewCore *core);
BOOL BattleViewCore_ProcSwapPokemon(s32 *seq, void *arg);
void BattleViewCore_ShowRotationScreen(BattleViewCore *core, u8 dir);
BOOL BattleViewCore_PollRotationInput(BattleViewCore *core, u8 *out);
void BattleViewCore_HideRotationScreen(BattleViewCore *core);
void BattleViewCore_StartRotation(BattleViewCore *core, u8 clientId, u8 dir);
BOOL BattleViewCore_WaitRotation(BattleViewCore *core);
BOOL BattleViewCore_ProcRotation(s32 *seq, void *arg);
void BattleViewCore_ShowYesNumber(BattleViewCore *core, const BattleViewStringParam *yes,
                                  const BattleViewStringParam *no, u32 canCancel);
BOOL BattleViewCore_PollYesNumber(BattleViewCore *core, u32 *answer);
void BattleViewCore_StartForgetMoveSelect(BattleViewCore *core, u8 partyIndex, u16 move);
BOOL BattleViewCore_WaitForgetMoveSelect(BattleViewCore *core, u8 *slot);
void BattleViewCore_StartLevelUpWindow(BattleViewCore *core, BattleMon *mon, const BattleMonLevelUp *levelUp);
BOOL BattleViewCore_WaitLevelUpWindow(BattleViewCore *core);
void BattleViewCore_StartLevelUpStats(BattleViewCore *core);
BOOL BattleViewCore_WaitLevelUpStats(BattleViewCore *core);
void BattleViewCore_StartCloseLevelUpWindow(BattleViewCore *core);
BOOL BattleViewCore_WaitCloseLevelUpWindow(BattleViewCore *core);
void BattleViewCore_StartFadeOut(BattleViewCore *core);
BOOL BattleViewCore_WaitFadeOut(BattleViewCore *core);
void BattleViewCore_StartFadeIn(BattleViewCore *core);
BOOL BattleViewCore_WaitFadeIn(BattleViewCore *core);
void BattleClientCommand_ForceQuitInputNotify(BattleViewCore *core);
BOOL BattleClientCommand_ForceQuitInputWait(BattleViewCore *core);
// The recorder's buttons during a playback: the previous chapter, the next one, and quit
enum {
    BATTLE_VIEW_RECORDER_PREVIOUS,
    BATTLE_VIEW_RECORDER_NEXT,
    BATTLE_VIEW_RECORDER_QUIT,
};

u32 BattleViewCore_CheckRecorderInput(BattleViewCore *core);
void BattleViewCore_ShowRecorderChapter(BattleViewCore *core, u16 chapter, u16 targetChapter);
void BattleViewCore_ShowRecorderSkipping(BattleViewCore *core, u16 chapter);
void BattleViewCore_ShowRecorderMessage(BattleViewCore *core, u32 chapter, u32 mode);
void BattleViewCore_PlaySE(BattleViewCore *core, u32 se);
void BattleView_StringParam_SetWait(BattleViewStringParam *param, u8 mode);
void BattleViewCore_SetCellActorGauge(BattleViewCore *core, u32 count, u32 pos);
void BattleViewCore_ShowCellActorPopup(BattleViewCore *core, u32 number);
BOOL BattleViewCore_IsCellActorPopupShowing(BattleViewCore *core);
void BattleViewCore_SetTypeIconVisible(BattleViewCore *core, u32 visible, u32 index, u32 sequence);
u32 BattleViewCore_GetTypeMask(BattleViewCore *core);
void BattleViewCore_StartTypeIconAnim(BattleViewCore *core, u32 index);

#endif // POKEBW2_BATTLE_VIEW_VIEW_CORE_H
