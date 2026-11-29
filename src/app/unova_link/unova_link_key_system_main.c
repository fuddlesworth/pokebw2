// The ROM names this file key_system_main.c.
#include "types.h"
#include "app/unova_link/unova_link.h"
#include "constants/arc.h"
#include "constants/script_text_banks.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_fade.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/os.h"
#include "nnsys/gfd.h"
#include "system/game/game_data.h"
#include "system/save_data/save_data_outside.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_key_info.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"
#include "system/zone/zone_data.h"
#include "text/script/global_10520.h"
#include "text/system/key_system.h"

// Phases of KeySystem_SequenceFadeIn.
enum {
    UNOVA_FADE_STEP_START = 0,
    UNOVA_FADE_STEP_WAIT = 1,
    UNOVA_FADE_STEP_END = 2,
};

// Phases of KeySystem_SequenceEndScene.
enum {
    UNOVA_END_SCENE_STEP_REQUEST = 0,
    UNOVA_END_SCENE_STEP_WAIT = 1,
    UNOVA_END_SCENE_STEP_END = 2,
};

// Phases of KeySystem_SequenceWirelessOff.
enum {
    UNOVA_WIRELESS_OFF_STEP_PRINT = 0,
    UNOVA_WIRELESS_OFF_STEP_WAIT_MESSAGE = 1,
    UNOVA_WIRELESS_OFF_STEP_END = 2,
};

// Phases of KeySystem_SequenceTop.
enum {
    UNOVA_TOP_STEP_START_SCENE = 0,
    UNOVA_TOP_STEP_FADE_IN = 1,
    UNOVA_TOP_STEP_MENU = 2,
    UNOVA_TOP_STEP_FADE_OUT = 3,
    UNOVA_TOP_STEP_END_SCENE = 4,
    UNOVA_TOP_STEP_END = 5,
};

// Phases of KeySystem_SequenceSaveCorrupted.
enum {
    UNOVA_CORRUPT_SAVE_STEP_START_SCENE = 0,
    UNOVA_CORRUPT_SAVE_STEP_FADE_IN = 1,
    UNOVA_CORRUPT_SAVE_STEP_PRINT = 2,
    UNOVA_CORRUPT_SAVE_STEP_WAIT_MESSAGE = 3,
    UNOVA_CORRUPT_SAVE_STEP_FADE_OUT = 4,
    UNOVA_CORRUPT_SAVE_STEP_END_SCENE = 5,
    UNOVA_CORRUPT_SAVE_STEP_END = 6,
};

// Phases of KeySystem_SequenceTopMenu.
enum {
    UNOVA_TOP_MENU_STEP_START_SCENE = 0,
    UNOVA_TOP_MENU_STEP_INPUT = 1,
    UNOVA_TOP_MENU_STEP_END_SCENE = 2,
    UNOVA_TOP_MENU_STEP_DISPATCH = 3,
    UNOVA_TOP_MENU_STEP_END = 4,
};

// Unova Link's proc: the BG, actors and windows that every part shares, and the main menu that leads to the Key
// System, Memory Link and the Nintendo 3DS Link with Pokémon Dream Radar

// The scrolling BG and its palette fades
struct KeySystemBG {
    fx32 scroll;
    u16 heapId;
    // KEY_SYSTEM_BG_FADE_*, 0 when none runs
    u32 fade;
    u16 frame;
    u16 duration;
    u16 mainColors[16];
    u16 subColors[16];
    u16 palettes[KEY_SYSTEM_BG_PALETTE_COUNT][16];
};

// The choices of the top menu
enum {
    TOP_MENU_KEY_SYSTEM,
    TOP_MENU_MEMORY_LINK,
    TOP_MENU_DREAM_RADAR,
    TOP_MENU_BACK,
};

static BOOL KeySystem_ProcInit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL KeySystem_ProcExit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL KeySystem_ProcMain(GameProc *proc, u32 *state, void *param, void *work);
static KeySystemBG *KeySystemBG_Create(HeapID heapId);
static void KeySystemBG_Free(KeySystemBG *bg);
static void KeySystemBG_Load(KeySystemBG *bg, HeapID heapId);
static void KeySystemBG_Update(KeySystemBG *bg);
static void KeySystemCellActor_Init(KeySystemCellActor *cellActor, KeySystemGraphic *graphic, HeapID heapId);
static void KeySystemCellActor_LoadResources(KeySystemCellActor *cellActor, HeapID heapId);
static void KeySystemCellActor_FreeResources(KeySystemCellActor *cellActor);
static void KeySystemTags_Init(KeySystemTag *tags, HeapID heapId);
static void KeySystemTags_Clear(KeySystemTag *tags);
static void KeySystem_CreateDefaultTitleWindow(KeySystemWork *wk, HeapID heapId);
static void KeySystem_SequenceSaveCorrupted(KeySystemSequence *seq, int *state, void *work);
static void KeySystem_SequenceTopMenu(KeySystemSequence *seq, int *state, void *work);
static void KeySystem_SequenceStartTopScene(KeySystemSequence *seq, int *state, void *work);
static void KeySystem_SequenceStartMessageScene(KeySystemSequence *seq, int *state, void *work);
static void KeySystemTopScene_Init(void *work, HeapID heapId);
static BOOL KeySystemTopScene_Main(void *work);
static void KeySystemTopScene_Exit(void *work);
static void KeySystemMessageScene_Init(void *work, HeapID heapId);
static BOOL KeySystemMessageScene_Main(void *work);
static void KeySystemMessageScene_Exit(void *work);

const GameProcFunctions UNOVA_LINK_PROC_FUNCTIONS = {
    KeySystem_ProcInit,
    KeySystem_ProcMain,
    KeySystem_ProcExit,
};

// The first step of the sequence for each UNOVA_LINK_MODE_*
static const KeySystemSequenceFunction sStartSeqs[] = {
    KeySystemFlow_SequenceGameClear,
    KeySystem_SequenceTop,
};

static const u32 sPreloadedSeqs[] = {
    SEQ_BGM_DATA_CONV,
    SEQ_SE_MSCL_04,
};

static const KeySystemSceneFuncs sTopSceneFuncs = {
    KeySystemTopScene_Init,
    KeySystemTopScene_Main,
    KeySystemTopScene_Exit,
    NULL,
};

static const KeySystemSceneFuncs sMessageSceneFuncs = {
    KeySystemMessageScene_Init,
    KeySystemMessageScene_Main,
    KeySystemMessageScene_Exit,
    NULL,
};

