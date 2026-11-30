// The ROM names this file medal_info_viewer.c.
#include "types.h"
#include "app/medal_box/medal_box_medal_info_beacon.h"
#include "app/medal_box/medal_box_medal_info_viewer.h"
#include "app/ui/ui_touch_bar.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "constants/version.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_fade.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "system/game/game_version.h"
#include "system/player/player_medal_box.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"
#include "text/system/medal_info_viewer.h"

// The viewer of the medal screens, named after the ROM's "medal_info_viewer.c". The names are ours

// The BGs, in the order of sMedalInfoBGSetups
enum {
    MEDAL_INFO_BG_MEDAL,
    MEDAL_INFO_BG_PANEL,
    MEDAL_INFO_BG_BUTTONS,
    MEDAL_INFO_BG_TEXT,
    MEDAL_INFO_BG_SUB,
    MEDAL_INFO_BG_COUNT,
};

// The cell actors, in the order of MedalInfoViewer.actors
enum {
    MEDAL_INFO_ACTOR_MEDAL,
    MEDAL_INFO_ACTOR_EXIT,
    MEDAL_INFO_ACTOR_BACK,
    MEDAL_INFO_ACTOR_PREVIOUS,
    MEDAL_INFO_ACTOR_NEXT,
    MEDAL_INFO_ACTOR_COUNT,
};

// The sequences of the buttons' cell actors
enum {
    MEDAL_INFO_SEQUENCE_BACK = TOUCHBAR_SEQUENCE_RETURN,
    MEDAL_INFO_SEQUENCE_NEXT = TOUCHBAR_SEQUENCE_DOWN,
    MEDAL_INFO_SEQUENCE_PREVIOUS = TOUCHBAR_SEQUENCE_UP,
    MEDAL_INFO_SEQUENCE_EXIT_PRESSED = TOUCHBAR_SEQUENCE_CLOSE_PRESSED,
    MEDAL_INFO_SEQUENCE_BACK_PRESSED = TOUCHBAR_SEQUENCE_RETURN_PRESSED,
    MEDAL_INFO_SEQUENCE_NEXT_PRESSED = TOUCHBAR_SEQUENCE_DOWN_PRESSED,
    MEDAL_INFO_SEQUENCE_PREVIOUS_PRESSED = TOUCHBAR_SEQUENCE_UP_PRESSED,
    MEDAL_INFO_SEQUENCE_NEXT_OFF = TOUCHBAR_SEQUENCE_DOWN_INACTIVE,
    MEDAL_INFO_SEQUENCE_PREVIOUS_OFF = TOUCHBAR_SEQUENCE_UP_INACTIVE,
};

// The states of the viewer
enum {
    MEDAL_INFO_STATE_WAIT_PRINT,
    MEDAL_INFO_STATE_FADE_IN,
    MEDAL_INFO_STATE_INPUT,
    MEDAL_INFO_STATE_WAIT_BUTTON,
    MEDAL_INFO_STATE_FADE_OUT,
    MEDAL_INFO_STATE_DONE,
    MEDAL_INFO_STATE_CHANGE_ENTRY,
};

// The steps of MedalInfoViewer_ChangeEntry
enum {
    MEDAL_INFO_CHANGE_WAIT_BUTTONS,
    MEDAL_INFO_CHANGE_LOAD,
    MEDAL_INFO_CHANGE_WAIT_PRINT,
};

// The touch rectangles
enum {
    MEDAL_INFO_TOUCH_BACK,
    MEDAL_INFO_TOUCH_FIELD,
    MEDAL_INFO_TOUCH_PREVIOUS,
};

// The colors of the text
#define MEDAL_INFO_COLOR_TEXT PRINT_COLOR(1, 2, 0)
#define MEDAL_INFO_COLOR_LABEL PRINT_COLOR(3, 4, 0)

typedef struct {
    u32 cellAnims;
    u32 palette;
    u32 chars;
} MedalInfoCellActorResource;

// What a medal's file of ARCID_MEDAL_DEF holds, as far as the viewer reads it
typedef struct {
    u8 unk0[9];
    // The sequence of the medal's cell actor
    u8 sequence;
    u8 unkA[2];
} MedalInfoMedalData;

struct MedalInfoViewer {
    HeapID heapId;
    TCB *vblankTask;
    CellActorUnit *cellActorUnit;
    CellActor *actors[MEDAL_INFO_ACTOR_COUNT];
    // The graphics of the medal, and of the touch buttons
    MedalInfoCellActorResource res[2];
    // Whether the shown entry has a medal
    BOOL hasMedal;
    u16 state;
    u16 subState;
    PrintQueue *printQueue;
    BmpWindow *window;
    PrintWindow printWindow;
    Font *fontText;
    Font *fontLabel;
    MessageData *messageMain;
    MessageData *messageMedalNames;
    MessageData *messageDescriptions;
    // Whether the window's text is still being printed
    BOOL printing;
    // The scroll of the background, in fixed point
    s32 scroll;
    // How the viewer was closed
    int result;
    MedalInfoViewerParam *param;
    MedalInfoEntry *entry;
    // The place of the shown entry in the param's entries
    s32 index;
};

typedef struct {
    u32 bg;
    BGSetup setup;
    u32 mode;
} MedalInfoBGSetup;

