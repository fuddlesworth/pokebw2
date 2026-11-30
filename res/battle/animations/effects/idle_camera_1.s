// Effect BATTLE_VIEW_EFFECT_IDLE_CAMERA_1 (0x235): member 4 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant IdleCamera1

IdleCamera1:
    MultiCellSpriteCameraMode 0, 0
    IfVarConst EFFECT_VM_VAR_MULTI_CELL_SPRITE_SCALED, EFFECT_VM_CMP_EQ, FALSE, IdleCamera1_00A8
    SetYield FALSE
    CameraMovePreset 1, 8, 16, 0, 0
    MultiCellSpriteScale EFFECT_VM_ALL, 1, 0x1000, 0x1000, 16, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    WaitFrames 60
    SetVar EFFECT_VM_VAR_MULTI_CELL_SPRITE_SCALED, FALSE

IdleCamera1_00A8:
    MultiCellSpriteCameraMode 0, 0
    CameraMove 1, 0xab33, 0x6b33, 0x114cd, 0x4000, 0x299a, 0, 90, 0, 82
    Wait EFFECT_VM_WAIT_ALL
    CameraMove 1, 0xb33, 0x5b33, 0x144cd, -0x1000, 0x199a, 0x3000, 500, 0, 480
    Wait EFFECT_VM_WAIT_ALL
    CameraMove 1, 0xb33, 0x5b33, 0x14800, -0x1000, 0x199a, 0x3333, 30, 0, 20
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 13, 50, 0, 40
    Wait EFFECT_VM_WAIT_ALL
    End
