// The ROM names this file br_btn_data.c.
// The Battle Recorder's menus: the buttons of each menu, which this file copies and marks as valid by what is saved.
// The name is the ROM's string, from GFL_HeapAllocate's asserts

#include "types.h"
#include "app/battle_recorder/battle_recorder_battle_video_rank_proc.h"
#include "app/battle_recorder/battle_recorder_button_data.h"
#include "app/battle_recorder/battle_recorder_core.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "system/ui/ui_word_set.h"

// The menus that lead to a menu, as the menu and the button pressed in each, ending in BATTLE_RECORDER_BUTTON_LINK_END
typedef struct {
    u32 menuID;
    u32 buttonID;
} BattleRecorderButtonLink;

#define BATTLE_RECORDER_BUTTON_LINK_END 0xffffffff

typedef struct {
    u16 max;
    const BattleRecorderButtonData *data;
    const BattleRecorderButtonLink *link;
} BattleRecorderButtonDataTable;

struct BattleRecorderButtonDataSystem {
    BattleRecorderButtonDataSetup setup;
    BattleRecorderButtonData data[];
};

static void BattleRecorderButtonData_Load(BattleRecorderButtonDataSystem *work);

// Declared in the order that gives the ROM's layout, which MWCC sorts by size
static const BattleRecorderButtonLink sLinkMenu00[] = {
    { BATTLE_RECORDER_BUTTON_LINK_END, BATTLE_RECORDER_BUTTON_LINK_END },
};

static const BattleRecorderButtonLink sLinkMenu01[] = {
    { BATTLE_RECORDER_MENUID_BROWSE_TOP, 0 },
    { BATTLE_RECORDER_BUTTON_LINK_END, BATTLE_RECORDER_BUTTON_LINK_END },
};

static const BattleRecorderButtonLink sLinkMenu02[] = {
    { BATTLE_RECORDER_MENUID_BROWSE_TOP, 0 },
    { BATTLE_RECORDER_MENUID_BROWSE_RECORD, 1 },
    { BATTLE_RECORDER_BUTTON_LINK_END, BATTLE_RECORDER_BUTTON_LINK_END },
};

static const BattleRecorderButtonLink sLinkMenu03[] = {
    { BATTLE_RECORDER_MENUID_BROWSE_TOP, 0 },
    { BATTLE_RECORDER_MENUID_BROWSE_RECORD, 2 },
    { BATTLE_RECORDER_BUTTON_LINK_END, BATTLE_RECORDER_BUTTON_LINK_END },
};

static const BattleRecorderButtonLink sLinkMenu07[] = {
    { BATTLE_RECORDER_MENUID_GBV_TOP, 0 },
    { BATTLE_RECORDER_MENUID_GBV_BROWSE, 0 },
    { BATTLE_RECORDER_BUTTON_LINK_END, BATTLE_RECORDER_BUTTON_LINK_END },
};

static const BattleRecorderButtonLink sLinkMenu04[] = {
    { BATTLE_RECORDER_MENUID_BROWSE_TOP, 0 },
    { BATTLE_RECORDER_MENUID_BROWSE_RECORD, 2 },
    { BATTLE_RECORDER_MENUID_BROWSE_DELETE, 1 },
    { BATTLE_RECORDER_BUTTON_LINK_END, BATTLE_RECORDER_BUTTON_LINK_END },
};

static const BattleRecorderButtonLink sLinkMenu09[] = {
    { BATTLE_RECORDER_MENUID_GBV_TOP, 2 },
    { BATTLE_RECORDER_BUTTON_LINK_END, BATTLE_RECORDER_BUTTON_LINK_END },
};

static const BattleRecorderButtonLink sLinkMenu06[] = {
    { BATTLE_RECORDER_MENUID_GBV_TOP, 0 },
    { BATTLE_RECORDER_BUTTON_LINK_END, BATTLE_RECORDER_BUTTON_LINK_END },
};

static const BattleRecorderButtonLink sLinkMenu10[] = {
    { BATTLE_RECORDER_BUTTON_LINK_END, BATTLE_RECORDER_BUTTON_LINK_END },
};

