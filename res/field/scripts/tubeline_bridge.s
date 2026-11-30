#include "asm/field_script.inc"
#include "text/script/tubeline_bridge.h"

    ScriptEntry TubelineBridge_Init_Position
    ScriptEntry TubelineBridge_Init_Load
    ScriptEntry TubelineBridge_Init_Setup
    ScriptEntry TubelineBridge_Npc_BridgeFan
    ScriptEntry TubelineBridge_Npc_NoiseStudy
    ScriptEntry TubelineBridge_Npc_BattleGirl
    ScriptEntry TubelineBridge_Npc_Biker
    ScriptEntry TubelineBridge_Npc_ThirstyRunner
    ScriptEntriesEnd

TubelineBridge_Init_Setup:
    VMHalt

TubelineBridge_Init_Position:
    VMHalt

TubelineBridge_Init_Load:
    VMHalt
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

TubelineBridge_Npc_BridgeFan:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "This Tubeline Bridge was No. 1\nin the bridge rankings in Unova.[f000]븀\u0000\nThat means it's the sturdiest!"
    ActorMessage MSGFILE_SCRIPT, TubelineBridge_Text_TubelineBridgeNo1, 0, 1, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

TubelineBridge_Npc_NoiseStudy:
    ActorsPauseAll
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush EVENT_WORK_TUBELINE_BRIDGE_NOISE_STUDY_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_LOCAL_03
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_OR
    VMJumpIf CMP_STACK, L_021D
    // "Argh! Loud! It's way too noisy![f000]븁\u0000\nIt's all the trains! They never stop![f000]븁\u0000\nWhen the train runs below,\nit's unbearably noisy!"
    ActorMessage MSGFILE_SCRIPT, TubelineBridge_Text_ArghLoudItsWay, 1, 0, 1
    MessageWaitAdvance
    Random EVENT_WORK_LOCAL_02, 4
    VMStackPush EVENT_WORK_LOCAL_02
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00F2
    // "To be more specific...\nThe noise level is about 70 decibels![f000]븁\u0000\nIt's as noisy as the main street\nin Castelia City[f000]븀\u0000\nwhen there are a lot of people!"
    ActorMessage MSGFILE_SCRIPT, TubelineBridge_Text_MoreSpecificNoiseLevel, 1, 0, 1
    MessageWaitAdvance
    VMJump L_0161

L_00F2:
    VMStackPush EVENT_WORK_LOCAL_02
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0119
    // "To be more specific...\nThe noise level is about 80 decibels![f000]븁\u0000\nIt's as noisy as loud people!"
    ActorMessage MSGFILE_SCRIPT, TubelineBridge_Text_MoreSpecificNoiseLevel_2, 1, 0, 1
    MessageWaitAdvance
    VMJump L_0161

L_0119:
    VMStackPush EVENT_WORK_LOCAL_02
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0140
    // "To be more specific...\nThe noise level is about 100 decibels![f000]븁\u0000\nIt's as noisy as the horn of\na truck right next to my ear!"
    ActorMessage MSGFILE_SCRIPT, TubelineBridge_Text_MoreSpecificNoiseLevel_3, 1, 0, 1
    MessageWaitAdvance
    VMJump L_0161

L_0140:
    VMStackPush EVENT_WORK_LOCAL_02
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0161
    // "To be more specific...\nThe noise level is about 120 decibels![f000]븁\u0000\nIt's as noisy as an engine of a plane\nin top gear!"
    ActorMessage MSGFILE_SCRIPT, TubelineBridge_Text_MoreSpecificNoiseLevel_4, 1, 0, 1
    MessageWaitAdvance

L_0161:
    PokemonPartyGetCount 0x8020, 0

L_0167:
    VMStackPush 0x8020
    VMStackPush 0x8021
    VMStackCmp CMP_GT
    VMJumpIf CMP_STACK, L_01D8
    PokemonPartyGetParam 0x8022, 0x8021, 10
    PokemonPartyIsEgg 0x8024, 0x8021
    VMStackPush 0x8022
    VMStackPushConst 43
    VMStackCmp CMP_EQ
    VMStackPush 0x8023
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush 0x8024
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_01CC
    PokemonPartyGetSpecies EVENT_WORK_TUBELINE_BRIDGE_NOISE_STUDY_STATE, 0x8021
    WordSetPokemonSpecies 0, EVENT_WORK_TUBELINE_BRIDGE_NOISE_STUDY_STATE
    WorkSetConst 0x8023, 1

