#include "types.h"
#include "app/town_map/town_map.h"
#include "app/town_map/town_map_data.h"
#include "app/ui/ui_scene.h"
#include "app/ui/ui_touch_bar.h"
#include "constants/arc.h"
#include "constants/text_banks.h"
#include "field/beacon/beacon_detail.h"
#include "field/beacon/beacon_detail_graphic.h"
#include "field/beacon/beacon_detail_local.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_fade.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nnsys/g2d.h"
#include "pml/pml_pokemon_graphic.h"
#include "system/easy_chat/easy_chat_draw.h"
#include "system/game/game_data.h"
#include "system/net/net_beacon_status.h"
#include "system/net/net_game_beacon.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"

// The screen of a beacon's details: the application that the C-Gear's log of passersby opens for one of its
// beacons. The upper screen shows the sender's profile, the touch screen where the sender is on the map and what the
// sender was doing, and the touch bar turns to the log's other beacons. The ROM has no name for this file;
// "beacon_detail.c" is a guess from its graphic file's, "beacon_detail_gra.c"

// How many beacons the log's list shows at once
#define LOG_LIST_ROWS 4

#define TRAINER_PALETTE 8

// The files of a set of cell actor graphics, and where they go
typedef struct {
    u8 vramType;
    u8 paletteOffset;
    u8 paletteCount;
    u16 paletteFile;
    u16 charFile;
    // The animations follow it
    u16 cellFile;
} BeaconDetailObjResourceFiles;

// The index of the beacon shown, until the one the screen was opened for is found
#define BEACON_DETAIL_INDEX_NONE 0xff

static BOOL BeaconDetail_Init(GameProc *proc, u32 *state, void *param, void *data);
static BOOL BeaconDetail_Exit(GameProc *proc, u32 *state, void *param, void *data);
static BOOL BeaconDetail_Main(GameProc *proc, u32 *state, void *param, void *data);
static u32 BeaconDetail_SequenceInput(BeaconDetailWork *work);
static u32 BeaconDetail_SequenceWait(BeaconDetailWork *work);
static u32 BeaconDetail_SequenceInit(BeaconDetailWork *work);
static u32 BeaconDetail_SequenceFadeIn(BeaconDetailWork *work);
static u32 BeaconDetail_SequenceFadeOut(BeaconDetailWork *work);
static void BeaconDetail_InitData(BeaconDetailWork *work);
static void BeaconDetail_FreeData(BeaconDetailWork *work);
static void BeaconDetail_InitSystems(BeaconDetailWork *work);
static void BeaconDetail_FreeSystems(BeaconDetailWork *work);
static void BeaconDetail_LoadBGs(BeaconDetailWork *work, HeapID heapId);
static void BeaconDetail_FreeBGs(BeaconDetailWork *work);
static TouchBar *BeaconDetail_CreateTouchBar(CellActorUnit *unit, HeapID heapId);
static void BeaconDetail_FreeTouchBar(TouchBar *touchBar);
static void BeaconDetail_UpdateTouchBar(TouchBar *touchBar);
static void BeaconDetail_LoadObjResource(BeaconDetailWork *work, BeaconDetailObjResource *res,
                                         const BeaconDetailObjResourceFiles *files, ArcTool *arc);
static void BeaconDetail_FreeObjResource(BeaconDetailWork *work, BeaconDetailObjResource *res);
static void BeaconDetail_LoadObjs(BeaconDetailWork *work, ArcTool *arc);
static void BeaconDetail_FreeObjs(BeaconDetailWork *work);
static void BeaconDetail_InitWindow(BeaconDetailWindow *window, u8 bg, u8 palette, u8 x, u8 y, u8 width, u8 height);
static CellActor *BeaconDetail_AddActor(BeaconDetailWork *work, CellActorUnit *unit, BeaconDetailObjResource *res,
                                        s16 x, s16 y, u8 anim, u8 priority, u8 bgPriority, u16 surface);