static const BattleRecorderButtonLink sLinkMenu05[] = {
    { BATTLE_RECORDER_BUTTON_LINK_END, BATTLE_RECORDER_BUTTON_LINK_END },
};

static const BattleRecorderButtonLink sLinkMenu08[] = {
    { BATTLE_RECORDER_MENUID_GBV_TOP, 1 },
    { BATTLE_RECORDER_BUTTON_LINK_END, BATTLE_RECORDER_BUTTON_LINK_END },
};

static const BattleRecorderButtonLink sLinkMenu11[] = {
    { BATTLE_RECORDER_MENUID_MUSICAL_TOP, 2 },
    { BATTLE_RECORDER_BUTTON_LINK_END, BATTLE_RECORDER_BUTTON_LINK_END },
};

static const BattleRecorderButtonData sButtonMenu00[] = {
    { { 42, 41, BATTLE_RECORDER_MENUID_BROWSE_TOP, 0, 7, BATTLE_RECORDER_BUTTON_TYPE_SELECT,
        BATTLE_RECORDER_MENUID_BROWSE_RECORD, 0, 0, BATTLE_RECORDER_BUTTON_INVALID_TYPE_NONE, 0,
        BATTLE_RECORDER_BUTTON_VALID_TYPE_NONE } },
    { { 42, 77, BATTLE_RECORDER_MENUID_BROWSE_TOP, 1, 3, BATTLE_RECORDER_BUTTON_TYPE_CHANGE_DISPLAY,
        BATTLE_RECORDER_PROCID_BATTLE_SUBWAY, 0, 0, BATTLE_RECORDER_BUTTON_INVALID_TYPE_NONE, 0,
        BATTLE_RECORDER_BUTTON_VALID_TYPE_NONE } },
    { { 42, 113, BATTLE_RECORDER_MENUID_BROWSE_TOP, 2, 9, BATTLE_RECORDER_BUTTON_TYPE_CHANGE_DISPLAY,
        BATTLE_RECORDER_PROCID_RANDOM_MATCH, 0, 0, BATTLE_RECORDER_BUTTON_INVALID_TYPE_NONE, 0,
        BATTLE_RECORDER_BUTTON_VALID_TYPE_NONE } },
    { { 42, 149, BATTLE_RECORDER_MENUID_BROWSE_TOP, 3, 0, BATTLE_RECORDER_BUTTON_TYPE_EXIT, 0, 0, 0,
        BATTLE_RECORDER_BUTTON_INVALID_TYPE_NONE, 0, BATTLE_RECORDER_BUTTON_VALID_TYPE_NONE } },
};

static const BattleRecorderButtonData sButtonMenu01[] = {
    { { 42, 41, BATTLE_RECORDER_MENUID_BROWSE_RECORD, 5, 10, BATTLE_RECORDER_BUTTON_TYPE_CHANGE_DISPLAY,
        BATTLE_RECORDER_PROCID_RECORD, BATTLE_RECORDER_RECORD_MODE_MINE, 0, BATTLE_RECORDER_BUTTON_INVALID_TYPE_INFO,
        308, BATTLE_RECORDER_BUTTON_VALID_TYPE_MINE } },
    { { 42, 77, BATTLE_RECORDER_MENUID_BROWSE_RECORD, 6, 11, BATTLE_RECORDER_BUTTON_TYPE_SELECT,
        BATTLE_RECORDER_MENUID_BROWSE_OTHER, 0, 0, BATTLE_RECORDER_BUTTON_INVALID_TYPE_NONE, 0,
        BATTLE_RECORDER_BUTTON_VALID_TYPE_NONE } },
    { { 42, 113, BATTLE_RECORDER_MENUID_BROWSE_RECORD, 7, 12, BATTLE_RECORDER_BUTTON_TYPE_SELECT,
        BATTLE_RECORDER_MENUID_BROWSE_DELETE, 0, 0, BATTLE_RECORDER_BUTTON_INVALID_TYPE_NONE, 0,
        BATTLE_RECORDER_BUTTON_VALID_TYPE_NONE } },
    { { 42, 149, BATTLE_RECORDER_MENUID_BROWSE_RECORD, 4, 1, BATTLE_RECORDER_BUTTON_TYPE_RETURN,
        BATTLE_RECORDER_MENUID_BROWSE_TOP, 0, 0, BATTLE_RECORDER_BUTTON_INVALID_TYPE_NONE, 0,
        BATTLE_RECORDER_BUTTON_VALID_TYPE_NONE } },
};

