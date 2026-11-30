#include "asm/field_script.inc"

    MapScript MAP_SCRIPT_ON_ZONE_INIT, SCRIPT_ID(AbundantShrine_Init_ResetLandorusFlag)
    MapScriptConditions AbundantShrine_MapScriptConditions
    MapScriptsEnd

AbundantShrine_MapScriptConditions:
    MapScriptCondition EVENT_WORK_ABUNDANT_SHRINE_LANDORUS_QUESTION_STATE, 0, SCRIPT_ID(AbundantShrine_Init_LandorusQuestion)
    MapScriptConditionsEnd
    .byte 0x00
    .byte 0x00
