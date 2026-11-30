#include "asm/field_script.inc"
#include "text/script/global_poke_transfer_lab.h"

// Script plugin 4, from the zones that start its scripts

    ScriptEntry PokeTransferLab_Global_ScientistA
    ScriptEntry PokeTransferLab_Global_TransferIntro
    ScriptEntry PokeTransferLab_Global_ScientistFItems
    ScriptEntry PokeTransferLab_Global_ScientistFResearch
    ScriptEntry PokeTransferLab_Global_ScientistMMonitoring
    ScriptEntry PokeTransferLab_Global_EndHelper
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0

PokeTransferLab_Global_ScientistA:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMCall L_004E
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokeTransferLab_Global_TransferIntro:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_POKE_TRANSFER_LAB_INTRO_STATE, 1
    VMCall L_0560
    VMCall L_004E
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_004E:
    VMStackPushFlag EVENT_FLAG_POKE_TRANSFER_LAB_SEEN_INTRODUCTION
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0083
    FlagSet EVENT_FLAG_POKE_TRANSFER_LAB_SEEN_INTRODUCTION
    // "...So! You![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokeTransferLab_Text_SoYou, 0, 0, 0
    // "You are a fantastic Pokémon Trainer![f000]븁\u0000\nWill you participate in the great\nexperiment of the century?[f000]븁\u0000\nYou need two DS systems to use\nPoké Transfer![f000]븁\u0000\nWe will conduct the experiment with\nanother DS. Is that OK?"
    ActorMessage MSGFILE_SCRIPT, GlobalPokeTransferLab_Text_FantasticPokemonTrainerWill, 0, 0, 0
    VMJump L_008F

L_0083:
    // "Hey, le Trainer fantastique! Want to be\npart of the experiment of the century?[f000]븁\u0000\nYou need two DS systems to play with\nPoké Transfer![f000]븁\u0000\nDo you have a second DS system that you\ncan use?"
    ActorMessage MSGFILE_SCRIPT, GlobalPokeTransferLab_Text_HeyLeTrainerFantastique, 0, 0, 0

L_008F:
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0199
    WorkSetConst 0x8021, 0
    BroadcastGameBeacon 5, 0, 0
    BoxGetCount 0x8021, 5
    VMStackPush 0x8021
    VMStackPushConst 6
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_0187
    // "OK! But just remember! ¡Muy importante![f000]븁\u0000\nOnce you bring a Pokémon here, you can't\nsend it back. Do you still want to do it?"
    ActorMessage MSGFILE_SCRIPT, GlobalPokeTransferLab_Text_OkButJustRemember, 0, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_017B
    ActorMessageClose
    GameCommCheckDSiWiFi 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0119
    RTCallGlobal SCRIPT_ID(System_Global_WirelessOff)
    VMCall L_01B3
    VMJump L_0175

L_0119:
    // "DS Wireless Communications will\nbe launched."
    SystemMessage GlobalPokeTransferLab_Text_DsWirelessCommunicationsWill, 0
    YesNoWindow 0x8010
    SystemMessageClose
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_016F
    VMCall L_01C1
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0163
    VMCall L_0228
    VMCall L_01B3
    VMJump L_0169

L_0163:
    VMCall L_01B3

L_0169:
    VMJump L_0175

L_016F:
    VMCall L_01B3

L_0175:
    VMJump L_0181

L_017B:
    VMCall L_01B3

L_0181:
    VMJump L_0193

L_0187:
    WorkSetConst 0x8020, 2
    VMCall L_01A1

L_0193:
    VMJump L_019F

L_0199:
    VMCall L_01B3

L_019F:
    VMReturn

L_01A1:
    ActorMessage MSGFILE_SCRIPT, 0x8020, 0, 0, 0
    LastKeyWait
    ActorMessageClose
    VMReturn

L_01B3:
    WorkSetConst 0x8020, 1
    VMCall L_01A1
    VMReturn

