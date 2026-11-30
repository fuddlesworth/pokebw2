// The Union Room's net commands from 0x1400 that the machines send each other, with the senders for them. The file's
// name is a guess: the ROM only shows that it is a file of its own, between union_main.c and union_subproc.c, by the
// assert file name ("") that its asserts share
#include "types.h"
#include "app/party_list/party_list.h"
#include "app/pokemon_status/pokemon_status.h"
#include "communication/communication_comm_entry_menu.h"
#include "communication/pokemon_trade/pokemon_trade.h"
#include "communication/union/union_app.h"
#include "communication/union/union_colosseum.h"
#include "communication/union/union_comm.h"
#include "communication/union/union_main.h"
#include "communication/union/union_message.h"
#include "communication/union/union_oneself.h"
#include "constants/zones.h"
#include "demo/evolution/evolution_demo.h"
#include "field/event/event_colosseum_battle.h"
#include "field/event/event_map_change.h"
#include "field/map/map.h"
#include "field/map/map_controller.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_command.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_handle.h"
#include "gfl/task/task_gf_overlay.h"
#include "nitro/fx.h"
#include "nitro/os.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_field_event.h"
#include "system/game/game_system.h"
#include "system/join_avenue/join_avenue_data.h"
#include "system/net/net_game_comm.h"
#include "system/net/net_wifi_list.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_field_sound.h"
#include "system/sound/sound_system.h"
#include "system/zone/zone_data.h"
#include "wifi/net/net_sync.h"

// The net commands, from UNION_NET_COMMAND_BASE
#define UNION_NET_COMMAND_BASE 0x1400
enum {
    UNION_NET_COMMAND_GROUP_DONE = UNION_NET_COMMAND_BASE,
    UNION_NET_COMMAND_ACTIVITY,
    UNION_NET_COMMAND_ACTIVITY_REPLY,
    UNION_NET_COMMAND_MAC,
    UNION_NET_COMMAND_CONNECT_REPLY,
    UNION_NET_COMMAND_PLAYER_INFO,
    UNION_NET_COMMAND_CARD_A,
    UNION_NET_COMMAND_COLOSSEUM_MEMBER,
    UNION_NET_COMMAND_COLOSSEUM_ENTRY_RESULT,
    UNION_NET_COMMAND_COLOSSEUM_ENTRY_CANCEL,
    UNION_NET_COMMAND_ENTRY_REQUEST,
    UNION_NET_COMMAND_ENTRY_REPLY_2,
    UNION_NET_COMMAND_ENTRY_REPLY_1,
    UNION_NET_COMMAND_ENQUEUE,
    UNION_NET_COMMAND_TURN,
    UNION_NET_COMMAND_REQUEST_STATUS,
    UNION_NET_COMMAND_STATUS,
    UNION_NET_COMMAND_APP_PROFILE,
    UNION_NET_COMMAND_PROFILE,
    UNION_NET_COMMAND_CONFIRM_PROFILE,
    UNION_NET_COMMAND_LEAVE,
    UNION_NET_COMMAND_JOIN_AVENUE,
};

void *UnionNet_GetRecvBuffer(int netId, void *work, int size) {
    UnionSystem *unisys = work;

    GFL_ASSERT_MESSAGE(size <= 0x800, "size=%x, recv_size=%x\n", size, 0x800);
    return unisys->recvBuf[netId];
}

void UnionNet_RecvGroupDone(int netId, int size, const void *data, void *work, NetHandle *handle) {
    UnionSystem *unisys = work;

    UnionComm_ActivateGroup(unisys);
    unisys->situ.mycomm.doneMask |= (u8)(1 << netId);
}

BOOL UnionMain_SendGroupDone(void) {
    return GFL_NetSendCommand(NetHandle_GetOwn(), UNION_NET_COMMAND_GROUP_DONE, 0, NULL);
}

