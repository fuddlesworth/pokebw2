#include "types.h"
#include "app/ui/ui_print_message.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "pokestar/pokestar_count.h"
#include "pokestar/pokestar_count_graphic.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_palette_anim.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"
#include "text/system/pokewood_lines.h"

// The opening of a Pokéstar Studios movie: a film leader whose count shows on the screens, then the movie's title card
// and tagline. Named after the ROM's "pkwd_count_graphic.c" (the other file of the overlay is pkwd_count_graphic.c)

#define MAIN_ACTOR_COUNT 1
#define SUB_ACTOR_COUNT 6
#define RESOURCE_COUNT 6
#define WINDOW_COUNT 2
#define TIMER_COUNT 4
#define LOAD_COUNT_MAX 8

// What ends the lists of loads, actors and windows, in the field that tells
#define TABLE_END 0xff

// The flags of the work
#define FLAG_WIPE_IN_DONE 0x1
#define FLAG_LEADER_DONE 0x2

// The steps of the opening, in order
enum {
    STEP_START = 0,
    STEP_WAIT_WIPE = 10,
    STEP_PLAY_LEADER = 100,
    STEP_SHOW_COUNT = 105,
    STEP_WAIT_COUNT = 110,
    STEP_SHOW_NUMBERS = 120,
    STEP_WAIT_NUMBERS = 200,
    STEP_WAIT_NUMBERS_FADE = 210,
    STEP_WAIT_BLANK = 220,
    STEP_WAIT_TITLE_FADE_IN = 300,
    STEP_WAIT_TITLE = 310,
    STEP_WAIT_TITLE_FADE_OUT = 320,
    STEP_END = 10000,
};

enum {
    MAIN_WAIT_WIPE_IN,
    MAIN_RUN,
    MAIN_WIPE_OUT,
    MAIN_WAIT_WIPE_OUT,
};

// How the scenes of the leader arrange the BG
enum {
    SCENE_LEADER,
    SCENE_COUNT,
    SCENE_NUMBERS,
};

// A file to load to a palette or BG: where, which file, the offset and, for the palettes and the screens, the size and
// the palette to add
typedef struct {
    u8 target;
    u8 fileId;
    u8 offset;
    u8 extra;
} PokestarCountLoad;

// The files of the cell actors' resources and where their loads go in the work
typedef struct {
    s16 paletteFile;
    s16 paletteSlot;
    s16 paletteOffset;
    s16 paletteCount;
    s16 charsFile;
    s16 charsSlot;
    s16 paddingC;
    s16 paddingE;
    s16 cellFile;
    s16 cellSlot;
    s16 padding14;
    s16 padding16;
    s16 animFile;
    s16 padding1A;
    s16 padding1C;
    s16 padding1E;
} PokestarCountActorResource;

// The resources that a group of cell actors share, and the list that holds them
typedef struct {
    s16 paletteSlot;
    s16 charsSlot;
    s16 cellSlot;
    s16 count;
    s16 isSub;
} PokestarCountActorGroup;

typedef struct {
    u8 sequence;
    u8 priority;
    u8 bgPriority;
    u8 visible;
    u8 padding4;
    u8 flags;
    u8 positionIdx;
    u8 padding7;
} PokestarCountActorEntry;

typedef struct {
    u8 bg;
    u8 x;
    u8 y;
    u8 width;
    u8 height;
    u8 palette;
} PokestarCountWindowSetup;

typedef struct {
    BmpWindow *window;
    u8 printing;
} PokestarCountWindow;

typedef struct {
    u16 heapId;
    u32 resources[RESOURCE_COUNT];
    CellActor *mainActors[MAIN_ACTOR_COUNT];
    CellActor *subActors[SUB_ACTOR_COUNT];
    PokestarCountGraphic *graphic;
    PokestarTitleParam *param;
    Font *font;
    PrintQueue *printQueue;
    PokestarCountWindow windows[WINDOW_COUNT];
    MessageData *messageData[2];
    s32 step;
    s32 scene;
    u32 flags;
    s32 timers[TIMER_COUNT];
    s16 *positions;
} PokestarCountWork;

static BOOL PokestarCount_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PokestarCount_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PokestarCount_Main(GameProc *proc, u32 *state, void *param, void *work);
static void PokestarCount_InitScreen(PokestarCountWork *work);
static void PokestarCount_Step(PokestarCountWork *work);
static void PokestarCount_FreeScreen(PokestarCountWork *work);
static void PokestarCount_StepSequence(PokestarCountWork *work);
static void PokestarCount_RunSequence(PokestarCountWork *work);
static s16 PokestarCount_GetPosition(PokestarCountWork *work, u32 index);
static void PokestarCount_LoadGraphics(PokestarCountWork *work);
static void PokestarCount_LoadTitleGraphics(PokestarCountWork *work, u32 graphicIdx, BOOL loadScreen);
static void PokestarCount_CreateActors(PokestarCountWork *work, u32 surface, const PokestarCountActorEntry *entries,
                                       const PokestarCountActorGroup *group);
static void PokestarCount_LoadActorResources(PokestarCountWork *work, u32 surface,
                                             const PokestarCountActorResource *res);
