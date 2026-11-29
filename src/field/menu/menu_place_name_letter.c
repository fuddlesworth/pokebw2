// place_name_letter.c: the two animated letters of a place name sign: the zone's icon and name text that slide in
// and out on the field. The name is the ROM's own, from GFL_HeapAllocate's file argument
#include "types.h"
#include "constants/version.h"
#include "field/menu/menu_place_name_letter.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "system/game/game_version.h"
#include "system/ui/ui_bmp_oam.h"
#include "system/ui/ui_print_system.h"
#include "system/zone/zone_data.h"

typedef void (*LetterInitFn)(PlaceNameLetter *letter, void *work, const void *arg);
typedef void (*LetterExitFn)(PlaceNameLetter *letter, void *work);
typedef u32 (*LetterUpdateFn)(PlaceNameLetter *letter, void *work);

typedef struct {
    u32 size;
    LetterInitFn init;
    LetterExitFn exit;
    LetterInitFn set;
    LetterUpdateFn update;
} PlaceNameLetterOps;

// What a part is doing: nothing, sliding in, sliding out, hiding, or taking what it was set up with
enum {
    PLACE_NAME_LETTER_STATE_NONE,
    PLACE_NAME_LETTER_STATE_SLIDE_IN,
    PLACE_NAME_LETTER_STATE_SLIDE_OUT,
    PLACE_NAME_LETTER_STATE_HIDE,
    PLACE_NAME_LETTER_STATE_SET,
    PLACE_NAME_LETTER_STATE_COUNT,
};

// The steps of a slide: start it, move until it ends, and be done
enum {
    PLACE_NAME_LETTER_SLIDE_START,
    PLACE_NAME_LETTER_SLIDE_MOVE,
    PLACE_NAME_LETTER_SLIDE_DONE,
};

// The steps of printing the name: clear the bitmap, print, send it once it is printed, a frame's wait, load the
// zone's icon, and be done
enum {
    PLACE_NAME_TEXT_PRINT_CLEAR,
    PLACE_NAME_TEXT_PRINT_NAME,
    PLACE_NAME_TEXT_PRINT_TRANSFER,
    PLACE_NAME_TEXT_PRINT_WAIT,
    PLACE_NAME_TEXT_PRINT_ICON,
    PLACE_NAME_TEXT_PRINT_DONE,
};

// An animation moves its part along its path, then swings it
enum {
    PLACE_NAME_ANIM_STAGE_MOVE,
    PLACE_NAME_ANIM_STAGE_SWING,
};

struct PlaceNameLetter {
    s32 step;
    u32 bgPriority;
    HeapID heapId;
    CellActorUnit *unit;
    ArcTool *arc;
    CellActor *actor;
    s32 state;
    s32 changed;
    const PlaceNameLetterOps *ops;
    void *work;
    // The frame the slide starts from and the frames it takes
    u16 startFrame;
    u16 frames;
};

typedef struct {
    s32 x;
    s32 y;
} MovePoint;

typedef struct {
    MovePoint start;
    MovePoint end;
} MovePath;

typedef struct {
    MovePath path;
    s16 startFrame;
    s16 frames;
} MoveSpec;

typedef struct {
    s16 x;
    s16 y;
    s32 frame;
    MoveSpec spec;
} Mover;

typedef struct {
    u16 startAngle;
    u16 endAngle;
    s32 startFrame;
    s32 frames;
    s16 baseX;
    s16 baseY;
    s16 ampX;
    s16 ampY;
    s8 direction;
} SwingSpec;

typedef struct {
    s32 sin;
    s32 frame;
    SwingSpec spec;
} Swing;

typedef struct {
    MovePath path;
    u16 startAngle;
    u16 endAngle;
    s16 ampX;
    s16 ampY;
    s16 direction;
    s16 moveStart;
    s16 moveFrames;
    s16 swingStart;
    s16 swingFrames;
    s16 pad;
} AnimSpec;

typedef struct {
    AnimSpec spec;
    Mover mover;
    Swing swing;
    s32 stage;
    s32 done;
} Anim;