void UnionNet_RecvActivity(int netId, int size, const void *data, void *work, NetHandle *handle) {
    UnionSystem *unisys = work;
    UnionSelf *self = &unisys->situ;
    const u32 *value = data;

    if (netId != GFL_NetGetHandleNetId(NetHandle_GetOwn())) {
        self->mycomm.chosenActivity = *value;
    }
}

BOOL UnionMain_SendActivity(u32 value) {
    return GFL_NetSendCommand(NetHandle_GetOwn(), UNION_NET_COMMAND_ACTIVITY, sizeof(u32), &value);
}

void UnionNet_RecvActivityReply(int netId, int size, const void *data, void *work, NetHandle *handle) {
    UnionSystem *unisys = work;
    UnionSelf *self = &unisys->situ;
    const u32 *value = data;

    if (netId != GFL_NetGetHandleNetId(NetHandle_GetOwn())) {
        self->mycomm.activityReply = *value;
    }
}

BOOL UnionMain_SendActivityReply(u32 value) {
    return GFL_NetSendCommand(NetHandle_GetOwn(), UNION_NET_COMMAND_ACTIVITY_REPLY, sizeof(u32), &value);
}

void UnionNet_RecvMac(int netId, int size, const void *data, void *work, NetHandle *handle) {
    UnionSystem *unisys = work;
    UnionSelf *self = &unisys->situ;

    if (netId != GFL_NetGetHandleNetId(NetHandle_GetOwn())) {
        MI_CpuCopy8(data, self->mycomm.connectedMac, 8);
    }
}

BOOL UnionMain_SendMac(void) {
    u8 mac[8];

    MI_CpuFill8(mac, 0, sizeof(mac));
    OS_GetMacAddress(mac);
    mac[6] = 1;
    return GFL_NetSendCommand(NetHandle_GetOwn(), UNION_NET_COMMAND_MAC, sizeof(mac), mac);
}

void UnionNet_RecvConnectReply(int netId, int size, const void *data, void *work, NetHandle *handle) {
    UnionSystem *unisys = work;
    UnionSelf *self = &unisys->situ;
    const u32 *value = data;

    if (netId != GFL_NetGetHandleNetId(NetHandle_GetOwn())) {
        self->mycomm.connectReply = *value;
    }
}

BOOL UnionMain_SendConnectReply(u32 value) {
    return GFL_NetSendCommand(NetHandle_GetOwn(), UNION_NET_COMMAND_CONNECT_REPLY, sizeof(u32), &value);
}

void UnionNet_RecvPlayerInfo(int netId, int size, const void *data, void *work, NetHandle *handle) {
    UnionSystem *unisys = work;

    PlayerInfo_Copy(data, GameData_GetPlayerInfoByNetID(unisys->param->gameData, netId));
    unisys->situ.mycomm.infoReceivedMask |= (u8)(1 << netId);
}

BOOL UnionMain_SendPlayerInfo(UnionSystem *unisys) {
    return GFL_NetSendCommand(NetHandle_GetOwn(), UNION_NET_COMMAND_PLAYER_INFO, PlayerInfo_GetSize(),
                              GetGameDataPlayerInfo(unisys->param->gameData));
}

void UnionNet_RecvCard(int netId, int size, const void *data, void *work, NetHandle *handle) {
    UnionSystem *unisys = work;
    UnionSelf *self = &unisys->situ;

    if (netId != GFL_NetGetHandleNetId(NetHandle_GetOwn())) {
        self->mycomm.recvFlag = 1;
        MI_CpuCopy8(data, unisys->alloc.target_card, size);
    }
}

BOOL UnionMain_SendCard(UnionSystem *unisys) {
    GFL_ASSERT(unisys->alloc.my_card != NULL);
    return GFL_NetSendCommandToMachine(NetHandle_GetOwn(), 0xff, UNION_NET_COMMAND_CARD_A, 0x6c4, unisys->alloc.my_card,
                                       TRUE, FALSE, TRUE);
}

