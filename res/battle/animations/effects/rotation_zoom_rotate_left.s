// Effect BATTLE_VIEW_EFFECT_ROTATION_ZOOM_ROTATE_LEFT (0x247): member 22 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant RotationZoomRotateLeft

RotationZoomRotateLeft:
    MultiCellSpriteCameraMode 0, 0
    SetYield FALSE
    CameraMove 1, 0xab33, 0x7b33, 0x1b4cd, 0x4000, 0x399a, 0xa000, 16, 0, 0
    MultiCellSpriteScale EFFECT_VM_ALL, 1, 0xc00, 0xc00, 16, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    End
