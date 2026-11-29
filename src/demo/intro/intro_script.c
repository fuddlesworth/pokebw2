#include "types.h"
#include "constants/sound.h"
#include "constants/species.h"
#include "constants/text_banks.h"
#include "demo/intro/intro.h"
#include "demo/intro/intro_script.h"
#include "gfl/graphics/graphics_fade.h"
#include "nitro/fx.h"
#include "text/system/game_start.h"

// The intro's scripts. The messages are those of the system message file 54, and the professor's sprite changes frames
// while she talks. Word 0 is the player's name and word 1 the rival's.

static const IntroCommandEntry sScriptBegin[] = {
    { INTRO_COMMAND_LOAD_GRAPHICS, { FALSE }, TRUE },
    { INTRO_COMMAND_LOAD_MESSAGES, { TRUE, TEXT_BANK_GAME_START }, TRUE },
    { INTRO_COMMAND_GOTO_MODE_SCRIPT },
};

static const IntroCommandEntry sScriptStart[] = {
    { INTRO_COMMAND_GOTO, { INTRO_SCRIPT_GREETING } },
};

static const IntroCommandEntry sScriptGreeting[] = {
    { INTRO_COMMAND_ADD_SPRITE, { INTRO_SPRITE_PROFESSOR, SPECIES_NONE, 0, FX32_CONST(5.628) }, TRUE },
    { INTRO_COMMAND_ADD_SPRITE, { INTRO_SPRITE_POKEMON, SPECIES_CINCCINO, FX32_CONST(-5), FX32_CONST(-0.5) }, TRUE },
    { INTRO_COMMAND_SET_SPRITE_VISIBLE, { INTRO_SPRITE_POKEMON, FALSE } },
    { INTRO_COMMAND_SAVE_START },
    { INTRO_COMMAND_CLEAR_MESSAGE },
    { INTRO_COMMAND_FADE, { FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 0, 2 } },
    { INTRO_COMMAND_BGM_PLAY, { SEQ_BGM_STARTING2 }, TRUE },
    { INTRO_COMMAND_BGM_FADE_IN, { 90 }, TRUE },
    { INTRO_COMMAND_WAIT, { 90 } },
    // Hi there! Welcome to the world of Pokémon!
    { INTRO_COMMAND_TALK, { GameStart_Text_HiThereWelcomeWorld, INTRO_SPRITE_PROFESSOR, TRUE } },
    // My name is Professor Juniper. Everyone calls me the Pokémon Professor!
    { INTRO_COMMAND_TALK, { GameStart_Text_NameProfessorJuniperEveryone, INTRO_SPRITE_PROFESSOR, TRUE } },
    { INTRO_COMMAND_GOTO, { INTRO_SCRIPT_POKEMON } },
};

static const IntroCommandEntry sScriptPokemon[] = {
    { INTRO_COMMAND_CLEAR_MESSAGE },
    { INTRO_COMMAND_CLEAR_SPRITE_ANIMATION_ENDED, { INTRO_SPRITE_PROFESSOR } },
    { INTRO_COMMAND_MOVE_SPRITE_X, { INTRO_SPRITE_PROFESSOR, FX32_CONST(0.2), FX32_CONST(8) } },
    { INTRO_COMMAND_WAIT_SPRITE_ANIMATION, { INTRO_SPRITE_PROFESSOR } },
    { INTRO_COMMAND_SET_SPRITE_ANIMATION, { INTRO_SPRITE_PROFESSOR, 2, TRUE } },
    { INTRO_COMMAND_WAIT, { 52 } },
    { INTRO_COMMAND_SE_PLAY, { SEQ_SE_NAGERU } },
    { INTRO_COMMAND_WAIT, { 60 } },
    { INTRO_COMMAND_SE_PLAY, { SEQ_SE_KON } },
    { INTRO_COMMAND_WAIT, { 26 } },
    { INTRO_COMMAND_SET_SPRITE_ANIMATION, { INTRO_SPRITE_PROFESSOR, 1, FALSE } },
    { INTRO_COMMAND_SE_PLAY, { SEQ_SE_BOWA2 }, TRUE },
    { INTRO_COMMAND_SET_SPRITE_VISIBLE, { INTRO_SPRITE_POKEMON, TRUE }, TRUE },
    { INTRO_COMMAND_PARTICLES, { FX32_CONST(-0.4), FX32_CONST(0.5) }, TRUE },
    { INTRO_COMMAND_FADE, { FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, -16, 0, 6 } },
    { INTRO_COMMAND_POKEMON_APPEAR, { SPECIES_CINCCINO } },
    // That's right! This world is widely inhabited by mysterious creatures called Pokémon!
    { INTRO_COMMAND_TALK, { GameStart_Text_ThatsRightWorldWidely, INTRO_SPRITE_PROFESSOR, TRUE } },
    // Pokémon have mysterious powers. They come in many shapes and live in many different places. We humans live
    // happily with Pokémon! Living and working together, we complement each other. We help each other out to accomplish
    // difficult tasks. Having Pokémon battle one another is particularly popular, and it deepens the bonds between
    // people and Pokémon. And that is why I research Pokémon.
    { INTRO_COMMAND_TALK, { GameStart_Text_PokemonHaveMysteriousPowers, INTRO_SPRITE_PROFESSOR, TRUE } },
    { INTRO_COMMAND_GOTO, { INTRO_SCRIPT_ABOUT_YOU } },
};

