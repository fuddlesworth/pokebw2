// MOVE_WHIRLWIND's animation: member 18 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant Whirlwind

Whirlwind:
    CameraMovePreset 1, 20, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_W018_01, 1, EFFECT_VM_DEFENDER, 0, 0, 100, 0, 0, 0
    PlaySE SEQ_SE_W059_01, 2, EFFECT_VM_DEFENDER, 0, 0, 100, 0, 0, 0
    PlaySE SEQ_SE_DUMMY5, 2, EFFECT_VM_DEFENDER, 100, 0, 0, 0, 0, 0
    MoveSE 2, 0, 0, 0, 1300, 0, 20, 0, 0
    MoveSE 2, 0, 0, 1300, 0, 40, 20, 0, 0
    MoveSE 2, 0, 1, 0, 100, 0, 30, 0, 0
    MoveSE 2, 0, 1, 100, 0, 50, 40, 0, 0
    PanSE 1, 0, EFFECT_VM_ATTACKER, EFFECT_VM_DEFENDER, 0, 40, 0, 0
    PanSE 2, 0, EFFECT_VM_ATTACKER, EFFECT_VM_DEFENDER, 0, 40, 0, 0
    SetYield TRUE
    ParticleLoad 183
    EmitterAdd 183, 0, EFFECT_VM_EMIT_ATTACKER, EFFECT_VM_EMIT_DEFENDER, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 183, 0, EFFECT_VM_EMIT_ATTACKER, EFFECT_VM_EMIT_DEFENDER, 0x2000, 0, 0, 0x1000, 0x4cd, 0x1000, 0x1000
    WaitFrames 20
    EmitterAdd 183, 2, EFFECT_VM_EMIT_ATTACKER, EFFECT_VM_EMIT_DEFENDER, 0x2000, 0, 0, 0x1000, 0x4cd, 0x1000, 0x1000
    EmitterAdd 183, 2, EFFECT_VM_EMIT_ATTACKER, EFFECT_VM_EMIT_DEFENDER, 0x2000, 0, 0, 0x1000, 0x4cd, 0x1000, 0x1000
    WaitFrames 10
    EmitterAdd 183, 1, EFFECT_VM_EMIT_ATTACKER, EFFECT_VM_EMIT_DEFENDER, 0x2000, 0, 0, 0x1000, 0x4cd, 0x1000, 0x1000
    EmitterAdd 183, 1, EFFECT_VM_EMIT_ATTACKER, EFFECT_VM_EMIT_DEFENDER, 0x2000, 0, 0, 0x1000, 0x4cd, 0x1000, 0x1000
    EmitterAdd 183, 3, EFFECT_VM_EMIT_ATTACKER, EFFECT_VM_EMIT_DEFENDER, 0x2000, 0, 0, 0x1000, 0x4cd, 0x1000, 0x1000
    EmitterAdd 183, 3, EFFECT_VM_EMIT_ATTACKER, EFFECT_VM_EMIT_DEFENDER, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    CameraMovePreset 1, 11, 16, 0, 8
    SetYield FALSE
    PlaySE SEQ_SE_W018_02, 1, EFFECT_VM_DEFENDER, 50, 0, 125, 0, 0, 0
    SetYield TRUE
    WaitFrames 25
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 2, 0x4cd, -0x4cd, 3, 1, 1
    MultiCellSpriteMoveXY EFFECT_VM_DEFENDER, 2, 0x4cd, 0, 2, 0, 6
    WaitFrames 20
    MultiCellSpriteRotate EFFECT_VM_DEFENDER, 1, 0xffff000, 80, 0, 0
    MultiCellSpriteSetValue EFFECT_VM_DEFENDER, 1
    MultiCellSpriteMoveXY EFFECT_VM_DEFENDER, 1, -0x14000, 0xa000, 30, 0, 1
    WaitFrames 20
    MultiCellSpriteSetMode EFFECT_VM_DEFENDER, 3
    Wait EFFECT_VM_WAIT_ALL
    Gauge 2, 4
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    CameraMovePreset 1, 8, 16, 0, 8
    Wait EFFECT_VM_WAIT_ALL
    End