typedef struct {
    PlaceNameTextParam text;
    BmpOamActor *oamActor;
    GFLBitmap *bitmap;
    Anim anim;
    u8 pad[0x20];
    Mover mover;
    CellActor *actor;
    u16 chars;
    u16 palette;
    u16 cellAnims;
    u16 iconId;
    CellActorPosition pos;
    PrintQueue *queue;
} PlaceNameTextWork;

typedef struct {
    u32 iconId;
    Anim anim;
    Mover mover;
    CellActor *actor;
    CellActorPosition pos;
} PlaceNameFrameWork;

static const CellActorPosition PLACE_NAME_LETTER_POSITIONS[5] = {
    { 0x10, 8 }, { 0x80, 0x60 }, { 0x1e, 3 }, { 0xe2, 0xbc }, { 0x80, 0x60 }
};

static void PlaceNameText_Init(PlaceNameLetter *letter, void *work, const void *arg);
static void PlaceNameText_Exit(PlaceNameLetter *letter, void *work);
static void PlaceNameText_SetParam(PlaceNameLetter *letter, void *work, const void *arg);
static u32 PlaceNameText_Update(PlaceNameLetter *letter, void *work);
static void PlaceNameFrame_Init(PlaceNameLetter *letter, void *work, const void *arg);
static void PlaceNameFrame_Exit(PlaceNameLetter *letter, void *work);
static void PlaceNameFrame_SetSeason(PlaceNameLetter *letter, void *work, const void *arg);
static u32 PlaceNameFrame_Update(PlaceNameLetter *letter, void *work);
static void PlaceNameLetter_SetState(PlaceNameLetter *letter, s32 state);

static const PlaceNameLetterOps PLACE_NAME_LETTER_OPS[2] = {
    { sizeof(PlaceNameTextWork), PlaceNameText_Init, PlaceNameText_Exit, PlaceNameText_SetParam, PlaceNameText_Update },
    { sizeof(PlaceNameFrameWork), PlaceNameFrame_Init, PlaceNameFrame_Exit, PlaceNameFrame_SetSeason,
      PlaceNameFrame_Update },
};

// How each part slides out, and how it slides in and swings; the code fills in the start and the timing. They are
// copied rather than written as initializers of the locals, which would give each a .rodata section of its own, and
// declared in the order that gives the original's .rodata
static const MoveSpec PLACE_NAME_LETTER_TEXT_MOVE_OUT = { { { 0, 0 }, { 0, -0x40 } }, 0, 0 };
static const MoveSpec PLACE_NAME_LETTER_FRAME_MOVE_OUT = { { { 0, 0 }, { 0, 0x20 } }, 0, 0 };
static const AnimSpec PLACE_NAME_LETTER_TEXT_ANIM_IN = {
    { { 0, -0x20 }, { 0, 0 } }, 0, 0x7fff, 0, -3, 1, 0, 0, 0, 0, 0
};
static const AnimSpec PLACE_NAME_LETTER_FRAME_ANIM_IN = {
    { { 0, 0x20 }, { 0, 0 } }, 0, 0x7fff, 0, 3, 1, 0, 0, 0, 0, 0
};

PlaceNameLetter *PlaceNameLetter_Create(HeapID heapId, u32 type, void *arg, CellActorUnit *unit, ArcTool *arc,
                                        u16 bgPriority, u16 palette, u16 chars, u16 cellAnims) {
    const PlaceNameLetterOps *ops = &PLACE_NAME_LETTER_OPS[type];
    u32 size = ops->size + sizeof(PlaceNameLetter);
    PlaceNameLetter *letter = GFL_HeapAllocate(heapId, size, FALSE, "place_name_letter.c", 406);

    MI_CpuFill8(letter, 0, size);
    letter->heapId = heapId;
    letter->unit = unit;
    letter->bgPriority = bgPriority;
    letter->arc = arc;
    letter->ops = ops;
    letter->work = letter + 1;
    {
        CellActorSetup setup = { 0, 0, 0, 0, 0 };
        letter->actor = CellActor_Create(unit, chars, palette, cellAnims, &setup, 0, heapId);
    }
    CellActor_SetObjMode(letter->actor, 2);
    CellActor_SetVisible(letter->actor, FALSE);
    letter->ops->init(letter, letter->work, arg);
    return letter;
}

