// Effect BATTLE_VIEW_EFFECT_POKESTAR_CUTIN_SHOW_PLAYER (0x2a1): member 112 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant PokestarCutinShowPlayer

PokestarCutinShowPlayer:
    SetYield FALSE
    MultiCellSpriteSetMode 0, 4
    MultiCellSpriteAlpha 0, 1, 31, 10, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
