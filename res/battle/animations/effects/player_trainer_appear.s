// Effect BATTLE_VIEW_EFFECT_PLAYER_TRAINER_APPEAR (0x232): member 1 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant PlayerTrainerAppear

PlayerTrainerAppear:
    SetYield FALSE
    MultiCellSpriteCameraMode 0, 0
    CameraMove 2, 0xa000, 0x1000, 0x10000, 0x6000, 0x2000, 0x10000, 32, 0, 32
    LoadVar EFFECT_VM_VAR_TRAINER_TYPE
    SetTrainer -1, 8, -61440, -45056, 0
    IfPokemonExists 1, FALSE, PlayerTrainerAppear_00BE
    MultiCellSpriteScale 1, 1, 0x800, 0x800, 12, 2, 0

PlayerTrainerAppear_00BE:
    IfPokemonExists 3, FALSE, PlayerTrainerAppear_00EA
    MultiCellSpriteScale 3, 1, 0x800, 0x800, 12, 2, 0

PlayerTrainerAppear_00EA:
    IfPokemonExists 5, FALSE, PlayerTrainerAppear_0116
    MultiCellSpriteScale 5, 1, 0x800, 0x800, 12, 2, 0

PlayerTrainerAppear_0116:
    IfPokemonExists 7, FALSE, PlayerTrainerAppear_0142
    MultiCellSpriteScale 7, 1, 0x800, 0x800, 12, 2, 0

PlayerTrainerAppear_0142:
    IfPokemonExists 9, FALSE, PlayerTrainerAppear_016E
    MultiCellSpriteScale 9, 1, 0x800, 0x800, 12, 2, 0

PlayerTrainerAppear_016E:
    IfPokemonExists 11, FALSE, PlayerTrainerAppear_019A
    MultiCellSpriteScale 11, 1, 0x800, 0x800, 12, 2, 0

PlayerTrainerAppear_019A:
    IfPokemonExists 13, FALSE, PlayerTrainerAppear_01C6
    MultiCellSpriteScale 13, 1, 0x800, 0x800, 12, 2, 0

PlayerTrainerAppear_01C6:
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
