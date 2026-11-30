// The ROM names this file field_place_name.c.
// Names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0).
// Additional helper and table names are our descriptive guesses.
#include "types.h"
#include "constants/arc.h"
#include "constants/places.h"
#include "constants/text_banks.h"
#include "constants/version.h"
#include "field/map/map.h"
#include "field/menu/menu_message_bg.h"
#include "field/menu/menu_place_name_letter.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "system/game/game_data.h"
#include "system/game/game_field_event.h"
#include "system/game/game_system.h"
#include "system/game/game_version.h"
#include "system/join_avenue/join_avenue_data.h"
#include "system/save_data/save_data_player.h"
#include "system/save_data/save_data_save_control.h"
#include "system/ui/ui_bmp_oam.h"
#include "system/ui/ui_print_system.h"
#include "system/zone/zone_data.h"

// The banner's modes: waiting for a request, loading the name and the window, sliding the letters in, showing them,
// and sliding them out
enum {
    PLACE_NAME_MODE_IDLE,
    PLACE_NAME_MODE_PREPARE,
    PLACE_NAME_MODE_FADE_IN,
    PLACE_NAME_MODE_FADE_IN_WAIT,
    PLACE_NAME_MODE_LETTERS_LAUNCH,
    PLACE_NAME_MODE_LETTERS_LAND,
    PLACE_NAME_MODE_FADE_OUT,
};

// The steps of PLACE_NAME_MODE_PREPARE, a frame each: the name, a frame's wait, the window's screen, palette, chars
// and screen, its BG and window planes, then the letters, which it waits for
enum {
    PLACE_NAME_PREPARE_LOAD_MESSAGE,
    PLACE_NAME_PREPARE_WAIT,
    PLACE_NAME_PREPARE_CLEAR_SCREEN,
    PLACE_NAME_PREPARE_PALETTE,
    PLACE_NAME_PREPARE_CHARS,
    PLACE_NAME_PREPARE_SCREEN,
    PLACE_NAME_PREPARE_WINDOW,
    PLACE_NAME_PREPARE_LETTERS,
    PLACE_NAME_PREPARE_WAIT_LETTERS,
};

// The steps of the modes that start something and then wait for it
enum {
    PLACE_NAME_STEP_START,
    PLACE_NAME_STEP_WAIT,
};

// The place names the message bank has: a zone's past them shows none
#define PLACE_NAME_COUNT 154

// The place name banner of the field
struct PlaceName {
    GameSystem *gsys;
    GameData *gameData;
    PrintQueue *printQueue;
    u16 heapId;
    ArcTool *arc;
    MessageData *messageData;
    Font *font;
    StringBuf *name;
    u8 charCount;
    u8 season;
    u16 shownZoneId;
    u32 charPosition;
    u32 chars;
    u32 cellAnims;
    u32 palettes[2];
    BmpOamSystem *bmpOam;
    CellActorUnit *cellActorUnit;
    CellActorRenderer *renderer;
    u32 mode;
    u8 state;
    u16 timer;
    u16 previousZoneId;
    u16 requestZoneId;
    u32 requested;
    u32 forced;
    PlaceNameLetter *objects[2];
    void *paletteFile;
    NNSG2dPaletteData *paletteData;
    void *screenFile;
    NNSG2dScreenData *screenData;
    void *charFile;
    NNSG2dCharacterData *charData;
};