static void BeaconDetail_CreateMapActors(BeaconDetailWork *work);
static void BeaconDetail_FreeMapActors(BeaconDetailWork *work);
static void BeaconDetail_CreateInfoWindow(BeaconDetailWork *work);
static void BeaconDetail_FreeInfoWindow(BeaconDetailWork *work);
static void BeaconDetail_CreatePanels(BeaconDetailWork *work);
static void BeaconDetail_FreePanels(BeaconDetailWork *work);
static void BeaconDetail_UpdateEasyChatDraw(BeaconDetailWork *work);

// The widths of the windows of a panel's name, job, hobby and play time
static const u8 sBeaconDetailWindowWidths[] = { 19, 19, 19, 11 };

static const TouchBarItem sBeaconDetailTouchBarItems[] = {
    { TOUCHBAR_ICON_RETURN, { 232, 168 } },
    { TOUCHBAR_ICON_DOWN, { 200, 168 } },
    { TOUCHBAR_ICON_UP, { 168, 168 } },
};

static BOOL BeaconDetail_Init(GameProc *proc, u32 *state, void *param, void *data) {
    BeaconDetailWork *work;

    GFL_OvlLoad(OVERLAY_APP_UI);
    GFL_OvlLoad(OVERLAY_TOWNMAP);
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_BEACON_DETAIL, 0x30000);
    work = GFL_ProcInitSubsystem(proc, sizeof(BeaconDetailWork), HEAPID_BEACON_DETAIL);
    MI_CpuFill8(work, 0, sizeof(BeaconDetailWork));
    work->param = param;
    work->heapId = HEAPID_BEACON_DETAIL;
    work->tailHeapId = HEAPID_TAIL(HEAPID_BEACON_DETAIL);
    work->graphic = BeaconDetailGraphic_Create(GX_DISP_SELECT_SUB_MAIN, work->heapId);
    BeaconDetail_InitData(work);
    BeaconDetail_InitSystems(work);
    BeaconDetail_LoadBGs(work, work->heapId);
    BeaconDetail_CreateInfoWindow(work);
    BeaconDetail_LoadObjs(work, work->arc);
    BeaconDetail_CreateMapActors(work);
    BeaconDetail_CreatePanels(work);
    work->touchBar = BeaconDetail_CreateTouchBar(BeaconDetailGraphic_GetCellActorUnit(work->graphic), work->heapId);
    return TRUE;
}

static BOOL BeaconDetail_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    BeaconDetailWork *work = data;

    BeaconDetail_FreeTouchBar(work->touchBar);
    BeaconDetail_FreePanels(work);
    BeaconDetail_FreeMapActors(work);
    BeaconDetail_FreeObjs(work);
    BeaconDetail_FreeInfoWindow(work);
    BeaconDetail_FreeBGs(work);
    BeaconDetail_FreeSystems(work);
    BeaconDetail_FreeData(work);
    BeaconDetailGraphic_Free(work->graphic);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_BEACON_DETAIL);
    GFL_OvlUnload(OVERLAY_TOWNMAP);
    GFL_OvlUnload(OVERLAY_APP_UI);
    return TRUE;
}

static BOOL BeaconDetail_Main(GameProc *proc, u32 *state, void *param, void *data) {
    BeaconDetailWork *work = data;

    if (work->empty) {
        return TRUE;
    }
    if ((int)*state >= BEACON_DETAIL_SEQUENCE_INPUT && (int)*state <= BEACON_DETAIL_SEQUENCE_WAIT) {
        BeaconDetail_UpdateTouchBar(work->touchBar);
    }
    switch (*state) {
    case BEACON_DETAIL_SEQUENCE_INIT:
        *state = BeaconDetail_SequenceInit(work);
        break;
    case BEACON_DETAIL_SEQUENCE_FADE_IN:
        *state = BeaconDetail_SequenceFadeIn(work);
        break;
    case BEACON_DETAIL_SEQUENCE_INPUT:
        *state = BeaconDetail_SequenceInput(work);
        break;
    case BEACON_DETAIL_SEQUENCE_WAIT:
        *state = BeaconDetail_SequenceWait(work);
        break;
    case BEACON_DETAIL_SEQUENCE_FADE_OUT:
        *state = BeaconDetail_SequenceFadeOut(work);
        break;
    case BEACON_DETAIL_SEQUENCE_END:
        return TRUE;
    }
    GFL_TCBExManagerUpdate(work->tcbManager);
    PrintQueue_Main(work->printQueue);
    BeaconDetail_UpdateEasyChatDraw(work);
    BeaconDetailGraphic_Update(work->graphic);
    return FALSE;
}

