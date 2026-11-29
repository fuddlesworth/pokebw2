// MOVE_WILL_O_WISP's animation: member 261 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant WillOWisp

WillOWisp:
    CameraMovePreset 1, 20, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_W054_01, 1, EFFECT_VM_DEFENDER, 0, 0, 100, 0, 0, 0
    PlaySE SEQ_SE_W103_01, 2, EFFECT_VM_ATTACKER, 0, 0, 90, 0, 0, 0
    PanSE 1, 0, EFFECT_VM_ATTACKER, EFFECT_VM_DEFENDER, 0, 30, 0, 0
    PanSE 2, 0, EFFECT_VM_ATTACKER, EFFECT_VM_DEFENDER, 0, 30, 0, 0
    SetYield TRUE
    SetYield FALSE
    PlaySE SEQ_SE_W307_02, 1, EFFECT_VM_DEFENDER, 50, 0, 120, 0, 0, 0
    SetYield TRUE
    ParticleLoad 431
    EmitterMove 431, 0, 1, EFFECT_VM_EMIT_ATTACKER, EFFECT_VM_EMIT_DEFENDER, 0x2000, 0, 0, 0x1000, 0x1000, 0
    WaitFrames 20
    CameraMovePreset 1, 11, 16, 0, 8
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    WaitFrames 20
    EmitterAdd 431, 1, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 2, 0x333, -0x333, 4, 1, 1
    Wait EFFECT_VM_WAIT_PARTICLES
    CameraMovePreset 1, 8, 16, 0, 8
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    Wait EFFECT_VM_WAIT_ALL
    End
