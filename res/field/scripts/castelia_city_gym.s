#include "asm/field_script.inc"
#include "text/script/castelia_city_gym.h"

    ScriptEntry CasteliaCityGym_Event_InsectEffect
    ScriptEntry CasteliaCityGym_Event_Placeholder
    ScriptEntry CasteliaCityGym_Event_ExitToGym2
    ScriptEntry CasteliaCityGym_Event_InsectObject
    ScriptEntry CasteliaCityGym_Event_Placeholder2
    ScriptEntry CasteliaCityGym_Trigger_HarlequinJackBattle
    ScriptEntry CasteliaCityGym_Npc_HarlequinHiding
    ScriptEntry CasteliaCityGym_Npc_GymGuideClyde
    ScriptEntry CasteliaCityGym_Bg_GymSign
    ScriptEntry CasteliaCityGym_Init_PlaceActors
    ScriptEntriesEnd

CasteliaCityGym_Init_PlaceActors:
    VMStackPushFlag EVENT_FLAG_0x010a
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_CASTELIA_CITY_GYM_HARLEQUIN_JACK_BATTLE_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_005F
    ActorSetGPosition 0, 25, 20, 17, 2
    VMJump L_008E

L_005F:
    VMStackPushFlag EVENT_FLAG_0x010a
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_CASTELIA_CITY_GYM_HARLEQUIN_JACK_BATTLE_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_008E
    ActorSetGPosition 0, 27, 20, 16, 1

L_008E:
    VMHalt

CasteliaCityGym_Event_InsectEffect:
    WorkSetConst 0x8020, 0
    PlayerGetDirection 0x8020
    GymInsectShowEffect
    WorkCmpConst 0x8020, 0
    VMJumpIf CMP_EQ, L_00AF
    VMJump L_00BD

L_00AF:
    ActorCommandExec 255, CasteliaCityGym_Movement_InsectEffect_Player_1
    VMJump L_00FF

L_00BD:
    WorkCmpConst 0x8020, 2
    VMJumpIf CMP_EQ, L_00D0
    VMJump L_00DE

L_00D0:
    ActorCommandExec 255, CasteliaCityGym_Movement_InsectEffect_Player_2
    VMJump L_00FF

L_00DE:
    WorkCmpConst 0x8020, 3
    VMJumpIf CMP_EQ, L_00F1
    VMJump L_00FF

L_00F1:
    ActorCommandExec 255, CasteliaCityGym_Movement_InsectEffect_Player_3
    VMJump L_00FF

L_00FF:
    ActorCommandWait
    ActorCommandExec 255, CasteliaCityGym_Movement_InsectEffect_Player_4
    ActorCommandWait
    WorkSetConst 0x8020, 0
    VMHalt

CasteliaCityGym_Event_Placeholder:
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkGet 0x8021, 0x8000
    WorkGet 0x8022, 0x8001
    ActorCommandExec 255, CasteliaCityGym_Movement_Placeholder_Player_1
    ActorCommandWait
    WorkCmpConst 0x8022, 1
    VMJumpIf CMP_EQ, L_0148
    VMJump L_0156

L_0148:
    ActorCommandExec 255, CasteliaCityGym_Movement_Placeholder_Player_2
    VMJump L_0198

L_0156:
    WorkCmpConst 0x8022, 2
    VMJumpIf CMP_EQ, L_0169
    VMJump L_0177

L_0169:
    ActorCommandExec 255, CasteliaCityGym_Movement_Placeholder_Player_3
    VMJump L_0198

L_0177:
    WorkCmpConst 0x8022, 3
    VMJumpIf CMP_EQ, L_018A
    VMJump L_0198

L_018A:
    ActorCommandExec 255, CasteliaCityGym_Movement_Placeholder_Player_4
    VMJump L_0198

L_0198:
    SEPlay SEQ_SE_GYM_M03
    ActorCommandWait
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8021, 0
    VMHalt

CasteliaCityGym_Event_ExitToGym2:
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0
    WorkGet 0x8023, 0x8000
    VMStackPush 0x8023
    VMStackPushConst 14
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01E3
    MapChangeCore ZONE_CASTELIA_CITY_GYM_2, 15, 65535, 20, 0
    VMJump L_01EF

L_01E3:
    MapChangeCore ZONE_CASTELIA_CITY_GYM_2, 9, 65535, 13, 0