static void MedalInfoViewer_HandleInput(MedalInfoViewer *viewer);
static void MedalInfoViewer_ExitToField(MedalInfoViewer *viewer);
static void MedalInfoViewer_Back(MedalInfoViewer *viewer);
static void MedalInfoViewer_Previous(MedalInfoViewer *viewer);
static void MedalInfoViewer_Next(MedalInfoViewer *viewer);
static void MedalInfoViewer_ShowNext(MedalInfoViewer *viewer);
static void MedalInfoViewer_ShowPrevious(MedalInfoViewer *viewer);
static void MedalInfoViewer_ChangeEntry(MedalInfoViewer *viewer);
static void MedalInfoViewer_SetEntry(MedalInfoViewer *viewer, u32 index);
static void MedalInfoViewer_SetState(MedalInfoViewer *viewer, u16 state);
static void MedalInfoViewer_ScrollBG(MedalInfoViewer *viewer);
static void MedalInfoViewer_Init(MedalInfoViewer *viewer, MedalInfoViewerParam *param);
static void MedalInfoViewer_FreeText(MedalInfoViewer *viewer);
static void MedalInfoViewer_GraphicInit(MedalInfoViewer *viewer);
static void MedalInfoViewer_BGInit(MedalInfoViewer *viewer);
static u32 MedalInfoViewer_GetBG(int index);
static void MedalInfoViewer_GraphicExit(MedalInfoViewer *viewer);
static void MedalInfoViewer_BGExit(MedalInfoViewer *viewer);
static void MedalInfoViewer_WindowInit(MedalInfoViewer *viewer);
static void MedalInfoViewer_WindowExit(MedalInfoViewer *viewer);
static void MedalInfoViewer_PrintQueueInit(MedalInfoViewer *viewer);
static void MedalInfoViewer_PrintQueueExit(MedalInfoViewer *viewer);
static void MedalInfoViewer_PrintMedal(MedalInfoViewer *viewer);
static void MedalInfoViewer_PrintNoMedal(MedalInfoViewer *viewer);
static void MedalInfoViewer_CellActorInit(MedalInfoViewer *viewer);
static void MedalInfoViewer_CellActorExit(MedalInfoViewer *viewer);
static void MedalInfoViewer_VBlank(TCB *tcb, void *data);

static const TouchRect sMedalInfoTouchRects[] = {
    { 168, 192, 232, 0 },
    { 168, 192, 200, 224 },
    { 168, 192, 168, 192 },
    { TOUCH_RECT_END, 0, 0, 0 },
};

static const BGSystemLCDConfig sMedalInfoLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };

static const BGSystemVRAMConfig sMedalInfoVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_16_I,        GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
};

static const MedalInfoBGSetup sMedalInfoBGSetups[MEDAL_INFO_BG_COUNT] = {
    { 0,
      { 0, 0, 0x1000, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x04000), 0x4000,
        GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT },
    { 1,
      { 0, 0, 0x1000, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x04000), 0x4000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT },
    { 2,
      { 0, 0, 0x1000, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x2000), GX_BG_CHARBASE(0x08000), 0x2000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT },
    { 3,
      { 0, 0, 0x1000, 0, BGRES_512x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x3000), GX_BG_CHARBASE(0x14000), 0x8000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT },
    { 4,
      { 0, 0, 0x1000, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x04000), 0x4000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT },
};

MedalInfoViewer *MedalInfoViewer_Create(MedalInfoViewerParam *param) {
    MedalInfoViewer *viewer;
    HeapID heapId = param->heapId;

    viewer = GFL_HeapAllocate(heapId, sizeof(MedalInfoViewer), FALSE, "medal_info_viewer.c", 148);

    MI_CpuFill8(viewer, 0, sizeof(MedalInfoViewer));
    viewer->heapId = heapId;
    MedalInfoViewer_Init(viewer, param);
    MedalInfoViewer_GraphicInit(viewer);
    MedalInfoViewer_PrintQueueInit(viewer);
    GFL_NetSetIconScreen(TRUE, viewer->heapId);
    if (viewer->hasMedal == TRUE) {
        MedalInfoViewer_PrintMedal(viewer);
    } else {
        MedalInfoViewer_PrintNoMedal(viewer);
    }
    return viewer;
}

BOOL MedalInfoViewer_Main(MedalInfoViewer *viewer) {
    BOOL done = FALSE;

    switch (viewer->state) {
    case MEDAL_INFO_STATE_WAIT_PRINT:
        if (!viewer->printing) {
            BmpWindow_FlushChar(viewer->window);
            GFL_BGSystemQueueScriptLoad(MedalInfoViewer_GetBG(MEDAL_INFO_BG_TEXT));
            GFL_FadeSet(3, 16, 0, 0);
            MedalInfoViewer_SetState(viewer, MEDAL_INFO_STATE_FADE_IN);
        }
        break;
    case MEDAL_INFO_STATE_FADE_IN:
        if (!GFL_FadeIsRunning()) {
            MedalInfoViewer_SetState(viewer, MEDAL_INFO_STATE_INPUT);
        }
        break;
    case MEDAL_INFO_STATE_INPUT:
        MedalInfoViewer_ScrollBG(viewer);
        MedalInfoViewer_HandleInput(viewer);
        break;
    case MEDAL_INFO_STATE_CHANGE_ENTRY:
        MedalInfoViewer_ScrollBG(viewer);
        MedalInfoViewer_ChangeEntry(viewer);
        break;
    case MEDAL_INFO_STATE_WAIT_BUTTON:
        if (CellActor_IsAnimActive(viewer->actors[MEDAL_INFO_ACTOR_BACK]) &&
            CellActor_IsAnimActive(viewer->actors[MEDAL_INFO_ACTOR_EXIT])) {
            break;
        }
        GFL_FadeSet(3, 0, 16, 0);
        MedalInfoViewer_SetState(viewer, MEDAL_INFO_STATE_FADE_OUT);
        break;
    case MEDAL_INFO_STATE_FADE_OUT:
        if (!GFL_FadeIsRunning()) {
            MedalInfoViewer_SetState(viewer, MEDAL_INFO_STATE_DONE);
        }
        break;
    case MEDAL_INFO_STATE_DONE:
        viewer->param->selected = viewer->index;
        done = TRUE;
        break;
    }
    viewer->printing = FALSE;
    PrintQueue_Main(viewer->printQueue);
    PrintWindow_Flush(&viewer->printWindow, viewer->printQueue);
    if (PrintWindow_IsPrinted(&viewer->printWindow) == FALSE) {
        viewer->printing = TRUE;
    }
    CellActorSystem_Draw();
    return done;
}

