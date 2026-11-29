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

struct BrMsgWin {
    PrintWindow print;
    PrintQueue *que;
    BmpWin *bmpwin;
    StrBuf *str;
    u16 clear_color;
    u16 frame;
    u32 position_type;
    BattleRecorderPoint pos;
};

#define BATTLE_RECORDER_LIST_HITTBL_MAX 10

typedef BOOL (*BattleRecorderListMoveFunction)(BrList *p_wk, s32 dir);
typedef BOOL (*BattleRecorderListIsMoveFunction)(BrList *p_wk);
typedef void (*BattleRecorderListDecideFunction)(BrList *p_wk);

struct BrList {
    BattleRecorderListParam param;
    // The scroll arrows, then the sidebar's arrows
    CellActor *cellActorWork[4];
    BmpWin *bmpwin;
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

struct BrProfile {
    BrMsgWin *msgwin[BATTLE_RECORDER_PROFILE_MSGWIN_MAX];
    BrRes *res;
    PMSDraw *pms;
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

struct BrSeq {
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

struct BrBallEffect {
    BattleRecorderPoint pos;
    const BattleRecorderPoint *p_follow;
    u32 display;
    BrSeq *seq;
    BrRes *res;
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
                                                         GFLBitmap *bmp, const StrBuf *str, Font *font,
                                                         BattleRecorderPoint *p_position);
static void BattleRecorderList_WriteCore(BrList *p_wk, u16 list);
static s32 BattleRecorderList_GetSlide(BrList *p_wk);
static void BattleRecorderList_BlitBmp(GFLBitmap *src, GFLBitmap *dst, u16 src_x, u16 src_y, u16 dst_x, u16 dst_y,
                                       u16 w, u16 h);
static BOOL BattleRecorderList_Move_Touch(BrList *p_wk, s32 dir);
static BOOL BattleRecorderList_Move_Cursor(BrList *p_wk, s32 dir);
static BOOL BattleRecorderList_IsMove_Touch(BrList *p_wk);
static BOOL BattleRecorderList_IsMove_Cursor(BrList *p_wk);
static void BattleRecorderList_Decide_Touch(BrList *p_wk);
static void BattleRecorderList_Decide_Cursor(BrList *p_wk);
static void BattleRecorderBallEffect_Sequence_Wait(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderBallEffect_Sequence_Spread(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderBallEffect_Sequence_Line(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderBallEffect_Sequence_LineRot(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderBallEffect_Sequence_Rot(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderBallEffect_Sequence_RotSmall(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderBallEffect_Sequence_Stop(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderBallEffect_Sequence_Touch(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderBallEffect_Sequence_Ring(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderBallCircle_Init(BattleRecorderBallCircle *p_wk, const BattleRecorderPoint *cp_center,
                                          u16 r_start, u16 r_end, u16 rot_start, u16 rot_end, s32 sync_max);
static BOOL BattleRecorderBallCircle_Main(BattleRecorderBallCircle *p_wk, BattleRecorderPoint *p_now, int sync);
static void BattleRecorderBallRot_Init(BattleRecorderBallRot *p_wk, const BattleRecorderPoint *cp_center, u16 r,
                                       u16 rot, s32 sync_max);
static BOOL BattleRecorderBallRot_Main(BattleRecorderBallRot *p_wk, BattleRecorderPoint *p_now, s32 sync);
static void BattleRecorderBallLine_Init(BattleRecorderBallLine *p_wk, const BattleRecorderPoint *cp_start,
                                        const BattleRecorderPoint *cp_end, s32 sync_start, s32 sync_max);
static BOOL BattleRecorderBallLine_Main(BattleRecorderBallLine *p_wk, BattleRecorderPoint *p_now, s32 sync);
static void BattleRecorderBallFollow_Init(BattleRecorderBallFollow *p_wk, const BattleRecorderPoint *cp_target,
                                          const BattleRecorderPoint *cp_start, fx32 speed);
static BOOL BattleRecorderBallFollow_Main(BattleRecorderBallFollow *p_wk, BattleRecorderPoint *p_now);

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
static inline void BattleRecorderList_UpdateArrow(BrList *p_wk) {
    if (p_wk->is_slide) {
        if (p_wk->list == 0) {
            ClActor_SetVisible(p_wk->cellActorWork[0], FALSE);
        } else {
            ClActor_SetVisible(p_wk->cellActorWork[0], TRUE);
        }
        if (p_wk->list + p_wk->line_max == p_wk->param.list_max) {
            ClActor_SetVisible(p_wk->cellActorWork[1], FALSE);
        } else {
            ClActor_SetVisible(p_wk->cellActorWork[1], TRUE);
        }
    }
}

BrMsgWin *BattleRecorderMessageWindow_Init(u16 frame, u8 x, u8 y, u8 w, u8 h, u8 plt, PrintQueue *que, HeapID heapId) {
    BrMsgWin *p_wk = GFL_HeapAllocate(heapId, sizeof(BrMsgWin), FALSE, "br_util.c", 95);

    MI_CpuFill8(p_wk, 0, sizeof(BrMsgWin));
    p_wk->clear_color = 0;
    p_wk->que = que;
    p_wk->frame = frame;
    p_wk->str = GFL_StrBufCreate(255, heapId);
    p_wk->bmpwin = BmpWin_CreateDynamic(frame, x, y, w, h, plt, TRUE);
    PrintWindow_Init(&p_wk->print, p_wk->bmpwin);
    GFL_BitmapFill(BmpWin_GetBitmap(p_wk->bmpwin), p_wk->clear_color);
    BmpWin_TransferNow(p_wk->bmpwin);
    return p_wk;
}

void BattleRecorderMessageWindow_Exit(BrMsgWin *p_wk) {
    BmpWin_ClearScreen(p_wk->bmpwin);
    BmpWin_Free(p_wk->bmpwin);
    GFL_StrBufFree(p_wk->str);
    GFL_HeapFree(p_wk);
}

void BattleRecorderMessageWindow_Print(BrMsgWin *p_wk, MsgData *msg, u32 stringID, Font *font, u16 color) {
    BattleRecorderPoint pos;

    GFL_BitmapFill(BmpWin_GetBitmap(p_wk->bmpwin), p_wk->clear_color);
    GFL_MsgDataLoadStrbuf(msg, stringID, p_wk->str);
    BattleRecorderMessageWindow_GetPrintPosition(p_wk->position_type, &p_wk->pos, BmpWin_GetBitmap(p_wk->bmpwin),
                                                 p_wk->str, font, &pos);
    PrintWindow_Print(&p_wk->print, p_wk->que, pos.x, pos.y, p_wk->str, font, color);
}

void BattleRecorderMessageWindow_PrintBuf(BrMsgWin *p_wk, const StrBuf *str, Font *font, u16 color) {
    BattleRecorderPoint pos;

    GFL_BitmapFill(BmpWin_GetBitmap(p_wk->bmpwin), p_wk->clear_color);
    GFL_StrBufCopy(p_wk->str, str);
    BattleRecorderMessageWindow_GetPrintPosition(p_wk->position_type, &p_wk->pos, BmpWin_GetBitmap(p_wk->bmpwin),
                                                 p_wk->str, font, &pos);
    PrintWindow_Print(&p_wk->print, p_wk->que, pos.x, pos.y, p_wk->str, font, color);
}

BOOL BattleRecorderMessageWindow_Main(BrMsgWin *p_wk) {
    PrintWindow_Flush(&p_wk->print, p_wk->que);
    return p_wk->print.flushPending == FALSE;
}

void BattleRecorderMessageWindow_SetPosition(BrMsgWin *p_wk, s32 x, s32 y, u32 type) {
    p_wk->position_type = type;
    p_wk->pos.x = x;
    p_wk->pos.y = y;
}

static void BattleRecorderMessageWindow_GetPrintPosition(u32 type, const BattleRecorderPoint *cp_position,
                                                         GFLBitmap *bmp, const StrBuf *str, Font *font,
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

BrList *BattleRecorderList_Init(const BattleRecorderListParam *cp_param, HeapID heapId) {
    BrList *p_wk;
    u32 size = sizeof(BrList) + sizeof(GFLBitmap *) * cp_param->list_max;
    int i;

    p_wk = GFL_HeapAllocate(heapId, size, FALSE, "br_util.c", 417);
    MI_CpuFill8(p_wk, 0, size);
    p_wk->param = *cp_param;
    p_wk->unused3C = 0;
    p_wk->list_max = cp_param->list_max;
    p_wk->line_max = cp_param->h / cp_param->string_line;
    p_wk->line_max = MATH_IMin(p_wk->line_max, cp_param->list_max);
    if (cp_param->pos != NULL) {
        p_wk->list = cp_param->pos->list;
        p_wk->cursor = cp_param->pos->cursor;
    }

    if (p_wk->param.type == BATTLE_RECORDER_LIST_TYPE_TOUCH) {
        for (i = 0; i < p_wk->line_max; i++) {
            // GFL_ASSERT written out: the game prints the names this code had before, for
            // BATTLE_RECORDER_LIST_HITTBL_MAX (BR_LIST_HITTBL_MAX)
            if (!(i < BATTLE_RECORDER_LIST_HITTBL_MAX)) {
                GFL_DebugAssertFail("", 0, "i < BR_LIST_HITTBL_MAX");
            }
            p_wk->hittbl[i].left = p_wk->param.x * 8;
            p_wk->hittbl[i].top = (p_wk->param.y + i * p_wk->param.string_line) * 8;
            p_wk->hittbl[i].right = (p_wk->param.x + p_wk->param.w) * 8;
            p_wk->hittbl[i].bottom = (p_wk->param.y + (i + 1) * p_wk->param.string_line) * 8;
        }
        // GFL_ASSERT written out: the game prints the names this code had before, for BATTLE_RECORDER_LIST_HITTBL_MAX
        // (BR_LIST_HITTBL_MAX)
        if (!(i < BATTLE_RECORDER_LIST_HITTBL_MAX)) {
            GFL_DebugAssertFail("", 0, "i < BR_LIST_HITTBL_MAX");
        }
        p_wk->hittbl[i].left = TOUCH_RECT_END;
        p_wk->hittbl[i].top = TOUCH_RECT_END;
        p_wk->hittbl[i].right = TOUCH_RECT_END;
        p_wk->hittbl[i].bottom = TOUCH_RECT_END;
        p_wk->move_function = BattleRecorderList_Move_Touch;
        p_wk->ismove_function = BattleRecorderList_IsMove_Touch;
        p_wk->decide_function = BattleRecorderList_Decide_Touch;
    } else if (p_wk->param.type == BATTLE_RECORDER_LIST_TYPE_CURSOR) {
        p_wk->move_function = BattleRecorderList_Move_Cursor;
        p_wk->ismove_function = BattleRecorderList_IsMove_Cursor;
        p_wk->decide_function = BattleRecorderList_Decide_Cursor;
        if (p_wk->param.ballCursor != NULL) {
            BattleRecorderBallEffect_Start(p_wk->param.ballCursor, BATTLE_RECORDER_BALL_EFFECT_ROT_SMALL,
                                           &sc_cursor_position[p_wk->cursor]);
        }
    }

    p_wk->bmpwin =
        BmpWin_CreateDynamic(cp_param->frame, cp_param->x, cp_param->y, cp_param->w, cp_param->h, cp_param->plt, TRUE);
    BmpWin_FlushMap(p_wk->bmpwin);
    GFL_BGSysQueueScrLoad(BmpWin_GetBGIndex(p_wk->bmpwin));

    {
        ClActorSetup setup;
        BattleRecorderResourceObjData obj;
        u32 display;
        BOOL ret;

        MI_CpuFill8(&setup, 0, sizeof(ClActorSetup));
        if (cp_param->frame < BGSYS_BG_SUB) {
            BattleRecorderResource_LoadOBJ(p_wk->param.res, BATTLE_RECORDER_RESOURCE_OBJ_SCROLL_ARROW_M, heapId);
            ret = BattleRecorderResource_GetObjData(p_wk->param.res, BATTLE_RECORDER_RESOURCE_OBJ_SCROLL_ARROW_M, &obj);
            GFL_ASSERT(ret);
            display = CLACT_SURFACE_MAIN;
        } else {
            BattleRecorderResource_LoadOBJ(p_wk->param.res, BATTLE_RECORDER_RESOURCE_OBJ_SCROLL_ARROW_S, heapId);
            ret = BattleRecorderResource_GetObjData(p_wk->param.res, BATTLE_RECORDER_RESOURCE_OBJ_SCROLL_ARROW_S, &obj);
            GFL_ASSERT(ret);
            display = CLACT_SURFACE_SUB;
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
            p_wk->cellActorWork[i] =
                ClActor_Create(cp_param->unit, obj.chr, obj.plt, obj.cell, &setup, display, heapId);
            ClActor_SetAutoAnim(p_wk->cellActorWork[i], TRUE);
            ClActor_SetObjMode(p_wk->cellActorWork[i], TRUE);
        }
        ClActor_SetVisible(p_wk->cellActorWork[0], FALSE);
    }
    {
        ClActorSetup setup;
        BattleRecorderResourceObjData obj;
        BOOL ret;

        MI_CpuFill8(&setup, 0, sizeof(ClActorSetup));
        setup.y = 72;
        setup.sequence = 5;
        setup.priority = 0;
        ret = BattleRecorderResource_GetObjData(p_wk->param.res, BATTLE_RECORDER_RESOURCE_OBJ_CONTROLS_S, &obj);
        GFL_ASSERT(ret);
        for (i = 2; i < 4; i++) {
            setup.x = i == 2 ? 24 : 232;
            p_wk->cellActorWork[i] =
                ClActor_Create(p_wk->param.unit, obj.chr, obj.plt, obj.cell, &setup, CLACT_SURFACE_SUB, heapId);
            ClActor_SetObjMode(p_wk->cellActorWork[i], TRUE);
        }
    }
    {
        Font *font = BattleRecorderResource_GetFont(p_wk->param.res);

        for (i = 0; i < p_wk->param.list_max; i++) {
            const StrBuf *str = p_wk->param.cp_list[i].str;

            if (str != NULL) {
                p_wk->bmp[i] = GFL_BitmapCreate(p_wk->param.w, p_wk->param.string_line, 0x20, heapId);
                GFL_BitmapFill(p_wk->bmp[i], 0);
                GFL_TextRendererDrawToBitmapEx(p_wk->bmp[i], 0, 0, str, font, 0x3da0);
            }
        }
    }
    BattleRecorderList_WriteCore(p_wk, p_wk->list);

    if (cp_param->list_max < p_wk->line_max) {
        p_wk->is_slide = FALSE;
        ClActor_SetVisible(p_wk->cellActorWork[0], FALSE);
        ClActor_SetVisible(p_wk->cellActorWork[1], FALSE);
    } else {
        p_wk->is_slide = TRUE;
        BattleRecorderList_UpdateArrow(p_wk);
    }

    if (BattleRecorderList_IsMove(p_wk)) {
        for (i = 2; i < 4; i++) {
            ClActor_SetAutoAnim(p_wk->cellActorWork[i], TRUE);
        }
    }
    return p_wk;
}

void BattleRecorderList_Exit(BrList *p_wk) {
    int i;

    if (p_wk->param.ballCursor != NULL) {
        BattleRecorderBallEffect_Start(p_wk->param.ballCursor, BATTLE_RECORDER_BALL_EFFECT_NONE, NULL);
    }
    for (i = 0; i < 4; i++) {
        ClActor_Delete(p_wk->cellActorWork[i]);
    }
    for (i = 0; i < p_wk->param.list_max; i++) {
        if (p_wk->bmp[i] != NULL && p_wk->param.cp_list[i].str != NULL) {
            GFL_BitmapFree(p_wk->bmp[i]);
        }
    }
    BmpWin_ClearScreen(p_wk->bmpwin);
    BmpWin_Free(p_wk->bmpwin);
    if (p_wk->param.frame < BGSYS_BG_SUB) {
        BattleRecorderResource_UnloadOBJ(p_wk->param.res, BATTLE_RECORDER_RESOURCE_OBJ_SCROLL_ARROW_M);
    } else {
        BattleRecorderResource_UnloadOBJ(p_wk->param.res, BATTLE_RECORDER_RESOURCE_OBJ_SCROLL_ARROW_S);
    }
    if (p_wk->param.pos != NULL) {
        p_wk->param.pos->list = p_wk->list;
        p_wk->param.pos->cursor = p_wk->cursor;
    }
    GFL_HeapFree(p_wk);
}

void BattleRecorderList_Main(BrList *p_wk) {
    if (BattleRecorderList_IsMove(p_wk)) {
        p_wk->slide = BattleRecorderList_GetSlide(p_wk);
        if (p_wk->slide != 0) {
            if (p_wk->move_function(p_wk, p_wk->slide)) {
                if (!GFL_SndIsPlaying(0x6fe)) {
                    GFL_SndSEPlay(0x6fe);
                }
                BattleRecorderList_WriteCore(p_wk, p_wk->list);
            }
            BattleRecorderList_UpdateArrow(p_wk);
        }
    }
    p_wk->decide_function(p_wk);
}

BOOL BattleRecorderList_IsMove(BrList *p_wk) {
    return p_wk->ismove_function(p_wk);
}

u32 BattleRecorderList_GetSelect(const BrList *cp_work) {
    return cp_work->select;
}

void BattleRecorderList_SetBmp(BrList *p_wk, u32 idx, GFLBitmap *bmp) {
    GFL_ASSERT(idx < p_wk->param.list_max);
    GFL_ASSERT(p_wk->param.cp_list[idx].str == NULL);
    p_wk->bmp[idx] = bmp;
}

GFLBitmap *BattleRecorderList_GetBmp(const BrList *cp_work, u32 idx) {
    // GFL_ASSERT written out: the game prints the names this code had before, for cp_work (cp_wk)
    if (!(idx < cp_work->param.list_max)) {
        GFL_DebugAssertFail("", 0, "idx < cp_wk->param.list_max");
    }
    return cp_work->bmp[idx];
}

u32 BattleRecorderList_GetParam(const BrList *cp_work, u32 paramID) {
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

void BattleRecorderList_Write(BrList *p_wk) {
    BattleRecorderList_WriteCore(p_wk, p_wk->list);
}

static void BattleRecorderList_WriteCore(BrList *p_wk, u16 list) {
    int i;

    GFL_BitmapFill(BmpWin_GetBitmap(p_wk->bmpwin), 0);
    for (i = list; i < list + p_wk->line_max; i++) {
        if (i < p_wk->param.list_max && p_wk->bmp[i] != NULL) {
            BattleRecorderList_BlitBmp(p_wk->bmp[i], BmpWin_GetBitmap(p_wk->bmpwin), 0, 0, 0,
                                       (i - list) * p_wk->param.string_line, p_wk->param.w, p_wk->param.string_line);
        }
    }
    BmpWin_FlushChar(p_wk->bmpwin);
}

// The direction the list is dragged in, a step each time the touch moves 8 pixels
static s32 BattleRecorderList_GetSlide(BrList *p_wk) {
    s32 ret = 0;

    if (GFL_HIDGetTouchHeldRect(sc_slide_rect) != TOUCH_RECT_NONE) {
        u32 x, y;

        GFL_HIDGetTouchHeldPoint(&x, &y);
        if (!p_wk->is_hold) {
            p_wk->is_hold = TRUE;
            p_wk->hold_y = y;
        } else {
            s32 dist = y - p_wk->hold_y;

            if (MATH_ABS(dist) > 8) {
                if (dist < 0) {
                    ret = -1;
                } else {
                    ret = 1;
                }
                p_wk->hold_y = y;
            }
        }
    } else if (p_wk->is_hold) {
        p_wk->is_hold = FALSE;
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

static BOOL BattleRecorderList_Move_Touch(BrList *p_wk, s32 dir) {
    if (p_wk->list != 0 && dir == -1) {
        p_wk->list += dir;
        return TRUE;
    }
    if (p_wk->list + p_wk->line_max < p_wk->param.list_max && dir == 1) {
        p_wk->list += dir;
        return TRUE;
    }
    return FALSE;
}

// The cursor moves to the middle row, then the list scrolls under it
static BOOL BattleRecorderList_Move_Cursor(BrList *p_wk, s32 dir) {
    BOOL ret = FALSE;
    int line = p_wk->line_max;
    int center = (line - 1) / 2 + (line - 1) % 2;

    if (dir > 0) {
        if (center == p_wk->cursor && p_wk->list + line < p_wk->param.list_max) {
            p_wk->list += dir;
            ret = TRUE;
        } else if (p_wk->list + p_wk->cursor < p_wk->param.list_max - 1) {
            p_wk->cursor += dir;
            ret = TRUE;
        }
    } else if (dir < 0) {
        if (center == p_wk->cursor && p_wk->list != 0) {
            p_wk->list += dir;
            ret = TRUE;
        } else if (p_wk->cursor != 0) {
            p_wk->cursor += dir;
            ret = TRUE;
        }
    }

    if (ret && p_wk->param.ballCursor != NULL) {
        BattleRecorderBallEffect_Start(p_wk->param.ballCursor, BATTLE_RECORDER_BALL_EFFECT_ROT_SMALL,
                                       &sc_cursor_position[p_wk->cursor]);
    }
    return ret;
}

static BOOL BattleRecorderList_IsMove_Touch(BrList *p_wk) {
    return p_wk->param.list_max >= p_wk->line_max;
}

static BOOL BattleRecorderList_IsMove_Cursor(BrList *p_wk) {
    return p_wk->param.list_max > 1;
}

static void BattleRecorderList_Decide_Touch(BrList *p_wk) {
    s32 trg;

    p_wk->select = BATTLE_RECORDER_LIST_SELECT_NONE;
    trg = GFL_HIDGetTouchPressedRect(p_wk->hittbl);
    if (trg != TOUCH_RECT_NONE) {
        if (p_wk->param.ballDecide != NULL) {
            u32 x, y;
            BattleRecorderPoint pos;

            GFL_HIDGetTouchPressedPoint(&x, &y);
            pos.x = x;
            pos.y = y;
            BattleRecorderBallEffect_Start(p_wk->param.ballDecide, BATTLE_RECORDER_BALL_EFFECT_SPREAD, &pos);
        }
        GFL_SndSEPlay(0x703);
        p_wk->select = p_wk->param.cp_list[trg + p_wk->list].param;
    }
}

static void BattleRecorderList_Decide_Cursor(BrList *p_wk) {
    p_wk->select = p_wk->param.cp_list[p_wk->cursor + p_wk->list].param;
}

BrMsgWin *BattleRecorderText_Init(BrRes *res, PrintQueue *que, HeapID heapId) {
    BrMsgWin *p_wk;

    BattleRecorderResource_LoadBG(res, BATTLE_RECORDER_RESOURCE_BG_TEXT, heapId);
    p_wk = BattleRecorderMessageWindow_Init(0, 1, 19, 30, 4, 2, que, heapId);
    p_wk->clear_color = 12;
    return p_wk;
}

void BattleRecorderText_Exit(BrMsgWin *p_wk, BrRes *res) {
    BattleRecorderMessageWindow_Exit(p_wk);
    BattleRecorderResource_UnloadBG(res, BATTLE_RECORDER_RESOURCE_BG_TEXT);
}

void BattleRecorderText_Print(BrMsgWin *p_wk, BrRes *res, u32 messageID) {
    Font *font = BattleRecorderResource_GetFont(res);

    BattleRecorderMessageWindow_Print(p_wk, BattleRecorderResource_GetMessageData(res), messageID, font, 0x3dac);
}

void BattleRecorderText_PrintBuf(BrMsgWin *p_wk, BrRes *res, const StrBuf *str) {
    BattleRecorderMessageWindow_PrintBuf(p_wk, str, BattleRecorderResource_GetFont(res), 0x3dac);
}

BOOL BattleRecorderText_Main(BrMsgWin *p_wk) {
    return BattleRecorderMessageWindow_Main(p_wk);
}

enum {
    BATTLE_RECORDER_PROFILE_WINDOW_NAME = 0,
    BATTLE_RECORDER_PROFILE_WINDOW_BIRTH_MONTH = 1,
    BATTLE_RECORDER_PROFILE_WINDOW_COUNTRY = 3,
    BATTLE_RECORDER_PROFILE_WINDOW_REGION = 4,
    BATTLE_RECORDER_PROFILE_WINDOW_INTRODUCTION = 6,
};

BrProfile *BattleRecorderProfile_Init(GdsProfile *cp_profile, BrRes *res, CellActorUnit *unit, PrintQueue *que,
                                      u32 type, HeapID heapId) {
    BrProfile *p_wk;
    Font *font;
    int i;
    MsgData *msg;
    WordSet *wordset;

    p_wk = GFL_HeapAllocate(heapId, sizeof(BrProfile), FALSE, "br_util.c", 1345);
    MI_CpuFill8(p_wk, 0, sizeof(BrProfile));
    p_wk->res = res;
    font = BattleRecorderResource_GetFont(res);
    p_wk->pms = PMSDraw_Create(unit, CLACT_VRAM_MAIN, que, font, 7, 1, heapId);
    PMSDraw_SetObjMode(p_wk->pms, 0, TRUE);
    BattleRecorderResource_LoadBG(p_wk->res, BATTLE_RECORDER_RESOURCE_BG_PROFILE, heapId);
    msg = BattleRecorderResource_GetMessageData(res);
    wordset = BattleRecorderResource_GetWordSet(res);

    for (i = 0; i < BATTLE_RECORDER_PROFILE_MSGWIN_MAX; i++) {
        const BattleRecorderProfileMessageWindowData *cp_data = &sc_profile_msgwin[i];
        BOOL isPrint;
        StrBuf *str;
        StrBuf *src;

        p_wk->msgwin[i] =
            BattleRecorderMessageWindow_Init(1, cp_data->x, cp_data->y, cp_data->w, cp_data->h, 14, que, heapId);
        BattleRecorderMessageWindow_SetPosition(p_wk->msgwin[i], 0, 1, BATTLE_RECORDER_MSGWIN_POSITION_ABSOLUTE);
        isPrint = TRUE;

        switch (i) {
        case BATTLE_RECORDER_PROFILE_WINDOW_NAME: {
            StrBuf *name;

            str = GFL_StrBufCreate(128, heapId);
            name = GdsProfile_CreateNameStrBuf(cp_profile, heapId);
            src = GFL_MsgDataLoadStrbufNew(msg, cp_data->messageID);
            GFL_WordSetSetStrbuf(wordset, 0, name, GdsProfile_GetSex(cp_profile), TRUE, 2);
            GFL_WordSetFormatStrbuf(wordset, str, src);
            GFL_StrBufFree(name);
            GFL_StrBufFree(src);
            break;
        }
        case BATTLE_RECORDER_PROFILE_WINDOW_BIRTH_MONTH: {
            u32 month = GdsProfile_GetBirthMonth(cp_profile);

            str = GFL_StrBufCreate(128, heapId);
            src = GFL_MsgDataLoadStrbufNew(msg, cp_data->messageID);
            loadMonthToStrbuf(wordset, 0, month);
            GFL_WordSetFormatStrbuf(wordset, str, src);
            GFL_StrBufFree(src);
            break;
        }
        case BATTLE_RECORDER_PROFILE_WINDOW_COUNTRY: {
            u32 country = GdsProfile_GetCountry(cp_profile);

            str = GFL_StrBufCreate(128, heapId);
            src = GFL_MsgDataLoadStrbufNew(msg, cp_data->messageID);
            loadCountryToStrbuf(wordset, 0, country);
            GFL_WordSetFormatStrbuf(wordset, str, src);
            GFL_StrBufFree(src);
            BattleRecorderMessageWindow_SetPosition(p_wk->msgwin[i], 8, 1, BATTLE_RECORDER_MSGWIN_POSITION_ABSOLUTE);
            break;
        }
        case BATTLE_RECORDER_PROFILE_WINDOW_REGION: {
            u32 country = GdsProfile_GetCountry(cp_profile);
            u32 area = GdsProfile_GetRegion(cp_profile);

            str = GFL_StrBufCreate(128, heapId);
            src = GFL_MsgDataLoadStrbufNew(msg, cp_data->messageID);
            loadCountryAreaToStrbuf(wordset, 0, country, area);
            GFL_WordSetFormatStrbuf(wordset, str, src);
            GFL_StrBufFree(src);
            BattleRecorderMessageWindow_SetPosition(p_wk->msgwin[i], 8, 1, BATTLE_RECORDER_MSGWIN_POSITION_ABSOLUTE);
            break;
        }
        case BATTLE_RECORDER_PROFILE_WINDOW_INTRODUCTION: {
            PMSData pms;

            src = GdsProfile_GetIntroduction(cp_profile, &pms, heapId);
            if (src != NULL) {
                str = GFL_StrBufClone(src, heapId);
                GFL_StrBufFree(src);
                BattleRecorderMessageWindow_SetPosition(p_wk->msgwin[i], 8, 1,
                                                        BATTLE_RECORDER_MSGWIN_POSITION_ABSOLUTE);
            } else {
                PMSDrawPos pos = { 8, 0 };

                PMSDraw_SetBackColor(p_wk->pms, 0);
                PMSDraw_SetColor(p_wk->pms, 0x3da0);
                PMSDraw_PrintEx(p_wk->pms, p_wk->msgwin[i]->bmpwin, &pms, 0, &pos);
                isPrint = FALSE;
            }
            break;
        }
        default:
            str = GFL_MsgDataLoadStrbufNew(msg, cp_data->messageID);
            break;
        }

        if (isPrint) {
            BattleRecorderMessageWindow_PrintBuf(p_wk->msgwin[i], str, font, 0x3da0);
            GFL_StrBufFree(str);
        }
    }

    {
        BOOL egg = GdsProfile_IsEgg(cp_profile);
        int species = GdsProfile_GetSpecies(cp_profile);
        int form = GdsProfile_GetForm(cp_profile);
        int gender = GdsProfile_GetGender(cp_profile);

        if (species != 0) {
            ArcTool *handle = GFL_ArcSysCreateFileHandle(7, HEAPID_TAIL(heapId));
            ClActorSetup setup;

            p_wk->pokemonIconPlt =
                ClActSys_LoadPlttEx(handle, PokeIcon_GetPaletteFile(), CLACT_VRAM_MAIN, 0x80, HEAPID_TAIL(heapId));
            p_wk->pokemonIconCel = ClActSys_LoadCellAnims(handle, PokeIcon_GetCellFile_Main(),
                                                          getOBJTileMapping_MainEng(), HEAPID_TAIL(heapId));
            p_wk->pokemonIconCharacter = ClActSys_LoadChars(handle, PokeParty_GetIconIndex(species, form, gender, egg),
                                                            FALSE, CLACT_VRAM_MAIN, HEAPID_TAIL(heapId));
            GFL_ArcToolFree(handle);

            MI_CpuFill8(&setup, 0, sizeof(ClActorSetup));
            setup.x = 75;
            setup.y = 64;
            setup.sequence = 1;
            p_wk->pokemonIcon = ClActor_Create(unit, p_wk->pokemonIconCharacter, p_wk->pokemonIconPlt,
                                               p_wk->pokemonIconCel, &setup, CLACT_SURFACE_MAIN, heapId);
            ClActor_SetPalette(p_wk->pokemonIcon, PokeIcon_GetPalette(species, form, gender, egg), 0);
            ClActor_SetObjMode(p_wk->pokemonIcon, TRUE);
        }
    }

    switch (type) {
    case BATTLE_RECORDER_PROFILE_TYPE_TRAINER: {
        u32 cel, chr, plt, anm;
        ArcTool *handle;

        if (GdsProfile_GetSex(cp_profile) == GENDER_MALE) {
            chr = 20;
            plt = 4;
            cel = 18;
            anm = 19;
        } else {
            chr = 23;
            plt = 6;
            cel = 21;
            anm = 22;
        }
        handle = GFL_ArcSysCreateFileHandle(ARCID_WIFI_2DCHAR, HEAPID_TAIL(heapId));
        p_wk->trainerPlt = ClActSys_LoadPlttRange(handle, plt, CLACT_VRAM_MAIN, 0x1a0, 0, 1, heapId);
        p_wk->trainerCel = ClActSys_LoadCellAnims(handle, cel, anm, heapId);
        p_wk->trainerCharacter = ClActSys_LoadChars(handle, chr, FALSE, CLACT_VRAM_MAIN, heapId);
        GFL_ArcToolFree(handle);
        break;
    }
    case BATTLE_RECORDER_PROFILE_TYPE_UNION: {
        u32 view = GdsProfile_GetUnionView(cp_profile);
        ArcTool *handle = GFL_ArcSysCreateFileHandle(ARCID_WIFI_UNIONCHAR, HEAPID_TAIL(heapId));

        p_wk->trainerPlt = ClActSys_LoadPlttRange(handle, 0, CLACT_VRAM_MAIN, 0x1a0, sc_union_plt[view], 1, heapId);
        p_wk->trainerCel = ClActSys_LoadCellAnims(handle, 65, 66, heapId);
        p_wk->trainerCharacter = ClActSys_LoadChars(handle, view + 49, FALSE, CLACT_VRAM_MAIN, heapId);
        GFL_ArcToolFree(handle);
        break;
    }
    }

    {
        ClActorSetup setup;

        MI_CpuFill8(&setup, 0, sizeof(ClActorSetup));
        setup.x = 48;
        setup.y = 64;
        p_wk->trainer = ClActor_Create(unit, p_wk->trainerCharacter, p_wk->trainerPlt, p_wk->trainerCel, &setup,
                                       CLACT_SURFACE_MAIN, heapId);
        ClActor_SetPalette(p_wk->trainer, 0, 1);
        ClActor_SetObjMode(p_wk->trainer, TRUE);
    }
    return p_wk;
}

void BattleRecorderProfile_Exit(BrProfile *p_wk) {
    int i;

    if (p_wk->trainer != NULL) {
        ClActor_Delete(p_wk->trainer);
        ClActSys_FreePltt(p_wk->trainerPlt);
        ClActSys_FreeChars(p_wk->trainerCharacter);
        ClActSys_FreeCellAnims(p_wk->trainerCel);
    }
    if (p_wk->pokemonIcon != NULL) {
        ClActor_Delete(p_wk->pokemonIcon);
        ClActSys_FreePltt(p_wk->pokemonIconPlt);
        ClActSys_FreeChars(p_wk->pokemonIconCharacter);
        ClActSys_FreeCellAnims(p_wk->pokemonIconCel);
    }
    for (i = 0; i < BATTLE_RECORDER_PROFILE_MSGWIN_MAX; i++) {
        if (p_wk->msgwin[i] != NULL) {
            BattleRecorderMessageWindow_Exit(p_wk->msgwin[i]);
            p_wk->msgwin[i] = NULL;
        }
    }
    PMSDraw_Delete(p_wk->pms);
    BattleRecorderResource_UnloadBG(p_wk->res, BATTLE_RECORDER_RESOURCE_BG_PROFILE);
    GFL_HeapFree(p_wk);
    GFL_BGSysLoadScr(1);
}

BOOL BattleRecorderProfile_Main(BrProfile *p_wk) {
    BOOL isEnd = TRUE;
    int i;

    for (i = 0; i < BATTLE_RECORDER_PROFILE_MSGWIN_MAX; i++) {
        if (p_wk->msgwin[i] != NULL) {
            isEnd &= BattleRecorderMessageWindow_Main(p_wk->msgwin[i]);
        }
    }
    PMSDraw_Main(p_wk->pms);
    return isEnd;
}

BrSeq *BattleRecorderSequence_Init(void *p_work_adrs, BattleRecorderSequenceFunction sequence_function, HeapID heapId) {
    BrSeq *p_wk = GFL_HeapAllocate(heapId, sizeof(BrSeq), FALSE, "br_util.c", 1698);

    MI_CpuFill8(p_wk, 0, sizeof(BrSeq));
    p_wk->p_work_adrs = p_work_adrs;
    BattleRecorderSequence_SetNext(p_wk, sequence_function);
    return p_wk;
}

void BattleRecorderSequence_Exit(BrSeq *p_wk) {
    GFL_HeapFree(p_wk);
}

void BattleRecorderSequence_Main(BrSeq *p_wk) {
    if (p_wk->sequence_function != NULL) {
        p_wk->sequence_function(p_wk, &p_wk->seq, p_wk->p_work_adrs);
    }
}

BOOL BattleRecorderSequence_IsEnd(const BrSeq *cp_work) {
    return cp_work->sequence_function == NULL;
}

void BattleRecorderSequence_SetNext(BrSeq *p_wk, BattleRecorderSequenceFunction sequence_function) {
    p_wk->sequence_function = sequence_function;
    p_wk->seq = 0;
}

void BattleRecorderSequence_End(BrSeq *p_wk) {
    BattleRecorderSequence_SetNext(p_wk, NULL);
}

BOOL BattleRecorderSequence_IsComp(const BrSeq *cp_work, BattleRecorderSequenceFunction sequence_function) {
    return cp_work->sequence_function == sequence_function;
}

BrBallEffect *BattleRecorderBallEffect_Init(CellActorUnit *unit, BrRes *res, u32 display, HeapID heapId) {
    BrBallEffect *p_wk = GFL_HeapAllocate(heapId, sizeof(BrBallEffect), FALSE, "br_util.c", 1994);
    int i;

    MI_CpuFill8(p_wk, 0, sizeof(BrBallEffect));
    p_wk->res = res;
    p_wk->display = display;
    p_wk->seq = BattleRecorderSequence_Init(p_wk, BattleRecorderBallEffect_Sequence_Wait, heapId);
    BattleRecorderResource_LoadOBJ(p_wk->res, display + BATTLE_RECORDER_RESOURCE_OBJ_BALL_M, heapId);
    {
        ClActorSetup setup;
        BattleRecorderResourceObjData obj;
        BOOL ret;

        MI_CpuFill8(&setup, 0, sizeof(ClActorSetup));
        ret = BattleRecorderResource_GetObjData(p_wk->res, display + BATTLE_RECORDER_RESOURCE_OBJ_BALL_M, &obj);
        GFL_ASSERT(ret);
        for (i = 0; i < BATTLE_RECORDER_BALL_NUMBER; i++) {
            p_wk->cellActorWork[i] = ClActor_Create(unit, obj.chr, obj.plt, obj.cell, &setup, display, heapId);
            ClActor_SetVisible(p_wk->cellActorWork[i], FALSE);
            ClActor_SetObjMode(p_wk->cellActorWork[i], TRUE);
        }
    }
    return p_wk;
}

void BattleRecorderBallEffect_Exit(BrBallEffect *p_wk) {
    int i;

    for (i = 0; i < BATTLE_RECORDER_BALL_NUMBER; i++) {
        ClActor_Delete(p_wk->cellActorWork[i]);
    }
    BattleRecorderResource_UnloadOBJ(p_wk->res, p_wk->display + BATTLE_RECORDER_RESOURCE_OBJ_BALL_M);
    BattleRecorderSequence_Exit(p_wk->seq);
    GFL_HeapFree(p_wk);
}

void BattleRecorderBallEffect_Main(BrBallEffect *p_wk) {
    BattleRecorderSequence_Main(p_wk->seq);
}

void BattleRecorderBallEffect_Start(BrBallEffect *p_wk, u32 type, const BattleRecorderPoint *pos) {
    if (pos != NULL) {
        p_wk->pos = *pos;
        p_wk->p_follow = pos;
    }
    p_wk->is_end = FALSE;
    if (type == BATTLE_RECORDER_BALL_EFFECT_NONE &&
        BattleRecorderSequence_IsComp(p_wk->seq, BattleRecorderBallEffect_Sequence_Rot)) {
        GFL_SndSEPlay(0x701);
    }
    switch (type) {
    case BATTLE_RECORDER_BALL_EFFECT_NONE:
        BattleRecorderSequence_SetNext(p_wk->seq, BattleRecorderBallEffect_Sequence_Wait);
        break;
    case BATTLE_RECORDER_BALL_EFFECT_SPREAD:
        BattleRecorderSequence_SetNext(p_wk->seq, BattleRecorderBallEffect_Sequence_Spread);
        break;
    case BATTLE_RECORDER_BALL_EFFECT_LINE:
        BattleRecorderSequence_SetNext(p_wk->seq, BattleRecorderBallEffect_Sequence_Line);
        break;
    case BATTLE_RECORDER_BALL_EFFECT_LINE_ROT:
        BattleRecorderSequence_SetNext(p_wk->seq, BattleRecorderBallEffect_Sequence_LineRot);
        break;
    case BATTLE_RECORDER_BALL_EFFECT_ROT:
        BattleRecorderSequence_SetNext(p_wk->seq, BattleRecorderBallEffect_Sequence_Rot);
        break;
    case BATTLE_RECORDER_BALL_EFFECT_ROT_SMALL:
        BattleRecorderSequence_SetNext(p_wk->seq, BattleRecorderBallEffect_Sequence_RotSmall);
        break;
    case BATTLE_RECORDER_BALL_EFFECT_STOP:
        BattleRecorderSequence_SetNext(p_wk->seq, BattleRecorderBallEffect_Sequence_Stop);
        break;
    case BATTLE_RECORDER_BALL_EFFECT_TOUCH:
        BattleRecorderSequence_SetNext(p_wk->seq, BattleRecorderBallEffect_Sequence_Touch);
        break;
    case BATTLE_RECORDER_BALL_EFFECT_RING:
        BattleRecorderSequence_SetNext(p_wk->seq, BattleRecorderBallEffect_Sequence_Ring);
        break;
    }
}

BOOL BattleRecorderBallEffect_IsEnd(const BrBallEffect *cp_work) {
    return cp_work->is_end;
}

void BattleRecorderBallEffect_SetAnimSequence(BrBallEffect *p_wk, u32 seq) {
    int i;

    for (i = 0; i < BATTLE_RECORDER_BALL_NUMBER; i++) {
        ClActor_SetSequence(p_wk->cellActorWork[i], seq);
    }
}

enum {
    BATTLE_RECORDER_BALL_WAIT_STEP_HIDE = 0,
    BATTLE_RECORDER_BALL_WAIT_STEP_IDLE = 1,
};

static void BattleRecorderBallEffect_Sequence_Wait(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    BrBallEffect *p_wk = p_work_adrs;
    int i;

    switch (*p_sequence) {
    case BATTLE_RECORDER_BALL_WAIT_STEP_HIDE:
        for (i = 0; i < BATTLE_RECORDER_BALL_NUMBER; i++) {
            ClActor_SetVisible(p_wk->cellActorWork[i], FALSE);
        }
        p_wk->is_end = TRUE;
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

static void BattleRecorderBallEffect_Sequence_Spread(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    BrBallEffect *p_wk = p_work_adrs;
    int i;

    switch (*p_sequence) {
    case BATTLE_RECORDER_BALL_SPREAD_STEP_SETUP:
        p_wk->cnt = 0;
        for (i = 0; i < 6; i++) {
            BattleRecorderBallCircle_Init(&p_wk->move[i].circle, &p_wk->pos, 8, 20, 0xffff * i / 6,
                                          0xffff * i / 6 + 0x3333, 15);
            ClActor_SetVisible(p_wk->cellActorWork[i], TRUE);
        }
        *p_sequence = BATTLE_RECORDER_BALL_SPREAD_STEP_SPREAD;
        // fallthrough
    case BATTLE_RECORDER_BALL_SPREAD_STEP_SPREAD:
        for (i = 0; i < 6; i++) {
            BattleRecorderPoint now;
            ClActorPos pos;

            BattleRecorderBallCircle_Main(&p_wk->move[i].circle, &now, p_wk->cnt);
            pos.x = now.x;
            pos.y = now.y;
            ClActor_SetSurfacePos(p_wk->cellActorWork[i], &pos, p_wk->display);
        }
        if (p_wk->cnt++ > 15) {
            *p_sequence = BATTLE_RECORDER_BALL_SPREAD_STEP_HIDE;
        }
        break;
    case BATTLE_RECORDER_BALL_SPREAD_STEP_HIDE:
        BattleRecorderSequence_SetNext(p_wk->seq, BattleRecorderBallEffect_Sequence_Wait);
        break;
    }
}

enum {
    BATTLE_RECORDER_BALL_LINE_STEP_SETUP = 0,
    BATTLE_RECORDER_BALL_LINE_STEP_FOLLOW_LINE = 1,
    BATTLE_RECORDER_BALL_LINE_STEP_HIDE = 2,
};

static void BattleRecorderBallEffect_Sequence_Line(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    BrBallEffect *p_wk = p_work_adrs;
    int i;
    ClActorPos pos;
    BOOL isEnd;

    switch (*p_sequence) {
    case BATTLE_RECORDER_BALL_LINE_STEP_SETUP:
        p_wk->cnt = 0;
        for (i = 0; i < BATTLE_RECORDER_BALL_NUMBER; i++) {
            p_wk->ball[i] = sc_ball_position_top;
            ClActor_SetVisible(p_wk->cellActorWork[i], TRUE);
        }
        BattleRecorderBallLine_Init(&p_wk->move[0].line, &p_wk->ball[0], &sc_ball_position_below, 0, 50);
        for (i = 1; i < BATTLE_RECORDER_BALL_NUMBER; i++) {
            BattleRecorderBallFollow_Init(&p_wk->move[i].follow, &p_wk->ball[i - 1], &p_wk->ball[i],
                                          FX32_CONST(4) - 0x666 * i / 2);
        }
        *p_sequence = BATTLE_RECORDER_BALL_LINE_STEP_FOLLOW_LINE;
        // fallthrough
    case BATTLE_RECORDER_BALL_LINE_STEP_FOLLOW_LINE:
        isEnd = TRUE;
        p_wk->is_end = BattleRecorderBallLine_Main(&p_wk->move[0].line, &p_wk->ball[0], p_wk->cnt);
        isEnd &= p_wk->is_end;
        for (i = 1; i < BATTLE_RECORDER_BALL_NUMBER; i++) {
            isEnd &= BattleRecorderBallFollow_Main(&p_wk->move[i].follow, &p_wk->ball[i]);
        }
        for (i = 0; i < BATTLE_RECORDER_BALL_NUMBER; i++) {
            pos.x = p_wk->ball[i].x;
            pos.y = p_wk->ball[i].y;
            ClActor_SetSurfacePos(p_wk->cellActorWork[i], &pos, p_wk->display);
        }
        p_wk->cnt++;
        if (isEnd) {
            *p_sequence = BATTLE_RECORDER_BALL_LINE_STEP_HIDE;
        }
        break;
    case BATTLE_RECORDER_BALL_LINE_STEP_HIDE:
        BattleRecorderSequence_SetNext(p_wk->seq, BattleRecorderBallEffect_Sequence_Wait);
        break;
    }
}

enum {
    BATTLE_RECORDER_BALL_LINE_ROT_STEP_SETUP_LINE = 0,
    BATTLE_RECORDER_BALL_LINE_ROT_STEP_MOVE_LINE = 1,
    BATTLE_RECORDER_BALL_LINE_ROT_STEP_SETUP_ROTATION = 2,
    BATTLE_RECORDER_BALL_LINE_ROT_STEP_ROTATE_AND_FOLLOW = 3,
};

static void BattleRecorderBallEffect_Sequence_LineRot(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    BrBallEffect *p_wk = p_work_adrs;
    int i;

    switch (*p_sequence) {
    case BATTLE_RECORDER_BALL_LINE_ROT_STEP_SETUP_LINE:
        p_wk->cnt = 0;
        for (i = 0; i < 6; i++) {
            p_wk->ball[i] = sc_ball_position_above;
            ClActor_SetVisible(p_wk->cellActorWork[i], TRUE);
        }
        BattleRecorderBallLine_Init(&p_wk->move[0].line, &p_wk->ball[0], &sc_ball_position_center, 0, 36);
        for (i = 1; i < 6; i++) {
            BattleRecorderBallFollow_Init(&p_wk->move[i].follow, &p_wk->ball[i - 1], &p_wk->ball[i],
                                          FX32_CONST(3.5) - 0xb33 * i / 2);
        }
        *p_sequence = BATTLE_RECORDER_BALL_LINE_ROT_STEP_MOVE_LINE;
        // fallthrough
    case BATTLE_RECORDER_BALL_LINE_ROT_STEP_MOVE_LINE:
        p_wk->is_move_end[0] = BattleRecorderBallLine_Main(&p_wk->move[0].line, &p_wk->ball[0], p_wk->cnt);
        for (i = 1; i < 6; i++) {
            p_wk->is_move_end[i] = BattleRecorderBallFollow_Main(&p_wk->move[i].follow, &p_wk->ball[i]);
        }
        for (i = 0; i < 6; i++) {
            ClActorPos pos;

            pos.x = p_wk->ball[i].x;
            pos.y = p_wk->ball[i].y;
            ClActor_SetSurfacePos(p_wk->cellActorWork[i], &pos, p_wk->display);
        }
        p_wk->cnt++;
        if (p_wk->is_move_end[0]) {
            ClActor_SetVisible(p_wk->cellActorWork[0], FALSE);
            *p_sequence = BATTLE_RECORDER_BALL_LINE_ROT_STEP_SETUP_ROTATION;
        }
        break;
    case BATTLE_RECORDER_BALL_LINE_ROT_STEP_SETUP_ROTATION:
        p_wk->cnt = 0;
        for (i = 6; i < BATTLE_RECORDER_BALL_NUMBER; i++) {
            BattleRecorderBallRot_Init(&p_wk->move[i].rot, &sc_ball_position_center, 15, 0xffff * (i - 6) / 6, 90);
            ClActor_SetVisible(p_wk->cellActorWork[i], TRUE);
        }
        *p_sequence = BATTLE_RECORDER_BALL_LINE_ROT_STEP_ROTATE_AND_FOLLOW;
        // fallthrough
    case BATTLE_RECORDER_BALL_LINE_ROT_STEP_ROTATE_AND_FOLLOW:
        for (i = 6; i < BATTLE_RECORDER_BALL_NUMBER; i++) {
            BattleRecorderBallRot_Main(&p_wk->move[i].rot, &p_wk->ball[i], p_wk->cnt);
        }
        for (i = 1; i < 6; i++) {
            p_wk->is_move_end[i] = BattleRecorderBallFollow_Main(&p_wk->move[i].follow, &p_wk->ball[i]);
            if (p_wk->is_move_end[i]) {
                ClActor_SetVisible(p_wk->cellActorWork[i], FALSE);
            }
        }
        for (i = 0; i < BATTLE_RECORDER_BALL_NUMBER; i++) {
            ClActorPos pos;

            pos.x = p_wk->ball[i].x;
            pos.y = p_wk->ball[i].y;
            ClActor_SetSurfacePos(p_wk->cellActorWork[i], &pos, p_wk->display);
        }
        p_wk->is_end = TRUE;
        p_wk->cnt++;
        break;
    }
}

enum {
    BATTLE_RECORDER_BALL_ROT_STEP_SETUP = 0,
    BATTLE_RECORDER_BALL_ROT_STEP_ROTATE = 1,
};

static void BattleRecorderBallEffect_Sequence_Rot(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    BrBallEffect *p_wk = p_work_adrs;
    int i;

    switch (*p_sequence) {
    case BATTLE_RECORDER_BALL_ROT_STEP_SETUP:
        p_wk->cnt = 0;
        for (i = 0; i < 6; i++) {
            BattleRecorderBallRot_Init(&p_wk->move[i].rot, &p_wk->pos, 15, 0xffff * i / 6, 90);
            ClActor_SetVisible(p_wk->cellActorWork[i], TRUE);
        }
        GFL_SndSEPlay(0x705);
        *p_sequence = BATTLE_RECORDER_BALL_ROT_STEP_ROTATE;
        // fallthrough
    case BATTLE_RECORDER_BALL_ROT_STEP_ROTATE:
        for (i = 0; i < 6; i++) {
            BattleRecorderPoint now;
            ClActorPos pos;

            BattleRecorderBallRot_Main(&p_wk->move[i].rot, &now, p_wk->cnt);
            pos.x = now.x;
            pos.y = now.y;
            ClActor_SetSurfacePos(p_wk->cellActorWork[i], &pos, p_wk->display);
        }
        p_wk->cnt++;
        break;
    }
}

enum {
    BATTLE_RECORDER_BALL_ROT_SMALL_STEP_SETUP = 0,
    BATTLE_RECORDER_BALL_ROT_SMALL_STEP_ROTATE = 1,
};

static void BattleRecorderBallEffect_Sequence_RotSmall(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    BrBallEffect *p_wk = p_work_adrs;
    int i;

    switch (*p_sequence) {
    case BATTLE_RECORDER_BALL_ROT_SMALL_STEP_SETUP:
        p_wk->cnt = 0;
        for (i = 0; i < 6; i++) {
            BattleRecorderBallRot_Init(&p_wk->move[i].rot, &p_wk->pos, 10, 0xffff * i / 6, 90);
            ClActor_SetVisible(p_wk->cellActorWork[i], TRUE);
        }
        *p_sequence = BATTLE_RECORDER_BALL_ROT_SMALL_STEP_ROTATE;
        // fallthrough
    case BATTLE_RECORDER_BALL_ROT_SMALL_STEP_ROTATE:
        for (i = 0; i < 6; i++) {
            BattleRecorderPoint now;
            ClActorPos pos;

            BattleRecorderBallRot_Main(&p_wk->move[i].rot, &now, p_wk->cnt);
            pos.x = now.x;
            pos.y = now.y;
            ClActor_SetSurfacePos(p_wk->cellActorWork[i], &pos, p_wk->display);
        }
        p_wk->cnt++;
        break;
    }
}

static void BattleRecorderBallEffect_Sequence_Stop(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
}

enum {
    BATTLE_RECORDER_BALL_TOUCH_STEP_SETUP_SPREAD = 0,
    BATTLE_RECORDER_BALL_TOUCH_STEP_SPREAD = 1,
    BATTLE_RECORDER_BALL_TOUCH_STEP_WAIT_FRAME = 2,
    BATTLE_RECORDER_BALL_TOUCH_STEP_SETUP_FOLLOW = 3,
    BATTLE_RECORDER_BALL_TOUCH_STEP_FOLLOW = 4,
    BATTLE_RECORDER_BALL_TOUCH_STEP_HIDE = 5,
};

static void BattleRecorderBallEffect_Sequence_Touch(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    BrBallEffect *p_wk = p_work_adrs;
    int i;

    switch (*p_sequence) {
    case BATTLE_RECORDER_BALL_TOUCH_STEP_SETUP_SPREAD:
        p_wk->cnt = 0;
        for (i = 0; i < 6; i++) {
            BattleRecorderBallCircle_Init(&p_wk->move[i].circle, &p_wk->pos, 8, 20, 0xffff * i / 6,
                                          0xffff * i / 6 + 0x3333, 16);
            ClActor_SetVisible(p_wk->cellActorWork[i], TRUE);
        }
        *p_sequence = BATTLE_RECORDER_BALL_TOUCH_STEP_SPREAD;
        // fallthrough
    case BATTLE_RECORDER_BALL_TOUCH_STEP_SPREAD:
        for (i = 0; i < 6; i++) {
            ClActorPos pos;

            BattleRecorderBallCircle_Main(&p_wk->move[i].circle, &p_wk->ball[i], p_wk->cnt);
            pos.x = p_wk->ball[i].x;
            pos.y = p_wk->ball[i].y;
            ClActor_SetSurfacePos(p_wk->cellActorWork[i], &pos, p_wk->display);
        }
        if (p_wk->cnt++ > 16) {
            *p_sequence = BATTLE_RECORDER_BALL_TOUCH_STEP_WAIT_FRAME;
        }
        break;
    case BATTLE_RECORDER_BALL_TOUCH_STEP_WAIT_FRAME:
        *p_sequence = BATTLE_RECORDER_BALL_TOUCH_STEP_SETUP_FOLLOW;
        break;
    case BATTLE_RECORDER_BALL_TOUCH_STEP_SETUP_FOLLOW:
        for (i = 0; i < 6; i++) {
            BattleRecorderBallFollow_Init(&p_wk->move[i].follow, p_wk->p_follow, &p_wk->ball[i],
                                          FX32_CONST(4) - 0x99a * i / 2);
        }
        *p_sequence = BATTLE_RECORDER_BALL_TOUCH_STEP_FOLLOW;
        // fallthrough
    case BATTLE_RECORDER_BALL_TOUCH_STEP_FOLLOW: {
        BOOL isEnd = TRUE;

        for (i = 0; i < 6; i++) {
            ClActorPos pos;

            isEnd &= BattleRecorderBallFollow_Main(&p_wk->move[i].follow, &p_wk->ball[i]);
            pos.x = p_wk->ball[i].x;
            pos.y = p_wk->ball[i].y;
            ClActor_SetSurfacePos(p_wk->cellActorWork[i], &pos, p_wk->display);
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

static void BattleRecorderBallEffect_Sequence_Ring(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    BrBallEffect *p_wk = p_work_adrs;
    int i;

    switch (*p_sequence) {
    case BATTLE_RECORDER_BALL_RING_STEP_SETUP:
        BattleRecorderBallEffect_SetAnimSequence(p_wk, 0);
        for (i = 6; i < BATTLE_RECORDER_BALL_NUMBER; i++) {
            // BUG: BattleRecorderBallRot_Main turns by 0xffff * cnt / sync_max, so the ring starts from each ball's
            // first angle instead of where it had turned to, and the balls jump
#ifdef BUGFIX
            u16 rot = p_wk->move[i].rot.rot + 0xffff * p_wk->cnt / p_wk->move[i].rot.sync_max;
#else
            u16 rot = p_wk->move[i].rot.rot + p_wk->cnt / p_wk->move[i].rot.sync_max;
#endif

            BattleRecorderBallCircle_Init(&p_wk->move[i].circle, &sc_ball_position_center, 15, 1, rot, rot + 0xf000,
                                          30);
            ClActor_SetObjMode(p_wk->cellActorWork[i], FALSE);
        }
        p_wk->cnt = 0;
        *p_sequence = BATTLE_RECORDER_BALL_RING_STEP_CONTRACT;
        // fallthrough
    case BATTLE_RECORDER_BALL_RING_STEP_CONTRACT:
        for (i = 6; i < BATTLE_RECORDER_BALL_NUMBER; i++) {
            BattleRecorderPoint now;
            ClActorPos pos;

            BattleRecorderBallCircle_Main(&p_wk->move[i].circle, &now, p_wk->cnt);
            pos.x = now.x;
            pos.y = now.y;
            ClActor_SetSurfacePos(p_wk->cellActorWork[i], &pos, p_wk->display);
        }
        if (p_wk->cnt++ > 60) {
            *p_sequence = BATTLE_RECORDER_BALL_RING_STEP_HIDE;
        }
        break;
    case BATTLE_RECORDER_BALL_RING_STEP_HIDE:
        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderBallEffect_Sequence_Wait);
        break;
    }
}

static void BattleRecorderBallCircle_Init(BattleRecorderBallCircle *p_wk, const BattleRecorderPoint *cp_center,
                                          u16 r_start, u16 r_end, u16 rot_start, u16 rot_end, s32 sync_max) {
    MI_CpuFill8(p_wk, 0, sizeof(BattleRecorderBallCircle));
    p_wk->r_start = r_start;
    p_wk->r_end = r_end;
    p_wk->rot_start = rot_start;
    p_wk->rot_end = rot_end;
    p_wk->sync_max = sync_max;
    p_wk->center = *cp_center;
    BattleRecorderBallCircle_Main(p_wk, &p_wk->now, 0);
}

static BOOL BattleRecorderBallCircle_Main(BattleRecorderBallCircle *p_wk, BattleRecorderPoint *p_now, int sync) {
    u16 rot_distance = p_wk->rot_end - p_wk->rot_start;
    s16 r_distance = p_wk->r_end - (s16)p_wk->r_start;
    s8 dir = r_distance / MATH_ABS(r_distance);
    u16 rot = p_wk->rot_start + rot_distance * sync / p_wk->sync_max;
    s32 r = p_wk->r_start + dir * (MATH_ABS(r_distance) * sync / p_wk->sync_max);

    if (r < 0) {
        r = 0;
    }
    p_wk->now.x = (FX_CosIdx(rot) * r) >> FX32_SHIFT;
    p_wk->now.y = (FX_SinIdx(rot) * r) >> FX32_SHIFT;
    p_wk->now.x += p_wk->center.x;
    p_wk->now.y += p_wk->center.y;
    if (p_now != NULL) {
        *p_now = p_wk->now;
    }
    return sync == p_wk->sync_max;
}

static void BattleRecorderBallRot_Init(BattleRecorderBallRot *p_wk, const BattleRecorderPoint *cp_center, u16 r,
                                       u16 rot, s32 sync_max) {
    MI_CpuFill8(p_wk, 0, sizeof(BattleRecorderBallRot));
    p_wk->center = *cp_center;
    p_wk->sync_max = sync_max;
    p_wk->r = r;
    p_wk->rot = rot;
    BattleRecorderBallRot_Main(p_wk, NULL, 0);
}

static BOOL BattleRecorderBallRot_Main(BattleRecorderBallRot *p_wk, BattleRecorderPoint *p_now, s32 sync) {
    u16 rot = p_wk->rot + 0xffff * sync / p_wk->sync_max;

    p_wk->now.x = (FX_CosIdx(rot) * p_wk->r) >> FX32_SHIFT;
    p_wk->now.y = (FX_SinIdx(rot) * p_wk->r) >> FX32_SHIFT;
    p_wk->now.x += p_wk->center.x;
    p_wk->now.y += p_wk->center.y;
    if (p_now != NULL) {
        *p_now = p_wk->now;
    }
    return sync == p_wk->sync_max;
}

static void BattleRecorderBallLine_Init(BattleRecorderBallLine *p_wk, const BattleRecorderPoint *cp_start,
                                        const BattleRecorderPoint *cp_end, s32 sync_start, s32 sync_max) {
    MI_CpuFill8(p_wk, 0, sizeof(BattleRecorderBallLine));
    p_wk->start = *cp_start;
    p_wk->end = *cp_end;
    p_wk->sync_max = sync_max;
    p_wk->sync_start = sync_start;
    BattleRecorderBallLine_Main(p_wk, NULL, 0);
}

static BOOL BattleRecorderBallLine_Main(BattleRecorderBallLine *p_wk, BattleRecorderPoint *p_now, s32 sync) {
    BOOL ret = FALSE;
    s32 now = sync - p_wk->sync_start;

    if (now < 0) {
        now = 0;
    }
    p_wk->now.x = p_wk->start.x + (p_wk->end.x - p_wk->start.x) * now / p_wk->sync_max;
    p_wk->now.y = p_wk->start.y + (p_wk->end.y - p_wk->start.y) * now / p_wk->sync_max;
    if (now >= p_wk->sync_max) {
        p_wk->now = p_wk->end;
        ret = TRUE;
    }
    if (p_now != NULL) {
        *p_now = p_wk->now;
    }
    return ret;
}

static void BattleRecorderBallFollow_Init(BattleRecorderBallFollow *p_wk, const BattleRecorderPoint *cp_target,
                                          const BattleRecorderPoint *cp_start, fx32 speed) {
    MI_CpuFill8(p_wk, 0, sizeof(BattleRecorderBallFollow));
    p_wk->target = cp_target;
    p_wk->x = FX32_CONST(cp_start->x);
    p_wk->y = FX32_CONST(cp_start->y);
    p_wk->z = 0;
    p_wk->speed = speed;
}

// Moves toward the target at the speed, and onto it once it is closer than a step. TRUE once it is on it
static BOOL BattleRecorderBallFollow_Main(BattleRecorderBallFollow *p_wk, BattleRecorderPoint *p_now) {
    VecFx32 dist;
    fx32 len;

    dist.x = FX32_CONST(p_wk->target->x) - p_wk->x;
    dist.y = FX32_CONST(p_wk->target->y) - p_wk->y;
    dist.z = 0;
    len = VEC_Mag(&dist);
    if (len != 0) {
        fx32 dx = FX_Div(FX_Mul(dist.x, p_wk->speed), len);
        fx32 dy = FX_Div(FX_Mul(dist.y, p_wk->speed), len);

        if (MATH_ABS(dist.x) > MATH_ABS(dx)) {
            p_wk->x += dx;
        } else {
            p_wk->x = FX32_CONST(p_wk->target->x);
        }
        if (MATH_ABS(dist.y) > MATH_ABS(dy)) {
            p_wk->y += dy;
        } else {
            p_wk->y = FX32_CONST(p_wk->target->y);
        }
    }
    if (p_now != NULL) {
        p_now->x = FX_Whole(p_wk->x);
        p_now->y = FX_Whole(p_wk->y);
    }
    return len == 0;
}