static BOOL KeySystem_ProcInit(GameProc *proc, u32 *state, void *param, void *work) {
    KeySystemWork *wk;
    GameData *gameData;
    KeySystemSequenceFunction first;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_KEY_SYSTEM, 0x30000);
    wk = GFL_ProcInitSubsystem(proc, sizeof(KeySystemWork), HEAPID_KEY_SYSTEM);
    MI_CpuFill8(wk, 0, sizeof(KeySystemWork));
    wk->param = param;
    if (param == NULL) {
        wk->param = GFL_HeapAllocate(HEAPID_KEY_SYSTEM, sizeof(UnovaLinkParam), TRUE, "key_system_main.c", 152);
        wk->param->mode = UNOVA_LINK_MODE_START_MENU;
        wk->param->gameData = GameData_Create(HEAPID_KEY_SYSTEM);
        InitZoneDataSystem(HEAPID_KEY_SYSTEM);
    }
    gameData = wk->param->gameData;
    wk->net = KeySystemNet_Create(&gameData, HEAPID_KEY_SYSTEM);
    KeySystemTags_Init(wk->tags, HEAPID_KEY_SYSTEM);
    wk->seq = KeySystemSequence_Create(12, wk, NULL, HEAPID_KEY_SYSTEM);
    first = sStartSeqs[wk->param->mode];
    if (SaveControl_GetErrors(GameData_GetSaveControl(wk->param->gameData)) & 2) {
        first = KeySystem_SequenceSaveCorrupted;
    }
    KeySystemSequence_Set(wk->seq, first);
    KeySystem_Setup(wk, HEAPID_KEY_SYSTEM);
    return TRUE;
}

static BOOL KeySystem_ProcExit(GameProc *proc, u32 *state, void *param, void *work) {
    KeySystemWork *wk = work;

    if (wk->enteredCode != NULL) {
        GFL_StringBufFree(wk->enteredCode);
    }
    KeySystem_Teardown(wk, FALSE);
    KeySystemSequence_Free(wk->seq);
    KeySystemNet_Free(wk->net);
    if (param == NULL) {
        FreeZoneDataSystem();
        GameData_Free(wk->param->gameData);
        GFL_HeapFree(wk->param);
        OS_ResetSystem(0);
    }
    if (wk->wbSave != NULL) {
        GFL_HeapFree(wk->wbSave);
    }
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_KEY_SYSTEM);
    return TRUE;
}

static BOOL KeySystem_ProcMain(GameProc *proc, u32 *state, void *param, void *work) {
    KeySystemWork *wk = work;

    if (wk->net != NULL) {
        switch (KeySystemNet_CheckError(wk->net)) {
        case KEY_SYSTEM_NET_ERROR_NONE:
            break;
        case 1:
        case KEY_SYSTEM_NET_ERROR:
        default:
            KeySystemNet_Reset(wk->net);
            GFL_SoundStop();
            if (wk->wbSave != NULL) {
                GFL_HeapFree(wk->wbSave);
                wk->wbSave = NULL;
            }
            KeySystemNet_SetMode(wk->net, KEY_SYSTEM_NET_MODE_NONE);
            KeySystemSequence_PopTo(wk->seq, KeySystem_SequenceTop);
            if (wk->menu != NULL) {
                KeySystem_FreeMenu(wk);
            }
            KeySystemScene_Abort(wk->scene);
            KeySystemBG_StartFade(wk->bg, KEY_SYSTEM_BG_FADE_0, 1);
            if (wk->msgWin != NULL) {
                KeySystem_FreeMessageWindow(wk);
            }
            KeySystemTags_Clear(wk->tags);
            KeySystemSequence_Push(wk->seq, KeySystem_SequenceTopMenu);
            return FALSE;
        }
    }
    KeySystemSequence_Run(wk->seq);
    if (wk->graphic != NULL) {
        KeySystemGraphic_Update(wk->graphic);
        KeySystemGraphic_Begin3D(wk->graphic);
        KeySystemGraphic_End3D(wk->graphic);
    }
    if (wk->scene != NULL) {
        KeySystemScene_Update(wk->scene);
    }
    if (wk->bg != NULL) {
        KeySystemBG_Update(wk->bg);
    }
    if (wk->printQueue != NULL) {
        PrintQueue_Main(wk->printQueue);
    }
    if (wk->titleWindow != NULL) {
        KeySystemMessageWindow_Update(wk->titleWindow);
    }
    if (wk->msgWin != NULL) {
        KeySystemMessageWindow_Update(wk->msgWin);
    }
    if (wk->infoWindow != NULL) {
        KeySystemMessageWindow_Update(wk->infoWindow);
    }
    if (wk->messageWindowGroup != NULL) {
        KeySystemMessageWindowGroup_Update(wk->messageWindowGroup);
    }
    if (wk->list != NULL) {
        KeySystemList_Draw(wk->list);
    }
    if (wk->menu != NULL) {
        KeySystemMenu_UpdatePrint(wk->menu);
    }
    if (wk->net != NULL) {
        KeySystemNet_Update(wk->net);
    }
    if (KeySystemSequence_IsEmpty(wk->seq)) {
        return TRUE;
    }
    return FALSE;
}

void KeySystem_SequenceFadeIn(KeySystemSequence *seq, int *state, void *work) {
    switch (*state) {
    case UNOVA_FADE_STEP_START:
        GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 0, 0);
        (*state)++;
        break;
    case UNOVA_FADE_STEP_WAIT:
        if (!GFL_FadeIsRunning()) {
            (*state)++;
        }
        break;
    case UNOVA_FADE_STEP_END:
        KeySystemSequence_Pop(seq);
        break;
    }
}

void KeySystem_SequenceFadeOut(KeySystemSequence *seq, int *state, void *work) {
    switch (*state) {
    case UNOVA_FADE_STEP_START:
        GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 0, 16, 0);
        (*state)++;
        break;
    case UNOVA_FADE_STEP_WAIT:
        if (!GFL_FadeIsRunning()) {
            (*state)++;
        }
        break;
    case UNOVA_FADE_STEP_END:
        KeySystemSequence_Pop(seq);
        break;
    }
}

void KeySystem_SequenceFadeInUnused(KeySystemSequence *seq, int *state, void *work) {
    switch (*state) {
    case UNOVA_FADE_STEP_START:
        GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 0, 0);
        (*state)++;
        break;
    case UNOVA_FADE_STEP_WAIT:
        if (!GFL_FadeIsRunning()) {
            (*state)++;
        }
        break;
    case UNOVA_FADE_STEP_END:
        KeySystemSequence_Pop(seq);
        break;
    }
}

