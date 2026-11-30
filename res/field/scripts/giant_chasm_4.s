#include "asm/field_script.inc"
#include "text/script/giant_chasm_4.h"

    ScriptEntry GiantChasm4_Trigger_RoodGruntBattle
    ScriptEntry GiantChasm4_Npc_Rood
    ScriptEntry GiantChasm4_Npc_PlasmaMemberA
    ScriptEntry GiantChasm4_Npc_PlasmaMemberB
    ScriptEntry GiantChasm4_Npc_PlasmaGruntM
    ScriptEntry GiantChasm4_Npc_PlasmaGruntConquer
    ScriptEntry GiantChasm4_Npc_PlasmaGruntF
    ScriptEntry GiantChasm4_Init_Setup
    ScriptEntry GiantChasm4_Init_SetPosition
    ScriptEntry GiantChasm4_Npc_PlasmaGruntSage
    ScriptEntry GiantChasm4_Npc_PlasmaGruntDoing
    ScriptEntry GiantChasm4_Npc_PlasmaGruntCare
    ScriptEntry GiantChasm4_Npc_PlasmaGruntFreeze
    ScriptEntriesEnd

GiantChasm4_Init_Setup:
    VMHalt

GiantChasm4_Init_SetPosition:
    VMStackPush EVENT_WORK_GIANT_CHASM_ROOD_GRUNT_BATTLE_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0093
    ActorSetGPosition 3, 26, 0, 65, 1
    ActorSetGPosition 13, 24, 0, 62, 1
    ActorSetGPosition 4, 28, 0, 69, 2
    ActorSetGPosition 5, 28, 0, 70, 2
    ActorSetGPosition 0, 25, 0, 65, 0
    ActorSetGPosition 1, 27, 0, 65, 0

L_0093:
    VMHalt

