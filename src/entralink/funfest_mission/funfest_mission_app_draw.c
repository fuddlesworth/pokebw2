#include "types.h"
#include "app/ui/ui_print_message.h"
#include "constants/arc.h"
#include "entralink/funfest_mission/funfest_mission_app_draw.h"
#include "entralink/funfest_mission/funfest_mission_app_graphic.h"
#include "entralink/funfest_mission/funfest_mission_data.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "pml/pml_item.h"
#include "system/game/game_data.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_bag.h"
#include "system/system_funfest_mission.h"
#include "system/ui/ui_app_key_cursor.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_app_print_system_common.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_word_set.h"
#include "text/system/funfest_mission_app.h"

// The Funfest mission screen's BGs, windows, actors and messages. The ROM has no name for this file;
// "fmission_app_draw.c" is a guess

#define ACTOR_AUTO_ANIM 0x1
#define ACTOR_FLIP_Y 0x2
#define ACTOR_FLIP_X 0x4

#define DIGIT_COUNT 4

// What ends a table of setups
#define TABLE_END 0xff

// A palette or characters of the screen's archive, and where they go
typedef struct {
    u8 target;
    u8 file;
    u8 offset;
    u8 count;
} FunfestMissionAppDrawBGFile;

// A screen of the screen's archive, for one of the screen's modes
typedef struct {
    u8 target;
    u8 file;
    u8 offset;
    u8 mode;
} FunfestMissionAppDrawScreenFile;

typedef struct {
    s16 file;
    s16 resource;
    u16 offset;
    u16 count;
} FunfestMissionAppDrawObjFile;

// The resources of a group of actors, how many they are and which they are
typedef struct {
    s16 palette;
    s16 chars;
    s16 cells;
    s16 count;
    s16 type;
} FunfestMissionAppDrawActorGroup;

typedef struct {
    u8 sequence;
    u8 priority;
    u8 bgPriority;
    u8 visible;
    u8 unused4;
    u8 flags;
    u8 pos;
    u8 pad;
} FunfestMissionAppDrawActorSetup;

typedef struct {
    u8 bg;
    u8 x;
    u8 y;
    u8 width;
    u8 height;
    u8 palette;
} FunfestMissionAppDrawWindowSetup;

static void FunfestMissionAppDraw_LoadBG(FunfestMissionApp *work, u32 mode);
static void FunfestMissionAppDraw_LoadTouchBar(FunfestMissionApp *work, u32 bg, u32 palette);
static void FunfestMissionAppDraw_InitWindows(FunfestMissionApp *work, u32 mode);
static void FunfestMissionAppDraw_AddActors(FunfestMissionApp *work, u32 vramType,
                                            const FunfestMissionAppDrawActorSetup *setups,
                                            const FunfestMissionAppDrawActorGroup *group);
static void FunfestMissionAppDraw_LoadObjResources(FunfestMissionApp *work, u32 vramType,
                                                   const FunfestMissionAppDrawObjFile *files);
static void FunfestMissionAppDraw_LoadCommonObjResources(FunfestMissionApp *work, u32 vramType);
static void FunfestMissionAppDraw_InitObj(FunfestMissionApp *work);
static void FunfestMissionAppDraw_FreeObj(FunfestMissionApp *work);
static void FunfestMissionAppDraw_StartMessage(FunfestMissionApp *work, int window, int message);

// The level icon's animations
static const s16 sFunfestMissionAppDrawLevelSequences[] = { 2, 3, 4, 5 };
// The return button
static const TouchRect sFunfestMissionAppDrawTouchRects[] = { { 168, 192, 232, 255 }, { TOUCH_RECT_END, 0, 0, 0 } };
static const FunfestMissionAppDrawActorGroup sFunfestMissionAppDrawUpperActorGroup = {
    0, 1, 2, 20, FUNFEST_MISSION_APP_ACTOR_UPPER
};
static const FunfestMissionAppDrawActorGroup sFunfestMissionAppDrawRecordActorGroup = {
    6, 7, 8, 1, FUNFEST_MISSION_APP_ACTOR_RECORD
};
static const FunfestMissionAppDrawActorGroup sFunfestMissionAppDrawReturnActorGroup = {
    3, 4, 5, 20, FUNFEST_MISSION_APP_ACTOR_LOWER
};

static const FunfestMissionAppDrawBGFile sFunfestMissionAppDrawMissionPalettes[] = {
    { PALTYPE_SUB_BG, 4, 0, 2 },
    { PALTYPE_MAIN_BG, 6, 0, 2 },
    { TABLE_END },
};

static const FunfestMissionAppDrawBGFile sFunfestMissionAppDrawResultPalettes[] = {
    { PALTYPE_SUB_BG, 4, 2, 2 },
    { PALTYPE_MAIN_BG, 6, 2, 2 },
    { TABLE_END },
};

static const FunfestMissionAppDrawActorSetup sFunfestMissionAppDrawRecordActorSetups[] = {
    { 8, 64, 1, FALSE, 0, ACTOR_AUTO_ANIM, 12 },
    { TABLE_END },
};