void KeySystem_SequenceFadeOutWhite(KeySystemSequence *seq, int *state, void *work) {
    switch (*state) {
    case UNOVA_FADE_STEP_START:
        GFL_FadeSet(FADE_ENGINE_A_WHITE | FADE_ENGINE_B_WHITE, 0, 16, 0);
        (*state)++;
        break;
    case UNOVA_FADE_STEP_WAIT:
        if (!GFL_FadeIsRunning()) {
            (*state)++;
        }
        break;
    case UNOVA_FADE_STEP_END:
        KeySystemSequence_Pop(seq);
        break;
    }
}

void KeySystem_SequenceEndScene(KeySystemSequence *seq, int *state, void *work) {
    KeySystemWork *wk = work;

    switch (*state) {
    case UNOVA_END_SCENE_STEP_REQUEST:
        KeySystemScene_RequestEnd(wk->scene);
        (*state)++;
        break;
    case UNOVA_END_SCENE_STEP_WAIT:
        if (KeySystemScene_IsIdle(wk->scene)) {
            (*state)++;
        }
        break;
    case UNOVA_END_SCENE_STEP_END:
        KeySystemSequence_Pop(seq);
        break;
    }
}

void KeySystem_SequenceWirelessOff(KeySystemSequence *seq, int *state, void *work) {
    KeySystemWork *wk = work;
    MsgData *msgData;
    StrBuf *str;

    switch (*state) {
    case UNOVA_WIRELESS_OFF_STEP_PRINT:
        KeySystem_CreateMessageWindow(wk, HEAPID_KEY_SYSTEM);
        msgData = GFL_MessageSystemLoadData(FALSE, ARCID_SCRIPT_MESSAGE, SCRIPT_TEXT_GLOBAL_10520, HEAPID_KEY_SYSTEM);
        str = GFL_MessageDataLoadStringBufferNew(msgData, Global10520_Text_WirelessCommunicationsTurnedOff);
        KeySystemMessageWindow_PrintString(wk->msgWin, str, KEY_SYSTEM_MESSAGE_STREAM);
        GFL_StringBufFree(str);
        GFL_MessageDataFree(msgData);
        GFL_BGSystemQueueScriptLoad(0);
        *state = UNOVA_WIRELESS_OFF_STEP_WAIT_MESSAGE;
        break;
    case UNOVA_WIRELESS_OFF_STEP_WAIT_MESSAGE:
        if (KeySystemMessageWindow_IsDone(wk->msgWin)) {
            KeySystem_FreeMessageWindow(wk);
            GFL_BGSystemQueueScriptLoad(0);
            *state = UNOVA_WIRELESS_OFF_STEP_END;
        }
        break;
    case UNOVA_WIRELESS_OFF_STEP_END:
        KeySystemSequence_Pop(seq);
        break;
    }
}

static KeySystemBG *KeySystemBG_Create(HeapID heapId) {
    return GFL_HeapAllocate(heapId, sizeof(KeySystemBG), TRUE, "key_system_main.c", 676);
}

static void KeySystemBG_Free(KeySystemBG *bg) {
    GFL_HeapFree(bg);
}

static void KeySystemBG_Load(KeySystemBG *bg, HeapID heapId) {
    ArcTool *arc;
    void *file;
    NNSG2dPaletteData *palette;
    u16 *colors;

    bg->heapId = heapId;
    GFL_BGSystemClearCharCore(0, 32, 0, heapId);
    GFL_BGSystemClearCharCore(1, 32, 0, heapId);
    GFL_BGSystemClearCharCore(4, 32, 0, heapId);

    arc = GFL_ArcSystemCreateFileHandle(ARCID_KEY_SYSTEM, heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 0, 0, 0, 32, heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 0, 4, 0, 32, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 3, 3, 0, 0, FALSE, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 3, 2, 0, 0, FALSE, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 3, 7, 0, 0, FALSE, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 3, 6, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 6, 3, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 6, 7, 0, 0, FALSE, heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 1, 0, 32, 64, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 4, 1, 10, 0, FALSE, heapId);

    file = GFL_G2DIOReadNCLRArc(arc, 0, &palette, heapId);
    colors = palette->pRawData;
    MI_CpuCopy8(&colors[0], bg->palettes[0], sizeof(bg->palettes[0]));
    MI_CpuCopy8(&colors[16], bg->palettes[1], sizeof(bg->palettes[1]));
    MI_CpuCopy8(&colors[32], bg->palettes[2], sizeof(bg->palettes[2]));
    MI_CpuCopy8(&colors[48], bg->palettes[3], sizeof(bg->palettes[3]));
    MI_CpuCopy8(&colors[64], bg->palettes[4], sizeof(bg->palettes[4]));
    GFL_HeapFree(file);
    GFL_ArcToolFree(arc);

    LoadSystemMessageBox(0, 1, 15, 0, HEAPID_KEY_SYSTEM);
    LoadSystemMessageBox(4, 1, 15, 0, HEAPID_KEY_SYSTEM);

    arc = GFL_ArcSystemCreateFileHandle(ARCID_FONT, heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 5, 0, 14 * 32, 32, heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 5, 4, 14 * 32, 32, heapId);
    GFL_ArcToolFree(arc);
}

