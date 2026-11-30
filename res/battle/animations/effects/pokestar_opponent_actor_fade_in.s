// Effect BATTLE_VIEW_EFFECT_POKESTAR_OPPONENT_ACTOR_FADE_IN (0x29c): member 107 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 2
    ScriptVariant PokestarOpponentActorFadeIn
    ScriptVariant PokestarOpponentActorFadeIn_Variant1

PokestarOpponentActorFadeIn:
    SetYield FALSE
    MultiCellSpriteAlpha 9, 1, 1, 0, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteAlpha 9, 1, 31, 10, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    End

PokestarOpponentActorFadeIn_Variant1:
    SetYield FALSE
    DeleteMultiCellSprite 8
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetMode 0, 4
    MultiCellSpriteAlpha 0, 1, 31, 10, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