void PlaceNameLetter_Delete(PlaceNameLetter *letter) {
    letter->ops->exit(letter, letter->work);
    CellActor_Delete(letter->actor);
    GFL_HeapFree(letter);
}

void PlaceNameLetter_SetParam(PlaceNameLetter *letter, void *arg) {
    letter->ops->set(letter, letter->work, arg);
}

void PlaceNameLetter_Update(PlaceNameLetter *letter) {
    if (letter->changed != 0) {
        letter->changed = letter->ops->update(letter, letter->work);
    }
}

void PlaceNameLetter_SlideIn(PlaceNameLetter *letter, s16 startFrame, u16 frames) {
    letter->startFrame = startFrame;
    letter->frames = frames;
    PlaceNameLetter_SetState(letter, PLACE_NAME_LETTER_STATE_SLIDE_IN);
}

void PlaceNameLetter_SlideOut(PlaceNameLetter *letter, s16 startFrame, u16 frames) {
    letter->startFrame = startFrame;
    letter->frames = frames;
    PlaceNameLetter_SetState(letter, PLACE_NAME_LETTER_STATE_SLIDE_OUT);
}

void PlaceNameLetter_Hide(PlaceNameLetter *letter) {
    PlaceNameLetter_SetState(letter, PLACE_NAME_LETTER_STATE_HIDE);
}

static void PlaceNameLetter_SetState(PlaceNameLetter *letter, s32 state) {
    if (letter->state != state) {
        letter->state = state;
        letter->step = 0;
        letter->changed = TRUE;
    }
}

BOOL PlaceNameLetter_IsFinished(PlaceNameLetter *letter) {
    if (letter->changed == 0) {
        return TRUE;
    }
    return FALSE;
}

static void PlaceNameText_Init(PlaceNameLetter *letter, void *data, const void *arg) {
    PlaceNameTextWork *work = data;
    const PlaceNameTextSetup *setup = arg;
    BmpOamActorSetup oamSetup;

    work->queue = setup->printQueue;
    CellActor_SetSequence(letter->actor, 0);
    work->bitmap = GFL_BitmapCreate(25, 2, 32, letter->heapId);
    oamSetup.bitmap = work->bitmap;
    oamSetup.x = 0;
    oamSetup.y = 0;
    oamSetup.palette = setup->palette;
    oamSetup.paletteOffset = 0;
    oamSetup.priority = 3;
    oamSetup.bgPriority = 1;
    oamSetup.surface = letter->bgPriority;
    oamSetup.vramType = 0;
    work->oamActor = BmpOam_ActorAdd(setup->bmpOam, &oamSetup);
    BmpOam_ActorSetDrawEnable(work->oamActor, FALSE);
    work->palette = CellActorSystem_LoadPlttRange(letter->arc, 26, 0, 96, 0, 1, letter->heapId);
    work->chars = CellActorSystem_LoadChars(letter->arc, 25, 0, 0, letter->heapId);
    work->cellAnims = CellActorSystem_LoadCellAnims(letter->arc, 24, 23, letter->heapId);
    {
        CellActorSetup setup = { 0, 0, 0, 0, 0 };
        work->actor =
            CellActor_Create(letter->unit, work->chars, work->palette, work->cellAnims, &setup, 0, letter->heapId);
    }
    CellActor_SetVisible(work->actor, FALSE);
    CellActor_SetBgPriority(work->actor, 1);
    CellActor_SetPriority(work->actor, 3);
}

