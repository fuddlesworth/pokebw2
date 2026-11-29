// The ROM names this file staff_roll_main.c.
#include "types.h"
#include "app/ui/ui_scene.h"
#include "constants/arc.h"
#include "constants/text_banks.h"
#include "demo/ending/ending_staff_roll.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_calculation_tool.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nitro/os.h"
#include "nnsys/g2d.h"
#include "system/game/game_main.h"
#include "system/player/player_my_status.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_wipe.h"

// The credits: lines of names that scroll up from the bottom screen to the top one, titles that fade in and out, and
// the pictures of the player's journey between them, all read from a list in the end archive. The names are ours

// Black 2's credits are on black and White 2's on white, and each version has its own pictures and actor
#ifdef BLACK2
#define BACKGROUND_COLOR GX_RGB(0, 0, 0)
#define WIPE_COLOR WIPE_COLOR_BLACK
// A master brightness or brightness blend toward the background color
#define FADE_BRIGHTNESS(value) (-(value))
#define COPYRIGHT_PALETTE 1
#define ACTOR_PALETTE_FILE 6
#define ACTOR_CHAR_FILE 7
#define ACTOR_CELL_FILE 8
#define ACTOR_ANIM_FILE 9
#define LAST_PICTURE_FILE 10
#define PICTURE_VERSION_OFFSET 0
#else
#define BACKGROUND_COLOR 0xffff
#define WIPE_COLOR WIPE_COLOR_WHITE
#define FADE_BRIGHTNESS(value) (value)
#define COPYRIGHT_PALETTE 2
#define ACTOR_PALETTE_FILE 13
#define ACTOR_CHAR_FILE 14
#define ACTOR_CELL_FILE 15
#define ACTOR_ANIM_FILE 16
#define LAST_PICTURE_FILE 17
#define PICTURE_VERSION_OFFSET 6
#endif

// The bitmaps the pairs of lines are drawn into ahead of time
#define LINE_BITMAP_MAX 64

// The screens a title or a picture is shown on
#define SCREEN_TOP (1 << 0)
#define SCREEN_BOTTOM (1 << 1)

// The steps of the staff roll
enum {
    SEQUENCE_INIT,
    SEQUENCE_WAIT_WIPE,
    SEQUENCE_EXIT,
    SEQUENCE_LOGO,
    SEQUENCE_ROLL,
    SEQUENCE_COPYRIGHT,
    SEQUENCE_END,
};

// The states of the roll, which the commands of the list set
enum {
    ROLL_READ,
    ROLL_WAIT,
    ROLL_FADE_IN,
    ROLL_FADE_OUT,
    ROLL_UNUSED,
    ROLL_END,
};

// The steps of the logo, of the copyright screens, and of the fades of the titles and of the logo
enum {
    LOGO_WAIT,
    LOGO_FADE,
    LOGO_HOLD,
};

enum {
    COPYRIGHT_LOAD_FIRST,
    COPYRIGHT_SHOW_FIRST,
    COPYRIGHT_LOAD_SECOND,
    COPYRIGHT_SHOW_SECOND,
};

enum {
    FADE_IN_START,
    FADE_IN_RUN,
};

enum {
    FADE_OUT_START,
    FADE_OUT_RUN,
    FADE_OUT_END,
};

enum {
    LOGO_FADE_START,
    LOGO_FADE_IN,
    LOGO_FADE_WAIT,
    LOGO_FADE_OUT,
};

// The commands of the list
enum {
    COMMAND_LINE,
    COMMAND_FADE_IN,
    COMMAND_FADE_OUT,
    COMMAND_SCROLL_START,
    COMMAND_SCROLL_STOP,
    COMMAND_END,
    COMMAND_YIELD,
    COMMAND_LINE_AT,
    COMMAND_PICTURE,
    COMMAND_LAST_PICTURE,
};

// How a line is aligned on its x, or for a picture command, the one screen it shows on
enum {
    ALIGN_LEFT,
    ALIGN_RIGHT,
    ALIGN_CENTER,
    ALIGN_PICTURE_TOP,
    ALIGN_PICTURE_BOTTOM,
};

// The states of a picture
enum {
    PICTURE_NONE,
    PICTURE_START,
    PICTURE_LOAD_CHAR,
    PICTURE_LOAD_SCREEN,
    PICTURE_SHOW,
    PICTURE_FADE_IN,
    PICTURE_WAIT,
    PICTURE_FADE_OUT,
    PICTURE_LAST_START,
    PICTURE_END,
};

// The files of a picture, which come in one for each gender
enum {
    PICTURE_FILE_PALETTE,
    PICTURE_FILE_CHAR,
    PICTURE_FILE_SCREEN,
};

// The message of a line that has none
#define LINE_NO_MESSAGE 0xffff

// An entry of the list, file 1 of the end archive
typedef struct {
    u32 messageId;
    // The frames to wait after it, or the y of a title
    u16 wait;
    u8 command;
    // The screens of a title or a picture, the picture's index, or how far ahead the line of COMMAND_LINE_AT is
    u8 arg;
    u8 color;
    u8 font;
    // How the line is aligned, or the screen of a picture
    u16 align;
    // The x of the line, or the frames a picture fades over
    s16 x;
    s16 offset;
} StaffRollLine;

typedef struct {
    GFLBitmap *bitmap;
    u32 line;
} StaffRollLineBitmap;

typedef struct {
    u8 state;
    u8 screens;
    // Which eighth of the characters is loaded next
    u8 part;
    u8 index;
    s32 frame;
    s32 fadeFrames;
    s32 wait;
    // The last picture, which fades the brightness and shows the actor
    BOOL isLast;
    NNSG2dCharacterData *charData;
    NNSG2dScreenData *screenData;
    u32 unk1C;
    void *charFile;
    void *screenFile;
} StaffRollPicture;

typedef struct {
    CellActorUnit *unit;
    CellActor *actor;
    u32 palette;
    u32 chars;
    u32 cellAnims;
} StaffRollCellActor;

typedef struct {
    StaffRollParam *param;
    ArcTool *arc;
    TCB *vblankTask;
    Font *fonts[2];
    MessageData *messageData;
    StringBuf *stringBuffer;
    StaffRollLineBitmap lineBitmaps[LINE_BITMAP_MAX];
    u16 lineBitmapCount;
    u8 drawnLineBitmaps;
    u8 shownLineBitmaps;
    BmpWindow *topWindow;
    u32 unk224;
    BmpWindow *bottomWindow;
    u32 unk22C;
    // The windows whose characters are copied at the next VBlank, SCREEN_*
    u8 flushScreens;
    // What the last fade command gave
    u8 fadeArg;
    u8 fadeState;
    u8 fadeScreens;
    s8 fadeAlpha;
    u16 logoFrame;
    u8 unk238;
    // Runs the credits four times faster, which nothing sets
    u8 fastForward;
    StaffRollLine *lines;
    u16 lineIndex;
    s16 waitFrames;
    fx32 scrollFraction;
    BOOL scrolling;
    u32 frames;
    u32 seq;
    u32 state;
    u32 nextSequence;
    StaffRollPicture picture;
    StaffRollCellActor cellActor;
} StaffRollWork;

typedef u32 (*StaffRollSequenceFunction)(StaffRollWork *work);
typedef BOOL (*StaffRollCommandFunction)(StaffRollWork *work, StaffRollLine *line);

