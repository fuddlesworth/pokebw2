#include "asm/field_script.inc"

    MapScript 4, SCRIPT_ID(PlasmaFrigate7_Init_SetPosition)
    MapScript 3, SCRIPT_ID(PlasmaFrigate7_Init_Empty)
    MapScript 2, SCRIPT_ID(PlasmaFrigate7_Init_SetFlags)
    MapScriptConditions PlasmaFrigate7_MapScriptConditions
    MapScriptsEnd

PlasmaFrigate7_MapScriptConditions:
    MapScriptCondition EVENT_WORK_PLASMA_FRIGATE_7_DISGUISE_SCENE_STATE, 1, SCRIPT_ID(PlasmaFrigate7_Init_DisguiseScene)
    MapScriptConditionsEnd
    .byte 0x00
    .byte 0x00
