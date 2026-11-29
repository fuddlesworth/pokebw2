#ifndef POKEBW2_ENTRALINK_FUNFEST_MISSION_FUNFEST_MISSION_APP_DRAW_H
#define POKEBW2_ENTRALINK_FUNFEST_MISSION_FUNFEST_MISSION_APP_DRAW_H

// The Funfest mission screen (overlay 309): the mission and its ranking while it runs, and its result when it is over.
// The ROM has no name for its files but the graphic file's, "fmission_app_gra.c"; "fmission_app.c" and
// "fmission_app_draw.c" are guesses from it. app/festival.h has the screen's parameters and its process

#include "types.h"
#include "constants/arc.h"
#include "entralink/entralink_festival_app.h"
#include "entralink/funfest_mission/funfest_mission_app_graphic.h"
#include "entralink/funfest_mission/funfest_mission_data.h"
#include "entralink/funfest_mission/funfest_mission_log_accessor_app.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "struct_decls.h"
#include "system/system_link_festival.h"
#include "system/ui/ui_app_key_cursor.h"
#include "system/ui/ui_app_print_system_common.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"

#define HEAPID_FUNFEST_MISSION_APP 0xa7

// What FestivalEventParam's mode is: the running mission, or its result
enum {
    FUNFEST_MISSION_APP_MODE_MISSION,
    FUNFEST_MISSION_APP_MODE_RESULT,
    FUNFEST_MISSION_APP_MODE_COUNT,
};

#define FUNFEST_MISSION_APP_WINDOW_COUNT 30
#define FUNFEST_MISSION_APP_WINDOW_MESSAGE 21
#define FUNFEST_MISSION_APP_POSITION_COUNT 14

// The three groups of actors: the upper screen's (the sub engine's), the touch screen's return button, and the mark of
// the result's new record
enum {
    FUNFEST_MISSION_APP_ACTOR_UPPER,
    FUNFEST_MISSION_APP_ACTOR_LOWER,
    FUNFEST_MISSION_APP_ACTOR_RECORD,
};

#define FUNFEST_MISSION_APP_UPPER_ACTOR_COUNT 20
#define FUNFEST_MISSION_APP_LOWER_ACTOR_COUNT 2
#define FUNFEST_MISSION_APP_RECORD_ACTOR_COUNT 1

#define FUNFEST_MISSION_APP_RESOURCE_COUNT 9

#define FUNFEST_MISSION_APP_COLOR_TEXT PRINT_COLOR(15, 2, 0)

// The result's messages
enum {
    FUNFEST_MISSION_APP_MESSAGE_CLEARED,
    FUNFEST_MISSION_APP_MESSAGE_FAILED,
    FUNFEST_MISSION_APP_MESSAGE_ITEM,
    FUNFEST_MISSION_APP_MESSAGE_ITEM_NO_ROOM,
    FUNFEST_MISSION_APP_MESSAGE_BONUS,
    FUNFEST_MISSION_APP_MESSAGE_LEVEL_ALONE,
    FUNFEST_MISSION_APP_MESSAGE_LEVEL,
    FUNFEST_MISSION_APP_MESSAGE_ITEM2,
    FUNFEST_MISSION_APP_MESSAGE_ITEM2_NO_ROOM,
    // The names of the Entralink's two sides, for the level messages. These are places in the table of the messages'
    // texts, which has none for the second item's messages
    FUNFEST_MISSION_APP_MESSAGE_WHITE = FUNFEST_MISSION_APP_MESSAGE_ITEM2,
    FUNFEST_MISSION_APP_MESSAGE_BLACK,
};

