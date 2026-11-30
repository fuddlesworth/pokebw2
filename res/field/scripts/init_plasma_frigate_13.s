#include "asm/field_script.inc"

    MapScript 2, SCRIPT_ID(PlasmaFrigate13_Init_SetFlag)
    MapScript 4, SCRIPT_ID(PlasmaFrigate13_Init_SetPosition)
    MapScript 3, SCRIPT_ID(PlasmaFrigate13_Init_SetLights)
    MapScriptConditions PlasmaFrigate13_MapScriptConditions
    MapScriptsEnd

PlasmaFrigate13_MapScriptConditions:
    MapScriptCondition EVENT_WORK_PLASMA_FRIGATE_13_GRUNT_SPYING_STATE, 1, SCRIPT_ID(PlasmaFrigate13_Init_GruntSpying)
    MapScriptConditionsEnd
    .byte 0x00
    .byte 0x00
