// The ROM names this file field_fmission_info.c.
// The Funfest mission display on the field: the sprites for a mission's time left and score, which slide in and out
// as the mission runs. The ROM names the file in its heap allocation. Function names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0). The code was first written by mariano54 on their
// parallel-decomp branch.
// Additional helper and table names are our descriptive guesses.
#include "types.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "entralink/funfest_mission/funfest_mission_gimmick.h"
#include "field/map/map.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb_list.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/mi.h"
#include "system/game/game_system.h"
#include "system/sound/sound_system.h"
#include "system/system_funfest_mission.h"
#include "system/system_link_festival.h"

// The archive's files
enum {
    FUNFEST_MISSION_FILE_PALETTE,
    FUNFEST_MISSION_FILE_CHARS,
    FUNFEST_MISSION_FILE_CELLS,
    FUNFEST_MISSION_FILE_ANIMS,
};

// The cells' animation sequences. The mission icons follow the last, one for each of the mission's target kinds
enum {
    FUNFEST_MISSION_SEQUENCE_GROUP_DIGIT,
    FUNFEST_MISSION_SEQUENCE_DIGIT,
    FUNFEST_MISSION_SEQUENCE_COLON,
    FUNFEST_MISSION_SEQUENCE_GROUP_LABEL,
    FUNFEST_MISSION_SEQUENCE_SCORE_LABEL,
    FUNFEST_MISSION_SEQUENCE_TIME_PANEL,
    FUNFEST_MISSION_SEQUENCE_SCORE_GAIN,
    FUNFEST_MISSION_SEQUENCE_TIME_GAIN,
    FUNFEST_MISSION_SEQUENCE_FLASH,
    FUNFEST_MISSION_SEQUENCE_ICONS,
};

// The digits of a count or a score, and of the minutes or the seconds
#define FUNFEST_MISSION_COUNT_DIGITS 4
#define FUNFEST_MISSION_TIME_DIGITS 2

// The actors. At the bottom, slid up into place: with more than one player in the mission, a label and the digits of
// LinkFestival_GetShownScore's count; the score's label and digits; the mission's icon; and the highlight of a rising
// score, a flash over the digits and a sign beside the icon. At the top, slid down: the time's panel, its colon, the
// minutes, the seconds, and the highlight of time gained
enum {
    FUNFEST_MISSION_ACTOR_GROUP_LABEL,
    FUNFEST_MISSION_ACTOR_GROUP_DIGITS,
    FUNFEST_MISSION_ACTOR_SCORE_LABEL = FUNFEST_MISSION_ACTOR_GROUP_DIGITS + FUNFEST_MISSION_COUNT_DIGITS,
    FUNFEST_MISSION_ACTOR_SCORE_DIGITS,
    FUNFEST_MISSION_ACTOR_ICON = FUNFEST_MISSION_ACTOR_SCORE_DIGITS + FUNFEST_MISSION_COUNT_DIGITS,
    FUNFEST_MISSION_ACTOR_SCORE_FLASH,
    FUNFEST_MISSION_ACTOR_SCORE_GAIN,
    FUNFEST_MISSION_ACTOR_TIME_PANEL,
    FUNFEST_MISSION_ACTOR_COLON,
    FUNFEST_MISSION_ACTOR_MINUTES,
    FUNFEST_MISSION_ACTOR_SECONDS = FUNFEST_MISSION_ACTOR_MINUTES + FUNFEST_MISSION_TIME_DIGITS,
    FUNFEST_MISSION_ACTOR_TIME_FLASH = FUNFEST_MISSION_ACTOR_SECONDS + FUNFEST_MISSION_TIME_DIGITS,
    FUNFEST_MISSION_ACTOR_TIME_GAIN,
    FUNFEST_MISSION_ACTOR_COUNT,
};

// The frames that the actors take to slide into place, and that a highlight stays up
#define FUNFEST_MISSION_SLIDE_FRAMES 8
#define FUNFEST_MISSION_HIGHLIGHT_FRAMES 60

