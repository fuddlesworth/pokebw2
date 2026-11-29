// The ROM names this file fmission_view_setup.c.
#include "types.h"
#include "constants/arc.h"
#include "constants/text_banks.h"
#include "constants/version.h"
#include "entralink/entralink_intrude_work.h"
#include "entralink/funfest/funfest_event_festival.h"
#include "entralink/funfest/funfest_event_funfest.h"
#include "entralink/funfest_mission/funfest_mission_data.h"
#include "entralink/funfest_mission/funfest_mission_log_accessor_view.h"
#include "entralink/funfest_mission/funfest_mission_view.h"
#include "entralink/funfest_mission/funfest_mission_view_local.h"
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
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_high_link.h"
#include "system/save_data/save_data_save_control.h"
#include "system/save_data/save_data_trainer_data.h"
#include "system/system_link_festival.h"
#include "system/ui/ui_app_key_cursor.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_bmp_oam.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_palette_anim.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"

// Sets the Funfest mission's view up and frees it, and makes the events of the screens its buttons open, named after
// the ROM's "fmission_view_setup.c". The names are ours

#define OVERLAY_EVENT_FESTIVAL OVERLAY_ID(21)
#define OVERLAY_EVENT_PASS_POWER OVERLAY_ID(14)

// What the view's event does before it hands over to the screen's event
enum {
    // Shows a button pressed, and waits for its animation
    CALL_BUTTON,
    // Waits for the view's tasks
    CALL_TASKS,
    // Flashes a button of the menu
    CALL_MENU_BUTTON,
};

typedef struct {
    int seq;
    GameSystem *gsys;
    Field *field;
    FunfestMissionView *view;
    GameEvent *next;
    int type;
    // A FMISSION_VIEW_BUTTON_ for CALL_BUTTON, an AppTaskMenuWindow for CALL_MENU_BUTTON
    u32 param;
} FunfestMissionViewCallEvent;

// How many resources of a kind there are, and the first one's file
typedef struct {
    u16 count;
    u16 fileId;
} FunfestMissionViewResourceSetup;

typedef struct {
    u8 x;
    u8 y;
} FunfestMissionViewButtonPosition;

static GameEvent *FunfestMissionViewSetup_CreateCallEvent(FunfestMissionView *view, GameEvent *next, int type,
                                                          u32 param);
static GameEventReturnCode FunfestMissionViewSetup_CallEvent(GameEvent *event, u32 *state, void *data);
static BOOL FunfestMissionViewSetup_CallButton(FunfestMissionView *view, FunfestMissionViewCallEvent *call);
static BOOL FunfestMissionViewSetup_CallTasks(FunfestMissionView *view, FunfestMissionViewCallEvent *call);
static BOOL FunfestMissionViewSetup_CallMenuButton(FunfestMissionView *view, FunfestMissionViewCallEvent *call);
static void FunfestMissionViewSetup_VBlank(TCB *tcb, void *data);
static void FunfestMissionViewSetup_InitData(FunfestMissionView *view);
static void FunfestMissionViewSetup_FreeData(FunfestMissionView *view);
static void FunfestMissionViewSetup_InitSystems(FunfestMissionView *view);
static void FunfestMissionViewSetup_FreeSystems(FunfestMissionView *view);
static void FunfestMissionViewSetup_InitBG(FunfestMissionView *view, ArcTool *arc);
static void FunfestMissionViewSetup_FreeBG(FunfestMissionView *view);
static void FunfestMissionViewSetup_InitMenu(FunfestMissionView *view);
static void FunfestMissionViewSetup_FreeMenu(FunfestMissionView *view);
static void FunfestMissionViewSetup_LoadResources(FunfestMissionView *view, ArcTool *arc);
static void FunfestMissionViewSetup_FreeResources(FunfestMissionView *view);
static void FunfestMissionViewSetup_InitActors(FunfestMissionView *view, ArcTool *arc);
static void FunfestMissionViewSetup_FreeActors(FunfestMissionView *view);
static void FunfestMissionViewSetup_InitWindow(FunfestMissionView *view, BeaconViewWindow *win, u8 bg, u8 palette, u8 x,
                                               u8 y, u8 width, u8 height);
static void FunfestMissionViewSetup_InitWins(FunfestMissionView *view);
static void FunfestMissionViewSetup_FreeWins(FunfestMissionView *view);
static void FunfestMissionViewSetup_LoadResource(FunfestMissionView *view, FunfestMissionViewResource *res,
                                                 const FunfestMissionViewResourceSetup *setup, ArcTool *arc,
                                                 BOOL compressed);
static void FunfestMissionViewSetup_FreeResource(FunfestMissionView *view, FunfestMissionViewResource *res);
static CellActor *FunfestMissionViewSetup_AddActor(FunfestMissionView *view, u32 chars, u32 palette, u32 cellAnims,
                                                   s16 x, s16 y, u8 sequence, u8 bgPriority, u8 priority);
static void FunfestMissionViewSetup_InitButtons(FunfestMissionView *view);
static void FunfestMissionViewSetup_FreeButtons(FunfestMissionView *view);
static void FunfestMissionViewSetup_InitLine(FunfestMissionView *view, BeaconViewOam *line, u8 width, u8 height, s16 x,
                                             s16 y);
