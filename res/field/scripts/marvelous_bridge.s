#include "asm/field_script.inc"
#include "text/script/marvelous_bridge.h"

    ScriptEntry MarvelousBridge_Init_Setup
    ScriptEntry MarvelousBridge_Npc_MagikarpSeller
    ScriptEntry MarvelousBridge_Npc_ThirstyBackersM
    ScriptEntry MarvelousBridge_Trigger_CresseliaAppears
    ScriptEntry MarvelousBridge_Npc_CresseliaBattle
    ScriptEntry MarvelousBridge_Init_RemoveNpc
    ScriptEntry MarvelousBridge_Npc_BackersM
    ScriptEntry MarvelousBridge_Trigger_RemoveBackersM
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

MarvelousBridge_Init_Setup:
    VMStackPushFlag EVENT_FLAG_MARVELOUS_BRIDGE_HIDE_CRESSELIA
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_MARVELOUS_BRIDGE_CRESSELIA_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0061
    FlagSet EVENT_FLAG_MARVELOUS_BRIDGE_HIDE_CRESSELIA
    WorkSetConst EVENT_WORK_MARVELOUS_BRIDGE_CRESSELIA_STATE, 1

L_0061:
    FlagSet EVENT_FLAG_MARVELOUS_BRIDGE_HIDE_LASS_ACTOR
    WorkSetConst EVENT_WORK_MARVELOUS_BRIDGE_REMOVE_BACKERS_STATE, 0
    VMStackPushFlag EVENT_FLAG_MARVELOUS_BRIDGE_CRESSELIA_BATTLE_DONE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00A9
    Random 0x8010, 100
    DebugPrint 0x8010
    VMStackPush 0x8010
    VMStackPushConst 20
    VMStackCmp CMP_LT
    VMJumpIf CMP_STACK, L_00A9
    FlagReset EVENT_FLAG_MARVELOUS_BRIDGE_REMOVED_BACKERS
    FlagReset EVENT_FLAG_MARVELOUS_BRIDGE_HIDE_LASS_ACTOR
    WorkSetConst EVENT_WORK_MARVELOUS_BRIDGE_REMOVE_BACKERS_STATE, 1

L_00A9:
    VMHalt

MarvelousBridge_Init_RemoveNpc:
    VMStackPushFlag EVENT_FLAG_MARVELOUS_BRIDGE_HIDE_LASS_ACTOR
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00C4
    VMCall L_00C6

L_00C4:
    VMHalt

L_00C6:
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0
    PlayerGetGPosition 0x8023, 0x8024
    VMStackPush 0x8023
    VMStackPushConst 147
    VMStackCmp CMP_EQ
    VMStackPush 0x8024
    VMStackPushConst 36
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0107
    VMCall L_016D
    VMJump L_015F

L_0107:
    VMStackPush 0x8023
    VMStackPushConst 148
    VMStackCmp CMP_EQ
    VMStackPush 0x8024
    VMStackPushConst 35
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0136
    VMCall L_016D
    VMJump L_015F

L_0136:
    VMStackPush 0x8023
    VMStackPushConst 149
    VMStackCmp CMP_EQ
    VMStackPush 0x8024
    VMStackPushConst 36
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_015F
    VMCall L_016D

L_015F:
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8023, 0
    VMReturn

L_016D:
    ActorDelete 3
    FlagSet EVENT_FLAG_MARVELOUS_BRIDGE_HIDE_LASS_ACTOR
    WorkSetConst EVENT_WORK_MARVELOUS_BRIDGE_REMOVE_BACKERS_STATE, 0
    VMReturn

MarvelousBridge_Npc_MagikarpSeller:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_MARVELOUS_BRIDGE_BOUGHT_MAGIKARP
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_019E
    VMCall L_01B8
    VMJump L_01B2

L_019E:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Man: Oh, yeah...\nReturns not accepted, got that?"
    ParentActorMessage MSGFILE_SCRIPT, MarvelousBridge_Text_ManOhYeahReturns, 0, 0
    LastKeyWait
    ActorMessageClose

