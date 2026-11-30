#include "asm/field_script.inc"
#include "text/script/route_3.h"

    ScriptEntry Route3_Sign_Route3
    ScriptEntry Route3_Sign_DayCare
    ScriptEntry Route3_Sign_TrainerTips
    ScriptEntry Route3_Trigger_CallOut
    ScriptEntry Route3_Npc_NurseryAide
    ScriptEntry Route3_Npc_TwinsA
    ScriptEntry Route3_Npc_TwinsEgg
    ScriptEntry Route3_Npc_Model8A
    ScriptEntry Route3_Npc_Model8Bicycle
    ScriptEntry Route3_Npc_SchoolKidHabitat
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0

Route3_Trigger_CallOut:
    ActorsPauseAll
    ActorCommandExec 0, Route3_Movement_CallOut_Artist
    ActorCommandWait
    WordSetPlayerName 0
    TrainerCardGetSex 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0073
    // "Heeey, [f000]Ā\u0001\u0000!\nCome here![f000]븁\u0000"
    InfoMessage Route3_Text_HeeeyComeHere, 1
    VMJump L_0078

L_0073:
    // "Heeey, [f000]Ā\u0001\u0000!\nCome here![f000]븁\u0000"
    InfoMessage Route3_Text_HeeeyComeHere_2, 1

L_0078:
    MessageWindowCloseAll
    ActorCommandExec 255, Route3_Movement_CallOut_Player
    ActorCommandWait
    WorkSetConst EVENT_WORK_ROUTE_3_CALL_OUT_STATE, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route3_Movement_CallOut_Artist:
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

Route3_Movement_CallOut_Player:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

Route3_Sign_Route3:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Route 3"
    MessagePlaceSign Route3_Text_Route3, 3
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route3_Sign_DayCare:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Pokémon Day Care\nWe Take Care of Your Precious Pokémon"
    MessagePlaceSign Route3_Text_PokemonDayCareWe, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route3_Sign_TrainerTips:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Trainer Tips!\n[f000]븁\u0000\nTap the yellow button at the top of a\nPC Box to switch to Group Move mode.[f000]븁\u0000\nIt lets you move groups\nof Pokémon in your PC Boxes."
    MessagePlaceSign Route3_Text_TrainerTipsTapYellow, 0
    MessagePlaceSignClose
    FlagSet EVENT_FLAG_READ_TRAINER_TIPS_ROUTE_3
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route3_Npc_NurseryAide:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "My Pokémon have been with me\nsince I was little![f000]븁\u0000\nThey are always just\nraring to battle!"
    ParentActorMessage MSGFILE_SCRIPT, Route3_Text_PokemonHaveBeenSince, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route3_Npc_TwinsA:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "You know how many people use\nProtect or Detect in Double Battles?[f000]븀\u0000\nThat's the time to use Feint!"
    ParentActorMessage MSGFILE_SCRIPT, Route3_Text_KnowHowManyPeople, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route3_Npc_TwinsEgg:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Pokémon Trainer!\nDo you have a Pokémon Egg?"
    ParentActorMessage MSGFILE_SCRIPT, Route3_Text_PokemonTrainerHavePokemon, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0194
    PokemonPartyGetCount 0x8023, 3
    VMStackPush 0x8023
    VMStackPushConst 0
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_0180
    // "Wow! It's a Pokémon Egg!\nIt feels sort of warm![f000]븀\u0000\nA Pokémon will hatch from this, right?"
    ParentActorMessage MSGFILE_SCRIPT, Route3_Text_WowItsPokemonEgg, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_018E

L_0180:
    // "Teacher says that\nlies lead to a life of crime!"
    ParentActorMessage MSGFILE_SCRIPT, Route3_Text_TeacherSaysLiesLead, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_018E:
    VMJump L_01A2

L_0194:
    // "Aww...[f000]븁\u0000\nThe old guy next door said he didn't\nknow when they'd find another Egg...[f000]븁\u0000\nBut I really want to see one!"
    ParentActorMessage MSGFILE_SCRIPT, Route3_Text_AwwOldGuyNext, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_01A2:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route3_Npc_Model8A:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Sometimes they let my big brother\nplay together with Pokémon, too!"
    ParentActorMessage MSGFILE_SCRIPT, Route3_Text_SometimesTheyLetBig, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route3_Npc_Model8Bicycle:
    ActorsPauseAll
    PlayerGetExState 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01F7
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Go! Go! People who ride Bicycles\nare so cool!"
    ParentActorMessage MSGFILE_SCRIPT, Route3_Text_GoGoPeopleWho, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_020B

L_01F7:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Don't you have a Bicycle?\nCan you even ride one?"
    ParentActorMessage MSGFILE_SCRIPT, Route3_Text_DontHaveBicycleCan, 0, 0
    LastKeyWait
    ActorMessageClose

L_020B:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route3_Npc_SchoolKidHabitat:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_ROUTE_3_TALKED_TO_HABITAT_SCHOOL_KID
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02F1
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Hey! Come on!\nShow me your Habitat List![f000]븁\u0000\nI want to see all of Route 3's Pokémon!\nThe ones in the tall grass, the ones[f000]븀\u0000\nyou fish for, and the ones on the water![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, Route3_Text_HeyComeShowHabitat, 0, 0
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8026, 0
    PokemonDexCheckHabitatList 321, 0, 0, 0x8024
    PokemonDexCheckHabitatList 321, 1, 0, 0x8025
    PokemonDexCheckHabitatList 321, 2, 0, 0x8026
    VMStackPush 0x8024
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush 0x8025
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush 0x8026
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_02DD
    // "Oh... Really?[f000]븁\u0000\nI never knew there were this\nmany Pokémon on Route 3![f000]븁\u0000\nPokémon Trainer, that's amazing!\nI'm so moved, I'll give you this![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, Route3_Text_OhReallyNeverKnew, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 7
    WorkSet 0x8001, 5
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    FlagSet EVENT_FLAG_ROUTE_3_TALKED_TO_HABITAT_SCHOOL_KID
    // "Pokémon Trainers sure\nare good at meeting Pokémon."
    ParentActorMessage MSGFILE_SCRIPT, Route3_Text_PokemonTrainersSureGood, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_02EB

L_02DD:
    // "If you fill up the Habitat List,\nI'd like you to tell me![f000]븁\u0000\nI want to see all of Route 3's Pokémon!\nThe ones in the tall grass, the ones[f000]븀\u0000\nyou fish for, and the ones on the water.[f000]븀\u0000\nGot it?"
    ParentActorMessage MSGFILE_SCRIPT, Route3_Text_IfFillUpHabitat, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_02EB:
    VMJump L_0305

L_02F1:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Pokémon Trainers sure\nare good at meeting Pokémon."
    ParentActorMessage MSGFILE_SCRIPT, Route3_Text_PokemonTrainersSureGood, 0, 0
    LastKeyWait
    ActorMessageClose

L_0305:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
