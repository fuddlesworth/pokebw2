// MOVE_OMINOUS_WIND's animation: member 466 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant OminousWind

OminousWind:
    CameraMovePreset 1, 14, 24, 0, 0
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, TRUE
    ParticleLoad 646
    PlaySE SEQ_SE_W239_01, 1, EFFECT_VM_ATTACKER, 0, -1000, 115, 0, 0, 0
    PlaySE SEQ_SE_DUMMY5, 1, EFFECT_VM_ATTACKER, 110, 0, 0, 0, 0, 0
    MoveSE 1, 0, 1, 115, 0, 70, 40, 0, 0
    PlaySE SEQ_SE_W307_01, 2, EFFECT_VM_ATTACKER, 0, -1000, 90, 0, 0, 0
    PlaySE SEQ_SE_DUMMY5, 2, EFFECT_VM_ATTACKER, 110, 0, 0, 0, 0, 0
    MoveSE 2, 0, 1, 115, 0, 70, 40, 0, 0
    EmitterAdd 646, 0, 0, 8, 0, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    PaletteFade 4, 0, 12, 1, 6150
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 0, 12, 1, 0x300c
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 0, 12, 1, 0x300c
    WaitFrames 20
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    MultiCellSpriteMoveXY EFFECT_VM_DEFENDER, 2, 0x4cd, 0, 1, 2, 13
    WaitFrames 60
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 12, 0, 1, 0x300c
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 12, 0, 1, 0x300c
    PaletteFade 4, 12, 0, 1, 6150
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    CameraMovePreset 1, 17, 24, 0, 0
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, FALSE
    Wait EFFECT_VM_WAIT_ALL
    End
