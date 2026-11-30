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
    GAME_COMM_NO_BEACON_SEARCH_UNUSED,
    GAME_COMM_NO_COUNT,
};

// How many players GameCommSystem keeps in its log of the last ones met
#define GAME_COMM_LOG_COUNT 6

// Called when a communication has ended. exitRequestAgain is whether an exit was requested again while it was exiting
typedef void (*GameCommExitCallback)(void *arg, BOOL exitRequestAgain);

GameCommSystem *GameCommSystem_Create(HeapID heapId, GameData *gameData);
void FreeGameComm(GameCommSystem *comm);
// Runs the current communication's callbacks; called once a frame
void GameCommSystem_Main(GameCommSystem *comm);
// Call the current communication's callbacks for the field being created and deleted
void GameCommSystem_FieldCreate(GameCommSystem *comm, Field *field);
void GameCommSystem_FieldDelete(GameCommSystem *comm, Field *field);
// Starts a communication, which gets param in its callbacks
void GameCommSystem_Boot(GameCommSystem *comm, u8 commNumber, void *param);
void GameCommSystem_ExitRequest(GameCommSystem *comm);
// The running communication's GameCommNumber, or GAME_COMM_NO_NULL
u8 GameCommSystem_BootCheck(GameCommSystem *comm);
// Whether a communication is running but booting or exiting
BOOL GameCommSystem_IsTransitioning(GameCommSystem *comm);
// The running communication's work
void *GameCommSystem_GetWork(GameCommSystem *comm);
GameData *getBasePlayerBlk(GameCommSystem *comm);
// The GameCommNumber of the communication booted last
u8 GameCommSystem_GetLastCommNumber(GameCommSystem *comm);
void GameCommSystem_ClearCounter(GameCommSystem *comm);
u32 GameCommSystem_GetCounter(GameCommSystem *comm);
void GameCommSystem_SetInResearchGraph(GameCommSystem *comm, BOOL flag);
void GameCommSystem_SetInFunfestMission(GameCommSystem *comm, BOOL flag);
// Whether either of the flags of GameCommSystem_SetInResearchGraph and GameCommSystem_SetInFunfestMission is set
BOOL GameCommSystem_IsInResearchGraphOrMission(GameCommSystem *comm);
// Logs two players met over a communication, by net ID: as beacon type 0x27 if they are the same, else 0x26
void GameCommSystem_LogPassPowerReceived(GameCommSystem *comm, u32 netId1, u32 netId2);
// Logs the player, as beacon type 0x37
void GameCommSystem_LogMissionJoined(GameCommSystem *comm);

#endif // POKEBW2_SYSTEM_NET_NET_GAME_COMM_H
