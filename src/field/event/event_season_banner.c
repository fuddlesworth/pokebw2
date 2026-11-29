#include "types.h"
#include "constants/arc.h"
#include "field/effect/effect_go_out_effect.h"
#include "field/event/event_season_banner.h"
#include "field/map/map.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "nitro/hw.h"
#include "nnsys/g2d.h"
#include "struct_decls.h"
#include "system/game/game_event.h"
#include "system/zone/zone_season.h"

typedef enum {
    SEASON_BANNER_TYPE_FIELD,
    SEASON_BANNER_TYPE_STANDALONE,
} EventSeasonBannerType;

typedef enum {
    SEASON_BANNER_STATE_INIT,
    SEASON_BANNER_STATE_LOAD,
    SEASON_BANNER_STATE_FADE_IN,
    SEASON_BANNER_STATE_STAY,
    SEASON_BANNER_STATE_FADE_OUT,
    SEASON_BANNER_STATE_END,
} EventSeasonBannerState;

struct EventSeasonBanner {
    GameSystem *gsys;
    Field *field;
    HeapID heapId;
    u32 type;
    BOOL cancelled;
    u8 endSeason;
    u8 season;
    u32 timer;
    u32 duration;
    EventSeasonBannerCallback callback;
    void *callbackArg;
};

#define SEASON_BANNER_BG 3

GameEventReturnCode EventSeasonBanner_Callback(GameEvent *event, u32 *state, void *data);
void EventSeasonBanner_InitRenderer(EventSeasonBanner *work);
void EventSeasonBanner_InitRendererFieldOpen(EventSeasonBanner *work);
void EventSeasonBanner_InitRendererStandalone(EventSeasonBanner *work);
void EventSeasonBanner_FreeRenderer(EventSeasonBanner *work);
void EventSeasonBanner_FreeRendererFieldOpen(EventSeasonBanner *work);
void EventSeasonBanner_FreeRendererStandalone(EventSeasonBanner *work);
void EventSeasonBanner_LoadGraphics(u8 season, HeapID heapId);
void EventSeasonBanner_UpdateRenderFX(EventSeasonBanner *work, u32 state);
void EventSeasonBanner_UpdateRenderFXFieldOpen(const EventSeasonBanner *work, u32 state);
void EventSeasonBanner_UpdateRenderFXStandalone(EventSeasonBanner *work, u32 state);
u32 EventSeasonBanner_GetUpdatedState(EventSeasonBanner *work, u32 state);
void EventSeasonBanner_ProcessState(EventSeasonBanner *work, u32 *state, u32 newState);
void EventSeasonBanner_Update(EventSeasonBanner *work, u32 *state);
void EventSeasonBanner_SetFieldBannerFlag(EventSeasonBanner *work);
void EventSeasonBanner_End(EventSeasonBanner *work);
u32 EventSeasonBanner_GetType(EventSeasonBanner *work);
BOOL EventSeasonBanner_CheckUserSkipped(EventSeasonBanner *work);
void EventSeasonBanner_SetCancelled(EventSeasonBanner *work);
BOOL EventSeasonBanner_CheckTimerEnd(EventSeasonBanner *work);
u32 EventSeasonBanner_GetFadeInTime(EventSeasonBanner *work);
u32 EventSeasonBanner_GetFadeOutTime(EventSeasonBanner *work);
u32 EventSeasonBanner_GetStayTime(EventSeasonBanner *work);
void EventSeasonBanner_InvokeCallback(EventSeasonBanner *work);

// Declared in reverse, as the compiler emits them in reverse order
static const BGSystemVRAMConfig SEASON_BANNER_VRAM_CONFIG = {
    GX_VRAM_BG_128_D,    GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_32_H,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_64_E,    GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_16_I,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_012_ABC, GX_VRAM_TEXPLTT_0_G,     GX_OBJVRAMMODE_CHAR_1D_64K, GX_OBJVRAMMODE_CHAR_1D_32K,
};
static const BGSetup SEASON_BANNER_BG3_SETUP = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x0800),
    GX_BG_CHARBASE(0x04000),
    0x8000,
    GX_BG_EXTPLTT_01,
    0,
    GX_BG_AREAOVER_XLU,
    FALSE,
};
static const BGSystemLCDConfig SEASON_BANNER_LCD_CONFIG = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0,
                                                            GX_BG0_AS_3D };

