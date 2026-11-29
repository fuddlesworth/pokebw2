// Effect BATTLE_VIEW_EFFECT_FIRST + 76 (0x27d): member 76 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant Effect076

Effect076:
    IfVarConst EFFECT_VM_VAR_ATTACKER_VANISH, EFFECT_VM_CMP_EQ, TRUE, Effect076_017A
    ParticleLoad 444
    ParticleLoad 445
    CameraMovePreset 1, 15, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    EmitterAddOrtho 444, 0, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0x1000, 0, 0x800, 0x1000, 0x800, 0x1000
    SetYield FALSE
    PlaySE SEQ_SE_BE_SE_039, 1, EFFECT_VM_ATTACKER, 60, 0, 100, 0, 0, 0
    PlaySE SEQ_SE_BE_SE_040, 2, EFFECT_VM_ATTACKER, 70, 0, 100, 0, 0, 0
    SetYield TRUE
    EmitterAddOrtho 444, 2, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0, 0, 0x800, 0x1000, 0xd55, 0x1000
    EmitterAddOrtho 445, 1, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0, 0, 0x800, 0x1000, 0xd55, 0x1000
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 17, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL

Effect076_017A:
    End
