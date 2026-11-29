// MOVE_SUPERPOWER's animation: member 276 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant Superpower

Superpower:
    MultiCellSpriteSetValue EFFECT_VM_ALL, 1
    CameraMovePreset 1, 9, 16, 0, 8
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_W157_03, 3, EFFECT_VM_ATTACKER, 0, 0, 120, 0, 0, 0
    PlaySE SEQ_SE_DUMMY5, 3, EFFECT_VM_ATTACKER, 100, 0, 0, 0, 0, 0
    MoveSE 3, 0, 0, 0, 2200, 0, 100, 0, 0
    MoveSE 3, 0, 1, 120, 0, 70, 30, 0, 0
    SetYield TRUE
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, TRUE
    MultiCellSpriteMoveXY EFFECT_VM_ATTACKER, 2, 0x333, 0, 2, 1, 10
    ParticleLoad 446
    EmitterAdd 446, 2, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0xccd, 0x1000
    EmitterAdd 446, 3, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0xb33, 0x1000
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_W001_01, 2, EFFECT_VM_ATTACKER, 0, 700, 120, 0, 0, 0
    SetYield TRUE
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, FALSE
    MultiCellSpriteCircle EFFECT_VM_ATTACKER, 0, 1, 0x1000, 0, 0xa000, 0x1000, 0x1000, 0
    Wait EFFECT_VM_WAIT_ALL
    PaletteFade 4, 0, 16, 1, 0
    CameraMovePreset 1, 11, 16, 0, 8
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_W121_01, 1, EFFECT_VM_DEFENDER, 0, 0, 120, 0, 0, 0
    PlaySE SEQ_SE_W011_01, 2, EFFECT_VM_DEFENDER, 0, 0, 110, 0, 0, 0
    PlaySE SEQ_SE_W121_01, 1, EFFECT_VM_DEFENDER, 22, 0, 100, 0, 0, 0
    PlaySE SEQ_SE_W121_01, 2, EFFECT_VM_DEFENDER, 45, 0, 60, 0, 0, 0
    PlaySE SEQ_SE_W121_01, 2, EFFECT_VM_DEFENDER, 65, 0, 30, 0, 0, 0
    SetYield TRUE
    EmitterAdd 446, 0, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    LoadBg 120
    PaletteFade 3, 16, 0, 0, 0
    EmitterAdd 446, 1, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    BgPaletteAnim 16, 3
    SetVanish 2, 0
    SetVanish 1, 1
    SetVanish 0, 1
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    WaitFrames 6
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 2, -0x333, 0x333, 2, 1, 2
    Wait EFFECT_VM_WAIT_ALL
    PaletteFade 4, 16, 0, 1, 0
    SetVanish 1, 0
    SetVanish 0, 0
    SetVanish 2, 1
    CameraMovePreset 1, 8, 16, 0, 8
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    MultiCellSpriteSetValue EFFECT_VM_ALL, 0
    Wait EFFECT_VM_WAIT_ALL
    End
