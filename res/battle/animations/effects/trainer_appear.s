// Effect BATTLE_VIEW_EFFECT_TRAINER_APPEAR (0x237): member 6 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant TrainerAppear

TrainerAppear:
    SetYield FALSE
    IfPokemonExists 9, FALSE, TrainerAppear_0066
    MultiCellSpritePaletteFade 9, 16, 16, 0, 0

TrainerAppear_0066:
    IfPokemonExists 11, FALSE, TrainerAppear_008A
    MultiCellSpritePaletteFade 11, 16, 16, 0, 0

TrainerAppear_008A:
    IfPokemonExists 13, FALSE, TrainerAppear_00AE
    MultiCellSpritePaletteFade 13, 16, 16, 0, 0

TrainerAppear_00AE:
    CameraMove 0, 0x4cd, 0x7800, -0xf000, 0x4cd, 0x3800, -0x19000, 0, 0, 0
    CameraRotate 0, -2000, -16000, 0, 0, 0
    CameraMovePreset 1, 1, 70, 0, 0
    WaitFrames 20
    CameraMovePreset 1, 8, 30, 0, 28
    WaitFrames 15
    IfPokemonExists 9, FALSE, TrainerAppear_014E
    MultiCellSpritePaletteFade 9, 16, 0, 1, 0

TrainerAppear_014E:
    IfPokemonExists 11, FALSE, TrainerAppear_0172
    MultiCellSpritePaletteFade 11, 16, 0, 1, 0

TrainerAppear_0172:
    IfPokemonExists 13, FALSE, TrainerAppear_0196
    MultiCellSpritePaletteFade 13, 16, 0, 1, 0

TrainerAppear_0196:
    Wait EFFECT_VM_WAIT_ALL
    IfPokemonExists 9, FALSE, TrainerAppear_01B4
    MultiCellSpritePlayAnim 9, 0

TrainerAppear_01B4:
    IfPokemonExists 11, FALSE, TrainerAppear_01CC
    MultiCellSpritePlayAnim 11, 0

TrainerAppear_01CC:
    IfPokemonExists 13, FALSE, TrainerAppear_01E4
    MultiCellSpritePlayAnim 13, 0

TrainerAppear_01E4:
    End
    .balign 4
