#ifndef POKEBW2_MOVE_EFFECT_MOVE_EFFECT_BATTLE_VIEW_EFFECT_H
#define POKEBW2_MOVE_EFFECT_MOVE_EFFECT_BATTLE_VIEW_EFFECT_H

// Overlay 168's btlv_effect.c (named by its string), the battle effect manager: it creates the battle view's 3D stage,
// field, camera, Pokémon sprites, cell actors, gauges, timer and BG, runs them each frame, starts the effect scripts of
// btlv_effvm.c and keeps the tasks of the view's effects. BtlvEffect_Create is swan's name; the rest are ours

#include "types.h"
#include "battle/view/view_ball_gauge.h"
#include "battle/view/view_multi_cell_sprite.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "nitro/fx.h"
#include "struct_decls.h"
#include "system/battle/battle_setup.h"

// The move effect BattleViewUpperScreen_StartMoveEffect starts, which BtlvEffect_StartMove reads
typedef struct BattleViewMoveEffectParam {
    u16 move;        // 0x00
    u32 attackerPos; // 0x04
    u32 targetPos;   // 0x08
    u8 variant;      // 0x0C which of the script's variants runs, the turn of a two-turn move
    u8 effectParam2; // 0x0D effectParam2 of BattleViewUpperScreen_StartMoveEffect, the effect VM's second script
                     // parameter
    s32 target;      // 0x10 the move's MOVE_TARGET_* (MOVE_PARAM_TARGET); BtlvEffect_StartMove keeps a byte of it
} BattleViewMoveEffectParam; // size 0x14

// How BtlvEffTool_Move moves a value
enum {
    // Straight to the end
    BTLV_EFFTOOL_MOVE_JUMP,
    // Toward the end by a step every few frames
    BTLV_EFFTOOL_MOVE_STEP,
    // Back and forth, turning after each turn, and back to the start
    BTLV_EFFTOOL_MOVE_SWING,
    // The same, turning after every other turn: btlv_camera.c's shake
    BTLV_EFFTOOL_MOVE_SHAKE,
    // Moved as BTLV_EFFTOOL_MOVE_STEP here; btlv_bg.c instead adds the end to the value each frame
    BTLV_EFFTOOL_MOVE_SCROLL,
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
} BtlvEffToolMove;

// A fade of 3D textures' palettes toward a color, which BtlvEffect_UpdateTexPaletteFade (btlv_effect.c) steps; the
// stage and the field each have one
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
} BtlvTexPaletteFade;

// The setup that the init copies, and the init and end of the view
BtlvEffectSetup *BtlvEffect_Create(u32 battleStyle, u32 battleType, const BtlFieldEnv *fieldEnv, BOOL multi,
                                   const u16 *trainerTypes, BtlMainModule *mainModule, BtlvScu *upperScreen,
                                   HeapID heapId);
BtlvEffectSetup *BtlvEffect_CreateSetup(BtlMainModule *mainModule, BtlvScu *upperScreen, HeapID heapId);
void BtlvEffect_Init(BtlvEffectSetup *setup, Font *font, HeapID heapId);
void BtlvEffect_Exit(void);
void BtlvEffect_Main(void);

// Effects started by number, at positions or for a move; one started while another runs waits in a task
void BtlvEffect_Start(u32 effNo);
void BtlvEffect_StartPos(u32 pos, u32 effNo);
void BtlvEffect_StartAtkDef(u32 atkPos, u32 defPos, u32 effNo);
void BtlvEffect_StartMove(const BattleViewMoveEffectParam *param);
void BtlvEffect_Resume(void);
void BtlvEffect_StartDamage(u32 pos, u16 move);
void BtlvEffect_StartEffect23B(u8 viewPosition);
// A ball thrown at pos, from SC_BALL_THROW's arguments
void BtlvEffect_StartBallThrow(u8 pos, u16 itemNo, u8 shakes, u32 caught, u32 critical);
void BtlvEffect_StartEffect23D(u8 pos, u16 itemNo);
void BtlvEffect_StartChangeSprite(PartyPkm *pkm, u32 viewPosition);
void BtlvEffect_ChangeSprite(PartyPkm *pkm, u32 viewPosition);
void BtlvEffect_StartEffect285(u8 pos);
void BtlvEffect_StartEffect286(u8 pos);
void BtlvEffect_StartEffect26E(u8 pos);
void BtlvEffect_StartEffect26F(u8 pos);
BOOL BtlvEffect_IsBusy(void);

