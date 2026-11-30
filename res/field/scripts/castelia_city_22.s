#include "asm/field_script.inc"
#include "text/script/castelia_city_22.h"

// Script plugin 16, from the zones that use this file

    ScriptEntry CasteliaCity22_Npc_Meloetta
    ScriptEntry CasteliaCity22_Npc_WaiterChat
    ScriptEntry CasteliaCity22_Npc_ClerkTired
    ScriptEntry CasteliaCity22_Npc_PersonGuitar
    ScriptEntry CasteliaCity22_Npc_VeteranFunfest
    ScriptEntry CasteliaCity22_Trigger_VeteranFunfest
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0

CasteliaCity22_Npc_Meloetta:
    ActorsPauseAll
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    SEPlay SEQ_SE_MESSAGE
    WorkSetConst 0x8023, 0
    PokemonPartyFindEx 648, 1, 0x8022, 0x8023
    VMStackPush 0x8023
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_008E
    PokemonPartyFindEx 648, 0, 0x8022, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_CASTELIA_CITY_22_MELOETTA_ENCOUNTERED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_008E
    WorkSetConst 0x8023, 2

L_008E:
    VMStackPush 0x8023
    VMStackPushConst 0
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_020D
    // "The scent you brought me reminded me of\na long-ago melody from the fringes of my[f000]븀\u0000\nsepia-toned memories.[f000]븁\u0000\nIt was a song my mother loved...\nIt makes me feel so nostalgic.[f000]븁\u0000\nWould you like to hear the melody?[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity22_Text_ScentBroughtRemindedLong, 0, 0
    ActorMessageClose
    BGMPlay SEQ_BGM_SILENCE_FIELD
    VMCall L_0254
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0x58000, 0, 0x68000, 30
    EvCameraWait
    VMCall L_0270
    WordSetPartyPokemonName 0, 0x8022
    // "[f000]Ă\u0001\u0000 popped out of\nthe Poké Ball![f000]븁\u0000"
    InfoMessage CasteliaCity22_Text_PoppedOutPokeBall, 2
    InfoMessageClose
    VMCall L_02ED
    BGMPlay SEQ_BGM_E_INISHIE
    ActorCommandExec 0x8011, CasteliaCity22_Movement_Meloetta_Actor_1
    StartChase 251
    DebugPrint 1
    ActorCommandExec 251, CasteliaCity22_Movement_Meloetta_Npc251_1
    VMSleep 129
    EvCameraMoveTo 9569, 0, 0xe9cf8, 0x53000, 0x2a000, 0x60000, 120
    VMSleep 437
    VMSleep 8
    ActorCommandWait
    DebugPrint 2
    ActorCommandExec 251, CasteliaCity22_Movement_Meloetta_Npc251_2
    ActorCommandExec 0x8011, CasteliaCity22_Movement_Meloetta_Actor_2
    VMSleep 261
    ActorCommandWait
    DebugPrint 3
    ActorCommandExec 251, CasteliaCity22_Movement_Meloetta_Npc251_3
    ActorCommandExec 0x8011, CasteliaCity22_Movement_Meloetta_Actor_3
    WaitChase
    DebugPrint 4
    ActorCommandWait
    DebugPrint 5
    BGMWait
    BGMChangeMap
    PlayFieldEffect FIELD_3D_CUTIN_MELOETTA_RELIC_SONG
    ActorCommandExec 251, CasteliaCity22_Movement_Meloetta_Npc251_4
    ActorCommandWait
    VMStackPush 0x8023
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_019B
    WordSetPartyPokemonName 0, 0x8022
    // "[f000]Ă\u0001\u0000 remembered the\nRelic Song it had forgotten![f000]븁\u0000"
    SystemMessage CasteliaCity22_Text_RememberedRelicSongHad, 2
    SystemMessageClose

L_019B:
    DropActor
    EvCameraMoveTo 9688, 0, 0xed000, 0x58000, 0, 0x78000, 25
    EvCameraWait
    VMStackPush 0x8023
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01D6
    VMCall L_0284
    VMJump L_01F9