u32 MedalInfoViewer_Delete(MedalInfoViewer *viewer) {
    int result = viewer->result;

    MedalInfoViewer_PrintQueueExit(viewer);
    MedalInfoViewer_GraphicExit(viewer);
    MedalInfoViewer_FreeText(viewer);
    GFL_HeapFree(viewer);
    return result;
}

static void MedalInfoViewer_HandleInput(MedalInfoViewer *viewer) {
    u32 keys = GCTX_HIDGetPressedKeys();
    s32 touch;

    if (viewer->param->mode == MEDAL_INFO_VIEWER_MODE_LIST) {
        if (keys & PAD_KEY_UP) {
            MedalInfoViewer_Previous(viewer);
            return;
        } else if (keys & PAD_KEY_DOWN) {
            MedalInfoViewer_Next(viewer);
            return;
        }
    } else if (viewer->param->mode == MEDAL_INFO_VIEWER_MODE_BACK_OR_FIELD) {
        if (keys & PAD_BUTTON_X) {
            MedalInfoViewer_ExitToField(viewer);
            GCTX_HIDSetUsingTouch(FALSE);
            return;
        }
    }
    if (keys & PAD_BUTTON_B) {
        MedalInfoViewer_Back(viewer);
        GCTX_HIDSetUsingTouch(FALSE);
        return;
    }
    touch = GFL_HIDGetTouchPressedRect(sMedalInfoTouchRects);
    if (viewer->param->mode == MEDAL_INFO_VIEWER_MODE_BACK_OR_FIELD) {
        switch (touch) {
        case MEDAL_INFO_TOUCH_BACK:
            MedalInfoViewer_Back(viewer);
            GCTX_HIDSetUsingTouch(FALSE);
            break;
        case MEDAL_INFO_TOUCH_FIELD:
            MedalInfoViewer_ExitToField(viewer);
            GCTX_HIDSetUsingTouch(TRUE);
            break;
        }
    } else if (viewer->param->mode == MEDAL_INFO_VIEWER_MODE_BACK) {
        if (touch == MEDAL_INFO_TOUCH_BACK) {
            MedalInfoViewer_Back(viewer);
            GCTX_HIDSetUsingTouch(FALSE);
        }
    } else if (viewer->param->mode == MEDAL_INFO_VIEWER_MODE_LIST) {
        switch (touch) {
        case MEDAL_INFO_TOUCH_BACK:
            MedalInfoViewer_Back(viewer);
            GCTX_HIDSetUsingTouch(FALSE);
            break;
        case MEDAL_INFO_TOUCH_PREVIOUS:
            MedalInfoViewer_Previous(viewer);
            break;
        case MEDAL_INFO_TOUCH_FIELD:
            MedalInfoViewer_Next(viewer);
            break;
        }
    }
}

static void MedalInfoViewer_ExitToField(MedalInfoViewer *viewer) {
    CellActor_SetSequence(viewer->actors[MEDAL_INFO_ACTOR_EXIT], MEDAL_INFO_SEQUENCE_EXIT_PRESSED);
    CellActor_SetAutoAnim(viewer->actors[MEDAL_INFO_ACTOR_EXIT], TRUE);
    MedalInfoViewer_SetState(viewer, MEDAL_INFO_STATE_WAIT_BUTTON);
    GFL_SoundSEPlay(SEQ_SE_CLOSE1);
    viewer->result = MEDAL_INFO_RESULT_FIELD;
}

static void MedalInfoViewer_Back(MedalInfoViewer *viewer) {
    CellActor_SetSequence(viewer->actors[MEDAL_INFO_ACTOR_BACK], MEDAL_INFO_SEQUENCE_BACK_PRESSED);
    CellActor_SetAutoAnim(viewer->actors[MEDAL_INFO_ACTOR_BACK], TRUE);
    MedalInfoViewer_SetState(viewer, MEDAL_INFO_STATE_WAIT_BUTTON);
    GFL_SoundSEPlay(SEQ_SE_CANCEL1);
    viewer->result = MEDAL_INFO_RESULT_BACK;
}

static void MedalInfoViewer_Previous(MedalInfoViewer *viewer) {
    if (viewer->index > 0 && viewer->param->count > 1) {
        CellActor_SetSequence(viewer->actors[MEDAL_INFO_ACTOR_PREVIOUS], MEDAL_INFO_SEQUENCE_PREVIOUS_PRESSED);
        CellActor_SetSequence(viewer->actors[MEDAL_INFO_ACTOR_NEXT], MEDAL_INFO_SEQUENCE_NEXT_OFF);
        CellActor_SetAutoAnim(viewer->actors[MEDAL_INFO_ACTOR_PREVIOUS], TRUE);
        CellActor_SetAnimTime(viewer->actors[MEDAL_INFO_ACTOR_PREVIOUS], 0);
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        MedalInfoViewer_ShowPrevious(viewer);
    }
}

static void MedalInfoViewer_Next(MedalInfoViewer *viewer) {
    if (viewer->param->count > viewer->index + 1) {
        CellActor_SetSequence(viewer->actors[MEDAL_INFO_ACTOR_NEXT], MEDAL_INFO_SEQUENCE_NEXT_PRESSED);
        CellActor_SetSequence(viewer->actors[MEDAL_INFO_ACTOR_PREVIOUS], MEDAL_INFO_SEQUENCE_PREVIOUS_OFF);
        CellActor_SetAutoAnim(viewer->actors[MEDAL_INFO_ACTOR_NEXT], TRUE);
        CellActor_SetAnimTime(viewer->actors[MEDAL_INFO_ACTOR_NEXT], 0);
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        MedalInfoViewer_ShowNext(viewer);
    }
}