struct FieldFunfestMissionInfo {
    // This file never uses unk0, unk4 or unk24, which the allocation zeroes
    u32 unk0;
    u32 unk4;
    Field *field;
    // Open only while the display is created
    ArcTool *arc;
    HeapID heapId;
    LinkFestival *festival;
    FunfestMissionConfig *config;
    u8 shown : 1;
    // Whether the group's label and digits are shown, with more than one player in the mission
    u8 groupVisible : 1;
    // Whether the highlight of a rising score, or of time gained, is up, and the frames it has left
    u8 scoreAnim : 1;
    u8 timeAnim : 1;
    u8 scoreTimer;
    u8 timeTimer;
    // The seconds left that the digits show, 0xffff before the first
    u16 seconds;
    u32 unk24;
    u32 chars;
    u32 cellAnims;
    u32 palette;
    CellActorUnit *unit;
    CellActorRenderer *renderer;
    CellActor *actors[FUNFEST_MISSION_ACTOR_COUNT];
    // Where each actor rests
    CellActorPosition positions[FUNFEST_MISSION_ACTOR_COUNT];
    TCBExManager *tasks;
};

// A task that slides count actors from first into place, from yOffset away, over timer frames
typedef struct {
    FieldFunfestMissionInfo *info;
    u8 first;
    u8 count;
    int timer;
    fx32 step;
} FieldFunfestMissionSlide;

// A task that hides a highlight when the score's or the time's timer runs out
typedef struct {
    FieldFunfestMissionInfo *info;
} FieldFunfestMissionBlink;

static void FieldFunfestMissionInfo_LoadResources(FieldFunfestMissionInfo *info, ArcTool *arc);
static void FieldFunfestMissionInfo_FreeResources(FieldFunfestMissionInfo *info);
static CellActor *FieldFunfestMissionInfo_CreateActor(FieldFunfestMissionInfo *info, s16 x, s16 y, u16 sequence,
                                                      u8 priority);
static void FieldFunfestMissionInfo_CreateActors(FieldFunfestMissionInfo *info);
static void FieldFunfestMissionInfo_DeleteActors(FieldFunfestMissionInfo *info);
static void FieldFunfestMissionInfo_SetActorsVisible(FieldFunfestMissionInfo *info, BOOL visible);
static void FieldFunfestMissionInfo_Hide(FieldFunfestMissionInfo *info);
static BOOL FieldFunfestMissionInfo_IsGroupVisible(FieldFunfestMissionInfo *info);
static u32 FieldFunfestMissionInfo_GetDigit(u32 value, u8 digit);
static void FieldFunfestMissionInfo_SetNumber(FieldFunfestMissionInfo *info, u32 value, int digits, int firstActor,
                                              BOOL showZeros);
static void FieldFunfestMissionInfo_UpdateTime(FieldFunfestMissionInfo *info, BOOL force);
static void FieldFunfestMissionInfo_UpdateGroupCount(FieldFunfestMissionInfo *info);
static void FieldFunfestMissionInfo_SetActorX(FieldFunfestMissionInfo *info, u8 actor, u16 x);
static void FieldFunfestMissionInfo_GetScoreLayout(int targetKind, int score, u16 *iconX, u16 *scoreX);
static void FieldFunfestMissionInfo_UpdateScore(FieldFunfestMissionInfo *info);
static void FieldFunfestMissionInfo_Show(FieldFunfestMissionInfo *info);
static void FieldFunfestMissionInfo_StartSlide(FieldFunfestMissionInfo *info, u8 first, u8 count, int yOffset);
static void FieldFunfestMissionInfo_SlideTask(TCBEx *task, void *data);
static void FieldFunfestMissionInfo_UpdateScoreHighlight(FieldFunfestMissionInfo *info);
static void FieldFunfestMissionInfo_ScoreHighlightTask(TCBEx *task, void *data);
static void FieldFunfestMissionInfo_UpdateTimeHighlight(FieldFunfestMissionInfo *info);
static void FieldFunfestMissionInfo_TimeHighlightTask(TCBEx *task, void *data);

FieldFunfestMissionInfo *FieldFunfestMissionInfo_Create(GameSystem *gsys, HeapID heapId) {
    FieldFunfestMissionInfo *info =
        GFL_HeapAllocate(heapId, sizeof(FieldFunfestMissionInfo), TRUE, "field_fmission_info.c", 192);

    info->arc = GFL_ArcSystemCreateFileHandle(ARCID_FIELD_FMISSION_INFO, heapId);
    info->heapId = heapId;
    info->field = GSYS_GetField(gsys);
    info->festival = GSYS_GetLinkFestival(gsys);
    info->config = GetFunfestMissionCfg(info->festival);
    info->seconds = 0xffff;
    FieldFunfestMissionInfo_LoadResources(info, info->arc);
    FieldFunfestMissionInfo_CreateActors(info);
    info->tasks = GFL_TCBExManagerCreate(info->heapId, info->heapId, 16, 128);
    GFL_ArcToolFree(info->arc);
    info->arc = NULL;
    FieldFunfestMissionInfo_Hide(info);
    return info;
}

