#include "asm/field_script.inc"

    MapScript MAP_SCRIPT_ON_ZONE_INIT, SCRIPT_ID(FloccesyTown2_Init_Setup)
    MapScript MAP_SCRIPT_ON_ZONE_RELOAD, SCRIPT_ID(FloccesyTown2_Init_SetPosition)
    MapScriptConditions FloccesyTown2_MapScriptConditions
    MapScriptsEnd

FloccesyTown2_MapScriptConditions:
    MapScriptCondition EVENT_WORK_FLOCCESY_TOWN_2_ALDER_LESSON_STATE, 0, SCRIPT_ID(FloccesyTown2_Init_AlderLesson)
    MapScriptConditionsEnd
