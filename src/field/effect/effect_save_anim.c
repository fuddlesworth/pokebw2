// The ROM names this file field_saveanime.c.
// The icon that shows over the player while the game saves, which animates on a background layer. The name is the
// ROM's own, from GFL_HeapAllocate's file argument.
#include "types.h"
#include "constants/arc.h"
#include "field/camera/camera.h"
#include "field/effect/effect.h"
#include "field/map/map.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "nitro/fx.h"
#include "nnsys/g3d.h"
#include "system/game/game_data.h"
#include "system/game/game_system.h"
#include "system/player/player_my_status.h"

struct FieldSaveAnime {
    Field *field;
    BmpWin *window;
    u16 offsetX;
    u16 offsetY;
    TCB *tcb;
    GFLBitmap *bitmap;
    int timer;
    u32 frame;
};

// How long each frame of the icon shows, and which frame of the bitmap follows
typedef struct {
    u16 nextBitmapFrame;
    u16 duration;
} SaveAnimStep;

static void FieldSaveanime_LoadResource(FieldSaveAnime *anim, HeapID heapId);
static void FieldSaveanime_DeleteResource(FieldSaveAnime *anim);
static void FieldSaveanime_CreateWindow(FieldSaveAnime *anim);
static void FieldSaveanime_DeleteWindow(FieldSaveAnime *anim);
static void FieldSaveanime_ShowWindow(FieldSaveAnime *anim);
static void FieldSaveanime_HideWindow(FieldSaveAnime *anim);
static void FieldSaveanime_DrawFrame(FieldSaveAnime *anim, int frame);
static void FieldSaveanime_AnimTask(TCB *tcb, void *data);

static const u32 SAVE_ANIM_PALETTE_OFFSETS[2] = { 0, 1 };

static const VecFx32 SAVE_ANIM_UP = { 0, FX32_ONE, 0 };

static const SaveAnimStep SAVE_ANIM_STEPS[4] = { { 0, 20 }, { 1, 40 }, { 0, 60 }, { 2, 80 } };

FieldSaveAnime *FieldSaveanime_Create(HeapID heapId, Field *field) {
    FieldSaveAnime *anim = GFL_HeapAllocate(heapId, sizeof(FieldSaveAnime), TRUE, "field_saveanime.c", 143);

    anim->field = field;
    FieldSaveanime_LoadResource(anim, heapId);
    FieldSaveanime_CreateWindow(anim);
    return anim;
}

void FieldSaveanime_Delete(FieldSaveAnime *anim) {
    FieldSaveanime_Stop(anim);
    FieldSaveanime_DeleteWindow(anim);
    FieldSaveanime_DeleteResource(anim);
    GFL_HeapFree(anim);
}

void FieldSaveanime_Start(FieldSaveAnime *anim) {
    GFL_BGSystemClearBG(3);
    anim->timer = 0;
    FieldSaveanime_ShowWindow(anim);
    anim->tcb = GFL_VBlankTCBAdd(FieldSaveanime_AnimTask, anim, 128);
}

void FieldSaveanime_Stop(FieldSaveAnime *anim) {
    if (anim->tcb != NULL) {
        GFL_TCBRemove(anim->tcb);
        anim->tcb = NULL;
        FieldSaveanime_HideWindow(anim);
    }
}

static void FieldSaveanime_LoadResource(FieldSaveAnime *anim, HeapID heapId) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_FIELD_SAVEANIME, heapId);
    u32 gender = getTrainerGender(GetGameDataPlayerInfo(GSYS_GetGameData(Field_GetGameSystem(anim->field))));

    anim->bitmap = GFL_G2DIOLoadBitmap(ARCID_FIELD_SAVEANIME, 0, FALSE, heapId);
    GFL_G2DIOLoadArcNCLR(arc, 1, 0, SAVE_ANIM_PALETTE_OFFSETS[gender] << 5, 0x120, 0x20, heapId);
    GFL_ArcToolFree(arc);
}

