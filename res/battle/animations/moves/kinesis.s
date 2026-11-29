// MOVE_KINESIS's animation: member 134 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant Kinesis

Kinesis:
    CameraMovePreset 1, 9, 16, 0, 12
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, TRUE
    SetYield FALSE
    PlaySE SEQ_SE_W123_01, 1, EFFECT_VM_ATTACKER, 0, 0, 110, 0, 0, 0
    PlaySE SEQ_SE_W095_01, 2, EFFECT_VM_ATTACKER, 70, 0, 120, 0, 0, 0
    PlaySE SEQ_SE_W051_01, 1, EFFECT_VM_ATTACKER, 90, 2000, 100, 0, 0, 0
    SetYield TRUE
    ParticleLoad 303
    EmitterAdd 303, 0, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 303, 1, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, FALSE
    CameraMovePreset 1, 8, 16, 0, 12
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
