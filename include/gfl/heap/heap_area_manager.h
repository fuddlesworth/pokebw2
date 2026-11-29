#ifndef POKEBW2_GFL_HEAP_HEAP_AREA_MANAGER_H
#define POKEBW2_GFL_HEAP_HEAP_AREA_MANAGER_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// A bitmap of blocks, such as the characters of a BG, that hands out runs of free blocks

// What the allocators return when no run of blocks is free
#define AREA_MANAGER_FAIL 0xffffffff

AreaManager *GFL_AreaManagerCreate(u32 blocks, HeapID heapId);
void GFL_AreaManagerFree(AreaManager *man);
// Finds a free run of size blocks anywhere, searching up from the first block
u32 GFL_AreaManagerAllocDefault(AreaManager *man, u32 size);
// Finds a free run of size blocks within the count blocks from start, searching up from start or down from it
u32 GFL_AreaManagerAllocHead(AreaManager *man, u32 start, u32 count, u32 size);
u32 GFL_AreaManagerAllocTail(AreaManager *man, u32 start, u32 count, u32 size);
// Marks a run of blocks as used, returning whether they were free, or marks them free again
BOOL GFL_AreaManagerSetBits(AreaManager *man, u32 pos, u32 size);
void GFL_AreaManagerDeAlloc(AreaManager *man, u32 pos, u32 size);

#endif // POKEBW2_GFL_HEAP_HEAP_AREA_MANAGER_H
