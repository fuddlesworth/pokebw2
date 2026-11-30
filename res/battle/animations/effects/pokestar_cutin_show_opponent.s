// Effect BATTLE_VIEW_EFFECT_POKESTAR_CUTIN_SHOW_OPPONENT (0x2a0): member 111 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant PokestarCutinShowOpponent

PokestarCutinShowOpponent:
    SetYield FALSE
    MultiCellSpriteSetMode 1, 4
    MultiCellSpriteAlpha 1, 1, 31, 10, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
