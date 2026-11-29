// Effect BATTLE_VIEW_EFFECT_FIRST + 103 (0x298): member 103 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 2
    ScriptVariant Effect103
    ScriptVariant Effect103_Variant1

Effect103:
    SetYield FALSE
    MultiCellSpriteAlpha 1, 1, 1, 10, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetMode 1, 3
    MultiCellSpriteScale 9, 1, 0x1000, 0x1000, 0, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    End

Effect103_Variant1:
    SetYield FALSE
    DeleteMultiCellSprite 8
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetMode 0, 4
    MultiCellSpriteAlpha 0, 1, 31, 10, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    End