// The Pokémon and the trainers, by position; the trainers' from 8 on
void BtlvEffect_AddPokemon(PartyPkm *pkm, u32 viewPosition);
void BtlvEffect_DelPokemon(u32 viewPosition);
BOOL BtlvEffect_CheckExist(int pos);
void BtlvEffect_SetTrainer(s32 trainerType, BattleViewMultiCellSpritePosition pos, fx32 x, fx32 y, fx32 z);
void BattleViewEffect_DelTrainer(BattleViewMultiCellSpritePosition pos);
void BtlvEffect_SetPokeAnimeSpeed(u8 viewPosition, fx32 speed);

// The gauges and the ball gauges
void BtlvEffect_AddGauge(BtlMainModule *mainModule, BattleMon *mon, u32 viewPosition);
void BtlvEffect_AddGaugeByPkm(PokeDexSave *pokedex, PartyPkm *pkm, u32 viewPosition);
void BtlvEffect_DelGauge(u32 viewPosition);
void BtlvEffect_CalcGaugeHP(u32 viewPosition, s32 hp);
void BtlvEffect_CalcGaugeHPAtOnce(u32 viewPosition, s32 hp);
void BtlvEffect_CalcGaugeExp(u32 viewPosition, s32 exp, BattleMon *mon);
void BtlvEffect_CalcGaugeExpLevelUp(u32 viewPosition, BattleMon *mon);
void BtlvEffect_SetGaugeFlag(void);
BOOL BtlvEffect_CheckExecuteGauge(void);
void BattleViewEffect_SetGaugeDrawEnableBySide(BOOL visible, u32 side);
void BattleViewEffect_SetGaugeDrawEnable(BOOL visible, u32 viewPosition);
void BtlvEffect_SetGaugeStatus(u32 status, u8 pos);
void BtlvEffect_GaugeAction(u32 viewPosition);
BOOL BtlvEffect_CheckGaugeExist(u32 viewPosition);
BOOL BtlvEffect_GetGaugeStatus(u32 viewPosition, u32 *color, u32 *status);
void BtlvEffect_AddBallGauge(const BtlvBGaugeParam *param);
void BtlvEffect_DelBallGauge(u32 side);
BOOL BtlvEffect_IsBallGaugeBusy(u32 side);

// What BtlvEffect_StartPaletteFade and BtlvEffect_IsPaletteFading fade
enum {
    BATTLE_VIEW_EFFECT_FADE_STAGE,
    BTLV_EFFECT_FADE_FIELD,
    BATTLE_VIEW_EFFECT_FADE_STAGE_FIELD,
    BATTLE_VIEW_EFFECT_FADE_PALETTES,
    BATTLE_VIEW_EFFECT_FADE_ALL,
};

void BtlvEffect_StartPaletteFade(u32 target, u8 evy, u8 targetEvy, u8 wait, u16 color);
BOOL BtlvEffect_IsPaletteFading(u32 target);
// What BtlvEffect_SetVanish hides
enum {
    BATTLE_VIEW_EFFECT_VANISH_STAGE,
    BTLV_EFFECT_VANISH_FIELD,
    BATTLE_VIEW_EFFECT_VANISH_BG3,
    // The stage's sides
    BATTLE_VIEW_EFFECT_VANISH_STAGE_SIDE_1ST,
    BATTLE_VIEW_EFFECT_VANISH_STAGE_SIDE_2ND,
};

void BtlvEffect_SetVanish(u32 target, BOOL hide);
// Turns a side of a rotation battle; mode 1 does nothing
void BtlvEffect_StartRotation(u8 mode, u32 side, u32 playSe);
void BtlvEffect_SwapPokemon(u8 pos1, u8 pos2);
s32 BattleViewEffect_GetTrainerIndex(BattleViewMultiCellSpritePosition pos);

// The timer
void BtlvEffect_CreateTimer(u16 gameLimitTime, u16 cmdLimitTime);
void BtlvEffect_SetTimerVisible(int which, BOOL visible, BOOL restart);
BOOL BtlvEffect_IsTimeUp(int which);

BOOL BtlvEffect_CheckExistPokemon(u8 pos);
// How BtlvEffect_ZoomCamera brings the camera to an enemy position: at once, or over frames
enum {
    BATTLE_VIEW_EFFECT_ZOOM_SET,
    BTLV_EFFECT_ZOOM_MOVE,
};

void BtlvEffect_ZoomCamera(u32 pos, u32 mode, int frames, int wait, int brakeFrames);