static void PlaceNameText_Exit(PlaceNameLetter *letter, void *data) {
    PlaceNameTextWork *work = data;

    if (work->actor != NULL) {
        CellActor_Delete(work->actor);
        work->actor = NULL;
    }
    CellActorSystem_FreePltt(work->palette);
    CellActorSystem_FreeChars(work->chars);
    CellActorSystem_FreeCellAnims(work->cellAnims);
    if (work->oamActor != NULL) {
        BmpOam_ActorDel(work->oamActor);
        work->oamActor = NULL;
    }
    if (work->bitmap != NULL) {
        GFL_BitmapFree(work->bitmap);
        work->bitmap = NULL;
    }
}

static void PlaceNameText_SetParam(PlaceNameLetter *letter, void *data, const void *arg) {
    PlaceNameTextWork *work = data;
    const PlaceNameTextParam *text = arg;

    work->text = *text;
    PlaceNameLetter_SetState(letter, PLACE_NAME_LETTER_STATE_SET);
}

static u32 PlaceNameText_Print(PlaceNameLetter *letter, PlaceNameTextWork *work, s32 *step);
static u32 PlaceNameText_SlideIn(PlaceNameLetter *letter, PlaceNameTextWork *work, s32 *step);
static u32 PlaceNameText_SlideOut(PlaceNameLetter *letter, PlaceNameTextWork *work, s32 *step);
static u32 PlaceNameText_Hide(PlaceNameLetter *letter, PlaceNameTextWork *work, s32 *step);

static u32 PlaceNameText_Update(PlaceNameLetter *letter, void *data) {
    u32 (*handlers[PLACE_NAME_LETTER_STATE_COUNT])(PlaceNameLetter *, PlaceNameTextWork *, s32 *) = {
        NULL, PlaceNameText_SlideIn, PlaceNameText_SlideOut, PlaceNameText_Hide, PlaceNameText_Print,
    };

    return handlers[letter->state](letter, data, &letter->step);
}

static u32 PlaceNameText_Print(PlaceNameLetter *letter, PlaceNameTextWork *work, s32 *step) {
    switch (*step) {
    case PLACE_NAME_TEXT_PRINT_CLEAR:
        work->iconId = GetZoneNameIcon(work->text.zoneId);
        GFL_BitmapFill(work->bitmap, 0);
        (*step)++;
        break;
    case PLACE_NAME_TEXT_PRINT_NAME: {
        u16 color = 0x440;
        if (getGameVersion() == VERSION_WHITE2) {
            color = 0x3c40;
        }
        PrintQueue_PrintColor(work->queue, work->bitmap, 0, 0, work->text.name, work->text.font, color);
        (*step)++;
        break;
    }
    case PLACE_NAME_TEXT_PRINT_TRANSFER:
        if (!PrintQueue_IsBitmapPending(work->queue, work->bitmap)) {
            BmpOam_ActorBmpTrans(work->oamActor);
            (*step)++;
        }
        break;
    case PLACE_NAME_TEXT_PRINT_WAIT:
        (*step)++;
        break;
    case PLACE_NAME_TEXT_PRINT_ICON: {
        NNSG2dCharacterData *character;
        void *file = GFL_G2DIOReadOBJNCGRArc(letter->arc, work->iconId + 2, FALSE, &character, letter->heapId);
        CellActorSystem_ReplaceCharData(work->chars, character);
        GFL_HeapFree(file);
        (*step)++;
        break;
    }
    case PLACE_NAME_TEXT_PRINT_DONE:
        return FALSE;
    }
    return TRUE;
}

static void PlaceNameAnim_Init(Anim *anim, const AnimSpec *spec);
static void PlaceNameAnim_Update(Anim *anim);
static BOOL PlaceNameAnim_IsDone(Anim *anim);
static void PlaceNameAnim_GetPosition(Anim *anim, CellActorPosition *pos);
static void PlaceNameMover_Init(Mover *mover, const MoveSpec *spec);
static void PlaceNameMover_Update(Mover *mover);
static BOOL PlaceNameMover_IsDone(Mover *mover);
static void PlaceNameMover_GetPosition(Mover *mover, CellActorPosition *pos);
static void PlaceNameText_SetPosition(PlaceNameLetter *letter, PlaceNameTextWork *work, const CellActorPosition *pos);
static void PlaceNameFrame_SetPosition(PlaceNameLetter *letter, PlaceNameFrameWork *work, const CellActorPosition *pos);

