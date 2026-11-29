#include "types.h"
#include "app/pokedex/pokedex_info.h"
#include "app/pokedex/pokedex_nickname.h"
#include "app/pokedex/pokedex_registration.h"
#include "app/pokedex/pokedex_registration_graphic.h"
#include "constants/arc.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_fade.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"

// The Pokédex registration: the Pokémon's entry, and then the nickname question. The name is a guess from the
// parameter's name in the returns that queue it (ZukanToroku, Pokédex registration), and the file's strings

// The BGs of the cover that the entry gives way to, and the files that it loads from the Pokédex graphics
#define BG_COVER 1
#define FILE_COVER_PALETTE 7
#define FILE_COVER_CHARS 0x11
#define FILE_COVER_SCREEN 0x28
#define COVER_CHARS_SIZE 0x800
#define COVER_SCREEN_SIZE 0x600
// The BGs of the entry, hidden once the cover is shown
#define BG_ENTRY_TOP 0
#define BG_ENTRY_BOTTOM 2

// The BGs that the entry's fade blends
#define BLEND_BGS (GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2 | GX_BLEND_PLANEMASK_BG3)

// The two parts of the registration
enum {
    PHASE_ENTRY,
    PHASE_NICKNAME,
};

// The steps of the entry
enum {
    ENTRY_WAIT_FADE_IN,
    ENTRY_WAIT_KEY,
    ENTRY_WAIT_SLIDE,
    ENTRY_FADE_OUT,
    ENTRY_FADE_IN,
    ENTRY_WAIT_DONE,
};

// The steps of the nickname question
enum {
    NICKNAME_WAIT_FADE_IN,
    NICKNAME_START,
    NICKNAME_WAIT_ANSWER,
    NICKNAME_WAIT_FADE_OUT,
    NICKNAME_DONE,
};

typedef struct {
    u16 heapId;
    PokedexRegistrationGraphic *graphic;
    Font *font;
    PrintQueue *printQueue;
    u32 phase;
    u32 step;
    // The blend of the entry's fade, in sixteenths, and the frames until it changes
    u32 blend;
    u32 blendTimer;
    PokedexInfo *info;
    PokedexNickname *nickname;
    TCB *vblankTask;
    BOOL coverLoaded;
    // The characters of the cover, as GFL_BGSystemLoadArcNCGRDynamic returns them
    u32 coverChars;
} PokedexRegistrationWork;

static BOOL PokedexRegistration_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PokedexRegistration_Main(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PokedexRegistration_Exit(GameProc *proc, u32 *state, void *param, void *work);
static void PokedexRegistration_LoadCover(PokedexRegistrationWork *work);
static void PokedexRegistration_FreeCover(PokedexRegistrationWork *work);
static void PokedexRegistration_VBlank(TCB *tcb, void *data);

const GameProcFunctions POKEDEX_REGISTRATION_PROC_FUNCTIONS = { PokedexRegistration_Init, PokedexRegistration_Main,
                                                                PokedexRegistration_Exit };

static BOOL PokedexRegistration_Init(GameProc *proc, u32 *state, void *param, void *data) {
    PokedexRegistrationParam *prm = param;
    PokedexRegistrationWork *work;
    BOOL cryOnly;

    GFL_OvlLoad(OVERLAY_ID(139));
    GFL_OvlLoad(OVERLAY_ID(296));
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_POKEDEX_REGISTRATION, 0x80000);
    work = GFL_ProcInitSubsystem(proc, sizeof(PokedexRegistrationWork), HEAPID_POKEDEX_REGISTRATION);
    MI_CpuFill8(work, 0, sizeof(PokedexRegistrationWork));
    work->heapId = HEAPID_POKEDEX_REGISTRATION;
    work->graphic = PokedexRegistrationGraphic_Create(1, work->heapId);
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, work->heapId);
    work->printQueue = PrintQueue_CreateDefault(work->heapId);
    if (prm->mode == 0) {
        work->phase = PHASE_ENTRY;
        work->step = ENTRY_WAIT_FADE_IN;
    } else {
        work->phase = PHASE_NICKNAME;
        work->step = NICKNAME_WAIT_FADE_IN;
    }
    cryOnly = FALSE;
    if (prm->mode != 0) {
        cryOnly = TRUE;
    }
    work->info = PokedexInfo_CreateForPartyPkm(work->heapId, prm->pkm, prm->nationalDex, TRUE, cryOnly, 0, 0,
                                               PokedexRegistrationGraphic_GetCellActorUnit(work->graphic), work->font,
                                               work->printQueue, NULL, NULL, NULL);
    work->nickname = PokedexNickname_Create(work->heapId, prm->pkm, prm->boxMessage, prm->boxes, prm->box,
                                            PokedexRegistrationGraphic_GetCellActorUnit(work->graphic), work->font,
                                            work->printQueue, prm->gameData);
    GFL_NetSetIconScreen(FALSE, work->heapId);
    if (work->phase == PHASE_NICKNAME) {
        PokedexRegistration_LoadCover(work);
    }
    work->vblankTask = GFL_VBlankTCBAdd(PokedexRegistration_VBlank, work, 1);
    GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 0, 2);
    return TRUE;
}

