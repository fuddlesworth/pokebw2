// Effect BATTLE_VIEW_EFFECT_POKESTAR_PLAYER_ACTOR_IN (0x294): member 99 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 2
    ScriptVariant PokestarPlayerActorIn
    ScriptVariant PokestarPlayerActorIn_Variant1

PokestarPlayerActorIn:
    SetYield FALSE
    MultiCellSpriteAlpha 0, 1, 1, 10, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetMode 0, 3
    SetTrainer 0, 8, -18432, -20480, 0
    MultiCellSpriteScale 8, 1, 0x1800, 0x1800, 0, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    End

PokestarPlayerActorIn_Variant1:
    SetYield FALSE
    DeleteMultiCellSprite 8
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetMode 0, 4
    MultiCellSpriteAlpha 0, 1, 31, 10, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
