#include "asm/field_script.inc"
#include "text/script/humilau_city_gym.h"

    ScriptEntry HumilauCityGym_Npc_Marlon
    ScriptEntry HumilauCityGym_Npc_Guide
    ScriptEntry HumilauCityGym_Bg_GymSign
    ScriptEntry HumilauCityGym_Trigger_GymWarning
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

HumilauCityGym_Npc_Marlon:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    TrainerCardHasBadge 0x8008, 7
    VMStackPush 0x8008
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0051
    VMCall L_009C
    VMJump L_0096

L_0051:
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0080
    // "Uihaa!"
    ActorMessage MSGFILE_SCRIPT, HumilauCityGym_Text_Uihaa, 0, 0, 0
    MessageWaitAdvance
    ActorMessageClose
    VMCall L_0250
    VMJump L_0096

L_0080:
    // "Waves can be rough or calm,\nbut it's still the same sea![f000]븁\u0000\nEh, there're lots of ways\nto look at the same thing!"
    ActorMessage MSGFILE_SCRIPT, HumilauCityGym_Text_WavesCanRoughCalm, 0, 0, 0
    MessageWaitAdvance
    ActorMessageClose
    VMCall L_0250

L_0096:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_009C:
    // "Sup! Here already, huh?[f000]븁\u0000\nYou look strong!\nShoots! Let's start![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, HumilauCityGym_Text_SupHereAlreadyHuh, 0, 0
    ActorMessageClose
    WorkSetConst 0x8023, 0
    GameGetDifficulty 0x8023
    VMStackPush 0x8023
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00D3
    CallTrainerBattle TRAINER_LEADER_MARLON_2, 0, 0
    VMJump L_00DB

L_00D3:
    CallTrainerBattle TRAINER_LEADER_MARLON, 0, 0

L_00DB:
    WorkSetConst 0x8023, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0100
    CallTrainerBattleEnd
    VMJump L_0102

L_0100:
    CallTrainerLose

L_0102:
    // "Marlon: You don't just look\nstrong, you're strong fo' reals![f000]븁\u0000\nEh, I was swept away, too![f000]븁\u0000\nOh yeah, yo. I was so surprised that\nI forgot! I gotta give this to you![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, HumilauCityGym_Text_MarlonDontJustLook, 0, 0
    ActorMessageClose
    TrainerCardSaveGymVictoryParty 7
    TrainerCardAddBadge 7
    WordSetPlayerName 0
    MEPlay SEQ_ME_BADGE
    WorkSetConst 0x8024, 0
    TrainerCardGetSex 0x8024
    VMStackPush 0x8024
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0144
    PlayFieldEffect FIELD_3D_CUTIN_BADGE_WAVE_MALE
    VMJump L_0148

L_0144:
    PlayFieldEffect FIELD_3D_CUTIN_BADGE_WAVE_FEMALE