BOOL isGameVerWhite2(void);
void endColorBlending(PlaceName *work);
void PlaceName_SetupWindow(PlaceName *work);
void PlaceName_ReleaseWindow(PlaceName *work);
void PlaceName_ResetWindow(PlaceName *work);
void PlaceName_LoadPaletteFile(PlaceName *work, u32 fileId);
void PlaceName_FreePaletteFile(PlaceName *work);
void PlaceName_TransferPalette(PlaceName *work);
void PlaceName_LoadCharFile(PlaceName *work, u32 fileId);
void PlaceName_FreeCharFile(PlaceName *work);
void PlaceName_TransferChars(PlaceName *work);
void PlaceName_LoadScreenFile(PlaceName *work, u32 fileId);
void PlaceName_FreeScreenFile(PlaceName *work);
void PlaceName_TransferScreen(PlaceName *work);
void PlaceName_AllocBgChars(PlaceName *work);
void PlaceName_FreeBgChars(PlaceName *work);
void PlaceName_CreateRenderer(PlaceName *work);
void PlaceName_FreeRenderer(PlaceName *work);
void PlaceName_LoadCellActorResources(PlaceName *work);
void PlaceName_FreeCellActorResources(PlaceName *work);
void PlaceName_CreateCellActorUnit(PlaceName *work);
void PlaceName_FreeCellActorUnit(PlaceName *work);
void PlaceName_SetCellActorUnitRenderer(PlaceName *work, u32 index);
void PlaceName_CreateArchive(PlaceName *work);
void PlaceName_FreeArchive(PlaceName *work);
void PlaceName_CreateLetters(PlaceName *work);
void PlaceName_FreeLetters(PlaceName *work);
void PlaceName_SetupLetters(PlaceName *work);
void PlaceName_HideLetters(PlaceName *work);
void PlaceName_UpdateLetters(PlaceName *work);
BOOL PlaceName_IsAllSpawned(PlaceName *work);
void PlaceName_SlideInLetters(PlaceName *work);
void PlaceName_SlideOutLetters(PlaceName *work);
void PlaceName_CreateBmpOam(PlaceName *work);
void PlaceName_FreeBmpOam(PlaceName *work);
void PlaceName_RequestForceShow(PlaceName *work);
void PlaceName_ClearForceShowRequest(PlaceName *work);
u32 PlaceName_GetZoneChangeRequest(PlaceName *work);
void PlaceName_SetZoneChangeRequest(PlaceName *work);
void PlaceName_ClearZoneChangeRequest(PlaceName *work);
u32 PlaceName_GetForceShowRequest(PlaceName *work);
BOOL IsLocNameIdxChanged(PlaceName *work);
void PlaceName_LoadMessage(PlaceName *work);
void PlaceName_SetState(PlaceName *work, u32 mode);
void PlaceName_Interrupt(PlaceName *work);
void PlaceName_StateIdle(PlaceName *work);
void PlaceName_StatePrepare(PlaceName *work);
void PlaceName_StateFadeIn(PlaceName *work);
void PlaceName_StateFadeInWait(PlaceName *work);
void PlaceName_StateLettersLaunch(PlaceName *work);
void PlaceName_StateLettersLand(PlaceName *work);
void PlaceName_StateFadeOut(PlaceName *work);
void PlaceName_DrawIdle(PlaceName *work);
void PlaceName_DrawPrepare(PlaceName *work);
void __endColorBlending(PlaceName *work);
void PlaceName_DrawFadeInWait(PlaceName *work);
void PlaceName_DrawLettersLaunch(PlaceName *work);
void PlaceName_DrawLettersLand(PlaceName *work);
void _endColorBlending(PlaceName *work);
PlaceName *FieldPlaceName_Alloc(HeapID heapId);
void PlaceName_InitWork(PlaceName *work, GameSystem *gsys);
void PlaceName_FreeWork(PlaceName *work);
void PlaceName_CreatePrintQueue(PlaceName *work);
void PlaceName_CreateMessageData(PlaceName *work);
void PlaceName_CreateName(PlaceName *work);
void PlaceName_FreePrintQueue(PlaceName *work);
void PlaceName_FreeMessageData(PlaceName *work);
void PlaceName_FreeName(PlaceName *work);
HeapID FieldPlaceName_GetHeapID(PlaceName *work);
ArcTool *FieldPlaceName_GetArc(PlaceName *work);
Font *PlaceName_GetFont(PlaceName *work);
void PlaceName_SetHeapID(PlaceName *work, HeapID heapId);
void PlaceName_SetFont(PlaceName *work, Font *font);
void PlaceName_SetMode(PlaceName *work, u32 mode);
u32 PlaceName_GetMode(PlaceName *work);
void PlaceName_ResetTimer(PlaceName *work);
void PlaceName_IncrementTimer(PlaceName *work);
u8 PlaceName_GetState(PlaceName *work);
void PlaceName_ResetState(PlaceName *work);
void PlaceName_NextState(PlaceName *work);
void PlaceName_LoadZoneFromSave(PlaceName *work);
void PlaceName_SaveZoneToSave(PlaceName *work);
u16 PlaceName_GetRequestZoneID(PlaceName *work);
void SetPlaceNameDisplayZone(PlaceName *work, u16 zoneId);
StringBuf *PlaceName_GetName(PlaceName *work);
BOOL CheckPopupPlaceNameDisplayAuto(u16 zoneId, BOOL continued);

static const CellActorSurfaceSetup sPlaceNameSurfaceSetup = { 0, 0, 256, 192, 0, 1 };

static const BGSetup sPlaceNameBGSetup = { 0, 0, 0x800, 0, 1, 0, 2, 1, 0x8000, 0, 1, 0, 0 };

BOOL isGameVerWhite2(void) {
    if (getGameVersion() == VERSION_WHITE2) {
        return TRUE;
    }
    return FALSE;
}

