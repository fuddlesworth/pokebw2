// Effect BATTLE_VIEW_EFFECT_STAT_RAISE (0x261): member 48 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant StatRaise

StatRaise:
    IfVarConst EFFECT_VM_VAR_ATTACKER_VANISH, EFFECT_VM_CMP_EQ, TRUE, StatRaise_00F2
    ParticleLoad 155
    CameraMovePreset 1, 15, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_BE_SE_12, 1, EFFECT_VM_ATTACKER, 0, 0, 127, 0, 0, 0
    SetYield TRUE
    EmitterAddOrtho 155, 0, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0, 0, 0x800, 0x1000, 0x800, 0x1000
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 17, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL

StatRaise_00F2:
    End
