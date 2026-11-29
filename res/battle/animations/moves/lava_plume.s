// MOVE_LAVA_PLUME's animation: member 436 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant LavaPlume

LavaPlume:
    CameraMovePreset 1, 14, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_W121_01, 1, EFFECT_VM_DEFENDER, 0, 200, 120, 0, 0, 0
    PlaySE SEQ_SE_W307_01, 2, EFFECT_VM_ATTACKER, 0, 0, 120, 0, 0, 0
    MoveSE 2, 0, 1, 120, 0, 20, 50, 0, 0
    PlaySE SEQ_SE_DUMMY5, 2, EFFECT_VM_PAN_CENTER, 40, 0, 0, 0, 0, 0
    PanSE 1, 0, EFFECT_VM_ATTACKER, EFFECT_VM_DEFENDER, 0, 60, 0, 0
    PanSE 2, 0, EFFECT_VM_ATTACKER, EFFECT_VM_DEFENDER, 0, 60, 0, 0
    SetYield TRUE
    SetYield FALSE
    PlaySE SEQ_SE_W157_04, 3, EFFECT_VM_DEFENDER, 45, 0, 50, 0, 0, 0
    PlaySE SEQ_SE_W464_01, 1, EFFECT_VM_DEFENDER, 45, 0, 127, 0, 0, 0
    SetYield TRUE
    ParticleLoad 615
    EmitterAddOrtho 615, 0, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0x2000, 0, 0x800, 0x1000, 0x800, 0x1000
    EmitterAddOrtho 615, 1, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0x2000, 0, 0x800, 0x1000, 0x800, 0x1000
    EmitterAddOrtho 615, 2, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0x2000, 0, 0x800, 0x1000, 0x800, 0x1000
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    WaitFrames 40
    MultiCellSpriteMoveXY EFFECT_VM_DEFENDER, 2, 0x4cd, 0, 2, 1, 4
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 0, 13, 2, 0x1f
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 13, 0, 2, 0x1f
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    CameraMovePreset 1, 17, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    End
