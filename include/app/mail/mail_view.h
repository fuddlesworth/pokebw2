#ifndef POKEBW2_APP_MAIL_MAIL_VIEW_H
#define POKEBW2_APP_MAIL_MAIL_VIEW_H

#include "types.h"
#include "app/mail/mail_system.h"

// The mail screen's graphics (overlay 215's mailview.c): loads them over several calls, and frees them

// Returns TRUE once everything is loaded
BOOL MailView_Load(MailSystemWork *work);
BOOL MailView_Unload(MailSystemWork *work);

#endif // POKEBW2_APP_MAIL_MAIL_VIEW_H