static void KeySystemBG_Update(KeySystemBG *bg) {
    u16 *to;
    u16 *from;
    u16 t;

    bg->scroll -= 0x333;
    GFL_BGSystemMoveBGRequest(3, BG_MOVE_SET_Y, bg->scroll >> FX32_SHIFT);
    GFL_BGSystemMoveBGRequest(7, BG_MOVE_SET_Y, bg->scroll >> FX32_SHIFT);
    if (bg->fade != KEY_SYSTEM_BG_FADE_NONE) {
        t = 0x7fff * bg->frame / bg->duration;
        switch (bg->fade) {
        case KEY_SYSTEM_BG_FADE_0_TO_1:
            to = bg->palettes[1];
            from = bg->palettes[0];
            break;
        case KEY_SYSTEM_BG_FADE_0_TO_2:
            to = bg->palettes[2];
            from = bg->palettes[0];
            break;
        case KEY_SYSTEM_BG_FADE_1_TO_0:
            to = bg->palettes[0];
            from = bg->palettes[1];
            break;
        case KEY_SYSTEM_BG_FADE_2_TO_0:
            to = bg->palettes[0];
            from = bg->palettes[2];
            break;
        case KEY_SYSTEM_BG_FADE_3_TO_0:
            to = bg->palettes[0];
            from = bg->palettes[3];
            break;
        case KEY_SYSTEM_BG_FADE_0_TO_3:
            to = bg->palettes[3];
            from = bg->palettes[0];
            break;
        case KEY_SYSTEM_BG_FADE_4_TO_3:
            to = bg->palettes[3];
            from = bg->palettes[4];
            break;
        case KEY_SYSTEM_BG_FADE_3_TO_4:
            to = bg->palettes[4];
            from = bg->palettes[3];
            break;
        case KEY_SYSTEM_BG_FADE_0:
            to = bg->palettes[0];
            from = to;
            break;
        }
        KeySystem_BlendPalette(NNS_GFD_DST_2D_BG_PLTT_MAIN, bg->mainColors, t, 0, from, to);
        KeySystem_BlendPalette(NNS_GFD_DST_2D_BG_PLTT_SUB, bg->subColors, t, 0, from, to);
        if (bg->frame++ >= bg->duration) {
            bg->fade = KEY_SYSTEM_BG_FADE_NONE;
        }
    }
}

void KeySystemBG_StartFade(KeySystemBG *bg, u32 fade, u16 duration) {
    bg->fade = fade;
    bg->frame = 0;
    bg->duration = duration;
}

void KeySystemBG_LoadScreen(KeySystemBG *bg, u8 bgId, u32 screen) {
    u32 fileId;

    switch (screen) {
    case KEY_SYSTEM_SCREEN_COMMON:
        fileId = 7;
        break;
    case KEY_SYSTEM_SCREEN_DREAM_RADAR_RECEIVED:
        fileId = 10;
        break;
    case KEY_SYSTEM_SCREEN_DREAM_RADAR_MENU:
        fileId = 11;
        break;
    case KEY_SYSTEM_SCREEN_KEYS_SENT:
        fileId = 9;
        break;
    case KEY_SYSTEM_SCREEN_KEYS_HELD:
        fileId = 8;
        break;
    default:
        return;
    }
    loadBGScreenToVramByNarcNoReserveNegAlign(ARCID_KEY_SYSTEM, fileId, bgId, 0, 0, FALSE, bg->heapId);
}

static void KeySystemCellActor_Init(KeySystemCellActor *cellActor, KeySystemGraphic *graphic, HeapID heapId) {
    MI_CpuFill8(cellActor, 0, sizeof(KeySystemCellActor));
    cellActor->unit = KeySystemGraphic_GetCellActorUnit(graphic);
}

static void KeySystemCellActor_LoadResources(KeySystemCellActor *cellActor, HeapID heapId) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_KEY_SYSTEM, heapId);

    cellActor->resources[KEY_SYSTEM_RESOURCE_CHARACTERS] = CellActorSystem_LoadChars(arc, 5, FALSE, 0, heapId);
    cellActor->resources[KEY_SYSTEM_RESOURCE_PALETTE] = CellActorSystem_LoadPlttRange(arc, 2, 0, 0, 0, 4, heapId);
    cellActor->resources[KEY_SYSTEM_RESOURCE_ANIMATIONS] = CellActorSystem_LoadCellAnims(arc, 13, 14, heapId);
    GFL_ArcToolFree(arc);
}

static void KeySystemCellActor_FreeResources(KeySystemCellActor *cellActor) {
    CellActorSystem_FreePltt(cellActor->resources[KEY_SYSTEM_RESOURCE_PALETTE]);
    CellActorSystem_FreeChars(cellActor->resources[KEY_SYSTEM_RESOURCE_CHARACTERS]);
    CellActorSystem_FreeCellAnims(cellActor->resources[KEY_SYSTEM_RESOURCE_ANIMATIONS]);
}

