#include "asm/field_script.inc"
#include "text/script/village_bridge_3.h"

    ScriptEntry VillageBridge3_Npc_BakerChris
    ScriptEntry VillageBridge3_Npc_Backer
    ScriptEntry VillageBridge3_Npc_Lass
    ScriptEntry VillageBridge3_Npc_Kid
    ScriptEntry VillageBridge3_Npc_PokemonCry
    ScriptEntry VillageBridge3_Npc_PokemonCry_2
    ScriptEntry VillageBridge3_Npc_PokemonCry_3
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8026, 0

VillageBridge3_Npc_BakerChris:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_VILLAGE_BRIDGE_3_BAKER_CHRIS_STEP_2
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0077
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "This bread will have tons of Honey.\nI'll call it Honey Bread![f000]븁\u0000\nI want to bake it soon, but I'm busy\nmaking Village Sandwiches."
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge3_Text_BreadWillHaveTons, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0289

L_0077:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    TrainerFlagGet TRAINER_BAKER_CHRIS, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01DD
    VMStackPushFlag EVENT_FLAG_VILLAGE_BRIDGE_3_BAKER_CHRIS_STEP_1
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00BD
    // "Oh!\nYou're a newcomer, aren't you?[f000]븁\u0000\nThen, let's battle without saying a word!\nAre you ready?"
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge3_Text_OhYoureNewcomerArent, 0, 0
    FlagSet EVENT_FLAG_VILLAGE_BRIDGE_3_BAKER_CHRIS_STEP_1
    VMJump L_00C7

L_00BD:
    // "Let's battle without saying a word!\nAre you ready?"
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge3_Text_LetsBattleWithoutSaying, 0, 0

L_00C7:
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01C9
    // "All right![f000]븁\u0000\nI want to bake tasty bread\nfor strong Pokémon![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge3_Text_AllRightWantBake, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_BAKER_CHRIS, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0115
    CallTrainerBattleEnd
    TrainerFlagSet TRAINER_BAKER_CHRIS
    VMJump L_0117

L_0115:
    CallTrainerLose

L_0117:
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01B5
    // "Wow, what a Trainer![f000]븁\u0000\nYou understand and trust your Pokémon.\nThat's why you got this result!"
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge3_Text_WowWhatTrainerUnderstand, 0, 0
    MessageWaitAdvance
    // "I have a favor to ask\nof such a wonderful Trainer![f000]븁\u0000\nI'm planning to bake bread\nwith tons of Honey![f000]븁\u0000\nWould you show me a Pokémon\nwith the Honey Gather Ability?"
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge3_Text_HaveFavorAskSuch, 0, 0
    VMCall L_028F
    VMStackPush 0x8023
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01AB
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 0, VillageBridge3_Movement_BakerChris_Baker
    ActorCommandWait
    // "This [f000]ā\u0001\u0000\nwill gather Honey![f000]븁\u0000\nThank you!\nThis gift is a token of my gratitude![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge3_Text_WillGatherHoneyThank, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 157
    WorkSet 0x8001, 3
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "This bread will have tons of Honey.\nI'll call it Honey Bread![f000]븁\u0000\nI want to bake it soon, but I'm busy\nmaking Village Sandwiches."
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge3_Text_BreadWillHaveTons, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_VILLAGE_BRIDGE_3_BAKER_CHRIS_STEP_2
    VMJump L_01AF

L_01AB:
    LastKeyWait
    MessageWindowCloseAll

L_01AF:
    VMJump L_01C3

L_01B5:
    // "Wow, what a Trainer![f000]븁\u0000\nYou understand and trust your Pokémon.\nThat's why you got this result!"
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge3_Text_WowWhatTrainerUnderstand, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_01C3:
    VMJump L_01D7

L_01C9:
    // "Uh-oh... That's fine.\nWhen you change your mind, come back!"
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge3_Text_UhOhThatsFine, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_01D7:
    VMJump L_0289

L_01DD:
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_027B
    // "Wow, what a Trainer![f000]븁\u0000\nYou understand and trust your Pokémon.\nThat's why you got this result!"
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge3_Text_WowWhatTrainerUnderstand, 0, 0
    MessageWaitAdvance
    // "I have a favor to ask\nof such a wonderful Trainer![f000]븁\u0000\nI'm planning to bake bread\nwith tons of Honey![f000]븁\u0000\nWould you show me a Pokémon\nwith the Honey Gather Ability?"
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge3_Text_HaveFavorAskSuch, 0, 0
    VMCall L_028F
    VMStackPush 0x8023
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0271
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 0, VillageBridge3_Movement_BakerChris_Baker
    ActorCommandWait
    // "This [f000]ā\u0001\u0000\nwill gather Honey![f000]븁\u0000\nThank you!\nThis gift is a token of my gratitude![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge3_Text_WillGatherHoneyThank_2, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 157
    WorkSet 0x8001, 3
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "This bread will have tons of Honey.\nI'll call it Honey Bread![f000]븁\u0000\nI want to bake it soon, but I'm busy\nmaking Village Sandwiches."
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge3_Text_BreadWillHaveTons, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_VILLAGE_BRIDGE_3_BAKER_CHRIS_STEP_2
    VMJump L_0275

L_0271:
    LastKeyWait
    MessageWindowCloseAll

L_0275:
    VMJump L_0289

L_027B:
    // "Wow, what a Trainer![f000]븁\u0000\nYou understand and trust your Pokémon.\nThat's why you got this result!"
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge3_Text_WowWhatTrainerUnderstand, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0289:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_028F:
    PokemonPartyGetCount 0x8020, 0

L_0295:
    VMStackPush 0x8020
    VMStackPush 0x8021
    VMStackCmp CMP_GT
    VMJumpIf CMP_STACK, L_0306
    PokemonPartyGetParam 0x8022, 0x8021, 10
    PokemonPartyIsEgg 0x8024, 0x8021
    VMStackPush 0x8022
    VMStackPushConst 118
    VMStackCmp CMP_EQ
    VMStackPush 0x8024
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush 0x8023
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_02FA
    PokemonPartyGetSpecies 0x8026, 0x8021
    WordSetPokemonSpecies 0, 0x8026
    WorkSetConst 0x8023, 1

L_02FA:
    WorkAdd 0x8021, 1
    VMJump L_0295

L_0306:
    VMReturn

VillageBridge3_Npc_Backer:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I'm totally hooked on Village Sandwiches![f000]븁\u0000\nI come here every day to eat them!"
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge3_Text_ImTotallyHookedVillage, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VillageBridge3_Npc_Kid:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Pokémon make the most adorable\nfaces when they bite into sandwiches!"
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge3_Text_PokemonMakeMostAdorable, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VillageBridge3_Npc_Lass:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I'm so happy to be able to eat\nwith my Pokémon."
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge3_Text_ImHappyAbleEat, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VillageBridge3_Npc_PokemonCry_2:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 572, 0
    // "Myu myuweee."
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge3_Text_MyuMyuweee, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VillageBridge3_Npc_PokemonCry:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 504, 0
    // "Skwee weep..."
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge3_Text_SkweeWeep, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VillageBridge3_Npc_PokemonCry_3:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 552, 0
    // "Kroooko!"
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge3_Text_Kroooko, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VillageBridge3_Movement_BakerChris_Baker:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
