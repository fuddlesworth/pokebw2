#include "asm/field_script.inc"

    MapScript MAP_SCRIPT_ON_ZONE_INIT, SCRIPT_ID(ReversalMountain4_Init_ResetFlag)
    MapScript MAP_SCRIPT_ON_ZONE_RELOAD, SCRIPT_ID(ReversalMountain4_Init_Empty)
    MapScriptConditions ReversalMountain4_MapScriptConditions
    MapScriptsEnd

ReversalMountain4_MapScriptConditions:
    MapScriptCondition EVENT_WORK_REVERSAL_MOUNTAIN_BIANCA_LEAVE_STATE, 1, SCRIPT_ID(ReversalMountain4_Init_BiancaMeeting)
    MapScriptConditionsEnd