GameEventReturnCode EventSeasonBanner_Callback(GameEvent *event, u32 *state, void *data) {
    EventSeasonBanner *work = data;

    switch (*state) {
    case SEASON_BANNER_STATE_INIT:
        EventSeasonBanner_SetFieldBannerFlag(work);
        break;
    case SEASON_BANNER_STATE_FADE_IN:
        EventSeasonBanner_UpdateRenderFX(work, *state);
        break;
    case SEASON_BANNER_STATE_FADE_OUT:
        EventSeasonBanner_UpdateRenderFX(work, *state);
        break;
    case SEASON_BANNER_STATE_END:
        EventSeasonBanner_End(work);
        return GAMEEVENT_DONE;
    }

    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
        if (EventSeasonBanner_GetType(work) == SEASON_BANNER_TYPE_FIELD) {
            EventSeasonBanner_SetCancelled(work);
        }
    }
    work->timer++;
    EventSeasonBanner_Update(work, state);
    return GAMEEVENT_CONTINUE;
}

GameEvent *EventSeasonBanner_CreateFieldTransition(GameSystem *gsys, Field *field, u8 startSeason, u8 endSeason) {
    GameEvent *event = GameEvent_Create(gsys, NULL, EventSeasonBanner_Callback, sizeof(EventSeasonBanner));
    EventSeasonBanner *work = GameEvent_GetData(event);
    u32 *state = GameEvent_GetStatePtr(event);

    work->gsys = gsys;
    work->field = field;
    work->heapId = Field_GetHeapID(field);
    work->type = SEASON_BANNER_TYPE_FIELD;
    work->cancelled = FALSE;
    work->endSeason = endSeason;
    work->season = Season_GetPrevious(startSeason);
    work->callback = NULL;
    work->callbackArg = NULL;
    FieldLensFlare_Cancel(Field_GetLensFlare(work->field));
    EventSeasonBanner_ProcessState(work, state, SEASON_BANNER_STATE_INIT);
    return event;
}

GameEvent *EventSeasonBanner_CreateFieldTransitionEx(GameSystem *gsys, Field *field, u8 startSeason, u8 endSeason,
                                                     EventSeasonBannerCallback callback, void *callbackArg) {
    GameEvent *event = GameEvent_Create(gsys, NULL, EventSeasonBanner_Callback, sizeof(EventSeasonBanner));
    EventSeasonBanner *work = GameEvent_GetData(event);
    u32 *state = GameEvent_GetStatePtr(event);

    work->gsys = gsys;
    work->field = field;
    work->heapId = Field_GetHeapID(field);
    work->type = SEASON_BANNER_TYPE_FIELD;
    work->cancelled = FALSE;
    work->endSeason = endSeason;
    work->season = Season_GetPrevious(startSeason);
    work->callback = callback;
    work->callbackArg = callbackArg;
    EventSeasonBanner_ProcessState(work, state, SEASON_BANNER_STATE_INIT);
    return event;
}

GameEvent *EventSeasonBanner_CreateStandalone(GameSystem *gsys, u8 startSeason, u8 endSeason) {
    GameEvent *event = GameEvent_Create(gsys, NULL, EventSeasonBanner_Callback, sizeof(EventSeasonBanner));
    EventSeasonBanner *work = GameEvent_GetData(event);
    u32 *state = GameEvent_GetStatePtr(event);

    work->gsys = gsys;
    work->field = NULL;
    work->heapId = HEAPID_GAME_EVENT;
    work->type = SEASON_BANNER_TYPE_STANDALONE;
    work->cancelled = FALSE;
    work->endSeason = endSeason;
    work->season = Season_GetPrevious(startSeason);
    work->callback = NULL;
    work->callbackArg = NULL;
    EventSeasonBanner_ProcessState(work, state, SEASON_BANNER_STATE_INIT);
    return event;
}

