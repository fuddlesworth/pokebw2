// MOVE_MOONLIGHT's animation: member 236 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant Moonlight

Moonlight:
    CameraMovePreset 1, 9, 16, 0, 12
    PaletteFade 4, 0, 15, 1, 0
    Wait EFFECT_VM_WAIT_ALL
    LoadBg 108
    BgMove 4, 0, 1, 120, 1, 0
    PaletteFade 4, 15, 0, 1, 0
    SetVanish 2, 0
    SetVanish 1, 1
    SetVanish 0, 1
    SetYield FALSE
    PlaySE SEQ_SE_W112_02, 1, EFFECT_VM_ATTACKER, 20, 0, 115, 0, 0, 0
    PlaySE SEQ_SE_W112_02, 2, EFFECT_VM_ATTACKER, 50, 0, 40, 0, 0, 0
    SetYield TRUE
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, TRUE
    ParticleLoad 407
    EmitterAdd 407, 0, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    Wait EFFECT_VM_WAIT_ALL
    PaletteFade 4, 0, 15, 1, 0
    Wait EFFECT_VM_WAIT_ALL
    PaletteFade 4, 15, 0, 1, 0
    SetVanish 1, 0
    SetVanish 0, 0
    SetVanish 2, 1
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, FALSE
    CameraMovePreset 1, 8, 16, 0, 12
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
