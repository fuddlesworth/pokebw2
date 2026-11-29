#ifndef POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_UTIL_H
#define POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_UTIL_H

#include "types.h"
#include "app/battle_recorder/battle_recorder_resource.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"
#include "system/net/net_gds_profile.h"
#include "system/ui/ui_print_system.h"

// The Battle Recorder's utilities (br_util.c): message windows, lists, the profile of a video's player, sequences
// and the ball effect

// A position on the screen
typedef struct {
    s32 x;
    s32 y;
} BattleRecorderPoint;

// How BattleRecorderMessageWindow_SetPosition places the text
enum {
    BATTLE_RECORDER_MSGWIN_POSITION_ABSOLUTE,
    BATTLE_RECORDER_MSGWIN_POSITION_WH_CENTER,
};

BrMsgWin *BattleRecorderMessageWindow_Init(u16 frame, u8 x, u8 y, u8 w, u8 h, u8 plt, PrintQueue *que, HeapID heapId);
void BattleRecorderMessageWindow_Exit(BrMsgWin *p_work);
void BattleRecorderMessageWindow_Print(BrMsgWin *p_work, MsgData *msg, u32 stringID, Font *font, u16 color);
void BattleRecorderMessageWindow_PrintBuf(BrMsgWin *p_work, const StrBuf *str, Font *font, u16 color);
// TRUE once the text is printed
BOOL BattleRecorderMessageWindow_Main(BrMsgWin *p_work);
void BattleRecorderMessageWindow_SetPosition(BrMsgWin *p_work, s32 x, s32 y, u32 type);

// A list of strings in a window, scrolled by touch or with a cursor
enum {
    BATTLE_RECORDER_LIST_TYPE_TOUCH,
    BATTLE_RECORDER_LIST_TYPE_CURSOR,
};

#define BATTLE_RECORDER_LIST_SELECT_NONE 0xffffffff

typedef struct {
    // NULL for an item whose bitmap BattleRecorderList_SetBmp gives
    const StrBuf *str;
    u32 param;
} BattleRecorderListItem;

// Where a list was scrolled to, kept to open it there again
typedef struct {
    u16 list;
    u16 cursor;
} BattleRecorderListPosition;

typedef struct {
    const BattleRecorderListItem *cp_list;
    u32 list_max;
    u8 x;
    u8 y;
    u8 w;
    u8 h;
    u8 plt;
    u8 frame;
    // The height of an item, in characters
    u8 string_line;
    u32 type;
    BrRes *res;
    CellActorUnit *unit;
    BrBallEffect *ballCursor;
    BrBallEffect *ballDecide;
    BattleRecorderListPosition *pos;
} BattleRecorderListParam;

// What BattleRecorderList_GetParam returns
enum {
    BATTLE_RECORDER_LIST_PARAM_CURSOR,
    BATTLE_RECORDER_LIST_PARAM_LIST,
    BATTLE_RECORDER_LIST_PARAM_SLIDE,
    BATTLE_RECORDER_LIST_PARAM_LISTMAX,
};

BrList *BattleRecorderList_Init(const BattleRecorderListParam *cp_param, HeapID heapId);
void BattleRecorderList_Exit(BrList *p_work);
void BattleRecorderList_Main(BrList *p_work);
BOOL BattleRecorderList_IsMove(BrList *p_work);
// The selected item's param, or BATTLE_RECORDER_LIST_SELECT_NONE
u32 BattleRecorderList_GetSelect(const BrList *cp_work);
void BattleRecorderList_SetBmp(BrList *p_work, u32 idx, GFLBitmap *bmp);
GFLBitmap *BattleRecorderList_GetBmp(const BrList *cp_work, u32 idx);
u32 BattleRecorderList_GetParam(const BrList *cp_work, u32 paramID);
void BattleRecorderList_Write(BrList *p_work);

// The message window of the main screen's info text
BrMsgWin *BattleRecorderText_Init(BrRes *res, PrintQueue *que, HeapID heapId);
void BattleRecorderText_Exit(BrMsgWin *p_work, BrRes *res);
void BattleRecorderText_Print(BrMsgWin *p_work, BrRes *res, u32 messageID);
void BattleRecorderText_PrintBuf(BrMsgWin *p_work, BrRes *res, const StrBuf *str);
BOOL BattleRecorderText_Main(BrMsgWin *p_work);

// The profile of a video's player: the name, birthday, home, introduction, Pokémon and trainer
enum {
    BATTLE_RECORDER_PROFILE_TYPE_TRAINER,
    BATTLE_RECORDER_PROFILE_TYPE_UNION,
};

BrProfile *BattleRecorderProfile_Init(GdsProfile *cp_profile, BrRes *res, CellActorUnit *unit, PrintQueue *que,
                                      u32 type, HeapID heapId);
void BattleRecorderProfile_Exit(BrProfile *p_work);
// TRUE once everything is printed
BOOL BattleRecorderProfile_Main(BrProfile *p_work);

// A step of a sequence, which runs every frame until it sets the next one
typedef void (*BattleRecorderSequenceFunction)(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);

BrSeq *BattleRecorderSequence_Init(void *p_work_adrs, BattleRecorderSequenceFunction sequence_function, HeapID heapId);
void BattleRecorderSequence_Exit(BrSeq *p_work);
void BattleRecorderSequence_Main(BrSeq *p_work);
BOOL BattleRecorderSequence_IsEnd(const BrSeq *cp_work);
void BattleRecorderSequence_SetNext(BrSeq *p_work, BattleRecorderSequenceFunction sequence_function);
void BattleRecorderSequence_End(BrSeq *p_work);
BOOL BattleRecorderSequence_IsComp(const BrSeq *cp_work, BattleRecorderSequenceFunction sequence_function);

// The balls that circle a touch or a cursor
enum {
    BATTLE_RECORDER_BALL_EFFECT_NONE,
    BATTLE_RECORDER_BALL_EFFECT_SPREAD,
    BATTLE_RECORDER_BALL_EFFECT_LINE,
    BATTLE_RECORDER_BALL_EFFECT_LINE_ROT,
    BATTLE_RECORDER_BALL_EFFECT_ROT,
    BATTLE_RECORDER_BALL_EFFECT_ROT_SMALL,
    BATTLE_RECORDER_BALL_EFFECT_STOP,
    BATTLE_RECORDER_BALL_EFFECT_TOUCH,
    BATTLE_RECORDER_BALL_EFFECT_RING,
};

BrBallEffect *BattleRecorderBallEffect_Init(CellActorUnit *unit, BrRes *res, u32 display, HeapID heapId);
void BattleRecorderBallEffect_Exit(BrBallEffect *p_work);
void BattleRecorderBallEffect_Main(BrBallEffect *p_work);
// Starts an effect at pos, which the balls follow if the effect moves back to it
void BattleRecorderBallEffect_Start(BrBallEffect *p_work, u32 type, const BattleRecorderPoint *pos);
BOOL BattleRecorderBallEffect_IsEnd(const BrBallEffect *cp_work);
void BattleRecorderBallEffect_SetAnimSequence(BrBallEffect *p_work, u32 seq);

#endif // POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_UTIL_H