static const FunfestMissionAppDrawActorSetup sFunfestMissionAppDrawReturnActorSetups[] = {
    { 1, 48, 1, TRUE, 0, ACTOR_AUTO_ANIM, 11 },
    { TABLE_END },
};

// The result's messages
static const s16 sFunfestMissionAppDrawMessages[] = {
    FunfestMissionApp_Text_MissionAccomplished,
    FunfestMissionApp_Text_MissionFailed,
    FunfestMissionApp_Text_Obtained,
    FunfestMissionApp_Text_TooBadThereNo,
    FunfestMissionApp_Text_DoubleScoreBonusActivated,
    FunfestMissionApp_Text_SFeelingsResonatedEntree,
    FunfestMissionApp_Text_EveryonesFeelingsResonatedEntree,
    FunfestMissionApp_Text_White,
    FunfestMissionApp_Text_Black,
};

static const FunfestMissionAppDrawBGFile sFunfestMissionAppDrawChars[] = {
    { 7, 5 }, { 6, 5 }, { 3, 7 }, { 2, 7 }, { TABLE_END },
};

static const FunfestMissionAppDrawObjFile sFunfestMissionAppDrawObjFiles[] = {
    { 0, 0, 0, 3 },
    { 1, 1 },
    { 2, 2 },
    { 3, -1 },
};

static const FunfestMissionAppDrawObjFile sFunfestMissionAppDrawRecordObjFiles[] = {
    { 0, 6, 2 * 32, 3 },
    { 1, 7 },
    { 2, 8 },
    { 3, -1 },
};

// clang-format off
static const FunfestMissionAppDrawScreenFile sFunfestMissionAppDrawScreens[] = {
    { 7, 10, 0, FUNFEST_MISSION_APP_MODE_MISSION }, { 6, 8, 0, FUNFEST_MISSION_APP_MODE_MISSION },
    { 3, 13, 0, FUNFEST_MISSION_APP_MODE_MISSION }, { 2, 11, 0, FUNFEST_MISSION_APP_MODE_MISSION },
    { 7, 10, 0, FUNFEST_MISSION_APP_MODE_RESULT },  { 6, 9, 0, FUNFEST_MISSION_APP_MODE_RESULT },
    { 3, 13, 0, FUNFEST_MISSION_APP_MODE_RESULT },  { 2, 12, 0, FUNFEST_MISSION_APP_MODE_RESULT },
    { TABLE_END },
};

// clang-format on

// clang-format off
static const FunfestMissionAppDrawActorSetup sFunfestMissionAppDrawMissionActorSetups[] = {
    { 6, 64, 1, TRUE, 0, ACTOR_AUTO_ANIM, 0 },  { 7, 64, 1, TRUE, 0, ACTOR_AUTO_ANIM, 1 },
    { 5, 64, 1, TRUE, 0, ACTOR_AUTO_ANIM, 2 },  { 0, 64, 1, TRUE, 0, 0, 3 },
    { 0, 64, 1, TRUE, 0, 0, 3 },                { 1, 64, 1, TRUE, 0, 0, 3 },
    { 0, 64, 1, TRUE, 0, 0, 3 },                { 0, 64, 1, TRUE, 0, 0, 3 },
    { 0, 64, 1, TRUE, 0, 0, 4 },                { 0, 64, 1, TRUE, 0, 0, 4 },
    { 0, 64, 1, TRUE, 0, 0, 4 },                { 0, 64, 1, TRUE, 0, 0, 4 },
    { TABLE_END },
};

// clang-format on

// clang-format off
static const FunfestMissionAppDrawActorSetup sFunfestMissionAppDrawResultActorSetups[] = {
    { 7, 64, 1, FALSE, 0, ACTOR_AUTO_ANIM, 5 }, { 5, 64, 1, FALSE, 0, ACTOR_AUTO_ANIM, 6 },
    { 0, 64, 1, FALSE, 0, 0, 8 },               { 0, 64, 1, FALSE, 0, 0, 8 },
    { 1, 64, 1, FALSE, 0, 0, 8 },               { 0, 64, 1, FALSE, 0, 0, 8 },
    { 0, 64, 1, FALSE, 0, 0, 8 },               { 0, 64, 1, FALSE, 0, 0, 7 },
    { 0, 64, 1, FALSE, 0, 0, 7 },               { 0, 64, 1, FALSE, 0, 0, 7 },
    { 0, 64, 1, FALSE, 0, 0, 7 },               { 8, 64, 1, FALSE, 0, ACTOR_AUTO_ANIM, 9 },
    { 8, 64, 1, FALSE, 0, ACTOR_AUTO_ANIM, 10 }, { TABLE_END },
};

// clang-format on