static void MedalInfoViewer_ShowNext(MedalInfoViewer *viewer) {
    viewer->index++;
    if (viewer->index >= viewer->param->count) {
        viewer->index = 0;
    }
    viewer->entry = &viewer->param->entries[viewer->index];
    MedalInfoViewer_SetState(viewer, MEDAL_INFO_STATE_CHANGE_ENTRY);
}

static void MedalInfoViewer_ShowPrevious(MedalInfoViewer *viewer) {
    viewer->index--;
    if (viewer->index < 0) {
        viewer->index = viewer->param->count - 1;
    }
    viewer->entry = &viewer->param->entries[viewer->index];
    MedalInfoViewer_SetState(viewer, MEDAL_INFO_STATE_CHANGE_ENTRY);
}

static void MedalInfoViewer_ChangeEntry(MedalInfoViewer *viewer) {
    MedalInfoMedalData data;
    ArcTool *arc;

    switch (viewer->subState) {
    case MEDAL_INFO_CHANGE_WAIT_BUTTONS:
        if (CellActor_IsAnimActive(viewer->actors[MEDAL_INFO_ACTOR_PREVIOUS]) &&
            CellActor_IsAnimActive(viewer->actors[MEDAL_INFO_ACTOR_NEXT])) {
            return;
        }
        if (viewer->index <= 0) {
            CellActor_SetSequence(viewer->actors[MEDAL_INFO_ACTOR_PREVIOUS], MEDAL_INFO_SEQUENCE_PREVIOUS_OFF);
        } else {
            CellActor_SetSequence(viewer->actors[MEDAL_INFO_ACTOR_PREVIOUS], MEDAL_INFO_SEQUENCE_PREVIOUS);
        }
        if (viewer->param->count == viewer->index + 1) {
            CellActor_SetSequence(viewer->actors[MEDAL_INFO_ACTOR_NEXT], MEDAL_INFO_SEQUENCE_NEXT_OFF);
        } else {
            CellActor_SetSequence(viewer->actors[MEDAL_INFO_ACTOR_NEXT], MEDAL_INFO_SEQUENCE_NEXT);
        }
        GFL_BitmapFill(BmpWindow_GetBitmap(viewer->window), 0);
        viewer->subState++;
        // fallthrough
    case MEDAL_INFO_CHANGE_LOAD:
        if (viewer->entry->medal >= MEDAL_INFO_NO_MEDAL) {
            viewer->hasMedal = FALSE;
        } else {
            viewer->hasMedal = TRUE;
        }
        arc = GFL_ArcSystemCreateFileHandle(ARCID_MEDAL_DEF, viewer->heapId);
        if (viewer->hasMedal == TRUE) {
            GFL_ArcToolRead(arc, viewer->entry->medal, &data);
            CellActor_SetVisible(viewer->actors[MEDAL_INFO_ACTOR_MEDAL], TRUE);
        } else {
            CellActor_SetVisible(viewer->actors[MEDAL_INFO_ACTOR_MEDAL], FALSE);
            GFL_ArcToolRead(arc, 0, &data);
        }
        CellActor_SetSequence(viewer->actors[MEDAL_INFO_ACTOR_MEDAL], data.sequence);
        GFL_ArcToolFree(arc);
        if (viewer->hasMedal == TRUE) {
            MedalInfoViewer_PrintMedal(viewer);
        } else {
            MedalInfoViewer_PrintNoMedal(viewer);
        }
        arc = GFL_ArcSystemCreateFileHandle(ARCID_MEDAL_INFO_VIEWER, viewer->heapId);
        if (viewer->hasMedal == TRUE) {
            loadBGScreenToVramByFileNoReserveNegAlign(arc, 5, MedalInfoViewer_GetBG(MEDAL_INFO_BG_PANEL), 0, 0, FALSE,
                                                      viewer->heapId);
        } else {
            loadBGScreenToVramByFileNoReserveNegAlign(arc, 4, MedalInfoViewer_GetBG(MEDAL_INFO_BG_PANEL), 0, 0, FALSE,
                                                      viewer->heapId);
        }
        GFL_ArcToolFree(arc);
        viewer->printing = TRUE;
        viewer->subState++;
        // fallthrough
    case MEDAL_INFO_CHANGE_WAIT_PRINT:
        if (!viewer->printing) {
            BmpWindow_FlushChar(viewer->window);
            GFL_BGSystemQueueScriptLoad(MedalInfoViewer_GetBG(MEDAL_INFO_BG_TEXT));
            MedalInfoViewer_SetState(viewer, MEDAL_INFO_STATE_INPUT);
        }
        break;
    }
}

static void MedalInfoViewer_SetEntry(MedalInfoViewer *viewer, u32 index) {
    viewer->index = index;
    viewer->entry = &viewer->param->entries[index];
}

static void MedalInfoViewer_SetState(MedalInfoViewer *viewer, u16 state) {
    viewer->state = state;
    viewer->subState = 0;
}

static void MedalInfoViewer_ScrollBG(MedalInfoViewer *viewer) {
    viewer->scroll += FX32_HALF;
    if (viewer->scroll >> FX32_SHIFT > 256) {
        viewer->scroll = 0;
    }
    GFL_BGSystemMoveBGRequest(MedalInfoViewer_GetBG(MEDAL_INFO_BG_MEDAL), BG_MOVE_SET_X,
                              -(viewer->scroll >> FX32_SHIFT));
    GFL_BGSystemMoveBGRequest(MedalInfoViewer_GetBG(MEDAL_INFO_BG_SUB), BG_MOVE_SET_X, -(viewer->scroll >> FX32_SHIFT));
}