L_0148:
    MEWait
    WorkSetConst 0x8024, 0
    // "[f000]Ā\u0001\u0000 received the Wave Badge\nfrom Marlon![f000]븁\u0000"
    SystemMessage HumilauCityGym_Text_ReceivedWaveBadgeFrom, 0
    SystemMessageClose
    // "That's the Wave Badge,\nthe Unova region's new[f000]븀\u0000\nGym Badge! Pretty sweet, right?[f000]븁\u0000\nNow you got all eight Badges,\nso you can be tight with any Pokémon![f000]븁\u0000\nOh yeah, got a TM for you, too![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, HumilauCityGym_Text_ThatsWaveBadgeUnova, 0, 0
    ActorMessageClose
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 382
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "So Scald sometimes burns\nthe target, 'K.[f000]븁\u0000\nOh, and you can even use\nit when you're all frozen and[f000]븀\u0000\nchillin' and stuff![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, HumilauCityGym_Text_ScaldSometimesBurnsTarget, 0, 0
    // "Shoots! I'm off then!\nHope it's useful![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, HumilauCityGym_Text_ShootsImOffThen, 0, 0
    ActorMessageClose
    TrainerFlagSet TRAINER_ACE_TRAINER_DOYLE
    TrainerFlagSet TRAINER_ACE_TRAINER_ENZIO
    TrainerFlagSet TRAINER_ACE_TRAINER_SANTINO
    TrainerFlagSet TRAINER_ACE_TRAINER_MELINA
    TrainerFlagSet TRAINER_ACE_TRAINER_JEANNE
    TrainerFlagSet TRAINER_ACE_TRAINER_SABLE
    FlagSet EVENT_FLAG_BEAT_MARLON_HUMILAU_GYM
    WorkSetConst EVENT_WORK_HUMILAU_CITY_MARLON_TALK_STATE, 1
    WorkSetConst EVENT_WORK_ROUTE_22_COLRESS_TERRAKION_STATE, 1
    FlagReset EVENT_FLAG_ROUTE_22_HIDE_TERRAKION
    FlagSet EVENT_FLAG_HUMILAU_CITY_GYM_HIDE_MARLON
    HollowRivalSetValue 1, 27
    PlayerGetDirection 0x8020
    ActorCommandExec 0, HumilauCityGym_Movement_Marlon_Npc0_1
    VMStackPush 0x8020
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01FD
    ActorCommandExec 255, HumilauCityGym_Movement_Marlon_Player_1
    VMJump L_022C

L_01FD:
    VMStackPush 0x8020
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMStackPush 0x8020
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMStackCmp CMP_OR
    VMJumpIf CMP_STACK, L_022C
    VMSleep 4
    ActorCommandExec 255, HumilauCityGym_Movement_Marlon_Player_2

L_022C:
    ActorCommandWait
    ActorJumpToGPosition 0, 16, 65532, 1
    HumilauGymPlayLeaderSplash
    ActorCommandExec 0, HumilauCityGym_Movement_Marlon_Npc0_2
    ActorCommandWait
    VMSleep 35
    HumilauGymPlayLeaderWaves
    VMSleep 80
    VMReturn

L_0250:
    PlayerGetDirection 0x8020
    ActorCommandExec 0, HumilauCityGym_Movement_Marlon_Npc0_1
    VMStackPush 0x8020
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_027D
    ActorCommandExec 255, HumilauCityGym_Movement_Marlon_Player_1
    VMJump L_02AC

L_027D:
    VMStackPush 0x8020
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMStackPush 0x8020
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMStackCmp CMP_OR
    VMJumpIf CMP_STACK, L_02AC
    VMSleep 4
    ActorCommandExec 255, HumilauCityGym_Movement_Marlon_Player_2

L_02AC:
    ActorCommandWait
    ActorJumpToGPosition 0, 16, 65532, 1
    HumilauGymPlayLeaderSplash
    ActorCommandExec 0, HumilauCityGym_Movement_Marlon_Npc0_2
    ActorCommandWait
    VMSleep 35
    HumilauGymPlayLeaderWaves
    VMSleep 80
    VMReturn

HumilauCityGym_Trigger_GymWarning:
    ActorsPauseAll
    ActorCommandExec 7, HumilauCityGym_Movement_GymWarning_Npc7
    VMSleep 16
    ActorCommandExec 255, HumilauCityGym_Movement_GymWarning_Player_1
    ActorCommandWait
    // "If you're looking for the Gym Leader,\nhe went swimming off into the ocean[f000]븀\u0000\nyelling about the sea![f000]븁\u0000\nPlease look for him if you'd like."
    ActorMessage MSGFILE_SCRIPT, HumilauCityGym_Text_IfYoureLookingGym, 7, 0, 0
    MessageWaitAdvance
    ActorMessageClose
    ActorCommandExec 7, HumilauCityGym_Movement_GymWarning_Player_1
    ActorCommandExec 255, HumilauCityGym_Movement_GymWarning_Player_2
    ActorCommandWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

HumilauCityGym_Movement_GymWarning_Npc7:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

