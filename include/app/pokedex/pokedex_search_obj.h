#ifndef POKEBW2_APP_POKEDEX_POKEDEX_SEARCH_OBJ_H
#define POKEBW2_APP_POKEDEX_POKEDEX_SEARCH_OBJ_H

#include "types.h"
#include "app/pokedex/pokedex_search_main.h"
#include "app/ui/ui_touch_bar.h"

// pokedex_search_obj.c: the actors of the Pokédex's search screen. The ROM doesn't name this file; pokedex_search_obj.c
// is a guess after pokedex_search_main.c. The names are ours

// The touch bar resource's animation sequences
enum {
    POKEDEX_SEARCH_TOUCHBAR_ANIM_EXIT = TOUCHBAR_SEQUENCE_CLOSE,
    POKEDEX_SEARCH_TOUCHBAR_ANIM_RETURN = TOUCHBAR_SEQUENCE_RETURN,
    POKEDEX_SEARCH_TOUCHBAR_ANIM_PAGE_UP = TOUCHBAR_SEQUENCE_LEFT,
    POKEDEX_SEARCH_TOUCHBAR_ANIM_PAGE_DOWN = TOUCHBAR_SEQUENCE_RIGHT,
    POKEDEX_SEARCH_TOUCHBAR_ANIM_SHORTCUT_OFF = TOUCHBAR_SEQUENCE_CHECK_OFF,
    POKEDEX_SEARCH_TOUCHBAR_ANIM_SHORTCUT_ON = TOUCHBAR_SEQUENCE_CHECK_ON,
    POKEDEX_SEARCH_TOUCHBAR_ANIM_EXIT_PRESS = TOUCHBAR_SEQUENCE_CLOSE_PRESSED,
    POKEDEX_SEARCH_TOUCHBAR_ANIM_RETURN_PRESS = TOUCHBAR_SEQUENCE_RETURN_PRESSED,
    POKEDEX_SEARCH_TOUCHBAR_ANIM_PAGE_UP_PRESS = TOUCHBAR_SEQUENCE_LEFT_PRESSED,
    POKEDEX_SEARCH_TOUCHBAR_ANIM_PAGE_DOWN_PRESS = TOUCHBAR_SEQUENCE_RIGHT_PRESSED,
    POKEDEX_SEARCH_TOUCHBAR_ANIM_EXIT_SEARCHING = TOUCHBAR_SEQUENCE_CLOSE_INACTIVE,
    POKEDEX_SEARCH_TOUCHBAR_ANIM_RETURN_SEARCHING = TOUCHBAR_SEQUENCE_RETURN_INACTIVE,
    POKEDEX_SEARCH_TOUCHBAR_ANIM_PAGE_UP_DISABLED = TOUCHBAR_SEQUENCE_LEFT_INACTIVE,
    POKEDEX_SEARCH_TOUCHBAR_ANIM_PAGE_DOWN_DISABLED = TOUCHBAR_SEQUENCE_RIGHT_INACTIVE,
    POKEDEX_SEARCH_TOUCHBAR_ANIM_SHORTCUT_OFF_SEARCHING = TOUCHBAR_SEQUENCE_CHECK_OFF_INACTIVE,
    POKEDEX_SEARCH_TOUCHBAR_ANIM_SHORTCUT_ON_SEARCHING = TOUCHBAR_SEQUENCE_CHECK_ON_INACTIVE,
};

void PokedexSearchObj_Init(PokedexSearchWork *work);
void PokedexSearchObj_Exit(PokedexSearchWork *work);
void PokedexSearchObj_Update(PokedexSearchWork *work);
void PokedexSearchObj_SetAnimSequence(PokedexSearchWork *work, u32 id, u32 anm);
// Sets an actor's animation and plays it
void PokedexSearchObj_SetAnim(PokedexSearchWork *work, u32 id, u32 anm);
u32 PokedexSearchObj_GetAnim(PokedexSearchWork *work, u32 id);
BOOL PokedexSearchObj_IsAnimPlaying(PokedexSearchWork *work, u32 id);
void PokedexSearchObj_SetVisible(PokedexSearchWork *work, u32 id, BOOL visible);
BOOL PokedexSearchObj_IsVisible(PokedexSearchWork *work, u32 id);
void PokedexSearchObj_SetBlend(PokedexSearchWork *work, u32 id, BOOL blend);
void PokedexSearchObj_SetPosition(PokedexSearchWork *work, u32 id, s16 x, s16 y, u16 surface);
void PokedexSearchObj_GetPosition(PokedexSearchWork *work, u32 id, s16 *x, s16 *y, u16 surface);
void PokedexSearchObj_SetBGPriority(PokedexSearchWork *work, u32 id, u32 priority);
// Hides the actors of the lists
void PokedexSearchObj_HideList(PokedexSearchWork *work);
// Show the actors of each page
void PokedexSearchObj_SetMain(PokedexSearchWork *work);
void PokedexSearchObj_SetOrder(PokedexSearchWork *work);
void PokedexSearchObj_SetInitial(PokedexSearchWork *work);
void PokedexSearchObj_SetType(PokedexSearchWork *work);
void PokedexSearchObj_SetColor(PokedexSearchWork *work);
void PokedexSearchObj_SetShape(PokedexSearchWork *work);
// The chosen shape on the top screen
void PokedexSearchObj_PutShape(PokedexSearchWork *work);
// The shapes of the rows on both screens, from the list's scroll
void PokedexSearchObj_PutShapeIcons(PokedexSearchWork *work);
// Puts the scroll bar where the list's scroll is
void PokedexSearchObj_UpdateScrollBar(PokedexSearchWork *work);
// Dims the page buttons at the list's ends; keep leaves one that is playing its press alone
void PokedexSearchObj_SetPageButtons(PokedexSearchWork *work, BOOL keep);
// A mark at y of the touch screen's rows, or of the top screen's
void PokedexSearchObj_PutMark(PokedexSearchWork *work, int index, s16 y, BOOL touchScreen);
void PokedexSearchObj_HideMarks(PokedexSearchWork *work);
// The mark of a row of the touch screen, or none
void PokedexSearchObj_PutRowMark(PokedexSearchWork *work, u16 row, BOOL visible);
void PokedexSearchObj_PutTypeMarks(PokedexSearchWork *work, u8 type1, u8 type2);
void PokedexSearchObj_PutShapeMark(PokedexSearchWork *work, s16 y, BOOL touchScreen);
void PokedexSearchObj_PutShapeRowMark(PokedexSearchWork *work, u16 row, BOOL visible);
// The mark of a list's item, if its row is on either screen
void PokedexSearchObj_PutItemMark(PokedexSearchWork *work, u32 index, u16 item);
void PokedexSearchObj_PutShapeItemMark(PokedexSearchWork *work);
void PokedexSearchObj_PutShapeIcon(PokedexSearchWork *work, u16 shape, s16 y, BOOL touchScreen);
// Move the marks and the shapes with the list's rows
void PokedexSearchObj_ScrollMarks(PokedexSearchWork *work, s8 delta);
void PokedexSearchObj_ScrollShapeIcons(PokedexSearchWork *work, s8 delta);
// The search's progress bar after count frames
void PokedexSearchObj_MoveLoadingBar(PokedexSearchWork *work, u32 count);

#endif // POKEBW2_APP_POKEDEX_POKEDEX_SEARCH_OBJ_H
