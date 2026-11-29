// The ROM names this file zknd_tbar.c.
#include "types.h"
#include "app/pokedex/pokedex_detail.h"
#include "constants/sound.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "nnsys/g2d.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_bmp_window_frame.h"

// The Pokédex's copy of the touch bar: a bar at the bottom of a screen with icons that are touched or pressed with
// their keys. An icon plays its pushed animation, or flips on or off, and the bar reports it once the animation ends

// The bar's steps
enum {
    TOUCH_BAR_SEQUENCE_WAIT,
    TOUCH_BAR_SEQUENCE_TOUCHED,
    TOUCH_BAR_SEQUENCE_ANIM,
    TOUCH_BAR_SEQUENCE_DONE,
};

// The icons' resources
enum {
    OBJRES_PALETTE,
    OBJRES_CHARS,
    OBJRES_CELLANIMS,
    OBJRES_COUNT,
};

// The resources of the bar's icons and BG
typedef struct {
    u32 objResource[OBJRES_COUNT];
    u32 bg;
    u32 bgChars;
} PokedexDetailTouchBarResource;

typedef struct PokedexDetailTouchBarItem PokedexDetailTouchBarItem;
typedef void (*PokedexDetailTouchBarItemCallback)(PokedexDetailTouchBarItem *item);

struct PokedexDetailTouchBarItem {
    CellActor *actor;
    BOOL active;
    u32 anim;
    PokedexDetailTouchBarItemCallback callback;
    u32 type;
    PokedexDetailTouchBarIcon icon;
    BOOL pushed;
    BOOL triggered;
};

struct PokedexDetailTouchBar {
    int trigger;
    u32 itemCount;
    int seq;
    BOOL active;
    // Set when an icon is touched, until the app unlocks the bar
    BOOL locked;
    PokedexDetailTouchBarResource resource;
    PokedexDetailTouchBarItem items[0];
};

// The animations, sound, key and type of the bar's own icons
typedef struct {
    u16 activeAnim;
    u16 inactiveAnim;
    u16 pushedAnim;
    u16 se;
    u32 key;
    u32 type;
} PokedexDetailTouchBarIconData;

static void PokedexDetailTouchBarResource_Load(PokedexDetailTouchBarResource *resource, u8 bg, u32 engine,
                                               u32 paletteType, u32 mapping, u8 bgPalette, u8 objPalette, BOOL noBG,
                                               HeapID heapId);
static void PokedexDetailTouchBarResource_Free(PokedexDetailTouchBarResource *resource);
static u32 PokedexDetailTouchBarResource_Get(const PokedexDetailTouchBarResource *resource, u32 index);
static void PokedexDetailTouchBar_LoadScreen(ArcTool *arc, u32 fileId, u32 bg, u32 charOffset, u8 srcX, u8 srcY,
                                             u8 srcWidth, u8 srcHeight, u8 x, u8 y, u8 width, u8 height, u8 palette,
                                             BOOL compressed, HeapID heapId);
static PokedexDetailTouchBarItem *PokedexDetailTouchBar_FindItem(PokedexDetailTouchBar *touchBar, int icon);
static const PokedexDetailTouchBarItem *PokedexDetailTouchBar_FindItemConst(PokedexDetailTouchBar *touchBar, int icon);
static void PokedexDetailTouchBarItem_Init(PokedexDetailTouchBarItem *item, CellActorUnit *unit,
                                           const PokedexDetailTouchBarResource *resource,
                                           const PokedexDetailTouchBarIcon *icon, u32 engine, HeapID heapId);
