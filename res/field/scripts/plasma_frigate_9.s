#include "asm/field_script.inc"
#include "text/script/plasma_frigate_9.h"

    ScriptEntry PlasmaFrigate9_Npc_GruntLegendaryPokemon
    ScriptEntriesEnd

PlasmaFrigate9_Npc_GruntLegendaryPokemon:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_PLASMA_FRIGATE_TALKED_TO_LEGENDARY_POKEMON_GRUNT
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0085
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The legendary Pokémon that\ncreated the Unova region, Reshiram.[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate9_Text_LegendaryPokemonCreatedUnova, 0, 0
    ActorMessageClose
    CallPokemonPreview 643, 0, 0, 0
    PokemonDexRegist 0, 643
    // "Reshiram has been registered\nin the Pokédex."
    SystemMessage PlasmaFrigate9_Text_ReshiramHasBeenRegistered, 0
    MessageWaitAdvance
    SystemMessageClose
    // "And the other legendary\nPokémon, Zekrom.[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate9_Text_OtherLegendaryPokemonZekrom, 0, 0
    ActorMessageClose
    CallPokemonPreview 644, 0, 0, 0
    PokemonDexRegist 0, 644
    // "Zekrom has been registered\nin the Pokédex."
    SystemMessage PlasmaFrigate9_Text_ZekromHasBeenRegistered, 0
    MessageWaitAdvance
    SystemMessageClose
    // "If you have these Pokémon,\nit's so easy to control[f000]븀\u0000\nthe Unova region, right?"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate9_Text_IfHaveThesePokemon, 0, 0
    LastKeyWait
    ActorMessageClose
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_TALKED_TO_LEGENDARY_POKEMON_GRUNT
    VMJump L_0099

L_0085:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "If you have these Pokémon,\nit's so easy to control[f000]븀\u0000\nthe Unova region, right?"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate9_Text_IfHaveThesePokemon, 0, 0
    LastKeyWait
    ActorMessageClose

L_0099:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
