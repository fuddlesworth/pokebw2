#include "asm/field_script.inc"

    MapScript MAP_SCRIPT_ON_ZONE_INIT, SCRIPT_ID(PokestarStudios_Global_InitFlags)
    MapScript MAP_SCRIPT_ON_ZONE_RELOAD, SCRIPT_ID(PokestarStudios_Global_InitPosition)
    MapScriptConditions PokestarStudios3_MapScriptConditions
    MapScriptsEnd

PokestarStudios3_MapScriptConditions:
    MapScriptCondition EVENT_WORK_LOCAL_01, 1, SCRIPT_ID(PokestarStudios_Global_InitMedal)
    MapScriptConditionsEnd
