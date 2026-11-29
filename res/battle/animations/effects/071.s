// Effect BATTLE_VIEW_EFFECT_FIRST + 71 (0x278): member 71 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant Effect071

Effect071:
    IfVarConst EFFECT_VM_VAR_ATTACKER_VANISH, EFFECT_VM_CMP_EQ, TRUE, Effect071_01AA
    CameraMovePreset 1, 15, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, TRUE
    ParticleLoad 251
    SetYield FALSE
    PlaySE SEQ_SE_BE_SE_032, 1, EFFECT_VM_ATTACKER, 0, 0, 127, 0, 0, 0
    MoveSE 1, 0, 1, 100, 0, 30, 30, 0, 0
    SetYield TRUE
    EmitterAddOrtho 251, 0, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0x2000, 0, 0x800, 0x1000, 0x800, 0x1000
    WaitFrames 6
    MultiCellSpriteCircle EFFECT_VM_ATTACKER, 3, 0, 0x19a, 0xcd, 0x10000, 0, 0x3000, 0
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 2, 0x19a, -0x19a, 30, 0, 1
    EmitterAddOrtho 251, 1, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0x2000, 0, 0x800, 0x1000, 0x800, 0x1000
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, FALSE
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 17, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL

Effect071_01AA:
    End
