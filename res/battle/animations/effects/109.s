// Effect BATTLE_VIEW_EFFECT_FIRST + 109 (0x29e): member 109 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 2
    ScriptVariant Effect109
    ScriptVariant Effect109_Variant1

Effect109:
    SetYield FALSE
    MultiCellSpriteAlpha 1, 1, 1, 10, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetMode 1, 3
    Wait EFFECT_VM_WAIT_ALL
    End

Effect109_Variant1:
    SetYield FALSE
    DeleteMultiCellSprite 8
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetMode 0, 4
    MultiCellSpriteAlpha 0, 1, 31, 10, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
