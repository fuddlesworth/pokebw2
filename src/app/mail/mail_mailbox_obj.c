#include "types.h"
#include "app/mail/mail_mailbox_local.h"
#include "constants/arc.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "nitro/gx.h"
#include "pml/pml_pokemon_party.h"
#include "system/ui/ui_app_menu_common.h"

// The mailbox screen's cell actors. The ROM doesn't name this file; the name is a guess, after box2_obj.c

typedef struct {
    s16 x;
    s16 y;
    s16 padding4;
    u16 sequence;
    u32 padding8;
    u32 paddingC;
    u32 surface;
    u32 charIndex;
    u32 paletteIndex;
    u32 cellAnimIndex;
    u32 padding20;
    u32 padding24;
    u32 padding28;
    u32 bgPriority;
    u32 padding30;
} MailBoxActorTemplate;

static void MailBox_InitCellActor(MailBoxView *view);
static void MailBox_FreeCellActor(MailBoxView *view);
static CellActor *MailBox_CreateActor(MailBoxView *view, const MailBoxActorTemplate *template);
static void MailBox_FreeActor(MailBoxView *view, u32 index);
static void MailBox_FreeActors(MailBoxView *view);
static void MailBox_OpenIconArc(MailBoxView *view);
static void MailBox_CloseIconArc(MailBoxView *view);
static void MailBox_LoadActorResources(MailBoxView *view);
static void MailBox_LoadButtonResources(MailBoxView *view);

static const CellActorSystemSetup sCellActorSetup = { 0, 0, 0, 512, 4, 64, 4, 64, 0, 6, 4, 4, 32, 16, 16 };

static const MailBoxActorTemplate sActorTemplates[MAILBOX_ACTOR_COUNT] = {
    { 8, 168, 0, 4, 0, 0, CELL_ACTOR_SURFACE_MAIN, 4, 2, 2, 0, 0, 0, 3, 0 },
    { 32, 168, 0, 5, 0, 0, CELL_ACTOR_SURFACE_MAIN, 4, 2, 2, 0, 0, 0, 3, 0 },
    { 64, 16, 0, 5, 0, 1, CELL_ACTOR_SURFACE_MAIN, 3, 1, 1, 0, 0, 0, 1, 0 },
    { 224, 168, 0, 1, 0, 0, CELL_ACTOR_SURFACE_MAIN, 4, 2, 2, 0, 0, 0, 3, 0 },
    { 128, 160, 0, 0, 0, 0, CELL_ACTOR_SURFACE_SUB, 0, 0, 0, 0, 0, 0, 1, 0 },
    { 88, 160, 0, 0, 0, 0, CELL_ACTOR_SURFACE_SUB, 1, 0, 0, 0, 0, 0, 1, 0 },
    { 48, 160, 0, 0, 0, 0, CELL_ACTOR_SURFACE_SUB, 2, 0, 0, 0, 0, 0, 1, 0 },
    { 188, 168, 0, 0, 0, 0, CELL_ACTOR_SURFACE_MAIN, 4, 2, 2, 0, 0, 0, 3, 0 },
};

void MailBox_CreateOBJs(MailBoxWork *work) {
    u32 i;

    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
    for (i = 0; i < 8; i++) {
        work->view->chars[i] = 0;
        work->view->palettes[i] = 0;
        work->view->cellAnims[i] = 0;
    }
    MailBox_OpenIconArc(work->view);
    MailBox_InitCellActor(work->view);
    MailBox_LoadButtonResources(work->view);
    MailBox_LoadActorResources(work->view);
    for (i = 0; i < MAILBOX_ACTOR_COUNT; i++) {
        work->view->actors[i] = MailBox_CreateActor(work->view, &sActorTemplates[i]);
        CellActor_SetAutoAnim(work->view->actors[i], TRUE);
    }
    if (work->view->mailCount <= MAILBOX_PAGE_SIZE) {
        MailBox_SetActorVisible(work->view, MAILBOX_ACTOR_PREVIOUS_PAGE, FALSE);
        MailBox_SetActorVisible(work->view, MAILBOX_ACTOR_NEXT_PAGE, FALSE);
    } else if (work->page == 0) {
        MailBox_SetActorVisible(work->view, MAILBOX_ACTOR_PREVIOUS_PAGE, FALSE);
    } else {
        MailBox_SetActorVisible(work->view, MAILBOX_ACTOR_NEXT_PAGE, FALSE);
    }
    MailBox_SetActorVisible(work->view, 4, FALSE);
    MailBox_SetActorVisible(work->view, 5, FALSE);
    MailBox_SetActorVisible(work->view, 6, FALSE);
}

void MailBox_FreeOBJs(MailBoxWork *work) {
    MailBox_FreeActors(work->view);
    MailBox_FreeCellActor(work->view);
    MailBox_CloseIconArc(work->view);
}

void MailBox_UpdateCellActorUnit(MailBoxView *view) {
    if (view->cellActorUnit != NULL) {
        CellActorSystem_Draw();
    }
}