static const BattleRecorderButtonData sButtonMenu05[] = {
    { { 42, 57, BATTLE_RECORDER_MENUID_GBV_TOP, 95, 7, BATTLE_RECORDER_BUTTON_TYPE_SELECT,
        BATTLE_RECORDER_MENUID_GBV_BROWSE, 0, 0, BATTLE_RECORDER_BUTTON_INVALID_TYPE_NONE, 0,
        BATTLE_RECORDER_BUTTON_VALID_TYPE_NONE } },
    { { 42, 93, BATTLE_RECORDER_MENUID_GBV_TOP, 96, 8, BATTLE_RECORDER_BUTTON_TYPE_MENU,
        BATTLE_RECORDER_MENUID_GBV_UPLOAD_CONFIRM, 340, 0, BATTLE_RECORDER_BUTTON_INVALID_TYPE_INFO, 121,
        BATTLE_RECORDER_BUTTON_VALID_TYPE_MINE } },
    { { 42, 129, BATTLE_RECORDER_MENUID_GBV_TOP, 3, 0, BATTLE_RECORDER_BUTTON_TYPE_MENU,
        BATTLE_RECORDER_MENUID_GBV_EXIT_CONFIRM, 229, 0, BATTLE_RECORDER_BUTTON_INVALID_TYPE_NONE, 0,
        BATTLE_RECORDER_BUTTON_VALID_TYPE_NONE } },
};

static const BattleRecorderButtonData sButtonMenu06[] = {
    { { 42, 41, BATTLE_RECORDER_MENUID_GBV_BROWSE, 31, 13, BATTLE_RECORDER_BUTTON_TYPE_SELECT,
        BATTLE_RECORDER_MENUID_GBV_LIST, 0, 0, BATTLE_RECORDER_BUTTON_INVALID_TYPE_NONE, 0,
        BATTLE_RECORDER_BUTTON_VALID_TYPE_NONE } },
    { { 42, 77, BATTLE_RECORDER_MENUID_GBV_BROWSE, 34, 5, BATTLE_RECORDER_BUTTON_TYPE_CHANGE_DISPLAY,
        BATTLE_RECORDER_PROCID_BATTLE_VIDEO_SEARCH, 0, 0, BATTLE_RECORDER_BUTTON_INVALID_TYPE_NONE, 0,
        BATTLE_RECORDER_BUTTON_VALID_TYPE_NONE } },
    { { 42, 113, BATTLE_RECORDER_MENUID_GBV_BROWSE, 35, 6, BATTLE_RECORDER_BUTTON_TYPE_CHANGE_DISPLAY,
        BATTLE_RECORDER_PROCID_CODE_INPUT, 0, 0, BATTLE_RECORDER_BUTTON_INVALID_TYPE_NONE, 0,
        BATTLE_RECORDER_BUTTON_VALID_TYPE_NONE } },
    { { 42, 149, BATTLE_RECORDER_MENUID_GBV_BROWSE, 4, 1, BATTLE_RECORDER_BUTTON_TYPE_RETURN,
        BATTLE_RECORDER_MENUID_GBV_TOP, 0, 0, BATTLE_RECORDER_BUTTON_INVALID_TYPE_NONE, 0,
        BATTLE_RECORDER_BUTTON_VALID_TYPE_NONE } },
};

