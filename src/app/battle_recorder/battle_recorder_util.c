// The ROM names this file br_util.c.
// The Battle Recorder's utilities: message windows, lists of strings, the profile of a video's player, the sequences
// its screens step through, and the ball effect that circles a touch. The name is the ROM's string, from
// GFL_HeapAllocate's asserts

#include "types.h"
#include "app/battle_recorder/battle_recorder_util.h"
#include "constants/arc.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "nitro/math.h"
#include "pml/pml_pokemon_party.h"
#include "system/easy_chat/easy_chat_data.h"
#include "system/easy_chat/easy_chat_draw.h"
#include "system/player/player_my_status.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_word_set.h"

struct BattleRecorderMessageWindow {
    PrintWindow print;
    PrintQueue *que;
    BmpWindow *bmpWindow;
    StringBuf *str;
    u16 clear_color;
    u16 frame;
    u32 position_type;
    BattleRecorderPoint pos;
};

#define BATTLE_RECORDER_LIST_HITTBL_MAX 10

typedef BOOL (*BattleRecorderListMoveFunction)(BattleRecorderList *p_work, s32 dir);
typedef BOOL (*BattleRecorderListIsMoveFunction)(BattleRecorderList *p_work);
typedef void (*BattleRecorderListDecideFunction)(BattleRecorderList *p_work);

struct BattleRecorderList {
    BattleRecorderListParam param;
    // The scroll arrows, then the sidebar's arrows
    CellActor *cellActorWork[4];
    BmpWindow *bmpWindow;
    // Set to 0 and never read
    u16 unused3C;
    u16 list_max;
    u16 cursor;
    u16 list;
    u16 line_max;
    u32 select;
    s8 slide;
    u8 is_slide;
    BattleRecorderListMoveFunction move_function;
    BattleRecorderListIsMoveFunction ismove_function;
    BattleRecorderListDecideFunction decide_function;
    TouchRect hittbl[BATTLE_RECORDER_LIST_HITTBL_MAX];
    BOOL is_hold;
    u16 hold_y;
    GFLBitmap *bmp[];
};

#define BATTLE_RECORDER_PROFILE_MSGWIN_MAX 7

struct BattleRecorderProfile {
    BattleRecorderMessageWindow *msgwin[BATTLE_RECORDER_PROFILE_MSGWIN_MAX];
    BattleRecorderResource *res;
    EasyChatDraw *easyChat;
    CellActor *pokemonIcon;
    CellActor *trainer;
    u32 pokemonIconPlt;
    u32 pokemonIconCharacter;
    u32 pokemonIconCel;
    u32 trainerPlt;
    u32 trainerCharacter;
    u32 trainerCel;
};

// A profile message window and the message it shows
typedef struct {
    u8 x;
    u8 y;
    u8 w;
    u8 h;
    u32 messageID;
} BattleRecorderProfileMessageWindowData;

struct BattleRecorderSequence {
    BattleRecorderSequenceFunction sequence_function;
    u32 seq;
    void *p_work_adrs;
    u32 unusedC;
};

// The motions of a ball: around a circle as its radius changes, around a circle, along a line, or after another
// point
typedef struct {
    BattleRecorderPoint center;
    BattleRecorderPoint now;
    u16 r_start;
    s16 r_end;
    u16 rot_start;
    u16 rot_end;
    int sync_max;
} BattleRecorderBallCircle;

typedef struct {
    BattleRecorderPoint center;
    BattleRecorderPoint now;
    u16 r;
    u16 rot;
    s32 sync_max;
} BattleRecorderBallRot;

typedef struct {
    BattleRecorderPoint start;
    BattleRecorderPoint end;
    BattleRecorderPoint now;
    s32 sync_start;
    s32 sync_max;
} BattleRecorderBallLine;

typedef struct {
    const BattleRecorderPoint *target;
    fx32 x;
    fx32 y;
    fx32 z;
    fx32 speed;
} BattleRecorderBallFollow;

typedef union {
    BattleRecorderBallCircle circle;
    BattleRecorderBallRot rot;
    BattleRecorderBallLine line;
    BattleRecorderBallFollow follow;
} BattleRecorderBallMove;

#define BATTLE_RECORDER_BALL_NUMBER 12

struct BattleRecorderBallEffect {
    BattleRecorderPoint pos;
    const BattleRecorderPoint *p_follow;
    u32 display;
    BattleRecorderSequence *seq;
    BattleRecorderResource *res;
    BattleRecorderBallMove move[BATTLE_RECORDER_BALL_NUMBER];
    BattleRecorderPoint ball[BATTLE_RECORDER_BALL_NUMBER];
    CellActor *cellActorWork[BATTLE_RECORDER_BALL_NUMBER];
    s32 cnt;
    BOOL is_end;
    // Never read or written
    u32 unused230;
    BOOL is_move_end[BATTLE_RECORDER_BALL_NUMBER];
};

static void BattleRecorderMessageWindow_GetPrintPosition(u32 type, const BattleRecorderPoint *cp_position,
                                                         GFLBitmap *bmp, const StringBuf *str, Font *font,
                                                         BattleRecorderPoint *p_position);
static void BattleRecorderList_WriteCore(BattleRecorderList *p_work, u16 list);
static s32 BattleRecorderList_GetSlide(BattleRecorderList *p_work);
static void BattleRecorderList_BlitBmp(GFLBitmap *src, GFLBitmap *dst, u16 src_x, u16 src_y, u16 dst_x, u16 dst_y,
                                       u16 w, u16 h);
