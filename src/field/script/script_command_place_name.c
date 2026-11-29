// The script command that shows the place name banner. The ROM has no name for the file; scrcmd_place_name.c is
// descriptive, and the command could also end the build model commands before it. Function name from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)
#include "types.h"
#include "field/map/map.h"
#include "field/script/script.h"
#include "field/script/script_command_place_name.h"
#include "system/game/game_system.h"
#include "system/game/game_vm.h"

BOOL ScriptCommand_PlaceName_CallPlaceNameDisplay(VM *vm, FieldScriptEnv *env) {
    Field *field = GSYS_GetField(FieldScriptEnv_GetGameSystem(env));
    PlaceName *placeName = Field_GetPlaceName(field);

    BeginForcePlaceNameDisplay(placeName, Field_GetPlayerStateZoneID(field));
    return FALSE;
}
