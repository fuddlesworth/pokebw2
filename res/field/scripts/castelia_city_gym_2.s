#include "asm/field_script.inc"
#include "text/script/castelia_city_gym_2.h"

    ScriptEntry CasteliaCityGym2_Event_ExitToGym
    ScriptEntry CasteliaCityGym2_Event_ExitToGymFade
    ScriptEntry CasteliaCityGym2_Npc_BurghGymLeader
    ScriptEntriesEnd

CasteliaCityGym2_Event_ExitToGym:
    ActorsPauseAll
    VMCall L_0042
    MapChangeCore ZONE_CASTELIA_CITY_GYM, 4, 20, 13, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCityGym2_Event_ExitToGymFade:
    ActorsPauseAll
    VMCall L_0042
    MapChangeCore ZONE_CASTELIA_CITY_GYM, 8, 0, 4, 2
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_0042:
    WorkSetConst 0x8020, 0
    PlayerGetDirection 0x8020
    WorkCmpConst 0x8020, 0
    VMJumpIf CMP_EQ, L_005F
    VMJump L_006D

L_005F:
    ActorCommandExec 255, CasteliaCityGym2_Movement_ExitToGymFade_Player_1
    VMJump L_00D0

L_006D:
    WorkCmpConst 0x8020, 1
    VMJumpIf CMP_EQ, L_0080
    VMJump L_008E

L_0080:
    ActorCommandExec 255, CasteliaCityGym2_Movement_ExitToGymFade_Player_2
    VMJump L_00D0

L_008E:
    WorkCmpConst 0x8020, 2
    VMJumpIf CMP_EQ, L_00A1
    VMJump L_00AF

L_00A1:
    ActorCommandExec 255, CasteliaCityGym2_Movement_ExitToGymFade_Player_3
    VMJump L_00D0

L_00AF:
    WorkCmpConst 0x8020, 3
    VMJumpIf CMP_EQ, L_00C2
    VMJump L_00D0

L_00C2:
    ActorCommandExec 255, CasteliaCityGym2_Movement_ExitToGymFade_Player_4
    VMJump L_00D0

L_00D0:
    ActorCommandWait
    FadeOutBlackQ
    FadeWait
    WorkSetConst 0x8020, 0
    VMReturn
    .balign 4, 0

CasteliaCityGym2_Movement_ExitToGymFade_Player_1:
    Move MOVEMENT_JUMP_LEFT_1_G8F, 1
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    MoveEnd

CasteliaCityGym2_Movement_ExitToGymFade_Player_2:
    Move MOVEMENT_JUMP_RIGHT_1_G8F, 1
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    MoveEnd

CasteliaCityGym2_Movement_ExitToGymFade_Player_3:
    Move MOVEMENT_JUMP_UP_2_G16F, 1
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    MoveEnd

CasteliaCityGym2_Movement_ExitToGymFade_Player_4:
    Move MOVEMENT_JUMP_DOWN_2_G16F, 1
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    MoveEnd

CasteliaCityGym2_Npc_BurghGymLeader:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    TrainerCardHasBadge 0x8008, 2
    VMStackPush 0x8008
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_013D
    VMCall L_017C
    VMJump L_0176

L_013D:
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0166
    // "How many discoveries have you made\nsince you started your adventure?[f000]븁\u0000\nWhen I was a kid, my innocent heart was\ncaptured by the beauty of[f000]븀\u0000\nBug-type Pokémon.[f000]븁\u0000\nI drew with them and battled with them,\nand after all this time, I continue[f000]븀\u0000\nto discover new things.[f000]븁\u0000\nA world shared with Pokémon is a world\nswarming with mysteries."
    ActorMessage MSGFILE_SCRIPT, CasteliaCityGym2_Text_HowManyDiscoveriesHave, 0, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0176

L_0166:
    // "Burgh: Hello!\nHow have you been?[f000]븁\u0000\nSo, now I'm working on\na piece with a Pokémon motif![f000]븀\u0000\nWell, I always do that, really.[f000]븁\u0000\nEvery now and then, I get artist's block.\nBut when I look at my Pokémon...[f000]븁\u0000\nI get filled with the urge to\ndraw, and I can't stop!"
    ActorMessage MSGFILE_SCRIPT, CasteliaCityGym2_Text_BurghHelloHowHave, 0, 0, 0
    LastKeyWait
    ActorMessageClose