static BOOL BattleRecorderList_Move_Touch(BattleRecorderList *p_work, s32 dir);
static BOOL BattleRecorderList_Move_Cursor(BattleRecorderList *p_work, s32 dir);
static BOOL BattleRecorderList_IsMove_Touch(BattleRecorderList *p_work);
static BOOL BattleRecorderList_IsMove_Cursor(BattleRecorderList *p_work);
static void BattleRecorderList_Decide_Touch(BattleRecorderList *p_work);
static void BattleRecorderList_Decide_Cursor(BattleRecorderList *p_work);
static void BattleRecorderBallEffect_Sequence_Wait(BattleRecorderSequence *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderBallEffect_Sequence_Spread(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                     void *p_work_adrs);
static void BattleRecorderBallEffect_Sequence_Line(BattleRecorderSequence *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderBallEffect_Sequence_LineRot(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                      void *p_work_adrs);
static void BattleRecorderBallEffect_Sequence_Rot(BattleRecorderSequence *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderBallEffect_Sequence_RotSmall(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                       void *p_work_adrs);
static void BattleRecorderBallEffect_Sequence_Stop(BattleRecorderSequence *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderBallEffect_Sequence_Touch(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                    void *p_work_adrs);
static void BattleRecorderBallEffect_Sequence_Ring(BattleRecorderSequence *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderBallCircle_Init(BattleRecorderBallCircle *p_work, const BattleRecorderPoint *cp_center,
                                          u16 r_start, u16 r_end, u16 rot_start, u16 rot_end, s32 sync_max);
static BOOL BattleRecorderBallCircle_Main(BattleRecorderBallCircle *p_work, BattleRecorderPoint *p_now, int sync);
static void BattleRecorderBallRot_Init(BattleRecorderBallRot *p_work, const BattleRecorderPoint *cp_center, u16 r,
                                       u16 rot, s32 sync_max);
static BOOL BattleRecorderBallRot_Main(BattleRecorderBallRot *p_work, BattleRecorderPoint *p_now, s32 sync);
static void BattleRecorderBallLine_Init(BattleRecorderBallLine *p_work, const BattleRecorderPoint *cp_start,
                                        const BattleRecorderPoint *cp_end, s32 sync_start, s32 sync_max);
static BOOL BattleRecorderBallLine_Main(BattleRecorderBallLine *p_work, BattleRecorderPoint *p_now, s32 sync);
static void BattleRecorderBallFollow_Init(BattleRecorderBallFollow *p_work, const BattleRecorderPoint *cp_target,
                                          const BattleRecorderPoint *cp_start, fx32 speed);
static BOOL BattleRecorderBallFollow_Main(BattleRecorderBallFollow *p_work, BattleRecorderPoint *p_now);

// Where the balls of the effects start and end. Four objects, declared in an order that MWCC's size sort lays out
// as the ROM has them: top, center, above, below
static const BattleRecorderPoint sc_ball_position_center = { 128, 96 };
static const BattleRecorderPoint sc_ball_position_above = { 128, -16 };
static const BattleRecorderPoint sc_ball_position_top = { 128, 16 };
static const BattleRecorderPoint sc_ball_position_below = { 128, 216 };

// The scroll areas at the sides of a list
static const TouchRect sc_slide_rect[] = {
    { 8, 128, 8, 32 },
    { 8, 128, 224, 248 },
    { TOUCH_RECT_END, TOUCH_RECT_END, TOUCH_RECT_END, TOUCH_RECT_END },
};

// The palette of each trainer appearance of the Union Room
static const u8 sc_union_plt[16] = { 2, 3, 6, 5, 4, 5, 2, 0, 1, 3, 6, 5, 4, 7, 7, 0 };

// Where the cursor's balls circle, for each row of a cursor list
static const BattleRecorderPoint sc_cursor_position[] = {
    { 24, 76 }, { 24, 100 }, { 24, 124 }, { 24, 148 }, { 24, 172 },
};

static const BattleRecorderProfileMessageWindowData sc_profile_msgwin[BATTLE_RECORDER_PROFILE_MSGWIN_MAX] = {
    { 7, 4, 18, 2, 14 },  { 17, 8, 11, 4, 16 }, { 4, 11, 12, 2, 17 }, { 3, 13, 25, 2, 23 },
    { 3, 15, 25, 2, 24 }, { 4, 17, 11, 2, 18 }, { 3, 19, 26, 4, 0 },
};

// Shows the scroll arrows of the directions the list can still scroll in
static inline void BattleRecorderList_UpdateArrow(BattleRecorderList *p_work) {
    if (p_work->is_slide) {
        if (p_work->list == 0) {
            CellActor_SetVisible(p_work->cellActorWork[0], FALSE);
        } else {
            CellActor_SetVisible(p_work->cellActorWork[0], TRUE);
        }
        if (p_work->list + p_work->line_max == p_work->param.list_max) {
            CellActor_SetVisible(p_work->cellActorWork[1], FALSE);
        } else {
            CellActor_SetVisible(p_work->cellActorWork[1], TRUE);
        }
    }
}

BattleRecorderMessageWindow *BattleRecorderMessageWindow_Init(u16 frame, u8 x, u8 y, u8 w, u8 h, u8 plt,
                                                              PrintQueue *que, HeapID heapId) {
    BattleRecorderMessageWindow *p_work =
        GFL_HeapAllocate(heapId, sizeof(BattleRecorderMessageWindow), FALSE, "br_util.c", 95);

    MI_CpuFill8(p_work, 0, sizeof(BattleRecorderMessageWindow));
    p_work->clear_color = 0;
    p_work->que = que;
    p_work->frame = frame;
    p_work->str = GFL_StringBufCreate(255, heapId);
    p_work->bmpWindow = BmpWindow_CreateDynamic(frame, x, y, w, h, plt, TRUE);
    PrintWindow_Init(&p_work->print, p_work->bmpWindow);
    GFL_BitmapFill(BmpWindow_GetBitmap(p_work->bmpWindow), p_work->clear_color);
    BmpWindow_TransferNow(p_work->bmpWindow);
    return p_work;
}

void BattleRecorderMessageWindow_Exit(BattleRecorderMessageWindow *p_work) {
    BmpWindow_ClearScreen(p_work->bmpWindow);
    BmpWindow_Free(p_work->bmpWindow);
    GFL_StringBufFree(p_work->str);
    GFL_HeapFree(p_work);
}

void BattleRecorderMessageWindow_Print(BattleRecorderMessageWindow *p_work, MessageData *msg, u32 stringID, Font *font,
                                       u16 color) {
    BattleRecorderPoint pos;

    GFL_BitmapFill(BmpWindow_GetBitmap(p_work->bmpWindow), p_work->clear_color);
    GFL_MessageDataLoadStringBuffer(msg, stringID, p_work->str);
    BattleRecorderMessageWindow_GetPrintPosition(p_work->position_type, &p_work->pos,
                                                 BmpWindow_GetBitmap(p_work->bmpWindow), p_work->str, font, &pos);
    PrintWindow_Print(&p_work->print, p_work->que, pos.x, pos.y, p_work->str, font, color);
}

void BattleRecorderMessageWindow_PrintBuf(BattleRecorderMessageWindow *p_work, const StringBuf *str, Font *font,
                                          u16 color) {
    BattleRecorderPoint pos;

    GFL_BitmapFill(BmpWindow_GetBitmap(p_work->bmpWindow), p_work->clear_color);
    GFL_StringBufCopy(p_work->str, str);
    BattleRecorderMessageWindow_GetPrintPosition(p_work->position_type, &p_work->pos,
                                                 BmpWindow_GetBitmap(p_work->bmpWindow), p_work->str, font, &pos);
    PrintWindow_Print(&p_work->print, p_work->que, pos.x, pos.y, p_work->str, font, color);
}

BOOL BattleRecorderMessageWindow_Main(BattleRecorderMessageWindow *p_work) {
    PrintWindow_Flush(&p_work->print, p_work->que);
    return p_work->print.flushPending == FALSE;
}

void BattleRecorderMessageWindow_SetPosition(BattleRecorderMessageWindow *p_work, s32 x, s32 y, u32 type) {
    p_work->position_type = type;
    p_work->pos.x = x;
    p_work->pos.y = y;
}

static void BattleRecorderMessageWindow_GetPrintPosition(u32 type, const BattleRecorderPoint *cp_position,
                                                         GFLBitmap *bmp, const StringBuf *str, Font *font,
                                                         BattleRecorderPoint *p_position) {
    switch (type) {
    case BATTLE_RECORDER_MSGWIN_POSITION_ABSOLUTE:
        *p_position = *cp_position;
        break;
    case BATTLE_RECORDER_MSGWIN_POSITION_WH_CENTER: {
        u32 x = GFL_BitmapGetWidth(bmp) / 2;
        u32 y = GFL_BitmapGetHeight(bmp) / 2;

        x -= GFL_FontGetBlockWidth(str, font, 0) / 2;
        y -= GFL_FontGetBlockHeight(str, font) / 2;
        p_position->x = x + cp_position->x;
        p_position->y = y + cp_position->y;
        break;
    }
    }
}

// NitroSDK's MATH_IMin, which nitro/math.h doesn't have yet
static inline int MATH_IMin(int a, int b) {
    return (a <= b) ? a : b;
}

BattleRecorderList *BattleRecorderList_Init(const BattleRecorderListParam *cp_param, HeapID heapId) {
    BattleRecorderList *p_work;
    u32 size = sizeof(BattleRecorderList) + sizeof(GFLBitmap *) * cp_param->list_max;
    int i;

    p_work = GFL_HeapAllocate(heapId, size, FALSE, "br_util.c", 417);
    MI_CpuFill8(p_work, 0, size);
    p_work->param = *cp_param;
    p_work->unused3C = 0;
    p_work->list_max = cp_param->list_max;
    p_work->line_max = cp_param->h / cp_param->string_line;
    p_work->line_max = MATH_IMin(p_work->line_max, cp_param->list_max);
    if (cp_param->pos != NULL) {
        p_work->list = cp_param->pos->list;
        p_work->cursor = cp_param->pos->cursor;
    }

    if (p_work->param.type == BATTLE_RECORDER_LIST_TYPE_TOUCH) {
        for (i = 0; i < p_work->line_max; i++) {
            // GFL_ASSERT written out: the game prints the names this code had before, for
            // BATTLE_RECORDER_LIST_HITTBL_MAX (BR_LIST_HITTBL_MAX)
            if (!(i < BATTLE_RECORDER_LIST_HITTBL_MAX)) {
                GFL_DebugAssertFail("", 0, "i < BR_LIST_HITTBL_MAX");
            }
            p_work->hittbl[i].left = p_work->param.x * 8;
            p_work->hittbl[i].top = (p_work->param.y + i * p_work->param.string_line) * 8;
            p_work->hittbl[i].right = (p_work->param.x + p_work->param.w) * 8;
            p_work->hittbl[i].bottom = (p_work->param.y + (i + 1) * p_work->param.string_line) * 8;
        }
        // GFL_ASSERT written out: the game prints the names this code had before, for BATTLE_RECORDER_LIST_HITTBL_MAX
        // (BR_LIST_HITTBL_MAX)
        if (!(i < BATTLE_RECORDER_LIST_HITTBL_MAX)) {
            GFL_DebugAssertFail("", 0, "i < BR_LIST_HITTBL_MAX");
        }
        p_work->hittbl[i].left = TOUCH_RECT_END;
        p_work->hittbl[i].top = TOUCH_RECT_END;
        p_work->hittbl[i].right = TOUCH_RECT_END;
        p_work->hittbl[i].bottom = TOUCH_RECT_END;
        p_work->move_function = BattleRecorderList_Move_Touch;
        p_work->ismove_function = BattleRecorderList_IsMove_Touch;
        p_work->decide_function = BattleRecorderList_Decide_Touch;
    } else if (p_work->param.type == BATTLE_RECORDER_LIST_TYPE_CURSOR) {
        p_work->move_function = BattleRecorderList_Move_Cursor;
        p_work->ismove_function = BattleRecorderList_IsMove_Cursor;
        p_work->decide_function = BattleRecorderList_Decide_Cursor;
        if (p_work->param.ballCursor != NULL) {
            BattleRecorderBallEffect_Start(p_work->param.ballCursor, BATTLE_RECORDER_BALL_EFFECT_ROT_SMALL,
                                           &sc_cursor_position[p_work->cursor]);
        }
    }

    p_work->bmpWindow = BmpWindow_CreateDynamic(cp_param->frame, cp_param->x, cp_param->y, cp_param->w, cp_param->h,
                                                cp_param->plt, TRUE);
    BmpWindow_FlushMap(p_work->bmpWindow);
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(p_work->bmpWindow));

    {
        CellActorSetup setup;
        BattleRecorderResourceObjData obj;
        u32 display;
        BOOL ret;

        MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
        if (cp_param->frame < BGSYS_BG_SUB) {
            BattleRecorderResource_LoadOBJ(p_work->param.res, BATTLE_RECORDER_RESOURCE_OBJ_SCROLL_ARROW_M, heapId);
            ret =
                BattleRecorderResource_GetObjData(p_work->param.res, BATTLE_RECORDER_RESOURCE_OBJ_SCROLL_ARROW_M, &obj);
            GFL_ASSERT(ret);
            display = CELL_ACTOR_SURFACE_MAIN;
        } else {
            BattleRecorderResource_LoadOBJ(p_work->param.res, BATTLE_RECORDER_RESOURCE_OBJ_SCROLL_ARROW_S, heapId);
            ret =
                BattleRecorderResource_GetObjData(p_work->param.res, BATTLE_RECORDER_RESOURCE_OBJ_SCROLL_ARROW_S, &obj);
            GFL_ASSERT(ret);
            display = CELL_ACTOR_SURFACE_SUB;
        }
        setup.x = 128;
        setup.priority = 0;
        for (i = 0; i < 2; i++) {
            if (cp_param->type == BATTLE_RECORDER_LIST_TYPE_TOUCH) {
                setup.y = i == 0 ? 16 : 128;
            } else {
                setup.y = i == 0 ? 64 : 184;
            }
            setup.sequence = i;
            p_work->cellActorWork[i] =
                CellActor_Create(cp_param->unit, obj.character, obj.plt, obj.cell, &setup, display, heapId);
            CellActor_SetAutoAnim(p_work->cellActorWork[i], TRUE);
            CellActor_SetObjMode(p_work->cellActorWork[i], TRUE);
        }
        CellActor_SetVisible(p_work->cellActorWork[0], FALSE);
    }
    {
        CellActorSetup setup;
        BattleRecorderResourceObjData obj;
        BOOL ret;

        MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
        setup.y = 72;
        setup.sequence = 5;
        setup.priority = 0;
        ret = BattleRecorderResource_GetObjData(p_work->param.res, BATTLE_RECORDER_RESOURCE_OBJ_CONTROLS_S, &obj);
        GFL_ASSERT(ret);
        for (i = 2; i < 4; i++) {
            setup.x = i == 2 ? 24 : 232;
            p_work->cellActorWork[i] = CellActor_Create(p_work->param.unit, obj.character, obj.plt, obj.cell, &setup,
                                                        CELL_ACTOR_SURFACE_SUB, heapId);
            CellActor_SetObjMode(p_work->cellActorWork[i], TRUE);
        }
    }
    {
        Font *font = BattleRecorderResource_GetFont(p_work->param.res);

        for (i = 0; i < p_work->param.list_max; i++) {
            const StringBuf *str = p_work->param.cp_list[i].str;

            if (str != NULL) {
                p_work->bmp[i] = GFL_BitmapCreate(p_work->param.w, p_work->param.string_line, 0x20, heapId);
                GFL_BitmapFill(p_work->bmp[i], 0);
                GFL_TextRendererDrawToBitmapEx(p_work->bmp[i], 0, 0, str, font, 0x3da0);
            }
        }
    }
    BattleRecorderList_WriteCore(p_work, p_work->list);

    if (cp_param->list_max < p_work->line_max) {
        p_work->is_slide = FALSE;
        CellActor_SetVisible(p_work->cellActorWork[0], FALSE);
        CellActor_SetVisible(p_work->cellActorWork[1], FALSE);
    } else {
        p_work->is_slide = TRUE;
        BattleRecorderList_UpdateArrow(p_work);
    }

    if (BattleRecorderList_IsMove(p_work)) {
        for (i = 2; i < 4; i++) {
            CellActor_SetAutoAnim(p_work->cellActorWork[i], TRUE);
        }
    }
    return p_work;
}

void BattleRecorderList_Exit(BattleRecorderList *p_work) {
    int i;

    if (p_work->param.ballCursor != NULL) {
        BattleRecorderBallEffect_Start(p_work->param.ballCursor, BATTLE_RECORDER_BALL_EFFECT_NONE, NULL);
    }
    for (i = 0; i < 4; i++) {
        CellActor_Delete(p_work->cellActorWork[i]);
    }
    for (i = 0; i < p_work->param.list_max; i++) {
        if (p_work->bmp[i] != NULL && p_work->param.cp_list[i].str != NULL) {
            GFL_BitmapFree(p_work->bmp[i]);
        }
    }
    BmpWindow_ClearScreen(p_work->bmpWindow);
    BmpWindow_Free(p_work->bmpWindow);
    if (p_work->param.frame < BGSYS_BG_SUB) {
        BattleRecorderResource_UnloadOBJ(p_work->param.res, BATTLE_RECORDER_RESOURCE_OBJ_SCROLL_ARROW_M);
    } else {
        BattleRecorderResource_UnloadOBJ(p_work->param.res, BATTLE_RECORDER_RESOURCE_OBJ_SCROLL_ARROW_S);
    }
    if (p_work->param.pos != NULL) {
        p_work->param.pos->list = p_work->list;
        p_work->param.pos->cursor = p_work->cursor;
    }
    GFL_HeapFree(p_work);
}

void BattleRecorderList_Main(BattleRecorderList *p_work) {
    if (BattleRecorderList_IsMove(p_work)) {
        p_work->slide = BattleRecorderList_GetSlide(p_work);
        if (p_work->slide != 0) {
            if (p_work->move_function(p_work, p_work->slide)) {
                if (!GFL_SoundIsPlaying(0x6fe)) {
                    GFL_SoundSEPlay(0x6fe);
                }
                BattleRecorderList_WriteCore(p_work, p_work->list);
            }
            BattleRecorderList_UpdateArrow(p_work);
        }
    }
    p_work->decide_function(p_work);
}

BOOL BattleRecorderList_IsMove(BattleRecorderList *p_work) {
    return p_work->ismove_function(p_work);
}

u32 BattleRecorderList_GetSelect(const BattleRecorderList *cp_work) {
    return cp_work->select;
}

void BattleRecorderList_SetBmp(BattleRecorderList *p_work, u32 idx, GFLBitmap *bmp) {
    // GFL_ASSERT written out: the game prints the names this code had before, for p_work (p_wk)
    if (!(idx < p_work->param.list_max)) {
        GFL_DebugAssertFail("", 0, "idx < p_wk->param.list_max");
    }
    // GFL_ASSERT written out: the game prints the names this code had before, for p_work (p_wk)
    if (!(p_work->param.cp_list[idx].str == NULL)) {
        GFL_DebugAssertFail("", 0, "p_wk->param.cp_list[idx].str == NULL");
    }
    p_work->bmp[idx] = bmp;
}

GFLBitmap *BattleRecorderList_GetBmp(const BattleRecorderList *cp_work, u32 idx) {
    // GFL_ASSERT written out: the game prints the names this code had before, for cp_work (cp_wk)
    if (!(idx < cp_work->param.list_max)) {
        GFL_DebugAssertFail("", 0, "idx < cp_wk->param.list_max");
    }
    return cp_work->bmp[idx];
}

u32 BattleRecorderList_GetParam(const BattleRecorderList *cp_work, u32 paramID) {
    switch (paramID) {
    case BATTLE_RECORDER_LIST_PARAM_CURSOR:
        return cp_work->cursor;
    case BATTLE_RECORDER_LIST_PARAM_LIST:
        return cp_work->list;
    case BATTLE_RECORDER_LIST_PARAM_SLIDE:
        return cp_work->slide;
    case BATTLE_RECORDER_LIST_PARAM_LISTMAX:
        return cp_work->param.list_max;
    default:
        GFL_ASSERT(0);
        return 0;
    }
}

void BattleRecorderList_Write(BattleRecorderList *p_work) {
    BattleRecorderList_WriteCore(p_work, p_work->list);
}

static void BattleRecorderList_WriteCore(BattleRecorderList *p_work, u16 list) {
    int i;

    GFL_BitmapFill(BmpWindow_GetBitmap(p_work->bmpWindow), 0);
    for (i = list; i < list + p_work->line_max; i++) {
        if (i < p_work->param.list_max && p_work->bmp[i] != NULL) {
            BattleRecorderList_BlitBmp(p_work->bmp[i], BmpWindow_GetBitmap(p_work->bmpWindow), 0, 0, 0,
                                       (i - list) * p_work->param.string_line, p_work->param.w,
                                       p_work->param.string_line);
        }
    }
    BmpWindow_FlushChar(p_work->bmpWindow);
}

// The direction the list is dragged in, a step each time the touch moves 8 pixels
static s32 BattleRecorderList_GetSlide(BattleRecorderList *p_work) {
    s32 ret = 0;

    if (GFL_HIDGetTouchHeldRect(sc_slide_rect) != TOUCH_RECT_NONE) {
        u32 x, y;

        GFL_HIDGetTouchHeldPoint(&x, &y);
        if (!p_work->is_hold) {
            p_work->is_hold = TRUE;
            p_work->hold_y = y;
        } else {
            s32 distance = y - p_work->hold_y;

            if (MATH_ABS(distance) > 8) {
                if (distance < 0) {
                    ret = -1;
                } else {
                    ret = 1;
                }
                p_work->hold_y = y;
            }
        }
    } else if (p_work->is_hold) {
        p_work->is_hold = FALSE;
    }
    return ret;
}

// Copies whole rows of characters from one bitmap to another of the same width
static void BattleRecorderList_BlitBmp(GFLBitmap *src, GFLBitmap *dst, u16 src_x, u16 src_y, u16 dst_x, u16 dst_y,
                                       u16 w, u16 h) {
    u8 *p_src = GFL_BitmapGetPixelData(src);
    u8 *p_dst = GFL_BitmapGetPixelData(dst);

    MIi_CpuCopy32(p_src + (w * src_y + src_x) * 0x20, p_dst + (w * dst_y + dst_x) * 0x20, w * h * 0x20);
}

static BOOL BattleRecorderList_Move_Touch(BattleRecorderList *p_work, s32 dir) {
    if (p_work->list != 0 && dir == -1) {
        p_work->list += dir;
        return TRUE;
    }
    if (p_work->list + p_work->line_max < p_work->param.list_max && dir == 1) {
        p_work->list += dir;
        return TRUE;
    }
    return FALSE;
}

// The cursor moves to the middle row, then the list scrolls under it
static BOOL BattleRecorderList_Move_Cursor(BattleRecorderList *p_work, s32 dir) {
    BOOL ret = FALSE;
    int line = p_work->line_max;
    int center = (line - 1) / 2 + (line - 1) % 2;

    if (dir > 0) {
        if (center == p_work->cursor && p_work->list + line < p_work->param.list_max) {
            p_work->list += dir;
            ret = TRUE;
        } else if (p_work->list + p_work->cursor < p_work->param.list_max - 1) {
            p_work->cursor += dir;
            ret = TRUE;
        }
    } else if (dir < 0) {
        if (center == p_work->cursor && p_work->list != 0) {
            p_work->list += dir;
            ret = TRUE;
        } else if (p_work->cursor != 0) {
            p_work->cursor += dir;
            ret = TRUE;
        }
    }

    if (ret && p_work->param.ballCursor != NULL) {
        BattleRecorderBallEffect_Start(p_work->param.ballCursor, BATTLE_RECORDER_BALL_EFFECT_ROT_SMALL,
                                       &sc_cursor_position[p_work->cursor]);
    }
    return ret;
}

static BOOL BattleRecorderList_IsMove_Touch(BattleRecorderList *p_work) {
    return p_work->param.list_max >= p_work->line_max;
}

static BOOL BattleRecorderList_IsMove_Cursor(BattleRecorderList *p_work) {
    return p_work->param.list_max > 1;
}

static void BattleRecorderList_Decide_Touch(BattleRecorderList *p_work) {
    s32 trg;

    p_work->select = BATTLE_RECORDER_LIST_SELECT_NONE;
    trg = GFL_HIDGetTouchPressedRect(p_work->hittbl);
    if (trg != TOUCH_RECT_NONE) {
        if (p_work->param.ballDecide != NULL) {
            u32 x, y;
            BattleRecorderPoint pos;

            GFL_HIDGetTouchPressedPoint(&x, &y);
            pos.x = x;
            pos.y = y;
            BattleRecorderBallEffect_Start(p_work->param.ballDecide, BATTLE_RECORDER_BALL_EFFECT_SPREAD, &pos);
        }
        GFL_SoundSEPlay(0x703);
        p_work->select = p_work->param.cp_list[trg + p_work->list].param;
    }
}

static void BattleRecorderList_Decide_Cursor(BattleRecorderList *p_work) {
    p_work->select = p_work->param.cp_list[p_work->cursor + p_work->list].param;
}

BattleRecorderMessageWindow *BattleRecorderText_Init(BattleRecorderResource *res, PrintQueue *que, HeapID heapId) {
    BattleRecorderMessageWindow *p_work;

    BattleRecorderResource_LoadBG(res, BATTLE_RECORDER_RESOURCE_BG_TEXT, heapId);
    p_work = BattleRecorderMessageWindow_Init(0, 1, 19, 30, 4, 2, que, heapId);
    p_work->clear_color = 12;
    return p_work;
}

void BattleRecorderText_Exit(BattleRecorderMessageWindow *p_work, BattleRecorderResource *res) {
    BattleRecorderMessageWindow_Exit(p_work);
    BattleRecorderResource_UnloadBG(res, BATTLE_RECORDER_RESOURCE_BG_TEXT);
}

void BattleRecorderText_Print(BattleRecorderMessageWindow *p_work, BattleRecorderResource *res, u32 messageID) {
    Font *font = BattleRecorderResource_GetFont(res);

    BattleRecorderMessageWindow_Print(p_work, BattleRecorderResource_GetMessageData(res), messageID, font, 0x3dac);
}

void BattleRecorderText_PrintBuf(BattleRecorderMessageWindow *p_work, BattleRecorderResource *res,
                                 const StringBuf *str) {
    BattleRecorderMessageWindow_PrintBuf(p_work, str, BattleRecorderResource_GetFont(res), 0x3dac);
}

BOOL BattleRecorderText_Main(BattleRecorderMessageWindow *p_work) {
    return BattleRecorderMessageWindow_Main(p_work);
}

enum {
    BATTLE_RECORDER_PROFILE_WINDOW_NAME = 0,
    BATTLE_RECORDER_PROFILE_WINDOW_BIRTH_MONTH = 1,
    BATTLE_RECORDER_PROFILE_WINDOW_COUNTRY = 3,
    BATTLE_RECORDER_PROFILE_WINDOW_REGION = 4,
    BATTLE_RECORDER_PROFILE_WINDOW_INTRODUCTION = 6,
};

BattleRecorderProfile *BattleRecorderProfile_Init(GdsProfile *cp_profile, BattleRecorderResource *res,
                                                  CellActorUnit *unit, PrintQueue *que, u32 type, HeapID heapId) {
    BattleRecorderProfile *p_work;
    Font *font;
    int i;
    MessageData *msg;
    WordSet *wordSet;

    p_work = GFL_HeapAllocate(heapId, sizeof(BattleRecorderProfile), FALSE, "br_util.c", 1345);
    MI_CpuFill8(p_work, 0, sizeof(BattleRecorderProfile));
    p_work->res = res;
    font = BattleRecorderResource_GetFont(res);
    p_work->easyChat = EasyChatDraw_Create(unit, CELL_ACTOR_VRAM_MAIN, que, font, 7, 1, heapId);
    EasyChatDraw_SetObjMode(p_work->easyChat, 0, TRUE);
    BattleRecorderResource_LoadBG(p_work->res, BATTLE_RECORDER_RESOURCE_BG_PROFILE, heapId);
    msg = BattleRecorderResource_GetMessageData(res);
    wordSet = BattleRecorderResource_GetWordSet(res);

    for (i = 0; i < BATTLE_RECORDER_PROFILE_MSGWIN_MAX; i++) {
        const BattleRecorderProfileMessageWindowData *cp_data = &sc_profile_msgwin[i];
        BOOL isPrint;
        StringBuf *str;
        StringBuf *src;

        p_work->msgwin[i] =
            BattleRecorderMessageWindow_Init(1, cp_data->x, cp_data->y, cp_data->w, cp_data->h, 14, que, heapId);
        BattleRecorderMessageWindow_SetPosition(p_work->msgwin[i], 0, 1, BATTLE_RECORDER_MSGWIN_POSITION_ABSOLUTE);
        isPrint = TRUE;

        switch (i) {
        case BATTLE_RECORDER_PROFILE_WINDOW_NAME: {
            StringBuf *name;

            str = GFL_StringBufCreate(128, heapId);
            name = GdsProfile_CreateNameStringBuf(cp_profile, heapId);
            src = GFL_MessageDataLoadStringBufferNew(msg, cp_data->messageID);
            GFL_WordSetSetStringBuffer(wordSet, 0, name, GdsProfile_GetSex(cp_profile), TRUE, 2);
            GFL_WordSetFormatStringBuffer(wordSet, str, src);
            GFL_StringBufFree(name);
            GFL_StringBufFree(src);
            break;
        }
        case BATTLE_RECORDER_PROFILE_WINDOW_BIRTH_MONTH: {
            u32 month = GdsProfile_GetBirthMonth(cp_profile);

            str = GFL_StringBufCreate(128, heapId);
            src = GFL_MessageDataLoadStringBufferNew(msg, cp_data->messageID);
            loadMonthToStringBuffer(wordSet, 0, month);
            GFL_WordSetFormatStringBuffer(wordSet, str, src);
            GFL_StringBufFree(src);
            break;
        }
        case BATTLE_RECORDER_PROFILE_WINDOW_COUNTRY: {
            u32 country = GdsProfile_GetCountry(cp_profile);

            str = GFL_StringBufCreate(128, heapId);
            src = GFL_MessageDataLoadStringBufferNew(msg, cp_data->messageID);
            loadCountryToStringBuffer(wordSet, 0, country);
            GFL_WordSetFormatStringBuffer(wordSet, str, src);
            GFL_StringBufFree(src);
            BattleRecorderMessageWindow_SetPosition(p_work->msgwin[i], 8, 1, BATTLE_RECORDER_MSGWIN_POSITION_ABSOLUTE);
            break;
        }
        case BATTLE_RECORDER_PROFILE_WINDOW_REGION: {
            u32 country = GdsProfile_GetCountry(cp_profile);
            u32 area = GdsProfile_GetRegion(cp_profile);

            str = GFL_StringBufCreate(128, heapId);
            src = GFL_MessageDataLoadStringBufferNew(msg, cp_data->messageID);
            loadCountryAreaToStringBuffer(wordSet, 0, country, area);
            GFL_WordSetFormatStringBuffer(wordSet, str, src);
            GFL_StringBufFree(src);
            BattleRecorderMessageWindow_SetPosition(p_work->msgwin[i], 8, 1, BATTLE_RECORDER_MSGWIN_POSITION_ABSOLUTE);
            break;
        }
        case BATTLE_RECORDER_PROFILE_WINDOW_INTRODUCTION: {
            EasyChatData easyChat;

            src = GdsProfile_GetIntroduction(cp_profile, &easyChat, heapId);
            if (src != NULL) {
                str = GFL_StringBufClone(src, heapId);
                GFL_StringBufFree(src);
                BattleRecorderMessageWindow_SetPosition(p_work->msgwin[i], 8, 1,
                                                        BATTLE_RECORDER_MSGWIN_POSITION_ABSOLUTE);
            } else {
                EasyChatDrawPosition pos = { 8, 0 };

                EasyChatDraw_SetBackColor(p_work->easyChat, 0);
                EasyChatDraw_SetColor(p_work->easyChat, 0x3da0);
                EasyChatDraw_PrintEx(p_work->easyChat, p_work->msgwin[i]->bmpWindow, &easyChat, 0, &pos);
                isPrint = FALSE;
            }
            break;
        }
        default:
            str = GFL_MessageDataLoadStringBufferNew(msg, cp_data->messageID);
            break;
        }

        if (isPrint) {
            BattleRecorderMessageWindow_PrintBuf(p_work->msgwin[i], str, font, 0x3da0);
            GFL_StringBufFree(str);
        }
    }

    {
        BOOL egg = GdsProfile_IsEgg(cp_profile);
        int species = GdsProfile_GetSpecies(cp_profile);
        int form = GdsProfile_GetForm(cp_profile);
        int gender = GdsProfile_GetGender(cp_profile);

        if (species != 0) {
            ArcTool *handle = GFL_ArcSystemCreateFileHandle(7, HEAPID_TAIL(heapId));
            CellActorSetup setup;

            p_work->pokemonIconPlt = CellActorSystem_LoadPlttEx(handle, PokemonIcon_GetPaletteFile(),
                                                                CELL_ACTOR_VRAM_MAIN, 0x80, HEAPID_TAIL(heapId));
            p_work->pokemonIconCel = CellActorSystem_LoadCellAnims(handle, PokemonIcon_GetCellFile_Main(),
                                                                   getOBJTileMapping_MainEng(), HEAPID_TAIL(heapId));
            p_work->pokemonIconCharacter =
                CellActorSystem_LoadChars(handle, PokemonParty_GetIconIndex(species, form, gender, egg), FALSE,
                                          CELL_ACTOR_VRAM_MAIN, HEAPID_TAIL(heapId));
            GFL_ArcToolFree(handle);

            MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
            setup.x = 75;
            setup.y = 64;
            setup.sequence = 1;
            p_work->pokemonIcon = CellActor_Create(unit, p_work->pokemonIconCharacter, p_work->pokemonIconPlt,
                                                   p_work->pokemonIconCel, &setup, CELL_ACTOR_SURFACE_MAIN, heapId);
            CellActor_SetPalette(p_work->pokemonIcon, PokemonIcon_GetPalette(species, form, gender, egg), 0);
            CellActor_SetObjMode(p_work->pokemonIcon, TRUE);
        }
    }

    switch (type) {
    case BATTLE_RECORDER_PROFILE_TYPE_TRAINER: {
        u32 cel, character, plt, anm;
        ArcTool *handle;

        if (GdsProfile_GetSex(cp_profile) == GENDER_MALE) {
            character = 20;
            plt = 4;
            cel = 18;
            anm = 19;
        } else {
            character = 23;
            plt = 6;
            cel = 21;
            anm = 22;
        }
        handle = GFL_ArcSystemCreateFileHandle(ARCID_WIFI_2DCHAR, HEAPID_TAIL(heapId));
        p_work->trainerPlt = CellActorSystem_LoadPlttRange(handle, plt, CELL_ACTOR_VRAM_MAIN, 0x1a0, 0, 1, heapId);
        p_work->trainerCel = CellActorSystem_LoadCellAnims(handle, cel, anm, heapId);
        p_work->trainerCharacter = CellActorSystem_LoadChars(handle, character, FALSE, CELL_ACTOR_VRAM_MAIN, heapId);
        GFL_ArcToolFree(handle);
        break;
    }
    case BATTLE_RECORDER_PROFILE_TYPE_UNION: {
        u32 view = GdsProfile_GetUnionView(cp_profile);
        ArcTool *handle = GFL_ArcSystemCreateFileHandle(ARCID_WIFI_UNIONCHAR, HEAPID_TAIL(heapId));

        p_work->trainerPlt =
            CellActorSystem_LoadPlttRange(handle, 0, CELL_ACTOR_VRAM_MAIN, 0x1a0, sc_union_plt[view], 1, heapId);
        p_work->trainerCel = CellActorSystem_LoadCellAnims(handle, 65, 66, heapId);
        p_work->trainerCharacter = CellActorSystem_LoadChars(handle, view + 49, FALSE, CELL_ACTOR_VRAM_MAIN, heapId);
        GFL_ArcToolFree(handle);
        break;
    }
    }

    {
        CellActorSetup setup;

        MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
        setup.x = 48;
        setup.y = 64;
        p_work->trainer = CellActor_Create(unit, p_work->trainerCharacter, p_work->trainerPlt, p_work->trainerCel,
                                           &setup, CELL_ACTOR_SURFACE_MAIN, heapId);
        CellActor_SetPalette(p_work->trainer, 0, 1);
        CellActor_SetObjMode(p_work->trainer, TRUE);
    }
    return p_work;
}

void BattleRecorderProfile_Exit(BattleRecorderProfile *p_work) {
    int i;

    if (p_work->trainer != NULL) {
        CellActor_Delete(p_work->trainer);
        CellActorSystem_FreePltt(p_work->trainerPlt);
        CellActorSystem_FreeChars(p_work->trainerCharacter);
        CellActorSystem_FreeCellAnims(p_work->trainerCel);
    }
    if (p_work->pokemonIcon != NULL) {
        CellActor_Delete(p_work->pokemonIcon);
        CellActorSystem_FreePltt(p_work->pokemonIconPlt);
        CellActorSystem_FreeChars(p_work->pokemonIconCharacter);
        CellActorSystem_FreeCellAnims(p_work->pokemonIconCel);
    }
    for (i = 0; i < BATTLE_RECORDER_PROFILE_MSGWIN_MAX; i++) {
        if (p_work->msgwin[i] != NULL) {
            BattleRecorderMessageWindow_Exit(p_work->msgwin[i]);
            p_work->msgwin[i] = NULL;
        }
    }
    EasyChatDraw_Delete(p_work->easyChat);
    BattleRecorderResource_UnloadBG(p_work->res, BATTLE_RECORDER_RESOURCE_BG_PROFILE);
    GFL_HeapFree(p_work);
    GFL_BGSystemLoadScript(1);
}

BOOL BattleRecorderProfile_Main(BattleRecorderProfile *p_work) {
    BOOL isEnd = TRUE;
    int i;

    for (i = 0; i < BATTLE_RECORDER_PROFILE_MSGWIN_MAX; i++) {
        if (p_work->msgwin[i] != NULL) {
            isEnd &= BattleRecorderMessageWindow_Main(p_work->msgwin[i]);
        }
    }
    EasyChatDraw_Main(p_work->easyChat);
    return isEnd;
}

BattleRecorderSequence *BattleRecorderSequence_Init(void *p_work_adrs, BattleRecorderSequenceFunction sequence_function,
                                                    HeapID heapId) {
    BattleRecorderSequence *p_work = GFL_HeapAllocate(heapId, sizeof(BattleRecorderSequence), FALSE, "br_util.c", 1698);

    MI_CpuFill8(p_work, 0, sizeof(BattleRecorderSequence));
    p_work->p_work_adrs = p_work_adrs;
    BattleRecorderSequence_SetNext(p_work, sequence_function);
    return p_work;
}

void BattleRecorderSequence_Exit(BattleRecorderSequence *p_work) {
    GFL_HeapFree(p_work);
}

void BattleRecorderSequence_Main(BattleRecorderSequence *p_work) {
    if (p_work->sequence_function != NULL) {
        p_work->sequence_function(p_work, &p_work->seq, p_work->p_work_adrs);
    }
}

BOOL BattleRecorderSequence_IsEnd(const BattleRecorderSequence *cp_work) {
    return cp_work->sequence_function == NULL;
}

void BattleRecorderSequence_SetNext(BattleRecorderSequence *p_work, BattleRecorderSequenceFunction sequence_function) {
    p_work->sequence_function = sequence_function;
    p_work->seq = 0;
}

void BattleRecorderSequence_End(BattleRecorderSequence *p_work) {
    BattleRecorderSequence_SetNext(p_work, NULL);
}

BOOL BattleRecorderSequence_IsComp(const BattleRecorderSequence *cp_work,
                                   BattleRecorderSequenceFunction sequence_function) {
    return cp_work->sequence_function == sequence_function;
}

BattleRecorderBallEffect *BattleRecorderBallEffect_Init(CellActorUnit *unit, BattleRecorderResource *res, u32 display,
                                                        HeapID heapId) {
    BattleRecorderBallEffect *p_work =
        GFL_HeapAllocate(heapId, sizeof(BattleRecorderBallEffect), FALSE, "br_util.c", 1994);
    int i;

    MI_CpuFill8(p_work, 0, sizeof(BattleRecorderBallEffect));
    p_work->res = res;
    p_work->display = display;
    p_work->seq = BattleRecorderSequence_Init(p_work, BattleRecorderBallEffect_Sequence_Wait, heapId);
    BattleRecorderResource_LoadOBJ(p_work->res, display + BATTLE_RECORDER_RESOURCE_OBJ_BALL_M, heapId);
    {
        CellActorSetup setup;
        BattleRecorderResourceObjData obj;
        BOOL ret;

        MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
        ret = BattleRecorderResource_GetObjData(p_work->res, display + BATTLE_RECORDER_RESOURCE_OBJ_BALL_M, &obj);
        GFL_ASSERT(ret);
        for (i = 0; i < BATTLE_RECORDER_BALL_NUMBER; i++) {
            p_work->cellActorWork[i] =
                CellActor_Create(unit, obj.character, obj.plt, obj.cell, &setup, display, heapId);
            CellActor_SetVisible(p_work->cellActorWork[i], FALSE);
            CellActor_SetObjMode(p_work->cellActorWork[i], TRUE);
        }
    }
    return p_work;
}

void BattleRecorderBallEffect_Exit(BattleRecorderBallEffect *p_work) {
    int i;

    for (i = 0; i < BATTLE_RECORDER_BALL_NUMBER; i++) {
        CellActor_Delete(p_work->cellActorWork[i]);
    }
    BattleRecorderResource_UnloadOBJ(p_work->res, p_work->display + BATTLE_RECORDER_RESOURCE_OBJ_BALL_M);
    BattleRecorderSequence_Exit(p_work->seq);
    GFL_HeapFree(p_work);
}

void BattleRecorderBallEffect_Main(BattleRecorderBallEffect *p_work) {
    BattleRecorderSequence_Main(p_work->seq);
}

void BattleRecorderBallEffect_Start(BattleRecorderBallEffect *p_work, u32 type, const BattleRecorderPoint *pos) {
    if (pos != NULL) {
        p_work->pos = *pos;
        p_work->p_follow = pos;
    }
    p_work->is_end = FALSE;
    if (type == BATTLE_RECORDER_BALL_EFFECT_NONE &&
        BattleRecorderSequence_IsComp(p_work->seq, BattleRecorderBallEffect_Sequence_Rot)) {
        GFL_SoundSEPlay(0x701);
    }
    switch (type) {
    case BATTLE_RECORDER_BALL_EFFECT_NONE:
        BattleRecorderSequence_SetNext(p_work->seq, BattleRecorderBallEffect_Sequence_Wait);
        break;
    case BATTLE_RECORDER_BALL_EFFECT_SPREAD:
        BattleRecorderSequence_SetNext(p_work->seq, BattleRecorderBallEffect_Sequence_Spread);
        break;
    case BATTLE_RECORDER_BALL_EFFECT_LINE:
        BattleRecorderSequence_SetNext(p_work->seq, BattleRecorderBallEffect_Sequence_Line);
        break;
    case BATTLE_RECORDER_BALL_EFFECT_LINE_ROT:
        BattleRecorderSequence_SetNext(p_work->seq, BattleRecorderBallEffect_Sequence_LineRot);
        break;
    case BATTLE_RECORDER_BALL_EFFECT_ROT:
        BattleRecorderSequence_SetNext(p_work->seq, BattleRecorderBallEffect_Sequence_Rot);
        break;
    case BATTLE_RECORDER_BALL_EFFECT_ROT_SMALL:
        BattleRecorderSequence_SetNext(p_work->seq, BattleRecorderBallEffect_Sequence_RotSmall);
        break;
    case BATTLE_RECORDER_BALL_EFFECT_STOP:
        BattleRecorderSequence_SetNext(p_work->seq, BattleRecorderBallEffect_Sequence_Stop);
        break;
    case BATTLE_RECORDER_BALL_EFFECT_TOUCH:
        BattleRecorderSequence_SetNext(p_work->seq, BattleRecorderBallEffect_Sequence_Touch);
        break;
    case BATTLE_RECORDER_BALL_EFFECT_RING:
        BattleRecorderSequence_SetNext(p_work->seq, BattleRecorderBallEffect_Sequence_Ring);
        break;
    }
}

BOOL BattleRecorderBallEffect_IsEnd(const BattleRecorderBallEffect *cp_work) {
    return cp_work->is_end;
}

void BattleRecorderBallEffect_SetAnimSequence(BattleRecorderBallEffect *p_work, u32 seq) {
    int i;

    for (i = 0; i < BATTLE_RECORDER_BALL_NUMBER; i++) {
        CellActor_SetSequence(p_work->cellActorWork[i], seq);
    }
}

enum {
    BATTLE_RECORDER_BALL_WAIT_STEP_HIDE = 0,
    BATTLE_RECORDER_BALL_WAIT_STEP_IDLE = 1,
};

static void BattleRecorderBallEffect_Sequence_Wait(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                   void *p_work_adrs) {
    BattleRecorderBallEffect *p_work = p_work_adrs;
    int i;

    switch (*p_sequence) {
    case BATTLE_RECORDER_BALL_WAIT_STEP_HIDE:
        for (i = 0; i < BATTLE_RECORDER_BALL_NUMBER; i++) {
            CellActor_SetVisible(p_work->cellActorWork[i], FALSE);
        }
        p_work->is_end = TRUE;
        *p_sequence = BATTLE_RECORDER_BALL_WAIT_STEP_IDLE;
        break;
    case BATTLE_RECORDER_BALL_WAIT_STEP_IDLE:
        break;
    }
}

enum {
    BATTLE_RECORDER_BALL_SPREAD_STEP_SETUP = 0,
    BATTLE_RECORDER_BALL_SPREAD_STEP_SPREAD = 1,
    BATTLE_RECORDER_BALL_SPREAD_STEP_HIDE = 2,
};

static void BattleRecorderBallEffect_Sequence_Spread(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                     void *p_work_adrs) {
    BattleRecorderBallEffect *p_work = p_work_adrs;
    int i;

    switch (*p_sequence) {
    case BATTLE_RECORDER_BALL_SPREAD_STEP_SETUP:
        p_work->cnt = 0;
        for (i = 0; i < 6; i++) {
            BattleRecorderBallCircle_Init(&p_work->move[i].circle, &p_work->pos, 8, 20, 0xffff * i / 6,
                                          0xffff * i / 6 + 0x3333, 15);
            CellActor_SetVisible(p_work->cellActorWork[i], TRUE);
        }
        *p_sequence = BATTLE_RECORDER_BALL_SPREAD_STEP_SPREAD;
        // fallthrough
    case BATTLE_RECORDER_BALL_SPREAD_STEP_SPREAD:
        for (i = 0; i < 6; i++) {
            BattleRecorderPoint now;
            CellActorPosition pos;

            BattleRecorderBallCircle_Main(&p_work->move[i].circle, &now, p_work->cnt);
            pos.x = now.x;
            pos.y = now.y;
            CellActor_SetSurfacePosition(p_work->cellActorWork[i], &pos, p_work->display);
        }
        if (p_work->cnt++ > 15) {
            *p_sequence = BATTLE_RECORDER_BALL_SPREAD_STEP_HIDE;
        }
        break;
    case BATTLE_RECORDER_BALL_SPREAD_STEP_HIDE:
        BattleRecorderSequence_SetNext(p_work->seq, BattleRecorderBallEffect_Sequence_Wait);
        break;
    }
}

enum {
    BATTLE_RECORDER_BALL_LINE_STEP_SETUP = 0,
    BATTLE_RECORDER_BALL_LINE_STEP_FOLLOW_LINE = 1,
    BATTLE_RECORDER_BALL_LINE_STEP_HIDE = 2,
};

static void BattleRecorderBallEffect_Sequence_Line(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                   void *p_work_adrs) {
    BattleRecorderBallEffect *p_work = p_work_adrs;
    int i;
    CellActorPosition pos;
    BOOL isEnd;

    switch (*p_sequence) {
    case BATTLE_RECORDER_BALL_LINE_STEP_SETUP:
        p_work->cnt = 0;
        for (i = 0; i < BATTLE_RECORDER_BALL_NUMBER; i++) {
            p_work->ball[i] = sc_ball_position_top;
            CellActor_SetVisible(p_work->cellActorWork[i], TRUE);
        }
        BattleRecorderBallLine_Init(&p_work->move[0].line, &p_work->ball[0], &sc_ball_position_below, 0, 50);
        for (i = 1; i < BATTLE_RECORDER_BALL_NUMBER; i++) {
            BattleRecorderBallFollow_Init(&p_work->move[i].follow, &p_work->ball[i - 1], &p_work->ball[i],
                                          FX32_CONST(4) - 0x666 * i / 2);
        }
        *p_sequence = BATTLE_RECORDER_BALL_LINE_STEP_FOLLOW_LINE;
        // fallthrough
    case BATTLE_RECORDER_BALL_LINE_STEP_FOLLOW_LINE:
        isEnd = TRUE;
        p_work->is_end = BattleRecorderBallLine_Main(&p_work->move[0].line, &p_work->ball[0], p_work->cnt);
        isEnd &= p_work->is_end;
        for (i = 1; i < BATTLE_RECORDER_BALL_NUMBER; i++) {
            isEnd &= BattleRecorderBallFollow_Main(&p_work->move[i].follow, &p_work->ball[i]);
        }
        for (i = 0; i < BATTLE_RECORDER_BALL_NUMBER; i++) {
            pos.x = p_work->ball[i].x;
            pos.y = p_work->ball[i].y;
            CellActor_SetSurfacePosition(p_work->cellActorWork[i], &pos, p_work->display);
        }
        p_work->cnt++;
        if (isEnd) {
            *p_sequence = BATTLE_RECORDER_BALL_LINE_STEP_HIDE;
        }
        break;
    case BATTLE_RECORDER_BALL_LINE_STEP_HIDE:
        BattleRecorderSequence_SetNext(p_work->seq, BattleRecorderBallEffect_Sequence_Wait);
        break;
    }
}

enum {
    BATTLE_RECORDER_BALL_LINE_ROT_STEP_SETUP_LINE = 0,
    BATTLE_RECORDER_BALL_LINE_ROT_STEP_MOVE_LINE = 1,
    BATTLE_RECORDER_BALL_LINE_ROT_STEP_SETUP_ROTATION = 2,
    BATTLE_RECORDER_BALL_LINE_ROT_STEP_ROTATE_AND_FOLLOW = 3,
};

static void BattleRecorderBallEffect_Sequence_LineRot(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                      void *p_work_adrs) {
    BattleRecorderBallEffect *p_work = p_work_adrs;
    int i;

    switch (*p_sequence) {
    case BATTLE_RECORDER_BALL_LINE_ROT_STEP_SETUP_LINE:
        p_work->cnt = 0;
        for (i = 0; i < 6; i++) {
            p_work->ball[i] = sc_ball_position_above;
            CellActor_SetVisible(p_work->cellActorWork[i], TRUE);
        }
        BattleRecorderBallLine_Init(&p_work->move[0].line, &p_work->ball[0], &sc_ball_position_center, 0, 36);
        for (i = 1; i < 6; i++) {
            BattleRecorderBallFollow_Init(&p_work->move[i].follow, &p_work->ball[i - 1], &p_work->ball[i],
                                          FX32_CONST(3.5) - 0xb33 * i / 2);
        }
        *p_sequence = BATTLE_RECORDER_BALL_LINE_ROT_STEP_MOVE_LINE;
        // fallthrough
    case BATTLE_RECORDER_BALL_LINE_ROT_STEP_MOVE_LINE:
        p_work->is_move_end[0] = BattleRecorderBallLine_Main(&p_work->move[0].line, &p_work->ball[0], p_work->cnt);
        for (i = 1; i < 6; i++) {
            p_work->is_move_end[i] = BattleRecorderBallFollow_Main(&p_work->move[i].follow, &p_work->ball[i]);
        }
        for (i = 0; i < 6; i++) {
            CellActorPosition pos;

            pos.x = p_work->ball[i].x;
            pos.y = p_work->ball[i].y;
            CellActor_SetSurfacePosition(p_work->cellActorWork[i], &pos, p_work->display);
        }
        p_work->cnt++;
        if (p_work->is_move_end[0]) {
            CellActor_SetVisible(p_work->cellActorWork[0], FALSE);
            *p_sequence = BATTLE_RECORDER_BALL_LINE_ROT_STEP_SETUP_ROTATION;
        }
        break;
    case BATTLE_RECORDER_BALL_LINE_ROT_STEP_SETUP_ROTATION:
        p_work->cnt = 0;
        for (i = 6; i < BATTLE_RECORDER_BALL_NUMBER; i++) {
            BattleRecorderBallRot_Init(&p_work->move[i].rot, &sc_ball_position_center, 15, 0xffff * (i - 6) / 6, 90);
            CellActor_SetVisible(p_work->cellActorWork[i], TRUE);
        }
        *p_sequence = BATTLE_RECORDER_BALL_LINE_ROT_STEP_ROTATE_AND_FOLLOW;
        // fallthrough
    case BATTLE_RECORDER_BALL_LINE_ROT_STEP_ROTATE_AND_FOLLOW:
        for (i = 6; i < BATTLE_RECORDER_BALL_NUMBER; i++) {
            BattleRecorderBallRot_Main(&p_work->move[i].rot, &p_work->ball[i], p_work->cnt);
        }
        for (i = 1; i < 6; i++) {
            p_work->is_move_end[i] = BattleRecorderBallFollow_Main(&p_work->move[i].follow, &p_work->ball[i]);
            if (p_work->is_move_end[i]) {
                CellActor_SetVisible(p_work->cellActorWork[i], FALSE);
            }
        }
        for (i = 0; i < BATTLE_RECORDER_BALL_NUMBER; i++) {
            CellActorPosition pos;

            pos.x = p_work->ball[i].x;
            pos.y = p_work->ball[i].y;
            CellActor_SetSurfacePosition(p_work->cellActorWork[i], &pos, p_work->display);
        }
        p_work->is_end = TRUE;
        p_work->cnt++;
        break;
    }
}

enum {
    BATTLE_RECORDER_BALL_ROT_STEP_SETUP = 0,
    BATTLE_RECORDER_BALL_ROT_STEP_ROTATE = 1,
};

static void BattleRecorderBallEffect_Sequence_Rot(BattleRecorderSequence *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    BattleRecorderBallEffect *p_work = p_work_adrs;
    int i;

    switch (*p_sequence) {
    case BATTLE_RECORDER_BALL_ROT_STEP_SETUP:
        p_work->cnt = 0;
        for (i = 0; i < 6; i++) {
            BattleRecorderBallRot_Init(&p_work->move[i].rot, &p_work->pos, 15, 0xffff * i / 6, 90);
            CellActor_SetVisible(p_work->cellActorWork[i], TRUE);
        }
        GFL_SoundSEPlay(0x705);
        *p_sequence = BATTLE_RECORDER_BALL_ROT_STEP_ROTATE;
        // fallthrough
    case BATTLE_RECORDER_BALL_ROT_STEP_ROTATE:
        for (i = 0; i < 6; i++) {
            BattleRecorderPoint now;
            CellActorPosition pos;

            BattleRecorderBallRot_Main(&p_work->move[i].rot, &now, p_work->cnt);
            pos.x = now.x;
            pos.y = now.y;
            CellActor_SetSurfacePosition(p_work->cellActorWork[i], &pos, p_work->display);
        }
        p_work->cnt++;
        break;
    }
}

enum {
    BATTLE_RECORDER_BALL_ROT_SMALL_STEP_SETUP = 0,
    BATTLE_RECORDER_BALL_ROT_SMALL_STEP_ROTATE = 1,
};

static void BattleRecorderBallEffect_Sequence_RotSmall(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                       void *p_work_adrs) {
    BattleRecorderBallEffect *p_work = p_work_adrs;
    int i;

    switch (*p_sequence) {
    case BATTLE_RECORDER_BALL_ROT_SMALL_STEP_SETUP:
        p_work->cnt = 0;
        for (i = 0; i < 6; i++) {
            BattleRecorderBallRot_Init(&p_work->move[i].rot, &p_work->pos, 10, 0xffff * i / 6, 90);
            CellActor_SetVisible(p_work->cellActorWork[i], TRUE);
        }
        *p_sequence = BATTLE_RECORDER_BALL_ROT_SMALL_STEP_ROTATE;
        // fallthrough
    case BATTLE_RECORDER_BALL_ROT_SMALL_STEP_ROTATE:
        for (i = 0; i < 6; i++) {
            BattleRecorderPoint now;
            CellActorPosition pos;

            BattleRecorderBallRot_Main(&p_work->move[i].rot, &now, p_work->cnt);
            pos.x = now.x;
            pos.y = now.y;
            CellActor_SetSurfacePosition(p_work->cellActorWork[i], &pos, p_work->display);
        }
        p_work->cnt++;
        break;
    }
}

static void BattleRecorderBallEffect_Sequence_Stop(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                   void *p_work_adrs) {
}

enum {
    BATTLE_RECORDER_BALL_TOUCH_STEP_SETUP_SPREAD = 0,
    BATTLE_RECORDER_BALL_TOUCH_STEP_SPREAD = 1,
    BATTLE_RECORDER_BALL_TOUCH_STEP_WAIT_FRAME = 2,
    BATTLE_RECORDER_BALL_TOUCH_STEP_SETUP_FOLLOW = 3,
    BATTLE_RECORDER_BALL_TOUCH_STEP_FOLLOW = 4,
    BATTLE_RECORDER_BALL_TOUCH_STEP_HIDE = 5,
};

static void BattleRecorderBallEffect_Sequence_Touch(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                    void *p_work_adrs) {
    BattleRecorderBallEffect *p_work = p_work_adrs;
    int i;

    switch (*p_sequence) {
    case BATTLE_RECORDER_BALL_TOUCH_STEP_SETUP_SPREAD:
        p_work->cnt = 0;
        for (i = 0; i < 6; i++) {
            BattleRecorderBallCircle_Init(&p_work->move[i].circle, &p_work->pos, 8, 20, 0xffff * i / 6,
                                          0xffff * i / 6 + 0x3333, 16);
            CellActor_SetVisible(p_work->cellActorWork[i], TRUE);
        }
        *p_sequence = BATTLE_RECORDER_BALL_TOUCH_STEP_SPREAD;
        // fallthrough
    case BATTLE_RECORDER_BALL_TOUCH_STEP_SPREAD:
        for (i = 0; i < 6; i++) {
            CellActorPosition pos;

            BattleRecorderBallCircle_Main(&p_work->move[i].circle, &p_work->ball[i], p_work->cnt);
            pos.x = p_work->ball[i].x;
            pos.y = p_work->ball[i].y;
            CellActor_SetSurfacePosition(p_work->cellActorWork[i], &pos, p_work->display);
        }
        if (p_work->cnt++ > 16) {
            *p_sequence = BATTLE_RECORDER_BALL_TOUCH_STEP_WAIT_FRAME;
        }
        break;
    case BATTLE_RECORDER_BALL_TOUCH_STEP_WAIT_FRAME:
        *p_sequence = BATTLE_RECORDER_BALL_TOUCH_STEP_SETUP_FOLLOW;
        break;
    case BATTLE_RECORDER_BALL_TOUCH_STEP_SETUP_FOLLOW:
        for (i = 0; i < 6; i++) {
            BattleRecorderBallFollow_Init(&p_work->move[i].follow, p_work->p_follow, &p_work->ball[i],
                                          FX32_CONST(4) - 0x99a * i / 2);
        }
        *p_sequence = BATTLE_RECORDER_BALL_TOUCH_STEP_FOLLOW;
        // fallthrough
    case BATTLE_RECORDER_BALL_TOUCH_STEP_FOLLOW: {
        BOOL isEnd = TRUE;

        for (i = 0; i < 6; i++) {
            CellActorPosition pos;

            isEnd &= BattleRecorderBallFollow_Main(&p_work->move[i].follow, &p_work->ball[i]);
            pos.x = p_work->ball[i].x;
            pos.y = p_work->ball[i].y;
            CellActor_SetSurfacePosition(p_work->cellActorWork[i], &pos, p_work->display);
        }
        if (isEnd) {
            *p_sequence = BATTLE_RECORDER_BALL_TOUCH_STEP_HIDE;
        }
        break;
    }
    case BATTLE_RECORDER_BALL_TOUCH_STEP_HIDE:
        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderBallEffect_Sequence_Wait);
        break;
    }
}

enum {
    BATTLE_RECORDER_BALL_RING_STEP_SETUP = 0,
    BATTLE_RECORDER_BALL_RING_STEP_CONTRACT = 1,
    BATTLE_RECORDER_BALL_RING_STEP_HIDE = 2,
};

static void BattleRecorderBallEffect_Sequence_Ring(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                   void *p_work_adrs) {
    BattleRecorderBallEffect *p_work = p_work_adrs;
    int i;

    switch (*p_sequence) {
    case BATTLE_RECORDER_BALL_RING_STEP_SETUP:
        BattleRecorderBallEffect_SetAnimSequence(p_work, 0);
        for (i = 6; i < BATTLE_RECORDER_BALL_NUMBER; i++) {
            // BUG: BattleRecorderBallRot_Main turns by 0xffff * cnt / sync_max, so the ring starts from each ball's
            // first angle instead of where it had turned to, and the balls jump
#ifdef BUGFIX
            u16 rot = p_work->move[i].rot.rot + 0xffff * p_work->cnt / p_work->move[i].rot.sync_max;
#else
            u16 rot = p_work->move[i].rot.rot + p_work->cnt / p_work->move[i].rot.sync_max;
#endif

            BattleRecorderBallCircle_Init(&p_work->move[i].circle, &sc_ball_position_center, 15, 1, rot, rot + 0xf000,
                                          30);
            CellActor_SetObjMode(p_work->cellActorWork[i], FALSE);
        }
        p_work->cnt = 0;
        *p_sequence = BATTLE_RECORDER_BALL_RING_STEP_CONTRACT;
        // fallthrough
    case BATTLE_RECORDER_BALL_RING_STEP_CONTRACT:
        for (i = 6; i < BATTLE_RECORDER_BALL_NUMBER; i++) {
            BattleRecorderPoint now;
            CellActorPosition pos;

            BattleRecorderBallCircle_Main(&p_work->move[i].circle, &now, p_work->cnt);
            pos.x = now.x;
            pos.y = now.y;
            CellActor_SetSurfacePosition(p_work->cellActorWork[i], &pos, p_work->display);
        }
        if (p_work->cnt++ > 60) {
            *p_sequence = BATTLE_RECORDER_BALL_RING_STEP_HIDE;
        }
        break;
    case BATTLE_RECORDER_BALL_RING_STEP_HIDE:
        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderBallEffect_Sequence_Wait);
        break;
    }
}

static void BattleRecorderBallCircle_Init(BattleRecorderBallCircle *p_work, const BattleRecorderPoint *cp_center,
                                          u16 r_start, u16 r_end, u16 rot_start, u16 rot_end, s32 sync_max) {
    MI_CpuFill8(p_work, 0, sizeof(BattleRecorderBallCircle));
    p_work->r_start = r_start;
    p_work->r_end = r_end;
    p_work->rot_start = rot_start;
    p_work->rot_end = rot_end;
    p_work->sync_max = sync_max;
    p_work->center = *cp_center;
    BattleRecorderBallCircle_Main(p_work, &p_work->now, 0);
}

static BOOL BattleRecorderBallCircle_Main(BattleRecorderBallCircle *p_work, BattleRecorderPoint *p_now, int sync) {
    u16 rot_distance = p_work->rot_end - p_work->rot_start;
    s16 r_distance = p_work->r_end - (s16)p_work->r_start;
    s8 dir = r_distance / MATH_ABS(r_distance);
    u16 rot = p_work->rot_start + rot_distance * sync / p_work->sync_max;
    s32 r = p_work->r_start + dir * (MATH_ABS(r_distance) * sync / p_work->sync_max);

    if (r < 0) {
        r = 0;
    }
    p_work->now.x = (FX_CosIdx(rot) * r) >> FX32_SHIFT;
    p_work->now.y = (FX_SinIdx(rot) * r) >> FX32_SHIFT;
    p_work->now.x += p_work->center.x;
    p_work->now.y += p_work->center.y;
    if (p_now != NULL) {
        *p_now = p_work->now;
    }
    return sync == p_work->sync_max;
}

static void BattleRecorderBallRot_Init(BattleRecorderBallRot *p_work, const BattleRecorderPoint *cp_center, u16 r,
                                       u16 rot, s32 sync_max) {
    MI_CpuFill8(p_work, 0, sizeof(BattleRecorderBallRot));
    p_work->center = *cp_center;
    p_work->sync_max = sync_max;
    p_work->r = r;
    p_work->rot = rot;
    BattleRecorderBallRot_Main(p_work, NULL, 0);
}

static BOOL BattleRecorderBallRot_Main(BattleRecorderBallRot *p_work, BattleRecorderPoint *p_now, s32 sync) {
    u16 rot = p_work->rot + 0xffff * sync / p_work->sync_max;

    p_work->now.x = (FX_CosIdx(rot) * p_work->r) >> FX32_SHIFT;
    p_work->now.y = (FX_SinIdx(rot) * p_work->r) >> FX32_SHIFT;
    p_work->now.x += p_work->center.x;
    p_work->now.y += p_work->center.y;
    if (p_now != NULL) {
        *p_now = p_work->now;
    }
    return sync == p_work->sync_max;
}

static void BattleRecorderBallLine_Init(BattleRecorderBallLine *p_work, const BattleRecorderPoint *cp_start,
                                        const BattleRecorderPoint *cp_end, s32 sync_start, s32 sync_max) {
    MI_CpuFill8(p_work, 0, sizeof(BattleRecorderBallLine));
    p_work->start = *cp_start;
    p_work->end = *cp_end;
    p_work->sync_max = sync_max;
    p_work->sync_start = sync_start;
    BattleRecorderBallLine_Main(p_work, NULL, 0);
}

static BOOL BattleRecorderBallLine_Main(BattleRecorderBallLine *p_work, BattleRecorderPoint *p_now, s32 sync) {
    BOOL ret = FALSE;
    s32 now = sync - p_work->sync_start;

    if (now < 0) {
        now = 0;
    }
    p_work->now.x = p_work->start.x + (p_work->end.x - p_work->start.x) * now / p_work->sync_max;
    p_work->now.y = p_work->start.y + (p_work->end.y - p_work->start.y) * now / p_work->sync_max;
    if (now >= p_work->sync_max) {
        p_work->now = p_work->end;
        ret = TRUE;
    }
    if (p_now != NULL) {
        *p_now = p_work->now;
    }
    return ret;
}

static void BattleRecorderBallFollow_Init(BattleRecorderBallFollow *p_work, const BattleRecorderPoint *cp_target,
                                          const BattleRecorderPoint *cp_start, fx32 speed) {
    MI_CpuFill8(p_work, 0, sizeof(BattleRecorderBallFollow));
    p_work->target = cp_target;
    p_work->x = FX32_CONST(cp_start->x);
    p_work->y = FX32_CONST(cp_start->y);
    p_work->z = 0;
    p_work->speed = speed;
}

// Moves toward the target at the speed, and onto it once it is closer than a step. TRUE once it is on it
static BOOL BattleRecorderBallFollow_Main(BattleRecorderBallFollow *p_work, BattleRecorderPoint *p_now) {
    VecFx32 distance;
    fx32 len;

    distance.x = FX32_CONST(p_work->target->x) - p_work->x;
    distance.y = FX32_CONST(p_work->target->y) - p_work->y;
    distance.z = 0;
    len = VEC_Mag(&distance);
    if (len != 0) {
        fx32 dx = FX_Div(FX_Mul(distance.x, p_work->speed), len);
        fx32 dy = FX_Div(FX_Mul(distance.y, p_work->speed), len);

        if (MATH_ABS(distance.x) > MATH_ABS(dx)) {
            p_work->x += dx;
        } else {
            p_work->x = FX32_CONST(p_work->target->x);
        }
        if (MATH_ABS(distance.y) > MATH_ABS(dy)) {
            p_work->y += dy;
        } else {
            p_work->y = FX32_CONST(p_work->target->y);
        }
    }
    if (p_now != NULL) {
        p_now->x = FX_Whole(p_work->x);
        p_now->y = FX_Whole(p_work->y);
    }
    return len == 0;
}
