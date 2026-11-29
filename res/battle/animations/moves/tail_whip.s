// MOVE_TAIL_WHIP's animation: member 39 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant TailWhip

TailWhip:
    CameraMovePreset 1, 15, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_W039_01, 1, EFFECT_VM_ATTACKER, 0, 0, 90, 0, 0, 0
    PlaySE SEQ_SE_W039_01, 1, EFFECT_VM_ATTACKER, 35, 0, 90, 0, 0, 0
    SetYield TRUE
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, TRUE
    MultiCellSpriteCircle EFFECT_VM_ATTACKER, 2, 2, 0x1000, 0x1000, 0x10000, 0x1000, 0x2000, 0
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, FALSE
    CameraMovePreset 1, 17, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
