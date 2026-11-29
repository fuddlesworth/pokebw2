// The ROM names this file zukan.c.
#include "types.h"
#include "app/pokedex/pokedex.h"
#include "app/pokedex/pokedex_area_list.h"
#include "app/pokedex/pokedex_common.h"
#include "app/pokedex/pokedex_detail.h"
#include "app/pokedex/pokedex_habitat.h"
#include "app/pokedex/pokedex_list.h"
#include "app/pokedex/pokedex_open.h"
#include "app/pokedex/pokedex_search.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_proc_system.h"
#include "system/game/game_data.h"
#include "system/player/player_medal_box.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/save_data/save_data_save_control.h"
#include "system/zone/zone_season.h"

// The Pokédex: a state machine that starts the process of each of its screens, waits for it, and picks the next from
// what it returns

// The heap of the Pokédex

// The states
enum {
    STATE_WAIT_PROC,
    STATE_OPEN,
    STATE_AFTER_OPEN,
    STATE_LIST,
    STATE_AFTER_LIST,
    STATE_DETAIL,
    STATE_AFTER_DETAIL,
    STATE_SEARCH,
    STATE_AFTER_SEARCH,
    STATE_HABITAT,
    STATE_AFTER_HABITAT,
    STATE_AWARDS,
    STATE_AFTER_AWARDS,
    STATE_EXIT,
};

// What the list returns
enum {
    LIST_RESULT_BACK,
    LIST_RESULT_CLOSE,
    LIST_RESULT_DETAIL_NEXT,
    LIST_RESULT_DETAIL,
    LIST_RESULT_SEARCH,
    LIST_RESULT_AWARDS,
};

// What the search returns
enum {
    SEARCH_RESULT_FOUND,
    SEARCH_RESULT_CANCEL,
    SEARCH_RESULT_CLOSE,
};

// What the habitat list returns
enum {
    HABITAT_RESULT_BACK,
    HABITAT_RESULT_BACK_TO_DETAIL,
    HABITAT_RESULT_AREA,
};

// What the awards' list returns
enum {
    AWARDS_RESULT_NONE,
    AWARDS_RESULT_CLOSE,
    AWARDS_RESULT_HABITATS,
    AWARDS_RESULT_NATIONAL,
    AWARDS_RESULT_REGIONAL,
};

typedef struct {
    PokedexParam *param;
    GameProcManager *procManager;
    BOOL procRunning;
    u16 *list;
    u16 count;
    // 1 if the list is a search's
    u16 searched;
    u16 *habitatList;
    u16 habitatCount;
    PokedexSearchCriteria criteria;
    u32 state;
    u32 nextState;
    // The detail page to open
    u32 page;
    // 1 if the detail pages page through the habitat's species
    BOOL fromHabitat;
    // 1 if the habitat list came from a detail page
    BOOL fromDetail;
    void *subParam;
} PokedexWork;

typedef u32 (*PokedexStateFunction)(PokedexWork *work);

static BOOL Pokedex_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL Pokedex_Main(GameProc *proc, u32 *state, void *param, void *work);
static BOOL Pokedex_Exit(GameProc *proc, u32 *state, void *param, void *work);
static void Pokedex_FreeList(PokedexWork *work);
static void Pokedex_FreeHabitatList(PokedexWork *work);
static u32 Pokedex_SetNextState(PokedexWork *work, u32 state);
static u32 Pokedex_StateWaitProc(PokedexWork *work);
static u32 Pokedex_StateOpen(PokedexWork *work);
static u32 Pokedex_StateAfterOpen(PokedexWork *work);
static u32 Pokedex_StateList(PokedexWork *work);
static u32 Pokedex_StateAfterList(PokedexWork *work);
static u32 Pokedex_StateSearch(PokedexWork *work);
static u32 Pokedex_StateAfterSearch(PokedexWork *work);
static u32 Pokedex_StateDetail(PokedexWork *work);
static u32 Pokedex_StateAfterDetail(PokedexWork *work);
static u32 Pokedex_StateHabitat(PokedexWork *work);
static u32 Pokedex_StateAfterHabitat(PokedexWork *work);
static u32 Pokedex_StateAwards(PokedexWork *work);
static u32 Pokedex_StateAfterAwards(PokedexWork *work);

const GameProcFunctions POKEDEX_PROC_FUNCTIONS = { Pokedex_Init, Pokedex_Main, Pokedex_Exit };

