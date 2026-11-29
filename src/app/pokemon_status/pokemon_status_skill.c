// The ROM names this file p_sta_skill.c.
#include "app/pokemon_status/pokemon_status_local.h"
#include "constants/arc.h"
#include "constants/moves.h"
#include "constants/pokemon.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/math.h"
#include "pml/pml_hm_check.h"
#include "pml/pml_move_tool.h"
#include "pml/pml_pokemon_party.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_hp_gauge.h"

// The summary screen's skill page: the stats and ability, and the moves as plates of sprites, with the details of the
// move picked, swapping two moves, and, when a new move is learned, picking the move to forget. The names of the
// fields and functions are guesses

#define SKILL_WINDOW_COUNT 13
// Four moves, and the move to learn
#define PLATE_COUNT 5
#define PLATE_NEW 4
#define CURSOR_NONE 0xff
#define SLOT_NONE 5

// What a plate's animation shows, added to its slot times PLATE_COUNT
enum {
    PLATE_ANIM_NORMAL,
    PLATE_ANIM_SELECTED,
    PLATE_ANIM_HELD,
};

typedef struct {
    u8 x;
    u8 y;
} PlatePosition;

// A move's plate: its frame and type icon, and the bitmap of its name and PP shown as sprites
typedef struct {
    u8 slot;
    BOOL isDirty;
    CellActor *plate;
    CellActor *typeIcon;
    GFLBitmap *bitmap;
    PokemonStatusOamActor *oam;
} SkillPlate;

struct PokemonStatusSkillWork {
    BOOL isShown;
    BOOL redrawStats;
    BOOL redrawDetail;
    // Not cleared when the work is allocated, so it is read before it is first set
    BOOL redrawMessage;
    BOOL isSwapPending;
    BOOL isSwapping;
    BOOL isConfirming;
    // Not cleared when the work is allocated, so it is read before it is first set
    BOOL isDragging;
    BOOL isExiting;
    BOOL forgetConfirmed;
    u8 exitTimer;
    u8 cursor;
    u8 swapSrc;
    u8 moveCount;
    u32 dragStartX;
    u32 dragStartY;
    PokemonStatusScreen screens[5];
    BmpWindow *windows[SKILL_WINDOW_COUNT];
    // The stats' frame, the move category, a cursor that is never shown, the held move and the touched move
    CellActor *actors[5];
    PokemonStatusOam *oam;
    GFLBitmap *forgetBitmap;
    PokemonStatusOamActor *forgetOam;
    SkillPlate plates[PLATE_COUNT];
};

static void PokemonStatusSkill_PrintStats(PokemonStatusWork *work, PokemonStatusSkillWork *skill);
static void PokemonStatusSkill_DrawStats(PokemonStatusWork *work, PokemonStatusSkillWork *skill);
static void PokemonStatusSkill_PrintDetail(PokemonStatusWork *work, PokemonStatusSkillWork *skill);
static void PokemonStatusSkill_DrawDetail(PokemonStatusWork *work, PokemonStatusSkillWork *skill);
static void PokemonStatusSkill_PrintStatValues(PokemonStatusWork *work, PokemonStatusSkillWork *skill);
static void PokemonStatusSkill_DrawHpBar(PokemonStatusWork *work, PokemonStatusSkillWork *skill);
static void PokemonStatusSkill_PrintMoveDetail(PokemonStatusWork *work, PokemonStatusSkillWork *skill);
static void PokemonStatusSkill_HandleInput(PokemonStatusWork *work, PokemonStatusSkillWork *skill);
static BOOL PokemonStatusSkill_HandleKeys(PokemonStatusWork *work, PokemonStatusSkillWork *skill);
static void PokemonStatusSkill_HandleTouch(PokemonStatusWork *work, PokemonStatusSkillWork *skill);
static BOOL PokemonStatusSkill_HandleForgetKeys(PokemonStatusWork *work, PokemonStatusSkillWork *skill);
static void PokemonStatusSkill_HandleForgetTouch(PokemonStatusWork *work, PokemonStatusSkillWork *skill);
static void PokemonStatusSkill_MoveCursor(PokemonStatusWork *work, PokemonStatusSkillWork *skill);
static void PokemonStatusSkill_SelectMove(PokemonStatusWork *work, PokemonStatusSkillWork *skill, u8 slot, BOOL force);
static void PokemonStatusSkill_SwapMoves(PokemonStatusWork *work, PokemonStatusSkillWork *skill, u8 slotA, u8 slotB);
static void PokemonStatusSkill_ShowForgetPrompt(PokemonStatusWork *work, PokemonStatusSkillWork *skill, BOOL show);
static void PokemonStatusSkill_ShowHmMessage(PokemonStatusWork *work, PokemonStatusSkillWork *skill, BOOL isHm);
static u16 PokemonStatusSkill_GetStatColor(PokemonStatusWork *work, PokemonStatusSkillWork *skill, u8 nature, u32 stat);
static void PokemonStatusSkill_CreatePlate(PokemonStatusWork *work, PokemonStatusSkillWork *skill, SkillPlate *plate,
                                           u8 slot);
static void PokemonStatusSkill_FreePlate(PokemonStatusWork *work, PokemonStatusSkillWork *skill, SkillPlate *plate);
static void PokemonStatusSkill_UpdatePlate(PokemonStatusWork *work, PokemonStatusSkillWork *skill, SkillPlate *plate);
static void PokemonStatusSkill_LoadPlate(PokemonStatusWork *work, PokemonStatusSkillWork *skill, SkillPlate *plate);
static void PokemonStatusSkill_DrawPlate(PokemonStatusWork *work, PokemonStatusSkillWork *skill, SkillPlate *plate);
static void PokemonStatusSkill_UnloadPlate(PokemonStatusWork *work, PokemonStatusSkillWork *skill, SkillPlate *plate);
static void PokemonStatusSkill_HidePlate(PokemonStatusWork *work, PokemonStatusSkillWork *skill, SkillPlate *plate);
static void PokemonStatusSkill_GetPlateRect(SkillPlate *plate, TouchRect *rect);
static void PokemonStatusSkill_GetPlatePosition(SkillPlate *plate, CellActorPosition *pos);
static void PokemonStatusSkill_SetPlateAnim(SkillPlate *plate, u32 anim);

// The Pokémon's move in a slot
static inline u32 PokemonStatusSkill_GetMove(PokemonStatusWork *work, u32 slot) {
    return PML_PkmGetParam(PokemonStatus_GetBoxPkm(work), PKM_PARAM_MOVE1 + slot, NULL);
}

static const PlatePosition sPlatePosition[PLATE_COUNT] = { { 1, 2 }, { 1, 6 }, { 1, 10 }, { 1, 14 }, { 1, 20 } };

static const PokemonStatusWindowSetup sSkillWindows[SKILL_WINDOW_COUNT] = {
    { 8, 4, 16, 2 },   { 17, 6, 6, 1 },  { 8, 7, 14, 2 },  { 8, 9, 14, 2 },  { 8, 11, 14, 2 },
    { 8, 13, 14, 2 },  { 8, 15, 14, 2 }, { 6, 18, 20, 6 }, { 10, 6, 14, 2 }, { 10, 8, 14, 2 },
    { 10, 10, 14, 2 }, { 1, 13, 30, 6 }, { 4, 20, 24, 4 },
};

PokemonStatusSkillWork *PokemonStatusSkill_Create(PokemonStatusWork *work) {
    PokemonStatusSkillWork *skill =
        GFL_HeapAllocate(work->heapId, sizeof(PokemonStatusSkillWork), FALSE, "p_sta_skill.c", 334);
    u8 i;

    skill->isShown = FALSE;
    skill->redrawStats = FALSE;
    skill->redrawDetail = FALSE;
    skill->isSwapPending = FALSE;
    skill->isSwapping = FALSE;
    skill->isConfirming = FALSE;
    skill->forgetConfirmed = FALSE;
    skill->swapSrc = SLOT_NONE;
    skill->cursor = CURSOR_NONE;
    if (work->param->mode == PSTATUS_MODE_FORGET_MOVE && work->param->move != MOVE_NONE) {
        skill->moveCount = PLATE_COUNT;
    } else {
        skill->moveCount = PLATE_NEW;
    }
    for (i = 0; i < PLATE_COUNT; i++) {
        skill->plates[i].slot = CURSOR_NONE;
        skill->plates[i].isDirty = FALSE;
    }
    return skill;
}

void PokemonStatusSkill_Free(PokemonStatusWork *work, PokemonStatusSkillWork *skill) {
    GFL_HeapFree(skill);
}