PlaceName *FieldPlaceName_Create(GameSystem *gsys, HeapID heapId, FieldMessageBG *messageBGSystem) {
    PlaceName *work = FieldPlaceName_Alloc(heapId);
    PlaceName_InitWork(work, gsys);
    PlaceName_LoadZoneFromSave(work);
    PlaceName_CreateArchive(work);
    PlaceName_CreatePrintQueue(work);
    PlaceName_CreateMessageData(work);
    PlaceName_CreateName(work);
    PlaceName_SetHeapID(work, heapId);
    PlaceName_SetFont(work, MessageBGPrinter_GetFont(messageBGSystem));
    PlaceName_CreateRenderer(work);
    PlaceName_LoadCellActorResources(work);
    PlaceName_CreateCellActorUnit(work);
    PlaceName_SetCellActorUnitRenderer(work, 0);
    PlaceName_CreateBmpOam(work);
    PlaceName_CreateLetters(work);
    GFL_BGSystemCreateBG(3, &sPlaceNameBGSetup, BGMODE_TEXT);
    if (isGameVerWhite2()) {
        PlaceName_LoadPaletteFile(work, 4);
        PlaceName_LoadCharFile(work, 3);
        PlaceName_LoadScreenFile(work, 5);
    } else {
        PlaceName_LoadPaletteFile(work, 1);
        PlaceName_LoadCharFile(work, 0);
        PlaceName_LoadScreenFile(work, 2);
    }
    PlaceName_AllocBgChars(work);
    PlaceName_SetState(work, PLACE_NAME_MODE_IDLE);
    return work;
}

void FieldPlaceName_Free(PlaceName *work) {
    PlaceName_SaveZoneToSave(work);
    PlaceName_FreeScreenFile(work);
    PlaceName_FreeCharFile(work);
    PlaceName_FreePaletteFile(work);
    PlaceName_FreeLetters(work);
    PlaceName_FreeName(work);
    PlaceName_FreeBmpOam(work);
    PlaceName_FreeCellActorUnit(work);
    PlaceName_FreeCellActorResources(work);
    PlaceName_FreeRenderer(work);
    PlaceName_FreePrintQueue(work);
    PlaceName_FreeMessageData(work);
    PlaceName_FreeBgChars(work);
    PlaceName_FreeArchive(work);
    GFL_BGSystemReleaseBG(3);
    PlaceName_FreeWork(work);
}

void PlaceName_Main(PlaceName *work) {
    PlaceName_IncrementTimer(work);
    switch (PlaceName_GetMode(work)) {
    case PLACE_NAME_MODE_IDLE:
        PlaceName_StateIdle(work);
        break;
    case PLACE_NAME_MODE_PREPARE:
        PlaceName_StatePrepare(work);
        break;
    case PLACE_NAME_MODE_FADE_IN:
        PlaceName_StateFadeIn(work);
        break;
    case PLACE_NAME_MODE_FADE_IN_WAIT:
        PlaceName_StateFadeInWait(work);
        break;
    case PLACE_NAME_MODE_LETTERS_LAUNCH:
        PlaceName_StateLettersLaunch(work);
        break;
    case PLACE_NAME_MODE_LETTERS_LAND:
        PlaceName_StateLettersLand(work);
        break;
    case PLACE_NAME_MODE_FADE_OUT:
        PlaceName_StateFadeOut(work);
        break;
    }
    PlaceName_UpdateLetters(work);
}

void PlaceName_Draw(PlaceName *work) {
    switch (PlaceName_GetMode(work)) {
    case PLACE_NAME_MODE_IDLE:
        PlaceName_DrawIdle(work);
        break;
    case PLACE_NAME_MODE_PREPARE:
        PlaceName_DrawPrepare(work);
        break;
    case PLACE_NAME_MODE_FADE_IN:
        __endColorBlending(work);
        break;
    case PLACE_NAME_MODE_FADE_IN_WAIT:
        PlaceName_DrawFadeInWait(work);
        break;
    case PLACE_NAME_MODE_LETTERS_LAUNCH:
        PlaceName_DrawLettersLaunch(work);
        break;
    case PLACE_NAME_MODE_LETTERS_LAND:
        PlaceName_DrawLettersLand(work);
        break;
    case PLACE_NAME_MODE_FADE_OUT:
        _endColorBlending(work);
        break;
    }
    PrintQueue_Main(work->printQueue);
}

void PlaceName_OnZoneChange(PlaceName *work, s32 zoneId) {
    SetPlaceNameDisplayZone(work, zoneId);
    if (CheckPopupPlaceNameDisplayAuto(zoneId, FALSE)) {
        PlaceName_Interrupt(work);
        PlaceName_SetZoneChangeRequest(work);
    }
}

