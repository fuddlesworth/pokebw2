// Effect BATTLE_VIEW_EFFECT_CAMERA_RESET (0x236): member 5 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant CameraReset

CameraReset:
    SetYield FALSE
    SetVar EFFECT_VM_VAR_CAMERA_LOCKED, FALSE
    CameraMovePreset 1, 8, 16, 0, 0
    MultiCellSpriteScale EFFECT_VM_ALL, 1, 0x1000, 0x1000, 16, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    Gauge 1, 2
    SetVar EFFECT_VM_VAR_CAMERA_SAVED, FALSE
    End
