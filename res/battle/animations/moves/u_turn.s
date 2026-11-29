// MOVE_U_TURN's animation: member 369 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant UTurn

UTurn:
    CameraMovePreset 1, 9, 10, 0, 6
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_W295_02, 1, EFFECT_VM_ATTACKER, 0, 0, 115, 0, 0, 0
    SetYield TRUE
    SetYield FALSE
    PlaySE SEQ_SE_W319_02, 2, EFFECT_VM_DEFENDER, 10, 0, 115, 0, 0, 0
    PanSE 2, 0, EFFECT_VM_ATTACKER, EFFECT_VM_DEFENDER, 5, 30, 0, 0
    SetYield TRUE
    SetYield FALSE
    PlaySE SEQ_SE_W289_01, 1, EFFECT_VM_ATTACKER, 45, 0, 120, 0, 0, 0
    PanSE 1, 0, EFFECT_VM_DEFENDER, EFFECT_VM_ATTACKER, 40, 40, 0, 0
    SetYield TRUE
    SetYield FALSE
    PlaySE SEQ_SE_W001_01, 2, EFFECT_VM_DEFENDER, 35, 0, 100, 0, 0, 0
    SetYield TRUE
    SetYield FALSE
    PlaySE SEQ_SE_W051_01, 2, EFFECT_VM_ATTACKER, 85, 0, 115, 0, 0, 0
    SetYield TRUE
    ParticleLoad 547
    EmitterAdd 547, 3, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterMove 547, 1, 1, EFFECT_VM_EMIT_ATTACKER, EFFECT_VM_EMIT_DEFENDER, 0x2000, 0x1e000, 0, 0x1000, 0x1000, 0
    MultiCellSpriteSetMode EFFECT_VM_ATTACKER, 3
    WaitFrames 1
    CameraMovePreset 1, 11, 10, 0, 6
    WaitFrames 19
    EmitterAdd 547, 4, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterMove 547, 2, 2, EFFECT_VM_EMIT_DEFENDER, EFFECT_VM_EMIT_ATTACKER, 0x2000, 0x32000, 0x6000, 0x1000, 0x1000, 0
    EmitterAdd 547, 5, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    MultiCellSpriteCircle EFFECT_VM_DEFENDER, 2, 2, 0, 0x2000, 0x6000, 0x2000, 0x1000, 0
    WaitFrames 16
    CameraMovePreset 1, 9, 10, 0, 6
    EmitterAdd 547, 0, EFFECT_VM_EMIT_ATTACKER, 8, 0x3000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 50
    MultiCellSpriteSetMode EFFECT_VM_ATTACKER, 4
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 8, 12, 0, 8
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
