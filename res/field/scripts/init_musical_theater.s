#include "asm/field_script.inc"

    MapScriptConditions MusicalTheater_MapScriptConditions
    MapScript MAP_SCRIPT_ON_ZONE_RELOAD, SCRIPT_ID(MusicalTheater_Init_PlaceNpcs)
    MapScriptsEnd

MusicalTheater_MapScriptConditions:
    MapScriptCondition EVENT_WORK_MUSICAL_THEATER_OWNER_INTRODUCTION_STATE, 0, SCRIPT_ID(MusicalTheater_Init_OwnerIntroduction)
    MapScriptConditionsEnd
    .byte 0x00
    .byte 0x00
