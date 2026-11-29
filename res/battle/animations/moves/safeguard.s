// MOVE_SAFEGUARD's animation: member 219 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant Safeguard

Safeguard:
    CameraMovePreset 1, 21, 16, 0, 8
    Wait EFFECT_VM_WAIT_CAMERA
    SetYield FALSE
    PlaySE SEQ_SE_W129_04, 1, EFFECT_VM_ATTACKER, 0, 0, 110, 0, 0, 0
    PlaySE SEQ_SE_W124_01, 2, EFFECT_VM_ATTACKER, 0, 0, 80, 0, 0, 0
    PlaySE SEQ_SE_DUMMY5, 2, EFFECT_VM_ATTACKER, 70, 0, 0, 0, 0, 0
    SetYield TRUE
    ParticleLoad 390
    EmitterAdd 390, 0, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 390, 1, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, TRUE
    WaitFrames 10
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 0, 10, 3, 0x7fff
    MultiCellSpriteMoveXY EFFECT_VM_ATTACKER, 2, 0x333, 0, 1, 1, 4
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 2, 0x19a, -0x19a, 10, 1, 1
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 10, 0, 3, 0x7fff
    CameraMovePreset 1, 8, 16, 0, 8
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, FALSE
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
