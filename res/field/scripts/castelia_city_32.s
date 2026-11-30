#include "asm/field_script.inc"
#include "text/script/castelia_city_32.h"

    ScriptEntry CasteliaCity32_Npc_RoughneckWarning
    ScriptEntry CasteliaCity32_Npc_DancerJeanPaul
    ScriptEntry CasteliaCity32_Npc_GuitaristTinaBattle
    ScriptEntry CasteliaCity32_Trigger_RoughneckRickyBattle
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

CasteliaCity32_Trigger_RoughneckRickyBattle:
    ActorsPauseAll
    ActorCommandExec 2, CasteliaCity32_Movement_RoughneckRickyBattle_Npc2
    VMSleep 4
    ActorCommandExec 4, CasteliaCity32_Movement_RoughneckRickyBattle_Roughneck_1
    ActorCommandExec 3, CasteliaCity32_Movement_RoughneckRickyBattle_Roughneck_1
    ActorCommandWait
    PlayerGetGPosition 0x8021, 0x8022
    WorkSub 0x8022, 1
    ActorWalkRoute 4, 0x8021, 0x8022, 1, 8, 1
    ActorCommandWait
    ActorCommandExec 4, CasteliaCity32_Movement_RoughneckRickyBattle_Roughneck_2
    ActorCommandWait
    // "Hey! This is our secret spot![f000]븁\u0000\nYou can't come waltzin' in\nhere like you own the place![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity32_Text_HeyOurSecretSpot, 4, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_ROUGHNECK_RICKY, 0, 0
    VMCall L_0382
    // "You aren't one of us...\nBut I don't mind tough Trainers."
    ActorMessage MSGFILE_SCRIPT, CasteliaCity32_Text_ArentOneUsBut, 4, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_CASTELIA_CITY_32_ROUGHNECK_RICKY_BATTLE_STATE, 1
    TrainerFlagSet TRAINER_ROUGHNECK_RICKY
    ActorCommandExec 4, CasteliaCity32_Movement_RoughneckRickyBattle_Roughneck_3
    VMSleep 8
    ActorCommandExec 3, CasteliaCity32_Movement_RoughneckRickyBattle_Dancer
    VMSleep 4
    ActorCommandExec 255, CasteliaCity32_Movement_RoughneckRickyBattle_Player
    ActorCommandWait
    VMCall L_020B
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity32_Npc_RoughneckWarning:
    ActorsPauseAll
    VMStackPush EVENT_WORK_CASTELIA_CITY_32_ROUGHNECK_RICKY_BATTLE_STATE
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00FD
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I recognize toughness when I see it.\nSo you're one of us now!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity32_Text_RecognizeToughnessWhenSee, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0111

L_00FD:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "If you beat all three of us, maybe\nwe will let you be in our group."
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity32_Text_IfBeatAllThree, 0, 0
    LastKeyWait
    ActorMessageClose

L_0111:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity32_Npc_DancerJeanPaul:
    ActorsPauseAll
    TrainerFlagGet TRAINER_DANCER_JEAN_PAUL, EVENT_WORK_LOCAL_0F
    VMStackPush EVENT_WORK_CASTELIA_CITY_32_ROUGHNECK_RICKY_BATTLE_STATE
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_014C
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "You're our leader now, and Tina's\nthe second in command![f000]븀\u0000\nAll right! Let's dance!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity32_Text_YoureOurLeaderNow, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_018B

L_014C:
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0179
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "We've always stuck together!\nI'm not going to trust some outsider!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity32_Text_WeveAlwaysStuckTogether, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_018B

L_0179:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMCall L_020B
    VMCall L_0265

L_018B:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity32_Npc_GuitaristTinaBattle:
    ActorsPauseAll
    TrainerFlagGet TRAINER_GUITARIST_TINA, EVENT_WORK_LOCAL_0F
    TrainerFlagGet TRAINER_DANCER_JEAN_PAUL, EVENT_WORK_LOCAL_0E
    VMStackPush EVENT_WORK_CASTELIA_CITY_32_ROUGHNECK_RICKY_BATTLE_STATE
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01CC
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "New buildings create old places.[f000]븁\u0000\nGot it?\nEven Castelia City has an underbelly."
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity32_Text_NewBuildingsCreateOld, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0205

