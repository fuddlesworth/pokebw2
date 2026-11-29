// MOVE_EXPLOSION's animation: member 153 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant Explosion

Explosion:
    CameraMovePreset 1, 9, 16, 0, 8
    LoadBg 0
    SetVanish 2, 0
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_W239_01, 1, EFFECT_VM_ATTACKER, 0, 0, 120, 0, 0, 0
    PlaySE SEQ_SE_DUMMY5, 1, EFFECT_VM_ATTACKER, 70, 0, 0, 0, 0, 0
    MoveSE 1, 0, 0, 2000, -2000, 0, 60, 0, 0
    PlaySE SEQ_SE_W121_01, 1, EFFECT_VM_ATTACKER, 80, 0, 120, 0, 0, 0
    PlaySE SEQ_SE_W157_03, 3, EFFECT_VM_ATTACKER, 65, 0, 110, 0, 0, 0
    PlaySE SEQ_SE_DUMMY5, 3, EFFECT_VM_ATTACKER, 180, 0, 0, 0, 0, 0
    MoveSE 3, 0, 1, 110, 0, 140, 40, 0, 0
    SetYield TRUE
    ParticleLoad 321
    EmitterAdd 321, 5, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 321, 1, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 321, 2, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 321, 3, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 321, 6, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 321, 0, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 321, 4, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 70
    PaletteFade 2, 0, 13, 2, 32767
    WaitFrames 4
    MultiCellSpriteSetValue EFFECT_VM_ATTACKER, 1
    MultiCellSpriteSetValue EFFECT_VM_DEFENDER, 1
    SetVanish 0, 1
    SetVanish 1, 1
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 0, 10, 2, 0x1f
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 2, 0x4cd, -0x4cd, 10, 2, 1
    CameraShake 0, 0x4cd, 0, 2, 0, 12
    WaitFrames 70
    SetVanish 0, 0
    SetVanish 1, 0
    PaletteFade 2, 13, 0, 3, 32767
    MultiCellSpriteSetValue EFFECT_VM_ATTACKER, 0
    MultiCellSpriteSetValue EFFECT_VM_DEFENDER, 0
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 10, 0, 2, 0x1f
    CameraMovePreset 1, 8, 16, 0, 8
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    Wait EFFECT_VM_WAIT_ALL
    End
