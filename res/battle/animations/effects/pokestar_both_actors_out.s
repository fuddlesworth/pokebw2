// Effect BATTLE_VIEW_EFFECT_POKESTAR_BOTH_ACTORS_OUT (0x297): member 102 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant PokestarBothActorsOut

PokestarBothActorsOut:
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
