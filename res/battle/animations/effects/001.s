// Effect BATTLE_VIEW_EFFECT_FIRST + 1 (0x232): member 1 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant Effect001

Effect001:
    SetYield FALSE
    MultiCellSpriteCameraMode 0, 0
    CameraMove 2, 0xa000, 0x1000, 0x10000, 0x6000, 0x2000, 0x10000, 32, 0, 32
    LoadVar EFFECT_VM_VAR_TRAINER_TYPE
    SetTrainer -1, 8, -61440, -45056, 0
    IfPokemonExists 1, FALSE, Effect001_00BE
    MultiCellSpriteScale 1, 1, 0x800, 0x800, 12, 2, 0

Effect001_00BE:
    IfPokemonExists 3, FALSE, Effect001_00EA
    MultiCellSpriteScale 3, 1, 0x800, 0x800, 12, 2, 0

Effect001_00EA:
    IfPokemonExists 5, FALSE, Effect001_0116
    MultiCellSpriteScale 5, 1, 0x800, 0x800, 12, 2, 0

Effect001_0116:
    IfPokemonExists 7, FALSE, Effect001_0142
    MultiCellSpriteScale 7, 1, 0x800, 0x800, 12, 2, 0

Effect001_0142:
    IfPokemonExists 9, FALSE, Effect001_016E
    MultiCellSpriteScale 9, 1, 0x800, 0x800, 12, 2, 0

Effect001_016E:
    IfPokemonExists 11, FALSE, Effect001_019A
    MultiCellSpriteScale 11, 1, 0x800, 0x800, 12, 2, 0

Effect001_019A:
    IfPokemonExists 13, FALSE, Effect001_01C6
    MultiCellSpriteScale 13, 1, 0x800, 0x800, 12, 2, 0

Effect001_01C6:
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
