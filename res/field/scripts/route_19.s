#include "asm/field_script.inc"
#include "text/script/route_19.h"

    ScriptEntry Route19_Trigger_BiancaCapture
    ScriptEntry Route19_Trigger_AlderMeeting
    ScriptEntry Route19_Npc_YoungsterLedge
    ScriptEntry Route19_Sign_Route19
    ScriptEntry Route19_Sign_Route19Second
    ScriptEntry Route19_Sign_TrainerTips
    ScriptEntry Route19_Trigger_AlderFarewell
    ScriptEntry Route19_Event_Unused
    ScriptEntry Route19_Npc_LassSearching
    ScriptEntry Route19_Npc_YoungsterSurf
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

Route19_Trigger_BiancaCapture:
    ActorsPauseAll
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0x358000, 0x1000f, 0x2ba8000, 16
    EvCameraWait
    // "Bianca: Heeey!\nThis way![f000]븁\u0000"
    // "Bianca: Come on!\nThis way![f000]븁\u0000"
    ActorMessageGendered 1024, Route19_Text_BiancaHeeeyWay, Route19_Text_BiancaComeWay, 5, 0, 0
    MessageWindowCloseAll
    VMCall L_0192
    ActorCommandExec 5, Route19_Movement_BiancaCapture_Npc5_1
    ActorCommandWait
    // "Bianca: This kinda reminds me\nof that day on Route 1.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route19_Text_BiancaKindaRemindsDay, 5, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 5, Route19_Movement_BiancaCapture_Npc5_2
    ActorCommandWait
    // "OK, here's how it works.[f000]븁\u0000\nThe Pokédex's pages fill up\nautomatically when you meet Pokémon![f000]븁\u0000\nAnd when you catch a Pokémon,\nmore detailed information on it[f000]븀\u0000\nis added to the Pokédex![f000]븁\u0000\nHere, I'll show you how to catch\na Pokémon! Starting...NOW![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route19_Text_OkHeresHowWorks, 5, 0, 0
    MessageWindowCloseAll
    PlayerGetGPosition 0x8021, 0x8022
    EvCameraMoveTo 9688, 0, 0xed000, 0x3d8000, 0x1000f, 0x2b88000, 72
    ActorCommandExec 5, Route19_Movement_BiancaCapture_Npc5_3
    ActorCommandExec 255, Route19_Movement_BiancaCapture_Player_1
    ActorCommandWait
    EvCameraWait
    CallCaptureDemo
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0x3d8000, 0x1000f, 0x2b88000, 1
    EvCameraWait
    CallWildBattleEnd
    EvCameraMoveToDefault 32
    ActorWalkRoute 5, 58, 696, 1, 8, 1
    ActorCommandWait
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    // "Bianca: What a relief!\nI caught a Pokémon![f000]븁\u0000\nOh! Um...\nRight. I'll go over the important stuff.[f000]븁\u0000\nFirst, go find a healthy\nPokémon to catch![f000]븀\u0000\nYou need to remember this next bit![f000]븁\u0000\nIt's best to lower the Pokémon's HP\nbefore you try to catch it.[f000]븁\u0000\nUse your Pokémon's moves to lower the HP\nof the Pokémon you want to catch.[f000]븀\u0000\nMaking it fall asleep or paralyzing it[f000]븀\u0000\nwill make it even easier to catch![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route19_Text_BiancaWhatReliefCaught, 5, 0, 0
    MessageWindowCloseAll
    // "You're going to go deliver\nthe Town Map to your friend, right?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route19_Text_YoureGoingGoDeliver, 5, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 5, Route19_Movement_BiancaCapture_Npc5_1
    ActorCommandWait
    // "Continue straight this way\nto get to Floccesy Town![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route19_Text_ContinueStraightWayGet, 5, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 5, Route19_Movement_BiancaCapture_Npc5_4
    ActorCommandWait
    // "Bye now!\nMeet lots of Pokémon[f000]븀\u0000\nand catch a lot of them, OK?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route19_Text_ByeNowMeetLots, 5, 0, 0
    MessageWindowCloseAll
    VMCall L_0205
    WorkSetConst EVENT_WORK_ROUTE_19_BIANCA_ALDER_STATE, 1
    FlagSet EVENT_FLAG_ROUTE_19_HIDE_BIANCA_CAPTURE_SCENE
    FlagReset EVENT_FLAG_ASPERTIA_CITY_2_HIDE_BIANCA_VISIT
    FlagSet EVENT_FLAG_ASPERTIA_CITY_HIDE_TWINS_SISTER
    FlagSet EVENT_FLAG_ASPERTIA_CITY_HIDE_MOM_BON_VOYAGE
    FlagReset EVENT_FLAG_ASPERTIA_CITY_2_HIDE_MOM_WELCOME
    FlagReset EVENT_FLAG_ASPERTIA_CITY_4_HIDE_LIEPARD_TWINS
    HollowRivalSetValue 4, 0
    WorkSetConst EVENT_WORK_ASPERTIA_CITY_BIANCA_INTRO_STATE, 8
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_0192:
    PlayerGetGPosition 0x8021, 0x8022
    VMStackPush 0x8021
    VMStackPushConst 53
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_01C1
    ActorWalkRoute 255, 53, 698, 1, 8, 0
    ActorCommandWait
    VMJump L_01CB

