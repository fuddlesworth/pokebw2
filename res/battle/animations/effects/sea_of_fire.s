// Effect BATTLE_VIEW_EFFECT_SEA_OF_FIRE (0x28e): member 93 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant SeaOfFire

SeaOfFire:
    CameraMove 2, 0x3000, 0, 0x6000, 0, 0, 0, 32, 0, 28
    PaletteFade 4, 0, 10, 1, 31
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, TRUE
    SetYield FALSE
    PlaySE SEQ_SE_BE_SE_016, 1, EFFECT_VM_ATTACKER, 0, 0, 127, 0, 0, 0
    PlaySE SEQ_SE_BE_SE_016, 2, EFFECT_VM_ATTACKER, 20, 0, 127, 0, 0, 0
    SetYield TRUE
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 0, 10, 1, 0x1f
    ParticleLoad 160
    EmitterAdd 160, 0, EFFECT_VM_EMIT_ATTACKER, 8, 0x1000, 0, 0, 0x3000, 0x1000, 0x1800, 0x1000
    EmitterAdd 160, 1, EFFECT_VM_EMIT_ATTACKER, 8, 0x1000, 0, 0, 0x3000, 0x1000, 0x1800, 0x1000
    WaitFrames 40
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 10, 0, 1, 0x1f
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, FALSE
    CameraMovePreset 1, 8, 16, 0, 12
    PaletteFade 4, 10, 0, 1, 31
    Wait EFFECT_VM_WAIT_ALL
    End
