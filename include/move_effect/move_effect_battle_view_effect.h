#ifndef POKEBW2_MOVE_EFFECT_MOVE_EFFECT_BATTLE_VIEW_EFFECT_H
#define POKEBW2_MOVE_EFFECT_MOVE_EFFECT_BATTLE_VIEW_EFFECT_H

// Overlay 168's btlv_effect.c (named by its string), the battle effect manager: it creates the battle view's 3D stage,
// field, camera, Pokémon sprites, cell actors, gauges, timer and BG, runs them each frame, starts the effect scripts of
// btlv_effvm.c and keeps the tasks of the view's effects. BattleViewEffect_Create is swan's name; the rest are ours

#include "types.h"
#include "battle/view/view_ball_gauge.h"
#include "battle/view/view_multi_cell_sprite.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "nitro/fx.h"
#include "struct_decls.h"
#include "system/battle/battle_setup.h"

// The move effect BattleViewUpperScreen_StartMoveEffect starts, which BattleViewEffect_StartMove reads
typedef struct BattleViewMoveEffectParam {
    u16 move;             // 0x00
    u32 attackerPosition; // 0x04
    u32 targetPosition;   // 0x08
    u8 variant;           // 0x0C which of the script's variants runs, the turn of a two-turn move
    u8 effectParam2;      // 0x0D effectParam2 of BattleViewUpperScreen_StartMoveEffect, the effect VM's second script
                          // parameter
    s32 target; // 0x10 the move's MOVE_TARGET_* (MOVE_PARAM_TARGET); BattleViewEffect_StartMove keeps a byte of it
} BattleViewMoveEffectParam; // size 0x14

// How BattleViewEffectTool_Move moves a value
enum {
    // Straight to the end
    BATTLE_VIEW_EFFTOOL_MOVE_JUMP,
    // Toward the end by a step every few frames
    BATTLE_VIEW_EFFTOOL_MOVE_STEP,
    // Back and forth, turning after each turn, and back to the start
    BATTLE_VIEW_EFFTOOL_MOVE_SWING,
    // The same, turning after every other turn: btlv_camera.c's shake
    BATTLE_VIEW_EFFTOOL_MOVE_SHAKE,
    // Moved as BATTLE_VIEW_EFFTOOL_MOVE_STEP here; btlv_bg.c instead adds the end to the value each frame
    BATTLE_VIEW_EFFTOOL_MOVE_SCROLL,
};

// A value moving toward a goal, or swinging back and forth, by a step every few frames. The effect tools' work,
// 0x3c bytes, stepped by btlv_effect.c's tools
typedef struct {
    s32 type;          // 0x00  BTLV_EFFTOOL_MOVE_*
    VecFx32 start;     // 0x04
    VecFx32 end;       // 0x10
    VecFx32 step;      // 0x1c
    s32 stepTime;      // 0x28  frames until the swing turns
    s32 stepTimeReset; // 0x2c
    s32 wait;          // 0x30  frames until the next step
    s32 waitReset;     // 0x34
    s32 count;         // 0x38  the swing's turns left
} BattleViewEffectToolMove;

// A fade of 3D textures' palettes toward a color, which BattleViewEffect_UpdateTexPaletteFade (btlv_effect.c) steps;
// the stage and the field each have one
typedef struct {
    G3DResource **resources; // 0x0  the G3D resources whose palettes fade
    void **palettes;         // 0x4  a copy of each one's palette data, the fade's source
    u8 active;               // 0x8
    u8 count;                // 0x9  of resources
    u8 evy;                  // 0xa  the current blend, stepped by one toward targetEvy
    u8 targetEvy;            // 0xb
    u8 wait;                 // 0xc  frames left until the next step
    u8 waitFrames;           // 0xd
    u16 color;               // 0xe
} BattleViewTexPaletteFade;

