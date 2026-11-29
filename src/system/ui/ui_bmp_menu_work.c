// The ROM names this file bmp_menuwork.c.
#include "types.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "system/ui/ui_bmp_menu_work.h"

// The options of list menus

static ListMenuOption *ListMenuCore_GetNextOptionPtr(ListMenuOption *options, u32 *heapId);

ListMenuOption *ListMenuCore_CreateOptionList(u32 count, u32 heapId) {
    ListMenuOption *options =
        GFL_HeapAllocate(heapId, (count + 1) * sizeof(ListMenuOption), TRUE, "bmp_menuwork.c", 41);

    if (options != NULL) {
        u32 i;

        for (i = 0; i < count; i++) {
            options[i].text = NULL;
            options[i].value = 0;
        }
        options[i].text = LIST_MENU_END;
        options[i].value = heapId;
    }
    return options;
}

void ListMenuCore_FreeOptionList(ListMenuOption *options) {
    ListMenuCore_FreeStringBufs(options);
    GFL_HeapFree(options);
}

void ListMenuCore_AppendMessageOption(ListMenuOption *options, MessageData *messageData, u32 messageId, s32 value,
                                      HeapID heapId) {
    u32 listHeapId;
    ListMenuOption *option = ListMenuCore_GetNextOptionPtr(options, &listHeapId);

    if (option != NULL) {
        option->text = GFL_MessageDataLoadStringBufferNew(messageData, messageId);
        option->value = value;
    }
}

void ListMenuCore_AppendStringBufOption(ListMenuOption *options, const StringBuf *text, s32 value, HeapID heapId) {
    u32 listHeapId;
    ListMenuOption *option = ListMenuCore_GetNextOptionPtr(options, &listHeapId);

    if (option != NULL) {
        option->text = GFL_StringBufClone(text, heapId);
        option->value = value;
    }
}

// The first option without text, or NULL if the array is full. heapId gets the array's heap
static ListMenuOption *ListMenuCore_GetNextOptionPtr(ListMenuOption *options, u32 *heapId) {
    ListMenuOption *option;

    for (; options->text != NULL; options++) {
        if (options->text == LIST_MENU_END) {
            return NULL;
        }
    }
    option = options;
    while (options->text != LIST_MENU_END) {
        options++;
    }
    *heapId = options->value;
    return option;
}

void ListMenuCore_FreeStringBufs(ListMenuOption *options) {
    ListMenuOption *option;

    for (option = options; option->text != LIST_MENU_END; option++) {
        if (option->text == NULL) {
            break;
        }
        GFL_StringBufFree(option->text);
        option->text = NULL;
    }
}

u32 ListMenuCore_GetFirstFreeIndex(const ListMenuOption *options) {
    u32 count = 0;
    const ListMenuOption *option;

    for (option = options; option->text != LIST_MENU_END; option++) {
        if (option->text != NULL) {
            count++;
        }
    }
    return count;
}