static const BattleRecorderButtonData sButtonMenu03[] = {
    { { 42, 57, BATTLE_RECORDER_MENUID_BROWSE_DELETE, 27, 10, BATTLE_RECORDER_BUTTON_TYPE_CHANGE_DISPLAY,
        BATTLE_RECORDER_PROCID_BATTLE_VIDEO_DELETE, BATTLE_RECORDER_RECORD_MODE_MINE, 0,
        BATTLE_RECORDER_BUTTON_INVALID_TYPE_INFO, 308, BATTLE_RECORDER_BUTTON_VALID_TYPE_MINE } },
    { { 42, 93, BATTLE_RECORDER_MENUID_BROWSE_DELETE, 28, 11, BATTLE_RECORDER_BUTTON_TYPE_SELECT,
        BATTLE_RECORDER_MENUID_BROWSE_DELETE_OTHER, 0, 0, BATTLE_RECORDER_BUTTON_INVALID_TYPE_NONE, 0,
        BATTLE_RECORDER_BUTTON_VALID_TYPE_NONE } },
    { { 42, 129, BATTLE_RECORDER_MENUID_BROWSE_DELETE, 4, 1, BATTLE_RECORDER_BUTTON_TYPE_RETURN,
        BATTLE_RECORDER_MENUID_BROWSE_RECORD, 0, 0, BATTLE_RECORDER_BUTTON_INVALID_TYPE_NONE, 0,
        BATTLE_RECORDER_BUTTON_VALID_TYPE_NONE } },
};

static const BattleRecorderButtonData sButtonMenu04[] = {
    { { 42, 41, BATTLE_RECORDER_MENUID_BROWSE_DELETE_OTHER, 9, 11, BATTLE_RECORDER_BUTTON_TYPE_CHANGE_DISPLAY,
        BATTLE_RECORDER_PROCID_BATTLE_VIDEO_DELETE, BATTLE_RECORDER_RECORD_MODE_OTHER1, 0,
        BATTLE_RECORDER_BUTTON_INVALID_TYPE_INFO, 308, BATTLE_RECORDER_BUTTON_VALID_TYPE_OTHER1 } },
    { { 42, 77, BATTLE_RECORDER_MENUID_BROWSE_DELETE_OTHER, 9, 11, BATTLE_RECORDER_BUTTON_TYPE_CHANGE_DISPLAY,
        BATTLE_RECORDER_PROCID_BATTLE_VIDEO_DELETE, BATTLE_RECORDER_RECORD_MODE_OTHER2, 0,
        BATTLE_RECORDER_BUTTON_INVALID_TYPE_INFO, 308, BATTLE_RECORDER_BUTTON_VALID_TYPE_OTHER2 } },
    { { 42, 113, BATTLE_RECORDER_MENUID_BROWSE_DELETE_OTHER, 9, 11, BATTLE_RECORDER_BUTTON_TYPE_CHANGE_DISPLAY,
        BATTLE_RECORDER_PROCID_BATTLE_VIDEO_DELETE, BATTLE_RECORDER_RECORD_MODE_OTHER3, 0,
        BATTLE_RECORDER_BUTTON_INVALID_TYPE_INFO, 308, BATTLE_RECORDER_BUTTON_VALID_TYPE_OTHER3 } },
    { { 42, 149, BATTLE_RECORDER_MENUID_BROWSE_DELETE_OTHER, 4, 1, BATTLE_RECORDER_BUTTON_TYPE_RETURN,
        BATTLE_RECORDER_MENUID_BROWSE_DELETE, 0, 0, BATTLE_RECORDER_BUTTON_INVALID_TYPE_NONE, 0,
        BATTLE_RECORDER_BUTTON_VALID_TYPE_NONE } },
};