static void PokestarCount_InitActors(PokestarCountWork *work);
static void PokestarCount_FreeActors(PokestarCountWork *work);
static void PokestarCount_PlayAnim(PokestarCountWork *work, int isSub, int index, u32 sequence);
static void PokestarCount_SetActorVisible(PokestarCountWork *work, int isSub, int index, BOOL visible);
static BOOL PokestarCount_IsActorAnimating(PokestarCountWork *work, int isSub, int index);
static BOOL PokestarCount_PlayLeader(PokestarCountWork *work);
static void PokestarCount_ScrollBG(PokestarCountWork *work, u32 scene);
static void PokestarCount_SetScene(PokestarCountWork *work, u32 scene);
static void PokestarCount_InitPaletteFade(PokestarCountWork *work);
static void PokestarCount_FreePaletteFade(PokestarCountWork *work);
static void PokestarCount_StartFade(PokestarCountWork *work, BOOL fadeIn);
static BOOL PokestarCount_IsFading(PokestarCountWork *work);
static void PokestarCount_SetTimer(PokestarCountWork *work, u32 index, s32 frames);
static s32 PokestarCount_TickTimer(PokestarCountWork *work, u32 index);
static void PokestarCount_InitWindows(PokestarCountWork *work);
static void PokestarCount_FreeWindows(PokestarCountWork *work);
static void PokestarCount_UpdateText(PokestarCountWork *work);
static void PokestarCount_PrintText(PokestarCountWork *work, u32 window, s32 x, s32 y, const StringBuf *stringBuffer,
                                    u32 align, u16 color);
static u16 PokestarCount_GetAlignOffset(const StringBuf *stringBuffer, Font *font, u32 align);
static void PokestarCount_PrintTitle(PokestarCountWork *work);
static u32 PokestarCount_GetTitleGraphicIdx(PokestarCountWork *work);

// The message of the first movie's title, which the others follow
static const u32 sPokestarCountTitleMessageBase[1] = { PokewoodLines_Text_BrycenMan };

static const PokestarCountActorGroup sPokestarCountMainActorGroup = { 0, 1, 2, MAIN_ACTOR_COUNT, FALSE };

static const PokestarCountActorGroup sPokestarCountSubActorGroup = { 3, 4, 5, SUB_ACTOR_COUNT, TRUE };

// Where the BG 2 goes for each scene of the leader
static const CellActorPosition sPokestarCountSceneScrolls[3] = { { 0, 0 }, { 256, 0 }, { 0, 192 } };

static const PokestarCountLoad sPokestarCountPaletteLoads[3] = {
    { PALTYPE_MAIN_BG, 1, 0, 2 },
    { PALTYPE_MAIN_BG, 4, 8, 2 },
    { 0xff, 0, 0, 0 },
};

static const PokestarCountLoad sPokestarCountCharLoads[4] = {
    { 2, 10, 0, 0 },
    { 3, 9, 0, 0 },
    { 1, 13, 0, 0 },
    { 0xff, 0, 0, 0 },
};

static const PokestarCountLoad sPokestarCountScreenLoads[4] = {
    { 2, 21, 0, 0 },
    { 3, 20, 0, 0 },
    { 1, 28, 0, 8 },
    { 0xff, 0, 0, 0 },
};

static const PokestarCountActorEntry sPokestarCountMainActors[2] = {
    { 0, 0x30, 2, 1, 0, 0, 0, 0 },
    { 0xff, 0, 0, 0, 0, 0, 0, 0 },
};

static const PokestarCountWindowSetup sPokestarCountWindowSetups[WINDOW_COUNT + 1] = {
    { 0, 3, 15, 26, 2, 10 },
    { 0, 3, 18, 26, 4, 10 },
    { 0xff, 0, 0, 0, 0, 0 },
};

static const PokestarCountActorResource sPokestarCountActorResource1 = { 5,  3, 8, 0, 14, 4,  0, 0,
                                                                         18, 5, 0, 0, 33, -1, 0, 0 };

static const PokestarCountActorResource sPokestarCountActorResource0 = { 2,  0, 0, 0, 11, 1,  0, 0,
                                                                         17, 2, 0, 0, 32, -1, 0, 0 };

// The graphics of each movie's title card
static const u8 sPokestarCountTitleGraphics[41] = {
    0, 11, 11, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3,  4,  4,  4,  5,  5, 5,
    6, 6,  6,  7, 7, 7, 7, 8, 8, 8, 9, 9, 9, 9, 10, 10, 10, 10, 12, 0,
};

static const PokestarCountLoad sPokestarCountTitlePalettes[14] = {
    { 0, 0x24, 4, 1 }, { 0, 0x25, 4, 1 }, { 0, 0x26, 4, 1 }, { 0, 0x27, 4, 1 }, { 0, 0x28, 4, 1 },
    { 0, 0x29, 4, 1 }, { 0, 0x2a, 4, 1 }, { 0, 0x2b, 4, 1 }, { 0, 0x2c, 4, 1 }, { 0, 0x2d, 4, 1 },
    { 0, 0x2e, 4, 1 }, { 0, 0x2f, 4, 1 }, { 0, 0x30, 4, 1 }, { 0xff, 0, 0, 0 },
};

static const PokestarCountLoad sPokestarCountTitleScreens[14] = {
    { 1, 0x40, 0, 4 }, { 1, 0x41, 0, 4 }, { 1, 0x43, 0, 4 }, { 1, 0x44, 0, 4 }, { 1, 0x45, 0, 4 },
    { 1, 0x46, 0, 4 }, { 1, 0x47, 0, 4 }, { 1, 0x48, 0, 4 }, { 1, 0x49, 0, 4 }, { 1, 0x4a, 0, 4 },
    { 1, 0x4b, 0, 4 }, { 1, 0x4c, 0, 4 }, { 1, 0x4d, 0, 4 }, { 0xff, 0, 0, 0 },
};