void PlaceName_ShowForZone(PlaceName *work, u32 zoneId) {
    SetPlaceNameDisplayZone(work, zoneId);
    if (CheckPopupPlaceNameDisplayAuto(zoneId, FALSE)) {
        PlaceName_Interrupt(work);
        PlaceName_RequestForceShow(work);
    }
}

void BeginContinuePlaceNameDisplay(PlaceName *work, s32 zoneId) {
    SetPlaceNameDisplayZone(work, zoneId);
    if (CheckPopupPlaceNameDisplayAuto(zoneId, TRUE)) {
        PlaceName_Interrupt(work);
        PlaceName_RequestForceShow(work);
    }
}

void BeginForcePlaceNameDisplay(PlaceName *work, s32 zoneId) {
    SetPlaceNameDisplayZone(work, zoneId);
    PlaceName_Interrupt(work);
    PlaceName_RequestForceShow(work);
}

void PlaceName_Cancel(PlaceName *work) {
    PlaceName_SetState(work, PLACE_NAME_MODE_IDLE);
    PlaceName_ClearZoneChangeRequest(work);
    PlaceName_ClearForceShowRequest(work);
}

void PlaceName_RestoreWindow(PlaceName *work) {
    PlaceName_ResetWindow(work);
}

void endColorBlending(PlaceName *work) {
    G2_BlendNone();
}

void PlaceName_SetupWindow(PlaceName *work) {
    PlaceName_TransferPalette(work);
    PlaceName_AllocBgChars(work);
    GFL_BGSystemSetBGPriority(3, 1);
    GFL_BGSystemSetBGEnabled(3, 0);
    endColorBlending(work);
}

void PlaceName_ReleaseWindow(PlaceName *work) {
    GFL_BGSystemClearBG(3);
    PlaceName_FreeBgChars(work);
}

void PlaceName_ResetWindow(PlaceName *work) {
    PlaceName_ReleaseWindow(work);
    PlaceName_SetupWindow(work);
}

void PlaceName_LoadPaletteFile(PlaceName *work, u32 fileId) {
    HeapID heapId = FieldPlaceName_GetHeapID(work);
    work->paletteFile = GFL_G2DIOReadNCLRArc(FieldPlaceName_GetArc(work), fileId, &work->paletteData, heapId);
}

void PlaceName_FreePaletteFile(PlaceName *work) {
    if (work->paletteFile != NULL) {
        GFL_HeapFree(work->paletteFile);
        work->paletteFile = NULL;
        work->paletteData = NULL;
    }
}

void PlaceName_TransferPalette(PlaceName *work) {
    GFL_BGSystemUploadStdPalette(3, work->paletteData->pRawData, 0x20, 0);
}

void PlaceName_LoadCharFile(PlaceName *work, u32 fileId) {
    HeapID heapId = FieldPlaceName_GetHeapID(work);
    work->charFile = GFL_G2DIOReadBGNCGRArc(FieldPlaceName_GetArc(work), fileId, FALSE, &work->charData, heapId);
}

void PlaceName_FreeCharFile(PlaceName *work) {
    if (work->charFile != NULL) {
        GFL_HeapFree(work->charFile);
        work->charFile = NULL;
        work->charData = NULL;
    }
}

void PlaceName_TransferChars(PlaceName *work) {
    GFL_BGSystemLoadChar(3, work->charData->pRawData, work->charData->szByte, 0);
}

void PlaceName_LoadScreenFile(PlaceName *work, u32 fileId) {
    HeapID heapId = FieldPlaceName_GetHeapID(work);
    work->screenFile = GFL_G2DIOReadNSCRArc(FieldPlaceName_GetArc(work), fileId, FALSE, &work->screenData, heapId);
}

void PlaceName_FreeScreenFile(PlaceName *work) {
    if (work->screenFile != NULL) {
        GFL_HeapFree(work->screenFile);
        work->screenFile = NULL;
        work->screenData = NULL;
    }
}

void PlaceName_TransferScreen(PlaceName *work) {
    GFL_BGSystemBufferScript(3, work->screenData->rawData, work->screenData->szByte, 0);
    GFL_BGSystemQueueScriptLoad(3);
}

void PlaceName_AllocBgChars(PlaceName *work) {
    if (work->charPosition == (u32)-1) {
        work->charPosition = GFL_BGSystemAllocChar(3, 0x20, 0);
    }
}

void PlaceName_FreeBgChars(PlaceName *work) {
    if (work->charPosition != (u32)-1) {
        GFL_BGSystemFreeCharMemory(3, work->charPosition, 0x20);
        work->charPosition = -1;
    }
}

void PlaceName_CreateRenderer(PlaceName *work) {
    work->renderer = CellActorRenderer_Create(&sPlaceNameSurfaceSetup, 1, work->heapId);
}