static void FunfestMissionViewSetup_InitPanel(FunfestMissionView *view, u8 index);
static void FunfestMissionViewSetup_FreePanel(FunfestMissionView *view, u8 index);

// The four BGs of the sub screen, from the front: the menu's buttons, the windows, the message and the background
static const BGSetup sFunfestMissionViewBGSetups[4] = {
    { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x7800), GX_BG_CHARBASE(0x0000), 0x6000,
      GX_BG_EXTPLTT_01, 0, 0, 0 },
    { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x7000), GX_BG_CHARBASE(0x0000), 0x6000,
      GX_BG_EXTPLTT_01, 1, 0, 0 },
    { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x6800), GX_BG_CHARBASE(0x0000), 0x6000,
      GX_BG_EXTPLTT_01, 2, 0, 0 },
    { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x6000), GX_BG_CHARBASE(0x0000), 0x6000,
      GX_BG_EXTPLTT_01, 3, 0, 0 },
};

FunfestMissionView *FunfestMissionViewSetup_Create(GameSystem *gsys, FieldSubscreen *subscreen) {
    FunfestMissionView *view =
        GFL_HeapAllocate(HEAPID_FIELD_MENU, sizeof(FunfestMissionView), TRUE, "fmission_view_setup.c", 93);

    view->gsys = gsys;
    view->gameData = GSYS_GetGameData(gsys);
    view->field = GSYS_GetField(gsys);
    view->displayControl = FieldG2D_GetDisplayControl(view->field);
    view->festival = GSYS_GetLinkFestival(gsys);
    view->config = GetFunfestMissionCfg(view->festival);
    view->subscreen = subscreen;
    view->wifiList = GameData_GetWifiList(view->gameData);
    view->heapId = HEAPID_FIELD_MENU;
    view->fieldHeapId = HEAPID_FIELD_MAP;
    view->tmpHeapId = HEAPID_TAIL(HEAPID_FIELD_MENU);
    view->archive = GFL_ArcSystemCreateFileHandle(ARCID_FMISSION_VIEW, view->heapId);
    FunfestMissionViewSetup_InitData(view);
    FunfestMissionViewSetup_InitSystems(view);
    FunfestMissionViewSetup_InitBG(view, view->archive);
    FunfestMissionViewSetup_InitMenu(view);
    FunfestMissionViewSetup_LoadResources(view, view->archive);
    FunfestMissionViewSetup_InitActors(view, view->archive);
    FunfestMissionViewSetup_InitWins(view);
    return view;
}

void FunfestMissionViewSetup_Free(FunfestMissionView *view) {
    GFL_TCBExManagerFreeTasks(view->tcbManager);
    FunfestMissionViewSetup_FreeWins(view);
    FunfestMissionViewSetup_FreeActors(view);
    FunfestMissionViewSetup_FreeResources(view);
    FunfestMissionViewSetup_FreeMenu(view);
    FunfestMissionViewSetup_FreeBG(view);
    FunfestMissionViewSetup_FreeSystems(view);
    FunfestMissionViewSetup_FreeData(view);
    GFL_ArcToolFree(view->archive);
    GFL_HeapFree(view);
}

void FunfestMissionViewSetup_RequestEvent(FunfestMissionView *view, u16 request) {
    view->eventRequest = request;
    view->eventDone = FALSE;
}

void FunfestMissionViewSetup_ClearEventRequest(FunfestMissionView *view) {
    view->eventRequest = FUNFEST_MISSION_VIEW_EVENT_NONE;
}

