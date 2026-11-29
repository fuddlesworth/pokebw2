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
BOOL PokemonTrade2D_BuildMarkingTablesFrom(PokemonTradeWork *work, int box);
// Create the cell actor system for the trade demo, which has few sprites, and for the trade
void PokemonTrade2D_InitCellActorSystemMain(PokemonTradeWork *work);
// Whether a species' name starts with an initial, from 0 for A
BOOL PokemonTrade2D_IsBoxIconMatch(u32 species, u32 initial);
void PokemonTrade2D_PlaceBoxIconActors(PokemonTradeWork *work);
int PokemonTrade2D_GetScrollColumn(PokemonTradeWork *work);
// Whether the cursor's column is on screen, and the third column on screen, where the cursor goes if not
BOOL PokemonTrade2D_GetVisibleColumnRange(PokemonTradeWork *work, int *column);
void PokemonTrade2D_InitCellActorSystemSub(PokemonTradeWork *work);
void PokemonTrade2D_LoadSubBackgroundGfx(PokemonTradeWork *work);
void PokemonTrade2D_NoOp(PokemonTradeWork *work);
void PokemonTrade2D_LoadSummaryBackground(PokemonTradeWork *work, int side, int page);
void PokemonTrade2D_LoadBackgroundGfx(PokemonTradeWork *work);
void PokemonTrade2D_FreeBackgroundPalette(PokemonTradeWork *work);
void PokemonTrade2D_LoadMainGfxAndMessageWindow(PokemonTradeWork *work);
void PokemonTrade2D_CreateFontResource(PokemonTradeWork *work);
void PokemonTrade2D_FreeMainResources(PokemonTradeWork *work);
void PokemonTrade2D_RegisterIconCharResources(PokemonTradeWork *work);
void PokemonTrade2D_ClearSummaryBackground(PokemonTradeWork *work);
void PokemonTrade2D_DrawBoxGridScreen(PokemonTradeWork *work);
void PokemonTrade2D_CreateBoxWindows(PokemonTradeWork *work);
void PokemonTrade2D_CreateBoxIconActors(PokemonTradeWork *work);
void PokemonTrade2D_DeleteAllBoxIcons(PokemonTradeWork *work);
void PokemonTrade2D_DeleteOfferIcons(PokemonTradeWork *work);
void PokemonTrade2D_DeleteBoxWindows(PokemonTradeWork *work);
void PokemonTrade2D_DrawBoxNames(PokemonTradeWork *work);
// Greys an icon out or not
void PokemonTrade2D_SetIconObjMode(PokemonTradeWork *work, CellActor *icon, BOOL grey);
// The Pokémon icon at a point of the screen. If asked, the box and slot of its Pokémon, NULL if the icon shows none,
// and the column of the strip, the row and the icon column it is in
CellActor *PokemonTrade2D_HitTestBoxIcons(PokemonTradeWork *work, int x, int y, int *box, int *slot, int *column,
                                          int *row, int *index);
