#include "constants/arc.h"
#include "demo/scripted_demo/scripted_demo.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "nitro/gx.h"
#include "nitro/os.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_wipe.h"

// Descriptive name: these callbacks control the demo process and movie playback.
typedef struct {
    u16 arcId;
    u16 frameCount;
    u32 frameSize;
    u32 screenOffset;
} CDemoMovie;
typedef u32 (*CDemoStateFunction)(CDemoWork *work);
static u32 CDemo_StateInit(CDemoWork *work);
static u32 CDemo_StateExit(CDemoWork *work);
static u32 CDemo_StateWaitFade(CDemoWork *work);
static u32 CDemo_StateTransition(CDemoWork *work);
static u32 CDemo_StateScript(CDemoWork *work);
static u32 CDemo_StateMovie(CDemoWork *work);
static void CDemo_LoadMovieFrame(ArcTool *arc, u32 fileId, u32 offset, u32 size, u32 buffer);

static const CDemoStateFunction CDEMO_STATES[] = { CDemo_StateInit,       CDemo_StateExit,  CDemo_StateWaitFade,
                                                   CDemo_StateTransition, CDemo_StateMovie, CDemo_StateScript };
static const CDemoMovie CDEMO_MOVIES[] = { { ARCID_CDEMO_GFLOGO, 151, 0x18000, 0 },
                                           { ARCID_CDEMO_OPENINGSW, 626, 0x18000, 0 },
                                           { ARCID_CDEMO_OPENINGSW, 626, 0x18000, 0 } };

BOOL CDemo_Main(CDemoWork *work) {
    if (work->param->canSkip) {
        if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B | PAD_BUTTON_START)) {
            if (GFL_SoundBGMIsPlaying() == TRUE) {
                GFL_SoundBGMFadeOut(8);
            }
            work->state = CDEMO_STATE_EXIT;
            work->param->skipped = TRUE;
        }
    }
    work->state = CDEMO_STATES[work->state](work);
    return work->state != CDEMO_STATE_END;
}
static u32 CDemo_StateInit(CDemoWork *work) {
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    reg_G2_BLDCNT = 0;
    reg_G2S_DB_BLDCNT = 0;
    GFL_BGSystemSetDisplayLayout(GX_DISP_SELECT_MAIN_SUB);
    CDemo_ConfigureVRAM();
    CDemo_InitGraphics(work);
    work->arc = GFL_ArcSystemCreateFileHandle(CDEMO_MOVIES[work->param->demo].arcId, HEAPID_CDEMO);
    CDemo_InitScript(work);
    CDemo_StartVBlank(work);
    CDemo_FadeInBlack(work, 1, 1, CDEMO_STATE_SCRIPT);
    work->initialized = TRUE;
    return CDEMO_STATE_WAIT_FADE;
}
static u32 CDemo_StateExit(CDemoWork *work) {
    if (!GFL_WipeIsFinished())
        return CDEMO_STATE_EXIT;
    if (GFL_SoundBGMIsFading() == TRUE)
        return CDEMO_STATE_EXIT;
    GFL_SoundBGMStopImmediate();
    if (work->initialized == TRUE) {
        CDemo_StopVBlank(work);
        GFL_ArcToolFree(work->arc);
        CDemo_FreeScript(work);
        CDemo_DisableGraphics();
    }
    return CDEMO_STATE_END;
}
static u32 CDemo_StateWaitFade(CDemoWork *work) {
    if (GFL_WipeIsFinished() == TRUE)
        return work->resumeState;
    return CDEMO_STATE_WAIT_FADE;
}
static u32 CDemo_StateTransition(CDemoWork *work) {
    return CDEMO_STATE_TRANSITION;
}
static u32 CDemo_StateScript(CDemoWork *work) {
    while (TRUE) {
        if (*work->scriptCursor == CDEMO_COMMAND_END) {
            work->param->skipped = FALSE;
            return CDEMO_STATE_EXIT;
        }
        if (CDemo_RunCommand(work) != CDEMO_COMMAND_RESULT_NEXT)
            break;
    }
    return work->state;
}
static u32 CDemo_StateMovie(CDemoWork *work) {
    const CDemoMovie *movie = &CDEMO_MOVIES[work->param->demo];
    if (work->lastTick == 0) {
        work->lastTick = OS_GetTick();
    } else {
        u64 now = OS_GetTick();
        work->elapsedFrameTime += OS_TicksToMicroSeconds(now - work->lastTick);
        work->lastTick = now;
        if (work->elapsedFrameTime < 0x1046b)
            return CDEMO_STATE_MOVIE;
        work->elapsedFrameTime -= 0x1046b;
    }
    switch (work->frameState) {
    case CDEMO_MOVIE_LOAD_FIRST:
        CDemo_LoadMovieFrame(work->arc, work->nextFrame, movie->screenOffset, movie->frameSize, 0);
        work->nextFrame++;
        CDemo_LoadMovieFrame(work->arc, work->nextFrame, movie->screenOffset, movie->frameSize, 1);
        work->nextFrame++;
        GFL_BGSystemSetBGPriority(2, 0);
        GFL_BGSystemSetBGPriority(3, 1);
        work->frameState = CDEMO_MOVIE_PLAY;
        break;
    case CDEMO_MOVIE_PLAY:
        GFL_BGSystemSetBGPriority((u8)((work->currentBuffer ^ 1) + 2), 0);
        GFL_BGSystemSetBGPriority((u8)(work->currentBuffer + 2), 1);
        CDemo_LoadMovieFrame(work->arc, work->nextFrame, movie->screenOffset, movie->frameSize, work->currentBuffer);
        work->nextFrame++;
        if (work->nextFrame >= movie->frameCount)
            work->frameState = CDEMO_MOVIE_SHOW_LAST;
        else
            work->currentBuffer ^= 1;
        break;
    case CDEMO_MOVIE_SHOW_LAST:
        GFL_BGSystemSetBGPriority((u8)(work->currentBuffer + 2), 0);
        GFL_BGSystemSetBGPriority((u8)((work->currentBuffer ^ 1) + 2), 1);
        work->frameState = CDEMO_MOVIE_DONE;
        break;
    case CDEMO_MOVIE_DONE:
        return CDEMO_STATE_SCRIPT;
    }
    return CDEMO_STATE_MOVIE;
}
static void CDemo_LoadMovieFrame(ArcTool *arc, u32 fileId, u32 offset, u32 size, u32 buffer) {
    void *data = GFL_ArcToolReadHeapNewLZ(arc, fileId, TRUE, HEAPID_TAIL(HEAPID_CDEMO));
    DC_FlushRange(data, size);
    if (buffer == 0)
        GX_LoadBG2Scr(data, offset, size);
    else
        GX_LoadBG3Scr(data, offset, size);
    GFL_HeapFree(data);
}
