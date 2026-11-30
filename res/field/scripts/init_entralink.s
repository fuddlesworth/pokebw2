#include "asm/field_script.inc"

    MapScript MAP_SCRIPT_ON_ZONE_RELOAD, SCRIPT_ID(Entralink_Init_SetPosition)
    MapScript MAP_SCRIPT_ON_ZONE_NEW_LOAD, SCRIPT_ID(Entralink_Init_Setup)
    MapScript MAP_SCRIPT_ON_ZONE_INIT, SCRIPT_ID(DreamWorldItems_Global_InitSetup)
    MapScriptConditions Entralink_MapScriptConditions
    MapScriptsEnd

Entralink_MapScriptConditions:
    MapScriptCondition EVENT_WORK_ENTRALINK_VISIT_STATE, 0, SCRIPT_ID(Entralink_Init_FirstVisit)
    MapScriptCondition EVENT_WORK_ENTRALINK_VISIT_STATE, 2, SCRIPT_ID(Entralink_Init_ReturnPassB)
    MapScriptCondition EVENT_WORK_ENTRALINK_VISIT_STATE, 3, SCRIPT_ID(Entralink_Init_ReturnPassA)
    MapScriptCondition EVENT_WORK_ENTRALINK_VISIT_STATE, 5, SCRIPT_ID(Entralink_Init_PassPower)
    MapScriptConditionsEnd
