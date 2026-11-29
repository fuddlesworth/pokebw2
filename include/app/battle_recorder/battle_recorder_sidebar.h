#ifndef POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_SIDEBAR_H
#define POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_SIDEBAR_H

#include "types.h"
#include "app/battle_recorder/battle_recorder_fade.h"
#include "app/battle_recorder/battle_recorder_resource.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// The Battle Recorder's sidebars (br_sidebar.c), the strips along the edges of the screens that move between its
// screens

BrSidebar *BattleRecorderSidebar_Init(CellActorUnit *unit, BrFade *fade, BrRes *res, HeapID heapId);
void BattleRecorderSidebar_Exit(BrSidebar *p_wk, BrRes *res);
void BattleRecorderSidebar_Main(BrSidebar *p_wk);
// Slide the sidebars in and sway them, or slide them back out
void BattleRecorderSidebar_StartOpen(BrSidebar *p_wk);
void BattleRecorderSidebar_StartBound(BrSidebar *p_wk);
void BattleRecorderSidebar_StartClose(BrSidebar *p_wk);
// Puts the sidebars where the slide in ends
void BattleRecorderSidebar_SetEndPosition(BrSidebar *p_wk);
// Shows or hides the sidebars of a screen (CLACT_SURFACE_MAIN or CLACT_SURFACE_SUB)
void BattleRecorderSidebar_SetVisible(BrSidebar *p_wk, u32 display, BOOL isVisible);

#endif // POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_SIDEBAR_H
