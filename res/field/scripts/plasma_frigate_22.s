#include "asm/field_script.inc"
#include "text/script/plasma_frigate_22.h"

// Script plugin 12, from the zones that use this file

    ScriptEntry PlasmaFrigate22_Npc_Baker
    ScriptEntry PlasmaFrigate22_Npc_GruntColress
    ScriptEntry PlasmaFrigate22_Npc_GruntFLong
    ScriptEntry PlasmaFrigate22_Npc_GruntFLegendary
    ScriptEntry PlasmaFrigate22_Npc_GruntAnnouncement
    ScriptEntry PlasmaFrigate22_Npc_GruntFailedDuty
    ScriptEntry PlasmaFrigate22_Init_IntruderWarning
    ScriptEntriesEnd

PlasmaFrigate22_Npc_GruntFLegendary:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_PLASMA_FRIGATE_TALKED_TO_LEGENDARY_POKEMON_GRUNT
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_009D
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The legendary Fire-type\nPokémon Reshiram![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate22_Text_LegendaryFireTypePokemon, 0, 0
    ActorMessageClose
    CallPokemonPreview 643, 0, 0, 0
    PokemonDexRegist 0, 643
    // "Reshiram has been registered\nin the Pokédex."
    SystemMessage PlasmaFrigate22_Text_ReshiramHasBeenRegistered, 0
    MessageWaitAdvance
    SystemMessageClose
    // "And this is the legendary Electric-type\nPokémon Zekrom.[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate22_Text_LegendaryElectricTypePokemon, 0, 0
    ActorMessageClose
    CallPokemonPreview 644, 0, 0, 0
    PokemonDexRegist 0, 644
    // "Zekrom has been registered\nin the Pokédex."
    SystemMessage PlasmaFrigate22_Text_ZekromHasBeenRegistered, 0
    MessageWaitAdvance
    SystemMessageClose
    // "I yearned for them since I was a child.\nWhen I saw them two years ago,[f000]븀\u0000\nI was so moved that I cried!"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate22_Text_YearnedThemSinceChild, 0, 0
    LastKeyWait
    ActorMessageClose
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_TALKED_TO_LEGENDARY_POKEMON_GRUNT
    VMJump L_00B1

L_009D:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I yearned for them since I was a child.\nWhen I saw them two years ago,[f000]븀\u0000\nI was so moved that I cried!"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate22_Text_YearnedThemSinceChild, 0, 0
    LastKeyWait
    ActorMessageClose

L_00B1:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate22_Npc_Baker:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00E6
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I make bread every day.[f000]븁\u0000\nThat's what I like, so I'm satisfied,\nbut I wonder if everybody is fine[f000]븀\u0000\nwith only bread and water every day."
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate22_Text_MakeBreadEveryDay, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_00FA

L_00E6:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Eat a lot![f000]븁\u0000\nYou can't love anyone\non an empty stomach!"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate22_Text_EatLotCantLove, 0, 0
    LastKeyWait
    ActorMessageClose

L_00FA:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate22_Npc_GruntColress:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Colress told me that if I can bring out\nthe power of Pokémon by taking good care[f000]븀\u0000\nof them, I can stay here!"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate22_Text_ColressToldIfCan, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate22_Npc_GruntFLong:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "As long as I did what Team Plasma\nordered, I was able to eat bread...[f000]븁\u0000\nI didn't think for myself, and\nthat's why I became like this.[f000]븁\u0000\nAh!\nBut the bread here is yummy!"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate22_Text_LongDidWhatTeam, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate22_Npc_GruntAnnouncement:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "It's you the announcement\nwas warning about?[f000]븁\u0000\nFine.\nI'm very strong.[f000]븁\u0000\nI'll look the other way\nfor a child like you..."
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate22_Text_ItsAnnouncementWarningAbout, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate22_Npc_GruntFailedDuty:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I failed in my duty,\nand my Pokémon were taken away.[f000]븁\u0000\nI lost a lot of Pokémon\nI had stolen, too..."
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate22_Text_FailedDutyPokemonWere, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate22_Init_IntruderWarning:
    ActorsPauseAll
    SEPlay SEQ_SE_SW_PLAZMASHIP_09
    SEWait
    // "Warning! Warning!\nIntruders in the vessel![f000]븀\u0000\nEveryone, please respond."
    InfoMessage PlasmaFrigate22_Text_WarningWarningIntrudersVessel, 2
    LastKeyWait
    InfoMessageClose
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_INTRUDER_WARNING_STATE, 2
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
