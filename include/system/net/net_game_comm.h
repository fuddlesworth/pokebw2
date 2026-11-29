#ifndef POKEBW2_SYSTEM_NET_NET_GAME_COMM_H
#define POKEBW2_SYSTEM_NET_NET_GAME_COMM_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// Names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0), except GameCommSystem_Create,
// GameCommSystem_Main, GameCommSystem_FieldCreate, GameCommSystem_FieldDelete, GameCommSystem_Boot,
// GameCommSystem_IsTransitioning, GameCommSystem_GetWork, GameCommSystem_GetLastCommNumber and
// GameCommSystem_ExitRequest

// The game's communication system (game_comm.c): it runs one communication at a time, identified by a GameCommNumber
enum GameCommNumber {
    GAME_COMM_NO_NULL,
    // The field's beacon search (overlay 12's game_beacon_search.c)
    GAME_COMM_NO_BEACON_SEARCH,
    // Entralink (Intrude_GetCommWork), which has no callbacks of its own here
    GAME_COMM_NO_INTRUDE,
    // The Union Room (overlay 28)
    GAME_COMM_NO_UNION,
    // The musical (overlay 211)
    GAME_COMM_NO_MUSICAL,
    // Runs the beacon search's callbacks too
    GAME_COMM_NO_UNK5,
    GAME_COMM_NO_MAX,
};

// How many players GameCommSys keeps in its log of the last ones met
#define GAME_COMM_LOG_COUNT 6

// Called when a communication has ended. exitRequestAgain is whether an exit was requested again while it was exiting
typedef void (*GameCommExitCallback)(void *arg, BOOL exitRequestAgain);

GameCommSys *GameCommSystem_Create(HeapID heapId, GameData *gameData);
void FreeGameComm(GameCommSys *comm);
// Runs the current communication's callbacks; called once a frame
void GameCommSystem_Main(GameCommSys *comm);
// Call the current communication's callbacks for the field being created and deleted
void GameCommSystem_FieldCreate(GameCommSys *comm, Field *field);
void GameCommSystem_FieldDelete(GameCommSys *comm, Field *field);
// Starts a communication, which gets param in its callbacks
void GameCommSystem_Boot(GameCommSys *comm, u8 commNumber, void *param);
void GameCommSystem_ExitRequest(GameCommSys *comm);
// The running communication's GameCommNumber, or GAME_COMM_NO_NULL
u8 GameCommSystem_BootCheck(GameCommSys *comm);
// Whether a communication is running but booting or exiting
BOOL GameCommSystem_IsTransitioning(GameCommSys *comm);
// The running communication's work
void *GameCommSystem_GetWork(GameCommSys *comm);
GameData *getBasePlayerBlk(GameCommSys *comm);
// The GameCommNumber of the communication booted last
u8 GameCommSystem_GetLastCommNumber(GameCommSys *comm);
void GameCommSystem_ClearCounter(GameCommSys *comm);
u32 GameCommSystem_GetCounter(GameCommSys *comm);
void GameCommSystem_SetInResearchGraph(GameCommSys *comm, BOOL flag);
void GameCommSystem_SetInFunfestMission(GameCommSys *comm, BOOL flag);
// Whether either of the flags of GameCommSystem_SetInResearchGraph and GameCommSystem_SetInFunfestMission is set
BOOL GameCommSystem_IsInResearchGraphOrMission(GameCommSys *comm);
// Logs two players met over a communication, by net ID: as beacon type 0x27 if they are the same, else 0x26
void GameCommSystem_LogPassPowerReceived(GameCommSys *comm, u32 netId1, u32 netId2);
// Logs the player, as beacon type 0x37
void GameCommSystem_LogMissionJoined(GameCommSys *comm);

#endif // POKEBW2_SYSTEM_NET_NET_GAME_COMM_H