static const IntroCommandEntry sScriptAboutYou[] = {
    { INTRO_COMMAND_FADE_SPRITE, { INTRO_SPRITE_POKEMON, FALSE } },
    { INTRO_COMMAND_CLEAR_SPRITE_ANIMATION_ENDED, { INTRO_SPRITE_PROFESSOR } },
    { INTRO_COMMAND_MOVE_SPRITE_X, { INTRO_SPRITE_PROFESSOR, FX32_CONST(-0.2), 0 } },
    { INTRO_COMMAND_SET_SPRITE_ANIMATION, { INTRO_SPRITE_PROFESSOR, 1, FALSE } },
    // Well, that's enough from me... Could you tell me about yourself?
    { INTRO_COMMAND_TALK, { GameStart_Text_WellThatsEnoughFrom, INTRO_SPRITE_PROFESSOR, TRUE } },
    { INTRO_COMMAND_FADE_SPRITE, { INTRO_SPRITE_PROFESSOR, FALSE } },
    { INTRO_COMMAND_GOTO, { INTRO_SCRIPT_GENDER } },
};

static const IntroCommandEntry sScriptGender[] = {
    { INTRO_COMMAND_SET_MODEL_VISIBLE, { TRUE }, TRUE },
    { INTRO_COMMAND_OPEN_MODEL },
    // Are you a boy? Or a girl?
    { INTRO_COMMAND_TALK, { GameStart_Text_BoyGirl, INTRO_SPRITE_PROFESSOR, TRUE } },
    { INTRO_COMMAND_CHOOSE_GENDER },
    { INTRO_COMMAND_IF, { INTRO_COND_PLAYER_IS_MALE } },
    // You're a boy, right?
    { INTRO_COMMAND_TALK, { GameStart_Text_YoureBoyRight, INTRO_SPRITE_PROFESSOR, TRUE } },
    // You're a girl, right?
    { INTRO_COMMAND_TALK, { GameStart_Text_YoureGirlRight, INTRO_SPRITE_PROFESSOR, TRUE } },
    // YES / NO
    { INTRO_COMMAND_YES_NUMBER, { GameStart_Text_Yes, GameStart_Text_No, TRUE } },
    { INTRO_COMMAND_GOTO, { INTRO_SCRIPT_ASK_NAME } },
    { INTRO_COMMAND_MODEL_BACK },
    { INTRO_COMMAND_GOTO, { INTRO_SCRIPT_GENDER } },
};

static const IntroCommandEntry sScriptAskName[] = {
    { INTRO_COMMAND_SET_RESULT, { INTRO_RESULT_ENTER_NAME } },
    // I'd like to know your name. Please tell me.
    { INTRO_COMMAND_TALK, { GameStart_Text_IdLikeKnowName, INTRO_SPRITE_PROFESSOR, TRUE } },
    { INTRO_COMMAND_SAVE_PAUSE },
    { INTRO_COMMAND_FADE, { FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 0, 16, 2 } },
    { INTRO_COMMAND_END },
};