static BOOL PokedexRegistration_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    PokedexRegistrationWork *work = data;

    GFL_TCBRemove(work->vblankTask);
    PokedexRegistration_FreeCover(work);
    PokedexNickname_Free(work->nickname);
    PokedexInfo_Free(work->info);
    PrintQueue_Clear(work->printQueue);
    PrintQueue_Free(work->printQueue);
    GFL_FontFree(work->font);
    PokedexRegistrationGraphic_Free(work->graphic);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_POKEDEX_REGISTRATION);
    GFL_OvlUnload(OVERLAY_ID(296));
    GFL_OvlUnload(OVERLAY_ID(139));
    return TRUE;
}

static BOOL PokedexRegistration_Main(GameProc *proc, u32 *state, void *param, void *data) {
    PokedexRegistrationWork *work = data;
    PokedexRegistrationParam *prm = param;
    BOOL done = FALSE;
    BOOL pressed;
    BOOL touched;
    BOOL nicknameDone;

    PokedexInfo_Update(work->info);
    nicknameDone = PokedexNickname_Update(work->nickname);
    switch (work->phase) {
    case PHASE_ENTRY:
        switch (work->step) {
        case ENTRY_WAIT_FADE_IN:
            if (!GFL_FadeIsRunning()) {
                PokedexInfo_Start(work->info);
                work->step = ENTRY_WAIT_KEY;
            }
            break;
        case ENTRY_WAIT_KEY:
            pressed = FALSE;
            touched = GFL_HIDIsTouchPressed();
            if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
                GCTX_HIDSetUsingTouch(FALSE);
                pressed = TRUE;
            }
            if (touched) {
                pressed = TRUE;
                GCTX_HIDSetUsingTouch(TRUE);
            }
            if (pressed) {
                PokedexInfo_SetReady(work->info);
                work->step = ENTRY_WAIT_SLIDE;
            }
            break;
        case ENTRY_WAIT_SLIDE:
            if (PokedexInfo_IsSlidingIn(work->info) || PokedexInfo_IsDone(work->info)) {
                work->blendTimer = 0;
                work->blend = 16;
                work->step = ENTRY_FADE_OUT;
            }
            break;
        case ENTRY_FADE_OUT:
            work->blendTimer++;
            if (work->blendTimer == 4) {
                work->blendTimer = 0;
                work->blend--;
            }
            G2x_SetBlendBrightnessExt_(REG_BLDCNT_ADDR, BLEND_BGS, BLEND_BGS, work->blend, 0, work->blend - 16);
            if (work->blend == 0) {
                PokedexInfo_FreeEntry(work->info);
                PokedexRegistration_LoadCover(work);
                work->step = ENTRY_FADE_IN;
            }
            break;
        case ENTRY_FADE_IN:
            work->blendTimer++;
            if (work->blendTimer == 4) {
                work->blendTimer = 0;
                work->blend++;
            }
            G2x_SetBlendBrightnessExt_(REG_BLDCNT_ADDR, BLEND_BGS, BLEND_BGS, work->blend, 0, work->blend - 16);
            if (work->blend == 16) {
                work->step = ENTRY_WAIT_DONE;
            }
            break;
        case ENTRY_WAIT_DONE:
            if (PokedexInfo_IsDone(work->info)) {
                work->phase = PHASE_NICKNAME;
                work->step = NICKNAME_START;
            }
            break;
        }
        break;
    case PHASE_NICKNAME:
        switch (work->step) {
        case NICKNAME_WAIT_FADE_IN:
            if (!GFL_FadeIsRunning()) {
                PokedexInfo_RequestCry(work->info);
                work->step = NICKNAME_START;
            }
            break;
        case NICKNAME_START:
            PokedexNickname_Start(work->nickname);
            work->step = NICKNAME_WAIT_ANSWER;
            break;
        case NICKNAME_WAIT_ANSWER:
            if (nicknameDone == TRUE) {
                GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 0, 16, 2);
                work->step = NICKNAME_WAIT_FADE_OUT;
            }
            break;
        case NICKNAME_WAIT_FADE_OUT:
            if (!GFL_FadeIsRunning()) {
                switch (PokedexNickname_GetAnswer(work->nickname)) {
                case POKEDEX_NICKNAME_NUMBER:
                    prm->nickname = FALSE;
                    break;
                case POKEDEX_NICKNAME_YES:
                    prm->nickname = TRUE;
                    break;
                }
                work->step = NICKNAME_DONE;
                done = TRUE;
            }
            break;
        }
        break;
    }
    PrintQueue_Main(work->printQueue);
    PokedexRegistrationGraphic_Update(work->graphic);
    PokedexRegistrationGraphic_Begin3D(work->graphic);
    PokedexRegistrationGraphic_End3D(work->graphic);
    return done;
}

