#include "types.h"
#include "app/medal_box/medal_box_event_medal_info_beacon.h"
#include "constants/arc.h"
#include "constants/text_banks.h"
#include "constants/version.h"
#include "entralink/entralink_intrude_work.h"
#include "entralink/funfest/funfest_event_funfest.h"
#include "entralink/funfest_mission/funfest_mission_data.h"
#include "field/beacon/beacon_event_beacon_detail.h"
#include "field/beacon/beacon_view.h"
#include "field/beacon/beacon_view_common.h"
#include "field/event/event_one_time_gifts.h"
#include "field/event/event_phrase_input.h"
#include "field/map/map.h"
#include "field/menu/menu.h"
#include "field/menu/menu_message_bg.h"
#include "field/pass_power/pass_power.h"
#include "field/pass_power/pass_power_event_pass_power.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nitro/mi.h"
#include "nitro/os.h"
#include "nnsys/g2d.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_system.h"
#include "system/net/net_beacon_status.h"
#include "system/net/net_game_beacon.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_high_link.h"
#include "system/save_data/save_data_save_control.h"
#include "system/save_data/save_data_trainer_data.h"
#include "system/system_funfest_mission.h"
#include "system/system_link_festival.h"
#include "system/ui/ui_app_key_cursor.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_bmp_oam.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_palette_anim.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"

// The beacon view's work: what it takes from the game, its graphics, windows and actors, and the events that leave
// the view for another screen. Named by the ROM's "beacon_view_setup.c"; the functions' names are ours

// What the event waits for before it hands over
enum {
    EVENT_WAIT_BUTTON,
    EVENT_WAIT_TASKS,
    EVENT_WAIT_MENU_BUTTON,
    EVENT_WAIT_MEDAL,
};

typedef struct {
    u32 seq;
    GameSystem *gsys;
    Field *field;
    BeaconViewWork *work;
    GameEvent *next;
    u32 wait;
    u32 param;
} BeaconViewEvent;

// The files of a set of OAM resources: how many of each kind, and the first
typedef struct {
    u16 count;
    u16 fileId;
} BeaconViewResourceFiles;

typedef struct {
    BeaconViewResourceFiles lists[BEACON_VIEW_RESOURCE_KINDS];
} BeaconViewResourceSetup;

typedef struct {
    u8 x;
    u8 y;
    u8 sequence : 5;
    u8 bgPriority : 3;
} BeaconViewActorSetup;

static GameEvent *BeaconView_CreateWaitEvent(BeaconViewWork *work, GameEvent *next, u32 wait, u32 param);
static GameEventReturnCode BeaconView_WaitEvent(GameEvent *event, u32 *state, void *data);
static BOOL BeaconView_WaitButton(BeaconViewWork *work, BeaconViewEvent *event);
static BOOL BeaconView_WaitTasks(BeaconViewWork *work, BeaconViewEvent *event);
static BOOL BeaconView_WaitMenuButton(BeaconViewWork *work, BeaconViewEvent *event);
static BOOL BeaconView_WaitMedal(BeaconViewWork *work, BeaconViewEvent *event);
static void BeaconView_VBlankTask(TCB *tcb, void *data);
static void BeaconView_InitData(BeaconViewWork *work);
static void BeaconView_FreeData(BeaconViewWork *work);
static void BeaconView_InitSystems(BeaconViewWork *work);
static void BeaconView_FreeSystems(BeaconViewWork *work);
static void BeaconView_InitBG(BeaconViewWork *work, ArcTool *arc);
static void BeaconView_FreeBG(BeaconViewWork *work);
static void BeaconView_InitMenu(BeaconViewWork *work);
static void BeaconView_FreeMenu(BeaconViewWork *work);
static void BeaconView_LoadResources(BeaconViewWork *work, ArcTool *arc);
static void BeaconView_FreeResources(BeaconViewWork *work);
static void BeaconView_InitActors(BeaconViewWork *work, ArcTool *arc);
static void BeaconView_FreeActors(BeaconViewWork *work);
static void BeaconView_InitWindow(BeaconViewWork *work, BeaconViewWindowSlot *slot, u8 bg, u8 palette, u8 x, u8 y,
                                  u8 width, u8 height);
static void BeaconView_InitWins(BeaconViewWork *work);
static void BeaconView_FreeWins(BeaconViewWork *work);
static void BeaconView_LoadResource(BeaconViewWork *work, BeaconViewResource *res, const BeaconViewResourceSetup *setup,
                                    ArcTool *arc);
static void BeaconView_FreeResource(BeaconViewWork *work, BeaconViewResource *res);
static CellActor *BeaconView_AddActor(BeaconViewWork *work, u32 chars, u32 palette, u32 cellAnims, s16 x, s16 y,
                                      u8 sequence, u8 bgPriority, u8 priority);
static void BeaconView_AddScreenActors(BeaconViewWork *work);
static void BeaconView_DeleteScreenActors(BeaconViewWork *work);
static void BeaconView_InitPanel(BeaconViewWork *work, u8 id);
static void BeaconView_FreePanel(BeaconViewWork *work, u8 id);

