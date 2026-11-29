// MOVE_NASTY_PLOT's animation: member 417 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant NastyPlot

NastyPlot:
    CameraMovePreset 1, 9, 16, 0, 12
    SetYield FALSE
    PlaySE SEQ_SE_W051_01, 1, EFFECT_VM_ATTACKER, 0, 0, 115, 0, 0, 0
    PlaySE SEQ_SE_W051_01, 2, EFFECT_VM_ATTACKER, 25, 0, 115, 0, 0, 0
    PlaySE SEQ_SE_W051_01, 1, EFFECT_VM_ATTACKER, 40, 0, 115, 0, 0, 0
    PlaySE SEQ_SE_DECIDE4, 2, EFFECT_VM_ATTACKER, 100, 0, 120, 0, 0, 0
    SetYield TRUE
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, TRUE
    ParticleLoad 596
    EmitterAdd 596, 0, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 596, 7, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 596, 1, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 596, 2, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 596, 3, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 596, 4, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 596, 5, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 596, 6, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 85
    MultiCellSpriteMoveXY EFFECT_VM_ATTACKER, 2, 0, 0x4cd, 3, 1, 1
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 2, 0, 0x4cd, 3, 1, 1
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, FALSE
    CameraMovePreset 1, 8, 16, 0, 12
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