void PlaceName_FreeRenderer(PlaceName *work) {
    if (work->renderer != NULL) {
        CellActorRenderer_Delete(work->renderer);
        work->renderer = NULL;
    }
}

void PlaceName_LoadCellActorResources(PlaceName *work) {
    HeapID heapId = FieldPlaceName_GetHeapID(work);
    ArcTool *arc = FieldPlaceName_GetArc(work);
    work->palettes[0] = CellActorSystem_LoadPlttRange(arc, 10, 0, 0x20, 0, 1, heapId);
    work->palettes[1] = CellActorSystem_LoadPlttRange(arc, 9, 0, 0x80, 0, 1, heapId);
    work->chars = CellActorSystem_LoadChars(arc, 8, 0, 0, heapId);
    work->cellAnims = CellActorSystem_LoadCellAnims(arc, 7, 6, heapId);
}

void PlaceName_FreeCellActorResources(PlaceName *work) {
    int i;
    CellActorSystem_FreeChars(work->chars);
    CellActorSystem_FreeCellAnims(work->cellAnims);
    for (i = 0; i < 2; i++) {
        CellActorSystem_FreePltt(work->palettes[i]);
    }
}

void PlaceName_CreateCellActorUnit(PlaceName *work) {
    work->cellActorUnit = CellActorUnit_Create(0x20, 1, FieldPlaceName_GetHeapID(work));
    CellActorUnit_SetActive(work->cellActorUnit, TRUE);
}

void PlaceName_FreeCellActorUnit(PlaceName *work) {
    CellActorUnit_Delete(work->cellActorUnit);
}

void PlaceName_SetCellActorUnitRenderer(PlaceName *work, u32 index) {
    if (work->renderer != NULL) {
        CellActorUnit_SetRenderer((&work->cellActorUnit)[index], work->renderer);
    }
}

void PlaceName_CreateArchive(PlaceName *work) {
    work->arc = GFL_ArcSystemCreateFileHandle(ARCID_FIELD_PLACE_NAME, FieldPlaceName_GetHeapID(work));
}

void PlaceName_FreeArchive(PlaceName *work) {
    if (work->arc != NULL) {
        GFL_ArcToolFree(work->arc);
        work->arc = NULL;
    }
}

void PlaceName_CreateLetters(PlaceName *work) {
    PlaceNameTextSetup text;
    PlaceNameFrameSetup frame;
    HeapID heapId;
    ArcTool *arc;

    MI_CpuFill8(&text, 0, sizeof(text));
    text.bmpOam = work->bmpOam;
    text.palette = work->palettes[0];
    text.printQueue = work->printQueue;
    heapId = FieldPlaceName_GetHeapID(work);
    arc = FieldPlaceName_GetArc(work);
    work->objects[0] = PlaceNameLetter_Create(heapId, PLACE_NAME_LETTER_TEXT, &text, work->cellActorUnit, arc, 0,
                                              work->palettes[0], work->chars, work->cellAnims);
    MI_CpuFill8(&frame, 0, sizeof(frame));
    frame.palette = work->palettes[1];
    frame.chars = work->chars;
    frame.cellAnims = work->cellAnims;
    heapId = FieldPlaceName_GetHeapID(work);
    arc = FieldPlaceName_GetArc(work);
    work->objects[1] = PlaceNameLetter_Create(heapId, PLACE_NAME_LETTER_FRAME, &frame, work->cellActorUnit, arc, 0,
                                              work->palettes[0], work->chars, work->cellAnims);
}

void PlaceName_FreeLetters(PlaceName *work) {
    int i;
    for (i = 0; i < 2; i++) {
        if (work->objects[i] != NULL) {
            PlaceNameLetter_Delete(work->objects[i]);
            work->objects[i] = NULL;
        }
    }
}

void PlaceName_SetupLetters(PlaceName *work) {
    PlaceNameTextParam text;
    u32 season;

    MI_CpuFill8(&text, 0, sizeof(text));
    text.font = PlaceName_GetFont(work);
    text.zoneId = work->shownZoneId;
    text.name = PlaceName_GetName(work);
    PlaceNameLetter_SetParam(work->objects[0], &text);
    MI_CpuFill8(&season, 0, sizeof(season));
    season = work->season;
    PlaceNameLetter_SetParam(work->objects[1], &season);
}

void PlaceName_HideLetters(PlaceName *work) {
    int i;
    for (i = 0; i < 2; i++) {
        PlaceNameLetter_Hide(work->objects[i]);
    }
    GFL_BGSystemSetBGEnabled(3, 0);
}

void PlaceName_UpdateLetters(PlaceName *work) {
    int i;
    for (i = 0; i < 2; i++) {
        PlaceNameLetter_Update(work->objects[i]);
    }
}

