// print_msg.c, a guessed name: prints strings into a window through the print queue, aligned left, right or centered

#include "app/ui/ui_print_message.h"
#include "types.h"
#include "constants/arc.h"
#include "constants/text_banks.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"
#include "text/system/fraction.h"

static u16 GetStringWidthForAlign(const StrBuf *stringBuffer, Font *font, u32 align);

void PrintStrAligned(PrintWindow *window, PrintQueue *queue, u16 x, u16 y, const StrBuf *stringBuffer, Font *font,
                     u16 color, u32 align) {
    x -= GetStringWidthForAlign(stringBuffer, font, align);
    PrintWindow_Print(window, queue, x, y, stringBuffer, font, color);
}

// Prints "number1/number2" with the slash centered at x
void PrintFraction(PrintWindow *window, PrintQueue *queue, Font *font, u16 x, u16 y, u16 color, s32 number1,
                   s32 number2, HeapID heapId) {
    MsgData *msgData = GFL_MsgSysLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_FRACTION, heapId);
    WordSet *wordSet = GFL_WordSetSystemCreateDefault(heapId);
    StrBuf *buf = GFL_StrBufCreate(10, heapId);
    StrBuf *label = GFL_MsgDataLoadStrbufNew(msgData, Fraction_Text_Slash);
    u16 width = GFL_FontGetBlockWidth(label, font, 0);
    StrBuf *numberFormat;

    PrintStrAligned(window, queue, x, y, label, font, color, PRINT_ALIGN_CENTER);
    x -= GetStringWidthForAlign(label, font, PRINT_ALIGN_CENTER);
    GFL_StrBufFree(label);

    numberFormat = GFL_MsgDataLoadStrbufNew(msgData, Fraction_Text_Numerator);
    WordSetNumber(wordSet, 0, number1, 8, 0, TRUE);
    GFL_WordSetFormatStrbuf(wordSet, buf, numberFormat);
    PrintStrAligned(window, queue, x, y, buf, font, color, PRINT_ALIGN_RIGHT);
    GFL_StrBufFree(numberFormat);

    numberFormat = GFL_MsgDataLoadStrbufNew(msgData, Fraction_Text_Denominator);
    WordSetNumber(wordSet, 0, number2, 8, 0, TRUE);
    GFL_WordSetFormatStrbuf(wordSet, buf, numberFormat);
    PrintStrAligned(window, queue, x + width, y, buf, font, color, PRINT_ALIGN_LEFT);
    GFL_StrBufFree(numberFormat);

    GFL_StrBufFree(buf);
    GFL_WordSetSystemFree(wordSet);
    GFL_MsgDataFree(msgData);
}

// The offset to subtract from x: the whole width to align right, half of it to center
static u16 GetStringWidthForAlign(const StrBuf *stringBuffer, Font *font, u32 align) {
    if (align == PRINT_ALIGN_RIGHT) {
        return GFL_FontGetBlockWidth(stringBuffer, font, 0);
    }
    if (align == PRINT_ALIGN_CENTER) {
        return GFL_FontGetBlockWidth(stringBuffer, font, 0) >> 1;
    }
    return 0;
}
