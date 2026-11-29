// Effect BATTLE_VIEW_EFFECT_FIRST + 110 (0x29f): member 110 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 2
    ScriptVariant Effect110
    ScriptVariant Effect110_Variant1

Effect110:
    SetYield FALSE
    MultiCellSpriteAlpha 0, 1, 1, 10, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetMode 0, 3
    Wait EFFECT_VM_WAIT_ALL
    End

Effect110_Variant1:
    SetYield FALSE
    DeleteMultiCellSprite 8
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetMode 0, 4
    MultiCellSpriteAlpha 0, 1, 31, 10, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
