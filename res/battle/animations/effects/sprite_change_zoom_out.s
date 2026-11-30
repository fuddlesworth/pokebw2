// Effect BATTLE_VIEW_EFFECT_SPRITE_CHANGE_ZOOM_OUT (0x254): member 35 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant SpriteChangeZoomOut

SpriteChangeZoomOut:
    SetYield FALSE
    CameraMovePreset 1, 17, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    End
