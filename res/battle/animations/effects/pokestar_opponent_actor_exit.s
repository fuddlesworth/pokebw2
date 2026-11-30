// Effect BATTLE_VIEW_EFFECT_POKESTAR_OPPONENT_ACTOR_EXIT (0x29a): member 105 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant PokestarOpponentActorExit

PokestarOpponentActorExit:
    SetYield FALSE
    MultiCellSpriteAlpha 9, 1, 1, 16, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetMode 9, 3
    DeleteMultiCellSprite 9
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
