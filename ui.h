#ifndef UI_H
#define UI_H
#include "game.h"
enum { ST_TITLE, ST_LEAGUE, ST_CLUB, ST_HOME, ST_TABLE, ST_SQUAD, ST_RESULTS, ST_TRANSFER, ST_MONEY, ST_CUP, ST_NEWS, ST_HOF, ST_OFFERS };
#define NHOME 14
typedef struct { int state, sel, scroll, league, vdiv, tmode, offer, sqview; char msg[96]; } Ui;
void ui_draw(const Ui *u, const Game *g, int have_save);
#endif
