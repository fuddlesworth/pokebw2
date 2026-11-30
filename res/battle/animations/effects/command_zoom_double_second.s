// Effect BATTLE_VIEW_EFFECT_COMMAND_ZOOM_DOUBLE_SECOND (0x241): member 16 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant CommandZoomDoubleSecond

CommandZoomDoubleSecond:
    SetYield FALSE
    CameraMove 1, 0x7b33, 0x5333, 0x114cd, 0x1000, 0x119a, 0, 7, 0, 0
    MultiCellSpriteScale EFFECT_VM_ALL, 1, 0x1000, 0x1000, 7, 0, 0
    MultiCellSpriteCameraMode 0, 0
    Wait EFFECT_VM_WAIT_ALL
    CameraSave
    End
    .balign 4