static const PokedexStateFunction sPokedexStates[STATE_EXIT] = {
    Pokedex_StateWaitProc,    Pokedex_StateOpen,    Pokedex_StateAfterOpen,    Pokedex_StateList,
    Pokedex_StateAfterList,   Pokedex_StateDetail,  Pokedex_StateAfterDetail,  Pokedex_StateSearch,
    Pokedex_StateAfterSearch, Pokedex_StateHabitat, Pokedex_StateAfterHabitat, Pokedex_StateAwards,
    Pokedex_StateAfterAwards,
};

static BOOL Pokedex_Init(GameProc *proc, u32 *state, void *param, void *data) {
    PokedexWork *work;
    PokedexParam *pokedexParam = param;
    PokedexHabitatSave *habitat;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_POKEDEX, 0x10000);
    work = GFL_ProcInitSubsystem(proc, sizeof(PokedexWork), HEAPID_POKEDEX);
    MI_CpuFill8(work, 0, sizeof(PokedexWork));
    work->param = pokedexParam;
    work->procManager = CreateGameProcManager(HEAPID_POKEDEX);
    work->count = PokedexCommon_CreateList(work->param->pokedex, &work->list, HEAPID_POKEDEX);
    work->searched = FALSE;
    PokedexCommon_SelectSeen(work->param->pokedex, work->list, work->count);
    PokedexCommon_InitCriteria(work->param->pokedex, &work->criteria);
    habitat = SaveControl_GetPokedexHabitatSave(GameData_GetSaveControl(work->param->gameData));
    PokedexHabitatSave_SetSeason(habitat, Season_GetRealTime());
    PokedexHabitatSave_SetType(habitat, 0);
    if (work->param->start == POKEDEX_START_OPEN) {
        work->state = STATE_OPEN;
    } else if (work->param->start == POKEDEX_START_LIST) {
        if (PokemonDex_GetMode(work->param->pokedex) == DEX_HABITAT) {
            work->state = STATE_AWARDS;
        } else {
            work->state = STATE_LIST;
        }
    } else if (work->param->start == POKEDEX_START_INFO) {
        work->state = STATE_DETAIL;
        work->page = POKEDEX_DETAIL_PAGE_INFO;
    } else if (work->param->start == POKEDEX_START_MAP) {
        work->state = STATE_DETAIL;
        work->page = POKEDEX_DETAIL_PAGE_MAP;
    } else if (work->param->start == POKEDEX_START_VOICE) {
        work->state = STATE_DETAIL;
        work->page = POKEDEX_DETAIL_PAGE_VOICE;
    } else if (work->param->start == POKEDEX_START_FORM) {
        work->state = STATE_DETAIL;
        work->page = POKEDEX_DETAIL_PAGE_FORM;
    } else if (work->param->start == POKEDEX_START_AWARDS) {
        work->state = STATE_AWARDS;
    } else if (work->param->start == POKEDEX_START_HABITATS) {
        work->state = STATE_HABITAT;
    } else {
        work->state = STATE_SEARCH;
    }
    return TRUE;
}

static BOOL Pokedex_Main(GameProc *proc, u32 *state, void *param, void *data) {
    PokedexWork *work = data;

    if (work->state == STATE_EXIT) {
        return TRUE;
    }
    work->procRunning = GFL_ProcManagerUpdate(work->procManager);
    work->state = sPokedexStates[work->state](work);
    return FALSE;
}

static BOOL Pokedex_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    PokedexWork *work = data;

    Pokedex_FreeList(work);
    Pokedex_FreeHabitatList(work);
    FreeGameProcManager(work->procManager);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_POKEDEX);
    return TRUE;
}

static void Pokedex_FreeList(PokedexWork *data) {
    if (data->list != NULL) {
        GFL_HeapFree(data->list);
        data->list = NULL;
    }
}

static void Pokedex_FreeHabitatList(PokedexWork *data) {
    if (data->habitatList != NULL) {
        GFL_HeapFree(data->habitatList);
        data->habitatList = NULL;
    }
}

static u32 Pokedex_SetNextState(PokedexWork *data, u32 state) {
    data->nextState = state;
    return STATE_WAIT_PROC;
}

static u32 Pokedex_StateWaitProc(PokedexWork *data) {
    if (data->procRunning != TRUE) {
        return data->nextState;
    }
    return STATE_WAIT_PROC;
}

