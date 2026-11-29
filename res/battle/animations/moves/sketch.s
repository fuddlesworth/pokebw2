// MOVE_SKETCH's animation: member 166 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant Sketch

Sketch:
    CameraMovePreset 1, 11, 16, 0, 12
    MultiCellSpriteSetValue EFFECT_VM_DEFENDER, 1
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, TRUE
    SetYield FALSE
    PlaySE SEQ_SE_W075_03, 1, EFFECT_VM_DEFENDER, 0, 0, 100, 0, 0, 0
    PlaySE SEQ_SE_DUMMY, 1, EFFECT_VM_DEFENDER, 120, 0, 0, 0, 0, 0
    PlaySE SEQ_SE_W215_02, 2, EFFECT_VM_DEFENDER, 0, 0, 127, 0, 0, 0
    PlaySE SEQ_SE_W215_02, 2, EFFECT_VM_DEFENDER, 40, 200, 127, 0, 0, 0
    PlaySE SEQ_SE_W215_02, 2, EFFECT_VM_DEFENDER, 80, 400, 127, 0, 0, 0
    MoveSE 2, 0, 1, 127, 0, 80, 50, 0, 0
    SetYield TRUE
    ParticleLoad 336
    EmitterAdd 336, 0, EFFECT_VM_EMIT_DEFENDER, 8, 0x1000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 336, 1, EFFECT_VM_EMIT_DEFENDER, 8, 0x1000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    MultiCellSpriteAlpha EFFECT_VM_DEFENDER, 0, 2, 1, 1, 0
    WaitFrames 50
    MultiCellSpriteAlpha EFFECT_VM_DEFENDER, 1, 31, 50, 1, 0
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, FALSE
    MultiCellSpriteSetValue EFFECT_VM_DEFENDER, 0
    CameraMovePreset 1, 8, 16, 0, 12
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
