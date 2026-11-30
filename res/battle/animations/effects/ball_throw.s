// Effect BATTLE_VIEW_EFFECT_BALL_THROW (0x23a): member 9 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant BallThrow

BallThrow:
    Gauge 0, 0
    CameraMovePreset 1, 8, 10, 0, 8
    Wait EFFECT_VM_WAIT_ALL
    ParticleLoad 48
    CameraMovePreset 1, 11, 200, 0, 0
    EmitterMoveFrom 48, 0, 2, 0, -0x2000, 0xa000, EFFECT_VM_EMIT_DEFENDER, 0x2666, 0x23000, 0x5000, 0x1000, 0x1000, 0
    IfVarConst EFFECT_VM_VAR_CRITICAL, EFFECT_VM_CMP_NE, 1, BallThrow_00F2
    PlaySE SEQ_SE_NAGERU2, 1, EFFECT_VM_ATTACKER, 0, 0, 127, 0, 0, 0
    Jump BallThrow_0118

BallThrow_00F2:
    PlaySE SEQ_SE_NAGERU, 1, EFFECT_VM_ATTACKER, 0, 0, 127, 0, 0, 0

BallThrow_0118:
    PanSE 1, 0, EFFECT_VM_ATTACKER, EFFECT_VM_DEFENDER, 0, 35, 0, 0
    WaitFrames 40
    CameraMove 2, -0x44cd, 0x2000, -0x7000, 0x59a, 0, -0x7000, 10, 0, 0
    Wait EFFECT_VM_WAIT_CAMERA
    ParticleLoad 49
    ParticleLoad 29
    EmitterAddAll 29, EFFECT_VM_EMIT_DEFENDER, 8, 0x2666, 0, 4096, 0x800, 0x1000, 0x800, 0x1000
    EmitterAdd 49, 0, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0xe8f, 0x1000
    EmitterAdd 49, 1, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0xe8f, 0x1000
    ParticleDelete 48
    PlaySE SEQ_SE_BOWA2, 1, EFFECT_VM_DEFENDER, 0, 0, 127, 0, 0, 0
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 0, 16, 1, 0x7fff
    MultiCellSpriteSetValue EFFECT_VM_DEFENDER, 1
    Wait EFFECT_VM_WAIT_MULTI_CELL_SPRITE
    MultiCellSpriteMoveXY EFFECT_VM_DEFENDER, 1, 0, 0x2800, 20, 0, 0
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 1, 0, 0, 20, 0, 0
    Wait EFFECT_VM_WAIT_MULTI_CELL_SPRITE
    MultiCellSpriteSetMode EFFECT_VM_DEFENDER, 3
    MultiCellSpriteMoveXY EFFECT_VM_DEFENDER, 1, 0, -0x2800, 0, 0, 0
    ParticleLoad 46
    EmitterAdd 46, 0, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0xe7f, 0x1000
    ParticleDelete 49
    ParticleDelete 29
    WaitFrames 20
    BallAdd 0, EFFECT_VM_DEFENDER, -0x4, 0x2785, 0xb0a, 0xb0a
    CellActorPaletteFade 0, 16, 0, 2, 0x73ff
    Wait EFFECT_VM_WAIT_ALL
    ParticleDelete 46
    IfVarConst EFFECT_VM_VAR_CRITICAL, EFFECT_VM_CMP_NE, 1, BallThrow_03A2
    CellActorMove 0, 3, 0x1, 0, 1, 0, 2
    PlaySE SEQ_SE_SYS_91, 5, EFFECT_VM_DEFENDER, 0, 0, 127, 0, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    WaitFrames 16

