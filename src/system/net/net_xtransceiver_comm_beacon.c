#include "system/net/net_xtransceiver_comm_beacon.h"
#include "types.h"
#include "communication/xtransceiver/comm/comm.h"
#include "system/net/net_wifi_list.h"
#include "system/player/player_my_status.h"

// What the main module reads of an Xtransceiver's beacon, as it finds the machines calling this one. The file's
// name is a guess

BOOL XtransceiverCommBeacon_IsFriendInvite(XtransceiverCommCommBeacon *beacon, WifiList *wifiList, const u8 *mac) {
    u8 i;
    u8 j;

    if (wifiList == NULL) {
        return FALSE;
    }
    for (i = 0; i < 3; i++) {
        BOOL match = TRUE;

        for (j = 0; j < 6; j++) {
            if (beacon->inviteMacs[i][j] != mac[j]) {
                match = FALSE;
                break;
            }
        }
        if (match == TRUE) {
            return WifiList_FindFriendByPlayerInfo(wifiList, &beacon->player, NULL);
        }
    }
    return FALSE;
}

u16 *XtransceiverCommBeacon_GetPlayerName(XtransceiverCommCommBeacon *beacon) {
    return GetPlayerName(&beacon->player);
}

u16 XtransceiverCommBeacon_GetTrainerID(XtransceiverCommCommBeacon *beacon) {
    return getTrainerID(&beacon->player);
}