static BOOL StaffRoll_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL StaffRoll_Main(GameProc *proc, u32 *state, void *param, void *work);
static BOOL StaffRoll_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL StaffRoll_Update(StaffRollWork *work);
static u32 StaffRollSequence_Init(StaffRollWork *work);
static u32 StaffRollSequence_WaitWipe(StaffRollWork *work);
static u32 StaffRollSequence_Exit(StaffRollWork *work);
static u32 StaffRollSequence_Logo(StaffRollWork *work);
static u32 StaffRollSequence_Roll(StaffRollWork *work);
static u32 StaffRollSequence_Copyright(StaffRollWork *work);
static void StaffRoll_InitVRAM(void);
static inline void StaffRoll_InitTopPictureBG(void);
static inline void StaffRoll_InitBottomPictureBG(void);
static void StaffRoll_InitBG(void);
static inline void StaffRoll_InitBottomWindowBG(void);
static void StaffRoll_FreeBG(void);
static void StaffRoll_LoadGraphics(ArcTool *arc);
static void StaffRoll_InitCellActor(ArcTool *arc, StaffRollCellActor *cellActor);
static void StaffRoll_FreeCellActor(StaffRollCellActor *cellActor);
static void StaffRollPicture_Init(StaffRollPicture *picture);
static void StaffRollPicture_Free(StaffRollPicture *picture);
static void StaffRoll_VBlank(TCB *tcb, void *data);
static void StaffRoll_InitVBlank(StaffRollWork *work);
static void StaffRoll_FreeVBlank(StaffRollWork *work);
static void StaffRoll_InitMessage(StaffRollWork *work);
static void StaffRoll_FreeMessage(StaffRollWork *work);
static void StaffRoll_CreateLineBitmaps(StaffRollWork *work);
static void StaffRoll_FreeLineBitmaps(StaffRollWork *work);
static void StaffRoll_DrawLineBitmap(StaffRollWork *work, GFLBitmap *bitmap, u32 index);
static void StaffRoll_DrawNextLineBitmap(StaffRollWork *work);
static void StaffRoll_ShowLineBitmap(StaffRollWork *work);
static void StaffRoll_LoadLines(StaffRollWork *work);
static void StaffRoll_FreeLines(StaffRollWork *work);
static void StaffRoll_InitWindows(StaffRollWork *work);
static void StaffRoll_FreeWindows(StaffRollWork *work);
static void StaffRoll_RequestFlush(StaffRollWork *work, u32 screens);
static void StaffRoll_Flush(StaffRollWork *work);
static u32 StaffRoll_StartWipeIn(StaffRollWork *work, u32 nextSequence);
static u32 StaffRoll_StartWipeOut(StaffRollWork *work, u32 nextSequence);
static void StaffRoll_ScrollTile(u32 *tile, u32 *above, u32 rows);
static void StaffRoll_Scroll(StaffRollWork *work);
static void StaffRoll_DrawLine(StaffRollWork *work, StaffRollLine *line, GFLBitmap *bitmap, int y);
static void StaffRoll_DrawLineBelow(StaffRollWork *work, StaffRollLine *line);
static void StaffRoll_DrawTitle(StaffRollWork *work, StaffRollLine *line);
static BOOL StaffRoll_FadeIn(StaffRollWork *work);
static BOOL StaffRoll_FadeOut(StaffRollWork *work);
static BOOL StaffRoll_UpdateLogo(StaffRollWork *work);
static void StaffRollPicture_Update(StaffRollWork *work, StaffRollPicture *picture);
static BOOL StaffRollPicture_Fade(StaffRollPicture *picture, BOOL out, u8 fastForward);
static u32 StaffRollPicture_GetFileID(StaffRollPicture *picture, u32 kind, u32 gender);
static BOOL StaffRollCommand_Line(StaffRollWork *work, StaffRollLine *line);
static BOOL StaffRollCommand_FadeIn(StaffRollWork *work, StaffRollLine *line);
static BOOL StaffRollCommand_FadeOut(StaffRollWork *work, StaffRollLine *line);
static BOOL StaffRollCommand_ScrollStart(StaffRollWork *work, StaffRollLine *line);
static BOOL StaffRollCommand_ScrollStop(StaffRollWork *work, StaffRollLine *line);
static BOOL StaffRollCommand_End(StaffRollWork *work, StaffRollLine *line);
static BOOL StaffRollCommand_Yield(StaffRollWork *work, StaffRollLine *line);
static BOOL StaffRollCommand_LineAt(StaffRollWork *work, StaffRollLine *line);
static BOOL StaffRollCommand_Picture(StaffRollWork *work, StaffRollLine *line);
static BOOL StaffRollCommand_LastPicture(StaffRollWork *work, StaffRollLine *line);

const GameProcFunctions STAFF_ROLL_PROC_FUNCTIONS = { StaffRoll_Init, StaffRoll_Main, StaffRoll_Exit };

static const u16 sLineColors[8] = {
#ifdef BLACK2
    PRINT_COLOR(1, 2, 0),  PRINT_COLOR(3, 4, 0),   PRINT_COLOR(5, 6, 0),   PRINT_COLOR(7, 8, 0),
#else
    PRINT_COLOR(5, 6, 0),  PRINT_COLOR(7, 8, 0),   PRINT_COLOR(5, 6, 0),   PRINT_COLOR(7, 8, 0),
#endif
    PRINT_COLOR(9, 10, 0), PRINT_COLOR(11, 12, 0), PRINT_COLOR(13, 14, 0), 0,
};

static const StaffRollSequenceFunction sStaffRollSequenceFuncs[] = {
    StaffRollSequence_Init, StaffRollSequence_WaitWipe, StaffRollSequence_Exit,
    StaffRollSequence_Logo, StaffRollSequence_Roll,     StaffRollSequence_Copyright,
};

static const StaffRollCommandFunction sCommandFuncs[] = {
    StaffRollCommand_Line,       StaffRollCommand_FadeIn,      StaffRollCommand_FadeOut, StaffRollCommand_ScrollStart,
    StaffRollCommand_ScrollStop, StaffRollCommand_End,         StaffRollCommand_Yield,   StaffRollCommand_LineAt,
    StaffRollCommand_Picture,    StaffRollCommand_LastPicture,
};

static const BGSystemVRAMConfig sStaffRollVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_0123_E, GX_VRAM_SUB_BG_128_C,       GX_VRAM_SUB_BGEXTPLTT_0123_H,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE,  GX_VRAM_SUB_OBJ_128_D,      GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,     GX_OBJVRAMMODE_CHAR_1D_32K, GX_OBJVRAMMODE_CHAR_1D_32K,
};

static BOOL StaffRoll_Init(GameProc *proc, u32 *state, void *param, void *data) {
    StaffRollWork *work;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_STAFF_ROLL, 0x125000);
    work = GFL_ProcInitSubsystem(proc, sizeof(StaffRollWork), HEAPID_STAFF_ROLL);
    MI_CpuFill8(work, 0, sizeof(StaffRollWork));
    work->param = param;
    return TRUE;
}

static BOOL StaffRoll_Main(GameProc *proc, u32 *state, void *param, void *data) {
    if (!StaffRoll_Update(data)) {
        return TRUE;
    }
    return FALSE;
}

