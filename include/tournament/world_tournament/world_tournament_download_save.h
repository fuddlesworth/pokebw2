#ifndef POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_DOWNLOAD_SAVE_H
#define POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_DOWNLOAD_SAVE_H

#include "types.h"
#include "gfl/text/text_string_buffer.h"
#include "struct_decls.h"
#include "tournament/world_tournament/world_tournament_download_local.h"

// t_download_save.c: the tournaments kept in the save's extra blocks and those received, and saving one, named after
// the ROM's "t_download_save.c"

int WorldTournamentDownloadSave_LoadSaved(WorldTournamentDownloadWork *work);
void WorldTournamentDownloadSave_FreeSaved(WorldTournamentDownloadWork *work);
int WorldTournamentDownloadSave_LoadDownloaded(WorldTournamentDownloadWork *work);
// Loads the string of a tournament: its name (0), its author (1) or its text (2)
void WorldTournamentDownloadSave_LoadString(WorldTournamentDownloadWork *work,
                                            const WorldTournamentDownloadNetData *data, int kind,
                                            StringBuf *stringBuffer);
// How many species (0), items (1) or moves (2) the tournament has that can be listed
int WorldTournamentDownloadSave_CountEntries(WorldTournamentDownloadWork *work,
                                             const WorldTournamentDownloadNetData *data, int kind);
// The number of one of those, counting from 1
u32 WorldTournamentDownloadSave_GetEntry(WorldTournamentDownloadWork *work, const WorldTournamentDownloadNetData *data,
                                         int kind, int number);
void WorldTournamentDownloadSave_StartSave(WorldTournamentDownloadWork *work, int src, int dest);
BOOL WorldTournamentDownloadSave_UpdateSave(WorldTournamentDownloadWork *work);
void WorldTournamentDownloadSave_CreateWaitIcon(WorldTournamentDownloadWork *work);
void WorldTournamentDownloadSave_UpdateWaitIcon(WorldTournamentDownloadWork *work);
void WorldTournamentDownloadSave_FreeWaitIcon(WorldTournamentDownloadWork *work);
int WorldTournamentDownloadSave_FindFreeSlot(WorldTournamentDownloadWork *work);
BOOL WorldTournamentDownloadSave_IsSaved(WorldTournamentDownloadWork *work, int index);
int WorldTournamentDownloadSave_FindSlot(WorldTournamentDownloadWork *work, int findFree);
int WorldTournamentDownloadSave_NextSlot(WorldTournamentDownloadWork *work, BOOL down, int pos);

#endif // POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_DOWNLOAD_SAVE_H