static void MedalInfoViewer_Init(MedalInfoViewer *viewer, MedalInfoViewerParam *param) {
    HeapID heapId;

    viewer->param = param;
    heapId = viewer->heapId;
    MedalInfoViewer_SetEntry(viewer, param->startIndex);
    if (viewer->entry->medal >= MEDAL_INFO_NO_MEDAL) {
        viewer->hasMedal = FALSE;
    } else {
        viewer->hasMedal = TRUE;
    }
    viewer->fontText = GFL_FontCreate(ARCID_FONT, 0, 0, 0, heapId);
    viewer->fontLabel = GFL_FontCreate(ARCID_FONT, 2, 0, 0, heapId);
    viewer->messageMain = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_MEDAL_INFO_VIEWER, heapId);
    viewer->messageMedalNames = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_MEDAL_NAMES, heapId);
    viewer->messageDescriptions =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_MEDAL_DESCRIPTIONS, heapId);
    viewer->printing = TRUE;
    viewer->scroll = 0;
}

static void MedalInfoViewer_FreeText(MedalInfoViewer *viewer) {
    GFL_MessageDataFree(viewer->messageMain);
    GFL_MessageDataFree(viewer->messageDescriptions);
    GFL_MessageDataFree(viewer->messageMedalNames);
    GFL_FontFree(viewer->fontLabel);
    GFL_FontFree(viewer->fontText);
}

static void MedalInfoViewer_GraphicInit(MedalInfoViewer *viewer) {
    G2_BlendNone();
    G2S_BlendNone();
    GFL_BGSystemInitVRAM(GX_VRAM_NONE);
    GFL_BGSystemSetVRAMBanks(&sMedalInfoVRAMConfig);
    GFL_BGSystemSetDisplayLayout(0);
    GFL_BGSystemEnableEngines();
    GFL_BGSystemDisableAllA();
    GFL_TextRndInitColorIndexLUT();
    MedalInfoViewer_BGInit(viewer);
    MedalInfoViewer_CellActorInit(viewer);
    MedalInfoViewer_WindowInit(viewer);
    viewer->vblankTask = GFL_VBlankTCBAdd(MedalInfoViewer_VBlank, viewer, 0);
}

static void MedalInfoViewer_BGInit(MedalInfoViewer *viewer) {
    HeapID heapId = viewer->heapId;
    ArcTool *bgArc;
    ArcTool *commonArc;
    u8 rank;
    int i;

    GFL_BGSystemCreate(heapId);
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG1, GX_BLEND_PLANEMASK_BG0, 16, 5);
    GFL_BGSystemSetLCDConfig(&sMedalInfoLCDConfig);
    for (i = 0; i < MEDAL_INFO_BG_COUNT; i++) {
        GFL_BGSystemCreateBG(sMedalInfoBGSetups[i].bg, &sMedalInfoBGSetups[i].setup, sMedalInfoBGSetups[i].mode);
        GFL_BGSystemSetBGEnabled(sMedalInfoBGSetups[i].bg, TRUE);
    }
    bgArc = GFL_ArcSystemCreateFileHandle(ARCID_MEDAL_INFO_VIEWER, heapId);
    commonArc = GFL_ArcSystemCreateFileHandle(ARCID_APP_MENU_COMMON, heapId);
    if (viewer->param->mode != MEDAL_INFO_VIEWER_MODE_LIST) {
        rank = viewer->entry->rank;
        if (rank == MEDAL_RANK_MAX && getGameVersion() == VERSION_BLACK2) {
            rank++;
        }
    } else {
        rank = 7;
    }
    GFL_G2DIOLoadArcNCLR(bgArc, 0, 0, rank * 32, 0, 0x20, heapId);
    GFL_G2DIOLoadArcNCLRDefault(commonArc, 27, 0, 0x20, 0x20, heapId);
    GFL_G2DIOLoadArcNCLR(bgArc, 0, 0, 0xc0, 0x40, 0x20, heapId);
    GFL_BGSystemLoadArcNCGRStatic(bgArc, 1, MedalInfoViewer_GetBG(MEDAL_INFO_BG_MEDAL), 0, 0, FALSE, heapId);
    GFL_BGSystemLoadArcNCGRStatic(commonArc, 28, MedalInfoViewer_GetBG(MEDAL_INFO_BG_BUTTONS), 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(bgArc, 2, MedalInfoViewer_GetBG(MEDAL_INFO_BG_MEDAL), 0, 0, FALSE,
                                              heapId);
    if (viewer->hasMedal == TRUE) {
        if (viewer->param->mode == MEDAL_INFO_VIEWER_MODE_LIST) {
            loadBGScreenToVramByFileNoReserveNegAlign(bgArc, 5, MedalInfoViewer_GetBG(MEDAL_INFO_BG_PANEL), 0, 0, FALSE,
                                                      heapId);
        } else {
            loadBGScreenToVramByFileNoReserveNegAlign(bgArc, 3, MedalInfoViewer_GetBG(MEDAL_INFO_BG_PANEL), 0, 0, FALSE,
                                                      heapId);
        }
    } else {
        loadBGScreenToVramByFileNoReserveNegAlign(bgArc, 4, MedalInfoViewer_GetBG(MEDAL_INFO_BG_PANEL), 0, 0, FALSE,
                                                  heapId);
    }
    loadBGScreenToVramByFileNoReserveNegAlign(commonArc, 29, MedalInfoViewer_GetBG(MEDAL_INFO_BG_BUTTONS), 0, 0, FALSE,
                                              heapId);
    GFL_G2DIOLoadArcNCLR(bgArc, 0, 4, rank * 32, 0, 0x20, heapId);
    GFL_BGSystemLoadArcNCGRStatic(bgArc, 1, MedalInfoViewer_GetBG(MEDAL_INFO_BG_SUB), 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(bgArc, 6, MedalInfoViewer_GetBG(MEDAL_INFO_BG_SUB), 0, 0, FALSE, heapId);
    GFL_ArcToolFree(bgArc);
    GFL_ArcToolFree(commonArc);
    GFL_BGSystemSetScriptPaletteNumber(MedalInfoViewer_GetBG(MEDAL_INFO_BG_BUTTONS), 0, 0, 32, 24, 1);
    GFL_BGSystemLoadScript(MedalInfoViewer_GetBG(MEDAL_INFO_BG_BUTTONS));
}

static u32 MedalInfoViewer_GetBG(int index) {
    return sMedalInfoBGSetups[index].bg;
}

static void MedalInfoViewer_GraphicExit(MedalInfoViewer *viewer) {
    GFL_TCBRemove(viewer->vblankTask);
    MedalInfoViewer_WindowExit(viewer);
    MedalInfoViewer_CellActorExit(viewer);
    MedalInfoViewer_BGExit(viewer);
}

static void MedalInfoViewer_BGExit(MedalInfoViewer *viewer) {
    int i;

    for (i = 0; i < MEDAL_INFO_BG_COUNT; i++) {
        GFL_BGSystemClearBG(sMedalInfoBGSetups[i].bg);
        GFL_BGSystemReleaseBG(sMedalInfoBGSetups[i].bg);
    }
    G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, 0, 0, 31, 0);
    GFL_BGSystemFree();
}

