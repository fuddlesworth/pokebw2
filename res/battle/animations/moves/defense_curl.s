// MOVE_DEFENSE_CURL's animation: member 111 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant DefenseCurl

DefenseCurl:
    CameraMovePreset 1, 9, 16, 0, 8
    Wait EFFECT_VM_WAIT_ALL
    ParticleLoad 280
    EmitterAdd 280, 0, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 280, 1, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 280, 2, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 280, 3, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, TRUE
    SetYield FALSE
    PlaySE SEQ_SE_W099_01, 2, EFFECT_VM_ATTACKER, 0, 300, 120, 0, 0, 0
    PlaySE SEQ_SE_DUMMY5, 2, EFFECT_VM_ATTACKER, 80, 0, 0, 0, 0, 0
    MoveSE 2, 0, 0, 0, 1000, 0, 80, 0, 0
    PlaySE SEQ_SE_DECIDE3, 1, EFFECT_VM_ATTACKER, 60, 0, 120, 0, 0, 0
    SetYield TRUE
    WaitFrames 6
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 2, 0x19a, -0x19a, 9, 1, 1
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 8, 16, 0, 8
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, FALSE
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