// Makes the event of the screen that was asked for, wrapped in an event that lets the view finish first
GameEvent *FunfestMissionViewSetup_CheckEvent(FunfestMissionView *view, BOOL enabled) {
    GameEvent *event;

    if (!enabled) {
        return NULL;
    }
    switch (view->eventRequest) {
    case FUNFEST_MISSION_VIEW_EVENT_MENU_END_COMM:
        Intrude_SetCompleted(view->commSystem);
        // fallthrough
    case FUNFEST_MISSION_VIEW_EVENT_MENU:
    case FUNFEST_MISSION_VIEW_EVENT_MENU_3:
        FunfestMissionLogFV_SetTop(view->log, 0);
        event = FunfestMissionViewSetup_CreateCallEvent(view, EventFieldMenuReturn_Create(view->gsys, view->field, 0),
                                                        CALL_BUTTON, FUNFEST_MISSION_VIEW_BUTTON_QUIT);
        break;
    case FUNFEST_MISSION_VIEW_EVENT_INFO: {
        u32 args = 0;

        event = FunfestMissionViewSetup_CreateCallEvent(
            view, GameEvent_CreateOverlayDelegate(view->gsys, OVERLAY_EVENT_FESTIVAL, EventFestival_Create, &args),
            CALL_BUTTON, FUNFEST_MISSION_VIEW_BUTTON_INFO);
        break;
    }
    case FUNFEST_MISSION_VIEW_EVENT_QUIT:
        event = FunfestMissionViewSetup_CreateCallEvent(
            view,
            GameEvent_CreateOverlayDelegate(view->gsys, OVERLAY_FUNFEST_MISSION, EventFunfestMissionRetire_Create,
                                            view->field),
            CALL_MENU_BUTTON, (u32)BeaconViewMenu_GetButton(view->menu, 0));
        break;
    case FUNFEST_MISSION_VIEW_EVENT_PASS_POWER: {
        u32 args = 1;

        event = FunfestMissionViewSetup_CreateCallEvent(
            view,
            GameEvent_CreateOverlayDelegate(view->gsys, OVERLAY_EVENT_PASS_POWER,
                                            (GameEventProvider)EventPassPower_Create, &args),
            CALL_BUTTON, FUNFEST_MISSION_VIEW_BUTTON_PASS_POWER);
        break;
    }
    case FUNFEST_MISSION_VIEW_EVENT_USE_PASS_POWER: {
        u32 args[2];

        args[0] = view->usePassPower;
        args[1] = view->paidPassPower;
        event = FunfestMissionViewSetup_CreateCallEvent(
            view,
            GameEvent_CreateOverlayDelegate(view->gsys, OVERLAY_FIELD_PASS_POWER, EventPassPowerActivate_Create, args),
            CALL_MENU_BUTTON, (u32)BeaconViewMenu_GetButton(view->menu, PASS_POWER_MENU_USE));
        view->usePassPower = PASS_POWER_NONE;
        break;
    }
    case FUNFEST_MISSION_VIEW_EVENT_PASS_POWER_LIST:
        event = FunfestMissionViewSetup_CreateCallEvent(
            view,
            GameEvent_CreateOverlayDelegate(view->gsys, OVERLAY_FIELD_PASS_POWER,
                                            (GameEventProvider)EventPassPowerList_Create, view->field),
            CALL_MENU_BUTTON, (u32)BeaconViewMenu_GetButton(view->menu, PASS_POWER_MENU_LIST));
        break;
    case FUNFEST_MISSION_VIEW_EVENT_PASS_POWER_LIST_9:
        event = FunfestMissionViewSetup_CreateCallEvent(
            view,
            GameEvent_CreateOverlayDelegate(view->gsys, OVERLAY_FIELD_PASS_POWER,
                                            (GameEventProvider)EventPassPowerList_Create, view->field),
            CALL_MENU_BUTTON, (u32)BeaconViewMenu_GetButton(view->menu, PASS_POWER_MENU_LIST));
        view->unk80 = 0;
        break;
    case FUNFEST_MISSION_VIEW_EVENT_GREETING:
        event = FunfestMissionViewSetup_CreateCallEvent(
            view,
            EventPhraseInput_Create(view->gsys, view->field, NULL, NAME_ENTRY_TRAINER_MESSAGE,
                                    (u16 *)BeaconStatus_GetGreetingChanged(view->beaconStatus)),
            CALL_BUTTON, FUNFEST_MISSION_VIEW_BUTTON_GREETING);
        break;
    default:
        return NULL;
    }
    FunfestMissionViewSetup_ClearEventRequest(view);
    return event;
}

static GameEvent *FunfestMissionViewSetup_CreateCallEvent(FunfestMissionView *view, GameEvent *next, int type,
                                                          u32 param) {
    GameEvent *event =
        GameEvent_Create(view->gsys, NULL, FunfestMissionViewSetup_CallEvent, sizeof(FunfestMissionViewCallEvent));
    FunfestMissionViewCallEvent *call = GameEvent_GetData(event);

    call->view = view;
    call->gsys = view->gsys;
    call->field = view->field;
    call->next = next;
    call->type = type;
    call->param = param;
    view->eventRunning = TRUE;
    return event;
}

static GameEventReturnCode FunfestMissionViewSetup_CallEvent(GameEvent *event, u32 *state, void *data) {
    FunfestMissionViewCallEvent *call = data;
    BOOL done = FALSE;
    FunfestMissionView *view = call->view;

    switch (call->type) {
    case CALL_BUTTON:
        done = FunfestMissionViewSetup_CallButton(view, call);
        break;
    case CALL_TASKS:
        done = FunfestMissionViewSetup_CallTasks(view, call);
        break;
    case CALL_MENU_BUTTON:
        done = FunfestMissionViewSetup_CallMenuButton(view, call);
        break;
    }
    if (done) {
        view->eventRunning = FALSE;
        view->eventDone = TRUE;
        GameEvent_Replace(event, call->next);
    }
    return GAMEEVENT_CONTINUE;
}

enum {
    STEP_PRESS_BUTTON,
    STEP_WAIT_BUTTON_ANIM,
};

static BOOL FunfestMissionViewSetup_CallButton(FunfestMissionView *view, FunfestMissionViewCallEvent *call) {
    switch (call->seq) {
    case STEP_PRESS_BUTTON:
        FunfestMissionView_SetButtonState(view, call->param, FUNFEST_MISSION_VIEW_BUTTON_STATE_PRESSED);
        call->seq++;
        return FALSE;
    case STEP_WAIT_BUTTON_ANIM:
        if (FunfestMissionView_IsButtonAnimating(view, call->param)) {
            return FALSE;
        }
        break;
    }
    return TRUE;
}

static BOOL FunfestMissionViewSetup_CallTasks(FunfestMissionView *view, FunfestMissionViewCallEvent *call) {
    GFL_TCBExManagerUpdate(view->tcbManager);
    if (view->pending == 0) {
        return TRUE;
    }
    return FALSE;
}

enum {
    STEP_START_FLASH,
    STEP_WAIT_MENU_FLASH,
};