CellActor *KeySystemCellActor_Create(KeySystemCellActor *cellActor, u32 id, HeapID heapId) {
    CellActorSetup setup;
    BOOL autoAnim = TRUE;
    BOOL visible = TRUE;
    u32 affineMode = 2;
    u32 surface;

    switch (id) {
    case KEY_SYSTEM_ACTOR_IR_SIGNAL_LOWER:
        surface = CELL_ACTOR_SURFACE_MAIN;
        setup.x = 128;
        setup.y = 113;
        setup.sequence = KEY_SYSTEM_ANIM_IR_SIGNAL_LOWER;
        setup.priority = 0;
        setup.bgPriority = 1;
        break;
    case KEY_SYSTEM_ACTOR_IR_SIGNAL_UPPER:
        surface = CELL_ACTOR_SURFACE_MAIN;
        setup.x = 128;
        setup.y = 77;
        setup.sequence = KEY_SYSTEM_ANIM_IR_SIGNAL_UPPER;
        setup.priority = 0;
        setup.bgPriority = 1;
        break;
    case KEY_SYSTEM_ACTOR_CONSOLE_LOWER:
        surface = CELL_ACTOR_SURFACE_MAIN;
        setup.x = 57;
        setup.y = 154;
        setup.sequence = KEY_SYSTEM_ANIM_CONSOLE_LOWER_IR;
        setup.priority = 0;
        setup.bgPriority = 1;
        affineMode = 1;
        break;
    case KEY_SYSTEM_ACTOR_CONSOLE_UPPER:
        surface = CELL_ACTOR_SURFACE_MAIN;
        setup.x = 200;
        setup.y = 38;
        setup.sequence = KEY_SYSTEM_ANIM_CONSOLE_UPPER_IR;
        setup.priority = 0;
        setup.bgPriority = 1;
        affineMode = 1;
        break;
    case KEY_SYSTEM_ACTOR_LOCK_FIRST:
    case KEY_SYSTEM_ACTOR_LOCK_SECOND:
    case KEY_SYSTEM_ACTOR_LOCK_THIRD:
        surface = CELL_ACTOR_SURFACE_MAIN;
        setup.x = 0;
        setup.y = 0;
        setup.sequence = KEY_SYSTEM_ANIM_LOCK_CLOSED;
        setup.priority = 0;
        setup.bgPriority = 0;
        break;
    case KEY_SYSTEM_ACTOR_MEMORY_TRIPLE_TEAM:
    case KEY_SYSTEM_ACTOR_MEMORY_DIFFERENT_BONES_AND_DREAMS:
    case KEY_SYSTEM_ACTOR_MEMORY_HEARTS_DESIRE:
    case KEY_SYSTEM_ACTOR_MEMORY_NEW_LIGHT:
    case KEY_SYSTEM_ACTOR_MEMORY_TAKING_NEXT_LEVEL:
    case KEY_SYSTEM_ACTOR_MEMORY_WHITE_AND_BLACK:
    case KEY_SYSTEM_ACTOR_MEMORY_FAREWELL_BELOVED_SISTER:
    case KEY_SYSTEM_ACTOR_MEMORY_MEETING_FRIENDS:
        visible = FALSE;
    case KEY_SYSTEM_ACTOR_CURRENT_SETTING:
        surface = CELL_ACTOR_SURFACE_MAIN;
        setup.x = 200;
        setup.y = 38;
        setup.sequence = KEY_SYSTEM_ANIM_CHECKMARK;
        setup.priority = 0;
        setup.bgPriority = 2;
        break;
    case KEY_SYSTEM_ACTOR_KEY:
        surface = CELL_ACTOR_SURFACE_MAIN;
        setup.x = 128;
        setup.y = 98;
        setup.sequence = KEY_SYSTEM_ANIM_KEY_DROP;
        setup.priority = 0;
        setup.bgPriority = 1;
        autoAnim = FALSE;
        visible = FALSE;
        break;
    case KEY_SYSTEM_ACTOR_NAMEPLATE:
        surface = CELL_ACTOR_SURFACE_MAIN;
        setup.x = 128;
        setup.y = 98;
        setup.sequence = KEY_SYSTEM_ANIM_NAMEPLATE;
        setup.priority = 2;
        setup.bgPriority = 1;
        autoAnim = FALSE;
        visible = FALSE;
        break;
    case KEY_SYSTEM_ACTOR_UNLOCK_EFFECT:
        surface = CELL_ACTOR_SURFACE_MAIN;
        setup.x = 128;
        setup.y = 98;
        setup.sequence = KEY_SYSTEM_ANIM_UNLOCK_EFFECT;
        setup.priority = 0;
        setup.bgPriority = 0;
        visible = FALSE;
        autoAnim = FALSE;
        break;
    case KEY_SYSTEM_ACTOR_ANIMATED_LOCK:
        surface = CELL_ACTOR_SURFACE_MAIN;
        setup.x = 128;
        setup.y = 98;
        setup.sequence = KEY_SYSTEM_ANIM_LOCK_OPEN;
        setup.priority = 1;
        setup.bgPriority = 1;
        autoAnim = FALSE;
        visible = FALSE;
        break;
    case KEY_SYSTEM_ACTOR_SCROLL_UP:
        surface = CELL_ACTOR_SURFACE_MAIN;
        setup.x = 248;
        setup.y = 40;
        setup.sequence = KEY_SYSTEM_ANIM_SCROLL_UP;
        setup.priority = 0;
        setup.bgPriority = 0;
        visible = FALSE;
        break;
    case KEY_SYSTEM_ACTOR_SCROLL_DOWN:
        surface = CELL_ACTOR_SURFACE_MAIN;
        setup.x = 248;
        setup.y = 174;
        setup.sequence = KEY_SYSTEM_ANIM_SCROLL_DOWN;
        setup.priority = 0;
        setup.bgPriority = 0;
        visible = FALSE;
        break;
    case KEY_SYSTEM_ACTOR_LOADING:
        surface = CELL_ACTOR_SURFACE_MAIN;
        setup.x = 128;
        setup.y = 96;
        setup.sequence = KEY_SYSTEM_ANIM_LOADING;
        setup.priority = 0;
        setup.bgPriority = 0;
        visible = FALSE;
        break;
    default:
        return NULL;
    }
    cellActor->actors[id] =
        CellActor_Create(cellActor->unit, cellActor->resources[KEY_SYSTEM_RESOURCE_CHARACTERS],
                         cellActor->resources[KEY_SYSTEM_RESOURCE_PALETTE],
                         cellActor->resources[KEY_SYSTEM_RESOURCE_ANIMATIONS], &setup, surface, heapId);
    CellActor_SetAutoAnim(cellActor->actors[id], autoAnim);
    CellActor_SetVisible(cellActor->actors[id], visible);
    CellActor_SetAffineMode(cellActor->actors[id], affineMode);
    return cellActor->actors[id];
}

void KeySystemCellActor_Delete(KeySystemCellActor *cellActor, u32 id) {
    if (cellActor->actors[id] != NULL) {
        CellActor_Delete(cellActor->actors[id]);
        cellActor->actors[id] = NULL;
    }
}

CellActor *KeySystemCellActor_GetActor(KeySystemCellActor *cellActor, u32 id) {
    return cellActor->actors[id];
}

u32 KeySystemCellActor_GetResource(KeySystemCellActor *cellActor, u32 id) {
    return cellActor->resources[id];
}

CellActorUnit *KeySystemCellActor_GetUnit(KeySystemCellActor *cellActor) {
    return cellActor->unit;
}

static void KeySystemTags_Init(KeySystemTag *tags, HeapID heapId) {
    MI_CpuFill8(tags, 0, sizeof(KeySystemTag) * KEY_SYSTEM_TAG_COUNT);
}

void KeySystemTags_Set(KeySystemTag *tags, const char *tag, u32 value) {
    int i;

    for (i = 0; i < KEY_SYSTEM_TAG_COUNT; i++) {
        if (tags[i].tag[0] == '\0') {
            MI_CpuCopy8(tag, tags[i].tag, sizeof(tags[i].tag));
            tags[i].value = value;
            return;
        }
    }
}

void KeySystemTags_Remove(KeySystemTag *tags, const char *tag) {
    int i;

    for (i = 0; i < KEY_SYSTEM_TAG_COUNT; i++) {
        if (_STD_CompareNString(tags[i].tag, tag) == 0) {
            MI_CpuFill8(tags[i].tag, 0, sizeof(tags[i].tag));
            tags[i].value = 0;
            return;
        }
    }
}

BOOL KeySystemTags_Has(KeySystemTag *tags, const char *tag) {
    int i;

    for (i = 0; i < KEY_SYSTEM_TAG_COUNT; i++) {
        if (_STD_CompareNString(tags[i].tag, tag) == 0) {
            return TRUE;
        }
    }
    return FALSE;
}