static u32 PlaceNameText_SlideIn(PlaceNameLetter *letter, PlaceNameTextWork *work, s32 *step) {
    // The slide in as a plain move, on the path of PLACE_NAME_LETTER_TEXT_ANIM_IN's. Nothing reads it, so which
    // function held it is a guess, one that gives the original's .rodata
    static const MoveSpec sMoveIn = { { { 0, -0x20 }, { 0, 0 } }, 0, 0 };

    switch (*step) {
    case PLACE_NAME_LETTER_SLIDE_START: {
        AnimSpec spec = PLACE_NAME_LETTER_TEXT_ANIM_IN;

        spec.moveStart = letter->startFrame;
        spec.moveFrames = (s16)(letter->frames * 0.6f);
        spec.swingStart =
            letter->startFrame >= spec.moveFrames ? letter->startFrame - spec.moveFrames : letter->startFrame;
        spec.swingFrames = (s16)(letter->frames * 0.4f);
        PlaceNameAnim_Init(&work->anim, &spec);
        BmpOam_ActorSetDrawEnable(work->oamActor, TRUE);
        CellActor_SetVisible(letter->actor, TRUE);
        CellActor_SetVisible(work->actor, TRUE);
        (*step)++;
        break;
    }
    case PLACE_NAME_LETTER_SLIDE_MOVE:
        PlaceNameAnim_Update(&work->anim);
        if (PlaceNameAnim_IsDone(&work->anim)) {
            (*step)++;
        }
        break;
    case PLACE_NAME_LETTER_SLIDE_DONE:
        return FALSE;
    }
    PlaceNameAnim_GetPosition(&work->anim, &work->pos);
    PlaceNameText_SetPosition(letter, work, &work->pos);
    return TRUE;
}

static u32 PlaceNameText_SlideOut(PlaceNameLetter *letter, PlaceNameTextWork *work, s32 *step) {
    switch (*step) {
    case PLACE_NAME_LETTER_SLIDE_START: {
        MoveSpec spec = PLACE_NAME_LETTER_TEXT_MOVE_OUT;

        spec.path.start.x = work->pos.x;
        spec.path.start.y = work->pos.y;
        spec.startFrame = letter->startFrame;
        spec.frames = letter->frames;
        PlaceNameMover_Init(&work->mover, &spec);
        (*step)++;
        break;
    }
    case PLACE_NAME_LETTER_SLIDE_MOVE:
        PlaceNameMover_Update(&work->mover);
        if (PlaceNameMover_IsDone(&work->mover)) {
            CellActor_SetVisible(letter->actor, FALSE);
            CellActor_SetVisible(work->actor, FALSE);
            BmpOam_ActorSetDrawEnable(work->oamActor, FALSE);
            (*step)++;
        }
        break;
    case PLACE_NAME_LETTER_SLIDE_DONE:
        return FALSE;
    }
    PlaceNameMover_GetPosition(&work->mover, &work->pos);
    PlaceNameText_SetPosition(letter, work, &work->pos);
    return TRUE;
}

static u32 PlaceNameText_Hide(PlaceNameLetter *letter, PlaceNameTextWork *work, s32 *step) {
    CellActor_SetVisible(letter->actor, FALSE);
    CellActor_SetVisible(work->actor, FALSE);
    BmpOam_ActorSetDrawEnable(work->oamActor, FALSE);
    return FALSE;
}

static void PlaceNameText_SetPosition(PlaceNameLetter *letter, PlaceNameTextWork *work, const CellActorPosition *pos) {
    CellActorPosition letterPosition;
    CellActorPosition oamPosition;
    CellActorPosition actorPosition;
    letterPosition = PLACE_NAME_LETTER_POSITIONS[4];
    oamPosition = PLACE_NAME_LETTER_POSITIONS[2];
    actorPosition = PLACE_NAME_LETTER_POSITIONS[0];
    letterPosition.x += pos->x;
    letterPosition.y += pos->y;
    CellActor_SetSurfacePosition(letter->actor, &letterPosition, letter->bgPriority);
    actorPosition.x += pos->x;
    actorPosition.y += pos->y;
    CellActor_SetSurfacePosition(work->actor, &actorPosition, letter->bgPriority);
    oamPosition.x += pos->x;
    oamPosition.y += pos->y;
    BmpOam_ActorSetPosition(work->oamActor, oamPosition.x, oamPosition.y);
}

