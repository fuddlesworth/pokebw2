// The ROM names this file sta_act_button.c.
#include "types.h"
#include "constants/arc.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "musical/musical_event.h"
#include "musical/musical_stage_acting.h"
#include "musical/musical_stage_button.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nitro/os.h"
#include "nnsys/g3d.h"

#define STAGE_ITEM_NONE 0xff

// Overlay 209's sta_act_button.c: the buttons of the props in the player's Pokémon's hands, which show the prop's
// texture copied into the button's characters

// The equip positions of the props in the hands
#define STAGE_BUTTON_EQUIP_LEFT 7
#define STAGE_BUTTON_EQUIP_RIGHT 8

static void StageButton_InitGraphic(StaActButton *sys);
static void StageButton_LoadItemTexture(StaActButton *sys, u8 index, u16 itemId, u32 size);

StaActButton *StageButton_InitSystem(HeapID heapId, StaActing *stage, MusicalPoke *pokemon) {
    StaActButton *sys = GFL_HeapAllocate(heapId, sizeof(StaActButton), FALSE, "sta_act_button.c", 87);

    sys->heapId = heapId;
    sys->stage = stage;
    sys->pokemon = pokemon;
    sys->active = FALSE;
    sys->pressed = FALSE;
    sys->selected = STAGE_BUTTON_NONE;
    sys->itemIds[0] = pokemon->equips[STAGE_BUTTON_EQUIP_LEFT].itemId;
    sys->itemIds[1] = sys->pokemon->equips[STAGE_BUTTON_EQUIP_RIGHT].itemId;
    sys->used[0] = FALSE;
    sys->used[1] = FALSE;
    StageButton_InitGraphic(sys);
    GXS_SetVisibleWnd(GX_WNDMASK_W0);
    G2S_SetWnd0InsidePlane(GX_PLANEMASK_ALL, TRUE);
    G2S_SetWndOutsidePlane(GX_PLANEMASK_ALL, FALSE);
    G2S_SetWnd0Position(0, 128, 255, 192);
    return sys;
}

void StageButton_TermSystem(StaActButton *sys) {
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    if (sys->itemIds[0] != STAGE_ITEM_NONE) {
        CellActor_Delete(sys->buttons[0]);
    }
    if (sys->itemIds[1] != STAGE_ITEM_NONE) {
        CellActor_Delete(sys->buttons[1]);
    }
    CellActor_Delete(sys->effect);
    CellActorSystem_FreePltt(sys->palettes[0]);
    CellActorSystem_FreeChars(sys->chars[0]);
    CellActorSystem_FreeCellAnims(sys->cellAnims[0]);
    CellActorSystem_FreePltt(sys->palettes[1]);
    CellActorSystem_FreeChars(sys->chars[1]);
    CellActorSystem_FreeCellAnims(sys->cellAnims[1]);
    CellActorSystem_FreePltt(sys->palettes[2]);
    CellActorSystem_FreeChars(sys->chars[2]);
    CellActorSystem_FreeCellAnims(sys->cellAnims[2]);
    CellActorUnit_Delete(sys->cellActorUnit);
    GFL_HeapFree(sys);
}