void PokemonStatusSkill_Main(PokemonStatusWork *work, PokemonStatusSkillWork *skill) {
    u8 i;
    BOOL done;
    BmpWindow *window;

    if (skill->redrawStats == FALSE && skill->redrawDetail == FALSE && skill->isSwapPending == FALSE &&
        skill->isExiting == FALSE) {
        PokemonStatusSkill_HandleInput(work, skill);
    }
    if (skill->redrawStats == TRUE) {
        done = TRUE;
        for (i = 0; i <= 7; i++) {
            if (PrintQueue_IsBitmapPending(work->printQueue, BmpWindow_GetBitmap(skill->windows[i])) == TRUE) {
                done = FALSE;
                break;
            }
        }
        if (done == TRUE) {
            for (i = 0; i <= 7; i++) {
                window = skill->windows[i];
                BmpWindow_FlushChar(window);
                BmpWindow_FlushMap(window);
                GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(window));
            }
            PokemonStatusSkill_DrawStats(work, skill);
            skill->redrawStats = FALSE;
        }
    }
    if (skill->redrawDetail == TRUE) {
        done = TRUE;
        for (i = 8; i <= 11; i++) {
            if (PrintQueue_IsBitmapPending(work->printQueue, BmpWindow_GetBitmap(skill->windows[i])) == TRUE) {
                done = FALSE;
                break;
            }
        }
        if (done == TRUE) {
            for (i = 8; i <= 11; i++) {
                window = skill->windows[i];
                BmpWindow_FlushChar(window);
                BmpWindow_FlushMap(window);
                GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(window));
            }
            PokemonStatusSkill_DrawDetail(work, skill);
            skill->redrawDetail = FALSE;
        }
    }
    if (skill->redrawMessage == TRUE &&
        PrintQueue_IsBitmapPending(work->printQueue, BmpWindow_GetBitmap(skill->windows[12])) == FALSE) {
        window = skill->windows[12];
        BmpWindow_FlushChar(window);
        BmpWindow_FlushMap(window);
        GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(window));
        skill->redrawMessage = FALSE;
    }
    if (skill->isSwapPending == TRUE && PrintQueue_IsEmpty(work->printQueue) == TRUE) {
        skill->isSwapping = FALSE;
        PokemonStatusSkill_SetPlateAnim(&skill->plates[skill->swapSrc], PLATE_ANIM_NORMAL);
        skill->swapSrc = SLOT_NONE;
        PokemonStatusSkill_SelectMove(work, skill, skill->cursor, FALSE);
        CellActor_SetVisible(skill->actors[3], FALSE);
        skill->isSwapPending = FALSE;
    }
    for (i = 0; i < PLATE_COUNT; i++) {
        PokemonStatusSkill_UpdatePlate(work, skill, &skill->plates[i]);
    }
    if (skill->isExiting == TRUE) {
        skill->exitTimer++;
        if (skill->exitTimer % 8 < 4) {
            if (skill->forgetConfirmed == TRUE) {
                CellActor_SetSequence(skill->plates[skill->cursor].plate, 15);
            } else {
                PokemonStatusSkill_SetPlateAnim(&skill->plates[skill->cursor], PLATE_ANIM_NORMAL);
            }
        } else if (skill->forgetConfirmed == TRUE) {
            CellActor_SetSequence(skill->plates[skill->cursor].plate, 16);
        } else {
            PokemonStatusSkill_SetPlateAnim(&skill->plates[skill->cursor], PLATE_ANIM_SELECTED);
        }
        if (skill->exitTimer > 16) {
            work->seq = PSTA_SEQUENCE_EXIT;
        }
    }
}

void PokemonStatusSkill_LoadResources(PokemonStatusWork *work, PokemonStatusSkillWork *skill, ArcTool *arc) {
    skill->screens[0].file = GFL_G2DIOReadNSCRArc(arc, 74, FALSE, &skill->screens[0].screen, work->heapId);
    skill->screens[1].file = GFL_G2DIOReadNSCRArc(arc, 75, FALSE, &skill->screens[1].screen, work->heapId);
    skill->screens[2].file = GFL_G2DIOReadNSCRArc(arc, 76, FALSE, &skill->screens[2].screen, work->heapId);
    skill->screens[3].file = GFL_G2DIOReadNSCRArc(arc, 77, FALSE, &skill->screens[3].screen, work->heapId);
    skill->screens[4].file = GFL_G2DIOReadNSCRArc(arc, 78, FALSE, &skill->screens[4].screen, work->heapId);
    skill->oam = PokemonStatusOam_Create(work->heapId, work->actorUnit);
}

void PokemonStatusSkill_FreeResources(PokemonStatusWork *work, PokemonStatusSkillWork *skill) {
    if (skill->isShown == TRUE) {
        if (work->param->mode == PSTATUS_MODE_FORGET_MOVE) {
            PokemonStatusSkill_UnloadForget(work, skill);
        } else {
            PokemonStatusSkill_Unload(work, skill);
        }
    }
    PokemonStatusOam_Free(skill->oam);
    GFL_HeapFree(skill->screens[0].file);
    GFL_HeapFree(skill->screens[1].file);
    GFL_HeapFree(skill->screens[2].file);
    GFL_HeapFree(skill->screens[3].file);
    GFL_HeapFree(skill->screens[4].file);
}

void PokemonStatusSkill_CreateActors(PokemonStatusWork *work, PokemonStatusSkillWork *skill) {
    CellActorSetup setup;
    u8 i;

    setup.x = 159;
    setup.y = 52;
    setup.priority = 10;
    setup.bgPriority = 1;
    setup.sequence = 0;
    skill->actors[0] = CellActor_Create(work->actorUnit, work->clResources[PSTA_RESOURCE_CHAR(7)],
                                        work->clResources[PSTA_RESOURCE_PLTT(5)],
                                        work->clResources[PSTA_RESOURCE_CELL(6)], &setup, 1, work->heapId);
    CellActor_SetVisible(skill->actors[0], FALSE);
    setup.x = 172;
    setup.y = 56;
    skill->actors[1] = CellActor_Create(work->actorUnit, work->clResources[PSTA_RESOURCE_CHAR(4)],
                                        work->clResources[PSTA_RESOURCE_PLTT(4)],
                                        work->clResources[PSTA_RESOURCE_CELL(4)], &setup, 1, work->heapId);
    CellActor_SetVisible(skill->actors[1], FALSE);
    setup.bgPriority = 0;
    skill->actors[2] = CellActor_Create(work->actorUnit, work->clResources[PSTA_RESOURCE_CHAR(9)],
                                        work->clResources[PSTA_RESOURCE_PLTT(11)],
                                        work->clResources[PSTA_RESOURCE_CELL(8)], &setup, 0, work->heapId);
    CellActor_SetVisible(skill->actors[2], FALSE);
    setup.sequence = 5;
    setup.priority = 8;
    skill->actors[3] = CellActor_Create(work->actorUnit, work->clResources[PSTA_RESOURCE_CHAR(9)],
                                        work->clResources[PSTA_RESOURCE_PLTT(11)],
                                        work->clResources[PSTA_RESOURCE_CELL(8)], &setup, 0, work->heapId);
    CellActor_SetVisible(skill->actors[3], FALSE);
    CellActor_SetAutoAnim(skill->actors[3], TRUE);
    setup.sequence = 2;
    setup.priority = 4;
    setup.bgPriority = 0;
    skill->actors[4] = CellActor_Create(work->actorUnit, work->clResources[PSTA_RESOURCE_CHAR(9)],
                                        work->clResources[PSTA_RESOURCE_PLTT(11)],
                                        work->clResources[PSTA_RESOURCE_CELL(8)], &setup, 0, work->heapId);
    CellActor_SetVisible(skill->actors[4], FALSE);
    CellActor_SetAutoAnim(skill->actors[4], TRUE);
    for (i = 0; i < skill->moveCount; i++) {
        PokemonStatusSkill_CreatePlate(work, skill, &skill->plates[i], i);
    }
}

void PokemonStatusSkill_FreeActors(PokemonStatusWork *work, PokemonStatusSkillWork *skill) {
    u8 i;

    for (i = 0; i < skill->moveCount; i++) {
        PokemonStatusSkill_FreePlate(work, skill, &skill->plates[i]);
    }
    CellActor_Delete(skill->actors[0]);
    CellActor_Delete(skill->actors[1]);
    CellActor_Delete(skill->actors[2]);
    CellActor_Delete(skill->actors[3]);
    CellActor_Delete(skill->actors[4]);
}

void PokemonStatusSkill_Load(PokemonStatusWork *work, PokemonStatusSkillWork *skill) {
    u8 i;

    for (i = 0; i < SKILL_WINDOW_COUNT; i++) {
        skill->windows[i] = BmpWindow_CreateDynamic(4, sSkillWindows[i].x, sSkillWindows[i].y, sSkillWindows[i].width,
                                                    sSkillWindows[i].height, 14, 1);
    }
    BmpWindow_SetPalette(skill->windows[1], 13);
    PokemonStatusSkill_PrintStats(work, skill);
    for (i = 0; i < skill->moveCount; i++) {
        PokemonStatusSkill_LoadPlate(work, skill, &skill->plates[i]);
    }
    skill->cursor = CURSOR_NONE;
    skill->isShown = TRUE;
    skill->isExiting = FALSE;
    skill->exitTimer = 0;
}

