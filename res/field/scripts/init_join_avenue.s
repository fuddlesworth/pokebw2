#include "asm/field_script.inc"

    MapScript 2, SCRIPT_ID(JoinAvenue_Init_Setup)
    MapScript 4, SCRIPT_ID(JoinAvenue_Init_PlaceVisitors)
    MapScript 3, SCRIPT_ID(JoinAvenue_Init_WarpPosition)
    MapScriptConditions JoinAvenue_MapScriptConditions
    MapScriptsEnd

JoinAvenue_MapScriptConditions:
    MapScriptCondition EVENT_WORK_JOIN_AVENUE_RANK_CEREMONY_STATE, 1, SCRIPT_ID(JoinAvenue_Init_RankCeremony)
    MapScriptConditionsEnd
    .byte 0x00
    .byte 0x00