static const PokestarCountActorEntry sPokestarCountSubActors[7] = {
    { 0, 0x30, 1, 0, 0, 1, 1, 0 }, { 1, 0x30, 1, 0, 0, 1, 2, 0 }, { 2, 0x30, 1, 0, 0, 1, 2, 0 },
    { 3, 0x28, 1, 0, 0, 1, 2, 0 }, { 4, 0x20, 1, 0, 0, 1, 2, 0 }, { 5, 0x20, 1, 0, 0, 1, 2, 0 },
    { 0xff, 0, 0, 0, 0, 0, 0, 0 },
};

static const PokestarCountLoad sPokestarCountTitleChars[14] = {
    { 1, 0x32, 0, 0 }, { 1, 0x33, 0, 0 }, { 1, 0x34, 0, 0 }, { 1, 0x35, 0, 0 }, { 1, 0x36, 0, 0 },
    { 1, 0x37, 0, 0 }, { 1, 0x38, 0, 0 }, { 1, 0x39, 0, 0 }, { 1, 0x3a, 0, 0 }, { 1, 0x3b, 0, 0 },
    { 1, 0x3c, 0, 0 }, { 1, 0x3d, 0, 0 }, { 1, 0x3e, 0, 0 }, { 0xff, 0, 0, 0 },
};

const GameProcFunctions POKESTAR_COUNT_PROC_FUNCTIONS = { PokestarCount_Init, PokestarCount_Main, PokestarCount_Exit };

// The lines that each movie's title card shows for a boy and a girl
static const s16 sPokestarCountTaglines[41][2] = {
    { PokewoodLines_Text_KidVsBrycenMan, PokewoodLines_Text_GirlVsBrycenMan },
    { PokewoodLines_Text_KidFacesReturnBrycen, PokewoodLines_Text_GirlFacesReturnBrycen },
    { PokewoodLines_Text_KidEndBrycenMan, PokewoodLines_Text_GirlEndBrycenMan },
    { PokewoodLines_Text_EnterNinja, PokewoodLines_Text_EnterNinja_2 },
    { PokewoodLines_Text_NinjasTrap, PokewoodLines_Text_NinjasTrap_2 },
    { PokewoodLines_Text_LittleSisterVsNinja, PokewoodLines_Text_LittleSisterVsNinja_2 },
    { PokewoodLines_Text_NinjaFinalCase, PokewoodLines_Text_NinjaFinalCase_2 },
    { PokewoodLines_Text_TerrorFromSky, PokewoodLines_Text_TerrorFromSky_2 },
    { PokewoodLines_Text_UfoMysteriousWoman, PokewoodLines_Text_UfoMysteriousWoman_2 },
    { PokewoodLines_Text_DecoyPlan, PokewoodLines_Text_DecoyPlan_2 },
    { PokewoodLines_Text_HumanitysUltimateStruggle, PokewoodLines_Text_HumanitysUltimateStruggle_2 },
    { PokewoodLines_Text_TitanicTyranitar, PokewoodLines_Text_TitanicTyranitar_2 },
    { PokewoodLines_Text_MechanicalMenace, PokewoodLines_Text_MechanicalMenace_2 },
    { PokewoodLines_Text_MysteriousBeach, PokewoodLines_Text_MysteriousBeach_2 },
    { PokewoodLines_Text_ReturnMechaTyranitar, PokewoodLines_Text_ReturnMechaTyranitar_2 },
    { PokewoodLines_Text_GlassesDestiny, PokewoodLines_Text_GlassesDestiny_2 },
    { PokewoodLines_Text_PokemonPlanet, PokewoodLines_Text_PokemonPlanet_2 },
    { PokewoodLines_Text_EscapeFromPokemonPlanet, PokewoodLines_Text_EscapeFromPokemonPlanet_2 },
    { PokewoodLines_Text_PenelopesStory, PokewoodLines_Text_MiguelsStory },
    { PokewoodLines_Text_BarbarasStory, PokewoodLines_Text_CamilosStory },
    { PokewoodLines_Text_MariasStory, PokewoodLines_Text_AntoniosStory },
    { PokewoodLines_Text_BeyondDoor, PokewoodLines_Text_BeyondDoor_2 },
    { PokewoodLines_Text_DoorsSecrets, PokewoodLines_Text_DoorsSecrets_2 },
    { PokewoodLines_Text_OpenDoor, PokewoodLines_Text_OpenDoor_2 },
    { PokewoodLines_Text_QuarrelEndsTroubleBegins, PokewoodLines_Text_QuarrelEndsTroubleBegins_2 },
    { PokewoodLines_Text_MysteriousCaller, PokewoodLines_Text_MysteriousCaller_2 },
    { PokewoodLines_Text_TrialsGiantWoman, PokewoodLines_Text_TrialsGiantWoman_2 },
    { PokewoodLines_Text_FarewellDearGiant, PokewoodLines_Text_FarewellDearGiant_2 },
    { PokewoodLines_Text_HorrificMotel, PokewoodLines_Text_HorrificMotel_2 },
    { PokewoodLines_Text_WanderersPark, PokewoodLines_Text_WanderersPark_2 },
    { PokewoodLines_Text_CryFromBeyond, PokewoodLines_Text_CryFromBeyond_2 },
    { PokewoodLines_Text_Initiate, PokewoodLines_Text_Initiate_2 },
    { PokewoodLines_Text_Connect, PokewoodLines_Text_Connect_2 },
    { PokewoodLines_Text_RuntimeException, PokewoodLines_Text_RuntimeException_2 },
    { PokewoodLines_Text_Shutdown, PokewoodLines_Text_Shutdown_2 },
    { PokewoodLines_Text_File1VillageGhosts, PokewoodLines_Text_File1VillageGhosts_2 },
    { PokewoodLines_Text_File2CuriousPossession, PokewoodLines_Text_File2CuriousPossession_2 },
    { PokewoodLines_Text_File3PhantomTreasure, PokewoodLines_Text_File3PhantomTreasure_2 },
    { PokewoodLines_Text_File4MajinMayhem, PokewoodLines_Text_File4MajinMayhem_2 },
    { PokewoodLines_Text_FinalShowdown, PokewoodLines_Text_FinalShowdown_2 },
    { PokewoodLines_Text_MidlifeManJusticeVs, PokewoodLines_Text_MidlifeManJusticeVs_2 },
};

