#include "asm/field_script.inc"
#include "text/script/route_4_14.h"

    ScriptEntry Route4_14_Npc_AceTrainerF
    ScriptEntry Route4_14_Npc_AttackStatAdvice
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

Route4_14_Npc_AceTrainerF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I'm very particular about a\nPokémon's Speed!"
    ParentActorMessage MSGFILE_SCRIPT, Route414_Text_ImVeryParticularAbout, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route4_14_Npc_AttackStatAdvice:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPushFlag EVENT_FLAG_DAILY_ROUTE_4_STAT_ADVICE_B
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02FC
    VMStackPushFlag EVENT_FLAG_DAILY_ROUTE_4_STAT_ADVICE_A
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00CC

L_008A:
    VMStackPush 0x8021
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00C8
    Random 0x8020, 201
    VMStackPush 0x8020
    VMStackPushConst 50
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_00C2
    WorkGet EVENT_WORK_ROUTE_4_STAT_ADVICE_STATE, 0x8020
    WorkSetConst 0x8021, 1

L_00C2:
    VMJump L_008A

L_00C8:
    FlagSet EVENT_FLAG_DAILY_ROUTE_4_STAT_ADVICE_A

L_00CC:
    // "I'm very particular about a\nPokémon's Attack!"
    ParentActorMessage MSGFILE_SCRIPT, Route414_Text_ImVeryParticularAbout_2, 0, 0
    MessageWaitAdvance
    WordSetNumber 1, EVENT_WORK_ROUTE_4_STAT_ADVICE_STATE, 3
    // "That's why... You![f000]븁\u0000\nDo you have a Pokémon whose Attack\nstat is the same as or higher than [f000]Ȃ\u0001\u0001?"
    ParentActorMessage MSGFILE_SCRIPT, Route414_Text_ThatsWhyHavePokemon, 0, 0
    MessageWaitAdvance
    PokemonPartyGetCount 0x8022, 0

L_00F1:
    VMStackPush 0x8022
    VMStackPush 0x8023
    VMStackCmp CMP_GT
    VMJumpIf CMP_STACK, L_0177
    VMStackPush 0x8026
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_016B
    PokemonPartyGetParam 0x8024, 0x8023, 162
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
    VMJumpIf CMP_STACK, L_016B
    WordSetPartyPokemonSpecies 0, 0x8023
    WorkSetConst 0x8026, 1

L_016B:
    WorkAdd 0x8023, 1
    VMJump L_00F1

L_0177:
    VMStackPush 0x8026
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0216
    WorkSetConst 0x8023, 0

L_0190:
    VMStackPush 0x8022
    VMStackPush 0x8023
    VMStackCmp CMP_GT
    VMJumpIf CMP_STACK, L_0216
    VMStackPush 0x8025
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_020A
    PokemonPartyGetParam 0x8024, 0x8023, 162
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
    VMJumpIf CMP_STACK, L_020A
    WordSetPartyPokemonSpecies 0, 0x8023
    WorkSetConst 0x8025, 1

L_020A:
    WorkAdd 0x8023, 1
    VMJump L_0190

L_0216:
    VMStackPush 0x8026
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0279
    MessageWindowCloseAll
    ActorCommandExec 1, Route4_14_Movement_AttackStatAdvice_AceTrainerM
    ActorCommandWait
    // "Your [f000]ā\u0001\u0000!\nIt truly has the Attack stat I like![f000]븁\u0000\nI'm very happy!\nI'll give you lots of these![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, Route414_Text_TrulyHasAttackStat, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 570
    WorkSet 0x8001, 5
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "Various Attacks. ♪\nVarious Pokémon. ♪[f000]븁\u0000\nI don't know why, but I feel happy!\nCome back again tomorrow."
    ParentActorMessage MSGFILE_SCRIPT, Route414_Text_VariousAttacksVariousPokemon, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_DAILY_ROUTE_4_STAT_ADVICE_B
    VMJump L_02F6

L_0279:
    VMStackPush 0x8025
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02DC
    MessageWindowCloseAll
    ActorCommandExec 1, Route4_14_Movement_AttackStatAdvice_AceTrainerM
    ActorCommandWait
    // "Your [f000]ā\u0001\u0000!\nI like its Attack stat![f000]븁\u0000\nI'm so happy, so I'll give you this![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, Route414_Text_LikeItsAttackStat, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 570
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "Various Attacks. ♪\nVarious Pokémon. ♪[f000]븁\u0000\nI don't know why, but I feel happy!\nCome back again tomorrow."
    ParentActorMessage MSGFILE_SCRIPT, Route414_Text_VariousAttacksVariousPokemon, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_DAILY_ROUTE_4_STAT_ADVICE_B
    VMJump L_02F6

L_02DC:
    MessageWindowCloseAll
    ActorCommandExec 1, Route4_14_Movement_AttackStatAdvice_AceTrainerM
    ActorCommandWait
    // "That's quite all right! Good things about\nPokémon are not just Attack stats.[f000]븁\u0000\nBut, today I just feel like meeting\na Pokémon whose Attack stat is[f000]븀\u0000\nhigher than [f000]Ȃ\u0001\u0001."
    ParentActorMessage MSGFILE_SCRIPT, Route414_Text_ThatsQuiteAllRight, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_02F6:
    VMJump L_030A

L_02FC:
    // "Various Attacks. ♪\nVarious Pokémon. ♪[f000]븁\u0000\nI don't know why, but I feel happy!\nCome back again tomorrow."
    ParentActorMessage MSGFILE_SCRIPT, Route414_Text_VariousAttacksVariousPokemon, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_030A:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route4_14_Movement_AttackStatAdvice_AceTrainerM:
    Move MOVEMENT_DASH_UP_6F, 1
    MoveEnd
