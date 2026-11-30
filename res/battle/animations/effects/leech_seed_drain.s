// Effect BATTLE_VIEW_EFFECT_LEECH_SEED_DRAIN (0x275): member 68 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant LeechSeedDrain

LeechSeedDrain:
    IfVarConst EFFECT_VM_VAR_ATTACKER_VANISH, EFFECT_VM_CMP_EQ, TRUE, LeechSeedDrain_02CA
    CameraMovePreset 1, 14, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    PaletteFade 2, 0, 6, 6, 0
    ParticleLoad 236
    SetYield FALSE
    PlaySE SEQ_SE_BE_SE_029, 1, EFFECT_VM_DEFENDER, 0, -800, 100, 0, 0, 0
    PlaySE SEQ_SE_BE_SE_029, 2, EFFECT_VM_DEFENDER, 10, -600, 80, 0, 0, 0
    PlaySE SEQ_SE_BE_SE_029, 1, EFFECT_VM_DEFENDER, 20, -400, 70, 0, 0, 0
    PlaySE SEQ_SE_BE_SE_029, 2, EFFECT_VM_DEFENDER, 30, -200, 60, 0, 0, 0
    PlaySE SEQ_SE_BE_SE_029, 1, EFFECT_VM_DEFENDER, 40, -100, 50, 0, 0, 0
    PlaySE SEQ_SE_BE_SE_029, 2, EFFECT_VM_DEFENDER, 45, 0, 40, 0, 0, 0
    PanSE 1, 0, EFFECT_VM_DEFENDER, EFFECT_VM_ATTACKER, 0, 49, 0, 0
    PanSE 2, 0, EFFECT_VM_DEFENDER, EFFECT_VM_ATTACKER, 0, 49, 0, 0
    SetYield TRUE
    IfVarVar EFFECT_VM_VAR_ATTACKER, EFFECT_VM_CMP_EQ, EFFECT_VM_VAR_DEFENDER, LeechSeedDrain_01FA
    EmitterAddOrtho 236, 0, EFFECT_VM_EMIT_DEFENDER, EFFECT_VM_EMIT_ATTACKER, 0, 0xc00, 0, 0x800, 0x1000, 0x800, 0x1000

LeechSeedDrain_01FA:
    WaitFrames 40
    SetYield FALSE
    PlaySE SEQ_SE_BE_SE_030, 1, EFFECT_VM_ATTACKER, 5, 0, 127, 0, 0, 0
    SetYield TRUE
    EmitterAddOrtho 236, 1, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0x2000, 0, 0x800, 0x1000, 0x800, 0x1000
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 0, 10, 2, 0x7fff
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 10, 0, 2, 0x7fff
    PaletteFade 2, 6, 0, 6, 1023
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 17, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL

LeechSeedDrain_02CA:
    End