BeaconViewWork *BeaconView_Create(GameSystem *gsys, FieldSubscreen *parent) {
    BeaconViewWork *work = GFL_HeapAllocate(HEAPID_FIELD_MENU, sizeof(BeaconViewWork), TRUE, "beacon_view_setup.c", 91);

    work->gsys = gsys;
    work->gameData = GSYS_GetGameData(gsys);
    work->field = GSYS_GetField(gsys);
    work->displayControl = FieldG2D_GetDisplayControl(work->field);
    work->festival = GSYS_GetLinkFestival(gsys);
    work->missionConfig = GetFunfestMissionCfg(work->festival);
    work->parent = parent;
    work->heapId = HEAPID_FIELD_MENU;
    work->resourceHeapId = HEAPID_FIELD_MAP;
    work->tmpHeapId = HEAPID_FIELD_MENU | HEAPID_TAIL_BIT;
    work->arc = GFL_ArcSystemCreateFileHandle(ARCID_BEACON, work->heapId);
    BeaconView_InitData(work);
    BeaconView_InitSystems(work);
    BeaconView_InitBG(work, work->arc);
    BeaconView_InitMenu(work);
    BeaconView_LoadResources(work, work->arc);
    BeaconView_InitActors(work, work->arc);
    BeaconView_InitWins(work);
    return work;
}

void BeaconView_Free(BeaconViewWork *work) {
    GFL_TCBExManagerFreeTasks(work->tcbManager);
    BeaconView_FreeWins(work);
    BeaconView_FreeActors(work);
    BeaconView_FreeResources(work);
    BeaconView_FreeMenu(work);
    BeaconView_FreeBG(work);
    BeaconView_FreeSystems(work);
    BeaconView_FreeData(work);
    GFL_ArcToolFree(work->arc);
    GFL_HeapFree(work);
}

void BeaconView_RequestEvent(BeaconViewWork *work, u16 request) {
    work->eventRequest = request;
}

void BeaconView_ClearEventRequest(BeaconViewWork *work) {
    work->eventRequest = BEACON_VIEW_EVENT_NONE;
}

GameEvent *BeaconView_CreateEvent(BeaconViewWork *work, BOOL enabled) {
    GameEvent *event;

    if (!enabled) {
        return NULL;
    }
    switch (work->eventRequest) {
    case BEACON_VIEW_EVENT_MENU_COMM:
        Intrude_SetCompleted(work->commSystem);
        // fallthrough
    case BEACON_VIEW_EVENT_MENU:
    case BEACON_VIEW_EVENT_MENU_WIFI:
        BeaconStatus_SetLogTop(work->status, 0);
        GameData_SetCGearPowerRequest(work->gameData, 0);
        event = EventFieldMenuReturn_Create(work->gsys, work->field, 0);
        event = BeaconView_CreateWaitEvent(work, event, EVENT_WAIT_BUTTON, BEACON_VIEW_ACTOR_RETURN);
        break;
    case BEACON_VIEW_EVENT_DETAIL: {
        // The line's place in the log, and the line on the screen
        u32 args = work->selected + work->top;

        args |= work->selected << 16;

        event = GameEvent_CreateOverlayDelegate(work->gsys, OVERLAY_ID(13), (GameEventProvider)EventBeaconDetail_Create,
                                                &args);
        event = BeaconView_CreateWaitEvent(work, event, EVENT_WAIT_TASKS, 0);
        break;
    }
    case BEACON_VIEW_EVENT_MEDAL: {
        // The line's place in the log, and the line on the screen
        u32 args = work->selected + work->top;

        args |= work->selected << 16;

        event = GameEvent_CreateOverlayDelegate(work->gsys, OVERLAY_ID(15),
                                                (GameEventProvider)EventMedalInfoBeacon_Create, &args);
        event = BeaconView_CreateWaitEvent(work, event, EVENT_WAIT_MEDAL, work->selectedPanel);
        break;
    }
    case BEACON_VIEW_EVENT_PASS_POWER: {
        u32 args = 0;

        event = GameEvent_CreateOverlayDelegate(work->gsys, OVERLAY_ID(14), (GameEventProvider)EventPassPower_Create,
                                                &args);
        event = BeaconView_CreateWaitEvent(work, event, EVENT_WAIT_BUTTON, BEACON_VIEW_ACTOR_PASS_POWER);
        break;
    }
    case BEACON_VIEW_EVENT_PASS_POWER_USE: {
        u32 args[2];

        args[0] = work->usePassPower;
        args[1] = FALSE;
        event = GameEvent_CreateOverlayDelegate(work->gsys, OVERLAY_ID(156), EventPassPowerActivate_Create, args);
        event = BeaconView_CreateWaitEvent(work, event, EVENT_WAIT_MENU_BUTTON,
                                           (u32)BeaconViewMenu_GetButton(work->menu, PASS_POWER_MENU_USE));
        work->usePassPower = PASS_POWER_NONE;
        break;
    }
    case BEACON_VIEW_EVENT_PASS_POWER_LIST:
        event = GameEvent_CreateOverlayDelegate(work->gsys, OVERLAY_ID(156),
                                                (GameEventProvider)EventPassPowerList_Create, work->field);
        event = BeaconView_CreateWaitEvent(work, event, EVENT_WAIT_MENU_BUTTON,
                                           (u32)BeaconViewMenu_GetButton(work->menu, PASS_POWER_MENU_LIST));
        break;
    case BEACON_VIEW_EVENT_PASS_POWER_LIST_2:
        event = GameEvent_CreateOverlayDelegate(work->gsys, OVERLAY_ID(156),
                                                (GameEventProvider)EventPassPowerList_Create, work->field);
        event = BeaconView_CreateWaitEvent(work, event, EVENT_WAIT_MENU_BUTTON,
                                           (u32)BeaconViewMenu_GetButton(work->menu, PASS_POWER_MENU_LIST));
        work->unk88 = 0;
        break;
    case BEACON_VIEW_EVENT_GREETING:
        event = EventPhraseInput_Create(work->gsys, work->field, NULL, NAME_ENTRY_PASSERBY_MESSAGE,
                                        (u16 *)BeaconStatus_GetGreetingChanged(work->status));
        event = BeaconView_CreateWaitEvent(work, event, EVENT_WAIT_BUTTON, BEACON_VIEW_ACTOR_GREETING);
        break;
    case BEACON_VIEW_EVENT_MISSION_START: {
        FunfestMissionEventArgs args;

        MI_CpuFill8(&args, 0, sizeof(args));
        args.config = work->mission;
        args.joined = TRUE;
        event = GameEvent_CreateOverlayDelegate(work->gsys, OVERLAY_FUNFEST_MISSION, EventFunfestMissionStart_Create,
                                                &args);
        event = BeaconView_CreateWaitEvent(work, event, EVENT_WAIT_MENU_BUTTON,
                                           (u32)BeaconViewMenu_GetButton(work->menu, BEACON_VIEW_MISSION_JOIN));
        ClearFunfestMissionCfg(&work->mission);
        break;
    }
    case BEACON_VIEW_EVENT_MISSION_MESSAGE: {
        FunfestMissionEventArgs args;

        MI_CpuFill8(&args, 0, sizeof(args));
        args.config = work->mission;
        args.joined = TRUE;
        args.messageType = work->missionRefusal;
        event = GameEvent_CreateOverlayDelegate(work->gsys, OVERLAY_FUNFEST_MISSION, EventFunfestMissionMessage_Create,
                                                &args);
        event = BeaconView_CreateWaitEvent(work, event, EVENT_WAIT_MENU_BUTTON,
                                           (u32)BeaconViewMenu_GetButton(work->menu, work->missionButton));
        ClearFunfestMissionCfg(&work->mission);
        break;
    }
    case BEACON_VIEW_EVENT_MISSION_INFO:
        event = GameEvent_CreateOverlayDelegate(work->gsys, OVERLAY_FUNFEST_MISSION, EventFunfestMissionInfo_Create,
                                                &work->mission);
        event = BeaconView_CreateWaitEvent(work, event, EVENT_WAIT_MENU_BUTTON,
                                           (u32)BeaconViewMenu_GetButton(work->menu, BEACON_VIEW_MISSION_CHECK));
        break;
    case BEACON_VIEW_EVENT_NONE:
    default:
        return NULL;
    }
    BeaconView_ClearEventRequest(work);
    return event;
}

