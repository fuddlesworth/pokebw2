#include "asm/field_script.inc"
#include "text/script/driftveil_drawbridge.h"

    ScriptEntry DriftveilDrawbridge_Npc_PokefanFunfestMission
    ScriptEntry DriftveilDrawbridge_Npc_BackersF
    ScriptEntry DriftveilDrawbridge_Npc_Youngster
    ScriptEntry DriftveilDrawbridge_Npc_BackersMFreshWater
    ScriptEntriesEnd

DriftveilDrawbridge_Npc_PokefanFunfestMission:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_FUNFEST_MISSION_POKEFAN_DRIFTVEIL_DRAWBRIDGE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_005C
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Sometimes, above the bridge, you can\nsee the shadows of bird Pokémon, right?[f000]븁\u0000\nTheir feathers drift to the ground here![f000]븁\u0000\nAnd when you try to pick them up,\noccasionally you'll run into a Pokémon."
    ParentActorMessage MSGFILE_SCRIPT, DriftveilDrawbridge_Text_SometimesAboveBridgeCan, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    WordSetFunfestMission 0, 14, 0
    SEPlay SEQ_SE_FLD_133
    // "The Funfest Mission\n“[f000]ŀ\u0001\u0000\"[f000]븀\u0000\nhas been added to the Entralink!"
    SystemMessage DriftveilDrawbridge_Text_FunfestMissionHasBeen, 0
    SEWait
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_FUNFEST_MISSION_POKEFAN_DRIFTVEIL_DRAWBRIDGE
    VMJump L_0070

L_005C:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Sometimes, above the bridge, you can\nsee the shadows of bird Pokémon, right?[f000]븁\u0000\nTheir feathers drift to the ground here![f000]븁\u0000\nAnd when you try to pick them up,\noccasionally you'll run into a Pokémon."
    ParentActorMessage MSGFILE_SCRIPT, DriftveilDrawbridge_Text_SometimesAboveBridgeCan, 0, 0
    LastKeyWait
    ActorMessageClose

L_0070:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilDrawbridge_Npc_BackersF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Driftveil City is famous for this\ndrawbridge, the PWT, and of course,[f000]븀\u0000\nthe heartbreaker, Charles."
    ParentActorMessage MSGFILE_SCRIPT, DriftveilDrawbridge_Text_DriftveilCityFamousDrawbridge, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilDrawbridge_Npc_Youngster:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_DRIFTVEIL_DRAWBRIDGE_TALKED_TO_YOUNGSTER
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00C1
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I wonder if the people who made\nthis drawbridge were with Charizard."
    ParentActorMessage MSGFILE_SCRIPT, DriftveilDrawbridge_Text_WonderIfPeopleWho, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_014A

L_00C1:
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    PokemonPartyFindBySpecies 6, 0x8020, 0x8021
    VMStackPush 0x8020
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0102
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The Driftveil Drawbridge...\nIt's also known as the Charizard Bridge![f000]븁\u0000\nBecause the raised drawbridge looks like\nthe Pokémon called Charizard.[f000]븁\u0000\n...But, I've never seen Charizard,\nso I don't know..."
    ParentActorMessage MSGFILE_SCRIPT, DriftveilDrawbridge_Text_DriftveilDrawbridgeItsAlso, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_014A

L_0102:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The Driftveil Drawbridge...\nIt's also known as the Charizard Bridge![f000]븁\u0000\nBecause the raised drawbridge looks like\nthe Pokémon called Charizard.[f000]븁\u0000\n...But, I've never seen Charizard,\nso I don't know...[f000]븁\u0000\n...What?!\nAre you with Charizard?[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilDrawbridge_Text_DriftveilDrawbridgeItsAlso_2, 0, 0
    MessageWindowCloseAll
    VMCall L_0150
    // "Wow! Awesome!\nYeah, I think it looks like Charizard.[f000]븁\u0000\nThanks! As a token of my appreciation,\nplease accept this![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilDrawbridge_Text_WowAwesomeYeahThink, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 36
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    FlagSet EVENT_FLAG_DRIFTVEIL_DRAWBRIDGE_TALKED_TO_YOUNGSTER

L_014A:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_0150:
    WorkSetConst 0x8022, 0
    PlayerGetDirection 0x8022
    WorkCmpConst 0x8022, 0
    VMJumpIf CMP_EQ, L_016D
    VMJump L_017B

L_016D:
    ActorCommandExec 2, DriftveilDrawbridge_Movement_Youngster_Youngster_1
    VMJump L_01DE

L_017B:
    WorkCmpConst 0x8022, 3
    VMJumpIf CMP_EQ, L_018E
    VMJump L_019C

