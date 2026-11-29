// The ROM names this file zukan_detail.c.
#include "types.h"
#include "app/pokedex/pokedex_detail.h"
#include "constants/arc.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_fade.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "system/game/game_data.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"

// The Pokédex's detail screen: sets up the bars and the systems that its pages share, and runs the page that the bars
// switch to

typedef struct {
    HeapID heapId;
    PokedexDetailGraphic *graphic;
    Font *font;
    PrintQueue *printQueue;
    TCB *vblankTcb;
    PokedexDetailTouchbar *touchbar;
    PokedexDetailHeadbar *headbar;
    PokedexDetailCommon *common;
    PokedexDetailProcSystem *procSystem;
    void *pageParam;
    // The page to switch to once the current one has exited, or POKEDEX_DETAIL_PAGE_NONE
    int nextPage;
} PokedexDetailWork;

static BOOL PokedexDetail_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PokedexDetail_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PokedexDetail_Main(GameProc *proc, u32 *state, void *param, void *work);
static void PokedexDetail_VBlank(TCB *tcb, void *data);
static void PokedexDetail_StartPage(PokedexDetailParam *param, PokedexDetailWork *work);

const GameProcFunctions POKEDEX_DETAIL_PROC_FUNCTIONS = { PokedexDetail_Init, PokedexDetail_Main, PokedexDetail_Exit };

static BOOL PokedexDetail_Init(GameProc *proc, u32 *state, void *param_, void *data) {
    PokedexDetailParam *param = param_;
    PokedexDetailWork *work;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_POKEDEX_DETAIL, 0x90000);
    work = GFL_ProcInitSubsystem(proc, sizeof(PokedexDetailWork), HEAPID_POKEDEX_DETAIL);
    MI_CpuFill8(work, 0, sizeof(PokedexDetailWork));
    work->heapId = HEAPID_POKEDEX_DETAIL;
    param->result = POKEDEX_DETAIL_RESULT_CLOSE;

    // The graphics are created with the 3D system and freed at once, then created for good without it
    work->graphic = PokedexDetailGraphic_Create(0, work->heapId, TRUE);
    PokedexDetailGraphic_Free(work->graphic);
    work->graphic = PokedexDetailGraphic_Create(0, work->heapId, FALSE);
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, work->heapId);
    work->printQueue = PrintQueue_CreateDefault(work->heapId);
    work->vblankTcb = GFL_VBlankTCBAdd(PokedexDetail_VBlank, work, 1);
    work->touchbar = PokedexDetailTouchbar_Create(
        work->heapId, PokemonDex_IsGiven(GameData_GetPokedex(param->gameData)), param->mode);
    work->headbar = PokedexDetailHeadbar_Create(work->heapId, work->font);
    work->common =
        PokedexDetailCommon_Create(work->heapId, param->gameData, work->graphic, work->font, work->printQueue,
                                   work->touchbar, work->headbar, param->list, param->count, &param->index);
    work->procSystem = NULL;
    work->pageParam = NULL;
    PokedexDetail_StartPage(param, work);
    work->nextPage = POKEDEX_DETAIL_PAGE_NONE;

    GFL_FadeSet(3, 0, 0, 0);
    GFL_NetSetIconScreen(TRUE, work->heapId);
    return TRUE;
}

static BOOL PokedexDetail_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    PokedexDetailWork *work = data;

    GFL_FadeSet(3, 16, 16, 0);
    if (work->procSystem != NULL) {
        PokedexDetailProcSystem_Free(work->procSystem);
    }
    if (work->pageParam != NULL) {
        GFL_HeapFree(work->pageParam);
    }
    PokedexDetailCommon_Free(work->common);
    PokedexDetailHeadbar_Free(work->headbar);
    PokedexDetailTouchbar_Free(work->touchbar);
    GFL_TCBRemove(work->vblankTcb);
    PrintQueue_Clear(work->printQueue);
    PrintQueue_Free(work->printQueue);
    GFL_FontFree(work->font);
    PokedexDetailGraphic_Free(work->graphic);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_POKEDEX_DETAIL);
    return TRUE;
}

