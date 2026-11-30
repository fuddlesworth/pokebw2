#include "types.h"
#include "gfl/net/net_command.h"
#include "struct_decls.h"
#include "wifi/battle_match/battle_match_p2p_match.h"
#include "wifi/battle_match/battle_match_p2p_match_net.h"

// The command table of the Wi-Fi Club's match board. The ROM has no name for this file, and the name is a guess; the
// handlers that do something are in wifi_p2pmatch.c

static const NetCommand *WifiP2PMatchNet_CommandTableGet(void);
static int WifiP2PMatchNet_CommandNumberGet(void);
static void WifiP2PMatchNet_RecvUnused0(int netId, int size, const void *data, void *work, NetHandle *handle);
static void WifiP2PMatchNet_RecvUnused1(int netId, int size, const void *data, void *work, NetHandle *handle);
static void WifiP2PMatchNet_RecvUnused2(int netId, int size, const void *data, void *work, NetHandle *handle);

// clang-format off
static const NetCommand sWifiP2PMatchNetCommands[WIFI_P2P_MATCH_NET_COMMAND_NUMBER] = {
    { WifiP2PMatchNet_RecvUnused0, NULL },
    { WifiP2PMatchNet_RecvUnused1, NULL },
    { WifiP2PMatchNet_RecvUnused2, NULL },
    { WifiP2PMatch_RecvConnectData, NULL },
    { WifiP2PMatch_RecvPlayerInfo, NULL },
    { WifiP2PMatch_RecvNextSequence, NULL },
    { WifiP2PMatch_RecvRegulation, NULL },
    { WifiP2PMatch_RecvParty, WifiP2PMatch_GetPartyRecvBuffer },
    { WifiP2PMatch_RecvCancel, NULL },
};

// clang-format on

static const NetCommand *WifiP2PMatchNet_CommandTableGet(void) {
    return sWifiP2PMatchNetCommands;
}

static int WifiP2PMatchNet_CommandNumberGet(void) {
    return WIFI_P2P_MATCH_NET_COMMAND_NUMBER;
}

void WifiP2PMatchNet_CommandInit(void *work) {
    const NetCommand *commands = WifiP2PMatchNet_CommandTableGet();
    int num = WifiP2PMatchNet_CommandNumberGet();

    NetCommand_AddTable(WIFI_P2P_MATCH_NET_COMMAND_BASE, commands, num, work);
}

void WifiP2PMatchNet_CommandExit(void *work) {
    NetCommand_RemoveTable(WIFI_P2P_MATCH_NET_COMMAND_BASE);
}

static void WifiP2PMatchNet_RecvUnused0(int netId, int size, const void *data, void *work, NetHandle *handle) {
    if (work == NULL) {
        return;
    }
}

static void WifiP2PMatchNet_RecvUnused1(int netId, int size, const void *data, void *work, NetHandle *handle) {
    if (work == NULL) {
        return;
    }
}

static void WifiP2PMatchNet_RecvUnused2(int netId, int size, const void *data, void *work, NetHandle *handle) {
    if (work == NULL) {
        return;
    }
}
