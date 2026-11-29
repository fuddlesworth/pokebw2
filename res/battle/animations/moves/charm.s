// MOVE_CHARM's animation: member 204 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant Charm

Charm:
    CameraMovePreset 1, 9, 16, 0, 8
    Wait EFFECT_VM_WAIT_CAMERA
    SetYield FALSE
    PlaySE SEQ_SE_W142_01, 0, EFFECT_VM_ATTACKER, 30, 500, 110, 0, 0, 0
    PlaySE SEQ_SE_W051_01, 1, EFFECT_VM_ATTACKER, 0, 1000, 110, 0, 0, 0
    PlaySE SEQ_SE_W051_01, 2, EFFECT_VM_ATTACKER, 20, 1000, 110, 0, 0, 0
    PlaySE SEQ_SE_W051_01, 1, EFFECT_VM_ATTACKER, 40, 1000, 110, 0, 0, 0
    PlaySE SEQ_SE_W051_01, 2, EFFECT_VM_ATTACKER, 60, 1000, 110, 0, 0, 0
    PlaySE SEQ_SE_W051_01, 1, EFFECT_VM_ATTACKER, 80, 1000, 110, 0, 0, 0
    PlaySE SEQ_SE_W051_01, 2, EFFECT_VM_ATTACKER, 100, 1000, 110, 0, 0, 0
    SetYield TRUE
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, TRUE
    Wait EFFECT_VM_WAIT_MULTI_CELL_SPRITE
    ParticleLoad 374
    EmitterAdd 374, 0, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    MultiCellSpriteRotate EFFECT_VM_ATTACKER, 3, 0xaaaa00, 6, 1, 3
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 8, 16, 0, 8
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, FALSE
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