static void MailBox_InitCellActor(MailBoxView *view) {
    CellActorSystem_Create(&sCellActorSetup, &MailBox_VRAMConfig, HEAPID_MAILBOX_VIEW);
    view->cellActorUnit = CellActorUnit_Create(MAILBOX_ACTOR_COUNT, 0, HEAPID_MAILBOX_VIEW);
    CellActorUnit_UseSystemRenderer(view->cellActorUnit);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void MailBox_FreeCellActor(MailBoxView *view) {
    // BUG: the palette and the cell animations are freed with each other's function. Both are resource 0, so it
    // works
#ifdef BUGFIX
    CellActorSystem_FreeCellAnims(view->cellAnims[0]);
    CellActorSystem_FreePltt(view->palettes[0]);
#else
    CellActorSystem_FreeCellAnims(view->palettes[0]);
    CellActorSystem_FreePltt(view->cellAnims[0]);
#endif
    CellActorUnit_Delete(view->cellActorUnit);
    CellActorSystem_Delete();
}

static CellActor *MailBox_CreateActor(MailBoxView *view, const MailBoxActorTemplate *template) {
    CellActorSetup setup;

    setup.x = template->x;
    setup.y = template->y;
    setup.sequence = template->sequence;
    setup.priority = 0;
    setup.bgPriority = template->bgPriority;
    return CellActor_Create(view->cellActorUnit, view->chars[template->charIndex],
                            view->palettes[template->paletteIndex], view->cellAnims[template->cellAnimIndex], &setup,
                            template->surface, HEAPID_MAILBOX_VIEW);
}

static void MailBox_FreeActor(MailBoxView *view, u32 index) {
    if (view->actors[index] != NULL) {
        CellActor_Delete(view->actors[index]);
        view->actors[index] = NULL;
    }
}

static void MailBox_FreeActors(MailBoxView *view) {
    u32 i;

    for (i = 0; i < MAILBOX_ACTOR_COUNT; i++) {
        MailBox_FreeActor(view, i);
    }
}

void MailBox_SetActorAnim(MailBoxView *view, u32 index, u32 sequence) {
    CellActor_SetSequence(view->actors[index], sequence);
}

void MailBox_SetActorVisible(MailBoxView *view, u32 index, BOOL visible) {
    CellActor_SetVisible(view->actors[index], visible);
}

void MailBox_SetActorPosition(MailBoxView *view, u32 index, int x, int y) {
    CellActorPosition pos;

    pos.x = x;
    pos.y = y;
    if (y < 256) {
        CellActor_SetSurfacePosition(view->actors[index], &pos, CELL_ACTOR_SURFACE_MAIN);
    } else {
        CellActor_SetSurfacePosition(view->actors[index], &pos, CELL_ACTOR_SURFACE_SUB);
    }
    CellActor_SetAnimTime(view->actors[index], 0);
}

void MailBox_SetActorBlend(MailBoxView *view, u32 index, BOOL blend) {
    if (blend == TRUE) {
        CellActor_SetObjMode(view->actors[index], GX_OAM_MODE_XLU);
    } else {
        CellActor_SetObjMode(view->actors[index], GX_OAM_MODE_NORMAL);
    }
}

static void MailBox_OpenIconArc(MailBoxView *view) {
    view->iconArc = GFL_ArcSystemCreateFileHandle(ARCID_POKEICON, HEAPID_MAILBOX_VIEW);
}

static void MailBox_CloseIconArc(MailBoxView *view) {
    GFL_ArcToolFree(view->iconArc);
}

static void MailBox_LoadActorResources(MailBoxView *view) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), HEAPID_MAILBOX_VIEW);
    u32 i;

    for (i = 0; i <= 2; i++) {
        view->chars[i] =
            CellActorSystem_LoadChars(arc, AppMenuCommon_GetItemIconCharFile(), FALSE, TRUE, HEAPID_MAILBOX_VIEW);
    }
    view->palettes[0] = CellActorSystem_LoadPltt(arc, PokemonIcon_GetPaletteFile(), 1, 0, HEAPID_MAILBOX_VIEW);
    view->cellAnims[0] = CellActorSystem_LoadCellAnims(arc, AppMenuCommon_GetItemIconCellFile(0),
                                                       AppMenuCommon_GetItemIconAnimFile(0), HEAPID_MAILBOX_VIEW);
    GFL_ArcToolFree(arc);
}

static void MailBox_LoadButtonResources(MailBoxView *view) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_MAILBOX, HEAPID_MAILBOX_VIEW);

    view->chars[3] = CellActorSystem_LoadChars(arc, 44, TRUE, 0, HEAPID_MAILBOX_VIEW);
    view->palettes[1] = CellActorSystem_LoadPltt(arc, 47, 0, 0, HEAPID_MAILBOX_VIEW);
    view->cellAnims[1] = CellActorSystem_LoadCellAnims(arc, 45, 46, HEAPID_MAILBOX_VIEW);
    GFL_ArcToolFree(arc);
    arc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), HEAPID_MAILBOX_VIEW);
    view->chars[4] = CellActorSystem_LoadChars(arc, AppMenuCommon_GetTouchBarCharFile(), FALSE, 0, HEAPID_MAILBOX_VIEW);
    view->palettes[2] =
        CellActorSystem_LoadPltt(arc, AppMenuCommon_GetTouchBarPaletteFile(), 0, 0x80, HEAPID_MAILBOX_VIEW);
    view->cellAnims[2] = CellActorSystem_LoadCellAnims(arc, AppMenuCommon_GetTouchBarCellFile(0),
                                                       AppMenuCommon_GetTouchBarAnimFile(0), HEAPID_MAILBOX_VIEW);
    GFL_ArcToolFree(arc);
}

void MailBox_ShowReadCursor(MailBoxView *view) {
    MailBox_SetActorPosition(view, MAILBOX_ACTOR_CURSOR, 224, 176);
    MailBox_SetActorAnim(view, MAILBOX_ACTOR_CURSOR, 4);
}
