#include "asm/field_script.inc"
#include "text/script/icirrus_city_4.h"

    ScriptEntry IcirrusCity4_Npc_TvFan
    ScriptEntry IcirrusCity4_Npc_QuizFan
    ScriptEntry IcirrusCity4_Npc_SchoolKid
    ScriptEntry IcirrusCity4_Init_Daily
    ScriptEntry IcirrusCity4_Init_TvShow
    ScriptEntry IcirrusCity4_Init_Position
    ScriptEntriesEnd

IcirrusCity4_Init_Daily:
    VMStackPushFlag EVENT_FLAG_DAILY_0x0ac5
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0039
    WorkSetConst EVENT_WORK_LOCAL_00, 1
    VMJump L_003F

L_0039:
    WorkSetConst EVENT_WORK_LOCAL_00, 0

L_003F:
    FlagSet EVENT_FLAG_DAILY_0x0ac5
    VMHalt

IcirrusCity4_Init_Position:
    VMStackPush EVENT_WORK_LOCAL_00
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00AC
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    ActorGetGPosition 0, 0x8020, 0x8021
    ActorSetGPosition 0, 0x8020, 0, 0x8021, 1
    ActorGetGPosition 2, 0x8020, 0x8021
    ActorSetGPosition 2, 0x8020, 0, 0x8021, 1
    ActorGetGPosition 1, 0x8020, 0x8021
    ActorSetGPosition 1, 0x8020, 0, 0x8021, 1
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8020, 0

L_00AC:
    VMHalt

IcirrusCity4_Init_TvShow:
    ActorsPauseAll
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8026, 0
    WorkSetConst 0x8027, 0
    WorkSetConst EVENT_WORK_LOCAL_00, 0
    WorkSetConst 0x8028, 0
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00FF
    WorkSetConst 0x8028, 0
    VMJump L_0105

L_00FF:
    WorkSetConst 0x8028, 1

L_0105:
    PepQuizGenerate 0x8028, 0x8025, 0x8026, 0x8027
    WorkSetConst 0x8028, 0
    WordSetPlayerName 0
    ActorCommandExec 0, IcirrusCity4_Movement_TvShow_Npc0_1
    ActorCommandWait
    BGMPlay SEQ_BGM_E_TSURETEKE2
    ActorCommandExec 0, IcirrusCity4_Movement_TvShow_Npc0_2
    ActorCommandWait
    // "Wye: Hi!\nThis way, pleeeeease![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity4_Text_WyeHiWayPleeeeease, 0, 0, 0
    ActorMessageClose
    ActorCommandExec 0, IcirrusCity4_Movement_TvShow_Npc0_3
    ActorCommandExec 255, IcirrusCity4_Movement_TvShow_Player_1
    ActorCommandWait
    ActorCommandExec 1, IcirrusCity4_Movement_TvShow_Npc1
    ActorCommandExec 2, IcirrusCity4_Movement_TvShow_SchoolKidF_1
    ActorCommandWait
    ActorCommandExec 0, IcirrusCity4_Movement_TvShow_Npc0_4
    ActorCommandWait
    // "Wye: Exciting! Thrilling! Zippy! Chilling!\nIt's “Pep Quiz\"![f000]븁\u0000\nToday's challenger is--this person![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity4_Text_WyeExcitingThrillingZippy, 0, 0, 0
    ActorMessageClose
    // "Aha: Hiya, welcome![f000]븁\u0000\n“Pep Quiz\" starts NOW![f000]븁\u0000\nAnswer lots of quizzy questions,\nand watch your brain get brainier![f000]븁\u0000\nLet's start...with...a question![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity4_Text_AhaHiyaWelcomePep, 1, 0, 0
    ActorMessageClose
    ActorCommandExec 2, IcirrusCity4_Movement_TvShow_SchoolKidF_2
    ActorCommandWait
    // "Ditoh: Good luck![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity4_Text_DitohGoodLuck, 2, 0, 0
    ActorMessageClose
    // "Aha: A question![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity4_Text_AhaQuestion, 1, 0, 0
    MEPlay SEQ_ME_QUIZ
    MEWait
    ActorMessage MSGFILE_SCRIPT, 0x8025, 1, 0, 0
    ActorMessageClose
    ActorCommandExec 0, IcirrusCity4_Movement_TvShow_Npc0_5
    ActorCommandWait
    // "Wye: Oh, my! It's tremendously difficult!\nCan the challenger answer this?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity4_Text_WyeOhItsTremendously, 0, 0, 0
    ActorMessageClose
    ActorCommandExec 2, IcirrusCity4_Movement_TvShow_SchoolKidF_3
    ActorCommandWait
    // "Ditoh: H-i-n-t! H-i-n-t![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity4_Text_DitohHNT, 2, 0, 0
    ActorMessageClose
    // "Aha: Oh-oh. The audience\nis asking for a hint![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity4_Text_AhaOhOhAudience, 1, 0, 0
    ActorMessageClose
    // "Wye: OK.\nI'll give you a hint![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity4_Text_WyeOkIllGive, 0, 0, 0
    ActorMessage MSGFILE_SCRIPT, 0x8026, 0, 0, 0
    ActorMessageClose
    // "Aha: Ha ha, this is a good hint!\nChallenger, please answer![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity4_Text_AhaHaHaGood, 1, 0, 0
    ActorMessage MSGFILE_SCRIPT, 0x8025, 1, 0, 0
    ActorMessageClose
    FadeOutBlackQ
    FadeWait
    FieldClose
    CallPhraseSelect 4, 0x8022, 0x8023, 0x8010
    FieldOpen
    FadeInBlackQ
    FadeWait
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0280
    VMStackPush 0x8022
    VMStackPush 0x8027
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_027A
    WorkSetConst 0x8010, 1
    VMJump L_0280

