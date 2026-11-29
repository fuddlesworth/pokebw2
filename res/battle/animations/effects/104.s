// Effect BATTLE_VIEW_EFFECT_FIRST + 104 (0x299): member 104 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant Effect104

Effect104:
    SetYield FALSE
    DeleteMultiCellSprite 9
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetMode 1, 4
    MultiCellSpriteAlpha 1, 1, 31, 10, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
