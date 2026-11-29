#include "types.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "demo/intro/intro.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/text/text_message_data.h"
#include "nitro/gx.h"
#include "system/ui/ui_gf_font.h"

// The intro's process. ov294 has no file name for this file, which is named after the others (intro_cmd.c and so on)

typedef struct {
    HeapID heapId;
    IntroParam *param;
    IntroGraphic *graphic;
    Font *font;
    MessageData *messageData;
    IntroCommand *cmd;
    IntroMultiCellSprite *multiCellSprite;
    IntroG3d *g3d;
    IntroParticle *particle;
} IntroWork;

BOOL IntroProc_Init(GameProc *proc, u32 *state, void *param, void *work);
BOOL IntroProc_Main(GameProc *proc, u32 *state, void *param, void *work);
BOOL IntroProc_Exit(GameProc *proc, u32 *state, void *param, void *work);

const u32 INTRO_SOUNDS[] = {
    SEQ_SE_NAGERU, SEQ_SE_BOWA2, SEQ_SE_OPEN2, SEQ_SE_KON, SEQ_SE_TOUJOU_INTRO, SEQ_BGM_STARTING, SEQ_BGM_STARTING2,
};

const GameProcFunctions INTRO_PROC_FUNCTIONS = { IntroProc_Init, IntroProc_Main, IntroProc_Exit };

const u32 INTRO_SOUND_COUNT = NELEMS(INTRO_SOUNDS);

BOOL IntroProc_Init(GameProc *proc, u32 *state, void *param, void *data) {
    IntroWork *work;

    GFL_OvlLoad(OVERLAY_ID(139));
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_INTRO, 0x100000);
    work = GFL_ProcInitSubsystem(proc, sizeof(IntroWork), HEAPID_INTRO);
    MI_CpuFill8(work, 0, sizeof(IntroWork));
    work->heapId = HEAPID_INTRO;
    work->param = param;
    work->graphic = IntroGraphic_Create(GX_DISP_SELECT_MAIN_SUB, work->param->mode, work->heapId);
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, 0, work->heapId);
    work->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_MIC_TEST, work->heapId);
    work->multiCellSprite = IntroMultiCellSprite_Create(work->heapId, work->param->mode);
    work->g3d = IntroG3d_Create(work->graphic, work->param->mode, work->heapId);
    work->particle = IntroParticle_Create(work->graphic, work->heapId);
    work->cmd =
        IntroCommand_Create(work->g3d, work->particle, work->multiCellSprite, work->param, work->graphic, work->heapId);
    return TRUE;
}

BOOL IntroProc_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    IntroWork *work = data;
    HeapID heapId;

    IntroParticle_Free(work->particle);
    IntroMultiCellSprite_Free(work->multiCellSprite);
    IntroG3d_Free(work->g3d);
    GFL_MessageDataFree(work->messageData);
    GFL_FontFree(work->font);
    IntroCommand_Free(work->cmd);
    IntroGraphic_Free(work->graphic);
    heapId = work->heapId;
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(heapId);
    GFL_OvlUnload(OVERLAY_ID(139));
    return TRUE;
}

BOOL IntroProc_Main(GameProc *proc, u32 *state, void *param, void *data) {
    IntroWork *work = data;

    if (!IntroCommand_Update(work->cmd)) {
        return TRUE;
    }
    IntroGraphic_Update(work->graphic);
    IntroGraphic_Begin3D(work->graphic);
    IntroMultiCellSprite_Update(work->multiCellSprite);
    IntroMultiCellSprite_Draw(work->multiCellSprite);
    IntroParticle_Update(work->particle);
    IntroG3d_Draw(work->g3d);
    IntroGraphic_End3D(work->graphic);
    return FALSE;
}
