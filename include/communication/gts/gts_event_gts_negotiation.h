#ifndef POKEBW2_COMMUNICATION_GTS_GTS_EVENT_GTS_NEGOTIATION_H
#define POKEBW2_COMMUNICATION_GTS_GTS_EVENT_GTS_NEGOTIATION_H

// GTS Negotiation, started by the NetConnectGTSNegotiation script command

#include "types.h"
#include "struct_decls.h"

GameEvent *EventGtsNegotiation_Create(GameSystem *gsys, Field *field);
// Takes the field instead of a pointer to arguments
GameEvent *EventGtsNegotiation_CreateFromArgs(GameSystem *gsys, void *field);

#endif // POKEBW2_COMMUNICATION_GTS_GTS_EVENT_GTS_NEGOTIATION_H
