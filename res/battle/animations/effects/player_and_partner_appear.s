// Effect BATTLE_VIEW_EFFECT_PLAYER_AND_PARTNER_APPEAR (0x233): member 2 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant PlayerAndPartnerAppear

PlayerAndPartnerAppear:
    MultiCellSpriteCameraMode 0, 0
    SetYield FALSE
    CameraMove 2, 0xa000, 0x1000, 0x10000, 0x6000, 0x2000, 0x10000, 32, 0, 32
    LoadVar EFFECT_VM_VAR_TRAINER_TYPE
    SetTrainer -1, 10, -61440, -45056, 0
    LoadVar EFFECT_VM_VAR_TRAINER_TYPE + 2
    SetTrainer -1, 12, -36864, -45056, -4096
    IfPokemonExists 1, FALSE, PlayerAndPartnerAppear_00DA
    MultiCellSpriteScale 1, 1, 0x800, 0x800, 12, 2, 0

PlayerAndPartnerAppear_00DA:
    IfPokemonExists 3, FALSE, PlayerAndPartnerAppear_0106
    MultiCellSpriteScale 3, 1, 0x800, 0x800, 12, 2, 0

PlayerAndPartnerAppear_0106:
    IfPokemonExists 5, FALSE, PlayerAndPartnerAppear_0132
    MultiCellSpriteScale 5, 1, 0x800, 0x800, 12, 2, 0

PlayerAndPartnerAppear_0132:
    IfPokemonExists 7, FALSE, PlayerAndPartnerAppear_015E
    MultiCellSpriteScale 7, 1, 0x800, 0x800, 12, 2, 0

PlayerAndPartnerAppear_015E:
    IfPokemonExists 9, FALSE, PlayerAndPartnerAppear_018A
    MultiCellSpriteScale 9, 1, 0x800, 0x800, 12, 2, 0

PlayerAndPartnerAppear_018A:
    IfPokemonExists 11, FALSE, PlayerAndPartnerAppear_01B6
    MultiCellSpriteScale 11, 1, 0x800, 0x800, 12, 2, 0

PlayerAndPartnerAppear_01B6:
    IfPokemonExists 13, FALSE, PlayerAndPartnerAppear_01E2
    MultiCellSpriteScale 13, 1, 0x800, 0x800, 12, 2, 0

PlayerAndPartnerAppear_01E2:
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