// clang-format off
static const FunfestMissionAppDrawWindowSetup sFunfestMissionAppDrawMissionWindows[] = {
    { 4, 1, 0, 24, 3, 8 },  { 4, 5, 7, 12, 2, 8 },  { 4, 5, 10, 12, 2, 8 }, { 4, 3, 13, 20, 2, 8 },
    { 4, 3, 16, 12, 2, 8 }, { 4, 23, 10, 6, 2, 8 }, { 4, 23, 13, 6, 2, 8 }, { 4, 23, 16, 6, 2, 8 },
    { 0, 3, 1, 8, 2, 8 },   { 0, 3, 4, 7, 2, 8 },   { 0, 3, 7, 10, 2, 8 },  { 0, 13, 7, 8, 2, 8 },
    { 0, 3, 13, 28, 8, 8 }, { 0, 21, 1, 8, 2, 8 },  { 0, 10, 4, 19, 2, 8 }, { 0, 21, 7, 8, 2, 8 },
    { 5, 2, 21, 28, 2, 8 }, { 5, 34, 21, 28, 2, 8 }, { TABLE_END },
};

// clang-format on

// clang-format off
static const FunfestMissionAppDrawWindowSetup sFunfestMissionAppDrawResultWindows[] = {
    { 4, 1, 0, 24, 3, 8 },  { 4, 5, 5, 12, 2, 8 },  { 4, 3, 8, 20, 2, 8 },   { 4, 3, 11, 12, 2, 8 },
    { 4, 3, 14, 12, 2, 8 }, { 4, 23, 5, 6, 2, 8 },  { 4, 23, 8, 6, 2, 8 },   { 4, 23, 11, 6, 2, 8 },
    { 0, 3, 1, 8, 2, 8 },   { 0, 3, 4, 7, 2, 8 },   { 0, 3, 7, 10, 2, 8 },   { 0, 13, 7, 8, 2, 8 },
    { 0, 3, 12, 8, 2, 8 },  { 0, 3, 15, 12, 2, 8 }, { 0, 3, 18, 10, 2, 8 },  { 0, 21, 1, 8, 2, 8 },
    { 0, 10, 4, 19, 2, 8 }, { 0, 21, 7, 8, 2, 8 },  { 0, 13, 12, 16, 2, 8 }, { 0, 23, 15, 6, 2, 8 },
    { 0, 13, 18, 16, 2, 8 }, { 5, 1, 19, 30, 4, 8 }, { TABLE_END },
};

// clang-format on

static const FunfestMissionAppDrawBGFile *sFunfestMissionAppDrawPalettes[FUNFEST_MISSION_APP_MODE_COUNT] = {
    sFunfestMissionAppDrawMissionPalettes,
    sFunfestMissionAppDrawResultPalettes,
};

static const FunfestMissionAppDrawWindowSetup *sFunfestMissionAppDrawWindows[FUNFEST_MISSION_APP_MODE_COUNT] = {
    sFunfestMissionAppDrawMissionWindows,
    sFunfestMissionAppDrawResultWindows,
};

static const FunfestMissionAppDrawActorSetup *sFunfestMissionAppDrawActorSetups[] = {
    sFunfestMissionAppDrawMissionActorSetups,
    sFunfestMissionAppDrawResultActorSetups,
    sFunfestMissionAppDrawRecordActorSetups,
};

void FunfestMissionAppDraw_Init(FunfestMissionApp *work, u32 mode) {
    FunfestMissionAppDraw_LoadBG(work, mode);
    FunfestMissionAppDraw_LoadTouchBar(work, 1, 6);
    FunfestMissionAppDraw_InitWindows(work, mode);
    FunfestMissionAppDraw_InitObj(work);
}

void FunfestMissionAppDraw_Free(FunfestMissionApp *work) {
    int i;

    for (i = 0; i < FUNFEST_MISSION_APP_WINDOW_COUNT; i++) {
        if (work->windows[i].window != NULL) {
            BmpWindow_Free(work->windows[i].window);
            work->windows[i].window = NULL;
        }
    }
    if (work->message != NULL) {
        GFL_StringBufFree(work->message);
        work->message = NULL;
    }
    if (work->stream != NULL) {
        PrintStream_Delete(work->stream);
        work->stream = NULL;
    }
    FunfestMissionAppDraw_FreeObj(work);
}

static void FunfestMissionAppDraw_LoadBG(FunfestMissionApp *work, u32 mode) {
    const FunfestMissionAppDrawBGFile *palette = sFunfestMissionAppDrawPalettes[mode];
    const FunfestMissionAppDrawBGFile *chars = sFunfestMissionAppDrawChars;
    const FunfestMissionAppDrawScreenFile *screen = sFunfestMissionAppDrawScreens;
    int i;
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_FMISSION_APP, work->heapId);

    for (i = 0; i < 8; i++) {
        if (palette->target == TABLE_END) {
            break;
        }
        GFL_G2DIOLoadArcNCLR(arc, palette->file, palette->target, palette->offset * 32, 0, palette->count * 32,
                             work->heapId);
        palette++;
    }
    for (i = 0; i < 8; i++) {
        if (chars->target == TABLE_END) {
            break;
        }
        GFL_BGSystemLoadArcNCGRStatic(arc, chars->file, chars->target, chars->offset, 0, TRUE, work->heapId);
        chars++;
    }
    for (i = 0; i < 8; i++) {
        if (screen->target == TABLE_END) {
            break;
        }
        if (screen->mode == mode) {
            loadBGScreenToVramByFileNoReserveNegAlign(arc, screen->file, screen->target, screen->offset, 0, TRUE,
                                                      work->heapId);
        }
        screen++;
    }
    GFL_ArcToolFree(arc);
}