static void PokedexDetailTouchBarItem_Free(PokedexDetailTouchBarItem *item);
static BOOL PokedexDetailTouchBarItem_CheckTouch(PokedexDetailTouchBarItem *item);
static BOOL PokedexDetailTouchBarItem_IsAnimEnd(const PokedexDetailTouchBarItem *item);
static int PokedexDetailTouchBarItem_GetIcon(const PokedexDetailTouchBarItem *item);
static void PokedexDetailTouchBarItem_SetVisible(PokedexDetailTouchBarItem *item, BOOL visible);
static BOOL PokedexDetailTouchBarItem_GetVisible(const PokedexDetailTouchBarItem *item);
static void PokedexDetailTouchBarItem_SetActive(PokedexDetailTouchBarItem *item, BOOL active);
static void PokedexDetailTouchBarItem_SetKey(PokedexDetailTouchBarItem *item, u32 key);
static void PokedexDetailTouchBarItem_SetFlip(PokedexDetailTouchBarItem *item, BOOL flip);
static BOOL PokedexDetailTouchBarItem_GetFlip(const PokedexDetailTouchBarItem *item);
static void PokedexDetailTouchBarItem_ClearPush(PokedexDetailTouchBarItem *item);
static void PokedexDetailTouchBarItem_PushCallback(PokedexDetailTouchBarItem *item);
static void PokedexDetailTouchBarItem_FlipCallback(PokedexDetailTouchBarItem *item);

static const PokedexDetailTouchBarIconData sPokedexDetailTouchBarIconData[POKEDEX_DETAIL_TOUCH_BAR_ICON_CUSTOM] = {
    { 0, 14, 8, SEQ_SE_CLOSE1, PAD_BUTTON_X, POKEDEX_DETAIL_TOUCH_BAR_TYPE_PUSH },
    { 1, 15, 9, SEQ_SE_CANCEL1, PAD_BUTTON_B, POKEDEX_DETAIL_TOUCH_BAR_TYPE_PUSH },
    { 2, 16, 10, SEQ_SE_SELECT1, PAD_KEY_DOWN, POKEDEX_DETAIL_TOUCH_BAR_TYPE_PUSH },
    { 3, 17, 11, SEQ_SE_SELECT1, PAD_KEY_UP, POKEDEX_DETAIL_TOUCH_BAR_TYPE_PUSH },
    { 4, 18, 12, SEQ_SE_SELECT1, PAD_KEY_LEFT, POKEDEX_DETAIL_TOUCH_BAR_TYPE_PUSH },
    { 5, 19, 13, SEQ_SE_SELECT1, PAD_KEY_RIGHT, POKEDEX_DETAIL_TOUCH_BAR_TYPE_PUSH },
    { 6, 20, 7, SEQ_SE_SYS_07, PAD_BUTTON_Y, POKEDEX_DETAIL_TOUCH_BAR_TYPE_FLIP },
};

PokedexDetailTouchBar *PokedexDetailTouchBar_Create(PokedexDetailTouchBarParam *param, HeapID heapId) {
    u32 size = sizeof(PokedexDetailTouchBar) + param->iconCount * sizeof(PokedexDetailTouchBarItem);
    PokedexDetailTouchBar *touchBar = GFL_HeapAllocate(heapId, size, FALSE, "zknd_tbar.c", 264);
    u32 engine;
    u32 paletteType;
    u32 i;

    MI_CpuFill8(touchBar, 0, size);
    touchBar->itemCount = param->iconCount;
    touchBar->seq = TOUCH_BAR_SEQUENCE_WAIT;
    touchBar->active = TRUE;
    touchBar->locked = FALSE;

    paletteType = PALTYPE_MAIN_BG;
    engine = CELL_ACTOR_VRAM_SUB;
    if (param->bg >= 4) {
        paletteType = PALTYPE_SUB_BG;
    } else {
        engine = CELL_ACTOR_VRAM_MAIN;
    }
    PokedexDetailTouchBarResource_Load(&touchBar->resource, param->bg, engine, paletteType, param->mapping,
                                       param->bgPalette, param->objPalette, param->noBG, heapId);
    for (i = 0; i < touchBar->itemCount; i++) {
        PokedexDetailTouchBarItem_Init(&touchBar->items[i], param->unit, &touchBar->resource, &param->icons[i], engine,
                                       heapId);
    }
    return touchBar;
}

void PokedexDetailTouchBar_Free(PokedexDetailTouchBar *touchBar) {
    u32 i;

    for (i = 0; i < touchBar->itemCount; i++) {
        PokedexDetailTouchBarItem_Free(&touchBar->items[i]);
    }
    PokedexDetailTouchBarResource_Free(&touchBar->resource);
    GFL_HeapFree(touchBar);
}