GiantChasm4_Trigger_RoodGruntBattle:
    ActorsPauseAll
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    ActorCommandExec 6, GiantChasm4_Movement_RoodGruntBattle_Npc6_1
    ActorCommandWait
    // "[f000]Ā\u0001\u0001: Come here.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GiantChasm4_Text_ComeHere, 6, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 255, 25, 70, 1, 8, 0
    ActorCommandExec 6, GiantChasm4_Movement_RoodGruntBattle_Npc6_2
    ActorCommandWait
    ActorCommandExec 255, GiantChasm4_Movement_RoodGruntBattle_Player_1
    ActorCommandWait
    // "Wait a sec.[f000]븁\u0000\nHe said he wants to talk to them\nso his old allies won't get hurt.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GiantChasm4_Text_WaitSecHeSaid, 6, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 255, GiantChasm4_Movement_RoodGruntBattle_Player_2
    ActorCommandExec 6, GiantChasm4_Movement_RoodGruntBattle_Player_2
    ActorCommandWait
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0x1a8000, 0, 0x428000, 40
    ActorCommandExec 6, GiantChasm4_Movement_RoodGruntBattle_Player_2
    ActorCommandWait
    EvCameraWait
    // "Rood: Aah! I will say it as many times\nas it takes until you understand![f000]븁\u0000\nGhetsis's real plan was\nto take over the Unova region![f000]븁\u0000\nLiberating Pokémon was nothing\nmore than an excuse![f000]븁\u0000\nIf anything, it would've made\nPokémon suffer![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GiantChasm4_Text_RoodAahWillSay, 2, 6, 0
    MessageWindowCloseAll
    // "Team Plasma: Uh-huh, yeah.\nThat's a pretty speech, gramps![f000]븁\u0000\nYou fool![f000]븁\u0000\nWe're not going to listen\nto what a traitor has to say![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GiantChasm4_Text_TeamPlasmaUhHuh, 4, 3, 0
    MessageWindowCloseAll
    EvCameraMoveToDefault 40
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    ActorCommandExec 6, GiantChasm4_Movement_RoodGruntBattle_Npc6_3
    ActorCommandWait
    // "[f000]Ā\u0001\u0001: Well, that didn't work...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GiantChasm4_Text_WellDidntWork, 6, 6, 0
    MessageWindowCloseAll
    ActorWalkRoute 6, 26, 69, 1, 8, 0
    ActorCommandWait
    // "[f000]Ā\u0001\u0001: Hey![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GiantChasm4_Text_Hey, 6, 6, 1
    ActorMessageClose
    ActorCommandExec 4, GiantChasm4_Movement_RoodGruntBattle_TeamPlasmaGruntM_1
    ActorCommandExec 7, GiantChasm4_Movement_RoodGruntBattle_TeamPlasmaGruntM_2
    ActorCommandExec 8, GiantChasm4_Movement_RoodGruntBattle_TeamPlasmaGruntM_2
    ActorCommandExec 12, GiantChasm4_Movement_RoodGruntBattle_TeamPlasmaGruntM_2
    ActorCommandExec 5, GiantChasm4_Movement_RoodGruntBattle_TeamPlasmaGruntM_1
    ActorCommandExec 2, GiantChasm4_Movement_RoodGruntBattle_Npc2_1
    ActorCommandExec 0, GiantChasm4_Movement_RoodGruntBattle_Npc0
    ActorCommandExec 1, GiantChasm4_Movement_RoodGruntBattle_Npc0
    ActorCommandWait
    // "Let me through![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GiantChasm4_Text_LetThrough, 6, 6, 0
    MessageWindowCloseAll
    // "Team Plasma: What are you saying?\nLooking to get hurt?[f000]븁\u0000"
    InfoMessage GiantChasm4_Text_TeamPlasmaWhatSaying, 1
    MessageWindowCloseAll
    // "[f000]Ā\u0001\u0001: I'm going to get a\nstolen Pokémon back![f000]븁\u0000\nI'm not gonna listen to villains\nlike you![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GiantChasm4_Text_ImGoingGetStolen, 6, 6, 0
    MessageWindowCloseAll
    // "Rood!\nEx-Team Plasma![f000]븁\u0000\nWhy do you have\nPokémon by your sides?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GiantChasm4_Text_RoodExTeamPlasma, 6, 6, 0
    MessageWindowCloseAll
    ActorCommandExec 2, GiantChasm4_Movement_RoodGruntBattle_TeamPlasmaGruntM_2
    VMSleep 8
    ActorCommandExec 0, GiantChasm4_Movement_RoodGruntBattle_TeamPlasmaGruntM_2
    ActorCommandExec 1, GiantChasm4_Movement_RoodGruntBattle_TeamPlasmaGruntM_2
    ActorCommandWait
    // "To protect what's important\nto you, right?[f000]븁\u0000\nEven if your precious Pokémon get hurt,\neven if your ideals are damaged,[f000]븀\u0000\nthe time to fight is NOW![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GiantChasm4_Text_ProtectWhatsImportantRight, 6, 6, 0
    MessageWindowCloseAll
    // "Team Plasma: You're just a kid!\nQuit trying to act so cool![f000]븁\u0000\nWhatever! Nobody's getting\nclose to the Plasma Frigate![f000]븀\u0000\nWipe them ALL out![f000]븁\u0000"
    InfoMessage GiantChasm4_Text_TeamPlasmaYoureJust, 1
    MessageWindowCloseAll
    ActorWalkRoute 4, 28, 69, 1, 8, 0
    ActorWalkRoute 5, 28, 70, 1, 8, 0
    ActorCommandWait
    ActorCommandExec 4, GiantChasm4_Movement_RoodGruntBattle_Npc6_2
    ActorCommandExec 5, GiantChasm4_Movement_RoodGruntBattle_Npc6_2
    ActorCommandWait
    ActorCommandExec 6, GiantChasm4_Movement_RoodGruntBattle_Player_1
    ActorCommandExec 255, GiantChasm4_Movement_RoodGruntBattle_Player_1
    ActorCommandWait
    // "[f000]Ā\u0001\u0001: [f000]Ā\u0001\u0000!\nAs usual, take the other one![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GiantChasm4_Text_UsualTakeOtherOne, 6, 5, 0
    MessageWindowCloseAll
    ActorCommandExec 6, GiantChasm4_Movement_RoodGruntBattle_Player_1
    ActorWalkRoute 255, 26, 70, 1, 8, 0
    ActorCommandWait
    ActorWalkRoute 4, 27, 69, 1, 8, 0
    VMSleep 4
    ActorWalkRoute 5, 27, 70, 1, 8, 0
    ActorCommandWait
    // "Team Plasma: Like he said![f000]븁\u0000\nWe're going to crush you\nalong with the traitors![f000]븁\u0000\nBecause Team Plasma exists\nto cause trouble![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GiantChasm4_Text_TeamPlasmaLikeHe, 5, 6, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_TEAM_PLASMA_GRUNT_46, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02EC
    FlagReset EVENT_FLAG_GIANT_CHASM_4_HIDE_SAGE_GRUNTS
    ActorAdd 3
    ActorAdd 13
    CallTrainerBattleEnd
    VMJump L_02EE