// Loads the touch bar's BG and gives its screen a palette
static void FunfestMissionAppDraw_LoadTouchBar(FunfestMissionApp *work, u32 bg, u32 palette) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), work->heapId);
    u16 *screen;
    int x;
    int y;

    GFL_G2DIOLoadArcNCLRDefault(arc, AppMenuCommon_GetBarBgPaletteFile(), PALTYPE_MAIN_BG, palette * 32, 32,
                                work->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, AppMenuCommon_GetBarBgCharFile(), bg, 0, 0, FALSE, work->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, AppMenuCommon_GetBarScreenFile(), bg, 0, 0, FALSE, work->heapId);
    screen = GFL_BGSystemIsScriptHeapExists(bg);
    for (y = 0; y < 24; y++) {
        for (x = 0; x < 32; x++) {
            screen[y * 32 + x] += (u16)((palette & 0xf) << 12);
        }
    }
    GFL_BGSystemLoadScript(bg);
    GFL_ArcToolFree(arc);
}

static void FunfestMissionAppDraw_InitWindows(FunfestMissionApp *work, u32 mode) {
    int i;
    const FunfestMissionAppDrawWindowSetup *setup = sFunfestMissionAppDrawWindows[mode];
    ArcTool *arc;

    for (i = 0; i < FUNFEST_MISSION_APP_WINDOW_COUNT; i++) {
        if (setup->bg == TABLE_END) {
            break;
        }
        work->windows[i].window =
            BmpWindow_CreateDynamic(setup->bg, setup->x, setup->y, setup->width, setup->height, setup->palette, TRUE);
        BmpWindow_FlushMap(work->windows[i].window);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(work->windows[i].window));
        setup++;
    }
    arc = GFL_ArcSystemCreateFileHandle(ARCID_FONT, work->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 6, PALTYPE_MAIN_BG, 8 * 32, 32, work->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 6, PALTYPE_SUB_BG, 8 * 32, 32, work->heapId);
    GFL_ArcToolFree(arc);
}

void FunfestMissionAppDraw_Print(FunfestMissionApp *work, int window, u32 x, u32 y, StringBuf *stringBuffer, u32 align,
                                 u16 color) {
    PrintStringAligned(&work->windows[window], work->printQueue, x, y, stringBuffer, work->font, color, align);
}

void FunfestMissionAppDraw_ClearWindow(FunfestMissionApp *work, int window) {
    GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[window].window), 0);
    work->windows[window].flushPending = TRUE;
}

s16 FunfestMissionAppDraw_GetPosition(FunfestMissionApp *work, u32 index) {
    if (index >= FUNFEST_MISSION_APP_POSITION_COUNT * 2) {
        return 0;
    }
    return work->positions[index];
}

static void FunfestMissionAppDraw_AddActors(FunfestMissionApp *work, u32 vramType,
                                            const FunfestMissionAppDrawActorSetup *setups,
                                            const FunfestMissionAppDrawActorGroup *group) {
    int i;
    CellActorUnit *unit = FunfestMissionAppGraphic_GetCellActorUnit(work->graphic);
    CellActorSetup setup;
    CellActor **actors;
    s16 count;
    s16 palette;
    s16 chars;
    s16 cells;
    s16 type;

    MI_CpuFill8(&setup, 0, sizeof(setup));
    palette = group->palette;
    chars = group->chars;
    cells = group->cells;
    count = group->count;
    type = group->type;
    if (type == FUNFEST_MISSION_APP_ACTOR_UPPER) {
        actors = work->upperActors;
    } else if (type == FUNFEST_MISSION_APP_ACTOR_LOWER) {
        actors = work->lowerActors;
    } else if (type == FUNFEST_MISSION_APP_ACTOR_RECORD) {
        actors = work->recordActors;
    }
    for (i = 0; i < count; i++) {
        u32 pos;
        s16 x;
        s16 y;
        BOOL visible;
        BOOL autoAnim;

        if (setups->sequence == TABLE_END) {
            break;
        }
        pos = setups->pos * 2;
        x = FunfestMissionAppDraw_GetPosition(work, pos);
        y = FunfestMissionAppDraw_GetPosition(work, pos + 1);
        setup.x = x;
        setup.y = y;
        setup.sequence = setups->sequence;
        setup.priority = setups->priority;
        setup.bgPriority = setups->bgPriority;
        actors[i] = CellActor_Create(unit, work->resources[chars], work->resources[palette], work->resources[cells],
                                     &setup, vramType, work->heapId);
        visible = FALSE;
        if (setups->visible == TRUE) {
            visible = TRUE;
        }
        CellActor_SetVisible(actors[i], visible);
        autoAnim = FALSE;
        if (setups->flags & ACTOR_AUTO_ANIM) {
            autoAnim = TRUE;
        }
        CellActor_SetAutoAnim(actors[i], autoAnim);
        if (setups->flags & ACTOR_FLIP_Y) {
            CellActor_SetFlip(actors[i], 1, TRUE);
        }
        if (setups->flags & ACTOR_FLIP_X) {
            CellActor_SetFlip(actors[i], 0, TRUE);
        }
        setups++;
    }
}

