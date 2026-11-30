#include "asm/field_script.inc"

    MapScript 4, SCRIPT_ID(NacreneCity2_Init_PlaceNpcs)
    MapScript 2, SCRIPT_ID(NacreneCity2_Init_Setup)
    MapScriptConditions NacreneCity2_MapScriptConditions
    MapScript 3, SCRIPT_ID(NacreneCity2_Init_Unused)
    MapScriptsEnd

NacreneCity2_MapScriptConditions:
    MapScriptCondition EVENT_WORK_NACRENE_CITY_LENORA_BURGH_CUTSCENE_STATE, 2, SCRIPT_ID(NacreneCity2_Init_LenoraBurghCutscene)
    MapScriptConditionsEnd
    .byte 0x00
    .byte 0x00
