#include "asm/field_script.inc"
#include "text/script/accumula_town_8.h"

    ScriptEntry AccumulaTown8_Npc_LadyPiano
    ScriptEntry AccumulaTown8_Npc_DrummerDrum
    ScriptEntry AccumulaTown8_Npc_PokemonCryChipKwip
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8026, 0
    WorkSetConst 0x8027, 0

AccumulaTown8_Npc_LadyPiano:
    ActorsPauseAll
    VMStackPush EVENT_WORK_ACCUMULA_TOWN_8_LADY_PIANO_STATE
    VMStackPushConst 1
    VMStackCmp CMP_LE
    VMJumpIf CMP_STACK, L_005F
    VMCall L_00E8
    VMJump L_00E2

L_005F:
    InteractiveSoundSwitchQuery 0x8010, 1
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00D5
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Shall I play a song I like for you?"
    ParentActorMessage MSGFILE_SCRIPT, AccumulaTown8_Text_ShallPlaySongLike, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00C1
    // "Hee hee!\nListen closely, then!"
    ParentActorMessage MSGFILE_SCRIPT, AccumulaTown8_Text_HeeHeeListenClosely, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 0, AccumulaTown8_Movement_LadyPiano_Lady_1
    ActorCommandWait
    InteractiveSoundSwitchEnable 1
    VMJump L_00CF

L_00C1:
    // "Alas. That's unfortunate...\nIf you change your mind, let me know!"
    ParentActorMessage MSGFILE_SCRIPT, AccumulaTown8_Text_AlasThatsUnfortunateIf, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_00CF:
    VMJump L_00E2

L_00D5:
    SEPlay SEQ_SE_MESSAGE
    // "She's absorbed in her performance!"
    InfoMessage AccumulaTown8_Text_ShesAbsorbedHerPerformance, 2
    LastKeyWait
    MessageWindowCloseAll

L_00E2:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_00E8:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush EVENT_WORK_ACCUMULA_TOWN_8_LADY_PIANO_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0243
    PokemonPartyGetCount 0x8023, 0

L_0107:
    VMStackPush 0x8023
    VMStackPush 0x8024
    VMStackCmp CMP_GT
    VMJumpIf CMP_STACK, L_015B
    PokemonPartyGetSpecies 0x8025, 0x8024
    PokemonPartyIsEgg 0x8027, 0x8024
    VMStackPush 0x8025
    VMStackPushConst 401
    VMStackCmp CMP_EQ
    VMStackPush 0x8027
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_014F
    WorkSetConst 0x8026, 1

L_014F:
    WorkAdd 0x8024, 1
    VMJump L_0107

L_015B:
    // "Playing the piano isn't much fun lately...[f000]븁\u0000\nMaybe what I need is to hear a cry\nwith a wonderful melody.[f000]븀\u0000\nThat might get my imagination going.[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, AccumulaTown8_Text_PlayingPianoIsntMuch, 0, 0
    // "Do you know about this?[f000]븁\u0000\nA Pokémon called Kricketot has a cry\nthat sounds like an instrument![f000]븀\u0000\nI'd sure like to hear it sometime."
    ParentActorMessage MSGFILE_SCRIPT, AccumulaTown8_Text_KnowAboutPokemonCalled, 0, 0
    VMStackPush 0x8026
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0239
    MessageWaitAdvance
    MessageWindowCloseAll
    PVPlay 401, 0
    PVWait
    ActorCommandExec 0, AccumulaTown8_Movement_LadyPiano_Lady_2
    ActorCommandWait
    VMSleep 8
    // "The cry of that Kricketot with you...[f000]븁\u0000\nDedelee dun dun dun dum! ♪\nIt sounds just like a xylophone![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, AccumulaTown8_Text_CryKricketotDedeleeDun, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, AccumulaTown8_Movement_LadyPiano_Lady_1
    ActorCommandWait
    VMSleep 32
    PlayerGetDirection 0x8020
    WorkCmpConst 0x8020, 0
    VMJumpIf CMP_EQ, L_01CD
    VMJump L_01DB

L_01CD:
    ActorCommandExec 0, AccumulaTown8_Movement_LadyPiano_Lady_3
    VMJump L_021D

L_01DB:
    WorkCmpConst 0x8020, 3
    VMJumpIf CMP_EQ, L_01EE
    VMJump L_01FC

L_01EE:
    ActorCommandExec 0, AccumulaTown8_Movement_LadyPiano_Lady_4
    VMJump L_021D

L_01FC:
    WorkCmpConst 0x8020, 2
    VMJumpIf CMP_EQ, L_020F
    VMJump L_021D

L_020F:
    ActorCommandExec 0, AccumulaTown8_Movement_LadyPiano_Lady_5
    VMJump L_021D

L_021D:
    ActorCommandWait
    // "One more thing...[f000]븁\u0000\nIf I could hear just one more cry,\nmy heart would flutter and my fingers[f000]븀\u0000\nwould dance over the keys!"
    ParentActorMessage MSGFILE_SCRIPT, AccumulaTown8_Text_OneMoreThingIf, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_ACCUMULA_TOWN_8_LADY_PIANO_STATE, 1
    VMJump L_023D

L_0239:
    LastKeyWait
    MessageWindowCloseAll

L_023D:
    VMJump L_03CC

L_0243:
    VMStackPush EVENT_WORK_ACCUMULA_TOWN_8_LADY_PIANO_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03CC
    PokemonPartyGetCount 0x8023, 0

