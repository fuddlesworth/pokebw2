#include "asm/field_script.inc"
#include "text/script/gear_station_9.h"

// Script plugin 1, from the zones that use this file

    ScriptEntry GearStation9_Init_SetPosition
    ScriptEntry GearStation9_Init_Setup
    ScriptEntry GearStation9_Bg_SubwayMap
    ScriptEntry GearStation9_Npc_Attendant
    ScriptEntriesEnd

GearStation9_Init_SetPosition:
    RTCallGlobal SCRIPT_ID(GearStationAgent_Global_ToolHelper)
    VMHalt

GearStation9_Init_Setup:
    RTCallGlobal SCRIPT_ID(GearStationAgent_Global_ToolHelper)
    VMHalt

GearStation9_Bg_SubwayMap:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "It's a subway map of the Unova region.[f000]븁\u0000"
    InfoMessage GearStation9_Text_ItsSubwayMapUnova, 2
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

GearStation9_Npc_Attendant:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "This is the platform for the train to\nAnville Town."
    ParentActorMessage MSGFILE_SCRIPT, GearStation9_Text_PlatformTrainAnvilleTown, 0, 0
    LastKeyWait
    ActorMessageClose
    VMHalt
    .balign 4, 0
