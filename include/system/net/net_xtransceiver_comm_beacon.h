#ifndef POKEBW2_SYSTEM_NET_NET_XTRANSCEIVER_COMM_BEACON_H
#define POKEBW2_SYSTEM_NET_NET_XTRANSCEIVER_COMM_BEACON_H

#include "types.h"
#include "struct_decls.h"

// What the main module reads of an Xtransceiver's beacon (app/comm_tvt/ctvt_comm.h's XtransceiverCommCommBeacon). The
// file's name and the functions' are ours

// Whether the beacon invites the machine of the MAC address and its player is among the friends
BOOL XtransceiverCommBeacon_IsFriendInvite(XtransceiverCommCommBeacon *beacon, WifiList *wifiList, const u8 *mac);
u16 *XtransceiverCommBeacon_GetPlayerName(XtransceiverCommCommBeacon *beacon);
u16 XtransceiverCommBeacon_GetTrainerID(XtransceiverCommCommBeacon *beacon);

#endif // POKEBW2_SYSTEM_NET_NET_XTRANSCEIVER_COMM_BEACON_H
