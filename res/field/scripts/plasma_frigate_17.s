#include "asm/field_script.inc"
#include "text/script/plasma_frigate_17.h"

    ScriptEntry PlasmaFrigate17_Init_IntruderWarning
    ScriptEntriesEnd

PlasmaFrigate17_Init_IntruderWarning:
    ActorsPauseAll
    SEPlay SEQ_SE_SW_PLAZMASHIP_09
    SEWait
    // "Warning! Warning!\nIntruders in the vessel![f000]븀\u0000\nEveryone, please respond."
    InfoMessage PlasmaFrigate17_Text_WarningWarningIntrudersVessel, 2
    LastKeyWait
    InfoMessageClose
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_INTRUDER_WARNING_STATE, 2
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
