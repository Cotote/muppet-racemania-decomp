#include "memcard.h"
int GetCardState(int);
void ClearHwEvents(void);
void _card_clear(int);
int WaitHwEvent(void);
void LoadCard(int);
int WaitSwEvent(void);

/* checks the card in PORT and updates its state */
void CheckCard(int port) {
    int fresh = 0;

    switch (GetCardState(port)) {
    case 0:
        if (gCard->state[port] == 1 || gCard->state[port] == 2) {
            gCard->tries[port]++;
            fresh = 1;
        }
        break;
    case 1:
        break;
    case 2:
        gCard->state[port] = 2;
        break;
    case 3:
        gCard->tries[port]++;
        fresh = 1;
        break;
    }
    if (fresh == 1) {
        ClearHwEvents();
        _card_clear(port << 4);
        WaitHwEvent();
        LoadCard(port);
        if (WaitSwEvent() == 3) {
            gCard->state[port] = 4;
        } else {
            gCard->state[port] = 0;
            gCard->changed[port] = 1;
        }
    }
}
