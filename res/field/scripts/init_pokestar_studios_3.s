#include "asm/field_script.inc"

    MapScript 2, SCRIPT_ID(PokestarStudios_Global_InitFlags)
    MapScript 4, SCRIPT_ID(PokestarStudios_Global_InitPosition)
    MapScriptConditions PokestarStudios3_MapScriptConditions
    MapScriptsEnd

PokestarStudios3_MapScriptConditions:
    MapScriptCondition EVENT_WORK_0x4001, 1, SCRIPT_ID(PokestarStudios_Global_InitMedal)
    MapScriptConditionsEnd