static const IntroCommandEntry sScriptPlayerNamed[] = {
    { INTRO_COMMAND_LOAD_GRAPHICS, { TRUE }, TRUE },
    { INTRO_COMMAND_CREATE_OBJ },
    { INTRO_COMMAND_ADD_SPRITE, { INTRO_SPRITE_PROFESSOR, SPECIES_NONE, 0, FX32_CONST(5.628) }, TRUE },
    { INTRO_COMMAND_SAVE_RESUME },
    { INTRO_COMMAND_FADE, { FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 0, 2 } },
    { INTRO_COMMAND_SET_WORD, { INTRO_WORD_PLAYER_NAME, 0 }, TRUE },
    { INTRO_COMMAND_IF, { INTRO_COND_PLAYER_IS_MALE } },
    // Your name is {WORD 0}?
    { INTRO_COMMAND_TALK, { GameStart_Text_Name, INTRO_SPRITE_PROFESSOR, TRUE } },
    // Your name is {WORD 0}?
    { INTRO_COMMAND_TALK, { GameStart_Text_Name_2, INTRO_SPRITE_PROFESSOR, TRUE } },
    { INTRO_COMMAND_WAIT, { 1 } },
    // YES / NO
    { INTRO_COMMAND_YES_NUMBER, { GameStart_Text_Yes, GameStart_Text_No, TRUE } },
    { INTRO_COMMAND_GOTO, { INTRO_SCRIPT_ASK_RIVAL_NAME } },
    { INTRO_COMMAND_GOTO, { INTRO_SCRIPT_RENAME_PLAYER } },
};

static const IntroCommandEntry sScriptRenamePlayer[] = {
    { INTRO_COMMAND_SET_RESULT, { INTRO_RESULT_ENTER_NAME } },
    { INTRO_COMMAND_SAVE_PAUSE },
    { INTRO_COMMAND_FADE, { FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 0, 16, 2 } },
    { INTRO_COMMAND_END },
};

static const IntroCommandEntry sScriptAskRivalName[] = {
    { INTRO_COMMAND_SET_RESULT, { INTRO_RESULT_ENTER_RIVAL_NAME } },
    // So your name's {WORD 0}! What a wonderful name!
    { INTRO_COMMAND_TALK, { GameStart_Text_NamesWhatWonderfulName, INTRO_SPRITE_PROFESSOR, TRUE } },
    { INTRO_COMMAND_FADE_SPRITE, { INTRO_SPRITE_PROFESSOR, FALSE } },
    { INTRO_COMMAND_OPEN_BAND },
    { INTRO_COMMAND_OBJ_FADE_IN },
    // Could you tell me a little about your friend--the older boy who lives nearby?
    { INTRO_COMMAND_TALK, { GameStart_Text_CouldTellLittleAbout, INTRO_SPRITE_PROFESSOR, TRUE } },
    // Would you mind telling me his name?
    { INTRO_COMMAND_TALK, { GameStart_Text_WouldMindTellingHis, INTRO_SPRITE_PROFESSOR, TRUE } },
    { INTRO_COMMAND_SAVE_PAUSE },
    { INTRO_COMMAND_FADE, { FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 0, 16, 2 } },
    { INTRO_COMMAND_END },
};

static const IntroCommandEntry sScriptRivalNamed[] = {
    { INTRO_COMMAND_LOAD_GRAPHICS, { TRUE }, TRUE },
    { INTRO_COMMAND_CREATE_OBJ },
    { INTRO_COMMAND_ADD_SPRITE, { INTRO_SPRITE_PROFESSOR, SPECIES_NONE, 0, FX32_CONST(5.628) }, TRUE },
    { INTRO_COMMAND_SAVE_RESUME },
    { INTRO_COMMAND_SET_SPRITE_VISIBLE, { INTRO_SPRITE_PROFESSOR, FALSE } },
    { INTRO_COMMAND_FADE, { FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 0, 2 } },
    { INTRO_COMMAND_OPEN_BAND },
    { INTRO_COMMAND_OBJ_FADE_IN },
    { INTRO_COMMAND_SET_WORD, { INTRO_WORD_RIVAL_NAME, 1 }, TRUE },
    // {WORD 1}? Did I get that right?
    { INTRO_COMMAND_TALK, { GameStart_Text_DidGetRight, INTRO_SPRITE_PROFESSOR, TRUE } },
    { INTRO_COMMAND_WAIT, { 1 } },
    // YES / NO
    { INTRO_COMMAND_YES_NUMBER, { GameStart_Text_Yes, GameStart_Text_No, TRUE } },
    { INTRO_COMMAND_GOTO, { INTRO_SCRIPT_FAREWELL } },
    { INTRO_COMMAND_GOTO, { INTRO_SCRIPT_RENAME_RIVAL } },
};

