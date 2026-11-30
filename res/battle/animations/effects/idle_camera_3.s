// Effect BATTLE_VIEW_EFFECT_IDLE_CAMERA_3 (0x24d): member 28 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 2
    ScriptVariant IdleCamera3
    ScriptVariant IdleCamera3_Variant1

IdleCamera3:
    MultiCellSpriteCameraMode 0, 0
    IfVarConst EFFECT_VM_VAR_MULTI_CELL_SPRITE_SCALED, EFFECT_VM_CMP_EQ, FALSE, IdleCamera3_00E0
    SetYield FALSE
    CameraMovePreset 1, 8, 16, 0, 0
    MultiCellSpriteScale EFFECT_VM_ALL, 1, 0x1000, 0x1000, 16, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    WaitFrames 100
    SetVar EFFECT_VM_VAR_MULTI_CELL_SPRITE_SCALED, FALSE

IdleCamera3_00E0:
    MultiCellSpriteCameraMode 0, 0
    CameraMove 1, 0x1b33, 0x5333, 0x114cd, -0x5000, 0x119a, 0, 100, 0, 90
    Wait EFFECT_VM_WAIT_ALL
    CameraMove 1, 0x8b33, 0x4333, 0x114cd, 0x2000, 0x19a, 0, 400, 0, 380
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 13, 50, 0, 40
    Wait EFFECT_VM_WAIT_ALL
    End

IdleCamera3_Variant1:
    CameraMove 2, -0x5000, -0x1800, 0, -0x5000, -0x1800, 0, 100, 0, 90
    WaitFrames 60
    Wait EFFECT_VM_WAIT_ALL
    CameraMove 2, 0x7000, -0x1000, 0, 0x7000, -0x1000, 0, 400, 0, 380
    WaitFrames 60
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