static BOOL StaffRoll_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_STAFF_ROLL);
    return TRUE;
}

static BOOL StaffRoll_Update(StaffRollWork *data) {
    data->seq = sStaffRollSequenceFuncs[data->seq](data);
    if (data->seq == SEQUENCE_END) {
        return FALSE;
    }
    StaffRoll_DrawNextLineBitmap(data);
    return TRUE;
}

static u32 StaffRollSequence_Init(StaffRollWork *data) {
    GFL_OvlLoad(OVERLAY_APP_UI);
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    G2_BlendNone();
    G2S_BlendNone();
    GFL_BGSystemSetDisplayLayout(GX_DISP_SELECT_MAIN_SUB);
    GX_SetMasterBrightness(FADE_BRIGHTNESS(16));
    GXS_SetMasterBrightness(FADE_BRIGHTNESS(16));
    data->arc = GFL_ArcSystemCreateFileHandle(ARCID_THE_END, HEAPID_STAFF_ROLL);
    StaffRoll_InitVRAM();
    StaffRoll_InitBG();
    StaffRoll_InitCellActor(data->arc, &data->cellActor);
    StaffRollPicture_Init(&data->picture);
    StaffRoll_LoadGraphics(data->arc);
    StaffRoll_InitMessage(data);
    StaffRoll_InitWindows(data);
    StaffRoll_LoadLines(data);
    StaffRoll_InitVBlank(data);
    SetMainMemoryPriorityBlocked(TRUE);
    return SEQUENCE_LOGO;
}

static u32 StaffRollSequence_WaitWipe(StaffRollWork *data) {
    if (GFL_WipeIsFinished() == TRUE) {
        return data->nextSequence;
    }
    return SEQUENCE_WAIT_WIPE;
}

static u32 StaffRollSequence_Exit(StaffRollWork *data) {
    SetMainMemoryPriorityBlocked(FALSE);
    StaffRoll_FreeVBlank(data);
    StaffRoll_FreeLines(data);
    if (data->arc != NULL) {
        GFL_ArcToolFree(data->arc);
        data->arc = NULL;
    }
    StaffRoll_FreeWindows(data);
    StaffRoll_FreeMessage(data);
    StaffRollPicture_Free(&data->picture);
    StaffRoll_FreeCellActor(&data->cellActor);
    StaffRoll_FreeBG();
    GX_SetMasterBrightness(FADE_BRIGHTNESS(16));
    GXS_SetMasterBrightness(FADE_BRIGHTNESS(16));
    G2_BlendNone();
    G2S_BlendNone();
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    GFL_OvlUnload(OVERLAY_APP_UI);
    return SEQUENCE_END;
}

// Waits, fades the logo in and out, and waits again
static u32 StaffRollSequence_Logo(StaffRollWork *data) {
    switch (data->state) {
    case LOGO_WAIT:
        if (data->frames >= 20) {
            data->frames = 0;
            data->state++;
        } else if (data->fastForward == TRUE) {
            data->frames += 4;
        } else {
            data->frames++;
        }
        break;
    case LOGO_FADE:
        if (!StaffRoll_UpdateLogo(data)) {
            data->state++;
        }
        break;
    case LOGO_HOLD:
        if (data->frames >= 130) {
            data->frames = 0;
            data->state = LOGO_WAIT;
            return SEQUENCE_ROLL;
        }
        if (data->fastForward == TRUE) {
            data->frames += 4;
        } else {
            data->frames++;
        }
        break;
    }
    return SEQUENCE_LOGO;
}

static u32 StaffRollSequence_Roll(StaffRollWork *data) {
    StaffRollLine *line;

    if (data->param->skippable == TRUE && (GCTX_HIDGetPressedKeys() & PAD_BUTTON_START)) {
        return StaffRoll_StartWipeOut(data, SEQUENCE_EXIT);
    }
    if (data->state == ROLL_READ) {
        while (TRUE) {
            line = &data->lines[data->lineIndex];
            if (data->lineIndex == data->lineBitmaps[data->shownLineBitmaps].line) {
                StaffRoll_ShowLineBitmap(data);
                data->shownLineBitmaps++;
                data->waitFrames = line->wait;
                data->state = ROLL_WAIT;
                data->lineIndex += 2;
                break;
            }
            if (sCommandFuncs[line->command](data, line) == TRUE) {
                data->lineIndex++;
                break;
            }
            data->lineIndex++;
        }
    }
    switch (data->state) {
    case ROLL_WAIT:
        if (data->waitFrames <= 0) {
            data->waitFrames = 0;
            data->state = ROLL_READ;
        } else if (data->fastForward == TRUE) {
            data->waitFrames -= 4;
        } else {
            data->waitFrames--;
        }
        break;
    case ROLL_FADE_IN:
        if (!StaffRoll_FadeIn(data)) {
            data->state = ROLL_READ;
        }
        break;
    case ROLL_FADE_OUT:
        if (!StaffRoll_FadeOut(data)) {
            data->state = ROLL_READ;
        }
        break;
    case ROLL_END:
        data->frames = 0;
        data->state = ROLL_READ;
        return StaffRoll_StartWipeOut(data, SEQUENCE_COPYRIGHT);
    }
    StaffRoll_Scroll(data);
    if (data->param->skippable != TRUE) {
        StaffRollPicture_Update(data, &data->picture);
    }
    CellActorSystem_Draw();
    return SEQUENCE_ROLL;
}

// Shows the two copyright screens
static u32 StaffRollSequence_Copyright(StaffRollWork *data) {
    ArcTool *arc;

    switch (data->state) {
    case COPYRIGHT_LOAD_FIRST:
        arc = GFL_ArcSystemCreateFileHandle(ARCID_COPYRIGHT, HEAPID_TAIL(HEAPID_STAFF_ROLL));
        GFL_G2DIOLoadArcNCLRDefault(arc, 0, PALTYPE_MAIN_BG, 0, 0, HEAPID_STAFF_ROLL);
        GFL_BGSystemLoadArcNCGRStatic(arc, 7, 1, 0, 0x8000, FALSE, HEAPID_STAFF_ROLL);
        loadBGScreenToVramByFileNoReserveNegAlign(arc, 8, 1, 0, 0, FALSE, HEAPID_STAFF_ROLL);
        GFL_ArcToolFree(arc);
        GFL_BGSystemSetScriptPaletteNumber(1, 0, 0, 32, 24, COPYRIGHT_PALETTE);
        GFL_BGSystemResetStdPalette(1, BACKGROUND_COLOR);
        GFL_BGSystemLoadScript(1);
        data->state = COPYRIGHT_SHOW_FIRST;
        return StaffRoll_StartWipeIn(data, SEQUENCE_COPYRIGHT);
    case COPYRIGHT_SHOW_FIRST:
        if (data->frames >= 200) {
            data->state = COPYRIGHT_LOAD_SECOND;
            data->frames = 0;
            return StaffRoll_StartWipeOut(data, SEQUENCE_COPYRIGHT);
        }
        if (data->fastForward == TRUE) {
            data->frames += 4;
        } else {
            data->frames++;
        }
        break;
    case COPYRIGHT_LOAD_SECOND:
        arc = GFL_ArcSystemCreateFileHandle(ARCID_COPYRIGHT, HEAPID_TAIL(HEAPID_STAFF_ROLL));
        GFL_G2DIOLoadArcNCLRDefault(arc, 0, PALTYPE_MAIN_BG, 0, 0, HEAPID_STAFF_ROLL);
        GFL_BGSystemLoadArcNCGRStatic(arc, 1, 1, 0, 0x8000, FALSE, HEAPID_STAFF_ROLL);
        loadBGScreenToVramByFileNoReserveNegAlign(arc, 2, 1, 0, 0, FALSE, HEAPID_STAFF_ROLL);
        GFL_ArcToolFree(arc);
        GFL_BGSystemSetScriptPaletteNumber(1, 0, 0, 32, 24, COPYRIGHT_PALETTE);
        GFL_BGSystemResetStdPalette(1, BACKGROUND_COLOR);
        GFL_BGSystemLoadScript(1);
        data->state = COPYRIGHT_SHOW_SECOND;
        return StaffRoll_StartWipeIn(data, SEQUENCE_COPYRIGHT);
    case COPYRIGHT_SHOW_SECOND:
        if (data->frames >= 200) {
            data->frames = 0;
            data->state = COPYRIGHT_LOAD_FIRST;
            return StaffRoll_StartWipeOut(data, SEQUENCE_EXIT);
        }
        if (data->fastForward == TRUE) {
            data->frames += 4;
        } else {
            data->frames++;
        }
        break;
    }
    return SEQUENCE_COPYRIGHT;
}

