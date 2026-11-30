// The ROM names this file btl_client.c.
#include "types.h"
#include "battle/ai/ai_trainer_ai.h"
#include "battle/battle_action.h"
#include "battle/battle_field.h"
#include "battle/battle_main.h"
#include "battle/battle_pokemon_param.h"
#include "battle/battle_pokestar_cutin.h"
#include "battle/battle_record.h"
#include "battle/battle_result.h"
#include "battle/battle_string.h"
#include "battle/battle_tables.h"
#include "battle/client/client.h"
#include "battle/client/client_adapter.h"
#include "battle/select/select_bag_main.h"
#include "battle/select/select_pokemon_select.h"
#include "battle/server/server.h"
#include "battle/server/server_calculation.h"
#include "battle/server/server_command.h"
#include "battle/view/view_core.h"
#include "battle/view/view_input.h"
#include "battle/view/view_multi_cell_sprite.h"
#include "battle/view/view_timer.h"
#include "constants/abilities.h"
#include "constants/battle.h"
#include "constants/battle_view_effects.h"
#include "constants/items.h"
#include "constants/moves.h"
#include "constants/pokemon.h"
#include "constants/sound.h"
#include "constants/types.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_random.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/text/text_string_buffer.h"
#include "move_effect/move_effect_battle_view_effect.h"
#include "nitro/fx.h"
#include "nitro/math.h"
#include "pml/pml_item.h"
#include "pml/pml_move_tool.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_trainer_tool.h"
#include "system/battle/battle_setup.h"
#include "system/easy_chat/easy_chat_data.h"
#include "system/join_avenue/join_avenue_data.h"
#include "system/player/player_my_status.h"
#include "system/sound/sound_system.h"

// Function names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0) where it has them

// The most energy a client's Shooter holds
#define SHOOTER_ENERGY_MAX 14

// The slot BattleMon_FindMoveSlot returns for a move the mon doesn't have, past its four (move_handlers.c names the
// same sentinel MOVE_SLOT_NONE)

// What drives a client, which picks its handler of each command
enum {
    BATTLE_CLIENT_TYPE_PLAYER,
    BATTLE_CLIENT_TYPE_AI,
    // A recorded battle's playback
    BATTLE_CLIENT_TYPE_RECORD_PLAY,
    BATTLE_CLIENT_TYPE_COUNT,
};

// The steps of BattleClient_MainProcNormal: wait for a command, run its handler, return the reply and wait for the
// next, return the reply to the last command and end, or, when the player stops a playback or skips to a chapter, fade
// out and quit or start the skip
enum {
    CLIENT_MAIN_SEQUENCE_RECV_COMMAND,
    CLIENT_MAIN_SEQUENCE_RUN_COMMAND,
    CLIENT_MAIN_SEQUENCE_RETURN,
    CLIENT_MAIN_SEQUENCE_RETURN_LAST,
    CLIENT_MAIN_SEQUENCE_RECORD_QUIT,
    CLIENT_MAIN_SEQUENCE_RECORD_SKIP,
    CLIENT_MAIN_SEQUENCE_WAIT_RECORD_QUIT,
    CLIENT_MAIN_SEQUENCE_END,
};

// The steps of BattleClient_MainProcRecordPlay, which plays a recording up to the chapter skipped to: take each command
// and run its handler or return a dummy reply, then fade in at the chapter
enum {
    CLIENT_SKIP_SEQUENCE_INIT,
    CLIENT_SKIP_SEQUENCE_RECV_COMMAND,
    CLIENT_SKIP_SEQUENCE_RUN_COMMAND,
    CLIENT_SKIP_SEQUENCE_RETURN,
    CLIENT_SKIP_SEQUENCE_FADE_IN,
    CLIENT_SKIP_SEQUENCE_END,
};

// The steps of Studio_PlayTurnMessages, which plays the script's two messages of the turn, if it has any, between two
// effects at the start, the first once the opponent's trainer is set up, and two at the end
enum {
    STUDIO_TURN_SEQUENCE_INIT,
    STUDIO_TURN_SEQUENCE_START_EFFECT_1,
    STUDIO_TURN_SEQUENCE_START_EFFECT_2,
    STUDIO_TURN_SEQUENCE_MESSAGE_1,
    STUDIO_TURN_SEQUENCE_WAIT_MESSAGE_1,
    STUDIO_TURN_SEQUENCE_MESSAGE_2,
    STUDIO_TURN_SEQUENCE_WAIT_MESSAGE_2,
    STUDIO_TURN_SEQUENCE_END_EFFECT_1,
    STUDIO_TURN_SEQUENCE_END_EFFECT_2,
    STUDIO_TURN_SEQUENCE_END,
    STUDIO_TURN_SEQUENCE_WAIT_EFFECT,
};

// The steps of Studio_PlayScene, which plays a scene of the movie's script: its staging and messages, then its
// choice, picked by the player or the saved one, and the choice's messages; or, in its place, a cut-in between its
// effects
// The missing steps are unused
enum {
    STUDIO_SCENE_SEQUENCE_INIT,
    STUDIO_SCENE_SEQUENCE_CHECK_STATE,
    STUDIO_SCENE_SEQUENCE_STAGING,
    STUDIO_SCENE_SEQUENCE_MESSAGE_1 = 6,
    STUDIO_SCENE_SEQUENCE_MESSAGE_2 = 8,
    STUDIO_SCENE_SEQUENCE_END_EFFECT_1 = 10,
    STUDIO_SCENE_SEQUENCE_END_EFFECT_2 = 12,
    STUDIO_SCENE_SEQUENCE_CHOICE = 14,
    STUDIO_SCENE_SEQUENCE_SELECT_CHOICE,
    STUDIO_SCENE_SEQUENCE_SAVED_CHOICE,
    STUDIO_SCENE_SEQUENCE_CHOICE_MESSAGE_1,
    STUDIO_SCENE_SEQUENCE_CHOICE_MESSAGE_2 = 19,
    STUDIO_SCENE_SEQUENCE_CHECK_TURN = 21,
    STUDIO_SCENE_SEQUENCE_END,
    STUDIO_SCENE_SEQUENCE_WAIT_EFFECT,
    STUDIO_SCENE_SEQUENCE_WAIT_MESSAGE,
    STUDIO_SCENE_SEQUENCE_CUTIN_START_EFFECT_1,
    STUDIO_SCENE_SEQUENCE_CUTIN_START_EFFECT_2,
    STUDIO_SCENE_SEQUENCE_CUTIN_START,
    STUDIO_SCENE_SEQUENCE_CUTIN_MAIN,
    STUDIO_SCENE_SEQUENCE_CUTIN_END_EFFECT_1,
    STUDIO_SCENE_SEQUENCE_CUTIN_END_EFFECT_2,
};

// The steps of Studio_ShowResult: the result's effect, the two effects that start Studio_PlayTurnMessages, and the
// result's two messages
// 2 is unused
enum {
    STUDIO_RESULT_SEQUENCE_INIT,
    STUDIO_RESULT_SEQUENCE_RESULT_EFFECT,
    STUDIO_RESULT_SEQUENCE_START_EFFECT_1 = 3,
    STUDIO_RESULT_SEQUENCE_START_EFFECT_2,
    STUDIO_RESULT_SEQUENCE_MESSAGE_1,
    STUDIO_RESULT_SEQUENCE_MESSAGE_2,
    STUDIO_RESULT_SEQUENCE_WAIT_MESSAGE,
    STUDIO_RESULT_SEQUENCE_WAIT_EFFECT,
    STUDIO_RESULT_SEQUENCE_END,
};

// The steps of the player's choice of actions, which BattleClient_GetSelectSequence shows the AI: in a Pokestar Studios
// movie, the scene of the turn, the turn's popup and its message and a wait first, then the choice
enum {
    SELECT_ACTION_SEQUENCE_INIT,
    SELECT_ACTION_SEQUENCE_SCENE,
    SELECT_ACTION_SEQUENCE_IDLE,
    SELECT_ACTION_SEQUENCE_POPUP,
    SELECT_ACTION_SEQUENCE_WAIT_POPUP,
    SELECT_ACTION_SEQUENCE_TURN_MESSAGE,
    SELECT_ACTION_SEQUENCE_WAIT_TURN_MESSAGE,
    SELECT_ACTION_SEQUENCE_WAIT,
    SELECT_ACTION_SEQUENCE_START_SELECT,
    SELECT_ACTION_SEQUENCE_SELECT,
};

// The steps of RecordPlaySelectActionCore: read the recorded actions, or show that the time ran out or that the
// recording was cut off, then, in a Pokestar Studios movie, its scene, field change and messages of the turn
enum {
    RECORD_SELECT_SEQUENCE_READ,
    RECORD_SELECT_SEQUENCE_WAIT_TIME_UP_MESSAGE,
    RECORD_SELECT_SEQUENCE_WAIT_CANCEL_MESSAGE,
    RECORD_SELECT_SEQUENCE_STUDIO,
    RECORD_SELECT_SEQUENCE_STUDIO_SCENE,
    RECORD_SELECT_SEQUENCE_STUDIO_FIELD,
    RECORD_SELECT_SEQUENCE_STUDIO_TURN_MSGS,
};

// The steps of BattleClient_ActionSelectRoot: the prompt, then the command menu; a command the Pokémon can't pick
// shows why
enum {
    ROOT_SEQUENCE_INIT,
    ROOT_SEQUENCE_PROMPT,
    ROOT_SEQUENCE_WAIT_PROMPT,
    ROOT_SEQUENCE_START_SELECT,
    ROOT_SEQUENCE_SELECT,
    ROOT_SEQUENCE_WAIT_SCREEN,
    ROOT_SEQUENCE_BLOCKED_RESET_SCREEN,
    ROOT_SEQUENCE_BLOCKED_MESSAGE,
    ROOT_SEQUENCE_WAIT_BLOCKED_MESSAGE,
};

// The steps of BattleClient_ActionSelectFight: the move menu, or the rotation's, then the target in a double or
// triple battle; a move that can't be picked shows why
enum {
    FIGHT_SEQUENCE_INIT,
    FIGHT_SEQUENCE_START_MOVE_SELECT,
    FIGHT_SEQUENCE_START_ROTATION_SELECT,
    FIGHT_SEQUENCE_MOVE_SELECT,
    FIGHT_SEQUENCE_CHECK_TARGET,
    FIGHT_SEQUENCE_START_TARGET_SELECT,
    FIGHT_SEQUENCE_TARGET_SELECT,
    FIGHT_SEQUENCE_WAIT_UNSELECTABLE_MESSAGE,
};

// The steps of BattleClient_ActionSelectEscape: show why the Pokémon can't run and the prompt again, or ask first in
// the run mode that asks, then run
enum {
    ESCAPE_SEQUENCE_INIT,
    ESCAPE_SEQUENCE_WAIT_BLOCKED_MESSAGE,
    ESCAPE_SEQUENCE_WAIT_PROMPT,
    ESCAPE_SEQUENCE_ASK,
    ESCAPE_SEQUENCE_ANSWER,
    ESCAPE_SEQUENCE_ESCAPE,
};

// The steps of AISelectAction: wait for the player's choice to start, then decide each Pokémon's action, running the
// AI's script for its move
enum {
    AI_SELECT_SEQUENCE_WAIT_PLAYER,
    AI_SELECT_SEQUENCE_INIT,
    AI_SELECT_SEQUENCE_DECIDE,
    AI_SELECT_SEQUENCE_THINK,
    AI_SELECT_SEQUENCE_NEXT,
};

// The steps of PlayerSelectChangePokemon: the party list, closed when the time to choose runs out, then the
// communication's wait message
enum {
    CHANGE_POKEMON_SEQUENCE_INIT,
    CHANGE_POKEMON_SEQUENCE_SELECT,
    CHANGE_POKEMON_SEQUENCE_QUIT_SELECT,
    CHANGE_POKEMON_SEQUENCE_HIDE_TIMER,
    CHANGE_POKEMON_SEQUENCE_SHOW_WAIT_MESSAGE,
    CHANGE_POKEMON_SEQUENCE_WAIT_SHOWN,
    CHANGE_POKEMON_SEQUENCE_END,
};

// The steps of BattleClient_PlayerConfirmShiftSwitch: ask whether to switch for the opponent's next Pokémon, and
// pick it
enum {
    SHIFT_SWITCH_SEQUENCE_INIT,
    SHIFT_SWITCH_SEQUENCE_ASK,
    SHIFT_SWITCH_SEQUENCE_ANSWER,
    SHIFT_SWITCH_SEQUENCE_SELECT,
    SHIFT_SWITCH_SEQUENCE_CANCEL,
    SHIFT_SWITCH_SEQUENCE_RETURN,
};

// The steps of BattleClient_ExitTrainerBattle: on a win, each opponent comes on with their message, then the prize
// money; on a loss, the money lost; in a Pokestar Studios movie, its last scene or its result
enum {
    EXIT_TRAINER_SEQUENCE_INIT,
    EXIT_TRAINER_SEQUENCE_TRAINER_1_IN,
    EXIT_TRAINER_SEQUENCE_TRAINER_1_MESSAGE,
    EXIT_TRAINER_SEQUENCE_WAIT_TRAINER_1_MESSAGE,
    EXIT_TRAINER_SEQUENCE_TRAINER_2_IN,
    EXIT_TRAINER_SEQUENCE_TRAINER_2_MESSAGE,
    EXIT_TRAINER_SEQUENCE_WAIT_TRAINER_2_MESSAGE,
    EXIT_TRAINER_SEQUENCE_PRIZE_MONEY,
    EXIT_TRAINER_SEQUENCE_BONUS_MONEY,
    EXIT_TRAINER_SEQUENCE_LOSS_MONEY,
    EXIT_TRAINER_SEQUENCE_LOSE_MESSAGE,
    EXIT_TRAINER_SEQUENCE_STUDIO_SCENE,
    EXIT_TRAINER_SEQUENCE_STUDIO_RESULT,
    EXIT_TRAINER_SEQUENCE_END,
};

// The steps of BattleClient_ServerCommandLoop: take the server's commands, then read and play each
enum {
    SERVER_COMMAND_SEQUENCE_RECV,
    SERVER_COMMAND_SEQUENCE_CHECK,
    SERVER_COMMAND_SEQUENCE_READ,
    SERVER_COMMAND_SEQUENCE_RUN,
    SERVER_COMMAND_SEQUENCE_END,
};

// The steps of BattleClient_ScExpGain: add the experience a level at a time, filling the gauge; at each level, the
// effect, the message and its fanfare, the window of the stats, and the moves learned
enum {
    EXP_SEQUENCE_INIT,
    EXP_SEQUENCE_ADD,
    EXP_SEQUENCE_WAIT_GAUGE,
    EXP_SEQUENCE_LEVEL_UP,
    EXP_SEQUENCE_WAIT_GAUGE_LEVEL_UP,
    EXP_SEQUENCE_WAIT_LEVEL_UP_EFFECT,
    EXP_SEQUENCE_LEVEL_UP_MESSAGE,
    EXP_SEQUENCE_WAIT_LEVEL_UP_MESSAGE,
    EXP_SEQUENCE_WAIT_INPUT,
    EXP_SEQUENCE_WAIT_LEVEL_UP_WINDOW,
    EXP_SEQUENCE_WAIT_LEVEL_UP_STATS,
    EXP_SEQUENCE_WAIT_CLOSE_LEVEL_UP_WINDOW,
    EXP_SEQUENCE_LEARN_MOVE,
    EXP_SEQUENCE_END,
};

// The steps of BattleClient_LearnMoveSequence: each move of the new level, learned, or, with no free slot, one
// forgotten for it or the move given up
enum {
    LEARN_SEQUENCE_INIT,
    LEARN_SEQUENCE_NEXT_MOVE,
    LEARN_SEQUENCE_LEARNED_MESSAGE,
    LEARN_SEQUENCE_WAIT_LEARNED_MESSAGE,
    LEARN_SEQUENCE_WAIT_FANFARE,
    LEARN_SEQUENCE_ASK_FORGET,
    LEARN_SEQUENCE_WAIT_ASK_FORGET,
    LEARN_SEQUENCE_ANSWER_FORGET,
    LEARN_SEQUENCE_SELECT_FORGET,
    LEARN_SEQUENCE_WAIT_FORGOT_MESSAGE,
    LEARN_SEQUENCE_ASK_GIVE_UP,
    LEARN_SEQUENCE_WAIT_ASK_GIVE_UP,
    LEARN_SEQUENCE_ANSWER_GIVE_UP,
    LEARN_SEQUENCE_WAIT_GAVE_UP_MESSAGE,
};

// What keeps a Pokémon from switching out or running: an opponent's ability, a condition, or nothing
// 1 and 2 are never returned
enum {
    TRAP_ABILITY = 0,
    TRAP_CONDITION = 3,
    TRAP_NONE = 4,
};

// How the player left a playback: stopped it, or picked a chapter to skip to
enum {
    RECORD_PLAYER_RESULT_NONE,
    RECORD_PLAYER_RESULT_QUIT,
    RECORD_PLAYER_RESULT_SKIP,
};

// The steps of the playback's controls: take the player's input, fade out once they leave, and stay
enum {
    RECORD_PLAYER_SEQUENCE_INPUT,
    RECORD_PLAYER_SEQUENCE_FADE_OUT,
    RECORD_PLAYER_SEQUENCE_DONE,
};

// The playback of a recorded battle
typedef struct {
    u8 seq;
    u8 result;
    u8 skipping : 1;
    u8 quitStarted : 1;
    u8 quitDone : 1;
    u8 chapterReached : 1;
    u8 locked : 1;
    u8 dataEnd : 1;
    u16 quitTimer;
    u16 chapter;
    u16 skipTarget;
    u16 maxChapter;
    u16 skipCount;
} BattleClientRecordPlayer;

// The kinds of points in a Pokestar Studios movie's score, which index its points and counts: how close the battle's
// turn count came to the movie's, the lead Pokemon's fame, the script entries reached and the player's choices
enum {
    STUDIO_SCORE_TURN,
    STUDIO_SCORE_FAME,
    STUDIO_SCORE_SCENE,
    STUDIO_SCORE_CHOICE,
    STUDIO_SCORE_COUNT,
};

// How the audience took the player's last choice in a scene, by its points, which picks the next turn's message
// (Studio_GetTurnMessageId) and is cleared once shown
enum {
    STUDIO_CHOICE_RESULT_NONE,
    STUDIO_CHOICE_RESULT_GOOD,
    STUDIO_CHOICE_RESULT_NEUTRAL,
    STUDIO_CHOICE_RESULT_BAD,
};

// The turns of a movie's ending scenes: the win's and the loss's, which Studio_ShowResult sets from the battle's
// result and the movie's script marks its ending scenes with
enum {
    STUDIO_TURN_WINDOW = 100,
    STUDIO_TURN_LOSE = 101,
};

// A Pokestar Studios movie's score
typedef struct {
    s16 points[STUDIO_SCORE_COUNT];
    s16 multiplier;
    // The total is the sum of the points times multiplier times this
    s16 audienceCount;
    u8 counts[STUDIO_SCORE_COUNT];
    // How the last choice scored, a STUDIO_CHOICE_RESULT_*
    u32 lastChoiceResult;
    // Clamped to +-9999
    s32 total;
} BattleClientStudioScore;

// A Pokestar Studios movie
typedef struct {
    u8 seq;
    u8 nextSequence;
    // The steps of Studio_UpdateStaging, which runs the staging effects until the scene's step reaches its state
    u8 stagingSequence;
    u8 stagingNextSequence;
    // The step of the scene's messages and states
    u8 messageStep;
    u8 unk05; // Cleared in Studio_PlayScene, never read
    // The entry of the movie's script
    s8 scene;
    // The choice picked, or saved, in the scene
    u32 choice;
    // The field Studio_ChangeField changes to, from the choice or the turn, -1 for none
    s32 newField;
    // The last choice recorded plus 1, which the scenes that follow it check
    s8 recordedChoice;
    u8 padding11[0xb]; // Never read or written; 11 bytes before messageId1, more than its alignment needs
    s32 messageId1;
    s32 messageId2;
    // The move of the player's first action and the species of the last Pokemon that fainted, which start scenes
    u16 usedMove;
    u16 faintedSpecies;
    // One bit per script entry used
    u32 usedEventMask;
    // What the staging effects have set up: 0x10 or 0x20 in the high nibble and 1 or 2 in the low one
    s32 stagingState;
    StringBuf *stringBufs[4];
    BattleClientStudioScore score;
    // The size of the audience, which picks how many leave and its sound effects
    u16 audienceCount;
    u32 audienceMask;
    u16 audienceTimers[22];
    u8 waitTimer;
} BattleClientStudioWork;

// A step of what a client does for a command, run until it returns TRUE
typedef BOOL (*BattleClientCommandProc)(BattleClient *client, s32 *seq);

// A step of the client's handler of a server command, run until it returns TRUE
typedef BOOL (*BattleClientServerCommandProc)(BattleClient *client, s32 *seq, const u32 *args);

struct BattleClient {
    BattleMainModule *mainModule;
    BattlePokemonCon *pokemonCon;
    BattleMon *procMon;
    BattleAction *procAction;
    BattleRecorder *recorder;
    BattleRecordReader *recordReader;
    BattleClientRecordPlayer recordPlayer;
    BOOL (*mainProc)(BattleClient *client);
    BattleClientIDList clientIdList;
    BattleField *field;
    MATHRandContext32 targetRand;
    BattleAdapter *adapter;
    BattleViewCore *viewCore;
    BattleViewStringParam stringParam;
    BattleViewStringParam stringParam2;
    BattleServer *commandCheckServer;
    BattleViewSelectTargetParam rotationParam;
    // The rotation picked, which is returned to the server
    u8 rotationDirection;
    BattleClientCommandProc commandProc;
    s32 commandSequence;
    BattleClientCommandProc selectActorProc;
    s32 selectActorSequence;
    const void *returnData;
    u32 returnDataSize;
    u32 dummyReturnData;
    u16 commandLimitTime;
    u16 gameLimitTime;
    u16 aiItems[4];
    VM *aiVM;
    MATHRandContext32 aiRand;
    s8 aiSwitchReserved[6];
    u8 hintShown[4];
    BattleParty *party;
    u8 numberCoverPosition;
    u8 procActionIdx;
    s8 previousActionIdx;
    u8 firstActionIdx;
    u8 forceActionMessage;
    u8 unk129; // Written with the client's ID, never read
    BattleAction actions[3];
    u8 shooterCost[3];
    BattleServerCommandQueue *commandQueue;
    u32 commandArgs[16];
    u32 serverCommand;
    BattleClientServerCommandProc serverCommandProc;
    s32 serverCommandSequence;
    BattleViewPokemonListCommand pokemonListCommand;
    BattleViewPokemonSelectParam pokemonSelect;
    u16 heapId;
    u16 savedHp;
    u16 hintMessageId;
    u16 reservedItems[3];
    u8 clientId;
    u8 clientType;
    u8 mainSequence;
    u8 waitMessageShown;
    // The bag's BBAG_MODE_*: the Wonder Launcher in a link battle
    u8 bagMode;
    u8 shooterEnergy;
    u8 yesNoResult;
    u8 commandLimitOver;
    u8 commandCheckRequest;
    u8 extraActionCount;
    u8 moveInfoPosition;
    u8 moveInfoIdx;
    // Set once a Gym Leader's hint has started SEQ_BGM_BATTLESUPERIOR
    u8 superiorBgmPlayed : 1;
    u8 forceQuit : 1;
    u8 escapeSelected : 1;
    u8 commandCheckEnable : 1;
    u8 recordTimeUp : 1;
    u8 recordCanceled : 1;
    u8 changePokemonCount;
    u8 padding1BC; // Never read or written
    u8 turnCount;
    u8 changePokemonPosition[6];
    BattleClientStudioWork studio;
};

// The move the experience command's level-up is learning
static u16 sLearnMove;
// The frames of the ability swap's animation
static u32 sSwapTimer;
// The experience left to add
static u32 sExpLeft;
// The sequence of the move learning, and its timer
static s32 sExpSequence;
// Where the search for the moves learned at the new level goes on
static u32 sLearnIdx;
static BattleMonLevelUp sLevelUp;

static BattleClientCommandProc BattleClient_GetCommandProc(BattleClient *client, u32 cmd, u32 *locksRecordPlay);
static void BattleClient_SetMainProc(BattleClient *client, BOOL (*mainProc)(BattleClient *client));
static BOOL BattleClient_MainProcNormal(BattleClient *client);
static BOOL BattleClient_MainProcRecordPlay(BattleClient *client);
static void BattleClient_SetDummyReturnData(BattleClient *client);
static void Studio_InitAudienceTimers(BattleClientStudioWork *studio);
static BOOL BattleClient_SetupView(BattleClient *client, s32 *seq);
static BOOL BattleClient_RecordPlaySetupView(BattleClient *client, s32 *seq);
static void BattleClient_SaveFrontMonHp(BattleClient *client);
static u32 BattleClient_GetFrontMonHpLossRatio(BattleClient *client);
static BattleMon *BattleClient_GetSingleBattleFrontMon(BattleClient *client);
static BOOL BattleClient_PlayerSelectRotation(BattleClient *client, s32 *seq);
static u8 BattleClient_PickRotation(u8 dir);
static BOOL BattleClient_RecordPlaySelectRotation(BattleClient *client, s32 *seq);
static BOOL BattleClient_AISelectRotation(BattleClient *client, s32 *seq);
static void BattleClient_StartCommandLimitTimer(BattleClient *client);
static BOOL CheckIfOverCommandLimit(BattleClient *client);
static BOOL CheckActionSelectForceQuit(BattleClient *client, BattleClientCommandProc proc);
static void BattleClient_HideCommandLimitTimer(BattleClient *client);
static void BattleClient_SetActionPromptMessage(BattleClient *client, BattleMon *mon, BattleViewStringParam *param);
static void BattleClient_SetSelectActorProc(BattleClient *client, BattleClientCommandProc proc);
static BOOL BattleClient_RunSelectActorProc(BattleClient *client);
static s32 BattleClient_GetSelectSequence(void);
static u32 Studio_GetTurnMessageId(BattleClient *client);
static void Studio_SetLastChoiceResult(BattleClient *client, u32 value);
static BOOL BattleClient_PlayerSelectActionNormal(BattleClient *client, s32 *seq);
static BOOL BattleClient_PlayerSelectActionStudio(BattleClient *client, s32 *seq);
static BOOL BattleClient_PlayerSelectAction(BattleClient *client, s32 *seq);
static void Studio_SetSequence(BattleClientStudioWork *studio, u8 seq, u8 nextSequence);
static BOOL Studio_PlayTurnMessages(BattleClient *client);
static s32 Studio_FindScene(const BattleScriptedRules *rules, BattleClientStudioWork *studio, s32 turn, s32 outcome);
static BOOL Studio_HasChoiceScene(const BattleScriptedRules *rules, BattleClientStudioWork *studio, s32 turn);
static void Studio_SetChoiceField(const BattleScriptedRules *rules, BattleClientStudioWork *studio);
static BOOL Studio_IsStateReached(const BattleScriptedRules *rules, BattleClientStudioWork *studio);
static u32 Studio_GetSavedChoice(BattleClient *client, BattleClientStudioWork *studio);
static void Studio_SaveChoice(BattleClient *client, s32 scene, u32 value);
static u32 Studio_GetEnding(BattleClient *client);
static void Studio_SetEnding(BattleClient *client, u32 value);
static void Studio_DecideEnding(BattleClient *client, const BattleScriptedRules *rules, s32 scene);
static void Studio_ScoreEndScene(BattleClient *client, const BattleScriptedRules *rules, s32 scene);
static void Studio_ClearSceneTriggers(BattleClientStudioWork *studio);
static void Studio_StartChoiceSelect(BattleClient *client, const BattleScriptedRules *rules,
                                     BattleClientStudioWork *studio);
static void Studio_FreeChoiceStringBufs(BattleClientStudioWork *studio);
static BOOL Studio_PlayScene(BattleClient *client);
static void Studio_RecordChoice(const BattleScriptedRules *rules, BattleClientStudioWork *studio, s32 scene, u32 value);
static s32 Studio_GetNextState(BattleClientStudioWork *studio, s32 event);
static void Studio_SetStagingWait(BattleClientStudioWork *studio, u8 nextSequence);
static BOOL Studio_UpdateStaging(const BattleScriptedRules *rules, BattleClient *client);
static s16 StudioRules_GetTurnEvent(const BattleScriptedRules *rules, u8 turn);
static BOOL Studio_ChangeField(BattleClient *client);
static u32 Studio_GetResultMessageId(BattleClient *client, const BattleScriptedRules *rules, BattleSetup *setup);
static BOOL Studio_ShowResult(BattleClient *client);
static BOOL RecordPlaySelectActionCore(BattleClient *client, s32 *seq, BOOL playStudioScene);
static BOOL RecordPlaySelectAction(BattleClient *client, s32 *seq);
static void SetNullReturnAction(BattleClient *client);
static BOOL BattleClient_ActionSelectInit(BattleClient *client, s32 *seq);
static void BattleClient_ShowSelectMessage(BattleClient *client, const BattleViewStringParam *param);
static BOOL BattleClient_ActionForceQuit(BattleClient *client, s32 *seq);
static BOOL BattleClient_ActionSelectRoot(BattleClient *client, s32 *seq);
static BOOL BattleClient_ActionTrainerHint(BattleClient *client, s32 *seq);
static BOOL CheckTrainerHintMessage(BattleClient *client, u16 *messageId);
static BOOL BattleClient_ActionSelectFight(BattleClient *client, s32 *seq);
static void SetupRotationSelectParam(BattleClient *client, BattleViewSelectTargetParam *param);
static BOOL BattleClient_ActionViewMoveInfo(BattleClient *client, s32 *seq);
static BOOL BattleClient_ActionSwitchPokemon(BattleClient *client, s32 *seq);
static BOOL BattleClient_ActionSelectItem(BattleClient *client, s32 *seq);
static BOOL BattleClient_ActionViewScript(BattleClient *client, s32 *seq);
static BOOL BattleClient_ActionSelectStudioChoice(BattleClient *client, s32 *seq);
static BOOL IsPokemonBallTargetHiding(BattleClient *client);
static BOOL BattleClient_ActionSelectEscape(BattleClient *client, s32 *seq);
static BOOL BattleClient_ActionSelectAutoRest(BattleClient *client, s32 *seq);
static BOOL BattleClient_ActionSelectFinish(BattleClient *client, s32 *seq);
static void selectItemWork_Init(BattleClient *client);
static void selectItemWork_Reserve(BattleClient *client, u8 index, u16 item);
static void selectItemWork_Restore(BattleClient *client, u8 index);
static void selectItemWork_Quit(BattleClient *client);
static void shooterWork_Init(BattleClient *client);
static void shooterWork_SetCost(BattleClient *client, u8 index, u8 cost);
static u8 shooterWork_GetCost(BattleClient *client, u8 index);
static u8 shooterWork_GetTotalCost(BattleClient *client);
static BOOL AutoSelectAction(BattleClient *client, BattleMon *mon, BattleAction *action);
static BOOL CheckForSelectableMove(BattleClient *client, BattleMon *mon, BattleAction *action);
static void SetStruggleAction(BattleAction *action, BattleClient *client, BattleMon *mon);
static BOOL IsUnselectableMove(BattleClient *client, BattleMon *mon, u16 move, BattleViewStringParam *param);
static u8 StoreSelectableMoveFlag(BattleClient *client, BattleMon *mon, u8 *selectable);
static BOOL CanMonUseHeldItem(BattleClient *client, BattleMon *mon);
static u32 CanMonSwitch(BattleClient *client, BattleMon *mon, u8 *trapMonId, u16 *trapAbility);
static u32 CheckEscapeBlocked(BattleClient *client, u8 *trapMonId, u16 *trapAbility);
static u32 IsMonTrapped(BattleClient *client, BattleMon *mon, u8 *trapMonId, u16 *trapAbility);
static BOOL DoesMonHaveShadowTag(BattleClient *client, BattleMon *mon);
static BOOL IsMonTrappedByArenaTrap(BattleClient *client, BattleMon *mon);
static BOOL IsMonSteelType(BattleClient *client, BattleMon *mon);
static void ClearAISwitchReserved(BattleClient *client);
static BOOL IsAISwitchReserved(BattleClient *client, u8 slot);
static void ReserveAISwitch(BattleClient *client, u8 index, u8 slot);
static BOOL AISwitchChecks(BattleClient *client, BattleMon *mon, u8 index, u8 *slot);
static BattleMon *PickRandomOpponent(BattleClient *client, u8 pos);
static BOOL ShouldSwitchIfPerishSongLastTurn(BattleClient *client, BattleMon *mon);
static BOOL ShouldSwitchIfWonderGuard(BattleClient *client, BattleMon *mon, BattleMon *target);
static BOOL ShouldSwitchIfNoEffectiveMoves(BattleClient *client, BattleMon *mon, BattleMon *target);
static BOOL ShouldSwitchIfChoicedIntoIneffectiveMove(BattleClient *client, BattleMon *mon, BattleMon *target);
static BOOL ShouldSwitchIfTypeAbsorbingAbility(BattleClient *client, BattleMon *mon, BattleMon *target, u8 *slot);
static BOOL ShouldSwitchIfAsleepWithNaturalCure(BattleClient *client, BattleMon *mon, u8 *slot);
static BOOL FinalSwitchChecks(BattleClient *client, BattleMon *mon, BattleMon *target, u8 *slot);
static BOOL CheckMonsForTypeAbsorbingAbility(BattleClient *client, u16 ability, u8 *slot);
static BOOL CheckIfMonToSwitchToWithSEMove(BattleClient *client, BattleMon *target, s32 minEffectiveness);
static BOOL FindPartyMonResistingType(BattleClient *client, u8 moveType, s32 maxEffect, u8 *partyIdx);
static BOOL DoesMonHaveSuperEffectiveMove(BattleClient *client, BattleMon *attacker, BattleMon *defender,
                                          s32 minEffect);
static u8 AIPickRotationPosition(BattleClient *client);
static BOOL AISelectAction(BattleClient *client, s32 *seq);
static u8 GetNumberBattleReadyPartyMons(BattleClient *client, u8 *list);
static void PickBestMonToSwitchInto(BattleClient *client, u8 *list, u8 count, BattleMon *defender);
static void BattleClient_SetupPokemonSelect(BattleClient *client, u8 mode, u8 count, BattleViewPokemonListCommand *cmd,
                                            BattleViewPokemonSelectParam *select);
static void BattleClient_SetSelectedChangeActions(BattleClient *client, const BattleViewPokemonSelectParam *select);
static void BattleClient_SetAutoChangeActions(BattleClient *client);
static u8 CollectOwnChangePositions(BattleClient *client, u8 *positions);
static BOOL BattleClient_PlayerConfirmUseNextPokemon(BattleClient *client, s32 *seq);
static BOOL BattleClient_PlayerSelectChangePokemonFainted(BattleClient *client, s32 *seq);
static BOOL BattleClient_PlayerSelectChangePokemonMidTurn(BattleClient *client, s32 *seq);
static BOOL AISelectChangePokemon(BattleClient *client, s32 *seq);
static BOOL BattleClient_RecordPlaySelectChangePokemon(BattleClient *client, s32 *seq);
static BOOL PlayerSelectChangePokemon(BattleClient *client, s32 *seq, u8 mode);
static BOOL IsRotationFrontFainted(BattleClient *client);
static u32 RotateToLivingMon(BattleClient *client, BattleAction *action);
static BOOL BattleClient_PlayerConfirmShiftSwitch(BattleClient *client, s32 *seq);
static BOOL BattleClient_StoreRecordData(BattleClient *client, s32 *seq);
static BOOL BattleClient_RecordPlayExitCommBattle(BattleClient *client, s32 *seq);
static BOOL BattleClient_ExitCommBattle(BattleClient *client, s32 *seq);
static u32 GetBattleResultForClient(BattleClient *client);
static BOOL BattleClient_RecordPlayExitTrainerBattle(BattleClient *client, s32 *seq);
static BOOL BattleClient_ExitTrainerBattle(BattleClient *client, s32 *seq);
static BOOL BattleClient_RecordPlayExitFacilityBattle(BattleClient *client, s32 *seq);
static BOOL BattleClient_ExitFacilityBattle(BattleClient *client, s32 *seq);
static void ShowTrainerWinLoseMessage(BattleClient *client, u32 result, u8 which);
static BOOL BattleClient_ExitWildBattleWin(BattleClient *client, s32 *seq);
static BOOL BattleClient_ExitWildBattleLose(BattleClient *client, s32 *seq);
static BOOL BattleClient_ShowTimeUpMessage(BattleClient *client, s32 *seq);
static BOOL BattleClient_RecordPlayServerCommandLoop(BattleClient *client, s32 *seq);
static BOOL BattleClient_ServerCommandLoop(BattleClient *client, s32 *seq);
static BOOL BattleClient_ScRecallMessage(BattleClient *client, s32 *seq, const u32 *args);
static u16 BattleClient_GetRecallMessage(BattleClient *client, u8 clientId, BOOL *withName);
static BOOL BattleClient_ScRecall(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScSendOut(BattleClient *client, s32 *seq, const u32 *args);
static u16 BattleClient_GetPlayerSendOutMessage(BattleClient *client);
static BOOL BattleClient_ScMessageStd(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScMessageStdSE(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScMessageSet(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScMessageSetSE(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScMoveMessage(BattleClient *client, s32 *seq, const u32 *args);
static s32 BattleClient_GetMoveAnimType(BattleClient *client, u16 move, u8 pos);
static BOOL BattleClient_ScMoveAnim(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScSetMonVisible(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScDamage(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScDamagePlural(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOneHitKO(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScSetGaugeStatus(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScConfusionDamage(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScFaint(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScShowMon(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScStatDownEffect(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScStatUpEffect(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScWeatherStart(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScWeatherEnd(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScUpdateHpGauge(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScUseHeldItem(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScFaintHpGauge(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScSwapPosition(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScMoveToCenter(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScSubstituteCreate(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScSubstituteDelete(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScTransform(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScDamageEffect(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScPlayBgm(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScHideMessageWindow(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScAddEVs(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScExpGain(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ForgetMoveSECallback(u32 event);
static BOOL BattleClient_LearnMoveSequence(BattleClient *client, s32 *seq, BattleMon *mon);
static BOOL BattleClient_ScBallThrow(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScBallThrowTrainer(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScRotation(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScChangeAbility(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScSwapAbility(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScIllusionBreak(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScEffect(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScEffectByPosition(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScEffectBetweenPosition(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScChangeForm(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScAbilityPopupIn(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScAbilityPopupOut(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpSubtractHp(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpAddHp(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpSubtractPP(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpSubtractOriginalPP(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpSetMoveUsed(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpZeroHp(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpAddPP(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpAddOriginalPP(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpRaiseStatStage(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpLowerStatStage(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpSetStatStages(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpRecoverStatStages(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpResetStatStages(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpAddCritStage(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpSetCondition(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpCureCondition(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpCureMoveCondition(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpSendIn(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpChangeType(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpConditionTurnCheck(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpConsumeItem(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpUpdateUsedMove(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpSetConditionFlag(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpClearConditionFlag(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpSetTurnFlag(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpClearTurnFlag(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpChangeAbility(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpSetItem(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpUpdateMove(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpClearForSwitch(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpAddFieldEffect(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpAddFieldEffectDependMon(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpRemoveFieldEffectDependMon(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpRemoveFieldEffect(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpSetCounter(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpBatonPass(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpCreateSubstitute(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpDeleteSubstitute(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpAddShooterEnergy(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpSetupIllusion(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpClearConsumedItem(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpCureMonDependentConditions(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpAddDamageRecord(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpTurnCheck(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpFieldTurnCheck(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpSetBaseStat(BattleClient *client, s32 *seq, const u32 *args);
static BOOL BattleClient_ScOpSetWeight(BattleClient *client, s32 *seq, const u32 *args);
static void BattleClient_LoadAIItems(BattleClient *client);
static u16 AICheckItemUse(BattleClient *client, BattleMon *mon, BattleParty *party);
static BOOL IsXItem(u16 item, BattleMon *mon);
static BOOL IsStatusCureItem(u16 item, BattleMon *mon);
static void RecordPlayer_Init(BattleClientRecordPlayer *recordPlayer);
static void RecordPlayer_SetMaxChapter(BattleClientRecordPlayer *recordPlayer, u32 maxChapter);
static BOOL RecordPlayer_IsQuitDone(BattleClientRecordPlayer *recordPlayer);
static void RecordPlayer_ReachChapter(BattleClientRecordPlayer *recordPlayer);
static u32 RecordPlayer_GetResult(BattleClientRecordPlayer *recordPlayer);
static void RecordPlayer_StartSkip(BattleClientRecordPlayer *recordPlayer, u32 target);
static void RecordPlayer_EndSkip(BattleClientRecordPlayer *recordPlayer);
static BOOL RecordPlayer_IsSkipDone(BattleClientRecordPlayer *recordPlayer);
static u32 RecordPlayer_GetSkipTarget(BattleClientRecordPlayer *recordPlayer);
static BOOL RecordPlayer_TryLock(BattleClientRecordPlayer *recordPlayer);
static void RecordPlayer_Unlock(BattleClientRecordPlayer *recordPlayer);
static void RecordPlayer_SetDataEnd(BattleClientRecordPlayer *recordPlayer);
static void RecordPlayer_Update(BattleClient *client, BattleClientRecordPlayer *recordPlayer);
static void Studio_PlayAudienceSE(BattleClientStudioWork *studio, u32 reaction);
static void Studio_ReactAudience(BattleViewCore *core, BattleClientStudioWork *studio, u32 reaction);
static void Studio_AudienceLeave(BattleViewCore *core, BattleClientStudioWork *studio, u16 level);
static void Studio_ReactToScenePoints(BattleViewCore *core, BattleClientStudioWork *studio);
static void Studio_ReactToFame(BattleViewCore *core, BattleClientStudioWork *studio, int fame);
static void Studio_AddFamePoints(BattleClient *client, BattleClientStudioWork *studio, BattleParty *party);
static void StudioScore_AddScenePoints(BattleClient *client, BattleClientStudioScore *score, s32 scene);
static void StudioScore_SetTurnPoints(BattleClient *client, BattleClientStudioScore *score);
static void StudioScore_AddChoicePoints(BattleClient *client, BattleClientStudioScore *score, s32 scene, u32 index);
static s32 StudioScore_CalculationTotal(BattleClient *client, BattleClientStudioScore *score);
static void Studio_UpdateAudience(BattleClient *client);
static void Studio_PlayEndingBgm(BattleMainModule *mainModule);

// A server command a client handles, with its handler for each client type
typedef struct {
    u8 cmd;
    // Whether a playback can't be quit while the command runs (RecordPlayer_TryLock)
    u8 locksRecordPlay;
    BattleClientCommandProc procs[BATTLE_CLIENT_TYPE_COUNT];
} BattleClientCommandEntry;

// The group of the studio's messages for each grade of the player's studio fame (BattleSetup.studioGrade)
static const u8 sGradeMessageGroups[5] = { 0, 0, 0, 1, 2 };

// 0x021d7070: the commands that the clients handle (also used by the other ranges' handlers)
static const BattleClientCommandEntry sCommandProcTable[15] = {
    { BATTLE_ACTION_COMMAND_SETUP_VIEW, 1, { BattleClient_SetupView, NULL, BattleClient_RecordPlaySetupView } },
    { BATTLE_ACTION_COMMAND_SELECT_ROTATION,
      0,
      { BattleClient_PlayerSelectRotation, BattleClient_AISelectRotation, BattleClient_RecordPlaySelectRotation } },
    { BATTLE_ACTION_COMMAND_SELECT_ACTION,
      0,
      { BattleClient_PlayerSelectAction, AISelectAction, RecordPlaySelectAction } },
    { BATTLE_ACTION_COMMAND_CONFIRM_NEXT_POKEMON, 0, { BattleClient_PlayerConfirmUseNextPokemon, NULL, NULL } },
    { BATTLE_ACTION_COMMAND_SELECT_CHANGE_FAINTED,
      0,
      { BattleClient_PlayerSelectChangePokemonFainted, AISelectChangePokemon,
        BattleClient_RecordPlaySelectChangePokemon } },
    { BATTLE_ACTION_COMMAND_SELECT_CHANGE_MID_TURN,
      0,
      { BattleClient_PlayerSelectChangePokemonMidTurn, AISelectChangePokemon,
        BattleClient_RecordPlaySelectChangePokemon } },
    { BATTLE_ACTION_COMMAND_CONFIRM_SHIFT_SWITCH,
      0,
      { BattleClient_PlayerConfirmShiftSwitch, NULL, BattleClient_RecordPlaySelectChangePokemon } },
    { BATTLE_ACTION_COMMAND_SERVER_COMMAND,
      0,
      { BattleClient_ServerCommandLoop, NULL, BattleClient_RecordPlayServerCommandLoop } },
    { BATTLE_ACTION_COMMAND_STORE_RECORD, 0, { BattleClient_StoreRecordData, NULL, NULL } },
    { BATTLE_ACTION_COMMAND_EXIT_TRAINER,
      1,
      { BattleClient_ExitTrainerBattle, NULL, BattleClient_RecordPlayExitTrainerBattle } },
    { BATTLE_ACTION_COMMAND_EXIT_FACILITY,
      1,
      { BattleClient_ExitFacilityBattle, NULL, BattleClient_RecordPlayExitFacilityBattle } },
    { BATTLE_ACTION_COMMAND_EXIT_WILD_WINDOW, 1, { BattleClient_ExitWildBattleWin, NULL, NULL } },
    { BATTLE_ACTION_COMMAND_EXIT_WILD_LOSE, 1, { BattleClient_ExitWildBattleLose, NULL, NULL } },
    { BATTLE_ACTION_COMMAND_EXIT_COMM,
      1,
      { BattleClient_ExitCommBattle, NULL, BattleClient_RecordPlayExitCommBattle } },
    { BATTLE_ACTION_COMMAND_TIME_UP, 1, { BattleClient_ShowTimeUpMessage, NULL, NULL } },
};

// The studio's next step for each state, by the event that happened
typedef struct {
    s32 state;
    s32 next[5];
} BattleStudioTransition;

static const BattleStudioTransition sStudioTransitions[7] = {
    { 0x00, { 1, 0, -1, 1, 2 } },   { 0x10, { 2, 3, 5, -1, -1 } },  { 0x11, { 0, 3, 5, 6, 5 } },
    { 0x01, { 1, 4, 6, -1, -1 } },  { 0x21, { -1, -1, 6, -1, 0 } }, { 0x12, { 8, -1, 5, 0, -1 } },
    { 0x22, { 7, -1, 0, -1, -1 } },
};

// A type and the abilities that absorb moves of it, for the AI's switch checks
typedef struct {
    u8 type;
    u16 abilities[4];
} TypeAbsorbingAbilities;

static const TypeAbsorbingAbilities sTypeAbsorbingAbilities[4] = {
    { TYPE_WATER, { ABILITY_WATER_ABSORB, ABILITY_STORM_DRAIN, ABILITY_DRY_SKIN, 0 } },
    { TYPE_ELECTRIC, { ABILITY_VOLT_ABSORB, ABILITY_MOTOR_DRIVE, ABILITY_LIGHTNINGROD, 0 } },
// BUG: Overgrow doesn't absorb Grass moves; Sap Sipper does
#ifdef BUGFIX
    { TYPE_GRASS, { ABILITY_SAP_SIPPER, 0, 0, 0 } },
#else
    { TYPE_GRASS, { ABILITY_OVERGROW, 0, 0, 0 } },
#endif
    { TYPE_FIRE, { ABILITY_FLASH_FIRE, 0, 0, 0 } },
};

// The item that restores a stat stage, and the stage, of each X item
typedef struct {
    u8 param;
    u8 stat;
} BattleClientItemStat;

// The item that cures a condition, and the condition
typedef struct {
    u8 param;
    u8 condition;
} BattleClientItemCondition;

// How many of the audience leave for a movie's score
typedef struct {
    u8 min;
    u8 max;
    u8 base;
    u8 range;
} BattleClientAudienceLeave;

// The sounds a reaction of the audience plays, before and after the twelfth
typedef struct {
    u32 se;
    u32 seLate;
} BattleClientAudienceSE;

// The most mons the AI may have left to use the item in each of its four slots
static const u8 sAIItemMaxMons[4] = { 6, 4, 2, 1 };
// The points a movie scores for its star's fame
// The messages of an escape, by its kind
BattleClient *BattleClient_Create(BattleMainModule *mainModule, BattlePokemonCon *pokemonCon, u8 commMode,
                                  NetHandle *netHandle, u16 clientId, u16 numberCoverPosition, u8 isAI,
                                  u32 commCompetitor, BOOL recordPlay, MATHRandContext32 *rand, HeapID heapId) {
    BattleClient *client = GFL_HeapAllocate(heapId, sizeof(BattleClient), TRUE, "btl_client.c", 0x281);
    BOOL netFlag = TRUE;
    u32 i;
    u32 type;

    if (commMode == 0 || isAI) {
        netFlag = FALSE;
    }
    client->clientId = clientId;
    client->heapId = heapId;
    client->clientType = isAI;
    client->adapter = BattleAdapter_Create(netHandle, clientId, netFlag, heapId);
    client->party = GetClientParty(pokemonCon, clientId);
    client->mainModule = mainModule;
    client->pokemonCon = pokemonCon;
    client->numberCoverPosition = numberCoverPosition;
    client->procActionIdx = 0;
    client->unk129 = clientId;
    client->rotationDirection = 0;
    client->viewCore = NULL;
    client->savedHp = 0;
    client->commandQueue = GFL_HeapAllocate(heapId, sizeof(BattleServerCommandQueue), TRUE, "btl_client.c", 0x292);
    client->mainProc = BattleClient_MainProcNormal;
    client->mainSequence = 0;
    client->commandCheckServer = NULL;
    client->commandCheckEnable = FALSE;
    client->commandCheckRequest = 0;
    client->waitMessageShown = 0;
    client->shooterEnergy = 0;
    client->commandLimitTime = 0;
    client->gameLimitTime = 0;
    client->commandLimitOver = 0;
    client->superiorBgmPlayed = 0;
    client->forceQuit = 0;
    client->recordTimeUp = 0;
    client->recordCanceled = 0;
    client->field = GetBattleField(mainModule);
    client->turnCount = 0;
    client->bagMode = commCompetitor;
    BattleClientIDList_Init(&client->clientIdList);
    RecordPlayer_Init(&client->recordPlayer);
    BattleClient_LoadAIItems(client);
    client->aiRand = *rand;
    if (client->clientType == BATTLE_CLIENT_TYPE_AI && recordPlay == 0) {
        u32 aiFlags = GetClientAIFlags(client->mainModule, client->clientId);

        client->aiVM = TrainerAI_CreateVM(client->mainModule, GetServerFlow(client->mainModule), client->pokemonCon,
                                          aiFlags, client->heapId);
    } else {
        client->aiVM = NULL;
    }
    for (i = 0; i < 4; i++) {
        client->hintShown[i] = 0;
    }
    type = GetStudioMode(client->mainModule);
    if (client->clientType == BATTLE_CLIENT_TYPE_PLAYER && IsRecordingEnabled(client->mainModule)) {
        client->recorder = BattleRecorder_Create(heapId, type);
    } else {
        client->recorder = NULL;
    }
    if (type == BTL_STUDIO_MODE_PLAYBACK) {
        BattleSetup *setup = GetBattleSetup(client->mainModule);
        client->studio.audienceCount = setup->audienceCount;
        client->studio.audienceMask = setup->audience;
    }
    return client;
}

void BattleClient_Delete(BattleClient *client) {
    if (client->recorder != NULL) {
        BattleRecorder_Delete(client->recorder);
    }
    if (client->aiVM != NULL) {
        TrainerAI_DeleteVM(client->aiVM);
    }
    GFL_HeapFree(client->commandQueue);
    BattleAdapter_Delete(client->adapter);
    GFL_HeapFree(client);
}

void BattleClient_SetForceQuit(BattleClient *client) {
    client->forceQuit = TRUE;
}

void *BattleClient_GetRecordData(BattleClient *client, u32 *size) {
    if (client->recorder != NULL) {
        return BattleRecorder_GetData(client->recorder, size);
    }
    return NULL;
}

void BattleClient_SetRecordPlayData(BattleClient *client, BattleRecordReader *reader) {
    client->clientType = BATTLE_CLIENT_TYPE_RECORD_PLAY;
    client->recordReader = reader;
    RecordPlayer_SetMaxChapter(&client->recordPlayer, BattleRecordReader_CountChapters(reader));
}

void BattleClient_SetViewCore(BattleClient *client, BattleViewCore *viewCore) {
    client->viewCore = viewCore;
}

void BattleClient_SetCommandCheckServer(BattleClient *client, BattleServer *server) {
    client->commandCheckServer = server;
    client->commandCheckEnable = TRUE;
}

BattleAdapter *BattleClient_GetAdapter(BattleClient *client) {
    return client->adapter;
}

BOOL BattleClient_Main(BattleClient *client) {
    return client->mainProc(client);
}

void BattleClient_StartChapterSkip(BattleClient *client, u32 chapter) {
    BattleRecordReader_Reset(client->recordReader);
    BattleAdapter_ClearSendCommand(client->adapter);
    RecordPlayer_StartSkip(&client->recordPlayer, chapter);
    BattleClient_SetMainProc(client, BattleClient_MainProcRecordPlay);
}

void BattleClient_EndChapterSkip(BattleClient *client) {
    RecordPlayer_EndSkip(&client->recordPlayer);
    BattleClient_SetMainProc(client, BattleClient_MainProcNormal);
}

BOOL BattleClient_IsRecordPlay(BattleClient *client) {
    if (client->clientType == BATTLE_CLIENT_TYPE_RECORD_PLAY) {
        return TRUE;
    }
    return FALSE;
}

u16 BattleClient_GetRecordMaxChapter(BattleClient *client) {
    return client->recordPlayer.maxChapter;
}

BOOL BattleClient_IsChapterSkipping(BattleClient *client) {
    if (client->mainProc == BattleClient_MainProcRecordPlay) {
        return TRUE;
    }
    return FALSE;
}

u32 BattleClient_GetFirstActionMove(BattleClient *client) {
    return client->actions[0].bits.move;
}

void BattleClient_AddShooterEnergy(BattleClient *client, u8 value) {
    client->shooterEnergy += value;
    if (client->shooterEnergy > SHOOTER_ENERGY_MAX) {
        client->shooterEnergy = SHOOTER_ENERGY_MAX;
    }
}

static void BattleClient_SetMainProc(BattleClient *client, BOOL (*mainProc)(BattleClient *client)) {
    client->mainProc = mainProc;
    client->mainSequence = 0;
}

static BOOL BattleClient_MainProcNormal(BattleClient *client) {
    RecordPlayer_Update(client, &client->recordPlayer);
    switch (client->mainSequence) {
    case CLIENT_MAIN_SEQUENCE_RECV_COMMAND: {
        u32 cmd = BattleAdapter_GetRecvCommand(client->adapter);

        if (client->clientType == BATTLE_CLIENT_TYPE_RECORD_PLAY && (client->recordTimeUp || client->recordCanceled) &&
            cmd == 0) {
            return FALSE;
        }
        BattleClient_SetDummyReturnData(client);
        if (cmd == BATTLE_ACTION_COMMAND_QUIT) {
            const BattleClientIDList *list;

            BattleAdapter_GetRecvData(client->adapter, (const void **)&list);
            client->clientIdList = *list;
            client->commandSequence = 0;
            client->mainSequence = CLIENT_MAIN_SEQUENCE_RETURN_LAST;
        } else if (cmd != 0) {
            u32 locksRecordPlay;

            client->commandProc = BattleClient_GetCommandProc(client, cmd, &locksRecordPlay);
            if (locksRecordPlay) {
                if (!RecordPlayer_TryLock(&client->recordPlayer)) {
                    client->mainSequence = CLIENT_MAIN_SEQUENCE_WAIT_RECORD_QUIT;
                    break;
                }
            } else {
                RecordPlayer_Unlock(&client->recordPlayer);
            }
            if (client->commandProc != NULL) {
                client->mainSequence = CLIENT_MAIN_SEQUENCE_RUN_COMMAND;
                client->commandSequence = 0;
            } else {
                client->commandSequence = 0;
                client->mainSequence = CLIENT_MAIN_SEQUENCE_RETURN;
            }
        } else if (client->forceQuit) {
            return TRUE;
        }
        break;
    }
    case CLIENT_MAIN_SEQUENCE_RUN_COMMAND:
        if (client->commandProc(client, &client->commandSequence)) {
            if (client->forceQuit) {
                return TRUE;
            }
            if (RecordPlayer_IsQuitDone(&client->recordPlayer)) {
                client->mainSequence = CLIENT_MAIN_SEQUENCE_RECORD_QUIT;
            } else {
                client->mainSequence = CLIENT_MAIN_SEQUENCE_RETURN;
            }
        }
        break;
    case CLIENT_MAIN_SEQUENCE_RETURN:
        if (BattleAdapter_SetReturnData(client->adapter, client->returnData, client->returnDataSize)) {
            client->mainSequence = CLIENT_MAIN_SEQUENCE_RECV_COMMAND;
        }
        if (client->forceQuit) {
            return TRUE;
        }
        break;
    case CLIENT_MAIN_SEQUENCE_RETURN_LAST:
        if (BattleAdapter_SetReturnData(client->adapter, client->returnData, client->returnDataSize)) {
            client->mainSequence = CLIENT_MAIN_SEQUENCE_END;
        }
        if (client->forceQuit) {
            return TRUE;
        }
        break;
    case CLIENT_MAIN_SEQUENCE_WAIT_RECORD_QUIT:
        if (RecordPlayer_IsQuitDone(&client->recordPlayer)) {
            client->mainSequence = CLIENT_MAIN_SEQUENCE_RECORD_QUIT;
        }
        break;
    case CLIENT_MAIN_SEQUENCE_RECORD_QUIT:
        if (RecordPlayer_GetResult(&client->recordPlayer) == RECORD_PLAYER_RESULT_QUIT) {
            client->mainSequence = CLIENT_MAIN_SEQUENCE_END;
            break;
        }
        if (client->viewCore != NULL) {
            GFL_SoundPlayerSetMuteStateEx(1, 0x3e);
            PokemonVoice_ResetMasterVolume();
        }
        client->mainSequence = CLIENT_MAIN_SEQUENCE_RECORD_SKIP;
        break;
    case CLIENT_MAIN_SEQUENCE_RECORD_SKIP:
        if (!GFL_SoundBGMIsFading()) {
            u32 chapter = RecordPlayer_GetSkipTarget(&client->recordPlayer);

            GFL_SoundPlayerSetMuteStateEx(0, 1);
            BattleMain_StartRecordSkip(client->mainModule, chapter);
            PokemonVoice_SetMasterVolume(0);
        }
        break;
    case CLIENT_MAIN_SEQUENCE_END:
        return TRUE;
    }
    Studio_UpdateAudience(client);
    return FALSE;
}

static BOOL BattleClient_MainProcRecordPlay(BattleClient *client) {
    RecordPlayer_Update(client, &client->recordPlayer);
    switch (client->mainSequence) {
    case CLIENT_SKIP_SEQUENCE_INIT:
        client->mainSequence = CLIENT_SKIP_SEQUENCE_RECV_COMMAND;
    case CLIENT_SKIP_SEQUENCE_RECV_COMMAND:
        if (!RecordPlayer_IsSkipDone(&client->recordPlayer)) {
            u32 cmd = BattleAdapter_GetRecvCommand(client->adapter);

            if (cmd != 0) {
                client->commandProc = BattleClient_GetCommandProc(client, cmd, NULL);
                if (client->commandProc != NULL) {
                    client->mainSequence = CLIENT_SKIP_SEQUENCE_RUN_COMMAND;
                    client->commandSequence = 0;
                } else {
                    BattleClient_SetDummyReturnData(client);
                    client->mainSequence = CLIENT_SKIP_SEQUENCE_RETURN;
                    client->commandSequence = 0;
                }
            }
        } else {
            if (client->viewCore != NULL) {
                GFL_SoundPlayerSetMuteStateEx(1, 1);
                BattleViewCore_StartFadeIn(client->viewCore);
                GFL_SoundBGMFadeIn(30);
                BattleViewEffect_SetMuteSE(0);
                PokemonVoice_ResetMasterVolume();
            }
            client->mainSequence = CLIENT_SKIP_SEQUENCE_FADE_IN;
        }
        break;
    case CLIENT_SKIP_SEQUENCE_RUN_COMMAND:
        if (client->commandProc(client, &client->commandSequence)) {
            client->mainSequence = CLIENT_SKIP_SEQUENCE_RETURN;
            client->commandSequence = 0;
            if (BattleViewEffect_GetWork()) {
                BattleViewEffect_SetMuteSE(1);
            }
        }
        break;
    case CLIENT_SKIP_SEQUENCE_RETURN:
        if (BattleAdapter_SetReturnData(client->adapter, client->returnData, client->returnDataSize)) {
            client->mainSequence = CLIENT_SKIP_SEQUENCE_RECV_COMMAND;
        }
        break;
    case CLIENT_SKIP_SEQUENCE_FADE_IN:
        if (client->viewCore != NULL && BattleViewCore_WaitFadeIn(client->viewCore) && !GFL_SoundBGMIsFading()) {
            u16 chapter = RecordPlayer_GetSkipTarget(&client->recordPlayer);

            BattleViewCore_ShowRecorderChapter(client->viewCore, chapter, chapter);
            BattleMain_EndRecordSkip(client->mainModule);
        }
        break;
    case CLIENT_SKIP_SEQUENCE_END:
        return TRUE;
    }
    return FALSE;
}

static void BattleClient_SetDummyReturnData(BattleClient *client) {
    client->dummyReturnData = 0;
    client->returnData = &client->dummyReturnData;
    client->returnDataSize = sizeof(client->dummyReturnData);
}

static BattleClientCommandProc BattleClient_GetCommandProc(BattleClient *client, u32 cmd, u32 *locksRecordPlay) {
    u32 i;

    for (i = 0; i < NELEMS(sCommandProcTable); i++) {
        if (cmd == sCommandProcTable[i].cmd) {
            if (locksRecordPlay != NULL) {
                *locksRecordPlay = sCommandProcTable[i].locksRecordPlay;
            }
            return sCommandProcTable[i].procs[client->clientType];
        }
    }
    return NULL;
}

void BattleClient_GetClientIDList(BattleClient *client, BattleClientIDList *list) {
    *list = client->clientIdList;
}

BOOL BattleClient_IsGameTimeUp(BattleClient *client) {
    if (client->clientType != BATTLE_CLIENT_TYPE_RECORD_PLAY) {
        if (client->gameLimitTime != 0) {
            return BattleViewEffect_IsTimeUp(BATTLE_VIEW_TIMER_BATTLE);
        }
        return FALSE;
    }
    return client->recordTimeUp;
}

BOOL BattleClient_IsRecordPlayCanceled(BattleClient *client) {
    return client->recordCanceled;
}

static void Studio_InitAudienceTimers(BattleClientStudioWork *studio) {
    int i;

    for (i = 0; i < 22; i++) {
        if ((studio->audienceMask >> i) & 1) {
            studio->audienceTimers[i] = GFL_RandomLC(300);
        }
    }
}

// The steps of BattleClient_SetupView: start the battle's view command, then wait for it and set up the timers
enum {
    SETUP_VIEW_SEQUENCE_START,
    SETUP_VIEW_SEQUENCE_WAIT_START,
};

static BOOL BattleClient_SetupView(BattleClient *client, s32 *seq) {
    switch (*seq) {
    case SETUP_VIEW_SEQUENCE_START:
        if (BattleSetup_GetBattleType(client->mainModule) != BTL_TYPE_CAPTURE_DEMO) {
            BattleViewCore_StartCommand(client->viewCore, BATTLE_VIEW_COMMAND_BATTLE_START);
        } else {
            BattleViewCore_StartCommand(client->viewCore, BATTLE_VIEW_COMMAND_CAPTURE_DEMO);
        }
        (*seq)++;
        break;
    case SETUP_VIEW_SEQUENCE_WAIT_START:
        if (BattleViewCore_WaitCommand(client->viewCore)) {
            client->commandLimitTime = GetCommandTimeLimit(client->mainModule);
            client->gameLimitTime = GetGameTimeLimit(client->mainModule);
            if (client->commandLimitTime != 0 || client->gameLimitTime != 0) {
                BattleViewEffect_CreateTimer(client->gameLimitTime, client->commandLimitTime);
                if (client->gameLimitTime != 0) {
                    BattleViewEffect_SetTimerVisible(BATTLE_VIEW_TIMER_BATTLE, 1, 1);
                }
            }
            BattleClient_SaveFrontMonHp(client);
            if (BattleClient_IsChapterSkipping(client)) {
                BattleViewCore_ShowRecorderSkipping(client->viewCore,
                                                    RecordPlayer_GetSkipTarget(&client->recordPlayer));
            }
            client->studio.audienceMask = BattleViewCore_GetTypeMask(client->viewCore);
            Studio_InitAudienceTimers(&client->studio);
            Studio_AddFamePoints(client, &client->studio, client->party);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static BOOL BattleClient_RecordPlaySetupView(BattleClient *client, s32 *seq) {
    if (client->viewCore != NULL) {
        BOOL done = BattleClient_SetupView(client, seq);

        if (done && BattleRecordReader_SkipTurnChunk(client->recordReader, client->clientId)) {
            RecordPlayer_ReachChapter(&client->recordPlayer);
        }
        return done;
    }
    BattleRecordReader_SkipTurnChunk(client->recordReader, client->clientId);
    return TRUE;
}

static void BattleClient_SaveFrontMonHp(BattleClient *client) {
    BattleMon *mon = BattleClient_GetSingleBattleFrontMon(client);

    if (mon != NULL) {
        client->savedHp = GetBattleMonStat(mon, BATTLEMON_HP);
    }
}

static u32 BattleClient_GetFrontMonHpLossRatio(BattleClient *client) {
    BattleMon *mon = BattleClient_GetSingleBattleFrontMon(client);

    if (mon != NULL) {
        u32 hp = GetBattleMonStat(mon, BATTLEMON_HP);

        if (hp >= client->savedHp) {
            return 0;
        }
        return (client->savedHp - hp) * 100 / hp;
    }
    return 0;
}

static BattleMon *BattleClient_GetSingleBattleFrontMon(BattleClient *client) {
    if (BattleSetup_GetBattleStyle(client->mainModule) == 0 && !GetCommMode(client->mainModule)) {
        u8 pos = GetOpponentClientID(client->mainModule, client->clientId, 0);

        return GetClientMonData(client->pokemonCon, pos, 0);
    }
    return NULL;
}

// The steps of BattleClient_PlayerSelectRotation: show the rotation screen, poll it until the player picks or the
// time runs out, pick one at random on a timeout, hide the timer and return the rotation
enum {
    ROTATION_SEQUENCE_SHOW,
    ROTATION_SEQUENCE_POLL,
    ROTATION_SEQUENCE_PICK_ON_TIMEOUT,
    ROTATION_SEQUENCE_HIDE_TIMER,
    ROTATION_SEQUENCE_RETURN,
};

static BOOL BattleClient_PlayerSelectRotation(BattleClient *client, s32 *seq) {
    u8 select;

    switch (*seq) {
    case ROTATION_SEQUENCE_SHOW:
        BattleViewCore_ShowRotationScreen(client->viewCore, client->rotationDirection);
        BattleClient_StartCommandLimitTimer(client);
        (*seq)++;
        break;
    case ROTATION_SEQUENCE_POLL:
        if (CheckIfOverCommandLimit(client)) {
            BattleViewCore_HideRotationScreen(client->viewCore);
            *seq = ROTATION_SEQUENCE_PICK_ON_TIMEOUT;
        } else if (BattleViewCore_PollRotationInput(client->viewCore, &select)) {
            client->rotationDirection = select;
            *seq = ROTATION_SEQUENCE_HIDE_TIMER;
        }
        break;
    case ROTATION_SEQUENCE_PICK_ON_TIMEOUT:
        client->rotationDirection = BattleClient_PickRotation(client->rotationDirection);
        (*seq)++;
        break;
    case ROTATION_SEQUENCE_HIDE_TIMER:
        BattleClient_HideCommandLimitTimer(client);
        (*seq)++;
        break;
    case ROTATION_SEQUENCE_RETURN:
        client->returnData = &client->rotationDirection;
        client->returnDataSize = 1;
        return TRUE;
    }
    return FALSE;
}

static u8 BattleClient_PickRotation(u8 dir) {
    u32 rand = GFL_RandomMTRange(100);

    if (dir == 0) {
        if (rand < 30) {
            dir = BATTLE_VIEW_EFFECT_ROTATE_THIRD;
        } else if (rand < 60) {
            dir = BATTLE_VIEW_EFFECT_ROTATE_SECOND;
        } else {
            dir = BATTLE_VIEW_EFFECT_ROTATE_NONE;
        }
    } else {
        // The rotation picked so far, a BTLV_EFFECT_ROTATE_*: the next pick keeps the front or brings the second or
        // third up, never the same one
        switch (dir) {
        case BATTLE_VIEW_EFFECT_ROTATE_NONE:
        default:
            dir = rand < 50 ? BATTLE_VIEW_EFFECT_ROTATE_SECOND : BATTLE_VIEW_EFFECT_ROTATE_THIRD;
            break;
        case BATTLE_VIEW_EFFECT_ROTATE_THIRD:
            dir = rand < 40 ? BATTLE_VIEW_EFFECT_ROTATE_SECOND : BATTLE_VIEW_EFFECT_ROTATE_NONE;
            break;
        case BATTLE_VIEW_EFFECT_ROTATE_SECOND:
            dir = rand < 40 ? BATTLE_VIEW_EFFECT_ROTATE_THIRD : BATTLE_VIEW_EFFECT_ROTATE_NONE;
            break;
        }
    }
    return dir;
}

static BOOL BattleClient_RecordPlaySelectRotation(BattleClient *client, s32 *seq) {
    return TRUE;
}

static BOOL BattleClient_AISelectRotation(BattleClient *client, s32 *seq) {
    client->rotationDirection = BattleClient_PickRotation(client->rotationDirection);
    client->returnData = &client->rotationDirection;
    client->returnDataSize = 1;
    return TRUE;
}

static void BattleClient_StartCommandLimitTimer(BattleClient *client) {
    if (client->commandLimitTime != 0) {
        BattleViewEffect_SetTimerVisible(BATTLE_VIEW_TIMER_COMMAND, 1, 1);
        client->commandLimitOver = FALSE;
    }
}

static BOOL CheckIfOverCommandLimit(BattleClient *client) {
    if (client->commandLimitTime != 0) {
        if (!client->commandLimitOver && BattleViewEffect_IsTimeUp(BATTLE_VIEW_TIMER_COMMAND)) {
            client->commandLimitOver = TRUE;
        }
        return client->commandLimitOver;
    }
    return FALSE;
}

static BOOL CheckActionSelectForceQuit(BattleClient *client, BattleClientCommandProc proc) {
    if (CheckIfOverCommandLimit(client)) {
        if (proc != NULL) {
            BattleClient_SetSelectActorProc(client, proc);
        }
        return TRUE;
    }
    return FALSE;
}

static void BattleClient_HideCommandLimitTimer(BattleClient *client) {
    if (client->commandLimitTime != 0) {
        BattleViewEffect_SetTimerVisible(BATTLE_VIEW_TIMER_COMMAND, 0, 0);
    }
}

static void BattleClient_SetActionPromptMessage(BattleClient *client, BattleMon *mon, BattleViewStringParam *param) {
    if (BattleSetup_GetBattleStyle(client->mainModule) != BTL_STYLE_ROTATION) {
        BattleView_StringParam_Setup(param, BATTLE_VIEW_STRING_STD, 0x45);
        BattleView_StringParam_AddArg(param, GetMonID(mon));
        BattleView_StringParam_SetWait(param, 0);
    } else {
        BattleView_StringParam_Setup(param, BATTLE_VIEW_STRING_STD, 0x46);
        BattleView_StringParam_AddArg(param, client->clientId);
        BattleView_StringParam_SetWait(param, 0);
    }
}

static void BattleClient_SetSelectActorProc(BattleClient *client, BattleClientCommandProc proc) {
    client->selectActorProc = proc;
    client->selectActorSequence = 0;
}

static BOOL BattleClient_RunSelectActorProc(BattleClient *client) {
    return client->selectActorProc(client, &client->selectActorSequence);
}

// The step the action selection is at
static s32 sSelectSequence;

static s32 BattleClient_GetSelectSequence(void) {
    return sSelectSequence;
}

static u32 Studio_GetTurnMessageId(BattleClient *client) {
    BattleSetup *setup = GetBattleSetupParam(client->mainModule);
    const BattleScriptedRules *rules = GetStudioRules(client->mainModule);
    u8 group = sGradeMessageGroups[setup->studioGrade];
    u32 messageId;

    switch (client->studio.score.lastChoiceResult) {
    case STUDIO_CHOICE_RESULT_GOOD:
    case STUDIO_CHOICE_RESULT_NEUTRAL:
    case STUDIO_CHOICE_RESULT_BAD:
        messageId = client->studio.score.lastChoiceResult + 5 + group * 15;
        client->studio.score.lastChoiceResult = STUDIO_CHOICE_RESULT_NONE;
        break;
    default:
        if (client->turnCount > rules->targetTurnCount) {
            messageId = group * 15 + 9;
        } else if (client->turnCount == 0) {
            messageId = group * 15 + (GFL_RandomLC(2) + 13);
        } else {
            messageId = group * 15 + GFL_RandomLC(6);
        }
        break;
    }
    return messageId;
}

static void Studio_SetLastChoiceResult(BattleClient *client, u32 value) {
    client->studio.score.lastChoiceResult = value;
}

static BOOL BattleClient_PlayerSelectActionNormal(BattleClient *client, s32 *seq) {
    sSelectSequence = *seq;
    switch (*seq) {
    case SELECT_ACTION_SEQUENCE_INIT:
        *seq = SELECT_ACTION_SEQUENCE_START_SELECT;
    case SELECT_ACTION_SEQUENCE_START_SELECT:
        BattleClient_SetSelectActorProc(client, BattleClient_ActionSelectInit);
        BattleClient_StartCommandLimitTimer(client);
        (*seq)++;
        break;
    case SELECT_ACTION_SEQUENCE_SELECT:
        CheckIfOverCommandLimit(client);
        if (BattleClient_RunSelectActorProc(client)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static BOOL BattleClient_PlayerSelectActionStudio(BattleClient *client, s32 *seq) {
    sSelectSequence = *seq;
    switch (*seq) {
    case SELECT_ACTION_SEQUENCE_INIT:
        client->studio.seq = 0;
        if (client->clientId != 0) {
            *seq = SELECT_ACTION_SEQUENCE_START_SELECT;
            return FALSE;
        }
        if (Studio_HasChoiceScene(GetStudioRules(client->mainModule), &client->studio, client->turnCount)) {
            (*seq)++;
        } else {
            *seq = SELECT_ACTION_SEQUENCE_POPUP;
            Studio_ClearSceneTriggers(&client->studio);
        }
        break;
    case SELECT_ACTION_SEQUENCE_SCENE:
        if (Studio_PlayScene(client)) {
            client->studio.seq = 0;
            *seq = SELECT_ACTION_SEQUENCE_POPUP;
        }
        break;
    case SELECT_ACTION_SEQUENCE_IDLE:
        break;
    case SELECT_ACTION_SEQUENCE_POPUP:
        BattleViewCore_ShowCellActorPopup(client->viewCore, client->turnCount);
        *seq = SELECT_ACTION_SEQUENCE_WAIT_POPUP;
        break;
    case SELECT_ACTION_SEQUENCE_WAIT_POPUP:
        if (!BattleViewCore_IsCellActorPopupShowing(client->viewCore)) {
            *seq = SELECT_ACTION_SEQUENCE_TURN_MESSAGE;
        }
        break;
    case SELECT_ACTION_SEQUENCE_TURN_MESSAGE:
        BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_MOVIE, Studio_GetTurnMessageId(client));
        BattleViewCore_StartMessage(client->viewCore, &client->stringParam);
        *seq = SELECT_ACTION_SEQUENCE_WAIT_TURN_MESSAGE;
        break;
    case SELECT_ACTION_SEQUENCE_WAIT_TURN_MESSAGE:
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            *seq = SELECT_ACTION_SEQUENCE_WAIT;
            client->studio.waitTimer = 30;
        }
        break;
    case SELECT_ACTION_SEQUENCE_WAIT:
        if (--client->studio.waitTimer == 0) {
            *seq = SELECT_ACTION_SEQUENCE_START_SELECT;
        }
        break;
    case SELECT_ACTION_SEQUENCE_START_SELECT: {
        const BattleScriptedRules *rules = GetStudioRules(client->mainModule);

        BattleViewCore_SetCellActorGauge(client->viewCore, rules->turnLimit, client->turnCount);
        client->turnCount++;
        BattleClient_SetSelectActorProc(client, BattleClient_ActionSelectInit);
        BattleClient_StartCommandLimitTimer(client);
        (*seq)++;
        break;
    }
    case SELECT_ACTION_SEQUENCE_SELECT:
        CheckIfOverCommandLimit(client);
        if (BattleClient_RunSelectActorProc(client)) {
            client->studio.usedMove = BattleClient_GetFirstActionMove(client);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static BOOL BattleClient_PlayerSelectAction(BattleClient *client, s32 *seq) {
    if (GetStudioMode(client->mainModule) == BTL_STUDIO_MODE_FILM) {
        return BattleClient_PlayerSelectActionStudio(client, seq);
    }
    return BattleClient_PlayerSelectActionNormal(client, seq);
}

static void Studio_SetSequence(BattleClientStudioWork *studio, u8 seq, u8 nextSequence) {
    studio->seq = seq;
    studio->nextSequence = nextSequence;
}

static BOOL Studio_PlayTurnMessages(BattleClient *client) {
    const BattleScriptedRules *rules = GetStudioRules(client->mainModule);
    s16 messageId;

    switch (client->studio.seq) {
    case STUDIO_TURN_SEQUENCE_INIT:
        if (rules->turnMessageIds1[client->turnCount - 1] == -1 &&
            rules->turnMessageIds2[client->turnCount - 1] == -1) {
            client->studio.seq = STUDIO_TURN_SEQUENCE_END;
        } else {
            BattleString_SetStudioWords();
            client->studio.seq++;
        }
        break;
    case STUDIO_TURN_SEQUENCE_START_EFFECT_1:
        BattleViewEffect_SetTrainer(
            GetClientTrainerClass(client->mainModule, GetPlayerOpponentClientID(client->mainModule, 1)), 9, 0, 0, 0);
        BattleViewMultiCellSprite_SetAnimation(BattleViewEffect_GetMultiCellSprite(), 9, 1);
        BattleViewEffect_Start(BATTLE_VIEW_EFFECT_POKESTAR_OPPONENT_ACTOR_IN);
        Studio_SetSequence(&client->studio, STUDIO_TURN_SEQUENCE_WAIT_EFFECT, STUDIO_TURN_SEQUENCE_START_EFFECT_2);
        break;
    case STUDIO_TURN_SEQUENCE_START_EFFECT_2:
        BattleViewEffect_Start(BATTLE_VIEW_EFFECT_POKESTAR_PLAYER_ACTOR_IN);
        Studio_SetSequence(&client->studio, STUDIO_TURN_SEQUENCE_WAIT_EFFECT, STUDIO_TURN_SEQUENCE_MESSAGE_1);
        break;
    case STUDIO_TURN_SEQUENCE_MESSAGE_1:
        messageId = rules->turnMessageIds1[client->turnCount - 1];
        if (messageId != -1) {
            BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_MOVIE_SCRIPT, messageId);
            BattleViewCore_StartMessage(client->viewCore, &client->stringParam);
            client->studio.seq++;
        } else {
            client->studio.seq = STUDIO_TURN_SEQUENCE_MESSAGE_2;
        }
        break;
    case STUDIO_TURN_SEQUENCE_WAIT_MESSAGE_1:
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            client->studio.seq++;
        }
        break;
    case STUDIO_TURN_SEQUENCE_MESSAGE_2:
        messageId = rules->turnMessageIds2[client->turnCount - 1];
        if (messageId != -1) {
            BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_MOVIE_SCRIPT, messageId);
            BattleViewCore_StartMessage(client->viewCore, &client->stringParam);
            client->studio.seq++;
        } else {
            client->studio.seq = STUDIO_TURN_SEQUENCE_END_EFFECT_1;
        }
        break;
    case STUDIO_TURN_SEQUENCE_WAIT_MESSAGE_2:
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            client->studio.seq++;
        }
        break;
    case STUDIO_TURN_SEQUENCE_END_EFFECT_1:
        BattleViewEffect_Start(BATTLE_VIEW_EFFECT_POKESTAR_OPPONENT_ACTOR_OUT);
        Studio_SetSequence(&client->studio, STUDIO_TURN_SEQUENCE_WAIT_EFFECT, STUDIO_TURN_SEQUENCE_END_EFFECT_2);
        break;
    case STUDIO_TURN_SEQUENCE_END_EFFECT_2:
        BattleViewEffect_Start(BATTLE_VIEW_EFFECT_POKESTAR_PLAYER_ACTOR_OUT);
        Studio_SetSequence(&client->studio, STUDIO_TURN_SEQUENCE_WAIT_EFFECT, STUDIO_TURN_SEQUENCE_END);
        break;
    case STUDIO_TURN_SEQUENCE_END:
        return TRUE;
    case STUDIO_TURN_SEQUENCE_WAIT_EFFECT:
        if (!BattleViewEffect_IsBusy()) {
            client->studio.seq = client->studio.nextSequence;
        }
        break;
    }
    return FALSE;
}

static s32 Studio_FindScene(const BattleScriptedRules *rules, BattleClientStudioWork *studio, s32 turn, s32 outcome) {
    s32 found = -1;
    s32 i;

    for (i = 0; i < 12; i++) {
        s16 requiredChoice = rules->scenes[i].requiredChoice;

        if (requiredChoice == -1 && rules->scenes[i].trigger == -1) {
            if (turn == rules->scenes[i].turn) {
                found = i;
            }
        } else if (turn == rules->scenes[i].turn && studio->recordedChoice == requiredChoice) {
            found = i;
        }
    }
    // The loss ending's scene follows the battle's outcome
    if (turn == STUDIO_TURN_LOSE) {
        for (i = 0; i < 12; i++) {
            if (outcome == rules->scenes[i].trigger) {
                found = i;
            }
        }
    }
    if (found < 0) {
        for (i = 0; i < 12; i++) {
            if (rules->scenes[i].trigger == 0 && studio->faintedSpecies == rules->scenes[i].triggerValue &&
                !((studio->usedEventMask >> i) & 1)) {
                found = i;
            }
        }
    }
    if (found < 0) {
        for (i = 0; i < 12; i++) {
            if (rules->scenes[i].trigger == 1 && studio->usedMove == rules->scenes[i].triggerValue &&
                !((studio->usedEventMask >> i) & 1)) {
                found = i;
            }
        }
    }
    return found;
}

static BOOL Studio_HasChoiceScene(const BattleScriptedRules *rules, BattleClientStudioWork *studio, s32 turn) {
    BOOL result = FALSE;
    s32 scene = Studio_FindScene(rules, studio, turn, 0);

    if (scene < 0) {
        return result;
    }
    if (rules->scenes[scene].choices[0].messageId != -1) {
        result = TRUE;
    }
    return result;
}

static void Studio_SetChoiceField(const BattleScriptedRules *rules, BattleClientStudioWork *studio) {
    s16 value = rules->scenes[studio->scene].choices[studio->choice].field;

    if (value != -1) {
        studio->newField = value;
    }
}

static BOOL Studio_IsStateReached(const BattleScriptedRules *rules, BattleClientStudioWork *studio) {
    s16 value = rules->scenes[studio->scene].events[studio->messageStep];

    if (value != -1 && value != studio->stagingState) {
        return FALSE;
    }
    return TRUE;
}

static u32 Studio_GetSavedChoice(BattleClient *client, BattleClientStudioWork *studio) {
    BattleSetup *setup = GetBattleSetup(client->mainModule);

    return setup->studioChoices[client->studio.scene];
}

static void Studio_SaveChoice(BattleClient *client, s32 scene, u32 value) {
    BattleSetup *setup = GetBattleSetup(client->mainModule);

    setup->studioChoices[scene] = value;
}

static u32 Studio_GetEnding(BattleClient *client) {
    BattleSetup *setup = GetBattleSetup(client->mainModule);

    return setup->studioEnding;
}

static void Studio_SetEnding(BattleClient *client, u32 value) {
    BattleSetup *setup = GetBattleSetup(client->mainModule);

    setup->studioEnding = value;
}

static void Studio_DecideEnding(BattleClient *client, const BattleScriptedRules *rules, s32 scene) {
    if (GetStudioMode(client->mainModule) == BTL_STUDIO_MODE_FILM) {
        if (rules->badEndingScene == scene) {
            Studio_SetEnding(client, STUDIO_ENDING_HIT);
        } else if (rules->scenes[scene].points >= 60) {
            Studio_SetEnding(client, STUDIO_ENDING_STRANGE);
        } else {
            Studio_SetEnding(client, STUDIO_ENDING_FLOP);
        }
    }
}

static void Studio_ScoreEndScene(BattleClient *client, const BattleScriptedRules *rules, s32 scene) {
    int type = rules->scenes[scene].turn;

    if (type == STUDIO_TURN_WINDOW || type == STUDIO_TURN_LOSE) {
        StudioScore_AddScenePoints(client, &client->studio.score, scene);
        if (GetStudioMode(client->mainModule) == BTL_STUDIO_MODE_PLAYBACK) {
            BattleSetup *setup;

            Studio_ReactToScenePoints(client->viewCore, &client->studio);
            setup = GetBattleSetup(client->mainModule);
            setup->audience = client->studio.audienceMask;
        }
    }
}

static void Studio_ClearSceneTriggers(BattleClientStudioWork *studio) {
    studio->usedMove = 0;
    studio->faintedSpecies = 0;
}

static void Studio_StartChoiceSelect(BattleClient *client, const BattleScriptedRules *rules,
                                     BattleClientStudioWork *studio) {
    s32 count = 0;
    s32 i;

    for (i = 0; i < 4; i++) {
        if (rules->scenes[studio->scene].choices[i].messageId != -1) {
            count++;
        }
    }
    BattleViewCore_SetupChoice(client->viewCore, count, &studio->choice);
    for (i = 0; i < count; i++) {
        studio->stringBufs[i] = GFL_StringBufCreate(0x28, client->heapId);
        BattleString_FormatMovieScriptMessage(studio->stringBufs[i], rules->scenes[studio->scene].choices[i].messageId);
        BattleViewCore_SetChoiceString(client->viewCore, i, studio->stringBufs[i]);
    }
    BattleClient_SetSelectActorProc(client, BattleClient_ActionSelectStudioChoice);
}

static void Studio_FreeChoiceStringBufs(BattleClientStudioWork *studio) {
    int i;

    for (i = 0; i < 4; i++) {
        if (studio->stringBufs[i] != NULL) {
            GFL_StringBufFree(studio->stringBufs[i]);
            studio->stringBufs[i] = NULL;
        }
    }
}

static BOOL Studio_PlayScene(BattleClient *client) {
    const BattleScriptedRules *rules = GetStudioRules(client->mainModule);
    BattleStudioWork *result = GetStudioWork(client->mainModule);
    PokestarCutin *cutin = GetPokestarCutin(client->mainModule);
    s16 messageId;

    switch (client->studio.seq) {
    case STUDIO_SCENE_SEQUENCE_INIT:
        client->studio.scene =
            Studio_FindScene(rules, &client->studio, client->turnCount, GetScriptedRulesOutcome(client->mainModule));
        Studio_ScoreEndScene(client, rules, client->studio.scene);
        Studio_DecideEnding(client, rules, client->studio.scene);
        BattleString_SetStudioWords();
        if (client->studio.scene >= 0) {
            if (GetStudioMode(client->mainModule) == BTL_STUDIO_MODE_PLAYBACK) {
                u32 value = Studio_GetEnding(client);

                if (PokestarCutin_HasCutin(rules, client->studio.scene, value, ReturnZero(client->mainModule, 11))) {
                    client->studio.seq = STUDIO_SCENE_SEQUENCE_CUTIN_START_EFFECT_1;
                    client->studio.newField = -1;
                    break;
                }
            }
            client->studio.messageStep = 0;
            client->studio.unk05 = 0;
            client->studio.newField = -1;
            client->studio.seq++;
        } else {
            client->studio.seq = STUDIO_SCENE_SEQUENCE_END;
        }
        break;
    case STUDIO_SCENE_SEQUENCE_CHECK_STATE:
        if (!Studio_IsStateReached(rules, &client->studio)) {
            client->studio.seq = STUDIO_SCENE_SEQUENCE_STAGING;
        } else {
            if ((rules->scenes[client->studio.scene].messages[0][client->studio.messageStep] == -1 &&
                 rules->scenes[client->studio.scene].messages[1][client->studio.messageStep] == -1) ||
                client->studio.messageStep == NELEMS(rules->scenes[client->studio.scene].messages[0])) {
                client->studio.seq = STUDIO_SCENE_SEQUENCE_CHOICE;
            } else {
                client->studio.seq = STUDIO_SCENE_SEQUENCE_MESSAGE_1;
            }
        }
        break;
    case STUDIO_SCENE_SEQUENCE_STAGING:
        if (Studio_UpdateStaging(rules, client)) {
            client->studio.seq = STUDIO_SCENE_SEQUENCE_CHECK_STATE;
        }
        break;
    case STUDIO_SCENE_SEQUENCE_MESSAGE_1:
        messageId = rules->scenes[client->studio.scene].messages[0][client->studio.messageStep];
        if (messageId != -1) {
            BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_MOVIE_SCRIPT, messageId);
            BattleViewCore_StartMessage(client->viewCore, &client->stringParam);
            Studio_SetSequence(&client->studio, STUDIO_SCENE_SEQUENCE_WAIT_MESSAGE, STUDIO_SCENE_SEQUENCE_MESSAGE_2);
        } else {
            client->studio.seq = STUDIO_SCENE_SEQUENCE_MESSAGE_2;
        }
        break;
    case STUDIO_SCENE_SEQUENCE_MESSAGE_2:
        messageId = rules->scenes[client->studio.scene].messages[1][client->studio.messageStep];
        if (messageId != -1) {
            BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_MOVIE_SCRIPT, messageId);
            BattleViewCore_StartMessage(client->viewCore, &client->stringParam);
            Studio_SetSequence(&client->studio, STUDIO_SCENE_SEQUENCE_WAIT_MESSAGE, STUDIO_SCENE_SEQUENCE_CHECK_STATE);
        } else {
            client->studio.seq = STUDIO_SCENE_SEQUENCE_CHECK_STATE;
        }
        client->studio.messageStep++;
        break;
    case STUDIO_SCENE_SEQUENCE_END_EFFECT_1:
        BattleViewEffect_Start(BATTLE_VIEW_EFFECT_POKESTAR_OPPONENT_ACTOR_OUT);
        Studio_SetSequence(&client->studio, STUDIO_SCENE_SEQUENCE_WAIT_EFFECT, STUDIO_SCENE_SEQUENCE_END_EFFECT_2);
        break;
    case STUDIO_SCENE_SEQUENCE_END_EFFECT_2:
        BattleViewEffect_Start(BATTLE_VIEW_EFFECT_POKESTAR_PLAYER_ACTOR_OUT);
        Studio_SetSequence(&client->studio, STUDIO_SCENE_SEQUENCE_WAIT_EFFECT, STUDIO_SCENE_SEQUENCE_END);
        client->studio.stagingState = 0;
        break;
    case STUDIO_SCENE_SEQUENCE_CHOICE:
        if (rules->scenes[client->studio.scene].choices[0].messageId != -1) {
            if (GetStudioMode(client->mainModule) == BTL_STUDIO_MODE_FILM) {
                client->studio.seq = STUDIO_SCENE_SEQUENCE_SELECT_CHOICE;
                Studio_StartChoiceSelect(client, rules, &client->studio);
            } else {
                client->studio.seq = STUDIO_SCENE_SEQUENCE_SAVED_CHOICE;
            }
        } else {
            client->studio.seq = STUDIO_SCENE_SEQUENCE_CHECK_TURN;
        }
        break;
    case STUDIO_SCENE_SEQUENCE_SELECT_CHOICE:
        if (BattleClient_RunSelectActorProc(client)) {
            Studio_FreeChoiceStringBufs(&client->studio);
            Studio_SaveChoice(client, client->studio.scene, client->studio.choice);
            Studio_RecordChoice(rules, &client->studio, client->studio.scene, client->studio.choice);
            result->aiMoveIndex = rules->scenes[client->studio.scene].choices[client->studio.choice].aiMoveIndex;
            StudioScore_AddChoicePoints(client, &client->studio.score, client->studio.scene, client->studio.choice);
            Studio_SetChoiceField(rules, &client->studio);
            client->studio.seq = STUDIO_SCENE_SEQUENCE_CHOICE_MESSAGE_1;
        }
        break;
    case STUDIO_SCENE_SEQUENCE_SAVED_CHOICE:
        client->studio.choice = Studio_GetSavedChoice(client, &client->studio);
        Studio_RecordChoice(rules, &client->studio, client->studio.scene, client->studio.choice);
        result->aiMoveIndex = rules->scenes[client->studio.scene].choices[client->studio.choice].aiMoveIndex;
        StudioScore_AddChoicePoints(client, &client->studio.score, client->studio.scene, client->studio.choice);
        Studio_SetChoiceField(rules, &client->studio);
        client->studio.seq = STUDIO_SCENE_SEQUENCE_CHOICE_MESSAGE_1;
        break;
    case STUDIO_SCENE_SEQUENCE_CHOICE_MESSAGE_1:
        BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_MOVIE_SCRIPT,
                                     rules->scenes[client->studio.scene].choices[client->studio.choice].messageId);
        BattleViewCore_StartMessage(client->viewCore, &client->stringParam);
        Studio_SetSequence(&client->studio, STUDIO_SCENE_SEQUENCE_WAIT_MESSAGE, STUDIO_SCENE_SEQUENCE_CHOICE_MESSAGE_2);
        break;
    case STUDIO_SCENE_SEQUENCE_CHOICE_MESSAGE_2:
        BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_MOVIE_SCRIPT,
                                     rules->scenes[client->studio.scene].choices[client->studio.choice].messageId2);
        BattleViewCore_StartMessage(client->viewCore, &client->stringParam);
        Studio_SetSequence(&client->studio, STUDIO_SCENE_SEQUENCE_WAIT_MESSAGE, STUDIO_SCENE_SEQUENCE_CHECK_TURN);
        break;
    case STUDIO_SCENE_SEQUENCE_CHECK_TURN:
        if (client->turnCount >= STUDIO_TURN_WINDOW) {
            client->studio.seq = STUDIO_SCENE_SEQUENCE_END;
            client->studio.stagingState = 0;
        } else {
            client->studio.seq = STUDIO_SCENE_SEQUENCE_END_EFFECT_1;
        }
        break;
    case STUDIO_SCENE_SEQUENCE_END:
        if (client->studio.scene >= 0) {
            client->studio.usedEventMask |= 1 << client->studio.scene;
        }
        Studio_ClearSceneTriggers(&client->studio);
        return TRUE;
    case STUDIO_SCENE_SEQUENCE_WAIT_EFFECT:
        if (!BattleViewEffect_IsBusy()) {
            client->studio.seq = client->studio.nextSequence;
        }
        break;
    case STUDIO_SCENE_SEQUENCE_WAIT_MESSAGE:
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            client->studio.seq = client->studio.nextSequence;
        }
        break;
    case STUDIO_SCENE_SEQUENCE_CUTIN_START_EFFECT_1:
        BattleViewEffect_Start(BATTLE_VIEW_EFFECT_POKESTAR_CUTIN_HIDE_OPPONENT);
        Studio_SetSequence(&client->studio, STUDIO_SCENE_SEQUENCE_WAIT_EFFECT,
                           STUDIO_SCENE_SEQUENCE_CUTIN_START_EFFECT_2);
        break;
    case STUDIO_SCENE_SEQUENCE_CUTIN_START_EFFECT_2:
        BattleViewEffect_Start(BATTLE_VIEW_EFFECT_POKESTAR_CUTIN_HIDE_PLAYER);
        Studio_SetSequence(&client->studio, STUDIO_SCENE_SEQUENCE_WAIT_EFFECT, STUDIO_SCENE_SEQUENCE_CUTIN_START);
        break;
    case STUDIO_SCENE_SEQUENCE_CUTIN_START: {
        PlayerInfo *info = GetPlayerInfo(client->mainModule);

        PokestarCutin_SetViewCore(cutin, client->viewCore);
        PokestarCutin_Start(cutin, rules, client->studio.scene, Studio_GetSavedChoice(client, &client->studio),
                            getTrainerGender(info));
        client->studio.choice = Studio_GetSavedChoice(client, &client->studio);
        Studio_RecordChoice(rules, &client->studio, client->studio.scene, client->studio.choice);
        Studio_SetChoiceField(rules, &client->studio);
        client->studio.seq++;
        break;
    }
    case STUDIO_SCENE_SEQUENCE_CUTIN_MAIN:
        PokestarCutin_Main(cutin);
        if (PokestarCutin_IsDone(cutin)) {
            StudioScore_AddChoicePoints(client, &client->studio.score, client->studio.scene, client->studio.choice);
            client->studio.seq = STUDIO_SCENE_SEQUENCE_CUTIN_END_EFFECT_1;
        }
        break;
    case STUDIO_SCENE_SEQUENCE_CUTIN_END_EFFECT_1:
        BattleViewEffect_Start(BATTLE_VIEW_EFFECT_POKESTAR_CUTIN_SHOW_OPPONENT);
        Studio_SetSequence(&client->studio, STUDIO_SCENE_SEQUENCE_WAIT_EFFECT,
                           STUDIO_SCENE_SEQUENCE_CUTIN_END_EFFECT_2);
        break;
    case STUDIO_SCENE_SEQUENCE_CUTIN_END_EFFECT_2:
        BattleViewEffect_Start(BATTLE_VIEW_EFFECT_POKESTAR_CUTIN_SHOW_PLAYER);
        Studio_SetSequence(&client->studio, STUDIO_SCENE_SEQUENCE_WAIT_EFFECT, STUDIO_SCENE_SEQUENCE_END);
        break;
    }
    return FALSE;
}

static void Studio_RecordChoice(const BattleScriptedRules *rules, BattleClientStudioWork *studio, s32 scene,
                                u32 value) {
    const BattleStudioScene *s = &rules->scenes[scene];
    if (s->turn != -1 || s->requiredChoice != -1 || (u16)s->trigger > 1) {
        studio->recordedChoice = value + 1;
    }
}

// The state a scene waits for, from its events: two bits, 0x10 or 0x20 in the high nibble and 0x01 or 0x02 in the
// low one, which Studio_UpdateStaging combines. The transition table and this switch share the values, but the code
// says nothing about what each bit shows, so they stay numbers until the movies' data names them
static s32 Studio_GetNextState(BattleClientStudioWork *studio, s32 event) {
    s32 i;
    s32 next = 0;
    s32 index = next - 1;

    for (i = 0; i < 7; i++) {
        if (studio->stagingState == sStudioTransitions[i].state) {
            index = i;
        }
    }
    if (index >= 0) {
        switch (event) {
        case 0x11:
            next = sStudioTransitions[index].next[0];
            break;
        case 0x00:
            next = sStudioTransitions[index].next[1];
            break;
        case 0x22:
            next = sStudioTransitions[index].next[2];
            break;
        case 0x12:
            next = sStudioTransitions[index].next[3];
            break;
        case 0x21:
            next = sStudioTransitions[index].next[4];
            break;
        case 0x10:
            next = sStudioTransitions[index].next[3];
            break;
        case 0x01:
            next = sStudioTransitions[index].next[4];
            break;
        case 0x02:
            next = sStudioTransitions[index].next[2];
            break;
        case 0x20:
            next = sStudioTransitions[index].next[2];
            break;
        }
    }
    return next;
}

static void Studio_SetStagingWait(BattleClientStudioWork *studio, u8 nextSequence) {
    studio->stagingSequence = 9;
    studio->stagingNextSequence = nextSequence;
}

// The staging's steps, the transition table's next values: each starts a staging effect (an effect ID that no
// constant names) and sets its bit of the state, 0 checks the state, 9 waits for the effect and 10 ends
static BOOL Studio_UpdateStaging(const BattleScriptedRules *rules, BattleClient *client) {
    switch (client->studio.stagingSequence) {
    case 0:
        if (Studio_IsStateReached(rules, &client->studio)) {
            client->studio.stagingSequence = 10;
        } else {
            client->studio.stagingSequence = Studio_GetNextState(
                &client->studio, rules->scenes[client->studio.scene].events[client->studio.messageStep]);
        }
        break;
    case 1:
        BattleViewEffect_SetTrainer(
            GetClientTrainerClass(client->mainModule, GetPlayerOpponentClientID(client->mainModule, 1)), 9, 0, 0, 0);
        BattleViewMultiCellSprite_SetAnimation(BattleViewEffect_GetMultiCellSprite(), 9, 1);
        BattleViewEffect_Start(BATTLE_VIEW_EFFECT_POKESTAR_OPPONENT_ACTOR_IN);
        Studio_SetStagingWait(&client->studio, 0);
        client->studio.stagingState = (client->studio.stagingState & 0xf) | 0x10;
        break;
    case 2:
        BattleViewEffect_Start(BATTLE_VIEW_EFFECT_POKESTAR_PLAYER_ACTOR_IN);
        Studio_SetStagingWait(&client->studio, 0);
        client->studio.stagingState = (client->studio.stagingState & 0xf0) | 0x01;
        break;
    case 3:
        BattleViewEffect_Start(BATTLE_VIEW_EFFECT_POKESTAR_OPPONENT_ACTOR_OUT);
        Studio_SetStagingWait(&client->studio, 0);
        client->studio.stagingState = client->studio.stagingState & 0xf;
        break;
    case 4:
        BattleViewEffect_Start(BATTLE_VIEW_EFFECT_POKESTAR_PLAYER_ACTOR_OUT);
        Studio_SetStagingWait(&client->studio, 0);
        client->studio.stagingState = client->studio.stagingState & 0xf0;
        break;
    case 5:
        BattleViewEffect_Start(BATTLE_VIEW_EFFECT_POKESTAR_OPPONENT_ACTOR_EXIT);
        Studio_SetStagingWait(&client->studio, 0);
        client->studio.stagingState = (client->studio.stagingState & 0xf) | 0x20;
        break;
    case 6:
        BattleViewEffect_Start(BATTLE_VIEW_EFFECT_POKESTAR_PLAYER_ACTOR_EXIT);
        Studio_SetStagingWait(&client->studio, 0);
        client->studio.stagingState = (client->studio.stagingState & 0xf0) | 0x02;
        break;
    case 7:
        BattleViewEffect_SetTrainer(
            GetClientTrainerClass(client->mainModule, GetPlayerOpponentClientID(client->mainModule, 1)), 9, 0, 0, 0);
        BattleViewMultiCellSprite_SetAnimation(BattleViewEffect_GetMultiCellSprite(), 9, 1);
        BattleViewEffect_Start(BATTLE_VIEW_EFFECT_POKESTAR_OPPONENT_ACTOR_IN);
        BattleViewEffect_Start(BATTLE_VIEW_EFFECT_POKESTAR_OPPONENT_ACTOR_FADE_IN);
        Studio_SetStagingWait(&client->studio, 0);
        client->studio.stagingState = (client->studio.stagingState & 0xf) | 0x10;
        break;
    case 8:
        BattleViewEffect_Start(BATTLE_VIEW_EFFECT_POKESTAR_PLAYER_ACTOR_FADE_IN);
        Studio_SetStagingWait(&client->studio, 0);
        client->studio.stagingState = (client->studio.stagingState & 0xf0) | 0x01;
        break;
    case 9:
        if (!BattleViewEffect_IsBusy()) {
            client->studio.stagingSequence = client->studio.stagingNextSequence;
        }
        break;
    case 10:
        client->studio.stagingSequence = 0;
        client->studio.stagingNextSequence = 0;
        return TRUE;
    }
    return FALSE;
}

static s16 StudioRules_GetTurnEvent(const BattleScriptedRules *rules, u8 turn) {
    int i;

    for (i = 0; i < 3; i++) {
        if (turn == rules->turnEvents[i].turn) {
            return rules->turnEvents[i].value;
        }
    }
    return -1;
}

// The steps of Studio_ChangeField: pick the field to change to, fade out, load it, fade back in and end
enum {
    FIELD_SEQUENCE_INIT,
    FIELD_SEQUENCE_FADE_OUT,
    FIELD_SEQUENCE_RELOAD,
    FIELD_SEQUENCE_FADE_IN,
    FIELD_SEQUENCE_END,
};

static BOOL Studio_ChangeField(BattleClient *client) {
    const BattleScriptedRules *rules = GetStudioRules(client->mainModule);

    switch (client->studio.seq) {
    case FIELD_SEQUENCE_INIT:
        if (GetStudioMode(client->mainModule) != BTL_STUDIO_MODE_PLAYBACK) {
            return TRUE;
        }
        if (client->studio.newField < 0) {
            s16 value = StudioRules_GetTurnEvent(rules, client->turnCount);
            if (value >= 0) {
                client->studio.newField = value;
            }
        }
        if (client->studio.newField > 0) {
            BattleViewEffect_StartPaletteFade(BATTLE_VIEW_EFFECT_FADE_FIELD, 0, 0x10, 0, 0);
            client->studio.seq++;
        } else {
            return TRUE;
        }
        break;
    case FIELD_SEQUENCE_FADE_OUT:
        if (!BattleViewEffect_IsPaletteFading(BATTLE_VIEW_EFFECT_FADE_FIELD)) {
            BattleViewEffect_SetVanish(BATTLE_VIEW_EFFECT_VANISH_FIELD, TRUE);
            client->studio.seq++;
        }
        break;
    case FIELD_SEQUENCE_RELOAD:
        BattleViewEffect_ReloadField(client->studio.newField);
        BattleViewEffect_StartPaletteFade(BATTLE_VIEW_EFFECT_FADE_FIELD, 0x10, 0, 0, 0);
        client->studio.seq++;
        break;
    case FIELD_SEQUENCE_FADE_IN:
        BattleViewEffect_SetVanish(BATTLE_VIEW_EFFECT_VANISH_FIELD, FALSE);
        if (!BattleViewEffect_IsPaletteFading(BATTLE_VIEW_EFFECT_FADE_FIELD)) {
            client->studio.seq++;
        }
        break;
    case FIELD_SEQUENCE_END:
        client->studio.newField = -1;
        return TRUE;
    }
    return FALSE;
}

static u32 Studio_GetResultMessageId(BattleClient *client, const BattleScriptedRules *rules, BattleSetup *setup) {
    u32 messageId;
    s32 scene =
        Studio_FindScene(rules, &client->studio, client->turnCount, GetScriptedRulesOutcome(client->mainModule));
    s16 value = rules->scenes[scene].points;
    u8 rank = sGradeMessageGroups[setup->studioGrade];

    if (value > 60) {
        messageId = rank * 15 + 12;
    } else if (value >= 0) {
        messageId = rank * 15 + 10;
    } else if (value < 0) {
        messageId = rank * 15 + 11;
    }
    return messageId;
}

static BOOL Studio_ShowResult(BattleClient *client) {
    BattleSetup *setup;
    const BattleScriptedRules *rules;

    switch (client->studio.seq) {
    case STUDIO_RESULT_SEQUENCE_INIT:
        setup = GetBattleSetupParam(client->mainModule);
        rules = GetStudioRules(client->mainModule);
        if (GetBattleResultForClient(client) == BATTLE_RESULT_VICTORY) {
            client->turnCount = STUDIO_TURN_WINDOW;
        } else {
            client->turnCount = STUDIO_TURN_LOSE;
        }
        client->studio.messageId1 = Studio_GetResultMessageId(client, rules, setup);
        client->studio.seq = STUDIO_RESULT_SEQUENCE_RESULT_EFFECT;
        break;
    case STUDIO_RESULT_SEQUENCE_RESULT_EFFECT:
        BattleViewEffect_Start(BATTLE_VIEW_EFFECT_POKESTAR_RESULT);
        Studio_SetSequence(&client->studio, STUDIO_RESULT_SEQUENCE_WAIT_EFFECT, STUDIO_RESULT_SEQUENCE_START_EFFECT_1);
        break;
    case STUDIO_RESULT_SEQUENCE_START_EFFECT_1:
        BattleViewEffect_SetTrainer(
            GetClientTrainerClass(client->mainModule, GetPlayerOpponentClientID(client->mainModule, 1)), 9, 0, 0, 0);
        BattleViewMultiCellSprite_SetAnimation(BattleViewEffect_GetMultiCellSprite(), 9, 1);
        BattleViewEffect_Start(BATTLE_VIEW_EFFECT_POKESTAR_OPPONENT_ACTOR_IN);
        Studio_SetSequence(&client->studio, STUDIO_RESULT_SEQUENCE_WAIT_EFFECT, STUDIO_RESULT_SEQUENCE_START_EFFECT_2);
        break;
    case STUDIO_RESULT_SEQUENCE_START_EFFECT_2:
        BattleViewEffect_Start(BATTLE_VIEW_EFFECT_POKESTAR_PLAYER_ACTOR_IN);
        Studio_SetSequence(&client->studio, STUDIO_RESULT_SEQUENCE_WAIT_EFFECT, STUDIO_RESULT_SEQUENCE_MESSAGE_1);
        break;
    case STUDIO_RESULT_SEQUENCE_MESSAGE_1:
        if (client->studio.messageId1 >= 0) {
            BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_MOVIE, client->studio.messageId1);
            BattleViewCore_StartMessage(client->viewCore, &client->stringParam);
            Studio_SetSequence(&client->studio, STUDIO_RESULT_SEQUENCE_WAIT_MESSAGE, STUDIO_RESULT_SEQUENCE_END);
        } else {
            client->studio.seq = STUDIO_RESULT_SEQUENCE_MESSAGE_2;
        }
        break;
    case STUDIO_RESULT_SEQUENCE_MESSAGE_2:
        if (client->studio.messageId2 >= 0) {
            BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_MOVIE_SCRIPT,
                                         client->studio.messageId2);
            BattleViewCore_StartMessage(client->viewCore, &client->stringParam);
            Studio_SetSequence(&client->studio, STUDIO_RESULT_SEQUENCE_WAIT_MESSAGE, STUDIO_RESULT_SEQUENCE_END);
        } else {
            client->studio.seq = STUDIO_RESULT_SEQUENCE_END;
        }
        break;
    case STUDIO_RESULT_SEQUENCE_WAIT_MESSAGE:
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            client->studio.seq = client->studio.nextSequence;
        }
        break;
    case STUDIO_RESULT_SEQUENCE_WAIT_EFFECT:
        if (!BattleViewEffect_IsBusy()) {
            client->studio.seq = client->studio.nextSequence;
        }
        break;
    case STUDIO_RESULT_SEQUENCE_END:
        return TRUE;
    }
    return FALSE;
}

static BOOL RecordPlaySelectActionCore(BattleClient *client, s32 *seq, BOOL playStudioScene) {
    switch (*seq) {
    case RECORD_SELECT_SEQUENCE_READ: {
        u8 count;
        u8 chapter;
        BattleAction *action;

        if (client->recordCanceled) {
            SetNullReturnAction(client);
            return TRUE;
        }
        action = BattleRecordReader_ReadActions(client->recordReader, client->clientId, &count, &chapter);
        if (chapter) {
            RecordPlayer_ReachChapter(&client->recordPlayer);
        }
        client->returnData = action;
        client->returnDataSize = count * 4;
        if (action->bits.action == BATTLE_ACTION_RECORD_TIMEOUT) {
            RecordPlayer_SetDataEnd(&client->recordPlayer);
            if (client->viewCore != NULL) {
                BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_STD, 0xb7);
                BattleViewCore_StartMessage(client->viewCore, &client->stringParam);
                *seq = RECORD_SELECT_SEQUENCE_WAIT_TIME_UP_MESSAGE;
            } else {
                SetNullReturnAction(client);
                client->recordTimeUp = TRUE;
                return TRUE;
            }
        } else if (action->bits.action == BATTLE_ACTION_RECORD_ERROR) {
            client->recordCanceled = TRUE;
            RecordPlayer_SetDataEnd(&client->recordPlayer);
            if (client->viewCore != NULL) {
                BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_STD, 0xb8);
                BattleViewCore_StartMessage(client->viewCore, &client->stringParam);
                *seq = RECORD_SELECT_SEQUENCE_WAIT_CANCEL_MESSAGE;
            } else {
                SetNullReturnAction(client);
                return TRUE;
            }
        } else {
            if (action->bits.action == BATTLE_ACTION_FIGHT && action->bits.target >= 6) {
                client->actions[0].bits.move = action->bits.move;
            }
            *seq = RECORD_SELECT_SEQUENCE_STUDIO;
        }
        break;
    }
    case RECORD_SELECT_SEQUENCE_WAIT_TIME_UP_MESSAGE:
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            SetNullReturnAction(client);
            client->recordTimeUp = TRUE;
            return TRUE;
        }
        break;
    case RECORD_SELECT_SEQUENCE_WAIT_CANCEL_MESSAGE:
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            SetNullReturnAction(client);
            return TRUE;
        }
        break;
    case RECORD_SELECT_SEQUENCE_STUDIO:
        if (GetStudioMode(client->mainModule) == BTL_STUDIO_MODE_NONE) {
            client->studio.seq = 0;
            return TRUE;
        }
        if (client->clientId != 0) {
            client->studio.seq = 0;
            return TRUE;
        }
        if (client->viewCore != NULL && playStudioScene) {
            client->studio.seq = 0;
            *seq = RECORD_SELECT_SEQUENCE_STUDIO_SCENE;
        } else {
            return TRUE;
        }
        break;
    case RECORD_SELECT_SEQUENCE_STUDIO_SCENE:
        if (Studio_PlayScene(client)) {
            client->studio.seq = 0;
            *seq = RECORD_SELECT_SEQUENCE_STUDIO_FIELD;
        }
        break;
    case RECORD_SELECT_SEQUENCE_STUDIO_FIELD:
        if (Studio_ChangeField(client)) {
            client->studio.seq = 0;
            client->turnCount++;
            *seq = RECORD_SELECT_SEQUENCE_STUDIO_TURN_MSGS;
        }
        break;
    case RECORD_SELECT_SEQUENCE_STUDIO_TURN_MSGS:
        if (Studio_PlayTurnMessages(client)) {
            client->studio.usedMove = BattleClient_GetFirstActionMove(client);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static BOOL RecordPlaySelectAction(BattleClient *client, s32 *seq) {
    return RecordPlaySelectActionCore(client, seq, TRUE);
}

static void SetNullReturnAction(BattleClient *client) {
    client->procAction = &client->actions[0];
    BattleAction_SetNull(client->procAction);
    client->returnData = client->procAction;
    client->returnDataSize = 4;
}

static BOOL BattleClient_ActionSelectInit(BattleClient *client, s32 *seq) {
    u32 i;

    client->procActionIdx = 0;
    client->previousActionIdx = -1;
    client->firstActionIdx = 0;
    client->escapeSelected = FALSE;
    BattleClient_SetupPokemonSelect(client, BATTLE_PARTY_LIST_MODE_SELECT, client->numberCoverPosition,
                                    &client->pokemonListCommand, &client->pokemonSelect);
    shooterWork_Init(client);
    selectItemWork_Init(client);
    for (i = 0; i < 3; i++) {
        BattleAction_SetNull(&client->actions[i]);
    }
    for (i = 0; i < client->numberCoverPosition; i++) {
        if (!AutoSelectAction(client, PokemonCon_GetClientPartyMon(client->pokemonCon, client->clientId, i), NULL)) {
            client->firstActionIdx = i;
            break;
        }
    }
    BattleClient_SetSelectActorProc(client, BattleClient_ActionSelectRoot);
    return FALSE;
}

static void BattleClient_ShowSelectMessage(BattleClient *client, const BattleViewStringParam *param) {
    BattleViewCore_StartMessage(client->viewCore, param);
    client->forceActionMessage = TRUE;
}

// The steps of BattleClient_ActionForceQuit: notify the view that the command menu is gone, pick every remaining
// action and return them
enum {
    FORCE_QUIT_SEQUENCE_NOTIFY,
    FORCE_QUIT_SEQUENCE_WAIT_INPUT,
    FORCE_QUIT_SEQUENCE_RETURN,
};

static BOOL BattleClient_ActionForceQuit(BattleClient *client, s32 *seq) {
    switch (*seq) {
    case FORCE_QUIT_SEQUENCE_NOTIFY:
        BattleClientCommand_ForceQuitInputNotify(client->viewCore);
        (*seq)++;
        break;
    case FORCE_QUIT_SEQUENCE_WAIT_INPUT:
        if (BattleClientCommand_ForceQuitInputWait(client->viewCore)) {
            for (; client->procActionIdx < client->numberCoverPosition; client->procActionIdx++) {
                client->procMon =
                    PokemonCon_GetClientPartyMon(client->pokemonCon, client->clientId, client->procActionIdx);
                client->procAction = &client->actions[client->procActionIdx];
                BattleAction_SetNull(client->procAction);
                if (!AutoSelectAction(client, client->procMon, client->procAction)) {
                    u8 flags[4];
                    u8 moveIdx = StoreSelectableMoveFlag(client, client->procMon, flags);
                    if (moveIdx < 4) {
                        u16 move = MoveGetID(client->procMon, moveIdx);
                        u8 target = DecideMoveTargetAutoForClient(client->mainModule, client->pokemonCon,
                                                                  client->procMon, move, &client->targetRand);
                        BattleAction_SetFightParam(client->procAction, move, target);
                    } else {
                        SetStruggleAction(client->procAction, client, client->procMon);
                    }
                }
            }
            (*seq)++;
        }
        break;
    case FORCE_QUIT_SEQUENCE_RETURN:
        client->returnData = &client->actions[0];
        client->returnDataSize = client->numberCoverPosition * 4;
        BattleClient_SetSelectActorProc(client, BattleClient_ActionSelectFinish);
        break;
    }
    return FALSE;
}

static BOOL BattleClient_ActionSelectRoot(BattleClient *client, s32 *seq) {
    switch (*seq) {
    case ROOT_SEQUENCE_INIT:
        client->procMon = PokemonCon_GetClientPartyMon(client->pokemonCon, client->clientId, client->procActionIdx);
        client->procAction = &client->actions[client->procActionIdx];
        client->extraActionCount = 0;
        BattleAction_SetNull(client->procAction);
        if (AutoSelectAction(client, client->procMon, client->procAction)) {
            BattleClient_SetSelectActorProc(client, BattleClient_ActionSelectAutoRest);
        } else if (CheckTrainerHintMessage(client, &client->hintMessageId) == TRUE) {
            BattleClient_SetSelectActorProc(client, BattleClient_ActionTrainerHint);
        } else {
            (*seq)++;
        }
        break;
    case ROOT_SEQUENCE_PROMPT:
        if (client->previousActionIdx != client->procActionIdx || client->forceActionMessage) {
            BattleClient_SetActionPromptMessage(client, client->procMon, &client->stringParam);
            BattleViewCore_PrintMessage(client->viewCore, &client->stringParam);
            client->forceActionMessage = FALSE;
            client->previousActionIdx = client->procActionIdx;
            (*seq)++;
        } else {
            *seq += 2;
        }
        break;
    case ROOT_SEQUENCE_WAIT_PROMPT:
        if (!BattleViewCore_WaitMessage(client->viewCore)) {
            return FALSE;
        }
        (*seq)++;
        // fallthrough
    case ROOT_SEQUENCE_START_SELECT:
        BattleViewCore_StartCommandSelect(client->viewCore, client->procMon,
                                          client->procActionIdx > client->firstActionIdx, client->procAction);
        (*seq)++;
        break;
    case ROOT_SEQUENCE_SELECT:
        if (CheckActionSelectForceQuit(client, BattleClient_ActionForceQuit)) {
            BattleViewCore_StopCommandSelect(client->viewCore);
            return FALSE;
        }
        switch (BattleViewCore_WaitCommandSelect(client->viewCore)) {
        case BATTLE_VIEW_COMMAND_POKEMON:
            if (CheckCondition(client->procMon, CONDITION_SKY_DROP)) {
                BattleViewCore_ResetScreen(client->viewCore);
                *seq = ROOT_SEQUENCE_BLOCKED_RESET_SCREEN;
            } else {
                shooterWork_SetCost(client, client->procActionIdx, 0);
                BattleClient_SetSelectActorProc(client, BattleClient_ActionSwitchPokemon);
            }
            break;
        case BATTLE_VIEW_COMMAND_FIGHT:
            shooterWork_SetCost(client, client->procActionIdx, 0);
            BattleClient_SetSelectActorProc(client, BattleClient_ActionSelectFight);
            break;
        case BATTLE_VIEW_COMMAND_BAG:
            if (CheckCondition(client->procMon, CONDITION_SKY_DROP)) {
                *seq = ROOT_SEQUENCE_BLOCKED_RESET_SCREEN;
            } else if (client->bagMode == BATTLE_BAG_MODE_SHOOTER && !IsShooterEnabled(client->mainModule)) {
                BattleViewCore_ResetScreen(client->viewCore);
                *seq = ROOT_SEQUENCE_WAIT_SCREEN;
            } else if (GetStudioMode(client->mainModule) == BTL_STUDIO_MODE_FILM) {
                BattleClient_SetSelectActorProc(client, BattleClient_ActionViewScript);
            } else {
                BattleClient_SetSelectActorProc(client, BattleClient_ActionSelectItem);
            }
            break;
        case BATTLE_VIEW_COMMAND_RUN:
            if (client->procActionIdx == client->firstActionIdx) {
                if (CheckCondition(client->procMon, CONDITION_SKY_DROP) &&
                    GetRunMode(client->mainModule) != BATTLE_RUN_MODE_FORFEIT) {
                    *seq = ROOT_SEQUENCE_BLOCKED_RESET_SCREEN;
                } else {
                    shooterWork_SetCost(client, client->procActionIdx, 0);
                    BattleClient_SetSelectActorProc(client, BattleClient_ActionSelectEscape);
                }
            } else {
                while (client->procActionIdx != 0) {
                    client->procActionIdx--;
                    if (!AutoSelectAction(
                            client,
                            PokemonCon_GetClientPartyMon(client->pokemonCon, client->clientId, client->procActionIdx),
                            NULL)) {
                        client->shooterEnergy += shooterWork_GetCost(client, client->procActionIdx);
                        if (BattleAction_GetAction(&client->actions[client->procActionIdx]) == BATTLE_ACTION_CHANGE) {
                            PokemonSelect_Pop(&client->pokemonSelect);
                        }
                        if (BattleAction_GetAction(&client->actions[client->procActionIdx]) == BATTLE_ACTION_ITEM) {
                            selectItemWork_Restore(client, client->procActionIdx);
                        }
                        BattleClient_SetSelectActorProc(client, BattleClient_ActionSelectRoot);
                        return FALSE;
                    }
                }
            }
            break;
        }
        break;
    case ROOT_SEQUENCE_WAIT_SCREEN:
        if (BattleViewCore_IsScreenIdle(client->viewCore)) {
            *seq = ROOT_SEQUENCE_START_SELECT;
        }
        break;
    case ROOT_SEQUENCE_BLOCKED_RESET_SCREEN:
        BattleViewCore_ResetScreenIfShown(client->viewCore);
        (*seq)++;
        break;
    case ROOT_SEQUENCE_BLOCKED_MESSAGE:
        if (BattleViewCore_IsScreenIdle(client->viewCore)) {
            BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_STD, 0xc5);
            BattleView_StringParam_AddArg(&client->stringParam, GetMonID(client->procMon));
            BattleClient_ShowSelectMessage(client, &client->stringParam);
            (*seq)++;
        }
        break;
    case ROOT_SEQUENCE_WAIT_BLOCKED_MESSAGE:
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            *seq = ROOT_SEQUENCE_PROMPT;
        }
        break;
    }
    return FALSE;
}

// The steps of BattleClient_ActionTrainerHint: show the Gym Leader's hint and, on the hint it starts a superior
// BGM for, fade the old BGM out and the new one in before the message ends
enum {
    TRAINER_HINT_SEQUENCE_START,
    TRAINER_HINT_SEQUENCE_WAIT_BGM_FADE,
    TRAINER_HINT_SEQUENCE_WAIT_EFFECT,
    TRAINER_HINT_SEQUENCE_END,
};

static BOOL BattleClient_ActionTrainerHint(BattleClient *client, s32 *seq) {
    switch (*seq) {
    case TRAINER_HINT_SEQUENCE_START: {
        u8 clientId = GetPlayerOpponentClientID(client->mainModule, 0);
        u16 trainerId = GetClientTrainerID(client->mainModule, clientId);
        BattleViewEffect_SetTrainer(GetClientTrainerClass(client->mainModule, clientId), 9, 0, 0, 0);
        BattleViewEffect_Start(BATTLE_VIEW_EFFECT_TRAINER_SLIDE_IN);
        BattleViewCore_StartMessageTrainer(client->viewCore, trainerId, client->hintMessageId);
        // The last-mon hints, 0x13 and 0x14 of sTrainerHintMsgs, are the ones that start the superior BGM
        if ((client->hintMessageId == 0x13 || client->hintMessageId == 0x14) &&
            BattleCalculation_IsGymLeaderClass(GetClientTrainerClass(client->mainModule, clientId)) &&
            !client->superiorBgmPlayed) {
            BattleViewEffect_ReserveBgm(SEQ_BGM_BATTLESUPERIOR);
            if (!BattleViewEffect_IsPinchBgm()) {
                GFL_SoundBGMFadeOut(8);
                *seq = TRAINER_HINT_SEQUENCE_WAIT_BGM_FADE;
                break;
            }
        }
        *seq = TRAINER_HINT_SEQUENCE_WAIT_EFFECT;
        break;
    }
    case TRAINER_HINT_SEQUENCE_WAIT_BGM_FADE:
        if (!GFL_SoundBGMIsFading()) {
            GFL_SoundBGMPlay(SEQ_BGM_BATTLESUPERIOR, 0xffff);
            client->superiorBgmPlayed = TRUE;
            (*seq)++;
        }
        break;
    case TRAINER_HINT_SEQUENCE_WAIT_EFFECT:
        if (!BattleViewEffect_IsBusy() && BattleViewCore_WaitMessage(client->viewCore)) {
            BattleViewEffect_Start(BATTLE_VIEW_EFFECT_TRAINER_SLIDE_OUT);
            (*seq)++;
        }
        break;
    case TRAINER_HINT_SEQUENCE_END:
        if (!BattleViewEffect_IsBusy()) {
            BattleClient_SetSelectActorProc(client, BattleClient_ActionSelectRoot);
        }
        break;
    }
    return FALSE;
}

static BOOL CheckTrainerHintMessage(BattleClient *client, u16 *messageId) {
    static const u16 sTrainerHintMsgs[4] = { 0x12, 0x11, 0x13, 0x14 };
    u32 i;
    u8 clientId;
    BattleParty *party;
    BattleMon *mon;
    s32 found;
    u32 count;
    int trainerId;
    u32 msg;

    if (BattleSetup_GetBattleType(client->mainModule) == 1) {
        i = 0;
        clientId = GetPlayerOpponentClientID(client->mainModule, 0);
        trainerId = GetClientTrainerID(client->mainModule, clientId);

        if (trainerId != 0) {
            party = GetPartyData(client->pokemonCon, clientId);
            mon = PokemonCon_GetClientPartyMon(client->pokemonCon, clientId, i);

            if (IsFainted(mon)) {
                count = GetClientBattlerCount(client->mainModule, clientId);
                for (i = 1; i < count; i++) {
                    mon = PokemonCon_GetClientPartyMon(client->pokemonCon, clientId, i);
                    if (!IsFainted(mon)) {
                        break;
                    }
                }
            }
            found = -1;
            for (i = 0; i < 4; i++) {
                if (client->hintShown[i] == 0) {
                    msg = sTrainerHintMsgs[i];
                    if (TrainerMessage_CheckExists(trainerId, msg, client->heapId)) {
                        // The trainer hint messages' IDs, which sTrainerHintMsgs holds
                        switch (msg) {
                        case 0x12:
                            if (GetBattleMonStat(mon, BATTLEMON_HP) <= DivideMaxHp(mon, 2)) {
                                found = i;
                                client->hintShown[i] = TRUE;
                            }
                            break;
                        case 0x11:
                            if (!IsMonFullHP(mon)) {
                                found = i;
                                client->hintShown[i] = TRUE;
                            }
                            break;
                        case 0x13:
                            if (GetNumberMonsInParty(party) > 1 && GetAlivePartyCount(party) == 1) {
                                found = i;
                                client->hintShown[i] = TRUE;
                            }
                            break;
                        case 0x14:
                            if (GetNumberMonsInParty(party) > 1 && GetAlivePartyCount(party) == 1 &&
                                GetBattleMonStat(mon, BATTLEMON_HP) <= DivideMaxHp(mon, 2)) {
                                found = i;
                                client->hintShown[i] = TRUE;
                            }
                            break;
                        }
                    } else {
                        client->hintShown[i] = TRUE;
                    }
                }
            }
            if (found >= 0) {
                *messageId = sTrainerHintMsgs[found];
                return TRUE;
            }
        }
    }
    return FALSE;
}

static BOOL BattleClient_ActionSelectFight(BattleClient *client, s32 *seq) {
    switch (*seq) {
    case FIGHT_SEQUENCE_INIT:
        if (BattleSetup_GetBattleStyle(client->mainModule) != BTL_STYLE_ROTATION) {
            if (CheckForSelectableMove(client, client->procMon, client->procAction)) {
                BattleClient_SetSelectActorProc(client, BattleClient_ActionSelectAutoRest);
            } else {
                *seq = FIGHT_SEQUENCE_START_MOVE_SELECT;
            }
        } else {
            SetupRotationSelectParam(client, &client->rotationParam);
            *seq = FIGHT_SEQUENCE_START_ROTATION_SELECT;
        }
        break;
    case FIGHT_SEQUENCE_START_MOVE_SELECT:
        BattleViewCore_StartMoveSelect(client->viewCore, client->procMon, client->procAction);
        *seq = FIGHT_SEQUENCE_MOVE_SELECT;
        break;
    case FIGHT_SEQUENCE_START_ROTATION_SELECT:
        BattleViewCore_StartRotationSelect(client->viewCore, &client->rotationParam, client->procAction);
        *seq = FIGHT_SEQUENCE_MOVE_SELECT;
        break;
    case FIGHT_SEQUENCE_MOVE_SELECT:
        if (CheckActionSelectForceQuit(client, BattleClient_ActionForceQuit)) {
            BattleViewCore_StopMoveSelect(client->viewCore);
            return FALSE;
        }
        if (BattleViewCore_WaitMoveSelect(client->viewCore)) {
            u32 action = BattleAction_GetAction(client->procAction);
            if (action == BATTLE_ACTION_NULL) {
                BattleClient_SetSelectActorProc(client, BattleClient_ActionSelectRoot);
            } else if (action == BATTLE_ACTION_SHIFT) {
                BattleClient_SetSelectActorProc(client, BattleClient_ActionSelectAutoRest);
            } else {
                BattleMon *mon = client->procMon;
                BattleAction *procAction = client->procAction;
                u8 rotatePosition = 0;
                u32 pos = client->procActionIdx;

                if (BattleSetup_GetBattleStyle(client->mainModule) == BTL_STYLE_ROTATION) {
                    rotatePosition = client->rotationParam.rotateAction.bits.target;
                    pos = GetRotationInSlot(rotatePosition);
                    mon = client->rotationParam.mons[pos].mon;
                }
                if (BattleAction_GetMoveInfoFlag(procAction)) {
                    client->moveInfoPosition = pos;
                    client->moveInfoIdx = BattleMon_FindMoveSlot(mon, procAction->bits.move);
                    if (client->moveInfoIdx != MOVE_SLOT_NONE) {
                        BattleClient_SetSelectActorProc(client, BattleClient_ActionViewMoveInfo);
                        return FALSE;
                    }
                }
                if (IsUnselectableMove(client, mon, procAction->bits.move, &client->stringParam)) {
                    BattleView_StringParam_SetWait(&client->stringParam, 0xff);
                    BattleClient_ShowSelectMessage(client, &client->stringParam);
                    *seq = FIGHT_SEQUENCE_WAIT_UNSELECTABLE_MESSAGE;
                } else {
                    if (BattleSetup_GetBattleStyle(client->mainModule) == BTL_STYLE_ROTATION && rotatePosition != 0 &&
                        rotatePosition != 1 && !IsFainted(mon)) {
                        u16 move = BattleAction_GetFightMove(&client->rotationParam.action);
                        BattleAction_SetRotationParam(client->procAction++, rotatePosition);
                        BattleAction_SetFightParam(client->procAction, move, 6);
                        client->extraActionCount++;
                    }
                    *seq = FIGHT_SEQUENCE_CHECK_TARGET;
                }
            }
        }
        break;
    case FIGHT_SEQUENCE_CHECK_TARGET:
        if (BattleCalculation_IsDoubleOrTripleStyle(BattleSetup_GetBattleStyle(client->mainModule))) {
            *seq = FIGHT_SEQUENCE_START_TARGET_SELECT;
        } else {
            BattleClient_SetSelectActorProc(client, BattleClient_ActionSelectAutoRest);
        }
        break;
    case FIGHT_SEQUENCE_START_TARGET_SELECT:
        BattleViewCore_StartTargetSelect(client->viewCore, client->procMon, client->procAction);
        *seq = FIGHT_SEQUENCE_TARGET_SELECT;
        break;
    case FIGHT_SEQUENCE_TARGET_SELECT: {
        u32 result;
        if (CheckActionSelectForceQuit(client, BattleClient_ActionForceQuit)) {
            BattleViewCore_StopTargetSelect(client->viewCore);
            return FALSE;
        }
        result = BattleViewCore_WaitTargetSelect(client->viewCore);
        if (result == BATTLE_VIEW_TARGET_SELECT_CHOSEN) {
            BattleClient_SetSelectActorProc(client, BattleClient_ActionSelectAutoRest);
        } else if (result == BATTLE_VIEW_TARGET_SELECT_BACK) {
            *seq = FIGHT_SEQUENCE_START_MOVE_SELECT;
        }
        break;
    }
    case FIGHT_SEQUENCE_WAIT_UNSELECTABLE_MESSAGE:
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            BattleViewCore_ResumeMoveSelect(client->viewCore);
            *seq = FIGHT_SEQUENCE_MOVE_SELECT;
        }
        break;
    }
    return FALSE;
}

static void SetupRotationSelectParam(BattleClient *client, BattleViewSelectTargetParam *param) {
    u32 i;
    u32 j;

    for (i = 0; i < 3; i++) {
        BattleMon *mon = GetBattleMonFromParty(client->party, i);
        param->mons[i].mon = mon;
        for (j = 0; j < 4; j++) {
            param->mons[i].selectable[j] = FALSE;
        }
        if (!IsFainted(mon)) {
            u32 count = GetBattleMonMoveCount(mon);
            for (j = 0; j < count; j++) {
                if (GetMovePP(mon, j) == 0 || IsUnselectableMove(client, mon, MoveGetID(mon, j), NULL)) {
                    param->mons[i].selectable[j] = FALSE;
                } else {
                    param->mons[i].selectable[j] = TRUE;
                }
            }
        }
    }
}

// The steps of BattleClient_ActionViewMoveInfo: show the move's info, then wait for the screen to be left or quit
enum {
    MOVE_INFO_SEQUENCE_START,
    MOVE_INFO_SEQUENCE_WAIT,
    MOVE_INFO_SEQUENCE_WAIT_QUIT,
};

static BOOL BattleClient_ActionViewMoveInfo(BattleClient *client, s32 *seq) {
    switch (*seq) {
    case MOVE_INFO_SEQUENCE_START:
        BattleClientCommand_StartMoveInfoView(client->viewCore, client->moveInfoPosition, client->moveInfoIdx);
        (*seq)++;
        break;
    case MOVE_INFO_SEQUENCE_WAIT:
        if (CheckActionSelectForceQuit(client, NULL)) {
            BattleClientCommand_QuitPokemonSelect(client->viewCore);
            *seq = MOVE_INFO_SEQUENCE_WAIT_QUIT;
            return FALSE;
        }
        if (BattleClientCommand_WaitPokemonSelect(client->viewCore)) {
            BattleClient_SetSelectActorProc(client, BattleClient_ActionSelectFight);
        }
        break;
    case MOVE_INFO_SEQUENCE_WAIT_QUIT:
        if (BattleClientCommand_WaitPokemonSelect(client->viewCore)) {
            BattleClient_SetSelectActorProc(client, BattleClient_ActionForceQuit);
        }
        break;
    }
    return FALSE;
}

// The steps of BattleClient_ActionSwitchPokemon: show the party list, then wait for it to be left or quit
enum {
    POKEMON_LIST_SEQUENCE_START,
    POKEMON_LIST_SEQUENCE_WAIT,
    POKEMON_LIST_SEQUENCE_WAIT_QUIT,
};

static BOOL BattleClient_ActionSwitchPokemon(BattleClient *client, s32 *seq) {
    switch (*seq) {
    case POKEMON_LIST_SEQUENCE_START: {
        u16 trapAbility;
        u8 monId;
        u8 canCancel = FALSE;
        u8 result = CanMonSwitch(client, client->procMon, &monId, &trapAbility);
        if (result != TRAP_NONE || monId == GetMonID(client->procMon)) {
            canCancel = TRUE;
        }
        BattleClientCommand_StartPokemonList(client->viewCore, &client->pokemonListCommand, client->procActionIdx,
                                             canCancel, &client->pokemonSelect);
        (*seq)++;
        break;
    }
    case POKEMON_LIST_SEQUENCE_WAIT:
        if (CheckActionSelectForceQuit(client, NULL)) {
            BattleClientCommand_QuitPokemonSelect(client->viewCore);
            *seq = POKEMON_LIST_SEQUENCE_WAIT_QUIT;
            return FALSE;
        }
        if (BattleClientCommand_WaitPokemonSelect(client->viewCore)) {
            if (!PokemonSelect_IsSelecting(&client->pokemonSelect)) {
                u8 slot = PokemonSelect_GetLast(&client->pokemonSelect);
                if (slot < 6) {
                    BattleAction_SetChangeParam(client->procAction, client->procActionIdx, slot);
                    BattleClient_SetSelectActorProc(client, BattleClient_ActionSelectAutoRest);
                    break;
                }
            }
            BattleClient_SetSelectActorProc(client, BattleClient_ActionSelectRoot);
        }
        break;
    case POKEMON_LIST_SEQUENCE_WAIT_QUIT:
        if (BattleClientCommand_WaitPokemonSelect(client->viewCore)) {
            BattleClient_SetSelectActorProc(client, BattleClient_ActionForceQuit);
        }
        break;
    }
    return FALSE;
}

// The steps of BattleClient_ActionSelectItem: show the bag, then wait for it to be left or quit
enum {
    ITEM_SEQUENCE_START,
    ITEM_SEQUENCE_WAIT,
    ITEM_SEQUENCE_WAIT_QUIT,
};

static BOOL BattleClient_ActionSelectItem(BattleClient *client, s32 *seq) {
    switch (*seq) {
    case ITEM_SEQUENCE_START: {
        u8 cost = shooterWork_GetTotalCost(client);
        u8 isFirst = (client->procActionIdx == client->firstActionIdx);
        u8 hiding = IsPokemonBallTargetHiding(client);
        BattleClientCommand_StartItemSelect(client->viewCore, client->bagMode, client->shooterEnergy, cost, isFirst,
                                            hiding);
        (*seq)++;
        break;
    }
    case ITEM_SEQUENCE_WAIT:
        if (CheckActionSelectForceQuit(client, NULL)) {
            BattleViewCore_QuitItemSelect(client->viewCore);
            *seq = ITEM_SEQUENCE_WAIT_QUIT;
            return FALSE;
        }
        if (BattleViewCore_WaitItemSelect(client->viewCore)) {
            u16 item = BattleViewCore_GetSelectedItem(client->viewCore);
            u16 target = BattleViewCore_GetSelectedPartyIndex(client->viewCore);
            if (item != 0 && target != BATTLE_PARTY_LIST_PARTY_CANCEL) {
                u8 cost = BattleViewCore_GetItemCost(client->viewCore);
                u32 param = BattleViewCore_GetSelectedMoveSlot(client->viewCore);
                if (client->shooterEnergy >= cost) {
                    client->shooterEnergy -= cost;
                } else {
                    client->shooterEnergy = 0;
                    cost = client->shooterEnergy;
                }
                shooterWork_SetCost(client, client->procActionIdx, cost);
                BattleAction_SetItemParam(client->procAction, item, target, param);
                BattleViewCore_SaveBagCursor(client->viewCore);
                if (ItemGetParam(item, ITEM_PARAM_KIND) == ITEM_KIND_BALL) {
                    client->escapeSelected = TRUE;
                }
                selectItemWork_Reserve(client, client->procActionIdx, item);
                BattleClient_SetSelectActorProc(client, BattleClient_ActionSelectAutoRest);
            } else {
                BattleClient_SetSelectActorProc(client, BattleClient_ActionSelectRoot);
            }
        }
        break;
    case ITEM_SEQUENCE_WAIT_QUIT:
        if (BattleViewCore_WaitItemSelect(client->viewCore)) {
            BattleClient_SetSelectActorProc(client, BattleClient_ActionForceQuit);
        }
        break;
    }
    return FALSE;
}

// The steps of BattleClient_ActionViewScript: show the movie's script, then wait for it to be left or quit
enum {
    SCRIPT_SEQUENCE_START,
    SCRIPT_SEQUENCE_WAIT,
    SCRIPT_SEQUENCE_WAIT_QUIT,
};

static BOOL BattleClient_ActionViewScript(BattleClient *client, s32 *seq) {
    switch (*seq) {
    case SCRIPT_SEQUENCE_START:
        BattleViewCore_StartScenario(client->viewCore, client->turnCount);
        (*seq)++;
        break;
    case SCRIPT_SEQUENCE_WAIT:
        if (CheckActionSelectForceQuit(client, NULL)) {
            BattleViewCore_QuitScenario(client->viewCore);
            *seq = SCRIPT_SEQUENCE_WAIT_QUIT;
            return FALSE;
        }
        if (BattleViewCore_WaitScenario(client->viewCore)) {
            BattleClient_SetSelectActorProc(client, BattleClient_ActionSelectRoot);
        }
        break;
    case SCRIPT_SEQUENCE_WAIT_QUIT:
        if (BattleViewCore_WaitScenario(client->viewCore)) {
            BattleClient_SetSelectActorProc(client, BattleClient_ActionSelectRoot);
        }
        break;
    }
    return FALSE;
}

// The steps of BattleClient_ActionSelectStudioChoice: show the scene's choices, then wait for one
enum {
    CHOICE_SEQUENCE_START,
    CHOICE_SEQUENCE_WAIT,
};

static BOOL BattleClient_ActionSelectStudioChoice(BattleClient *client, s32 *seq) {
    switch (*seq) {
    case CHOICE_SEQUENCE_START:
        BattleViewCore_StartChoice(client->viewCore);
        (*seq)++;
        break;
    case CHOICE_SEQUENCE_WAIT:
        if (BattleViewCore_WaitChoice(client->viewCore)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static BOOL IsPokemonBallTargetHiding(BattleClient *client) {
    if (BattleSetup_GetBattleType(client->mainModule) == 0) {
        BattleParty *party = GetClientParty(client->pokemonCon, 1);
        u32 numberMons = GetNumberMonsInParty(party);
        u32 numberFront = GetActivePositionCount(client->mainModule);
        BOOL hiding;
        u32 i;
        u32 alive;

        if (numberFront > numberMons) {
            numberFront = numberMons;
        }
        hiding = FALSE;
        alive = 0;
        for (i = 0; i < numberFront; i++) {
            BattleMon *mon = GetBattleMonFromParty(party, i);
            if (!IsFainted(mon)) {
                alive++;
                if (IsSemiInvulnMove(mon)) {
                    hiding = TRUE;
                }
            }
        }
        if (alive == 1 && hiding) {
            return TRUE;
        }
    }
    return FALSE;
}

static BOOL BattleClient_ActionSelectEscape(BattleClient *client, s32 *seq) {
    switch (*seq) {
    case ESCAPE_SEQUENCE_INIT: {
        u16 trapAbility;
        u8 trapMonId;

        switch (GetRunMode(client->mainModule)) {
        case BATTLE_RUN_MODE_ESCAPE:
        default:
            if (CheckEscapeBlocked(client, &trapMonId, &trapAbility) == TRAP_NONE) {
                *seq = ESCAPE_SEQUENCE_ESCAPE;
            } else {
                if (trapAbility != 0) {
                    BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_SET, 0x365);
                    BattleView_StringParam_AddArg(&client->stringParam, trapMonId);
                    BattleView_StringParam_AddArg(&client->stringParam, trapAbility);
                } else {
                    BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_STD, 0x4a);
                }
                BattleClient_ShowSelectMessage(client, &client->stringParam);
                *seq = ESCAPE_SEQUENCE_WAIT_BLOCKED_MESSAGE;
            }
            break;
        case BATTLE_RUN_MODE_NO_RUNNING:
            BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_STD, 0x4c);
            BattleClient_ShowSelectMessage(client, &client->stringParam);
            *seq = ESCAPE_SEQUENCE_WAIT_BLOCKED_MESSAGE;
            break;
        case BATTLE_RUN_MODE_FORFEIT:
            BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_STD, 0x4d);
            BattleView_StringParam_SetWait(&client->stringParam, 0xff);
            BattleClient_ShowSelectMessage(client, &client->stringParam);
            *seq = ESCAPE_SEQUENCE_ASK;
            break;
        }
        break;
    }
    case ESCAPE_SEQUENCE_WAIT_BLOCKED_MESSAGE:
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            BattleClient_SetActionPromptMessage(client, client->procMon, &client->stringParam);
            BattleViewCore_PrintMessage(client->viewCore, &client->stringParam);
            *seq = ESCAPE_SEQUENCE_WAIT_PROMPT;
        }
        break;
    case ESCAPE_SEQUENCE_WAIT_PROMPT:
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            BattleClient_SetSelectActorProc(client, BattleClient_ActionSelectRoot);
        }
        break;
    case ESCAPE_SEQUENCE_ASK:
        BattleViewCore_WaitMessage(client->viewCore);
        if (BattleViewCore_IsMessageJustDone(client->viewCore)) {
            BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_UI, 8);
            BattleView_StringParam_Setup(&client->stringParam2, BATTLE_VIEW_STRING_UI, 9);
            BattleViewCore_ShowYesNumber(client->viewCore, &client->stringParam, &client->stringParam2, 1);
            *seq = ESCAPE_SEQUENCE_ANSWER;
        }
        break;
    case ESCAPE_SEQUENCE_ANSWER:
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            u32 result;

            if (BattleViewCore_PollYesNumber(client->viewCore, &result)) {
                if (result == 0) {
                    *seq = ESCAPE_SEQUENCE_ESCAPE;
                } else {
                    BattleClient_SetSelectActorProc(client, BattleClient_ActionSelectRoot);
                }
            } else if (CheckIfOverCommandLimit(client)) {
                BattleClient_SetSelectActorProc(client, BattleClient_ActionForceQuit);
            }
        }
        break;
    case ESCAPE_SEQUENCE_ESCAPE:
        BattleAction_SetEscape(client->procAction);
        client->escapeSelected = TRUE;
        BattleClient_SetSelectActorProc(client, BattleClient_ActionSelectAutoRest);
        break;
    }
    return FALSE;
}

// The steps of BattleClient_ActionSelectAutoRest: reset the screen, then pick the next action or finish
enum {
    AUTO_REST_SEQUENCE_RESET,
    AUTO_REST_SEQUENCE_NEXT,
};

static BOOL BattleClient_ActionSelectAutoRest(BattleClient *client, s32 *seq) {
    switch (*seq) {
    case AUTO_REST_SEQUENCE_RESET:
        BattleViewCore_ResetScreen(client->viewCore);
        (*seq)++;
        break;
    case AUTO_REST_SEQUENCE_NEXT:
        if (BattleViewCore_IsScreenIdle(client->viewCore)) {
            client->procActionIdx++;
            if (client->procActionIdx < client->numberCoverPosition) {
                if (!client->escapeSelected) {
                    BattleClient_SetSelectActorProc(client, BattleClient_ActionSelectRoot);
                    break;
                }
                while (client->procActionIdx < client->numberCoverPosition) {
                    BattleMon *mon =
                        PokemonCon_GetClientPartyMon(client->pokemonCon, client->clientId, client->procActionIdx);
                    if (!AutoSelectAction(client, mon, &client->actions[client->procActionIdx])) {
                        BattleAction_SetNull(&client->actions[client->procActionIdx]);
                    }
                    client->procActionIdx++;
                }
            }
            if (client->procActionIdx >= client->numberCoverPosition) {
                u8 count = client->numberCoverPosition + client->extraActionCount;
                client->extraActionCount = 0;
                client->returnData = client->actions;
                client->returnDataSize = count * sizeof(BattleAction);
                BattleClient_SetSelectActorProc(client, BattleClient_ActionSelectFinish);
            }
        }
        break;
    }
    return FALSE;
}

// The steps of BattleClient_ActionSelectFinish: give the reserved items back, wait for the communication's
// message and the end of the effects, then hide the timer
enum {
    FINISH_SEQUENCE_INIT,
    FINISH_SEQUENCE_WAIT_MESSAGE,
    FINISH_SEQUENCE_WAIT_EFFECT,
};

static BOOL BattleClient_ActionSelectFinish(BattleClient *client, s32 *seq) {
    switch (*seq) {
    case FINISH_SEQUENCE_INIT:
        selectItemWork_Quit(client);
        if (GetCommMode(client->mainModule)) {
            client->waitMessageShown = TRUE;
            BattleViewCore_StartWaitMessage(client->viewCore);
            (*seq)++;
        } else {
            *seq += 2;
        }
        break;
    case FINISH_SEQUENCE_WAIT_MESSAGE:
        if (BattleViewCore_IsWaitMessageDone(client->viewCore)) {
            (*seq)++;
        }
        break;
    case FINISH_SEQUENCE_WAIT_EFFECT:
        if (!BattleViewEffect_IsBusy()) {
            BattleClient_HideCommandLimitTimer(client);
            (*seq)++;
            return TRUE;
        }
        break;
    default:
        return TRUE;
    }
    return FALSE;
}

static void selectItemWork_Init(BattleClient *client) {
    u32 i;
    for (i = 0; i < 3; i++) {
        client->reservedItems[i] = 0;
    }
}

static void selectItemWork_Reserve(BattleClient *client, u8 index, u16 item) {
    if (client->bagMode == BATTLE_BAG_MODE_NORMAL && client->clientId == GetPlayerClientID(client->mainModule)) {
        client->reservedItems[index] = item;
        BattleClient_SubItem(client->mainModule, client->clientId, item);
    }
}

static void selectItemWork_Restore(BattleClient *client, u8 index) {
    if (client->bagMode == BATTLE_BAG_MODE_NORMAL && client->clientId == GetPlayerClientID(client->mainModule)) {
        u16 item = client->reservedItems[index];
        if (item != 0) {
            client->reservedItems[index] = 0;
            BattleClient_AddItem(client->mainModule, client->clientId, item);
        }
    }
}

static void selectItemWork_Quit(BattleClient *client) {
    u32 i;
    if (client->bagMode == BATTLE_BAG_MODE_NORMAL) {
        for (i = 0; i < 3; i++) {
            selectItemWork_Restore(client, i);
        }
    }
}

static void shooterWork_Init(BattleClient *client) {
    MI_CpuFill8(client->shooterCost, 0, 3);
}

static void shooterWork_SetCost(BattleClient *client, u8 index, u8 cost) {
    client->shooterCost[index] = cost;
}

static u8 shooterWork_GetCost(BattleClient *client, u8 index) {
    return client->shooterCost[index];
}

static u8 shooterWork_GetTotalCost(BattleClient *client) {
    u32 i;
    u32 total = 0;
    for (i = 0; i < client->procActionIdx; i++) {
        total += client->shooterCost[i];
    }
    return total;
}

static BOOL AutoSelectAction(BattleClient *client, BattleMon *mon, BattleAction *action) {
    if (IsFainted(mon)) {
        if (action != NULL) {
            BattleAction_SetNull(action);
        }
        return TRUE;
    }
    if (GetAdditionalConditionFlag(mon, 12)) {
        if (action != NULL) {
            BattleAction_SetSkip(action);
        }
        return TRUE;
    }
    if (CheckCondition(mon, CONDITION_MOVE_LOCK)) {
        BattleConditionCont cont = GetConditionContinuationParam(mon, CONDITION_MOVE_LOCK);
        u16 move = Condition_GetParam(cont);
        u8 target = GetPreviousTargetPosition(mon);
        if (action != NULL) {
            BattleAction_SetFightParam(action, move, target);
        }
        return TRUE;
    }
    if (CheckCondition(mon, CONDITION_CHARGE)) {
        u16 move = GetPreviousMoveID(mon);
        u8 target = GetPreviousTargetPosition(mon);
        BattleMon_FindMoveSlot(mon, move);
        if (action != NULL) {
            BattleAction_SetFightParam(action, move, target);
        }
        return TRUE;
    }
    return FALSE;
}

static BOOL CheckForSelectableMove(BattleClient *client, BattleMon *mon, BattleAction *action) {
    u8 moveCount = GetBattleMonMoveCount(mon);
    u32 selectable = 0;
    u32 i;
    for (i = 0; i < moveCount; i++) {
        if (!IsUnselectableMove(client, mon, MoveGetID(mon, i), NULL) && GetMovePP(mon, i) != 0) {
            selectable++;
        }
    }
    if (selectable == 0) {
        SetStruggleAction(action, client, mon);
        return TRUE;
    }
    return FALSE;
}

static void SetStruggleAction(BattleAction *action, BattleClient *client, BattleMon *mon) {
    u8 target =
        DecideMoveTargetAutoForClient(client->mainModule, client->pokemonCon, mon, MOVE_STRUGGLE, &client->targetRand);
    BattleAction_SetFightParam(action, MOVE_STRUGGLE, target);
}

static BOOL IsUnselectableMove(BattleClient *client, BattleMon *mon, u16 move, BattleViewStringParam *param) {
    if (move == MOVE_STRUGGLE) {
        return FALSE;
    }
    if (CanMonUseHeldItem(client, mon) && CheckCondition(mon, CONDITION_CHOICE_LOCK)) {
        u16 lockedMove = Condition_GetParam(GetConditionContinuationParam(mon, CONDITION_CHOICE_LOCK));
        if (MoveIsUsable(mon, lockedMove) && lockedMove != move) {
            if (param != NULL) {
                BattleView_StringParam_Setup(param, BATTLE_VIEW_STRING_STD, 0x63);
                BattleView_StringParam_AddArg(param, GetBattleMonHeldItem(mon));
                BattleView_StringParam_AddArg(param, lockedMove);
            }
            return TRUE;
        }
    }
    if (CheckCondition(mon, CONDITION_ENCORE)) {
        BattleConditionCont cont = GetConditionContinuationParam(mon, CONDITION_ENCORE);
        u16 encoreMove = Condition_GetParam(cont);
        if (move != encoreMove) {
            if (param != NULL) {
                BattleView_StringParam_Setup(param, BATTLE_VIEW_STRING_STD, 0x64);
                BattleView_StringParam_AddArg(param, GetMonID(mon));
                BattleView_StringParam_AddArg(param, encoreMove);
            }
            return TRUE;
        }
    }
    if (CheckCondition(mon, CONDITION_TAUNT) && !PML_MoveIsDamaging(move)) {
        if (param != NULL) {
            BattleView_StringParam_Setup(param, BATTLE_VIEW_STRING_SET, 0x23b);
            BattleView_StringParam_AddArg(param, GetMonID(mon));
            BattleView_StringParam_AddArg(param, move);
        }
        return TRUE;
    }
    if (CheckCondition(mon, CONDITION_TORMENT) && move == GetPreviousMoveUsed(mon)) {
        if (param != NULL) {
            BattleView_StringParam_Setup(param, BATTLE_VIEW_STRING_SET, 0x244);
            BattleView_StringParam_AddArg(param, GetMonID(mon));
            BattleView_StringParam_AddArg(param, move);
        }
        return TRUE;
    }
    if (CheckCondition(mon, CONDITION_DISABLE) && move == GetDisabledMove(mon, CONDITION_DISABLE) &&
        move != MOVE_STRUGGLE) {
        if (param != NULL) {
            BattleView_StringParam_Setup(param, BATTLE_VIEW_STRING_SET, 0x253);
            BattleView_StringParam_AddArg(param, GetMonID(mon));
            BattleView_StringParam_AddArg(param, move);
        }
        return TRUE;
    }
    if (CheckCondition(mon, CONDITION_HEAL_BLOCK) && getMoveFlag(move, 12)) {
        if (param != NULL) {
            BattleView_StringParam_Setup(param, BATTLE_VIEW_STRING_SET, 0x37a);
            BattleView_StringParam_AddArg(param, GetMonID(mon));
            BattleView_StringParam_AddArg(param, move);
        }
        return TRUE;
    }
    if (CheckFieldEffect(client->field, 3) && CheckImprison(client->field, client->pokemonCon, mon, move)) {
        if (param != NULL) {
            BattleView_StringParam_Setup(param, BATTLE_VIEW_STRING_SET, 0x24d);
            BattleView_StringParam_AddArg(param, GetMonID(mon));
            BattleView_StringParam_AddArg(param, move);
        }
        return TRUE;
    }
    if (CheckFieldEffect(client->field, FIELD_CONDITION_GRAVITY) && getMoveFlag(move, 9)) {
        if (param != NULL) {
            BattleView_StringParam_Setup(param, BATTLE_VIEW_STRING_SET, 0x43e);
            BattleView_StringParam_AddArg(param, GetMonID(mon));
            BattleView_StringParam_AddArg(param, move);
        }
        return TRUE;
    }
    return FALSE;
}

// Marks each of the mon's moves selectable, and returns the first selectable slot, or MOVE_SLOT_NONE
static u8 StoreSelectableMoveFlag(BattleClient *client, BattleMon *mon, u8 *selectable) {
    u8 moveCount = GetBattleMonMoveCount(mon);
    u8 first = MOVE_SLOT_NONE;
    u8 i;
    for (i = 0; i < moveCount; i++) {
        if (GetMovePP(mon, i) != 0) {
            selectable[i] = !IsUnselectableMove(client, mon, MoveGetID(mon, i), NULL);
            if (first == MOVE_SLOT_NONE && selectable[i]) {
                first = i;
            }
        } else {
            selectable[i] = FALSE;
        }
    }
    for (; i < 4; i++) {
        selectable[i] = FALSE;
    }
    return first;
}

static BOOL CanMonUseHeldItem(BattleClient *client, BattleMon *mon) {
    if (CheckFieldEffect(client->field, 7)) {
        return FALSE;
    }
    if (CheckCondition(mon, CONDITION_EMBARGO)) {
        return FALSE;
    }
    if (GetBattleMonStat(mon, BATTLEMON_EFFECTIVE_ABILITY) != ABILITY_KLUTZ) {
        return TRUE;
    }
    return FALSE;
}

static u32 CanMonSwitch(BattleClient *client, BattleMon *mon, u8 *trapMonId, u16 *trapAbility) {
    u32 result;
    if (CanMonUseHeldItem(client, mon) && GetBattleMonHeldItem(mon) == ITEM_SHED_SHELL) {
        return TRAP_NONE;
    }
    result = IsMonTrapped(client, mon, trapMonId, trapAbility);
    if (result == TRAP_NONE) {
        *trapMonId = BATTLE_MONID_NONE;
        *trapAbility = 0;
        return TRAP_NONE;
    }
    return result;
}

static u32 CheckEscapeBlocked(BattleClient *client, u8 *trapMonId, u16 *trapAbility) {
    u32 i;
    for (i = 0; i < client->numberCoverPosition; i++) {
        BattleMon *mon = GetBattleMonFromParty(client->party, i);
        if (!IsFainted(mon)) {
            if (CanMonUseHeldItem(client, mon) && GetBattleMonHeldItem(mon) == ITEM_SMOKE_BALL) {
                return TRAP_NONE;
            }
            if (GetBattleMonStat(mon, BATTLEMON_EFFECTIVE_ABILITY) == ABILITY_RUN_AWAY) {
                return TRAP_NONE;
            }
        }
    }
    for (i = 0; i < client->numberCoverPosition; i++) {
        u32 result = IsMonTrapped(client, GetBattleMonFromParty(client->party, i), trapMonId, trapAbility);
        if (result != TRAP_NONE) {
            return result;
        }
    }
    return TRAP_NONE;
}

static u32 IsMonTrapped(BattleClient *client, BattleMon *mon, u8 *trapMonId, u16 *trapAbility) {
    u8 monIds[4];
    u8 count = ExpandPositionFlagsToMonIDs(
        client->mainModule, client->pokemonCon,
        BATTLE_EXPOS_FLAGS(BATTLE_EXPOS_ADJACENT_FOES,
                           MonIDToBattlePosition(client->mainModule, client->pokemonCon, GetMonID(mon))),
        monIds);
    u8 i;
    for (i = 0; i < count; i++) {
        BattleMon *opponent = GetPokemonParam(client->pokemonCon, monIds[i]);
        u16 ability = GetBattleMonStat(opponent, BATTLEMON_EFFECTIVE_ABILITY);
        // The ID is read and dropped here, likely left from a removed debug print
        GetMonID(opponent);
        if (ability == ABILITY_SHADOW_TAG && DoesMonHaveShadowTag(client, mon)) {
            *trapMonId = GetMonID(opponent);
            *trapAbility = ability;
            return TRAP_ABILITY;
        }
        if (ability == ABILITY_ARENA_TRAP && IsMonTrappedByArenaTrap(client, mon)) {
            *trapMonId = GetMonID(opponent);
            *trapAbility = ability;
            return TRAP_ABILITY;
        }
        if (ability == ABILITY_MAGNET_PULL && IsMonSteelType(client, mon)) {
            *trapMonId = GetMonID(opponent);
            *trapAbility = ability;
            return TRAP_ABILITY;
        }
    }
    if (CheckCondition(mon, CONDITION_MEAN_LOOK) || CheckCondition(mon, CONDITION_BIND) ||
        CheckCondition(mon, CONDITION_INGRAIN)) {
        *trapMonId = GetMonID(mon);
        *trapAbility = 0;
        return TRAP_CONDITION;
    }
    return TRAP_NONE;
}

static BOOL DoesMonHaveShadowTag(BattleClient *client, BattleMon *mon) {
    if (GetBattleMonStat(mon, BATTLEMON_EFFECTIVE_ABILITY) != ABILITY_SHADOW_TAG) {
        return TRUE;
    }
    return FALSE;
}

static BOOL IsMonTrappedByArenaTrap(BattleClient *client, BattleMon *mon) {
    BOOL canUseItem = CanMonUseHeldItem(client, mon);
    if (CheckFieldEffect(client->field, FIELD_CONDITION_GRAVITY)) {
        return TRUE;
    }
    if (CheckCondition(mon, CONDITION_SMACK_DOWN)) {
        return TRUE;
    }
    if (CheckCondition(mon, CONDITION_INGRAIN)) {
        return TRUE;
    }
    if (canUseItem && GetBattleMonHeldItem(mon) == ITEM_IRON_BALL) {
        return TRUE;
    }
    if (GetBattleMonStat(mon, BATTLEMON_EFFECTIVE_ABILITY) == ABILITY_LEVITATE) {
        return FALSE;
    }
    if (DoesMonHaveType(mon, TYPE_FLYING)) {
        return FALSE;
    }
    if (CheckCondition(mon, CONDITION_MAGNET_RISE)) {
        return FALSE;
    }
    if (CheckCondition(mon, CONDITION_TELEKINESIS)) {
        return FALSE;
    }
    if (canUseItem && GetBattleMonHeldItem(mon) == ITEM_AIR_BALLOON) {
        return FALSE;
    }
    return TRUE;
}

static BOOL IsMonSteelType(BattleClient *client, BattleMon *mon) {
    if (DoesMonHaveType(mon, TYPE_STEEL)) {
        return TRUE;
    }
    return FALSE;
}

static void ClearAISwitchReserved(BattleClient *client) {
    u32 i;
    for (i = 0; i < 6; i++) {
        client->aiSwitchReserved[i] = -1;
    }
}

static BOOL IsAISwitchReserved(BattleClient *client, u8 slot) {
    u32 i;
    for (i = 0; i < 6; i++) {
        if (slot == client->aiSwitchReserved[i]) {
            return TRUE;
        }
    }
    return FALSE;
}

static void ReserveAISwitch(BattleClient *client, u8 index, u8 slot) {
    if (index < 6) {
        client->aiSwitchReserved[index] = slot;
    }
}

static BOOL AISwitchChecks(BattleClient *client, BattleMon *mon, u8 index, u8 *slot) {
    // The party slot to switch to, or PARTY_SIZE before a check picks one
    u8 switchTo = PARTY_SIZE;
    u8 trapMonId;
    u16 trapAbility;
    u8 slots[6];
    BattleMon *target;
    BOOL shouldSwitch;

    if (CanMonSwitch(client, mon, &trapMonId, &trapAbility) != TRAP_NONE) {
        return FALSE;
    }
    if (GetAlivePartyCount(client->party) <= client->numberCoverPosition) {
        return FALSE;
    }
    target = PickRandomOpponent(client, MonIDToBattlePosition(client->mainModule, client->pokemonCon, GetMonID(mon)));
    if (target == NULL) {
        return FALSE;
    }
    if (IsIllusionEnabled(target)) {
        target = GetIllusionDisguise(client->mainModule, client->pokemonCon, target);
    }
    if (ShouldSwitchIfPerishSongLastTurn(client, mon)) {
        shouldSwitch = TRUE;
    } else if (ShouldSwitchIfWonderGuard(client, mon, target)) {
        shouldSwitch = TRUE;
    } else if (ShouldSwitchIfNoEffectiveMoves(client, mon, target)) {
        shouldSwitch = TRUE;
    } else if (ShouldSwitchIfChoicedIntoIneffectiveMove(client, mon, target)) {
        shouldSwitch = TRUE;
    } else if (ShouldSwitchIfTypeAbsorbingAbility(client, mon, target, &switchTo)) {
        shouldSwitch = TRUE;
    } else if (ShouldSwitchIfAsleepWithNaturalCure(client, mon, &switchTo)) {
        shouldSwitch = TRUE;
    } else if (FinalSwitchChecks(client, mon, target, &switchTo)) {
        shouldSwitch = TRUE;
    } else {
        return FALSE;
    }
    if (!shouldSwitch) {
        return FALSE;
    }
    if (switchTo == PARTY_SIZE) {
        u32 count = GetNumberBattleReadyPartyMons(client, slots);
        u32 i;
        PickBestMonToSwitchInto(client, slots, count, target);
        for (i = 0; i < count; i++) {
            if (!IsAISwitchReserved(client, slots[i])) {
                switchTo = slots[i];
                break;
            }
        }
    }
    if (switchTo == PARTY_SIZE) {
        return FALSE;
    }
    ReserveAISwitch(client, index, switchTo);
    *slot = switchTo;
    return TRUE;
}

static BattleMon *PickRandomOpponent(BattleClient *client, u8 pos) {
    u8 monIds[4];
    u8 count = ExpandPositionFlagsToMonIDs(client->mainModule, client->pokemonCon,
                                           BATTLE_EXPOS_FLAGS(BATTLE_EXPOS_ADJACENT_FOES, pos), monIds);
    if (count != 0) {
        u8 index = MATH_Rand32(&client->aiRand, count);
        return GetPokemonParam(client->pokemonCon, monIds[index]);
    }
    return NULL;
}

static BOOL ShouldSwitchIfPerishSongLastTurn(BattleClient *client, BattleMon *mon) {
    if (CheckCondition(mon, CONDITION_PERISH_SONG)) {
        BattleConditionCont cont = GetConditionContinuationParam(mon, CONDITION_PERISH_SONG);
        u8 turns = Condition_GetTurns(cont);
        u8 count = BattleMon_GetConditionTurnCount(mon, CONDITION_PERISH_SONG);
        if (count + 1 == turns) {
            return TRUE;
        }
    }
    return FALSE;
}

static BOOL ShouldSwitchIfWonderGuard(BattleClient *client, BattleMon *mon, BattleMon *target) {
    if (BattleSetup_GetBattleStyle(client->mainModule) != BTL_STYLE_SINGLE) {
        return FALSE;
    }
    if (GetBattleMonStat(target, BATTLEMON_EFFECTIVE_ABILITY) == ABILITY_WONDER_GUARD &&
        !DoesMonHaveSuperEffectiveMove(client, mon, target, TYPE_EFFECTIVENESS_DOUBLE) &&
        CheckIfMonToSwitchToWithSEMove(client, target, TYPE_EFFECTIVENESS_DOUBLE) &&
        MATH_Rand32(&client->aiRand, 3) < 2) {
        return TRUE;
    }
    return FALSE;
}

static BOOL ShouldSwitchIfNoEffectiveMoves(BattleClient *client, BattleMon *mon, BattleMon *target) {
    PokemonTypePair targetType = GetPokemonType(target);
    u8 moveCount = GetBattleMonMoveCount(mon);
    u32 i;
    u32 damaging = 0;
    for (i = 0; i < moveCount; i++) {
        u16 move = MoveGetID(mon, i);
        if (PML_MoveIsDamaging(move)) {
            if (BattleCalculation_GetTypePairEffectiveness(PML_MoveGetType(move), targetType) !=
                TYPE_EFFECTIVENESS_IMMUNE) {
                return FALSE;
            }
            damaging++;
        }
    }
    if (damaging >= 2) {
        if (CheckIfMonToSwitchToWithSEMove(client, target, TYPE_EFFECTIVENESS_DOUBLE)) {
            return MATH_Rand32(&client->aiRand, 3) < 2;
        }
        if (CheckIfMonToSwitchToWithSEMove(client, target, TYPE_EFFECTIVENESS_NORMAL)) {
            if (MATH_Rand32(&client->aiRand, 2) < 1) {
                return TRUE;
            }
            return FALSE;
        }
    }
    return FALSE;
}

static BOOL ShouldSwitchIfChoicedIntoIneffectiveMove(BattleClient *client, BattleMon *mon, BattleMon *target) {
    if (CheckCondition(mon, CONDITION_CHOICE_LOCK)) {
        BattleConditionCont cont = GetConditionContinuationParam(mon, CONDITION_CHOICE_LOCK);
        u16 move = Condition_GetParam(cont);
        if (move != 0) {
            BOOL isDamaging = PML_MoveIsDamaging(move);
            u8 type = PML_MoveGetType(move);
            if (BattleCalculation_GetTypePairEffectiveness(type, GetPokemonType(target)) == TYPE_EFFECTIVENESS_IMMUNE &&
                isDamaging) {
                if (CheckIfMonToSwitchToWithSEMove(client, target, TYPE_EFFECTIVENESS_DOUBLE)) {
                    return MATH_Rand32(&client->aiRand, 3) < 2;
                }
                if (CheckIfMonToSwitchToWithSEMove(client, target, TYPE_EFFECTIVENESS_NORMAL)) {
                    if (MATH_Rand32(&client->aiRand, 2) < 1) {
                        return TRUE;
                    }
                    return FALSE;
                }
            }
            if (!isDamaging) {
                if (MATH_Rand32(&client->aiRand, 2) < 1) {
                    return TRUE;
                }
                return FALSE;
            }
        }
    }
    return FALSE;
}

static BOOL ShouldSwitchIfTypeAbsorbingAbility(BattleClient *client, BattleMon *mon, BattleMon *target, u8 *slot) {
    BattleMonDamageRecord record;
    u8 found;
    u32 i;
    u8 turnsAgo = 0;
    u32 j;

    if (DoesMonHaveSuperEffectiveMove(client, mon, target, TYPE_EFFECTIVENESS_DOUBLE) &&
        MATH_Rand32(&client->aiRand, 3) == 0) {
        return FALSE;
    }
    while (GetDamageReceived(mon, 1, turnsAgo++, &record)) {
        for (i = 0; i < 4; i++) {
            const TypeAbsorbingAbilities *entry = &sTypeAbsorbingAbilities[i];
            if (record.type == entry->type) {
                for (j = 0; j < 4; j++) {
                    if (entry->abilities[j] == 0) {
                        break;
                    }
                    if (CheckMonsForTypeAbsorbingAbility(client, entry->abilities[j], &found) &&
                        MATH_Rand32(&client->aiRand, 2) == 0) {
                        *slot = found;
                        return TRUE;
                    }
                }
            }
        }
    }
    return FALSE;
}

static BOOL ShouldSwitchIfAsleepWithNaturalCure(BattleClient *client, BattleMon *mon, u8 *slot) {
    BattleMonDamageRecord record;
    u8 found;

    if (GetBattleMonStat(mon, BATTLEMON_EFFECTIVE_ABILITY) == ABILITY_NATURAL_CURE &&
        (CheckCondition(mon, CONDITION_SLEEP) || CheckCondition(mon, CONDITION_FREEZE)) &&
        GetHPRatio(mon) >= FX32_CONST(50)) {
        if (GetDamageReceived(mon, 1, 0, &record)) {
            if (FindPartyMonResistingType(client, record.type, TYPE_EFFECTIVENESS_HALF, &found)) {
                *slot = found;
                return TRUE;
            }
        } else {
            if (MATH_Rand32(&client->aiRand, 2) == 0) {
                return TRUE;
            }
            return FALSE;
        }
    }
    return FALSE;
}

static BOOL FinalSwitchChecks(BattleClient *client, BattleMon *mon, BattleMon *target, u8 *slot) {
    BattleMonDamageRecord record;
    u32 stages;
    u32 stat;
    u32 numberMons;
    u32 i;

    if (DoesMonHaveSuperEffectiveMove(client, mon, target, TYPE_EFFECTIVENESS_DOUBLE) &&
        MATH_Rand32(&client->aiRand, 10) != 0) {
        return FALSE;
    }
    stages = 0;
    for (stat = BATTLEMON_ATTACK_STAGE; stat <= BATTLEMON_EVASION_STAGE; stat++) {
        stages += GetBattleMonStat(mon, stat);
    }
    if (stages >= 4) {
        return FALSE;
    }
    if (GetDamageReceived(mon, 1, 0, &record)) {
        numberMons = GetNumberMonsInParty(client->party);
        for (i = GetNumberMonsOnField(BattleSetup_GetBattleStyle(client->mainModule), client->numberCoverPosition);
             i < numberMons; i++) {
            if (!IsAISwitchReserved(client, i)) {
                BattleMon *candidate = GetBattleMonFromParty(client->party, i);
                if (DoesMonHaveSuperEffectiveMove(client, candidate, target, TYPE_EFFECTIVENESS_DOUBLE)) {
                    s32 effectiveness =
                        BattleCalculation_GetTypePairEffectiveness(record.type, GetPokemonType(candidate));
                    if (effectiveness == TYPE_EFFECTIVENESS_IMMUNE) {
                        if (MATH_Rand32(&client->aiRand, 2) == 0) {
                            *slot = i;
                            return TRUE;
                        }
                    } else if (effectiveness < TYPE_EFFECTIVENESS_NORMAL) {
                        if (MATH_Rand32(&client->aiRand, 3) == 0) {
                            *slot = i;
                            return TRUE;
                        }
                    }
                }
            }
        }
    }
    return FALSE;
}

static BOOL CheckMonsForTypeAbsorbingAbility(BattleClient *client, u16 ability, u8 *slot) {
    u32 numberMons = GetNumberMonsInParty(client->party);
    u32 i;
    for (i = GetNumberMonsOnField(BattleSetup_GetBattleStyle(client->mainModule), client->numberCoverPosition);
         i < numberMons; i++) {
        if (!IsAISwitchReserved(client, i)) {
            BattleMon *candidate = GetBattleMonFromParty(client->party, i);
            if (!IsFainted(candidate) && ability == GetBattleMonStat(candidate, BATTLEMON_EFFECTIVE_ABILITY)) {
                *slot = i;
                return TRUE;
            }
        }
    }
    return FALSE;
}

static BOOL CheckIfMonToSwitchToWithSEMove(BattleClient *client, BattleMon *target, s32 minEffectiveness) {
    u32 numberMons = GetNumberMonsInParty(client->party);
    u32 i;
    for (i = GetNumberMonsOnField(BattleSetup_GetBattleStyle(client->mainModule), client->numberCoverPosition);
         i < numberMons; i++) {
        if (!IsAISwitchReserved(client, i) &&
            DoesMonHaveSuperEffectiveMove(client, GetBattleMonFromParty(client->party, i), target, minEffectiveness)) {
            return TRUE;
        }
    }
    return FALSE;
}

static inline void SetReturnData(BattleClient *client, const void *data, u32 size) {
    client->returnData = data;
    client->returnDataSize = size;
}

// The party mon at an index; the index is wider than GetBattleMonFromParty's, which narrows it at each call
static inline BattleMon *GetPartyMonAt(BattleClient *client, u32 idx) {
    return GetBattleMonFromParty(client->party, idx);
}

// Finds a party mon in the back that takes at most maxEffect from moveType
static BOOL FindPartyMonResistingType(BattleClient *client, u8 moveType, s32 maxEffect, u8 *partyIdx) {
    u8 count = GetNumberMonsInParty(client->party);
    u32 i;
    BattleMon *mon;

    for (i = GetNumberMonsOnField(BattleSetup_GetBattleStyle(client->mainModule), client->numberCoverPosition);
         i < count; i++) {
        if (!IsAISwitchReserved(client, i)) {
            mon = GetBattleMonFromParty(client->party, i);
            if (CanPokemonBattle(mon) &&
                BattleCalculation_GetTypePairEffectiveness(moveType, GetPokemonType(mon)) <= maxEffect) {
                *partyIdx = i;
                return TRUE;
            }
        }
    }
    return FALSE;
}

static BOOL DoesMonHaveSuperEffectiveMove(BattleClient *client, BattleMon *attacker, BattleMon *defender,
                                          s32 minEffect) {
    PokemonTypePair types;
    u8 moveCount;
    u32 i;
    u16 move;

    if (!IsFainted(attacker)) {
        types = GetPokemonType(defender);
        moveCount = GetBattleMonMoveCount(attacker);
        for (i = 0; i < moveCount; i++) {
            move = MoveGetID(attacker, i);
            if (GetMovePP(attacker, i) != 0 && PML_MoveIsDamaging(move) &&
                !IsUnselectableMove(client, attacker, move, NULL) &&
                BattleCalculation_GetTypePairEffectiveness(PML_MoveGetType(move), types) >= minEffect) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

// Picks a rotation position to rotate to at random among the ones whose mon can fight, or 1 to stay
static u8 AIPickRotationPosition(BattleClient *client) {
    u8 positions[3];
    u32 count = 1;

    positions[0] = 1;
    if (!IsFainted(GetPartyMonAt(client, GetRotationInSlot(2)))) {
        positions[count++] = 2;
    }
    if (!IsFainted(GetPartyMonAt(client, GetRotationInSlot(3)))) {
        positions[count++] = 3;
    }
    if (count > 1) {
        return positions[MATH_Rand32(&client->aiRand, count)];
    }
    return 1;
}

static BOOL AISelectAction(BattleClient *client, s32 *seq) {
    u8 usableMoves[4];
    u8 partyIdx;
    u16 item;
    u8 rotatePosition;
    u8 partyPosition;
    u16 move;
    u8 moveIdx;
    u8 target;
    BattleStudioWork *debug;

    switch (*seq) {
    case AI_SELECT_SEQUENCE_WAIT_PLAYER:
        if (GetStudioMode(client->mainModule) == BTL_STUDIO_MODE_FILM) {
            if (BattleClient_GetSelectSequence() >= SELECT_ACTION_SEQUENCE_START_SELECT) {
                *seq = AI_SELECT_SEQUENCE_INIT;
            }
        } else {
            *seq = AI_SELECT_SEQUENCE_INIT;
        }
        break;
    case AI_SELECT_SEQUENCE_INIT:
        ClearAISwitchReserved(client);
        client->procActionIdx = 0;
        client->extraActionCount = 0;
        *seq = AI_SELECT_SEQUENCE_DECIDE;
        // fallthrough
    case AI_SELECT_SEQUENCE_DECIDE:
        if (client->procActionIdx >= client->numberCoverPosition) {
            break;
        }
        client->procMon = GetBattleMonFromParty(client->party, client->procActionIdx);
        client->procAction = &client->actions[client->procActionIdx];
        if (IsFainted(client->procMon)) {
            BattleAction_SetNull(client->procAction);
            *seq = AI_SELECT_SEQUENCE_NEXT;
            break;
        }
        if (AutoSelectAction(client, client->procMon, client->procAction)) {
            *seq = AI_SELECT_SEQUENCE_NEXT;
            break;
        }
        item = AICheckItemUse(client, client->procMon, client->party);
        if (item != 0) {
            BattleAction_SetItemParam(client->procAction, item, client->procActionIdx, 0);
            *seq = AI_SELECT_SEQUENCE_NEXT;
            break;
        }
        if (BattleSetup_GetBattleType(client->mainModule) != 0 &&
            AISwitchChecks(client, client->procMon, client->procActionIdx, &partyIdx)) {
            BattleAction_SetChangeParam(client->procAction, client->procActionIdx, partyIdx);
            *seq = AI_SELECT_SEQUENCE_NEXT;
            break;
        }
        if (BattleSetup_GetBattleStyle(client->mainModule) == BTL_STYLE_ROTATION) {
            rotatePosition = AIPickRotationPosition(client);
            if (rotatePosition != 1) {
                partyPosition = GetRotationInSlot(rotatePosition);
                BattleAction_SetRotationParam(client->procAction, rotatePosition);
                client->procMon = GetBattleMonFromParty(client->party, partyPosition);
                client->extraActionCount = 1;
                client->procAction++;
            }
        }
        if (CheckCondition(client->procMon, CONDITION_MOVE_LOCK)) {
            move = Condition_GetParam(GetConditionContinuationParam(client->procMon, CONDITION_MOVE_LOCK));
            BattleAction_SetFightParam(client->procAction, move,
                                       DecideMoveTargetAutoForClient(client->mainModule, client->pokemonCon,
                                                                     client->procMon, move, &client->aiRand));
            *seq = AI_SELECT_SEQUENCE_NEXT;
            break;
        }
        if (CheckForSelectableMove(client, client->procMon, client->procAction)) {
            *seq = AI_SELECT_SEQUENCE_NEXT;
        }
        GetBattleMonMoveCount(client->procMon);
        if (StoreSelectableMoveFlag(client, client->procMon, usableMoves) != MOVE_SLOT_NONE) {
            TrainerAI_Setup(client->aiVM, usableMoves,
                            MonIDToBattlePosition(client->mainModule, client->pokemonCon, GetMonID(client->procMon)));
            *seq = AI_SELECT_SEQUENCE_THINK;
            break;
        }
        SetStruggleAction(client->procAction, client, client->procMon);
        *seq = AI_SELECT_SEQUENCE_NEXT;
        break;
    case AI_SELECT_SEQUENCE_THINK:
        if (TrainerAI_Think(client->aiVM)) {
            break;
        }
        moveIdx = TrainerAI_GetChosenMove(client->aiVM);
        if (moveIdx != MOVE_SLOT_NONE) {
            target = TrainerAI_GetChosenTarget(client->aiVM);
            debug = GetStudioWork(client->mainModule);
            if (debug != NULL && debug->aiMoveIndex >= 0) {
                moveIdx = debug->aiMoveIndex;
            }
            BattleAction_SetFightParam(client->procAction, MoveGetID(client->procMon, moveIdx), target);
            *seq = AI_SELECT_SEQUENCE_NEXT;
            break;
        }
        BattleAction_SetEscape(client->procAction);
        *seq = AI_SELECT_SEQUENCE_NEXT;
        break;
    case AI_SELECT_SEQUENCE_NEXT:
        client->procActionIdx++;
        if (client->procActionIdx >= client->numberCoverPosition) {
            SetReturnData(client, client->actions,
                          (client->numberCoverPosition + client->extraActionCount) * sizeof(BattleAction));
            client->extraActionCount = 0;
            return TRUE;
        }
        *seq = AI_SELECT_SEQUENCE_DECIDE;
        break;
    }
    return FALSE;
}

static u8 GetNumberBattleReadyPartyMons(BattleClient *client, u8 *list) {
    u8 num;
    u8 count = GetNumberMonsInParty(client->party);
    u8 i = GetNumberMonsOnField(BattleSetup_GetBattleStyle(client->mainModule), client->numberCoverPosition);

    num = 0;
    for (; i < count; i++) {
        if (CanPokemonBattle(GetBattleMonFromParty(client->party, i))) {
            if (list != NULL) {
                list[num] = i;
            }
            num++;
        }
    }
    return num;
}

static void PickBestMonToSwitchInto(BattleClient *client, u8 *list, u8 count, BattleMon *defender) {
    u16 power[6];
    PokemonTypePair types;
    u8 i;
    BattleMon *mon;
    u8 moveCount;
    u8 j;
    u16 move;
    u8 moveType;
    u16 basePower;
    u16 tmpPower;
    u8 tmpIdx;

    types = GetPokemonType(defender);
    for (i = 0; i < count; i++) {
        power[i] = 0;
        mon = GetBattleMonFromParty(client->party, list[i]);
        if (!IsFainted(mon)) {
            moveCount = GetBattleMonMoveCount(mon);
            for (j = 0; j < moveCount; j++) {
                if (GetMovePP(mon, j) != 0) {
                    move = MoveGetID(mon, j);
                    if (PML_MoveIsDamaging(move)) {
                        moveType = PML_MoveGetType(move);
                        basePower = PML_MoveGetBasePower(move);
                        if (basePower < 10) {
                            basePower = 60;
                        }
                        switch (BattleCalculation_GetTypePairEffectiveness(moveType, types)) {
                        case TYPE_EFFECTIVENESS_QUADRUPLE:
                            basePower *= 4;
                            break;
                        case TYPE_EFFECTIVENESS_DOUBLE:
                            basePower *= 2;
                            break;
                        case TYPE_EFFECTIVENESS_HALF:
                            basePower /= 2;
                            break;
                        case TYPE_EFFECTIVENESS_QUARTER:
                            basePower /= 4;
                            break;
                        case TYPE_EFFECTIVENESS_IMMUNE:
                            basePower = 0;
                            break;
                        }
                        if (power[i] < basePower) {
                            power[i] = basePower;
                        }
                    }
                }
            }
        }
    }

    for (i = 0; i < count; i++) {
        for (j = i + 1; j < count; j++) {
            if (power[i] < power[j]) {
                tmpPower = power[i];
                power[i] = power[j];
                power[j] = tmpPower;
                tmpIdx = list[i];
                list[i] = list[j];
                list[j] = tmpIdx;
            }
        }
    }
}

static void BattleClient_SetupPokemonSelect(BattleClient *client, u8 mode, u8 count, BattleViewPokemonListCommand *cmd,
                                            BattleViewPokemonSelectParam *select) {
    PokemonListCommand_Init(cmd, client->party, count, mode);
    PokemonListCommand_SetCoverSlots(cmd, client->numberCoverPosition);
    PokemonSelect_Init(select, cmd);
}

static void BattleClient_SetSelectedChangeActions(BattleClient *client, const BattleViewPokemonSelectParam *select) {
    u8 i;

    for (i = 0; i < select->count; i++) {
        BattleAction_SetChangeParam(&client->actions[i], select->position[i], select->partyIndex[i]);
    }
    client->returnData = client->actions;
    client->returnDataSize = select->count * sizeof(BattleAction);
}

static void BattleClient_SetAutoChangeActions(BattleClient *client) {
    u8 start;
    u8 num = 0;
    u8 partyCount = GetNumberMonsInParty(client->party);
    u32 i;
    u32 j;
    u8 clientId;
    u8 idx;

    start = GetClientBenchStart(client->mainModule, client->clientId);
    for (i = 0; i < client->changePokemonCount; i++) {
        GetPositionClientAndIndex(client->mainModule, client->changePokemonPosition[i], &clientId, &idx);
        for (j = start; j < partyCount; j++) {
            if (!IsFainted(GetBattleMonFromParty(client->party, j))) {
                BattleAction_SetChangeParam(&client->actions[num++], idx, j);
                start = j + 1;
                break;
            }
        }
    }
    client->returnData = client->actions;
    client->returnDataSize = num * sizeof(BattleAction);
}

// Collects the positions in the server's request that belong to this client
static u8 CollectOwnChangePositions(BattleClient *client, u8 *positions) {
    const u8 *data;
    u8 size = BattleAdapter_GetRecvData(client->adapter, (const void **)&data);
    u32 i;
    u32 count;

    for (i = 0, count = 0; i < size; i++) {
        if (client->clientId == GetClientIDFromPosition(client->mainModule, data[i])) {
            positions[count++] = data[i];
        }
    }
    return count;
}

// The steps of BattleClient_PlayerConfirmUseNextPokemon: ask whether to send the next Pokemon out, then wait for the
// answer
enum {
    NEXT_POKEMON_SEQUENCE_ASK,
    NEXT_POKEMON_SEQUENCE_WAIT_ANSWER,
};

static BOOL BattleClient_PlayerConfirmUseNextPokemon(BattleClient *client, s32 *seq) {
    u32 result;
    u8 yes;

    switch (*seq) {
    case NEXT_POKEMON_SEQUENCE_ASK:
        BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_UI, 5);
        BattleView_StringParam_Setup(&client->stringParam2, BATTLE_VIEW_STRING_UI, 1);
        BattleViewCore_ShowYesNumber(client->viewCore, &client->stringParam, &client->stringParam2, 0);
        (*seq)++;
        break;
    case NEXT_POKEMON_SEQUENCE_WAIT_ANSWER:
        if (BattleViewCore_PollYesNumber(client->viewCore, &result)) {
            yes = FALSE;
            if (result != 0) {
                yes = TRUE;
            }
            client->yesNoResult = yes;
            client->returnData = &client->yesNoResult;
            client->returnDataSize = 1;
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static BOOL BattleClient_PlayerSelectChangePokemonFainted(BattleClient *client, s32 *seq) {
    return PlayerSelectChangePokemon(client, seq, BATTLE_PARTY_LIST_MODE_FAINTED);
}

static BOOL BattleClient_PlayerSelectChangePokemonMidTurn(BattleClient *client, s32 *seq) {
    return PlayerSelectChangePokemon(client, seq, BATTLE_PARTY_LIST_MODE_MID_TURN);
}

// The AI's choice of the mons to send out
static BOOL AISelectChangePokemon(BattleClient *client, s32 *seq) {
    u8 list[6];
    u8 idx;
    u8 clientId;
    u8 num;
    u8 count;
    u8 i;
    BattleMon *defender;
    u32 size;

    client->changePokemonCount = CollectOwnChangePositions(client, client->changePokemonPosition);
    if (client->changePokemonCount != 0) {
        num = GetNumberBattleReadyPartyMons(client, list);
        if (num != 0) {
            count = client->changePokemonCount;
            defender = PickRandomOpponent(client, client->changePokemonPosition[0]);
            if (defender != NULL) {
                PickBestMonToSwitchInto(client, list, num, defender);
            }
            if (count > num) {
                if (BattleSetup_GetBattleStyle(client->mainModule) == BTL_STYLE_ROTATION) {
                    size = RotateToLivingMon(client, client->actions);
                    if (size != 0) {
                        client->returnDataSize = size;
                        client->returnData = client->actions;
                        return TRUE;
                    }
                }
                count = num;
            }
            for (i = 0; i < count; i++) {
                GetPositionClientAndIndex(client->mainModule, client->changePokemonPosition[i], &clientId, &idx);
                BattleAction_SetChangeParam(&client->actions[i], idx, list[i]);
            }
            client->returnData = client->actions;
            client->returnDataSize = count * sizeof(BattleAction);
        } else {
            if (IsRotationFrontFainted(client)) {
                size = RotateToLivingMon(client, client->actions);
                if (size != 0) {
                    client->returnDataSize = size;
                    client->returnData = client->actions;
                    return TRUE;
                }
            }
            BattleAction_SetChangeDepleteParam(client->actions);
            client->returnData = client->actions;
            client->returnDataSize = sizeof(BattleAction);
        }
    } else {
        BattleAction_SetNull(client->actions);
        client->returnData = client->actions;
        client->returnDataSize = sizeof(BattleAction);
    }
    return TRUE;
}

static BOOL BattleClient_RecordPlaySelectChangePokemon(BattleClient *client, s32 *seq) {
    return RecordPlaySelectActionCore(client, seq, FALSE);
}

// The player's choice of the mons to send out
static BOOL PlayerSelectChangePokemon(BattleClient *client, s32 *seq, u8 mode) {
    u8 list[6];
    u8 clientId;
    u8 idx;
    u8 num;
    u8 count;
    BattleMon *mon;
    u32 size;

    switch (*seq) {
    case CHANGE_POKEMON_SEQUENCE_INIT:
        client->changePokemonCount = CollectOwnChangePositions(client, client->changePokemonPosition);
        if (client->changePokemonCount != 0) {
            num = GetNumberBattleReadyPartyMons(client, list);
            if (num != 0) {
                count = client->changePokemonCount;
                if (count > num) {
                    count = num;
                }
                if (IsRotationFrontFainted(client)) {
                    mon = GetBattleMonFromParty(client->party, 0);
                    if (num == 1 && IsFainted(mon)) {
                        BattleAction_SetChangeParam(&client->actions[0], 0, list[0]);
                        client->returnData = client->actions;
                        client->returnDataSize = sizeof(BattleAction);
                        *seq = CHANGE_POKEMON_SEQUENCE_SHOW_WAIT_MESSAGE;
                        break;
                    }
                }
                GetPositionClientAndIndex(client->mainModule, client->changePokemonPosition[0], &clientId, &idx);
                BattleClient_SetupPokemonSelect(client, mode, count, &client->pokemonListCommand,
                                                &client->pokemonSelect);
                BattleClientCommand_StartPokemonList(client->viewCore, &client->pokemonListCommand, idx, 0,
                                                     &client->pokemonSelect);
                BattleClient_StartCommandLimitTimer(client);
                *seq = CHANGE_POKEMON_SEQUENCE_SELECT;
            } else {
                if (IsRotationFrontFainted(client)) {
                    size = RotateToLivingMon(client, client->actions);
                    if (size != 0) {
                        client->returnDataSize = size;
                        client->returnData = client->actions;
                        *seq = CHANGE_POKEMON_SEQUENCE_SHOW_WAIT_MESSAGE;
                        break;
                    }
                }
                BattleAction_SetChangeDepleteParam(client->actions);
                client->returnData = client->actions;
                client->returnDataSize = sizeof(BattleAction);
                *seq = CHANGE_POKEMON_SEQUENCE_SHOW_WAIT_MESSAGE;
            }
        } else {
            BattleAction_SetNull(client->actions);
            client->returnData = client->actions;
            client->returnDataSize = sizeof(BattleAction);
            *seq = CHANGE_POKEMON_SEQUENCE_SHOW_WAIT_MESSAGE;
        }
        break;
    case CHANGE_POKEMON_SEQUENCE_SELECT:
        if (CheckIfOverCommandLimit(client)) {
            BattleClientCommand_QuitPokemonSelect(client->viewCore);
            *seq = CHANGE_POKEMON_SEQUENCE_QUIT_SELECT;
        } else if (BattleClientCommand_WaitPokemonSelect(client->viewCore)) {
            BattleClient_SetSelectedChangeActions(client, &client->pokemonSelect);
            *seq = CHANGE_POKEMON_SEQUENCE_HIDE_TIMER;
        }
        break;
    case CHANGE_POKEMON_SEQUENCE_QUIT_SELECT:
        if (BattleClientCommand_WaitPokemonSelect(client->viewCore)) {
            BattleClient_SetAutoChangeActions(client);
            *seq = CHANGE_POKEMON_SEQUENCE_HIDE_TIMER;
        }
        break;
    case CHANGE_POKEMON_SEQUENCE_HIDE_TIMER:
        BattleClient_HideCommandLimitTimer(client);
        *seq = CHANGE_POKEMON_SEQUENCE_SHOW_WAIT_MESSAGE;
        break;
    case CHANGE_POKEMON_SEQUENCE_SHOW_WAIT_MESSAGE:
        if (GetCommMode(client->mainModule)) {
            client->waitMessageShown = TRUE;
            BattleViewCore_StartWaitMessage(client->viewCore);
            *seq = CHANGE_POKEMON_SEQUENCE_WAIT_SHOWN;
        } else {
            *seq = CHANGE_POKEMON_SEQUENCE_END;
        }
        break;
    case CHANGE_POKEMON_SEQUENCE_WAIT_SHOWN:
        if (BattleViewCore_IsWaitMessageDone(client->viewCore)) {
            *seq = CHANGE_POKEMON_SEQUENCE_END;
        }
        break;
    case CHANGE_POKEMON_SEQUENCE_END:
        return TRUE;
    }
    return FALSE;
}

static BOOL IsRotationFrontFainted(BattleClient *client) {
    if (BattleSetup_GetBattleStyle(client->mainModule) == BTL_STYLE_ROTATION &&
        IsFainted(GetBattleMonFromParty(client->party, 0))) {
        return TRUE;
    }
    return FALSE;
}

// Rotates to the first position whose mon can fight, returning the action's size, or 0 when none can
static u32 RotateToLivingMon(BattleClient *client, BattleAction *action) {
    if (!IsFainted(GetPartyMonAt(client, GetRotationInSlot(2)))) {
        BattleAction_SetRotationParam(action, 2);
        return sizeof(BattleAction);
    }
    if (!IsFainted(GetPartyMonAt(client, GetRotationInSlot(3)))) {
        BattleAction_SetRotationParam(action, 3);
        return sizeof(BattleAction);
    }
    return 0;
}

static BOOL BattleClient_PlayerConfirmShiftSwitch(BattleClient *client, s32 *seq) {
    const u8 *data;
    u32 result;
    u8 partyIdx;

    switch (*seq) {
    case SHIFT_SWITCH_SEQUENCE_INIT:
        BattleAdapter_GetRecvData(client->adapter, (const void **)&data);
        if (*data != BATTLE_MONID_NONE) {
            BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_STD, 20);
            BattleView_StringParam_AddArg(&client->stringParam, 1);
            BattleView_StringParam_AddArg(&client->stringParam, *data);
            BattleView_StringParam_SetWait(&client->stringParam, 0xff);
            BattleViewCore_StartMessage(client->viewCore, &client->stringParam);
            *seq = SHIFT_SWITCH_SEQUENCE_ASK;
        } else {
            *seq = SHIFT_SWITCH_SEQUENCE_CANCEL;
        }
        break;
    case SHIFT_SWITCH_SEQUENCE_ASK:
        BattleViewCore_WaitMessage(client->viewCore);
        if (BattleViewCore_IsMessageJustDone(client->viewCore)) {
            BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_UI, 6);
            BattleView_StringParam_Setup(&client->stringParam2, BATTLE_VIEW_STRING_UI, 7);
            BattleViewCore_ShowYesNumber(client->viewCore, &client->stringParam, &client->stringParam2, 1);
            *seq = SHIFT_SWITCH_SEQUENCE_ANSWER;
        }
        break;
    case SHIFT_SWITCH_SEQUENCE_ANSWER:
        if (BattleViewCore_WaitMessage(client->viewCore) && BattleViewCore_PollYesNumber(client->viewCore, &result)) {
            if (result == 0) {
                BattleClient_SetupPokemonSelect(client, BATTLE_PARTY_LIST_MODE_SELECT, 1, &client->pokemonListCommand,
                                                &client->pokemonSelect);
                BattleClientCommand_StartPokemonList(client->viewCore, &client->pokemonListCommand, 0, 0,
                                                     &client->pokemonSelect);
                *seq = SHIFT_SWITCH_SEQUENCE_SELECT;
            } else {
                *seq = SHIFT_SWITCH_SEQUENCE_CANCEL;
            }
        }
        break;
    case SHIFT_SWITCH_SEQUENCE_SELECT:
        if (BattleClientCommand_WaitPokemonSelect(client->viewCore)) {
            if (!PokemonSelect_IsSelecting(&client->pokemonSelect) &&
                (partyIdx = PokemonSelect_GetLast(&client->pokemonSelect)) != 0 && partyIdx < 6) {
                BattleAction_SetChangeParam(client->actions, 0, partyIdx);
                *seq = SHIFT_SWITCH_SEQUENCE_RETURN;
            } else {
                *seq = SHIFT_SWITCH_SEQUENCE_CANCEL;
            }
        }
        break;
    case SHIFT_SWITCH_SEQUENCE_CANCEL:
        BattleAction_SetNull(client->actions);
        *seq = SHIFT_SWITCH_SEQUENCE_RETURN;
        // fallthrough
    case SHIFT_SWITCH_SEQUENCE_RETURN:
        client->returnData = client->actions;
        client->returnDataSize = sizeof(BattleAction);
        return TRUE;
    }
    return FALSE;
}

static BOOL BattleClient_StoreRecordData(BattleClient *client, s32 *seq) {
    const void *data;
    u16 size = BattleAdapter_GetRecvData(client->adapter, &data);

    if (client->recorder != NULL) {
        BattleRecorder_AddData(client->recorder, data, size);
    }
    if (client->commandCheckServer != NULL) {
        BattleServer_ReadRecordActions(client->commandCheckServer, data, size);
        client->commandCheckRequest = BattleRecord_GetCommandCheckRequest(data);
    }
    return TRUE;
}

static BOOL BattleClient_RecordPlayExitCommBattle(BattleClient *client, s32 *seq) {
    if (client->viewCore != NULL) {
        return BattleClient_ExitCommBattle(client, seq);
    }
    return TRUE;
}

// The steps of BattleClient_ExitCommBattle: show how the battle ended, wait for the message, and on a defeat or a
// draw wait for the BGM to fade out
enum {
    EXIT_COMM_SEQUENCE_SHOW_RESULT,
    EXIT_COMM_SEQUENCE_WAIT_WINDOW_MESSAGE,
    EXIT_COMM_SEQUENCE_WAIT_OTHER_MESSAGE,
    EXIT_COMM_SEQUENCE_WAIT_BGM_FADE,
};

static BOOL BattleClient_ExitCommBattle(BattleClient *client, s32 *seq) {
    u32 name;
    u32 result;
    u8 isMulti;
    u16 msg;

    switch (*seq) {
    case EXIT_COMM_SEQUENCE_SHOW_RESULT:
        if (client->recordCanceled) {
            return TRUE;
        }
        name = GetPlayerOpponentClientID(client->mainModule, 0);
        result = GetBattleResultForClient(client);
        isMulti = IsMultiMode(client->mainModule);
        SetBattleResult(client->mainModule, result);
        switch (result) {
        case BATTLE_RESULT_VICTORY:
            msg = isMulti ? 0x31 : 0x30;
            break;
        case BATTLE_RESULT_DEFEAT:
            msg = isMulti ? 0x33 : 0x32;
            break;
        case BATTLE_RESULT_DRAW:
            msg = isMulti ? 0x35 : 0x34;
            break;
        default:
            return TRUE;
        }
        BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_STD, msg);
        BattleView_StringParam_AddArg(&client->stringParam, name);
        if (isMulti) {
            BattleView_StringParam_AddArg(&client->stringParam, GetPlayerOpponentClientID(client->mainModule, 1));
        }
        BattleViewCore_StartMessage(client->viewCore, &client->stringParam);
        if (result == BATTLE_RESULT_VICTORY) {
            GFL_SoundBGMPlay(GetWindowBGM(client->mainModule), 0xffff);
            (*seq)++;
        } else {
            GFL_SoundBGMFadeOut(30);
            *seq += 2;
        }
        break;
    case EXIT_COMM_SEQUENCE_WAIT_WINDOW_MESSAGE:
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            return TRUE;
        }
        break;
    case EXIT_COMM_SEQUENCE_WAIT_OTHER_MESSAGE:
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            (*seq)++;
        }
        break;
    case EXIT_COMM_SEQUENCE_WAIT_BGM_FADE:
        if (!GFL_SoundBGMIsFading()) {
            GFL_SoundBGMStopImmediate();
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The battle's result for this client's side: a result for the other side is flipped
static u32 GetBattleResultForClient(BattleClient *client) {
    const u16 *data;

    BattleAdapter_GetRecvData(client->adapter, (const void **)&data);
    switch (data[1]) {
    case BATTLE_RESULT_DEFEAT:
        if (!IsAllyClientID(data[0], client->clientId)) {
            return BATTLE_RESULT_VICTORY;
        }
        break;
    case BATTLE_RESULT_VICTORY:
        if (!IsAllyClientID(data[0], client->clientId)) {
            return BATTLE_RESULT_DEFEAT;
        }
        break;
    }
    return data[1];
}

static BOOL BattleClient_RecordPlayExitTrainerBattle(BattleClient *client, s32 *seq) {
    if (client->viewCore != NULL) {
        return BattleClient_ExitTrainerBattle(client, seq);
    }
    return TRUE;
}

static BOOL BattleClient_ExitTrainerBattle(BattleClient *client, s32 *seq) {
    u32 name1;
    u32 name2;
    u32 result;
    u32 value;
    BattleSetup *setup;
    BattleScriptedRules *rules;
    u32 score;

    switch (*seq) {
    case EXIT_TRAINER_SEQUENCE_INIT:
        if (GetStudioMode(client->mainModule) == BTL_STUDIO_MODE_NONE) {
            if (GetBattleResultForClient(client) == BATTLE_RESULT_VICTORY) {
                BattleViewEffect_PlayBgm(GetWindowBGM(client->mainModule));
                name1 = GetPlayerOpponentClientID(client->mainModule, 0);
                name2 = GetPlayerOpponentClientID(client->mainModule, 1);
                if (name1 == name2) {
                    BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_STD, 0x2c);
                    BattleView_StringParam_AddArg(&client->stringParam, name1);
                } else {
                    BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_STD, 0x2d);
                    BattleView_StringParam_AddArg(&client->stringParam, name1);
                    BattleView_StringParam_AddArg(&client->stringParam, name2);
                }
                BattleViewCore_StartMessage(client->viewCore, &client->stringParam);
                *seq = EXIT_TRAINER_SEQUENCE_TRAINER_1_IN;
            } else if (!BattleSetup_IsBattleType(client->mainModule, BATTLE_SETUP_FLAG_NO_BLACKOUT)) {
                name1 = GetPlayerClientID(client->mainModule);
                BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_STD, 0x36);
                BattleView_StringParam_AddArg(&client->stringParam, name1);
                BattleView_StringParam_AddArg(&client->stringParam, name1);
                BattleViewCore_StartMessage(client->viewCore, &client->stringParam);
                *seq = EXIT_TRAINER_SEQUENCE_LOSS_MONEY;
            } else {
                return TRUE;
            }
        } else if (GetStudioMode(client->mainModule) == BTL_STUDIO_MODE_PLAYBACK) {
            result = GetBattleResultForClient(client);
            StudioScore_SetTurnPoints(client, &client->studio.score);
            if (result == BATTLE_RESULT_VICTORY) {
                client->studio.seq = 0;
                client->turnCount = STUDIO_TURN_WINDOW;
            } else {
                client->studio.seq = 0;
                client->turnCount = STUDIO_TURN_LOSE;
            }
            *seq = EXIT_TRAINER_SEQUENCE_STUDIO_SCENE;
            Studio_PlayEndingBgm(client->mainModule);
        } else if (GetStudioMode(client->mainModule) == BTL_STUDIO_MODE_FILM) {
            StudioScore_SetTurnPoints(client, &client->studio.score);
            client->studio.seq = 0;
            *seq = EXIT_TRAINER_SEQUENCE_STUDIO_RESULT;
        }
        break;
    case EXIT_TRAINER_SEQUENCE_TRAINER_1_IN:
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            BattleViewEffect_SetTrainer(
                GetClientTrainerClass(client->mainModule, GetPlayerOpponentClientID(client->mainModule, 0)), 9, 0, 0,
                0);
            BattleViewMultiCellSprite_SetAnimation(BattleViewEffect_GetMultiCellSprite(), 9, 1);
            BattleViewEffect_Start(BATTLE_VIEW_EFFECT_TRAINER_SLIDE_IN);
            *seq = EXIT_TRAINER_SEQUENCE_TRAINER_1_MESSAGE;
        }
        break;
    case EXIT_TRAINER_SEQUENCE_TRAINER_1_MESSAGE:
        if (!BattleViewEffect_IsBusy()) {
            BattleViewCore_StartMessageTrainer(
                client->viewCore,
                GetClientTrainerID(client->mainModule, GetPlayerOpponentClientID(client->mainModule, 0)), 1);
            *seq = EXIT_TRAINER_SEQUENCE_WAIT_TRAINER_1_MESSAGE;
        }
        break;
    case EXIT_TRAINER_SEQUENCE_WAIT_TRAINER_1_MESSAGE:
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            name1 = GetPlayerOpponentClientID(client->mainModule, 0);
            if (name1 != GetPlayerOpponentClientID(client->mainModule, 1)) {
                BattleViewEffect_Start(BATTLE_VIEW_EFFECT_TRAINER_SLIDE_OUT);
                *seq = EXIT_TRAINER_SEQUENCE_TRAINER_2_IN;
            } else {
                *seq = EXIT_TRAINER_SEQUENCE_PRIZE_MONEY;
            }
        }
        break;
    case EXIT_TRAINER_SEQUENCE_TRAINER_2_IN:
        if (!BattleViewEffect_IsBusy()) {
            BattleViewEffect_SetTrainer(
                GetClientTrainerClass(client->mainModule, GetPlayerOpponentClientID(client->mainModule, 1)), 9, 0, 0,
                0);
            BattleViewMultiCellSprite_SetAnimation(BattleViewEffect_GetMultiCellSprite(), 9, 1);
            BattleViewEffect_Start(BATTLE_VIEW_EFFECT_TRAINER_SLIDE_IN);
            *seq = EXIT_TRAINER_SEQUENCE_TRAINER_2_MESSAGE;
        }
        break;
    case EXIT_TRAINER_SEQUENCE_TRAINER_2_MESSAGE:
        if (!BattleViewEffect_IsBusy()) {
            BattleViewCore_StartMessageTrainer(
                client->viewCore,
                GetClientTrainerID(client->mainModule, GetPlayerOpponentClientID(client->mainModule, 1)), 1);
            *seq = EXIT_TRAINER_SEQUENCE_WAIT_TRAINER_2_MESSAGE;
        }
        break;
    case EXIT_TRAINER_SEQUENCE_WAIT_TRAINER_2_MESSAGE:
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            *seq = EXIT_TRAINER_SEQUENCE_PRIZE_MONEY;
        }
        break;
    case EXIT_TRAINER_SEQUENCE_PRIZE_MONEY:
        value = FixPrizeMoney(client->mainModule);
        if (value != 0) {
            name1 = GetPlayerClientID(client->mainModule);
            BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_STD, 0x3a);
            BattleView_StringParam_AddArg(&client->stringParam, name1);
            BattleView_StringParam_AddArg(&client->stringParam, value);
            BattleViewCore_StartMessage(client->viewCore, &client->stringParam);
        }
        if (!GetBonusMoney(client->mainModule)) {
            *seq = EXIT_TRAINER_SEQUENCE_END;
        } else {
            *seq = EXIT_TRAINER_SEQUENCE_BONUS_MONEY;
        }
        break;
    case EXIT_TRAINER_SEQUENCE_BONUS_MONEY:
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            value = GetBonusMoney(client->mainModule);
            if (value != 0) {
                name1 = GetPlayerClientID(client->mainModule);
                BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_STD, 0x3b);
                BattleView_StringParam_AddArg(&client->stringParam, name1);
                BattleView_StringParam_AddArg(&client->stringParam, value);
                BattleViewCore_StartMessage(client->viewCore, &client->stringParam);
            }
            *seq = EXIT_TRAINER_SEQUENCE_END;
        }
        break;
    case EXIT_TRAINER_SEQUENCE_LOSS_MONEY:
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            value = CalculationLossMoney(client->mainModule);
            if (value != 0) {
                BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_STD, 0x38);
                BattleView_StringParam_AddArg(&client->stringParam, client->clientId);
                BattleView_StringParam_AddArg(&client->stringParam, value);
                BattleViewCore_StartMessage(client->viewCore, &client->stringParam);
            }
            *seq = EXIT_TRAINER_SEQUENCE_LOSE_MESSAGE;
        }
        break;
    case EXIT_TRAINER_SEQUENCE_LOSE_MESSAGE:
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_STD, 0x39);
            BattleView_StringParam_AddArg(&client->stringParam, client->clientId);
            BattleViewCore_StartMessage(client->viewCore, &client->stringParam);
            *seq = EXIT_TRAINER_SEQUENCE_END;
        }
        break;
    case EXIT_TRAINER_SEQUENCE_STUDIO_SCENE:
        if (Studio_PlayScene(client)) {
            setup = GetBattleSetup(client->mainModule);
            setup->studioScore = StudioScore_CalculationTotal(client, &client->studio.score);
            return TRUE;
        }
        break;
    case EXIT_TRAINER_SEQUENCE_STUDIO_RESULT:
        if (Studio_ShowResult(client)) {
            setup = GetBattleSetup(client->mainModule);
            rules = GetStudioRules(client->mainModule);
            score = Studio_FindScene(rules, &client->studio, client->turnCount,
                                     GetScriptedRulesOutcome(client->mainModule));
            Studio_ScoreEndScene(client, rules, score);
            Studio_DecideEnding(client, rules, score);
            setup->studioScore = StudioScore_CalculationTotal(client, &client->studio.score);
            return TRUE;
        }
        break;
    case EXIT_TRAINER_SEQUENCE_END:
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            return TRUE;
        }
        break;
    default:
        return TRUE;
    }
    return FALSE;
}

static BOOL BattleClient_RecordPlayExitFacilityBattle(BattleClient *client, s32 *seq) {
    if (client->viewCore != NULL) {
        return BattleClient_ExitFacilityBattle(client, seq);
    }
    return TRUE;
}

// The steps of BattleClient_ExitFacilityBattle: bring each opponent on with their win or lose message
enum {
    EXIT_FACILITY_SEQUENCE_FIRST_TRAINER,
    EXIT_FACILITY_SEQUENCE_FIRST_MESSAGE,
    EXIT_FACILITY_SEQUENCE_WAIT_FIRST_MESSAGE,
    EXIT_FACILITY_SEQUENCE_SECOND_TRAINER,
    EXIT_FACILITY_SEQUENCE_SECOND_MESSAGE,
    EXIT_FACILITY_SEQUENCE_WAIT_SECOND_MESSAGE,
};

static BOOL BattleClient_ExitFacilityBattle(BattleClient *client, s32 *seq) {
    u32 result;

    switch (*seq) {
    case EXIT_FACILITY_SEQUENCE_FIRST_TRAINER:
        if (client->recordCanceled) {
            return TRUE;
        }
        result = GetBattleResultForClient(client);
        SetBattleResult(client->mainModule, result);
        if (result == BATTLE_RESULT_VICTORY) {
            BattleViewEffect_PlayBgm(GetWindowBGM(client->mainModule));
        }
        if (result <= BATTLE_RESULT_VICTORY) {
            BattleViewEffect_SetTrainer(
                GetClientTrainerClass(client->mainModule, GetPlayerOpponentClientID(client->mainModule, 0)), 9, 0, 0,
                0);
            BattleViewMultiCellSprite_SetAnimation(BattleViewEffect_GetMultiCellSprite(), 9, 1);
            BattleViewEffect_Start(BATTLE_VIEW_EFFECT_TRAINER_SLIDE_IN);
            ShowTrainerWinLoseMessage(client, result, 0);
            *seq = EXIT_FACILITY_SEQUENCE_FIRST_MESSAGE;
            break;
        }
        return TRUE;
    case EXIT_FACILITY_SEQUENCE_FIRST_MESSAGE:
        if (!BattleViewEffect_IsBusy()) {
            BattleViewCore_StartMadeMessage(client->viewCore);
            *seq = EXIT_FACILITY_SEQUENCE_WAIT_FIRST_MESSAGE;
        }
        break;
    case EXIT_FACILITY_SEQUENCE_WAIT_FIRST_MESSAGE:
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            if (GetPlayerOpponentClientID(client->mainModule, 0) == GetPlayerOpponentClientID(client->mainModule, 1)) {
                return TRUE;
            }
            BattleViewEffect_Start(BATTLE_VIEW_EFFECT_TRAINER_SLIDE_OUT);
            *seq = EXIT_FACILITY_SEQUENCE_SECOND_TRAINER;
        }
        break;
    case EXIT_FACILITY_SEQUENCE_SECOND_TRAINER:
        if (!BattleViewEffect_IsBusy()) {
            result = GetBattleResultForClient(client);
            BattleViewEffect_SetTrainer(
                GetClientTrainerClass(client->mainModule, GetPlayerOpponentClientID(client->mainModule, 1)), 9, 0, 0,
                0);
            BattleViewMultiCellSprite_SetAnimation(BattleViewEffect_GetMultiCellSprite(), 9, 1);
            BattleViewEffect_Start(BATTLE_VIEW_EFFECT_TRAINER_SLIDE_IN);
            ShowTrainerWinLoseMessage(client, result, 1);
            *seq = EXIT_FACILITY_SEQUENCE_SECOND_MESSAGE;
        }
        break;
    case EXIT_FACILITY_SEQUENCE_SECOND_MESSAGE:
        if (!BattleViewEffect_IsBusy()) {
            BattleViewCore_StartMadeMessage(client->viewCore);
            *seq = EXIT_FACILITY_SEQUENCE_WAIT_SECOND_MESSAGE;
        }
        break;
    case EXIT_FACILITY_SEQUENCE_WAIT_SECOND_MESSAGE:
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// Shows a trainer's win or lose message: their easy chat sentence if they have one, else their trainer data's message
static void ShowTrainerWinLoseMessage(BattleClient *client, u32 result, u8 which) {
    u8 clientId = GetPlayerOpponentClientID(client->mainModule, which);
    const EasyChatData *sentence = GetClientTrainerMessage(client->mainModule, clientId, result);
    StringBuf *str;
    u16 trainerId;

    if (sentence != NULL && EasyChatData_IsNotEmpty(sentence)) {
        str = EasyChatData_ToString(sentence, HEAPID_TAIL(client->heapId));
        BattleViewCore_CopyMessageString(client->viewCore, str);
        GFL_StringBufFree(str);
    } else {
        trainerId = GetClientTrainerID(client->mainModule, clientId);
        if (trainerId != 0) {
            BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_TRAINER_WIN_LOSE, 0);
            BattleView_StringParam_AddArg(&client->stringParam, trainerId);
            BattleView_StringParam_AddArg(&client->stringParam, result);
            BattleViewCore_MakeMessage(client->viewCore, &client->stringParam);
        }
    }
}

// The steps of BattleClient_ExitWildBattleWin: show the bonus money, then wait for its message
enum {
    WILD_WIN_SEQUENCE_BONUS_MONEY,
    WILD_WINDOW_SEQUENCE_WAIT_MESSAGE,
};

static BOOL BattleClient_ExitWildBattleWin(BattleClient *client, s32 *seq) {
    u32 value;
    u8 playerId;

    switch (*seq) {
    case WILD_WIN_SEQUENCE_BONUS_MONEY:
        if (!BattleSetup_IsBattleType(client->mainModule, BATTLE_SETUP_FLAG_200)) {
            value = GetBonusMoney(client->mainModule);
            if (value != 0) {
                playerId = GetPlayerClientID(client->mainModule);
                BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_STD, 0x3b);
                BattleView_StringParam_AddArg(&client->stringParam, playerId);
                BattleView_StringParam_AddArg(&client->stringParam, value);
                BattleViewCore_StartMessage(client->viewCore, &client->stringParam);
            }
        }
        (*seq)++;
        // fallthrough
    case WILD_WINDOW_SEQUENCE_WAIT_MESSAGE:
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The steps of BattleClient_ExitWildBattleLose: show that the player lost, the money it cost and the blackout,
// then wait for the last message
enum {
    WILD_LOSE_SEQUENCE_LOSE_MESSAGE,
    WILD_LOSE_SEQUENCE_MONEY_MESSAGE,
    WILD_LOSE_SEQUENCE_BLACKOUT_MESSAGE,
    WILD_LOSE_SEQUENCE_WAIT_MESSAGE,
};

static BOOL BattleClient_ExitWildBattleLose(BattleClient *client, s32 *seq) {
    u32 value;

    switch (*seq) {
    case WILD_LOSE_SEQUENCE_LOSE_MESSAGE:
        BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_STD, 0x36);
        BattleView_StringParam_AddArg(&client->stringParam, client->clientId);
        BattleViewCore_StartMessage(client->viewCore, &client->stringParam);
        (*seq)++;
        break;
    case WILD_LOSE_SEQUENCE_MONEY_MESSAGE:
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            value = CalculationLossMoney(client->mainModule);
            if (value != 0) {
                BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_STD, 0x37);
                BattleView_StringParam_AddArg(&client->stringParam, client->clientId);
                BattleView_StringParam_AddArg(&client->stringParam, value);
                BattleViewCore_StartMessage(client->viewCore, &client->stringParam);
            }
            (*seq)++;
        }
        break;
    case WILD_LOSE_SEQUENCE_BLACKOUT_MESSAGE:
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_STD, 0x39);
            BattleView_StringParam_AddArg(&client->stringParam, client->clientId);
            BattleViewCore_StartMessage(client->viewCore, &client->stringParam);
            (*seq)++;
        }
        break;
    case WILD_LOSE_SEQUENCE_WAIT_MESSAGE:
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            (*seq)++;
        }
        break;
    default:
        return TRUE;
    }
    return FALSE;
}

// A server command and the handler that plays it
typedef struct {
    u32 cmd;
    BattleClientServerCommandProc proc;
} BattleClientServerCommandEntry;

// This part's functions

// The handlers of the server's commands
static const BattleClientServerCommandEntry sServerCommandTable[] = {
    { SC_MESSAGE_STD, BattleClient_ScMessageStd },
    { SC_MESSAGE_STD_SE, BattleClient_ScMessageStdSE },
    { SC_MESSAGE_SET, BattleClient_ScMessageSet },
    { SC_MESSAGE_SET_SE, BattleClient_ScMessageSetSE },
    { SC_MOVE_MESSAGE, BattleClient_ScMoveMessage },
    { SC_MOVE_ANIM, BattleClient_ScMoveAnim },
    { SC_SET_MON_VISIBLE, BattleClient_ScSetMonVisible },
    { SC_DAMAGE, BattleClient_ScDamage },
    { SC_DAMAGE_PLURAL, BattleClient_ScDamagePlural },
    { SC_ONE_HIT_KO, BattleClient_ScOneHitKO },
    { SC_SET_GAUGE_STATUS, BattleClient_ScSetGaugeStatus },
    { SC_CONFUSION_DAMAGE, BattleClient_ScConfusionDamage },
    { SC_FAINT, BattleClient_ScFaint },
    { SC_SHOW_MON, BattleClient_ScShowMon },
    { SC_RECALL_MESSAGE, BattleClient_ScRecallMessage },
    { SC_RECALL, BattleClient_ScRecall },
    { SC_SEND_OUT, BattleClient_ScSendOut },
    { SC_STAT_UP_EFFECT, BattleClient_ScStatUpEffect },
    { SC_STAT_DOWN_EFFECT, BattleClient_ScStatDownEffect },
    { SC_ADD_EVS, BattleClient_ScAddEVs },
    { SC_WEATHER_START, BattleClient_ScWeatherStart },
    { SC_WEATHER_END, BattleClient_ScWeatherEnd },
    { SC_UPDATE_HP_GAUGE, BattleClient_ScUpdateHpGauge },
    { SC_USE_HELD_ITEM, BattleClient_ScUseHeldItem },
    { SC_ABILITY_POPUP_IN, BattleClient_ScAbilityPopupIn },
    { SC_ABILITY_POPUP_OUT, BattleClient_ScAbilityPopupOut },
    { SC_OP_SUBTRACT_HP, BattleClient_ScOpSubtractHp },
    { SC_OP_ADD_HP, BattleClient_ScOpAddHp },
    { SC_OP_ZERO_HP, BattleClient_ScOpZeroHp },
    { SC_OP_SUBTRACT_PP, BattleClient_ScOpSubtractPP },
    { SC_OP_SUBTRACT_ORIGINAL_PP, BattleClient_ScOpSubtractOriginalPP },
    { SC_OP_SET_MOVE_USED, BattleClient_ScOpSetMoveUsed },
    { SC_OP_ADD_PP, BattleClient_ScOpAddPP },
    { SC_OP_ADD_ORIGINAL_PP, BattleClient_ScOpAddOriginalPP },
    { SC_OP_RAISE_STAT_STAGE, BattleClient_ScOpRaiseStatStage },
    { SC_OP_LOWER_STAT_STAGE, BattleClient_ScOpLowerStatStage },
    { SC_OP_SET_STAT_STAGES, BattleClient_ScOpSetStatStages },
    { SC_OP_RECOVER_STAT_STAGES, BattleClient_ScOpRecoverStatStages },
    { SC_OP_RESET_STAT_STAGES, BattleClient_ScOpResetStatStages },
    { SC_OP_ADD_CRIT_STAGE, BattleClient_ScOpAddCritStage },
    { SC_OP_SET_CONDITION, BattleClient_ScOpSetCondition },
    { SC_OP_CURE_CONDITION, BattleClient_ScOpCureCondition },
    { SC_OP_CURE_MOVE_CONDITION, BattleClient_ScOpCureMoveCondition },
    { SC_OP_SEND_IN, BattleClient_ScOpSendIn },
    { SC_OP_SET_BASE_STAT, BattleClient_ScOpSetBaseStat },
    { SC_OP_SET_WEIGHT, BattleClient_ScOpSetWeight },
    { SC_OP_CHANGE_TYPE, BattleClient_ScOpChangeType },
    { SC_OP_CONDITION_TURN_CHECK, BattleClient_ScOpConditionTurnCheck },
    { SC_OP_CONSUME_ITEM, BattleClient_ScOpConsumeItem },
    { SC_OP_UPDATE_USED_MOVE, BattleClient_ScOpUpdateUsedMove },
    { SC_OP_SET_CONDITION_FLAG, BattleClient_ScOpSetConditionFlag },
    { SC_OP_CLEAR_CONDITION_FLAG, BattleClient_ScOpClearConditionFlag },
    { SC_OP_SET_TURN_FLAG, BattleClient_ScOpSetTurnFlag },
    { SC_OP_CLEAR_TURN_FLAG, BattleClient_ScOpClearTurnFlag },
    { SC_OP_CHANGE_ABILITY, BattleClient_ScOpChangeAbility },
    { SC_OP_SET_ITEM, BattleClient_ScOpSetItem },
    { SC_OP_UPDATE_MOVE, BattleClient_ScOpUpdateMove },
    { SC_OP_CLEAR_FOR_SWITCH, BattleClient_ScOpClearForSwitch },
    { SC_OP_ADD_FIELD_EFFECT, BattleClient_ScOpAddFieldEffect },
    { SC_OP_ADD_FIELD_EFFECT_DEPEND_MON, BattleClient_ScOpAddFieldEffectDependMon },
    { SC_OP_REMOVE_FIELD_EFFECT_DEPEND_MON, BattleClient_ScOpRemoveFieldEffectDependMon },
    { SC_OP_REMOVE_FIELD_EFFECT, BattleClient_ScOpRemoveFieldEffect },
    { SC_OP_SET_COUNTER, BattleClient_ScOpSetCounter },
    { SC_OP_BATON_PASS, BattleClient_ScOpBatonPass },
    { SC_OP_CREATE_SUBSTITUTE, BattleClient_ScOpCreateSubstitute },
    { SC_OP_DELETE_SUBSTITUTE, BattleClient_ScOpDeleteSubstitute },
    { SC_OP_ADD_SHOOTER_ENERGY, BattleClient_ScOpAddShooterEnergy },
    { SC_OP_SETUP_ILLUSION, BattleClient_ScOpSetupIllusion },
    { SC_OP_CLEAR_CONSUMED_ITEM, BattleClient_ScOpClearConsumedItem },
    { SC_OP_CURE_MON_DEPENDENT_CONDITIONS, BattleClient_ScOpCureMonDependentConditions },
    { SC_OP_ADD_DAMAGE_RECORD, BattleClient_ScOpAddDamageRecord },
    { SC_OP_TURN_CHECK, BattleClient_ScOpTurnCheck },
    { SC_OP_FIELD_TURN_CHECK, BattleClient_ScOpFieldTurnCheck },
    { SC_FAINT_HP_GAUGE, BattleClient_ScFaintHpGauge },
    { SC_SWAP_POSITION, BattleClient_ScSwapPosition },
    { SC_EXP_GAIN, BattleClient_ScExpGain },
    { SC_BALL_THROW, BattleClient_ScBallThrow },
    { SC_BALL_THROW_TRAINER, BattleClient_ScBallThrowTrainer },
    { SC_ROTATION, BattleClient_ScRotation },
    { SC_CHANGE_ABILITY, BattleClient_ScChangeAbility },
    { SC_SWAP_ABILITY, BattleClient_ScSwapAbility },
    { SC_ILLUSION_BREAK, BattleClient_ScIllusionBreak },
    { SC_EFFECT, BattleClient_ScEffect },
    { SC_EFFECT_BY_POSITION, BattleClient_ScEffectByPosition },
    { SC_EFFECT_BETWEEN_POSITION, BattleClient_ScEffectBetweenPosition },
    { SC_CHANGE_FORM, BattleClient_ScChangeForm },
    { SC_MOVE_TO_CENTER, BattleClient_ScMoveToCenter },
    { SC_SUBSTITUTE_CREATE, BattleClient_ScSubstituteCreate },
    { SC_SUBSTITUTE_DELETE, BattleClient_ScSubstituteDelete },
    { SC_TRANSFORM, BattleClient_ScTransform },
    { SC_DAMAGE_EFFECT, BattleClient_ScDamageEffect },
    { SC_PLAY_BGM, BattleClient_ScPlayBgm },
    { SC_HIDE_MESSAGE_WINDOW, BattleClient_ScHideMessageWindow },
};

// The message and sound effect of each weather's start
static const struct {
    u16 msg;
    u16 se;
} sWeatherStartTable[] = {
    { 0x54, 0x26b }, { 0x54, 0x26b }, { 0x55, 0x268 }, { 0x57, 0x269 }, { 0x56, 0x26a },
};

// The effort values that the effort value command raises, in its arguments' order
// The steps of BattleClient_ShowTimeUpMessage: show the timeout, then wait for its message and end
enum {
    TIME_UP_SEQUENCE_SHOW_MESSAGE,
    TIME_UP_SEQUENCE_WAIT_MESSAGE,
    TIME_UP_SEQUENCE_END,
};

static BOOL BattleClient_ShowTimeUpMessage(BattleClient *client, s32 *seq) {
    switch (*seq) {
    case TIME_UP_SEQUENCE_SHOW_MESSAGE:
        BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_STD, 0xb7);
        BattleViewCore_StartMessage(client->viewCore, &client->stringParam);
        (*seq)++;
        break;
    case TIME_UP_SEQUENCE_WAIT_MESSAGE:
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            (*seq)++;
        }
        break;
    case TIME_UP_SEQUENCE_END:
        return TRUE;
    }
    return FALSE;
}

static BOOL BattleClient_RecordPlayServerCommandLoop(BattleClient *client, s32 *seq) {
    if (client->viewCore != NULL) {
        return BattleClient_ServerCommandLoop(client, seq);
    }
    return TRUE;
}

static BOOL BattleClient_ServerCommandLoop(BattleClient *client, s32 *seq) {
    while (TRUE) {
        switch (*seq) {
        case SERVER_COMMAND_SEQUENCE_RECV: {
            const void *data;
            u32 size;

            size = BattleAdapter_GetRecvData(client->adapter, &data);
            if (client->commandCheckServer != NULL && client->commandCheckRequest && client->commandCheckEnable) {
                if (BattleServer_CheckCommandMismatch(client->commandCheckServer, client->commandCheckRequest, data,
                                                      size)) {
                    SetCommandCheckError(client->mainModule);
                    client->commandCheckEnable = FALSE;
                }
                client->commandCheckRequest = 0;
            }
            BattleServerCommandQueue_Setup(client->commandQueue, data, size);
            if (client->waitMessageShown) {
                client->waitMessageShown = FALSE;
                BattleViewCore_EndWaitMessage(client->viewCore);
            }
            (*seq)++;
        }
        case SERVER_COMMAND_SEQUENCE_CHECK:
            if (BattleServerCommandQueue_IsEmpty(client->commandQueue)) {
                *seq = SERVER_COMMAND_SEQUENCE_END;
                return TRUE;
            }
            if (RecordPlayer_IsQuitDone(&client->recordPlayer)) {
                return TRUE;
            }
            (*seq)++;
        case SERVER_COMMAND_SEQUENCE_READ: {
            u32 i;

            client->serverCommand = BattleServerCommandQueue_Read(client->commandQueue, client->commandArgs);
            if (client->serverCommand == SC_NONE) {
                return TRUE;
            }
            for (i = 0; i < NELEMS(sServerCommandTable); i++) {
                if (client->serverCommand == sServerCommandTable[i].cmd) {
                    break;
                }
            }
            if (i == NELEMS(sServerCommandTable)) {
                *seq = SERVER_COMMAND_SEQUENCE_CHECK;
                continue;
            }
            client->serverCommandProc = sServerCommandTable[i].proc;
            client->serverCommandSequence = 0;
            (*seq)++;
        }
        case SERVER_COMMAND_SEQUENCE_RUN:
            if (client->serverCommandProc(client, &client->serverCommandSequence, client->commandArgs)) {
                *seq = SERVER_COMMAND_SEQUENCE_CHECK;
                continue;
            }
            break;
        case SERVER_COMMAND_SEQUENCE_END:
            return TRUE;
        }
        return FALSE;
    }
}

// The steps of BattleClient_ScRecallMessage: show the recall message, then wait for it
enum {
    RECALL_MESSAGE_SEQUENCE_START,
    RECALL_MESSAGE_SEQUENCE_WAIT,
};

static BOOL BattleClient_ScRecallMessage(BattleClient *client, s32 *seq, const u32 *args) {
    BOOL withName;

    switch (*seq) {
    case RECALL_MESSAGE_SEQUENCE_START:
        BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_STD,
                                     BattleClient_GetRecallMessage(client, args[0], &withName));
        if (withName) {
            BattleView_StringParam_AddArg(&client->stringParam, args[0]);
        }
        BattleView_StringParam_AddArg(&client->stringParam, args[1]);
        BattleViewCore_StartMessage(client->viewCore, &client->stringParam);
        (*seq)++;
        break;
    case RECALL_MESSAGE_SEQUENCE_WAIT:
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static u16 BattleClient_GetRecallMessage(BattleClient *client, u8 clientId, BOOL *withName) {
    if (clientId == client->clientId) {
        *withName = FALSE;
        if (BattleSetup_GetBattleStyle(client->mainModule) == 0 && !GetCommMode(client->mainModule)) {
            u32 ratio = BattleClient_GetFrontMonHpLossRatio(client);

            if (ratio >= 75) {
                return 0x1d;
            }
            if (ratio > 50) {
                return 0x1c;
            }
            if (ratio > 25) {
                return 0x1b;
            }
            if (ratio != 0) {
                return 0x1a;
            }
            return 0x19;
        }
        return 0x1a;
    } else {
        *withName = TRUE;
        if (IsClientNPCTrainer(client->mainModule, clientId)) {
            return 0x1e;
        }
        return 0x1f;
    }
}

// The steps of BattleClient_ScRecall: start the switch-out, then wait for it
enum {
    RECALL_SEQUENCE_START,
    RECALL_SEQUENCE_WAIT,
};

static BOOL BattleClient_ScRecall(BattleClient *client, s32 *seq, const u32 *args) {
    switch (*seq) {
    case RECALL_SEQUENCE_START:
        BattleViewCore_StartSwitchOut(client->viewCore, BattlePositionToViewPosition(client->mainModule, args[0]),
                                      args[1]);
        (*seq)++;
        break;
    case RECALL_SEQUENCE_WAIT:
        if (BattleViewCore_WaitSwitchOut(client->viewCore)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The steps of BattleClient_ScSendOut: show the send-out message, wait for it, then start the switch-in and wait
// for it
enum {
    SEND_OUT_SEQUENCE_SHOW_MESSAGE,
    SEND_OUT_SEQUENCE_WAIT_MESSAGE,
    SEND_OUT_SEQUENCE_WAIT_SWITCH_IN,
};

static BOOL BattleClient_ScSendOut(BattleClient *client, s32 *seq, const u32 *args) {
    u8 clientId = args[0];
    u8 slot = args[1];
    u8 showMessage = args[3];

    switch (*seq) {
    case SEND_OUT_SEQUENCE_SHOW_MESSAGE:
        if (showMessage) {
            u8 monId = GetMonID(GetClientMonData(client->pokemonCon, clientId, slot));

            if (!AreClientsOnOppositeSides(client->mainModule, client->clientId, clientId)) {
                if (client->clientId == clientId) {
                    BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_STD,
                                                 BattleClient_GetPlayerSendOutMessage(client));
                    BattleView_StringParam_AddArg(&client->stringParam, monId);
                    BattleViewCore_StartMessage(client->viewCore, &client->stringParam);
                } else {
                    BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_STD, 0x11);
                    BattleView_StringParam_AddArg(&client->stringParam, clientId);
                    BattleView_StringParam_AddArg(&client->stringParam, monId);
                    BattleViewCore_StartMessage(client->viewCore, &client->stringParam);
                }
            } else if (IsClientNPCTrainer(client->mainModule, clientId)) {
                BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_STD, 0xe);
                BattleView_StringParam_AddArg(&client->stringParam, clientId);
                BattleView_StringParam_AddArg(&client->stringParam, monId);
                BattleViewCore_StartMessage(client->viewCore, &client->stringParam);
            } else {
                BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_STD, 0x11);
                BattleView_StringParam_AddArg(&client->stringParam, clientId);
                BattleView_StringParam_AddArg(&client->stringParam, monId);
                BattleViewCore_StartMessage(client->viewCore, &client->stringParam);
            }
        }
        (*seq)++;
        break;
    case SEND_OUT_SEQUENCE_WAIT_MESSAGE:
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            BattleViewCore_StartSwitchIn(client->viewCore, GetClientBattlePosition(client->mainModule, clientId, slot),
                                         clientId, slot);
            (*seq)++;
        }
        break;
    case SEND_OUT_SEQUENCE_WAIT_SWITCH_IN:
        if (BattleViewCore_WaitSwitchIn(client->viewCore)) {
            BattleClient_SaveFrontMonHp(client);
            if (clientId == GetPlayerClientID(client->mainModule)) {
                Studio_AddFamePoints(client, &client->studio, client->party);
            }
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static u16 BattleClient_GetPlayerSendOutMessage(BattleClient *client) {
    if (BattleSetup_GetBattleStyle(client->mainModule) == 0) {
        u8 clientId = GetOpponentClientID(client->mainModule, client->clientId, 0);
        BattleMon *mon = GetClientMonData(client->pokemonCon, clientId, 0);
        fx32 ratio;

        if (IsFainted(mon)) {
            return 0xb;
        }
        ratio = GetHPRatio(mon);
        if (ratio >= FX32_CONST(77.5)) {
            return 0xb;
        }
        if (ratio >= FX32_CONST(55)) {
            return 0x15;
        }
        if (ratio >= FX32_CONST(32.5)) {
            return 0x16;
        }
        if (ratio >= FX32_CONST(10)) {
            return 0x17;
        }
        return 0x18;
    }
    return 0xb;
}

// The steps of BattleClient_ScMessageStd: start the message, then wait for it
enum {
    MESSAGE_STD_SEQUENCE_START,
    MESSAGE_STD_SEQUENCE_WAIT,
};

static BOOL BattleClient_ScMessageStd(BattleClient *client, s32 *seq, const u32 *args) {
    switch (*seq) {
    case MESSAGE_STD_SEQUENCE_START:
        if (BattleClient_IsChapterSkipping(client)) {
            return TRUE;
        }
        BattleViewCore_StartMessageStd(client->viewCore, args[0], &args[1]);
        (*seq)++;
        break;
    case MESSAGE_STD_SEQUENCE_WAIT:
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The steps of BattleClient_ScMessageStdSE: start the message, then play its sound effect as it ends and wait for it
enum {
    MESSAGE_STD_SE_SEQUENCE_START,
    MESSAGE_STD_SE_SEQUENCE_WAIT,
};

static BOOL BattleClient_ScMessageStdSE(BattleClient *client, s32 *seq, const u32 *args) {
    switch (*seq) {
    case MESSAGE_STD_SE_SEQUENCE_START:
        if (BattleClient_IsChapterSkipping(client)) {
            return TRUE;
        }
        BattleViewCore_StartMessageStd(client->viewCore, args[0], &args[2]);
        (*seq)++;
        break;
    case MESSAGE_STD_SE_SEQUENCE_WAIT:
        if (BattleViewCore_IsMessageJustDone(client->viewCore)) {
            GFL_SoundSEPlay(args[1]);
        }
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The steps of BattleClient_ScMessageSet: start the message, then wait for it
enum {
    MESSAGE_SET_SEQUENCE_START,
    MESSAGE_SET_SEQUENCE_WAIT,
};

static BOOL BattleClient_ScMessageSet(BattleClient *client, s32 *seq, const u32 *args) {
    switch (*seq) {
    case MESSAGE_SET_SEQUENCE_START:
        if (BattleClient_IsChapterSkipping(client)) {
            return TRUE;
        }
        BattleViewCore_StartMessageSet(client->viewCore, args[0], &args[1]);
        (*seq)++;
        break;
    case MESSAGE_SET_SEQUENCE_WAIT:
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The steps of BattleClient_ScMessageSetSE: start the message, then play its sound effect as it ends and wait for it
enum {
    MESSAGE_SET_SE_SEQUENCE_START,
    MESSAGE_SET_SE_SEQUENCE_WAIT,
};

static BOOL BattleClient_ScMessageSetSE(BattleClient *client, s32 *seq, const u32 *args) {
    switch (*seq) {
    case MESSAGE_SET_SE_SEQUENCE_START:
        if (BattleClient_IsChapterSkipping(client)) {
            return TRUE;
        }
        BattleViewCore_StartMessageSet(client->viewCore, args[0], &args[2]);
        (*seq)++;
        break;
    case MESSAGE_SET_SE_SEQUENCE_WAIT:
        if (BattleViewCore_IsMessageJustDone(client->viewCore)) {
            GFL_SoundSEPlay(args[1]);
        }
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The steps of BattleClient_ScMoveMessage: start the move's message, then wait for it
enum {
    MOVE_MESSAGE_SEQUENCE_START,
    MOVE_MESSAGE_SEQUENCE_WAIT,
};

static BOOL BattleClient_ScMoveMessage(BattleClient *client, s32 *seq, const u32 *args) {
    switch (*seq) {
    case MOVE_MESSAGE_SEQUENCE_START:
        if (BattleClient_IsChapterSkipping(client)) {
            return TRUE;
        }
        BattleViewCore_StartMessageMove(client->viewCore, args[0], args[1]);
        (*seq)++;
        break;
    case MOVE_MESSAGE_SEQUENCE_WAIT:
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static s32 BattleClient_GetMoveAnimType(BattleClient *client, u16 move, u8 pos) {
    if (move != MOVE_CURSE) {
        return PML_MoveGetParam(move, MOVE_PARAM_TARGET);
    } else {
        BattleMon *mon = PokemonCon_GetPositionMonInner(client->pokemonCon, pos);

        if (mon != NULL) {
            return BattleCalculation_GetCurseTarget(mon);
        }
        return PML_MoveGetParam(move, MOVE_PARAM_TARGET);
    }
}

// The steps of BattleClient_ScMoveAnim: start the move's animation, then wait for it
enum {
    MOVE_ANIM_SEQUENCE_START,
    MOVE_ANIM_SEQUENCE_WAIT,
};

static BOOL BattleClient_ScMoveAnim(BattleClient *client, s32 *seq, const u32 *args) {
    switch (*seq) {
    case MOVE_ANIM_SEQUENCE_START:
        if (BattleClient_IsChapterSkipping(client)) {
            return TRUE;
        }
        if (IsBattleSceneOff(client->mainModule)) {
            u16 move;
            u8 attackerPosition;
            u8 targetPosition;
            u8 variant;
            s32 animType;

            attackerPosition = args[0];
            targetPosition = args[1];
            move = args[2];
            variant = args[3];
            animType = BattleClient_GetMoveAnimType(client, move, attackerPosition);
            BattleViewCore_StartMoveEffect(client->viewCore, attackerPosition, targetPosition, move, animType, variant,
                                           0);
            (*seq)++;
            break;
        }
        return TRUE;
    case MOVE_ANIM_SEQUENCE_WAIT:
        if (BattleViewCore_WaitMoveEffect(client->viewCore)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The steps of BattleClient_ScSetMonVisible: show or hide the Pokemon, then wait for the effect
enum {
    MON_VISIBLE_SEQUENCE_START,
    MON_VISIBLE_SEQUENCE_WAIT,
};

static BOOL BattleClient_ScSetMonVisible(BattleClient *client, s32 *seq, const u32 *args) {
    switch (*seq) {
    case MON_VISIBLE_SEQUENCE_START: {
        u8 pos = MonIDToViewPosition(client->mainModule, client->pokemonCon, args[0]);

        BattleViewCore_SetMonVisible(client->viewCore, pos, args[1] ? TRUE : FALSE);
        (*seq)++;
        break;
    }
    case MON_VISIBLE_SEQUENCE_WAIT:
        return !BattleViewEffect_IsBusy();
    }
    return FALSE;
}

// The steps of BattleClient_ScDamage: start the damage, then wait for it
enum {
    DAMAGE_SEQUENCE_START,
    DAMAGE_SEQUENCE_WAIT,
};

static BOOL BattleClient_ScDamage(BattleClient *client, s32 *seq, const u32 *args) {
    switch (*seq) {
    case DAMAGE_SEQUENCE_START:
        BattleViewCore_StartDamage(client->viewCore, args[2],
                                   MonIDToBattlePosition(client->mainModule, client->pokemonCon, args[0]), args[1]);
        (*seq)++;
        break;
    case DAMAGE_SEQUENCE_WAIT:
        if (BattleViewCore_WaitDamage(client->viewCore)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The steps of BattleClient_ScDamagePlural: start the damage to the Pokemon, then wait for it
enum {
    DAMAGE_PLURAL_SEQUENCE_START,
    DAMAGE_PLURAL_SEQUENCE_WAIT,
};

static BOOL BattleClient_ScDamagePlural(BattleClient *client, s32 *seq, const u32 *args) {
    switch (*seq) {
    case DAMAGE_PLURAL_SEQUENCE_START: {
        u16 count = args[0];
        u32 type = args[1];
        u16 move = args[2];
        u8 monIds[6];
        u8 i;

        for (i = 0; i < count; i++) {
            monIds[i] = BattleServerCommandQueue_ReadByte(client->commandQueue);
        }
        BattleViewCore_StartMultiDamage(client->viewCore, count, type, monIds, move);
        (*seq)++;
        break;
    }
    case DAMAGE_PLURAL_SEQUENCE_WAIT:
        if (BattleViewCore_WaitMultiDamage(client->viewCore)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The steps of BattleClient_ScOneHitKO: empty the HP gauge, then show the message and wait for it
enum {
    ONE_HIT_KO_SEQUENCE_START,
    ONE_HIT_KO_SEQUENCE_MESSAGE,
    ONE_HIT_KO_SEQUENCE_WAIT_MESSAGE,
};

static BOOL BattleClient_ScOneHitKO(BattleClient *client, s32 *seq, const u32 *args) {
    switch (*seq) {
    case ONE_HIT_KO_SEQUENCE_START:
        BattleViewCore_StartGaugeHP(client->viewCore,
                                    MonIDToBattlePosition(client->mainModule, client->pokemonCon, args[0]));
        (*seq)++;
        break;
    case ONE_HIT_KO_SEQUENCE_MESSAGE:
        if (BattleViewCore_WaitGaugeHP(client->viewCore)) {
            BattleViewCore_StartMessageStd(client->viewCore, 0x61, args);
            (*seq)++;
        }
        break;
    case ONE_HIT_KO_SEQUENCE_WAIT_MESSAGE:
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The steps of BattleClient_ScSetGaugeStatus: set the gauge's status, then end
enum {
    GAUGE_STATUS_SEQUENCE_START,
    GAUGE_STATUS_SEQUENCE_END,
};

static BOOL BattleClient_ScSetGaugeStatus(BattleClient *client, s32 *seq, const u32 *args) {
    switch (*seq) {
    case GAUGE_STATUS_SEQUENCE_START:
        BattleViewEffect_SetGaugeStatus(
            args[1], BattlePositionToViewPosition(
                         client->mainModule, MonIDToBattlePosition(client->mainModule, client->pokemonCon, args[0])));
        (*seq)++;
        break;
    case GAUGE_STATUS_SEQUENCE_END:
        return TRUE;
    }
    return FALSE;
}

// The steps of BattleClient_ScConfusionDamage: show the hit, then the damage, and wait for it
enum {
    CONFUSION_SEQUENCE_START,
    CONFUSION_SEQUENCE_DAMAGE,
    CONFUSION_SEQUENCE_WAIT_DAMAGE,
};

static BOOL BattleClient_ScConfusionDamage(BattleClient *client, s32 *seq, const u32 *args) {
    u8 pos;

    switch (*seq) {
    case CONFUSION_SEQUENCE_START:
        if (!BattleClient_IsChapterSkipping(client)) {
            pos = MonIDToBattlePosition(client->mainModule, client->pokemonCon, args[0]);
            BattleViewCore_StartMoveEffect(client->viewCore, pos, pos, 1, PML_MoveGetParam(1, MOVE_PARAM_TARGET), 0, 0);
        }
        (*seq)++;
        break;
    case CONFUSION_SEQUENCE_DAMAGE:
        if (BattleViewCore_WaitMoveEffect(client->viewCore)) {
            pos = MonIDToBattlePosition(client->mainModule, client->pokemonCon, args[0]);
            if (!BattleClient_IsChapterSkipping(client)) {
                GFL_SoundSEPlay(SEQ_SE_KOUKA_M);
            }
            BattleViewCore_StartDamage(client->viewCore, 1, pos, 1);
            (*seq)++;
        }
        break;
    case CONFUSION_SEQUENCE_WAIT_DAMAGE:
        if (BattleViewCore_WaitDamage(client->viewCore)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The steps of BattleClient_ScFaint: start the faint, then wait for it and clear the fainted Pokemon
enum {
    FAINT_SEQUENCE_START,
    FAINT_SEQUENCE_WAIT,
};

static BOOL BattleClient_ScFaint(BattleClient *client, s32 *seq, const u32 *args) {
    switch (*seq) {
    case FAINT_SEQUENCE_START:
        BattleViewCore_StartFaint(client->viewCore,
                                  MonIDToBattlePosition(client->mainModule, client->pokemonCon, args[0]));
        client->studio.faintedSpecies = GetBattleMonSpecies(GetPokemonParamConst(client->pokemonCon, args[0]));
        (*seq)++;
        break;
    case FAINT_SEQUENCE_WAIT:
        if (BattleViewCore_WaitFaint(client->viewCore)) {
            Clear_ForFainted(GetPokemonParam(client->pokemonCon, args[0]));
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The steps of BattleClient_ScShowMon: show the Pokemon, then wait for it
enum {
    SHOW_MON_SEQUENCE_START,
    SHOW_MON_SEQUENCE_WAIT,
};

static BOOL BattleClient_ScShowMon(BattleClient *client, s32 *seq, const u32 *args) {
    switch (*seq) {
    case SHOW_MON_SEQUENCE_START:
        BattleViewCore_StartShowMon(client->viewCore,
                                    MonIDToBattlePosition(client->mainModule, client->pokemonCon, args[0]));
        (*seq)++;
        break;
    case SHOW_MON_SEQUENCE_WAIT:
        if (BattleViewCore_WaitShowMon(client->viewCore)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The steps of BattleClient_ScStatDownEffect: show the stat-down effect, then wait for it
enum {
    STAT_DOWN_SEQUENCE_START,
    STAT_DOWN_SEQUENCE_WAIT,
};

static BOOL BattleClient_ScStatDownEffect(BattleClient *client, s32 *seq, const u32 *args) {
    u8 viewPosition = BattlePositionToViewPosition(
        client->mainModule, MonIDToBattlePosition(client->mainModule, client->pokemonCon, args[0]));

    switch (*seq) {
    case STAT_DOWN_SEQUENCE_START:
        if (BattleClient_IsChapterSkipping(client)) {
            return TRUE;
        }
        if (!IsBattleSceneOff(client->mainModule)) {
            return TRUE;
        }
        BattleViewCore_StartRankDownEffect(client->viewCore, viewPosition);
        (*seq)++;
        break;
    case STAT_DOWN_SEQUENCE_WAIT:
        if (BattleViewCore_WaitRankEffect(client->viewCore, viewPosition)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The steps of BattleClient_ScStatUpEffect: show the stat-up effect, then wait for it
enum {
    STAT_UP_SEQUENCE_START,
    STAT_UP_SEQUENCE_WAIT,
};

static BOOL BattleClient_ScStatUpEffect(BattleClient *client, s32 *seq, const u32 *args) {
    u8 viewPosition = BattlePositionToViewPosition(
        client->mainModule, MonIDToBattlePosition(client->mainModule, client->pokemonCon, args[0]));

    switch (*seq) {
    case STAT_UP_SEQUENCE_START:
        if (BattleClient_IsChapterSkipping(client)) {
            return TRUE;
        }
        if (!IsBattleSceneOff(client->mainModule)) {
            return TRUE;
        }
        BattleViewCore_StartRankUpEffect(client->viewCore, viewPosition);
        (*seq)++;
        break;
    case STAT_UP_SEQUENCE_WAIT:
        if (BattleViewCore_WaitRankEffect(client->viewCore, viewPosition)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The steps of BattleClient_ScWeatherStart: set the weather, start its animation, then show its message and wait
// for it
enum {
    WEATHER_START_SEQUENCE_SET,
    WEATHER_START_SEQUENCE_EFFECT,
    WEATHER_START_SEQUENCE_MESSAGE,
};

static BOOL BattleClient_ScWeatherStart(BattleClient *client, s32 *seq, const u32 *args) {
    u8 weather = args[0];

    switch (*seq) {
    case WEATHER_START_SEQUENCE_SET:
        BattleField_SetWeather(client->field, weather, args[1]);
        if (BattleClient_IsChapterSkipping(client)) {
            return TRUE;
        }
        if (weather < NELEMS(sWeatherStartTable)) {
            BattleViewEffect_Start(sWeatherStartTable[weather].se);
        }
        (*seq)++;
        break;
    case WEATHER_START_SEQUENCE_EFFECT:
        if (!BattleViewEffect_IsBusy()) {
            BattleViewCore_StartMessageStd(client->viewCore, sWeatherStartTable[weather].msg, NULL);
            (*seq)++;
        }
        break;
    case WEATHER_START_SEQUENCE_MESSAGE:
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The steps of BattleClient_ScWeatherEnd: show the message of the weather that ends, then clear it and wait
enum {
    WEATHER_END_SEQUENCE_MESSAGE,
    WEATHER_END_SEQUENCE_WAIT,
};

static BOOL BattleClient_ScWeatherEnd(BattleClient *client, s32 *seq, const u32 *args) {
    switch (*seq) {
    case WEATHER_END_SEQUENCE_MESSAGE: {
        u16 msg;

        switch ((u8)args[0]) {
        case BTL_WEATHER_SUN:
            msg = 0x59;
            break;
        case BTL_WEATHER_RAIN:
            msg = 0x5a;
            break;
        case BTL_WEATHER_SANDSTORM:
            msg = 0x5b;
            break;
        case BTL_WEATHER_HAIL:
            msg = 0x5c;
            break;
        default:
            return TRUE;
        }
        BattleViewCore_StartMessageStd(client->viewCore, msg, NULL);
        (*seq)++;
        break;
    }
    case WEATHER_END_SEQUENCE_WAIT:
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            BattleField_ClearWeather(client->field);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The steps of BattleClient_ScUpdateHpGauge: start the gauge, then wait for it
enum {
    HP_GAUGE_SEQUENCE_START,
    HP_GAUGE_SEQUENCE_WAIT,
};

static BOOL BattleClient_ScUpdateHpGauge(BattleClient *client, s32 *seq, const u32 *args) {
    switch (*seq) {
    case HP_GAUGE_SEQUENCE_START:
        BattleViewCore_StartGaugeHP(client->viewCore,
                                    MonIDToBattlePosition(client->mainModule, client->pokemonCon, args[0]));
        (*seq)++;
        break;
    case HP_GAUGE_SEQUENCE_WAIT:
        if (BattleViewCore_WaitGaugeHP(client->viewCore)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The steps of BattleClient_ScUseHeldItem: show the item's effect, then wait for it
enum {
    USE_ITEM_SEQUENCE_START,
    USE_ITEM_SEQUENCE_WAIT,
};

static BOOL BattleClient_ScUseHeldItem(BattleClient *client, s32 *seq, const u32 *args) {
    u8 pos = MonIDToBattlePosition(client->mainModule, client->pokemonCon, args[0]);

    switch (*seq) {
    case USE_ITEM_SEQUENCE_START:
        if (BattleClient_IsChapterSkipping(client)) {
            return TRUE;
        }
        if (!IsBattleSceneOff(client->mainModule)) {
            return TRUE;
        }
        BattleViewCore_StartUseItemEffect(client->viewCore, pos);
        (*seq)++;
        break;
    case USE_ITEM_SEQUENCE_WAIT:
        if (BattleViewCore_WaitUseItemEffect(client->viewCore, pos)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The steps of BattleClient_ScFaintHpGauge: start the gauge and save the fainted species, then wait for it
enum {
    FAINT_HP_SEQUENCE_START,
    FAINT_HP_SEQUENCE_WAIT,
};

static BOOL BattleClient_ScFaintHpGauge(BattleClient *client, s32 *seq, const u32 *args) {
    u8 monId = args[0];

    switch (*seq) {
    case FAINT_HP_SEQUENCE_START:
        BattleViewCore_StartGaugeHP(client->viewCore,
                                    MonIDToBattlePosition(client->mainModule, client->pokemonCon, monId));
        client->studio.faintedSpecies = GetBattleMonSpecies(GetPokemonParamConst(client->pokemonCon, args[0]));
        (*seq)++;
        break;
    case FAINT_HP_SEQUENCE_WAIT:
        if (BattleViewCore_WaitGaugeHP(client->viewCore)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The steps of BattleClient_ScSwapPosition: swap the two positions in the party and in the view, then wait for the
// animation
enum {
    SWAP_POSITION_SEQUENCE_START,
    SWAP_POSITION_SEQUENCE_WAIT,
};

static BOOL BattleClient_ScSwapPosition(BattleClient *client, s32 *seq, const u32 *args) {
    switch (*seq) {
    case SWAP_POSITION_SEQUENCE_START: {
        u8 clientId = args[0];
        u8 position1 = args[1];
        u8 pos2 = args[2];
        u8 slot1 = GetPositionIndexInClient(client->mainModule, position1);
        u8 slot2 = GetPositionIndexInClient(client->mainModule, pos2);
        u8 viewPosition1 = BattlePositionToViewPosition(client->mainModule, position1);
        u8 viewPosition2 = BattlePositionToViewPosition(client->mainModule, pos2);

        BattleParty_Swap(GetPartyData(client->pokemonCon, clientId), slot1, slot2);
        BattleViewCore_StartSwapPokemon(client->viewCore, clientId, viewPosition1, viewPosition2, slot1, slot2);
        (*seq)++;
        break;
    }
    case SWAP_POSITION_SEQUENCE_WAIT:
        if (BattleViewCore_WaitSwapPokemon(client->viewCore)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The steps of BattleClient_ScMoveToCenter: play the effect, then move each of the two Pokemon to the centre
// position and wait for the swaps
enum {
    MOVE_CENTER_SEQUENCE_EFFECT,
    MOVE_CENTER_SEQUENCE_FIRST_SWAP,
    MOVE_CENTER_SEQUENCE_SECOND_SWAP,
    MOVE_CENTER_SEQUENCE_WAIT_SWAP,
};

static BOOL BattleClient_ScMoveToCenter(BattleClient *client, s32 *seq, const u32 *args) {
    switch (*seq) {
    case MOVE_CENTER_SEQUENCE_EFFECT:
        BattleViewEffect_Start(BATTLE_VIEW_EFFECT_MOVE_TO_CENTER);
        (*seq)++;
        break;
    case MOVE_CENTER_SEQUENCE_FIRST_SWAP:
        if (!BattleViewEffect_IsBusy()) {
            u8 clientId = args[0];
            u8 slot = args[1];
            u8 position1 = GetClientBattlePosition(client->mainModule, clientId, slot);
            u8 pos2 = GetClientBattlePosition(client->mainModule, clientId, 1);
            u8 viewPosition1 = BattlePositionToViewPosition(client->mainModule, position1);
            u8 viewPosition2 = BattlePositionToViewPosition(client->mainModule, pos2);

            BattleParty_Swap(GetPartyData(client->pokemonCon, clientId), slot, 1);
            BattleViewCore_StartSwapPokemon(client->viewCore, clientId, viewPosition1, viewPosition2, slot, 1);
            (*seq)++;
        }
        break;
    case MOVE_CENTER_SEQUENCE_SECOND_SWAP:
        if (BattleViewCore_WaitSwapPokemon(client->viewCore)) {
            u8 clientId = args[2];
            u8 slot = args[3];
            u8 position1 = GetClientBattlePosition(client->mainModule, clientId, slot);
            u8 pos2 = GetClientBattlePosition(client->mainModule, clientId, 1);
            u8 viewPosition1 = BattlePositionToViewPosition(client->mainModule, position1);
            u8 viewPosition2 = BattlePositionToViewPosition(client->mainModule, pos2);

            BattleParty_Swap(GetPartyData(client->pokemonCon, clientId), slot, 1);
            BattleViewCore_StartSwapPokemon(client->viewCore, clientId, viewPosition1, viewPosition2, slot, 1);
            (*seq)++;
        }
        break;
    case MOVE_CENTER_SEQUENCE_WAIT_SWAP:
        if (BattleViewCore_WaitSwapPokemon(client->viewCore)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The steps of BattleClient_ScSubstituteCreate: show the substitute, then wait for the effect
enum {
    SUBSTITUTE_SEQUENCE_START,
    SUBSTITUTE_SEQUENCE_WAIT,
};

static BOOL BattleClient_ScSubstituteCreate(BattleClient *client, s32 *seq, const u32 *args) {
    switch (*seq) {
    case SUBSTITUTE_SEQUENCE_START:
        BattleViewEffect_StartEffect26E(BattlePositionToViewPosition(client->mainModule, args[0]));
        (*seq)++;
        break;
    case SUBSTITUTE_SEQUENCE_WAIT:
        if (!BattleViewEffect_IsBusy()) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The steps of BattleClient_ScSubstituteDelete: remove the substitute, then wait for the effect
enum {
    SUBSTITUTE_DELETE_SEQUENCE_START,
    SUBSTITUTE_DELETE_SEQUENCE_WAIT,
};

static BOOL BattleClient_ScSubstituteDelete(BattleClient *client, s32 *seq, const u32 *args) {
    switch (*seq) {
    case SUBSTITUTE_DELETE_SEQUENCE_START: {
        u8 viewPosition = BattlePositionToViewPosition(client->mainModule, args[0]);

        if (BattleClient_IsChapterSkipping(client)) {
            BattleViewEffect_SetMuteSE(TRUE);
        }
        BattleViewEffect_StartEffect26F(viewPosition);
        (*seq)++;
        break;
    }
    case SUBSTITUTE_DELETE_SEQUENCE_WAIT:
        if (!BattleViewEffect_IsBusy()) {
            if (BattleClient_IsChapterSkipping(client)) {
                BattleViewEffect_SetMuteSE(FALSE);
            }
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The steps of BattleClient_ScTransform: transform the Pokemon, then wait for the animation
enum {
    TRANSFORM_SEQUENCE_START,
    TRANSFORM_SEQUENCE_WAIT,
};

static BOOL BattleClient_ScTransform(BattleClient *client, s32 *seq, const u32 *args) {
    switch (*seq) {
    case TRANSFORM_SEQUENCE_START: {
        BattleMon *mon = GetPokemonParam(client->pokemonCon, args[0]);
        BattleMon *target = GetPokemonParam(client->pokemonCon, args[1]);
        u8 pos = MonIDToViewPosition(client->mainModule, client->pokemonCon, args[0]);
        u8 targetPosition = MonIDToViewPosition(client->mainModule, client->pokemonCon, args[1]);

        TransformSet(mon, target);
        BattleViewCore_StartTransform(client->viewCore, pos, targetPosition);
        (*seq)++;
        break;
    }
    case TRANSFORM_SEQUENCE_WAIT:
        if (BattleViewCore_WaitTransform(client->viewCore)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The steps of BattleClient_ScDamageEffect: show the damage's effect, then wait for it
enum {
    DAMAGE_EFFECT_SEQUENCE_START,
    DAMAGE_EFFECT_SEQUENCE_WAIT,
};

static BOOL BattleClient_ScDamageEffect(BattleClient *client, s32 *seq, const u32 *args) {
    switch (*seq) {
    case DAMAGE_EFFECT_SEQUENCE_START:
        if (!BattleClient_IsChapterSkipping(client)) {
            u8 pos = MonIDToBattlePosition(client->mainModule, client->pokemonCon, args[0]);

            BattleViewCore_StartDamageEffect(client->viewCore, args[2], pos,
                                             BattleCalculation_GetEffectivenessCategory(args[1]));
            (*seq)++;
            break;
        }
        return TRUE;
    case DAMAGE_EFFECT_SEQUENCE_WAIT:
        if (BattleViewCore_WaitDamageEffect(client->viewCore)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static BOOL BattleClient_ScPlayBgm(BattleClient *client, s32 *seq, const u32 *args) {
    BattleViewEffect_PlayBgm(args[0]);
    return TRUE;
}

// The steps of BattleClient_ScHideMessageWindow: hide the message window, then wait for it
enum {
    HIDE_MESSAGE_SEQUENCE_START,
    HIDE_MESSAGE_SEQUENCE_WAIT,
};

static BOOL BattleClient_ScHideMessageWindow(BattleClient *client, s32 *seq, const u32 *args) {
    switch (*seq) {
    case HIDE_MESSAGE_SEQUENCE_START:
        BattleViewCore_StartHideMessageWindow(client->viewCore);
        (*seq)++;
        break;
    case HIDE_MESSAGE_SEQUENCE_WAIT:
        if (BattleViewCore_WaitHideMessageWindow(client->viewCore)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static BOOL BattleClient_ScAddEVs(BattleClient *client, s32 *seq, const u32 *args) {
    static const u16 sEVParams[] = {
        PKM_PARAM_EV_HP,     PKM_PARAM_EV_HP + 1, PKM_PARAM_EV_HP + 2,
        PKM_PARAM_EV_HP + 3, PKM_PARAM_EV_HP + 4, PKM_PARAM_EV_HP + 5,
    };
    PartyPkm *pkm = GetSrcData(GetPokemonParam(client->pokemonCon, args[0]));
    u32 i;

    for (i = 0; i < NELEMS(sEVParams); i++) {
        if (args[1 + i] != 0) {
            u16 param = sEVParams[i];
            u32 value = args[1 + i] + PokemonParty_GetParam(pkm, param, NULL);

            if (value > 255) {
                value = 255;
            }
            PokemonParty_SetParam(pkm, param, value);
        }
    }
    return TRUE;
}

static BOOL BattleClient_ScExpGain(BattleClient *client, s32 *seq, const u32 *args) {
    u8 monId = args[0];
    BattleMon *mon = GetPokemonParam(client->pokemonCon, monId);
    u32 pos = MonIDToViewPosition(client->mainModule, client->pokemonCon, monId);
    BOOL visible = FALSE;

    if (pos != BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_NONE && BattleViewEffect_CheckGaugeExist(pos)) {
        visible = TRUE;
    }

    switch (*seq) {
    case EXP_SEQUENCE_INIT:
        sExpLeft = args[1];
        sExpSequence = 0;
        *seq = EXP_SEQUENCE_ADD;
    case EXP_SEQUENCE_ADD:
        if (sExpLeft != 0) {
            u32 exp = sExpLeft;

            if (BattleMon_AddExp(mon, &exp, &sLevelUp)) {
                *seq = EXP_SEQUENCE_LEVEL_UP;
            } else {
                if (visible) {
                    BattleViewEffect_CalculationGaugeExp(pos, sExpLeft, mon);
                    *seq = EXP_SEQUENCE_WAIT_GAUGE;
                } else {
                    *seq = EXP_SEQUENCE_END;
                }
                exp = 0;
            }
            sExpLeft = exp;
        } else {
            *seq = EXP_SEQUENCE_END;
        }
        break;
    case EXP_SEQUENCE_WAIT_GAUGE:
        if (!BattleViewEffect_CheckExecuteGauge()) {
            *seq = EXP_SEQUENCE_END;
        }
        break;
    case EXP_SEQUENCE_LEVEL_UP:
        BattleMon_RecalcStats(mon);
        JoinAvenue_RecordActivity(9);
        BattleMon_ReloadSrcData(mon);
        BattleMon_IsHp41(mon);
        if (visible) {
            BattleViewEffect_CalculationGaugeExpLevelUp(pos, mon);
            *seq = EXP_SEQUENCE_WAIT_GAUGE_LEVEL_UP;
        } else {
            *seq = EXP_SEQUENCE_LEVEL_UP_MESSAGE;
        }
        break;
    case EXP_SEQUENCE_WAIT_GAUGE_LEVEL_UP:
        if (!BattleViewEffect_CheckExecuteGauge() && !GFL_SoundPlayerIsActiveAny()) {
            BattleViewCore_StartPositionEffect(client->viewCore, pos, 0x25d);
            *seq = EXP_SEQUENCE_WAIT_LEVEL_UP_EFFECT;
        }
        break;
    case EXP_SEQUENCE_WAIT_LEVEL_UP_EFFECT:
        if (BattleViewCore_WaitPositionEffect(client->viewCore)) {
            *seq = EXP_SEQUENCE_LEVEL_UP_MESSAGE;
        }
        break;
    case EXP_SEQUENCE_LEVEL_UP_MESSAGE:
        BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_STD, 0x3c);
        BattleView_StringParam_AddArg(&client->stringParam, monId);
        BattleView_StringParam_AddArg(&client->stringParam, sLevelUp.level);
        BattleViewCore_StartMessage(client->viewCore, &client->stringParam);
        *seq = EXP_SEQUENCE_WAIT_LEVEL_UP_MESSAGE;
        break;
    case EXP_SEQUENCE_WAIT_LEVEL_UP_MESSAGE:
        if (BattleViewCore_IsMessageJustDone(client->viewCore)) {
            GFL_SoundBGMSetPaused(TRUE);
            GFL_SoundBGMPush();
            GFL_SoundBGMPlay(SEQ_ME_LVUP, 0xffff);
        }
        if (BattleViewCore_WaitMessage(client->viewCore) && !GFL_SoundBGMIsPlaying()) {
            GFL_SoundBGMPop();
            GFL_SoundBGMSetPaused(FALSE);
            sExpSequence = 0;
            *seq = EXP_SEQUENCE_WAIT_INPUT;
        }
        break;
    case EXP_SEQUENCE_WAIT_INPUT:
        sExpSequence++;
        if ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed() ||
            sExpSequence > 80) {
            sExpSequence = 0;
            NotifyMonLevelUp(client->mainModule, mon);
            BattleViewCore_StartLevelUpWindow(client->viewCore, mon, &sLevelUp);
            *seq = EXP_SEQUENCE_WAIT_LEVEL_UP_WINDOW;
        }
        break;
    case EXP_SEQUENCE_WAIT_LEVEL_UP_WINDOW:
        if (BattleViewCore_WaitLevelUpWindow(client->viewCore) &&
            ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed())) {
            BattleViewCore_StartLevelUpStats(client->viewCore);
            *seq = EXP_SEQUENCE_WAIT_LEVEL_UP_STATS;
        }
        break;
    case EXP_SEQUENCE_WAIT_LEVEL_UP_STATS:
        if (BattleViewCore_WaitLevelUpStats(client->viewCore) &&
            ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed())) {
            BattleViewCore_StartCloseLevelUpWindow(client->viewCore);
            *seq = EXP_SEQUENCE_WAIT_CLOSE_LEVEL_UP_WINDOW;
        }
        break;
    case EXP_SEQUENCE_WAIT_CLOSE_LEVEL_UP_WINDOW:
        if (BattleViewCore_WaitCloseLevelUpWindow(client->viewCore)) {
            sExpSequence = LEARN_SEQUENCE_INIT;
            *seq = EXP_SEQUENCE_LEARN_MOVE;
        }
        break;
    case EXP_SEQUENCE_LEARN_MOVE:
        if (BattleClient_LearnMoveSequence(client, &sExpSequence, mon)) {
            *seq = EXP_SEQUENCE_ADD;
        }
        break;
    case EXP_SEQUENCE_END:
        SyncServerMonMoves(client->mainModule, monId);
        return TRUE;
    }
    return FALSE;
}

// The events of the forgotten move's message, which the stream calls: 3 plays the sound and 5 waits for it, as
// MoveTutor_StreamCallback's events do
enum {
    FORGET_MOVE_STREAM_PLAY_SE = 3,
    FORGET_MOVE_STREAM_WAIT_SE = 5,
};

static BOOL BattleClient_ForgetMoveSECallback(u32 event) {
    switch (event) {
    case FORGET_MOVE_STREAM_PLAY_SE:
        GFL_SoundSEPlay(SEQ_SE_KON);
        break;
    case FORGET_MOVE_STREAM_WAIT_SE:
        if (GFL_SoundIsPlaying(SEQ_SE_KON)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static BOOL BattleClient_LearnMoveSequence(BattleClient *client, s32 *seq, BattleMon *mon) {
    u8 monId = GetMonID(mon);

    switch (*seq) {
    case LEARN_SEQUENCE_INIT:
        sLearnIdx = 0;
        sLearnMove = 0;
        *seq = LEARN_SEQUENCE_NEXT_MOVE;
    case LEARN_SEQUENCE_NEXT_MOVE:
        sLearnMove = PokemonParty_LearnNextLevelMove(GetSrcData(mon), &sLearnIdx, client->heapId);
        if (sLearnMove == 0) {
            return TRUE;
        }
        if (sLearnMove == LEARN_MOVE_KNOWN) {
            break;
        }
        if (sLearnMove & LEARN_MOVE_NO_SLOT) {
            sLearnMove &= ~LEARN_MOVE_NO_SLOT;
            *seq = LEARN_SEQUENCE_ASK_FORGET;
        } else {
            *seq = LEARN_SEQUENCE_LEARNED_MESSAGE;
        }
        break;
    case LEARN_SEQUENCE_LEARNED_MESSAGE: {
        BattleMon *bpp = GetPokemonParam(client->pokemonCon, monId);

        GetSrcData(bpp);
        BattleMon_ReloadSrcData(bpp);
        BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_LEARN, 3);
        BattleView_StringParam_AddArg(&client->stringParam, monId);
        BattleView_StringParam_AddArg(&client->stringParam, sLearnMove);
        BattleViewCore_StartMessage(client->viewCore, &client->stringParam);
        *seq = LEARN_SEQUENCE_WAIT_LEARNED_MESSAGE;
    }
    case LEARN_SEQUENCE_WAIT_LEARNED_MESSAGE:
        if (BattleViewCore_IsMessageJustDone(client->viewCore)) {
            GFL_SoundBGMSetPaused(TRUE);
            GFL_SoundBGMPush();
            GFL_SoundBGMPlay(SEQ_ME_LVUP, 0xffff);
        }
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            *seq = LEARN_SEQUENCE_WAIT_FANFARE;
        }
        break;
    case LEARN_SEQUENCE_WAIT_FANFARE:
        if (!GFL_SoundBGMIsPlaying()) {
            GFL_SoundBGMPop();
            GFL_SoundBGMSetPaused(FALSE);
            *seq = LEARN_SEQUENCE_NEXT_MOVE;
        }
        break;
    case LEARN_SEQUENCE_ASK_FORGET:
        BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_LEARN, 4);
        BattleView_StringParam_AddArg(&client->stringParam, monId);
        BattleView_StringParam_AddArg(&client->stringParam, sLearnMove);
        BattleView_StringParam_SetWait(&client->stringParam, 0xff);
        BattleViewCore_StartMessage(client->viewCore, &client->stringParam);
        *seq = LEARN_SEQUENCE_WAIT_ASK_FORGET;
    case LEARN_SEQUENCE_WAIT_ASK_FORGET:
        if (BattleViewCore_IsMessageJustDone(client->viewCore)) {
            BattleViewStringParam yesParam;
            BattleViewStringParam noParam;

            BattleView_StringParam_Setup(&yesParam, BATTLE_VIEW_STRING_YES_NUMBER, 2);
            BattleView_StringParam_Setup(&noParam, BATTLE_VIEW_STRING_YES_NUMBER, 3);
            BattleViewCore_ShowYesNumber(client->viewCore, &yesParam, &noParam, 1);
        }
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            *seq = LEARN_SEQUENCE_ANSWER_FORGET;
        }
        break;
    case LEARN_SEQUENCE_ANSWER_FORGET: {
        u32 answer;

        if (BattleViewCore_PollYesNumber(client->viewCore, &answer)) {
            if (answer == 0) {
                BattleViewCore_StartForgetMoveSelect(
                    client->viewCore,
                    BattleParty_FindMonID(GetClientParty(client->pokemonCon, client->clientId), monId), sLearnMove);
                *seq = LEARN_SEQUENCE_SELECT_FORGET;
            } else {
                *seq = LEARN_SEQUENCE_ASK_GIVE_UP;
            }
        }
        break;
    }
    case LEARN_SEQUENCE_SELECT_FORGET: {
        u8 slot;

        if (BattleViewCore_WaitForgetMoveSelect(client->viewCore, &slot)) {
            if (slot == BATTLE_PARTY_LIST_MOVE_SLOT_NONE) {
                *seq = LEARN_SEQUENCE_ASK_FORGET;
            } else {
                PartyPkm *pkm = GetSrcData(GetPokemonParam(client->pokemonCon, monId));
                u16 oldMove = PokemonParty_GetParam(pkm, PKM_PARAM_MOVE1 + slot, NULL);

                PokemonParty_SetMove(pkm, sLearnMove, slot);
                BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_LEARN, 5);
                BattleView_StringParam_AddArg(&client->stringParam, monId);
                BattleView_StringParam_AddArg(&client->stringParam, oldMove);
                BattleViewCore_StartMessageCallback(client->viewCore, &client->stringParam,
                                                    BattleClient_ForgetMoveSECallback);
                *seq = LEARN_SEQUENCE_WAIT_FORGOT_MESSAGE;
            }
        }
        break;
    }
    case LEARN_SEQUENCE_WAIT_FORGOT_MESSAGE:
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            *seq = LEARN_SEQUENCE_LEARNED_MESSAGE;
        }
        break;
    case LEARN_SEQUENCE_ASK_GIVE_UP:
        BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_LEARN, 7);
        BattleView_StringParam_AddArg(&client->stringParam, monId);
        BattleView_StringParam_AddArg(&client->stringParam, sLearnMove);
        BattleView_StringParam_SetWait(&client->stringParam, 0xff);
        BattleViewCore_StartMessage(client->viewCore, &client->stringParam);
        *seq = LEARN_SEQUENCE_WAIT_ASK_GIVE_UP;
        break;
    case LEARN_SEQUENCE_WAIT_ASK_GIVE_UP:
        if (BattleViewCore_IsMessageJustDone(client->viewCore)) {
            BattleViewStringParam yesParam;
            BattleViewStringParam noParam;

            BattleView_StringParam_Setup(&yesParam, BATTLE_VIEW_STRING_YES_NUMBER, 4);
            BattleView_StringParam_AddArg(&yesParam, sLearnMove);
            BattleView_StringParam_Setup(&noParam, BATTLE_VIEW_STRING_YES_NUMBER, 5);
            BattleView_StringParam_AddArg(&noParam, sLearnMove);
            BattleViewCore_ShowYesNumber(client->viewCore, &yesParam, &noParam, 1);
        }
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            *seq = LEARN_SEQUENCE_ANSWER_GIVE_UP;
        }
        break;
    case LEARN_SEQUENCE_ANSWER_GIVE_UP: {
        u32 answer;

        if (BattleViewCore_PollYesNumber(client->viewCore, &answer)) {
            if (answer == 0) {
                BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_LEARN, 8);
                BattleView_StringParam_AddArg(&client->stringParam, monId);
                BattleView_StringParam_AddArg(&client->stringParam, sLearnMove);
                BattleViewCore_StartMessage(client->viewCore, &client->stringParam);
                *seq = LEARN_SEQUENCE_WAIT_GAVE_UP_MESSAGE;
            } else {
                *seq = LEARN_SEQUENCE_ASK_FORGET;
            }
        }
        break;
    }
    case LEARN_SEQUENCE_WAIT_GAVE_UP_MESSAGE:
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            *seq = LEARN_SEQUENCE_NEXT_MOVE;
        }
        break;
    }
    return FALSE;
}

// The steps of BattleClient_ScBallThrow: throw the ball, show its message, and on a catch play the victory BGM and
// show the message of the caught Pokemon
enum {
    BALL_THROW_SEQUENCE_START,
    BALL_THROW_SEQUENCE_MESSAGE,
    BALL_THROW_SEQUENCE_NOTIFY_CAUGHT,
    BALL_THROW_SEQUENCE_CAUGHT_MESSAGE,
    BALL_THROW_SEQUENCE_WAIT_CAUGHT_MESSAGE,
};

static BOOL BattleClient_ScBallThrow(BattleClient *client, s32 *seq, const u32 *args) {
    static const u16 sEscapeMessages[4] = { 0x3d, 0x3e, 0x3f, 0x40 };
    BattleMon *mon;
    u16 message;

    switch (*seq) {
    case BALL_THROW_SEQUENCE_START:
        BattleViewEffect_StartBallThrow(BattlePositionToViewPosition(client->mainModule, args[0]), args[5], args[1],
                                        args[2], args[4]);
        (*seq)++;
        break;
    case BALL_THROW_SEQUENCE_MESSAGE:
        if (!BattleViewEffect_IsBusy()) {
            if (args[2]) {
                mon = PokemonCon_GetPositionMonInner(client->pokemonCon, args[0]);
                BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_STD, 0x41);
                BattleView_StringParam_AddArg(&client->stringParam, GetMonID(mon));
                BattleViewEffect_PlayBgmNoPinch(0x518);
            } else {
                if (args[1] < 4) {
                    message = sEscapeMessages[args[1]];
                } else {
                    message = 0x3d;
                }
                BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_STD, message);
            }
            BattleViewCore_StartMessage(client->viewCore, &client->stringParam);
            (*seq)++;
        }
        break;
    case BALL_THROW_SEQUENCE_NOTIFY_CAUGHT:
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            if (args[2]) {
                mon = PokemonCon_GetPositionMonInner(client->pokemonCon, args[0]);
                NotifyMonCaught(client->mainModule, mon);
                (*seq)++;
            } else {
                return TRUE;
            }
        }
        break;
    case BALL_THROW_SEQUENCE_CAUGHT_MESSAGE:
        if (!GFL_SoundBGMIsPlaying()) {
            BattleViewEffect_Resume();
            GFL_SoundBGMPlay(SEQ_BGM_WIN1, 0xffff);
            SkipExitBGMFadeOut(client->mainModule);
            if (args[3]) {
                mon = PokemonCon_GetPositionMonInner(client->pokemonCon, args[0]);
                BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_STD, 0x42);
                BattleView_StringParam_AddArg(&client->stringParam, GetMonID(mon));
                BattleViewCore_StartMessage(client->viewCore, &client->stringParam);
                (*seq)++;
            } else {
                return TRUE;
            }
        }
        break;
    case BALL_THROW_SEQUENCE_WAIT_CAUGHT_MESSAGE:
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            (*seq)++;
        }
        break;
    default:
        return TRUE;
    }
    return FALSE;
}

// The steps of BattleClient_ScBallThrowTrainer: throw the ball, then show its message and wait for it
enum {
    BALL_TRAINER_SEQUENCE_START,
    BALL_TRAINER_SEQUENCE_MESSAGE,
    BALL_TRAINER_SEQUENCE_WAIT_MESSAGE,
};

static BOOL BattleClient_ScBallThrowTrainer(BattleClient *client, s32 *seq, const u32 *args) {
    switch (*seq) {
    case BALL_TRAINER_SEQUENCE_START:
        BattleViewEffect_StartEffect23D(BattlePositionToViewPosition(client->mainModule, args[0]), args[1]);
        (*seq)++;
        break;
    case BALL_TRAINER_SEQUENCE_MESSAGE:
        if (!BattleViewEffect_IsBusy()) {
            BattleView_StringParam_Setup(&client->stringParam, BATTLE_VIEW_STRING_STD, 0x43);
            BattleViewCore_StartMessage(client->viewCore, &client->stringParam);
            (*seq)++;
        }
        break;
    case BALL_TRAINER_SEQUENCE_WAIT_MESSAGE:
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The steps of BattleClient_ScRotation: rotate the party, then, unless the rotation stayed, show its message and
// wait for it
enum {
    ROTATION_COMMAND_SEQUENCE_START,
    ROTATION_COMMAND_SEQUENCE_MESSAGE,
    ROTATION_COMMAND_SEQUENCE_WAIT_MESSAGE,
};

static BOOL BattleClient_ScRotation(BattleClient *client, s32 *seq, const u32 *args) {
    switch (*seq) {
    case ROTATION_COMMAND_SEQUENCE_START: {
        u8 clientId = args[0];
        u8 result = args[1];

        BattleParty_Rotate(GetPartyData(client->pokemonCon, clientId), result, NULL, NULL);
        BattleViewCore_StartRotation(client->viewCore, clientId, result);
        (*seq)++;
        break;
    }
    case ROTATION_COMMAND_SEQUENCE_MESSAGE:
        if (BattleViewCore_WaitRotation(client->viewCore)) {
            u8 result = args[1];
            u8 isNpc;
            u16 message;

            if (result == BATTLE_VIEW_EFFECT_ROTATE_NONE) {
                return TRUE;
            }
            isNpc = IsClientNPCTrainer(client->mainModule, args[0]);
            if (result == BATTLE_VIEW_EFFECT_ROTATE_THIRD) {
                message = isNpc ? 0x26 : 0x27;
            } else {
                message = isNpc ? 0x28 : 0x29;
            }
            BattleViewCore_StartMessageStd(client->viewCore, message, args);
            (*seq)++;
        }
        break;
    case ROTATION_COMMAND_SEQUENCE_WAIT_MESSAGE:
        if (BattleViewCore_WaitMessage(client->viewCore)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The steps of BattleClient_ScChangeAbility: show the ability window, change the ability, then update the window
enum {
    CHANGE_ABILITY_SEQUENCE_SHOW,
    CHANGE_ABILITY_SEQUENCE_UPDATE,
    CHANGE_ABILITY_SEQUENCE_WAIT_UPDATE,
};

static BOOL BattleClient_ScChangeAbility(BattleClient *client, s32 *seq, const u32 *args) {
    u8 monId = args[0];
    u8 pos = MonIDToBattlePosition(client->mainModule, client->pokemonCon, monId);

    switch (*seq) {
    case CHANGE_ABILITY_SEQUENCE_SHOW:
        if (BattleClient_IsChapterSkipping(client)) {
            ChangeAbility(GetPokemonParam(client->pokemonCon, monId), args[1]);
            return TRUE;
        }
        BattleViewCore_ShowAbilityWindow(client->viewCore, pos, 0);
        (*seq)++;
        break;
    case CHANGE_ABILITY_SEQUENCE_UPDATE:
        if (BattleViewCore_WaitShowAbilityWindow(client->viewCore, pos)) {
            ChangeAbility(GetPokemonParam(client->pokemonCon, monId), args[1]);
            BattleViewCore_UpdateAbilityWindow(client->viewCore, pos);
            (*seq)++;
        }
        break;
    case CHANGE_ABILITY_SEQUENCE_WAIT_UPDATE:
        if (BattleViewCore_WaitUpdateAbilityWindow(client->viewCore, pos)) {
            (*seq)++;
        }
        break;
    default:
        return TRUE;
    }
    return FALSE;
}

// The steps of BattleClient_ScSwapAbility: show the first ability window, the second, swap the abilities and
// update both windows
enum {
    SWAP_ABILITY_SEQUENCE_SHOW_FIRST,
    SWAP_ABILITY_SEQUENCE_SHOW_SECOND,
    SWAP_ABILITY_SEQUENCE_WAIT_SHOW,
    SWAP_ABILITY_SEQUENCE_CHANGE,
    SWAP_ABILITY_SEQUENCE_UPDATE_FIRST,
    SWAP_ABILITY_SEQUENCE_UPDATE_SECOND,
    SWAP_ABILITY_SEQUENCE_WAIT_UPDATE,
};

static BOOL BattleClient_ScSwapAbility(BattleClient *client, s32 *seq, const u32 *args) {
    u8 monId1 = args[0];
    u8 monId2 = args[1];
    u16 ability1 = args[2];
    u16 ability2 = args[3];
    u8 position1 = MonIDToBattlePosition(client->mainModule, client->pokemonCon, monId1);
    u8 pos2 = MonIDToBattlePosition(client->mainModule, client->pokemonCon, monId2);
    BattleMon *mon1 = GetPokemonParam(client->pokemonCon, monId1);
    BattleMon *mon2 = GetPokemonParam(client->pokemonCon, monId2);

    switch (*seq) {
    case SWAP_ABILITY_SEQUENCE_SHOW_FIRST:
        if (BattleClient_IsChapterSkipping(client)) {
            ChangeAbility(mon1, ability1);
            ChangeAbility(mon2, ability2);
            return TRUE;
        }
        if (IsAllyMonID(monId1, monId2)) {
            ChangeAbility(mon1, ability1);
            ChangeAbility(mon2, ability2);
            return TRUE;
        }
        BattleViewCore_ShowAbilityWindow(client->viewCore, position1, 0);
        sSwapTimer = 8;
        (*seq)++;
        break;
    case SWAP_ABILITY_SEQUENCE_SHOW_SECOND:
        BattleViewCore_WaitShowAbilityWindow(client->viewCore, position1);
        if (sSwapTimer != 0) {
            sSwapTimer--;
        } else {
            BattleViewCore_ShowAbilityWindow(client->viewCore, pos2, 0);
            (*seq)++;
        }
        break;
    case SWAP_ABILITY_SEQUENCE_WAIT_SHOW: {
        u8 done1 = BattleViewCore_WaitShowAbilityWindow(client->viewCore, position1);
        u8 done2 = BattleViewCore_WaitShowAbilityWindow(client->viewCore, pos2);

        if (done1 && done2) {
            (*seq)++;
        }
        break;
    }
    case SWAP_ABILITY_SEQUENCE_CHANGE:
        ChangeAbility(mon1, ability1);
        ChangeAbility(mon2, ability2);
        sSwapTimer = 0;
        (*seq)++;
        break;
    case SWAP_ABILITY_SEQUENCE_UPDATE_FIRST:
        if (++sSwapTimer > 8) {
            BattleViewCore_UpdateAbilityWindow(client->viewCore, position1);
            (*seq)++;
        }
        break;
    case SWAP_ABILITY_SEQUENCE_UPDATE_SECOND:
        if (BattleViewCore_WaitUpdateAbilityWindow(client->viewCore, position1)) {
            BattleViewCore_UpdateAbilityWindow(client->viewCore, pos2);
            (*seq)++;
        }
        break;
    case SWAP_ABILITY_SEQUENCE_WAIT_UPDATE:
        if (BattleViewCore_WaitUpdateAbilityWindow(client->viewCore, pos2)) {
            (*seq)++;
        }
        break;
    default:
        return TRUE;
    }
    return FALSE;
}

// The steps of BattleClient_ScIllusionBreak: break the illusion, then wait for the animation
enum {
    ILLUSION_SEQUENCE_START,
    ILLUSION_SEQUENCE_WAIT,
};

static BOOL BattleClient_ScIllusionBreak(BattleClient *client, s32 *seq, const u32 *args) {
    switch (*seq) {
    case ILLUSION_SEQUENCE_START: {
        u8 monId = args[0];
        u8 pos = MonIDToBattlePosition(client->mainModule, client->pokemonCon, monId);
        BattleMon *mon = GetPokemonParam(client->pokemonCon, monId);
        BOOL skip = BattleClient_IsChapterSkipping(client);

        IllusionBreak(mon);
        BattleViewCore_StartIllusionBreak(client->viewCore, pos, skip);
        (*seq)++;
        break;
    }
    case ILLUSION_SEQUENCE_WAIT:
        if (BattleViewCore_WaitIllusionBreak(client->viewCore)) {
            (*seq)++;
        }
        break;
    default:
        return TRUE;
    }
    return FALSE;
}

static BOOL BattleClient_ScEffect(BattleClient *client, s32 *seq, const u32 *args) {
    if (*seq == 0) {
        if (BattleClient_IsChapterSkipping(client)) {
            return TRUE;
        }
        BattleViewEffect_Start(args[0]);
        (*seq)++;
    } else if (!BattleViewEffect_IsBusy()) {
        return TRUE;
    }
    return FALSE;
}

static BOOL BattleClient_ScEffectByPosition(BattleClient *client, s32 *seq, const u32 *args) {
    u8 pos = BattlePositionToViewPosition(client->mainModule, args[0]);

    if (*seq == 0) {
        if (BattleClient_IsChapterSkipping(client)) {
            return TRUE;
        }
        if (!IsBattleSceneOff(client->mainModule) && IsStatEffectId(args[1])) {
            return TRUE;
        }
        BattleViewCore_StartPositionEffect(client->viewCore, pos, args[1]);
        (*seq)++;
    } else if (BattleViewCore_WaitPositionEffect(client->viewCore)) {
        return TRUE;
    }
    return FALSE;
}

static BOOL BattleClient_ScEffectBetweenPosition(BattleClient *client, s32 *seq, const u32 *args) {
    if (*seq == 0) {
        u8 position1;

        if (BattleClient_IsChapterSkipping(client)) {
            return TRUE;
        }
        position1 = BattlePositionToViewPosition(client->mainModule, args[0]);
        BattleViewCore_StartAtkDefEffect(client->viewCore, position1,
                                         BattlePositionToViewPosition(client->mainModule, args[1]), args[2]);
        (*seq)++;
    } else if (BattleViewCore_WaitAtkDefEffect(client->viewCore)) {
        return TRUE;
    }
    return FALSE;
}

// The steps of BattleClient_ScChangeForm: change the form, then wait for the animation
enum {
    CHANGE_FORM_SEQUENCE_START,
    CHANGE_FORM_SEQUENCE_WAIT,
};

static BOOL BattleClient_ScChangeForm(BattleClient *client, s32 *seq, const u32 *args) {
    switch (*seq) {
    case CHANGE_FORM_SEQUENCE_START: {
        u8 pos = BattlePositionToViewPosition(client->mainModule,
                                              MonIDToBattlePosition(client->mainModule, client->pokemonCon, args[0]));

        ChangeForm(GetPokemonParam(client->pokemonCon, args[0]), args[1]);
        BattleViewCore_StartFormChange(client->viewCore, pos);
        (*seq)++;
        break;
    }
    case CHANGE_FORM_SEQUENCE_WAIT:
        if (BattleViewCore_WaitFormChange(client->viewCore)) {
            (*seq)++;
        }
        break;
    default:
        return TRUE;
    }
    return FALSE;
}

// The steps of BattleClient_ScAbilityPopupIn: show the ability window, then wait for it
enum {
    ABILITY_POPUP_IN_SEQUENCE_SHOW,
    ABILITY_POPUP_IN_SEQUENCE_WAIT,
};

static BOOL BattleClient_ScAbilityPopupIn(BattleClient *client, s32 *seq, const u32 *args) {
    u8 pos = MonIDToBattlePosition(client->mainModule, client->pokemonCon, args[0]);

    switch (*seq) {
    case ABILITY_POPUP_IN_SEQUENCE_SHOW:
        if (BattleClient_IsChapterSkipping(client)) {
            return TRUE;
        }
        BattleViewCore_ShowAbilityWindow(client->viewCore, pos, 1);
        (*seq)++;
        break;
    case ABILITY_POPUP_IN_SEQUENCE_WAIT:
        if (BattleViewCore_WaitShowAbilityWindow(client->viewCore, pos)) {
            (*seq)++;
        }
        break;
    default:
        return TRUE;
    }
    return FALSE;
}

// The steps of BattleClient_ScAbilityPopupOut: hide the ability window, then wait for it
enum {
    ABILITY_POPUP_OUT_SEQUENCE_HIDE,
    ABILITY_POPUP_OUT_SEQUENCE_WAIT,
};

static BOOL BattleClient_ScAbilityPopupOut(BattleClient *client, s32 *seq, const u32 *args) {
    u8 pos = MonIDToBattlePosition(client->mainModule, client->pokemonCon, args[0]);

    switch (*seq) {
    case ABILITY_POPUP_OUT_SEQUENCE_HIDE:
        BattleViewCore_HideAbilityWindow(client->viewCore, pos);
        (*seq)++;
        break;
    case ABILITY_POPUP_OUT_SEQUENCE_WAIT:
        if (BattleViewCore_WaitHideAbilityWindow(client->viewCore, pos)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static BOOL BattleClient_ScOpSubtractHp(BattleClient *client, s32 *seq, const u32 *args) {
    HPSub(GetPokemonParam(client->pokemonCon, args[0]), args[1]);
    return TRUE;
}

static BOOL BattleClient_ScOpAddHp(BattleClient *client, s32 *seq, const u32 *args) {
    HPAdd(GetPokemonParam(client->pokemonCon, args[0]), args[1]);
    return TRUE;
}

static BOOL BattleClient_ScOpSubtractPP(BattleClient *client, s32 *seq, const u32 *args) {
    u8 moveIdx = args[1];
    u8 amount = args[2];
    BattleMon *mon = GetPokemonParam(client->pokemonCon, args[0]);

    Move_DecrementPP(mon, moveIdx, amount);
    return TRUE;
}

static BOOL BattleClient_ScOpSubtractOriginalPP(BattleClient *client, s32 *seq, const u32 *args) {
    u8 moveIdx = args[1];
    u8 amount = args[2];
    BattleMon *mon = GetPokemonParam(client->pokemonCon, args[0]);

    Move_DecrementPP_Org(mon, moveIdx, amount);
    return TRUE;
}

static BOOL BattleClient_ScOpSetMoveUsed(BattleClient *client, s32 *seq, const u32 *args) {
    u8 moveIdx = args[1];
    BattleMon *mon = GetPokemonParam(client->pokemonCon, args[0]);

    Move_SetUsed(mon, moveIdx);
    return TRUE;
}

static BOOL BattleClient_ScOpZeroHp(BattleClient *client, s32 *seq, const u32 *args) {
    HPZero(GetPokemonParam(client->pokemonCon, args[0]));
    return TRUE;
}

static BOOL BattleClient_ScOpAddPP(BattleClient *client, s32 *seq, const u32 *args) {
    Move_IncrementPP(GetPokemonParam(client->pokemonCon, args[0]), args[1], args[2]);
    return TRUE;
}

static BOOL BattleClient_ScOpAddOriginalPP(BattleClient *client, s32 *seq, const u32 *args) {
    Move_IncrementPP_Org(GetPokemonParam(client->pokemonCon, args[0]), args[1], args[2]);
    return TRUE;
}

static BOOL BattleClient_ScOpRaiseStatStage(BattleClient *client, s32 *seq, const u32 *args) {
    BattleMon_RaiseStatStage(GetPokemonParam(client->pokemonCon, args[0]), args[1], args[2]);
    return TRUE;
}

static BOOL BattleClient_ScOpLowerStatStage(BattleClient *client, s32 *seq, const u32 *args) {
    BattleMon_LowerStatStage(GetPokemonParam(client->pokemonCon, args[0]), args[1], args[2]);
    return TRUE;
}

static BOOL BattleClient_ScOpSetStatStages(BattleClient *client, s32 *seq, const u32 *args) {
    BattleMon *mon = GetPokemonParam(client->pokemonCon, args[0]);

    BattleMon_SetStatStage(mon, 1, args[1]);
    BattleMon_SetStatStage(mon, 2, args[2]);
    BattleMon_SetStatStage(mon, 3, args[3]);
    BattleMon_SetStatStage(mon, 4, args[4]);
    BattleMon_SetStatStage(mon, 5, args[5]);
    BattleMon_SetStatStage(mon, 6, args[6]);
    BattleMon_SetStatStage(mon, 7, args[7]);
    return TRUE;
}

static BOOL BattleClient_ScOpRecoverStatStages(BattleClient *client, s32 *seq, const u32 *args) {
    StatStageRecover(GetPokemonParam(client->pokemonCon, args[0]));
    return TRUE;
}

static BOOL BattleClient_ScOpResetStatStages(BattleClient *client, s32 *seq, const u32 *args) {
    StatStageReset(GetPokemonParam(client->pokemonCon, args[0]));
    return TRUE;
}

static BOOL BattleClient_ScOpAddCritStage(BattleClient *client, s32 *seq, const u32 *args) {
    BattleMon_AddCritStage(GetPokemonParam(client->pokemonCon, args[0]), args[1]);
    return TRUE;
}

static BOOL BattleClient_ScOpSetCondition(BattleClient *client, s32 *seq, const u32 *args) {
    BattleMon *mon = GetPokemonParam(client->pokemonCon, args[0]);
    BattleCondition value;

    value.raw = args[2];
    SetMoveCondition(mon, args[1], value);
    return TRUE;
}

static BOOL BattleClient_ScOpCureCondition(BattleClient *client, s32 *seq, const u32 *args) {
    CureCondition(GetPokemonParam(client->pokemonCon, args[0]));
    return TRUE;
}

static BOOL BattleClient_ScOpCureMoveCondition(BattleClient *client, s32 *seq, const u32 *args) {
    CureMoveCondition(GetPokemonParam(client->pokemonCon, args[0]), args[1]);
    return TRUE;
}

static BOOL BattleClient_ScOpSendIn(BattleClient *client, s32 *seq, const u32 *args) {
    u8 position1 = client->commandArgs[1];
    u8 pos2 = client->commandArgs[2];
    BattleParty *party = GetPartyData(client->pokemonCon, (u8)client->commandArgs[0]);
    BattleMon *mon;

    if (position1 != pos2) {
        BattleParty_Swap(party, position1, pos2);
    }
    mon = BattleParty_GetMon(party, position1);
    BattleMon_SetAppearTurn(mon, args[3]);
    BattleMon_ClearForSwitchIn(mon);
    return TRUE;
}

static BOOL BattleClient_ScOpChangeType(BattleClient *client, s32 *seq, const u32 *args) {
    ChangePokemonType(GetPokemonParam(client->pokemonCon, args[0]), args[1]);
    return TRUE;
}

static BOOL BattleClient_ScOpConditionTurnCheck(BattleClient *client, s32 *seq, const u32 *args) {
    u8 monIds[6];
    u32 numberMons = args[0];
    u32 i;
    u32 numberConditions = args[1];
    u32 j;

    BattleCalculation_UnpackMonIDs(args[2], monIds);
    for (i = 0; i < numberConditions; i++) {
        u32 condition = GetConditionByIndex(i);

        if (condition == 0) {
            break;
        }
        for (j = 0; j < numberMons; j++) {
            BattleMon *mon = GetPokemonParam(client->pokemonCon, monIds[j]);

            if (!IsFainted(mon)) {
                BattleMon_TickCondition(mon, condition, NULL, NULL);
            }
        }
    }
    return TRUE;
}

static BOOL BattleClient_ScOpConsumeItem(BattleClient *client, s32 *seq, const u32 *args) {
    ConsumeItem(GetPokemonParam(client->pokemonCon, args[0]), args[1]);
    return TRUE;
}

static BOOL BattleClient_ScOpUpdateUsedMove(BattleClient *client, s32 *seq, const u32 *args) {
    BattleMon_SetPreviousMove(GetPokemonParam(client->pokemonCon, args[0]), args[1], args[2], args[3], args[4],
                              args[5]);
    return TRUE;
}

static BOOL BattleClient_ScOpSetConditionFlag(BattleClient *client, s32 *seq, const u32 *args) {
    BattleMon_SetConditionFlag(GetPokemonParam(client->pokemonCon, args[0]), args[1]);
    return TRUE;
}

static BOOL BattleClient_ScOpClearConditionFlag(BattleClient *client, s32 *seq, const u32 *args) {
    BattleMon_ClearConditionFlag(GetPokemonParam(client->pokemonCon, args[0]), args[1]);
    return TRUE;
}

static BOOL BattleClient_ScOpSetTurnFlag(BattleClient *client, s32 *seq, const u32 *args) {
    BattleMon_SetTurnFlag(GetPokemonParam(client->pokemonCon, args[0]), args[1]);
    return TRUE;
}

static BOOL BattleClient_ScOpClearTurnFlag(BattleClient *client, s32 *seq, const u32 *args) {
    BattleMon_ClearTurnFlag(GetPokemonParam(client->pokemonCon, args[0]), args[1]);
    return TRUE;
}

static BOOL BattleClient_ScOpChangeAbility(BattleClient *client, s32 *seq, const u32 *args) {
    ChangeAbility(GetPokemonParam(client->pokemonCon, args[0]), args[1]);
    return TRUE;
}

static BOOL BattleClient_ScOpSetItem(BattleClient *client, s32 *seq, const u32 *args) {
    SetItem(GetPokemonParam(client->pokemonCon, args[0]), args[1]);
    return TRUE;
}

static BOOL BattleClient_ScOpUpdateMove(BattleClient *client, s32 *seq, const u32 *args) {
    Move_UpdateID(GetPokemonParam(client->pokemonCon, args[0]), args[1], args[4], args[2], args[3]);
    return TRUE;
}

static BOOL BattleClient_ScOpClearForSwitch(BattleClient *client, s32 *seq, const u32 *args) {
    Clear_ForSwitch(GetPokemonParam(client->pokemonCon, args[0]));
    return TRUE;
}

static BOOL BattleClient_ScOpAddFieldEffect(BattleClient *client, s32 *seq, const u32 *args) {
    BattleCondition value;

    value.raw = args[1];
    FieldStatusaddEffectCore(client->field, args[0], value, 0);
    return TRUE;
}

static BOOL BattleClient_ScOpAddFieldEffectDependMon(BattleClient *client, s32 *seq, const u32 *args) {
    BattleField_AddDependPokemon(client->field, args[0], args[1]);
    return TRUE;
}

static BOOL BattleClient_ScOpRemoveFieldEffectDependMon(BattleClient *client, s32 *seq, const u32 *args) {
    BattleField_RemoveDependPokemon(client->field, args[0]);
    return TRUE;
}

static BOOL BattleClient_ScOpRemoveFieldEffect(BattleClient *client, s32 *seq, const u32 *args) {
    BattleField_RemoveEffect(client->field, args[0]);
    return TRUE;
}

static BOOL BattleClient_ScOpSetCounter(BattleClient *client, s32 *seq, const u32 *args) {
    COUNTER_Set(GetPokemonParam(client->pokemonCon, args[0]), args[1], args[2]);
    return TRUE;
}

static BOOL BattleClient_ScOpBatonPass(BattleClient *client, s32 *seq, const u32 *args) {
    BattleMon *source = GetPokemonParam(client->pokemonCon, args[0]);

    CopyBatonPassParams(GetPokemonParam(client->pokemonCon, args[1]), source);
    return TRUE;
}

static BOOL BattleClient_ScOpCreateSubstitute(BattleClient *client, s32 *seq, const u32 *args) {
    BattleMon_SetSubstituteHP(GetPokemonParam(client->pokemonCon, args[0]), args[1]);
    return TRUE;
}

static BOOL BattleClient_ScOpDeleteSubstitute(BattleClient *client, s32 *seq, const u32 *args) {
    ResetSpecialActorPriority(GetPokemonParam(client->pokemonCon, args[0]));
    return TRUE;
}

static BOOL BattleClient_ScOpAddShooterEnergy(BattleClient *client, s32 *seq, const u32 *args) {
    u8 clientId = args[0];
    u8 value = args[1];

    if (clientId == client->clientId) {
        BattleClient_AddShooterEnergy(client, value);
    } else {
        AddClientShooterEnergy(client->mainModule, clientId, value);
    }
    return TRUE;
}

static BOOL BattleClient_ScOpSetupIllusion(BattleClient *client, s32 *seq, const u32 *args) {
    u8 clientId = args[0];

    UpdatePartyIllusionDisguises(client->mainModule, GetPartyData(client->pokemonCon, clientId), clientId);
    return TRUE;
}

static BOOL BattleClient_ScOpClearConsumedItem(BattleClient *client, s32 *seq, const u32 *args) {
    ClearConsumedItem(GetPokemonParam(client->pokemonCon, args[0]));
    return TRUE;
}

static BOOL BattleClient_ScOpCureMonDependentConditions(BattleClient *client, s32 *seq, const u32 *args) {
    BattleMon_CureConditionsFromMon(GetPokemonParam(client->pokemonCon, args[0]), (u8)args[1]);
    return TRUE;
}

static BOOL BattleClient_ScOpAddDamageRecord(BattleClient *client, s32 *seq, const u32 *args) {
    BattleMon *mon = GetPokemonParam(client->pokemonCon, args[0]);
    BattleMonDamageRecord record;

    BattleMonDamageRecord_Init(&record, args[1], args[2], args[4], args[3], args[5]);
    BattleMon_AddDamageRecord(mon, &record);
    return TRUE;
}

static BOOL BattleClient_ScOpTurnCheck(BattleClient *client, s32 *seq, const u32 *args) {
    BattleMon *mon = GetPokemonParam(client->pokemonCon, args[0]);

    BattleMon_EndTurn(mon);
    ComboMove_ClearParam(mon);
    return TRUE;
}

static BOOL BattleClient_ScOpFieldTurnCheck(BattleClient *client, s32 *seq, const u32 *args) {
    BattleField_TurnCheck(client->field, NULL, NULL);
    return TRUE;
}

static BOOL BattleClient_ScOpSetBaseStat(BattleClient *client, s32 *seq, const u32 *args) {
    u32 stat = args[1];
    BattleMon *mon = GetPokemonParam(client->pokemonCon, args[0]);

    SetBaseStatus(mon, stat, args[2]);
    return TRUE;
}

static BOOL BattleClient_ScOpSetWeight(BattleClient *client, s32 *seq, const u32 *args) {
    SetWeight(GetPokemonParam(client->pokemonCon, args[0]), args[1]);
    return TRUE;
}

u8 BattleClient_GetClientId(BattleClient *client) {
    return client->clientId;
}

BattleParty *BattleClient_GetParty(BattleClient *client) {
    return client->party;
}

u8 BattleClient_GetWeather(BattleClient *client) {
    return BattleField_GetWeather(client->field);
}

u16 BattleClient_GetAudienceSize(BattleClient *client) {
    return client->studio.audienceCount;
}

u32 BattleClient_GetAudienceMask(BattleClient *client) {
    return client->studio.audienceMask;
}

u8 BattleClient_GetShooterEnergy(BattleClient *client) {
    return client->shooterEnergy;
}

static void BattleClient_LoadAIItems(BattleClient *client) {
    u32 i;

    for (i = 0; i < 4; i++) {
        client->aiItems[i] = GetClientTrainerItem(client->mainModule, client->clientId, i);
    }
}

static u16 AICheckItemUse(BattleClient *client, BattleMon *mon, BattleParty *party) {
    u8 numberMons = GetNumberMonsInParty(party);
    u32 i;

    if (CheckCondition(mon, CONDITION_EMBARGO)) {
        return 0;
    }
    for (i = 0; i < 4; i++) {
        if (sAIItemMaxMons[i] < numberMons) {
            break;
        }
        if (client->aiItems[i] != 0) {
            BOOL use = FALSE;

            if (ItemGetParam(client->aiItems[i], ITEM_PARAM_HP_RESTORE)) {
                if (GetBattleMonStat(mon, BATTLEMON_HP) > DivideMaxHp(mon, 4)) {
                    continue;
                }
                use = TRUE;
            } else if (IsXItem(client->aiItems[i], mon)) {
                use = TRUE;
            } else if (IsStatusCureItem(client->aiItems[i], mon)) {
                use = TRUE;
            }
            if (use) {
                u16 *slot = &client->aiItems[i];
                u16 item = *slot;

                *slot = 0;
                return item;
            }
        }
    }
    return 0;
}

static const BattleClientItemStat sXItems[6] = {
    { ITEM_PARAM_ATTACK_STAGES, BATTLEMON_ATTACK_STAGE },
    { ITEM_PARAM_DEFENSE_STAGES, BATTLEMON_DEFENSE_STAGE },
    { ITEM_PARAM_SPECIAL_ATTACK_STAGES, BATTLEMON_SP_ATTACK_STAGE },
    { ITEM_PARAM_SPECIAL_DEFENSE_STAGES, BATTLEMON_SP_DEFENSE_STAGE },
    { ITEM_PARAM_SPEED_STAGES, BATTLEMON_SPEED_STAGE },
    { ITEM_PARAM_ACCURACY_STAGES, BATTLEMON_ACCURACY_STAGE },
};

static BOOL IsXItem(u16 item, BattleMon *mon) {
    u32 i;

    for (i = 0; i < NELEMS(sXItems); i++) {
        if (ItemGetParam(item, sXItems[i].param) && IsStatChangeValid(mon, sXItems[i].stat, 1)) {
            return TRUE;
        }
    }
    if (ItemGetParam(item, ITEM_PARAM_CRIT_STAGES) && BattleMon_GetCritStage(mon) == 0) {
        return TRUE;
    }
    return FALSE;
}

static const BattleClientItemCondition sCureItems[7] = {
    { ITEM_PARAM_SLEEP_HEAL, CONDITION_SLEEP },         { ITEM_PARAM_POISON_HEAL, CONDITION_POISON },
    { ITEM_PARAM_BURN_HEAL, CONDITION_BURN },           { ITEM_PARAM_FREEZE_HEAL, CONDITION_FREEZE },
    { ITEM_PARAM_PARALYSIS_HEAL, CONDITION_PARALYSIS }, { ITEM_PARAM_CONFUSION_HEAL, CONDITION_CONFUSION },
    { ITEM_PARAM_INFATUATION_HEAL, CONDITION_ATTRACT },
};

static BOOL IsStatusCureItem(u16 item, BattleMon *mon) {
    u32 i;

    for (i = 0; i < NELEMS(sCureItems); i++) {
        if (ItemGetParam(item, sCureItems[i].param) && CheckCondition(mon, sCureItems[i].condition)) {
            return TRUE;
        }
    }
    return FALSE;
}

static void RecordPlayer_Init(BattleClientRecordPlayer *recordPlayer) {
    recordPlayer->result = RECORD_PLAYER_RESULT_NONE;
    recordPlayer->seq = RECORD_PLAYER_SEQUENCE_INPUT;
    recordPlayer->chapterReached = FALSE;
    recordPlayer->quitStarted = FALSE;
    recordPlayer->quitDone = FALSE;
    recordPlayer->chapter = 0;
    recordPlayer->skipping = FALSE;
    recordPlayer->skipTarget = 0;
    recordPlayer->locked = FALSE;
    recordPlayer->maxChapter = 0;
    recordPlayer->dataEnd = FALSE;
    recordPlayer->skipCount = 0;
    recordPlayer->quitTimer = 0;
}

static void RecordPlayer_SetMaxChapter(BattleClientRecordPlayer *recordPlayer, u32 maxChapter) {
    recordPlayer->maxChapter = maxChapter;
}

static BOOL RecordPlayer_IsQuitDone(BattleClientRecordPlayer *recordPlayer) {
    return recordPlayer->quitDone;
}

static void RecordPlayer_ReachChapter(BattleClientRecordPlayer *recordPlayer) {
    recordPlayer->chapterReached = TRUE;
}

static u32 RecordPlayer_GetResult(BattleClientRecordPlayer *recordPlayer) {
    return recordPlayer->result;
}

static void RecordPlayer_StartSkip(BattleClientRecordPlayer *recordPlayer, u32 target) {
    recordPlayer->skipping = TRUE;
    recordPlayer->skipCount = 0;
    recordPlayer->skipTarget = target;
    recordPlayer->quitStarted = FALSE;
    recordPlayer->quitDone = FALSE;
}

static void RecordPlayer_EndSkip(BattleClientRecordPlayer *recordPlayer) {
    recordPlayer->seq = RECORD_PLAYER_SEQUENCE_INPUT;
    recordPlayer->skipping = FALSE;
}

static BOOL RecordPlayer_IsSkipDone(BattleClientRecordPlayer *recordPlayer) {
    if (recordPlayer->skipCount == recordPlayer->skipTarget) {
        return TRUE;
    }
    return FALSE;
}

static u32 RecordPlayer_GetSkipTarget(BattleClientRecordPlayer *recordPlayer) {
    return recordPlayer->skipTarget;
}

static BOOL RecordPlayer_TryLock(BattleClientRecordPlayer *recordPlayer) {
    if (recordPlayer->quitStarted) {
        return FALSE;
    }
    recordPlayer->locked = TRUE;
    return TRUE;
}

static void RecordPlayer_Unlock(BattleClientRecordPlayer *recordPlayer) {
    recordPlayer->locked = FALSE;
}

static void RecordPlayer_SetDataEnd(BattleClientRecordPlayer *recordPlayer) {
    recordPlayer->dataEnd = TRUE;
}

static void RecordPlayer_Update(BattleClient *client, BattleClientRecordPlayer *recordPlayer) {
    if (client->clientType == BATTLE_CLIENT_TYPE_RECORD_PLAY && !recordPlayer->locked && !recordPlayer->dataEnd &&
        recordPlayer->maxChapter != 0) {
        BOOL update = FALSE;

        if (recordPlayer->chapterReached) {
            recordPlayer->chapterReached = FALSE;
            if (!recordPlayer->skipping) {
                if (recordPlayer->chapter < recordPlayer->maxChapter &&
                    recordPlayer->seq == RECORD_PLAYER_SEQUENCE_INPUT) {
                    recordPlayer->chapter++;
                    if (recordPlayer->quitTimer == 0) {
                        recordPlayer->skipTarget = recordPlayer->chapter;
                    }
                    update = TRUE;
                }
            } else {
                if (recordPlayer->skipCount < recordPlayer->skipTarget) {
                    recordPlayer->skipCount++;
                    if (recordPlayer->skipCount == recordPlayer->skipTarget) {
                        recordPlayer->chapter = recordPlayer->skipTarget;
                        if (client->viewCore != NULL) {
                            BattleViewCore_ShowRecorderChapter(client->viewCore, recordPlayer->chapter,
                                                               recordPlayer->skipTarget);
                        }
                    }
                }
                return;
            }
        }
        if (recordPlayer->chapter != 0 && client->viewCore != NULL) {
            switch (recordPlayer->seq) {
            case RECORD_PLAYER_SEQUENCE_INPUT: {
                u32 input = BattleViewCore_CheckRecorderInput(client->viewCore);
                BOOL changed = FALSE;

                switch (input) {
                case BATTLE_VIEW_RECORDER_QUIT:
                    recordPlayer->result = RECORD_PLAYER_RESULT_QUIT;
                    BattleViewCore_StartFadeOut(client->viewCore);
                    recordPlayer->quitStarted = TRUE;
                    recordPlayer->seq = RECORD_PLAYER_SEQUENCE_FADE_OUT;
                    BattleViewCore_ShowRecorderMessage(client->viewCore, recordPlayer->chapter,
                                                       BATTLE_VIEW_RECORDER_MESSAGE_PAUSED);
                    SetRecordPlayQuit(client->mainModule);
                    SetFastestTextSpeed(client->mainModule);
                    GFL_SoundBGMFadeOut(30);
                    GFL_SoundPlayerSetMuteStateEx(0, 0x3e);
                    PokemonVoice_SetMasterVolume(0);
                    BattleViewEffect_ReleaseVoices();
                    SkipExitBGMFadeOut(client->mainModule);
                    break;
                case BATTLE_VIEW_RECORDER_PREVIOUS:
                    if (recordPlayer->skipTarget > 1) {
                        recordPlayer->skipTarget--;
                        changed = TRUE;
                    }
                    recordPlayer->quitTimer = 45;
                    break;
                case BATTLE_VIEW_RECORDER_NEXT:
                    if (recordPlayer->skipTarget < recordPlayer->maxChapter) {
                        recordPlayer->skipTarget++;
                        changed = TRUE;
                    }
                    recordPlayer->quitTimer = 45;
                    break;
                }
                if (changed || update) {
                    BattleViewCore_ShowRecorderChapter(client->viewCore, recordPlayer->chapter,
                                                       recordPlayer->skipTarget);
                }
                if (recordPlayer->quitTimer != 0) {
                    recordPlayer->quitTimer--;
                    if (recordPlayer->quitTimer == 0) {
                        recordPlayer->result = RECORD_PLAYER_RESULT_SKIP;
                        BattleViewCore_StartFadeOut(client->viewCore);
                        recordPlayer->quitStarted = TRUE;
                        recordPlayer->seq = RECORD_PLAYER_SEQUENCE_FADE_OUT;
                        GFL_SoundBGMFadeOut(30);
                        GFL_SoundPlayerSetMuteStateEx(0, 0x3e);
                        PokemonVoice_SetMasterVolume(0);
                        BattleViewEffect_ReleaseVoices();
                    }
                }
                break;
            }
            case RECORD_PLAYER_SEQUENCE_FADE_OUT:
                if (BattleViewCore_WaitFadeOut(client->viewCore)) {
                    recordPlayer->quitDone = TRUE;
                    recordPlayer->seq = RECORD_PLAYER_SEQUENCE_DONE;
                }
                break;
            case RECORD_PLAYER_SEQUENCE_DONE:
                break;
            }
        }
    }
}

static void Studio_PlayAudienceSE(BattleClientStudioWork *studio, u32 reaction) {
    static const BattleClientAudienceSE sAudienceSE[9] = {
        { 0, 0 },         { 0x8c1, 0x8c1 }, { 0x8c5, 0x8c6 }, { 0x8c7, 0x8c8 }, { 0x8c9, 0x8ca },
        { 0x8bf, 0x8c0 }, { 0x8c3, 0x8c4 }, { 0x8cb, 0x8cc }, { 0x8cd, 0x8ce },
    };

    if (studio->audienceCount < 12) {
        if (sAudienceSE[reaction].se != 0) {
            GFL_SoundSEPlay(sAudienceSE[reaction].se);
        }
    } else {
        if (sAudienceSE[reaction].seLate != 0) {
            GFL_SoundSEPlay(sAudienceSE[reaction].seLate);
        }
    }
}

static void Studio_ReactAudience(BattleViewCore *core, BattleClientStudioWork *studio, u32 reaction) {
    int i;
    int count = 0;

    for (i = 0; i < 22; i++) {
        if ((studio->audienceMask >> i) & 1) {
            BattleViewCore_SetTypeIconVisible(core, 1, i, reaction);
            studio->audienceTimers[i] = GFL_RandomLC(300) + 400;
            count++;
        }
    }
    if (count != 0) {
        Studio_PlayAudienceSE(studio, reaction);
    }
}

static void Studio_AudienceLeave(BattleViewCore *core, BattleClientStudioWork *studio, u16 level) {
    static const BattleClientAudienceLeave sAudienceLeave[5] = {
        { 0, 9, 1, 3 }, { 10, 13, 3, 3 }, { 14, 17, 6, 3 }, { 18, 21, 11, 4 }, { 22, 22, 20, 1 },
    };
    s8 members[22];
    int count = 0;
    int row = 0;
    int left = 0;
    int numberLeave;
    int i;

    for (i = 0; i < 22; i++) {
        if ((studio->audienceMask >> i) & 1) {
            members[count++] = i;
        }
    }
    for (i = 0; i < 5; i++) {
        if (sAudienceLeave[i].min <= level && sAudienceLeave[i].max >= level) {
            row = i;
        }
    }
    numberLeave = sAudienceLeave[row].base + GFL_RandomLC(sAudienceLeave[row].range);
    while (left != numberLeave) {
        u32 r = GFL_RandomLC(count);
        int member = members[r];

        if (member >= 0) {
            BattleViewCore_SetTypeIconVisible(core, 1, member, 9);
            studio->audienceTimers[member] = 0;
            studio->audienceMask ^= 1 << member;
            left++;
            members[r] = -1;
        }
    }
}

static void Studio_ReactToScenePoints(BattleViewCore *core, BattleClientStudioWork *studio) {
    if (studio->score.points[STUDIO_SCORE_SCENE] < 0) {
        Studio_AudienceLeave(core, studio, studio->audienceCount);
        Studio_ReactAudience(core, studio, 5);
    } else if (studio->score.points[STUDIO_SCORE_SCENE] > 60) {
        Studio_ReactAudience(core, studio, 7);
    }
}

static void Studio_ReactToFame(BattleViewCore *core, BattleClientStudioWork *studio, int fame) {
    if (fame != 0) {
        Studio_ReactAudience(core, studio, 1);
    }
}

static void Studio_AddFamePoints(BattleClient *client, BattleClientStudioWork *studio, BattleParty *party) {
    static const u8 sFameBonus[5] = { 0, 1, 5, 10, 15 };
    PartyPkm *pkm = GetSrcData(GetBattleMonFromParty(party, 0));
    int fame;

    PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
    fame = PML_GetPokestarFameLevel(PokemonParty_GetParam(pkm, PKM_PARAM_POKESTAR_FAME, NULL));
    studio->score.points[STUDIO_SCORE_FAME] += sFameBonus[fame];
    studio->score.counts[STUDIO_SCORE_FAME]++;
    Studio_ReactToFame(client->viewCore, &client->studio, fame);
}

static void StudioScore_AddScenePoints(BattleClient *client, BattleClientStudioScore *score, s32 scene) {
    BattleScriptedRules *rules = GetStudioRules(client->mainModule);

    score->counts[STUDIO_SCORE_SCENE] = scene;
    score->points[STUDIO_SCORE_SCENE] += rules->scenes[scene].points;
}

static void StudioScore_SetTurnPoints(BattleClient *client, BattleClientStudioScore *score) {
    BattleScriptedRules *rules = GetStudioRules(client->mainModule);
    int points = 5 - MATH_ABS(rules->targetTurnCount - client->turnCount);

    if (points < 0) {
        points = 0;
    }
    score->points[STUDIO_SCORE_TURN] = points;
    score->counts[STUDIO_SCORE_TURN] = client->turnCount;
}

static void StudioScore_AddChoicePoints(BattleClient *client, BattleClientStudioScore *score, s32 scene, u32 index) {
    static const u32 sReactions[5][3] = {
        { 2, 5, 0 }, { 3, 6, 0 }, { 4, 6, 0 }, { 4, 5, 0 }, { 3, 6, 0 },
    };
    BattleScriptedRules *rules = GetStudioRules(client->mainModule);
    int points = rules->scenes[scene].choices[index].points;
    u32 reaction;

    score->points[STUDIO_SCORE_CHOICE] += points;
    score->counts[STUDIO_SCORE_CHOICE]++;
    if (points > 0) {
        reaction = sReactions[rules->scenes[scene].reaction][0];
        Studio_SetLastChoiceResult(client, STUDIO_CHOICE_RESULT_GOOD);
    } else if (points < 0) {
        reaction = sReactions[rules->scenes[scene].reaction][1];
        Studio_SetLastChoiceResult(client, STUDIO_CHOICE_RESULT_BAD);
    } else {
        reaction = sReactions[rules->scenes[scene].reaction][2];
        Studio_SetLastChoiceResult(client, STUDIO_CHOICE_RESULT_NEUTRAL);
    }
    Studio_ReactAudience(client->viewCore, &client->studio, reaction);
}

static s32 StudioScore_CalculationTotal(BattleClient *client, BattleClientStudioScore *score) {
    BattleScriptedRules *rules = GetStudioRules(client->mainModule);
    BattleSetup *setup = GetBattleSetupParam(client->mainModule);
    s32 total;
    s32 sum;

    sum = score->points[STUDIO_SCORE_FAME];
    sum = score->points[STUDIO_SCORE_TURN] + (s32)sum;
    sum = score->points[STUDIO_SCORE_SCENE] + (s32)sum;
    sum = score->points[STUDIO_SCORE_CHOICE] + (s32)sum;
    if (sum == 0) {
        sum = 1;
    }
    score->multiplier = rules->scoreMultiplier;
    score->audienceCount = setup->audienceCount;
    total = sum * score->multiplier;
    score->total = total * score->audienceCount;
    if (score->total > 9999) {
        score->total = 9999;
    } else if (score->total < -9998) {
        score->total = -9998;
    }
    return score->total;
}

static void Studio_UpdateAudience(BattleClient *client) {
    int i;

    if (GetStudioMode(client->mainModule) == BTL_STUDIO_MODE_PLAYBACK && client->clientId == 0) {
        for (i = 0; i < 22; i++) {
            if (client->studio.audienceTimers[i] != 0) {
                client->studio.audienceTimers[i]--;
                if (client->studio.audienceTimers[i] == 0) {
                    BattleViewCore_StartTypeIconAnim(client->viewCore, i);
                    BattleViewCore_SetTypeIconVisible(client->viewCore, 1, i, 0);
                }
            }
        }
    }
}

static void Studio_PlayEndingBgm(BattleMainModule *mainModule) {
    BattleSetup *setup = GetBattleSetupParam(mainModule);

    if (setup->studioEnding == STUDIO_ENDING_FLOP) {
        BattleViewEffect_PlayBgm(GetStudioEndingBGM0(mainModule));
    } else if (setup->studioEnding == STUDIO_ENDING_HIT) {
        BattleViewEffect_PlayBgm(GetWindowBGM(mainModule));
    } else if (setup->studioEnding == STUDIO_ENDING_STRANGE) {
        BattleViewEffect_PlayBgm(GetStudioEndingBGM2(mainModule));
    }
}
