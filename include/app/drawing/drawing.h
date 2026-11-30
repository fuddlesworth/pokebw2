#ifndef POKEBW2_APP_DRAWING_DRAWING_H
#define POKEBW2_APP_DRAWING_DRAWING_H

#include "types.h"
#include "communication/union/union_app.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/tp.h"
#include "struct_decls.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"

// The drawing board of the Union Room, overlay 70, on which up to five players draw one picture together. drawing.c
// is the ROM's oekaki.c; drawing_comm.c, the net commands, is named after what it holds (pokeplatinum has them in
// comm_command_oekaki.c). Names are ours
#define OVERLAY_DRAWING OVERLAY_ID(70)

#define HEAPID_DRAWING 0x28

#define DRAWING_MEMBER_MAX UNION_APP_MEMBER_MAX

// The base of the net commands, and the commands
#define DRAWING_NET_COMMAND_BASE 0x2900
enum {
    // A chunk of the picture, which the parent sends a newcomer. It goes to every member, and the parent's own copy
    // makes it send the next
    DRAWING_NET_COMMAND_PICTURE = DRAWING_NET_COMMAND_BASE,
    // A child's DrawingTouchInfo, to the parent
    DRAWING_NET_COMMAND_TOUCH,
    // Every member's DrawingTouchInfo, from the parent
    DRAWING_NET_COMMAND_ALL_TOUCH,
    // A member joined: its net ID
    DRAWING_NET_COMMAND_NEWCOMER,
    // The whole picture has been sent, and drawing goes on
    DRAWING_NET_COMMAND_PICTURE_END,
    // An DrawingSignal, to the parent or from it
    DRAWING_NET_COMMAND_SIGNAL,
    // The parent ends the session
    DRAWING_NET_COMMAND_PARENT_END,
    // A child that was allowed to leave is leaving
    DRAWING_NET_COMMAND_LEAVING,
    DRAWING_NET_COMMAND_END,
};
#define DRAWING_NET_COMMAND_COUNT (DRAWING_NET_COMMAND_END - DRAWING_NET_COMMAND_BASE)

// The proc's param, which is union_main.c's UnionProcParam
typedef struct {
    UnionApp *app;
    GameData *gameData;
    u8 unk08[0x10];
} DrawingParam;

// The proc's sequences
enum {
    DRAWING_PROC_SEQUENCE_FADE_IN,
    DRAWING_PROC_SEQUENCE_MAIN,
    // Only the sequences that sSequenceTable flags run
    DRAWING_PROC_SEQUENCE_END,
    DRAWING_PROC_SEQUENCE_FADE_OUT,
    DRAWING_PROC_SEQUENCE_START_WAIT,
};

// The screen's sequences, the rows of sSequenceTable. The net commands set some of them with Drawing_SetStatus
enum {
    DRAWING_SEQUENCE_NONE,
    DRAWING_SEQUENCE_NEWCOMER,
    DRAWING_SEQUENCE_NEWCOMER_WAIT,
    DRAWING_SEQUENCE_NEWCOMER_END,
    DRAWING_SEQUENCE_MAIN,
    DRAWING_SEQUENCE_END_SELECT_MESSAGE_WAIT,
    DRAWING_SEQUENCE_END_SELECT,
    DRAWING_SEQUENCE_END_ANSWER_WAIT,
    DRAWING_SEQUENCE_END_REQUEST,
    DRAWING_SEQUENCE_END_OK,
    DRAWING_SEQUENCE_END_LEAVE,
    DRAWING_SEQUENCE_END_REFUSED,
    DRAWING_SEQUENCE_END_MESSAGE,
    DRAWING_SEQUENCE_END_MESSAGE_WAIT,
    DRAWING_SEQUENCE_END_WAIT,
    DRAWING_SEQUENCE_PARENT_END_SELECT_MESSAGE_WAIT,
    DRAWING_SEQUENCE_PARENT_END_SELECT,
    DRAWING_SEQUENCE_PARENT_END_SEND,
    DRAWING_SEQUENCE_PARENT_END_MESSAGE,
    DRAWING_SEQUENCE_PARENT_END_MESSAGE_WAIT,
    DRAWING_SEQUENCE_PARENT_END_SYNC_WAIT,
    // Its function is empty and nothing selects it
    DRAWING_SEQUENCE_21,
    DRAWING_SEQUENCE_NO_MEMBERS_MESSAGE,
    DRAWING_SEQUENCE_NO_MEMBERS_MESSAGE_WAIT,
    DRAWING_SEQUENCE_MEMBER_LEFT,
    DRAWING_SEQUENCE_MEMBER_LEFT_MESSAGE_WAIT,
    DRAWING_SEQUENCE_MEMBER_LEFT_WAIT,
    DRAWING_SEQUENCE_COUNT,
};

