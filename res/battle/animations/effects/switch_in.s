// Effect BATTLE_VIEW_EFFECT_SWITCH_IN (0x26d): member 60 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant SwitchIn

SwitchIn:
    SetYield FALSE
    MultiCellSpriteReset TRUE
    SetValue 3
    MultiCellSpriteSetMode EFFECT_VM_ATTACKER, 3
    CameraMovePreset 1, 15, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    IfVarConst EFFECT_VM_VAR_ATTACKER_SIDE, EFFECT_VM_CMP_EQ, 0, SwitchIn_073E
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 0, 0, 0, 0, 0, 0
    IfVarConst EFFECT_VM_VAR_ATTACKER_NO_BOUNCE, EFFECT_VM_CMP_EQ, TRUE, SwitchIn_00F2
    MultiCellSpriteMoveXY EFFECT_VM_ATTACKER, 1, 0, 0x4000, 1, 0, 0
    IfVarConst EFFECT_VM_VAR_ATTACKER_STOP_CELL_FLAGS, EFFECT_VM_CMP_EQ, 1, SwitchIn_00F2
    SetValue 0

SwitchIn_00F2:
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, TRUE
    MultiCellSpriteSetValue EFFECT_VM_ATTACKER, 1
    SetYield TRUE
    ParticleLoad 325
    PlaySE SEQ_SE_NAGERU, 1, EFFECT_VM_ATTACKER, 0, 0, 127, 0, 0, 0
    SetYield FALSE
    SetBallSource 9
    ParticleLoad 48
    EmitterAddOrtho 48, 0, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0x4000, 0, 0x800, 0x1000, 0x800, 0x1000
    WaitFrames 25
    SetBallSource 9
    ParticleDelete 48
    SetYield FALSE
    PlaySE SEQ_SE_BOWA2, 5, EFFECT_VM_ATTACKER, 0, 0, 127, 0, 0, 0
    SetBallSource 9
    ParticleLoad 3
    EmitterAddAll 3, EFFECT_VM_EMIT_ATTACKER, 8, 0x4000, 0, 4096, 0x800, 0x1000, 0x800, 0x1000
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 16, 16, 0, 0x7fff
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 1, 0x1333, 0x1333, 32, 0, 0
    MultiCellSpriteSetMode EFFECT_VM_ATTACKER, 4
    PlayCry EFFECT_VM_ATTACKER, 0x80000000, 0, 0, 0, 0, 0
    Wait EFFECT_VM_WAIT_MULTI_CELL_SPRITE
    SetYield FALSE
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 16, 0, 1, 0x7fff
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 1, 0x1000, 0x1000, 16, 0, 0
    IfVarConst EFFECT_VM_VAR_ATTACKER_NO_BOUNCE, EFFECT_VM_CMP_EQ, TRUE, SwitchIn_02B8
    MultiCellSpriteMoveXY EFFECT_VM_ATTACKER, 1, 0, -0x1000, 16, 0, 0

SwitchIn_02B8:
    Wait EFFECT_VM_WAIT_ALL
    IfVarConst EFFECT_VM_VAR_ATTACKER_NO_BOUNCE, EFFECT_VM_CMP_EQ, TRUE, SwitchIn_0676
    SetYield FALSE
    MultiCellSpriteMoveXY EFFECT_VM_ATTACKER, 1, 0, -0x3000, 10, 0, 0
    IfVarConst EFFECT_VM_VAR_ATTACKER_STOP_CELL_FLAGS, EFFECT_VM_CMP_EQ, 1, SwitchIn_0376
    IfVarConst EFFECT_VM_VAR_ATTACKER_WEIGHT, EFFECT_VM_CMP_LT, 1500, SwitchIn_034C
    EmitterAdd 325, 2, EFFECT_VM_EMIT_ATTACKER, 8, 0x1000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    SetValue 2

SwitchIn_034C:
    IfVarConst EFFECT_VM_VAR_ATTACKER_WEIGHT, EFFECT_VM_CMP_LT, 500, SwitchIn_0376
    IfVarConst EFFECT_VM_VAR_VALUE, EFFECT_VM_CMP_NE, 0, SwitchIn_0376
    SetValue 1

SwitchIn_0376:
    Wait EFFECT_VM_WAIT_MULTI_CELL_SPRITE
    SetYield FALSE
    IfVarConst EFFECT_VM_VAR_ATTACKER_STOP_CELL_FLAGS, EFFECT_VM_CMP_NE, 1, SwitchIn_03AE
    MultiCellSpriteShake EFFECT_VM_ATTACKER, 1, 0x7fff800, 0xffff000, 0x800, 24

SwitchIn_03AE:
    IfVarConst EFFECT_VM_VAR_VALUE, EFFECT_VM_CMP_NE, 2, SwitchIn_03E6
    PlaySE SEQ_SE_TOUJOU_LARGE, 5, EFFECT_VM_ATTACKER, 0, 0, 127, 0, 0, 0

