// Effect BATTLE_VIEW_EFFECT_SCENE_OFF_MULTI_HIT_CAMERA (0x27e): member 77 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant SceneOffMultiHitCamera

SceneOffMultiHitCamera:
    CameraMovePreset 1, 11, 16, 0, 8
    Wait EFFECT_VM_WAIT_ALL
    SetVar EFFECT_VM_VAR_CAMERA_LOCKED, TRUE
    End
