#include "game.h"
#include <errno.h>
#include <stdio.h>
#include <string.h>

static void insert(Board *b, const Player *p) {
    int i=0;
    while (i<b->count && comparePlayers(p,&b->row[i])<=0) ++i;
    if (i==TOP) return;
    if (b->count<TOP) ++b->count;
    for (int n=b->count-1;n>i;--n) b->row[n]=b->row[n-1];
    b->row[i]=*p;
}

bool readBoard(Board *b, const char *path) {
    b->count=0;
    FILE *f=fopen(path,"r");
    if (!f) return errno==ENOENT;
    char line[160];
    while (fgets(line,sizeof line,f)) {
        Player p={0};
        if (sscanf(line,"%d%d%d%d %47[^\r\n]",&p.points,&p.turns,&p.seconds,&p.stages,p.name)==5)
            insert(b,&p);
    }
    bool ok=!ferror(f);
    fclose(f);
    return ok;
}

bool saveScore(const char *path, const Player *p) {
    Board board;
    if (!readBoard(&board,path)) return false;
    insert(&board,p);
    FILE *f=fopen(path,"w");
    if (!f) return false;
    for (int i=0;i<board.count;i++) {
        const Player *v=&board.row[i];
        fprintf(f,"%d %d %d %d %s\n",v->points,v->turns,v->seconds,v->stages,v->name);
    }
    bool ok=!ferror(f);
    return fclose(f)==0 && ok;
}
