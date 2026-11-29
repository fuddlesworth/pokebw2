// Effect BATTLE_VIEW_EFFECT_FIRST + 58 (0x26b): member 58 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant Effect058

Effect058:
    SetVar EFFECT_VM_VAR_TARGET, 10
    PaletteFade 2, 0, 6, 6, 1023
    ParticleLoad 412
    SetYield FALSE
    PlaySE SEQ_SE_BE_SE_020, 1, EFFECT_VM_PAN_CENTER, 0, 0, 100, 0, 0, 0
    SetYield TRUE
    EmitterAddOrtho 412, 0, 0, 8, 0x3000, 0x2000, 0, 0x800, 0x1000, 0x800, 0x1000
    MultiCellSpritePaletteFade EFFECT_VM_ALL, 0, 6, 6, 0x3ff
    WaitFrames 12
    EmitterAddOrtho 412, 1, 0, 8, 0x3000, 0x2000, 0, 0x800, 0x1000, 0x800, 0x1000
    EmitterAddOrtho 412, 2, 0, 8, 0x3000, 0x2000, 0, 0x800, 0x1000, 0x800, 0x1000
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpritePaletteFade EFFECT_VM_ALL, 6, 0, 6, 0x3ff
    PaletteFade 2, 6, 0, 6, 1023
    Wait EFFECT_VM_WAIT_ALL
    End
