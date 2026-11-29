// The ROM names this file plist_menu.c.
#include "app/party_list/party_list.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_ui.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "pml/pml_pokemon_party.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_app_task_menu.h"
#include "text/system/party_list.h"

// The party list's menus: what to do with a Pokémon, yes or no, and the buttons of a battle's selection

// The items: 0 summary, 1 the moves usable outside battle, 2 the moves to restore, 3 switch, 4 item, 5 mail,
// 6 back, 7 select, 8 joining or leaving a battle's order, 9 give, 10 take, 11 choose, 12 read, 13 take mail,
// 14 yes, 15 no, 16 to 19 the moves, and 16 also ends a list, 20 join, 21 leave, 22 and 23 move an item or mail
#define PARTY_LIST_MENU_MAX 8

struct PokemonListMenu {
    u8 count;
    u16 items[PARTY_LIST_MENU_MAX + 1];
    AppTaskMenuItem entries[PARTY_LIST_MENU_MAX];
    AppTaskMenu *taskMenu;
    u32 unk78;
    NNSG2dCharacterData *chars;
    void *charsFile;
};

static void PokemonListMenu_SetItems(PokemonListWork *work, PokemonListMenu *menu, const u32 *items);
static StringBuf *PokemonListMenu_GetItemName(PokemonListWork *work, PokemonListMenu *menu, int item);

// The message of each item
static const u32 sItemNames[] = {
    PartyList_Text_Summary,
    0,
    0,
    PartyList_Text_Switch,
    PartyList_Text_Item,
    PartyList_Text_Mail,
    PartyList_Text_Quit,
    PartyList_Text_Store,
    0,
    PartyList_Text_Give,
    PartyList_Text_Take_2,
    PartyList_Text_Confirm_2,
    PartyList_Text_Read,
    PartyList_Text_Take,
    PartyList_Text_Yes,
    PartyList_Text_No,
    0,
    0,
    0,
    0,
    PartyList_Text_Enter,
    PartyList_Text_NoEntry,
    PartyList_Text_Move,
    PartyList_Text_MoveMail,
};

PokemonListMenu *PokemonListMenu_Create(PokemonListWork *work) {
    PokemonListMenu *menu = GFL_HeapAllocate(work->heapId, sizeof(PokemonListMenu), FALSE, "plist_menu.c", 99);

    GFL_BGSystemLoadNCLRDefault(getUINarcIdx(), 31, 0, 0x20, 0x40, work->heapId);
    menu->charsFile = GFL_G2DIOReadBGNCGR(getUINarcIdx(), 32, FALSE, &menu->chars, work->heapId);
    return menu;
}

void PokemonListMenu_Free(PokemonListWork *work, PokemonListMenu *menu) {
    GFL_HeapFree(menu->charsFile);
    GFL_HeapFree(menu);
}

// Opens the menu of the items listed, which end with PARTY_LIST_MENU_END
void PokemonListMenu_Open(PokemonListWork *work, PokemonListMenu *menu, const u32 *items) {
    AppTaskMenuInit setup;

    PokemonListMenu_SetItems(work, menu, items);
    setup.heapId = work->heapId;
    setup.itemCount = menu->count;
    setup.items = menu->entries;
    setup.positionType = APP_TASKMENU_POSITION_BOTTOM_RIGHT;
    setup.x = 32;
    setup.y = 24;
    setup.width = 13;
    setup.height = 3;
    GCTX_HIDSetUsingTouch(work->touch);
    menu->taskMenu = AppTaskMenu_Create(&setup, work->taskMenuResource);
}

void PokemonListMenu_OpenYesNumber(PokemonListWork *work, PokemonListMenu *menu) {
    AppTaskMenuInit setup;
    u32 items[3] = { PARTY_LIST_MENU_YES, PARTY_LIST_MENU_NUMBER, PARTY_LIST_MENU_END };

    PokemonListMenu_SetItems(work, menu, items);
    setup.heapId = work->heapId;
    setup.itemCount = menu->count;
    setup.items = menu->entries;
    setup.positionType = APP_TASKMENU_POSITION_BOTTOM_RIGHT;
    setup.x = 32;
    setup.y = 18;
    setup.width = 8;
    setup.height = 3;
    GCTX_HIDSetUsingTouch(work->touch);
    menu->taskMenu = AppTaskMenu_Create(&setup, work->taskMenuResource);
}

