#ifndef POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_FADE_H
#define POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_FADE_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// The Battle Recorder's fades between its screens (br_fade.c): by the master brightness, by alpha blending, or to its
// color with the palettes

// The screens a fade applies to
#define BATTLE_RECORDER_FADE_DISPLAY_MAIN 0x1
#define BATTLE_RECORDER_FADE_DISPLAY_SUB 0x2
#define BATTLE_RECORDER_FADE_DISPLAY_BOTH (BATTLE_RECORDER_FADE_DISPLAY_MAIN | BATTLE_RECORDER_FADE_DISPLAY_SUB)

// How a fade is done
enum {
    // The master brightness, to black or to white
    BATTLE_RECORDER_FADE_TYPE_MASTER_BRIGHT_BLACK,
    BATTLE_RECORDER_FADE_TYPE_MASTER_BRIGHT_WHITE,
    BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
    // The palettes, to the color. A display of 0xf fades sub BG palettes 12 and 13 to white instead
    BATTLE_RECORDER_FADE_TYPE_PLTT,
    // To white on the main screen and by alpha on the sub screen
    BATTLE_RECORDER_FADE_TYPE_MASTER_BRIGHT_AND_ALPHA,
};

// Whether a fade shows the screens or hides them
enum {
    BATTLE_RECORDER_FADE_DIRECTION_IN,
    BATTLE_RECORDER_FADE_DIRECTION_OUT,
};

BattleRecorderFade *BattleRecorderFade_Init(HeapID heapId);
void BattleRecorderFade_Exit(BattleRecorderFade *p_work);
void BattleRecorderFade_Main(BattleRecorderFade *p_work);
void BattleRecorderFade_StartFade(BattleRecorderFade *p_work, u32 type, u32 display, u32 dir);
// sync is the master brightness's frames per step, or the steps of the alpha and palette fades, 16 / the fade
// update frequency if 0
void BattleRecorderFade_StartFadeEx(BattleRecorderFade *p_work, u32 type, u32 display, u32 dir, u32 sync);
BOOL BattleRecorderFade_IsEnd(const BattleRecorderFade *cp_work);
// Copies the palettes in VRAM to the fade's buffers
void BattleRecorderFade_LoadPltt(BattleRecorderFade *p_work);
void BattleRecorderFade_SetColor(BattleRecorderFade *p_work, u16 color);
// Sets the screens' palettes to the color
void BattleRecorderFade_FillColor(BattleRecorderFade *p_work, u32 display);
// Sets the alpha of the screens' BGs, hiding them at 0
void BattleRecorderFade_SetAlpha(BattleRecorderFade *p_work, u32 display, u32 ev);
// Loads a palette into one of the fade's PaletteFade buffers
void BattleRecorderFade_LoadPlttArc(BattleRecorderFade *p_work, ArcTool *handle, u32 fileId, u32 buffer, u32 offset,
                                    u32 size, HeapID heapId);

// PLTT-only override: sub BG palettes 12 and 13 fade to white.
#define BATTLE_RECORDER_FADE_PLTT_SUB_BG12_13_WHITE 0xf

#endif // POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_FADE_H
