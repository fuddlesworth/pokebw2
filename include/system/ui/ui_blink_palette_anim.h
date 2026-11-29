#ifndef POKEBW2_SYSTEM_UI_UI_BLINK_PALETTE_ANIM_H
#define POKEBW2_SYSTEM_UI_UI_BLINK_PALETTE_ANIM_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// A palette animation for cursors: it fades part of a palette back and forth between two sets of colors, or blinks
// between them a few times when a choice is made. Our names

// The palette to animate, a BG frame from 0 to 7 or the main or sub engine's OBJ palette
#define BLINK_PALETTE_ANIM_OBJ_MAIN 0xfffe
#define BLINK_PALETTE_ANIM_OBJ_SUB 0xffff

// Animates count colors from offset in the palette
BlinkPaletteAnim *BlinkPaletteAnim_Create(u16 offset, u16 count, u16 palette, HeapID heapId);
// Loads the two sets of colors from offsets startPosition and endPosition of a palette file
void BlinkPaletteAnim_SetPaletteBufferArc(BlinkPaletteAnim *anm, u32 arcId, u32 fileId, u32 startPosition,
                                          u32 endPosition);
void BlinkPaletteAnim_SetPaletteBufferArcTool(BlinkPaletteAnim *anm, ArcTool *arc, u32 fileId, u32 startPosition,
                                              u32 endPosition);
void BlinkPaletteAnim_Free(BlinkPaletteAnim *anm);
// Steps the animation and queues the colors for the next V-blank
void BlinkPaletteAnim_Main(BlinkPaletteAnim *anm);
// Restarts the fade from the start colors, or from a point of its cycle (0x10000 for a full cycle)
void BlinkPaletteAnim_InitAnim(BlinkPaletteAnim *anm);
void BlinkPaletteAnim_SetAnimCount(BlinkPaletteAnim *anm, u16 count);
// Starts blinking, and whether the blinking is over
void BlinkPaletteAnim_StartBlink(BlinkPaletteAnim *anm);
BOOL BlinkPaletteAnim_IsBlinkEnd(BlinkPaletteAnim *anm);

#endif // POKEBW2_SYSTEM_UI_UI_BLINK_PALETTE_ANIM_H
