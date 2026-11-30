#include "asm/field_script.inc"

    MapScriptConditions OpelucidCity2_MapScriptConditions
    MapScript MAP_SCRIPT_ON_ZONE_INIT, SCRIPT_ID(OpelucidCity2_Init_SetFlag)
    MapScript MAP_SCRIPT_ON_ZONE_RELOAD, SCRIPT_ID(OpelucidCity2_Init_SetPosition)
    MapScriptsEnd

OpelucidCity2_MapScriptConditions:
    MapScriptCondition EVENT_WORK_OPELUCID_CITY_2_DRAYDEN_STORY_STATE, 1, SCRIPT_ID(OpelucidCity2_Init_DraydenStory)
    MapScriptConditionsEnd
