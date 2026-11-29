#ifndef POKEBW2_MOVE_EFFECT_MOVE_EFFECT_BATTLE_VIEW_EFFECT_VM_H
#define POKEBW2_MOVE_EFFECT_MOVE_EFFECT_BATTLE_VIEW_EFFECT_VM_H

// Overlay 168's btlv_effvm.c (named by its string), the battle effect VM: it runs the move effect scripts, whose
// commands (swan's MOVE_SCRIPT_COMMAND) drive the camera, the Pokémon, the cell actors, the particles, the screen
// effects and the sounds of each move's animation. BattleViewEffect_QueueCommands is swan's name; the others are ours

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"
#include "system/game/game_vm.h"

// What btlv_effect.c tells BattleViewEffectVM_Start of the effect, 0x10 bytes; BattleViewEffectVMParam_Clear clears it.
// The scripts read the fields as their variables 9 to 15
typedef struct {
    u8 target;      // 0x0  the move's MOVE_TARGET_*
    u8 variant;     // 0x1  which of the script's variants runs, the turn of a two-turn move
    u8 param2;      // 0x2  the effect VM's second script parameter
    u8 shakes;      // 0x3  a thrown ball's, from SC_BALL_THROW
    u32 caught;     // 0x4  the same
    u32 critical;   // 0x8  the same: a critical capture
    u16 itemNumber; // 0xc  the ball the ball effects show
} BattleViewEffectVMParam;

VM *BattleViewEffectVM_Create(TCBManager *tcbManager, HeapID heapId);
BOOL BattleViewEffectVM_Main(VM *vm);
void BattleViewEffectVM_Delete(VM *vm);
void BattleViewEffectVM_Start(VM *vm, u32 attacker, u32 defender, u16 move, BattleViewEffectVMParam *param);
void BattleViewEffectVM_Stop(VM *vm);
void BattleViewEffectVM_Resume(VM *vm);
s32 BattleViewEffectVM_GetScriptKind(VM *vm);
void BattleViewEffectVMParam_Clear(BattleViewEffectVMParam *param);
// PlaySE's arguments; the modulation's depth and speed are capped at 255
void BattleViewEffectVM_PlaySEAt(VM *vm, u32 se, u32 player, u32 pan, int pitch, int volume, int modDepth, int modSpeed,
                                 int wait);
void BattleViewEffectVM_SlideSE(VM *vm, u32 player, u32 type, u32 param, int start, int end, int delay, int frames,
                                int stepWait, int count);
void BattleViewEffectVM_ReleaseVoices(VM *vm);
void BattleViewEffectVM_ClearLastEffect(VM *vm);
// A script command, global in the original: starts the task that opens or closes window 0 step by step
BOOL BattleViewEffect_QueueCommands(VM *vm, void *env);

// Script value domains, matching include/asm/btlv_effvm.inc; storage and script encodings stay unchanged.
enum {
    EFFECT_VM_ATTACKER = 14,
    EFFECT_VM_ATTACKER_PARTNER = 15,
    EFFECT_VM_DEFENDER = 16,
    EFFECT_VM_DEFENDER_PARTNER = 17,
    EFFECT_VM_ALL = 18,
    EFFECT_VM_PLAYER_SIDE = 19,
    EFFECT_VM_ENEMY_SIDE = 20,
    EFFECT_VM_EMIT_ATTACKER = 9,
    EFFECT_VM_EMIT_ATTACKER_MIRRORED = 10,
    EFFECT_VM_EMIT_DEFENDER = 11,
    EFFECT_VM_EMIT_DEFENDER_MIRRORED = 12,
    EFFECT_VM_PAN_LEFT = 0,
    EFFECT_VM_PAN_RIGHT = 1,
    EFFECT_VM_PAN_CENTER = 2,
    EFFECT_VM_WAIT_ALL = 0,
    EFFECT_VM_WAIT_CAMERA = 1,
    EFFECT_VM_WAIT_PARTICLES = 2,
    EFFECT_VM_WAIT_MULTI_CELL_SPRITE = 3,
    EFFECT_VM_WAIT_TRAINER_ANIM = 4,
    EFFECT_VM_WAIT_BG = 5,
    EFFECT_VM_WAIT_STAGE_FADE = 6,
    EFFECT_VM_WAIT_FIELD_FADE = 7,
    EFFECT_VM_WAIT_STAGE_FIELD_FADE = 8,
    EFFECT_VM_WAIT_PALETTE_FADE = 9,
    EFFECT_VM_WAIT_SE = 10,
    EFFECT_VM_WAIT_SE_PLAYER_1 = 11,
    EFFECT_VM_WAIT_SE_PLAYER_2 = 12,
    EFFECT_VM_WAIT_SE_PLAYER_4 = 13,
    EFFECT_VM_WAIT_SE_PLAYER_3 = 14,
    EFFECT_VM_WAIT_SE_PLAYER_0 = 15,
    EFFECT_VM_WAIT_CRY = 16,
    EFFECT_VM_WAIT_WINDOW = 17,
    EFFECT_VM_WAIT_PALETTE_ANIM = 18,
    EFFECT_VM_WAIT_BG_WAVE = 19,
    EFFECT_VM_CMP_EQ = 0,
    EFFECT_VM_CMP_NE = 1,
    EFFECT_VM_CMP_LT = 2,
    EFFECT_VM_CMP_GT = 3,
    EFFECT_VM_CMP_LE = 4,
    EFFECT_VM_CMP_GE = 5,
    EFFECT_VM_VAR_WEIGHT = 0,
    EFFECT_VM_VAR_ATTACKER_WEIGHT = 8,
    EFFECT_VM_VAR_TARGET = 9,
    EFFECT_VM_VAR_VARIANT = 10,
    EFFECT_VM_VAR_PARAM_2 = 11,
    EFFECT_VM_VAR_SHAKES = 12,
    EFFECT_VM_VAR_CAUGHT = 13,
    EFFECT_VM_VAR_CRITICAL = 14,
    EFFECT_VM_VAR_ITEM = 15,
    EFFECT_VM_VAR_VALUE = 16,
    EFFECT_VM_VAR_ATTACKER = 17,
    EFFECT_VM_VAR_ATTACKER_VANISH = 18,
    EFFECT_VM_VAR_ATTACKER_SIDE = 19,
    EFFECT_VM_VAR_RARE = 20,
    EFFECT_VM_VAR_ATTACKER_RARE = 28,
    EFFECT_VM_VAR_NO_BOUNCE = 29,
    EFFECT_VM_VAR_ATTACKER_NO_BOUNCE = 37,
    EFFECT_VM_VAR_IS_MULTI = 38,
    EFFECT_VM_VAR_BATTLE_STYLE = 39,
    EFFECT_VM_VAR_TRAINER_TYPE = 40,
    EFFECT_VM_VAR_MULTI_CELL_SPRITE_SCALED = 53,
    EFFECT_VM_VAR_CAMERA_SAVED = 54,
    EFFECT_VM_VAR_CAMERA_LOCKED = 56,
    EFFECT_VM_VAR_DEFENDER = 57,
    EFFECT_VM_VAR_N_POKEMON = 58,
    EFFECT_VM_VAR_ATTACKER_N_POKEMON = 66,
    EFFECT_VM_VAR_FAMOUS = 67,
    EFFECT_VM_VAR_ATTACKER_FAMOUS = 75,
};