static void MedalInfoViewer_WindowInit(MedalInfoViewer *viewer) {
    BmpWindow_InitAllocator(viewer->heapId);
    viewer->window = BmpWindow_CreateDynamic(MedalInfoViewer_GetBG(MEDAL_INFO_BG_TEXT), 0, 0, 32, 24, 2, TRUE);
    BmpWindow_FlushMap(viewer->window);
    PrintWindow_Init(&viewer->printWindow, viewer->window);
}

static void MedalInfoViewer_WindowExit(MedalInfoViewer *viewer) {
    BmpWindow_Free(viewer->window);
    BmpWindow_FreeAllocator();
}

static void MedalInfoViewer_PrintQueueInit(MedalInfoViewer *viewer) {
    viewer->printQueue = PrintQueue_CreateDefault(viewer->heapId);
}

static void MedalInfoViewer_PrintQueueExit(MedalInfoViewer *viewer) {
    PrintQueue_Clear(viewer->printQueue);
    PrintQueue_Free(viewer->printQueue);
}

// Prints the title, the medal count, the medal's name and description, and for a Join Avenue visitor the date
static void MedalInfoViewer_PrintMedal(MedalInfoViewer *viewer) {
    WordSet *wordSet = GFL_WordSetSystemCreateDefault(viewer->heapId);
    StringBuf *buf = GFL_StringBufCreate(49, viewer->heapId);
    StringBuf *fmt = GFL_MessageDataLoadStringBufferNew(viewer->messageMain, MedalInfoViewer_Text_SMedalRally);

    GFL_WordSetSetStringBuffer(wordSet, 0, viewer->entry->name, 0, 1, 2);
    GFL_WordSetFormatStringBuffer(wordSet, buf, fmt);
    PrintWindow_Print(&viewer->printWindow, viewer->printQueue, 8, 8, buf, viewer->fontText, MEDAL_INFO_COLOR_TEXT);
    GFL_StringBufFree(buf);
    GFL_StringBufFree(fmt);

    buf = GFL_MessageDataLoadStringBufferNew(viewer->messageMain, MedalInfoViewer_Text_MedalsReceived);
    PrintWindow_Print(&viewer->printWindow, viewer->printQueue, 128, 29, buf, viewer->fontLabel,
                      MEDAL_INFO_COLOR_LABEL);
    GFL_StringBufFree(buf);

    buf = GFL_StringBufCreate(49, viewer->heapId);
    fmt = GFL_MessageDataLoadStringBufferNew(viewer->messageMain, MedalInfoViewer_Text_Empty_2);
    WordSetNumber(wordSet, 0, viewer->entry->count, 3, NUMBER_PAD_SPACE, TRUE);
    GFL_WordSetFormatStringBuffer(wordSet, buf, fmt);
    PrintWindow_Print(&viewer->printWindow, viewer->printQueue, 216, 28, buf, viewer->fontText, MEDAL_INFO_COLOR_TEXT);
    GFL_StringBufFree(buf);
    GFL_StringBufFree(fmt);

    buf = GFL_MessageDataLoadStringBufferNew(viewer->messageMain, MedalInfoViewer_Text_FavoriteMedal);
    PrintWindow_Print(&viewer->printWindow, viewer->printQueue, 48, 49, buf, viewer->fontLabel, MEDAL_INFO_COLOR_LABEL);
    GFL_StringBufFree(buf);

    buf = GFL_StringBufCreate(49, viewer->heapId);
    fmt = GFL_MessageDataLoadStringBufferNew(viewer->messageMain, MedalInfoViewer_Text_Empty);
    loadMedalNameToStringBuffer(wordSet, 0, viewer->entry->medal);
    GFL_WordSetFormatStringBuffer(wordSet, buf, fmt);
    PrintWindow_Print(&viewer->printWindow, viewer->printQueue, 48, 64, buf, viewer->fontText, MEDAL_INFO_COLOR_TEXT);
    GFL_StringBufFree(buf);
    GFL_StringBufFree(fmt);

    if (viewer->param->mode != MEDAL_INFO_VIEWER_MODE_LIST) {
        buf = GFL_MessageDataLoadStringBufferNew(viewer->messageMain, MedalInfoViewer_Text_Received);
        PrintWindow_Print(&viewer->printWindow, viewer->printQueue, 48, 85, buf, viewer->fontLabel,
                          MEDAL_INFO_COLOR_LABEL);
        GFL_StringBufFree(buf);

        buf = GFL_StringBufCreate(49, viewer->heapId);
        fmt = GFL_MessageDataLoadStringBufferNew(viewer->messageMain, MedalInfoViewer_Text_20);
        WordSetNumber(wordSet, 0, viewer->entry->year, 2, NUMBER_PAD_ZERO, TRUE);
        WordSetNumber(wordSet, 1, viewer->entry->month, 2, NUMBER_PAD_NONE, TRUE);
        WordSetNumber(wordSet, 2, viewer->entry->day, 2, NUMBER_PAD_NONE, TRUE);
        GFL_WordSetFormatStringBuffer(wordSet, buf, fmt);
        PrintWindow_Print(&viewer->printWindow, viewer->printQueue, 152, 84, buf, viewer->fontText,
                          MEDAL_INFO_COLOR_TEXT);
        GFL_StringBufFree(buf);
        GFL_StringBufFree(fmt);
    }
    buf = GFL_MessageDataLoadStringBufferNew(viewer->messageDescriptions, viewer->entry->medal);
    PrintWindow_Print(&viewer->printWindow, viewer->printQueue, 16, 108, buf, viewer->fontText, MEDAL_INFO_COLOR_TEXT);
    GFL_StringBufFree(buf);
    GFL_WordSetSystemFree(wordSet);
}