BOOL UnionMain_SendCardHead(UnionSystem *unisys) {
    GFL_ASSERT(unisys->alloc.my_card != NULL);
    return GFL_NetSendCommandToMachine(NetHandle_GetOwn(), 0xff, UNION_NET_COMMAND_CARD_A, 0x678, unisys->alloc.my_card,
                                       TRUE, FALSE, TRUE);
}

void UnionNet_RecvColosseumMember(int netId, int size, const void *data, void *work, NetHandle *handle) {
    UnionSystem *unisys = work;
    UnionColosseum *colosseum = unisys->colosseum_system;
    GameData *gameData = GSYS_GetGameData(unisys->param->gsys);
    u8 mac[8];

    if (colosseum == NULL || colosseum->commPlayer == NULL || colosseum->entryMenu == NULL) {
        GFL_ASSERT(0);
        return;
    }
    OS_GetMacAddress(mac);
    CommEntryMenu_AddEntry(colosseum->entryMenu, netId, GetGameDataPlayerInfo(gameData),
                           ((const ColosseumMember *)data)->autoAccept, mac);
}

void UnionNet_RecvColosseumEntryResult(int netId, int size, const void *data, void *work, NetHandle *handle) {
    UnionSystem *unisys = work;
    UnionColosseum *colosseum = unisys->colosseum_system;
    const u32 *value = data;

    if (colosseum == NULL) {
        GFL_ASSERT(0);
        return;
    }
    colosseum->entryResult = *value;
}

void UnionNet_RecvColosseumEntryCancel(int netId, int size, const void *data, void *work, NetHandle *handle) {
    UnionSystem *unisys = work;
    UnionColosseum *colosseum = unisys->colosseum_system;

    if (colosseum == NULL) {
        GFL_ASSERT(0);
        return;
    }
    colosseum->entryCancelled = 1;
}

BOOL UnionMain_SendColosseumEntryCancel(void) {
    return GFL_NetSendCommand(NetHandle_GetOwn(), UNION_NET_COMMAND_COLOSSEUM_ENTRY_CANCEL, 0, NULL);
}

void UnionNet_RecvEntryRequest(int netId, int size, const void *data, void *work, NetHandle *handle) {
    UnionSystem *unisys = work;

    if (unisys->alloc.uniapp == NULL) {
        GFL_ASSERT(0);
        unisys->entryRepliedTo |= (u8)(1 << netId);
        return;
    }
    if (UnionApp_RequestEntry(unisys->alloc.uniapp, netId) == TRUE) {
        unisys->entryAcceptedTo |= (u8)(1 << netId);
    } else {
        unisys->entryRepliedTo |= (u8)(1 << netId);
    }
}

BOOL UnionMain_SendEntryRequest(UnionSystem *unisys) {
    NetHandle *handle;
    u32 size;

    unisys->entryReply = 0;
    handle = NetHandle_GetOwn();
    size = PlayerInfo_GetSize();
    return GFL_NetSendCommandToMachine(handle, 0, UNION_NET_COMMAND_ENTRY_REQUEST, size,
                                       GetGameDataPlayerInfo(unisys->param->gameData), TRUE, FALSE, FALSE);
}

void UnionNet_RecvEntryReply2(int netId, int size, const void *data, void *work, NetHandle *handle) {
    UnionSystem *unisys = work;

    unisys->entryReply = 2;
}

BOOL UnionMain_SendEntryReply2(u8 sendTo) {
    return GFL_NetSendCommandToBits(NetHandle_GetOwn(), sendTo, UNION_NET_COMMAND_ENTRY_REPLY_2, 0, NULL, TRUE, FALSE,
                                    FALSE);
}

void UnionNet_RecvEntryReply1(int netId, int size, const void *data, void *work, NetHandle *handle) {
    UnionSystem *unisys = work;

    unisys->entryReply = 1;
}