// Additional C variable meanings: per-position stop-cell flags and whether the message-idle view needs restoration.
enum {
    EFFECT_VM_VAR_STOP_CELL_FLAGS = 44,
    EFFECT_VM_VAR_ATTACKER_STOP_CELL_FLAGS = 52,
    EFFECT_VM_VAR_MESSAGE_IDLE_RESTORE = 55,
};

// Emitter endpoint codes: explicit vectors, screen-space attacker, or double-table positions with optional depth
// offsets.
enum {
    EFFECT_VM_EMIT_EXPLICIT = 8,
    EFFECT_VM_EMIT_SCREEN_ATTACKER = 13,
    EFFECT_VM_EMIT_DOUBLE_PLAYER_1 = 14,
    EFFECT_VM_EMIT_DOUBLE_ENEMY_1 = 15,
    EFFECT_VM_EMIT_DOUBLE_PLAYER_2 = 16,
    EFFECT_VM_EMIT_DOUBLE_ENEMY_2 = 17,
    EFFECT_VM_EMIT_DOUBLE_PLAYER_1_OFFSET = 18,
    EFFECT_VM_EMIT_DOUBLE_ENEMY_1_OFFSET = 19,
    EFFECT_VM_EMIT_DOUBLE_PLAYER_2_OFFSET = 20,
    EFFECT_VM_EMIT_DOUBLE_ENEMY_2_OFFSET = 21,
};

// CameraMovePreset selectors; the ALT pairs have the same resolution in this interpreter.
enum {
    EFFECT_VM_CAMERA_SINGLE_PLAYER = 0,
    EFFECT_VM_CAMERA_SINGLE_ENEMY = 1,
    EFFECT_VM_CAMERA_PLAYER_1 = 2,
    EFFECT_VM_CAMERA_ENEMY_1 = 3,
    EFFECT_VM_CAMERA_PLAYER_2 = 4,
    EFFECT_VM_CAMERA_ENEMY_2 = 5,
    EFFECT_VM_CAMERA_PLAYER_3 = 6,
    EFFECT_VM_CAMERA_ENEMY_3 = 7,
    EFFECT_VM_CAMERA_DEFAULT = 8,
    EFFECT_VM_CAMERA_ATTACKER = 9,
    EFFECT_VM_CAMERA_ATTACKER_ALT = 10,
    EFFECT_VM_CAMERA_DEFENDER = 11,
    EFFECT_VM_CAMERA_DEFENDER_ALT = 12,
    EFFECT_VM_CAMERA_SAVED = 13,
    EFFECT_VM_CAMERA_WIDE = 14,
    EFFECT_VM_CAMERA_ATTACKER_SLOT = 15,
    EFFECT_VM_CAMERA_DEFENDER_SLOT = 16,
    EFFECT_VM_CAMERA_DEFAULT_ALT = 17,
    EFFECT_VM_CAMERA_TRIPLE_ENEMY_1 = 18,
    EFFECT_VM_CAMERA_ROTATION_BENCH = 19,
    EFFECT_VM_CAMERA_WIDE_OR_FLAT = 20,
    EFFECT_VM_CAMERA_ATTACKER_SIDE = 21,
};