static BOOL PokestarCount_Init(GameProc *proc, u32 *state, void *param, void *data) {
    PokestarCountWork *work;

    GFL_OvlLoad(OVERLAY_ID(139));
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_POKESTAR_COUNT, 0x30000);
    work = GFL_ProcInitSubsystem(proc, sizeof(PokestarCountWork), HEAPID_POKESTAR_COUNT);
    MI_CpuFill8(work, 0, sizeof(PokestarCountWork));
    work->heapId = HEAPID_POKESTAR_COUNT;
    work->param = param;
    work->graphic = PokestarCountGraphic_Create(1, work->heapId);
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, 0, work->heapId);
    work->printQueue = PrintQueue_CreateDefault(work->heapId);
    PokestarCount_InitScreen(work);
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_BLACK, 6, 1, work->heapId);
    return TRUE;
}

static BOOL PokestarCount_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    PokestarCountWork *work = data;
    HeapID heapId;

    if (!PrintQueue_IsEmpty(work->printQueue)) {
        return FALSE;
    }
    PokestarCount_FreeScreen(work);
    PrintQueue_Free(work->printQueue);
    GFL_FontFree(work->font);
    PokestarCountGraphic_Free(work->graphic);
    heapId = work->heapId;
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(heapId);
    GFL_OvlUnload(OVERLAY_ID(139));
    return TRUE;
}

static BOOL PokestarCount_Main(GameProc *proc, u32 *state, void *param, void *data) {
    PokestarCountWork *work = data;

    switch (*state) {
    case MAIN_WAIT_WIPE_IN:
        if (GFL_WipeIsFinished()) {
            (*state)++;
            work->flags |= FLAG_WIPE_IN_DONE;
        }
        break;
    case MAIN_RUN:
        if (work->step == STEP_END) {
            (*state)++;
        }
        break;
    case MAIN_WIPE_OUT:
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_BLACK, 6, 1, work->heapId);
        (*state)++;
        break;
    case MAIN_WAIT_WIPE_OUT:
        if (GFL_WipeIsFinished()) {
            return TRUE;
        }
        break;
    }
    PokestarCount_Step(work);
    PokestarCount_UpdateText(work);
    PokestarCountGraphic_Update(work->graphic);
    PokestarCountGraphic_Unused1(work->graphic);
    PokestarCountGraphic_Unused2(work->graphic);
    return FALSE;
}

static void PokestarCount_InitScreen(PokestarCountWork *work) {
    int i;

    work->step = STEP_START;
    work->scene = 0;
    work->flags = 0;
    for (i = 0; i < TIMER_COUNT; i++) {
        work->timers[i] = 0;
    }
    work->positions = GFL_ArcSystemReadHeapNew(ARCID_PKWD_COUNT, 34, work->heapId);
    work->messageData[0] =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_POKEWOOD_LINES, work->heapId);
    work->messageData[1] = NULL;
    PokestarCount_LoadGraphics(work);
    PokestarCount_LoadTitleGraphics(work, PokestarCount_GetTitleGraphicIdx(work), FALSE);
    PokestarCount_InitWindows(work);
    PokestarCount_InitActors(work);
    PokestarCount_InitPaletteFade(work);
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, 0, 0x3f, 8, 6);
    GFL_BGSystemSetBGEnabled(1, FALSE);
}

static void PokestarCount_Step(PokestarCountWork *work) {
    PokestarCount_StepSequence(work);
}

static void PokestarCount_FreeScreen(PokestarCountWork *work) {
    int i;

    GFL_HeapFree(work->positions);
    PokestarCount_FreeWindows(work);
    for (i = 0; i < 2; i++) {
        if (work->messageData[i] != NULL) {
            GFL_MessageDataFree(work->messageData[i]);
            work->messageData[i] = NULL;
        }
    }
    PokestarCount_FreeActors(work);
    PokestarCount_FreePaletteFade(work);
}

static void PokestarCount_StepSequence(PokestarCountWork *work) {
    PokestarCount_RunSequence(work);
}