static void StaffRoll_InitVRAM(void) {
    GFL_BGSystemInitVRAM(0);
    GFL_BGSystemSetVRAMBanks(&sStaffRollVRAMConfig);
}

// The picture BGs and the bottom window's BG are set up through inlines. Which BGs have one, and that the last is
// defined after StaffRoll_InitBG, is a fit: it gives the ROM's order of the equal-size setups in .rodata
static inline void StaffRoll_InitTopPictureBG(void) {
    BGSetup setup = { 0,
                      0,
                      0x1000,
                      0,
                      BGRES_256x256,
                      GX_BG_COLORMODE_256,
                      GX_BG_SCRBASE(0xc000),
                      GX_BG_CHARBASE(0x10000),
                      0x8000,
                      GX_BG_EXTPLTT_01,
                      2,
                      GX_BG_AREAOVER_XLU,
                      FALSE };

    GFL_BGSystemCreateBG(0, &setup, BGMODE_TEXT);
}

static inline void StaffRoll_InitBottomPictureBG(void) {
    BGSetup setup = { 0,
                      0,
                      0x1000,
                      0,
                      BGRES_256x256,
                      GX_BG_COLORMODE_256,
                      GX_BG_SCRBASE(0xc000),
                      GX_BG_CHARBASE(0x10000),
                      0x8000,
                      GX_BG_EXTPLTT_23,
                      2,
                      GX_BG_AREAOVER_XLU,
                      FALSE };

    GFL_BGSystemCreateBG(4, &setup, BGMODE_TEXT);
}

static void StaffRoll_InitBG(void) {
    GFL_BGSystemCreate(HEAPID_STAFF_ROLL);
    {
        BGSystemLCDConfig lcdConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_3, GX_BGMODE_0, GX_BG0_AS_2D };

        GFL_BGSystemSetLCDConfig(&lcdConfig);
    }
    {
        BGSetup setup = { 0,
                          0,
                          0x800,
                          0,
                          BGRES_256x256,
                          GX_BG_COLORMODE_16,
                          GX_BG_SCRBASE(0xf800),
                          GX_BG_CHARBASE(0x0000),
                          0x8000,
                          GX_BG_EXTPLTT_01,
                          0,
                          GX_BG_AREAOVER_XLU,
                          FALSE };

        GFL_BGSystemCreateBG(1, &setup, BGMODE_TEXT);
    }
    {
        BGSetup setup = { 0,
                          0,
                          0x800,
                          0,
                          BGRES_256x256,
                          GX_BG_COLORMODE_256,
                          GX_BG_SCRBASE(0xf000),
                          GX_BG_CHARBASE(0x10000),
                          0x10000,
                          GX_BG_EXTPLTT_01,
                          1,
                          GX_BG_AREAOVER_XLU,
                          FALSE };
        MtxFx22 mtx;

        GFL_BGSystemCreateBG(3, &setup, BGMODE_EXTENDED);
        MAT2_SetScaleRot(&mtx, 0, FX32_ONE, FX32_ONE, MAT2_ROT_IDX);
        GFL_BGSystemSetBGTransform(3, &mtx, 128, 96);
    }
    StaffRoll_InitTopPictureBG();
    StaffRoll_InitBottomWindowBG();
    StaffRoll_InitBottomPictureBG();
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG1, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG1, TRUE);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG0, FALSE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG0, FALSE);
}

static inline void StaffRoll_InitBottomWindowBG(void) {
    BGSetup setup = { 0,
                      0,
                      0x800,
                      0,
                      BGRES_256x256,
                      GX_BG_COLORMODE_16,
                      GX_BG_SCRBASE(0xf800),
                      GX_BG_CHARBASE(0x0000),
                      0x8000,
                      GX_BG_EXTPLTT_01,
                      0,
                      GX_BG_AREAOVER_XLU,
                      FALSE };

    GFL_BGSystemCreateBG(5, &setup, BGMODE_TEXT);
}

static void StaffRoll_FreeBG(void) {
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG1, FALSE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG1, FALSE);
    GFL_BGSystemReleaseBG(5);
    GFL_BGSystemReleaseBG(3);
    GFL_BGSystemReleaseBG(1);
    GFL_BGSystemReleaseBG(0);
    GFL_BGSystemReleaseBG(4);
    GFL_BGSystemFree();
}

// Loads the logo and the palettes of the text
static void StaffRoll_LoadGraphics(ArcTool *arc) {
    ArcTool *title = GFL_ArcSystemCreateFileHandle(ARCID_TITLE, HEAPID_TAIL(HEAPID_STAFF_ROLL));

    GFL_G2DIOLoadArcNCLRDefault(title, 2, PALTYPE_MAIN_BG_EX, 0x6000, 0, HEAPID_STAFF_ROLL);
    GFL_BGSystemLoadArcNCGRStatic(title, 0, 3, 0, 0, TRUE, HEAPID_STAFF_ROLL);
    loadBGScreenToVramByFileNoReserveNegAlign(title, 1, 3, 0, 0, TRUE, HEAPID_STAFF_ROLL);
    GFL_ArcToolFree(title);
    GFL_G2DIOLoadArcNCLRDefault(arc, 20, PALTYPE_MAIN_BG, 0x1e0, 0x20, HEAPID_STAFF_ROLL);
    GFL_G2DIOLoadArcNCLRDefault(arc, 20, PALTYPE_SUB_BG, 0x1e0, 0x20, HEAPID_STAFF_ROLL);
    GFL_BGSystemResetStdPalette(1, BACKGROUND_COLOR);
    GFL_BGSystemResetStdPalette(5, BACKGROUND_COLOR);
}

