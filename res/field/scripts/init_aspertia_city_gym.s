#include "asm/field_script.inc"

    MapScript 2, SCRIPT_ID(AspertiaCityGym_Init_Setup)
    MapScript 4, SCRIPT_ID(AspertiaCityGym_Init_PlaceActors)
    MapScriptConditions AspertiaCityGym_MapScriptConditions
    MapScriptsEnd

AspertiaCityGym_MapScriptConditions:
    MapScriptCondition EVENT_WORK_ASPERTIA_CITY_GYM_GUIDE_INTRO_STATE, 0, SCRIPT_ID(AspertiaCityGym_Init_GymGuideIntro)
    MapScriptConditionsEnd