BOOL UnionMain_SendEntryReply1(u8 sendTo) {
    return GFL_NetSendCommandToBits(NetHandle_GetOwn(), sendTo, UNION_NET_COMMAND_ENTRY_REPLY_1, 0, NULL, TRUE, FALSE,
                                    FALSE);
}

void UnionNet_RecvEnqueue(int netId, int size, const void *data, void *work, NetHandle *handle) {
    UnionSystem *unisys = work;

    if (GFL_NetIsParent()) {
        if (unisys->alloc.uniapp == NULL) {
            GFL_ASSERT(unisys->alloc.uniapp != NULL);
            return;
        }
        UnionApp_Enqueue(unisys->alloc.uniapp, netId);
    }
}

BOOL UnionMain_SendEnqueue(void) {
    return GFL_NetSendCommandToMachine(NetHandle_GetOwn(), 0, UNION_NET_COMMAND_ENQUEUE, 0, NULL, TRUE, FALSE, FALSE);
}

void UnionNet_RecvTurn(int netId, int size, const void *data, void *work, NetHandle *handle) {
    UnionSystem *unisys = work;

    if (unisys->alloc.uniapp == NULL) {
        GFL_ASSERT(unisys->alloc.uniapp != NULL);
        return;
    }
    UnionApp_SetTurnReceived(unisys->alloc.uniapp);
}

BOOL UnionMain_SendTurn(u8 netId) {
    return GFL_NetSendCommandToMachine(NetHandle_GetOwn(), netId, UNION_NET_COMMAND_TURN, 0, NULL, TRUE, FALSE, FALSE);
}

void UnionNet_RecvRequestStatus(int netId, int size, const void *data, void *work, NetHandle *handle) {
    UnionSystem *unisys = work;

    if (GFL_NetIsParent()) {
        if (unisys->alloc.uniapp == NULL) {
            GFL_ASSERT(unisys->alloc.uniapp != NULL);
            return;
        }
        UnionApp_RequestSendStatus(unisys->alloc.uniapp, netId);
    }
}

BOOL UnionMain_SendRequestStatus(void) {
    return GFL_NetSendCommandToMachine(NetHandle_GetOwn(), 0, UNION_NET_COMMAND_REQUEST_STATUS, 0, NULL, TRUE, FALSE,
                                       FALSE);
}

void UnionNet_RecvStatus(int netId, int size, const void *data, void *work, NetHandle *handle) {
    UnionSystem *unisys = work;

    if (GFL_NetIsParent() != TRUE) {
        if (unisys->alloc.uniapp == NULL) {
            GFL_ASSERT(0);
            return;
        }
        UnionApp_ReceiveStatus(unisys->alloc.uniapp, data);
    }
}

BOOL UnionMain_SendStatus(const UnionAppStatus *status, u8 sendTo) {
    NetHandle *handle = NetHandle_GetOwn();

    return GFL_NetSendCommandToBits(handle, sendTo, UNION_NET_COMMAND_STATUS, UnionApp_GetStatusSize(), status, TRUE,
                                    FALSE, FALSE);
}

void UnionNet_RecvAppProfile(int netId, int size, const void *data, void *work, NetHandle *handle) {
    UnionSystem *unisys = work;

    if (unisys->alloc.uniapp == NULL) {
        GFL_ASSERT(0);
        return;
    }
    UnionApp_SetMemberProfile(unisys->alloc.uniapp, unisys, netId, (UnionAppMember *)data);
    UnionApp_RequestSendProfile(unisys->alloc.uniapp, netId);
}

BOOL UnionMain_SendAppProfile(u8 sendTo, const PlayerInfo *info) {
    UnionAppMember member;

    MI_CpuFill8(&member, 0, sizeof(UnionAppMember));
    member.info = *info;
    OS_GetMacAddress(member.mac);
    return GFL_NetSendCommandToBits(NetHandle_GetOwn(), sendTo, UNION_NET_COMMAND_APP_PROFILE, sizeof(UnionAppMember),
                                    &member, TRUE, FALSE, FALSE);
}

