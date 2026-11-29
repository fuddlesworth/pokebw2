#ifndef POKEBW2_COMMUNICATION_COMMUNICATION_COMM_PLAYER_H
#define POKEBW2_COMMUNICATION_COMMUNICATION_COMM_PLAYER_H

// Overlay 12's comm_player.c: the other players of a field communication, whose actors overlay 36 shows, and the
// player's own state that is sent to them. cps, actor_control and COMM_PLAYER_MAX are named after the file's asserts

#include "types.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "struct_decls.h"

#define COMM_PLAYER_MAX 4

// Where a player is, as the players send it to each other
typedef struct {
    // Set while the player's field is loading, which hides their actor
    u32 busy;
    VecFx32 pos;
    u16 dir;
    u8 exState;
} CommPlayerStatus;

typedef struct {
    VecFx32 pos;
    u32 busy;
    u16 dir;
    u16 modelId;
    u8 active : 1;
    // Set while the actor is taken down for the field to close
    u8 hidden : 1;
    u8 exState : 4;
    FieldEffectTask *actor;
} CommPlayer;

// The player's own state as it was last sent
typedef struct {
    VecFx32 pos;
    u16 dir;
    u8 exState : 4;
    u8 busy : 1;
} CommPlayerSent;

struct CommPlayerSystem {
    GameSystem *gsys;
    FieldCommActorSystem *actor_control;
    CommPlayer players[COMM_PLAYER_MAX];
    CommPlayerSent last;
    u32 pad88;
    u16 heapId;
    // FieldCommActorSystem_Create's count and allowRun
    u8 count;
    // Set while the player's own status is not to be sent
    u8 updateStopped;
    u8 allowRun;
};

CommPlayerSystem *CommPlayer_Init(u8 count, GameSystem *gsys, HeapID heapId, u8 allowRun);
void CommPlayer_Exit(GameSystem *gsys, CommPlayerSystem *cps);
void CommPlayer_Update(GameSystem *gsys, CommPlayerSystem *cps);
void CommPlayer_Add(CommPlayerSystem *cps, int index, u16 modelId, const CommPlayerStatus *status);
// Takes the actors down before the field closes, and puts them back after
void CommPlayer_HideActors(CommPlayerSystem *cps);
void CommPlayer_RestoreActors(CommPlayerSystem *cps);
BOOL CommPlayer_IsActive(CommPlayerSystem *cps, int index);
void CommPlayer_SetStatus(CommPlayerSystem *cps, int index, const CommPlayerStatus *status);
// The player's own state, and whether it changed since it was last sent
BOOL CommPlayer_GetMyStatus(CommPlayerSystem *cps, CommPlayerStatus *status);
// Whether another player's actor is at a grid position, with its network ID; *index is where to look from
BOOL CommPlayer_FindActor(CommPlayerSystem *cps, s16 x, s16 y, s16 z, u32 *netId, u32 *index);

#endif // POKEBW2_COMMUNICATION_COMMUNICATION_COMM_PLAYER_H