// The work and its parts
BtlvEffect *BtlvEffect_GetWork(void);
BtlvCamera *BattleViewEffect_GetCamera(void);
BtlvMcss *BtlvEffect_GetMcss(void);
BtlvStage *BtlvEffect_GetStage(void);
BtlvGauge *BtlvEffect_GetGauge(void);
VM *BtlvEffect_GetEffvm(void);
TCBManager *BtlvEffect_GetTCBManager(void);
PaletteFade *BtlvEffect_GetPaletteFade(void);
BtlvClact *BtlvEffect_GetClact(void);
BtlvBg *BattleViewEffect_GetBg(void);
u32 BtlvEffect_GetBattleStyle(void); // the battle style
u32 BtlvEffect_GetBattleType(void);  // the battle type
BOOL BattleViewEffect_IsMulti(void);
u16 BattleViewEffect_GetTrainerType(u32 pos);
BtlMainModule *BtlvEffect_GetMainModule(void);
BtlvScu *BattleViewEffect_GetUpperScreen(void);

// The BGM, with the gauges' pinch music
BOOL BtlvEffect_IsPinchBgm(void);
void BtlvEffect_PlayBgm(u32 bgm);
void BtlvEffect_SetNoPinchBgm(BOOL noPinchBgm);
void BtlvEffect_ReserveBgm(u32 bgm);
void BtlvEffect_ReloadField(s32 fieldParam);
BOOL BtlvEffect_IsBgmChanged(void); // whether the BGM was changed
void BtlvEffect_PlayBgmNoPinch(u32 bgm);

void BtlvEffect_SetState(u32 state);
u32 BtlvEffect_GetState(void);
void BtlvEffect_SetMuteSE(u32 mute);
u32 BattleViewEffect_GetMuteSE(void);
BOOL BtlvEffect_IsShooterEnabled(void);
BOOL BtlvEffect_IsBagEnabled(void);
void BattleViewEffect_SetPokemonReverse(u32 byPos);

// The effect's task slots: a task with its end function and group, its end, and the end of a group's tasks
void BtlvEffect_AddTask(TCB *tcb, void (*endFunc)(TCB *tcb), u32 group);
void BtlvEffect_EndTask(TCB *tcb);
void BattleViewEffect_EndTaskGroup(u32 group);

// The effects played while the battle waits for input
enum {
    BATTLE_VIEW_IDLE_EFFECT_OFF,
    // Stopped by a key or a touch
    BATTLE_VIEW_IDLE_EFFECT_ON,
    // While the player picks a command (btlv_input.c), and while a communication's wait message shows (btlv_core.c)
    BTLV_IDLE_EFFECT_COMMAND,
    BTLV_IDLE_EFFECT_WAIT_MSG,
};

void BtlvEffect_SetIdleEffectMode(u32 mode);
void BtlvEffect_StopIdleEffect(void);
void BtlvEffect_RestartIdleEffect(u32 mode);

// The abilities shown, by view position
void BtlvEffect_SetAbility(u32 viewPosition, u32 ability);
u32 BtlvEffect_GetAbility(u8 viewPosition);
void BtlvEffect_ReleaseVoices(void);
void BtlvEffect_ClearVoices(void);

// The effect tools at 0x021e0b44-0x021e0d54
void BattleViewEffectTool_CalculationStep(fx32 start, fx32 end, fx32 *step, fx32 frames);
void BtlvEffTool_CalcStepVec(const VecFx32 *start, const VecFx32 *end, VecFx32 *step, fx32 frames);
void BtlvEffTool_Step(fx32 *value, fx32 *step, const fx32 *end, BOOL *done);
BOOL BtlvEffTool_Move(BtlvEffToolMove *move, VecFx32 *value);
u32 BtlvEffect_PosBit(u32 bit);
void BtlvEffect_UpdateTexPaletteFade(BtlvTexPaletteFade *fade);

// Rotation selection: keep the front Pokemon or bring the second/third slot to the front.
enum {
    BTLV_EFFECT_ROTATE_NONE = 1,
    BTLV_EFFECT_ROTATE_SECOND = 2,
    BTLV_EFFECT_ROTATE_THIRD = 3,
};

// Group0 persists across scripts; EndTaskGroup clears script tasks (1) or sprite motions (2) selectively.
enum {
    BTLV_EFFECT_TASK_PERSISTENT = 0,
    BATTLE_VIEW_EFFECT_TASK_SCRIPT = 1,
    BTLV_EFFECT_TASK_MCSS = 2,
};

#endif // POKEBW2_MOVE_EFFECT_MOVE_EFFECT_BATTLE_VIEW_EFFECT_H