// Camera commands set a position at once, move to it, or move by an offset.
enum {
    EFFECT_VM_CAMERA_MOVE_SET = 0,
    EFFECT_VM_CAMERA_MOVE_TO = 1,
    EFFECT_VM_CAMERA_MOVE_BY = 2,
};

// Emitter paths: flat/arced movement, progressively delayed arc, flat path starting from the target or local-axis
// waves.
enum {
    EFFECT_VM_EMITTER_STILL = 0,
    EFFECT_VM_EMITTER_FLAT = 1,
    EFFECT_VM_EMITTER_ARC = 2,
    EFFECT_VM_EMITTER_ARC_DELAYED = 3,
    EFFECT_VM_EMITTER_FLAT_FROM_TARGET = 4,
    EFFECT_VM_EMITTER_WAVE_Y = 5,
    EFFECT_VM_EMITTER_WAVE_Z = 6,
};

// Emitter coordinates: world, project both with side-dependent scaling, project both, or project only the start.
enum {
    EFFECT_VM_EMITTER_WORLD = 0,
    EFFECT_VM_EMITTER_PROJECT_MIRROR = 1,
    EFFECT_VM_EMITTER_PROJECT = 2,
    EFFECT_VM_EMITTER_PROJECT_START = 3,
};

// ResetMcss flattens sprites except for the depth mode.
enum {
    EFFECT_VM_MULTI_CELL_SPRITE_CAMERA_FLAT = 0,
    EFFECT_VM_MULTI_CELL_SPRITE_CAMERA_DEPTH = 1,
};

// PlaySE resolves the sequence player automatically; StopSE has its own stop-all selector.
enum {
    EFFECT_VM_SE_PLAYER_AUTO = 5,
    EFFECT_VM_SE_STOP_ALL = 5,
};

// Sound parameter automation runs once or swings between endpoints.
enum {
    EFFECT_VM_SE_MOVE_ONCE = 0,
    EFFECT_VM_SE_MOVE_SWING = 1,
};

// Which sound property SlideSE automates.
enum {
    EFFECT_VM_SE_PARAM_PITCH = 0,
    EFFECT_VM_SE_PARAM_VOLUME = 1,
    EFFECT_VM_SE_PARAM_PAN = 2,
};

// Gauge modes0/1 hide/show; mode2 moves offscreen, other modes restore the gauge offset.
enum {
    EFFECT_VM_GAUGE_HIDE = 0,
    EFFECT_VM_GAUGE_SHOW = 1,
    EFFECT_VM_GAUGE_OFFSCREEN = 2,
};

// Gauge targets use their own side/attacker/defender numbering.
enum {
    EFFECT_VM_GAUGE_PLAYER = 0,
    EFFECT_VM_GAUGE_ENEMY = 1,
    EFFECT_VM_GAUGE_BOTH = 2,
    EFFECT_VM_GAUGE_ATTACKER = 3,
    EFFECT_VM_GAUGE_DEFENDER = 4,
};

// The ball source is a Pokemon position, the used item or the attacker.
enum {
    EFFECT_VM_BALL_SOURCE_ITEM = 8,
    EFFECT_VM_BALL_SOURCE_ATTACKER = 9,
};

// Particle-system slots; FindParticleId returns this count when no slot matches.
#define EFFECT_VM_PARTICLE_CAPACITY 16

// Window directions change its packed top/bottom or left/right bounds.
enum {
    EFFECT_VM_WINDOW_EXPAND_Y = 0,
    EFFECT_VM_WINDOW_CONTRACT_Y = 1,
    EFFECT_VM_WINDOW_EXPAND_X = 2,
    EFFECT_VM_WINDOW_CONTRACT_X = 3,
};

// Orbit center and angle direction (forward increases the angle; reverse decreases it).
enum {
    EFFECT_VM_ORBIT_ATTACKER_FORWARD = 0,
    EFFECT_VM_ORBIT_ATTACKER_REVERSE = 1,
    EFFECT_VM_ORBIT_DEFENDER_FORWARD = 2,
    EFFECT_VM_ORBIT_DEFENDER_REVERSE = 3,
    EFFECT_VM_ORBIT_ORIGIN_FORWARD = 4,
    EFFECT_VM_ORBIT_ORIGIN_REVERSE = 5,
};

// Cry handle slots; the first slot is reused once every slot is busy.
#define EFFECT_VM_VOICE_CAPACITY 6

// CmdMcssSetMode handles this option itself instead of passing it to MULTI_CELL_SPRITE.
enum {
    EFFECT_VM_MULTI_CELL_SPRITE_VANISH_RESTORE_ALL = 5,
};

#endif // POKEBW2_MOVE_EFFECT_MOVE_EFFECT_BATTLE_VIEW_EFFECT_VM_H
