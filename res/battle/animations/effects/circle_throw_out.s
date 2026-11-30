// Effect BATTLE_VIEW_EFFECT_CIRCLE_THROW_OUT (0x28b): member 90 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant CircleThrowOut

CircleThrowOut:
    CameraMovePreset 1, 15, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 2, 0x333, -0x333, 3, 0, 4
    SetYield FALSE
    PlaySE SEQ_SE_W028_02, 1, EFFECT_VM_ATTACKER, 0, 0, 127, 0, 0, 0
    SetYield TRUE
    MultiCellSpriteMoveXY EFFECT_VM_ATTACKER, 1, -0x18000, 0, 10, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetMode EFFECT_VM_ATTACKER, 3
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 17, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
