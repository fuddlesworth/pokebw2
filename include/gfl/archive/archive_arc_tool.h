#ifndef POKEBW2_GFL_ARCHIVE_ARCHIVE_ARC_TOOL_H
#define POKEBW2_GFL_ARCHIVE_ARCHIVE_ARC_TOOL_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// Archives (arc_tool.c): NARC files, from the file system by the path of each archive ID, or from memory. An ArcTool
// keeps an archive open to read its files

// The file system path of an archive, which an earlier file than arc_tool.c defines (0x020057b8)
const char *GFL_ArcSystemGetResourcePath(u32 arcId);
// Sets the paths of the archives, by archive ID
void GFL_ArcSystemInit(const char **paths, u32 count);
ArcTool *GFL_ArcSystemCreateFileHandle(u32 arcId, HeapID heapId);
ArcTool *GFL_ArcSystemCreateMemoryHandle(void *data, u32 size, HeapID heapId);
// Reads a file of the archive at path into a new allocation
void *GFL_ArcSystemReadHeapNewDirect(const char *path, u32 fileId, HeapID heapId);
u32 GFL_ArcSystemGetDataLength(u32 arcId, u32 fileId);
void GFL_ArcToolCopyDataOffset(ArcTool *handle, u32 fileId, u32 *offset);
u32 GFL_ArcToolGetDataMax(ArcTool *handle);
void GFL_ArcToolFree(ArcTool *handle);
void GFL_ArcToolRead(ArcTool *handle, u32 fileId, void *dest);
// Reads on from where the last read stopped
void GFL_ArcToolReadRaw(ArcTool *handle, u32 size, void *dest);
void GFL_ArcToolReadRange(ArcTool *handle, u32 fileId, u32 offset, u32 size, void *dest);
void GFL_ArcSystemRead(void *dest, u32 arcId, u32 fileId);
void GFL_ArcSystemReadRange(void *dest, u32 arcId, u32 fileId, u32 offset, u32 size);
void *GFL_ArcSystemReadHeapNew(u32 arcId, u32 fileId, HeapID heapId);
// The count of files in the archive
u32 GFL_ArcSystemGetDataMax(u32 arcId);
void *GFL_ArcSystemReadHeapNewRange(u32 arcId, u32 fileId, HeapID heapId, u32 offset, u32 size);
u32 GFL_ArcToolGetDataLength(ArcTool *handle, u32 fileId);
void *GFL_ArcToolReadHeapNew(ArcTool *handle, u32 fileId, HeapID heapId);
// Read an archive's files in pieces: the offset of a file in the archive, and seeking to an offset and reading from it
u32 GFL_ArcToolGetDataOffset(ArcTool *handle, u32 fileId);
void GFL_ArcToolSeek(ArcTool *handle, u32 offset);

#endif // POKEBW2_GFL_ARCHIVE_ARCHIVE_ARC_TOOL_H