void PokemonStatusSkill_Draw(PokemonStatusWork *work, PokemonStatusSkillWork *skill) {
    u8 i;

    GFL_BGSystemLoadScriptArea(2, 0, 0, 32, 24, skill->screens[0].screen->rawData, 0, 0, 32, 32);
    GFL_BGSystemQueueScriptLoad(2);
    PokemonStatusSkill_DrawStats(work, skill);
    for (i = 0; i < skill->moveCount; i++) {
        PokemonStatusSkill_DrawPlate(work, skill, &skill->plates[i]);
    }
    CellActor_SetSequence(work->buttons[PSTA_BUTTON_SKILL], 4);
}

void PokemonStatusSkill_Unload(PokemonStatusWork *work, PokemonStatusSkillWork *skill) {
    u8 i;

    for (i = 0; i < skill->moveCount; i++) {
        PokemonStatusSkill_UnloadPlate(work, skill, &skill->plates[i]);
    }
    for (i = 0; i < SKILL_WINDOW_COUNT; i++) {
        BmpWindow_Free(skill->windows[i]);
    }
    skill->isShown = FALSE;
}

void PokemonStatusSkill_Clear(PokemonStatusWork *work, PokemonStatusSkillWork *skill) {
    u8 i;

    for (i = 0; i < skill->moveCount; i++) {
        PokemonStatusSkill_HidePlate(work, skill, &skill->plates[i]);
    }
    GFL_BGSystemFillScriptArea(1, 0, 0, 0, 19, 21, 16);
    GFL_BGSystemLoadScript(1);
    GFL_BGSystemFillScriptAsync(4, 0);
    GFL_BGSystemQueueScriptLoad(4);
    CellActor_SetVisible(skill->actors[0], FALSE);
    CellActor_SetVisible(skill->actors[1], FALSE);
    CellActor_SetVisible(work->typeIcons[0], FALSE);
    CellActor_SetVisible(work->typeIcons[1], FALSE);
    CellActor_SetSequence(work->buttons[PSTA_BUTTON_SKILL], 1);
}

static void PokemonStatusSkill_PrintStats(PokemonStatusWork *work, PokemonStatusSkillWork *skill) {
    PokemonStatusSkill_PrintStatValues(work, skill);
    PokemonStatusSkill_DrawHpBar(work, skill);
}

static void PokemonStatusSkill_DrawStats(PokemonStatusWork *work, PokemonStatusSkillWork *skill) {
    u8 i;
    BmpWindow *window;

    GFL_BGSystemFillScriptAsync(4, 0);
    for (i = 0; i <= 7; i++) {
        window = skill->windows[i];
        BmpWindow_FlushChar(window);
        BmpWindow_FlushMap(window);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(window));
    }
    GFL_BGSystemBufferScriptDefault(6, skill->screens[1].screen->rawData, skill->screens[1].screen->szByte);
    GFL_BGSystemQueueScriptLoad(6);
    GFL_BGSystemLoadScriptArea(5, 0, 0, 32, 3, skill->screens[3].screen->rawData, 0, 0, 32, 32);
    GFL_BGSystemQueueScriptLoad(5);
    CellActor_SetVisible(skill->actors[0], TRUE);
    CellActor_SetVisible(skill->actors[1], FALSE);
    CellActor_SetVisible(work->typeIcons[0], FALSE);
    CellActor_SetVisible(work->typeIcons[1], FALSE);
}

static void PokemonStatusSkill_PrintDetail(PokemonStatusWork *work, PokemonStatusSkillWork *skill) {
    PokemonStatusSkill_PrintMoveDetail(work, skill);
}

static void PokemonStatusSkill_DrawDetail(PokemonStatusWork *work, PokemonStatusSkillWork *skill) {
    u8 i;
    BmpWindow *window;
    BoxPkm *pkm;
    u32 type1;
    u32 type2;
    CellActorPosition pos;
    NNSG2dImageProxy proxy1;
    NNSG2dImageProxy proxy2;

    GFL_BGSystemFillScriptAsync(4, 0);
    for (i = 8; i <= 11; i++) {
        window = skill->windows[i];
        BmpWindow_FlushChar(window);
        BmpWindow_FlushMap(window);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(window));
    }
    GFL_BGSystemLoadScriptCore(6, skill->screens[2].screen->rawData, skill->screens[2].screen->szByte, 0);
    GFL_BGSystemBufferScriptDefault(6, skill->screens[2].screen->rawData, skill->screens[2].screen->szByte);
    GFL_BGSystemQueueScriptLoad(6);
    GFL_BGSystemLoadScriptArea(5, 0, 0, 32, 3, skill->screens[4].screen->rawData, 0, 0, 32, 32);
    GFL_BGSystemQueueScriptLoad(5);
    CellActor_SetVisible(skill->actors[0], FALSE);
    CellActor_SetVisible(skill->actors[1], TRUE);
    for (i = 0; i < skill->moveCount; i++) {
        PokemonStatusSkill_DrawPlate(work, skill, &skill->plates[i]);
    }
    pkm = PokemonStatus_GetBoxPkm(work);
    type1 = PML_PkmGetParam(pkm, PKM_PARAM_TYPE1, NULL);
    type2 = PML_PkmGetParam(pkm, PKM_PARAM_TYPE2, NULL);
    CellActorSystem_GetCharProxy(work->typeIconChars[type1], &proxy1);
    CellActor_SetImageProxy(work->typeIcons[0], &proxy1);
    CellActor_SetPalette(work->typeIcons[0], AppMenuCommon_GetTypeIconPaletteIndex(type1), 1);
    pos.x = 208;
    pos.y = 120;
    CellActor_SetSurfacePosition(work->typeIcons[0], &pos, 0);
    CellActor_SetVisible(work->typeIcons[0], TRUE);
    CellActor_SetBgPriority(work->typeIcons[0], 0);
    if (type1 != type2) {
        CellActorSystem_GetCharProxy(work->typeIconChars[type2], &proxy2);
        CellActor_SetImageProxy(work->typeIcons[1], &proxy2);
        CellActor_SetPalette(work->typeIcons[1], AppMenuCommon_GetTypeIconPaletteIndex(type2), 1);
        pos.x = 240;
        pos.y = 120;
        CellActor_SetSurfacePosition(work->typeIcons[1], &pos, 0);
        CellActor_SetVisible(work->typeIcons[1], TRUE);
        CellActor_SetBgPriority(work->typeIcons[1], 0);
    } else {
        CellActor_SetVisible(work->typeIcons[1], FALSE);
    }
}