static const BattleRecorderButtonData sButtonMenu07[] = {
    { { 42, 41, BATTLE_RECORDER_MENUID_GBV_LIST, 33, 4, BATTLE_RECORDER_BUTTON_TYPE_CHANGE_DISPLAY,
        BATTLE_RECORDER_PROCID_BATTLE_VIDEO_RANK, BATTLE_RECORDER_BATTLE_VIDEO_RANK_MODE_LIST1, 0,
        BATTLE_RECORDER_BUTTON_INVALID_TYPE_NONE, 0, BATTLE_RECORDER_BUTTON_VALID_TYPE_NONE } },
    { { 42, 77, BATTLE_RECORDER_MENUID_GBV_LIST, 39, 14, BATTLE_RECORDER_BUTTON_TYPE_CHANGE_DISPLAY,
        BATTLE_RECORDER_PROCID_BATTLE_VIDEO_RANK, BATTLE_RECORDER_BATTLE_VIDEO_RANK_MODE_LIST3, 0,
        BATTLE_RECORDER_BUTTON_INVALID_TYPE_NONE, 0, BATTLE_RECORDER_BUTTON_VALID_TYPE_NONE } },
    { { 42, 113, BATTLE_RECORDER_MENUID_GBV_LIST, 40, 3, BATTLE_RECORDER_BUTTON_TYPE_CHANGE_DISPLAY,
        BATTLE_RECORDER_PROCID_BATTLE_VIDEO_RANK, BATTLE_RECORDER_BATTLE_VIDEO_RANK_MODE_LIST2, 0,
        BATTLE_RECORDER_BUTTON_INVALID_TYPE_NONE, 0, BATTLE_RECORDER_BUTTON_VALID_TYPE_NONE } },
    { { 42, 149, BATTLE_RECORDER_MENUID_GBV_LIST, 4, 1, BATTLE_RECORDER_BUTTON_TYPE_RETURN,
        BATTLE_RECORDER_MENUID_GBV_BROWSE, 0, 0, BATTLE_RECORDER_BUTTON_INVALID_TYPE_NONE, 0,
        BATTLE_RECORDER_BUTTON_VALID_TYPE_NONE } },
};

static const BattleRecorderButtonData sButtonMenu02[] = {
    { { 42, 41, BATTLE_RECORDER_MENUID_BROWSE_OTHER, 9, 11, BATTLE_RECORDER_BUTTON_TYPE_CHANGE_DISPLAY,
        BATTLE_RECORDER_PROCID_RECORD, BATTLE_RECORDER_RECORD_MODE_OTHER1, 0, BATTLE_RECORDER_BUTTON_INVALID_TYPE_INFO,
        308, BATTLE_RECORDER_BUTTON_VALID_TYPE_OTHER1 } },
    { { 42, 77, BATTLE_RECORDER_MENUID_BROWSE_OTHER, 9, 11, BATTLE_RECORDER_BUTTON_TYPE_CHANGE_DISPLAY,
        BATTLE_RECORDER_PROCID_RECORD, BATTLE_RECORDER_RECORD_MODE_OTHER2, 0, BATTLE_RECORDER_BUTTON_INVALID_TYPE_INFO,
        308, BATTLE_RECORDER_BUTTON_VALID_TYPE_OTHER2 } },
    { { 42, 113, BATTLE_RECORDER_MENUID_BROWSE_OTHER, 9, 11, BATTLE_RECORDER_BUTTON_TYPE_CHANGE_DISPLAY,
        BATTLE_RECORDER_PROCID_RECORD, BATTLE_RECORDER_RECORD_MODE_OTHER3, 0, BATTLE_RECORDER_BUTTON_INVALID_TYPE_INFO,
        308, BATTLE_RECORDER_BUTTON_VALID_TYPE_OTHER3 } },
    { { 42, 149, BATTLE_RECORDER_MENUID_BROWSE_OTHER, 4, 1, BATTLE_RECORDER_BUTTON_TYPE_RETURN,
        BATTLE_RECORDER_MENUID_BROWSE_RECORD, 0, 0, BATTLE_RECORDER_BUTTON_INVALID_TYPE_NONE, 0,
        BATTLE_RECORDER_BUTTON_VALID_TYPE_NONE } },
};

static const BattleRecorderButtonData sButtonMenu10[] = {
    { { 42, 57, BATTLE_RECORDER_MENUID_MUSICAL_TOP, 42, 0, BATTLE_RECORDER_BUTTON_TYPE_CHANGE_DISPLAY,
        BATTLE_RECORDER_PROCID_MUSICAL_LOOK, 0, 0, BATTLE_RECORDER_BUTTON_INVALID_TYPE_NONE, 0,
        BATTLE_RECORDER_BUTTON_VALID_TYPE_NONE } },
    { { 42, 93, BATTLE_RECORDER_MENUID_MUSICAL_TOP, 41, 1, BATTLE_RECORDER_BUTTON_TYPE_CHANGE_DISPLAY,
        BATTLE_RECORDER_PROCID_MUSICAL_SEND, 0, 0, BATTLE_RECORDER_BUTTON_INVALID_TYPE_INFO, 329,
        BATTLE_RECORDER_BUTTON_VALID_TYPE_MUSICAL } },
    { { 42, 129, BATTLE_RECORDER_MENUID_MUSICAL_TOP, 3, 2, BATTLE_RECORDER_BUTTON_TYPE_MENU,
        BATTLE_RECORDER_MENUID_MUSICAL_EXIT_CONFIRM, 229, 0, BATTLE_RECORDER_BUTTON_INVALID_TYPE_NONE, 0,
        BATTLE_RECORDER_BUTTON_VALID_TYPE_NONE } },
};

