// MOVE_MUDDY_WATER's animation: member 330 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant MuddyWater

MuddyWater:
    CameraMovePreset 1, 9, 16, 0, 12
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, TRUE
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 2, 0x4cd, -0x4cd, 12, 1, 1
    MultiCellSpriteSetValue EFFECT_VM_ALL, 1
    ParticleLoad 504
    SetYield FALSE
    PlaySE SEQ_SE_FLD_129, 1, EFFECT_VM_ATTACKER, 5, -1000, 115, 0, 0, 0
    MoveSE 1, 0, 0, -1000, 3000, 5, 74, 0, 0
    PlaySE SEQ_SE_DUMMY5, 1, EFFECT_VM_ATTACKER, 80, 0, 0, 0, 0, 0
    PlaySE SEQ_SE_W227_01, 2, EFFECT_VM_ATTACKER, 30, -500, 100, 0, 0, 0
    PlaySE SEQ_SE_DUMMY5, 2, EFFECT_VM_DEFENDER, 140, 0, 0, 0, 0, 0
    PanSE 2, 0, EFFECT_VM_ATTACKER, EFFECT_VM_DEFENDER, 30, 60, 0, 0
    PlaySE SEQ_SE_W255_BU, 1, EFFECT_VM_DEFENDER, 80, 0, 110, 0, 0, 0
    SetYield TRUE
    EmitterAdd 504, 2, EFFECT_VM_EMIT_DEFENDER, 8, 0, 0, 0, 0x1000, 0x1000, 0xb33, 0x1000
    EmitterAdd 504, 3, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 504, 4, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 504, 5, EFFECT_VM_EMIT_ATTACKER, EFFECT_VM_EMIT_DEFENDER, 0, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 20
    CameraMovePreset 1, 9, 40, 0, 0
    WaitFrames 30
    CameraShake 0, 0x19a, 4096, 1, 1, 14
    CameraMovePreset 1, 11, 32, 0, 22
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 2, -0x4cd, 0x4cd, 5, 1, 1
    WaitFrames 20
    EmitterAdd 504, 1, EFFECT_VM_EMIT_DEFENDER, 8, 0, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 10
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 0, 12, 2, 0x32df
    MultiCellSpriteMoveXY EFFECT_VM_DEFENDER, 2, 0x4cd, 0, 1, 2, 8
    WaitFrames 22
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 12, 0, 2, 0x32df
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 8, 16, 0, 12
    WaitFrames 6
    MultiCellSpriteSetValue EFFECT_VM_ALL, 0
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, FALSE
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    Wait EFFECT_VM_WAIT_ALL
    End
