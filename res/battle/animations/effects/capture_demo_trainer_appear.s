// Effect BATTLE_VIEW_EFFECT_CAPTURE_DEMO_TRAINER_APPEAR (0x23c): member 11 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant CaptureDemoTrainerAppear

CaptureDemoTrainerAppear:
    MultiCellSpriteCameraMode 0, 0
    SetYield FALSE
    CameraMove 2, 0xa000, 0x1000, 0x10000, 0x6000, 0x2000, 0x10000, 32, 0, 32
    SetTrainer 38, 8, -61440, -45056, 0
    IfPokemonExists 1, FALSE, CaptureDemoTrainerAppear_00B8
    MultiCellSpriteScale 1, 1, 0x800, 0x800, 12, 2, 0

CaptureDemoTrainerAppear_00B8:
    IfPokemonExists 3, FALSE, CaptureDemoTrainerAppear_00E4
    MultiCellSpriteScale 3, 1, 0x800, 0x800, 12, 2, 0

CaptureDemoTrainerAppear_00E4:
    IfPokemonExists 5, FALSE, CaptureDemoTrainerAppear_0110
    MultiCellSpriteScale 5, 1, 0x800, 0x800, 12, 2, 0

CaptureDemoTrainerAppear_0110:
    IfPokemonExists 7, FALSE, CaptureDemoTrainerAppear_013C
    MultiCellSpriteScale 7, 1, 0x800, 0x800, 12, 2, 0

CaptureDemoTrainerAppear_013C:
    Wait EFFECT_VM_WAIT_ALL
    End