L_02EC:
    CallTrainerLose

L_02EE:
    ActorCommandExec 4, GiantChasm4_Movement_RoodGruntBattle_TeamPlasmaGruntM_3
    VMSleep 4
    ActorCommandExec 5, GiantChasm4_Movement_RoodGruntBattle_TeamPlasmaGruntM_3
    ActorCommandWait
    ActorCommandExec 2, GiantChasm4_Movement_RoodGruntBattle_Npc2_2
    VMSleep 24
    ActorCommandExec 6, GiantChasm4_Movement_RoodGruntBattle_Npc6_2
    ActorCommandExec 255, GiantChasm4_Movement_RoodGruntBattle_Npc6_2
    ActorCommandWait
    ActorCommandExec 2, GiantChasm4_Movement_RoodGruntBattle_Player_1
    ActorCommandWait
    // "Rood: Are your Pokémon OK?\nYou should take these with you![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GiantChasm4_Text_RoodPokemonOkShould, 2, 3, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 29
    WorkSet 0x8001, 3
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    ActorCommandExec 2, GiantChasm4_Movement_RoodGruntBattle_Npc2_3
    ActorCommandWait
    ActorCommandExec 2, GiantChasm4_Movement_RoodGruntBattle_Player_1
    ActorCommandWait
    // "You, too.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GiantChasm4_Text_Too, 2, 3, 0
    MessageWindowCloseAll
    // "[f000]Ā\u0001\u0001: Thanks...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GiantChasm4_Text_Thanks, 6, 5, 0
    MessageWindowCloseAll
    ActorCommandExec 6, GiantChasm4_Movement_RoodGruntBattle_Player_2
    ActorCommandExec 255, GiantChasm4_Movement_RoodGruntBattle_Player_2
    ActorCommandWait
    // "I'm passing through![f000]븁\u0000\nOh, it looks like their backup\nhas arrived.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GiantChasm4_Text_ImPassingThroughOh, 6, 5, 0
    MessageWindowCloseAll
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0x1a8000, 0, 0x428000, 40
    ActorCommandExec 3, GiantChasm4_Movement_RoodGruntBattle_TeamPlasmaGruntM_4
    ActorCommandExec 13, GiantChasm4_Movement_RoodGruntBattle_TeamPlasmaGruntM_5
    ActorCommandWait
    EvCameraWait
    ActorCommandExec 2, GiantChasm4_Movement_RoodGruntBattle_Npc2_4
    ActorWalkRoute 0, 25, 65, 1, 8, 1
    ActorWalkRoute 1, 27, 65, 1, 8, 1
    ActorCommandWait
    // "Rood: At times like these,\nthose whose hearts weaken,[f000]븀\u0000\nthose whose determination falters,[f000]븀\u0000\ncan accomplish nothing![f000]븁\u0000\nTo save our old allies,\nto protect Unova,[f000]븀\u0000\nwe will fight![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GiantChasm4_Text_RoodTimesLikeThese, 2, 3, 0
    MessageWindowCloseAll
    ActorCommandExec 2, GiantChasm4_Movement_RoodGruntBattle_Npc6_1
    ActorCommandWait
    // "Both of you, go![f000]븁\u0000\nNo, just a moment...\n[f000]Ā\u0001\u0001, was it?[f000]븁\u0000\nAbout the Pokémon you're looking for...\nIn all likelihood, it is in the possession[f000]븀\u0000\nof the Shadow Triad--the dark warriors[f000]븀\u0000\nwho appear silently.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GiantChasm4_Text_BothGoNoJust, 2, 3, 0
    MessageWindowCloseAll
    // "[f000]Ā\u0001\u0001: Got it![f000]븁\u0000\nIf I rescue it, that helps you guys\nabsolve your guilt, doesn't it?[f000]븀\u0000\nGuess I'll help you out![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GiantChasm4_Text_GotIfRescueHelps, 6, 5, 0
    MessageWindowCloseAll
    ActorCommandExec 6, GiantChasm4_Movement_RoodGruntBattle_Npc6_4
    ActorCommandExec 2, GiantChasm4_Movement_RoodGruntBattle_Player_2
    ActorCommandWait
    // "Rood: At that time, I believed\nwe were on the side of justice.[f000]븁\u0000\nBy serving my king, N,\nI was going to make a world without war.[f000]븁\u0000\nBut I was conceited, and I couldn't\nsee the unhappiness we were causing.[f000]븁\u0000\nThat's why I can't let it happen again!"
    ActorMessage MSGFILE_SCRIPT, GiantChasm4_Text_RoodTimeBelievedWe, 2, 3, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    EvCameraMoveToDefault 40
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    ActorDelete 6
    FlagSet EVENT_FLAG_GIANT_CHASM_4_HIDE_RIVAL_SCENE
    WorkSetConst EVENT_WORK_GIANT_CHASM_ROOD_GRUNT_BATTLE_STATE, 1
    WorkSetConst EVENT_WORK_GIANT_CHASM_GHETSIS_KYUREM_STATE, 1
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_HIDE_SLEEPING_GRUNT
    HollowRivalSetValue 0, 6
    HollowRivalSetValue 1, 35
    HollowRivalSetValue 2, 9
    HollowRivalSetValue 3, 7
    HollowRivalSetValue 4, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

