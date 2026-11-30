#include "asm/field_script.inc"
#include "text/script/gear_station_6.h"

// Script plugin 1, from the zones that use this file

    ScriptEntry GearStation6_Init_TrainState1
    ScriptEntry GearStation6_Init_TrainState4
    ScriptEntry GearStation6_Init_TrainState2
    ScriptEntry GearStation6_Init_TrainState3
    ScriptEntry GearStation6_Npc_Attendant
    ScriptEntry GearStation6_Npc_Receptionist
    ScriptEntry GearStation6_Bg_SubwayMap
    ScriptEntriesEnd

GearStation6_Init_TrainState1:
    ActorsPauseAll
    RTCallGlobal 10334
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

GearStation6_Init_TrainState4:
    ActorsPauseAll
    RTCallGlobal 10335
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

GearStation6_Init_TrainState2:
    ActorsPauseAll
    RTCallGlobal 10336
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

GearStation6_Init_TrainState3:
    ActorsPauseAll
    RTCallGlobal 10337
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

GearStation6_Npc_Attendant:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 253
    WorkSet 0x8001, 2
    RTCallGlobal 10110
    VMStackPop 0x8001
    VMStackPop 0x8000
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

GearStation6_Npc_Receptionist:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 254
    WorkSet 0x8001, 1
    RTCallGlobal 10110
    VMStackPop 0x8001
    VMStackPop 0x8000
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

GearStation6_Bg_SubwayMap:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "It's a subway map of the Unova region.[f000]븁\u0000"
    InfoMessage GearStation6_Text_ItsSubwayMapUnova, 2
    MessageWindowCloseAll
    FadeOutBlackQ
    FadeWait
    FieldClose
    CallPokedexDiploma 2, 0
    FieldOpen
    FadeInBlackQ
    FadeWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
