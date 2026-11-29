#ifndef POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_DOWNLOAD_SAVE_H
#define POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_DOWNLOAD_SAVE_H

#include "types.h"
#include "gfl/text/text_string_buffer.h"
#include "struct_decls.h"
#include "tournament/world_tournament/world_tournament_download_local.h"

// t_download_save.c: the tournaments kept in the save's extra blocks and those received, and saving one, named after
// the ROM's "t_download_save.c"

int WorldTournamentDownloadSave_LoadSaved(TDownloadWork *wk);
void WorldTournamentDownloadSave_FreeSaved(TDownloadWork *wk);
int WorldTournamentDownloadSave_LoadDownloaded(TDownloadWork *wk);
// Loads the string of a tournament: its name (0), its author (1) or its text (2)
void WorldTournamentDownloadSave_LoadString(TDownloadWork *wk, const WorldTournamentDownloadNetData *data, int kind,
                                            StrBuf *stringBuffer);
// How many species (0), items (1) or moves (2) the tournament has that can be listed
int WorldTournamentDownloadSave_CountEntries(TDownloadWork *wk, const WorldTournamentDownloadNetData *data, int kind);
// The number of one of those, counting from 1
u32 WorldTournamentDownloadSave_GetEntry(TDownloadWork *wk, const WorldTournamentDownloadNetData *data, int kind,
                                         int number);
void WorldTournamentDownloadSave_StartSave(TDownloadWork *wk, int src, int dest);
BOOL WorldTournamentDownloadSave_UpdateSave(TDownloadWork *wk);
void WorldTournamentDownloadSave_CreateWaitIcon(TDownloadWork *wk);
void WorldTournamentDownloadSave_UpdateWaitIcon(TDownloadWork *wk);
void WorldTournamentDownloadSave_FreeWaitIcon(TDownloadWork *wk);
int WorldTournamentDownloadSave_FindFreeSlot(TDownloadWork *wk);
BOOL WorldTournamentDownloadSave_IsSaved(TDownloadWork *wk, int index);
int WorldTournamentDownloadSave_FindSlot(TDownloadWork *wk, int findFree);
int WorldTournamentDownloadSave_NextSlot(TDownloadWork *wk, BOOL down, int pos);

#endif // POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_DOWNLOAD_SAVE_H
