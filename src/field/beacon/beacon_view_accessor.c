#include "types.h"
#include "field/beacon/beacon_view.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/text/text_string_buffer.h"
#include "system/net/net_beacon_status.h"
#include "system/net/net_funfest_mission_beacon.h"
#include "system/net/net_game_beacon.h"
#include "system/save_data/save_data_high_link.h"
#include "system/system_funfest_mission.h"
#include "system/system_link_festival.h"

// What the beacon view reads and writes in the festival's work and the game's beacon status. The ROM has no name for
// this file; "beacon_view_accessor.c" is a guess from overlay 85's "fmission_log_accessor_fv.c", which is at the same
// place in the Funfest mission's view

BOOL BeaconView_GetMissionOffer(LinkFestival *festival, FunfestMissionConfig *dest, StringBuf *name) {
    int i;
    FunfestMissionOffers *offers = &festival->offers;

    if (offers->count == 0) {
        return FALSE;
    }
    for (i = 0; i < offers->count; i++) {
        if (offers->entries[i].config.info.isSpecial && FunfestMissionConfig_HasTimeLeft(&offers->entries[i].config)) {
            GFL_StringBufLoadFixedString(name, offers->entries[i].name, 8);
            *dest = offers->entries[i].config;
            return TRUE;
        }
    }
    for (i = 0; i < offers->count; i++) {
        if (FunfestMissionConfig_HasTimeLeft(&offers->entries[i].config)) {
            GFL_StringBufLoadFixedString(name, offers->entries[i].name, 8);
            *dest = offers->entries[i].config;
            return TRUE;
        }
    }
    GFL_StringBufClear(name);
    return FALSE;
}

void BeaconStatus_AddRecord(BeaconStatus *status, u8 record) {
    int i;

    for (i = 0; i < status->recordCount; i++) {
        if (status->records[i] == record) {
            return;
        }
    }
    status->records[status->recordCount++] = record;
}

u8 BeaconStatus_GetRecord(BeaconStatus *status) {
    return status->records[0];
}

void BeaconStatus_PopRecord(BeaconStatus *status) {
    if (status->recordCount != 0) {
        status->recordCount--;
        MI_CpuCopy8(&status->records[1], &status->records[0], status->recordCount);
        status->records[status->recordCount] = BEACON_VIEW_RECORD_NONE;
    }
}

void BeaconStatus_SetGivenPassPower(BeaconStatus *status, u32 passPower, const StringBuf *name) {
    status->givenPassPower = passPower;
    GFL_StringBufCopy(status->givenName, name);
}

u32 BeaconStatus_GetGivenPassPower(BeaconStatus *status, StringBuf *name) {
    if (status->givenPassPower != PASS_POWER_NONE) {
        GFL_StringBufCopy(name, status->givenName);
        return status->givenPassPower;
    }
    GFL_StringBufClear(name);
    return PASS_POWER_NONE;
}

void BeaconStatus_ClearGivenPassPower(BeaconStatus *status) {
    status->givenPassPower = PASS_POWER_NONE;
    GFL_StringBufClear(status->givenName);
}
