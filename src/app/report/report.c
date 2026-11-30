#include "types.h"
#include "app/report/report.h"
#include "constants/arc.h"
#include "constants/text_banks.h"
#include "field/player/player_state.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "pml/pml_pokemon_icon.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_data.h"
#include "system/game/game_event_work.h"
#include "system/game/game_rtc.h"
#include "system/game/game_system.h"
#include "system/join_avenue/join_avenue_data.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/save_data/save_data_save_control.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_string_tool.h"
#include "system/ui/ui_word_set.h"
#include "system/zone/zone_data.h"

// The windows, in the order of the lines of message file 359
enum {
    REPORT_WINDOW_NAME,
    REPORT_WINDOW_DATE,
    REPORT_WINDOW_TIME,
    REPORT_WINDOW_LOCATION,
    REPORT_WINDOW_BADGES,
    REPORT_WINDOW_POKEDEX,
    REPORT_WINDOW_PLAY_TIME,
    REPORT_WINDOW_LAST_SAVE,
    REPORT_WINDOW_COUNT,
};

// The actors: the party's icons, then the bar's
#define REPORT_BAR_FIRST 6
#define REPORT_BAR_COUNT 10
#define REPORT_ACTOR_MAX (REPORT_BAR_FIRST + REPORT_BAR_COUNT)

// doneFlags
#define REPORT_DONE_ICONS (1 << 0)
#define REPORT_DONE_WINDOWS (1 << 1)

// Frames between two of the bar's icons, and frames without one before the bar is filled at once
#define REPORT_BAR_WAIT 8
#define REPORT_BAR_TIMEOUT 1200

struct ReportScreen {
    GameSystem *gsys;
    SaveControl *save;
    PrintQueue *printQueue;
    PrintWindow windows[REPORT_WINDOW_COUNT];
    Font *font;
    CellActorUnit *actorUnit;
    CellActor *actors[REPORT_ACTOR_MAX];
    // The party's icons' characters, then the bar's at REPORT_BAR_FIRST
    u32 chars[REPORT_BAR_FIRST + 1];
    u8 unusedB0[0x20]; // Never read or written
    // The party's icons' palettes and the bar's
    u32 palettes[2];
    u8 unusedD8[0x2c]; // Never read or written
    u32 cellAnims[2];
    TCB *vblankTcb;
    // Whether the bar fills
    BOOL barActive;
    // What SaveControl_GetChangedSize gives: the size of the blocks that changed and of all of them
    u32 changedSize;
    u32 totalSize;
    // SaveControl_GetBytesWritten's count, times 256, at which the bar's next icon shows, and the step between two: a
    // tenth of the changed size times 512
    u32 barThreshold;
    u32 barStep;
    u16 barCount;
    u16 barWait;
    u32 lastBarCount;
    int stallFrames;
    u32 doneFlags;
    HeapID heapId;
};

typedef struct {
    u8 bg;
    u8 x;
    u8 y;
    u8 width;
    u8 height;
    u8 palette;
} ReportWindowSetup;

static void Report_SetupBGs(HeapID heapId);
static void Report_ReleaseBGs(void);
static void Report_LoadGraphics(HeapID heapId);
static void Report_PrintWindows(ReportScreen *work);
static void Report_FreeWindows(ReportScreen *work);
static void Report_CreateActors(ReportScreen *work);
static void Report_FreeActors(ReportScreen *work);
static void Report_ShowBarIcon(ReportScreen *work, int index);
static void Report_FillBar(ReportScreen *work);
static void Report_VBlank(TCB *tcb, void *data);

ReportScreen *Report_Create(GameSystem *gsys, HeapID heapId) {
    ReportScreen *work = GFL_HeapAllocate(heapId, sizeof(ReportScreen), FALSE, "report.c", 288);

    work->gsys = gsys;
    work->heapId = heapId;
    work->barActive = FALSE;
    work->doneFlags = 0;
    Report_SetupBGs(work->heapId);
    Report_LoadGraphics(work->heapId);
    Report_CreateActors(work);
    Report_PrintWindows(work);
    GFL_NetSetIconScreen(FALSE, heapId);
    work->vblankTcb = GFL_VBlankTCBAdd(Report_VBlank, work, 0);
    return work;
}

