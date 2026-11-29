#include "types.h"
#include "constants/directions.h"
#include "field/rail/rail_field_rail.h"
#include "system/zone/zone_data.h"

// The rail's direction keys for the directions of the actors.
// The file's name is a guess, from what it does: the ROM has no string for it. The function's name is swan's

static const u8 DIRECTION_TO_RAIL_DIRECTION[] = {
    [DIR_UP] = RAIL_DIR_UP,
    [DIR_DOWN] = RAIL_DIR_DOWN,
    [DIR_LEFT] = RAIL_DIR_LEFT,
    [DIR_RIGHT] = RAIL_DIR_RIGHT,
};

u32 ConvDirToRailDir(u32 direction) {
    return DIRECTION_TO_RAIL_DIRECTION[direction];
}
