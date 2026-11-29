#ifndef POKEBW2_COMMUNICATION_POKEMON_TRADE_POKEMON_TRADE_2D_H
#define POKEBW2_COMMUNICATION_POKEMON_TRADE_POKEMON_TRADE_2D_H

#include "types.h"
#include "app/ui/ui_scene.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "struct_decls.h"

// Overlay 139's OBJ resources, and the actor made of them
struct PokemonTradeSprite {
    UIObjResource res;
    CellActor *actor;
};

// Works out the colours of this machine's box, one a frame, and the party's after the last box; TRUE when that is
// done
BOOL PokemonTrade2D_BuildMarkingTablesFrom(PokemonTradeWork *wk, int box);
// Create the cell actor system for the trade demo, which has few sprites, and for the trade
void PokemonTrade2D_InitCellActorSystemMain(PokemonTradeWork *wk);
// Whether a species' name starts with an initial, from 0 for A
BOOL PokemonTrade2D_IsBoxIconMatch(u32 species, u32 initial);
void PokemonTrade2D_PlaceBoxIconActors(PokemonTradeWork *wk);
int PokemonTrade2D_GetScrollColumn(PokemonTradeWork *wk);
// Whether the cursor's column is on screen, and the third column on screen, where the cursor goes if not
BOOL PokemonTrade2D_GetVisibleColumnRange(PokemonTradeWork *wk, int *column);
void PokemonTrade2D_InitCellActorSystemSub(PokemonTradeWork *wk);
void PokemonTrade2D_LoadSubBackgroundGfx(PokemonTradeWork *wk);
void PokemonTrade2D_NoOp(PokemonTradeWork *wk);
void PokemonTrade2D_LoadSummaryBackground(PokemonTradeWork *wk, int side, int page);
void PokemonTrade2D_LoadBackgroundGfx(PokemonTradeWork *wk);
void PokemonTrade2D_FreeBackgroundPalette(PokemonTradeWork *wk);
void PokemonTrade2D_LoadMainGfxAndMessageWindow(PokemonTradeWork *wk);
void PokemonTrade2D_CreateFontResource(PokemonTradeWork *wk);
void PokemonTrade2D_FreeMainResources(PokemonTradeWork *wk);
void PokemonTrade2D_RegisterIconCharResources(PokemonTradeWork *wk);
void PokemonTrade2D_ClearSummaryBackground(PokemonTradeWork *wk);
void PokemonTrade2D_DrawBoxGridScreen(PokemonTradeWork *wk);
void PokemonTrade2D_CreateBoxWindows(PokemonTradeWork *wk);
void PokemonTrade2D_CreateBoxIconActors(PokemonTradeWork *wk);
void PokemonTrade2D_DeleteAllBoxIcons(PokemonTradeWork *wk);
void PokemonTrade2D_DeleteOfferIcons(PokemonTradeWork *wk);
void PokemonTrade2D_DeleteBoxWindows(PokemonTradeWork *wk);
void PokemonTrade2D_DrawBoxNames(PokemonTradeWork *wk);
// Greys an icon out or not
void PokemonTrade2D_SetIconObjMode(PokemonTradeWork *wk, CellActor *icon, BOOL grey);
// The Pokémon icon at a point of the screen. If asked, the box and slot of its Pokémon, NULL if the icon shows none,
// and the column of the strip, the row and the icon column it is in
CellActor *PokemonTrade2D_HitTestBoxIcons(PokemonTradeWork *wk, int x, int y, int *box, int *slot, int *column,
                                          int *row, int *index);
