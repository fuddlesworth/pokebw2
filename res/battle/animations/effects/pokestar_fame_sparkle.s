// Effect BATTLE_VIEW_EFFECT_POKESTAR_FAME_SPARKLE (0x2a3): member 114 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant PokestarFameSparkle

PokestarFameSparkle:
    ParticleLoad 163
    IfVarConst EFFECT_VM_VAR_ATTACKER_SIDE, EFFECT_VM_CMP_EQ, 0, PokestarFameSparkle_01AA
    PaletteFade 1, 0, 12, 0, 0
    SetYield FALSE
    PlaySE SEQ_SE_SW_STARPOKE, 5, EFFECT_VM_PAN_RIGHT, 0, 0, 127, 0, 0, 0
    SetYield TRUE
    EmitterAddOrtho 163, 0, 13, 8, 0, 0, 0, 0x800, 0, 0x800, 0
    EmitterAddOrtho 163, 1, 13, 8, 0, 0, 0, 0x800, 0, 0x800, 0
    EmitterAddOrtho 163, 2, 13, 8, 0, 0, 0, 0x800, 0, 0x800, 0
    EmitterAddOrtho 163, 3, 13, 8, 0, 0, 0, 0x800, 0, 0x800, 0
    SetYield FALSE
    SetYield TRUE
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 0, 14, 4, 0x6680
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 14, 0, 4, 0x6680
    WaitFrames 65
    PaletteFade 1, 6, 0, 0, 0
    Return

PokestarFameSparkle_01AA:
    PaletteFade 1, 0, 12, 0, 0
    SetYield FALSE
    PlaySE SEQ_SE_SW_STARPOKE, 5, EFFECT_VM_PAN_LEFT, 0, 0, 127, 0, 0, 0
    SetYield TRUE
    EmitterAddOrtho 163, 0, 13, 8, 0x1000, 0x800, 0x1000, 0x800, 0, 0x800, 0
    EmitterAddOrtho 163, 1, 13, 8, 0x1000, 0x800, 0x1000, 0x800, 0, 0x800, 0
    EmitterAddOrtho 163, 2, 13, 8, 0x1000, 0x800, 0x1000, 0x800, 0, 0x800, 0
    EmitterAddOrtho 163, 3, 13, 8, 0x1000, 0x800, 0x1000, 0x800, 0, 0x800, 0
    SetYield FALSE
    SetYield TRUE
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 0, 14, 4, 0x6680
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 14, 0, 4, 0x6680
    WaitFrames 65
    PaletteFade 1, 12, 0, 0, 0
    Return
