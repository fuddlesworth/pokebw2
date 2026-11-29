// The ROM names this file beacon_status.c.
#include "types.h"
#include "constants/arc.h"
#include "constants/text_banks.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "system/net/net_beacon_status.h"
#include "system/save_data/save_data_high_link.h"

// The game's beacon status, kept in GameData: among others, the greeting that the player's beacons send

// The game beacon's messages, and its default greeting ("Hiya!")
#define MESSAGE_GAME_BEACON TEXT_BANK_GAME_BEACON
#define MESSAGE_GAME_BEACON_DEFAULT_GREETING 21

#define BEACON_STATUS_GREETING_SIZE 9

BeaconStatus *BeaconStatus_Create(HeapID heapId, HeapID messageHeapId) {
    BeaconStatus *status = GFL_HeapAllocate(heapId, sizeof(BeaconStatus), TRUE, "beacon_status.c", 33);
    MessageData *messageData;
    StringBuf *greeting;
    u16 buf[BEACON_STATUS_GREETING_SIZE];

    status->greeting = GFL_StringBufCreate(BEACON_STATUS_GREETING_SIZE, heapId);
    status->givenName = GFL_StringBufCreate(0x10, heapId);
    status->givenPassPower = PASS_POWER_NONE;
    messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, MESSAGE_GAME_BEACON, messageHeapId);
    greeting = GFL_MessageDataLoadStringBufferNew(messageData, MESSAGE_GAME_BEACON_DEFAULT_GREETING);
    GFL_StringBufStoreString(greeting, buf, BEACON_STATUS_GREETING_SIZE);
    GFL_StringBufLoadString(status->greeting, buf);
    GFL_StringBufFree(greeting);
    GFL_MessageDataFree(messageData);
    return status;
}

void BeaconStatus_Free(BeaconStatus *status) {
    GFL_StringBufFree(status->givenName);
    GFL_StringBufFree(status->greeting);
    MI_CpuFill8(status, 0, sizeof(BeaconStatus));
    GFL_HeapFree(status);
}

GameBeaconInfoTable *BeaconStatus_GetInfoTable(BeaconStatus *status) {
    return &status->table;
}

u8 BeaconStatus_GetLogTop(BeaconStatus *status) {
    return status->logTop;
}

void BeaconStatus_SetLogTop(BeaconStatus *status, u8 value) {
    status->logTop = value;
}

StringBuf *BeaconStatus_GetGreeting(BeaconStatus *status) {
    return status->greeting;
}

u8 *BeaconStatus_GetGreetingChanged(BeaconStatus *status) {
    return status->greetingChanged;
}
