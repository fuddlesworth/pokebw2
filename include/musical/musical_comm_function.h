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
void MusicalComm_Quit(MusicalCommFunctionWork *comm);
void MusicalComm_UpdateRole(MusicalCommFunctionWork *comm);
void MusicalComm_RegisterCommands(MusicalCommFunctionWork *comm);
void MusicalComm_SetUp(MusicalCommFunctionWork *comm, PlayerInfo *info, BoxPkm *pkm, GameCommSystem *gameComm,
                       Ov210Work *ov210, HeapID heapId);
// Sends a timing number to synchronize on, and whether the others reached it (or the connection failed)
void MusicalComm_SendTiming(MusicalCommFunctionWork *comm, u8 timing);
BOOL MusicalComm_IsTimingReached(MusicalCommFunctionWork *comm, u8 timing);
void MusicalComm_StartSendingSound(MusicalCommFunctionWork *comm);
// Whether the sound data has all arrived
BOOL MusicalComm_IsSoundReceived(MusicalCommFunctionWork *comm);
PlayerInfo *MusicalComm_GetPlayerInfo(MusicalCommFunctionWork *comm, u8 index);
BoxPkm *MusicalComm_GetPlayerPkm(MusicalCommFunctionWork *comm, u8 index);
MusicalPokemon *MusicalComm_GetPokemonByPosition(MusicalCommFunctionWork *comm, u8 index);
BOOL MusicalComm_IsProgramReceived(MusicalCommFunctionWork *comm);
BOOL MusicalComm_IsScriptReceived(MusicalCommFunctionWork *comm);
u8 MusicalComm_GetSelfPosition(MusicalCommFunctionWork *comm);
// The players' props on the stage: asks to use one, and whether it was sent; the prop each Pokémon uses (10 for
// none), which is then cleared; the position of the Pokémon in the limelight (4 or more for none), cleared with
// MusicalComm_ClearLimelightPosition; and the result of a prop's use
BOOL MusicalComm_RequestEquip(MusicalCommFunctionWork *comm, u8 equip);
void MusicalComm_SetEquipRequest(MusicalCommFunctionWork *comm, u8 pos, u8 equip);
u8 MusicalComm_GetEquipUsed(MusicalCommFunctionWork *comm, u8 pos);
void MusicalComm_ClearEquipUsed(MusicalCommFunctionWork *comm, u8 pos);
u8 MusicalComm_GetLimelightPosition(MusicalCommFunctionWork *comm);
void MusicalComm_ClearLimelightPosition(MusicalCommFunctionWork *comm);
void MusicalComm_QueueEquipResult(MusicalCommFunctionWork *comm, u8 pos, u8 equip, u32 result);
u8 MusicalComm_GetPlayerPosition(MusicalCommFunctionWork *comm, u8 index);
u16 *MusicalComm_GetPlayerMusicalId(MusicalCommFunctionWork *comm, u8 index);
BOOL MusicalComm_IsParent(MusicalCommFunctionWork *comm);
BOOL MusicalComm_AreAllInfoReceived(MusicalCommFunctionWork *comm);
BOOL MusicalComm_AreAllPokesReceived(MusicalCommFunctionWork *comm);
void MusicalComm_BeginDataTiming(MusicalCommFunctionWork *comm, u32 programPoints, u32 programNpcs);
void MusicalComm_BeginProgramTiming(MusicalCommFunctionWork *comm);
void MusicalComm_BeginSendPokemon(MusicalCommFunctionWork *comm, MusicalPokemon *pokemon);
u32 MusicalComm_GetProgramPoints(MusicalCommFunctionWork *comm);
u32 MusicalComm_GetProgramNpcs(MusicalCommFunctionWork *comm);
u8 MusicalComm_GetPlayerEquip(MusicalCommFunctionWork *comm, u8 index, u8 equip);
// The network init data, which overlay 174 gets as a number
const GFLNetInitData *MusicalComm_GetNetInitData(GameData *gameData);
// Its GameCommSystem callbacks for GAME_COMM_NO_MUSICAL (see game_comm.c)
void *MusicalComm_Init(u32 *seq, void *param);
BOOL MusicalComm_Exit(u32 *seq, void *param, void *work);
BOOL MusicalComm_ExitWait(u32 *seq, void *param, void *work);
void MusicalComm_Update(u32 *seq, void *param, void *work);

#endif // POKEBW2_MUSICAL_MUSICAL_COMM_FUNCTION_H