typedef struct {
    HeapID heapId;
    // A palette, characters and cells for each of the screen's own, the touch bar's and the record mark's
    u32 resources[FUNFEST_MISSION_APP_RESOURCE_COUNT];
    CellActor *lowerActors[FUNFEST_MISSION_APP_LOWER_ACTOR_COUNT];
    CellActor *upperActors[FUNFEST_MISSION_APP_UPPER_ACTOR_COUNT];
    CellActor *recordActors[FUNFEST_MISSION_APP_RECORD_ACTOR_COUNT];
    FunfestMissionAppGraphic *graphic;
    WifiList *wifiList;
    Font *font;
    PrintQueue *printQueue;
    MessageData *messageData[2];
    PrintWindow windows[FUNFEST_MISSION_APP_WINDOW_COUNT];
    WordSet *wordSet;
    // The result's message, its stream and what they need
    PrintStream *stream;
    TCBExManager *tcbManager;
    StringBuf *message;
    KeyCursor *keyCursor;
    AppPrintSystemCommon printCommon;
    FestivalEventParam *param;
    FestivalText *missionText;
    ArcTool *missionArc;
    FunfestMissionData *missions;
    LinkFestivalRanking ranking;
    FunfestMissionAppResult result;
    LinkFestivalBest *best;
    // The log's last lines as the festival has them, and as the screen keeps them
    FunfestMissionLogFApp *log;
    int logCount;
    FunfestMissionLogFAppEntry logEntries[FUNFEST_MISSION_LOG_FAPP_COUNT];
    // The line the scrolling log shows
    StringBuf *shownName;
    u32 shownScore;
    u32 shownTrainerId;
    int seq;
    // A FMISSION_APP_MODE_*
    int mode;
    u32 flags;
    // The scrolling log's position, in 1/256 pixels
    int scroll;
    // The frames and the step of the result's timeline
    int timer;
    int step;
    // What was last drawn of the mission
    int lastSeconds;
    int lastCount;
    int lastTotal;
    int lastScore;
    s16 *positions;
} FunfestMissionApp;

// fmission_app_draw.c
// mode is a FMISSION_APP_MODE_*
void FunfestMissionAppDraw_Init(FunfestMissionApp *work, u32 mode);
void FunfestMissionAppDraw_Free(FunfestMissionApp *work);
// Prints a string into a window at x, aligned by a PRINT_ALIGN_*
void FunfestMissionAppDraw_Print(FunfestMissionApp *work, int window, u32 x, u32 y, StringBuf *stringBuffer, u32 align,
                                 u16 color);
void FunfestMissionAppDraw_ClearWindow(FunfestMissionApp *work, int window);
// A value of the positions' table, which holds an x and a y for each position
s16 FunfestMissionAppDraw_GetPosition(FunfestMissionApp *work, u32 index);
void FunfestMissionAppDraw_SetActorAnim(FunfestMissionApp *work, int type, int index, u32 sequence);
void FunfestMissionAppDraw_SetActorVisible(FunfestMissionApp *work, int type, int index, BOOL visible);
BOOL FunfestMissionAppDraw_IsActorAnimActive(FunfestMissionApp *work, int type, int index);
void FunfestMissionAppDraw_SetActorPalette(FunfestMissionApp *work, int type, int index, u32 palette);
// Shows a number with the four digit actors from `first`, at x and y
void FunfestMissionAppDraw_SetNumber(FunfestMissionApp *work, int type, int first, int number, int digits, BOOL pad,
                                     int x, int y);
// Shows a time with the five actors from `first`: two digits, a colon and two digits
void FunfestMissionAppDraw_SetTime(FunfestMissionApp *work, int type, s32 first, int minutes, int seconds);
void FunfestMissionAppDraw_SetLevelIcon(FunfestMissionApp *work, int index);
// What of the sub screen is touched this frame: 0 for the return button
int FunfestMissionAppDraw_CheckTouch(FunfestMissionApp *work);
// Whether the message is still being printed
BOOL FunfestMissionAppDraw_UpdateMessage(FunfestMissionApp *work);
// Shows one of the result's messages in a window, at once or as a stream
void FunfestMissionAppDraw_ShowMessage(FunfestMissionApp *work, int window, int message, BOOL stream);
// How many more of an item the bag takes
int FunfestMissionAppDraw_GetItemRoom(FunfestMissionApp *work, u32 item);
// Draws or erases the cursor that waits for a key at the message's end
void FunfestMissionAppDraw_SetKeyCursor(FunfestMissionApp *work, BOOL shown);

#endif // POKEBW2_ENTRALINK_FUNFEST_MISSION_FUNFEST_MISSION_APP_DRAW_H