void EventSeasonBanner_InitRenderer(EventSeasonBanner *work) {
    switch (EventSeasonBanner_GetType(work)) {
    case SEASON_BANNER_TYPE_FIELD:
        EventSeasonBanner_InitRendererFieldOpen(work);
        break;
    case SEASON_BANNER_TYPE_STANDALONE:
        EventSeasonBanner_InitRendererStandalone(work);
        break;
    }
}

void EventSeasonBanner_InitRendererFieldOpen(EventSeasonBanner *work) {
    u32 enabled = GFL_BGSystemGetEnabledBGsA();

    FieldG2D_SetLCDConfig();
    GFL_BGSystemSetEnabledBGsA(enabled);
    GFL_BGSystemSetBGPriority(0, 1);
    GFL_BGSystemSetBGPriority(SEASON_BANNER_BG, 0);
    GFL_BGSystemSetBGPriority(1, 3);
    GFL_BGSystemSetBGPriority(2, 3);
    GFL_BGSystemClearBG(SEASON_BANNER_BG);
}

void EventSeasonBanner_InitRendererStandalone(EventSeasonBanner *work) {
    GFL_BGSystemSetVRAMBanks(&SEASON_BANNER_VRAM_CONFIG);
    GFL_BGSystemCreate(work->heapId);
    GFL_BGSystemSetLCDConfig(&SEASON_BANNER_LCD_CONFIG);
    GFL_BGSystemCreateBG(SEASON_BANNER_BG, &SEASON_BANNER_BG3_SETUP, BGMODE_TEXT);
    GFL_BGSystemSetBGPriority(0, 1);
    GFL_BGSystemSetBGPriority(SEASON_BANNER_BG, 0);
    GFL_BGSystemSetBGPriority(1, 3);
    GFL_BGSystemSetBGPriority(2, 3);
    GFL_BGSystemClearBG(SEASON_BANNER_BG);
}

void EventSeasonBanner_FreeRenderer(EventSeasonBanner *work) {
    switch (EventSeasonBanner_GetType(work)) {
    case SEASON_BANNER_TYPE_FIELD:
        EventSeasonBanner_FreeRendererFieldOpen(work);
        break;
    case SEASON_BANNER_TYPE_STANDALONE:
        EventSeasonBanner_FreeRendererStandalone(work);
        break;
    }
}

void EventSeasonBanner_FreeRendererFieldOpen(EventSeasonBanner *work) {
}

void EventSeasonBanner_FreeRendererStandalone(EventSeasonBanner *work) {
    GFL_BGSystemReleaseBG(SEASON_BANNER_BG);
    GFL_BGSystemFree();
}

void EventSeasonBanner_LoadGraphics(u8 season, HeapID heapId) {
    ArcTool *handle;
    NNSG2dPaletteData *palette;
    NNSG2dCharacterData *character;
    NNSG2dScreenData *screen;
    u32 paletteId, characterId, screenId;
    void *file;

    switch (season) {
    case SEASON_SPRING:
    default:
        paletteId = 0;
        characterId = 1;
        screenId = 2;
        break;
    case SEASON_SUMMER:
        paletteId = 3;
        characterId = 4;
        screenId = 5;
        break;
    case SEASON_AUTUMN:
        paletteId = 6;
        characterId = 7;
        screenId = 8;
        break;
    case SEASON_WINTER:
        paletteId = 9;
        characterId = 10;
        screenId = 11;
        break;
    }

    handle = GFL_ArcSystemCreateFileHandle(ARCID_SEASON_BANNER, heapId);

    file = GFL_ArcToolReadHeapNew(handle, paletteId, heapId);
    NNS_G2dGetUnpackedPaletteData(file, &palette);
    GFL_BGSystemUploadStdPalette(SEASON_BANNER_BG, palette->pRawData, 0x20, 0);
    GFL_HeapFree(file);

    file = GFL_ArcToolReadHeapNew(handle, characterId, heapId);
    NNS_G2dGetUnpackedBGCharacterData(file, &character);
    GFL_BGSystemLoadChar(SEASON_BANNER_BG, character->pRawData, character->szByte, 0);
    GFL_HeapFree(file);

    file = GFL_ArcToolReadHeapNew(handle, screenId, heapId);
    NNS_G2dGetUnpackedScreenData(file, &screen);
    GFL_BGSystemLoadScriptCore(SEASON_BANNER_BG, screen->rawData, screen->szByte, 0);
    GFL_HeapFree(file);

    GFL_ArcToolFree(handle);
}