L_01B2:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_01B8:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Man: Son!\nI have a deal for YOU! And for you alone.[f000]븁\u0000\nHere's your chance. I will sell you the\nsecret Pokémon Magikarp...[f000]븀\u0000\nFor an unbelievable $500![f000]븁\u0000\nHow about it? Interested?"
    // "Man: Miss!\nI have a deal for YOU! And for you alone.[f000]븁\u0000\nHere's your chance. I will sell you the\nsecret Pokémon Magikarp...[f000]븀\u0000\nFor an unbelievable $500![f000]븁\u0000\nHow about it? Interested?"
    ActorMessageGendered 1024, MarvelousBridge_Text_ManSonHaveDeal, MarvelousBridge_Text_ManMissHaveDeal, 0, 2, 0
    MoneyWindowDisplay 31, 1
    WorkSetConst 0x8025, 0
    YesNoWindow 0x8025
    VMStackPush 0x8025
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02F7
    WorkSetConst 0x8026, 0
    PokemonPartyGetCount 0x8026, 0
    WorkSetConst 0x8027, 0
    MoneyCheck 0x8027, 500
    VMStackPush 0x8027
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0232
    MoneyWindowClose
    // "Looks like you don't have enough money."
    ActorMessage MSGFILE_SCRIPT, MarvelousBridge_Text_LooksLikeDontHave, 0, 2, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_02D9

L_0232:
    VMStackPush 0x8026
    VMStackPushConst 6
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_025D
    MoneyWindowClose
    // "You have no room in your party!"
    ActorMessage MSGFILE_SCRIPT, MarvelousBridge_Text_HaveNoRoomParty, 0, 2, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_02D9

L_025D:
    ActorMessageClose
    WordSetPlayerName 0
    MEPlay SEQ_ME_POKEGET
    MoneySub 500
    MoneyWindowUpdate
    // "[f000]Ā\u0001\u0000 bought the Magikarp\nfor $500."
    SystemMessage MarvelousBridge_Text_BoughtMagikarp500, 2
    MEWait
    MessageWaitAdvance
    MessageWindowCloseAll
    MoneyWindowClose
    PokemonPartyAdd 0x8010, 129, 0, 5
    PokemonPartySetIV 0x8026, 73, 31
    // "Would you like to give a\nnickname to this Magikarp?"
    SystemMessage MarvelousBridge_Text_WouldLikeGiveNickname, 2
    WorkSetConst 0x8028, 0
    YesNoWindow 0x8028
    SystemMessageClose
    VMStackPush 0x8028
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02C5
    WorkSetConst 0x8029, 0
    CallPokemonNameInput 0x8029, 0x8026, 1
    VMJump L_02C5

L_02C5:
    // "Man: Oh, yeah...\nReturns not accepted, got that?"
    ActorMessage MSGFILE_SCRIPT, MarvelousBridge_Text_ManOhYeahReturns, 0, 2, 0
    LastKeyWait
    ActorMessageClose
    FlagSet EVENT_FLAG_MARVELOUS_BRIDGE_BOUGHT_MAGIKARP

L_02D9:
    WorkSetConst 0x8029, 0
    WorkSetConst 0x8028, 0
    WorkSetConst 0x8027, 0
    WorkSetConst 0x8026, 0
    VMJump L_0309

L_02F7:
    MoneyWindowClose
    // "Oh, that's too bad..."
    ActorMessage MSGFILE_SCRIPT, MarvelousBridge_Text_OhThatsTooBad, 0, 2, 0
    LastKeyWait
    ActorMessageClose

L_0309:
    VMReturn

MarvelousBridge_Npc_ThirstyBackersM:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush EVENT_WORK_THIRSTY_NPC_FRESH_WATER_STATE
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03F3
    // "[f000]븉\u0001\u0002Oh... Oh...\nSo...thirsty...[f000]븁\u0000\nI met you on Village Bridge...[f000]븁\u0000\nG-g-give me...\nFresh Water...?[f000]븉\u0001\u0000"
    ParentActorMessage MSGFILE_SCRIPT, MarvelousBridge_Text_OhOhThirstyMet, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03DF
    ItemSub ITEM_FRESH_WATER, 1, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03CB
    MessageWindowCloseAll
    SEPlay SEQ_SE_ARDEMO_01
    SEWait
    // "Refreshed!![f000]븁\u0000\nI'm 100% rehydrated!\nI feel better now! Thank you![f000]븁\u0000\nI'll dash to the next bridge...\nNo, I'll leave for the Marine Tube!"
    ParentActorMessage MSGFILE_SCRIPT, MarvelousBridge_Text_RefreshedIm100Rehydrated, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    PlayerGetDirection 0x8010
    VMStackPush 0x8010
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_039D
    ActorCommandExec 1, MarvelousBridge_Movement_ThirstyBackersM_BackersM_1
    VMJump L_03A5

L_039D:
    ActorCommandExec 1, MarvelousBridge_Movement_ThirstyBackersM_BackersM_2