static void PokestarCount_RunSequence(PokestarCountWork *work) {
    switch (work->step) {
    case STEP_START:
        work->step = STEP_WAIT_WIPE;
        break;
    case STEP_WAIT_WIPE:
        if (work->flags & FLAG_WIPE_IN_DONE) {
            work->step = STEP_PLAY_LEADER;
            PokestarCount_PlayAnim(work, FALSE, 0, 0);
            GFL_SoundSEPlay(SEQ_SE_SW_PKWOOD_01);
        }
        break;
    case STEP_PLAY_LEADER:
        if (PokestarCount_PlayLeader(work)) {
            break;
        }
        PokestarCount_SetScene(work, SCENE_LEADER);
        work->step = STEP_SHOW_COUNT;
        break;
    case STEP_SHOW_COUNT:
        PokestarCount_SetScene(work, SCENE_COUNT);
        PokestarCount_SetTimer(work, 0, 60);
        work->step = STEP_WAIT_COUNT;
        break;
    case STEP_WAIT_COUNT:
        if (PokestarCount_TickTimer(work, 0) != 0) {
            break;
        }
        PokestarCount_StartFade(work, FALSE);
        work->step = STEP_SHOW_NUMBERS;
        break;
    case STEP_SHOW_NUMBERS:
        PokestarCount_SetScene(work, SCENE_NUMBERS);
        PokestarCount_SetTimer(work, 1, 180);
        work->step = STEP_WAIT_NUMBERS;
        GFL_SoundSEPlay(SEQ_SE_SW_PKWOOD_02);
        break;
    case STEP_WAIT_NUMBERS:
        if (PokestarCount_TickTimer(work, 1) != 0) {
            break;
        }
        if (PokestarCount_IsFading(work)) {
            break;
        }
        PokestarCount_StartFade(work, TRUE);
        work->step = STEP_WAIT_NUMBERS_FADE;
        break;
    case STEP_WAIT_NUMBERS_FADE:
        if (PokestarCount_IsFading(work)) {
            break;
        }
        work->step = STEP_WAIT_BLANK;
        GFL_BGSystemSetBGEnabled(1, FALSE);
        GFL_BGSystemSetBGEnabled(3, FALSE);
        GFL_BGSystemSetBGEnabled(2, FALSE);
        PokestarCount_SetActorVisible(work, TRUE, 0, FALSE);
        PokestarCount_SetActorVisible(work, TRUE, 1, FALSE);
        PokestarCount_SetActorVisible(work, TRUE, 2, FALSE);
        PokestarCount_SetActorVisible(work, TRUE, 3, FALSE);
        PokestarCount_SetActorVisible(work, TRUE, 4, FALSE);
        PokestarCount_SetActorVisible(work, TRUE, 5, FALSE);
        PokestarCount_SetTimer(work, 2, 60);
        break;
    case STEP_WAIT_BLANK:
        if (PokestarCount_TickTimer(work, 2) != 0) {
            break;
        }
        PokestarCount_LoadTitleGraphics(work, PokestarCount_GetTitleGraphicIdx(work), TRUE);
        PokestarCount_PrintTitle(work);
        GFL_BGSystemSetBGEnabled(1, TRUE);
        GFL_BGSystemSetBGEnabled(3, TRUE);
        PokestarCount_StartFade(work, FALSE);
        work->step = STEP_WAIT_TITLE_FADE_IN;
        break;
    case STEP_WAIT_TITLE_FADE_IN:
        if (PokestarCount_IsFading(work)) {
            break;
        }
        work->step = STEP_WAIT_TITLE;
        PokestarCount_SetTimer(work, 2, 180);
        break;
    case STEP_WAIT_TITLE:
        if (PokestarCount_TickTimer(work, 2) != 0) {
            break;
        }
        PokestarCount_StartFade(work, TRUE);
        work->step = STEP_WAIT_TITLE_FADE_OUT;
        break;
    case STEP_WAIT_TITLE_FADE_OUT:
        if (PokestarCount_IsFading(work)) {
            break;
        }
        work->step = STEP_END;
        break;
    case STEP_END:
        break;
    }
}

// The x or the y of a position that the opening's file holds, or 0 past its three positions
static s16 PokestarCount_GetPosition(PokestarCountWork *work, u32 index) {
    if (index >= 6) {
        return 0;
    }
    return work->positions[index];
}

static void PokestarCount_LoadGraphics(PokestarCountWork *work) {
    const PokestarCountLoad *palette = sPokestarCountPaletteLoads;
    const PokestarCountLoad *chars = sPokestarCountCharLoads;
    const PokestarCountLoad *screen = sPokestarCountScreenLoads;
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_PKWD_COUNT, work->heapId);
    int i;

    for (i = 0; i < LOAD_COUNT_MAX; i++, palette++) {
        if (palette->target == TABLE_END) {
            break;
        }
        GFL_G2DIOLoadArcNCLRDefault(arc, palette->fileId, palette->target, palette->offset << 5, palette->extra << 5,
                                    work->heapId);
    }
    for (i = 0; i < LOAD_COUNT_MAX; i++, chars++) {
        if (chars->target == TABLE_END) {
            break;
        }
        GFL_BGSystemLoadArcNCGRStatic(arc, chars->fileId, chars->target, chars->offset, 0, FALSE, work->heapId);
    }
    for (i = 0; i < LOAD_COUNT_MAX; i++, screen++) {
        if (screen->target == TABLE_END) {
            break;
        }
        loadBGScreenToVramByFileNoReserveNegAlign(arc, screen->fileId, screen->target, screen->offset, 0, FALSE,
                                                  work->heapId);
        if (screen->extra != 0) {
            u16 *screenBuf = GFL_BGSystemIsScriptHeapExists(screen->target);
            int row;
            int col;

            for (row = 0; row < 24; row++) {
                for (col = 0; col < 32; col++) {
                    screenBuf[row * 32 + col] += (screen->extra & 0xf) << 12;
                }
            }
            GFL_BGSystemLoadScript(screen->target);
        }
    }
    GFL_ArcToolFree(arc);
    GFL_BGSystemResetStdPalette(0, 0);
}