L_01C1:
    ActorCommandExec 255, Route19_Movement_BiancaCapture_Player_2
    ActorCommandWait

L_01CB:
    ActorCommandWait
    VMReturn
    ActorCommandExec 255, Route19_Movement_BiancaCapture_Npc5_2
    ActorCommandWait
    ActorNew 53, 703, 0, 251, 249, 0
    PlayerGetGPosition 0x8021, 0x8022
    WorkAdd 0x8022, 1
    ActorWalkRoute 251, 0x8021, 0x8022, 1, 8, 0
    ActorCommandWait
    VMReturn

L_0205:
    ActorCommandExec 5, Route19_Movement_BiancaCapture_Npc5_5
    VMSleep 16
    ActorCommandExec 255, Route19_Movement_BiancaCapture_Npc5_2
    ActorCommandWait
    SEPlay SEQ_SE_KAIDAN
    ActorDelete 5
    SEWait
    VMReturn
    ActorWalkRoute 251, 53, 702, 1, 8, 1
    ActorCommandWait
    ActorCommandExec 251, Route19_Movement_BiancaCapture_Npc251
    ActorCommandWait
    SEPlay SEQ_SE_KAIDAN
    ActorDelete 251
    SEWait
    VMReturn
    .balign 4, 0

Route19_Movement_BiancaCapture_Npc5_3:
    Move MOVEMENT_WALK_RIGHT_8F, 8
    MoveEnd

Route19_Movement_BiancaCapture_Player_1:
    Move MOVEMENT_WALK_UP_8F, 2
    Move MOVEMENT_WALK_RIGHT_8F, 3
    MoveEnd

Route19_Movement_BiancaCapture_Npc5_5:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 5
    Move MOVEMENT_WALK_DOWN_8F, 6
    MoveEnd
    VMStackMul
    VMNop2
    VMStackSub
    VMStackPushConst 254
    VMNop

Route19_Trigger_AlderMeeting:
    ActorsPauseAll
    // "???: You there, Trainer![f000]븁\u0000"
    InfoMessage Route19_Text_ThereTrainer, 1
    MessageWindowCloseAll
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0x5d8000, 0x6005f, 0x2b38000, 20
    ActorCommandExec 255, Route19_Movement_AlderMeeting_Player_1
    ActorCommandWait
    EvCameraWait
    BGMPlay SEQ_BGM_E_CHAMPION
    // "My name is Alder![f000]븁\u0000\nI'm a Trainer with a keen interest in the\nworld. One of my goals is to tell people[f000]븀\u0000\nabout how wonderful it is to walk toward[f000]븀\u0000\nthe future together with Pokémon.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route19_Text_NameAlderImTrainer, 1, 0, 0
    MessageWindowCloseAll
    EvCameraMoveToDefault 30
    ActorJumpToGPosition 1, 93, 1, 693
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    VMSleep 14
    PlayerGetGPosition 0x8021, 0x8022
    WorkAdd 0x8021, 2
    VMStackPush 0x8022
    VMStackPushConst 693
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_0308
    ActorWalkRoute 1, 0x8021, 0x8022, 1, 8, 1

L_0308:
    ActorCommandExec 255, Route19_Movement_AlderMeeting_Player_2
    ActorCommandWait
    ActorCommandExec 1, Route19_Movement_BiancaCapture_Npc5_4
    ActorCommandWait
    WordSetPlayerName 0
    // "And you are?[f000]븁\u0000\n...\n...[f000]븁\u0000\nHmph! So you're [f000]Ā\u0001\u0000\nfrom Aspertia City![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route19_Text_HmphYoureFromAspertia, 1, 0, 0
    MessageWindowCloseAll
    PlayerGetGPosition 0x8021, 0x8022
    WorkCmpConst 0x8022, 693
    VMJumpIf CMP_EQ, L_0346
    VMJump L_0354

L_0346:
    ActorCommandExec 1, Route19_Movement_AlderMeeting_Npc1_1
    VMJump L_037D

L_0354:
    WorkCmpConst 0x8022, 697
    VMJumpIf CMP_EQ, L_0367
    VMJump L_0375

