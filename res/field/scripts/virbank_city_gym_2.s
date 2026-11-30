#include "asm/field_script.inc"
#include "text/script/virbank_city_gym_2.h"

    ScriptEntry VirbankCityGym2_Init_BadgeCheck
    ScriptEntry VirbankCityGym2_Init_Setup
    ScriptEntry VirbankCityGym2_Npc_RoxieBattle
    ScriptEntry VirbankCityGym2_Npc_Bandmate
    ScriptEntry VirbankCityGym2_Npc_GymTrainer
    ScriptEntry VirbankCityGym2_Npc_GymTrainer_2
    ScriptEntry VirbankCityGym2_Npc_GymGuide
    ScriptEntry VirbankCityGym2_Trigger_AfterGym
    ScriptEntry VirbankCityGym2_Npc_Dancer
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0

VirbankCityGym2_Init_BadgeCheck:
    TrainerCardHasBadge 0x8008, 1
    VMStackPush 0x8008
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00B3
    VMStackPushFlag EVENT_FLAG_VIRBANK_CITY_GYM_2_BEAT_GYM_TRAINER_A
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_007C
    WorkSetConst EVENT_WORK_LOCAL_00, 1
    WorkSetConst EVENT_WORK_LOCAL_03, 1
    VMJump L_0088

L_007C:
    WorkSetConst EVENT_WORK_LOCAL_00, 0
    WorkSetConst EVENT_WORK_LOCAL_03, 0

L_0088:
    VMStackPushFlag EVENT_FLAG_VIRBANK_CITY_GYM_2_BEAT_GYM_TRAINER_B
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00A7
    WorkSetConst EVENT_WORK_LOCAL_01, 1
    VMJump L_00AD

L_00A7:
    WorkSetConst EVENT_WORK_LOCAL_01, 0

L_00AD:
    VMJump L_00BF

L_00B3:
    WorkSetConst EVENT_WORK_LOCAL_00, 0
    WorkSetConst EVENT_WORK_LOCAL_01, 0

L_00BF:
    VMStackPushFlag EVENT_FLAG_VIRBANK_CITY_GYM_2_HIDE_ROXIE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00EA
    WorkSetConst EVENT_WORK_LOCAL_00, 1
    WorkSetConst EVENT_WORK_LOCAL_01, 1
    WorkSetConst EVENT_WORK_LOCAL_02, 1
    WorkSetConst EVENT_WORK_LOCAL_03, 1

L_00EA:
    VMHalt

VirbankCityGym2_Init_Setup:
    VMStackPush EVENT_WORK_LOCAL_00
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0103
    VirbankGymSetActorFlag 1

L_0103:
    VMStackPush EVENT_WORK_LOCAL_01
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_011A
    VirbankGymSetActorFlag 2

L_011A:
    VMHalt

VirbankCityGym2_Npc_RoxieBattle:
    ActorsPauseAll
    VMStackPush EVENT_WORK_LOCAL_00
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_LOCAL_01
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_OR
    VMJumpIf CMP_STACK, L_0157
    SEPlay SEQ_SE_MESSAGE
    WordSetPlayerName 0
    // "It's too loud!\nShe can't hear your voice!"
    InfoMessage VirbankCityGym2_Text_ItsTooLoudShe, 2
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_01CD

L_0157:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMCall L_0478
    TrainerCardHasBadge 0x8008, 1
    VMStackPush 0x8008
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0188
    VMCall L_01D3
    VMJump L_01CD

L_0188:
    VirbankGymStopModelAnimations 0
    VirbankGymStopModelAnimations 1
    VirbankGymStopModelAnimations 2
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01BD
    // "Your Pokémon WANTED this win![f000]븁\u0000\nKeep on going on like this,\nand do all sorts of stuff!"
    ActorMessage MSGFILE_SCRIPT, VirbankCityGym2_Text_PokemonWantedWinKeep, 0, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_01CD

L_01BD:
    // "Using the Pokémon I like and\ngetting through to people with[f000]븀\u0000\nthe music I like is who I am![f000]븁\u0000\nIf you can do what you enjoy\nin the way you want, then great![f000]븁\u0000\nJust be sure not to cause\nanyone any trouble!"
    ActorMessage MSGFILE_SCRIPT, VirbankCityGym2_Text_UsingPokemonLikeGetting, 0, 0, 0
    LastKeyWait
    ActorMessageClose

