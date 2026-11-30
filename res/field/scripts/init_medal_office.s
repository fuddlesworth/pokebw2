#include "asm/field_script.inc"

    MapScriptConditions MedalOffice_MapScriptConditions
    MapScript MAP_SCRIPT_ON_ZONE_RELOAD, SCRIPT_ID(MedalOffice_Init_PlaceNpcs)
    MapScriptsEnd

MedalOffice_MapScriptConditions:
    MapScriptCondition EVENT_WORK_MEDAL_OFFICE_CEREMONY_STATE, 2, SCRIPT_ID(MedalOffice_Init_FirstMedalCeremony)
    MapScriptCondition EVENT_WORK_MEDAL_OFFICE_CEREMONY_STATE, 4, SCRIPT_ID(MedalOffice_Init_AllMedalsCeremony)
    MapScriptConditionsEnd
