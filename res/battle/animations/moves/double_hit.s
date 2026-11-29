// MOVE_DOUBLE_HIT's animation: member 458 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant DoubleHit

DoubleHit:
    SetYield FALSE
    PlaySE SEQ_SE_W001_01, 1, EFFECT_VM_DEFENDER, 0, -300, 120, 0, 0, 0
    PlaySE SEQ_SE_W121_01, 2, EFFECT_VM_DEFENDER, 0, 0, 30, 0, 0, 0
    SetYield TRUE
    ParticleLoad 637
    EmitterAdd 637, 1, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 637, 4, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 637, 5, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 2, -0x333, 0x333, 2, 1, 1
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_W001_01, 1, EFFECT_VM_DEFENDER, 0, -300, 120, 0, 0, 0
    PlaySE SEQ_SE_W121_01, 2, EFFECT_VM_DEFENDER, 0, 0, 30, 0, 0, 0
    SetYield TRUE
    EmitterAdd 637, 0, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 637, 2, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 637, 3, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 2, -0x333, 0x333, 2, 1, 1
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
