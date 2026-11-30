// Effect BATTLE_VIEW_EFFECT_MOVE_SELECT_ZOOM_OUT (0x244): member 19 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant MoveSelectZoomOut

MoveSelectZoomOut:
    SetYield FALSE
    CameraMove 1, 0x8b33, 0x7b33, 0x17ccd, 0x2000, 0x399a, 0x6800, 16, 0, 0
    MultiCellSpriteCameraMode 0, 0
    MultiCellSpriteScale EFFECT_VM_PLAYER_SIDE, 1, 0xa66, 0xa66, 16, 0, 0
    MultiCellSpriteScale EFFECT_VM_ENEMY_SIDE, 1, 0xb9a, 0xb9a, 16, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    SetVar EFFECT_VM_VAR_MULTI_CELL_SPRITE_SCALED, TRUE
    SetVar EFFECT_VM_VAR_CAMERA_SAVED, FALSE
    End
    .balign 4