static void PokestarCount_LoadTitleGraphics(PokestarCountWork *work, u32 graphicIdx, BOOL loadScreen) {
    const PokestarCountLoad *palette = sPokestarCountTitlePalettes;
    const PokestarCountLoad *chars = sPokestarCountTitleChars;
    const PokestarCountLoad *screen = sPokestarCountTitleScreens;
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_PKWD_COUNT, work->heapId);

    if (!loadScreen) {
        palette += graphicIdx;
        GFL_G2DIOLoadArcNCLRDefault(arc, palette->fileId, palette->target, palette->offset << 5, palette->extra << 5,
                                    work->heapId);
    } else {
        chars += graphicIdx;
        GFL_BGSystemLoadArcNCGRStatic(arc, chars->fileId, chars->target, chars->offset, 0, FALSE, work->heapId);
        screen += graphicIdx;
        loadBGScreenToVramByFileNoReserveNegAlign(arc, screen->fileId, screen->target, screen->offset, 0, FALSE,
                                                  work->heapId);
        if (screen->extra != 0) {
            u16 *screenBuf = GFL_BGSystemIsScriptHeapExists(screen->target);
            int row;
            int col;

            for (row = 0; row < 24; row++) {
                for (col = 0; col < 32; col++) {
                    screenBuf[row * 32 + col] += (screen->extra & 0xf) << 12;
                }
            }
            GFL_BGSystemLoadScript(screen->target);
        }
    }
    GFL_ArcToolFree(arc);
    GFL_BGSystemResetStdPalette(0, 0);
}

static void PokestarCount_CreateActors(PokestarCountWork *work, u32 surface, const PokestarCountActorEntry *entries,
                                       const PokestarCountActorGroup *group) {
    int i;
    CellActorUnit *unit = PokestarCountGraphic_GetCellActorUnit(work->graphic);
    CellActorSetup setup;
    CellActor **actors;
    s16 count;
    s16 isSub;
    s16 paletteSlot;
    s16 charsSlot;
    s16 cellSlot;

    MI_CpuFill8(&setup, 0, sizeof(setup));
    isSub = group->isSub;
    paletteSlot = group->paletteSlot;
    charsSlot = group->charsSlot;
    cellSlot = group->cellSlot;
    count = group->count;
    if (isSub == 0) {
        actors = work->mainActors;
    } else {
        actors = work->subActors;
    }
    for (i = 0; i < count; entries++, i++) {
        u32 positionIdx;
        s16 x;
        s16 y;
        BOOL visible;
        BOOL animated;

        if (entries->sequence == TABLE_END) {
            break;
        }
        positionIdx = entries->positionIdx * 2;
        x = PokestarCount_GetPosition(work, positionIdx);
        y = PokestarCount_GetPosition(work, positionIdx + 1);
        setup.x = x;
        setup.y = y;
        setup.sequence = entries->sequence;
        setup.priority = entries->priority;
        setup.bgPriority = entries->bgPriority;
        actors[i] = CellActor_Create(unit, work->resources[charsSlot], work->resources[paletteSlot],
                                     work->resources[cellSlot], &setup, surface, work->heapId);
        visible = FALSE;
        if (entries->visible == 1) {
            visible = TRUE;
        }
        CellActor_SetVisible(actors[i], visible);
        animated = FALSE;
        if (entries->flags & 1) {
            animated = TRUE;
        }
        CellActor_SetAutoAnim(actors[i], animated);
        if (entries->flags & 2) {
            CellActor_SetFlip(actors[i], 1, TRUE);
        }
        if (entries->flags & 4) {
            CellActor_SetFlip(actors[i], 0, TRUE);
        }
    }
}

static void PokestarCount_LoadActorResources(PokestarCountWork *work, u32 surface,
                                             const PokestarCountActorResource *res) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_PKWD_COUNT, work->heapId);

    PokestarCountGraphic_GetCellActorUnit(work->graphic);
    work->resources[res->paletteSlot] = CellActorSystem_LoadPlttRange(
        arc, res->paletteFile, surface, res->paletteOffset << 5, 0, res->paletteCount, work->heapId);
    work->resources[res->charsSlot] = CellActorSystem_LoadChars(arc, res->charsFile, FALSE, surface, work->heapId);
    work->resources[res->cellSlot] = CellActorSystem_LoadCellAnims(arc, res->cellFile, res->animFile, work->heapId);
    GFL_ArcToolFree(arc);
}

