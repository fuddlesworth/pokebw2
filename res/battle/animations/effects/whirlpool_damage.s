// Effect BATTLE_VIEW_EFFECT_WHIRLPOOL_DAMAGE (0x27b): member 74 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant WhirlpoolDamage

WhirlpoolDamage:
    IfVarConst EFFECT_VM_VAR_ATTACKER_VANISH, EFFECT_VM_CMP_EQ, TRUE, WhirlpoolDamage_0290
    CameraMovePreset 1, 15, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    PaletteFade 4, 0, 12, 0, 0
    LoadBg 144
    Wait EFFECT_VM_WAIT_ALL
    PaletteFade 3, 12, 0, 3, 0
    SetVanish 2, 0
    SetVanish 0, 1
    SetVanish 1, 1
    Wait EFFECT_VM_WAIT_BG
    BgMove 1, 60, 0, 120, 0, 0
    ParticleLoad 420
    SetYield FALSE
    PlaySE SEQ_SE_BE_SE_037, 1, EFFECT_VM_ATTACKER, 0, 0, 127, 0, 0, 0
    SetYield TRUE
    EmitterAddOrtho 420, 0, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0x2000, 0, 0x800, 0x1000, 0x800, 0x1000
    EmitterAddOrtho 420, 1, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0x2000, 0, 0x800, 0x1000, 0x800, 0x1000
    EmitterAddOrtho 420, 2, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0x2000, 0, 0x800, 0x1000, 0x800, 0x1000
    EmitterAddOrtho 420, 3, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0x2000, 0, 0x800, 0x1000, 0x800, 0x1000
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 0, 12, 2, 0x514a
    MultiCellSpriteCircle EFFECT_VM_ATTACKER, 2, 0, 0x333, 0x333, 0xa000, 0, 0x8000, 0
    WaitFrames 20
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 12, 0, 2, 0x514a
    Wait EFFECT_VM_WAIT_PARTICLES
    PaletteFade 3, 0, 12, 2, 0
    SetVanish 0, 0
    SetVanish 1, 0
    PaletteFade 2, 12, 0, 2, 0
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 17, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL

WhirlpoolDamage_0290:
    End
    .balign 4