static void PokemonStatusSkill_PrintStatValues(PokemonStatusWork *work, PokemonStatusSkillWork *skill) {
    PartyPkm *pkm = PokemonStatus_GetPartyPkm(work);
    u32 nature = PokemonParty_GetParam(pkm, PKM_PARAM_NATURE, NULL);
    WordSet *wordSet;
    u32 ability;
    MessageData *messageData;
    StringBuf *str;

    PokemonStatus_PrintToWindow(work, skill->windows[0], 0x6e, 25, 1, PRINT_COLOR(15, 2, 0));
    wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
    WordSetNumber(wordSet, 0, PokemonParty_GetParam(pkm, PKM_PARAM_HP, NULL), 3, 1, 1);
    PokemonStatus_PrintFormattedRightToWindow(work, skill->windows[0], wordSet, 0x77, 89, 1, PRINT_COLOR(1, 2, 0));
    GFL_WordSetSystemFree(wordSet);
    PokemonStatus_PrintToWindow(work, skill->windows[0], 0x75, 93, 1, PRINT_COLOR(1, 2, 0));
    wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
    WordSetNumber(wordSet, 0, PokemonParty_GetParam(pkm, PKM_PARAM_MAX_HP, NULL), 3, 1, 1);
    PokemonStatus_PrintFormattedRightToWindow(work, skill->windows[0], wordSet, 0x76, 121, 1, PRINT_COLOR(1, 2, 0));
    GFL_WordSetSystemFree(wordSet);

    PokemonStatus_PrintToWindow(work, skill->windows[2], 0x6f, 1, 1,
                                PokemonStatusSkill_GetStatColor(work, skill, nature, 1));
    wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
    WordSetNumber(wordSet, 0, PokemonParty_GetParam(pkm, PKM_PARAM_ATTACK, NULL), 3, 1, 1);
    PokemonStatus_PrintFormattedRightToWindow(work, skill->windows[2], wordSet, 0x78, 105, 1, PRINT_COLOR(1, 2, 0));
    GFL_WordSetSystemFree(wordSet);
    PokemonStatus_PrintToWindow(work, skill->windows[3], 0x70, 1, 1,
                                PokemonStatusSkill_GetStatColor(work, skill, nature, 2));
    wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
    WordSetNumber(wordSet, 0, PokemonParty_GetParam(pkm, PKM_PARAM_DEFENSE, NULL), 3, 1, 1);
    PokemonStatus_PrintFormattedRightToWindow(work, skill->windows[3], wordSet, 0x79, 105, 1, PRINT_COLOR(1, 2, 0));
    GFL_WordSetSystemFree(wordSet);
    PokemonStatus_PrintToWindow(work, skill->windows[4], 0x71, 1, 1,
                                PokemonStatusSkill_GetStatColor(work, skill, nature, 3));
    wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
    WordSetNumber(wordSet, 0, PokemonParty_GetParam(pkm, PKM_PARAM_SP_ATTACK, NULL), 3, 1, 1);
    PokemonStatus_PrintFormattedRightToWindow(work, skill->windows[4], wordSet, 0x7a, 105, 1, PRINT_COLOR(1, 2, 0));
    GFL_WordSetSystemFree(wordSet);
    PokemonStatus_PrintToWindow(work, skill->windows[5], 0x72, 1, 1,
                                PokemonStatusSkill_GetStatColor(work, skill, nature, 4));
    wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
    WordSetNumber(wordSet, 0, PokemonParty_GetParam(pkm, PKM_PARAM_SP_DEFENSE, NULL), 3, 1, 1);
    PokemonStatus_PrintFormattedRightToWindow(work, skill->windows[5], wordSet, 0x7b, 105, 1, PRINT_COLOR(1, 2, 0));
    GFL_WordSetSystemFree(wordSet);
    PokemonStatus_PrintToWindow(work, skill->windows[6], 0x73, 1, 1,
                                PokemonStatusSkill_GetStatColor(work, skill, nature, 5));
    wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
    WordSetNumber(wordSet, 0, PokemonParty_GetParam(pkm, PKM_PARAM_SPEED, NULL), 3, 1, 1);
    PokemonStatus_PrintFormattedRightToWindow(work, skill->windows[6], wordSet, 0x7c, 105, 1, PRINT_COLOR(1, 2, 0));
    GFL_WordSetSystemFree(wordSet);

    PokemonStatus_PrintToWindow(work, skill->windows[7], 0x74, 5, 1, PRINT_COLOR(15, 2, 0));
    ability = PokemonParty_GetParam(pkm, PKM_PARAM_ABILITY, NULL);
    messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_ABILITY_DESCRIPTIONS, work->heapId);
    str = GFL_MessageDataLoadStringBufferNew(messageData, ability);
    PrintQueue_PrintColor(work->printQueue, BmpWindow_GetBitmap(skill->windows[7]), 5, 17, str, work->font,
                          PRINT_COLOR(1, 2, 0));
    GFL_StringBufFree(str);
    GFL_MessageDataFree(messageData);
    messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_ABILITY_NAMES, work->heapId);
    str = GFL_MessageDataLoadStringBufferNew(messageData, ability);
    PrintQueue_PrintColor(work->printQueue, BmpWindow_GetBitmap(skill->windows[7]), 65, 1, str, work->font,
                          PRINT_COLOR(1, 2, 0));
    GFL_StringBufFree(str);
    GFL_MessageDataFree(messageData);
    skill->redrawStats = TRUE;
}

static void PokemonStatusSkill_DrawHpBar(PokemonStatusWork *work, PokemonStatusSkillWork *skill) {
    PartyPkm *pkm = PokemonStatus_GetPartyPkm(work);
    u16 maxHp = PokemonParty_GetParam(pkm, PKM_PARAM_MAX_HP, NULL);
    u16 hp = PokemonParty_GetParam(pkm, PKM_PARAM_HP, NULL);
    u8 color = HPGauge_GetColor(hp, maxHp);
    u8 width = HPGauge_GetFill(hp, maxHp, 48);
    GFLBitmap *bitmap = BmpWindow_GetBitmap(skill->windows[1]);
    u8 top;
    u8 bottom;

    if (color == HP_GAUGE_COLOR_RED || color == HP_GAUGE_COLOR_NONE) {
        top = 7;
        bottom = 8;
    } else if (color == HP_GAUGE_COLOR_YELLOW) {
        top = 9;
        bottom = 10;
    } else {
        top = 5;
        bottom = 6;
    }
    GFL_BitmapFillArea(bitmap, 0, 3, width, 1, top);
    GFL_BitmapFillArea(bitmap, 0, 4, width, 1, bottom);
}

static void PokemonStatusSkill_PrintMoveDetail(PokemonStatusWork *work, PokemonStatusSkillWork *skill) {
    BoxPkm *pkm = PokemonStatus_GetBoxPkm(work);
    u8 i;
    u32 move;
    unsigned int category;
    u32 power;
    WordSet *wordSet;
    u32 accuracy;
    MessageData *messageData;
    StringBuf *str;
    NNSG2dImageProxy proxy;

    for (i = 8; i <= 11; i++) {
        GFL_BitmapFill(BmpWindow_GetBitmap(skill->windows[i]), 0);
    }
    if (skill->cursor < PLATE_NEW) {
        move = PML_PkmGetParam(pkm, PKM_PARAM_MOVE1 + skill->cursor, NULL);
    } else if (skill->cursor == CURSOR_NONE) {
        if (work->param->mode == PSTATUS_MODE_FORGET_MOVE && skill->moveCount == PLATE_COUNT) {
            move = work->param->move;
        } else {
            move = PML_PkmGetParam(pkm, PKM_PARAM_MOVE1, NULL);
        }
    } else {
        move = work->param->move;
    }
    PokemonStatus_PrintToWindow(work, skill->windows[8], 0x95, 1, 1, PRINT_COLOR(15, 2, 0));
    category = PML_MoveGetCategory(move);
    CellActorSystem_GetCharProxy(work->clResources[PSTA_RESOURCE_CHAR(4) + category], &proxy);
    CellActor_SetImageProxy(skill->actors[1], &proxy);
    CellActor_SetPalette(skill->actors[1], AppMenuCommon_GetCategoryIconPaletteIndex(category), 1);
    PokemonStatus_PrintToWindow(work, skill->windows[9], 0x93, 1, 1, PRINT_COLOR(15, 2, 0));
    power = PML_MoveGetBasePower(move);
    if (power <= 1) {
        PokemonStatus_PrintToWindow(work, skill->windows[9], 0x9a, 87, 1, PRINT_COLOR(1, 2, 0));
    } else {
        wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
        WordSetNumber(wordSet, 0, power, 3, 1, 1);
        PokemonStatus_PrintFormattedToWindow(work, skill->windows[9], wordSet, 0x96, 81, 1, PRINT_COLOR(1, 2, 0));
        GFL_WordSetSystemFree(wordSet);
    }
    PokemonStatus_PrintToWindow(work, skill->windows[10], 0x94, 1, 1, PRINT_COLOR(15, 2, 0));
    accuracy = PML_MoveGetParam(move, MOVE_PARAM_ACCURACY);
    if (PML_MoveIsAlwaysHit(move) == TRUE || accuracy == 0) {
        PokemonStatus_PrintToWindow(work, skill->windows[10], 0x9a, 87, 1, PRINT_COLOR(1, 2, 0));
    } else {
        wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
        WordSetNumber(wordSet, 0, accuracy, 3, 1, 1);
        PokemonStatus_PrintFormattedToWindow(work, skill->windows[10], wordSet, 0x97, 81, 1, PRINT_COLOR(1, 2, 0));
        GFL_WordSetSystemFree(wordSet);
    }
    messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_MOVE_DESCRIPTIONS, work->heapId);
    str = GFL_MessageDataLoadStringBufferNew(messageData, move);
    PrintQueue_PrintColor(work->printQueue, BmpWindow_GetBitmap(skill->windows[11]), 1, 1, str, work->font,
                          PRINT_COLOR(1, 2, 0));
    GFL_StringBufFree(str);
    GFL_MessageDataFree(messageData);
    skill->redrawMessage = FALSE;
    skill->redrawDetail = TRUE;
}

void PokemonStatusSkill_LoadForget(PokemonStatusWork *work, PokemonStatusSkillWork *skill) {
    u8 i;
    PokemonStatusOamSetup setup;

    for (i = 0; i < SKILL_WINDOW_COUNT; i++) {
        skill->windows[i] = BmpWindow_CreateDynamic(4, sSkillWindows[i].x, sSkillWindows[i].y, sSkillWindows[i].width,
                                                    sSkillWindows[i].height, 14, 1);
    }
    BmpWindow_SetPalette(skill->windows[1], 13);
    PokemonStatusSkill_PrintDetail(work, skill);
    for (i = 0; i < skill->moveCount; i++) {
        PokemonStatusSkill_LoadPlate(work, skill, &skill->plates[i]);
    }
    if (skill->moveCount == PLATE_COUNT) {
        skill->forgetBitmap = GFL_BitmapCreate(13, 3, 32, work->heapId);
        PokemonStatus_PrintCentered(work, skill->forgetBitmap, 0xc1, 52, 1, PRINT_COLOR(1, 2, 0));
        setup.x = 24;
        setup.y = 168;
        setup.palette = work->clResources[PSTA_RESOURCE_PLTT(8)];
        setup.paletteOffset = 0;
        setup.priority = 0;
        setup.bgPriority = 0;
        setup.surface = 0;
        setup.vramType = 0;
        setup.bitmap = skill->forgetBitmap;
        skill->forgetOam = PokemonStatusOam_CreateActor(skill->oam, &setup);
        PokemonStatusOam_SetVisible(skill->forgetOam, FALSE);
    }
    skill->cursor = CURSOR_NONE;
    skill->isShown = TRUE;
    skill->isExiting = FALSE;
    skill->exitTimer = 0;
}

