// MOVE_INCINERATE's animation: member 510 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant Incinerate

Incinerate:
    MultiCellSpriteSetValue EFFECT_VM_ALL, 1
    CameraMovePreset 1, 20, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_BE_SE_033, 1, EFFECT_VM_ATTACKER, 0, 0, 60, 0, 0, 0
    PanSE 1, 0, EFFECT_VM_ATTACKER, EFFECT_VM_DEFENDER, 0, 60, 0, 0
    SetYield TRUE
    ParticleLoad 680
    EmitterAdd 680, 1, EFFECT_VM_EMIT_ATTACKER, EFFECT_VM_EMIT_DEFENDER, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 680, 0, EFFECT_VM_EMIT_ATTACKER, EFFECT_VM_EMIT_DEFENDER, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 20
    CameraMovePreset 1, 11, 10, 0, 0
    WaitFrames 20
    SetYield FALSE
    PlaySE SEQ_SE_W307_02, 2, EFFECT_VM_DEFENDER, 0, 0, 127, 0, 0, 0
    PlaySE SEQ_SE_W307_02, 2, EFFECT_VM_DEFENDER, 20, -100, 127, 0, 0, 0
    PlaySE SEQ_SE_W307_02, 2, EFFECT_VM_DEFENDER, 40, 100, 127, 0, 0, 0
    SetYield TRUE
    EmitterAdd 680, 3, EFFECT_VM_EMIT_DEFENDER, 8, 0x1000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 20
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 0, 10, 2, 0x1f
    EmitterAdd 680, 2, EFFECT_VM_EMIT_DEFENDER, 8, 0x1000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 20
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    EmitterAdd 680, 4, EFFECT_VM_EMIT_DEFENDER, 8, 0x1000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 15
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 2, 0x4cd, -0x19a, 2, 1, 6
    WaitFrames 20
    EmitterAdd 680, 5, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 10, 0, 4, 0x1f
    CameraMovePreset 1, 8, 16, 0, 8
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    MultiCellSpriteSetValue EFFECT_VM_ALL, 0
    Wait EFFECT_VM_WAIT_ALL
    End
