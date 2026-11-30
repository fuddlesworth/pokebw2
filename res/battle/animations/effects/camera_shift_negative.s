// Effect BATTLE_VIEW_EFFECT_CAMERA_SHIFT_NEGATIVE (0x249): member 24 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant CameraShiftNegative

CameraShiftNegative:
    CameraMove 2, -0x2000, 0, 0, -0x2000, 0, 0, 10, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