void FieldFunfestMissionInfo_Free(FieldFunfestMissionInfo *info) {
    GFL_TCBExManagerFreeTasks(info->tasks);
    GFL_TCBExManagerFree(info->tasks);
    FieldFunfestMissionInfo_DeleteActors(info);
    FieldFunfestMissionInfo_FreeResources(info);
    GFL_HeapFree(info);
}

void FieldFunfestMissionInfo_Update(FieldFunfestMissionInfo *info) {
    if (isFunfestMissionAvailable(info->config)) {
        BOOL running = Field_IsEventRunning(info->field);

        // The ROM reads shown again for the second test
        if (info->shown) {
            if (running) {
                FieldFunfestMissionInfo_Hide(info);
            } else {
                FieldFunfestMissionInfo_UpdateScoreHighlight(info);
                FieldFunfestMissionInfo_UpdateTimeHighlight(info);
            }
        } else if (!info->shown && !running) {
            FieldFunfestMissionInfo_Show(info);
        }
        GFL_TCBExManagerUpdate(info->tasks);
    }
}

void FieldFunfestMissionInfo_UpdateDisplay(FieldFunfestMissionInfo *info) {
    if (isFunfestMissionAvailable(info->config) && info->shown) {
        FieldFunfestMissionInfo_UpdateTime(info, FALSE);
        info->groupVisible = FieldFunfestMissionInfo_IsGroupVisible(info);
        FieldFunfestMissionInfo_UpdateGroupCount(info);
        FieldFunfestMissionInfo_UpdateScore(info);
    }
}

static void FieldFunfestMissionInfo_LoadResources(FieldFunfestMissionInfo *info, ArcTool *arc) {
    info->unit = CellActorUnit_Create(FUNFEST_MISSION_ACTOR_COUNT, 0, info->heapId);
    {
        CellActorSurfaceSetup surface = { 0, 0, 256, 192, 0, 2 };

        info->renderer = CellActorRenderer_Create(&surface, 1, info->heapId);
    }
    CellActorUnit_SetRenderer(info->unit, info->renderer);
    CellActorUnit_SetVisibleAnimOnly(info->unit, TRUE);
    CellActorUnit_SetSharedParams(info->unit, TRUE);
    info->palette =
        CellActorSystem_LoadPlttRange(arc, FUNFEST_MISSION_FILE_PALETTE, CELL_ACTOR_VRAM_MAIN, 160, 0, 1, info->heapId);
    info->chars = CellActorSystem_LoadChars(arc, FUNFEST_MISSION_FILE_CHARS, TRUE, CELL_ACTOR_VRAM_MAIN, info->heapId);
    info->cellAnims =
        CellActorSystem_LoadCellAnims(arc, FUNFEST_MISSION_FILE_CELLS, FUNFEST_MISSION_FILE_ANIMS, info->heapId);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
}

static void FieldFunfestMissionInfo_FreeResources(FieldFunfestMissionInfo *info) {
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, FALSE);
    CellActorSystem_FreeCellAnims(info->cellAnims);
    CellActorSystem_FreeChars(info->chars);
    CellActorSystem_FreePltt(info->palette);
    CellActorRenderer_Delete(info->renderer);
    CellActorUnit_Delete(info->unit);
}

static CellActor *FieldFunfestMissionInfo_CreateActor(FieldFunfestMissionInfo *info, s16 x, s16 y, u16 sequence,
                                                      u8 priority) {
    CellActorSetup setup;
    CellActor *actor;

    setup.x = x;
    setup.y = y;
    setup.sequence = sequence;
    setup.bgPriority = 1;
    setup.priority = priority;
    actor = CellActor_Create(info->unit, info->chars, info->palette, info->cellAnims, &setup, CELL_ACTOR_SURFACE_MAIN,
                             info->heapId);
    CellActor_SetAutoAnim(actor, FALSE);
    CellActor_SetDrawAnim(actor, FALSE);
    CellActor_SetVisible(actor, FALSE);
    return actor;
}