void PokedexDetailTouchBar_Main(PokedexDetailTouchBar *touchBar) {
    u32 i;

    switch (touchBar->seq) {
    case TOUCH_BAR_SEQUENCE_WAIT:
        touchBar->trigger = -1;
        if (touchBar->active && !touchBar->locked) {
            for (i = 0; i < touchBar->itemCount; i++) {
                if (PokedexDetailTouchBarItem_CheckTouch(&touchBar->items[i])) {
                    touchBar->trigger = i;
                    touchBar->seq = TOUCH_BAR_SEQUENCE_TOUCHED;
                    touchBar->locked = TRUE;
                    break;
                }
            }
        }
        break;
    case TOUCH_BAR_SEQUENCE_TOUCHED:
        touchBar->seq = TOUCH_BAR_SEQUENCE_ANIM;
        // fallthrough
    case TOUCH_BAR_SEQUENCE_ANIM:
        if (PokedexDetailTouchBarItem_IsAnimEnd(&touchBar->items[touchBar->trigger])) {
            touchBar->seq = TOUCH_BAR_SEQUENCE_DONE;
        }
        break;
    case TOUCH_BAR_SEQUENCE_DONE:
        touchBar->seq = TOUCH_BAR_SEQUENCE_WAIT;
        break;
    }

    for (i = 0; i < touchBar->itemCount; i++) {
        PokedexDetailTouchBarItem_ClearPush(&touchBar->items[i]);
    }
}

int PokedexDetailTouchBar_GetTrigger(PokedexDetailTouchBar *touchBar) {
    if (touchBar->seq == TOUCH_BAR_SEQUENCE_DONE && touchBar->trigger != -1) {
        return PokedexDetailTouchBarItem_GetIcon(&touchBar->items[touchBar->trigger]);
    }
    return -1;
}

int PokedexDetailTouchBar_GetTouch(PokedexDetailTouchBar *touchBar) {
    if (touchBar->seq == TOUCH_BAR_SEQUENCE_TOUCHED && touchBar->trigger != -1) {
        return PokedexDetailTouchBarItem_GetIcon(&touchBar->items[touchBar->trigger]);
    }
    return -1;
}

void PokedexDetailTouchBar_SetVisibleAll(PokedexDetailTouchBar *touchBar, BOOL visible) {
    u32 i;

    for (i = 0; i < touchBar->itemCount; i++) {
        PokedexDetailTouchBarItem_SetVisible(&touchBar->items[i], visible);
    }
}

void PokedexDetailTouchBar_SetActiveAll(PokedexDetailTouchBar *touchBar, BOOL active) {
    touchBar->active = active;
}

BOOL PokedexDetailTouchBar_GetActiveAll(PokedexDetailTouchBar *touchBar) {
    return touchBar->active;
}

void PokedexDetailTouchBar_Unlock(PokedexDetailTouchBar *touchBar) {
    touchBar->locked = FALSE;
}

void PokedexDetailTouchBar_SetActive(PokedexDetailTouchBar *touchBar, int icon, BOOL active) {
    PokedexDetailTouchBarItem_SetActive(PokedexDetailTouchBar_FindItem(touchBar, icon), active);
}

void PokedexDetailTouchBar_SetVisible(PokedexDetailTouchBar *touchBar, int icon, BOOL visible) {
    PokedexDetailTouchBarItem_SetVisible(PokedexDetailTouchBar_FindItem(touchBar, icon), visible);
}

BOOL PokedexDetailTouchBar_GetVisible(PokedexDetailTouchBar *touchBar, int icon) {
    return PokedexDetailTouchBarItem_GetVisible(PokedexDetailTouchBar_FindItemConst(touchBar, icon));
}

void PokedexDetailTouchBar_SetKey(PokedexDetailTouchBar *touchBar, int icon, u32 key) {
    PokedexDetailTouchBarItem_SetKey(PokedexDetailTouchBar_FindItem(touchBar, icon), key);
}

void PokedexDetailTouchBar_SetFlip(PokedexDetailTouchBar *touchBar, int icon, BOOL flip) {
    PokedexDetailTouchBarItem_SetFlip(PokedexDetailTouchBar_FindItem(touchBar, icon), flip);
}

BOOL PokedexDetailTouchBar_GetFlip(PokedexDetailTouchBar *touchBar, int icon) {
    return PokedexDetailTouchBarItem_GetFlip(PokedexDetailTouchBar_FindItemConst(touchBar, icon));
}

