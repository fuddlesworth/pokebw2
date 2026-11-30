#include "asm/field_script.inc"
#include "text/script/plasma_frigate_15.h"

    ScriptEntry PlasmaFrigate15_Npc_GruntHelping
    ScriptEntry PlasmaFrigate15_Npc_GruntBeds
    ScriptEntry PlasmaFrigate15_Bg_Bed
    ScriptEntriesEnd

PlasmaFrigate15_Npc_GruntHelping:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Helping someone even though the person\ndoesn't ask for help...[f000]븀\u0000\nIt's like, “Who do you think you are?\"[f000]븁\u0000\nI don't get it, because I can't tell\nwhether another person is happy or not."
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate15_Text_HelpingSomeoneEvenThough, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate15_Npc_GruntBeds:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Nobody has used the beds\nin this room.[f000]븁\u0000\nIf you think I'm lying, take a look,\nthen take a rest!"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate15_Text_NobodyHasUsedBeds, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate15_Bg_Bed:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    WordSetPlayerName 0
    // "The bed looks nice and comfortable.\nWill you take a quick rest?"
    SystemMessage PlasmaFrigate15_Text_BedLooksNiceComfortable, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_009C
    // "[f000]Ā\u0001\u0000 hopped into bed and\nfell asleep...[f000]븁\u0000"
    SystemMessage PlasmaFrigate15_Text_HoppedIntoBedFell, 0
    SystemMessageClose
    FadeEx 3, 0, 16, 2
    FadeExWait
    PokemonPartyRecoverAll
    MEPlay SEQ_ME_ASA
    MEWait
    FadeEx 3, 16, 0, 2
    FadeExWait
    // "[f000]Ā\u0001\u0000 and the Pokémon\ntook a nap and regained energy!"
    SystemMessage PlasmaFrigate15_Text_PokemonTookNapRegained, 0
    LastKeyWait

L_009C:
    SystemMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