// The setup that the init copies, and the init and end of the view
BattleViewEffectSetup *BattleViewEffect_Create(u32 battleStyle, u32 battleType, const BattleFieldEnv *fieldEnv,
                                               BOOL multi, const u16 *trainerTypes, BattleMainModule *mainModule,
                                               BattleViewUpperScreen *upperScreen, HeapID heapId);
BattleViewEffectSetup *BattleViewEffect_CreateSetup(BattleMainModule *mainModule, BattleViewUpperScreen *upperScreen,
                                                    HeapID heapId);
void BattleViewEffect_Init(BattleViewEffectSetup *setup, Font *font, HeapID heapId);
void BattleViewEffect_Exit(void);
void BattleViewEffect_Main(void);

// Effects started by number, at positions or for a move; one started while another runs waits in a task
void BattleViewEffect_Start(u32 effectNumber);
void BattleViewEffect_StartPosition(u32 pos, u32 effectNumber);
void BattleViewEffect_StartAtkDef(u32 atkPosition, u32 defPosition, u32 effectNumber);
void BattleViewEffect_StartMove(const BattleViewMoveEffectParam *param);
void BattleViewEffect_Resume(void);
void BattleViewEffect_StartDamage(u32 pos, u16 move);
void BattleViewEffect_StartEffect23B(u8 viewPosition);
// A ball thrown at pos, from SC_BALL_THROW's arguments
void BattleViewEffect_StartBallThrow(u8 pos, u16 itemNumber, u8 shakes, u32 caught, u32 critical);
void BattleViewEffect_StartEffect23D(u8 pos, u16 itemNumber);
void BattleViewEffect_StartChangeSprite(PartyPkm *pkm, u32 viewPosition);
void BattleViewEffect_ChangeSprite(PartyPkm *pkm, u32 viewPosition);
void BattleViewEffect_StartEffect285(u8 pos);
void BattleViewEffect_StartEffect286(u8 pos);
void BattleViewEffect_StartEffect26E(u8 pos);
void BattleViewEffect_StartEffect26F(u8 pos);
BOOL BattleViewEffect_IsBusy(void);

// The Pokémon and the trainers, by position; the trainers' from 8 on
void BattleViewEffect_AddPokemon(PartyPkm *pkm, u32 viewPosition);
void BattleViewEffect_DelPokemon(u32 viewPosition);
BOOL BattleViewEffect_CheckExist(int pos);
void BattleViewEffect_SetTrainer(s32 trainerType, BattleViewMultiCellSpritePosition pos, fx32 x, fx32 y, fx32 z);
void BattleViewEffect_DelTrainer(BattleViewMultiCellSpritePosition pos);
void BattleViewEffect_SetPokemonAnimSpeed(u8 viewPosition, fx32 speed);

// The gauges and the ball gauges
void BattleViewEffect_AddGauge(BattleMainModule *mainModule, BattleMon *mon, u32 viewPosition);
void BattleViewEffect_AddGaugeByPkm(PokemonDexSave *pokedex, PartyPkm *pkm, u32 viewPosition);
void BattleViewEffect_DelGauge(u32 viewPosition);
void BattleViewEffect_CalculationGaugeHP(u32 viewPosition, s32 hp);
void BattleViewEffect_CalculationGaugeHPAtOnce(u32 viewPosition, s32 hp);
void BattleViewEffect_CalculationGaugeExp(u32 viewPosition, s32 exp, BattleMon *mon);
void BattleViewEffect_CalculationGaugeExpLevelUp(u32 viewPosition, BattleMon *mon);
void BattleViewEffect_SetGaugeFlag(void);
BOOL BattleViewEffect_CheckExecuteGauge(void);
void BattleViewEffect_SetGaugeDrawEnableBySide(BOOL visible, u32 side);
void BattleViewEffect_SetGaugeDrawEnable(BOOL visible, u32 viewPosition);
void BattleViewEffect_SetGaugeStatus(u32 status, u8 pos);
void BattleViewEffect_GaugeAction(u32 viewPosition);
BOOL BattleViewEffect_CheckGaugeExist(u32 viewPosition);
BOOL BattleViewEffect_GetGaugeStatus(u32 viewPosition, u32 *color, u32 *status);
void BattleViewEffect_AddBallGauge(const BattleViewBallGaugeParam *param);
void BattleViewEffect_DelBallGauge(u32 side);
BOOL BattleViewEffect_IsBallGaugeBusy(u32 side);

