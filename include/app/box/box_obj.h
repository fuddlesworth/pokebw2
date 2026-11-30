#ifndef POKEBW2_APP_BOX_BOX_OBJ_H
#define POKEBW2_APP_BOX_BOX_OBJ_H

#include "types.h"
#include "app/box/box_main.h"
#include "struct_decls.h"

// The PC box's actors, in box2_obj.c. Names are ours

// The actors, by ID: those of sActorData first, then these groups
#define BOX_ACTOR_TYPE_ICON 32
#define BOX_ACTOR_TRAY_ICON 49
#define BOX_ACTOR_POKEMON_ICON 55
#define BOX_ACTOR_ITEM_OUTLINE 121
#define BOX_ACTOR_RANGE_DOT 129
// How many type icons and copies of the item icon that outline it there are
#define BOX_TYPE_ICON_MAX 17
#define BOX_ITEM_OUTLINE_MAX 8

// Sets an actor's animation
void Box2Obj_Init(Box2SystemWork *syswk);
void Box2Obj_Exit(Box2AppWork *app);
void Box2Obj_UpdateAnim(Box2AppWork *app);
// Sets an actor's animation
void Box2Obj_SetAnim(Box2AppWork *app, u32 id, u32 anim);
void Box2Obj_SetAnimAndPlay(Box2AppWork *app, u32 id, u32 anim);
BOOL Box2Obj_IsAnimActive(Box2AppWork *app, u32 id);
void Box2Obj_SetVisible(Box2AppWork *app, u32 id, BOOL visible);
BOOL Box2Obj_IsVisible(Box2AppWork *app, u32 id);
void Box2Obj_SetPosition(Box2AppWork *app, u32 id, s16 x, s16 y, u16 surface);
// Where an actor is
void Box2Obj_GetPosition(Box2AppWork *app, u32 id, s16 *x, s16 *y, u16 surface);
void Box2Obj_LoadTrayPokemonIcons(Box2SystemWork *syswk, u32 tray);
void Box2Obj_SetTrayPokemonIcon(Box2SystemWork *syswk, u32 tray, u32 pos, u32 id);
void Box2Obj_SetTrayPokemonIcons(Box2SystemWork *syswk);
void Box2Obj_SetPartyPokemonIcons(Box2SystemWork *syswk);
// Where an icon at a position is
void Box2Obj_GetIconPosition(u32 pos, s16 *x, s16 *y, u32 mode);
void Box2Obj_PutPartyIconsLeftBelow(Box2SystemWork *syswk, BOOL hideGet);
void Box2Obj_HidePartyRangeIcons(Box2SystemWork *syswk);
void Box2Obj_PutPartyIconsRightBelow(Box2SystemWork *syswk);
void Box2Obj_PutPartyIconsLeft(Box2SystemWork *syswk);
void Box2Obj_PutPartyIconsRight(Box2SystemWork *syswk);
void Box2Obj_SetIconPriority(Box2AppWork *app, u32 iconPosition, BOOL put);
void Box2Obj_SetIconPriorityAt(Box2AppWork *app, u32 iconPosition, u32 pos, BOOL put);
void Box2Obj_ScrollTrayIcons(Box2SystemWork *syswk, s32 mv);
void Box2Obj_MovePartyIconsWithFrame(Box2SystemWork *syswk);
void Box2PokemonFree_Start(Box2PokemonFreeWork *work);
BOOL Box2PokemonFree_Shrink(Box2PokemonFreeWork *work);
BOOL Box2PokemonFree_Grow(Box2PokemonFreeWork *work);
void Box2PokemonFree_End(Box2PokemonFreeWork *work);
void Box2PokemonFree_ResetActor(Box2PokemonFreeWork *work);
void Box2Obj_SetIconsBlend(Box2SystemWork *syswk, u32 flags, BOOL blend);
void Box2Obj_SetIconBlend(Box2AppWork *app, u32 iconPosition, BOOL blend);
void Box2Obj_PickUpRangeIcons(Box2SystemWork *syswk, u32 pos, int width, int height);
void Box2Obj_PutDownRangeIcons(Box2AppWork *app, u32 pos, int width, int height);
void Box2Obj_MoveHeldIcons(Box2SystemWork *syswk);
void Box2Obj_UpdatePokemonIconPalette(Box2SystemWork *syswk, u32 tray, u32 pos);
void Box2Obj_ShowPokemonGraphic(Box2SystemWork *syswk, Box2PokemonInfo *info, u32 id);
void Box2Obj_PutTypeIcons(Box2AppWork *app, Box2PokemonInfo *info);
void Box2Obj_SetItemIcon(Box2AppWork *app, u16 item);
void Box2Obj_SetItemIconAffine(Box2AppWork *app, BOOL affine);
void Box2Obj_SetItemIconPosition(Box2AppWork *app, s16 x, s16 y);
void Box2Obj_PutItemIconAtIcon(Box2AppWork *app, u32 pos, u32 mode);
void Box2Obj_PutItemIconAtCursor(Box2AppWork *app, u32 pos, u32 mode);
void Box2Obj_InitItemOutline(Box2AppWork *app);
void Box2Obj_ShowItemOutline(Box2AppWork *app);
void Box2Obj_MoveItemOutline(Box2AppWork *app);
void Box2Obj_SetToolButtons(Box2SystemWork *syswk, unsigned int set, BOOL visible);
void Box2Obj_SetCursorAnim(Box2SystemWork *syswk, u32 anim);
void Box2Obj_ShowCursor(Box2SystemWork *syswk, BOOL show);
void Box2Obj_PutPokemonOutline(Box2SystemWork *syswk);
void Box2Obj_PutPokemonOutlineAt(Box2SystemWork *syswk, u32 pos);
void Box2Obj_ShowPokemonOutline(Box2SystemWork *syswk, BOOL visible);
void Box2Obj_UpdateOutlinePriority(Box2SystemWork *syswk, u32 pos);
void Box2Obj_MoveOutlineToIcon(Box2AppWork *app, u32 pos);
void Box2Obj_ShowScrollArrows(Box2AppWork *app, BOOL visible);
void Box2Obj_MoveMarkIcons(Box2SystemWork *syswk);
void Box2Obj_ResetBoxList(Box2SystemWork *syswk);
void Box2Obj_ScrollBoxListX(Box2SystemWork *syswk, s32 mv);
void Box2Obj_HideTrayHighlight(Box2AppWork *app);
void Box2Obj_GetTrayIconPosition(Box2AppWork *app, u32 row, s16 *x, s16 *y);
void Box2Obj_MakeTrayIconChar(Box2SystemWork *syswk, u32 tray);
void Box2Obj_MakeAllTrayIconChars(Box2SystemWork *syswk);
void Box2Obj_RefreshTrayIcon(Box2SystemWork *syswk, u32 tray);
void Box2Obj_ScrollBoxListY(Box2SystemWork *syswk, s16 mv);
void Box2Obj_StartHighlightScroll(Box2SystemWork *syswk, s32 mv);
void Box2Obj_PlaceTrayHighlight(Box2SystemWork *syswk);
void Box2Obj_ShowBoxNameFrame(Box2SystemWork *syswk, u32 index, BOOL show);
void Box2Obj_SetButtons(Box2SystemWork *syswk, u8 backButtonState, u8 closeButtonState, u8 summaryButtonState,
                        u8 searchButtonState);
