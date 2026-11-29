#ifndef POKEBW2_COMMUNICATION_XTRANSCEIVER_XTRANSCEIVER_COMM_XTRANSCEIVER_H
#define POKEBW2_COMMUNICATION_XTRANSCEIVER_XTRANSCEIVER_COMM_XTRANSCEIVER_H

#include "types.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "struct_decls.h"

// Video chat with the Xtransceiver
#define OVERLAY_COMM_XTRANSCEIVER OVERLAY_ID(257)

// How the Xtransceiver starts
enum {
    COMM_XTRANSCEIVER_START_WAIT,
    COMM_XTRANSCEIVER_START_CALL,
    // Answering the call of parentMac
    COMM_XTRANSCEIVER_START_ANSWER,
    // Over the connection that exists, the Wi-Fi Club's
    COMM_XTRANSCEIVER_START_EXISTING,
};

struct CommXtransceiverParam {
    GameData *gameData;
    // A COMM_TVT_START_*
    u32 startMode;
    u8 parentMac[6];
};

extern GameProcFunctions COMM_XTRANSCEIVER_PROC_FUNCTIONS;

#endif // POKEBW2_COMMUNICATION_XTRANSCEIVER_XTRANSCEIVER_COMM_XTRANSCEIVER_H