void EventSeasonBanner_UpdateRenderFX(EventSeasonBanner *work, u32 state) {
    switch (EventSeasonBanner_GetType(work)) {
    case SEASON_BANNER_TYPE_FIELD:
        EventSeasonBanner_UpdateRenderFXFieldOpen(work, state);
        break;
    case SEASON_BANNER_TYPE_STANDALONE:
        EventSeasonBanner_UpdateRenderFXStandalone(work, state);
        break;
    }
}

void EventSeasonBanner_UpdateRenderFXFieldOpen(const EventSeasonBanner *work, u32 state) {
    if (state == SEASON_BANNER_STATE_FADE_IN) {
        G2x_SetBlendBrightness_(REG_BLDCNT_ADDR, 8, (s32)((f32)work->timer / (f32)work->duration * 16.0f + -16.0f));
    } else if (state == SEASON_BANNER_STATE_FADE_OUT) {
        if (work->season == work->endSeason) {
            s32 alpha = (s32)((f32)work->timer / (f32)work->duration * 16.0f);
            G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, 8, 0x11, 16 - alpha, alpha);
            GXS_SetMasterBrightness((s32)((f32)work->timer / (f32)work->duration * 16.0f + -16.0f));
        } else {
            G2x_SetBlendBrightness_(REG_BLDCNT_ADDR, 8, (s32)(0.0f - (f32)work->timer / (f32)work->duration * 16.0f));
        }
    }
}

void EventSeasonBanner_UpdateRenderFXStandalone(EventSeasonBanner *work, u32 state) {
    if (state == SEASON_BANNER_STATE_FADE_IN) {
        G2x_SetBlendBrightness_(REG_BLDCNT_ADDR, 8, (s32)((f32)work->timer / (f32)work->duration * 16.0f + -16.0f));
    } else if (state == SEASON_BANNER_STATE_FADE_OUT) {
        G2x_SetBlendBrightness_(REG_BLDCNT_ADDR, 8, (s32)(0.0f - (f32)work->timer / (f32)work->duration * 16.0f));
    }
}

u32 EventSeasonBanner_GetUpdatedState(EventSeasonBanner *work, u32 state) {
    switch (state) {
    case SEASON_BANNER_STATE_INIT:
        state = SEASON_BANNER_STATE_LOAD;
        break;
    case SEASON_BANNER_STATE_LOAD:
        state = SEASON_BANNER_STATE_FADE_IN;
        break;
    case SEASON_BANNER_STATE_FADE_IN:
        if (EventSeasonBanner_CheckTimerEnd(work) == TRUE) {
            state = SEASON_BANNER_STATE_STAY;
        }
        break;
    case SEASON_BANNER_STATE_STAY:
        if (EventSeasonBanner_CheckTimerEnd(work) == TRUE || EventSeasonBanner_CheckUserSkipped(work) == TRUE) {
            state = SEASON_BANNER_STATE_FADE_OUT;
        }
        break;
    case SEASON_BANNER_STATE_FADE_OUT:
        if (EventSeasonBanner_CheckTimerEnd(work) == TRUE) {
            if (work->endSeason == work->season) {
                state = SEASON_BANNER_STATE_END;
            } else {
                state = SEASON_BANNER_STATE_LOAD;
            }
        }
        break;
    case SEASON_BANNER_STATE_END:
        break;
    }
    return state;
}