static void PlaceNameFrame_Init(PlaceNameLetter *letter, void *data, const void *arg) {
    PlaceNameFrameWork *work = data;
    const PlaceNameFrameSetup *frame = arg;

    CellActor_SetSequence(letter->actor, 1);
    {
        CellActorSetup setup = { 0, 0, 0, 0, 0 };
        work->actor =
            CellActor_Create(letter->unit, frame->chars, frame->palette, frame->cellAnims, &setup, 0, letter->heapId);
    }
    CellActor_SetVisible(work->actor, FALSE);
    CellActor_SetBgPriority(work->actor, 1);
    CellActor_SetPriority(work->actor, 3);
}

static void PlaceNameFrame_Exit(PlaceNameLetter *letter, void *data) {
    PlaceNameFrameWork *work = data;

    if (work->actor != NULL) {
        CellActor_Delete(work->actor);
        work->actor = NULL;
    }
}

static void PlaceNameFrame_SetSeason(PlaceNameLetter *letter, void *data, const void *arg) {
    PlaceNameFrameWork *work = data;
    const u32 *season = arg;

    work->iconId = *season;
    PlaceNameLetter_SetState(letter, PLACE_NAME_LETTER_STATE_SET);
}

static u32 PlaceNameFrame_SetIcon(PlaceNameLetter *letter, PlaceNameFrameWork *work, s32 *step);
static u32 PlaceNameFrame_SlideIn(PlaceNameLetter *letter, PlaceNameFrameWork *work, s32 *step);
static u32 PlaceNameFrame_SlideOut(PlaceNameLetter *letter, PlaceNameFrameWork *work, s32 *step);
static u32 PlaceNameFrame_Hide(PlaceNameLetter *letter, PlaceNameFrameWork *work, s32 *step);

static u32 PlaceNameFrame_Update(PlaceNameLetter *letter, void *data) {
    u32 (*handlers[PLACE_NAME_LETTER_STATE_COUNT])(PlaceNameLetter *, PlaceNameFrameWork *, s32 *) = {
        NULL, PlaceNameFrame_SlideIn, PlaceNameFrame_SlideOut, PlaceNameFrame_Hide, PlaceNameFrame_SetIcon,
    };

    return handlers[letter->state](letter, data, &letter->step);
}

static u32 PlaceNameFrame_SetIcon(PlaceNameLetter *letter, PlaceNameFrameWork *work, s32 *step) {
    CellActor_SetSequence(work->actor, (u16)(work->iconId + 2));
    return FALSE;
}

static u32 PlaceNameFrame_SlideIn(PlaceNameLetter *letter, PlaceNameFrameWork *work, s32 *step) {
    // The slide in as a plain move, on the path of PLACE_NAME_LETTER_FRAME_ANIM_IN's. Nothing reads it either
    static const MoveSpec sMoveIn = { { { 0, 0x20 }, { 0, 0 } }, 0, 0 };

    switch (*step) {
    case PLACE_NAME_LETTER_SLIDE_START: {
        AnimSpec spec = PLACE_NAME_LETTER_FRAME_ANIM_IN;

        spec.moveStart = letter->startFrame;
        spec.moveFrames = (s16)(letter->frames * 0.6f);
        spec.swingStart =
            letter->startFrame >= spec.moveFrames ? letter->startFrame - spec.moveFrames : letter->startFrame;
        spec.swingFrames = (s16)(letter->frames * 0.4f);
        PlaceNameAnim_Init(&work->anim, &spec);
        CellActor_SetVisible(letter->actor, TRUE);
        CellActor_SetVisible(work->actor, TRUE);
        (*step)++;
        break;
    }
    case PLACE_NAME_LETTER_SLIDE_MOVE:
        PlaceNameAnim_Update(&work->anim);
        if (PlaceNameAnim_IsDone(&work->anim)) {
            (*step)++;
        }
        break;
    case PLACE_NAME_LETTER_SLIDE_DONE:
        return FALSE;
    }
    PlaceNameAnim_GetPosition(&work->anim, &work->pos);
    PlaceNameFrame_SetPosition(letter, work, &work->pos);
    return TRUE;
}