void Report_Free(ReportScreen *work) {
    GFL_TCBRemove(work->vblankTcb);
    Report_FreeWindows(work);
    Report_FreeActors(work);
    Report_ReleaseBGs();
    GFL_HeapFree(work);
}

void Report_Update(ReportScreen *work) {
    PokemonParty *party;
    u32 i;

    if (!(work->doneFlags & REPORT_DONE_ICONS) && PrintQueue_IsEmpty(work->printQueue) == TRUE) {
        party = GameData_GetParty(GSYS_GetGameData(work->gsys));
        for (i = 0; i < PokemonParty_GetPkmCount(party); i++) {
            CellActor_SetVisible(work->actors[i], TRUE);
        }
        work->doneFlags |= REPORT_DONE_ICONS;
    }
}

void Report_UpdateAltFrame(ReportScreen *work) {
    u32 i;

    if (!(work->doneFlags & REPORT_DONE_WINDOWS) && PrintQueue_IsEmpty(work->printQueue) == TRUE) {
        GFL_BGSystemSetBGEnabled(4, TRUE);
        GFL_BGSystemSetBGEnabled(5, TRUE);
        GFL_BGSystemSetBGEnabled(6, TRUE);
        for (i = 0; i < REPORT_WINDOW_COUNT; i++) {
            BmpWindow_FlushMap(work->windows[i].window);
        }
        GFL_BGSystemQueueScriptLoad(5);
        work->doneFlags |= REPORT_DONE_WINDOWS;
    }
    PrintQueue_Main(work->printQueue);
    for (i = 0; i < REPORT_WINDOW_COUNT; i++) {
        PrintWindow_Flush(&work->windows[i], work->printQueue);
    }
}

BOOL Report_IsReady(ReportScreen *work) {
    if (work->doneFlags == (REPORT_DONE_ICONS | REPORT_DONE_WINDOWS)) {
        return TRUE;
    }
    return FALSE;
}

void Report_InitSave(ReportScreen *work) {
    work->save = GameData_GetSaveControl(GSYS_GetGameData(work->gsys));
    SaveControl_GetChangedSize(work->save, &work->changedSize, &work->totalSize);
    work->barThreshold = work->barStep = (work->changedSize << 9) / REPORT_BAR_COUNT;
    work->barCount = 0;
    work->barWait = 0;
}

BOOL Report_IsLargeSave(ReportScreen *work) {
    if (work->changedSize >= work->totalSize / 3) {
        return TRUE;
    }
    return FALSE;
}

void Report_StartBar(ReportScreen *work) {
    BmpWindow *window = work->windows[REPORT_WINDOW_LAST_SAVE].window;
    u32 i;

    BmpWindow_ClearScreen(window);
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(window));
    for (i = REPORT_BAR_FIRST; i <= REPORT_ACTOR_MAX - 1; i++) {
        CellActor_SetVisible(work->actors[i], TRUE);
    }
    work->barActive = TRUE;
}

BOOL Report_IsBarFull(ReportScreen *work) {
    if (work->barCount == REPORT_BAR_COUNT) {
        work->barActive = FALSE;
        return TRUE;
    }
    return FALSE;
}

void Report_StopBar(ReportScreen *work) {
    work->barActive = FALSE;
}

static void Report_SetupBGs(HeapID heapId) {
    GFL_BGSystemSetBGEnabled(4, FALSE);
    GFL_BGSystemSetBGEnabled(5, FALSE);
    GFL_BGSystemSetBGEnabled(6, FALSE);
    GFL_BGSystemSetBGEnabled(7, FALSE);
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0x3800),
            GX_BG_CHARBASE(0x00000),
            0x2800,
            GX_BG_EXTPLTT_01,
            2,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };

        GFL_BGSystemCreateBG(4, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(4);
        GFL_BGSystemClearCharCore(4, 0x20, 0, heapId);
        GFL_BGSystemLoadScript(4);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0x3000),
            GX_BG_CHARBASE(0x04000),
            0x4000,
            GX_BG_EXTPLTT_01,
            1,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };

        GFL_BGSystemCreateBG(5, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(5);
        GFL_BGSystemClearCharCore(5, 0x20, 0, heapId);
        GFL_BGSystemLoadScript(5);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0x2800),
            GX_BG_CHARBASE(0x04000),
            0x4000,
            GX_BG_EXTPLTT_01,
            0,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };

        GFL_BGSystemCreateBG(6, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(6);
        GFL_BGSystemClearCharCore(6, 0x20, 0, heapId);
        GFL_BGSystemLoadScript(6);
    }
}