GiantChasm4_Movement_RoodGruntBattle_Npc6_3:
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_STAY_WALK_32F_40F, 1
    MoveEnd

GiantChasm4_Movement_RoodGruntBattle_TeamPlasmaGruntM_4:
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_DOWN_4F, 1
    Move MOVEMENT_EXCLAMATION_MARK, 1
    Move MOVEMENT_WALK_DOWN_4F, 1
    Move MOVEMENT_WALK_UP_6F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_WALK_LEFT_8F, 6
    Move MOVEMENT_WALK_DOWN_8F, 4
    MoveEnd

GiantChasm4_Movement_RoodGruntBattle_TeamPlasmaGruntM_5:
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_DOWN_4F, 1
    Move MOVEMENT_EXCLAMATION_MARK, 1
    Move MOVEMENT_WALK_DOWN_4F, 1
    Move MOVEMENT_WALK_UP_6F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_WALK_LEFT_8F, 9
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

GiantChasm4_Movement_RoodGruntBattle_Npc2_2:
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 0
    MoveEnd

GiantChasm4_Movement_RoodGruntBattle_Npc2_3:
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 0
    MoveEnd

GiantChasm4_Movement_RoodGruntBattle_Npc2_4:
    Move MOVEMENT_WALK_UP_8F, 2
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

GiantChasm4_Movement_RoodGruntBattle_TeamPlasmaGruntM_3:
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_RIGHT_16F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd

GiantChasm4_Movement_RoodGruntBattle_Npc0:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

GiantChasm4_Movement_RoodGruntBattle_Npc2_1:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd

