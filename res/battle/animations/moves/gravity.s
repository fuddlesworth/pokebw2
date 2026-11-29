// MOVE_GRAVITY's animation: member 356 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant Gravity

Gravity:
    CameraMovePreset 1, 20, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetValue EFFECT_VM_ALL, 1
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    ParticleLoad 533
    ParticleLoad 534
    PlaySE SEQ_SE_W239_01, 1, EFFECT_VM_ATTACKER, 0, 0, 115, 0, 0, 0
    PlaySE SEQ_SE_DUMMY5, 1, EFFECT_VM_ATTACKER, 110, 0, 115, 0, 0, 0
    MoveSE 1, 0, 0, 0, -3000, 0, 110, 0, 0
    MoveSE 1, 0, 1, 115, 0, 90, 20, 0, 0
    SetYield FALSE
    PlaySE SEQ_SE_W464_01, 2, EFFECT_VM_DEFENDER, 45, 0, 115, 0, 0, 0
    SetYield FALSE
    EmitterAdd 533, 0, EFFECT_VM_EMIT_ATTACKER, 8, 0x19a, 0, 0, 0x1000, 0x800, 0x1000, 0x1000
    EmitterAdd 534, 0, EFFECT_VM_EMIT_ATTACKER, 8, 0x19a, 0, 0, 0x1000, 0xccd, 0x1000, 0x1000
    EmitterAdd 533, 1, 0, 8, 0, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    PaletteFade 4, 0, 6, 1, 0
    WaitFrames 20
    CameraMovePreset 1, 8, 42, 0, 38
    MultiCellSpriteMoveXY EFFECT_VM_DEFENDER, 2, 0, 0x333, 1, 2, 15
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 2, 0, -0xb33, 22, 1, 1
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetValue EFFECT_VM_ALL, 0
    PaletteFade 4, 6, 0, 1, 0
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