// What a member draws in a frame: a line from the first point to the second
typedef struct {
    u8 x[2];
    u8 y[2];
    u8 color : 3;
    // How many of the points are set: 2 while the pen is down
    u8 size : 3;
    u8 brush : 2;
    // In the parent's: DRAWING_BAN_*
    u8 banFlag;
} DrawingTouchInfo;

// Whether the children may open the menu that leaves: not while the parent has its own open or a member is joining
enum {
    DRAWING_BAN_NONE = 1,
    DRAWING_BAN_ON,
};

// Where a member's line of the frame before ended
typedef struct {
    u8 x;
    u8 y;
    u16 size;
} DrawingOldTouch;

// The touch screen's points of a frame
typedef struct {
    u16 size;
    TPData points[8];
} DrawingTouchData;

// The frames of touches that wait to be sent: the parent's hold every member's, a child's its own in the first
#define DRAWING_QUEUE_SIZE 100
typedef struct {
    DrawingTouchInfo fifo[DRAWING_QUEUE_SIZE][DRAWING_MEMBER_MAX];
    int start;
    int end;
} DrawingQueue;

// The picture is the drawing window's pixels, 30 by 15 tiles, sent in chunks
#define DRAWING_PICTURE_SIZE (30 * 15 * 0x20)
#define DRAWING_CHUNK_SIZE 1000

// What DRAWING_NET_COMMAND_PICTURE carries
typedef struct {
    u32 data[DRAWING_CHUNK_SIZE / 4];
    // The data's words, exclusive-ored
    u32 checksum;
    u8 index;
} DrawingPictureChunk;

// What DRAWING_NET_COMMAND_SIGNAL carries
typedef struct {
    u8 netId;
    // The parent's answer to a request to leave: how many members there are
    u8 count;
    // DRAWING_SIGNAL_*
    u8 type;
    // The parent's answer to a request to leave: whether the member may
    u8 ok;
} DrawingSignal;

enum {
    // A member asks the parent to leave, and the parent answers
    DRAWING_SIGNAL_LEAVE_REQUEST,
    // The member leaves, which the parent tells everyone
    DRAWING_SIGNAL_LEAVE,
};

// The actors' resources: the screen's own on each screen, and the menus' common ones
enum {
    DRAWING_RESOURCE_MAIN,
    DRAWING_RESOURCE_COMMON,
    DRAWING_RESOURCE_SUB,
    DRAWING_RESOURCE_COUNT,
};

typedef struct {
    u32 palette;
    u32 chars;
    u32 cellAnims;
} DrawingResource;

// The buttons: the eight colors, the button that ends, and the three brushes
// 1 to 7 are DRAWING_BUTTON_COLOR + 1 to 7, and 10 and 11 DRAWING_BUTTON_BRUSH + 1 and 2
enum {
    DRAWING_BUTTON_COLOR,
    DRAWING_BUTTON_END = 8,
    DRAWING_BUTTON_BRUSH,
    DRAWING_BUTTON_COUNT = 12,
};

typedef struct {
    UnionAppMember *member;
    // The member of the update before
    UnionAppMember *old;
} DrawingMember;