L_0367:
    ActorCommandExec 1, Route19_Movement_AlderMeeting_Npc1_2
    VMJump L_037D

L_0375:
    ActorCommandExec 1, Route19_Movement_AlderMeeting_Npc1_3

L_037D:
    ActorCommandWait
    WorkSetConst 0x8023, 0
    PokemonPartyGetMemberByType 0x8023, 2
    WordSetPartyPokemonSpecies 1, 0x8023
    // "Your [f000]ā\u0001\u0001 is\na fine-looking Pokémon![f000]븁\u0000\nBut, you're not exactly\na seasoned Trainer yet...[f000]븁\u0000\nIndeed! I'll train you a little!\nFollow me![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route19_Text_FineLookingPokemonBut, 1, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 1, Route19_Movement_AlderMeeting_Npc1_4
    ActorCommandWait
    BGMChangeMap
    ActorDelete 1
    WorkSetConst EVENT_WORK_ROUTE_19_BIANCA_ALDER_STATE, 2
    FlagSet EVENT_FLAG_ROUTE_19_HIDE_ALDER_PASSERBY
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

Route19_Movement_AlderMeeting_Npc1_1:
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WAIT_16F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 3
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

Route19_Movement_AlderMeeting_Npc1_2:
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WAIT_16F, 1
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 3
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

Route19_Movement_AlderMeeting_Npc1_3:
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WAIT_16F, 1
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 2
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

Route19_Movement_AlderMeeting_Npc1_4:
    Move MOVEMENT_WALK_RIGHT_8F, 7
    MoveEnd

Route19_Trigger_AlderFarewell:
    ActorsPauseAll
    FlagReset EVENT_FLAG_ROUTE_19_HIDE_ALDER_PASSERBY
    ActorAdd 1
    WordSetPlayerName 0
    // "[f000]Ā\u0001\u0000![f000]븁\u0000"
    InfoMessage Route19_Text_Empty_8, 2
    MessageWindowCloseAll
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0x5d8000, 0x6005f, 0x2b38000, 40
    ActorCommandExec 255, Route19_Movement_AlderMeeting_Player_1
    ActorCommandWait
    EvCameraWait
    BGMPlay SEQ_BGM_E_CHAMPION
    VMSleep 40
    EvCameraMoveToDefault 64
    ActorJumpToGPosition 1, 93, 1, 693
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    VMSleep 14
    PlayerGetGPosition 0x8021, 0x8022
    WorkAdd 0x8021, 2
    ActorWalkRoute 1, 0x8021, 0x8022, 1, 8, 1
    ActorCommandExec 255, Route19_Movement_BiancaCapture_Npc5_1
    ActorCommandWait
    // "Excuse me! I forgot to tell\nyou something important![f000]븁\u0000\nFirst, take these![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route19_Text_ExcuseForgotTellSomething, 1, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 1, Route19_Movement_AlderFarewell_Npc1_1
    ActorCommandWait
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 155
    WorkSet 0x8001, 5
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    ActorCommandExec 1, Route19_Movement_AlderFarewell_Npc1_2
    ActorCommandWait
    WordSetPlayerName 0
    // "Those are Oran Berries![f000]븁\u0000\nIf you give one to your Pokémon,\nits HP will be restored.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route19_Text_ThoseOranBerriesIf, 1, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 1, Route19_Movement_BiancaCapture_Npc5_2
    ActorCommandWait
    // "What's more! You can give your Pokémon\na Berry to hold![f000]븁\u0000\nLike this Oran Berry, for instance.\nWhen a Pokémon holds this Berry, it can[f000]븀\u0000\neat the Berry if it gets hurt in the heat[f000]븀\u0000\nof battle and regain some of its lost HP![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route19_Text_WhatsMoreCanGive, 1, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 1, Route19_Movement_AlderFarewell_Npc1_3
    ActorCommandWait
    // "Well... I just told you\nto challenge the Gym Leader.[f000]븁\u0000\nAspertia's Gym Leader\nis a very strong Pokémon Trainer![f000]븁\u0000\nBut you have nothing to worry about![f000]븁\u0000\nIf you think hard about what the\nPokémon at your side can do,[f000]븀\u0000\nand what you should do as a Trainer,[f000]븀\u0000\nvictory will be yours![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route19_Text_WellJustToldChallenge, 1, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 1, Route19_Movement_BiancaCapture_Npc5_4
    ActorCommandWait
    // "And then you should take on\nstronger and stronger Trainers...[f000]븀\u0000\nActually, take on the Gym Leaders[f000]븀\u0000\nof each city![f000]븁\u0000\nWorking together with your Pokémon\nis what makes you grow as a Trainer.[f000]븁\u0000\nAs you and your Pokémon grow stronger,\nyour world will get broader![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route19_Text_ThenShouldTakeStronger, 1, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 1, Route19_Movement_AlderMeeting_Npc1_4
    ActorCommandWait
    BGMChangeMap
    ActorDelete 1
    WorkSetConst EVENT_WORK_ROUTE_19_BIANCA_ALDER_STATE, 4
    FlagSet EVENT_FLAG_ROUTE_19_HIDE_ALDER_PASSERBY
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

