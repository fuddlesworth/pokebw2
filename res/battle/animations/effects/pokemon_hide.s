// Effect BATTLE_VIEW_EFFECT_POKEMON_HIDE (0x285): member 84 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant PokemonHide

PokemonHide:
    MultiCellSpriteSetMode EFFECT_VM_ATTACKER, 3
    MultiCellSpriteEffect 0, EFFECT_VM_ATTACKER, 0
    End
    .balign 4
