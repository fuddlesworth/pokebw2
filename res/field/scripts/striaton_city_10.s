#include "asm/field_script.inc"
#include "text/script/striaton_city_10.h"

    ScriptEntry StriatonCity10_Event_GymLeadersTalk
    ScriptEntriesEnd

StriatonCity10_Event_GymLeadersTalk:
    ActorsPauseAll
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9694, 0, 0xecf27, 0x78000, 0x48000, 0x38000, 1
    EvCameraWait
    ActorCommandExec 255, StriatonCity10_Movement_GymLeadersTalk_Player
    ActorCommandExec 3, StriatonCity10_Movement_GymLeadersTalk_Player
    ActorCommandExec 4, StriatonCity10_Movement_GymLeadersTalk_Player
    ActorCommandExec 5, StriatonCity10_Movement_GymLeadersTalk_Player
    ActorCommandWait
    FadeInBlackQ
    EvCameraMoveTo 9694, 0, 0xed02b, 0x78000, 0, 0x38000, 60
    EvCameraWait
    FadeWait
    // "Cilan: Chili, are you listening to me?[f000]븁\u0000\nWe have to study hard\nand become full-fledged Gym Leaders[f000]븀\u0000\nas soon as possible...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, StriatonCity10_Text_CilanChiliListeningWe, 1, 0, 0
    MessageWindowCloseAll
    // "Chili: About that.[f000]븁\u0000\nIf we had gone to N's Castle a year\nago, the Seven Sages and the[f000]븀\u0000\nShadow Triad wouldn't have escaped![f000]븁\u0000\nThen, nobody would say something like\n“Three of you together make...\"[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, StriatonCity10_Text_ChiliAboutIfWe, 0, 0, 0
    MessageWindowCloseAll
    // "Cress: I guess you're right.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, StriatonCity10_Text_CressGuessYoureRight, 2, 0, 0
    MessageWindowCloseAll
    // "Cilan: You think so?\nBut it isn't that big of a deal.[f000]븁\u0000\nWe may not have made it in time,\nbut Team Plasma is still gone.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, StriatonCity10_Text_CilanThinkButIsnt, 1, 0, 0
    MessageWindowCloseAll
    // "Chili: Argh![f000]븁\u0000\nIt's because you say things like that.\nThat's why people treat us like a joke![f000]븁\u0000\nLike it takes all three of us together\nto make one great Trainer![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, StriatonCity10_Text_ChiliArghItsBecause, 0, 0, 0
    MessageWindowCloseAll
    // "Cress: You're overthinking it,\nbut I can't say the possibility is zero.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, StriatonCity10_Text_CressYoureOverthinkingBut, 2, 0, 0
    MessageWindowCloseAll
    // "Cilan: Come on, you two...[f000]븁\u0000\nDon't you think it's a bit strange\nto get recognition and respect as[f000]븀\u0000\nGym Leaders just for beating bad guys?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, StriatonCity10_Text_CilanComeTwoDont, 1, 0, 0
    MessageWindowCloseAll
    // "Chili: I understand what you're saying.[f000]븁\u0000\nBut if things go on like this,\nnothing will ever change.[f000]븁\u0000\nEven if we train, the other Gym Leaders\nwill become that much stronger as well.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, StriatonCity10_Text_ChiliUnderstandWhatYoure, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 3, StriatonCity10_Movement_GymLeadersTalk_Npc3_1
    ActorCommandWait
    // "???: Then...\nWe'll battle you.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, StriatonCity10_Text_ThenWellBattle, 3, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 4, StriatonCity10_Movement_GymLeadersTalk_Npc3_1
    ActorCommandExec 5, StriatonCity10_Movement_GymLeadersTalk_Npc3_1
    ActorCommandWait
    EvCameraMoveTo 9688, 0, 0xed000, 0xa3000, 0, 0x38000, 30
    ActorCommandExec 0, StriatonCity10_Movement_GymLeadersTalk_Npc0_1
    ActorCommandExec 2, StriatonCity10_Movement_GymLeadersTalk_Npc0_1
    VMSleep 10
    ActorCommandExec 1, StriatonCity10_Movement_GymLeadersTalk_Npc1_1
    ActorCommandWait
    ActorCommandExec 0, StriatonCity10_Movement_GymLeadersTalk_Npc0_2
    ActorCommandExec 2, StriatonCity10_Movement_GymLeadersTalk_Npc0_2
    ActorCommandExec 1, StriatonCity10_Movement_GymLeadersTalk_Npc1_2
    ActorCommandWait
    EvCameraWait
    // "Cress: Based on your appearance,\nyou must be the Shadow Triad.[f000]븀\u0000\nBut why are you here?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, StriatonCity10_Text_CressBasedAppearanceMust, 2, 0, 0
    MessageWindowCloseAll
    // "Shadow Triad: We came on a whim...[f000]븁\u0000\nTo vent...[f000]븁\u0000\nTo pass time...[f000]븁\u0000\nIt doesn't matter.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, StriatonCity10_Text_ShadowTriadWeCame, 5, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, StriatonCity10_Movement_GymLeadersTalk_Npc0_2
    ActorCommandWait
    // "Chili: Three on three![f000]븁\u0000\nThe first one to beat them\nis the strongest among us![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, StriatonCity10_Text_ChiliThreeThreeFirst, 0, 0, 0
    MessageWindowCloseAll
    FadeEx 3, 0, 16, 2
    ActorCommandExec 0, StriatonCity10_Movement_GymLeadersTalk_Npc0_3
    ActorCommandExec 2, StriatonCity10_Movement_GymLeadersTalk_Npc0_3
    ActorCommandExec 3, StriatonCity10_Movement_GymLeadersTalk_Npc3_2
    ActorCommandExec 4, StriatonCity10_Movement_GymLeadersTalk_Npc3_2
    ActorCommandExec 5, StriatonCity10_Movement_GymLeadersTalk_Npc3_2
    ActorCommandExec 1, StriatonCity10_Movement_GymLeadersTalk_Npc0_3
    ActorCommandWait
    FadeExWait
    VMSleep 90
    FadeEx 3, 16, 0, 2
    FadeExWait
    ActorCommandExec 0, StriatonCity10_Movement_GymLeadersTalk_Npc0_4
    ActorCommandExec 2, StriatonCity10_Movement_GymLeadersTalk_Npc0_4
    ActorCommandExec 1, StriatonCity10_Movement_GymLeadersTalk_Npc0_4
    ActorCommandWait
    VMSleep 30
    // "Shadow Triad: Too easy...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, StriatonCity10_Text_ShadowTriadTooEasy, 3, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 4, StriatonCity10_Movement_GymLeadersTalk_Npc4
    ActorCommandWait
    // "Shadow Triad: These three aren't worth\nworrying about.[f000]븁\u0000\nWe must focus on the other\nGym Leaders so that next time[f000]븀\u0000\nthey won't get in our way...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, StriatonCity10_Text_ShadowTriadTheseThree, 4, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 5, StriatonCity10_Movement_GymLeadersTalk_Npc5
    ActorCommandWait
    // "Shadow Triad: Well...\nLord Ghetsis is waiting.[f000]븁\u0000\nWe must catch that Pokémon.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, StriatonCity10_Text_ShadowTriadWellLord, 5, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 3, StriatonCity10_Movement_GymLeadersTalk_Npc3_3
    ActorCommandExec 4, StriatonCity10_Movement_GymLeadersTalk_Npc3_3
    ActorCommandExec 5, StriatonCity10_Movement_GymLeadersTalk_Npc3_3
    ActorCommandWait
    EvCameraMoveTo 9694, 0, 0xed02b, 0x78000, 0, 0x38000, 30
    EvCameraWait
    VMSleep 30
    ActorCommandExec 0, StriatonCity10_Movement_GymLeadersTalk_Npc0_5
    ActorCommandWait
    // "Chili: C'mon![f000]븁\u0000\nWhat was that?\nCome back here and say that again![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, StriatonCity10_Text_ChiliCmonWhatCome, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 1, StriatonCity10_Movement_GymLeadersTalk_Npc5
    ActorCommandWait
    // "Cilan: I mean...\nThey were overwhelmingly strong.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, StriatonCity10_Text_CilanMeanTheyWere, 1, 0, 0
    MessageWindowCloseAll
    // "Cress: We have to admit it.[f000]븁\u0000\nThe three Leaders of Striaton City\nmake one full-fledged Trainer.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, StriatonCity10_Text_CressWeHaveAdmit, 2, 0, 0
    MessageWindowCloseAll
    // "Cilan: You're right.[f000]븁\u0000\nChili. Cress.[f000]븁\u0000\nI think as long as the three of us\nact like the Gym Leaders we are now,[f000]븀\u0000\nnothing will ever change.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, StriatonCity10_Text_CilanYoureRightChili, 1, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, StriatonCity10_Movement_GymLeadersTalk_Npc4
    ActorCommandExec 2, StriatonCity10_Movement_GymLeadersTalk_Npc0_5
    ActorCommandWait
    // "Chili: I didn't think\nyou would be the first to say that.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, StriatonCity10_Text_ChiliDidntThinkWould, 0, 0, 0
    MessageWindowCloseAll
    // "Cress: Of course, I, Cress,\nwas thinking about that, too.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, StriatonCity10_Text_CressCourseCressThinking, 2, 0, 0
    MessageWindowCloseAll
    // "Cilan: All right.[f000]븁\u0000\nLet's resign as Gym Leaders\nand start our training over[f000]븀\u0000\nfrom the ground up.[f000]븁\u0000\nThen, I'm sure one of us\nwill become a Trainer[f000]븀\u0000\neveryone recognizes as great.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, StriatonCity10_Text_CilanAllRightLets, 1, 0, 0
    MessageWindowCloseAll
    // "Chili: We're triplets.\nWhat we think is the same.[f000]븁\u0000\nSo we just have to become\nas strong as each other,[f000]븀\u0000\nand then we can be[f000]븀\u0000\nGym Leaders together again![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, StriatonCity10_Text_ChiliWereTripletsWhat, 0, 0, 0
    MessageWindowCloseAll
    // "Cress: OK. So as for the replacement\nGym Leader...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, StriatonCity10_Text_CressOkReplacementGym, 2, 0, 0
    MessageWindowCloseAll
    EvCameraMoveTo 9694, 0, 0xecf27, 0x78000, 0x48000, 0x38000, 30
    FadeOutBlack
    FadeWait
    EvCameraWait
    RTReserveScript SCRIPT_ID(StriatonCity2_Event_TrioBadgeTalk)
    EvCameraRebind
    EvCameraEnd
    MapChangeCore ZONE_STRIATON_CITY_2, 11, 0, 3, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

