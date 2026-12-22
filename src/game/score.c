#include "game.h"

void finish(Round *r, bool won, int base) {
    r->finished=true;
    r->won=won;
    r->seconds=(int)difftime(time(NULL),r->start)-r->paused;
    if (r->seconds<0) r->seconds=0;
    if (!won) return;
    r->base=base;
    int left=r->game==HEX ? CAP-r->turns : 0;
    int speed=r->seconds<30 ? 30-r->seconds : 0;
    int total=base+2*left+speed-8*r->hints-5*r->repeats;
    r->points=total>0 ? total : 1;
    r->ace=r->turns==1;
    r->noHelp=!r->hints;
    r->fast=r->seconds<=10;
}

void accumulate(Player *p, const Round *r) {
    p->stages+=r->won;
    p->points+=r->points;
    p->turns+=r->turns;
    p->seconds+=r->seconds;
    p->hints+=r->hints;
    p->repeats+=r->repeats;
    p->ace|=r->ace;
    p->fast|=r->fast;
    p->noHelp|=r->noHelp;
}

const char *rankName(const Player *p) {
    int mean=p->stages ? p->points/p->stages : 0;
    return mean>=110?"深海领航员":mean>=80?"破译专家":mean>=50?"探潜者":"见习水手";
}

int comparePlayers(const Player *a, const Player *b) {
    if (a->points!=b->points) return a->points>b->points ? 1 : -1;
    if (a->turns!=b->turns) return a->turns<b->turns ? 1 : -1;
    return 0;
}