u32 KeySystemTags_Get(KeySystemTag *tags, const char *tag) {
    int i;

    for (i = 0; i < KEY_SYSTEM_TAG_COUNT; i++) {
        if (_STD_CompareNString(tags[i].tag, tag) == 0) {
            return tags[i].value;
        }
    }
    return 0;
}

static void KeySystemTags_Clear(KeySystemTag *tags) {
    int i;

    for (i = 0; i < KEY_SYSTEM_TAG_COUNT; i++) {
        MI_CpuFill8(tags[i].tag, 0, sizeof(tags[i].tag));
        tags[i].value = 0;
    }
}

void KeySystem_Setup(KeySystemWork *wk, HeapID heapId) {
    KeySystemData *data;
    SaveControl *save;

    GFL_OvlLoad(OVERLAY_ID(331));
    GFL_OvlLoad(OVERLAY_ID(139));
    wk->ov331Work = SaveOutside_Load(heapId);
    data = SaveOutside_GetKeyData(wk->ov331Work);
    save = GameData_GetSaveControl(wk->param->gameData);
    wk->memoryLink = KeySystemData_GetMemoryLink(data);
    if (SaveControl_IsDataAlreadyPresent(save)) {
        wk->keyInfo = getKeyInfoSaveBlk(save);
    } else {
        wk->keyInfo = KeySystemData_GetKeyInfo(data);
    }
    wk->graphic = KeySystemGraphic_Create(1, heapId);
    wk->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, heapId);
    wk->printQueue = PrintQueue_CreateDefault(heapId);
    wk->msgData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_KEY_SYSTEM, heapId);
    wk->wordSet = GFL_WordSetSystemCreateDefault(heapId);
    wk->stringBuf = GFL_StringBufCreate(128, heapId);
    wk->bg = KeySystemBG_Create(heapId);
    KeySystemBG_Load(wk->bg, heapId);
    KeySystemCellActor_Init(&wk->cellActor, wk->graphic, heapId);
    KeySystemCellActor_LoadResources(&wk->cellActor, heapId);
    wk->scene = KeySystemScene_Create(wk, heapId);
    KeySystemFlow_Init(wk, HEAPID_KEY_SYSTEM);
    DataConvert_Init(wk, HEAPID_KEY_SYSTEM);
    CygnusFlow_Init(wk, HEAPID_KEY_SYSTEM);
    KeySystem_CreateDefaultTitleWindow(wk, heapId);
    if (wk->preloadedSeqs == 0) {
        wk->preloadedSeqs = GFL_SoundBGMStack_Preload(sPreloadedSeqs, NELEMS(sPreloadedSeqs));
        GFL_SoundBGMPlay(SEQ_BGM_DATA_CONV, 0xffff);
    }
}

void KeySystem_Teardown(KeySystemWork *wk, BOOL keepSounds) {
    if (!keepSounds) {
        GFL_SoundBGMStopImmediate();
        GFL_SoundBGMStack_Unload(wk->preloadedSeqs);
        wk->preloadedSeqs = 0;
    }
    CygnusFlow_Exit(wk);
    KeySystemFlow_Exit(wk);
    KeySystemScene_Abort(wk->scene);
    if (wk->titleWindow != NULL) {
        KeySystem_FreeTitleWindow(wk);
    }
    if (wk->infoWindow != NULL) {
        KeySystemMessageWindow_Free(wk->infoWindow);
        wk->infoWindow = NULL;
    }
    if (wk->msgWin != NULL) {
        KeySystemMessageWindow_Free(wk->msgWin);
        wk->msgWin = NULL;
    }
    KeySystemScene_Free(wk->scene);
    wk->scene = NULL;
    KeySystemBG_Free(wk->bg);
    wk->bg = NULL;
    KeySystemCellActor_FreeResources(&wk->cellActor);
    KeySystemGraphic_Free(wk->graphic);
    wk->graphic = NULL;
    SaveOutside_Free(wk->ov331Work);
    wk->ov331Work = NULL;
    GFL_StringBufFree(wk->stringBuf);
    wk->stringBuf = NULL;
    GFL_WordSetSystemFree(wk->wordSet);
    wk->wordSet = NULL;
    GFL_MessageDataFree(wk->msgData);
    wk->msgData = NULL;
    PrintQueue_Free(wk->printQueue);
    wk->printQueue = NULL;
    GFL_FontFree(wk->font);
    wk->font = NULL;
    GFL_OvlUnload(OVERLAY_ID(139));
    GFL_OvlUnload(OVERLAY_ID(331));
}

void KeySystem_CreateMessageWindow(KeySystemWork *wk, HeapID heapId) {
    KeySystem_CreateMessageWindowOn(wk, 0, heapId);
}

void KeySystem_FreeMessageWindow(KeySystemWork *wk) {
    KeySystem_FreeMessageWindowOn(wk, 0);
}

void KeySystem_CreateMessageWindowOn(KeySystemWork *wk, u8 bg, HeapID heapId) {
    wk->msgWin = KeySystemMessageWindow_Create(bg, 1, 19, 30, 4, 14, wk->font, heapId);
    KeySystemMessageWindow_SetColor(wk->msgWin, PRINT_COLOR(1, 2, 15));
    KeySystemMessageWindow_Clear(wk->msgWin);
    KeySystemMessageWindow_DrawFrame(wk->msgWin, 1, 15);
}

void KeySystem_FreeMessageWindowOn(KeySystemWork *wk, u32 bg) {
    KeySystemMessageWindow_Free(wk->msgWin);
    wk->msgWin = NULL;
    GFL_BGSystemQueueScriptLoad(bg);
}

static void KeySystem_CreateDefaultTitleWindow(KeySystemWork *wk, HeapID heapId) {
    KeySystem_CreateTitleWindow(wk, 14, heapId);
}

void KeySystem_FreeTitleWindow(KeySystemWork *wk) {
    KeySystemMessageWindow_Clear(wk->titleWindow);
    KeySystemMessageWindow_Free(wk->titleWindow);
    wk->titleWindow = NULL;
    GFL_BGSystemQueueScriptLoad(0);
}

void KeySystem_CreateTitleWindow(KeySystemWork *wk, u8 width, HeapID heapId) {
    wk->titleWindow = KeySystemMessageWindow_Create(0, 0, 1, width, 2, 14, wk->font, heapId);
    KeySystemMessageWindow_SetColor(wk->titleWindow, PRINT_COLOR(1, 2, 0));
    KeySystemMessageWindow_SetPosition(wk->titleWindow, 0, 0, KEY_SYSTEM_ALIGN_CENTER);
}

