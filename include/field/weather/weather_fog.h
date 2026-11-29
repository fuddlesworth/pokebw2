#ifndef POKEBW2_FIELD_WEATHER_WEATHER_FOG_H
#define POKEBW2_FIELD_WEATHER_WEATHER_FOG_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "nitro/gx.h"
#include "struct_decls.h"

// The field's fog, which takes effect when flushed
void FieldFog_SetEnabled(FieldFog *fog, BOOL enabled);
BOOL FieldFog_IsEnabled(FieldFog *fog);
void FieldFog_SetAlphaMode(FieldFog *fog, u32 alphaMode);
void FieldFog_SetAlpha(FieldFog *fog, u32 alpha);
void FieldFog_SetDepthShift(FieldFog *fog, u32 depthShift);
void FieldFog_SetOffset(FieldFog *fog, u32 offset);
void FieldFog_SetColor(FieldFog *fog, GXRgb color);
// The fog's density at 32 depths
void FieldFog_SetTable(FieldFog *fog, const u8 *table);
void FieldFog_Flush(FieldFog *fog);
u32 FieldFog_GetDepthShift(FieldFog *fog);
void FieldFog_Animate(FieldFog *fog, u32 color, u32 depthShift, u32 duration);
// The default densities, rising with depth; an animation between two offsets and depth shifts; and whether one runs
void FieldFog_SetDefaultTable(FieldFog *fog);
void FieldFog_AnimateEx(FieldFog *fog, s32 offsetStart, s32 offsetEnd, u32 depthShiftStart, u32 depthShiftEnd,
                        u16 frameCount);
BOOL FieldFog_IsAnimationRunning(FieldFog *fog);
FieldFog *FieldFog_Create(HeapID heapId);
void FieldFog_Free(FieldFog *fog);
void FieldFog_Update(FieldFog *fog);
// field_zonefog.c: loads the zone's fog file, delay frames after a request
FieldFogControl *FieldFogControl_Create(HeapID heapId);
void FieldFogControl_Free(FieldFogControl *ctrl);
void FieldFogControl_Update(FieldFogControl *ctrl, HeapID heapId);
void FieldFogControl_RequestLoad(FieldFogControl *ctrl, u32 fileId, u32 staticLightIndex, s8 delay);
// Whether a load is waiting for its delay
u8 FieldFogControl_IsLoadRequest(FieldFogControl *ctrl);
void FieldFogControl_Reset(FieldFogControl *ctrl);
BOOL FieldFogControl_CheckArc(FieldFogControl *ctrl);
BOOL FieldFogControl_IsStaticLightExists(FieldFogControl *ctrl);
u32 FieldFogControl_GetFogParam0(FieldFogControl *ctrl);
u32 FieldFogControl_GetFogParam1(FieldFogControl *ctrl);
u32 FieldFogControl_GetStaticLightIndex(FieldFogControl *ctrl);

#endif // POKEBW2_FIELD_WEATHER_WEATHER_FOG_H
