#include "asm/field_script.inc"
#include "text/script/driftveil_city_2.h"

    ScriptEntry DriftveilCity2_Npc_Receptionist
    ScriptEntry DriftveilCity2_Npc_PokefanRandom
    ScriptEntriesEnd

DriftveilCity2_Npc_Receptionist:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Welcome to the Driftveil Chateau Hotel.\nWe're currently all booked up,[f000]븀\u0000\nbut feel free to enjoy the ambiance."
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity2_Text_WelcomeDriftveilChateauHotel, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity2_Npc_PokefanRandom:
    ActorsPauseAll
    WorkSetConst 0x8020, 0
    Random EVENT_WORK_LOCAL_0B, 5
    WorkSetConst 0x8020, 1
    WorkAdd 0x8020, EVENT_WORK_LOCAL_0B
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    ParentActorMessage MSGFILE_SCRIPT, 0x8020, 0, 0
    LastKeyWait
    ActorMessageClose
    WorkSetConst 0x8020, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