SwitchIn_03E6:
    IfVarConst EFFECT_VM_VAR_VALUE, EFFECT_VM_CMP_NE, 1, SwitchIn_041E
    PlaySE SEQ_SE_TOUJOU_MID, 5, EFFECT_VM_ATTACKER, 0, 0, 127, 0, 0, 0

SwitchIn_041E:
    IfVarConst EFFECT_VM_VAR_VALUE, EFFECT_VM_CMP_NE, 0, SwitchIn_0456
    PlaySE SEQ_SE_TOUJOU_SMALL, 5, EFFECT_VM_ATTACKER, 0, 0, 127, 0, 0, 0

SwitchIn_0456:
    MultiCellSpriteCameraMode 0, 0
    IfVarConst EFFECT_VM_VAR_VALUE, EFFECT_VM_CMP_NE, 2, SwitchIn_0532
    CameraMove 2, 0, 0x1000, 0, 0, 0x1000, 0, 2, 0, 0
    Wait EFFECT_VM_WAIT_CAMERA
    CameraMove 2, 0, -0x1000, 0, 0, -0x1000, 0, 2, 0, 0
    Wait EFFECT_VM_WAIT_CAMERA
    CameraMove 2, 0, 0x1000, 0, 0, 0x1000, 0, 2, 0, 0
    Wait EFFECT_VM_WAIT_CAMERA
    CameraMove 2, 0, -0x1000, 0, 0, -0x1000, 0, 2, 0, 0
    Wait EFFECT_VM_WAIT_CAMERA

SwitchIn_0532:
    IfVarConst EFFECT_VM_VAR_VALUE, EFFECT_VM_CMP_NE, 1, SwitchIn_0604
    CameraMove 2, 0, 0x800, 0, 0, 0x800, 0, 2, 0, 0
    Wait EFFECT_VM_WAIT_CAMERA
    CameraMove 2, 0, -0x800, 0, 0, -0x800, 0, 2, 0, 0
    Wait EFFECT_VM_WAIT_CAMERA
    CameraMove 2, 0, 0x800, 0, 0, 0x800, 0, 2, 0, 0
    Wait EFFECT_VM_WAIT_CAMERA
    CameraMove 2, 0, -0x800, 0, 0, -0x800, 0, 2, 0, 0
    Wait EFFECT_VM_WAIT_CAMERA

SwitchIn_0604:
    IfVarConst EFFECT_VM_VAR_VALUE, EFFECT_VM_CMP_NE, 0, SwitchIn_0676
    CameraMove 2, 0, 0x400, 0, 0, 0x400, 0, 2, 0, 0
    Wait EFFECT_VM_WAIT_CAMERA
    CameraMove 2, 0, -0x400, 0, 0, -0x400, 0, 2, 0, 0
    Wait EFFECT_VM_WAIT_CAMERA

SwitchIn_0676:
    Wait EFFECT_VM_WAIT_CRY
    SetYield FALSE
    IfVarConst EFFECT_VM_VAR_ATTACKER_FAMOUS, EFFECT_VM_CMP_EQ, FALSE, SwitchIn_06A8
    Call BATTLE_VIEW_EFFECT_POKESTAR_FAME_SPARKLE, EFFECT_VM_ATTACKER, EFFECT_VM_DEFENDER
    Jump SwitchIn_06E8

SwitchIn_06A8:
    IfVarConst EFFECT_VM_VAR_ATTACKER_RARE, EFFECT_VM_CMP_EQ, FALSE, SwitchIn_06C8
    Call BATTLE_VIEW_EFFECT_SHINY_SPARKLE, EFFECT_VM_ATTACKER, EFFECT_VM_DEFENDER

SwitchIn_06C8:
    IfVarConst EFFECT_VM_VAR_ATTACKER_N_POKEMON, EFFECT_VM_CMP_EQ, FALSE, SwitchIn_06E8
    Call BATTLE_VIEW_EFFECT_N_POKEMON_SPARKLE, EFFECT_VM_ATTACKER, EFFECT_VM_DEFENDER

SwitchIn_06E8:
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, FALSE
    MultiCellSpriteSetValue EFFECT_VM_ATTACKER, 0
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 17, 24, 0, 0
    MultiCellSpriteMoveXY EFFECT_VM_ATTACKER, 5, 0, 0, 0, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    End

SwitchIn_073E:
    SetValue 3
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 0, 0, 0, 0, 0, 0
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, TRUE
    MultiCellSpriteSetValue EFFECT_VM_ATTACKER, 1
    IfVarConst EFFECT_VM_VAR_ATTACKER_NO_BOUNCE, EFFECT_VM_CMP_EQ, TRUE, SwitchIn_07BE
    MultiCellSpriteMoveXY EFFECT_VM_ATTACKER, 1, 0, 0x4000, 1, 0, 0
    IfVarConst EFFECT_VM_VAR_ATTACKER_STOP_CELL_FLAGS, EFFECT_VM_CMP_EQ, 1, SwitchIn_07BE
    SetValue 0

