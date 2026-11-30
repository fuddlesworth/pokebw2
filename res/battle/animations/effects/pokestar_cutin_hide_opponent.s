// Effect BATTLE_VIEW_EFFECT_POKESTAR_CUTIN_HIDE_OPPONENT (0x29e): member 109 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 2
    ScriptVariant PokestarCutinHideOpponent
    ScriptVariant PokestarCutinHideOpponent_Variant1

PokestarCutinHideOpponent:
    SetYield FALSE
    MultiCellSpriteAlpha 1, 1, 1, 10, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetMode 1, 3
    Wait EFFECT_VM_WAIT_ALL
    End

PokestarCutinHideOpponent_Variant1:
    SetYield FALSE
    DeleteMultiCellSprite 8
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetMode 0, 4
    MultiCellSpriteAlpha 0, 1, 31, 10, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
