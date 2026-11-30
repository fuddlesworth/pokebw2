#include "asm/field_script.inc"
#include "text/script/route_7_2.h"

    ScriptEntry Route7_2_Npc_HikerTrade
    ScriptEntry Route7_2_Npc_AceTrainer
    ScriptEntry Route7_2_Npc_VersionPokemon
    ScriptEntry Route7_2_Npc_VersionPokemon_2
    ScriptEntry Route7_2_Init_Version
    ScriptEntriesEnd

Route7_2_Init_Version:
    GameGetVersion 0x8010
    VMStackPush 0x8010
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_003F
    WorkSetConst EVENT_WORK_0x4020, 209
    WorkSetConst EVENT_WORK_0x4021, 209
    VMJump L_004B

L_003F:
    WorkSetConst EVENT_WORK_0x4020, 129
    WorkSetConst EVENT_WORK_0x4021, 129

L_004B:
    VMHalt

Route7_2_Npc_HikerTrade:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPushFlag EVENT_FLAG_ROUTE_7_2_HIKER_TRADE_DONE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_007E
    // "Trading Pokémon lets you get to know\nother Trainers!"
    ActorMessage MSGFILE_SCRIPT, Route72_Text_TradingPokemonLetsGet, 0, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0155

L_007E:
    // "Kid! Have you caught any Emolga?[f000]븁\u0000\nIf you have, would you trade your\nEmolga for my Gigalith?"
    ActorMessage MSGFILE_SCRIPT, Route72_Text_KidHaveCaughtAny, 0, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0145
    ActorMessageClose
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    CallPokemonSelect 0, 0x8021, 0x8020, 0
    VMStackPush 0x8021
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_012F
    WorkSetConst 0x8022, 0
    FieldTradeCheck 0x8022, TRADE_GIGALITH, 0x8020
    VMStackPush 0x8022
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0119
    // "OK! Let's start our Pokémon trade![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, Route72_Text_OkLetsStartOur, 0, 0
    MessageWindowCloseAll
    FieldTradeStart 26, 0x8020
    // "Oh! Oh! What a cute Pokémon!\nPlease cherish Gigalith, too."
    ActorMessage MSGFILE_SCRIPT, Route72_Text_OhOhWhatCute, 0, 0, 0
    LastKeyWait
    ActorMessageClose
    FlagSet EVENT_FLAG_ROUTE_7_2_HIKER_TRADE_DONE
    VMJump L_0129

L_0119:
    // "Hey! Come on, now!\nI want to trade for an Emolga..."
    ActorMessage MSGFILE_SCRIPT, Route72_Text_HeyComeNowWant, 0, 0, 0
    LastKeyWait
    ActorMessageClose

L_0129:
    VMJump L_013F

L_012F:
    // "I see... Well, come talk to me again if you\nchange your mind!"
    ActorMessage MSGFILE_SCRIPT, Route72_Text_SeeWellComeTalk, 0, 0, 0
    LastKeyWait
    ActorMessageClose

L_013F:
    VMJump L_0155

L_0145:
    // "I see... Well, come talk to me again if you\nchange your mind!"
    ActorMessage MSGFILE_SCRIPT, Route72_Text_SeeWellComeTalk, 0, 0, 0
    LastKeyWait
    ActorMessageClose

L_0155:
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8020, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route7_2_Npc_AceTrainer:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Watching Pokémon play together\nmakes me really happy..."
    ParentActorMessage MSGFILE_SCRIPT, Route72_Text_WatchingPokemonPlayTogether, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route7_2_Npc_VersionPokemon:
    ActorsPauseAll
    GameGetVersion 0x8010
    VMStackPush 0x8010
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01C4
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 546, 0
    // "Fwoo-ooo-ooosh..."
    ParentActorMessage MSGFILE_SCRIPT, Route72_Text_FwooOooOoosh, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    VMJump L_01E0

L_01C4:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 548, 0
    // "Tralalala! ♪"
    ParentActorMessage MSGFILE_SCRIPT, Route72_Text_Tralalala, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose

L_01E0:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route7_2_Npc_VersionPokemon_2:
    ActorsPauseAll
    GameGetVersion 0x8010
    VMStackPush 0x8010
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0221
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 546, 0
    // "Cotttooon. ♪"
    ParentActorMessage MSGFILE_SCRIPT, Route72_Text_Cotttooon, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    VMJump L_023D

L_0221:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 548, 0
    // "Peti peti!"
    ParentActorMessage MSGFILE_SCRIPT, Route72_Text_PetiPeti, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose

L_023D:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
