#include "asm/field_script.inc"

    MapScript MAP_SCRIPT_ON_ZONE_INIT, SCRIPT_ID(AspertiaCityGym_Init_Setup)
    MapScript MAP_SCRIPT_ON_ZONE_RELOAD, SCRIPT_ID(AspertiaCityGym_Init_PlaceActors)
    MapScriptConditions AspertiaCityGym_MapScriptConditions
    MapScriptsEnd

AspertiaCityGym_MapScriptConditions:
    MapScriptCondition EVENT_WORK_ASPERTIA_CITY_GYM_GUIDE_INTRO_STATE, 0, SCRIPT_ID(AspertiaCityGym_Init_GymGuideIntro)
    MapScriptConditionsEnd
