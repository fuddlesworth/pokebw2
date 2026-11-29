// MOVE_SLEEP_TALK's animation: member 214 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant SleepTalk

SleepTalk:
    CameraMovePreset 1, 9, 16, 0, 8
    Wait EFFECT_VM_WAIT_CAMERA
    SetYield FALSE
    PlaySE SEQ_SE_W123_01, 1, EFFECT_VM_ATTACKER, 0, 0, 115, 0, 0, 0
    PlaySE SEQ_SE_W095_02, 2, EFFECT_VM_ATTACKER, 10, 0, 120, 0, 0, 0
    SetYield TRUE
    ParticleLoad 384
    EmitterAdd 384, 0, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 384, 1, EFFECT_VM_EMIT_ATTACKER, EFFECT_VM_EMIT_DEFENDER, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 8, 16, 0, 8
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
