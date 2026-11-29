// The ROM names this file main.c.
#include "types.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_system.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nitro/mi.h"
#include "nitro/os.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_species_names.h"
#include "system/game/game_boot_proc.h"
#include "system/game/game_config.h"
#include "system/game/game_gfl_use.h"
#include "system/game/game_machine_use.h"
#include "system/game/game_main.h"
#include "system/join_avenue/join_avenue_data.h"
#include "system/net/net_game_beacon.h"
#include "system/net/net_wireless_scan_dwc.h"
#include "system/save_data/save_data_high_link.h"
#include "system/save_data/save_data_save_control.h"
#include "system/save_data/save_data_trainer_data.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_brightness.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_wipe.h"

// The game's main file: the main loop, the game's setup and its per-frame updates. The file name is a guess, as the
// ROM does not embed it. Names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0), except those of the
// statics

static BOOL IsMainMemoryPriorityFree(void);
static void GFLAppIRQHBlank(void);
static void GFLAppIRQVBlank(void);
static void GameUpdateVBlank(void);
static void GameInit(void);
static void GameUpdate(void);
static void setMonoSound(const Config *config);

// Not static: it is the first object of .bss, and the boot code's parameter block (0x02004fb8), which is not
// decompiled, points at the start of .bss through this symbol
BOOL g_MainMemoryPriorityBlocked;

void main(void) {
    SystemInit();
    GFLAppInit();
    OS_SetIrqFunction(OS_IE_H_BLANK, GFLAppIRQHBlank);
    OS_SetIrqFunction(OS_IE_V_BLANK, GFLAppIRQVBlank);
    OS_EnableIrqMask(OS_IE_V_BLANK | OS_IE_H_BLANK);
    (void)OS_EnableIrq();
    GX_HBlankIntr(TRUE);
    GX_VBlankIntr(TRUE);
    OS_EnableInterrupts();
    GameInit();

    while (TRUE) {
        BOOL priority;

        Machine_ProcessExitRequest();
        GFLAppUpdate();
        GameUpdate();
        GflUse_NoOpFrameHook();
        GFL_G3DSystemCheckSwapBuffers();

        // The ARM9 has the main memory first while it waits for the VBlank, and the sound thread waits with it
        priority = IsMainMemoryPriorityFree();
        if (priority) {
            MI_SetMainMemoryPriority(MI_PROCESSOR_ARM9);
        }
        if (!OS_IsThreadTerminated(&g_GFLSoundThread)) {
            OS_SleepThreadDirect(&g_GFLSoundThread, NULL);
        }
        OS_WaitIrq(TRUE, OS_IE_V_BLANK);
        GameUpdateVBlank();
        if (!OS_IsThreadTerminated(&g_GFLSoundThread)) {
            OS_WakeupThreadDirect(&g_GFLSoundThread);
        }
        if (priority) {
            MI_SetMainMemoryPriority(MI_PROCESSOR_ARM7);
        }
    }
}

void SetMainMemoryPriorityBlocked(BOOL blocked) {
    g_MainMemoryPriorityBlocked = blocked;
}

// FALSE while the network, a sound stream or SetMainMemoryPriorityBlocked needs the ARM7 to keep its priority
static BOOL IsMainMemoryPriorityFree(void) {
    if (NetSystem_CountConnected() > 1) {
        return FALSE;
    }
    if (GFL_NetIsInfrared()) {
        return FALSE;
    }
    if (GFL_NetIsWifi()) {
        return FALSE;
    }
    if (GFL_SoundStreamCheckInit()) {
        return FALSE;
    }
    if (g_MainMemoryPriorityBlocked == FALSE) {
        return TRUE;
    }
    return FALSE;
}

static void GFLAppIRQHBlank(void) {
    GFL_HBlankTCBUpdate();
}

static void GFLAppIRQVBlank(void) {
    GFL_VBlankExecCallback();
    OS_SetIrqCheckFlag(OS_IE_V_BLANK);
    MI_WaitDma(3);
}

static void GameUpdateVBlank(void) {
    SystemUpdateVBlank();
    GFL_VBlankUpdate();
}

static void GameInit(void) {
    GFL_OvlLoad(OVERLAY_ID(12));
    GFL_OvlLoad(OVERLAY_ID(27));
    GFL_TextRndInit(0);
    g_MainMemoryPriorityBlocked = FALSE;
    GFL_NetBoot(1, 0, 1, 12);
    setupDownloadPlayConfig(12);
    downloadPlayConfigForWifi();
    GCTX_ProcManagerQueueProc(OVERLAY_NONE, &EVENT_TITLE_FUNCS, NULL);

    SaveControl_Create(7);
    Config_ApplyMessageLanguage(&getTrainerDataBlkAddress(SaveControl_GetInstance())->config);
    saveMainSaveAreaAddress(SaveControl_GetInstance());
    setImportantJABlockAddresses(SaveControl_GetInstance());

    GFL_NetHeapInit();
    GFL_NetErrorInit(8);
    GFL_DebugSetAssertFailCallback(AssertFailErrorDisplay);
    PML_SpeciesNamesResidentInit(0);
    PML_PersonalInit(0);
    GFL_SoundInit();
    PokemonVoice_Init(1, getResourceIDFunction, getWaveInfoFunction);
    setMonoSound(&getTrainerDataBlkAddress(SaveControl_GetInstance())->config);
    initKeyBlk();
    GameBeaconSystem_Create(1);
    PassPower_Init();
}

static void GameUpdate(void) {
    BrightnessController_Update();
    GFL_WipeMain();
    GFL_NetErrorUpdate();
    GFL_SoundUpdate();
    PokemonVoice_Update();
    GameBeaconSystem_Update();
    PassPower_Update();
}

// Sets the sound's output from the options
static void setMonoSound(const Config *config) {
    if (getSoundFlags(config) == 0) {
        GFL_SoundSetStereo(TRUE);
    } else {
        GFL_SoundSetStereo(FALSE);
    }
}
