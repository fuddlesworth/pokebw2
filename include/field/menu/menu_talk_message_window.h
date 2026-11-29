#ifndef POKEBW2_FIELD_MENU_MENU_TALK_MESSAGE_WINDOW_H
#define POKEBW2_FIELD_MENU_MENU_TALK_MESSAGE_WINDOW_H

#include "types.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "struct_decls.h"
#include "system/ui/ui_print_system.h"

// The field's talk windows (talkmsgwin.c, overlay 36): 32 numbered windows, framed in a BG's screen, that print a
// string and can point a tail at a spot in the 3D scene, and the frame drawn around other windows. The field's message
// BG (field_msgbg.c) uses them, and other overlays draw the frame around their own windows with overlay 36 loaded.
// loadTexture_wrapper and the ActorMsgWin_ functions are swan's names; the others are unnamed

// The frame's styles, drawn with the frame's characters: rounded corners, spikes, and bumps
enum {
    TALKMSG_WINDOW_FRAME_NORMAL,
    TALKMSG_WINDOW_FRAME_SPIKY,
    TALKMSG_WINDOW_FRAME_BUMPY,
};

// Where a window's tail leaves its frame. Given to ActorMessageWindow_CreateAtTop and
// ActorMessageWindow_CreateAtBottom, NONE picks the side the target is on
enum {
    TALKMSG_WINDOW_TAIL_NONE,
    TALKMSG_WINDOW_TAIL_TOP,
    TALKMSG_WINDOW_TAIL_BOTTOM,
    TALKMSG_WINDOW_TAIL_LEFT,
    TALKMSG_WINDOW_TAIL_RIGHT,
    TALKMSG_WINDOW_TAIL_TOP_LEFT,
    TALKMSG_WINDOW_TAIL_TOP_RIGHT,
    TALKMSG_WINDOW_TAIL_BOTTOM_LEFT,
    TALKMSG_WINDOW_TAIL_BOTTOM_RIGHT,
};

typedef struct {
    HeapID heapId;
    // The camera the tails are projected with; NULL when no window has a tail
    G3DCamera *camera;
    Font *font;
    // The frame's first character in the BG
    u16 frameChar;
    u32 bg;
    // The frame's palette and the windows' palette
    u8 framePalette;
    u8 windowPalette;
} TalkMessageWindowSetup;

// Loads the frame's characters and palette to the BG and allocates the tails' texture and palette in VRAM
TalkMessageWindowSystem *TalkMessageWindowSystem_Create(const TalkMessageWindowSetup *setup);
// Loads the tails' texture and palette
void loadTexture_wrapper(TalkMessageWindowSystem *sys);
// Once a frame: runs the windows' print streams and opens, moves and closes them
void TalkMessageWindowSystem_Update(TalkMessageWindowSystem *sys);
void TalkMessageWindow_EndUpdate(TalkMessageWindowSystem *sys);
// Draws the tails and the windows opening and closing
void TalkMessageWindowSystem_Draw(TalkMessageWindowSystem *sys);
void TalkMessageWindowSystem_Free(TalkMessageWindowSystem *sys);
// Creates window index at a place of the screen, without a tail, and prints strbuf at textX and textY when opened. A
// frameType is a TALKMSG_WIN_FRAME_ style
void TalkMessageWindow_SetupPlainWindow(TalkMessageWindowSystem *sys, u32 index, StringBuf *stringBuffer, u8 x, u8 y,
                                        u8 width, u8 height, u32 unused, u32 frameType, u32 wait, u8 textX, u8 textY);
// Create window index across the top or the bottom of the screen with a tail pointing at target, or at the bottom when
// target is in the top half of the screen. tail picks the tail's corner, or TALKMSG_WINDOW_TAIL_NONE for the side of
// the screen target is on
void ActorMessageWindow_CreateAtTop(TalkMessageWindowSystem *sys, u32 index, const VecFx32 *target,
                                    StringBuf *stringBuffer, u8 unused, u32 frameType, u32 tail, u32 wait);
void ActorMessageWindow_CreateAtBottom(TalkMessageWindowSystem *sys, u32 index, const VecFx32 *target,
                                       StringBuf *stringBuffer, u8 unused, u32 frameType, u32 tail, u32 wait);
void ActorMessageWindow_CreateAtAutoPosition(TalkMessageWindowSystem *sys, u32 index, const VecFx32 *target,
                                             StringBuf *stringBuffer, u8 unused, u32 frameType, u32 wait);
// Deletes window index, opens it and closes it
void TalkMessageWindow_Release(TalkMessageWindowSystem *sys, u32 index);
void TalkMessageWindow_Open(TalkMessageWindowSystem *sys, u32 index);
void TalkMessageWindow_Close(TalkMessageWindowSystem *sys, u32 index);
// Whether window index is free, and whether it is open
BOOL TalkMessageWindow_IsWindowFree(TalkMessageWindowSystem *sys, u32 index);
BOOL TalkMessageWindow_IsWindowShown(TalkMessageWindowSystem *sys, u32 index);
PrintStream *TalkMessageWindow_GetPrintStream(TalkMessageWindowSystem *sys, u32 index);
BmpWindow *TalkMessageWindow_GetBmpWindow(TalkMessageWindowSystem *sys, u32 index);
// Prints another string in window index, or only stops the printing when strbuf is NULL
void TalkMessageWindow_Reprint(TalkMessageWindowSystem *sys, u32 index, StringBuf *stringBuffer, u32 wait);
// Creates a window with the talk window's frame, draws the frame around a window, and clears it, then also frees the
// window
BmpWindow *TalkMessageWindow_AddFrameWindow(TalkMessageWindowSystem *sys, u8 x, u8 y, u8 width, u8 height,
                                            u32 frameType);
void TalkMessageWindow_DrawWindowFrame(TalkMessageWindowSystem *sys, BmpWindow *window, u32 frameType);
void TalkMessageWindow_ClearWindowFrame(TalkMessageWindowSystem *sys, BmpWindow *window);
void TalkMessageWindow_DeleteFrameWindow(TalkMessageWindowSystem *sys, BmpWindow *window);
// Loads the frame's characters and palette again
void TalkMessageWindow_ReloadFrameGraphics(TalkMessageWindowSystem *sys);

#endif // POKEBW2_FIELD_MENU_MENU_TALK_MESSAGE_WINDOW_H