L_01C1:
    WorkSetConst 0x8022, 0
    VMStackPush 0x8000
    VMStackPush 0x8001
    VMStackPush 0x8002
    VMStackPush 0x8003
    VMStackPush 0x8004
    VMStackPush 0x8005
    RTCallGlobal SCRIPT_ID(System_Global_SaveGame)
    WorkSet 0x8022, 0x8000
    VMStackPop 0x8005
    VMStackPop 0x8004
    VMStackPop 0x8003
    VMStackPop 0x8002
    VMStackPop 0x8001
    VMStackPop 0x8000
    VMStackPush 0x8022
    VMStackPushConst 0
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_0220
    WorkSetConst 0x8010, 0
    VMJump L_0226

L_0220:
    WorkSetConst 0x8010, 1

L_0226:
    VMReturn

L_0228:
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0
    VMStackPush 0x8000
    RTCallGlobal SCRIPT_ID(System_Global_EndCommunication)
    WorkSet 0x8023, 0x8000
    VMStackPop 0x8000
    VMStackPush 0x8023
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0261
    VMReturn
    VMJump L_0276

L_0261:
    VMStackPush 0x8023
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0276
    VMReturn

L_0276:
    FunfestBGMReturn
    // "OK, OK. Come here. Stand right there![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokeTransferLab_Text_OkOkComeHere, 0, 0, 0
    ActorMessageClose
    VMCall L_0460
    WorkSetConst EVENT_WORK_POKE_TRANSFER_LAB_CALL_STATE, 1
    CallMultibootParent
    WorkSetConst EVENT_WORK_POKE_TRANSFER_LAB_CALL_STATE, 0
    VMCall L_04CA
    Palpark_GetInfo 0, 0x8024
    VMStackPush 0x8024
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02C4
    VMCall L_039D
    VMJump L_039B

L_02C4:
    VMStackPush 0x8024
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02DD
    VMJump L_039B

L_02DD:
    VMStackPush 0x8024
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0308
    VMCall L_039D
    // "I put the Pokémon you caught\nin your PC Box.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokeTransferLab_Text_PutPokemonCaughtPc, 0, 0, 0
    VMJump L_039B

L_0308:
    WorkSetConst 0x8025, 0
    // "Great! Molto bene![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokeTransferLab_Text_GreatMoltoBene, 0, 0, 0
    VMStackPush 0x8024
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_033F
    VMCall L_03AB
    WorkSetConst 0x8025, 15
    VMJump L_0389

L_033F:
    VMStackPush 0x8024
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0364
    VMCall L_03AB
    WorkSetConst 0x8025, 15
    VMJump L_0389

L_0364:
    VMStackPush 0x8024
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0383
    WorkSetConst 0x8025, 16
    VMJump L_0389

L_0383:
    WorkSetConst 0x8025, 16

L_0389:
    ActorMessage MSGFILE_SCRIPT, 0x8025, 0, 0, 0
    WorkSetConst 0x8025, 0

L_039B:
    VMReturn

L_039D:
    // "Ugh...\nThere seems to be a communication error.[f000]븁\u0000\nI'm afraid you have to try it again![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokeTransferLab_Text_UghThereSeemsCommunication, 0, 0, 0
    VMReturn

L_03AB:
    WorkSetConst 0x8026, 0
    VMStackPush EVENT_WORK_LOCAL_00
    VMStackPushConst 900
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_03D0
    WorkSetConst 0x8026, 14
    VMJump L_0452

L_03D0:
    VMStackPush EVENT_WORK_LOCAL_00
    VMStackPushConst 800
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_03EF
    WorkSetConst 0x8026, 13
    VMJump L_0452

L_03EF:
    VMStackPush EVENT_WORK_LOCAL_00
    VMStackPushConst 700
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_040E
    WorkSetConst 0x8026, 12
    VMJump L_0452

