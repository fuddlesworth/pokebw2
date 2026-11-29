#include "communication/xtransceiver/comm/comm_game_target.h"
#include "types.h"
#include "communication/xtransceiver/comm/comm_game.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/task/task_tcb.h"
#include "nitro/fx.h"
#include "nnsys/g3d.h"

// The faces that float up in the target game. No string names this file; ctvt_game_target.c is a guess, from the
// order of ctvt_game.c's data, which ends before this file's bounds table

static BOOL XtransceiverCommGameTarget_UpdateHit(XtransceiverCommGameTarget *target);
static BOOL XtransceiverCommGameTarget_Fade(XtransceiverCommGameTarget *target);

// Where a target of each depth leaves the screen
static const struct {
    fx32 maxY;
    fx32 minX;
    fx32 maxX;
} sTargetBounds[] = {
    { FX32_CONST(270), FX32_CONST(-254), FX32_CONST(254) },
    { FX32_CONST(260), FX32_CONST(-233), FX32_CONST(233) },
    { FX32_CONST(250), FX32_CONST(-200), FX32_CONST(200) },
};

void XtransceiverCommGameTarget_Init(XtransceiverCommGameTarget *target) {
    target->srt.scale.x = FX32_ONE;
    target->srt.scale.y = FX32_ONE;
    target->srt.scale.z = FX32_ONE;
    MTX_Identity33_(&target->srt.rotation);
    target->srt.translation.x = 0;
    target->srt.translation.y = 0;
    target->srt.translation.z = 0;
    target->depth = 2;
    target->alpha = 31;
    target->fadeFrames = 0;
    target->velocity.x = 0;
    target->velocity.y = 0;
    target->velocity.z = 0;
    target->active = FALSE;
    target->scene = 0;
    target->actor = 0;
    target->hitFrame = 0;
    target->hitAnimating = FALSE;
    target->grow = 0;
    target->hitKind = XTRANSCEIVER_COMM_TARGET_HIT_OWN;
    target->hitPending = FALSE;
    target->tcb = NULL;
}

void XtransceiverCommGameTarget_Delete(XtransceiverCommGameTarget *target) {
    if (target->tcb != NULL) {
        GFL_TCBRemove(target->tcb);
        target->tcb = NULL;
    }
    XtransceiverCommGameTarget_Init(target);
}

void XtransceiverCommGameTarget_Update(XtransceiverCommGameTarget *target) {
    u16 frame = XtransceiverCommGame_GetFrame(target->game);
    int elapsed = frame - target->frame;
    u8 i;

    if (elapsed <= 0) {
        return;
    }
    target->frame = frame;
    for (i = 0; i < elapsed; i++) {
        if (target->actor != 0) {
            if (target->alpha == 31) {
                if (XtransceiverCommGameTarget_UpdateHit(target) == TRUE) {
                    target->alpha--;
                }
            } else if (XtransceiverCommGameTarget_Fade(target) == TRUE) {
                XtransceiverCommGameTarget_Delete(target);
                return;
            }
        } else {
            VEC_Add(&target->srt.translation, &target->velocity, &target->srt.translation);
        }
    }
    if (target->srt.translation.y > sTargetBounds[target->depth - 1].maxY ||
        target->srt.translation.x > sTargetBounds[target->depth - 1].maxX ||
        target->srt.translation.x < sTargetBounds[target->depth - 1].minX) {
        XtransceiverCommGameTarget_Delete(target);
    }
}

void XtransceiverCommGameTarget_Draw(XtransceiverCommGameTarget *target) {
    G3DActor *actor;
    fx32 count;
    u16 first;
    u16 index;

    if (target->active == TRUE) {
        if (target->actor != 0 && target->hitAnimating == TRUE) {
            index = GFL_G3DManagerGetSceneFirstActorIdx(target->g3d, 4);
            index += target->hitKind;
            actor = GFL_G3DManagerGetActor(target->g3d, index);
            GFL_G3DActorSetAnimFrame(actor, 0, &target->hitFrame);
            GFL_G3DActorSetAnimFrame(actor, 1, &target->hitFrame);
            target->hitFrame += FX32_ONE;
            GFL_G3DActorGetAnimFrameCount(actor, 0, &count);
            if (target->hitFrame >= count) {
                target->hitAnimating = FALSE;
            }
            GFL_G3DSystemDrawObj(actor, &target->srt);
        }
        first = GFL_G3DManagerGetSceneFirstActorIdx(target->g3d, target->scene);
        actor = GFL_G3DManagerGetActor(target->g3d, first + target->actor);
        NNS_G3dMdlSetMdlAlphaAll(GFL_G3DMdlGetEngineModel(GFL_G3DActorGetMdl(actor))->resMdl, target->alpha);
        GFL_G3DSystemDrawObj(actor, &target->srt);
    }
}

static BOOL XtransceiverCommGameTarget_UpdateHit(XtransceiverCommGameTarget *target) {
    VecFx32 grow;
    u16 first;

    switch (target->hitKind) {
    case XTRANSCEIVER_COMM_TARGET_HIT_OWN:
    case XTRANSCEIVER_COMM_TARGET_HIT_OWN_HURRY:
        first = GFL_G3DManagerGetSceneFirstActorIdx(target->g3d, target->scene);
        if (!GFL_G3DActorStepAnimFrameLoop(GFL_G3DManagerGetActor(target->g3d, first + target->actor), 2, FX32_ONE)) {
            return TRUE;
        }
        break;
    case XTRANSCEIVER_COMM_TARGET_HIT_OTHER:
    case XTRANSCEIVER_COMM_TARGET_HIT_OTHER_HURRY:
        if (target->grow < 0x310) {
            target->grow += 0x4a;
            if (target->grow > 0x310) {
                target->grow = 0x310;
            }
            grow.x = 0x4a;
            grow.y = 0x4a;
            grow.z = 0x4a;
            VEC_Add(&target->srt.scale, &grow, &target->srt.scale);
        }
        if (target->grow == 0x310) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static BOOL XtransceiverCommGameTarget_Fade(XtransceiverCommGameTarget *target) {
    target->alpha -= 3;
    if (target->alpha <= 0) {
        target->alpha = 0;
        if (target->hitKind <= XTRANSCEIVER_COMM_TARGET_HIT_OWN_HURRY) {
            return TRUE;
        }
        if (target->active == TRUE) {
            target->active = FALSE;
            target->fadeFrames = 10;
        } else {
            target->fadeFrames--;
            if (target->fadeFrames <= 0) {
                XtransceiverCommGameTarget_Delete(target);
                return TRUE;
            }
        }
    }
    return FALSE;
}