void StageButton_UpdateSystem(StaActButton *sys) {
    if (sys->active == TRUE) {
        TouchRect rects[] = {
            { 144, 176, 16, 48 },
            { 144, 176, 208, 240 },
            { TOUCH_RECT_END, 0, 0, 0 },
        };
        s32 hit = GFL_HIDGetTouchPressedRect(rects);

        G2x_SetBlendBrightness_(REG_DB_BLDCNT_ADDR, 0x10, 0);
        if (hit != TOUCH_RECT_NONE && sys->itemIds[hit] != STAGE_ITEM_NONE && sys->used[hit] == FALSE) {
            CellActorPosition pos;

            if (hit == 0) {
                StageActing_UseItem(sys->stage, STAGE_BUTTON_EQUIP_LEFT);
            } else {
                StageActing_UseItem(sys->stage, STAGE_BUTTON_EQUIP_RIGHT);
            }
            G2x_SetBlendBrightness_(REG_DB_BLDCNT_ADDR, 0x10, -8);
            sys->used[hit] = TRUE;
            sys->active = FALSE;
            sys->pressed = TRUE;
            sys->selected = hit;
            pos.x = hit == 0 ? 32 : 224;
            pos.y = 128;
            CellActor_RestartAnim(sys->effect);
            CellActor_SetVisible(sys->effect, TRUE);
            CellActor_SetSurfacePosition(sys->effect, &pos, CELL_ACTOR_SURFACE_SUB);
            GCTX_HIDSetUsingTouch(TRUE);
        }
    }
    if (sys->selected != STAGE_BUTTON_NONE) {
        if (StageActing_IsUsingItem(sys->stage) == FALSE) {
            if (sys->pressed == FALSE) {
                sys->active = TRUE;
                CellActor_SetVisible(sys->buttons[sys->selected], FALSE);
                CellActor_SetVisible(sys->items[sys->selected], FALSE);
                sys->selected = STAGE_BUTTON_NONE;
            }
        } else if (sys->pressed == TRUE) {
            sys->pressed = FALSE;
        }
    }
    if (CellActor_IsVisible(sys->effect) == TRUE && CellActor_IsAnimActive(sys->effect) == FALSE) {
        CellActor_SetVisible(sys->effect, FALSE);
    }
}

static void StageButton_InitGraphic(StaActButton *sys) {
    u8 i;
    MusicalItemTable *itemData = StageActing_GetItemData(sys->stage);
    ArcTool *arc;
    CellActorSetup setup;
    CellActorSetup effectSetup;

    sys->cellActorUnit = CellActorUnit_Create(5, 0, sys->heapId);
    CellActorUnit_UseSystemRenderer(sys->cellActorUnit);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_MUSICAL, sys->heapId);
    sys->palettes[0] = CellActorSystem_LoadPlttRange(arc, 0, CELL_ACTOR_VRAM_SUB, 0, 0, 2, sys->heapId);
    sys->chars[0] = CellActorSystem_LoadChars(arc, 6, FALSE, CELL_ACTOR_VRAM_SUB, sys->heapId);
    sys->cellAnims[0] = CellActorSystem_LoadCellAnims(arc, 18, 21, sys->heapId);
    sys->palettes[1] = CellActorSystem_LoadPlttRange(arc, 1, CELL_ACTOR_VRAM_SUB, 0x40, 0, 1, sys->heapId);
    sys->chars[1] = CellActorSystem_LoadChars(arc, 7, FALSE, CELL_ACTOR_VRAM_SUB, sys->heapId);
    sys->cellAnims[1] = CellActorSystem_LoadCellAnims(arc, 19, 22, sys->heapId);
    GFL_ArcToolFree(arc);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_MUSICAL_SHOT, sys->heapId);
    sys->palettes[2] = CellActorSystem_LoadPltt(arc, 0, CELL_ACTOR_VRAM_SUB, 0x60, sys->heapId);
    sys->chars[2] = CellActorSystem_LoadChars(arc, 26, FALSE, CELL_ACTOR_VRAM_SUB, sys->heapId);
    sys->cellAnims[2] = CellActorSystem_LoadCellAnims(arc, 18, 22, sys->heapId);
    GFL_ArcToolFree(arc);
    for (i = 0; i < 2; i++) {
        if (sys->itemIds[i] != STAGE_ITEM_NONE) {
            u32 size = MusicalItemData_GetTexSize(MusicalItemData_GetItem(itemData, sys->itemIds[i]));

            if (i == 0) {
                setup.x = 32;
            } else {
                setup.x = 224;
            }
            setup.y = 160;
            setup.sequence = i;
            setup.priority = 10;
            setup.bgPriority = 0;
            sys->buttons[i] = CellActor_Create(sys->cellActorUnit, sys->chars[0], sys->palettes[0], sys->cellAnims[0],
                                               &setup, CELL_ACTOR_SURFACE_SUB, sys->heapId);
            setup.sequence = 0;
            sys->items[i] = CellActor_Create(sys->cellActorUnit, sys->chars[1], sys->palettes[1], sys->cellAnims[1],
                                             &setup, CELL_ACTOR_SURFACE_SUB, sys->heapId);
            CellActor_SetVisible(sys->buttons[i], FALSE);
            CellActor_SetVisible(sys->items[i], FALSE);
            StageButton_LoadItemTexture(sys, i, sys->itemIds[i], size);
        }
    }
    effectSetup.x = 128;
    effectSetup.y = 96;
    effectSetup.sequence = 0;
    effectSetup.priority = 0;
    effectSetup.bgPriority = 0;
    sys->effect = CellActor_Create(sys->cellActorUnit, sys->chars[2], sys->palettes[2], sys->cellAnims[2], &effectSetup,
                                   CELL_ACTOR_SURFACE_SUB, sys->heapId);
    CellActor_SetVisible(sys->effect, FALSE);
    CellActor_SetAutoAnim(sys->effect, TRUE);
}