void PokemonListMenu_Close(PokemonListWork *work, PokemonListMenu *menu) {
    u8 i;

    AppTaskMenu_Free(menu->taskMenu);
    for (i = 0; i < menu->count; i++) {
        GFL_StringBufFree(menu->entries[i].str);
    }
    work->touch = GCTX_HIDIsUsingTouch();
}

void PokemonListMenu_Update(PokemonListWork *work, PokemonListMenu *menu) {
    AppTaskMenu_Update(menu->taskMenu);
}

// The item picked, or 0x19 while the menu waits
u32 PokemonListMenu_GetPicked(PokemonListWork *work, PokemonListMenu *menu) {
    if (AppTaskMenu_IsFlashFinished(menu->taskMenu) == FALSE) {
        return PARTY_LIST_MENU_NONE;
    }
    return menu->items[AppTaskMenu_GetCursorPosition(menu->taskMenu)];
}

static void PokemonListMenu_SetItems(PokemonListWork *work, PokemonListMenu *menu, const u32 *items) {
    int count;
    int i;

    count = 0;
    while (items[count] != PARTY_LIST_MENU_END) {
        count++;
        if (count >= PARTY_LIST_MENU_MAX) {
            break;
        }
    }
    menu->count = 0;
    for (i = 0; i < count; i++) {
        switch (items[i]) {
        case PARTY_LIST_MENU_SUMMARY:
            menu->items[menu->count] = PARTY_LIST_MENU_SUMMARY;
            menu->count++;
            break;
        case PARTY_LIST_MENU_FIELD_MOVES: {
            u8 slot;

            for (slot = 0; slot < 4; slot++) {
                if (PokemonList_GetHMResult(work->pkm, slot) != 0) {
                    menu->items[menu->count] = PARTY_LIST_MENU_MOVE1 + slot;
                    menu->count++;
                }
            }
            break;
        }
        case PARTY_LIST_MENU_ITEM_MOVES: {
            u8 slot;

            for (slot = 0; slot < 4; slot++) {
                if (PokemonParty_GetParam(work->pkm, PKM_PARAM_MOVE1 + slot, NULL) != 0) {
                    menu->items[menu->count] = PARTY_LIST_MENU_MOVE1 + slot;
                    menu->count++;
                }
            }
            break;
        }
        case PARTY_LIST_MENU_SWITCH:
            menu->items[menu->count] = PARTY_LIST_MENU_SWITCH;
            menu->count++;
            break;
        case PARTY_LIST_MENU_ITEM:
            menu->items[menu->count] = PARTY_LIST_MENU_ITEM;
            menu->count++;
            break;
        case PARTY_LIST_MENU_MAIL:
            menu->items[menu->count] = PARTY_LIST_MENU_MAIL;
            menu->count++;
            break;
        case PARTY_LIST_MENU_BACK:
            menu->items[menu->count] = PARTY_LIST_MENU_BACK;
            menu->count++;
            break;
        case PARTY_LIST_MENU_SELECT:
            menu->items[menu->count] = PARTY_LIST_MENU_SELECT;
            menu->count++;
            break;
        case PARTY_LIST_MENU_BATTLE_ENTRY: {
            int entry = PokemonListPlate_GetEntry(work->plates[work->cursorPos]);

            if (entry == PARTY_LIST_ENTRY_ABLE) {
                menu->items[menu->count] = PARTY_LIST_MENU_ENTER;
                menu->count++;
            } else if (entry <= 5) {
                menu->items[menu->count] = PARTY_LIST_MENU_WITHDRAW;
                menu->count++;
            }
            break;
        }
        case PARTY_LIST_MENU_GIVE:
            menu->items[menu->count] = PARTY_LIST_MENU_GIVE;
            menu->count++;
            break;
        case PARTY_LIST_MENU_TAKE:
            menu->items[menu->count] = PARTY_LIST_MENU_TAKE;
            menu->count++;
            break;
        case PARTY_LIST_MENU_MOVE_ITEM:
            menu->items[menu->count] = PARTY_LIST_MENU_MOVE_ITEM;
            menu->count++;
            break;
        case PARTY_LIST_MENU_CHOOSE:
            menu->items[menu->count] = PARTY_LIST_MENU_CHOOSE;
            menu->count++;
            break;
        case PARTY_LIST_MENU_READ_MAIL:
            menu->items[menu->count] = PARTY_LIST_MENU_READ_MAIL;
            menu->count++;
            break;
        case PARTY_LIST_MENU_TAKE_MAIL:
            menu->items[menu->count] = PARTY_LIST_MENU_TAKE_MAIL;
            menu->count++;
            break;
        case PARTY_LIST_MENU_MOVE_MAIL:
            menu->items[menu->count] = PARTY_LIST_MENU_MOVE_MAIL;
            menu->count++;
            break;
        case PARTY_LIST_MENU_YES:
            menu->items[menu->count] = PARTY_LIST_MENU_YES;
            menu->count++;
            break;
        case PARTY_LIST_MENU_NUMBER:
            menu->items[menu->count] = PARTY_LIST_MENU_NUMBER;
            menu->count++;
            break;
        }
    }
    for (i = 0; i < menu->count; i++) {
        menu->entries[i].str = PokemonListMenu_GetItemName(work, menu, menu->items[i]);
        if (menu->items[i] >= PARTY_LIST_MENU_MOVE1 && menu->items[i] <= PARTY_LIST_MENU_MOVE1 + 3 &&
            work->param->mode != PARTY_LIST_MODE_USE_ITEM) {
            menu->entries[i].color = 0x35e0;
        } else {
            menu->entries[i].color = 0x39e0;
        }
        menu->entries[i].type = menu->items[i] == PARTY_LIST_MENU_BACK ? APP_TASKMENU_ITEM_RETURN : 0;
    }
}