// What BattleViewEffect_StartPaletteFade and BattleViewEffect_IsPaletteFading fade
enum {
    BATTLE_VIEW_EFFECT_FADE_STAGE,
    BATTLE_VIEW_EFFECT_FADE_FIELD,
    BATTLE_VIEW_EFFECT_FADE_STAGE_FIELD,
    BATTLE_VIEW_EFFECT_FADE_PALETTES,
    BATTLE_VIEW_EFFECT_FADE_ALL,
};

void BattleViewEffect_StartPaletteFade(u32 target, u8 evy, u8 targetEvy, u8 wait, u16 color);
BOOL BattleViewEffect_IsPaletteFading(u32 target);
// What BattleViewEffect_SetVanish hides
enum {
    BATTLE_VIEW_EFFECT_VANISH_STAGE,
    BATTLE_VIEW_EFFECT_VANISH_FIELD,
    BATTLE_VIEW_EFFECT_VANISH_BG3,
    // The stage's sides
    BATTLE_VIEW_EFFECT_VANISH_STAGE_SIDE_1ST,
    BATTLE_VIEW_EFFECT_VANISH_STAGE_SIDE_2ND,
};

void BattleViewEffect_SetVanish(u32 target, BOOL hide);
// Turns a side of a rotation battle; mode 1 does nothing
void BattleViewEffect_StartRotation(u8 mode, u32 side, u32 playSe);
void BattleViewEffect_SwapPokemon(u8 position1, u8 pos2);
s32 BattleViewEffect_GetTrainerIndex(BattleViewMultiCellSpritePosition pos);

// The timer
void BattleViewEffect_CreateTimer(u16 gameLimitTime, u16 commandLimitTime);
void BattleViewEffect_SetTimerVisible(int which, BOOL visible, BOOL restart);
BOOL BattleViewEffect_IsTimeUp(int which);

BOOL BattleViewEffect_CheckExistPokemon(u8 pos);
// How BattleViewEffect_ZoomCamera brings the camera to an enemy position: at once, or over frames
enum {
    BATTLE_VIEW_EFFECT_ZOOM_SET,
    BATTLE_VIEW_EFFECT_ZOOM_MOVE,
};

void BattleViewEffect_ZoomCamera(u32 pos, u32 mode, int frames, int wait, int brakeFrames);

// The work and its parts
BattleViewEffect *BattleViewEffect_GetWork(void);
BattleViewCamera *BattleViewEffect_GetCamera(void);
BattleViewMultiCellSprite *BattleViewEffect_GetMultiCellSprite(void);
BattleViewStage *BattleViewEffect_GetStage(void);
BattleViewGauge *BattleViewEffect_GetGauge(void);
VM *BattleViewEffect_GetEffectVM(void);
TCBManager *BattleViewEffect_GetTCBManager(void);
PaletteFade *BattleViewEffect_GetPaletteFade(void);
BattleViewCellActor *BattleViewEffect_GetCellActor(void);
BattleViewBg *BattleViewEffect_GetBg(void);
u32 BattleViewEffect_GetBattleStyle(void); // the battle style
u32 BattleViewEffect_GetBattleType(void);  // the battle type
BOOL BattleViewEffect_IsMulti(void);
u16 BattleViewEffect_GetTrainerType(u32 pos);
BattleMainModule *BattleViewEffect_GetMainModule(void);
BattleViewUpperScreen *BattleViewEffect_GetUpperScreen(void);