void Box2Obj_HideButtons(Box2SystemWork *syswk);
void Box2Obj_SetFontOamVisible(Box2AppWork *app, u32 index, BOOL visible);
BOOL Box2Obj_IsFontOamVisible(Box2AppWork *app, u32 index);
void Box2Obj_PutFontOamOffscreen(Box2AppWork *app, u32 index, u32 dir);
void Box2Obj_ScrollFontOams(Box2AppWork *app, s32 mv);
void Box2Obj_SetRangeAnim(Box2SystemWork *syswk, u32 anm);
void Box2Obj_UpdateRangeDots(Box2SystemWork *syswk);
void Box2Obj_SetRangeRect(Box2SystemWork *syswk, int start, int end, u32 mode);
void Box2Obj_GetRangeSize(int start, int end, u32 *width, u32 *height);
// The top left of a range
u32 Box2Obj_GetTrayRangeStart(int start, int end);
// The top left of a range in the party
u32 Box2Obj_GetPartyRangeStart(int start, int end);
void Box2Obj_ResetRangeIconPriority(Box2AppWork *app, u32 pos, u32 width, u32 height, BOOL put);
void Box2Obj_ShowRangeCount(Box2AppWork *app, BOOL visible);
void Box2Obj_PutRangeCount(Box2AppWork *app, s16 x, s16 y);
void Box2Obj_ShowRangeIcons(Box2SystemWork *syswk, BOOL visible);

// Ranges to dim, optionally checking held items or Dream World eligibility.
enum {
    BOX_ICON_GROUP_TRAY = 1,
    BOX_ICON_GROUP_PARTY_AND_HELD = 2,
    BOX_ICON_CHECK_ELIGIBILITY = 128,
};

// Individual actors in sActorData, including the created but otherwise unused actor5.
enum {
    BOX_ACTOR_SCROLL_LEFT = 0,
    BOX_ACTOR_SCROLL_RIGHT = 1,
    BOX_ACTOR_TRAY_HIGHLIGHT = 2,
    BOX_ACTOR_BOX_NAME_FRAME = 3,
    BOX_ACTOR_CURSOR = 4,
    BOX_ACTOR_UNUSED = 5,
    BOX_ACTOR_BACK_BUTTON = 6,
    BOX_ACTOR_CLOSE_BUTTON = 7,
    BOX_ACTOR_SUMMARY_BUTTON = 8,
    BOX_ACTOR_MENU_MODE = 9,
    BOX_ACTOR_SINGLE_MODE = 10,
    BOX_ACTOR_RANGE_MODE = 11,
    BOX_ACTOR_ITEM_ICON = 12,
    BOX_ACTOR_POKEMON_GRAPHIC_FIRST = 13,
    BOX_ACTOR_POKEMON_GRAPHIC_SECOND = 14,
    // The six markings on each screen, from these on
    BOX_ACTOR_MARK_MAIN = 15,
    BOX_ACTOR_MARK_SUB = 21,
    BOX_ACTOR_SHINY = 27,
    BOX_ACTOR_POKERUS_CURED = 28,
    BOX_ACTOR_POKERUS_ACTIVE = 29,
    BOX_ACTOR_SEARCH_BUTTON = 30,
    BOX_ACTOR_RANGE_COUNT = 31,
};

// Base cursor animations; SetCursorAnim adds the selected move-mode offset.
enum {
    BOX_CURSOR_ANIM_READY = 6,
    BOX_CURSOR_ANIM_INTERACT = 7,
    BOX_CURSOR_ANIM_HOLDING = 8,
};

#endif // POKEBW2_APP_BOX_BOX_OBJ_H