static GameEvent *BeaconView_CreateWaitEvent(BeaconViewWork *work, GameEvent *next, u32 wait, u32 param) {
    GameEvent *event = GameEvent_Create(work->gsys, NULL, BeaconView_WaitEvent, sizeof(BeaconViewEvent));
    BeaconViewEvent *data = GameEvent_GetData(event);

    data->work = work;
    data->gsys = work->gsys;
    data->field = work->field;
    data->next = next;
    data->wait = wait;
    data->param = param;
    work->eventRunning = TRUE;
    return event;
}

static GameEventReturnCode BeaconView_WaitEvent(GameEvent *event, u32 *state, void *data) {
    BeaconViewEvent *wait = data;
    BeaconViewWork *work = wait->work;
    BOOL done = FALSE;

    switch (wait->wait) {
    case EVENT_WAIT_BUTTON:
        done = BeaconView_WaitButton(work, wait);
        break;
    case EVENT_WAIT_TASKS:
        done = BeaconView_WaitTasks(work, wait);
        break;
    case EVENT_WAIT_MENU_BUTTON:
        done = BeaconView_WaitMenuButton(work, wait);
        break;
    case EVENT_WAIT_MEDAL:
        done = BeaconView_WaitMedal(work, wait);
        break;
    }
    if (done) {
        work->eventRunning = FALSE;
        GameEvent_Replace(event, wait->next);
    }
    return GAMEEVENT_CONTINUE;
}

enum {
    STEP_START_BUTTON_ANIM,
    STEP_WAIT_BUTTON_ANIM,
};

static BOOL BeaconView_WaitButton(BeaconViewWork *work, BeaconViewEvent *event) {
    switch (event->seq) {
    case STEP_START_BUTTON_ANIM:
        BeaconView_SetButtonAnim(work, event->param, BEACON_VIEW_BUTTON_TOUCHED);
        event->seq++;
        return FALSE;
    case STEP_WAIT_BUTTON_ANIM:
        if (BeaconView_IsButtonAnimating(work, event->param)) {
            return FALSE;
        }
        break;
    }
    return TRUE;
}

static BOOL BeaconView_WaitTasks(BeaconViewWork *work, BeaconViewEvent *event) {
    GFL_TCBExManagerUpdate(work->tcbManager);
    if (work->pending == 0) {
        return TRUE;
    }
    return FALSE;
}

enum {
    STEP_START_FLASH,
    STEP_WAIT_FLASH,
};