static u32 BeaconDetail_SequenceInput(BeaconDetailWork *work) {
    return BeaconDetailSub_Input(work);
}

static u32 BeaconDetail_SequenceWait(BeaconDetailWork *work) {
    if (work->taskCount) {
        return BEACON_DETAIL_SEQUENCE_WAIT;
    }
    BeaconDetailSub_EndWait(work);
    return BEACON_DETAIL_SEQUENCE_INPUT;
}

enum {
    STEP_START,
    STEP_WAIT,
};

static u32 BeaconDetail_SequenceInit(BeaconDetailWork *work) {
    switch (work->seq) {
    case STEP_START:
        BeaconDetailSub_Start(work);
        work->seq++;
        break;
    case STEP_WAIT:
        if (PrintQueue_IsEmpty(work->printQueue)) {
            work->seq = 0;
            return BEACON_DETAIL_SEQUENCE_FADE_IN;
        }
        break;
    }
    return BEACON_DETAIL_SEQUENCE_INIT;
}

static u32 BeaconDetail_SequenceFadeIn(BeaconDetailWork *work) {
    switch (work->seq) {
    case STEP_START:
        GFL_FadeSet(3, 16, 0, 0);
        work->seq++;
        break;
    case STEP_WAIT:
        if (!GFL_FadeIsRunning()) {
            work->seq = 0;
            return BEACON_DETAIL_SEQUENCE_INPUT;
        }
        break;
    }
    return BEACON_DETAIL_SEQUENCE_FADE_IN;
}

static u32 BeaconDetail_SequenceFadeOut(BeaconDetailWork *work) {
    switch (work->seq) {
    case STEP_START:
        // The return button's animation ends first, unless the game itself ends the screen
        if (!work->param->lowBatteryExit) {
            BeaconDetail_UpdateTouchBar(work->touchBar);
            if (TouchBar_GetDecided(work->touchBar) != TOUCHBAR_ICON_RETURN) {
                break;
            }
        }
        GFL_FadeSet(3, 0, 16, 0);
        work->seq++;
        break;
    case STEP_WAIT:
        if (!GFL_FadeIsRunning()) {
            work->seq = 0;
            return BEACON_DETAIL_SEQUENCE_END;
        }
        break;
    }
    return BEACON_DETAIL_SEQUENCE_FADE_OUT;
}

// Lists the log's beacons that the screen can show, and finds the one it was opened for
static void BeaconDetail_InitData(BeaconDetailWork *work) {
    int i;
    int count;

    work->beacon = GameBeacon_Alloc(work->heapId);
    work->beaconStatus = GameData_GetBeaconStatus(work->param->gameData);
    work->infoTable = BeaconStatus_GetInfoTable(work->beaconStatus);
    count = GameBeaconInfoTable_GetCount(work->infoTable);
    work->index = BEACON_DETAIL_INDEX_NONE;
    for (i = 0; i < count; i++) {
        GameBeaconInfoTable_RingGet(work->infoTable, work->beacon, &work->time, i);
        if (GameBeacon_IsInvalid(work->beacon) || GameBeacon_IsGiftType(work->beacon)) {
            continue;
        }
        if (work->param->logIndex == i) {
            work->index = work->count;
        }
        work->logIndices[work->count++] = i;
    }
    if (work->index == BEACON_DETAIL_INDEX_NONE || work->index >= work->count) {
        work->index = 0;
    }
    if (work->count == 0) {
        work->empty = TRUE;
    }
    work->startLogIndex = work->logIndices[work->index];
    work->townMapData = TownMapData_Load(work->heapId);
}