static StringBuf *PokemonListMenu_GetItemName(PokemonListWork *work, PokemonListMenu *menu, int item) {
    StringBuf *str;

    if (item >= PARTY_LIST_MENU_MOVE1 && item <= PARTY_LIST_MENU_MOVE1 + 3) {
        u32 move = PokemonParty_GetParam(work->pkm, PKM_PARAM_MOVE1 + item - PARTY_LIST_MENU_MOVE1, NULL);
        MessageData *moveNames =
            GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_MOVE_NAMES, work->heapId);

        str = GFL_MessageDataLoadStringBufferNew(moveNames, move);
        GFL_MessageDataFree(moveNames);
    } else {
        str = GFL_MessageDataLoadStringBufferNew(work->messageData, sItemNames[item]);
    }
    return str;
}

// A button of a battle's selection, at a tile of the bottom bar
AppTaskMenuWindow *PokemonListMenu_CreateButton(PokemonListWork *work, PokemonListMenu *menu, u32 messageId, u8 x, u8 y,
                                                BOOL isBack) {
    AppTaskMenuItem item;
    AppTaskMenuWindow *button;

    item.str = GFL_MessageDataLoadStringBufferNew(work->messageData, messageId);
    item.color = 0x39e3;
    if (isBack == FALSE) {
        item.type = 0;
    } else {
        item.type = APP_TASKMENU_ITEM_RETURN;
    }
    button = AppTaskMenuWindow_Create(work->taskMenuResource, &item, x, y, 10, work->heapId);
    GFL_StringBufFree(item.str);
    return button;
}

void PokemonListMenu_FreeButton(AppTaskMenuWindow *button) {
    if (button != NULL) {
        AppTaskMenuWindow_Free(button);
    }
}

void PokemonListMenu_UpdateButton(AppTaskMenuWindow *button) {
    if (button != NULL) {
        AppTaskMenuWindow_Update(button);
    }
}

void PokemonListMenu_SetButtonActive(AppTaskMenuWindow *button, BOOL active) {
    if (button != NULL) {
        AppTaskMenuWindow_SetActive(button, active);
    }
}

void PokemonListMenu_SetButtonPressed(AppTaskMenuWindow *button, BOOL pressed) {
    if (button != NULL) {
        AppTaskMenuWindow_SetFlashing(button, pressed);
    }
}
