// Effect BATTLE_VIEW_EFFECT_IDLE_CAMERA_2 (0x24c): member 27 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 2
    ScriptVariant IdleCamera2
    ScriptVariant IdleCamera2_Variant1

IdleCamera2:
    MultiCellSpriteCameraMode 0, 0
    IfVarConst EFFECT_VM_VAR_MULTI_CELL_SPRITE_SCALED, EFFECT_VM_CMP_EQ, FALSE, IdleCamera2_00E0
    SetYield FALSE
    CameraMovePreset 1, 8, 16, 0, 0
    MultiCellSpriteScale EFFECT_VM_ALL, 1, 0x1000, 0x1000, 16, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    WaitFrames 60
    SetVar EFFECT_VM_VAR_MULTI_CELL_SPRITE_SCALED, FALSE

IdleCamera2_00E0:
    MultiCellSpriteCameraMode 0, 0
    CameraMove 1, 0x8b33, 0x6b33, 0x114cd, 0x4000, 0x299a, 0, 40, 0, 30
    WaitFrames 65
    Wait EFFECT_VM_WAIT_ALL
    CameraMove 1, 0xb33, 0x5b33, 0x114cd, -0x4000, 0x199a, 0, 450, 0, 430
    WaitFrames 480
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 13, 50, 0, 40
    Wait EFFECT_VM_WAIT_ALL
    End

IdleCamera2_Variant1:
    CameraMove 2, 0x2000, 0, 0, 0x4000, 0, 0, 40, 0, 30
    WaitFrames 60
    Wait EFFECT_VM_WAIT_ALL
    CameraMove 2, -0x8000, -0x1000, 0, -0x8000, -0x1000, 0, 320, 0, 290
    WaitFrames 60
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