// Loads a palette, characters, and cells and animations of the screen's archive
static void FunfestMissionAppDraw_LoadObjResources(FunfestMissionApp *work, u32 vramType,
                                                   const FunfestMissionAppDrawObjFile *files) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_FMISSION_APP, work->heapId);

    FunfestMissionAppGraphic_GetCellActorUnit(work->graphic);
    work->resources[files[0].resource] =
        CellActorSystem_LoadPlttRange(arc, files[0].file, vramType, files[0].offset, 0, files[0].count, work->heapId);
    work->resources[files[1].resource] = CellActorSystem_LoadChars(arc, files[1].file, TRUE, vramType, work->heapId);
    work->resources[files[2].resource] = CellActorSystem_LoadCellAnims(arc, files[2].file, files[3].file, work->heapId);
    GFL_ArcToolFree(arc);
}

// Loads the touch bar's icons, for the return button
static void FunfestMissionAppDraw_LoadCommonObjResources(FunfestMissionApp *work, u32 vramType) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), work->heapId);
    u32 palette;
    u32 chars;
    u32 cells;
    u32 anims;

    FunfestMissionAppGraphic_GetCellActorUnit(work->graphic);
    palette = AppMenuCommon_GetTouchBarPaletteFile();
    chars = AppMenuCommon_GetTouchBarCharFile();
    cells = AppMenuCommon_GetTouchBarCellFile(2);
    anims = AppMenuCommon_GetTouchBarAnimFile(2);
    work->resources[3] = CellActorSystem_LoadPlttRange(arc, palette, vramType, 0, 0, 4, work->heapId);
    work->resources[4] = CellActorSystem_LoadChars(arc, chars, FALSE, vramType, work->heapId);
    work->resources[5] = CellActorSystem_LoadCellAnims(arc, cells, anims, work->heapId);
    GFL_ArcToolFree(arc);
}

static void FunfestMissionAppDraw_InitObj(FunfestMissionApp *work) {
    CellActorUnit *unit = FunfestMissionAppGraphic_GetCellActorUnit(work->graphic);
    const FunfestMissionAppDrawActorSetup *setups = sFunfestMissionAppDrawActorSetups[work->mode];

    FunfestMissionAppDraw_LoadObjResources(work, CELL_ACTOR_VRAM_SUB, sFunfestMissionAppDrawObjFiles);
    FunfestMissionAppDraw_LoadCommonObjResources(work, CELL_ACTOR_VRAM_MAIN);
    FunfestMissionAppDraw_AddActors(work, CELL_ACTOR_VRAM_SUB, setups, &sFunfestMissionAppDrawUpperActorGroup);
    FunfestMissionAppDraw_AddActors(work, CELL_ACTOR_VRAM_MAIN, sFunfestMissionAppDrawReturnActorSetups,
                                    &sFunfestMissionAppDrawReturnActorGroup);
    if (work->mode == FUNFEST_MISSION_APP_MODE_RESULT) {
        FunfestMissionAppDraw_LoadObjResources(work, CELL_ACTOR_VRAM_MAIN, sFunfestMissionAppDrawRecordObjFiles);
        FunfestMissionAppDraw_AddActors(work, CELL_ACTOR_VRAM_MAIN, sFunfestMissionAppDrawActorSetups[2],
                                        &sFunfestMissionAppDrawRecordActorGroup);
    }
    GFL_NetSetIconScreen(FALSE, work->heapId);
}

static void FunfestMissionAppDraw_FreeObj(FunfestMissionApp *work) {
    int i;

    for (i = 0; i < FUNFEST_MISSION_APP_UPPER_ACTOR_COUNT; i++) {
        if (work->upperActors[i] != NULL) {
            CellActor_Delete(work->upperActors[i]);
            work->upperActors[i] = NULL;
        }
    }
    for (i = 0; i < FUNFEST_MISSION_APP_LOWER_ACTOR_COUNT; i++) {
        if (work->lowerActors[i] != NULL) {
            CellActor_Delete(work->lowerActors[i]);
            work->lowerActors[i] = NULL;
        }
    }
    if (work->recordActors[0] != NULL) {
        CellActor_Delete(work->recordActors[0]);
        work->recordActors[0] = NULL;
    }
    CellActorSystem_FreePltt(work->resources[0]);
    CellActorSystem_FreeChars(work->resources[1]);
    CellActorSystem_FreeCellAnims(work->resources[2]);
    CellActorSystem_FreePltt(work->resources[3]);
    CellActorSystem_FreeChars(work->resources[4]);
    CellActorSystem_FreeCellAnims(work->resources[5]);
    if (work->mode == FUNFEST_MISSION_APP_MODE_RESULT) {
        CellActorSystem_FreePltt(work->resources[6]);
        CellActorSystem_FreeChars(work->resources[7]);
        CellActorSystem_FreeCellAnims(work->resources[8]);
    }
}