static void FieldFunfestMissionInfo_CreateActors(FieldFunfestMissionInfo *info) {
    int i;

    info->actors[FUNFEST_MISSION_ACTOR_GROUP_LABEL] =
        FieldFunfestMissionInfo_CreateActor(info, 0, 144, FUNFEST_MISSION_SEQUENCE_GROUP_LABEL, 2);
    info->actors[FUNFEST_MISSION_ACTOR_SCORE_LABEL] =
        FieldFunfestMissionInfo_CreateActor(info, 0, 168, FUNFEST_MISSION_SEQUENCE_SCORE_LABEL, 2);
    info->actors[FUNFEST_MISSION_ACTOR_TIME_PANEL] =
        FieldFunfestMissionInfo_CreateActor(info, 176, 0, FUNFEST_MISSION_SEQUENCE_TIME_PANEL, 2);
    for (i = 0; i < FUNFEST_MISSION_COUNT_DIGITS; i++) {
        info->actors[i + FUNFEST_MISSION_ACTOR_GROUP_DIGITS] =
            FieldFunfestMissionInfo_CreateActor(info, i * 8 + 46, 144, FUNFEST_MISSION_SEQUENCE_GROUP_DIGIT, 1);
        info->actors[i + FUNFEST_MISSION_ACTOR_SCORE_DIGITS] =
            FieldFunfestMissionInfo_CreateActor(info, i * 8 + 44, 172, FUNFEST_MISSION_SEQUENCE_DIGIT, 1);
    }
    info->actors[FUNFEST_MISSION_ACTOR_ICON] =
        FieldFunfestMissionInfo_CreateActor(info, 80, 180, FUNFEST_MISSION_SEQUENCE_ICONS, 1);
    for (i = 0; i < FUNFEST_MISSION_TIME_DIGITS; i++) {
        info->actors[i + FUNFEST_MISSION_ACTOR_MINUTES] =
            FieldFunfestMissionInfo_CreateActor(info, i * 8 + 204, 4, FUNFEST_MISSION_SEQUENCE_DIGIT, 1);
        // The seconds follow the minutes' columns, moved past the colon
        info->actors[i + FUNFEST_MISSION_ACTOR_SECONDS] = FieldFunfestMissionInfo_CreateActor(
            info, (i + FUNFEST_MISSION_TIME_DIGITS) * 8 + 209, 4, FUNFEST_MISSION_SEQUENCE_DIGIT, 1);
    }
    info->actors[FUNFEST_MISSION_ACTOR_COLON] =
        FieldFunfestMissionInfo_CreateActor(info, 219, 4, FUNFEST_MISSION_SEQUENCE_COLON, 1);
    CellActor_SetAutoAnim(info->actors[FUNFEST_MISSION_ACTOR_COLON], TRUE);
    info->actors[FUNFEST_MISSION_ACTOR_SCORE_FLASH] =
        FieldFunfestMissionInfo_CreateActor(info, 40, 172, FUNFEST_MISSION_SEQUENCE_FLASH, 0);
    info->actors[FUNFEST_MISSION_ACTOR_TIME_FLASH] =
        FieldFunfestMissionInfo_CreateActor(info, 208, 4, FUNFEST_MISSION_SEQUENCE_FLASH, 0);
    CellActor_SetAutoAnim(info->actors[FUNFEST_MISSION_ACTOR_SCORE_FLASH], TRUE);
    CellActor_SetAutoAnim(info->actors[FUNFEST_MISSION_ACTOR_TIME_FLASH], TRUE);
    info->actors[FUNFEST_MISSION_ACTOR_SCORE_GAIN] =
        FieldFunfestMissionInfo_CreateActor(info, 104, 180, FUNFEST_MISSION_SEQUENCE_SCORE_GAIN, 2);
    info->actors[FUNFEST_MISSION_ACTOR_TIME_GAIN] =
        FieldFunfestMissionInfo_CreateActor(info, 104, 4, FUNFEST_MISSION_SEQUENCE_TIME_GAIN, 2);
    for (i = 0; i < FUNFEST_MISSION_ACTOR_COUNT; i++) {
        CellActor_GetSurfacePosition(info->actors[i], &info->positions[i], CELL_ACTOR_SURFACE_MAIN);
    }
}

