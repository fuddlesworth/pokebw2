#include "asm/field_script.inc"
#include "text/script/gear_station_8.h"

// Script plugin 1, from the zones that use this file

    ScriptEntry GearStation8_Init_TrainState1
    ScriptEntry GearStation8_Init_TrainState4
    ScriptEntry GearStation8_Init_TrainState2
    ScriptEntry GearStation8_Init_TrainState3
    ScriptEntry GearStation8_Npc_Attendant
    ScriptEntry GearStation8_Npc_Receptionist
    ScriptEntry GearStation8_Bg_SubwayMap
    ScriptEntriesEnd

GearStation8_Init_TrainState1:
    ActorsPauseAll
    RTCallGlobal SCRIPT_ID(GearStationAgent_Global_SaveGame)
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

GearStation8_Init_TrainState4:
    ActorsPauseAll
    RTCallGlobal SCRIPT_ID(GearStationAgent_Global_EndA)
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

GearStation8_Init_TrainState2:
    ActorsPauseAll
    RTCallGlobal SCRIPT_ID(GearStationAgent_Global_EndB)
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

GearStation8_Init_TrainState3:
    ActorsPauseAll
    RTCallGlobal SCRIPT_ID(GearStationAgent_Global_SavePokemonWish)
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

GearStation8_Npc_Attendant:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 253
    WorkSet 0x8001, 2
    RTCallGlobal SCRIPT_ID(Shop_Global_ClerkMenu)
    VMStackPop 0x8001
    VMStackPop 0x8000
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

GearStation8_Npc_Receptionist:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 254
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(Shop_Global_ClerkMenu)
    VMStackPop 0x8001
    VMStackPop 0x8000
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

GearStation8_Bg_SubwayMap:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "It's a subway map of the Unova region.[f000]븁\u0000"
    InfoMessage GearStation8_Text_ItsSubwayMapUnova, 2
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
