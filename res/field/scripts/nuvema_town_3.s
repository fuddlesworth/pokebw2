#include "asm/field_script.inc"
#include "text/script/nuvema_town_3.h"

    ScriptEntry NuvemaTown3_Init_Setup
    ScriptEntry NuvemaTown3_Bg_GameConsole
    ScriptEntry NuvemaTown3_Bg_FlatScreen
    ScriptEntry NuvemaTown3_Bg_PC
    ScriptEntry NuvemaTown3_Bg_Bed
    ScriptEntry NuvemaTown3_Npc_UnovaDexAward
    ScriptEntry NuvemaTown3_Npc_NationalDexAward
    ScriptEntry NuvemaTown3_Npc_Trophy
    ScriptEntry NuvemaTown3_Npc_Trophy_2
    ScriptEntry NuvemaTown3_Npc_MultiTrophy
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0

NuvemaTown3_Init_Setup:
    MemoryLinkCheckFlag 3, 0x8020
    MemoryLinkCheckFlag 4, 0x8021
    MemoryLinkCheckFlag 5, 0x8022
    MemoryLinkCheckFlag 6, 0x8023
    MemoryLinkCheckFlag 7, 0x8024
    VMStackPush 0x8020
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_007D
    FlagReset EVENT_FLAG_NUVEMA_TOWN_3_HIDE_UNOVA_DEX_AWARD

L_007D:
    VMStackPush 0x8021
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0094
    FlagReset EVENT_FLAG_NUVEMA_TOWN_3_HIDE_NATIONAL_DEX_AWARD

L_0094:
    VMStackPush 0x8022
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00AB
    FlagReset EVENT_FLAG_NUVEMA_TOWN_3_HIDE_TROPHY_1

L_00AB:
    VMStackPush 0x8023
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00C2
    FlagReset EVENT_FLAG_NUVEMA_TOWN_3_HIDE_TROPHY_2

L_00C2:
    VMStackPush 0x8024
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00D9
    FlagReset EVENT_FLAG_NUVEMA_TOWN_3_HIDE_MULTI_TROPHY

L_00D9:
    VMHalt

NuvemaTown3_Bg_GameConsole:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "It's a Wii console!\nIt has a Wii Remote!"
    SystemMessage NuvemaTown3_Text_ItsWiiConsoleHas, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NuvemaTown3_Bg_FlatScreen:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "It's a shiny flat-screen television\nthat someone has been polishing..."
    InfoMessage NuvemaTown3_Text_ItsShinyFlatScreen, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NuvemaTown3_Bg_PC:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "This PC doesn't look like it's\nbeen used in a while..."
    SystemMessage NuvemaTown3_Text_PcDoesntLookLike, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NuvemaTown3_Bg_Bed:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "The sheets on the bed don't have\na single wrinkle."
    SystemMessage NuvemaTown3_Text_SheetsBedDontHave, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NuvemaTown3_Npc_UnovaDexAward:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "It's an award for completing\nthe Unova Pokédex!"
    InfoMessage NuvemaTown3_Text_ItsAwardCompletingUnova, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NuvemaTown3_Npc_NationalDexAward:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "It's an award for completing\nthe National Mode Pokédex!"
    InfoMessage NuvemaTown3_Text_ItsAwardCompletingNational, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NuvemaTown3_Npc_Trophy:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "It's a trophy proving you defeated\nthe Single Master in the Battle Subway!"
    InfoMessage NuvemaTown3_Text_ItsTrophyProvingDefeated, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NuvemaTown3_Npc_Trophy_2:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "It's a trophy proving you defeated\nthe Double Master in the Battle Subway!"
    InfoMessage NuvemaTown3_Text_ItsTrophyProvingDefeated_2, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NuvemaTown3_Npc_MultiTrophy:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "It's a trophy for defeating\nthe Multi Master in the Battle Subway!"
    InfoMessage NuvemaTown3_Text_ItsTrophyDefeatingMulti, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
