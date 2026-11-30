#include "asm/field_script.inc"
#include "text/script/opelucid_gate_gate_2.h"

    ScriptEntry OpelucidGateGate2_Bg_ViewBoard
    ScriptEntry OpelucidGateGate2_Npc_Guard
    ScriptEntriesEnd

OpelucidGateGate2_Bg_ViewBoard:
    ActorsPauseAll
    GimmickGateViewBoard 36
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

OpelucidGateGate2_Npc_Guard:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Trainer who came to Opelucid City! Hello![f000]븁\u0000\nTrainer who is going to Route 11!\nPlease come again!"
    // "Trainer who came to Opelucid City! Hello![f000]븁\u0000\nTrainer who is going to Route 11!\nPlease come again!"
    ActorMessageVersioned 1024, OpelucidGateGate2_Text_TrainerWhoCameOpelucid, OpelucidGateGate2_Text_TrainerWhoCameOpelucid_2, 0, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
