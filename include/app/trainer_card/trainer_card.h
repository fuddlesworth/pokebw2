#ifndef POKEBW2_APP_TRAINER_CARD_TRAINER_CARD_H
#define POKEBW2_APP_TRAINER_CARD_TRAINER_CARD_H

#include "types.h"
#include "app/trainer_card/trainer_card_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "nnsys/g2d.h"
#include "system/easy_chat/easy_chat_draw.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"

// Overlay 186's trainer card screen: trainer_card.c (the proc, its input and the signature), trcard_bmp.c (the
// windows and what is printed in them) and trcard_obj.c (the cell actors). The ROM names none of the three; the names
// are guesses after the Trainer Card's files of the earlier games

// The heap of the trainer card screen and of the badge case
#define HEAPID_TRAINER_CARD_SCREEN 0x27

// The signature: 192x64 pixels, one bit each in the save and one byte each while it is edited
#define TRAINER_CARD_SIGN_WIDTH 192
#define TRAINER_CARD_SIGN_HEIGHT 64
#define TRAINER_CARD_SIGN_PIXELS (TRAINER_CARD_SIGN_WIDTH * TRAINER_CARD_SIGN_HEIGHT)
#define TRAINER_CARD_SIGN_BYTES (TRAINER_CARD_SIGN_PIXELS / 8)

#define TRAINER_CARD_WIN_COUNT 8
#define TRAINER_CARD_ACTOR_COUNT 14
// The rows of the back's list, of which five show at a time
#define TRAINER_CARD_ROW_MAX 24
#define TRAINER_CARD_ROW_HEIGHT 16

// The actors
// 9 and 10 are TRAINER_CARD_ACTOR_SIDE + 1 and 2
enum {
    TRAINER_CARD_ACTOR_RETURN,
    TRAINER_CARD_ACTOR_EXIT,
    TRAINER_CARD_ACTOR_BADGES,
    TRAINER_CARD_ACTOR_3,
    TRAINER_CARD_ACTOR_ZOOM,
    TRAINER_CARD_ACTOR_BRUSH,
    TRAINER_CARD_ACTOR_FLIP,
    TRAINER_CARD_ACTOR_SHORTCUT,
    // Five that depend on the side shown, from sTrainerCardSideActors
    TRAINER_CARD_ACTOR_SIDE,
    TRAINER_CARD_ACTOR_SCROLL_UP = 11,
    TRAINER_CARD_ACTOR_SCROLL_DOWN,
    TRAINER_CARD_ACTOR_RANK,
};

// The windows
enum {
    TRAINER_CARD_WINDOW_NAME,
    TRAINER_CARD_WINDOW_UNION,
    TRAINER_CARD_WINDOW_PERSONALITY,
    TRAINER_CARD_WINDOW_POKEDEX,
    TRAINER_CARD_WINDOW_MONEY,
    TRAINER_CARD_WINDOW_GREETING,
    TRAINER_CARD_WINDOW_LIST,
    TRAINER_CARD_WINDOW_MESSAGE,
};

// The card side, or no side actors while the card is moving
enum {
    TRAINER_CARD_SIDE_FRONT = 0,
    TRAINER_CARD_SIDE_BACK = 1,
    TRAINER_CARD_SIDE_TRANSITION = 2,
};

enum {
    TRAINER_CARD_BRUSH_PEN = 0,
    TRAINER_CARD_BRUSH_ERASER = 1,
};

enum {
    TRAINER_CARD_LIST_COLOR_NORMAL = 0,
    TRAINER_CARD_LIST_COLOR_DRAGGED = 1,
};

// Where the pen is on the signature
typedef struct {
    u8 x;
    u8 y;
    // 0 the pen, 1 the eraser
    u8 brush;
    u8 on;
} TrainerCardPen;

typedef struct {
    u32 palette;
    u32 chars;
    u32 cellAnims;
} TrainerCardObjResource;

typedef struct {
    u16 heapId;
    CellActorUnit *unit;
    u8 unk08[0x90];
    CellActor *actors[TRAINER_CARD_ACTOR_COUNT];
    // The card's own, and the touch bar's common ones
    TrainerCardObjResource res[2];
} TrainerCardObjWork;

