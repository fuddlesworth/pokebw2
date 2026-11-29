// The ROM names this file br_codein.c.
// The Battle Recorder's code input, where the player types a battle video's number on the lower screen: its work,
// and its parameter. The ROM names this file. The states and the input are in br_codein_pv.c and the graphics in
// br_codein_disp.c, as in overlay 205's code input screen, which this is a copy of. Our names

#include "types.h"
#include "app/battle_recorder/battle_recorder_code_input.h"
#include "app/battle_recorder/battle_recorder_code_input_private.h"
#include "app/battle_recorder/battle_recorder_resource.h"
#include "app/battle_recorder/battle_recorder_util.h"
#include "constants/arc.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_button_manager.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_string_buffer.h"

static void BattleRecorderCodeInput_VBlank(TCB *tcb, void *data);

BattleRecorderCodeInputWork *BattleRecorderCodeInput_Init(const BattleRecorderCodeInputParam *param, HeapID heapId) {
    BattleRecorderCodeInputWork *wk =
        GFL_HeapAllocate(heapId, sizeof(BattleRecorderCodeInputWork), FALSE, "br_codein.c", 56);

    MI_CpuFill8(wk, 0, sizeof(BattleRecorderCodeInputWork));
    wk->param = *param;
    wk->heapId = heapId;
    wk->unit = param->unit;
    wk->font = BattleRecorderResource_GetFont(param->res);
    wk->arc = GFL_ArcSystemCreateFileHandle(ARCID_CODEIN, wk->heapId);
    BattleRecorderCodeInput_InitParam(wk);
    BattleRecorderCodeInput_InitButtons(wk);
    wk->vblankTask = GFL_VBlankTCBAdd(BattleRecorderCodeInput_VBlank, wk, 16);
    return wk;
}

void BattleRecorderCodeInput_Main(BattleRecorderCodeInputWork *wk) {
    BattleRecorderCodeInput_MainPrivate(wk);
}

int BattleRecorderCodeInput_GetResult(const BattleRecorderCodeInputWork *wk) {
    return wk->result;
}

u64 BattleRecorderCodeInput_GetNumber(const BattleRecorderCodeInputWork *wk) {
    return wk->number;
}

void BattleRecorderCodeInput_Exit(BattleRecorderCodeInputWork *wk) {
    GFL_TCBRemove(wk->vblankTask);
    BattleRecorderCodeInputDisplay_Free(wk);
    GFL_ArcToolFree(wk->arc);
    GFL_BMN_Delete(wk->buttons);
    GFL_HeapFree(wk);
}

BattleRecorderCodeInputParam *BattleRecorderCodeInputParam_Create(u32 heapId, u32 length, CellActorUnit *unit,
                                                                  BrRes *res, BrBallEffect *ballEffect,
                                                                  const int *blocks) {
    int i = 0;
    BattleRecorderCodeInputParam *param =
        GFL_HeapAllocate(heapId, sizeof(BattleRecorderCodeInputParam), FALSE, "br_codein.c", 192);

    param->unit = unit;
    param->res = res;
    param->length = length;
    param->stringBuffer = GFL_StringBufCreate(length + 1, heapId);
    param->ballEffect = ballEffect;
    for (; i < BATTLE_RECORDER_CODE_INPUT_BLOCK_COUNT; i++) {
        param->blocks[i] = blocks[i];
    }
    param->blocks[i] = blocks[i - 1];
    return param;
}

// The parameter and its string keep the original's names, which the assertions' texts hold
void BattleRecorderCodeInputParam_Free(BattleRecorderCodeInputParam *codeInput_param) {
    // GFL_ASSERT written out: the game prints the names this code had before, for stringBuffer (strbuf)
    if (!(codeInput_param->stringBuffer != NULL)) {
        GFL_DebugAssertFail("", 0, "codein_param->strbuf != NULL");
    }
    // GFL_ASSERT written out: the game prints the names this code had before, for codeInput_param (codein_param)
    if (!(codeInput_param != NULL)) {
        GFL_DebugAssertFail("", 0, "codein_param != NULL");
    }
    GFL_StringBufFree(codeInput_param->stringBuffer);
    GFL_HeapFree(codeInput_param);
}

static void BattleRecorderCodeInput_VBlank(TCB *tcb, void *data) {
}