static void FieldSaveanime_DeleteResource(FieldSaveAnime *anim) {
    GFL_BitmapFree(anim->bitmap);
    anim->bitmap = NULL;
}

static void FieldSaveanime_CreateWindow(FieldSaveAnime *anim) {
    VecFx32 pos;
    VecFx32 diff;
    VecFx32 flat;
    VecFx32 right;
    VecFx32 vertical;
    VecFx32 camPos;
    VecFx32 target;
    int x;
    int y;
    FieldPlayer *player = Field_GetPlayer(anim->field);
    G3DCamera *camera = FieldCamera_GetG3DCamera(Field_GetCameraSystem(anim->field));

    GFL_G3DCameraFlush(camera);
    GFL_G3DCameraGetLookatTarget(camera, &target);
    GFL_G3DCameraGetLookatPosition(camera, &camPos);
    VEC_Subtract(&target, &camPos, &diff);
    flat = diff;
    flat.y = 0;
    VEC_Normalize(&flat, &flat);
    VEC_CrossProduct(&flat, &SAVE_ANIM_UP, &right);
    VEC_CrossProduct(&diff, &right, &vertical);
    VEC_Normalize(&vertical, &vertical);
    FieldPlayer_GetWPosition(player, &pos);
    pos.x += FX_Mul(vertical.x, -FX32_CONST(28));
    pos.y += FX_Mul(vertical.y, -FX32_CONST(28));
    pos.z += FX_Mul(vertical.z, -FX32_CONST(28));
    NNS_G3dWorldPosToScrPos(&pos, &x, &y);
    x -= 16;
    y -= 24;
    anim->offsetX = x % 8;
    anim->offsetY = y % 8;
    x /= 8;
    y /= 8;
    if (x < 0) {
        x = 0;
    }
    if (y < 0) {
        y = 0;
    }
    if (x > 31) {
        x = 31;
    }
    if (y > 24) {
        y = 24;
    }
    anim->window = BmpWindow_CreateDynamic(3, x, y, 5, 5, 9, 1);
    GFL_BitmapFill(BmpWindow_GetBitmap(anim->window), 0);
    BmpWindow_FlushChar(anim->window);
    FieldSaveanime_DrawFrame(anim, 0);
}

static void FieldSaveanime_DeleteWindow(FieldSaveAnime *anim) {
    BmpWindow_Free(anim->window);
    anim->window = NULL;
}

static void FieldSaveanime_ShowWindow(FieldSaveAnime *anim) {
    BmpWindow_FlushMap(anim->window);
    GFL_BGSystemQueueScriptLoad(3);
    GFL_BGSystemSetBGEnabled(3, TRUE);
}

static void FieldSaveanime_HideWindow(FieldSaveAnime *anim) {
    BmpWindow_ClearScreen(anim->window);
    GFL_BGSystemQueueScriptLoad(3);
    GFL_BGSystemSetBGEnabled(3, FALSE);
}

static void FieldSaveanime_DrawFrame(FieldSaveAnime *anim, int frame) {
    u32 charPosition = BmpWindow_GetCharPosition(anim->window);
    GFLBitmap *bitmap = BmpWindow_GetBitmap(anim->window);

    GFL_BitmapCopyArea(anim->bitmap, bitmap, 0, frame << 5, anim->offsetX, anim->offsetY, 32, 32, 0xffff);
    GFL_BGSystemLoadChar(3, GFL_BitmapGetPixelData(bitmap), GFL_BitmapCalculationPixelDataSize(bitmap), charPosition);
}

static void FieldSaveanime_AnimTask(TCB *tcb, void *data) {
    FieldSaveAnime *anim = data;

    anim->timer++;
    if (SAVE_ANIM_STEPS[anim->frame].duration <= anim->timer) {
        anim->frame++;
        if (anim->frame >= 4) {
            anim->frame = 0;
            anim->timer = 0;
        }
        FieldSaveanime_DrawFrame(anim, SAVE_ANIM_STEPS[anim->frame].nextBitmapFrame);
    }
}
