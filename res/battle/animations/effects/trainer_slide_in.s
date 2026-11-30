// Effect BATTLE_VIEW_EFFECT_TRAINER_SLIDE_IN (0x270): member 63 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant TrainerSlideIn

TrainerSlideIn:
    SetYield FALSE
    MultiCellSpritePlayAnim 9, 2
    IfVarConst EFFECT_VM_VAR_BATTLE_STYLE, EFFECT_VM_CMP_NE, 0, TrainerSlideIn_0086
    TrainerMove 9, 0, 0xbcd, 0x666, -0x9000, 0, 0, 0
    Jump TrainerSlideIn_00A8

TrainerSlideIn_0086:
    TrainerMove 9, 0, 0xbcd, 0x666, -0x9000, 0, 0, 0

TrainerSlideIn_00A8:
    TrainerMove 9, 1, -0x5800, 0, 0, 1, 0, 0
    MultiCellSpriteAlpha 9, 0, 1, 0, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    CameraMove 2, 0x1000, 0, 0, 0x1000, 0, 0, 16, 0, 0
    MultiCellSpriteCameraMode 0, 0
    TrainerMove 9, 1, 0x2000, 0, 0, 16, 0, 0
    MultiCellSpriteAlpha 9, 1, 31, 16, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
