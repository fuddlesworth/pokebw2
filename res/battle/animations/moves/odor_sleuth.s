// MOVE_ODOR_SLEUTH's animation: member 316 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant OdorSleuth

OdorSleuth:
    CameraMovePreset 1, 16, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_W002_01, 1, EFFECT_VM_DEFENDER, 10, 700, 120, 0, 0, 0
    PlaySE SEQ_SE_W002_01, 1, EFFECT_VM_DEFENDER, 20, 700, 60, 0, 0, 0
    SetYield TRUE
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, TRUE
    MultiCellSpriteMoveXY EFFECT_VM_DEFENDER, 3, 0x3000, 0, 1, 0, 16
    WaitFrames 40
    CameraMovePreset 1, 15, 24, 0, 0
    SetYield FALSE
    PlaySE SEQ_SE_W051_01, 2, EFFECT_VM_ATTACKER, 20, 0, 120, 0, 0, 0
    SetYield TRUE
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteMoveXY EFFECT_VM_ATTACKER, 3, 0x800, 0, 2, 1, 1
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, FALSE
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 17, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