static void Report_ReleaseBGs(void) {
    GFL_BGSystemSetBGEnabled(6, FALSE);
    GFL_BGSystemSetBGEnabled(5, FALSE);
    GFL_BGSystemSetBGEnabled(4, FALSE);
    GFL_BGSystemReleaseBG(6);
    GFL_BGSystemReleaseBG(5);
    GFL_BGSystemReleaseBG(4);
}

static void Report_LoadGraphics(HeapID heapId) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_REPORT, heapId);

    // Each version has its own palette
#ifdef BLACK2
    GFL_G2DIOLoadArcNCLRDefault(arc, 3, PALTYPE_SUB_BG, 0, 0x60, heapId);
#else
    GFL_G2DIOLoadArcNCLRDefault(arc, 2, PALTYPE_SUB_BG, 0, 0x60, heapId);
#endif
    GFL_BGSystemResetStdPalette(4, 0);
    GFL_BGSystemLoadArcNCGRStatic(arc, 1, 4, 0, 0, TRUE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 0, 4, 0, 0, TRUE, heapId);
    GFL_ArcToolFree(arc);
}

static const ReportWindowSetup sWindowSetups[REPORT_WINDOW_COUNT] = {
    { 5, 1, 0, 15, 3, 2 },  { 5, 3, 7, 10, 2, 2 },   { 5, 14, 7, 5, 2, 2 },  { 5, 3, 9, 15, 2, 2 },
    { 5, 3, 16, 12, 2, 2 }, { 5, 16, 16, 12, 2, 2 }, { 5, 3, 18, 16, 2, 2 }, { 5, 1, 21, 30, 3, 2 },
};