static BOOL FunfestMissionViewSetup_CallMenuButton(FunfestMissionView *view, FunfestMissionViewCallEvent *call) {
    AppTaskMenuWindow *button = (AppTaskMenuWindow *)call->param;

    switch (call->seq) {
    case STEP_START_FLASH:
        AppTaskMenuWindow_SetFlashing(button, TRUE);
        call->seq++;
        break;
    case STEP_WAIT_MENU_FLASH:
        AppTaskMenuWindow_Update(button);
        if (AppTaskMenuWindow_IsFlashFinished(button)) {
            AppTaskMenuWindow_ResetFlash(button);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static void FunfestMissionViewSetup_VBlank(TCB *tcb, void *data) {
    FunfestMissionView *view = data;

    if (view->fade != NULL) {
        PaletteFade_Transfer(view->fade);
    }
    FunfestMissionView_TransferPanels(view);
}

static void FunfestMissionViewSetup_InitData(FunfestMissionView *view) {
    SaveControl *save;
    PlayerInfo *info;

    view->beaconStatus = GameData_GetBeaconStatus(view->gameData);
    view->newLog = LinkFestival_GetLog(view->festival);
    view->log = LinkFestival_GetViewLog(view->festival);
    view->passPowers = LinkFestival_GetPassPowers(view->festival);
    view->logCount = FunfestMissionLogFV_GetCount(view->log);
    view->logTop = FunfestMissionLogFV_GetTop(view->log);
    if (view->logCount < FUNFEST_MISSION_VIEW_PANEL_COUNT) {
        view->logVisible = view->logCount;
    } else {
        view->logVisible = FUNFEST_MISSION_VIEW_PANEL_COUNT;
    }
    view->usePassPower = PASS_POWER_NONE;
    save = GameData_GetSaveControl(view->gameData);
    view->passPower = HighLinkSave_GetPassPower(getHighLinkBlockAddress(save), 0);
    view->commSystem = GSYS_GetGameCommSystem(view->gsys);
    view->wifiList = GameData_GetWifiList(view->gameData);
    view->bag = GameData_GetBag(view->gameData);
    view->trainerCard = getTrainerCardData_wrapper(save);
    view->passerbyCount = TrainerCard_GetPasserbyCount(view->trainerCard);
    info = SaveControl_GetPlayerInfo(save);
    view->trainerId = getTrainerID(info);
    view->gender = getTrainerGender(info);
    view->unionView = PlayerInfo_GetUnionView(info);
    view->version = GAME_VERSION;
    view->entry = FunfestMissionLogFV_AllocEntry(view->heapId);
    view->unk54 = FunfestMissionLogFV_AllocEntry(view->heapId);
    view->newEntry = FunfestMissionLogFV_AllocEntry(view->heapId);
    view->passPowerData = PassPowerData_Create(view->heapId);
    view->funfestText = getTextFileForFunfestMissions(view->heapId);
}

static void FunfestMissionViewSetup_FreeData(FunfestMissionView *view) {
    FestivalText_Free(view->funfestText);
    PassPowerData_Free(view->passPowerData);
    GFL_HeapFree(view->newEntry);
    GFL_HeapFree(view->unk54);
    GFL_HeapFree(view->entry);
}

static void FunfestMissionViewSetup_InitSystems(FunfestMissionView *view) {
    view->tcbManager = GFL_TCBExManagerCreate(view->heapId, view->heapId, 16, 128);
    view->vblankTask = GFL_VBlankTCBAdd(FunfestMissionViewSetup_VBlank, view, 0);
    view->fade = PaletteFade_Create(view->heapId);
    PaletteFade_AllocBuffer(view->fade, PALFADE_BUFFER_SUB_BG, 0x1c0, view->heapId);
    PaletteFade_AllocBuffer(view->fade, PALFADE_BUFFER_SUB_OBJ, 0x200, view->heapId);
    view->printQueue = PrintQueue_CreateDefault(view->heapId);
    PrintQueue_SetQueueAlways(view->printQueue, TRUE);
    PrintQueue_SetTimeLimit(view->printQueue, 500);
    view->font = MessageBGPrinter_GetFont(Field_GetMessageBGSystem(view->field));
    GFL_TextRndResetColorIndexLUT();
    view->wordSet = GFL_WordSetSystemCreateDefault(view->heapId);
    view->messageData =
        GFL_MessageSystemLoadData(TRUE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_FUNFEST_MISSION_VIEW, view->heapId);
    view->tmpString = GFL_StringBufCreate(217, view->heapId);
    view->message = GFL_StringBufCreate(217, view->heapId);
    view->messageCopy = GFL_StringBufCreate(217, view->heapId);
}

static void FunfestMissionViewSetup_FreeSystems(FunfestMissionView *view) {
    GFL_StringBufFree(view->messageCopy);
    GFL_StringBufFree(view->message);
    GFL_StringBufFree(view->tmpString);
    GFL_MessageDataFree(view->messageData);
    GFL_WordSetSystemFree(view->wordSet);
    PrintQueue_Clear(view->printQueue);
    PrintQueue_Free(view->printQueue);
    GFL_TextRndResetColorIndexLUT();
    PaletteFade_FreeBuffer(view->fade, PALFADE_BUFFER_SUB_OBJ);
    PaletteFade_FreeBuffer(view->fade, PALFADE_BUFFER_SUB_BG);
    PaletteFade_Free(view->fade);
    view->fade = NULL;
    GFL_TCBRemove(view->vblankTask);
    GFL_TCBExManagerFreeTasks(view->tcbManager);
    GFL_TCBExManagerFree(view->tcbManager);
}

static void FunfestMissionViewSetup_InitBG(FunfestMissionView *view, ArcTool *arc) {
    GFL_BGSystemCreateBG(4, &sFunfestMissionViewBGSetups[0], BGMODE_TEXT);
    GFL_BGSystemCreateBG(5, &sFunfestMissionViewBGSetups[1], BGMODE_TEXT);
    GFL_BGSystemCreateBG(6, &sFunfestMissionViewBGSetups[2], BGMODE_TEXT);
    GFL_BGSystemCreateBG(7, &sFunfestMissionViewBGSetups[3], BGMODE_TEXT);
    MIi_CpuClear32(0, (void *)HW_DB_BG_VRAM, HW_DB_BG_VRAM_SIZE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    G2S_BlendNone();
    PaletteFade_LoadArcNCLR(view->fade, arc, 4, view->tmpHeapId, PALFADE_BUFFER_SUB_BG, 0x1a0, 0);
    PaletteFade_LoadNCLR(view->fade, ARCID_FONT, 5, view->tmpHeapId, PALFADE_BUFFER_SUB_BG, 0x20, 0xd0);
    GFL_BGSystemLoadArcNCGRStatic(arc, 5, 7, 0, 0, TRUE, view->tmpHeapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 6, 5, 0, 0x800, TRUE, view->tmpHeapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 7, 6, 0, 0x800, TRUE, view->tmpHeapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 8, 7, 0, 0x800, TRUE, view->tmpHeapId);
    G2x_SetBlendAlpha_(
        REG_DB_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG2,
        GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2 | GX_BLEND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_OBJ, 13, 3);
    GFL_BGSystemSetBGEnabled(4, TRUE);
    GFL_BGSystemSetBGEnabled(5, TRUE);
    GFL_BGSystemSetBGEnabled(6, TRUE);
    GFL_BGSystemSetBGEnabled(7, TRUE);
}

static void FunfestMissionViewSetup_FreeBG(FunfestMissionView *view) {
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

static void FunfestMissionViewSetup_InitMenu(FunfestMissionView *view) {
    view->keyCursor = KeyCursor_Create(9, FALSE, TRUE, view->heapId);
    view->menu = BeaconViewMenu_Create(4, 14, view->font, view->printQueue, view->heapId);
}

static void FunfestMissionViewSetup_FreeMenu(FunfestMissionView *view) {
    BeaconViewMenu_Free(view->menu);
    KeyCursor_Free(view->keyCursor);
}

static void FunfestMissionViewSetup_LoadResources(FunfestMissionView *view, ArcTool *arc) {
    ArcTool *iconArc = GFL_ArcSystemCreateFileHandle(ARCID_WIFI_UNIONCHAR, view->tmpHeapId);
    int i;

    {
        FunfestMissionViewResourceSetup setup[FUNFEST_MISSION_VIEW_RESOURCE_TYPE_COUNT] = { { 1, 0 },
                                                                                            { 1, 1 },
                                                                                            { 1, 2 } };

        FunfestMissionViewSetup_LoadResource(view, &view->res[FUNFEST_MISSION_VIEW_RESOURCE_MAIN], setup, arc, TRUE);
    }
    {
        FunfestMissionViewResourceSetup setup[FUNFEST_MISSION_VIEW_RESOURCE_TYPE_COUNT] = {
            { 0, 0 }, { FUNFEST_MISSION_VIEW_PANEL_COUNT, 49 }, { 1, 65 }
        };

        FunfestMissionViewSetup_LoadResource(view, &view->res[FUNFEST_MISSION_VIEW_RESOURCE_ICON], setup, iconArc,
                                             FALSE);
    }
    PaletteFade_LoadArcNCLR(view->fade, arc, 0, view->tmpHeapId, PALFADE_BUFFER_SUB_OBJ, 0x1c0, 0);
    PaletteFade_LoadNCLR(view->fade, 0, 1, view->tmpHeapId, PALFADE_BUFFER_SUB_OBJ, 0x20, 0xe0);
    view->iconPaletteFile = GFL_ArcToolReadHeapNew(iconArc, 0, view->heapId);
    NNS_G2dGetUnpackedPaletteData(view->iconPaletteFile, &view->iconPaletteData);
    view->iconPalettes = view->iconPaletteData->pRawData;
    for (i = 0; i < FUNFEST_MISSION_VIEW_LOOK_COUNT; i++) {
        view->iconChars[i].file = GFL_ArcToolReadHeapNew(iconArc, i + 49, view->heapId);
        NNS_G2dGetUnpackedCharacterData(view->iconChars[i].file, &view->iconChars[i].data);
    }
    DC_FlushAll();
    GFL_ArcToolFree(iconArc);
}

static void FunfestMissionViewSetup_FreeResources(FunfestMissionView *view) {
    int i;

    for (i = 0; i < FUNFEST_MISSION_VIEW_LOOK_COUNT; i++) {
        GFL_HeapFree(view->iconChars[i].file);
    }
    GFL_HeapFree(view->iconPaletteFile);
    FunfestMissionViewSetup_FreeResource(view, &view->res[FUNFEST_MISSION_VIEW_RESOURCE_ICON]);
    FunfestMissionViewSetup_FreeResource(view, &view->res[FUNFEST_MISSION_VIEW_RESOURCE_MAIN]);
}

static void FunfestMissionViewSetup_InitActors(FunfestMissionView *view, ArcTool *arc) {
    int i;

    view->cellUnit = CellActorUnit_Create(64, 0, view->fieldHeapId);
    {
        CellActorSurfaceSetup surface = { 0, 0, 256, 192, 1, 2 };

        view->renderer = CellActorRenderer_Create(&surface, 1, view->heapId);
    }
    CellActorUnit_SetRenderer(view->cellUnit, view->renderer);
    view->bmpOam = BmpOam_Init(view->heapId, view->cellUnit);
    FunfestMissionViewSetup_InitButtons(view);
    for (i = 0; i < FUNFEST_MISSION_VIEW_PANEL_COUNT; i++) {
        FunfestMissionViewSetup_InitPanel(view, i);
    }
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void FunfestMissionViewSetup_FreeActors(FunfestMissionView *view) {
    int i;

    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, FALSE);
    for (i = 0; i < FUNFEST_MISSION_VIEW_PANEL_COUNT; i++) {
        FunfestMissionViewSetup_FreePanel(view, i);
    }
    FunfestMissionViewSetup_FreeButtons(view);
    BmpOam_Exit(view->bmpOam);
    CellActorRenderer_Delete(view->renderer);
    CellActorUnit_Delete(view->cellUnit);
}

static void FunfestMissionViewSetup_InitWindow(FunfestMissionView *view, BeaconViewWindow *win, u8 bg, u8 palette, u8 x,
                                               u8 y, u8 width, u8 height) {
    win->font = view->font;
    win->queue = view->printQueue;
    win->tcbManager = view->tcbManager;
    win->window = BmpWindow_CreateDynamic(bg, x, y, width, height, palette, TRUE);
    win->bitmap = BmpWindow_GetBitmap(win->window);
    PrintWindow_Init(&win->printWindow, win->window);
    BmpWindow_TransferNow(win->window);
}

static void FunfestMissionViewSetup_InitWins(FunfestMissionView *view) {
    FunfestMissionViewSetup_InitWindow(view, &view->wins[FUNFEST_MISSION_VIEW_WINDOW_MESSAGE].win, 6, 1, 2, 22, 28, 6);
    FunfestMissionViewSetup_InitWindow(view, &view->wins[FUNFEST_MISSION_VIEW_WINDOW_MISSION].win, 5, 1, 5, 0, 23, 3);
    FunfestMissionViewSetup_InitWindow(view, &view->wins[FUNFEST_MISSION_VIEW_WINDOW_GOAL].win, 5, 1, 2, 3, 15, 2);
    FunfestMissionViewSetup_InitWindow(view, &view->wins[FUNFEST_MISSION_VIEW_WINDOW_MEMBERS].win, 5, 1, 18, 3, 12, 2);
}

static void FunfestMissionViewSetup_FreeWins(FunfestMissionView *view) {
    int i;

    for (i = 0; i < FUNFEST_MISSION_VIEW_WIN_COUNT; i++) {
        if (view->wins[i].win.window != NULL) {
            BmpWindow_Free(view->wins[i].win.window);
        }
    }
}

// Loads the palettes, characters and cells with animations that the setup lists, from consecutive files
static void FunfestMissionViewSetup_LoadResource(FunfestMissionView *view, FunfestMissionViewResource *res,
                                                 const FunfestMissionViewResourceSetup *setup, ArcTool *arc,
                                                 BOOL compressed) {
    int i;

    MI_CpuFill8(res, 0, sizeof(FunfestMissionViewResource));
    for (i = 0; i < FUNFEST_MISSION_VIEW_RESOURCE_TYPE_COUNT; i++) {
        res->lists[i].count = setup[i].count;
        if (res->lists[i].count != 0) {
            res->lists[i].ids = GFL_HeapAllocate(view->fieldHeapId, res->lists[i].count * sizeof(u32), TRUE,
                                                 "fmission_view_setup.c", 848);
        }
    }
    for (i = 0; i < res->lists[FUNFEST_MISSION_VIEW_RESOURCE_PALETTE].count; i++) {
        res->lists[FUNFEST_MISSION_VIEW_RESOURCE_PALETTE].ids[i] = CellActorSystem_LoadPltt(
            arc, setup[FUNFEST_MISSION_VIEW_RESOURCE_PALETTE].fileId + i, CELL_ACTOR_VRAM_SUB, 0, view->fieldHeapId);
    }
    for (i = 0; i < res->lists[FUNFEST_MISSION_VIEW_RESOURCE_CHARS].count; i++) {
        res->lists[FUNFEST_MISSION_VIEW_RESOURCE_CHARS].ids[i] =
            CellActorSystem_LoadChars(arc, setup[FUNFEST_MISSION_VIEW_RESOURCE_CHARS].fileId + i, compressed,
                                      CELL_ACTOR_VRAM_SUB, view->fieldHeapId);
    }
    for (i = 0; i < res->lists[FUNFEST_MISSION_VIEW_RESOURCE_CELL_ANIMS].count; i++) {
        res->lists[FUNFEST_MISSION_VIEW_RESOURCE_CELL_ANIMS].ids[i] = CellActorSystem_LoadCellAnims(
            arc, setup[FUNFEST_MISSION_VIEW_RESOURCE_CELL_ANIMS].fileId + i * 2,
            setup[FUNFEST_MISSION_VIEW_RESOURCE_CELL_ANIMS].fileId + 1 + i * 2, view->fieldHeapId);
    }
}

static void FunfestMissionViewSetup_FreeResource(FunfestMissionView *view, FunfestMissionViewResource *res) {
    int i;

    for (i = 0; i < res->lists[FUNFEST_MISSION_VIEW_RESOURCE_CELL_ANIMS].count; i++) {
        CellActorSystem_FreeCellAnims(res->lists[FUNFEST_MISSION_VIEW_RESOURCE_CELL_ANIMS].ids[i]);
    }
    for (i = 0; i < res->lists[FUNFEST_MISSION_VIEW_RESOURCE_CHARS].count; i++) {
        CellActorSystem_FreeChars(res->lists[FUNFEST_MISSION_VIEW_RESOURCE_CHARS].ids[i]);
    }
    for (i = 0; i < res->lists[FUNFEST_MISSION_VIEW_RESOURCE_PALETTE].count; i++) {
        CellActorSystem_FreePltt(res->lists[FUNFEST_MISSION_VIEW_RESOURCE_PALETTE].ids[i]);
    }
    for (i = 0; i < FUNFEST_MISSION_VIEW_RESOURCE_TYPE_COUNT; i++) {
        if (res->lists[i].ids != NULL) {
            GFL_HeapFree(res->lists[i].ids);
        }
    }
}

static CellActor *FunfestMissionViewSetup_AddActor(FunfestMissionView *view, u32 chars, u32 palette, u32 cellAnims,
                                                   s16 x, s16 y, u8 sequence, u8 bgPriority, u8 priority) {
    CellActorSetup setup;
    CellActor *actor;

    setup.x = x;
    setup.y = y;
    setup.sequence = sequence;
    setup.bgPriority = bgPriority;
    setup.priority = priority;
    actor =
        CellActor_Create(view->cellUnit, chars, palette, cellAnims, &setup, CELL_ACTOR_SURFACE_MAIN, view->fieldHeapId);
    CellActor_SetAutoAnim(actor, FALSE);
    CellActor_SetDrawAnim(actor, FALSE);
    return actor;
}

static void FunfestMissionViewSetup_InitButtons(FunfestMissionView *view) {
    static const FunfestMissionViewButtonPosition
        sFunfestMissionViewButtonPosition[FUNFEST_MISSION_VIEW_BUTTON_COUNT] = {
            { 164, 172 }, { 196, 172 }, { 228, 172 }, { 16, 172 }, { 88, 172 }, { 112, 172 },
        };
    int i;

    for (i = 0; i < FUNFEST_MISSION_VIEW_BUTTON_COUNT; i++) {
        view->buttons[i] = FunfestMissionViewSetup_AddActor(
            view, view->res[FUNFEST_MISSION_VIEW_RESOURCE_MAIN].lists[FUNFEST_MISSION_VIEW_RESOURCE_CHARS].ids[0],
            view->res[FUNFEST_MISSION_VIEW_RESOURCE_MAIN].lists[FUNFEST_MISSION_VIEW_RESOURCE_PALETTE].ids[0],
            view->res[FUNFEST_MISSION_VIEW_RESOURCE_MAIN].lists[FUNFEST_MISSION_VIEW_RESOURCE_CELL_ANIMS].ids[0],
            sFunfestMissionViewButtonPosition[i].x, sFunfestMissionViewButtonPosition[i].y,
            (i + 1) * FUNFEST_MISSION_VIEW_BUTTON_STATE_COUNT, 1, 1);
        CellActor_SetVisible(view->buttons[i], TRUE);
        CellActor_SetAutoAnim(view->buttons[i], TRUE);
    }
}

static void FunfestMissionViewSetup_FreeButtons(FunfestMissionView *view) {
    int i;

    for (i = 0; i < FUNFEST_MISSION_VIEW_BUTTON_COUNT; i++) {
        CellActor_SetVisible(view->buttons[i], FALSE);
        CellActor_Delete(view->buttons[i]);
    }
}

// Makes the bitmap of a panel's line, width by height tiles, and its actors
static void FunfestMissionViewSetup_InitLine(FunfestMissionView *view, BeaconViewOam *line, u8 width, u8 height, s16 x,
                                             s16 y) {
    BmpOamActorSetup setup;

    setup.bitmap = GFL_BitmapCreate(width, height, 0x20, view->heapId);
    setup.x = x;
    setup.y = y;
    setup.palette = view->res[FUNFEST_MISSION_VIEW_RESOURCE_MAIN].lists[FUNFEST_MISSION_VIEW_RESOURCE_PALETTE].ids[0];
    setup.paletteOffset = 3;
    setup.priority = 0;
    setup.bgPriority = 3;
    setup.surface = CELL_ACTOR_SURFACE_MAIN;
    setup.vramType = CELL_ACTOR_VRAM_SUB;
    BeaconViewOam_Init(line, &setup, view->bmpOam, view->printQueue, view->font, view->tcbManager);
    GFL_BitmapFill(line->bitmap, 0);
    BmpOam_ActorBmpTrans(line->actor);
    BmpOam_ActorSetDrawEnable(line->actor, FALSE);
}

static void FunfestMissionViewSetup_InitPanel(FunfestMissionView *view, u8 index) {
    FunfestMissionViewPanel *panel = &view->panels[index];

    MI_CpuFill8(panel, 0, sizeof(FunfestMissionViewPanel));
    panel->index = index;
    panel->logIndex = FUNFEST_MISSION_VIEW_PANEL_NONE;
    panel->slot = 0;
    panel->queue = view->printQueue;
    panel->x = FUNFEST_MISSION_VIEW_PANEL_X;
    panel->y = index * FUNFEST_MISSION_VIEW_PANEL_HEIGHT + FUNFEST_MISSION_VIEW_PANEL_Y;
    panel->frame = FunfestMissionViewSetup_AddActor(
        view, view->res[FUNFEST_MISSION_VIEW_RESOURCE_MAIN].lists[FUNFEST_MISSION_VIEW_RESOURCE_CHARS].ids[0],
        view->res[FUNFEST_MISSION_VIEW_RESOURCE_MAIN].lists[FUNFEST_MISSION_VIEW_RESOURCE_PALETTE].ids[0],
        view->res[FUNFEST_MISSION_VIEW_RESOURCE_MAIN].lists[FUNFEST_MISSION_VIEW_RESOURCE_CELL_ANIMS].ids[0], panel->x,
        panel->y, index % 3 + 1, 3, index + 12);
    panel->markActor = FunfestMissionViewSetup_AddActor(
        view, view->res[FUNFEST_MISSION_VIEW_RESOURCE_MAIN].lists[FUNFEST_MISSION_VIEW_RESOURCE_CHARS].ids[0],
        view->res[FUNFEST_MISSION_VIEW_RESOURCE_MAIN].lists[FUNFEST_MISSION_VIEW_RESOURCE_PALETTE].ids[0],
        view->res[FUNFEST_MISSION_VIEW_RESOURCE_MAIN].lists[FUNFEST_MISSION_VIEW_RESOURCE_CELL_ANIMS].ids[0],
        panel->x + 16, panel->y, 21, 3, index + 3);
    panel->icon = FunfestMissionViewSetup_AddActor(
        view, view->res[FUNFEST_MISSION_VIEW_RESOURCE_ICON].lists[FUNFEST_MISSION_VIEW_RESOURCE_CHARS].ids[index],
        view->res[FUNFEST_MISSION_VIEW_RESOURCE_MAIN].lists[FUNFEST_MISSION_VIEW_RESOURCE_PALETTE].ids[0],
        view->res[FUNFEST_MISSION_VIEW_RESOURCE_ICON].lists[FUNFEST_MISSION_VIEW_RESOURCE_CELL_ANIMS].ids[0],
        panel->x + 16, panel->y + 16, 0, 3, index + 6);
    CellActor_SetPalette(panel->icon, (u8)(index + 9), 1);
    FunfestMissionViewSetup_InitLine(view, &panel->lines[FUNFEST_MISSION_VIEW_PANEL_LINE_NAME], 8, 2, panel->x + 48,
                                     panel->y + 4);
    panel->strs[FUNFEST_MISSION_VIEW_PANEL_LINE_NAME] = GFL_StringBufCreate(8, view->heapId);
    FunfestMissionViewSetup_InitLine(view, &panel->lines[FUNFEST_MISSION_VIEW_PANEL_LINE_MESSAGE], 24, 2, panel->x + 48,
                                     panel->y + 20);
    panel->strs[FUNFEST_MISSION_VIEW_PANEL_LINE_MESSAGE] = GFL_StringBufCreate(41, view->heapId);
    FunfestMissionViewSetup_InitLine(view, &panel->lines[FUNFEST_MISSION_VIEW_PANEL_LINE_SCORE], 12, 2, panel->x + 128,
                                     panel->y + 4);
    panel->strs[FUNFEST_MISSION_VIEW_PANEL_LINE_SCORE] = GFL_StringBufCreate(24, view->heapId);
    CellActor_SetVisible(panel->frame, FALSE);
    CellActor_SetVisible(panel->markActor, FALSE);
    CellActor_SetVisible(panel->icon, FALSE);
}

static void FunfestMissionViewSetup_FreePanel(FunfestMissionView *view, u8 index) {
    int i;
    FunfestMissionViewPanel *panel = &view->panels[index];

    for (i = 0; i < FUNFEST_MISSION_VIEW_PANEL_LINE_COUNT; i++) {
        GFL_StringBufFree(panel->strs[i]);
        BeaconViewOam_Free(&panel->lines[i]);
    }
    CellActor_SetVisible(panel->icon, FALSE);
    CellActor_Delete(panel->icon);
    CellActor_SetVisible(panel->markActor, FALSE);
    CellActor_Delete(panel->markActor);
    CellActor_SetVisible(panel->frame, FALSE);
    CellActor_Delete(panel->frame);
    MI_CpuFill8(panel, 0, sizeof(FunfestMissionViewPanel));
}
