// MOVE_COVET's animation: member 343 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 2
    ScriptVariant Covet
    ScriptVariant Covet_Variant1

Covet:
    SetYield FALSE
    PlaySE SEQ_SE_W331_01, 1, EFFECT_VM_ATTACKER, 0, 100, 110, 0, 0, 0
    PlaySE SEQ_SE_W331_01, 1, EFFECT_VM_ATTACKER, 5, 100, 110, 0, 0, 0
    PlaySE SEQ_SE_W331_01, 1, EFFECT_VM_ATTACKER, 10, 100, 110, 0, 0, 0
    PlaySE SEQ_SE_W331_01, 1, EFFECT_VM_ATTACKER, 15, 400, 110, 0, 0, 0
    PlaySE SEQ_SE_W331_01, 1, EFFECT_VM_ATTACKER, 30, 100, 110, 0, 0, 0
    PlaySE SEQ_SE_W331_01, 1, EFFECT_VM_ATTACKER, 35, 100, 110, 0, 0, 0
    PlaySE SEQ_SE_W331_01, 1, EFFECT_VM_ATTACKER, 40, 100, 110, 0, 0, 0
    PlaySE SEQ_SE_W331_01, 1, EFFECT_VM_ATTACKER, 45, 400, 110, 0, 0, 0
    PlaySE SEQ_SE_W051_01, 2, EFFECT_VM_DEFENDER, 45, 600, 120, 0, 0, 0
    SetYield TRUE
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, TRUE
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 9, 10, 0, 6
    MultiCellSpriteRotate EFFECT_VM_ATTACKER, 3, 0xaaaa00, 4, 1, 2
    ParticleLoad 519
    EmitterAdd 519, 0, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    WaitFrames 40
    CameraMovePreset 1, 11, 10, 0, 6
    MultiCellSpriteMoveXY EFFECT_VM_DEFENDER, 2, 0x333, 0, 1, 1, 7
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    CameraMovePreset 1, 8, 10, 0, 6
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, FALSE
    Wait EFFECT_VM_WAIT_ALL
    End

Covet_Variant1:
    SetYield FALSE
    PlaySE SEQ_SE_W331_01, 1, EFFECT_VM_ATTACKER, 0, 100, 110, 0, 0, 0
    PlaySE SEQ_SE_W331_01, 1, EFFECT_VM_ATTACKER, 5, 100, 110, 0, 0, 0
    PlaySE SEQ_SE_W331_01, 1, EFFECT_VM_ATTACKER, 10, 100, 110, 0, 0, 0
    PlaySE SEQ_SE_W331_01, 1, EFFECT_VM_ATTACKER, 15, 400, 110, 0, 0, 0
    PlaySE SEQ_SE_W331_01, 1, EFFECT_VM_ATTACKER, 30, 100, 110, 0, 0, 0
    PlaySE SEQ_SE_W331_01, 1, EFFECT_VM_ATTACKER, 35, 100, 110, 0, 0, 0
    PlaySE SEQ_SE_W331_01, 1, EFFECT_VM_ATTACKER, 40, 100, 110, 0, 0, 0
    PlaySE SEQ_SE_W331_01, 1, EFFECT_VM_ATTACKER, 45, 400, 110, 0, 0, 0
    PlaySE SEQ_SE_W051_01, 2, EFFECT_VM_DEFENDER, 45, 600, 120, 0, 0, 0
    SetYield TRUE
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, TRUE
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 9, 10, 0, 6
    MultiCellSpriteRotate EFFECT_VM_ATTACKER, 3, 0xaaaa00, 4, 1, 2
    ParticleLoad 520
    EmitterAdd 520, 1, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    WaitFrames 40
    CameraMovePreset 1, 11, 10, 0, 6
    MultiCellSpriteMoveXY EFFECT_VM_DEFENDER, 2, 0x333, 0, 1, 1, 7
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 2, -0x4cd, 0x4cd, 4, 1, 1
    SetYield FALSE
    PlaySE SEQ_SE_W343_HOSHIGARI, 1, EFFECT_VM_PAN_CENTER, 0, 0, 120, 0, 0, 0
    PlaySE SEQ_SE_W014_01, 2, EFFECT_VM_PAN_CENTER, 0, 0, 100, 0, 0, 0
    PanSE 1, 0, EFFECT_VM_DEFENDER, EFFECT_VM_ATTACKER, 0, 30, 0, 0
    PanSE 2, 0, EFFECT_VM_DEFENDER, EFFECT_VM_ATTACKER, 0, 30, 0, 0
    SetYield TRUE
    EmitterMove 520, 0, 2, EFFECT_VM_EMIT_DEFENDER, EFFECT_VM_EMIT_ATTACKER, 0x2000, 0x2e000, 0x4000, 0x1000, 0x1000, 0
    WaitFrames 6
    CameraMovePreset 1, 9, 10, 0, 6
    WaitFrames 40
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 2, 0x4cd, -0x4cd, 4, 1, 1
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, FALSE
    CameraMovePreset 1, 8, 10, 0, 6
    Wait EFFECT_VM_WAIT_ALL
    End
