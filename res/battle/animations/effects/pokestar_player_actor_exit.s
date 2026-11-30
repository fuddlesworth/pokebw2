// Effect BATTLE_VIEW_EFFECT_POKESTAR_PLAYER_ACTOR_EXIT (0x29b): member 106 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant PokestarPlayerActorExit

PokestarPlayerActorExit:
    SetYield FALSE
    MultiCellSpriteAlpha 8, 1, 1, 16, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetMode 8, 3
    DeleteMultiCellSprite 8
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
