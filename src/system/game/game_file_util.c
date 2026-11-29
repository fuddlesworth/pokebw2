// The ROM names this file file_util.c.
#include "types.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/heap/heap.h"
#include "nitro/fs.h"
#include "system/game/game_file_util.h"

// Reading archive files without their NARC structure

void GFL_ArcSystemInitRawHandle(FSFile *file, u32 arcId) {
    const char *path = GFL_ArcSystemGetResourcePath(arcId);

    FS_InitFile(file);
    FS_OpenFile(file, path);
}

void *GFL_ArcSystemReadRawResource(u32 arcId, HeapID heapId, u32 offset, u32 size) {
    FSFile file;
    void *data;

    GFL_ArcSystemInitRawHandle(&file, arcId);
    if (size == 0) {
        size = FS_GetLength(&file);
    }
    data = GFL_HeapAllocate(heapId, size, FALSE, "file_util.c", 178);
    FS_SeekFile(&file, offset, FS_SEEK_SET);
    FS_ReadFile(&file, data, size);
    FS_CloseFile(&file);
    return data;
}
