#include "asm/field_script.inc"
#include "text/script/plasma_frigate_20.h"

// Script plugin 12, from the zones that use this file

    ScriptEntry PlasmaFrigate20_Npc_GruntFSlept
    ScriptEntry PlasmaFrigate20_Bg_Bed
    ScriptEntriesEnd

PlasmaFrigate20_Npc_GruntFSlept:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Ah. I slept very well![f000]븁\u0000\nYou're wearing strange clothes.\nAre you new here?[f000]븁\u0000\nAny bed in this room is available.\nFeel free to use them if you're tired!"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate20_Text_AhSleptVeryWell, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate20_Bg_Bed:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    WordSetPlayerName 0
    // "The bed looks nice and comfortable.\nWill you take a quick rest?"
    SystemMessage PlasmaFrigate20_Text_BedLooksNiceComfortable, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_007C
    // "[f000]Ā\u0001\u0000 hopped into bed and\nfell asleep...[f000]븁\u0000"
    SystemMessage PlasmaFrigate20_Text_HoppedIntoBedFell, 0
    SystemMessageClose
    FadeEx 3, 0, 16, 2
    FadeExWait
    PokemonPartyRecoverAll
    MEPlay SEQ_ME_ASA
    MEWait
    FadeEx 3, 16, 0, 2
    FadeExWait
    // "[f000]Ā\u0001\u0000 and the Pokémon\ntook a nap and regained energy!"
    SystemMessage PlasmaFrigate20_Text_PokemonTookNapRegained, 0
    LastKeyWait

L_007C:
    SystemMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
