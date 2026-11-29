// MOVE_WORK_UP's animation: member 526 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant WorkUp

WorkUp:
    CameraMovePreset 1, 9, 16, 0, 8
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, TRUE
    SetYield FALSE
    PlaySE SEQ_SE_W048_01, 1, EFFECT_VM_ATTACKER, 0, -700, 100, 0, 0, 0
    MoveSE 1, 0, 1, 100, 0, 40, 10, 0, 0
    PlaySE SEQ_SE_DUMMY5, 1, EFFECT_VM_ATTACKER, 50, 0, 0, 0, 0, 0
    PlaySE SEQ_SE_W077_03, 2, EFFECT_VM_ATTACKER, 50, -300, 127, 0, 0, 0
    SetYield TRUE
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 0, 8, 4, 0x1ff
    ParticleLoad 696
    EmitterAdd 696, 0, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1800, 0x1000, 0x1000
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 2, 0x19a, -0x19a, 2, 0, 6
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 8, 0, 4, 0x1ff
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, FALSE
    CameraMovePreset 1, 8, 16, 0, 8
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