L_01D6:
    VMCall L_0335
    FlagSet EVENT_FLAG_CASTELIA_CITY_22_MELOETTA_ENCOUNTERED
    VMStackPushFlag EVENT_FLAG_FUNFEST_MISSION_VETERAN_CASTELIA_CITY
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01F9
    WorkSetConst EVENT_WORK_LOCAL_0A, 1

L_01F9:
    // "When you came through the door,\nI remembered the melody![f000]븁\u0000\nAnd the Pokémon that had forgotten how\nto dance began to step lightly once more![f000]븁\u0000\nYou are the inspiration.\nYou are a mysterious child..."
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity22_Text_WhenCameThroughDoor, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0213

L_020D:
    VMCall L_0219

L_0213:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_0219:
    WorkSetConst 0x8024, 0
    VMStackPushFlag EVENT_FLAG_CASTELIA_CITY_22_MELOETTA_ENCOUNTERED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_023E
    WorkSetConst 0x8024, 4
    VMJump L_0244

L_023E:
    WorkSetConst 0x8024, 0

L_0244:
    ParentActorMessage MSGFILE_SCRIPT, 0x8024, 0, 0
    LastKeyWait
    ActorMessageClose
    VMReturn

L_0254:
    ActorWalkRoute 255, 5, 9, 0, 8, 1
    ActorCommandWait
    ActorCommandExec 255, CasteliaCity22_Movement_Meloetta_Player_1
    ActorCommandWait
    VMReturn

L_0270:
    ActorCommandExec 3, CasteliaCity22_Movement_Meloetta_ClerkM67
    ActorCommandExec 4, CasteliaCity22_Movement_Meloetta_VeteranF
    ActorCommandWait
    VMReturn

L_0284:
    WorkGet 0x8000, 0x8022
    WorkSetConst 0x8001, 547
    RTCallGlobal SCRIPT_ID(MoveTutor_Global_End)
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02A7

L_02A7:
    VMCall L_0335
    FlagSet EVENT_FLAG_CASTELIA_CITY_22_MELOETTA_ENCOUNTERED
    VMStackPushFlag EVENT_FLAG_FUNFEST_MISSION_VETERAN_CASTELIA_CITY
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02CA
    WorkSetConst EVENT_WORK_LOCAL_0A, 1

L_02CA:
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02EB
    // "My mother once told me of a Pokémon that\nplayed a melody and danced so lightly[f000]븀\u0000\nthat it filled people's hearts with joy.[f000]븁\u0000\nThen sorrow darkened the entire world,\nand the Pokémon's melody was lost...[f000]븁\u0000\nAt the same time, somewhere,\nsome red shoes were lost...[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity22_Text_MotherOnceToldPokemon, 0, 0
    VMSleep 8

L_02EB:
    VMReturn

L_02ED:
    SpecialPokemonJump 0, 5, 2, 7, 3, 8
    SpecialPokemonAppear 0, 5, 2, 7
    SpecialPokemonWaitFrame 0
    FadeEx 12, 0, 16, 2
    FadeExWait
    ActorNew 5, 7, 1, 251, 123, 0
    FadeEx 12, 16, 0, 2
    FadeExWait
    SpecialPokemonWaitAnimEnd 0
    VMReturn

L_0335:
    EvCameraMoveTo 9688, 0, 0xed000, 0x58000, 0, 0x98000, 25
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    SpecialPokemonAppear 1, 5, 3, 7
    SpecialPokemonWaitFrame 1
    FadeEx 12, 0, 16, 2
    FadeExWait
    ActorDelete 251
    FadeEx 12, 16, 0, 2
    FadeExWait
    SpecialPokemonWaitAnimEnd 1
    SpecialPokemonJump 1, 5, 3, 7, 3, 8
    ActorCommandExec 255, CasteliaCity22_Movement_Meloetta_Player_2
    ActorCommandWait
    VMReturn
    PlayerGetGPosition 0x8020, 0x8021
    // "When you came through the door,\nI remembered the melody![f000]븁\u0000\nAnd the Pokémon that had forgotten how\nto dance began to step lightly once more![f000]븁\u0000\nYou are the inspiration.\nYou are a mysterious child..."
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity22_Text_WhenCameThroughDoor, 0, 0
    MessageWaitAdvance
    ActorMessageClose
    VMReturn
    .balign 4, 0