static BOOL BeaconView_WaitMenuButton(BeaconViewWork *work, BeaconViewEvent *event) {
    AppTaskMenuWindow *win = (AppTaskMenuWindow *)event->param;

    switch (event->seq) {
    case STEP_START_FLASH:
        AppTaskMenuWindow_SetFlashing(win, TRUE);
        event->seq++;
        break;
    case STEP_WAIT_FLASH:
        AppTaskMenuWindow_Update(win);
        if (AppTaskMenuWindow_IsFlashFinished(win)) {
            AppTaskMenuWindow_ResetFlash(win);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

enum {
    STEP_START_MEDAL_ANIM,
    STEP_WAIT_MEDAL_ANIM,
};

static BOOL BeaconView_WaitMedal(BeaconViewWork *work, BeaconViewEvent *event) {
    switch (event->seq) {
    case STEP_START_MEDAL_ANIM:
        BeaconView_SetActorAnim(work->panels[event->param].medal, 23);
        event->seq++;
        return FALSE;
    case STEP_WAIT_MEDAL_ANIM:
        if (CellActor_IsAnimActive(work->panels[event->param].medal)) {
            return FALSE;
        }
        break;
    }
    return TRUE;
}

static void BeaconView_VBlankTask(TCB *tcb, void *data) {
    BeaconViewWork *work = data;

    if (work->paletteFade != NULL) {
        PaletteFade_Transfer(work->paletteFade);
    }
}

static void BeaconView_InitData(BeaconViewWork *work) {
    SaveControl *save;
    PlayerInfo *info;

    work->status = GameData_GetBeaconStatus(work->gameData);
    work->log = BeaconStatus_GetInfoTable(work->status);
    work->logCount = GameBeaconInfoTable_GetCount(work->log);
    work->top = BeaconStatus_GetLogTop(work->status);
    if (work->logCount < BEACON_VIEW_LINE_MAX) {
        work->viewCount = work->logCount;
    } else {
        work->viewCount = BEACON_VIEW_LINE_MAX;
    }
    work->usePassPower = PASS_POWER_NONE;
    save = GameData_GetSaveControl(work->gameData);
    work->passPower = HighLinkSave_GetPassPower(getHighLinkBlockAddress(save), 0);
    work->commSystem = GSYS_GetGameCommSystem(work->gsys);
    work->wifiList = GameData_GetWifiList(work->gameData);
    work->bag = GameData_GetBag(work->gameData);
    work->trainerCard = getTrainerCardData_wrapper(save);
    work->passerbyCount = TrainerCard_GetPasserbyCount(work->trainerCard);
    info = SaveControl_GetPlayerInfo(save);
    work->trainerId = (u16)getIDAsUInt(info);
    work->gender = getTrainerGender(info);
    work->unionView = PlayerInfo_GetUnionView(info);
    work->version = GAME_VERSION;
    work->newTable = GameBeaconInfoTable_Alloc(work->heapId);
    work->beacon = GameBeacon_Alloc(work->heapId);
    work->countBeacon = GameBeacon_Alloc(work->heapId);
    work->newBeacon = GameBeacon_Alloc(work->heapId);
    work->passPowerData = PassPowerData_Create(work->heapId);
    work->funfestText = getTextFileForFunfestMissions(work->heapId);
    BeaconView_CountOthers(work, &work->otherGenderCount, &work->otherVersionCount);
}

static void BeaconView_FreeData(BeaconViewWork *work) {
    GameBeaconInfoTable_MarkAllNew(work->newTable);
    FestivalText_Free(work->funfestText);
    PassPowerData_Free(work->passPowerData);
    GFL_HeapFree(work->newBeacon);
    GFL_HeapFree(work->countBeacon);
    GFL_HeapFree(work->beacon);
    GFL_HeapFree(work->newTable);
}

static void BeaconView_InitSystems(BeaconViewWork *work) {
    work->tcbManager = GFL_TCBExManagerCreate(work->heapId, work->heapId, 16, 0x80);
    work->vblankTask = GFL_VBlankTCBAdd(BeaconView_VBlankTask, work, 0);
    work->paletteFade = PaletteFade_Create(work->heapId);
    PaletteFade_AllocBuffer(work->paletteFade, 1, 0x1c0, work->heapId);
    PaletteFade_AllocBuffer(work->paletteFade, 3, 0x200, work->heapId);
    work->printQueue = PrintQueue_CreateDefault(work->heapId);
    PrintQueue_SetQueueAlways(work->printQueue, TRUE);
    PrintQueue_SetTimeLimit(work->printQueue, 500);
    work->font = MessageBGPrinter_GetFont(Field_GetMessageBGSystem(work->field));
    GFL_TextRndResetColorIndexLUT();
    work->wordSet = GFL_WordSetSystemCreate(8, 64, work->heapId);
    work->messageData = GFL_MessageSystemLoadData(TRUE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_GAME_BEACON, work->heapId);
    work->stringTemplate = GFL_StringBufCreate(217, work->heapId);
    work->stringExpand = GFL_StringBufCreate(217, work->heapId);
    work->stringMessage = GFL_StringBufCreate(217, work->heapId);
}

static void BeaconView_FreeSystems(BeaconViewWork *work) {
    GFL_StringBufFree(work->stringMessage);
    GFL_StringBufFree(work->stringExpand);
    GFL_StringBufFree(work->stringTemplate);
    GFL_MessageDataFree(work->messageData);
    GFL_WordSetSystemFree(work->wordSet);
    PrintQueue_Clear(work->printQueue);
    PrintQueue_Free(work->printQueue);
    GFL_TextRndResetColorIndexLUT();
    PaletteFade_FreeBuffer(work->paletteFade, 3);
    PaletteFade_FreeBuffer(work->paletteFade, 1);
    PaletteFade_Free(work->paletteFade);
    work->paletteFade = NULL;
    GFL_TCBRemove(work->vblankTask);
    GFL_TCBExManagerFree(work->tcbManager);
}

static void BeaconView_InitBG(BeaconViewWork *work, ArcTool *arc) {
    static const BGSetup sBeaconViewBGSetups[] = {
        { 0, 0, 0x800, 0, 1, 0, 15, 0, 0x6000, 0, 0, 0, 0 },
        { 0, 0, 0x800, 0, 1, 0, 14, 0, 0x6000, 0, 1, 0, 0 },
        { 0, 0, 0x800, 0, 1, 0, 13, 0, 0x6000, 0, 2, 0, 0 },
        { 0, 0, 0x800, 0, 1, 0, 12, 0, 0x6000, 0, 3, 0, 0 },
    };

    GFL_BGSystemCreateBG(4, &sBeaconViewBGSetups[0], BGMODE_TEXT);
    GFL_BGSystemCreateBG(5, &sBeaconViewBGSetups[1], BGMODE_TEXT);
    GFL_BGSystemCreateBG(6, &sBeaconViewBGSetups[2], BGMODE_TEXT);
    GFL_BGSystemCreateBG(7, &sBeaconViewBGSetups[3], BGMODE_TEXT);
    MI_CpuClear32((void *)HW_DB_BG_VRAM, 0x20000);
    GXS_SetVisibleWnd(0);
    G2S_BlendNone();
    PaletteFade_LoadArcNCLR(work->paletteFade, arc, 19, work->tmpHeapId, 1, 0x1a0, 0);
    PaletteFade_LoadNCLR(work->paletteFade, ARCID_FONT, 5, work->tmpHeapId, 1, 0x20, 0xd0);
    GFL_BGSystemLoadArcNCGRStatic(arc, 20, 7, 0, 0, TRUE, work->tmpHeapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 21, 5, 0, 0x800, TRUE, work->tmpHeapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 22, 6, 0, 0x800, TRUE, work->tmpHeapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 23, 7, 0, 0x800, TRUE, work->tmpHeapId);
    G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, 4, 0x1e, 13, 3);
    GFL_BGSystemSetBGEnabled(4, TRUE);
    GFL_BGSystemSetBGEnabled(5, TRUE);
    GFL_BGSystemSetBGEnabled(6, TRUE);
    GFL_BGSystemSetBGEnabled(7, TRUE);
}

static void BeaconView_FreeBG(BeaconViewWork *work) {
    GFL_BGSystemSetBGEnabled(4, FALSE);
    GFL_BGSystemSetBGEnabled(5, FALSE);
    GFL_BGSystemSetBGEnabled(6, FALSE);
    GFL_BGSystemSetBGEnabled(7, FALSE);
    G2S_BlendNone();
    GFL_BGSystemReleaseBG(4);
    GFL_BGSystemReleaseBG(5);
    GFL_BGSystemReleaseBG(6);
    GFL_BGSystemReleaseBG(7);
}

static void BeaconView_InitMenu(BeaconViewWork *work) {
    work->keyCursor = KeyCursor_Create(9, FALSE, TRUE, work->heapId);
    work->menu = BeaconViewMenu_Create(4, 14, work->font, work->printQueue, work->heapId);
}

static void BeaconView_FreeMenu(BeaconViewWork *work) {
    BeaconViewMenu_Free(work->menu);
    KeyCursor_Free(work->keyCursor);
}

static void BeaconView_LoadResources(BeaconViewWork *work, ArcTool *arc) {
    int i;
    ArcTool *trainerArc = GFL_ArcSystemCreateFileHandle(ARCID_WIFI_UNIONCHAR, work->tmpHeapId);

    {
        BeaconViewResourceSetup setup = { { { 1, 0 }, { 1, 1 }, { 1, 2 } } };

        BeaconView_LoadResource(work, &work->res[BEACON_VIEW_RESOURCE_COMMON], &setup, arc);
    }
    {
        BeaconViewResourceSetup setup = { { { 0, 0 }, { 5, 7 }, { 1, 5 } } };

        BeaconView_LoadResource(work, &work->res[BEACON_VIEW_RESOURCE_ICON], &setup, arc);
    }
    {
        BeaconViewResourceSetup setup = { { { 0, 0 }, { 5, 49 }, { 1, 65 } } };

        BeaconView_LoadResource(work, &work->res[BEACON_VIEW_RESOURCE_TRAINER], &setup, trainerArc);
    }
    PaletteFade_LoadArcNCLR(work->paletteFade, arc, 0, work->tmpHeapId, 3, 0x1c0, 0);
    PaletteFade_LoadNCLR(work->paletteFade, 0, 1, work->tmpHeapId, 3, 0x20, 0xe0);
    work->commonPalette.file = GFL_ArcToolReadHeapNew(arc, 4, work->heapId);
    NNS_G2dGetUnpackedPaletteData(work->commonPalette.file, &work->commonPalette.data);
    work->commonPalette.colors = work->commonPalette.data->pRawData;
    work->trainerPalette.file = GFL_ArcToolReadHeapNew(trainerArc, 0, work->heapId);
    NNS_G2dGetUnpackedPaletteData(work->trainerPalette.file, &work->trainerPalette.data);
    work->trainerPalette.colors = work->trainerPalette.data->pRawData;
    for (i = 0; i < BEACON_VIEW_TRAINER_CHARS; i++) {
        work->trainerChars[i].file = GFL_ArcToolReadHeapNew(trainerArc, i + 49, work->heapId);
        NNS_G2dGetUnpackedCharacterData(work->trainerChars[i].file, &work->trainerChars[i].data);
    }
    for (i = 0; i < BEACON_VIEW_ICON_CHARS; i++) {
        work->iconChars[i].file = GFL_ArcToolReadHeapNew(arc, i + 7, work->heapId);
        NNS_G2dGetUnpackedCharacterData(work->iconChars[i].file, &work->iconChars[i].data);
    }
    DC_FlushAll();
    GFL_ArcToolFree(trainerArc);
}

static void BeaconView_FreeResources(BeaconViewWork *work) {
    int i;

    for (i = 0; i < BEACON_VIEW_ICON_CHARS; i++) {
        GFL_HeapFree(work->iconChars[i].file);
    }
    for (i = 0; i < BEACON_VIEW_TRAINER_CHARS; i++) {
        GFL_HeapFree(work->trainerChars[i].file);
    }
    GFL_HeapFree(work->commonPalette.file);
    GFL_HeapFree(work->trainerPalette.file);
    BeaconView_FreeResource(work, &work->res[BEACON_VIEW_RESOURCE_TRAINER]);
    BeaconView_FreeResource(work, &work->res[BEACON_VIEW_RESOURCE_ICON]);
    BeaconView_FreeResource(work, &work->res[BEACON_VIEW_RESOURCE_COMMON]);
}

static void BeaconView_InitActors(BeaconViewWork *work, ArcTool *arc) {
    int i;

    work->cellUnit = CellActorUnit_Create(64, 0, work->resourceHeapId);
    {
        CellActorSurfaceSetup surface = { 0, 0, 256, 192, 1, 2 };

        work->renderer = CellActorRenderer_Create(&surface, 1, work->heapId);
    }
    CellActorUnit_SetRenderer(work->cellUnit, work->renderer);
    work->bmpOam = BmpOam_Init(work->heapId, work->cellUnit);
    BeaconView_AddScreenActors(work);
    for (i = 0; i < BEACON_VIEW_PANEL_MAX; i++) {
        BeaconView_InitPanel(work, i);
    }
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void BeaconView_FreeActors(BeaconViewWork *work) {
    int i;

    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, FALSE);
    for (i = 0; i < BEACON_VIEW_PANEL_MAX; i++) {
        BeaconView_FreePanel(work, i);
    }
    BeaconView_DeleteScreenActors(work);
    BmpOam_Exit(work->bmpOam);
    CellActorRenderer_Delete(work->renderer);
    CellActorUnit_Delete(work->cellUnit);
}

static void BeaconView_InitWindow(BeaconViewWork *work, BeaconViewWindowSlot *slot, u8 bg, u8 palette, u8 x, u8 y,
                                  u8 width, u8 height) {
    BmpWindow *window;

    slot->win.font = work->font;
    slot->win.queue = work->printQueue;
    slot->win.tcbManager = work->tcbManager;
    slot->win.window = BmpWindow_CreateDynamic(bg, x, y, width, height, palette, TRUE);
    slot->win.bitmap = BmpWindow_GetBitmap(slot->win.window);
    PrintWindow_Init(&slot->win.printWindow, slot->win.window);
    window = slot->win.window;
    BmpWindow_FlushChar(window);
    BmpWindow_FlushMap(window);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(window));
}

static void BeaconView_InitWins(BeaconViewWork *work) {
    BmpOamActorSetup setup;

    BeaconView_InitWindow(work, &work->wins[BEACON_VIEW_WINDOW_MESSAGE], 6, 1, 2, 22, 28, 6);
    BeaconView_InitWindow(work, &work->wins[BEACON_VIEW_WIN_TOTAL], 4, 13, 1, 21, 15, 3);
    setup.bitmap = GFL_BitmapCreate(6, 2, 0x20, work->heapId);
    setup.x = 8;
    setup.y = 152;
    setup.palette = work->res[BEACON_VIEW_RESOURCE_COMMON].lists[BEACON_VIEW_RESOURCE_PALETTE].ids[0];
    setup.paletteOffset = 3;
    setup.priority = 0;
    setup.bgPriority = 3;
    setup.surface = 0;
    setup.vramType = CELL_ACTOR_VRAM_SUB;
    BeaconViewOam_Init(&work->countOam, &setup, work->bmpOam, work->printQueue, work->font, work->tcbManager);
}

static void BeaconView_FreeWins(BeaconViewWork *work) {
    int i;

    BeaconViewOam_Free(&work->countOam);
    for (i = 0; i < BEACON_VIEW_WIN_COUNT; i++) {
        if (work->wins[i].win.window != NULL) {
            BmpWindow_Free(work->wins[i].win.window);
        }
    }
}

static void BeaconView_LoadResource(BeaconViewWork *work, BeaconViewResource *res, const BeaconViewResourceSetup *setup,
                                    ArcTool *arc) {
    int i;

    MI_CpuFill8(res, 0, sizeof(BeaconViewResource));
    for (i = 0; i < BEACON_VIEW_RESOURCE_KINDS; i++) {
        res->lists[i].count = setup->lists[i].count;
        if (res->lists[i].count != 0) {
            res->lists[i].ids = GFL_HeapAllocate(work->resourceHeapId, res->lists[i].count * sizeof(u32), TRUE,
                                                 "beacon_view_setup.c", 938);
        }
    }
    for (i = 0; i < res->lists[BEACON_VIEW_RESOURCE_PALETTE].count; i++) {
        res->lists[BEACON_VIEW_RESOURCE_PALETTE].ids[i] = CellActorSystem_LoadPltt(
            arc, setup->lists[BEACON_VIEW_RESOURCE_PALETTE].fileId + i, CELL_ACTOR_VRAM_SUB, 0, work->resourceHeapId);
    }
    for (i = 0; i < res->lists[BEACON_VIEW_RESOURCE_CHARS].count; i++) {
        res->lists[BEACON_VIEW_RESOURCE_CHARS].ids[i] = CellActorSystem_LoadChars(
            arc, setup->lists[BEACON_VIEW_RESOURCE_CHARS].fileId + i, FALSE, CELL_ACTOR_VRAM_SUB, work->resourceHeapId);
    }
    for (i = 0; i < res->lists[BEACON_VIEW_RESOURCE_CELLS].count; i++) {
        res->lists[BEACON_VIEW_RESOURCE_CELLS].ids[i] = CellActorSystem_LoadCellAnims(
            arc, setup->lists[BEACON_VIEW_RESOURCE_CELLS].fileId + i * 2,
            setup->lists[BEACON_VIEW_RESOURCE_CELLS].fileId + 1 + i * 2, work->resourceHeapId);
    }
}

static void BeaconView_FreeResource(BeaconViewWork *work, BeaconViewResource *res) {
    int i;

    for (i = 0; i < res->lists[BEACON_VIEW_RESOURCE_CELLS].count; i++) {
        CellActorSystem_FreeCellAnims(res->lists[BEACON_VIEW_RESOURCE_CELLS].ids[i]);
    }
    for (i = 0; i < res->lists[BEACON_VIEW_RESOURCE_CHARS].count; i++) {
        CellActorSystem_FreeChars(res->lists[BEACON_VIEW_RESOURCE_CHARS].ids[i]);
    }
    for (i = 0; i < res->lists[BEACON_VIEW_RESOURCE_PALETTE].count; i++) {
        CellActorSystem_FreePltt(res->lists[BEACON_VIEW_RESOURCE_PALETTE].ids[i]);
    }
    for (i = 0; i < BEACON_VIEW_RESOURCE_KINDS; i++) {
        if (res->lists[i].ids != NULL) {
            GFL_HeapFree(res->lists[i].ids);
        }
    }
}

static CellActor *BeaconView_AddActor(BeaconViewWork *work, u32 chars, u32 palette, u32 cellAnims, s16 x, s16 y,
                                      u8 sequence, u8 bgPriority, u8 priority) {
    CellActorSetup setup;
    CellActor *actor;

    setup.x = x;
    setup.y = y;
    setup.sequence = sequence;
    setup.bgPriority = bgPriority;
    setup.priority = priority;
    actor = CellActor_Create(work->cellUnit, chars, palette, cellAnims, &setup, 0, work->resourceHeapId);
    CellActor_SetAutoAnim(actor, FALSE);
    CellActor_SetDrawAnim(actor, FALSE);
    return actor;
}

static void BeaconView_AddScreenActors(BeaconViewWork *work) {
    static const BeaconViewActorSetup sBeaconViewActorSetups[BEACON_VIEW_ACTOR_COUNT] = {
        { 132, 172, 1, 1 },  { 164, 172, 4, 1 }, { 196, 172, 7, 1 }, { 228, 172, 10, 1 }, { 232, 24, 16, 3 },
        { 232, 144, 20, 3 }, { 232, 44, 21, 3 }, { 232, 44, 27, 3 }, { 0, 152, 26, 3 },
    };
    int i;

    for (i = 0; i < BEACON_VIEW_ACTOR_COUNT; i++) {
        work->actors[i] =
            BeaconView_AddActor(work, work->res[BEACON_VIEW_RESOURCE_COMMON].lists[BEACON_VIEW_RESOURCE_CHARS].ids[0],
                                work->res[BEACON_VIEW_RESOURCE_COMMON].lists[BEACON_VIEW_RESOURCE_PALETTE].ids[0],
                                work->res[BEACON_VIEW_RESOURCE_COMMON].lists[BEACON_VIEW_RESOURCE_CELLS].ids[0],
                                sBeaconViewActorSetups[i].x, sBeaconViewActorSetups[i].y,
                                sBeaconViewActorSetups[i].sequence, sBeaconViewActorSetups[i].bgPriority, 2);
        CellActor_SetVisible(work->actors[i], TRUE);
        CellActor_SetAutoAnim(work->actors[i], i < BEACON_VIEW_ACTOR_UP ? TRUE : FALSE);
    }
}

static void BeaconView_DeleteScreenActors(BeaconViewWork *work) {
    int i;

    for (i = 0; i < BEACON_VIEW_ACTOR_COUNT; i++) {
        CellActor_SetVisible(work->actors[i], FALSE);
        CellActor_Delete(work->actors[i]);
    }
}

static void BeaconView_InitPanel(BeaconViewWork *work, u8 id) {
    int i;
    BeaconViewPanel *panel = &work->panels[id];
    BmpOamActorSetup setup;

    MI_CpuFill8(panel, 0, sizeof(BeaconViewPanel));
    panel->id = id;
    panel->dataIndex = BEACON_VIEW_PANEL_UNASSIGNED;
    panel->line = 0;
    panel->queue = work->printQueue;
    panel->x = 8;
    panel->y = -40 * -id;
    panel->base =
        BeaconView_AddActor(work, work->res[BEACON_VIEW_RESOURCE_COMMON].lists[BEACON_VIEW_RESOURCE_CHARS].ids[0],
                            work->res[BEACON_VIEW_RESOURCE_COMMON].lists[BEACON_VIEW_RESOURCE_PALETTE].ids[0],
                            work->res[BEACON_VIEW_RESOURCE_COMMON].lists[BEACON_VIEW_RESOURCE_CELLS].ids[0], panel->x,
                            panel->y, 0, 3, id + 31);
    CellActor_SetPalette(panel->base, id, 0);
    panel->trainer =
        BeaconView_AddActor(work, work->res[BEACON_VIEW_RESOURCE_TRAINER].lists[BEACON_VIEW_RESOURCE_CHARS].ids[id],
                            work->res[BEACON_VIEW_RESOURCE_COMMON].lists[BEACON_VIEW_RESOURCE_PALETTE].ids[0],
                            work->res[BEACON_VIEW_RESOURCE_TRAINER].lists[BEACON_VIEW_RESOURCE_CELLS].ids[0],
                            panel->x + 24, panel->y + 24, 0, 3, id + 21);
    CellActor_SetPalette(panel->trainer, (u8)(id + 9), 1);
    panel->icon =
        BeaconView_AddActor(work, work->res[BEACON_VIEW_RESOURCE_ICON].lists[BEACON_VIEW_RESOURCE_CHARS].ids[id],
                            work->res[BEACON_VIEW_RESOURCE_COMMON].lists[BEACON_VIEW_RESOURCE_PALETTE].ids[0],
                            work->res[BEACON_VIEW_RESOURCE_ICON].lists[BEACON_VIEW_RESOURCE_CELLS].ids[0],
                            panel->x + 52, panel->y + 24, 0, 3, id + 16);
    panel->medal =
        BeaconView_AddActor(work, work->res[BEACON_VIEW_RESOURCE_COMMON].lists[BEACON_VIEW_RESOURCE_CHARS].ids[0],
                            work->res[BEACON_VIEW_RESOURCE_COMMON].lists[BEACON_VIEW_RESOURCE_PALETTE].ids[0],
                            work->res[BEACON_VIEW_RESOURCE_COMMON].lists[BEACON_VIEW_RESOURCE_CELLS].ids[0],
                            panel->x + 188, panel->y + 12, 22, 3, id + 11);
    CellActor_SetAutoAnim(panel->medal, TRUE);
    for (i = 0; i < BEACON_VIEW_PANEL_DIGITS; i++) {
        panel->digits[i] =
            BeaconView_AddActor(work, work->res[BEACON_VIEW_RESOURCE_COMMON].lists[BEACON_VIEW_RESOURCE_CHARS].ids[0],
                                work->res[BEACON_VIEW_RESOURCE_COMMON].lists[BEACON_VIEW_RESOURCE_PALETTE].ids[0],
                                work->res[BEACON_VIEW_RESOURCE_COMMON].lists[BEACON_VIEW_RESOURCE_CELLS].ids[0],
                                panel->x + 200 - i * 8, panel->y + 28, 25, 3, id + 6);
        CellActor_SetPalette(panel->digits[i], id, 0);
        CellActor_SetVisible(panel->digits[i], FALSE);
    }
    setup.bitmap = GFL_BitmapCreate(12, 2, 0x20, work->heapId);
    setup.x = panel->x + 72;
    setup.y = panel->y + 16;
    setup.palette = work->res[BEACON_VIEW_RESOURCE_COMMON].lists[BEACON_VIEW_RESOURCE_PALETTE].ids[0];
    setup.paletteOffset = 3;
    setup.priority = 1;
    setup.bgPriority = 3;
    setup.surface = 0;
    setup.vramType = CELL_ACTOR_VRAM_SUB;
    BeaconViewOam_Init(&panel->oam, &setup, work->bmpOam, work->printQueue, work->font, work->tcbManager);
    panel->greeting = GFL_StringBufCreate(11, work->heapId);
    panel->name = GFL_StringBufCreate(8, work->heapId);
    GFL_BitmapFill(panel->oam.bitmap, 0);
    BmpOam_ActorBmpTrans(panel->oam.actor);
    BmpOam_ActorSetDrawEnable(panel->oam.actor, FALSE);
    CellActor_SetVisible(panel->base, FALSE);
    CellActor_SetVisible(panel->trainer, FALSE);
    CellActor_SetVisible(panel->icon, FALSE);
    CellActor_SetVisible(panel->medal, FALSE);
}

static void BeaconView_FreePanel(BeaconViewWork *work, u8 id) {
    int i;
    BeaconViewPanel *panel = &work->panels[id];

    GFL_StringBufFree(panel->name);
    GFL_StringBufFree(panel->greeting);
    BeaconViewOam_Free(&panel->oam);
    for (i = 0; i < BEACON_VIEW_PANEL_DIGITS; i++) {
        CellActor_SetVisible(panel->digits[i], FALSE);
        CellActor_Delete(panel->digits[i]);
    }
    CellActor_SetVisible(panel->medal, FALSE);
    CellActor_Delete(panel->medal);
    CellActor_SetVisible(panel->icon, FALSE);
    CellActor_Delete(panel->icon);
    CellActor_SetVisible(panel->trainer, FALSE);
    CellActor_Delete(panel->trainer);
    CellActor_SetVisible(panel->base, FALSE);
    CellActor_Delete(panel->base);
    MI_CpuFill8(panel, 0, sizeof(BeaconViewPanel));
}
