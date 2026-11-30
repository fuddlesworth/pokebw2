#include "asm/field_script.inc"

    MapScript 2, SCRIPT_ID(HumilauCity_Init_Flags)
    MapScript 4, SCRIPT_ID(HumilauCity_Init_Actors)
    MapScriptConditions HumilauCity_MapScriptConditions
    MapScriptsEnd

HumilauCity_MapScriptConditions:
    MapScriptCondition EVENT_WORK_HUMILAU_CITY_MARLON_TALK_STATE, 1, SCRIPT_ID(HumilauCity_Init_MarlonTalk)
    MapScriptConditionsEnd
