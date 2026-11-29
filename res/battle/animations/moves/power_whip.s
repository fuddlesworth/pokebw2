// MOVE_POWER_WHIP's animation: member 438 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant PowerWhip

PowerWhip:
    LoadBg 174
    SetVanish 2, 0
    PaletteFade 4, 0, 13, 2, 0
    CameraMovePreset 1, 11, 16, 0, 8
    Wait EFFECT_VM_WAIT_ALL
    PaletteFade 3, 13, 0, 0, 0
    SetVanish 0, 1
    SetVanish 1, 1
    SetYield FALSE
    PlaySE SEQ_SE_W027_01, 1, EFFECT_VM_ATTACKER, 0, 0, 120, 0, 0, 0
    PlaySE SEQ_SE_DUMMY5, 1, EFFECT_VM_ATTACKER, 40, 0, 0, 0, 0, 0
    MoveSE 1, 0, 0, 0, 1000, 0, 40, 0, 0
    MoveSE 1, 0, 1, 120, 0, 30, 10, 0, 0
    PanSE 1, 0, EFFECT_VM_ATTACKER, EFFECT_VM_DEFENDER, 0, 30, 0, 0
    SetYield TRUE
    SetYield FALSE
    PlaySE SEQ_SE_W001_01, 2, EFFECT_VM_DEFENDER, 20, 0, 120, 0, 0, 0
    PlaySE SEQ_SE_W001_01, 2, EFFECT_VM_DEFENDER, 35, 0, 60, 0, 0, 0
    PlaySE SEQ_SE_W001_01, 2, EFFECT_VM_DEFENDER, 50, 0, 20, 0, 0, 0
    PlaySE SEQ_SE_W001_01, 2, EFFECT_VM_DEFENDER, 65, 0, 5, 0, 0, 0
    SetYield TRUE
    PaletteFade 3, 0, 0, 0, 0
    BgPaletteAnim 30, 1
    ParticleLoad 617
    EmitterAdd 617, 0, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 617, 1, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 617, 2, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 2, 0x333, -0x333, 2, 1, 4
    Wait EFFECT_VM_WAIT_ALL
    PaletteFade 3, 0, 13, 2, 0
    Wait EFFECT_VM_WAIT_ALL
    SetVanish 0, 0
    SetVanish 1, 0
    CameraMovePreset 1, 8, 16, 0, 8
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    PaletteFade 4, 13, 0, 2, 0
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