static u32 Pokedex_StateOpen(PokedexWork *data) {
    PokedexOpenParam *open = GFL_HeapAllocate(HEAPID_POKEDEX, sizeof(PokedexOpenParam), FALSE, "zukan.c", 362);

    data->subParam = open;
    open->gameData = data->param->gameData;
    open->playerInfo = data->param->playerInfo;
    QueueGameProc(data->procManager, OVERLAY_POKEDEX_OPEN, &POKEDEX_OPEN_PROC_FUNCTIONS, data->subParam);
    return Pokedex_SetNextState(data, STATE_AFTER_OPEN);
}

static u32 Pokedex_StateAfterOpen(PokedexWork *data) {
    PokedexOpenParam *open = data->subParam;
    u32 next;

    switch (open->result) {
    case POKEDEX_OPEN_RESULT_BACK:
        data->param->result = 0;
        next = STATE_EXIT;
        break;
    case POKEDEX_OPEN_RESULT_CLOSE:
        data->param->result = 1;
        next = STATE_EXIT;
        break;
    case POKEDEX_OPEN_RESULT_DONE:
        if (PokemonDex_GetMode(data->param->pokedex) == DEX_HABITAT) {
            next = STATE_AWARDS;
        } else {
            next = STATE_LIST;
        }
        break;
    }
    GFL_HeapFree(data->subParam);
    return next;
}

static u32 Pokedex_StateList(PokedexWork *data) {
    PokedexListParam *list = GFL_HeapAllocate(HEAPID_POKEDEX, sizeof(PokedexListParam), FALSE, "zukan.c", 430);

    data->subParam = list;
    list->gameData = data->param->gameData;
    list->pokedex = data->param->pokedex;
    if (PokemonDex_GetMode(list->pokedex) == DEX_HABITAT) {
        PokemonDex_SetMode(data->param->pokedex, DEX_REGIONAL);
    }
    list->searched = data->searched;
    if (data->searched == 0 && PokedexCommon_IsFirstShown(data->param->pokedex) == 0) {
        list->list = data->list + 1;
        list->count = data->count - 1;
    } else {
        list->list = data->list;
        list->count = data->count;
    }
    QueueGameProc(data->procManager, OVERLAY_ID(299), &PokedexList_ProcFunctions, data->subParam);
    return Pokedex_SetNextState(data, STATE_AFTER_LIST);
}

static u32 Pokedex_StateAfterList(PokedexWork *data) {
    PokedexListParam *list = data->subParam;
    u32 next;

    switch (list->result) {
    case LIST_RESULT_BACK:
        if (data->searched == 0) {
            data->param->result = 0;
            next = STATE_EXIT;
        } else {
            Pokedex_FreeList(data);
            data->count = PokedexCommon_CreateList(data->param->pokedex, &data->list, HEAPID_POKEDEX);
            data->searched = 0;
            next = STATE_LIST;
        }
        break;
    case LIST_RESULT_CLOSE:
        data->param->result = 1;
        next = STATE_EXIT;
        break;
    case LIST_RESULT_DETAIL_NEXT:
        Pokedex_FreeList(data);
        data->count = PokedexCommon_CreateList(data->param->pokedex, &data->list, HEAPID_POKEDEX);
        next = STATE_LIST;
        break;
    case LIST_RESULT_DETAIL:
        next = STATE_DETAIL;
        data->page = POKEDEX_DETAIL_PAGE_INFO;
        break;
    case LIST_RESULT_SEARCH:
        if (data->searched == 1) {
            Pokedex_FreeList(data);
            data->count = PokedexCommon_CreateList(data->param->pokedex, &data->list, HEAPID_POKEDEX);
        }
        next = STATE_SEARCH;
        break;
    case LIST_RESULT_AWARDS:
        next = STATE_AWARDS;
        break;
    default:
        data->param->result = 0;
        next = STATE_EXIT;
        break;
    }
    GFL_HeapFree(data->subParam);
    return next;
}

static u32 Pokedex_StateSearch(PokedexWork *data) {
    PokedexSearchParam *search = GFL_HeapAllocate(HEAPID_POKEDEX, sizeof(PokedexSearchParam), FALSE, "zukan.c", 537);

    data->subParam = search;
    search->gameData = data->param->gameData;
    search->pokedex = data->param->pokedex;
    search->criteria = &data->criteria;
    search->list = NULL;
    search->count = 0;
    QueueGameProc(data->procManager, OVERLAY_ID(300), &PokedexSearch_ProcFunctions, data->subParam);
    return Pokedex_SetNextState(data, STATE_AFTER_SEARCH);
}

