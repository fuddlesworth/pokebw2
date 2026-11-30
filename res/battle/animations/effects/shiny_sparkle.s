// Effect BATTLE_VIEW_EFFECT_SHINY_SPARKLE (0x260): member 47 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant ShinySparkle

ShinySparkle:
    ParticleLoad 154
    IfVarConst EFFECT_VM_VAR_ATTACKER_SIDE, EFFECT_VM_CMP_EQ, 0, ShinySparkle_014A
    SetYield FALSE
    PlaySE SEQ_SE_BE_SE_11, 1, EFFECT_VM_ATTACKER, 0, 0, 120, 0, 0, 0
    SetYield TRUE
    EmitterAddOrtho 154, 0, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0x2000, 0, 0x800, 0x800, 0x800, 0x800
    EmitterAddOrtho 154, 1, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0x2000, 0, 0x800, 0x800, 0x800, 0x800
    ParticleLoad 426
    SetYield FALSE
    PlaySE SEQ_SE_BE_SE_09, 1, EFFECT_VM_ATTACKER, 42, 0, 110, 0, 0, 0
    SetYield TRUE
    EmitterAddOrtho 426, 2, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0x2000, 0, 0x800, 0x800, 0x800, 0x800
    Return

ShinySparkle_014A:
    SetYield FALSE
    PlaySE SEQ_SE_BE_SE_11, 1, EFFECT_VM_ATTACKER, 0, 0, 120, 0, 0, 0
    SetYield TRUE
    EmitterAddOrtho 154, 0, 13, 8, 0, 0x2000, 0, 0x800, 0x800, 0x800, 0x800
    EmitterAddOrtho 154, 1, 13, 8, 0, 0x2000, 0, 0x800, 0x800, 0x800, 0x800
    ParticleLoad 426
    SetYield FALSE
    PlaySE SEQ_SE_BE_SE_09, 1, EFFECT_VM_ATTACKER, 42, 0, 110, 0, 0, 0
    SetYield TRUE
    EmitterAddOrtho 426, 2, 13, 8, 0, 0x2000, 0, 0x800, 0x800, 0x800, 0x800
    Return