static u32 PlaceNameFrame_SlideOut(PlaceNameLetter *letter, PlaceNameFrameWork *work, s32 *step) {
    switch (*step) {
    case PLACE_NAME_LETTER_SLIDE_START: {
        MoveSpec spec = PLACE_NAME_LETTER_FRAME_MOVE_OUT;

        spec.path.start.x = work->pos.x;
        spec.path.start.y = work->pos.y;
        spec.startFrame = letter->startFrame;
        spec.frames = letter->frames;
        PlaceNameMover_Init(&work->mover, &spec);
        (*step)++;
        break;
    }
    case PLACE_NAME_LETTER_SLIDE_MOVE:
        PlaceNameMover_Update(&work->mover);
        if (PlaceNameMover_IsDone(&work->mover)) {
            CellActor_SetVisible(letter->actor, FALSE);
            CellActor_SetVisible(work->actor, FALSE);
            (*step)++;
        }
        break;
    case PLACE_NAME_LETTER_SLIDE_DONE:
        return FALSE;
    }
    PlaceNameMover_GetPosition(&work->mover, &work->pos);
    PlaceNameFrame_SetPosition(letter, work, &work->pos);
    return TRUE;
}

static u32 PlaceNameFrame_Hide(PlaceNameLetter *letter, PlaceNameFrameWork *work, s32 *step) {
    CellActor_SetVisible(letter->actor, FALSE);
    CellActor_SetVisible(work->actor, FALSE);
    return FALSE;
}

static void PlaceNameFrame_SetPosition(PlaceNameLetter *letter, PlaceNameFrameWork *work,
                                       const CellActorPosition *pos) {
    CellActorPosition letterPosition;
    CellActorPosition actorPosition;

    letterPosition = PLACE_NAME_LETTER_POSITIONS[1];
    actorPosition = PLACE_NAME_LETTER_POSITIONS[3];
    letterPosition.x += pos->x;
    letterPosition.y += pos->y;
    CellActor_SetSurfacePosition(letter->actor, &letterPosition, letter->bgPriority);
    actorPosition.x += pos->x;
    actorPosition.y += pos->y;
    CellActor_SetSurfacePosition(work->actor, &actorPosition, letter->bgPriority);
}

static void PlaceNameMover_Init(Mover *mover, const MoveSpec *spec) {
    MI_CpuFill8(mover, 0, sizeof(Mover));
    mover->frame = spec->startFrame;
    mover->x = spec->path.start.x;
    mover->y = spec->path.start.y;
    mover->spec = *spec;
}

static void PlaceNameMover_Update(Mover *mover) {
    s32 frame = mover->frame++;

    if (frame < mover->spec.frames) {
        s32 x0 = mover->spec.path.start.x;
        s32 y0;

        mover->x = x0 + (mover->spec.path.end.x - x0) * mover->frame / mover->spec.frames;
        y0 = mover->spec.path.start.y;
        mover->y = y0 + (mover->spec.path.end.y - y0) * mover->frame / mover->spec.frames;
        return;
    }
    mover->x = mover->spec.path.end.x;
    mover->y = mover->spec.path.end.y;
}

static BOOL PlaceNameMover_IsDone(Mover *mover) {
    if (mover->frame > mover->spec.frames) {
        return TRUE;
    }
    return FALSE;
}

static void PlaceNameMover_GetPosition(Mover *mover, CellActorPosition *pos) {
    pos->x = mover->x;
    pos->y = mover->y;
}