// Creates the actor shown with the last picture
static void StaffRoll_InitCellActor(ArcTool *arc, StaffRollCellActor *cellActor) {
    CellActorSetup setup;

    CellActorSystem_Create(&gCellActorSystemSetupSplitScreens, &sStaffRollVRAMConfig, HEAPID_STAFF_ROLL);
    cellActor->unit = CellActorUnit_Create(1, 0, HEAPID_TAIL(HEAPID_STAFF_ROLL));
    CellActorUnit_UseSystemRenderer(cellActor->unit);
    cellActor->chars = CellActorSystem_LoadChars(arc, ACTOR_CHAR_FILE, FALSE, 0, HEAPID_TAIL(HEAPID_STAFF_ROLL));
    cellActor->palette = CellActorSystem_LoadPltt(arc, ACTOR_PALETTE_FILE, 0, 0, HEAPID_TAIL(HEAPID_STAFF_ROLL));
    cellActor->cellAnims =
        CellActorSystem_LoadCellAnims(arc, ACTOR_CELL_FILE, ACTOR_ANIM_FILE, HEAPID_TAIL(HEAPID_STAFF_ROLL));
    setup.x = 128;
    setup.y = 96;
    setup.sequence = 0;
    setup.bgPriority = 1;
    setup.priority = 0;
    cellActor->actor = CellActor_Create(cellActor->unit, cellActor->chars, cellActor->palette, cellActor->cellAnims,
                                        &setup, 0, HEAPID_TAIL(HEAPID_STAFF_ROLL));
    CellActor_SetAutoAnim(cellActor->actor, TRUE);
    CellActor_SetVisible(cellActor->actor, FALSE);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
}

static void StaffRoll_FreeCellActor(StaffRollCellActor *cellActor) {
    CellActorSystem_FreeChars(cellActor->chars);
    CellActorSystem_FreePltt(cellActor->palette);
    CellActorSystem_FreeCellAnims(cellActor->cellAnims);
    CellActorUnit_Delete(cellActor->unit);
    CellActorSystem_Delete();
}

// Allocates the buffers of the pictures' characters and screens, as large as the largest of them
static void StaffRollPicture_Init(StaffRollPicture *picture) {
    u32 charSize = GFL_ArcSystemGetDataLength(ARCID_THE_END, 22);
    u32 screenSize = GFL_ArcSystemGetDataLength(ARCID_THE_END, 23);

    picture->charFile = GFL_HeapAllocate(HEAPID_STAFF_ROLL, charSize, FALSE, "staff_roll_main.c", 1074);
    picture->screenFile = GFL_HeapAllocate(HEAPID_STAFF_ROLL, screenSize, FALSE, "staff_roll_main.c", 1075);
}

static void StaffRollPicture_Free(StaffRollPicture *picture) {
    GFL_HeapFree(picture->charFile);
    GFL_HeapFree(picture->screenFile);
}

static void StaffRoll_VBlank(TCB *tcb, void *data) {
    StaffRoll_Flush(data);
    GFL_BGSystemUpdate();
    CellActorSystem_VBlank();
    OS_SetIrqCheckFlag(OS_IE_V_BLANK);
}

static void StaffRoll_InitVBlank(StaffRollWork *data) {
    data->vblankTask = GFL_VBlankTCBAdd(StaffRoll_VBlank, data, 0);
}

static void StaffRoll_FreeVBlank(StaffRollWork *data) {
    GFL_TCBRemove(data->vblankTask);
}

static void StaffRoll_InitMessage(StaffRollWork *data) {
    data->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_STAFF_ROLL, HEAPID_STAFF_ROLL);
    data->stringBuffer = GFL_StringBufCreate(128, HEAPID_STAFF_ROLL);
    data->fonts[0] = GFL_FontCreate(ARCID_FONT, 0, 1, FALSE, HEAPID_STAFF_ROLL);
    data->fonts[1] = GFL_FontCreate(ARCID_FONT, 2, 1, FALSE, HEAPID_STAFF_ROLL);
}

static void StaffRoll_FreeMessage(StaffRollWork *data) {
    GFL_FontFree(data->fonts[1]);
    GFL_FontFree(data->fonts[0]);
    GFL_StringBufFree(data->stringBuffer);
    GFL_MessageDataFree(data->messageData);
}

// Creates a bitmap for each pair of lines that scroll together, a name line followed by one that waits for nothing
static void StaffRoll_CreateLineBitmaps(StaffRollWork *data) {
    u16 i;
    StaffRollLine *line;
    StaffRollLine *next;

    for (i = 0;; i++) {
        line = &data->lines[i];
        if (line->command == COMMAND_END) {
            return;
        }
        if (line->command == COMMAND_LINE && line->messageId != LINE_NO_MESSAGE) {
            next = &data->lines[i + 1];
            if (next->wait == 0 && next->command == COMMAND_LINE && next->messageId != LINE_NO_MESSAGE) {
                data->lineBitmaps[data->lineBitmapCount].bitmap = GFL_BitmapCreate(32, 2, 0x20, HEAPID_STAFF_ROLL);
                data->lineBitmaps[data->lineBitmapCount].line = i;
                data->lineBitmapCount++;
                if (data->lineBitmapCount == LINE_BITMAP_MAX) {
                    return;
                }
                i++;
            }
        }
    }
}

static void StaffRoll_FreeLineBitmaps(StaffRollWork *data) {
    u32 i;

    for (i = 0; i < data->lineBitmapCount; i++) {
        GFL_BitmapFree(data->lineBitmaps[i].bitmap);
    }
}

static void StaffRoll_DrawLineBitmap(StaffRollWork *data, GFLBitmap *bitmap, u32 index) {
    StaffRollLine *line = &data->lines[index];

    if (line->font == 0) {
        StaffRoll_DrawLine(data, line, bitmap, 0);
    } else {
        StaffRoll_DrawLine(data, line, bitmap, 2);
    }
}

// Draws one pair of lines a frame, ahead of their turn
static void StaffRoll_DrawNextLineBitmap(StaffRollWork *data) {
    if (data->drawnLineBitmaps < data->lineBitmapCount) {
        StaffRoll_DrawLineBitmap(data, data->lineBitmaps[data->drawnLineBitmaps].bitmap,
                                 data->lineBitmaps[data->drawnLineBitmaps].line);
        StaffRoll_DrawLineBitmap(data, data->lineBitmaps[data->drawnLineBitmaps].bitmap,
                                 data->lineBitmaps[data->drawnLineBitmaps].line + 1);
        data->drawnLineBitmaps++;
    }
}

// Copies the next pair of lines below the bottom screen, from where it scrolls up
static void StaffRoll_ShowLineBitmap(StaffRollWork *data) {
    GFL_BitmapCopyArea(data->lineBitmaps[data->shownLineBitmaps].bitmap, BmpWindow_GetBitmap(data->bottomWindow), 0, 0,
                       0, 192, 256, 16, 0);
}

static void StaffRoll_LoadLines(StaffRollWork *data) {
    data->lines = GFL_ArcSystemReadHeapNew(ARCID_THE_END, 1, HEAPID_STAFF_ROLL);
    StaffRoll_CreateLineBitmaps(data);
}

static void StaffRoll_FreeLines(StaffRollWork *data) {
    StaffRoll_FreeLineBitmaps(data);
    GFL_HeapFree(data->lines);
}

static void StaffRoll_InitWindows(StaffRollWork *data) {
    BmpWindow_InitAllocator(HEAPID_STAFF_ROLL);
    data->topWindow = BmpWindow_CreateDynamic(1, 0, 0, 32, 25, 15, TRUE);
    data->bottomWindow = BmpWindow_CreateDynamic(5, 0, 0, 32, 28, 15, TRUE);
    BmpWindow_TransferNow(data->topWindow);
    BmpWindow_TransferNow(data->bottomWindow);
}

