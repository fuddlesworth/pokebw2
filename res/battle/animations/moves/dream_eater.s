// MOVE_DREAM_EATER's animation: member 138 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant DreamEater

DreamEater:
    CameraMovePreset 1, 14, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    PaletteFade 4, 0, 12, 0, 0
    SetYield FALSE
    PlaySE SEQ_SE_W054_01, 1, EFFECT_VM_DEFENDER, 0, 0, 120, 0, 0, 0
    MoveSE 1, 0, 0, -1000, 2000, 0, 100, 0, 0
    PlaySE SEQ_SE_W054_01, 2, EFFECT_VM_DEFENDER, 10, 0, 90, 0, 0, 0
    MoveSE 2, 0, 0, -1000, 2000, 0, 100, 0, 0
    PanSE 1, 0, EFFECT_VM_DEFENDER, EFFECT_VM_ATTACKER, 0, 70, 0, 0
    PanSE 2, 0, EFFECT_VM_DEFENDER, EFFECT_VM_ATTACKER, 0, 70, 0, 0
    SetYield TRUE
    SetYield FALSE
    PlaySE SEQ_SE_W112_02, 1, EFFECT_VM_ATTACKER, 120, 0, 120, 0, 0, 0
    SetYield TRUE
    ParticleLoad 307
    EmitterAddOrtho 307, 0, EFFECT_VM_EMIT_DEFENDER, EFFECT_VM_EMIT_ATTACKER, 0, 0xb33, 0, 0x800, 0x1000, 0x800, 0x1000
    WaitFrames 40
    EmitterAddOrtho 307, 1, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0x1000, 0, 0x800, 0x1000, 0x800, 0x1000
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 0, 12, 0, 0x7fff
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 12, 0, 0, 0x7fff
    Wait EFFECT_VM_WAIT_ALL
    PaletteFade 4, 12, 0, 0, 0
    CameraMovePreset 1, 17, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    End
