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
    u16 clearColor;
    u16 frame;
    u32 positionType;
    BattleRecorderPoint pos;
};

#define BATTLE_RECORDER_LIST_HITTBL_MAX 10

typedef BOOL (*BattleRecorderListMoveFunction)(BattleRecorderList *work, s32 dir);
typedef BOOL (*BattleRecorderListIsMoveFunction)(BattleRecorderList *work);
typedef void (*BattleRecorderListDecideFunction)(BattleRecorderList *work);

struct BattleRecorderList {
    BattleRecorderListParam param;
    // The scroll arrows, then the sidebar's arrows
    CellActor *cellActorWork[4];
    BmpWindow *bmpWindow;
    // Set to 0 and never read
    u16 unused3C;
    u16 listMax;
    u16 cursor;
    u16 list;
    u16 lineMax;
    u32 select;
    s8 slide;
    u8 isSlide;
    BattleRecorderListMoveFunction moveFunction;
    BattleRecorderListIsMoveFunction ismoveFunction;
    BattleRecorderListDecideFunction decideFunction;
    TouchRect hittbl[BATTLE_RECORDER_LIST_HITTBL_MAX];
    BOOL isHold;
    u16 holdY;
    GFLBitmap *bmp[];
};

#define BATTLE_RECORDER_PROFILE_MESSAGE_WINDOW_MAX 7

struct BattleRecorderProfile {
    BattleRecorderMessageWindow *msgwin[BATTLE_RECORDER_PROFILE_MESSAGE_WINDOW_MAX];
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
    BattleRecorderSequenceFunction sequenceFunction;
    u32 seq;
    void *workAddress;
    u32 unusedC;
};

// The motions of a ball: around a circle as its radius changes, around a circle, along a line, or after another
// point
typedef struct {
    BattleRecorderPoint center;
    BattleRecorderPoint now;
    u16 rStart;
    s16 rEnd;
    u16 rotStart;
    u16 rotEnd;
    int syncMax;
} BattleRecorderBallCircle;

typedef struct {
    BattleRecorderPoint center;
    BattleRecorderPoint now;
    u16 r;
    u16 rot;
    s32 syncMax;
} BattleRecorderBallRot;

typedef struct {
    BattleRecorderPoint start;
    BattleRecorderPoint end;
    BattleRecorderPoint now;
    s32 syncStart;
    s32 syncMax;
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
    const BattleRecorderPoint *follow;
    u32 display;
    BattleRecorderSequence *seq;
    BattleRecorderResource *res;
    BattleRecorderBallMove move[BATTLE_RECORDER_BALL_NUMBER];
    BattleRecorderPoint ball[BATTLE_RECORDER_BALL_NUMBER];
    CellActor *cellActorWork[BATTLE_RECORDER_BALL_NUMBER];
    s32 cnt;
    BOOL isEnd;
    // Never read or written
    u32 unused230;
    BOOL isMoveEnd[BATTLE_RECORDER_BALL_NUMBER];
};

static void BattleRecorderMessageWindow_GetPrintPosition(u32 type, const BattleRecorderPoint *position, GFLBitmap *bmp,
                                                         const StringBuf *str, Font *font,
                                                         BattleRecorderPoint *p_position);
static void BattleRecorderList_WriteCore(BattleRecorderList *work, u16 list);
static s32 BattleRecorderList_GetSlide(BattleRecorderList *work);
static void BattleRecorderList_BlitBmp(GFLBitmap *src, GFLBitmap *dst, u16 srcX, u16 srcY, u16 dstX, u16 dstY, u16 w,
                                       u16 h);
static BOOL BattleRecorderList_Move_Touch(BattleRecorderList *work, s32 dir);
static BOOL BattleRecorderList_Move_Cursor(BattleRecorderList *work, s32 dir);
static BOOL BattleRecorderList_IsMove_Touch(BattleRecorderList *work);
static BOOL BattleRecorderList_IsMove_Cursor(BattleRecorderList *work);
static void BattleRecorderList_Decide_Touch(BattleRecorderList *work);
static void BattleRecorderList_Decide_Cursor(BattleRecorderList *work);
static void BattleRecorderBallEffect_Sequence_Wait(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                   void *workAddress);
static void BattleRecorderBallEffect_Sequence_Spread(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                     void *workAddress);
static void BattleRecorderBallEffect_Sequence_Line(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                   void *workAddress);
static void BattleRecorderBallEffect_Sequence_LineRot(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                      void *workAddress);
static void BattleRecorderBallEffect_Sequence_Rot(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                  void *workAddress);
static void BattleRecorderBallEffect_Sequence_RotSmall(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                       void *workAddress);
static void BattleRecorderBallEffect_Sequence_Stop(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                   void *workAddress);
static void BattleRecorderBallEffect_Sequence_Touch(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                    void *workAddress);
static void BattleRecorderBallEffect_Sequence_Ring(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                   void *workAddress);
static void BattleRecorderBallCircle_Init(BattleRecorderBallCircle *work, const BattleRecorderPoint *center, u16 rStart,
                                          u16 rEnd, u16 rotStart, u16 rotEnd, s32 syncMax);
static BOOL BattleRecorderBallCircle_Main(BattleRecorderBallCircle *work, BattleRecorderPoint *current, int sync);
static void BattleRecorderBallRot_Init(BattleRecorderBallRot *work, const BattleRecorderPoint *center, u16 r, u16 rot,
                                       s32 syncMax);
static BOOL BattleRecorderBallRot_Main(BattleRecorderBallRot *work, BattleRecorderPoint *current, s32 sync);
static void BattleRecorderBallLine_Init(BattleRecorderBallLine *work, const BattleRecorderPoint *start,
                                        const BattleRecorderPoint *end, s32 syncStart, s32 syncMax);
static BOOL BattleRecorderBallLine_Main(BattleRecorderBallLine *work, BattleRecorderPoint *current, s32 sync);
static void BattleRecorderBallFollow_Init(BattleRecorderBallFollow *work, const BattleRecorderPoint *target,
                                          const BattleRecorderPoint *start, fx32 speed);
static BOOL BattleRecorderBallFollow_Main(BattleRecorderBallFollow *work, BattleRecorderPoint *current);

// Where the balls of the effects start and end. Four objects, declared in an order that MWCC's size sort lays out
// as the ROM has them: top, center, above, below
static const BattleRecorderPoint sBallPositionCenter = { 128, 96 };
static const BattleRecorderPoint scBallPositionAbove = { 128, -16 };
static const BattleRecorderPoint sBallPositionTop = { 128, 16 };
static const BattleRecorderPoint sBallPositionBelow = { 128, 216 };

// The scroll areas at the sides of a list
static const TouchRect sSlideRect[] = {
    { 8, 128, 8, 32 },
    { 8, 128, 224, 248 },
    { TOUCH_RECT_END, TOUCH_RECT_END, TOUCH_RECT_END, TOUCH_RECT_END },
};

// The palette of each trainer appearance of the Union Room
static const u8 sUnionPalette[16] = { 2, 3, 6, 5, 4, 5, 2, 0, 1, 3, 6, 5, 4, 7, 7, 0 };

// Where the cursor's balls circle, for each row of a cursor list
static const BattleRecorderPoint sCursorPosition[] = {
    { 24, 76 }, { 24, 100 }, { 24, 124 }, { 24, 148 }, { 24, 172 },
};

static const BattleRecorderProfileMessageWindowData
    sProfileMessageWindow[BATTLE_RECORDER_PROFILE_MESSAGE_WINDOW_MAX] = {
        { 7, 4, 18, 2, 14 },  { 17, 8, 11, 4, 16 }, { 4, 11, 12, 2, 17 }, { 3, 13, 25, 2, 23 },
        { 3, 15, 25, 2, 24 }, { 4, 17, 11, 2, 18 }, { 3, 19, 26, 4, 0 },
    };

// Shows the scroll arrows of the directions the list can still scroll in
static inline void BattleRecorderList_UpdateArrow(BattleRecorderList *work) {
    if (work->isSlide) {
        if (work->list == 0) {
            CellActor_SetVisible(work->cellActorWork[0], FALSE);
        } else {
            CellActor_SetVisible(work->cellActorWork[0], TRUE);
        }
        if (work->list + work->lineMax == work->param.listMax) {
            CellActor_SetVisible(work->cellActorWork[1], FALSE);
        } else {
            CellActor_SetVisible(work->cellActorWork[1], TRUE);
        }
    }
}