SwitchIn_07BE:
    SetYield TRUE
    ParticleLoad 325
    PlaySE SEQ_SE_NAGERU, 5, EFFECT_VM_ATTACKER, 0, 0, 127, 0, 0, 0
    SetYield FALSE
    SetBallSource 9
    ParticleLoad 48
    IfVarConst EFFECT_VM_VAR_BATTLE_STYLE, EFFECT_VM_CMP_EQ, 0, SwitchIn_095E
    IfVarConst EFFECT_VM_VAR_BATTLE_STYLE, EFFECT_VM_CMP_EQ, 3, SwitchIn_095E
    IfVarConst EFFECT_VM_VAR_BATTLE_STYLE, EFFECT_VM_CMP_EQ, 2, SwitchIn_08C2
    IfVarConst EFFECT_VM_VAR_ATTACKER, EFFECT_VM_CMP_EQ, 4, SwitchIn_0886
    EmitterMoveFromOrtho 48, 0, 3, -0x5000, 0x1e66, 0xc000, EFFECT_VM_EMIT_ATTACKER, 0, 0x23000, 0x5000, 0x1000, 0x1000, 0x1000
    Jump SwitchIn_0994

SwitchIn_0886:
    EmitterMoveFromOrtho 48, 0, 3, -0x2800, 0x1e66, 0xc000, EFFECT_VM_EMIT_ATTACKER, 0, 0x23000, 0x5000, 0x1000, 0x1000, 0x1000
    Jump SwitchIn_0994

SwitchIn_08C2:
    IfVarConst EFFECT_VM_VAR_ATTACKER, EFFECT_VM_CMP_EQ, 4, SwitchIn_095E
    IfVarConst EFFECT_VM_VAR_ATTACKER, EFFECT_VM_CMP_EQ, 6, SwitchIn_0922
    EmitterMoveFromOrtho 48, 0, 3, -0x7400, 0x1e66, 0xc000, EFFECT_VM_EMIT_ATTACKER, 0, 0x23000, 0x5000, 0x1000, 0x1000, 0x1000
    Jump SwitchIn_0994

SwitchIn_0922:
    EmitterMoveFromOrtho 48, 0, 3, 0, 0x1e66, 0xc000, EFFECT_VM_EMIT_ATTACKER, 0, 0x23000, 0x5000, 0x1000, 0x1000, 0x1000
    Jump SwitchIn_0994

SwitchIn_095E:
    EmitterMoveFromOrtho 48, 0, 3, -0x2800, 0x1e66, 0xc000, EFFECT_VM_EMIT_ATTACKER, 0x1000, 0x23000, 0x5000, 0x1000, 0x1000, 0x1000

SwitchIn_0994:
    SetYield TRUE
    WaitFrames 60
    SetBallSource 9
    ParticleDelete 48
    SetYield FALSE
    PlaySE SEQ_SE_BOWA2, 5, EFFECT_VM_ATTACKER, 0, 0, 127, 0, 0, 0
    SetBallSource 9
    ParticleLoad 3
    EmitterAddAll 3, EFFECT_VM_EMIT_ATTACKER, 8, 0x4000, 0, 4096, 0x1000, 0x1000, 0x1000, 0x1000
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 16, 16, 0, 0x7fff
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 1, 0x1333, 0x1333, 32, 0, 0
    MultiCellSpriteSetMode EFFECT_VM_ATTACKER, 4
    PlayCry EFFECT_VM_ATTACKER, 0x80000000, 0, 0, 0, 0, 0
    Wait EFFECT_VM_WAIT_MULTI_CELL_SPRITE
    SetYield FALSE
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 16, 0, 1, 0x7fff
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 1, 0x1000, 0x1000, 16, 0, 0
    IfVarConst EFFECT_VM_VAR_ATTACKER_NO_BOUNCE, EFFECT_VM_CMP_EQ, TRUE, SwitchIn_0ADA
    MultiCellSpriteMoveXY EFFECT_VM_ATTACKER, 1, 0, -0x1000, 16, 0, 0

SwitchIn_0ADA:
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    IfVarConst EFFECT_VM_VAR_ATTACKER_NO_BOUNCE, EFFECT_VM_CMP_EQ, TRUE, SwitchIn_0B98
    MultiCellSpriteMoveXY EFFECT_VM_ATTACKER, 1, 0, -0x3000, 10, 0, 0
    IfVarConst EFFECT_VM_VAR_ATTACKER_STOP_CELL_FLAGS, EFFECT_VM_CMP_EQ, 1, SwitchIn_0B98
    IfVarConst EFFECT_VM_VAR_ATTACKER_WEIGHT, EFFECT_VM_CMP_LT, 1500, SwitchIn_0B6E
    EmitterAdd 325, 2, EFFECT_VM_EMIT_ATTACKER, 8, 0x1000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    SetValue 2

SwitchIn_0B6E:
    IfVarConst EFFECT_VM_VAR_ATTACKER_WEIGHT, EFFECT_VM_CMP_LT, 500, SwitchIn_0B98
    IfVarConst EFFECT_VM_VAR_VALUE, EFFECT_VM_CMP_EQ, 2, SwitchIn_0B98
    SetValue 1

SwitchIn_0B98:
    Jump SwitchIn_0376
    .balign 4
