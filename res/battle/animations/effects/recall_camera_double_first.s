// Effect BATTLE_VIEW_EFFECT_RECALL_CAMERA_DOUBLE_FIRST (0x288): member 87 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant RecallCameraDoubleFirst

RecallCameraDoubleFirst:
    SetYield FALSE
    CameraMove 1, 0x3b33, 0x6b33, 0x12800, -0x3000, 0x299a, 0x1333, 20, 0, 18
    MultiCellSpriteCameraMode 0, 0
    Wait EFFECT_VM_WAIT_ALL
    Return
    .balign 4
