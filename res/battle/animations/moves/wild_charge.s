// MOVE_WILD_CHARGE's animation: member 528 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant WildCharge

WildCharge:
    CameraMovePreset 1, 9, 16, 0, 12
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, TRUE
    PaletteFade 2, 0, 8, 1, 13311
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 0, 14, 1, 0x32d6
    ParticleLoad 379
    SetYield FALSE
    PlaySE SEQ_SE_W009_01, 1, EFFECT_VM_ATTACKER, 0, 0, 127, 0, 0, 0
    PlaySE SEQ_SE_W006_02, 1, EFFECT_VM_ATTACKER, 75, 0, 60, 0, 0, 0
    PlaySE SEQ_SE_W006_02, 1, EFFECT_VM_ATTACKER, 105, 0, 60, 0, 0, 0
    PlaySE SEQ_SE_ROTATION_S, 3, EFFECT_VM_ATTACKER, 70, 2000, 60, 0, 0, 0
    PlaySE SEQ_SE_ROTATION_S, 3, EFFECT_VM_ATTACKER, 100, 0, 60, 0, 0, 0
    SetYield TRUE
    EmitterAdd 379, 1, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 379, 2, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 30
    PaletteFade 2, 8, 0, 1, 13311
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 14, 0, 1, 0x32d6
    Wait EFFECT_VM_WAIT_ALL
    PaletteFade 2, 0, 8, 0, 13311
    Wait EFFECT_VM_WAIT_ALL
    PaletteFade 2, 8, 0, 0, 13311
    Wait EFFECT_VM_WAIT_ALL
    PaletteFade 2, 0, 8, 0, 13311
    Wait EFFECT_VM_WAIT_ALL
    PaletteFade 2, 8, 0, 0, 13311
    MultiCellSpriteCircle EFFECT_VM_ATTACKER, 0, 0, 0x4000, 0, 0xa000, 0, 0x1000, 0
    Wait EFFECT_VM_WAIT_CAMERA
    CameraMovePreset 1, 11, 16, 0, 12
    WaitFrames 12
    SetYield FALSE
    PlaySE SEQ_SE_W348_02, 2, EFFECT_VM_DEFENDER, 0, -200, 127, 0, 0, 0
    SetYield TRUE
    EmitterAdd 379, 0, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 379, 3, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 379, 4, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 379, 5, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    Wait EFFECT_VM_WAIT_PARTICLES
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, FALSE
    CameraMovePreset 1, 8, 16, 0, 12
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