L_040E:
    VMStackPush EVENT_WORK_LOCAL_00
    VMStackPushConst 550
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_042D
    WorkSetConst 0x8026, 11
    VMJump L_0452

L_042D:
    VMStackPush EVENT_WORK_LOCAL_00
    VMStackPushConst 400
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_044C
    WorkSetConst 0x8026, 10
    VMJump L_0452

L_044C:
    WorkSetConst 0x8026, 9

L_0452:
    ActorMessage MSGFILE_SCRIPT, 0x8026, 0, 0, 0
    VMReturn

L_0460:
    WorkSetConst 0x8027, 0
    ActorCommandExec 0, PokeTransferLab_Movement_TransferIntro_Npc0_1
    ActorCommandWait
    ActorCommandExec 255, PokeTransferLab_Movement_TransferIntro_Player_1
    ActorCommandWait
    ActorCommandExec 0, PokeTransferLab_Movement_TransferIntro_Npc0_2
    ActorCommandWait
    BMCreateHandleByGPosition 0x8027, 9, 10, 3
    SEPlay SEQ_SE_FLD_125
    BMHndAudioVisualAnimPlay 0x8027, 0
    BMHndAnimWait 0x8027
    BMHndAnimPlay 0x8027, 1
    SEWait
    ActorCommandExec 0, PokeTransferLab_Movement_TransferIntro_Npc0_3
    ActorCommandWait
    // "Well, let's begin! Allons-y![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokeTransferLab_Text_WellLetsBeginAllons, 0, 0, 0
    ActorMessageClose
    FadeOutBlackQ
    FadeWait
    BMHndAnimPause 0x8027
    BMReleaseHandle 0x8027
    VMReturn

L_04CA:
    FadeInBlackQ
    FadeWait
    ActorCommandExec 255, PokeTransferLab_Movement_TransferIntro_Player_2
    ActorCommandWait
    ActorCommandExec 0, PokeTransferLab_Movement_TransferIntro_Npc0_4
    ActorCommandWait
    ActorCommandExec 255, PokeTransferLab_Movement_TransferIntro_Player_3
    ActorCommandWait
    VMReturn

L_04EE:
    ActorCommandExec 255, PokeTransferLab_Movement_TransferIntro_Player_2
    ActorCommandWait
    ActorCommandExec 0, PokeTransferLab_Movement_TransferIntro_Npc0_4
    ActorCommandWait
    VMReturn

PokeTransferLab_Movement_TransferIntro_Npc0_1:
    Move MOVEMENT_WALK_UP_4F, 1
    Move MOVEMENT_WALK_LEFT_4F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

PokeTransferLab_Movement_TransferIntro_Player_1:
    Move MOVEMENT_WALK_UP_8F, 4
    MoveEnd

PokeTransferLab_Movement_TransferIntro_Npc0_2:
    Move MOVEMENT_WALK_UP_4F, 1
    Move MOVEMENT_WALK_LEFT_4F, 1
    Move MOVEMENT_STAY_WALK_UP_4F, 1
    Move MOVEMENT_WALK_RIGHT_4F, 4
    Move MOVEMENT_STAY_WALK_UP_4F, 1
    MoveEnd

PokeTransferLab_Movement_TransferIntro_Npc0_3:
    Move MOVEMENT_WALK_LEFT_4F, 3
    Move MOVEMENT_WALK_DOWN_4F, 1
    Move MOVEMENT_STAY_WALK_UP_4F, 1
    MoveEnd

PokeTransferLab_Movement_TransferIntro_Player_2:
    Move MOVEMENT_WALK_DOWN_8F, 4
    MoveEnd

PokeTransferLab_Movement_TransferIntro_Npc0_4:
    Move MOVEMENT_WALK_RIGHT_4F, 1
    Move MOVEMENT_WALK_DOWN_4F, 1
    MoveEnd

PokeTransferLab_Movement_TransferIntro_Player_3:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

