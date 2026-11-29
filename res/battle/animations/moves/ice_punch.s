// MOVE_ICE_PUNCH's animation: member 8 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant IcePunch

IcePunch:
    CameraMovePreset 1, 11, 16, 0, 8
    PaletteFade 4, 0, 12, 2, 21140
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_W002_01, 2, EFFECT_VM_DEFENDER, 0, 0, 120, 0, 0, 0
    PanSE 2, 0, EFFECT_VM_ATTACKER, EFFECT_VM_DEFENDER, 0, 20, 0, 0
    SetYield TRUE
    SetYield FALSE
    PlaySE SEQ_SE_W011_01, 1, EFFECT_VM_DEFENDER, 10, 0, 110, 0, 0, 0
    PlaySE SEQ_SE_W008_01, 2, EFFECT_VM_DEFENDER, 20, 0, 125, 0, 0, 0
    PlaySE SEQ_SE_W008_01, 2, EFFECT_VM_DEFENDER, 30, 0, 125, 0, 0, 0
    PlaySE SEQ_SE_W008_01, 2, EFFECT_VM_DEFENDER, 40, 0, 120, 0, 0, 0
    PlaySE SEQ_SE_W008_02, 1, EFFECT_VM_DEFENDER, 40, 500, 30, 0, 0, 0
    PlaySE SEQ_SE_W008_02, 1, EFFECT_VM_DEFENDER, 45, 700, 30, 0, 0, 0
    PlaySE SEQ_SE_W008_02, 1, EFFECT_VM_DEFENDER, 50, 800, 30, 0, 0, 0
    SetYield TRUE
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    ParticleLoad 172
    EmitterAdd 172, 0, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 172, 1, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 172, 2, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 0, 12, 0, 0x6294
    MultiCellSpriteMoveXY EFFECT_VM_ATTACKER, 2, 0x800, 0, 2, 0, 4
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 8, 16, 0, 8
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 12, 0, 0, 0x6294
    PaletteFade 4, 12, 0, 2, 21140
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
