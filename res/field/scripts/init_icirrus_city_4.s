#include "asm/field_script.inc"

    MapScriptConditions IcirrusCity4_MapScriptConditions
    MapScript 2, SCRIPT_ID(IcirrusCity4_Init_Daily)
    MapScript 4, SCRIPT_ID(IcirrusCity4_Init_Position)
    MapScriptsEnd

IcirrusCity4_MapScriptConditions:
    MapScriptCondition EVENT_WORK_0x4000, 1, SCRIPT_ID(IcirrusCity4_Init_TvShow)
    MapScriptConditionsEnd