L_01CD:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_01D3:
    // "Get ready! I'm gonna knock\nsome sense outta ya![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VirbankCityGym2_Text_GetReadyImGonna, 0, 0, 1
    MessageWindowCloseAll
    WorkSetConst 0x8024, 0
    GameGetDifficulty 0x8024
    VMStackPush 0x8024
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_020C
    CallTrainerBattle TRAINER_LEADER_ROXIE_2, 0, 0
    VMJump L_0214

L_020C:
    CallTrainerBattle TRAINER_LEADER_ROXIE, 0, 0

L_0214:
    WorkSetConst 0x8024, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02B2
    FlagSet EVENT_FLAG_VIRBANK_CITY_GYM_2_HIDE_ROXIE
    FlagReset EVENT_FLAG_VIRBANK_CITY_GYM_2_HIDE_BANDMATE
    ActorDelete 0
    ActorAdd 4
    PlayerGetDirection 0x8010
    WorkCmpConst 0x8010, 1
    VMJumpIf CMP_EQ, L_0258
    VMJump L_0266

L_0258:
    ActorCommandExec 4, VirbankCityGym2_Movement_RoxieBattle_Npc4_1
    VMJump L_02A8

L_0266:
    WorkCmpConst 0x8010, 2
    VMJumpIf CMP_EQ, L_0279
    VMJump L_0287

L_0279:
    ActorCommandExec 4, VirbankCityGym2_Movement_RoxieBattle_Npc4_2
    VMJump L_02A8

L_0287:
    WorkCmpConst 0x8010, 3
    VMJumpIf CMP_EQ, L_029A
    VMJump L_02A8

L_029A:
    ActorCommandExec 4, VirbankCityGym2_Movement_RoxieBattle_Npc4_3
    VMJump L_02A8

L_02A8:
    ActorCommandWait
    CallTrainerBattleEnd
    VMJump L_02B4

L_02B2:
    CallTrainerLose

L_02B4:
    VMCall L_0478
    VirbankGymStopModelAnimations 0
    VirbankGymStopModelAnimations 1
    VirbankGymStopModelAnimations 2
    // "Sigh!\nWhat are you doing losing, Roxie?![f000]븁\u0000\nWell...\nI guess that means you're strong![f000]븁\u0000\nThis stinks,\nbut I gave it everything I had, and[f000]븀\u0000\nI feel revitalized and refreshed now![f000]븁\u0000\nHere!\nProof that you beat me![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VirbankCityGym2_Text_SighWhatDoingLosing, 4, 0, 0
    ActorMessageClose
    TrainerCardSaveGymVictoryParty 1
    TrainerCardAddBadge 1
    WordSetPlayerName 0
    MEPlay SEQ_ME_BADGE
    WorkSetConst 0x8025, 0
    TrainerCardGetSex 0x8025
    VMStackPush 0x8025
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_030A
    PlayFieldEffect FIELD_3D_CUTIN_BADGE_TOXIC_MALE
    VMJump L_030E

L_030A:
    PlayFieldEffect FIELD_3D_CUTIN_BADGE_TOXIC_FEMALE

L_030E:
    MEWait
    WorkSetConst 0x8025, 0
    // "[f000]Ā\u0001\u0000 received the\nToxic Badge from Roxie![f000]븁\u0000"
    SystemMessage VirbankCityGym2_Text_ReceivedToxicBadgeFrom, 0
    SystemMessageClose
    // "Two Badges![f000]븁\u0000\nNow Pokémon up to Lv. 30,\neven Pokémon you got in trades,[f000]븀\u0000\nwill realize how good you are[f000]븀\u0000\nand won't ignore your commands![f000]븁\u0000\nAlso, here!\nUse this TM![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VirbankCityGym2_Text_TwoBadgesNowPokemon, 4, 0, 0
    ActorMessageClose
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 336
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "TM09 is Venoshock!\nIt covers the target in[f000]븀\u0000\na special poisonous liquid![f000]븁\u0000\nEven better, if your target's already\npoisoned, it does double damage![f000]븀\u0000\nHeh heh! It almost packs too much[f000]븀\u0000\nof a punch!"
    ActorMessage MSGFILE_SCRIPT, VirbankCityGym2_Text_Tm09VenoshockCoversTarget, 4, 0, 0
    LastKeyWait
    ActorMessageClose
    TrainerFlagSet TRAINER_ROUGHNECK_NICKY
    TrainerFlagSet TRAINER_GUITARIST_BILLY_JO
    WorkSetConst EVENT_WORK_VIRBANK_CITY_GYM_2_AFTER_GYM_STATE, 1
    WorkSetConst EVENT_WORK_POKESTAR_STUDIOS_WELCOME_STATE, 1
    WorkSetConst EVENT_WORK_VIRBANK_CITY_STORY_STATE, 3
    FlagSet EVENT_FLAG_VIRBANK_CITY_HIDE_STUDIO_GUARD
    FlagSet EVENT_FLAG_BEAT_ROXIE_VIRBANK_GYM
    VMReturn