static void Report_PrintWindows(ReportScreen *work) {
    MessageData *messageData;
    WordSet *wordSet;
    StringBuf *stringBuffer;
    StringBuf *fmt;
    GameData *gameData;
    SaveControl *save;
    u32 i;

    work->printQueue = PrintQueue_CreateDefault(work->heapId);
    for (i = 0; i < REPORT_WINDOW_COUNT; i++) {
        work->windows[i].window =
            BmpWindow_CreateDynamic(sWindowSetups[i].bg, sWindowSetups[i].x, sWindowSetups[i].y, sWindowSetups[i].width,
                                    sWindowSetups[i].height, sWindowSetups[i].palette, TRUE);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[i].window), 0);
    }

    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, work->heapId);
    messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_REPORT, work->heapId);
    wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
    stringBuffer = GFL_StringBufCreate(0x100, work->heapId);
    gameData = GSYS_GetGameData(work->gsys);
    save = GameData_GetSaveControl(gameData);

    fmt = GFL_MessageDataLoadStringBufferNew(messageData, REPORT_WINDOW_NAME);
    copyVarForText(wordSet, 0, GetGameDataPlayerInfo(gameData));
    GFL_WordSetFormatStringBuffer(wordSet, stringBuffer, fmt);
    PrintWindow_Print(&work->windows[REPORT_WINDOW_NAME], work->printQueue, 0, 4, stringBuffer, work->font,
                      PRINT_COLOR(13, 12, 0));
    GFL_StringBufFree(fmt);

    {
        RTCDate date;

        fmt = GFL_MessageDataLoadStringBufferNew(messageData, REPORT_WINDOW_DATE);
        RTC_GetDate(&date);
        WordSetNumber(wordSet, 0, date.year, 2, NUMBER_PAD_ZERO, TRUE);
        WordSetNumber(wordSet, 1, date.month, 2, NUMBER_PAD_NONE, TRUE);
        WordSetNumber(wordSet, 2, date.day, 2, NUMBER_PAD_NONE, TRUE);
        GFL_WordSetFormatStringBuffer(wordSet, stringBuffer, fmt);
        PrintWindow_Print(&work->windows[REPORT_WINDOW_DATE], work->printQueue, 0, 0, stringBuffer, work->font,
                          PRINT_COLOR(15, 14, 0));
        GFL_StringBufFree(fmt);
    }

    {
        RTCTime time;

        fmt = GFL_MessageDataLoadStringBufferNew(messageData, REPORT_WINDOW_TIME);
        RTC_GetTime(&time);
        WordSetNumber(wordSet, 0, time.hour, 2, NUMBER_PAD_NONE, TRUE);
        WordSetNumber(wordSet, 1, time.minute, 2, NUMBER_PAD_ZERO, TRUE);
        GFL_WordSetFormatStringBuffer(wordSet, stringBuffer, fmt);
        PrintWindow_Print(&work->windows[REPORT_WINDOW_TIME], work->printQueue, 0, 0, stringBuffer, work->font,
                          PRINT_COLOR(15, 14, 0));
        GFL_StringBufFree(fmt);
    }

    {
        u16 zoneId;

        fmt = GFL_MessageDataLoadStringBufferNew(messageData, REPORT_WINDOW_LOCATION);
        zoneId = PlayerState_GetZoneID(GSYS_GetPlayerState(work->gsys));
        // The Join Avenue is shown by the name the player gave it
        if (IsZoneJoinAvenue(zoneId) || IsZoneJoinAvenueSubZone(zoneId)) {
            JoinAvenueInfo *joinAvenueInfo =
                JoinAvenue_GetInfo(SaveControl_GetJoinAvenue(GameData_GetSaveControl(GSYS_GetGameData(work->gsys))));
            StringBuf *name = GFL_StringBufCreate(64, work->heapId);

            GFL_StringBufLoadString(name, (const u16 *)JoinAvenue_GetParam(joinAvenueInfo, JOIN_AVENUE_INFO_NAME, 0));
            GFL_WordSetSetStringBuffer(wordSet, 0, name, 2, 1, 2);
            GFL_StringBufFree(name);
        } else {
            loadLocationNameToStringBuffer(wordSet, 0, ZoneData_GetPlaceNameID(zoneId));
        }
        GFL_WordSetFormatStringBuffer(wordSet, stringBuffer, fmt);
        PrintWindow_Print(&work->windows[REPORT_WINDOW_LOCATION], work->printQueue, 0, 0, stringBuffer, work->font,
                          PRINT_COLOR(15, 14, 0));
        GFL_StringBufFree(fmt);
    }

    fmt = GFL_MessageDataLoadStringBufferNew(messageData, REPORT_WINDOW_BADGES);
    WordSetNumber(wordSet, 0, getBadgeCount(getTrainerCardDataBlkAddress(gameData)), 2, NUMBER_PAD_NONE, TRUE);
    GFL_WordSetFormatStringBuffer(wordSet, stringBuffer, fmt);
    PrintWindow_Print(&work->windows[REPORT_WINDOW_BADGES], work->printQueue, 0, 0, stringBuffer, work->font,
                      PRINT_COLOR(15, 14, 0));
    GFL_StringBufFree(fmt);

    // The Pokédex after flag 0x962 is set
    if (EventWork_FlagGet(GameData_GetEventWork(GSYS_GetGameData(work->gsys)), 0x962) == TRUE) {
        fmt = GFL_MessageDataLoadStringBufferNew(messageData, REPORT_WINDOW_POKEDEX);
        WordSetNumber(wordSet, 0, countSeenDexPokes(GameData_GetPokedex(gameData), work->heapId), 3, NUMBER_PAD_NONE,
                      TRUE);
        GFL_WordSetFormatStringBuffer(wordSet, stringBuffer, fmt);
        PrintWindow_Print(&work->windows[REPORT_WINDOW_POKEDEX], work->printQueue, 0, 0, stringBuffer, work->font,
                          PRINT_COLOR(15, 14, 0));
        GFL_StringBufFree(fmt);
    }

    {
        PlayTime *playTime;

        fmt = GFL_MessageDataLoadStringBufferNew(messageData, REPORT_WINDOW_PLAY_TIME);
        playTime = GameData_GetPlayTime(gameData);
        WordSetNumber(wordSet, 0, PlayTime_GetHours(playTime), 3, NUMBER_PAD_NONE, TRUE);
        WordSetNumber(wordSet, 1, PlayTime_GetMinutes(playTime), 2, NUMBER_PAD_ZERO, TRUE);
        GFL_WordSetFormatStringBuffer(wordSet, stringBuffer, fmt);
        PrintWindow_Print(&work->windows[REPORT_WINDOW_PLAY_TIME], work->printQueue, 0, 0, stringBuffer, work->font,
                          PRINT_COLOR(15, 14, 0));
        GFL_StringBufFree(fmt);
    }

    // The date and time of the last save, when there is one
    if (!SaveControl_IsNewGameOverSave(save) && SaveControl_IsDataAlreadyPresent(save) == TRUE) {
        PlayTime *saveTime = SaveControl_GetPlayTime(save);

        fmt = GFL_MessageDataLoadStringBufferNew(messageData, REPORT_WINDOW_LAST_SAVE);
        WordSetNumber(wordSet, 0, PlayTime_GetLastSavedYear(saveTime), 2, NUMBER_PAD_ZERO, TRUE);
        WordSetNumber(wordSet, 1, PlayTime_GetLastSavedMonth(saveTime), 2, NUMBER_PAD_NONE, TRUE);
        WordSetNumber(wordSet, 2, PlayTime_GetLastSavedDay(saveTime), 2, NUMBER_PAD_NONE, TRUE);
        WordSetNumber(wordSet, 3, PlayTime_GetLastSavedHour(saveTime), 2, NUMBER_PAD_NONE, TRUE);
        WordSetNumber(wordSet, 4, PlayTime_GetLastSavedMinute(saveTime), 2, NUMBER_PAD_ZERO, TRUE);
        GFL_WordSetFormatStringBuffer(wordSet, stringBuffer, fmt);
        PrintWindow_Print(&work->windows[REPORT_WINDOW_LAST_SAVE], work->printQueue, 0, 4, stringBuffer, work->font,
                          PRINT_COLOR(13, 12, 0));
        GFL_StringBufFree(fmt);
    } else {
        BmpWindow_FlushChar(work->windows[REPORT_WINDOW_LAST_SAVE].window);
    }

    GFL_StringBufFree(stringBuffer);
    GFL_WordSetSystemFree(wordSet);
    GFL_MessageDataFree(messageData);
}

