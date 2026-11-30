// Effect BATTLE_VIEW_EFFECT_TRAINER_SLIDE_OUT (0x271): member 64 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant TrainerSlideOut

TrainerSlideOut:
    CameraMovePreset 1, 8, 16, 0, 0
    MultiCellSpriteCameraMode 0, 0
    MultiCellSpriteMoveXY 9, 1, -0x2000, 0, 16, 0, 0
    MultiCellSpriteAlpha 9, 1, 8, 16, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    DeleteMultiCellSprite 9
    End
    .balign 4