L_0560:
    WorkSetConst 0x8028, 0
    WorkSetConst 0x8029, 0
    PlayerGetGPosition 0x8028, 0x8029
    VMStackPush 0x8028
    VMStackPushConst 9
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0593
    ActorCommandExec 1, PokeTransferLab_Movement_TransferIntro_Npc1_1
    VMJump L_05BC

L_0593:
    VMStackPush 0x8028
    VMStackPushConst 11
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_05B4
    ActorCommandExec 1, PokeTransferLab_Movement_TransferIntro_Npc1_2
    VMJump L_05BC

L_05B4:
    ActorCommandExec 1, PokeTransferLab_Movement_TransferIntro_Npc1_3

L_05BC:
    ActorCommandWait
    // "Hi, hello![f000]븁\u0000\nYou came here.\nThat means you are a visitor?[f000]븁\u0000\nHuh? No?\nYou came all the way here?[f000]븁\u0000\nAh, you are a Trainer?\nAre you in the middle of your journey?[f000]븁\u0000\nAh, this is your Trainer Card?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokeTransferLab_Text_HiHelloCameHere, 1, 0, 0
    ActorMessageClose
    ActorCommandExec 1, PokeTransferLab_Movement_TransferIntro_Npc1_4
    ActorCommandWait
    // "W-w-what? You!\nYou have all the Gym Badges?![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokeTransferLab_Text_WWWhatHave, 1, 0, 1
    ActorMessageClose
    // "Great!\nYou may be able to...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokeTransferLab_Text_GreatMayAble, 1, 0, 0
    ActorMessageClose
    ActorCommandExec 1, PokeTransferLab_Movement_TransferIntro_Npc1_5
    ActorCommandWait
    // "Professor Paaaaaark![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokeTransferLab_Text_ProfessorPaaaaaark, 1, 0, 0
    ActorMessageClose
    VMStackPush 0x8028
    VMStackPushConst 9
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_064B
    ActorCommandExec 1, PokeTransferLab_Movement_TransferIntro_Npc1_6
    ActorCommandWait
    // "Quick, quick![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokeTransferLab_Text_QuickQuick, 1, 0, 0
    ActorMessageClose
    ActorCommandExec 1, PokeTransferLab_Movement_TransferIntro_Npc1_7
    ActorCommandExec 255, PokeTransferLab_Movement_TransferIntro_Player_4
    VMJump L_06B4

L_064B:
    VMStackPush 0x8028
    VMStackPushConst 11
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_068C
    ActorCommandExec 1, PokeTransferLab_Movement_TransferIntro_Npc1_8
    ActorCommandWait
    // "Quick, quick![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokeTransferLab_Text_QuickQuick, 1, 0, 0
    ActorMessageClose
    ActorCommandExec 1, PokeTransferLab_Movement_TransferIntro_Npc1_7
    ActorCommandExec 255, PokeTransferLab_Movement_TransferIntro_Player_5
    VMJump L_06B4

L_068C:
    ActorCommandExec 1, PokeTransferLab_Movement_TransferIntro_Npc1_9
    ActorCommandWait
    // "Quick, quick![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokeTransferLab_Text_QuickQuick, 1, 0, 0
    ActorMessageClose
    ActorCommandExec 1, PokeTransferLab_Movement_TransferIntro_Npc1_7
    ActorCommandExec 255, PokeTransferLab_Movement_TransferIntro_Player_6

