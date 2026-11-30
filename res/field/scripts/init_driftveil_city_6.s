#include "asm/field_script.inc"

    MapScript MAP_SCRIPT_ON_ZONE_INIT, SCRIPT_ID(DriftveilCity6_Init_Setup)
    MapScriptConditions DriftveilCity6_MapScriptConditions
    MapScriptsEnd

DriftveilCity6_MapScriptConditions:
    MapScriptCondition EVENT_WORK_DRIFTVEIL_CITY_6_POKEMON_LEAVE_STATE, 2, SCRIPT_ID(DriftveilCity6_Init_PokemonLeave)
    MapScriptConditionsEnd
    .byte 0x00
    .byte 0x00