// Sets up the strip's icons for its scroll, loading their characters in the V-blank if asked
void PokemonTrade2D_UpdateVisibleColumns(BoxSaveAccessor *boxes, PokemonTradeWork *wk, BOOL async);
// Copies the characters of the icons of a box's Pokémon, or of the party's after the last box, one box a call
void PokemonTrade2D_LoadBoxIconGfx(PokemonTradeWork *wk, int box);
// Sets up the trade demo's BGs 6 and 7, with the graphics of the trade or of the other demo
void PokemonTrade2D_SetupSummaryBgs(PokemonTradeWork *wk, BOOL other);
void PokemonTrade2D_ExitSummaryBgs(PokemonTradeWork *wk);
void PokemonTrade2D_InitDisplayAndCellActor(PokemonTradeWork *wk);
void PokemonTrade2D_SetupMainBgs(PokemonTradeWork *wk);
void PokemonTrade2D_InitG3DSystem(PokemonTradeWork *wk);
void PokemonTrade2D_SetupSubBgs(PokemonTradeWork *wk);
void PokemonTrade2D_ExitSubBgs(PokemonTradeWork *wk);
// Sets the display up for the trade, or for the trade demo
void PokemonTrade2D_SetDisplayConfig(int config);
void PokemonTrade2D_RegisterMarkerResources(PokemonTradeWork *wk);
void PokemonTrade2D_ReleaseMarkerResources(PokemonTradeWork *wk);
void PokemonTrade2D_RegisterIconSpriteResources(PokemonTradeWork *wk);
void PokemonTrade2D_DeleteMarkingIcon(PokemonTradeSprite *sprite);
void PokemonTrade2D_LoadMainPalette(PokemonTradeWork *wk);
void PokemonTrade2D_CreateTouchbarActors(PokemonTradeWork *wk);
void PokemonTrade2D_DeleteTouchbarActors(PokemonTradeWork *wk);
void PokemonTrade2D_CreateMarkingIcon(PokemonTradeWork *wk, int side, PartyPkm *pkm);
void PokemonTrade2D_CreatePokerusIcon(PokemonTradeWork *wk, int side, BOOL summary, PartyPkm *pkm);
void PokemonTrade2D_CreateSummaryIcons(PokemonTradeWork *wk, PartyPkm *pkm, BOOL isEgg);
void PokemonTrade2D_DeleteSummaryIcons(PokemonTradeWork *wk);
void PokemonTrade2D_UploadWindowPalette(PokemonTradeWork *wk, u32 palette, u32 type);
void PokemonTrade2D_CreateOfferWindows(PokemonTradeWork *wk);
void PokemonTrade2D_DeleteOfferWindowActors(PokemonTradeWork *wk);
void PokemonTrade2D_UpdateOfferWindowActors(PokemonTradeWork *wk);
void PokemonTrade2D_LoadSubScreenGfx(PokemonTradeWork *wk);
void PokemonTrade2D_ClearSubScreen(PokemonTradeWork *wk);
void PokemonTrade2D_PlaceTouchbarActors(PokemonTradeWork *wk, int side, BOOL level);
void PokemonTrade2D_DeleteOfferIconActor(PokemonTradeWork *wk, int side, int index);
void PokemonTrade2D_SetOfferIconsVisible(PokemonTradeWork *wk, int side, BOOL visible);
void PokemonTrade2D_CreateOfferIconActor(PokemonTradeWork *wk, int side, int index, PartyPkm *pkm, BOOL onMain,
                                         BOOL visible);
void PokemonTrade2D_UpdateOfferIconHighlight(PokemonTradeWork *wk, int side, int index);
void PokemonTrade2D_DeleteAllOfferIconActors(PokemonTradeWork *wk);
void PokemonTrade2D_CreateFloatingIconActor(PokemonTradeWork *wk, int column, int row, int x, int y, BoxPkm *pkm);
void PokemonTrade2D_DeleteFloatingIconActor(PokemonTradeWork *wk);
void PokemonTrade2D_StartIconFlight(PokemonTradeWork *wk);
BOOL PokemonTrade2D_UpdateIconFlight(PokemonTradeWork *wk);
void PokemonTrade2D_SetupSubBlend(PokemonTradeWork *wk);
void PokemonTrade2D_CreateMarkerActor(PokemonTradeWork *wk, int index);
void PokemonTrade2D_SetMarkerActorVisible(PokemonTradeWork *wk, int index, BOOL visible);
void PokemonTrade2D_DeleteMarkerActor(PokemonTradeWork *wk, int index);
void PokemonTrade2D_SetMarkerActorAnim(PokemonTradeWork *wk, u32 index);
void PokemonTrade2D_CreateMarkerButtonActor(PokemonTradeWork *wk, u32 index, int side);
void PokemonTrade2D_DeleteMarkerButtonPair(PokemonTradeWork *wk, int side);
void PokemonTrade2D_MovePickedIconActor(PokemonTradeWork *wk, int index);
void PokemonTrade2D_DeletePickedIconActor(PokemonTradeWork *wk);
BOOL PokemonTrade2D_StepCursorSlide(PokemonTradeWork *wk);
void PokemonTrade2D_SetupCursorBg(PokemonTradeWork *wk);
void PokemonTrade2D_LoadMonPalette(PokemonTradeWork *wk, int side, PartyPkm *pkm);
void PokemonTrade2D_CreateCursorActor(PokemonTradeWork *wk, u8 x, u8 y);
void PokemonTrade2D_DeleteCursorActor(PokemonTradeWork *wk);
BOOL PokemonTrade2D_ClearCursorIfDisabled(PokemonTradeWork *wk);
void PokemonTrade2D_FadePaletteAll(PokemonTradeWork *wk, BOOL dim);
// Set the planes of the main or the sub screen shown, in the next V-blank
void PokemonTrade2D_ScheduleMainPlaneVisible(PokemonTradeWork *wk, int planes);
void PokemonTrade2D_ScheduleSubPlaneVisible(PokemonTradeWork *wk, int planes);

#endif // POKEBW2_COMMUNICATION_POKEMON_TRADE_POKEMON_TRADE_2D_H
