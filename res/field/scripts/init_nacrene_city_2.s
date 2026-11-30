#include "asm/field_script.inc"

    MapScript MAP_SCRIPT_ON_ZONE_RELOAD, SCRIPT_ID(NacreneCity2_Init_PlaceNpcs)
    MapScript MAP_SCRIPT_ON_ZONE_INIT, SCRIPT_ID(NacreneCity2_Init_Setup)
    MapScriptConditions NacreneCity2_MapScriptConditions
    MapScript MAP_SCRIPT_ON_ZONE_NEW_LOAD, SCRIPT_ID(NacreneCity2_Init_NewLoad)
    MapScriptsEnd

NacreneCity2_MapScriptConditions:
    MapScriptCondition EVENT_WORK_NACRENE_CITY_LENORA_BURGH_CUTSCENE_STATE, 2, SCRIPT_ID(NacreneCity2_Init_LenoraBurghCutscene)
    MapScriptConditionsEnd
    .byte 0x00
    .byte 0x00
