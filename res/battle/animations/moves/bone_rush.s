// MOVE_BONE_RUSH's animation: member 198 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant BoneRush

BoneRush:
    SetYield FALSE
    PlaySE SEQ_SE_W014_02, 1, EFFECT_VM_ATTACKER, 0, 0, 115, 0, 0, 0
    PlaySE SEQ_SE_W001_01, 1, EFFECT_VM_ATTACKER, 20, 0, 120, 0, 0, 0
    PanSE 1, 0, EFFECT_VM_ATTACKER, EFFECT_VM_DEFENDER, 0, 20, 0, 0
    SetYield TRUE
    ParticleLoad 368
    EmitterAdd 368, 1, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 368, 0, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, TRUE
    WaitFrames 10
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 2, 0x333, -0x333, 4, 1, 1
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, FALSE
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