Route19_Movement_AlderFarewell_Npc1_3:
    Move MOVEMENT_STAY_WALK_32F_40F, 1
    MoveEnd

Route19_Movement_AlderFarewell_Npc1_2:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

Route19_Event_Unused:
    ActorsPauseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

Route19_Npc_YoungsterLedge:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPushFlag EVENT_FLAG_ROUTE_19_TALKED_TO_YOUNGSTER_LEDGE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_069F
    // "Hey, you know about ledge jumping?"
    ActorMessage MSGFILE_SCRIPT, Route19_Text_HeyKnowAboutLedge, 0, 4, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0689
    FlagSet EVENT_FLAG_ROUTE_19_TALKED_TO_YOUNGSTER_LEDGE
    // "That so...\nWell then, watch me carefully![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route19_Text_WellThenWatchCarefully, 0, 4, 0
    MessageWindowCloseAll
    ActorCommandExec 0, Route19_Movement_BiancaCapture_Npc5_4
    ActorCommandWait
    // "From the top of the ledge![f000]븁\u0000\nBoing![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route19_Text_FromTopLedgeBoing, 0, 4, 0
    VMSleep 4
    MessageWindowCloseAll
    ActorCommandExec 0, Route19_Movement_YoungsterLedge_Youngster
    VMSleep 4
    PlayerGetDirection 0x8020
    VMStackPush 0x8020
    VMStackPushConst 2
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_0667
    ActorCommandExec 255, Route19_Movement_BiancaCapture_Npc5_4

L_0667:
    ActorCommandWait
    ActorCommandExec 0, Route19_Movement_BiancaCapture_Npc5_1
    ActorCommandWait
    // "It's really cool how you can take\nshortcuts by jumping off these, right?"
    ActorMessage MSGFILE_SCRIPT, Route19_Text_ItsReallyCoolHow, 0, 3, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_0699

L_0689:
    // "Oh...[f000]븁\u0000\nI guess you would know you can\njump off these little ledges."
    ActorMessage MSGFILE_SCRIPT, Route19_Text_OhGuessWouldKnow, 0, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0699:
    VMJump L_06AF

L_069F:
    // "It's really cool how you can take\nshortcuts by jumping off these, right?"
    ActorMessage MSGFILE_SCRIPT, Route19_Text_ItsReallyCoolHow, 0, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_06AF:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route19_Npc_LassSearching:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Know what? I'm searching for\nPokémon in the tall grass![f000]븁\u0000\nThat's right! If you don't want\nto meet Pokémon, avoid the tall grass!"
    ParentActorMessage MSGFILE_SCRIPT, Route19_Text_KnowWhatImSearching, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route19_Npc_YoungsterSurf:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "You can use Surf?\nNice! We can be Surf buddies!"
    ParentActorMessage MSGFILE_SCRIPT, Route19_Text_CanUseSurfNice, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route19_Sign_Route19:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Route 19"
    MessagePlaceSign Route19_Text_Route19, 3
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route19_Sign_Route19Second:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Route 19"
    MessagePlaceSign Route19_Text_Route19_2, 3
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route19_Sign_TrainerTips:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Trainer Tips![f000]븁\u0000\n\nMake an effort to talk to all the\npeople you meet during your journey![f000]븁\u0000\nChances are they will have something\nuseful to tell you."
    MessagePlaceSign Route19_Text_TrainerTipsMakeEffort, 0
    MessagePlaceSignClose
    FlagSet EVENT_FLAG_READ_TRAINER_TIPS_ROUTE_19
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

Route19_Movement_YoungsterLedge_Youngster:
    Move MOVEMENT_WAIT_1F, 1
    Move MOVEMENT_WALK_LEFT_16F, 1
    Move MOVEMENT_FACE_LEFT, 1
    MoveEnd

Route19_Movement_BiancaCapture_Npc251:
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

Route19_Movement_BiancaCapture_Player_2:
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

Route19_Movement_AlderFarewell_Npc1_1:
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

Route19_Movement_AlderMeeting_Player_2:
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

Route19_Movement_AlderMeeting_Player_1:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

Route19_Movement_BiancaCapture_Npc5_2:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

Route19_Movement_BiancaCapture_Npc5_4:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

Route19_Movement_BiancaCapture_Npc5_1:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