static BOOL PokedexDetail_Main(GameProc *proc, u32 *state, void *param_, void *data) {
    PokedexDetailParam *param = param_;
    PokedexDetailWork *work = data;
    BOOL pageChanged = FALSE;
    int command;

    // The state counts the first frames, and the original compares it as signed
    if ((int)*state <= 8) {
        (*state)++;
    }

    if (PokedexDetailProcSystem_Main(work->procSystem, work->common)) {
        if (work->nextPage != POKEDEX_DETAIL_PAGE_NONE) {
            param->page = work->nextPage;
            PokedexDetail_StartPage(param, work);
            work->nextPage = POKEDEX_DETAIL_PAGE_NONE;
            pageChanged = TRUE;
        } else {
            return TRUE;
        }
    }

    if (!pageChanged) {
        command = PokedexDetailTouchbar_GetTrigger(work->touchbar);
        if (command == POKEDEX_DETAIL_COMMAND_NONE) {
            command = PokedexDetailTouchbar_GetTouch(work->touchbar);
        }
        PokedexDetailProcSystem_Command(work->procSystem, work->common, command);
        switch (command) {
        case POKEDEX_DETAIL_COMMAND_CLOSE:
            param->result = POKEDEX_DETAIL_RESULT_CLOSE;
            break;
        case POKEDEX_DETAIL_COMMAND_RETURN:
            param->result = POKEDEX_DETAIL_RESULT_RETURN;
            break;
        case POKEDEX_DETAIL_COMMAND_INFO:
            work->nextPage = POKEDEX_DETAIL_PAGE_INFO;
            break;
        case POKEDEX_DETAIL_COMMAND_MAP:
            work->nextPage = POKEDEX_DETAIL_PAGE_MAP;
            break;
        case POKEDEX_DETAIL_COMMAND_VOICE:
            work->nextPage = POKEDEX_DETAIL_PAGE_VOICE;
            break;
        case POKEDEX_DETAIL_COMMAND_FORM:
            work->nextPage = POKEDEX_DETAIL_PAGE_FORM;
            break;
        case POKEDEX_DETAIL_COMMAND_MAP_PLACE_TOUCH:
            param->place = ((PokedexDetailMapParam *)work->pageParam)->place;
            param->result = POKEDEX_DETAIL_RESULT_PLACE;
            break;
        }
    }

    PokedexDetailTouchbar_Update(work->touchbar);
    PokedexDetailHeadbar_Update(work->headbar);
    PrintQueue_Main(work->printQueue);
    PokedexDetailGraphic_Update(work->graphic);
    PokedexDetailGraphic_Begin3D(work->graphic);
    if (!pageChanged) {
        PokedexDetailProcSystem_Draw(work->procSystem, work->common);
    }
    PokedexDetailGraphic_End3D(work->graphic);
    return FALSE;
}

static void PokedexDetail_VBlank(TCB *tcb, void *data) {
}

static void PokedexDetail_StartPage(PokedexDetailParam *param, PokedexDetailWork *work) {
    const PokedexDetailProcFuncs *funcs;

    if (work->procSystem != NULL) {
        PokedexDetailProcSystem_Free(work->procSystem);
    }
    if (work->pageParam != NULL) {
        GFL_HeapFree(work->pageParam);
    }

    switch (param->page) {
    case POKEDEX_DETAIL_PAGE_INFO: {
        PokedexDetailInfoParam *pageParam =
            GFL_HeapAllocate(work->heapId, sizeof(PokedexDetailInfoParam), TRUE, "zukan_detail.c", 462);
        PokedexDetailInfo_InitParam(pageParam, work->heapId);
        work->pageParam = pageParam;
        funcs = &POKEDEX_DETAIL_INFO_PROC_FUNCS;
        break;
    }
    case POKEDEX_DETAIL_PAGE_MAP: {
        PokedexDetailMapParam *pageParam =
            GFL_HeapAllocate(work->heapId, sizeof(PokedexDetailMapParam), TRUE, "zukan_detail.c", 470);
        PokedexDetailMap_InitParam(pageParam, work->heapId);
        work->pageParam = pageParam;
        funcs = &POKEDEX_DETAIL_MAP_PROC_FUNCS;
        break;
    }
    case POKEDEX_DETAIL_PAGE_VOICE: {
        PokedexDetailVoiceParam *pageParam =
            GFL_HeapAllocate(work->heapId, sizeof(PokedexDetailVoiceParam), TRUE, "zukan_detail.c", 478);
        PokedexDetailVoice_InitParam(pageParam, work->heapId);
        work->pageParam = pageParam;
        funcs = &POKEDEX_DETAIL_VOICE_PROC_FUNCS;
        break;
    }
    case POKEDEX_DETAIL_PAGE_FORM: {
        PokedexDetailFormParam *pageParam =
            GFL_HeapAllocate(work->heapId, sizeof(PokedexDetailFormParam), TRUE, "zukan_detail.c", 486);
        PokedexDetailForm_InitParam(pageParam, work->heapId);
        work->pageParam = pageParam;
        funcs = &POKEDEX_DETAIL_FORM_PROC_FUNCS;
        break;
    }
    }

    work->procSystem = PokedexDetailProcSystem_Create(funcs, work->pageParam, work->heapId);
}
