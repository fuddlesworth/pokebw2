#include "asm/field_script.inc"
#include "text/script/route_15_2.h"

    ScriptEntry Route15_2_Npc_ScientistDittoTrade
    ScriptEntriesEnd

Route15_2_Npc_ScientistDittoTrade:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_ROUTE_15_2_DITTO_TRADE_DONE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0035
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I am so grateful that you traded Pokémon\nwith me![f000]븁\u0000\nI've traded a Rotom and a Ditto\nbefore as well...[f000]븁\u0000\nI guess I just like Ditto!"
    ParentActorMessage MSGFILE_SCRIPT, Route152_Text_AmGratefulTradedPokemon, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0114

L_0035:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "By any chance, have you caught a\nPokémon called Rotom?[f000]븁\u0000\nI would be very happy if you would trade\nmy Rotom for your Ditto."
    ActorMessage MSGFILE_SCRIPT, Route152_Text_ByAnyChanceHave, 0, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0104
    ActorMessageClose
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    CallPokemonSelect 0, 0x8021, 0x8020, 0
    VMStackPush 0x8021
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00EE
    WorkSetConst 0x8022, 0
    FieldTradeCheck 0x8022, TRADE_ROTOM, 0x8020
    VMStackPush 0x8022
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00D8
    // "My heart is beating so fast!\nOK, let's trade![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route152_Text_HeartBeatingFastOk, 0, 0, 0
    MessageWindowCloseAll
    FieldTradeStart 28, 0x8020
    // "Thank you very much! Please treat my\nRotom with love![f000]븁\u0000\nI will also take good care of the\nDitto that you traded to me!"
    ActorMessage MSGFILE_SCRIPT, Route152_Text_ThankVeryMuchPlease, 0, 0, 0
    LastKeyWait
    ActorMessageClose
    FlagSet EVENT_FLAG_ROUTE_15_2_DITTO_TRADE_DONE
    VMJump L_00E8

L_00D8:
    // "I'd like to trade for a Ditto..."
    ActorMessage MSGFILE_SCRIPT, Route152_Text_IdLikeTradeDitto, 0, 0, 0
    LastKeyWait
    ActorMessageClose

L_00E8:
    VMJump L_00FE

L_00EE:
    // "Well, if you don't want to, I understand.[f000]븁\u0000\nBut if you ever change your mind, please\ntrade Pokémon with me!"
    ActorMessage MSGFILE_SCRIPT, Route152_Text_WellIfDontWant, 0, 0, 0
    LastKeyWait
    ActorMessageClose

L_00FE:
    VMJump L_0114

L_0104:
    // "Well, if you don't want to, I understand.[f000]븁\u0000\nBut if you ever change your mind, please\ntrade Pokémon with me!"
    ActorMessage MSGFILE_SCRIPT, Route152_Text_WellIfDontWant, 0, 0, 0
    LastKeyWait
    ActorMessageClose

L_0114:
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8020, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