void KeySystem_CreateInfoWindow(KeySystemWork *wk, HeapID heapId) {
    wk->infoWindow = KeySystemMessageWindow_Create(4, 2, 2, 28, 20, 14, wk->font, heapId);
    KeySystemMessageWindow_SetColor(wk->infoWindow, PRINT_COLOR(1, 2, 15));
    KeySystemMessageWindow_DrawFrame(wk->infoWindow, 1, 15);
}

void KeySystem_FreeInfoWindow(KeySystemWork *wk) {
    KeySystemMessageWindow_Free(wk->infoWindow);
    wk->infoWindow = NULL;
    GFL_BGSystemQueueScriptLoad(4);
}

void KeySystem_CreateYesNoMenu(KeySystemWork *wk, HeapID heapId) {
    KeySystemMenuSetup setup;

    MI_CpuFill8(&setup, 0, sizeof(KeySystemMenuSetup));
    setup.msgData = wk->msgData;
    setup.font = wk->font;
    setup.printQueue = wk->printQueue;
    setup.bg = 0;
    setup.palette = 14;
    setup.framePalette = 15;
    setup.frameChar = 1;
    setup.messageIds[KEY_SYSTEM_YES_NO_YES] = KeySystem_Text_Yes;
    setup.messageIds[KEY_SYSTEM_YES_NO_NUMBER] = KeySystem_Text_No;
    setup.count = KEY_SYSTEM_YES_NO_COUNT;
    setup.cancelable = TRUE;
    setup.cancelValue = KEY_SYSTEM_YES_NO_NUMBER;
    setup.cursor = KEY_SYSTEM_YES_NO_YES;
    wk->menu = KeySystemMenu_Create(&setup, heapId);
}

void KeySystem_FreeMenu(KeySystemWork *wk) {
    KeySystemMenu_Free(wk->menu);
    wk->menu = NULL;
}

void KeySystem_SequenceTop(KeySystemSequence *seq, int *state, void *work) {
    switch (*state) {
    case UNOVA_TOP_STEP_START_SCENE:
        KeySystemSequence_Push(seq, KeySystem_SequenceStartTopScene);
        (*state)++;
        break;
    case UNOVA_TOP_STEP_FADE_IN:
        KeySystemSequence_Push(seq, KeySystem_SequenceFadeIn);
        (*state)++;
        break;
    case UNOVA_TOP_STEP_MENU:
        KeySystemSequence_Push(seq, KeySystem_SequenceTopMenu);
        (*state)++;
        break;
    case UNOVA_TOP_STEP_FADE_OUT:
        KeySystemSequence_Push(seq, KeySystem_SequenceFadeOutWhite);
        (*state)++;
        break;
    case UNOVA_TOP_STEP_END_SCENE:
        KeySystemSequence_Push(seq, KeySystem_SequenceEndScene);
        (*state)++;
        break;
    case UNOVA_TOP_STEP_END:
        KeySystemSequence_Reset(seq);
        break;
    }
}

static void KeySystem_SequenceSaveCorrupted(KeySystemSequence *seq, int *state, void *work) {
    KeySystemWork *wk = work;

    switch (*state) {
    case UNOVA_CORRUPT_SAVE_STEP_START_SCENE:
        KeySystemSequence_Push(seq, KeySystem_SequenceStartMessageScene);
        (*state)++;
        break;
    case UNOVA_CORRUPT_SAVE_STEP_FADE_IN:
        KeySystemSequence_Push(seq, KeySystem_SequenceFadeIn);
        (*state)++;
        break;
    case UNOVA_CORRUPT_SAVE_STEP_PRINT:
        KeySystemMessageWindow_PrintMessage(wk->msgWin, wk->msgData, KeySystem_Text_SavedGameDataCorrupted,
                                            KEY_SYSTEM_MESSAGE_STREAM);
        (*state)++;
        break;
    case UNOVA_CORRUPT_SAVE_STEP_WAIT_MESSAGE:
        if (KeySystemMessageWindow_IsDone(wk->msgWin)) {
            (*state)++;
        }
        break;
    case UNOVA_CORRUPT_SAVE_STEP_FADE_OUT:
        KeySystemSequence_Push(seq, KeySystem_SequenceFadeOutWhite);
        (*state)++;
        break;
    case UNOVA_CORRUPT_SAVE_STEP_END_SCENE:
        KeySystemSequence_Push(seq, KeySystem_SequenceEndScene);
        (*state)++;
        break;
    case UNOVA_CORRUPT_SAVE_STEP_END:
        KeySystemSequence_Reset(seq);
        break;
    }
}

static void KeySystem_SequenceTopMenu(KeySystemSequence *seq, int *state, void *work) {
    KeySystemWork *wk = work;

    switch (*state) {
    case UNOVA_TOP_MENU_STEP_START_SCENE:
        KeySystemSequence_Push(seq, KeySystem_SequenceStartTopScene);
        (*state)++;
        break;
    case UNOVA_TOP_MENU_STEP_INPUT:
        KeySystemList_Update(wk->list);
        if (KeySystemList_IsChanged(wk->list) && KeySystemMessageWindow_IsDone(wk->infoWindow)) {
            KeySystemMessageWindow_PrintMessage(wk->infoWindow, wk->msgData,
                                                KeySystemList_GetCursor(wk->list) +
                                                    KeySystem_Text_CommunicatePokemonBlackVersion,
                                                KEY_SYSTEM_MESSAGE_PRINT);
        }
        if (KeySystemList_IsDecided(wk->list)) {
            wk->choice = KeySystemList_GetCursor(wk->list);
            if (wk->choice == TOP_MENU_BACK) {
                *state = UNOVA_TOP_MENU_STEP_END;
                return;
            }
            KeySystemTags_Set(wk->tags, "MAN", KeySystemList_GetCursor(wk->list));
            (*state)++;
        }
        break;
    case UNOVA_TOP_MENU_STEP_END_SCENE:
        KeySystemSequence_Push(seq, KeySystem_SequenceEndScene);
        (*state)++;
        break;
    case UNOVA_TOP_MENU_STEP_DISPATCH:
        switch (wk->choice) {
        case TOP_MENU_KEY_SYSTEM:
            KeySystemBG_StartFade(wk->bg, KEY_SYSTEM_BG_FADE_1_TO_0, 30);
            KeySystemSequence_Push(seq, KeySystemFlow_SequenceMenu);
            break;
        case TOP_MENU_MEMORY_LINK:
            KeySystemBG_StartFade(wk->bg, KEY_SYSTEM_BG_FADE_2_TO_0, 30);
            KeySystemSequence_Push(seq, DataConvert_SequenceMenu);
            break;
        case TOP_MENU_DREAM_RADAR:
            KeySystemBG_StartFade(wk->bg, KEY_SYSTEM_BG_FADE_3_TO_0, 30);
            KeySystemSequence_Push(seq, CygnusFlow_SequenceMenu);
            break;
        }
        *state = UNOVA_TOP_MENU_STEP_START_SCENE;
        break;
    case UNOVA_TOP_MENU_STEP_END:
        KeySystemSequence_Pop(seq);
        break;
    }
}