static const BattleRecorderButtonData sButtonMenu09[] = {
    { { 42, 73, BATTLE_RECORDER_MENUID_GBV_EXIT_CONFIRM, 161, 2, BATTLE_RECORDER_BUTTON_TYPE_EXIT, 0, 0, 0,
        BATTLE_RECORDER_BUTTON_INVALID_TYPE_NONE, 0, BATTLE_RECORDER_BUTTON_VALID_TYPE_NONE } },
    { { 42, 109, BATTLE_RECORDER_MENUID_GBV_EXIT_CONFIRM, 162, 1, BATTLE_RECORDER_BUTTON_TYPE_RETURN,
        BATTLE_RECORDER_MENUID_GBV_TOP, 0, 0, BATTLE_RECORDER_BUTTON_INVALID_TYPE_NONE, 0,
        BATTLE_RECORDER_BUTTON_VALID_TYPE_NONE } },
};

static const BattleRecorderButtonData sButtonMenu08[] = {
    { { 42, 73, BATTLE_RECORDER_MENUID_GBV_UPLOAD_CONFIRM, 161, 2, BATTLE_RECORDER_BUTTON_TYPE_CHANGE_DISPLAY,
        BATTLE_RECORDER_PROCID_BATTLE_VIDEO_SEND, 0, 0, BATTLE_RECORDER_BUTTON_INVALID_TYPE_NONE, 0,
        BATTLE_RECORDER_BUTTON_VALID_TYPE_NONE } },
    { { 42, 109, BATTLE_RECORDER_MENUID_GBV_UPLOAD_CONFIRM, 162, 1, BATTLE_RECORDER_BUTTON_TYPE_RETURN,
        BATTLE_RECORDER_MENUID_GBV_TOP, 0, 0, BATTLE_RECORDER_BUTTON_INVALID_TYPE_NONE, 0,
        BATTLE_RECORDER_BUTTON_VALID_TYPE_NONE } },
};

static const BattleRecorderButtonData sButtonMenu11[] = {
    { { 42, 73, BATTLE_RECORDER_MENUID_MUSICAL_EXIT_CONFIRM, 161, 3, BATTLE_RECORDER_BUTTON_TYPE_EXIT, 0, 0, 0,
        BATTLE_RECORDER_BUTTON_INVALID_TYPE_NONE, 0, BATTLE_RECORDER_BUTTON_VALID_TYPE_NONE } },
    { { 42, 109, BATTLE_RECORDER_MENUID_MUSICAL_EXIT_CONFIRM, 162, 4, BATTLE_RECORDER_BUTTON_TYPE_RETURN,
        BATTLE_RECORDER_MENUID_MUSICAL_TOP, 0, 0, BATTLE_RECORDER_BUTTON_INVALID_TYPE_NONE, 0,
        BATTLE_RECORDER_BUTTON_VALID_TYPE_NONE } },
};

static const BattleRecorderButtonDataTable sButtonDataTable[BATTLE_RECORDER_MENUID_COUNT] = {
    { NELEMS(sButtonMenu00), sButtonMenu00, sLinkMenu00 }, { NELEMS(sButtonMenu01), sButtonMenu01, sLinkMenu01 },
    { NELEMS(sButtonMenu02), sButtonMenu02, sLinkMenu02 }, { NELEMS(sButtonMenu03), sButtonMenu03, sLinkMenu03 },
    { NELEMS(sButtonMenu04), sButtonMenu04, sLinkMenu04 }, { NELEMS(sButtonMenu05), sButtonMenu05, sLinkMenu05 },
    { NELEMS(sButtonMenu06), sButtonMenu06, sLinkMenu06 }, { NELEMS(sButtonMenu07), sButtonMenu07, sLinkMenu07 },
    { NELEMS(sButtonMenu08), sButtonMenu08, sLinkMenu08 }, { NELEMS(sButtonMenu09), sButtonMenu09, sLinkMenu09 },
    { NELEMS(sButtonMenu10), sButtonMenu10, sLinkMenu10 }, { NELEMS(sButtonMenu11), sButtonMenu11, sLinkMenu11 },
};

