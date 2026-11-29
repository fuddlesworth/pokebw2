#ifndef POKEBW2_ENTRALINK_ENTRALINK_FESTIVAL_APP_H
#define POKEBW2_ENTRALINK_ENTRALINK_FESTIVAL_APP_H

#include "types.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "struct_decls.h"

#define OVERLAY_FESTIVAL_APP OVERLAY_ID(309)

struct FestivalEventParam {
    GameSystem *gsys;
    GameData *gameData;
    u32 mode;
    LinkFestival *festival;
    FunfestMissionConfig *missionConfig;
    FunfestSave *saveBlock;
};

// The Funfest mission screen (fmission_app.c): mode 0 shows the running mission, mode 1 ends it and shows its result
extern const GameProcFunctions FUNFEST_MISSION_APP_PROC_FUNCTIONS;

#endif // POKEBW2_ENTRALINK_ENTRALINK_FESTIVAL_APP_H
