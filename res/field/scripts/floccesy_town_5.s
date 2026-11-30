#include "asm/field_script.inc"
#include "text/script/floccesy_town_5.h"

    ScriptEntry FloccesyTown5_Event_SageMeeting
    ScriptEntriesEnd

FloccesyTown5_Event_SageMeeting:
    ActorsPauseAll
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9694, 0, 0xecf12, 0x68000, 0x5d007, 0x38000, 1
    EvCameraWait
    ActorCommandExec 255, FloccesyTown5_Movement_SageMeeting_Player
    ActorCommandWait
    FadeInBlackQ
    EvCameraReturn 60
    EvCameraWait
    FadeWait
    MultiMessage 0, 8, 5, 1
    VMSleep 25
    MultiMessage 1, 19, 14, 2
    VMSleep 25
    MessageWindowCloseNumber 1
    VMSleep 10
    MessageWindowCloseNumber 2
    VMSleep 40
    MultiMessage 2, 8, 5, 3
    VMSleep 25
    MultiMessage 3, 19, 14, 4
    VMSleep 25
    MessageWindowCloseNumber 3
    VMSleep 10
    MessageWindowCloseNumber 4
    VMSleep 40
    MultiMessage 4, 8, 5, 5
    VMSleep 40
    MessageWindowCloseNumber 5
    VMSleep 50
    // "Sensei!\nYou called?[f000]븁\u0000"
    ScreamMessage FloccesyTown5_Text_SenseiCalled, 0
    InfoMessageClose
    ActorCommandExec 0, FloccesyTown5_Movement_SageMeeting_Npc0_1
    VMSleep 10
    ActorCommandExec 1, FloccesyTown5_Movement_SageMeeting_Npc0_1
    ActorCommandWait
    ActorCommandExec 2, FloccesyTown5_Movement_SageMeeting_Npc2_1
    // "Alder: You're looking well![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyTown5_Text_AlderYoureLookingWell, 0, 0, 0
    ActorCommandWait
    MessageWindowCloseAll
    VMSleep 20
    ActorCommandExec 2, FloccesyTown5_Movement_SageMeeting_Npc2_2
    VMSleep 20
    ActorCommandExec 0, FloccesyTown5_Movement_SageMeeting_Npc0_2
    ActorCommandWait
    // "Marshal: Hey, I heard you're\ngoing back to acting![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyTown5_Text_MarshalHeyHeardYoure, 2, 0, 0
    MessageWindowCloseAll
    // "Brycen: Indeed![f000]븁\u0000\nTeam Plasma's actions\nstirred the hearts of the public.[f000]븁\u0000\nPeople even worry about\nhow to interact with Pokémon.[f000]븁\u0000\nOf course, it's good to think\nabout that relationship, but still...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyTown5_Text_BrycenIndeedTeamPlasmas, 1, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 2, FloccesyTown5_Movement_SageMeeting_Npc2_3
    VMSleep 10
    ActorCommandExec 1, FloccesyTown5_Movement_SageMeeting_Npc2_3
    ActorCommandWait
    // "Alder: Even if you're told to find\nan answer on your own...[f000]븁\u0000\nIt's not exactly an easy thing\nto do now, is it?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyTown5_Text_AlderEvenIfYoure, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 1, FloccesyTown5_Movement_SageMeeting_Npc1_1
    ActorCommandWait
    ActorCommandExec 0, FloccesyTown5_Movement_SageMeeting_Npc0_3
    ActorCommandExec 2, FloccesyTown5_Movement_SageMeeting_Npc0_3
    ActorCommandWait
    // "Brycen: That's why...[f000]븁\u0000\nIf people can see my bond with my Pokémon\nwhen they're watching my movies,[f000]븀\u0000\nit might ease their worries...[f000]븁\u0000\nThat was my reasoning...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyTown5_Text_BrycenThatsWhyIf, 1, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 2, FloccesyTown5_Movement_SageMeeting_Npc2_4
    ActorCommandWait
    // "Marshal: Oh! I get it now![f000]븁\u0000\nCan't communicate that just\nby holing up in the Gym and[f000]븀\u0000\ntalking to challengers.[f000]븁\u0000\nBut, are you gonna be all right?\nWhat if you get hurt during filming again?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyTown5_Text_MarshalOhGetNow, 2, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 2, FloccesyTown5_Movement_SageMeeting_Npc2_3
    ActorCommandExec 0, FloccesyTown5_Movement_SageMeeting_Npc0_2
    ActorCommandWait
    // "Alder: Marshal...\nBrycen has already decided.[f000]븁\u0000\nSometimes worrying can\ndestroy potential.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyTown5_Text_AlderMarshalBrycenHas, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 1, FloccesyTown5_Movement_SageMeeting_Npc1_2
    ActorCommandWait
    // "Brycen: I'm fine.\nI have no doubts about my decision.[f000]븁\u0000\nAlso, I appreciate Marshal's concern.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyTown5_Text_BrycenImFineHave, 1, 0, 0
    ActorCommandExec 1, FloccesyTown5_Movement_SageMeeting_Npc1_3
    ActorCommandWait
    // "I was young...[f000]븁\u0000\nI thought I could do\nany kind of action scene.[f000]븁\u0000\nSo I would put myself in\nunnecessary danger.[f000]븁\u0000\nI thought this bravery was\nmy value as a person.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyTown5_Text_YoungThoughtCouldAny, 1, 0, 0
    ActorCommandExec 1, FloccesyTown5_Movement_SageMeeting_Npc1_2
    ActorCommandWait
    // "So... Instead of trying to communicate\nsomething through my acting,[f000]븀\u0000\nI simply sought amazing action.[f000]븁\u0000\nThat was how I got hurt.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyTown5_Text_InsteadTryingCommunicateSomething, 1, 0, 0
    MessageWindowCloseAll
    // "Marshal: I think I understand.[f000]븁\u0000\nIf you seek strength for its own sake,\nthe reason why you wanted it[f000]븀\u0000\nin the first place becomes vague.[f000]븁\u0000\nAnd you end up desiring\nvictory and nothing else.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyTown5_Text_MarshalThinkUnderstandIf, 2, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, FloccesyTown5_Movement_SageMeeting_Npc0_4
    ActorCommandWait
    ActorCommandExec 1, FloccesyTown5_Movement_SageMeeting_Npc2_3
    ActorCommandWait
    // "Alder: That's why I've also made\nan important decision.[f000]븁\u0000\nI'm going to resign as Champion![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyTown5_Text_AlderThatsWhyIve, 0, 0, 0
    ActorCommandExec 0, FloccesyTown5_Movement_SageMeeting_Npc0_5
    ActorCommandWait
    // "We in particular need to take another\nlook at what it means to live together[f000]븀\u0000\nwith Pokémon.[f000]븁\u0000\nThe world at large is still shaken\nby uncertainty.[f000]븁\u0000\nSo I have to show everyone\na new hope.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyTown5_Text_WeParticularNeedTake, 0, 0, 0
    MessageWindowCloseAll
    // "Marshal: Well, if that's what\nyou've decided, Sensei.[f000]븁\u0000\nEven if I argue, that won't\nchange your decision, will it?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyTown5_Text_MarshalWellIfThats, 2, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, FloccesyTown5_Movement_SageMeeting_Npc0_6
    ActorCommandWait
    // "Alder: You've grown so much since you\nsought me out and asked to be my pupil.[f000]븁\u0000\nCould that be it?[f000]븁\u0000\nDid becoming part of the Elite Four\nhelp you grow up in its own way?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyTown5_Text_AlderYouveGrownMuch, 0, 0, 0
    MessageWindowCloseAll
    // "Marshal: I thought that if I were strong,\nmy Pokémon would become stronger.[f000]븁\u0000\nMaybe I grew up because my Pokémon\ntaught me that this isn't always[f000]븀\u0000\nthe case...[f000]븁\u0000\nWell then, will you spar with me?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyTown5_Text_MarshalThoughtIfWere, 2, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 2, FloccesyTown5_Movement_SageMeeting_Npc2_5
    ActorCommandWait
    // "Brycen: I will observe.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyTown5_Text_BrycenWillObserve, 1, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 1, FloccesyTown5_Movement_SageMeeting_Npc1_4
    VMSleep 15
    ActorCommandExec 0, FloccesyTown5_Movement_SageMeeting_Npc0_1
    ActorCommandWait
    // "Alder: Thank you.[f000]븁\u0000\nI want to be sure my Pokémon are in\ntop condition to challenge the Trainer[f000]븀\u0000\nwho will become the next Champion.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyTown5_Text_AlderThankWantSure, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 2, FloccesyTown5_Movement_SageMeeting_Npc0_5
    ActorCommandExec 0, FloccesyTown5_Movement_SageMeeting_Npc0_6
    ActorCommandWait
    // "Alder: To strength![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyTown5_Text_AlderStrength, 0, 0, 1
    ActorMessageClose
    VMSleep 20
    // "Marshal: To Pokémon![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyTown5_Text_MarshalPokemon, 2, 0, 1
    ActorMessageClose
    ActorCommandExec 2, FloccesyTown5_Movement_SageMeeting_Npc2_6
    ActorCommandExec 0, FloccesyTown5_Movement_SageMeeting_Npc0_7
    ActorCommandWait
    EvCameraMoveTo 9694, 0, 0xecf12, 0x68000, 0x5d007, 0x38000, 30
    FadeOutBlack
    FadeWait
    EvCameraWait
    RTReserveScript SCRIPT_ID(IcirrusCity2_Event_BrycenThanks)
    EvCameraRebind
    EvCameraEnd
    MapChangeCore ZONE_ICIRRUS_CITY_2, 17, 0, 15, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

