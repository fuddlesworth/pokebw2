#include "asm/field_script.inc"

    MapScript MAP_SCRIPT_ON_ZONE_INIT, SCRIPT_ID(HumilauCity_Init_Flags)
    MapScript MAP_SCRIPT_ON_ZONE_RELOAD, SCRIPT_ID(HumilauCity_Init_Actors)
    MapScriptConditions HumilauCity_MapScriptConditions
    MapScriptsEnd

HumilauCity_MapScriptConditions:
    MapScriptCondition EVENT_WORK_HUMILAU_CITY_MARLON_TALK_STATE, 1, SCRIPT_ID(HumilauCity_Init_MarlonTalk)
    MapScriptConditionsEnd
