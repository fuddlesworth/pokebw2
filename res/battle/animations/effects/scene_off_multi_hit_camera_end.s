// Effect BATTLE_VIEW_EFFECT_SCENE_OFF_MULTI_HIT_CAMERA_END (0x291): member 96 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant SceneOffMultiHitCameraEnd

SceneOffMultiHitCameraEnd:
    ChangeScript BATTLE_VIEW_EFFECT_CAMERA_RESET
    .balign 4