typedef struct {
    u16 heapId;
    BmpWindow *win[TRAINER_CARD_WIN_COUNT];
    TrainerCardParam *param;
    // The card shown, and the player's own
    TrainerCardData *data;
    TrainerCardData *ownData;
    u8 signPixels[TRAINER_CARD_SIGN_PIXELS];
    void *charResource;
    NNSG2dCharacterData *charData;
    // 0 the front, 1 the back
    int side;
    u8 padding303C[4];
    // The card's affine BGs: the scale while it flips or zooms, and its center
    fx32 scaleX;
    fx32 scaleY;
    u8 padding3048[4];
    s32 flipAngle;
    int centerX;
    int centerY;
    int offsetX;
    int offsetY;
    // Which half of the zoomed signature shows, and whether it is zoomed
    u16 zoomSide;
    u16 zoomed;
    BOOL touchMode;
    u8 padding3068[0xc];
    TrainerCardObjWork obj;
    u8 padding315C[0x84];
    u32 counter;
    u8 padding31E4[0x10];
    void *scriptResource;
    NNSG2dScreenData *screenData;
    u8 padding31FC[8];
    void *paletteResource;
    NNSG2dPaletteData *paletteData;
    int paletteFrame;
    TCB *vblankTask;
    TCBExManager *tcbList;
    Font *font;
    MessageData *messageData;
    WordSet *wordSet;
    StringBuf *numberBuf;
    StringBuf *colonBuf;
    StringBuf *nameBuf;
    StringBuf *tmpBuf;
    StringBuf *headerText[3];
    StringBuf *footerText[2];
    StringBuf *labels[27];
    StringBuf *formats[5];
    // What the Hall of Fame row shows before the first entry
    StringBuf *noClearBuf;
    u8 padding32CC[8];
    EasyChatDraw *easyChatDraw;
    u8 badges[16];
    u8 keyRepeat;
    u8 padding32E9;
    u8 subSequence;
    // The eraser button's blinking while the eraser is chosen
    u8 blinkCount;
    u8 blinkMode;
    u8 padding32ED;
    u8 isCleared : 1;
    u8 isOnline : 1;
    u8 affineDirty : 1;
    PrintQueue *printQueue;
    u8 padding32F4[4];
    u8 frameType;
    u8 messageSpeed;
    u8 frame;
    u32 touchX;
    u32 touchY;
    u8 padding3304[2];
    // The back's list: how far it is scrolled (0 or less), where it was last frame, and where the touch that drags it
    // started
    s16 scroll;
    s16 oldScroll;
    s16 dragY;
    s16 dragScroll;
    TrainerCardPen pen;
    TrainerCardPen penNew;
    TrainerCardPen penOld;
    u8 brush;
    u8 scrolled;
    u8 unk331C;
    u8 seWait;
    u8 rows[TRAINER_CARD_ROW_MAX];
    u8 rowCount;
    u8 scrollTouch;
    u8 penTouch;
    // Bit 0: the card has a rank; bit 1: its palette is animated
    u32 rankFlags;
    int rank;
    int rankAngle;
    u16 rankPalette[2][16];
    u16 rankPaletteOut[16];
} TrainerCardWork;

// trainer_card.c
BOOL TrainerCard_Init(GameProc *proc, u32 *state, void *param, void *work);
BOOL TrainerCard_Main(GameProc *proc, u32 *state, void *param, void *work);
BOOL TrainerCard_Exit(GameProc *proc, u32 *state, void *param, void *work);

// trcard_bmp.c
void TrainerCardBmp_Init(TrainerCardWork *work);
void TrainerCardBmp_Exit(TrainerCardWork *work);
void TrainerCardBmp_DrawFront(TrainerCardWork *work, BmpWindow **win, const TrainerCardData *data);
void TrainerCardBmp_DrawUnionView(TrainerCardWork *work, u32 view, BOOL flush);
void TrainerCardBmp_DrawPersonality(TrainerCardWork *work, u32 personality, BOOL flush);
void TrainerCardBmp_Flush(TrainerCardWork *work, BmpWindow **win);
void TrainerCardBmp_DrawBack(TrainerCardWork *work, BmpWindow **win, TrainerCardData *data);
void TrainerCardBmp_InitRows(TrainerCardWork *work, TrainerCardData *shown, TrainerCardData *own);
void TrainerCardBmp_DrawList(TrainerCardWork *work, int scroll, BOOL flush, int color);
void TrainerCardBmp_Stub(TrainerCardWork *work, BmpWindow *win, u32 a2, StringBuf *stringBuffer);

// trcard_obj.c
void TrainerCardObj_Init(TrainerCardObjWork *obj, const BGSystemVRAMConfig *vram);
void TrainerCardObj_AddActors(TrainerCardObjWork *obj);
void TrainerCardObj_Exit(TrainerCardObjWork *obj);
void TrainerCardObj_SetAnim(TrainerCardObjWork *obj, int actor, u8 sequence, u8 visible);
void TrainerCardObj_SetAnimPalette(TrainerCardObjWork *obj, int actor, u8 sequence, u8 visible, u8 palette);
void TrainerCardObj_SetVisible(TrainerCardObjWork *obj, u8 actor, BOOL visible);

#endif // POKEBW2_APP_TRAINER_CARD_H
