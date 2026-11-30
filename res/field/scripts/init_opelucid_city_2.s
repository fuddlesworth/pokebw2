#include "asm/field_script.inc"

    MapScriptConditions OpelucidCity2_MapScriptConditions
    MapScript 2, SCRIPT_ID(OpelucidCity2_Init_SetFlag)
    MapScript 4, SCRIPT_ID(OpelucidCity2_Init_SetPosition)
    MapScriptsEnd

OpelucidCity2_MapScriptConditions:
    MapScriptCondition EVENT_WORK_OPELUCID_CITY_2_DRAYDEN_STORY_STATE, 1, SCRIPT_ID(OpelucidCity2_Init_DraydenStory)
    MapScriptConditionsEnd