L_01EF:
    FadeInBlackQ
    FadeWait
    ActorCommandExec 255, CasteliaCityGym_Movement_ExitToGym2_Player
    SEPlay SEQ_SE_GYM_M03
    ActorCommandWait
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8023, 0
    VMHalt

CasteliaCityGym_Event_InsectObject:
    ActorCommandExec 255, CasteliaCityGym_Movement_Placeholder_Player_1
    ActorCommandWait
    VMStackPushFlag EVENT_FLAG_CASTELIA_CITY_GYM_FOUND_INSECT_OBJECT
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_023A
    GymInsectPlayObject 0
    VMCall L_025A
    FlagSet EVENT_FLAG_CASTELIA_CITY_GYM_FOUND_INSECT_OBJECT

L_023A:
    ActorCommandExec 255, CasteliaCityGym_Movement_InsectObject_Player
    SEPlay SEQ_SE_GYM_M03
    ActorCommandWait
    VMHalt

CasteliaCityGym_Event_Placeholder2:
    ActorCommandExec 255, CasteliaCityGym_Movement_Placeholder2_Player
    SEPlay SEQ_SE_GYM_M03
    ActorCommandWait
    VMHalt

L_025A:
    SEPlay SEQ_SE_GYM_M04
    VMSleep 5
    SEPlay SEQ_SE_GYM_M04
    VMSleep 5
    SEPlay SEQ_SE_GYM_M04
    VMSleep 7
    SEPlay SEQ_SE_GYM_M05
    VMSleep 28
    SEPlay SEQ_SE_GYM_M06
    VMReturn

CasteliaCityGym_Movement_InsectEffect_Player_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    Move MOVEMENT_STAY_WALK_UP_2F, 2
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_EXCLAMATION_MARK, 1
    Move MOVEMENT_WALK_UP_2F, 2
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_UP_6F, 1
    MoveEnd

CasteliaCityGym_Movement_InsectEffect_Player_2:
    Move MOVEMENT_WALK_DOWN_6F, 1
    Move MOVEMENT_STAY_WALK_LEFT_2F, 2
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_EXCLAMATION_MARK, 1
    Move MOVEMENT_WALK_LEFT_2F, 2
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_UP_6F, 1
    MoveEnd

CasteliaCityGym_Movement_InsectEffect_Player_3:
    Move MOVEMENT_WALK_DOWN_6F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_2F, 2
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_EXCLAMATION_MARK, 1
    Move MOVEMENT_WALK_RIGHT_2F, 2
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_UP_6F, 1
    MoveEnd

CasteliaCityGym_Movement_Placeholder_Player_2:
    Move MOVEMENT_JUMP_RIGHT_2_G16F, 1
    MoveEnd

CasteliaCityGym_Movement_Placeholder_Player_3:
    Move MOVEMENT_WAIT_1F, 1
    MoveEnd

CasteliaCityGym_Movement_Placeholder_Player_4:
    Move MOVEMENT_WAIT_2F, 1
    MoveEnd

CasteliaCityGym_Movement_ExitToGym2_Player:
    Move MOVEMENT_JUMP_LEFT_1_G8F, 1
    MoveEnd

CasteliaCityGym_Movement_InsectObject_Player:
    Move MOVEMENT_CLEAR_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_JUMP_RIGHT_2_G16F, 1
    MoveEnd

CasteliaCityGym_Movement_Placeholder2_Player:
    Move MOVEMENT_CLEAR_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_1F, 1
    MoveEnd

CasteliaCityGym_Movement_InsectEffect_Player_4:
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    MoveEnd

CasteliaCityGym_Movement_Placeholder_Player_1:
    Move MOVEMENT_CLEAR_FACE_DIRECTION_LOCK_FLAG, 1
    MoveEnd

CasteliaCityGym_Trigger_HarlequinJackBattle:
    ActorsPauseAll
    GymInsectPlayObject 1
    ActorCommandExec 255, CasteliaCityGym_Movement_HarlequinJackBattle_Player
    VMCall L_025A
    ActorCommandWait
    FlagSet EVENT_FLAG_0x010a
    TrainerBGMPlayPush TRAINER_HARLEQUIN_JACK
    ActorCommandExec 0, CasteliaCityGym_Movement_HarlequinJackBattle_Harlequin233_1
    ActorCommandWait
    // "When the cocoon breaks open,\nthe one that pops out is--moi![f000]븁\u0000\nOn that note, have a battle with moi![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCityGym_Text_WhenCocoonBreaksOpen, 0, 0, 0
    ActorMessageClose
    CallTrainerBattle TRAINER_HARLEQUIN_JACK, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0385
    CallTrainerBattleEnd
    VMJump L_038B