BattleRecorderButtonDataSystem *BattleRecorderButtonData_Init(const BattleRecorderButtonDataSetup *setup,
                                                              HeapID heapId) {
    BattleRecorderButtonDataSystem *work;
    u32 size;
    u32 num = 0;
    int i;

    for (i = 0; i < BATTLE_RECORDER_MENUID_COUNT; i++) {
        num += sButtonDataTable[i].max;
    }
    size = sizeof(BattleRecorderButtonDataSystem) + sizeof(BattleRecorderButtonData) * num;
    work = GFL_HeapAllocate(heapId, size, FALSE, "br_btn_data.c", 1065);
    MI_CpuFill8(work, 0, size);
    work->setup = *setup;
    BattleRecorderButtonData_Load(work);
    return work;
}

void BattleRecorderButtonData_Exit(BattleRecorderButtonDataSystem *work) {
    GFL_HeapFree(work);
}

// Copies the buttons and marks those of saved videos and photos valid when they are saved
static void BattleRecorderButtonData_Load(BattleRecorderButtonDataSystem *work) {
    const BattleRecorderRecordInfo *info = work->setup.recordInfo;
    int i;
    u32 j;
    int idx = 0;

    for (i = 0; i < BATTLE_RECORDER_MENUID_COUNT; i++) {
        u32 max = sButtonDataTable[i].max;
        const BattleRecorderButtonData *data = sButtonDataTable[i].data;

        for (j = 0; j < max; j++) {
            work->data[idx] = data[j];
            switch (work->data[idx].param[BATTLE_RECORDER_BUTTON_DATA_PARAM_VALID_TYPE]) {
            case BATTLE_RECORDER_BUTTON_VALID_TYPE_MINE:
                work->data[idx].param[BATTLE_RECORDER_BUTTON_DATA_PARAM_VALID] = info->isValid[0];
                break;
            case BATTLE_RECORDER_BUTTON_VALID_TYPE_OTHER1:
            case BATTLE_RECORDER_BUTTON_VALID_TYPE_OTHER2:
            case BATTLE_RECORDER_BUTTON_VALID_TYPE_OTHER3: {
                u32 id = work->data[idx].param[BATTLE_RECORDER_BUTTON_DATA_PARAM_VALID_TYPE] -
                         BATTLE_RECORDER_BUTTON_VALID_TYPE_OTHER1;

                GFL_ASSERT(id < 4);
                work->data[idx].param[BATTLE_RECORDER_BUTTON_DATA_PARAM_VALID] = info->isValid[1 + id];
                if (work->data[idx].param[BATTLE_RECORDER_BUTTON_DATA_PARAM_VALID]) {
                    work->data[idx].param[BATTLE_RECORDER_BUTTON_DATA_PARAM_MSGID] = 26;
                }
                break;
            }
            case BATTLE_RECORDER_BUTTON_VALID_TYPE_MUSICAL:
                work->data[idx].param[BATTLE_RECORDER_BUTTON_DATA_PARAM_VALID] = info->hasMusicalShot;
                break;
            default:
                work->data[idx].param[BATTLE_RECORDER_BUTTON_DATA_PARAM_VALID] = TRUE;
                break;
            }
            idx++;
        }
    }
}

