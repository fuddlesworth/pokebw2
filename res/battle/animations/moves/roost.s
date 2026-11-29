// MOVE_ROOST's animation: member 355 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant Roost

Roost:
    CameraMovePreset 1, 9, 16, 0, 8
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_W017_01, 1, EFFECT_VM_ATTACKER, 0, 0, 110, 0, 0, 0
    PlaySE SEQ_SE_W017_01, 2, EFFECT_VM_ATTACKER, 5, 0, 70, 0, 0, 0
    PlaySE SEQ_SE_W017_01, 1, EFFECT_VM_ATTACKER, 10, 0, 40, 0, 0, 0
    ParticleLoad 532
    EmitterAdd 532, 0, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    Wait EFFECT_VM_WAIT_ALL
    PlaySE SEQ_SE_W129_04, 2, EFFECT_VM_ATTACKER, 0, 0, 90, 0, 0, 0
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 0, 13, 2, 0x7fff
    WaitFrames 30
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 13, 0, 2, 0x7fff
    EmitterAdd 532, 1, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    PlaySE SEQ_SE_DECIDE3, 2, EFFECT_VM_ATTACKER, 60, 0, 115, 0, 0, 0
    SetYield TRUE
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 8, 16, 0, 8
    Wait EFFECT_VM_WAIT_ALL
    End
