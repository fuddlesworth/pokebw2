// Effect BATTLE_VIEW_EFFECT_SPRITE_CHANGE_ZOOM_IN (0x253): member 34 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant SpriteChangeZoomIn

SpriteChangeZoomIn:
    SetYield FALSE
    CameraMovePreset 1, 15, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    End