VirbankCityGym2_Npc_Bandmate:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Your Pokémon WANTED this win![f000]븁\u0000\nKeep on going on like this,\nand do all sorts of stuff!"
    ParentActorMessage MSGFILE_SCRIPT, VirbankCityGym2_Text_PokemonWantedWinKeep, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VirbankCityGym2_Npc_GymTrainer:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    WorkSetConst 0x8020, 178
    VMStackPushFlag EVENT_FLAG_VIRBANK_CITY_GYM_2_BEAT_GYM_TRAINER_A
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03CF
    VMCall L_04F9
    VMCall L_049D
    VMJump L_0404

L_03CF:
    VMCall L_050F
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03FE
    CallTrainerBattleEnd
    VMCall L_049D
    FlagSet EVENT_FLAG_VIRBANK_CITY_GYM_2_BEAT_GYM_TRAINER_A
    VMJump L_0400

L_03FE:
    CallTrainerLose

L_0400:
    TrainerFlagSet 0x8020

L_0404:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VirbankCityGym2_Npc_GymTrainer_2:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    WorkSetConst 0x8020, 179
    VMStackPushFlag EVENT_FLAG_VIRBANK_CITY_GYM_2_BEAT_GYM_TRAINER_B
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_043D
    VMCall L_04F9
    VMCall L_04D0
    VMJump L_0472

L_043D:
    VMCall L_050F
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_046C
    CallTrainerBattleEnd
    VMCall L_04D0
    FlagSet EVENT_FLAG_VIRBANK_CITY_GYM_2_BEAT_GYM_TRAINER_B
    VMJump L_046E

L_046C:
    CallTrainerLose

L_046E:
    TrainerFlagSet 0x8020

L_0472:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_0478:
    InteractiveSoundSwitchQuery 0x8010, 3
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_049B
    InteractiveSoundSwitchDisable 3
    WorkSetConst EVENT_WORK_LOCAL_02, 1

L_049B:
    VMReturn

L_049D:
    InteractiveSoundSwitchQuery 0x8010, 1
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_04CE
    InteractiveSoundSwitchDisable 1
    InteractiveSoundSwitchDisable 4
    VirbankGymSetActorFlag 1
    WorkSetConst EVENT_WORK_LOCAL_00, 1
    WorkSetConst EVENT_WORK_LOCAL_03, 1

L_04CE:
    VMReturn

L_04D0:
    InteractiveSoundSwitchQuery 0x8010, 2
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_04F7
    InteractiveSoundSwitchDisable 2
    VirbankGymSetActorFlag 2
    WorkSetConst EVENT_WORK_LOCAL_01, 1

L_04F7:
    VMReturn

L_04F9:
    TrainerGetMessageTypes 0x8021, 0x8022, 0x8023
    TrainerSayMessage 0x8020, 0x8022, 0x8011
    LastKeyWait
    ActorMessageClose
    VMReturn

L_050F:
    TrainerGetMessageTypes 0x8021, 0x8022, 0x8023
    TrainerSayMessage 0x8020, 0x8021, 0x8011
    ActorMessageClose
    CallTrainerBattle 0x8020, 0, 0
    VMReturn

VirbankCityGym2_Npc_GymGuide:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "That's a Gym Leader for you!\nShe really brings out the charms[f000]븀\u0000\nof her Pokémon![f000]븁\u0000\nBut she's too wrapped up\nin what she's doing here..."
    ParentActorMessage MSGFILE_SCRIPT, VirbankCityGym2_Text_ThatsGymLeaderShe, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VirbankCityGym2_Npc_Dancer:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I'm running the PA![f000]븁\u0000\nI balance the sound in the venue\nso it's easy to hear![f000]븁\u0000\nAre you a Trainer?[f000]븁\u0000\nSo does that mean you're thinking about\nthe type balance of the Pokémon in[f000]븀\u0000\nyour party?"
    ParentActorMessage MSGFILE_SCRIPT, VirbankCityGym2_Text_ImRunningPaBalance, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VirbankCityGym2_Trigger_AfterGym:
    ActorsPauseAll
    WorkSetConst 0x8026, 0
    WorkSetConst 0x8027, 0
    PlayerGetGPosition 0x8026, 0x8027
    ActorSetGPosition 3, 13, 0, 6, 2
    BGMPlay SEQ_BGM_PW_LAND
    VMStackPush 0x8026
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_05A8
    ActorCommandExec 3, VirbankCityGym2_Movement_AfterGym_Npc3_1
    VMJump L_05B0

