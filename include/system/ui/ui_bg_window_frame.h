#ifndef POKEBW2_SYSTEM_UI_UI_BG_WINDOW_FRAME_H
#define POKEBW2_SYSTEM_UI_UI_BG_WINDOW_FRAME_H

#include "types.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// bgwinfrm.c: frames of BG screen data that are put on a BG, cleared and slid across it. Names are ours

// How the frames' changes reach the BG's screen: not at all, at once, or at the next VBlank
enum {
    BGWINFRAME_TRANSFER_NONE,
    BGWINFRAME_TRANSFER_NOW,
    BGWINFRAME_TRANSFER_VBLANK,
};

BGWinFrame *BGWindowFrame_Create(u32 transferMode, u32 count, HeapID heapId);
void BGWindowFrame_Delete(BGWinFrame *frames);
// Sets a frame up for a BG, with a screen of width by height tiles
void BGWindowFrame_InitFrame(BGWinFrame *frames, u32 index, u32 bg, u32 width, u32 height);
// Sets a frame's screen data from a buffer, or from an NSCR file
void BGWindowFrame_SetScreen(BGWinFrame *frames, u32 index, u16 *screen);
void BGWindowFrame_LoadScreen(BGWinFrame *frames, u32 index, u32 arcId, u32 fileId, BOOL compressed);
void BGWindowFrame_LoadScreenArc(BGWinFrame *frames, u32 index, ArcTool *arc, u32 fileId, BOOL compressed);
// Puts a frame on its BG at a position, in tiles, cut to its area; or again where it is
void BGWindowFrame_Put(BGWinFrame *frames, u32 index, s8 x, s8 y);
void BGWindowFrame_Show(BGWinFrame *frames, u32 index);
// Clears the part of the BG that a frame covers
void BGWindowFrame_Hide(BGWinFrame *frames, u32 index);
// Moves a frame by a step count times, one step each time BGWindowFrame_UpdateMoves runs
void BGWindowFrame_StartMove(BGWinFrame *frames, u32 index, s8 moveX, s8 moveY, u8 count);
// Moves the frames, every frame
void BGWindowFrame_UpdateMoves(BGWinFrame *frames);
// Moves a frame a step; FALSE once it has arrived
BOOL BGWindowFrame_MoveStep(BGWinFrame *frames, u32 index);
// Whether a frame is still moving
BOOL BGWindowFrame_IsMoving(BGWinFrame *frames, u32 index);
// Sets the palette of an area of a frame's screen data
void BGWindowFrame_SetPalette(BGWinFrame *frames, u32 index, u8 x, u8 y, u8 width, u8 height, u8 palette);
// Writes a window's tiles into a frame's screen data, at the window's position
void BGWindowFrame_WriteBmpWindow(BGWinFrame *frames, u32 index, BmpWin *window);
u16 *BGWindowFrame_GetScreen(BGWinFrame *frames, u32 index);
// The BG a frame is on
u8 BGWindowFrame_GetBG(BGWinFrame *frames, u32 index);
// A frame's position and size, in tiles; any pointer may be NULL
void BGWindowFrame_GetPosition(BGWinFrame *frames, u32 index, s8 *x, s8 *y);
void BGWindowFrame_GetSize(BGWinFrame *frames, u32 index, u16 *width, u16 *height);
// Sets the area of the BG that a frame shows in, in tiles; the default is the whole screen
void BGWindowFrame_SetArea(BGWinFrame *frames, u32 index, s8 left, s8 right, s8 top, s8 bottom);

#endif // POKEBW2_SYSTEM_UI_UI_BG_WINDOW_FRAME_H
