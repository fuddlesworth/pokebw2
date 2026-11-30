#include "asm/field_script.inc"

    MapScript 2, SCRIPT_ID(ReversalMountain10_Init_ResetFlag)
    MapScript 4, SCRIPT_ID(ReversalMountain10_Init_Empty)
    MapScriptConditions ReversalMountain10_MapScriptConditions
    MapScriptsEnd

ReversalMountain10_MapScriptConditions:
    MapScriptCondition EVENT_WORK_REVERSAL_MOUNTAIN_BIANCA_LEAVE_STATE, 1, SCRIPT_ID(ReversalMountain10_Init_BiancaMeeting)
    MapScriptConditionsEnd
