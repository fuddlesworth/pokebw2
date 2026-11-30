#include "asm/field_script.inc"
#include "text/script/driftveil_city_12.h"

    ScriptEntry DriftveilCity12_Npc_Lady
    ScriptEntry DriftveilCity12_Npc_RichBoy
    ScriptEntry DriftveilCity12_Npc_Pokemon
    ScriptEntriesEnd

DriftveilCity12_Npc_Lady:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "We can live unchanged,\nbecause we keep changing.[f000]븁\u0000\nI mean, Pokémon also evolve,\nbut their Natures stay the same."
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity12_Text_WeCanLiveUnchanged, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity12_Npc_RichBoy:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The Driftveil City that I remembered\nhad sort of a dowdy, you know,[f000]븀\u0000\nshabby look..."
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity12_Text_DriftveilCityRememberedHad, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity12_Npc_Pokemon:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPushFlag EVENT_FLAG_DRIFTVEIL_CITY_12_TALKED_TO_POKEMON
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00A9
    // "Oh! The Pokémon has something\nin its mouth.[f000]븁\u0000"
    SystemMessage DriftveilCity12_Text_OhPokemonHasSomething, 0
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 197
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    PVPlay 610, 0
    // "Roooooar!"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity12_Text_Roooooar, 2, 0, 0
    PVWait
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_DRIFTVEIL_CITY_12_TALKED_TO_POKEMON
    VMJump L_00C5

L_00A9:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 610, 0
    // "Roooooar!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity12_Text_Roooooar, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose

L_00C5:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