BallThrow_03A2:
    WaitFrames 1
    CellActorMove 0, 1, 0, 0x28, 12, 0, 0
    CellActorSetAnim 0, 4
    WaitFrames 1
    SetYield FALSE
    BallAdd 1, EFFECT_VM_DEFENDER, 0, 0x2b8, 0x666, 0x333
    CellActorPaletteFade 1, 16, 16, 0, 0x2529
    CellActorScale 1, 0, 0xb33, 0x4cd, 0, 0, 0
    WaitFrames 4
    Wait EFFECT_VM_WAIT_ALL
    PlaySE SEQ_SE_KON, 5, EFFECT_VM_DEFENDER, 0, 0, 127, 0, 0, 0
    CellActorMove 0, 1, 0, -0x8, 4, 0, 0
    WaitFrames 4
    CellActorMove 0, 1, 0, -0x2, 3, 0, 0
    WaitFrames 3
    CellActorMove 0, 1, 0, 0x2, 3, 0, 0
    WaitFrames 3
    CellActorMove 0, 1, 0, 0x8, 4, 0, 0
    WaitFrames 2
    PlaySE SEQ_SE_KON, 5, EFFECT_VM_DEFENDER, 0, 0, 96, 0, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    CellActorMove 0, 1, 0, -0x3, 1, 0, 0
    WaitFrames 1
    CellActorMove 0, 1, 0, -0x1, 1, 0, 0
    WaitFrames 1
    CellActorMove 0, 1, 0, 0x1, 1, 0, 0
    WaitFrames 1
    CellActorMove 0, 1, 0, 0x3, 1, 0, 0
    WaitFrames 1
    PlaySE SEQ_SE_KON, 5, EFFECT_VM_DEFENDER, 0, 0, 64, 0, 0, 0
    WaitFrames 40
    Wait EFFECT_VM_WAIT_ALL
    IfVarConst EFFECT_VM_VAR_CRITICAL, EFFECT_VM_CMP_EQ, 1, BallThrow_0688
    IfVarConst EFFECT_VM_VAR_SHAKES, EFFECT_VM_CMP_EQ, 0, BallThrow_0766
    CellActorSetAnim 0, 1
    PlaySE SEQ_SE_BOWA1, 5, EFFECT_VM_DEFENDER, 0, 0, 127, 0, 0, 0
    WaitFrames 65
    Wait EFFECT_VM_WAIT_ALL
    IfVarConst EFFECT_VM_VAR_SHAKES, EFFECT_VM_CMP_EQ, 1, BallThrow_0766
    CellActorSetAnim 0, 2
    PlaySE SEQ_SE_BOWA1, 5, EFFECT_VM_DEFENDER, 0, 0, 127, 0, 0, 0
    WaitFrames 70
    Wait EFFECT_VM_WAIT_ALL

BallThrow_0688:
    CellActorSetAnim 0, 3
    PlaySE SEQ_SE_BOWA1, 5, EFFECT_VM_DEFENDER, 0, 0, 127, 0, 0, 0
    WaitFrames 75
    Wait EFFECT_VM_WAIT_ALL
    IfVarConst EFFECT_VM_VAR_CAUGHT, EFFECT_VM_CMP_EQ, 0, BallThrow_0766
    PlaySE SEQ_SE_GETTING, 5, EFFECT_VM_DEFENDER, 0, 0, 127, 0, 0, 0
    CellActorPaletteFade 0, 0, 8, -2, 0
    ParticleLoad 28
    EmitterAddOrtho 28, 0, EFFECT_VM_EMIT_DEFENDER, 8, 0, -0x800, 0, 0x800, 0xccd, 0x1000, 0xb33
    Wait EFFECT_VM_WAIT_ALL
    WaitExternal
    CameraMovePreset 1, 8, 40, 0, 0
    End

BallThrow_0766:
    ParticleLoad 49
    EmitterAdd 49, 1, EFFECT_VM_EMIT_DEFENDER, 8, 0, 0, 0, 0x1000, 0x400, 0x1000, 0x1000
    WaitFrames 21
    CellActorDelete 0
    CellActorDelete 1
    ParticleLoad 3
    EmitterAddAll 3, EFFECT_VM_EMIT_DEFENDER, 8, 0x1000, 0, 4096, 0xc00, 0xccd, 0xc00, 0x1000
    PlaySE SEQ_SE_BOWA2, 5, EFFECT_VM_DEFENDER, 0, 0, 127, 0, 0, 0
    MultiCellSpriteSetMode EFFECT_VM_DEFENDER, 4
    PlayCry EFFECT_VM_DEFENDER, 0, 0, 0, 0, 0, 0
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 1, 0x1000, 0x1000, 20, 0, 0
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 16, 0, 1, 0x7fff
    MultiCellSpriteSetValue EFFECT_VM_DEFENDER, 0
    Gauge 1, 0
    Wait EFFECT_VM_WAIT_PARTICLES
    CameraMovePreset 1, 8, 20, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    Wait EFFECT_VM_WAIT_CRY
    End
