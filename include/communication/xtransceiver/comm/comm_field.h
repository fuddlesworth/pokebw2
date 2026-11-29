#ifndef POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_FIELD_H
#define POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_FIELD_H

#include "types.h"
#include "communication/xtransceiver/xtransceiver_comm_xtransceiver.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "struct_decls.h"

// comm_tvt_field.c, overlay 198: the Xtransceiver's screen in the field, where the player starts or answers a call.
// The ROM has no string for the file, so the name is a guess. The names here are ours

#define OVERLAY_COMM_XTRANSCEIVER_FIELD_APP OVERLAY_ID(198)

// What event_comm_tvt.c (overlay 17) passes: the game, the parameter of the video chat that the screen fills in, and
// what is left to the event
typedef struct CommXtransceiverFieldParam CommXtransceiverFieldParam;

// How the screen was left, in CommXtransceiverFieldParam.mode
enum {
    // The event ends in the return warp from the Entralink
    COMM_XTRANSCEIVER_FIELD_MODE_ENTRALINK_RETURN,
    // The event starts the video chat
    COMM_XTRANSCEIVER_FIELD_MODE_VIDEO_CHAT,
    // The event just ends
    COMM_XTRANSCEIVER_FIELD_MODE_CLOSE,
};

struct CommXtransceiverFieldParam {
    GameSystem *gsys;
    GameData *gameData;
    SaveControl *save;
    // The parameter of the video chat (overlay 257): the screen sets unk4 to 1 to call or 2 to answer, and parentMac
    CommXtransceiverParam commParam;
    u32 padding1C;
    // COMM_TVT_FIELD_MODE_*
    u32 mode;
    u32 bgm;
    u32 exitArgument;
    u32 unused2C;
    u32 unused30;
};

// The symbol is still COMM_XTRANSCEIVER_FIELD_PROC_FUNCTIONS until it is renamed to
// COMM_XTRANSCEIVER_FIELD_PROC_FUNCTIONS, the name in the C file
extern const GameProcFunctions COMM_XTRANSCEIVER_FIELD_PROC_FUNCTIONS;

// The index of the friend who calls, or -1
int WirelessScanDwc_FindFriendInvite(WifiList *wifiList);

#endif // POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_FIELD_H
