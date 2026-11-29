// MOVE_SANDSTORM's animation: member 201 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant Sandstorm

Sandstorm:
    CameraMovePreset 1, 9, 16, 0, 12
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, TRUE
    PaletteFade 4, 0, 14, 1, 268
    SetYield FALSE
    PlaySE SEQ_SE_W239_01, 1, EFFECT_VM_ATTACKER, 0, 0, 120, 0, 0, 0
    PlaySE SEQ_SE_DUMMY5, 1, EFFECT_VM_ATTACKER, 100, 0, 0, 0, 0, 0
    MoveSE 1, 0, 0, -1000, 2000, 0, 100, 0, 0
    PlaySE SEQ_SE_W157_03, 3, EFFECT_VM_ATTACKER, 0, 0, 100, 0, 0, 0
    PlaySE SEQ_SE_DUMMY5, 3, EFFECT_VM_ATTACKER, 100, 0, 0, 0, 0, 0
    MoveSE 3, 0, 1, 100, 0, 60, 40, 0, 0
    SetYield TRUE
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 0, 10, 1, 0x10c
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 0, 10, 1, 0x10c
    ParticleLoad 371
    EmitterAdd 371, 0, EFFECT_VM_EMIT_ATTACKER, 8, 0x1000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 371, 1, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 371, 2, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 44
    PaletteFade 4, 14, 0, 1, 268
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 10, 0, 1, 0x10c
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 10, 0, 1, 0x10c
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, FALSE
    CameraMovePreset 1, 8, 16, 0, 12
    Wait EFFECT_VM_WAIT_ALL
    End