static void StaffRoll_FreeWindows(StaffRollWork *data) {
    BmpWindow_Free(data->topWindow);
    BmpWindow_Free(data->bottomWindow);
    BmpWindow_FreeAllocator();
}

static void StaffRoll_RequestFlush(StaffRollWork *data, u32 screens) {
    data->flushScreens |= screens;
}

static void StaffRoll_Flush(StaffRollWork *data) {
    if (data->flushScreens & SCREEN_TOP) {
        BmpWindow_FlushChar(data->topWindow);
    }
    if (data->flushScreens & SCREEN_BOTTOM) {
        BmpWindow_FlushChar(data->bottomWindow);
    }
    data->flushScreens = 0;
}

static u32 StaffRoll_StartWipeIn(StaffRollWork *data, u32 nextSequence) {
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR, 6, 1, HEAPID_STAFF_ROLL);
    data->nextSequence = nextSequence;
    return SEQUENCE_WAIT_WIPE;
}

static u32 StaffRoll_StartWipeOut(StaffRollWork *data, u32 nextSequence) {
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR, 6, 1, HEAPID_STAFF_ROLL);
    data->nextSequence = nextSequence;
    return SEQUENCE_WAIT_WIPE;
}

// Moves the rows of a 16 color tile up, the top rows into the bottom of the tile above
static void StaffRoll_ScrollTile(u32 *tile, u32 *above, u32 rows) {
    u32 i;

    if (above != NULL) {
        for (i = 0; i < rows; i++) {
            above[8 - rows + i] = tile[i];
        }
    }
    for (i = 0; i < 8 - rows; i++) {
        tile[i] = tile[rows + i];
    }
}

// Scrolls the text up, from the bottom window into the top one
static void StaffRoll_Scroll(StaffRollWork *data) {
    u8 *top;
    u8 *bottom;
    u32 rows;
    u32 offset;
    u32 aboveOffset;
    u16 x;
    u16 y;

    if (data->scrolling) {
        data->scrollFraction += FX32_ONE;
        if (data->scrollFraction >= FX32_ONE) {
            data->scrollFraction -= FX32_ONE;
            rows = 1;
            if (data->fastForward) {
                rows = 4;
            }
            top = GFL_BitmapGetPixelData(BmpWindow_GetBitmap(data->topWindow));
            bottom = GFL_BitmapGetPixelData(BmpWindow_GetBitmap(data->bottomWindow));
            offset = 0;
            for (x = 0; x < 32; x++) {
                StaffRoll_ScrollTile((u32 *)(top + offset), NULL, rows);
                offset += 0x20;
            }
            for (y = 1; y < 25; y++) {
                offset = y * 0x400;
                aboveOffset = (y - 1) * 0x400;
                for (x = 0; x < 32; x++) {
                    StaffRoll_ScrollTile((u32 *)(top + offset), (u32 *)(top + aboveOffset), rows);
                    offset += 0x20;
                    aboveOffset += 0x20;
                }
            }
            offset = 0;
            aboveOffset = 24 * 0x400;
            for (x = 0; x < 32; x++) {
                StaffRoll_ScrollTile((u32 *)(bottom + offset), (u32 *)(top + aboveOffset), rows);
                offset += 0x20;
                aboveOffset += 0x20;
            }
            for (y = 1; y < 28; y++) {
                offset = y * 0x400;
                aboveOffset = (y - 1) * 0x400;
                for (x = 0; x < 32; x++) {
                    StaffRoll_ScrollTile((u32 *)(bottom + offset), (u32 *)(bottom + aboveOffset), rows);
                    offset += 0x20;
                    aboveOffset += 0x20;
                }
            }
            StaffRoll_RequestFlush(data, SCREEN_TOP | SCREEN_BOTTOM);
        }
    }
}

static void StaffRoll_DrawLine(StaffRollWork *data, StaffRollLine *line, GFLBitmap *bitmap, int y) {
    int x;

    GFL_MessageDataLoadStringBuffer(data->messageData, line->messageId, data->stringBuffer);
    if (line->align == ALIGN_LEFT) {
        x = line->x + line->offset;
    } else if (line->align == ALIGN_RIGHT) {
        u32 width = GFL_FontGetBlockWidth(data->stringBuffer, data->fonts[line->font], 0);

        x = line->x + line->offset - width;
    } else if (line->align == ALIGN_CENTER) {
        // Any other alignment leaves x unset; the original tests the third value too (an else is 8 bytes shorter)
        u32 width = GFL_FontGetBlockWidth(data->stringBuffer, data->fonts[line->font], 0);

        x = line->x + line->offset - width / 2;
    }
    GFL_TextRendererDrawToBitmapEx(bitmap, x, y, data->stringBuffer, data->fonts[line->font], sLineColors[line->color]);
}

// Draws a line below the bottom screen
static void StaffRoll_DrawLineBelow(StaffRollWork *data, StaffRollLine *line) {
    if (line->font == 0) {
        StaffRoll_DrawLine(data, line, BmpWindow_GetBitmap(data->bottomWindow), 192);
    } else {
        StaffRoll_DrawLine(data, line, BmpWindow_GetBitmap(data->bottomWindow), 194);
    }
}

// Draws a title at its y, from the top of the top screen to the bottom of the bottom one
static void StaffRoll_DrawTitle(StaffRollWork *data, StaffRollLine *line) {
    GFLBitmap *bitmap;
    int y;

    if (line->wait < 256) {
        bitmap = BmpWindow_GetBitmap(data->topWindow);
        y = line->wait;
        data->fadeScreens |= SCREEN_TOP;
    } else {
        bitmap = BmpWindow_GetBitmap(data->bottomWindow);
        y = line->wait - 256;
        data->fadeScreens |= SCREEN_BOTTOM;
    }
    StaffRoll_DrawLine(data, line, bitmap, y);
}

// Fades the titles in, and returns FALSE once done
static BOOL StaffRoll_FadeIn(StaffRollWork *data) {
    int eva, evb;

    switch (data->fadeState) {
    case FADE_IN_START:
        if (data->fadeScreens & SCREEN_TOP) {
            G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG1, GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BD,
                               0, 16);
        }
        if (data->fadeScreens & SCREEN_BOTTOM) {
            G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG1,
                               GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BD, 0, 16);
        }
        data->flushScreens = data->fadeScreens;
        data->fadeState++;
        break;
    case FADE_IN_RUN:
        if (data->fastForward == TRUE) {
            data->fadeAlpha += 16;
        } else {
            data->fadeAlpha += 4;
        }
        if (data->fadeAlpha > 16) {
            eva = 16;
            evb = 0;
        } else {
            evb = 16 - data->fadeAlpha;
            eva = data->fadeAlpha;
        }
        if (data->fadeScreens & SCREEN_TOP) {
            G2_ChangeBlendAlpha(eva, evb);
        }
        if (data->fadeScreens & SCREEN_BOTTOM) {
            G2S_ChangeBlendAlpha(eva, evb);
        }
        if (data->fadeAlpha >= 16) {
            if (data->fadeScreens & SCREEN_TOP) {
                G2_BlendNone();
            }
            if (data->fadeScreens & SCREEN_BOTTOM) {
                G2S_BlendNone();
            }
            data->fadeAlpha = 0;
            data->fadeState = FADE_IN_START;
            return FALSE;
        }
        break;
    }
    return TRUE;
}