CellActor *PokedexDetailTouchBar_GetActor(PokedexDetailTouchBar *touchBar, int icon) {
    return PokedexDetailTouchBar_FindItem(touchBar, icon)->actor;
}

void PokedexDetailTouchBar_SetPosition(PokedexDetailTouchBar *touchBar, int icon, const CellActorPosition *pos) {
    PokedexDetailTouchBarItem *item = PokedexDetailTouchBar_FindItem(touchBar, icon);
    u32 surface;

    item->icon.pos = *pos;
    surface = CELL_ACTOR_VRAM_SUB;
    if (touchBar->resource.bg < 4) {
        surface = CELL_ACTOR_VRAM_MAIN;
    }
    // The original truncates the surface to 16 bits
    CellActor_SetSurfacePosition(item->actor, pos, surface);
}

void PokedexDetailTouchBar_Push(PokedexDetailTouchBar *touchBar, int icon) {
    PokedexDetailTouchBar_FindItem(touchBar, icon)->pushed = TRUE;
}

BOOL PokedexDetailTouchBar_IsTriggered(PokedexDetailTouchBar *touchBar, int icon) {
    return PokedexDetailTouchBar_FindItem(touchBar, icon)->triggered;
}

static PokedexDetailTouchBarItem *PokedexDetailTouchBar_FindItem(PokedexDetailTouchBar *touchBar, int icon) {
    u32 i;

    for (i = 0; i < touchBar->itemCount; i++) {
        if (icon == PokedexDetailTouchBarItem_GetIcon(&touchBar->items[i])) {
            return &touchBar->items[i];
        }
    }
    return NULL;
}

static const PokedexDetailTouchBarItem *PokedexDetailTouchBar_FindItemConst(PokedexDetailTouchBar *touchBar, int icon) {
    return PokedexDetailTouchBar_FindItem(touchBar, icon);
}

static void PokedexDetailTouchBarResource_Load(PokedexDetailTouchBarResource *resource, u8 bg, u32 engine,
                                               u32 paletteType, u32 mapping, u8 bgPalette, u8 objPalette, BOOL noBG,
                                               HeapID heapId) {
    ArcTool *arc;

    MI_CpuFill8(resource, 0, sizeof(PokedexDetailTouchBarResource));
    resource->bg = bg;
    arc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), heapId);
    if (!noBG) {
        GFL_G2DIOLoadArcNCLRDefault(arc, AppMenuCommon_GetBarBgPaletteFile(), paletteType, bgPalette * 32, 32, heapId);
        resource->bgChars =
            GFL_BGSystemLoadArcNCGRDynamic(arc, AppMenuCommon_GetBarBgCharFile(), resource->bg, 32 * 64, FALSE, heapId);
        PokedexDetailTouchBar_LoadScreen(arc, AppMenuCommon_GetBarScreenFile(), resource->bg,
                                         CHAR_POSITION(resource->bgChars), 0, 21, 32, 24, 0, 21, 32, 3, bgPalette,
                                         FALSE, heapId);
    }
    resource->objResource[OBJRES_PALETTE] = CellActorSystem_LoadPlttRange(arc, AppMenuCommon_GetTouchBarPaletteFile(),
                                                                          engine, objPalette * 32, 0, 3, heapId);
    resource->objResource[OBJRES_CHARS] =
        CellActorSystem_LoadChars(arc, AppMenuCommon_GetTouchBarCharFile(), FALSE, engine, heapId);
    resource->objResource[OBJRES_CELLANIMS] = CellActorSystem_LoadCellAnims(
        arc, AppMenuCommon_GetTouchBarCellFile(mapping), AppMenuCommon_GetTouchBarAnimFile(mapping), heapId);
    GFL_ArcToolFree(arc);
}

static void PokedexDetailTouchBarResource_Free(PokedexDetailTouchBarResource *resource) {
    CellActorSystem_FreeCellAnims(resource->objResource[OBJRES_CELLANIMS]);
    CellActorSystem_FreeChars(resource->objResource[OBJRES_CHARS]);
    CellActorSystem_FreePltt(resource->objResource[OBJRES_PALETTE]);
    GFL_BGSystemFreeCharMemory(resource->bg, CHAR_POSITION(resource->bgChars), CHAR_SIZE(resource->bgChars));
    MI_CpuFill8(resource, 0, sizeof(PokedexDetailTouchBarResource));
}

