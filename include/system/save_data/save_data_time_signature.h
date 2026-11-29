#ifndef POKEBW2_SYSTEM_SAVE_DATA_SAVE_DATA_TIME_SIGNATURE_H
#define POKEBW2_SYSTEM_SAVE_DATA_SAVE_DATA_TIME_SIGNATURE_H

#include "types.h"
#include "struct_decls.h"

#define TIME_SIGNATURE_BADGE_COUNT 8

// The year, month and day a badge was obtained on
typedef struct {
    u8 year;
    u8 month;
    u8 day;
    // Never read or written; it is copied only as part of the date. Aletheia's BadgeDate calls it reserved
    u8 padding3;
} TimeSigBadgeDate;

// The save block 0x21 (timesig_savedata.c, a guessed name): the trainer card's signature, when each badge was
// obtained, saved badge polish and the time it was last saved at
struct TimeSigSave {
    u32 signature[0x180];
    // The personality the card shows, 0 to 24 (the natures' names), whether the player changed the union view on
    // the card, and whether the signature blinks between its two frames
    u16 personality;
    u8 unionViewChanged;
    u8 signBlinks;
    TimeSigBadgeDate badgeDates[TIME_SIGNATURE_BADGE_COUNT];
    union {
        s64 seconds;
        struct {
            u32 secondsLow;
            u32 secondsHigh;
        };
    };
    // Never accessed: the block is cleared and saved whole. Aletheia's block keeps these 12 bytes reserved
    u8 padding62C[0xc];
    u16 badgePolish[TIME_SIGNATURE_BADGE_COUNT];
    // Never accessed: aletheia's block has 16 badge timers here, and B2W2 uses the first eight as badgePolish
    u8 padding648[0x10];
};

u32 TimeSigSave_GetSize(void);
void TimeSigSave_Init(TimeSigSave *timeSig);
TimeSigSave *getTimeSigBlkAddress(SaveControl *save);
// The block's first 0x600 bytes, which the trainer card copies
u32 *TimeSigSave_GetSignature(TimeSigSave *timeSig);
BOOL TimeSigSave_HasSignature(TimeSigSave *timeSig);
u8 TimeSigSave_IsUnionViewChanged(TimeSigSave *timeSig);
void TimeSigSave_SetUnionViewChanged(TimeSigSave *timeSig);
u16 TimeSigSave_GetPersonality(TimeSigSave *timeSig);
void TimeSigSave_SetPersonality(TimeSigSave *timeSig, u32 value);
void TimeSigSave_SetSignBlinks(TimeSigSave *timeSig, u8 value);
BOOL TimeSigSave_GetSignBlinks(TimeSigSave *timeSig);
void saveSecondsTime(TimeSigSave *timeSig, u32 low, u32 high);
s64 loadSecondsTime(TimeSigSave *timeSig);
TimeSigBadgeDate TimeSigSave_GetBadgeDate(TimeSigSave *timeSig, u32 badgeId);
void setBadgeGetSecondsTime(TimeSigSave *timeSig, u32 badgeId, u32 year, u32 month, u32 day);
u16 TimeSigSave_GetBadgePolish(TimeSigSave *timeSig, u32 badgeId);
void TimeSigSave_SetBadgePolish(TimeSigSave *timeSig, u32 badgeId, u32 polish);

#endif // POKEBW2_SYSTEM_SAVE_DATA_SAVE_DATA_TIME_SIGNATURE_H
