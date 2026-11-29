// The ROM names this file btlv_effvm.c.
// The battle effect VM, which runs the move and effect scripts: their commands (swan's MOVE_SCRIPT_COMMAND) move the
// camera and the Pokémon, add cell actors and particles, change the background and play the sounds of each move's
// animation. The name is the ROM's string, from GFL_HeapAllocate's asserts. BattleViewEffect_QueueCommands and
// MOVE_SCRIPT_COMMAND are swan's names; the others are ours

#include "move_effect/move_effect_battle_view_effect_vm.h"
#include "types.h"
#include "battle/battle_pokemon_param.h"
#include "battle/view/view_bg.h"
#include "battle/view/view_camera.h"
#include "battle/view/view_cell_actor.h"
#include "battle/view/view_core.h"
#include "battle/view/view_gauge.h"
#include "battle/view/view_multi_cell_sprite.h"
#include "constants/arc.h"
#include "constants/battle.h"
#include "constants/moves.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/g3d/g3d_particle.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_tcb.h"
#include "move_effect/move_effect_battle_view_effect.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nnsys/g3d.h"
#include "pml/pml_item.h"
#include "system/game/game_vm.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_palette_anim.h"

struct BtlvEffvm {
    u32 flipSides : 1;   // bit 0   swaps the sides of the positions; nothing in the file sets it
    u32 cameraReset : 1; // bit 1   the camera returns to its default with the effect's end
    u32 seDelayed : 1;   // bit 2   a delayed sound effect waits (BattleViewEffectVM_PlaySEAt)
    u32 seSliding : 1;   // bit 3   a sound player's parameter moves (BattleViewEffectVM_SlideSE)
    u32 bgMoved : 1;     // bit 4   BG 3 was loaded; the end restores its priority and offset
    u32 alphaBlend : 1;  // bit 5   the blend was changed; the end restores it
    u32 isEffect
        : 1; // bit 6   the script is an effect's, from ARCID_BTLV_EFFVM_EFFECT_SCRIPTS, rather than a move's, from 65
    u32 paused : 1;                // bit 7   until BattleViewEffectVM_Resume
    u32 windowTask : 1;            // bit 8   BattleViewEffect_QueueCommands' window task runs
    u32 bgmLowered : 1;            // bit 9
    u32 bgmLowerRequested : 1;     // bit 10
    u32 cryDelayed : 1;            // bit 11
    u32 sePlayed : 1;              // bit 12  the end stops the sounds
    u32 multiCellSpriteScaled : 1; // bit 13
    u32 padding0_14 : 1;           // bit 14  never used
    u32 cameraLocked : 1;          // bit 15  the camera commands do nothing
    u32 particleLoading : 1;       // bit 16  a particle resource uploads in the V-blank
    u32 substituteRestore : 1;     // bit 17
    u32 skipReverseRestore : 1;    // bit 18  set for effect 0x27e, cleared for 0x291; suppresses the automatic
                                   // SetPokemonReverse(TRUE) at script end
    u32 paletteAnim : 1;           // bit 19
    u32 padding0_20 : 12;          // bits 20-31  never used
    s32 value;                     // 0x004  the scripts' value register, variable 16
    TCBManager *tcbManager;        // 0x008
    ParticleSystem *particles[EFFECT_VM_PARTICLE_CAPACITY]; // 0x00c
    s32 particleIds[EFFECT_VM_PARTICLE_CAPACITY];           // 0x04c  each particle system's file, -1 for none
    u32 emitterCounts[EFFECT_VM_PARTICLE_CAPACITY];         // 0x08c  each particle resource's count of emitters
    s32 cellActorIndexes[4];                                // 0x0cc  -1 for none
    int attacker;                  // 0x0dc  a position, or BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_NONE
    int defender;                  // 0x0e0
    u32 callAttackers[16];         // 0x0e4  the call stack, by callDepth
    u32 callDefenders[16];         // 0x124
    void *callScripts[16];         // 0x164
    s32 callValues[16];            // 0x1a4
    s32 waitTimer;                 // 0x1e4
    void *script;                  // 0x1e8
    void *savedScript;             // 0x1ec  the move's script while the substitute's runs first
    u32 savedOffset;               // 0x1f0
    void *allocs[16];              // 0x1f4  the emitters' works, freed with the effect's end
    int allocCount;                // 0x234
    HeapID heapId;                 // 0x238
    BOOL ret;                      // 0x23c  what the commands return, TRUE to make VM_Run return
    u32 waitKind;                  // 0x240  what BattleViewEffectVM_WaitNative waits for
    u32 multiCellSpriteCameraMode; // 0x244  McssCameraMode's type: 1 makes BattleViewEffectVM_ResetMultiCellSprite
                                   // clear the Pokémon's flat
                                   //        mode, others set it
    BattleViewEffectVMParam param; // 0x248
    u16 move;                      // 0x258  a move, or an effect from BATTLE_VIEW_EFFECT_FIRST
    u32 ballSource;                // 0x25c  whose ball the ball particles show: 8 for param's item, 9 the attacker's
    u32 callDepth;                 // 0x260
    int bgX;                       // 0x264  BG 3's offset before the effect
    int bgY;                       // 0x268
    s32 voices[EFFECT_VM_VOICE_CAPACITY]; // 0x26c  PokeVoice handles, -1 for none
    BOOL cameraSaved;                     // 0x284
    VecFx32 camPos;                       // 0x288
    VecFx32 camTarget;                    // 0x294
    u32 messageIdleNeedsRestore;          // 0x2a0  effects025/026 set it; effect032 restores the view and clears it
    u32 lastMove;                         // 0x2a4  effects 0x261 and 0x262 don't repeat for the same attacker
    u32 lastAttacker;                     // 0x2a8
};

#define BATTLE_VIEW_EFFECT_FIRST 0x231

// The emitter parameters the particle commands pass BattleViewEffectVM_InitEmitter, 0x5c bytes
typedef struct {
    VM *vm;               // 0x00
    u32 from;             // 0x04  where the emitter starts: a position code, 8 for fromPosition
    u32 to;               // 0x08  where it aims: a position code, 8 for toPosition
    VecFx32 offset;       // 0x0c  added to both, turned toward the side
    u32 arcAngle;         // 0x18  written only (aletheia's arcAngle)
    fx32 motionHeight;    // 0x1c  of the arc of motion types other than 1 and 4
    u32 motionType;       // 0x20  0 for none, else the emitter moves from to to (BattleViewEffectVM_MoveEmitterArc)
    fx32 motionFrames;    // 0x24
    VecFx32 fromPosition; // 0x28
    VecFx32 toPosition;   // 0x34
    u32 offsetMode;       // 0x40  1, 2: offset both positions, 3: the start only
    fx32 radiusScale;     // 0x44  scales the emitter's radius and length, 0 to keep them
    fx32 lifeTimeScale;   // 0x48
    fx32 scaleScale;      // 0x4c
    fx32 cameraScale;     // 0x50  scales the camera position and the amplifiers
    fx32 turns;           // 0x54  of motion types 5 and 6
    BOOL flip;            // 0x58  mirrors the spin axis
} BattleViewEffectVMEmitParam;

// BattleViewEffectVM_InitEmitter's motion of an emitter from its start to its target, moved by
// BattleViewEffectVM_MoveEmitterArc, 0x60 bytes
typedef struct {
    MtxFx43 mtx;    // 0x00  turns the motion toward the target, from the start
    fx32 radius;    // 0x30  half the distance
    fx32 height;    // 0x34
    s32 angle;      // 0x38
    s32 angle2;     // 0x3c
    s32 angleStep;  // 0x40
    s32 angle2Step; // 0x44
    int frames;     // 0x48
    u32 type;       // 0x4c
    int wait;       // 0x50  type 3 waits longer each step
    fx32 waitAccum; // 0x54
    fx32 waitStep;  // 0x58
    u32 offsetMode; // 0x5c
} BattleViewEffectVMEmitterMotionWork;

// BattleViewEffectVM_PlaySEAt's delayed sound effect, 0x24 bytes
typedef struct {
    BtlvEffvm *wk; // 0x00
    u32 se;        // 0x04
    u32 player;    // 0x08
    int pan;       // 0x0c
    int wait;      // 0x10
    int pitch;     // 0x14
    int volume;    // 0x18
    int modDepth;  // 0x1c
    int modSpeed;  // 0x20
} BattleViewEffectVMSeWork;

// BattleViewEffectVM_SlideSE's move of a sound player's parameter, 0x38 bytes
typedef struct {
    BtlvEffvm *wk;     // 0x00
    u32 player;        // 0x04
    u32 type;          // 0x08  0: once, 1: back and forth
    u32 param;         // 0x0c  0, 1 or 2: which parameter
    int start;         // 0x10
    int end;           // 0x14
    fx32 value;        // 0x18
    fx32 step;         // 0x1c
    int delay;         // 0x20
    int frames;        // 0x24
    int framesReset;   // 0x28
    int stepWait;      // 0x2c
    int stepWaitReset; // 0x30
    int count;         // 0x34
} BattleViewEffectVMSeMoveWork;

// BattleViewEffectVM_CommandParticleLoad's work for loading a particle resource in the V-blank, 0xc bytes
typedef struct {
    BtlvEffvm *wk;            // 0x0
    ParticleSystem *particle; // 0x4
    void *resource;           // 0x8
} BattleViewEffectVMParticleVBlankWork;

// BattleViewEffectVM_AddCircleEmitter's emitter that circles a point, moved by BattleViewEffectVM_MoveCircleEmitter,
// 0x40 bytes (line 7544)
typedef struct {
    u32 type;        // 0x00  0, 1: around the attacker, 2, 3: the defender, 4, 5: the origin; bit 0: clockwise
    VecFx32 center;  // 0x04
    fx32 radiusX;    // 0x10
    fx32 radiusZ;    // 0x14
    u32 angle;       // 0x18
    u32 angleStep;   // 0x1c
    int frames;      // 0x20
    int framesReset; // 0x24
    int wait;        // 0x28
    int waitReset;   // 0x2c
    u32 scriptArg12; // 0x30  written only, never read by the callbacks (aletheia's scriptArg12)
    int delay;       // 0x34
    int delayReset;  // 0x38
    BOOL ortho;      // 0x3c
} BattleViewEffectVMEmitterCircleWork;

// BattleViewEffectVM_CommandBgPaletteAnim's palette animation of BG 3 from archive 231, stepped by
// BattleViewEffectVM_PaletteAnimTask; 0x18c bytes, allocated at line 3435
typedef struct {
    BtlvEffvm *wk;      // 0x000
    u8 palettes[128];   // 0x004  the palette of each frame, from the file's list ended by 0xff
    u16 durations[128]; // 0x084  frames each one shows, from the list at 0x80 ended by 0xff98
    u8 count;           // 0x184
    u8 fileId;          // 0x185  the NCLR's file
    u8 timer;           // 0x186
    u8 state;           // 0x187
    u8 index;           // 0x188
    u8 loops;           // 0x189
} BattleViewEffectVMPaletteAnimWork;

// BattleViewEffect_QueueCommands' window work, stepped by BattleViewEffectVM_WindowTask; 0x28 bytes, allocated at line
// 3659
typedef struct {
    BtlvEffvm *wk;   // 0x00
    u32 state;       // 0x04
    u32 dir;         // 0x08
    int windowH;     // 0x0c
    int windowV;     // 0x10
    int windowInOut; // 0x14
    u32 count;       // 0x18
    u32 wait;        // 0x1c
    u32 waitReload;  // 0x20
    u32 keepWindow;  // 0x24
} BattleViewEffectVMWindowWork;

// BattleViewEffectVM_CommandPlayCry's delayed cry, played by BattleViewEffectVM_CryDelayTask; 0x20 bytes, allocated at
// line 4551
typedef struct {
    BtlvEffvm *wk;    // 0x00
    int pos;          // 0x04
    int speed;        // 0x08  the five arguments of BattleViewMultiCellSprite_PlayCry
    int volume;       // 0x0c
    int chorusVolume; // 0x10
    int chorusSpeed;  // 0x14
    int reverse;      // 0x18
    int delay;        // 0x1c
} BattleViewEffectVMCryWork;

// The work of BattleViewEffectVM_CryWaitTask, which waits for the cries; 4 bytes, allocated at lines 4540 and 8044
typedef struct {
    BtlvEffvm *wk; // 0x0
} BattleViewEffectVMCryWaitWork;

// BattleViewEffectVM_CommandWaitSide's work, stepped by BattleViewEffectVM_SideResetTask; 0xc bytes, allocated at line
// 4883
typedef struct {
    BtlvEffvm *wk; // 0x0
    u32 side;      // 0x4
    u32 doneMask;  // 0x8
} BattleViewEffectVMSideWork;

// BattleViewEffectVM_StartBgmFade's fade of the BGM's volume, stepped by BattleViewEffectVM_BgmFadeTask; 0x10 bytes,
// allocated at line 7799
typedef struct {
    BtlvEffvm *wk; // 0x0
    fx32 volume;   // 0x4
    fx32 target;   // 0x8
    fx32 step;     // 0xc
} BattleViewEffectVMBgmFadeWork;

// The window task initializes the masks once, then adjusts its bounds.
enum {
    EFFECT_VM_WINDOW_INIT = 0,
    EFFECT_VM_WINDOW_MOVE = 1,
};

// Window bound and palette-animation format sentinels; these are unrelated to sprite positions.
#define EFFECT_VM_WINDOW_RIGHT_MAX 255
#define EFFECT_VM_PALETTE_ANIM_INITIAL_TIMER 255
#define EFFECT_VM_PALETTE_ANIM_PALETTES_END 255
#define EFFECT_VM_PALETTE_ANIM_DURATIONS_END 65432

// The palette animation task primes its timer, then loads the timed palettes.
enum {
    EFFECT_VM_PALETTE_ANIM_INIT = 0,
    EFFECT_VM_PALETTE_ANIM_PLAY = 1,
};

// Ball IDs returned by PML_ItemGetMonsBallID, matching item.c MONS_BALL_ITEMS.
enum {
    EFFECT_VM_BALL_NONE = 0,
    EFFECT_VM_BALL_POKEMON = 4,
    EFFECT_VM_BALL_CHERISH = 16,
    EFFECT_VM_BALL_DREAM = 25,
};

// The Dream Ball uses sprite pair17 in the VM actor archive.
enum {
    EFFECT_VM_DREAM_BALL_SPRITE = 17,
};