// Prints the title and the medal count of an entry with no medal
static void MedalInfoViewer_PrintNoMedal(MedalInfoViewer *viewer) {
    WordSet *wordSet = GFL_WordSetSystemCreateDefault(viewer->heapId);
    StringBuf *buf = GFL_StringBufCreate(49, viewer->heapId);
    StringBuf *fmt = GFL_MessageDataLoadStringBufferNew(viewer->messageMain, MedalInfoViewer_Text_SMedalRally);

    GFL_WordSetSetStringBuffer(wordSet, 0, viewer->entry->name, 0, 1, 2);
    GFL_WordSetFormatStringBuffer(wordSet, buf, fmt);
    PrintWindow_Print(&viewer->printWindow, viewer->printQueue, 8, 8, buf, viewer->fontText, MEDAL_INFO_COLOR_TEXT);
    GFL_StringBufFree(buf);
    GFL_StringBufFree(fmt);

    buf = GFL_MessageDataLoadStringBufferNew(viewer->messageMain, MedalInfoViewer_Text_MedalsReceived);
    PrintWindow_Print(&viewer->printWindow, viewer->printQueue, 128, 57, buf, viewer->fontLabel,
                      MEDAL_INFO_COLOR_LABEL);
    GFL_StringBufFree(buf);

    buf = GFL_StringBufCreate(49, viewer->heapId);
    fmt = GFL_MessageDataLoadStringBufferNew(viewer->messageMain, MedalInfoViewer_Text_Empty_2);
    WordSetNumber(wordSet, 0, viewer->entry->count, 3, NUMBER_PAD_SPACE, TRUE);
    GFL_WordSetFormatStringBuffer(wordSet, buf, fmt);
    PrintWindow_Print(&viewer->printWindow, viewer->printQueue, 216, 56, buf, viewer->fontText, MEDAL_INFO_COLOR_TEXT);
    GFL_StringBufFree(buf);
    GFL_StringBufFree(fmt);

    buf = GFL_MessageDataLoadStringBufferNew(viewer->messageMain, MedalInfoViewer_Text_FavoriteMedal);
    PrintWindow_Print(&viewer->printWindow, viewer->printQueue, 8, 77, buf, viewer->fontLabel, MEDAL_INFO_COLOR_LABEL);
    GFL_StringBufFree(buf);

    buf = GFL_MessageDataLoadStringBufferNew(viewer->messageMain, MedalInfoViewer_Text_None);
    PrintWindow_Print(&viewer->printWindow, viewer->printQueue, 8, 92, buf, viewer->fontText, MEDAL_INFO_COLOR_TEXT);
    GFL_StringBufFree(buf);
    GFL_WordSetSystemFree(wordSet);
}

