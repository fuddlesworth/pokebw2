// MOVE_DUAL_CHOP's animation: member 530 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant DualChop

DualChop:
    ParticleLoad 699
    SetYield FALSE
    PlaySE SEQ_SE_W002_01, 1, EFFECT_VM_DEFENDER, 0, 0, 127, 0, 0, 0
    PlaySE SEQ_SE_W010_01, 2, EFFECT_VM_DEFENDER, 11, 0, 127, 0, 0, 0
    PlaySE SEQ_SE_W002_01, 1, EFFECT_VM_DEFENDER, 44, 0, 127, 0, 0, 0
    PlaySE SEQ_SE_W010_01, 2, EFFECT_VM_DEFENDER, 50, 0, 127, 0, 0, 0
    SetYield TRUE
    EmitterAdd 699, 5, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 699, 2, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 699, 3, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 10
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 2, 0x4cd, -0x4cd, 2, 1, 1
    WaitFrames 20
    EmitterAdd 699, 4, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 699, 0, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 699, 1, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 10
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 2, 0x4cd, -0x4cd, 2, 1, 1
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
