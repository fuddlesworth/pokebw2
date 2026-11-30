#include "asm/field_script.inc"

    MapScriptConditions IcirrusCity4_MapScriptConditions
    MapScript MAP_SCRIPT_ON_ZONE_INIT, SCRIPT_ID(IcirrusCity4_Init_Daily)
    MapScript MAP_SCRIPT_ON_ZONE_RELOAD, SCRIPT_ID(IcirrusCity4_Init_Position)
    MapScriptsEnd

IcirrusCity4_MapScriptConditions:
    MapScriptCondition EVENT_WORK_LOCAL_00, 1, SCRIPT_ID(IcirrusCity4_Init_TvShow)
    MapScriptConditionsEnd