BattleRecorderMessageWindow *BattleRecorderMessageWindow_Init(u16 frame, u8 x, u8 y, u8 w, u8 h, u8 plt,
                                                              PrintQueue *que, HeapID heapId) {
    BattleRecorderMessageWindow *work =
        GFL_HeapAllocate(heapId, sizeof(BattleRecorderMessageWindow), FALSE, "br_util.c", 95);

    MI_CpuFill8(work, 0, sizeof(BattleRecorderMessageWindow));
    work->clearColor = 0;
    work->que = que;
    work->frame = frame;
    work->str = GFL_StringBufCreate(255, heapId);
    work->bmpWindow = BmpWindow_CreateDynamic(frame, x, y, w, h, plt, TRUE);
    PrintWindow_Init(&work->print, work->bmpWindow);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->bmpWindow), work->clearColor);
    BmpWindow_TransferNow(work->bmpWindow);
    return work;
}

void BattleRecorderMessageWindow_Exit(BattleRecorderMessageWindow *work) {
    BmpWindow_ClearScreen(work->bmpWindow);
    BmpWindow_Free(work->bmpWindow);
    GFL_StringBufFree(work->str);
    GFL_HeapFree(work);
}

void BattleRecorderMessageWindow_Print(BattleRecorderMessageWindow *work, MessageData *msg, u32 stringID, Font *font,
                                       u16 color) {
    BattleRecorderPoint pos;

    GFL_BitmapFill(BmpWindow_GetBitmap(work->bmpWindow), work->clearColor);
    GFL_MessageDataLoadStringBuffer(msg, stringID, work->str);
    BattleRecorderMessageWindow_GetPrintPosition(work->positionType, &work->pos, BmpWindow_GetBitmap(work->bmpWindow),
                                                 work->str, font, &pos);
    PrintWindow_Print(&work->print, work->que, pos.x, pos.y, work->str, font, color);
}

void BattleRecorderMessageWindow_PrintBuf(BattleRecorderMessageWindow *work, const StringBuf *str, Font *font,
                                          u16 color) {
    BattleRecorderPoint pos;

    GFL_BitmapFill(BmpWindow_GetBitmap(work->bmpWindow), work->clearColor);
    GFL_StringBufCopy(work->str, str);
    BattleRecorderMessageWindow_GetPrintPosition(work->positionType, &work->pos, BmpWindow_GetBitmap(work->bmpWindow),
                                                 work->str, font, &pos);
    PrintWindow_Print(&work->print, work->que, pos.x, pos.y, work->str, font, color);
}

BOOL BattleRecorderMessageWindow_Main(BattleRecorderMessageWindow *work) {
    PrintWindow_Flush(&work->print, work->que);
    return work->print.flushPending == FALSE;
}

void BattleRecorderMessageWindow_SetPosition(BattleRecorderMessageWindow *work, s32 x, s32 y, u32 type) {
    work->positionType = type;
    work->pos.x = x;
    work->pos.y = y;
}

static void BattleRecorderMessageWindow_GetPrintPosition(u32 type, const BattleRecorderPoint *position, GFLBitmap *bmp,
                                                         const StringBuf *str, Font *font,
                                                         BattleRecorderPoint *p_position) {
    switch (type) {
    case BATTLE_RECORDER_MESSAGE_WINDOW_POSITION_ABSOLUTE:
        *p_position = *position;
        break;
    case BATTLE_RECORDER_MESSAGE_WINDOW_POSITION_WH_CENTER: {
        u32 x = GFL_BitmapGetWidth(bmp) / 2;
        u32 y = GFL_BitmapGetHeight(bmp) / 2;

        x -= GFL_FontGetBlockWidth(str, font, 0) / 2;
        y -= GFL_FontGetBlockHeight(str, font) / 2;
        p_position->x = x + position->x;
        p_position->y = y + position->y;
        break;
    }
    }
}

// NitroSDK's MATH_IMin, which nitro/math.h doesn't have yet
static inline int MATH_IMin(int a, int b) {
    return (a <= b) ? a : b;
}

BattleRecorderList *BattleRecorderList_Init(const BattleRecorderListParam *param, HeapID heapId) {
    BattleRecorderList *work;
    u32 size = sizeof(BattleRecorderList) + sizeof(GFLBitmap *) * param->listMax;
    int i;

    work = GFL_HeapAllocate(heapId, size, FALSE, "br_util.c", 417);
    MI_CpuFill8(work, 0, size);
    work->param = *param;
    work->unused3C = 0;
    work->listMax = param->listMax;
    work->lineMax = param->h / param->stringLine;
    work->lineMax = MATH_IMin(work->lineMax, param->listMax);
    if (param->pos != NULL) {
        work->list = param->pos->list;
        work->cursor = param->pos->cursor;
    }

    if (work->param.type == BATTLE_RECORDER_LIST_TYPE_TOUCH) {
        for (i = 0; i < work->lineMax; i++) {
            // GFL_ASSERT written out: the game prints the names this code had before, for
            // BATTLE_RECORDER_LIST_HITTBL_MAX (BR_LIST_HITTBL_MAX)
            if (!(i < BATTLE_RECORDER_LIST_HITTBL_MAX)) {
                GFL_DebugAssertFail("", 0, "i < BR_LIST_HITTBL_MAX");
            }
            work->hittbl[i].left = work->param.x * 8;
            work->hittbl[i].top = (work->param.y + i * work->param.stringLine) * 8;
            work->hittbl[i].right = (work->param.x + work->param.w) * 8;
            work->hittbl[i].bottom = (work->param.y + (i + 1) * work->param.stringLine) * 8;
        }
        // GFL_ASSERT written out: the game prints the names this code had before, for BATTLE_RECORDER_LIST_HITTBL_MAX
        // (BR_LIST_HITTBL_MAX)
        if (!(i < BATTLE_RECORDER_LIST_HITTBL_MAX)) {
            GFL_DebugAssertFail("", 0, "i < BR_LIST_HITTBL_MAX");
        }
        work->hittbl[i].left = TOUCH_RECT_END;
        work->hittbl[i].top = TOUCH_RECT_END;
        work->hittbl[i].right = TOUCH_RECT_END;
        work->hittbl[i].bottom = TOUCH_RECT_END;
        work->moveFunction = BattleRecorderList_Move_Touch;
        work->ismoveFunction = BattleRecorderList_IsMove_Touch;
        work->decideFunction = BattleRecorderList_Decide_Touch;
    } else if (work->param.type == BATTLE_RECORDER_LIST_TYPE_CURSOR) {
        work->moveFunction = BattleRecorderList_Move_Cursor;
        work->ismoveFunction = BattleRecorderList_IsMove_Cursor;
        work->decideFunction = BattleRecorderList_Decide_Cursor;
        if (work->param.ballCursor != NULL) {
            BattleRecorderBallEffect_Start(work->param.ballCursor, BATTLE_RECORDER_BALL_EFFECT_ROT_SMALL,
                                           &sCursorPosition[work->cursor]);
        }
    }

    work->bmpWindow = BmpWindow_CreateDynamic(param->frame, param->x, param->y, param->w, param->h, param->plt, TRUE);
    BmpWindow_FlushMap(work->bmpWindow);
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(work->bmpWindow));

    {
        CellActorSetup setup;
        BattleRecorderResourceObjData obj;
        u32 display;
        BOOL ret;

        MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
        if (param->frame < BGSYS_BG_SUB) {
            BattleRecorderResource_LoadOBJ(work->param.res, BATTLE_RECORDER_RESOURCE_OBJ_SCROLL_ARROW_M, heapId);
            ret = BattleRecorderResource_GetObjData(work->param.res, BATTLE_RECORDER_RESOURCE_OBJ_SCROLL_ARROW_M, &obj);
            GFL_ASSERT(ret);
            display = CELL_ACTOR_SURFACE_MAIN;
        } else {
            BattleRecorderResource_LoadOBJ(work->param.res, BATTLE_RECORDER_RESOURCE_OBJ_SCROLL_ARROW_S, heapId);
            ret = BattleRecorderResource_GetObjData(work->param.res, BATTLE_RECORDER_RESOURCE_OBJ_SCROLL_ARROW_S, &obj);
            GFL_ASSERT(ret);
            display = CELL_ACTOR_SURFACE_SUB;
        }
        setup.x = 128;
        setup.priority = 0;
        for (i = 0; i < 2; i++) {
            if (param->type == BATTLE_RECORDER_LIST_TYPE_TOUCH) {
                setup.y = i == 0 ? 16 : 128;
            } else {
                setup.y = i == 0 ? 64 : 184;
            }
            setup.sequence = i;
            work->cellActorWork[i] =
                CellActor_Create(param->unit, obj.character, obj.plt, obj.cell, &setup, display, heapId);
            CellActor_SetAutoAnim(work->cellActorWork[i], TRUE);
            CellActor_SetObjMode(work->cellActorWork[i], TRUE);
        }
        CellActor_SetVisible(work->cellActorWork[0], FALSE);
    }
    {
        CellActorSetup setup;
        BattleRecorderResourceObjData obj;
        BOOL ret;

        MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
        setup.y = 72;
        setup.sequence = 5;
        setup.priority = 0;
        ret = BattleRecorderResource_GetObjData(work->param.res, BATTLE_RECORDER_RESOURCE_OBJ_CONTROLS_S, &obj);
        GFL_ASSERT(ret);
        for (i = 2; i < 4; i++) {
            setup.x = i == 2 ? 24 : 232;
            work->cellActorWork[i] = CellActor_Create(work->param.unit, obj.character, obj.plt, obj.cell, &setup,
                                                      CELL_ACTOR_SURFACE_SUB, heapId);
            CellActor_SetObjMode(work->cellActorWork[i], TRUE);
        }
    }
    {
        Font *font = BattleRecorderResource_GetFont(work->param.res);

        for (i = 0; i < work->param.listMax; i++) {
            const StringBuf *str = work->param.list[i].str;

            if (str != NULL) {
                work->bmp[i] = GFL_BitmapCreate(work->param.w, work->param.stringLine, 0x20, heapId);
                GFL_BitmapFill(work->bmp[i], 0);
                GFL_TextRendererDrawToBitmapEx(work->bmp[i], 0, 0, str, font, 0x3da0);
            }
        }
    }
    BattleRecorderList_WriteCore(work, work->list);

    if (param->listMax < work->lineMax) {
        work->isSlide = FALSE;
        CellActor_SetVisible(work->cellActorWork[0], FALSE);
        CellActor_SetVisible(work->cellActorWork[1], FALSE);
    } else {
        work->isSlide = TRUE;
        BattleRecorderList_UpdateArrow(work);
    }

    if (BattleRecorderList_IsMove(work)) {
        for (i = 2; i < 4; i++) {
            CellActor_SetAutoAnim(work->cellActorWork[i], TRUE);
        }
    }
    return work;
}

