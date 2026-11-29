// The ROM names this file save_control_intr.c.
#include "types.h"
#include "demo/title/title_background_save.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_ui.h"
#include "gfl/save/save_backup_system.h"
#include "system/save_data/save_data_save_control.h"

// Saving a new game in the background. A soft reset cancels it, and it does nothing if save data is already present

enum {
    STATE_IDLE,
    STATE_SAVING,
    STATE_PAUSED,
    STATE_DONE,
};

struct SaveControlInterrupt {
    SaveControl *save;
    u8 state;
    // The state to go back to after a pause
    u8 resumeState;
    u8 pauseRequested;
    u8 disabled;
    // The save control's flags, cleared while saving and put back afterwards
    u32 giftsLoaded;
    u32 giftsBroken;
    u32 keysLoaded;
    u32 keysBroken;
};

static void SaveControlInterrupt_OnSoftReset(void *work);

SaveControlInterrupt *SaveControlInterrupt_Create(HeapID heapId, SaveControl *save) {
    SaveControlInterrupt *interrupt =
        GFL_HeapAllocate(heapId, sizeof(SaveControlInterrupt), TRUE, "save_control_intr.c", 71);

    interrupt->save = save;
    if (SaveControl_IsDataAlreadyPresent(save) == TRUE) {
        interrupt->disabled = TRUE;
    } else {
        GCTX_HIDSetSoftResetCallback(SaveControlInterrupt_OnSoftReset, interrupt);
    }
    return interrupt;
}

void SaveControlInterrupt_Free(SaveControlInterrupt *interrupt) {
    GCTX_HIDSetSoftResetCallback(NULL, NULL);
    GFL_HeapFree(interrupt);
}

void SaveControlInterrupt_Start(SaveControlInterrupt *interrupt) {
    if (interrupt->disabled == TRUE) {
        return;
    }
    SaveControl_StartSave(interrupt->save);
    if (interrupt->disabled == FALSE) {
        TrainerDataSave_SetIntroSave(interrupt->save);
        interrupt->giftsLoaded = SaveControl_GetGiftsLoaded(interrupt->save);
        interrupt->giftsBroken = SaveControl_GetGiftsBroken(interrupt->save);
        interrupt->keysLoaded = SaveControl_GetKeysLoaded(interrupt->save);
        interrupt->keysBroken = SaveControl_GetKeysBroken(interrupt->save);
        SaveControl_SetGiftsLoaded(interrupt->save, FALSE);
        SaveControl_SetGiftsBroken(interrupt->save, FALSE);
        SaveControl_SetKeysLoaded(interrupt->save, FALSE);
        SaveControl_SetKeysBroken(interrupt->save, FALSE);
    }
    interrupt->state = STATE_SAVING;
}

u32 SaveControlInterrupt_Update(SaveControlInterrupt *interrupt) {
    u32 result;

    if (interrupt->disabled == TRUE) {
        return SAVE_RESULT_OK;
    }
    switch (interrupt->state) {
    case STATE_SAVING:
        if (interrupt->pauseRequested == TRUE && getLockIDStatus_inline_stub() == FALSE) {
            interrupt->resumeState = interrupt->state;
            interrupt->state = STATE_PAUSED;
            return SAVE_RESULT_CONTINUE;
        }
        result = SaveControl_ContinueSave(interrupt->save);
        if (result - SAVE_RESULT_OK <= 1) {
            interrupt->state = STATE_DONE;
            SaveControl_SetGiftsLoaded(interrupt->save, interrupt->giftsLoaded);
            SaveControl_SetGiftsBroken(interrupt->save, interrupt->giftsBroken);
            SaveControl_SetKeysLoaded(interrupt->save, interrupt->keysLoaded);
            SaveControl_SetKeysBroken(interrupt->save, interrupt->keysBroken);
        }
        return result;
    case STATE_PAUSED:
        if (interrupt->pauseRequested == FALSE) {
            interrupt->state = interrupt->resumeState;
        }
        return SAVE_RESULT_CONTINUE;
    case STATE_DONE:
        return SAVE_RESULT_OK;
    }
    return SAVE_RESULT_CONTINUE;
}

void SaveControlInterrupt_Pause(SaveControlInterrupt *interrupt) {
    if (interrupt->state != STATE_DONE) {
        interrupt->pauseRequested = TRUE;
    }
}

void SaveControlInterrupt_Resume(SaveControlInterrupt *interrupt) {
    if (interrupt->state != STATE_DONE) {
        interrupt->pauseRequested = FALSE;
    }
}

BOOL SaveControlInterrupt_IsPausedOrDone(SaveControlInterrupt *interrupt) {
    if (interrupt->disabled == TRUE || interrupt->state == STATE_DONE) {
        return TRUE;
    }
    if (interrupt->state == STATE_PAUSED) {
        return TRUE;
    }
    return FALSE;
}

void SaveControlInterrupt_Nop(SaveControlInterrupt *interrupt) {
}

BOOL SaveControlInterrupt_IsDone(SaveControlInterrupt *interrupt) {
    if (interrupt->disabled == TRUE) {
        return TRUE;
    }
    if (interrupt->state == STATE_DONE) {
        return TRUE;
    }
    return FALSE;
}

static void SaveControlInterrupt_OnSoftReset(void *work) {
    SaveControlInterrupt *interrupt = work;

    if (interrupt->disabled == FALSE && interrupt->state != STATE_DONE) {
        SaveControl_CancelSave(interrupt->save);
        interrupt->disabled = TRUE;
    }
}