L_025C:
    VMStackPush 0x8023
    VMStackPush 0x8024
    VMStackCmp CMP_GT
    VMJumpIf CMP_STACK, L_02B0
    PokemonPartyGetSpecies 0x8025, 0x8024
    PokemonPartyIsEgg 0x8027, 0x8024
    VMStackPush 0x8025
    VMStackPushConst 293
    VMStackCmp CMP_EQ
    VMStackPush 0x8027
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_02A4
    WorkSetConst 0x8026, 1

L_02A4:
    WorkAdd 0x8024, 1
    VMJump L_025C

L_02B0:
    // "I hear a Pokémon called Whismur\nhas a very quiet cry.[f000]븁\u0000\nIf I knew what it sounded like,\nI could play perfect pianissimo!"
    ParentActorMessage MSGFILE_SCRIPT, AccumulaTown8_Text_HearPokemonCalledWhismur, 0, 0
    VMStackPush 0x8026
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03C8
    MessageWaitAdvance
    MessageWindowCloseAll
    PVPlay 293, 0
    PVWait
    ActorCommandExec 0, AccumulaTown8_Movement_LadyPiano_Lady_2
    ActorCommandWait
    VMSleep 8
    // "The cry of that Whismur with you...[f000]븁\u0000\nIt's wonderfully pianissimo!\nIt reverberates like a sweet murmur!"
    ParentActorMessage MSGFILE_SCRIPT, AccumulaTown8_Text_CryWhismurItsWonderfully, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 0, AccumulaTown8_Movement_LadyPiano_Lady_1
    ActorCommandWait
    VMSleep 16
    ActorCommandExec 0, AccumulaTown8_Movement_LadyPiano_Lady_6
    ActorCommandWait
    ActorCommandExec 0, AccumulaTown8_Movement_LadyPiano_Lady_1
    ActorCommandWait
    VMSleep 32
    PlayerGetDirection 0x8020
    WorkCmpConst 0x8020, 0
    VMJumpIf CMP_EQ, L_0332
    VMJump L_0340

L_0332:
    ActorCommandExec 0, AccumulaTown8_Movement_LadyPiano_Lady_3
    VMJump L_0382

L_0340:
    WorkCmpConst 0x8020, 3
    VMJumpIf CMP_EQ, L_0353
    VMJump L_0361

L_0353:
    ActorCommandExec 0, AccumulaTown8_Movement_LadyPiano_Lady_4
    VMJump L_0382

L_0361:
    WorkCmpConst 0x8020, 2
    VMJumpIf CMP_EQ, L_0374
    VMJump L_0382

L_0374:
    ActorCommandExec 0, AccumulaTown8_Movement_LadyPiano_Lady_5
    VMJump L_0382

L_0382:
    ActorCommandWait
    // "Thanks to you and your Pokémon,\nmy mind is overflowing with melodies![f000]븁\u0000\nI can play the piano again![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, AccumulaTown8_Text_ThanksPokemonMindOverflowing, 0, 0
    // "This is a token of my appreciation for\nyour getting me out of my slump. Thanks!"
    ParentActorMessage MSGFILE_SCRIPT, AccumulaTown8_Text_TokenAppreciationGettingOut, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 277
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_End_2)
    VMStackPop 0x8001
    VMStackPop 0x8000
    WorkSetConst EVENT_WORK_ACCUMULA_TOWN_8_LADY_PIANO_STATE, 2
    VMJump L_03CC

L_03C8:
    LastKeyWait
    MessageWindowCloseAll

L_03CC:
    VMReturn

AccumulaTown8_Npc_DrummerDrum:
    ActorsPauseAll
    InteractiveSoundSwitchQuery 0x8010, 2
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0446
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Do you want to listen to my drum?"
    ParentActorMessage MSGFILE_SCRIPT, AccumulaTown8_Text_WantListenDrum, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0432
    // "My! Heart!\nAs long as my heart beats![f000]븀\u0000\nI will keep! On! Drumming!!"
    ParentActorMessage MSGFILE_SCRIPT, AccumulaTown8_Text_HeartLongHeartBeats, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 1, AccumulaTown8_Movement_LadyPiano_Lady_3
    ActorCommandWait
    InteractiveSoundSwitchEnable 2
    VMJump L_0440

L_0432:
    // "...I thought so."
    ParentActorMessage MSGFILE_SCRIPT, AccumulaTown8_Text_Thought, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0440:
    VMJump L_0453

L_0446:
    SEPlay SEQ_SE_MESSAGE
    // "He is concentrating on his performance!"
    InfoMessage AccumulaTown8_Text_HeConcentratingHisPerformance, 2
    LastKeyWait
    MessageWindowCloseAll

L_0453:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AccumulaTown8_Npc_PokemonCryChipKwip:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 572, 0
    // "Chip kwip!"
    ParentActorMessage MSGFILE_SCRIPT, AccumulaTown8_Text_ChipKwip, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

AccumulaTown8_Movement_LadyPiano_Lady_1:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

AccumulaTown8_Movement_LadyPiano_Lady_3:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

AccumulaTown8_Movement_LadyPiano_Lady_5:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

AccumulaTown8_Movement_LadyPiano_Lady_4:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

AccumulaTown8_Movement_LadyPiano_Lady_2:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

AccumulaTown8_Movement_LadyPiano_Lady_6:
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    Move MOVEMENT_WAIT_8F, 1
    MoveEnd
