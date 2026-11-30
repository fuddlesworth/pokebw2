#include "asm/field_script.inc"

    MapScript 2, SCRIPT_ID(FloccesyTown2_Init_Setup)
    MapScript 4, SCRIPT_ID(FloccesyTown2_Init_SetPosition)
    MapScriptConditions FloccesyTown2_MapScriptConditions
    MapScriptsEnd

FloccesyTown2_MapScriptConditions:
    MapScriptCondition EVENT_WORK_FLOCCESY_TOWN_2_ALDER_LESSON_STATE, 0, SCRIPT_ID(FloccesyTown2_Init_AlderLesson)
    MapScriptConditionsEnd
