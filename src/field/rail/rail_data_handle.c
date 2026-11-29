// The rail data's tables of the curves' conversions between rail and world positions and of the rails' camera
// functions, which a reset gives the rail data. The name is descriptive. The size sort sets the file apart from
// field_actor_rail.c: without these tables in that file's sort, its direction sets come out in the ROM's order when
// they are declared in DIRECTION_LISTS's order, and with them only a scrambled order does
#include "types.h"
#include "field/actor/actor.h"
#include "field/rail/rail_field_rail.h"
#include "nitro/mi.h"

// The curves' conversions between rail and world positions, and the rails' camera functions, by their IDs in the
// rail data. Names from swan
static RailCameraFunction RAIL_CAMERA_CURVE_FUNCTION_SET[20] = {
    RailCameraFunctionSetStaticPYR,
    RailCameraFunctionSetStaticPYDistance,
    FieldRailCamera_BlendAngles,
    FieldRailCamera_FixedEyeTarget,
    FieldRailCamera_BlendEyeTarget,
    FieldRailCamera_BlendOrbit,
    FieldRailCamera_Orbit,
    FieldRailCamera_OrbitMovingPoint,
    FieldRailCamera_YawFromPoint,
    FieldRailCamera_FollowHeading,
    FieldRailCamera_FollowHeadingSlope,
    FieldRailCamera_FollowHeadingAtCentre,
    FieldRailCamera_ApplyLineStart,
    FieldRailCamera_ApplyLineEnd,
    FieldRailCamera_BlendAnglesAtFocus,
    FieldRailCamera_FixedAngleAtCentre,
    FieldRailCamera_BlendAnglesAtCentre,
    FieldRailCamera_FixedAngleShift,
    FieldRailCamera_BlendAnglesShift,
    FieldRailCamera_FixedAngleShiftAtFocus,
};
static RailToWorldFunction RAIL_CONV_RAIL_TO_WORLD_FUNCS[3] = {
    RailMath_RailToWorldNoCurve,
    RailMath_RailToWorldSlerpXZ,
    RailMath_RailToWorldSlerpXYZ,
};
static WorldToRailFunction RAIL_CONV_WORLD_TO_RAIL_FUNCS[3] = {
    RailMath_WorldToRailNoCurve,
    RailMath_WorldToRailSlerp,
    RailMath_WorldToRailSlerp,
};

void RailDataHandle_Reset(RailDataHandle *handle) {
    MI_CpuFill8(handle, 0, sizeof(RailDataHandle));
    handle->cameraFunctionCount = NELEMS(RAIL_CAMERA_CURVE_FUNCTION_SET);
    handle->railToWorldCount = NELEMS(RAIL_CONV_RAIL_TO_WORLD_FUNCS);
    handle->worldToRailCount = NELEMS(RAIL_CONV_WORLD_TO_RAIL_FUNCS);
    handle->cameraFuncs = RAIL_CAMERA_CURVE_FUNCTION_SET;
    handle->railToWorldFuncs = RAIL_CONV_RAIL_TO_WORLD_FUNCS;
    handle->worldToRailFuncs = RAIL_CONV_WORLD_TO_RAIL_FUNCS;
}
