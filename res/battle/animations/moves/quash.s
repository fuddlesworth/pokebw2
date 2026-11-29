// MOVE_QUASH's animation: member 511 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant Quash

Quash:
    SetYield FALSE
    PlaySE SEQ_SE_W307_03, 1, EFFECT_VM_DEFENDER, 0, 0, 127, 0, 0, 0
    PlaySE SEQ_SE_W054_01, 2, EFFECT_VM_DEFENDER, 0, 0, 127, 0, 0, 0
    MoveSE 2, 0, 1, 127, 0, 20, 10, 0, 0
    PlaySE SEQ_SE_W020_01, 2, EFFECT_VM_DEFENDER, 50, -500, 127, 0, 0, 0
    PlaySE SEQ_SE_W020_01, 1, EFFECT_VM_DEFENDER, 60, 0, 127, 0, 0, 0
    SetYield TRUE
    ParticleLoad 681
    CameraMovePreset 1, 11, 20, 0, 10
    WaitFrames 10
    EmitterAdd 681, 0, EFFECT_VM_EMIT_DEFENDER, 8, 0x3000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 681, 1, EFFECT_VM_EMIT_DEFENDER, 8, 0x3000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 30
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 2, 0x666, -0x666, 20, 0, 1
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    CameraMovePreset 1, 8, 16, 0, 10
    Wait EFFECT_VM_WAIT_ALL
    End