void PokemonStatusSkill_DrawForget(PokemonStatusWork *work, PokemonStatusSkillWork *skill) {
    u8 i;

    GFL_BGSystemLoadScriptArea(2, 0, 0, 32, 24, skill->screens[0].screen->rawData, 0, 0, 32, 32);
    GFL_BGSystemQueueScriptLoad(2);
    PokemonStatusSkill_DrawDetail(work, skill);
    for (i = 0; i < skill->moveCount; i++) {
        PokemonStatusSkill_DrawPlate(work, skill, &skill->plates[i]);
    }
    CellActor_SetSequence(work->buttons[PSTA_BUTTON_SKILL], 4);
    if (skill->moveCount == PLATE_COUNT) {
        skill->cursor = PLATE_NEW;
    } else {
        skill->cursor = 0;
    }
    PokemonStatus_EnableInput(work, FALSE);
    PokemonStatusSkill_SelectMove(work, skill, skill->cursor, FALSE);
}

void PokemonStatusSkill_UnloadForget(PokemonStatusWork *work, PokemonStatusSkillWork *skill) {
    u8 i;

    if (skill->moveCount == PLATE_COUNT) {
        GFL_BitmapFree(skill->forgetBitmap);
        PokemonStatusOam_FreeActor(skill->forgetOam);
    }
    for (i = 0; i < skill->moveCount; i++) {
        PokemonStatusSkill_UnloadPlate(work, skill, &skill->plates[i]);
    }
    for (i = 0; i < SKILL_WINDOW_COUNT; i++) {
        BmpWindow_Free(skill->windows[i]);
    }
    skill->isShown = FALSE;
}

void PokemonStatusSkill_ClearForget(PokemonStatusWork *work, PokemonStatusSkillWork *skill) {
    u8 i;

    for (i = 0; i < skill->moveCount; i++) {
        PokemonStatusSkill_HidePlate(work, skill, &skill->plates[i]);
    }
    GFL_BGSystemFillScriptArea(1, 0, 0, 0, 19, 21, 16);
    GFL_BGSystemLoadScript(1);
    GFL_BGSystemFillScriptAsync(4, 0);
    GFL_BGSystemQueueScriptLoad(4);
    CellActor_SetVisible(skill->actors[0], FALSE);
    CellActor_SetVisible(skill->actors[1], FALSE);
    CellActor_SetVisible(work->typeIcons[0], FALSE);
    CellActor_SetVisible(work->typeIcons[1], FALSE);
    CellActor_SetSequence(work->buttons[PSTA_BUTTON_SKILL], 1);
}

static void PokemonStatusSkill_HandleInput(PokemonStatusWork *work, PokemonStatusSkillWork *skill) {
    if (work->param->mode != PSTATUS_MODE_FORGET_MOVE) {
        if (PokemonStatusSkill_HandleKeys(work, skill) == FALSE) {
            PokemonStatusSkill_HandleTouch(work, skill);
        }
    } else if (PokemonStatusSkill_HandleForgetKeys(work, skill) == FALSE) {
        PokemonStatusSkill_HandleForgetTouch(work, skill);
    }
    if (GFL_HIDIsTouchHeld() == FALSE) {
        skill->isDragging = FALSE;
    }
}

static BOOL PokemonStatusSkill_HandleKeys(PokemonStatusWork *work, PokemonStatusSkillWork *skill) {
    CellActorPosition pos;

    if (skill->isDragging == TRUE) {
        return FALSE;
    }
    if (work->isInputEnabled == TRUE) {
        if (GCTX_HIDGetPressedKeys() == PAD_BUTTON_A) {
            skill->cursor = 0;
            work->isTouch = FALSE;
            PokemonStatus_EnableInput(work, FALSE);
            PokemonStatusSkill_SelectMove(work, skill, skill->cursor, FALSE);
            PokemonStatusSkill_PrintDetail(work, skill);
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            return TRUE;
        }
    } else if (GCTX_HIDGetPressedKeys() == PAD_BUTTON_B && skill->isSwapping == FALSE) {
        PokemonStatus_EnableInput(work, TRUE);
        CellActor_SetSequence(work->buttons[PSTA_BUTTON_BACK], 9);
        PokemonStatusSkill_SetPlateAnim(&skill->plates[skill->cursor], PLATE_ANIM_NORMAL);
        CellActor_SetVisible(skill->actors[2], FALSE);
        PokemonStatusSkill_PrintStats(work, skill);
        work->isTouch = FALSE;
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        return TRUE;
    } else if (work->isTouch == TRUE) {
        if (GCTX_HIDGetPressedKeys() != 0) {
            work->isTouch = FALSE;
            skill->swapSrc = SLOT_NONE;
            PokemonStatusSkill_SelectMove(work, skill, skill->cursor, FALSE);
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            return TRUE;
        }
    } else if (GCTX_HIDGetPressedKeys() == PAD_BUTTON_A) {
        if (work->param->mode != PSTATUS_MODE_LOCK_MARKINGS) {
            if (skill->isSwapping == FALSE) {
                skill->isSwapping = TRUE;
                skill->swapSrc = skill->cursor;
                PokemonStatusSkill_SetPlateAnim(&skill->plates[skill->cursor], PLATE_ANIM_HELD);
                PokemonStatusSkill_GetPlatePosition(&skill->plates[skill->swapSrc], &pos);
                CellActor_SetSurfacePosition(skill->actors[3], &pos, 0);
                CellActor_SetVisible(skill->actors[3], TRUE);
                CellActor_RestartAnim(skill->actors[3]);
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            } else if (skill->swapSrc != skill->cursor) {
                PokemonStatusSkill_SwapMoves(work, skill, skill->swapSrc, skill->cursor);
                GFL_SoundSEPlay(SEQ_SE_DECIDE2);
            } else {
                skill->isSwapping = FALSE;
                PokemonStatusSkill_SelectMove(work, skill, skill->cursor, FALSE);
                CellActor_SetVisible(skill->actors[3], FALSE);
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            }
            return TRUE;
        }
    } else if (GCTX_HIDGetPressedKeys() == PAD_BUTTON_B && skill->isSwapping == TRUE) {
        PokemonStatusSkill_SetPlateAnim(&skill->plates[skill->swapSrc], PLATE_ANIM_NORMAL);
        PokemonStatusSkill_SelectMove(work, skill, skill->cursor, FALSE);
        CellActor_SetSequence(work->buttons[PSTA_BUTTON_BACK], 9);
        CellActor_SetVisible(skill->actors[3], FALSE);
        skill->isSwapping = FALSE;
        skill->swapSrc = SLOT_NONE;
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        return TRUE;
    } else if (GCTX_HIDGetPressedKeys() == PAD_KEY_UP || GCTX_HIDGetPressedKeys() == PAD_KEY_DOWN) {
        PokemonStatusSkill_MoveCursor(work, skill);
        return TRUE;
    }
    return FALSE;
}

