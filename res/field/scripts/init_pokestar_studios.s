#include "asm/field_script.inc"

    MapScript MAP_SCRIPT_ON_ZONE_INIT, SCRIPT_ID(PokestarStudios_Init_ResetFlag)
    MapScript MAP_SCRIPT_ON_ZONE_RELOAD, SCRIPT_ID(PokestarStudios_Init_SetPosition)
    MapScriptConditions PokestarStudios_MapScriptConditions
    MapScriptsEnd

PokestarStudios_MapScriptConditions:
    MapScriptCondition EVENT_WORK_POKESTAR_STUDIOS_WELCOME_STATE, 1, SCRIPT_ID(PokestarStudios_Init_WelcomeScene)
    MapScriptCondition EVENT_WORK_POKESTAR_STUDIOS_WELCOME_STATE, 2, SCRIPT_ID(PokestarStudios_Init_FilmingStudio)
    MapScriptCondition EVENT_WORK_POKESTAR_STUDIOS_SPECIAL_DAY_STATE, 1, SCRIPT_ID(PokestarStudios_Init_SpecialDayScene)
    MapScriptConditionsEnd