static void FieldFunfestMissionInfo_DeleteActors(FieldFunfestMissionInfo *info) {
    int i;

    for (i = 0; i < FUNFEST_MISSION_ACTOR_COUNT; i++) {
        CellActor_SetVisible(info->actors[i], FALSE);
        CellActor_Delete(info->actors[i]);
    }
}

static void FieldFunfestMissionInfo_SetActorsVisible(FieldFunfestMissionInfo *info, BOOL visible) {
    int i;

    for (i = 0; i < FUNFEST_MISSION_ACTOR_COUNT; i++) {
        CellActor_SetVisible(info->actors[i], visible);
    }
}

static void FieldFunfestMissionInfo_Hide(FieldFunfestMissionInfo *info) {
    FieldFunfestMissionInfo_SetActorsVisible(info, FALSE);
    info->shown = FALSE;
    CellActorUnit_SetActive(info->unit, FALSE);
    info->scoreTimer = 0;
}

static BOOL FieldFunfestMissionInfo_IsGroupVisible(FieldFunfestMissionInfo *info) {
    return LinkFestival_GetMemberCount(info->festival) > 1;
}

static u32 FieldFunfestMissionInfo_GetDigit(u32 value, u8 digit) {
    u32 powers[8] = { 1, 10, 100, 1000, 10000, 100000, 1000000, 10000000 };

    return value % powers[digit + 1] / powers[digit];
}

static void FieldFunfestMissionInfo_SetNumber(FieldFunfestMissionInfo *info, u32 value, int digits, int firstActor,
                                              BOOL showZeros) {
    int i;
    BOOL started = FALSE;

    for (i = digits - 1; i >= 0; i--) {
        int digit = FieldFunfestMissionInfo_GetDigit(value, i);

        if (i > 0 && !showZeros) {
            BOOL visible = FALSE;

            if (digit > 0 || started) {
                visible = TRUE;
                started = TRUE;
            }
            CellActor_SetVisible(info->actors[firstActor], visible);
        } else {
            CellActor_SetVisible(info->actors[firstActor], TRUE);
        }
        CellActor_SetAnimFrame(info->actors[firstActor], digit);
        firstActor++;
    }
}

static void FieldFunfestMissionInfo_UpdateTime(FieldFunfestMissionInfo *info, BOOL force) {
    int time = LinkFestival_GetSecondsLeft(info->festival);
    int minutes = time / 60;

    if (time != info->seconds || force) {
        FieldFunfestMissionInfo_SetNumber(info, minutes % 60, FUNFEST_MISSION_TIME_DIGITS,
                                          FUNFEST_MISSION_ACTOR_MINUTES, TRUE);
        FieldFunfestMissionInfo_SetNumber(info, time % 60, FUNFEST_MISSION_TIME_DIGITS, FUNFEST_MISSION_ACTOR_SECONDS,
                                          TRUE);
        info->seconds = time;
        if (!force && time > 0 && time <= 10) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE5);
        }
    }
}

static void FieldFunfestMissionInfo_UpdateGroupCount(FieldFunfestMissionInfo *info) {
    if (info->groupVisible) {
        CellActor_SetVisible(info->actors[FUNFEST_MISSION_ACTOR_GROUP_LABEL], TRUE);
        FieldFunfestMissionInfo_SetNumber(info, LinkFestival_GetShownScore(info->festival),
                                          FUNFEST_MISSION_COUNT_DIGITS, FUNFEST_MISSION_ACTOR_GROUP_DIGITS, FALSE);
    }
}

static void FieldFunfestMissionInfo_SetActorX(FieldFunfestMissionInfo *info, u8 actor, u16 x) {
    info->positions[actor].x = x;
    CellActor_SetSurfacePosition(info->actors[actor], &info->positions[actor], CELL_ACTOR_SURFACE_MAIN);
}

// Where the mission's icon and the player's score go, the same whatever the mission and the score
static void FieldFunfestMissionInfo_GetScoreLayout(int targetKind, int score, u16 *iconX, u16 *scoreX) {
    *iconX = 80;
    *scoreX = 44;
}