static u32 Pokedex_StateAfterSearch(PokedexWork *data) {
    PokedexSearchParam *search = data->subParam;
    u32 next;

    switch (search->result) {
    case SEARCH_RESULT_FOUND:
        Pokedex_FreeList(data);
        if (PokemonDex_GetMode(data->param->pokedex) == DEX_HABITAT) {
            PokemonDex_SetMode(data->param->pokedex, DEX_REGIONAL);
        }
        data->list = search->list;
        data->count = search->count;
        data->searched = 1;
        next = STATE_LIST;
        break;
    case SEARCH_RESULT_CANCEL:
        if (PokemonDex_GetMode(data->param->pokedex) == DEX_HABITAT) {
            PokemonDex_SetMode(data->param->pokedex, DEX_REGIONAL);
        }
        data->searched = 0;
        next = STATE_LIST;
        break;
    case SEARCH_RESULT_CLOSE:
    default:
        data->param->result = 1;
        next = STATE_EXIT;
        break;
    }
    GFL_HeapFree(data->subParam);
    return next;
}

static u32 Pokedex_StateDetail(PokedexWork *data) {
    u16 current = PokemonDex_GetLastSpecies(GameData_GetPokedex(data->param->gameData));
    PokedexDetailParam *detail = GFL_HeapAllocate(HEAPID_POKEDEX, sizeof(PokedexDetailParam), FALSE, "zukan.c", 622);
    u16 i;

    detail->gameData = data->param->gameData;
    detail->page = data->page;
    detail->index = 0;
    detail->mode = data->fromHabitat;
    if (data->fromHabitat == 1) {
        detail->list = data->habitatList;
        detail->count = data->habitatCount;
    } else {
        detail->list = data->list;
        detail->count = data->count;
    }
    for (i = 0; i < detail->count; i++) {
        if (current == detail->list[i]) {
            detail->index = i;
            break;
        }
    }
    QueueGameProc(data->procManager, OVERLAY_POKEDEX_DETAIL, &POKEDEX_DETAIL_PROC_FUNCTIONS, detail);
    data->subParam = detail;
    return Pokedex_SetNextState(data, STATE_AFTER_DETAIL);
}

static u32 Pokedex_StateAfterDetail(PokedexWork *data) {
    PokemonDexSave *pokedex = GameData_GetPokedex(data->param->gameData);
    PokedexDetailParam *detail = data->subParam;
    u32 next;

    if (data->fromHabitat == 0) {
        data->fromDetail = 0;
    }
    PokemonDex_SetLastSpecies(pokedex, detail->list[detail->index]);
    switch (detail->result) {
    case POKEDEX_DETAIL_RESULT_CLOSE:
        data->param->result = 1;
        next = STATE_EXIT;
        break;
    case POKEDEX_DETAIL_RESULT_PLACE:
        next = STATE_HABITAT;
        data->fromDetail = 1;
        break;
    case POKEDEX_DETAIL_RESULT_RETURN:
        if (data->fromHabitat == 0) {
            if (PokemonDex_GetMode(data->param->pokedex) == DEX_HABITAT) {
                PokemonDex_SetMode(data->param->pokedex, DEX_REGIONAL);
            }
            data->param->result = 0;
            next = STATE_LIST;
        } else {
            data->param->result = 0;
            next = STATE_HABITAT;
        }
        break;
    }
    if (data->fromHabitat == 1) {
        Pokedex_FreeHabitatList(data);
    }
    GFL_HeapFree(data->subParam);
    return next;
}

static u32 Pokedex_StateHabitat(PokedexWork *data) {
    PokedexHabitatSave *habitat = SaveControl_GetPokedexHabitatSave(GameData_GetSaveControl(data->param->gameData));
    PokedexHabitatListParam *habitatList;

    data->subParam = GFL_HeapAllocate(HEAPID_POKEDEX, sizeof(PokedexHabitatListParam), FALSE, "zukan.c", 751);
    MI_CpuFill8(data->subParam, 0, sizeof(PokedexHabitatListParam));
    habitatList = data->subParam;
    habitatList->gameData = data->param->gameData;
    if (data->fromDetail == 1 && data->fromHabitat == 0) {
        PokedexCommon_BuildHabitatList(habitat, habitatList, TRUE);
    } else if (data->fromDetail == 1 && data->fromHabitat == 1) {
        PokedexCommon_BuildHabitatList(habitat, habitatList, TRUE);
    } else {
        PokedexCommon_BuildHabitatList(habitat, habitatList, FALSE);
    }
    QueueGameProc(data->procManager, OVERLAY_ID(303), &PokedexHabitat_ProcFunctions, habitatList);
    return Pokedex_SetNextState(data, STATE_AFTER_HABITAT);
}

