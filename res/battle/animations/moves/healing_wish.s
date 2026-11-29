// MOVE_HEALING_WISH's animation: member 361 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant HealingWish

HealingWish:
    CameraMovePreset 1, 9, 16, 0, 8
    PaletteFade 4, 0, 16, 3, 0
    Wait EFFECT_VM_WAIT_ALL
    SetVanish 0, 1
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_W129_04, 1, EFFECT_VM_ATTACKER, 10, 0, 115, 0, 0, 0
    PlaySE SEQ_SE_DECIDE3, 2, EFFECT_VM_ATTACKER, 20, 0, 115, 0, 0, 0
    SetYield TRUE
    ParticleLoad 539
    EmitterAdd 539, 0, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 539, 1, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 539, 2, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 50
    Wait EFFECT_VM_WAIT_ALL
    SetVanish 0, 0
    PaletteFade 4, 16, 0, 3, 0
    CameraMovePreset 1, 8, 16, 0, 8
    Wait EFFECT_VM_WAIT_ALL
    End