L_0176:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_017C:
    // "Good work back there in the sewers.[f000]븁\u0000\nMy Bug-type Pokémon have been scurrying\nwith excitement about getting to[f000]븀\u0000\nbattle you.[f000]븁\u0000\nI'd say my Bug-type Pokémon are\npretty great![f000]븀\u0000\nC'mon, let me brag a little![f000]븁\u0000\nDwebble's round little eyes are cute!\nIt's resilient and reliable![f000]븁\u0000\nMy ace is Leavanny!\nIt's really the best![f000]븁\u0000\nI think it's so sweet how it makes clothes\nfor other Pokémon out of leaves.[f000]븁\u0000\nOf course, I'm really proud\nof all of my Pokémon![f000]븁\u0000\nWell now...\nLet's get right to it![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCityGym2_Text_GoodWorkBackThere, 0, 0
    ActorMessageClose
    WorkSetConst 0x8021, 0
    GameGetDifficulty 0x8021
    VMStackPush 0x8021
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01B3
    CallTrainerBattle TRAINER_LEADER_BURGH_2, 0, 0
    VMJump L_01BB

L_01B3:
    CallTrainerBattle TRAINER_LEADER_BURGH, 0, 0

L_01BB:
    WorkSetConst 0x8021, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01E0
    CallTrainerBattleEnd
    VMJump L_01E2

L_01E0:
    CallTrainerLose

L_01E2:
    // "Oh hoo...\nYou are very strong indeed![f000]븁\u0000\nI guess it's no surprise I lost.[f000]븁\u0000\nHere! Take this Insect Badge!\nI think it'll suit you![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCityGym2_Text_OhHooVeryStrong, 0, 0
    ActorMessageClose
    TrainerCardSaveGymVictoryParty 2
    TrainerCardAddBadge 2
    WordSetPlayerName 0
    MEPlay SEQ_ME_BADGE
    WorkSetConst 0x8022, 0
    TrainerCardGetSex 0x8022
    VMStackPush 0x8022
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0224
    PlayFieldEffect FIELD_3D_CUTIN_BADGE_INSECT_MALE
    VMJump L_0228

L_0224:
    PlayFieldEffect FIELD_3D_CUTIN_BADGE_INSECT_FEMALE

L_0228:
    MEWait
    WorkSetConst 0x8022, 0
    // "[f000]Ā\u0001\u0000 received the\nInsect Badge from Burgh.[f000]븁\u0000"
    SystemMessage CasteliaCityGym2_Text_ReceivedInsectBadgeFrom, 0
    SystemMessageClose
    // "Ooh! The Insect Badge suits you even\nbetter than I thought it would![f000]븁\u0000\nIf you have three Badges,\nPokémon up to Lv. 40 will obey you,[f000]븀\u0000\nincluding traded Pokémon.[f000]븁\u0000\nAnd, uh, you know what,\nI'll also give you this.[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCityGym2_Text_OohInsectBadgeSuits, 0, 0
    ActorMessageClose
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 403
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "Struggle Bug also lowers the\nSp. Atk of the target that was damaged.[f000]븁\u0000\nI'm the best guy to tell you this.\nIt's the little things that count!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCityGym2_Text_StruggleBugAlsoLowers, 0, 0
    LastKeyWait
    ActorMessageClose
    FlagSet EVENT_FLAG_BEAT_BURGH_CASTELIA_GYM
    WorkSetConst EVENT_WORK_CASTELIA_CITY_2_SCIENTIST_ENCOUNTER_STATE, 1
    FlagReset EVENT_FLAG_CASTELIA_CITY_2_HIDE_COLRESS_PASSERBY
    HollowRivalSetValue 1, 5
    FlagSet EVENT_FLAG_CASTELIA_CITY_12_HIDE_IRIS_SEWERS
    WorkSetConst EVENT_WORK_CASTELIA_CITY_12_IRIS_SEWERS_STATE, 4
    TrainerFlagSet TRAINER_HARLEQUIN_ANDERS
    VMReturn
    .balign 4, 0