static void PokemonStatusSkill_HandleTouch(PokemonStatusWork *work, PokemonStatusSkillWork *skill) {
    CellActorPosition touchPosition;
    CellActorPosition heldPosition;
    TouchRect rects[PLATE_COUNT + 1];
    u8 i;
    s32 hit;

    if (work->touchHit == PSTA_BUTTON_BACK && work->isInputEnabled == FALSE) {
        PokemonStatus_EnableInput(work, TRUE);
        CellActor_SetSequence(work->buttons[PSTA_BUTTON_BACK], 9);
        PokemonStatusSkill_SetPlateAnim(&skill->plates[skill->cursor], PLATE_ANIM_NORMAL);
        CellActor_SetVisible(skill->actors[2], FALSE);
        PokemonStatusSkill_PrintStats(work, skill);
        if (skill->isSwapping == TRUE) {
            PokemonStatusSkill_SetPlateAnim(&skill->plates[skill->swapSrc], PLATE_ANIM_NORMAL);
            CellActor_SetVisible(skill->actors[3], FALSE);
            skill->isSwapping = FALSE;
            skill->swapSrc = SLOT_NONE;
        }
        work->isTouch = TRUE;
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        return;
    }
    for (i = 0; i < PLATE_COUNT; i++) {
        PokemonStatusSkill_GetPlateRect(&skill->plates[i], &rects[i]);
    }
    rects[PLATE_COUNT].top = TOUCH_RECT_END;
    if (GFL_HIDIsTouchPressed() == TRUE) {
        hit = GFL_HIDGetTouchPressedRect(rects);
        if (hit == TOUCH_RECT_NONE) {
            return;
        }
        if (PokemonStatusSkill_GetMove(work, hit) == MOVE_NONE) {
            return;
        }
        if (work->isInputEnabled == TRUE) {
            PokemonStatus_EnableInput(work, FALSE);
        }
        if (work->param->mode != PSTATUS_MODE_LOCK_MARKINGS) {
            skill->isDragging = TRUE;
            if (skill->isSwapping != TRUE) {
                skill->swapSrc = hit;
                PokemonStatusSkill_GetPlatePosition(&skill->plates[hit], &heldPosition);
                CellActor_SetSurfacePosition(skill->actors[4], &heldPosition, 0);
                CellActor_SetVisible(skill->actors[4], TRUE);
                if (hit == 0) {
                    CellActor_SetSequence(skill->actors[4], 3);
                } else if (hit == PLATE_NEW - 1) {
                    CellActor_SetSequence(skill->actors[4], 4);
                } else {
                    CellActor_SetSequence(skill->actors[4], 2);
                }
            }
            skill->dragStartX = work->touchX;
            skill->dragStartY = work->touchY;
            PokemonStatusSkill_GetPlatePosition(&skill->plates[hit], &touchPosition);
            CellActor_SetSurfacePosition(skill->actors[3], &touchPosition, 0);
            CellActor_SetVisible(skill->actors[3], TRUE);
            CellActor_RestartAnim(skill->actors[3]);
        }
        work->isTouch = TRUE;
        PokemonStatusSkill_SelectMove(work, skill, hit, TRUE);
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
    } else if (GFL_HIDIsTouchHeld() == TRUE) {
        if (skill->isDragging != TRUE) {
            return;
        }
        hit = GFL_HIDGetTouchHeldRect(rects);
        if (skill->isSwapping == FALSE) {
            if (hit == TOUCH_RECT_NONE) {
                skill->isDragging = FALSE;
                CellActor_SetVisible(skill->actors[4], FALSE);
                CellActor_SetVisible(skill->actors[3], FALSE);
            } else if (MATH_ABS((int)(skill->dragStartY - work->touchY)) > 8) {
                PokemonStatusSkill_SetPlateAnim(&skill->plates[skill->swapSrc], PLATE_ANIM_HELD);
                skill->isSwapping = TRUE;
                CellActor_SetVisible(skill->actors[4], FALSE);
            }
        }
        if (skill->isSwapping == TRUE) {
            if (hit != TOUCH_RECT_NONE) {
                if (PokemonStatusSkill_GetMove(work, hit) == MOVE_NONE) {
                    return;
                }
                PokemonStatusSkill_SelectMove(work, skill, hit, FALSE);
                return;
            }
            PokemonStatusSkill_SetPlateAnim(&skill->plates[skill->swapSrc], PLATE_ANIM_NORMAL);
            CellActor_SetVisible(skill->actors[4], FALSE);
            CellActor_SetVisible(skill->actors[3], FALSE);
            skill->isSwapping = FALSE;
            skill->isDragging = FALSE;
            PokemonStatusSkill_SelectMove(work, skill, skill->cursor, FALSE);
            skill->swapSrc = SLOT_NONE;
        }
    } else if (skill->isDragging == TRUE) {
        CellActor_SetVisible(skill->actors[4], FALSE);
        CellActor_SetVisible(skill->actors[3], FALSE);
        if (skill->isSwapping == TRUE) {
            if (skill->swapSrc != skill->cursor) {
                PokemonStatusSkill_SwapMoves(work, skill, skill->swapSrc, skill->cursor);
                GFL_SoundSEPlay(SEQ_SE_DECIDE2);
                return;
            }
            skill->isSwapping = FALSE;
            PokemonStatusSkill_SelectMove(work, skill, skill->cursor, FALSE);
        }
    }
}

static BOOL PokemonStatusSkill_HandleForgetKeys(PokemonStatusWork *work, PokemonStatusSkillWork *skill) {
    BOOL isHm;
    CellActorPosition pos;

    if (work->isTouch == TRUE && GCTX_HIDGetPressedKeys() != 0) {
        work->isTouch = FALSE;
        if (skill->isConfirming == FALSE) {
            skill->swapSrc = SLOT_NONE;
            PokemonStatusSkill_SelectMove(work, skill, skill->cursor, FALSE);
        }
    }
    if (GCTX_HIDGetPressedKeys() == PAD_BUTTON_B) {
        if (skill->isConfirming == FALSE) {
            work->isTouch = FALSE;
            work->exitResult = PSTATUS_RESULT_BACK;
            work->param->result = PSTATUS_RESULT_BACK;
            work->seq = PSTA_SEQUENCE_EXIT;
            CellActor_SetSequence(work->buttons[PSTA_BUTTON_BACK], 9);
            work->pressedButton = work->buttons[PSTA_BUTTON_BACK];
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            return TRUE;
        }
        work->isTouch = FALSE;
        PokemonStatusSkill_SetPlateAnim(&skill->plates[skill->swapSrc], PLATE_ANIM_NORMAL);
        PokemonStatusSkill_SelectMove(work, skill, skill->cursor, FALSE);
        CellActor_SetVisible(skill->actors[3], FALSE);
        skill->cursor = skill->swapSrc;
        skill->swapSrc = SLOT_NONE;
        skill->isConfirming = FALSE;
        PokemonStatusSkill_SelectMove(work, skill, skill->cursor, FALSE);
        CellActor_SetSequence(work->buttons[PSTA_BUTTON_BACK], 9);
        PokemonStatusSkill_ShowForgetPrompt(work, skill, FALSE);
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
    } else if (skill->isConfirming) {
        if (GCTX_HIDGetPressedKeys() == PAD_BUTTON_A) {
            work->isTouch = FALSE;
            work->exitResult = PSTATUS_RESULT_BACK;
            work->param->slot = skill->swapSrc;
            work->param->result = PSTATUS_RESULT_FORGET;
            skill->isExiting = TRUE;
            skill->forgetConfirmed = TRUE;
            work->pressedButton = NULL;
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        }
    } else if (GCTX_HIDGetPressedKeys() == PAD_BUTTON_A) {
        work->isTouch = FALSE;
        if (skill->cursor < PLATE_NEW) {
            BoxPkm *pkm = PokemonStatus_GetBoxPkm(work);

            isHm = isPkmMoveHmMove(work->param->gameData, PML_PkmGetParam(pkm, PKM_PARAM_MOVE1 + skill->cursor, NULL),
                                   work->heapId);
            if (isHm == FALSE || work->canForgetHm == TRUE) {
                if (work->param->move == MOVE_NONE) {
                    work->exitResult = PSTATUS_RESULT_BACK;
                    work->param->result = PSTATUS_RESULT_FORGET;
                    work->param->slot = skill->cursor;
                    skill->isExiting = TRUE;
                    work->pressedButton = NULL;
                    GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                } else {
                    skill->isConfirming = TRUE;
                    skill->swapSrc = skill->cursor;
                    PokemonStatusSkill_SetPlateAnim(&skill->plates[skill->cursor], PLATE_ANIM_HELD);
                    skill->cursor = PLATE_NEW;
                    PokemonStatusSkill_SelectMove(work, skill, skill->cursor, FALSE);
                    PokemonStatusSkill_GetPlatePosition(&skill->plates[skill->swapSrc], &pos);
                    CellActor_SetSurfacePosition(skill->actors[3], &pos, 0);
                    CellActor_SetVisible(skill->actors[3], TRUE);
                    CellActor_RestartAnim(skill->actors[3]);
                    PokemonStatusSkill_ShowForgetPrompt(work, skill, TRUE);
                    GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                }
            } else {
                PokemonStatusSkill_ShowHmMessage(work, skill, isHm);
            }
        } else {
            work->exitResult = PSTATUS_RESULT_BACK;
            work->param->result = PSTATUS_RESULT_BACK;
            skill->isExiting = TRUE;
            work->pressedButton = NULL;
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        }
        return TRUE;
    } else if (GCTX_HIDGetPressedKeys() == PAD_KEY_UP || GCTX_HIDGetPressedKeys() == PAD_KEY_DOWN) {
        PokemonStatusSkill_MoveCursor(work, skill);
        return TRUE;
    }
    return FALSE;
}

