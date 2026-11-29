// MOVE_EXTRASENSORY's animation: member 326 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant Extrasensory

Extrasensory:
    CameraMovePreset 1, 14, 24, 0, 0
    PaletteFade 4, 0, 12, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_W048_01, 1, EFFECT_VM_ATTACKER, 0, 0, 60, 0, 0, 0
    PlaySE SEQ_SE_DUMMY5, 1, EFFECT_VM_ATTACKER, 60, 0, 0, 0, 0, 0
    MoveSE 1, 0, 1, 120, 0, 30, 30, 0, 0
    PlaySE SEQ_SE_W103_01, 2, EFFECT_VM_ATTACKER, 0, 0, 127, 0, 0, 0
    SetYield TRUE
    ParticleLoad 500
    EmitterAddOrtho 500, 0, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0x2000, 0, 0x800, 0x1000, 0x800, 0x1000
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_W253_02, 1, EFFECT_VM_DEFENDER, 0, 0, 127, 0, 0, 0
    PlaySE SEQ_SE_W307_05, 2, EFFECT_VM_ATTACKER, 60, 500, 127, 0, 0, 0
    SetYield TRUE
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    MultiCellSpriteMoveXY EFFECT_VM_DEFENDER, 2, 0x800, 0, 2, 0, 10
    Wait EFFECT_VM_WAIT_ALL
    WaitFrames 20
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 2, 0x333, 0x333, 1, 0, 20
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    PaletteFade 4, 12, 0, 0, 0
    CameraMovePreset 1, 17, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    End