static BOOL BattleViewEffectVM_CommandCameraMovePreset(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandCameraMove(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandCameraRotate(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandCameraShake(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandMultiCellSpriteCameraMode(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandCameraSave(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandParticleLoad(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandEmitterAdd(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandEmitterAddAt(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandEmitterAddOrtho(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandEmitterAddAll(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandParticleDelete(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandEmitterMove(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandEmitterMoveFrom(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandEmitterMoveOrtho(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandEmitterMoveFromOrtho(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandOrbitEmitters(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandOrbitEmittersAlt(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandMultiCellSpriteMoveXY(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandMultiCellSpriteCircle(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandMultiCellSpriteShake(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandMultiCellSpriteScale(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandMultiCellSpriteRotate(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandMultiCellSpriteAlpha(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandMultiCellSpriteMosaic(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandMultiCellSpriteBlink(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandMultiCellSpriteSetVanish(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandMultiCellSpritePaletteFade(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandMultiCellSpriteSetMode(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandMultiCellSpriteSetValue(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandMultiCellSpriteScaleTo(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandGaugeHide(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandSetTrainer(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandTrainerMove(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandMultiCellSpritePlayAnim(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandDeleteMultiCellSprite(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandLoadBg(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandBgMove(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandBgWave(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandBgPaletteAnim(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandBgSetPriority(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandSetAlphaBlend(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandPaletteFade(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandSetVanish(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandCellActorAdd(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandCellActorMove(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandCellActorScale(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandCellActorSetAnim(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandCellActorPaletteFade(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandCellActorDelete(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandGauge(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandPlaySE(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandStopSE(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandPanSE(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandMoveSE(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandWait(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandWaitFrames(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandSetYield(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandIfVarConst(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandIfVarVar(VM *vm, void *env);
static void BattleViewEffectVM_JumpIf(VM *vm, int value, int target, int cond, int offset);
static BOOL BattleViewEffectVM_CommandIfPokemonExists(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandSetValue(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandLoadVar(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandSetVar(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandMultiCellSpriteEffect(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandMultiCellSpriteSwap(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandPlayCry(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandSetBallSource(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandBallAdd(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandCall(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandReturn(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandJump(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandWaitExternal(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandChangeScript(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandWaitSide(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandMultiCellSpriteReset(VM *vm, void *env);
static BOOL BattleViewEffectVM_CommandEnd(VM *vm, void *env);
static BOOL BattleViewEffectVM_WaitNative(VM *vm, void *env);
static BOOL BattleViewEffectVM_WaitTimerNative(VM *vm, void *env);
static BOOL BattleViewEffectVM_WaitResumeNative(VM *vm, void *env);
static BOOL BattleViewEffectVM_WaitParticleLoadNative(VM *vm, void *env);
static int BattleViewEffectVM_GetTargetPositions(BtlvEffvm *wk, int code, int *positions);
static int BattleViewEffectVM_GetDefenderPositions(BtlvEffvm *wk, int unusedCode, int *positions);
static int BattleViewEffectVM_GetTargetPosition(VM *vm, int code);
static int BattleViewEffectVM_CheckPosition(BtlvEffvm *wk, int pos);
static int BattleViewEffectVM_SwapSide(VM *vm, int pos);
static int BattleViewEffectVM_GetDefenderForEmitter(VM *vm, int *pos);
static BOOL BattleViewEffectVM_FindOrAddParticleId(BtlvEffvm *wk, u32 id, int *index);
static void BattleViewEffectVM_SetEmitterCount(BtlvEffvm *wk, int index, void *resource);
static int BattleViewEffectVM_FindParticleId(BtlvEffvm *wk, u32 id);
static u32 BattleViewEffectVM_GetEmitterCount(BtlvEffvm *wk, int index);
static void BattleViewEffectVM_InitEmitter(SPLEmitter *emitter);
static void BattleViewEffectVM_MoveEmitterArc(SPLEmitter *emitter, u32 type);
static void BattleViewEffectVM_InitCircleEmitter(SPLEmitter *emitter);
static void BattleViewEffectVM_MoveCircleEmitter(SPLEmitter *emitter, u32 type);
static void BattleViewEffectVM_DeleteParticle(ParticleSystem *particle);
static void BattleViewEffectVM_ResetMultiCellSprite(BtlvEffvm *wk);
static void BattleViewEffectVM_PlaySENow(u32 se, u32 player, int pan, int pitch, int volume, int modDepth,
                                         int modSpeed);
static u32 BattleViewEffectVM_GetVariable(BtlvEffvm *wk, int id);
static void BattleViewEffectVM_AddEmitters(BtlvEffvm *wk, BattleViewEffectVMEmitParam *param, int index,
                                           int resourceId);
static BOOL BattleViewEffectVM_AddCircleEmitter(VM *vm, BtlvEffvm *wk, BOOL ortho);
static void BattleViewEffectVM_ProjectToScreen(VecFx32 *pos, const VecFx32 *offset);
static void BattleViewEffectVM_MulVec44(const VecFx32 *src, const MtxFx44 *mtx, VecFx32 *dest, fx32 *w);
static u32 BattleViewEffectVM_GetBallParticleId(BtlvEffvm *wk, u32 id);
static void BattleViewEffectVM_StartBgmFade(BtlvEffvm *wk, fx32 start, fx32 end, int frames);
static int BattleViewEffectVM_GetFreeVoiceSlot(BtlvEffvm *wk);
static void BattleViewEffectVM_ResetMultiCellSpriteAll(BtlvEffvm *wk);
static void BattleViewEffectVM_ClearMultiCellSpriteFlagAll(BtlvEffvm *wk);
static void BattleViewEffectVM_SeWaitTask(TCB *tcb, void *data);
static void BattleViewEffectVM_SeWaitTaskRemove(TCB *tcb);
static void BattleViewEffectVM_SeMoveTask(TCB *tcb, void *data);
static void BattleViewEffectVM_SeMoveTaskRemove(TCB *tcb);
static void BattleViewEffectVM_CryDelayTask(TCB *tcb, void *data);
static void BattleViewEffectVM_CryDelayTaskRemove(TCB *tcb);
static void BattleViewEffectVM_BgmFadeTask(TCB *tcb, void *data);
static void BattleViewEffectVM_WindowTask(TCB *tcb, void *data);
static void BattleViewEffectVM_WindowTaskRemove(TCB *tcb);
static void BattleViewEffectVM_CryWaitTask(TCB *tcb, void *data);
static void BattleViewEffectVM_SideResetTask(TCB *tcb, void *data);
static void BattleViewEffectVM_ParticleUploadTask(TCB *tcb, void *data);
static void BattleViewEffectVM_PaletteAnimTask(TCB *tcb, void *data);
static void BattleViewEffectVM_PaletteAnimTaskRemove(TCB *tcb);
static void BattleViewEffectVM_ScaleAllMultiCellSprite(fx32 scaleX, fx32 scaleY, int frames, int wait, s32 count);
static BOOL BattleViewEffectVM_IsGaugeKeptEffect(u32 move);

// The camera's positions and targets of CameraMovePreset (.data), by battle style, the particle commands' camera
// vectors, the effects that keep the gauges, the script commands and the VM setup. The declaration order lays them out
// as in the ROM
static const VecFx32 EMITTER_ADD_ALL_UP = { 0, FX32_ONE, 0 };
static const VecFx32 EMITTER_ADD_ALL_TARGET = { 0, 0, -FX32_ONE };
static const VecFx32 CIRCLE_EMITTER_TARGET = { 0, 0, -FX32_ONE };
static const VecFx32 EMITTER_MOVE_FROM_ORTHO_TARGET = { 0, 0, -FX32_ONE };
static const VMCommand MOVE_SCRIPT_COMMAND[] = {
    BattleViewEffectVM_CommandCameraMovePreset,
    BattleViewEffectVM_CommandCameraMove,
    BattleViewEffectVM_CommandCameraRotate,
    BattleViewEffectVM_CommandCameraShake,
    BattleViewEffectVM_CommandMultiCellSpriteCameraMode,
    BattleViewEffectVM_CommandCameraSave,
    BattleViewEffectVM_CommandParticleLoad,
    BattleViewEffectVM_CommandEmitterAdd,
    BattleViewEffectVM_CommandEmitterAddAt,
    BattleViewEffectVM_CommandEmitterAddOrtho,
    BattleViewEffectVM_CommandEmitterAddAll,
    BattleViewEffectVM_CommandParticleDelete,
    BattleViewEffectVM_CommandEmitterMove,
    BattleViewEffectVM_CommandEmitterMoveFrom,
    BattleViewEffectVM_CommandEmitterMoveOrtho,
    BattleViewEffectVM_CommandEmitterMoveFromOrtho,
    BattleViewEffectVM_CommandOrbitEmitters,
    BattleViewEffectVM_CommandOrbitEmittersAlt,
    BattleViewEffectVM_CommandMultiCellSpriteMoveXY,
    BattleViewEffectVM_CommandMultiCellSpriteCircle,
    BattleViewEffectVM_CommandMultiCellSpriteShake,
    BattleViewEffectVM_CommandMultiCellSpriteScale,
    BattleViewEffectVM_CommandMultiCellSpriteRotate,
    BattleViewEffectVM_CommandMultiCellSpriteAlpha,
    BattleViewEffectVM_CommandMultiCellSpriteMosaic,
    BattleViewEffectVM_CommandMultiCellSpriteBlink,
    BattleViewEffectVM_CommandMultiCellSpriteSetVanish,
    BattleViewEffectVM_CommandMultiCellSpritePaletteFade,
    BattleViewEffectVM_CommandMultiCellSpriteSetMode,
    BattleViewEffectVM_CommandMultiCellSpriteSetValue,
    BattleViewEffectVM_CommandMultiCellSpriteScaleTo,
    BattleViewEffectVM_CommandGaugeHide,
    BattleViewEffectVM_CommandSetTrainer,
    BattleViewEffectVM_CommandTrainerMove,
    BattleViewEffectVM_CommandMultiCellSpritePlayAnim,
    BattleViewEffectVM_CommandDeleteMultiCellSprite,
    BattleViewEffectVM_CommandLoadBg,
    BattleViewEffectVM_CommandBgMove,
    BattleViewEffectVM_CommandBgWave,
    BattleViewEffectVM_CommandBgPaletteAnim,
    BattleViewEffectVM_CommandBgSetPriority,
    BattleViewEffectVM_CommandSetAlphaBlend,
    BattleViewEffectVM_CommandPaletteFade,
    BattleViewEffectVM_CommandSetVanish,
    BattleViewEffect_QueueCommands,
    BattleViewEffectVM_CommandCellActorAdd,
    BattleViewEffectVM_CommandCellActorMove,
    BattleViewEffectVM_CommandCellActorScale,
    BattleViewEffectVM_CommandCellActorSetAnim,
    BattleViewEffectVM_CommandCellActorPaletteFade,
    BattleViewEffectVM_CommandCellActorDelete,
    BattleViewEffectVM_CommandGauge,
    BattleViewEffectVM_CommandPlaySE,
    BattleViewEffectVM_CommandStopSE,
    BattleViewEffectVM_CommandPanSE,
    BattleViewEffectVM_CommandMoveSE,
    BattleViewEffectVM_CommandWait,
    BattleViewEffectVM_CommandWaitFrames,
    BattleViewEffectVM_CommandSetYield,
    BattleViewEffectVM_CommandIfVarConst,
    BattleViewEffectVM_CommandIfVarVar,
    BattleViewEffectVM_CommandIfPokemonExists,
    BattleViewEffectVM_CommandSetValue,
    BattleViewEffectVM_CommandLoadVar,
    BattleViewEffectVM_CommandSetVar,
    BattleViewEffectVM_CommandMultiCellSpriteEffect,
    BattleViewEffectVM_CommandMultiCellSpriteSwap,
    BattleViewEffectVM_CommandPlayCry,
    BattleViewEffectVM_CommandSetBallSource,
    BattleViewEffectVM_CommandBallAdd,
    BattleViewEffectVM_CommandCall,
    BattleViewEffectVM_CommandReturn,
    BattleViewEffectVM_CommandJump,
    BattleViewEffectVM_CommandWaitExternal,
    BattleViewEffectVM_CommandChangeScript,
    BattleViewEffectVM_CommandWaitSide,
    BattleViewEffectVM_CommandMultiCellSpriteReset,
    BattleViewEffectVM_CommandEnd,
};
static const VecFx32 EMITTER_MOVE_ORTHO_UP = { 0, FX32_ONE, 0 };
static const VecFx32 EMITTER_MOVE_ORTHO_TARGET = { 0, 0, -FX32_ONE };
static const VecFx32 EMITTER_MOVE_FROM_ORTHO_UP = { 0, FX32_ONE, 0 };
static VecFx32 sCameraPositionWide = { FX32_CONST(8.7), FX32_CONST(7.7), FX32_CONST(23.8) };
static const VecFx32 EMITTER_ADD_ORTHO_TARGET = { 0, 0, -FX32_ONE };
static VecFx32 sCameraPositionTriple3 = { FX32_CONST(9.7), FX32_CONST(6.7), FX32_CONST(17.3) };
static const u32 GAUGE_KEPT_EFFECTS[] = { 0x235, 0x236, 0x24a, 0x24b, 0x24c, 0x24d, 0x24e, 0x24f, 0x250, 0x251, 0x252 };
static const VMInitParam EFFECT_VM_VM_INIT_PARAM = {
    16, 8, MOVE_SCRIPT_COMMAND, NELEMS(MOVE_SCRIPT_COMMAND), NULL, 0, 0
};
static const VecFx32 EMITTER_ADD_ORTHO_UP = { 0, FX32_ONE, 0 };
static const VecFx32 CIRCLE_EMITTER_UP = { 0, FX32_ONE, 0 };
static VecFx32 sCameraTargetTriple3 = { FX32_CONST(3), FX32_CONST(2.6), 0 };
static VecFx32 sCameraTargetWide = { FX32_CONST(2), FX32_CONST(3.6), FX32_CONST(6.5) };
static VecFx32 sCameraPositionRotation = { FX32_CONST(6.7), FX32_CONST(7.7), FX32_CONST(30.8) };
static VecFx32 sCameraPositionSingle[2] = { { 0x5ca6, FX32_CONST(5.95), 0x13cc3 },
                                            { 0x6994, FX32_CONST(6.95), 0x6e79 } };
static VecFx32 sCameraTargetRotation = { 0, FX32_CONST(3.6), FX32_CONST(13.5) };
static VecFx32 sCameraTargetSingle[2] = { { -0xe8d, FX32_CONST(1.85), 0x27f6 }, { -0x19f, FX32_CONST(2.85), -0xa654 } };
static s32 sTripleFoeSideEmitterCodes[8] = { 0, 0, EFFECT_VM_EMIT_DOUBLE_ENEMY_2, EFFECT_VM_EMIT_DOUBLE_PLAYER_2,
                                             0, 0, EFFECT_VM_EMIT_DOUBLE_ENEMY_1, EFFECT_VM_EMIT_DOUBLE_PLAYER_1 };
static s32 sTripleDefaultDefenderPositions[8] = {
    0, 0, BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_ENEMY_2, BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_PLAYER_2,
    0, 0, BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_ENEMY_1, BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_PLAYER_1
};
static VecFx32 sCameraPositionDouble[4] = { { FX32_CONST(2.7), FX32_CONST(5.2), FX32_CONST(17.3) },
                                            { 0x8994, FX32_CONST(6.95), 0x6e79 },
                                            { FX32_CONST(6.7), FX32_CONST(5.2), FX32_CONST(17.3) },
                                            { 0x4994, FX32_CONST(6.95), 0x6e79 } };
static s32 sTripleDefaultDefenderEmitterCodes[8] = {
    0, 0, EFFECT_VM_EMIT_DOUBLE_ENEMY_2, EFFECT_VM_EMIT_DOUBLE_PLAYER_2,
    0, 0, EFFECT_VM_EMIT_DOUBLE_ENEMY_1, EFFECT_VM_EMIT_DOUBLE_PLAYER_1
};
static VecFx32 sCameraTargetDouble[4] = { { FX32_CONST(-4), FX32_CONST(1.1), 0 },
                                          { 0x219f, FX32_CONST(2.85), -0xa654 },
                                          { 0, FX32_CONST(1.1), 0 },
                                          { -0x219f, FX32_CONST(2.85), -0xa654 } };
static VecFx32 sCameraTargetTriple[6] = { { FX32_CONST(-5), FX32_CONST(2.1), FX32_CONST(3) },
                                          { 0x519f, FX32_CONST(2.85), -0xa654 },
                                          { -0xe8d, FX32_CONST(1.85), 0x27f6 },
                                          { -0x19f, FX32_CONST(2.85), -0xa654 },
                                          { FX32_CONST(5), FX32_CONST(2.1), FX32_CONST(3) },
                                          { -0x419f, FX32_CONST(2.85), -0xa654 } };
static VecFx32 sCameraPositionTriple[6] = { { FX32_CONST(1.7), FX32_CONST(6.2), FX32_CONST(20.3) },
                                            { 0xb994, FX32_CONST(6.95), 0x6e79 },
                                            { 0x5ca6, FX32_CONST(5.95), 0x13cc3 },
                                            { 0x6994, FX32_CONST(6.95), 0x6e79 },
                                            { FX32_CONST(6.7), FX32_CONST(6.2), FX32_CONST(20.3) },
                                            { 0x2994, FX32_CONST(6.95), 0x6e79 } };

VM *BattleViewEffectVM_Create(TCBManager *tcbManager, HeapID heapId) {
    BtlvEffvm *wk = GFL_HeapAllocate(heapId, sizeof(BtlvEffvm), TRUE, "btlv_effvm.c", 718);
    VM *vm;
    int i;

    wk->heapId = heapId;
    wk->tcbManager = tcbManager;
    wk->ret = TRUE;
    wk->multiCellSpriteCameraMode = EFFECT_VM_MULTI_CELL_SPRITE_CAMERA_DEPTH;
    for (i = 0; i < EFFECT_VM_PARTICLE_CAPACITY; i++) {
        wk->particleIds[i] = -1;
    }
    for (i = 0; i < 4; i++) {
        wk->cellActorIndexes[i] = -1;
    }
    for (i = 0; i < EFFECT_VM_VOICE_CAPACITY; i++) {
        wk->voices[i] = -1;
    }
    vm = VM_Create(heapId, &EFFECT_VM_VM_INIT_PARAM);
    VM_ChangeEnv(vm, wk);
    return vm;
}

BOOL BattleViewEffectVM_Main(VM *vm) {
    BOOL running = VM_Run(vm);
    BtlvEffvm *wk = VM_GetEnv(vm);

    if (wk->paused) {
        return FALSE;
    }
    if (!running && wk->script != NULL) {
        BattleViewEffect_SetGaugeDrawEnableBySide(1, BATTLE_VIEW_GAUGE_SIDE_BOTH);
        if (!wk->isEffect) {
            BattleViewEffectVM_StartBgmFade(wk, 0x6b000, 0x7f000, 20);
        }
        GFL_HeapFree(wk->script);
        wk->script = NULL;
    }
    return running;
}

void BattleViewEffectVM_Delete(VM *vm) {
    BtlvEffvm *wk = VM_GetEnv(vm);

    BattleViewEffectVM_Stop(vm);
    GFL_HeapFree(wk);
    VM_Free(vm);
}

void BattleViewEffectVM_Start(VM *vm, u32 attacker, u32 defender, u16 move, BattleViewEffectVMParam *param) {
    BtlvEffvm *wk = VM_GetEnv(vm);
    u32 offset;
    BOOL visible;
    void *script;

    wk->script = NULL;
    BattleViewEffect_EndTaskGroup(BATTLE_VIEW_EFFECT_TASK_SCRIPT);
    if (param != NULL) {
        wk->param = *param;
    } else {
        MIi_CpuClear16(0, &wk->param, sizeof(BattleViewEffectVMParam));
    }
    wk->attacker = attacker;
    wk->defender = defender;
    wk->multiCellSpriteCameraMode = EFFECT_VM_MULTI_CELL_SPRITE_CAMERA_DEPTH;
    wk->move = move;
    if (wk->move >= BATTLE_VIEW_EFFECT_FIRST && (wk->move == 0x261 || wk->move == 0x262) && wk->lastMove == wk->move &&
        wk->lastAttacker == attacker) {
        return;
    }
    wk->lastMove = wk->move;
    wk->lastAttacker = attacker;
    if (BattleViewEffectVM_IsGaugeKeptEffect(wk->move) == FALSE) {
        BattleViewEffect_SetPokemonReverse(0);
    }
    if (wk->move < BATTLE_VIEW_EFFECT_FIRST) {
        wk->script = GFL_ArcSystemReadHeapNew(ARCID_BTLV_EFFVM_MOVE_SCRIPTS, move, HEAPID_TAIL(wk->heapId));
        if (wk->move != MOVE_TRANSFORM && wk->move != MOVE_MIRROR_MOVE && wk->move != MOVE_NATURE_POWER) {
            BattleViewEffect_SetGaugeDrawEnableBySide(0, BATTLE_VIEW_GAUGE_SIDE_BOTH);
        }
        GFL_BGSystemSetBGEnabled(1, FALSE);
        GFL_BGSystemSetBGEnabled(2, FALSE);
        GFL_BGSystemSetBGEnabled(3, FALSE);
        wk->isEffect = FALSE;
        BattleViewEffectVM_StartBgmFade(wk, 0x7f000, 0x6b000, 20);
    } else {
        wk->script = GFL_ArcSystemReadHeapNew(ARCID_BTLV_EFFVM_EFFECT_SCRIPTS, move - BATTLE_VIEW_EFFECT_FIRST,
                                              HEAPID_TAIL(wk->heapId));
        wk->isEffect = TRUE;
        if (move >= 0x256 && !(reg_G2_BLDALPHA & 0x1f)) {
            GFL_BGSystemSetBGEnabled(1, FALSE);
        }
    }
    offset = 4;
    if (param != NULL) {
        if (*(u8 *)wk->script <= param->variant) {
            param->variant = 0;
        }
        offset += param->variant * 0x38;
    }
    visible = FALSE;
    if (BattleViewMultiCellSprite_Exists(BattleViewEffect_GetMultiCellSprite(), wk->attacker)) {
        if (((wk->move == MOVE_FUTURE_SIGHT || wk->move == MOVE_DOOM_DESIRE) && param->variant == 1) ||
            wk->move == MOVE_TRANSFORM || wk->move == MOVE_MIRROR_MOVE || wk->move == MOVE_NATURE_POWER) {
        } else {
            visible = BattleViewMultiCellSprite_GetFlags(BattleViewEffect_GetMultiCellSprite(), wk->attacker) &
                      BATTLE_VIEW_MULTI_CELL_SPRITE_FLAG_SUBSTITUTE_ACTIVE;
        }
    }
    if (wk->move == 0x27e) {
        wk->skipReverseRestore = TRUE;
    }
    if (wk->move == 0x291) {
        wk->skipReverseRestore = FALSE;
    }
    if (wk->move == 0x27e && visible) {
        wk->savedScript = wk->script;
        wk->savedOffset = offset;
        wk->script = GFL_ArcSystemReadHeapNew(ARCID_BTLV_EFFVM_EFFECT_SCRIPTS, 51, HEAPID_TAIL(wk->heapId));
        wk->isEffect = TRUE;
        wk->substituteRestore = TRUE;
        offset = 4;
    } else if (!wk->isEffect && wk->move != MOVE_TRANSFORM && !wk->substituteRestore && visible) {
        wk->savedScript = wk->script;
        wk->savedOffset = offset;
        wk->script = GFL_ArcSystemReadHeapNew(ARCID_BTLV_EFFVM_EFFECT_SCRIPTS, 51, HEAPID_TAIL(wk->heapId));
        wk->isEffect = TRUE;
        offset = 4;
    }
    script = wk->script;
    wk->value = 0;
    wk->sePlayed = FALSE;
    wk->ballSource = EFFECT_VM_BALL_SOURCE_ITEM;
    VM_LoadScript(vm, (u8 *)wk->script + *(u32 *)((u8 *)script + offset));
}

void BattleViewEffectVM_Stop(VM *vm) {
    BtlvEffvm *wk = VM_GetEnv(vm);

    if (wk->script != NULL) {
        BattleViewEffectVM_CommandEnd(vm, VM_GetEnv(vm));
        GFL_HeapFree(wk->script);
        wk->script = NULL;
    }
}

void BattleViewEffectVM_Resume(VM *vm) {
    BtlvEffvm *wk = VM_GetEnv(vm);

    wk->paused = FALSE;
}

s32 BattleViewEffectVM_GetScriptKind(VM *vm) {
    BtlvEffvm *wk = VM_GetEnv(vm);
    s32 ret = -1;

    if (wk->script != NULL) {
        ret = wk->isEffect;
    }
    return ret;
}

void BattleViewEffectVMParam_Clear(BattleViewEffectVMParam *param) {
    param->target = 0;
    param->variant = 0;
    param->param2 = 0;
    param->shakes = 0;
    param->caught = 0;
    param->critical = 0;
    param->itemNumber = 0;
}

void BattleViewEffectVM_PlaySEAt(VM *vm, u32 se, u32 player, u32 pan, int pitch, int volume, int modDepth, int modSpeed,
                                 int wait) {
    BtlvEffvm *wk = VM_GetEnv(vm);
    BattleViewEffectVMSeWork *work;

    if (BattleViewEffect_GetMuteSE() == TRUE) {
        return;
    }
    wk->sePlayed = TRUE;
    if (pan == EFFECT_VM_PAN_CENTER) {
        pan = 0;
    } else if (pan <= EFFECT_VM_PAN_RIGHT) {
        pan = (pan & 1) ? 127 : -128;
    } else {
        pan = (BattleViewEffectVM_GetTargetPosition(vm, pan) & 1) ? 127 : -128;
    }
    if (modDepth > 255) {
        modDepth = 255;
    }
    if (modSpeed > 255) {
        modSpeed = 255;
    }
    if (wait == 0) {
        BattleViewEffectVM_PlaySENow(se, player, pan, pitch, volume, modDepth, modSpeed);
        return;
    }
    work = GFL_HeapAllocate(HEAPID_TAIL(wk->heapId), sizeof(BattleViewEffectVMSeWork), FALSE, "btlv_effvm.c", 1168);
    work->wk = wk;
    work->se = se;
    work->player = player;
    work->pan = pan;
    work->wait = wait;
    work->pitch = pitch;
    work->volume = volume;
    work->modDepth = modDepth;
    work->modSpeed = modSpeed;
    wk->seDelayed = TRUE;
    BattleViewEffect_AddTask(GFL_TCBManagerAddTask(wk->tcbManager, BattleViewEffectVM_SeWaitTask, work, 0),
                             BattleViewEffectVM_SeWaitTaskRemove, BATTLE_VIEW_EFFECT_TASK_SCRIPT);
}

void BattleViewEffectVM_SlideSE(VM *vm, u32 player, u32 type, u32 param, int start, int end, int delay, int frames,
                                int stepWait, int count) {
    BtlvEffvm *wk = VM_GetEnv(vm);
    BattleViewEffectVMSeMoveWork *work =
        GFL_HeapAllocate(HEAPID_TAIL(wk->heapId), sizeof(BattleViewEffectVMSeMoveWork), FALSE, "btlv_effvm.c", 1204);

    work->wk = wk;
    work->player = player;
    work->type = type;
    work->param = param;
    work->start = start;
    work->end = end;
    work->delay = delay;
    work->frames = frames;
    work->framesReset = frames;
    work->stepWait = 0;
    work->stepWaitReset = stepWait;
    work->count = count * 2;
    if (type == EFFECT_VM_SE_MOVE_SWING && work->count == 0) {
        work->count = 2;
    }
    work->value = FX32_CONST(work->start);
    work->step = FX_Div(FX32_CONST(work->end - work->start), FX32_CONST(work->frames));
    BattleViewEffect_AddTask(GFL_TCBManagerAddTask(wk->tcbManager, BattleViewEffectVM_SeMoveTask, work, 0),
                             BattleViewEffectVM_SeMoveTaskRemove, BATTLE_VIEW_EFFECT_TASK_SCRIPT);
    wk->seSliding = TRUE;
}

void BattleViewEffectVM_ReleaseVoices(VM *vm) {
    BtlvEffvm *wk = VM_GetEnv(vm);
    int i;

    for (i = 0; i < EFFECT_VM_VOICE_CAPACITY; i++) {
        if (wk->voices[i] != -1) {
            PokemonVoice_Release(wk->voices[i]);
        }
    }
}

void BattleViewEffectVM_ClearLastEffect(VM *vm) {
    BtlvEffvm *wk = VM_GetEnv(vm);

    wk->lastMove = 0;
    wk->lastAttacker = 0;
}

static BOOL BattleViewEffectVM_CommandCameraMovePreset(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    VecFx32 pos;
    VecFx32 target;
    int moveType = VM_Read32(vm);
    int positionType = VM_Read32(vm);
    int frames = VM_Read32(vm);
    int wait = VM_Read32(vm);
    int brakeFrames = VM_Read32(vm);
    int rule;
    int battler;

    if (wk->cameraLocked) {
        return wk->ret;
    }
    if (positionType == EFFECT_VM_CAMERA_SAVED && wk->cameraSaved == FALSE) {
        positionType = EFFECT_VM_CAMERA_DEFAULT;
    }
    if (positionType != EFFECT_VM_CAMERA_DEFAULT && positionType != EFFECT_VM_CAMERA_ATTACKER_SLOT &&
        positionType != EFFECT_VM_CAMERA_DEFENDER_SLOT && positionType != EFFECT_VM_CAMERA_WIDE &&
        positionType != EFFECT_VM_CAMERA_DEFAULT_ALT) {
        BattleViewEffectVM_ResetMultiCellSprite(wk);
    } else {
        wk->cameraReset = TRUE;
    }
    switch (positionType) {
    case EFFECT_VM_CAMERA_ATTACKER_SLOT:
    case EFFECT_VM_CAMERA_DEFENDER_SLOT:
        rule = BattleViewEffect_GetBattleStyle();
        battler = positionType == EFFECT_VM_CAMERA_ATTACKER_SLOT ? wk->attacker : wk->defender;
        switch (rule) {
        case BTL_STYLE_SINGLE:
            return wk->ret;
        case BTL_STYLE_DOUBLE:
        case BTL_STYLE_TRIPLE:
            switch (battler) {
            case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_PLAYER_1:
                positionType = EFFECT_VM_CAMERA_PLAYER_1;
                break;
            case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_ENEMY_1:
                positionType = EFFECT_VM_CAMERA_DEFAULT;
                if (rule != BTL_STYLE_DOUBLE) {
                    positionType = EFFECT_VM_CAMERA_TRIPLE_ENEMY_1;
                }
                break;
            case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_PLAYER_2:
                positionType = EFFECT_VM_CAMERA_PLAYER_2;
                if (rule != BTL_STYLE_DOUBLE) {
                    positionType = EFFECT_VM_CAMERA_DEFAULT;
                }
                break;
            case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_ENEMY_2:
                positionType = EFFECT_VM_CAMERA_DEFAULT;
                break;
            case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_PLAYER_3:
                positionType = EFFECT_VM_CAMERA_DEFAULT;
                if (rule != BTL_STYLE_DOUBLE) {
                    positionType = EFFECT_VM_CAMERA_PLAYER_3;
                }
                break;
            case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_SINGLE_PLAYER:
            case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_SINGLE_ENEMY:
            case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_ENEMY_3:
            default:
                return wk->ret;
            }
            break;
        case BTL_STYLE_ROTATION:
            if (battler == BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_PLAYER_2 ||
                battler == BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_PLAYER_3) {
                positionType = EFFECT_VM_CAMERA_ROTATION_BENCH;
            }
            break;
        }
        break;
    case EFFECT_VM_CAMERA_WIDE:
        rule = BattleViewEffect_GetBattleStyle();
        if (rule == BTL_STYLE_SINGLE || rule == BTL_STYLE_ROTATION) {
            return wk->ret;
        }
        break;
    case EFFECT_VM_CAMERA_WIDE_OR_FLAT:
        rule = BattleViewEffect_GetBattleStyle();
        if (rule == BTL_STYLE_SINGLE || rule == BTL_STYLE_ROTATION) {
            BattleViewMultiCellSprite_SetFlatAll(BattleViewEffect_GetMultiCellSprite());
            return wk->ret;
        } else {
            positionType = EFFECT_VM_CAMERA_WIDE;
        }
        break;
    case EFFECT_VM_CAMERA_ATTACKER_SIDE:
        rule = BattleViewEffect_GetBattleStyle();
        if (rule == BTL_STYLE_SINGLE || rule == BTL_STYLE_ROTATION) {
            positionType = wk->attacker;
        } else if (wk->attacker & 1) {
            positionType = EFFECT_VM_CAMERA_SINGLE_ENEMY;
        } else {
            positionType = EFFECT_VM_CAMERA_WIDE;
        }
        break;
    case EFFECT_VM_CAMERA_DEFAULT_ALT:
        positionType = EFFECT_VM_CAMERA_DEFAULT;
        break;
    case EFFECT_VM_CAMERA_ATTACKER:
    case EFFECT_VM_CAMERA_ATTACKER_ALT:
        rule = BattleViewEffect_GetBattleStyle();
        positionType = wk->attacker;
        if (rule == BTL_STYLE_ROTATION &&
            (positionType == EFFECT_VM_CAMERA_PLAYER_2 || positionType == EFFECT_VM_CAMERA_PLAYER_3)) {
            positionType = EFFECT_VM_CAMERA_ROTATION_BENCH;
        }
        break;
    case EFFECT_VM_CAMERA_DEFENDER:
    case EFFECT_VM_CAMERA_DEFENDER_ALT:
        switch (wk->param.target) {
        case MOVE_TARGET_SELECTED:
        case MOVE_TARGET_USER_OR_ALLY:
        case MOVE_TARGET_ALLY:
        case MOVE_TARGET_FOE:
            positionType = wk->defender;
            if (positionType == BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_NONE) {
                positionType = (wk->attacker & 1) ^ 1;
            }
            break;
        case MOVE_TARGET_ADJACENT_FOES:
        case MOVE_TARGET_USER:
        case MOVE_TARGET_RANDOM_FOE:
        case MOVE_TARGET_DEPENDS:
            positionType = wk->defender;
            if (positionType != BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_NONE) {
                break;
            }
            // fallthrough
        case MOVE_TARGET_FOE_SIDE:
            positionType = (wk->attacker & 1) ^ 1;
            break;
        case MOVE_TARGET_USER_PARTY:
        case MOVE_TARGET_USER_SIDE:
            positionType = wk->attacker & 1;
            break;
        case MOVE_TARGET_ALL_ADJACENT:
        case MOVE_TARGET_ALL:
        case MOVE_TARGET_FIELD:
            rule = BattleViewEffect_GetBattleStyle();
            if (rule == BTL_STYLE_SINGLE || rule == BTL_STYLE_ROTATION) {
                positionType = (wk->attacker & 1) ^ 1;
            } else {
                positionType = EFFECT_VM_CAMERA_WIDE;
            }
            break;
        }
        break;
    }
    switch (positionType) {
    case EFFECT_VM_CAMERA_SINGLE_PLAYER:
    case EFFECT_VM_CAMERA_SINGLE_ENEMY:
        pos.x = sCameraPositionSingle[positionType].x;
        pos.y = sCameraPositionSingle[positionType].y;
        pos.z = sCameraPositionSingle[positionType].z;
        target.x = sCameraTargetSingle[positionType].x;
        target.y = sCameraTargetSingle[positionType].y;
        target.z = sCameraTargetSingle[positionType].z;
        break;
    case EFFECT_VM_CAMERA_PLAYER_1:
    case EFFECT_VM_CAMERA_ENEMY_1:
    case EFFECT_VM_CAMERA_PLAYER_2:
    case EFFECT_VM_CAMERA_ENEMY_2:
        rule = BattleViewEffect_GetBattleStyle();
        if (rule == BTL_STYLE_ROTATION) {
            pos.x = sCameraPositionSingle[positionType - 2].x;
            pos.y = sCameraPositionSingle[positionType - 2].y;
            pos.z = sCameraPositionSingle[positionType - 2].z;
            target.x = sCameraTargetSingle[positionType - 2].x;
            target.y = sCameraTargetSingle[positionType - 2].y;
            target.z = sCameraTargetSingle[positionType - 2].z;
            break;
        }
        if (rule == BTL_STYLE_DOUBLE) {
            pos.x = sCameraPositionDouble[positionType - 2].x;
            pos.y = sCameraPositionDouble[positionType - 2].y;
            pos.z = sCameraPositionDouble[positionType - 2].z;
            target.x = sCameraTargetDouble[positionType - 2].x;
            target.y = sCameraTargetDouble[positionType - 2].y;
            target.z = sCameraTargetDouble[positionType - 2].z;
            break;
        }
        pos.x = sCameraPositionTriple[positionType - 2].x;
        pos.y = sCameraPositionTriple[positionType - 2].y;
        pos.z = sCameraPositionTriple[positionType - 2].z;
        target.x = sCameraTargetTriple[positionType - 2].x;
        target.y = sCameraTargetTriple[positionType - 2].y;
        target.z = sCameraTargetTriple[positionType - 2].z;
        break;
    case EFFECT_VM_CAMERA_PLAYER_3:
    case EFFECT_VM_CAMERA_ENEMY_3:
        pos.x = sCameraPositionTriple[positionType - 2].x;
        pos.y = sCameraPositionTriple[positionType - 2].y;
        pos.z = sCameraPositionTriple[positionType - 2].z;
        target.x = sCameraTargetTriple[positionType - 2].x;
        target.y = sCameraTargetTriple[positionType - 2].y;
        target.z = sCameraTargetTriple[positionType - 2].z;
        break;
    case EFFECT_VM_CAMERA_SAVED:
        pos.x = wk->camPos.x;
        pos.y = wk->camPos.y;
        pos.z = wk->camPos.z;
        target.x = wk->camTarget.x;
        target.y = wk->camTarget.y;
        target.z = wk->camTarget.z;
        break;
    case EFFECT_VM_CAMERA_WIDE:
        pos.x = sCameraPositionWide.x;
        pos.y = sCameraPositionWide.y;
        pos.z = sCameraPositionWide.z;
        target.x = sCameraTargetWide.x;
        target.y = sCameraTargetWide.y;
        target.z = sCameraTargetWide.z;
        if (wk->cameraReset) {
            BattleViewEffectVM_ScaleAllMultiCellSprite(0xa66, 0xb9a, frames, wait, 0);
            wk->multiCellSpriteScaled = TRUE;
        }
        break;
    case EFFECT_VM_CAMERA_ROTATION_BENCH:
        pos.x = sCameraPositionRotation.x;
        pos.y = sCameraPositionRotation.y;
        pos.z = sCameraPositionRotation.z;
        target.x = sCameraTargetRotation.x;
        target.y = sCameraTargetRotation.y;
        target.z = sCameraTargetRotation.z;
        if (wk->cameraReset) {
            BattleViewEffectVM_ScaleAllMultiCellSprite(0xa66, 0xb9a, frames, wait, 0);
            wk->multiCellSpriteScaled = TRUE;
        }
        break;
    case EFFECT_VM_CAMERA_TRIPLE_ENEMY_1:
        pos.x = sCameraPositionTriple3.x;
        pos.y = sCameraPositionTriple3.y;
        pos.z = sCameraPositionTriple3.z;
        target.x = sCameraTargetTriple3.x;
        target.y = sCameraTargetTriple3.y;
        target.z = sCameraTargetTriple3.z;
        break;
    default:
        BattleViewCamera_GetDefaultPositionTarget(&pos, &target);
        if (wk->multiCellSpriteScaled) {
            BattleViewEffectVM_ScaleAllMultiCellSprite(FX32_ONE, FX32_ONE, frames, wait, 0);
            wk->multiCellSpriteScaled = FALSE;
        }
        break;
    }
    switch (moveType) {
    case EFFECT_VM_CAMERA_MOVE_SET:
        BattleViewCamera_SetPositionTarget(BattleViewEffect_GetCamera(), &pos, &target);
        break;
    case EFFECT_VM_CAMERA_MOVE_TO:
        BattleViewCamera_MoveTo(BattleViewEffect_GetCamera(), &pos, &target, frames, wait, brakeFrames);
        break;
    }
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandCameraMove(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    int moveType = VM_Read32(vm);
    VecFx32 pos;
    VecFx32 target;
    VecFx32 curPos;
    VecFx32 currentTarget;
    int frames;
    int wait;
    int brakeFrames;

    pos.x = VM_Read32(vm);
    pos.y = VM_Read32(vm);
    pos.z = VM_Read32(vm);
    target.x = VM_Read32(vm);
    target.y = VM_Read32(vm);
    target.z = VM_Read32(vm);
    frames = VM_Read32(vm);
    wait = VM_Read32(vm);
    brakeFrames = VM_Read32(vm);
    BattleViewEffectVM_ResetMultiCellSprite(wk);
    switch (moveType) {
    case EFFECT_VM_CAMERA_MOVE_SET:
        BattleViewCamera_SetPositionTarget(BattleViewEffect_GetCamera(), &pos, &target);
        break;
    case EFFECT_VM_CAMERA_MOVE_TO:
        BattleViewCamera_MoveTo(BattleViewEffect_GetCamera(), &pos, &target, frames, wait, brakeFrames);
        break;
    case EFFECT_VM_CAMERA_MOVE_BY:
        BattleViewCamera_GetPositionTarget(BattleViewEffect_GetCamera(), &curPos, &currentTarget);
        VEC_Add(&curPos, &pos, &pos);
        VEC_Add(&currentTarget, &target, &target);
        BattleViewCamera_MoveTo(BattleViewEffect_GetCamera(), &pos, &target, frames, wait, brakeFrames);
        break;
    }
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandCameraRotate(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    int moveType = VM_Read32(vm);
    s32 pitch = VM_Read32(vm);
    s32 yaw = VM_Read32(vm);
    int frames = VM_Read32(vm);
    int wait = VM_Read32(vm);
    int brakeFrames = VM_Read32(vm);
    VecFx32 pos;
    VecFx32 target;

    BattleViewEffectVM_ResetMultiCellSprite(wk);
    switch (moveType) {
    case EFFECT_VM_CAMERA_MOVE_SET:
        BattleViewCamera_Rotate(BattleViewEffect_GetCamera(), pitch, yaw);
        break;
    case EFFECT_VM_CAMERA_MOVE_TO:
        BattleViewCamera_CalculationRotatedPosition(BattleViewEffect_GetCamera(), pitch, yaw, &pos, &target);
        BattleViewCamera_MoveTo(BattleViewEffect_GetCamera(), &pos, &target, frames, wait, brakeFrames);
        break;
    }
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandCameraShake(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    int dir = VM_Read32(vm);
    fx32 amplitude = VM_Read32(vm);
    int unused = VM_Read32(vm);
    int frames = VM_Read32(vm);
    int wait = VM_Read32(vm);
    int count = VM_Read32(vm);

    BattleViewCamera_Shake(BattleViewEffect_GetCamera(), dir, amplitude, unused, frames, wait, count);
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandMultiCellSpriteCameraMode(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    int type = VM_Read32(vm);
    int count;
    int i;
    int positions[8];

    if (VM_Read32(vm) == 0) {
        wk->multiCellSpriteCameraMode = type;
        BattleViewEffectVM_ResetMultiCellSprite(wk);
    } else {
        count = BattleViewEffectVM_GetTargetPositions(wk, EFFECT_VM_ATTACKER, positions);
        if (count != 0) {
            for (i = 0; i < count; i++) {
                if (type == EFFECT_VM_MULTI_CELL_SPRITE_CAMERA_DEPTH) {
                    BattleViewMultiCellSprite_ClearFlat(BattleViewEffect_GetMultiCellSprite(), positions[i]);
                } else {
                    BattleViewMultiCellSprite_SetFlat(BattleViewEffect_GetMultiCellSprite(), positions[i]);
                }
            }
        }
    }
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandCameraSave(VM *vm, void *env) {
    BtlvEffvm *wk = env;

    wk->cameraSaved = TRUE;
    BattleViewCamera_GetPositionTarget(BattleViewEffect_GetCamera(), &wk->camPos, &wk->camTarget);
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandParticleLoad(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    u32 fileId = BattleViewEffectVM_GetBallParticleId(wk, VM_Read32(vm));
    int index;
    void *work;
    void *resource;
    BattleViewEffectVMParticleVBlankWork *vblank;

    if (BattleViewEffectVM_FindOrAddParticleId(wk, fileId, &index) == TRUE) {
        work = GFL_HeapAllocate(HEAPID_TAIL(wk->heapId), 0x4800, FALSE, "btlv_effvm.c", 1912);
        resource = Particle_ReadResource(ARCID_BTLV_EFFVM_PARTICLES, fileId, HEAPID_TAIL(wk->heapId));
        if (work != NULL && resource != NULL) {
            wk->particles[index] = Particle_CreateSystemEx(work, 0x4800, FALSE, 5, 6, 54, HEAPID_TAIL(wk->heapId));
            if (wk->particles[index] != NULL) {
                Particle_SetResourceNoUpload(wk->particles[index], resource);
                vblank = GFL_HeapAllocate(HEAPID_TAIL(wk->heapId), sizeof(BattleViewEffectVMParticleVBlankWork), FALSE,
                                          "btlv_effvm.c", 1922);
                vblank->wk = wk;
                vblank->particle = wk->particles[index];
                vblank->resource = resource;
                wk->particleLoading = TRUE;
                BattleViewEffect_AddTask(GFL_VBlankTCBAdd(BattleViewEffectVM_ParticleUploadTask, vblank, 0), NULL,
                                         BATTLE_VIEW_EFFECT_TASK_SCRIPT);
                VM_SetNativeCallback(vm, BattleViewEffectVM_WaitParticleLoadNative);
                BattleViewEffectVM_SetEmitterCount(wk, index, resource);
            }
        }
        if (wk->particles[index] == NULL) {
            if (work != NULL) {
                GFL_HeapFree(work);
            }
            if (resource != NULL) {
                GFL_HeapFree(resource);
            }
            wk->particleIds[index] = -1;
        }
    }
    return TRUE;
}

static BOOL BattleViewEffectVM_CommandEmitterAdd(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    BattleViewEffectVMEmitParam *param =
        GFL_HeapAllocate(HEAPID_TAIL(wk->heapId), sizeof(BattleViewEffectVMEmitParam), TRUE, "btlv_effvm.c", 1965);
    int index = BattleViewEffectVM_FindParticleId(wk, BattleViewEffectVM_GetBallParticleId(wk, VM_Read32(vm)));
    int resourceId = VM_Read32(vm);

    param->vm = vm;
    param->from = VM_Read32(vm);
    param->to = VM_Read32(vm);
    param->offset.x = 0;
    param->offset.y = VM_Read32(vm);
    param->offset.z = 0;
    param->arcAngle = VM_Read32(vm);
    VM_Read32(vm);
    param->radiusScale = VM_Read32(vm);
    param->lifeTimeScale = VM_Read32(vm);
    param->scaleScale = VM_Read32(vm);
    param->cameraScale = VM_Read32(vm);
    if (param->to == EFFECT_VM_EMIT_EXPLICIT) {
        param->to = param->from;
    }
    if (index != EFFECT_VM_PARTICLE_CAPACITY) {
        BattleViewEffectVM_AddEmitters(wk, param, index, resourceId);
    }
    GFL_HeapFree(param);
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandEmitterAddAt(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    BattleViewEffectVMEmitParam *param =
        GFL_HeapAllocate(HEAPID_TAIL(wk->heapId), sizeof(BattleViewEffectVMEmitParam), TRUE, "btlv_effvm.c", 2016);
    int index = BattleViewEffectVM_FindParticleId(wk, BattleViewEffectVM_GetBallParticleId(wk, VM_Read32(vm)));
    int resourceId = VM_Read32(vm);

    param->vm = vm;
    param->from = EFFECT_VM_EMIT_EXPLICIT;
    param->to = EFFECT_VM_EMIT_EXPLICIT;
    param->fromPosition.x = VM_Read32(vm);
    param->fromPosition.y = VM_Read32(vm);
    param->fromPosition.z = VM_Read32(vm);
    param->toPosition.x = VM_Read32(vm);
    param->toPosition.y = VM_Read32(vm);
    param->toPosition.z = VM_Read32(vm);
    param->offset.x = 0;
    param->offset.y = VM_Read32(vm);
    param->offset.z = 0;
    param->arcAngle = VM_Read32(vm);
    VM_Read32(vm);
    param->radiusScale = VM_Read32(vm);
    param->lifeTimeScale = VM_Read32(vm);
    param->scaleScale = VM_Read32(vm);
    param->cameraScale = VM_Read32(vm);
    if (index != EFFECT_VM_PARTICLE_CAPACITY) {
        if (Particle_CreateEmitterWithCallback(wk->particles[index], resourceId, BattleViewEffectVM_InitEmitter,
                                               param) == (SPLEmitter *)-1) {
            GFL_HeapFree(param);
        }
    } else {
        GFL_HeapFree(param);
    }
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandEmitterAddOrtho(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    BattleViewEffectVMEmitParam *param =
        GFL_HeapAllocate(HEAPID_TAIL(wk->heapId), sizeof(BattleViewEffectVMEmitParam), TRUE, "btlv_effvm.c", 2073);
    int index = BattleViewEffectVM_FindParticleId(wk, BattleViewEffectVM_GetBallParticleId(wk, VM_Read32(vm)));
    int resourceId = VM_Read32(vm);

    param->vm = vm;
    param->from = VM_Read32(vm);
    param->to = VM_Read32(vm);
    param->offset.x = VM_Read32(vm);
    param->offset.y = VM_Read32(vm);
    param->offset.z = VM_Read32(vm);
    param->radiusScale = VM_Read32(vm);
    param->lifeTimeScale = VM_Read32(vm);
    param->scaleScale = VM_Read32(vm);
    param->cameraScale = VM_Read32(vm);
    param->offsetMode = EFFECT_VM_EMITTER_PROJECT_MIRROR;
    if (param->from == EFFECT_VM_EMIT_SCREEN_ATTACKER) {
        param->from = EFFECT_VM_EMIT_ATTACKER;
        param->offsetMode = EFFECT_VM_EMITTER_PROJECT;
    }
    if (param->to == EFFECT_VM_EMIT_EXPLICIT) {
        param->to = param->from;
    }
    if (index != EFFECT_VM_PARTICLE_CAPACITY) {
        G3DCameraProjection projection;
        VecFx32 pos = { 0, 0, 0 };
        VecFx32 up = EMITTER_ADD_ORTHO_UP;
        VecFx32 target = EMITTER_ADD_ORTHO_TARGET;

        projection.type = G3DCAM_PROJECTION_ORTHO;
        projection.param1 = FX32_CONST(3);
        projection.param2 = FX32_CONST(-3);
        projection.param3 = FX32_CONST(-4);
        projection.param4 = FX32_CONST(4);
        projection.near = FX32_ONE;
        projection.far = FX32_CONST(512);
        projection.ndcRangeOverride = FX32_ONE;

        if (Particle_GetCamera(wk->particles[index]) == NULL) {
            Particle_SetCamera(wk->particles[index], &projection, 0x2000, &pos, &up, &target, HEAPID_TAIL(wk->heapId));
        }
        BattleViewEffectVM_AddEmitters(wk, param, index, resourceId);
    }
    GFL_HeapFree(param);
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandEmitterAddAll(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    BattleViewEffectVMEmitParam *param =
        GFL_HeapAllocate(HEAPID_TAIL(wk->heapId), sizeof(BattleViewEffectVMEmitParam), TRUE, "btlv_effvm.c", 2146);
    int index = BattleViewEffectVM_FindParticleId(wk, BattleViewEffectVM_GetBallParticleId(wk, VM_Read32(vm)));
    int count = BattleViewEffectVM_GetEmitterCount(wk, index);
    BOOL ortho;
    int i;

    param->vm = vm;
    param->from = VM_Read32(vm);
    param->to = VM_Read32(vm);
    param->offset.x = 0;
    param->offset.y = VM_Read32(vm);
    param->offset.z = 0;
    param->arcAngle = VM_Read32(vm);
    ortho = VM_Read32(vm);
    param->radiusScale = VM_Read32(vm);
    param->lifeTimeScale = VM_Read32(vm);
    param->scaleScale = VM_Read32(vm);
    param->cameraScale = VM_Read32(vm);
    if (index != EFFECT_VM_PARTICLE_CAPACITY) {
        if (ortho) {
            G3DCameraProjection projection;
            VecFx32 pos = { 0, 0, 0 };
            VecFx32 up = EMITTER_ADD_ALL_UP;
            VecFx32 target = EMITTER_ADD_ALL_TARGET;

            projection.type = G3DCAM_PROJECTION_ORTHO;
            projection.param1 = FX32_CONST(3);
            projection.param2 = FX32_CONST(-3);
            projection.param3 = FX32_CONST(-4);
            projection.param4 = FX32_CONST(4);
            projection.near = FX32_ONE;
            projection.far = FX32_CONST(512);
            projection.ndcRangeOverride = FX32_ONE;

            if (Particle_GetCamera(wk->particles[index]) == NULL) {
                Particle_SetCamera(wk->particles[index], &projection, 0x2000, &pos, &up, &target,
                                   HEAPID_TAIL(wk->heapId));
            }
            param->offsetMode = EFFECT_VM_EMITTER_PROJECT;
        }
        if (param->to == EFFECT_VM_EMIT_EXPLICIT) {
            param->to = param->from;
        }
        for (i = 0; i < count; i++) {
            BattleViewEffectVM_AddEmitters(wk, param, index, i);
        }
    }
    GFL_HeapFree(param);
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandParticleDelete(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    int index = BattleViewEffectVM_FindParticleId(wk, BattleViewEffectVM_GetBallParticleId(wk, VM_Read32(vm)));

    if (index != EFFECT_VM_PARTICLE_CAPACITY) {
        BattleViewEffectVM_DeleteParticle(wk->particles[index]);
        wk->particles[index] = NULL;
        wk->particleIds[index] = -1;
    }
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandEmitterMove(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    BattleViewEffectVMEmitParam *param =
        GFL_HeapAllocate(HEAPID_TAIL(wk->heapId), sizeof(BattleViewEffectVMEmitParam), TRUE, "btlv_effvm.c", 2251);
    int index = BattleViewEffectVM_FindParticleId(wk, BattleViewEffectVM_GetBallParticleId(wk, VM_Read32(vm)));
    int resourceId = VM_Read32(vm);

    param->vm = vm;
    param->motionType = VM_Read32(vm);
    param->from = VM_Read32(vm);
    param->to = VM_Read32(vm);
    param->offset.x = 0;
    param->offset.y = VM_Read32(vm);
    param->offset.z = 0;
    param->motionFrames = VM_Read32(vm);
    param->motionHeight = VM_Read32(vm);
    param->radiusScale = FX32_ONE;
    param->lifeTimeScale = VM_Read32(vm);
    param->scaleScale = FX32_ONE;
    param->cameraScale = VM_Read32(vm);
    param->turns = VM_Read32(vm);
    if (param->turns == 0) {
        param->turns = 1;
    }
    if (index != EFFECT_VM_PARTICLE_CAPACITY) {
        if (Particle_CreateEmitterWithCallback(wk->particles[index], resourceId, BattleViewEffectVM_InitEmitter,
                                               param) == (SPLEmitter *)-1) {
            GFL_HeapFree(param);
        }
    } else {
        GFL_HeapFree(param);
    }
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandEmitterMoveFrom(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    BattleViewEffectVMEmitParam *param =
        GFL_HeapAllocate(HEAPID_TAIL(wk->heapId), sizeof(BattleViewEffectVMEmitParam), TRUE, "btlv_effvm.c", 2309);
    int index = BattleViewEffectVM_FindParticleId(wk, BattleViewEffectVM_GetBallParticleId(wk, VM_Read32(vm)));
    int resourceId = VM_Read32(vm);

    param->vm = vm;
    param->motionType = VM_Read32(vm);
    param->from = EFFECT_VM_EMIT_EXPLICIT;
    param->fromPosition.x = VM_Read32(vm);
    param->fromPosition.y = VM_Read32(vm);
    param->fromPosition.z = VM_Read32(vm);
    param->to = VM_Read32(vm);
    param->offset.x = 0;
    param->offset.y = VM_Read32(vm);
    param->offset.z = 0;
    param->motionFrames = VM_Read32(vm);
    param->motionHeight = VM_Read32(vm);
    param->radiusScale = FX32_ONE;
    param->lifeTimeScale = VM_Read32(vm);
    param->scaleScale = FX32_ONE;
    param->cameraScale = VM_Read32(vm);
    param->turns = VM_Read32(vm);
    if (param->turns == 0) {
        param->turns = 1;
    }
    if (index != EFFECT_VM_PARTICLE_CAPACITY) {
        if (Particle_CreateEmitterWithCallback(wk->particles[index], resourceId, BattleViewEffectVM_InitEmitter,
                                               param) == (SPLEmitter *)-1) {
            GFL_HeapFree(param);
        }
    } else {
        GFL_HeapFree(param);
    }
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandEmitterMoveOrtho(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    BattleViewEffectVMEmitParam *param =
        GFL_HeapAllocate(HEAPID_TAIL(wk->heapId), sizeof(BattleViewEffectVMEmitParam), TRUE, "btlv_effvm.c", 2371);
    int index = BattleViewEffectVM_FindParticleId(wk, BattleViewEffectVM_GetBallParticleId(wk, VM_Read32(vm)));
    int resourceId = VM_Read32(vm);

    param->vm = vm;
    param->motionType = VM_Read32(vm);
    param->from = VM_Read32(vm);
    param->to = VM_Read32(vm);
    param->offset.x = 0;
    param->offset.y = VM_Read32(vm);
    param->offset.z = 0;
    param->motionFrames = VM_Read32(vm);
    param->motionHeight = VM_Read32(vm);
    param->radiusScale = FX32_CONST(0.75);
    param->lifeTimeScale = VM_Read32(vm);
    param->scaleScale = FX32_CONST(0.75);
    param->cameraScale = VM_Read32(vm);
    param->turns = VM_Read32(vm);
    param->offsetMode = EFFECT_VM_EMITTER_PROJECT_START;
    if (param->turns == 0) {
        param->turns = 1;
    }
    if (index != EFFECT_VM_PARTICLE_CAPACITY) {
        G3DCameraProjection projection;
        VecFx32 pos = { 0, 0, 0 };
        VecFx32 up = EMITTER_MOVE_ORTHO_UP;
        VecFx32 target = EMITTER_MOVE_ORTHO_TARGET;

        projection.type = G3DCAM_PROJECTION_ORTHO;
        projection.param1 = FX32_CONST(3);
        projection.param2 = FX32_CONST(-3);
        projection.param3 = FX32_CONST(-4);
        projection.param4 = FX32_CONST(4);
        projection.near = FX32_ONE;
        projection.far = FX32_CONST(512);
        projection.ndcRangeOverride = FX32_ONE;

        if (Particle_GetCamera(wk->particles[index]) == NULL) {
            Particle_SetCamera(wk->particles[index], &projection, 0x2000, &pos, &up, &target, HEAPID_TAIL(wk->heapId));
        }
        if (Particle_CreateEmitterWithCallback(wk->particles[index], resourceId, BattleViewEffectVM_InitEmitter,
                                               param) == (SPLEmitter *)-1) {
            GFL_HeapFree(param);
        }
    } else {
        GFL_HeapFree(param);
    }
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandEmitterMoveFromOrtho(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    BattleViewEffectVMEmitParam *param =
        GFL_HeapAllocate(HEAPID_TAIL(wk->heapId), sizeof(BattleViewEffectVMEmitParam), TRUE, "btlv_effvm.c", 2448);
    int index = BattleViewEffectVM_FindParticleId(wk, BattleViewEffectVM_GetBallParticleId(wk, VM_Read32(vm)));
    int resourceId = VM_Read32(vm);

    param->vm = vm;
    param->motionType = VM_Read32(vm);
    param->from = EFFECT_VM_EMIT_EXPLICIT;
    param->fromPosition.x = VM_Read32(vm);
    param->fromPosition.y = VM_Read32(vm);
    param->fromPosition.z = VM_Read32(vm);
    param->to = VM_Read32(vm);
    param->offset.x = 0;
    param->offset.y = VM_Read32(vm);
    param->offset.z = 0;
    param->motionFrames = VM_Read32(vm);
    param->motionHeight = VM_Read32(vm);
    param->radiusScale = FX32_ONE;
    param->lifeTimeScale = VM_Read32(vm);
    param->cameraScale = VM_Read32(vm);
    param->scaleScale = VM_Read32(vm);
    param->offsetMode = EFFECT_VM_EMITTER_PROJECT_START;
    if (index != EFFECT_VM_PARTICLE_CAPACITY) {
        G3DCameraProjection projection;
        VecFx32 pos = { 0, 0, 0 };
        VecFx32 up = EMITTER_MOVE_FROM_ORTHO_UP;
        VecFx32 target = EMITTER_MOVE_FROM_ORTHO_TARGET;

        projection.type = G3DCAM_PROJECTION_ORTHO;
        projection.param1 = FX32_CONST(3);
        projection.param2 = FX32_CONST(-3);
        projection.param3 = FX32_CONST(-4);
        projection.param4 = FX32_CONST(4);
        projection.near = FX32_ONE;
        projection.far = FX32_CONST(512);
        projection.ndcRangeOverride = FX32_ONE;

        if (Particle_GetCamera(wk->particles[index]) == NULL) {
            Particle_SetCamera(wk->particles[index], &projection, 0x2000, &pos, &up, &target, HEAPID_TAIL(wk->heapId));
        }
        if (Particle_CreateEmitterWithCallback(wk->particles[index], resourceId, BattleViewEffectVM_InitEmitter,
                                               param) == (SPLEmitter *)-1) {
            GFL_HeapFree(param);
        }
    } else {
        GFL_HeapFree(param);
    }
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandOrbitEmitters(VM *vm, void *env) {
    return BattleViewEffectVM_AddCircleEmitter(vm, env, 0);
}

static BOOL BattleViewEffectVM_CommandOrbitEmittersAlt(VM *vm, void *env) {
    return BattleViewEffectVM_AddCircleEmitter(vm, env, 1);
}

static BOOL BattleViewEffectVM_CommandMultiCellSpriteMoveXY(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    int positions[8];
    int count = BattleViewEffectVM_GetTargetPositions(wk, VM_Read32(vm), positions);
    int type = VM_Read32(vm);
    VecFx32 dest;
    s32 frames;
    s32 wait;
    s32 times;
    int i;

    dest.x = VM_Read32(vm);
    dest.y = VM_Read32(vm);
    dest.z = 0;
    frames = VM_Read32(vm);
    wait = VM_Read32(vm);
    times = VM_Read32(vm);
    if (count != 0) {
        for (i = 0; i < count; i++) {
            BattleViewMultiCellSprite_MovePosition(BattleViewEffect_GetMultiCellSprite(), positions[i], type, &dest,
                                                   frames, wait, times);
        }
    }
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandMultiCellSpriteCircle(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    BattleViewMultiCellSpriteCircle circle;
    int positions[8];
    int count = BattleViewEffectVM_GetTargetPositions(wk, VM_Read32(vm), positions);
    int i;

    circle.mode = VM_Read32(vm);
    circle.start = VM_Read32(vm);
    circle.radius1 = VM_Read32(vm);
    circle.radius2 = VM_Read32(vm);
    circle.frames = (s32)VM_Read32(vm) >> FX32_SHIFT;
    circle.wait = (s32)VM_Read32(vm) >> FX32_SHIFT;
    circle.count = (s32)VM_Read32(vm) >> FX32_SHIFT;
    circle.turnWait = VM_Read32(vm);
    if (count != 0 && circle.count != 0) {
        for (i = 0; i < count; i++) {
            circle.pos = positions[i];
            BattleViewMultiCellSprite_MoveCircle(BattleViewEffect_GetMultiCellSprite(), &circle);
        }
    }
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandMultiCellSpriteShake(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    BattleViewMultiCellSpriteShake shake;
    int positions[8];
    int count = BattleViewEffectVM_GetTargetPositions(wk, VM_Read32(vm), positions);
    s32 axis = VM_Read32(vm);
    fx32 startAngle = VM_Read32(vm);
    fx32 endAngle = VM_Read32(vm);
    fx32 amplitude = VM_Read32(vm);
    s32 frames = VM_Read32(vm);
    int i;

    shake.frames = frames;
    shake.axis = axis;
    shake.angle = startAngle;
    shake.amplitude = amplitude;
    shake.speed = FX_Div(endAngle - startAngle, frames << FX32_SHIFT);
    if (count != 0) {
        for (i = 0; i < count; i++) {
            shake.pos = positions[i];
            BattleViewMultiCellSprite_Shake(BattleViewEffect_GetMultiCellSprite(), &shake);
        }
    }
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandMultiCellSpriteScale(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    VecFx32 dest;
    int positions[8];
    int count = BattleViewEffectVM_GetTargetPositions(wk, VM_Read32(vm), positions);
    int type = VM_Read32(vm);
    s32 frames;
    s32 wait;
    s32 times;
    int i;

    dest.x = VM_Read32(vm);
    dest.y = VM_Read32(vm);
    dest.z = FX32_ONE;
    frames = VM_Read32(vm);
    wait = VM_Read32(vm);
    times = VM_Read32(vm);
    if (count != 0) {
        for (i = 0; i < count; i++) {
            BattleViewMultiCellSprite_MoveScaleOffset(BattleViewEffect_GetMultiCellSprite(), positions[i], type, &dest,
                                                      frames, wait, times);
        }
    }
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandMultiCellSpriteRotate(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    int positions[8];
    int count = BattleViewEffectVM_GetTargetPositions(wk, VM_Read32(vm), positions);
    int type = VM_Read32(vm);
    VecFx32 dest;
    s32 frames;
    s32 wait;
    s32 times;
    int i;

    dest.x = 0;
    dest.y = 0;
    dest.z = VM_Read32(vm);
    frames = VM_Read32(vm);
    wait = VM_Read32(vm);
    times = VM_Read32(vm);
    if (count != 0) {
        for (i = 0; i < count; i++) {
            BattleViewMultiCellSprite_MoveRotation(BattleViewEffect_GetMultiCellSprite(), positions[i], type, &dest,
                                                   frames, wait, times);
        }
    }
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandMultiCellSpriteAlpha(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    int positions[8];
    int count = BattleViewEffectVM_GetTargetPositions(wk, VM_Read32(vm), positions);
    int type = VM_Read32(vm);
    int alpha = VM_Read32(vm);
    s32 frames = VM_Read32(vm);
    s32 wait = VM_Read32(vm);
    s32 times = VM_Read32(vm);
    int i;

    if (count != 0) {
        for (i = 0; i < count; i++) {
            BattleViewMultiCellSprite_MoveAlpha(BattleViewEffect_GetMultiCellSprite(), positions[i], type, alpha,
                                                frames, wait, times);
        }
    }
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandMultiCellSpriteMosaic(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    int positions[8];
    int count = BattleViewEffectVM_GetTargetPositions(wk, VM_Read32(vm), positions);
    int type = VM_Read32(vm);
    int level = VM_Read32(vm);
    s32 frames = VM_Read32(vm);
    s32 wait = VM_Read32(vm);
    s32 times = VM_Read32(vm);
    int i;

    if (count != 0) {
        for (i = 0; i < count; i++) {
            BattleViewMultiCellSprite_MoveLevel(BattleViewEffect_GetMultiCellSprite(), positions[i], type, level,
                                                frames, wait, times);
        }
    }
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandMultiCellSpriteBlink(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    int positions[8];
    int count = BattleViewEffectVM_GetTargetPositions(wk, VM_Read32(vm), positions);
    int type = VM_Read32(vm);
    s32 wait = VM_Read32(vm);
    s32 times = VM_Read32(vm);
    int i;

    if (count != 0) {
        if (times == 0) {
            times = 1;
        }
        for (i = 0; i < count; i++) {
            BattleViewMultiCellSprite_Blink(BattleViewEffect_GetMultiCellSprite(), positions[i], type, wait, times);
        }
    }
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandMultiCellSpriteSetVanish(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    int positions[8];
    int count = BattleViewEffectVM_GetTargetPositions(wk, VM_Read32(vm), positions);
    int mode = VM_Read32(vm);
    int i;

    if (count != 0) {
        for (i = 0; i < count; i++) {
            BattleViewMultiCellSprite_SetAnimPause(BattleViewEffect_GetMultiCellSprite(), positions[i], mode);
        }
    }
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandMultiCellSpritePaletteFade(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    int positions[8];
    int count = BattleViewEffectVM_GetTargetPositions(wk, VM_Read32(vm), positions);
    int startEvy = VM_Read32(vm);
    int endEvy = VM_Read32(vm);
    int wait = VM_Read32(vm);
    u32 color = VM_Read32(vm);
    int i;

    if (count != 0) {
        for (i = 0; i < count; i++) {
            BattleViewMultiCellSprite_StartPaletteFade(BattleViewEffect_GetMultiCellSprite(), positions[i], startEvy,
                                                       endEvy, wait, color);
        }
    }
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandMultiCellSpriteSetMode(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    int positions[8];
    int count = BattleViewEffectVM_GetTargetPositions(wk, VM_Read32(vm), positions);
    int mode = VM_Read32(vm);
    int i;

    if (mode == EFFECT_VM_MULTI_CELL_SPRITE_VANISH_RESTORE_ALL) {
        BattleViewMultiCellSprite_RestoreVanish(BattleViewEffect_GetMultiCellSprite());
    } else if (count != 0) {
        for (i = 0; i < count; i++) {
            BattleViewMultiCellSprite_SetVanish(BattleViewEffect_GetMultiCellSprite(), positions[i], mode);
        }
    }
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandMultiCellSpriteSetValue(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    int positions[8];
    int count = BattleViewEffectVM_GetTargetPositions(wk, VM_Read32(vm), positions);
    int value = VM_Read32(vm);
    int i;

    if (count != 0) {
        for (i = 0; i < count; i++) {
            BattleViewMultiCellSprite_SetShadowVanish(BattleViewEffect_GetMultiCellSprite(), positions[i], value);
        }
    }
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandMultiCellSpriteScaleTo(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    VecFx32 dest;
    int positions[8];
    int count = BattleViewEffectVM_GetTargetPositions(wk, VM_Read32(vm), positions);
    int type = VM_Read32(vm);
    s32 frames;
    s32 wait;
    s32 times;
    int i;

    dest.x = VM_Read32(vm);
    dest.y = VM_Read32(vm);
    dest.z = FX32_ONE;
    frames = VM_Read32(vm);
    wait = VM_Read32(vm);
    times = VM_Read32(vm);
    if (count != 0) {
        for (i = 0; i < count; i++) {
            BattleViewMultiCellSprite_MoveShadowScaleOffset(BattleViewEffect_GetMultiCellSprite(), positions[i], type,
                                                            &dest, frames, wait, times);
        }
    }
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandGaugeHide(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    int positions[8];
    int count = BattleViewEffectVM_GetTargetPositions(wk, VM_Read32(vm), positions);
    int i;

    if (count != 0) {
        for (i = 0; i < count; i++) {
            BattleViewEffect_DelPokemon(positions[i]);
        }
    }
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandSetTrainer(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    u32 trainerType = VM_Read32(vm);
    u32 pos = BattleViewEffectVM_GetTargetPosition(vm, VM_Read32(vm));
    u32 x = VM_Read32(vm);
    u32 y = VM_Read32(vm);
    u32 z = VM_Read32(vm);

    if (trainerType == -1) {
        trainerType = wk->value;
    }
    BattleViewEffect_SetTrainer(trainerType, pos, x, y, z);
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandTrainerMove(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    int pos = BattleViewEffect_GetTrainerIndex(VM_Read32(vm));
    int type = VM_Read32(vm);
    VecFx32 dest;
    s32 frames;
    s32 wait;
    s32 times;

    dest.x = VM_Read32(vm);
    dest.y = VM_Read32(vm);
    dest.z = VM_Read32(vm);
    frames = VM_Read32(vm);
    wait = VM_Read32(vm);
    times = VM_Read32(vm);
    if (BattleViewMultiCellSprite_SetAnimation(BattleViewEffect_GetMultiCellSprite(), pos, 1) == TRUE) {
        BattleViewMultiCellSprite_WatchAnimationEnd(BattleViewEffect_GetMultiCellSprite(), pos);
    }
    BattleViewMultiCellSprite_MovePosition(BattleViewEffect_GetMultiCellSprite(), pos, type, &dest, frames, wait,
                                           times);
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandMultiCellSpritePlayAnim(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    int pos = VM_Read32(vm);
    int anim = VM_Read32(vm);

    if (BattleViewMultiCellSprite_SetAnimation(BattleViewEffect_GetMultiCellSprite(), pos, anim) == TRUE) {
        BattleViewMultiCellSprite_SetAnimSpeed(BattleViewEffect_GetMultiCellSprite(), pos, FX32_ONE);
        BattleViewMultiCellSprite_WatchAnimationEnd(BattleViewEffect_GetMultiCellSprite(), pos);
    }
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandDeleteMultiCellSprite(VM *vm, void *env) {
    BtlvEffvm *wk = env;

    BattleViewEffect_DelTrainer(VM_Read32(vm));
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandLoadBg(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    u32 fileId = VM_Read32(vm);

    GFL_BGSystemSetBGPriority(3, 1);
    GFL_BGSystemLoadNCGRStatic(ARCID_BTLV_EFFVM_BG, fileId + 1, 3, 0, 0, FALSE, HEAPID_TAIL(wk->heapId));
    loadBGScreenToVramByNarcNoReserveNegAlign(ARCID_BTLV_EFFVM_BG, fileId, 3, 0, 0, FALSE, HEAPID_TAIL(wk->heapId));
    PaletteFade_LoadNCLREx(BattleViewEffect_GetPaletteFade(), ARCID_BTLV_EFFVM_BG, fileId + 2, HEAPID_TAIL(wk->heapId),
                           PALFADE_BUFFER_MAIN_BG, 0, 0x80, 0);
    wk->bgX = GFL_BGSystemGetBGOffsetX(3);
    wk->bgY = GFL_BGSystemGetBGOffsetY(3);
    BattleViewBg_SetOffsetRequest(BattleViewEffect_GetBg(), 0, 0);
    wk->bgMoved = TRUE;
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandBgMove(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    u32 mode = VM_Read32(vm);
    s32 x = VM_Read32(vm);
    s32 y = VM_Read32(vm);
    s32 frames = VM_Read32(vm);
    s32 wait = VM_Read32(vm);
    s32 count = VM_Read32(vm);
    u32 pos = BattleViewEffectVM_GetTargetPosition(vm, EFFECT_VM_ATTACKER);

    BattleViewBg_StartMove(BattleViewEffect_GetBg(), pos, mode, x, y, frames, wait, count);
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandBgWave(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    u32 mode = VM_Read32(vm);
    fx32 amplitude = VM_Read32(vm);
    s32 step = VM_Read32(vm);
    s32 frames = VM_Read32(vm);
    u32 fadeMode = VM_Read32(vm);
    s32 fadeFrames = VM_Read32(vm);

    BattleViewBg_StartWave(BattleViewEffect_GetBg(), mode, amplitude, step, frames, fadeMode, fadeFrames);
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandBgPaletteAnim(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    BattleViewEffectVMPaletteAnimWork *work = GFL_HeapAllocate(
        HEAPID_TAIL(wk->heapId), sizeof(BattleViewEffectVMPaletteAnimWork), TRUE, "btlv_effvm.c", 3435);
    u32 fileId = VM_Read32(vm);
    u32 loops = VM_Read32(vm);
    u8 *data;
    const u8 *palettes;
    u16 *durations;
    u16 i;

    work->wk = wk;
    work->loops = loops;
    data = GFL_ArcSystemReadHeapNewLZ(ARCID_BTLV_EFFVM_PAL_ANIM, fileId, FALSE, HEAPID_TAIL(wk->heapId));
    work->fileId = fileId + 1;
    palettes = data;
    for (i = 0; *palettes != EFFECT_VM_PALETTE_ANIM_PALETTES_END; i++) {
        work->palettes[i] = *palettes;
        palettes++;
    }
    work->count = i;
    i = 0;
    durations = (u16 *)(data + 0x80);
    while (*durations != EFFECT_VM_PALETTE_ANIM_DURATIONS_END) {
        work->durations[i] = *durations;
        durations++;
        i++;
    }
    GFL_HeapFree(data);
    wk->paletteAnim = TRUE;
    BattleViewEffect_AddTask(GFL_TCBManagerAddTask(wk->tcbManager, BattleViewEffectVM_PaletteAnimTask, work, 0),
                             BattleViewEffectVM_PaletteAnimTaskRemove, BATTLE_VIEW_EFFECT_TASK_SCRIPT);
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandBgSetPriority(VM *vm, void *env) {
    BtlvEffvm *wk = env;

    GFL_BGSystemSetBGPriority(3, (u8)VM_Read32(vm));
    wk->bgMoved = TRUE;
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandSetAlphaBlend(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    int alpha;

    VM_Read32(vm);
    VM_Read32(vm);
    alpha = VM_Read32(vm);
    VM_Read32(vm);
    VM_Read32(vm);
    VM_Read32(vm);
    if (alpha == 31) {
        G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG1,
                           GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG2 | GX_BLEND_PLANEMASK_BG3 |
                               GX_BLEND_PLANEMASK_OBJ | GX_BLEND_PLANEMASK_BD,
                           31, 7);
    } else {
        G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG3,
                           GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG2 | GX_BLEND_PLANEMASK_OBJ |
                               GX_BLEND_PLANEMASK_BD,
                           31, alpha);
    }
    wk->alphaBlend = TRUE;
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandPaletteFade(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    u32 target = VM_Read32(vm);
    u32 evy = VM_Read32(vm);
    u32 targetEvy = VM_Read32(vm);
    u32 wait = VM_Read32(vm);
    u32 color = VM_Read32(vm);

    BattleViewEffect_StartPaletteFade(target, evy, targetEvy, wait, color);
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandSetVanish(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    u32 target = VM_Read32(vm);
    u32 hide = VM_Read32(vm);

    BattleViewEffect_SetVanish(target, hide);
    return wk->ret;
}

BOOL BattleViewEffect_QueueCommands(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    BattleViewEffectVMWindowWork *work =
        GFL_HeapAllocate(HEAPID_TAIL(wk->heapId), sizeof(BattleViewEffectVMWindowWork), TRUE, "btlv_effvm.c", 3659);

    work->wk = wk;
    work->dir = VM_Read32(vm);
    work->windowH = VM_Read32(vm);
    work->windowV = VM_Read32(vm);
    work->windowInOut = VM_Read32(vm);
    work->count = VM_Read32(vm);
    work->waitReload = VM_Read32(vm);
    work->keepWindow = VM_Read32(vm);
    GFL_BGSystemSetBGEnabled(1, FALSE);
    GFL_BGSystemSetBGEnabled(2, FALSE);
    BattleViewEffect_AddTask(GFL_TCBManagerAddTask(wk->tcbManager, BattleViewEffectVM_WindowTask, work, 0),
                             BattleViewEffectVM_WindowTaskRemove, BATTLE_VIEW_EFFECT_TASK_SCRIPT);
    wk->windowTask = TRUE;
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandCellActorAdd(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    int index = VM_Read32(vm);
    u32 fileId = VM_Read32(vm);
    int pos = BattleViewEffectVM_GetTargetPosition(vm, VM_Read32(vm));
    fx32 offsetX = VM_Read32(vm);
    fx32 offsetY = VM_Read32(vm);
    fx32 scaleX = VM_Read32(vm);
    fx32 scaleY = VM_Read32(vm);
    VecFx32 world;
    int x;
    int y;

    BattleViewMultiCellSprite_GetDefaultPosition(BattleViewEffect_GetMultiCellSprite(), &world, pos);
    world.x += offsetX;
    world.y += offsetY;
    NNS_G3dWorldPosToScrPos(&world, &x, &y);
    wk->cellActorIndexes[index] = BattleViewCellActor_AddActor(BattleViewEffect_GetCellActor(), ARCID_BTLV_EFFVM_BG,
                                                               fileId, x, y, scaleX, scaleY);
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandCellActorMove(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    int index = VM_Read32(vm);
    int type = VM_Read32(vm);
    CellActorPosition pos;
    int frames;
    int wait;
    int count;

    pos.x = VM_Read32(vm);
    pos.y = VM_Read32(vm);
    frames = VM_Read32(vm);
    wait = VM_Read32(vm);
    count = VM_Read32(vm);
    BattleViewCellActor_StartMove(BattleViewEffect_GetCellActor(), wk->cellActorIndexes[index], type, &pos, frames,
                                  wait, count);
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandCellActorScale(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    int index = VM_Read32(vm);
    int type = VM_Read32(vm);
    VecFx32 scale;
    int frames;
    int wait;
    int count;

    scale.x = VM_Read32(vm);
    scale.y = VM_Read32(vm);
    scale.z = FX32_ONE;
    frames = VM_Read32(vm);
    wait = VM_Read32(vm);
    count = VM_Read32(vm);
    BattleViewCellActor_StartScale(BattleViewEffect_GetCellActor(), wk->cellActorIndexes[index], type, &scale, frames,
                                   wait, count);
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandCellActorSetAnim(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    int index = VM_Read32(vm);
    int sequence = VM_Read32(vm);

    BattleViewCellActor_SetAnimSequence(BattleViewEffect_GetCellActor(), wk->cellActorIndexes[index], sequence);
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandCellActorPaletteFade(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    int index = VM_Read32(vm);
    int start = VM_Read32(vm);
    int end = VM_Read32(vm);
    int delay = VM_Read32(vm);
    int color = VM_Read32(vm);

    BattleViewCellActor_StartPaletteFade(BattleViewEffect_GetCellActor(), wk->cellActorIndexes[index], start, end,
                                         delay, color);
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandCellActorDelete(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    int index = VM_Read32(vm);

    BattleViewCellActor_DeleteActor(BattleViewEffect_GetCellActor(), wk->cellActorIndexes[index]);
    wk->cellActorIndexes[index] = -1;
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandGauge(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    u32 mode = VM_Read32(vm);
    int target = VM_Read32(vm);
    int targets[8];
    int positions[8];
    int count;
    int i;

    if (mode <= EFFECT_VM_GAUGE_SHOW) {
        switch (target) {
        case EFFECT_VM_GAUGE_ATTACKER:
            BattleViewEffect_SetGaugeDrawEnable(mode, wk->attacker);
            break;
        case EFFECT_VM_GAUGE_DEFENDER:
            count = BattleViewEffectVM_GetTargetPositions(wk, EFFECT_VM_DEFENDER, targets);
            if (count != 0) {
                for (i = 0; i < count; i++) {
                    // BUG: every call passes the entry past the last target, which was never written
#ifdef BUGFIX
                    BattleViewEffect_SetGaugeDrawEnable(mode, targets[i]);
#else
                    BattleViewEffect_SetGaugeDrawEnable(mode, targets[count]);
#endif
                }
            }
            break;
        default:
            BattleViewEffect_SetGaugeDrawEnableBySide(mode, target);
            break;
        }
    } else {
        count = 0;
        switch (target) {
        case EFFECT_VM_GAUGE_PLAYER:
            for (i = 0; i < 8; i += 2) {
                if (BattleViewEffect_CheckExist(i)) {
                    positions[count] = i;
                    count++;
                }
            }
            break;
        case EFFECT_VM_GAUGE_ENEMY:
            for (i = 1; i < 8; i += 2) {
                if (BattleViewEffect_CheckExist(i)) {
                    positions[count] = i;
                    count++;
                }
            }
            break;
        case EFFECT_VM_GAUGE_BOTH:
            for (i = 0; i < 8; i++) {
                if (BattleViewEffect_CheckExist(i)) {
                    positions[count] = i;
                    count++;
                }
            }
            break;
        case EFFECT_VM_GAUGE_ATTACKER:
            count = 1;
            positions[0] = wk->attacker;
            break;
        case EFFECT_VM_GAUGE_DEFENDER:
            count = BattleViewEffectVM_GetTargetPositions(wk, EFFECT_VM_DEFENDER, positions);
            break;
        }
        if (count != 0) {
            for (i = 0; i < count; i++) {
                CellActorPosition offset = { 0, 0 };
                int *pos;

                offset.x = mode == EFFECT_VM_GAUGE_OFFSCREEN ? 128 : -16;
                pos = &positions[i];
                if (*pos & 1) {
                    offset.x *= -1;
                }
                BattleViewGauge_SetPosition(BattleViewEffect_GetGauge(), *pos, &offset);
            }
        }
    }
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandPlaySE(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    u32 se = VM_Read32(vm);
    u32 player = VM_Read32(vm);
    int pan = VM_Read32(vm);
    int wait = VM_Read32(vm);
    int pitch = VM_Read32(vm);
    int volume = VM_Read32(vm);
    int modDepth = VM_Read32(vm);
    int modSpeed = VM_Read32(vm);

    VM_Read32(vm);
    BattleViewEffectVM_PlaySEAt(vm, se, player, pan, pitch, volume, modDepth, modSpeed, wait);
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandStopSE(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    s32 player = VM_Read32(vm);

    if (player == EFFECT_VM_SE_STOP_ALL) {
        GFL_SoundStop();
    } else {
        GFL_SoundPlayerStop(player);
    }
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandPanSE(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    BattleViewEffectVMSeMoveWork *work =
        GFL_HeapAllocate(HEAPID_TAIL(wk->heapId), sizeof(BattleViewEffectVMSeMoveWork), FALSE, "btlv_effvm.c", 4058);
    int from;
    int to;

    work->wk = wk;
    work->player = VM_Read32(vm);
    work->type = VM_Read32(vm);
    work->param = EFFECT_VM_SE_PARAM_PAN;
    from = BattleViewEffectVM_GetTargetPosition(vm, VM_Read32(vm));
    to = BattleViewEffectVM_GetTargetPosition(vm, VM_Read32(vm));
    work->start = (from & 1) ? 127 : -128;
    work->end = (to & 1) ? 127 : -128;
    work->delay = VM_Read32(vm);
    work->framesReset = work->frames = VM_Read32(vm);
    work->stepWait = 0;
    work->stepWaitReset = VM_Read32(vm);
    work->count = VM_Read32(vm) * 2;
    if (work->type == EFFECT_VM_SE_MOVE_SWING && work->count == 0) {
        work->count = 2;
    }
    work->value = FX32_CONST(work->start);
    work->step = FX_Div(FX32_CONST(work->end - work->start), FX32_CONST(work->frames));
    BattleViewEffect_AddTask(GFL_TCBManagerAddTask(wk->tcbManager, BattleViewEffectVM_SeMoveTask, work, 0),
                             BattleViewEffectVM_SeMoveTaskRemove, BATTLE_VIEW_EFFECT_TASK_SCRIPT);
    wk->seSliding = TRUE;
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandMoveSE(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    u32 player = VM_Read32(vm);
    u32 type = VM_Read32(vm);
    u32 param = VM_Read32(vm);
    int start = VM_Read32(vm);
    int end = VM_Read32(vm);
    int delay = VM_Read32(vm);
    int frames = VM_Read32(vm);
    int stepWait = VM_Read32(vm);
    int count = VM_Read32(vm);

    BattleViewEffectVM_SlideSE(vm, player, type, param, start, end, delay, frames, stepWait, count);
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandWait(VM *vm, void *env) {
    BtlvEffvm *wk = env;

    wk->waitKind = VM_Read32(vm);
    VM_SetNativeCallback(vm, BattleViewEffectVM_WaitNative);
    wk->ret = TRUE;
    return TRUE;
}

static BOOL BattleViewEffectVM_CommandWaitFrames(VM *vm, void *env) {
    BtlvEffvm *wk = env;

    wk->waitTimer = VM_Read32(vm);
    VM_SetNativeCallback(vm, BattleViewEffectVM_WaitTimerNative);
    wk->ret = TRUE;
    return TRUE;
}

static BOOL BattleViewEffectVM_CommandSetYield(VM *vm, void *env) {
    BtlvEffvm *wk = env;

    wk->ret = VM_Read32(vm);
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandIfVarConst(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    int value = BattleViewEffectVM_GetVariable(wk, VM_Read32(vm));
    int cond = VM_Read32(vm);
    int target = VM_Read32(vm);
    int offset = VM_Read32(vm);

    BattleViewEffectVM_JumpIf(vm, value, target, cond, offset);
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandIfVarVar(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    int value = BattleViewEffectVM_GetVariable(wk, VM_Read32(vm));
    int cond = VM_Read32(vm);
    int target = BattleViewEffectVM_GetVariable(wk, VM_Read32(vm));
    int offset = VM_Read32(vm);

    BattleViewEffectVM_JumpIf(vm, value, target, cond, offset);
    return wk->ret;
}

static void BattleViewEffectVM_JumpIf(VM *vm, int value, int target, int cond, int offset) {
    BOOL jump = FALSE;

    switch (cond) {
    case EFFECT_VM_CMP_EQ:
        if (value == target) {
            jump = TRUE;
        }
        break;
    case EFFECT_VM_CMP_NE:
        if (value != target) {
            jump = TRUE;
        }
        break;
    case EFFECT_VM_CMP_LT:
        if (value < target) {
            jump = TRUE;
        }
        break;
    case EFFECT_VM_CMP_GT:
        if (value > target) {
            jump = TRUE;
        }
        break;
    case EFFECT_VM_CMP_LE:
        if (value <= target) {
            jump = TRUE;
        }
        break;
    case EFFECT_VM_CMP_GE:
        if (value >= target) {
            jump = TRUE;
        }
        break;
    }
    if (jump == TRUE) {
        VM_Jump(vm, vm->pc + offset);
    }
}

static BOOL BattleViewEffectVM_CommandIfPokemonExists(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    int pos = VM_Read32(vm);
    int value = VM_Read32(vm);
    int offset = VM_Read32(vm);

    if (value == BattleViewEffect_CheckExist(pos)) {
        VM_Jump(vm, vm->pc + offset);
    }
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandSetValue(VM *vm, void *env) {
    BtlvEffvm *wk = env;

    wk->value = VM_Read32(vm);
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandLoadVar(VM *vm, void *env) {
    BtlvEffvm *wk = env;

    wk->value = BattleViewEffectVM_GetVariable(wk, VM_Read32(vm));
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandSetVar(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    int id = VM_Read32(vm);
    int value = VM_Read32(vm);

    switch (id) {
    case EFFECT_VM_VAR_TARGET:
        wk->param.target = value;
        break;
    case EFFECT_VM_VAR_VARIANT:
        wk->param.variant = value;
        break;
    case EFFECT_VM_VAR_PARAM_2:
        wk->param.param2 = value;
        break;
    case EFFECT_VM_VAR_SHAKES:
        wk->param.shakes = value;
        break;
    case EFFECT_VM_VAR_CAUGHT:
        wk->param.caught = value;
        break;
    case EFFECT_VM_VAR_CRITICAL:
        wk->param.critical = value;
        break;
    case EFFECT_VM_VAR_ITEM:
        wk->param.itemNumber = value;
        break;
    case EFFECT_VM_VAR_MULTI_CELL_SPRITE_SCALED:
        wk->multiCellSpriteScaled = value;
        break;
    case EFFECT_VM_VAR_CAMERA_SAVED:
        wk->cameraSaved = value;
        break;
    case EFFECT_VM_VAR_MESSAGE_IDLE_RESTORE:
        wk->messageIdleNeedsRestore = value;
        break;
    case EFFECT_VM_VAR_CAMERA_LOCKED:
        wk->cameraLocked = value;
        break;
    }
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandMultiCellSpriteEffect(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    int type = VM_Read32(vm);
    int positions[8];
    int count = BattleViewEffectVM_GetTargetPositions(wk, VM_Read32(vm), positions);
    int arg = VM_Read32(vm);
    int i;

    if (count != 0) {
        for (i = 0; i < count; i++) {
            BattleViewMultiCellSprite_SetSubstitute(BattleViewEffect_GetMultiCellSprite(), positions[i], type, arg);
        }
    }
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandMultiCellSpriteSwap(VM *vm, void *env) {
    BtlvEffvm *wk = env;

    BattleViewMultiCellSprite_Transform(BattleViewEffect_GetMultiCellSprite(), wk->defender, wk->attacker);
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandPlayCry(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    int positions[8];
    int count = BattleViewEffectVM_GetTargetPositions(wk, VM_Read32(vm), positions);
    int speed = VM_Read32(vm);
    int volume = VM_Read32(vm);
    int chorusVolume = VM_Read32(vm);
    int chorusSpeed = VM_Read32(vm);
    int reverse = VM_Read32(vm);
    int delay = VM_Read32(vm);
    int i;

    if (count != 0) {
        if (delay == 0) {
            for (i = 0; i < count; i++) {
                int slot = BattleViewEffectVM_GetFreeVoiceSlot(wk);

                wk->voices[slot] =
                    BattleViewMultiCellSprite_PlayCry(BattleViewEffect_GetMultiCellSprite(), positions[i], speed,
                                                      volume, chorusVolume, chorusSpeed, reverse);
            }
            BattleViewEffectVM_StartBgmFade(wk, 0x7f000, 0x6b000, 10);
            if (!wk->bgmLowerRequested) {
                BattleViewEffectVMCryWaitWork *work = GFL_HeapAllocate(
                    HEAPID_TAIL(wk->heapId), sizeof(BattleViewEffectVMCryWaitWork), FALSE, "btlv_effvm.c", 4540);

                work->wk = wk;
                BattleViewEffect_AddTask(GFL_TCBManagerAddTask(wk->tcbManager, BattleViewEffectVM_CryWaitTask, work, 0),
                                         NULL, BATTLE_VIEW_EFFECT_TASK_PERSISTENT);
            }
        } else {
            for (i = 0; i < count; i++) {
                BattleViewEffectVMCryWork *work = GFL_HeapAllocate(
                    HEAPID_TAIL(wk->heapId), sizeof(BattleViewEffectVMCryWork), FALSE, "btlv_effvm.c", 4551);

                work->wk = wk;
                work->pos = positions[i];
                work->speed = speed;
                work->volume = volume;
                work->chorusVolume = chorusVolume;
                work->chorusSpeed = chorusSpeed;
                work->reverse = reverse;
                work->delay = delay;
                wk->cryDelayed = TRUE;
                BattleViewEffect_AddTask(
                    GFL_TCBManagerAddTask(wk->tcbManager, BattleViewEffectVM_CryDelayTask, work, 0),
                    BattleViewEffectVM_CryDelayTaskRemove, BATTLE_VIEW_EFFECT_TASK_SCRIPT);
            }
        }
    }
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandSetBallSource(VM *vm, void *env) {
    BtlvEffvm *wk = env;

    wk->ballSource = VM_Read32(vm);
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandBallAdd(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    int index = VM_Read32(vm);
    int pos = BattleViewEffectVM_GetTargetPosition(vm, VM_Read32(vm));
    fx32 offsetX = VM_Read32(vm);
    fx32 offsetY = VM_Read32(vm);
    fx32 scaleX = VM_Read32(vm);
    fx32 scaleY = VM_Read32(vm);
    VecFx32 world;
    int x;
    int y;
    int ball;

    BattleViewMultiCellSprite_GetDefaultPosition(BattleViewEffect_GetMultiCellSprite(), &world, pos);
    world.x += offsetX;
    world.y += offsetY;
    NNS_G3dWorldPosToScrPos(&world, &x, &y);
    ball = PML_ItemGetMonsBallID(wk->param.itemNumber);
    if (ball == EFFECT_VM_BALL_NONE || ball > EFFECT_VM_BALL_DREAM) {
        ball = EFFECT_VM_BALL_POKEMON;
    }
    if (ball == EFFECT_VM_BALL_DREAM) {
        ball = EFFECT_VM_DREAM_BALL_SPRITE;
    }
    wk->cellActorIndexes[index] =
        BattleViewCellActor_AddActorEx(BattleViewEffect_GetCellActor(), ARCID_BTLV_EFFVM_BG, ball * 2 + 231,
                                       ball * 2 + 232, 231, 232, x, y, scaleX, scaleY);
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandCall(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    u32 effect = VM_Read32(vm);
    u32 attacker = VM_Read32(vm);
    u32 defender = VM_Read32(vm);

    wk->callAttackers[wk->callDepth] = wk->attacker;
    wk->callDefenders[wk->callDepth] = wk->defender;
    wk->callScripts[wk->callDepth] = wk->script;
    wk->callValues[wk->callDepth] = wk->value;
    if (attacker != EFFECT_VM_ATTACKER) {
        wk->attacker = attacker;
    }
    if (defender != EFFECT_VM_DEFENDER) {
        wk->defender = defender;
    }
    wk->value = 0;
    wk->script = GFL_ArcSystemReadHeapNew(ARCID_BTLV_EFFVM_EFFECT_SCRIPTS, effect - BATTLE_VIEW_EFFECT_FIRST,
                                          HEAPID_TAIL(wk->heapId));
    VM_Call(vm, (u8 *)wk->script + ((u32 *)wk->script)[1]);
    wk->callDepth++;
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandReturn(VM *vm, void *env) {
    BtlvEffvm *wk = env;

    wk->callDepth--;
    GFL_HeapFree(wk->script);
    wk->attacker = wk->callAttackers[wk->callDepth];
    wk->defender = wk->callDefenders[wk->callDepth];
    wk->script = wk->callScripts[wk->callDepth];
    wk->value = wk->callValues[wk->callDepth];
    VM_Return(vm);
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandJump(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    int offset = VM_Read32(vm);

    VM_Jump(vm, vm->pc + offset);
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandWaitExternal(VM *vm, void *env) {
    BtlvEffvm *wk = env;

    wk->paused = TRUE;
    VM_SetNativeCallback(vm, BattleViewEffectVM_WaitResumeNative);
    wk->ret = TRUE;
    return TRUE;
}

static BOOL BattleViewEffectVM_CommandChangeScript(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    int effect = VM_Read32(vm);
    void *script;

    GFL_HeapFree(wk->script);
    if (effect < BATTLE_VIEW_EFFECT_FIRST) {
        wk->script = GFL_ArcSystemReadHeapNew(ARCID_BTLV_EFFVM_MOVE_SCRIPTS, effect, HEAPID_TAIL(wk->heapId));
    } else {
        wk->script = GFL_ArcSystemReadHeapNew(ARCID_BTLV_EFFVM_EFFECT_SCRIPTS, effect - BATTLE_VIEW_EFFECT_FIRST,
                                              HEAPID_TAIL(wk->heapId));
    }
    script = wk->script;
    wk->value = 0;
    VM_Jump(vm, (u8 *)script + ((u32 *)script)[1]);
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandWaitSide(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    u32 side = VM_Read32(vm);
    BattleViewEffectVMSideWork *work =
        GFL_HeapAllocate(HEAPID_TAIL(wk->heapId), sizeof(BattleViewEffectVMSideWork), FALSE, "btlv_effvm.c", 4883);

    work->wk = wk;
    work->side = side;
    work->doneMask = 0;
    BattleViewEffect_AddTask(GFL_TCBManagerAddTask(wk->tcbManager, BattleViewEffectVM_SideResetTask, work, 0), NULL,
                             BATTLE_VIEW_EFFECT_TASK_SCRIPT);
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandMultiCellSpriteReset(VM *vm, void *env) {
    BtlvEffvm *wk = env;

    BattleViewEffect_SetPokemonReverse(VM_Read32(vm));
    return wk->ret;
}

static BOOL BattleViewEffectVM_CommandEnd(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    int i;
    BOOL visible;

    for (i = 0; i < EFFECT_VM_PARTICLE_CAPACITY; i++) {
        if (wk->particles[i] != NULL) {
            BattleViewEffectVM_DeleteParticle(wk->particles[i]);
            wk->particles[i] = NULL;
        }
        wk->particleIds[i] = -1;
    }
    for (i = 0; i < 4; i++) {
        if (wk->cellActorIndexes[i] != -1) {
            BattleViewCellActor_DeleteActor(BattleViewEffect_GetCellActor(), wk->cellActorIndexes[i]);
            wk->cellActorIndexes[i] = -1;
        }
    }
    for (i = 0; i < wk->allocCount; i++) {
        GFL_HeapFree(wk->allocs[i]);
    }
    wk->allocCount = 0;
    BattleViewEffect_EndTaskGroup(BATTLE_VIEW_EFFECT_TASK_SCRIPT);
    BattleViewEffectVM_ResetMultiCellSpriteAll(wk);
    BattleViewEffectVM_ClearMultiCellSpriteFlagAll(wk);
    if (!wk->skipReverseRestore) {
        BattleViewEffect_SetPokemonReverse(1);
    }
    VM_Halt(vm);
    wk->ret = TRUE;
    if (wk->bgMoved) {
        BtlvScu *upperScreen = BattleViewEffect_GetUpperScreen();

        if (upperScreen != NULL) {
            BattleViewUpperScreen_RestoreBG3(upperScreen);
        }
        GFL_BGSystemSetBGPriority(3, 0);
        wk->bgMoved = FALSE;
        GFL_BGSystemMoveBG(3, BG_MOVE_SET_X, wk->bgX);
        GFL_BGSystemMoveBG(3, BG_MOVE_SET_Y, wk->bgY);
    }
    if (wk->alphaBlend) {
        G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG1,
                           GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG2 | GX_BLEND_PLANEMASK_BG3 |
                               GX_BLEND_PLANEMASK_OBJ | GX_BLEND_PLANEMASK_BD,
                           0x1f, 7);
        wk->alphaBlend = FALSE;
    }
    if (wk->sePlayed) {
        GFL_SoundStop();
    }
    visible = FALSE;
    if (BattleViewMultiCellSprite_Exists(BattleViewEffect_GetMultiCellSprite(), wk->attacker)) {
        if (((wk->move == MOVE_FUTURE_SIGHT || wk->move == MOVE_DOOM_DESIRE) && wk->param.variant == 1) ||
            wk->move == MOVE_TRANSFORM || wk->move == MOVE_MIRROR_MOVE || wk->move == MOVE_NATURE_POWER) {
        } else {
            visible = BattleViewMultiCellSprite_GetFlags(BattleViewEffect_GetMultiCellSprite(), wk->attacker) &
                      BATTLE_VIEW_MULTI_CELL_SPRITE_FLAG_SUBSTITUTE_ACTIVE;
        }
    }
    if (wk->savedScript != NULL) {
        u32 offset;
        void *script;

        GFL_HeapFree(wk->script);
        script = wk->savedScript;
        wk->script = script;
        wk->savedScript = NULL;
        wk->isEffect = FALSE;
        offset = wk->savedOffset;
        GFL_BGSystemSetBGEnabled(1, FALSE);
        GFL_BGSystemSetBGEnabled(2, FALSE);
        GFL_BGSystemSetBGEnabled(3, FALSE);
        wk->value = 0;
        VM_LoadScript(vm, (u8 *)wk->script + *(u32 *)((u8 *)script + offset));
        return TRUE;
    }
    if (wk->substituteRestore == TRUE && wk->move == 0x291) {
        GFL_HeapFree(wk->script);
        wk->move = 52;
        wk->script = GFL_ArcSystemReadHeapNew(ARCID_BTLV_EFFVM_EFFECT_SCRIPTS, wk->move, HEAPID_TAIL(wk->heapId));
        wk->isEffect = TRUE;
        wk->value = 0;
        wk->substituteRestore = FALSE;
        VM_LoadScript(vm, (u8 *)wk->script + ((u32 *)wk->script)[1]);
        return TRUE;
    }
    if ((wk->move == 0x286 || !wk->isEffect) && wk->move != MOVE_TRANSFORM && wk->move != MOVE_BATON_PASS &&
        !wk->substituteRestore && visible) {
        if (wk->move == MOVE_ALLY_SWITCH) {
            BattleViewMultiCellSprite_SetVanish(BattleViewEffect_GetMultiCellSprite(), wk->attacker,
                                                BATTLE_VIEW_MULTI_CELL_SPRITE_VANISH_SHOW);
        }
        GFL_HeapFree(wk->script);
        wk->move = 52;
        wk->script = GFL_ArcSystemReadHeapNew(ARCID_BTLV_EFFVM_EFFECT_SCRIPTS, wk->move, HEAPID_TAIL(wk->heapId));
        wk->isEffect = TRUE;
        wk->value = 0;
        wk->substituteRestore = FALSE;
        VM_LoadScript(vm, (u8 *)wk->script + ((u32 *)wk->script)[1]);
        return TRUE;
    }
    if (wk->move != 0x27e) {
        GFL_BGSystemSetBGEnabled(1, TRUE);
        GFL_BGSystemSetBGEnabled(2, TRUE);
        GFL_BGSystemSetBGEnabled(3, TRUE);
    }
    return TRUE;
}

static BOOL BattleViewEffectVM_WaitNative(VM *vm, void *env) {
    BtlvEffvm *wk = env;
    int i;
    BattleViewMultiCellSpritePosition pos;

    if (wk->waitKind <= EFFECT_VM_WAIT_CAMERA) {
        if (BattleViewCamera_IsMoving(BattleViewEffect_GetCamera()) == TRUE) {
            return FALSE;
        }
        if (wk->cameraReset) {
            wk->cameraReset = FALSE;
            wk->multiCellSpriteCameraMode = EFFECT_VM_MULTI_CELL_SPRITE_CAMERA_DEPTH;
            BattleViewMultiCellSprite_SetFlatAll(BattleViewEffect_GetMultiCellSprite());
        }
    }
    if (wk->waitKind == EFFECT_VM_WAIT_ALL || wk->waitKind == EFFECT_VM_WAIT_MULTI_CELL_SPRITE) {
        for (pos = 0; pos < 14; pos++) {
            if (BattleViewMultiCellSprite_IsBusy(BattleViewEffect_GetMultiCellSprite(), pos) == TRUE) {
                return FALSE;
            }
        }
    }
    if (wk->waitKind == EFFECT_VM_WAIT_TRAINER_ANIM) {
        for (pos = 8; pos < 14; pos++) {
            if (BattleViewMultiCellSprite_Exists(BattleViewEffect_GetMultiCellSprite(), pos) &&
                BattleViewMultiCellSprite_IsAnimationSet(BattleViewEffect_GetMultiCellSprite(), pos) == TRUE) {
                return FALSE;
            }
        }
    }
    if (wk->waitKind == EFFECT_VM_WAIT_ALL || wk->waitKind == EFFECT_VM_WAIT_BG) {
        if (BattleViewBg_IsMoving(BattleViewEffect_GetBg()) == TRUE) {
            return FALSE;
        }
    }
    if (wk->waitKind == EFFECT_VM_WAIT_ALL || wk->waitKind == EFFECT_VM_WAIT_PARTICLES) {
        for (i = 0; i < EFFECT_VM_PARTICLE_CAPACITY; i++) {
            if (wk->particles[i] != NULL && Particle_GetEmitterCount(wk->particles[i])) {
                return FALSE;
            }
        }
    }
    if (wk->waitKind == EFFECT_VM_WAIT_ALL || wk->waitKind == EFFECT_VM_WAIT_STAGE_FADE ||
        wk->waitKind == EFFECT_VM_WAIT_STAGE_FIELD_FADE) {
        if (BattleViewEffect_IsPaletteFading(BATTLE_VIEW_EFFECT_FADE_STAGE)) {
            return FALSE;
        }
    }
    if (wk->waitKind == EFFECT_VM_WAIT_ALL || wk->waitKind == EFFECT_VM_WAIT_FIELD_FADE ||
        wk->waitKind == EFFECT_VM_WAIT_STAGE_FIELD_FADE) {
        if (BattleViewEffect_IsPaletteFading(BATTLE_VIEW_EFFECT_FADE_FIELD)) {
            return FALSE;
        }
    }
    if (wk->waitKind == EFFECT_VM_WAIT_ALL || wk->waitKind == EFFECT_VM_WAIT_PALETTE_FADE) {
        if (BattleViewEffect_IsPaletteFading(BATTLE_VIEW_EFFECT_FADE_PALETTES)) {
            return FALSE;
        }
    }
    if (wk->waitKind == EFFECT_VM_WAIT_SE) {
        if (GFL_SoundPlayerIsActiveAny() || wk->seDelayed || wk->seSliding) {
            return FALSE;
        }
    }
    if (wk->waitKind == EFFECT_VM_WAIT_SE_PLAYER_1) {
        if (GFL_SoundPlayerIsActive(1) || wk->seDelayed || wk->seSliding) {
            return FALSE;
        }
    }
    if (wk->waitKind == EFFECT_VM_WAIT_SE_PLAYER_2) {
        if (GFL_SoundPlayerIsActive(2) || wk->seDelayed || wk->seSliding) {
            return FALSE;
        }
    }
    if (wk->waitKind == EFFECT_VM_WAIT_SE_PLAYER_4) {
        if (GFL_SoundPlayerIsActive(4) || wk->seDelayed || wk->seSliding) {
            return FALSE;
        }
    }
    if (wk->waitKind == EFFECT_VM_WAIT_SE_PLAYER_3) {
        if (GFL_SoundPlayerIsActive(3) || wk->seDelayed || wk->seSliding) {
            return FALSE;
        }
    }
    if (wk->waitKind == EFFECT_VM_WAIT_SE_PLAYER_0) {
        if (GFL_SoundPlayerIsActive(0) || wk->seDelayed || wk->seSliding) {
            return FALSE;
        }
    }
    if (wk->waitKind == EFFECT_VM_WAIT_CRY) {
        if (wk->cryDelayed) {
            return FALSE;
        }
        for (i = 0; i < EFFECT_VM_VOICE_CAPACITY; i++) {
            if (wk->voices[i] != -1) {
                if (PokemonVoice_IsPlaying(wk->voices[i])) {
                    return FALSE;
                }
                wk->voices[i] = -1;
            }
        }
    }
    if ((wk->waitKind == EFFECT_VM_WAIT_ALL || wk->waitKind == EFFECT_VM_WAIT_WINDOW) && wk->windowTask) {
        return FALSE;
    }
    if ((wk->waitKind == EFFECT_VM_WAIT_ALL || wk->waitKind == EFFECT_VM_WAIT_PALETTE_ANIM) && wk->paletteAnim) {
        return FALSE;
    }
    if (wk->waitKind == EFFECT_VM_WAIT_ALL || wk->waitKind == EFFECT_VM_WAIT_BG_WAVE) {
        if (BattleViewBg_IsWaving(BattleViewEffect_GetBg()) == TRUE) {
            return FALSE;
        }
    }
    return TRUE;
}

static BOOL BattleViewEffectVM_WaitTimerNative(VM *vm, void *env) {
    BtlvEffvm *wk = env;

    wk->waitTimer--;
    return wk->waitTimer <= 0;
}

static BOOL BattleViewEffectVM_WaitResumeNative(VM *vm, void *env) {
    BtlvEffvm *wk = env;

    if (wk->paused) {
        return FALSE;
    }
    return TRUE;
}

static BOOL BattleViewEffectVM_WaitParticleLoadNative(VM *vm, void *env) {
    BtlvEffvm *wk = env;

    if (wk->particleLoading) {
        return FALSE;
    }
    return TRUE;
}

static int BattleViewEffectVM_GetTargetPositions(BtlvEffvm *wk, int code, int *positions) {
    int count = 1;
    int rule;
    int i;
    BattleViewMultiCellSpritePosition pos;
    int start;
    int end;

    switch (code) {
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_SINGLE_PLAYER:
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_SINGLE_ENEMY:
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_PLAYER_1:
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_ENEMY_1:
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_PLAYER_2:
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_ENEMY_2:
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_PLAYER_3:
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_ENEMY_3:
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_TRAINER_PLAYER_1:
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_TRAINER_ENEMY_1:
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_TRAINER_PLAYER_2:
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_TRAINER_ENEMY_2:
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_TRAINER_PLAYER_3:
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_TRAINER_ENEMY_3:
        positions[0] = code;
        break;
    case EFFECT_VM_ATTACKER:
        positions[0] = wk->attacker;
        if (positions[0] == BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_NONE) {
            if (BattleViewEffect_CheckExist(0) == TRUE) {
                positions[0] = 0;
            } else if (BattleViewEffect_CheckExist(2) == TRUE) {
                positions[0] = 2;
            } else if (BattleViewEffect_CheckExist(4) == TRUE) {
                positions[0] = 4;
                // BUG: tests position 4 again where position 6 is meant
#ifdef BUGFIX
            } else if (BattleViewEffect_CheckExist(6) == TRUE) {
#else
            } else if (BattleViewEffect_CheckExist(4) == TRUE) {
#endif
                positions[0] = 6;
            }
        }
        break;
    case EFFECT_VM_ATTACKER_PARTNER:
        if (wk->attacker > 1) {
            positions[0] = wk->attacker ^ 2;
        } else {
            positions[0] = BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_NONE;
        }
        break;
    case EFFECT_VM_DEFENDER:
        positions[0] = wk->defender;
        if (positions[0] != BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_NONE) {
            break;
        }
        rule = BattleViewEffect_GetBattleStyle();
        count = 0;
        if (rule == BTL_STYLE_SINGLE || rule == BTL_STYLE_ROTATION) {
            if (wk->param.target == MOVE_TARGET_ALL || wk->param.target == MOVE_TARGET_FIELD) {
                count = 1;
                positions[0] = wk->attacker;
                if (BattleViewEffect_CheckExist(wk->attacker ^ 1)) {
                    positions[1] = wk->attacker ^ 1;
                    count++;
                }
            } else {
                count = 0;
                if (BattleViewEffect_CheckExist(wk->attacker ^ 1)) {
                    positions[0] = wk->attacker ^ 1;
                    count++;
                }
            }
            break;
        }
        switch (wk->param.target) {
        case MOVE_TARGET_SELECTED:
        case MOVE_TARGET_USER_OR_ALLY:
        case MOVE_TARGET_ALLY:
        case MOVE_TARGET_FOE:
            break;
        case MOVE_TARGET_ALL_ADJACENT:
            if (rule == BTL_STYLE_TRIPLE && wk->attacker != BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_PLAYER_2 &&
                wk->attacker != BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_ENEMY_2) {
                int targets[4][3] = {
                    { 4, 5, 7 },
                    { 4, 5, 6 },
                    { 3, 4, 5 },
                    { 2, 4, 5 },
                };
                int row = (wk->attacker & 1) + (wk->attacker > 3 ? 2 : 0);

                for (i = 0; i < 3; i++) {
                    if (BattleViewEffect_CheckExist(targets[row][i])) {
                        positions[count] = targets[row][i];
                        count++;
                    }
                }
            } else {
                for (pos = 2; pos <= 7; pos++) {
                    if (wk->attacker != pos && BattleViewEffect_CheckExist(pos)) {
                        positions[count] = pos;
                        count++;
                    }
                }
            }
            break;
        case MOVE_TARGET_ADJACENT_FOES:
        case MOVE_TARGET_USER:
        case MOVE_TARGET_RANDOM_FOE:
        case MOVE_TARGET_DEPENDS:
            start = (wk->attacker & 1) ? 2 : 3;
            end = rule == BTL_STYLE_TRIPLE ? 7 : 5;
            if (rule == BTL_STYLE_TRIPLE) {
                if (wk->attacker <= 3) {
                    start += 2;
                }
                if (wk->attacker >= 6) {
                    end -= 2;
                }
            }
            for (pos = start; pos <= end; pos += 2) {
                if (BattleViewEffect_CheckExist(pos)) {
                    positions[count] = pos;
                    count++;
                }
            }
            break;
        case MOVE_TARGET_FOE_SIDE:
            for (pos = (wk->attacker & 1) ? 2 : 3; pos <= 7; pos += 2) {
                if (BattleViewEffect_CheckExist(pos)) {
                    positions[count] = pos;
                    count++;
                }
            }
            break;
        case MOVE_TARGET_USER_PARTY:
        case MOVE_TARGET_USER_SIDE:
            for (pos = (wk->attacker & 1) ? 3 : 2; pos <= 7; pos += 2) {
                if (BattleViewEffect_CheckExist(pos)) {
                    positions[count] = pos;
                    count++;
                }
            }
            break;
        case MOVE_TARGET_ALL:
        case MOVE_TARGET_FIELD:
            for (pos = 2; pos <= 7; pos++) {
                if (BattleViewEffect_CheckExist(pos)) {
                    positions[count] = pos;
                    count++;
                }
            }
            break;
        }
        break;
    case EFFECT_VM_DEFENDER_PARTNER:
        if (wk->defender > 1) {
            positions[0] = wk->defender ^ 2;
        } else {
            positions[0] = BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_NONE;
        }
        break;
    case EFFECT_VM_ALL:
        count = 0;
        for (pos = 0; pos <= 7; pos++) {
            if (BattleViewEffect_CheckExist(pos)) {
                positions[count] = pos;
                count++;
            }
        }
        break;
    case EFFECT_VM_PLAYER_SIDE:
    case EFFECT_VM_ENEMY_SIDE:
        start = 0;
        if (code != EFFECT_VM_PLAYER_SIDE) {
            start = 1;
        }
        count = 0;
        for (pos = start; pos <= 7; pos += 2) {
            if (BattleViewEffect_CheckExist(pos)) {
                positions[count] = pos;
                count++;
            }
        }
        break;
    }
    if (positions[0] != BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_NONE && positions[0] < 8) {
        if (BattleViewEffect_CheckExist(positions[0]) == TRUE) {
            positions[0] = BattleViewEffectVM_CheckPosition(wk, positions[0]);
        } else {
            positions[0] = BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_NONE;
            count = 0;
        }
    }
    return count;
}

static int BattleViewEffectVM_GetDefenderPositions(BtlvEffvm *wk, int unusedCode, int *positions) {
    int count = 1;
    int rule;
    int i;
    BattleViewMultiCellSpritePosition pos;

    positions[0] = wk->defender;
    if (positions[0] == BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_NONE) {
        rule = BattleViewEffect_GetBattleStyle();
        count = 0;
        if (rule == BTL_STYLE_SINGLE || rule == BTL_STYLE_ROTATION) {
            if (wk->param.target == MOVE_TARGET_ALL || wk->param.target == MOVE_TARGET_FIELD) {
                count = 1;
                positions[0] = wk->attacker;
                if (BattleViewEffect_CheckExist(wk->attacker ^ 1)) {
                    positions[1] = wk->attacker ^ 1;
                    count++;
                }
            } else {
                count = 0;
                if (BattleViewEffect_CheckExist(wk->attacker ^ 1)) {
                    positions[0] = wk->attacker ^ 1;
                    count++;
                }
            }
        } else {
            switch (wk->param.target) {
            case MOVE_TARGET_SELECTED:
            case MOVE_TARGET_USER_OR_ALLY:
            case MOVE_TARGET_ALLY:
            case MOVE_TARGET_FOE:
                break;
            case MOVE_TARGET_ALL_ADJACENT:
                if (rule == BTL_STYLE_TRIPLE && wk->attacker != BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_PLAYER_2 &&
                    wk->attacker != BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_ENEMY_2) {
                    int targets[4][3] = {
                        { 4, 5, 7 },
                        { 4, 5, 6 },
                        { 3, 4, 5 },
                        { 2, 4, 5 },
                    };
                    int row = (wk->attacker & 1) + (wk->attacker > 3 ? 2 : 0);

                    for (i = 0; i < 3; i++) {
                        if (BattleViewEffect_CheckExist(targets[row][i]) &&
                            !BattleViewMultiCellSprite_GetVanish(BattleViewEffect_GetMultiCellSprite(),
                                                                 targets[row][i])) {
                            positions[count] = targets[row][i];
                            count++;
                        }
                    }
                } else {
                    for (pos = 2; pos <= 7; pos++) {
                        if (wk->attacker != pos && BattleViewEffect_CheckExist(pos) &&
                            !BattleViewMultiCellSprite_GetVanish(BattleViewEffect_GetMultiCellSprite(), pos)) {
                            positions[count] = pos;
                            count++;
                        }
                    }
                }
                break;
            case MOVE_TARGET_ADJACENT_FOES:
            case MOVE_TARGET_USER:
            case MOVE_TARGET_RANDOM_FOE:
            case MOVE_TARGET_DEPENDS:
                if (rule == BTL_STYLE_DOUBLE) {
                    positions[0] = (wk->attacker & 1) ? BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_SINGLE_PLAYER
                                                      : BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_SINGLE_ENEMY;
                    count = 1;
                } else if (wk->attacker != BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_PLAYER_2 &&
                           wk->attacker != BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_ENEMY_2) {
                    positions[0] = sTripleDefaultDefenderEmitterCodes[wk->attacker];
                    count = 1;
                } else {
                    count = 1;
                    positions[0] = wk->attacker ^ 1;
                }
                break;
            case MOVE_TARGET_FOE_SIDE:
                if (rule == BTL_STYLE_DOUBLE) {
                    positions[0] = (wk->attacker & 1) ? BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_SINGLE_PLAYER
                                                      : BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_SINGLE_ENEMY;
                    count = 1;
                } else if (wk->attacker != BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_PLAYER_2 &&
                           wk->attacker != BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_ENEMY_2) {
                    positions[0] = sTripleFoeSideEmitterCodes[wk->attacker];
                    count = 1;
                } else {
                    count = 1;
                    positions[0] = wk->attacker ^ 1;
                }
                break;
            case MOVE_TARGET_USER_PARTY:
            case MOVE_TARGET_USER_SIDE:
                for (pos = (wk->attacker & 1) ? 3 : 2; pos <= 7; pos += 2) {
                    if (BattleViewEffect_CheckExist(pos) &&
                        !BattleViewMultiCellSprite_GetVanish(BattleViewEffect_GetMultiCellSprite(), pos)) {
                        positions[count] = pos;
                        count++;
                    }
                }
                break;
            case MOVE_TARGET_ALL:
            case MOVE_TARGET_FIELD:
                for (pos = 2; pos <= 7; pos++) {
                    if (BattleViewEffect_CheckExist(pos) &&
                        !BattleViewMultiCellSprite_GetVanish(BattleViewEffect_GetMultiCellSprite(), pos)) {
                        positions[count] = pos;
                        count++;
                    }
                }
                break;
            }
        }
    }
    return count;
}

static int BattleViewEffectVM_GetTargetPosition(VM *vm, int code) {
    BtlvEffvm *wk = VM_GetEnv(vm);
    int pos;

    switch (code) {
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_SINGLE_PLAYER:
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_SINGLE_ENEMY:
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_PLAYER_1:
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_ENEMY_1:
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_PLAYER_2:
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_ENEMY_2:
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_PLAYER_3:
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_ENEMY_3:
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_TRAINER_PLAYER_1:
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_TRAINER_ENEMY_1:
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_TRAINER_PLAYER_2:
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_TRAINER_ENEMY_2:
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_TRAINER_PLAYER_3:
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_TRAINER_ENEMY_3:
        pos = code;
        break;
    case EFFECT_VM_ATTACKER:
        pos = wk->attacker;
        if (pos == BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_NONE) {
            if (BattleViewEffect_CheckExist(2) == TRUE) {
                return 2;
            }
            if (BattleViewEffect_CheckExist(4) == TRUE) {
                return 4;
            }
            if (BattleViewEffect_CheckExist(6) == TRUE) {
                return 6;
            }
            return 0;
        }
        break;
    case EFFECT_VM_ATTACKER_PARTNER:
        if (wk->attacker > 1) {
            pos = wk->attacker ^ 2;
        } else {
            pos = BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_NONE;
        }
        break;
    case EFFECT_VM_DEFENDER:
        pos = wk->defender;
        if (pos == BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_NONE) {
            if (wk->attacker & 1) {
                if (BattleViewEffect_CheckExist(2) == TRUE) {
                    return 2;
                }
                if (BattleViewEffect_CheckExist(4) == TRUE) {
                    return 4;
                }
                if (BattleViewEffect_CheckExist(6) == TRUE) {
                    return 6;
                }
                return 0;
            }
            if (BattleViewEffect_CheckExist(3) == TRUE) {
                return 3;
            }
            if (BattleViewEffect_CheckExist(5) == TRUE) {
                return 5;
            }
            if (BattleViewEffect_CheckExist(7) == TRUE) {
                return 7;
            }
            return 1;
        }
        break;
    case EFFECT_VM_DEFENDER_PARTNER:
        if (wk->defender > 1) {
            pos = wk->defender ^ 2;
        } else {
            pos = BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_NONE;
        }
        break;
    }
    return BattleViewEffectVM_SwapSide(vm, pos);
}

static int BattleViewEffectVM_CheckPosition(BtlvEffvm *wk, int pos) {
    if (BattleViewEffect_CheckExist(pos) == TRUE) {
        if (wk->flipSides) {
            pos ^= 1;
        }
    } else {
        pos = BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_NONE;
    }
    return pos;
}

static int BattleViewEffectVM_SwapSide(VM *vm, int pos) {
    BtlvEffvm *wk = VM_GetEnv(vm);

    if (wk->flipSides) {
        pos ^= 1;
    }
    return pos;
}

static int BattleViewEffectVM_GetDefenderForEmitter(VM *vm, int *pos) {
    BtlvEffvm *wk = VM_GetEnv(vm);
    int ret = BattleViewEffect_GetBattleStyle();

    *pos = wk->defender;
    if (*pos == BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_NONE) {
        if (ret == BTL_STYLE_SINGLE || ret == BTL_STYLE_ROTATION || wk->isEffect == TRUE) {
            *pos = wk->attacker ^ 1;
        } else {
            switch (wk->param.target) {
            case MOVE_TARGET_ALL_ADJACENT:
            case MOVE_TARGET_ADJACENT_FOES:
            case MOVE_TARGET_ALL:
            case MOVE_TARGET_FIELD:
                if (ret == BTL_STYLE_DOUBLE) {
                    ret = 0;
                    *pos = (wk->attacker & 1) ? ret : 1;
                } else if (wk->attacker != BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_PLAYER_2 &&
                           wk->attacker != BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_ENEMY_2) {
                    ret = 1;
                    *pos = sTripleDefaultDefenderPositions[wk->attacker];
                } else {
                    *pos = wk->attacker ^ 1;
                }
                break;
            case MOVE_TARGET_USER:
            case MOVE_TARGET_RANDOM_FOE:
            case MOVE_TARGET_DEPENDS:
                *pos = wk->attacker ^ 1;
                break;
            case MOVE_TARGET_FOE_SIDE:
                ret = 0;
                *pos = (wk->attacker & 1) ? ret : 1;
                break;
            case MOVE_TARGET_USER_PARTY:
            case MOVE_TARGET_USER_SIDE:
                ret = 0;
                *pos = (wk->attacker & 1) ? 1 : ret;
                break;
            }
        }
    }
    return ret;
}

static BOOL BattleViewEffectVM_FindOrAddParticleId(BtlvEffvm *wk, u32 id, int *index) {
    int i;
    BOOL isNew = TRUE;

    for (i = 0; i < EFFECT_VM_PARTICLE_CAPACITY; i++) {
        if (id == wk->particleIds[i]) {
            isNew = FALSE;
            break;
        }
    }
    if (i == EFFECT_VM_PARTICLE_CAPACITY) {
        for (i = 0; i < EFFECT_VM_PARTICLE_CAPACITY; i++) {
            if (wk->particleIds[i] == -1) {
                wk->particleIds[i] = id;
                break;
            }
        }
    }
    *index = i;
    return isNew;
}

static void BattleViewEffectVM_SetEmitterCount(BtlvEffvm *wk, int index, void *resource) {
    wk->emitterCounts[index] = ((u16 *)resource)[4];
}

static int BattleViewEffectVM_FindParticleId(BtlvEffvm *wk, u32 id) {
    int i;

    for (i = 0; i < EFFECT_VM_PARTICLE_CAPACITY; i++) {
        if (id == wk->particleIds[i]) {
            break;
        }
    }
    return i;
}

static u32 BattleViewEffectVM_GetEmitterCount(BtlvEffvm *wk, int index) {
    return wk->emitterCounts[index];
}

static void BattleViewEffectVM_InitEmitter(SPLEmitter *emitter) {
    BattleViewEffectVMEmitParam *param = Particle_GetCallbackParam();
    BOOL flip = param->flip;
    VecFx32 from;
    VecFx32 to;
    VecFx32 start;
    VecFx32 axis;
    VecFx32 dir;
    VecFx32 base;
    MtxFx43 mtx;
    VecFx32 vec;
    VecFx32 flat;
    VecFx32 rotAxis;
    VecFx32 cameraPos;
    u16 spinAxis;
    VecFx16 emitterAxis;
    u16 angle;
    u32 rule;

    switch (param->from) {
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_SINGLE_PLAYER:
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_SINGLE_ENEMY:
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_PLAYER_1:
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_ENEMY_1:
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_PLAYER_2:
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_ENEMY_2:
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_PLAYER_3:
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_ENEMY_3:
        param->from = BattleViewEffectVM_SwapSide(param->vm, param->from);
        break;
    case EFFECT_VM_EMIT_ATTACKER:
    case EFFECT_VM_EMIT_DEFENDER:
        param->from = BattleViewEffectVM_GetTargetPosition(param->vm, param->from + 5);
        break;
    case EFFECT_VM_EMIT_EXPLICIT:
        from.x = param->fromPosition.x;
        from.y = param->fromPosition.y;
        from.z = param->fromPosition.z;
        break;
    case EFFECT_VM_EMIT_DOUBLE_PLAYER_1:
    case EFFECT_VM_EMIT_DOUBLE_ENEMY_1:
    case EFFECT_VM_EMIT_DOUBLE_PLAYER_2:
    case EFFECT_VM_EMIT_DOUBLE_ENEMY_2:
        BattleViewMultiCellSprite_GetDefaultPositionForStyle(BattleViewEffect_GetMultiCellSprite(), &from,
                                                             param->from - 12, BTL_STYLE_DOUBLE);
        param->from = -1;
        break;
    case EFFECT_VM_EMIT_DOUBLE_PLAYER_1_OFFSET:
    case EFFECT_VM_EMIT_DOUBLE_ENEMY_1_OFFSET:
    case EFFECT_VM_EMIT_DOUBLE_PLAYER_2_OFFSET:
    case EFFECT_VM_EMIT_DOUBLE_ENEMY_2_OFFSET:
        BattleViewMultiCellSprite_GetDefaultPositionForStyle(BattleViewEffect_GetMultiCellSprite(), &from,
                                                             param->from - 16, BTL_STYLE_DOUBLE);
        switch (param->from) {
        case EFFECT_VM_EMIT_DOUBLE_PLAYER_1_OFFSET:
            from.z += 0x1a00;
            break;
        case EFFECT_VM_EMIT_DOUBLE_ENEMY_1_OFFSET:
            from.z += 0x2600;
            break;
        case EFFECT_VM_EMIT_DOUBLE_PLAYER_2_OFFSET:
            from.z += 0x600;
            break;
        case EFFECT_VM_EMIT_DOUBLE_ENEMY_2_OFFSET:
            from.z += 0x3900;
            break;
        }
        param->from = -1;
        break;
    }
    if (param->from != -1 && param->from != EFFECT_VM_EMIT_EXPLICIT) {
        BattleViewMultiCellSprite_GetDefaultPosition(BattleViewEffect_GetMultiCellSprite(), &from, param->from);
    }
    switch (param->to) {
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_SINGLE_PLAYER:
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_SINGLE_ENEMY:
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_PLAYER_1:
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_ENEMY_1:
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_PLAYER_2:
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_ENEMY_2:
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_PLAYER_3:
    case BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_ENEMY_3:
        param->to = BattleViewEffectVM_SwapSide(param->vm, param->to);
        break;
    case EFFECT_VM_EMIT_ATTACKER:
        param->to = BattleViewEffectVM_GetTargetPosition(param->vm, param->to + 5);
        break;
    case EFFECT_VM_EMIT_ATTACKER_MIRRORED:
        flip = TRUE;
        param->to = BattleViewEffectVM_GetTargetPosition(param->vm, param->to + 4);
        break;
    case EFFECT_VM_EMIT_DEFENDER_MIRRORED:
        flip = TRUE;
    case EFFECT_VM_EMIT_DEFENDER:
        rule = BattleViewEffectVM_GetDefenderForEmitter(param->vm, &param->to);
        BattleViewMultiCellSprite_GetDefaultPositionForStyle(BattleViewEffect_GetMultiCellSprite(), &to, param->to,
                                                             rule);
        param->to = -1;
        break;
    case EFFECT_VM_EMIT_EXPLICIT:
        to.x = param->toPosition.x;
        to.y = param->toPosition.y;
        to.z = param->toPosition.z;
        break;
    case EFFECT_VM_EMIT_DOUBLE_PLAYER_1:
    case EFFECT_VM_EMIT_DOUBLE_ENEMY_1:
    case EFFECT_VM_EMIT_DOUBLE_PLAYER_2:
    case EFFECT_VM_EMIT_DOUBLE_ENEMY_2:
        BattleViewMultiCellSprite_GetDefaultPositionForStyle(BattleViewEffect_GetMultiCellSprite(), &to, param->to - 12,
                                                             BTL_STYLE_DOUBLE);
        param->to = -1;
        break;
    case EFFECT_VM_EMIT_DOUBLE_PLAYER_1_OFFSET:
    case EFFECT_VM_EMIT_DOUBLE_ENEMY_1_OFFSET:
    case EFFECT_VM_EMIT_DOUBLE_PLAYER_2_OFFSET:
    case EFFECT_VM_EMIT_DOUBLE_ENEMY_2_OFFSET:
        BattleViewMultiCellSprite_GetDefaultPositionForStyle(BattleViewEffect_GetMultiCellSprite(), &to, param->to - 16,
                                                             BTL_STYLE_DOUBLE);
        // The start's code, not the target's, picks the height, and the start's is no longer 18-21 by now
        switch (param->from) {
        case EFFECT_VM_EMIT_DOUBLE_PLAYER_1_OFFSET:
            to.z += 0x1a00;
            break;
        case EFFECT_VM_EMIT_DOUBLE_ENEMY_1_OFFSET:
            to.z += 0x2600;
            break;
        case EFFECT_VM_EMIT_DOUBLE_PLAYER_2_OFFSET:
            to.z += 0x600;
            break;
        case EFFECT_VM_EMIT_DOUBLE_ENEMY_2_OFFSET:
            to.z += 0x3900;
            break;
        }
        param->to = -1;
        break;
    }
    if (param->to != -1 && param->to != EFFECT_VM_EMIT_EXPLICIT) {
        BattleViewMultiCellSprite_GetDefaultPosition(BattleViewEffect_GetMultiCellSprite(), &to, param->to);
    }
    BattleViewEffect_GetBattleStyle();
    from.z += 0x500;
    to.z += 0x500;
    if (param->offsetMode == EFFECT_VM_EMITTER_PROJECT_MIRROR || param->offsetMode == EFFECT_VM_EMITTER_PROJECT) {
        BattleViewEffectVM_ProjectToScreen(&from, &param->offset);
        BattleViewEffectVM_ProjectToScreen(&to, &param->offset);
    } else if (param->offsetMode == EFFECT_VM_EMITTER_PROJECT_START) {
        start.x = from.x;
        start.y = from.y;
        start.z = from.z;
        from.y += param->offset.y;
        BattleViewEffectVM_ProjectToScreen(&start, &param->offset);
    } else {
        from.y += param->offset.y;
    }
    to.y += param->offset.y;
    if (param->motionType != EFFECT_VM_EMITTER_STILL) {
        BtlvEffvm *wk = VM_GetEnv(param->vm);
        BattleViewEffectVMEmitterMotionWork *work;

        wk->allocs[wk->allocCount] = GFL_HeapAllocate(
            HEAPID_TAIL(wk->heapId), sizeof(BattleViewEffectVMEmitterMotionWork), FALSE, "btlv_effvm.c", 6693);
        work = wk->allocs[wk->allocCount];
        ParticleEmitter_SetUserData(emitter, work);
        ParticleEmitter_SetUpdateCallback(emitter, BattleViewEffectVM_MoveEmitterArc);
        wk->allocCount++;
        work->angle = 0;
        work->wait = 0;
        work->waitAccum = 0;
        work->waitStep = 0;
        work->type = param->motionType;
        work->frames = param->motionFrames >> FX32_SHIFT;
        work->offsetMode = param->offsetMode;
        if (param->motionType == EFFECT_VM_EMITTER_ARC_DELAYED) {
            work->angleStep = FX_Div(0x6000 * FX32_ONE, param->motionFrames);
        } else if (param->motionType == EFFECT_VM_EMITTER_WAVE_Y || param->motionType == EFFECT_VM_EMITTER_WAVE_Z) {
            work->angleStep = FX_Div(0x8000 * FX32_ONE, param->motionFrames);
            work->angle2Step = FX_Div(0x10000 * FX32_ONE, param->motionFrames);
            work->angle2Step = FX_Mul(work->angle2Step, param->turns);
        } else {
            work->angleStep = FX_Div(0x8000 * FX32_ONE, param->motionFrames);
        }
        if (work->angleStep == 0) {
            work->angleStep = 1;
        }
        work->radius = VEC_Distance(&from, &to) / 2;
        if (param->motionType == EFFECT_VM_EMITTER_FLAT || param->motionType == EFFECT_VM_EMITTER_FLAT_FROM_TARGET) {
            work->height = 0;
        } else {
            work->height = param->motionHeight;
        }
        if (param->motionType == EFFECT_VM_EMITTER_FLAT_FROM_TARGET) {
            fx32 x;
            fx32 y;
            fx32 z;

            x = from.x;
            from.x = to.x;
            y = from.y;
            from.y = to.y;
            z = from.z;
            from.z = to.z;
            to.x = x + from.x;
            to.y = y + from.y;
            to.z = z + from.z;
        }
        dir.x = to.x - from.x;
        dir.y = to.y - from.y;
        dir.z = to.z - from.z;
        VEC_Normalize(&dir, &dir);
        base.x = FX32_ONE;
        base.y = 0;
        base.z = 0;
        angle = FX_AcosIdx(VEC_DotProduct(&base, &dir));
        VEC_CrossProduct(&base, &dir, &axis);
        VEC_Normalize(&axis, &axis);
        MTX_RotAxis43(&work->mtx, &axis, FX_SinIdx(angle), FX_CosIdx(angle));
        work->mtx.rt.trans.x = from.x;
        work->mtx.rt.trans.y = from.y;
        work->mtx.rt.trans.z = from.z;
    }
    if (param->from != EFFECT_VM_EMIT_EXPLICIT && param->to != EFFECT_VM_EMIT_EXPLICIT && param->from != param->to) {
        spinAxis = 2;
        to.x -= from.x;
        to.y -= from.y;
        to.z -= from.z;
        ParticleEmitter_SetMagnetTarget(emitter, &to);
        ParticleEmitter_SetConvergenceTarget(emitter, &to);
        flat.x = to.x;
        flat.y = 0;
        flat.z = to.z;
        ParticleEmitter_GetAxis(emitter, &emitterAxis);
        vec.x = emitterAxis.x;
        vec.y = 0;
        vec.z = emitterAxis.z;
        VEC_Normalize(&vec, &vec);
        VEC_Normalize(&flat, &flat);
        angle = FX_AcosIdx(VEC_DotProduct(&vec, &flat));
        VEC_CrossProduct(&vec, &flat, &rotAxis);
        VEC_Normalize(&rotAxis, &rotAxis);
        MTX_RotAxis43(&mtx, &rotAxis, FX_SinIdx(angle), FX_CosIdx(angle));
        vec.x = emitterAxis.x;
        vec.y = emitterAxis.y;
        vec.z = emitterAxis.z;
        MTX_MultVec43(&vec, &mtx, &vec);
        VEC_Normalize(&vec, &vec);
        if (flip == TRUE) {
            vec.x *= -1;
            vec.z *= -1;
        }
        emitterAxis.x = vec.x;
        emitterAxis.y = vec.y;
        emitterAxis.z = vec.z;
        if (angle < 0x2000 || (angle > 0x6000 && angle < 0xa000) || angle > 0xe000) {
            spinAxis = 0;
        }
        ParticleEmitter_SetSpinAxis(emitter, &spinAxis);
        ParticleEmitter_SetAxis(emitter, &emitterAxis);
    }
    if ((param->offsetMode != EFFECT_VM_EMITTER_WORLD && (param->from & 1)) ||
        param->offsetMode == EFFECT_VM_EMITTER_WORLD || param->offsetMode == EFFECT_VM_EMITTER_PROJECT ||
        param->offsetMode == EFFECT_VM_EMITTER_PROJECT_START) {
        fx32 radius = ParticleEmitter_GetRadius(emitter);
        fx32 lifeTime = ParticleEmitter_GetParticleLifeTime(emitter) << FX32_SHIFT;
        fx16 scale = ParticleEmitter_GetBaseScale(emitter);
        fx32 length = ParticleEmitter_GetLength(emitter);
        fx16 amplifier;

        if (param->radiusScale != 0) {
            ParticleEmitter_SetRadius(emitter, FX_Mul(radius, param->radiusScale));
            ParticleEmitter_SetLength(emitter, FX_Mul(length, param->radiusScale));
        }
        if (param->lifeTimeScale != 0) {
            ParticleEmitter_SetParticleLifeTime(emitter, FX_Mul(lifeTime, param->lifeTimeScale) >> FX32_SHIFT);
        }
        if (param->scaleScale != 0) {
            ParticleEmitter_SetBaseScale(emitter, (fx16)FX_Mul(scale, param->scaleScale));
        }
        if (param->cameraScale != 0) {
            // Particle_GetCameraPosition and Particle_SetCameraPosition take the emitter here, though
            // gfl/g3d/g3d_particle.h types them for a system
            Particle_GetCameraPosition((ParticleSystem *)emitter, &cameraPos);
            cameraPos.x = FX_MUL(cameraPos.x, param->cameraScale);
            cameraPos.y = FX_MUL(cameraPos.y, param->cameraScale);
            cameraPos.z = FX_MUL(cameraPos.z, param->cameraScale);
            Particle_SetCameraPosition((ParticleSystem *)emitter, &cameraPos);
            amplifier = ParticleEmitter_GetInitVelPositionAmplifier(emitter);
            ParticleEmitter_SetInitVelPositionAmplifier(emitter, (fx16)FX_MUL(amplifier, param->cameraScale));
            amplifier = ParticleEmitter_GetInitVelAxisAmplifier(emitter);
            ParticleEmitter_SetInitVelAxisAmplifier(emitter, (fx16)FX_MUL(amplifier, param->cameraScale));
        }
    }
    if (param->offsetMode == EFFECT_VM_EMITTER_PROJECT_START) {
        ParticleEmitter_SetPosition(emitter, &start);
    } else {
        ParticleEmitter_SetPosition(emitter, &from);
    }
    GFL_HeapFree(param);
}

static void BattleViewEffectVM_MoveEmitterArc(SPLEmitter *emitter, u32 type) {
    BattleViewEffectVMEmitterMotionWork *work = ParticleEmitter_GetUserData(emitter);
    VecFx32 pos;
    u16 angle;
    u16 angle2;

    if (work->frames != 0 && type != 0) {
        if (work->type == EFFECT_VM_EMITTER_ARC_DELAYED) {
            if (work->wait != 0) {
                work->wait--;
                return;
            }
            work->waitStep += 12;
            work->waitAccum += work->waitStep;
            work->wait = work->waitAccum >> FX32_SHIFT;
        }
        work->frames--;
        work->angle += work->angleStep;
        work->angle2 += work->angle2Step;
        angle = (work->angle >> FX32_SHIFT) + 0xc000;
        angle2 = (work->angle2 >> FX32_SHIFT) + 0xc000;
        pos.x = FX_SinIdx(angle);
        pos.x = FX_Mul(pos.x, work->radius);
        pos.x += work->radius;
        if (work->type == EFFECT_VM_EMITTER_WAVE_Z) {
            pos.z = FX_CosIdx(angle2);
            pos.z = FX_Mul(pos.z, work->height);
            pos.y = 0;
        } else if (work->type == EFFECT_VM_EMITTER_WAVE_Y) {
            pos.y = FX_CosIdx(angle2);
            pos.y = FX_Mul(pos.y, work->height);
            pos.z = 0;
        } else {
            pos.y = FX_CosIdx(angle);
            pos.y = FX_Mul(pos.y, work->height);
            pos.z = 0;
        }
        MTX_MultVec43(&pos, &work->mtx, &pos);
        if (work->offsetMode != EFFECT_VM_EMITTER_WORLD) {
            BattleViewEffectVM_ProjectToScreen(&pos, NULL);
        }
        ParticleEmitter_SetPosition(emitter, &pos);
    }
}

static void BattleViewEffectVM_InitCircleEmitter(SPLEmitter *emitter) {
    BattleViewEffectVMEmitterCircleWork *work = Particle_GetCallbackParam();

    if (work->ortho && work->center.z < 0) {
        ParticleEmitter_SetBaseScale(emitter, FX32_HALF);
    }
    ParticleEmitter_SetUserData(emitter, work);
    ParticleEmitter_SetUpdateCallback(emitter, BattleViewEffectVM_MoveCircleEmitter);
}

static void BattleViewEffectVM_MoveCircleEmitter(SPLEmitter *emitter, u32 type) {
    BattleViewEffectVMEmitterCircleWork *work = ParticleEmitter_GetUserData(emitter);
    VecFx32 pos;

    if (type != 0) {
        if (work->delay == 0) {
            if (work->wait == 0) {
                work->wait = work->waitReset;
                if (work->type & 1) {
                    work->angle = work->angle - work->angleStep;
                } else {
                    work->angle = work->angle + work->angleStep;
                }
                work->angle = (u16)work->angle;
                pos.x = FX_SinIdx(work->angle);
                pos.x = FX_Mul(pos.x, work->radiusX);
                pos.x += work->center.x;
                pos.y = work->center.y;
                pos.z = FX_CosIdx(work->angle);
                pos.z = FX_Mul(pos.z, work->radiusZ);
                pos.z += work->center.z;
                if (work->ortho) {
                    BattleViewEffectVM_ProjectToScreen(&pos, NULL);
                }
                ParticleEmitter_SetPosition(emitter, &pos);
                if (work->frames != 0) {
                    work->frames--;
                } else {
                    work->frames = work->framesReset;
                    work->delay = work->delayReset;
                }
            } else {
                work->wait--;
            }
        } else {
            work->delay--;
        }
    }
}

static void BattleViewEffectVM_DeleteParticle(ParticleSystem *particle) {
    void *work = Particle_GetWork(particle);

    Particle_DeleteSystem(particle);
    GFL_HeapFree(work);
}

static void BattleViewEffectVM_ResetMultiCellSprite(BtlvEffvm *wk) {
    if (wk->multiCellSpriteCameraMode == EFFECT_VM_MULTI_CELL_SPRITE_CAMERA_DEPTH) {
        BattleViewMultiCellSprite_ClearFlatAll(BattleViewEffect_GetMultiCellSprite());
    } else {
        BattleViewMultiCellSprite_SetFlatAll(BattleViewEffect_GetMultiCellSprite());
    }
}

static void BattleViewEffectVM_PlaySENow(u32 se, u32 player, int pan, int pitch, int volume, int modDepth,
                                         int modSpeed) {
    if (player == EFFECT_VM_SE_PLAYER_AUTO) {
        GFL_SoundSEPlay(se);
        player = GFL_SoundSequenceGetPlayerIndex(se);
    } else {
        GFL_SEPlayKeepVol(se, player);
    }
    NNS_SndPlayerSetVolume(GFL_SoundPlayerGetHandle(player), volume);
    GFL_SoundPlayerSetParams(player, -1, -1, pan);
    GFL_SoundPlayerSetParams(player, -1, pitch, -1);
    if (modDepth != 0) {
        NNS_SndPlayerSetTrackModDepth(GFL_SoundPlayerGetHandle(player), 0xffff, modDepth);
        NNS_SndPlayerSetTrackModSpeed(GFL_SoundPlayerGetHandle(player), 0xffff, modSpeed);
    }
}

// A script variable; an unknown id returns whatever r0 holds, as the original does
static u32 BattleViewEffectVM_GetVariable(BtlvEffvm *wk, int id) {
    switch (id) {
    case EFFECT_VM_VAR_WEIGHT:
    case EFFECT_VM_VAR_WEIGHT + 1:
    case EFFECT_VM_VAR_WEIGHT + 2:
    case EFFECT_VM_VAR_WEIGHT + 3:
    case EFFECT_VM_VAR_WEIGHT + 4:
    case EFFECT_VM_VAR_WEIGHT + 5:
    case EFFECT_VM_VAR_WEIGHT + 6:
    case EFFECT_VM_VAR_WEIGHT + 7:
        return BattleViewMultiCellSprite_GetWeight(BattleViewEffect_GetMultiCellSprite(), id);
    case EFFECT_VM_VAR_ATTACKER_WEIGHT:
        return BattleViewMultiCellSprite_GetWeight(BattleViewEffect_GetMultiCellSprite(), wk->attacker);
    case EFFECT_VM_VAR_TARGET:
        return wk->param.target;
    case EFFECT_VM_VAR_VARIANT:
        return wk->param.variant;
    case EFFECT_VM_VAR_PARAM_2:
        return wk->param.param2;
    case EFFECT_VM_VAR_SHAKES:
        return wk->param.shakes;
    case EFFECT_VM_VAR_CAUGHT:
        return wk->param.caught;
    case EFFECT_VM_VAR_CRITICAL:
        return wk->param.critical;
    case EFFECT_VM_VAR_ITEM:
        return wk->param.itemNumber;
    case EFFECT_VM_VAR_VALUE:
        return wk->value;
    case EFFECT_VM_VAR_ATTACKER:
        return wk->attacker;
    case EFFECT_VM_VAR_ATTACKER_VANISH:
        return BattleViewMultiCellSprite_GetVanish(BattleViewEffect_GetMultiCellSprite(), wk->attacker);
    case EFFECT_VM_VAR_ATTACKER_SIDE:
        return wk->attacker & 1;
    case EFFECT_VM_VAR_RARE:
    case EFFECT_VM_VAR_RARE + 1:
    case EFFECT_VM_VAR_RARE + 2:
    case EFFECT_VM_VAR_RARE + 3:
    case EFFECT_VM_VAR_RARE + 4:
    case EFFECT_VM_VAR_RARE + 5:
    case EFFECT_VM_VAR_RARE + 6:
    case EFFECT_VM_VAR_RARE + 7:
        if (BattleViewMultiCellSprite_GetFlags(BattleViewEffect_GetMultiCellSprite(), id - EFFECT_VM_VAR_RARE) &
            BATTLE_VIEW_MULTI_CELL_SPRITE_FLAG_RARE) {
            return TRUE;
        }
        return FALSE;
    case EFFECT_VM_VAR_ATTACKER_RARE:
        if (BattleViewMultiCellSprite_GetFlags(BattleViewEffect_GetMultiCellSprite(), wk->attacker) &
            BATTLE_VIEW_MULTI_CELL_SPRITE_FLAG_RARE) {
            return TRUE;
        }
        return FALSE;
    case EFFECT_VM_VAR_NO_BOUNCE:
    case EFFECT_VM_VAR_NO_BOUNCE + 1:
    case EFFECT_VM_VAR_NO_BOUNCE + 2:
    case EFFECT_VM_VAR_NO_BOUNCE + 3:
    case EFFECT_VM_VAR_NO_BOUNCE + 4:
    case EFFECT_VM_VAR_NO_BOUNCE + 5:
    case EFFECT_VM_VAR_NO_BOUNCE + 6:
    case EFFECT_VM_VAR_NO_BOUNCE + 7:
        return BattleViewMultiCellSprite_IsNoBounce(BattleViewEffect_GetMultiCellSprite(),
                                                    id - EFFECT_VM_VAR_NO_BOUNCE);
    case EFFECT_VM_VAR_ATTACKER_NO_BOUNCE:
        return BattleViewMultiCellSprite_IsNoBounce(BattleViewEffect_GetMultiCellSprite(), wk->attacker);
    case EFFECT_VM_VAR_IS_MULTI:
        return BattleViewEffect_IsMulti();
    case EFFECT_VM_VAR_BATTLE_STYLE:
        return BattleViewEffect_GetBattleStyle();
    case EFFECT_VM_VAR_TRAINER_TYPE:
    case EFFECT_VM_VAR_TRAINER_TYPE + 1:
    case EFFECT_VM_VAR_TRAINER_TYPE + 2:
    case EFFECT_VM_VAR_TRAINER_TYPE + 3:
        return BattleViewEffect_GetTrainerType(id - EFFECT_VM_VAR_TRAINER_TYPE);
    case EFFECT_VM_VAR_STOP_CELL_FLAGS:
    case EFFECT_VM_VAR_STOP_CELL_FLAGS + 1:
    case EFFECT_VM_VAR_STOP_CELL_FLAGS + 2:
    case EFFECT_VM_VAR_STOP_CELL_FLAGS + 3:
    case EFFECT_VM_VAR_STOP_CELL_FLAGS + 4:
    case EFFECT_VM_VAR_STOP_CELL_FLAGS + 5:
    case EFFECT_VM_VAR_STOP_CELL_FLAGS + 6:
    case EFFECT_VM_VAR_STOP_CELL_FLAGS + 7:
        return BattleViewMultiCellSprite_GetStopCellFlags(BattleViewEffect_GetMultiCellSprite(),
                                                          id - EFFECT_VM_VAR_STOP_CELL_FLAGS);
    case EFFECT_VM_VAR_ATTACKER_STOP_CELL_FLAGS:
        return BattleViewMultiCellSprite_GetStopCellFlags(BattleViewEffect_GetMultiCellSprite(), wk->attacker);
    case EFFECT_VM_VAR_MULTI_CELL_SPRITE_SCALED:
        return wk->multiCellSpriteScaled;
    case EFFECT_VM_VAR_CAMERA_SAVED:
        return wk->cameraSaved;
    case EFFECT_VM_VAR_MESSAGE_IDLE_RESTORE:
        return wk->messageIdleNeedsRestore;
    case EFFECT_VM_VAR_CAMERA_LOCKED:
        return wk->cameraLocked;
    case EFFECT_VM_VAR_DEFENDER:
        return wk->defender;
    case EFFECT_VM_VAR_N_POKEMON:
    case EFFECT_VM_VAR_N_POKEMON + 1:
    case EFFECT_VM_VAR_N_POKEMON + 2:
    case EFFECT_VM_VAR_N_POKEMON + 3:
    case EFFECT_VM_VAR_N_POKEMON + 4:
    case EFFECT_VM_VAR_N_POKEMON + 5:
    case EFFECT_VM_VAR_N_POKEMON + 6:
    case EFFECT_VM_VAR_N_POKEMON + 7:
        if (BattleViewMultiCellSprite_GetFlags(BattleViewEffect_GetMultiCellSprite(), id - EFFECT_VM_VAR_N_POKEMON) &
            BATTLE_VIEW_MULTI_CELL_SPRITE_FLAG_N_POKEMON) {
            return TRUE;
        }
        return FALSE;
    case EFFECT_VM_VAR_ATTACKER_N_POKEMON:
        if (BattleViewMultiCellSprite_GetFlags(BattleViewEffect_GetMultiCellSprite(), wk->attacker) &
            BATTLE_VIEW_MULTI_CELL_SPRITE_FLAG_N_POKEMON) {
            return TRUE;
        }
        return FALSE;
    case EFFECT_VM_VAR_FAMOUS:
    case EFFECT_VM_VAR_FAMOUS + 1:
    case EFFECT_VM_VAR_FAMOUS + 2:
    case EFFECT_VM_VAR_FAMOUS + 3:
    case EFFECT_VM_VAR_FAMOUS + 4:
    case EFFECT_VM_VAR_FAMOUS + 5:
    case EFFECT_VM_VAR_FAMOUS + 6:
    case EFFECT_VM_VAR_FAMOUS + 7:
        if (BattleViewMultiCellSprite_GetFlags(BattleViewEffect_GetMultiCellSprite(), id - EFFECT_VM_VAR_FAMOUS) &
            BATTLE_VIEW_MULTI_CELL_SPRITE_FLAG_FAMOUS) {
            return TRUE;
        }
        return FALSE;
    case EFFECT_VM_VAR_ATTACKER_FAMOUS:
        if (BattleViewMultiCellSprite_GetFlags(BattleViewEffect_GetMultiCellSprite(), wk->attacker) &
            BATTLE_VIEW_MULTI_CELL_SPRITE_FLAG_FAMOUS) {
            return TRUE;
        }
        return FALSE;
    }
}

static void BattleViewEffectVM_AddEmitters(BtlvEffvm *wk, BattleViewEffectVMEmitParam *param, int index,
                                           int resourceId) {
    int i;
    BattleViewEffectVMEmitParam *emit;

    if (param->to == param->from &&
        (param->to == EFFECT_VM_EMIT_DEFENDER || param->to == EFFECT_VM_EMIT_DEFENDER_MIRRORED)) {
        int positions[8];
        int count;

        if (param->to == EFFECT_VM_EMIT_DEFENDER_MIRRORED) {
            param->flip = TRUE;
        }
        count = BattleViewEffectVM_GetDefenderPositions(wk, EFFECT_VM_DEFENDER, positions);
        if (count != 0) {
            for (i = 0; i < count; i++) {
                emit = GFL_HeapAllocate(HEAPID_TAIL(wk->heapId), sizeof(BattleViewEffectVMEmitParam), TRUE,
                                        "btlv_effvm.c", 7435);
                *emit = *param;
                emit->from = positions[i];
                emit->to = positions[i];
                if (Particle_CreateEmitterWithCallback(wk->particles[index], resourceId, BattleViewEffectVM_InitEmitter,
                                                       emit) == (SPLEmitter *)-1) {
                    GFL_HeapFree(emit);
                }
            }
        }
    } else if (param->to == param->from && wk->param.target == MOVE_TARGET_USER_SIDE && !wk->isEffect &&
               wk->move != MOVE_TAILWIND &&
               (param->to == EFFECT_VM_EMIT_ATTACKER || param->to == EFFECT_VM_EMIT_ATTACKER_MIRRORED)) {
        int targets[8];
        int count;

        if (param->to == EFFECT_VM_EMIT_ATTACKER_MIRRORED) {
            param->flip = TRUE;
        }
        switch (BattleViewEffect_GetBattleStyle()) {
        case BTL_STYLE_SINGLE:
        case BTL_STYLE_ROTATION:
        default:
            targets[0] = wk->attacker;
            count = 1;
            break;
        case BTL_STYLE_DOUBLE:
            targets[0] = (wk->attacker & 1) ? 1 : 0;
            count = 1;
            break;
        case BTL_STYLE_TRIPLE:
            targets[0] = (wk->attacker & 1) ? 19 : 18;
            targets[1] = (wk->attacker & 1) ? 21 : 20;
            count = 2;
            break;
        }
        if (count != 0) {
            for (i = 0; i < count; i++) {
                emit = GFL_HeapAllocate(HEAPID_TAIL(wk->heapId), sizeof(BattleViewEffectVMEmitParam), TRUE,
                                        "btlv_effvm.c", 7490);
                *emit = *param;
                emit->from = targets[i];
                emit->to = targets[i];
                if (Particle_CreateEmitterWithCallback(wk->particles[index], resourceId, BattleViewEffectVM_InitEmitter,
                                                       emit) == (SPLEmitter *)-1) {
                    GFL_HeapFree(emit);
                }
            }
        }
    } else {
        emit =
            GFL_HeapAllocate(HEAPID_TAIL(wk->heapId), sizeof(BattleViewEffectVMEmitParam), TRUE, "btlv_effvm.c", 7509);
        *emit = *param;
        if (Particle_CreateEmitterWithCallback(wk->particles[index], resourceId, BattleViewEffectVM_InitEmitter,
                                               emit) == (SPLEmitter *)-1) {
            GFL_HeapFree(emit);
        }
    }
}

static BOOL BattleViewEffectVM_AddCircleEmitter(VM *vm, BtlvEffvm *wk, BOOL ortho) {
    int index = BattleViewEffectVM_FindParticleId(wk, BattleViewEffectVM_GetBallParticleId(wk, VM_Read32(vm)));
    int resourceId = VM_Read32(vm);
    int pos = 0;
    BattleViewEffectVMEmitterCircleWork *work;
    fx32 offsetY;

    wk->allocs[wk->allocCount] = GFL_HeapAllocate(HEAPID_TAIL(wk->heapId), sizeof(BattleViewEffectVMEmitterCircleWork),
                                                  FALSE, "btlv_effvm.c", 7544);
    work = wk->allocs[wk->allocCount];
    wk->allocCount++;
    work->type = VM_Read32(vm);
    work->radiusX = VM_Read32(vm);
    work->radiusZ = VM_Read32(vm);
    offsetY = VM_Read32(vm);
    work->angle = 0;
    work->frames = VM_Read32(vm);
    work->framesReset = work->frames;
    work->wait = 0;
    work->waitReset = VM_Read32(vm);
    work->scriptArg12 = VM_Read32(vm);
    work->delay = 0;
    work->delayReset = VM_Read32(vm);
    work->angleStep = 0x10000 / work->frames;
    work->ortho = ortho;
    if (index != EFFECT_VM_PARTICLE_CAPACITY) {
        if (ortho == TRUE && Particle_GetCamera(wk->particles[index]) == NULL) {
            G3DCameraProjection projection;
            VecFx32 camPos = { 0, 0, 0 };
            VecFx32 up = CIRCLE_EMITTER_UP;
            VecFx32 target = CIRCLE_EMITTER_TARGET;

            projection.type = G3DCAM_PROJECTION_ORTHO;
            projection.param1 = FX32_CONST(3);
            projection.param2 = FX32_CONST(-3);
            projection.param3 = FX32_CONST(-4);
            projection.param4 = FX32_CONST(4);
            projection.near = FX32_ONE;
            projection.far = FX32_CONST(512);
            projection.ndcRangeOverride = FX32_ONE;
            Particle_SetCamera(wk->particles[index], &projection, 0x2000, &camPos, &up, &target,
                               HEAPID_TAIL(wk->heapId));
        }
        switch (work->type) {
        case EFFECT_VM_ORBIT_ATTACKER_FORWARD:
        case EFFECT_VM_ORBIT_ATTACKER_REVERSE:
            pos = BattleViewEffectVM_GetTargetPosition(vm, EFFECT_VM_ATTACKER);
            BattleViewMultiCellSprite_GetDefaultPosition(BattleViewEffect_GetMultiCellSprite(), &work->center, pos);
            break;
        case EFFECT_VM_ORBIT_DEFENDER_FORWARD:
        case EFFECT_VM_ORBIT_DEFENDER_REVERSE:
            pos = BattleViewEffectVM_GetTargetPosition(vm, EFFECT_VM_DEFENDER);
            BattleViewMultiCellSprite_GetDefaultPosition(BattleViewEffect_GetMultiCellSprite(), &work->center, pos);
            break;
        case EFFECT_VM_ORBIT_ORIGIN_FORWARD:
        case EFFECT_VM_ORBIT_ORIGIN_REVERSE:
            work->center.x = 0;
            work->center.y = 0;
            work->center.z = 0;
            break;
        }
        if (pos & 1) {
            work->angle = 0x8000;
        }
        work->center.y += offsetY;
        if (Particle_CreateEmitterWithCallback(wk->particles[index], resourceId, BattleViewEffectVM_InitCircleEmitter,
                                               work) == (SPLEmitter *)-1) {
            GFL_HeapFree(work);
        }
    }
    return wk->ret;
}

static void BattleViewEffectVM_ProjectToScreen(VecFx32 *pos, const VecFx32 *offset) {
    MtxFx44 mtx;
    fx32 w;

    MTX_Copy43To44_(&NNS_G3dGlb.cameraMtx, &mtx);
    MTX_Concat44(&mtx, &NNS_G3dGlb.projMtx, &mtx);
    if (offset != NULL) {
        pos->x += offset->x;
        pos->y += offset->y;
        pos->z += offset->z;
    }
    BattleViewEffectVM_MulVec44(pos, &mtx, pos, &w);
    pos->x = FX_Mul(FX_Div(pos->x, w), FX32_CONST(4));
    pos->y = FX_Mul(FX_Div(pos->y, w), FX32_CONST(3));
    pos->z = -pos->z;
}

static void BattleViewEffectVM_MulVec44(const VecFx32 *src, const MtxFx44 *mtx, VecFx32 *dest, fx32 *w) {
    fx32 x = src->x;
    fx32 y = src->y;
    fx32 z = src->z;
    fx64 sum;

    sum = ((fx64)x * mtx->m[0][0] + (fx64)y * mtx->m[1][0] + (fx64)z * mtx->m[2][0]);
    dest->x = (fx32)(sum >> FX32_SHIFT) + mtx->m[3][0];
    sum = ((fx64)x * mtx->m[0][1] + (fx64)y * mtx->m[1][1] + (fx64)z * mtx->m[2][1]);
    dest->y = (fx32)(sum >> FX32_SHIFT) + mtx->m[3][1];
    sum = ((fx64)x * mtx->m[0][2] + (fx64)y * mtx->m[1][2] + (fx64)z * mtx->m[2][2]);
    dest->z = (fx32)(sum >> FX32_SHIFT) + mtx->m[3][2];
    sum = ((fx64)x * mtx->m[0][3] + (fx64)y * mtx->m[1][3] + (fx64)z * mtx->m[2][3]);
    *w = (fx32)(sum >> FX32_SHIFT) + mtx->m[3][3];
}

static u32 BattleViewEffectVM_GetBallParticleId(BtlvEffvm *wk, u32 id) {
    u32 ball;
    u32 source = wk->ballSource;

    if (source == EFFECT_VM_BALL_SOURCE_ATTACKER) {
        ball = BattleViewMultiCellSprite_GetBall(BattleViewEffect_GetMultiCellSprite(), wk->attacker);
    } else if (source != EFFECT_VM_BALL_SOURCE_ITEM) {
        ball = BattleViewMultiCellSprite_GetBall(BattleViewEffect_GetMultiCellSprite(), source);
    } else {
        ball = PML_ItemGetMonsBallID(wk->param.itemNumber);
    }
    if (ball == EFFECT_VM_BALL_NONE || ball > EFFECT_VM_BALL_DREAM) {
        ball = EFFECT_VM_BALL_POKEMON;
    }
    ball--;
    switch (id) {
    case 3:
        id += ball;
        break;
    case 29:
        if (ball + 1 == EFFECT_VM_BALL_DREAM) {
            ball = 16;
        } else if (ball + 1 >= EFFECT_VM_BALL_CHERISH) {
            ball = 3;
        }
        id += ball;
        break;
    case 46:
    case 47:
    case 48:
    case 49:
        id += ball * 4;
        break;
    }
    return id;
}

static void BattleViewEffectVM_StartBgmFade(BtlvEffvm *wk, fx32 start, fx32 end, int frames) {
    BattleViewEffectVMBgmFadeWork *work;

    if (start > end) {
        if (wk->bgmLowered) {
            wk->bgmLowerRequested = TRUE;
            return;
        }
        wk->bgmLowered = TRUE;
    } else {
        wk->bgmLowered = FALSE;
    }
    work =
        GFL_HeapAllocate(HEAPID_TAIL(wk->heapId), sizeof(BattleViewEffectVMBgmFadeWork), FALSE, "btlv_effvm.c", 7799);
    work->volume = start;
    work->target = end;
    work->wk = wk;
    BattleViewEffectTool_CalculationStep(work->volume, work->target, &work->step, FX32_CONST(frames));
    BattleViewEffect_AddTask(GFL_TCBManagerAddTask(wk->tcbManager, BattleViewEffectVM_BgmFadeTask, work, 0), NULL,
                             BATTLE_VIEW_EFFECT_TASK_SCRIPT);
}

static int BattleViewEffectVM_GetFreeVoiceSlot(BtlvEffvm *wk) {
    int i;

    for (i = 0; i < EFFECT_VM_VOICE_CAPACITY; i++) {
        if (wk->voices[i] == -1) {
            break;
        }
    }
    if (i == EFFECT_VM_VOICE_CAPACITY) {
        i = 0;
    }
    return i;
}

static void BattleViewEffectVM_ResetMultiCellSpriteAll(BtlvEffvm *wk) {
    BattleViewMultiCellSpritePosition i;

    for (i = BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_FIRST; i < BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_TRAINER; i++) {
        if (BattleViewMultiCellSprite_Exists(BattleViewEffect_GetMultiCellSprite(), i) == TRUE) {
            BattleViewMultiCellSprite_ResetPosition(BattleViewEffect_GetMultiCellSprite(), i);
        }
    }
}

static void BattleViewEffectVM_ClearMultiCellSpriteFlagAll(BtlvEffvm *wk) {
    BattleViewMultiCellSpritePosition i;

    for (i = BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_FIRST; i < BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_TRAINER; i++) {
        if (BattleViewMultiCellSprite_Exists(BattleViewEffect_GetMultiCellSprite(), i) == TRUE) {
            BattleViewMultiCellSprite_SetShadowVanish(BattleViewEffect_GetMultiCellSprite(), i, 0);
        }
    }
}

static void BattleViewEffectVM_SeWaitTask(TCB *tcb, void *data) {
    BattleViewEffectVMSeWork *work = data;

    if (--work->wait == 0) {
        BattleViewEffectVM_PlaySENow(work->se, work->player, work->pan, work->pitch, work->volume, work->modDepth,
                                     work->modSpeed);
        BattleViewEffect_EndTask(tcb);
    }
}

static void BattleViewEffectVM_SeWaitTaskRemove(TCB *tcb) {
    BattleViewEffectVMSeWork *work = GFL_TCBGetData(tcb);

    work->wk->seDelayed = FALSE;
}

static void BattleViewEffectVM_SeMoveTask(TCB *tcb, void *data) {
    BattleViewEffectVMSeMoveWork *work = data;
    BOOL done = FALSE;
    int value;

    if (work->delay != 0) {
        work->delay--;
        return;
    }
    if (work->stepWait == 0) {
        work->stepWait = work->stepWaitReset;
        work->value += work->step;
        value = work->value >> FX32_SHIFT;
        if (work->count & 1) {
            if (work->step < 0) {
                if (value < work->start) {
                    value = work->start;
                }
            } else if (value > work->start) {
                value = work->start;
            }
        } else {
            if (work->step < 0) {
                if (value < work->end) {
                    value = work->end;
                }
            } else if (value > work->end) {
                value = work->end;
            }
        }
        work->value = FX32_CONST(value);
        switch (work->param) {
        case EFFECT_VM_SE_PARAM_PITCH:
            GFL_SoundPlayerSetParams(work->player, -1, value, -1);
            break;
        case EFFECT_VM_SE_PARAM_VOLUME:
            NNS_SndPlayerSetVolume(GFL_SoundPlayerGetHandle(work->player), value);
            break;
        case EFFECT_VM_SE_PARAM_PAN:
            GFL_SoundPlayerSetParams(work->player, -1, -1, value);
            break;
        }
        if (work->frames == 0) {
            work->frames = work->framesReset;
            switch (work->type) {
            case EFFECT_VM_SE_MOVE_ONCE:
                done = TRUE;
                break;
            case EFFECT_VM_SE_MOVE_SWING:
                if (--work->count != 0) {
                    work->step *= -1;
                } else {
                    done = TRUE;
                }
                break;
            }
        } else {
            work->frames--;
        }
    } else {
        work->stepWait--;
    }
    if (done == TRUE) {
        BattleViewEffect_EndTask(tcb);
    }
}

static void BattleViewEffectVM_SeMoveTaskRemove(TCB *tcb) {
    BattleViewEffectVMSeMoveWork *work = GFL_TCBGetData(tcb);

    work->wk->seSliding = FALSE;
}

static void BattleViewEffectVM_CryDelayTask(TCB *tcb, void *data) {
    BattleViewEffectVMCryWork *work = data;
    int slot;
    BattleViewEffectVMCryWaitWork *wait;

    if (--work->delay == 0) {
        slot = BattleViewEffectVM_GetFreeVoiceSlot(work->wk);
        work->wk->voices[slot] =
            BattleViewMultiCellSprite_PlayCry(BattleViewEffect_GetMultiCellSprite(), work->pos, work->speed,
                                              work->volume, work->chorusVolume, work->chorusSpeed, work->reverse);
        BattleViewEffectVM_StartBgmFade(work->wk, 0x7f000, 0x6b000, 10);
        if (!work->wk->bgmLowerRequested) {
            wait = GFL_HeapAllocate(HEAPID_TAIL(work->wk->heapId), sizeof(BattleViewEffectVMCryWaitWork), FALSE,
                                    "btlv_effvm.c", 8044);
            wait->wk = work->wk;
            BattleViewEffect_AddTask(
                GFL_TCBManagerAddTask(work->wk->tcbManager, BattleViewEffectVM_CryWaitTask, wait, 0), NULL,
                BATTLE_VIEW_EFFECT_TASK_PERSISTENT);
        }
        BattleViewEffect_EndTask(tcb);
    }
}

static void BattleViewEffectVM_CryDelayTaskRemove(TCB *tcb) {
    BattleViewEffectVMCryWork *work = GFL_TCBGetData(tcb);

    work->wk->cryDelayed = FALSE;
}

static void BattleViewEffectVM_BgmFadeTask(TCB *tcb, void *data) {
    BattleViewEffectVMBgmFadeWork *work = data;
    BOOL done = TRUE;

    BattleViewEffectTool_Step(&work->volume, &work->step, &work->target, &done);
    NetBgmVolume_Set(0xffff, work->volume >> FX32_SHIFT);
    if (done) {
        BattleViewEffect_EndTask(tcb);
    }
}

static void BattleViewEffectVM_WindowTask(TCB *tcb, void *data) {
    BattleViewEffectVMWindowWork *work = data;

    switch (work->state) {
    case EFFECT_VM_WINDOW_INIT:
        G2_SetWnd0InsidePlane((u8)work->windowInOut, FALSE);
        G2_SetWnd1InsidePlane(work->windowInOut & 0xff, FALSE);
        G2_SetWndOutsidePlane((work->windowInOut & 0xff00) >> 8, FALSE);
        GX_SetVisibleWnd(GX_WNDMASK_W0 | GX_WNDMASK_W1);
        G2_SetWnd1Position(0, 0, 0, 0);
        work->state++;
    case EFFECT_VM_WINDOW_MOVE:
        if (work->wait == 0) {
            work->wait = work->waitReload;
            switch (work->dir) {
            case EFFECT_VM_WINDOW_EXPAND_Y:
                work->windowV -= 0x100;
                work->windowV++;
                break;
            case EFFECT_VM_WINDOW_CONTRACT_Y:
                work->windowV += 0x100;
                work->windowV--;
                break;
            case EFFECT_VM_WINDOW_EXPAND_X:
                work->windowH -= 0x100;
                work->windowH++;
                break;
            case EFFECT_VM_WINDOW_CONTRACT_X:
                work->windowH += 0x100;
                work->windowH--;
                break;
            }
            G2_SetWnd0Position(work->windowH >> 8, work->windowV >> 8, work->windowH & 0xff, work->windowV & 0xff);
            if ((u8)work->windowH == EFFECT_VM_WINDOW_RIGHT_MAX) {
                G2_SetWnd1Position(1, work->windowV >> 8, 256, work->windowV & 0xff);
            } else {
                G2_SetWnd1Position(0, 0, 0, 0);
            }
            if (--work->count == 0) {
                BattleViewEffect_EndTask(tcb);
            }
        } else {
            work->wait--;
        }
        break;
    }
}

static void BattleViewEffectVM_WindowTaskRemove(TCB *tcb) {
    BattleViewEffectVMWindowWork *work = GFL_TCBGetData(tcb);

    if (!work->keepWindow) {
        GX_SetVisibleWnd(GX_WNDMASK_NONE);
    }
    work->wk->windowTask = FALSE;
}

static void BattleViewEffectVM_CryWaitTask(TCB *tcb, void *data) {
    BattleViewEffectVMCryWaitWork *work = data;
    int i;

    for (i = 0; i < EFFECT_VM_VOICE_CAPACITY; i++) {
        if (work->wk->voices[i] != -1) {
            if (PokemonVoice_IsPlaying(work->wk->voices[i])) {
                return;
            }
            work->wk->voices[i] = -1;
        }
    }
    BattleViewEffectVM_StartBgmFade(work->wk, 0x6b000, 0x7f000, 10);
    work->wk->bgmLowerRequested = FALSE;
    BattleViewEffect_EndTask(tcb);
}

static void BattleViewEffectVM_SideResetTask(TCB *tcb, void *data) {
    BattleViewEffectVMSideWork *work = data;
    int pos = work->side != 0 ? 1 : 0;
    u32 allMask = work->side != 0 ? 0xaa : 0x55;

    for (; pos <= 7; pos += 2) {
        if (BattleViewEffect_CheckExist(pos)) {
            if (BattleViewMultiCellSprite_IsBusy(BattleViewEffect_GetMultiCellSprite(), pos)) {
                continue;
            }
            if (BattleViewEffect_PositionBit(pos) & work->doneMask) {
                continue;
            }
            BattleViewMultiCellSprite_SetAnimPause(BattleViewEffect_GetMultiCellSprite(), pos,
                                                   BATTLE_VIEW_MULTI_CELL_SPRITE_PAUSE_RESUME);
            BattleViewMultiCellSprite_SetShadowVanish(BattleViewEffect_GetMultiCellSprite(), pos, 0);
            work->doneMask |= BattleViewEffect_PositionBit(pos);
        } else {
            work->doneMask |= BattleViewEffect_PositionBit(pos);
        }
    }
    if (allMask == work->doneMask) {
        BattleViewEffect_EndTask(tcb);
    }
}

static void BattleViewEffectVM_ParticleUploadTask(TCB *tcb, void *data) {
    BattleViewEffectVMParticleVBlankWork *work = data;
    u16 vcount = reg_GX_VCOUNT;

    if (vcount >= 192 && vcount <= 200) {
        Particle_UploadResource(work->particle);
        work->wk->particleLoading = FALSE;
        BattleViewEffect_EndTask(tcb);
    }
}

static void BattleViewEffectVM_PaletteAnimTask(TCB *tcb, void *data) {
    BattleViewEffectVMPaletteAnimWork *work = data;
    NNSG2dPaletteData *palette;
    void *file;
    u16 offset;

    switch (work->state) {
    case EFFECT_VM_PALETTE_ANIM_INIT:
        work->timer = EFFECT_VM_PALETTE_ANIM_INITIAL_TIMER;
        work->state++;
    case EFFECT_VM_PALETTE_ANIM_PLAY:
        if (work->timer < work->durations[work->index] - 2) {
            work->timer++;
            return;
        }
        offset = (work->palettes[work->index] - 8) * 16;
        file = GFL_G2DIOReadNCLR(ARCID_BTLV_EFFVM_PAL_ANIM, work->fileId, &palette, HEAPID_TAIL(work->wk->heapId));
        MIi_CpuCopy16((u16 *)palette->pRawData + offset,
                      PaletteFade_GetUnfadedBuffer(BattleViewEffect_GetPaletteFade(), PALFADE_BUFFER_MAIN_BG) + 0x80,
                      0x20);
        PaletteFade_ApplyPalette(BattleViewEffect_GetPaletteFade(), 8, PALFADE_BUFFER_MAIN_BG);
        GFL_HeapFree(file);
        work->timer = 0;
        if (work->index >= work->count - 1) {
            work->index = 0;
            if (work->loops-- <= 1) {
                BattleViewEffect_EndTask(tcb);
            }
        } else {
            work->index++;
        }
        break;
    }
}

static void BattleViewEffectVM_PaletteAnimTaskRemove(TCB *tcb) {
    BattleViewEffectVMPaletteAnimWork *work = GFL_TCBGetData(tcb);

    work->wk->paletteAnim = FALSE;
    GFL_HeapFree(work);
}

static void BattleViewEffectVM_ScaleAllMultiCellSprite(fx32 scaleX, fx32 scaleY, int frames, int wait, s32 count) {
    BattleViewMultiCellSpritePosition i;
    fx32 scale;
    VecFx32 dest;

    BattleViewMultiCellSprite_SetSideScale(BattleViewEffect_GetMultiCellSprite(), scaleX, scaleY);
    for (i = BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_FIRST; i < BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_TRAINER; i++) {
        if (BattleViewMultiCellSprite_Exists(BattleViewEffect_GetMultiCellSprite(), i)) {
            scale = BattleViewMultiCellSprite_GetDefaultScale(BattleViewEffect_GetMultiCellSprite(), i, 1);
            if (i & 1) {
                scale = FX_Mul(scale, scaleY);
            } else {
                scale = FX_Mul(scale, scaleX);
            }
            dest.x = scale;
            dest.y = scale;
            dest.z = FX32_ONE;
            BattleViewMultiCellSprite_MoveScale(BattleViewEffect_GetMultiCellSprite(), i, BATTLE_VIEW_EFFTOOL_MOVE_STEP,
                                                &dest, frames, wait, count);
        }
    }
}

static BOOL BattleViewEffectVM_IsGaugeKeptEffect(u32 move) {
    int i;

    for (i = 0; i < NELEMS(GAUGE_KEPT_EFFECTS); i++) {
        if (move == GAUGE_KEPT_EFFECTS[i]) {
            return TRUE;
        }
    }
    return FALSE;
}