CasteliaCity22_Movement_Meloetta_Actor_1:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 67
    MoveEnd

CasteliaCity22_Movement_Meloetta_Actor_2:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 33
    MoveEnd

CasteliaCity22_Movement_Meloetta_Actor_3:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 30
    MoveEnd
    VMStackMul
    VMNop2
    VMStackSub
    VMReturn
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_8F, 4
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_8F, 4
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_8F, 4
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

CasteliaCity22_Movement_Meloetta_Npc251_1:
    Move MOVEMENT_ANIM_WAIT_END_INIT10_ANIM_WAIT_END, 8
    Move MOVEMENT_DRAW_READY_WAIT_INIT12, 7
    MoveEnd

CasteliaCity22_Movement_Meloetta_Npc251_2:
    Move 192, 11
    MoveEnd

CasteliaCity22_Movement_Meloetta_Npc251_3:
    Move MOVEMENT_DRAW_READY_WAIT_INIT12, 5
    Move MOVEMENT_RESET_DRAW_OFFSET, 1
    MoveEnd

CasteliaCity22_Movement_Meloetta_Npc251_4:
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

CasteliaCity22_Movement_Meloetta_Player_2:
    Move MOVEMENT_WALK_UP_8F, 3
    MoveEnd

CasteliaCity22_Movement_Meloetta_Player_1:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

CasteliaCity22_Movement_Meloetta_ClerkM67:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

CasteliaCity22_Movement_Meloetta_VeteranF:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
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

CasteliaCity22_Movement_VeteranFunfest_VeteranF_1:
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

CasteliaCity22_Movement_VeteranFunfest_VeteranF_2:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

CasteliaCity22_Npc_WaiterChat:
    ActorsPauseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    VMStackPush 0x8002
    VMStackPush 0x8003
    VMStackPush 0x8004
    VMStackPush 0x8005
    VMStackPush 0x8006
    WorkSet 0x8000, 33
    WorkSet 0x8001, 1
    WorkSet 0x8002, 133
    WorkSet 0x8003, 11
    WorkSet 0x8004, 12
    WorkSet 0x8005, 13
    RTGetTextFile 0x8006
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpaceFlag)
    VMStackPop 0x8006
    VMStackPop 0x8005
    VMStackPop 0x8004
    VMStackPop 0x8003
    VMStackPop 0x8002
    VMStackPop 0x8001
    VMStackPop 0x8000
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity22_Npc_ClerkTired:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I've been letting my tired mind relax\nin this café this whole time..."
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity22_Text_IveBeenLettingTired, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity22_Npc_PersonGuitar:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Listen to him playing guitar...\nI went back to the home I'd left behind,[f000]븀\u0000\nand my mother cried tears of joy...[f000]븀\u0000\nThat's mothers for you."
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity22_Text_ListenHimPlayingGuitar, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity22_Npc_VeteranFunfest:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_CASTELIA_CITY_22_MELOETTA_ENCOUNTERED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0563
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "You can't change your family,\nbut you can change how you[f000]븀\u0000\ninteract with one another.[f000]븁\u0000\nStill, that said..."
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity22_Text_CantChangeFamilyBut, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_05D5