static void MedalInfoViewer_CellActorInit(MedalInfoViewer *viewer) {
    HeapID heapId = viewer->heapId;
    CellActorSystemSetup setup = { 0, 0, 0, 512, 4, 124, 4, 124, 0, 32, 32, 32, 32, 16, 16 };
    MedalInfoCellActorResource *res;
    ArcTool *arcs[2];
    ArcTool *medalArc;
    CellActorSetup actorSetup;
    MedalInfoMedalData data;
    int i;

    CellActorSystem_Create(&setup, &sMedalInfoVRAMConfig, heapId);
    viewer->cellActorUnit = CellActorUnit_Create(128, 1, heapId);
    CellActorUnit_UseSystemRenderer(viewer->cellActorUnit);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);

    res = viewer->res;
    arcs[1] = GFL_ArcSystemCreateFileHandle(ARCID_APP_MENU_COMMON, heapId);
    arcs[0] = GFL_ArcSystemCreateFileHandle(ARCID_MEDAL, heapId);
    res[0].cellAnims = CellActorSystem_LoadCellAnims(arcs[0], 2, 3, heapId);
    res[0].palette = CellActorSystem_LoadPlttRange(arcs[0], 0, CELL_ACTOR_VRAM_BOTH, 0, 0, 6, heapId);
    res[0].chars = CellActorSystem_LoadChars(arcs[0], 1, FALSE, CELL_ACTOR_VRAM_BOTH, heapId);
    res[1].cellAnims = CellActorSystem_LoadCellAnims(arcs[1], 23, 26, heapId);
    res[1].palette = CellActorSystem_LoadPlttRange(arcs[1], 19, CELL_ACTOR_VRAM_MAIN, 0xc0, 0, 4, heapId);
    res[1].chars = CellActorSystem_LoadChars(arcs[1], 20, FALSE, CELL_ACTOR_VRAM_MAIN, heapId);
    for (i = 0; i < 2; i++) {
        GFL_ArcToolFree(arcs[i]);
    }

    MI_CpuFill8(&actorSetup, 0, sizeof(CellActorSetup));
    medalArc = GFL_ArcSystemCreateFileHandle(ARCID_MEDAL_DEF, heapId);
    if (viewer->hasMedal == TRUE) {
        GFL_ArcToolRead(medalArc, viewer->entry->medal, &data);
    } else {
        GFL_ArcToolRead(medalArc, 0, &data);
    }
    actorSetup.x = 24;
    actorSetup.y = 64;
    actorSetup.bgPriority = 1;
    actorSetup.priority = 0;
    viewer->actors[MEDAL_INFO_ACTOR_MEDAL] =
        CellActor_Create(viewer->cellActorUnit, viewer->res[0].chars, viewer->res[0].palette, viewer->res[0].cellAnims,
                         &actorSetup, CELL_ACTOR_SURFACE_MAIN, heapId);
    CellActor_SetSequence(viewer->actors[MEDAL_INFO_ACTOR_MEDAL], data.sequence);
    GFL_ArcToolFree(medalArc);
    if (viewer->hasMedal == TRUE) {
        CellActor_SetVisible(viewer->actors[MEDAL_INFO_ACTOR_MEDAL], TRUE);
    } else {
        CellActor_SetVisible(viewer->actors[MEDAL_INFO_ACTOR_MEDAL], FALSE);
    }

    MI_CpuFill8(&actorSetup, 0, sizeof(CellActorSetup));
    actorSetup.bgPriority = 0;
    actorSetup.priority = 0;
    actorSetup.x = 232;
    actorSetup.y = 168;
    viewer->actors[MEDAL_INFO_ACTOR_BACK] =
        CellActor_Create(viewer->cellActorUnit, viewer->res[1].chars, viewer->res[1].palette, viewer->res[1].cellAnims,
                         &actorSetup, CELL_ACTOR_SURFACE_MAIN, heapId);
    CellActor_SetSequence(viewer->actors[MEDAL_INFO_ACTOR_BACK], MEDAL_INFO_SEQUENCE_BACK);

    MI_CpuFill8(&actorSetup, 0, sizeof(CellActorSetup));
    actorSetup.bgPriority = 0;
    actorSetup.priority = 0;
    actorSetup.x = 200;
    actorSetup.y = 168;
    viewer->actors[MEDAL_INFO_ACTOR_EXIT] =
        CellActor_Create(viewer->cellActorUnit, viewer->res[1].chars, viewer->res[1].palette, viewer->res[1].cellAnims,
                         &actorSetup, CELL_ACTOR_SURFACE_MAIN, heapId);
    CellActor_SetSequence(viewer->actors[MEDAL_INFO_ACTOR_EXIT], 0);
    CellActor_SetVisible(viewer->actors[MEDAL_INFO_ACTOR_EXIT], TRUE);
    if (viewer->param->mode == MEDAL_INFO_VIEWER_MODE_BACK_OR_FIELD) {
        CellActor_SetVisible(viewer->actors[MEDAL_INFO_ACTOR_EXIT], TRUE);
    } else {
        CellActor_SetVisible(viewer->actors[MEDAL_INFO_ACTOR_EXIT], FALSE);
    }

    if (viewer->param->mode == MEDAL_INFO_VIEWER_MODE_LIST) {
        MI_CpuFill8(&actorSetup, 0, sizeof(CellActorSetup));
        actorSetup.bgPriority = 0;
        actorSetup.priority = 0;
        actorSetup.x = 168;
        actorSetup.y = 168;
        viewer->actors[MEDAL_INFO_ACTOR_PREVIOUS] =
            CellActor_Create(viewer->cellActorUnit, viewer->res[1].chars, viewer->res[1].palette,
                             viewer->res[1].cellAnims, &actorSetup, CELL_ACTOR_SURFACE_MAIN, heapId);
        if (viewer->index == 0) {
            CellActor_SetSequence(viewer->actors[MEDAL_INFO_ACTOR_PREVIOUS], MEDAL_INFO_SEQUENCE_PREVIOUS_OFF);
        } else {
            CellActor_SetSequence(viewer->actors[MEDAL_INFO_ACTOR_PREVIOUS], MEDAL_INFO_SEQUENCE_PREVIOUS);
        }
        CellActor_SetVisible(viewer->actors[MEDAL_INFO_ACTOR_PREVIOUS], TRUE);

        MI_CpuFill8(&actorSetup, 0, sizeof(CellActorSetup));
        actorSetup.bgPriority = 0;
        actorSetup.priority = 0;
        actorSetup.x = 200;
        actorSetup.y = 168;
        viewer->actors[MEDAL_INFO_ACTOR_NEXT] =
            CellActor_Create(viewer->cellActorUnit, viewer->res[1].chars, viewer->res[1].palette,
                             viewer->res[1].cellAnims, &actorSetup, CELL_ACTOR_SURFACE_MAIN, heapId);
        if (viewer->param->count == viewer->index + 1) {
            CellActor_SetSequence(viewer->actors[MEDAL_INFO_ACTOR_NEXT], MEDAL_INFO_SEQUENCE_NEXT_OFF);
        } else {
            CellActor_SetSequence(viewer->actors[MEDAL_INFO_ACTOR_NEXT], MEDAL_INFO_SEQUENCE_NEXT);
        }
        CellActor_SetVisible(viewer->actors[MEDAL_INFO_ACTOR_NEXT], TRUE);
    }
}

static void MedalInfoViewer_CellActorExit(MedalInfoViewer *viewer) {
    int i;

    for (i = 0; i < MEDAL_INFO_ACTOR_COUNT; i++) {
        if (viewer->actors[i] != NULL) {
            CellActor_Delete(viewer->actors[i]);
        }
    }
    CellActorSystem_FreeCellAnims(viewer->res[0].cellAnims);
    CellActorSystem_FreeChars(viewer->res[0].chars);
    CellActorSystem_FreePltt(viewer->res[0].palette);
    CellActorSystem_FreeCellAnims(viewer->res[1].cellAnims);
    CellActorSystem_FreeChars(viewer->res[1].chars);
    CellActorSystem_FreePltt(viewer->res[1].palette);
    if (viewer->cellActorUnit != NULL) {
        CellActorUnit_Delete(viewer->cellActorUnit);
    }
    CellActorSystem_Delete();
}

static void MedalInfoViewer_VBlank(TCB *tcb, void *data) {
    CellActorSystem_VBlank();
}
