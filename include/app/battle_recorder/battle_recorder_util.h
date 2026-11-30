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

BattleRecorderMessageWindow *BattleRecorderMessageWindow_Init(u16 frame, u8 x, u8 y, u8 w, u8 h, u8 plt,
                                                              PrintQueue *que, HeapID heapId);
void BattleRecorderMessageWindow_Exit(BattleRecorderMessageWindow *p_work);
void BattleRecorderMessageWindow_Print(BattleRecorderMessageWindow *p_work, MessageData *msg, u32 stringID, Font *font,
                                       u16 color);
void BattleRecorderMessageWindow_PrintBuf(BattleRecorderMessageWindow *p_work, const StringBuf *str, Font *font,
                                          u16 color);
// TRUE once the text is printed
BOOL BattleRecorderMessageWindow_Main(BattleRecorderMessageWindow *p_work);
void BattleRecorderMessageWindow_SetPosition(BattleRecorderMessageWindow *p_work, s32 x, s32 y, u32 type);

// A list of strings in a window, scrolled by touch or with a cursor
enum {
    BATTLE_RECORDER_LIST_TYPE_TOUCH,
    BATTLE_RECORDER_LIST_TYPE_CURSOR,
};

#define BATTLE_RECORDER_LIST_SELECT_NONE 0xffffffff

typedef struct {
    // NULL for an item whose bitmap BattleRecorderList_SetBmp gives
    const StringBuf *str;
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
    BattleRecorderResource *res;
    CellActorUnit *unit;
    BattleRecorderBallEffect *ballCursor;
    BattleRecorderBallEffect *ballDecide;
    BattleRecorderListPosition *pos;
} BattleRecorderListParam;

// What BattleRecorderList_GetParam returns
enum {
    BATTLE_RECORDER_LIST_PARAM_CURSOR,
    BATTLE_RECORDER_LIST_PARAM_LIST,
    BATTLE_RECORDER_LIST_PARAM_SLIDE,
    BATTLE_RECORDER_LIST_PARAM_LISTMAX,
};

BattleRecorderList *BattleRecorderList_Init(const BattleRecorderListParam *cp_param, HeapID heapId);
void BattleRecorderList_Exit(BattleRecorderList *p_work);
void BattleRecorderList_Main(BattleRecorderList *p_work);
BOOL BattleRecorderList_IsMove(BattleRecorderList *p_work);
// The selected item's param, or BATTLE_RECORDER_LIST_SELECT_NONE
u32 BattleRecorderList_GetSelect(const BattleRecorderList *cp_work);
void BattleRecorderList_SetBmp(BattleRecorderList *p_work, u32 idx, GFLBitmap *bmp);
GFLBitmap *BattleRecorderList_GetBmp(const BattleRecorderList *cp_work, u32 idx);
u32 BattleRecorderList_GetParam(const BattleRecorderList *cp_work, u32 paramID);
void BattleRecorderList_Write(BattleRecorderList *p_work);

// The message window of the main screen's info text
BattleRecorderMessageWindow *BattleRecorderText_Init(BattleRecorderResource *res, PrintQueue *que, HeapID heapId);
void BattleRecorderText_Exit(BattleRecorderMessageWindow *p_work, BattleRecorderResource *res);
void BattleRecorderText_Print(BattleRecorderMessageWindow *p_work, BattleRecorderResource *res, u32 messageID);
void BattleRecorderText_PrintBuf(BattleRecorderMessageWindow *p_work, BattleRecorderResource *res,
                                 const StringBuf *str);
BOOL BattleRecorderText_Main(BattleRecorderMessageWindow *p_work);

// The profile of a video's player: the name, birthday, home, introduction, Pokémon and trainer
enum {
    BATTLE_RECORDER_PROFILE_TYPE_TRAINER,
    BATTLE_RECORDER_PROFILE_TYPE_UNION,
};

BattleRecorderProfile *BattleRecorderProfile_Init(GdsProfile *cp_profile, BattleRecorderResource *res,
                                                  CellActorUnit *unit, PrintQueue *que, u32 type, HeapID heapId);
void BattleRecorderProfile_Exit(BattleRecorderProfile *p_work);
// TRUE once everything is printed
BOOL BattleRecorderProfile_Main(BattleRecorderProfile *p_work);

// A step of a sequence, which runs every frame until it sets the next one
typedef void (*BattleRecorderSequenceFunction)(BattleRecorderSequence *p_seqwk, u32 *p_sequence, void *p_work_adrs);

BattleRecorderSequence *BattleRecorderSequence_Init(void *p_work_adrs, BattleRecorderSequenceFunction sequence_function,
                                                    HeapID heapId);
void BattleRecorderSequence_Exit(BattleRecorderSequence *p_work);
void BattleRecorderSequence_Main(BattleRecorderSequence *p_work);
BOOL BattleRecorderSequence_IsEnd(const BattleRecorderSequence *cp_work);
void BattleRecorderSequence_SetNext(BattleRecorderSequence *p_work, BattleRecorderSequenceFunction sequence_function);
void BattleRecorderSequence_End(BattleRecorderSequence *p_work);
BOOL BattleRecorderSequence_IsComp(const BattleRecorderSequence *cp_work,
                                   BattleRecorderSequenceFunction sequence_function);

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

BattleRecorderBallEffect *BattleRecorderBallEffect_Init(CellActorUnit *unit, BattleRecorderResource *res, u32 display,
                                                        HeapID heapId);
void BattleRecorderBallEffect_Exit(BattleRecorderBallEffect *p_work);
void BattleRecorderBallEffect_Main(BattleRecorderBallEffect *p_work);
// Starts an effect at pos, which the balls follow if the effect moves back to it
void BattleRecorderBallEffect_Start(BattleRecorderBallEffect *p_work, u32 type, const BattleRecorderPoint *pos);
BOOL BattleRecorderBallEffect_IsEnd(const BattleRecorderBallEffect *cp_work);
void BattleRecorderBallEffect_SetAnimSequence(BattleRecorderBallEffect *p_work, u32 seq);

// A rectangle of the screen, in pixels
typedef struct {
    u32 left;
    u32 top;
    u32 right;
    u32 bottom;
} BattleRecorderRect;

#endif // POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_UTIL_H