L_01CC:
    VMStackPush EVENT_WORK_LOCAL_0E
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01F9
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "If you want to battle me, you'll\nhave to defeat Jean-Paul first!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity32_Text_IfWantBattleYoull, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0205

L_01F9:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMCall L_0265

L_0205:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_020B:
    // "This worn-out lot is our paradise![f000]븁\u0000\nWe're not gonna let some stranger\ncome in and trash the place![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity32_Text_WornOutLotOur, 3, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_DANCER_JEAN_PAUL, 0, 0
    VMCall L_0382
    // "What's with you anyway?!\nYour fighting has a tight rhythm.[f000]븀\u0000\nI was groovin' with it before I knew it!"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity32_Text_WhatsAnywayFightingHas, 3, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 3, CasteliaCity32_Movement_GuitaristTinaBattle_Dancer
    VMSleep 8
    ActorCommandExec 2, CasteliaCity32_Movement_GuitaristTinaBattle_Npc2_1
    VMSleep 4
    ActorCommandExec 255, CasteliaCity32_Movement_GuitaristTinaBattle_Player
    ActorCommandWait
    WorkSetConst EVENT_WORK_CASTELIA_CITY_32_ROUGHNECK_RICKY_BATTLE_STATE, 2
    TrainerFlagSet TRAINER_DANCER_JEAN_PAUL
    VMReturn

L_0265:
    // "You made my crew cry![f000]븁\u0000\nI'm gonna pay you back in spades![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity32_Text_MadeCrewCryIm, 2, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_GUITARIST_TINA, 0, 0
    VMCall L_0382
    // "People like you deserve a Medal...[f000]븁\u0000\nOK. I've decided.\nYou're the new boss of this area!"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity32_Text_PeopleLikeDeserveMedal, 2, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 2, CasteliaCity32_Movement_GuitaristTinaBattle_Npc2_2
    ActorCommandWait
    MedalGive 95
    WorkSetConst EVENT_WORK_CASTELIA_CITY_32_ROUGHNECK_RICKY_BATTLE_STATE, 3
    TrainerFlagSet TRAINER_GUITARIST_TINA
    VMReturn

L_02AB:
    VMStackPush EVENT_WORK_CASTELIA_CITY_32_ROUGHNECK_RICKY_BATTLE_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02F4
    ActorSetGPosition 255, 17, 0, 6, 3
    ActorSetGPosition 2, 17, 0, 4, 1
    ActorSetGPosition 4, 18, 0, 6, 2
    ActorSetGPosition 3, 15, 0, 5, 1
    VMJump L_0380

L_02F4:
    VMStackPush EVENT_WORK_CASTELIA_CITY_32_ROUGHNECK_RICKY_BATTLE_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_033D
    ActorSetGPosition 255, 17, 0, 6, 2
    ActorSetGPosition 2, 17, 0, 4, 1
    ActorSetGPosition 4, 19, 0, 5, 1
    ActorSetGPosition 3, 16, 0, 6, 3
    VMJump L_0380

L_033D:
    VMStackPush EVENT_WORK_CASTELIA_CITY_32_ROUGHNECK_RICKY_BATTLE_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0380
    ActorSetGPosition 255, 17, 0, 6, 0
    ActorSetGPosition 2, 17, 0, 5, 1
    ActorSetGPosition 4, 19, 0, 5, 2
    ActorSetGPosition 3, 15, 0, 5, 3

L_0380:
    VMReturn

L_0382:
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03A7
    VMCall L_02AB
    CallTrainerBattleEnd
    VMJump L_03A9

L_03A7:
    CallTrainerLose

L_03A9:
    VMReturn
    .balign 4, 0

CasteliaCity32_Movement_RoughneckRickyBattle_Roughneck_3:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

CasteliaCity32_Movement_RoughneckRickyBattle_Dancer:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

CasteliaCity32_Movement_GuitaristTinaBattle_Dancer:
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

CasteliaCity32_Movement_GuitaristTinaBattle_Npc2_1:
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

CasteliaCity32_Movement_GuitaristTinaBattle_Npc2_2:
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

CasteliaCity32_Movement_GuitaristTinaBattle_Player:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

CasteliaCity32_Movement_RoughneckRickyBattle_Roughneck_2:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

CasteliaCity32_Movement_RoughneckRickyBattle_Player:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

CasteliaCity32_Movement_RoughneckRickyBattle_Roughneck_1:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

CasteliaCity32_Movement_RoughneckRickyBattle_Npc2:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
