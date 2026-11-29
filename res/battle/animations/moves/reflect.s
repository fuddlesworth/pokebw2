// MOVE_REFLECT's animation: member 115 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant Reflect

Reflect:
    CameraMovePreset 1, 21, 16, 0, 12
    SetYield FALSE
    PlaySE SEQ_SE_DECIDE3, 1, EFFECT_VM_ATTACKER, 0, 0, 120, 0, 0, 0
    PlaySE SEQ_SE_W112_02, 2, EFFECT_VM_ATTACKER, 10, 0, 120, 0, 0, 0
    SetYield TRUE
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, TRUE
    ParticleLoad 285
    EmitterAdd 285, 0, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 285, 1, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 285, 2, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 40
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 16, 0, 3, 0x7fff
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, FALSE
    CameraMovePreset 1, 8, 16, 0, 12
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
