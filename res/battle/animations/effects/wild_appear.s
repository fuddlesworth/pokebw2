// Effect BATTLE_VIEW_EFFECT_WILD_APPEAR (0x231): member 0 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant WildAppear

WildAppear:
    SetYield FALSE
    CameraMovePreset 0, 1, 0, 0, 0
    CameraRotate 0, 0, -8192, 0, 0, 0
    IfPokemonExists 1, FALSE, WildAppear_0096
    MultiCellSpritePaletteFade 1, 12, 12, 0, 0

WildAppear_0096:
    IfPokemonExists 3, FALSE, WildAppear_00BA
    MultiCellSpritePaletteFade 3, 12, 12, 0, 0

WildAppear_00BA:
    IfPokemonExists 5, FALSE, WildAppear_00DE
    MultiCellSpritePaletteFade 5, 12, 12, 0, 0

WildAppear_00DE:
    IfPokemonExists 7, FALSE, WildAppear_0102
    MultiCellSpritePaletteFade 7, 12, 12, 0, 0

WildAppear_0102:
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    CameraRotate 1, 0, 8192, 20, 0, 10
    Wait EFFECT_VM_WAIT_CAMERA
    IfPokemonExists 1, FALSE, WildAppear_0170
    MultiCellSpritePaletteFade 1, 12, 0, 1, 0
    PlayCry 1, 0x80000000, 0, 0, 0, 0, 0

WildAppear_0170:
    IfPokemonExists 3, FALSE, WildAppear_01B2
    MultiCellSpritePaletteFade 3, 12, 0, 1, 0
    PlayCry 3, 0x80000000, 0, 0, 0, 0, 0

WildAppear_01B2:
    IfPokemonExists 5, FALSE, WildAppear_01F4
    MultiCellSpritePaletteFade 5, 12, 0, 1, 0
    PlayCry 5, 0x80000000, 0, 0, 0, 0, 0

WildAppear_01F4:
    IfPokemonExists 7, FALSE, WildAppear_0236
    MultiCellSpritePaletteFade 7, 12, 0, 1, 0
    PlayCry 7, 0x80000000, 0, 0, 0, 0, 0

WildAppear_0236:
    CameraMovePreset 1, 8, 20, 0, 20
    Wait EFFECT_VM_WAIT_CAMERA
    Wait EFFECT_VM_WAIT_MULTI_CELL_SPRITE
    Wait EFFECT_VM_WAIT_CRY
    IfPokemonExists 1, FALSE, WildAppear_02D2
    IfVarConst EFFECT_VM_VAR_FAMOUS + 1, EFFECT_VM_CMP_EQ, FALSE, WildAppear_0292
    Call BATTLE_VIEW_EFFECT_POKESTAR_FAME_SPARKLE, 1, 1
    Jump WildAppear_02D2

WildAppear_0292:
    IfVarConst EFFECT_VM_VAR_RARE + 1, EFFECT_VM_CMP_EQ, FALSE, WildAppear_02B2
    Call BATTLE_VIEW_EFFECT_SHINY_SPARKLE, 1, 1

WildAppear_02B2:
    IfVarConst EFFECT_VM_VAR_N_POKEMON + 1, EFFECT_VM_CMP_EQ, FALSE, WildAppear_02D2
    Call BATTLE_VIEW_EFFECT_N_POKEMON_SPARKLE, 1, 1

WildAppear_02D2:
    IfPokemonExists 3, FALSE, WildAppear_0346
    IfVarConst EFFECT_VM_VAR_FAMOUS + 3, EFFECT_VM_CMP_EQ, FALSE, WildAppear_0306
    Call BATTLE_VIEW_EFFECT_POKESTAR_FAME_SPARKLE, 3, 3
    Jump WildAppear_0346

WildAppear_0306:
    IfVarConst EFFECT_VM_VAR_RARE + 3, EFFECT_VM_CMP_EQ, FALSE, WildAppear_0326
    Call BATTLE_VIEW_EFFECT_SHINY_SPARKLE, 3, 3

WildAppear_0326:
    IfVarConst EFFECT_VM_VAR_N_POKEMON + 3, EFFECT_VM_CMP_EQ, FALSE, WildAppear_0346
    Call BATTLE_VIEW_EFFECT_N_POKEMON_SPARKLE, 3, 3

WildAppear_0346:
    IfPokemonExists 5, FALSE, WildAppear_03BA
    IfVarConst EFFECT_VM_VAR_FAMOUS + 5, EFFECT_VM_CMP_EQ, FALSE, WildAppear_037A
    Call BATTLE_VIEW_EFFECT_POKESTAR_FAME_SPARKLE, 5, 5
    Jump WildAppear_03BA

WildAppear_037A:
    IfVarConst EFFECT_VM_VAR_RARE + 5, EFFECT_VM_CMP_EQ, FALSE, WildAppear_039A
    Call BATTLE_VIEW_EFFECT_SHINY_SPARKLE, 5, 5

WildAppear_039A:
    IfVarConst EFFECT_VM_VAR_N_POKEMON + 5, EFFECT_VM_CMP_EQ, FALSE, WildAppear_03BA
    Call BATTLE_VIEW_EFFECT_N_POKEMON_SPARKLE, 5, 5

WildAppear_03BA:
    IfPokemonExists 7, FALSE, WildAppear_042E
    IfVarConst EFFECT_VM_VAR_FAMOUS + 7, EFFECT_VM_CMP_EQ, FALSE, WildAppear_03EE
    Call BATTLE_VIEW_EFFECT_POKESTAR_FAME_SPARKLE, 7, 7
    Jump WildAppear_042E

WildAppear_03EE:
    IfVarConst EFFECT_VM_VAR_RARE + 7, EFFECT_VM_CMP_EQ, FALSE, WildAppear_040E
    Call BATTLE_VIEW_EFFECT_SHINY_SPARKLE, 7, 7

WildAppear_040E:
    IfVarConst EFFECT_VM_VAR_N_POKEMON + 7, EFFECT_VM_CMP_EQ, FALSE, WildAppear_042E
    Call BATTLE_VIEW_EFFECT_N_POKEMON_SPARKLE, 7, 7

WildAppear_042E:
    Wait EFFECT_VM_WAIT_PARTICLES
    End
    .balign 4
