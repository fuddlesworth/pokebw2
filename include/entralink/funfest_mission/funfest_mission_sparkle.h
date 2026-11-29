#ifndef POKEBW2_ENTRALINK_FUNFEST_MISSION_FUNFEST_MISSION_SPARKLE_H
#define POKEBW2_ENTRALINK_FUNFEST_MISSION_FUNFEST_MISSION_SPARKLE_H

// Overlay 71: the Funfest missions of type 4, where the player looks for the sparkles hidden in the zones around.
// The name is a guess (no string in the overlay names it)

#include "types.h"
#include "field/effect/effect.h"
#include "nitro/fx.h"
#include "struct_decls.h"
#include "system/zone/zone_data.h"

#define FUNFEST_SPARKLE_MAX 8

// The sparkles already found in one zone
typedef struct {
    u16 zoneId;
    u16 count;
    u8 found[FUNFEST_SPARKLE_MAX];
} FunfestSparkleZone;

// The mission's work, which the festival keeps (LinkFestival_GetMissionWork) and overlay 24 fills on entering a zone
typedef struct {
    u16 zoneId;
    // How many places the zone has, of which the sparkles take count
    u8 placeCount;
    u8 count;
    // The places a sparkle can be, and which of them each sparkle is at
    ZoneBGEntity places[20];
    u8 placeIndex[FUNFEST_SPARKLE_MAX];
    // What a sparkle gives, passed to the script that finds it
    u16 values[FUNFEST_SPARKLE_MAX];
    int zoneCount;
    FunfestSparkleZone zones[6];
} FunfestSparkleWork;

void FunfestSparkle_Show(FunfestGimmick *gimmick, FunfestSparkleWork *work);
BOOL FunfestSparkle_End(FunfestGimmick *gimmick, FunfestSparkleWork *work);
// The event of picking up a sparkle at a grid or a rail position, or NULL
GameEvent *FunfestSparkle_CheckPickUpGrid(FunfestGimmick *gimmick, const VecFx32 *position);
GameEvent *FunfestSparkle_CheckPickUpRail(FunfestGimmick *gimmick, const RailPosition *position);
// Whether a sparkle not yet found is on the tile, within 20 units of height
BOOL FunfestSparkle_IsOnTile(FunfestGimmick *gimmick, u16 x, u16 z, fx32 height);

#endif // POKEBW2_ENTRALINK_FUNFEST_MISSION_FUNFEST_MISSION_SPARKLE_H
