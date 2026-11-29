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

static void FieldSaveanime_LoadResource(FieldSaveAnime *anime, HeapID heapId);
static void FieldSaveanime_DeleteResource(FieldSaveAnime *anime);
static void FieldSaveanime_CreateWindow(FieldSaveAnime *anime);
static void FieldSaveanime_DeleteWindow(FieldSaveAnime *anime);
static void FieldSaveanime_ShowWindow(FieldSaveAnime *anime);
static void FieldSaveanime_HideWindow(FieldSaveAnime *anime);
static void FieldSaveanime_DrawFrame(FieldSaveAnime *anime, int frame);
static void FieldSaveanime_AnimTask(TCB *tcb, void *data);

static const u32 SAVE_ANIM_PALETTE_OFFSETS[2] = { 0, 1 };

static const VecFx32 SAVE_ANIM_UP = { 0, FX32_ONE, 0 };

static const SaveAnimStep SAVE_ANIM_STEPS[4] = { { 0, 20 }, { 1, 40 }, { 0, 60 }, { 2, 80 } };

FieldSaveAnime *FieldSaveanime_Create(HeapID heapId, Field *field) {
    FieldSaveAnime *anime = GFL_HeapAllocate(heapId, sizeof(FieldSaveAnime), TRUE, "field_saveanime.c", 143);

    anime->field = field;
    FieldSaveanime_LoadResource(anime, heapId);
    FieldSaveanime_CreateWindow(anime);
    return anime;
}

void FieldSaveanime_Delete(FieldSaveAnime *anime) {
    FieldSaveanime_Stop(anime);
    FieldSaveanime_DeleteWindow(anime);
    FieldSaveanime_DeleteResource(anime);
    GFL_HeapFree(anime);
}

void FieldSaveanime_Start(FieldSaveAnime *anime) {
    GFL_BGSystemClearBG(3);
    anime->timer = 0;
    FieldSaveanime_ShowWindow(anime);
    anime->tcb = GFL_VBlankTCBAdd(FieldSaveanime_AnimTask, anime, 128);
}

void FieldSaveanime_Stop(FieldSaveAnime *anime) {
    if (anime->tcb != NULL) {
        GFL_TCBRemove(anime->tcb);
        anime->tcb = NULL;
        FieldSaveanime_HideWindow(anime);
    }
}

static void FieldSaveanime_LoadResource(FieldSaveAnime *anime, HeapID heapId) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_FIELD_SAVEANIME, heapId);
    u32 gender = getTrainerGender(GetGameDataPlayerInfo(GSYS_GetGameData(Field_GetGameSystem(anime->field))));

    anime->bitmap = GFL_G2DIOLoadBitmap(ARCID_FIELD_SAVEANIME, 0, FALSE, heapId);
    GFL_G2DIOLoadArcNCLR(arc, 1, 0, SAVE_ANIM_PALETTE_OFFSETS[gender] << 5, 0x120, 0x20, heapId);
    GFL_ArcToolFree(arc);
}

static void FieldSaveanime_DeleteResource(FieldSaveAnime *anime) {
    GFL_BitmapFree(anime->bitmap);
    anime->bitmap = NULL;
}

static void FieldSaveanime_CreateWindow(FieldSaveAnime *anime) {
    VecFx32 pos;
    VecFx32 diff;
    VecFx32 flat;
    VecFx32 right;
    VecFx32 vertical;
    VecFx32 camPos;
    VecFx32 target;
    int x;
    int y;
    FieldPlayer *player = Field_GetPlayer(anime->field);
    G3DCamera *camera = FieldCamera_GetG3DCamera(Field_GetCameraSystem(anime->field));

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
    anime->offsetX = x % 8;
    anime->offsetY = y % 8;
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
    anime->window = BmpWindow_CreateDynamic(3, x, y, 5, 5, 9, 1);
    GFL_BitmapFill(BmpWindow_GetBitmap(anime->window), 0);
    BmpWindow_FlushChar(anime->window);
    FieldSaveanime_DrawFrame(anime, 0);
}

static void FieldSaveanime_DeleteWindow(FieldSaveAnime *anime) {
    BmpWindow_Free(anime->window);
    anime->window = NULL;
}

static void FieldSaveanime_ShowWindow(FieldSaveAnime *anime) {
    BmpWindow_FlushMap(anime->window);
    GFL_BGSystemQueueScriptLoad(3);
    GFL_BGSystemSetBGEnabled(3, TRUE);
}

static void FieldSaveanime_HideWindow(FieldSaveAnime *anime) {
    BmpWindow_ClearScreen(anime->window);
    GFL_BGSystemQueueScriptLoad(3);
    GFL_BGSystemSetBGEnabled(3, FALSE);
}

static void FieldSaveanime_DrawFrame(FieldSaveAnime *anime, int frame) {
    u32 charPosition = BmpWindow_GetCharPosition(anime->window);
    GFLBitmap *bitmap = BmpWindow_GetBitmap(anime->window);

    GFL_BitmapCopyArea(anime->bitmap, bitmap, 0, frame << 5, anime->offsetX, anime->offsetY, 32, 32, 0xffff);
    GFL_BGSystemLoadChar(3, GFL_BitmapGetPixelData(bitmap), GFL_BitmapCalculationPixelDataSize(bitmap), charPosition);
}

static void FieldSaveanime_AnimTask(TCB *tcb, void *data) {
    FieldSaveAnime *anime = data;

    anime->timer++;
    if (SAVE_ANIM_STEPS[anime->frame].duration <= anime->timer) {
        anime->frame++;
        if (anime->frame >= 4) {
            anime->frame = 0;
            anime->timer = 0;
        }
        FieldSaveanime_DrawFrame(anime, SAVE_ANIM_STEPS[anime->frame].nextBitmapFrame);
    }
}