L_05A8:
    ActorCommandExec 3, VirbankCityGym2_Movement_AfterGym_Npc3_2

L_05B0:
    ActorCommandWait
    ActorCommandExec 255, VirbankCityGym2_Movement_AfterGym_Player_1
    ActorCommandWait
    // "Hey you![f000]븁\u0000\nI felt like you were something special\nduring your battle with Roxie.[f000]븁\u0000\nPlease come with me to Pokéstar Studios![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VirbankCityGym2_Text_HeyFeltLikeWere, 3, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8026
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_05EF
    ActorCommandExec 3, VirbankCityGym2_Movement_AfterGym_Npc3_3
    VMSleep 10
    VMJump L_05FB

L_05EF:
    ActorCommandExec 3, VirbankCityGym2_Movement_AfterGym_Npc3_4
    VMSleep 10

L_05FB:
    BGMChangeMap
    VMStackPush 0x8026
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0622
    VMSleep 30
    ActorCommandExec 4, VirbankCityGym2_Movement_AfterGym_Npc4_1
    VMJump L_062E

L_0622:
    VMSleep 30
    ActorCommandExec 4, VirbankCityGym2_Movement_AfterGym_Npc4_2

L_062E:
    ActorCommandWait
    VMStackPush 0x8026
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0649
    VMJump L_0653

L_0649:
    ActorCommandExec 255, VirbankCityGym2_Movement_AfterGym_Player_2
    ActorCommandWait

L_0653:
    // "You're going to Pokéstar Studios?![f000]븁\u0000\nOH! I forgot! The old man!\nI have to get him back to work[f000]븀\u0000\nas captain![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VirbankCityGym2_Text_YoureGoingPokestarStudios, 4, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8026
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0682
    ActorCommandExec 4, VirbankCityGym2_Movement_AfterGym_Npc4_3
    VMJump L_0696

L_0682:
    ActorCommandExec 4, VirbankCityGym2_Movement_AfterGym_Npc4_4
    VMSleep 20
    ActorCommandExec 255, VirbankCityGym2_Movement_AfterGym_Player_1

L_0696:
    ActorCommandWait
    ActorDelete 3
    ActorDelete 4
    WorkSetConst EVENT_WORK_VIRBANK_CITY_GYM_2_AFTER_GYM_STATE, 2
    FlagSet EVENT_FLAG_VIRBANK_CITY_GYM_2_HIDE_BANDMATE
    FlagSet EVENT_FLAG_VIRBANK_CITY_GYM_2_HIDE_GYM_GUIDE
    FlagSet EVENT_FLAG_VIRBANK_CITY_HIDE_STUDIO_GUARD
    WorkSetConst EVENT_WORK_VIRBANK_CITY_STORY_STATE, 3
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

VirbankCityGym2_Movement_AfterGym_Npc3_1:
    Move MOVEMENT_WALK_LEFT_8F, 9
    MoveEnd

VirbankCityGym2_Movement_AfterGym_Npc3_2:
    Move MOVEMENT_WALK_LEFT_8F, 8
    MoveEnd

VirbankCityGym2_Movement_AfterGym_Npc3_3:
    Move MOVEMENT_WALK_RIGHT_8F, 10
    MoveEnd

VirbankCityGym2_Movement_AfterGym_Npc3_4:
    Move MOVEMENT_WALK_RIGHT_8F, 9
    MoveEnd

VirbankCityGym2_Movement_AfterGym_Npc4_1:
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 3
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

VirbankCityGym2_Movement_AfterGym_Npc4_2:
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 4
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

VirbankCityGym2_Movement_AfterGym_Npc4_3:
    Move MOVEMENT_WALK_RIGHT_8F, 10
    MoveEnd

VirbankCityGym2_Movement_AfterGym_Npc4_4:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 10
    MoveEnd
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd

VirbankCityGym2_Movement_RoxieBattle_Npc4_1:
    Move MOVEMENT_FACE_UP, 1
    MoveEnd
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

VirbankCityGym2_Movement_RoxieBattle_Npc4_3:
    Move MOVEMENT_FACE_LEFT, 1
    MoveEnd

VirbankCityGym2_Movement_RoxieBattle_Npc4_2:
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

VirbankCityGym2_Movement_AfterGym_Player_2:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

VirbankCityGym2_Movement_AfterGym_Player_1:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
