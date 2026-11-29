// MOVE_HELPING_HAND's animation: member 270 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant HelpingHand

HelpingHand:
    CameraMovePreset 1, 9, 16, 0, 12
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, TRUE
    SetYield FALSE
    PlaySE SEQ_SE_W003_01, 1, EFFECT_VM_ATTACKER, 20, 0, 120, 0, 0, 0
    SetYield TRUE
    ParticleLoad 440
    EmitterAdd 440, 0, EFFECT_VM_EMIT_ATTACKER, 8, 0x3000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 440, 1, EFFECT_VM_EMIT_ATTACKER, 8, 0x3000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 440, 6, EFFECT_VM_EMIT_ATTACKER, 8, 0x3000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    MultiCellSpriteMoveXY EFFECT_VM_ATTACKER, 2, 0x1000, 0, 6, 0, 1
    WaitFrames 20
    SetYield FALSE
    PlaySE SEQ_SE_W003_01, 1, EFFECT_VM_ATTACKER, 20, 0, 120, 0, 0, 0
    SetYield TRUE
    EmitterAdd 440, 3, EFFECT_VM_EMIT_ATTACKER, 8, 0x3000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 440, 4, EFFECT_VM_EMIT_ATTACKER, 8, 0x3000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 440, 6, EFFECT_VM_EMIT_ATTACKER, 8, 0x3000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    MultiCellSpriteMoveXY EFFECT_VM_ATTACKER, 2, 0x1000, 0, 6, 0, 1
    WaitFrames 20
    SetYield FALSE
    PlaySE SEQ_SE_W003_01, 1, EFFECT_VM_ATTACKER, 20, 0, 120, 0, 0, 0
    SetYield TRUE
    EmitterAdd 440, 5, EFFECT_VM_EMIT_ATTACKER, 8, 0x3000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 440, 2, EFFECT_VM_EMIT_ATTACKER, 8, 0x3000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 440, 6, EFFECT_VM_EMIT_ATTACKER, 8, 0x3000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    MultiCellSpriteMoveXY EFFECT_VM_ATTACKER, 2, 0x1000, 0, 6, 0, 1
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 8, 16, 0, 12
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, FALSE
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