BOOL PlaceName_IsAllSpawned(PlaceName *work) {
    BOOL done = TRUE;
    int i;
    for (i = 0; i < 2; i++) {
        if (!PlaceNameLetter_IsFinished(work->objects[i])) {
            done = FALSE;
            break;
        }
    }
    return done;
}

void PlaceName_SlideInLetters(PlaceName *work) {
    int i;
    for (i = 0; i < 2; i++) {
        PlaceNameLetter_SlideIn(work->objects[i], work->timer, 10);
    }
}

void PlaceName_SlideOutLetters(PlaceName *work) {
    int i;
    for (i = 0; i < 2; i++) {
        PlaceNameLetter_SlideOut(work->objects[i], 0, 12);
    }
}

void PlaceName_CreateBmpOam(PlaceName *work) {
    work->bmpOam = BmpOam_Init(FieldPlaceName_GetHeapID(work), work->cellActorUnit);
}

void PlaceName_FreeBmpOam(PlaceName *work) {
    if (work->bmpOam != NULL) {
        BmpOam_Exit(work->bmpOam);
        work->bmpOam = NULL;
    }
}

void PlaceName_RequestForceShow(PlaceName *work) {
    work->forced = TRUE;
}

void PlaceName_ClearForceShowRequest(PlaceName *work) {
    work->forced = FALSE;
}

u32 PlaceName_GetZoneChangeRequest(PlaceName *work) {
    return work->requested;
}

void PlaceName_SetZoneChangeRequest(PlaceName *work) {
    work->requested = TRUE;
}

void PlaceName_ClearZoneChangeRequest(PlaceName *work) {
    work->requested = FALSE;
}

u32 PlaceName_GetForceShowRequest(PlaceName *work) {
    return work->forced;
}

BOOL IsLocNameIdxChanged(PlaceName *work) {
    u16 prev = ZoneData_GetPlaceNameID(work->previousZoneId);
    u16 req = ZoneData_GetPlaceNameID(work->requestZoneId);
    if (prev != req) {
        return TRUE;
    }
    return FALSE;
}

void PlaceName_LoadMessage(PlaceName *work) {
    u16 zoneId = PlaceName_GetRequestZoneID(work);
    u16 nameId = ZoneData_GetPlaceNameID(zoneId);
    if (nameId >= PLACE_NAME_COUNT) {
        nameId = PLACE_NONE;
    }
    if (nameId == PLACE_NONE) {
        PlaceName_Cancel(work);
        return;
    }
    if (IsZoneJoinAvenue(zoneId)) {
        GFL_StringBufLoadString(
            work->name, (const u16 *)JoinAvenue_GetParam(
                            JoinAvenue_GetInfo(SaveControl_GetJoinAvenue(GameData_GetSaveControl(work->gameData))),
                            JOIN_AVENUE_INFO_NAME, 0));
    } else {
        GFL_MessageDataLoadStringBuffer(work->messageData, nameId, work->name);
    }
    work->season = GameData_GetSeason(work->gameData);
    work->charCount = GFL_StringBufGetCharCount(work->name);
    work->shownZoneId = zoneId;
}

void PlaceName_SetState(PlaceName *work, u32 mode) {
    PlaceName_SetMode(work, mode);
    PlaceName_ResetTimer(work);
    PlaceName_ResetState(work);
    if (mode == PLACE_NAME_MODE_IDLE) {
        PlaceName_HideLetters(work);
        GX_SetVisibleWnd(GX_WNDMASK_NONE);
    }
}

void PlaceName_Interrupt(PlaceName *work) {
    u32 mode;
    s32 timer;
    switch (work->mode) {
    case PLACE_NAME_MODE_IDLE:
    case PLACE_NAME_MODE_FADE_OUT:
        return;
    case PLACE_NAME_MODE_FADE_IN_WAIT:
    case PLACE_NAME_MODE_LETTERS_LAUNCH:
    case PLACE_NAME_MODE_LETTERS_LAND:
        mode = PLACE_NAME_MODE_LETTERS_LAND;
        timer = 0;
        break;
    case PLACE_NAME_MODE_FADE_IN:
        mode = PLACE_NAME_MODE_LETTERS_LAND;
        timer = 12.0f * (1.0f - work->timer / 10.0f);
        break;
    case PLACE_NAME_MODE_PREPARE:
        mode = PLACE_NAME_MODE_IDLE;
        timer = 0;
        break;
    }
    PlaceName_SetState(work, mode);
    work->timer = timer;
}