GiantChasm4_Movement_RoodGruntBattle_Npc6_4:
    Move MOVEMENT_WALK_UP_4F, 1
    Move MOVEMENT_WALK_RIGHT_4F, 2
    Move MOVEMENT_WALK_UP_4F, 5
    Move MOVEMENT_WALK_RIGHT_4F, 4
    Move MOVEMENT_WALK_UP_4F, 2
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_UP_4F, 1
    Move MOVEMENT_EXCLAMATION_MARK, 1
    Move MOVEMENT_WALK_UP_4F, 3
    Move MOVEMENT_WALK_UP_6F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd

GiantChasm4_Npc_Rood:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Rood: At that time, I believed\nwe were on the side of justice.[f000]븁\u0000\nBy serving my king, N,\nI was going to make a world without war.[f000]븁\u0000\nBut I was conceited, and I couldn't\nsee the unhappiness we were causing.[f000]븁\u0000\nThat's why I can't let it happen again!"
    ParentActorMessage MSGFILE_SCRIPT, GiantChasm4_Text_RoodTimeBelievedWe, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

GiantChasm4_Npc_PlasmaMemberA:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Don't ignore Pokémon's feelings\nand separate them from their Trainers!"
    ParentActorMessage MSGFILE_SCRIPT, GiantChasm4_Text_DontIgnorePokemonsFeelings, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

GiantChasm4_Npc_PlasmaMemberB:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Is this where you come to an\nunderstanding by trading blows?[f000]븀\u0000\nThis is what being young is, right?"
    ParentActorMessage MSGFILE_SCRIPT, GiantChasm4_Text_WhereComeUnderstandingBy, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

GiantChasm4_Npc_PlasmaGruntM:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "That's what I would expect from\nsomeone who binds their Pokémon[f000]븀\u0000\nwith Poké Balls!"
    ParentActorMessage MSGFILE_SCRIPT, GiantChasm4_Text_ThatsWhatWouldExpect, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

GiantChasm4_Npc_PlasmaGruntConquer:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "We're going to conquer Unova and\nmake all the Pokémon ours![f000]븁\u0000\nThen our failure two years ago\nwon't matter anymore!"
    ParentActorMessage MSGFILE_SCRIPT, GiantChasm4_Text_WereGoingConquerUnova, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

GiantChasm4_Npc_PlasmaGruntF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Oh! I can feel how strongly\nthis person feels![f000]븀\u0000\nI-it's making me doubt myself!"
    ParentActorMessage MSGFILE_SCRIPT, GiantChasm4_Text_OhCanFeelHow, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

GiantChasm4_Npc_PlasmaGruntSage:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "That traitorous Sage!\nI'm going to pound him into a pulp!"
    ParentActorMessage MSGFILE_SCRIPT, GiantChasm4_Text_TraitorousSageImGoing, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

GiantChasm4_Npc_PlasmaGruntDoing:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "What you're doing now is nothing\nmore than a futile struggle!"
    ParentActorMessage MSGFILE_SCRIPT, GiantChasm4_Text_WhatYoureDoingNow, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

GiantChasm4_Npc_PlasmaGruntCare:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I don't care about you at all!\n'Cause you can't beat our boss![f000]븁\u0000\nI'll stay here and pound these traitors!"
    ParentActorMessage MSGFILE_SCRIPT, GiantChasm4_Text_DontCareAboutAll, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

GiantChasm4_Npc_PlasmaGruntFreeze:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "We're gonna freeze Unova solid\nand steal everyone's Pokémon!"
    ParentActorMessage MSGFILE_SCRIPT, GiantChasm4_Text_WereGonnaFreezeUnova, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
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

GiantChasm4_Movement_RoodGruntBattle_Player_2:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

GiantChasm4_Movement_RoodGruntBattle_Npc6_1:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

GiantChasm4_Movement_RoodGruntBattle_Npc6_2:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

GiantChasm4_Movement_RoodGruntBattle_Player_1:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

GiantChasm4_Movement_RoodGruntBattle_TeamPlasmaGruntM_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

GiantChasm4_Movement_RoodGruntBattle_TeamPlasmaGruntM_2:
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
