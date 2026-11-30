#include "asm/field_script.inc"

    MapScript MAP_SCRIPT_ON_ZONE_INIT, SCRIPT_ID(OpelucidCity_Init_Setup)
    MapScript MAP_SCRIPT_ON_ZONE_RELOAD, SCRIPT_ID(OpelucidCity_Init_PlaceNpcs)
    MapScriptConditions OpelucidCity_MapScriptConditions
    MapScript MAP_SCRIPT_ON_ZONE_NEW_LOAD, SCRIPT_ID(OpelucidCity_Init_Type3)
    MapScriptsEnd

OpelucidCity_MapScriptConditions:
    MapScriptCondition EVENT_WORK_OPELUCID_CITY_DRAYDEN_GUIDE_STATE, 1, SCRIPT_ID(OpelucidCity_Init_DraydenGuide)
    MapScriptCondition EVENT_WORK_OPELUCID_CITY_RETURN_TO_GYM_STATE, 2, SCRIPT_ID(OpelucidCity_Init_ReturnToGym)
    MapScriptConditionsEnd