void BattleRecorderList_Exit(BattleRecorderList *work) {
    int i;

    if (work->param.ballCursor != NULL) {
        BattleRecorderBallEffect_Start(work->param.ballCursor, BATTLE_RECORDER_BALL_EFFECT_NONE, NULL);
    }
    for (i = 0; i < 4; i++) {
        CellActor_Delete(work->cellActorWork[i]);
    }
    for (i = 0; i < work->param.listMax; i++) {
        if (work->bmp[i] != NULL && work->param.list[i].str != NULL) {
            GFL_BitmapFree(work->bmp[i]);
        }
    }
    BmpWindow_ClearScreen(work->bmpWindow);
    BmpWindow_Free(work->bmpWindow);
    if (work->param.frame < BGSYS_BG_SUB) {
        BattleRecorderResource_UnloadOBJ(work->param.res, BATTLE_RECORDER_RESOURCE_OBJ_SCROLL_ARROW_M);
    } else {
        BattleRecorderResource_UnloadOBJ(work->param.res, BATTLE_RECORDER_RESOURCE_OBJ_SCROLL_ARROW_S);
    }
    if (work->param.pos != NULL) {
        work->param.pos->list = work->list;
        work->param.pos->cursor = work->cursor;
    }
    GFL_HeapFree(work);
}

void BattleRecorderList_Main(BattleRecorderList *work) {
    if (BattleRecorderList_IsMove(work)) {
        work->slide = BattleRecorderList_GetSlide(work);
        if (work->slide != 0) {
            if (work->moveFunction(work, work->slide)) {
                if (!GFL_SoundIsPlaying(0x6fe)) {
                    GFL_SoundSEPlay(0x6fe);
                }
                BattleRecorderList_WriteCore(work, work->list);
            }
            BattleRecorderList_UpdateArrow(work);
        }
    }
    work->decideFunction(work);
}

BOOL BattleRecorderList_IsMove(BattleRecorderList *work) {
    return work->ismoveFunction(work);
}

u32 BattleRecorderList_GetSelect(const BattleRecorderList *work) {
    return work->select;
}

void BattleRecorderList_SetBmp(BattleRecorderList *work, u32 idx, GFLBitmap *bmp) {
    // GFL_ASSERT written out: the game prints the names this code had before, for p_work (p_wk)
    if (!(idx < work->param.listMax)) {
        GFL_DebugAssertFail("", 0, "idx < p_wk->param.list_max");
    }
    // GFL_ASSERT written out: the game prints the names this code had before, for p_work (p_wk)
    if (!(work->param.list[idx].str == NULL)) {
        GFL_DebugAssertFail("", 0, "p_wk->param.cp_list[idx].str == NULL");
    }
    work->bmp[idx] = bmp;
}

GFLBitmap *BattleRecorderList_GetBmp(const BattleRecorderList *work, u32 idx) {
    // GFL_ASSERT written out: the game prints the names this code had before, for cp_work (cp_wk)
    if (!(idx < work->param.listMax)) {
        GFL_DebugAssertFail("", 0, "idx < cp_wk->param.list_max");
    }
    return work->bmp[idx];
}

u32 BattleRecorderList_GetParam(const BattleRecorderList *work, u32 paramID) {
    switch (paramID) {
    case BATTLE_RECORDER_LIST_PARAM_CURSOR:
        return work->cursor;
    case BATTLE_RECORDER_LIST_PARAM_LIST:
        return work->list;
    case BATTLE_RECORDER_LIST_PARAM_SLIDE:
        return work->slide;
    case BATTLE_RECORDER_LIST_PARAM_LISTMAX:
        return work->param.listMax;
    default:
        GFL_ASSERT(0);
        return 0;
    }
}

void BattleRecorderList_Write(BattleRecorderList *work) {
    BattleRecorderList_WriteCore(work, work->list);
}

static void BattleRecorderList_WriteCore(BattleRecorderList *work, u16 list) {
    int i;

    GFL_BitmapFill(BmpWindow_GetBitmap(work->bmpWindow), 0);
    for (i = list; i < list + work->lineMax; i++) {
        if (i < work->param.listMax && work->bmp[i] != NULL) {
            BattleRecorderList_BlitBmp(work->bmp[i], BmpWindow_GetBitmap(work->bmpWindow), 0, 0, 0,
                                       (i - list) * work->param.stringLine, work->param.w, work->param.stringLine);
        }
    }
    BmpWindow_FlushChar(work->bmpWindow);
}

// The direction the list is dragged in, a step each time the touch moves 8 pixels
static s32 BattleRecorderList_GetSlide(BattleRecorderList *work) {
    s32 ret = 0;

    if (GFL_HIDGetTouchHeldRect(sSlideRect) != TOUCH_RECT_NONE) {
        u32 x, y;

        GFL_HIDGetTouchHeldPoint(&x, &y);
        if (!work->isHold) {
            work->isHold = TRUE;
            work->holdY = y;
        } else {
            s32 distance = y - work->holdY;

            if (MATH_ABS(distance) > 8) {
                if (distance < 0) {
                    ret = -1;
                } else {
                    ret = 1;
                }
                work->holdY = y;
            }
        }
    } else if (work->isHold) {
        work->isHold = FALSE;
    }
    return ret;
}

// Copies whole rows of characters from one bitmap to another of the same width
static void BattleRecorderList_BlitBmp(GFLBitmap *src, GFLBitmap *dst, u16 srcX, u16 srcY, u16 dstX, u16 dstY, u16 w,
                                       u16 h) {
    u8 *p_src = GFL_BitmapGetPixelData(src);
    u8 *p_dst = GFL_BitmapGetPixelData(dst);

    MIi_CpuCopy32(p_src + (w * srcY + srcX) * 0x20, p_dst + (w * dstY + dstX) * 0x20, w * h * 0x20);
}

static BOOL BattleRecorderList_Move_Touch(BattleRecorderList *work, s32 dir) {
    if (work->list != 0 && dir == -1) {
        work->list += dir;
        return TRUE;
    }
    if (work->list + work->lineMax < work->param.listMax && dir == 1) {
        work->list += dir;
        return TRUE;
    }
    return FALSE;
}

// The cursor moves to the middle row, then the list scrolls under it
static BOOL BattleRecorderList_Move_Cursor(BattleRecorderList *work, s32 dir) {
    BOOL ret = FALSE;
    int line = work->lineMax;
    int center = (line - 1) / 2 + (line - 1) % 2;

    if (dir > 0) {
        if (center == work->cursor && work->list + line < work->param.listMax) {
            work->list += dir;
            ret = TRUE;
        } else if (work->list + work->cursor < work->param.listMax - 1) {
            work->cursor += dir;
            ret = TRUE;
        }
    } else if (dir < 0) {
        if (center == work->cursor && work->list != 0) {
            work->list += dir;
            ret = TRUE;
        } else if (work->cursor != 0) {
            work->cursor += dir;
            ret = TRUE;
        }
    }

    if (ret && work->param.ballCursor != NULL) {
        BattleRecorderBallEffect_Start(work->param.ballCursor, BATTLE_RECORDER_BALL_EFFECT_ROT_SMALL,
                                       &sCursorPosition[work->cursor]);
    }
    return ret;
}