const BattleRecorderButtonData *BattleRecorderButtonData_GetData(const BattleRecorderButtonDataSystem *work, int menuID,
                                                                 u16 buttonID) {
    int i;
    u32 idx;

    // GFL_ASSERT written out: the game prints the names this code had before, for BATTLE_RECORDER_MENUID_MAX
    // (BR_MENUID_MAX)
    if (!(menuID < BATTLE_RECORDER_MENUID_COUNT)) {
        GFL_DebugAssertFail("", 0, "menuID < BR_MENUID_MAX");
    }
    // GFL_ASSERT written out: the game prints the names this code had before, for buttonID (btnID),
    // sButtonDataTable (sc_btn_data_tbl)
    if (!(buttonID < sButtonDataTable[menuID].max)) {
        GFL_DebugAssertFail("", 0, "btnID < sc_btn_data_tbl[menuID].max");
    }
    idx = 0;
    for (i = 0; i < menuID; i++) {
        idx += sButtonDataTable[i].max;
    }
    return &work->data[idx + buttonID];
}

u16 BattleRecorderButtonData_GetNumber(const BattleRecorderButtonDataSystem *work, int menuID) {
    // GFL_ASSERT written out: the game prints the names this code had before, for BATTLE_RECORDER_MENUID_MAX
    // (BR_MENUID_MAX)
    if (!(menuID < BATTLE_RECORDER_MENUID_COUNT)) {
        GFL_DebugAssertFail("", 0, "menuID < BR_MENUID_MAX");
    }
    return sButtonDataTable[menuID].max;
}

u32 BattleRecorderButtonData_GetMaxNumber(const BattleRecorderButtonDataSystem *work) {
    u32 max = 0;
    int i;

    for (i = 0; i < BATTLE_RECORDER_MENUID_COUNT; i++) {
        if (max < BattleRecorderButtonData_GetNumber(work, i)) {
            max = BattleRecorderButtonData_GetNumber(work, i);
        }
    }
    return max;
}

u16 BattleRecorderButtonData_GetParam(const BattleRecorderButtonData *data, int paramID) {
    // GFL_ASSERT written out: the game prints the names this code had before, for BATTLE_RECORDER_BUTTON_DATA_PARAM_MAX
    // (BR_BTN_DATA_PARAM_MAX)
    if (!(paramID < BATTLE_RECORDER_BUTTON_DATA_PARAM_COUNT)) {
        GFL_DebugAssertFail("", 0, "paramID < BR_BTN_DATA_PARAM_MAX");
    }
    return data->param[paramID];
}

StringBuf *BattleRecorderButtonData_CreateString(const BattleRecorderButtonDataSystem *work,
                                                 const BattleRecorderButtonData *data, MessageData *msg,
                                                 HeapID heapId) {
    StringBuf *str;
    StringBuf *src;
    WordSet *wordSet;
    int validType = BattleRecorderButtonData_GetParam(data, BATTLE_RECORDER_BUTTON_DATA_PARAM_VALID_TYPE);
    BOOL isName = FALSE;
    u32 id;

    if (validType >= BATTLE_RECORDER_BUTTON_VALID_TYPE_MINE && validType <= BATTLE_RECORDER_BUTTON_VALID_TYPE_OTHER3) {
        id = validType - BATTLE_RECORDER_BUTTON_VALID_TYPE_MINE;
        isName = TRUE;
    }

    if (isName) {
        if (work->setup.recordInfo->isValid[id]) {
            wordSet = GFL_WordSetSystemCreateDefault(HEAPID_TAIL(heapId));
            GFL_WordSetSetStringBuffer(wordSet, 0, work->setup.recordInfo->name[id], work->setup.recordInfo->sex[id],
                                       TRUE, 2);
            src = GFL_MessageDataLoadStringBufferNew(
                msg, BattleRecorderButtonData_GetParam(data, BATTLE_RECORDER_BUTTON_DATA_PARAM_MSGID));
            str = GFL_StringBufCreate(GFL_StringBufGetCharCount(src) + 7, heapId);
            GFL_WordSetFormatStringBuffer(wordSet, str, src);
            GFL_WordSetSystemFree(wordSet);
            GFL_StringBufFree(src);
        } else {
            str = GFL_MessageDataLoadStringBufferNew(
                msg, BattleRecorderButtonData_GetParam(data, BATTLE_RECORDER_BUTTON_DATA_PARAM_MSGID));
        }
    } else {
        str = GFL_MessageDataLoadStringBufferNew(
            msg, BattleRecorderButtonData_GetParam(data, BATTLE_RECORDER_BUTTON_DATA_PARAM_MSGID));
    }
    return str;
}
