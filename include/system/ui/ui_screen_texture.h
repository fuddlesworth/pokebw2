#ifndef POKEBW2_SYSTEM_UI_UI_SCREEN_TEXTURE_H
#define POKEBW2_SYSTEM_UI_UI_SCREEN_TEXTURE_H

#include "types.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/heap/heap.h"

// A texture of the screen: the display capture writes the main engine's output to one of VRAM banks A to D, and a
// texture resource points at it so that 3D models can draw it. Function names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0), though the file is not part of GFL

// The capture banks, 0 to 3 for VRAM banks A to D
enum {
    SCREEN_TEXTURE_BANK_A,
    SCREEN_TEXTURE_BANK_B,
    SCREEN_TEXTURE_BANK_C,
    SCREEN_TEXTURE_BANK_D,
};

// A texture resource of one 256x192 direct color texture, at the capture bank in the texture VRAM
G3DResource *GFL_G3DScreenTexCreate(HeapID heapId, u32 bank);
// Captures the screen to the bank over the next frames, then copies it to destBank if that is another bank
void GFL_G3DScreenTexCapture(u32 bank, u32 destBank);
// Draws the actor with a fixed camera that looks at it from the front, turned a quarter around the X axis
void GFL_G3DAnimMdlDrawHeadless(G3DActor *actor);

#endif // POKEBW2_SYSTEM_UI_UI_SCREEN_TEXTURE_H
