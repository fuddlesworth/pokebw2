#ifndef POKEBW2_COMMUNICATION_IRC_IRC_COMPATIBLE_H
#define POKEBW2_COMMUNICATION_IRC_IRC_COMPATIBLE_H

#include "types.h"
#include "communication/irc/irc_compatible_irc_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "struct_decls.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"

// Overlay 175's irc_compatible.c: the compatibility checker (the Link Compatibility check between two players over the
// infrared port), which runs the screens of overlays 176 to 180 in turn through a process manager of its own. Names are
// descriptive guesses

// What the event gives the checker's proc
typedef struct {
    GameSystem *gsys;
} IrcCompatibleParam;

extern const GameProcFunctions IRC_COMPATIBLE_PROC_FUNCTIONS;

// What each of the screens gets, and gives back
typedef struct {
    GameSystem *gsys;
    CompatibleIrcSystem *sys;
    // The screen's first or later visit: 0 the first, 1 afterwards and 2 after a visit to the last screen
    int visit;
    // What the screen chose
    int result;
    CompatibleIrcProfile *profile;
} IrcCompatibleParam0;

typedef struct {
    GameSystem *gsys;
    CompatibleIrcSystem *sys;
    CompatibleIrcProfile *profile;
    int result;
    u8 score;
    // How many times the two players had to retry, together
    u8 retries;
    // Whether the other player is new to this player's trainer log
    u8 isNew;
} IrcCompatibleParam1;

typedef struct {
    GameSystem *gsys;
    CompatibleIrcSystem *sys;
    CompatibleIrcProfile *profile;
    int result;
    u8 score;
    // How far apart the two players' extra taps are
    u32 extraTapDiff;
} IrcCompatibleParam2;

typedef struct {
    GameSystem *gsys;
    CompatibleIrcSystem *sys;
    CompatibleIrcProfile *profile;
    u8 result;
} IrcCompatibleParam3;

typedef struct {
    GameSystem *gsys;
} IrcCompatibleParam4;

// The screens' procs, in overlays 176 to 180. Their owners' headers declare them once the overlays are done
extern const GameProcFunctions IRC_COMPATIBILITY_RESULT_PROC_FUNCTIONS;

#define IRC_CONNECTED_FRAMES 60

// What the infrared minigames share
typedef struct {
    Font *font;
    MessageData *messageData;
    PrintQueue *queue;
    WordSet *wordSet;
} IrcCompatibleText;

// What the infrared minigames share
typedef struct {
    BmpWindow *window;
    PrintWindow printWindow;
    StringBuf *stringBuffer;
    u16 color;
} IrcCompatibleWindow;

// What the infrared minigames share
typedef struct {
    int x;
    int y;
} IrcCompatiblePoint;

// What the infrared minigames share
typedef struct {
    // The characters of the window frame
    u32 frameChars;
} IrcCompatibleBG;

#endif // POKEBW2_COMMUNICATION_IRC_IRC_COMPATIBLE_H