L_03A5:
    VMSleep 20
    ActorCommandExec 255, MarvelousBridge_Movement_ThirstyBackersM_Player
    ActorCommandWait
    ActorDelete 1
    WorkSetConst EVENT_WORK_THIRSTY_NPC_FRESH_WATER_STATE, 5
    FlagSet EVENT_FLAG_MARVELOUS_BRIDGE_HIDE_THIRSTY_RUNNER
    FlagReset EVENT_FLAG_MARINE_TUBE_HIDE_THIRSTY_RUNNER
    VMJump L_03D9

L_03CB:
    // "[f000]븉\u0001\u0002But... You don't have Fresh Water...\nI appreciate the thought, though...[f000]븉\u0001\u0000"
    ParentActorMessage MSGFILE_SCRIPT, MarvelousBridge_Text_ButDontHaveFresh, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_03D9:
    VMJump L_03ED

L_03DF:
    // "[f000]븉\u0001\u0002Thank...[f000]븁\u0000\nWhat?\nOh...[f000]븁\u0000\nWithout Fresh Water...\nI can't run on bridges anymore.[f000]븉\u0001\u0000"
    ParentActorMessage MSGFILE_SCRIPT, MarvelousBridge_Text_ThankWhatOhWithout, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_03ED:
    VMJump L_0414

L_03F3:
    VMStackPush EVENT_WORK_THIRSTY_NPC_FRESH_WATER_STATE
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0414
    // "Refreshed!![f000]븁\u0000\nI'm 100% rehydrated!\nI feel better now! Thank you![f000]븁\u0000\nI'll dash to the next bridge...\nNo, I'll leave for the Marine Tube!"
    ParentActorMessage MSGFILE_SCRIPT, MarvelousBridge_Text_RefreshedIm100Rehydrated, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0414:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

MarvelousBridge_Movement_ThirstyBackersM_BackersM_1:
    Move MOVEMENT_STAY_WALK_DOWN_4F, 4
    Move MOVEMENT_WALK_DOWN_4F, 1
    Move MOVEMENT_WALK_RIGHT_4F, 5
    Move MOVEMENT_WALK_RIGHT_2F, 8
    MoveEnd

MarvelousBridge_Movement_ThirstyBackersM_BackersM_2:
    Move MOVEMENT_STAY_WALK_RIGHT_4F, 4
    Move MOVEMENT_WALK_RIGHT_4F, 5
    Move MOVEMENT_WALK_RIGHT_2F, 8
    MoveEnd

MarvelousBridge_Movement_ThirstyBackersM_Player:
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

MarvelousBridge_Trigger_CresseliaAppears:
    ActorsPauseAll
    // "The Lunar Wing started shining!\nDo you want to hold it up high?"
    SystemMessage MarvelousBridge_Text_LunarWingStartedShining, 2
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_04F6
    MessageWindowCloseAll
    FlagReset EVENT_FLAG_MARVELOUS_BRIDGE_HIDE_CRESSELIA
    WorkSetConst EVENT_WORK_MARVELOUS_BRIDGE_CRESSELIA_STATE, 2
    ActorCommandExec 255, MarvelousBridge_Movement_CresseliaAppears_Player_1
    ActorCommandWait
    ActorCommandExec 255, MarvelousBridge_Movement_CresseliaAppears_Player_2
    ActorCommandWait
    VMSleep 30
    PVPlay 488, 0
    // "Lunaaan..."
    InfoMessage MarvelousBridge_Text_Lunaaan, 1
    PVWait
    MessageWaitAdvance
    InfoMessageClose
    ActorCommandExec 255, MarvelousBridge_Movement_CresseliaAppears_Player_3
    PlayerGetGPosition 0x8021, 0x8022
    ActorAdd 2
    ActorSetGPosition 2, 110, 2, 14, 3
    WorkAdd 0x8021, 2
    ActorMoveLinear 2, 0x8021, 0, 0x8022, 64
    ActorSetGPosition 2, 0x8021, 0, 0x8022, 2
    ActorCommandExec 2, MarvelousBridge_Movement_CresseliaAppears_Npc2
    ActorCommandWait
    ActorCommandExec 255, MarvelousBridge_Movement_CresseliaAppears_Player_4
    ActorCommandWait
    VMSleep 16
    VMJump L_04F8

L_04F6:
    MessageWindowCloseAll

L_04F8:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

