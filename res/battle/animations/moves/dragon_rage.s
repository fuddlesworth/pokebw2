// MOVE_DRAGON_RAGE's animation: member 82 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant DragonRage

DragonRage:
    CameraMovePreset 1, 20, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_W225_02, 1, EFFECT_VM_ATTACKER, 0, 0, 110, 0, 0, 0
    MoveSE 1, 0, 0, -2000, 3000, 0, 84, 0, 0
    MoveSE 1, 0, 1, 110, 0, 70, 10, 0, 0
    PanSE 1, 0, EFFECT_VM_ATTACKER, EFFECT_VM_DEFENDER, 0, 40, 0, 0
    SetYield TRUE
    SetYield FALSE
    PlaySE SEQ_SE_W307_01, 2, EFFECT_VM_DEFENDER, 40, 1000, 120, 0, 0, 0
    PlaySE SEQ_SE_W464_01, 1, EFFECT_VM_DEFENDER, 45, 0, 100, 0, 0, 0
    PlaySE SEQ_SE_W464_01, 1, EFFECT_VM_DEFENDER, 55, 0, 100, 0, 0, 0
    PlaySE SEQ_SE_W464_01, 1, EFFECT_VM_DEFENDER, 65, 0, 100, 0, 0, 0
    PlaySE SEQ_SE_W464_01, 1, EFFECT_VM_DEFENDER, 75, 0, 100, 0, 0, 0
    PlaySE SEQ_SE_W464_02, 2, EFFECT_VM_DEFENDER, 85, 0, 120, 0, 0, 0
    SetYield TRUE
    ParticleLoad 250
    EmitterMove 250, 1, 1, EFFECT_VM_EMIT_ATTACKER, EFFECT_VM_EMIT_DEFENDER, 0x2000, 0, 0, 0x1000, 0x1000, 0
    EmitterMove 250, 2, 1, EFFECT_VM_EMIT_ATTACKER, EFFECT_VM_EMIT_DEFENDER, 0x2000, 0, 0, 0x1000, 0x1000, 0
    EmitterMove 250, 3, 1, EFFECT_VM_EMIT_ATTACKER, EFFECT_VM_EMIT_DEFENDER, 0x2000, 0, 0, 0x1000, 0x1000, 0
    WaitFrames 10
    CameraMovePreset 1, 11, 16, 0, 8
    WaitFrames 20
    EmitterAdd 250, 0, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 2, 0x4cd, -0x4cd, 2, 1, 8
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 8, 16, 0, 8
    Wait EFFECT_VM_WAIT_ALL
    End