static void PokestarCount_InitActors(PokestarCountWork *work) {
    PokestarCountGraphic_GetCellActorUnit(work->graphic);
    PokestarCount_LoadActorResources(work, 0, &sPokestarCountActorResource0);
    PokestarCount_LoadActorResources(work, 0, &sPokestarCountActorResource1);
    PokestarCount_CreateActors(work, 0, sPokestarCountMainActors, &sPokestarCountMainActorGroup);
    PokestarCount_CreateActors(work, 0, sPokestarCountSubActors, &sPokestarCountSubActorGroup);
    CellActor_SetObjMode(work->mainActors[0], 1);
    GFL_NetSetIconScreen(FALSE, work->heapId);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void PokestarCount_FreeActors(PokestarCountWork *work) {
    int i;

    CellActor_Delete(work->mainActors[0]);
    for (i = 0; i < SUB_ACTOR_COUNT; i++) {
        CellActor_Delete(work->subActors[i]);
    }
    CellActorSystem_FreePltt(work->resources[0]);
    CellActorSystem_FreeChars(work->resources[1]);
    CellActorSystem_FreeCellAnims(work->resources[2]);
    CellActorSystem_FreePltt(work->resources[3]);
    CellActorSystem_FreeChars(work->resources[4]);
    CellActorSystem_FreeCellAnims(work->resources[5]);
}

static void PokestarCount_PlayAnim(PokestarCountWork *work, int isSub, int index, u32 sequence) {
    if (isSub == 0) {
        if (index < MAIN_ACTOR_COUNT) {
            CellActor_SetSequence(work->mainActors[index], (u16)sequence);
            CellActor_SetAutoAnim(work->mainActors[index], TRUE);
        }
    } else if (index < SUB_ACTOR_COUNT) {
        CellActor_SetSequence(work->subActors[index], (u16)sequence);
        CellActor_SetAutoAnim(work->subActors[index], TRUE);
    }
}

static void PokestarCount_SetActorVisible(PokestarCountWork *work, int isSub, int index, BOOL visible) {
    if (isSub == 0) {
        if (index < MAIN_ACTOR_COUNT) {
            CellActor_SetVisible(work->mainActors[index], visible);
        }
    } else if (index < SUB_ACTOR_COUNT) {
        CellActor_SetVisible(work->subActors[index], visible);
    }
}

static BOOL PokestarCount_IsActorAnimating(PokestarCountWork *work, int isSub, int index) {
    BOOL result = TRUE;

    if (isSub == 0) {
        if (index >= MAIN_ACTOR_COUNT) {
            return FALSE;
        }
        if (!CellActor_IsAnimActive(work->mainActors[index])) {
            result = FALSE;
        }
    } else {
        if (index >= SUB_ACTOR_COUNT) {
            return FALSE;
        }
        if (!CellActor_IsAnimActive(work->subActors[index])) {
            result = FALSE;
        }
    }
    return result;
}

// Runs the leader's animation, which has three parts. Returns whether it is still running
static BOOL PokestarCount_PlayLeader(PokestarCountWork *work) {
    BOOL running = TRUE;

    if (!PokestarCount_IsActorAnimating(work, FALSE, 0)) {
        PokestarCount_PlayAnim(work, FALSE, 0, 0);
        work->scene++;
        if (work->scene > 2) {
            work->scene = 2;
            work->flags |= FLAG_LEADER_DONE;
            running = FALSE;
        }
        PokestarCount_ScrollBG(work, work->scene);
    }
    return running;
}

static void PokestarCount_ScrollBG(PokestarCountWork *work, u32 scene) {
    GFL_BGSystemMoveBG(2, BG_MOVE_SET_X, sPokestarCountSceneScrolls[scene].x);
    GFL_BGSystemMoveBG(2, BG_MOVE_SET_Y, sPokestarCountSceneScrolls[scene].y);
}

static void PokestarCount_SetScene(PokestarCountWork *work, u32 scene) {
    if (scene == SCENE_LEADER) {
        CellActorPosition pos;

        PokestarCount_SetActorVisible(work, FALSE, 0, FALSE);
        CellActor_GetSurfacePosition(work->mainActors[0], &pos, 0);
        pos.y = 256;
        CellActor_SetSurfacePosition(work->mainActors[0], &pos, 0);
    } else if (scene == SCENE_COUNT) {
        GFL_BGSystemSetBGEnabled(3, FALSE);
        GFL_BGSystemSetBGEnabled(2, FALSE);
    } else {
        GFL_BGSystemSetBGEnabled(1, TRUE);
        PokestarCount_SetActorVisible(work, TRUE, 0, TRUE);
        PokestarCount_SetActorVisible(work, TRUE, 1, TRUE);
        PokestarCount_SetActorVisible(work, TRUE, 2, TRUE);
        PokestarCount_SetActorVisible(work, TRUE, 3, TRUE);
        PokestarCount_SetActorVisible(work, TRUE, 4, TRUE);
        PokestarCount_SetActorVisible(work, TRUE, 5, TRUE);
        PokestarCount_PlayAnim(work, TRUE, 0, 0);
        PokestarCount_PlayAnim(work, TRUE, 1, 1);
        PokestarCount_PlayAnim(work, TRUE, 2, 2);
        PokestarCount_PlayAnim(work, TRUE, 3, 3);
        PokestarCount_PlayAnim(work, TRUE, 4, 4);
        PokestarCount_PlayAnim(work, TRUE, 5, 5);
    }
}

static void PokestarCount_InitPaletteFade(PokestarCountWork *work) {
    PaletteFade *fade = PokestarCountGraphic_GetPaletteFade(work->graphic);

    PaletteFade_AllocBuffer(fade, 0, 0x180, work->heapId);
    PaletteFade_AllocBuffer(fade, 2, 0x180, work->heapId);
    PaletteFade_LoadFromVRAM(fade, 0, 0, 0x180);
    PaletteFade_LoadFromVRAM(fade, 2, 0, 0x180);
}

static void PokestarCount_FreePaletteFade(PokestarCountWork *work) {
    PaletteFade *fade = PokestarCountGraphic_GetPaletteFade(work->graphic);

    PaletteFade_FreeBuffer(fade, 0);
    PaletteFade_FreeBuffer(fade, 2);
}

static void PokestarCount_StartFade(PokestarCountWork *work, BOOL fadeIn) {
    PaletteFade *fade = PokestarCountGraphic_GetPaletteFade(work->graphic);
    u8 start;
    u8 end;
    s8 delay;

    if (!fadeIn) {
        start = 16;
        end = 0;
        delay = 4;
    } else {
        start = 0;
        end = 16;
        delay = 4;
    }
    PaletteFade_StartFade(fade, 1, 0xfff, delay, start, end, 0, GFL_VBlankGetTCBManager());
    PaletteFade_StartFade(fade, 4, 0xfff, delay, start, end, 0, GFL_VBlankGetTCBManager());
}

static BOOL PokestarCount_IsFading(PokestarCountWork *work) {
    BOOL fading = TRUE;

    if (PaletteFade_GetActiveMask(PokestarCountGraphic_GetPaletteFade(work->graphic)) == 0) {
        fading = FALSE;
    }
    return fading;
}

static void PokestarCount_SetTimer(PokestarCountWork *work, u32 index, s32 frames) {
    work->timers[index] = frames;
}

static s32 PokestarCount_TickTimer(PokestarCountWork *work, u32 index) {
    work->timers[index]--;
    if (work->timers[index] <= 0) {
        work->timers[index] = 0;
    }
    return work->timers[index];
}

static void PokestarCount_InitWindows(PokestarCountWork *work) {
    int i;
    const PokestarCountWindowSetup *setup = sPokestarCountWindowSetups;
    ArcTool *arc;

    for (i = 0; i < WINDOW_COUNT; i++, setup++) {
        if (setup->bg == TABLE_END) {
            break;
        }
        work->windows[i].window =
            BmpWindow_CreateDynamic(setup->bg, setup->x, setup->y, setup->width, setup->height, setup->palette, TRUE);
        BmpWindow_FlushMap(work->windows[i].window);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(work->windows[i].window));
    }
    arc = GFL_ArcSystemCreateFileHandle(ARCID_FONT, work->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 6, PALTYPE_MAIN_BG, 0x140, 0x20, work->heapId);
    GFL_ArcToolFree(arc);
}

