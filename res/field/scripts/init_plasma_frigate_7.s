#include "asm/field_script.inc"

    MapScript MAP_SCRIPT_ON_ZONE_RELOAD, SCRIPT_ID(PlasmaFrigate7_Init_SetPosition)
    MapScript MAP_SCRIPT_ON_ZONE_NEW_LOAD, SCRIPT_ID(PlasmaFrigate7_Init_Empty)
    MapScript MAP_SCRIPT_ON_ZONE_INIT, SCRIPT_ID(PlasmaFrigate7_Init_SetFlags)
    MapScriptConditions PlasmaFrigate7_MapScriptConditions
    MapScriptsEnd

PlasmaFrigate7_MapScriptConditions:
    MapScriptCondition EVENT_WORK_PLASMA_FRIGATE_7_DISGUISE_SCENE_STATE, 1, SCRIPT_ID(PlasmaFrigate7_Init_DisguiseScene)
    MapScriptConditionsEnd
    .byte 0x00
    .byte 0x00