static void Report_FreeWindows(ReportScreen *work) {
    u32 i;

    GFL_FontFree(work->font);
    for (i = 0; i < REPORT_WINDOW_COUNT; i++) {
        BmpWindow_Free(work->windows[i].window);
    }
    PrintQueue_Free(work->printQueue);
}

// The first of the party's icons, and the first of the bar's
static const CellActorSetup sReportActorSetups[2] = {
    { 40, 104, 0, 0, 0 },
    { 74, 180, 0, 0, 0 },
};

static void Report_CreateActors(ReportScreen *work) {
    PokemonParty *party = GameData_GetParty(GSYS_GetGameData(work->gsys));
    u32 count = PokemonParty_GetPkmCount(party);
    ArcTool *arc;
    CellActorSetup setup;
    u32 i;

    work->actorUnit = CellActorUnit_Create(REPORT_ACTOR_MAX, 0, work->heapId);

    arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEICON, work->heapId);
    for (i = 0; i < count; i++) {
        work->chars[i] = CellActorSystem_LoadChars(
            arc, PokemonIcon_GetFileOfPkm(PokemonParty_ToBoxPkm(PokemonParty_GetPkm(party, i))), FALSE,
            CELL_ACTOR_VRAM_SUB, work->heapId);
    }
    work->palettes[0] =
        CellActorSystem_LoadPlttEx(arc, PokemonIcon_GetPaletteFile(), CELL_ACTOR_VRAM_SUB, 0, work->heapId);
    work->cellAnims[0] =
        CellActorSystem_LoadCellAnims(arc, PokemonIcon_GetCellFile_Main(), getOBJTileMapping_MainEng(), work->heapId);
    GFL_ArcToolFree(arc);

    arc = GFL_ArcSystemCreateFileHandle(ARCID_REPORT, work->heapId);
    work->chars[REPORT_BAR_FIRST] = CellActorSystem_LoadChars(arc, 4, TRUE, CELL_ACTOR_VRAM_SUB, work->heapId);
    work->palettes[1] = CellActorSystem_LoadPlttRange(arc, 5, CELL_ACTOR_VRAM_SUB, 0x60, 0, 1, work->heapId);
    work->cellAnims[1] = CellActorSystem_LoadCellAnims(arc, 6, 7, work->heapId);
    GFL_ArcToolFree(arc);

    setup = sReportActorSetups[0];
    for (i = 0; i < count; i++) {
        PartyPkm *pkm = PokemonParty_GetPkm(party, i);

        work->actors[i] = CellActor_Create(work->actorUnit, work->chars[i], work->palettes[0], work->cellAnims[0],
                                           &setup, CELL_ACTOR_SURFACE_SUB, work->heapId);
        CellActor_SetVisible(work->actors[i], FALSE);
        setup.x += 32;
        CellActor_SetPalette(work->actors[i], PokemonIcon_GetPaletteOfPkm(PokemonParty_ToBoxPkm(pkm)), TRUE);
    }

    setup = sReportActorSetups[1];
    for (i = REPORT_BAR_FIRST; i <= REPORT_ACTOR_MAX - 1; i++) {
        work->actors[i] = CellActor_Create(work->actorUnit, work->chars[REPORT_BAR_FIRST], work->palettes[1],
                                           work->cellAnims[1], &setup, CELL_ACTOR_SURFACE_SUB, work->heapId);
        CellActor_SetVisible(work->actors[i], FALSE);
        setup.x += 12;
    }

    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void Report_FreeActors(ReportScreen *work) {
    PokemonParty *party = GameData_GetParty(GSYS_GetGameData(work->gsys));
    u32 i;

    for (i = 0; i < PokemonParty_GetPkmCount(party); i++) {
        CellActor_Delete(work->actors[i]);
        CellActorSystem_FreeChars(work->chars[i]);
    }
    for (i = REPORT_BAR_FIRST; i <= REPORT_ACTOR_MAX - 1; i++) {
        CellActor_Delete(work->actors[i]);
    }
    CellActorSystem_FreeChars(work->chars[REPORT_BAR_FIRST]);
    CellActorSystem_FreePltt(work->palettes[0]);
    CellActorSystem_FreePltt(work->palettes[1]);
    CellActorSystem_FreeCellAnims(work->cellAnims[0]);
    CellActorSystem_FreeCellAnims(work->cellAnims[1]);
    CellActorUnit_Delete(work->actorUnit);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, FALSE);
}

