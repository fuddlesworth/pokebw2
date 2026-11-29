// The ROM names this file actor_tool.c.
#include "types.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "system/system_actor_tool.h"
#include "system/ui/ui_palette_anim.h"

// Tools for actors: a work that hands out runs of the OBJ palette slots of each engine, and loads palettes into them,
// also into a palette fade's buffer. The names are ours

#define PALETTE_SLOT_FREE 0xff

struct ActorPaletteSlots {
    u32 padding0;
    // How many slots of each engine it hands out
    u8 count[2];
    // The first slot of the run each slot belongs to, or PALETTE_SLOT_FREE
    u8 slots[2][16];
};

static int ActorPaletteSlots_Alloc(ActorPaletteSlots *slots, int count, BOOL sub);
static void ActorPaletteSlots_Free(ActorPaletteSlots *slots, int first, BOOL sub);
static u32 ActorTool_LoadPalettes(ActorPaletteSlots *slots, ArcTool *arc, u32 fileId, BOOL sub, u32 count, u32 heapId);
static u32 ActorTool_LoadPalette(ActorPaletteSlots *slots, ArcTool *arc, u32 fileId, BOOL sub, u32 count, u32 heapId);
static u32 ActorTool_GetPaletteSlot(ActorPaletteSlots *slots, u32 palette, BOOL sub);

ActorPaletteSlots *ActorTool_CreatePaletteSlots(HeapID heapId, u8 mainCount, u8 subCount) {
    ActorPaletteSlots *slots = GFL_HeapAllocate(heapId, sizeof(ActorPaletteSlots), TRUE, "actor_tool.c", 81);
    int i, j;

    slots->count[0] = mainCount;
    slots->count[1] = subCount;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 16; j++) {
            slots->slots[i][j] = PALETTE_SLOT_FREE;
        }
    }
    return slots;
}

void ActorTool_DeletePaletteSlots(ActorPaletteSlots *slots) {
    GFL_HeapFree(slots);
}

static int ActorPaletteSlots_Alloc(ActorPaletteSlots *slots, int count, BOOL sub) {
    int engine = sub ? 1 : 0;
    int i, j;

    for (i = 0; i < slots->count[engine]; i++) {
        if (slots->slots[engine][i] == PALETTE_SLOT_FREE) {
            for (j = i; j < i + count; j++) {
                if (slots->slots[engine][j] != PALETTE_SLOT_FREE) {
                    i = j;
                    break;
                }
            }
            if (j == i + count) {
                for (j = i; j < i + count; j++) {
                    slots->slots[engine][j] = i;
                }
                return i;
            }
        }
    }
    return 0;
}

static void ActorPaletteSlots_Free(ActorPaletteSlots *slots, int first, BOOL sub) {
    int engine = sub ? 1 : 0;
    unsigned int i;

    for (i = first; first == slots->slots[engine][i]; i++) {
        slots->slots[engine][i] = PALETTE_SLOT_FREE;
    }
}

static u32 ActorTool_LoadPalettes(ActorPaletteSlots *slots, ArcTool *arc, u32 fileId, BOOL sub, u32 count, u32 heapId) {
    int first = ActorPaletteSlots_Alloc(slots, count, sub);

    return CellActorSystem_LoadPlttRange(arc, fileId, sub, first * 32, 0, count, heapId);
}

static u32 ActorTool_LoadPalette(ActorPaletteSlots *slots, ArcTool *arc, u32 fileId, BOOL sub, u32 count, u32 heapId) {
    int first = ActorPaletteSlots_Alloc(slots, count, sub);

    return CellActorSystem_LoadPlttEx(arc, fileId, sub, first * 32, heapId);
}

u32 ActorTool_LoadPalettesFade(PaletteFade *fade, ActorPaletteSlots *slots, ArcTool *arc, u32 fileId, BOOL sub,
                               u32 count, u32 heapId) {
    u16 vram;
    u32 palette;

    if (sub == FALSE) {
        vram = PALFADE_VRAM_MAIN_OBJ;
    } else {
        vram = PALFADE_VRAM_SUB_OBJ;
    }
    palette = ActorTool_LoadPalettes(slots, arc, fileId, sub, count, heapId);
    PaletteFade_LoadFromVRAM(fade, vram, ActorTool_GetPaletteSlot(slots, palette, sub) * 16, count * 32);
    return palette;
}

u32 ActorTool_LoadPaletteFade(PaletteFade *fade, ActorPaletteSlots *slots, ArcTool *arc, u32 fileId, BOOL sub,
                              u32 count, u32 heapId) {
    u16 vram;
    u32 palette;

    if (sub == FALSE) {
        vram = PALFADE_VRAM_MAIN_OBJ;
    } else {
        vram = PALFADE_VRAM_SUB_OBJ;
    }
    palette = ActorTool_LoadPalette(slots, arc, fileId, sub, count, heapId);
    PaletteFade_LoadFromVRAM(fade, vram, ActorTool_GetPaletteSlot(slots, palette, sub) * 16, count * 32);
    return palette;
}

static u32 ActorTool_GetPaletteSlot(ActorPaletteSlots *slots, u32 palette, BOOL sub) {
    return CellActorSystem_GetPlttVramAddr(palette, sub) / 32;
}

void ActorTool_FreePalette(ActorPaletteSlots *slots, u32 palette, BOOL sub) {
    ActorPaletteSlots_Free(slots, ActorTool_GetPaletteSlot(slots, palette, sub), sub);
    CellActorSystem_FreePltt(palette);
}