L_0385:
    FlagReset EVENT_FLAG_0x010a
    CallTrainerLose

L_038B:
    // "Hiding makes battle instincts dull,\nyou know.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCityGym_Text_HidingMakesBattleInstincts, 0, 0, 0
    ActorMessageClose
    ActorCommandExec 0, CasteliaCityGym_Movement_HarlequinJackBattle_Harlequin233_2
    ActorCommandWait
    WorkSetConst EVENT_WORK_CASTELIA_CITY_GYM_HARLEQUIN_JACK_BATTLE_STATE, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

CasteliaCityGym_Movement_HarlequinJackBattle_Player:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

CasteliaCityGym_Movement_HarlequinJackBattle_Harlequin233_1:
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

CasteliaCityGym_Movement_HarlequinJackBattle_Harlequin233_2:
    Move MOVEMENT_WALK_RIGHT_8F, 2
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

CasteliaCityGym_Npc_HarlequinHiding:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Hiding makes battle instincts dull,\nyou know."
    ActorMessage MSGFILE_SCRIPT, CasteliaCityGym_Text_HidingMakesBattleInstincts_2, 0, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCityGym_Npc_GymGuideClyde:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    TrainerCardHasBadge 0x8008, 2
    VMStackPush 0x8008
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_047E
    VMStackPushFlag EVENT_FLAG_CASTELIA_CITY_GYM_TALKED_TO_GUIDE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_046A
    // "Clyde: Hello! You're probably\ntired from wandering all over[f000]븀\u0000\nthe crowded streets of Castelia City[f000]븀\u0000\nlooking for Team Plasma and[f000]븀\u0000\nthe Gym Leader.[f000]븁\u0000\nSo, here,\nI'll give you this![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCityGym_Text_ClydeHelloYoureProbably, 0, 0
    ActorMessageClose
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 30
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "The theme of this Gym\nis none other than cocoons![f000]븁\u0000\nYou head upward by going inside\nthe cocoons and traveling[f000]븀\u0000\nup the threads![f000]븁\u0000\nThe threads are definitely\nconnected to Burgh...eventually!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCityGym_Text_ThemeGymNoneOther, 0, 0
    LastKeyWait
    ActorMessageClose
    FlagSet EVENT_FLAG_CASTELIA_CITY_GYM_TALKED_TO_GUIDE
    VMJump L_0478

L_046A:
    // "The theme of this Gym\nis none other than cocoons![f000]븁\u0000\nYou head upward by going inside\nthe cocoons and traveling[f000]븀\u0000\nup the threads![f000]븁\u0000\nThe threads are definitely\nconnected to Burgh...eventually!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCityGym_Text_ThemeGymNoneOther, 0, 0
    LastKeyWait
    ActorMessageClose

L_0478:
    VMJump L_048C

L_047E:
    // "Wow! That's amazing![f000]븁\u0000\nYou swatted aside our Gym Leader\nBurgh's tricky attacks...[f000]븁\u0000\nI can barely imagine how much\nstronger you're going to get!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCityGym_Text_WowThatsAmazingSwatted, 0, 0
    LastKeyWait
    ActorMessageClose

L_048C:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCityGym_Bg_GymSign:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    TrainerCardHasBadge 0x8008, 2
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    VMStackPush 0x8008
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_04C5
    WordSetPlayerName 0
    // "Castelia Pokémon Gym[f000]븁\u0000\nGym Leader: Burgh\nCertified Trainers:"
    InfoMessage CasteliaCityGym_Text_CasteliaPokemonGymGym, 2
    VMJump L_04E8

L_04C5:
    VMStackPushFlag EVENT_FLAG_ARRIVED_NIMBASA_CITY
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_04E3
    // "Castelia Pokémon Gym[f000]븁\u0000\nGym Leader: Burgh\nCertified Trainers:[f000]븀\u0000\n[f000]Ā\u0001\u0000"
    InfoMessage CasteliaCityGym_Text_CasteliaPokemonGymGym_2, 2
    VMJump L_04E8

L_04E3:
    // "Castelia Pokémon Gym[f000]븁\u0000\nGym Leader: Burgh\nCertified Trainers:[f000]븀\u0000\n[f000]Ā\u0001\u0000, [f000]Ā\u0001\u0001"
    InfoMessage CasteliaCityGym_Text_CasteliaPokemonGymGym_3, 2

L_04E8:
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