void PlaceName_StateIdle(PlaceName *work) {
    BOOL start = FALSE;
    if (PlaceName_GetForceShowRequest(work)) {
        start = TRUE;
        PlaceName_ClearForceShowRequest(work);
    } else if (PlaceName_GetZoneChangeRequest(work)) {
        if (IsLocNameIdxChanged(work)) {
            start = TRUE;
        }
        PlaceName_ClearZoneChangeRequest(work);
    }
    if (start) {
        PlaceName_SetState(work, PLACE_NAME_MODE_PREPARE);
    }
}

void PlaceName_StatePrepare(PlaceName *work) {
    switch (PlaceName_GetState(work)) {
    case PLACE_NAME_PREPARE_LOAD_MESSAGE:
        PlaceName_LoadMessage(work);
        PlaceName_NextState(work);
        break;
    case PLACE_NAME_PREPARE_WAIT:
        PlaceName_NextState(work);
        break;
    case PLACE_NAME_PREPARE_CLEAR_SCREEN:
        GFL_BGSystemClearScript(3);
        PlaceName_NextState(work);
        break;
    case PLACE_NAME_PREPARE_PALETTE:
        PlaceName_TransferPalette(work);
        PlaceName_NextState(work);
        break;
    case PLACE_NAME_PREPARE_CHARS:
        PlaceName_TransferChars(work);
        PlaceName_NextState(work);
        break;
    case PLACE_NAME_PREPARE_SCREEN:
        PlaceName_TransferScreen(work);
        PlaceName_NextState(work);
        break;
    case PLACE_NAME_PREPARE_WINDOW:
        GFL_BGSystemSetBGPriority(3, 1);
        GFL_BGSystemSetBGEnabled(3, 0);
        endColorBlending(work);
        GX_SetVisibleWnd(GX_WNDMASK_OW);
        G2_SetWndOBJInsidePlane(GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 |
                                    GX_WND_PLANEMASK_BG3 | GX_WND_PLANEMASK_OBJ,
                                TRUE);
        G2_SetWndOutsidePlane(GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 | GX_WND_PLANEMASK_OBJ,
                              TRUE);
        PlaceName_NextState(work);
        break;
    case PLACE_NAME_PREPARE_LETTERS:
        PlaceName_SetupLetters(work);
        PlaceName_NextState(work);
        break;
    case PLACE_NAME_PREPARE_WAIT_LETTERS:
        if (PlaceName_IsAllSpawned(work)) {
            PlaceName_SetState(work, PLACE_NAME_MODE_FADE_IN);
        }
        break;
    }
}

void PlaceName_StateFadeIn(PlaceName *work) {
    switch (PlaceName_GetState(work)) {
    case PLACE_NAME_STEP_START:
        __endColorBlending(work);
        GFL_BGSystemSetBGEnabled(3, 1);
        PlaceName_SlideInLetters(work);
        PlaceName_NextState(work);
        break;
    case PLACE_NAME_STEP_WAIT:
        if (work->timer > 10 && PlaceName_IsAllSpawned(work)) {
            PlaceName_SetState(work, PLACE_NAME_MODE_FADE_IN_WAIT);
        }
        break;
    }
}

void PlaceName_StateFadeInWait(PlaceName *work) {
    if (work->timer > 30) {
        PlaceName_SetState(work, PLACE_NAME_MODE_LETTERS_LAUNCH);
    }
}

void PlaceName_StateLettersLaunch(PlaceName *work) {
    switch (PlaceName_GetState(work)) {
    case PLACE_NAME_STEP_START:
        PlaceName_NextState(work);
        break;
    case PLACE_NAME_STEP_WAIT:
        PlaceName_SetState(work, PLACE_NAME_MODE_LETTERS_LAND);
        break;
    }
}

void PlaceName_StateLettersLand(PlaceName *work) {
    switch (PlaceName_GetState(work)) {
    case PLACE_NAME_STEP_START:
        PlaceName_SlideOutLetters(work);
        PlaceName_NextState(work);
        break;
    case PLACE_NAME_STEP_WAIT:
        if (work->timer > 12 && PlaceName_IsAllSpawned(work)) {
            PlaceName_SetState(work, PLACE_NAME_MODE_FADE_OUT);
        }
        break;
    }
}

void PlaceName_StateFadeOut(PlaceName *work) {
    if (work->timer > 5) {
        PlaceName_SetState(work, PLACE_NAME_MODE_IDLE);
        PlaceName_HideLetters(work);
    }
}

void PlaceName_DrawIdle(PlaceName *work) {
}

void PlaceName_DrawPrepare(PlaceName *work) {
}

void __endColorBlending(PlaceName *work) {
    endColorBlending(work);
}

void PlaceName_DrawFadeInWait(PlaceName *work) {
}

void PlaceName_DrawLettersLaunch(PlaceName *work) {
}

