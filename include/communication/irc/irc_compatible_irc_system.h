#ifndef POKEBW2_COMMUNICATION_IRC_IRC_COMPATIBLE_IRC_SYSTEM_H
#define POKEBW2_COMMUNICATION_IRC_IRC_COMPATIBLE_IRC_SYSTEM_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_command.h"
#include "struct_decls.h"
#include "system/player/player_my_status.h"

// Overlay 175's compatible_irc_sys.c: the infrared link of the compatibility checker (the Link Compatibility check
// that two players run over the infrared port), which overlays 176 to 180's screens drive through it. The names are
// descriptive guesses

typedef struct CompatibleIrcSystem CompatibleIrcSystem;

// What a player sends the other: the date, the birthday, the lead Pokémon and the trainer
typedef struct {
    // The year, month, day and weekday, a byte each from the high byte
    u32 date;
    u8 birthMonth;
    u8 birthDay;
    u16 species;
    u8 form;
    u8 sex;
    u8 isEgg;
    u8 isFourteenth : 4;
    u8 padding : 4;
    PlayerInfo trainer;
} CompatibleIrcProfile;

// Creates the link, and frees it. A link made with disabled set does nothing and always reports it is done
CompatibleIrcSystem *CompatibleIrcSystem_Create(int irTimeoutFrames, GameData *gameData, HeapID heapId, BOOL disabled);
void CompatibleIrcSystem_Free(CompatibleIrcSystem *sys);

// Each of these runs a step and returns whether it is done, and also returns TRUE at once if the link is off
BOOL CompatibleIrcSystem_StartNet(CompatibleIrcSystem *sys);
BOOL CompatibleIrcSystem_EndNet(CompatibleIrcSystem *sys);
BOOL CompatibleIrcSystem_StartNegotiation(CompatibleIrcSystem *sys);
BOOL CompatibleIrcSystem_Sync(CompatibleIrcSystem *sys);
BOOL CompatibleIrcSystem_IsConnected(CompatibleIrcSystem *sys);
BOOL CompatibleIrcSystem_ExchangeIds(CompatibleIrcSystem *sys, u32 value);
void CompatibleIrcSystem_ResetState(CompatibleIrcSystem *sys);
void CompatibleIrcSystem_ResetCounts(CompatibleIrcSystem *sys);
void CompatibleIrcSystem_SetCount(CompatibleIrcSystem *sys, int count);
// Called each frame: now and then sends the other player the count
BOOL CompatibleIrcSystem_Update(CompatibleIrcSystem *sys);
BOOL CompatibleIrcSystem_SendCount(CompatibleIrcSystem *sys);
int CompatibleIrcSystem_GetPendingCount(CompatibleIrcSystem *sys);
BOOL CompatibleIrcSystem_SendEx(CompatibleIrcSystem *sys, u16 command, u32 size, const void *data, u8 sendId,
                                u32 unused, BOOL noDuplicate, BOOL noCopy);
void CompatibleIrcSystem_AddCommands(CompatibleIrcSystem *sys, int base, const NetCommand *list, int count, void *work);
void CompatibleIrcSystem_RemoveCommands(CompatibleIrcSystem *sys, int base);
BOOL CompatibleIrcSystem_SendSelection(CompatibleIrcSystem *sys, u32 a, u32 b);
BOOL CompatibleIrcSystem_PollSelection(CompatibleIrcSystem *sys);
BOOL CompatibleIrcSystem_SendPing(CompatibleIrcSystem *sys);
BOOL CompatibleIrcSystem_PollPing(CompatibleIrcSystem *sys);
BOOL CompatibleIrcSystem_ExchangeProfiles(CompatibleIrcSystem *sys, GameSystem *gsys);
void CompatibleIrcSystem_GetPeerProfile(CompatibleIrcSystem *sys, CompatibleIrcProfile *dest);
// Fills a profile from the player's save
void CompatibleIrcSystem_BuildProfile(GameSystem *gsys, CompatibleIrcProfile *profile);

#endif // POKEBW2_COMMUNICATION_IRC_IRC_COMPATIBLE_IRC_SYSTEM_H
