#include "asm/field_script.inc"
#include "text/script/route_13_2.h"

    ScriptEntry Route13_2_Npc_ArtistWinner
    ScriptEntry Route13_2_Npc_Model14Mail
    ScriptEntry Route13_2_Npc_Wingull
    ScriptEntry Route13_2_Npc_Model29Pokestar
    ScriptEntriesEnd

Route13_2_Npc_ArtistWinner:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I hope a new winner\nhas emerged in the PWT!"
    ParentActorMessage MSGFILE_SCRIPT, Route132_Text_HopeNewWinnerHas, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route13_2_Npc_Model29Pokestar:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I'd like to go to Pokéstar Studios.\nI haven't been there in a while.[f000]븁\u0000\nI'm a fan of Mr. Stu Deeoh.\nI wish he would be in a movie."
    ParentActorMessage MSGFILE_SCRIPT, Route132_Text_IdLikeGoPokestar, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route13_2_Npc_Model14Mail:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_ROUTE_13_2_RECEIVED_MAIL
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00FC
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "This Pokémon used to deliver\nMail to everyone![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, Route132_Text_PokemonUsedDeliverMail, 0, 0
    GameGetVersion 0x8010
    VMStackPush 0x8010
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00B8
    // "I know! I'll give you the Power Lens\nthis Pokémon brought me![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, Route132_Text_KnowIllGivePower, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 291
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    VMJump L_00E4

L_00B8:
    // "I know! I'll give you the Power Band\nthis Pokémon brought me![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, Route132_Text_KnowIllGivePower_2, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 292
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000

L_00E4:
    // "It doesn't matter to this Pokémon even\nif it doesn't battle very well!"
    ParentActorMessage MSGFILE_SCRIPT, Route132_Text_DoesntMatterPokemonEven, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_ROUTE_13_2_RECEIVED_MAIL
    VMJump L_0110

L_00FC:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "It doesn't matter to this Pokémon even\nif it doesn't battle very well!"
    ParentActorMessage MSGFILE_SCRIPT, Route132_Text_DoesntMatterPokemonEven, 0, 0
    LastKeyWait
    ActorMessageClose

L_0110:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route13_2_Npc_Wingull:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 278, 0
    // "Wree wreek!"
    ParentActorMessage MSGFILE_SCRIPT, Route132_Text_WreeWreek, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