void FunfestMissionAppDraw_SetActorAnim(FunfestMissionApp *work, int type, int index, u32 sequence) {
    if (type == FUNFEST_MISSION_APP_ACTOR_UPPER) {
        CellActor_SetSequence(work->upperActors[index], (u16)sequence);
        CellActor_SetAutoAnim(work->upperActors[index], TRUE);
    } else if (type == FUNFEST_MISSION_APP_ACTOR_LOWER) {
        CellActor_SetSequence(work->lowerActors[index], (u16)sequence);
        CellActor_SetAutoAnim(work->lowerActors[index], TRUE);
    } else if (type == FUNFEST_MISSION_APP_ACTOR_RECORD) {
        CellActor_SetSequence(work->recordActors[index], (u16)sequence);
        CellActor_SetAutoAnim(work->recordActors[index], TRUE);
    }
}

void FunfestMissionAppDraw_SetActorVisible(FunfestMissionApp *work, int type, int index, BOOL visible) {
    if (type == FUNFEST_MISSION_APP_ACTOR_UPPER) {
        CellActor_SetVisible(work->upperActors[index], visible);
    } else if (type == FUNFEST_MISSION_APP_ACTOR_LOWER) {
        CellActor_SetVisible(work->lowerActors[index], visible);
    } else if (type == FUNFEST_MISSION_APP_ACTOR_RECORD) {
        CellActor_SetVisible(work->recordActors[index], visible);
    }
}

BOOL FunfestMissionAppDraw_IsActorAnimActive(FunfestMissionApp *work, int type, int index) {
    BOOL active = TRUE;

    if (type == FUNFEST_MISSION_APP_ACTOR_UPPER) {
        if (!CellActor_IsAnimActive(work->upperActors[index])) {
            active = FALSE;
        }
    } else if (type == FUNFEST_MISSION_APP_ACTOR_LOWER) {
        if (!CellActor_IsAnimActive(work->lowerActors[index])) {
            active = FALSE;
        }
    } else if (type == FUNFEST_MISSION_APP_ACTOR_RECORD) {
        if (!CellActor_IsAnimActive(work->recordActors[index])) {
            active = FALSE;
        }
    }
    return active;
}

void FunfestMissionAppDraw_SetActorPalette(FunfestMissionApp *work, int type, int index, u32 palette) {
    if (type == FUNFEST_MISSION_APP_ACTOR_UPPER) {
        CellActor_SetPalette(work->upperActors[index], (u8)palette, 1);
    } else if (type == FUNFEST_MISSION_APP_ACTOR_LOWER) {
        CellActor_SetPalette(work->lowerActors[index], (u8)palette, 1);
    } else if (type == FUNFEST_MISSION_APP_ACTOR_RECORD) {
        CellActor_SetPalette(work->recordActors[index], (u8)palette, 1);
    }
}

void FunfestMissionAppDraw_SetNumber(FunfestMissionApp *work, int type, int first, int number, int digits, BOOL pad,
                                     int x, int y) {
    int values[DIGIT_COUNT];
    CellActorPosition pos;
    int i;

    for (i = 0; i < DIGIT_COUNT; i++) {
        values[i] = -1;
    }
    pos.x = x;
    pos.y = y;
    for (i = 0; i < digits; i++) {
        values[i] = number % 10;
        number /= 10;
        if (number == 0) {
            break;
        }
    }
    for (i = 0; i < DIGIT_COUNT; i++) {
        BOOL visible = TRUE;

        if (!pad && values[i] == -1) {
            visible = FALSE;
            values[i] = 0;
        }
        CellActor_SetVisible(work->upperActors[first + DIGIT_COUNT - 1 - i], visible);
        CellActor_SetAnimFrame(work->upperActors[first + DIGIT_COUNT - 1 - i], values[i]);
        pos.x = x + (DIGIT_COUNT - 1 - i) * 8;
        CellActor_SetSurfacePosition(work->upperActors[first + DIGIT_COUNT - 1 - i], &pos, CELL_ACTOR_VRAM_SUB);
    }
}

// `first` is a long, the SDK's s32: MWCC then shares one `first * 4` among the position, the digit loops and the
// colon, as the original does
void FunfestMissionAppDraw_SetTime(FunfestMissionApp *work, int type, s32 first, int minutes, int seconds) {
    int values[4];
    CellActorPosition pos;
    int i;
    int x;
    int number;

    for (i = 0; i < 4; i++) {
        values[i] = 0;
    }
    CellActor_GetSurfacePosition(work->upperActors[first], &pos, CELL_ACTOR_VRAM_SUB);
    x = pos.x;
    number = minutes;
    for (i = 0; i < 2; i++) {
        values[1 - i] = number % 10;
        number /= 10;
        if (number == 0) {
            break;
        }
    }
    number = seconds;
    for (i = 0; i < 2; i++) {
        values[3 - i] = number % 10;
        number /= 10;
        if (number == 0) {
            break;
        }
    }
    for (i = 0; i < 2; i++) {
        CellActor_SetVisible(work->upperActors[first + i], TRUE);
        CellActor_SetAnimFrame(work->upperActors[first + i], values[i]);
        pos.x = x + i * 8;
        CellActor_SetSurfacePosition(work->upperActors[first + i], &pos, CELL_ACTOR_VRAM_SUB);
    }
    CellActor_SetVisible(work->upperActors[first + 2], TRUE);
    pos.x = x + 16;
    CellActor_SetSurfacePosition(work->upperActors[first + 2], &pos, CELL_ACTOR_VRAM_SUB);
    for (i = 0; i < 2; i++) {
        CellActor_SetVisible(work->upperActors[first + 3 + i], TRUE);
        CellActor_SetAnimFrame(work->upperActors[first + 3 + i], values[2 + i]);
        pos.x = x + (i + 3) * 8;
        CellActor_SetSurfacePosition(work->upperActors[first + 3 + i], &pos, CELL_ACTOR_VRAM_SUB);
    }
}