static u32 Pokedex_StateAfterHabitat(PokedexWork *data) {
    PokedexHabitatListParam *habitatList = data->subParam;
    u32 next;

    switch (habitatList->result) {
    case HABITAT_RESULT_BACK:
        data->param->result = 1;
        next = STATE_EXIT;
        data->fromHabitat = 0;
        break;
    case HABITAT_RESULT_BACK_TO_DETAIL:
        if (data->fromDetail == 1) {
            data->page = POKEDEX_DETAIL_PAGE_MAP;
            next = STATE_DETAIL;
        } else {
            PokemonDex_SetMode(data->param->pokedex, DEX_HABITAT);
            next = STATE_AWARDS;
        }
        data->fromHabitat = 0;
        break;
    case HABITAT_RESULT_AREA: {
        PokedexHabitatSave *habitat = SaveControl_GetPokedexHabitatSave(GameData_GetSaveControl(data->param->gameData));

        next = STATE_DETAIL;
        data->page = POKEDEX_DETAIL_PAGE_INFO;
        data->fromHabitat = 1;
        data->habitatCount =
            PokedexCommon_LoadHabitatSpecies(data->param->pokedex, habitat, &data->habitatList, HEAPID_POKEDEX);
        break;
    }
    default:
        data->param->result = 1;
        next = STATE_EXIT;
        data->fromHabitat = 0;
        break;
    }
    GFL_HeapFree(data->subParam);
    return next;
}

static u32 Pokedex_StateAwards(PokedexWork *data) {
    PokedexHabitatSave *habitat = SaveControl_GetPokedexHabitatSave(GameData_GetSaveControl(data->param->gameData));
    PokedexHabitatSummaryParam *summary;

    data->subParam = GFL_HeapAllocate(HEAPID_POKEDEX, sizeof(PokedexHabitatSummaryParam), FALSE, "zukan.c", 860);
    MI_CpuFill8(data->subParam, 0, sizeof(PokedexHabitatSummaryParam));
    summary = data->subParam;
    summary->gameData = data->param->gameData;
    Pokedex_FreeList(data);
    Pokedex_FreeHabitatList(data);
    PokedexCommon_BuildHabitatSummary(habitat, summary);
    QueueGameProc(data->procManager, OVERLAY_ID(304), &PokedexAreaList_ProcFunctions, summary);
    return Pokedex_SetNextState(data, STATE_AFTER_AWARDS);
}

static u32 Pokedex_StateAfterAwards(PokedexWork *data) {
    PokedexHabitatSummaryParam *summary = data->subParam;
    u32 next;

    switch (summary->result) {
    case AWARDS_RESULT_NONE:
        next = STATE_EXIT;
        data->param->result = 1;
        break;
    case AWARDS_RESULT_CLOSE:
        next = STATE_EXIT;
        data->param->result = 0;
        break;
    case AWARDS_RESULT_HABITATS: {
        PokedexHabitatSave *habitat = SaveControl_GetPokedexHabitatSave(GameData_GetSaveControl(data->param->gameData));

        PokedexHabitatSave_SetSeason(habitat, Season_GetRealTime());
        PokedexHabitatSave_SetType(habitat, 0);
        PokemonDex_SetMode(data->param->pokedex, DEX_HABITAT);
        next = STATE_HABITAT;
        break;
    }
    case AWARDS_RESULT_NATIONAL:
        PokemonDex_GetMode(data->param->pokedex);
        PokemonDex_SetMode(data->param->pokedex, DEX_NATIONAL);
        Pokedex_FreeList(data);
        data->count = PokedexCommon_CreateList(data->param->pokedex, &data->list, HEAPID_POKEDEX);
        next = STATE_LIST;
        break;
    case AWARDS_RESULT_REGIONAL:
        PokemonDex_GetMode(data->param->pokedex);
        PokemonDex_SetMode(data->param->pokedex, DEX_REGIONAL);
        Pokedex_FreeList(data);
        data->count = PokedexCommon_CreateList(data->param->pokedex, &data->list, HEAPID_POKEDEX);
        next = STATE_LIST;
        break;
    default:
        next = STATE_EXIT;
        data->param->result = 1;
        break;
    }
    GFL_HeapFree(data->subParam);
    return next;
}
