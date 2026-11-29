// Effect BATTLE_VIEW_EFFECT_FIRST + 0 (0x231): member 0 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant Effect000

Effect000:
    SetYield FALSE
    CameraMovePreset 0, 1, 0, 0, 0
    CameraRotate 0, 0, -8192, 0, 0, 0
    IfPokemonExists 1, FALSE, Effect000_0096
    MultiCellSpritePaletteFade 1, 12, 12, 0, 0

Effect000_0096:
    IfPokemonExists 3, FALSE, Effect000_00BA
    MultiCellSpritePaletteFade 3, 12, 12, 0, 0

Effect000_00BA:
    IfPokemonExists 5, FALSE, Effect000_00DE
    MultiCellSpritePaletteFade 5, 12, 12, 0, 0

Effect000_00DE:
    IfPokemonExists 7, FALSE, Effect000_0102
    MultiCellSpritePaletteFade 7, 12, 12, 0, 0

Effect000_0102:
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    CameraRotate 1, 0, 8192, 20, 0, 10
    Wait EFFECT_VM_WAIT_CAMERA
    IfPokemonExists 1, FALSE, Effect000_0170
    MultiCellSpritePaletteFade 1, 12, 0, 1, 0
    PlayCry 1, 0x80000000, 0, 0, 0, 0, 0

Effect000_0170:
    IfPokemonExists 3, FALSE, Effect000_01B2
    MultiCellSpritePaletteFade 3, 12, 0, 1, 0
    PlayCry 3, 0x80000000, 0, 0, 0, 0, 0

Effect000_01B2:
    IfPokemonExists 5, FALSE, Effect000_01F4
    MultiCellSpritePaletteFade 5, 12, 0, 1, 0
    PlayCry 5, 0x80000000, 0, 0, 0, 0, 0

Effect000_01F4:
    IfPokemonExists 7, FALSE, Effect000_0236
    MultiCellSpritePaletteFade 7, 12, 0, 1, 0
    PlayCry 7, 0x80000000, 0, 0, 0, 0, 0

Effect000_0236:
    CameraMovePreset 1, 8, 20, 0, 20
    Wait EFFECT_VM_WAIT_CAMERA
    Wait EFFECT_VM_WAIT_MULTI_CELL_SPRITE
    Wait EFFECT_VM_WAIT_CRY
    IfPokemonExists 1, FALSE, Effect000_02D2
    IfVarConst EFFECT_VM_VAR_FAMOUS + 1, EFFECT_VM_CMP_EQ, FALSE, Effect000_0292
    Call BATTLE_VIEW_EFFECT_FIRST + 114, 1, 1
    Jump Effect000_02D2

Effect000_0292:
    IfVarConst EFFECT_VM_VAR_RARE + 1, EFFECT_VM_CMP_EQ, FALSE, Effect000_02B2
    Call BATTLE_VIEW_EFFECT_FIRST + 47, 1, 1

Effect000_02B2:
    IfVarConst EFFECT_VM_VAR_N_POKEMON + 1, EFFECT_VM_CMP_EQ, FALSE, Effect000_02D2
    Call BATTLE_VIEW_EFFECT_FIRST + 98, 1, 1

Effect000_02D2:
    IfPokemonExists 3, FALSE, Effect000_0346
    IfVarConst EFFECT_VM_VAR_FAMOUS + 3, EFFECT_VM_CMP_EQ, FALSE, Effect000_0306
    Call BATTLE_VIEW_EFFECT_FIRST + 114, 3, 3
    Jump Effect000_0346

Effect000_0306:
    IfVarConst EFFECT_VM_VAR_RARE + 3, EFFECT_VM_CMP_EQ, FALSE, Effect000_0326
    Call BATTLE_VIEW_EFFECT_FIRST + 47, 3, 3

Effect000_0326:
    IfVarConst EFFECT_VM_VAR_N_POKEMON + 3, EFFECT_VM_CMP_EQ, FALSE, Effect000_0346
    Call BATTLE_VIEW_EFFECT_FIRST + 98, 3, 3

Effect000_0346:
    IfPokemonExists 5, FALSE, Effect000_03BA
    IfVarConst EFFECT_VM_VAR_FAMOUS + 5, EFFECT_VM_CMP_EQ, FALSE, Effect000_037A
    Call BATTLE_VIEW_EFFECT_FIRST + 114, 5, 5
    Jump Effect000_03BA

Effect000_037A:
    IfVarConst EFFECT_VM_VAR_RARE + 5, EFFECT_VM_CMP_EQ, FALSE, Effect000_039A
    Call BATTLE_VIEW_EFFECT_FIRST + 47, 5, 5

Effect000_039A:
    IfVarConst EFFECT_VM_VAR_N_POKEMON + 5, EFFECT_VM_CMP_EQ, FALSE, Effect000_03BA
    Call BATTLE_VIEW_EFFECT_FIRST + 98, 5, 5

Effect000_03BA:
    IfPokemonExists 7, FALSE, Effect000_042E
    IfVarConst EFFECT_VM_VAR_FAMOUS + 7, EFFECT_VM_CMP_EQ, FALSE, Effect000_03EE
    Call BATTLE_VIEW_EFFECT_FIRST + 114, 7, 7
    Jump Effect000_042E

Effect000_03EE:
    IfVarConst EFFECT_VM_VAR_RARE + 7, EFFECT_VM_CMP_EQ, FALSE, Effect000_040E
    Call BATTLE_VIEW_EFFECT_FIRST + 47, 7, 7

Effect000_040E:
    IfVarConst EFFECT_VM_VAR_N_POKEMON + 7, EFFECT_VM_CMP_EQ, FALSE, Effect000_042E
    Call BATTLE_VIEW_EFFECT_FIRST + 98, 7, 7

Effect000_042E:
    Wait EFFECT_VM_WAIT_PARTICLES
    End
    .balign 4