HumilauCityGym_Npc_Guide:
    ActorsPauseAll
    VMStackPush EVENT_WORK_HUMILAU_CITY_MARLON_GYM_WARNING_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_034B
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "If you're looking for the Gym Leader,\nhe went swimming off into the ocean[f000]븀\u0000\nyelling about the sea![f000]븁\u0000\nPlease look for him if you'd like."
    ParentActorMessage MSGFILE_SCRIPT, HumilauCityGym_Text_IfYoureLookingGym, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_03EF

L_034B:
    TrainerCardHasBadge 0x8008, 7
    VMStackPush 0x8008
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03DB
    VMStackPushFlag EVENT_FLAG_HUMILAU_CITY_GYM_TALKED_TO_GUIDE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03C1
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "This Gym may feel like a resort,\nbut the Gym Leader's no picnic![f000]븁\u0000\nThis is a present from me.\nPlease focus and prepare![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, HumilauCityGym_Text_GymMayFeelLike, 0, 0
    ActorMessageClose
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 30
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "In Humilau's Pokémon Gym,\nyou proceed by hopping on the lily pads[f000]븀\u0000\nand sliding across the water's surface.[f000]븁\u0000\nHere's another piece of advice![f000]븁\u0000\nWater-type Pokémon really don't\nlike Electric- or Grass-type moves![f000]븁\u0000\nBut I'm sure the Gym Leader\nhas planned for that!"
    ParentActorMessage MSGFILE_SCRIPT, HumilauCityGym_Text_HumilausPokemonGymProceed, 0, 0
    LastKeyWait
    ActorMessageClose
    FlagSet EVENT_FLAG_HUMILAU_CITY_GYM_TALKED_TO_GUIDE
    VMJump L_03D5

L_03C1:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "In Humilau's Pokémon Gym,\nyou proceed by hopping on the lily pads[f000]븀\u0000\nand sliding across the water's surface.[f000]븁\u0000\nHere's another piece of advice![f000]븁\u0000\nWater-type Pokémon really don't\nlike Electric- or Grass-type moves![f000]븁\u0000\nBut I'm sure the Gym Leader\nhas planned for that!"
    ParentActorMessage MSGFILE_SCRIPT, HumilauCityGym_Text_HumilausPokemonGymProceed, 0, 0
    LastKeyWait
    ActorMessageClose

L_03D5:
    VMJump L_03EF

L_03DB:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Marlon's swimming around, isn't he..."
    ParentActorMessage MSGFILE_SCRIPT, HumilauCityGym_Text_MarlonsSwimmingAroundIsnt, 0, 0
    LastKeyWait
    ActorMessageClose

L_03EF:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

HumilauCityGym_Bg_GymSign:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    TrainerCardHasBadge 0x8008, 7
    VMStackPush 0x8008
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0425
    // "Humilau City Pokémon Gym[f000]븁\u0000\nGym Leader: Marlon\nCertified Trainers:[f000]븀\u0000\n[f000]Ā\u0001\u0001"
    InfoMessage HumilauCityGym_Text_HumilauCityPokemonGym, 2
    VMJump L_042A

L_0425:
    // "Humilau City Pokémon Gym[f000]븁\u0000\nGym Leader: Marlon\nCertified Trainers:[f000]븀\u0000\n[f000]Ā\u0001\u0000, [f000]Ā\u0001\u0001"
    InfoMessage HumilauCityGym_Text_HumilauCityPokemonGym_2, 2

L_042A:
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

HumilauCityGym_Movement_Marlon_Npc0_1:
    Move MOVEMENT_WALK_UP_4F, 2
    MoveEnd

HumilauCityGym_Movement_Marlon_Player_1:
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_LEFT_4F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

HumilauCityGym_Movement_Marlon_Npc0_2:
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    MoveEnd

HumilauCityGym_Movement_GymWarning_Player_2:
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

HumilauCityGym_Movement_Marlon_Player_2:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

HumilauCityGym_Movement_GymWarning_Player_1:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