// Loads the cover that follows the entry
static void PokedexRegistration_LoadCover(PokedexRegistrationWork *work) {
    ArcTool *arc;

    work->coverLoaded = TRUE;
    GFL_BGSystemClearScript(3);
    GFL_BGSystemSetBGPriority(1, 3);
    GFL_BGSystemSetBGPriority(3, 0);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEDEX_GRA, work->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, FILE_COVER_PALETTE, 0, 0, 0x20, work->heapId);
    work->coverChars =
        GFL_BGSystemLoadArcNCGRDynamic(arc, FILE_COVER_CHARS, BG_COVER, COVER_CHARS_SIZE, FALSE, work->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, FILE_COVER_SCREEN, BG_COVER, (u16)work->coverChars,
                                              COVER_SCREEN_SIZE, FALSE, work->heapId);
    GFL_ArcToolFree(arc);
    GFL_BGSystemLoadScript(BG_COVER);
}

static void PokedexRegistration_FreeCover(PokedexRegistrationWork *work) {
    GFL_BGSystemFreeCharMemory(BG_COVER, CHAR_POSITION(work->coverChars), CHAR_SIZE(work->coverChars));
}

// Hides the entry's BGs once the cover is loaded
static void PokedexRegistration_VBlank(TCB *tcb, void *data) {
    PokedexRegistrationWork *work = data;

    if (work->coverLoaded) {
        GFL_BGSystemSetBGEnabled(BG_ENTRY_TOP, FALSE);
        GFL_BGSystemSetBGEnabled(BG_ENTRY_BOTTOM, FALSE);
        work->coverLoaded = FALSE;
    }
}
