#include "types.h"
#include "gfl/gfl_calculation_tool.h"
#include "nitro/fx.h"

void MAT2_SetScaleRot(MtxFx22 *mtx, u16 rotation, fx32 scaleX, fx32 scaleY, u8 rotationMode) {
    if (rotationMode == MAT2_ROT_256) {
        rotation = (rotation * 0xffff) >> 8;
    } else if (rotationMode == MAT2_ROT_DEG) {
        rotation = (u32)(rotation * 0xffff) / 360;
    }
    MTX_Rot22_(mtx, FX_SinIdx(rotation), FX_CosIdx(rotation));
    MTX_ScaleApply22(mtx, mtx, FX_Inv(scaleX), FX_Inv(scaleY));
}

void CalculationSphere_Set(CalculationSphere *sphere, const VecFx32 *center, fx32 radius) {
    sphere->center = *center;
    sphere->radius = radius;
}

BOOL CalculationCapsule_HitSphere(const CalculationCapsule *capsule, const CalculationSphere *sphere,
                                  CalculationHitResult *result) {
    CalculationHitResult hit;
    VecFx32 segment;
    VecFx32 toCenter;
    VecFx32 diff;
    fx32 t;

    hit.hit = FALSE;
    VEC_Subtract(&capsule->end, &capsule->start, &segment);
    VEC_Subtract(&sphere->center, &capsule->start, &toCenter);
    t = FX_Div(VEC_DotProduct(&segment, &toCenter), VEC_DotProduct(&segment, &segment));
    if (t >= 0 && t <= FX32_ONE) {
        // The nearest point is inside the segment
        vecfx_mul(&segment, t, &segment);
        VEC_Subtract(&segment, &toCenter, &diff);
        hit.distance = VEC_Mag(&diff);
        if (hit.distance <= sphere->radius + capsule->radius) {
            hit.hit = TRUE;
        }
    } else {
        // The nearest point is an end
        VEC_Subtract(&sphere->center, &capsule->end, &diff);
        hit.distance = VEC_Mag(&diff);
        if (hit.distance <= sphere->radius) {
            hit.hit = TRUE;
        } else {
            diff = toCenter;
            hit.distance = VEC_Mag(&diff);
            if (hit.distance <= sphere->radius) {
                hit.hit = TRUE;
            }
        }
    }
    if (result != NULL) {
        VEC_Normalize(&diff, &hit.dir);
        *result = hit;
    }
    return hit.hit;
}

void CalculationCapsule_Set(CalculationCapsule *capsule, const VecFx32 *start, const VecFx32 *end, fx32 radius) {
    capsule->start = *start;
    capsule->end = *end;
    capsule->radius = radius;
}

void vecfx_mul(const VecFx32 *v, fx32 scale, VecFx32 *dest) {
    dest->x = FX_MulFunc(v->x, scale);
    dest->y = FX_MulFunc(v->y, scale);
    dest->z = FX_MulFunc(v->z, scale);
}

void VecFxDivide(const VecFx32 *v, fx32 divisor, VecFx32 *dest) {
    dest->x = FX_Div(v->x, divisor);
    dest->y = FX_Div(v->y, divisor);
    dest->z = FX_Div(v->z, divisor);
}

void MAT3_RotationEulerZYX(u16 x, u16 y, u16 z, MtxFx33 *mtx) {
    MtxFx33 rotation;

    MTX_Identity33_(mtx);
    MTX_RotX33_(mtx, FX_SinIdx(x), FX_CosIdx(x));
    MTX_RotY33_(&rotation, FX_SinIdx(y), FX_CosIdx(y));
    MTX_Concat33(mtx, &rotation, mtx);
    MTX_RotZ33_(&rotation, FX_SinIdx(z), FX_CosIdx(z));
    MTX_Concat33(mtx, &rotation, mtx);
}

void MAT3_RotationDirection(const VecFx32 *dir, MtxFx33 *mtx) {
    VecFx32 flat;
    MtxFx33 rotationX;
    MtxFx33 rotationY;
    u16 angle;

    flat = *dir;
    flat.y = 0;
    angle = FX_Atan2Idx(-dir->y, VEC_Mag(&flat));
    MTX_RotX33_(&rotationX, FX_SinIdx(angle), FX_CosIdx(angle));
    angle = FX_Atan2Idx(dir->x, dir->z);
    MTX_RotY33_(&rotationY, FX_SinIdx(angle), FX_CosIdx(angle));
    MTX_Concat33(&rotationX, &rotationY, mtx);
}