static void PokemonStatusSkill_HandleForgetTouch(PokemonStatusWork *work, PokemonStatusSkillWork *skill) {
    CellActorPosition pos;
    TouchRect rects[PLATE_COUNT + 1];
    u8 i;
    s32 hit;
    BOOL isHm;

    if (work->touchHit == PSTA_BUTTON_BACK) {
        if (skill->isConfirming == FALSE) {
            work->exitResult = PSTATUS_RESULT_BACK;
            work->param->result = PSTATUS_RESULT_BACK;
            work->seq = PSTA_SEQUENCE_EXIT;
            CellActor_SetSequence(work->buttons[PSTA_BUTTON_BACK], 9);
            work->pressedButton = work->buttons[PSTA_BUTTON_BACK];
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            return;
        }
        work->isTouch = TRUE;
        PokemonStatusSkill_SetPlateAnim(&skill->plates[skill->swapSrc], PLATE_ANIM_NORMAL);
        PokemonStatusSkill_SelectMove(work, skill, skill->cursor, FALSE);
        CellActor_SetVisible(skill->actors[3], FALSE);
        skill->swapSrc = SLOT_NONE;
        skill->isConfirming = FALSE;
        if (skill->moveCount == PLATE_COUNT) {
            PokemonStatusSkill_SelectMove(work, skill, PLATE_NEW, FALSE);
            PokemonStatusSkill_PrintDetail(work, skill);
        } else {
            skill->cursor = CURSOR_NONE;
            PokemonStatusSkill_SelectMove(work, skill, CURSOR_NONE, FALSE);
        }
        PokemonStatusSkill_ShowForgetPrompt(work, skill, FALSE);
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        return;
    }
    for (i = 0; i < PLATE_COUNT; i++) {
        PokemonStatusSkill_GetPlateRect(&skill->plates[i], &rects[i]);
    }
    rects[PLATE_COUNT].top = TOUCH_RECT_END;
    hit = GFL_HIDGetTouchPressedRect(rects);
    if (hit == TOUCH_RECT_NONE) {
        return;
    }
    if (skill->isConfirming == FALSE) {
        if (hit < PLATE_NEW) {
            if (PokemonStatusSkill_GetMove(work, hit) == MOVE_NONE) {
                return;
            }
            isHm = isPkmMoveHmMove(work->param->gameData,
                                   PML_PkmGetParam(PokemonStatus_GetBoxPkm(work), PKM_PARAM_MOVE1 + hit, NULL),
                                   work->heapId);
            if (isHm == FALSE || work->canForgetHm == TRUE) {
                if (work->param->move == MOVE_NONE) {
                    work->exitResult = PSTATUS_RESULT_BACK;
                    work->param->result = PSTATUS_RESULT_FORGET;
                    work->param->slot = hit;
                    skill->isExiting = TRUE;
                    work->pressedButton = NULL;
                    GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                    PokemonStatusSkill_SelectMove(work, skill, hit, FALSE);
                    PokemonStatusSkill_SetPlateAnim(&skill->plates[hit], PLATE_ANIM_HELD);
                    return;
                }
                work->isTouch = TRUE;
                skill->isConfirming = TRUE;
                PokemonStatusSkill_SelectMove(work, skill, hit, FALSE);
                skill->swapSrc = hit;
                PokemonStatusSkill_SetPlateAnim(&skill->plates[hit], PLATE_ANIM_HELD);
                skill->cursor = PLATE_NEW;
                PokemonStatusSkill_SelectMove(work, skill, skill->cursor, FALSE);
                PokemonStatusSkill_GetPlatePosition(&skill->plates[skill->swapSrc], &pos);
                CellActor_SetSurfacePosition(skill->actors[3], &pos, 0);
                CellActor_SetVisible(skill->actors[3], TRUE);
                CellActor_RestartAnim(skill->actors[3]);
                PokemonStatusSkill_ShowForgetPrompt(work, skill, TRUE);
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                return;
            }
            PokemonStatusSkill_SelectMove(work, skill, hit, FALSE);
            skill->swapSrc = hit;
            PokemonStatusSkill_SetPlateAnim(&skill->plates[hit], PLATE_ANIM_HELD);
            PokemonStatusSkill_ShowHmMessage(work, skill, isHm);
            return;
        }
        PokemonStatusSkill_SelectMove(work, skill, hit, FALSE);
        work->isTouch = TRUE;
        work->exitResult = PSTATUS_RESULT_BACK;
        work->param->result = PSTATUS_RESULT_BACK;
        skill->isExiting = TRUE;
        work->pressedButton = NULL;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
    } else if (hit == PLATE_NEW) {
        work->isTouch = TRUE;
        work->exitResult = PSTATUS_RESULT_BACK;
        work->param->slot = skill->swapSrc;
        work->param->result = PSTATUS_RESULT_FORGET;
        skill->isExiting = TRUE;
        skill->forgetConfirmed = TRUE;
        work->pressedButton = NULL;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
    }
}

static void PokemonStatusSkill_MoveCursor(PokemonStatusWork *work, PokemonStatusSkillWork *skill) {
    BoxPkm *pkm = PokemonStatus_GetBoxPkm(work);
    int cursor = skill->cursor;
    int dir;
    u16 move;

    if (GCTX_HIDGetPressedKeys() == PAD_KEY_UP) {
        dir = -1;
    } else {
        dir = 1;
    }
    GFL_SoundSEPlay(SEQ_SE_SELECT1);
    do {
        cursor += dir;
        if (cursor < 0) {
            cursor = skill->moveCount - 1;
        } else if (cursor > skill->moveCount - 1) {
            cursor = 0;
        }
        if (cursor < PLATE_NEW) {
            move = PML_PkmGetParam(pkm, PKM_PARAM_MOVE1 + cursor, NULL);
        } else {
            move = work->param->move;
        }
    } while (move == MOVE_NONE);
    PokemonStatusSkill_SelectMove(work, skill, cursor, FALSE);
}

static void PokemonStatusSkill_SelectMove(PokemonStatusWork *work, PokemonStatusSkillWork *skill, u8 slot, BOOL force) {
    CellActorPosition pos;

    if (work->isTouch == FALSE) {
        PokemonStatusSkill_GetPlatePosition(&skill->plates[slot], &pos);
        CellActor_SetSurfacePosition(skill->actors[2], &pos, 0);
        CellActor_SetVisible(skill->actors[2], FALSE);
    } else {
        CellActor_SetVisible(skill->actors[2], FALSE);
    }
    if (skill->cursor != skill->swapSrc || skill->isSwapping == FALSE) {
        if (skill->cursor != CURSOR_NONE) {
            PokemonStatusSkill_SetPlateAnim(&skill->plates[skill->cursor], PLATE_ANIM_NORMAL);
        }
    } else {
        PokemonStatusSkill_SetPlateAnim(&skill->plates[skill->cursor], PLATE_ANIM_HELD);
    }
    PokemonStatusSkill_SetPlateAnim(&skill->plates[slot], PLATE_ANIM_SELECTED);
    if (skill->cursor != slot || force == TRUE) {
        skill->cursor = slot;
        PokemonStatusSkill_PrintDetail(work, skill);
    }
}

static void PokemonStatusSkill_SwapMoves(PokemonStatusWork *work, PokemonStatusSkillWork *skill, u8 slotA, u8 slotB) {
    BoxPkm *pkm = PokemonStatus_GetBoxPkm(work);
    u32 moveA;
    u32 ppA;
    u32 ppUpA;
    u32 moveB;
    u32 ppB;
    u32 ppUpB;

    PokemonStatus_SetDecrypted(work, TRUE);
    moveA = PML_PkmGetParam(pkm, PKM_PARAM_MOVE1 + slotA, NULL);
    ppA = PML_PkmGetParam(pkm, PKM_PARAM_MOVE1_PP + slotA, NULL);
    ppUpA = PML_PkmGetParam(pkm, PKM_PARAM_MOVE1_PP_UP + slotA, NULL);
    moveB = PML_PkmGetParam(pkm, PKM_PARAM_MOVE1 + slotB, NULL);
    ppB = PML_PkmGetParam(pkm, PKM_PARAM_MOVE1_PP + slotB, NULL);
    ppUpB = PML_PkmGetParam(pkm, PKM_PARAM_MOVE1_PP_UP + slotB, NULL);
    PML_PkmSetMove(pkm, moveB, slotA);
    PML_PkmSetMove(pkm, moveA, slotB);
    PML_PkmSetParam(pkm, PKM_PARAM_MOVE1_PP + slotA, ppB);
    PML_PkmSetParam(pkm, PKM_PARAM_MOVE1_PP_UP + slotA, ppUpB);
    PML_PkmSetParam(pkm, PKM_PARAM_MOVE1_PP + slotB, ppA);
    PML_PkmSetParam(pkm, PKM_PARAM_MOVE1_PP_UP + slotB, ppUpA);
    PokemonStatus_SetDecrypted(work, FALSE);
    PokemonStatusOam_SwapBitmaps(skill->plates[slotA].oam, skill->plates[slotB].oam);
    skill->plates[slotA].isDirty = TRUE;
    skill->plates[slotB].isDirty = TRUE;
    PokemonStatusSkill_PrintDetail(work, skill);
    skill->isSwapPending = TRUE;
}

static void PokemonStatusSkill_ShowForgetPrompt(PokemonStatusWork *work, PokemonStatusSkillWork *skill, BOOL show) {
    SkillPlate *plate = &skill->plates[PLATE_NEW];

    if (show == TRUE) {
        CellActor_SetSequence(plate->plate, 16);
        PokemonStatusOam_SetVisible(plate->oam, FALSE);
        CellActor_SetVisible(plate->typeIcon, FALSE);
        PokemonStatusOam_Upload(skill->forgetOam);
        PokemonStatusOam_SetVisible(skill->forgetOam, TRUE);
    } else {
        PokemonStatusOam_SetVisible(skill->forgetOam, FALSE);
        CellActor_SetVisible(plate->typeIcon, TRUE);
        if (skill->cursor == PLATE_NEW) {
            PokemonStatusSkill_SetPlateAnim(plate, PLATE_ANIM_SELECTED);
        } else {
            PokemonStatusSkill_SetPlateAnim(plate, PLATE_ANIM_NORMAL);
        }
        PokemonStatusOam_SetVisible(plate->oam, TRUE);
    }
}