static void FieldFunfestMissionInfo_UpdateScore(FieldFunfestMissionInfo *info) {
    int i;
    int targetKind = info->config->info.targetKind;
    int score = LinkFestival_GetShownTotal(info->festival);
    u16 iconX;
    u16 scoreX;

    FieldFunfestMissionInfo_SetNumber(info, score, FUNFEST_MISSION_COUNT_DIGITS, FUNFEST_MISSION_ACTOR_SCORE_DIGITS,
                                      FALSE);
    CellActor_SetSequence(info->actors[FUNFEST_MISSION_ACTOR_ICON], targetKind + FUNFEST_MISSION_SEQUENCE_ICONS);
    CellActor_RestartAnim(info->actors[FUNFEST_MISSION_ACTOR_ICON]);
    FieldFunfestMissionInfo_GetScoreLayout(targetKind, score, &iconX, &scoreX);
    FieldFunfestMissionInfo_SetActorX(info, FUNFEST_MISSION_ACTOR_ICON, iconX);
    for (i = 0; i < FUNFEST_MISSION_COUNT_DIGITS; i++) {
        FieldFunfestMissionInfo_SetActorX(info, i + FUNFEST_MISSION_ACTOR_SCORE_DIGITS, scoreX + i * 8);
    }
}

static void FieldFunfestMissionInfo_Show(FieldFunfestMissionInfo *info) {
    info->groupVisible = FieldFunfestMissionInfo_IsGroupVisible(info);
    // The bottom's actors, from the group's label or the score's, slide up, and the top's slide down
    if (info->groupVisible) {
        FieldFunfestMissionInfo_StartSlide(info, FUNFEST_MISSION_ACTOR_GROUP_LABEL,
                                           FUNFEST_MISSION_ACTOR_TIME_PANEL - FUNFEST_MISSION_ACTOR_GROUP_LABEL, 48);
    } else {
        FieldFunfestMissionInfo_StartSlide(info, FUNFEST_MISSION_ACTOR_SCORE_LABEL,
                                           FUNFEST_MISSION_ACTOR_TIME_PANEL - FUNFEST_MISSION_ACTOR_SCORE_LABEL, 48);
    }
    FieldFunfestMissionInfo_StartSlide(info, FUNFEST_MISSION_ACTOR_TIME_PANEL,
                                       FUNFEST_MISSION_ACTOR_COUNT - FUNFEST_MISSION_ACTOR_TIME_PANEL, -24);
    FieldFunfestMissionInfo_UpdateScoreHighlight(info);
    FieldFunfestMissionInfo_UpdateTimeHighlight(info);
    FieldFunfestMissionInfo_UpdateTime(info, TRUE);
    FieldFunfestMissionInfo_UpdateGroupCount(info);
    FieldFunfestMissionInfo_UpdateScore(info);
    info->shown = TRUE;
    CellActorUnit_SetActive(info->unit, TRUE);
}

static void FieldFunfestMissionInfo_StartSlide(FieldFunfestMissionInfo *info, u8 first, u8 count, int yOffset) {
    FieldFunfestMissionSlide *slide;
    int i;
    TCBEx *task =
        GFL_TCBExManagerAddTask(info->tasks, FieldFunfestMissionInfo_SlideTask, sizeof(FieldFunfestMissionSlide), 0);

    slide = GFL_TCBExGetData(task);
    MI_CpuFill8(slide, 0, sizeof(FieldFunfestMissionSlide));
    slide->info = info;
    slide->first = first;
    slide->count = count;
    slide->timer = FUNFEST_MISSION_SLIDE_FRAMES;
    for (i = 0; i < count; i++) {
        int actor = first + i;
        CellActorPosition pos;

        pos.x = info->positions[actor].x;
        pos.y = yOffset + info->positions[actor].y;
        CellActor_SetSurfacePosition(info->actors[actor], &pos, CELL_ACTOR_SURFACE_MAIN);
        // The last two, a highlight, stay hidden
        if (i < count - 2) {
            CellActor_SetVisible(info->actors[actor], TRUE);
        }
    }
    slide->step = FX_Div(FX32_CONST(yOffset), FX32_CONST(slide->timer));
}