void FunfestMissionAppDraw_SetLevelIcon(FunfestMissionApp *work, int index) {
    u32 level = work->param->missionConfig->info.level;

    CellActor_SetVisible(work->upperActors[index], TRUE);
    FunfestMissionAppDraw_SetActorAnim(work, FUNFEST_MISSION_APP_ACTOR_UPPER, index,
                                       sFunfestMissionAppDrawLevelSequences[level]);
}

int FunfestMissionAppDraw_CheckTouch(FunfestMissionApp *work) {
    return GFL_HIDGetTouchPressedRect(sFunfestMissionAppDrawTouchRects);
}

// Makes one of the result's messages, gives the player what it says, and starts printing it
// Sets an item message's count and returns whether the item's name is to be plural
static inline BOOL FunfestMissionAppDraw_SetCountWord(FunfestMissionApp *work, int count) {
    BOOL plural = TRUE;

    WordSetNumber(work->wordSet, 2, count, 3, 0, TRUE);
    if (count == 1) {
        plural = FALSE;
    }
    return plural;
}

static void FunfestMissionAppDraw_StartMessage(FunfestMissionApp *work, int window, int message) {
    if (work->stream != NULL) {
        PrintStream_Delete(work->stream);
        work->stream = NULL;
    }
    if (work->message != NULL) {
        GFL_StringBufFree(work->message);
        work->message = NULL;
    }
    if (message == FUNFEST_MISSION_APP_MESSAGE_ITEM) {
        PlayerInfo *playerInfo = GetGameDataPlayerInfo(work->param->gameData);
        StringBuf *name = GFL_StringBufCreate(64, work->heapId);
        int count;
        int room;
        StringBuf *format;

        textCopy(playerInfo->name, name);
        GFL_WordSetSetStringBuffer(work->wordSet, 0, name, 0, 1, 2);
        room = FunfestMissionAppDraw_GetItemRoom(work, work->result.item);
        count = work->result.itemCount + work->result.bonusCount;
        if (count > room) {
            count = room;
        }
        loadItemText(work->wordSet, 1, work->result.item, FunfestMissionAppDraw_SetCountWord(work, count), FALSE);
        work->message = GFL_StringBufCreate(256, work->heapId);
        format = GFL_MessageDataLoadStringBufferNew(work->messageData[0], sFunfestMissionAppDrawMessages[message]);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->message, format);
        GFL_StringBufFree(name);
        GFL_StringBufFree(format);
        BagSave_AddItem(GameData_GetBag(work->param->gameData), work->result.item, count, work->heapId);
    } else if (message == FUNFEST_MISSION_APP_MESSAGE_ITEM_NO_ROOM) {
        StringBuf *format;

        loadItemsNameToStringBuffer(work->wordSet, 0, work->result.item);
        work->message = GFL_StringBufCreate(256, work->heapId);
        format = GFL_MessageDataLoadStringBufferNew(work->messageData[0], sFunfestMissionAppDrawMessages[message]);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->message, format);
        GFL_StringBufFree(format);
    } else if (message == FUNFEST_MISSION_APP_MESSAGE_ITEM2) {
        PlayerInfo *playerInfo = GetGameDataPlayerInfo(work->param->gameData);
        StringBuf *name = GFL_StringBufCreate(64, work->heapId);
        int count;
        int room;
        StringBuf *format;

        textCopy(playerInfo->name, name);
        GFL_WordSetSetStringBuffer(work->wordSet, 0, name, 0, 1, 2);
        room = FunfestMissionAppDraw_GetItemRoom(work, work->result.item2);
        count = work->result.item2Count;
        if (count > room) {
            count = room;
        }
        loadItemText(work->wordSet, 1, work->result.item2, FunfestMissionAppDraw_SetCountWord(work, count), FALSE);
        work->message = GFL_StringBufCreate(256, work->heapId);
        format = GFL_MessageDataLoadStringBufferNew(work->messageData[0], FunfestMissionApp_Text_Obtained);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->message, format);
        GFL_StringBufFree(name);
        GFL_StringBufFree(format);
        BagSave_AddItem(GameData_GetBag(work->param->gameData), work->result.item2, count, work->heapId);
    } else if (message == FUNFEST_MISSION_APP_MESSAGE_ITEM2_NO_ROOM) {
        StringBuf *format;

        loadItemsNameToStringBuffer(work->wordSet, 0, work->result.item2);
        work->message = GFL_StringBufCreate(256, work->heapId);
        format = GFL_MessageDataLoadStringBufferNew(work->messageData[0], FunfestMissionApp_Text_TooBadThereNo);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->message, format);
        GFL_StringBufFree(format);
    } else if (message == FUNFEST_MISSION_APP_MESSAGE_LEVEL_ALONE) {
        PlayerInfo *playerInfo = GetGameDataPlayerInfo(work->param->gameData);
        StringBuf *name = GFL_StringBufCreate(64, work->heapId);
        StringBuf *side;
        StringBuf *format;

        textCopy(playerInfo->name, name);
        GFL_WordSetSetStringBuffer(work->wordSet, 0, name, 0, 1, 2);
        GFL_StringBufFree(name);
        side = GFL_MessageDataLoadStringBufferNew(
            work->messageData[0],
            sFunfestMissionAppDrawMessages[work->result.isBlack + FUNFEST_MISSION_APP_MESSAGE_WHITE]);
        GFL_WordSetSetStringBuffer(work->wordSet, 1, side, 0, 1, 2);
        WordSetNumber(work->wordSet, 2, work->result.levels, 3, 0, TRUE);
        work->message = GFL_StringBufCreate(256, work->heapId);
        format = GFL_MessageDataLoadStringBufferNew(work->messageData[0], sFunfestMissionAppDrawMessages[message]);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->message, format);
        GFL_StringBufFree(side);
        GFL_StringBufFree(format);
    } else if (message == FUNFEST_MISSION_APP_MESSAGE_LEVEL) {
        StringBuf *side = GFL_MessageDataLoadStringBufferNew(
            work->messageData[0],
            sFunfestMissionAppDrawMessages[work->result.isBlack + FUNFEST_MISSION_APP_MESSAGE_WHITE]);
        StringBuf *format;

        GFL_WordSetSetStringBuffer(work->wordSet, 0, side, 0, 1, 2);
        WordSetNumber(work->wordSet, 1, work->result.levels, 3, 0, TRUE);
        work->message = GFL_StringBufCreate(256, work->heapId);
        format = GFL_MessageDataLoadStringBufferNew(work->messageData[0], sFunfestMissionAppDrawMessages[message]);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->message, format);
        GFL_StringBufFree(side);
        GFL_StringBufFree(format);
    } else {
        work->message =
            GFL_MessageDataLoadStringBufferNew(work->messageData[0], sFunfestMissionAppDrawMessages[message]);
    }
    work->stream = PrintStream_Create(work->windows[window].window, 0, 0, work->message, work->font,
                                      TextSpeed_GetCurrentWait(), work->tcbManager, 4, work->heapId, 15);
}