StriatonCity10_Movement_GymLeadersTalk_Npc0_3:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

StriatonCity10_Movement_GymLeadersTalk_Npc3_2:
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

StriatonCity10_Movement_GymLeadersTalk_Npc5:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

StriatonCity10_Movement_GymLeadersTalk_Npc4:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

StriatonCity10_Movement_GymLeadersTalk_Npc0_5:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

StriatonCity10_Movement_GymLeadersTalk_Npc0_2:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

StriatonCity10_Movement_GymLeadersTalk_Npc0_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

StriatonCity10_Movement_GymLeadersTalk_Npc1_1:
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd

StriatonCity10_Movement_GymLeadersTalk_Npc0_4:
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_STAY_WALK_22F_INIT, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd

StriatonCity10_Movement_GymLeadersTalk_Player:
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    MoveEnd

StriatonCity10_Movement_GymLeadersTalk_Npc1_2:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_LEFT_16F, 1
    MoveEnd
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

StriatonCity10_Movement_GymLeadersTalk_Npc3_1:
    Move MOVEMENT_CLEAR_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_ANIM_WAIT_END_INIT12_ANIM_WAIT_END_STOP, 1
    MoveEnd

StriatonCity10_Movement_GymLeadersTalk_Npc3_3:
    Move MOVEMENT_ANIM_WAIT_END_INIT12_ANIM_WAIT_END, 1
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    MoveEnd
