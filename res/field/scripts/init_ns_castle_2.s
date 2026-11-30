#include "asm/field_script.inc"

    MapScript 2, SCRIPT_ID(NsCastle2_Init_Setup)
    MapScript 4, SCRIPT_ID(NsCastle2_Init_PlaceNpcs)
    MapScriptConditions NsCastle2_MapScriptConditions
    MapScriptsEnd

NsCastle2_MapScriptConditions:
    MapScriptCondition EVENT_WORK_NS_CASTLE_FOLLOW_N_STATE, 2, SCRIPT_ID(NsCastle2_Init_FollowN)
    MapScriptConditionsEnd