L_01CC:
    WorkAdd 0x8021, 1
    VMJump L_0167

L_01D8:
    VMStackPush 0x8023
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0207
    // "Oh, hey! Hey![f000]븁\u0000\nThat [f000]ā\u0001\u0000's Ability is\nSoundproof, isn't it?[f000]븁\u0000\nGreat! I'll catch my own [f000]ā\u0001\u0000\nand get rid of all this noise![f000]븁\u0000\nWait! What was that? I can't hear you!\nArgh! It's not getting any quieter![f000]븁\u0000\nEven though your [f000]ā\u0001\u0000\nwith the Soundproof Ability[f000]븀\u0000\nis right here, it's still so noisy.[f000]븁\u0000\n...[f000]븁\u0000\nCould it be?\nAm I the one making the most noise?"
    ActorMessage MSGFILE_SCRIPT, TubelineBridge_Text_OhHeyHeyS, 1, 0, 1
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_LOCAL_03, 1
    VMJump L_0217

L_0207:
    // "Argh! So loud! If we just had a Pokémon\nwith the Soundproof Ability, we could[f000]븀\u0000\nmake all this noise go away!"
    ActorMessage MSGFILE_SCRIPT, TubelineBridge_Text_ArghLoudIfWe, 1, 0, 1
    LastKeyWait
    MessageWindowCloseAll

L_0217:
    VMJump L_0230

L_021D:
    WordSetPokemonSpecies 0, EVENT_WORK_TUBELINE_BRIDGE_NOISE_STUDY_STATE
    // "This is what I've discovered.[f000]븁\u0000\nWhen I speak in a low voice,\nI don't mind the train noise.[f000]븁\u0000\nI was the one being noisy, after all...[f000]븁\u0000\nThanks to you and your [f000]ā\u0001\u0000,\nnow I know. Thank you."
    ParentActorMessage MSGFILE_SCRIPT, TubelineBridge_Text_WhatIveDiscoveredWhen, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0230:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

TubelineBridge_Npc_BattleGirl:
    ActorsPauseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    VMStackPush 0x8002
    VMStackPush 0x8003
    VMStackPush 0x8004
    VMStackPush 0x8005
    VMStackPush 0x8006
    WorkSet 0x8000, 370
    WorkSet 0x8001, 1
    WorkSet 0x8002, 345
    WorkSet 0x8003, 15
    WorkSet 0x8004, 16
    WorkSet 0x8005, 16
    RTGetTextFile 0x8006
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpaceFlag)
    VMStackPop 0x8006
    VMStackPop 0x8005
    VMStackPop 0x8004
    VMStackPop 0x8003
    VMStackPop 0x8002
    VMStackPop 0x8001
    VMStackPop 0x8000
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

TubelineBridge_Npc_Biker:
    ActorsPauseAll
    MemoryLinkIsPlayerLinked 0, EVENT_WORK_LOCAL_0F
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 1
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_02DD
    WordSetMemoryLinkPlayerName 0, 1
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "We were riding our motorbikes\nto our hearts' content...[f000]븁\u0000\nWe believed we could\nride forever and ever...[f000]븁\u0000\nYes, it's an infinite,\nlimitless, breakneck road...[f000]븁\u0000\nWith the breakneck team, Black Empoleon![f000]븁\u0000\nBack when I had a one-on-one\nbattle with [f000]Ā\u0001\u0001...[f000]븀\u0000\nthat was our golden age.[f000]븁\u0000\nIt was the age of gold."
    ParentActorMessage MSGFILE_SCRIPT, TubelineBridge_Text_WeWereRidingOur, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_02F1