static BOOL BattleRecorderList_IsMove_Touch(BattleRecorderList *work) {
    return work->param.listMax >= work->lineMax;
}

static BOOL BattleRecorderList_IsMove_Cursor(BattleRecorderList *work) {
    return work->param.listMax > 1;
}

static void BattleRecorderList_Decide_Touch(BattleRecorderList *work) {
    s32 trg;

    work->select = BATTLE_RECORDER_LIST_SELECT_NONE;
    trg = GFL_HIDGetTouchPressedRect(work->hittbl);
    if (trg != TOUCH_RECT_NONE) {
        if (work->param.ballDecide != NULL) {
            u32 x, y;
            BattleRecorderPoint pos;

            GFL_HIDGetTouchPressedPoint(&x, &y);
            pos.x = x;
            pos.y = y;
            BattleRecorderBallEffect_Start(work->param.ballDecide, BATTLE_RECORDER_BALL_EFFECT_SPREAD, &pos);
        }
        GFL_SoundSEPlay(0x703);
        work->select = work->param.list[trg + work->list].param;
    }
}

static void BattleRecorderList_Decide_Cursor(BattleRecorderList *work) {
    work->select = work->param.list[work->cursor + work->list].param;
}

BattleRecorderMessageWindow *BattleRecorderText_Init(BattleRecorderResource *res, PrintQueue *que, HeapID heapId) {
    BattleRecorderMessageWindow *work;

    BattleRecorderResource_LoadBG(res, BATTLE_RECORDER_RESOURCE_BG_TEXT, heapId);
    work = BattleRecorderMessageWindow_Init(0, 1, 19, 30, 4, 2, que, heapId);
    work->clearColor = 12;
    return work;
}

void BattleRecorderText_Exit(BattleRecorderMessageWindow *work, BattleRecorderResource *res) {
    BattleRecorderMessageWindow_Exit(work);
    BattleRecorderResource_UnloadBG(res, BATTLE_RECORDER_RESOURCE_BG_TEXT);
}

void BattleRecorderText_Print(BattleRecorderMessageWindow *work, BattleRecorderResource *res, u32 messageID) {
    Font *font = BattleRecorderResource_GetFont(res);

    BattleRecorderMessageWindow_Print(work, BattleRecorderResource_GetMessageData(res), messageID, font, 0x3dac);
}

void BattleRecorderText_PrintBuf(BattleRecorderMessageWindow *work, BattleRecorderResource *res, const StringBuf *str) {
    BattleRecorderMessageWindow_PrintBuf(work, str, BattleRecorderResource_GetFont(res), 0x3dac);
}

BOOL BattleRecorderText_Main(BattleRecorderMessageWindow *work) {
    return BattleRecorderMessageWindow_Main(work);
}

enum {
    BATTLE_RECORDER_PROFILE_WINDOW_NAME = 0,
    BATTLE_RECORDER_PROFILE_WINDOW_BIRTH_MONTH = 1,
    BATTLE_RECORDER_PROFILE_WINDOW_COUNTRY = 3,
    BATTLE_RECORDER_PROFILE_WINDOW_REGION = 4,
    BATTLE_RECORDER_PROFILE_WINDOW_INTRODUCTION = 6,
};