void UnionNet_RecvProfile(int netId, int size, const void *data, void *work, NetHandle *handle) {
    UnionSystem *unisys = work;

    if (unisys->alloc.uniapp == NULL) {
        GFL_ASSERT(0);
        return;
    }
    UnionApp_SetMemberProfile(unisys->alloc.uniapp, unisys, netId, (UnionAppMember *)data);
}

BOOL UnionMain_SendProfile(u8 sendTo, const UnionAppMember *member) {
    return GFL_NetSendCommandToBits(NetHandle_GetOwn(), sendTo, UNION_NET_COMMAND_PROFILE, sizeof(UnionAppMember),
                                    member, TRUE, FALSE, FALSE);
}

void UnionNet_RecvConfirmProfile(int netId, int size, const void *data, void *work, NetHandle *handle) {
    UnionSystem *unisys = work;

    if (netId != GFL_NetGetHandleNetId(NetHandle_GetOwn())) {
        if (unisys->alloc.uniapp == NULL) {
            GFL_ASSERT(0);
            return;
        }
        UnionApp_SetMemberProfile(unisys->alloc.uniapp, unisys, netId, (UnionAppMember *)data);
        UnionApp_ConfirmEntry(unisys->alloc.uniapp, netId);
    }
}

BOOL UnionMain_SendConfirmProfile(u8 sendTo, const PlayerInfo *info) {
    UnionAppMember member;

    MI_CpuFill8(&member, 0, sizeof(UnionAppMember));
    member.info = *info;
    OS_GetMacAddress(member.mac);
    return GFL_NetSendCommandToBits(NetHandle_GetOwn(), sendTo, UNION_NET_COMMAND_CONFIRM_PROFILE,
                                    sizeof(UnionAppMember), &member, TRUE, FALSE, FALSE);
}

void UnionNet_RecvLeave(int netId, int size, const void *data, void *work, NetHandle *handle) {
    UnionSystem *unisys = work;
    const u8 *leftNetId = data;

    if (netId != GFL_NetGetHandleNetId(NetHandle_GetOwn())) {
        if (unisys->alloc.uniapp == NULL) {
            GFL_ASSERT(0);
            return;
        }
        UnionApp_OnLeave(unisys->alloc.uniapp, *leftNetId);
    }
}

void UnionNet_RecvJoinAvenue(int netId, int size, const void *data, void *work, NetHandle *handle) {
    UnionSystem *unisys = work;
    UnionSelf *self = &unisys->situ;
    JoinAvenueSave *joinAvenue = SaveControl_GetJoinAvenue(GameData_GetSaveControl(unisys->param->gameData));

    if (netId != GFL_NetGetHandleNetId(NetHandle_GetOwn())) {
        self->mycomm.joinAvenueReceived = 1;
        JoinAvenuePerson_SetParam((JoinAvenuePerson *)data, JOIN_AVENUE_PARAM_ARRIVAL_METHOD,
                                  JOIN_AVENUE_ARRIVAL_UNION_ROOM);
        JoinAvenue_Add(joinAvenue, unisys->param->gameData, (void *)data, TRUE);
    }
}

BOOL UnionMain_SendLeave(u8 sendTo, u8 leftNetId) {
    return GFL_NetSendCommandToBits(NetHandle_GetOwn(), sendTo, UNION_NET_COMMAND_LEAVE, 1, &leftNetId, TRUE, FALSE,
                                    FALSE);
}

BOOL UnionMain_SendJoinAvenue(UnionSystem *unisys) {
    JoinAvenuePerson_InitPlayer(&unisys->joinPerson, GSYS_GetGameData(unisys->param->gsys));
    return GFL_NetSendCommandToMachine(NetHandle_GetOwn(), 0xff, UNION_NET_COMMAND_JOIN_AVENUE,
                                       sizeof(JoinAvenuePerson), &unisys->joinPerson, TRUE, FALSE, TRUE);
}
