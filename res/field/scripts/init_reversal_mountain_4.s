#include "asm/field_script.inc"

    MapScript 2, SCRIPT_ID(ReversalMountain4_Init_ResetFlag)
    MapScript 4, SCRIPT_ID(ReversalMountain4_Init_Empty)
    MapScriptConditions ReversalMountain4_MapScriptConditions
    MapScriptsEnd

ReversalMountain4_MapScriptConditions:
    MapScriptCondition EVENT_WORK_REVERSAL_MOUNTAIN_BIANCA_LEAVE_STATE, 1, SCRIPT_ID(ReversalMountain4_Init_BiancaMeeting)
    MapScriptConditionsEnd
