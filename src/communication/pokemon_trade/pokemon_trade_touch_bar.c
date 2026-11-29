#include "types.h"
#include "app/ui/ui_touch_bar.h"
#include "communication/pokemon_trade/pokemon_trade_local.h"
#include "communication/pokemon_trade/pokemon_trade_touch_bar.h"
#include "constants/sound.h"
#include "nitro/mi.h"

// The trade's touch bar. This filename and PokemonTrade_CreateTouchBar are descriptive names. The ROM names no
// file between pokemontrade_3d.c and pokemontrade_2d.c. Its 0x80-byte initializer comes first in .rodata; the current
// pokemontrade_2d.c reconstruction would sort it after smaller objects, while placing it at the end of
// pokemontrade_3d.c would reorder two pairs of equal-size objects. This ordering supports the current split without
// uniquely establishing the original source-file boundary

void PokemonTrade_CreateTouchBar(PokemonTradeWork *work) {
    TouchBarItem items[] = {
        { TOUCHBAR_ICON_RETURN, { 232, 168 } },
        { TOUCHBAR_ICON_CUSTOM, { 28, 168 } },
        { TOUCHBAR_ICON_CUSTOM + 1, { 204, 168 } },
        { TOUCHBAR_ICON_CUSTOM + 2, { 48, 168 } },
    };
    TouchBarSetup setup;

    MI_CpuFill8(&setup, 0, sizeof(setup));
    setup.items = items;
    setup.count = NELEMS(items);
    setup.unit = work->cellActorUnit;
    setup.noBg = TRUE;
    setup.bgPalette = 7;
    setup.objPalette = 0;
    setup.vramType = 2;
    setup.bg = 4;

    items[1].charResource = work->objResource[TRADE_OBJRES_CHAR_SUB];
    items[1].plttResource = work->objResource[TRADE_OBJRES_PLTT_SUB];
    items[1].cellResource = work->objResource[TRADE_OBJRES_CELL_SUB];
    items[1].anims[0] = 6;
    items[1].anims[1] = 5;
    items[1].anims[2] = 4;
    items[1].key = 0;
    items[1].se = SEQ_SE_DECIDE1;

    items[2].charResource = work->objResource[TRADE_OBJRES_CHAR_SUB];
    items[2].plttResource = work->objResource[TRADE_OBJRES_PLTT_SUB];
    items[2].cellResource = work->objResource[TRADE_OBJRES_CELL_SUB];
    items[2].anims[0] = 9;
    items[2].anims[1] = 8;
    items[2].anims[2] = 7;
    items[2].key = PAD_BUTTON_START;
    items[2].se = SEQ_SE_DECIDE1;

    items[3].charResource = work->objResource[TRADE_OBJRES_CHAR_SUB];
    items[3].plttResource = work->objResource[TRADE_OBJRES_PLTT_SUB];
    items[3].cellResource = work->objResource[TRADE_OBJRES_CELL_SUB];
    items[3].anims[0] = 22;
    items[3].anims[1] = 21;
    items[3].anims[2] = 20;
    items[3].key = PAD_KEY_RIGHT | PAD_KEY_LEFT;
    items[3].se = SEQ_SE_DECIDE1;

    work->touchBar = TouchBar_Create(&setup, work->heapId);
    TouchBar_SetIconVisible(work->touchBar, TOUCHBAR_ICON_CUSTOM + 2, FALSE);
    TouchBar_SetIconVisible(work->touchBar, TOUCHBAR_ICON_CUSTOM + 1, FALSE);
    TouchBar_SetPriority(work->touchBar, 2);
}