BOOL FunfestMissionAppDraw_UpdateMessage(FunfestMissionApp *work) {
    if (work->stream == NULL) {
        return FALSE;
    }
    KeyCursor_Update(work->keyCursor, work->stream, work->windows[FUNFEST_MISSION_APP_WINDOW_MESSAGE].window);
    if (AppPrintSystemCommon_Update(&work->printCommon, work->stream) != TRUE) {
        return TRUE;
    }
    return FALSE;
}

void FunfestMissionAppDraw_ShowMessage(FunfestMissionApp *work, int window, int message, BOOL stream) {
    LoadSystemMessageBox(5, 1, 4, 0, work->heapId);
    BmpWindow_DrawFrame(work->windows[window].window, FALSE, 1, 4);
    BmpWindow_FlushMap(work->windows[window].window);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(work->windows[window].window));
    GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[window].window), 15);
    BmpWindow_FlushChar(work->windows[window].window);
    if (!stream) {
        StringBuf *stringBuffer =
            GFL_MessageDataLoadStringBufferNew(work->messageData[0], sFunfestMissionAppDrawMessages[message]);

        FunfestMissionAppDraw_Print(work, window, 120, 0, stringBuffer, PRINT_ALIGN_CENTER, PRINT_COLOR(1, 2, 0));
        GFL_StringBufFree(stringBuffer);
    } else {
        FunfestMissionAppDraw_StartMessage(work, window, message);
    }
}

int FunfestMissionAppDraw_GetItemRoom(FunfestMissionApp *work, u32 item) {
    if (item == 0) {
        return 0;
    }
    return PML_ItemGetMaxStorageCount(item) -
           BagSave_GetItemCountByID(GameData_GetBag(work->param->gameData), item, work->heapId);
}

void FunfestMissionAppDraw_SetKeyCursor(FunfestMissionApp *work, BOOL shown) {
    if (shown == TRUE) {
        KeyCursor_Draw(work->keyCursor, BmpWindow_GetBitmap(work->windows[FUNFEST_MISSION_APP_WINDOW_MESSAGE].window),
                       15);
        BmpWindow_FlushChar(work->windows[FUNFEST_MISSION_APP_WINDOW_MESSAGE].window);
    } else {
        KeyCursor_Erase(work->keyCursor, BmpWindow_GetBitmap(work->windows[FUNFEST_MISSION_APP_WINDOW_MESSAGE].window),
                        15);
        BmpWindow_FlushChar(work->windows[FUNFEST_MISSION_APP_WINDOW_MESSAGE].window);
    }
}
