// MOVE_BLAZE_KICK's animation: member 299 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant BlazeKick

BlazeKick:
    MultiCellSpriteSetValue EFFECT_VM_ALL, 1
    CameraMovePreset 1, 11, 16, 0, 8
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_W027_01, 1, EFFECT_VM_DEFENDER, 0, -500, 127, 0, 0, 0
    MoveSE 1, 0, 0, -1000, 0, 0, 30, 0, 0
    PanSE 1, 0, EFFECT_VM_ATTACKER, EFFECT_VM_DEFENDER, 0, 30, 0, 0
    SetYield TRUE
    SetYield FALSE
    PlaySE SEQ_SE_W001_01, 1, EFFECT_VM_DEFENDER, 35, 0, 120, 0, 0, 0
    PlaySE SEQ_SE_W307_02, 2, EFFECT_VM_DEFENDER, 35, 0, 120, 0, 0, 0
    PlaySE SEQ_SE_W001_01, 1, EFFECT_VM_DEFENDER, 45, 0, 60, 0, 0, 0
    PlaySE SEQ_SE_W001_01, 1, EFFECT_VM_DEFENDER, 55, 0, 20, 0, 0, 0
    PlaySE SEQ_SE_W001_01, 1, EFFECT_VM_DEFENDER, 65, 0, 10, 0, 0, 0
    PlaySE SEQ_SE_W307_02, 2, EFFECT_VM_DEFENDER, 45, 0, 60, 0, 0, 0
    PlaySE SEQ_SE_W307_02, 2, EFFECT_VM_DEFENDER, 55, 0, 30, 0, 0, 0
    PlaySE SEQ_SE_W307_02, 2, EFFECT_VM_DEFENDER, 65, 0, 10, 0, 0, 0
    SetYield TRUE
    MultiCellSpriteMoveXY EFFECT_VM_ATTACKER, 2, 0x1000, 0, 6, 1, 3
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    ParticleLoad 469
    EmitterAdd 469, 3, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x800, 0x1000
    EmitterAdd 469, 4, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x800, 0x1000
    WaitFrames 5
    EmitterAdd 469, 2, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 469, 1, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0xccd, 0x1000
    EmitterAdd 469, 0, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 20
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 2, 0x666, -0x666, 3, 0, 6
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetValue EFFECT_VM_ALL, 0
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    CameraMovePreset 1, 8, 16, 0, 8
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