// Fades the titles out and clears them, and returns FALSE once done
static BOOL StaffRoll_FadeOut(StaffRollWork *data) {
    int eva, evb;

    switch (data->fadeState) {
    case FADE_OUT_START:
        if (data->fadeScreens & SCREEN_TOP) {
            G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG1, GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BD,
                               16, 0);
        }
        if (data->fadeScreens & SCREEN_BOTTOM) {
            G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG1,
                               GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BD, 16, 0);
        }
        data->fadeState++;
    case FADE_OUT_RUN:
        if (data->fastForward == TRUE) {
            data->fadeAlpha += 16;
        } else {
            data->fadeAlpha += 4;
        }
        if (data->fadeAlpha > 16) {
            eva = 0;
            evb = 16;
        } else {
            eva = 16 - data->fadeAlpha;
            evb = data->fadeAlpha;
        }
        if (data->fadeScreens & SCREEN_TOP) {
            G2_ChangeBlendAlpha(eva, evb);
        }
        if (data->fadeScreens & SCREEN_BOTTOM) {
            G2S_ChangeBlendAlpha(eva, evb);
        }
        if (data->fadeAlpha >= 16) {
            if (data->fadeScreens & SCREEN_TOP) {
                GFL_BitmapFill(BmpWindow_GetBitmap(data->topWindow), 0);
            }
            if (data->fadeScreens & SCREEN_BOTTOM) {
                GFL_BitmapFill(BmpWindow_GetBitmap(data->bottomWindow), 0);
            }
            data->flushScreens = data->fadeScreens;
            data->fadeAlpha = 0;
            data->fadeState++;
        }
        break;
    case FADE_OUT_END:
        if (data->fadeScreens & SCREEN_TOP) {
            G2_BlendNone();
        }
        if (data->fadeScreens & SCREEN_BOTTOM) {
            G2S_BlendNone();
        }
        data->fadeScreens = 0;
        data->fadeState = FADE_OUT_START;
        return FALSE;
    }
    return TRUE;
}

// Fades the logo in, waits and fades it out, and returns FALSE once done
static BOOL StaffRoll_UpdateLogo(StaffRollWork *data) {
    int alpha;
    s16 eva, evb;

    switch (data->fadeState) {
    case LOGO_FADE_START:
        G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG3, GX_BLEND_PLANEMASK_BD, 0, 16);
        GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG3, TRUE);
        GX_SetMasterBrightness(0);
        GXS_SetMasterBrightness(0);
        data->logoFrame = 0;
        data->fadeState++;
        break;
    case LOGO_FADE_IN:
        if (data->fastForward == TRUE) {
            alpha = data->logoFrame * 16 / 34;
            eva = alpha;
            evb = 16 - alpha;
        } else {
            alpha = data->logoFrame * 16 / 138;
            eva = alpha;
            evb = 16 - alpha;
        }
        data->logoFrame++;
        if (eva >= 16) {
            G2_ChangeBlendAlpha(16, 0);
            data->logoFrame = 0;
            data->waitFrames = 200;
            data->fadeState++;
        } else {
            G2_ChangeBlendAlpha(eva, evb);
        }
        break;
    case LOGO_FADE_WAIT:
        if (data->fastForward == TRUE) {
            data->waitFrames -= 4;
        } else {
            data->waitFrames--;
        }
        if (data->waitFrames <= 0) {
            data->waitFrames = 0;
            data->fadeState++;
        }
        break;
    case LOGO_FADE_OUT:
        if (data->fastForward == TRUE) {
            alpha = data->logoFrame * 16 / 34;
            eva = 16 - alpha;
            evb = alpha;
        } else {
            alpha = data->logoFrame * 16 / 138;
            eva = 16 - alpha;
            evb = alpha;
        }
        data->logoFrame++;
        if (evb >= 16) {
            G2_BlendNone();
            GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG3, FALSE);
            data->logoFrame = 0;
            data->fadeState = LOGO_FADE_START;
            return FALSE;
        }
        G2_ChangeBlendAlpha(eva, evb);
        break;
    }
    return TRUE;
}

static void StaffRollPicture_Update(StaffRollWork *data, StaffRollPicture *picture) {
    ArcTool *arc = data->arc;
    u32 gender = getTrainerGender(data->param->playerInfo);
    u32 fileId;
    u32 size;

    switch (picture->state) {
    case PICTURE_NONE:
        return;
    case PICTURE_START:
        if (picture->screens & SCREEN_TOP) {
            G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG0,
                               GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2 | GX_BLEND_PLANEMASK_BG3 |
                                   GX_BLEND_PLANEMASK_BD,
                               0, 16);
        }
        if (picture->screens & SCREEN_BOTTOM) {
            G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG0,
                               GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2 | GX_BLEND_PLANEMASK_BG3 |
                                   GX_BLEND_PLANEMASK_BD,
                               0, 16);
        }
        picture->state = PICTURE_LOAD_CHAR;
        return;
    case PICTURE_LAST_START:
        G2x_SetBlendBrightness_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_OBJ, FADE_BRIGHTNESS(16));
        CellActor_SetVisible(data->cellActor.actor, TRUE);
        CellActor_RestartAnim(data->cellActor.actor);
        picture->state = PICTURE_LOAD_CHAR;
        return;
    case PICTURE_LOAD_CHAR:
        // An eighth of the characters a frame
        fileId = StaffRollPicture_GetFileID(picture, PICTURE_FILE_CHAR, gender);
        size = GFL_ArcSystemGetDataLength(ARCID_THE_END, fileId) / 8;
        GFL_ArcToolReadRange(data->arc, fileId, size * picture->part, size,
                             (u8 *)picture->charFile + size * picture->part);
        picture->part++;
        if (picture->part >= 8) {
            NNS_G2dGetUnpackedBGCharacterData(picture->charFile, &picture->charData);
            picture->state = PICTURE_LOAD_SCREEN;
            return;
        }
        break;
    case PICTURE_LOAD_SCREEN:
        GFL_ArcToolRead(arc, StaffRollPicture_GetFileID(picture, PICTURE_FILE_SCREEN, gender), picture->screenFile);
        NNS_G2dGetUnpackedScreenData(picture->screenFile, &picture->screenData);
        picture->state = PICTURE_SHOW;
        return;
    case PICTURE_SHOW:
        fileId = StaffRollPicture_GetFileID(picture, PICTURE_FILE_PALETTE, gender);
        if (picture->screens & SCREEN_TOP) {
            GFL_BGSystemLoadScriptCore(0, picture->screenData->rawData, picture->screenData->szByte, 0);
            GFL_BGSystemLoadChar(0, picture->charData->pRawData, picture->charData->szByte, 0);
            GFL_G2DIOLoadArcNCLRDefault(arc, fileId, PALTYPE_MAIN_BG_EX, 0, 0, HEAPID_STAFF_ROLL);
            GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG0, TRUE);
        }
        if (picture->screens & SCREEN_BOTTOM) {
            GFL_BGSystemLoadScriptCore(4, picture->screenData->rawData, picture->screenData->szByte, 0);
            GFL_BGSystemLoadChar(4, picture->charData->pRawData, picture->charData->szByte, 0);
            GFL_G2DIOLoadArcNCLRDefault(arc, fileId, PALTYPE_SUB_BG_EX, 0x4000, 0, HEAPID_STAFF_ROLL);
            GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG0, TRUE);
        }
        picture->state = PICTURE_FADE_IN;
        return;
    case PICTURE_FADE_IN:
        if (StaffRollPicture_Fade(picture, FALSE, data->fastForward) == TRUE) {
            picture->state = PICTURE_WAIT;
            return;
        }
        break;
    case PICTURE_WAIT:
        if (data->fastForward == TRUE) {
            picture->wait -= 4;
        } else {
            picture->wait--;
        }
        if (picture->wait <= 0) {
            picture->state = PICTURE_FADE_OUT;
            return;
        }
        break;
    case PICTURE_FADE_OUT:
        if (StaffRollPicture_Fade(picture, TRUE, data->fastForward) == TRUE) {
            picture->state = PICTURE_END;
            if (picture->isLast == TRUE) {
                CellActor_SetAutoAnim(data->cellActor.actor, FALSE);
                CellActor_StopAnim(data->cellActor.actor);
                CellActor_SetVisible(data->cellActor.actor, FALSE);
            }
        }
        break;
    case PICTURE_END:
        GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG0, FALSE);
        GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG0, FALSE);
        G2_BlendNone();
        G2S_BlendNone();
        picture->state = PICTURE_NONE;
        break;
    }
}

