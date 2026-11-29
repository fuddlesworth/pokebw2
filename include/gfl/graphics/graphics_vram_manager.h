#ifndef POKEBW2_GFL_GRAPHICS_GRAPHICS_VRAM_MANAGER_H
#define POKEBW2_GFL_GRAPHICS_GRAPHICS_VRAM_MANAGER_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// VRAM managers (vman.c): an AreaManager over VRAM banks in blocks of characters, for BG or OBJ

enum {
    VRAM_MANAGER_TYPE_BG,
    VRAM_MANAGER_TYPE_OBJ,
};

// An allocation, both -1 when there is none
struct VRAMAlloc {
    u32 pos;
    u32 size;
};

// The bytes of the VRAM banks of a GX_VRAM_* mask
u32 GFL_VRAMManagerCalculationBankSizeBytes(u32 banks);
// Manages the banks after offset bytes. OBJ blocks are as large as the OBJ character mapping objMode
// (GXOBJVRamModeChar) can address, BG blocks one character
VRAMManager *GFL_VRAMManagerCreate(HeapID heapId, u32 type, u32 banks, u32 offset, u32 objMode);
void GFL_VRAMManagerFree(VRAMManager *man);
u32 GFL_VRAMManagerGetObjTileMappingBoundary(u32 objMode);
void GFL_VRAMManagerAllocInit(VRAMAlloc *alloc);
BOOL GFL_VRAMManagerAllocIsInvalid(const VRAMAlloc *alloc);
BOOL GFL_VRAMManagerAlloc(VRAMManager *man, u32 size, VRAMAlloc *alloc);
void GFL_VRAMManagerDeAlloc(VRAMManager *man, VRAMAlloc *alloc);
// The offset into VRAM of an allocation
u32 GFL_VRAMManagerGetAllocAddress(const VRAMManager *man, const VRAMAlloc *alloc);

#endif // POKEBW2_GFL_GRAPHICS_GRAPHICS_VRAM_MANAGER_H