static u32 PokedexDetailTouchBarResource_Get(const PokedexDetailTouchBarResource *resource, u32 index) {
    return resource->objResource[index];
}

// Loads a rectangle of a screen file into a BG, with its characters offset by charOffset
static void PokedexDetailTouchBar_LoadScreen(ArcTool *arc, u32 fileId, u32 bg, u32 charOffset, u8 srcX, u8 srcY,
                                             u8 srcWidth, u8 srcHeight, u8 x, u8 y, u8 width, u8 height, u8 palette,
                                             BOOL compressed, HeapID heapId) {
    NNSG2dScreenData *screen;
    void *file = GFL_ArcToolReadHeapNewLZ(arc, fileId, compressed, HEAPID_TAIL(heapId));

    NNS_G2dGetUnpackedScreenData(file, &screen);
    if (charOffset != 0 && GFL_BGSystemGetBGColorPaletteMode(bg) == GX_BG_COLORMODE_16) {
        int i;
        u16 *data = (u16 *)screen->rawData;

        for (i = 0; i < srcWidth * srcHeight; i++) {
            data[i] += charOffset;
        }
    }
    if (GFL_BGSystemIsScriptHeapExists(bg)) {
        GFL_BGSystemLoadScriptArea(bg, x, y, width, height, screen->rawData, srcX, srcY, srcWidth, srcHeight);
        GFL_BGSystemSetScriptPaletteNumber(bg, x, y, width, height, palette);
        GFL_BGSystemLoadScript(bg);
    }
    GFL_HeapFree(file);
}

static void PokedexDetailTouchBarItem_Init(PokedexDetailTouchBarItem *item, CellActorUnit *unit,
                                           const PokedexDetailTouchBarResource *resource,
                                           const PokedexDetailTouchBarIcon *icon, u32 engine, HeapID heapId) {
    CellActorSetup setup;
    u32 chars;
    u32 palette;
    u32 cellAnims;

    MI_CpuFill8(item, 0, sizeof(PokedexDetailTouchBarItem));
    item->icon = *icon;
    item->active = TRUE;
    item->pushed = FALSE;
    MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
    setup.bgPriority = GFL_BGSystemGetBGPriority(resource->bg);
    setup.x = icon->pos.x;
    setup.y = icon->pos.y;
    if (icon->icon >= POKEDEX_DETAIL_TOUCH_BAR_ICON_CUSTOM) {
        chars = icon->chars;
        palette = icon->palette;
        cellAnims = icon->cellAnims;
        item->type = POKEDEX_DETAIL_TOUCH_BAR_TYPE_PUSH;
    } else {
        chars = PokedexDetailTouchBarResource_Get(resource, OBJRES_CHARS);
        palette = PokedexDetailTouchBarResource_Get(resource, OBJRES_PALETTE);
        cellAnims = PokedexDetailTouchBarResource_Get(resource, OBJRES_CELLANIMS);
        item->icon.activeAnim = sPokedexDetailTouchBarIconData[icon->icon].activeAnim;
        item->icon.inactiveAnim = sPokedexDetailTouchBarIconData[icon->icon].inactiveAnim;
        item->icon.pushedAnim = sPokedexDetailTouchBarIconData[icon->icon].pushedAnim;
        item->icon.key = sPokedexDetailTouchBarIconData[icon->icon].key;
        item->icon.se = sPokedexDetailTouchBarIconData[icon->icon].se;
        item->type = sPokedexDetailTouchBarIconData[icon->icon].type;
    }
    item->anim = item->icon.activeAnim;
    setup.sequence = item->icon.activeAnim;
    item->actor = CellActor_Create(unit, chars, palette, cellAnims, &setup, engine, heapId);
    CellActor_SetAutoAnim(item->actor, TRUE);
    switch (item->type) {
    case POKEDEX_DETAIL_TOUCH_BAR_TYPE_PUSH:
        item->callback = PokedexDetailTouchBarItem_PushCallback;
        break;
    case POKEDEX_DETAIL_TOUCH_BAR_TYPE_FLIP:
        item->callback = PokedexDetailTouchBarItem_FlipCallback;
        break;
    }
}