L_018E:
    ActorCommandExec 2, DriftveilDrawbridge_Movement_Youngster_Youngster_2
    VMJump L_01DE

L_019C:
    WorkCmpConst 0x8022, 2
    VMJumpIf CMP_EQ, L_01AF
    VMJump L_01BD

L_01AF:
    ActorCommandExec 2, DriftveilDrawbridge_Movement_Youngster_Youngster_3
    VMJump L_01DE

L_01BD:
    WorkCmpConst 0x8022, 1
    VMJumpIf CMP_EQ, L_01D0
    VMJump L_01DE

L_01D0:
    ActorCommandExec 2, DriftveilDrawbridge_Movement_Youngster_Youngster_4
    VMJump L_01DE

L_01DE:
    ActorCommandWait
    WorkSetConst 0x8022, 0
    VMReturn

DriftveilDrawbridge_Npc_BackersMFreshWater:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush EVENT_WORK_THIRSTY_NPC_FRESH_WATER_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02D0
    // "[f000]븉\u0001\u0002Panting... Panting...\nI'm...thirsty...[f000]븁\u0000\nI met you on the Skyarrow Bridge...[f000]븁\u0000\nG-g-give me...\nFresh Water...?[f000]븉\u0001\u0000"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilDrawbridge_Text_PantingPantingImThirsty, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02BC
    ItemSub ITEM_FRESH_WATER, 1, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02A8
    MessageWindowCloseAll
    SEPlay SEQ_SE_ARDEMO_01
    SEWait
    // "Refreshed!![f000]븁\u0000\nI'm 100% rehydrated!\nI feel better now! Thank you![f000]븁\u0000\nI'll dash to the next bridge!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilDrawbridge_Text_RefreshedIm100Rehydrated, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    PlayerGetDirection 0x8010
    VMStackPush 0x8010
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_027A
    ActorCommandExec 3, DriftveilDrawbridge_Movement_BackersMFreshWater_BackersM_1
    VMJump L_0282

L_027A:
    ActorCommandExec 3, DriftveilDrawbridge_Movement_BackersMFreshWater_BackersM_2

L_0282:
    VMSleep 20
    ActorCommandExec 255, DriftveilDrawbridge_Movement_BackersMFreshWater_Player
    ActorCommandWait
    ActorDelete 3
    WorkSetConst EVENT_WORK_THIRSTY_NPC_FRESH_WATER_STATE, 2
    FlagSet EVENT_FLAG_DRIFTVEIL_DRAWBRIDGE_HIDE_THIRSTY_RUNNER
    FlagReset EVENT_FLAG_TUBELINE_BRIDGE_HIDE_THIRSTY_RUNNER
    VMJump L_02B6

L_02A8:
    // "[f000]븉\u0001\u0002But... You don't have Fresh Water...\nI appreciate the thought, though...[f000]븉\u0001\u0000"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilDrawbridge_Text_ButDontHaveFresh, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_02B6:
    VMJump L_02CA

L_02BC:
    // "[f000]븉\u0001\u0002Thank...[f000]븁\u0000\nWhat?\nOh...[f000]븁\u0000\nWithout Fresh Water...\nI can't run on bridges anymore.[f000]븉\u0001\u0000"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilDrawbridge_Text_ThankWhatOhWithout, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_02CA:
    VMJump L_02F1

L_02D0:
    VMStackPush EVENT_WORK_THIRSTY_NPC_FRESH_WATER_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02F1
    // "Refreshed!![f000]븁\u0000\nI'm 100% rehydrated!\nI feel better now! Thank you![f000]븁\u0000\nI'll dash to the next bridge!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilDrawbridge_Text_RefreshedIm100Rehydrated, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_02F1:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

DriftveilDrawbridge_Movement_BackersMFreshWater_BackersM_1:
    Move MOVEMENT_STAY_WALK_UP_4F, 4
    Move MOVEMENT_WALK_UP_4F, 1
    Move MOVEMENT_WALK_LEFT_4F, 10
    MoveEnd

DriftveilDrawbridge_Movement_BackersMFreshWater_BackersM_2:
    Move MOVEMENT_STAY_WALK_LEFT_4F, 4
    Move MOVEMENT_WALK_LEFT_4F, 10
    MoveEnd

DriftveilDrawbridge_Movement_BackersMFreshWater_Player:
    Move MOVEMENT_FACE_LEFT, 1
    MoveEnd

DriftveilDrawbridge_Movement_Youngster_Youngster_1:
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

DriftveilDrawbridge_Movement_Youngster_Youngster_2:
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

DriftveilDrawbridge_Movement_Youngster_Youngster_3:
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

DriftveilDrawbridge_Movement_Youngster_Youngster_4:
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
