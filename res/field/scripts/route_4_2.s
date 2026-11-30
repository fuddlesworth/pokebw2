#include "asm/field_script.inc"
#include "text/script/route_4_2.h"

    ScriptEntry Route4_2_Npc_SpeedStatAdvice
    ScriptEntry Route4_2_Npc_AceTrainerM
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8026, 0
    WorkSetConst 0x8027, 0
    WorkSetConst 0x8028, 0

Route4_2_Npc_SpeedStatAdvice:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPushFlag EVENT_FLAG_DAILY_ROUTE_4_STAT_ADVICE_B
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02E0
    VMStackPushFlag EVENT_FLAG_DAILY_ROUTE_4_STAT_ADVICE_A
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00B0

L_006E:
    VMStackPush 0x8021
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00AC
    Random 0x8020, 201
    VMStackPush 0x8020
    VMStackPushConst 50
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_00A6
    WorkGet EVENT_WORK_ROUTE_4_STAT_ADVICE_STATE, 0x8020
    WorkSetConst 0x8021, 1

L_00A6:
    VMJump L_006E

L_00AC:
    FlagSet EVENT_FLAG_DAILY_ROUTE_4_STAT_ADVICE_A

L_00B0:
    // "I'm very particular about\nthe Speed of Pokémon!"
    ParentActorMessage MSGFILE_SCRIPT, Route42_Text_ImVeryParticularAbout, 0, 0
    MessageWaitAdvance
    WordSetNumber 1, EVENT_WORK_ROUTE_4_STAT_ADVICE_STATE, 3
    // "That's why I'm wondering if you\nhave any Pokémon with a Speed[f000]븀\u0000\nof [f000]Ȃ\u0001\u0001 or greater with you!"
    ParentActorMessage MSGFILE_SCRIPT, Route42_Text_ThatsWhyImWondering, 0, 0
    MessageWaitAdvance
    PokemonPartyGetCount 0x8022, 0

L_00D5:
    VMStackPush 0x8022
    VMStackPush 0x8023
    VMStackCmp CMP_GT
    VMJumpIf CMP_STACK, L_015B
    VMStackPush 0x8026
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_014F
    PokemonPartyGetParam 0x8024, 0x8023, 164
    PokemonPartyIsEgg 0x8027, 0x8023
    PokemonPartyGetParam 0x8028, 0x8023, 160
    VMStackPush 0x8024
    VMStackPush EVENT_WORK_ROUTE_4_STAT_ADVICE_STATE
    VMStackCmp CMP_EQ
    VMStackPush 0x8027
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush 0x8028
    VMStackPushConst 0
    VMStackCmp CMP_GT
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_014F
    WordSetPartyPokemonSpecies 0, 0x8023
    WorkSetConst 0x8026, 1

L_014F:
    WorkAdd 0x8023, 1
    VMJump L_00D5

L_015B:
    VMStackPush 0x8026
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01FA
    WorkSetConst 0x8023, 0

L_0174:
    VMStackPush 0x8022
    VMStackPush 0x8023
    VMStackCmp CMP_GT
    VMJumpIf CMP_STACK, L_01FA
    VMStackPush 0x8025
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01EE
    PokemonPartyGetParam 0x8024, 0x8023, 164
    PokemonPartyIsEgg 0x8027, 0x8023
    PokemonPartyGetParam 0x8028, 0x8023, 160
    VMStackPush 0x8024
    VMStackPush EVENT_WORK_ROUTE_4_STAT_ADVICE_STATE
    VMStackCmp CMP_GE
    VMStackPush 0x8027
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush 0x8028
    VMStackPushConst 0
    VMStackCmp CMP_GT
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_01EE
    WordSetPartyPokemonSpecies 0, 0x8023
    WorkSetConst 0x8025, 1

L_01EE:
    WorkAdd 0x8023, 1
    VMJump L_0174

L_01FA:
    VMStackPush 0x8026
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_025D
    MessageWindowCloseAll
    ActorCommandExec 0, Route4_2_Movement_SpeedStatAdvice_AceTrainerF
    ActorCommandWait
    // "Your [f000]ā\u0001\u0000 definitely\nhas the Speed that I like![f000]븁\u0000\nI'm really really happy,\nso I'll give you these![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, Route42_Text_DefinitelyHasSpeedLike, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 565
    WorkSet 0x8001, 5
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "There are many different Pokémon\nwith many different Speeds! ♪[f000]븁\u0000\nIf you'd like, please come\nvisit me again tomorrow, OK?"
    ParentActorMessage MSGFILE_SCRIPT, Route42_Text_ThereManyDifferentPokemon, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_DAILY_ROUTE_4_STAT_ADVICE_B
    VMJump L_02DA

L_025D:
    VMStackPush 0x8025
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02C0
    MessageWindowCloseAll
    ActorCommandExec 0, Route4_2_Movement_SpeedStatAdvice_AceTrainerF
    ActorCommandWait
    // "Your [f000]ā\u0001\u0000 is fast!\nJust like I like them![f000]븁\u0000\nThat makes me really happy,\nso I'll give you this![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, Route42_Text_FastJustLikeLike, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 565
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "There are many different Pokémon\nwith many different Speeds! ♪[f000]븁\u0000\nIf you'd like, please come\nvisit me again tomorrow, OK?"
    ParentActorMessage MSGFILE_SCRIPT, Route42_Text_ThereManyDifferentPokemon, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_DAILY_ROUTE_4_STAT_ADVICE_B
    VMJump L_02DA

L_02C0:
    MessageWindowCloseAll
    ActorCommandExec 0, Route4_2_Movement_SpeedStatAdvice_AceTrainerF
    ActorCommandWait
    // "Don't worry! There's more to\nPokémon than Speed.[f000]븁\u0000\nBut, today, I'd sure like to see\na Pokémon with Speed greater than [f000]Ȃ\u0001\u0001!"
    ParentActorMessage MSGFILE_SCRIPT, Route42_Text_DontWorryTheresMore, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_02DA:
    VMJump L_02EE

L_02E0:
    // "There are many different Pokémon\nwith many different Speeds! ♪[f000]븁\u0000\nIf you'd like, please come\nvisit me again tomorrow, OK?"
    ParentActorMessage MSGFILE_SCRIPT, Route42_Text_ThereManyDifferentPokemon, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_02EE:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route4_2_Npc_AceTrainerM:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I'm very particular about\nPokémon's Attack stat!"
    ParentActorMessage MSGFILE_SCRIPT, Route42_Text_ImVeryParticularAbout_2, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route4_2_Movement_SpeedStatAdvice_AceTrainerF:
    Move MOVEMENT_DASH_UP_6F, 1
    MoveEnd