MarvelousBridge_Npc_CresseliaBattle:
    ActorsPauseAll
    FlagSet EVENT_FLAG_MARVELOUS_BRIDGE_CRESSELIA_BATTLE_DONE
    WorkSetConst EVENT_WORK_LOCAL_0A, 1
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 488, 0
    // "Lunaaan..."
    ScreamMessage MarvelousBridge_Text_Lunaaan, 2
    PVWait
    MessageWaitAdvance
    InfoMessageClose
    CallWildBattle 488, 68, 1
    WildBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0556
    FlagSet EVENT_FLAG_MARVELOUS_BRIDGE_HIDE_CRESSELIA
    WorkSetConst EVENT_WORK_MARVELOUS_BRIDGE_CRESSELIA_STATE, 3
    ActorDelete 2
    CallWildBattleEnd
    VMJump L_0558

L_0556:
    CallWildLose

L_0558:
    WildBattleGetResult 0x8010
    WorkCmpConst 0x8010, 0
    VMJumpIf CMP_EQ, L_056F
    VMJump L_0579

L_056F:
    FlagSet EVENT_FLAG_MARVELOUS_BRIDGE_CRESSELIA_ENCOUNTERED
    VMJump L_059F

L_0579:
    WorkCmpConst 0x8010, 1
    VMJumpIf CMP_EQ, L_0599
    WorkCmpConst 0x8010, 2
    VMJumpIf CMP_EQ, L_0599
    VMJump L_059F

L_0599:
    VMJump L_059F

L_059F:
    VMStackPushFlag EVENT_FLAG_MARVELOUS_BRIDGE_CRESSELIA_ENCOUNTERED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_05BC
    // "Cresselia disappeared somewhere..."
    SystemMessage MarvelousBridge_Text_CresseliaDisappearedSomewhere, 2
    LastKeyWait
    SystemMessageClose

L_05BC:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

MarvelousBridge_Movement_CresseliaAppears_Player_4:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

MarvelousBridge_Movement_CresseliaAppears_Npc2:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

MarvelousBridge_Movement_CresseliaAppears_Player_3:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

MarvelousBridge_Movement_CresseliaAppears_Player_1:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

MarvelousBridge_Movement_CresseliaAppears_Player_2:
    Move MOVEMENT_WALK_DOWN_16F_FAST_ANIM, 1
    MoveEnd

MarvelousBridge_Trigger_RemoveBackersM:
    ActorsPauseAll
    ActorCommandExec 3, MarvelousBridge_Movement_RemoveBackersM_Lass
    ActorCommandWait
    ActorDelete 3
    ActorCommandExec 4, MarvelousBridge_Movement_RemoveBackersM_BackersM
    ActorCommandWait
    // "Huh... Wha...\nD-did she just disappear?"
    ActorMessage MSGFILE_SCRIPT, MarvelousBridge_Text_HuhWhaDDid, 4, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_MARVELOUS_BRIDGE_REMOVE_BACKERS_STATE, 2
    FlagSet EVENT_FLAG_MARVELOUS_BRIDGE_HIDE_LASS_ACTOR
    FlagSet EVENT_FLAG_MARVELOUS_BRIDGE_REMOVED_BACKERS
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

MarvelousBridge_Movement_RemoveBackersM_Lass:
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_4F, 1
    Move MOVEMENT_CLEAR_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_4F, 1
    Move MOVEMENT_CLEAR_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_4F, 1
    Move MOVEMENT_CLEAR_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_4F, 1
    Move MOVEMENT_CLEAR_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_4F, 1
    Move MOVEMENT_CLEAR_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_4F, 1
    Move MOVEMENT_CLEAR_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_4F, 1
    Move MOVEMENT_CLEAR_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_4F, 1
    Move MOVEMENT_CLEAR_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    MoveEnd

MarvelousBridge_Movement_RemoveBackersM_BackersM:
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

MarvelousBridge_Npc_BackersM:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_MARVELOUS_BRIDGE_CRESSELIA_BATTLE_DONE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_LOCAL_0A
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_06DF
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Ahh...\nSuch magnificent scenery..."
    ParentActorMessage MSGFILE_SCRIPT, MarvelousBridge_Text_AhhSuchMagnificentScenery, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0720

L_06DF:
    VMStackPushFlag EVENT_FLAG_MARVELOUS_BRIDGE_REMOVED_BACKERS
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_070C
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Huh... Wha...\nD-did she just disappear?"
    ParentActorMessage MSGFILE_SCRIPT, MarvelousBridge_Text_HuhWhaDDid, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0720

L_070C:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Ahh...\nSuch magnificent scenery..."
    ParentActorMessage MSGFILE_SCRIPT, MarvelousBridge_Text_AhhSuchMagnificentScenery, 0, 0
    LastKeyWait
    ActorMessageClose

L_0720:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
