#include "memcard.h"
void _card_clear(int);
void VSync(int);
void ClearSwEvents(void);
void _new_card(void);
void _card_load(int);

void LoadCard(int port) {
    _card_clear(port);
    VSync(0);
    VSync(0);
    ClearSwEvents();
    _new_card();
    VSync(0);
    VSync(0);
    VSync(0);
    VSync(0);
    if (port == 0)
        _card_load(0);
    else
        _card_load(0x10);
    VSync(0);
    VSync(0);
}
