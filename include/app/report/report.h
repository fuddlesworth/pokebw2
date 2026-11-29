#ifndef POKEBW2_APP_REPORT_REPORT_H
#define POKEBW2_APP_REPORT_REPORT_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_gf_overlay.h"
#include "struct_decls.h"

// The report's touch screen, shown while the game saves: the player's name, the date, the time, the location, the
// badges, the Pokédex, the play time and the last save, the party's icons and a bar of ten icons that fills as the
// save is written. Overlay 87, named after the ROM's "report.c". Overlay 36's field subscreen table calls these
#define OVERLAY_REPORT OVERLAY_ID(87)

typedef struct ReportScreen ReportScreen;

ReportScreen *Report_Create(GameSystem *gsys, HeapID heapId);
void Report_Free(ReportScreen *work);
// Shows the party's icons once the text is printed
void Report_Update(ReportScreen *work);
// Prints the text and shows the windows once it is printed
void Report_UpdateAltFrame(ReportScreen *work);
// Whether the windows and the party's icons are shown
BOOL Report_IsReady(ReportScreen *work);
// Reads how much the save will write, for the bar
void Report_InitSave(ReportScreen *work);
// Whether at least a third of the save's blocks changed, so that the bar is worth showing
BOOL Report_IsLargeSave(ReportScreen *work);
// Replaces the last save's window with the bar, which fills as the save is written
void Report_StartBar(ReportScreen *work);
// Whether the bar is full, which stops it
BOOL Report_IsBarFull(ReportScreen *work);
void Report_StopBar(ReportScreen *work);

#endif // POKEBW2_FIELD_REPORT_H
