// Effect BATTLE_VIEW_EFFECT_ROTATION_ZOOM_FRONT (0x245): member 20 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant RotationZoomFront

RotationZoomFront:
    MultiCellSpriteCameraMode 0, 0
    SetYield FALSE
    SetVar EFFECT_VM_VAR_MULTI_CELL_SPRITE_SCALED, TRUE
    CameraMove 1, 0x8b33, 0x7b33, 0x1b4cd, 0x2000, 0x399a, 0xa000, 16, 0, 0
    MultiCellSpriteScale EFFECT_VM_ALL, 1, 0xc00, 0xc00, 16, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