static void KeySystem_SequenceStartTopScene(KeySystemSequence *seq, int *state, void *work) {
    KeySystemWork *wk = work;

    switch (*state) {
    case UNOVA_SCENE_START_STEP_START:
        KeySystemScene_Start(wk->scene, &sTopSceneFuncs, HEAPID_KEY_SYSTEM);
        (*state)++;
        break;
    case UNOVA_SCENE_START_STEP_WAIT:
        if (KeySystemScene_IsIdle(wk->scene)) {
            (*state)++;
        }
        break;
    case UNOVA_SCENE_START_STEP_END:
        KeySystemSequence_Pop(seq);
        break;
    }
}

static void KeySystem_SequenceStartMessageScene(KeySystemSequence *seq, int *state, void *work) {
    KeySystemWork *wk = work;

    switch (*state) {
    case UNOVA_SCENE_START_STEP_START:
        KeySystemScene_Start(wk->scene, &sMessageSceneFuncs, HEAPID_KEY_SYSTEM);
        (*state)++;
        break;
    case UNOVA_SCENE_START_STEP_WAIT:
        if (KeySystemScene_IsIdle(wk->scene)) {
            (*state)++;
        }
        break;
    case UNOVA_SCENE_START_STEP_END:
        KeySystemSequence_Pop(seq);
        break;
    }
}

static void KeySystemTopScene_Init(void *work, HeapID heapId) {
    KeySystemWork *wk = work;
    KeySystemListSetup setup;
    u32 i;

    if (wk->titleWindow == NULL) {
        KeySystem_CreateDefaultTitleWindow(wk, heapId);
    }
    MI_CpuFill8(&setup, 0, sizeof(KeySystemListSetup));
    setup.bg = 1;
    setup.unk04 = 14;
    setup.frameChar = 10;
    setup.palette = 1;
    setup.msgData = wk->msgData;
    setup.font = wk->font;
    setup.count = 4;
    if (KeySystemTags_Has(wk->tags, "MAN")) {
        setup.cursor = KeySystemTags_Get(wk->tags, "MAN");
        KeySystemTags_Remove(wk->tags, "MAN");
    } else {
        setup.cursor = 0;
    }
    for (i = 0; i < setup.count; i++) {
        setup.items[i].width = 26;
        setup.items[i].height = 2;
        setup.items[i].x = 3;
        setup.items[i].y = (setup.items[i].height + 3) * i + 5;
    }
    setup.items[0].msgId = KeySystem_Text_KeySystem_2;
    setup.items[1].msgId = KeySystem_Text_MemoryLink;
    setup.items[2].msgId = KeySystem_Text_Nintendo3dsLink;
    setup.items[3].msgId = KeySystem_Text_Back_2;
    wk->list = KeySystemList_Create(&setup, heapId);
    KeySystemMessageWindow_PrintMessage(wk->titleWindow, wk->msgData, KeySystem_Text_MainMenu,
                                        KEY_SYSTEM_MESSAGE_PRINT);
    KeySystem_CreateInfoWindow(wk, heapId);
    KeySystemMessageWindow_PrintMessage(
        wk->infoWindow, wk->msgData, KeySystemList_GetCursor(wk->list) + KeySystem_Text_CommunicatePokemonBlackVersion,
        KEY_SYSTEM_MESSAGE_PRINT);
    KeySystemBG_LoadScreen(wk->bg, 2, KEY_SYSTEM_SCREEN_COMMON);
}

static BOOL KeySystemTopScene_Main(void *work) {
    KeySystemWork *wk = work;
    BOOL titleDone = KeySystemMessageWindow_IsDone(wk->titleWindow);
    BOOL infoDone = KeySystemMessageWindow_IsDone(wk->infoWindow);
    BOOL listDone = KeySystemList_IsPrinted(wk->list);

    if (infoDone && listDone && titleDone) {
        GFL_BGSystemQueueScriptLoad(0);
        GFL_BGSystemQueueScriptLoad(2);
        GFL_BGSystemQueueScriptLoad(1);
        GFL_BGSystemQueueScriptLoad(4);
        return TRUE;
    }
    return FALSE;
}

static void KeySystemTopScene_Exit(void *work) {
    KeySystemWork *wk = work;

    KeySystem_FreeInfoWindow(wk);
    KeySystemList_Free(wk->list);
    wk->list = NULL;
    GFL_BGSystemQueueScriptLoad(1);
    GFL_BGSystemQueueScriptLoad(4);
}

static void KeySystemMessageScene_Init(void *work, HeapID heapId) {
    KeySystemWork *wk = work;

    KeySystem_CreateMessageWindow(wk, heapId);
    KeySystemMessageWindow_PrintMessage(wk->msgWin, wk->msgData, KeySystem_Text_Empty, KEY_SYSTEM_MESSAGE_PRINT);
    KeySystemMessageWindow_PrintMessage(wk->titleWindow, wk->msgData, KeySystem_Text_MainMenu,
                                        KEY_SYSTEM_MESSAGE_PRINT);
    KeySystemBG_LoadScreen(wk->bg, 2, KEY_SYSTEM_SCREEN_COMMON);
}

static BOOL KeySystemMessageScene_Main(void *work) {
    KeySystemWork *wk = work;
    BOOL titleDone = KeySystemMessageWindow_IsDone(wk->titleWindow);

    if (KeySystemMessageWindow_IsDone(wk->msgWin) && titleDone) {
        GFL_BGSystemQueueScriptLoad(2);
        GFL_BGSystemQueueScriptLoad(0);
        return TRUE;
    }
    return FALSE;
}

static void KeySystemMessageScene_Exit(void *work) {
    KeySystem_FreeMessageWindow(work);
}
