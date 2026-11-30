#include "asm/field_script.inc"

    MapScript MAP_SCRIPT_ON_ZONE_INIT, SCRIPT_ID(FloccesyTown_Init_SetNpcPosition)
    MapScript MAP_SCRIPT_ON_ZONE_RELOAD, SCRIPT_ID(FloccesyTown_Init_SetPosition)
    MapScriptConditions FloccesyTown_MapScriptConditions
    MapScriptsEnd

FloccesyTown_MapScriptConditions:
    MapScriptCondition EVENT_WORK_FLOCCESY_TOWN_ALDER_STATE, 5, SCRIPT_ID(MedalBox_Global_FloccesyIntro)
    MapScriptConditionsEnd
