// Effect BATTLE_VIEW_EFFECT_FIRST + 101 (0x296): member 101 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 2
    ScriptVariant Effect101
    ScriptVariant Effect101_Variant1

Effect101:
    SetYield FALSE
    MultiCellSpriteAlpha 1, 1, 1, 10, 0, 0
    MultiCellSpriteAlpha 0, 1, 1, 10, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetMode 1, 3
    MultiCellSpriteSetMode 0, 3
    SetTrainer 0, 8, 0, 0, 0
    SetTrainer 0, 9, 0, 0, 0
    MultiCellSpriteScale 8, 1, 0x1800, 0x1800, 0, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    End

Effect101_Variant1:
    SetYield FALSE
    DeleteMultiCellSprite 8
    DeleteMultiCellSprite 9
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetMode 0, 4
    MultiCellSpriteSetMode 1, 4
    MultiCellSpriteAlpha 0, 1, 31, 10, 0, 0
    MultiCellSpriteAlpha 1, 1, 31, 10, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