static void PokemonStatusSkill_ShowHmMessage(PokemonStatusWork *work, PokemonStatusSkillWork *skill, BOOL isHm) {
    skill->redrawMessage = TRUE;
    GFL_BitmapFill(BmpWindow_GetBitmap(skill->windows[12]), 0);
    if (isHm == TRUE) {
        PokemonStatus_PrintToWindow(work, skill->windows[12], 0x9c, 0, 0, PRINT_COLOR(15, 2, 0));
    }
    GFL_SoundSEPlay(SEQ_SE_BEEP);
}

static u16 PokemonStatusSkill_GetStatColor(PokemonStatusWork *work, PokemonStatusSkillWork *skill, u8 nature,
                                           u32 stat) {
    switch (statAffectedByNature(nature, stat)) {
    case NATURE_STAT_RAISED:
        return PRINT_COLOR(15, 9, 0);
    case NATURE_STAT_LOWERED:
        return PRINT_COLOR(15, 10, 0);
    case NATURE_STAT_NEUTRAL:
    default:
        return PRINT_COLOR(15, 2, 0);
    }
}

static void PokemonStatusSkill_CreatePlate(PokemonStatusWork *work, PokemonStatusSkillWork *skill, SkillPlate *plate,
                                           u8 slot) {
    CellActorSetup setup;

    plate->isDirty = FALSE;
    plate->slot = slot;
    setup.x = sPlatePosition[slot].x * 8;
    setup.y = sPlatePosition[slot].y * 8;
    setup.priority = 10;
    setup.bgPriority = 0;
    setup.sequence = plate->slot;
    plate->plate = CellActor_Create(work->actorUnit, work->clResources[PSTA_RESOURCE_CHAR(8)],
                                    work->clResources[PSTA_RESOURCE_PLTT(6)], work->clResources[PSTA_RESOURCE_CELL(7)],
                                    &setup, 0, work->heapId);
    CellActor_SetVisible(plate->plate, FALSE);
    setup.x = sPlatePosition[plate->slot].x * 8 + 26;
    setup.y = sPlatePosition[plate->slot].y * 8 + 9;
    setup.priority = 8;
    setup.bgPriority = 0;
    setup.sequence = 0;
    plate->typeIcon =
        CellActor_Create(work->actorUnit, work->typeIconChars[0], work->clResources[PSTA_RESOURCE_PLTT(3)],
                         work->clResources[PSTA_RESOURCE_CELL(4)], &setup, 0, work->heapId);
    CellActor_SetVisible(plate->typeIcon, FALSE);
}

static void PokemonStatusSkill_FreePlate(PokemonStatusWork *work, PokemonStatusSkillWork *skill, SkillPlate *plate) {
    CellActor_Delete(plate->plate);
    CellActor_Delete(plate->typeIcon);
    plate->slot = CURSOR_NONE;
}

static void PokemonStatusSkill_UpdatePlate(PokemonStatusWork *work, PokemonStatusSkillWork *skill, SkillPlate *plate) {
}

static void PokemonStatusSkill_LoadPlate(PokemonStatusWork *work, PokemonStatusSkillWork *skill, SkillPlate *plate) {
    BoxPkm *pkm = PokemonStatus_GetBoxPkm(work);
    u32 move;
    u32 pp;
    u32 maxPp;
    MessageData *messageData;
    StringBuf *str;
    WordSet *ppWordSet;
    WordSet *maxPpWordSet;
    PokemonStatusOamSetup setup;

    if (plate->slot < PLATE_NEW) {
        move = PML_PkmGetParam(pkm, PKM_PARAM_MOVE1 + plate->slot, NULL);
        pp = PML_PkmGetParam(pkm, PKM_PARAM_MOVE1_PP + plate->slot, NULL);
        maxPp = PML_PkmGetParam(pkm, PKM_PARAM_MOVE1_MAX_PP + plate->slot, NULL);
    } else {
        move = work->param->move;
        maxPp = pp = PML_MoveGetParam(move, MOVE_PARAM_PP);
    }
    plate->bitmap = GFL_BitmapCreate(11, 4, 32, work->heapId);
    messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_MOVE_NAMES, work->heapId);
    str = GFL_MessageDataLoadStringBufferNew(messageData, move);
    PrintQueue_PrintColor(work->printQueue, plate->bitmap, 3, 2, str, work->font, PRINT_COLOR(1, 2, 0));
    GFL_StringBufFree(str);
    GFL_MessageDataFree(messageData);
    if (move != MOVE_NONE) {
        PokemonStatus_Print(work, plate->bitmap, 0x87, 13, 17, PRINT_COLOR(1, 2, 0));
        ppWordSet = GFL_WordSetSystemCreateDefault(work->heapId);
        WordSetNumber(ppWordSet, 0, pp, 3, 1, 1);
        PokemonStatus_PrintFormattedRight(work, plate->bitmap, ppWordSet, 0x88, 57, 17, PRINT_COLOR(1, 2, 0));
        GFL_WordSetSystemFree(ppWordSet);
        PokemonStatus_Print(work, plate->bitmap, 0x75, 57, 17, PRINT_COLOR(1, 2, 0));
        maxPpWordSet = GFL_WordSetSystemCreateDefault(work->heapId);
        WordSetNumber(maxPpWordSet, 0, maxPp, 3, 1, 1);
        PokemonStatus_PrintFormatted(work, plate->bitmap, maxPpWordSet, 0x8d, 61, 17, PRINT_COLOR(1, 2, 0));
        GFL_WordSetSystemFree(maxPpWordSet);
    } else {
        PokemonStatus_Print(work, plate->bitmap, 0x99, 49, 17, PRINT_COLOR(1, 2, 0));
    }
    setup.x = (sPlatePosition[plate->slot].x + 5) * 8;
    setup.y = sPlatePosition[plate->slot].y * 8;
    setup.palette = work->clResources[PSTA_RESOURCE_PLTT(8)];
    setup.paletteOffset = 0;
    setup.priority = 6;
    setup.bgPriority = 0;
    setup.surface = 0;
    setup.vramType = 0;
    setup.bitmap = plate->bitmap;
    plate->oam = PokemonStatusOam_CreateActor(skill->oam, &setup);
    plate->isDirty = TRUE;
}

static void PokemonStatusSkill_DrawPlate(PokemonStatusWork *work, PokemonStatusSkillWork *skill, SkillPlate *plate) {
    BoxPkm *pkm = PokemonStatus_GetBoxPkm(work);
    u32 move;
    u8 type;
    NNSG2dImageProxy proxy;

    if (plate->slot < PLATE_NEW) {
        move = PML_PkmGetParam(pkm, PKM_PARAM_MOVE1 + plate->slot, NULL);
    } else {
        move = work->param->move;
    }
    if (plate->isDirty == TRUE) {
        if (move != MOVE_NONE) {
            type = PML_MoveGetType(move);
            CellActorSystem_GetCharProxy(work->typeIconChars[type], &proxy);
            CellActor_SetImageProxy(plate->typeIcon, &proxy);
            CellActor_SetPalette(plate->typeIcon, AppMenuCommon_GetTypeIconPaletteIndex(type), 1);
            CellActor_SetVisible(plate->typeIcon, TRUE);
        } else {
            CellActor_SetVisible(plate->typeIcon, FALSE);
        }
        PokemonStatusOam_Upload(plate->oam);
        CellActor_SetVisible(plate->plate, TRUE);
        plate->isDirty = FALSE;
    }
}

static void PokemonStatusSkill_UnloadPlate(PokemonStatusWork *work, PokemonStatusSkillWork *skill, SkillPlate *plate) {
    GFL_BitmapFree(plate->bitmap);
    PokemonStatusOam_FreeActor(plate->oam);
}

static void PokemonStatusSkill_HidePlate(PokemonStatusWork *work, PokemonStatusSkillWork *skill, SkillPlate *plate) {
    CellActor_SetVisible(plate->plate, FALSE);
    CellActor_SetVisible(plate->typeIcon, FALSE);
}

static void PokemonStatusSkill_GetPlateRect(SkillPlate *plate, TouchRect *rect) {
    if (plate->slot < PLATE_COUNT) {
        rect->top = sPlatePosition[plate->slot].y * 8;
        rect->bottom = rect->top + 32;
        rect->left = sPlatePosition[plate->slot].x * 8;
        rect->right = rect->left + 136;
    } else {
        rect->top = 0;
        rect->bottom = 0;
        rect->left = 0;
        rect->right = 0;
    }
}

static void PokemonStatusSkill_GetPlatePosition(SkillPlate *plate, CellActorPosition *pos) {
    pos->x = sPlatePosition[plate->slot].x * 8;
    pos->y = sPlatePosition[plate->slot].y * 8;
}

static void PokemonStatusSkill_SetPlateAnim(SkillPlate *plate, u32 anim) {
    CellActor_SetSequence(plate->plate, plate->slot + anim * PLATE_COUNT);
}
