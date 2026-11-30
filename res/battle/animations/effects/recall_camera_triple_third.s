// Effect BATTLE_VIEW_EFFECT_RECALL_CAMERA_TRIPLE_THIRD (0x28a): member 89 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant RecallCameraTripleThird

RecallCameraTripleThird:
    SetYield FALSE
    CameraMove 1, 0x9b33, 0x6b33, 0x1019a, 0x3000, 0x299a, -0x1333, 20, 0, 18
    MultiCellSpriteCameraMode 0, 0
    Wait EFFECT_VM_WAIT_ALL
    Return
    .balign 4
