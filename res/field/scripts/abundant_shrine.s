#include "asm/field_script.inc"
#include "text/script/abundant_shrine.h"

    ScriptEntry AbundantShrine_Npc_BreederFunfestMission
    ScriptEntry AbundantShrine_Init_ResetLandorusFlag
    ScriptEntry AbundantShrine_Trigger_ShrinePlacedRevealGlass
    ScriptEntry AbundantShrine_Bg_Shrine
    ScriptEntry AbundantShrine_Init_LandorusQuestion
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

AbundantShrine_Init_ResetLandorusFlag:
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8025, 0
    PokemonPartyFindEx 645, 0, 0x8023, 0x8024
    IsOneShotDRObtained_02F2 7, 0x8025
    VMStackPush 0x8024
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_ABUNDANT_SHRINE_REVEAL_GLASS_STATE
    VMStackPushConst 2
    VMStackCmp CMP_NE
    VMStackPush 0x8025
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_008D
    FlagReset EVENT_FLAG_ABUNDANT_SHRINE_HIDE_ARTIST_SHRINE_SCENE
    WorkSetConst EVENT_WORK_ABUNDANT_SHRINE_REVEAL_GLASS_STATE, 1
    VMJump L_00AA

L_008D:
    FlagSet EVENT_FLAG_ABUNDANT_SHRINE_HIDE_ARTIST_SHRINE_SCENE
    VMStackPush EVENT_WORK_ABUNDANT_SHRINE_REVEAL_GLASS_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00AA
    WorkSetConst EVENT_WORK_ABUNDANT_SHRINE_REVEAL_GLASS_STATE, 0

L_00AA:
    VMStackPush EVENT_WORK_ABUNDANT_SHRINE_LANDORUS_QUESTION_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00C1
    FlagReset EVENT_FLAG_ABUNDANT_SHRINE_HIDE_LANDORUS_QUESTION_ACTORS

L_00C1:
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8023, 0
    VMHalt

AbundantShrine_Trigger_ShrinePlacedRevealGlass:
    ActorsPauseAll
    PlayerGetGPosition 0x8021, 0x8022
    WorkSub 0x8022, 1
    ActorCommandExec 11, AbundantShrine_Movement_ShrinePlacedRevealGlass_Artist_1
    ActorCommandWait
    VMSleep 6
    ActorCommandExec 11, AbundantShrine_Movement_ShrinePlacedRevealGlass_Artist_2
    ActorCommandWait
    // "Hmm![f000]븁\u0000"
    InfoMessage AbundantShrine_Text_Hmm, 1
    MessageWindowCloseAll
    ActorWalkRoute 11, 0x8021, 0x8022, 1, 8, 0
    ActorCommandWait
    // "Wow! Wow!\nWhat an awesome Trainer![f000]븁\u0000\nThat Pokémon you are traveling with\nis Landorus in Therian Forme![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, AbundantShrine_Text_WowWowWhatAwesome, 11, 5, 0
    MessageWindowCloseAll
    ActorCommandExec 11, AbundantShrine_Movement_ShrinePlacedRevealGlass_Artist_3
    ActorCommandWait
    // "A long, long time ago...[f000]븁\u0000\nTornadus and Thundurus\nstarted a rampage in Therian Forme.[f000]븁\u0000\nWhen everybody thought the Unova region\nwould be ruined and gave up hope,[f000]븀\u0000\nLandorus, also in Therian Forme,[f000]븀\u0000\nappeared out of nowhere[f000]븀\u0000\nand stopped them.[f000]븁\u0000\nThat's what they say.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, AbundantShrine_Text_LongLongTimeAgo, 11, 5, 0
    MessageWindowCloseAll
    ActorCommandExec 11, AbundantShrine_Movement_ShrinePlacedRevealGlass_Artist_4
    ActorCommandWait
    // "Oh! Hey!\nWait a second.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, AbundantShrine_Text_OhHeyWaitSecond, 11, 5, 0
    MessageWindowCloseAll
    ActorWalkRoute 11, 22, 13, 1, 8, 0
    ActorCommandWait
    VMSleep 8
    ActorCommandExec 11, AbundantShrine_Movement_ShrinePlacedRevealGlass_Artist_5
    ActorCommandWait
    VMSleep 8
    ActorWalkRoute 11, 0x8021, 0x8022, 1, 8, 0
    ActorCommandWait
    // "This has been placed in the shrine.\nTake this.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, AbundantShrine_Text_HasBeenPlacedShrine, 11, 5, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 638
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    SetOneShotDRObtained 6
    // "They say the Reveal Glass brings\nThundurus, Tornadus, and Landorus[f000]븀\u0000\nback to their original appearance.[f000]븁\u0000\nHowever, I don't know whether\nIncarnate Forme or Therian Forme[f000]븀\u0000\nis the true Forme.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, AbundantShrine_Text_TheySayRevealGlass, 11, 5, 0
    MessageWindowCloseAll
    VMStackPush 0x8021
    VMStackPushConst 22
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01E9
    ActorWalkRoute 11, 23, 24, 1, 8, 0
    VMJump L_01F7

