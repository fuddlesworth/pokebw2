#ifndef POKEBW2_MUSICAL_MUSICAL_COMM_FUNCTION_H
#define POKEBW2_MUSICAL_MUSICAL_COMM_FUNCTION_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "struct_decls.h"

// A slot of a player's equips that has no result yet: the prop's use has not been reported, so nothing is scored
#define MUSICAL_COMM_EQUIP_RESULT_NONE 0xff

// mus_comm_func.c, overlay 211, which the ROM names: the musical's communication between the players of a show

void MusicalComm_Boot(HeapID heapId, GameSystem *gsys, GameCommSystem *comm, u16 value);
void MusicalComm_Quit(MusCommWork *comm);
void MusicalComm_UpdateRole(MusCommWork *comm);
void MusicalComm_RegisterCommands(MusCommWork *comm);
void MusicalComm_SetUp(MusCommWork *comm, PlayerInfo *info, BoxPkm *pkm, GameCommSystem *gameComm, Ov210Work *ov210,
                       HeapID heapId);
// Sends a timing number to synchronize on, and whether the others reached it (or the connection failed)
void MusicalComm_SendTiming(MusCommWork *comm, u8 timing);
BOOL MusicalComm_IsTimingReached(MusCommWork *comm, u8 timing);
void MusicalComm_StartSendingSound(MusCommWork *comm);
// Whether the sound data has all arrived
BOOL MusicalComm_IsSoundReceived(MusCommWork *comm);
PlayerInfo *MusicalComm_GetPlayerInfo(MusCommWork *comm, u8 index);
BoxPkm *MusicalComm_GetPlayerPkm(MusCommWork *comm, u8 index);
MusicalPokemon *MusicalComm_GetPokemonByPosition(MusCommWork *comm, u8 index);
BOOL MusicalComm_IsProgramReceived(MusCommWork *comm);
BOOL MusicalComm_IsScriptReceived(MusCommWork *comm);
u8 MusicalComm_GetSelfPosition(MusCommWork *comm);
// The players' props on the stage: asks to use one, and whether it was sent; the prop each Pokémon uses (10 for
// none), which is then cleared; the position of the Pokémon in the limelight (4 or more for none), cleared with
// MusicalComm_ClearLimelightPosition; and the result of a prop's use
BOOL MusicalComm_RequestEquip(MusCommWork *comm, u8 equip);
void MusicalComm_SetEquipRequest(MusCommWork *comm, u8 pos, u8 equip);
u8 MusicalComm_GetEquipUsed(MusCommWork *comm, u8 pos);
void MusicalComm_ClearEquipUsed(MusCommWork *comm, u8 pos);
u8 MusicalComm_GetLimelightPosition(MusCommWork *comm);
void MusicalComm_ClearLimelightPosition(MusCommWork *comm);
void MusicalComm_QueueEquipResult(MusCommWork *comm, u8 pos, u8 equip, u32 result);
u8 MusicalComm_GetPlayerPosition(MusCommWork *comm, u8 index);
u16 *MusicalComm_GetPlayerMusicalId(MusCommWork *comm, u8 index);
BOOL MusicalComm_IsParent(MusCommWork *comm);
BOOL MusicalComm_AreAllInfoReceived(MusCommWork *comm);
BOOL MusicalComm_AreAllPokesReceived(MusCommWork *comm);
void MusicalComm_BeginDataTiming(MusCommWork *comm, u32 programPoints, u32 programNpcs);
void MusicalComm_BeginProgramTiming(MusCommWork *comm);
void MusicalComm_BeginSendPokemon(MusCommWork *comm, MusicalPokemon *pokemon);
u32 MusicalComm_GetProgramPoints(MusCommWork *comm);
u32 MusicalComm_GetProgramNpcs(MusCommWork *comm);
u8 MusicalComm_GetPlayerEquip(MusCommWork *comm, u8 index, u8 equip);
// The network init data, which overlay 174 gets as a number
const GFLNetInitData *MusicalComm_GetNetInitData(GameData *gameData);
// Its GameCommSystem callbacks for GAME_COMM_NO_MUSICAL (see game_comm.c)
void *MusicalComm_Init(u32 *seq, void *param);
BOOL MusicalComm_Exit(u32 *seq, void *param, void *work);
BOOL MusicalComm_ExitWait(u32 *seq, void *param, void *work);
void MusicalComm_Update(u32 *seq, void *param, void *work);

#endif // POKEBW2_MUSICAL_MUSICAL_COMM_FUNCTION_H
