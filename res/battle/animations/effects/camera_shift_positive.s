// Effect BATTLE_VIEW_EFFECT_CAMERA_SHIFT_POSITIVE (0x248): member 23 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant CameraShiftPositive

CameraShiftPositive:
    CameraMove 2, 0x4000, 0, 0, 0x4000, 0, 0, 10, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
