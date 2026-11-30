#ifndef POKEBW2_GFL_GFL_CALCULATION_TOOL_H
#define POKEBW2_GFL_GFL_CALCULATION_TOOL_H

#include "types.h"
#include "nitro/fx.h"
#include "struct_decls.h"

// Fixed point matrix, vector and collision helpers (calctool.c). The ROM embeds no name for this file; it is named
// after Game Freak's library's calculation tools. Names of the matrix and vector functions from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)

struct CalculationSphere {
    VecFx32 center;
    fx32 radius;
};

// A line segment with a radius
struct CalculationCapsule {
    VecFx32 start;
    VecFx32 end;
    fx32 radius;
};

struct CalculationHitResult {
    BOOL hit;
    // From the nearest point of the segment to the sphere's center, normalized
    VecFx32 dir;
    fx32 distance;
};

// A 2D affine matrix that rotates by a 16-bit angle and scales by the inverse of a scale on each axis, as a BG's
// matrix maps the screen to the BG. MAT2_ROT_* says how the angle is given
enum {
    MAT2_ROT_IDX, // a 16-bit angle, 0x10000 for a full turn
    MAT2_ROT_256, // 256 for a full turn
    MAT2_ROT_DEG, // degrees
};
void MAT2_SetScaleRot(MtxFx22 *mtx, u16 rotation, fx32 scaleX, fx32 scaleY, u8 rotationMode);
void CalculationSphere_Set(CalculationSphere *sphere, const VecFx32 *center, fx32 radius);
// Returns whether a capsule touches a sphere, and, if result is not NULL, the distance and direction between them
BOOL CalculationCapsule_HitSphere(const CalculationCapsule *capsule, const CalculationSphere *sphere,
                                  CalculationHitResult *result);
void CalculationCapsule_Set(CalculationCapsule *capsule, const VecFx32 *start, const VecFx32 *end, fx32 radius);
void vecfx_mul(const VecFx32 *v, fx32 scale, VecFx32 *dest);
void VecFxDivide(const VecFx32 *v, fx32 divisor, VecFx32 *dest);
// A rotation matrix from 16-bit angles about each axis
void MAT3_RotationEulerZYX(u16 x, u16 y, u16 z, MtxFx33 *mtx);
// A rotation matrix that turns the Z axis to a direction
void MAT3_RotationDirection(const VecFx32 *dir, MtxFx33 *mtx);

#endif // POKEBW2_GFL_GFL_CALCULATION_TOOL_H
