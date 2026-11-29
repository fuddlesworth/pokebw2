#ifndef POKEBW2_WIFI_BATTLE_MATCH_BATTLE_MATCH_P2P_MATCH_NET_H
#define POKEBW2_WIFI_BATTLE_MATCH_BATTLE_MATCH_P2P_MATCH_NET_H

// The commands the machines of the Wi-Fi Club's match board (overlay 173) send each other. The ROM has no name for
// the file: wifi_p2pmatch_net.c is our guess

#include "types.h"

// The commands' high byte
#define WIFIP2PMATCH_NET_COMMAND_BASE 0xa00

enum {
    WIFIP2PMATCH_NET_COMMAND_UNUSED0,
    WIFIP2PMATCH_NET_COMMAND_UNUSED1,
    WIFIP2PMATCH_NET_COMMAND_UNUSED2,
    WIFIP2PMATCH_NET_COMMAND_CONNECT_DATA,
    WIFIP2PMATCH_NET_COMMAND_PLAYER_INFO,
    WIFIP2PMATCH_NET_COMMAND_NEXT_SEQUENCE,
    WIFIP2PMATCH_NET_COMMAND_REGULATION,
    WIFIP2PMATCH_NET_COMMAND_PARTY,
    WIFIP2PMATCH_NET_COMMAND_CANCEL,
    WIFIP2PMATCH_NET_COMMAND_NUMBER,
};

// work is the match board's work, which the handlers get
void WifiP2PMatchNet_CommandInit(void *work);
void WifiP2PMatchNet_CommandExit(void *work);

#endif // POKEBW2_WIFI_BATTLE_MATCH_BATTLE_MATCH_P2P_MATCH_NET_H
