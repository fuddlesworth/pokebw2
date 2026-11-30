#include "asm/field_script.inc"

    MapScript MAP_SCRIPT_ON_ZONE_INIT, SCRIPT_ID(AspertiaCity_Init_Setup)
    MapScript MAP_SCRIPT_ON_ZONE_RELOAD, SCRIPT_ID(AspertiaCity_Init_PlaceActors)
    MapScriptConditions AspertiaCity_MapScriptConditions
    MapScriptsEnd

AspertiaCity_MapScriptConditions:
    MapScriptCondition EVENT_WORK_ASPERTIA_CITY_BIANCA_INTRO_STATE, 6, SCRIPT_ID(AspertiaCity_Init_RunningShoesFromMom)
    MapScriptCondition EVENT_WORK_ASPERTIA_CITY_BIANCA_CHEREN_REUNION_STATE, 2, SCRIPT_ID(AspertiaCity_Init_BiancaCherenReunion)
    MapScriptCondition EVENT_WORK_CAVE_OF_BEING_LAKE_TRIO_STATE, 1, SCRIPT_ID(AspertiaCity_Init_SisterPurrloin)
    MapScriptConditionsEnd
