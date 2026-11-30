// Effect BATTLE_VIEW_EFFECT_CLAMP_DAMAGE (0x27a): member 73 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant ClampDamage

ClampDamage:
    IfVarConst EFFECT_VM_VAR_ATTACKER_VANISH, EFFECT_VM_CMP_EQ, TRUE, ClampDamage_02BC
    ParticleLoad 297
    CameraMovePreset 1, 15, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_W002_01, 1, EFFECT_VM_ATTACKER, 10, -500, 110, 0, 0, 0
    PlaySE SEQ_SE_MSCL_06, 2, EFFECT_VM_ATTACKER, 30, 0, 110, 0, 0, 0
    PlaySE SEQ_SE_FLD_44, 1, EFFECT_VM_ATTACKER, 30, 0, 120, 0, 0, 0
    SetYield TRUE
    IfVarConst EFFECT_VM_VAR_ATTACKER_SIDE, EFFECT_VM_CMP_EQ, 1, ClampDamage_01BE
    EmitterAddOrtho 297, 1, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0x2000, 0, 0x800, 0x1000, 0x800, 0x1000
    EmitterAddOrtho 297, 0, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0x2000, 0, 0x800, 0x1000, 0x800, 0x1000
    EmitterAddOrtho 297, 2, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0x1000, 0, 0x800, 0x1000, 0x800, 0x1000
    EmitterAddOrtho 297, 3, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0x1000, 0, 0x800, 0x1000, 0x800, 0x1000
    Jump ClampDamage_0276

ClampDamage_01BE:
    EmitterAddOrtho 297, 1, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0x2000, 0, 0x800, 0x1000, 0x800, 0x800
    EmitterAddOrtho 297, 0, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0x2000, 0, 0x800, 0x1000, 0x800, 0x800
    EmitterAddOrtho 297, 2, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0x400, 0, 0x800, 0x1000, 0x800, 0x1000
    EmitterAddOrtho 297, 3, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0x400, 0, 0x800, 0x1000, 0x800, 0x1000

ClampDamage_0276:
    WaitFrames 20
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 2, -0x333, 0x333, 8, 0, 1
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 17, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL

ClampDamage_02BC:
    End
    .balign 4
