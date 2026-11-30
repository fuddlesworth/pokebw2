// Effect BATTLE_VIEW_EFFECT_IDLE_CAMERA_4 (0x24e): member 29 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant IdleCamera4

IdleCamera4:
    MultiCellSpriteCameraMode 0, 0
    IfVarConst EFFECT_VM_VAR_MULTI_CELL_SPRITE_SCALED, EFFECT_VM_CMP_EQ, FALSE, IdleCamera4_00A8
    SetYield FALSE
    CameraMovePreset 1, 8, 16, 0, 0
    MultiCellSpriteScale EFFECT_VM_ALL, 1, 0x1000, 0x1000, 16, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    WaitFrames 60
    SetVar EFFECT_VM_VAR_MULTI_CELL_SPRITE_SCALED, FALSE

IdleCamera4_00A8:
    MultiCellSpriteCameraMode 0, 0
    CameraMove 1, 0x7b33, 0x7b33, 0x114cd, 0x1000, 0x499a, 0, 45, 0, 35
    Wait EFFECT_VM_WAIT_ALL
    CameraMove 1, 0x7b33, 0x5333, 0x12ccd, 0x1000, 0x219a, 0x1800, 120, 0, 100
    Wait EFFECT_VM_WAIT_ALL
    WaitFrames 100
    CameraMovePreset 1, 13, 50, 0, 40
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