// The BGM, with the gauges' pinch music
BOOL BattleViewEffect_IsPinchBgm(void);
void BattleViewEffect_PlayBgm(u32 bgm);
void BattleViewEffect_SetNoPinchBgm(BOOL noPinchBgm);
void BattleViewEffect_ReserveBgm(u32 bgm);
void BattleViewEffect_ReloadField(s32 fieldParam);
BOOL BattleViewEffect_IsBgmChanged(void); // whether the BGM was changed
void BattleViewEffect_PlayBgmNoPinch(u32 bgm);

void BattleViewEffect_SetState(u32 state);
u32 BattleViewEffect_GetState(void);
void BattleViewEffect_SetMuteSE(u32 mute);
u32 BattleViewEffect_GetMuteSE(void);
BOOL BattleViewEffect_IsShooterEnabled(void);
BOOL BattleViewEffect_IsBagEnabled(void);
void BattleViewEffect_SetPokemonReverse(u32 byPosition);

// The effect's task slots: a task with its end function and group, its end, and the end of a group's tasks
void BattleViewEffect_AddTask(TCB *tcb, void (*endFunction)(TCB *tcb), u32 group);
void BattleViewEffect_EndTask(TCB *tcb);
void BattleViewEffect_EndTaskGroup(u32 group);

// The effects played while the battle waits for input
enum {
    BATTLE_VIEW_IDLE_EFFECT_OFF,
    // Stopped by a key or a touch
    BATTLE_VIEW_IDLE_EFFECT_ON,
    // While the player picks a command (btlv_input.c), and while a communication's wait message shows (btlv_core.c)
    BATTLE_VIEW_IDLE_EFFECT_COMMAND,
    BATTLE_VIEW_IDLE_EFFECT_WAIT_MESSAGE,
};

void BattleViewEffect_SetIdleEffectMode(u32 mode);
void BattleViewEffect_StopIdleEffect(void);
void BattleViewEffect_RestartIdleEffect(u32 mode);

// The abilities shown, by view position
void BattleViewEffect_SetAbility(u32 viewPosition, u32 ability);
u32 BattleViewEffect_GetAbility(u8 viewPosition);
void BattleViewEffect_ReleaseVoices(void);
void BattleViewEffect_ClearVoices(void);

// The effect tools at 0x021e0b44-0x021e0d54
void BattleViewEffectTool_CalculationStep(fx32 start, fx32 end, fx32 *step, fx32 frames);
void BattleViewEffectTool_CalculationStepVec(const VecFx32 *start, const VecFx32 *end, VecFx32 *step, fx32 frames);
void BattleViewEffectTool_Step(fx32 *value, fx32 *step, const fx32 *end, BOOL *done);
BOOL BattleViewEffectTool_Move(BattleViewEffectToolMove *move, VecFx32 *value);
u32 BattleViewEffect_PositionBit(u32 bit);
void BattleViewEffect_UpdateTexPaletteFade(BattleViewTexPaletteFade *fade);

// Rotation selection: keep the front Pokemon or bring the second/third slot to the front.
enum {
    BATTLE_VIEW_EFFECT_ROTATE_NONE = 1,
    BATTLE_VIEW_EFFECT_ROTATE_SECOND = 2,
    BATTLE_VIEW_EFFECT_ROTATE_THIRD = 3,
};

// Group0 persists across scripts; EndTaskGroup clears script tasks (1) or sprite motions (2) selectively.
enum {
    BATTLE_VIEW_EFFECT_TASK_PERSISTENT = 0,
    BATTLE_VIEW_EFFECT_TASK_SCRIPT = 1,
    BATTLE_VIEW_EFFECT_TASK_MULTI_CELL_SPRITE = 2,
};

#endif // POKEBW2_MOVE_EFFECT_MOVE_EFFECT_BATTLE_VIEW_EFFECT_H
