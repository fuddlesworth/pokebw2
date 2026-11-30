#ifndef POKEBW2_APP_POKEDEX_POKEDEX_LIST_OBJ_H
#define POKEBW2_APP_POKEDEX_POKEDEX_LIST_OBJ_H

#include "types.h"
#include "app/pokedex/pokedex_list_main.h"
#include "app/ui/ui_touch_bar.h"

// pokedex_list_obj.c: the actors of the Pokédex's list. The ROM doesn't name this file; pokedex_list_obj.c is a guess
// after the search screen's pokedex_search_obj.c. The names are ours

// The animations of the page buttons: ready, pressed and unavailable
enum {
    POKEDEX_LIST_PAGE_UP_ANIM_READY = TOUCHBAR_SEQUENCE_LEFT,
    POKEDEX_LIST_PAGE_DOWN_ANIM_READY = TOUCHBAR_SEQUENCE_RIGHT,
    POKEDEX_LIST_PAGE_UP_ANIM_PRESSED = TOUCHBAR_SEQUENCE_LEFT_PRESSED,
    POKEDEX_LIST_PAGE_DOWN_ANIM_PRESSED = TOUCHBAR_SEQUENCE_RIGHT_PRESSED,
    POKEDEX_LIST_PAGE_UP_ANIM_UNAVAILABLE = TOUCHBAR_SEQUENCE_LEFT_INACTIVE,
    POKEDEX_LIST_PAGE_DOWN_ANIM_UNAVAILABLE = TOUCHBAR_SEQUENCE_RIGHT_INACTIVE,
};

void PokedexListObj_Init(PokedexListWork *work);
void PokedexListObj_Exit(PokedexListWork *work);
void PokedexListObj_Update(PokedexListWork *work);
void PokedexListObj_SetAnimSequence(PokedexListWork *work, u32 id, u32 anm);
void PokedexListObj_EndAnim(PokedexListWork *work, u32 id);
// Sets an actor's animation and plays it
void PokedexListObj_SetAnim(PokedexListWork *work, u32 id, u32 anm);
u32 PokedexListObj_GetAnim(PokedexListWork *work, u32 id);
BOOL PokedexListObj_IsAnimPlaying(PokedexListWork *work, u32 id);
void PokedexListObj_SetVisible(PokedexListWork *work, u32 id, BOOL visible);
BOOL PokedexListObj_IsVisible(PokedexListWork *work, u32 id);
void PokedexListObj_SetBlend(PokedexListWork *work, u32 id, BOOL blend);
void PokedexListObj_SetPosition(PokedexListWork *work, u32 id, s16 x, s16 y, u16 surface);
void PokedexListObj_GetPosition(PokedexListWork *work, u32 id, s16 *x, s16 *y, u16 surface);
// Stops the blinking of the cursor's palette
void PokedexListObj_StopBlink(PokedexListWork *work, BOOL stopped);
// The picture of a species, or the picture of an unknown one for 0
void PokedexListObj_PutMon(PokedexListWork *work, u16 species);
// The icon of a species in a row at y of the touch screen's rows, or of the top screen's
void PokedexListObj_PutIcon(PokedexListWork *work, u16 species, s16 y, BOOL touchScreen);
// Moves the icons with the list's rows
void PokedexListObj_ScrollIcons(PokedexListWork *work, s8 delta);
// Remembers the icons that are shown, and hides those when the list jumps
void PokedexListObj_SaveIcons(PokedexListWork *work);
void PokedexListObj_HideSavedIcons(PokedexListWork *work);
// Animates the icon of a row of the touch screen, and stops the others
void PokedexListObj_SelectIcon(PokedexListWork *work, u32 row);
// Puts the scroll bar where the list's scroll is
void PokedexListObj_UpdateScrollBar(PokedexListWork *work);
// Dims the page buttons at the list's ends; keep leaves one that is playing its press alone
void PokedexListObj_SetPageButtons(PokedexListWork *work, BOOL keep);

#endif // POKEBW2_APP_POKEDEX_POKEDEX_LIST_OBJ_H
