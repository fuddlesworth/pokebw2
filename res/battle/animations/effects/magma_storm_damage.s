// Effect BATTLE_VIEW_EFFECT_MAGMA_STORM_DAMAGE (0x279): member 72 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant MagmaStormDamage

MagmaStormDamage:
    IfVarConst EFFECT_VM_VAR_ATTACKER_VANISH, EFFECT_VM_CMP_EQ, TRUE, MagmaStormDamage_04B0
    CameraMovePreset 1, 15, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    LoadBg 189
    SetVanish 2, 0
    PaletteFade 4, 0, 16, 1, 0
    Wait EFFECT_VM_WAIT_ALL
    SetVanish 0, 1
    SetVanish 1, 1
    PaletteFade 3, 13, 0, 1, 0
    BgMove 4, 0, 24, 180, 0, 0
    MultiCellSpriteSetValue EFFECT_VM_ALL, 1
    ParticleLoad 643
    SetYield FALSE
    PlaySE SEQ_SE_BE_SE_033, 1, EFFECT_VM_ATTACKER, 0, 0, 127, 0, 0, 0
    SetYield TRUE
    OrbitEmittersAlt 643, 1, 1, 0x2000, 0x2000, 0, 60, 0, 3, 0
    OrbitEmittersAlt 643, 2, 1, 0x2000, 0x2000, 0, 60, 0, 3, 0
    OrbitEmittersAlt 643, 0, 1, 0x2000, 0x2000, 0, 60, 0, 3, 0
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, FALSE
    WaitFrames 16
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 2, -0x19a, 0x19a, 4, 2, 6
    OrbitEmittersAlt 643, 1, 1, 0x2000, 0x2000, 0, 60, 0, 3, 0
    OrbitEmittersAlt 643, 2, 1, 0x2000, 0x2000, 0, 60, 0, 3, 0
    OrbitEmittersAlt 643, 0, 1, 0x2000, 0x2000, 0, 60, 0, 3, 0
    WaitFrames 16
    OrbitEmittersAlt 643, 1, 1, 0x2000, 0x2000, 0, 60, 0, 3, 0
    OrbitEmittersAlt 643, 2, 1, 0x2000, 0x2000, 0, 60, 0, 3, 0
    OrbitEmittersAlt 643, 0, 1, 0x2000, 0x2000, 0, 60, 0, 3, 0
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 0, 10, 1, 0x1f
    WaitFrames 16
    OrbitEmittersAlt 643, 1, 1, 0x2000, 0x2000, 0, 60, 0, 3, 0
    OrbitEmittersAlt 643, 2, 1, 0x2000, 0x2000, 0, 60, 0, 3, 0
    OrbitEmittersAlt 643, 0, 1, 0x2000, 0x2000, 0, 60, 0, 3, 0
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 10, 0, 1, 0x1f
    WaitFrames 16
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 0, 10, 1, 0x1f
    OrbitEmittersAlt 643, 1, 1, 0x2000, 0x2000, 0, 60, 0, 3, 0
    OrbitEmittersAlt 643, 2, 1, 0x2000, 0x2000, 0, 60, 0, 3, 0
    OrbitEmittersAlt 643, 0, 1, 0x2000, 0x2000, 0, 60, 0, 3, 0
    Wait EFFECT_VM_WAIT_PARTICLES
    PaletteFade 3, 0, 16, 1, 0
    Wait EFFECT_VM_WAIT_ALL
    PaletteFade 2, 16, 0, 0, 0
    SetVanish 0, 0
    SetVanish 1, 0
    SetVanish 2, 1
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 10, 0, 1, 0x1f
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, FALSE
    MultiCellSpriteSetValue EFFECT_VM_ALL, 0
    CameraMovePreset 1, 17, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL

MagmaStormDamage_04B0:
    End
    .balign 4
