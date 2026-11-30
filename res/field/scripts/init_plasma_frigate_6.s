#include "asm/field_script.inc"

    MapScript 4, SCRIPT_ID(PlasmaFrigate6_Init_SetPosition)
    MapScript 3, SCRIPT_ID(PlasmaFrigate6_Init_EmptySecond)
    MapScript 2, SCRIPT_ID(PlasmaFrigate6_Init_Empty)
    MapScriptConditions PlasmaFrigate6_MapScriptConditions
    MapScriptsEnd

PlasmaFrigate6_MapScriptConditions:
    MapScriptCondition EVENT_WORK_PLASMA_FRIGATE_6_SHADOW_TRIAD_SCENE_STATE, 1, SCRIPT_ID(PlasmaFrigate6_Init_ShadowTriadScene)
    MapScriptConditionsEnd
    .byte 0x00
    .byte 0x00
