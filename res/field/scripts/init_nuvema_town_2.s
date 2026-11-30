#include "asm/field_script.inc"

    MapScriptConditions NuvemaTown2_MapScriptConditions
    MapScript MAP_SCRIPT_ON_ZONE_RELOAD, SCRIPT_ID(NuvemaTown2_Init_PlaceNpcs)
    MapScriptsEnd

NuvemaTown2_MapScriptConditions:
    MapScriptCondition EVENT_WORK_NUVEMA_TOWN_MOM_WELCOME_HOME, 0, SCRIPT_ID(NuvemaTown2_Init_MomWelcomeHome)
    MapScriptConditionsEnd
    .byte 0x00
    .byte 0x00