static void FieldFunfestMissionInfo_SlideTask(TCBEx *task, void *data) {
    FieldFunfestMissionSlide *slide = data;
    FieldFunfestMissionInfo *info = slide->info;
    int i;
    CellActorPosition pos;

    if (!info->shown) {
        GFL_TCBExRequestEnd(task);
        return;
    }
    if (slide->timer-- > 0) {
        for (i = slide->first; i < slide->first + slide->count; i++) {
            pos.x = info->positions[i].x;
            pos.y = info->positions[i].y + FX_Whole(slide->step * slide->timer);
            CellActor_SetSurfacePosition(info->actors[i], &pos, CELL_ACTOR_SURFACE_MAIN);
        }
    } else {
        for (i = slide->first; i < slide->first + slide->count; i++) {
            CellActor_SetSurfacePosition(info->actors[i], &info->positions[i], CELL_ACTOR_SURFACE_MAIN);
        }
        GFL_TCBExRequestEnd(task);
    }
}

static void FieldFunfestMissionInfo_UpdateScoreHighlight(FieldFunfestMissionInfo *info) {
    u32 score = LinkFestival_GetTotalScore(info->festival);

    if (LinkFestival_GetShownTotal(info->festival) < score) {
        info->scoreTimer = FUNFEST_MISSION_HIGHLIGHT_FRAMES;
        LinkFestival_SetShownTotal(info->festival, score);
        GFL_SoundSEPlay(SEQ_SE_SW_FES_04);
        if (!info->scoreAnim) {
            TCBEx *task;
            FieldFunfestMissionBlink *blink;

            info->scoreAnim = TRUE;
            task = GFL_TCBExManagerAddTask(info->tasks, FieldFunfestMissionInfo_ScoreHighlightTask,
                                           sizeof(FieldFunfestMissionBlink), 0);
            blink = GFL_TCBExGetData(task);
            MI_CpuFill8(blink, 0, sizeof(FieldFunfestMissionBlink));
            blink->info = info;
            CellActor_SetVisible(info->actors[FUNFEST_MISSION_ACTOR_SCORE_GAIN], TRUE);
            CellActor_SetVisible(info->actors[FUNFEST_MISSION_ACTOR_SCORE_FLASH], TRUE);
        }
    }
}

static void FieldFunfestMissionInfo_ScoreHighlightTask(TCBEx *task, void *data) {
    FieldFunfestMissionBlink *blink = data;
    FieldFunfestMissionInfo *info = blink->info;

    if (info->scoreTimer != 0) {
        info->scoreTimer--;
        return;
    }
    CellActor_SetVisible(info->actors[FUNFEST_MISSION_ACTOR_SCORE_GAIN], FALSE);
    CellActor_SetVisible(info->actors[FUNFEST_MISSION_ACTOR_SCORE_FLASH], FALSE);
    info->scoreAnim = FALSE;
    GFL_TCBExRequestEnd(task);
}

static void FieldFunfestMissionInfo_UpdateTimeHighlight(FieldFunfestMissionInfo *info) {
    if (LinkFestival_GetSecondsGained(info->festival)) {
        info->timeTimer = FUNFEST_MISSION_HIGHLIGHT_FRAMES;
        LinkFestival_ClearSecondsGained(info->festival);
        if (!info->timeAnim) {
            TCBEx *task;
            FieldFunfestMissionBlink *blink;

            info->timeAnim = TRUE;
            task = GFL_TCBExManagerAddTask(info->tasks, FieldFunfestMissionInfo_TimeHighlightTask,
                                           sizeof(FieldFunfestMissionBlink), 0);
            blink = GFL_TCBExGetData(task);
            MI_CpuFill8(blink, 0, sizeof(FieldFunfestMissionBlink));
            blink->info = info;
            CellActor_SetVisible(info->actors[FUNFEST_MISSION_ACTOR_TIME_GAIN], TRUE);
            CellActor_SetVisible(info->actors[FUNFEST_MISSION_ACTOR_TIME_FLASH], TRUE);
        }
    }
}

static void FieldFunfestMissionInfo_TimeHighlightTask(TCBEx *task, void *data) {
    FieldFunfestMissionBlink *blink = data;
    FieldFunfestMissionInfo *info = blink->info;

    if (info->timeTimer != 0) {
        info->timeTimer--;
        return;
    }
    CellActor_SetVisible(info->actors[FUNFEST_MISSION_ACTOR_TIME_GAIN], FALSE);
    CellActor_SetVisible(info->actors[FUNFEST_MISSION_ACTOR_TIME_FLASH], FALSE);
    info->timeAnim = FALSE;
    GFL_TCBExRequestEnd(task);
}
