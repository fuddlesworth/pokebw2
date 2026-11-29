#ifndef POKEBW2_GFL_G3D_G3D_DOUBLE_3D_DISPLAY_H
#define POKEBW2_GFL_G3D_G3D_DOUBLE_3D_DISPLAY_H

#include "types.h"
#include "gfl/heap/heap.h"

// 3D on both screens (double3Ddisp.c), rendering to each on alternate frames. GFL_G3DDual3DRaiseNeedRenderFlag is
// called after each frame's 3D, and GFL_G3DDual3DExecVBlank at VBlank switches screens

void GFL_G3DDual3DInit(HeapID heapId);
void GFL_G3DDual3DFree(void);
// Whether the main engine renders to the bottom screen this frame
BOOL GFL_G3DDual3DGetRenderDisplay(void);
void GFL_G3DDual3DRaiseNeedRenderFlag(void);
void GFL_G3DDual3DExecVBlank(void);

#endif // POKEBW2_GFL_G3D_G3D_DOUBLE_3D_DISPLAY_H