L_02DD:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "We were riding our motorbikes\nto our hearts' content...[f000]븁\u0000\nWe believed we could\nride forever and ever...[f000]븁\u0000\nYes, it's an infinite,\nlimitless, breakneck road...[f000]븁\u0000\nWith the breakneck team, Black Empoleon![f000]븁\u0000\nBack when I had a one-on-one\nbattle with the Trainer...[f000]븀\u0000\nthat was our golden age.[f000]븁\u0000\nIt was the age of gold."
    ParentActorMessage MSGFILE_SCRIPT, TubelineBridge_Text_WeWereRidingOur_2, 0, 0
    LastKeyWait
    ActorMessageClose

L_02F1:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

TubelineBridge_Npc_ThirstyRunner:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush EVENT_WORK_THIRSTY_NPC_FRESH_WATER_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03DF
    // "[f000]븉\u0001\u0002Oh... Oh...\nSo...thirsty...[f000]븁\u0000\nI met you on\nthe Driftveil Drawbridge...[f000]븁\u0000\nG-g-give me...\nFresh Water...?[f000]븉\u0001\u0000"
    ParentActorMessage MSGFILE_SCRIPT, TubelineBridge_Text_OhOhThirstyMet, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03CB
    ItemSub ITEM_FRESH_WATER, 1, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03B7
    MessageWindowCloseAll
    SEPlay SEQ_SE_ARDEMO_01
    SEWait
    // "Refreshed!![f000]븁\u0000\nI'm 100% rehydrated!\nI feel better now! Thank you![f000]븁\u0000\nI'll dash to the next bridge!"
    ParentActorMessage MSGFILE_SCRIPT, TubelineBridge_Text_RefreshedIm100Rehydrated, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    PlayerGetDirection 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0389
    ActorCommandExec 3, TubelineBridge_Movement_ThirstyRunner_BackersM_1
    VMJump L_0391

L_0389:
    ActorCommandExec 3, TubelineBridge_Movement_ThirstyRunner_BackersM_2

L_0391:
    VMSleep 20
    ActorCommandExec 255, TubelineBridge_Movement_ThirstyRunner_Player
    ActorCommandWait
    ActorDelete 3
    WorkSetConst EVENT_WORK_THIRSTY_NPC_FRESH_WATER_STATE, 3
    FlagSet EVENT_FLAG_TUBELINE_BRIDGE_HIDE_THIRSTY_RUNNER
    FlagReset EVENT_FLAG_VILLAGE_BRIDGE_HIDE_THIRSTY_RUNNER
    VMJump L_03C5

L_03B7:
    // "[f000]븉\u0001\u0002But... You don't have Fresh Water...\nI appreciate the thought, though...[f000]븉\u0001\u0000"
    ParentActorMessage MSGFILE_SCRIPT, TubelineBridge_Text_ButDontHaveFresh, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_03C5:
    VMJump L_03D9

L_03CB:
    // "[f000]븉\u0001\u0002Thank...[f000]븁\u0000\nWhat?\nOh...[f000]븁\u0000\nWithout Fresh Water...\nI can't run on bridges anymore.[f000]븉\u0001\u0000"
    ParentActorMessage MSGFILE_SCRIPT, TubelineBridge_Text_ThankWhatOhWithout, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_03D9:
    VMJump L_0400

L_03DF:
    VMStackPush EVENT_WORK_THIRSTY_NPC_FRESH_WATER_STATE
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0400
    // "Refreshed!![f000]븁\u0000\nI'm 100% rehydrated!\nI feel better now! Thank you![f000]븁\u0000\nI'll dash to the next bridge!"
    ParentActorMessage MSGFILE_SCRIPT, TubelineBridge_Text_RefreshedIm100Rehydrated, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0400:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

TubelineBridge_Movement_ThirstyRunner_BackersM_1:
    Move MOVEMENT_STAY_WALK_RIGHT_4F, 4
    Move MOVEMENT_WALK_RIGHT_4F, 1
    Move MOVEMENT_WALK_UP_4F, 8
    Move MOVEMENT_WALK_UP_2F, 25
    MoveEnd

TubelineBridge_Movement_ThirstyRunner_BackersM_2:
    Move MOVEMENT_STAY_WALK_UP_4F, 4
    Move MOVEMENT_WALK_UP_4F, 8
    Move MOVEMENT_WALK_UP_2F, 25
    MoveEnd

TubelineBridge_Movement_ThirstyRunner_Player:
    Move MOVEMENT_FACE_UP, 1
    MoveEnd