L_01E9:
    ActorWalkRoute 11, 22, 24, 1, 8, 0

L_01F7:
    VMSleep 16
    ActorCommandExec 255, AbundantShrine_Movement_ShrinePlacedRevealGlass_Artist_2
    ActorCommandWait
    ActorDelete 11
    FlagSet EVENT_FLAG_ABUNDANT_SHRINE_HIDE_ARTIST_SHRINE_SCENE
    WorkSetConst EVENT_WORK_ABUNDANT_SHRINE_REVEAL_GLASS_STATE, 2
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

AbundantShrine_Movement_ShrinePlacedRevealGlass_Artist_4:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

AbundantShrine_Init_LandorusQuestion:
    ActorsPauseAll
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0x338000, 32795, 0x318000, 40
    PlayerGetGPosition 0x8021, 0x8022
    VMStackPush 0x8021
    VMStackPushConst 50
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_026D
    ActorCommandExec 255, AbundantShrine_Movement_LandorusQuestion_Player_1
    VMJump L_0275

L_026D:
    ActorCommandExec 255, AbundantShrine_Movement_LandorusQuestion_Player_2

L_0275:
    ActorCommandWait
    EvCameraWait
    // "So you know what Landorus is like\nwhen it means business, huh?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, AbundantShrine_Text_KnowWhatLandorusLike, 13, 5, 0
    MessageWindowCloseAll
    ActorCommandExec 12, AbundantShrine_Movement_LandorusQuestion_Youngster_1
    VMSleep 8
    ActorCommandExec 13, AbundantShrine_Movement_ShrinePlacedRevealGlass_Artist_2
    ActorCommandWait
    // "Yeah! I do![f000]븁\u0000\nIt changes into another Forme\nand flies around the sky![f000]븁\u0000\nTornadus and Thundurus\nchange Formes, too![f000]븀\u0000\n...Well, that's the story, anyway."
    // "Yeah! I do![f000]븁\u0000\nIt changes into another Forme\nand flies around the sky![f000]븁\u0000\nThundurus and Tornadus\nchange Formes, too![f000]븀\u0000\n...Well, that's the story, anyway."
    ActorMessageVersioned 1024, AbundantShrine_Text_YeahChangesIntoAnother, AbundantShrine_Text_YeahChangesIntoAnother_2, 12, 6, 0
    MessageWaitAdvance
    ActorMessageClose
    ActorCommandExec 13, AbundantShrine_Movement_LandorusQuestion_Npc13_1
    ActorCommandWait
    // "That's good, then![f000]븁\u0000\n...You know, I've only heard\nabout it in stories, too."
    ActorMessage MSGFILE_SCRIPT, AbundantShrine_Text_ThatsGoodThenKnow, 13, 5, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    EvCameraMoveToDefault 34
    ActorCommandExec 13, AbundantShrine_Movement_LandorusQuestion_Npc13_2
    VMSleep 2
    ActorCommandExec 12, AbundantShrine_Movement_LandorusQuestion_Youngster_2
    VMSleep 8
    ActorCommandExec 255, AbundantShrine_Movement_ShrinePlacedRevealGlass_Artist_2
    ActorCommandWait
    ActorDelete 12
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    ActorCommandExec 13, AbundantShrine_Movement_LandorusQuestion_Npc13_3
    ActorCommandWait
    SEPlay SEQ_SE_KAIDAN
    ActorDelete 13
    SEWait
    ActorCommandExec 14, AbundantShrine_Movement_LandorusQuestion_Npc14_1
    VMSleep 8
    ActorCommandExec 255, AbundantShrine_Movement_ShrinePlacedRevealGlass_Artist_5
    ActorCommandWait
    // "This little shrine is dedicated to a\nPokémon called Landorus.[f000]븁\u0000\nThey say that when Tornadus and\nThundurus were whipping up storms that[f000]븀\u0000\ndamaged houses and fields all over the[f000]븀\u0000\nUnova region, Landorus made them stop.[f000]븁\u0000\nThat's a story from when my\ngrandpa was just a little kid!"
    ActorMessage MSGFILE_SCRIPT, AbundantShrine_Text_LittleShrineDedicatedPokemon, 14, 3, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 14, AbundantShrine_Movement_LandorusQuestion_Npc14_2
    VMSleep 16
    ActorCommandExec 255, AbundantShrine_Movement_ShrinePlacedRevealGlass_Artist_2
    ActorCommandWait
    SEPlay SEQ_SE_KAIDAN
    ActorDelete 14
    SEWait
    WorkSetConst EVENT_WORK_ABUNDANT_SHRINE_LANDORUS_QUESTION_STATE, 1
    FlagSet EVENT_FLAG_ABUNDANT_SHRINE_HIDE_LANDORUS_QUESTION_ACTORS
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