// Shows one of the bar's icons, from the start of its animation
static void Report_ShowBarIcon(ReportScreen *work, int index) {
    CellActor_SetAnimTime(work->actors[REPORT_BAR_FIRST + index], 0);
    CellActor_SetSequence(work->actors[REPORT_BAR_FIRST + index], 1);
    CellActor_SetAutoAnim(work->actors[REPORT_BAR_FIRST + index], TRUE);
}

static void Report_FillBar(ReportScreen *work) {
    int i;

    for (i = 0; i < REPORT_BAR_COUNT; i++) {
        Report_ShowBarIcon(work, i);
    }
}

// Fills the bar as the save is written, an icon at most every REPORT_BAR_WAIT frames, and all at once when it hasn't
// moved for REPORT_BAR_TIMEOUT frames
static void Report_VBlank(TCB *tcb, void *data) {
    ReportScreen *work = data;
    u32 written;

    if (work->barActive) {
        written = SaveControl_GetBytesWritten(work->save) << 8;
        if (work->barWait != REPORT_BAR_WAIT) {
            work->barWait++;
        }
        if (written >= work->barThreshold && work->barWait == REPORT_BAR_WAIT && work->barCount < REPORT_BAR_COUNT) {
            work->barThreshold += work->barStep;
            work->barWait = 0;
            Report_ShowBarIcon(work, work->barCount);
            work->barCount++;
        }
        if (work->barCount == work->lastBarCount) {
            work->stallFrames++;
        } else {
            work->lastBarCount = work->barCount;
            work->stallFrames = 0;
        }
        if (work->stallFrames >= REPORT_BAR_TIMEOUT) {
            Report_FillBar(work);
            work->barCount = REPORT_BAR_COUNT;
        }
        CellActorSystem_Draw();
        CellActorSystem_VBlank();
    }
}
