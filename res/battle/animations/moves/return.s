// MOVE_RETURN's animation: member 216 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant Return

Return:
    CameraMovePreset 1, 20, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 2, 0x333, -0x333, 4, 2, 2
    SetYield FALSE
    PlaySE SEQ_SE_W216_01, 1, EFFECT_VM_ATTACKER, 0, 0, 115, 0, 0, 0
    PlaySE SEQ_SE_W216_02, 2, EFFECT_VM_ATTACKER, 0, 0, 60, 0, 0, 0
    SetYield TRUE
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 11, 16, 0, 8
    Wait EFFECT_VM_WAIT_CAMERA
    ParticleLoad 386
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    EmitterAdd 386, 0, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 386, 1, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 2, -0x333, 0x333, 4, 2, 1
    SetYield FALSE
    PlaySE SEQ_SE_W001_01, 1, EFFECT_VM_DEFENDER, 0, 0, 120, 0, 0, 0
    SetYield TRUE
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    CameraMovePreset 1, 8, 16, 0, 8
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