FloccesyTown5_Movement_SageMeeting_Npc2_4:
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 6
    MoveEnd
    Move MOVEMENT_WALK_DOWN_16F, 1
    MoveEnd

FloccesyTown5_Movement_SageMeeting_Npc0_7:
    Move MOVEMENT_STAY_WALK_RIGHT_4F, 1
    Move MOVEMENT_WALK_RIGHT_4F, 1
    MoveEnd

FloccesyTown5_Movement_SageMeeting_Npc2_6:
    Move MOVEMENT_STAY_WALK_LEFT_4F, 1
    Move MOVEMENT_WALK_LEFT_4F, 1
    MoveEnd

FloccesyTown5_Movement_SageMeeting_Npc0_3:
    Move MOVEMENT_FACE_UP, 1
    MoveEnd

FloccesyTown5_Movement_SageMeeting_Npc0_1:
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

FloccesyTown5_Movement_SageMeeting_Npc2_3:
    Move MOVEMENT_FACE_LEFT, 1
    MoveEnd

FloccesyTown5_Movement_SageMeeting_Npc0_2:
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

FloccesyTown5_Movement_SageMeeting_Npc1_3:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

FloccesyTown5_Movement_SageMeeting_Npc1_2:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

FloccesyTown5_Movement_SageMeeting_Npc0_5:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

FloccesyTown5_Movement_SageMeeting_Npc0_6:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_STAY_WALK_22F_INIT, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd

FloccesyTown5_Movement_SageMeeting_Player:
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_8F, 4
    MoveEnd

FloccesyTown5_Movement_SageMeeting_Npc1_1:
    Move MOVEMENT_WALK_UP_16F, 1
    Move MOVEMENT_WALK_LEFT_16F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

FloccesyTown5_Movement_SageMeeting_Npc2_1:
    Move MOVEMENT_WALK_UP_4F, 6
    MoveEnd

FloccesyTown5_Movement_SageMeeting_Npc2_2:
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_WALK_DOWN_6F, 1
    Move MOVEMENT_WALK_RIGHT_4F, 2
    Move MOVEMENT_WALK_UP_4F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

FloccesyTown5_Movement_SageMeeting_Npc0_4:
    Move MOVEMENT_WALK_LEFT_16F, 1
    Move MOVEMENT_RISE_INIT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

FloccesyTown5_Movement_SageMeeting_Npc2_5:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

FloccesyTown5_Movement_SageMeeting_Npc1_4:
    Move MOVEMENT_WALK_DOWN_8F, 3
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