L_0563:
    VMStackPushFlag EVENT_FLAG_FUNFEST_MISSION_VETERAN_CASTELIA_CITY
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_05C1
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Thanks to you and Meloetta,\nmemories of my birthplace...[f000]븀\u0000\nmemories of when I was little...[f000]븀\u0000\nmemories of singing together after[f000]븀\u0000\nwe finished gathering Berries...[f000]븀\u0000\nAll these memories came flooding back.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity22_Text_ThanksMeloettaMemoriesBirthplace, 4, 0, 0
    MessageWindowCloseAll
    WordSetFunfestMission 0, 44, 0
    SEPlay SEQ_SE_FLD_133
    // "The Funfest Mission\n“[f000]ŀ\u0001\u0000\"[f000]븀\u0000\nhas been added to the Entralink."
    SystemMessage CasteliaCity22_Text_FunfestMissionHasBeen, 0
    SEWait
    MessageWaitAdvance
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_FUNFEST_MISSION_VETERAN_CASTELIA_CITY
    WorkSetConst EVENT_WORK_LOCAL_0A, 2
    // "I'm going to have fun gathering Berries\nwith the people living in the countryside[f000]븀\u0000\nand the Pokémon I've met here in[f000]븀\u0000\nCastelia City![f000]븁\u0000\nOf course, I'll be humming\nMeloetta's tune while I gather them!"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity22_Text_ImGoingHaveFun, 4, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_05D5

L_05C1:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I'm going to have fun gathering Berries\nwith the people living in the countryside[f000]븀\u0000\nand the Pokémon I've met here in[f000]븀\u0000\nCastelia City![f000]븁\u0000\nOf course, I'll be humming\nMeloetta's tune while I gather them!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity22_Text_ImGoingHaveFun, 0, 0
    LastKeyWait
    ActorMessageClose

L_05D5:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity22_Trigger_VeteranFunfest:
    ActorsPauseAll
    PlayerGetGPosition 0x8020, 0x8021
    WorkCmpConst 0x8020, 4
    VMJumpIf CMP_EQ, L_05F6
    VMJump L_0602

L_05F6:
    WorkSetConst 0x8020, 3
    VMJump L_0640

L_0602:
    WorkCmpConst 0x8020, 5
    VMJumpIf CMP_EQ, L_0615
    VMJump L_0621

L_0615:
    WorkSetConst 0x8020, 4
    VMJump L_0640

L_0621:
    WorkCmpConst 0x8020, 6
    VMJumpIf CMP_EQ, L_0634
    VMJump L_0640

L_0634:
    WorkSetConst 0x8020, 5
    VMJump L_0640

L_0640:
    ActorCommandExec 4, CasteliaCity22_Movement_VeteranFunfest_VeteranF_1
    ActorCommandWait
    ActorCommandExec 4, CasteliaCity22_Movement_VeteranFunfest_VeteranF_2
    ActorCommandWait
    ActorWalkRoute 4, 0x8020, 0x8021, 0, 8, 1
    ActorCommandWait
    ActorCommandExec 255, CasteliaCity22_Movement_Meloetta_ClerkM67
    ActorCommandWait
    // "Thanks to you and Meloetta,\nmemories of my birthplace...[f000]븀\u0000\nmemories of when I was little...[f000]븀\u0000\nmemories of singing together after[f000]븀\u0000\nwe finished gathering Berries...[f000]븀\u0000\nAll these memories came flooding back.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity22_Text_ThanksMeloettaMemoriesBirthplace, 4, 0, 0
    MessageWindowCloseAll
    WordSetFunfestMission 0, 44, 0
    SEPlay SEQ_SE_FLD_133
    // "The Funfest Mission\n“[f000]ŀ\u0001\u0000\"[f000]븀\u0000\nhas been added to the Entralink."
    SystemMessage CasteliaCity22_Text_FunfestMissionHasBeen, 0
    SEWait
    MessageWaitAdvance
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_FUNFEST_MISSION_VETERAN_CASTELIA_CITY
    // "I'm going to have fun gathering Berries\nwith the people living in the countryside[f000]븀\u0000\nand the Pokémon I've met here in[f000]븀\u0000\nCastelia City![f000]븁\u0000\nOf course, I'll be humming\nMeloetta's tune while I gather them!"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity22_Text_ImGoingHaveFun, 4, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorWalkRoute 4, 2, 8, 0, 8, 0
    ActorCommandWait
    WorkSetConst EVENT_WORK_LOCAL_0A, 2
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
