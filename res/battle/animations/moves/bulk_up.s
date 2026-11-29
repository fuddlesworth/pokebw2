// MOVE_BULK_UP's animation: member 339 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant BulkUp

BulkUp:
    CameraMovePreset 1, 15, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, TRUE
    SetYield FALSE
    PlaySE SEQ_SE_W051_01, 1, EFFECT_VM_ATTACKER, 0, 0, 115, 0, 0, 0
    PlaySE SEQ_SE_W051_01, 2, EFFECT_VM_ATTACKER, 20, 100, 115, 0, 0, 0
    PlaySE SEQ_SE_W051_01, 1, EFFECT_VM_ATTACKER, 40, -600, 115, 0, 0, 0
    PlaySE SEQ_SE_W051_01, 2, EFFECT_VM_ATTACKER, 70, 0, 115, 0, 0, 0
    SetYield TRUE
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 3, 0x666, -0x666, 6, 1, 1
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 2, 0x666, 0x666, 6, 1, 1
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, FALSE
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 17, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    Wait EFFECT_VM_WAIT_SE
    End
    .balign 4