// Copies the prop's texture, of the BillboardActor size `size`, into the characters of the prop's cell
static void StageButton_LoadItemTexture(StaActButton *sys, u8 index, u16 itemId, u32 size) {
    void *file;
    NNSG3dResTex *tex;
    u32 plttOffset;
    u32 texSize;
    u32 plttSize;
    u32 charAddr;
    u8 row;
    u8 height;
    u8 line;
    u8 col;
    u8 width;
    u32 yStart;
    u32 xStart;
    u8 *texData;

    file = GFL_ArcSystemReadHeapNewLZ(ARCID_MUSICAL_ITEM, itemId, FALSE, sys->heapId);
    tex = NNS_G3dGetTex(file);
    texData = (u8 *)tex + tex->texInfo.ofsTex;
    plttOffset = tex->plttInfo.ofsPlttData;
    texSize = tex->texInfo.sizeTex << 3;
    plttSize = tex->plttInfo.sizePltt << 3;
    charAddr = CellActorSystem_GetCharVramAddr(sys->chars[0], TRUE);
    charAddr += index << 11;

    DC_FlushRange((u8 *)tex + plttOffset, plttSize);
    GXS_LoadOBJPltt((u8 *)tex + plttOffset, index << 5, plttSize);
    DC_FlushRange(texData, texSize);
    yStart = 0;
    switch (size) {
    case BILLBOARD_ACTOR_TEXSIZE_32X32:
        // 32 by 32
        xStart = 2;
        yStart = 2;
        width = 4;
        height = 4;
        break;
    case BILLBOARD_ACTOR_TEXSIZE_32X64:
        // 32 by 64
        xStart = 2;
        width = 4;
        height = 8;
        break;
    case BILLBOARD_ACTOR_TEXSIZE_64X32:
        // 64 by 32
        xStart = 0;
        width = 8;
        yStart = 2;
        height = 4;
        break;
    default:
        xStart = 2;
        yStart = 2;
        width = 4;
        height = 4;
        break;
    }
    for (row = 0; row < height; row++) {
        for (line = 0; line < 8; line++) {
            for (col = 0; col < width; col++) {
                GXS_LoadOBJ(texData + (col * 4 + (row * 32 * width + line * width * 4)),
                            charAddr + (line * 4 + ((col + xStart) * 32 + (row + yStart) * 256)), 4);
            }
        }
    }
    GFL_HeapFree(file);
}

void StageButton_SetShowFlag(StaActButton *sys, BOOL show) {
    if (sys->itemIds[0] != STAGE_ITEM_NONE) {
        CellActor_SetVisible(sys->buttons[0], show);
        CellActor_SetVisible(sys->items[0], show);
    }
    if (sys->itemIds[1] != STAGE_ITEM_NONE) {
        CellActor_SetVisible(sys->buttons[1], show);
        CellActor_SetVisible(sys->items[1], show);
    }
    sys->active = show;
}
