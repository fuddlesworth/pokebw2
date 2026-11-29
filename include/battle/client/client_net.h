#ifndef POKEBW2_BATTLE_CLIENT_CLIENT_NET_H
#define POKEBW2_BATTLE_CLIENT_CLIENT_NET_H

// Overlay 167's link battle functions, which exchange the clients' data before a link battle starts

#include "types.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_command.h"
#include "pml/pml_chatot_voice.h"
#include "struct_decls.h"
#include "system/battle/battle_setup.h"

void BattleNet_Init(NetHandle *netHandle, u16 clientMask, HeapID heapId);
BOOL BattleNet_IsInitSynced(void);
void BattleNet_Exit(void);
// Whether the link failed
BOOL BattleNet_CheckError(void);
BOOL BattleNet_SendVersion(u8 clientId);
BOOL BattleNet_IsServerDecided(void);
BOOL BattleNet_IsServer(void);
u8 BattleNet_GetCommonVersion(void);
BOOL BattleNet_SendSyncData(BtlMainSyncData *data);
BOOL BattleNet_GetSyncData(BtlMainSyncData *data);
u8 BattleNet_SendParty(PokeParty *party);
BOOL BattleNet_ArePartiesReceived(void);
void BattleNet_BeginChatterExchange(void);
BOOL BattleNet_SendChatter(void *chatter);
BOOL BattleNet_AreChattersReceived(void);
PerapVoice *BattleNet_GetChatter(u8 clientId);
void BattleNet_EndChatterExchange(void);
BOOL BattleNet_SendPartyPacket(BtlNetPartyPacket *data);
BOOL BattleNet_IsClientPartyReceived(u8 clientId);
PokeParty *BattleNet_GetParty(u8 clientId);
void BattleNet_EndPartyExchange(void);
BOOL BattleNet_SendPlayerInfo(PlayerInfo *info);
BOOL BattleNet_ArePlayerInfosReceived(void);
PlayerInfo *BattleNet_GetPlayerInfo(u8 clientId);
BOOL BattleNet_SendTrainer(BtlSetupTrainer *trainer);
BOOL BattleNet_IsTrainerReceived(void);
// The trainer that arrived, until BattleNet_FreeTrainer
BattleCommTrainerData *BattleNet_GetTrainer(void);
void BattleNet_FreeTrainer(void);
void BattleNet_EndTrainerExchange(void);
void BattleNet_StartTiming(u8 id);
BOOL BattleNet_CheckTiming(u8 id);
// The server's commands and the clients' replies
BOOL BattleNet_SendServerCommand(u8 clientId, void *data, u32 size);
BOOL BattleNet_AreRepliesReceived(void);
u16 BattleNet_GetReply(u8 clientId, void **data);
void BattleNet_ResetReplies(void);
BOOL BattleNet_IsServerCommandReceived(void);
u16 BattleNet_GetServerCommand(void **data);
BOOL BattleNet_SendReply(void *data, u32 size);
BtlNetPartyPacket *BattleNet_CreatePartyPacket(u32 size, HeapID heapId);
void BattleNet_FreePartyPacket(BtlNetPartyPacket *packet);
void BattleNet_SetPartyPacket(BtlNetPartyPacket *packet, PokeParty *party, u8 clientId);

// The link battle's commands, registered from 0x100 by the events that start one
extern const NetCommand BATTLE_NET_COMMANDS[9];

#endif // POKEBW2_BATTLE_CLIENT_CLIENT_NET_H
