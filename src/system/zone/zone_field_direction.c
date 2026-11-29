#include "types.h"
#include "constants/directions.h"
#include "field/rail/rail_field_rail.h"
#include "system/zone/zone_data.h"

// The rail's direction keys for the directions of the actors.
// The file's name is a guess, from what it does: the ROM has no string for it. The function's name is swan's

static const u8 DIRECTION_TO_RAIL_DIRECTION[] = {
    [DIR_UP] = RAIL_DIRECTION_UP,
    [DIR_DOWN] = RAIL_DIRECTION_DOWN,
    [DIR_LEFT] = RAIL_DIRECTION_LEFT,
    [DIR_RIGHT] = RAIL_DIRECTION_RIGHT,
};

u32 ConvDirectionToRailDirection(u32 direction) {
    return DIRECTION_TO_RAIL_DIRECTION[direction];
}