L_06B4:
    ActorCommandWait
    // "Oh, there you are![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokeTransferLab_Text_OhThere, 1, 0, 0
    ActorMessageClose
    ActorCommandExec 1, PokeTransferLab_Movement_TransferIntro_Npc1_10
    ActorCommandWait
    // "Professor![f000]븁\u0000\nDo you have a minute?\nI think you do. Listen![f000]븁\u0000\nThis kid is a Trainer who has all the\nGym Badges. All of them![f000]븁\u0000\nI am sure this Trainer can operate it![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokeTransferLab_Text_ProfessorHaveMinuteThink, 1, 0, 0
    ActorMessageClose
    ActorCommandExec 1, PokeTransferLab_Movement_TransferIntro_Npc1_11
    ActorCommandWait
    ActorCommandExec 255, PokeTransferLab_Movement_TransferIntro_Player_7
    ActorCommandWait
    // "I have told you many times.[f000]븁\u0000\nThis invention is great indeed, but\nwithout a professional Trainer...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokeTransferLab_Text_HaveToldManyTimes, 0, 4, 0
    ActorMessageClose
    ActorCommandExec 0, PokeTransferLab_Movement_TransferIntro_Npc1_4
    ActorCommandWait
    ActorCommandExec 0, PokeTransferLab_Movement_TransferIntro_Npc0_5
    ActorCommandWait
    // "What? You have the Gym Badges?\nALL of them?![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokeTransferLab_Text_WhatHaveGymBadges, 0, 0, 1
    ActorMessageClose
    // "Fantastic![f000]븁\u0000\nFantastico![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokeTransferLab_Text_FantasticFantastico, 0, 0, 1
    ActorMessageClose
    // "Yahoooooooooooooooo![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokeTransferLab_Text_Yahoooooooooooooooo, 0, 0, 1
    ActorMessageClose
    ActorCommandExec 0, PokeTransferLab_Movement_TransferIntro_Npc0_6
    ActorCommandWait
    // "What a great day! Great! Unbelievable!\nHi, I am Professor Andrew Park![f000]븁\u0000\nYou!\nEr...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokeTransferLab_Text_WhatGreatDayGreat, 0, 0, 0
    ActorMessageClose
    WordSetPlayerName 0
    // "[f000]Ā\u0001\u0000![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokeTransferLab_Text_Empty_2, 1, 0, 0
    ActorMessageClose
    // "[f000]Ā\u0001\u0000! Are you willing to\nparticipate in an ambitious experiment[f000]븀\u0000\nthat will make history?[f000]븁\u0000\nThis device is called Poké Transfer.[f000]븁\u0000\nIt connects...blah blah blah...\n...called DS system...meanwhile...[f000]븁\u0000\n...blah blah...of molecules...and then...\n...while evoking...blah blah...[f000]븁\u0000\n...ergo, energy particles will...\n...blah blah...and if the frequency...[f000]븁\u0000\n...as you see...with faraway Pokémon...\n...the Alpha waves...blah blah...[f000]븁\u0000\n...following which...reach convergence...\n...blah blah...spectacular results![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokeTransferLab_Text_WillingParticipateAmbitiousExperiment, 0, 0, 0
    ActorMessageClose
    ActorCommandExec 1, PokeTransferLab_Movement_TransferIntro_Npc1_12
    ActorCommandWait
    ActorCommandExec 255, PokeTransferLab_Movement_TransferIntro_Player_8
    ActorCommandWait
    // "To put it more simply, if you use this\ndevice, you may be able to bring Pokémon[f000]븀\u0000\nhere from other regions.[f000]븁\u0000\nBut just for safety's sake, the Pokémon\nyou're transferring shouldn't be holding[f000]븀\u0000\nanything! So make sure to take their[f000]븀\u0000\nitems first.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokeTransferLab_Text_PutMoreSimplyIf, 1, 0, 0
    ActorMessageClose
    ActorCommandExec 1, PokeTransferLab_Movement_TransferIntro_Npc1_10
    ActorCommandExec 255, PokeTransferLab_Movement_TransferIntro_Npc1_10
    ActorCommandWait
    VMReturn

