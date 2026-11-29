#ifndef POKEBW2_ENTRALINK_FUNFEST_MISSION_FUNFEST_MISSION_LOG_ACCESSOR_VIEW_H
#define POKEBW2_ENTRALINK_FUNFEST_MISSION_FUNFEST_MISSION_LOG_ACCESSOR_VIEW_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_string_buffer.h"
#include "struct_decls.h"
#include "system/net/net_funfest_mission_beacon.h"

// How the Funfest mission's view reads the festival's lists, overlay 85, named after the ROM's
// "fmission_log_accessor_fv.c": the queue of new log entries, the ring of entries the view shows, the Pass Powers
// that were given, and the fields of a log entry. swan has no names for this overlay; the names are ours

// The entries the view's log holds, and the entry its list starts at, counted back from the newest
u8 FunfestMissionLogFV_GetCount(FunfestMissionLog *log);
u8 FunfestMissionLogFV_GetTop(FunfestMissionLog *log);
void FunfestMissionLogFV_SetTop(FunfestMissionLog *log, u8 top);
FunfestMissionLogEntry *FunfestMissionLogFV_AllocEntry(HeapID heapId);
// Takes the oldest entry out of the queue of new ones; FALSE when it is empty
BOOL FunfestMissionLogFV_PopEntry(FunfestMissionLog *log, FunfestMissionLogEntry *dest);
// The index of the entry `offset` entries older than the newest of the view's log, which is a ring
int FunfestMissionLogFV_GetIndex(FunfestMissionLog *log, int offset);
// Adds an entry to the view's log as its newest, and returns its offset, 0
int FunfestMissionLogFV_PushEntry(FunfestMissionLog *log, FunfestMissionLogEntry *entry);
// Copies the entry `offset` entries older than the newest; FALSE when there is none
BOOL FunfestMissionLogFV_GetEntry(FunfestMissionLog *log, FunfestMissionLogEntry *dest, int offset);
// The next Pass Power to offer the player, the player's own first, or PASS_POWER_NONE. `name` gets who gave it and
// *received whether a beacon did
u16 FunfestMissionLogFV_GetPassPower(FunfestMissionPassPowers *passPowers, StringBuf *name, int *received);
// Drops the Pass Power that FunfestMissionLogFV_GetPassPower gave
void FunfestMissionLogFV_RemovePassPower(FunfestMissionPassPowers *passPowers, BOOL received);

void FunfestMissionLogEntryFV_GetText(FunfestMissionLogEntry *entry, StringBuf *dest);
// The player's look, from 8 on for a girl
u8 FunfestMissionLogEntryFV_GetLook(FunfestMissionLogEntry *entry);
u8 FunfestMissionLogEntryFV_GetGender(FunfestMissionLogEntry *entry);
BOOL FunfestMissionLogEntryFV_IsOwn(FunfestMissionLogEntry *entry);
u8 FunfestMissionLogEntryFV_GetKind(FunfestMissionLogEntry *entry);
u16 FunfestMissionLogEntryFV_GetValue(FunfestMissionLogEntry *entry);
u16 FunfestMissionLogEntryFV_GetScore(FunfestMissionLogEntry *entry);
// Sets the words of the entry's message: what it is about, by its kind
void FunfestMissionLogEntryFV_SetWords(FunfestMissionLogEntry *entry, WordSet *wordSet, HeapID heapId);

#endif // POKEBW2_ENTRALINK_FUNFEST_MISSION_FUNFEST_MISSION_LOG_ACCESSOR_VIEW_H
