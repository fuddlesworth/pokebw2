// Effect BATTLE_VIEW_EFFECT_IDLE_CAMERA_5 (0x24f): member 30 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant IdleCamera5

IdleCamera5:
    MultiCellSpriteCameraMode 0, 0
    IfVarConst EFFECT_VM_VAR_MULTI_CELL_SPRITE_SCALED, EFFECT_VM_CMP_EQ, FALSE, IdleCamera5_00A8
    SetYield FALSE
    CameraMovePreset 1, 8, 16, 0, 0
    MultiCellSpriteScale EFFECT_VM_ALL, 1, 0x1000, 0x1000, 16, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    WaitFrames 60
    SetVar EFFECT_VM_VAR_MULTI_CELL_SPRITE_SCALED, FALSE

IdleCamera5_00A8:
    MultiCellSpriteCameraMode 0, 0
    CameraMove 1, 0x4b33, 0x4333, 0x134cd, -0x2000, 0x19a, 0x2000, 30, 0, 20
    Wait EFFECT_VM_WAIT_ALL
    CameraMove 1, 0xab33, 0x8333, 0x134cd, 0x4000, 0x419a, 0x2000, 80, 0, 70
    Wait EFFECT_VM_WAIT_ALL
    CameraMove 1, 0xbb33, 0x9333, 0x134cd, 0x5000, 0x519a, 0x2000, 150, 0, 140
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 13, 50, 0, 40
    Wait EFFECT_VM_WAIT_ALL
    End
