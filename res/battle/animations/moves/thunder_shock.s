// MOVE_THUNDER_SHOCK's animation: member 84 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant ThunderShock

ThunderShock:
    CameraMovePreset 1, 11, 10, 0, 8
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, TRUE
    PaletteFade 4, 0, 12, 1, 0
    WaitFrames 20
    SetYield FALSE
    PlaySE SEQ_SE_W084_01, 1, EFFECT_VM_DEFENDER, 0, 0, 120, 0, 0, 0
    PlaySE SEQ_SE_W077_02, 2, EFFECT_VM_DEFENDER, 20, 0, 120, 0, 0, 0
    SetYield TRUE
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 0, 12, 1, 0
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    ParticleLoad 252
    EmitterAdd 252, 0, EFFECT_VM_EMIT_DEFENDER, 8, 0, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 252, 1, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 10
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 12, 0, 1, 0
    MultiCellSpriteMoveXY EFFECT_VM_DEFENDER, 2, 0x4cd, 0, 1, 2, 3
    Wait EFFECT_VM_WAIT_ALL
    PaletteFade 4, 12, 0, 1, 0
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, FALSE
    CameraMovePreset 1, 8, 10, 0, 8
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