void PlaceName_DrawLettersLand(PlaceName *work) {
}

void _endColorBlending(PlaceName *work) {
    endColorBlending(work);
}

PlaceName *FieldPlaceName_Alloc(HeapID heapId) {
    return GFL_HeapAllocate(heapId, sizeof(PlaceName), TRUE, "field_place_name.c", 1927);
}

void PlaceName_InitWork(PlaceName *work, GameSystem *gsys) {
    MI_CpuFill8(work, 0, sizeof(PlaceName));
    work->gsys = gsys;
    work->gameData = GSYS_GetGameData(gsys);
    work->charPosition = -1;
    work->forced = 0;
    work->requested = 0;
    // The banner starts from no zone, before the save's is loaded
    work->previousZoneId = ZONE_MAX;
    work->requestZoneId = ZONE_MAX;
}

void PlaceName_FreeWork(PlaceName *work) {
    GFL_HeapFree(work);
}

void PlaceName_CreatePrintQueue(PlaceName *work) {
    work->printQueue = PrintQueue_CreateDefault(FieldPlaceName_GetHeapID(work));
    PrintQueue_SetQueueAlways(work->printQueue, TRUE);
}

void PlaceName_CreateMessageData(PlaceName *work) {
    work->messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_PLACE_NAMES, FieldPlaceName_GetHeapID(work));
}

void PlaceName_CreateName(PlaceName *work) {
    work->name = GFL_StringBufCreate(0x1d, FieldPlaceName_GetHeapID(work));
}

void PlaceName_FreePrintQueue(PlaceName *work) {
    if (work->printQueue != NULL) {
        PrintQueue_Free(work->printQueue);
        work->printQueue = NULL;
    }
}

void PlaceName_FreeMessageData(PlaceName *work) {
    if (work->messageData != NULL) {
        GFL_MessageDataFree(work->messageData);
        work->messageData = NULL;
    }
}

void PlaceName_FreeName(PlaceName *work) {
    if (work->name != NULL) {
        GFL_StringBufFree(work->name);
        work->name = NULL;
    }
}

HeapID FieldPlaceName_GetHeapID(PlaceName *work) {
    return work->heapId;
}

ArcTool *FieldPlaceName_GetArc(PlaceName *work) {
    return work->arc;
}

Font *PlaceName_GetFont(PlaceName *work) {
    return work->font;
}

void PlaceName_SetHeapID(PlaceName *work, HeapID heapId) {
    work->heapId = heapId;
}

void PlaceName_SetFont(PlaceName *work, Font *font) {
    work->font = font;
}

void PlaceName_SetMode(PlaceName *work, u32 mode) {
    work->mode = mode;
}

u32 PlaceName_GetMode(PlaceName *work) {
    return work->mode;
}

void PlaceName_ResetTimer(PlaceName *work) {
    work->timer = 0;
}

void PlaceName_IncrementTimer(PlaceName *work) {
    work->timer++;
}

u8 PlaceName_GetState(PlaceName *work) {
    return work->state;
}

void PlaceName_ResetState(PlaceName *work) {
    work->state = 0;
}

void PlaceName_NextState(PlaceName *work) {
    work->state++;
}

void PlaceName_LoadZoneFromSave(PlaceName *work) {
    work->requestZoneId =
        PlayerSave_GetPlaceNameZoneID(SaveControl_GetPlayerSave(GameData_GetSaveControl(GSYS_GetGameData(work->gsys))));
}

void PlaceName_SaveZoneToSave(PlaceName *work) {
    PlayerSave_SetPlaceNameZoneID(SaveControl_GetPlayerSave(GameData_GetSaveControl(GSYS_GetGameData(work->gsys))),
                                  work->requestZoneId);
}

u16 PlaceName_GetRequestZoneID(PlaceName *work) {
    return work->requestZoneId;
}

void SetPlaceNameDisplayZone(PlaceName *work, u16 zoneId) {
    work->previousZoneId = work->requestZoneId;
    work->requestZoneId = zoneId;
}

StringBuf *PlaceName_GetName(PlaceName *work) {
    return work->name;
}

BOOL CheckPopupPlaceNameDisplayAuto(u16 zoneId, BOOL continued) {
    switch (GetZoneLocNameDisplayType(zoneId)) {
    case PLACE_NAME_DISPLAY_NEVER:
        return FALSE;
    case PLACE_NAME_DISPLAY_ALWAYS:
        return TRUE;
    case PLACE_NAME_DISPLAY_ON_CONTINUE:
        return continued;
    case PLACE_NAME_DISPLAY_NOT_ON_CONTINUE:
        if (continued) {
            return FALSE;
        }
        return TRUE;
    default:
        return FALSE;
    }
}
