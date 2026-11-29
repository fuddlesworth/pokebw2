#ifndef POKEBW2_BATTLE_SELECT_SELECT_SCENARIO_GRAPHIC_H
#define POKEBW2_BATTLE_SELECT_SELECT_SCENARIO_GRAPHIC_H

#include "types.h"
#include "battle/select/select_scenario_main.h"
#include "struct_decls.h"

// The scenario screen's graphics, windows, touch rectangles and actors (b_scenario_graphic.c, a guessed name).
// Every name here is ours.

void BattleScenarioGraphic_LoadBG(BattleScenarioWork *work);
// Scrolls the pages' BG to a page
void BattleScenarioGraphic_ScrollBG(BattleScenarioWork *work, int page);
void BattleScenarioGraphic_CreateWindows(BattleScenarioWork *work, int page);
// Prints in the screen's font, or the small one; keep leaves what the window holds
void BattleScenarioGraphic_Print(BattleScenarioWork *work, u32 window, int x, int y, StringBuf *str, u32 align,
                                 u16 color, BOOL smallFont, BOOL keep);
void BattleScenarioGraphic_PrintNumber(BattleScenarioWork *work, u32 window, int x, int y, int number, u32 digits,
                                       u32 align, BOOL smallFont);
void BattleScenarioGraphic_FreeWindows(BattleScenarioWork *work);
void BattleScenarioGraphic_ClearWindow(BattleScenarioWork *work, u32 window);
void BattleScenarioGraphic_UpdatePrint(BattleScenarioWork *work);
// The index of the page's rectangle that is touched, or a negative value
s32 BattleScenarioGraphic_GetTouched(BattleScenarioWork *work, int page);
void BattleScenarioGraphic_SetTypeIcon(BattleScenarioWork *work, int index, u32 unused, u32 type);
void BattleScenarioGraphic_SetIconPalette(BattleScenarioWork *work, int index, u32 species, u32 sex);
void BattleScenarioGraphic_InitActors(BattleScenarioWork *work);
void BattleScenarioGraphic_FreeActors(BattleScenarioWork *work);
void BattleScenarioGraphic_SetActorVisible(BattleScenarioWork *work, int group, int index, BOOL visible);
void BattleScenarioGraphic_UpdateCursor(BattleScenarioWork *work, BOOL show, int page, int cursor);
void BattleScenarioGraphic_SetButtonsVisible(BattleScenarioWork *work, int page, BOOL unused);
void BattleScenarioGraphic_SetButtonAnim(BattleScenarioWork *work, int button, u32 sequence);
BOOL BattleScenarioGraphic_IsButtonAnimating(BattleScenarioWork *work, int button);
// Flashes one of a page's choices
void BattleScenarioGraphic_StartFlash(BattleScenarioWork *work, int button);
void BattleScenarioGraphic_UpdateFlash(BattleScenarioWork *work);
BOOL BattleScenarioGraphic_IsFlashing(BattleScenarioWork *work);
void BattleScenarioGraphic_SetPlateVisible(BattleScenarioWork *work, int page);
// Puts the marker on one of the script page's two lines
void BattleScenarioGraphic_SetMarker(BattleScenarioWork *work, int line, u32 unused, BOOL visible);

#endif // POKEBW2_BATTLE_SELECT_SELECT_SCENARIO_GRAPHIC_H