void EventSeasonBanner_ProcessState(EventSeasonBanner *work, u32 *state, u32 newState) {
    switch (newState) {
    case SEASON_BANNER_STATE_INIT:
        EventSeasonBanner_InitRenderer(work);
        break;
    case SEASON_BANNER_STATE_LOAD:
        work->season = Season_GetNext(work->season);
        EventSeasonBanner_LoadGraphics(work->season, work->heapId);
        break;
    case SEASON_BANNER_STATE_FADE_IN:
        GFL_BGSystemSetBGEnabled(SEASON_BANNER_BG, TRUE);
        GFL_BGSystemSetBGEnabled(0, FALSE);
        GX_SetMasterBrightness(0);
        G2x_SetBlendBrightness_(REG_BLDCNT_ADDR, 8, -16);
        work->duration = EventSeasonBanner_GetFadeInTime(work);
        break;
    case SEASON_BANNER_STATE_STAY:
        work->duration = EventSeasonBanner_GetStayTime(work);
        break;
    case SEASON_BANNER_STATE_FADE_OUT:
        work->duration = EventSeasonBanner_GetFadeOutTime(work);
        if (EventSeasonBanner_GetType(work) == SEASON_BANNER_TYPE_FIELD && work->season == work->endSeason) {
            FieldG2D_Prepare3DSurface(work->field);
            GFL_BGSystemSetBGEnabled(SEASON_BANNER_BG, TRUE);
            EventSeasonBanner_InvokeCallback(work);
        }
        break;
    case SEASON_BANNER_STATE_END:
        break;
    }
    *state = newState;
    work->timer = 0;
}

void EventSeasonBanner_Update(EventSeasonBanner *work, u32 *state) {
    u32 newState = EventSeasonBanner_GetUpdatedState(work, *state);

    if (*state != newState) {
        EventSeasonBanner_ProcessState(work, state, newState);
    }
}

void EventSeasonBanner_SetFieldBannerFlag(EventSeasonBanner *work) {
    if (work->field != NULL) {
        Field_SetSeasonBannerOverdrawFlag(work->field, TRUE);
    }
}

void EventSeasonBanner_End(EventSeasonBanner *work) {
    GFL_BGSystemSetBGEnabled(SEASON_BANNER_BG, FALSE);
    if (work->field != NULL) {
        Field_SetSeasonBannerOverdrawFlag(work->field, FALSE);
    }
    EventSeasonBanner_FreeRenderer(work);
}

u32 EventSeasonBanner_GetType(EventSeasonBanner *work) {
    return work->type;
}

BOOL EventSeasonBanner_CheckUserSkipped(EventSeasonBanner *work) {
    return work->cancelled;
}

void EventSeasonBanner_SetCancelled(EventSeasonBanner *work) {
    work->cancelled = TRUE;
}

BOOL EventSeasonBanner_CheckTimerEnd(EventSeasonBanner *work) {
    if (work->duration < work->timer) {
        return TRUE;
    }
    return FALSE;
}

u32 EventSeasonBanner_GetFadeInTime(EventSeasonBanner *work) {
    if (EventSeasonBanner_GetType(work) == SEASON_BANNER_TYPE_STANDALONE) {
        return 30;
    }
    return 10;
}

u32 EventSeasonBanner_GetFadeOutTime(EventSeasonBanner *work) {
    if (EventSeasonBanner_GetType(work) == SEASON_BANNER_TYPE_STANDALONE) {
        return 60;
    }
    if (work->season == work->endSeason) {
        return 20;
    }
    return 10;
}

u32 EventSeasonBanner_GetStayTime(EventSeasonBanner *work) {
    if (EventSeasonBanner_GetType(work) == SEASON_BANNER_TYPE_STANDALONE) {
        return 120;
    }
    if (work->season == work->endSeason) {
        return 60;
    }
    return 30;
}

void EventSeasonBanner_InvokeCallback(EventSeasonBanner *work) {
    if (work->callback != NULL) {
        work->callback(work->callbackArg);
    }
}
