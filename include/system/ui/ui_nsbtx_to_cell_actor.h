#ifndef POKEBW2_SYSTEM_UI_UI_NSBTX_TO_CELL_ACTOR_H
#define POKEBW2_SYSTEM_UI_UI_NSBTX_TO_CELL_ACTOR_H

#include "types.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// Loads a texture of a model file, width by height tiles, into the actor's characters and palette
void NsbtxToCellActorWork_LoadTexture(CellActor *actor, u32 arcId, u32 fileId, u8 texture, u16 width, u16 height,
                                      u32 offset, u32 vramType, HeapID heapId);
// Loads a texture of a model file, width by height tiles, into the actor's characters at offset and its palette.
// With a palette fade, the colors go to its OBJ buffers at the given palette instead of to VRAM
void NsbtxToCellActorWork_LoadTextureEx(CellActor *actor, u32 arcId, u32 fileId, u8 texture, u16 width, u16 height,
                                        u32 offset, u32 vramType, PaletteFade *fade, u8 palette, HeapID heapId);

#endif // POKEBW2_SYSTEM_UI_UI_NSBTX_TO_CELL_ACTOR_H
