// The ROM names this file el_scoreboard.c.
#include "types.h"
#include "field/map/map.h"
#include "field/menu/menu_electronic_scoreboard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// A texture or palette offset for which no resource was created
#define ELECTRONIC_SCOREBOARD_OFFSET_NONE (-1)

struct ElectronicScoreboard {
    u32 unk0;
    u16 widthIndex;
    u16 heightIndex;
    u32 texVramKey;
    u32 plttVramKey;
    u32 texOffset;
    u32 plttOffset;
    u32 frame;
};

struct ElectronicScoreboardPaletteTarget {
    u32 plttVramKey;
    u32 vramOffset;
};

// Declared in reverse, as the compiler emits them in reverse order
static const u16 sScoreboardPalette3[4] = { 0x0000, 0x18c6, 0x0d73, 0x021f };
static const u16 sScoreboardPalette2[4] = { 0x0000, 0x2108, 0x0d73, 0x021f };
static const u16 sScoreboardPalette1[4] = { 0x0000, 0x18c6, 0x0df3, 0x031f };
static const u16 sScoreboardPalette0[4] = { 0x0000, 0x2108, 0x0df3, 0x031f };

static const u16 *sScoreboardPalettes[4] = { sScoreboardPalette3, sScoreboardPalette2, sScoreboardPalette1,
                                             sScoreboardPalette0 };

void ElectronicScoreboard_UploadPalette(ElectronicScoreboardPaletteTarget *target, s32 frame);

ElectronicScoreboard *ElectronicScoreboard_Create(G3DResource *texture, const char *texName, const char *plName,
                                                  const StringBuf *text, u16 x, u16 y, HeapID heapId) {
    G3DTextDrawResource resource;
    ElectronicScoreboard *board = GFL_HeapAllocate(heapId, sizeof(ElectronicScoreboard), TRUE, "el_scoreboard.c", 412);

    board->unk0 = 0;
    board->widthIndex = G3DTextDraw_GetTexDimCount() - 1;
    board->heightIndex = G3DTextDraw_GetTexDimCount() - 1;
    board->texOffset = ELECTRONIC_SCOREBOARD_OFFSET_NONE;
    board->plttOffset = ELECTRONIC_SCOREBOARD_OFFSET_NONE;
    if (G3DTextDraw_CreateResource(texture, texName, 0, plName, text, x, y, 0xc40, heapId, &resource)) {
        board->texVramKey = resource.texVramKey;
        board->plttVramKey = resource.plttVramKey;
        board->texOffset = resource.texOffset;
        board->widthIndex = resource.widthIndex;
        board->heightIndex = resource.heightIndex;
        board->plttOffset = resource.plttOffset;
        board->frame = 0;
    }
    return board;
}

void ElectronicScoreboard_Free(ElectronicScoreboard *board) {
    GFL_HeapFree(board);
}

void ElectronicScoreboard_Update(ElectronicScoreboard *board) {
    ElectronicScoreboardPaletteTarget target;

    board->frame++;
    if (board->plttOffset != ELECTRONIC_SCOREBOARD_OFFSET_NONE) {
        target.plttVramKey = board->plttVramKey;
        target.vramOffset = board->plttOffset;
        ElectronicScoreboard_UploadPalette(&target, board->frame);
    }
}

void ElectronicScoreboard_UploadPalette(ElectronicScoreboardPaletteTarget *target, s32 frame) {
    NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_3D_TEX_PLTT, target->vramOffset + (u16)target->plttVramKey * 8,
                                       sScoreboardPalettes[(frame & 0x1f) / 8], 8);
}