BattleRecorderProfile *BattleRecorderProfile_Init(GdsProfile *profile, BattleRecorderResource *res, CellActorUnit *unit,
                                                  PrintQueue *que, u32 type, HeapID heapId) {
    BattleRecorderProfile *work;
    Font *font;
    int i;
    MessageData *msg;
    WordSet *wordSet;

    work = GFL_HeapAllocate(heapId, sizeof(BattleRecorderProfile), FALSE, "br_util.c", 1345);
    MI_CpuFill8(work, 0, sizeof(BattleRecorderProfile));
    work->res = res;
    font = BattleRecorderResource_GetFont(res);
    work->easyChat = EasyChatDraw_Create(unit, CELL_ACTOR_VRAM_MAIN, que, font, 7, 1, heapId);
    EasyChatDraw_SetObjMode(work->easyChat, 0, TRUE);
    BattleRecorderResource_LoadBG(work->res, BATTLE_RECORDER_RESOURCE_BG_PROFILE, heapId);
    msg = BattleRecorderResource_GetMessageData(res);
    wordSet = BattleRecorderResource_GetWordSet(res);

    for (i = 0; i < BATTLE_RECORDER_PROFILE_MESSAGE_WINDOW_MAX; i++) {
        const BattleRecorderProfileMessageWindowData *data = &sProfileMessageWindow[i];
        BOOL isPrint;
        StringBuf *str;
        StringBuf *src;

        work->msgwin[i] = BattleRecorderMessageWindow_Init(1, data->x, data->y, data->w, data->h, 14, que, heapId);
        BattleRecorderMessageWindow_SetPosition(work->msgwin[i], 0, 1,
                                                BATTLE_RECORDER_MESSAGE_WINDOW_POSITION_ABSOLUTE);
        isPrint = TRUE;

        switch (i) {
        case BATTLE_RECORDER_PROFILE_WINDOW_NAME: {
            StringBuf *name;

            str = GFL_StringBufCreate(128, heapId);
            name = GdsProfile_CreateNameStringBuf(profile, heapId);
            src = GFL_MessageDataLoadStringBufferNew(msg, data->messageID);
            GFL_WordSetSetStringBuffer(wordSet, 0, name, GdsProfile_GetSex(profile), TRUE, 2);
            GFL_WordSetFormatStringBuffer(wordSet, str, src);
            GFL_StringBufFree(name);
            GFL_StringBufFree(src);
            break;
        }
        case BATTLE_RECORDER_PROFILE_WINDOW_BIRTH_MONTH: {
            u32 month = GdsProfile_GetBirthMonth(profile);

            str = GFL_StringBufCreate(128, heapId);
            src = GFL_MessageDataLoadStringBufferNew(msg, data->messageID);
            loadMonthToStringBuffer(wordSet, 0, month);
            GFL_WordSetFormatStringBuffer(wordSet, str, src);
            GFL_StringBufFree(src);
            break;
        }
        case BATTLE_RECORDER_PROFILE_WINDOW_COUNTRY: {
            u32 country = GdsProfile_GetCountry(profile);

            str = GFL_StringBufCreate(128, heapId);
            src = GFL_MessageDataLoadStringBufferNew(msg, data->messageID);
            loadCountryToStringBuffer(wordSet, 0, country);
            GFL_WordSetFormatStringBuffer(wordSet, str, src);
            GFL_StringBufFree(src);
            BattleRecorderMessageWindow_SetPosition(work->msgwin[i], 8, 1,
                                                    BATTLE_RECORDER_MESSAGE_WINDOW_POSITION_ABSOLUTE);
            break;
        }
        case BATTLE_RECORDER_PROFILE_WINDOW_REGION: {
            u32 country = GdsProfile_GetCountry(profile);
            u32 area = GdsProfile_GetRegion(profile);

            str = GFL_StringBufCreate(128, heapId);
            src = GFL_MessageDataLoadStringBufferNew(msg, data->messageID);
            loadCountryAreaToStringBuffer(wordSet, 0, country, area);
            GFL_WordSetFormatStringBuffer(wordSet, str, src);
            GFL_StringBufFree(src);
            BattleRecorderMessageWindow_SetPosition(work->msgwin[i], 8, 1,
                                                    BATTLE_RECORDER_MESSAGE_WINDOW_POSITION_ABSOLUTE);
            break;
        }
        case BATTLE_RECORDER_PROFILE_WINDOW_INTRODUCTION: {
            EasyChatData easyChat;

            src = GdsProfile_GetIntroduction(profile, &easyChat, heapId);
            if (src != NULL) {
                str = GFL_StringBufClone(src, heapId);
                GFL_StringBufFree(src);
                BattleRecorderMessageWindow_SetPosition(work->msgwin[i], 8, 1,
                                                        BATTLE_RECORDER_MESSAGE_WINDOW_POSITION_ABSOLUTE);
            } else {
                EasyChatDrawPosition pos = { 8, 0 };

                EasyChatDraw_SetBackColor(work->easyChat, 0);
                EasyChatDraw_SetColor(work->easyChat, 0x3da0);
                EasyChatDraw_PrintEx(work->easyChat, work->msgwin[i]->bmpWindow, &easyChat, 0, &pos);
                isPrint = FALSE;
            }
            break;
        }
        default:
            str = GFL_MessageDataLoadStringBufferNew(msg, data->messageID);
            break;
        }

        if (isPrint) {
            BattleRecorderMessageWindow_PrintBuf(work->msgwin[i], str, font, 0x3da0);
            GFL_StringBufFree(str);
        }
    }

    {
        BOOL egg = GdsProfile_IsEgg(profile);
        int species = GdsProfile_GetSpecies(profile);
        int form = GdsProfile_GetForm(profile);
        int gender = GdsProfile_GetGender(profile);

        if (species != 0) {
            ArcTool *handle = GFL_ArcSystemCreateFileHandle(7, HEAPID_TAIL(heapId));
            CellActorSetup setup;

            work->pokemonIconPlt = CellActorSystem_LoadPlttEx(handle, PokemonIcon_GetPaletteFile(),
                                                              CELL_ACTOR_VRAM_MAIN, 0x80, HEAPID_TAIL(heapId));
            work->pokemonIconCel = CellActorSystem_LoadCellAnims(handle, PokemonIcon_GetCellFile_Main(),
                                                                 getOBJTileMapping_MainEng(), HEAPID_TAIL(heapId));
            work->pokemonIconCharacter =
                CellActorSystem_LoadChars(handle, PokemonParty_GetIconIndex(species, form, gender, egg), FALSE,
                                          CELL_ACTOR_VRAM_MAIN, HEAPID_TAIL(heapId));
            GFL_ArcToolFree(handle);

            MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
            setup.x = 75;
            setup.y = 64;
            setup.sequence = 1;
            work->pokemonIcon = CellActor_Create(unit, work->pokemonIconCharacter, work->pokemonIconPlt,
                                                 work->pokemonIconCel, &setup, CELL_ACTOR_SURFACE_MAIN, heapId);
            CellActor_SetPalette(work->pokemonIcon, PokemonIcon_GetPalette(species, form, gender, egg), 0);
            CellActor_SetObjMode(work->pokemonIcon, TRUE);
        }
    }

    switch (type) {
    case BATTLE_RECORDER_PROFILE_TYPE_TRAINER: {
        u32 cel, character, plt, anm;
        ArcTool *handle;

        if (GdsProfile_GetSex(profile) == GENDER_MALE) {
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
        work->trainerPlt = CellActorSystem_LoadPlttRange(handle, plt, CELL_ACTOR_VRAM_MAIN, 0x1a0, 0, 1, heapId);
        work->trainerCel = CellActorSystem_LoadCellAnims(handle, cel, anm, heapId);
        work->trainerCharacter = CellActorSystem_LoadChars(handle, character, FALSE, CELL_ACTOR_VRAM_MAIN, heapId);
        GFL_ArcToolFree(handle);
        break;
    }
    case BATTLE_RECORDER_PROFILE_TYPE_UNION: {
        u32 view = GdsProfile_GetUnionView(profile);
        ArcTool *handle = GFL_ArcSystemCreateFileHandle(ARCID_WIFI_UNIONCHAR, HEAPID_TAIL(heapId));

        work->trainerPlt =
            CellActorSystem_LoadPlttRange(handle, 0, CELL_ACTOR_VRAM_MAIN, 0x1a0, sUnionPalette[view], 1, heapId);
        work->trainerCel = CellActorSystem_LoadCellAnims(handle, 65, 66, heapId);
        work->trainerCharacter = CellActorSystem_LoadChars(handle, view + 49, FALSE, CELL_ACTOR_VRAM_MAIN, heapId);
        GFL_ArcToolFree(handle);
        break;
    }
    }

    {
        CellActorSetup setup;

        MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
        setup.x = 48;
        setup.y = 64;
        work->trainer = CellActor_Create(unit, work->trainerCharacter, work->trainerPlt, work->trainerCel, &setup,
                                         CELL_ACTOR_SURFACE_MAIN, heapId);
        CellActor_SetPalette(work->trainer, 0, 1);
        CellActor_SetObjMode(work->trainer, TRUE);
    }
    return work;
}

void BattleRecorderProfile_Exit(BattleRecorderProfile *work) {
    int i;

    if (work->trainer != NULL) {
        CellActor_Delete(work->trainer);
        CellActorSystem_FreePltt(work->trainerPlt);
        CellActorSystem_FreeChars(work->trainerCharacter);
        CellActorSystem_FreeCellAnims(work->trainerCel);
    }
    if (work->pokemonIcon != NULL) {
        CellActor_Delete(work->pokemonIcon);
        CellActorSystem_FreePltt(work->pokemonIconPlt);
        CellActorSystem_FreeChars(work->pokemonIconCharacter);
        CellActorSystem_FreeCellAnims(work->pokemonIconCel);
    }
    for (i = 0; i < BATTLE_RECORDER_PROFILE_MESSAGE_WINDOW_MAX; i++) {
        if (work->msgwin[i] != NULL) {
            BattleRecorderMessageWindow_Exit(work->msgwin[i]);
            work->msgwin[i] = NULL;
        }
    }
    EasyChatDraw_Delete(work->easyChat);
    BattleRecorderResource_UnloadBG(work->res, BATTLE_RECORDER_RESOURCE_BG_PROFILE);
    GFL_HeapFree(work);
    GFL_BGSystemLoadScript(1);
}

BOOL BattleRecorderProfile_Main(BattleRecorderProfile *work) {
    BOOL isEnd = TRUE;
    int i;

    for (i = 0; i < BATTLE_RECORDER_PROFILE_MESSAGE_WINDOW_MAX; i++) {
        if (work->msgwin[i] != NULL) {
            isEnd &= BattleRecorderMessageWindow_Main(work->msgwin[i]);
        }
    }
    EasyChatDraw_Main(work->easyChat);
    return isEnd;
}

BattleRecorderSequence *BattleRecorderSequence_Init(void *workAddress, BattleRecorderSequenceFunction sequenceFunction,
                                                    HeapID heapId) {
    BattleRecorderSequence *work = GFL_HeapAllocate(heapId, sizeof(BattleRecorderSequence), FALSE, "br_util.c", 1698);

    MI_CpuFill8(work, 0, sizeof(BattleRecorderSequence));
    work->workAddress = workAddress;
    BattleRecorderSequence_SetNext(work, sequenceFunction);
    return work;
}

void BattleRecorderSequence_Exit(BattleRecorderSequence *work) {
    GFL_HeapFree(work);
}

void BattleRecorderSequence_Main(BattleRecorderSequence *work) {
    if (work->sequenceFunction != NULL) {
        work->sequenceFunction(work, &work->seq, work->workAddress);
    }
}

BOOL BattleRecorderSequence_IsEnd(const BattleRecorderSequence *work) {
    return work->sequenceFunction == NULL;
}

void BattleRecorderSequence_SetNext(BattleRecorderSequence *work, BattleRecorderSequenceFunction sequenceFunction) {
    work->sequenceFunction = sequenceFunction;
    work->seq = 0;
}

void BattleRecorderSequence_End(BattleRecorderSequence *work) {
    BattleRecorderSequence_SetNext(work, NULL);
}

BOOL BattleRecorderSequence_IsComp(const BattleRecorderSequence *work,
                                   BattleRecorderSequenceFunction sequenceFunction) {
    return work->sequenceFunction == sequenceFunction;
}

BattleRecorderBallEffect *BattleRecorderBallEffect_Init(CellActorUnit *unit, BattleRecorderResource *res, u32 display,
                                                        HeapID heapId) {
    BattleRecorderBallEffect *work =
        GFL_HeapAllocate(heapId, sizeof(BattleRecorderBallEffect), FALSE, "br_util.c", 1994);
    int i;

    MI_CpuFill8(work, 0, sizeof(BattleRecorderBallEffect));
    work->res = res;
    work->display = display;
    work->seq = BattleRecorderSequence_Init(work, BattleRecorderBallEffect_Sequence_Wait, heapId);
    BattleRecorderResource_LoadOBJ(work->res, display + BATTLE_RECORDER_RESOURCE_OBJ_BALL_M, heapId);
    {
        CellActorSetup setup;
        BattleRecorderResourceObjData obj;
        BOOL ret;

        MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
        ret = BattleRecorderResource_GetObjData(work->res, display + BATTLE_RECORDER_RESOURCE_OBJ_BALL_M, &obj);
        GFL_ASSERT(ret);
        for (i = 0; i < BATTLE_RECORDER_BALL_NUMBER; i++) {
            work->cellActorWork[i] = CellActor_Create(unit, obj.character, obj.plt, obj.cell, &setup, display, heapId);
            CellActor_SetVisible(work->cellActorWork[i], FALSE);
            CellActor_SetObjMode(work->cellActorWork[i], TRUE);
        }
    }
    return work;
}

void BattleRecorderBallEffect_Exit(BattleRecorderBallEffect *work) {
    int i;

    for (i = 0; i < BATTLE_RECORDER_BALL_NUMBER; i++) {
        CellActor_Delete(work->cellActorWork[i]);
    }
    BattleRecorderResource_UnloadOBJ(work->res, work->display + BATTLE_RECORDER_RESOURCE_OBJ_BALL_M);
    BattleRecorderSequence_Exit(work->seq);
    GFL_HeapFree(work);
}

void BattleRecorderBallEffect_Main(BattleRecorderBallEffect *work) {
    BattleRecorderSequence_Main(work->seq);
}

void BattleRecorderBallEffect_Start(BattleRecorderBallEffect *work, u32 type, const BattleRecorderPoint *pos) {
    if (pos != NULL) {
        work->pos = *pos;
        work->follow = pos;
    }
    work->isEnd = FALSE;
    if (type == BATTLE_RECORDER_BALL_EFFECT_NONE &&
        BattleRecorderSequence_IsComp(work->seq, BattleRecorderBallEffect_Sequence_Rot)) {
        GFL_SoundSEPlay(0x701);
    }
    switch (type) {
    case BATTLE_RECORDER_BALL_EFFECT_NONE:
        BattleRecorderSequence_SetNext(work->seq, BattleRecorderBallEffect_Sequence_Wait);
        break;
    case BATTLE_RECORDER_BALL_EFFECT_SPREAD:
        BattleRecorderSequence_SetNext(work->seq, BattleRecorderBallEffect_Sequence_Spread);
        break;
    case BATTLE_RECORDER_BALL_EFFECT_LINE:
        BattleRecorderSequence_SetNext(work->seq, BattleRecorderBallEffect_Sequence_Line);
        break;
    case BATTLE_RECORDER_BALL_EFFECT_LINE_ROT:
        BattleRecorderSequence_SetNext(work->seq, BattleRecorderBallEffect_Sequence_LineRot);
        break;
    case BATTLE_RECORDER_BALL_EFFECT_ROT:
        BattleRecorderSequence_SetNext(work->seq, BattleRecorderBallEffect_Sequence_Rot);
        break;
    case BATTLE_RECORDER_BALL_EFFECT_ROT_SMALL:
        BattleRecorderSequence_SetNext(work->seq, BattleRecorderBallEffect_Sequence_RotSmall);
        break;
    case BATTLE_RECORDER_BALL_EFFECT_STOP:
        BattleRecorderSequence_SetNext(work->seq, BattleRecorderBallEffect_Sequence_Stop);
        break;
    case BATTLE_RECORDER_BALL_EFFECT_TOUCH:
        BattleRecorderSequence_SetNext(work->seq, BattleRecorderBallEffect_Sequence_Touch);
        break;
    case BATTLE_RECORDER_BALL_EFFECT_RING:
        BattleRecorderSequence_SetNext(work->seq, BattleRecorderBallEffect_Sequence_Ring);
        break;
    }
}

BOOL BattleRecorderBallEffect_IsEnd(const BattleRecorderBallEffect *work) {
    return work->isEnd;
}

void BattleRecorderBallEffect_SetAnimSequence(BattleRecorderBallEffect *work, u32 seq) {
    int i;

    for (i = 0; i < BATTLE_RECORDER_BALL_NUMBER; i++) {
        CellActor_SetSequence(work->cellActorWork[i], seq);
    }
}

enum {
    BATTLE_RECORDER_BALL_WAIT_STEP_HIDE = 0,
    BATTLE_RECORDER_BALL_WAIT_STEP_IDLE = 1,
};

static void BattleRecorderBallEffect_Sequence_Wait(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                   void *workAddress) {
    BattleRecorderBallEffect *work = workAddress;
    int i;

    switch (*sequence) {
    case BATTLE_RECORDER_BALL_WAIT_STEP_HIDE:
        for (i = 0; i < BATTLE_RECORDER_BALL_NUMBER; i++) {
            CellActor_SetVisible(work->cellActorWork[i], FALSE);
        }
        work->isEnd = TRUE;
        *sequence = BATTLE_RECORDER_BALL_WAIT_STEP_IDLE;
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

static void BattleRecorderBallEffect_Sequence_Spread(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                     void *workAddress) {
    BattleRecorderBallEffect *work = workAddress;
    int i;

    switch (*sequence) {
    case BATTLE_RECORDER_BALL_SPREAD_STEP_SETUP:
        work->cnt = 0;
        for (i = 0; i < 6; i++) {
            BattleRecorderBallCircle_Init(&work->move[i].circle, &work->pos, 8, 20, 0xffff * i / 6,
                                          0xffff * i / 6 + 0x3333, 15);
            CellActor_SetVisible(work->cellActorWork[i], TRUE);
        }
        *sequence = BATTLE_RECORDER_BALL_SPREAD_STEP_SPREAD;
        // fallthrough
    case BATTLE_RECORDER_BALL_SPREAD_STEP_SPREAD:
        for (i = 0; i < 6; i++) {
            BattleRecorderPoint now;
            CellActorPosition pos;

            BattleRecorderBallCircle_Main(&work->move[i].circle, &now, work->cnt);
            pos.x = now.x;
            pos.y = now.y;
            CellActor_SetSurfacePosition(work->cellActorWork[i], &pos, work->display);
        }
        if (work->cnt++ > 15) {
            *sequence = BATTLE_RECORDER_BALL_SPREAD_STEP_HIDE;
        }
        break;
    case BATTLE_RECORDER_BALL_SPREAD_STEP_HIDE:
        BattleRecorderSequence_SetNext(work->seq, BattleRecorderBallEffect_Sequence_Wait);
        break;
    }
}

enum {
    BATTLE_RECORDER_BALL_LINE_STEP_SETUP = 0,
    BATTLE_RECORDER_BALL_LINE_STEP_FOLLOW_LINE = 1,
    BATTLE_RECORDER_BALL_LINE_STEP_HIDE = 2,
};

static void BattleRecorderBallEffect_Sequence_Line(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                   void *workAddress) {
    BattleRecorderBallEffect *work = workAddress;
    int i;
    CellActorPosition pos;
    BOOL isEnd;

    switch (*sequence) {
    case BATTLE_RECORDER_BALL_LINE_STEP_SETUP:
        work->cnt = 0;
        for (i = 0; i < BATTLE_RECORDER_BALL_NUMBER; i++) {
            work->ball[i] = sBallPositionTop;
            CellActor_SetVisible(work->cellActorWork[i], TRUE);
        }
        BattleRecorderBallLine_Init(&work->move[0].line, &work->ball[0], &sBallPositionBelow, 0, 50);
        for (i = 1; i < BATTLE_RECORDER_BALL_NUMBER; i++) {
            BattleRecorderBallFollow_Init(&work->move[i].follow, &work->ball[i - 1], &work->ball[i],
                                          FX32_CONST(4) - 0x666 * i / 2);
        }
        *sequence = BATTLE_RECORDER_BALL_LINE_STEP_FOLLOW_LINE;
        // fallthrough
    case BATTLE_RECORDER_BALL_LINE_STEP_FOLLOW_LINE:
        isEnd = TRUE;
        work->isEnd = BattleRecorderBallLine_Main(&work->move[0].line, &work->ball[0], work->cnt);
        isEnd &= work->isEnd;
        for (i = 1; i < BATTLE_RECORDER_BALL_NUMBER; i++) {
            isEnd &= BattleRecorderBallFollow_Main(&work->move[i].follow, &work->ball[i]);
        }
        for (i = 0; i < BATTLE_RECORDER_BALL_NUMBER; i++) {
            pos.x = work->ball[i].x;
            pos.y = work->ball[i].y;
            CellActor_SetSurfacePosition(work->cellActorWork[i], &pos, work->display);
        }
        work->cnt++;
        if (isEnd) {
            *sequence = BATTLE_RECORDER_BALL_LINE_STEP_HIDE;
        }
        break;
    case BATTLE_RECORDER_BALL_LINE_STEP_HIDE:
        BattleRecorderSequence_SetNext(work->seq, BattleRecorderBallEffect_Sequence_Wait);
        break;
    }
}

enum {
    BATTLE_RECORDER_BALL_LINE_ROT_STEP_SETUP_LINE = 0,
    BATTLE_RECORDER_BALL_LINE_ROT_STEP_MOVE_LINE = 1,
    BATTLE_RECORDER_BALL_LINE_ROT_STEP_SETUP_ROTATION = 2,
    BATTLE_RECORDER_BALL_LINE_ROT_STEP_ROTATE_AND_FOLLOW = 3,
};

static void BattleRecorderBallEffect_Sequence_LineRot(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                      void *workAddress) {
    BattleRecorderBallEffect *work = workAddress;
    int i;

    switch (*sequence) {
    case BATTLE_RECORDER_BALL_LINE_ROT_STEP_SETUP_LINE:
        work->cnt = 0;
        for (i = 0; i < 6; i++) {
            work->ball[i] = scBallPositionAbove;
            CellActor_SetVisible(work->cellActorWork[i], TRUE);
        }
        BattleRecorderBallLine_Init(&work->move[0].line, &work->ball[0], &sBallPositionCenter, 0, 36);
        for (i = 1; i < 6; i++) {
            BattleRecorderBallFollow_Init(&work->move[i].follow, &work->ball[i - 1], &work->ball[i],
                                          FX32_CONST(3.5) - 0xb33 * i / 2);
        }
        *sequence = BATTLE_RECORDER_BALL_LINE_ROT_STEP_MOVE_LINE;
        // fallthrough
    case BATTLE_RECORDER_BALL_LINE_ROT_STEP_MOVE_LINE:
        work->isMoveEnd[0] = BattleRecorderBallLine_Main(&work->move[0].line, &work->ball[0], work->cnt);
        for (i = 1; i < 6; i++) {
            work->isMoveEnd[i] = BattleRecorderBallFollow_Main(&work->move[i].follow, &work->ball[i]);
        }
        for (i = 0; i < 6; i++) {
            CellActorPosition pos;

            pos.x = work->ball[i].x;
            pos.y = work->ball[i].y;
            CellActor_SetSurfacePosition(work->cellActorWork[i], &pos, work->display);
        }
        work->cnt++;
        if (work->isMoveEnd[0]) {
            CellActor_SetVisible(work->cellActorWork[0], FALSE);
            *sequence = BATTLE_RECORDER_BALL_LINE_ROT_STEP_SETUP_ROTATION;
        }
        break;
    case BATTLE_RECORDER_BALL_LINE_ROT_STEP_SETUP_ROTATION:
        work->cnt = 0;
        for (i = 6; i < BATTLE_RECORDER_BALL_NUMBER; i++) {
            BattleRecorderBallRot_Init(&work->move[i].rot, &sBallPositionCenter, 15, 0xffff * (i - 6) / 6, 90);
            CellActor_SetVisible(work->cellActorWork[i], TRUE);
        }
        *sequence = BATTLE_RECORDER_BALL_LINE_ROT_STEP_ROTATE_AND_FOLLOW;
        // fallthrough
    case BATTLE_RECORDER_BALL_LINE_ROT_STEP_ROTATE_AND_FOLLOW:
        for (i = 6; i < BATTLE_RECORDER_BALL_NUMBER; i++) {
            BattleRecorderBallRot_Main(&work->move[i].rot, &work->ball[i], work->cnt);
        }
        for (i = 1; i < 6; i++) {
            work->isMoveEnd[i] = BattleRecorderBallFollow_Main(&work->move[i].follow, &work->ball[i]);
            if (work->isMoveEnd[i]) {
                CellActor_SetVisible(work->cellActorWork[i], FALSE);
            }
        }
        for (i = 0; i < BATTLE_RECORDER_BALL_NUMBER; i++) {
            CellActorPosition pos;

            pos.x = work->ball[i].x;
            pos.y = work->ball[i].y;
            CellActor_SetSurfacePosition(work->cellActorWork[i], &pos, work->display);
        }
        work->isEnd = TRUE;
        work->cnt++;
        break;
    }
}

enum {
    BATTLE_RECORDER_BALL_ROT_STEP_SETUP = 0,
    BATTLE_RECORDER_BALL_ROT_STEP_ROTATE = 1,
};

static void BattleRecorderBallEffect_Sequence_Rot(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                  void *workAddress) {
    BattleRecorderBallEffect *work = workAddress;
    int i;

    switch (*sequence) {
    case BATTLE_RECORDER_BALL_ROT_STEP_SETUP:
        work->cnt = 0;
        for (i = 0; i < 6; i++) {
            BattleRecorderBallRot_Init(&work->move[i].rot, &work->pos, 15, 0xffff * i / 6, 90);
            CellActor_SetVisible(work->cellActorWork[i], TRUE);
        }
        GFL_SoundSEPlay(0x705);
        *sequence = BATTLE_RECORDER_BALL_ROT_STEP_ROTATE;
        // fallthrough
    case BATTLE_RECORDER_BALL_ROT_STEP_ROTATE:
        for (i = 0; i < 6; i++) {
            BattleRecorderPoint now;
            CellActorPosition pos;

            BattleRecorderBallRot_Main(&work->move[i].rot, &now, work->cnt);
            pos.x = now.x;
            pos.y = now.y;
            CellActor_SetSurfacePosition(work->cellActorWork[i], &pos, work->display);
        }
        work->cnt++;
        break;
    }
}

enum {
    BATTLE_RECORDER_BALL_ROT_SMALL_STEP_SETUP = 0,
    BATTLE_RECORDER_BALL_ROT_SMALL_STEP_ROTATE = 1,
};

static void BattleRecorderBallEffect_Sequence_RotSmall(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                       void *workAddress) {
    BattleRecorderBallEffect *work = workAddress;
    int i;

    switch (*sequence) {
    case BATTLE_RECORDER_BALL_ROT_SMALL_STEP_SETUP:
        work->cnt = 0;
        for (i = 0; i < 6; i++) {
            BattleRecorderBallRot_Init(&work->move[i].rot, &work->pos, 10, 0xffff * i / 6, 90);
            CellActor_SetVisible(work->cellActorWork[i], TRUE);
        }
        *sequence = BATTLE_RECORDER_BALL_ROT_SMALL_STEP_ROTATE;
        // fallthrough
    case BATTLE_RECORDER_BALL_ROT_SMALL_STEP_ROTATE:
        for (i = 0; i < 6; i++) {
            BattleRecorderPoint now;
            CellActorPosition pos;

            BattleRecorderBallRot_Main(&work->move[i].rot, &now, work->cnt);
            pos.x = now.x;
            pos.y = now.y;
            CellActor_SetSurfacePosition(work->cellActorWork[i], &pos, work->display);
        }
        work->cnt++;
        break;
    }
}

static void BattleRecorderBallEffect_Sequence_Stop(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                   void *workAddress) {
}

enum {
    BATTLE_RECORDER_BALL_TOUCH_STEP_SETUP_SPREAD = 0,
    BATTLE_RECORDER_BALL_TOUCH_STEP_SPREAD = 1,
    BATTLE_RECORDER_BALL_TOUCH_STEP_WAIT_FRAME = 2,
    BATTLE_RECORDER_BALL_TOUCH_STEP_SETUP_FOLLOW = 3,
    BATTLE_RECORDER_BALL_TOUCH_STEP_FOLLOW = 4,
    BATTLE_RECORDER_BALL_TOUCH_STEP_HIDE = 5,
};

static void BattleRecorderBallEffect_Sequence_Touch(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                    void *workAddress) {
    BattleRecorderBallEffect *work = workAddress;
    int i;

    switch (*sequence) {
    case BATTLE_RECORDER_BALL_TOUCH_STEP_SETUP_SPREAD:
        work->cnt = 0;
        for (i = 0; i < 6; i++) {
            BattleRecorderBallCircle_Init(&work->move[i].circle, &work->pos, 8, 20, 0xffff * i / 6,
                                          0xffff * i / 6 + 0x3333, 16);
            CellActor_SetVisible(work->cellActorWork[i], TRUE);
        }
        *sequence = BATTLE_RECORDER_BALL_TOUCH_STEP_SPREAD;
        // fallthrough
    case BATTLE_RECORDER_BALL_TOUCH_STEP_SPREAD:
        for (i = 0; i < 6; i++) {
            CellActorPosition pos;

            BattleRecorderBallCircle_Main(&work->move[i].circle, &work->ball[i], work->cnt);
            pos.x = work->ball[i].x;
            pos.y = work->ball[i].y;
            CellActor_SetSurfacePosition(work->cellActorWork[i], &pos, work->display);
        }
        if (work->cnt++ > 16) {
            *sequence = BATTLE_RECORDER_BALL_TOUCH_STEP_WAIT_FRAME;
        }
        break;
    case BATTLE_RECORDER_BALL_TOUCH_STEP_WAIT_FRAME:
        *sequence = BATTLE_RECORDER_BALL_TOUCH_STEP_SETUP_FOLLOW;
        break;
    case BATTLE_RECORDER_BALL_TOUCH_STEP_SETUP_FOLLOW:
        for (i = 0; i < 6; i++) {
            BattleRecorderBallFollow_Init(&work->move[i].follow, work->follow, &work->ball[i],
                                          FX32_CONST(4) - 0x99a * i / 2);
        }
        *sequence = BATTLE_RECORDER_BALL_TOUCH_STEP_FOLLOW;
        // fallthrough
    case BATTLE_RECORDER_BALL_TOUCH_STEP_FOLLOW: {
        BOOL isEnd = TRUE;

        for (i = 0; i < 6; i++) {
            CellActorPosition pos;

            isEnd &= BattleRecorderBallFollow_Main(&work->move[i].follow, &work->ball[i]);
            pos.x = work->ball[i].x;
            pos.y = work->ball[i].y;
            CellActor_SetSurfacePosition(work->cellActorWork[i], &pos, work->display);
        }
        if (isEnd) {
            *sequence = BATTLE_RECORDER_BALL_TOUCH_STEP_HIDE;
        }
        break;
    }
    case BATTLE_RECORDER_BALL_TOUCH_STEP_HIDE:
        BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderBallEffect_Sequence_Wait);
        break;
    }
}

enum {
    BATTLE_RECORDER_BALL_RING_STEP_SETUP = 0,
    BATTLE_RECORDER_BALL_RING_STEP_CONTRACT = 1,
    BATTLE_RECORDER_BALL_RING_STEP_HIDE = 2,
};

static void BattleRecorderBallEffect_Sequence_Ring(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                   void *workAddress) {
    BattleRecorderBallEffect *work = workAddress;
    int i;

    switch (*sequence) {
    case BATTLE_RECORDER_BALL_RING_STEP_SETUP:
        BattleRecorderBallEffect_SetAnimSequence(work, 0);
        for (i = 6; i < BATTLE_RECORDER_BALL_NUMBER; i++) {
            // BUG: BattleRecorderBallRot_Main turns by 0xffff * cnt / sync_max, so the ring starts from each ball's
            // first angle instead of where it had turned to, and the balls jump
#ifdef BUGFIX
            u16 rot = work->move[i].rot.rot + 0xffff * work->cnt / work->move[i].rot.syncMax;
#else
            u16 rot = work->move[i].rot.rot + work->cnt / work->move[i].rot.syncMax;
#endif

            BattleRecorderBallCircle_Init(&work->move[i].circle, &sBallPositionCenter, 15, 1, rot, rot + 0xf000, 30);
            CellActor_SetObjMode(work->cellActorWork[i], FALSE);
        }
        work->cnt = 0;
        *sequence = BATTLE_RECORDER_BALL_RING_STEP_CONTRACT;
        // fallthrough
    case BATTLE_RECORDER_BALL_RING_STEP_CONTRACT:
        for (i = 6; i < BATTLE_RECORDER_BALL_NUMBER; i++) {
            BattleRecorderPoint now;
            CellActorPosition pos;

            BattleRecorderBallCircle_Main(&work->move[i].circle, &now, work->cnt);
            pos.x = now.x;
            pos.y = now.y;
            CellActor_SetSurfacePosition(work->cellActorWork[i], &pos, work->display);
        }
        if (work->cnt++ > 60) {
            *sequence = BATTLE_RECORDER_BALL_RING_STEP_HIDE;
        }
        break;
    case BATTLE_RECORDER_BALL_RING_STEP_HIDE:
        BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderBallEffect_Sequence_Wait);
        break;
    }
}

static void BattleRecorderBallCircle_Init(BattleRecorderBallCircle *work, const BattleRecorderPoint *center, u16 rStart,
                                          u16 rEnd, u16 rotStart, u16 rotEnd, s32 syncMax) {
    MI_CpuFill8(work, 0, sizeof(BattleRecorderBallCircle));
    work->rStart = rStart;
    work->rEnd = rEnd;
    work->rotStart = rotStart;
    work->rotEnd = rotEnd;
    work->syncMax = syncMax;
    work->center = *center;
    BattleRecorderBallCircle_Main(work, &work->now, 0);
}

static BOOL BattleRecorderBallCircle_Main(BattleRecorderBallCircle *work, BattleRecorderPoint *current, int sync) {
    u16 rotDistance = work->rotEnd - work->rotStart;
    s16 rDistance = work->rEnd - (s16)work->rStart;
    s8 dir = rDistance / MATH_ABS(rDistance);
    u16 rot = work->rotStart + rotDistance * sync / work->syncMax;
    s32 r = work->rStart + dir * (MATH_ABS(rDistance) * sync / work->syncMax);

    if (r < 0) {
        r = 0;
    }
    work->now.x = (FX_CosIdx(rot) * r) >> FX32_SHIFT;
    work->now.y = (FX_SinIdx(rot) * r) >> FX32_SHIFT;
    work->now.x += work->center.x;
    work->now.y += work->center.y;
    if (current != NULL) {
        *current = work->now;
    }
    return sync == work->syncMax;
}

static void BattleRecorderBallRot_Init(BattleRecorderBallRot *work, const BattleRecorderPoint *center, u16 r, u16 rot,
                                       s32 syncMax) {
    MI_CpuFill8(work, 0, sizeof(BattleRecorderBallRot));
    work->center = *center;
    work->syncMax = syncMax;
    work->r = r;
    work->rot = rot;
    BattleRecorderBallRot_Main(work, NULL, 0);
}

static BOOL BattleRecorderBallRot_Main(BattleRecorderBallRot *work, BattleRecorderPoint *current, s32 sync) {
    u16 rot = work->rot + 0xffff * sync / work->syncMax;

    work->now.x = (FX_CosIdx(rot) * work->r) >> FX32_SHIFT;
    work->now.y = (FX_SinIdx(rot) * work->r) >> FX32_SHIFT;
    work->now.x += work->center.x;
    work->now.y += work->center.y;
    if (current != NULL) {
        *current = work->now;
    }
    return sync == work->syncMax;
}

static void BattleRecorderBallLine_Init(BattleRecorderBallLine *work, const BattleRecorderPoint *start,
                                        const BattleRecorderPoint *end, s32 syncStart, s32 syncMax) {
    MI_CpuFill8(work, 0, sizeof(BattleRecorderBallLine));
    work->start = *start;
    work->end = *end;
    work->syncMax = syncMax;
    work->syncStart = syncStart;
    BattleRecorderBallLine_Main(work, NULL, 0);
}

static BOOL BattleRecorderBallLine_Main(BattleRecorderBallLine *work, BattleRecorderPoint *current, s32 sync) {
    BOOL ret = FALSE;
    s32 now = sync - work->syncStart;

    if (now < 0) {
        now = 0;
    }
    work->now.x = work->start.x + (work->end.x - work->start.x) * now / work->syncMax;
    work->now.y = work->start.y + (work->end.y - work->start.y) * now / work->syncMax;
    if (now >= work->syncMax) {
        work->now = work->end;
        ret = TRUE;
    }
    if (current != NULL) {
        *current = work->now;
    }
    return ret;
}

static void BattleRecorderBallFollow_Init(BattleRecorderBallFollow *work, const BattleRecorderPoint *target,
                                          const BattleRecorderPoint *start, fx32 speed) {
    MI_CpuFill8(work, 0, sizeof(BattleRecorderBallFollow));
    work->target = target;
    work->x = FX32_CONST(start->x);
    work->y = FX32_CONST(start->y);
    work->z = 0;
    work->speed = speed;
}

// Moves toward the target at the speed, and onto it once it is closer than a step. TRUE once it is on it
static BOOL BattleRecorderBallFollow_Main(BattleRecorderBallFollow *work, BattleRecorderPoint *current) {
    VecFx32 distance;
    fx32 len;

    distance.x = FX32_CONST(work->target->x) - work->x;
    distance.y = FX32_CONST(work->target->y) - work->y;
    distance.z = 0;
    len = VEC_Mag(&distance);
    if (len != 0) {
        fx32 dx = FX_Div(FX_Mul(distance.x, work->speed), len);
        fx32 dy = FX_Div(FX_Mul(distance.y, work->speed), len);

        if (MATH_ABS(distance.x) > MATH_ABS(dx)) {
            work->x += dx;
        } else {
            work->x = FX32_CONST(work->target->x);
        }
        if (MATH_ABS(distance.y) > MATH_ABS(dy)) {
            work->y += dy;
        } else {
            work->y = FX32_CONST(work->target->y);
        }
    }
    if (current != NULL) {
        current->x = FX_Whole(work->x);
        current->y = FX_Whole(work->y);
    }
    return len == 0;
}