// Scrolls the log's list to the beacon shown last, when it is not among the rows that the list showed
static void BeaconDetail_FreeData(BeaconDetailWork *work) {
    int logIndex = work->logIndices[work->index];
    int count = GameBeaconInfoTable_GetCount(work->infoTable);
    int row = work->param->logRow;
    int last = work->startLogIndex + (LOG_LIST_ROWS - 1 - row);
    int first = work->startLogIndex - row;

    if (logIndex < first || logIndex > last) {
        if (count - logIndex < LOG_LIST_ROWS) {
            logIndex = count - LOG_LIST_ROWS;
        }
        BeaconStatus_SetLogTop(work->beaconStatus, logIndex);
    }
    TownMapData_Free(work->townMapData);
    GFL_HeapFree(work->beacon);
}

static void BeaconDetail_InitSystems(BeaconDetailWork *work) {
    work->tcbManager = GFL_TCBExManagerCreate(work->heapId, work->heapId, 64, 128);
    work->arc = GFL_ArcSystemCreateFileHandle(ARCID_BEACON, work->heapId);
    GFL_TextRndUpdateColorIndexLUT(7, 8, 15);
    work->printQueue = PrintQueue_Create(0x800, work->heapId);
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, work->heapId);
    work->wordSet = GFL_WordSetSystemCreate(8, 64, work->heapId);
    work->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_BEACON_DETAIL, work->heapId);
    work->countryMessageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_COUNTRY_NAMES, work->heapId);
    work->formatBuf = GFL_StringBufCreate(145, work->heapId);
    work->textBuf = GFL_StringBufCreate(145, work->heapId);
    work->unk144 = GFL_StringBufCreate(145, work->heapId);
}

static void BeaconDetail_FreeSystems(BeaconDetailWork *work) {
    GFL_StringBufFree(work->unk144);
    GFL_StringBufFree(work->textBuf);
    GFL_StringBufFree(work->formatBuf);
    GFL_MessageDataFree(work->countryMessageData);
    GFL_MessageDataFree(work->messageData);
    GFL_WordSetSystemFree(work->wordSet);
    GFL_FontFree(work->font);
    PrintQueue_Clear(work->printQueue);
    PrintQueue_Free(work->printQueue);
    GFL_TextRndResetColorIndexLUT();
    GFL_TCBExManagerFree(work->tcbManager);
    GFL_ArcToolFree(work->arc);
}

