#ifndef POKEBW2_APP_BOX_BOX_BMP_H
#define POKEBW2_APP_BOX_BOX_BMP_H

#include "types.h"
#include "app/box/box_main.h"
#include "struct_decls.h"

// The PC box's windows. The ROM doesn't name this file; box2_bmp.c is a guess after box2_main.c. None of these
// functions has a name yet

// The messages of Box2Bmp_PrintReleaseMessage
enum {
    BOX2_RELEASE_MESSAGE_ASK,
    BOX2_RELEASE_MESSAGE_RELEASED,
    BOX2_RELEASE_MESSAGE_BYE_BYE,
    BOX2_RELEASE_MESSAGE_EGG,
    BOX2_RELEASE_MESSAGE_CAME_BACK,
    BOX2_RELEASE_MESSAGE_WORRIED,
    BOX2_RELEASE_MESSAGE_LAST_POKEMON,
    BOX2_RELEASE_MESSAGE_FUSED_KYUREM,
    BOX2_RELEASE_MESSAGE_NONE = 0xffff,
};

// The prompts of Box2Bmp_PrintPrompt
enum {
    BOX2_PROMPT_WHAT_TO_DO,
    BOX2_PROMPT_JUMP_TO_BOX,
    BOX2_PROMPT_THEME,
    BOX2_PROMPT_WALLPAPER,
};

// The messages of Box2Bmp_PrintPokemonMoveMessage
enum {
    BOX2_POKEMOVE_MESSAGE_WHICH_TO_TAKE,
    BOX2_POKEMOVE_MESSAGE_SELECTED,
    BOX2_POKEMOVE_MESSAGE_PARTY_FULL,
    BOX2_POKEMOVE_MESSAGE_WHICH_BOX,
    BOX2_POKEMOVE_MESSAGE_BOX_FULL,
    BOX2_POKEMOVE_MESSAGE_REMOVE_MAIL,
};

// The messages of Box2Bmp_PrintItemMessage
enum {
    BOX2_ITEM_MESSAGE_CAN_HOLD,
    BOX2_ITEM_MESSAGE_SELECTED,
    BOX2_ITEM_MESSAGE_PUT_AWAY,
    BOX2_ITEM_MESSAGE_PLACED_IN_BAG,
    BOX2_ITEM_MESSAGE_MAIL_CANT_TAKE,
    BOX2_ITEM_MESSAGE_EGG_CANT_HOLD,
    BOX2_ITEM_MESSAGE_BAG_FULL,
    BOX2_ITEM_MESSAGE_MAIL_CANT_MOVE,
};

// Creates and frees the windows
void Box2Bmp_CreateWindows(Box2SystemWork *syswk);
void Box2Bmp_FreeWindows(Box2SystemWork *syswk);
// Sends the characters of the printed windows to VRAM
void Box2Bmp_FlushChars(Box2AppWork *app);
// Runs the print queue, and sends the characters of the windows it has finished
void Box2Bmp_UpdatePrint(Box2AppWork *app);
void Box2Bmp_PrintTitle(Box2SystemWork *syswk);
void Box2Bmp_PrintInfoLabels(Box2SystemWork *syswk);
// Shows a Pokémon's data on the upper screen, or clears it
void Box2Bmp_PrintPokemonInfo(Box2SystemWork *syswk, Box2PokemonInfo *info);
void Box2Bmp_ClearPokemonInfo(Box2AppWork *app);
// Makes the frames of the menu's buttons and of the buttons on the lower screen
void Box2Bmp_InitMenuFrames(Box2AppWork *app);
void Box2Bmp_InitPartyButton(Box2SystemWork *syswk);
void Box2Bmp_InitBoxListButton(Box2SystemWork *syswk);
// Shows a box's name on a text object
void Box2Bmp_PutTrayName(Box2SystemWork *syswk, u32 tray, u32 index);
void Box2Bmp_FlushTrayName(Box2SystemWork *syswk);
void Box2Bmp_DrawScrolledTrayName(Box2SystemWork *syswk, u32 mv);
// Shows how many Pokémon a box holds on a text object
void Box2Bmp_PutTrayCount(Box2SystemWork *syswk, u32 tray, u32 index);
void Box2Bmp_InitMarkingFrame(Box2SystemWork *syswk);
// Opens a menu of items
void Box2Bmp_OpenMenu(Box2SystemWork *syswk, const Box2MenuItem *items, u32 count);
void Box2Bmp_ClearMessageWindow(Box2AppWork *app, u32 index);
void Box2Bmp_ClearMessageWindowNow(Box2AppWork *app, u32 index);
// The messages of the message window
void Box2Bmp_PrintContinue(Box2SystemWork *syswk, u32 index);
void Box2Bmp_PrintTakeItem(Box2SystemWork *syswk, u32 item, u32 index);
void Box2Bmp_PrintMailCantTake(Box2SystemWork *syswk, u32 index);
void Box2Bmp_PrintMailCantMove(Box2SystemWork *syswk, u32 index);
void Box2Bmp_PrintTookItem(Box2SystemWork *syswk, u32 item, u32 index);
void Box2Bmp_PrintBagFull(Box2SystemWork *syswk, u32 index);
void Box2Bmp_PrintGiveItem(Box2SystemWork *syswk, u32 item, u32 index);
void Box2Bmp_PrintTouchMark(Box2SystemWork *syswk, u32 index);
void Box2Bmp_PrintReleaseMessage(Box2SystemWork *syswk, u32 type, u32 index);
void Box2Bmp_PrintPrompt(Box2SystemWork *syswk, u32 type, u32 index);
void Box2Bmp_PrintPokemonMoveMessage(Box2SystemWork *syswk, u32 pos, u32 type, u32 index);
void Box2Bmp_PrintItemMessage(Box2SystemWork *syswk, u32 type, u32 index);
// Tells why a Pokémon can't be moved or picked: type is BOX2_MOVE_ERR_MAIL, _LAST_BATTLER, _EGG or _NOT_SLEEPY
void Box2Bmp_PrintDenyMessage(Box2SystemWork *syswk, u32 type, u32 index);
void Box2Bmp_PrintTuckIn(Box2SystemWork *syswk);
// Says that the locked Battle Box's Pokémon can't be moved, or its items given or taken
void Box2Bmp_PrintBattleBoxLocked(Box2SystemWork *syswk, BOOL items);
// Shows how many Pokémon the picked range holds
void Box2Bmp_PutRangeCount(Box2SystemWork *syswk);

#endif // POKEBW2_APP_BOX_BOX_BMP_H