typedef struct DrawingWork {
    u32 padding0;
    DrawingParam *param;
    TCB *vblankTcb;
    Font *font;
    WordSet *wordSet;
    MessageData *messageData;
    StringBuf *nameBufs[DRAWING_MEMBER_MAX];
    StringBuf *endBuf;
    StringBuf *messageBuf;
    u32 padding34;
    CellActorUnit *actorUnit;
    DrawingResource resources[DRAWING_RESOURCE_COUNT];
    // Each member's pen
    CellActor *cursors[DRAWING_MEMBER_MAX];
    u8 unk74[0x24];
    // The marks beside the members' names on the top screen
    CellActor *nameActors[DRAWING_MEMBER_MAX];
    u8 unkAC[0x24];
    CellActor *buttons[DRAWING_BUTTON_COUNT];
    CellActor *endButton;
    BmpWindow *nameWindows[DRAWING_MEMBER_MAX];
    BmpWindow *drawWindow;
    BmpWindow *messageWindow;
    u8 padding120[0xc];
    PrintWindow namePrint[DRAWING_MEMBER_MAX];
    u8 padding154[8];
    PrintWindow messagePrint;
    PrintQueue *nameQueue;
    PrintQueue *printQueue;
    PrintStream *stream;
    TCBExManager *tcbManager;
    AppTaskMenuResource *menuResource;
    AppTaskMenu *menu;
    AppTaskMenuItem menuItems[2];
    // The proc's sequence, an DRAWING_PROC_SEQ_*
    int procSequence;
    // DRAWING_SEQ_*: the sequence, and the one that the next frame changes to
    int seq;
    int nextSequence;
    u32 padding1A0;
    int wait;
    // How many members there were the frame before
    int memberCount;
    // The members that share the picture: how many, and their net ID bits
    int shareNumber;
    u32 shareBit;
    int newcomerId;
    u8 padding1B8[0x10];
    DrawingMember members[DRAWING_MEMBER_MAX];
    u8 unk1F0[0x4018];
    // The angle of the sine that pulses a color of the actors' palette
    u16 paletteAngle;
    u8 color;
    u8 brush;
    // What a child sends, and what the parent sent of every member
    DrawingTouchInfo myTouch;
    DrawingTouchInfo allTouch[DRAWING_MEMBER_MAX];
    DrawingOldTouch oldTouch[DRAWING_MEMBER_MAX];
    DrawingTouchData touchData;
    // Allocated and never used
    void *buffer;
    // The parent's: the chunk of the picture being sent
    int sendChunk;
    u8 picture[DRAWING_PICTURE_SIZE];
    DrawingPictureChunk sendChunkData;
    DrawingPictureChunk recvChunks[DRAWING_MEMBER_MAX];
    // A command that waits to be sent, or 0, with what it carries
    int sendCommand;
    u8 sendArg;
    u8 padding9275[3];
    DrawingSignal signal;
    // The parent's: how many members there were when one left, until those left have settled
    int leftCount;
    // The parent's: the children that are leaving (net ID bits)
    u32 leavingBits;
    // The count of the parent's answer to this machine's request to leave
    u16 signalCount;
    s16 signalWait;
    // Whether this machine was allowed to leave
    u16 leaving;
    // Whether the parent has ended the session
    u16 parentEnded;
    DrawingQueue queue;
    // What the parent sends with DRAWING_NET_COMMAND_ALL_TOUCH
    DrawingTouchInfo sendTouch[DRAWING_MEMBER_MAX];
    // The parent's DRAWING_BAN_*
    int banFlag;
    BOOL menuOpen;
    u32 unk9E74;
    // Whether the parent, left alone, still has to wait for the others to be gone before it ends
    BOOL waitAlone;
    // The parent's: whether a member is joining, and who (net ID bits)
    BOOL joining;
    u32 joiningBits;
} DrawingWork;

extern const GameProcFunctions DRAWING_PROC_FUNCTIONS;

// drawing.c
// Called by the net commands: sets the screen's sequence
void Drawing_SetStatus(DrawingWork *work, int seq, int netId);
// Has the frame's update send a command, unless one is waiting already
void Drawing_RequestSend(DrawingWork *work, int command, int arg);
// Puts a member's touch in the frame that is being filled
void Drawing_QueuePush(DrawingTouchInfo *touch, DrawingQueue *queue, int netId);

// drawing_comm.c
// Adds the net commands
void DrawingComm_AddCommands(DrawingWork *work);
// Lets up to `limit` more players enter
void DrawingComm_LimitEntry(DrawingWork *work, u8 limit);

#endif // POKEBW2_APP_DRAWING_H
