#include "asm/field_script.inc"

    MapScript 2, SCRIPT_ID(OpelucidCity_Init_Setup)
    MapScript 4, SCRIPT_ID(OpelucidCity_Init_PlaceNpcs)
    MapScriptConditions OpelucidCity_MapScriptConditions
    MapScript 3, SCRIPT_ID(OpelucidCity_Init_Type3)
    MapScriptsEnd

OpelucidCity_MapScriptConditions:
    MapScriptCondition EVENT_WORK_OPELUCID_CITY_DRAYDEN_GUIDE_STATE, 1, SCRIPT_ID(OpelucidCity_Init_DraydenGuide)
    MapScriptCondition EVENT_WORK_OPELUCID_CITY_RETURN_TO_GYM_STATE, 2, SCRIPT_ID(OpelucidCity_Init_ReturnToGym)
    MapScriptConditionsEnd
