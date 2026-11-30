// Effect BATTLE_VIEW_EFFECT_BIND_DAMAGE (0x276): member 69 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant BindDamage

BindDamage:
    IfVarConst EFFECT_VM_VAR_ATTACKER_VANISH, EFFECT_VM_CMP_EQ, TRUE, BindDamage_015E
    CameraMovePreset 1, 15, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, TRUE
    ParticleLoad 186
    SetYield FALSE
    PlaySE SEQ_SE_BE_SE_031, 1, EFFECT_VM_ATTACKER, 15, 0, 127, 0, 0, 0
    SetYield TRUE
    EmitterAddOrtho 186, 0, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0x2000, 0, 0x800, 0x1000, 0x800, 0x1000
    EmitterAddOrtho 186, 1, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0x2000, 0, 0x800, 0x1000, 0x800, 0x1000
    WaitFrames 6
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 2, -0x333, 0x4cd, 8, 0, 3
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, FALSE
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 17, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL

BindDamage_015E:
    End