static void PokestarCount_FreeWindows(PokestarCountWork *work) {
    int i;

    for (i = 0; i < WINDOW_COUNT; i++) {
        if (work->windows[i].window != NULL) {
            BmpWindow_Free(work->windows[i].window);
            work->windows[i].window = NULL;
        }
    }
}

static void PokestarCount_UpdateText(PokestarCountWork *work) {
    int i;

    PrintQueue_Main(work->printQueue);
    for (i = 0; i < WINDOW_COUNT; i++) {
        PrintQueue *queue = work->printQueue;

        if (work->windows[i].printing &&
            !PrintQueue_IsBitmapPending(queue, BmpWindow_GetBitmap(work->windows[i].window))) {
            BmpWindow_FlushChar(work->windows[i].window);
            work->windows[i].printing = FALSE;
        }
    }
}

// Prints a text so that its left, right or center is at x
static void PokestarCount_PrintText(PokestarCountWork *work, u32 window, s32 x, s32 y, const StringBuf *stringBuffer,
                                    u32 align, u16 color) {
    u16 offset = PokestarCount_GetAlignOffset(stringBuffer, work->font, align);
    PrintQueue *queue = work->printQueue;

    PrintQueue_PrintColor(queue, BmpWindow_GetBitmap(work->windows[window].window), x - offset, y, stringBuffer,
                          work->font, color);
    work->windows[window].printing = TRUE;
}

static u16 PokestarCount_GetAlignOffset(const StringBuf *stringBuffer, Font *font, u32 align) {
    if (align == PRINT_ALIGN_RIGHT) {
        return GFL_FontGetBlockWidth(stringBuffer, font, 0);
    } else if (align == PRINT_ALIGN_CENTER) {
        return GFL_FontGetBlockWidth(stringBuffer, font, 0) / 2;
    }
    return 0;
}

// Prints the movie's title and its tagline
static void PokestarCount_PrintTitle(PokestarCountWork *work) {
    s32 lineId;
    WordSet *wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
    StringBuf *title = GFL_MessageDataLoadStringBufferNew(work->messageData[0],
                                                          sPokestarCountTitleMessageBase[0] + work->param->movie);
    StringBuf *tagline;
    StringBuf *buf;

    PokestarCount_PrintText(work, 0, 0x68, 0, title, PRINT_ALIGN_CENTER, PRINT_COLOR(1, 2, 0));
    GFL_StringBufFree(title);
    lineId = sPokestarCountTaglines[work->param->movie][work->param->gender];
    if (work->param->title != NULL) {
        buf = GFL_StringBufCreate(0x100, work->heapId);
        GFL_WordSetSetStringBuffer(wordSet, 0, work->param->title, 0, 1, 2);
        tagline = GFL_MessageDataLoadStringBufferNew(work->messageData[0], lineId);
        GFL_WordSetFormatStringBuffer(wordSet, buf, tagline);
        PokestarCount_PrintText(work, 1, 0x68, 0, buf, PRINT_ALIGN_CENTER, PRINT_COLOR(1, 2, 0));
        GFL_StringBufFree(tagline);
    } else {
        buf = GFL_MessageDataLoadStringBufferNew(work->messageData[0], lineId);
        PokestarCount_PrintText(work, 1, 0x68, 0, buf, PRINT_ALIGN_CENTER, PRINT_COLOR(1, 2, 0));
    }
    GFL_StringBufFree(buf);
    GFL_WordSetSystemFree(wordSet);
}

static u32 PokestarCount_GetTitleGraphicIdx(PokestarCountWork *work) {
    return sPokestarCountTitleGraphics[work->param->movie];
}