static void PokedexDetailTouchBarItem_Free(PokedexDetailTouchBarItem *item) {
    CellActor_Delete(item->actor);
    MI_CpuFill8(item, 0, sizeof(PokedexDetailTouchBarItem));
}

static BOOL PokedexDetailTouchBarItem_CheckTouch(PokedexDetailTouchBarItem *item) {
    BOOL touched = FALSE;
    BOOL enabled = CellActor_IsVisible(item->actor) & item->active;
    u32 x;
    u32 y;

    item->triggered = FALSE;
    if (enabled) {
        if (GFL_HIDGetTouchPressedPoint(&x, &y)) {
            if (x - item->icon.pos.x <= item->icon.width && y - item->icon.pos.y <= 24) {
                GCTX_HIDSetUsingTouch(TRUE);
                touched = TRUE;
            }
        }
        if (item->icon.key != 0 && (GCTX_HIDGetPressedKeys() & item->icon.key)) {
            GCTX_HIDSetUsingTouch(FALSE);
            touched = TRUE;
        }
        if (item->pushed) {
            GCTX_HIDSetUsingTouch(FALSE);
            touched = TRUE;
        }
        if (touched) {
            item->triggered = TRUE;
            item->callback(item);
            return TRUE;
        }
    }
    return FALSE;
}

static BOOL PokedexDetailTouchBarItem_IsAnimEnd(const PokedexDetailTouchBarItem *item) {
    if (!CellActor_IsAnimActive(item->actor)) {
        return TRUE;
    }
    return FALSE;
}

static int PokedexDetailTouchBarItem_GetIcon(const PokedexDetailTouchBarItem *item) {
    return item->icon.icon;
}

static void PokedexDetailTouchBarItem_SetVisible(PokedexDetailTouchBarItem *item, BOOL visible) {
    CellActor_SetVisible(item->actor, visible);
}

static BOOL PokedexDetailTouchBarItem_GetVisible(const PokedexDetailTouchBarItem *item) {
    return CellActor_IsVisible(item->actor);
}

static void PokedexDetailTouchBarItem_SetActive(PokedexDetailTouchBarItem *item, BOOL active) {
    item->active = active;
    if (active) {
        if (item->anim == item->icon.pushedAnim) {
            item->anim = item->icon.activeAnim;
        }
        CellActor_SetSequence(item->actor, item->anim);
    } else {
        CellActor_SetSequence(item->actor, item->icon.inactiveAnim);
    }
}

static void PokedexDetailTouchBarItem_SetKey(PokedexDetailTouchBarItem *item, u32 key) {
    item->icon.key = key;
}

static void PokedexDetailTouchBarItem_SetFlip(PokedexDetailTouchBarItem *item, BOOL flip) {
    if (flip) {
        item->anim = item->icon.pushedAnim;
    } else {
        item->anim = item->icon.activeAnim;
    }
    CellActor_SetSequence(item->actor, item->anim);
}

static BOOL PokedexDetailTouchBarItem_GetFlip(const PokedexDetailTouchBarItem *item) {
    if (item->anim == item->icon.pushedAnim) {
        return TRUE;
    }
    return FALSE;
}

static void PokedexDetailTouchBarItem_ClearPush(PokedexDetailTouchBarItem *item) {
    item->pushed = FALSE;
}

static void PokedexDetailTouchBarItem_PushCallback(PokedexDetailTouchBarItem *item) {
    item->anim = item->icon.pushedAnim;
    CellActor_SetSequence(item->actor, item->icon.pushedAnim);
    if (item->icon.se != 0) {
        GFL_SoundSEPlay(item->icon.se);
    }
}

static void PokedexDetailTouchBarItem_FlipCallback(PokedexDetailTouchBarItem *item) {
    PokedexDetailTouchBarItem_SetFlip(item, PokedexDetailTouchBarItem_GetFlip(item) ? FALSE : TRUE);
    if (item->icon.se != 0) {
        GFL_SoundSEPlay(item->icon.se);
    }
}
