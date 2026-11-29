// MOVE_FACADE's animation: member 263 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant Facade

Facade:
    CameraMovePreset 1, 15, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 2, 0x4cd, -0x4cd, 6, 1, 3
    ParticleLoad 433
    EmitterAddOrtho 433, 0, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0x2000, 0, 0x800, 0x1000, 0x800, 0x1000
    EmitterAddOrtho 433, 1, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0x2000, 0, 0x800, 0x1000, 0x800, 0x1000
    EmitterAddOrtho 433, 2, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0x2000, 0, 0x800, 0x1000, 0x800, 0x1000
    SetYield FALSE
    SetYield FALSE
    PlaySE SEQ_SE_W075_03, 1, EFFECT_VM_ATTACKER, 0, 0, 127, 0, 0, 0
    MoveSE 1, 0, 1, 127, 0, 40, 30, 0, 0
    SetYield TRUE
    SetYield TRUE
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 0, 8, 2, 0x1f
    WaitFrames 6
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 8, 0, 2, 0x1f
    WaitFrames 6
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 0, 8, 2, 0x7c00
    WaitFrames 6
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 8, 0, 2, 0x7c00
    WaitFrames 6
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 0, 12, 2, 0x3ff
    WaitFrames 6
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 8, 0, 2, 0x3ff
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 16, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    EmitterAddOrtho 433, 3, EFFECT_VM_EMIT_DEFENDER, 8, 0, 0x2000, 0, 0x800, 0x1000, 0x800, 0x1000
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 2, 0x4cd, -0x4cd, 3, 1, 1
    SetYield FALSE
    PlaySE SEQ_SE_W001_01, 2, EFFECT_VM_DEFENDER, 0, 0, 115, 0, 0, 0
    SetYield TRUE
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 17, 24, 0, 0
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    Wait EFFECT_VM_WAIT_ALL
    End
