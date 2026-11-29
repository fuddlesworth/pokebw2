// MOVE_SNARL's animation: member 555 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant Snarl

Snarl:
    MultiCellSpriteSetValue EFFECT_VM_ALL, 1
    CameraMovePreset 1, 9, 16, 0, 8
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_W103_01, 1, EFFECT_VM_ATTACKER, 0, 0, 127, 0, 0, 0
    PlaySE SEQ_SE_W054_01, 2, EFFECT_VM_ATTACKER, 0, 1000, 127, 0, 0, 0
    MoveSE 2, 0, 0, 1000, 1200, 0, 80, 0, 0
    MoveSE 2, 0, 1, 127, 0, 60, 20, 0, 0
    PlaySE SEQ_SE_DUMMY5, 2, EFFECT_VM_ATTACKER, 80, 0, 0, 0, 0, 0
    SetYield TRUE
    ParticleLoad 732
    EmitterAdd 732, 2, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x800, 0x1000, 0x1000, 0x1000
    EmitterAdd 732, 5, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x800, 0x1000
    EmitterAdd 732, 1, EFFECT_VM_EMIT_ATTACKER, EFFECT_VM_EMIT_DEFENDER, 0x2000, 0, 0, 0x1000, 0x1000, 0x800, 0x1000
    EmitterAdd 732, 3, EFFECT_VM_EMIT_ATTACKER, EFFECT_VM_EMIT_DEFENDER, 0x2000, 0, 0, 0x1000, 0x1000, 0x800, 0x1000
    EmitterAdd 732, 0, EFFECT_VM_EMIT_ATTACKER, EFFECT_VM_EMIT_DEFENDER, 0x2000, 0, 0, 0x1000, 0x1000, 0x800, 0x1000
    EmitterAdd 732, 4, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 2, 0x333, -0x333, 20, 1, 1
    MultiCellSpriteMoveXY EFFECT_VM_ATTACKER, 2, 0x4cd, 0, 3, 0, 10
    WaitFrames 40
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 2, -0x333, 0x333, 2, 1, 4
    CameraMovePreset 1, 11, 12, 0, 8
    SetYield FALSE
    PlaySE SEQ_SE_W001_01, 1, EFFECT_VM_DEFENDER, 10, 0, 127, 0, 0, 0
    PlaySE SEQ_SE_W001_01, 1, EFFECT_VM_DEFENDER, 15, -500, 100, 0, 0, 0
    PlaySE SEQ_SE_W001_01, 1, EFFECT_VM_DEFENDER, 20, -200, 127, 0, 0, 0
    SetYield TRUE
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 8, 12, 0, 8
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    MultiCellSpriteSetValue EFFECT_VM_ALL, 0
    Wait EFFECT_VM_WAIT_ALL
    End