static void PlaceNameSwing_Init(Swing *swing, const SwingSpec *spec) {
    MI_CpuFill8(swing, 0, sizeof(Swing));
    // BUG: The frame and the sine are read from the swing's spec before the spec is copied in, so every swing starts
    // at frame 0 rather than its start frame
#ifdef BUGFIX
    swing->frame = spec->startFrame;
    swing->sin = FX_SinIdx(spec->startAngle);
#else
    swing->frame = swing->spec.startFrame;
    swing->sin = FX_SinIdx(swing->spec.startAngle);
#endif
    swing->spec = *spec;
}

static void PlaceNameSwing_Update(Swing *swing) {
    s32 frame = swing->frame++;

    if (frame < swing->spec.frames) {
        if (swing->spec.direction > 0) {
            swing->sin = FX_SinIdx(swing->spec.startAngle +
                                   (swing->spec.endAngle - swing->spec.startAngle) * swing->frame / swing->spec.frames);
        } else {
            swing->sin = FX_SinIdx(swing->spec.startAngle - (0xffff - swing->spec.endAngle + swing->spec.startAngle) *
                                                                swing->frame / swing->spec.frames);
        }
        return;
    }
    swing->sin = FX_SinIdx(swing->spec.endAngle);
}

static BOOL PlaceNameSwing_IsDone(Swing *swing) {
    if (swing->frame > swing->spec.frames) {
        return TRUE;
    }
    return FALSE;
}

static void PlaceNameSwing_GetPosition(const Swing *swing, CellActorPosition *pos) {
    pos->x = swing->spec.baseX + (swing->spec.ampX * swing->sin >> 12);
    pos->y = swing->spec.baseY + (swing->spec.ampY * swing->sin >> 12);
}

static void PlaceNameAnim_Init(Anim *anim, const AnimSpec *spec) {
    MoveSpec move;

    MI_CpuFill8(anim, 0, sizeof(Anim));
    anim->done = 0;
    anim->spec = *spec;
    MI_CpuFill8(&move, 0, sizeof(MoveSpec));
    move.path.start = anim->spec.path.start;
    move.path.end = anim->spec.path.end;
    move.startFrame = anim->spec.moveStart;
    move.frames = anim->spec.moveFrames;
    PlaceNameMover_Init(&anim->mover, &move);
}

static void PlaceNameAnim_Update(Anim *anim) {
    switch (anim->stage) {
    case PLACE_NAME_ANIM_STAGE_MOVE:
        PlaceNameMover_Update(&anim->mover);
        if (PlaceNameMover_IsDone(&anim->mover)) {
            SwingSpec swing;

            MI_CpuFill8(&swing, 0, sizeof(SwingSpec));
            swing.startAngle = anim->spec.startAngle;
            swing.endAngle = anim->spec.endAngle;
            swing.startFrame = anim->spec.swingStart;
            swing.frames = anim->spec.swingFrames;
            swing.baseX = anim->spec.path.end.x;
            swing.baseY = anim->spec.path.end.y;
            swing.ampX = anim->spec.ampX;
            swing.ampY = anim->spec.ampY;
            swing.direction = anim->spec.direction;
            PlaceNameSwing_Init(&anim->swing, &swing);
            anim->stage++;
        }
        break;
    case PLACE_NAME_ANIM_STAGE_SWING:
        PlaceNameSwing_Update(&anim->swing);
        if (PlaceNameSwing_IsDone(&anim->swing)) {
            anim->stage++;
        }
        break;
    default:
        anim->done = 1;
        break;
    }
}

static BOOL PlaceNameAnim_IsDone(Anim *anim) {
    return anim->done;
}

static void PlaceNameAnim_GetPosition(Anim *anim, CellActorPosition *pos) {
    switch (anim->stage) {
    case PLACE_NAME_ANIM_STAGE_MOVE:
        PlaceNameMover_GetPosition(&anim->mover, pos);
        break;
    case PLACE_NAME_ANIM_STAGE_SWING:
    default:
        PlaceNameSwing_GetPosition(&anim->swing, pos);
        break;
    }
}