// Sets up the strip's icons for its scroll, loading their characters in the V-blank if asked
void PokemonTrade2D_UpdateVisibleColumns(BoxSaveAccessor *boxes, PokemonTradeWork *work, BOOL async);
// Copies the characters of the icons of a box's Pokémon, or of the party's after the last box, one box a call
void PokemonTrade2D_LoadBoxIconGfx(PokemonTradeWork *work, int box);
// Sets up the trade demo's BGs 6 and 7, with the graphics of the trade or of the other demo
void PokemonTrade2D_SetupSummaryBgs(PokemonTradeWork *work, BOOL other);
void PokemonTrade2D_ExitSummaryBgs(PokemonTradeWork *work);
void PokemonTrade2D_InitDisplayAndCellActor(PokemonTradeWork *work);
void PokemonTrade2D_SetupMainBgs(PokemonTradeWork *work);
void PokemonTrade2D_InitG3DSystem(PokemonTradeWork *work);
void PokemonTrade2D_SetupSubBgs(PokemonTradeWork *work);
void PokemonTrade2D_ExitSubBgs(PokemonTradeWork *work);
// Sets the display up for the trade, or for the trade demo
void PokemonTrade2D_SetDisplayConfig(int config);
void PokemonTrade2D_RegisterMarkerResources(PokemonTradeWork *work);
void PokemonTrade2D_ReleaseMarkerResources(PokemonTradeWork *work);
void PokemonTrade2D_RegisterIconSpriteResources(PokemonTradeWork *work);
void PokemonTrade2D_DeleteMarkingIcon(PokemonTradeSprite *sprite);
void PokemonTrade2D_LoadMainPalette(PokemonTradeWork *work);
void PokemonTrade2D_CreateTouchbarActors(PokemonTradeWork *work);
void PokemonTrade2D_DeleteTouchbarActors(PokemonTradeWork *work);
void PokemonTrade2D_CreateMarkingIcon(PokemonTradeWork *work, int side, PartyPkm *pkm);
void PokemonTrade2D_CreatePokerusIcon(PokemonTradeWork *work, int side, BOOL summary, PartyPkm *pkm);
void PokemonTrade2D_CreateSummaryIcons(PokemonTradeWork *work, PartyPkm *pkm, BOOL isEgg);
void PokemonTrade2D_DeleteSummaryIcons(PokemonTradeWork *work);
void PokemonTrade2D_UploadWindowPalette(PokemonTradeWork *work, u32 palette, u32 type);
void PokemonTrade2D_CreateOfferWindows(PokemonTradeWork *work);
void PokemonTrade2D_DeleteOfferWindowActors(PokemonTradeWork *work);
void PokemonTrade2D_UpdateOfferWindowActors(PokemonTradeWork *work);
void PokemonTrade2D_LoadSubScreenGfx(PokemonTradeWork *work);
void PokemonTrade2D_ClearSubScreen(PokemonTradeWork *work);
void PokemonTrade2D_PlaceTouchbarActors(PokemonTradeWork *work, int side, BOOL level);
void PokemonTrade2D_DeleteOfferIconActor(PokemonTradeWork *work, int side, int index);
void PokemonTrade2D_SetOfferIconsVisible(PokemonTradeWork *work, int side, BOOL visible);
void PokemonTrade2D_CreateOfferIconActor(PokemonTradeWork *work, int side, int index, PartyPkm *pkm, BOOL onMain,
                                         BOOL visible);
void PokemonTrade2D_UpdateOfferIconHighlight(PokemonTradeWork *work, int side, int index);
void PokemonTrade2D_DeleteAllOfferIconActors(PokemonTradeWork *work);
void PokemonTrade2D_CreateFloatingIconActor(PokemonTradeWork *work, int column, int row, int x, int y, BoxPkm *pkm);
void PokemonTrade2D_DeleteFloatingIconActor(PokemonTradeWork *work);
void PokemonTrade2D_StartIconFlight(PokemonTradeWork *work);
BOOL PokemonTrade2D_UpdateIconFlight(PokemonTradeWork *work);
void PokemonTrade2D_SetupSubBlend(PokemonTradeWork *work);
void PokemonTrade2D_CreateMarkerActor(PokemonTradeWork *work, int index);
void PokemonTrade2D_SetMarkerActorVisible(PokemonTradeWork *work, int index, BOOL visible);
void PokemonTrade2D_DeleteMarkerActor(PokemonTradeWork *work, int index);
void PokemonTrade2D_SetMarkerActorAnim(PokemonTradeWork *work, u32 index);
void PokemonTrade2D_CreateMarkerButtonActor(PokemonTradeWork *work, u32 index, int side);
void PokemonTrade2D_DeleteMarkerButtonPair(PokemonTradeWork *work, int side);
void PokemonTrade2D_MovePickedIconActor(PokemonTradeWork *work, int index);
void PokemonTrade2D_DeletePickedIconActor(PokemonTradeWork *work);
BOOL PokemonTrade2D_StepCursorSlide(PokemonTradeWork *work);
void PokemonTrade2D_SetupCursorBg(PokemonTradeWork *work);
void PokemonTrade2D_LoadMonPalette(PokemonTradeWork *work, int side, PartyPkm *pkm);
void PokemonTrade2D_CreateCursorActor(PokemonTradeWork *work, u8 x, u8 y);
void PokemonTrade2D_DeleteCursorActor(PokemonTradeWork *work);
BOOL PokemonTrade2D_ClearCursorIfDisabled(PokemonTradeWork *work);
void PokemonTrade2D_FadePaletteAll(PokemonTradeWork *work, BOOL dim);
// Set the planes of the main or the sub screen shown, in the next V-blank
void PokemonTrade2D_ScheduleMainPlaneVisible(PokemonTradeWork *work, int planes);
void PokemonTrade2D_ScheduleSubPlaneVisible(PokemonTradeWork *work, int planes);

#endif // POKEBW2_COMMUNICATION_POKEMON_TRADE_POKEMON_TRADE_2D_H
