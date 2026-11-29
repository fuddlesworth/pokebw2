// MOVE_CRUNCH's animation: member 242 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant Crunch

Crunch:
    CameraMovePreset 1, 11, 16, 0, 8
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_W044_02, 1, EFFECT_VM_DEFENDER, 25, -500, 127, 0, 0, 0
    PlaySE SEQ_SE_W181_01, 2, EFFECT_VM_DEFENDER, 25, -100, 127, 0, 0, 0
    PlaySE SEQ_SE_W044_02, 0, EFFECT_VM_DEFENDER, 25, -500, 127, 0, 0, 0
    SetYield TRUE
    ParticleLoad 413
    EmitterAdd 413, 0, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 413, 1, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 413, 2, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 413, 3, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 413, 4, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 12
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 2, 0x333, -0x333, 2, 1, 4
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 8, 16, 0, 8
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