// Advances a fade of the picture, and returns TRUE once it is over
static BOOL StaffRollPicture_Fade(StaffRollPicture *picture, BOOL out, u8 fastForward) {
    int eva, evb;

    if (fastForward == TRUE) {
        picture->frame += 4;
    } else {
        picture->frame++;
    }
    if (!out) {
        eva = picture->frame * 16 / picture->fadeFrames;
        evb = 16 - eva;
    } else {
        evb = picture->frame * 16 / picture->fadeFrames;
        eva = 16 - evb;
    }
    if (eva < 0) {
        eva = 0;
    }
    if (evb < 0) {
        evb = 0;
    }
    if (eva > 16) {
        eva = 16;
    }
    if (evb > 16) {
        evb = 16;
    }
    if (picture->isLast == TRUE) {
        G2x_ChangeBlendBrightness_(REG_BLDCNT_ADDR, FADE_BRIGHTNESS(evb));
    } else {
        if (picture->screens & SCREEN_TOP) {
            G2_ChangeBlendAlpha(eva, evb);
        }
        if (picture->screens & SCREEN_BOTTOM) {
            G2S_ChangeBlendAlpha(eva, evb);
        }
    }
    if (picture->frame >= picture->fadeFrames) {
        picture->frame = 0;
        return TRUE;
    }
    return FALSE;
}

// The files of each picture in the end archive, from 21: the palette, characters and screen of the male player's
// version, then the female's, 12 files apart
static u32 StaffRollPicture_GetFileID(StaffRollPicture *picture, u32 kind, u32 gender) {
    u32 palette = 21;
    u32 chars = 22;
    u32 screen = 23;
    u32 offset = picture->index * 12 + PICTURE_VERSION_OFFSET;

    if (gender == 1) {
        offset += 3;
    }
    palette += offset;
    chars += offset;
    screen += offset;
    if (picture->isLast == TRUE) {
        palette = LAST_PICTURE_FILE;
        chars = LAST_PICTURE_FILE + 1;
        screen = LAST_PICTURE_FILE + 2;
    }
    switch (kind) {
    case PICTURE_FILE_PALETTE:
        return palette;
    case PICTURE_FILE_CHAR:
        return chars;
    case PICTURE_FILE_SCREEN:
        return screen;
    }
    return 0;
}

// A line that scrolls alone, or the end of a block when its message is 0xffff
static BOOL StaffRollCommand_Line(StaffRollWork *data, StaffRollLine *line) {
    if (line->messageId == LINE_NO_MESSAGE) {
        data->waitFrames = line->wait;
        data->state = ROLL_WAIT;
        return TRUE;
    }
    if (data->waitFrames == 0) {
        data->waitFrames = line->wait;
    }
    StaffRoll_DrawLineBelow(data, line);
    if (line[1].command != COMMAND_LINE || line[1].wait != 0) {
        data->state = ROLL_WAIT;
        return TRUE;
    }
    return FALSE;
}

// A title, which fades in with the titles after it
static BOOL StaffRollCommand_FadeIn(StaffRollWork *data, StaffRollLine *line) {
    if (data->state == ROLL_READ) {
        data->fadeArg = line->arg;
        data->state = ROLL_FADE_IN;
    }
    StaffRoll_DrawTitle(data, line);
    if (line[1].command != COMMAND_FADE_IN) {
        return TRUE;
    }
    return FALSE;
}

static BOOL StaffRollCommand_FadeOut(StaffRollWork *data, StaffRollLine *line) {
    data->fadeArg = line->arg;
    data->state = ROLL_FADE_OUT;
    return TRUE;
}

static BOOL StaffRollCommand_ScrollStart(StaffRollWork *data, StaffRollLine *line) {
    data->scrolling = TRUE;
    return FALSE;
}

static BOOL StaffRollCommand_ScrollStop(StaffRollWork *data, StaffRollLine *line) {
    data->scrolling = FALSE;
    return FALSE;
}

static BOOL StaffRollCommand_End(StaffRollWork *data, StaffRollLine *line) {
    data->state = ROLL_END;
    return TRUE;
}

static BOOL StaffRollCommand_Yield(StaffRollWork *data, StaffRollLine *line) {
    return TRUE;
}

static BOOL StaffRollCommand_LineAt(StaffRollWork *data, StaffRollLine *line) {
#ifdef BLACK2
    line += line->arg;
#else
    line += line->arg + 1;
#endif
    StaffRoll_DrawLineBelow(data, line);
    data->waitFrames = line->wait;
    data->state = ROLL_WAIT;
    return TRUE;
}

static BOOL StaffRollCommand_Picture(StaffRollWork *data, StaffRollLine *line) {
    data->picture.index = line->arg;
    data->picture.part = 0;
    data->picture.screens = 0;
    data->picture.frame = 0;
    data->picture.fadeFrames = line->x;
    data->picture.wait = line->wait;
    data->picture.isLast = FALSE;
    if (line->align == ALIGN_PICTURE_TOP) {
        data->picture.screens = SCREEN_TOP;
    } else if (line->align == ALIGN_PICTURE_BOTTOM) {
        data->picture.screens = SCREEN_BOTTOM;
    }
    data->picture.state = PICTURE_START;
    return FALSE;
}

static BOOL StaffRollCommand_LastPicture(StaffRollWork *data, StaffRollLine *line) {
    data->picture.index = 0;
    data->picture.part = 0;
    data->picture.screens = 0;
    data->picture.frame = 0;
    data->picture.fadeFrames = line->x;
    // The original clears the screens a second time before setting them
    data->picture.screens = 0;
    data->picture.wait = line->wait;
    data->picture.isLast = TRUE;
    data->picture.screens = SCREEN_TOP;
    data->picture.state = PICTURE_LAST_START;
    return FALSE;
}