AbundantShrine_Movement_LandorusQuestion_Player_1:
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 0
    MoveEnd

AbundantShrine_Movement_LandorusQuestion_Player_2:
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

AbundantShrine_Movement_LandorusQuestion_Youngster_1:
    Move MOVEMENT_JUMP_DOWN_1_G8F, 1
    Move MOVEMENT_WALK_RIGHT_4F, 1
    Move MOVEMENT_WALK_DOWN_4F, 3
    Move MOVEMENT_WALK_RIGHT_4F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 0
    Move MOVEMENT_STAY_JUMP_LEFT_8F, 1
    MoveEnd

AbundantShrine_Movement_LandorusQuestion_Npc13_1:
    Move MOVEMENT_WALK_DOWN_4F, 1
    MoveEnd

AbundantShrine_Movement_LandorusQuestion_Youngster_2:
    Move MOVEMENT_WALK_DOWN_4F, 2
    Move MOVEMENT_WALK_LEFT_4F, 1
    Move MOVEMENT_WALK_DOWN_4F, 1
    MoveEnd

AbundantShrine_Movement_LandorusQuestion_Npc13_2:
    Move MOVEMENT_WALK_DOWN_4F, 4
    Move MOVEMENT_WALK_LEFT_4F, 1
    Move MOVEMENT_STAY_WALK_DOWN_4F, 0
    MoveEnd

AbundantShrine_Movement_LandorusQuestion_Npc13_3:
    Move MOVEMENT_WALK_DOWN_4F, 1
    MoveEnd

AbundantShrine_Movement_LandorusQuestion_Npc14_1:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

AbundantShrine_Movement_LandorusQuestion_Npc14_2:
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 3
    MoveEnd

AbundantShrine_Npc_BreederFunfestMission:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_FUNFEST_MISSION_BREEDER_ABUNDANT_SHRINE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0436
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Why do delicious vegetables grow in the\nfields of Mistralton City?[f000]븁\u0000\nIt's because the ones who grow them are\nvery picky about the mulch they use.[f000]븁\u0000\nIt's good mulch. Strong mulch. It's\nstored up a lot of energy from nature.[f000]븀\u0000\nAnd that makes it really stinky![f000]븁\u0000\nSuch a powerful aroma! It burns\nall the way to the back of your nose![f000]븁\u0000\nAww. Just remembering it\nmakes me dizzy![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, AbundantShrine_Text_WhyDeliciousVegetablesGrow, 0, 0
    MessageWindowCloseAll
    WordSetFunfestMission 0, 39, 0
    SEPlay SEQ_SE_FLD_133
    // "The Funfest Mission\n“[f000]ŀ\u0001\u0000\"[f000]븀\u0000\nhas been added to the Entralink."
    SystemMessage AbundantShrine_Text_FunfestMissionHasBeen, 0
    SEWait
    MessageWaitAdvance
    MessageWindowCloseAll
    // "Stinky, stinky mulch\ngrows delicious vegetables!"
    ParentActorMessage MSGFILE_SCRIPT, AbundantShrine_Text_StinkyStinkyMulchGrows, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_FUNFEST_MISSION_BREEDER_ABUNDANT_SHRINE
    VMJump L_044A

L_0436:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Stinky, stinky mulch\ngrows delicious vegetables!"
    ParentActorMessage MSGFILE_SCRIPT, AbundantShrine_Text_StinkyStinkyMulchGrows, 0, 0
    LastKeyWait
    ActorMessageClose

L_044A:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbundantShrine_Bg_Shrine:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "It's a small, weathered shrine."
    InfoMessage AbundantShrine_Text_ItsSmallWeatheredShrine, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_FACE_UP, 1
    MoveEnd
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd
    VMHalt
    .byte 0x01
    .byte 0x00
    .byte 0xfe
    .balign 4, 0
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

AbundantShrine_Movement_ShrinePlacedRevealGlass_Artist_5:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

AbundantShrine_Movement_ShrinePlacedRevealGlass_Artist_2:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

AbundantShrine_Movement_ShrinePlacedRevealGlass_Artist_3:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

AbundantShrine_Movement_ShrinePlacedRevealGlass_Artist_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
    Move MOVEMENT_DASH_UP_6F, 1
    MoveEnd