PokeTransferLab_Global_ScientistFItems:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Your Pokémon can't be holding items when\nyou transfer them. It's safer that way.[f000]븁\u0000\nIn rare cases, there are Pokémon that\ncannot be transferred, but[f000]븀\u0000\nProfessor Park will explain it to you."
    ParentActorMessage MSGFILE_SCRIPT, GlobalPokeTransferLab_Text_PokemonCantHoldingItems, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokeTransferLab_Global_ScientistFResearch:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "With this research of mine, I also want to\nhave an impact on people in the future...[f000]븀\u0000\npeople living 100 or 200 years from now!"
    ParentActorMessage MSGFILE_SCRIPT, GlobalPokeTransferLab_Text_ResearchMineAlsoWant, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokeTransferLab_Global_ScientistMMonitoring:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Here, we are monitoring Poké Transfer.[f000]븁\u0000\nWe're keeping a careful eye to make sure\nall the Pokémon have safe travels!"
    ParentActorMessage MSGFILE_SCRIPT, GlobalPokeTransferLab_Text_HereWeMonitoringPoke, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

PokeTransferLab_Movement_TransferIntro_Npc1_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

PokeTransferLab_Movement_TransferIntro_Npc1_2:
    Move MOVEMENT_WALK_DOWN_6F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

PokeTransferLab_Movement_TransferIntro_Npc1_3:
    Move MOVEMENT_WALK_DOWN_6F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

PokeTransferLab_Movement_TransferIntro_Player_4:
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_UP_8F, 12
    MoveEnd

PokeTransferLab_Movement_TransferIntro_Player_5:
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_UP_8F, 12
    MoveEnd

PokeTransferLab_Movement_TransferIntro_Player_6:
    Move MOVEMENT_WALK_UP_8F, 13
    MoveEnd

PokeTransferLab_Movement_TransferIntro_Npc1_6:
    Move MOVEMENT_WALK_RIGHT_4F, 1
    Move MOVEMENT_WALK_UP_4F, 1
    Move MOVEMENT_WAIT_16F, 1
    Move MOVEMENT_STAY_WALK_DOWN_4F, 1
    MoveEnd

PokeTransferLab_Movement_TransferIntro_Npc1_8:
    Move MOVEMENT_WALK_LEFT_4F, 1
    Move MOVEMENT_WALK_UP_4F, 1
    Move MOVEMENT_WAIT_16F, 1
    Move MOVEMENT_STAY_WALK_DOWN_4F, 1
    MoveEnd

PokeTransferLab_Movement_TransferIntro_Npc1_9:
    Move MOVEMENT_WALK_UP_4F, 1
    Move MOVEMENT_WAIT_16F, 1
    Move MOVEMENT_STAY_WALK_DOWN_4F, 1
    MoveEnd

PokeTransferLab_Movement_TransferIntro_Npc1_7:
    Move MOVEMENT_WALK_UP_4F, 12
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

PokeTransferLab_Movement_TransferIntro_Npc1_11:
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_FACE_UP, 1
    MoveEnd

PokeTransferLab_Movement_TransferIntro_Player_7:
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

PokeTransferLab_Movement_TransferIntro_Npc1_12:
    Move MOVEMENT_FACE_LEFT, 1
    MoveEnd

PokeTransferLab_Movement_TransferIntro_Player_8:
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

PokeTransferLab_Movement_TransferIntro_Npc1_10:
    Move MOVEMENT_FACE_UP, 1
    MoveEnd

PokeTransferLab_Movement_TransferIntro_Npc1_4:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

PokeTransferLab_Movement_TransferIntro_Npc1_5:
    Move MOVEMENT_STAY_WALK_UP_4F, 1
    MoveEnd

PokeTransferLab_Movement_TransferIntro_Npc0_5:
    Move MOVEMENT_STAY_WALK_DOWN_4F, 1
    Move MOVEMENT_WALK_DOWN_4F, 3
    MoveEnd

PokeTransferLab_Movement_TransferIntro_Npc0_6:
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_STAY_JUMP_RIGHT_8F, 2
    MoveEnd

PokeTransferLab_Global_EndHelper:
    VMCall L_04EE
    WorkSetConst EVENT_WORK_POKE_TRANSFER_LAB_CALL_STATE, 0
    RTEndGlobal
    VMHalt