L_027A:
    WorkSetConst 0x8010, 0

L_0280:
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02F1
    SEPlay SEQ_SE_FLD_41
    SEWait
    // "Aha: Woo-hoo!\nThat is c-o-r-r-e-c-t![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity4_Text_AhaWooHooC, 1, 0, 0
    ActorMessageClose
    ActorCommandExec 0, IcirrusCity4_Movement_TvShow_Npc0_6
    ActorCommandWait
    // "Wye: You go! Yeah, you do![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity4_Text_WyeGoYeah, 0, 0, 0
    ActorMessageClose
    ActorCommandExec 2, IcirrusCity4_Movement_TvShow_SchoolKidF_3
    ActorCommandWait
    // "Ditoh: Yeah! Yeah! Good hustle![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity4_Text_DitohYeahYeahGood, 2, 0, 0
    ActorMessageClose
    // "Aha: Congratulations![f000]븁\u0000\nNow--THIS is a prize.\nIt's an Antidote![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity4_Text_AhaCongratulationsNowPrize, 1, 0, 0
    ActorMessageClose
    WorkSetConst 0x8024, 18
    VMJump L_0349

L_02F1:
    SEPlay SEQ_SE_FLD_42
    SEWait
    // "Aha: Oh, no. Too bad!\nThat's not right, 'cause you are wrong![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity4_Text_AhaOhNoToo, 1, 0, 0
    ActorMessageClose
    ActorCommandExec 0, IcirrusCity4_Movement_TvShow_Npc0_7
    ActorCommandWait
    // "Wye: Aww... Sadness...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity4_Text_WyeAwwSadness, 0, 0, 0
    ActorMessageClose
    ActorCommandExec 2, IcirrusCity4_Movement_TvShow_SchoolKidF_3
    ActorCommandWait
    // "Ditoh: Good hustle!\nGustle! Gustle![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity4_Text_DitohGoodHustleGustle, 2, 0, 0
    ActorMessageClose
    // "Aha: Yeah, you gustle![f000]븁\u0000\nHere ya go... Take this memento.\nIt's a Parlyz Heal![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity4_Text_AhaYeahGustleHere, 1, 0, 0
    ActorMessageClose
    WorkSetConst 0x8024, 22

L_0349:
    SEPlay SEQ_SE_FLD_10
    ActorNew 4, 5, 1, 251, 110, 0
    SEWait
    ActorCommandExec 255, IcirrusCity4_Movement_TvShow_Player_2
    ActorCommandWait
    ActorDelete 251
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 0x8024
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "Wye: Exciting! Thrilling! Zippy! Chilling!\nThat's “Pep Quiz\"![f000]븁\u0000\nSee ya tomorrow!"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity4_Text_WyeExcitingThrillingZippy_2, 0, 0, 0
    LastKeyWait
    ActorMessageClose
    BGMChangeMap
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

IcirrusCity4_Npc_TvFan:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Wye: I want to be on TV soon!"
    ParentActorMessage MSGFILE_SCRIPT, IcirrusCity4_Text_WyeWantTvSoon, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

IcirrusCity4_Npc_QuizFan:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Aha: Do you like quiz shows?"
    ParentActorMessage MSGFILE_SCRIPT, IcirrusCity4_Text_AhaLikeQuizShows, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

IcirrusCity4_Npc_SchoolKid:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Ditoh: Gussssssssstle!"
    ParentActorMessage MSGFILE_SCRIPT, IcirrusCity4_Text_DitohGussssssssstle, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

IcirrusCity4_Movement_TvShow_Npc0_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

IcirrusCity4_Movement_TvShow_Npc0_2:
    Move MOVEMENT_STAY_WALK_DOWN_4F, 3
    Move MOVEMENT_WALK_DOWN_4F, 3
    MoveEnd

IcirrusCity4_Movement_TvShow_Npc0_3:
    Move MOVEMENT_WALK_UP_8F, 4
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

IcirrusCity4_Movement_TvShow_Player_1:
    Move MOVEMENT_WALK_UP_8F, 4
    Move MOVEMENT_FACE_LEFT, 1
    MoveEnd

IcirrusCity4_Movement_TvShow_Npc0_4:
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

IcirrusCity4_Movement_TvShow_Player_2:
    Move MOVEMENT_WAIT_16F, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd

IcirrusCity4_Movement_TvShow_Npc1:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

IcirrusCity4_Movement_TvShow_SchoolKidF_1:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

IcirrusCity4_Movement_TvShow_SchoolKidF_2:
    Move MOVEMENT_STAY_WALK_LEFT_4F, 4
    MoveEnd

IcirrusCity4_Movement_TvShow_Npc0_5:
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_WAIT_15F, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_WAIT_15F, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_WAIT_15F, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_WAIT_15F, 1
    Move MOVEMENT_WALK_LEFT_4F, 1
    Move MOVEMENT_WALK_RIGHT_4F, 2
    Move MOVEMENT_WALK_LEFT_4F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

IcirrusCity4_Movement_TvShow_SchoolKidF_3:
    Move MOVEMENT_JUMP_UP_1_G8F, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_JUMP_UP_1_G8F, 1
    MoveEnd

IcirrusCity4_Movement_TvShow_Npc0_6:
    Move MOVEMENT_STAY_JUMP_RIGHT_8F, 1
    MoveEnd

IcirrusCity4_Movement_TvShow_Npc0_7:
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_WAIT_15F, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_WAIT_15F, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_WAIT_15F, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_WAIT_15F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
