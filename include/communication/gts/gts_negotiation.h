#ifndef POKEBW2_COMMUNICATION_GTS_GTS_NEGOTIATION_H
#define POKEBW2_COMMUNICATION_GTS_GTS_NEGOTIATION_H

#include "types.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "struct_decls.h"

#define OVERLAY_GTS_NEGOTIATION OVERLAY_ID(195)

// What the search leaves in GtsNegotiationParam's result
enum {
    GTS_NEGOTIATION_RESULT_RETRY_LOGIN,
    GTS_NEGOTIATION_RESULT_EXIT,
    // A partner is being searched for or was found: anyone, or one of the people of the Pal Pad
    GTS_NEGOTIATION_RESULT_ANYONE,
    GTS_NEGOTIATION_RESULT_RENDEZVOUS,
};

#define GTS_NEGOTIATION_MET_COUNT 100

// What a player searched with, which the two machines send each other: the level range and the kind of their Pokémon
typedef struct {
    u32 level;
    u32 kind;
} GtsNegotiationRequest;

typedef struct {
    GameData *gameData;
    // This player's request, then the partner's
    GtsNegotiationRequest requests[2];
    // Copies of the player's info
    PlayerInfo *playerInfo;
    PlayerInfo *playerInfo2;
    // The IDs of the partners found before, which are not matched again, and where the next one goes
    u32 metIds[GTS_NEGOTIATION_MET_COUNT];
    int metIndex;
    // A GTSNEGO_RESULT_*
    u32 result;
} GtsNegotiationParam;

extern const GameProcFunctions GTS_NEGOTIATION_PROC_FUNCTIONS;

#endif // POKEBW2_COMMUNICATION_GTS_GTS_NEGOTIATION_H