static const IntroCommandEntry sScriptRenameRival[] = {
    { INTRO_COMMAND_SET_RESULT, { INTRO_RESULT_ENTER_NAME } },
    { INTRO_COMMAND_SAVE_PAUSE },
    { INTRO_COMMAND_FADE, { FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 0, 16, 2 } },
    { INTRO_COMMAND_END },
};

static const IntroCommandEntry sScriptFarewell[] = {
    { INTRO_COMMAND_SET_RESULT, { INTRO_RESULT_DONE } },
    { INTRO_COMMAND_OBJ_FADE_OUT },
    { INTRO_COMMAND_CLOSE_BAND },
    { INTRO_COMMAND_FADE_SPRITE, { INTRO_SPRITE_PROFESSOR, TRUE } },
    { INTRO_COMMAND_SAVE_NOP },
    { INTRO_COMMAND_SAVE_WAIT },
    { INTRO_COMMAND_SET_WORD, { INTRO_WORD_PLAYER_NAME, 0 }, TRUE },
    // {WORD 0}! I'm going to entrust you with a Pokémon. I'm sure you will be great partners!
    { INTRO_COMMAND_TALK, { GameStart_Text_ImGoingEntrustPokemon, INTRO_SPRITE_PROFESSOR, TRUE } },
    // The moment you choose the Pokémon that will accompany you on your journey, your story will truly begin. During
    // your journey, you will meet many Pokémon and people with different personalities and points of view. I really
    // hope you learn what is important to you as a result of your travels... That's right! Befriend new people and
    // Pokémon and grow as a person! That's the most important goal of your journey! Let's go visit the world of
    // Pokémon!
    { INTRO_COMMAND_TALK, { GameStart_Text_MomentChoosePokemonWill, INTRO_SPRITE_PROFESSOR, TRUE } },
    { INTRO_COMMAND_FADE_SPRITE, { INTRO_SPRITE_PROFESSOR, FALSE } },
    { INTRO_COMMAND_GOTO, { INTRO_SCRIPT_FINISH } },
};

static const IntroCommandEntry sScriptFinish[] = {
    { INTRO_COMMAND_BGM_FADE_OUT, { 60 } },
    { INTRO_COMMAND_FADE, { FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 0, 16, 6 } },
    { INTRO_COMMAND_FREE_OBJ },
    { INTRO_COMMAND_END },
};

static const IntroCommandEntry *sScripts[INTRO_SCRIPT_COUNT] = {
    [INTRO_SCRIPT_BEGIN] = sScriptBegin,
    [INTRO_SCRIPT_START] = sScriptStart,
    [INTRO_SCRIPT_GREETING] = sScriptGreeting,
    [INTRO_SCRIPT_POKEMON] = sScriptPokemon,
    [INTRO_SCRIPT_ABOUT_YOU] = sScriptAboutYou,
    [INTRO_SCRIPT_GENDER] = sScriptGender,
    [INTRO_SCRIPT_ASK_NAME] = sScriptAskName,
    [INTRO_SCRIPT_PLAYER_NAMED] = sScriptPlayerNamed,
    [INTRO_SCRIPT_RENAME_PLAYER] = sScriptRenamePlayer,
    [INTRO_SCRIPT_ASK_RIVAL_NAME] = sScriptAskRivalName,
    [INTRO_SCRIPT_RIVAL_NAMED] = sScriptRivalNamed,
    [INTRO_SCRIPT_RENAME_RIVAL] = sScriptRenameRival,
    [INTRO_SCRIPT_FAREWELL] = sScriptFarewell,
    [INTRO_SCRIPT_FINISH] = sScriptFinish,
};

const IntroCommandEntry *IntroScript_Get(u32 script) {
    return sScripts[script];
}
