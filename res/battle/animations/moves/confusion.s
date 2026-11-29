// MOVE_CONFUSION's animation: member 93 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant Confusion

Confusion:
    CameraMovePreset 1, 20, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, TRUE
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    PaletteFade 2, 0, 12, 1, 0
    SetYield FALSE
    PlaySE SEQ_SE_W048_01, 1, EFFECT_VM_ATTACKER, 0, -500, 100, 0, 0, 0
    PlaySE SEQ_SE_DUMMY5, 1, EFFECT_VM_ATTACKER, 30, 0, 0, 0, 0, 0
    MoveSE 1, 0, 1, 100, 0, 20, 10, 0, 0
    SetYield TRUE
    MultiCellSpriteMoveXY EFFECT_VM_ATTACKER, 2, 0x4cd, 0, 2, 1, 3
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 0, 8, 1, 0x7fff
    WaitFrames 10
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 8, 0, 1, 0x7fff
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 11, 16, 0, 12
    SetYield FALSE
    PlaySE SEQ_SE_W095_01, 1, EFFECT_VM_DEFENDER, 10, 0, 115, 0, 0, 0
    PlaySE SEQ_SE_W051_01, 2, EFFECT_VM_DEFENDER, 15, 0, 120, 0, 0, 0
    SetYield TRUE
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 0, 12, 1, 0x58cc
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 3, -0x333, 0, 2, 1, 3
    MultiCellSpriteMoveXY EFFECT_VM_DEFENDER, 2, 0x333, 0, 1, 2, 6
    ParticleLoad 266
    EmitterAdd 266, 0, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 22
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 12, 0, 1, 0x58cc
    Wait EFFECT_VM_WAIT_ALL
    PaletteFade 2, 12, 0, 1, 0
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, FALSE
    CameraMovePreset 1, 8, 16, 0, 12
    Wait EFFECT_VM_WAIT_ALL
    End