// The profile's panels on the upper screen's BGs, and the town map with the frame of the info window on the touch
// screen's
static void BeaconDetail_LoadBGs(BeaconDetailWork *work, HeapID heapId) {
    ArcTool *townMapArc = GFL_ArcSystemCreateFileHandle(ARCID_TOWNMAP_GRA, heapId);

    GFL_G2DIOLoadArcNCLRDefault(townMapArc, 0, PALTYPE_MAIN_BG, 0, 0x200, heapId);
    GFL_G2DIOLoadArcNCLRDefault(work->arc, 28, PALTYPE_SUB_BG, 0, 0x200, heapId);
    GFL_BGSystemLoadArcNCGRStatic(work->arc, 30, 4, 0, 0, TRUE, heapId);
    GFL_BGSystemLoadArcNCGRStatic(work->arc, 30, 5, 0, 0, TRUE, heapId);
    GFL_BGSystemLoadArcNCGRStatic(work->arc, 30, 7, 0, 0, TRUE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(work->arc, 32, 4, 0, 0, TRUE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(work->arc, 32, 5, 0, 0, TRUE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(work->arc, 33, 7, 0, 0, TRUE, heapId);
    GFL_BGSystemSetScriptPaletteNumber(5, 0, 0, 32, 24, 1);
    GFL_BGSystemLoadScript(5);
    GFL_BGSystemLoadArcNCGRStatic(work->arc, 31, 1, 0, 0, TRUE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(work->arc, 34, 1, 0, 0x800, TRUE, heapId);
    GFL_BGSystemLoadArcNCGRStatic(townMapArc, 5, 2, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(townMapArc, 17, 2, 0, 0x800, FALSE, heapId);
    GFL_BGSystemLoadArcNCGRStatic(townMapArc, 7, 3, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(townMapArc, 16, 3, 0, 0x800, FALSE, heapId);
    work->versionPalette.file = GFL_ArcToolReadHeapNew(work->arc, 29, work->heapId);
    NNS_G2dGetUnpackedPaletteData(work->versionPalette.file, &work->versionPalette.data);
    work->versionPalette.raw = work->versionPalette.data->pRawData;
    GFL_ArcToolFree(townMapArc);
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_PLANEMASK_BG1,
                       GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ, 11, 5);
    G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1, GX_PLANEMASK_ALL, 13, 3);
}

static void BeaconDetail_FreeBGs(BeaconDetailWork *work) {
    GFL_HeapFree(work->versionPalette.file);
    G2S_BlendNone();
    G2_BlendNone();
}

static TouchBar *BeaconDetail_CreateTouchBar(CellActorUnit *unit, HeapID heapId) {
    TouchBarSetup setup;

    MI_CpuFill8(&setup, 0, sizeof(TouchBarSetup));
    setup.items = (TouchBarItem *)sBeaconDetailTouchBarItems;
    setup.count = NELEMS(sBeaconDetailTouchBarItems);
    setup.unit = unit;
    setup.bg = 0;
    setup.bgPalette = 13;
    setup.objPalette = 11;
    setup.vramType = CELL_ACTOR_VRAM_MAIN;
    return TouchBar_Create(&setup, heapId);
}

static void BeaconDetail_FreeTouchBar(TouchBar *touchBar) {
    TouchBar_Free(touchBar);
}

static void BeaconDetail_UpdateTouchBar(TouchBar *touchBar) {
    TouchBar_Main(touchBar);
}

static void BeaconDetail_LoadObjResource(BeaconDetailWork *work, BeaconDetailObjResource *res,
                                         const BeaconDetailObjResourceFiles *files, ArcTool *arc) {
    MI_CpuFill8(res, 0, sizeof(BeaconDetailObjResource));
    res->palette = CellActorSystem_LoadPlttRange(arc, files->paletteFile, files->vramType, files->paletteOffset * 0x20,
                                                 0, files->paletteCount, work->heapId);
    res->chars = CellActorSystem_LoadChars(arc, files->charFile, FALSE, files->vramType, work->heapId);
    res->cellAnims = CellActorSystem_LoadCellAnims(arc, files->cellFile, files->cellFile + 1, work->heapId);
}

static void BeaconDetail_FreeObjResource(BeaconDetailWork *work, BeaconDetailObjResource *res) {
    CellActorSystem_FreeCellAnims(res->cellAnims);
    CellActorSystem_FreeChars(res->chars);
    CellActorSystem_FreePltt(res->palette);
}

// The icons, the map's trainer with every view's characters and the palettes of the views, and a trainer picture
// for each panel
static void BeaconDetail_LoadObjs(BeaconDetailWork *work, ArcTool *arc) {
    ArcTool *unionArc;
    int i;

    work->trainerArc = MakeTrainerGraphicArcHandle(work->heapId);
    {
        BeaconDetailObjResourceFiles files = { CELL_ACTOR_VRAM_BOTH, 0, 3, 24, 25, 26 };

        BeaconDetail_LoadObjResource(work, &work->iconResource, &files, arc);
    }
    {
        BeaconDetailObjResourceFiles files = { CELL_ACTOR_VRAM_MAIN, 10, 1, 0, 49, 65 };

        unionArc = GFL_ArcSystemCreateFileHandle(ARCID_WIFI_UNIONCHAR, work->tailHeapId);
        BeaconDetail_LoadObjResource(work, &work->unionResource, &files, unionArc);
    }
    work->unionPalette.file = GFL_ArcToolReadHeapNew(unionArc, 0, work->heapId);
    NNS_G2dGetUnpackedPaletteData(work->unionPalette.file, &work->unionPalette.data);
    work->unionPalette.raw = work->unionPalette.data->pRawData;
    for (i = 0; i < BEACON_DETAIL_UNION_VIEW_COUNT; i++) {
        work->unionChars[i].file = GFL_ArcToolReadHeapNew(unionArc, i + 49, work->heapId);
        NNS_G2dGetUnpackedCharacterData(work->unionChars[i].file, &work->unionChars[i].data);
    }
    GFL_ArcToolFree(unionArc);
    for (i = 0; i < BEACON_DETAIL_PANEL_COUNT; i++) {
        work->trainerResource[i].chars =
            TrainerGraphic_LoadCellActorChars(work->trainerArc, i + 2, CELL_ACTOR_VRAM_SUB, work->heapId);
        work->trainerResource[i].palette = TrainerGraphic_LoadCellActorPalette(
            work->trainerArc, i + 2, CELL_ACTOR_VRAM_SUB, (i + TRAINER_PALETTE) * 0x20, work->heapId);
        work->trainerResource[i].cellAnims =
            TrainerGraphic_LoadCellActorCellAnims(i + 2, 0, CELL_ACTOR_VRAM_SUB, work->heapId);
    }
}

static void BeaconDetail_FreeObjs(BeaconDetailWork *work) {
    int i;

    for (i = 0; i < BEACON_DETAIL_PANEL_COUNT; i++) {
        BeaconDetail_FreeObjResource(work, &work->trainerResource[i]);
    }
    for (i = 0; i < BEACON_DETAIL_UNION_VIEW_COUNT; i++) {
        GFL_HeapFree(work->unionChars[i].file);
    }
    GFL_HeapFree(work->unionPalette.file);
    BeaconDetail_FreeObjResource(work, &work->unionResource);
    BeaconDetail_FreeObjResource(work, &work->iconResource);
    GFL_ArcToolFree(work->trainerArc);
}

static void BeaconDetail_InitWindow(BeaconDetailWindow *window, u8 bg, u8 palette, u8 x, u8 y, u8 width, u8 height) {
    window->window = BmpWindow_CreateDynamic(bg, x, y, width, height, palette, TRUE);
    window->bitmap = BmpWindow_GetBitmap(window->window);
    PrintWindow_Init(&window->print, window->window);
    GFL_BitmapFill(window->bitmap, 3);
    BmpWindow_TransferNow(window->window);
}

static CellActor *BeaconDetail_AddActor(BeaconDetailWork *work, CellActorUnit *unit, BeaconDetailObjResource *res,
                                        s16 x, s16 y, u8 anim, u8 priority, u8 bgPriority, u16 surface) {
    CellActorSetup setup;

    setup.x = x;
    setup.y = y;
    setup.sequence = anim;
    setup.bgPriority = bgPriority;
    setup.priority = priority;
    return CellActor_Create(unit, res->chars, res->palette, res->cellAnims, &setup, surface, work->heapId);
}

static void BeaconDetail_CreateMapActors(BeaconDetailWork *work) {
    CellActorUnit *unit = BeaconDetailGraphic_GetCellActorUnit(work->graphic);

    work->actors[BEACON_DETAIL_ACTOR_TRAINER] =
        BeaconDetail_AddActor(work, unit, &work->unionResource, 128, 120, 0, 1, 2, CELL_ACTOR_SURFACE_MAIN);
    CellActor_SetPalette(work->actors[BEACON_DETAIL_ACTOR_TRAINER], 0, 1);
    work->actors[BEACON_DETAIL_ACTOR_RECENT] =
        BeaconDetail_AddActor(work, unit, &work->iconResource, 96, 120, 0, 2, 2, CELL_ACTOR_SURFACE_MAIN);
}

static void BeaconDetail_FreeMapActors(BeaconDetailWork *work) {
    int i;

    for (i = 0; i < BEACON_DETAIL_ACTOR_COUNT; i++) {
        CellActor_SetVisible(work->actors[i], FALSE);
        CellActor_Delete(work->actors[i]);
    }
}

static void BeaconDetail_CreateInfoWindow(BeaconDetailWork *work) {
    BeaconDetail_InitWindow(&work->infoWindow, 1, 11, 2, 22, 28, 6);
}

static void BeaconDetail_FreeInfoWindow(BeaconDetailWork *work) {
    BmpWindow_Free(work->infoWindow.window);
}

static void BeaconDetail_CreatePanels(BeaconDetailWork *work) {
    CellActorUnit *unit = BeaconDetailGraphic_GetCellActorUnit(work->graphic);
    int i;
    int j;

    work->easyChatDraw = EasyChatDraw_Create(unit, CELL_ACTOR_VRAM_SUB, work->printQueue, work->font, 10,
                                             BEACON_DETAIL_PANEL_COUNT, work->heapId);
    EasyChatDraw_SetBackColor(work->easyChatDraw, 4);
    EasyChatDraw_SetColor(work->easyChatDraw, PRINT_COLOR(15, 14, 4));
    EasyChatDraw_SetFollowScroll(work->easyChatDraw, TRUE);
    for (i = 0; i < BEACON_DETAIL_PANEL_COUNT; i++) {
        int bg = BGSYS_BG_SUB + i;
        BeaconDetailPanel *panel = &work->panels[i];

        panel->bg = bg;
        panel->recordWindow = BmpWindow_CreateDynamic(bg, 2, 15, 28, 4, i, TRUE);
        for (j = 0; j < 4; j++) {
            BeaconDetail_InitWindow(&panel->windows[j], bg, i, 2, j * 2 + 1, sBeaconDetailWindowWidths[j], 2);
        }
        BeaconDetail_InitWindow(&panel->windows[BEACON_DETAIL_WINDOW_FROM], bg, i, 2, 9, 19, 2);
        BeaconDetail_InitWindow(&panel->windows[BEACON_DETAIL_WINDOW_HOME], bg, i, 3, 11, 28, 4);
        BeaconDetail_InitWindow(&panel->windows[BEACON_DETAIL_WINDOW_COUNTS], bg, i, 4, 19, 27, 4);
        panel->trainerActor =
            BeaconDetail_AddActor(work, unit, &work->trainerResource[i], 220, 44, 0, 1, i, CELL_ACTOR_SURFACE_SUB);
        CellActor_SetObjMode(panel->trainerActor, GX_OAM_MODE_NORMAL);
        CellActor_SetVisible(panel->trainerActor, FALSE);
        panel->rankActor =
            BeaconDetail_AddActor(work, unit, &work->iconResource, 200, 80, 6, 0, i, CELL_ACTOR_SURFACE_SUB);
        CellActor_SetObjMode(panel->rankActor, GX_OAM_MODE_XLU);
        CellActor_SetVisible(panel->rankActor, FALSE);
    }
}

static void BeaconDetail_FreePanels(BeaconDetailWork *work) {
    int i;
    int j;

    for (i = 0; i < BEACON_DETAIL_PANEL_COUNT; i++) {
        BeaconDetailPanel *panel = &work->panels[i];

        CellActor_SetVisible(panel->trainerActor, FALSE);
        CellActor_Delete(panel->trainerActor);
        CellActor_SetVisible(panel->rankActor, FALSE);
        CellActor_Delete(panel->rankActor);
        BmpWindow_Free(panel->windows[BEACON_DETAIL_WINDOW_COUNTS].window);
        for (j = 0; j < 2; j++) {
            BmpWindow_Free(panel->windows[BEACON_DETAIL_WINDOW_FROM + j].window);
        }
        for (j = 0; j < 4; j++) {
            BmpWindow_Free(panel->windows[j].window);
        }
        BmpWindow_Free(panel->recordWindow);
    }
    EasyChatDraw_Delete(work->easyChatDraw);
}

static void BeaconDetail_UpdateEasyChatDraw(BeaconDetailWork *work) {
    EasyChatDraw_Main(work->easyChatDraw);
}

const GameProcFunctions BeaconDetail_ProcFunctions = {
    BeaconDetail_Init,
    BeaconDetail_Main,
    BeaconDetail_Exit,
};
